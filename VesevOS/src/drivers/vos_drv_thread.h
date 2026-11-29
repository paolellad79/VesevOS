// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_thread.h
// STRATO 1 (Driver): l'unico file che conosce la pila OpenThread di ESP-IDF 5.5.5 (esp_openthread*.h, openthread/*.h).
// Offre solo PRIMITIVE della rete Thread (dispositivo completo FTD, radio 802.15.4 nativa): avvio e arresto della pila, potenza,
// canali ammessi, router si/no, dataset attivo, ruolo, indirizzi IPv6, un socket UDP con una coda corta.
// NON conosce il paese, i limiti di legge, i programmi, i ruoli o il modo aereo: li controlla chi lo usa (core/vos_thread).
// Spenta di fabbrica: niente parte all'avvio. Esiste solo con VOS_WITH_THREAD = 1 (H2 e C6).
//
// AVVIO in due tempi: drvThreadAvvia fa partire la pila (task "ot_main", 10 KB, CONFIG_OPENTHREAD_TASK_SIZE) SENZA collegarsi alla rete;
// chi chiama mette potenza e canali e solo dopo chiama drvThreadCollega (interfaccia IPv6 su e protocollo Thread acceso).
// DATASET: uno solo, quello attivo, salvato da OpenThread nella propria memoria (NVS, spazio "openthread"). E un SEGRETO (contiene la
// chiave di rete): questo file non lo scrive mai nei registri. Si legge e si imposta solo a pila avviata.
// UDP: un socket alla volta. I messaggi arrivano nel task di OpenThread: si copiano (lunghezza controllata) in una coda di THREAD_UDP_CODA
// posti; se e piena si scartano e si contano. I dati oltre THREAD_UDP_DATI_MAX byte si scartano (contati come persi).
// CONCORRENZA: le funzioni di comando vanno chiamate da un solo task alla volta (lo garantisce il blocco di core/vos_thread);
// dentro prendono il blocco di OpenThread (esp_openthread_lock) per al massimo THREAD_BLOCCO_MS.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "../boards/vos_packages.h"

#if VOS_WITH_THREAD
#define THREAD_DATASET_MAX   254           // OT_OPERATIONAL_DATASET_MAX_LENGTH (openthread/dataset.h)
#define THREAD_IND_TESTO     40            // OT_IP6_ADDRESS_STRING_SIZE (openthread/ip6.h), zero finale compreso
#define THREAD_IND_MAX       8             // indirizzi IPv6 restituiti al massimo (come CONFIG_LWIP_IPV6_NUM_ADDRESSES)
#define THREAD_UDP_DATI_MAX  256           // byte di dati di un messaggio UDP in coda
#define THREAD_UDP_CODA      4             // messaggi ricevuti in attesa di essere letti
#define THREAD_BLOCCO_MS     2000          // attesa massima del blocco di OpenThread
#define THREAD_NOME_RETE_MAX 16            // OT_NETWORK_NAME_MAX_SIZE (openthread/dataset.h), senza lo zero finale

enum ThreadRuolo : uint8_t {
  THREAD_RUOLO_SPENTO = 0,                 // pila ferma o protocollo Thread spento
  THREAD_RUOLO_STACCATO,                   // cerca la rete
  THREAD_RUOLO_FIGLIO,
  THREAD_RUOLO_ROUTER,
  THREAD_RUOLO_CAPO                        // leader della rete
};

struct ThreadUdpMsg {
  char     da[THREAD_IND_TESTO];           // indirizzo IPv6 di chi ha mandato, in testo
  uint16_t porta;                          // porta di chi ha mandato
  uint16_t n;                              // byte validi in dati
  uint8_t  dati[THREAD_UDP_DATI_MAX];
};

