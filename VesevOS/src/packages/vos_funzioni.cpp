// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_funzioni.cpp (vedi vos_funzioni.h). L'interprete e in src/third_party/funzioni (MIT, Guan Wenliang).
#include <math.h>
#include "../drivers/vos_drv_task.h"
#include "vos_funzioni.h"
#include "../core/vos_common.h"
#include "../core/vos_azioni.h"
#if VOS_WITH_FUNZIONI
#include "../third_party/funzioni/src/funzioni.h"
#include <time.h>
#include "esp_heap_caps.h"
#include "vos_rules.h"
#include "vos_app_rt.h"
#include "vos_app.h"
#include "../core/vos_log.h"
#include "../core/vos_cpuboost.h"
#include "../core/vos_time.h"
#include "../core/vos_sys.h"
#include "../core/vos_i18n.h"
#include "vos_funzioni_int.h"
#include "vos_func.h"
#include "../core/vos_config.h"
#include "../devices/vos_led.h"
#include "vos_btn.h"
#include "vos_mqtt.h"

// ---------- stato dell'esecuzione: uno script (o un comando) alla volta, oppure le app tutte insieme a turno ----------
namespace vosfunzioni {
portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;
volatile bool g_busy = false;       // un'esecuzione e in corso
static volatile bool g_done = false;       // il task ha finito (risultati pronti)
static volatile bool g_abandoned = false;  // il chiamante non aspetta piu: il task libera lui il "busy"
volatile bool g_toErr = false;             // dove va l'uscita: false = out, true = err
static char*    g_code = NULL;             // testo dello script (copia, liberato dal task dopo la lettura)
static char     g_msg[100];                // messaggio d'errore delle nostre funzioni (letto dopo la fine dello script)
static uint32_t g_deadline = 0;            // millis() oltre il quale lo script e fermato (comando "vsh <codice>")
volatile bool g_bg = false;         // script di /sbin in sottofondo (senza scadenza, ma con le pause obbligatorie)
volatile bool g_stop = false;       // richiesta di fermare lo script
static uint32_t g_lastYield = 0;           // ultima pausa (sleep) dello script in sottofondo
char     g_name[25] = "";           // nome dello script in /sbin in corso o ultimo
uint32_t g_startMs = 0;             // quando e partita l'esecuzione in corso
static uint32_t g_beats = 0;
static const char* g_stackTop = NULL;      // cima dello stack del task (per misurare quanto ne usa lo script)
static bool     g_runOk = false;
volatile bool g_admin = false;      // lanciato dall'Admin
volatile bool g_app = false;        // in corso c'e un'APP (file .vab): dopo il codice resta viva e riceve i comandi della pagina
volatile bool g_appAdmin = false;   // l'app in corso ha who=admin (la avvia solo l'Admin); serve alle funzioni della microSD, non cambia g_admin
volatile bool g_cmd = false;        // in corso c'e un COMANDO di un driver (vos_funzioni_cmd.cpp): sincrono, con args(), senza il ciclo dell'app
char     g_use[80] = "";           // permessi dell'app del turno (use= del manifest)
volatile bool g_modoApp = false;    // il task lavora per le app (vos_funzioni_app.cpp)
ContestoApp* volatile g_attiva = NULL;   // l'app del turno
// statistiche
uint32_t g_runs = 0, g_lastMs = 0, g_lastPeak = 0, g_lastLeak = 0; bool g_lastOk = true;
}  // namespace vosfunzioni
using namespace vosfunzioni;

// ---------- limiti di tempo e di stack (ogni 64 istruzioni) ----------
// Il motore delle funzioni chiama se stesso in C quando uno script usa funzioni come map/each con una funzione che richiama se stessa: ogni livello
// mangia stack del task. Per questo si misura lo stack usato e si ferma lo script prima che finisca (altrimenti la scheda si riavvia).
// Attenzione: be_raise salta (longjmp) fuori da qui: nessun oggetto C++ con distruttore in questa funzione.
static void obsHook(bvm* vm, int ev, ...) {
  if (ev != BE_OBS_VM_HEARTBEAT) return;
  char probe;
  if ((size_t)(g_stackTop - &probe) > FUNZIONI_STACK_USO_MAX) be_raise(vm, "stack_error", "troppi livelli di chiamate (stack)");
  if (g_stop) be_raise(vm, "stopped_error", "script fermato");
  if (g_attiva && g_attiva->ferma) be_raise(vm, "stopped_error", "app fermata");
  if (g_bg) { if ((int32_t)(drvMillis() - g_lastYield) > (int32_t)FUNZIONI_RAFFICA_MS) be_raise(vm, "timeout_error", "script senza pause (usa sleep): fermato"); }
  else if ((int32_t)(drvMillis() - g_deadline) > 0) be_raise(vm, "timeout_error", "script troppo lungo (limite di tempo)");
  if ((++g_beats & 255) == 0) vTaskDelay(1);               // cede il processore: gli altri task (e il controllo del sistema) non restano fermi
}

