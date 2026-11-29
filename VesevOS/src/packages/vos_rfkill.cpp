// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_rfkill.cpp
// rfkill: quali radio ci sono, quali sono bloccate, blocco e sblocco (regole in vos_rfkill.h).
#include "vos_rfkill.h"

#if VOS_WITH_RFKILL
#include <string.h>
#include "../core/vos_config.h"
#include "../core/vos_i18n.h"
#include "../core/vos_log.h"
#include "../core/vos_sys.h"
#include "../core/vos_thread.h"
#include "../core/vos_radio154.h"
#include "../core/vos_service.h"
#include "../net/vos_net.h"
#include "vos_ble.h"

static const char* const NOMI[RF_RADIO_N] = { "wifi", "hotspot", "bluetooth", "thread", "espnow" };
static const uint8_t     BIT[RF_RADIO_N]  = { RB_WIFI, RB_HOTSPOT, RB_BLUETOOTH, RB_THREAD, RB_ESPNOW };

// Radio che questo firmware porta (le altre, anche se il chip le ha, non si possono accendere).
static uint8_t nelFirmware() {
  uint8_t b = 0;
  if (VOS_HAS_WIFI) b |= RB_WIFI | RB_HOTSPOT;
  if (VOS_WITH_MESH) b |= RB_ESPNOW;
  if (VOS_WITH_BLE) b |= RB_BLUETOOTH;
  if (VOS_WITH_THREAD || VOS_WITH_802154) b |= RB_THREAD;
  return b;
}

const char* rfkillNome(int radio) { return (radio >= 0 && radio < RF_RADIO_N) ? NOMI[radio] : ""; }

int rfkillStato(int radio) {
  if (radio < 0 || radio >= RF_RADIO_N) return RF_NON_PRESENTE;
  uint8_t bit = BIT[radio];
  if (!(sysRadioChip() & bit)) return RF_NON_PRESENTE;
  if (!(nelFirmware() & bit)) return RF_NON_NEL_FIRMWARE;
  if (cfg.airOn || (cfg.radioBloccate & bit)) return RF_BLOCCATA;
  return RF_ATTIVA;
}

static int cerca(const char* nome) {
  if (strcmp(nome, "wlan") == 0) return 0;                     // sinonimo di wifi, come in Linux
  for (int i = 0; i < RF_RADIO_N; i++) {
    if (strcmp(nome, NOMI[i]) == 0) return i;
  }
  return -1;
}

// Salva i bit nuovi (se cambiano) e li applica: Wi-Fi di casa e hotspot li riapplica la rete; le altre radio si spengono subito
// se bloccate. Sbloccare non accende niente: la radio la riaccende chi la usa (programma, shell via Bluetooth, app).
static void salva(uint8_t nuovi, const char* chi) {
  uint8_t cambiati = cfg.radioBloccate ^ nuovi;
  if (!cambiati) return;
  cfg.radioBloccate = nuovi;
  cfgSetOrigin(chi);
  cfgSave();
  vlog("RFKILL: radio bloccate 0x%02X (%s)", (unsigned)nuovi, chi);
  if (cambiati & (RB_WIFI | RB_HOTSPOT)) netReconfigure();
  if (nuovi & cambiati & RB_BLUETOOTH) bleStop();
  if (nuovi & cambiati & RB_ESPNOW) {
    ErrBuf e;
    serviceStop("mesh", e);          // dal registro dei servizi: niente include di vos_mesh (ciclo tra moduli con il tasto)
  }
  if (nuovi & cambiati & RB_THREAD) {
    threadFerma();
    radio154Ferma();
  }
}

// "all": bloccare = modo aereo fisso (solo a mano); sbloccare = via tutti i blocchi e fine del modo aereo.
static bool tutte(bool blocca, const char* chi, ErrBuf& err) {
  if (blocca) return netAirplaneOn(3, 0, err);
  salva(0, chi);
  netAirplaneOff(chi);
  return true;
}

bool rfkillImposta(const char* nome, bool blocca, const char* chi, ErrBuf& err) {
  if (strcmp(nome, "all") == 0) return tutte(blocca, chi, err);
  int radio = cerca(nome);
  if (radio < 0) {
    err = tr("Radio sconosciuta: wifi, hotspot, bluetooth, thread, espnow oppure all");
    return false;
  }
  if (rfkillStato(radio) < RF_ATTIVA) {
    err = tr("Radio non presente su questa scheda");
    return false;
  }
  uint8_t bit = BIT[radio];
  salva(blocca ? (cfg.radioBloccate | bit) : (cfg.radioBloccate & ~bit), chi);
  return true;
}

void rfkillSbloccaWifi(const char* chi) { salva(cfg.radioBloccate & ~(RB_WIFI | RB_HOTSPOT), chi); }

bool rfkillJson(HeapBuf& out) {
  out.add("{\"r\":[");
  for (int i = 0; i < RF_RADIO_N; i++) {
    out.addf(i ? ",{\"n\":\"%s\",\"s\":%d}" : "{\"n\":\"%s\",\"s\":%d}", NOMI[i], rfkillStato(i));
  }
  return out.add("]}");
}
#endif