bool        drvThreadAvvia();              // false: la pila non parte (gia avviata, memoria, eventi)
void        drvThreadFerma();              // stacca dalla rete, chiude il socket UDP e ferma la pila
bool        drvThreadAvviata();
bool        drvThreadPotenza(int8_t dbm);                        // pila avviata; i limiti del paese li mette chi chiama
bool        drvThreadCanaliAmmessi(uint32_t maschera);           // bit N = canale N (11-26)
bool        drvThreadRouter(bool si);                            // puo fare da router (FTD)
bool        drvThreadCollega();            // interfaccia su + protocollo Thread acceso (serve un dataset attivo)
void        drvThreadStacca();             // protocollo Thread spento, la pila resta avviata
int         drvThreadDatasetCanale(const uint8_t* tlv, size_t n);   // canale scritto nel dataset; -1 se il dataset non e valido o non ha il canale
int         drvThreadCanaleAttivo();       // canale del dataset attivo; -1 se non c'e
bool        drvThreadDatasetImposta(const uint8_t* tlv, size_t n);  // pila avviata e protocollo spento
bool        drvThreadDatasetLeggi(uint8_t* buf, size_t cap, size_t& n);
ThreadRuolo drvThreadRuolo();
int         drvThreadIndirizzi(char (*ind)[THREAD_IND_TESTO], int max);   // quanti ne ha scritti
// Nome della rete salvata (dataset attivo), letto con otThreadGetNetworkName: NON e segreto e non copia la chiave.
// false (out = "") se la pila e ferma o non c'e una rete salvata. cap >= THREAD_NOME_RETE_MAX + 1.
bool        drvThreadNomeRete(char* out, size_t cap);
bool        drvThreadUdpApri(uint16_t porta);
void        drvThreadUdpChiudi();
bool        drvThreadUdpInvia(const char* indirizzo, uint16_t porta, const uint8_t* dati, size_t n);
bool        drvThreadUdpRicevi(ThreadUdpMsg& m);                 // false: coda vuota
uint32_t    drvThreadUdpPerse();

// ---- INGRESSO in una rete (standard Thread: "joiner"), file vos_drv_thread_ingresso.cpp ----
// La scheda cerca una rete con la finestra di ingresso aperta e si presenta con il CODICE DI INGRESSO (segreto: mai nei registri).
// Serve la pila avviata e il protocollo Thread SPENTO (lo dice otJoinerStart in openthread/joiner.h); IPv6 lo accende questo file.
// L'esito arriva nel task di OpenThread e si legge con drvThreadIngressoEsito. Riuscito = il dataset della rete e gia salvato
// come dataset attivo: chi chiama controlla il canale e poi chiama drvThreadCollega.
#if VOS_WITH_THREAD_INGRESSO
enum ThreadIngressoEsito : uint8_t {
  THREAD_INGRESSO_NIENTE = 0,
  THREAD_INGRESSO_IN_CORSO,
  THREAD_INGRESSO_RIUSCITO,
  THREAD_INGRESSO_FALLITO
};
// codice: gia controllato da chi chiama. prodotto, modello, versione: dati del dispositivo mandati alla rete (al massimo 32, 32, 16 caratteri)
bool                drvThreadIngressoAvvia(const char* codice, const char* prodotto, const char* modello, const char* versione);
void                drvThreadIngressoFerma();                 // interrompe un tentativo in corso (nessun esito)
ThreadIngressoEsito drvThreadIngressoEsito(int* erroreOt);    // erroreOt: codice otError dell'esito (0 = nessuno); puo essere nullptr
#endif

// ---- FINESTRA di ingresso lato rete (standard Thread: "commissioner"), C6 e H2, file vos_drv_thread_ingresso.cpp ----
// La scheda, gia collegata a una rete, chiede di fare da commissario (petizione); quando e attiva accetta un dispositivo
// qualsiasi che conosce il codice di ingresso, per un tempo dato (la voce scade da sola in OpenThread).
#if VOS_WITH_THREAD_FINESTRA
enum ThreadFinestraStato : uint8_t {
  THREAD_FINESTRA_SPENTA = 0,
  THREAD_FINESTRA_RICHIESTA,               // petizione in corso
  THREAD_FINESTRA_ATTIVA
};
bool                drvThreadFinestraAvvia();                                   // scheda collegata a una rete
bool                drvThreadFinestraAggiungi(const char* codice, uint32_t secondi);   // finestra attiva; qualsiasi dispositivo
void                drvThreadFinestraFerma();
ThreadFinestraStato drvThreadFinestraStato();
uint32_t            drvThreadFinestraEntrati();               // dispositivi entrati dall'ultimo avvio della finestra
#endif

