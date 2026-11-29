// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_led.h
// LED RGB WS2812 su GPIO48 (SuperMini).
#pragma once
#include "../drivers/vos_drv_string.h"
#include "../core/vos_common.h"

void ledInit();                       // avvia il task LED
void ledShutdown();                   // ferma il task e spegne il LED (prima del sonno)
void ledSetNetState(NetState s);      // colore = stato rete
void ledApplyConfig();                // rilegge cfg (modo/colore/luminosita/pin)
void ledSetFault(bool on);            // rosso lampeggiante (errore grave)
void ledIdentify(uint32_t ms);        // arcobaleno per ms millisecondi ("trova questa scheda")
void ledSetSetup(bool on);            // arcobaleno lento finche la prima configurazione non e finita
void ledSetAlarm(int level);          // 0 nessuno, 1 giallo (lampo arancione), 2 rosso (lampo rosso) - solo nei modi stato, flash, wifi e cpu
void ledScript(int32_t rgb);          // colore deciso da uno script (0..0xFFFFFF); -1 = di nuovo il modo normale. NON salva nulla in flash
void ledSetWps(int stage);            // WPS: 0 no, 1 in attesa (blu lento e morbido), 2 riuscito (verde fisso), 3 errore (rosso fisso)
void ledTest();                        // prova dei colori: rosso, verde, blu, bianco (2 s ciascuno), scritti sulla seriale; poi torna il modo normale
void ledAnteprima(int32_t rgb, int gr, int gv, int gb);   // pannello di calibrazione: mostra il colore (0..0xFFFFFF) con questi guadagni (0..255) per 20 s; rgb < 0 = fine. NON salva nulla
void ledSetHold(int stage);           // tasto fisico tenuto: 0 no, 1 >=2 s (azzurro), 2 >=8 s (giallo), 3 >=20 s (rosso)
// Finestra di abbinamento della shell Bluetooth: 0 chiusa, 1 aperta (blu che lampeggia; in prima configurazione blu e arancio;
// gli allarmi restano), 2 rifiutata (lampo rosso di 1 s). Sulle schede con il solo LED semplice: lampeggio veloce.
void ledSetBleFinestra(int stato);
// Ingresso in una rete Thread (tasto BOOT): 0 niente, 1 tentativo in corso (viola che sale e scende), 2 riuscito (verde fisso 3 s),
// 3 fallito (rosso fisso 3 s), 4 rifiutato prima di partire (lampo rosso di 1 s, come la finestra Bluetooth). Solo LED a colori
// (le schede con Thread, C6 e H2, lo hanno).
#define LED_INGRESSO_NIENTE    0
#define LED_INGRESSO_IN_CORSO  1
#define LED_INGRESSO_RIUSCITO  2
#define LED_INGRESSO_FALLITO   3
#define LED_INGRESSO_RIFIUTATO 4
void ledSetIngresso(int stato);
