// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_modo.cpp
// STRATO 2 (core): MODALITA THREAD CLIENT e PONTE (regole in vos_thread.h, sezione MODALITA THREAD). Usa solo le primitive gia
// presenti: accensione, ingresso con il codice (joiner) e, nella modalita ponte, il ponte. La modalita client e la stessa senza ponte. Lo stato (modalita scelta, ingresso gia riuscito) sta nella NVS, spazio "vos":
// non e un'impostazione, quindi non va nella configurazione ne nei backup. Testi corti: sulla C6 la flash e quasi piena.
#include "vos_thread.h"

#if VOS_WITH_MODO_THREAD
#include <stdio.h>
#include <string.h>
#include "vos_thread_int.h"
#include "vos_thread_codice.h"
#include "vos_config.h"
#include "vos_hooks.h"
#include "vos_i18n.h"
#include "vos_log.h"
#include "vos_audit.h"
#include "vos_wd.h"
#include "../drivers/vos_drv_nvs.h"
#include "../drivers/vos_drv_boot.h"
#include "../drivers/vos_drv_time.h"

#define MODO_NVS          "vos"
#define MODO_CHIAVE       "tmodo"          // 1 = modalita Thread, 0 = modo normale
#define PROVATO_CHIAVE    "tprovato"       // 1 = la scheda e gia entrata nella rete con i parametri salvati
#define MODO_CHI          "modalita Thread"
#define RIPROVA_MS        10000u           // ingresso o ponte rifiutati (Wi-Fi non ancora collegato...): si riprova ogni 10 s
#define MODO_ERRORE_MAX   64

enum ModoFase : uint8_t { FASE_SPENTA = 0, FASE_AVVIO, FASE_ATTESA, FASE_DENTRO };

static bool     g_attivo = false;          // la scheda e partita in modalita Thread
static bool     g_provato = false;
static ModoFase g_fase = FASE_SPENTA;
static uint32_t g_inizio = 0;
static uint32_t g_ingressoProva = 0;       // ultimo tentativo di ingresso (0 = nessuno)
static uint32_t g_ponteProva = 0;
static bool     g_avvisato = false;        // ponte rifiutato o rete non raggiunta: una sola riga nel registro
static char     g_errore[MODO_ERRORE_MAX] = "";   // ultimo errore incontrato durante l'ingresso

static void salvaStato(bool modo, bool provato) {
  DrvNvs p;
  if (!p.begin(MODO_NVS, false)) return;
  p.putUChar(MODO_CHIAVE, modo ? 1 : 0);
  p.putUChar(PROVATO_CHIAVE, provato ? 1 : 0);
  g_provato = provato;
}

// true al massimo una volta ogni RIPROVA_MS (la prima volta subito).
static bool tocca(uint32_t& ultimo) {
  if (ultimo && (uint32_t)(drvMillis() - ultimo) < RIPROVA_MS) return false;
  ultimo = drvMillis() | 1;
  return true;
}

static bool parametriPronti(ErrBuf& err) {
  if (!cfg.setupDone) {
    err = tr("Modalita Thread: finisci prima la guida iniziale");
    return false;
  }
  if (cfg.radioBloccate & RB_THREAD) {
    err = tr("Modalita Thread: radio Thread bloccata (rfkill)");
    return false;
  }
  if (!threadNomeReteValido(cfg.threadModoRete.c_str())) {
    err = tr("Modalita Thread: parametri non salvati (nome della rete)");
    return false;
  }
  if (!threadCodiceImpostato()) {
    err = tr("Modalita Thread: codice di ingresso non impostato");
    return false;
  }
  return true;
}

// Avvio, dopo la lettura della configurazione e prima dei servizi: decide la modalita di questo avvio.
void threadModoAvvio() {
  bool modo = false;
  DrvNvs p;
  if (p.begin(MODO_NVS, true)) {
    modo = p.getUChar(MODO_CHIAVE, 0) == 1;
    g_provato = p.getUChar(PROVATO_CHIAVE, 0) == 1;
    p.end();
  }
  if (!modo) return;

  ErrBuf err;
  const char* perche = nullptr;
  if (drvResetWasCrash()) perche = "crash o watchdog (comando crash)";
  else if (!parametriPronti(err)) perche = err.c_str();
  if (perche) {
    salvaStato(false, g_provato);
    vlog("ATTENZIONE: MODO THREAD: riparto in modo normale: %s", perche);
    auditEvent(AUD_YELLOW, "thread", perche);
    return;
  }

  g_attivo = true;
  g_fase = FASE_AVVIO;
  g_hooks.webInit = nullptr;               // niente server HTTPS ne redirect HTTP: restano shell e, nel ponte, Wi-Fi, mDNS e ora
  g_hooks.webStart = nullptr;
  vlog("MODO THREAD: attivo (%s), rete \"%s\", pagina spenta", cfg.threadModoPonte ? "ponte" : "client", cfg.threadModoRete.c_str());
}

