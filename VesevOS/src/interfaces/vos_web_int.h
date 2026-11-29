// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_web_int.h
// INTERNO al server web: tipi, aiuti e dati condivisi tra vos_web.cpp e i file dei percorsi (vos_web_auth/dev/sys/net/files.cpp).
// Non includerlo da altri moduli: l'interfaccia pubblica e vos_web.h.
#pragma once
#include "vos_web.h"
#include "vos_web_rotte.h"
#include "../core/vos_i18n.h"
#include "../core/vos_license.h"
#include "../core/vos_risorse.h"
#include "../core/vos_config.h"
#include "../core/vos_alias.h"
#include "../security/vos_auth.h"
#include "../core/vos_sys.h"
#include "../net/vos_net.h"
#include "../net/vos_wps.h"
#include "../packages/vos_mqtt.h"
#include "../devices/vos_led.h"
#include "../devices/vos_pins.h"
#include "../devices/vos_dev.h"
#include "../security/vos_crypt.h"
#include "vos_shell.h"
#include "../core/vos_util.h"
#include "../core/vos_parse.h"
#include "../core/vos_strbuf.h"
#include "../core/vos_files.h"
#include "../core/vos_time.h"
#include "../packages/vos_rules.h"
#include "../core/vos_boot.h"
#include "../core/vos_region.h"
#include "../core/vos_audit.h"
#include "../core/vos_fw.h"
#include "../core/vos_wd.h"
#include "../security/vos_tls.h"
#include "../packages/vos_mesh.h"
#include "../core/vos_service.h"
#include "../core/vos_serial.h"
#include "../packages/vos_mfa.h"
#include "../packages/vos_power.h"
#include "../packages/vos_stats.h"
#include "../core/vos_log.h"
#include "../packages/vos_selftest.h"
#include "../core/vos_diario.h"
#include "../drivers/vos_drv_fs.h"
#include "../drivers/vos_drv_wifi.h"
#include "../drivers/vos_drv_ota.h"
#include "../core/vos_recupd.h"
#include "../core/vos_updorder.h"
#include "../packages/vos_aggiorna.h"
#include "../core/vos_crash.h"
// Senza rete (VOS_WITH_WEB 0, oggi l'H2) il server web non c'e: da qui in giu niente, e i file vos_web*.cpp sono vuoti (corpi in vos_web_assente.cpp).
#ifndef VOS_WITH_WEB
#error "VOS_WITH_WEB non definito: serve boards/vos_packages.h (arriva con core/vos_common.h)"
#endif
#if VOS_WITH_WEB
#include <algorithm>
#include <PsychicHttp.h>
#include <PsychicHttpsServer.h>


typedef PsychicRequest Req;
typedef PsychicResponse Res;
enum Lvl : uint8_t { L_PUB = 0, L_GUEST, L_OPER, L_ADMIN };
struct Ctx { int user; uint8_t role; uint32_t ip; bool secure; };
typedef esp_err_t (*Handler)(Req*, Res*, Ctx&);

// Stampa su std::string (per la shell web), al massimo 6000 caratteri
class StrPrint : public OutSink {
 public:
  std::string s;
  size_t write(uint8_t c) override { if (s.size() < 6000) s += (char)c; return 1; }
  size_t write(const uint8_t* b, size_t n) override { for (size_t i = 0; i < n; i++) write(b[i]); return n; }
};

