// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread.h
// STRATO 2 (core): POLITICA della rete Thread (H2 e C6). La pila vera sta in drivers/vos_drv_thread (OpenThread di ESP-IDF).
// Sta in core, come la radio 802.15.4 (vos_radio154), per la regola di adiacenza: core e l'unico strato subito sopra i driver.
//
// REGOLE
//   - SPENTA DI FABBRICA: non parte mai all'avvio e nessuna impostazione la riaccende da sola (unica eccezione: la MODALITA THREAD
//     scelta dall'Amministratore, vedi la sezione piu sotto). Nessun comando di shell: la usano le app
//     con il permesso "thread" (funzioni VesevOS in packages/vos_funzioni_thread.cpp). Nel firmware solo PRIMITIVE (finestra di ingresso,
//     codice, vicini, nomi, ping, mappa): l'interfaccia la daranno le app (decisione dell'utente del 27/11/2026).
//   - Accendere, spegnere, router si/no e dataset: SOLO l'Amministratore (il ruolo lo controlla chi chiama, come per il Bluetooth).
//   - RADIO: quando Thread e acceso la radio 802.15.4 appartiene alla pila (radio154Riserva con il proprietario "thread"): la radio grezza
//     non si accende; se la radio grezza e gia accesa da un programma, Thread non parte.
//   - Modo aereo: non si accende; se viene attivato (o la scheda va a dormire) si spegne (gancio radiosOff in src/vos_wire.cpp).
//   - CANALI e POTENZA dal paese, con le stesse regole della radio 802.15.4 (vos_radio154.h): canali 11..radio154CanaleMassimo(),
//     potenza al chip radio154PotenzaMassima(). Un dataset con un canale non ammesso (o senza canale) e RIFIUTATO.
//   - DATASET attivo = SEGRETO (contiene la chiave di rete). Una sola copia, nella memoria NVS di OpenThread (spazio "openthread"):
//     mai in /vesevos.conf, quindi mai nell'esportazione (nemmeno con i segreti); mai nei registri. Il reset di fabbrica lo cancella
//     (cfgFactoryReset). LIMITE: si imposta e si legge solo con Thread acceso (serve la pila avviata).
//   - UDP: un solo programma alla volta tiene il socket (proprietario = nome del programma); coda corta con copie controllate.
//   - Registro delle verifiche: accensione, spegnimento, router e cambio del dataset (senza il contenuto).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "vos_errbuf.h"
#include "../drivers/vos_drv_thread.h"

#if VOS_WITH_THREAD
#define THREAD_DATASET_HEX ((THREAD_DATASET_MAX * 2) + 1)   // testo esadecimale del dataset, zero finale compreso

void        threadInit();                  // una volta all'avvio: prepara solo il blocco, Thread resta SPENTO
bool        threadAccendi(const char* chi, ErrBuf& err);
bool        threadSpegni(const char* chi, ErrBuf& err);
void        threadFerma();                 // spegnimento forzato (modo aereo, sonno): mai ricordato
bool        threadAcceso();
bool        threadRouter(bool si, const char* chi, ErrBuf& err);   // salvato in /vesevos.conf; applicato subito se acceso
bool        threadRouterScelto();
bool        threadDatasetImposta(const char* hex, const char* chi, ErrBuf& err);   // Thread acceso
bool        threadDatasetLeggi(char* hex, size_t cap, ErrBuf& err);              // Thread acceso; cap >= THREAD_DATASET_HEX
ThreadRuolo threadRuolo();
const char* threadRuoloNome(ThreadRuolo r);   // "spento", "staccato", "figlio", "router", "capo"
int         threadIndirizzi(char (*ind)[THREAD_IND_TESTO], int max);
bool        threadNomeRete(char* out, size_t cap);   // nome della rete salvata, NON segreto; "" se Thread spento o nessuna rete
bool        threadUdpApri(const char* proprietario, int porta, ErrBuf& err);
bool        threadUdpChiudi(const char* proprietario, ErrBuf& err);
bool        threadUdpInvia(const char* proprietario, const char* indirizzo, int porta, const uint8_t* dati, size_t n, ErrBuf& err);
bool        threadUdpRicevi(const char* proprietario, ThreadUdpMsg& m);   // false: coda vuota o non e il proprietario
void        threadUdpRilascia(const char* proprietario);                  // il programma finisce: chiude il suo socket, se lo ha
void        threadTick();                  // dal loop: esito dell'ingresso e scadenza della finestra di ingresso (file vos_thread_ingresso.cpp)

