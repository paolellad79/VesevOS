// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_thread_rete.cpp
// STRATO 1 (Driver): dati della rete Thread per le primitive delle app (VOS_WITH_THREAD_RETE, C6 e H2): vicini (figli e router), ping, voci di ingresso
// in attesa del commissario. Contratto in vos_drv_thread.h. API verificate negli header di ESP-IDF 5.5.5: openthread/thread_ftd.h
// (otThreadGetChildInfoByIndex, otThreadGetMaxRouterId, otThreadGetRouterInfo), openthread/thread.h (otThreadGetLeaderRouterId),
// openthread/netdata.h (otNetDataGetNextRoute, otExternalRouteConfig.mRloc16: chi fa da ponte), openthread/ping_sender.h (otPingSenderPing,
// attivo nella configurazione FTD di ESP-IDF: OPENTHREAD_CONFIG_PING_SENDER_ENABLE 1) e openthread/commissioner.h
// (otCommissionerGetNextJoinerInfo, otCommissionerRemoveJoiner). Il codice delle voci di ingresso (mPskd) non si copia mai.
#include "vos_drv_thread.h"

#if VOS_WITH_THREAD_RETE
#include <string.h>
#include <openthread/ip6.h>
#include <openthread/netdata.h>
#include <openthread/ping_sender.h>
#include <openthread/thread.h>
#include <openthread/thread_ftd.h>
#include "vos_drv_thread_int.h"

#define PING_RICHIESTE   3
#define PING_INTERVALLO  500               // ms tra una richiesta e l'altra
#define PING_ATTESA      2000              // ms di attesa dell'ultima risposta

// ---- vicini ----

static void copiaExt(uint8_t* dest, const otExtAddress& ext) { memcpy(dest, ext.m8, sizeof ext.m8); }

// Ponte = chi offre una rotta esterna nei dati di rete (openthread/netdata.h: otNetDataGetNextRoute, campo mRloc16).
static bool offreRotta(otInstance* ot, uint16_t rloc16) {
  otNetworkDataIterator it = OT_NETWORK_DATA_ITERATOR_INIT;
  otExternalRouteConfig r;
  while (otNetDataGetNextRoute(ot, &it, &r) == OT_ERROR_NONE) {
    if (r.mRloc16 == rloc16) return true;
  }
  return false;
}

// Capo = il router con l'id del capo (openthread/thread.h: otThreadGetLeaderRouterId). RLOC16 di un router: id << 10, figlio 0.
static bool eCapo(otInstance* ot, uint16_t rloc16) {
  bool router = (rloc16 & 0x1FF) == 0;
  return router && (rloc16 >> 10) == otThreadGetLeaderRouterId(ot);
}

static int aggiungiFigli(otInstance* ot, ThreadDispositivo* out, int n, int max) {
  uint16_t posti = otThreadGetMaxAllowedChildren(ot);
  for (uint16_t i = 0; i < posti && n < max; i++) {
    otChildInfo c;
    if (otThreadGetChildInfoByIndex(ot, i, &c) != OT_ERROR_NONE) continue;
    ThreadDispositivo& d = out[n++];
    copiaExt(d.ext, c.mExtAddress);
    d.rloc16 = c.mRloc16;
    d.tipo = THREAD_DISP_FIGLIO;
    d.qualita = c.mLinkQualityIn;
    d.rssi = c.mAverageRssi;
    d.costo = 0;
    d.eta = c.mAge;
  }
  return n;
}

static int aggiungiRouter(otInstance* ot, ThreadDispositivo* out, int n, int max) {
  uint16_t mio = otThreadGetRloc16(ot);
  uint8_t ultimo = otThreadGetMaxRouterId(ot);
  for (uint16_t id = 0; id <= ultimo && n < max; id++) {
    otRouterInfo r;
    if (otThreadGetRouterInfo(ot, id, &r) != OT_ERROR_NONE || !r.mAllocated) continue;
    if (r.mRloc16 == mio) continue;                                 // questa scheda non e un vicino
    ThreadDispositivo& d = out[n++];
    copiaExt(d.ext, r.mExtAddress);
    d.rloc16 = r.mRloc16;
    d.tipo = THREAD_DISP_ROUTER;
    d.qualita = r.mLinkEstablished ? r.mLinkQualityIn : 0;
    d.rssi = THREAD_RSSI_NULLO;
    d.costo = r.mPathCost;
    d.eta = r.mAge;
  }
  return n;
}

int drvThreadDispositivi(ThreadDispositivo* out, int max) {
  if (!out || max <= 0) return 0;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return 0;
  int n = 0;
  otDeviceRole ruolo = otThreadGetDeviceRole(ot);
  if (ruolo == OT_DEVICE_ROLE_ROUTER || ruolo == OT_DEVICE_ROLE_LEADER) n = aggiungiFigli(ot, out, n, max);
  if (ruolo != OT_DEVICE_ROLE_DISABLED && ruolo != OT_DEVICE_ROLE_DETACHED) n = aggiungiRouter(ot, out, n, max);
  for (int i = 0; i < n; i++) {
    out[i].capo = eCapo(ot, out[i].rloc16);
    out[i].ponte = offreRotta(ot, out[i].rloc16);
  }
  drvThreadLascia();
  return n;
}

