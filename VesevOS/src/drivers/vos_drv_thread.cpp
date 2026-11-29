// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_thread.cpp
// STRATO 1 (Driver): rete Thread sopra OpenThread di ESP-IDF 5.5.5. Contratto e regole in vos_drv_thread.h.
// Avvio come l'esempio examples/openthread/ot_cli (esp_openthread_start con radio nativa, interfaccia esp_netif di OpenThread,
// memoria nella partizione "nvs"), ma senza console, senza CLI e senza avvio automatico.
// Arresto con esp_openthread_stop (components/openthread/src/esp_openthread.cpp): chiede protocollo Thread e IPv6 gia spenti.
#include "vos_drv_thread.h"
#include "vos_drv_thread_int.h"

#if VOS_WITH_THREAD
#include <stdio.h>
#include <string.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <esp_vfs_eventfd.h>
#include <esp_openthread.h>
#include <esp_openthread_lock.h>
#include <esp_openthread_netif_glue.h>
#include <esp_openthread_types.h>
#include <freertos/FreeRTOS.h>
#include <openthread/dataset.h>
#include <openthread/instance.h>
#include <openthread/ip6.h>
#include <openthread/link.h>
#include <openthread/message.h>
#include <openthread/thread.h>
#include <openthread/thread_ftd.h>
#include <openthread/udp.h>
#include <openthread/platform/radio.h>

// Descrittori di eventi: 3 come examples/openthread/ot_cli; con il ponte uno in piu (examples/openthread/ot_br, "border router").
#if VOS_WITH_THREAD_PONTE
#define THREAD_EVENTI 4
#else
#define THREAD_EVENTI 3
#endif

static bool        g_avviata = false;
static bool        g_udpAperto = false;
static otUdpSocket g_udp;

static portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;   // protegge la coda UDP e il contatore
static ThreadUdpMsg g_coda[THREAD_UDP_CODA];
static uint8_t      g_testa = 0;
static uint8_t      g_quante = 0;
static uint32_t     g_perse = 0;

// Configurazione dell'avvio: deve restare valida finche esp_openthread_start ritorna (la legge il task della pila).
static esp_openthread_config_t g_config;

// ---- blocco di OpenThread ----

static otInstance* prendi() {
  if (!g_avviata) return nullptr;
  if (!esp_openthread_lock_acquire(pdMS_TO_TICKS(THREAD_BLOCCO_MS))) return nullptr;
  return esp_openthread_get_instance();
}

static void lascia() { esp_openthread_lock_release(); }

// Per gli altri file del driver Thread (ingresso e finestra, vos_drv_thread_ingresso.cpp): stesso blocco.
otInstance* drvThreadPrendi() { return prendi(); }
void drvThreadLascia() { lascia(); }

// ---- coda UDP ----

static void svuotaCoda() {
  portENTER_CRITICAL(&g_mux);
  g_testa = 0;
  g_quante = 0;
  g_perse = 0;
  portEXIT_CRITICAL(&g_mux);
}

// Gira nel task di OpenThread (blocco gia preso): copia il messaggio fuori dalla sezione critica, poi lo mette in coda.
static void suUdpRicevuto(void* contesto, otMessage* messaggio, const otMessageInfo* info) {
  (void)contesto;
  uint16_t lunghezza = otMessageGetLength(messaggio) - otMessageGetOffset(messaggio);
  if (lunghezza > THREAD_UDP_DATI_MAX) {
    portENTER_CRITICAL(&g_mux);
    g_perse++;
    portEXIT_CRITICAL(&g_mux);
    return;
  }
  ThreadUdpMsg m;
  m.n = otMessageRead(messaggio, otMessageGetOffset(messaggio), m.dati, lunghezza);
  m.porta = info->mPeerPort;
  otIp6AddressToString(&info->mPeerAddr, m.da, sizeof m.da);

  portENTER_CRITICAL(&g_mux);
  if (g_quante < THREAD_UDP_CODA) {
    g_coda[(g_testa + g_quante) % THREAD_UDP_CODA] = m;
    g_quante++;
  } else {
    g_perse++;
  }
  portEXIT_CRITICAL(&g_mux);
}

// ---- avvio e arresto ----

bool drvThreadAvvia() {
  if (g_avviata) return false;
  if (esp_netif_init() != ESP_OK) return false;                   // non fa nulla se la pila TCP/IP e gia avviata
  esp_err_t e = esp_event_loop_create_default();
  if (e != ESP_OK && e != ESP_ERR_INVALID_STATE) return false;    // INVALID_STATE = esiste gia
  esp_vfs_eventfd_config_t eventi = { .max_fds = THREAD_EVENTI };  // interfaccia, coda del task, radio (come ot_cli); + ponte (ot_br)
  e = esp_vfs_eventfd_register(&eventi);
  if (e != ESP_OK && e != ESP_ERR_INVALID_STATE) return false;    // INVALID_STATE = gia registrato da un avvio precedente

  memset(&g_config, 0, sizeof g_config);
  g_config.netif_config = ESP_NETIF_DEFAULT_OPENTHREAD();
  g_config.platform_config.radio_config.radio_mode = RADIO_MODE_NATIVE;
  g_config.platform_config.host_config.host_connection_mode = HOST_CONNECTION_MODE_NONE;
  g_config.platform_config.port_config.storage_partition_name = "nvs";
  g_config.platform_config.port_config.netif_queue_size = 10;
  g_config.platform_config.port_config.task_queue_size = 10;
  if (esp_openthread_start(&g_config) != ESP_OK) return false;
  g_avviata = true;
  svuotaCoda();
  return true;
}

