// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_shell_thread.cpp
// Comando "vesevos-thread" (solo Admin, solo C6): la modalita Thread dalla shell, come le app thread-client e thread-nat dalla pagina.
//
//   vesevos-thread                         modalita attuale e parametri salvati (il codice di ingresso non si mostra mai)
//   vesevos-thread set <client|ponte> <codice|-> <nome della rete>
//                                          salva i parametri (primo OK); client = solo dispositivo della rete, ponte = dispositivo
//                                          e ponte NAT64 verso la rete di casa; "-" = resta il codice salvato; il nome puo avere spazi.
//   vesevos-thread on                      riavvia nell'ultima modalita Thread salvata (secondo OK)
//   vesevos-thread off                     riavvia in modo normale (pagina accesa, Thread spento)
// La politica sta in core/vos_thread_modo.cpp, raggiunta con le operazioni di packages/vos_funzioni_thread.h (regola di adiacenza).
#include "vos_shell_int.h"
#include "../packages/vos_funzioni_thread.h"

#if VOS_WITH_MODO_THREAD
namespace {

const char* siNo(bool v) { return v ? tr("si") : tr("no"); }

void mostra(const ThreadAppOps* ops, OutSink& o) {
  ThreadAppModo m;
  ops->modoLeggi(&m);
  const char* tipo = m.ponte ? "ponte" : "client";
  o.println(trf("Modalita: %s. Modalita Thread salvata: %s. Rete: %s. Codice impostato: %s. Gia entrata: %s",
                m.attivo ? tipo : tr("normale"), tipo, m.rete[0] ? m.rete : "-", siNo(m.codice), siNo(m.provato)));
}

void imposta(const ThreadAppOps* ops, const char* line, OutSink& o) {
  Word tipo = shx::argAt(line, 2);
  Word codice = shx::argAt(line, 3);
  const char* rete = shx::restFrom(line, 4);
  bool tipoOk = tipo == "client" || tipo == "ponte";
  if (!tipoOk || codice.empty() || !rete[0]) {
    o.println(tr("Uso: vesevos-thread set <client|ponte> <codice|-> <nome della rete>"));
    return;
  }
  char err[160];
  const char* nuovo = codice == "-" ? "" : codice.c_str();
  if (!ops->modoImposta(rete, nuovo, tipo == "ponte", "shell", err, sizeof err)) {
    o.println(err);
    return;
  }
  o.println(tr("Parametri salvati. Per entrare: vesevos-thread on"));
}

void cambia(const ThreadAppOps* ops, bool thread, OutSink& o) {
  char err[160];
  if (!ops->modoCambia(thread, "shell", err, sizeof err)) {
    o.println(err);
    return;
  }
  o.println(tr("Riavvio..."));
}

}  // namespace

void shx::shThread(const char* line, OutSink& o, int role) {
  if (role < ROLE_ADMIN) { o.println(tr("Il tuo ruolo non permette questo comando")); return; }
  const ThreadAppOps* ops = threadAppOps();
  if (!ops || !ops->modoLeggi) { o.println(tr("Modalita Thread non presente su questa scheda")); return; }
  Word a1 = shx::argAt(line, 1);
  if (a1.empty() || a1 == "status") mostra(ops, o);
  else if (a1 == "set") imposta(ops, line, o);
  else if (a1 == "on") cambia(ops, true, o);
  else if (a1 == "off") cambia(ops, false, o);
  else o.println(tr("Uso: vesevos-thread [status|set|on|off]"));
}
#endif
