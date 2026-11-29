// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_web_sonno.cpp
// Sonno: il server HTTPS (senza modalita di sonno) si ferma prima della radio; la checklist del sonno (vos_power.cpp) lo riaccende a rete pronta.
// Spostato senza cambiamenti da vos_web.cpp (1.8.37), per stare sotto le 500 righe.
#include "vos_web_int.h"
#if VOS_WITH_WEB   // senza rete (H2) niente server web: corpi vuoti in vos_web_assente.cpp
#include "vos_http_redirect_srv.h"

static bool g_webSospeso = false;

void webSospendi() {
  if (g_runHttpPort) {
    httpRedirectSrvStop();
    g_runHttpPort = 0;
  }
  if (!g_https || !g_tlsUp) return;
  g_https->stop();
  g_tlsUp = false;
  g_webSospeso = true;
  vlog("WEB: HTTPS fermato per il sonno");
}

void webRiprendi() {
  if (!g_webSospeso || !g_https) return;
  g_tlsUp = g_https->start() == ESP_OK;
  g_webSospeso = false;
  vlog("WEB: HTTPS %s dopo il sonno", g_tlsUp ? "ripartito" : "NON ripartito");
  if (g_tlsUp && cfg.httpOn && !g_runHttpPort) startHttpRedirect(cfg.httpPort);
}
#endif
