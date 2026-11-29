// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_packages.h
// STRATO 0 (boards): gli interruttori di compilazione dei package. Stanno qui, sotto i driver, perche anche i driver
// devono sapere se il loro package c'e (i driver non includono core/). vos_common.h li include, quindi il resto non cambia.
#pragma once
#include "vos_board.h"   // il file di scheda dichiara cosa c'e (VOS_HAS_*) e il valore di fabbrica di ogni funzione (VOS_BOARD_*)

// PACKAGE (moduli opzionali): 1 = dentro il firmware, 0 = tolti (meno flash e meno RAM).
// REGOLA DELL'UTENTE (26/11/2026): ogni funzione ha un interruttore PROPRIO e indipendente. Il valore di fabbrica di una funzione che
// cambia da scheda a scheda sta nel FILE DI SCHEDA (VOS_BOARD_<nome>, valore se la scheda non dice nulla in vos_board.h), MAI calcolato
// da altre funzioni o dall'hardware. Le funzioni uguali per tutte le schede hanno qui il loro valore fisso.
// Si cambiano anche con -D nelle opzioni di compilazione (idf/main/CMakeLists.txt). I prerequisiti di ogni funzione (hardware e altre
// funzioni) stanno in UN SOLO elenco, vos_dipendenze.h, in fondo a questo file: una funzione accesa senza prerequisiti ferma la compilazione.

// ---- funzioni con il valore di fabbrica nel file di scheda ----
#ifndef VOS_WITH_BLE
#define VOS_WITH_BLE VOS_BOARD_BLE                     // Bluetooth (NimBLE), spento: lo accende solo un'app con il permesso ble
#endif
#ifndef VOS_WITH_BLE_SERIALE
#define VOS_WITH_BLE_SERIALE VOS_BOARD_BLE_SERIALE     // shell via Bluetooth (parte del sistema, spenta di fabbrica; 3 click del tasto BOOT = finestra di abbinamento)
#endif
#ifndef VOS_WITH_MQTT
#define VOS_WITH_MQTT VOS_BOARD_MQTT                   // client MQTT (broker, Home Assistant)
#endif
// ATTENZIONE AL NOME: nel codice si chiama "mesh" (VOS_*_MESH, vos_mesh*, /api/mesh) per motivi storici, ma il sistema NON e una
// rete mesh: e ESP-NOW, il collegamento diretto tra schede di Espressif. Nella pagina la voce e "Rete tra schede".
#ifndef VOS_WITH_MESH
#define VOS_WITH_MESH VOS_BOARD_MESH                   // ESP-NOW tra schede
#endif
#ifndef VOS_WITH_802154
#define VOS_WITH_802154 VOS_BOARD_802154               // radio IEEE 802.15.4 (solo primitiva, spenta: non parte mai all'avvio; la accende solo un programma, come il Bluetooth)
#endif
#ifndef VOS_WITH_THREAD
#define VOS_WITH_THREAD VOS_BOARD_THREAD               // rete Thread (pila OpenThread, dispositivo completo FTD) sulla radio 802.15.4: SPENTA di fabbrica, mai avviata all'avvio (core/vos_thread.h)
#endif
#ifndef VOS_WITH_THREAD_INGRESSO
#define VOS_WITH_THREAD_INGRESSO VOS_BOARD_THREAD_INGRESSO   // ingresso in una rete Thread con il codice di ingresso (joiner): serve CONFIG_OPENTHREAD_JOINER
#endif
#ifndef VOS_WITH_THREAD_FINESTRA
#define VOS_WITH_THREAD_FINESTRA VOS_BOARD_THREAD_FINESTRA   // finestra di ingresso lato rete (commissioner): serve CONFIG_OPENTHREAD_COMMISSIONER
#endif
#ifndef VOS_WITH_THREAD_RETE
#define VOS_WITH_THREAD_RETE VOS_BOARD_THREAD_RETE   // primitive della rete Thread per le app (elenco dispositivi, nomi locali, ping, finestra): serve la rete Thread
#endif
#ifndef VOS_WITH_THREAD_RETE_NUOVA
#define VOS_WITH_THREAD_RETE_NUOVA VOS_BOARD_THREAD_RETE_NUOVA   // crea una rete Thread nuova (nome scelto, chiave casuale): serve la rete Thread FTD
#endif
#ifndef VOS_WITH_THREAD_PONTE
#define VOS_WITH_THREAD_PONTE VOS_BOARD_THREAD_PONTE         // ponte Thread - Wi-Fi di casa (border router con NAT64): serve CONFIG_OPENTHREAD_BORDER_ROUTER
#endif
#ifndef VOS_WITH_THREAD_MAPPA
#define VOS_WITH_THREAD_MAPPA VOS_BOARD_THREAD_MAPPA         // primitiva della mappa della rete Thread: serve il border routing di OpenThread
#endif
#ifndef VOS_WITH_THREAD_CERCA
#define VOS_WITH_THREAD_CERCA VOS_BOARD_THREAD_CERCA         // ricerca delle reti Thread vicine (thread_cerca_reti)
#endif
#ifndef VOS_WITH_MODO_THREAD
#define VOS_WITH_MODO_THREAD VOS_BOARD_MODO_THREAD     // modalita Thread client e ponte: riavvio con Thread acceso e senza pagina (core/vos_thread_modo.cpp)
#endif
#ifndef VOS_WITH_RFKILL
#define VOS_WITH_RFKILL VOS_BOARD_RFKILL               // rfkill: ogni radio si blocca e si sblocca da sola (packages/vos_rfkill.cpp), scelta salvata
#endif
#ifndef VOS_WITH_WPS
#define VOS_WITH_WPS VOS_BOARD_WPS                    // collegamento alla Wi-Fi di casa con il WPS (pulsante o PIN). Se il link fallisce per simboli mancanti: mettere 0
#endif
#ifndef VOS_WITH_WEB
#define VOS_WITH_WEB VOS_BOARD_WEB                     // server web HTTP e HTTPS (interfaces/vos_web*). Tolto: corpi vuoti in vos_web_assente.cpp
#endif
// Client HTTPS (drivers/vos_drv_https): separato dal server web perche l'H2 non ha il server ma, con la rete Thread, puo scaricare
// (aggiornamenti) passando dal ponte NAT64 di un'altra scheda. Tolto: corpi vuoti in vos_drv_https_assente.cpp.
#ifndef VOS_WITH_CLIENT_HTTPS
#define VOS_WITH_CLIENT_HTTPS VOS_BOARD_CLIENT_HTTPS
#endif
#ifndef VOS_WITH_PWM
#define VOS_WITH_PWM VOS_BOARD_PWM                     // PWM dell'utente (periferica PWM, comando pwm, funzione pwm delle funzioni VesevOS); il LED2 funziona anche a 0
#endif
#ifndef VOS_WITH_CONTATORE
#define VOS_WITH_CONTATORE VOS_BOARD_CONTATORE         // contatore di impulsi dell'utente (periferica "contatore", comando contatore, funzione contatore)
#endif
#ifndef VOS_WITH_LED_RGB_A_MANO
#define VOS_WITH_LED_RGB_A_MANO VOS_BOARD_LED_RGB_MANO // LED a colori WS2812 a mano dell'utente (periferica "led_rgb"): serve un canale RMT di trasmissione libero oltre a quello del LED di bordo
#endif
#ifndef VOS_WITH_ULP_SOGLIE
#define VOS_WITH_ULP_SOGLIE VOS_BOARD_ULP_SOGLIE       // soglie del coprocessore ULP-RISC-V (tabella scritta dalla CPU, programma fisso nostro che sveglia la CPU): serve CONFIG_ULP_COPROC_TYPE_RISCV
#endif
#ifndef VOS_WITH_ELF
#define VOS_WITH_ELF VOS_BOARD_ELF                     // moduli ELF (.vae/.vde): codice nativo caricato a richiesta; il sottosistema vde (servizio "elf") e ACCESO di fabbrica, si spegne dai Task
#endif
#ifndef VOS_WITH_RISERVA_APP
#define VOS_WITH_RISERVA_APP VOS_BOARD_RISERVA_APP   // motore delle app: stack del task "funzioni" e primo pool riservati all'avvio (vos_funzioni_mem.cpp)
#endif

