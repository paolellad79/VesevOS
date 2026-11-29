// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread.cpp
// STRATO 2 (core): politica della rete Thread. Regole in vos_thread.h; la pila sta in drivers/vos_drv_thread.
#include "vos_thread.h"
#include "vos_thread_int.h"

#if VOS_WITH_THREAD
#include <stdio.h>
#include <string.h>
#include "vos_lock.h"
#include "vos_config.h"
#include "vos_radio154.h"
#include "vos_i18n.h"
#include "vos_log.h"
#include "vos_audit.h"
#include "../drivers/vos_drv_heap.h"

#define THREAD_PROPRIETARIO   "thread"     // nome con cui la pila tiene la radio 802.15.4
#define THREAD_UDP_PROP_MAX   24           // come il Bluetooth (BLE_OWNER_MAX)
// RAM interna per avviare la pila. Misura sulla seriale della C6 (1.8.33a, 27/11/2026): accendere Thread toglie
// circa 14 KB di RAM libera e circa 10 KB al blocco libero piu grande. Dopo l'accensione il blocco piu grande deve
// restare di almeno 30 KB (regola di architettura sotto carico): sotto, una connessione HTTPS non si apre piu e la
// pagina diventa irraggiungibile. Quindi: RAM libera almeno 45 KB E blocco piu grande almeno 45 KB (30 + 14 + margine).
// I valori sono PER SCHEDA (boards/vos_board.h, VOS_THREAD_RAM_MINIMA e VOS_THREAD_BLOCCO_MINIMO): la H2 non ha la pagina.
#define THREAD_RAM_MINIMA     ((uint32_t)VOS_THREAD_RAM_MINIMA)
#define THREAD_BLOCCO_MINIMO  ((uint32_t)VOS_THREAD_BLOCCO_MINIMO)

static VosMutex g_mx;
static bool     g_acceso = false;
static char     g_udpProprietario[THREAD_UDP_PROP_MAX + 1] = "";

void threadInit() { g_mx.init(); }

VosMutex& threadBlocco() { return g_mx; }
bool threadAccesoDentro() { return g_acceso; }

// ---- aiuti ----

