// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_radio154.cpp
// STRATO 1 (Driver): radio IEEE 802.15.4 sopra esp_ieee802154.h (ESP-IDF 5.5.5). Contratto e regole in vos_drv_radio154.h.
// Le tre funzioni di evento girano in INTERRUZIONE: niente allocazioni, niente log, niente attese; solo copia nella coda
// sotto uno spinlock (portENTER_CRITICAL_SAFE: vale sia in interruzione sia nel task, perche esp_ieee802154_transmit puo
// chiamare l'evento di errore subito, dal task che trasmette).
#include "vos_drv_radio154.h"

#if VOS_WITH_802154
#include <string.h>
#include <esp_attr.h>
#include <esp_ieee802154.h>
#include <freertos/FreeRTOS.h>

static portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;   // protegge coda, esito e contatore

static bool          g_acceso = false;
static Radio154Trama g_coda[RADIO154_CODA];
static uint8_t       g_testa = 0;          // prossima da leggere
static uint8_t       g_quante = 0;         // trame in coda
static uint32_t      g_perse = 0;
static volatile Radio154Esito g_esito = R154_ESITO_NESSUNO;
static uint8_t       g_tx[1 + RADIO154_DATI_MAX];          // [lunghezza][dati]: resta valida finche la radio trasmette

static bool canaleValido(uint8_t c) { return c >= RADIO154_CANALE_MIN && c <= RADIO154_CANALE_MAX; }
static bool potenzaValida(int8_t d) { return d >= RADIO154_DBM_MIN && d <= RADIO154_DBM_MAX; }

// ---- eventi della radio (interruzione) ----

// frame[0] = lunghezza della trama ricevuta, compresi i 2 byte finali (al posto del controllo la radio mette RSSI e LQI).
static void IRAM_ATTR suRicevuta(uint8_t* frame, esp_ieee802154_frame_info_t* info) {
  uint8_t lunghezza = frame[0];
  if (lunghezza >= 2 && lunghezza <= RADIO154_DATI_MAX + 2) {
    uint8_t n = lunghezza - 2;
    portENTER_CRITICAL_SAFE(&g_mux);
    if (g_quante < RADIO154_CODA) {
      Radio154Trama& t = g_coda[(g_testa + g_quante) % RADIO154_CODA];
      t.n = n;
      t.canale = info ? info->channel : 0;
      t.rssi = info ? info->rssi : 0;
      t.lqi = info ? info->lqi : 0;
      memcpy(t.dati, frame + 1, n);
      g_quante++;
    } else {
      g_perse++;
    }
    portEXIT_CRITICAL_SAFE(&g_mux);
  }
  esp_ieee802154_receive_handle_done(frame);     // il buffer torna alla radio in ogni caso
}

static void IRAM_ATTR suInviata(const uint8_t* frame, const uint8_t* ack, esp_ieee802154_frame_info_t* info) {
  (void)frame;
  (void)info;
  g_esito = R154_ESITO_OK;
  if (ack) esp_ieee802154_receive_handle_done(ack);   // la risposta ACK occupa un buffer di ricezione: va restituito
}

static void IRAM_ATTR suFallita(const uint8_t* frame, esp_ieee802154_tx_error_t errore) {
  (void)frame;
  (void)errore;
  g_esito = R154_ESITO_FALLITO;
}

// ---- comandi (task) ----

static void svuota() {
  portENTER_CRITICAL_SAFE(&g_mux);
  g_testa = 0;
  g_quante = 0;
  g_perse = 0;
  g_esito = R154_ESITO_NESSUNO;
  portEXIT_CRITICAL_SAFE(&g_mux);
}

bool drvRadio154Accendi(uint8_t canale, int8_t dbm) {
  if (g_acceso) return false;
  if (!canaleValido(canale) || !potenzaValida(dbm)) return false;
  svuota();

  esp_ieee802154_event_cb_list_t eventi;
  memset(&eventi, 0, sizeof eventi);
  eventi.rx_done_cb = suRicevuta;
  eventi.tx_done_cb = suInviata;
  eventi.tx_failed_cb = suFallita;
  if (esp_ieee802154_event_callback_list_register(eventi) != ESP_OK) return false;   // solo a radio spenta (guida dell'header)

  if (esp_ieee802154_enable() != ESP_OK) {
    esp_ieee802154_event_callback_list_unregister();
    return false;
  }
  g_acceso = true;

  // Potenza e canale PRIMA di ascoltare o trasmettere.
  bool ok = esp_ieee802154_set_txpower(dbm) == ESP_OK;
  ok = ok && esp_ieee802154_set_channel(canale) == ESP_OK;
  ok = ok && esp_ieee802154_set_promiscuous(true) == ESP_OK;
  ok = ok && esp_ieee802154_set_rx_when_idle(true) == ESP_OK;   // dopo ogni invio torna ad ascoltare
  ok = ok && esp_ieee802154_receive() == ESP_OK;
  if (!ok) {
    drvRadio154Spegni();
    return false;
  }
  return true;
}

void drvRadio154Spegni() {
  if (!g_acceso) return;
  esp_ieee802154_disable();
  esp_ieee802154_event_callback_list_unregister();   // dopo disable, come chiede l'header
  g_acceso = false;
  svuota();
}

bool drvRadio154Acceso() { return g_acceso; }

bool drvRadio154Canale(uint8_t canale) {
  if (!g_acceso || !canaleValido(canale)) return false;
  return esp_ieee802154_set_channel(canale) == ESP_OK;
}

bool drvRadio154Potenza(int8_t dbm) {
  if (!g_acceso || !potenzaValida(dbm)) return false;
  return esp_ieee802154_set_txpower(dbm) == ESP_OK;
}

bool drvRadio154Invia(const uint8_t* dati, size_t n) {
  if (!g_acceso || !dati || n == 0 || n > RADIO154_DATI_MAX) return false;
  if (g_esito == R154_ESITO_IN_CORSO) return false;   // g_tx e ancora in uso dalla radio

  g_tx[0] = (uint8_t)(n + 2);                        // la lunghezza comprende i 2 byte di controllo aggiunti dalla radio
  memcpy(g_tx + 1, dati, n);
  g_esito = R154_ESITO_IN_CORSO;
  if (esp_ieee802154_transmit(g_tx, true) != ESP_OK) {   // true = ascolta prima di trasmettere (CCA)
    g_esito = R154_ESITO_FALLITO;
    return false;
  }
  return true;
}

Radio154Esito drvRadio154EsitoInvio() { return g_esito; }

bool drvRadio154Ricevi(Radio154Trama& t) {
  bool presa = false;
  portENTER_CRITICAL_SAFE(&g_mux);
  if (g_quante > 0) {
    t = g_coda[g_testa];
    g_testa = (g_testa + 1) % RADIO154_CODA;
    g_quante--;
    presa = true;
  }
  portEXIT_CRITICAL_SAFE(&g_mux);
  return presa;
}

uint32_t drvRadio154Perse() {
  portENTER_CRITICAL_SAFE(&g_mux);
  uint32_t n = g_perse;
  portEXIT_CRITICAL_SAFE(&g_mux);
  return n;
}
#endif
