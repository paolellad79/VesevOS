// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_ble_shell_int.h: tra vos_ble_shell.cpp (radio e finestra) e vos_ble_shell_canale.cpp (servizio GATT e code). Non usare altrove.
#pragma once
#include "vos_ble_int.h"

#if VOS_WITH_BLE_SERIALE
namespace vosble {
void shellCanaleConfigura(BleDrvConfig& dc);    // servizio GATT e callback della shell
void shellCanaleApri();                         // radio accesa: prepara le code
void shellCanaleChiudi();                       // radio spenta: libera le code
void shellCanaleTick();                         // manda al telefono il testo in coda (con il blocco preso)
}
#endif
