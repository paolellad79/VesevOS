// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_ble_int.h: stato condiviso tra vos_ble.cpp (ciclo di vita), vos_ble_app.cpp (funzioni dei programmi)
// e vos_ble_shell.cpp (shell via Bluetooth). Non usare altrove.
// Gli include del nucleo comuni ai tre file stanno qui una volta sola (prima erano in vos_ble.cpp e vos_ble_app.cpp).
#pragma once
#include "vos_ble_types.h"
#include "../core/vos_lock.h"
#include "../core/vos_config.h"
#include "../core/vos_log.h"
#include "../core/vos_i18n.h"
#include "../core/vos_audit.h"
#include "../core/vos_service.h"
#include "../drivers/vos_drv_time.h"
#include "../drivers/vos_drv_sys.h"

#if VOS_WITH_BLE
namespace vosble {
enum Phase : uint8_t { IDLE = 0, WANT = 1, UP = 2 };   // WANT = richiesto, lo avvia bleTick
extern VosMutex g_mx;                                   // tutte le funzioni pubbliche lo prendono (task funzioni VesevOS, ciclo principale)
extern Phase    g_phase;
extern char     g_owner[BLE_OWNER_MAX + 1];             // "" = libero
extern char     g_name[BLE_NAME_MAX + 1];               // nome da annunciare
extern BleServiceDef g_def;                             // servizio scelto dal programma
extern bool     g_adv;                                  // annuncio richiesto
extern uint32_t g_limMin;                               // minuti chiesti (0 = finche il programma gira)
extern bool     g_endReq;                               // il programma e finito: spegnere
extern char     g_err[12];                              // ultimo motivo di spegnimento anomalo ("" = nessuno)
extern uint32_t g_stopAt;
extern bool     g_conn;                                 // un telefono e collegato
void onLinkEvent(bool up);                              // dal driver: collegato / scollegato

bool claim(const char* owner, ErrBuf& err);             // prende (o conferma) il possesso; false = occupato da un altro
void resetConfig();                                     // nome, servizio, annuncio, minuti ai valori di partenza
BleDrvEvents* driverEvents();                           // callback verso la coda degli eventi
void queueClear();
bool precheck(ErrBuf& err);                             // modo aereo, memoria, pausa dopo lo spegnimento
void releaseAll(const char* why, const char* errCode);  // spegne e libera (con il blocco preso)
void richiedi();                                        // accensione richiesta: la fa bleTick (con il blocco preso)

// ---- shell via Bluetooth (vos_ble_shell.cpp) ----
// Il proprietario riservato della shell comincia con '@': un nome cosi non e mai quello di un programma (bleDaProgramma lo rifiuta).
#define BLE_PROPRIETARIO_SHELL "@shell"
#if VOS_WITH_BLE_SERIALE
bool isShell();                                          // il Bluetooth e della shell?
void shellConfigura(BleDrvConfig& dc);                   // nome, servizio, sicurezza e callback della shell (accensione)
void shellAcceso();                                      // la radio della shell e partita
void shellSpento();                                      // la radio della shell si e spenta (buffer liberati)
void shellTick();                                        // dal bleTick, con il blocco preso
#else
inline bool isShell() { return false; }
inline void shellConfigura(BleDrvConfig&) {}
inline void shellAcceso() {}
inline void shellSpento() {}
inline void shellTick() {}
#endif
}

// Il nome viene da un programma? (non vuoto e senza '@' iniziale, riservato alla shell)
inline bool bleDaProgramma(const char* owner) { return owner && owner[0] && owner[0] != '@'; }
#endif

