// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_shell_login.cpp
// Il login della shell (vedi vos_shell_login.h), per la seriale e per il Bluetooth. La password la controlla security
// (serialPasswordCheck), il codice MFA packages/vos_mfa (mfaLoginCheck): le stesse funzioni e le stesse regole del web.
// Qui c'e solo la conversazione col terminale; ogni canale ha il suo LoginCtx.
#include "vos_shell_login.h"
#include "vos_shell_apply.h"
#include "../core/vos_i18n.h"
#include "../core/vos_config.h"
#include "../core/vos_audit.h"
#include "../core/vos_time.h"
#include "../security/vos_auth.h"
#include "../packages/vos_mfa.h"
#include "../drivers/vos_drv_time.h"

using namespace shx;

#define LOGIN_STEP_MS   60000UL     // tempo per ogni passo
#define LOGIN_BASE_MS   2000UL      // attesa dopo un errore...
#define LOGIN_STEP_ADD  1000UL      // ... piu un secondo per ogni errore di fila, fino a 3 in piu

static_assert(LOGIN_TOK_BUF == MFA_TOK_BUF, "il gettone MFA deve entrare nel LoginCtx");

namespace {

enum Step : uint8_t { S_NAME, S_PASS, S_MFA, S_WAIT };

bool radio(const LoginCtx& c) { return c.canale == LOGIN_BLUETOOTH; }

uint32_t origine(const LoginCtx& c) { return radio(c) ? AUTH_IP_BLE : AUTH_IP_SERIAL; }

void clearState(LoginCtx& c) {
  shx::wipeBytes(c.nome, sizeof c.nome);
  shx::wipeBytes(c.tok, sizeof c.tok);
  c.idx = -1;
}

void say(OutSink& o, const char* text) { o.println(text); }

void sayBlocked(const LoginCtx& c, OutSink& o, uint32_t wait) {
  if (radio(c)) o.println(trf("Troppi errori: l'accesso dal Bluetooth e bloccato, riprova tra %lu secondi", (unsigned long)wait));
  else o.println(trf("Troppi errori: la seriale e bloccata, riprova tra %lu secondi", (unsigned long)wait));
}

// Il nome da scrivere nel registro: solo se l'utente esiste (un nome sbagliato potrebbe essere una password scritta nel posto sbagliato)
const char* logName(const char* typed) {
  int i = userFind(typed);
  return i >= 0 ? cfg.users[i].name.c_str() : tr("(sconosciuto)");
}

const char* motivo(const LoginCtx& c, bool mfaStep) {
  if (radio(c)) return mfaStep ? "shell-ble: codice MFA errato" : "shell-ble: password errata";
  return mfaStep ? "shell-usb: codice MFA errato" : "shell-usb: password errata";
}

// Un errore (utente, password o codice): conta nel blocco condiviso, va nel registro, poi si aspetta e si dice sempre la stessa cosa.
// t0 = quando e arrivata la riga: l'attesa parte da li, cosi dura uguale anche se la verifica della password ha richiesto del tempo.
void fail(LoginCtx& c, uint32_t t0, bool mfaStep) {
  int utente = userFind(c.nome);                    // negli Eventi di sicurezza solo un nome che esiste
  c.bloccato = authFailIp(origine(c), motivo(c, mfaStep), mfaStep ? EV_MFA : EV_PASSWORD, utente >= 0 ? cfg.users[utente].name.c_str() : nullptr);
  const char* cosa = mfaStep ? tr("codice MFA") : tr("utente o password");
  if (radio(c)) auditEvent(AUD_INFO, "blelogin", trf("shell-ble: accesso non riuscito (utente %s, %s)", logName(c.nome), cosa).c_str());
  else auditEvent(AUD_INFO, "serlogin", trf("shell-usb: accesso non riuscito (utente %s, %s)", logName(c.nome), cosa).c_str());
  uint8_t extra = c.difila > 3 ? 3 : c.difila;
  if (c.difila < 250) c.difila++;
  c.fino = t0 + LOGIN_BASE_MS + LOGIN_STEP_ADD * extra;
  if (c.bloccato) c.difila = 0;                     // il blocco fa da attesa lunga: si riparte da capo
  clearState(c);
  c.passo = S_WAIT;
}

// Password (e codice) giusti: la sessione si apre.
bool success(LoginCtx& c, OutSink& o, int idx) {
  authIpOk(origine(c));
  c.difila = 0;
  if (mfaOn(idx)) cfgSave();                        // il contatore MFA e i codici di recupero usati non devono tornare indietro
  if (c.apri) c.apri(idx);
  if (radio(c)) auditEvent(AUD_INFO, "blelogin", trf("shell-ble: accesso di %s", cfg.users[idx].name.c_str()).c_str());
  else auditEvent(AUD_INFO, "serlogin", trf("shell-usb: accesso di %s", cfg.users[idx].name.c_str()).c_str());
  clearState(c);
  c.passo = S_NAME;
  say(o, tr("Accesso eseguito."));
  return true;
}

// Il passo del codice MFA, dopo la password giusta.
void startMfa(LoginCtx& c, OutSink& o, int idx) {
  if (!mfaLoginTokenSerial(idx, c.tok)) { fail(c, drvMillis(), true); return; }
  c.idx = idx;
  c.passo = S_MFA;
  c.da = drvMillis();
  if (!timeValid()) say(o, tr("L'ora della scheda non e sincronizzata: non posso controllare il codice a 6 cifre. Scrivi un codice di recupero (XXXX-XXXX)."));
  loginPrompt(c, o);
}

void apriSeriale(int idx) { serialOpen(idx); }

LoginCtx& seriale() {
  static LoginCtx c = [] { LoginCtx x; loginInit(x, LOGIN_SERIALE, apriSeriale); return x; }();
  return c;
}

}  // namespace