bool threadModoAttivo() { return g_attivo; }

// In modalita client la radio Wi-Fi resta spenta del tutto (decisione dell'utente del 28/11/2026): la radio resta a Thread.
// Le scelte di rfkill non cambiano; nel modo normale torna tutto come da configurazione.
bool threadModoClient() { return g_attivo && !cfg.threadModoPonte; }

void threadModoLeggi(ThreadModoInfo& m) {
  snprintf(m.rete, sizeof m.rete, "%s", cfg.threadModoRete.c_str());
  m.ponte = cfg.threadModoPonte;
  m.codice = threadCodiceImpostato();
  m.attivo = g_attivo;
  m.provato = g_provato;
}

// Primo OK: salva i parametri. Codice "" = resta quello salvato. Valgono dal prossimo avvio in modalita Thread.
bool threadModoImposta(const char* rete, const char* codice, bool ponte, const char* chi, ErrBuf& err) {
  if (!threadNomeReteValido(rete)) {
    err.setf(tr("Nome della rete Thread: da 1 a %d caratteri semplici (lettere senza accenti, cifre, segni), senza spazi ai lati"),
             THREAD_NOME_RETE_MAX);
    return false;
  }
  if (ponte && !VOS_WITH_THREAD_PONTE) {
    err = tr("Questa scheda non puo fare da ponte: servono il Wi-Fi e la rete Thread");
    return false;
  }
  bool codiceNuovo = codice && codice[0];
  if (codiceNuovo && !threadCodiceImposta(codice, chi, err)) return false;
  if (!threadCodiceImpostato()) {
    err = tr("Modalita Thread: codice di ingresso non impostato");
    return false;
  }
  bool cambiati = codiceNuovo || strcmp(rete, cfg.threadModoRete.c_str()) != 0 || ponte != cfg.threadModoPonte;
  cfg.threadModoRete = rete;
  cfg.threadModoPonte = ponte;
  cfgSetOrigin(chi ? chi : MODO_CHI);
  cfgSave();
  if (cambiati) salvaStato(g_attivo, false);   // parametri nuovi: il prossimo ingresso e di nuovo "la prima volta"
  auditEvent(AUD_INFO, "thread", trf("Modalita Thread: parametri salvati, rete %s (%s)", rete, chi ? chi : "").c_str());
  return true;
}

// Secondo OK, 2 click o shell: salva la modalita e riavvia (senza bloccare chi chiama: la pagina riceve la risposta).
bool threadModoCambia(bool thread, const char* chi, ErrBuf& err) {
  if (thread == g_attivo) {
    err = thread ? tr("La scheda e gia in modalita Thread") : tr("La scheda e gia in modo normale");
    return false;
  }
  if (thread && !parametriPronti(err)) return false;
  salvaStato(thread, g_provato);
  auditEvent(AUD_INFO, "thread", thread ? trf("Riavvio in modalita Thread (%s)", chi ? chi : "").c_str()
                                        : trf("Riavvio in modo normale (%s)", chi ? chi : "").c_str());
  sysRebootLater(thread ? "modo Thread" : "modo normale", 1000);
  return true;
}

// Prima volta dopo la configurazione: ingresso non riuscito entro il tetto = riga ATTENZIONE e riavvio in modo normale.
static void fallito(const char* motivo) {
  unsigned secondi = (unsigned)(VOS_THREAD_MODO_TETTO_MS / 1000u);
  vlog("ATTENZIONE: MODO THREAD: ingresso nella rete \"%s\" non riuscito entro %u s: %s. Riavvio in modo normale",
       cfg.threadModoRete.c_str(), secondi, motivo);
  auditEvent(AUD_YELLOW, "thread", trf("Modalita Thread: ingresso nella rete %s non riuscito (%s). Riavvio in modo normale",
                                       cfg.threadModoRete.c_str(), motivo).c_str());
  g_attivo = false;
  g_fase = FASE_SPENTA;
  salvaStato(false, false);
  sysReboot("modo Thread: ingresso fallito", 300);
}

