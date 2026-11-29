// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_funzioni_svc.cpp
// STRATO 6 (packages): il servizio "vdb" nel registro dei servizi (vos_service). E l'INTERRUTTORE del SOTTOSISTEMA funzioni VesevOS (script, app e comandi dei
// driver): acceso di fabbrica; spento ferma il programma in corso, svuota la coda e impedisce nuovi avvii (vedi startRun in vos_funzioni.cpp).
// Lo stato si salva in /vesevos.conf (sezione vdb). Lo accende e lo spegne solo l'Admin, dai Task o con "vesevos-services vdb start|stop".
#include "vos_funzioni.h"

#if VOS_WITH_FUNZIONI
#include "vos_funzioni_int.h"
#include "../core/vos_config.h"
#include "../core/vos_service.h"
#include "../core/vos_audit.h"
#include "../core/vos_i18n.h"

static void imposta(bool on) {
  cfg.funzioniAttive = on;
  cfgSetOrigin("vdb");
  cfgSave();
  auditClear("vdb");
  auditEvent(AUD_INFO, "vdb", on ? tr("Sottosistema vdb acceso") : tr("Sottosistema vdb spento"));
}

// Limitatore delle app avviate insieme (1.8.34): lo cambia solo l'Admin (pagina App o "app limit N"); 0 = senza limite.
int funzioniAppLimite() { return cfg.appInsieme; }

bool funzioniAppImpostaLimite(int n, ErrBuf& err) {
  if (n < 0 || n > CFG_APP_INSIEME_MAX) { err.setf(tr("Valore non valido: da 0 (senza limite) a %d"), CFG_APP_INSIEME_MAX); return false; }
  uint8_t vecchio = cfg.appInsieme;
  cfg.appInsieme = (uint8_t)n;
  cfgSetOrigin("vdb");
  if (!cfgSave()) {                                              // non salvato: si torna a com'era
    cfg.appInsieme = vecchio;
    err = tr("Salvataggio della configurazione fallito");
    return false;
  }
  return true;
}

static int svcState() { return cfg.funzioniAttive ? SVC_ON : SVC_OFF; }

static bool svcBegin(ErrBuf&) {
  imposta(true);
  return true;
}

static void svcStop() {
  qClear();                                  // niente script in coda: partirebbero appena si riaccende
  imposta(false);                            // prima il divieto, poi si ferma: nessun nuovo avvio puo infilarsi
  funzioniFermaTutto();                      // script, comando e tutte le app
}

static bool svcJson(HeapBuf& out) {
  InfoEsecuzioneFunzioni b[1];
  bool run = funzioniAppAvviate() > 0 || (funzioniInfoEsecuzioni(b, 1) > 0 && !b[0].cmd);
  return out.addf("{\"have\":true,\"on\":%s,\"run\":%d}", cfg.funzioniAttive ? "true" : "false", run ? 1 : 0);
}

static const ServiceOps FUNZIONI_OPS = { "vdb", "Sottosistema vdb", "Sistema", "task", ROLE_OPER, ROLE_ADMIN,
                                      svcState, svcBegin, svcStop, nullptr, svcJson, nullptr, nullptr };

void funzioniServizioInit() { serviceRegister(&FUNZIONI_OPS); }
#endif
