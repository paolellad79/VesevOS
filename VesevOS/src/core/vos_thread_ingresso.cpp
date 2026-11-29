// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_ingresso.cpp
// STRATO 2 (core): politica dell'INGRESSO in una rete Thread (joiner) e del codice di ingresso. Regole in vos_thread.h;
// la pila sta in drivers/vos_drv_thread_ingresso.cpp. Il codice e un segreto: mai nei registri, copie cancellate dopo l'uso.
#include "vos_thread.h"

#if VOS_WITH_THREAD_INGRESSO
#include <stdio.h>
#include <string.h>
#include "vos_thread_int.h"
#include "vos_thread_codice.h"
#include "vos_config.h"
#include "vos_hooks.h"
#include "vos_i18n.h"
#include "vos_log.h"
#include "vos_audit.h"
#include "../drivers/vos_drv_time.h"

#define INGRESSO_TETTO_MS    180000u       // tetto di sicurezza del tentativo (OpenThread di solito risponde molto prima)
#define INGRESSO_CHI_MAX     24
#define INGRESSO_PRODOTTO    "VesevOS"     // dati del dispositivo mandati alla rete (standard Thread: nome, modello, versione)

// Valori di LED_INGRESSO_* (devices/vos_led.h), passati dal gancio ledIngresso
#define LED_NIENTE   0
#define LED_IN_CORSO 1
#define LED_RIUSCITO 2
#define LED_FALLITO  3

static bool     g_inCorso = false;
static bool     g_eraSpenta = false;       // Thread era spento prima del tentativo: se fallisce si rispegne
static uint32_t g_inizio = 0;
static char     g_chi[INGRESSO_CHI_MAX + 1] = "";
static char     g_motivo[64] = "";         // motivo dell'ultimo tentativo fallito ("" = riuscito o mai tentato): lo legge la modalita Thread

static void riprendiRete();

// ---- codice di ingresso ----

bool threadCodiceImposta(const char* codice, const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  size_t lunghezza = codice ? strlen(codice) : 0;
  if (lunghezza > 0 && !threadCodiceValido(codice, lunghezza)) {
    err.setf(tr("Codice di ingresso Thread: da %d a %d caratteri, cifre e lettere maiuscole senza I, O, Q, Z"),
             THREAD_CODICE_MIN, THREAD_CODICE_MAX);
    return false;
  }
  cfg.threadCodice = lunghezza ? codice : "";
  cfgSetOrigin(chi ? chi : "thread");
  cfgSave();
  vlog("THREAD: codice di ingresso %s", lunghezza ? "cambiato" : "cancellato");   // mai il codice
  auditEvent(AUD_INFO, "thread", lunghezza ? trf("Codice di ingresso Thread cambiato (%s)", chi ? chi : "").c_str()
                                           : trf("Codice di ingresso Thread cancellato (%s)", chi ? chi : "").c_str());
  return true;
}

bool threadCodiceLeggi(char* out, size_t cap) {
  VosLock lk(threadBlocco());
  if (!out || cap <= cfg.threadCodice.length()) return false;
  memcpy(out, cfg.threadCodice.c_str(), cfg.threadCodice.length() + 1);
  return out[0] != 0;
}

bool threadCodiceImpostato() { return !cfg.threadCodice.empty(); }

// ---- tentativo ----

bool threadIngressoInCorsoDentro() { return g_inCorso; }

bool threadIngressoInCorso() {
  VosLock lk(threadBlocco());
  return g_inCorso;
}

bool threadIngressoAvvia(const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  if (g_inCorso) {
    err = tr("Ingresso nella rete Thread gia in corso");
    return false;
  }
  if (cfgRadioNo(RB_THREAD, err)) return false;      // modo aereo o rfkill
  size_t lunghezza = cfg.threadCodice.length();
  if (!threadCodiceValido(cfg.threadCodice.c_str(), lunghezza)) {
    err = tr("Codice di ingresso Thread non impostato");
    return false;
  }

  bool eraSpenta = !threadAccesoDentro();
  if (eraSpenta && !threadAccendiDentro(chi, false, err)) return false;
  if (!eraSpenta) drvThreadStacca();                               // il joiner vuole il protocollo Thread spento

  if (!drvThreadIngressoAvvia(cfg.threadCodice.c_str(), INGRESSO_PRODOTTO, VOS_CHIP, VOS_VERSION)) {
    if (eraSpenta) threadSpegniDentro("ingresso non avviato", chi ? chi : "");
    else riprendiRete();
    err = tr("Ingresso nella rete Thread non avviato");
    vlog("THREAD: ingresso non avviato");
    return false;
  }
  g_inCorso = true;
  g_eraSpenta = eraSpenta;
  g_inizio = drvMillis();
  snprintf(g_chi, sizeof g_chi, "%s", chi ? chi : "");
  hookLedIngresso(LED_IN_CORSO);
  vlog("THREAD: ingresso nella rete richiesto (%s)", g_chi);       // mai il codice
  auditEvent(AUD_INFO, "thread", trf("Richiesta di ingresso nella rete Thread (%s)", g_chi).c_str());
  return true;
}

