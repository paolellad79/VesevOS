// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_funzioni_mem.cpp: memoria (tetto, PSRAM, pool delle app, blocchi vivi) e uscita (print) delle funzioni VesevOS (vedi vos_funzioni.cpp).
#include "vos_funzioni.h"
#if VOS_WITH_FUNZIONI
#include "../drivers/vos_drv_heap.h"
#include "vos_funzioni_int.h"

// ---------- memoria delle funzioni VesevOS ----------
// Ogni esecuzione (lo script, oppure ogni app) ha la sua memoria e il suo tetto: g_mem punta a quella del turno.
// - App (1.8.34b): un POOL, cioe un blocco unico riservato all'avvio (drvPoolCrea). Tutta la memoria della sua macchina viene da li;
//   alla fine il blocco si libera intero. Pool pieno = la macchina riceve "memoria esaurita" e l'app si ferma: le altre continuano.
// - Script e comandi: blocchi presi dall'heap (PSRAM se c'e), ognuno con un'intestazione (dimensione + elenco doppio). Finita
//   l'esecuzione funzioniLiberaTutto() libera TUTTO cio che e rimasto (dopo un errore di memoria possono restare piccoli blocchi).
struct BHdr { uint32_t size; uint32_t magic; BHdr* prev; BHdr* next; };
#define BHDR_SZ  ((sizeof(BHdr) + 7) & ~(size_t)7)
#define BMAGIC   0xB3E77CA5UL
namespace vosfunzioni {
MemoriaFunzioni  g_memScript = {};
MemoriaFunzioni* g_mem = &g_memScript;
UscitaFunzioni   g_uscScript = {};
UscitaFunzioni*  g_usc = &g_uscScript;
}

// ---- pool riservato all'avvio (1.8.35, schede senza PSRAM: VOS_WITH_RISERVA_APP) ----
// Preso una volta prima della rete e mai liberato: la prima app lo usa invece di ritagliare un blocco nel mezzo della RAM libera.
// Finita l'app torna disponibile e si svuota quando la prossima lo prende. Le altre app insieme creano il loro pool come prima.
static DrvPool* g_poolRiserva = NULL;
static size_t   g_poolRiservaDim = 0;
static bool     g_poolRiservaInUso = false;   // sotto g_mux

bool vosfunzioni::funzioniPoolRiserva(size_t dim) {
  if (g_poolRiserva) return true;
  g_poolRiserva = drvPoolCrea(dim);
  g_poolRiservaDim = dim;
  return g_poolRiserva != NULL;
}

bool vosfunzioni::funzioniPoolRiservaLibera() {
  portENTER_CRITICAL(&g_mux);
  bool libera = g_poolRiserva && !g_poolRiservaInUso;
  portEXIT_CRITICAL(&g_mux);
  return libera;
}

// Il pool riservato, vuoto, se e libero e della misura chiesta; altrimenti NULL.
static DrvPool* prendiRiserva(size_t dim) {
  DrvPool* p = NULL;
  portENTER_CRITICAL(&g_mux);
  if (g_poolRiserva && !g_poolRiservaInUso && dim == g_poolRiservaDim) {
    g_poolRiservaInUso = true;
    p = g_poolRiserva;
  }
  portEXIT_CRITICAL(&g_mux);
  if (p && !drvPoolAzzera(p)) {                            // non succede (stesso blocco, stessa misura): si ripiega su un pool nuovo
    portENTER_CRITICAL(&g_mux);
    g_poolRiservaInUso = false;
    portEXIT_CRITICAL(&g_mux);
    p = NULL;
  }
  return p;
}

// ---- pool dell'app ----
bool vosfunzioni::funzioniPoolCrea(MemoriaFunzioni& m, size_t dim) {
  m.pool = prendiRiserva(dim);
  if (!m.pool) m.pool = drvPoolCrea(dim);
  m.usati = m.picco = 0;
  return m.pool != NULL;
}

// Libera il pool intero (anche i blocchi rimasti dentro); quello riservato torna solo disponibile. Ritorna i byte che la macchina
// non aveva liberato.
size_t vosfunzioni::funzioniPoolCancella(MemoriaFunzioni& m) {
  size_t rimasti = m.usati;
  if (m.pool && m.pool == g_poolRiserva) {
    portENTER_CRITICAL(&g_mux);
    g_poolRiservaInUso = false;
    portEXIT_CRITICAL(&g_mux);
  } else {
    drvPoolCancella(m.pool);
  }
  m.pool = NULL;
  m.usati = 0;
  return rimasti;
}

static void* poolAlloca(MemoriaFunzioni& m, size_t n) {
  if (m.usati + n > FUNZIONI_MEMORIA_MAX) return NULL;
  void* p = drvPoolAlloca(m.pool, n);
  if (!p) return NULL;                                     // pool pieno: la macchina lancia "memoria esaurita"
  m.usati += drvPoolDimBlocco(m.pool, p);
  if (m.usati > m.picco) m.picco = m.usati;
  return p;
}

static void poolLibera(MemoriaFunzioni& m, void* q) {
  size_t dim = drvPoolDimBlocco(m.pool, q);
  m.usati = m.usati >= dim ? m.usati - dim : 0;
  drvPoolLibera(m.pool, q);
}