// ---------- funzioni offerte allo script ----------
// Regola: nelle funzioni che possono dare errore NON restano oggetti con distruttore vivi quando si chiama be_raise (longjmp senza distruttori).
static bool actDo(const char* arg) {
  // le azioni led* salvano la configurazione in flash: se uno script le ripete di continuo consuma la memoria. Tetto: 6 al minuto.
  static uint32_t cfgWin = 0; static int cfgN = 0;
  if (strncmp(arg, "led", 3) == 0) {
    uint32_t now = drvMillis();
    if (cfgN == 0 || now - cfgWin > 60000UL) { cfgWin = now; cfgN = 0; }
    if (++cfgN > 6) { strncpy(g_msg, "troppe modifiche salvate (max 6 al minuto): per cambiare il LED di continuo usa led(\"RRGGBB\")", sizeof(g_msg) - 1); g_msg[sizeof(g_msg) - 1] = 0; return false; }
  }
  const char* ap = arg; while (*ap == ' ' || *ap == '\t') ap++;
  if (strncmp(ap, "script", 6) == 0 || strncmp(ap, "app", 3) == 0) { strncpy(g_msg, "uno script non puo avviare altri script o app", sizeof(g_msg) - 1); g_msg[sizeof(g_msg) - 1] = 0; return false; }
  bool ok; ErrBuf e;
  ok = rulesAction(arg, e, "SCRIPT");
  if (!ok) { strncpy(g_msg, e.c_str(), sizeof(g_msg) - 1); g_msg[sizeof(g_msg) - 1] = 0; }
  return ok;
}
static int bfAct(bvm* vm) {                                 // act("gpio 4 1") -> "ok" oppure il messaggio d'errore
  if (be_top(vm) < 1 || !be_isstring(vm, 1)) be_raise(vm, "type_error", "act(\"azione\"): serve un testo");
  bool ok = actDo(be_tostring(vm, 1));
  be_pushstring(vm, ok ? "ok" : g_msg);
  be_return(vm);
}
static int bfLog(bvm* vm) {
  if (be_top(vm) < 1) be_raise(vm, "type_error", "log(testo)");
  vlog("SCRIPT: %s", be_tostring(vm, 1));
  be_return_nil(vm);
}
static int bfMillis(bvm* vm) { be_pushint(vm, (bint)(drvMillis() & 0x7FFFFFFFUL)); be_return(vm); }
static int bfTime(bvm* vm) { be_pushint(vm, timeValid() ? (bint)time(NULL) : 0); be_return(vm); }      // secondi dal 1970 (0 = ora non valida)
static int bfBtn(bvm* vm) { be_pushint(vm, (bint)btnScriptPop()); be_return(vm); }   // btn(): click liberi del tasto fisico (1..3), 0 = nessuno; non aspetta
static int bfTemp(bvm* vm) { be_pushint(vm, (bint)lroundf(sysCpuTemp())); be_return(vm); }
// logtail(n): ultime n righe del registro (1-20, di fabbrica 10), al massimo 2000 caratteri. Nelle app serve "logread" in use=: il registro puo contenere indirizzi e nomi.
static int bfLogtail(bvm* vm) {
  int n = (be_top(vm) >= 1 && be_isint(vm, 1)) ? (int)be_toint(vm, 1) : 10;
  if (n < 1) n = 1;
  if (n > 20) n = 20;
  static char buf[2001];                                   // nessun oggetto con distruttore vivo quando si chiama be_pushstring (puo saltare via su memoria finita)
  { std::string s = logGet(n); size_t l = s.size() > 2000 ? 2000 : s.size(); memcpy(buf, s.c_str() + (s.size() - l), l); buf[l] = 0; }
  be_pushstring(vm, buf);
  be_return(vm);
}
// mqtt("nome", "testo"): pubblica <prefisso>/app/<nome> sul broker. true = inviato, false = non inviato (MQTT non collegato o oltre i 20 messaggi al minuto).
// Solo sotto app/ : un'app non puo scrivere su cmd (i comandi della scheda) ne su status o state.
static uint32_t g_mqWin = 0; static int g_mqCnt = 0;
static int bfMqtt(bvm* vm) {
  if (be_top(vm) < 2 || !be_isstring(vm, 1) || !be_isstring(vm, 2)) be_raise(vm, "type_error", "mqtt(\"nome\", \"testo\"): servono due testi");
  const char* t = be_tostring(vm, 1); const char* m = be_tostring(vm, 2);
  size_t tl = strlen(t); bool okn = tl >= 1 && tl <= 40 && t[0] != '/' && t[tl - 1] != '/' && strlen(m) <= 2048;
  for (size_t i = 0; okn && i < tl; i++) { char c = t[i]; okn = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || (c == '/' && t[i + 1] != '/'); }
  if (!okn) be_raise(vm, "value_error", "mqtt: nome di 1-40 caratteri (a-z, 0-9, _ - /) e testo fino a 2048");
  uint32_t now = drvMillis();
  if (g_mqCnt == 0 || now - g_mqWin > 60000UL) { g_mqWin = now; g_mqCnt = 0; }
  if (++g_mqCnt > 20) { be_pushbool(vm, false); be_return(vm); }     // oltre il tetto: non inviato (falso), l'app continua
  char sub[48]; snprintf(sub, sizeof sub, "app/%s", t);          // t ha al massimo 40 caratteri (controllato sopra)
  bool ok = mqttPublishRel(sub, m);
  be_pushbool(vm, ok);
  be_return(vm);
}
static int bfSleep(bvm* vm) {
  int ms = (be_top(vm) >= 1 && be_isint(vm, 1)) ? (int)be_toint(vm, 1) : 0;
  if (ms <= 0) { vTaskDelay(1); g_lastYield = drvMillis(); }
  while (ms > 0) {
    int d = ms > 20 ? 20 : ms;
    if (d < 10) d = 10;
    vTaskDelay(pdMS_TO_TICKS(d));
    ms -= d;
    if (g_stop) be_raise(vm, "stopped_error", "script fermato");
    if (g_attiva && g_attiva->ferma) be_raise(vm, "stopped_error", "app fermata");
    if (g_bg) g_lastYield = drvMillis();                      // la pausa conta come respiro: lo script puo girare a lungo
    else if ((int32_t)(drvMillis() - g_deadline) > 0) be_raise(vm, "timeout_error", "script troppo lungo (limite di tempo)");
  }
  be_return_nil(vm);
}

