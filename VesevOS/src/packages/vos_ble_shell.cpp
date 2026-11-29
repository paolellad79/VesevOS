// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_ble_shell.cpp
// STRATO 6 (packages): shell via Bluetooth, parte "radio" (vedi vos_ble_shell.h): finestra di abbinamento, modo del codice,
// accensione e spegnimento, servizio "shell-ble". Le code di ingresso e uscita e il servizio GATT stanno in vos_ble_shell_canale.cpp.
// Tutto gira con il blocco del Bluetooth (vosble::g_mx), lo stesso di vos_ble.cpp.
#include "vos_ble_shell.h"
#include "vos_ble_shell_int.h"

#if VOS_WITH_BLE_SERIALE
using namespace vosble;

#define PAUSA_RIPRESA_MS   10000UL       // dopo uno spegnimento la shell non si riaccende prima di 10 s
#define PAUSA_ERRORE_MS    60000UL       // ... o di 60 s se si era spenta per un errore (memoria, troppi tentativi)

static uint32_t g_finestraFino = 0;      // fine della finestra di abbinamento (0 = chiusa)
static uint32_t g_codice = 0;            // codice casuale della finestra (modo casuale); 0 = nessuno
static uint32_t g_spentaAt = 0;          // quando la radio della shell si e spenta
static bool     g_sessione = false;      // l'interfaccia ha una sessione con login aperta
static void   (*g_led)(int) = nullptr;

bool vosble::isShell() { return strcmp(g_owner, BLE_PROPRIETARIO_SHELL) == 0; }

void bleShellSetLed(void (*led)(int stato)) { g_led = led; }

static void led(int stato) {
  if (g_led) g_led(stato);
}

// ---- finestra di abbinamento ----
static bool finestraAperta() {
  return g_finestraFino && (int32_t)(g_finestraFino - drvMillis()) > 0;
}

static void chiudiFinestra() {
  g_finestraFino = 0;
  if (g_phase == UP && isShell()) drvBleNuoviAbbinamenti(false);
  led(0);
  vlog("BLE: finestra di abbinamento chiusa");
}

static bool codiceFissoValido(const char* s) {
  if (!s || strlen(s) != 6 || s[0] == '0') return false;
  for (int i = 0; i < 6; i++) {
    if (s[i] < '0' || s[i] > '9') return false;
  }
  return true;
}

static uint32_t nuovoCodice() { return 100000 + drvRandom32() % 900000; }

// Il codice per il prossimo abbinamento, secondo il modo (0 = nessun codice). Un codice fisso non valido vale come casuale.
static uint32_t codiceInUso() {
  if (cfg.bleModoCodice == BLE_CODICE_FISSO && codiceFissoValido(cfg.bleCodiceFisso.c_str())) return (uint32_t)atol(cfg.bleCodiceFisso.c_str());
  if (cfg.bleModoCodice == BLE_CODICE_NESSUNO) return 0;
  if (!g_codice) g_codice = nuovoCodice();
  return g_codice;
}

bool bleShellFinestraApri() {
  VosLock lk(g_mx);
  ErrBuf spenta;
  if (cfgRadioNo(RB_BLUETOOTH, spenta)) {              // modo aereo o rfkill
    led(2);
    auditEvent(AUD_INFO, "shell-ble", trf("Shell Bluetooth: finestra di abbinamento non aperta (%s)", spenta.c_str()).c_str());
    return false;
  }
  if (g_owner[0] && !isShell()) {
    led(2);
    auditEvent(AUD_INFO, "shell-ble", trf("Shell Bluetooth: finestra di abbinamento non aperta, Bluetooth in uso dal programma %s", g_owner).c_str());
    return false;
  }
  g_finestraFino = drvMillis() + BLE_SHELL_FINESTRA_MS;
  if (!g_finestraFino) g_finestraFino = 1;
  if (cfg.bleModoCodice == BLE_CODICE_CASUALE) {
    g_codice = nuovoCodice();                                       // nuovo a ogni finestra
    if (g_phase == UP && isShell()) drvBleNuovoCodice(g_codice);
  }
  if (g_phase == UP && isShell()) drvBleNuoviAbbinamenti(true);
  led(1);
  vlog("BLE: finestra di abbinamento aperta (tasto BOOT)");
  auditEvent(AUD_INFO, "shell-ble", tr("Shell Bluetooth: finestra di abbinamento aperta con il tasto BOOT (2 minuti)"));
  return true;
}

