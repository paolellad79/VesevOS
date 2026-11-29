// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_radio154.cpp
// STRATO 2 (core): politica della radio IEEE 802.15.4. Regole in vos_radio154.h; la radio sta in drivers/vos_drv_radio154.
#include "vos_radio154.h"

#if VOS_WITH_802154
#include <stdio.h>
#include <string.h>
#include "vos_lock.h"
#include "vos_config.h"
#include "vos_region.h"
#include "vos_i18n.h"
#include "vos_log.h"
#include "vos_audit.h"

#define RADIO154_PROPRIETARIO_MAX 24       // come il Bluetooth (BLE_OWNER_MAX)

static VosMutex g_mx;
static char     g_proprietario[RADIO154_PROPRIETARIO_MAX + 1] = "";
static bool     g_riservata = false;       // il proprietario e una pila (Thread): la radio grezza resta spenta

void radio154Init() { g_mx.init(); }

int radio154CanaleMassimo() {
  return regionChannels() >= 13 ? 26 : 24;
}

int radio154PotenzaMassima() {
  int massimo = regionMaxDbm();
  if (massimo > RADIO154_DBM_MAX) massimo = RADIO154_DBM_MAX;
  return massimo;
}

static bool canaleAmmesso(int canale, ErrBuf& err) {
  if (canale >= RADIO154_CANALE_MIN && canale <= radio154CanaleMassimo()) return true;
  err.setf(tr("Canale 802.15.4 non ammesso: da 11 a %d nel paese scelto"), radio154CanaleMassimo());
  return false;
}

static bool potenzaAmmessa(int dbm, ErrBuf& err) {
  if (dbm >= RADIO154_DBM_MIN && dbm <= radio154PotenzaMassima()) return true;
  err.setf(tr("Potenza 802.15.4 non ammessa: da %d a %d dBm nel paese scelto"), RADIO154_DBM_MIN, radio154PotenzaMassima());
  return false;
}

// Il chiamante e il proprietario? (radio presa e stesso nome)
static bool eProprietario(const char* proprietario, ErrBuf& err) {
  if (!proprietario || !proprietario[0]) {
    err = tr("Radio 802.15.4: solo un programma con il permesso puo usarla");
    return false;
  }
  if (!g_proprietario[0] || !drvRadio154Acceso()) {
    err = tr("Radio 802.15.4 spenta");
    return false;
  }
  if (strcmp(g_proprietario, proprietario) != 0) {
    err.setf(tr("Radio 802.15.4 gia in uso dal programma %s"), g_proprietario);
    return false;
  }
  return true;
}

static void rilascia(const char* motivo) {
  if (g_riservata) return;                 // la pila la spegne il suo modulo, poi chiama radio154Libera
  if (!drvRadio154Acceso() && !g_proprietario[0]) return;
  char chi[RADIO154_PROPRIETARIO_MAX + 1];
  snprintf(chi, sizeof chi, "%s", g_proprietario);
  drvRadio154Spegni();
  g_proprietario[0] = 0;
  vlog("802.15.4: spenta (%s)", motivo);
  auditEvent(AUD_INFO, "radio154", trf("Radio 802.15.4 spenta (programma %s)", chi).c_str());
}

bool radio154Accendi(const char* proprietario, int canale, int dbm, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!proprietario || !proprietario[0] || strlen(proprietario) > RADIO154_PROPRIETARIO_MAX) {
    err = tr("Radio 802.15.4: solo un programma con il permesso puo usarla");
    return false;
  }
  if (g_proprietario[0]) {
    if (strcmp(g_proprietario, proprietario) == 0) err = tr("Radio 802.15.4 gia accesa");
    else err.setf(tr("Radio 802.15.4 gia in uso dal programma %s"), g_proprietario);
    return false;
  }
  if (cfgRadioNo(RB_THREAD, err)) return false;      // modo aereo o rfkill (la 802.15.4 e la radio di Thread)
  if (!canaleAmmesso(canale, err) || !potenzaAmmessa(dbm, err)) return false;

  if (!drvRadio154Accendi((uint8_t)canale, (int8_t)dbm)) {
    err = tr("Radio 802.15.4: accensione non riuscita");
    vlog("802.15.4: accensione non riuscita");
    return false;
  }
  snprintf(g_proprietario, sizeof g_proprietario, "%s", proprietario);
  vlog("802.15.4: accesa dal programma %s (canale %d, %d dBm)", g_proprietario, canale, dbm);
  auditEvent(AUD_INFO, "radio154", trf("Radio 802.15.4 accesa dal programma %s", g_proprietario).c_str());
  return true;
}

bool radio154Spegni(const char* proprietario, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!g_proprietario[0]) return true;                 // gia spenta
  if (!eProprietario(proprietario, err)) return false;
  rilascia("richiesto dal programma");
  return true;
}

bool radio154Canale(const char* proprietario, int canale, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!eProprietario(proprietario, err) || !canaleAmmesso(canale, err)) return false;
  if (!drvRadio154Canale((uint8_t)canale)) {
    err = tr("Radio 802.15.4: operazione non riuscita");
    return false;
  }
  return true;
}

bool radio154Potenza(const char* proprietario, int dbm, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!eProprietario(proprietario, err) || !potenzaAmmessa(dbm, err)) return false;
  if (!drvRadio154Potenza((int8_t)dbm)) {
    err = tr("Radio 802.15.4: operazione non riuscita");
    return false;
  }
  return true;
}

bool radio154Invia(const char* proprietario, const uint8_t* dati, size_t n, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!eProprietario(proprietario, err)) return false;
  if (!dati || n == 0 || n > RADIO154_DATI_MAX) {
    err.setf(tr("Radio 802.15.4: trama da 1 a %d byte"), RADIO154_DATI_MAX);
    return false;
  }
  if (!drvRadio154Invia(dati, n)) {
    err = tr("Radio 802.15.4: invio non riuscito o precedente ancora in corso");
    return false;
  }
  return true;
}

Radio154Esito radio154EsitoInvio() { return drvRadio154EsitoInvio(); }

bool radio154Ricevi(const char* proprietario, Radio154Trama& t) {
  VosLock lk(g_mx);
  ErrBuf err;
  if (!eProprietario(proprietario, err)) return false;
  return drvRadio154Ricevi(t);
}

bool radio154Acceso() { return drvRadio154Acceso(); }

void radio154Ferma() {
  VosLock lk(g_mx);
  rilascia("forzato");
}

bool radio154Riserva(const char* proprietario, ErrBuf& err) {
  VosLock lk(g_mx);
  if (!proprietario || !proprietario[0] || strlen(proprietario) > RADIO154_PROPRIETARIO_MAX) {
    err = tr("Radio 802.15.4: solo un programma con il permesso puo usarla");
    return false;
  }
  if (g_proprietario[0]) {
    err.setf(tr("Radio 802.15.4 gia in uso dal programma %s"), g_proprietario);
    return false;
  }
  snprintf(g_proprietario, sizeof g_proprietario, "%s", proprietario);
  g_riservata = true;
  vlog("802.15.4: riservata a %s", g_proprietario);
  return true;
}

void radio154Libera(const char* proprietario) {
  VosLock lk(g_mx);
  if (!g_riservata || !proprietario || strcmp(g_proprietario, proprietario) != 0) return;
  g_riservata = false;
  g_proprietario[0] = 0;
  vlog("802.15.4: riserva tolta (%s)", proprietario);
}
#endif