// ---------- permessi dell'app (use= del manifest) ----------
bool vosfunzioni::useHas(const char* w) {                      // permesso presente nel use= dell'app?
  size_t n = strlen(w); const char* p = g_use;
  while (*p) {
    const char* e = strchr(p, ','); size_t l = e ? (size_t)(e - p) : strlen(p);
    if (l == n && strncmp(p, w, n) == 0) return true;
    if (!e) break;
    p = e + 1;
  }
  return false;
}
// azzera lo stato di una esecuzione (comune a startRun e al passaggio al prossimo script in coda)
static void prepGlobals(bool bg, uint32_t maxMs, const char* name, bool app = false, const char* use = "", bool admin = false, bool appAdmin = false, bool cmd = false) {
  portENTER_CRITICAL(&g_mux);
  g_uscScript.olen = 0; g_uscScript.o[0] = 0; g_uscScript.otrunc = false; g_uscScript.elen = 0; g_uscScript.e[0] = 0; g_toErr = false;
  g_usc = &g_uscScript; g_mem = &g_memScript; g_attiva = NULL; g_modoApp = false;
  portEXIT_CRITICAL(&g_mux);
  g_done = false; g_abandoned = false; g_beats = 0; g_stop = false; g_bg = bg; g_app = app; g_admin = admin; g_appAdmin = appAdmin; g_cmd = cmd;
  strncpy(g_use, use, sizeof(g_use) - 1); g_use[sizeof(g_use) - 1] = 0;
  strncpy(g_name, name, sizeof(g_name) - 1); g_name[sizeof(g_name) - 1] = 0;
  g_deadline = drvMillis() + maxMs; g_lastYield = drvMillis(); g_startMs = drvMillis();
}

