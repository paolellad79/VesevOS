// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_radio154.h
// STRATO 1 (Driver): l'unico file che conosce la radio IEEE 802.15.4 di ESP-IDF (esp_ieee802154.h). Offre solo PRIMITIVE:
//   accendi/spegni, stato, canale, potenza, invio di una trama grezza, ricezione con una coda corta.
// NON conosce il paese, i limiti di legge, i programmi o i permessi: li controlla chi lo usa (core/vos_radio154).
// Spenta di fabbrica: niente parte all'avvio. Esiste solo con VOS_WITH_802154 = 1 (oggi solo l'H2).
//
// TRAMA: i byte dati sono intestazione MAC + contenuto, SENZA i 2 byte di controllo (FCS): li calcola e li aggiunge la radio.
// RICEZIONE in modo promiscuo (tutte le trame valide, senza filtro di indirizzo e senza risposta ACK automatica).
// Le trame arrivano da un'interruzione: si copiano (lunghezza controllata) in una coda di RADIO154_CODA posti; se e piena si scartano e si contano.
// CONCORRENZA: le funzioni vanno chiamate da un solo task alla volta (lo garantisce il blocco di core/vos_radio154).
// Errata ESP32-H2 802.15.4-9538 (revisioni v0.0 e v0.1): su alcuni canali la potenza reale puo essere un po piu bassa del previsto;
// nessun rimedio software, corretto nella v1.2. Non cambia i limiti: si trasmette al massimo cio che si chiede.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "../boards/vos_packages.h"

#if VOS_WITH_802154
#define RADIO154_CANALE_MIN  11            // canali IEEE 802.15.4 a 2,4 GHz: 11-26 (2405-2480 MHz, passo 5 MHz)
#define RADIO154_CANALE_MAX  26
#define RADIO154_DATI_MAX    125           // 127 byte di trama meno i 2 di controllo (FCS)
#define RADIO154_DBM_MIN     (-24)         // datasheet ESP32-H2, tabella 5-7: da -24 a 20 dBm
#define RADIO154_DBM_MAX     20
#define RADIO154_CODA        4             // trame ricevute in attesa di essere lette

struct Radio154Trama {
  uint8_t n;                               // byte validi in dati (0-RADIO154_DATI_MAX)
  uint8_t canale;
  int8_t  rssi;                            // dBm
  uint8_t lqi;
  uint8_t dati[RADIO154_DATI_MAX];
};

enum Radio154Esito : uint8_t {
  R154_ESITO_NESSUNO = 0,                  // nessun invio da quando e accesa
  R154_ESITO_IN_CORSO,
  R154_ESITO_OK,
  R154_ESITO_FALLITO                       // canale occupato, nessun ACK, interrotto
};

bool          drvRadio154Accendi(uint8_t canale, int8_t dbm);   // false: valori fuori dai limiti del chip o la radio non parte
void          drvRadio154Spegni();                              // spegne e svuota la coda
bool          drvRadio154Acceso();
bool          drvRadio154Canale(uint8_t canale);                // radio accesa, canale 11-26
bool          drvRadio154Potenza(int8_t dbm);                   // radio accesa, -24..20 dBm (i limiti del paese li mette chi chiama)
bool          drvRadio154Invia(const uint8_t* dati, size_t n);  // false: spenta, invio precedente in corso, n fuori da 1..RADIO154_DATI_MAX
Radio154Esito drvRadio154EsitoInvio();
bool          drvRadio154Ricevi(Radio154Trama& t);              // false: coda vuota
uint32_t      drvRadio154Perse();                               // trame scartate per coda piena da quando e accesa
#endif