static void segnaErrore(const char* testo) { snprintf(g_errore, sizeof g_errore, "%s", testo); }

// Accende Thread e, se la rete salvata non e quella scelta, chiede l'ingresso con il codice. Al massimo un tentativo ogni 10 s.
// Rete salvata con lo stesso nome: l'accensione si collega da sola. Se pero la scheda non e mai entrata con questi parametri
// (g_provato falso) e dopo MODO_SALVATA_MS non e collegata, la rete salvata puo essere una vecchia rete con lo stesso nome:
// si ripiega sul codice di ingresso (riuscito = il dataset nuovo sostituisce quello vecchio).
#define MODO_SALVATA_MS 20000u
static void avvia() {
  if (threadIngressoInCorso() || !tocca(g_ingressoProva)) return;
  ErrBuf err;
  if (!threadAcceso() && !threadAccendi(MODO_CHI, err)) {
    segnaErrore(err.c_str());
    return;
  }
  char nome[THREAD_NOME_RETE_MAX + 1];
  threadNomeRete(nome, sizeof nome);
  if (strcmp(nome, cfg.threadModoRete.c_str()) == 0) {
    if (g_provato || (uint32_t)(drvMillis() - g_inizio) < MODO_SALVATA_MS) return;
    vlog("MODO THREAD: rete salvata \"%s\" non raggiunta, provo il codice di ingresso", nome);
  }
  if (!threadIngressoAvvia(MODO_CHI, err)) segnaErrore(err.c_str());
}

static void accendiPonte() {
#if VOS_WITH_THREAD_PONTE
  ThreadPonteInfo info;
  if (!cfg.threadModoPonte || threadPonteStato(info) || !tocca(g_ponteProva)) return;
  ErrBuf err;
  if (threadPonteAccendi(MODO_CHI, err) || g_avvisato) return;   // acceso: lo scrive il ponte nel registro
  vlog("MODO THREAD: ponte non acceso (%s), riprovo", err.c_str());
  g_avvisato = true;
#endif
}

// Ingresso in attesa: collegata alla rete giusta = dentro; rete con un altro nome = errore; ingresso finito male = si riprova.
static void attendi() {
  static uint32_t ultimoGiro = 0;
  if ((uint32_t)(drvMillis() - ultimoGiro) < 1000u) return;       // un controllo al secondo basta
  ultimoGiro = drvMillis();
  if (threadIngressoInCorso()) {
    if ((uint32_t)(drvMillis() - g_inizio) < VOS_THREAD_MODO_TETTO_MS || g_provato) return;
  } else {
    ThreadRuolo ruolo = threadRuolo();
    bool collegata = ruolo == THREAD_RUOLO_FIGLIO || ruolo == THREAD_RUOLO_ROUTER || ruolo == THREAD_RUOLO_CAPO;
    char nome[THREAD_NOME_RETE_MAX + 1];
    threadNomeRete(nome, sizeof nome);
    if (collegata && strcmp(nome, cfg.threadModoRete.c_str()) == 0) {
      g_fase = FASE_DENTRO;
      g_avvisato = false;
      if (!g_provato) salvaStato(true, true);
      vlog("MODO THREAD: nella rete \"%s\"", nome);
      return;
    }
    if (threadIngressoMotivo()[0]) segnaErrore(threadIngressoMotivo());
    else if (collegata) snprintf(g_errore, sizeof g_errore, "scheda nella rete \"%s\"", nome);
  }

  if ((uint32_t)(drvMillis() - g_inizio) >= VOS_THREAD_MODO_TETTO_MS) {
    if (!g_provato) {
      fallito(g_errore[0] ? g_errore : "rete non raggiunta");
      return;
    }
    if (!g_avvisato) vlog("MODO THREAD: rete non ancora raggiunta (%s), riprovo", g_errore);
    g_avvisato = true;
  }
  avvia();                                                    // ingresso finito male, altra rete o Thread spento: nuovo tentativo
}

void threadModoTick() {
  if (!g_attivo) return;
  if (g_fase == FASE_AVVIO) {
    g_inizio = drvMillis();
    g_fase = FASE_ATTESA;
    ErrBuf err;
    if (cfg.threadRouter) threadRouter(false, MODO_CHI, err);   // in modalita ponte la scheda entra sempre come dispositivo
    avvia();
  } else if (g_fase == FASE_ATTESA) {
    attendi();
  } else if (g_fase == FASE_DENTRO) {
    accendiPonte();
  }
}
#endif