// ---------- funzioni offerte a un programma ----------
// Script: tutte. App e comandi dei driver: solo cio che il use= permette (g_use, g_app, g_appAdmin, g_cmd e g_name sono quelli del turno).
static void registraFunzioni(bvm* vm) {
  if (!g_app) {
    funzioniRegistraLed(vm, true, true, true, true);
    be_regfunc(vm, "act", bfAct);       if (funcOn("log")) be_regfunc(vm, "log", bfLog);
    be_regfunc(vm, "millis", bfMillis); if (funcOn("time")) be_regfunc(vm, "time", bfTime);   be_regfunc(vm, "temp", bfTemp);
    be_regfunc(vm, "sleep", bfSleep);
    be_regfunc(vm, "btn", bfBtn);   btnScriptAttach(true);
    be_regfunc(vm, "logtail", bfLogtail); be_regfunc(vm, "mqtt", bfMqtt);
    if (funcOn("ble")) funzioniRegistraBle(vm, false, g_admin);
    if (funcOn("files")) funzioniRegistraFile(vm);
    funzioniRegistraSd(vm, false, g_admin);
    funzioniRegistraHw(vm, false, g_admin);
    funzioniRegistraPwm(vm, false, g_admin);
    funzioniRegistraContatore(vm, false);
    funzioniRegistraHttps(vm);
    // Thread anche da shell ("vsh" e script di /sbin), SOLO per l'Amministratore: tutto cio che fa un'app si deve
    // poter fare dalla shell (regola del 27/11/2026); serve alla H2, che non ha la pagina per installare le app.
    if (g_admin && funcOn("thread")) funzioniRegistraThread(vm, true, true);
    return;
  }
  be_regfunc(vm, "millis", bfMillis); be_regfunc(vm, "sleep", bfSleep);
  if (g_cmd) funzioniRegistraCmd(vm);
  else { funzioniRegistraDev(vm); funzioniRegistraPwm(vm, true, g_appAdmin); funzioniRegistraContatore(vm, true); }   // un comando ha args(); dev_get/dev_set sono della pagina dell'app
  funzioniRegistraLed(vm, useHas("led_rgb1"), useHas("led1"), useHas("led"), useHas("led2"));
  if (useHas("act")) be_regfunc(vm, "act", bfAct);
  if (useHas("log") && funcOn("log")) be_regfunc(vm, "log", bfLog);
  if (useHas("time") && funcOn("time")) be_regfunc(vm, "time", bfTime);
  if (useHas("temp")) be_regfunc(vm, "temp", bfTemp);
  if (useHas("logread")) be_regfunc(vm, "logtail", bfLogtail);
  if (useHas("mqtt")) be_regfunc(vm, "mqtt", bfMqtt);
  if (useHas("https")) funzioniRegistraHttps(vm);
  if (useHas("ble") && funcOn("ble")) funzioniRegistraBle(vm, true, false);
  if (useHas("thread") && funcOn("thread")) funzioniRegistraThread(vm, true, g_appAdmin);   // rete Thread (H2, C6): altrove non registra nulla
  if (useHas("files") && funcOn("files")) {
    funzioniRegistraFile(vm);
    if (!g_cmd && appSavesData(g_name) == 1) funzioniRegistraDati(vm, g_name);   // data=1 nel manifest: la cartella dei dati
  }
  if (useHas("sd")) funzioniRegistraSd(vm, true, g_appAdmin);
  funzioniRegistraHw(vm, true, g_appAdmin);
  if (useHas("btn")) { be_regfunc(vm, "btn", bfBtn); btnScriptAttach(true); }
}

void vosfunzioni::funzioniPreparaVm(bvm* vm) {
  cpuBoost("funzioni", 10);                        // l'avvio di un programma chiede velocita per qualche secondo
  be_set_obs_hook(vm, obsHook);
  funzioniBleInit();
  registraFunzioni(vm);
}

uint32_t vosfunzioni::funzioniInizioTurno() {
  g_lastYield = drvMillis();
  return g_lastYield;
}