static int cifra(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

// Testo esadecimale -> byte. false: lunghezza dispari, caratteri non validi o troppo lungo.
static bool daEsadecimale(const char* hex, uint8_t* out, size_t cap, size_t& n) {
  n = 0;
  size_t lunghezza = hex ? strlen(hex) : 0;
  if (lunghezza == 0 || (lunghezza % 2) != 0 || lunghezza / 2 > cap) return false;
  for (size_t i = 0; i < lunghezza; i += 2) {
    int alto = cifra(hex[i]);
    int basso = cifra(hex[i + 1]);
    if (alto < 0 || basso < 0) return false;
    out[n++] = (uint8_t)((alto << 4) | basso);
  }
  return true;
}

static void inEsadecimale(const uint8_t* dati, size_t n, char* hex) {
  static const char kCifre[] = "0123456789abcdef";
  for (size_t i = 0; i < n; i++) {
    hex[i * 2] = kCifre[dati[i] >> 4];
    hex[i * 2 + 1] = kCifre[dati[i] & 0x0f];
  }
  hex[n * 2] = 0;
}

// Canali ammessi nel paese: bit 11..radio154CanaleMassimo().
static uint32_t mascheraCanali() {
  uint32_t m = 0;
  for (int c = RADIO154_CANALE_MIN; c <= radio154CanaleMassimo(); c++) m |= (1u << c);
  return m;
}

static bool canaleAmmesso(int canale, ErrBuf& err) {
  if (canale >= RADIO154_CANALE_MIN && canale <= radio154CanaleMassimo()) return true;
  if (canale < 0) err = tr("Dataset Thread non valido o senza canale");
  else err.setf(tr("Canale Thread non ammesso: da 11 a %d nel paese scelto"), radio154CanaleMassimo());
  return false;
}

// Spegne la pila e libera la radio (blocco gia preso).
static void spegniDentro(const char* motivo, const char* chi) {
  if (!g_acceso) return;
  drvThreadFerma();
  radio154Libera(THREAD_PROPRIETARIO);
  g_acceso = false;
  g_udpProprietario[0] = 0;
  vlog("THREAD: spento (%s)", motivo);
  auditEvent(AUD_INFO, "thread", trf("Rete Thread spenta (%s)", chi).c_str());
}

// ---- accensione e spegnimento ----

bool threadCanaleAmmesso(int canale, ErrBuf& err) { return canaleAmmesso(canale, err); }
uint32_t threadMascheraCanali() { return mascheraCanali(); }
void threadSpegniDentro(const char* motivo, const char* chi) { spegniDentro(motivo, chi); }

bool threadAccendi(const char* chi, ErrBuf& err) {
  VosLock lk(g_mx);
  return threadAccendiDentro(chi, true, err);
}

// Blocco gia preso. collega = false (ingresso in una rete): la pila parte ma il protocollo Thread resta spento.
bool threadAccendiDentro(const char* chi, bool collega, ErrBuf& err) {
  if (g_acceso) {
    err = tr("Rete Thread gia accesa");
    return false;
  }
  if (cfgRadioNo(RB_THREAD, err)) return false;      // modo aereo o rfkill
  if (drvHeapFree() < THREAD_RAM_MINIMA || drvHeapMaxBlock() < THREAD_BLOCCO_MINIMO) {
    err = tr("Rete Thread: memoria insufficiente");
    return false;
  }
  if (!radio154Riserva(THREAD_PROPRIETARIO, err)) return false;

  // Prima la pila, poi potenza, canali e router; solo alla fine il collegamento alla rete (nessuna trasmissione prima dei limiti).
  bool ok = drvThreadAvvia();
  ok = ok && drvThreadPotenza((int8_t)radio154PotenzaMassima());
  ok = ok && drvThreadCanaliAmmessi(mascheraCanali());
  ok = ok && drvThreadRouter(cfg.threadRouter);
  if (!ok) {
    drvThreadFerma();
    radio154Libera(THREAD_PROPRIETARIO);
    err = tr("Rete Thread: accensione non riuscita");
    vlog("THREAD: accensione non riuscita");
    return false;
  }
  g_acceso = true;
  vlog("THREAD: acceso (%d dBm, canali 11-%d)", radio154PotenzaMassima(), radio154CanaleMassimo());
  auditEvent(AUD_INFO, "thread", trf("Rete Thread accesa (%s)", chi ? chi : "").c_str());

  // Con un dataset gia salvato si collega subito, ma solo se il suo canale e ammesso nel paese di oggi.
  if (!collega) return true;
  int canale = drvThreadCanaleAttivo();
  if (canale < 0) return true;                                     // nessun dataset: resta acceso in attesa dell'Amministratore
  ErrBuf errCanale;
  if (!canaleAmmesso(canale, errCanale)) {
    vlog("THREAD: dataset salvato con il canale %d, non ammesso nel paese: non mi collego", canale);
    return true;
  }
  if (!drvThreadCollega()) vlog("THREAD: collegamento alla rete non riuscito");
  return true;
}

bool threadSpegni(const char* chi, ErrBuf& err) {
  (void)err;
  VosLock lk(g_mx);
  spegniDentro("richiesto", chi ? chi : "");
  return true;
}

void threadFerma() {
  VosLock lk(g_mx);
  spegniDentro("forzato", tr("modo aereo o sonno"));
}

bool threadAcceso() { return g_acceso; }

// ---- impostazioni dell'Amministratore ----

bool threadRouter(bool si, const char* chi, ErrBuf& err) {
  VosLock lk(g_mx);
  if (g_acceso && !drvThreadRouter(si)) {
    err = tr("Rete Thread: operazione non riuscita");
    return false;
  }
  if (cfg.threadRouter != si) {
    cfg.threadRouter = si;
    cfgSetOrigin(chi ? chi : "thread");
    cfgSave();
  }
  auditEvent(AUD_INFO, "thread", si ? tr("Rete Thread: puo fare da router") : tr("Rete Thread: non fa da router"));
  return true;
}

bool threadRouterScelto() { return cfg.threadRouter; }

bool threadDatasetImposta(const char* hex, const char* chi, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!g_acceso) {
    err = tr("Rete Thread spenta: accendila prima di impostare il dataset");
    return false;
  }
  if (threadIngressoInCorsoDentro()) {
    err = tr("Ingresso nella rete Thread in corso: riprova tra poco");
    return false;
  }
  uint8_t tlv[THREAD_DATASET_MAX];
  size_t n = 0;
  if (!daEsadecimale(hex, tlv, sizeof tlv, n)) {
    err.setf(tr("Dataset Thread: testo esadecimale da 2 a %d cifre"), THREAD_DATASET_MAX * 2);
    return false;
  }
  bool ok = canaleAmmesso(drvThreadDatasetCanale(tlv, n), err);
  if (ok) {
    drvThreadStacca();                                             // il dataset attivo si cambia a protocollo spento
    ok = drvThreadDatasetImposta(tlv, n);
    if (!ok) err = tr("Dataset Thread non valido");
  }
  memset(tlv, 0, sizeof tlv);                                      // il segreto non resta nella pila del task
  if (!ok) return false;

  vlog("THREAD: dataset cambiato");                                // mai il contenuto
  auditEvent(AUD_INFO, "thread", trf("Dataset Thread cambiato (%s)", chi ? chi : "").c_str());
  if (!drvThreadCollega()) vlog("THREAD: collegamento alla rete non riuscito");
  return true;
}

