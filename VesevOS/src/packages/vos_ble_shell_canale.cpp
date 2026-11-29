// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_ble_shell_canale.cpp
// STRATO 6 (packages): shell via Bluetooth, parte "canale": il servizio GATT con gli UUID di VesevOS e le due code di testo.
//   ingresso: la riempie il task Bluetooth (scritture del telefono), la svuota l'interfaccia (bleShellLeggi); tetto fisso, niente heap;
//   uscita:   la riempie l'interfaccia (bleShellScrivi), la svuota shellCanaleTick a pezzi grandi quanto il pacchetto del telefono.
// Le code hanno un loro blocco breve (portMUX): il task Bluetooth non deve mai aspettare il blocco del Bluetooth.
#include "vos_ble_shell.h"
#include "vos_ble_shell_int.h"
#include <stdlib.h>
#include <freertos/FreeRTOS.h>                         // portMUX_TYPE

#if VOS_WITH_BLE_SERIALE
using namespace vosble;

// UUID a 128 bit del terminale: scritti SOLO qui. Schema UART-over-GATT standard di fatto (decisione dell'utente del 26/11/2026),
// vedi .claude/skills/esp-idf-espressif/fonti/seriale-via-ble.md: cosi un client generico funziona. Testo a righe, fine riga "\r\n".
#define UUID_SERVIZIO  "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define UUID_RICEVI    "6e400002-b5a3-f393-e0a9-e50e24dcca9e"   // RX: il telefono scrive (con o senza risposta)
#define UUID_INVIA     "6e400003-b5a3-f393-e0a9-e50e24dcca9e"   // TX: la scheda notifica
#define CAR_RICEVI     0
#define CAR_INVIA      1

#define INGRESSO_MAX   512                              // byte in attesa di essere letti (una riga e piu)
#define USCITA_MAX     4096                             // byte in attesa di partire verso il telefono
#define PEZZI_PER_GIRO 8                                // notifiche al massimo per ogni giro del ciclo principale

static_assert(BLE_SHELL_INDIRIZZO == BLE_INDIRIZZO_TEXT, "stessa misura degli indirizzi del driver");

static portMUX_TYPE g_codaMux = portMUX_INITIALIZER_UNLOCKED;
static char     g_in[INGRESSO_MAX];
static uint16_t g_inTesta = 0, g_inN = 0;
static char*    g_out = nullptr;                        // allocata solo con la radio accesa
static uint16_t g_outTesta = 0, g_outN = 0;
static volatile bool     g_persi = false;
static volatile uint32_t g_collegamento = 0;            // numero del collegamento in corso (0 = nessuno)
static uint32_t g_contatore = 0;

static void svuotaCode() {
  portENTER_CRITICAL(&g_codaMux);
  g_inTesta = 0; g_inN = 0;
  g_outTesta = 0; g_outN = 0;
  portEXIT_CRITICAL(&g_codaMux);
}

// ---- callback del driver (task Bluetooth): solo copiare, niente attese ----
static void suScrittura(uint8_t idx, const uint8_t* d, uint16_t n) {
  if (idx != CAR_RICEVI || !d) return;
  portENTER_CRITICAL(&g_codaMux);
  for (uint16_t i = 0; i < n; i++) {
    if (g_inN >= INGRESSO_MAX) { g_persi = true; break; }     // coda piena: il resto si perde (mai oltre il buffer)
    g_in[(g_inTesta + g_inN) % INGRESSO_MAX] = (char)d[i];
    g_inN++;
  }
  portEXIT_CRITICAL(&g_codaMux);
}

static volatile bool g_nuoviOk = false, g_nuoviNo = false;
static void suNuovo(bool accettato) {
  if (accettato) g_nuoviOk = true;
  else g_nuoviNo = true;
}

static void suCollegamento(bool su) {
  svuotaCode();
  if (su) {
    g_contatore++;
    if (!g_contatore) g_contatore = 1;
    g_collegamento = g_contatore;
  } else {
    g_collegamento = 0;
  }
  onLinkEvent(su);
}

void vosble::shellCanaleConfigura(BleDrvConfig& dc) {
  BleServiceDef& s = dc.svc;
  snprintf(s.uuid, sizeof s.uuid, "%s", UUID_SERVIZIO);
  s.n = 2;
  snprintf(s.ch[CAR_RICEVI].uuid, sizeof s.ch[CAR_RICEVI].uuid, "%s", UUID_RICEVI);
  s.ch[CAR_RICEVI].props = BLE_PROP_WRITE | BLE_PROP_WRITE_NR;
  snprintf(s.ch[CAR_INVIA].uuid, sizeof s.ch[CAR_INVIA].uuid, "%s", UUID_INVIA);
  s.ch[CAR_INVIA].props = BLE_PROP_NOTIFY;
  dc.ev.onWrite = suScrittura;
  dc.ev.onRead = nullptr;
  dc.ev.onLink = suCollegamento;
  dc.ev.onLocked = nullptr;                             // il blocco lo legge bleTick (drvBleLocked)
  dc.ev.onNuovo = suNuovo;
}

