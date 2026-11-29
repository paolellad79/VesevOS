// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_finestra.cpp
// STRATO 2 (core): politica della FINESTRA DI INGRESSO lato rete (commissioner), solo C6. Regole in vos_thread.h;
// la pila sta in drivers/vos_drv_thread_ingresso.cpp. Il codice lo passa chi apre: resta in RAM solo finche la finestra
// diventa attiva (la petizione dura pochi secondi), poi si cancella. Mai nei registri.
#include "vos_thread.h"

#if VOS_WITH_THREAD_FINESTRA
#include <stdio.h>
#include <string.h>
#include "vos_thread_int.h"
#include "vos_thread_codice.h"
#include "vos_i18n.h"
#include "vos_log.h"
#include "vos_audit.h"
#include "../drivers/vos_drv_time.h"

#define FINESTRA_PETIZIONE_MS 30000u       // tempo massimo per diventare commissario della rete
#define FINESTRA_CHI_MAX      24

static bool     g_aperta = false;          // finestra chiesta e non ancora chiusa
static bool     g_attesa = false;          // petizione in corso: il codice aspetta in g_codice
static char     g_codice[THREAD_CODICE_MAX + 1] = "";
static uint32_t g_inizio = 0;
static uint32_t g_durataMs = 0;
static char     g_chi[FINESTRA_CHI_MAX + 1] = "";

static void cancellaCodice() {
  memset(g_codice, 0, sizeof g_codice);
  g_attesa = false;
}

// Chiude tutto (blocco gia preso): commissario fermo, codice cancellato, registri.
static void chiudiDentro(const char* motivo, const char* chi) {
  if (!g_aperta) return;
  if (threadAccesoDentro()) drvThreadFinestraFerma();
  cancellaCodice();
  g_aperta = false;
  vlog("THREAD: finestra di ingresso chiusa (%s)", motivo);
  auditEvent(AUD_INFO, "thread", trf("Finestra di ingresso Thread chiusa: %s (%s)", motivo, chi).c_str());
}

static bool collegata() {
  ThreadRuolo r = drvThreadRuolo();
  return r == THREAD_RUOLO_FIGLIO || r == THREAD_RUOLO_ROUTER || r == THREAD_RUOLO_CAPO;
}

bool threadFinestraApri(int minuti, const char* codice, const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  if (g_aperta) {
    err = tr("Finestra di ingresso Thread gia aperta");
    return false;
  }
  if (!threadAccesoDentro() || !collegata()) {
    err = tr("Rete Thread non collegata: la finestra di ingresso si apre solo da una scheda gia nella rete");
    return false;
  }
  if (minuti < THREAD_FINESTRA_MIN_MINUTI || minuti > THREAD_FINESTRA_MAX_MINUTI) {
    err.setf(tr("Finestra di ingresso Thread: da %d a %d minuti"), THREAD_FINESTRA_MIN_MINUTI, THREAD_FINESTRA_MAX_MINUTI);
    return false;
  }
  size_t lunghezza = codice ? strlen(codice) : 0;
  if (!threadCodiceValido(codice, lunghezza)) {
    err.setf(tr("Codice di ingresso Thread: da %d a %d caratteri, cifre e lettere maiuscole senza I, O, Q, Z"),
             THREAD_CODICE_MIN, THREAD_CODICE_MAX);
    return false;
  }
  if (!drvThreadFinestraAvvia()) {
    err = tr("Finestra di ingresso Thread non aperta");
    return false;
  }
  memcpy(g_codice, codice, lunghezza + 1);
  g_aperta = true;
  g_attesa = true;
  g_inizio = drvMillis();
  g_durataMs = (uint32_t)minuti * 60000u;
  snprintf(g_chi, sizeof g_chi, "%s", chi ? chi : "");
  vlog("THREAD: finestra di ingresso aperta per %d minuti", minuti);   // mai il codice
  auditEvent(AUD_INFO, "thread", trf("Finestra di ingresso Thread aperta per %d minuti (%s)", minuti, g_chi).c_str());
  return true;
}

void threadFinestraChiudiDentro(const char* motivo, const char* chi) { chiudiDentro(motivo, chi ? chi : ""); }

bool threadFinestraChiudi(const char* chi, ErrBuf& err) {
  (void)err;
  VosLock lk(threadBlocco());
  chiudiDentro("richiesto", chi ? chi : "");
  return true;
}

ThreadFinestraStato threadFinestraStato(int* secondiRimasti, uint32_t* entrati) {
  VosLock lk(threadBlocco());
  if (secondiRimasti) *secondiRimasti = 0;
  if (entrati) *entrati = drvThreadFinestraEntrati();
  if (!g_aperta) return THREAD_FINESTRA_SPENTA;
  uint32_t passati = drvMillis() - g_inizio;
  if (secondiRimasti && passati < g_durataMs) *secondiRimasti = (int)((g_durataMs - passati + 999) / 1000);
  return g_attesa ? THREAD_FINESTRA_RICHIESTA : THREAD_FINESTRA_ATTIVA;
}

// Dal loop (blocco preso): finestra attiva -> si aggiunge la voce "qualsiasi dispositivo" con il codice; scadenza; rete spenta.
void threadFinestraTickDentro() {
  if (!g_aperta) return;
  if (!threadAccesoDentro()) {
    chiudiDentro("rete Thread spenta", g_chi);
    return;
  }
  uint32_t passati = drvMillis() - g_inizio;
  if (passati >= g_durataMs) {
    chiudiDentro("tempo scaduto", g_chi);
    return;
  }
  if (!g_attesa) {
    if (drvThreadFinestraStato() == THREAD_FINESTRA_SPENTA) chiudiDentro("la rete ha tolto il commissario", g_chi);
    return;
  }
  ThreadFinestraStato s = drvThreadFinestraStato();
  if (s == THREAD_FINESTRA_ATTIVA) {
    uint32_t secondi = (g_durataMs - passati + 999) / 1000;     // la voce scade da sola in OpenThread alla fine della finestra
    bool ok = drvThreadFinestraAggiungi(g_codice, secondi);
    cancellaCodice();
    if (!ok) chiudiDentro("voce di ingresso non aggiunta", g_chi);
    else vlog("THREAD: finestra di ingresso attiva");
    return;
  }
  if (s == THREAD_FINESTRA_SPENTA || passati >= FINESTRA_PETIZIONE_MS) chiudiDentro("la rete non ha accettato il commissario", g_chi);
}
#endif