// Il ridimensionamento lo fa SEMPRE multi_heap_realloc, anche quando la misura nuova sembra stare nel blocco:
// drvPoolDimBlocco da la misura del BLOCCO, ma con il controllo dei bordi acceso (HEAP_POISONING) il bordo di
// guardia sta subito dopo la misura CHIESTA. Tenere lo stesso blocco faceva scrivere oltre il bordo
// ("CORRUPT HEAP: Bad tail", crash sulla C6 con 1.8.34b il 27/11/2026).
static void* poolRialloca(MemoriaFunzioni& m, void* q, size_t n) {
  size_t vecchia = drvPoolDimBlocco(m.pool, q);
  if (n > vecchia && m.usati - vecchia + n > FUNZIONI_MEMORIA_MAX) return NULL;
  void* r = drvPoolRialloca(m.pool, q, n);                 // se non c'e posto q resta valido
  if (!r) return NULL;
  m.usati = m.usati - vecchia + drvPoolDimBlocco(m.pool, r);
  if (m.usati > m.picco) m.picco = m.usati;
  return r;
}

// ---- le tre funzioni che la macchina chiama (funzioni_conf.h) ----
extern "C" void* vos_funzioni_alloca(size_t n) {
  if (n == 0) n = 1;
  MemoriaFunzioni& m = *g_mem;
  if (m.pool) return poolAlloca(m, n);
  if (m.usati + n > FUNZIONI_MEMORIA_MAX) return NULL;
  uint8_t* p = (uint8_t*)drvMallocBig(n + BHDR_SZ);       // PSRAM se c'e, altrimenti RAM normale
  if (!p) return NULL;
  BHdr* h = (BHdr*)p;
  BHdr* primo = (BHdr*)m.vivi;
  h->size = (uint32_t)n; h->magic = BMAGIC; h->prev = NULL; h->next = primo;
  if (primo) primo->prev = h;
  m.vivi = h;
  m.usati += n;
  if (m.usati > m.picco) m.picco = m.usati;
  return p + BHDR_SZ;
}
extern "C" void vos_funzioni_libera(void* q) {
  if (!q) return;
  MemoriaFunzioni& m = *g_mem;                             // un blocco lo libera sempre la VM che l'ha chiesto (stesso turno)
  if (m.pool) { poolLibera(m, q); return; }
  BHdr* h = (BHdr*)((uint8_t*)q - BHDR_SZ);
  if (h->magic != BMAGIC) return;                          // non e un nostro blocco (o gia liberato): non toccare
  if (h->prev) h->prev->next = h->next; else m.vivi = h->next;
  if (h->next) h->next->prev = h->prev;
  m.usati = m.usati >= h->size ? m.usati - h->size : 0;
  h->magic = 0;
  free(h);
}
extern "C" void* vos_funzioni_rialloca(void* q, size_t n) {
  if (!q) return vos_funzioni_alloca(n);
  if (n == 0) { vos_funzioni_libera(q); return NULL; }
  if (g_mem->pool) return poolRialloca(*g_mem, q, n);
  size_t old = ((BHdr*)((uint8_t*)q - BHDR_SZ))->size;
  if (n <= old) return q;                                  // piu piccolo: il blocco resta com'e
  if (g_mem->usati - old + n > FUNZIONI_MEMORIA_MAX) return NULL;
  void* r = vos_funzioni_alloca(n);
  if (!r) return NULL;
  memcpy(r, q, old);
  vos_funzioni_libera(q);
  return r;
}
// libera tutto cio che e rimasto (per un'app: il pool intero); ritorna i byte che il motore delle funzioni non aveva liberato
size_t vosfunzioni::funzioniLiberaTutto() {
  MemoriaFunzioni& m = *g_mem;
  if (m.pool) return funzioniPoolCancella(m);
  size_t left = 0;
  while (m.vivi) {
    BHdr* h = (BHdr*)m.vivi;
    left += h->size;
    m.vivi = h->next;
    h->magic = 0;
    free(h);
  }
  m.usati = 0;
  return left;
}

// ---------- uscita (print) ----------
// Il lettore (pagina web, shell) copia i buffer sotto g_mux: qui si scrive sotto lo stesso blocco (solo memcpy/memmove, nessuna chiamata
// che possa saltare con longjmp). L'uscita e quella del turno (g_usc: lo script o l'app).
extern "C" void vos_funzioni_scrivi(const char* b, size_t n) {
  portENTER_CRITICAL(&g_mux);
  UscitaFunzioni& u = *g_usc;
  if (g_toErr) {
    size_t room = sizeof(u.e) - 1 - u.elen; if (n > room) n = room;
    memcpy(u.e + u.elen, b, n); u.elen += n; u.e[u.elen] = 0;
  } else {
    size_t room = FUNZIONI_USCITA_MAX - u.olen;
    if (g_bg) {                                            // script in /sbin e app: si tiene la parte piu recente
      if (n > FUNZIONI_USCITA_MAX) { b += n - FUNZIONI_USCITA_MAX; n = FUNZIONI_USCITA_MAX; u.otrunc = true; }
      if (n > room) { size_t drop = n - room; memmove(u.o, u.o + drop, u.olen - drop); u.olen -= drop; u.otrunc = true; }
    } else if (n > room) { n = room; u.otrunc = true; }
    memcpy(u.o + u.olen, b, n); u.olen += n; u.o[u.olen] = 0;
  }
  portEXIT_CRITICAL(&g_mux);
}
#endif
