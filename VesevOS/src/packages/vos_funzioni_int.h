// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_funzioni_int.h: stato interno delle funzioni VesevOS comune a vos_funzioni.cpp e vos_funzioni_scripts.cpp (non usare altrove).
#pragma once
#include "vos_funzioni.h"
#include "../core/vos_layout.h"
#include "../core/vos_ext.h"
#include "vos_progext.h"
#include "../drivers/vos_drv_time.h"   // drvMillis, per tutto il modulo delle funzioni
#include <freertos/FreeRTOS.h>   // portMUX_TYPE

#define FUNZIONI_CODA_MAX    4      // script in coda (azione "script <nome>" delle Automazioni)
#define SCRIPT_DIR    layoutPath(LAY_SCRIPTS)   // /sbin (prima della copia /scripts, vedi core/vos_layout.h)
#define SCRIPT_EXT    VOS_EXT_SCRIPT      // da core/vos_ext.h
#define FUNZIONI_ERR_BUF 321    // messaggio d'errore dell'ultima esecuzione

struct bvm;
struct DrvPool;                 // drivers/vos_drv_heap.h (lo usa solo vos_funzioni_mem.cpp)

namespace vosfunzioni {
// Memoria e uscita di UNA esecuzione (lo script o il comando, oppure ognuna delle app): il motore punta a quella del turno.
struct MemoriaFunzioni {
  void*    vivi;          // elenco dei blocchi vivi (script e comandi, vos_funzioni_mem.cpp)
  size_t   usati, picco;  // byte in uso e massimo raggiunto (tetto FUNZIONI_MEMORIA_MAX per esecuzione)
  DrvPool* pool;          // app: blocco unico da cui viene tutta la memoria (NULL = script o comando)
};
struct UscitaFunzioni {
  char   o[FUNZIONI_USCITA_MAX + 1]; size_t olen; bool otrunc;   // print
  char   e[FUNZIONI_ERR_BUF];        size_t elen;                // errore
};

// Un'app avviata (1.8.34: piu app insieme). Tutte girano nello stesso task, a turno: on_set, eventi Bluetooth, on_tick.
enum StatoApp : uint8_t { APP_RISERVATA, APP_PRONTA, APP_IN_CORSO, APP_FINITA };
struct ContestoApp {
  ContestoApp* dopo;
  volatile StatoApp stato;       // riservata (si prepara) -> pronta (codice copiato) -> in corso -> finita
  volatile bool ferma;           // richiesta di stop di questa app
  char     name[25];
  char     use[80];              // permessi del manifest (use=)
  bool     appAdmin;             // who=admin
  char*    codice;               // il testo del codice, fino al caricamento
  bvm*     vm;
  bool     suSet, suTick, suBle; // funzioni dell'app presenti
  bool     ok;                   // esito (app finita)
  uint32_t avvioMs, ultimoTick, durataMs;
  MemoriaFunzioni mem;
  UscitaFunzioni  usc;
};

extern portMUX_TYPE g_mux;
extern volatile bool g_busy, g_bg, g_stop, g_app, g_admin, g_appAdmin, g_cmd;   // g_admin: lanciato dall'Admin (script run, pagina Script, funzioni)
extern volatile bool g_modoApp;           // il task del motore lavora per le app (tutte insieme): niente script ne comandi
extern ContestoApp* volatile g_attiva;    // l'app del turno (NULL = script o comando)
extern UscitaFunzioni  g_uscScript;       // uscita dello script o del comando
extern UscitaFunzioni* g_usc;             // uscita del turno (print va qui)
extern MemoriaFunzioni g_memScript;
extern MemoriaFunzioni* g_mem;            // memoria del turno
extern char     g_name[25];
extern char     g_use[80];
extern uint32_t g_startMs;      // quando e partita l'esecuzione in corso
extern uint32_t g_runs, g_lastMs, g_lastPeak, g_lastLeak; extern bool g_lastOk;
extern int g_qn;
extern volatile bool g_toErr;

void qClear();
bool qPop(char* name, char* who);     // in vos_funzioni_scripts.cpp: primo script della coda (false = coda vuota)
size_t funzioniLiberaTutto();         // in vos_funzioni_mem.cpp: libera tutto cio che l'esecuzione del turno ha lasciato (app: il pool intero)
bool   funzioniPoolCrea(MemoriaFunzioni& m, size_t dim);   // riserva il pool di un'app (false = nessun blocco libero di dim byte)
size_t funzioniPoolCancella(MemoriaFunzioni& m);          // libera il pool intero; ritorna i byte che la macchina non aveva liberato
bool   funzioniPoolRiserva(size_t dim);                    // all'avvio: il pool riservato alla prima app (false = niente memoria)
bool   funzioniPoolRiservaLibera();                        // il pool riservato c'e e nessuna app lo usa
bool useHas(const char* w);     // permesso presente nel use= dell'app in corso?
int  migrateOld();              // sposta i vecchi script .be di /apps in /scripts (una volta per avvio)
// Diritti dell'Admin per l'esecuzione del turno: per le app (e i comandi dei driver) who=admin, per gli script chi li ha lanciati.
inline bool funzioniDirittiAdmin() { return g_app ? g_appAdmin : g_admin; }

// in vos_funzioni.cpp: avvia il task per uno script, un "vsh <codice>" o un comando di un driver
bool startRun(const char* code, size_t len, bool bg, uint32_t maxMs, const char* name, ErrBuf& err, bool app = false, const char* use = "",
              bool admin = false, bool appAdmin = false, const CmdCall* call = nullptr);
// in vos_funzioni_scripts.cpp: nome pulito e lettura di uno script di /sbin
#define NAME_BUF 40
#define FILE_READ_MAX 32768   // come fsReadText: oltre non legge
bool cleanNameTo(const char* in, char* out);                       // out: almeno NAME_BUF byte; true = nome valido
bool loadScript(const char* n, HeapBuf& code, ErrBuf& err);        // n gia ripulito e valido

// in vos_funzioni.cpp, per il motore delle app
uint32_t funzioniInizioTurno();                   // il turno di un'app comincia adesso: azzera il conto della raffica; ritorna l'ora (ms)
void funzioniPreparaVm(bvm* vm);                   // limiti di tempo e stack, poi le funzioni permesse dal use= del turno
void funzioniChiudi(const char* name, bool app, bool ok, uint32_t ms, bool tasto, bool led, bool registra);   // fine di un programma: memoria, tasto, Bluetooth, Thread, LED, esito
// in vos_funzioni_app.cpp: il motore delle app
bool funzioniAppGiro();                            // un giro su tutte le app; false = non ne resta nessuna (il motore e gia libero)
bool funzioniAppRiserva(ContestoApp* c, int limite, ErrBuf& err);   // controlli (doppia, limite, risorse) e posto nell'elenco
enum { APP_MOTORE_GIRA, APP_MOTORE_DA_AVVIARE, APP_MOTORE_OCCUPATO };
int  funzioniAppPronta(ContestoApp* c);              // la riservata e pronta: passa al motore. DA_AVVIARE = il "busy" ora e nostro, crea il task; OCCUPATO = c'e uno script (c liberata)
void funzioniAppTogli(ContestoApp* c);              // toglie un'app che non parte piu (riservata, o pronta col motore fermo) e la libera
bool funzioniAppChiediStop(const char* name);       // false = non e avviata
bool funzioniAppUsaLed(const char* use);            // il use= chiede un LED (alla fine il LED torna al modo normale)
int  funzioniAppInfo(InfoEsecuzioneFunzioni* r, int max, uint32_t ora);   // le app avviate, per l'elenco dei Task (ora = ms adesso)
}
using namespace vosfunzioni;
// in vos_funzioni_ble.cpp (funzioni Bluetooth, vedi li): app = app con use=ble (tutte le funzioni), altrimenti solo gestione (admin = lanciato dall'Admin)
void funzioniRegistraBle(bvm* vm, bool app, bool admin);
int  funzioniBleSmista(bvm* vm, bool& did);   // eventi del telefono -> on_write / on_read dell'app; 0 = bene, altro = errore funzioni VesevOS
void funzioniBleTerminato(const char* appName);     // l'app e finita: il Bluetooth si spegne
void funzioniBleInit();                         // una volta per esecuzione: collega la rete di sicurezza
// in vos_funzioni_thread.cpp (rete Thread, H2 e C6): solo app con thread in use=; admin = app con who=admin (accende, router, dataset)
void funzioniRegistraThread(bvm* vm, bool app, bool admin);
void funzioniThreadTerminato(const char* appName);   // l'app e finita: la sua porta UDP Thread si chiude
// in vos_funzioni_files.cpp: listdir() e stat() (solo lettura dei metadati). Gli script le hanno sempre; le app solo con "files" in use=.
void funzioniRegistraFile(bvm* vm);
// aiuti di vos_funzioni_files.cpp: scrivono chiave -> valore nella mappa che sta in cima alla pila
void funzioniMettiInt(bvm* vm, const char* k, long v);
void funzioniMettiBool(bvm* vm, const char* k, bool v);
void funzioniMettiTesto(bvm* vm, const char* k, const char* v);
void funzioniAvvolgi(bvm* vm, const char* cls);
void funzioniRichiedeFunz(bvm* vm, const char* group);   // se l'utente ha tolto la funzionalita (Sistema > Funzionalita): eccezione "funzionalita spenta"; si chiama all'inizio delle funzioni sd_*, gpio_*, i2c_*, spi_*, dev_*   // mappa/lista grezza in cima -> oggetto "map"/"list" usabile dallo script
// in vos_funzioni_data.cpp: data_dir(), data_write(), data_read(), data_rm() della cartella dei dati; solo le app con data=1 e "files" in use=
void funzioniRegistraDati(bvm* vm, const char* appName);
// in vos_funzioni_dev.cpp: dev_get() e dev_set() delle app
void funzioniRegistraDev(bvm* vm);
// in vos_funzioni_dev.cpp: pwm(nome, duty [, hz]); la funzione si registra solo con VOS_WITH_PWM (altrimenti non fa nulla). app = app (il nome serve in use=); admin = puo cambiare la frequenza
void funzioniRegistraPwm(bvm* vm, bool app, bool admin);
// in vos_funzioni_dev.cpp: contatore(nome [, azzera]); si registra solo con VOS_WITH_CONTATORE (altrimenti non fa nulla)
void funzioniRegistraContatore(bvm* vm, bool app);
// in vos_funzioni_https.cpp: scarica(url, dimMax) = testo di un file https (driver vos_drv_https). Script sempre; app solo con https in use=.
void funzioniRegistraHttps(bvm* vm);
// in vos_funzioni_sd.cpp: funzioni della microSD (vedi li). app = app con use=sd; admin = script lanciato dall'Admin o app con who=admin.
void funzioniRegistraSd(bvm* vm, bool app, bool admin);
// in vos_funzioni_hw.cpp: gpio_*, i2c_*, spi_transfer, uptime, delay_us dei driver (solo con i moduli ELF). app = solo i gruppi in use=; admin = scrittura consentita.
void funzioniRegistraHw(bvm* vm, bool app, bool admin);
void funzioniRegistraLed(bvm* vm, bool rgb, bool mono, bool vecchioLed, bool vecchioLed2);   // vos_funzioni_led.cpp: led_rgb1(), led1() e i nomi vecchi (errore chiaro)
// in vos_funzioni_cmd.cpp: comandi dei driver. cmdCallSet copia gli argomenti (si chiama quando il "busy" e gia nostro); funzioniRegistraCmd da' al codice args() e cmd().
void cmdCallSet(const CmdCall& call);
void funzioniRegistraCmd(bvm* vm);
