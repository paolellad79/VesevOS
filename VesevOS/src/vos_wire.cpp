// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_wire.cpp
#include "vos_wire.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core/vos_hooks.h"
#include "core/vos_cpupm.h"
#include "core/vos_sys.h"
#include "core/vos_wd.h"
#include "core/vos_radio154.h"
#include "core/vos_thread.h"
#include "core/vos_i18n.h"
#include "core/vos_region.h"
#include "drivers/vos_drv_heap.h"
#include "interfaces/vos_web.h"
#include "interfaces/vos_shell.h"
#include "packages/vos_rules.h"
#include "packages/vos_mqtt.h"
#include "packages/vos_mesh.h"
#include "packages/vos_ble.h"
#include "packages/vos_ble_shell.h"
#include "packages/vos_mfa.h"
#include "packages/vos_btn.h"
#include "packages/vos_dev_pkg.h"
#include "packages/vos_rec.h"
#include "packages/vos_funzioni_thread.h"
#include "devices/vos_led.h"
#include "devices/vos_dev.h"
#include "devices/vos_io.h"
#include "net/vos_net.h"
#include "net/vos_traffic.h"

static bool mqttPub(const char* sub, const char* msg) { return mqttPublishRel(sub, msg, false); }
static void radiosOff() { meshStop(); bleStop(); threadFerma(); radio154Ferma(); }   // modo aereo e sonno: tutte le radio, anche Thread e la 802.15.4 (H2, C6)
static bool heapIntegraW() { return drvHeapIntegra(); }
static void riavviaPulitoW(const char* motivo) { sysReboot(motivo, 0); }

static void shellExecW(const char* line, OutSink& out, int role) { shellExec(line, out, role); }
static bool devIsOnW(const char* id) { const DevOps* d = devFind(id); return d && d->state && d->state(); }
static NetState netStateW() { return netState(); }
static int cpuTickW(float tempC, int busyPct) { cpuPmTick(tempC, busyPct); return (int)cpuPmThermal(); }

