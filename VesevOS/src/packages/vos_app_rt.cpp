// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_app_rt.cpp (vedi vos_app_rt.h)
#include "vos_app_rt.h"
#if VOS_WITH_FUNZIONI
#include <stdlib.h>
#include <string.h>
#include <freertos/FreeRTOS.h>   // mutex (SemaphoreHandle_t)
#include <freertos/semphr.h>
#include "../core/vos_i18n.h"
#include "../core/vos_util.h"
#include "../core/vos_vdesc.h"

// k: s l c t i r b g oppure d (dato). nodi: solo il radar (r), RADAR_NODI_MAX posti sull'heap; nn = quanti ne ha scritti l'app.
struct Slot { char k; char id[13]; long iv, mn, mx; char sv[RT_TXT + 1]; int32_t* ring; uint16_t pts, head, cnt; RadarNodo* nodi; uint8_t nn; };
struct Ev { uint8_t slot; bool isNum; long iv; char sv[RT_TXT + 1]; };
// La memoria di UNA app (sull'heap, circa 2,6 KB): le app avviate stanno in un elenco collegato, senza un numero massimo fisso.
struct RtApp {
  RtApp* dopo;
  char name[25];
  Slot slot[RT_SLOTS];
  int n;
  Ev ev[RT_EVQ];
  int evHead, evN;
};
static RtApp* g_elenco = NULL;     // tutte le app con la loro memoria
static RtApp* g_cur = NULL;        // l'app del turno (codice dell'app: dev_get, dev_set, coda)
static SemaphoreHandle_t g_mx = NULL;

static void lock() { if (!g_mx) g_mx = xSemaphoreCreateMutex(); if (g_mx) xSemaphoreTake(g_mx, portMAX_DELAY); }
static void unlock() { if (g_mx) xSemaphoreGive(g_mx); }

static bool hex6(const char* s, char* out) {                    // "rrggbb" o "#rrggbb" -> minuscolo, 6 cifre
  if (*s == '#') s++;
  if (strlen(s) != 6) return false;
  for (int i = 0; i < 6; i++) { char c = s[i]; if (c >= 'A' && c <= 'F') c += 32; if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false; out[i] = c; }
  out[6] = 0; return true;
}
static bool cleanTxt(const char* in, char* out) {               // massimo 40 caratteri, niente caratteri di controllo
  size_t n = strlen(in); if (n > RT_TXT) return false;
  for (size_t i = 0; i < n; i++) { unsigned char c = (unsigned char)in[i]; if (c < 32 || c == 127) return false; }
  memcpy(out, in, n + 1); return true;
}
static bool parseLong(const char* s, long& v) {
  if (!*s) return false;
  size_t i = (*s == '-') ? 1 : 0;
  if (!s[i] || strlen(s + i) > 7) return false;
  for (size_t k = i; s[k]; k++) if (s[k] < '0' || s[k] > '9') return false;
  v = atol(s); return true;
}
static void ringPush(Slot& s, long v) {
  if (!s.ring || s.pts == 0) return;
  if (v > 2000000000L) v = 2000000000L;
  if (v < -2000000000L) v = -2000000000L;
  s.ring[s.head] = (int32_t)v; s.head = (uint16_t)((s.head + 1) % s.pts); if (s.cnt < s.pts) s.cnt++; s.iv = v;
}

// cerca l'app per nome (con il mutex gia preso)
static RtApp* trova(const char* name) {
  for (RtApp* a = g_elenco; a; a = a->dopo) {
    if (strcmp(a->name, name) == 0) return a;
  }
  return NULL;
}

// toglie l'app dall'elenco e libera grafici e radar (con il mutex gia preso)
static void togli(RtApp* x) {
  RtApp** p = &g_elenco;
  while (*p && *p != x) p = &(*p)->dopo;
  if (*p) *p = x->dopo;
  if (g_cur == x) g_cur = NULL;
  for (int i = 0; i < x->n; i++) {
    free(x->slot[i].ring);
    free(x->slot[i].nodi);
  }
  free(x);
}

void rtFree(const char* name) {
  lock();
  RtApp* x = trova(name);
  if (x) togli(x);
  unlock();
}

bool rtLoaded(const char* name) {
  lock();
  bool ok = trova(name) != NULL;
  unlock();
  return ok;
}

void rtAttiva(const char* name) {
  lock();
  g_cur = name ? trova(name) : NULL;
  unlock();
}