// ---- INGRESSO in una rete (joiner), file vos_thread_ingresso.cpp ----
//   - CODICE DI INGRESSO: segreto come le password (/etc/vesevos.conf, sezione thread, chiave "codice"; solo nel backup con i segreti;
//     mai nei registri). Regole di formato in vos_thread_codice.h. Vuoto di fabbrica: senza codice l'ingresso e rifiutato.
//     Impostarlo e leggerlo: SOLO l'Amministratore (il ruolo lo controlla chi chiama).
//   - Modo aereo: rifiutato. Thread spento: si accende per l'ingresso; riuscito = resta acceso e collegato (all'avvio resta spento come
//     sempre); fallito = torna com'era. Thread acceso: il protocollo si ferma per il tentativo e poi si ricollega.
//   - LED (gancio ledIngresso): tentativo in corso, poi riuscito o fallito. Registro delle verifiche: richiesta, riuscito, fallito.
#if VOS_WITH_THREAD_INGRESSO
bool        threadCodiceImposta(const char* codice, const char* chi, ErrBuf& err);   // "" = cancella
bool        threadCodiceLeggi(char* out, size_t cap);    // false: nessun codice o cap troppo piccolo (cap >= 33)
bool        threadCodiceImpostato();
bool        threadIngressoAvvia(const char* chi, ErrBuf& err);
bool        threadIngressoInCorso();
#endif

// ---- FINESTRA di ingresso lato rete (commissioner), C6 e H2, file vos_thread_finestra.cpp ----
//   - Niente shell ne pagina: l'interfaccia la daranno le app. Solo l'Amministratore (lo controlla chi chiama).
//   - Serve Thread acceso e collegato a una rete. Accetta QUALSIASI dispositivo che conosce il codice, per 1..15 minuti; il codice lo
//     passa chi apre e NON si salva (resta in RAM solo finche la finestra diventa attiva, poi si cancella).
#if VOS_WITH_THREAD_FINESTRA
#define THREAD_FINESTRA_MIN_MINUTI 1
#define THREAD_FINESTRA_MAX_MINUTI 15
bool        threadFinestraApri(int minuti, const char* codice, const char* chi, ErrBuf& err);
bool        threadFinestraChiudi(const char* chi, ErrBuf& err);
ThreadFinestraStato threadFinestraStato(int* secondiRimasti, uint32_t* entrati);   // puntatori facoltativi
#endif

// ---- PRIMITIVE della rete Thread per le app (VOS_WITH_THREAD_RETE, C6 e H2), file vos_thread_rete.cpp ----
//   - Elenco dei vicini (figli e router) e ping: Thread acceso. Il ruolo (vedere: Operatore; ping, nomi, annullare: Amministratore)
//     lo controlla chi chiama. Nomi locali: vos_thread_nomi.h (qui si salvano nella configurazione).
//   - Un ping alla volta (3 richieste); se non finisce entro THREAD_PING_TETTO_MS si ferma.
//   - Annulla ingresso: toglie una voce di ingresso in attesa del commissario; senza voci la finestra si chiude.
#if VOS_WITH_THREAD_RETE
#define THREAD_PING_TETTO_MS 10000u
int  threadDispositivi(ThreadDispositivo* out, int max);       // 0 se Thread e spento
bool threadQuestaScheda(ThreadDispositivo& io);                 // questa scheda nella rete (router, capo, ponte); false se spenta o staccata
void threadNomeLeggi(const uint8_t* ext, char* out, size_t cap);   // nome locale del dispositivo (ext = 8 byte); "" se non ne ha
bool threadNomeImposta(const char* extHex, const char* nome, const char* chi, ErrBuf& err);   // "" = toglie; salva la configurazione
bool threadPingAvvia(int rloc16, const char* chi, ErrBuf& err);
void threadPingLeggi(ThreadPingEsito& e);
#if VOS_WITH_THREAD_FINESTRA
int  threadFinestraVoci(ThreadVoceIngresso* out, int max);    // 0 se la finestra non e attiva
bool threadFinestraAnnulla(const char* idHex, const char* chi, ErrBuf& err);   // idHex "" = la voce "qualsiasi dispositivo"
#endif
#endif

