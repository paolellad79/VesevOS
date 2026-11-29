// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_shell_ble.cpp
// La shell via Bluetooth, parte "terminale": login, comandi, domande e guida, sopra il canale di packages/vos_ble_shell.
// Il login e lo STESSO della seriale (vos_shell_login.cpp, con il suo LoginCtx): utente, password, codice MFA, stessi blocchi
// (origine AUTH_IP_BLE). La sessione prende un posto nella tabella delle sessioni (authNewSession): conta nel limite e si vede in "who".
// Finisce con logout/exit, quando il telefono si scollega, dopo 10 minuti senza traffico (il driver chiude) o se la sessione scade.
// Senza password dell'Amministratore (primo avvio) si puo fare SOLO la guida "setup": crea la password e tiene dentro chi l'ha scelta.
// Conferme e password dei comandi come nella pagina: la riga dopo e la risposta; la password si chiede a parte, mai nella riga.
#include "vos_shell_int.h"
#include "vos_shell_login.h"
#include "vos_shell_prompt.h"
#include "../packages/vos_ble_shell.h"

#if VOS_WITH_BLE_SERIALE
using namespace shx;

#define RIGA_MAX        512                  // riga in digitazione (come la seriale, SER_LINE_MAX)
#define ASK_MS          60000UL              // tempo per rispondere a una domanda
#define ATTESA_MAX_MS   8000UL               // un comando aspetta al massimo questo tempo in tutto che il telefono riceva il testo

namespace {

// Uscita verso il telefono: se la coda e piena manda e aspetta un poco (al massimo ATTESA_MAX_MS per comando), poi perde.
class BleOut : public OutSink {
 public:
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* b, size_t n) override {
    if (bleShellSpazio() < n && attesa_ < ATTESA_MAX_MS) attesa_ += bleShellAttendiSpazio(ATTESA_MAX_MS - attesa_);
    bleShellScrivi((const char*)b, n);
    return n;
  }
  void nuovoComando() { attesa_ = 0; }
 private:
  uint32_t attesa_ = 0;
};

BleOut   g_out;
LoginCtx g_login;
bool     g_pronto = false;                   // LoginCtx preparato
uint32_t g_link = 0;                         // collegamento visto per ultimo (cambia = altro telefono)
bool     g_salutato = false;
int      g_utente = -1;                      // utente della sessione (-1 = nessuno)
char     g_token[AUTH_TOKEN_BUF];
char     g_riga[RIGA_MAX + 1];
size_t   g_len = 0;
uint8_t  g_esc = 0;
// domanda in sospeso (conferma o password)
char     g_cmd[RIGA_MAX + 1];
char     g_tipo[10];                         // "confirm", "secret", "secret2" o ""
char     g_primo[RIGA_MAX + 1];              // prima password (secret2)
bool     g_secondo = false;
uint32_t g_askDa = 0;

void dimenticaDomanda() {
  wipeBytes(g_cmd, sizeof g_cmd);
  wipeBytes(g_primo, sizeof g_primo);
  g_tipo[0] = 0;
  g_secondo = false;
}

uint32_t sessione() { return SESS_BLE + (uint32_t)(g_utente < 0 ? 0 : g_utente); }

void apriSessione(int idx) {
  authNewSession(g_token, idx, AUTH_IP_BLE, true);
  g_utente = idx;
  bleShellSessione(true);
}

// Fine della sessione: niente resta in memoria di chi c'era. scrivi = c'e ancora il telefono a cui dirlo.
void chiudiSessione(const char* perche, bool scrivi) {
  if (g_utente >= 0) auditEvent(AUD_INFO, "blelogin", trf("shell-ble: uscita di %s", cfg.users[g_utente].name.c_str()).c_str());
  if (g_token[0]) authLogout(g_token);
  wipeBytes(g_token, sizeof g_token);
  if (g_utente >= 0) shellSessDrop(sessione());
  g_utente = -1;
  bleShellSessione(false);
  wzAbortBle();
  loginReset(g_login);
  dimenticaDomanda();
  wipeBytes(g_riga, sizeof g_riga);
  g_len = 0;
  if (scrivi && perche) g_out.println(perche);
}

