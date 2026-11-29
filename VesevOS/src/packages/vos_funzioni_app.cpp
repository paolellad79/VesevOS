// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_funzioni_app.cpp: il motore delle app (1.8.34). Piu app avviate INSIEME, nello stesso task e a turno: ogni app ha la sua
// macchina delle funzioni, la sua memoria (con il suo tetto), la sua uscita e i suoi controlli. A ogni giro (circa ogni 20 ms) ogni app
// riceve i comandi della pagina (on_set), gli eventi del Bluetooth e, una volta al secondo, on_tick. Un'app che si ferma in una funzione
// (sleep o un calcolo lungo) ferma per quel tempo anche le altre; senza pause per 3 secondi viene fermata. Le reti (Wi-Fi, Thread, ponte)
// lavorano nel firmware anche mentre un'app aspetta il suo turno.
// Nessun numero massimo fisso: le app stanno in un elenco collegato. Il freno e la RAM (controllo in vos_funzioni.cpp) e il limite
// facoltativo dell'Amministratore. Risorse esclusive (LED, tasto, gpio:N): una sola app alla volta, controllate all'avvio.
#include "vos_funzioni_int.h"
#if VOS_WITH_FUNZIONI
#include "../third_party/funzioni/src/funzioni.h"
#include "../core/vos_i18n.h"
#include "vos_app_rt.h"
#include "vos_btn.h"

#define APP_EVENTI_TURNO  RT_EVQ     // comandi della pagina gestiti in un turno (la coda intera)
#define APP_BLE_TURNO     4          // eventi del Bluetooth gestiti in un turno

// Due elenchi, sempre sotto g_mux:
// - g_riservate: app che si stanno preparando (codice e controlli); le tocca solo chi le avvia, il motore non le vede;
// - g_elenco: app pronte, in corso e al massimo una finita (la sua uscita si legge ancora). Chi avvia aggiunge solo in testa;
//   togliere e liberare lo fa solo il task del motore (o chi avvia, quando il motore non gira).
static ContestoApp* g_riservate = NULL;
static ContestoApp* g_elenco = NULL;

// ---------- permessi e risorse ----------
static bool inUse(const char* use, const char* w, size_t n) {       // la parola w (lunga n) e nel use=?
  const char* p = use;
  while (*p) {
    const char* e = strchr(p, ',');
    size_t l = e ? (size_t)(e - p) : strlen(p);
    if (l == n && strncmp(p, w, n) == 0) return true;
    if (!e) break;
    p = e + 1;
  }
  return false;
}

static bool esclusiva(const char* w, size_t n) {                    // risorsa che una sola app alla volta puo usare
  static const char* const kEsclusive[] = { "led_rgb1", "led1", "led", "led2", "btn" };
  for (const char* r : kEsclusive) {
    if (strlen(r) == n && strncmp(r, w, n) == 0) return true;
  }
  return n > 5 && strncmp(w, "gpio:", 5) == 0;
}

bool vosfunzioni::funzioniAppUsaLed(const char* use) {
  return inUse(use, "led_rgb1", 8) || inUse(use, "led1", 4) || inUse(use, "led", 3) || inUse(use, "led2", 4);
}

// ---------- elenchi ----------
// L'app viva (riservata, pronta o in corso) con questo nome, in uno dei due elenchi. Con g_mux preso.
static ContestoApp* trovaViva(const char* name) {
  ContestoApp* elenchi[2] = { g_riservate, g_elenco };
  for (ContestoApp* x : elenchi) {
    for (; x; x = x->dopo) {
      if (x->stato != APP_FINITA && strcmp(x->name, name) == 0) return x;
    }
  }
  return NULL;
}

static int contaVive() {                                             // con g_mux preso
  int n = 0;
  ContestoApp* elenchi[2] = { g_riservate, g_elenco };
  for (ContestoApp* x : elenchi) {
    for (; x; x = x->dopo) {
      if (x->stato != APP_FINITA) n++;
    }
  }
  return n;
}