// ---- RETE NUOVA (VOS_WITH_THREAD_RETE_NUOVA, C6 e H2), file vos_drv_thread_nuova.cpp ----
// OpenThread genera un dataset nuovo con valori casuali (otDatasetCreateNewNetwork, openthread/dataset_ftd.h): chiave di rete,
// PSKc, PAN ID, PAN esteso, prefisso mesh-local e un canale tra quelli supportati (qui: i canali ammessi, drvThreadCanaliAmmessi).
// Il nome della rete lo sceglie chi chiama. Il dataset diventa quello attivo (otDatasetSetActive), salvato solo nella memoria di
// OpenThread: e un SEGRETO, non esce mai da questo file. Serve la pila avviata e il protocollo Thread SPENTO (drvThreadStacca).
#if VOS_WITH_THREAD_RETE_NUOVA
// nome: gia controllato da chi chiama (1..THREAD_NOME_RETE_MAX caratteri). canaliAmmessi: bit N = canale N. canale: il canale scelto.
// false = valori casuali non generati, canale fuori da canaliAmmessi o dataset non salvato: il dataset attivo di prima resta.
bool drvThreadReteNuova(const char* nome, uint32_t canaliAmmessi, int* canale);
#endif

// ---- PRIMITIVE della rete Thread per le app (VOS_WITH_THREAD_RETE, C6 e H2), file vos_drv_thread_rete.cpp ----
// Elenco dei vicini (figli di questa scheda e router della rete), ping e voci di ingresso in attesa. Solo lettura della pila,
// tranne il ping (3 richieste ICMPv6 all'indirizzo RLOC del dispositivo) e la rimozione di una voce di ingresso.
#if VOS_WITH_THREAD_RETE
#define THREAD_DISP_MAX   40               // figli + router restituiti al massimo (i router di una rete Thread sono al massimo 32)
#define THREAD_RSSI_NULLO 127              // RSSI non noto (router)

enum ThreadDispTipo : uint8_t { THREAD_DISP_FIGLIO = 0, THREAD_DISP_ROUTER };

struct ThreadDispositivo {
  uint8_t  ext[8];                         // indirizzo esteso (IEEE 802.15.4)
  uint16_t rloc16;
  uint8_t  tipo;                           // ThreadDispTipo
  uint8_t  qualita;                        // 0-3 in entrata (0 = nessun collegamento diretto)
  int8_t   rssi;                           // media in dBm (figli); THREAD_RSSI_NULLO se non noto
  uint8_t  costo;                          // costo del percorso verso il router (router); 0 per i figli
  uint32_t eta;                            // secondi da quando non si sente
  bool     capo;                           // e il capo della rete (router con l'id di otThreadGetLeaderRouterId)
  bool     ponte;                          // offre una rotta esterna nei dati di rete (otNetDataGetNextRoute): e un ponte
};

enum ThreadPingStato : uint8_t { THREAD_PING_NIENTE = 0, THREAD_PING_IN_CORSO, THREAD_PING_FINITO };

struct ThreadPingEsito {
  uint16_t rloc16;                         // a chi
  uint8_t  stato;                          // ThreadPingStato
  uint16_t inviati;
  uint16_t ricevuti;
  uint16_t msMedio;                        // tempo medio di andata e ritorno (0 se nessuna risposta)
};