namespace webx {
extern PsychicHttpsServer* g_https;
extern bool g_tlsUp;
extern volatile bool g_cleanArm;
extern uint16_t g_runHttpPort, g_runHttpsPort;
extern uint32_t g_firstPassUntil;
extern VosFile g_upFile;
extern bool g_upOk;
extern ErrBuf g_upErr;     // motivo del rifiuto del caricamento (vuoto = nessuno)
extern char   g_upPath[160];   // file in caricamento
extern volatile uint32_t g_lastReq;
extern volatile uint32_t g_sleepSec;
extern RotteModo g_rotteModo;   // quali percorsi registra add() adesso (vos_web_rotte.h)
extern int g_rotteConta;        // percorsi messi in tabella nel giro in corso
int         rotteInTabella();   // voci nella tabella dei percorsi (vos_web_smista.cpp)
bool        rottaSi(const char* path, int method);   // questo percorso va registrato nel modo corrente?

uint32_t    ipOf(Req* r);
// Psychic con Arduino da' String/IPAddress, senza Arduino std::string/esp_ip4_addr_t: questi aiuti accettano tutti e due (stesso codice per le due build)
inline const char* textOf(const char* s) { return s; }
template <class T> inline const char* textOf(const T& s) { return s.c_str(); }
// con campo .addr (esp_ip4_addr_t, little endian): si gira in ordine di rete
template <class T> inline auto ipNum(const T& a) -> decltype((void)a.addr, uint32_t()) { uint32_t v = a.addr; return (v << 24) | ((v & 0xFF00u) << 8) | ((v >> 8) & 0xFF00u) | (v >> 24); }
// con indice (IPAddress)
template <class T> inline auto ipNum(const T& a) -> decltype((void)a[0], uint32_t()) { return ((uint32_t)a[0] << 24) | ((uint32_t)a[1] << 16) | ((uint32_t)a[2] << 8) | (uint32_t)a[3]; }
const char* Pc(Req* r, const char* name);                       // el parametro SENZA copiarlo ("" se manca); vale finche vive la richiesta
bool        Pis(Req* r, const char* name, const char* value);   // il parametro e uguale a value?
long        Pint(Req* r, const char* name);                     // numero del parametro (0 se manca o non e un numero)
std::string_view Pt(Req* r, const char* name);                  // il parametro senza spazi ai lati (come trim), SENZA copiarlo; vale finche vive la richiesta
bool        has(Req* r, const char* name);
bool        qparamTo(Req* r, const char* name, char* out, size_t cap);   // parametro dalla riga dell'indirizzo (?nome=valore), decodificato; false se manca (out = "")
esp_err_t   sendText(Res* s, int code, const char* type, const char* body);                // testo chiuso con 0
esp_err_t   sendText(Res* s, int code, const char* type, const char* body, size_t len);   // testo con lunghezza nota
esp_err_t   sendJson(Res* s, const char* body, int code = 200);
esp_err_t   sendJson(Res* s, const HeapBuf& body, int code = 200);
esp_err_t   sendJsonBuf(Res* s, const std::string& body, int code = 200);   // JSON gia in un std::string
esp_err_t   ok(Res* s);
esp_err_t   okAvviso(Res* s, const ErrBuf& avviso);              // come ok(), con il campo "avviso" se non e vuoto
esp_err_t   ko(Res* s, const char* e, const char* code = "error");   // codice HTTP dal "code" (regole API 10-11)
inline esp_err_t ko(Res* s, const ErrBuf& e, const char* code = "error") { return ko(s, e.c_str(), code); }
esp_err_t   notFound(Res* s);
esp_err_t   sendFile(Res* s, const char* fsPath, const char* contentType, bool download, size_t salta = 0);   // un file della memoria interna (vos_web_sendfile.cpp)
bool        sendRisFile(Res* s, RisFile rf, const char* contentType, bool gzip, const char* cache, esp_err_t& err);   // un file di /usr/share/vesevos controllato con SHA256SUMS; false = manca o non e valido (vos_web_sendfile.cpp)
void        tokenTo(Req* r, char* out, size_t cap);             // cookie di sessione in out ("" se manca)
bool        csrfBlocked(Req* r);                                // true = richiesta partita da un altro sito (CSRF): da rifiutare
int         userOf(Req* r);                                     // utente della sessione di questa richiesta, -1 se non c'e
void        whoTo(const Ctx& c, char* out, size_t n);           // "web <utente> <ip>" per il registro
void        add(PsychicHttpServer* srv, bool secure, const char* path, int method, uint8_t lvl, Handler h);   // registra con livello di accesso
std::string svcJson(int role);   // role: i dettagli dei moduli ELF (solo con VOS_WITH_ELF) li vede solo l'Admin
#define SETTINGS_JSON_MAX ALIAS_JSON_MAX   // impostazioni di base (circa 1 KB) + alias e descrizioni delle periferiche
bool        settingsJson(HeapBuf& out);                         // false = manca la memoria o supera il tetto
void        delayedRestart(void*);
void        delayedSleep(void*);
esp_err_t   sendManifest(Res* s);                                 // "/manifest.webmanifest": il manifest dell'app web con il nome della scheda (vos_web_pwa.cpp)
esp_err_t   sendIcona(Res* s, int which);                      // "/icon-192.png", "/icon-512.png", "/apple-touch-icon.png" (which = 192, 512 o 180)
esp_err_t   sendTema(Res* s);                                     // "/tema.css": il tema scelto (/etc/tema.css) se valido, altrimenti un commento (vos_web_tema.cpp)
esp_err_t   sendPage(Res* s);                                     // "/": la pagina da /usr/share/vesevos/html.vrs, altrimenti quella di emergenza (vos_web_pagina.cpp)
void        paginaEsitoAzzera();                                  // dopo un caricamento .vrs riuscito: il prossimo "/" ricontrolla il file per intero
esp_err_t   sendEmergenza(Res* s, bool lingua = false);                // pagina di emergenza (vos_web_emergenza.cpp); lingua = file di lingua in errore
void        routeRisorse(PsychicHttpServer* S, bool sec);         // POST /api/risorse/carica, solo Admin (vos_web_risorse.cpp)
#define COOKIE_ATTRS "; Path=/; HttpOnly; SameSite=Strict"   // + "; Secure" sotto HTTPS
esp_err_t   loginDone(Res* s, Ctx& c, int idx);

// Pezzi di JSON dentro un HeapBuf: ,"chiave":numero / true|false / "testo protetto".
inline void jsonNum(HeapBuf& o, const char* key, long v) { char t[40]; snprintf(t, sizeof(t), ",\"%s\":%ld", key, v); o.add(t); }
inline void jsonBool(HeapBuf& o, const char* key, bool v) { o.add(",\""); o.add(key); o.add(v ? "\":true" : "\":false"); }
inline void jsonStr(HeapBuf& o, const char* key, const char* v) { o.add(",\""); o.add(key); o.add("\":\""); o.addJson(v, strlen(v)); o.add('"'); }
void startHttpRedirect(uint16_t port);   // porta HTTP: solo il redirect verso HTTPS (vos_web.cpp; lo usa anche vos_web_sonno.cpp)
}  // namespace webx
using namespace webx;