// Fine di un programma (script, comando o app; la memoria e l'uscita sono quelle del turno): libera cio che resta, rilascia il tasto,
// il Bluetooth e la porta Thread dell'app, rimette il LED al modo normale, conta l'esito. registra = programma in sottofondo (script o app).
void vosfunzioni::funzioniChiudi(const char* name, bool app, bool ok, uint32_t ms, bool tasto, bool led, bool registra) {
  if (tasto) btnScriptAttach(false);                       // i click liberi tornano a nessuno
  if (app) funzioniBleTerminato(name);                     // il Bluetooth dell'app si spegne (lo fa il ciclo principale)
  if (name && name[0]) funzioniThreadTerminato(name);      // la porta UDP Thread si chiude (anche degli script dell'Amministratore)
  if (led) ledScript(-1);                                  // il LED torna al modo normale
  g_lastMs = ms; g_lastPeak = (uint32_t)g_mem->picco; g_lastLeak = (uint32_t)funzioniLiberaTutto();   // dopo be_vm_delete di solito non resta nulla
  g_lastOk = ok; g_runs++;
  if (!registra) return;
  azionePubblica(AZ_PROGRAMMA, name, ok ? 0 : 2);
  char first[81]; size_t k = 0;                            // prima riga dell'errore, per il registro
  while (k < sizeof(first) - 1 && g_usc->e[k] && g_usc->e[k] != '\n') { first[k] = g_usc->e[k]; k++; }
  first[k] = 0;
  if (ok) vlog("SCRIPT: %s %s finita (%lu ms)", app ? "app" : "script", name, (unsigned long)ms);
  else vlog("SCRIPT: %s %s fermata: %s", app ? "app" : "script", name, first);
}

// ---------- il lavoro del task: lo script (o le app, a turno). Ritorna alla fine: il task riservato torna ad aspettare ----------
static void turno(void*) {
 azioneOrigineImposta(AO_SCRIPT);                  // le azioni di uno script o di un'app portano l'origine "script"
 char top; g_stackTop = &top;
 if (g_modoApp) {                                  // le app: un giro ogni 20 ms finche ne resta almeno una (il "busy" lo libera il giro)
   while (funzioniAppGiro()) vTaskDelay(pdMS_TO_TICKS(20));
   char nm[25], who[16];
   while (qPop(nm, who)) {                         // script chiesti dalle Automazioni mentre giravano le app: partono adesso
     ErrBuf e;
     if (funzioniAccoda(nm, e, who)) break;        // partito (o di nuovo in coda se nel frattempo il motore e occupato)
     vlog("SCRIPT: script %s dalla coda non avviato: %s", nm, e.c_str());
   }
   azioneOrigineImposta(AO_SISTEMA);
   return;
 }
 for (;;) {
  g_memScript.usati = g_memScript.picco = 0;
  g_lastYield = drvMillis();
  uint32_t t0 = drvMillis();
  bvm* vm = be_vm_new();
  g_runOk = false;
  if (!vm) { portENTER_CRITICAL(&g_mux); strncpy(g_uscScript.e, "memoria insufficiente per lo script", sizeof(g_uscScript.e) - 1); g_uscScript.elen = strlen(g_uscScript.e); portEXIT_CRITICAL(&g_mux); }
  else {
    funzioniPreparaVm(vm);
    int r = be_loadstring(vm, g_code);
    free(g_code); g_code = NULL;
    if (r == 0) r = be_pcall(vm, 0);
    if (r == BE_MALLOC_FAIL) { g_toErr = true; be_writestring("memory_error: memoria esaurita (tetto di memoria dello script)\n"); g_toErr = false; }   // senza memoria non si puo nemmeno stampare l'errore delle funzioni VesevOS
    else if (r != 0) { g_toErr = true; be_dumpexcept(vm); g_toErr = false; }
    g_runOk = (r == 0);
    be_vm_delete(vm);
  }
  funzioniChiudi(g_name, false, g_runOk, drvMillis() - t0, true, true, g_bg);   // script o comando: tasto e LED tornano sempre liberi
  // script in coda (azione "script <nome>" delle Automazioni): se non e stato fermato a mano si passa al prossimo con lo stesso task
  if (g_bg && !g_stop) {
    char nm[25], who[16]; bool next = false;
    while (qPop(nm, who)) {
      HeapBuf code(FILE_READ_MAX); ErrBuf e;
      if (!loadScript(nm, code, e)) { vlog("SCRIPT: script %s dalla coda non avviato: %s", nm, e.c_str()); continue; }
      g_code = (char*)malloc(code.length() + 1);
      if (!g_code) { vlog("SCRIPT: script %s dalla coda non avviato: memoria", nm); continue; }
      memcpy(g_code, code.c_str(), code.length() + 1);
      prepGlobals(true, 0, nm);
      azionePubblica(AZ_PROGRAMMA, nm, 1);
      vlog("SCRIPT: script %s avviato da %s (dalla coda)", nm, who);
      next = true; break;
    }
    if (next) continue;
  }
  if (g_abandoned || g_bg) { portENTER_CRITICAL(&g_mux); g_busy = false; portEXIT_CRITICAL(&g_mux); }
  g_done = true;
  azioneOrigineImposta(AO_SISTEMA);                 // si libera la voce prima che il task sparisca (o torni ad aspettare)
  return;
 }
}