// ---- RETE NUOVA (VOS_WITH_THREAD_RETE_NUOVA, C6 e H2), file vos_thread_nuova.cpp ----
//   - Solo l'Amministratore (lo controlla chi chiama). Serve Thread acceso (quindi modo aereo spento), nessun ingresso in corso e la
//     scheda che puo fare da router (threadRouter): solo un router diventa capo della rete. Altrimenti RIFIUTATA con un messaggio chiaro.
//   - NOME della rete scelto da chi chiama: da 1 a THREAD_NOME_RETE_MAX caratteri ASCII stampabili, senza spazi ai lati.
//   - Chiave di rete e altri valori CASUALI generati da OpenThread; CANALE casuale tra quelli ammessi nel paese (paese non scelto = 11-24).
//   - SOSTITUISCE la rete salvata (dataset attivo): la chiave vecchia si perde. Il dataset resta solo nella memoria di OpenThread
//     (segreto, mai nei registri ne nell'esportazione). Chiude la finestra di ingresso, se aperta. Poi la scheda si collega e ne diventa il capo.
//   - Registro delle verifiche: nome della rete e chi l'ha creata (mai la chiave).
#if VOS_WITH_THREAD_RETE_NUOVA
bool threadReteNuova(const char* nome, const char* chi, ErrBuf& err);
#endif

// ---- PONTE verso il Wi-Fi di casa (border router con NAT64, VOS_WITH_THREAD_PONTE, solo C6), file vos_thread_ponte.cpp ----
//   - SPENTO DI FABBRICA e mai ricordato: all'avvio resta spento. Solo l'Amministratore (lo controlla chi chiama). Niente shell ne pagina
//     nel firmware: lo usa l'app thread-nat.
//   - Serve Thread acceso (quindi modo aereo spento), nessun ingresso in corso, il Wi-Fi collegato alla rete di casa, il servizio mDNS
//     acceso (la libreria del ponte annuncia i suoi servizi con mDNS) e RAM sufficiente. Altrimenti RIFIUTATO con un messaggio chiaro.
//   - NON cambia il ruolo: il ponte funziona anche con la scheda come dispositivo (figlio) della rete Thread.
//   - Si spegne con Thread (anche modo aereo e sonno). Registro delle verifiche: accensione e spegnimento.
#if VOS_WITH_THREAD_PONTE
bool threadPonteAccendi(const char* chi, ErrBuf& err);
bool threadPonteSpegni(const char* chi, ErrBuf& err);
bool threadPonteStato(ThreadPonteInfo& info);    // false se il ponte e spento (info a zero)
#endif

