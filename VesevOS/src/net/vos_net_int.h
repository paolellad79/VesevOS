// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_net_int.h
// Parte INTERNA del task di rete, condivisa da vos_net.cpp e vos_net_aereo.cpp (modo aereo, spostato il 28/11/2026 per il limite
// di 500 righe). Non includere fuori da net/. Non include vos_net.h ne vos_wps.h: niente cicli tra moduli.
#pragma once
#include "../core/vos_apwin.h"
#include "../core/vos_primo_avvio.h"
#include "../drivers/vos_drv_task.h"
#include "../core/vos_eventbus.h"
#include "../core/vos_azioni.h"
#include "../core/vos_i18n.h"
#include "../core/vos_config.h"
#include "../core/vos_util.h"
#include "../core/vos_log.h"
#include "../core/vos_time.h"
#include "../core/vos_cpuboost.h"
#include "../devices/vos_led.h"
#include "../core/vos_hooks.h"
#include "../core/vos_region.h"
#include "../core/vos_fw.h"
#include "../core/vos_wd.h"
#include "../drivers/vos_drv_wifi.h"
#include "../drivers/vos_drv_mdns.h"
#include "../drivers/vos_drv_dhcp.h"
#include "../core/vos_service.h"
#include "../core/vos_strbuf.h"
#include "../drivers/vos_drv_time.h"

// Modo aereo (vos_net_aereo.cpp): richieste per il task di rete, che solo lui tocca la radio.
bool netAereoRichiesto();       // true una volta dopo netAirplaneOn (la richiesta si consuma)
bool netAereoFinito();          // true una volta dopo netAirplaneOff
void netAereoControlla();       // ogni secondo, con il modo aereo attivo: e ora di riaccendere?