void drvThreadFerma() {
  if (!g_avviata) return;
#if VOS_WITH_THREAD_INGRESSO
  drvThreadIngressoFerma();                                        // un tentativo di ingresso in corso si interrompe
#endif
#if VOS_WITH_THREAD_FINESTRA
  drvThreadFinestraFerma();                                        // la finestra di ingresso si chiude
#endif
#if VOS_WITH_THREAD_PONTE
  drvThreadPonteFerma();                                           // il ponte verso il Wi-Fi si spegne prima della pila
#endif
  drvThreadUdpChiudi();
  drvThreadStacca();
  otInstance* ot = prendi();
  if (ot) {
    otIp6SetEnabled(ot, false);
    lascia();
  }
  if (esp_openthread_stop() == ESP_OK) g_avviata = false;
  svuotaCoda();
}

bool drvThreadAvviata() { return g_avviata; }

// ---- impostazioni ----

bool drvThreadPotenza(int8_t dbm) {
  otInstance* ot = prendi();
  if (!ot) return false;
  bool ok = otPlatRadioSetTransmitPower(ot, dbm) == OT_ERROR_NONE;
  lascia();
  return ok;
}

bool drvThreadCanaliAmmessi(uint32_t maschera) {
  otInstance* ot = prendi();
  if (!ot) return false;
  bool ok = otLinkSetSupportedChannelMask(ot, maschera) == OT_ERROR_NONE;
  lascia();
  return ok;
}

bool drvThreadRouter(bool si) {
  otInstance* ot = prendi();
  if (!ot) return false;
  bool ok = otThreadSetRouterEligible(ot, si) == OT_ERROR_NONE;
  lascia();
  return ok;
}

bool drvThreadCollega() {
  otInstance* ot = prendi();
  if (!ot) return false;
  bool ok = otDatasetIsCommissioned(ot);
  ok = ok && otIp6SetEnabled(ot, true) == OT_ERROR_NONE;
  ok = ok && otThreadSetEnabled(ot, true) == OT_ERROR_NONE;
  lascia();
  return ok;
}

void drvThreadStacca() {
  otInstance* ot = prendi();
  if (!ot) return;
  otThreadSetEnabled(ot, false);
  lascia();
}

// ---- dataset ----

int drvThreadDatasetCanale(const uint8_t* tlv, size_t n) {
  if (!tlv || n == 0 || n > THREAD_DATASET_MAX) return -1;
  otOperationalDatasetTlvs grezzo;
  memcpy(grezzo.mTlvs, tlv, n);
  grezzo.mLength = (uint8_t)n;
  otOperationalDataset ds;
  memset(&ds, 0, sizeof ds);
  if (otDatasetParseTlvs(&grezzo, &ds) != OT_ERROR_NONE) return -1;
  if (!ds.mComponents.mIsChannelPresent) return -1;
  return ds.mChannel;
}

int drvThreadCanaleAttivo() {
  otInstance* ot = prendi();
  if (!ot) return -1;
  otOperationalDataset ds;
  memset(&ds, 0, sizeof ds);
  int canale = -1;
  if (otDatasetGetActive(ot, &ds) == OT_ERROR_NONE && ds.mComponents.mIsChannelPresent) canale = ds.mChannel;
  lascia();
  return canale;
}

bool drvThreadDatasetImposta(const uint8_t* tlv, size_t n) {
  if (!tlv || n == 0 || n > THREAD_DATASET_MAX) return false;
  otOperationalDatasetTlvs grezzo;
  memcpy(grezzo.mTlvs, tlv, n);
  grezzo.mLength = (uint8_t)n;
  otInstance* ot = prendi();
  if (!ot) return false;
  bool ok = otDatasetSetActiveTlvs(ot, &grezzo) == OT_ERROR_NONE;
  lascia();
  memset(&grezzo, 0, sizeof grezzo);                              // il segreto non resta nella pila del task
  return ok;
}

