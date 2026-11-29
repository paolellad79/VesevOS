// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_codice.h
// STRATO 2 (core): regole di formato del CODICE DI INGRESSO in una rete Thread (nello standard "PSKd" del joiner).
// Verificate in ESP-IDF 5.5.5: components/openthread/openthread/src/core/meshcop/meshcop.cpp (JoinerPskd::IsPskdValid) e
// include/openthread/commissioner.h (OT_JOINER_MAX_PSKD_LENGTH): da 6 a 32 caratteri, solo cifre e lettere MAIUSCOLE
// esclusi I, O, Q e Z (si confondono con 1, 0 e 2). Senza dipendenze: lo usano la politica Thread e la lettura della configurazione.
// Qui anche il formato del NOME della rete (rete nuova e modalita Thread).
#pragma once
#include <stddef.h>
#include <string.h>
#include "../drivers/vos_drv_thread.h"   // THREAD_NOME_RETE_MAX

#define THREAD_CODICE_MIN 6
#define THREAD_CODICE_MAX 32

inline bool threadCodiceValido(const char* codice, size_t lunghezza) {
  if (!codice || lunghezza < THREAD_CODICE_MIN || lunghezza > THREAD_CODICE_MAX) return false;
  for (size_t i = 0; i < lunghezza; i++) {
    char c = codice[i];
    bool cifra = c >= '0' && c <= '9';
    bool maiuscola = c >= 'A' && c <= 'Z' && c != 'I' && c != 'O' && c != 'Q' && c != 'Z';
    if (!cifra && !maiuscola) return false;
  }
  return true;
}

#if VOS_WITH_THREAD
// Nome della rete: 1..THREAD_NOME_RETE_MAX caratteri ASCII stampabili (da 0x20 a 0x7E), senza spazi all'inizio o alla fine.
inline bool threadNomeReteValido(const char* nome) {
  size_t lunghezza = nome ? strlen(nome) : 0;
  if (lunghezza == 0 || lunghezza > THREAD_NOME_RETE_MAX) return false;
  if (nome[0] == ' ' || nome[lunghezza - 1] == ' ') return false;
  for (size_t i = 0; i < lunghezza; i++) {
    unsigned char c = (unsigned char)nome[i];
    if (c < 0x20 || c > 0x7E) return false;
  }
  return true;
}
#endif
