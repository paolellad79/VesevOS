// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_heap.cpp
// Mappa della RAM: ogni voce viene da una misura (heap di IDF, simboli del linker) o da una sottrazione dichiarata in vos_drv_heap.h.
// Pool dei programmi: multi_heap di ESP-IDF (components/heap/include/multi_heap.h) dentro un blocco unico.
#include "vos_drv_heap.h"
#include <multi_heap.h>
#include "vos_drv_sys.h"
#include "../boards/vos_board.h"

// Simboli del linker di ESP-IDF. "weak": se in questa versione mancano valgono nullptr e la voce resta "non misurata" (il link non si rompe).
extern "C" {
extern char _iram_start __attribute__((weak));
extern char _iram_end __attribute__((weak));
extern char _data_start __attribute__((weak));
extern char _data_end __attribute__((weak));
extern char _bss_start __attribute__((weak));
extern char _bss_end __attribute__((weak));
}

// Byte fra due simboli; -1 se uno manca o l'ordine e sbagliato.
static int32_t spanBytes(const char* a, const char* b) {
  if (!a || !b || b < a) return -1;
  return (int32_t)(b - a);
}

void drvMemMap(DrvMemMap& m) {
  m.sramNominal = (uint32_t)VOS_SRAM_KB * 1024UL;
  m.heapTotal = drvHeapTotal();
  m.heapFree = drvHeapFree();
  m.heapUsed = m.heapTotal > m.heapFree ? m.heapTotal - m.heapFree : 0;
  m.heapMin = drvHeapMinFree();
  m.heapMaxBlock = drvHeapMaxBlock();
  m.psramTotal = drvPsramTotal();
  m.psramFree = drvPsramFree();
  m.flashSize = drvFlashSize();

  m.fixedTotal = m.sramNominal > m.heapTotal ? m.sramNominal - m.heapTotal : 0;
  m.fixedIram = spanBytes(&_iram_start, &_iram_end);
  m.fixedData = spanBytes(&_data_start, &_data_end);
  m.fixedBss  = spanBytes(&_bss_start, &_bss_end);
  // Il resto ha senso solo se le tre voci sono tutte misurate e la somma non supera la parte fissa.
  m.fixedRest = -1;
  if (m.fixedIram >= 0 && m.fixedData >= 0 && m.fixedBss >= 0) {
    int64_t rest = (int64_t)m.fixedTotal - m.fixedIram - m.fixedData - m.fixedBss;
    if (rest >= 0) m.fixedRest = (int32_t)rest;
  }
}

// ---------- pool ----------
// In testa al blocco sta la maniglia dell'heap; il resto (allineato a 16 byte) e l'heap del pool.
struct DrvPool {
  multi_heap_handle_t heap;
  size_t dim;              // misura del blocco intero (per drvPoolAzzera)
};
#define POOL_TESTA  ((sizeof(DrvPool) + 15) & ~(size_t)15)
#define POOL_MINIMO 2048   // sotto questa misura l'heap non ha posto per i suoi dati

DrvPool* drvPoolCrea(size_t dim) {
  if (dim < POOL_TESTA + POOL_MINIMO) return nullptr;
  uint8_t* blocco = (uint8_t*)heap_caps_malloc(dim, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!blocco) blocco = (uint8_t*)heap_caps_malloc(dim, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!blocco) return nullptr;
  DrvPool* p = (DrvPool*)blocco;
  p->dim = dim;
  if (!drvPoolAzzera(p)) {
    heap_caps_free(blocco);
    return nullptr;
  }
  return p;
}

void* drvPoolAlloca(DrvPool* p, size_t n) {
  return multi_heap_malloc(p->heap, n);
}

void* drvPoolRialloca(DrvPool* p, void* q, size_t n) {
  return multi_heap_realloc(p->heap, q, n);
}

void drvPoolLibera(DrvPool* p, void* q) {
  multi_heap_free(p->heap, q);
}

size_t drvPoolDimBlocco(DrvPool* p, void* q) {
  return multi_heap_get_allocated_size(p->heap, q);
}

size_t drvPoolLibero(DrvPool* p) {
  return multi_heap_free_size(p->heap);
}

// multi_heap non ha una funzione per togliere un heap: tutto sta nel blocco, si libera quello (multi_heap.h, multi_heap_register).
void drvPoolCancella(DrvPool* p) {
  if (p) heap_caps_free(p);
}

// multi_heap_register scrive da capo i dati dell'heap nella zona data, senza nessun elenco globale (heap/multi_heap.c,
// multi_heap_register_impl): rifarlo sullo stesso blocco lo svuota. I blocchi che c'erano dentro spariscono, come con drvPoolCancella.
bool drvPoolAzzera(DrvPool* p) {
  p->heap = multi_heap_register((uint8_t*)p + POOL_TESTA, p->dim - POOL_TESTA);
  return p->heap != nullptr;
}