#if VOS_WITH_THREAD
// Rete Thread: le funzioni VesevOS (packages) arrivano alla politica (core/vos_thread) solo da qui, con tipi standard (regola di adiacenza).
static bool copiaErrore(bool ok, const ErrBuf& e, char* err, size_t cap) {
  if (!ok && err && cap) snprintf(err, cap, "%s", e.c_str());
  return ok;
}
static bool thAccendi(const char* chi, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadAccendi(chi, e), e, err, cap); }
static bool thSpegni(const char* chi, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadSpegni(chi, e), e, err, cap); }
static bool thRouter(bool si, const char* chi, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadRouter(si, chi, e), e, err, cap); }
static bool thDatasetImposta(const char* hex, const char* chi, char* err, size_t cap) {
  ErrBuf e;
  return copiaErrore(threadDatasetImposta(hex, chi, e), e, err, cap);
}
static bool thDatasetLeggi(char* hex, size_t hexCap, char* err, size_t cap) {
  ErrBuf e;
  return copiaErrore(threadDatasetLeggi(hex, hexCap, e), e, err, cap);
}
static const char* thRuolo() { return threadRuoloNome(threadRuolo()); }
static int thIndirizzi(char* testi, int max) {
  if (max > THREAD_IND_MAX) max = THREAD_IND_MAX;
  return threadIndirizzi(reinterpret_cast<char (*)[THREAD_IND_TESTO]>(testi), max);
}
static bool thUdpApri(const char* prog, int porta, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadUdpApri(prog, porta, e), e, err, cap); }
static bool thUdpChiudi(const char* prog, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadUdpChiudi(prog, e), e, err, cap); }
static bool thUdpInvia(const char* prog, const char* ind, int porta, const uint8_t* dati, size_t n, char* err, size_t cap) {
  ErrBuf e;
  return copiaErrore(threadUdpInvia(prog, ind, porta, dati, n, e), e, err, cap);
}
static bool thUdpRicevi(const char* prog, char* da, size_t daCap, int* porta, uint8_t* dati, size_t cap, size_t* n) {
  ThreadUdpMsg m;
  if (!threadUdpRicevi(prog, m)) return false;
  if (m.n > cap) return false;                                     // non succede: il chiamante ha un buffer di udpDatiMax byte
  snprintf(da, daCap, "%s", m.da);
  *porta = m.porta;
  memcpy(dati, m.dati, m.n);
  *n = m.n;
  return true;
}
#if VOS_WITH_THREAD_RETE_NUOVA
static bool thReteNuova(const char* nome, const char* chi, char* err, size_t cap) {
  ErrBuf e;
  return copiaErrore(threadReteNuova(nome, chi, e), e, err, cap);
}
#else
#define thReteNuova nullptr
#endif
#if VOS_WITH_THREAD_INGRESSO
static bool thCodiceImposta(const char* codice, const char* chi, char* err, size_t cap) {
  ErrBuf e;
  return copiaErrore(threadCodiceImposta(codice, chi, e), e, err, cap);
}
#else
#define thCodiceImposta nullptr
#endif
#if VOS_WITH_THREAD_FINESTRA
static bool thFinestraApri(int minuti, const char* codice, const char* chi, char* err, size_t cap) {
  ErrBuf e;
  return copiaErrore(threadFinestraApri(minuti, codice, chi, e), e, err, cap);
}
static int thFinestraStato(int* secondi, uint32_t* entrati) { return (int)threadFinestraStato(secondi, entrati); }
#else
#define thFinestraApri nullptr
#define thFinestraStato nullptr
#endif
#if VOS_WITH_THREAD_RETE
// Dispositivo (core) -> ThreadAppVicino (packages).
static void thCopiaVicino(const ThreadDispositivo& d, ThreadAppVicino& v) {
  v.qualita = d.qualita;
  v.rssi = d.rssi == THREAD_RSSI_NULLO ? THREAD_APP_RSSI_NO : d.rssi;
  v.router = d.tipo == THREAD_DISP_ROUTER;
  v.capo = d.capo;
  v.ponte = d.ponte;
  v.centro = false;
}

