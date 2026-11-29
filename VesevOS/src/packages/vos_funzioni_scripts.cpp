// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_funzioni_scripts.cpp: elenco degli script, stato, uscita, stop (vedi vos_funzioni.cpp).
#include "vos_funzioni.h"
#include "../devices/vos_io.h"
#include "../core/vos_common.h"
#if VOS_WITH_FUNZIONI
#include "../third_party/funzioni/src/funzioni.h"
#include <time.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <string_view>
#include "esp_heap_caps.h"
#include "vos_rules.h"
#include "vos_app_rt.h"
#include "../core/vos_log.h"
#include "../core/vos_time.h"
#include "../core/vos_sys.h"
#include "../core/vos_i18n.h"
#include "../core/vos_files.h"
#include "../core/vos_util.h"
#include "../core/vos_parse.h"
#include "../devices/vos_led.h"
#include "vos_btn.h"
#include "vos_mqtt.h"
#include "vos_funzioni_int.h"   // porta anche drvMillis (drivers/vos_drv_time.h)

// Spostati qui da vos_funzioni.cpp nella 1.8.35 (limite di 500 righe), senza cambiarli.
// ---------- coda degli script (azione "script <nome>" delle Automazioni) ----------
static char g_q[FUNZIONI_CODA_MAX][25]; static char g_qwho[FUNZIONI_CODA_MAX][16]; namespace vosfunzioni { int g_qn = 0; }
bool vosfunzioni::qPop(char* name, char* who) {
  bool ok = false;
  portENTER_CRITICAL(&g_mux);
  if (g_qn > 0) {
    strcpy(name, g_q[0]); strcpy(who, g_qwho[0]);
    for (int i = 1; i < g_qn; i++) { strcpy(g_q[i - 1], g_q[i]); strcpy(g_qwho[i - 1], g_qwho[i]); }
    g_qn--; ok = true;
  }
  portEXIT_CRITICAL(&g_mux);
  return ok;
}
void vosfunzioni::qClear() { portENTER_CRITICAL(&g_mux); g_qn = 0; portEXIT_CRITICAL(&g_mux); }

// Avvio da una regola (o da MQTT / rete schede): parte subito se il motore delle funzioni e libero, altrimenti va in coda (massimo 4, senza doppioni).
bool funzioniAccoda(const char* nameIn, ErrBuf& err, const char* who) {
  err = "";
  char n[NAME_BUF];
  if (!cleanNameTo(nameIn, n)) { err = tr("Nome script non valido (1-24 caratteri: lettere minuscole, numeri, trattino, sottotrattino)"); return false; }
  bool busy; portENTER_CRITICAL(&g_mux); busy = g_busy; portEXIT_CRITICAL(&g_mux);
  if (!busy) {
    HeapBuf code(FILE_READ_MAX);
    if (!loadScript(n, code, err)) return false;
    if (startRun(code.c_str(), code.length(), true, 0, n, err)) { vlog("SCRIPT: script %s avviato da %s (%u caratteri)", n, who, (unsigned)code.length()); return true; }
    if (!g_busy) return false;                                        // errore vero (RAM, task): non si accoda
    err = "";                                                         // nel frattempo si e occupato: in coda
  }
  bool full = false, dup = false;
  portENTER_CRITICAL(&g_mux);
  for (int i = 0; i < g_qn; i++) if (strcmp(n, g_q[i]) == 0) dup = true;
  if (!dup) {
    if (g_qn >= FUNZIONI_CODA_MAX) full = true;
    else { strncpy(g_q[g_qn], n, 24); g_q[g_qn][24] = 0; strncpy(g_qwho[g_qn], who ? who : "?", 15); g_qwho[g_qn][15] = 0; g_qn++; }
  }
  portEXIT_CRITICAL(&g_mux);
  if (dup) { err = tr("Script gia in coda"); return false; }
  if (full) { err = tr("Coda piena (massimo 4 script in attesa)"); return false; }
  vlog("SCRIPT: script %s in coda (richiesto da %s)", n, who);
  return true;
}

