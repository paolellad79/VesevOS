// Tabella delle funzioni VesevOS della scheda (vedi vos_funzioni_api.h).
// Il gruppo e il ruolo minimo seguono i controlli nei file vos_funzioni*.cpp
// (funzioniRichiedeFunz, needAdmin, funzioniRegistraBle, ioSet).
#include "vos_funzioni_api.h"
#include "../core/vos_heapbuf.h"
#include "../core/vos_common.h"
#include <string.h>

const InfoFunzione kElencoFunzioni[] = {
  // base
  {"led_rgb1",      "base",  "operatore", "colora il LED a colori (led_rgb1)"},
  {"led1",          "base",  "operatore", "accende, spegne o fa lampeggiare il LED monocromatico led1 (solo schede che lo hanno)"},
  {"act",           "base",  "operatore", "esegue un comando della shell"},
  {"btn",           "base",  "operatore", "click liberi del tasto BOOT (0 = nessuno)"},
  {"temp",          "base",  "operatore", "temperatura del chip in gradi"},
  {"cmd",           "base",  "operatore", "comando del driver (solo nei comandi)"},
  {"args",          "base",  "operatore", "argomenti del comando (solo nei comandi)"},
  // log e tempo
  {"log",           "log",   "operatore", "scrive una riga nel registro"},
  {"logtail",       "log",   "operatore", "legge le ultime righe del registro"},
  {"time",          "time",  "operatore", "ora attuale della scheda"},
  {"millis",        "time",  "operatore", "millisecondi dall'avvio"},
  {"sleep",         "time",  "operatore", "pausa in millisecondi"},
  {"uptime",        "time",  "operatore", "secondi dall'avvio"},
  {"delay_us",      "time",  "operatore", "pausa in microsecondi (massimo 10000)"},
  // rete
  {"mqtt",          "rete",  "operatore", "invia un messaggio MQTT"},
  {"scarica",       "rete",  "operatore", "scarica un file https (massimo 32 KB)"},
  // gpio, i2c, spi
  {"gpio_mode",     "gpio",  "admin",     "imposta la modalita di un pin"},
  {"gpio_read",     "gpio",  "operatore", "legge un pin"},
  {"gpio_write",    "gpio",  "admin",     "scrive su un pin"},
  {"i2c_probe",     "i2c",   "operatore", "dice se un dispositivo I2C risponde"},
  {"i2c_read",      "i2c",   "operatore", "legge dati da I2C"},
  {"i2c_write",     "i2c",   "admin",     "scrive dati su I2C"},
  {"spi_transfer",  "spi",   "admin",     "scambia dati su SPI"},
  // microSD
  {"sd_status",     "sd",    "operatore", "stato della microSD"},
  {"sd_read",       "sd",    "operatore", "legge un file dalla microSD"},
  {"sd_write",      "sd",    "admin",     "scrive un file sulla microSD"},
  {"sd_mount",      "sd",    "admin",     "monta la microSD"},
  {"sd_eject",      "sd",    "admin",     "smonta la microSD"},
  {"sd_format",     "sd",    "admin",     "formatta la microSD"},
  {"sd_mkdir",      "sd",    "admin",     "crea una cartella sulla microSD"},
  {"sd_rm",         "sd",    "admin",     "cancella un file o una cartella"},
  // file e dati delle app
  {"listdir",       "files", "operatore", "elenca il contenuto di una cartella"},
  {"stat",          "files", "operatore", "informazioni su un file o una cartella"},
  {"data_dir",      "files", "operatore", "cartella dei dati dell'app"},
  {"data_read",     "files", "operatore", "legge un file dei dati dell'app"},
  {"data_write",    "files", "operatore", "scrive un file dei dati dell'app"},
  {"data_rm",       "files", "operatore", "cancella un file dei dati dell'app"},
  // funzionalita e driver
  {"dev_get",       "dev",   "operatore", "legge un valore di un driver"},
  {"dev_set",       "dev",   "admin",     "imposta un valore di un driver (da verificare)"},
#if VOS_WITH_PWM
  {"pwm",           "dev",   "operatore", "duty 0-100 di una periferica PWM; la frequenza (10-40000 Hz) solo l'Admin"},
#endif
#if VOS_WITH_CONTATORE
  {"contatore",     "dev",   "operatore", "impulsi contati da un contatore; con azzera vero riparte da 0"},
#endif
  // Bluetooth
  {"ble_status",    "ble",   "operatore", "stato del Bluetooth"},
  {"ble_on",        "ble",   "operatore", "accende il Bluetooth"},
  {"ble_off",       "ble",   "operatore", "spegne il Bluetooth"},
  {"ble_name",      "ble",   "operatore", "nome del Bluetooth"},
  {"ble_adv",       "ble",   "operatore", "annuncio Bluetooth"},
  {"ble_service",   "ble",   "operatore", "crea un servizio Bluetooth"},
  {"ble_set",       "ble",   "operatore", "imposta un valore Bluetooth"},
  {"ble_notify",    "ble",   "operatore", "invia una notifica Bluetooth"},
  {"ble_disconnect","ble",   "operatore", "chiude la connessione Bluetooth"},
  {"ble_passkey",   "ble",   "admin",     "codice di accoppiamento Bluetooth"},
#if VOS_WITH_THREAD
  // Rete Thread (H2, C6): solo app con thread in use=; le funzioni "admin" solo nelle app con who=admin
  {"thread_stato",      "thread", "operatore", "ruolo sulla rete Thread"},
  {"thread_indirizzi",  "thread", "operatore", "indirizzi IPv6 sulla rete Thread"},
  {"thread_rete_nome",  "thread", "operatore", "nome della rete Thread salvata (non segreto)"},
#if VOS_WITH_THREAD_RETE
  {"thread_dispositivi", "thread", "operatore", "vicini sulla rete Thread, nel formato del controllo radar"},
#endif
  {"thread_udp_apri",  "thread", "operatore", "apre una porta UDP sulla rete Thread"},
  {"thread_udp_invia",  "thread", "operatore", "invia un messaggio UDP sulla rete Thread"},
  {"thread_udp_ricevi", "thread", "operatore", "legge un messaggio UDP ricevuto"},
  {"thread_udp_chiudi", "thread", "operatore", "chiude la porta UDP"},
  {"thread_on",         "thread", "admin",     "accende la rete Thread"},
  {"thread_off",        "thread", "admin",     "spegne la rete Thread"},
  {"thread_router",     "thread", "admin",     "la scheda puo fare da router"},
  {"thread_dataset",    "thread", "admin",     "imposta o legge il dataset (segreto)"},
#if VOS_WITH_THREAD_RETE_NUOVA
  {"thread_rete_nuova", "thread", "admin",     "crea una rete Thread nuova con il nome dato (la scheda ne e il capo)"},
#endif
#if VOS_WITH_THREAD_INGRESSO
  {"thread_codice",     "thread", "admin",     "imposta o cancella (\"\") il codice di ingresso"},
#endif
#if VOS_WITH_THREAD_FINESTRA
  {"thread_finestra_apri", "thread", "admin",  "apre l'ingresso nella rete per 1-15 minuti a chi conosce il codice"},
  {"thread_finestra_stato", "thread", "admin", "stato dell'ingresso nella rete: chiusa, in apertura, aperta"},
#endif
  // Ponte verso il Wi-Fi di casa: c'e solo sulla C6; sulle altre schede Thread le funzioni rispondono con un errore chiaro
  {"thread_ponte_stato", "thread", "operatore", "stato del ponte tra la rete Thread e il Wi-Fi di casa"},
  {"thread_ponte_on",    "thread", "admin",     "accende il ponte tra la rete Thread e il Wi-Fi di casa (NAT64)"},
  {"thread_ponte_off",   "thread", "admin",     "spegne il ponte tra la rete Thread e il Wi-Fi di casa"},
#if VOS_WITH_THREAD_CERCA
  {"thread_cerca_reti",  "thread", "admin",     "reti Thread vicine: avvia (in corso), poi alla chiamata dopo la lista"},
#endif
#endif
};

const int kNElencoFunzioni = sizeof(kElencoFunzioni) / sizeof(kElencoFunzioni[0]);

// Sigla della scheda nel JSON. Il chip sta in boards/ (VOS_CHIP vale "ESP32-S3"): per C3, H2, C6 cambiare qui.
static const char kSiglaScheda[] = "S3";

// Ruolo in forma breve: "admin" oppure "op" (operatore).
static const char* ruoloBreve(const char* ruolo) {
  return strcmp(ruolo, "admin") == 0 ? "admin" : "op";
}

bool funzioniApiJson(HeapBuf& o) {
  o.add("{\"scheda\":\"");
  o.add(kSiglaScheda);
  o.add("\",\"funzioni\":[");
  for (int i = 0; i < kNElencoFunzioni; i++) {
    const InfoFunzione& f = kElencoFunzioni[i];
    if (i > 0) o.add(',');
    o.add("{\"n\":\"");
    o.addJson(f.nome);
    o.add("\",\"g\":\"");
    o.addJson(f.gruppo);
    o.add("\",\"r\":\"");
    o.add(ruoloBreve(f.ruolo));
    o.add("\"}");
  }
  o.add("]}");
  return !o.oom() && !o.over();
}
