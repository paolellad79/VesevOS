// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - boards/vos_board.h
// Sceglie il file di scheda, in UN solo punto. Di fabbrica: in base al chip della compilazione (CONFIG_IDF_TARGET_*),
// ESP32-S3 SuperMini se non si sa. Altra scheda: -DVOS_BOARD_FILE="vos_board_altra.h"  (il file sta in questa cartella).
// Solo caratteri ASCII.
#pragma once
// Ordine dei byte del LED RGB (VOS_LED_ORDER nel file di scheda). Se la scheda non lo dice: GRB, come il WS2812 standard.
#define VOS_LED_ORD_GRB 0
#define VOS_LED_ORD_RGB 1
#define VOS_LED_ORD_BRG 2
#define VOS_LED_ORD_GBR 3
#define VOS_LED_ORD_RBG 4
#define VOS_LED_ORD_BGR 5
// ---- Tabella dei piedini (VOS_BOARD_PINS nel file di scheda): una riga per piedino o piazzola fisica ----
// X(lato, posizione, gpio, tipo, bit). Posizione = indice lungo il lato (0 = vicino alla USB). gpio = -1 se non e un GPIO.
// Lato visto con la USB in alto. Fronte: SIN/DES/BASSO. Retro (visto da sotto): RETRO_SIN (colonna esterna sinistra),
// RETRO_INT (colonna interna sinistra), RETRO_DES, RETRO_ALTO (fila in alto, da sinistra a destra).
#define VOS_PL_SIN        0
#define VOS_PL_DES        1
#define VOS_PL_BASSO      2   // bordo corto in basso, da sinistra a destra
#define VOS_PL_RETRO_SIN  3
#define VOS_PL_RETRO_DES  4
#define VOS_PL_RETRO_ALTO 5
#define VOS_PL_RETRO_INT  6
// tipo: GPIO oppure quale alimentazione/piazzola (il nome mostrato viene da qui)
#define VOS_PT_GPIO       0
#define VOS_PT_5V         1
#define VOS_PT_3V3        2
#define VOS_PT_GND        3
#define VOS_PT_BATT_PIU   4
#define VOS_PT_BATT_MENO  5
#define VOS_PT_BOOST      6   // ponticello della corrente di carica
// bit: funzioni fisse del piedino (dal datasheet) e ruoli
#define VOS_PF_ADC        1
#define VOS_PF_TOCCO      2
#define VOS_PF_UART       4   // UART0 (console)
#define VOS_PF_SPI        8   // SPI principale sul multiplatore IO
#define VOS_PF_JTAG       16
#define VOS_PF_USB        32
#define VOS_PF_RTC        64  // dominio RTC / LP: puo svegliare dal sonno
#define VOS_PF_AVVIO      128 // pin di avvio (strapping)
#define VOS_PF_LED        256
#define VOS_PF_TASTO      512
#define VOS_PF_RISERVATO  1024 // console, USB, flash: non toccare
#if defined(__has_include)
#if __has_include(<sdkconfig.h>)
#include <sdkconfig.h>
#endif
#endif
#ifdef VOS_BOARD_FILE
#include VOS_BOARD_FILE
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
#include "vos_board_c6_supermini.h"
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
#include "vos_board_c3_supermini.h"
#elif defined(CONFIG_IDF_TARGET_ESP32H2)
#include "vos_board_h2_supermini.h"
#else
#include "vos_board_s3_supermini.h"
#endif
#ifndef VOS_BOARD_PERIF
#error "il file di scheda deve definire VOS_BOARD_PERIF (periferiche di bordo)"
#endif
#ifndef VOS_BOARD_PINS
#error "il file di scheda deve definire VOS_BOARD_PINS (tabella dei piedini)"
#endif
#ifndef VOS_ANTENNA_DECIMI_DBI
#error "il file di scheda deve definire VOS_ANTENNA_DECIMI_DBI (guadagno dell'antenna in decimi di dBi, serve al calcolo dell'EIRP)"
#endif
#ifndef VOS_LED_ORDER
#define VOS_LED_ORDER VOS_LED_ORD_GRB
#endif
#ifndef VOS_HAS_LED_RGB
#define VOS_HAS_LED_RGB 1     // la scheda ha un LED RGB (WS2812) sul pin VOS_PIN_LED_RGB. A 0 (C3): niente WS2812 ne prenotazione di quel pin; il LED semplice e il LED2
#endif
// Diagnostica con i lampi (core/vos_diag.cpp). Il LED dei codici e il LED semplice (VOS_PIN_LED2) se la scheda lo ha (C3, C6, poi H2: basta
// definire VOS_PIN_LED2 nel file di scheda); altrimenti il LED a colori (S3). VOS_LED_DIAG_PANICO = 1 (solo nel file di scheda, solo se il LED semplice e
// un on/off su GPIO: C3 e C6): il codice lampeggia anche DENTRO il panico, a mano sul GPIO (drivers/vos_drv_panic.cpp). Sull'S3 resta 0 (WS2812 non provato).
#ifndef VOS_LED_DIAG_PANICO
#define VOS_LED_DIAG_PANICO 0
#endif
#if VOS_LED_DIAG_PANICO && !defined(VOS_PIN_LED2)
#error "VOS_LED_DIAG_PANICO richiede VOS_PIN_LED2 (un LED semplice acceso/spento su GPIO)"
#endif
#ifndef VOS_LED2_ACTIVE_LOW
#define VOS_LED2_ACTIVE_LOW 0
#endif
#ifndef VOS_BOARD_PWM
#define VOS_BOARD_PWM 0       // la scheda non dice nulla: PWM dell'utente spento
#endif
#ifndef VOS_BOARD_CONTATORE
#define VOS_BOARD_CONTATORE 0 // la scheda non dice nulla: contatore di impulsi dell'utente spento
#endif
#ifndef VOS_BOARD_LED_RGB_MANO
#define VOS_BOARD_LED_RGB_MANO 0   // la scheda non dice nulla: LED a colori WS2812 a mano dell'utente spento
#endif
// Valore di fabbrica delle funzioni che cambiano da scheda a scheda (regola dell'utente del 26/11/2026): lo dichiara il file di scheda;
// qui solo il valore se la scheda non dice nulla (spento). Gli interruttori VOS_WITH_* stanno in vos_packages.h, i prerequisiti in vos_dipendenze.h.
#ifndef VOS_BOARD_BLE
#define VOS_BOARD_BLE 0            // Bluetooth dei programmi
#endif
#ifndef VOS_BOARD_BLE_SERIALE
#define VOS_BOARD_BLE_SERIALE 0    // shell via Bluetooth
#endif
#ifndef VOS_BOARD_MQTT
#define VOS_BOARD_MQTT 0           // client MQTT
#endif
#ifndef VOS_BOARD_SD
#define VOS_BOARD_SD 0             // microSD (modulo SPI)
#endif
#ifndef VOS_BOARD_MESH
#define VOS_BOARD_MESH 0           // ESP-NOW tra schede (si chiama erroneamente "mesh": vedi vos_packages.h)
#endif
#ifndef VOS_BOARD_802154
#define VOS_BOARD_802154 0         // radio IEEE 802.15.4 grezza (primitiva)
#endif
#ifndef VOS_BOARD_THREAD
#define VOS_BOARD_THREAD 0         // rete Thread
#endif
#ifndef VOS_BOARD_THREAD_INGRESSO
#define VOS_BOARD_THREAD_INGRESSO 0   // ingresso in una rete Thread (joiner)
#endif
#ifndef VOS_BOARD_THREAD_FINESTRA
#define VOS_BOARD_THREAD_FINESTRA 0   // finestra di ingresso lato rete Thread (commissioner)
#endif
#ifndef VOS_BOARD_THREAD_RETE
#define VOS_BOARD_THREAD_RETE 0   // primitive della rete Thread per le app (elenco dispositivi, nomi locali, ping, finestra)
#endif
#ifndef VOS_BOARD_THREAD_RETE_NUOVA
#define VOS_BOARD_THREAD_RETE_NUOVA 0   // primitiva "crea una rete Thread nuova" (la scheda ne diventa il capo)
#endif
#ifndef VOS_BOARD_THREAD_PONTE
#define VOS_BOARD_THREAD_PONTE 0      // ponte tra la rete Thread e il Wi-Fi di casa (border router con NAT64)
#endif
#ifndef VOS_BOARD_THREAD_MAPPA
#define VOS_BOARD_THREAD_MAPPA 0      // primitiva della mappa della rete Thread (topologia e salti; la mostrera un'app)
#endif
#ifndef VOS_BOARD_THREAD_CERCA
#define VOS_BOARD_THREAD_CERCA 0      // ricerca delle reti Thread vicine (MLE Discovery) per le app e gli script dell'Amministratore
#endif
#ifndef VOS_BOARD_MODO_THREAD
#define VOS_BOARD_MODO_THREAD 0       // modalita Thread client e ponte: riavvio con Thread acceso e senza pagina (core/vos_thread_modo.cpp)
#endif
#ifndef VOS_BOARD_RFKILL
#define VOS_BOARD_RFKILL 0         // rfkill: blocco di ogni radio separatamente (comando, pagina, configurazione)
#endif
#ifndef VOS_BOARD_WPS
#define VOS_BOARD_WPS 0            // WPS
#endif
#ifndef VOS_BOARD_WEB
#define VOS_BOARD_WEB 0            // server web
#endif
#ifndef VOS_BOARD_CLIENT_HTTPS
#define VOS_BOARD_CLIENT_HTTPS 0   // client HTTPS (scaricamenti, aggiornamenti)
#endif
#ifndef VOS_BOARD_ULP_SOGLIE
#define VOS_BOARD_ULP_SOGLIE 0     // soglie del coprocessore ULP
#endif
#ifndef VOS_BOARD_ELF
#define VOS_BOARD_ELF 0            // moduli ELF
#endif
#ifndef VOS_BOARD_RISERVA_APP
#define VOS_BOARD_RISERVA_APP 0    // stack del task "funzioni" e primo pool d'app presi una volta all'avvio (schede senza PSRAM)
#endif
// Tasto BOOT: azione di fabbrica dei 2 click (numeri di BtnAct in packages/vos_btn.h: 0 nessuna, 2 WPS, 5 modalita Thread). Usata da cfgDefaults (core/vos_config.cpp).
#ifndef VOS_BTN_FABBRICA_2
#define VOS_BTN_FABBRICA_2 2       // WPS, come sempre
#endif
// Tasto BOOT: azione di fabbrica dei 4 click (0 nessuna = libera per gli script, 4 ingresso nella rete Thread).
#ifndef VOS_BTN_FABBRICA_4
#define VOS_BTN_FABBRICA_4 0       // libero
#endif
#ifndef VOS_HAS_BLE
#define VOS_HAS_BLE 0         // radio Bluetooth LE
#endif
#ifndef VOS_HAS_WIFI
#define VOS_HAS_WIFI 0        // radio Wi-Fi
#endif
#ifndef VOS_HAS_ULP
#define VOS_HAS_ULP 0         // coprocessore ULP (S3): dichiarazione, usata dal registratore di dati
#endif
#ifndef VOS_HAS_LP_CPU
#define VOS_HAS_LP_CPU 0      // CPU a basso consumo (C6)
#endif
#ifndef VOS_HAS_PCNT
#define VOS_HAS_PCNT 0        // contatore di impulsi hardware
#endif
#ifndef VOS_HAS_802154
#define VOS_HAS_802154 0      // radio IEEE 802.15.4 (H2 e C6; serve anche alla rete Thread)
#endif
#ifndef VOS_RTC_MEM_BYTES
#define VOS_RTC_MEM_BYTES 0   // memoria RTC/LP che resta accesa nel sonno profondo, in byte
#endif
#ifndef VOS_RAM_MINIMA
#define VOS_RAM_MINIMA 0      // 1 = scheda con poca RAM interna e senza PSRAM (C3): HTTPS a 1 connessione, niente riavvio per RAM, registro delle modifiche senza copia in RAM, avviso in Funzionalita
#endif
#ifndef VOS_LOG_RIGHE
#define VOS_LOG_RIGHE 150     // righe del registro di sistema in RAM (120 byte l'una). Poca RAM (C3): 40
#endif
// Stack dei task di VesevOS (byte). Default = valori storici. Schede con poca RAM: ridotti nel file di scheda (misure di `ram audit`, prova 1.8.23f).
#ifndef VOS_PILA_PRINCIPALE
#define VOS_PILA_PRINCIPALE 8192   // loopTask (shell, tasto BOOT)
#endif
#ifndef VOS_PILA_ORA
#define VOS_PILA_ORA 4096          // task "time"
#endif
#ifndef VOS_PILA_MONITOR
#define VOS_PILA_MONITOR 4608      // task "monitor"
#endif
#ifndef VOS_PILA_WD
#define VOS_PILA_WD 6144           // task "wd"
#endif
#ifndef VOS_PILA_LED
#define VOS_PILA_LED 3072          // task "led"
#endif
#ifndef VOS_THREAD_RAM_MINIMA
// RAM per accendere Thread (core/vos_thread.cpp). Di fabbrica 45 KB liberi e blocco da 45 KB: dopo l'accensione
// (circa 14 KB) restano 30 KB per la pagina HTTPS. Le schede senza pagina (H2) usano valori piu bassi nel loro file.
#define VOS_THREAD_RAM_MINIMA    45000
#endif
#ifndef VOS_THREAD_BLOCCO_MINIMO
#define VOS_THREAD_BLOCCO_MINIMO 45000
#endif
#ifndef VOS_THREAD_MODO_TETTO_MS
// Modalita Thread: tempo massimo per entrare nella rete la prima volta dopo la configurazione; poi si torna al modo normale.
#define VOS_THREAD_MODO_TETTO_MS 60000u
#endif
#ifndef VOS_PILA_WEB
// task "httpd" della pagina HTTPS: 10240 come HTTPD_SSL_CONFIG_DEFAULT di ESP-IDF 5.5.5 (esp_https_server.h riga 174).
// Con 8192 la C6 andava in crash dentro __ssprint_r (snprintf della ROM) con la RAM bassa (1.8.34, 27/11/2026).
#define VOS_PILA_WEB 10240
#endif
#ifndef VOS_PILA_FUNZIONI
#define VOS_PILA_FUNZIONI 20480    // task "funzioni" (script, app, comandi dei driver). Sotto 20480 il TLS non ci sta: niente HTTPS da script e app
#endif
// Memoria di ogni app (byte): un blocco unico riservato all'avvio dell'app (PSRAM se c'e), tutta la memoria della sua macchina viene da li.
// Misure sul computer (27/11/2026, 64 bit, build/tests/app_pool/misura_tetto.sh): le app Thread piu grandi (router, client) partono e
// girano con un pool di 21,5 KB (8 byte di dati dell'heap per blocco compresi), non con 21 KB: al caricamento serve un blocco di circa
// 4 KB in piu tutto insieme. Sulla scheda (32 bit) circa il 70%, cioe 15-16 KB, piu 1-1,5 KB per i dati dell'heap del pool.
// 20 KB = circa 17 KB necessari piu circa il 20%. Un'app che non ci sta si ferma con "memoria dell'app esaurita".
#ifndef VOS_MEMORIA_APP
#define VOS_MEMORIA_APP 20480
#endif
#if VOS_MEMORIA_APP < 8192 || VOS_MEMORIA_APP > 65536
#error "VOS_MEMORIA_APP va da 8192 a 65536 byte (65536 = tetto di memoria di un programma)"
#endif
// VOS_AP_TXPOWER_DBM (facoltativa, nel file di scheda): potenza massima in dBm mentre l'hotspot e acceso. Senza la macro nessun limite di scheda.
