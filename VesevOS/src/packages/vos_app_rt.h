// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_app_rt.h
// Memoria dell'app in esecuzione: i valori dei controlli della pagina e dei dati ([data]), la coda dei comandi dalla pagina
// (on_set) e i punti dei grafici. Nessun funzioni VesevOS qui: la parlano il task funzioni VesevOS (vos_funzioni.cpp) e il server web (via vos_app.cpp).
// Una memoria per ogni app avviata (1.8.34: piu app insieme), cercata per nome. Il codice dell'app (dev_get, dev_set, coda) lavora
// sull'app del turno (rtAttiva); la pagina e la shell indicano l'app per nome. Accesso protetto da un mutex (motore delle funzioni e task web).
#pragma once
#include "../core/vos_errbuf.h"
#include "../core/vos_heapbuf.h"
#include "vos_app.h"

#if VOS_WITH_FUNZIONI
#define RT_SLOTS   (APP_CTL_MAX + APP_DATA_MAX)
#define RT_EVQ     8        // comandi dalla pagina in attesa (on_set)
#define RT_TXT     40       // lunghezza massima di un testo

// Controllo "radar" (sola lettura: lo scrive solo l'app con dev_set(id, lista di mappe)): i nodi intorno a questa scheda.
// Tetti: al massimo RADAR_NODI_MAX nodi e RADAR_NOME_MAX caratteri per nome; oltre = errore, mai elenco troncato.
#define RADAR_NODI_MAX   40
#define RADAR_NOME_MAX   24
#define RADAR_SALTI_MAX  15
#define RADAR_RSSI_NULLO 127     // rssi non noto

struct RadarNodo {
  char    nome[RADAR_NOME_MAX + 1];
  char    padre[RADAR_NOME_MAX + 1];   // nome del nodo a monte; "" = questa scheda (il centro)
  uint8_t salti;                       // 0 = questa scheda (il centro, al massimo uno)
  uint8_t qualita;                     // 0-3: pessimo, debole, buono, ottimo
  int8_t  rssi;                        // dBm; RADAR_RSSI_NULLO = non noto
  bool    router, capo, ponte, vesevos;
};

bool   rtInit(const AppInfo& a);                    // prepara i valori (controlli + [data]) e la coda dell'app (sostituisce quella con lo stesso nome). false = manca la memoria
void   rtFree(const char* name);                    // toglie la memoria dell'app (grafici e radar compresi)
bool   rtLoaded(const char* name);                  // c'e la memoria di questa app?
void   rtAttiva(const char* name);                  // l'app del turno: le funzioni qui sotto lavorano su di lei (NULL = nessuna)

// dal codice delle funzioni (dev_get / dev_set), sull'app del turno
bool   rtGet(const char* id, bool& isNum, long& iv, char* sv, size_t n);                 // false = id sconosciuto
bool   rtSetApp(const char* id, bool isNum, long iv, const char* sv, const char** why);  // false = valore non valido (why = motivo)
bool   rtRadarControlla(const RadarNodo* nodi, int n, const char** why);              // nomi doppi, padre sconosciuto, piu di un centro
bool   rtSetRadar(const char* id, const RadarNodo* nodi, int n, const char** why);    // nodi gia controllati; false = id non e un radar
bool   rtPop(char* id, bool& isNum, long& iv, char* sv, size_t n);                       // prossimo comando dalla pagina (false = coda vuota)

// dalla pagina e dalla shell, per nome dell'app
bool   rtSetWeb(const char* name, const char* id, const char* v, ErrBuf& err);          // valida, aggiorna il valore e mette in coda l'evento
bool   rtValuesJson(const char* name, HeapBuf& out);                                    // false = manca la memoria o il tetto (out da buttare). [{"id":..,"n":..} | {"id":..,"s":".."} | {"id":..,"a":[..]}] dei controlli ([] se l'app non c'e)
void   rtValuesText(const char* name, HeapBuf& out);                                    // comando "app out": una riga "  id = valore" per controllo (sul terminale, senza pagina)
#endif