static void stacca(ContestoApp*& testa, ContestoApp* c) {           // con g_mux preso
  ContestoApp** p = &testa;
  while (*p && *p != c) p = &(*p)->dopo;
  if (*p) *p = c->dopo;
}

// La prima risorsa esclusiva di c gia usata da un'altra app viva: nome della risorsa in ris, dell'app in chi. Con g_mux preso.
static bool conflitto(const ContestoApp* c, char* ris, size_t rcap, char* chi, size_t ccap) {
  ContestoApp* elenchi[2] = { g_riservate, g_elenco };
  const char* p = c->use;
  while (*p) {
    const char* e = strchr(p, ',');
    size_t l = e ? (size_t)(e - p) : strlen(p);
    for (const ContestoApp* x : elenchi) {
      for (; esclusiva(p, l) && x; x = x->dopo) {
        if (x == c || x->stato == APP_FINITA || !inUse(x->use, p, l)) continue;
        snprintf(ris, rcap, "%.*s", (int)l, p);
        snprintf(chi, ccap, "%s", x->name);
        return true;
      }
    }
    if (!e) break;
    p = e + 1;
  }
  return false;
}

static void libera(ContestoApp* c) {
  if (c->mem.pool) funzioniPoolCancella(c->mem);                    // app che non e mai partita: il suo pool c'e ancora
  free(c->codice);
  free(c);                                                           // heap_caps_calloc: free va bene per ogni memoria
}

bool vosfunzioni::funzioniAppRiserva(ContestoApp* c, int limite, ErrBuf& err) {
  char ris[16] = "", chi[25] = "";
  bool doppia = false, pieno = false, occupata = false;
  portENTER_CRITICAL(&g_mux);
  doppia = trovaViva(c->name) != NULL;
  pieno = !doppia && limite > 0 && contaVive() >= limite;
  occupata = !doppia && !pieno && conflitto(c, ris, sizeof ris, chi, sizeof chi);
  if (!doppia && !pieno && !occupata) {
    c->stato = APP_RISERVATA;
    c->dopo = g_riservate;
    g_riservate = c;
  }
  portEXIT_CRITICAL(&g_mux);
  if (doppia) err = tr("App gia in esecuzione");
  else if (pieno) err.setf(tr("Limite raggiunto: al massimo %d app avviate insieme (lo cambia l'Amministratore)"), limite);
  else if (occupata) err.setf(tr("La risorsa %s e gia usata dall'app %s"), ris, chi);
  return !doppia && !pieno && !occupata;
}

int vosfunzioni::funzioniAppPronta(ContestoApp* c) {
  int esito;
  portENTER_CRITICAL(&g_mux);
  stacca(g_riservate, c);
  if (g_busy && !g_modoApp) {
    esito = APP_MOTORE_OCCUPATO;                                     // nel frattempo e partito uno script
  } else {
    c->stato = APP_PRONTA;
    c->dopo = g_elenco;
    g_elenco = c;
    esito = APP_MOTORE_GIRA;
    if (!g_busy) { g_busy = true; g_modoApp = true; g_stop = false; esito = APP_MOTORE_DA_AVVIARE; }
  }
  portEXIT_CRITICAL(&g_mux);
  if (esito == APP_MOTORE_OCCUPATO) libera(c);
  return esito;
}

void vosfunzioni::funzioniAppTogli(ContestoApp* c) {
  portENTER_CRITICAL(&g_mux);
  stacca(g_riservate, c);
  stacca(g_elenco, c);
  portEXIT_CRITICAL(&g_mux);
  libera(c);
}

// ---------- il turno di un'app ----------
static void attiva(ContestoApp* c) {
  portENTER_CRITICAL(&g_mux);
  g_attiva = c;
  g_mem = &c->mem;
  g_usc = &c->usc;
  portEXIT_CRITICAL(&g_mux);
  g_app = true; g_cmd = false; g_bg = true; g_admin = false;
  g_appAdmin = c->appAdmin;
  snprintf(g_name, sizeof g_name, "%s", c->name);
  snprintf(g_use, sizeof g_use, "%s", c->use);
  rtAttiva(c->name);
}

