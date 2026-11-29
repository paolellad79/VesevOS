// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS 1.8.14 - ESP32-S3 SuperMini
// Piccolo sistema operativo: pagina web (HTTPS), shell, utenti, rete tra schede, automazioni. Progetto in piu file.
//
// vos_main.cpp: punto di ingresso del firmware (app_main di ESP-IDF). Prima stava nello sketch Arduino (setup e loop).
// Si compila con ESP-IDF 5.5 (progetto idf/, fuori dal repo). Qui si collega tutto, come in vos_wire.cpp: livello "8" per checklayers.
//
// TASK PRINCIPALE (era il loopTask di Arduino, stessi valori di fabbrica del core Arduino-ESP32 3.3):
//   nome "loopTask" (resta quello vecchio: lo cercano autodiagnosi, tabella degli stack e rapporti dei crash),
//   core AUTOMATICO (prima: core 1 fisso; vedi drivers/vos_drv_task.h), priorita 1 (la piu bassa dopo l'idle), stack 8192 byte in RAM interna.
//   Fa prima vosSetup() (una volta), poi vosLoop() senza fine. Il task e iscritto al watchdog dei task (30 s di base, panico + riavvio)
//   da wdInit() con drvLoopWdtEnable(); a ogni giro vosLoop() lo alimenta. Il task "main" di ESP-IDF crea il task principale e finisce.
#include <stdlib.h>
#include "drivers/vos_drv_task.h"
#include <time.h>
#include "vos_wire.h"
#include "drivers/vos_drv_fs.h"
#include "core/vos_ram.h"
#include "core/vos_risorse_file.h"
#include "core/vos_risorse.h"
#include "core/vos_risorse_avviso.h"
#include "core/vos_risorse_tocco.h"
#include "core/vos_common.h"
#include "core/vos_log.h"
#include "core/vos_tmpclean.h"
#include "core/vos_diario.h"
#include "core/vos_crash.h"
#include "core/vos_diag.h"
#include "core/vos_serial.h"
#include "devices/vos_pins.h"
#include "devices/vos_io.h"
#include "devices/vos_drvres.h"
#include "devices/vos_sd.h"
#include "core/vos_config.h"
#include "core/vos_layout.h"
#include "security/vos_auth.h"
#include "packages/vos_aggiorna.h"
#include "packages/vos_mfa.h"
#include "packages/vos_power.h"
#if VOS_WITH_REC
#include "packages/vos_rec.h"
#endif
#include "packages/vos_stats.h"
#include "core/vos_sys.h"
#include "devices/vos_led.h"
#include "net/vos_net.h"
#include "packages/vos_btn.h"
#include "core/vos_time.h"
#include "interfaces/vos_web.h"
#include "interfaces/vos_shell.h"
#include "core/vos_i18n.h"
#include "core/vos_boot.h"
#include "core/vos_audit.h"
#include "core/vos_updorder.h"
#include "core/vos_fw.h"
#include "core/vos_wd.h"
#include "core/vos_wdset.h"
#include "packages/vos_ble.h"
#include "packages/vos_funzioni.h"
#include "packages/vos_prog.h"
#include "packages/vos_elf.h"
#include "drivers/vos_drv_gpio.h"
#include "drivers/vos_drv_time.h"
#include "drivers/vos_drv_console.h"
#include "drivers/vos_drv_boot.h"
#include "drivers/vos_drv_heap.h"
#include "drivers/vos_drv_sys.h"
#include "drivers/vos_drv_wifi.h"
#include "core/vos_apwin.h"
#include "core/vos_primo_avvio.h"
#include "core/vos_radio154.h"
#include "core/vos_thread.h"
#include "net/vos_net.h"

// Task principale: valori scelti per fare come il core Arduino (vedi la nota in cima al file).
static const char*    MAIN_TASK_NAME  = "loopTask";
static const uint32_t MAIN_TASK_STACK = VOS_PILA_PRINCIPALE;     // byte (8192; C3: ridotto, vedi boards/)
static const int      MAIN_TASK_PRIO  = 1;
static const int      MAIN_TASK_CORE  = DRV_CORE_ANY;   // core: automatico (prima: core 1 fisso)

