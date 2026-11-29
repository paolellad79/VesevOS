// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_funzioni_thread.cpp: funzioni VesevOS della rete Thread (H2, C6). Politica: core/vos_thread.h, raggiunta con
// l'interfaccia di vos_funzioni_thread.h (regola di adiacenza degli strati).
//
// SOLO NELLE APP (.vab) con "thread" in use= e la funzionalita "thread" concessa (Sistema > Funzionalita):
//   thread_stato()                         -> "spento", "staccato", "figlio", "router", "capo"
//   thread_indirizzi()                     -> lista degli indirizzi IPv6 della scheda sulla rete Thread
//   thread_rete_nome()                     -> nome della rete salvata ("" se Thread e spento o non c'e una rete); non e segreto
//   thread_dispositivi()                   -> lista dei vicini, nel formato del controllo radar (sola lettura; solo con VOS_WITH_THREAD_RETE)
//   thread_udp_apri(porta)                 apre la porta UDP (una sola app alla volta)
//   thread_udp_invia(indirizzo, porta, testo)   manda un messaggio (da 1 a 256 byte)
//   thread_udp_ricevi()                    -> mappa {da, porta, dati} oppure nil se non e arrivato nulla
//   thread_udp_chiudi()                    chiude la porta (si chiude da sola quando l'app finisce)
//   thread_ponte_stato()                   -> mappa {acceso, instradamento, nat64, prefisso, prefisso_nat64} del ponte verso il Wi-Fi
// SOLO AMMINISTRATORE (app con who=admin, che solo l'Admin puo avviare), in piu:
//   thread_on(), thread_off(), thread_router(vero/falso), thread_dataset(hex) e thread_dataset() in lettura (SEGRETO: chiave di rete).
//   thread_rete_nuova(nome)                crea una rete nuova (chiave casuale, canale del paese) e la scheda ne diventa il capo (C6, H2)
//   thread_codice(nuovo)                   imposta il codice di ingresso dei 4 click; "" lo cancella (non si legge mai)
//   thread_finestra_apri(minuti, codice)   apre per 1-15 minuti l'ingresso nella rete a chi conosce il codice (che NON si salva)
//   thread_finestra_stato()                -> "chiusa", "in apertura" oppure "aperta, 540 s, entrati 1"
//   thread_ponte_on(), thread_ponte_off()  accende e spegne il ponte tra la rete Thread e il Wi-Fi di casa (solo C6; il ruolo non cambia)
//   thread_modo()                          -> mappa {rete, ponte, codice, attivo, provato} della modalita Thread (solo C6)
//   thread_modo_imposta(rete, codice, ponte)   salva i parametri della modalita Thread: ponte falso = client (app thread-client),
//                                          vero = ponte NAT64 (app thread-nat); sempre dispositivo; codice "" = resta quello salvato
//   thread_modo_entra()                    riavvia la scheda in modalita Thread (Thread acceso, pagina spenta)
//   thread_cerca_reti()                    "in corso" (avvia la ricerca delle reti Thread vicine, circa 5 s), poi alla chiamata
//                                          dopo la lista di mappe {nome, canale, pan, rssi, lqi, ingresso} (Thread acceso; C6 e H2)
// Le funzioni della modalita, della rete nuova e della finestra ci sono su tutte le schede Thread: dove mancano danno un errore
// chiaro (modalita sull'H2; rete nuova e finestra sulla C6, spente per lo spazio: thread_finestra_stato() dice "non presente").
// Gli script non hanno queste funzioni. Nessun oggetto con distruttore resta vivo quando si chiama be_raise (longjmp).
#include "vos_funzioni_int.h"
#include "vos_funzioni_thread.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if VOS_WITH_FUNZIONI
#include "../third_party/funzioni/src/funzioni.h"
#endif

