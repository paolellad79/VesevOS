// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_nuova.cpp
// STRATO 2 (core): politica della RETE THREAD NUOVA (regole in vos_thread.h, sezione RETE NUOVA). La pila sta in drivers/vos_drv_thread.
#include "vos_thread.h"

#if VOS_WITH_THREAD_RETE_NUOVA
#include <string.h>
#include "vos_thread_int.h"
#include "vos_thread_codice.h"    // threadNomeReteValido (formato del nome, condiviso con la modalita Thread)
#include "vos_config.h"
#include "vos_i18n.h"
#include "vos_log.h"
#include "vos_audit.h"

// Controlli prima di toccare la pila (blocco gia preso).
static bool permessaDentro(const char* nome, ErrBuf& err) {
  if (!threadAccesoDentro()) {
    err = tr("Rete Thread spenta: accendila prima di creare una rete nuova");
    return false;
  }
  if (threadIngressoInCorsoDentro()) {
    err = tr("Ingresso nella rete Thread in corso: riprova tra poco");
    return false;
  }
  if (!cfg.threadRouter) {
    err = tr("Per creare una rete nuova la scheda deve poter fare da router: abilita prima il router");
    return false;
  }
  if (!threadNomeReteValido(nome)) {
    err.setf(tr("Nome della rete Thread: da 1 a %d caratteri semplici (lettere senza accenti, cifre, segni), senza spazi ai lati"),
             THREAD_NOME_RETE_MAX);
    return false;
  }
  return true;
}

bool threadReteNuova(const char* nome, const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  if (!permessaDentro(nome, err)) return false;
  if (!chi) chi = "";

#if VOS_WITH_THREAD_FINESTRA
  threadFinestraChiudiDentro("rete nuova", chi);                   // la finestra era della rete vecchia
#endif
  drvThreadStacca();                                               // il dataset attivo si cambia a protocollo spento
  int canale = -1;
  if (!drvThreadReteNuova(nome, threadMascheraCanali(), &canale)) {
    err = tr("Rete Thread nuova non creata: la rete salvata resta quella di prima");
    vlog("THREAD: rete nuova non creata");
    if (!drvThreadCollega()) vlog("THREAD: collegamento alla rete non riuscito");   // senza rete salvata resta staccato
    return false;
  }

  vlog("THREAD: rete nuova \"%s\" sul canale %d", nome, canale);   // mai la chiave
  auditEvent(AUD_INFO, "thread", trf("Rete Thread nuova \"%s\" creata (%s)", nome, chi).c_str());
  if (!drvThreadCollega()) vlog("THREAD: collegamento alla rete non riuscito");
  return true;
}
#endif