bool threadDatasetLeggi(char* hex, size_t cap, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!hex || cap < THREAD_DATASET_HEX) {
    err = tr("Rete Thread: operazione non riuscita");
    return false;
  }
  hex[0] = 0;
  if (!g_acceso) {
    err = tr("Rete Thread spenta: accendila prima di leggere il dataset");
    return false;
  }
  uint8_t tlv[THREAD_DATASET_MAX];
  size_t n = 0;
  bool ok = drvThreadDatasetLeggi(tlv, sizeof tlv, n);
  if (ok) inEsadecimale(tlv, n, hex);
  else err = tr("Rete Thread: nessun dataset salvato");
  memset(tlv, 0, sizeof tlv);
  return ok;
}

// ---- stato ----

ThreadRuolo threadRuolo() {
  VosLock lk(g_mx);
  return g_acceso ? drvThreadRuolo() : THREAD_RUOLO_SPENTO;
}

const char* threadRuoloNome(ThreadRuolo r) {
  switch (r) {
    case THREAD_RUOLO_STACCATO: return "staccato";
    case THREAD_RUOLO_FIGLIO:   return "figlio";
    case THREAD_RUOLO_ROUTER:   return "router";
    case THREAD_RUOLO_CAPO:     return "capo";
    default:                    return "spento";
  }
}

int threadIndirizzi(char (*ind)[THREAD_IND_TESTO], int max) {
  VosLock lk(g_mx);
  if (!g_acceso || !ind || max <= 0) return 0;
  return drvThreadIndirizzi(ind, max);
}

bool threadNomeRete(char* out, size_t cap) {
  VosLock lk(g_mx);
  if (out && cap) out[0] = 0;
  if (!g_acceso) return false;
  return drvThreadNomeRete(out, cap);
}

// ---- UDP (un programma alla volta) ----