bool bleShellFinestraAperta() {
  VosLock lk(g_mx);
  return finestraAperta();
}

// ---- accensione e spegnimento (dal bleTick) ----
void vosble::shellConfigura(BleDrvConfig& dc) {
  const char* nome = cfg.hostname.length() ? cfg.hostname.c_str() : "VesevOS";
  snprintf(dc.name, sizeof dc.name, "%s", nome);                  // al massimo 20 caratteri: si taglia
  dc.advertise = true;
  dc.advIntervalMs = 500;
  uint32_t codice = codiceInUso();
  dc.sicurezza = codice ? BLE_SIC_ABBINA_CODICE : BLE_SIC_ABBINA_DIRETTO;
  dc.passkey = codice;
  dc.scrittureSec = 50;                                             // si scrive a mano o si incolla: piu del valore dei programmi
  dc.notificheSec = 40;
  dc.inattivoMs = BLE_SHELL_INATTIVO_MS;
  shellCanaleConfigura(dc);
}

void vosble::shellAcceso() {
  shellCanaleApri();
  drvBleNuoviAbbinamenti(finestraAperta());
}

void vosble::shellSpento() {
  shellCanaleChiudi();
  g_spentaAt = drvMillis();
  if (!g_spentaAt) g_spentaAt = 1;
}

// La shell vuole la radio: servizio acceso, finestra aperta, o una sessione aperta su un telefono ancora collegato.
static bool voluta() {
  return cfg.shellBle || finestraAperta() || (g_sessione && g_conn);
}

static bool pausaFinita() {
  if (!g_spentaAt) return true;
  uint32_t pausa = g_err[0] ? PAUSA_ERRORE_MS : PAUSA_RIPRESA_MS;
  return drvMillis() - g_spentaAt >= pausa;
}

void vosble::shellTick() {
  if (g_finestraFino && !finestraAperta()) chiudiFinestra();
  if (!isShell()) {
    if (g_owner[0] || g_phase != IDLE || cfg.airOn || (cfg.radioBloccate & RB_BLUETOOTH) || !voluta() || !pausaFinita()) return;
    snprintf(g_owner, sizeof g_owner, "%s", BLE_PROPRIETARIO_SHELL);   // il Bluetooth era libero: lo prende la shell
    resetConfig();
    g_endReq = false;
    g_err[0] = 0;
    richiedi();
    return;
  }
  if (!voluta()) { g_endReq = true; return; }                       // lo spegne bleTick, subito dopo
  if (g_phase != UP) return;
  if (!g_conn) g_sessione = false;                                  // telefono andato: la sessione e gia finita
  shellCanaleTick();
}

// ---- stato per l'interfaccia ----
bool bleShellAccesa() {
  VosLock lk(g_mx);
  return isShell() && g_phase == UP;
}

bool bleShellPronto() {
  VosLock lk(g_mx);
  return isShell() && g_phase == UP && drvBleSecure();
}

void bleShellSessione(bool aperta) {
  VosLock lk(g_mx);
  g_sessione = aperta;
}

void bleShellScollega() {
  VosLock lk(g_mx);
  if (isShell() && g_phase == UP) drvBleDisconnect();
}

// ---- comandi dell'Admin ----
bool bleShellServizio(bool on, ErrBuf& err) {
  VosLock lk(g_mx);
  if (on && g_owner[0] && !isShell()) { err.setf(tr("Bluetooth gia in uso dal programma %s"), g_owner); return false; }
  if (on && cfgRadioNo(RB_BLUETOOTH, err)) return false;   // modo aereo o rfkill
  if (cfg.shellBle == on) return true;
  cfg.shellBle = on;
  cfgSave();
  auditEvent(AUD_INFO, "shell-ble", on ? tr("Shell Bluetooth accesa dall'Amministratore") : tr("Shell Bluetooth spenta dall'Amministratore"));
  return true;
}

bool bleShellServizioAcceso() { return cfg.shellBle; }