// ---------- script salvati in /sbin (.vsb, o il vecchio .vsc): nome, vecchi script .be di /apps, lettura ----------
// Nome pulito di uno script: senza spazi ai lati, minuscolo, senza l'estensione .vsb, .vsc o .be. out ha almeno NAME_BUF byte.
// true = il nome e valido (1-24 caratteri: a-z 0-9 - _). E lo stesso di utilNameOk(cleanName(x)) di prima, ma senza la classe di testo di Arduino.
bool vosfunzioni::cleanNameTo(const char* in, char* out) {
  std::string_view v = trimView(in ? in : "");
  if (v.size() >= NAME_BUF) return false;                  // tolta l'estensione (al massimo 4) resterebbero piu di 24 caratteri
  size_t n = v.size();
  for (size_t i = 0; i < n; i++) out[i] = (char)tolower((unsigned char)v[i]);
  out[n] = 0;
  size_t ext = progExtLen(std::string_view(out, n), PEXT_SCRIPT);   // .vsb, o il vecchio .vsc
  if (ext) n -= ext;
  else if (n >= 3 && strcmp(out + n - 3, ".be") == 0) n -= 3;
  out[n] = 0;
  return utilNameOk(out, n);
}

bool vosfunzioni::loadScript(const char* n, HeapBuf& code, ErrBuf& err) {   // legge /sbin/<n>.vsb (o il vecchio .vsc; n gia ripulito e valido)
  char path[64];
  progPercorsoAvvio(path, sizeof path, SCRIPT_DIR, n, PEXT_SCRIPT);   // memoria interna, poi microSD
  ErrBuf e;
  if (!fsReadText(path, code, e)) {
    if (migrateOld() > 0) fsReadText(path, code, e);                    // forse era un vecchio /apps/<nome>.be
    if (code.length() == 0) { err = tr("Script non trovato: scrivi 'script list'"); err.append(" ("); err.append(e.c_str()); err.append(")"); return false; }
  }
  if (code.length() == 0 || code.length() > FUNZIONI_FILE_MAX) { err = tr("Script vuoto o troppo lungo"); return false; }
  return true;
}

bool funzioniNomeValido(const char* nameIn) { char n[NAME_BUF]; return cleanNameTo(nameIn, n); }

bool funzioniAvvia(const char* nameIn, ErrBuf& err) {
  err = "";
  char n[NAME_BUF];
  if (!cleanNameTo(nameIn, n)) { err = tr("Nome script non valido (1-24 caratteri: lettere minuscole, numeri, trattino, sottotrattino)"); return false; }
  HeapBuf code(FILE_READ_MAX);
  if (!loadScript(n, code, err)) return false;
  if (!startRun(code.c_str(), code.length(), true, 0, n, err, false, "", true)) return false;   // avvio diretto: solo Admin (shell, pagina)
  vlog("SCRIPT: script %s avviato (%u caratteri)", n, (unsigned)code.length());
  return true;
}

