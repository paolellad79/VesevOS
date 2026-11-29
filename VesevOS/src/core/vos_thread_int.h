// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_int.h
// STRATO 2 (core): parte INTERNA della politica Thread, solo per i suoi file (vos_thread.cpp, vos_thread_ingresso.cpp,
// vos_thread_finestra.cpp). Le funzioni "Dentro" vanno chiamate con il blocco gia preso (threadBlocco()).
#pragma once
#include "vos_errbuf.h"
#include "../drivers/vos_drv_thread.h"   // VOS_WITH_THREAD (senza includere vos_thread.h: niente ciclo tra i due)

#if VOS_WITH_THREAD
#include "vos_lock.h"

VosMutex& threadBlocco();
bool threadAccesoDentro();
bool threadAccendiDentro(const char* chi, bool collega, ErrBuf& err);   // collega = false: il protocollo resta spento (ingresso)
void threadSpegniDentro(const char* motivo, const char* chi);
bool threadCanaleAmmesso(int canale, ErrBuf& err);
uint32_t threadMascheraCanali();         // canali ammessi nel paese: bit 11..radio154CanaleMassimo()
bool threadIngressoInCorsoDentro();      // false se l'ingresso non c'e (VOS_WITH_THREAD_INGRESSO = 0)
void threadIngressoTickDentro();
const char* threadIngressoMotivo();      // motivo dell'ultimo ingresso fallito, "" se riuscito o mai tentato (vos_thread_ingresso.cpp)
void threadFinestraTickDentro();
void threadReteTickDentro();             // ping e mappa: tetti di tempo e Thread spento (vos_thread_rete.cpp)
void threadFinestraChiudiDentro(const char* motivo, const char* chi);   // solo con VOS_WITH_THREAD_FINESTRA (vos_thread_finestra.cpp)
#endif