int      drvThreadDispositivi(ThreadDispositivo* out, int max);   // quanti ne ha scritti; 0 se la pila e ferma
bool     drvThreadQuestaScheda(ThreadDispositivo& io);             // questa scheda (rloc16, router, capo, ponte; ext a zero); false se non e collegata
uint16_t drvThreadRloc16();                                       // di questa scheda (0xFFFE se la pila e ferma)
bool     drvThreadPingAvvia(uint16_t rloc16);                     // un ping alla volta: false se uno e in corso
void     drvThreadPingEsito(ThreadPingEsito& e);
void     drvThreadPingFerma();

#if VOS_WITH_THREAD_FINESTRA
#define THREAD_VOCI_MAX 8                  // voci di ingresso in attesa restituite al massimo

enum ThreadVoceTipo : uint8_t { THREAD_VOCE_QUALSIASI = 0, THREAD_VOCE_EUI64, THREAD_VOCE_DISCERNER };

struct ThreadVoceIngresso {                // il codice della voce NON si copia mai qui
  uint8_t  tipo;                           // ThreadVoceTipo
  uint8_t  id[8];                          // EUI-64 (tipo EUI64), altrimenti zeri
  uint32_t secondi;                        // secondi che restano
};

int  drvThreadFinestraVoci(ThreadVoceIngresso* out, int max);    // finestra attiva; quante ne ha scritte
bool drvThreadFinestraTogli(const uint8_t* eui64);                // nullptr = la voce "qualsiasi dispositivo"
#endif
#endif

// ---- PONTE verso il Wi-Fi di casa (border router con NAT64), solo C6, file vos_drv_thread_ponte.cpp ----
// Serve la pila avviata e il Wi-Fi client gia creato (interfaccia "WIFI_STA_DEF"). Il ponte funziona con qualsiasi ruolo collegato,
// anche da figlio (RoutingManager::EvaluateState in OpenThread: basta IsAttached); qui il ruolo non si tocca.
// Serve CONFIG_OPENTHREAD_BORDER_ROUTER (vedi boards/vos_dipendenze.h). drvThreadFerma spegne anche il ponte.
#if VOS_WITH_THREAD_PONTE
#define THREAD_PREFISSO_TESTO 45           // OT_IP6_PREFIX_STRING_SIZE (openthread/ip6.h), zero finale compreso

struct ThreadPonteInfo {
  bool instradamento;                      // instradamento verso il Wi-Fi in funzione (OT_BORDER_ROUTING_STATE_RUNNING)
  bool nat64;                              // il ponte annuncia il prefisso NAT64 alla rete Thread
  char prefisso[THREAD_PREFISSO_TESTO];      // prefisso degli indirizzi dei dispositivi Thread (OMR); "" se non c'e
  char prefissoNat64[THREAD_PREFISSO_TESTO]; // prefisso NAT64 (indirizzi IPv4 tradotti); "" se non c'e
};

bool drvThreadPonteAvvia();                // false: pila ferma, Wi-Fi client assente, ponte gia acceso o avvio non riuscito
void drvThreadPonteFerma();
bool drvThreadPonteAttivo();
bool drvThreadPonteInfo(ThreadPonteInfo& info);   // false se il ponte e spento (info a zero)
#endif

// ---- MAPPA della rete (diagnostica dello standard Thread, "mesh diagnostics"), solo C6, file vos_drv_thread_mappa.cpp ----
// La scansione e asincrona: i router rispondono nel task di OpenThread e il risultato si copia in una memoria presa alla prima
// scansione (circa 3 KB). Serve CONFIG_OPENTHREAD_BORDER_ROUTER, che accende la diagnostica (vedi boards/vos_dipendenze.h).
#if VOS_WITH_THREAD_MAPPA
#define THREAD_ROUTER_ID_N      63         // OT_NETWORK_MAX_ROUTER_ID + 1 (openthread/thread.h)
#define THREAD_MAPPA_ROUTER_MAX 32         // router di una rete Thread al massimo
#define THREAD_MAPPA_FIGLI_MAX  64         // figli in tutta la mappa al massimo (gli altri si contano come persi)

