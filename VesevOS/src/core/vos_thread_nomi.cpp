// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_thread_nomi.cpp
// STRATO 2 (core): nomi locali dei dispositivi della rete Thread. Regole in vos_thread_nomi.h.
#include "vos_thread_nomi.h"
#include "vos_common.h"   // VOS_WITH_THREAD_RETE

#if VOS_WITH_THREAD_RETE
#include <stdio.h>
#include <string.h>
#include "vos_alias.h"

namespace {

struct Voce {
  char ext[THREAD_EXT_HEX];
  char nome[THREAD_NOME_MAX + 1];
};

Voce g_voci[THREAD_NOMI_MAX];   // circa 680 byte, solo su C6 e H2
int  g_n = 0;

int cerca(const char* hex) {
  for (int i = 0; i < g_n; i++) {
    if (!strcmp(g_voci[i].ext, hex)) return i;
  }
  return -1;
}

void togliIndice(int i) {
  for (int k = i; k < g_n - 1; k++) g_voci[k] = g_voci[k + 1];
  g_n--;
}

}  // namespace

bool threadExtValido(const char* hex) {
  if (!hex || strlen(hex) != THREAD_EXT_HEX - 1) return false;
  for (const char* p = hex; *p; p++) {
    bool cifra = *p >= '0' && *p <= '9';
    bool lettera = *p >= 'a' && *p <= 'f';
    if (!cifra && !lettera) return false;
  }
  return true;
}

void threadExtInHex(const uint8_t* ext, char* out) {
  for (int i = 0; i < 8; i++) snprintf(out + i * 2, 3, "%02x", ext[i]);
  out[THREAD_EXT_HEX - 1] = 0;
}

const char* threadNome(const char* hex) {
  int i = hex ? cerca(hex) : -1;
  return i < 0 ? "" : g_voci[i].nome;
}

ThreadNomeErr threadNomeMetti(const char* hex, const char* nome) {
  if (!threadExtValido(hex)) return THREAD_NOME_INDIRIZZO;
  if (!nome || aliasTestoCheck(nome, THREAD_NOME_MAX) != ALIAS_OK) return THREAD_NOME_TESTO;
  int i = cerca(hex);
  if (!nome[0]) {
    if (i >= 0) togliIndice(i);
    return THREAD_NOME_OK;
  }
  if (i < 0) {
    if (g_n >= THREAD_NOMI_MAX) return THREAD_NOME_PIENO;
    i = g_n++;
    snprintf(g_voci[i].ext, sizeof g_voci[i].ext, "%s", hex);
  }
  snprintf(g_voci[i].nome, sizeof g_voci[i].nome, "%s", nome);
  return THREAD_NOME_OK;
}

int  threadNomiConta() { return g_n; }
void threadNomiAzzera() { g_n = 0; }
void threadNomiImportaInizio() { g_n = 0; }

bool threadNomiImportaChiave(std::string_view chiave, std::string_view valore) {
  if (chiave.substr(0, 5) != "nome.") return false;
  std::string_view ext = chiave.substr(5);
  if (ext.size() != THREAD_EXT_HEX - 1 || valore.size() > THREAD_NOME_MAX) return false;
  char hex[THREAD_EXT_HEX];
  char nome[THREAD_NOME_MAX + 1];
  memcpy(hex, ext.data(), ext.size());
  hex[ext.size()] = 0;
  memcpy(nome, valore.data(), valore.size());
  nome[valore.size()] = 0;
  return nome[0] && threadNomeMetti(hex, nome) == THREAD_NOME_OK;
}

void threadNomiEsporta(void (*scrivi)(void* ctx, const char* chiave, const char* valore), void* ctx) {
  for (int i = 0; i < g_n; i++) {
    char k[THREAD_EXT_HEX + 8];
    snprintf(k, sizeof k, "nome.%s", g_voci[i].ext);
    scrivi(ctx, k, g_voci[i].nome);
  }
}
#endif
