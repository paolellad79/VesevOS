// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_funzioni_dev.cpp: funzioni delle APP dev_get(id) e dev_set(id, valore) (spostate da vos_funzioni.cpp).
#include "vos_funzioni_int.h"
#include "../core/vos_common.h"
#if VOS_WITH_FUNZIONI
#include "../third_party/funzioni/src/funzioni.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vos_app_rt.h"
#include "../core/vos_errbuf.h"
#include "../devices/vos_io.h"

// dev_get: numero per switch/slider/button/chart (radar: quanti nodi), testo per color/text e per i dati di [data]. dev_set: aggiorna cio
// che la pagina mostra (per chart aggiunge un punto; per radar sostituisce l'elenco dei nodi). Nessun oggetto con distruttore vivo quando si chiama be_raise.
static char g_ioMsg[160];
static bool useHasDev(const char* nm) {                     // "bmp1.p" (pressione) si autorizza con "bmp1"
  char b[16]; size_t n = strcspn(nm, "."); if (n >= sizeof b) return false;
  memcpy(b, nm, n); b[n] = 0; return useHas(b);
}
// periferica a classi (rele1, led1, pin1, ingresso1, adc1): serve il nome nel use= del manifest. 0 = non e una periferica, 1 = fatto, -1 = errore (testo in g_ioMsg)
static int ioGetFor(const char* nm, long& v) {
  if (!ioHas(nm)) return 0;
  if (!useHasDev(nm)) { snprintf(g_ioMsg, sizeof g_ioMsg, "permesso mancante: aggiungi %s a use= nel manifest", nm); return -1; }
  int x = 0; ErrBuf e; if (!ioGet(nm, x, e)) { snprintf(g_ioMsg, sizeof g_ioMsg, "%s", e.c_str()); return -1; }
  v = x; return 1;
}
static int ioSetFor(const char* nm, long v) {
  if (!ioHas(nm)) return 0;
  if (!useHas(nm)) { snprintf(g_ioMsg, sizeof g_ioMsg, "permesso mancante: aggiungi %s a use= nel manifest", nm); return -1; }
  ErrBuf e; if (!ioSet(nm, v != 0, ROLE_ADMIN, e)) { snprintf(g_ioMsg, sizeof g_ioMsg, "%s", e.c_str()); return -1; }   // il permesso lo ha dato l'Admin installando l'app
  return 1;
}
static int bfDevGet(bvm* vm) {
  funzioniRichiedeFunz(vm, "dev");
  if (be_top(vm) < 1 || !be_isstring(vm, 1)) be_raise(vm, "type_error", "dev_get(\"id\"): serve il nome di un controllo");
  { long pv = 0; int pr = ioGetFor(be_tostring(vm, 1), pv); if (pr < 0) be_raise(vm, "value_error", g_ioMsg); if (pr > 0) { be_pushint(vm, (bint)pv); be_return(vm); } }
  bool isNum = false, ok; long iv = 0; char sv[RT_TXT + 1];
  ok = rtGet(be_tostring(vm, 1), isNum, iv, sv, sizeof(sv));
  if (!ok) be_raise(vm, "value_error", "id sconosciuto (non e un controllo ne un dato dell'app)");
  if (isNum) be_pushint(vm, (bint)iv); else be_pushstring(vm, sv);
  be_return(vm);
}
// ---------- radar: dev_set("id", lista di mappe) ----------
// Ogni mappa: nome (obbligatorio, 1-24 caratteri), salti (0-15, di solito 1), padre ("" = questa scheda), qualita (0-3),
// rssi (dBm, facoltativo), router, capo, ponte, vesevos (vero/falso, facoltativi). Le altre chiavi non contano.
// Tetto RADAR_NODI_MAX: oltre e errore, mai troncato. Ogni errore scrive g_ioMsg e ritorna false (be_raise lo fa chi chiama).

// Valore della chiave k della mappa grezza in posizione mi: lo lascia in cima alla pila (nil se manca), sotto resta la chiave.
static void prendiChiave(bvm* vm, int mi, const char* k) {
  be_pushstring(vm, k);
  be_getindex(vm, mi);
}

static bool leggiTesto(bvm* vm, int mi, const char* k, char* out, size_t cap, bool obbligatorio, int nodo) {
  prendiChiave(vm, mi, k);
  out[0] = 0;
  bool ok = true;
  if (be_isstring(vm, -1)) {
    const char* s = be_tostring(vm, -1);
    size_t n = strlen(s);
    ok = n < cap && !(obbligatorio && n == 0);
    for (size_t i = 0; ok && i < n; i++) ok = (unsigned char)s[i] >= 32 && s[i] != 127;
    if (ok) memcpy(out, s, n + 1);
  } else ok = !obbligatorio && be_isnil(vm, -1);
  be_pop(vm, 2);
  if (!ok) snprintf(g_ioMsg, sizeof g_ioMsg, "radar, nodo %d: %s deve essere un testo di 1-%d caratteri", nodo, k, (int)cap - 1);
  return ok;
}