// Ruolo della sessione, ricontrollato a ogni comando: utente tolto, spento, sessione scaduta o chiusa dal web = -1.
int ruolo() {
  if (g_utente < 0) return -1;
  if (authSessionUser(g_token) != g_utente) return -1;
  return cfg.users[g_utente].role;
}

void prompt() {
  if (g_tipo[0]) return;                                     // la domanda e gia il prompt
  if (wzActiveBle()) return;                                 // la guida scrive da se la domanda
  if (g_utente < 0) {
    if (authIsSet()) loginPrompt(g_login, g_out);
    else g_out.print("setup> ");
    return;
  }
  char p[SHELL_PROMPT_MAX];
  shellPrompt(sessione(), cfg.users[g_utente].name.c_str(), cfg.users[g_utente].role, p, sizeof p);
  g_out.print(p);
}

void benvenuto() {
  g_out.println();
  g_out.printf("%s %s - %s\r\n", VOS_NAME, VOS_VERSION, cfg.hostname.c_str());
  if (!authIsSet()) g_out.println(tr("Primo avvio: scrivi setup per la configurazione guidata (crea la password dell'Amministratore)."));
}

// Esegue un comando come la pagina: ask dice se serve una conferma o una password.
void esegui(const char* riga, const char* segreto) {
  char ask[10] = "";
  g_out.nuovoComando();
  cfgSetOriginf("bluetooth %s", cfg.users[g_utente].name.c_str());
  shellExecWeb(riga, segreto, g_out, ruolo(), sessione(), ask, sizeof ask, 0);
  if (!ask[0]) return;
  snprintf(g_cmd, sizeof g_cmd, "%s", riga);
  snprintf(g_tipo, sizeof g_tipo, "%s", ask);
  g_secondo = false;
  g_askDa = bleShellOraMs();
  if (strcmp(ask, "confirm") == 0) g_out.print(tr("Confermi? Questa azione non si annulla. (s/n) "));
  else g_out.print(tr("Password: "));
}

bool rispostaSi(const char* l) {
  return !strcmp(l, "s") || !strcmp(l, "si") || !strcmp(l, "y") || !strcmp(l, "yes");
}

// La riga e la risposta alla domanda in sospeso.
void rispondi(char* l) {
  char cmd[RIGA_MAX + 1];
  snprintf(cmd, sizeof cmd, "%s", g_cmd);
  if (!strcmp(g_tipo, "confirm")) {
    dimenticaDomanda();
    if (!rispostaSi(l)) { g_out.println(tr("Annullato")); return; }
    char conSi[RIGA_MAX + 8];
    snprintf(conSi, sizeof conSi, "%s yes", cmd);
    esegui(conSi, nullptr);
  } else if (!strcmp(g_tipo, "secret2") && !g_secondo) {
    snprintf(g_primo, sizeof g_primo, "%s", l);
    g_secondo = true;
    g_out.print(tr("Ripeti la password: "));
    wipeBytes(cmd, sizeof cmd);
    return;
  } else if (!strcmp(g_tipo, "secret2") && strcmp(g_primo, l) != 0) {
    dimenticaDomanda();
    g_out.println(tr("Le password non coincidono: non cambia niente"));
  } else {
    dimenticaDomanda();
    esegui(cmd, l);
  }
  wipeBytes(cmd, sizeof cmd);
}

bool primaParola(const char* l, const char* w) { return argAt(l, 0) == w && argAt(l, 1).empty(); }

// Una riga senza sessione: login, oppure (senza password dell'Amministratore) solo la guida.
// Ritorna true se ha controllato una password (una sola per giro: la verifica dura circa 1 s).
bool rigaSenzaSessione(char* l) {
  if (authIsSet()) {
    if (loginLine(g_login, g_out, l)) prompt();
    return true;
  }
  if (primaParola(l, "setup")) { wzStartBle(g_out, apriSessione); return false; }
  if (l[0]) g_out.println(tr("La scheda non ha ancora la password dell'Amministratore: scrivi setup."));
  return false;
}