bool rtInit(const AppInfo& a) {
  RtApp* x = (RtApp*)calloc(1, sizeof(RtApp));
  if (!x) return false;
  strncpy(x->name, a.name, sizeof(x->name) - 1);
  for (int i = 0; i < a.nctl && x->n < RT_SLOTS; i++) {
    Slot& s = x->slot[x->n++]; const AppCtl& c = a.ctl[i];
    s.k = c.k; strncpy(s.id, c.id, 12); s.id[12] = 0; s.mn = c.mn; s.mx = c.mx; s.pts = c.pts;
    if (c.k == 'l') s.iv = c.mn;
    if (c.k == 'c') strcpy(s.sv, "000000");
    if (c.k == 'g') { s.ring = (int32_t*)malloc(sizeof(int32_t) * c.pts); if (!s.ring) s.pts = 0; }
    if (c.k == 'r') s.nodi = (RadarNodo*)malloc(sizeof(RadarNodo) * RADAR_NODI_MAX);   // NULL = manca la memoria: dev_set dara errore
  }
  // [data]: chiave=valore. Se la chiave e un controllo, e il suo valore iniziale; altrimenti e un dato dell'app
  LineIter lines{std::string_view(a.data)};
  std::string_view ln;
  while (lines.next(ln)) {
    size_t q = ln.find('=');
    if (q == std::string_view::npos || q < 1) continue;
    char k[RT_TXT + 1], v[RT_TXT + 1];                          // chiave (max 12) e valore (max 40) sono gia stati controllati da appParse
    if (!viewCopy(k, sizeof k, ln.substr(0, q)) || !viewCopy(v, sizeof v, ln.substr(q + 1))) continue;
    int f = -1; for (int i = 0; i < x->n; i++) if (!strcmp(k, x->slot[i].id)) f = i;
    if (f < 0) {
      if (x->n >= RT_SLOTS) continue;
      Slot& s = x->slot[x->n++]; s.k = 'd'; strncpy(s.id, k, 12); s.id[12] = 0; strncpy(s.sv, v, RT_TXT); s.sv[RT_TXT] = 0; continue;
    }
    Slot& s = x->slot[f]; long n;
    if (s.k == 's') s.iv = (!strcmp(v, "1") || !strcmp(v, "true")) ? 1 : 0;
    else if (s.k == 'l') { if (parseLong(v, n)) s.iv = n < s.mn ? s.mn : n > s.mx ? s.mx : n; }
    else if (s.k == 'c') { char h[8]; if (hex6(v, h)) strcpy(s.sv, h); }
    else if (s.k == 't' || s.k == 'i') { char t[RT_TXT + 1]; if (cleanTxt(v, t)) strcpy(s.sv, t); }
    else if (s.k == 'g') { if (parseLong(v, n)) ringPush(s, n); }
  }
  lock();
  RtApp* vecchia = trova(a.name);                                  // la stessa app avviata di nuovo: la memoria vecchia se ne va
  if (vecchia) togli(vecchia);
  x->dopo = g_elenco;
  g_elenco = x;
  unlock();
  return true;
}

static int find(const RtApp* a, const char* id) {
  if (!a) return -1;
  for (int i = 0; i < a->n; i++) {
    if (strcmp(a->slot[i].id, id) == 0) return i;
  }
  return -1;
}

bool rtGet(const char* id, bool& isNum, long& iv, char* sv, size_t n) {
  lock(); int i = find(g_cur, id); bool ok = i >= 0;
  if (ok) {
    Slot& s = g_cur->slot[i]; isNum = (s.k == 's' || s.k == 'l' || s.k == 'b' || s.k == 'g' || s.k == 'r'); iv = s.k == 'r' ? s.nn : s.iv;   // radar: quanti nodi
    strncpy(sv, s.sv, n - 1); sv[n - 1] = 0;
  }
  unlock(); return ok;
}

bool rtSetApp(const char* id, bool isNum, long iv, const char* sv, const char** why) {
  static char numbuf[16];
  lock(); int i = find(g_cur, id);
  if (i < 0) { unlock(); *why = "id sconosciuto"; return false; }
  Slot& s = g_cur->slot[i]; bool ok = true; *why = "";
  switch (s.k) {
    case 's': { long v = isNum ? iv : (sv && (strcmp(sv, "1") == 0 || strcmp(sv, "true") == 0)); s.iv = v ? 1 : 0; break; }
    case 'b': s.iv = (isNum ? iv : 0) ? 1 : 0; break;
    case 'l': { long v = iv; if (!isNum) { if (!sv || !parseLong(sv, v)) { ok = false; *why = "serve un numero"; break; } } s.iv = v < s.mn ? s.mn : v > s.mx ? s.mx : v; break; }
    case 'g': { long v = iv; if (!isNum) { if (!sv || !parseLong(sv, v)) { ok = false; *why = "serve un numero"; break; } } ringPush(s, v); break; }
    case 'c': { char h[8]; if (isNum || !sv || !hex6(sv, h)) { ok = false; *why = "colore non valido (6 cifre esadecimali)"; } else strcpy(s.sv, h); break; }
    case 'r': ok = false; *why = "il radar vuole una lista di nodi (mappe con nome, salti, padre, qualita...)"; break;
    default: {                                                       // t, d: testo
      char t[RT_TXT + 1];
      if (isNum) { snprintf(numbuf, sizeof(numbuf), "%ld", iv); sv = numbuf; }
      if (!sv || !cleanTxt(sv, t)) { ok = false; *why = "testo troppo lungo (massimo 40) o con caratteri di controllo"; } else strcpy(s.sv, t);
    }
  }
  unlock(); return ok;
}

