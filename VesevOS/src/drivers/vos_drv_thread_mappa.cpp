// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_thread_mappa.cpp
// STRATO 1 (Driver): mappa della rete Thread con la diagnostica dello standard ("mesh diagnostics") di OpenThread, solo C6.
// Contratto in vos_drv_thread.h. API verificata nell'header di ESP-IDF 5.5.5 openthread/mesh_diag.h: otMeshDiagDiscoverTopology
// (una risposta per router nel task di OpenThread: OT_ERROR_PENDING = ne arrivano altre, OT_ERROR_NONE = finita,
// OT_ERROR_RESPONSE_TIMEOUT = qualche router non ha risposto), otMeshDiagGetNextChildInfo, otMeshDiagCancel.
// Serve CONFIG_OPENTHREAD_BORDER_ROUTER: con il border routing OpenThread accende da solo OPENTHREAD_CONFIG_MESH_DIAG_ENABLE e
// OPENTHREAD_CONFIG_TMF_NETDIAG_CLIENT_ENABLE (boards/vos_dipendenze.h).
#include "vos_drv_thread.h"

#if VOS_WITH_THREAD_MAPPA
#include <stdlib.h>
#include <string.h>
#include <openthread/mesh_diag.h>
#include <openthread/thread.h>
#include "vos_drv_thread_int.h"

static_assert(THREAD_ROUTER_ID_N == OT_NETWORK_MAX_ROUTER_ID + 1, "THREAD_ROUTER_ID_N diverso da openthread/thread.h");

struct Mappa {
  ThreadMappaRouter router[THREAD_MAPPA_ROUTER_MAX];
  ThreadMappaFiglio figli[THREAD_MAPPA_FIGLI_MAX];
  uint8_t  nRouter;
  uint8_t  nFigli;
  uint16_t persi;
};

static Mappa*           g_mappa = nullptr;                    // presa alla prima scansione, poi riusata
static volatile uint8_t g_stato = THREAD_MAPPA_NIENTE;        // scritto nel task di OpenThread con il blocco preso

static void copiaFigli(otMeshDiagRouterInfo* info) {
  if (!info->mChildIterator) return;
  otMeshDiagChildInfo c;
  while (otMeshDiagGetNextChildInfo(info->mChildIterator, &c) == OT_ERROR_NONE) {
    if (g_mappa->nFigli >= THREAD_MAPPA_FIGLI_MAX) {
      g_mappa->persi++;
      continue;
    }
    ThreadMappaFiglio& f = g_mappa->figli[g_mappa->nFigli++];
    f.rloc16 = c.mRloc16;
    f.padre = info->mRouterId;
    f.qualita = c.mLinkQuality;
    f.questa = c.mIsThisDevice;
  }
}

static void copiaRouter(otMeshDiagRouterInfo* info) {
  if (g_mappa->nRouter >= THREAD_MAPPA_ROUTER_MAX) return;      // non succede: lo standard ne ammette 32
  ThreadMappaRouter& r = g_mappa->router[g_mappa->nRouter++];
  memcpy(r.ext, info->mExtAddress.m8, sizeof r.ext);
  r.rloc16 = info->mRloc16;
  r.id = info->mRouterId;
  r.questa = info->mIsThisDevice;
  r.capo = info->mIsLeader;
  r.ponte = info->mIsBorderRouter;
  memcpy(r.qualita, info->mLinkQualities, sizeof r.qualita);
  copiaFigli(info);
}

// Gira nel task di OpenThread (blocco gia preso).
static void suRouter(otError errore, otMeshDiagRouterInfo* info, void* contesto) {
  (void)contesto;
  if (info && g_mappa) copiaRouter(info);
  if (errore == OT_ERROR_PENDING) return;
  if (errore == OT_ERROR_NONE) g_stato = THREAD_MAPPA_FATTA;
  else if (errore == OT_ERROR_RESPONSE_TIMEOUT) g_stato = THREAD_MAPPA_PARZIALE;
  else g_stato = THREAD_MAPPA_ERRORE;
}

bool drvThreadMappaAvvia() {
  if (g_stato == THREAD_MAPPA_IN_CORSO) return false;
  if (!g_mappa) g_mappa = (Mappa*)calloc(1, sizeof(Mappa));
  if (!g_mappa) return false;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;
  g_mappa->nRouter = 0;
  g_mappa->nFigli = 0;
  g_mappa->persi = 0;
  otMeshDiagDiscoverConfig c;
  memset(&c, 0, sizeof c);
  c.mDiscoverIp6Addresses = false;
  c.mDiscoverChildTable = true;
  g_stato = THREAD_MAPPA_IN_CORSO;
  bool ok = otMeshDiagDiscoverTopology(ot, &c, suRouter, nullptr) == OT_ERROR_NONE;
  if (!ok) g_stato = THREAD_MAPPA_ERRORE;
  drvThreadLascia();
  return ok;
}

void drvThreadMappaFerma() {
  if (g_stato != THREAD_MAPPA_IN_CORSO) return;
  otInstance* ot = drvThreadPrendi();
  if (ot) {
    otMeshDiagCancel(ot);                                          // la funzione dei router non si chiama piu
    drvThreadLascia();
  }
  g_stato = THREAD_MAPPA_PARZIALE;
}

ThreadMappaStato drvThreadMappaStato(uint16_t* persi) {
  if (persi) *persi = g_mappa ? g_mappa->persi : 0;
  return (ThreadMappaStato)g_stato;
}

bool drvThreadMappaLeggi(void (*router)(void* ctx, const ThreadMappaRouter& r),
                         void (*figlio)(void* ctx, const ThreadMappaFiglio& f), void* ctx) {
  if (!g_mappa || !router || !figlio) return false;
  otInstance* ot = drvThreadPrendi();                              // il task di OpenThread scrive la mappa con il blocco preso
  if (!ot) return false;
  for (int i = 0; i < g_mappa->nRouter; i++) router(ctx, g_mappa->router[i]);
  for (int i = 0; i < g_mappa->nFigli; i++) figlio(ctx, g_mappa->figli[i]);
  drvThreadLascia();
  return true;
}
#endif