// Una riga intera arrivata dal telefono. Ritorna true se ha controllato una password.
bool riga(char* l) {
  bool password = false;
  if (g_tipo[0]) {
    rispondi(l);
  } else if (wzActiveBle()) {
    cfgSetOrigin("bluetooth setup");
    wzLine(g_out, l);
  } else if (g_utente < 0) {
    password = rigaSenzaSessione(l);
    wipeBytes(l, strlen(l));
    if (password) return true;                               // loginLine ha gia scritto la richiesta dopo
  } else if (primaParola(l, "logout") || primaParola(l, "exit")) {
    chiudiSessione(tr("Uscito."), true);
  } else if (ruolo() < 0) {
    chiudiSessione(tr("Sessione scaduta: rifai il login."), true);
  } else if (primaParola(l, "setup")) {
    if (ruolo() == ROLE_ADMIN) wzStartBle(g_out, apriSessione);
    else g_out.println(tr("Il tuo ruolo non permette questo comando"));
  } else if (l[0]) {
    esegui(l, nullptr);
  }
  wipeBytes(l, strlen(l));
  prompt();
  return password;
}

// Un collegamento nuovo o finito: la sessione di prima non vale per un altro telefono.
void nuovoCollegamento(uint32_t link) {
  if (g_utente >= 0 || g_tipo[0] || wzActiveBle()) chiudiSessione(nullptr, false);
  loginReset(g_login);
  g_link = link;
  g_salutato = false;
  g_len = 0;
  g_esc = 0;
}

void scadenze(uint32_t ora) {
  if (g_tipo[0] && ora - g_askDa >= ASK_MS) {
    dimenticaDomanda();
    g_out.println();
    g_out.println(tr("Tempo scaduto"));
    prompt();
  }
  if (g_utente < 0 && authIsSet() && loginTick(g_login, g_out, ora)) g_len = 0;
  if (g_utente >= 0 && !g_tipo[0] && !wzActiveBle() && ruolo() < 0) {
    chiudiSessione(tr("Sessione scaduta: rifai il login."), true);
    prompt();
  }
}

}  // namespace

void shellBlePoll() {
  if (!g_pronto) { loginInit(g_login, LOGIN_BLUETOOTH, apriSessione); g_pronto = true; }
  uint32_t link = bleShellCollegamento();
  if (link != g_link) nuovoCollegamento(link);
  if (!link || !bleShellPronto()) return;                    // nessun telefono, o non ancora abbinato come chiede il modo
  if (!g_salutato) { g_salutato = true; benvenuto(); prompt(); }
  if (bleShellPersi()) g_out.println(tr("[testo perso: troppo per il Bluetooth]"));
  uint32_t ora = bleShellOraMs();
  scadenze(ora);
  // Un byte alla volta: dopo un controllo di password (circa 1 s) ci si ferma e il resto resta nella coda per il giro dopo.
  for (int giro = 0; giro < 256; giro++) {
    char ch;
    if (!bleShellLeggi(&ch, 1)) return;
    if (g_utente < 0 && authIsSet() && loginBusy(g_login)) continue;   // attesa dopo un errore di login: i tasti si buttano
    if (ch == '\r' || ch == '\n') {
      if (g_len == 0 && ch == '\n') continue;                // "\r\n": il secondo a-capo non e una riga vuota
      char l[RIGA_MAX + 1];
      memcpy(l, g_riga, g_len);
      l[g_len] = 0;
      wipeBytes(g_riga, sizeof g_riga);
      g_len = 0;
      bool password = riga(l);
      wipeBytes(l, sizeof l);
      if (password) return;
      continue;
    }
    int cancella;
    char scritto;
    editKey(g_riga, g_len, RIGA_MAX, g_esc, ch, cancella, scritto);   // Backspace, Ctrl+U, Ctrl+C; i tasti freccia si scartano
  }
}
#else
void shellBlePoll() {}
#endif