// ---- MODALITA THREAD CLIENT e PONTE (VOS_WITH_MODO_THREAD, solo C6), file vos_thread_modo.cpp ----
//   - DUE MODALITA, scelte con il parametro ponte: CLIENT (ponte spento, app thread-client) = la scheda e solo un dispositivo della rete;
//     PONTE (ponte acceso, app thread-nat) = dispositivo e ponte NAT64 verso la rete di casa. Vale l'ultima salvata.
//   - PARAMETRI in /etc/vesevos.conf, sezione thread: rete (nome), codice (segreto, mai mostrato), ponte. Il ruolo non si sceglie:
//     in modalita Thread la scheda entra sempre come DISPOSITIVO (router spento all'avvio della modalita).
//     Si salvano con threadModoImposta (primo OK delle app thread-client e thread-nat o comando vesevos-thread); valgono dal prossimo
//     avvio in modalita Thread.
//   - MODALITA (Thread o normale) e "ingresso gia riuscito" nella NVS (spazio "vos"): vale l'ULTIMA modalita, anche dopo uno spegnimento.
//     Si cambia con threadModoCambia (secondo OK, 2 click del tasto BOOT, shell): salva e riavvia. Solo l'Amministratore (lo controlla chi chiama).
//   - IN MODALITA THREAD: niente server HTTPS ne redirect HTTP (ganci webInit e webStart vuoti); restano Wi-Fi, mDNS, ora e shell.
//     Il firmware da solo accende Thread, entra nella rete (ingresso con il codice se la rete salvata non e quella scelta) e, solo nella
//     modalita ponte, accende il ponte.
//   - TORNA AL MODO NORMALE da solo: riavvio per crash o watchdog; guida non finita o parametri mancanti; PRIMO ingresso dopo la
//     configurazione non riuscito entro VOS_THREAD_MODO_TETTO_MS (file di scheda): riga ATTENZIONE con l'errore preciso e riavvio.
#if VOS_WITH_MODO_THREAD
struct ThreadModoInfo {
  char rete[THREAD_NOME_RETE_MAX + 1];
  bool ponte;
  bool codice;                             // codice di ingresso impostato (il codice non esce mai)
  bool attivo;                             // la scheda e in modalita Thread adesso
  bool provato;                            // la scheda e gia entrata nella rete con questi parametri
};
void threadModoAvvio();                    // da vos_main, dopo la configurazione e prima dei servizi
void threadModoTick();                     // da threadTick
bool threadModoAttivo();
bool threadModoClient();                   // modalita Thread CLIENT (senza ponte): la radio Wi-Fi resta spenta (gancio wifiTenutaSpenta)
void threadModoLeggi(ThreadModoInfo& m);
bool threadModoImposta(const char* rete, const char* codice, bool ponte, const char* chi, ErrBuf& err);   // codice "" = resta
bool threadModoCambia(bool thread, const char* chi, ErrBuf& err);   // true = salvata, la scheda si riavvia tra 1 s
#else
inline void threadModoAvvio() {}
inline void threadModoTick() {}
#endif

// ---- MAPPA della rete (primitiva: topologia e salti), solo con il border routing, file vos_thread_rete.cpp ----
//   - Nessuna interfaccia nel firmware: la mostrera un'app (compito futuro). Scansione solo a richiesta, una alla volta, al massimo THREAD_MAPPA_TETTO_MS; il risultato resta fino alla prossima.
#if VOS_WITH_THREAD_MAPPA
#define THREAD_MAPPA_TETTO_MS 20000u
bool             threadMappaAvvia(const char* chi, ErrBuf& err);
ThreadMappaStato threadMappaStato(uint16_t* persi);
bool             threadMappaLeggi(void (*router)(void* ctx, const ThreadMappaRouter& r),
                                  void (*figlio)(void* ctx, const ThreadMappaFiglio& f), void* ctx);
#endif

// ---- RICERCA delle reti Thread vicine (primitiva per le app e gli script dell'Amministratore), file vos_thread_cerca.cpp ----
//   - Solo con Thread acceso; una alla volta (anche con l'ingresso con codice, che usa la stessa ricerca). Sola lettura: non cambia
//     ne la rete salvata ne il ruolo. Il ruolo di chi chiama lo controlla chi registra le funzioni (solo Amministratore).
//   - threadCercaEsito: -1 = ancora in corso; -2 = fallita (Thread spento durante la ricerca); altrimenti quante reti ha scritto.
#if VOS_WITH_THREAD_CERCA
bool threadCercaAvvia(const char* chi, ErrBuf& err);
int  threadCercaEsito(ThreadReteVista* out, int max);
#endif
#else
// Thread assente (VOS_WITH_THREAD = 0): funzioni vuote per chi spegne tutte le radio.
inline void threadInit() {}
inline bool threadAcceso() { return false; }
inline void threadFerma() {}
inline void threadUdpRilascia(const char*) {}
inline void threadTick() {}
inline void threadModoAvvio() {}
#endif
