// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_ble_shell.h
// STRATO 6 (packages): la shell via Bluetooth, parte del sistema (decisione dell'utente del 26/11/2026). Qui sta il canale:
// finestra di abbinamento, modo del codice, servizio GATT, code di ingresso e di uscita. Login e comandi stanno in
// interfaces/vos_shell_ble.cpp, che legge e scrive solo con queste funzioni.
//
// REGOLE
//   - Spenta di fabbrica. Si accende: con 3 click del tasto BOOT (finestra di abbinamento di 2 minuti, LED blu che lampeggia,
//     presenza fisica) oppure dall'Admin (vesevos-services shell-ble start: resta accesa, anche dopo un riavvio).
//   - Abbinamento: di fabbrica nessun codice (abbinamento diretto, LE Secure Connections). Dalla configurazione: codice fisso
//     (6 cifre scelte dall'Admin) o casuale (nuovo a ogni finestra, leggibile solo da una sessione Admin).
//   - Un telefono NUOVO si abbina solo dentro la finestra; fuori restano validi solo i telefoni gia abbinati.
//   - Chi arriva prima tiene il Bluetooth: se lo usa un programma la finestra non si apre (lampo rosso e registro di sicurezza);
//     mentre lo usa la shell i programmi ricevono "Bluetooth in uso dalla shell".
//   - A fine finestra (servizio spento) la radio resta accesa solo finche il telefono collegato ha una sessione aperta.
//   - Servizio GATT con lo schema UART-over-GATT standard di fatto (UUID in vos_ble_shell_canale.cpp): "ricevi" (scrittura dal
//     telefono, con o senza risposta) e "invia" (notifica), solo con collegamento cifrato e abbinato. Testo a righe con "\r\n".
//     L'uscita si spezza secondo il pacchetto del telefono; la coda in ingresso ha un tetto.
//   - E un terzo terminale accanto alla pagina e alla seriale USB: sessione propria nella tabella delle sessioni, login sempre
//     obbligatorio (senza password dell'Admin solo la guida setup); in who e nei registri si chiama "ble".
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "vos_ble_types.h"          // ErrBuf e gli interruttori dei package (VOS_WITH_BLE_SERIALE)

#define BLE_SHELL_FINESTRA_MS   120000UL     // durata della finestra di abbinamento (3 click)
#define BLE_SHELL_INATTIVO_MS   600000UL     // collegamento fermo da 10 minuti: chiuso (e la sessione esce)
#define BLE_SHELL_INDIRIZZO     18           // "aa:bb:cc:dd:ee:ff" + 0
#define BLE_SHELL_ABBINATI_MAX  8

enum BleModoCodice : uint8_t { BLE_CODICE_NESSUNO = 0, BLE_CODICE_FISSO = 1, BLE_CODICE_CASUALE = 2 };

#if VOS_WITH_BLE_SERIALE
void     bleShellServiceInit();                         // iscrive il servizio "shell-ble" (lo chiama bleServiceInit)
void     bleShellSetLed(void (*led)(int stato));        // 0 finestra chiusa, 1 aperta (blu), 2 rifiutata (lampo rosso): lo collega vos_wire.cpp
bool     bleShellFinestraApri();                        // 3 click del tasto BOOT: apre (o rinnova) la finestra; false = rifiutata
bool     bleShellFinestraAperta();
bool     bleShellAccesa();                              // la radio e accesa per la shell
bool     bleShellPronto();                              // un telefono e collegato e abbinato come chiede il modo
uint32_t bleShellCollegamento();                        // numero del collegamento in corso (0 = nessuno; cambia a ogni telefono)
size_t   bleShellLeggi(char* out, size_t cap);          // byte arrivati dal telefono (non aspetta)
void     bleShellScrivi(const char* d, size_t n);       // testo verso il telefono (coda; se e piena si perde e si annota)
size_t   bleShellSpazio();                              // byte liberi nella coda di uscita
uint32_t bleShellAttendiSpazio(uint32_t ms);            // manda al telefono e aspetta che la coda si liberi (al massimo ms); ritorna i ms aspettati
uint32_t bleShellOraMs();                               // millisecondi dall'avvio (scadenze del terminale: l'interfaccia non tocca i driver)
bool     bleShellPersi();                               // si e perso testo in ingresso o in uscita dall'ultima volta? (azzera)
void     bleShellSessione(bool aperta);                 // dall'interfaccia: c'e una sessione con login (tiene la radio a fine finestra)
void     bleShellScollega();                            // chiude il collegamento in corso
bool     bleShellServizio(bool on, ErrBuf& err);        // Admin: sempre accesa / spenta (salvato nella configurazione)
bool     bleShellServizioAcceso();
bool     bleShellImpostaModo(int modo, const char* fisso, ErrBuf& err);   // Admin: nessuno, fisso (6 cifre) o casuale
bool     bleShellCodice(char* out, size_t n);           // codice in uso (fisso o della finestra): SOLO per una sessione Admin, lo controlla chi chiama
int      bleShellAbbinati(char out[][BLE_SHELL_INDIRIZZO], int max);   // telefoni abbinati; -1 = radio spenta
bool     bleShellDimentica(int indice, ErrBuf& err);    // -1 = tutti (anche a radio spenta)
void     bleShellStato(char* out, size_t n);            // una riga per la shell
#else
inline bool bleShellFinestraApri() { return false; }
inline bool bleShellFinestraAperta() { return false; }
inline bool bleShellAccesa() { return false; }
#endif
