// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_heap.h
// STRATO 1 (driver): memoria per dati grandi che vivono a lungo. Preferisce la PSRAM (la RAM interna e scarsa); se non c'e, usa la RAM normale.
// Vale solo per dati toccati da task (mai da interrupt, ne da codice che deve girare con la cache della flash spenta).
#pragma once
#include <stdlib.h>
#include <esp_heap_caps.h>

// Blocco azzerato di n byte. nullptr se non c'e memoria. Il chiamante controlla il risultato.
inline void* drvCallocBig(size_t n) {
  void* p = heap_caps_calloc(1, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : calloc(1, n);
}

// Blocco di n byte non azzerato: PSRAM se c'e, altrimenti RAM normale. nullptr se non c'e memoria.
inline void* drvMallocBig(size_t n) {
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : malloc(n);
}

// PSRAM e basta (nullptr se la scheda non ne ha o e piena): per i buffer che senza PSRAM non devono esistere.
inline void* drvPsramMalloc(size_t n) { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }

// Memoria interna (la PSRAM non e contata): totale, libera, minima dall'avvio, blocco libero piu grande.
inline uint32_t drvHeapTotal()    { return heap_caps_get_total_size(MALLOC_CAP_INTERNAL); }
inline uint32_t drvHeapFree()     { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL); }
inline uint32_t drvHeapMinFree()  { return heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL); }
inline uint32_t drvHeapMaxBlock() { return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL); }
// PSRAM: 0 se la scheda non ne ha
inline uint32_t drvPsramTotal()   { return heap_caps_get_total_size(MALLOC_CAP_SPIRAM); }
inline uint32_t drvPsramFree()    { return heap_caps_get_free_size(MALLOC_CAP_SPIRAM); }
inline bool     drvPsramPresent() { return drvPsramTotal() > 0; }   // la scheda ha la PSRAM?
// Controllo dell'integrita di tutto l'heap (RAM interna e PSRAM): false se un blocco e rovinato. Lento (decine di ms): solo dopo il sonno.
inline bool     drvHeapIntegra()  { return heap_caps_check_integrity_all(true); }

// Da ora in poi i blocchi di memoria di almeno `limit` byte (malloc, new) vanno in PSRAM e lasciano libera la RAM interna.
// Solo con la PSRAM presente (drvPsramTotal() > 0).
inline void drvExtmemEnable(size_t limit) { heap_caps_malloc_extmem_enable(limit); }

// ---- pool: un blocco unico con un heap suo dentro (multi_heap di ESP-IDF), per la memoria di UN programma ----
// Tutto cio che il programma chiede viene da li; alla fine si libera il blocco intero in un colpo (niente pezzetti sparsi nella RAM).
// Un pool lo usa un solo task alla volta (nessun blocco interno): chi lo crea lo passa al task che lo usa.
struct DrvPool;
DrvPool* drvPoolCrea(size_t dim);                        // PSRAM se c'e, altrimenti RAM interna; nullptr se non c'e un blocco libero di dim byte
void*    drvPoolAlloca(DrvPool* p, size_t n);            // nullptr = pool pieno
void*    drvPoolRialloca(DrvPool* p, void* q, size_t n); // come realloc; nullptr = pool pieno (q resta valido)
void     drvPoolLibera(DrvPool* p, void* q);
size_t   drvPoolDimBlocco(DrvPool* p, void* q);          // byte occupati dal blocco q (con l'arrotondamento dell'heap)
size_t   drvPoolLibero(DrvPool* p);                      // byte liberi nel pool
void     drvPoolCancella(DrvPool* p);                    // libera il blocco intero (i blocchi rimasti dentro spariscono con lui)
bool     drvPoolAzzera(DrvPool* p);                      // svuota il pool (come appena creato) senza liberare il blocco: per riusarlo

// Mappa della RAM in tre parti: totale nominale, parte fissa di sistema, parte variabile (heap interno).
// Campi di tipo int32_t: -1 = non misurato (mai un numero inventato). Tutto in byte.
struct DrvMemMap {
  uint32_t sramNominal;    // SRAM interna nominale del chip (boards: VOS_SRAM_KB)
  uint32_t fixedTotal;     // parte fissa = sramNominal - heapTotal (il programma non la usa mai come heap)
  int32_t  fixedIram;      // codice in IRAM (simboli del linker _iram_start/_iram_end)
  int32_t  fixedData;      // dati statici inizializzati (_data_start/_data_end)
  int32_t  fixedBss;       // dati statici azzerati (_bss_start/_bss_end)
  int32_t  fixedRest;      // resto = fixedTotal - le tre voci sopra (cache, ROM riservata, buffer del chip, intestazioni heap)
  uint32_t heapTotal;      // heap interno gestibile
  uint32_t heapUsed;       // = heapTotal - heapFree
  uint32_t heapFree;
  uint32_t heapMin;        // minimo storico dall'avvio
  uint32_t heapMaxBlock;   // blocco libero piu grande
  uint32_t psramTotal;     // 0 se la scheda non ne ha
  uint32_t psramFree;
  uint32_t flashSize;      // dimensione fisica rilevata dal chip (0 se non si legge)
};
void drvMemMap(DrvMemMap& m);