// ---- funzioni uguali per tutte le schede ----
#ifndef VOS_WITH_MFA
#define VOS_WITH_MFA 1      // codice a due passaggi (TOTP) al login
#endif
#ifndef VOS_WITH_FUNZIONI
#define VOS_WITH_FUNZIONI 1    // script (interprete in third_party/funzioni; gira in un task con limiti)
#endif
#ifndef VOS_WITH_DRVCMD
#define VOS_WITH_DRVCMD 1   // comandi dei driver (sezioni [commands] e [cmd] dei file .vdb), scritti nelle funzioni VesevOS: serve VOS_WITH_FUNZIONI
#endif
#ifndef VOS_WITH_STATS
#define VOS_WITH_STATS 1    // statistiche d'uso (contatori locali)
#endif
#ifndef VOS_WITH_REC
#define VOS_WITH_REC 1      // registratore di dati (campiona periferiche, temperatura e RAM; CSV su flash o microSD; spento di fabbrica)
#endif
#ifndef VOS_WITH_SD
#define VOS_WITH_SD VOS_BOARD_SD       // scheda microSD (modulo SPI, FAT32): montaggio a richiesta, mai nell'avvio; valore nel file di scheda
#endif

#include "vos_dipendenze.h"   // elenco unico dei prerequisiti: dopo TUTTI gli interruttori

// Dove appare la microSD nei percorsi (punto di montaggio). "/sd" resta come scorciatoia di input (vedi core/vos_paths.h).
// Al massimo 15 caratteri: e il limite del percorso base dei file system virtuali di ESP-IDF (ESP_VFS_PATH_MAX).
#define VOS_SD_MOUNT_POINT "/media/sd"

// BACKEND dei driver (un driver = un contratto in drivers/vos_drv_*.h + un codice per ogni backend in drivers/<backend>/).
// Si cambia il backend senza toccare il resto. Oggi c'e solo idf = ESP-IDF nativo (dalla fase 5 non c'e piu il backend Arduino).
// Il backend "host" (prove sul computer) sta in tools/hosttest e non passa da qui.
#define VOS_BACKEND_IDF     2
#ifndef VOS_BACKEND
#define VOS_BACKEND VOS_BACKEND_IDF
#endif