// Esiti degli abbinamenti nuovi: li segna il task Bluetooth, qui (ciclo principale) vanno nel registro di sicurezza.
static void registraNuovi() {
  if (g_nuoviOk) {
    g_nuoviOk = false;
    vlog("BLE: nuovo telefono abbinato alla shell");
    auditEvent(AUD_INFO, "shell-ble", tr("Shell Bluetooth: nuovo telefono abbinato"));
  }
  if (g_nuoviNo) {
    g_nuoviNo = false;
    vlog("BLE: telefono nuovo rifiutato (finestra di abbinamento chiusa)");
    auditEvent(AUD_INFO, "shell-ble", tr("Shell Bluetooth: telefono nuovo rifiutato (finestra di abbinamento chiusa)"));
  }
}

void vosble::shellCanaleApri() {
  svuotaCode();
  if (!g_out) g_out = (char*)malloc(USCITA_MAX);       // senza memoria la shell resta muta: lo dice il registro
  if (!g_out) vlog("BLE: shell senza memoria per la coda di uscita");
  g_collegamento = 0;
}

void vosble::shellCanaleChiudi() {
  portENTER_CRITICAL(&g_codaMux);
  char* vecchia = g_out;
  g_out = nullptr;
  g_inTesta = 0; g_inN = 0;
  g_outTesta = 0; g_outN = 0;
  portEXIT_CRITICAL(&g_codaMux);
  free(vecchia);
  g_collegamento = 0;
}

// Copia il prossimo pezzo dell'uscita (senza toglierlo dalla coda): al massimo cap byte, solo la parte contigua.
static uint16_t prossimoPezzo(uint8_t* pezzo, uint16_t cap) {
  portENTER_CRITICAL(&g_codaMux);
  uint16_t n = 0;
  if (g_out && g_outN) {
    uint16_t contigui = (uint16_t)(USCITA_MAX - g_outTesta);
    n = g_outN < contigui ? g_outN : contigui;
    if (n > cap) n = cap;
    memcpy(pezzo, g_out + g_outTesta, n);
  }
  portEXIT_CRITICAL(&g_codaMux);
  return n;
}

static void togliPezzo(uint16_t n) {
  portENTER_CRITICAL(&g_codaMux);
  if (n > g_outN) n = g_outN;
  g_outTesta = (uint16_t)((g_outTesta + n) % USCITA_MAX);
  g_outN = (uint16_t)(g_outN - n);
  portEXIT_CRITICAL(&g_codaMux);
}

void vosble::shellCanaleTick() {
  registraNuovi();
  if (!g_conn) { svuotaCode(); return; }
  if (!drvBleSecure()) return;
  uint16_t mtu = drvBleMtu();
  if (mtu < 4) return;
  uint16_t cap = (uint16_t)(mtu - 3);                   // un valore piu lungo del pacchetto verrebbe tagliato
  if (cap > BLE_VALUE_MAX) cap = BLE_VALUE_MAX;
  uint8_t pezzo[BLE_VALUE_MAX];
  for (int giro = 0; giro < PEZZI_PER_GIRO; giro++) {
    uint16_t n = prossimoPezzo(pezzo, cap);
    if (!n) return;
    if (drvBleNotify(CAR_INVIA, pezzo, n) != BLE_OK) return;   // troppo veloce o telefono non iscritto: si riprova al prossimo giro
    togliPezzo(n);
  }
}

// ---- per l'interfaccia (ciclo principale) ----
uint32_t bleShellCollegamento() { return g_collegamento; }

size_t bleShellLeggi(char* out, size_t cap) {
  size_t n = 0;
  portENTER_CRITICAL(&g_codaMux);
  while (n < cap && g_inN) {
    out[n++] = g_in[g_inTesta];
    g_inTesta = (uint16_t)((g_inTesta + 1) % INGRESSO_MAX);
    g_inN--;
  }
  portEXIT_CRITICAL(&g_codaMux);
  return n;
}

void bleShellScrivi(const char* d, size_t n) {
  if (!d) return;
  portENTER_CRITICAL(&g_codaMux);
  for (size_t i = 0; i < n; i++) {
    if (!g_out || g_outN >= USCITA_MAX) { g_persi = true; break; }   // coda piena (o radio spenta): il resto si perde
    g_out[(g_outTesta + g_outN) % USCITA_MAX] = d[i];
    g_outN++;
  }
  portEXIT_CRITICAL(&g_codaMux);
}

size_t bleShellSpazio() {
  portENTER_CRITICAL(&g_codaMux);
  size_t libero = g_out ? (size_t)(USCITA_MAX - g_outN) : 0;
  portEXIT_CRITICAL(&g_codaMux);
  return libero;
}

// Un comando con tanto testo (help, cat): si manda una parte al telefono e si aspetta un poco, invece di perderlo.
// Al massimo ms millisecondi, a passi di 20 ms: il ciclo principale resta fermo come quando la seriale e lenta.
uint32_t bleShellAttendiSpazio(uint32_t ms) {
  uint32_t inizio = drvMillis();
  while (bleShellSpazio() < USCITA_MAX / 2 && drvMillis() - inizio < ms) {
    {
      VosLock lk(g_mx);
      if (!isShell() || g_phase != UP || !g_conn) break;
      shellCanaleTick();
    }
    drvDelayMs(20);
  }
  return drvMillis() - inizio;
}

uint32_t bleShellOraMs() { return drvMillis(); }

bool bleShellPersi() {
  bool p = g_persi;
  g_persi = false;
  return p;
}
#endif
