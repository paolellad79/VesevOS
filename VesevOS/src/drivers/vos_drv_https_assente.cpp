// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_https_assente.cpp
// STRATO 1 (driver): il contratto di vos_drv_https.h per le schede SENZA nessuna rete (VOS_WITH_CLIENT_HTTPS 0: oggi nessuna; era l'H2 senza Thread).
// Nessuna chiamata al client HTTP di ESP-IDF: ogni scaricamento risponde subito "collegamento non riuscito" e non tocca il buffer.
#include "vos_drv_https.h"
#if !VOS_WITH_CLIENT_HTTPS

DrvHttpsEsito drvHttpsScarica(const char*, char* buf, size_t cap, size_t& n, uint32_t, int& statoHttp) {
  n = 0;
  statoHttp = 0;
  if (cap > 0) buf[0] = 0;
  return HTTPS_E_COLLEGAMENTO;
}

DrvHttpsEsito drvHttpsBlocchi(const char*, uint8_t*, size_t, DrvHttpsBlocco, void*, uint32_t, uint32_t, int& statoHttp) {
  statoHttp = 0;
  return HTTPS_E_COLLEGAMENTO;
}

#endif  // !VOS_WITH_CLIENT_HTTPS