static bool udpProprietario(const char* proprietario, ErrBuf& err) {
  if (!proprietario || !proprietario[0]) {
    err = tr("Rete Thread: solo un programma con il permesso puo usarla");
    return false;
  }
  if (!g_acceso) {
    err = tr("Rete Thread spenta");
    return false;
  }
  if (!g_udpProprietario[0]) {
    err = tr("Rete Thread: porta UDP non aperta");
    return false;
  }
  if (strcmp(g_udpProprietario, proprietario) != 0) {
    err.setf(tr("Porta UDP Thread gia in uso dal programma %s"), g_udpProprietario);
    return false;
  }
  return true;
}

bool threadUdpApri(const char* proprietario, int porta, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!proprietario || !proprietario[0] || strlen(proprietario) > THREAD_UDP_PROP_MAX) {
    err = tr("Rete Thread: solo un programma con il permesso puo usarla");
    return false;
  }
  if (!g_acceso) {
    err = tr("Rete Thread spenta");
    return false;
  }
  if (g_udpProprietario[0]) {
    if (strcmp(g_udpProprietario, proprietario) == 0) err = tr("Porta UDP Thread gia aperta");
    else err.setf(tr("Porta UDP Thread gia in uso dal programma %s"), g_udpProprietario);
    return false;
  }
  if (porta < 1 || porta > 65535) {
    err = tr("Porta UDP da 1 a 65535");
    return false;
  }
  if (!drvThreadUdpApri((uint16_t)porta)) {
    err = tr("Rete Thread: porta UDP non aperta (gia usata dalla rete?)");
    return false;
  }
  snprintf(g_udpProprietario, sizeof g_udpProprietario, "%s", proprietario);
  return true;
}

bool threadUdpChiudi(const char* proprietario, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!g_udpProprietario[0]) return true;                          // gia chiusa
  if (!udpProprietario(proprietario, err)) return false;
  drvThreadUdpChiudi();
  g_udpProprietario[0] = 0;
  return true;
}

bool threadUdpInvia(const char* proprietario, const char* indirizzo, int porta, const uint8_t* dati, size_t n, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!udpProprietario(proprietario, err)) return false;
  if (porta < 1 || porta > 65535) {
    err = tr("Porta UDP da 1 a 65535");
    return false;
  }
  if (!dati || n == 0 || n > THREAD_UDP_DATI_MAX) {
    err.setf(tr("Rete Thread: messaggio UDP da 1 a %d byte"), THREAD_UDP_DATI_MAX);
    return false;
  }
  if (!drvThreadUdpInvia(indirizzo, (uint16_t)porta, dati, n)) {
    err = tr("Rete Thread: invio non riuscito (indirizzo IPv6 non valido o rete non pronta)");
    return false;
  }
  return true;
}

bool threadUdpRicevi(const char* proprietario, ThreadUdpMsg& m) {
  VosLock lk(g_mx);
  ErrBuf err;
  if (!udpProprietario(proprietario, err)) return false;
  return drvThreadUdpRicevi(m);
}

void threadUdpRilascia(const char* proprietario) {
  VosLock lk(g_mx);
  if (!proprietario || !g_udpProprietario[0] || strcmp(g_udpProprietario, proprietario) != 0) return;
  drvThreadUdpChiudi();
  g_udpProprietario[0] = 0;
}
// ---- giro del loop ----

void threadTick() {
  threadModoTick();                        // modalita Thread: fuori dal blocco, usa le funzioni pubbliche
  VosLock lk(g_mx);
  threadIngressoTickDentro();
  threadFinestraTickDentro();
  threadReteTickDentro();
}

// Parti assenti su questa scheda: niente da fare.
#if !VOS_WITH_THREAD_INGRESSO
bool threadIngressoInCorsoDentro() { return false; }
void threadIngressoTickDentro() {}
#endif
#if !VOS_WITH_THREAD_FINESTRA
void threadFinestraTickDentro() {}
#endif
#if !VOS_WITH_THREAD_RETE && !VOS_WITH_THREAD_MAPPA
void threadReteTickDentro() {}
#endif
#endif