void shx::wipeBytes(void* p, size_t n) {
  volatile char* v = (volatile char*)p;
  while (n--) *v++ = 0;
}

void shx::loginInit(LoginCtx& c, uint8_t canale, void (*apri)(int idx)) {
  memset(&c, 0, sizeof c);
  c.canale = canale;
  c.apri = apri;
  c.idx = -1;
  c.passo = S_NAME;
}

void shx::loginReset(LoginCtx& c) {
  clearState(c);
  c.passo = S_NAME;
}

bool shx::loginEchoes(const LoginCtx& c) { return c.passo == S_NAME; }
bool shx::loginBusy(const LoginCtx& c) { return c.passo == S_WAIT; }

void shx::loginPrompt(LoginCtx& c, OutSink& o) {
  if (c.passo == S_PASS) { o.print(tr("Password:")); o.print(" "); return; }
  if (c.passo == S_MFA) { o.print(tr("Codice MFA:")); o.print(" "); return; }
  o.print(cfg.hostname.length() ? cfg.hostname.c_str() : "vesevos");
  o.print(" login: ");
}

bool shx::loginLine(LoginCtx& c, OutSink& o, char* line) {
  uint32_t t0 = drvMillis();
  uint32_t wait = 0;
  bool done = false;
  switch (c.passo) {
    case S_NAME:
      if (line[0] == 0) break;                                   // Invio a vuoto: si richiede il nome, come la shell classica
      snprintf(c.nome, sizeof c.nome, "%s", line);
      if (authIpBlocked(origine(c), wait)) {                     // bloccata: lo dice e non prova nemmeno la verifica
        sayBlocked(c, o, wait);
        clearState(c);
        break;
      }
      c.passo = S_PASS;
      c.da = t0;
      break;
    case S_PASS: {
      if (authIpBlocked(origine(c), wait)) { sayBlocked(c, o, wait); clearState(c); c.passo = S_NAME; break; }
      int idx = serialPasswordCheck(c.nome, line);               // stesso lavoro per un nome che non esiste
      if (idx < 0) { fail(c, t0, false); break; }
      if (mfaOn(idx)) { startMfa(c, o, idx); wipeBytes(line, strlen(line)); return false; }
      done = success(c, o, idx);
      break;
    }
    case S_MFA: {
      int who = -1;
      ErrBuf e;
      int res = mfaLoginCheck(c.tok, line, 0, who, e);           // stessa funzione del web: 6 cifre o codice di recupero usa e getta
      if (res == 0 && who == c.idx) done = success(c, o, who);
      else fail(c, t0, true);
      break;
    }
    case S_WAIT:
      break;
  }
  wipeBytes(line, strlen(line));
  if (!done && c.passo != S_WAIT) loginPrompt(c, o);
  return done;
}

bool shx::loginTick(LoginCtx& c, OutSink& o, uint32_t now) {
  if (c.passo == S_WAIT && (int32_t)(now - c.fino) >= 0) {
    uint32_t wait = 0;
    o.println();
    o.println(tr("Login errato"));
    if (c.bloccato && authIpBlocked(origine(c), wait)) sayBlocked(c, o, wait);
    c.bloccato = false;
    c.passo = S_NAME;
    loginPrompt(c, o);
    return true;
  }
  if ((c.passo == S_PASS || c.passo == S_MFA) && now - c.da >= LOGIN_STEP_MS) {
    clearState(c);
    c.passo = S_NAME;
    o.println();
    o.println(tr("Tempo scaduto"));
    loginPrompt(c, o);
    return true;
  }
  return false;
}

// ---- la seriale ----
void shx::loginPrompt(OutSink& o) { loginPrompt(seriale(), o); }
bool shx::loginEchoes() { return loginEchoes(seriale()); }
bool shx::loginBusy() { return loginBusy(seriale()); }
bool shx::loginLine(OutSink& o, char* line) { return loginLine(seriale(), o, line); }
bool shx::loginTick(OutSink& o, uint32_t now) { return loginTick(seriale(), o, now); }
void shx::loginReset() { loginReset(seriale()); }