bool rtPop(char* id, bool& isNum, long& iv, char* sv, size_t n) {
  lock(); RtApp* a = g_cur; bool ok = a && a->evN > 0;
  if (ok) {
    Ev& e = a->ev[a->evHead]; strncpy(id, a->slot[e.slot].id, 12); id[12] = 0; isNum = e.isNum; iv = e.iv; strncpy(sv, e.sv, n - 1); sv[n - 1] = 0;
    a->evHead = (a->evHead + 1) % RT_EVQ; a->evN--;
  }
  unlock(); return ok;
}

bool rtSetWeb(const char* name, const char* id, const char* v, ErrBuf& err) {
  lock();
  RtApp* a = trova(name);
  int i = strlen(id) <= 12 ? find(a, id) : -1;
  if (i < 0 || a->slot[i].k == 'g' || a->slot[i].k == 'd') { unlock(); err = tr("Controllo non valido"); return false; }
  if (a->slot[i].k == 'i' || a->slot[i].k == 'r') { unlock(); err = tr("Controllo in sola lettura: lo scrive solo l'app"); return false; }
  Slot& s = a->slot[i]; Ev e; memset(&e, 0, sizeof(e)); e.slot = (uint8_t)i;
  if (s.k == 's') { if (!strcmp(v, "1") || !strcmp(v, "true")) e.iv = 1; else if (!strcmp(v, "0") || !strcmp(v, "false")) e.iv = 0; else { unlock(); err = tr("Valore non valido"); return false; } e.isNum = true; }
  else if (s.k == 'b') { e.iv = 1; e.isNum = true; }
  else if (s.k == 'l') { long n; if (!parseLong(v, n) || n < s.mn || n > s.mx) { unlock(); err = tr("Valore fuori limite"); return false; } e.iv = n; e.isNum = true; }
  else if (s.k == 'c') { char h[8]; if (!hex6(v, h)) { unlock(); err = tr("Valore non valido"); return false; } strcpy(e.sv, h); }
  else { char t[RT_TXT + 1]; if (!cleanTxt(v, t)) { unlock(); err = tr("Valore non valido"); return false; } strcpy(e.sv, t); }
  if (a->evN >= RT_EVQ) { unlock(); err = tr("App occupata, riprova"); return false; }
  if (s.k == 's' || s.k == 'l') s.iv = e.iv; else if (s.k == 'c' || s.k == 't') strcpy(s.sv, e.sv);
  a->ev[(a->evHead + a->evN) % RT_EVQ] = e; a->evN++;
  unlock(); return true;
}

// ---------- radar ----------
static int trovaNodo(const RadarNodo* nodi, int n, const char* nome) {
  for (int i = 0; i < n; i++) if (strcmp(nodi[i].nome, nome) == 0) return i;
  return -1;
}

bool rtRadarControlla(const RadarNodo* nodi, int n, const char** why) {
  int centri = 0;
  for (int i = 0; i < n; i++) {
    if (trovaNodo(nodi, i, nodi[i].nome) >= 0) { *why = "nome ripetuto: ogni nodo deve avere un nome diverso"; return false; }
    if (nodi[i].salti == 0 && ++centri > 1) { *why = "un solo nodo con salti 0 (questa scheda, al centro)"; return false; }
    if (nodi[i].padre[0] == 0) continue;
    int p = trovaNodo(nodi, n, nodi[i].padre);
    if (p < 0 || p == i) { *why = "padre sconosciuto: deve essere il nome di un altro nodo, o vuoto per questa scheda"; return false; }
  }
  return true;
}

bool rtSetRadar(const char* id, const RadarNodo* nodi, int n, const char** why) {
  lock();
  int i = find(g_cur, id);
  bool ok = false;
  if (i < 0) *why = "id sconosciuto";
  else if (g_cur->slot[i].k != 'r') *why = "una lista di nodi va solo in un controllo radar";
  else if (!g_cur->slot[i].nodi) *why = "memoria insufficiente per il radar";
  else if (n < 0 || n > RADAR_NODI_MAX) *why = "troppi nodi per il radar (massimo 40)";
  else {
    if (n > 0) memcpy(g_cur->slot[i].nodi, nodi, sizeof(RadarNodo) * n);
    g_cur->slot[i].nn = (uint8_t)n;
    ok = true;
  }
  unlock();
  return ok;
}