bool drvThreadQuestaScheda(ThreadDispositivo& io) {
  memset(&io, 0, sizeof io);
  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;
  otDeviceRole ruolo = otThreadGetDeviceRole(ot);
  bool collegata = ruolo == OT_DEVICE_ROLE_CHILD || ruolo == OT_DEVICE_ROLE_ROUTER || ruolo == OT_DEVICE_ROLE_LEADER;
  if (collegata) {
    io.rloc16 = otThreadGetRloc16(ot);
    io.tipo = ruolo == OT_DEVICE_ROLE_CHILD ? THREAD_DISP_FIGLIO : THREAD_DISP_ROUTER;
    io.qualita = 3;
    io.rssi = THREAD_RSSI_NULLO;
    io.capo = ruolo == OT_DEVICE_ROLE_LEADER;
    io.ponte = offreRotta(ot, io.rloc16);
  }
  drvThreadLascia();
  return collegata;
}

uint16_t drvThreadRloc16() {
  otInstance* ot = drvThreadPrendi();
  if (!ot) return 0xFFFE;
  uint16_t r = otThreadGetRloc16(ot);
  drvThreadLascia();
  return r;
}

// ---- ping ----

static volatile uint8_t  g_pingStato = THREAD_PING_NIENTE;    // scritti nel task di OpenThread, letti dal web
static volatile uint16_t g_pingRloc = 0;
static volatile uint16_t g_pingInviati = 0;
static volatile uint16_t g_pingRicevuti = 0;
static volatile uint16_t g_pingMedio = 0;

// Fine del ping (task di OpenThread): le statistiche finali.
static void suPingFinito(const otPingSenderStatistics* st, void* contesto) {
  (void)contesto;
  g_pingInviati = st->mSentCount;
  g_pingRicevuti = st->mReceivedCount;
  g_pingMedio = st->mReceivedCount ? (uint16_t)(st->mTotalRoundTripTime / st->mReceivedCount) : 0;
  g_pingStato = THREAD_PING_FINITO;
}

// Indirizzo RLOC: prefisso mesh-local + 0000:00ff:fe00:<rloc16> (standard Thread).
static void indirizzoRloc(otInstance* ot, uint16_t rloc16, otIp6Address& a) {
  memset(&a, 0, sizeof a);
  const otMeshLocalPrefix* p = otThreadGetMeshLocalPrefix(ot);
  memcpy(a.mFields.m8, p->m8, 8);
  a.mFields.m8[11] = 0xff;
  a.mFields.m8[12] = 0xfe;
  a.mFields.m8[14] = (uint8_t)(rloc16 >> 8);
  a.mFields.m8[15] = (uint8_t)(rloc16 & 0xff);
}

bool drvThreadPingAvvia(uint16_t rloc16) {
  if (g_pingStato == THREAD_PING_IN_CORSO) return false;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;
  otPingSenderConfig c;
  memset(&c, 0, sizeof c);                                         // sorgente non indicata: la sceglie la pila
  indirizzoRloc(ot, rloc16, c.mDestination);
  c.mStatisticsCallback = suPingFinito;
  c.mCount = PING_RICHIESTE;
  c.mInterval = PING_INTERVALLO;
  c.mTimeout = PING_ATTESA;
  g_pingRloc = rloc16;
  g_pingInviati = 0;
  g_pingRicevuti = 0;
  g_pingMedio = 0;
  g_pingStato = THREAD_PING_IN_CORSO;
  bool ok = otPingSenderPing(ot, &c) == OT_ERROR_NONE;
  if (!ok) g_pingStato = THREAD_PING_NIENTE;
  drvThreadLascia();
  return ok;
}

void drvThreadPingEsito(ThreadPingEsito& e) {
  otInstance* ot = drvThreadPrendi();                              // le variabili le scrive il task di OpenThread con il blocco preso
  e.rloc16 = g_pingRloc;
  e.stato = g_pingStato;
  e.inviati = g_pingInviati;
  e.ricevuti = g_pingRicevuti;
  e.msMedio = g_pingMedio;
  if (ot) drvThreadLascia();
}

void drvThreadPingFerma() {
  if (g_pingStato != THREAD_PING_IN_CORSO) return;
  otInstance* ot = drvThreadPrendi();
  if (ot) {
    otPingSenderStop(ot);                                          // non chiama la funzione delle statistiche
    drvThreadLascia();
  }
  g_pingStato = THREAD_PING_NIENTE;
}

// ---- voci di ingresso in attesa (commissario) ----
#if VOS_WITH_THREAD_FINESTRA
#include <openthread/commissioner.h>

int drvThreadFinestraVoci(ThreadVoceIngresso* out, int max) {
  if (!out || max <= 0) return 0;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return 0;
  int n = 0;
  uint16_t it = 0;
  otJoinerInfo info;
  while (n < max && otCommissionerGetNextJoinerInfo(ot, &it, &info) == OT_ERROR_NONE) {
    ThreadVoceIngresso& v = out[n++];
    memset(&v, 0, sizeof v);
    if (info.mType == OT_JOINER_INFO_TYPE_EUI64) {
      v.tipo = THREAD_VOCE_EUI64;
      memcpy(v.id, info.mSharedId.mEui64.m8, sizeof v.id);
    } else {
      v.tipo = info.mType == OT_JOINER_INFO_TYPE_ANY ? THREAD_VOCE_QUALSIASI : THREAD_VOCE_DISCERNER;
    }
    v.secondi = (info.mExpirationTime + 999) / 1000;
  }
  memset(&info, 0, sizeof info);                                   // la copia locale conteneva il codice: si cancella
  drvThreadLascia();
  return n;
}

bool drvThreadFinestraTogli(const uint8_t* eui64) {
  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;
  otExtAddress a;
  if (eui64) memcpy(a.m8, eui64, sizeof a.m8);
  bool ok = otCommissionerRemoveJoiner(ot, eui64 ? &a : nullptr) == OT_ERROR_NONE;   // nullptr = la voce "qualsiasi dispositivo"
  drvThreadLascia();
  return ok;
}
#endif
#endif