enum ThreadMappaStato : uint8_t {
  THREAD_MAPPA_NIENTE = 0,
  THREAD_MAPPA_IN_CORSO,
  THREAD_MAPPA_FATTA,
  THREAD_MAPPA_PARZIALE,                   // qualche router non ha risposto in tempo
  THREAD_MAPPA_ERRORE
};

struct ThreadMappaRouter {
  uint8_t  ext[8];
  uint16_t rloc16;
  uint8_t  id;                             // numero del router (0-62)
  bool     questa;                         // e questa scheda
  bool     capo;                           // leader della rete
  bool     ponte;                          // border router (collega la rete Thread ad altre reti)
  uint8_t  qualita[THREAD_ROUTER_ID_N];    // qualita del collegamento verso ogni altro router (0 = nessuno, 1-3)
};

struct ThreadMappaFiglio {
  uint16_t rloc16;
  uint8_t  padre;                          // id del router padre
  uint8_t  qualita;                        // 0-3
  bool     questa;
};

bool             drvThreadMappaAvvia();    // scheda collegata; false se una scansione e gia in corso o la pila non la accetta
void             drvThreadMappaFerma();    // annulla una scansione in corso (il risultato raccolto resta)
ThreadMappaStato drvThreadMappaStato(uint16_t* persi);   // persi: figli oltre THREAD_MAPPA_FIGLI_MAX (facoltativo)
// Legge il risultato con il blocco di OpenThread preso: una chiamata per router e una per figlio. false = pila ferma o niente.
bool drvThreadMappaLeggi(void (*router)(void* ctx, const ThreadMappaRouter& r),
                         void (*figlio)(void* ctx, const ThreadMappaFiglio& f), void* ctx);
#endif

// ---- RICERCA delle reti Thread vicine (MLE Discovery, otThreadDiscover), C6 e H2, file vos_drv_thread_cerca.cpp ----
// Serve la pila avviata con l'interfaccia IPv6 su (Thread acceso). Tutti i canali ammessi (drvThreadCanaliAmmessi), circa 300 ms
// per canale (OPENTHREAD_CONFIG_MAC_SCAN_DURATION): circa 5 s con 16 canali. Rispondono solo i router delle ALTRE reti (la propria
// rete non risponde: mle_ftd.cpp scarta la richiesta con lo stesso PAN esteso). Piu router della stessa rete = una voce sola.
// La ricerca e la stessa che usa l'ingresso con codice (joiner): una alla volta. Non si puo interrompere: finisce da sola.
#if VOS_WITH_THREAD_CERCA
#define THREAD_CERCA_MAX 16                // reti diverse ricordate al massimo (le altre si contano come perse)

enum ThreadCercaStato : uint8_t { THREAD_CERCA_NIENTE = 0, THREAD_CERCA_IN_CORSO, THREAD_CERCA_FATTA, THREAD_CERCA_ERRORE };
enum ThreadCercaAvvio : uint8_t { THREAD_CERCA_OK = 0, THREAD_CERCA_OCCUPATA, THREAD_CERCA_NON_PRONTA, THREAD_CERCA_FALLITA };

struct ThreadReteVista {
  char     nome[THREAD_NOME_RETE_MAX + 1]; // nome della rete (non segreto)
  uint8_t  canale;
  uint16_t pan;                            // PAN ID
  int8_t   rssi;                           // dBm, il migliore tra i router che hanno risposto
  uint8_t  lqi;
  bool     ingresso;                       // i dati di guida (steering data) ammettono nuovi dispositivi
};

ThreadCercaAvvio drvThreadCercaAvvia();    // OCCUPATA = ricerca o ingresso gia in corso; NON_PRONTA = pila ferma o IPv6 spento
ThreadCercaStato drvThreadCercaStato(uint16_t* perse);   // perse: reti oltre THREAD_CERCA_MAX (facoltativo)
int              drvThreadCercaLeggi(ThreadReteVista* out, int max);   // quante ne ha scritte (blocco di OpenThread preso)
#endif
#endif