// Tasto BOOT (GPIO0). L'azione si decide quando lo LASCI; intanto il LED dice cosa succedera:
//   meno di 2 s (click)    : 1, 2 o 3 click veloci fanno l'azione scelta nella pagina (di fabbrica: 1 = esce dal modo aereo, 2 = WPS)
//   2-7 s   (LED azzurro)  : spegne il filtro IP (uscita di emergenza)
//   8-19 s  (LED giallo)   : azzera le password degli amministratori + mostra sulla seriale la password dell'hotspot
//   20 s o piu (LED rosso) : ripristino di fabbrica (cancella tutto) e riavvio
static void bootButton() {
  static uint32_t since = 0;
  if (!drvGpioRead(VOS_PIN_BOOT)) {
    if (since == 0) since = drvMillis();
    uint32_t held = drvMillis() - since;
    ledSetHold(held >= 20000 ? 3 : held >= 8000 ? 2 : held >= 2000 ? 1 : 0);
    return;
  }
  if (!since) return;
  uint32_t held = drvMillis() - since;
  since = 0;
  ledSetHold(0);
  if (held >= 2000) btnLongRelease();
  if (btnTestActive()) { if (held >= 2000) btnTestLong(held); else if (held >= 50) btnClick(); return; }   // modo prova: niente azioni
  // Prima configurazione: una pressione accende l'hotspot aperto per 10 minuti (lo fa il task di rete). Senza Wi-Fi (H2) non c'e hotspot:
  // i click vanno al gestore normale, cosi i 3 click aprono la finestra della shell Bluetooth anche al primo avvio (decisione del 26/11/2026).
  if (VOS_HAS_WIFI && !cfg.setupDone && held >= 50 && held < 2000) {
    if (primoAvvioPressione()) vlog("SETUP: tasto BOOT premuto: la rete si accende (hotspot aperto, 10 minuti)");
    else vlog("SETUP: tasto BOOT premuto: finestra dell'hotspot rinnovata (10 minuti)");
    return;
  }
  cfgSetOrigin("tasto BOOT");
  statNote(held >= 20000 ? ST_BOOT_20S : held >= 8000 ? ST_BOOT_8S : held >= 2000 ? ST_BOOT_2S : ST_BOOT_SHORT);
  if (held >= 20000) {
    vlog("SISTEMA: ripristino di fabbrica con il tasto BOOT");
    cfgFactoryReset(); sysReboot("ripristino di fabbrica con il tasto BOOT", 300);
  } else if (held >= 8000) {
    authResetAdmin();
    int mf = mfaOffAdmins();
    if (mf) vlog("SICUREZZA: MFA disattivato per %d amministratori con il tasto BOOT", mf);
    cfg.serialAuth = true;
    // Codice di abbinamento della shell Bluetooth: torna al valore di fabbrica "nessuno" e il codice fisso si cancella (decisione
    // dell'utente del 26/11/2026). I telefoni gia abbinati restano (la loro cartella NVS "nimble_bond" non si tocca).
    cfg.bleModoCodice = 0;
    cfg.bleCodiceFisso = "";
    auditEvent(AUD_INFO, "tasto", tr("Tasto BOOT 8 s: password degli amministratori e codice di abbinamento Bluetooth azzerati"));
    bool svc = cfgSvcRecover();       // hotspot, HTTP, HTTPS e porte standard: si rientra sempre
    cfgSave();
    webAllowFirstPass();
    if (VOS_HAS_WIFI) shellSerialShowPass();   // senza Wi-Fi (H2) non c'e hotspot: niente password da mostrare
    ledSetFault(true); drvDelayMs(1500); ledSetFault(false);
    if (svc) sysReboot("tasto BOOT 8 s", 300);   // porte e server si applicano al riavvio
  } else if (held >= 2000) {
    fwOff("tasto BOOT");
  } else if (held >= 50) {
    btnClick();
  }
}

// Marchio che il recovery cerca nel file prima di installarlo (non cambiare: vedi recovery/VesevOS_Recovery_IDF/recovery_check.h)
static const char VOS_FW_MARK[] __attribute__((used)) = "{FW:VesevOS}";
bool g_extmem = false;                                // letto da shell (comando diag): i blocchi grandi vanno in PSRAM?
static bool g_nvsOk = true;                           // drvPlatformInit() ha avviato la NVS?