#define THREAD_ERR_MAX  160               // messaggio d'errore della politica (gia tradotto)
#define THREAD_CHI_MAX   40                // "app <nome>" per il registro delle verifiche
#define THREAD_DATI_BUF  256               // buffer locale dei messaggi UDP: il limite vero e ops->udpDatiMax
#define THREAD_HEX_BUF   509               // buffer locale del dataset: il limite vero e ops->datasetHex
#define THREAD_IND_BUF   (8 * 40)          // buffer locale degli indirizzi: il limite vero e ops->indMax * ops->indTesto
#define THREAD_NOME_BUF  24                // nome della rete: al massimo 16 caratteri (OT_NETWORK_NAME_MAX_SIZE) piu lo zero
#define THREAD_VICINI_MAX 40               // vicini chiesti al massimo (come il tetto del controllo radar, RADAR_NODI_MAX)
#define THREAD_RETI_MAX   16               // reti vicine chieste al massimo (come THREAD_CERCA_MAX del driver)

static const ThreadAppOps* g_ops = nullptr;

// Le misure di core devono stare nei buffer locali: se non ci stanno, le funzioni non si registrano (errore di costruzione, non dell'utente).
void threadAppCollega(const ThreadAppOps* ops) {
  g_ops = nullptr;
  if (!ops || ops->indTesto == 0 || ops->indTesto > 64) return;
  if (ops->indMax * ops->indTesto > THREAD_IND_BUF) return;
  if (ops->udpDatiMax > THREAD_DATI_BUF || ops->datasetHex > THREAD_HEX_BUF) return;
  g_ops = ops;
}

const ThreadAppOps* threadAppOps() { return g_ops; }

#if VOS_WITH_FUNZIONI
// ---------- aiuti ----------
static void fallisci(bvm* vm, const char* err) { be_raise(vm, "thread_error", err); }

static const char* argTesto(bvm* vm, int i, const char* fn) {
  if (be_top(vm) < i || !be_isstring(vm, i)) {
    char m[64];
    snprintf(m, sizeof m, "%s: argomento %d: serve un testo", fn, i);
    be_raise(vm, "type_error", m);
  }
  return be_tostring(vm, i);
}

static int argPorta(bvm* vm, int i, const char* fn) {
  if (be_top(vm) < i || !be_isint(vm, i)) {
    char m[64];
    snprintf(m, sizeof m, "%s: argomento %d: serve la porta (numero intero)", fn, i);
    be_raise(vm, "type_error", m);
  }
  return (int)be_toint(vm, i);
}

// Chi comanda, per il registro: "app <nome>", "script <nome>" oppure "shell" (codice al volo con vsh, senza nome).
static void chiSono(char* chi, size_t cap) {
  if (!g_name[0]) snprintf(chi, cap, "shell");
  else snprintf(chi, cap, "%s %s", g_app ? "app" : "script", g_name);
}

// ---------- con il permesso "thread" ----------
static int bfThreadStato(bvm* vm) {
  be_pushstring(vm, g_ops->ruolo());
  be_return(vm);
}

static int bfThreadIndirizzi(bvm* vm) {
  char testi[THREAD_IND_BUF];
  int max = g_ops->indMax;
  if (max * g_ops->indTesto > (int)sizeof testi) max = (int)sizeof testi / g_ops->indTesto;
  int quanti = g_ops->indirizzi(testi, max);
  be_newlist(vm);
  for (int i = 0; i < quanti; i++) {
    be_pushstring(vm, testi + i * g_ops->indTesto);
    be_data_push(vm, -2);
    be_pop(vm, 1);
  }
  funzioniAvvolgi(vm, "list");
  be_return(vm);
}

static int bfThreadReteNome(bvm* vm) {
  char nome[THREAD_NOME_BUF];
  g_ops->nomeRete(nome, sizeof nome);                              // "" se non c'e
  be_pushstring(vm, nome);
  be_return(vm);
}

