// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_net_aereo.cpp
// Modalita aereo: scelta, testo e scadenza. Spostato da vos_net.cpp il 28/11/2026 (limite di 500 righe), stesso comportamento.
// La radio la spegne e la riaccende solo il task di rete (vos_net.cpp), che legge qui le richieste.
#include "vos_net.h"
#include "vos_net_int.h"
#include <time.h>

static volatile bool g_airReq = false, g_airOffReq = false;
bool netAirplane() { return cfg.airOn; }

bool netAereoRichiesto() {
  bool r = g_airReq;
  g_airReq = false;
  return r;
}

bool netAereoFinito() {
  bool r = g_airOffReq;
  g_airOffReq = false;
  return r;
}

bool netAirplaneOn(int ex, uint32_t param, ErrBuf& err) {
  if (ex < 0 || ex > 3) { err = tr("Modo di uscita non valido"); return false; }
  if (ex == 1 && (param < 10 || param > 7UL * 86400UL)) { err = tr("Tempo da 10 secondi a 7 giorni"); return false; }
  if (ex == 2 && param > 1439) { err = tr("Orario non valido"); return false; }
  cfg.airExit = ex; cfg.airAt = (ex == 2) ? param : 0;
  time_t now = time(NULL);
  cfg.airUntil = (ex == 1) ? (now > 1700000000 ? (uint32_t)now + param : (uint32_t)(drvMillis() / 1000) + param) : 0;
  cfg.airOn = 1;
  cfgSave();
  g_airReq = true;
  static const char* const EX[] = {"al prossimo avvio", "dopo un tempo", "a un orario", "solo a mano"};
  vlog("NET: modalita aereo ATTIVA (riattivazione: %s)", EX[ex]);
  return true;
}

void netAirplaneOff(const char* why) {
  if (!cfg.airOn) return;
  cfg.airOn = 0; cfgSave();
  g_airOffReq = true;
  vlog("NET: modalita aereo spenta (%s)", why);
}

std::string netAirplaneText() {
  if (!cfg.airOn) return tr("Modalita aereo: spenta");
  char w[64];
  if (cfg.airExit == 0) snprintf(w, sizeof(w), "%s", tr("al prossimo avvio"));
  else if (cfg.airExit == 1) {
    time_t now = time(NULL);
    long left = (cfg.airUntil > 1700000000UL) ? (long)cfg.airUntil - (long)now : (long)cfg.airUntil - (long)(drvMillis() / 1000);
    snprintf(w, sizeof(w), tr("tra %ld s"), left < 0 ? 0L : left);
  } else if (cfg.airExit == 2) {
    char b[12]; timeFmtMinutes(cfg.airAt, b, sizeof(b));
    snprintf(w, sizeof(w), tr("alle %s"), b);
  }
  else snprintf(w, sizeof(w), "%s", tr("solo a mano"));
  StrText t(256);
  t.buf().addf(tr("Modalita aereo: ATTIVA (finisce %s; per uscire prima: 'airplane off' dalla seriale)"), w);
  return t.take();
}

// controllo ogni secondo: e ora di riaccendere?
void netAereoControlla() {
  if (!cfg.airOn) return;
  time_t now = time(NULL);
  if (cfg.airExit == 1) {
    bool due = (cfg.airUntil > 1700000000UL) ? ((uint32_t)now >= cfg.airUntil) : ((uint32_t)(drvMillis() / 1000) >= cfg.airUntil);
    if (due) netAirplaneOff("tempo scaduto");
  } else if (cfg.airExit == 2 && now > 1700000000) {
    struct tm t; localtime_r(&now, &t);
    if ((uint16_t)(t.tm_hour * 60 + t.tm_min) == cfg.airAt) netAirplaneOff("orario raggiunto");
  }
}