// {"id":..,"r":[{"n":"nome","s":salti,"p":"padre","q":0-3[,"rs":dBm],"ro":0/1,"c":0/1,"b":0/1,"v":0/1}]} (rs solo se noto)
static void radarJson(HeapBuf& out, const Slot& s) {
  out.add("\"r\":[");
  for (int k = 0; k < s.nn; k++) {
    const RadarNodo& d = s.nodi[k];
    if (k) out.add(',');
    out.add("{\"n\":\""); out.addJson(d.nome);
    heapAddf(out, "\",\"s\":%u,\"p\":\"", (unsigned)d.salti);
    out.addJson(d.padre);
    heapAddf(out, "\",\"q\":%u", (unsigned)d.qualita);
    if (d.rssi != RADAR_RSSI_NULLO) heapAddf(out, ",\"rs\":%d", (int)d.rssi);
    heapAddf(out, ",\"ro\":%d,\"c\":%d,\"b\":%d,\"v\":%d}", d.router ? 1 : 0, d.capo ? 1 : 0, d.ponte ? 1 : 0, d.vesevos ? 1 : 0);
  }
  out.add("]}");
}

static const char* qualitaNome(uint8_t q) {
  switch (q) { case 3: return tr("ottimo"); case 2: return tr("buono"); case 1: return tr("debole"); default: return tr("pessimo"); }
}

// La stessa informazione del disegno, in tabella di testo (terminale, schede senza pagina come l'H2)
static void radarTesto(HeapBuf& out, const Slot& s) {
  heapAddf(out, tr("  %s: %d nodi"), s.id, (int)s.nn);
  out.add('\n');
  if (!s.nn) return;
  heapAddf(out, "    %-24s %5s %-24s %-8s %5s %s\n", tr("nome"), tr("salti"), tr("padre"), tr("segnale"), "dBm", tr("ruolo"));
  for (int k = 0; k < s.nn; k++) {
    const RadarNodo& d = s.nodi[k];
    char rssi[8] = "-";
    if (d.rssi != RADAR_RSSI_NULLO) snprintf(rssi, sizeof rssi, "%d", (int)d.rssi);
    heapAddf(out, "    %-24s %5u %-24s %-8s %5s", d.nome, (unsigned)d.salti, d.padre[0] ? d.padre : "-", qualitaNome(d.qualita), rssi);
    if (d.router) heapAddf(out, " %s", tr("router"));
    if (d.capo) heapAddf(out, " %s", tr("capo"));
    if (d.ponte) heapAddf(out, " %s", tr("ponte"));
    if (d.vesevos) out.add(" VesevOS");
    out.add('\n');
  }
}

bool rtValuesJson(const char* name, HeapBuf& out) {
  out.add('[');
  bool first = true;
  lock();
  const RtApp* a = trova(name);
  for (int i = 0; a && i < a->n; i++) {
    const Slot& s = a->slot[i]; if (s.k == 'd') continue;
    if (!first) out.add(',');
    first = false;
    heapAddf(out, "{\"id\":\"%s\",", s.id);
    if (s.k == 's' || s.k == 'l' || s.k == 'b') heapAddf(out, "\"n\":%ld}", s.iv);
    else if (s.k == 'r') radarJson(out, s);
    else if (s.k == 'g') {
      out.add("\"a\":[");
      for (int k = 0; k < s.cnt; k++) { if (k) out.add(','); heapAddf(out, "%ld", (long)s.ring[(s.head + s.pts - s.cnt + k) % s.pts]); }
      out.add("]}");
    } else { out.add("\"s\":\""); out.addJson(s.sv, strlen(s.sv)); out.add("\"}"); }
  }
  unlock();
  out.add(']');
  return !(out.oom() || out.over());
}

// Valori dei controlli in testo, per chi non ha la pagina (scheda senza web, terminale). I dati di [data] non si mostrano.
void rtValuesText(const char* name, HeapBuf& out) {
  lock();
  const RtApp* a = trova(name);
  if (!a) {
    unlock();
    return;
  }
  heapAddf(out, tr("Controlli dell'app %s:"), a->name);
  out.add('\n');
  for (int i = 0; i < a->n; i++) {
    const Slot& s = a->slot[i];
    if (s.k == 'd') continue;
    if (s.k == 'r') radarTesto(out, s);
    else if (s.k == 's' || s.k == 'l' || s.k == 'b' || s.k == 'g') heapAddf(out, "  %s = %ld\n", s.id, s.iv);
    else heapAddf(out, "  %s = %s\n", s.id, s.sv);
  }
  unlock();
}
#endif
