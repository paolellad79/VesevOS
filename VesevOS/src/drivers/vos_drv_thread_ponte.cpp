// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_thread_ponte.cpp
// STRATO 1 (Driver): PONTE tra la rete Thread e il Wi-Fi di casa (border router con NAT64) con ESP-IDF 5.5.5. Contratto in vos_drv_thread.h.
// Avvio come examples/openthread/ot_common_components/ot_examples_br (ot_br_init): dopo esp_openthread_start, con il blocco di OpenThread
// preso, esp_openthread_set_backbone_netif (interfaccia Wi-Fi client) e poi esp_openthread_border_router_init. Arresto con
// esp_openthread_border_router_deinit (esp_openthread_border_router.h). Il NAT64 (traduzione verso IPv4) lo fa la libreria di Espressif
// libopenthread_br.a; il prefisso NAT64 lo annuncia OpenThread solo se acceso con otNat64SetEnabled (di fabbrica e spento:
// Nat64PrefixManager::mEnabled = false in openthread/src/core/border_router/routing_manager.cpp).
#include "vos_drv_thread.h"
#include "vos_drv_thread_int.h"

#if VOS_WITH_THREAD_PONTE
#include <stdio.h>
#include <string.h>
#include <esp_netif.h>
#include <esp_openthread_border_router.h>
#include <openthread/border_routing.h>
#include <openthread/ip6.h>
#include <openthread/nat64.h>

static bool g_ponte = false;

// Prefisso in testo ("fd12:3456::/64"); "" se non c'e.
static void prefissoInTesto(const otIp6Prefix& p, char* out, size_t cap) {
  char testo[OT_IP6_PREFIX_STRING_SIZE];
  otIp6PrefixToString(&p, testo, sizeof testo);
  snprintf(out, cap, "%s", testo);
}

bool drvThreadPonteAvvia() {
  if (g_ponte) return false;
  esp_netif_t* casa = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");   // interfaccia del Wi-Fi client (rete di casa)
  if (!casa) return false;

  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;
  esp_openthread_set_backbone_netif(casa);
  bool ok = esp_openthread_border_router_init() == ESP_OK;
  if (ok) otNat64SetEnabled(ot, true);
  drvThreadLascia();

  g_ponte = ok;
  return ok;
}

void drvThreadPonteFerma() {
  if (!g_ponte) return;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return;
  otNat64SetEnabled(ot, false);
  esp_openthread_border_router_deinit();
  drvThreadLascia();
  g_ponte = false;
}

bool drvThreadPonteAttivo() { return g_ponte; }

bool drvThreadPonteInfo(ThreadPonteInfo& info) {
  memset(&info, 0, sizeof info);
  if (!g_ponte) return false;
  otInstance* ot = drvThreadPrendi();
  if (!ot) return false;

  info.instradamento = otBorderRoutingGetState(ot) == OT_BORDER_ROUTING_STATE_RUNNING;
  info.nat64 = otNat64GetPrefixManagerState(ot) == OT_NAT64_STATE_ACTIVE;
  otIp6Prefix p;
  memset(&p, 0, sizeof p);
  if (otBorderRoutingGetOmrPrefix(ot, &p) == OT_ERROR_NONE) prefissoInTesto(p, info.prefisso, sizeof info.prefisso);
  memset(&p, 0, sizeof p);
  if (otBorderRoutingGetNat64Prefix(ot, &p) == OT_ERROR_NONE) prefissoInTesto(p, info.prefissoNat64, sizeof info.prefissoNat64);
  drvThreadLascia();
  return true;
}
#endif
