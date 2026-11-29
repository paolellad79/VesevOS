// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_radio154.h
// STRATO 2 (core): POLITICA della radio IEEE 802.15.4 (oggi solo l'H2). La radio vera sta in drivers/vos_drv_radio154.
// SPENTA DI FABBRICA e INUTILIZZABILE da sola, come il Bluetooth: non parte mai all'avvio, non ha comandi di shell, voci nella pagina,
// interruttori nella configurazione o funzioni VesevOS (in questo giro nessuno la chiama).
// Sta in core e non in packages/ (dove sta la politica del Bluetooth) per la regola di adiacenza degli strati: core e l'unico strato
// subito sopra i driver. Gli strati sopra (security, devices, net, packages, interfaces) la raggiungeranno con API di core offerte
// strato per strato, MAI con include che saltano livelli.
//
// REGOLE (le stesse del Bluetooth, packages/vos_ble.h)
//   - Un solo programma alla volta la possiede (il "proprietario", nome del programma); senza nome o con un altro nome: errore chiaro.
//     Il controllo del permesso e del ruolo (come "ble"/operatore delle funzioni VesevOS) lo fara chi scrivera le funzioni.
//   - Modalita aereo: non si accende; se viene attivata (o la scheda va a dormire) si spegne (gancio radiosOff in src/vos_wire.cpp).
//   - Registro delle verifiche: accensione e spegnimento col nome del programma.
//   - CANALI dal paese (core/vos_region): la radio usa i canali 11-26, centro 2405 + 5*(canale-11) MHz, larghi circa 2 MHz.
//     Paese con 13 canali Wi-Fi (banda fino a 2483 MHz, bordo del canale Wi-Fi 13): 11-26 (il 26 arriva a 2481 MHz).
//     Paese con 11 canali Wi-Fi o paese NON scelto (bordo del canale Wi-Fi 11 = 2473 MHz): 11-24 (il 24 arriva a 2471 MHz; il 25
//     arriverebbe a 2476). Regola prudente nostra, ricavata dalla tabella del paese: non e consulenza legale.
//   - POTENZA al chip: da -24 dBm al massimo del paese, regionMaxDbm() (limite EIRP meno il guadagno dell'antenna, tetto 20 dBm).
//     Un valore oltre il limite e RIFIUTATO, mai applicato.
//   - RISERVA per una pila di rete (oggi la rete Thread, core/vos_thread): radio154Riserva segna il proprietario SENZA accendere la radio
//     grezza; finche e riservata nessun programma la puo accendere, e viceversa la pila non parte se un programma la sta usando.
//     radio154Ferma (modo aereo, sonno) non toglie la riserva: la pila la spegne il suo modulo (gancio radiosOff) e poi chiama radio154Libera.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "vos_errbuf.h"
#include "../drivers/vos_drv_radio154.h"

#if VOS_WITH_802154
void          radio154Init();                    // una volta all'avvio: prepara solo il blocco, la radio resta spenta
bool          radio154Accendi(const char* proprietario, int canale, int dbm, ErrBuf& err);
bool          radio154Spegni(const char* proprietario, ErrBuf& err);   // solo il proprietario
bool          radio154Canale(const char* proprietario, int canale, ErrBuf& err);
bool          radio154Potenza(const char* proprietario, int dbm, ErrBuf& err);
bool          radio154Invia(const char* proprietario, const uint8_t* dati, size_t n, ErrBuf& err);   // trama senza i 2 byte di controllo
Radio154Esito radio154EsitoInvio();
bool          radio154Ricevi(const char* proprietario, Radio154Trama& t);   // false: coda vuota o non e il proprietario
bool          radio154Acceso();
int           radio154CanaleMassimo();           // 24 o 26, dal paese (vedi sopra)
int           radio154PotenzaMassima();          // dBm al chip, dal paese
void          radio154Ferma();                   // spegnimento forzato (modo aereo, sonno): mai ricordato
bool          radio154Riserva(const char* proprietario, ErrBuf& err);   // la radio passa a una pila (Thread) senza accendere quella grezza
void          radio154Libera(const char* proprietario);                 // toglie la riserva (solo lo stesso proprietario)
#else
// Radio assente (VOS_WITH_802154 = 0): funzioni vuote per chi spegne tutte le radio.
inline void radio154Init() {}
inline bool radio154Acceso() { return false; }
inline void radio154Ferma() {}
#endif
