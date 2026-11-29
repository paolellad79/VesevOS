// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_config_int.h (interno ai file vos_config*.cpp)
#pragma once
// Prima di questo file va incluso vos_config.h (bit RB_*): niente include qui, per non fare un ciclo tra i due moduli.
extern bool g_cfgHadSetupKey;   // il file ha la riga "setup" (definita in vos_config_import.cpp)

// Sezione "radio" (rfkill): una chiave per radio, 1 = bloccata. Stesso ordine dei bit RB_* (vos_config.h).
#define CFG_RADIO_N 5
inline constexpr const char* kRadioChiave[CFG_RADIO_N] = { "wifi_bloccato", "hotspot_bloccato", "bluetooth_bloccato", "thread_bloccato", "espnow_bloccato" };
inline constexpr uint8_t     kRadioBit[CFG_RADIO_N]    = { RB_WIFI, RB_HOTSPOT, RB_BLUETOOTH, RB_THREAD, RB_ESPNOW };