bool drvThreadDatasetLeggi(uint8_t* buf, size_t cap, size_t& n) {
  n = 0;
  otInstance* ot = prendi();
  if (!ot) return false;
  otOperationalDatasetTlvs grezzo;
  bool ok = otDatasetGetActiveTlvs(ot, &grezzo) == OT_ERROR_NONE;
  lascia();
  if (ok && grezzo.mLength <= cap) {
    memcpy(buf, grezzo.mTlvs, grezzo.mLength);
    n = grezzo.mLength;
  } else {
    ok = false;
  }
  memset(&grezzo, 0, sizeof grezzo);
  return ok;
}

// ---- stato ----

ThreadRuolo drvThreadRuolo() {
  otInstance* ot = prendi();
  if (!ot) return THREAD_RUOLO_SPENTO;
  otDeviceRole r = otThreadGetDeviceRole(ot);
  lascia();
  switch (r) {
    case OT_DEVICE_ROLE_DETACHED: return THREAD_RUOLO_STACCATO;
    case OT_DEVICE_ROLE_CHILD:    return THREAD_RUOLO_FIGLIO;
    case OT_DEVICE_ROLE_ROUTER:   return THREAD_RUOLO_ROUTER;
    case OT_DEVICE_ROLE_LEADER:   return THREAD_RUOLO_CAPO;
    default:                      return THREAD_RUOLO_SPENTO;
  }
}

int drvThreadIndirizzi(char (*ind)[THREAD_IND_TESTO], int max) {
  otInstance* ot = prendi();
  if (!ot) return 0;
  int quanti = 0;
  for (const otNetifAddress* a = otIp6GetUnicastAddresses(ot); a && quanti < max; a = a->mNext) {
    if (!a->mValid) continue;
    otIp6AddressToString(&a->mAddress, ind[quanti], THREAD_IND_TESTO);
    quanti++;
  }
  lascia();
  return quanti;
}

bool drvThreadNomeRete(char* out, size_t cap) {
  if (!out || cap == 0) return false;
  out[0] = 0;
  otInstance* ot = prendi();
  if (!ot) return false;
  bool ok = otDatasetIsCommissioned(ot);
  const char* nome = ok ? otThreadGetNetworkName(ot) : nullptr;
  ok = nome && nome[0] && strlen(nome) < cap;
  if (ok) snprintf(out, cap, "%s", nome);
  lascia();
  return ok;
}

// ---- UDP ----

bool drvThreadUdpApri(uint16_t porta) {
  if (g_udpAperto || porta == 0) return false;
  otInstance* ot = prendi();
  if (!ot) return false;
  memset(&g_udp, 0, sizeof g_udp);
  otSockAddr nome;
  memset(&nome, 0, sizeof nome);
  nome.mPort = porta;
  bool ok = otUdpOpen(ot, &g_udp, suUdpRicevuto, nullptr) == OT_ERROR_NONE;
  if (ok && otUdpBind(ot, &g_udp, &nome, OT_NETIF_THREAD_INTERNAL) != OT_ERROR_NONE) {
    otUdpClose(ot, &g_udp);
    ok = false;
  }
  lascia();
  if (ok) {
    g_udpAperto = true;
    svuotaCoda();
  }
  return ok;
}

void drvThreadUdpChiudi() {
  if (!g_udpAperto) return;
  otInstance* ot = prendi();
  if (!ot) return;
  otUdpClose(ot, &g_udp);
  lascia();
  g_udpAperto = false;
  svuotaCoda();
}

bool drvThreadUdpInvia(const char* indirizzo, uint16_t porta, const uint8_t* dati, size_t n) {
  if (!g_udpAperto || !indirizzo || porta == 0 || !dati || n == 0 || n > THREAD_UDP_DATI_MAX) return false;
  otMessageInfo info;
  memset(&info, 0, sizeof info);
  if (otIp6AddressFromString(indirizzo, &info.mPeerAddr) != OT_ERROR_NONE) return false;
  info.mPeerPort = porta;

  otInstance* ot = prendi();
  if (!ot) return false;
  bool ok = false;
  otMessage* m = otUdpNewMessage(ot, nullptr);                     // nullptr = sicurezza di collegamento accesa, priorita normale
  if (m && otMessageAppend(m, dati, (uint16_t)n) == OT_ERROR_NONE) {
    ok = otUdpSend(ot, &g_udp, m, &info) == OT_ERROR_NONE;
    if (ok) m = nullptr;                                           // inviato: il messaggio ora e di OpenThread
  }
  if (m) otMessageFree(m);
  lascia();
  return ok;
}

bool drvThreadUdpRicevi(ThreadUdpMsg& m) {
  bool preso = false;
  portENTER_CRITICAL(&g_mux);
  if (g_quante > 0) {
    m = g_coda[g_testa];
    g_testa = (g_testa + 1) % THREAD_UDP_CODA;
    g_quante--;
    preso = true;
  }
  portEXIT_CRITICAL(&g_mux);
  return preso;
}

uint32_t drvThreadUdpPerse() {
  portENTER_CRITICAL(&g_mux);
  uint32_t n = g_perse;
  portEXIT_CRITICAL(&g_mux);
  return n;
}
#endif
