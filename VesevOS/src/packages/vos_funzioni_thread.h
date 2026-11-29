// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_funzioni_thread.h
// STRATO 6 (packages): INTERFACCIA tra le funzioni VesevOS della rete Thread (vos_funzioni_thread.cpp) e la politica di Thread, che sta
// in core/vos_thread (due strati piu sotto). Per la regola di adiacenza packages non include core: le operazioni arrivano come puntatori
// a funzione, riempiti da src/vos_wire.cpp (livello 8, collega tutto). Solo tipi standard nelle firme.
// Gli errori tornano come testo gia tradotto nel buffer err (cap byte, sempre chiuso da zero).
#pragma once
#include <stddef.h>
#include <stdint.h>

// Questa scheda (centro) o un suo vicino nella rete Thread (figlio o router), per thread_dispositivi()
#define THREAD_APP_NOME     25             // byte del nome, zero compreso (nome locale, oppure "0x" + rloc16; centro: sigla del chip)
#define THREAD_APP_RSSI_NO  127            // rssi non noto (router)
struct ThreadAppVicino {
  char    nome[THREAD_APP_NOME];
  uint8_t qualita;                         // 0-3 in entrata (0 = nessun collegamento diretto)
  int8_t  rssi;                            // dBm medio; THREAD_APP_RSSI_NO se non noto
  bool    router;
  bool    capo;                            // capo della rete (leader)
  bool    ponte;                           // offre una rotta esterna (border router)
  bool    centro;                          // e questa scheda (al massimo una voce, la prima)
};

// Stato del ponte verso il Wi-Fi di casa, per thread_ponte_stato()
#define THREAD_APP_PREFISSO 48             // byte di un prefisso IPv6 in testo, zero compreso
struct ThreadAppPonte {
  bool acceso;                             // il ponte e acceso
  bool instradamento;                      // instradamento tra Thread e Wi-Fi in funzione
  bool nat64;                              // il ponte annuncia il prefisso NAT64 (indirizzi IPv4 tradotti)
  char prefisso[THREAD_APP_PREFISSO];      // prefisso dei dispositivi Thread; "" se non c'e
  char prefissoNat64[THREAD_APP_PREFISSO]; // prefisso NAT64; "" se non c'e
};

// Parametri della modalita Thread, per thread_modo(), il comando vesevos-thread e il tasto BOOT
#define THREAD_APP_RETE 17                 // byte del nome della rete, zero compreso (16 caratteri al massimo)
struct ThreadAppModo {
  char rete[THREAD_APP_RETE];              // "" = non configurata
  bool ponte;
  bool codice;                             // codice di ingresso impostato (il codice non esce mai)
  bool attivo;                             // la scheda e in modalita Thread adesso
  bool provato;                            // gia entrata nella rete con questi parametri
};

// Una rete Thread vicina, per thread_cerca_reti()
struct ThreadAppRete {
  char    nome[THREAD_APP_RETE];           // nome della rete (non segreto)
  uint8_t canale;
  uint16_t pan;                            // PAN ID
  int8_t  rssi;                            // dBm
  uint8_t lqi;
  bool    ingresso;                        // la rete accetta nuovi dispositivi (finestra di ingresso aperta)
};

struct ThreadAppOps {
  // misure dei buffer (le decide core/vos_thread.h, qui non si ripetono)
  uint16_t indTesto;                       // byte di un indirizzo IPv6 in testo, zero compreso
  uint16_t indMax;                         // indirizzi restituiti al massimo
  uint16_t udpDatiMax;                     // byte di un messaggio UDP
  uint16_t datasetHex;                     // byte del dataset in esadecimale, zero compreso

  // solo Amministratore (lo controlla chi registra le funzioni)
  bool (*accendi)(const char* chi, char* err, size_t cap);
  bool (*spegni)(const char* chi, char* err, size_t cap);
  bool (*router)(bool si, const char* chi, char* err, size_t cap);
  bool (*datasetImposta)(const char* hex, const char* chi, char* err, size_t cap);
  bool (*datasetLeggi)(char* hex, size_t hexCap, char* err, size_t cap);

  // con il permesso "thread"
  const char* (*ruolo)();                  // "spento", "staccato", "figlio", "router", "capo"
  int  (*indirizzi)(char* testi, int max);                  // testi = max * indTesto byte; quanti ne ha scritti
  bool (*udpApri)(const char* prog, int porta, char* err, size_t cap);
  bool (*udpChiudi)(const char* prog, char* err, size_t cap);
  bool (*udpInvia)(const char* prog, const char* ind, int porta, const uint8_t* dati, size_t n, char* err, size_t cap);
  bool (*udpRicevi)(const char* prog, char* da, size_t daCap, int* porta, uint8_t* dati, size_t cap, size_t* n);
  void (*udpRilascia)(const char* prog);   // il programma e finito: chiude il suo socket
  bool (*nomeRete)(char* out, size_t cap); // nome della rete salvata (non segreto); out = "" se nessuna

  // solo Amministratore; nullptr = la scheda non ha questa parte (la funzione non si registra)
  bool (*reteNuova)(const char* nome, const char* chi, char* err, size_t cap);       // crea una rete nuova con questo nome
  bool (*codiceImposta)(const char* codice, const char* chi, char* err, size_t cap); // codice di ingresso; "" = cancella
  bool (*finestraApri)(int minuti, const char* codice, const char* chi, char* err, size_t cap);   // codice NON salvato
  int  (*finestraStato)(int* secondi, uint32_t* entrati);   // 0 = chiusa, 1 = in apertura, 2 = aperta

  // con il permesso "thread"; nullptr = la scheda non ha l'elenco dei vicini (VOS_WITH_THREAD_RETE spento)
  int  (*vicini)(ThreadAppVicino* out, int max);            // questa scheda (se collegata) e i vicini: quanti ne ha scritti; -1 = memoria insufficiente

  // ponte verso il Wi-Fi di casa: accendi e spegni solo Amministratore, stato con il permesso "thread". Sempre presenti: sulle
  // schede senza ponte (H2) rispondono false con un errore chiaro, cosi l'app lo mostra (un nome di funzione mancante e un errore di sintassi)
  bool (*ponteAccendi)(const char* chi, char* err, size_t cap);
  bool (*ponteSpegni)(const char* chi, char* err, size_t cap);
  bool (*ponteStato)(ThreadAppPonte* out, char* err, size_t cap);

  // modalita Thread (client o ponte), solo Amministratore (core/vos_thread.h, sezione MODALITA THREAD); nullptr = la scheda non la ha
  void (*modoLeggi)(ThreadAppModo* out);
  bool (*modoImposta)(const char* rete, const char* codice, bool ponte, const char* chi, char* err, size_t cap);   // codice "" = resta
  bool (*modoCambia)(bool thread, const char* chi, char* err, size_t cap);   // true = la scheda si riavvia tra 1 s

  // ricerca delle reti vicine, solo Amministratore; nullptr = la scheda non la ha (VOS_WITH_THREAD_CERCA spento)
  bool (*cercaAvvia)(const char* chi, char* err, size_t cap);
  int  (*cercaEsito)(ThreadAppRete* out, int max);          // -1 = in corso, -2 = fallita, altrimenti quante reti
};

void threadAppCollega(const ThreadAppOps* ops);   // da src/vos_wire.cpp, una volta all'avvio (nullptr = Thread assente)
const ThreadAppOps* threadAppOps();               // le stesse operazioni per la shell e il tasto BOOT (nullptr = Thread assente)