// Task creato al volo (come prima della 1.8.35): un turno e poi finisce.
static void runTask(void*) {
  turno(nullptr);
  drvTaskFine();
}

// Il motore parte nel task riservato all'avvio, se c'e ed e libero (schede senza PSRAM); altrimenti in un task nuovo, come prima.
static bool avviaMotore() {
  if (drvTaskRiservatoAvvia(turno, nullptr)) return true;
  return drvTaskCreate(runTask, "funzioni", FUNZIONI_STACK_DIM, NULL, 1, NULL, DRV_CORE_ANY);   // core: automatico (prima: core 1 fisso)
}

// All'avvio, prima della rete: stack del task "funzioni" e pool della prima app, una volta sola (VOS_WITH_RISERVA_APP).
void funzioniRiservaAvvio() {
#if VOS_WITH_RISERVA_APP
  if (!cfg.funzioniAttive) return;                  // sottosistema spento: niente riserva (si riaccende con il riavvio)
  bool pila = drvTaskRiservatoCrea("funzioni", FUNZIONI_STACK_DIM, 1);
  bool pool = funzioniPoolRiserva(FUNZIONI_MEMORIA_APP);
  vlog("SCRIPT: riservati all'avvio stack %u e pool app %u byte: %s", (unsigned)FUNZIONI_STACK_DIM, (unsigned)FUNZIONI_MEMORIA_APP,
       pila && pool ? "ok" : "memoria insufficiente (si creano al volo)");
#endif
}

// avvia il task (comune a "vsh <codice>" e agli script di /sbin)
bool vosfunzioni::startRun(const char* code, size_t len, bool bg, uint32_t maxMs, const char* name, ErrBuf& err, bool app, const char* use, bool admin, bool appAdmin, const CmdCall* call) {
  if (!cfg.funzioniAttive) { err = tr("Il sottosistema vdb e spento: accendilo dai Task"); return false; }
  if (heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) < 24000) { err = tr("RAM interna troppo bassa per avviare uno script"); return false; }
  bool was;
  portENTER_CRITICAL(&g_mux); was = g_busy; g_busy = true; portEXIT_CRITICAL(&g_mux);
  if (was) { err = g_modoApp ? tr("Mentre gira un'app non parte nessuno script") : tr("Un altro script e gia in esecuzione"); return false; }
  g_code = (char*)malloc(len + 1);
  if (!g_code) { g_busy = false; err = tr("RAM interna troppo bassa per avviare uno script"); return false; }
  memcpy(g_code, code, len); g_code[len] = 0;
  if (call) cmdCallSet(*call);                              // gli argomenti del comando: si copiano solo ora che il "busy" e nostro
  prepGlobals(bg, maxMs, name, app, use, admin, appAdmin, call != nullptr);
  if (!avviaMotore()) {
    free(g_code); g_code = NULL; g_busy = false; err = tr("Non riesco ad avviare lo script"); return false;
  }
  if (bg && !call) azionePubblica(AZ_PROGRAMMA, name, 1);       // chi avvia e il task che chiama (shell, pagina, regola)
  return true;
}

// Aspetta la fine dell'esecuzione partita con startRun (non in sottofondo) e ne prende uscita ed errore.
static bool waitRun(HeapBuf& out, ErrBuf& err, uint32_t maxMs) {
  uint32_t t0 = drvMillis();
  while (!g_done && drvMillis() - t0 < maxMs + 2500UL) vTaskDelay(pdMS_TO_TICKS(10));
  if (!g_done) {                                           // non risponde: il task liberera da solo il "busy"
    portENTER_CRITICAL(&g_mux); g_abandoned = true; portEXIT_CRITICAL(&g_mux);
    if (g_done) g_busy = false;                            // finito proprio adesso
    err = tr("Lo script non risponde");
    return false;
  }
  out.add(g_uscScript.o, g_uscScript.olen); if (g_uscScript.otrunc) out.add("\n...");
  err = g_uscScript.e;
  bool ok = g_runOk;
  g_busy = false;
  return ok;
}