static void vosSetup() {
  (void)*(volatile const char*)VOS_FW_MARK;          // tiene il marchio nel file anche dopo l'ottimizzazione
  vosWire();                                        // collega pagina e package ai ganci del nucleo (prima di ogni avvio)
  diaryEarly();                                     // prima di tutto: salva l'istantanea lasciata dall'avvio precedente
  crashEarly();                                     // rapporto dell'eventuale crash precedente (memoria RTC)
  crashInstall();                                   // da qui un crash lascia motivo e backtrace
  drvConBegin(115200);
  drvConSetTxTimeoutMs(10);                       // attesa massima 10 ms a scrittura (era 100): se il PC non legge, loop non si ferma per secondi; con 0 si perdevano pezzi di testo
  drvDelayMs(300);
  logInit();
  ramTrace("log");
  if (!g_nvsOk) { vlog("NVS: non parte (memoria dei dati di sistema)"); diagSegnala(DC_AVVIO, 1); }
  if (drvNvsEraseReason() != 0) vlog("ATTENZIONE: NVS cancellata e rifatta all'avvio (codice 0x%x): contatori e dati di sistema azzerati", (unsigned)drvNvsEraseReason());
  if (VOS_PSRAM_MALLOC && drvPsramTotal() > 0) { drvExtmemEnable(256); g_extmem = true; ramTlsToPsram(); }
  drvLogOff("esp-tls-mbedtls");                     // un browser che non si fida del certificato non riempie la seriale di errori ogni 30 s
  drvLogOff("esp_https_server");
  drvLogOff("httpd");
  diaryStage("pins");
  pinsInit();
  drvGpioMode(VOS_PIN_BOOT, DG_INPUT_PULLUP);
  pinClaim(VOS_PIN_BOOT, "Sistema", "Tasto fisico (click = azioni scelte, 2 s = filtro IP, 8 s = password, 20 s = fabbrica)", true);

  diaryStage("fs");
  const bool fsOk = drvFsBegin(true);
  if (!fsOk) { vlog("FS: LittleFS non parte"); diagSegnala(DC_AVVIO, 3); }
  else if (drvFsFormattatoOra()) vlog("FS: formattato (il montaggio era fallito: partizione vuota o rovinata)");
  ramTrace("fs");
  risToccoInit();                                  // avviso in audit se qualcuno scrive dentro /usr/share/vesevos (vedi core/vos_risorse_tocco.h)
  if (fsOk) risCopieSeMancano();                   // file di /usr/share/vesevos che mancano (radio, manuale, licenze): dalla copia del firmware, mai sovrascritti
  {                                                // file di /usr/share/vesevos: l'elenco SHA256SUMS deve essere ben formato (ogni file si controlla alla prima richiesta)
    RisEsito re = risElencoAvvio();
    if (re == RIS_OK) vlog("RISORSE: elenco SHA256SUMS controllato (formato buono)");
    else vlog("RISORSE: elenco SHA256SUMS non valido o mancante (%s): i servizi che usano i file usano il ripiego", risCodice(re));
  }
  powerBegin();
  diaryStage("cfg");
  if (const char* lay = layoutInit()) vlog("%s", lay);   // cartelle di sistema e copia della configurazione in /etc (prima di leggerla)
  if (!cfgLoad()) { vlog("CFG: nessun file, uso i valori iniziali"); cfgSave(); }
  ramTrace("cfg");
  primoAvvioInit(cfg.setupDone);                   // guida non finita = prima accensione: radio spenta in attesa del tasto BOOT
  logSetLevel(cfg.logLevel);
#if VOS_WITH_REC
  recBegin();                                      // registratore di dati: il task parte dopo la lettura della configurazione (spento di fabbrica)
#endif
  wdSetInit();                                     // tempo salvato del Task watchdog (gia dopo la lettura della config)
  serialApply();                                   // velocita, attesa di scrittura
  setenv("TZ", cfg.tz.c_str(), 1); tzset();         // il fuso subito: cosi le righe del registro hanno l'ora locale fin dall'inizio
  vlog("%s %s in avvio", VOS_NAME, VOS_VERSION);
  crashBoot();                                      // se il riavvio viene da un crash: log e /crash.txt
  diagBoot();                                       // causa dell'ultimo riavvio come codice per i lampi del LED

  diaryStage("io");
  ioInit();                                        // periferiche a classi (rele, led, pin...): uscite spente
  ramTrace("io");
#if VOS_WITH_ELF
  drvresInit();                                    // pin dei driver ELF (.vde): dopo ioInit, cosi i pin gia dati alle periferiche non si toccano
#endif
  diaryStage("lang");
  langInit();
  ramTrace("lingua");
  // La PSRAM parte presto (SPIRAM_BOOT_INIT); qui si dice solo se c'e: senza avviso un guasto passerebbe inosservato.
  if (drvPsramTotal() > 0) vlog("%s", trf("PSRAM: %lu KB", (unsigned long)(drvPsramTotal() / 1024)).c_str());
  else vlog("%s", tr("PSRAM non trovata: uso solo la RAM interna"));
  auditInit();                                     // controllo della configurazione (allarmi)
  ramTrace("audit");
  updOutcomeBoot();                                // esito di un aggiornamento fatto dal recovery (registro e audit), poi lo cancella
  bleServiceInit();                                // servizi iscritti nel registro (vos_service) prima dell'avvio
  radio154Init();                                  // radio 802.15.4 (H2, C6): solo il blocco, la radio resta SPENTA (la accende solo un programma)
  threadInit();                                    // rete Thread (H2, C6): solo il blocco, resta SPENTA (la accende solo l'Amministratore)
  threadModoAvvio();                               // modalita Thread (C6): crash = modo normale; altrimenti pagina spenta e Thread acceso dal loop
  funzioniServizioInit();                              // sottosistema vdb (funzioni VesevOS): acceso di fabbrica, si spegne dai Task
  funzioniRiservaAvvio();                          // schede senza PSRAM: stack del motore e pool della prima app, PRIMA di Wi-Fi, pagina e Thread (non spezzano il blocco grande)
#if VOS_WITH_ELF
  elfServiceInit();                                // sottosistema vde (moduli ELF): acceso di fabbrica (interruttore salvato in /vesevos.conf)
#endif
#if !VOS_HAS_WIFI
  // Scheda senza Wi-Fi (H2, fase 1): la rete non parte (net/vos_net.cpp), quindi niente pagina web, HTTPS, NTP e aggiornamenti dalla rete.
  // Si accende solo la pila TCP/IP senza interfacce: i comandi che usano i socket rispondono con un errore invece di fermare il sistema.
  if (!drvPilaIpAvvia()) vlog("NET: pila TCP/IP non avviata");
  vlog("NET: questa scheda non ha il Wi-Fi: rete, pagina web e aggiornamenti dalla rete non disponibili");
#endif
  bootRun();  // sys, led, net, time, web, rules, mqtt, mesh, wd: nell'ordine scelto (con le dipendenze)
  ramTrace("servizi");
  progBootStart();                                 // i programmi con avvio automatico (di fabbrica nessuno), dopo i servizi
  diaryStage("avviato");
  ramTrace("avviato");
#if VOS_WITH_SD
  if (sdConfigured()) sdAutoStart();               // la microSD configurata si monta da sola appena risponde (task di fondo, priorita bassa); senza microSD il task (6 KB di stack) non nasce
#endif
  aggiornaInit();                                  // aggiornamenti: spenti di fabbrica, qui solo la data dell'ultimo controllo
  tmpCleanStart();                                 // tra 30 s toglie i .tmp~ lasciati da un taglio di corrente (task di fondo, una volta)
  diaryInit();                                     // dopo sysInit: contatore avvii pronto; scrive la riga AVVIO e, se anomalo, i dettagli
  ledSetSetup(!cfg.setupDone);                     // arcobaleno lento finche la prima configurazione non e finita
  vlog("Pronto. Guida di configurazione: %s", cfg.setupDone ? "finita" : "NON finita (radio spenta: premi il tasto BOOT per accendere l'hotspot aperto per 10 minuti)");   // la rete la dicono le righe NET: seguenti
}