// Torna alla rete di prima (Thread era gia acceso): solo se il canale del dataset e ammesso nel paese, come all'accensione.
static void riprendiRete() {
  ErrBuf errCanale;
  int canale = drvThreadCanaleAttivo();
  if (canale >= 0 && threadCanaleAmmesso(canale, errCanale)) drvThreadCollega();
}

// Fine del tentativo: LED, registri e stato della rete. riuscito = collegato alla rete nuova.
static void chiudi(bool riuscito, const char* motivo) {
  g_inCorso = false;
  snprintf(g_motivo, sizeof g_motivo, "%s", riuscito ? "" : motivo);
  hookLedIngresso(riuscito ? LED_RIUSCITO : LED_FALLITO);
  if (riuscito) {
    vlog("THREAD: ingresso nella rete riuscito");
    auditEvent(AUD_INFO, "thread", trf("Ingresso nella rete Thread riuscito (%s)", g_chi).c_str());
    return;
  }
  vlog("THREAD: ingresso nella rete fallito (%s)", motivo);
  auditEvent(AUD_INFO, "thread", trf("Ingresso nella rete Thread fallito: %s (%s)", motivo, g_chi).c_str());
  if (!threadAccesoDentro()) return;                               // spenta nel frattempo (modo aereo, sonno, Amministratore)
  if (g_eraSpenta) threadSpegniDentro("ingresso fallito", g_chi);
  else riprendiRete();
}

const char* threadIngressoMotivo() { return g_motivo; }

// Esiti del joiner documentati in openthread/joiner.h (otJoinerCallback, ESP-IDF 5.5.5): 8 = OT_ERROR_SECURITY,
// 23 = OT_ERROR_NOT_FOUND, 28 = OT_ERROR_RESPONSE_TIMEOUT. Gli altri numeri restano solo come codice.
static const char* erroreTesto(int erroreOt) {
  switch (erroreOt) {
    case 8:  return "codice di ingresso sbagliato";
    case 23: return "nessuna rete aperta all'ingresso trovata";
    case 28: return "la rete non ha risposto";
    default: return "ingresso rifiutato";
  }
}

void threadIngressoTickDentro() {
  if (!g_inCorso) return;
  if (!threadAccesoDentro()) {                                     // la pila si e fermata: il driver ha gia interrotto il tentativo
    chiudi(false, "rete Thread spenta");
    return;
  }
  int erroreOt = 0;
  ThreadIngressoEsito esito = drvThreadIngressoEsito(&erroreOt);
  if (esito == THREAD_INGRESSO_IN_CORSO) {
    if ((uint32_t)(drvMillis() - g_inizio) < INGRESSO_TETTO_MS) return;
    drvThreadIngressoFerma();
    chiudi(false, "tempo scaduto");
    return;
  }
  if (esito != THREAD_INGRESSO_RIUSCITO) {
    char motivo[64];
    snprintf(motivo, sizeof motivo, "%s (errore %d)", erroreTesto(erroreOt), erroreOt);   // numero di otError (openthread/error.h)
    chiudi(false, motivo);
    return;
  }
  // Riuscito: OpenThread ha salvato il dataset della rete. Ci si collega solo se il canale e ammesso nel paese.
  ErrBuf errCanale;
  if (!threadCanaleAmmesso(drvThreadCanaleAttivo(), errCanale)) {
    chiudi(false, "canale non ammesso nel paese");
    return;
  }
  if (!drvThreadCollega()) {
    chiudi(false, "collegamento non riuscito");
    return;
  }
  chiudi(true, "");
}
#endif