// gruppi di percorsi (uno per file); routes() in vos_web.cpp li chiama tutti
void routesAuth(PsychicHttpServer* S, bool sec);    // vos_web_auth.cpp : accesso, MFA, utenti
void routesDev(PsychicHttpServer* S, bool sec);     // vos_web_dev.cpp  : periferiche, pin, LED, automazioni
void routesSys(PsychicHttpServer* S, bool sec);     // vos_web_sys.cpp  : MQTT, autodiagnosi, ora, localizzazione
void routesNet(PsychicHttpServer* S, bool sec);     // vos_web_net.cpp  : configurazione, filtro IP, watchdog, servizi di rete, HTTPS
void routesFiles(PsychicHttpServer* S, bool sec);   // vos_web_files.cpp: rete tra schede, Bluetooth, file
#if VOS_WITH_ELF
void routesElf(PsychicHttpServer* S, bool sec);     // vos_web_elf.cpp: moduli ELF (elenco, avvio, stop, quarantena)
#endif
void routesProg(PsychicHttpServer* S, bool sec);    // vos_web_prog.cpp: programmi in corso, sottosistemi vdb e vde, Funzionalita, avvio automatico
void routesScript(PsychicHttpServer* S, bool sec);  // vos_web_script.cpp: pagina Script (elenco, stato, avvio, stop)
void routesApp(PsychicHttpServer* S, bool sec);     // vos_web_app.cpp: pagina App (elenco e controllo dei file .vab)
#if VOS_WITH_REC
void routesRec(PsychicHttpServer* S, bool sec);    // vos_web_rec.cpp: pagina Registratore
#endif
void routesCoproc(PsychicHttpServer* S, bool sec);  // vos_web_coproc.cpp: pagina Coprocessore (sola lettura)
void routesAgg(PsychicHttpServer* S, bool sec);     // vos_web_agg.cpp: pagina Aggiornamenti
void routesEventi(PsychicHttpServer* S, bool sec);  // vos_web_eventi.cpp: pagina Eventi di sicurezza
void routesUpd(PsychicHttpServer* S, bool sec);     // vos_web_upd.cpp: aggiornamento tramite recovery (ordine in NVS, esito)

#endif  // VOS_WITH_WEB