bool funzioniValuta(const char* code, HeapBuf& out, ErrBuf& err, uint32_t maxMs) {
  out.clear(); err = "";
  size_t len = code ? strlen(code) : 0;
  if (len == 0 || len > FUNZIONI_CODICE_MAX) { err = tr("Script vuoto o troppo lungo"); return false; }
  if (!startRun(code, len, false, maxMs, "", err, false, "", true)) return false;   // "vsh <codice>" lo lancia solo l'Admin
  return waitRun(out, err, maxMs);
}

// Comando di un driver (vos_funzioni_cmd.cpp): il codice del driver con i permessi del suo use=, sincrono e con tempo limitato.
// admin = chi lo lancia e Admin E il sottocomando e dichiarato "admin": solo cosi le funzioni di scrittura della microSD sono presenti.
bool funzioniEseguiComando(const char* code, const char* use, bool admin, const CmdCall& call, HeapBuf& out, ErrBuf& err, uint32_t maxMs) {
  out.clear(); err = "";
  size_t len = code ? strlen(code) : 0;
  if (len == 0 || len > FUNZIONI_FILE_MAX) { err = tr("Il comando del driver e vuoto o troppo lungo"); return false; }
  if (!startRun(code, len, false, maxMs, "", err, true, use, false, admin, &call)) return false;
  return waitRun(out, err, maxMs);
}

bool funzioniAttive() { return cfg.funzioniAttive; }

int funzioniInfoEsecuzioni(InfoEsecuzioneFunzioni* r, int max) {
  if (max < 1 || !g_busy) return 0;
  if (g_modoApp) return funzioniAppInfo(r, max, drvMillis());
  memset(&r[0], 0, sizeof r[0]);
  snprintf(r[0].name, sizeof r[0].name, "%s", g_name);
  r[0].app = false;
  r[0].cmd = g_cmd || !g_bg;
  if (g_app) snprintf(r[0].use, sizeof r[0].use, "%s", g_use);
  r[0].seconds = (drvMillis() - g_startMs) / 1000;
  r[0].memory = (uint32_t)g_memScript.usati;
  return 1;
}

// ---------- app (1.8.34): piu app insieme ----------
// RAM interna prima di avviare un'app. Misure sulla C6 (27/11/2026): con il blocco libero piu grande sotto circa 20 KB le connessioni
// HTTPS non si aprono piu. Stessi valori di partenza della rete Thread.
#define APP_RAM_MINIMA      45000u    // RAM interna libera prima dell'avvio
#define APP_BLOCCO_MINIMO   45000u    // blocco libero piu grande prima dell'avvio
#define APP_RAM_DOPO        30000u    // RAM libera dopo l'avvio: mai sotto (regola: sotto carico il blocco non scende sotto 30 KB)

// RAM interna che l'app prende davvero (1.8.34b, niente piu stime): lo stack del task se e la prima (il task nasce con lei),
// e senza PSRAM il suo pool (FUNZIONI_MEMORIA_APP) e il suo contesto (uscita e stato). Con la PSRAM pool e contesto vanno li.
// Stack e pool riservati all'avvio (1.8.35) sono gia presi: se l'app usa quelli non costano nulla.
static uint32_t costoApp(bool prima, bool psram, bool poolRiservato) {
  bool pilaRiservata = drvTaskRiservatoLibero();
  uint32_t costo = (prima && !pilaRiservata) ? FUNZIONI_STACK_DIM : 0;
  if (!psram) costo += (uint32_t)sizeof(ContestoApp) + (poolRiservato ? 0u : (uint32_t)FUNZIONI_MEMORIA_APP);
  return costo;
}