// Copia di uscita e errore dell'ultimo script: il task funzioni VesevOS puo scrivere mentre leggo, quindi si copia sotto g_mux (pochi
// microsecondi, solo memcpy) e poi si lavora sulla copia. La copia sta sull'heap: sullo stack del web server non c'e posto (1,8 KB).
namespace {
struct Snap {
  char* buf = nullptr;                 // un solo blocco: uscita, poi errore (ognuno con il suo zero finale)
  char* o = nullptr; char* e = nullptr;
  size_t on = 0, en = 0;
  explicit Snap(bool hideErr) {
    buf = (char*)malloc(FUNZIONI_USCITA_MAX + 1 + FUNZIONI_ERR_BUF);
    if (!buf) return;
    o = buf; e = buf + FUNZIONI_USCITA_MAX + 1;
    portENTER_CRITICAL(&g_mux);
    on = g_uscScript.olen; if (on > FUNZIONI_USCITA_MAX) on = FUNZIONI_USCITA_MAX; memcpy(o, g_uscScript.o, on);
    en = hideErr ? 0 : g_uscScript.elen; if (en > FUNZIONI_ERR_BUF - 1) en = FUNZIONI_ERR_BUF - 1; memcpy(e, g_uscScript.e, en);
    portEXIT_CRITICAL(&g_mux);
    o[on] = 0; e[en] = 0;
  }
  ~Snap() { free(buf); }
  Snap(const Snap&) = delete;
  Snap& operator=(const Snap&) = delete;
  bool ok() const { return buf != nullptr; }
};
bool full(const HeapBuf& b) { return b.over() || b.oom(); }
void addLong(HeapBuf& b, long v) { char t[16]; int n = snprintf(t, sizeof t, "%ld", v); b.add(t, n > 0 ? (size_t)n : 0); }
}  // namespace