static bool appHas(bvm* vm, const char* fn) {
  int base = be_top(vm);
  bool ok = be_getglobal(vm, fn) && be_isfunction(vm, -1);
  be_pop(vm, be_top(vm) - base);
  return ok;
}

// chiama on_set(id, valore) o on_tick(). 0 = bene. Altro = errore (nella pila resta l'eccezione: la pulisce il chiamante).
static int appCall(bvm* vm, const char* fn, const char* id, bool isNum, long iv, const char* sv) {
  int base = be_top(vm);
  if (!be_getglobal(vm, fn) || !be_isfunction(vm, -1)) { be_pop(vm, be_top(vm) - base); return 0; }   // la funzione non c'e: niente da fare
  int argc = 0;
  if (id) { be_pushstring(vm, id); argc = 2; if (isNum) be_pushint(vm, (bint)iv); else be_pushstring(vm, sv); }
  int r = be_pcall(vm, argc);
  if (r == 0) be_pop(vm, be_top(vm) - base);
  return r;
}

// Fine dell'app (finita da sola, fermata o con un errore): la sua macchina sparisce, restano uscita, errore e valori dei controlli.
static void chiudi(ContestoApp* c, int r) {
  if (r != 0 && (c->ferma || g_stop)) r = 0;                        // fermata a mano: non e un errore
  if (r == BE_MALLOC_FAIL) {                                          // il pool dell'app e pieno: si ferma solo lei
    g_toErr = true;
    be_writestring("memory_error: ");
    be_writestring(tr("memoria dell'app esaurita"));
    be_writestring("\n");
    g_toErr = false;
  }
  else if (r != 0 && c->vm) { g_toErr = true; be_dumpexcept(c->vm); g_toErr = false; }
  if (c->vm) be_vm_delete(c->vm);
  c->vm = NULL;
  c->ok = (r == 0);
  c->durataMs = funzioniInizioTurno() - c->avvioMs;
  funzioniChiudi(c->name, true, c->ok, c->durataMs, inUse(c->use, "btn", 3), funzioniAppUsaLed(c->use), true);
  // resta una sola app finita: la precedente se ne va (con i valori dei suoi controlli, se non e stata riavviata)
  ContestoApp* vecchia = NULL;
  portENTER_CRITICAL(&g_mux);
  for (ContestoApp* x = g_elenco; x; x = x->dopo) {
    if (x->stato == APP_FINITA && x != c) vecchia = x;
  }
  if (vecchia) stacca(g_elenco, vecchia);
  c->stato = APP_FINITA;
  bool riavviata = vecchia && trovaViva(vecchia->name) != NULL;
  portEXIT_CRITICAL(&g_mux);
  if (vecchia && !riavviata) rtFree(vecchia->name);
  if (vecchia) libera(vecchia);
}

// Primo turno: macchina, funzioni permesse, codice. Se l'app non ha on_set, on_tick ne eventi Bluetooth finisce con il suo codice.
static void avvia(ContestoApp* c) {
  c->avvioMs = funzioniInizioTurno();
  c->ultimoTick = c->avvioMs;
  c->stato = APP_IN_CORSO;
  c->vm = be_vm_new();
  if (!c->vm) {
    portENTER_CRITICAL(&g_mux);
    snprintf(c->usc.e, sizeof c->usc.e, "%s", "memoria insufficiente per l'app");
    c->usc.elen = strlen(c->usc.e);
    portEXIT_CRITICAL(&g_mux);
    chiudi(c, 1);
    return;
  }
  funzioniPreparaVm(c->vm);
  int r = be_loadstring(c->vm, c->codice);
  free(c->codice);
  c->codice = NULL;
  if (r == 0) r = be_pcall(c->vm, 0);
  if (r != 0) { chiudi(c, r); return; }
  c->suSet = appHas(c->vm, "on_set");
  c->suTick = appHas(c->vm, "on_tick");
  c->suBle = useHas("ble") && (appHas(c->vm, "on_write") || appHas(c->vm, "on_read"));
  if (!c->suSet && !c->suTick && !c->suBle) chiudi(c, 0);           // nessuna funzione: l'app ha finito con il suo codice
}