// Prima questa scheda (nome = sigla del chip, per esempio "C6"), poi i vicini: nome locale se c'e, altrimenti "0x" + rloc16.
static int thVicini(ThreadAppVicino* out, int max) {
  if (max <= 0) return 0;
  ThreadDispositivo io;
  int n = 0;
  if (threadQuestaScheda(io)) {
    const char* chip = VOS_CHIP;
    if (!strncmp(chip, "ESP32-", 6)) chip += 6;
    thCopiaVicino(io, out[0]);
    snprintf(out[0].nome, sizeof out[0].nome, "%s", chip);
    out[0].centro = true;
    n = 1;
  }
  int posti = max - n < THREAD_DISP_MAX ? max - n : THREAD_DISP_MAX;
  if (posti <= 0) return n;
  ThreadDispositivo* d = (ThreadDispositivo*)malloc(sizeof(ThreadDispositivo) * posti);   // heap: la pila del task delle funzioni e corta
  if (!d) return -1;
  int quanti = threadDispositivi(d, posti);
  for (int i = 0; i < quanti; i++) {
    ThreadAppVicino& v = out[n++];
    thCopiaVicino(d[i], v);
    threadNomeLeggi(d[i].ext, v.nome, sizeof v.nome);
    if (!v.nome[0]) snprintf(v.nome, sizeof v.nome, "0x%04x", (unsigned)d[i].rloc16);
  }
  free(d);
  return n;
}
#else
#define thVicini nullptr
#endif
#if VOS_WITH_THREAD_PONTE
// Ponte verso il Wi-Fi di casa (core) -> funzioni VesevOS (packages), con tipi standard.
static bool thPonteAccendi(const char* chi, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadPonteAccendi(chi, e), e, err, cap); }
static bool thPonteSpegni(const char* chi, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadPonteSpegni(chi, e), e, err, cap); }
static bool thPonteStato(ThreadAppPonte* out, char* err, size_t cap) {
  (void)err;
  (void)cap;
  ThreadPonteInfo info;
  out->acceso = threadPonteStato(info);                            // false = spento (info a zero)
  out->instradamento = info.instradamento;
  out->nat64 = info.nat64;
  snprintf(out->prefisso, sizeof out->prefisso, "%s", info.prefisso);
  snprintf(out->prefissoNat64, sizeof out->prefissoNat64, "%s", info.prefissoNat64);
  return true;
}
#else
// Scheda Thread senza ponte (H2, niente Wi-Fi): le funzioni esistono ma rispondono con un errore chiaro.
static bool thPonteAssente(char* err, size_t cap) {
  if (err && cap) snprintf(err, cap, "%s", tr("Questa scheda non puo fare da ponte: servono il Wi-Fi e la rete Thread"));
  return false;
}
static bool thPonteAccendi(const char*, char* err, size_t cap) { return thPonteAssente(err, cap); }
static bool thPonteSpegni(const char*, char* err, size_t cap) { return thPonteAssente(err, cap); }
static bool thPonteStato(ThreadAppPonte*, char* err, size_t cap) { return thPonteAssente(err, cap); }
#endif
#if VOS_WITH_MODO_THREAD
// Modalita Thread client e ponte (core) -> app thread-client e thread-nat, comando vesevos-thread e tasto BOOT (packages, interfaces), con tipi standard.
static void thModoLeggi(ThreadAppModo* out) {
  ThreadModoInfo m;
  threadModoLeggi(m);
  snprintf(out->rete, sizeof out->rete, "%s", m.rete);
  out->ponte = m.ponte;
  out->codice = m.codice;
  out->attivo = m.attivo;
  out->provato = m.provato;
}
static bool thModoImposta(const char* rete, const char* codice, bool ponte, const char* chi, char* err, size_t cap) {
  ErrBuf e;
  return copiaErrore(threadModoImposta(rete, codice, ponte, chi, e), e, err, cap);
}
static bool thModoCambia(bool thread, const char* chi, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadModoCambia(thread, chi, e), e, err, cap); }
// Tasto BOOT (2 click): in modalita Thread esce, altrimenti entra.
static bool thModoTasto(const char* chi, char* err, size_t cap) { return thModoCambia(!threadModoAttivo(), chi, err, cap); }
#else
#define thModoLeggi nullptr
#define thModoImposta nullptr
#define thModoCambia nullptr
#endif
#if VOS_WITH_THREAD_CERCA
// Ricerca delle reti vicine (core) -> thread_cerca_reti() (packages), con tipi standard.
static bool thCercaAvvia(const char* chi, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadCercaAvvia(chi, e), e, err, cap); }
static int thCercaEsito(ThreadAppRete* out, int max) {
  if (!out || max <= 0) return threadCercaEsito(nullptr, 0);
  if (max > THREAD_CERCA_MAX) max = THREAD_CERCA_MAX;
  ThreadReteVista* v = (ThreadReteVista*)malloc(sizeof(ThreadReteVista) * max);   // heap: la pila del task delle funzioni e corta
  if (!v) return -2;
  int n = threadCercaEsito(v, max);
  for (int i = 0; i < n; i++) {
    snprintf(out[i].nome, sizeof out[i].nome, "%s", v[i].nome);
    out[i].canale = v[i].canale;
    out[i].pan = v[i].pan;
    out[i].rssi = v[i].rssi;
    out[i].lqi = v[i].lqi;
    out[i].ingresso = v[i].ingresso;
  }
  free(v);
  return n;
}
#else
#define thCercaAvvia nullptr
#define thCercaEsito nullptr
#endif
static const ThreadAppOps kThreadOps = {
  THREAD_IND_TESTO, THREAD_IND_MAX, THREAD_UDP_DATI_MAX, THREAD_DATASET_HEX,
  thAccendi, thSpegni, thRouter, thDatasetImposta, thDatasetLeggi,
  thRuolo, thIndirizzi, thUdpApri, thUdpChiudi, thUdpInvia, thUdpRicevi, threadUdpRilascia, threadNomeRete,
  thReteNuova, thCodiceImposta, thFinestraApri, thFinestraStato,
  thVicini,
  thPonteAccendi, thPonteSpegni, thPonteStato,
  thModoLeggi, thModoImposta, thModoCambia,
  thCercaAvvia, thCercaEsito,
};
#endif
#if VOS_WITH_THREAD_INGRESSO
// Tasto BOOT (packages) -> ingresso nella rete Thread (core), con tipi standard.
static bool thIngresso(const char* chi, char* err, size_t cap) { ErrBuf e; return copiaErrore(threadIngressoAvvia(chi, e), e, err, cap); }
#endif