// thread_dispositivi() -> lista di mappe, nello stesso formato del controllo radar delle app (dev_set("id", lista)):
// nome, salti (0 = questa scheda, al centro; 1 = vicini diretti), padre ("" = questa scheda), qualita 0-3, rssi (solo se noto),
// router, capo (leader), ponte (offre una rotta esterna), vesevos. I router senza collegamento diretto (qualita 0) non sono
// vicini e non si elencano. vesevos vale falso finche non c'e la diagnostica di rete.
static int bfThreadDispositivi(bvm* vm) {
  ThreadAppVicino* v = (ThreadAppVicino*)malloc(sizeof(ThreadAppVicino) * THREAD_VICINI_MAX);
  int n = v ? g_ops->vicini(v, THREAD_VICINI_MAX) : -1;
  if (n < 0) {
    free(v);
    fallisci(vm, "thread_dispositivi: memoria insufficiente");
  }
  be_newlist(vm);
  for (int i = 0; i < n; i++) {
    if (!v[i].centro && v[i].router && v[i].qualita == 0) continue;
    be_newmap(vm);
    funzioniMettiTesto(vm, "nome", v[i].nome);
    funzioniMettiInt(vm, "salti", v[i].centro ? 0 : 1);
    funzioniMettiTesto(vm, "padre", "");
    funzioniMettiInt(vm, "qualita", v[i].qualita);
    if (v[i].rssi != THREAD_APP_RSSI_NO) funzioniMettiInt(vm, "rssi", v[i].rssi);
    funzioniMettiBool(vm, "router", v[i].router);
    funzioniMettiBool(vm, "capo", v[i].capo);
    funzioniMettiBool(vm, "ponte", v[i].ponte);
    funzioniMettiBool(vm, "vesevos", false);
    funzioniAvvolgi(vm, "map");
    be_data_push(vm, -2);
    be_pop(vm, 1);
  }
  free(v);
  funzioniAvvolgi(vm, "list");
  be_return(vm);
}