static void vosLoop() {
  static bool first = true; if (first) { first = false; diaryStage("L:start"); }
  diaryStage("L:shell");  shellSerialPoll();
  diaryStage("L:button"); bootButton(); btnTick(!drvGpioRead(VOS_PIN_BOOT));
  diaryStage("L:ble");    bleTick();
  diaryStage("L:thread"); threadTick();               // rete Thread: esito dell'ingresso, scadenza della finestra (H2, C6)
  diaryStage("L:bleshell"); shellBlePoll();
  diaryStage("L:power");  powerTick();
  diaryStage("L:stats");  statsTick();
  diaryStage("L:pin");    pinTestTick();
  diaryStage("L:io");     ioTick();
  diaryStage("L:stable"); bootStable();
  diaryStage("L:serial"); serialTick();
  diaryStage("L:agg");    aggiornaTick();
  diaryStage("L:ris");    risorseTick();
  diaryStage("L:lang");   langTick();
  diaryStage("L:wdt");    drvLoopWdtFeed();
  drvDelayMs(10);
}

// Il task principale: l'avvio una volta, poi il ciclo. Il watchdog si alimenta anche prima di ogni giro, come faceva il loopTask di Arduino
// (cosi il primo giro dopo un avvio lungo parte con il tempo intero).
static void mainTask(void*) {
  vosSetup();
  for (;;) {
    drvLoopWdtFeed();
    vosLoop();
  }
}

// Ingresso di ESP-IDF (al posto di setup/loop di Arduino). Prepara la piattaforma e lancia il task principale.
extern "C" void app_main(void) {
  g_nvsOk = drvPlatformInit();                      // log di fabbrica e NVS: prima di tutto, come faceva initArduino
  if (!drvMainTaskStart(mainTask, MAIN_TASK_NAME, MAIN_TASK_STACK, MAIN_TASK_PRIO, MAIN_TASK_CORE)) drvSysRestart();   // niente memoria per il task: riprova col riavvio
}