// Un turno: i comandi della pagina, gli eventi del Bluetooth, on_tick se e passato un secondo. 0 = bene, altro = errore.
static int passo(ContestoApp* c) {
  uint32_t ora = funzioniInizioTurno();
  for (int k = 0; k < APP_EVENTI_TURNO; k++) {
    char id[13], sv[RT_TXT + 1];
    bool isNum;
    long iv;
    if (!rtPop(id, isNum, iv, sv, sizeof sv)) break;
    if (!c->suSet) continue;
    int r = appCall(c->vm, "on_set", id, isNum, iv, sv);
    if (r != 0) return r;
  }
  for (int k = 0; c->suBle && k < APP_BLE_TURNO; k++) {
    bool did;
    int r = funzioniBleSmista(c->vm, did);
    if (r != 0) return r;
    if (!did) break;
  }
  if (c->suTick && (int32_t)(ora - c->ultimoTick) >= 1000) {
    c->ultimoTick = ora;
    funzioniInizioTurno();
    return appCall(c->vm, "on_tick", NULL, false, 0, NULL);
  }
  return 0;
}

// Un giro del motore su tutte le app (lo chiama il task ogni ~20 ms). false = non resta nessuna app: il motore e gia libero.
bool vosfunzioni::funzioniAppGiro() {
  for (ContestoApp* c = g_elenco; c; c = c->dopo) {                 // solo questo task toglie elementi; chi avvia aggiunge in testa
    if (c->stato == APP_FINITA) continue;
    attiva(c);
    if (c->stato == APP_PRONTA) {
      if (c->ferma || g_stop) { c->avvioMs = funzioniInizioTurno(); chiudi(c, 0); }
      else avvia(c);
      continue;
    }
    int r = (c->ferma || g_stop) ? 0 : passo(c);
    if (r != 0 || c->ferma || g_stop) chiudi(c, r);
  }
  portENTER_CRITICAL(&g_mux);
  g_attiva = NULL;
  g_mem = &g_memScript;
  g_usc = &g_uscScript;
  bool vive = false;
  for (ContestoApp* x = g_elenco; x; x = x->dopo) {                 // le riservate non contano: quando sono pronte riavviano il motore
    if (x->stato != APP_FINITA) vive = true;
  }
  if (!vive) { g_busy = false; g_modoApp = false; }                  // nessuna app: il motore torna libero
  portEXIT_CRITICAL(&g_mux);
  rtAttiva(NULL);
  return vive;
}

// ---------- domande dalla pagina, dalla shell e dai Task ----------
bool vosfunzioni::funzioniAppChiediStop(const char* name) {
  portENTER_CRITICAL(&g_mux);
  ContestoApp* c = trovaViva(name);
  if (c) c->ferma = true;
  portEXIT_CRITICAL(&g_mux);
  return c != NULL;
}

bool funzioniAppAvviata(const char* name) {
  portENTER_CRITICAL(&g_mux);
  bool si = trovaViva(name) != NULL;
  portEXIT_CRITICAL(&g_mux);
  return si;
}

int funzioniAppAvviate() {
  portENTER_CRITICAL(&g_mux);
  int n = contaVive();
  portEXIT_CRITICAL(&g_mux);
  return n;
}

bool funzioniUltimaEApp(const char* name) {
  bool si = false;
  portENTER_CRITICAL(&g_mux);
  for (ContestoApp* x = g_elenco; x; x = x->dopo) {
    if (strcmp(x->name, name) == 0) si = true;
  }
  portEXIT_CRITICAL(&g_mux);
  return si;
}

