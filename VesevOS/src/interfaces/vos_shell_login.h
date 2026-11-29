// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_shell_login.h
// Il login della shell, come in una shell classica:   <hostname> login: <utente>   Password:   Codice MFA: (solo se l'utente ha l'MFA)
// Lo usano la seriale (USB) e la shell via Bluetooth: stesso percorso, stessi controlli, stesse attese; ognuna ha il suo stato (LoginCtx).
//
// - La password e il codice si scrivono senza eco; i buffer si cancellano dopo l'uso.
// - Un errore (utente, password o codice) da' sempre lo stesso messaggio, dopo la stessa attesa: non si capisce se l'utente esiste.
// - Gli errori contano nel blocco CONDIVISO col web (authFailIp), con un'origine fissa per canale (AUTH_IP_SERIAL, AUTH_IP_BLE):
//   stesso tetto, stessa durata, righe separate.
// - Ogni tentativo va nell'audit e nel registro (utente ed esito, mai la password o il codice).
// - Ogni passo ha 60 s di tempo; poi si torna a "login:".
// Niente blocchi: l'attesa dopo un errore e un'ora di scadenza, non una pausa (il loop resta libero).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "../drivers/vos_drv_print.h"

namespace shx {

#define LOGIN_NOME_MAX  24          // un nome vero ha al massimo 20 caratteri
#define LOGIN_TOK_BUF   33          // gettone MFA (uguale a MFA_TOK_BUF, controllato in vos_shell_login.cpp)

// Stato del login di un canale. canale: 0 seriale, 1 Bluetooth (cambia i testi e l'origine nel blocco).
// apri: chiamata quando password (e codice) sono giusti, con l'indice dell'utente: apre la sessione di quel canale.
struct LoginCtx {
  uint8_t  canale;
  void   (*apri)(int idx);
  uint8_t  passo;
  char     nome[LOGIN_NOME_MAX + 1];
  char     tok[LOGIN_TOK_BUF];
  int      idx;
  uint32_t da;                      // inizio del passo attuale
  uint32_t fino;                    // fine dell'attesa dopo un errore
  uint8_t  difila;                  // errori di fila (per l'attesa crescente)
  bool     bloccato;                // l'ultimo errore ha fatto scattare il blocco
};
#define LOGIN_SERIALE   0
#define LOGIN_BLUETOOTH 1
void loginInit(LoginCtx& c, uint8_t canale, void (*apri)(int idx));

void loginPrompt(LoginCtx& c, OutSink& o);        // scrive la richiesta del passo attuale ("host login: ", "Password: " o "Codice MFA: ")
bool loginEchoes(const LoginCtx& c);              // il passo attuale mostra quello che si scrive? (solo il nome utente)
bool loginBusy(const LoginCtx& c);                // attesa dopo un errore: i tasti si buttano
// Una riga arrivata durante il login. La riga viene cancellata dalla memoria.
// Ritorna true se l'accesso e riuscito (la sessione e aperta: chi chiama scrive il prompt della shell);
// altrimenti ha gia scritto da se la richiesta del passo dopo.
bool loginLine(LoginCtx& c, OutSink& o, char* line);
// Da chiamare a ogni giro: chiude l'attesa dopo un errore e scade i passi. Ritorna true se ha cambiato passo (chi chiama svuota la riga in digitazione).
bool loginTick(LoginCtx& c, OutSink& o, uint32_t nowMs);
void loginReset(LoginCtx& c);                     // torna al passo del nome (dopo un logout)

// La seriale (una sola): le stesse funzioni sul suo stato.
void loginPrompt(OutSink& o);
bool loginEchoes();
bool loginBusy();
bool loginLine(OutSink& o, char* line);
bool loginTick(OutSink& o, uint32_t nowMs);
void loginReset();

void wipeBytes(void* p, size_t n);                // cancella davvero (il compilatore non puo togliere la scrittura)
}  // namespace shx