static int bfThreadUdpApri(bvm* vm) {
  int porta = argPorta(vm, 1, "thread_udp_apri");
  char err[THREAD_ERR_MAX];
  if (!g_ops->udpApri(g_name, porta, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

static int bfThreadUdpInvia(bvm* vm) {
  const char* indirizzo = argTesto(vm, 1, "thread_udp_invia");
  int porta = argPorta(vm, 2, "thread_udp_invia");
  const char* testo = argTesto(vm, 3, "thread_udp_invia");
  size_t n = (size_t)be_strlen(vm, 3);
  char err[THREAD_ERR_MAX];
  if (!g_ops->udpInvia(g_name, indirizzo, porta, (const uint8_t*)testo, n, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

static int bfThreadUdpRicevi(bvm* vm) {
  char da[64];
  uint8_t dati[THREAD_DATI_BUF];
  int porta = 0;
  size_t n = 0;
  if (!g_ops->udpRicevi(g_name, da, sizeof da, &porta, dati, sizeof dati, &n)) be_return_nil(vm);
  be_newmap(vm);
  funzioniMettiTesto(vm, "da", da);
  funzioniMettiInt(vm, "porta", porta);
  be_pushstring(vm, "dati");
  be_pushnstring(vm, (const char*)dati, n);                       // byte qualunque, lunghezza controllata
  be_data_insert(vm, -3);
  be_pop(vm, 2);
  funzioniAvvolgi(vm, "map");
  be_return(vm);
}

static int bfThreadUdpChiudi(bvm* vm) {
  char err[THREAD_ERR_MAX];
  if (!g_ops->udpChiudi(g_name, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

// ---------- solo Amministratore ----------
static int bfThreadOn(bvm* vm) {
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->accendi(chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

static int bfThreadOff(bvm* vm) {
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->spegni(chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

static int bfThreadRouter(bvm* vm) {
  bool si;
  if (be_top(vm) >= 1 && be_isbool(vm, 1)) si = be_tobool(vm, 1);
  else if (be_top(vm) >= 1 && be_isint(vm, 1)) si = be_toint(vm, 1) != 0;
  else { be_raise(vm, "type_error", "thread_router(vero/falso)"); return 0; }
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->router(si, chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

// thread_dataset(hex) imposta; thread_dataset() legge. Il testo del segreto non va mai nel registro.
static int bfThreadDataset(bvm* vm) {
  char err[THREAD_ERR_MAX];
  if (be_top(vm) >= 1) {
    const char* hex = argTesto(vm, 1, "thread_dataset");
    char chi[THREAD_CHI_MAX];
    chiSono(chi, sizeof chi);
    if (!g_ops->datasetImposta(hex, chi, err, sizeof err)) fallisci(vm, err);
    be_return_nil(vm);
  }
  char hex[THREAD_HEX_BUF];
  bool ok = g_ops->datasetLeggi(hex, sizeof hex, err, sizeof err);
  if (ok) be_pushstring(vm, hex);
  memset(hex, 0, sizeof hex);                                      // la copia nella pila del task non resta
  if (!ok) fallisci(vm, err);
  be_return(vm);
}

// thread_rete_nuova(nome): sostituisce la rete salvata. Il nome va nel registro, la chiave mai.
static int bfThreadReteNuova(bvm* vm) {
  if (!g_ops->reteNuova) fallisci(vm, "Rete Thread nuova non presente su questa scheda");
  const char* nome = argTesto(vm, 1, "thread_rete_nuova");
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->reteNuova(nome, chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

// thread_codice(nuovo): solo scrittura; il codice e un segreto e non torna mai indietro.
static int bfThreadCodice(bvm* vm) {
  const char* codice = argTesto(vm, 1, "thread_codice");
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->codiceImposta(codice, chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

// thread_finestra_apri(minuti, codice): il codice passa alla politica e non si salva; i limiti li controlla core.
static int bfThreadFinestraApri(bvm* vm) {
  if (!g_ops->finestraApri) fallisci(vm, "Finestra di ingresso Thread non presente su questa scheda");
  if (be_top(vm) < 1 || !be_isint(vm, 1)) {
    be_raise(vm, "type_error", "thread_finestra_apri: argomento 1: servono i minuti (numero intero)");
    return 0;
  }
  int minuti = (int)be_toint(vm, 1);
  const char* codice = argTesto(vm, 2, "thread_finestra_apri");
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->finestraApri(minuti, codice, chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

// thread_finestra_stato() -> "chiusa", "in apertura" oppure "aperta, 540 s, entrati 1".
static int bfThreadFinestraStato(bvm* vm) {
  int secondi = 0;
  uint32_t entrati = 0;
  int stato = g_ops->finestraStato ? g_ops->finestraStato(&secondi, &entrati) : -1;
  char testo[48];
  if (stato < 0) snprintf(testo, sizeof testo, "non presente su questa scheda");
  else if (stato == 2) snprintf(testo, sizeof testo, "aperta, %d s, entrati %lu", secondi, (unsigned long)entrati);
  else if (stato == 1) snprintf(testo, sizeof testo, "in apertura");
  else snprintf(testo, sizeof testo, "chiusa");
  be_pushstring(vm, testo);
  be_return(vm);
}

// ---------- ponte verso il Wi-Fi di casa ----------
// thread_ponte_stato() -> mappa; errore sulle schede senza ponte.
static int bfThreadPonteStato(bvm* vm) {
  ThreadAppPonte p;
  memset(&p, 0, sizeof p);
  char err[THREAD_ERR_MAX];
  if (!g_ops->ponteStato(&p, err, sizeof err)) fallisci(vm, err);
  be_newmap(vm);
  funzioniMettiBool(vm, "acceso", p.acceso);
  funzioniMettiBool(vm, "instradamento", p.instradamento);
  funzioniMettiBool(vm, "nat64", p.nat64);
  funzioniMettiTesto(vm, "prefisso", p.prefisso);
  funzioniMettiTesto(vm, "prefisso_nat64", p.prefissoNat64);
  funzioniAvvolgi(vm, "map");
  be_return(vm);
}

static int bfThreadPonteOn(bvm* vm) {
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->ponteAccendi(chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

static int bfThreadPonteOff(bvm* vm) {
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->ponteSpegni(chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

// ---------- modalita Thread client e ponte (solo C6) ----------
// thread_modo() -> mappa {rete, ponte, codice, attivo, provato}; il codice non esce mai (solo vero/falso).
static void modoPresente(bvm* vm) {
  if (!g_ops->modoLeggi) fallisci(vm, "Modalita Thread non presente su questa scheda");
}

static int bfThreadModo(bvm* vm) {
  modoPresente(vm);
  ThreadAppModo m;
  memset(&m, 0, sizeof m);
  g_ops->modoLeggi(&m);
  be_newmap(vm);
  funzioniMettiTesto(vm, "rete", m.rete);
  funzioniMettiBool(vm, "ponte", m.ponte);
  funzioniMettiBool(vm, "codice", m.codice);
  funzioniMettiBool(vm, "attivo", m.attivo);
  funzioniMettiBool(vm, "provato", m.provato);
  funzioniAvvolgi(vm, "map");
  be_return(vm);
}

static bool argSiNo(bvm* vm, int i) {
  if (be_top(vm) >= i && be_isbool(vm, i)) return be_tobool(vm, i);
  if (be_top(vm) >= i && be_isint(vm, i)) return be_toint(vm, i) != 0;
  be_raise(vm, "type_error", "thread_modo_imposta(rete, codice, ponte): ponte vero/falso");
  return false;
}

// thread_modo_imposta(rete, codice, ponte): primo OK. codice "" = resta quello salvato. Il ruolo e sempre dispositivo.
static int bfThreadModoImposta(bvm* vm) {
  modoPresente(vm);
  const char* rete = argTesto(vm, 1, "thread_modo_imposta");
  const char* codice = argTesto(vm, 2, "thread_modo_imposta");
  bool ponte = argSiNo(vm, 3);
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->modoImposta(rete, codice, ponte, chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

// thread_modo_entra(): secondo OK, la scheda si riavvia in modalita Thread.
static int bfThreadModoEntra(bvm* vm) {
  modoPresente(vm);
  char chi[THREAD_CHI_MAX];
  char err[THREAD_ERR_MAX];
  chiSono(chi, sizeof chi);
  if (!g_ops->modoCambia(true, chi, err, sizeof err)) fallisci(vm, err);
  be_return_nil(vm);
}

// ---------- ricerca delle reti vicine (C6, H2) ----------
// thread_cerca_reti() NON aspetta (cosi va anche con "vsh <codice>", che ha un tetto di 3 s; la ricerca dura circa 5 s):
//   - ricerca in corso                          -> "in corso"
//   - ricerca finita e non ancora letta         -> lista di mappe {nome, canale, pan, rssi, lqi, ingresso} (letta: la prossima chiamata
//                                                  avvia una ricerca nuova)
//   - altrimenti avvia una ricerca nuova         -> "in corso"
// Dalla shell:  vsh print(thread_cerca_reti())   poi, dopo 6 secondi, lo stesso comando stampa l'elenco.
// La propria rete non compare (non risponde alla ricerca).
static bool g_cercaDaLeggere = false;      // una ricerca avviata da qui non ha ancora consegnato il risultato

static int bfThreadCercaReti(bvm* vm) {
  int stato = g_ops->cercaEsito(nullptr, 0);                       // -1 in corso, -2 fallita, >= 0 finita
  if (stato == -1) {
    be_pushstring(vm, "in corso");
    be_return(vm);
  }
  if (!g_cercaDaLeggere) {
    char chi[THREAD_CHI_MAX];
    char err[THREAD_ERR_MAX];
    chiSono(chi, sizeof chi);
    if (!g_ops->cercaAvvia(chi, err, sizeof err)) fallisci(vm, err);
    g_cercaDaLeggere = true;
    be_pushstring(vm, "in corso");
    be_return(vm);
  }
  g_cercaDaLeggere = false;
  ThreadAppRete* r = (ThreadAppRete*)malloc(sizeof(ThreadAppRete) * THREAD_RETI_MAX);
  int n = r ? g_ops->cercaEsito(r, THREAD_RETI_MAX) : -3;
  if (n < 0) {
    free(r);
    fallisci(vm, n == -3 ? "thread_cerca_reti: memoria insufficiente" : "thread_cerca_reti: ricerca interrotta (Thread spento?)");
  }
  be_newlist(vm);
  for (int i = 0; i < n; i++) {
    char pan[8];
    snprintf(pan, sizeof pan, "0x%04x", (unsigned)r[i].pan);
    be_newmap(vm);
    funzioniMettiTesto(vm, "nome", r[i].nome);
    funzioniMettiInt(vm, "canale", r[i].canale);
    funzioniMettiTesto(vm, "pan", pan);
    funzioniMettiInt(vm, "rssi", r[i].rssi);
    funzioniMettiInt(vm, "lqi", r[i].lqi);
    funzioniMettiBool(vm, "ingresso", r[i].ingresso);
    funzioniAvvolgi(vm, "map");
    be_data_push(vm, -2);
    be_pop(vm, 1);
  }
  free(r);
  funzioniAvvolgi(vm, "list");
  be_return(vm);
}

// ---------- registrazione e fine del programma ----------
// app = app con "thread" in use= (e funzionalita concessa) oppure script dell'Amministratore; admin = app con who=admin
// o script dell'Amministratore. Gli script degli altri utenti non ricevono nulla.
void funzioniRegistraThread(bvm* vm, bool app, bool admin) {
  if (!g_ops || !app) return;
  be_regfunc(vm, "thread_stato", bfThreadStato);
  be_regfunc(vm, "thread_indirizzi", bfThreadIndirizzi);
  be_regfunc(vm, "thread_rete_nome", bfThreadReteNome);
  if (g_ops->vicini) be_regfunc(vm, "thread_dispositivi", bfThreadDispositivi);
  be_regfunc(vm, "thread_udp_apri", bfThreadUdpApri);
  be_regfunc(vm, "thread_udp_invia", bfThreadUdpInvia);
  be_regfunc(vm, "thread_udp_ricevi", bfThreadUdpRicevi);
  be_regfunc(vm, "thread_udp_chiudi", bfThreadUdpChiudi);
  if (g_ops->ponteStato) be_regfunc(vm, "thread_ponte_stato", bfThreadPonteStato);
  if (!admin) return;
  be_regfunc(vm, "thread_on", bfThreadOn);
  be_regfunc(vm, "thread_off", bfThreadOff);
  be_regfunc(vm, "thread_router", bfThreadRouter);
  be_regfunc(vm, "thread_dataset", bfThreadDataset);
  be_regfunc(vm, "thread_rete_nuova", bfThreadReteNuova);        // sempre presenti: senza la primitiva (C6) danno un errore chiaro
  if (g_ops->codiceImposta) be_regfunc(vm, "thread_codice", bfThreadCodice);
  be_regfunc(vm, "thread_finestra_apri", bfThreadFinestraApri);
  be_regfunc(vm, "thread_finestra_stato", bfThreadFinestraStato);
  if (g_ops->ponteAccendi) be_regfunc(vm, "thread_ponte_on", bfThreadPonteOn);
  if (g_ops->ponteSpegni) be_regfunc(vm, "thread_ponte_off", bfThreadPonteOff);
  be_regfunc(vm, "thread_modo", bfThreadModo);               // sempre presenti: senza modalita (H2) danno un errore chiaro
  be_regfunc(vm, "thread_modo_imposta", bfThreadModoImposta);
  be_regfunc(vm, "thread_modo_entra", bfThreadModoEntra);
  if (g_ops->cercaAvvia) be_regfunc(vm, "thread_cerca_reti", bfThreadCercaReti);
}

void funzioniThreadTerminato(const char* appName) {
  if (g_ops) g_ops->udpRilascia(appName);
}
#endif
