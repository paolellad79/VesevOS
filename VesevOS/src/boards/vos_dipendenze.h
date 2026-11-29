// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_dipendenze.h
// STRATO 0 (boards): ELENCO UNICO dei prerequisiti delle funzioni (regola dell'utente del 26/11/2026). Si include SOLO da vos_packages.h,
// dopo tutti gli interruttori. Una funzione accesa senza i suoi prerequisiti (hardware VOS_HAS_* o altre funzioni VOS_WITH_*) ferma la
// compilazione con un messaggio chiaro: niente piu funzioni spente "di nascosto". Per spegnere una funzione si spengono anche quelle che
// ne dipendono (esempio: Bluetooth in pausa = -DVOS_WITH_BLE=0 -DVOS_WITH_BLE_SERIALE=0, idf/main/CMakeLists.txt).
// Dipendenze verificate nel codice il 26/11/2026 (file citati accanto a ogni riga).
#pragma once

// Bluetooth: serve la radio Bluetooth LE (drivers/vos_drv_ble.cpp, componente bt solo se SOC_BLE_SUPPORTED).
#if VOS_WITH_BLE && !VOS_HAS_BLE
#error "VOS_WITH_BLE richiede VOS_HAS_BLE (la scheda non ha il Bluetooth LE)"
#endif
// Shell via Bluetooth: usa il Bluetooth dei programmi (packages/vos_ble_shell.cpp passa da packages/vos_ble.cpp).
#if VOS_WITH_BLE_SERIALE && !VOS_WITH_BLE
#error "VOS_WITH_BLE_SERIALE richiede VOS_WITH_BLE (la shell via Bluetooth usa il Bluetooth: spegnile insieme)"
#endif
// MQTT: il componente mqtt entra solo con il Wi-Fi (idf/main/CMakeLists.txt, SOC_WIFI_SUPPORTED).
#if VOS_WITH_MQTT && !VOS_HAS_WIFI
#error "VOS_WITH_MQTT richiede VOS_HAS_WIFI (il client MQTT entra nella compilazione solo con il Wi-Fi)"
#endif
// Rete tra schede: ESP-NOW e una funzione del Wi-Fi (drivers/vos_drv_espnow.cpp).
#if VOS_WITH_MESH && !VOS_HAS_WIFI
#error "VOS_WITH_MESH richiede VOS_HAS_WIFI (ESP-NOW passa dalla radio Wi-Fi)"
#endif
// WPS: e una funzione del Wi-Fi (drivers/vos_drv_wps.cpp, esp_wps.h). Non serve il server web.
#if VOS_WITH_WPS && !VOS_HAS_WIFI
#error "VOS_WITH_WPS richiede VOS_HAS_WIFI (il WPS e una funzione del Wi-Fi)"
#endif
// Server web: parte dal task di rete, che senza Wi-Fi non nasce (net/vos_net.cpp, netInit).
#if VOS_WITH_WEB && !VOS_HAS_WIFI
#error "VOS_WITH_WEB richiede VOS_HAS_WIFI (senza Wi-Fi il task di rete, e quindi il server web, non parte)"
#endif
// Client HTTPS: serve una rete IP vera, il Wi-Fi oppure la rete Thread (drivers/vos_drv_https.cpp).
#if VOS_WITH_CLIENT_HTTPS && !VOS_HAS_WIFI && !VOS_WITH_THREAD
#error "VOS_WITH_CLIENT_HTTPS richiede una rete: VOS_HAS_WIFI oppure VOS_WITH_THREAD"
#endif
// Radio 802.15.4 grezza: serve la radio (drivers/vos_drv_radio154.cpp, esp_ieee802154.h).
#if VOS_WITH_802154 && !VOS_HAS_802154
#error "VOS_WITH_802154 richiede VOS_HAS_802154 (la scheda non ha la radio IEEE 802.15.4)"
#endif
// Rete Thread: serve la radio e il suo proprietario unico, che sta nella primitiva 802.15.4 (core/vos_thread.cpp usa radio154Riserva).
#if VOS_WITH_THREAD && !VOS_HAS_802154
#error "VOS_WITH_THREAD richiede VOS_HAS_802154 (la scheda non ha la radio IEEE 802.15.4)"
#endif
#if VOS_WITH_THREAD && !VOS_WITH_802154
#error "VOS_WITH_THREAD richiede VOS_WITH_802154 (il proprietario unico della radio sta in core/vos_radio154)"
#endif
// Ingresso Thread (joiner): e una parte della rete Thread (core/vos_thread_ingresso.cpp) e chiede l'opzione di OpenThread (sdkconfig.defaults).
#if VOS_WITH_THREAD_INGRESSO && !VOS_WITH_THREAD
#error "VOS_WITH_THREAD_INGRESSO richiede VOS_WITH_THREAD (l'ingresso e una parte della rete Thread)"
#endif
#if VOS_WITH_THREAD_INGRESSO && defined(CONFIG_OPENTHREAD_ENABLED) && !defined(CONFIG_OPENTHREAD_JOINER)
#error "VOS_WITH_THREAD_INGRESSO richiede CONFIG_OPENTHREAD_JOINER=y nel sdkconfig.defaults della scheda"
#endif
// Finestra di ingresso lato rete (commissioner): parte della rete Thread (core/vos_thread_finestra.cpp), con l'opzione di OpenThread.
#if VOS_WITH_THREAD_FINESTRA && !VOS_WITH_THREAD
#error "VOS_WITH_THREAD_FINESTRA richiede VOS_WITH_THREAD (la finestra e una parte della rete Thread)"
#endif
#if VOS_WITH_THREAD_FINESTRA && defined(CONFIG_OPENTHREAD_ENABLED) && !defined(CONFIG_OPENTHREAD_COMMISSIONER)
#error "VOS_WITH_THREAD_FINESTRA richiede CONFIG_OPENTHREAD_COMMISSIONER=y nel sdkconfig.defaults della scheda"
#endif
#if VOS_WITH_THREAD_RETE && !VOS_WITH_THREAD
#error "VOS_WITH_THREAD_RETE richiede VOS_WITH_THREAD (primitive della rete Thread)"
#endif
#if VOS_WITH_THREAD_RETE && defined(CONFIG_OPENTHREAD_ENABLED) && !defined(CONFIG_OPENTHREAD_FTD)
#error "VOS_WITH_THREAD_RETE richiede CONFIG_OPENTHREAD_FTD=y (elenco dei figli e dei router: openthread/thread_ftd.h)"
#endif
#if VOS_WITH_THREAD_RETE_NUOVA && !VOS_WITH_THREAD
#error "VOS_WITH_THREAD_RETE_NUOVA richiede VOS_WITH_THREAD (la rete nuova e una parte della rete Thread)"
#endif
#if VOS_WITH_THREAD_RETE_NUOVA && defined(CONFIG_OPENTHREAD_ENABLED) && !defined(CONFIG_OPENTHREAD_FTD)
#error "VOS_WITH_THREAD_RETE_NUOVA richiede CONFIG_OPENTHREAD_FTD=y (solo un dispositivo completo crea una rete e ne fa il capo)"
#endif
#if VOS_WITH_THREAD_CERCA && !VOS_WITH_THREAD
#error "VOS_WITH_THREAD_CERCA richiede VOS_WITH_THREAD (la ricerca usa la pila Thread)"
#endif
#if VOS_WITH_THREAD_MAPPA && !VOS_WITH_THREAD
#error "VOS_WITH_THREAD_MAPPA richiede VOS_WITH_THREAD"
#endif
// La diagnostica della rete (OPENTHREAD_CONFIG_MESH_DIAG_ENABLE) in OpenThread di ESP-IDF 5.5.5 e accesa di fabbrica solo con il
// border routing (openthread/src/core/config/mesh_diag.h; private_include/openthread-core-esp32x-ftd-config.h): niente header
// personalizzato (decisione dell'utente del 26/11/2026). La mappa c'e quando la scheda fa da border router.
#if VOS_WITH_THREAD_MAPPA && defined(CONFIG_OPENTHREAD_ENABLED) && !defined(CONFIG_OPENTHREAD_BORDER_ROUTER)
#error "VOS_WITH_THREAD_MAPPA richiede CONFIG_OPENTHREAD_BORDER_ROUTER=y nel sdkconfig.defaults della scheda (la diagnostica della rete c'e solo con il border routing)"
#endif
// Ponte Thread - Wi-Fi di casa (drivers/vos_drv_thread_ponte.cpp): serve la rete Thread, il Wi-Fi client (interfaccia di dorsale)
// e il border router di OpenThread (esp_openthread_border_router_init chiede CONFIG_OPENTHREAD_BORDER_ROUTER).
#if VOS_WITH_THREAD_PONTE && !VOS_WITH_THREAD
#error "VOS_WITH_THREAD_PONTE richiede VOS_WITH_THREAD (il ponte e una parte della rete Thread)"
#endif
#if VOS_WITH_THREAD_PONTE && !VOS_HAS_WIFI
#error "VOS_WITH_THREAD_PONTE richiede VOS_HAS_WIFI (il ponte collega la rete Thread al Wi-Fi di casa)"
#endif
#if VOS_WITH_THREAD_PONTE && defined(CONFIG_OPENTHREAD_ENABLED) && !defined(CONFIG_OPENTHREAD_BORDER_ROUTER)
#error "VOS_WITH_THREAD_PONTE richiede CONFIG_OPENTHREAD_BORDER_ROUTER=y nel sdkconfig.defaults della scheda"
#endif
// Tasto BOOT: i 2 click di fabbrica sul WPS (2 = BA_WPS in packages/vos_btn.h) chiedono il WPS (packages/vos_btn.cpp).
#if VOS_BTN_FABBRICA_2 == 2 && !VOS_WITH_WPS
#error "VOS_BTN_FABBRICA_2 = 2 (WPS) richiede VOS_WITH_WPS: con il WPS spento mettere VOS_BTN_FABBRICA_2 0 nel file di scheda"
#endif
// Modalita Thread client e ponte: entra nella rete con il codice di ingresso (joiner), parte con il Wi-Fi e si sceglie dalla pagina
// (app thread-client e thread-nat).
#if VOS_WITH_MODO_THREAD && !VOS_WITH_THREAD
#error "VOS_WITH_MODO_THREAD richiede VOS_WITH_THREAD (la modalita accende la rete Thread)"
#endif
#if VOS_WITH_MODO_THREAD && !VOS_WITH_THREAD_INGRESSO
#error "VOS_WITH_MODO_THREAD richiede VOS_WITH_THREAD_INGRESSO (si entra nella rete con il codice di ingresso)"
#endif
#if VOS_WITH_MODO_THREAD && !VOS_HAS_WIFI
#error "VOS_WITH_MODO_THREAD richiede VOS_HAS_WIFI (in modalita Thread restano Wi-Fi, mDNS e ora)"
#endif
#if VOS_WITH_MODO_THREAD && !VOS_WITH_WEB
#error "VOS_WITH_MODO_THREAD richiede VOS_WITH_WEB (i parametri si scelgono dalla pagina, con l'app thread)"
#endif
// Tasto BOOT: i 2 click di fabbrica sulla modalita Thread (5 = BA_MODO_THREAD in packages/vos_btn.h).
#if VOS_BTN_FABBRICA_2 == 5 && !VOS_WITH_MODO_THREAD
#error "VOS_BTN_FABBRICA_2 = 5 (modalita Thread) richiede VOS_WITH_MODO_THREAD"
#endif
// Tasto BOOT: i 4 click di fabbrica sull'ingresso Thread (4 = BA_THREAD in packages/vos_btn.h) chiedono l'ingresso.
#if VOS_BTN_FABBRICA_4 == 4 && !VOS_WITH_THREAD_INGRESSO
#error "VOS_BTN_FABBRICA_4 = 4 (ingresso Thread) richiede VOS_WITH_THREAD_INGRESSO"
#endif
// Contatore di impulsi: serve il blocco PCNT (drivers del contatore).
#if VOS_WITH_CONTATORE && !VOS_HAS_PCNT
#error "VOS_WITH_CONTATORE richiede VOS_HAS_PCNT (la scheda non ha il contatore di impulsi hardware)"
#endif
// Soglie ULP: serve il coprocessore ULP-RISC-V (drivers/vos_drv_ulp.cpp, solo S3).
#if VOS_WITH_ULP_SOGLIE && !VOS_HAS_ULP
#error "VOS_WITH_ULP_SOGLIE richiede VOS_HAS_ULP (la scheda non ha il coprocessore ULP)"
#endif
// Moduli ELF: il caricatore c'e solo per l'ESP32-S3 (docs/progetto/piano-integrazione-elf.md, sezione 6).
#if VOS_WITH_ELF && (defined(CONFIG_IDF_TARGET_ESP32C3) || defined(CONFIG_IDF_TARGET_ESP32C6) || defined(CONFIG_IDF_TARGET_ESP32H2))
#error "VOS_WITH_ELF richiede l'ESP32-S3 (il caricatore dei moduli ELF non c'e ancora per gli altri chip)"
#endif
// Comandi dei driver: sono scritti nelle funzioni VesevOS (packages/vos_drvcmd.cpp).
#if VOS_WITH_DRVCMD && !VOS_WITH_FUNZIONI
#error "VOS_WITH_DRVCMD richiede VOS_WITH_FUNZIONI (i comandi dei driver sono scritti nelle funzioni VesevOS)"
#endif
// microSD: serve il modulo SPI dichiarato dalla scheda.
#if VOS_WITH_SD && !VOS_HAS_SD
#error "VOS_WITH_SD richiede VOS_HAS_SD (la scheda non dichiara la microSD)"
#endif
// Riserva all'avvio del motore delle app: serve il motore (packages/vos_funzioni*.cpp) e ha senso solo senza PSRAM (con la PSRAM
// pool e contesto vanno li e la RAM interna non si spezza: vos_funzioni_mem.cpp, drvPoolCrea).
#if VOS_WITH_RISERVA_APP && !VOS_WITH_FUNZIONI
#error "VOS_WITH_RISERVA_APP richiede VOS_WITH_FUNZIONI (riserva memoria per il motore delle app)"
#endif
#if VOS_WITH_RISERVA_APP && VOS_HAS_PSRAM
#error "VOS_WITH_RISERVA_APP serve solo alle schede senza PSRAM (VOS_HAS_PSRAM = 0)"
#endif