bool bleShellImpostaModo(int modo, const char* fisso, ErrBuf& err) {
  VosLock lk(g_mx);
  if (modo < BLE_CODICE_NESSUNO || modo > BLE_CODICE_CASUALE) { err = tr("Valore non valido"); return false; }
  if (modo == BLE_CODICE_FISSO && !codiceFissoValido(fisso)) { err = tr("Codice non valido: 6 cifre, la prima non zero"); return false; }
  cfg.bleModoCodice = (uint8_t)modo;
  if (modo == BLE_CODICE_FISSO) cfg.bleCodiceFisso = fisso;
  g_codice = 0;
  cfgSave();
  if (isShell() && g_phase != IDLE) g_endReq = true;                // la radio riparte con il modo nuovo (dopo la pausa)
  static const char* const NOMI[] = { "nessuno", "fisso", "casuale" };
  auditEvent(AUD_INFO, "shell-ble", trf("Shell Bluetooth: modo del codice di abbinamento %s", NOMI[modo]).c_str());   // mai il codice
  return true;
}

bool bleShellCodice(char* out, size_t n) {
  VosLock lk(g_mx);
  if (n < 7 || cfg.bleModoCodice == BLE_CODICE_NESSUNO) return false;
  uint32_t c = codiceInUso();
  if (!c) return false;
  snprintf(out, n, "%06lu", (unsigned long)c);
  return true;
}

int bleShellAbbinati(char out[][BLE_SHELL_INDIRIZZO], int max) {
  VosLock lk(g_mx);
  if (g_phase != UP) return -1;
  return drvBleAbbinati(out, max);
}

bool bleShellDimentica(int indice, ErrBuf& err) {
  VosLock lk(g_mx);
  bool ok = indice < 0 ? drvBleDimenticaTutti() : (g_phase == UP && drvBleDimentica(indice));
  if (!ok) { err = indice < 0 ? tr("Cancellazione non riuscita") : tr("Telefono non trovato (la shell Bluetooth deve essere accesa)"); return false; }
  if (indice < 0) auditEvent(AUD_INFO, "shell-ble", tr("Shell Bluetooth: cancellati tutti i telefoni abbinati"));
  else auditEvent(AUD_INFO, "shell-ble", trf("Shell Bluetooth: cancellato il telefono abbinato n. %d", indice + 1).c_str());
  return true;
}

void bleShellStato(char* out, size_t n) {
  VosLock lk(g_mx);
  static const char* const MODI[] = { "nessuno", "fisso", "casuale" };
  const char* stato = !isShell() || g_phase != UP ? "spenta" : drvBleSecure() ? "collegata" : "accesa";
  long finestra = finestraAperta() ? (long)((g_finestraFino - drvMillis()) / 1000UL) : 0;
  snprintf(out, n, "%s servizio=%s finestra=%lds codice=%s dbm=%d%s%s", stato, cfg.shellBle ? "on" : "off", finestra,
           MODI[cfg.bleModoCodice <= 2 ? cfg.bleModoCodice : 0], isShell() ? drvBlePotenza() : -128,
           g_owner[0] && !isShell() ? " occupato=" : "", g_owner[0] && !isShell() ? g_owner : "");
}

// ---- servizio "shell-ble" nel registro (vesevos-services shell-ble start|stop) ----
static int  svcStato() {
  if (isShell() && g_phase == UP) return SVC_ON;
  return cfg.shellBle ? SVC_STARTING : SVC_OFF;
}
static bool svcAvvia(ErrBuf& err) { return bleShellServizio(true, err); }
static void svcFerma() { ErrBuf e; bleShellServizio(false, e); }
static bool svcJson(HeapBuf& out) {
  return out.addf("{\"have\":true,\"on\":%s,\"modo\":%u,\"finestra\":%s}", cfg.shellBle ? "true" : "false",
                  (unsigned)cfg.bleModoCodice, bleShellFinestraAperta() ? "true" : "false");
}
static uint32_t svcRam() { return bleShellAccesa() ? 66000u : 0u; }   // stima: radio (~62 KB, misura 1.7.38) + code della shell
static const ServiceOps SHELL_OPS = { "shell-ble", "Shell Bluetooth", "Radio", "ble", ROLE_ADMIN, ROLE_ADMIN,
                                      svcStato, svcAvvia, svcFerma, nullptr, svcJson, nullptr, svcRam };

void bleShellServiceInit() { serviceRegister(&SHELL_OPS); }
#endif
