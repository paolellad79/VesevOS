// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_rete.cpp
// STRATO 2 (core): primitive della rete Thread per le app (VOS_WITH_THREAD_RETE, C6 e H2): vicini, nomi locali, ping, voci di ingresso in attesa;
// e primitiva della mappa della rete (VOS_WITH_THREAD_MAPPA, indipendente: la mostrera un'app).
// Regole in vos_thread.h; la pila sta in drivers/vos_drv_thread_rete.cpp e vos_drv_thread_mappa.cpp. Il ruolo lo controlla chi chiama.
#include "vos_thread.h"

#if VOS_WITH_THREAD_RETE || VOS_WITH_THREAD_MAPPA
#include <stdio.h>
#include <string.h>
#include "vos_thread_int.h"
#include "vos_thread_nomi.h"
#include "vos_config.h"
#include "vos_i18n.h"
#include "vos_log.h"
#include "vos_audit.h"
#include "../drivers/vos_drv_time.h"

#if VOS_WITH_THREAD_RETE
static bool     g_pingAttivo = false;      // ping partito da qui e non ancora visto finire
static uint32_t g_pingInizio = 0;
#endif
#if VOS_WITH_THREAD_MAPPA
static bool     g_mappaAttiva = false;     // scansione partita da qui e non ancora vista finire
static uint32_t g_mappaInizio = 0;
#endif

static bool collegata() {
  ThreadRuolo r = drvThreadRuolo();
  return r == THREAD_RUOLO_FIGLIO || r == THREAD_RUOLO_ROUTER || r == THREAD_RUOLO_CAPO;
}

#if VOS_WITH_THREAD_RETE
// ---- vicini e nomi ----

int threadDispositivi(ThreadDispositivo* out, int max) {
  VosLock lk(threadBlocco());
  if (!threadAccesoDentro()) return 0;
  return drvThreadDispositivi(out, max);
}

bool threadQuestaScheda(ThreadDispositivo& io) {
  VosLock lk(threadBlocco());
  if (!threadAccesoDentro()) return false;
  return drvThreadQuestaScheda(io);
}

// Copia sotto il blocco: la tabella dei nomi puo cambiare mentre un'app la legge.
void threadNomeLeggi(const uint8_t* ext, char* out, size_t cap) {
  if (!out || !cap) return;
  out[0] = 0;
  if (!ext) return;
  char hex[THREAD_EXT_HEX];
  threadExtInHex(ext, hex);
  VosLock lk(threadBlocco());
  snprintf(out, cap, "%s", threadNome(hex));
}

bool threadNomeImposta(const char* extHex, const char* nome, const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  char vecchio[THREAD_NOME_MAX + 1];
  snprintf(vecchio, sizeof vecchio, "%s", threadNome(extHex));
  ThreadNomeErr e = threadNomeMetti(extHex, nome);
  if (e == THREAD_NOME_INDIRIZZO) {
    err = tr("Indirizzo del dispositivo non valido");
    return false;
  }
  if (e == THREAD_NOME_TESTO) {
    err.setf(tr("Nome non valido: al massimo %d byte, senza spazi ai lati e senza caratteri speciali come < e >"), THREAD_NOME_MAX);
    return false;
  }
  if (e == THREAD_NOME_PIENO) {
    err.setf(tr("Al massimo %d dispositivi con un nome: togline uno"), THREAD_NOMI_MAX);
    return false;
  }
  cfgSetOrigin(chi ? chi : "thread");
  if (!cfgSave()) {                                                // non salvato: si torna a com'era
    threadNomeMetti(extHex, vecchio);
    err = tr("Salvataggio della configurazione fallito");
    return false;
  }
  return true;
}

// ---- ping ----

bool threadPingAvvia(int rloc16, const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  if (!threadAccesoDentro() || !collegata()) {
    err = tr("Rete Thread non collegata");
    return false;
  }
  if (rloc16 < 0 || rloc16 > 0xFFFD) {
    err = tr("Dispositivo non valido");
    return false;
  }
  if (!drvThreadPingAvvia((uint16_t)rloc16)) {
    err = tr("Ping non partito: forse ce n'e gia uno in corso");
    return false;
  }
  g_pingInizio = drvMillis();
  g_pingAttivo = true;
  vlog("THREAD: ping a %04x (%s)", rloc16, chi ? chi : "");
  return true;
}

