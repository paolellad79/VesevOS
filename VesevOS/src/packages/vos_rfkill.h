// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_rfkill.h
// STRATO 6 (packages): rfkill, ogni radio si blocca e si sblocca da sola (decisione dell'utente del 28/11/2026, tutte le schede).
// Radio: wifi (Wi-Fi di casa), hotspot, bluetooth, thread (rete Thread e 802.15.4), espnow. Una radio e "presente" se il CHIP la ha
// (esp_chip_info, core/vos_sys) e se il firmware la porta (VOS_HAS_WIFI, VOS_WITH_BLE, VOS_WITH_THREAD, VOS_WITH_MESH).
// La scelta sta in cfg.radioBloccate (bit RB_*) e vale anche al riavvio. "all" = modo aereo fisso (net/vos_net_aereo.cpp).
// Chi rispetta il blocco: la rete (net/vos_net.cpp) per Wi-Fi di casa e hotspot; cfgRadioNo per Bluetooth, Thread ed ESP-NOW.
// Soccorso con Wi-Fi e hotspot bloccati: seriale, oppure 1 click del tasto BOOT (azione "esce dal modo aereo") che li sblocca.
#pragma once
#include "../core/vos_errbuf.h"
#include "../core/vos_heapbuf.h"
#include "../core/vos_common.h"     // VOS_WITH_RFKILL

#if VOS_WITH_RFKILL
enum RfStato : uint8_t { RF_NON_PRESENTE = 0, RF_NON_NEL_FIRMWARE = 1, RF_ATTIVA = 2, RF_BLOCCATA = 3 };
#define RF_RADIO_N 5
#define RFKILL_JSON_MAX 256

const char* rfkillNome(int radio);        // "wifi", "hotspot", "bluetooth", "thread", "espnow" (radio 0..RF_RADIO_N-1)
int         rfkillStato(int radio);       // RfStato; con il modo aereo ogni radio presente e bloccata
// nome: una radio ("wlan" = "wifi", come in Linux) oppure "all". Salva la scelta e la applica subito.
bool        rfkillImposta(const char* nome, bool blocca, const char* chi, ErrBuf& err);
bool        rfkillJson(HeapBuf& out);     // {"r":[{"n":"wifi","s":2},...]}; false = manca la memoria
void        rfkillSbloccaWifi(const char* chi);   // tasto BOOT: sblocca Wi-Fi di casa e hotspot (soccorso)
#else
inline void rfkillSbloccaWifi(const char*) {}
#endif
