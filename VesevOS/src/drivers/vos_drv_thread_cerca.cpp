// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_thread_cerca.cpp
// STRATO 1 (Driver): ricerca delle reti Thread vicine con la "MLE Discovery" di OpenThread (C6 e H2). Contratto in vos_drv_thread.h.
// API verificata nell'header di ESP-IDF 5.5.5 openthread/thread.h: otThreadDiscover (una chiamata della funzione per ogni risposta,
// poi una con nullptr quando la ricerca e finita; OT_ERROR_INVALID_STATE = IPv6 spento, OT_ERROR_BUSY = ricerca gia in corso),
// otThreadIsDiscoverInProgress; risultato otActiveScanResult in openthread/link.h. "ingresso": dati di guida non vuoti
// (stessa regola di SteeringData::IsEmpty in src/core/meshcop/steering_data.hpp: lunghezza 1-16 e almeno un bit acceso).
#include "vos_drv_thread.h"

#if VOS_WITH_THREAD_CERCA
#include <stdlib.h>
#include <string.h>
#include <openthread/link.h>
#include <openthread/thread.h>
#include "vos_drv_thread_int.h"

#define PAN_TUTTE 0xFFFF                                     // PAN di broadcast (Mac::kPanIdBroadcast, src/core/mac/mac_types.hpp)

struct Ricerca {
  ThreadReteVista reti[THREAD_CERCA_MAX];
  uint8_t         pan[THREAD_CERCA_MAX][OT_EXT_PAN_ID_SIZE];   // PAN esteso: distingue le reti (piu router = una voce)
  uint8_t         n;
  uint16_t        perse;
};

static Ricerca*         g_ricerca = nullptr;                // presa alla prima ricerca, poi riusata (circa 0,6 KB)
static volatile uint8_t g_stato = THREAD_CERCA_NIENTE;      // scritto nel task di OpenThread con il blocco preso

static bool guidaAperta(const otSteeringData& g) {
  if (g.mLength == 0 || g.mLength > OT_STEERING_DATA_MAX_LENGTH) return false;
  for (uint8_t i = 0; i < g.mLength; i++) {
    if (g.m8[i] != 0) return true;
  }
  return false;
}

static int cercaRete(const uint8_t* pan) {
  for (int i = 0; i < g_ricerca->n; i++) {
    if (memcmp(g_ricerca->pan[i], pan, OT_EXT_PAN_ID_SIZE) == 0) return i;
  }
  return -1;
}

static void nuovaRete(const otActiveScanResult* r) {
  if (g_ricerca->n >= THREAD_CERCA_MAX) {
    g_ricerca->perse++;
    return;
  }
  int i = g_ricerca->n++;
  memcpy(g_ricerca->pan[i], r->mExtendedPanId.m8, OT_EXT_PAN_ID_SIZE);
  ThreadReteVista& v = g_ricerca->reti[i];
  memset(&v, 0, sizeof v);
  memcpy(v.nome, r->mNetworkName.m8, THREAD_NOME_RETE_MAX);   // il nome di OpenThread ha gia lo zero finale; qui resta comunque
  v.canale = r->mChannel;
  v.pan = r->mPanId;
  v.rssi = r->mRssi;
  v.lqi = r->mLqi;
  v.ingresso = guidaAperta(r->mSteeringData);
}

// Gira nel task di OpenThread (blocco gia preso). risultato nullptr = ricerca finita.
static void suRisposta(otActiveScanResult* risultato, void* contesto) {
  (void)contesto;
  if (!risultato) {
    g_stato = THREAD_CERCA_FATTA;
    return;
  }
  if (!g_ricerca) return;
  int i = cercaRete(risultato->mExtendedPanId.m8);
  if (i < 0) {
    nuovaRete(risultato);
    return;
  }
  ThreadReteVista& v = g_ricerca->reti[i];                         // stessa rete, altro router: si tiene il segnale migliore
  if (risultato->mRssi > v.rssi) {
    v.rssi = risultato->mRssi;
    v.lqi = risultato->mLqi;
  }
  if (guidaAperta(risultato->mSteeringData)) v.ingresso = true;
}

ThreadCercaAvvio drvThreadCercaAvvia() {
  if (!g_ricerca) g_ricerca = (Ricerca*)calloc(1, sizeof(Ricerca));
  if (!g_ricerca) return THREAD_CERCA_FALLITA;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return THREAD_CERCA_NON_PRONTA;
  ThreadCercaAvvio esito = THREAD_CERCA_OK;
  if (otThreadIsDiscoverInProgress(ot)) {
    esito = THREAD_CERCA_OCCUPATA;
  } else {
    g_ricerca->n = 0;
    g_ricerca->perse = 0;
    g_stato = THREAD_CERCA_IN_CORSO;
    // canali 0 = quelli ammessi; PAN broadcast = tutte le reti; niente flag joiner: rispondono anche le reti senza finestra aperta
    otError e = otThreadDiscover(ot, 0, PAN_TUTTE, false, false, suRisposta, nullptr);
    if (e != OT_ERROR_NONE) g_stato = THREAD_CERCA_ERRORE;
    if (e == OT_ERROR_BUSY) esito = THREAD_CERCA_OCCUPATA;
    else if (e == OT_ERROR_INVALID_STATE) esito = THREAD_CERCA_NON_PRONTA;
    else if (e != OT_ERROR_NONE) esito = THREAD_CERCA_FALLITA;
  }
  drvThreadLascia();
  return esito;
}

// Pila fermata durante la ricerca: la funzione finale non arriva piu, la ricerca vale come errore.
ThreadCercaStato drvThreadCercaStato(uint16_t* perse) {
  if (perse) *perse = g_ricerca ? g_ricerca->perse : 0;
  if (g_stato == THREAD_CERCA_IN_CORSO && !drvThreadAvviata()) g_stato = THREAD_CERCA_ERRORE;
  return (ThreadCercaStato)g_stato;
}

int drvThreadCercaLeggi(ThreadReteVista* out, int max) {
  if (!g_ricerca || !out || max <= 0) return 0;
  otInstance* ot = drvThreadPrendi();                              // il task di OpenThread scrive le reti con il blocco preso
  if (!ot) return 0;
  int n = g_ricerca->n < max ? g_ricerca->n : max;
  memcpy(out, g_ricerca->reti, sizeof(ThreadReteVista) * n);
  drvThreadLascia();
  return n;
}
#endif
