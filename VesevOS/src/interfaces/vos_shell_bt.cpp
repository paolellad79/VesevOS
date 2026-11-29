// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_shell_bt.cpp
// Comando "vesevos-bluetooth" (solo Admin): stato della shell via Bluetooth, telefoni abbinati, codice di abbinamento.
//
//   vesevos-bluetooth [status]                 stato: accesa/spenta, servizio, finestra, modo del codice, potenza
//   vesevos-bluetooth paired                   telefoni abbinati (con la shell Bluetooth accesa)
//   vesevos-bluetooth remove <n>|all           cancella un telefono abbinato (n dall'elenco) o tutti (chiede conferma)
//   vesevos-bluetooth code                     il codice in uso (modo fisso o casuale): solo a una sessione Admin
//   vesevos-bluetooth mode none|fixed <6 cifre>|random    modo del codice di abbinamento
// Accendere e spegnere: vesevos-services shell-ble start|stop (come gli altri servizi).
#include "vos_shell_int.h"
#include "vos_shell_ask.h"
#include "vos_shell_login.h"
#include "../packages/vos_ble_shell.h"

#if VOS_WITH_BLE_SERIALE
namespace {

void stato(OutSink& o) {
  char riga[160];
  bleShellStato(riga, sizeof riga);
  o.println(riga);
}

void abbinati(OutSink& o) {
  char elenco[BLE_SHELL_ABBINATI_MAX][BLE_SHELL_INDIRIZZO];
  int n = bleShellAbbinati(elenco, BLE_SHELL_ABBINATI_MAX);
  if (n < 0) { o.println(tr("La shell Bluetooth e spenta: accendila per vedere i telefoni abbinati.")); return; }
  if (n == 0) { o.println(tr("Nessun telefono abbinato")); return; }
  for (int i = 0; i < n; i++) o.printf("%d) %s\r\n", i + 1, elenco[i]);
}

void togli(const Word& chi, const char* line, OutSink& o) {
  ErrBuf err;
  if (chi == "all") {
    if (!askConfirmed(line)) { askConfirm(o, line, tr("Cancellare tutti i telefoni abbinati?")); return; }
    if (bleShellDimentica(-1, err)) o.println(tr("Telefoni abbinati cancellati")); else o.println(err.c_str());
    return;
  }
  long n = chi.toInt();
  if (n < 1 || n > BLE_SHELL_ABBINATI_MAX) { o.println(tr("Uso: vesevos-bluetooth remove <n>|all")); return; }
  if (bleShellDimentica((int)n - 1, err)) o.println(tr("Telefono abbinato cancellato")); else o.println(err.c_str());
}

void codice(OutSink& o) {
  char c[8];
  if (bleShellCodice(c, sizeof c)) o.println(c);
  else o.println(tr("Nessun codice: abbinamento diretto (modo none)"));
  shx::wipeBytes(c, sizeof c);
}

void modo(const Word& m, const char* line, OutSink& o) {
  int v = m == "none" ? BLE_CODICE_NESSUNO : m == "fixed" ? BLE_CODICE_FISSO : m == "random" ? BLE_CODICE_CASUALE : -1;
  if (v < 0) { o.println(tr("Uso: vesevos-bluetooth mode none|fixed <6 cifre>|random")); return; }
  Word fisso = argAt(line, 3);
  ErrBuf err;
  if (!bleShellImpostaModo(v, fisso.c_str(), err)) { o.println(err.c_str()); return; }
  o.println(tr("Salvato. I telefoni abbinati prima con un altro modo vanno abbinati di nuovo (3 click del tasto BOOT)."));
}

}  // namespace

bool shCmdBluetooth(const Word& c, const Word& a1, const char* line, OutSink& o, int role) {
  if (c != "vesevos-bluetooth") return false;
  if (role < ROLE_ADMIN) { o.println(tr("Il tuo ruolo non permette questo comando")); return true; }
  if (a1.empty() || a1 == "status") stato(o);
  else if (a1 == "paired") abbinati(o);
  else if (a1 == "remove") togli(argAt(line, 2), line, o);
  else if (a1 == "code") codice(o);
  else if (a1 == "mode") modo(argAt(line, 2), line, o);
  else o.println(tr("Uso: vesevos-bluetooth [status|paired|remove <n>|all|code|mode none|fixed <6 cifre>|random]"));
  return true;
}
#else
bool shCmdBluetooth(const Word&, const Word&, const char*, OutSink&, int) { return false; }
#endif
