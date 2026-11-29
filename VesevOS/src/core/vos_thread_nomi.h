// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_nomi.h
// STRATO 2 (core): NOMI LOCALI dei dispositivi della rete Thread (decisione dell'utente del 26/11/2026), solo con VOS_WITH_THREAD_RETE (C6 e H2).
// Un nome locale per ogni dispositivo, chiave = indirizzo esteso (16 cifre esadecimali minuscole). Al massimo
// THREAD_NOMI_MAX voci. Salvati in /etc/vesevos.conf, sezione "thread", righe "option nome.<indirizzo> '...'": sono dati dell'utente,
// non segreti, quindi entrano nell'esportazione normale. Testo controllato con le regole degli alias (vos_alias.h).
// Senza dipendenze dalla pila Thread ne dal salvataggio: lo usa anche la lettura della configurazione (niente cicli). Salva chi chiama.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string_view>

#define THREAD_NOMI_MAX  16     // dispositivi con un nome
#define THREAD_NOME_MAX  24     // byte del nome (come un alias)
#define THREAD_EXT_HEX   17     // indirizzo esteso in esadecimale, zero finale compreso

enum ThreadNomeErr : uint8_t { THREAD_NOME_OK = 0, THREAD_NOME_INDIRIZZO, THREAD_NOME_TESTO, THREAD_NOME_PIENO };

bool          threadExtValido(const char* hex);                 // 16 cifre esadecimali minuscole
void          threadExtInHex(const uint8_t* ext, char* out);    // ext = 8 byte, out = THREAD_EXT_HEX byte
const char*   threadNome(const char* hex);                      // "" se non c'e
ThreadNomeErr threadNomeMetti(const char* hex, const char* nome);   // "" = toglie; nulla cambia se non e valido o la tabella e piena
int           threadNomiConta();
void          threadNomiAzzera();                               // valori di fabbrica (cfgDefaults)

// Configurazione: chiave "nome.<indirizzo>", valore gia senza apici. La lista si sostituisce a ogni lettura del file.
void threadNomiImportaInizio();
bool threadNomiImportaChiave(std::string_view chiave, std::string_view valore);
void threadNomiEsporta(void (*scrivi)(void* ctx, const char* chiave, const char* valore), void* ctx);