static bool ramPerApp(bool prima, ErrBuf& err) {
  uint32_t libera = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  uint32_t blocco = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
  bool psram = heap_caps_get_total_size(MALLOC_CAP_SPIRAM) > 0;
  bool poolRiservato = funzioniPoolRiservaLibera();
  uint32_t costo = costoApp(prima, psram, poolRiservato);
  // Con stack e pool riservati all'avvio (1.8.35) l'app chiede solo il suo contesto: niente soglie da 45 KB
  // (1.8.35a: prima l'app era rifiutata con 59 KB liberi anche se non le serviva quasi nulla).
  bool usaRiserva = !psram && poolRiservato && (!prima || drvTaskRiservatoLibero());
  if (usaRiserva) {
    if (blocco >= sizeof(ContestoApp) && libera >= costo + APP_RAM_DOPO) return true;
  } else {
    bool bloccoOk = blocco >= APP_BLOCCO_MINIMO && (psram || poolRiservato || blocco >= FUNZIONI_MEMORIA_APP);   // il pool vuole un blocco unico
    if (libera >= APP_RAM_MINIMA && bloccoOk && libera >= costo + APP_RAM_DOPO) return true;
  }
  err.setf(tr("RAM insufficiente per avviare un'altra app (libera %u KB, blocco piu grande %u KB)"), (unsigned)(libera / 1024), (unsigned)(blocco / 1024));
  return false;
}

// Il contesto dell'app sta nella PSRAM se c'e (sulla S3 la RAM interna resta libera), altrimenti nella RAM interna.
static ContestoApp* nuovoContesto() {
  void* p = heap_caps_calloc(1, sizeof(ContestoApp), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) p = heap_caps_calloc(1, sizeof(ContestoApp), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  return (ContestoApp*)p;
}

// Avvia un'app (gia letta e controllata da vos_app.cpp) con i permessi del suo manifest. Torna subito: il motore la prende al prossimo giro.
bool funzioniAvviaApp(const AppInfo& a, ErrBuf& err) {
  err = "";
  size_t len = strlen(a.code);
  if (len == 0 || len > FUNZIONI_FILE_MAX) { err = tr("Script vuoto o troppo lungo"); return false; }
  if (!cfg.funzioniAttive) { err = tr("Il sottosistema vdb e spento: accendilo dai Task"); return false; }
  bool busy, app;
  portENTER_CRITICAL(&g_mux); busy = g_busy; app = g_modoApp; portEXIT_CRITICAL(&g_mux);
  if (busy && !app) { err = tr("Un altro script e gia in esecuzione"); return false; }
  if (!ramPerApp(!busy, err)) return false;
  ContestoApp* c = nuovoContesto();
  if (!c) { err = tr("RAM interna troppo bassa per avviare uno script"); return false; }
  snprintf(c->name, sizeof c->name, "%s", a.name);
  snprintf(c->use, sizeof c->use, "%s", a.use);
  c->appAdmin = !strcmp(a.who, "admin");
  if (!funzioniAppRiserva(c, funzioniAppLimite(), err)) { heap_caps_free(c); return false; }   // da qui il nome e nostro
  // la memoria dell'app: un blocco unico (pool), riservato adesso e liberato intero alla fine dell'app
  if (!funzioniPoolCrea(c->mem, FUNZIONI_MEMORIA_APP)) {
    funzioniAppTogli(c);
    err.setf(tr("RAM insufficiente per la memoria dell'app (%u KB in un blocco unico)"), (unsigned)(FUNZIONI_MEMORIA_APP / 1024));
    return false;
  }
  c->codice = (char*)malloc(len + 1);
  if (!c->codice || !rtInit(a)) { funzioniAppTogli(c); err = tr("RAM interna troppo bassa per avviare uno script"); return false; }
  memcpy(c->codice, a.code, len + 1);
  // il motore: se lavora gia per le app prende questa al prossimo giro; se e libero parte adesso
  int esito = funzioniAppPronta(c);
  if (esito == APP_MOTORE_OCCUPATO) { rtFree(a.name); err = tr("Un altro script e gia in esecuzione"); return false; }
  if (esito == APP_MOTORE_DA_AVVIARE && !avviaMotore()) {
    portENTER_CRITICAL(&g_mux); g_busy = false; g_modoApp = false; portEXIT_CRITICAL(&g_mux);
    rtFree(a.name); funzioniAppTogli(c);
    err = tr("Non riesco ad avviare lo script");
    return false;
  }
  azionePubblica(AZ_PROGRAMMA, a.name, 1);
  vlog("SCRIPT: app %s avviata (%u caratteri)", a.name, (unsigned)len);
  return true;
}
#endif
