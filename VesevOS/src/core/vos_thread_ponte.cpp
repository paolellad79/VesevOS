// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_ponte.cpp
// STRATO 2 (core): politica del PONTE tra la rete Thread e il Wi-Fi di casa (regole in vos_thread.h, sezione PONTE).
// La pila sta in drivers/vos_drv_thread_ponte.cpp.
#include "vos_thread.h"

#if VOS_WITH_THREAD_PONTE
#include "vos_thread_int.h"
#include "vos_config.h"
#include "vos_i18n.h"
#include "vos_log.h"
#include "vos_audit.h"
#include "../drivers/vos_drv_heap.h"
#include "../drivers/vos_drv_wifi.h"

// RAM interna prima di accendere il ponte (Thread gia acceso). Come per Thread (vos_thread.cpp): dopo l'accensione il blocco libero
// piu grande deve restare di almeno 30 KB (regola di architettura sotto carico). Il costo vero del ponte acceso NON e ancora misurato
// sulla scheda (statica: +9,7 KB, build di misura del 27/11/2026): soglie uguali a quelle di Thread, da rivedere dopo la misura.
#define PONTE_RAM_MINIMA    45000u
#define PONTE_BLOCCO_MINIMO 45000u

// Controlli prima di toccare la pila (blocco gia preso).
static bool permessoDentro(ErrBuf& err) {
  if (!threadAccesoDentro()) {
    err = tr("Rete Thread spenta: accendila prima del ponte");
    return false;
  }
  if (drvThreadPonteAttivo()) {
    err = tr("Ponte Thread gia acceso");
    return false;
  }
  if (threadIngressoInCorsoDentro()) {
    err = tr("Ingresso nella rete Thread in corso: riprova tra poco");
    return false;
  }
  if (drvWifiStaStatus() != DWS_CONNECTED) {
    err = tr("Ponte Thread: serve il Wi-Fi collegato alla rete di casa");
    return false;
  }
  if (!cfg.mdnsOn) {
    err = tr("Ponte Thread: serve il servizio mDNS acceso (Servizi)");
    return false;
  }
  if (drvHeapFree() < PONTE_RAM_MINIMA || drvHeapMaxBlock() < PONTE_BLOCCO_MINIMO) {
    err = tr("Ponte Thread: memoria insufficiente");
    return false;
  }
  return true;
}

bool threadPonteAccendi(const char* chi, ErrBuf& err) {
  VosLock lk(threadBlocco());
  if (!permessoDentro(err)) return false;
  if (!chi) chi = "";

  if (!drvThreadPonteAvvia()) {
    err = tr("Ponte Thread: accensione non riuscita");
    vlog("THREAD: ponte non acceso");
    return false;
  }
  vlog("THREAD: ponte acceso");
  auditEvent(AUD_INFO, "thread", trf("Ponte Thread acceso (%s)", chi).c_str());
  return true;
}

bool threadPonteSpegni(const char* chi, ErrBuf& err) {
  (void)err;
  VosLock lk(threadBlocco());
  if (!drvThreadPonteAttivo()) return true;                        // gia spento
  drvThreadPonteFerma();
  vlog("THREAD: ponte spento");
  auditEvent(AUD_INFO, "thread", trf("Ponte Thread spento (%s)", chi ? chi : "").c_str());
  return true;
}

bool threadPonteStato(ThreadPonteInfo& info) {
  VosLock lk(threadBlocco());
  return drvThreadPonteInfo(info);
}
#endif
