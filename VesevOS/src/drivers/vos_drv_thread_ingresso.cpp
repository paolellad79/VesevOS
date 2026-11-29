// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_thread_ingresso.cpp
// STRATO 1 (Driver): ingresso in una rete Thread ("joiner") e finestra di ingresso lato rete ("commissioner") sopra OpenThread
// di ESP-IDF 5.5.5. Contratto in vos_drv_thread.h. API verificate negli header openthread/joiner.h e openthread/commissioner.h;
// le opzioni CONFIG_OPENTHREAD_JOINER e CONFIG_OPENTHREAD_COMMISSIONER stanno in idf/sdkconfig.defaults.<chip>.
// Il CODICE DI INGRESSO e un segreto: qui non si scrive mai nei registri; le copie temporanee si cancellano.
#include "vos_drv_thread.h"

#if VOS_WITH_THREAD_INGRESSO || VOS_WITH_THREAD_FINESTRA
#include <string.h>
#include <openthread/ip6.h>
#include <openthread/thread.h>
#include "vos_drv_thread_int.h"
#endif

// ---- ingresso (joiner) ----
#if VOS_WITH_THREAD_INGRESSO
#include <openthread/joiner.h>

static volatile uint8_t g_esito = THREAD_INGRESSO_NIENTE;   // scritto nel task di OpenThread, letto dal loop
static volatile int     g_erroreOt = 0;

// Gira nel task di OpenThread (blocco gia preso). Riuscito: OpenThread ha gia salvato il dataset della rete come attivo.
static void suIngressoFinito(otError errore, void* contesto) {
  (void)contesto;
  g_erroreOt = (int)errore;
  g_esito = errore == OT_ERROR_NONE ? THREAD_INGRESSO_RIUSCITO : THREAD_INGRESSO_FALLITO;
}

bool drvThreadIngressoAvvia(const char* codice, const char* prodotto, const char* modello, const char* versione) {
  if (!codice || !codice[0]) return false;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;
  bool ok = otThreadGetDeviceRole(ot) == OT_DEVICE_ROLE_DISABLED;   // il protocollo Thread deve essere spento
  ok = ok && otIp6SetEnabled(ot, true) == OT_ERROR_NONE;
  if (ok) {
    g_erroreOt = 0;
    g_esito = THREAD_INGRESSO_IN_CORSO;
    otError e = otJoinerStart(ot, codice, nullptr, prodotto, modello, versione, nullptr, suIngressoFinito, nullptr);
    if (e != OT_ERROR_NONE) {
      g_erroreOt = (int)e;
      g_esito = THREAD_INGRESSO_NIENTE;
      ok = false;
    }
  }
  drvThreadLascia();
  return ok;
}

void drvThreadIngressoFerma() {
  if (g_esito != THREAD_INGRESSO_IN_CORSO) return;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return;
  otJoinerStop(ot);                                               // non chiama la funzione dell'esito
  drvThreadLascia();
  g_esito = THREAD_INGRESSO_NIENTE;
}

ThreadIngressoEsito drvThreadIngressoEsito(int* erroreOt) {
  if (erroreOt) *erroreOt = g_erroreOt;
  return (ThreadIngressoEsito)g_esito;
}
#endif

// ---- finestra di ingresso lato rete (commissioner) ----
#if VOS_WITH_THREAD_FINESTRA
#include <openthread/commissioner.h>

static volatile uint32_t g_entrati = 0;

// Gira nel task di OpenThread. Conta solo i dispositivi entrati; joinerInfo contiene il codice: non si legge e non si scrive.
static void suEventoIngresso(otCommissionerJoinerEvent evento, const otJoinerInfo* info, const otExtAddress* id, void* contesto) {
  (void)info;
  (void)id;
  (void)contesto;
  if (evento == OT_COMMISSIONER_JOINER_FINALIZE) g_entrati = g_entrati + 1;
}

bool drvThreadFinestraAvvia() {
  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;
  otError e = otCommissionerStart(ot, nullptr, suEventoIngresso, nullptr);
  drvThreadLascia();
  if (e == OT_ERROR_NONE) g_entrati = 0;
  return e == OT_ERROR_NONE || e == OT_ERROR_ALREADY;
}

bool drvThreadFinestraAggiungi(const char* codice, uint32_t secondi) {
  if (!codice || !codice[0] || secondi == 0) return false;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;
  bool ok = otCommissionerAddJoiner(ot, nullptr, codice, secondi) == OT_ERROR_NONE;   // nullptr = qualsiasi dispositivo
  drvThreadLascia();
  return ok;
}

void drvThreadFinestraFerma() {
  otInstance* ot = drvThreadPrendi();
  if (!ot) return;
  if (otCommissionerGetState(ot) != OT_COMMISSIONER_STATE_DISABLED) otCommissionerStop(ot);
  drvThreadLascia();
}

ThreadFinestraStato drvThreadFinestraStato() {
  otInstance* ot = drvThreadPrendi();
  if (!ot) return THREAD_FINESTRA_SPENTA;
  otCommissionerState s = otCommissionerGetState(ot);
  drvThreadLascia();
  if (s == OT_COMMISSIONER_STATE_ACTIVE) return THREAD_FINESTRA_ATTIVA;
  if (s == OT_COMMISSIONER_STATE_PETITION) return THREAD_FINESTRA_RICHIESTA;
  return THREAD_FINESTRA_SPENTA;
}

uint32_t drvThreadFinestraEntrati() { return g_entrati; }
#endif