// Numero intero tra mn e mx; se manca vale predef (per rssi: RADAR_RSSI_NULLO = non noto)
static bool leggiNumero(bvm* vm, int mi, const char* k, long mn, long mx, long predef, long& v, int nodo) {
  prendiChiave(vm, mi, k);
  bool ok = true;
  v = predef;
  if (be_isint(vm, -1)) { v = (long)be_toint(vm, -1); ok = v >= mn && v <= mx; }
  else ok = be_isnil(vm, -1);
  be_pop(vm, 2);
  if (!ok) snprintf(g_ioMsg, sizeof g_ioMsg, "radar, nodo %d: %s deve essere un numero intero da %ld a %ld", nodo, k, mn, mx);
  return ok;
}

static bool leggiSiNo(bvm* vm, int mi, const char* k, bool& v, int nodo) {
  prendiChiave(vm, mi, k);
  bool ok = true;
  v = false;
  if (be_isbool(vm, -1)) v = be_tobool(vm, -1);
  else if (be_isint(vm, -1)) v = be_toint(vm, -1) != 0;
  else ok = be_isnil(vm, -1);
  be_pop(vm, 2);
  if (!ok) snprintf(g_ioMsg, sizeof g_ioMsg, "radar, nodo %d: %s deve essere vero o falso", nodo, k);
  return ok;
}

// La mappa (istanza) in cima alla pila -> d. nodo = posizione da 1, per i messaggi.
static bool leggiNodo(bvm* vm, RadarNodo& d, int nodo) {
  if (!be_ismapinstance(vm, -1)) {
    snprintf(g_ioMsg, sizeof g_ioMsg, "radar, nodo %d: serve una mappa {\"nome\": ..., \"qualita\": ...}", nodo);
    return false;
  }
  be_getmember(vm, -1, ".p");
  int mi = be_top(vm);
  long salti = 0;                                              // inizializzate: se una lettura fallisce le successive non si fanno
  long qualita = 0;
  long rssi = RADAR_RSSI_NULLO;
  bool ok = leggiTesto(vm, mi, "nome", d.nome, sizeof d.nome, true, nodo)
         && leggiTesto(vm, mi, "padre", d.padre, sizeof d.padre, false, nodo)
         && leggiNumero(vm, mi, "salti", 0, RADAR_SALTI_MAX, 1, salti, nodo)
         && leggiNumero(vm, mi, "qualita", 0, 3, 0, qualita, nodo)
         && leggiNumero(vm, mi, "rssi", -128, 0, RADAR_RSSI_NULLO, rssi, nodo)
         && leggiSiNo(vm, mi, "router", d.router, nodo) && leggiSiNo(vm, mi, "capo", d.capo, nodo)
         && leggiSiNo(vm, mi, "ponte", d.ponte, nodo) && leggiSiNo(vm, mi, "vesevos", d.vesevos, nodo);
  be_pop(vm, 1);
  d.salti = (uint8_t)salti;
  d.qualita = (uint8_t)qualita;
  d.rssi = (int8_t)(rssi == RADAR_RSSI_NULLO ? RADAR_RSSI_NULLO : rssi);
  return ok;
}

// Argomento 2 = lista di mappe. false = errore in g_ioMsg (la memoria e gia liberata).
static bool radarDaLista(bvm* vm, const char* id) {
  be_stack_require(vm, 8);
  be_getmember(vm, 2, ".p");
  int li = be_top(vm);
  int n = be_data_size(vm, li);
  if (n < 0 || n > RADAR_NODI_MAX) {
    snprintf(g_ioMsg, sizeof g_ioMsg, "radar: troppi nodi (massimo %d)", RADAR_NODI_MAX);
    return false;
  }
  RadarNodo* nodi = (RadarNodo*)calloc(n > 0 ? n : 1, sizeof(RadarNodo));
  if (!nodi) { snprintf(g_ioMsg, sizeof g_ioMsg, "radar: memoria insufficiente"); return false; }
  bool ok = true;
  for (int i = 0; i < n && ok; i++) {
    be_pushint(vm, i);
    be_getindex(vm, li);
    ok = leggiNodo(vm, nodi[i], i + 1);
    be_pop(vm, 2);
  }
  const char* why = "";
  if (ok && !rtRadarControlla(nodi, n, &why)) { snprintf(g_ioMsg, sizeof g_ioMsg, "radar: %s", why); ok = false; }
  if (ok && !rtSetRadar(id, nodi, n, &why)) { snprintf(g_ioMsg, sizeof g_ioMsg, "%s", why); ok = false; }
  free(nodi);
  be_pop(vm, 1);
  return ok;
}