void threadPingLeggi(ThreadPingEsito& e) {
  VosLock lk(threadBlocco());
  drvThreadPingEsito(e);
}

// ---- voci di ingresso in attesa ----
#if VOS_WITH_THREAD_FINESTRA
int threadFinestraVoci(ThreadVoceIngresso* out, int max) {
  VosLock lk(threadBlocco());
  if (!threadAccesoDentro() || drvThreadFinestraStato() != THREAD_FINESTRA_ATTIVA) return 0;
  return drvThreadFinestraVoci(out, max);
}

static int cifra(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

bool threadFinestraAnnulla(const char* idHex, const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  if (!threadAccesoDentro() || drvThreadFinestraStato() != THREAD_FINESTRA_ATTIVA) {
    err = tr("Finestra di ingresso Thread non attiva");
    return false;
  }
  uint8_t id[8];
  bool qualsiasi = !idHex || !idHex[0];
  if (!qualsiasi) {
    if (!threadExtValido(idHex)) {
      err = tr("Indirizzo del dispositivo non valido");
      return false;
    }
    for (int i = 0; i < 8; i++) id[i] = (uint8_t)(cifra(idHex[i * 2]) * 16 + cifra(idHex[i * 2 + 1]));
  }
  if (!drvThreadFinestraTogli(qualsiasi ? nullptr : id)) {
    err = tr("Ingresso in attesa non trovato");
    return false;
  }
  auditEvent(AUD_INFO, "thread", trf("Ingresso Thread in attesa annullato (%s)", chi ? chi : "").c_str());
  ThreadVoceIngresso v[1];
  if (drvThreadFinestraVoci(v, 1) == 0) threadFinestraChiudiDentro("nessun ingresso in attesa", chi);   // la finestra non serve piu
  return true;
}
#endif
#endif  // VOS_WITH_THREAD_RETE

// ---- mappa ----
#if VOS_WITH_THREAD_MAPPA
bool threadMappaAvvia(const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  if (!threadAccesoDentro() || !collegata()) {
    err = tr("Rete Thread non collegata");
    return false;
  }
  if (drvThreadMappaStato(nullptr) == THREAD_MAPPA_IN_CORSO) {
    err = tr("Scansione della rete Thread gia in corso");
    return false;
  }
  if (!drvThreadMappaAvvia()) {
    err = tr("Scansione della rete Thread non partita");
    return false;
  }
  g_mappaInizio = drvMillis();
  g_mappaAttiva = true;
  vlog("THREAD: scansione della rete (%s)", chi ? chi : "");
  return true;
}

ThreadMappaStato threadMappaStato(uint16_t* persi) {
  VosLock lk(threadBlocco());
  return drvThreadMappaStato(persi);
}

bool threadMappaLeggi(void (*router)(void* ctx, const ThreadMappaRouter& r),
                      void (*figlio)(void* ctx, const ThreadMappaFiglio& f), void* ctx) {
  VosLock lk(threadBlocco());
  if (!threadAccesoDentro()) return false;
  return drvThreadMappaLeggi(router, figlio, ctx);
}
#endif

// Dal loop (blocco preso): tetti di tempo; con Thread spento niente resta "in corso".
// Si guarda solo se qualcosa e partito da qui: niente blocco di OpenThread a ogni giro.
void threadReteTickDentro() {
#if VOS_WITH_THREAD_RETE
  if (g_pingAttivo) {
    ThreadPingEsito p;
    drvThreadPingEsito(p);
    bool scaduto = !threadAccesoDentro() || drvMillis() - g_pingInizio >= THREAD_PING_TETTO_MS;
    if (p.stato != THREAD_PING_IN_CORSO) g_pingAttivo = false;
    else if (scaduto) {
      drvThreadPingFerma();
      g_pingAttivo = false;
    }
  }
#endif
#if VOS_WITH_THREAD_MAPPA
  if (g_mappaAttiva) {
    bool scaduta = !threadAccesoDentro() || drvMillis() - g_mappaInizio >= THREAD_MAPPA_TETTO_MS;
    if (drvThreadMappaStato(nullptr) != THREAD_MAPPA_IN_CORSO) g_mappaAttiva = false;
    else if (scaduta) {
      drvThreadMappaFerma();
      g_mappaAttiva = false;
    }
  }
#endif
}
#endif