int funzioniAppElenco(char names[][25], int max) {
  int n = 0;
  portENTER_CRITICAL(&g_mux);
  for (ContestoApp* x = g_elenco; x && n < max; x = x->dopo) {
    memcpy(names[n], x->name, sizeof x->name);
    n++;
  }
  portEXIT_CRITICAL(&g_mux);
  return n;
}

int vosfunzioni::funzioniAppInfo(InfoEsecuzioneFunzioni* r, int max, uint32_t ora) {
  int n = 0;
  portENTER_CRITICAL(&g_mux);
  for (ContestoApp* x = g_elenco; x && n < max; x = x->dopo) {
    if (x->stato != APP_IN_CORSO) continue;
    InfoEsecuzioneFunzioni& i = r[n++];
    memset(&i, 0, sizeof i);
    memcpy(i.name, x->name, sizeof i.name);
    i.app = true;
    memcpy(i.use, x->use, sizeof i.use);
    i.seconds = (ora - x->avvioMs) / 1000;
    i.memory = (uint32_t)x->mem.usati;
  }
  portEXIT_CRITICAL(&g_mux);
  return n;
}

// Copia di uscita ed errore di un'app (sull'heap: sullo stack del web server non c'e posto). Copiata sotto g_mux, solo memcpy.
namespace {
struct CopiaUscita {
  UscitaFunzioni* u = nullptr;
  bool trovata = false, viva = false, ok = false;
  uint32_t ms = 0;
  explicit CopiaUscita(const char* name) {
    u = (UscitaFunzioni*)malloc(sizeof(UscitaFunzioni));
    if (!u) return;
    portENTER_CRITICAL(&g_mux);
    for (ContestoApp* x = g_elenco; x; x = x->dopo) {
      if (strcmp(x->name, name) != 0) continue;
      if (trovata && x->stato == APP_FINITA) continue;               // la viva vale piu della finita con lo stesso nome
      memcpy(u, &x->usc, sizeof *u);
      trovata = true;
      viva = x->stato != APP_FINITA;
      ok = x->ok;
      ms = x->durataMs;
    }
    portEXIT_CRITICAL(&g_mux);
    if (!trovata) { u->olen = u->elen = 0; u->otrunc = false; }
    u->o[u->olen] = 0;
    u->e[u->elen] = 0;
  }
  ~CopiaUscita() { free(u); }
  CopiaUscita(const CopiaUscita&) = delete;
  CopiaUscita& operator=(const CopiaUscita&) = delete;
};
}  // namespace

bool funzioniUscitaAppJson(const char* name, HeapBuf& o) {
  CopiaUscita c(name);
  if (!c.u) return false;
  o.add("\"out\":\""); o.addJson(c.u->o, c.u->olen);
  o.add("\",\"err\":\""); o.addJson(c.u->e, c.u->elen);
  o.add("\",\"ms\":"); o.addUint(c.ms);
  o.add(",\"last\":"); o.add(!c.trovata || c.viva ? "-1" : (c.ok ? "1" : "0"));
  return !(o.oom() || o.over());
}

void funzioniTestoUscitaApp(const char* name, HeapBuf& o) {
  CopiaUscita c(name);
  if (!c.u) return;
  o.addf("App: %s", name);
  if (c.viva) { o.add("  ("); o.add(tr("in corso")); o.add(')'); }
  o.add('\n');
  if (c.u->olen) {
    o.add(c.u->o, c.u->olen);
    if (c.u->otrunc) { o.add("\n... ("); o.add(tr("le righe piu vecchie sono state tolte")); o.add(')'); }
    if (c.u->o[c.u->olen - 1] != '\n') o.add('\n');
  }
  if (c.u->elen) { o.add(c.u->e, c.u->elen); if (c.u->e[c.u->elen - 1] != '\n') o.add('\n'); }
  if (!c.u->olen && !c.u->elen) { o.add(tr("Nessuna uscita")); o.add('\n'); }
}
#endif
