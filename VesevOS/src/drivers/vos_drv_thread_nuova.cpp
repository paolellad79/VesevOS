// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_thread_nuova.cpp
// STRATO 1 (Driver): crea una rete Thread nuova con OpenThread di ESP-IDF 5.5.5. Contratto in vos_drv_thread.h (sezione RETE NUOVA).
// Verificato nei sorgenti di ESP-IDF 5.5.5: otDatasetCreateNewNetwork (src/core/meshcop/dataset.cpp, Info::GenerateRandom) sceglie il
// canale tra quelli preferiti e supportati, e mette di suo il nome "OpenThread-xxxx": qui si sostituisce con il nome scelto.
#include "vos_drv_thread.h"
#include "vos_drv_thread_int.h"

#if VOS_WITH_THREAD_RETE_NUOVA
#include <string.h>
#include <openthread/dataset.h>
#include <openthread/dataset_ftd.h>

static bool canaleNellaMaschera(const otOperationalDataset& ds, uint32_t maschera) {
  if (!ds.mComponents.mIsChannelPresent || ds.mChannel > 31) return false;
  return (maschera & (1u << ds.mChannel)) != 0;
}

bool drvThreadReteNuova(const char* nome, uint32_t canaliAmmessi, int* canale) {
  size_t lunghezza = nome ? strlen(nome) : 0;
  if (lunghezza == 0 || lunghezza > THREAD_NOME_RETE_MAX) return false;

  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;

  otOperationalDataset ds;
  memset(&ds, 0, sizeof ds);
  bool ok = otDatasetCreateNewNetwork(ot, &ds) == OT_ERROR_NONE;
  ok = ok && canaleNellaMaschera(ds, canaliAmmessi);
  if (ok) {
    memset(&ds.mNetworkName, 0, sizeof ds.mNetworkName);
    memcpy(ds.mNetworkName.m8, nome, lunghezza);
    ds.mComponents.mIsNetworkNamePresent = true;
    ok = otDatasetSetActive(ot, &ds) == OT_ERROR_NONE;
  }
  if (ok && canale) *canale = ds.mChannel;
  drvThreadLascia();

  memset(&ds, 0, sizeof ds);                                       // la chiave di rete non resta nella pila del task
  return ok;
}
#endif