// Aspetta fino a ~2,5 s che il programma si fermi. true = fermato. name = l'app da aspettare (NULL = lo script o tutto il motore).
static bool aspettaFine(const char* name) {
  uint32_t t0 = drvMillis();
  while (true) {
    bool fermo = name ? !funzioniAppAvviata(name) : !g_busy;
    if (fermo) return true;
    if (drvMillis() - t0 >= 2500UL) return false;
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

bool funzioniFerma(ErrBuf& err) {
  err = "";
  if (!g_busy || g_modoApp) { err = tr("Nessuno script in corso"); return false; }   // le app si fermano una per una (app stop)
  qClear();                                                           // fermare a mano toglie anche gli script in coda
  g_stop = true;
  if (!aspettaFine(NULL)) { err = tr("Lo script non risponde"); return false; }
  return true;
}

bool funzioniFermaApp(const char* name, ErrBuf& err) {
  err = "";
  if (!funzioniAppChiediStop(name)) { err = tr("L'app non e in esecuzione"); return false; }
  if (!aspettaFine(name)) { err = tr("L'app non risponde"); return false; }
  return true;
}

void funzioniFermaTutto() {
  if (!g_busy) return;
  qClear();
  g_stop = true;
  aspettaFine(NULL);
}

bool funzioniInEsecuzione() { return g_busy; }

// scorre gli script di /sbin (file .vsb, e i vecchi .vsc): chiama cb(nome, byte, ctx). Crea la cartella se manca; sposta i vecchi /bin/<nome>.be.
// L'elenco dei file e un JSON {"n":"nome","d":true|false,"s":byte}: si legge con viste, senza copiare i nomi.
typedef void (*ScriptCb)(std::string_view name, long size, void* ctx);
static int scanScripts(ScriptCb cb, void* ctx) {
  migrateOld();
  HeapBuf j(FS_JSON_MAX);
  if (!fsListBuild(SCRIPT_DIR, j)) return 0;                // manca la memoria
  if (!strstr(j.c_str(), "\"ok\":true")) {                  // cartella mancante: la creo
    ErrBuf e; fsMkdir(SCRIPT_DIR, e);
    j.clear();
    if (!fsListBuild(SCRIPT_DIR, j)) return 0;
  }
  std::string_view v(j.c_str(), j.length());
  const size_t none = std::string_view::npos;
  int n = 0; size_t pos = 0;
  while (true) {
    size_t a = v.find("{\"n\":\"", pos); if (a == none) break;
    size_t b = v.find('"', a + 6); if (b == none) break;
    std::string_view name = v.substr(a + 6, b - (a + 6));
    size_t d = v.find("\"d\":", b), sz = v.find("\"s\":", b);
    bool isDir = d != none && v.substr(d + 4, 4) == "true";
    long size = sz != none ? viewToLong(v.substr(sz + 4)) : 0;
    pos = b + 1;
    size_t ext = isDir ? 0 : progExtLen(name, PEXT_SCRIPT);            // .vsb, o il vecchio .vsc
    if (!ext) continue;
    std::string_view stem = name.substr(0, name.size() - ext);
    if (name.substr(name.size() - ext) != PEXT_SCRIPT.nuovo && progVecchioCoperto(SCRIPT_DIR, stem, PEXT_SCRIPT)) continue;   // c'e anche il nuovo: vale quello
    cb(stem, size, ctx); n++;
  }
  return n;
}

static void listCb(std::string_view nm, long size, void* c) {
  HeapBuf& b = *(HeapBuf*)c;
  b.add("  "); b.add(nm.data(), nm.size()); b.add("  ("); addLong(b, size); b.add(" B)");
  if (g_busy && g_bg && !g_modoApp && nm == std::string_view(g_name)) { b.add("  <- "); b.add(tr("in corso")); }
  b.add('\n');
}
void funzioniElenca(HeapBuf& o) {
  HeapBuf body(FUNZIONI_TESTO_MAX);
  int n = scanScripts(listCb, &body);
  if (!n) { o.add(tr("Nessuno script in /sbin. Esempio: write /sbin/prova.vsb print('ciao')")); o.add('\n'); return; }
  o.add(trf("Script in /sbin: %d", n).c_str()); o.add('\n');
  o.add(body.c_str(), body.length());
}

// elenco per la pagina: {"n":"nome","s":byte}, separati da virgole (il nome ha solo a-z 0-9 - _: altri nomi non compaiono)
struct JsonCtx { HeapBuf* b; bool first; };
static void jsonCb(std::string_view nm, long size, void* c) {
  JsonCtx& x = *(JsonCtx*)c;
  if (!utilNameOk(nm.data(), nm.size())) return;
  if (!x.first) x.b->add(',');
  x.first = false;
  x.b->add("{\"n\":\""); x.b->add(nm.data(), nm.size()); x.b->add("\",\"s\":"); addLong(*x.b, size); x.b->add('}');
}
bool funzioniStatoJson(HeapBuf& o) {
  bool busy = g_busy, bg = g_bg && !g_modoApp;                       // con le app avviate: occupato, ma nessuno script in corso
  Snap s(busy && bg);
  if (!s.ok()) return false;
  o.add("{\"ok\":true,\"ver\":\""); o.add(FUNZIONI_VERSION);
  o.add("\",\"busy\":"); o.add(busy ? "true" : "false");
  o.add(",\"bg\":"); o.add(bg ? "true" : "false");
  o.add(",\"name\":\""); if (!g_modoApp) o.addJson(g_name, strlen(g_name));
  o.add("\",\"list\":[");
  JsonCtx x{&o, true};
  scanScripts(jsonCb, &x);
  o.add("],\"out\":\""); o.addJson(s.o, s.on);
  o.add("\",\"err\":\""); o.addJson(s.e, s.en);
  o.add("\",\"trunc\":"); o.add(g_uscScript.otrunc ? "true" : "false");
  o.add(",\"max\":"); o.addUint((unsigned)FUNZIONI_FILE_MAX);
  o.add(",\"q\":"); addLong(o, g_qn);
  o.add(",\"runs\":"); o.addUint(g_runs);
  o.add(",\"last\":"); o.add(g_runs ? (g_lastOk ? "1" : "0") : "-1");
  o.add(",\"ms\":"); o.addUint(g_lastMs);
  o.add('}');
  return !full(o);
}

void funzioniTestoUscita(HeapBuf& o) {
  bool busyBg = g_busy && g_bg && !g_modoApp;
  Snap s(busyBg);
  if (g_name[0] && !g_app) {                                         // l'ultimo programma e uno script (le app: "app out")
    o.add(trf("Script: %s", g_name).c_str());
    if (busyBg) { o.add("  ("); o.add(tr("in corso")); o.add(')'); }
    o.add('\n');
  }
  if (s.ok() && s.on) {
    o.add(s.o, s.on);
    if (g_uscScript.otrunc) { o.add("\n... ("); o.add(tr("le righe piu vecchie sono state tolte")); o.add(')'); }
    if (o.length() && o.c_str()[o.length() - 1] != '\n') o.add('\n');
  }
  if (s.ok() && s.en) { o.add(s.e, s.en); if (s.e[s.en - 1] != '\n') o.add('\n'); }
  if (!s.ok() || (!s.on && !s.en && !g_uscScript.elen)) { o.add(tr("Nessuna uscita")); o.add('\n'); }
}

void funzioniTestoStato(HeapBuf& o) {
  o.add("VesevOS script "); o.add(FUNZIONI_VERSION); o.add(' ');
  o.add(trf("(tetto memoria %lu KB, tempo %lu s)", (unsigned long)(FUNZIONI_MEMORIA_MAX / 1024), (unsigned long)(FUNZIONI_TEMPO_MS / 1000)).c_str()); o.add('\n');
  if (g_busy && g_modoApp) { o.add(trf("In corso: app (%d)", funzioniAppAvviate()).c_str()); o.add('\n'); }
  else if (g_busy) { o.add(g_bg ? trf("In corso: %s", g_name).c_str() : tr("In corso: comando")); o.add('\n'); }
  o.add(trf("Esecuzioni: %lu", (unsigned long)g_runs).c_str()); o.add('\n');
  if (g_runs) { o.add(trf("Ultima: %s, %lu ms, memoria massima %lu byte, non liberata %lu byte", g_lastOk ? "OK" : tr("Errore"), (unsigned long)g_lastMs, (unsigned long)g_lastPeak, (unsigned long)g_lastLeak).c_str()); o.add('\n'); }
  o.add(tr("Funzioni: print, led, act, time, millis, temp, log, sleep, btn")); o.add('\n');
  o.add(tr("Comandi: vsh <codice> | script list | script run <nome> | script stop | script out")); o.add('\n');
}

// Eredita 1.7.48: gli script stavano in /apps/<nome>.be. Ora /apps e per le app (.vab): li sposto in /sbin/<nome>.vsb.
// Torna quanti ne ha spostati. Non tocca altro.
static bool g_migDone = false;                                          // una volta per avvio: dopo, /apps e delle app
int vosfunzioni::migrateOld() {
  if (g_migDone) return 0;
  g_migDone = true;
  HeapBuf jb(FS_JSON_MAX);
  if (!fsListBuild(layoutPath(LAY_APPS), jb)) return 0;
  std::string_view j(jb.c_str(), jb.length());
  if (j.find("\"ok\":true") == std::string_view::npos) return 0;
  const size_t none = std::string_view::npos;
  int moved = 0;
  size_t pos = 0;
  while (moved < 16) {
    size_t a = j.find("{\"n\":\"", pos); if (a == none) break;
    size_t b = j.find('"', a + 6); if (b == none) break;
    std::string_view name = j.substr(a + 6, b - (a + 6));
    size_t d = j.find("\"d\":", b);
    bool isDir = d != none && j.substr(d + 4, 4) == "true";
    pos = b + 1;
    if (isDir || name.size() < 3 || name.substr(name.size() - 3) != ".be") continue;
    std::string_view n = name.substr(0, name.size() - 3);
    if (!utilNameOk(n.data(), n.size())) continue;
    char from[40], to[40];                                              // nome valido: al massimo 24 caratteri
    snprintf(from, sizeof from, "%s/%.*s.be", layoutPath(LAY_APPS), (int)n.size(), n.data());
    snprintf(to, sizeof to, "%s/%.*s%s", SCRIPT_DIR, (int)n.size(), n.data(), SCRIPT_EXT);
    ErrBuf e; fsMkdir(SCRIPT_DIR, e);                                   // se esiste gia, "Esiste gia": non importa
    if (fsRename(from, to, e)) { moved++; vlog("SCRIPT: script %.*s spostato da /apps a /sbin", (int)n.size(), n.data()); }
  }
  return moved;
}
#endif
