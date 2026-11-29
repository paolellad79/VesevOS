// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_wifi_assente.cpp
// STRATO 1 (driver): il contratto di vos_drv_wifi.h per le schede SENZA Wi-Fi (VOS_HAS_WIFI 0, oggi l'ESP32-H2).
// Nessuna chiamata a esp_wifi: su questi chip ESP-IDF da solo le intestazioni, non il codice della radio.
// La radio risulta sempre spenta: ogni richiesta (client, hotspot, scansione) non fa nulla e risponde "non riuscito".
// In piu c'e drvPilaIpAvvia(): accende solo la pila TCP/IP, senza interfacce, per chi usa i socket.
#include "vos_drv_wifi.h"
#if !VOS_HAS_WIFI
#include <stdio.h>
#include <esp_netif.h>
#include <esp_event.h>
#include <esp_mac.h>

// ---- pila TCP/IP senza radio ----
static bool s_pila = false;

bool drvPilaIpAvvia() {
  if (s_pila) return true;
  if (esp_netif_init() != ESP_OK) return false;
  esp_err_t e = esp_event_loop_create_default();
  if (e != ESP_OK && e != ESP_ERR_INVALID_STATE) return false;       // INVALID_STATE = esiste gia
  s_pila = true;
  return true;
}

// ---- modo e spegnimento: la radio non c'e ----
DrvWifiMode drvWifiMode() { return DW_OFF; }
void drvWifiSetMode(DrvWifiMode) {}
void drvWifiDisconnect(bool, bool) {}

// ---- client (rete di casa) ----
void drvWifiSetHostname(const char*) {}
void drvWifiStaConfigStatic(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) {}
void drvWifiStaConfigDhcp() {}
void drvWifiStaBegin(const char*, const char*, const char*) {}
DrvWifiSta drvWifiStaStatus() { return DWS_IDLE; }

DrvSsid drvWifiSsid() {
  DrvSsid r;
  r.s[0] = 0;
  return r;
}

int drvWifiRssi() { return 0; }
const char* drvWifiStandard() { return ""; }
uint32_t drvWifiLocalIp() { return 0; }
uint32_t drvWifiGateway() { return 0; }
uint32_t drvWifiMask() { return 0; }
uint32_t drvWifiDns(int) { return 0; }

// ---- hotspot ----
bool drvWifiApStart(const char*, const char*, int, uint32_t, uint32_t, uint32_t) { return false; }
bool drvWifiApRetune(const char*, const char*, int) { return false; }
uint32_t drvWifiApIp() { return 0; }
int drvWifiApClients() { return 0; }
void drvWifiOnApClient(DrvWifiApClientFn) {}

// ---- radio: paese, potenza, risparmio energia, canale ----
bool drvWifiApplyRegion(const char*, int, int) { return false; }   // false = radio spenta
void drvWifiPowerSave(bool) {}
void drvWifiShutdown() {}
int drvWifiChannel() { return 0; }

// ---- scansione: nessuna rete ----
int drvWifiScanStart() { return -2; }                              // -2 = la radio non parte (come nel driver vero)

DrvSsid drvWifiScanSsid(int) {
  DrvSsid r;
  r.s[0] = 0;
  return r;
}

int drvWifiScanRssi(int) { return 0; }
int drvWifiScanChannel(int) { return 0; }
bool drvWifiScanOpen(int) { return true; }                          // come il driver vero fuori dall'elenco
void drvWifiScanClear() {}

// ---- MAC ----
// Il chip non ha un MAC Wi-Fi: per il client si da il MAC di base (lo stesso che legge esptool, serve a riconoscere la scheda);
// per l'hotspot nessuno.
void drvWifiMac(bool ap, char* out, size_t n) {
  uint8_t m[6] = {0};
  if (!n) return;
  if (ap || esp_read_mac(m, ESP_MAC_BASE) != ESP_OK) {
    out[0] = 0;
    return;
  }
  snprintf(out, n, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}
#endif  // !VOS_HAS_WIFI