void vosWire() {
  g_hooks.webInit      = webInit;
  g_hooks.webStart     = webStart;
  g_hooks.webSospendi  = webSospendi;
  g_hooks.webRiprendi  = webRiprendi;
  g_hooks.taskSospendiTutti = sysTaskSospendiTutti;
  g_hooks.taskRiprendiUno = sysTaskRiprendiUno;
  g_hooks.heapIntegra  = heapIntegraW;
  g_hooks.riavviaPulito = riavviaPulitoW;
  g_hooks.webRotte     = webRotte;
  g_hooks.webHttpsUp   = webHttpsUp;
  g_hooks.webTrimIdle  = webTrimIdle;
  g_hooks.rulesInit    = rulesInit;
  g_hooks.mqttInit     = mqttInit;
  g_hooks.meshInit     = meshInit;
  g_hooks.mqttPublish  = mqttPub;
  g_hooks.mfaOn        = mfaOn;
  g_hooks.btnWpsClicks = btnWpsClicks;
  g_hooks.radiosOff    = radiosOff;
  g_hooks.ledInit      = ledInit;
  g_hooks.netInit      = netInit;
  g_hooks.ledAlarm     = ledSetAlarm;
  g_hooks.ledFault     = ledSetFault;
  g_hooks.ledShutdown  = ledShutdown;
  g_hooks.netState     = netStateW;
  g_hooks.trafficTick  = trafficTick;
  g_hooks.ioAllOff     = ioAllOff;
  g_hooks.devIsOn      = devIsOnW;
  g_hooks.devOff       = devOffId;
  g_hooks.shellExec    = shellExecW;
  g_hooks.webIdleSec   = webIdleSec;
  g_hooks.ledIngresso  = ledSetIngresso;
  g_hooks.cpuTick      = cpuTickW;
  g_hooks.cpuApplyMode = cpuPmApplyMode;
  g_hooks.cpuStatus    = cpuPmStatusJson;
#if VOS_WITH_REC
  g_hooks.recFlush     = recFlushNow;
  g_hooks.recAccendi   = recAccendi;
#endif
#if VOS_WITH_BLE
  bleSetTettoPotenza(regionMaxDbm);            // potenza Bluetooth mai oltre la tabella del paese (decisione del 26/11/2026)
#endif
#if VOS_WITH_BLE_SERIALE
  bleShellSetLed(ledSetBleFinestra);           // finestra di abbinamento: LED blu che lampeggia
#endif
#if VOS_WITH_THREAD
  threadAppCollega(&kThreadOps);               // funzioni VesevOS della rete Thread (app con il permesso thread)
#endif
#if VOS_WITH_THREAD_INGRESSO
  btnIngressoCollega(thIngresso);              // azione "ingresso nella rete Thread" del tasto BOOT
#endif
#if VOS_WITH_MODO_THREAD
  btnModoCollega(thModoTasto);                 // azione "entra o esce dalla modalita Thread" del tasto BOOT (2 click sulla C6)
  g_hooks.wifiTenutaSpenta = threadModoClient; // modalita Thread client: la rete (net/) tiene spenta la radio Wi-Fi
#endif
  devPkgRegister();
}
