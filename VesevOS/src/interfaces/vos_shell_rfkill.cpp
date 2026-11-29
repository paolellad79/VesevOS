// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_shell_rfkill.cpp
// Comando "rfkill", come in una shell classica: ogni radio si blocca e si sblocca da sola (regole in packages/vos_rfkill.h).
//
//   rfkill [list]                     una riga per radio: wifi, hotspot, bluetooth, thread, espnow (Operatore)
//   rfkill block <radio|all>          blocca (solo Admin); "all" = modo aereo fisso. "wlan" vale "wifi"
//   rfkill unblock <radio|all>        sblocca (solo Admin); "all" toglie tutti i blocchi e il modo aereo
#include "vos_shell_int.h"
#include "../packages/vos_rfkill.h"

#if VOS_WITH_RFKILL
namespace {

const char* statoTesto(int s) {
  if (s == RF_ATTIVA) return tr("attiva");
  if (s == RF_BLOCCATA) return tr("bloccata");
  if (s == RF_NON_NEL_FIRMWARE) return tr("non nel firmware");
  return tr("non presente");
}

void elenco(OutSink& o) {
  o.println(tr("ID TIPO       STATO"));
  for (int i = 0; i < RF_RADIO_N; i++) o.printf("%2d %-10s %s\r\n", i, rfkillNome(i), statoTesto(rfkillStato(i)));
}

}  // namespace

bool shCmdRfkill(const Word& c, const Word& a1, const char* line, OutSink& o, int role) {
  (void)role;                                         // ruoli: tabella di vos_shell_roles.cpp (list Operatore, il resto Admin)
  if (c != "rfkill") return false;
  if (a1.empty() || a1 == "list") {
    elenco(o);
    return true;
  }
  Word radio = argAt(line, 2);
  radio.lower();
  if ((a1 != "block" && a1 != "unblock") || radio.empty()) {
    o.println(tr("Uso: rfkill [list] | rfkill block|unblock <wifi|hotspot|bluetooth|thread|espnow|all>"));
    return true;
  }
  ErrBuf err;
  if (!rfkillImposta(radio.c_str(), a1 == "block", "dalla shell", err)) {
    o.println(err.c_str());
    return true;
  }
  elenco(o);
  return true;
}
#else
bool shCmdRfkill(const Word&, const Word&, const char*, OutSink&, int) { return false; }
#endif