static int bfDevSet(bvm* vm) {
  funzioniRichiedeFunz(vm, "dev");
  if (be_top(vm) < 2 || !be_isstring(vm, 1)) be_raise(vm, "type_error", "dev_set(\"id\", valore)");
  if (be_islistinstance(vm, 2)) {                                    // controllo radar: lista di nodi
    if (!radarDaLista(vm, be_tostring(vm, 1))) be_raise(vm, "value_error", g_ioMsg);
    be_return_nil(vm);
  }
  bool isNum = false; long iv = 0; const char* sv = NULL; const char* why = "";
  if (be_isint(vm, 2)) { isNum = true; iv = (long)be_toint(vm, 2); }
  else if (be_isreal(vm, 2)) { isNum = true; iv = (long)be_toreal(vm, 2); }
  else if (be_isbool(vm, 2)) { isNum = true; iv = be_tobool(vm, 2) ? 1 : 0; }
  else if (be_isstring(vm, 2)) sv = be_tostring(vm, 2);
  else be_raise(vm, "type_error", "dev_set: il valore deve essere un numero o un testo");
  { int pr = isNum ? ioSetFor(be_tostring(vm, 1), iv) : 0; if (pr < 0) be_raise(vm, "value_error", g_ioMsg); if (pr > 0) be_return_nil(vm); }
  if (!rtSetApp(be_tostring(vm, 1), isNum, iv, sv, &why)) be_raise(vm, "value_error", why);
  be_return_nil(vm);
}

#if VOS_WITH_PWM
// pwm("nome", duty [, frequenza]): duty 0-100; la frequenza (10-40000 Hz) solo se il chiamante e Admin. Le app devono avere il nome in use=.
static bool pwmDo(const char* nm, int duty, int hz) {
  if (g_app && !useHas(nm)) { snprintf(g_ioMsg, sizeof g_ioMsg, "permesso mancante: aggiungi %s a use= nel manifest", nm); return false; }
  ErrBuf e;
  if (ioPwmSet(nm, hz, duty, funzioniDirittiAdmin() ? ROLE_ADMIN : ROLE_OPER, e)) return true;
  snprintf(g_ioMsg, sizeof g_ioMsg, "%s", e.c_str());
  return false;
}
static int bfPwm(bvm* vm) {
  funzioniRichiedeFunz(vm, "dev");
  if (be_top(vm) < 2 || !be_isstring(vm, 1) || !be_isint(vm, 2)) be_raise(vm, "type_error", "pwm(\"nome\", duty 0-100 [, frequenza Hz])");
  int hz = (be_top(vm) >= 3 && be_isint(vm, 3)) ? (int)be_toint(vm, 3) : 0;
  if (!pwmDo(be_tostring(vm, 1), (int)be_toint(vm, 2), hz)) be_raise(vm, "value_error", g_ioMsg);
  be_return_nil(vm);
}
#endif
#if VOS_WITH_CONTATORE
// contatore("nome" [, azzera]): impulsi contati; con azzera vero il contatore riparte da 0 dopo la lettura. Le app devono avere il nome in use=.
static bool cntDo(const char* nm, bool azzera, int& n) {
  if (g_app && !useHas(nm)) { snprintf(g_ioMsg, sizeof g_ioMsg, "permesso mancante: aggiungi %s a use= nel manifest", nm); return false; }
  int mhz = 0;
  if (!ioCntGet(nm, n, mhz)) { snprintf(g_ioMsg, sizeof g_ioMsg, "non e un contatore"); return false; }
  ErrBuf e;
  if (azzera && !ioCntReset(nm, ROLE_OPER, e)) { snprintf(g_ioMsg, sizeof g_ioMsg, "%s", e.c_str()); return false; }
  return true;
}
static int bfContatore(bvm* vm) {
  funzioniRichiedeFunz(vm, "dev");
  if (be_top(vm) < 1 || !be_isstring(vm, 1)) be_raise(vm, "type_error", "contatore(\"nome\" [, azzera])");
  int n = 0;
  if (!cntDo(be_tostring(vm, 1), be_top(vm) >= 2 && be_tobool(vm, 2), n)) be_raise(vm, "value_error", g_ioMsg);
  be_pushint(vm, n);
  be_return(vm);
}
#endif
void funzioniRegistraContatore(bvm* vm, bool app) {
#if VOS_WITH_CONTATORE
  (void)app;                                                   // permessi del programma del turno (g_app): con piu app insieme non si tengono qui
  be_regfunc(vm, "contatore", bfContatore);
#else
  (void)vm; (void)app;
#endif
}

void funzioniRegistraPwm(bvm* vm, bool app, bool admin) {
#if VOS_WITH_PWM
  (void)app; (void)admin;                                      // permessi e diritti del programma del turno (g_app, funzioniDirittiAdmin)
  be_regfunc(vm, "pwm", bfPwm);
#else
  (void)vm; (void)app; (void)admin;
#endif
}

void funzioniRegistraDev(bvm* vm) {
  be_regfunc(vm, "dev_get", bfDevGet);
  be_regfunc(vm, "dev_set", bfDevSet);
}
#else
struct bvm;
void funzioniRegistraDev(bvm*) {}
void funzioniRegistraPwm(bvm*, bool, bool) {}
void funzioniRegistraContatore(bvm*, bool) {}
#endif
