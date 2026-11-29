// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_web_assente.cpp
// Il contratto di vos_web.h per le schede SENZA rete (VOS_WITH_WEB 0, oggi l'ESP32-H2): il server web non c'e.
// Ogni funzione non fa nulla: HTTPS risulta "non in funzione", i percorsi "niente da registrare", la pagina "mai usata".
// Il servizio di avvio "web" (core/vos_boot.cpp) chiama webInit() tramite il gancio: qui non fa nulla.
#include "vos_web_int.h"
#if !VOS_WITH_WEB

void webInit() {}

bool webRotte() {
  return true;     // niente percorsi da registrare: per la guida e come se fossero gia tutti dentro
}

void webStart() {}
void webSospendi() {}
void webRiprendi() {}
void webAllowFirstPass() {}

bool webHttpsUp() {
  return false;
}

void webTrimIdle() {}

uint32_t webIdleSec() {
  return 0xFFFFFFFFUL;   // come il gancio vuoto (core/vos_hooks.h): nessuno usa la pagina
}

#endif  // !VOS_WITH_WEB
