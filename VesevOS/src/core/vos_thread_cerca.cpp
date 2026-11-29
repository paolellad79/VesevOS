// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_cerca.cpp
// STRATO 2 (core): ricerca delle reti Thread vicine (VOS_WITH_THREAD_CERCA, C6 e H2). Regole in vos_thread.h;
// la pila sta in drivers/vos_drv_thread_cerca.cpp. Il ruolo lo controlla chi chiama.
#include "vos_thread.h"

#if VOS_WITH_THREAD_CERCA
#include "vos_thread_int.h"
#include "vos_i18n.h"
#include "vos_log.h"

bool threadCercaAvvia(const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  if (!threadAccesoDentro()) {
    err = tr("Thread spento: accendilo prima di cercare le reti");
    return false;
  }
  ThreadCercaAvvio a = drvThreadCercaAvvia();
  if (a == THREAD_CERCA_OCCUPATA) {
    err = tr("Ricerca delle reti Thread gia in corso (o ingresso con codice): riprova tra poco");
    return false;
  }
  if (a == THREAD_CERCA_NON_PRONTA) {
    err = tr("Thread spento: accendilo prima di cercare le reti");
    return false;
  }
  if (a != THREAD_CERCA_OK) {
    err = tr("Ricerca delle reti Thread non partita");
    return false;
  }
  vlog("THREAD: ricerca delle reti vicine (%s)", chi ? chi : "");
  return true;
}

int threadCercaEsito(ThreadReteVista* out, int max) {
  VosLock lk(threadBlocco());
  ThreadCercaStato s = drvThreadCercaStato(nullptr);
  if (s == THREAD_CERCA_IN_CORSO) return -1;
  if (s != THREAD_CERCA_FATTA) return -2;
  return drvThreadCercaLeggi(out, max);
}
#endif
