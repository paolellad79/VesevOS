# Cronologia delle versioni

## 1.8.38 (non rilasciata, 28/11/2026) - rfkill: ogni radio si spegne e si accende da sola

- Tutte le schede (S3, C3, C6, H2): le radio si bloccano UNA PER UNA. Le radio presenti si riconoscono a runtime dal chip (`esp_chip_info`, campo features: Wi-Fi, Bluetooth LE, 802.15.4) incrociato con cio che il firmware porta (`VOS_HAS_WIFI`, `VOS_WITH_BLE`, `VOS_WITH_THREAD`/`VOS_WITH_802154`, `VOS_WITH_MESH`). Stati: attiva, bloccata, non presente (il chip non la ha), non nel firmware.
- Shell: comando nuovo `rfkill [list]` (Operatore) e `rfkill block|unblock <wifi|hotspot|bluetooth|thread|espnow|all>` (solo Admin); `wlan` vale `wifi`. `block all` = modo aereo fisso (solo a mano); `unblock all` toglie tutti i blocchi e il modo aereo. `airplane` resta com'era.
- La scelta si salva nella configurazione (sezione `radio`, chiavi `wifi_bloccato`, `hotspot_bloccato`, `bluetooth_bloccato`, `thread_bloccato`, `espnow_bloccato`) e vale al riavvio.
- Wi-Fi di casa e hotspot separati: Wi-Fi bloccato = la scheda non si collega alla rete di casa (l'hotspot parte di soccorso se non e bloccato); hotspot bloccato = non parte MAI, nemmeno di soccorso; tutti e due bloccati = radio Wi-Fi spenta (Thread e Bluetooth restano come sono). Stato della rete "Wi-Fi spento".
- Bluetooth, Thread (e radio 802.15.4) ed ESP-NOW bloccati: si spengono subito e rifiutano l'accensione con "Radio bloccata: rfkill unblock per sbloccarla" (controllo unico `cfgRadioNo`, che vale anche per il modo aereo). Sbloccare non accende niente: la radio la riaccende chi la usa.
- Soccorso: 1 click del tasto BOOT (azione "Esce dal modo aereo e sblocca Wi-Fi e hotspot") sblocca Wi-Fi di casa e hotspot; resta la shell seriale.
- C6, modalita Thread CLIENT: la radio Wi-Fi resta spenta del tutto (niente Wi-Fi di casa ne hotspot), senza cambiare le scelte di rfkill; in modalita PONTE il Wi-Fi resta acceso; tornando al modo normale torna tutto come da configurazione. Con Thread bloccato la modalita Thread non parte (si riparte in modo normale).
- Pagina: Dispositivi > Radio, card "Interruttori radio": sotto "Radio generale" un interruttore per ogni radio presente (le assenti non si mostrano); bloccare Wi-Fi di casa o hotspot chiede conferma. Rotte `GET /api/rfkill` (Operatore) e `POST /api/rfkill` (solo Admin).
- Manuale: voce `@rfkill` (il manuale resta alla versione 4, non ancora pubblicata).
- Flag di scheda nuovo `VOS_BOARD_RFKILL` (1 su S3, C3, C6, H2) e `VOS_WITH_RFKILL`.
- C6: `VOS_BOARD_THREAD_RETE_NUOVA` di nuovo 0 (spenta dopo la prova inversa: C6 solo ponte), anche per fare spazio in flash.
- Il modo aereo e stato spostato senza cambiamenti da `vos_net.cpp` (500 righe) a `net/vos_net_aereo.cpp`; gli include comuni stanno in `net/vos_net_int.h`; le regole Wi-Fi/hotspot sono funzioni pure in `net/vos_net_regole.h` (provate sul computer).

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `VesevOS/src/net/vos_net.cpp` | 37 | 101 | nuove `wifiSpegni`, `wifiCasaOk`, `wifiTenutaSpenta`; cambiate `airEnter`, `apAllowed`, `netStatusJson`, `netTask`; tolte (spostate) `netAirplane`, `netAirplaneOn`, `netAirplaneOff`, `netAirplaneText`, `airCheck` |
| `VesevOS/src/net/vos_net_aereo.cpp` (nuovo) | 76 | 0 | `netAirplane`, `netAirplaneOn`, `netAirplaneOff`, `netAirplaneText` (spostate), `netAereoControlla` (era `airCheck`), nuove `netAereoRichiesto`, `netAereoFinito` |
| `VesevOS/src/net/vos_net_int.h` (nuovo) | 33 | 0 | include comuni del task di rete, dichiarazioni del modo aereo |
| `VesevOS/src/net/vos_net_regole.h` (nuovo) | 16 | 0 | `regolaWifiCasa`, `regolaHotspot`, `regolaWifiSpento` |
| `VesevOS/src/packages/vos_rfkill.cpp`, `.h` (nuovi) | 105+28 | 0 | `rfkillNome`, `rfkillStato`, `rfkillImposta`, `rfkillJson`, `rfkillSbloccaWifi`; interne `nelFirmware`, `cerca`, `salva`, `tutte` |
| `VesevOS/src/interfaces/vos_shell_rfkill.cpp` (nuovo) | 52 | 0 | `shCmdRfkill`; interne `statoTesto`, `elenco` |
| `VesevOS/src/interfaces/vos_shell.cpp`, `vos_shell_int.h`, `vos_shell_roles.cpp`, `vos_shell_cmdtab.cpp`, `vos_shell_complete_data.cpp` | 2+1+1+3+3 | 1+0+0+0+0 | `shellExec` (chiamata a `shCmdRfkill`); tabelle |
| `VesevOS/src/interfaces/vos_web_net.cpp` | 19 | 0 | nuova `rfkillReply`; `routesNet` (rotte `/api/rfkill`) |
| `VesevOS/src/core/vos_config.h`, `vos_config.cpp`, `vos_config_int.h`, `vos_config_export.cpp`, `vos_config_import.cpp` | 10+12+6+4+8 | 0+1+0+0+0 | nuova `cfgRadioNo`; `cfgDefaults`, `cfgExport`, `cfgImport` (sezione `radio`) |
| `VesevOS/src/core/vos_thread.cpp`, `vos_thread_ingresso.cpp`, `vos_radio154.cpp` | 1+1+1 | 4+4+4 | `threadAccendiDentro`, `threadIngressoAvvia`, `radio154Accendi` (controllo `cfgRadioNo`) |
| `VesevOS/src/core/vos_thread_modo.cpp`, `vos_thread.h` | 9+1 | 1 | nuova `threadModoClient`; `parametriPronti` |
| `VesevOS/src/core/vos_hooks.h` | 2 | 0 | gancio `wifiTenutaSpenta`, `hookWifiTenutaSpenta` |
| `VesevOS/src/core/vos_sys.cpp`, `vos_sys.h` | 10+1 | 0 | nuova `sysRadioChip` |
| `VesevOS/src/drivers/vos_drv_sys.cpp`, `vos_drv_sys.h` | 10+5 | 0 | nuova `drvChipRadio` |
| `VesevOS/src/packages/vos_btn.cpp` | 3 | 1 | `run`, `btnActName` |
| `VesevOS/src/packages/vos_ble.cpp`, `vos_ble_shell.cpp`, `vos_mesh.cpp` | 2+5+1 | 2+4+1 | `precheck`, `startNow`, `bleShellFinestraApri`, `shellTick`, `bleShellServizio`, `meshStart` |
| `VesevOS/src/vos_wire.cpp` | 1 | 0 | `vosWire` (gancio) |
| `VesevOS/src/boards/vos_board.h`, `vos_packages.h`, 4 file di scheda | 3+3+4 | 0+0+1 | nessuna (VOS_BOARD_RFKILL, VOS_WITH_RFKILL; C6 VOS_BOARD_THREAD_RETE_NUOVA 0) |
| `VesevOS/src/core/vos_common.h` | 1 | 1 | nessuna (VOS_VERSION 1.8.38) |
| `web/src/js_wireless.js`, `pagine_dispositivi.html` | 45+2 | 1 | `radLoad`; nuove `rfNome`, `rfDraw`, `rfLoad`, `rfSave`, `rfSend` |
| `tools/api_notes.txt`, `tools/data/manuale_src.txt`, `tools/lang_src.json`, `tools/stub/esp_chip_info.h` | 2+7+~130+5 | 0+0+~10+0 | voce `@rfkill`; 22 testi nuovi, 2 rinominati; bit CHIP_FEATURE_* nello stub |

Conteggi fatti a mano (il worktree aveva gia modifiche non registrate rispetto a git). Generati: `web/index.html`, `lang/*`, `core/vos_risorse_copie.h`, `docs/API.md`, `docs/API.en.md`, `tools/api_routes.txt`.

## 1.8.37a (non rilasciata, 28/11/2026) - Prova della radio Thread sulla C6

- C6: riaccesa la creazione di una rete Thread nuova, per provare se la H2 sente una rete creata dalla C6.

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `VesevOS/src/boards/vos_board_c6_supermini.h` | 1 | 1 | nessuna (VOS_BOARD_THREAD_RETE_NUOVA 1) |
| `VesevOS/src/core/vos_common.h` | 1 | 1 | nessuna (VOS_VERSION) |

## 1.8.37 (non rilasciata, 28/11/2026) - Ricerca delle reti Thread vicine e correzioni

- C6 e H2: funzione nuova `thread_cerca_reti()` per le app (who=admin) e per gli script e `vsh` dell'Amministratore: cerca le reti Thread vicine (MLE Discovery di OpenThread, `otThreadDiscover`, tutti i canali ammessi nel paese, circa 5 s). NON aspetta: la prima chiamata avvia la ricerca e risponde `"in corso"`; la chiamata dopo la fine della ricerca restituisce la lista di mappe `{nome, canale, pan, rssi, lqi, ingresso}` (`ingresso` vero = la rete accetta nuovi dispositivi: dati di guida non vuoti); la chiamata successiva avvia una ricerca nuova. Al massimo 16 reti (piu router della stessa rete = una voce). Serve Thread acceso; errore chiaro se Thread e spento o se c'e un ingresso con codice in corso (usa la stessa ricerca). La propria rete non compare (OpenThread non risponde alla ricerca con lo stesso PAN esteso). Dalla shell: `vsh print(thread_cerca_reti())`, poi dopo 6 secondi lo stesso comando stampa l'elenco. Flag di scheda `VOS_BOARD_THREAD_CERCA` (C6 = 1, H2 = 1, S3 e C3 = 0), dipendenza da `VOS_WITH_THREAD` in `vos_dipendenze.h`.
- App `thread-mappa` versione 2 (consegna/app, vedi `changelog/app.md`): tasto "Cerca reti vicine" e riga "Reti vicine".
- Pagina web: se all'avvio il Wi-Fi di casa non e ancora collegato, HTTPS non si arrende piu: aspetta la rete e parte quando il Wi-Fi si collega (il task di rete chiama `webStart` al collegamento); HTTP (solo redirect) parte insieme. La riga gialla del registro ora dice la causa vera e compare solo se HTTPS non parte con la rete pronta.
- Modalita Thread: se la rete salvata ha lo stesso nome di quella scelta ma la scheda non e mai entrata con questi parametri e dopo 20 s non e collegata, si usa il codice di ingresso (il tetto di 1 minuto e la riga ATTENZIONE restano).
- Registro di sicurezza: Thread comandato da `vsh` dice "(shell)", da uno script "(script <nome>)", da un'app "(app <nome>)" (prima "(app )").
- Shell: `ip`, `ip a` stampano interfacce (lo, wlan0, ap0), stato, MAC e indirizzo IPv4 con il prefisso, come in una shell classica (prima il JSON grezzo; `wifi` resta in JSON). Sulla H2: "Questa scheda non ha il Wi-Fi".
- Shell: `crash` suggerisce il programma giusto per il chip (`VOS_ADDR2LINE` del file di scheda: riscv32-esp-elf-addr2line su C3, C6, H2).
- Shell: riga della seriale e della shell Bluetooth portata a 512 caratteri (prima 200), riga di conferma a 520.
- Avviso del compilatore in `vos_funzioni_dev.cpp` (variabili forse non inizializzate): inizializzate.
- Pagina di accesso: i campi stanno in un modulo vero (`form`, `name="username"` e `"password"`, invio con Invio o Entra), cosi il browser riconosce l'accesso; il modo di accesso (sfida con nonce e HMAC) non cambia.
- Traduzione cinese di "Salti" corretta ("跳数", numero di salti di rete).
- `webSospendi` e `webRiprendi` spostate senza cambiamenti in `vos_web_sonno.cpp` (vos_web.cpp sotto le 500 righe).

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `VesevOS/src/drivers/vos_drv_thread_cerca.cpp` (nuovo) | 122 | 0 | `drvThreadCercaAvvia`, `drvThreadCercaStato`, `drvThreadCercaLeggi`; interne `guidaAperta`, `cercaRete`, `nuovaRete`, `suRisposta` |
| `VesevOS/src/drivers/vos_drv_thread.h` | 25 | 0 | `ThreadReteVista`, `ThreadCercaStato`, `ThreadCercaAvvio`, dichiarazioni |
| `VesevOS/src/core/vos_thread_cerca.cpp` (nuovo) | 43 | 0 | `threadCercaAvvia`, `threadCercaEsito` |
| `VesevOS/src/core/vos_thread.h` | 9 | 0 | dichiarazioni della ricerca |
| `VesevOS/src/core/vos_thread_modo.cpp` | 8 | 1 | `avvia` |
| `VesevOS/src/core/vos_crash.cpp`, `vos_crash.h` | 1+1 | 1+1 | `crashText` |
| `VesevOS/src/core/vos_common.h` | 1 | 1 | nessuna (VOS_VERSION 1.8.37) |
| `VesevOS/src/boards/vos_board.h`, `vos_packages.h`, `vos_dipendenze.h`, 4 file di scheda | 3+3+3+4 | 0 | nessuna (VOS_BOARD_THREAD_CERCA, VOS_WITH_THREAD_CERCA) |
| `VesevOS/src/packages/vos_funzioni_thread.cpp`, `.h` | 61+14 | 1 | nuova `bfThreadCercaReti`, `ThreadAppRete`; `chiSono`, `funzioniRegistraThread` |
| `VesevOS/src/packages/vos_funzioni_api.cpp` | 3 | 0 | voce `thread_cerca_reti` |
| `VesevOS/src/packages/vos_funzioni_dev.cpp` | 3 | 1 | `leggiNodo` |
| `VesevOS/src/vos_wire.cpp` | 25 | 0 | nuove `thCercaAvvia`, `thCercaEsito` |
| `VesevOS/src/interfaces/vos_web.cpp` | 26 | 26 | nuova `httpsAccendi`; `startHttps`, `webStart`, `startHttpRedirect` (ora `webx::`); tolte `webSospendi`, `webRiprendi` (spostate) |
| `VesevOS/src/interfaces/vos_web_sonno.cpp` (nuovo) | 31 | 0 | `webSospendi`, `webRiprendi` (spostate da vos_web.cpp) |
| `VesevOS/src/interfaces/vos_web_int.h` | 1 | 0 | dichiarazione di `webx::startHttpRedirect` |
| `VesevOS/src/net/vos_net.cpp` | 1 | 1 | `netTask` |
| `VesevOS/src/interfaces/vos_shell_net.cpp` | 33 | 1 | nuove `ipMostra`, `ipRigaInet`; comando `ip` |
| `VesevOS/src/interfaces/vos_shell_cmdtab.cpp` | 1 | 1 | voce `ip` |
| `VesevOS/src/interfaces/vos_shell.cpp`, `vos_shell_ble.cpp`, `vos_shell_ask.cpp` | 1+1+1 | 1+1+1 | nessuna (SER_LINE_MAX, RIGA_MAX, ASK_LINE_MAX) |
| `web/src/body_top.html`, `js_accesso.js`, `style_pagine.css` | 11+5+1 | 9+5+1 | nuova `lInvia` (al posto di `lKey`) |
| `tools/lang_src.json`, `tools/zh_cache.json` | 56+1 | 16+1 | 8 testi nuovi, 3 tolti, "Salti" in cinese |

Generati: `web/index.html`, `VesevOS/src/*/vos_page.h`, `lang/*`, `core/vos_risorse_copie.h`, `docs/API.md`, `docs/API.en.md`.

## 1.8.36 (non rilasciata, 27/11/2026) - Modalita Thread client e ponte (C6)

- C6: nuova MODALITA THREAD PONTE. Dall'app thread-nat (versione 2) o dalla shell si salvano nome della rete, codice di ingresso e ponte verso internet (NAT64); al secondo OK la scheda si riavvia con Thread acceso e SENZA pagina web (niente HTTPS ne redirect HTTP; restano Wi-Fi, mDNS, ora e shell). Il firmware da solo accende Thread, entra nella rete come dispositivo (con il codice se la rete salvata non e quella scelta) e accende il ponte.
- Vale l'ultima modalita anche dopo uno spegnimento. Dopo un crash o un watchdog la scheda riparte in modo normale e lo scrive nel registro.
- La prima volta dopo la configurazione, se la scheda non entra nella rete entro 1 minuto (valore per scheda `VOS_THREAD_MODO_TETTO_MS`), scrive una riga ATTENZIONE con l'errore preciso (codice sbagliato, nessuna rete trovata, la rete non ha risposto, canale non ammesso, rete con un altro nome...) e si riavvia in modo normale.
- Tasto BOOT: sulla C6 i 2 click entrano ed escono dalla modalita (azione nuova `thread-mode` di `btn`; senza parametri salvati: messaggio e nessun riavvio).
- C6: DUE modalita Thread. CLIENT (app thread-client versione 2, oppure `vesevos-thread set client ...`): la scheda e solo un dispositivo della rete, senza ponte. PONTE (app thread-nat versione 2, oppure `vesevos-thread set ponte ...`): dispositivo e ponte NAT64 verso la rete di casa. Vale l'ultima modalita salvata; i 2 click dal modo normale rientrano nell'ultima.
- Shell: comando nuovo `vesevos-thread [status|set <client|ponte> <codice|-> <rete>|on|off]`, solo Amministratore; `status` dice la modalita in uso e quella salvata.
- C6: spente la finestra di ingresso lato rete (commissioner) e la creazione di una rete nuova (`VOS_BOARD_THREAD_FINESTRA 0`, `VOS_BOARD_THREAD_RETE_NUOVA 0`; codice non tolto) e `CONFIG_OPENTHREAD_COMMISSIONER=n` in `idf/sdkconfig.defaults.c6`: la C6 fa da ponte tra Thread e LAN ed entra in una rete gia fatta. L'ingresso con il codice (joiner) resta. Spazio liberato stimato: circa 4,7 KB di codice nostro (misura con gli stub, -Os) piu circa 5,4 KB della libreria del commissario (stima, da misurare con la build vera).
- App: `thread_rete_nuova`, `thread_finestra_apri` e `thread_finestra_stato` ci sono su tutte le schede Thread; dove mancano (C6) le prime due danno un errore chiaro ("non presente su questa scheda") e la terza risponde "non presente su questa scheda": l'app thread-router sulla C6 lo mostra nella riga Esito invece di non partire.
- App: funzioni nuove `thread_modo()`, `thread_modo_imposta(rete, codice, ponte)`, `thread_modo_entra()` (solo Amministratore; sulla H2 danno un errore chiaro).
- Ingresso Thread: l'esito fallito ora dice il motivo in parole (codice sbagliato, nessuna rete aperta, nessuna risposta) oltre al numero.
- Flag di scheda `VOS_BOARD_MODO_THREAD` (C6 = 1, altre 0) con le dipendenze in `vos_dipendenze.h` (Thread, ingresso, Wi-Fi, pagina).

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `VesevOS/src/core/vos_thread_modo.cpp` (nuovo) | 241 | 0 | `threadModoAvvio`, `threadModoTick`, `threadModoAttivo`, `threadModoLeggi`, `threadModoImposta`, `threadModoCambia`; interne `salvaStato`, `tocca`, `parametriPronti`, `fallito`, `segnaErrore`, `avvia`, `accendiPonte`, `attendi` |
| `VesevOS/src/interfaces/vos_shell_thread.cpp` (nuovo) | 68 | 0 | `shThread`; interne `siNo`, `mostra`, `imposta`, `cambia` |
| `VesevOS/src/core/vos_thread.h` | 33 | 2 | dichiarazioni della modalita, `ThreadModoInfo`; tolta la dichiarazione di `threadNomeReteValido` |
| `VesevOS/src/core/vos_thread.cpp` | 1 | 0 | `threadTick` (chiama `threadModoTick`) |
| `VesevOS/src/core/vos_thread_codice.h` | 16 | 1 | `threadNomeReteValido` (spostata qui, ora inline) |
| `VesevOS/src/core/vos_thread_nuova.cpp` | 1 | 11 | tolta `threadNomeReteValido` (spostata) |
| `VesevOS/src/core/vos_thread_ingresso.cpp` | 16 | 2 | `chiudi`, `threadIngressoTickDentro`; nuove `threadIngressoMotivo`, `erroreTesto` |
| `VesevOS/src/core/vos_thread_int.h` | 1 | 0 | `threadIngressoMotivo` |
| `VesevOS/src/core/vos_config.h`, `vos_config.cpp` | 2+3 | 0 | `cfgDefaults`, `cfgBtnAzioneDisponibile` (azione 5) |
| `VesevOS/src/core/vos_config_import.cpp`, `vos_config_export.cpp` | 7+4 | 0 | chiavi `rete` e `ponte` della sezione thread |
| `VesevOS/src/core/vos_common.h` | 1 | 1 | nessuna (VOS_VERSION 1.8.36) |
| `VesevOS/src/boards/vos_board.h`, `vos_board_c6_supermini.h`, `vos_packages.h`, `vos_dipendenze.h` | 7+3+3+17 | 1+1 | nessuna (VOS_BOARD_MODO_THREAD, VOS_THREAD_MODO_TETTO_MS, VOS_WITH_MODO_THREAD, VOS_BTN_FABBRICA_2 5 sulla C6) |
| `VesevOS/src/packages/vos_funzioni_thread.h`, `.cpp` | 17+62 | 3 | `ThreadAppModo`, `threadAppOps` (nuova); nuove `bfThreadModo`, `bfThreadModoImposta`, `bfThreadModoEntra`, `argSiNo`, `modoPresente`; `funzioniRegistraThread` |
| `VesevOS/src/packages/vos_btn.h`, `.cpp` | 6+16 | 1 | `BA_MODO_THREAD`, `btnModoCollega` (nuova), `modoThread` (nuova), `btnActName`, `run` |
| `VesevOS/src/interfaces/vos_shell_int.h`, `_services`, `_roles`, `_cmdtab`, `_complete_data`, `_net` | 1+3+1+5+3+4 | 0+0+0+1+1+1 | `shCmdVesevos`; azione `thread-mode` di `btn` |
| `VesevOS/src/vos_wire.cpp` | 27 | 0 | nuove `thModoLeggi`, `thModoImposta`, `thModoCambia`, `thModoTasto`; `vosWire` |
| `VesevOS/src/vos_main.cpp` | 1 | 0 | `vosSetup` (chiama `threadModoAvvio`) |
| `tools/lang_src.json` | 19 voci | 0 | testi nuovi in it/en/es/de/zh |

Seconda parte (modalita client, finestra e rete nuova spente sulla C6):

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `VesevOS/src/interfaces/vos_shell_thread.cpp` | 9 | 7 | `mostra` (modalita in uso e salvata), `imposta` (`client|ponte` al posto di `nat64-on|nat64-off`) |
| `VesevOS/src/interfaces/vos_shell_cmdtab.cpp`, `_complete_data.cpp`, `_roles.cpp`, `vos_shell_int.h` | 1+1+1+1 | 1+1+1+1 | nessuna (aiuto e completamento `client ponte`) |
| `VesevOS/src/packages/vos_funzioni_thread.cpp` | 9 | 6 | `bfThreadReteNuova`, `bfThreadFinestraApri`, `bfThreadFinestraStato` (errore chiaro senza la primitiva), `funzioniRegistraThread` (sempre registrate) |
| `VesevOS/src/packages/vos_funzioni_thread.h`, `vos_btn.h` | 1+1 | 1+1 | nessuna (commenti) |
| `VesevOS/src/core/vos_thread.h` | 9 | 5 | nessuna (regole delle due modalita) |
| `VesevOS/src/core/vos_thread_modo.cpp` | 3 | 3 | `threadModoAvvio` (la riga dice client o ponte) |
| `VesevOS/src/boards/vos_board_c6_supermini.h` | 4 | 3 | nessuna (VOS_BOARD_THREAD_FINESTRA 0, VOS_BOARD_THREAD_RETE_NUOVA 0) |
| `VesevOS/src/boards/vos_board.h`, `vos_packages.h`, `vos_dipendenze.h` | 1+1+2 | 1+1+1 | nessuna (commenti) |
| `VesevOS/src/vos_wire.cpp` | 1 | 1 | nessuna (commento) |
| `idf/sdkconfig.defaults.c6` (copia identica in `../idf`, `build/c6-porting/idf`, `build/h2-porting/idf`) | 7 | 4 | nessuna (`CONFIG_OPENTHREAD_COMMISSIONER=n`) |
| `tools/lang_src.json` | 3 voci cambiate | 0 | testi di `vesevos-thread` |
| `VesevOS/src/interfaces/vos_shell_thread.cpp` (correzione al link, main) | 1 | 1 | `shx::shThread` (era fuori dallo spazio dei nomi della shell) |

Generati (non contati): `web/index.html`, `vos_page.h`, `lang/*`, `vos_risorse_copie.h`, `docs/API*.md`.

## 1.8.35a (non rilasciata, 27/11/2026) - Soglie di memoria corrette

- Thread: la RAM richiesta per accenderlo e ora per scheda. Sulla H2, che non ha la pagina, bastano 25 KB liberi e un blocco da 20 KB (prima 45 KB come sulla C6).
- App: se l'app usa la memoria riservata all'avvio, il controllo chiede solo il suo contesto e 30 KB liberi dopo l'avvio.

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `VesevOS/src/boards/vos_board.h` | 8 | 0 | nessuna (VOS_THREAD_RAM_MINIMA, VOS_THREAD_BLOCCO_MINIMO) |
| `VesevOS/src/boards/vos_board_h2_supermini.h` | 4 | 0 | nessuna (valori della H2) |
| `VesevOS/src/core/vos_thread.cpp` | 3 | 2 | nessuna (THREAD_RAM_MINIMA, THREAD_BLOCCO_MINIMO dalla scheda) |
| `VesevOS/src/packages/vos_funzioni.cpp` | 9 | 2 | `ramPerApp` |
| `VesevOS/src/core/vos_common.h` | 1 | 1 | nessuna (VOS_VERSION) |

## 1.8.35 (non rilasciata) - Memoria e Thread da shell

- C3, C6 e H2: lo stack del motore delle app (12 KB sulla C6) e la memoria della prima app (20 KB) si prendono una volta all'avvio, prima di Wi-Fi, pagina e Thread, e non si restituiscono piu. Avviare la prima app non spezza piu il blocco di RAM libera piu grande; il controllo della RAM prima dell'avvio non conta cio che e gia riservato. Le app successive si prendono la loro memoria come prima. S3 invariata (PSRAM). Interruttore per scheda `VOS_BOARD_RISERVA_APP`.

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `VesevOS/src/boards/vos_board.h` | 3 | 0 | nessuna (VOS_BOARD_RISERVA_APP, di fabbrica 0) |
| `VesevOS/src/boards/vos_board_c3_supermini.h`, `_c6_`, `_h2_` | 1+1+1 | 0 | nessuna (VOS_BOARD_RISERVA_APP 1) |
| `VesevOS/src/boards/vos_packages.h` | 3 | 0 | nessuna (VOS_WITH_RISERVA_APP) |
| `VesevOS/src/boards/vos_dipendenze.h` | 8 | 0 | nessuna (richiede VOS_WITH_FUNZIONI e niente PSRAM) |
| `VesevOS/src/drivers/vos_drv_task.h` | 9 | 0 | `drvTaskRiservatoCrea`, `drvTaskRiservatoAvvia`, `drvTaskRiservatoLibero` (nuove) |
| `VesevOS/src/drivers/vos_drv_task.cpp` (nuovo) | 61 | 0 | le tre funzioni sopra e `ciclo` |
| `VesevOS/src/drivers/vos_drv_heap.h` | 1 | 0 | `drvPoolAzzera` (nuova) |
| `VesevOS/src/drivers/vos_drv_heap.cpp` | 10 | 2 | `drvPoolCrea`; nuova `drvPoolAzzera` |
| `VesevOS/src/packages/vos_funzioni.cpp` | 36 | 54 | `runTask` diventa `turno` (ritorna invece di cancellare il task); nuove `runTask`, `avviaMotore`, `funzioniRiservaAvvio`; `startRun`, `costoApp`, `ramPerApp`, `funzioniAvviaApp`; coda degli script spostata |
| `VesevOS/src/packages/vos_funzioni_scripts.cpp` | 43 | 0 | spostate senza cambiarle da vos_funzioni.cpp (limite di 500 righe): `qPop` (ora non piu static), `qClear`, `funzioniAccoda` |
| `VesevOS/src/packages/vos_funzioni_mem.cpp` | 50 | 3 | `funzioniPoolCrea`, `funzioniPoolCancella`; nuove `funzioniPoolRiserva`, `funzioniPoolRiservaLibera`, `prendiRiserva` |
| `VesevOS/src/packages/vos_funzioni_int.h` | 3 | 0 | dichiarazioni di `qPop`, `funzioniPoolRiserva`, `funzioniPoolRiservaLibera` |
| `VesevOS/src/packages/vos_funzioni.h` | 3 | 1 | `funzioniRiservaAvvio` (dichiarazione e versione vuota), commento di FUNZIONI_STACK_DIM |
| `VesevOS/src/vos_main.cpp` | 1 | 0 | `vosSetup` (chiama `funzioniRiservaAvvio` dopo `funzioniServizioInit`) |
| `tools/stub/freertos/FreeRTOS.h` | 4 | 0 | stub di `xTaskCreateStaticPinnedToCore`, `ulTaskNotifyTake`, `xTaskNotifyGive`, `StaticTask_t` |

## 1.8.34c (non rilasciata, 27/11/2026) - Correzione della memoria delle app

- Corretto un crash all'avvio delle app (per esempio thread-client sulla C6): ingrandendo un blocco di memoria dell'app si poteva scrivere oltre il suo bordo; ora il ridimensionamento lo fa sempre il gestore della memoria del pool.

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `VesevOS/src/packages/vos_funzioni_mem.cpp` | 5 | 2 | `poolRialloca` |
| `VesevOS/src/core/vos_common.h` | 1 | 1 | nessuna (VOS_VERSION) |

## 1.8.34b (non rilasciata, 27/11/2026) - Memoria propria per ogni app

- Ogni app riceve all'avvio un blocco di memoria tutto suo (20 KB su C3, C6 e H2; 64 KB in PSRAM sulla S3) e lo restituisce intero quando finisce: la RAM resta in pezzi grandi anche dopo molte app avviate e fermate.
- Se un'app usa tutta la sua memoria si ferma con il messaggio "memoria dell'app esaurita"; le altre app continuano.
- Il controllo della RAM prima di avviare un'app usa la memoria vera che l'app riserva, non piu una stima.
- C6: lo stack del motore delle funzioni scende da 20 a 12 KB, piu RAM libera per le app e per la rete Thread. Su questa scheda `scarica()` (HTTPS) da app e script risponde con un messaggio chiaro.
- Messaggi nuovi tradotti in italiano, inglese, spagnolo e tedesco (bozza in cinese).

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `VesevOS/src/core/vos_common.h` | 1 | 1 | nessuna (VOS_VERSION) |
| `VesevOS/src/boards/vos_board.h` | 14 | 0 | nessuna (VOS_PILA_FUNZIONI, VOS_MEMORIA_APP con controllo dei limiti) |
| `VesevOS/src/boards/vos_board_c6_supermini.h` | 4 | 0 | nessuna (VOS_PILA_FUNZIONI 12288) |
| `VesevOS/src/boards/vos_board_s3_supermini.h` | 3 | 0 | nessuna (VOS_MEMORIA_APP 65536) |
| `VesevOS/src/drivers/vos_drv_heap.h` | 12 | 0 | `drvPoolCrea`, `drvPoolAlloca`, `drvPoolRialloca`, `drvPoolLibera`, `drvPoolDimBlocco`, `drvPoolLibero`, `drvPoolCancella` (nuove) |
| `VesevOS/src/drivers/vos_drv_heap.cpp` | 49 | 0 | le sette funzioni del pool (nuove) |
| `VesevOS/src/packages/vos_funzioni.h` | 4 | 1 | nessuna (FUNZIONI_STACK_DIM per scheda, FUNZIONI_PILA_HTTPS, FUNZIONI_MEMORIA_APP) |
| `VesevOS/src/packages/vos_funzioni_int.h` | 5 | 0 | `funzioniPoolCrea`, `funzioniPoolCancella` (nuove), campo `pool` di MemoriaFunzioni |
| `VesevOS/src/packages/vos_funzioni_mem.cpp` | 57 | 9 | `vos_funzioni_alloca`, `vos_funzioni_libera`, `vos_funzioni_rialloca`, `funzioniLiberaTutto`; nuove `funzioniPoolCrea`, `funzioniPoolCancella`, `poolAlloca`, `poolLibera`, `poolRialloca` |
| `VesevOS/src/packages/vos_funzioni.cpp` | 12 | 1 | `ramPerApp`, `funzioniAvviaApp`; nuova `costoApp` |
| `VesevOS/src/packages/vos_funzioni_app.cpp` | 7 | 1 | `libera`, `chiudi` |
| `VesevOS/src/packages/vos_funzioni_https.cpp` | 5 | 0 | `bfScarica` |
| `VesevOS/src/packages/vos_funzioni_scripts.cpp` | 1 | 2 | nessuna (include) |
| `tools/stub/multi_heap.h` | 10 | 0 | stub nuovo per i controlli sul computer |
| `tools/lang_src.json` | 32 | 0 | 4 testi nuovi |

## 1.8.34a (non rilasciata, 27/11/2026) - Meno RAM occupata sulla C6

- C6: buffer Wi-Fi di ricezione dinamici da 32 a 16 (valore "Default" della guida Espressif): picchi di RAM piu bassi e meno frammentazione.
- C6: blocchi della libreria C, eventi da interruzione e funzioni dell'heap spostati da IRAM a flash: sulla C6 IRAM e heap sono la stessa memoria.

| File | +righe | -righe | Funzioni |
|---|---|---|---|
| `idf/sdkconfig.defaults.c6` | 13 | 0 | nessuna (configurazione: ESP_WIFI_DYNAMIC_RX_BUFFER_NUM, LIBC_LOCKS_PLACE_IN_IRAM, ESP_EVENT_POST_FROM_IRAM_ISR, HEAP_PLACE_FUNCTION_INTO_FLASH) |
| `VesevOS/src/core/vos_common.h` | 1 | 1 | nessuna (VOS_VERSION) |

## 1.8.34 (non rilasciata, 27/11/2026) - Thread, ponte e piu app insieme

Comprende le versioni di sviluppo 1.8.31-1.8.33b (porting H2 e Thread).
- Nuova scheda: ESP32-H2 (solo seriale, senza Wi-Fi); `lscpu` e `cpu info` scrivono "ESP32-H2".
- Rete Thread su C6 e H2 come primitive per le app: crea una rete con un nome scelto, finestra di ingresso con il codice, elenco dei dispositivi con capo e ponte (`thread_dispositivi()`).
- Ponte Thread verso il Wi-Fi con NAT64 sulla C6 (`thread_ponte_on/off/stato`), spento di fabbrica, solo Amministratore; per fare spazio il WPS e spento sulla C6.
- Piu app avviate insieme, a turni sullo stesso motore; rifiuto chiaro se manca RAM, se una risorsa e gia usata o se si raggiunge il limite. Limitatore nella pagina App e con `app limit [N]` (di fabbrica senza limite); `app out [nome]`.
- Controlli nuovi delle app: "info" (riga di testo) e "radar" (mappa della rete).
- Thread si accende solo se restano almeno 45 KB di RAM e di blocco libero; sulla C6 il buffer TLS in ingresso e di 8 KB, come C3 e H2.
- Pagina: standard Wi-Fi negoziato (per esempio Wi-Fi 6), logo centrato sulla colonna azzurra, righe "info" leggibili.

### Dettaglio delle modifiche al codice (dal commit b46a627, versione 1.8.31)

| File | Stato | +righe | -righe | Funzioni toccate |
|---|---|---|---|---|
| `VesevOS/src/boards/vos_board.h` | cambiato | 12 | 3 |  |
| `VesevOS/src/boards/vos_board_c3_supermini.h` | cambiato | 4 | 2 |  |
| `VesevOS/src/boards/vos_board_c6_supermini.h` | cambiato | 7 | 3 |  |
| `VesevOS/src/boards/vos_board_h2_supermini.h` | cambiato | 5 | 2 |  |
| `VesevOS/src/boards/vos_board_s3_supermini.h` | cambiato | 4 | 2 |  |
| `VesevOS/src/boards/vos_dipendenze.h` | cambiato | 29 | 4 |  |
| `VesevOS/src/boards/vos_packages.h` | cambiato | 11 | 3 |  |
| `VesevOS/src/core/vos_common.h` | cambiato | 1 | 1 |  |
| `VesevOS/src/core/vos_config.cpp` | cambiato | 19 | 5 | `cfgBtnAzioneDisponibile`, `cfgBtnFabbrica`, `cfgDefaults` |
| `VesevOS/src/core/vos_config.h` | cambiato | 6 | 0 | `cfgDefaults` |
| `VesevOS/src/core/vos_config_export.cpp` | cambiato | 2 | 1 | `cfgExport` |
| `VesevOS/src/core/vos_config_import.cpp` | cambiato | 14 | 5 | `applyKey`, `cfgImport` |
| `VesevOS/src/core/vos_hooks.h` | cambiato | 1 | 0 |  |
| `VesevOS/src/core/vos_risorse_avviso.cpp` | cambiato | 4 | 1 | `segnala`, `prossimo`, `riassunto`, `risorseProblema` |
| `VesevOS/src/core/vos_risorse_file.cpp` | cambiato | 6 | 0 | `risNomeNotoFw`, `risFileServe` |
| `VesevOS/src/core/vos_risorse_file.h` | cambiato | 2 | 0 |  |
| `VesevOS/src/core/vos_thread.cpp` | cambiato | 16 | 3 | `threadCanaleAmmesso`, `threadAccendiDentro`, `threadIndirizzi`, `threadNomeRete`, `threadFinestraTickDentro` |
| `VesevOS/src/core/vos_thread.h` | cambiato | 35 | 6 | `threadIndirizzi`, `threadIngressoInCorso`, `threadFinestraStato`, `threadDispositivi`, `threadFinestraAnnulla` |
| `VesevOS/src/core/vos_thread_int.h` | cambiato | 1 | 0 | `threadCanaleAmmesso` |
| `VesevOS/src/core/vos_thread_nomi.cpp` | cambiato | 3 | 3 |  |
| `VesevOS/src/core/vos_thread_nomi.h` | cambiato | 2 | 2 |  |
| `VesevOS/src/core/vos_thread_nuova.cpp` | nuovo | 71 | 0 | `threadNomeReteValido`, `permessaDentro`, `threadReteNuova` |
| `VesevOS/src/core/vos_thread_ponte.cpp` | nuovo | 81 | 0 | `permessoDentro`, `threadPonteAccendi`, `threadPonteSpegni`, `threadPonteStato` |
| `VesevOS/src/core/vos_thread_rete.cpp` | cambiato | 24 | 7 | `collegata`, `threadDispositivi`, `threadQuestaScheda`, `threadNomeLeggi`, `threadFinestraAnnulla`, `threadReteTickDentro` |
| `VesevOS/src/core/vos_updorder.cpp` | cambiato | 5 | 0 | `updOutcomeBoot` |
| `VesevOS/src/drivers/vos_drv_ip6_rotta.cpp` | cambiato | 37 | 7 | `applicaDns`, `gatewayFisso`, `interfacciaFissa`, `__wrap_lwip_hook_nd6_get_gw`, `__wrap_lwip_hook_ip6_route`, `lwip_hook_nd6_get_gw`, `lwip_hook_ip6_route` |
| `VesevOS/src/drivers/vos_drv_sys.cpp` | cambiato | 1 | 0 | `drvChipModel` |
| `VesevOS/src/drivers/vos_drv_task.h` | cambiato | 3 | 0 | `drvTaskCreate` |
| `VesevOS/src/drivers/vos_drv_thread.cpp` | cambiato | 24 | 1 | `drvThreadAvvia`, `drvThreadFerma`, `drvThreadIndirizzi`, `drvThreadNomeRete` |
| `VesevOS/src/drivers/vos_drv_thread.h` | cambiato | 41 | 3 | `drvThreadIndirizzi`, `drvThreadIngressoEsito`, `drvThreadFinestraEntrati`, `drvThreadDispositivi`, `drvThreadFinestraTogli` |
| `VesevOS/src/drivers/vos_drv_thread_nuova.cpp` | nuovo | 43 | 0 | `canaleNellaMaschera`, `drvThreadReteNuova` |
| `VesevOS/src/drivers/vos_drv_thread_ponte.cpp` | nuovo | 75 | 0 | `prefissoInTesto`, `drvThreadPonteAvvia`, `drvThreadPonteFerma`, `drvThreadPonteInfo` |
| `VesevOS/src/drivers/vos_drv_thread_rete.cpp` | cambiato | 43 | 3 | `copiaExt`, `offreRotta`, `eCapo`, `drvThreadDispositivi`, `drvThreadQuestaScheda` |
| `VesevOS/src/drivers/vos_drv_wifi.cpp` | cambiato | 16 | 0 | `drvWifiRssi`, `drvWifiStandard` |
| `VesevOS/src/drivers/vos_drv_wifi.h` | cambiato | 3 | 0 | `drvWifiRssi` |
| `VesevOS/src/drivers/vos_drv_wifi_assente.cpp` | cambiato | 1 | 0 | `drvWifiRssi` |
| `VesevOS/src/interfaces/vos_shell.cpp` | cambiato | 12 | 0 | `shellWelcome` |
| `VesevOS/src/interfaces/vos_shell_admin.cpp` | cambiato | 4 | 3 | `shCmdAdmin` |
| `VesevOS/src/interfaces/vos_shell_int.h` | cambiato | 2 | 1 | `shStartScript` |
| `VesevOS/src/interfaces/vos_shell_net.cpp` | cambiato | 6 | 1 | `shCmdNet` |
| `VesevOS/src/interfaces/vos_shell_run.cpp` | cambiato | 15 | 0 | `shStartApp`, `shAppLimit` |
| `VesevOS/src/interfaces/vos_web.cpp` | cambiato | 2 | 5 | `routesCore`, `routes` |
| `VesevOS/src/interfaces/vos_web_app.cpp` | cambiato | 15 | 0 | `routesApp` |
| `VesevOS/src/interfaces/vos_web_int.h` | cambiato | 0 | 3 | `routesCoproc` |
| `VesevOS/src/interfaces/vos_web_thread.cpp` | tolto | 0 | 169 |  |
| `VesevOS/src/interfaces/vos_web_thread.h` | tolto | 0 | 40 |  |
| `VesevOS/src/net/vos_net.cpp` | cambiato | 1 | 0 | `netStatusJson` |
| `VesevOS/src/packages/vos_aggiorna.cpp` | cambiato | 2 | 0 | `installaDaSolo` |
| `VesevOS/src/packages/vos_app.cpp` | cambiato | 33 | 19 | `pageLine`, `appParse`, `kindName`, `appStart`, `appStop`, `appSet`, `appStateJson`, `appRunText` |
| `VesevOS/src/packages/vos_app.h` | cambiato | 6 | 5 | `appInfoJson`, `appStateJson` |
| `VesevOS/src/packages/vos_app_rt.cpp` | cambiato | 192 | 37 | `ringPush`, `trova`, `togli`, `rtFree`, `rtLoaded`, `rtAttiva`, `rtInit`, `find`, `rtGet`, `rtSetApp`, `rtPop`, `rtSetWeb` ... |
| `VesevOS/src/packages/vos_app_rt.h` | cambiato | 29 | 9 | `rtNameIs`, `rtSetApp`, `rtPop` |
| `VesevOS/src/packages/vos_btn.cpp` | cambiato | 1 | 5 | `btnActName` |
| `VesevOS/src/packages/vos_drvcmd.cpp` | cambiato | 3 | 3 | `drvCmdRun` |
| `VesevOS/src/packages/vos_func.cpp` | cambiato | 15 | 12 | `funcRoleRead`, `funcSet`, `funcJson` |
| `VesevOS/src/packages/vos_func.h` | cambiato | 2 | 1 | `funcRoleRead`, `funcSet` |
| `VesevOS/src/packages/vos_funzioni.cpp` | cambiato | 165 | 164 | `obsHook`, `bfSleep`, `useHas`, `prepGlobals`, `registraFunzioni`, `funzioniPreparaVm`, `cleanNameTo`, `funzioniInizioTurno`, `funzioniChiudi`, `loadScript`, `runTask`, `startRun` ... |
| `VesevOS/src/packages/vos_funzioni.h` | cambiato | 30 | 11 | `funzioniNomeValido`, `funzioniArgomentiOk`, `funzioniUltimaEApp`, `funzioniFerma` |
| `VesevOS/src/packages/vos_funzioni_api.cpp` | cambiato | 19 | 1 |  |
| `VesevOS/src/packages/vos_funzioni_app.cpp` | nuovo | 402 | 0 | `funzioniAppUsaLed`, `trovaViva`, `conflitto`, `libera`, `funzioniAppRiserva`, `funzioniAppPronta`, `funzioniAppTogli`, `attiva`, `appHas`, `appCall`, `chiudi`, `avvia` ... |
| `VesevOS/src/packages/vos_funzioni_ble.cpp` | cambiato | 1 | 4 | `funzioniBleSmista` |
| `VesevOS/src/packages/vos_funzioni_data.cpp` | cambiato | 5 | 6 | `bfDataDir`, `bfDataWrite`, `bfDataRead`, `bfDataRm`, `funzioniRegistraDati` |
| `VesevOS/src/packages/vos_funzioni_dev.cpp` | cambiato | 113 | 9 | `bfDevGet`, `prendiChiave`, `leggiTesto`, `leggiNumero`, `leggiSiNo`, `leggiNodo`, `radarDaLista`, `bfDevSet`, `pwmDo`, `bfPwm`, `cntDo`, `funzioniRegistraContatore` ... |
| `VesevOS/src/packages/vos_funzioni_hw.cpp` | cambiato | 4 | 5 | `drvArg`, `needAdmin`, `funzioniRegistraHw` |
| `VesevOS/src/packages/vos_funzioni_int.h` | cambiato | 63 | 5 | `qClear`, `migrateOld` |
| `VesevOS/src/packages/vos_funzioni_mem.cpp` | cambiato | 38 | 36 | `funzioniLiberaTutto` |
| `VesevOS/src/packages/vos_funzioni_scripts.cpp` | cambiato | 79 | 28 | `cleanNameTo`, `funzioniAppInEsecuzione`, `funzioniAvvia`, `addLong`, `aspettaFine`, `funzioniUscitaAppJson`, `funzioniFerma`, `funzioniFermaApp`, `funzioniFermaTutto`, `listCb`, `funzioniStatoJson`, `funzioniTestoUscita` ... |
| `VesevOS/src/packages/vos_funzioni_sd.cpp` | cambiato | 5 | 5 | `needAdmin`, `bfSdRead`, `funzioniRegistraSd` |
| `VesevOS/src/packages/vos_funzioni_svc.cpp` | cambiato | 20 | 4 | `imposta`, `funzioniAppImpostaLimite`, `svcStop`, `svcJson` |
| `VesevOS/src/packages/vos_funzioni_thread.cpp` | cambiato | 142 | 0 | `bfThreadIndirizzi`, `bfThreadReteNome`, `bfThreadDispositivi`, `bfThreadDataset`, `bfThreadReteNuova`, `bfThreadCodice`, `bfThreadFinestraApri`, `bfThreadFinestraStato`, `bfThreadPonteStato`, `bfThreadPonteOn`, `bfThreadPonteOff`, `funzioniRegistraThread` |
| `VesevOS/src/packages/vos_funzioni_thread.h` | cambiato | 39 | 0 |  |
| `VesevOS/src/packages/vos_prog.cpp` | cambiato | 41 | 17 | `kindChar`, `infoFunzioni`, `progRunning`, `progStop`, `progRestart`, `progUsaFunzionalita`, `progFermaFunzionalita` |
| `VesevOS/src/packages/vos_prog_boot.cpp` | cambiato | 10 | 3 | `elencoDaAvviare`, `occupato`, `taskAvvio` |
| `VesevOS/src/packages/vos_rec.cpp` | cambiato | 52 | 24 | `sampleLocked`, `giro`, `task`, `avviaTaskLocked`, `recBegin`, `recAccendi`, `recSet` |
| `VesevOS/src/packages/vos_rec.h` | cambiato | 2 | 1 |  |
| `VesevOS/src/packages/vos_rules.cpp` | cambiato | 17 | 1 | `doGpio`, `regolaFermaApp`, `doAction` |
| `VesevOS/src/vos_wire.cpp` | cambiato | 99 | 2 | `thUdpRicevi`, `thReteNuova`, `thCodiceImposta`, `thFinestraApri`, `thCopiaVicino`, `thVicini`, `thPonteStato`, `thPonteAssente`, `vosWire` |
| `VesevOS/src/vos_wire.h` | cambiato | 0 | 1 | `vosWire` |
| `VesevOS/src/vos_wire_thread.cpp` | tolto | 0 | 116 |  |
| `idf/main/CMakeLists.txt` | cambiato | 7 | 0 |  |
| `idf/sdkconfig.defaults.c6` | cambiato | 22 | 5 |  |
| `idf/sdkconfig.defaults.h2` | cambiato | 5 | 0 |  |
| `tools/api_notes.txt` | cambiato | 4 | 9 |  |
| `tools/api_routes.txt` | cambiato | 2 | 7 |  |
| `tools/data/manuale_src.txt` | cambiato | 7 | 1 |  |
| `tools/data/versioni_risorse.txt` | cambiato | 1 | 1 |  |
| `tools/lang_src.json` | cambiato | 408 | 376 |  |
| `tools/stub/esp_chip_info.h` | cambiato | 1 | 1 |  |
| `tools/stub/esp_openthread_border_router.h` | nuovo | 9 | 0 |  |
| `tools/stub/esp_wifi.h` | cambiato | 2 | 0 | `esp_wifi_sta_get_ap_info` |
| `web/src/ORDINE.txt` | cambiato | 1 | 1 |  |
| `web/src/js_app.js` | cambiato | 35 | 2 | `apLoad`, `apRunPoll`, `apCtl`, `apState`, `apSl`, `apLimLoad`, `apLimHint`, `apLimSave` |
| `web/src/js_app_radar.js` | nuovo | 125 | 0 | `radQual`, `radCtl`, `radLegenda`, `radPosizioni`, `radRuoli`, `radDisegna`, `radTabella`, `apRadar` |
| `web/src/js_guida.js` | cambiato | 8 | 2 | `setupDraw`, `suScan`, `suWpsPresente` |
| `web/src/js_prog.js` | cambiato | 8 | 7 | `fnDraw` |
| `web/src/js_thread.js` | tolto | 0 | 224 |  |
| `web/src/js_voci.js` | cambiato | 0 | 1 |  |
| `web/src/js_wifi.js` | cambiato | 11 | 0 | `fillNet`, `wifiStd` |
| `web/src/pagine_programmi.html` | cambiato | 10 | 2 |  |
| `web/src/pagine_rete.html` | cambiato | 1 | 41 |  |
| `web/src/style.css` | cambiato | 1 | 1 |  |
| `web/src/style_pagine.css` | cambiato | 32 | 0 |  |

Totale: 102 file, +3038 / -1504 righe. Generati (senza conteggio): `VesevOS/src/core/vos_risorse_copie.h`, `docs/API.en.md`, `docs/API.md`, `lang/de.vld`, `lang/de.vlp`, `lang/en.vld`, `lang/en.vlp`, `lang/es.vld`, `lang/es.vlp`, `lang/zh.vld`, `lang/zh.vlp`, `web/index.html`

## 1.8.30k (rilasciata il 22/11/2026) - Cinque schede, sonno profondo

- Nuova scheda: ESP32-C3, oltre a ESP32-S3 e ESP32-C6.
- Sonno profondo: `standby profondo tempo <secondi>`. Alla riaccensione la scheda riparte da zero,
  come una riaccensione programmata.
- Riscritta la grafica interna al firmware, con un nuovo stile grafico.
- Risolte alcune complicazioni del codice.
- File di risorse con versione e dipendenze nel file; nuovo formato `.vgz`.
- Impronta SHA-256 dentro il file: la scheda aggiorna da sola `SHA256SUMS`.
- Pagina iniziale: cornetto sopra la scritta VesevOS.
- Richiede firmware 1.8.30 o piu nuovo per i nuovi file di risorse.

## 1.8.24c (rilasciata il 17/11/2026) - Due schede, un solo sistema

- Nuova scheda: VesevOS gira ora anche su **ESP32-C6**, oltre che su ESP32-S3.
- Firmware piu snello: pagina, manuale, lingue, licenze, dati dei comuni e tabella radio sono file propri in `/usr/share/vesevos/`, ognuno controllato con SHA-256.
- Pulsante "Carica da file" in ogni sezione: firmware, recovery, pacchetti e file di risorse.
- Scheda Aiuto breve, con rimando alla guida completa sul sito del progetto.
- Diagnostica con il LED: codici a lampi per dire cosa sta succedendo; battito del LED a un solo colore fino allo spento.
- Prima attivazione: premendo il tasto BOOT parte l'installazione guidata.
- Lingue lette direttamente dai file, senza decompressione.

## 1.8.21a (rilasciata il 07/11/2026) - Script con assistente, Store, sicurezza web

- Pagina Script: nuova scheda AI con una copia del prompt pronto da usare.
- Catalogo dello Store: nuova funzione di download, con memoria di lavoro di 20 KB.
- Sito della scheda: il collegamento HTTP serve solo per passare a HTTPS; il server HTTP completo e stato tolto.
- Radio: nuovo interruttore generale.
- NAT e FTM spenti di fabbrica.
- Fuso orario: si imposta insieme all'ora.
- Link alla dichiarazione di conformita UE.
- Correzione della pagina web di gestione.

## 1.8.16 (rilasciata il 01/11/2026; include la 1.8.1 - 1.8.15) - Driver unici, programmi nei Task, microSD navigabile
- Driver: un solo percorso per installarli (pagina Driver e `vesevos-driver list|info|install|pins|remove`), file `.vdb` e `.vde`, pin proposti e modificabili; moduli ELF di serie nel firmware per ESP32-S3 (`vesevos-elf`, installatore, primitive `gpio`, `i2c`, `spi`, `time`, `files`, `dev`, `sd`, `log`).
- Estensioni dei file: script `.vsb`, app `.vab` e `.vae`, driver `.vdb` e `.vde`, backup `.vbk`; i nomi precedenti si leggono ancora.
- Task: gli script e le app in esecuzione si vedono e si fermano o riavviano da li; sottosistemi `vdb` e `vde` con interruttore; avvio automatico per programma, con ordine nel pannello Avvio.
- Sistema: pannello Funzionalita per gruppo di primitive.
- microSD: montaggio automatico quando c'e (anche a caldo), disponibile in `/media/sd` con `cd`, `ls`, `cat`, `cp`, `mv`, `rm`, `mkdir`; formattazione FAT32 in un task a parte, con `--attendi`; programmi avviabili anche dalla scheda.
- App con dati: scelta Flash o microSD per ogni app (`/var/lib/<nome>/` o `/media/sd/app/<nome>/`).
- Pin: nuova grafica a schema di fronte e retro della scheda, funzioni possibili di ogni pin, comando `lspin`.
- Pagina di installazione `flash/` con caselle per scegliere cosa scrivere o conservare; sito con elenco dei pacchetti e pagina delle licenze.
- Compilato con ESP-IDF 5.5.5 (2.380.880 byte). Recovery 0.5.2.

## 1.8.0b (rilasciata il 25/10/2026; include la 1.8.0 e la 1.8.0a, e le 1.7.67-1.7.70h) - Shell classica, login seriale, comandi vesevos-*
- Novita del rilascio: cartella `firmware/` con i file gia compilati (firmware 1.8.0b, Recovery 0.5.1 e 0.5.0), SHA-256 e `indice.json` (campi `publisher` e `channel`: sono scritte non firmate); pagina di prima installazione dal browser in `flash/` (NON PROVATA con una scheda reale); NOTICE, SBOM e registro legale aggiornati (esptool-js, pako, miniz); repo senza lo sketch vecchio del recovery e senza `licenses/LGPL-2.1.txt`.
- Pagina LED e QR hotspot: l'admin non veniva piu riconosciuto (confronto tra scale di ruoli diverse), corretto.
- Shell: pwd/cd/ls, prompt, Tab, man/help, time, whoami/id/echo/df/uname, ping, gzip/unzip/tar/zip, cpu e vesevos-* (cpuinfo, services, bugreport, config, network, led_control, cleaner, drive_manager, backup, update).
- Sicurezza: login seriale con utente/password/MFA, ruoli per sottocomando, password non in cronologia, suspend/poweroff con conferme, /api/sleep e pulsanti sleep solo Admin.
- LED con trigger flash/wifi/cpu; popup "Carica un file dal computer" sistemato.
- Recovery 0.5.1 (gettone valido anche per l'avvio).
- Compilato con ESP-IDF 5.5.5 (2.212.400 byte). L'utente dice che le schede hanno girato 2 giorni senza problemi (non verificato da chi ha preparato il rilascio). Prove automatiche (hosttest, webtest) NON rieseguite per questo rilascio; la lista di controllo sulla scheda e in `consegna/NOTA-PROVA-1.8.0.md` (fuori dal repo).
- Testi senza nomi di terzi: tolti "Debian", "Linux" e "GNU" da guida, man, messaggi e commenti (solo testi, nessun cambio di comportamento).

## 1.7.70h (inclusa nella 1.8.0b) - Avvisi del compilatore sul nostro codice
- Tolto `-w` dal componente main: ora il compilatore mostra gli avvisi standard di ESP-IDF (`-Wall -Wextra`, in piu `-Wsign-compare`) sul codice nostro. funzioni VesevOS (`third_party/`) resta senza avvisi; PsychicHttp e ArduinoJson sono componenti a parte. Gli avvisi NON fermano la build (`-Werror=all` di ESP-IDF cambiato in `-Wall`).
- Corretti 26 avvisi: istruzioni su una riga che sembravano dentro l'`if` (13, divise su due righe), confronto int/unsigned in `vos_imgcheck.h`, `++` su variabile `volatile` (`vos_drv_wifi.cpp`).
- Tre buffer allargati perche potevano tagliare il testo: `host[80]` -> 96 in `vos_redirect_plan.cpp` (nome 32 + dominio 60: con nomi lunghi il redirect puntava a un nome tagliato), `js[96]` -> 128 in `vos_mod.cpp`, `u[96]` -> 128 in `vos_web_upd.cpp`. Il resto del comportamento non cambia. Nota: `docs/progetto/nota-warning-2026-10-23.md`. NON provato su scheda.

## 1.7.70g (inclusa nella 1.8.0b) - Panic cambiando il nome host (DEF-18)
- Cambiando il nome host la scheda si riconfigura: la radio Wi-Fi si spegne e si riaccende, e le sue interfacce di rete vengono distrutte e rifatte. mDNS restava acceso e fermato solo dopo, quando teneva ancora i puntatori vecchi: `mdns_free` leggeva un'interfaccia gia liberata e dava `LoadProhibited` nel task `net` (rapporto del 23/10 su VesevOS1, 1.7.70c; frame letti con addr2line: `esp_netif_is_netif_up` <- `join_group` <- `mdns_free` <- `drvMdnsEnd` <- `mdnsApply` <- `netTask`).
- Ora mDNS si ferma PRIMA di toccare la radio (`mdnsStop()` in `tryClient`, `startAp`, `airEnter`). Nessun cambio di comportamento visibile. Da provare sulla scheda cambiando il nome host.

## 1.7.70f (inclusa nella 1.8.0b) - Tema in alto a destra: solo il simbolo
- Nella barra in alto il pulsante del tema mostra solo l'icona (Automatico/Chiaro/Scuro), senza scritta. I nomi restano nel menu che si apre. Il pulsante ha `aria-label` e `title` ("Tema: Scuro", voce nuova tradotta it/en/es/de), `aria-haspopup` e `aria-expanded`. Tolta la classe CSS `.ib.wide`. Stessa barra anche con l'accesso. NON provato su browser vero ne su telefono.

## 1.7.70e (inclusa nella 1.8.0b) - Server HTTP minimo per il redirect
- Con redirect acceso, HTTP e HTTPS accesi e hotspot che non puo accendersi (servizio spento e Wi-Fi di casa configurata), la porta HTTP non usa piu il secondo server Psychic ma un piccolo task con socket lwIP (`drivers/vos_drv_tcpsrv.*`, `interfaces/vos_http_redirect_srv.*`) che risponde solo il redirect: stesse regole di prima in `redirectPlan()` (`vos_redirect_plan.*`), filtro IP, una connessione alla volta, 1 KB e 3 s di limite. Negli altri casi il server HTTP completo resta com'era (portale e hotspot invariati). Risparmio di RAM atteso: STIMA, non misurato.
- La scelta si fa all'avvio dei server; un cambio dopo vale al riavvio (`pending` in `/api/svc`, campo nuovo `httpMin`, riga nella pagina Rete). HTTPS parte prima di HTTP. Nota: `docs/progetto/nota-redirect-http-https-2026-10-22.md`, registro SIC-016. NON provato su scheda.

## 1.7.70d (inclusa nella 1.8.0b) - Arduino tolto dalle note legali
- Note legali (NOTICE.txt e comando `license`) per la build ESP-IDF pura: tolti core Arduino-ESP32, obblighi LGPL e il testo `lgpl21` (restano notice, gpl3, apache2, mit, bsd3). Elenco componenti veri: ESP-IDF 5.5.5, Mbed TLS, lwIP, FreeRTOS, NimBLE, esp-nimble-cpp, mdns, esp_littlefs, LittleFS, bundle certificati (licenza da verificare), PsychicHttp (copia modificata), ArduinoJson, funzioni VesevOS, posix_tz_db (da verificare). Il nome ArduinoJson resta.
- SBOM.spdx.json rifatto (17 componenti, versione 1.7.70d) e lista SBOM della pagina (`tools/mkcommon.py`). COMMERCIAL.md senza kit LGPL. README.md e README.en.md: compilazione con ESP-IDF 5.5.
- Messaggio "Non e un programma VesevOS valido" (era "...Arduino-ESP32..."); enum `IMG_ARDUINO` diventa `IMG_APPDESC`. Cancellata la vecchia cartella `VesevOS/build` (build di arduino-cli). Valutazione preliminare, non e consulenza legale. NON provato su scheda.

## 1.7.70c (inclusa nella 1.8.0b) - Watchdog piu lunghi e modificabili
- Valori di base: Task watchdog 5 -> 30 s, watchdog di interruzione 300 -> 1000 ms (solo compilazione, in pagina sola lettura), net 90 -> 180 s, monitor 20 -> 60 s (300 s durante lo spazio file), mesh e mqtt 30 -> 90 s, led 10 -> 30 s. Antiloop e riavvii invariati.
- Modificabili da pagina (scheda Watchdog), shell (`wd`, `wd set`, `wd defaults`) e API (`/api/wd`), solo Admin: Task watchdog 5-60 s (a caldo, `esp_task_wdt_reconfigure` in un solo punto con mutex) e limiti per servizio con minimo e massimo. Nessun watchdog si puo spegnere. Audit a ogni cambio; config `twdt` e `lim_*` scritte solo se diverse dal predefinito. Nota: `docs/progetto/nota-watchdog-2026-10-23.md`. NON provato su scheda.

## 1.7.70b (inclusa nella 1.8.0b) - Session ticket TLS e CPU a riposo a 80
- Server HTTPS: session ticket TLS accesi (`session_tickets = true` in `PsychicHttpsServer.cpp`), durata 4 ore (`CONFIG_ESP_TLS_SERVER_SESSION_TICKET_TIMEOUT=14400`). Il browser riprende la sessione senza stretta di mano completa. Chiave dei ticket nuova a ogni avvio del server. Nota: `docs/progetto/nota-session-ticket-tls-2026-10-23.md`. Ripuliti i due gruppi contraddittori di `SESSION_TICKETS` in `sdkconfig.defaults.vesevos`. NON provato su scheda.
- CPU: confermato che con HTTPS acceso il pavimento di 160 MHz riguarda solo il TETTO; il minimo di `esp_pm` resta 80 (a riposo la CPU scende a 80). Corretti commenti e testi (it/en/es/de) che parlavano di "minimo 160". Regola termica invariata.

## 1.7.70a (inclusa nella 1.8.0b) - Task a core automatico
- Tutti i task creati da VesevOS (net, wd, monitor, time, rules, tmpclean, server UDP, loopTask, funzioni, mqtt, mesh, led, selftest) nascono senza core fisso (`DRV_CORE_ANY`): li assegna FreeRTOS. Accanto a ogni creazione c'e il commento col core di prima; per tornare indietro basta riscrivere quel numero. I task di ESP-IDF (Wi-Fi, BLE, lwIP, httpd, esp_timer) non cambiano. Nota: `docs/progetto/nota-task-automatici-2026-10-22.md`. NON provato su scheda.
- Il monitor chiama il governor della CPU tramite tre ganci (`cpuTick`, `cpuApplyMode`, `cpuStatus` in `core/vos_hooks.h`): chiude il ciclo tra moduli lasciato da `vos_cpupm`.

## 1.7.70 (inclusa nella 1.8.0b) - Governor della CPU
- Il selettore della velocita diventa: **80 | 160 | 240** (fissi) oppure **ondemand** (predefinito), **conservative**, **schedutil**. I governor scelgono il tetto fra 80, 160 e 240 MHz in base al carico; il lavoro fine lo fa `esp_pm`. Scritti da zero dal comportamento descritto (nessun codice di terzi). Soglie provvisorie, da tarare sulla scheda.
- Vecchie configurazioni: `cpu=0` (automatico) diventa ondemand; 80, 160 e 240 restano fissi. Nuove chiavi `cpugov`, `cpuup`, `cpudown`, `cpuhold` salvate solo se diverse dal predefinito (il file esportato di chi non le usa non cambia).
- Parametri (solo Admin; gli altri li leggono): salita 50-95 (80), discesa 5-50 (20, sempre 10 sotto la salita), attesa 2-120 s (10).
- Il caldo resta sopra ogni governor. Con HTTPS acceso il tetto non scende sotto 160 MHz fino a 90 C (a 80 C solo avviso giallo); a 90 C scende a 80 con allarme rosso.
- Nei primi 15 secondi dopo l'avvio nessun cambio di frequenza. Un solo punto cambia la frequenza: il monitor (un cambio al massimo ogni 2 s).
- Prenotazioni `cpuBoost` (scansione Wi-Fi, avvio script) alzano il tetto a 240 per qualche secondo con i governor. TLS e OTA rimandati.
- Shell: `cpu [80|160|240|ondemand|conservative|schedutil|why]`, `cpu set up|down|hold <n>`. API: `/api/cpu` accetta `gov` (e il vecchio `mode`), `up`, `down`, `hold`; `/api/status` aggiunge `cpuGov`, `cpuWhy`, `cpuUp`, `cpuDown`, `cpuHold`, `cpuChanges`.
- Pagina: selettore con le 6 voci, parametri, voce Processore con governor, tetto e motivo; testo termico corretto.

## 1.7.69 (inclusa nella 1.8.0b) - Aggiornamento tramite recovery (lato VesevOS)
- Nuovo menu **Aggiorna tramite recovery** (solo Admin): VesevOS scrive un ordine nella NVS (`vosupd`) e riavvia nel recovery 0.5.0, che esegue. Nessuna password passa al recovery.
- **Modo 2**: file dal computer senza secondo login (gettone monouso a 16 byte, legato all'IP, 15 minuti); la pagina avvisa che passera per HTTP in rete locale e chiede conferma.
- **Modo 1**: aggiornamento dalla rete, URL HTTPS e SHA-256 scritti a mano; lista bianca (Release ufficiali su GitHub, piu prefissi in `/updurl.txt`). Nessun controllo automatico.
- Esito del recovery letto all'avvio (registro, audit, finestra una volta); rotte `/api/updorder`, `/api/updorder/file`, `/api/updorder/net`.

## 1.7.68 (inclusa nella 1.8.0b) - Lingua dalla pagina di accesso
- Il selettore di lingua compare nella pagina di accesso solo se la scheda ha piu di una lingua; la scelta resta nel browser e non cambia l'impostazione della scheda.
- Il menu lingue prima del login non chiama piu `/api/region` (che faceva tornare all'accesso); tastiera: Esc chiude, il focus torna al pulsante.
- Elenco pubblico delle lingue limitato a 12.

## 1.7.67a (inclusa nella 1.8.0b)
- Redirect 307 al posto di 308 (il 308 e permanente e i browser lo ricordano).

## 1.7.67 (inclusa nella 1.8.0b) - IDF puro e unificazione
- **ESP-IDF puro**, senza Arduino: nessun simbolo Arduino nel binario.
- **PSRAM corretta**: SPIRAM_BOOT_INIT attivo, la PSRAM torna visibile (prima psramTotal era 0).
- **BLE dormiente**: impostazione `ble` spenta di fabbrica; `ble on|off|status` e funzioni VesevOS.
- **Voce "Processore"**: temperatura unita al processore (C/F), 3 livelli di avviso.
- **Redirect HTTP -> HTTPS** (`svc redirect on|off`, spento di fabbrica).
- **Watchdog**: tolto il rumore `task_wdt: task not found`.

## 1.7.66a (ottobre 2026) - La microSD e un tipo di periferica di io.cfg
- La **microSD si aggiunge come un rele, un LED o un pulsante**: pagina Periferiche, classe "Lettore microSD (4 pin)", pin CS/MOSI/SCK/MISO a scelta (proposti GPIO 10-13) controllati come gli altri (USB, BOOT, LED, avvio, console, JTAG, I2C, memoria, pin gia usati) e **frequenza SPI da 400 a 20000 kHz** (di fabbrica 1 MHz, non piu fissa a 4 MHz). Salvata in `io.cfg` (riga `sd1 7 CS 0 MOSI SCK MISO kHz`). Una sola microSD. Senza periferica: nessun pin occupato, nessun riquadro, nessuna azione.
- **Widget nella Home** (campo `sd` di `/api/home`, solo da Operatore in su): montata, non montata, **non presente** (scheda tolta o assente) o formato non supportato; negli stati senza scheda resta visibile con l'**icona sbarrata**, dati grigi e testo alternativo. La scheda tolta mentre era montata si **smonta da sola** (lettura di un settore a ogni richiesta di stato).
- **Formati**: solo FAT12/16/32 con nomi lunghi (nel core `FF_USE_LFN = 2`, 255 caratteri, UTF-8; prova `tools/fatfs_lfn/prova.sh`). **exFAT rifiutato** con "serve FAT32" (il driver riconosce la firma exFAT nel primo settore); nessuna formattazione automatica. Nuova riga "Formato" nello stato.
- Percorsi: ora rifiutati i nomi che finiscono con spazio o punto (FatFs li taglia). L'elenco segna con un asterisco i nomi che l'API non sa aprire (accenti o piu di 47 byte).
- `vos_io.cpp` diviso: il salvataggio di `io.cfg` sta in `vos_io_cfg.cpp` (+ `vos_io_int.h`), per restare sotto 500 righe. I pin proposti stanno nel file di scheda (`VOS_SD_DEF_*`).
- Prove: `test_sd` (149 prove), `tools/webtest/sd.js` (widget, classe sd, errori), `tools/fatfs_lfn/prova.sh`. Debito di checklayers invariato.
- Non ancora provata su una scheda vera: vedi `docs/progetto/da-fare-sd.md`. Controllo legale: 🟡 (nessun rosso; da chiudere al rilascio: NOTICE/FatFs, date dei brevetti LFN, SD Association).

## 1.7.66 (ottobre 2026) - Scheda microSD come periferica
- Nuova periferica **microSD** (modulo SPI a 3,3 V, FAT/FAT32): monta/smonta a richiesta (mai nell'avvio), stato, prova di scrittura e lettura, elenco, leggi/scrivi/cancella file piccoli.
- Pin SPI nel file di scheda (GPIO10-13, occupati solo da montata); interruttore `VOS_WITH_SD`.
- API `/api/sd` e `/api/sd/act`, comando `sd` nella shell, riquadro nella scheda Periferiche, riga nell'autodiagnosi.
- Codice nuovo senza `String` di Arduino (debito di checklayers invariato). Nuova prova sul computer `test_sd` (89 prove) con driver finto; nuova prova della pagina `tools/webtest/sd.js`.
- Non ancora provata su una scheda vera: vedi `docs/progetto/da-fare-sd.md`.

## 1.7.65a (ottobre 2026) - Prove con AddressSanitizer e nuovi controlli degli strati

- Prove sul computer (`tools/hosttest/run.sh`, `prova_iocfg.sh`): **AddressSanitizer + UBSan di fabbrica** (`ASAN=0` li spegne; circa 10% piu lente). Trovati e corretti: (1) `vos_bmp280.cpp`: scorrimento a sinistra di valori negativi (comportamento non definito) nel calcolo della pressione, ora moltiplicazioni per 2^n (stesso risultato); (2) `test_recheck.cpp`: scrittura oltre la fine di un'immagine di prova (difetto della prova, non del firmware).
- Nuova prova `tools/hosttest/test_hooks.cpp` (68 prove): `vosWire()` riempie TUTTI i ganci di `core/vos_hooks.h`, nessun gancio e usato senza controllo di nullo, un gancio vuoto da risposte sicure.
- `tools/checklayers.py`, tre controlli nuovi con debito di partenza (solo in discesa): `e_idf` (include `esp_*.h`/`driver/*.h` fuori dai driver: 24 in 19 file), `f_rtos` (primitive FreeRTOS fuori da drivers/ e core/: 52 in 14 file), `cicli` (moduli che si includono a vicenda: 6 gruppi; tra cartelle 0). Provati su copia con una violazione per tipo (tutti danno KO).
- Documentati in `docs/progetto/REGOLE-ARCHITETTURA.md` e `CLAUDE.md`.
- Nessun cambio di comportamento sulla scheda. Controllo legale: non applicabile (strumenti di sviluppo e un'equivalenza matematica).

## 1.7.65 (ottobre 2026) - Nessun include verso l'alto

- Gli ultimi 8 include verso i livelli alti sono spariti: **debito "ordine" da 8 a 0**. Il controllo di `checklayers` ora e a tolleranza zero (nessuna voce di debito).
- `drivers/` non include piu `core/` (5 include): gli interruttori dei package (`VOS_WITH_*`) stanno in `boards/vos_packages.h` (li include anche `vos_common.h`, quindi nulla cambia per il resto); il driver WPS non traduce piu: `drvWpsStart` restituisce un codice (`DrvWpsErr`) e il testo lo sceglie `net/vos_wps.cpp` (stesse frasi di prima).
- `devices/vos_dev.cpp` non include piu `net/`: il MAC si legge con il nuovo `drvWifiMac()` del driver Wi-Fi (`netMac()` lo richiama).
- `packages/` non include piu `interfaces/`: due nuovi ganci in `core/vos_hooks.h` (`shellExec` per le azioni delle regole, `webIdleSec` per il risparmio energia), riempiti da `vos_wire.cpp`.
- `tools/checklayers.py`: ai driver e permesso includere `boards/` (livello 0). Debito `String`: -2 (2428 contro 2430).
- Nessun cambio di comportamento visibile.
- Controllo legale: non applicabile (riorganizzazione interna, nessuna funzione, dato o servizio nuovo).

## 1.7.64a (ottobre 2026) - Compila anche con le funzioni VesevOS spento

- `vos_rules.cpp` usava `appNameValid` (package app/funzioni VesevOS): con `VOS_WITH_FUNZIONI=0` il collegamento falliva. Ora usa `utilNameOk` (stessa regola: 1-24 caratteri a-z 0-9 - _), nessun cambio di comportamento.
- `tools/stub/compila.sh`: variabile facoltativa `VOS_EXTRA` per provare i package spenti (esempio `VOS_EXTRA="-DVOS_WITH_FUNZIONI=0" tools/stub/compila.sh`). Attenzione: gli stub controllano solo la sintassi, i simboli mancanti si vedono solo con la compilazione vera.
- Provato con compilazione vera: funzioni VesevOS spento (2.124.291 byte) e funzioni VesevOS + BLE + MQTT + ESP-NOW + MFA spenti insieme (1.766.287 byte).
- Controllo legale: non applicabile (correzione di compilazione).

## 1.7.64 (ottobre 2026) - Il nucleo non include piu i livelli alti

- `core/` non include piu `devices/`, `net/` e `security/`: **17 include in meno** (debito "ordine" da 25 a 8; restano drivers->core 5, devices->net 1, packages->interfaces 2).
- `vos_selftest` passa da `core/` a `packages/` (guarda tutti gli strati). Nuovi ganci espliciti in `core/vos_hooks.h` (LED: avvio, allarme, guasto, spegnimento; rete: avvio e stato; traffico; uscite spente; periferica accesa/spenta), riempiti in `src/vos_wire.cpp`. `devOffId()` in `devices/vos_dev`.
- `/api/status`: i campi `net` e traffico (`inBps`, `outBps`, `inHist`, `outHist`) li aggiunge ora il livello web (`vos_web_auth.cpp`), non piu `sysStatusJson()`. Stessi campi, cambia solo la posizione nel JSON.
- `tools/checklayers.py`: tabella `ALLOWED` delle coppie di cartelle consentite (anche verso il basso); una coppia fuori tabella e debito o errore. Provato con include sbagliati su copia (net->security, security->net: KO).
- Nessun cambio di comportamento visibile. Debito `String`: +1 riga in `vos_dev.cpp` (`devOffId`), 2430 contro 2429.
- Controllo legale: non applicabile (riorganizzazione interna, nessuna funzione, dato o servizio nuovo).

## Strumenti (15 ottobre 2026) - Ordine dei livelli (nessun cambio al firmware)

- `tools/checklayers.py`: nuova famiglia **ordine**. Ogni cartella puo includere solo livelli piu bassi (boards < drivers < core < security < devices < net < packages < interfaces < vos_wire/.ino). Include verso l'alto = debito per coppia "da->a" in `layers_baseline.json`: oggi 25 (core->devices 8, core->net 7, core->security 2, drivers->core 5, devices->net 1, packages->interfaces 2). Puo solo scendere; una coppia nuova e un errore.
- Ordine scritto in `docs/progetto/REGOLE-ARCHITETTURA.md` e nella mappa di `CLAUDE.md`.
- Controllo legale: non applicabile (solo strumenti di sviluppo).

## 1.7.63a (ottobre 2026) - CPU e HTTPS, rapporto dei crash piu chiaro
- **CPU automatica con HTTPS acceso: mai sotto 160 MHz** (anche se HTTPS si accende dopo l'avvio: risale subito). A 80 MHz la stretta di mano TLS teneva occupata la CPU oltre 5 s e faceva scattare il Task watchdog (analisi `docs/progetto/analisi-crash-38-2026-10-15.md`). Sopra 80 C resta la protezione: si scende comunque a 80 MHz.
- CPU **fissa** sotto 160 MHz con HTTPS acceso: riga nel registro e avviso giallo in pagina (it/en/es/de); l'avviso sparisce quando la velocita o HTTPS cambiano.
- Rapporto dei crash (`/crash.txt`, comando `crash`): il panico del Task watchdog ora si chiama "Task watchdog" e non piu "Syscall" (nome che il core 3.3.x da a quel panico).
- Controllo legale: radio non applicabile (nessun cambio di canali/potenza); cybersecurity: migliora la disponibilita (meno riavvii) senza cambiare accessi o cifratura; privacy, licenze, marchi, export, IA non applicabili; accessibilita: nuovo avviso solo testo, tradotto. Valutazione preliminare, non consulenza legale.

## 1.7.63 (ottobre 2026) - Strati in ordine: ganci, riavvio unico, NVS nel driver, niente doppioni
- **Strati**: `core/`, `devices/` e `net/` non includono piu `packages/` o `interfaces/` (erano 21 righe, ora 0). Lo stato di MQTT, ESP-NOW e Bluetooth si legge dal registro dei servizi (`serviceState`); il resto (avvio di pagina/regole/MQTT/ESP-NOW, HTTPS acceso, chiusura dei collegamenti HTTPS fermi, MFA, messaggio MQTT di prova, click WPS del tasto BOOT, radio spente in modo aereo) passa da ganci in `core/vos_hooks.h`. Li riempie `src/vos_wire.cpp` (`vosWire()`, prima riga di `setup()`), l'unico file insieme a `VesevOS.ino` che conosce tutti gli strati.
- **Device Manager**: le periferiche virtuali dei package (MQTT, ESP-NOW, Bluetooth, MFA, statistiche) passano da `devices/vos_dev.cpp` a `packages/vos_dev_pkg.cpp` e si iscrivono con `devSetVirtual()`. Stesso elenco, stesso ordine.
- **Riavvio unico**: nuovo `sysReboot(motivo, attesa)` in `core/vos_wd` e driver `drivers/vos_drv_sys` (unico `ESP.restart()`). Ci passano pagina (riavvio, recovery, fabbrica), shell (`reboot`, `factory-reset`, `recovery now`), regole (`reboot`), tasto BOOT (20 s e 8 s) e watchdog (`wdReboot`, che in piu conta per l'antiloop). Il motivo va nel diario dei riavvii come ultima riga ("Riavvio: ..."). Novita visibile solo li.
- **NVS**: `Preferences` solo nel driver `drivers/vos_drv_nvs.h` (`DrvNvs`, stessi nomi, composizione). Toccati vos_wd, vos_boot, vos_sys, vos_config, vos_tls, vos_drv_ota; tolti 2 include inutili (config import/export). Stesse chiavi, stessi namespace.
- **Doppioni**: `hexOf` (crypt, recupd, mfa), il nome valido di script e schede (`utilNameOk`, era in funzioni e mod) e l'errore "Riga N:" (`utilLineErr`, era in app e mod) ora sono in `vos_util`.
- **checklayers**: nuove famiglie `nvs` e `restart` (0 fuori dai driver) e controllo `strati` (include verso l'alto da core/devices/net/security/drivers/boards: deve restare 0, senza debito). Corretto lo scanner: un `/*` dentro un commento di riga (es. `/apps/*.be`) nascondeva il codice seguente. Il debito String vero sale cosi da 2199 a 2429 (+230 righe che lo scanner non vedeva in vos_app, vos_mod, vos_funzioni_scripts e vos_shell_admin; nessuna String nuova). Base riscritta.
- Prove: `test_util` (hexOf, utilNameOk, utilLineErr), `test_wps` usa il gancio del tasto BOOT.
- Controllo legale: non applicabile per radio, privacy, licenze, marchi, export, IA e accessibilita (nessuna funzione, dato o libreria nuova). Cybersecurity: il riavvio passa da un solo punto e lascia traccia nel diario (aiuta l'analisi, in linea con lo spirito di EN 18031/CRA sulla registrazione degli eventi; norme che potrebbero essere cambiate, valutazione non legale). Nessun dato personale nel motivo (solo testi fissi e nomi delle regole).

## 1.7.62e (ottobre 2026) - File sorgente sotto le 500 righe
- `vos_funzioni.cpp` (631 righe) diviso in 3: `vos_funzioni.cpp` (esecuzione, funzioni dello script, script salvati, avvio: 467), `vos_funzioni_mem.cpp` (memoria con tetto e uscita print: 90), `vos_funzioni_scripts.cpp` (elenco, stato, uscita, stop: 123). Stato comune in `vos_funzioni_int.h` (spazio dei nomi `vosfunzioni`).
- `vos_rules.cpp` (505 righe) diviso: testo delle regole e stato per la pagina in `vos_rules_state.cpp` (33); tipi e stato comuni in `vos_rules_int.h` (spazio dei nomi `vosrules`). `vos_rules.cpp` ora 447.
- Solo codice spostato: **nessun cambio di comportamento**. Nessun sorgente (firmware e pagina, esclusi i file generati e `third_party`) supera piu 500 righe.
- Debito "Arduino" di `checklayers` non aumentato (String 2207 -> 2205, time 167, include 51): tra i file si condividono solo dati e funzioni senza String. Base `tools/layers_baseline.json` riscritta perche il codice ha cambiato file.
- Prove: `test_funzioni` include anche i 2 file nuovi.
- Controllo legale: non applicabile (nessuna funzione nuova, nessun dato, nessuna libreria).

## 1.7.62d (ottobre 2026) - Avvisi ADC2 anche su GPIO 17 e 18
- File di scheda SuperMini: `VOS_ADC2_LAST` da 16 a 18 (sull'ESP32-S3 l'ADC2 copre GPIO 11-20; 19/20 sono USB e hanno gia il loro avviso). La pagina avvisa "ADC2: con il Wi-Fi acceso..." anche su 17 e 18. Nessun numero scritto a mano nella pagina.
- **Controllo legale**: non applicabile.

## 1.7.62c (ottobre 2026) - La pagina prende i pin dal file di scheda
- `/api/pins/info` aggiunge i dati del file di scheda: `gmax` (GPIO piu alto), `led`, `ledType`, `boot`, `usb`, `adc`, `adc2`, `jtag`, `uart`, `psq` (pin liberi con PSRAM quad), `strap` (calcolato da `VOS_GPIO_STRAP` + tasto BOOT) e `lay` (disegno: piedini del fronte e piazzole del retro). Nuove voci nel file di scheda: `VOS_ADC2_*`, `VOS_JTAG_*`, `VOS_PIN_UART_*`, `VOS_PSRAMQ_*`, `VOS_BOARD_LAYOUT`, con `static_assert`.
- Pagina: niente piu `max=48`, LED 48, TX/RX 43/44, elenchi dei piedini e intervalli degli avvisi scritti a mano. Il disegno, la posizione (bordo/retro), gli avvisi dei pin e i limiti dei campi GPIO (Pin, regole, pannello pin, aggiunta periferica) arrivano dal firmware; i dati si caricano all'accesso. Senza risposta il disegno resta vuoto e i campi senza massimo (il firmware controlla comunque).
- **Nessun cambio di comportamento sulla SuperMini**: stessi numeri, stesso disegno. Restano nella pagina le funzioni indicative dei pin (`PFN`, dipendono dal chip S3, non dalla scheda).
- **Controllo legale** (valutazione preliminare, non consulenza legale; le norme possono essere cambiate): non applicabile per radio, privacy, licenze, marchi, export, IA; cybersecurity: la rotta resta in sola lettura con lo stesso livello d'accesso (ospite) e rivela solo dati della scheda gia mostrati nella pagina; accessibilita: disegno invariato (pulsanti con nome).

## 1.7.62b (ottobre 2026) - Widget "Collegati" nella Home
- Nella Home un riquadro mostra quante sessioni web sono attive (HTTP + HTTPS, dati gia presenti in `/api/svc`). Con piu di un collegato il riquadro diventa rosso con icona e testo "Attenzione: piu di un collegato". Solo l'Admin puo aprirlo (clic o Invio) per vedere "Chi e collegato"; per gli altri ruoli e solo un numero. Se il firmware non manda i campi il riquadro non compare.
- Prova: `tools/webtest/home_collegati.js`.
- **Controllo legale** (valutazione preliminare, non consulenza legale; le norme possono essere cambiate): privacy: il numero e visibile a tutti i ruoli, l'elenco con utenti e IP solo all'Admin (come prima); accessibilita: ruolo button/group, etichetta, tastiera, colore accompagnato da testo e icona; il resto non applicabile.

## 1.7.62a (ottobre 2026) - Salvataggio sicuro delle periferiche (io.cfg)
- `io.cfg` si scrive su un file temporaneo controllato (byte scritti, dimensione riletta, spazio libero) e poi si scambia; la versione buona precedente resta in `io.cfg.bak`. Lista vuota = file tolto (mai piu un file a 0 byte). All'avvio, se `io.cfg` manca, e vuoto o illeggibile, si usa la copia (avviso giallo nell'audit).
- Aggiungi, togli e rinomina rispondono "Spazio esaurito" / "Impossibile scrivere" se il file non si scrive, e l'elenco non cambia; allarme `iocfg` nell'audit finche un salvataggio non riesce.
- Le righe valide non caricate all'avvio (pin occupato) restano nel file e non spariscono al salvataggio successivo.
- Un blocco (mutex) protegge modifiche, elenco e ciclo `ioTick` tra web, terminale e app. `io del` dal terminale ora scrive nell'audit come la pagina.
- Prova: `tools/hosttest/prova_iocfg.sh` (74 prove: disco pieno, scrittura persa, copia, righe tenute).
- **Controllo legale** (valutazione preliminare, non consulenza legale; le norme possono essere cambiate): cybersecurity (EN 18031 / CRA): migliora integrita e tracciabilita (audit della rimozione da terminale); il resto non applicabile.

## 1.7.62 (ottobre 2026) - File di scheda per la SuperMini

- Nuova cartella `VesevOS/src/boards/`: il **file di scheda** (`vos_board_s3_supermini.h`) raccoglie i numeri che dipendono dalla scheda: LED (pin 48, WS2812), tasto BOOT (0), pin USB (19/20), GPIO esistenti (0-21 e 33-48), pin di avvio (3/45/46), ADC (1-10), I2C di fabbrica (8/9), pin consigliati, flash 4 MB, PSRAM 2 MB e le funzioni presenti (`VOS_HAS_*`). La scelta sta in `boards/vos_board.h`: di fabbrica e la SuperMini, senza nessun flag; un'altra scheda si sceglie con `-DVOS_BOARD_FILE="file.h"`.
- Usati da `vos_pins`, `vos_io` (`ioSuggest`, analogico), `vos_led`/`vos_config` (LED e tasto), inventario dei pin (49 voci = `VOS_GPIO_COUNT`), import della configurazione, permessi `gpio:N` delle app e banner della shell. `static_assert` fermano la compilazione se il file di scheda e incoerente.
- **Nessun cambio di comportamento**: stessi pin validi, stessi riservati, stessi elenchi consigliati, stesso banner. Resta fuori di proposito (passi successivi): pagina web (`max=48`, disegno della scheda), recovery, driver per CPU/temperatura, partizioni.
- Controllo degli strati: nuova famiglia **scheda** (pin, limiti dei GPIO, chip, flash/PSRAM/partizioni, CPU/temperatura/LED scritti a mano fuori da `boards/`). Pin e limiti: 0 rimasti; restano nel debito chip 3, memoria 14, sistema 7.
- Prove: nuova `test_board` (293 prove): pin esistenti, riservati e motivi per GPIO -2..50, mappa dei pin e `ioSuggest` per ogni classe uguali a prima.
- **Controllo legale** (valutazione preliminare, non consulenza legale; le norme possono essere cambiate): nessun cambio di radio, rete, dati o servizi. Cambiare scheda in futuro richiede una nuova valutazione radio (antenna, potenza, canali, marcature) e cybersecurity.

## 1.7.61 (ottobre 2026) - Sensori I2C (BMP280) e colori dei fili

- Nuova classe **`i2c`** nelle periferiche e nelle schede `.vdp`: legge un sensore **BMP280** (temperatura e pressione; accetta anche un BME280, senza umidita). Indirizzo 0x76 o 0x77, 100 o 400 kHz. Un solo sensore I2C per volta (un solo bus).
- Shell: `io add i2c <sda> [nome] scl=N addr=0x76 drv=bmp280 fast`. Nelle app: `dev_get("nome")` = centesimi di grado, `dev_get("nome.p")` = pascal. La pagina Periferiche e Dispositivi mostrano "25,1 C" e "1006,5 hPa", oppure "non risponde".
- Il bus si tocca solo nel driver `drivers/vos_drv_i2c` (errori e timeout da 20 ms, niente attese lunghe). Le letture avvengono solo nel ciclo principale; se il sensore non risponde si riprova a intervalli crescenti (da 2 a 30 s) e dopo 3 errori risulta "non risponde". Le pagine web usano l'ultimo valore, non toccano il bus. I pin SDA e SCL sono controllati e riservati come gli altri.
- Nuova sezione **`[pins]`** nelle schede `.vdp`: `ETICHETTA=destinazione,colore` (nome vero del pin del modulo, `vcc`/`gnd`/segnale, colore per nome o `#rrggbb`, validati). La pagina disegna i fili con quei colori e scrive il nome del colore nel disegno e nella tabella (non solo colore). Massimo 8 fili. Le schede vecchie senza `[pins]` funzionano come prima; `/io.cfg` vecchio resta leggibile.
- Catalogo `periferiche/`: `bmp280.vdp` 2.0 (ora FUNZIONA), nuovo `bmp280-77.vdp`, `ldr.vdp` 1.1, `dht11.vdp` 1.1 (resta SOLO SCHEMA), indice con SHA-256 nuovi.
- Controllo degli strati: nuova famiglia `i2c` (Wire solo nel driver); il debito `String` cala (vos_dev, vos_io, vos_mod).
- Prove: `test_bmp280` (vettore Bosch: 25,08 C e 100653 Pa), `test_io` e `test_mod` ampliati, nuova prova pagina `tools/webtest/i2c.js`. Il backoff completo non si prova sul computer (usa il tempo vero): da vedere sulla scheda.
- **Controllo legale** (valutazione preliminare, non consulenza legale; le norme possono essere cambiate): radio non applicabile; cybersecurity: il bus e locale, nessuna rete nuova, solo l'Admin aggiunge periferiche, driver scelti da elenco fisso (niente codice dai file); privacy: i valori restano sulla scheda, nessun invio; licenze: nessuna libreria nuova (Wire e del core, formule di compensazione dal datasheet Bosch, scritte da noi), file del catalogo CC0; marchi: nomi dei componenti usati solo per descrivere; export/IA: non applicabile; accessibilita: colori sempre accompagnati dal nome; sicurezza elettrica: avvisi `warn` e livello 3V3 nei file.

## 1.7.60a (ottobre 2026) - Durate con i giorni

- Le durate lunghe ora mostrano anche i **giorni**: "Ore di vita 143 h 11 min" diventa **"5 g 23 h 11 min"** (pagina Stato e comando `info`). Forma unica: `45 s`, `12 min`, `3 h 5 min`, `5 g 23 h 11 min` (dal giorno in su i pezzi in mezzo restano anche se zero, es. `1 g 0 h 0 min`).
- Lo stesso vale per la finestra "Chi e collegato" (Collegato da, ferma da, N fa). "Acceso da" mostrava gia i giorni e non cambia.
- Una funzione sola per la pagina (`fmtDur`) e una per il firmware (`durStr`, in `vos_util`). I valori dell'API restano in secondi.
- Prove: `test_util` (0 s, 59 s, 60 s, 3599, 3600, 86399, 86400, 90061, 5 giorni, valore enorme).
- **Controllo legale**: non applicabile (solo formato di un testo).

## 1.7.60 (ottobre 2026) - Script e app: registro e MQTT

- Nuova funzione funzioni VesevOS **`logtail(n)`**: ultime n righe del registro (1-20, massimo 2000 caratteri). Nelle app serve il permesso nuovo **`logread`** in `use=`.
- Nuova funzione funzioni VesevOS **`mqtt("nome", "testo")`**: pubblica su `<prefisso>/app/<nome>` (vero/falso). Nelle app serve `mqtt` in `use=` (il permesso c'era gia ma non faceva nulla). Tetto 20 messaggi al minuto (oltre il tetto restituisce falso e l'app continua); scrive solo sotto `app/`, quindi un'app non puo mandare comandi alla scheda (`cmd`) ne falsificare `status` e `state`.
- Esempio: `docs/esempi/app/logmqtt.vap`. Manuale: capitolo 26. SMTP (email diretta) escluso di proposito: l'inoltro lo fa il broker.
- Prove: `test_funzioni` 205 (nomi non validi, tetto, permessi nelle app). Provata sulla scheda .38 con un broker finto: logtail, mqtt (falso senza broker, vero con broker), tetto 20 al minuto, app d'esempio. Non provata: MQTT con TLS reale.
- **Controllo legale**: privacy (il registro puo contenere IP e nomi: serve il permesso `logread`, lo da l'Admin installando l'app; nessun invio parte da solo, MQTT e spento di fabbrica); cybersecurity (argomento limitato a `app/`, tetto di invii, nessuna credenziale nuova); licenze, marchi, radio, export, IA: non applicabile. Le norme (GDPR, CRA) possono essere cambiate: non e consulenza legale.

## 1.7.59 (ottobre 2026) - Chi e collegato (who)

- Nei widget **HTTP** e **HTTPS** (Servizi) c'e il numero dei collegati: sessioni che hanno fatto una richiesta negli ultimi 2 minuti, divise per HTTP/HTTPS. L'Amministratore ci clicca e vede l'elenco.
- Nuovo comando **`who`** (seriale e shell web, solo Amministratore): utente, ruolo, HTTP/HTTPS, indirizzo, da quanto e collegato, da quanto e fermo, ultima azione (es. `POST svc`). Le letture automatiche della pagina (stato, allarmi, servizi) non contano come azioni. Riga in piu per la seriale USB: bloccata/sbloccata e ultimo comando (solo la prima parola, mai la password).
- Nuova rotta `GET /api/who` (admin); `GET /api/svc` ha anche `usersHttp` e `usersHttps`.
- Sessioni web contemporanee: da 6 a **10** (circa 300 byte di RAM in piu).
- Prova pagina nuova: `tools/webtest/who.js`.
- **Stabilita** (possibili cause dei crash visti nel diario delle schede):
  - Event Bus: l'anti-ricorsione e ora **per task**. Prima era un segno unico: se due task pubblicavano insieme, l'evento del secondo spariva in silenzio. Nuova prova in `test_eventbus`.
  - Sessioni, numeri casuali e blocchi IP sono protetti da un blocco: i server HTTP e HTTPS (due task) li toccavano insieme senza protezione.
  - MQTT: l'ultimo errore e un numero invece di un testo condiviso tra il task del client e la pagina.
  - Registro (allarmi e storico) protetto da un blocco.
- **Rapporto dei crash** senza partizione di core dump: al crash (errore grave, watchdog dei task o degli interrupt) il gestore del core Arduino salva nella memoria RTC motivo, core, task, PC e 16 indirizzi del backtrace; all'avvio dopo finiscono nel log e in `/crash.txt` (ultimi 5, file di sistema). Comando `crash [clear|test]` (Amministratore), rotta `GET /api/crash` (Operatore). Gli indirizzi si traducono con il `.elf` della stessa versione.
- **Firmware piu leggero (-78 KB, ora circa 207 KB liberi)**: l'inglese non e piu dentro il firmware ma e un file `lang/en.json` come spagnolo e tedesco (-59 KB); tolto `sscanf` (data/ora e periferiche lette a mano).
- **Guida iniziale**: nel passo "Lingua" c'e **Aggiungi una lingua**: si scelgono uno o piu file dalla cartella `lang` dello ZIP e la scheda passa alla prima caricata.
- Corretto: i file di lingua piu grandi di 64 KB venivano rifiutati (spagnolo e tedesco pesano circa 185 KB e non si caricavano). Limite ora 256 KB (in PSRAM).
- **Registro**: lo storico (ultime 20 righe) resta anche dopo il riavvio, nel file di sistema `/audit.log` (nascosto alle API dei file, riscritto oltre 6 KB).
- Caricamenti: limite della libreria web portato a 4 MB, cosi i file troppo grandi ricevono il messaggio tradotto della rotta invece di un errore in inglese con la connessione chiusa. L'aggiornamento del recovery rifiuta subito un file piu grande dello spazio (es. il firmware).

## 1.7.58 (ottobre 2026) - Aggiornare il recovery dalla pagina

- Nuova voce del menu utente **Aggiorna recovery** (solo Amministratore): mostra la versione del recovery installato, carichi il `.bin` del recovery (SHA-256 facoltativo). Anche dalla shell: `recovery update <file> [sha256]` (file gia caricato in Sistema > File).
- Il file va tutto in PSRAM e viene controllato **prima** di toccare il recovery: programma ESP32-S3 Arduino, segmenti e somma di controllo, impronta SHA-256 interna, **marchio del recovery**, dimensione. Il firmware al posto del recovery viene rifiutato. Se il file e sbagliato il recovery vecchio resta com'e.
- Scrittura sicura: prima si controlla che all'avvio parta VesevOS (se la corrente salta, VesevOS parte lo stesso); l'intestazione si scrive per ultima; poi si rilegge tutto e si confronta. Riga nel registro: "recovery aggiornato A -> B (chi)".
- `GET /api/recovery` ha anche `ver`; nuova rotta di caricamento `POST /api/recovery/up?sha=` (admin).
- Recovery **0.4.4**: porta il marchio `REC_MARK` con la versione (serve per l'aggiornamento dalla pagina).
- Prove: nuova `tools/hosttest/test_imgcheck.cpp` (46 prove; con `VOS_REC_BIN`/`VOS_FW_BIN` prova anche i .bin veri), controllo "marchio del recovery in chiaro nel firmware", nuova prova pagina `tools/webtest/recup.js`.

## 1.7.57a (ottobre 2026) - Pulizia del codice

- Tolti i 14 avvisi del compilatore (con tutti gli avvisi accesi): 6 variabili/funzioni mai usate, contatori `volatile` scritti nel modo nuovo, spazio del testo dell'orario di riavvio programmato. Nessun cambio di comportamento.
- `tools/stub/compila.sh` funziona anche su Mac (le funzioni inline non risultano piu "doppie").

## 1.7.57 (ottobre 2026) - Schema dei collegamenti disegnato dalla pagina, con tensioni e componenti

- Le **schede modulo (.vdp)** hanno due chiavi nuove: `level=3V3|5V` (livello del segnale) e `part=serie|gnd|vcc,valore,segnale` (fino a 4 componenti da aggiungere). Il parser le controlla; le schede vecchie funzionano uguale.
- Prima di installare la pagina **disegna lo schema** dai dati: scheda con i pin (5V/3V3, GND, GPIO proposti) e modulo, fili rosso/nero/blu con la tensione scritta, frecce di direzione, resistenze e altri componenti con il valore, riquadro "Alimentatore" per 12/24/230 V. Tabella filo / dalla scheda / al modulo / tensione e note (colori anche a parole). Avvisi: segnale a 5 V su un ingresso, 230 V.
- `[wiring]` diventa facoltativo ("Disegno allegato al file" sotto lo schema). Le 7 schede di esempio non lo hanno piu: usano level e part (LED con 330 ohm in serie, LDR con 10 kohm verso GND).
- `GET /api/mod` ha anche `lv` e `parts`. `mod info` (seriale) mostra livello e componenti.

## 1.7.56b (ottobre 2026) - Il tasto BOOT per gli script

- Un gesto del tasto (1, 2 o 3 click) messo su **Libero** (di fabbrica il 3 click) e dato agli script: la nuova funzione funzioni VesevOS `btn()` torna 1, 2 o 3 (0 = nessun click, non aspetta). Vale per gli script di /scripts e per le app con `btn` in `use=`.
- Senza uno script in esecuzione i click liberi si perdono (nessun click vecchio arriva dopo). Coda di 3 click. In modo prova non arrivano allo script.
- Nella pagina del tasto: elenco dei gesti liberi. `GET /api/btn` ha `free` e `script`.

## 1.7.56a (ottobre 2026) - Tasto BOOT: click configurabili e prova

- Pagina **Dispositivi > Tasto BOOT**: scegli l'azione di **1, 2 e 3 click** veloci (niente, esce dal modo aereo, WPS, trova la scheda). Di fabbrica: 1 = modo aereo, 2 = WPS, 3 = niente. La scheda aspetta mezzo secondo dopo l'ultimo click (3 click scattano subito). Il LED fa un lampo quando ha capito il gesto.
- **Prova del tasto**: per 60 secondi il tasto non fa niente (nemmeno 2, 8 e 20 secondi) e la pagina mostra tempo, tasto premuto/rilasciato e l'ultimo gesto capito.
- Tolto l'interruttore *Avvia dal tasto BOOT* del WPS (ora e un'azione dei click) e il comando `wps button`. Nuovo comando `btn`, rotte `GET/POST /api/btn`, chiavi `btn1`, `btn2`, `btn3` nel backup, evento `btn.click`.
- Le pressioni lunghe (2, 8, 20 s) non cambiano.

## 1.7.56 (ottobre 2026) - WPS: collegarsi al router senza scrivere la password

- Nuova scheda **Rete > WPS** (solo Amministratore) con interruttore Avvia/Ferma (spento di fabbrica), metodo a **pulsante** del router e metodo con **PIN** (spento di fabbrica; PIN nuovo a ogni prova, 2 minuti, mai nel registro).
- **Tasto BOOT**: pressione breve (con "Avvia dal tasto BOOT" acceso, o prima della fine della guida) avvia o annulla il WPS; in modo aereo esce dal modo aereo come prima. Gli altri tempi non cambiano. LED: blu che respira = attesa, verde = riuscito, rosso = errore.
- Se riesce: rete e password salvate, DHCP, voce nel registro dei controlli (giallo, da "Visto"). Se non riesce: la scheda torna com'era. Il WPS lavora solo nel task di rete.
- Pulsante *Collega con WPS* nel passo Wi-Fi della guida. Comando seriale `wps`. Rotte `GET/POST /api/wps`. Package `VOS_WITH_WPS` (mettere 0 se il link non trova il WPS nelle librerie).
- Nuovi: `net/vos_wps.*`, `drivers/vos_drv_wps.*`, `tools/hosttest/test_wps.cpp` (50 prove), `tools/webtest/wps.js` (9 passi), stub `esp_wps.h`. Testi it/en/es/de, manuale cap. 25, KNOWN_ISSUES F11.

## 1.7.47 - 1.7.55 (ottobre 2026) - funzioni VesevOS, app, periferiche, schede modulo

Riassunto riunito (le voci singole non furono scritte allora).
- 1.7.47-1.7.49a: interprete **funzioni VesevOS** (MIT) per gli script `.vsc` in `/scripts` (sostituisce l'idea Lua, scartata il 10/10); comando `script`; funzioni `led()`, `act()`, `time()`, `temp()`, `log()`, `sleep()`.
- 1.7.50-1.7.52: pagina Script, app `.vap` (un file solo con manifest e permessi `use=`), pagina Dispositivi.
- 1.7.53: esecuzione delle app (un solo motore delle funzioni), menu nuovi a due livelli, Device Manager.
- 1.7.54: periferiche e pin (`vos_io`). 1.7.55: schede modulo `.vdp` (`vos_mod`, cartella `docs/devs`).
- Controllo legale: funzioni VesevOS MIT (compatibile con GPL-3.0 e licenza commerciale), copyright indicato in NOTICE.txt.

## 1.7.46 (ottobre 2026) - Servizi: dopo Ferma la pagina dice che manca Applica

- Nelle schede dei servizi (HTTP, HTTPS...), quando una modifica e salvata ma non ancora attiva (serve **Applica**, che riavvia la scheda), compare la scritta "In attesa: premi Applica..." e il pulsante Applica si evidenzia. Prima restava "Avviato" con Ferma acceso e sembrava un difetto.
- Solo la pagina (nessun cambio al firmware oltre al numero di versione). Testi it/en/es/de, prova aggiunta a smoke172.js.

## 1.7.45 (ottobre 2026) - aggiornamento firmware, passo 4: "Aggiorna firmware" nella pagina

- Nuova voce **Aggiorna firmware** nel menu utente (solo Amministratore): controlla che il recovery ci sia, poi riavvia la scheda nel recovery e mostra l'indirizzo da aprire (`http://IP:80/`, finestra privata) e cosa succede se la rete di casa non c'e (hotspot `VesevOS-recovery`, password sulla seriale).
- Nuove rotte API `GET /api/recovery` (present, kb) e `POST /api/recovery` (riavvia nel recovery, risponde con l'IP); solo Amministratore, la seconda lascia una riga nel registro. Stesso lavoro del comando `recovery now`.
- Recovery 0.3.0 invariato. Testi it/en/es/de, API.md/API.en.md rigenerati, prova della pagina aggiunta a smoke172.js.

## 1.7.44 + Recovery 0.3.0 (ottobre 2026) - aggiornamento firmware, passo 3: controlli di sicurezza

- Prima di attivare un firmware il recovery controlla: intestazione valida per ESP32-S3, immagine Arduino-ESP32, **marchio VesevOS** dentro il file, dimensione, SHA-256 (se lo scrivi nella pagina, deve coincidere) e immagine completa (`esp_ota_end`). Solo dopo imposta l'avvio.
- Se l'intestazione e sbagliata il vecchio firmware **non viene toccato**. Se l'errore arriva dopo l'inizio della scrittura, lo slot viene reso non valido (il recovery resta e non avvia un'immagine a meta).
- La pagina fa gli stessi controlli sul telefono/computer prima di inviare il file e mostra lo SHA-256 calcolato dalla scheda.
- Il firmware 1.7.44 aggiunge solo il marchio `{FW:VesevOS}` (12 byte). Il marchio nel recovery e mascherato: il recovery non puo essere caricato al posto del firmware.
- Nuove prove: `tools/hosttest/test_recheck.cpp`; stub `esp_ota_ops.h`.

## Recovery 0.2.0 (ottobre 2026) - aggiornamento firmware, passo 2: il recovery con Wi-Fi

- Il recovery (strada B2) ora si collega alla rete di casa (impostazioni lette dal file di configurazione di VesevOS) e, se non ci riesce in 30 s, apre un hotspot `VesevOS-recovery` con password casuale mostrata solo sulla seriale. Pagina minima: login con utente e password di un amministratore di VesevOS (stessa formula della pagina del firmware, la password non viaggia), poi carichi il `.bin` e il recovery lo scrive nello slot app0.
- Nessun amministratore (flash vuota): serve il codice a 8 cifre mostrato sulla seriale. Cinque errori = attesa di 60 s. Dopo 15 minuti senza accessi torna da solo a VesevOS.
- Nuova tabella partizioni: recovery 1 MB, app0 2,31 MB (indirizzo 0x110000), file invariati (stesso indirizzo, la configurazione resta). Gli script controllano che i file entrino nelle partizioni.
- Il firmware 1.7.43 non cambia. Nuovo `tools/mkrecpage.py` (genera la pagina del recovery copiando SHA-256/HMAC dalla pagina del firmware).


## 1.7.43 (ottobre 2026) - Recovery: `recovery now` ora resta nel recovery

- Prova sulla scheda del passo 1: `recovery now` entrava nel recovery ma questo tornava subito a VesevOS (sembrava un riavvio). Ora il comando lascia un segno in NVS ("vosrec/stay") e il recovery 0.1.2 resta fermo finche non scrivi `b` (avvia VesevOS) sulla seriale.
- Solo `vos_drv_ota.cpp` (firmware) e lo sketch del recovery. Nessun altro cambiamento.


## 1.7.42 (ottobre 2026) - Aggiornamento firmware, passo 1: il recovery

- Strada scelta per l'OTA senza scheda SD: un piccolo programma di **recupero** (partizione factory) piu un solo slot grande per VesevOS. Il firmware non deve piu stare in due slot, quindi niente dieta e il Bluetooth resta.
- Nuovo comando `recovery` (solo Amministratore): senza argomenti dice se il recovery c'e; `recovery now` riavvia nel recovery. Nuovo driver `vos_drv_ota` (unico file con `esp_partition_*`) e regola `ota` in checklayers.
- Nuova cartella `recovery/`: sketch `VesevOS_Recovery` 0.1.0 (per ora solo passa il comando a VesevOS), `partitions.csv` (4 MB: recovery 832 KB, app0 2,5 MB, file 640 KB), `installa.sh` (prima installazione con `esptool`).
- Il firmware vero e proprio non cambia comportamento. Con la vecchia tabella partizioni `recovery` risponde "non presente".


## 1.7.41 (ottobre 2026) - RAM: le regole occupano memoria solo se ci sono

- Misura sulla scheda (1.7.40, `ram audit`): a riposo 55% occupata (121 KB liberi); il login alla pagina costa solo 7 KB di RAM interna (il TLS va in PSRAM: funziona); il Bluetooth acceso costa circa 62 KB; dopo `ble off` la RAM torna quasi uguale (114 KB liberi, pezzo piu grande 59 KB).
- **Regole**: il task `rules` (stack da 6 KB) e le tre tabelle delle regole (circa 9 KB) esistevano sempre, anche con 0 regole. Ora il task parte solo quando c'e almeno una regola, e le tabelle stanno in memoria dinamica (in PSRAM se sono grandi) solo mentre servono. Con 0 regole si recuperano circa 15 KB di RAM interna.
- `ram audit`: ogni chiamata lascia una riga "audit" nello storico, cosi la variazione tra due audit e quella vera.
- Non toccati (decisione): gli stack di `wd`, `net`, `time`, `monitor`, `led`: il margine misurato e a riposo e non garantisce lo scenario peggiore.

## 1.7.40 (ottobre 2026) - RAM: `ram audit`, lo storico che dice dove va la memoria

- Nuovo comando `ram audit`: RAM interna con percentuale occupata, stato del TLS in PSRAM e uno **storico** automatico delle ultime 14 misure (avvio finito, Bluetooth acceso/spento, accesso e uscita dalla pagina) con la variazione della RAM libera tra una e l'altra. Cosi si vede quanto costa davvero il Bluetooth e quanto costa una pagina aperta.
- Corretta la tabella degli stack: il task `wd` e di 6144 byte (era scritto 3072), quindi il margine recuperabile del comando `ram` era sbagliato per quel task.
- Costo: 14 voci fisse da 28 byte (circa 0,4 KB, senza heap). Nessun cambio di comportamento.
- Prima parte del passo 4 (RAM sotto il 75%): piano in `claude/funzioni/VesevOS-piano-ram-autonomo.md`.

## 1.7.39 (ottobre 2026) - Bluetooth: meno frammentazione della RAM (prova)

- Misura sulla scheda (1.7.38): a riposo RAM libera 121 KB e pezzo piu grande 79 KB; col Bluetooth acceso libera 59 KB (costo reale ~62 KB, la stima nel codice era 45 KB: corretta) e pezzo piu grande 30 KB; DOPO lo spegnimento libera 121 KB (nessuna perdita) ma il pezzo piu grande resta 47 KB (frammentazione 61%): NimBLE lascia 2 piccoli blocchi nel mezzo della RAM.
- Prova: al boot, prima di rete e pagina, un avvio a vuoto + spegnimento del Bluetooth (senza annunci, senza emettere radio; saltato in modo aereo). Cosi i 2 blocchi restano in fondo alla RAM e il pezzo piu grande non cala piu al primo uso. Riga nel registro: "BLE: memoria preparata al boot, blocco piu grande X KB prima, Y KB dopo". Si spegne con `#define VOS_BLE_PRIME 0`.
- Da misurare sulla scheda: `free detail` dopo il boot (era 79 KB), dopo `ble on` e dopo `ble off`.

## 1.7.38 (ottobre 2026) - Event Bus: i package pubblicano i loro eventi

- Nuovi eventi (solo annunci: nessun cambiamento di comportamento, nessuna RAM in piu):
  - `mqtt.link` (valore 1 collegato al broker / 0 scollegato), solo quando cambia;
  - `ble.link` (1 telefono collegato / 0 scollegato);
  - `mesh.node` (una scheda vicina nuova o ricomparsa nella rete tra schede);
  - `time.sync` (ora sincronizzata e accettata dal server NTP).
- Visibili con `events` e `GET /api/events`. Con questi, la pagina potra smettere di interrogare la scheda a intervalli e aggiornarsi quando succede qualcosa (passo successivo).

## 1.7.37 (ottobre 2026) - Il nome Bluetooth segue il nome della scheda anche a Bluetooth acceso

- Se cambi il nome della scheda (hostname) mentre il Bluetooth e acceso, il Bluetooth si spegne e si riaccende da solo col nome nuovo (circa 6 secondi), tenendo il tempo che restava se c'era un limite. Se un telefono e collegato aspetta che si scolleghi, per non interromperlo. Se lo spegni tu nel frattempo, non si riaccende.
- Nota: il codice di accoppiamento cambia dopo la riaccensione (come a ogni accensione).

## 1.7.36 (ottobre 2026) - Il nome Bluetooth e il nome della scheda

- Il nome con cui il Bluetooth si annuncia non e piu fisso ("VesevOS-setup"): e il **nome della scheda** (hostname, lo stesso della rete e di mDNS). Per cambiarlo si cambia il nome della scheda; vale alla prossima accensione del Bluetooth. Le app riconoscono la scheda dall'UUID del servizio, non dal nome.
- Pagina, shell e `/api/ble` (nuovo campo `name`) mostrano il nome vero. Dalla pagina il Bluetooth si accende e si spegne senza scadenza (il tempo si da solo da shell o API).

## 1.7.35 (ottobre 2026) - Bluetooth senza timer di 10 minuti (barra Home sul limite scelto)

- Il Bluetooth non si spegne piu da solo dopo 10 minuti: resta acceso finche non lo spegne la pagina, la shell (`ble off`) o un'applicazione. Il limite di tempo e ora facoltativo: `ble on 30` (shell) o `POST /api/ble` con `min=30` (da 1 a 1440); senza `min` nessun limite. Resta spento di fabbrica e solo l'amministratore lo accende.
- La protezione non cambia: accoppiamento con codice casuale a 6 cifre, nuovo a ogni accensione, visibile solo in pagina o nella shell (mai nel registro).
- Pagina: testo del Bluetooth aggiornato ("per telefono e applicazioni"); acceso senza limite mostra "Acceso" e il codice, nella Home il widget dice "Acceso" senza barra. Stato (`/api/ble`, `/api/status`) con i nuovi campi `lim`, `bleLim` e `bleTot`. Con un limite di tempo la Home mostra il tempo che resta e la barra (calcolata sul limite scelto); senza limite dice solo "Acceso".
- Comando `wifi` via Bluetooth: tolto dall'elenco del lavoro (la configurazione dal Bluetooth non serve per ora).

## 1.7.33 (ottobre 2026) - Event Bus: rete, blocco IP, allarmi

- Nuovi eventi sull'Event Bus, tutti senza dati personali (l'indirizzo IP non compare mai: lo vede l'Operatore):
  - `net.state` (valore = stato rete: 0 avvio, 1 hotspot, 2 prova client, 3 client collegato, 4 modalita aereo), solo quando cambia;
  - `sec.ban` (valore = secondi di blocco) quando un IP viene bloccato; `sec.unban` (argomento `all` se si sbloccano tutti) quando si sblocca;
  - `audit.new` (argomento = codice dell'allarme, valore 1 giallo / 2 rosso) per un nuovo allarme; `audit.clear` quando rientra.
- Visibili con `events` (shell) e `GET /api/events`. Nessun cambiamento di comportamento. Costo RAM: nessuno (stesso anello da 24 eventi).

## 1.7.32 (ottobre 2026) - Event Bus (nucleo)

- **Nuovo `EventBus`** (`core/vos_eventbus.*`, classe PascalCase): chi cambia stato lo annuncia con `EventBus::publish(topic, arg, val)`; chi vuole saperlo si iscrive con `subscribe(prefisso, gestore)` oppure chiede "cosa e successo dopo il numero N" con `since`. Anello fisso di 24 eventi in RAM (circa 1,5 KB, nessun heap); i piu vecchi vengono sovrascritti e la risposta dice quanti se ne sono persi (`lost`). Fino a 8 ascoltatori; un gestore che pubblica a sua volta non fa ripartire altri gestori (niente ricorsione). Testo degli eventi ripulito (niente virgolette ne caratteri di controllo).
- Primo evento: `svc.state` (id del servizio, nuovo stato) ogni volta che un servizio viene avviato, fermato o riavviato (Bluetooth oggi).
- Comando shell `events [n]` (anche Operatore) e rotta `GET /api/events?since=N&n=K` (Operatore): ultimi eventi in JSON (`last`, `lost`, `ev[]`). La pagina non cambia: continua a leggere a intervalli.
- Prove sul computer: 27 nuove (anello pieno, numero dal futuro dopo un riavvio, ascoltatori, ricorsione, testo pericoloso).

## 1.7.31 (ottobre 2026) - API: documento per ogni rotta e prova sulla scheda

- **Documento API generato dal codice**: `docs/API.md` (italiano) e `docs/API.en.md` (inglese) con tutte le 126 rotte: metodo, percorso, livello, cosa fa, parametri letti e codici di errore usati, piu le regole generali (accesso, formato degli errori, codici HTTP, limiti). Lo scrive `tools/mkapidoc.py` dal codice e da `tools/api_notes.txt` (descrizioni).
- `tools/checkapi.py` ora controlla anche che il documento sia allineato al codice e che ogni rotta abbia la descrizione: una rotta nuova senza descrizione, o un parametro cambiato senza rigenerare il documento, e un errore.
- **Nuova prova sulla scheda vera** `tools/apitest.py` (si lancia dal computer: `--user admin`, chiede la password, entra e esce da solo): ogni rotta GET risponde 200 con JSON valido, `apiVersion` giusta in `/api/common` e `/api/status`, sette prove di errore che non cambiano nulla (file o id inesistenti: devono dare 4xx, `ok:false` e un `code`), rotta inesistente = 404; opzionale la prova "senza sessione = 401".
- Correzione: `POST /api/ban/unban` con un indirizzo che non e nell'elenco rispondeva `ok` senza fare nulla; ora risponde 404 `notfound` ("Indirizzo non trovato"), come gia fa il comando `unban` della shell.
- Annotato nel documento: la parola AZZERA del ripristino di fabbrica e controllata solo dalla pagina (la rotta e comunque solo per admin).

## 1.7.30 (ottobre 2026) - Home: temperatura sotto il grafico arancione

- Nel widget CPU della Home la temperatura (es. `51.3 °C`) passa **sotto il grafico arancione**, con la scritta "Temp." e il pallino arancione come C0 e C1. Sotto "CPU" resta solo la velocita (es. `80 MHz`).
- Solo pagina: il firmware cambia solo nella versione.

## 1.7.29 (ottobre 2026) - API: versione in /api/common e liste con limite

- `/api/common` ora riporta anche `apiVersion` (letta da `VOS_API_VERSION` quando si genera il file con `tools/mkcommon.py`): la versione API e visibile sia in `/api/status` sia in `/api/common` (regola API 15).
- Liste con limite e campo `more` (regola API 13): `/api/fs/list` mostra al massimo 200 voci, `/api/wifi/scan` al massimo 40 reti; se ce ne sono di piu rispondono `more:true`. Prima una cartella con migliaia di file poteva riempire la RAM.
- La pagina File avvisa "Elenco parziale: mostrate le prime N voci" quando l'elenco e troncato.
- Le altre liste (registro, autodiagnosi, utenti, sessioni) hanno gia un tetto fisso nel codice.

## 1.7.28 (ottobre 2026) - File piu piccoli: la pagina web divisa in pezzi

- `web/index.html` (2155 righe) ora si scrive a pezzi in `web/src/` (15 file: stile, parti della pagina, 8 file di programma per argomento: base, automazioni, avvio e home, file, pin e accesso, periferiche e rete, servizi, guida). L'ordine e in `web/src/ORDINE.txt`.
- Nuovo `tools/mkweb.py` assembla i pezzi in `web/index.html` (`--check` controlla che siano allineati). Ordine di lavoro: `mkweb.py`, `mklang.py`, `mkpage.py`.
- La pagina prodotta e **identica byte per byte** alla 1.7.27: nessun cambio di comportamento, stessa dimensione nel firmware.

## 1.7.27 (ottobre 2026) - File piu piccoli: la configurazione divisa

- `vos_config.cpp` (570 righe) diviso: `vos_config.cpp` (203: valori iniziali, salva, carica, ripristino), `vos_config_export.cpp` (155: scrittura del file di testo), `vos_config_import.cpp` (236: lettura e controllo delle chiavi).
- Solo spostamenti. Formato del file `vesevos.conf` invariato. Il test sull'host compila i tre file.

## 1.7.26 (ottobre 2026) - File piu piccoli: la shell divisa per gruppi

- `vos_shell.cpp` (948 righe) diviso: `vos_shell.cpp` (405: aiuti, smistamento, benvenuto, seriale, guida), `vos_shell_sys.cpp` (help, stato, file, utenti...), `vos_shell_net.cpp` (wifi, led, pin, servizi...), `vos_shell_admin.cpp` (config, mesh, mqtt, energia, reboot).
- Aiuti condivisi in `vos_shell_int.h` (interno). Solo spostamenti, comandi invariati.

## 1.7.25 (ottobre 2026) - File piu piccoli: il server web diviso per gruppi

- `vos_web.cpp` (983 righe) diviso: `vos_web.cpp` (279: avvio dei server, aiuti, pagina, lingue), `vos_web_auth.cpp` (accesso, MFA, utenti), `vos_web_dev.cpp` (periferiche, pin, LED, automazioni), `vos_web_sys.cpp` (MQTT, autodiagnosi, ora, localizzazione), `vos_web_net.cpp` (configurazione, filtro IP, watchdog, servizi di rete, HTTPS), `vos_web_files.cpp` (rete tra schede, Bluetooth, file).
- Aiuti e dati condivisi in `vos_web_int.h` (interno: gli altri moduli usano solo `vos_web.h`).
- Solo spostamenti: stesse 126 rotte, stessi livelli (`tools/checkapi.py` lo conferma). Comportamento invariato.

## 1.7.24 (ottobre 2026) - API: codici HTTP giusti

- Gli errori non rispondono piu 200: il codice HTTP segue il campo `code`. `error` = 400 (dato mancante o non valido), `bad_login` = 403 (nome/password/codice errati), `forbidden` = 403, `notfound` = 404, `state` = 409 (stato non adatto: es. spegnere l'hotspot senza Wi-Fi di casa), `toobig` = 413, `blocked` = 429 (troppi errori), `off` = 503. 401 resta solo per "sessione assente" (la pagina lo usa per rimostrare il login: mai per password errata).
- Il corpo ha sempre `ok:false`, `err` (testo) e `code`: la pagina legge come prima.
- Comportamento invariato per l'utente.

## 1.7.23 (ottobre 2026) - API: la chiave della rete schede non esce piu con GET

- `/api/mesh/key` (mostra la chiave ESP-NOW) passa da GET a POST (solo admin) e scrive una riga nel registro (chi l'ha vista). La pagina e adeguata.
- Verificate le altre GET sospette: `wifi/test`, `selftest`, `wifi/scan`, `pintest` sono sola lettura (l'avvio e gia in POST). Resta GET solo `/api/config/download` (e un scaricamento di file, admin).
- Comportamento invariato per l'utente.

## 1.7.22 (ottobre 2026) - API: versione, codici errore, elenco rotte

- `GET /api/status` ha il campo `apiVersion` (oggi 1; cambia solo per rotture dell'API).
- Gli errori hanno il campo `code` (nome breve stabile, non tradotto): `error` (generico), `blocked` (troppi errori), `unauthorized` (401), `forbidden` (403), `https_only` (403). `err` resta il testo per la pagina. Campi in piu: compatibile.
- Nuovo `tools/checkapi.py` + `tools/api_routes.txt`: elenco di tutte le 126 rotte con metodo e livello (pubblico/ospite/operatore/admin); una rotta nuova o con livello cambiato fa fallire il controllo.
- Comportamento invariato.

## 1.7.21 (ottobre 2026) - Strati: il driver dei pin

- Nuovo `src/drivers/vos_drv_gpio.{h,cpp}`: unico file con pinMode / digitalWrite / digitalRead. Lo usano prova pin, regole, tasto BOOT (avvio, autotest, Device Manager).
- Controllo strati: tutte le famiglie a 0 accessi fuori dai driver (Bluetooth, ESP-NOW, MQTT, Wi-Fi, file, pin).
- Comportamento invariato.

## 1.7.20 (ottobre 2026) - Strati: il driver dei file

- Nuovo `src/drivers/vos_drv_fs.{h,cpp}`: unico file che usa LittleFS (apri, esiste, cancella, rinomina, cartelle, spazio usato/totale). Config, diario, lingue, file, regole, MQTT, autotest, sistema, shell, web e avvio lo usano.
- Controllo strati: file 99 -> 0 accessi fuori dal driver (restano solo i pin: 12).
- Comportamento invariato.

## 1.7.19 (ottobre 2026) - Wi-Fi: ultimi accessi nel driver

- Paese/canali/potenza, risparmio energia, spegnimento prima del sonno, segnale e client dell'hotspot passano da `vos_drv_wifi`. Fuori dal driver non resta nessun accesso a `WiFi.*` (debito 40 -> 0).
- Wi-Fi iscritto nel registro dei servizi (`wifi`, sola lettura: non si ferma da li, c'e il modo aereo).
- Comportamento invariato.
- 1.7.19a: rimessa `#include <esp_wifi.h>` nel driver (errore di compilazione).

## 1.7.18 (ottobre 2026) - DHCP segue l'hotspot

- Hotspot spento = server DHCP spento in automatico (evita un secondo DHCP sulla rete di casa).
- Hotspot acceso da pagina o shell = DHCP acceso. Fine guida: hotspot e DHCP spenti.
- Senza rete di casa l'hotspot forzato distribuisce comunque gli indirizzi.
- Schede gia configurate: al primo avvio il DHCP viene spento se hotspot spento e rete di casa impostata.

## 1.7.17 (ottobre 2026) - Strati: il driver Wi-Fi
Sesto passo del riordino a strati. **Nessuna funzione nuova, comportamento invariato.**
- Nuovo `vos_drv_wifi` (strato 1, driver): l'unico file che usa la libreria Wi-Fi di Arduino (`WiFi.*`) per la rete: modo (spento/client/hotspot/entrambi), collegamento alla rete di casa, IP statico o DHCP, hotspot, cambio canale, scansione, segnale, canale, indirizzi.
- `vos_net` (servizio di rete) ora chiama solo il driver; la logica (quando collegarsi, quando tornare in hotspot, modo aereo, prova della rete di casa) e rimasta uguale, nello stesso ordine di chiamate.
- Controllo strati: accessi Wi-Fi fuori dai driver da 89 a 40 (restano nei file region, selftest, power, shell, stats, fw, sys, mqtt, dev, web, wd, time: prossimo passo).
- **Prove**: stub su tutti i file con package accesi e spenti, 181 prove sul computer, pagina con finto server.

## 1.7.16 (ottobre 2026) - Strati: MQTT diviso in driver e servizio
Quinto passo del riordino a strati. **Nessuna funzione nuova, comportamento invariato.**
- `vos_drv_mqtt` (strato 1, driver): l'unico file che conosce il client MQTT di sistema e le autorita dei certificati. Sa aprire/chiudere il collegamento al broker, pubblicare, iscriversi e avvisare (collegato, scollegato, dati, errore).
- `vos_mqtt` (servizio): argomenti, comandi in arrivo, stato, Home Assistant, coda dei comandi. Non chiama piu `esp_mqtt_client_*`.
- MQTT e iscritto nel registro dei servizi (`vos_service`) come terzo servizio; pagina, shell e registro periferiche passano dal contratto. Stato: collegato = acceso, avviato ma non collegato = acceso con problema.
- Controllo strati: accessi MQTT fuori dai driver da 11 a 0. Restano Wi-Fi 89, file 99, pin 12.
- **Prove**: stub su tutti i file con package accesi e spenti, 181 prove sul computer, pagina con finto server.

## 1.7.15 (ottobre 2026) - Strati: ESP-NOW diviso in driver e servizio
Quarto passo del riordino a strati. **Nessuna funzione nuova, comportamento invariato.**
- `vos_drv_espnow` (strato 1, driver): l'unico file che conosce ESP-NOW. Sa accendere/spegnere, mandare un pacchetto a tutti, dire canale e MAC, avvisare quando arriva un pacchetto. Sceglie da solo l'interfaccia (STA o hotspot).
- `vos_mesh` (servizio): formato dei messaggi, firma, ruoli, ripetizione, nodi. Non chiama piu `esp_now_*` ne `esp_wifi_*` per canale e MAC.
- ESP-NOW e iscritto nel registro dei servizi (`vos_service`) come secondo servizio; pagina, shell e registro periferiche passano dal contratto.
- Controllo strati: accessi ESP-NOW fuori dai driver da 11 a 0; Wi-Fi da 95 a 89.
- **Prove**: stub su tutti i file con package accesi e spenti, 181 prove sul computer, pagina con finto server.

## 1.7.14 (ottobre 2026) - Strati: il contratto dei servizi
Terzo passo del riordino a strati. **Nessuna funzione nuova, comportamento invariato.**
- Nuovo `vos_service` (`src/core/`): un solo modo per avviare, fermare, riavviare e leggere lo stato di un servizio (`serviceStart/Stop/Restart/State/Ram`). Ogni servizio si descrive con una `ServiceOps` (id, nome, ruoli, stato, avvia, ferma, dettagli, RAM usata) e si iscrive con `serviceRegister()`. Stati: spento, acceso, acceso con problema, in avvio, errore.
- Il Bluetooth e il primo servizio iscritto (`bleServiceInit()` all'avvio). Pagina, shell (`ble on/off`) e registro periferiche ora passano dal contratto; le funzioni `bleStart/bleStop` restano.
- Nuova azione `restart` nella pagina Bluetooth (`/api/ble`, `a=restart`): ferma e riaccende; per la pausa di 5 secondi tra due accensioni puo chiedere di riprovare.
- **Prove**: 181 prove sul computer (19 nuove sul registro dei servizi con un servizio finto), stub su tutti i file con package accesi e spenti, pagina con finto server, controllo strati (debito hardware invariato).

## 1.7.13 (ottobre 2026) - Strati: i file in cartelle
Secondo passo del riordino a strati. **Nessuna funzione nuova, nessun cambio di codice: si spostano solo i file.**
- `VesevOS/` contiene solo `VesevOS.ino` e la cartella `src/` (Arduino IDE compila `src/` e le sue sottocartelle). Dentro `src/`, una cartella per strato:
  - `core/` nucleo sempre presente (configurazione, log, testi, ora, watchdog, file, firmware, autotest, dati generati)
  - `security/` accessi, HTTPS, cifratura
  - `net/` rete e contatori di traffico
  - `devices/` Device Manager, pin, LED
  - `drivers/` unico posto che tocca la radio o l'hardware (oggi `vos_drv_ble`)
  - `packages/` MQTT, ESP-NOW, Bluetooth, MFA, statistiche, automazioni, risparmio energia
  - `interfaces/` pagina web, shell
- Gli `#include` dei file usano percorsi relativi al file (`../core/vos_util.h`), cosi funzionano senza impostazioni particolari.
- Gli script (`mkpage.py`, `mkcommon.py`, `mklang.py`, `mklicense.py`, `checklayers.py`) e le prove sul computer cercano i file nelle nuove cartelle; i file generati vanno in `src/core/` e `src/interfaces/`.
- **Prove**: stub su tutti i file con i package accesi e spenti, 162 prove sul computer, pagina con finto server. La compilazione vera con Arduino IDE la fai tu.

## 1.7.12 (ottobre 2026) - Strati: il Bluetooth diviso in driver e servizio
Primo passo del riordino a strati (schema nel Progetto: `VesevOS-schema-strati.md`). **Nessuna funzione nuova, comportamento invariato.**
- `vos_drv_ble` (strato 1, driver): l'unico file che conosce NimBLE. Sa accendere, spegnere, annunciarsi, ricevere e inviare testo, dire se un telefono e collegato.
- `vos_ble` (ciclo di vita): controlli di memoria, 10 minuti, pausa tra due accensioni, codice di accoppiamento, stato per pagina e shell. Le funzioni pubbliche non cambiano.
- `vos_ble_cfg` (servizio): i comandi di prima configurazione (`wifi`, `country`, `name`, `mesh`, `status`, `done`). Non conosce la radio: riceve un testo e risponde.
- Nuovo `tools/checklayers.py`: conta gli accessi diretti all'hardware fuori dai driver; il debito di partenza (`tools/layers_baseline.json`) puo solo calare. Bluetooth: zero accessi fuori dal driver. Resto del debito: Wi-Fi 95, file 99, GPIO 12, ESP-NOW 11, MQTT 11.
- **Prove**: 18 prove nuove sui comandi del telefono (162 in tutto), senza radio.

## 1.7.11a (ottobre 2026) - Accessibilita (WCAG 2.2 AA)
- Colori del testo piu contrastati in tema chiaro e scuro (rapporto almeno 4,5:1), bottoni rossi e link compresi.
- Tutte le caselle hanno un'etichetta collegata; i campi senza etichetta prendono il nome dal testo guida; icone decorative nascoste ai lettori di schermo.
- Widget e anelli cliccabili usabili da tastiera (Tab, Invio, Spazio); terminale con nome e focus da tastiera.
- Bottoni piccoli piu alti (almeno 24 px); intestazione che va a capo su schermi stretti (320 px senza scroll orizzontale).
- Nuovo test automatico `tools/webtest/a11y172.js` (contrasto, nomi, bersagli, focus, dialoghi, 320 px). Resta da provare con un lettore di schermo vero.

## 1.7.11 (ottobre 2026) - Device Manager, package, backup cifrato
- **Bluetooth con NimBLE** (libreria NimBLE-Arduino 2.5.1, Apache-2.0, da installare dal gestore librerie): circa 11 KB di RAM interna in meno rispetto a prima. Si accende e si spegne anche ripetutamente.
- **Device Manager** (un solo gruppo di menu) con tutte le periferiche: virtuali (MQTT, rete tra schede, Bluetooth, MFA, statistiche) e hardware (pin, LED, tasto BOOT, USB, temperatura, memoria, processore, radio). Tutte rispondono alle stesse regole: elenco, stato, accendi/spegni (Admin), dettagli, azioni. Nuove API `GET /api/dev`, `POST /api/dev/set` (Admin), `POST /api/dev/act` e comando `dev list|status|on|off|act`. Il menu "Stato" non c'e piu: i dati sono nei widget della Home e nelle schede Memoria, Processore e Radio.
- **Package a compilazione** (`vos_common.h`): `VOS_WITH_BLE`, `VOS_WITH_MQTT`, `VOS_WITH_MESH`, `VOS_WITH_MFA`, `VOS_WITH_STATS` (1 = dentro, 0 = fuori). Con 0 il codice sparisce, le schede spariscono dalla pagina e `diag` elenca i package presenti. Misura con tutti a 0: sketch 1.653.667 byte (52%), RAM libera 151 KB invece di 127 KB.
- **Home**: grafici nei widget (CPU, RAM, PSRAM, file), grafici In/Out del Wi-Fi, selettore di aggiornamento (1/3/5/10/30 s, fermo) e "Aggiorna ora".
- **Memoria**: i buffer di HTTPS (TLS) vanno in PSRAM (soglia 256 byte); la RAM interna libera resta stabile con pagina HTTPS e Bluetooth insieme. Comandi `ram`, `ram mark`, `ram diff`, `free detail`. L'allarme "Memoria frammentata" non chiede piu il riavvio.
- **Backup e ripristino** (Sistema, Admin): scarica senza segreti (di fabbrica) oppure **con i segreti cifrati con una frase tua** (almeno 10 caratteri; PBKDF2-HMAC-SHA256 20000 giri + AES-256-GCM), con avviso da accettare e voce nel registro. Il ripristino dice quante righe sono cambiate; una frase sbagliata conta come errore di accesso. Reset di fabbrica: si conferma scrivendo AZZERA.
- **Watchdog: modalita ridotta**. Dopo 3 riavvii automatici in un'ora la scheda non si riavvia piu e non resta ferma: spegne il servizio che si e bloccato (MQTT, rete tra schede, LED) oppure, se non lo sa, MQTT, rete tra schede e Bluetooth. Pagina web, log e recupero restano. La pagina Watchdog mostra cosa e stato spento.
- **Pagina Radio** divisa in **Impostazioni** (le scegli tu) e **Informazioni** (calcolate dalla scheda); il testo non dice piu che il paese basta per la conformita: dipende anche da hardware, antenna e montaggio.
- **Statistiche locali** (nome chiaro: i dati restano nella scheda, non vengono mai inviati fuori).
- **Seriale**: il benvenuto non scorre piu all'infinito quando il segnale USB cade e risale (monitor che si riapre, velocita diversa): conta come nuova apertura solo dopo 2 secondi di chiusura, e mai prima di 5 secondi dall'ultimo benvenuto. Backspace/Ctrl+U/Ctrl+C e tasti freccia gestiti.
- **Diario dei riavvii piu ricco** e chiusura dei collegamenti HTTPS fermi quando la RAM e poca; uscita seriale che non blocca il ciclo principale.
- **NTP piu rispettoso**: tolto Google dai server di fabbrica, avviso su cosa vede il server, ora non credibile scartata.
- Correzioni: `wifi set "Casa mia" password`, NTP che si riaccende se la guida e finita senza Wi-Fi, codice di accoppiamento Bluetooth fuori dal registro, livello del registro deciso dall'inizio della riga.
- **Prove**: 144 prove sul computer (`tools/hosttest/run.sh`, comprese quelle del backup cifrato, verificato anche con Python) e pagina provata con finto server e Playwright.
- Documenti: manuali it/en (capitoli 20 e 21), `docs/KNOWN_ISSUES` e `docs/RELEASE_DEVELOPER` in italiano e inglese.

## 1.7.9a (ottobre 2026) - RAM frammentata: si vede e si misura
- Comando **`free detail`**: RAM interna (libera, pezzo piu grande, minima), blocchi occupati e liberi, percentuale di frammentazione e PSRAM.
- **Avviso giallo** in pagina (campanella/Home) quando il pezzo di RAM libero piu grande scende sotto 45 KB; sparisce quando risale sopra 55 KB.
- Il log del Bluetooth scrive gia (1.7.8f) il pezzo piu grande a ogni accensione e spegnimento.
- **Tre correzioni dalla lista dei problemi noti**:
  - `wifi set` accetta il nome della rete con spazi tra virgolette: `wifi set "Casa mia" password` (anche la password puo stare tra virgolette). Senza virgolette funziona come prima. Vale per seriale, shell della pagina e Bluetooth resta `rete|password`.
  - **NTP si riaccende da solo** se la guida e finita senza Wi-Fi (la guida lo spegne) e il Wi-Fi di casa viene impostato dopo (shell, pagina o telefono). Se lo hai spento tu, resta spento. Nuova voce di configurazione `ntpauto` (segna "spento dalla guida").
  - Tolto l'avviso del compilatore "`inList` non usata" in vos_sys.cpp.
- **Contro i riavvii "Task watchdog"** (dal diario della scheda, 7-8 ottobre):
  - **Seriale che non blocca**: se il PC non legge in tempo (monitor aperto ma fermo), l'uscita seriale si butta via per 2 secondi senza altre attese, poi riprova. Prima ogni riga aspettava il tempo massimo e il ciclo principale poteva fermarsi fino allo scatto del watchdog.
  - **Diario piu utile**: per ogni riavvio salva il pezzo di RAM libero piu grande, quante volte la seriale non e stata letta e il servizio con il battito piu vecchio (es. "web 12s"). Il vecchio diario resta e si completa (nessuna perdita).
  - **Meno RAM per HTTPS**: se il pezzo di RAM libero piu grande scende sotto 60 KB e la pagina e ferma da 20 secondi, la scheda chiude i collegamenti HTTPS rimasti aperti (circa 40 KB l'uno); il browser li riapre da solo.
- **Seriale: si puo correggere cio che scrivi** (segnalato dalla prova): il tasto Backspace toglieva il carattere dalla riga ma sullo schermo la lettera restava; ora lo schermo la cancella davvero. In piu **Ctrl+U** e **Ctrl+C** svuotano la riga, e i tasti freccia / Canc / Home non mettono piu lettere strane (`[D`, `[3~`) nella riga.
- **Misura della RAM** (passo R0 del piano RAM, claude/VesevOS-piano-ram.md): nuovo modulo `vos_ram` e comando **`ram`** (stack libero minimo e totale di ogni task e quanto si puo togliere tenendo il 25% libero) piu **`ram mark`** / **`ram diff`** (quanto costa in RAM interna, pezzo piu grande e PSRAM accendere o spegnere un servizio). Nessun cambiamento al comportamento della scheda.
- **NTP piu rispettoso (privacy e sicurezza)**:
  - **Tolto Google**: il secondo server NTP non e piu `time.google.com` fisso. Di fabbrica c'e solo `pool.ntp.org`; un secondo server e a scelta (pagina Servizi > NTP, oppure `ntp server2 <nome|off>`; `ntp server <nome>` cambia il primo). Chiave di configurazione `server2`.
  - **Avviso chiaro**: la scheda NTP dice a quali server parla e che ogni richiesta mostra il tuo IP pubblico; anche la riga di log quando NTP si accende da solo nomina i server.
  - **Ora non credibile = scartata**: l'NTP semplice non e autenticato. Un'ora prima del 2026, o un salto di oltre un giorno dopo una sincronizzazione buona, viene scartata (torna l'ora attesa) con avviso giallo; alla quarta volta di fila si accetta (l'ora vera e cambiata). Mettere l'ora a mano azzera il confronto.
  - Non fatti (da provare sulla scheda o decisioni commerciali): NTP dal router (DHCP opzione 42) e vendor zone di ntppool.org (serve prima della vendita).
- **Documenti per GitHub** (cartella `docs/`, italiano e inglese): `KNOWN_ISSUES` (problemi noti) e `RELEASE_DEVELOPER` (guida per chi sviluppa e rilascia).
- **Correzioni dalla verifica approfondita** (revisione indipendente del codice):
  - **Sicurezza**: il codice di accoppiamento del Bluetooth non va piu nel registro (lo leggeva anche un ospite). Resta solo in pagina (Admin) e nella shell.
  - Seriale: scrittura a pezzi (non un carattere alla volta) per non bloccare `loop` quando il PC non legge.
  - Seriale: i valori degli interruttori devono essere on/off/1/0 (prima "niente" o "no" spegnevano la voce); la velocita in prova non finisce nella configurazione e una seconda prova non cancella la velocita di partenza; la pagina si aggiorna quando la prova scade.
  - Bluetooth: accensione, spegnimento e ciclo principale non si calpestano piu (blocco comune); `conn` torna a zero allo spegnimento.
  - Diario: `diaryCount` non sbaglia con file vuoti o di altro formato.
  - Guida da seriale: usa lo stesso a-capo scelto.
  - Diario: l'istantanea e protetta da un blocco brevissimo (piu task la scrivono), niente piu checksum che non torna per una sovrapposizione.
  - Registro: il livello della riga si decide dall'inizio del testo (ERRORE / ATTENZIONE / AUDIT:), non da una parola a meta riga: un nome scheda o una rete Wi-Fi con "ERRORE" dentro non alza piu il livello.
- **Prove sul computer** (passo 1 del rifacimento, nessun cambio al comportamento della scheda): cartella `tools/hosttest` con 132 prove su utilita, configurazione, registro e seriale; si lanciano con `tools/hosttest/run.sh`. Correzione del finto `Arduino.h` (le funzioni `isAlphaNumeric` ecc. rispondevano sempre si).

## 1.7.9 (ottobre 2026) - Seriale configurabile
- **Nuova scheda "Seriale (cavo USB)"** in Sistema > Sicurezza e nuovo comando `serial`: velocita (baud, con prova di 20 secondi e conferma), a capo (CR+LF / LF / CR), eco dei tasti, accetta comandi, scrive il registro, benvenuto all'apertura, attesa massima di scrittura.
- Tutta l'uscita della seriale (comandi, registro, guida) passa da un solo punto che rispetta queste impostazioni.
- Seriale senza comandi: si riaccende dalla pagina o con il tasto BOOT (8-19 s). Per spegnerla da shell serve `serial input off yes`.
- Il diario dei riavvii registra anche il passo `L:serial` di `loop`.

## 1.7.8f (ottobre 2026) - Bluetooth: accendi e spegni ripetuti
- Prova: con la pagina HTTPS aperta, tre accensioni/spegnimenti del Bluetooth di fila hanno dato "esp-aes: Failed to allocate memory" (RAM frammentata).
- **Pausa di 5 secondi** tra lo spegnimento e una nuova accensione (messaggio chiaro, vale per pagina, shell e telefono).
- **Controllo prima di accendere**: se il blocco di RAM piu grande e sotto 45 KB il Bluetooth non parte e dice di riavviare la scheda.
- Le righe del log "BLE: prima di accendere..." e "BLE: spento..." scrivono RAM libera e blocco piu grande, per vedere quanto cala a ogni giro.
- Gli oggetti di risposta del Bluetooth sono fissi (prima ne restavano due in RAM a ogni accensione).

## 1.7.8e (ottobre 2026) - a-capo giusti per PuTTY
- La seriale manda sempre CR+LF: programmi come PuTTY non mostrano piu le righe "a scalinata" (prima serviva spuntare "Implicit CR in every LF"). Vale per i comandi, `log`, `reboots` e la guida.

## 1.7.8d (ottobre 2026) - seriale: niente testo perso
- Prova 1.7.8c: nessun watchdog nei reset da USB, ma con attesa 0 la seriale perdeva pezzi di testo (riquadro iniziale, `log`, `reboots`). Ora attesa massima 10 ms per scrittura. Le righe "AVVIO ... USB" nel diario sono i reset fatti aprendo il monitor, non blocchi.

## 1.7.8c (ottobre 2026) - seriale che non blocca e diario piu chiaro
- **Seriale USB con attesa breve**: ogni scrittura aspetta al massimo 10 ms il PC (prima 100 ms; con 0 si perdevano pezzi di testo lunghi, visto nella prova). Sospetto per il "Task watchdog" 7 secondi dopo un reset da USB: durante la riconnessione del PC la scrittura sulla seriale poteva fermare `loop` per piu di 5 secondi.
- Il diario dice anche **quale passo di `loop`** era in corso (L:shell, L:ble, L:power, L:stats, L:pin, L:stable...).
- Il file del diario ha un'**intestazione con versione**: un file di formato diverso viene scartato (niente piu righe senza senso). Nuovo file /boots3.bin; i vecchi si cancellano da soli.

## 1.7.8b (ottobre 2026) - watchdog all'avvio e RAM
- **Task watchdog dopo un reset da USB** (provato: 7 secondi dopo l'avvio con la CPU in automatico, mai con la CPU fissa a 240 MHz): nel primo minuto dopo l'avvio la scheda non cambia piu la frequenza della CPU da sola. Poi la scalatura automatica riparte come prima.
- Il diario dei riavvii salva anche i MHz al momento del blocco.
- "Ultima riga grave": non conta piu l'allarme della seriale (che c'e a ogni avvio) ne le righe sul riavvio anomalo, che coprivano la riga vera.
- RAM: il report dell'Autotest e il diario usano la PSRAM; stack del task di prova 5120 B (era 6144). Minima vista in prova: 22 KB.

## 1.7.8a (ottobre 2026) - diario dei riavvii piu preciso
- Dopo un caricamento da Arduino IDE la scheda si e riavviata una volta per "Task watchdog" entro 10 secondi (visto due volte, 7/10 20:04 e 20:59). Il diario non aveva i dettagli perche la prima istantanea arrivava dopo 10 s.
- Istantanea ogni secondo nei primi 15 secondi (poi ogni 10).
- Nuova **fase di avvio** nell'istantanea (pins, fs, cfg, lang, i servizi uno per uno, avviato, loop): se la scheda si blocca all'avvio il diario dice dove.
- Il diario usa un nuovo file (/boots2.bin); il vecchio si cancella da solo.

## 1.7.8 (ottobre 2026) - "LOG COMPLETO E DIARIO DEI RIAVVII"
- **Diario dei riavvii**: gli ultimi 20 avvii restano salvati anche dopo lo spegnimento (file piccolo in memoria file). Per ognuno: numero, data e ora, motivo (accensione, watchdog, crash, brownout...), da quanto tempo era accesa la scheda, RAM minima, task piu attivo e l'ultima riga grave. Si vede in Sistema > Log (scheda "Diario dei riavvii"), nel report dell'Autotest e dalla seriale con `reboots`.
- **Istantanea prima del riavvio**: ogni 10 secondi la scheda salva in una memoria che sopravvive a watchdog e crash (non allo spegnimento) il tempo acceso, la RAM minima, il task piu attivo e l'ultima riga grave. Serve a capire chi ha causato un watchdog.
- **Riga di avvio completa** nel registro: "AVVIO n.N: motivo..., RAM, MHz". Se il riavvio e anomalo compaiono righe ATTENZIONE con i dettagli.
- **Livelli di log**: ogni riga porta [E] errore, [W] attenzione, [I] info, [D] dettaglio. In Sistema > Log si sceglie cosa mostrare e (Admin) fino a che livello registrare; di fabbrica Info. Dettaglio (spento di fabbrica) aggiunge ogni minuto il task piu attivo, la CPU e la RAM. Seriale: `log level [0-3]`.
- Correzioni dell'Autotest (ex 1.7.7a): righe lunghe non piu tagliate; secondi della prova CPU realmente misurati; la pagina riprova da sola se una richiesta si perde (non resta piu ferma su "prova 3 di 16").
- Solo dati tecnici nel diario (niente IP, MAC, nomi Wi-Fi o utenti); azzerabile da pagina e seriale.

## 1.7.7 (ottobre 2026) - "AUTOTEST"
- **Autotest** (Sistema > Autotest, Admin): 16 prove non distruttive (anche CPU e temperatura: media su 2 secondi, avviso oltre 60%, errore oltre 85%; temperatura avviso oltre 70 C, errore oltre 85 C), una per volta, ognuna con esito chiaro (OK / Avviso / Errore / Saltata) e tempo. Alla fine il **report di testo** si scarica o si copia, per mandarlo a mano a Claude.
- Il report non contiene mai password, chiavi o token. MAC, nome Wi-Fi, IP e registro sono oscurati, salvo la casella "nomi reali". Le prove attive (LED, messaggio MQTT) partono solo se spunti la casella.
- Comando seriale `selftest [active] [names]`. Nulla esce dalla scheda; il report sta in RAM (circa 2,7 KB) finche non lo chiudi.
- **Pagina piu leggera**: aggiornamento ogni 3 s (era 2 s), nessuna richiesta nuova finche la precedente non e finita, e nessuna richiesta quando la scheda del browser e nascosta o in secondo piano (prima la CPU della scheda poteva restare al 100% con la pagina lasciata aperta).
- **CPU misurata meglio**: il carico di ogni core ora si calcola dal tempo dei task IDLE (stessa fonte del Task manager). Prima la taratura a conteggio, dopo i cambi di frequenza, poteva mostrare 100% con la scheda quasi ferma (Task: IDLE0 97%, IDLE1 83%).
- **Task manager**: icone Avvia / Ferma / Riavvia alte quanto il lucchetto (26 px), righe tutte della stessa altezza.

## 1.7.6 (ottobre 2026) - "TASK E HOME RIFINITI"
- **Task manager**: stesse icone Avvia / Ferma / Riavvia dei servizi, con il fondo colorato per lo stato (Riavvia grigio se il task e fermo). Un solo componente per tutti (nessun codice doppio).
- **Home**: HTTP e HTTPS sono due widget separati, ognuno con la sua porta.
- **Tempi leggibili** in tutta la pagina (statistiche, widget, Bluetooth, nodi vicini...): i secondi diventano minuti, ore e giorni (es. 3725 s = 1 h 2 min, 93784 s = 1 g 2 h).
- Solo pagina e documenti: il firmware non cambia (versione 1.7.6).

## 1.7.5 (ottobre 2026) - "HOME E SERVIZI COERENTI"
- **Testata**: ora e data al posto dell'indirizzo IP. L'IP sta sotto il widget Wi-Fi. Il riquadro Orologio e le schede "Azioni rapide" e "Posizione" sono tolti dalla Home (la Posizione si vede cliccando la bandiera; Modo aereo e Terminale restano in Rete e nella testata).
- **Widget dei servizi** in una sola fila sotto gli anelli, con icone nostre generiche (niente loghi di marchi). Titolo "Sistema" al posto di "Stai usando". Icona Periferiche tipo USB.
- **Controlli dei servizi, un solo componente**: banner Avviato (verde) / Fermo (rosso) e icone Avvia / Ferma / Riavvia / Applica con fondo colorato per lo stato. Tolte le scritte "MQTT acceso" ecc. Riavvia grigio quando il servizio e fermo o non si puo riavviare. HTTP e HTTPS: **Applica** (riavvia la scheda con conferma) al posto di "Riavvia ora".
- Vale per: Punto di accesso, DHCP, DNS, mDNS, HTTP, HTTPS, MQTT, Rete tra schede, Statistiche, NTP, Bluetooth, Risparmio energia e MFA (Avvia = accende, Ferma = spegne; Riavvia solo dove ha senso).
- Solo pagina e documenti: il firmware non cambia (versione 1.7.5).

## 1.7.4 (ottobre 2026) - "GUIDA E HOME PIU CHIARE"
- **Mappa del mondo tolta**: la scelta del paese e un elenco con ricerca (meno RAM e meno flash; restano solo i nomi dei paesi).
- **Guida a 6 passi**: Lingua, Paese, Nome, Antenna, Wi-Fi di casa o hotspot, Fine. Il passo Wi-Fi **prova subito a collegarsi** (fino a 20 s) e dice se ha funzionato; se fallisce non si perde nulla. In modalita hotspot (senza Wi-Fi di casa) compare il passo **Ora** con fuso orario, data e ora (preimpostati dal dispositivo); con la Wi-Fi di casa l'ora arriva da NTP. A fine installazione, al primo accesso dalla Wi-Fi di casa, hotspot, portale automatico e HTTP si spengono e restano spenti (li riaccende l'utente quando vuole); la guida lo dice chiaramente.
- **Password dell'hotspot piu semplice**: 12 caratteri, solo minuscole e cifre (senza simboli e senza caratteri ambigui), sempre casuale per scheda.
- **Home**: anelli CPU (con velocita e temperatura), RAM, PSRAM, file, Wi-Fi (modo, segnale o client); orologio con data; un **widget per ogni servizio acceso** (HTTP/S, MQTT, ESP-NOW, mDNS, Bluetooth, NTP, DHCP, hotspot, risparmio energia, statistiche), con stato a parole; riga Core 0 / Core 1. Tolti il grafico della temperatura, l'indirizzo IP e il QR (resta solo quello dell'MFA). Nuova richiesta `/api/home`.
- **Password e QR dell'hotspot** solo in Rete > Punto di accesso (si vedono subito aprendo la scheda, Admin). L'avviso "la Wi-Fi di casa non si e collegata" e ora nelle notifiche.
- **MQTT e Rete tra schede**: interruttore Acceso/Spento (come HTTP) e, di fianco, pulsante **Riavvia**, spento quando il servizio e fermo.
- **Sistema > Ora**: scelta del fuso orario.
- Novita tecniche: `meshNodeCount`, `timeLastSync`, `bleLeftSec`, `cpu0`/`cpu1` nello stato.

## 1.7.3 (ottobre 2026) - "SICUREZZA ED ENERGIA"
- **Accesso in due passi (MFA, TOTP RFC 6238)**: per utente, con QR (solo da HTTPS o dall'hotspot), 8 codici di recupero, codice 6 cifre a 30 s (finestra +-1, ogni codice una sola volta). Senza ora valida: si chiede l'ora al browser (solo dopo password e codice giusti, con audit giallo) oppure solo recupero/blocco, a scelta. BOOT 8 s spegne l'MFA degli Admin (allarme giallo).
- **Anti-bot senza servizi esterni**: prova di lavoro (SHA-256, 0/12/14/16/18 bit, 14 di fabbrica), campo-trappola nascosto, blocco IP dopo i fallimenti.
- **Scheda Certificato** (Sistema): scadenza (da/a), impronta SHA-256, scarica, rigenera, importa.
- **Risparmio energia** (Servizi): modi Normale / Risparmio Wi-Fi / Sonno programmato (sveglia a tempo, da 1 min a 7 giorni), comando "Dormi adesso". La scheda CPU e passata qui dentro. Il tasto BOOT non e fonte di risveglio (solo timer o RESET).
- **Statistiche d'uso** (Sistema > Diagnostica): spente di fabbrica, anonime (niente MAC/IP), contatori Wi-Fi/Bluetooth/avvii/LED, CSV scaricabile, azzera.
- Comandi seriali: `power`, `sleep [min]`, `stats`.
- Bluetooth: scheda in Servizi, messaggio chiaro se manca RAM.

## 1.7.2 (ottobre 2026) - "BASE + SERVIZI"
- **Primo avvio**: il banner con la password dell'hotspot resta finche la guida non e finita (ad ogni apertura del monitor seriale e ogni 30 s);
  il Wi-Fi salvato da solo non fa piu risultare la scheda "configurata". Comando seriale `ap`.
- **Menu riordinati**: Periferiche (ex Hardware: Pin, LED); Servizi (Punto di accesso, HTTP, HTTPS, MQTT, Rete tra schede, Automazioni, Task,
  Watchdog, Avvio, Terminale); Sistema (Stato, File, Ora, Localizzazione con la lingua, Log, Config, Accessibilita, Note legali, Aiuto);
  Sicurezza (Password con seriale, Utenti, Filtro IP, Compliant, ex Controlli).
- **Pagina di accesso con data, ora e fuso** della scheda e avviso se l'ora e diversa da quella del dispositivo.
- **QR in Home**: hotspot = QR Wi-Fi con stampa; modo cliente = QR con l'indirizzo. Tolto dalla guida. Interruttore Admin per nasconderlo.
- **Servizio Punto di accesso, HTTP e porte** (tab nuovi): ogni servizio acceso/spento, porte HTTP/HTTPS configurabili (dal riavvio), almeno un
  protocollo web sempre acceso, HTTP-solo permesso con avviso, recupero con BOOT 8 s. Portale automatico solo con HTTP sulla porta 80.
- **Guida**: nuovo ordine (... hotspot, Wi-Fi di casa, ora). Senza Wi-Fi: NTP spento e ora a mano (avviso: niente batteria per l'orologio).
  Con Wi-Fi: indirizzo nuovo con QR e, al primo accesso dalla rete di casa, si spengono hotspot, portale automatico e HTTP. Avviso in Home
  se il collegamento fallisce.
- **Configurazione solo da seriale**: comando `setup` guidato, `wifi set|off`, `ntp on|off`, `svc ...`.
- **Pin**: schema fronte/retro ridisegnato dalla foto, funzioni e avvisi per pin, **inventario** "collegato a" salvato nella configurazione;
  GP33-37 ora ammessi.
- **RAM e spazio**: registro (18 KB) in PSRAM, HTTP con 3 collegamenti, licenze lunghe e dizionario inglese compressi (gzip) nel firmware (decompressore nostro, vos_inflate.cpp; circa 65 KB in meno).
- **Legale**: tolto l'impegno di supporto di 2 anni (progetto gratuito, senza date garantite); riferimenti normativi in NOTICE, Note legali,
  manuale, SECURITY.md; semaforo CRA verde finche gratuito.
- Manuale it/en: capitoli 12-15.
- **Menu v2**: Rete = Wi-Fi, Punto di accesso, Radio (con il Modo aereo dentro Wi-Fi); Servizi = HTTP, HTTPS, MQTT, Rete tra schede, **NTP, DHCP, DNS, mDNS**, Bluetooth (non supportato), Automazioni, Avvio; Sistema = Stato, gruppo **Diagnostica** (Task, Watchdog, Log, Terminale), File, Ora, Localizzazione, Config, Accessibilita, Note legali, Aiuto.
- **Servizi configurabili e spegnibili**: NTP, DHCP dell'hotspot (durata 10-1440 min; si spegne solo con la Wi-Fi di casa collegata), DNS del portale automatico, mDNS. DHCP, mDNS e portale valgono subito. Comando seriale `svc dhcp|mdns on|off`.
- **Home**: azioni rapide (Modo aereo con conferma, Terminale, Stampa).
- **Bluetooth**: scheda propria in Servizi (stato, codice, accendi 10 minuti); se manca RAM il messaggio dice di chiudere la pagina web.
- **Guida**: pulsante "La scheda e gia configurata" e comando seriale `setup done` (prima "Piu tardi" la lasciava riapparire a ogni avvio). Avvisi in Home e nei controlli se la guida non e finita o se il salvataggio fallisce; messaggio di avvio veritiero; comando `diag`.
- **RAM**: buffer grandi (TLS) in PSRAM, richieste della pagina in coda (2 alla volta), HTTPS con 2 collegamenti e scarto del piu vecchio, log HTTPS piu quieti; NTP nel log una volta ogni 24 h; fuso orario applicato prima della prima riga di log.

## 1.7.1 (4 ottobre 2026)
- **Prima configurazione guidata** (LED arcobaleno lento): lingua, password del pannello, paese sulla mappa, nome, ora, antenna,
  password dell'hotspot con QR ed etichetta da stampare, Wi-Fi di casa. Alla fine i servizi restano spenti.
- **Password dell'hotspot casuale** e diversa per ogni scheda (niente piu `vesevos123`), mostrata sulla seriale con la
  **schermata di benvenuto** (lingua con i tasti 1 e 2) e nella pagina (Rete > Punto di accesso, con QR). Spiegato il motivo legale
  (UE RED/EN 18031, CRA; UK PSTI). Nessuna password di fabbrica per il pannello: si sceglie al primo accesso.
- **Accesso senza password in chiaro**: prova HMAC con numero casuale. **Utenti** (fino a 8) con ruoli Amministratore, Operatore, Ospite,
  controllati dalla scheda (anche nel terminale).
- **HTTPS** (server PsychicHttp): certificato unico creato dalla scheda (ECDSA), impronta in pagina e seriale, certificato tuo facoltativo.
  Dalla rete di casa la pagina passa da sola a https; dall'hotspot resta http (rete gia cifrata).
- **Filtro IP** con regola in prova per 2 minuti e conferma; uscite di emergenza (`firewall off`, BOOT 2-7 s).
- **Controlli della configurazione** (Sicurezza > Controlli): allarmi rossi (corretti subito) e gialli, registro di chi ha cambiato cosa,
  anche le modifiche fatte fuori dal pannello.
- **Localizzazione** (Sistema): paese con mappa del mondo SVG con zoom, canali e potenza della radio secondo il paese, antenna interna/esterna
  con guadagno, fuso, server dell'ora, formati, separatore decimale, primo giorno della settimana. Dati comuni (249 paesi) dentro il firmware.
- **Servizi** (nuova categoria): MQTT (spostato qui, ora anche **mqtts** con certificato del broker), **rete tra schede ESP-NOW**
  (messaggi firmati, fino a 3 salti, ruoli nodo/gateway/sensore), **Bluetooth** per configurare dal telefono (solo a mano, 10 minuti, codice).
  Tutti spenti di fabbrica: la prima volta si accendono a mano.
- **Watchdog**: servizi bloccati, rete assente, RAM bassa, riavvio programmato; massimo 3 riavvii automatici in un'ora.
- **Tasto BOOT** quando lo lasci: <2 s modo aereo, 2-7 s filtro IP spento (azzurro), 8-19 s password azzerate (giallo), 20 s fabbrica (rosso).
- **Lingue**: inglese dentro il firmware con l'italiano; ogni lingua ha la sua bandiera (SVG) e il codice locale; menu delle lingue con bandiere.
- **Note legali** (Sistema): licenze, elenco del software usato (SBOM), dati salvati, sicurezza, regole radio. Comando `legal`.
- Manuale nuovo (`docs/manuale.md`, `docs/manual.en.md`) e pagina Aiuto (`#aiuto`). Nuovi file SECURITY.md (2 anni di aggiornamenti
  di sicurezza), SBOM.spdx.json; COMMERCIAL.md con il kit LGPL; CONTRIBUTING.md con l'accordo per i contributi (CLA).
- Il menu in alto a destra dice **Logout**. Corretto il simbolo `&#183;` che compariva come testo: la pagina ora e compressa (gzip).
- Librerie: **PsychicHttp** e **ArduinoJson** al posto di ESPAsyncWebServer e AsyncTCP.
- Strumenti: `tools/stub/compila.sh` (controllo di tutti i file senza scheda), `tools/mkcommon.py` (dati dei paesi), prova della pagina `tools/webtest/smoke171.js`.

## 1.7.0 (3 ottobre 2026)
- **MQTT** (Rete > MQTT): la scheda invia il suo stato (CPU, temperatura, RAM, segnale, IP...) a un broker e riceve comandi
  sull'argomento `<prefisso>/cmd` (le stesse azioni delle Automazioni: `led-color ff0000`, `gpio 4 1`, `reboot`...), con risposta su `cmd/result`.
  Messaggio online/offline, Home Assistant la riconosce da solo (sensori e pulsante Riavvia). E un servizio: avvio automatico o a mano,
  compare in Ordine di avvio e nel tab Task (Ferma / Riavvia). Shell `mqtt [status|start|stop|restart|pub]`, azione "MQTT: invia un messaggio" nelle Automazioni.
  Usa il client MQTT gia dentro il core ESP32: nessuna libreria in piu.
- **Modo aereo** (Rete > Modo aereo): spegne il Wi-Fi, le Automazioni continuano. Si sceglie come riaccendere la rete: al prossimo avvio,
  dopo un tempo, a un orario oppure solo a mano. Sempre: `airplane off` dalla seriale o pressione breve del tasto BOOT. LED viola. Anche nelle Automazioni.
- **Portale automatico**: in modalita hotspot, collegandoti alla rete della scheda la pagina si apre da sola (Android, iPhone, Windows, Mac).
- **Blocco degli accessi** (Sicurezza): dopo N password sbagliate dallo stesso indirizzo IP la scheda lo blocca; ogni blocco dura il doppio (max 1 ora).
  Troppe richieste senza accesso contano come errore. Elenco degli indirizzi, sblocco dalla pagina o dalla seriale (`ban`, `unban all`).
- **Pin**: rilevamento automatico del chip (modello, revisione, numero di GPIO) e schema SVG della scheda vista dall'alto, con pin colorati e cliccabili,
  linee verso chi usa un pin e pulsante Scarica SVG.
- **Task**: pulsante Riavvia accanto a Ferma; un task fermato resta in elenco con il pulsante Avvia. Shell `start <nome>`.
- **Registro (Log)**: scheda propria in Sistema, aggiornamento automatico, filtro, righe colorate, Scarica e Svuota. Fino a 150 righe con data e ora vere.
- **Ora**: data e ora a mano (anche `date set AAAA-MM-GG HH:MM`) e frequenza della sincronizzazione NTP (15 minuti ... ogni settimana, oppure solo all'avvio).
- **Menu del tasto in alto a destra**: Esci, Riavvia, Sleep (sonno profondo: si riaccende con RESET), con icone. Shell `sleep`.
- **File**: grafico a torta dello spazio (file della cartella, sistema, libero); le cartelle mostrano la loro dimensione.
- Tolto il LED aggiuntivo (pagina, shell, configurazione); le regole vecchie con `led2` vengono ignorate senza errore.
- Il MAC si vede senza pulsante copia.
- Corretto: nella 1.6.1 lo stile del pulsante copia rovinava il pannello del terminale.

## 1.6.1 (3 ottobre 2026)
- **Indirizzo MAC**: si vedono il MAC Wi-Fi (client) e quello del punto di accesso nella Home, in Rete > Indirizzo IP e in Rete > Punto di accesso.
  Un tocco lo copia. Il MAC si legge dal chip, quindi c'e anche con il Wi-Fi spento. Nuovi comandi shell `net` (rete leggibile) e `info` (riassunto della scheda).
- **Tab File rifatto**: percorso cliccabile, icone per cartelle e tipi di file (testo, JSON, immagine, binario), barra dello spazio usato.
  Su ogni voce un menu (pulsante con tre puntini, tasto destro o tocco lungo sul telefono) con Apri/Modifica, Scarica, Rinomina, Duplica, Sposta, Elimina.
  Finestre di conferma vere al posto dei vecchi riquadri del browser; avviso prima di sostituire un file che esiste gia.
- **Editor di file**: nuovo file con scelta della cartella, editor a tutto schermo con numeri di riga, riga/colonna, dimensione e spazio libero.
  Ctrl+S salva, Tab inserisce spazi (Ctrl+M per cambiare), Salva come, Incolla, Svuota, Scarica. Avviso se chiudi senza salvare.
  Controllo dei file .json prima di salvare (dice la riga dell'errore). Avviso sui file di sistema (`/rules.txt`, `/lang/`). Limite 32 KB.
- **Firmware dei file**: salvataggio sicuro (prima un file temporaneo, poi lo scambio: un calo di corrente non rovina il file), controllo dello spazio libero,
  lettura in UTF-8 (gli accenti non diventano piu "?"), i file binari non si aprono nell'editor. Nuove API `/api/fs/copy` e `/api/fs/dirs`.
- **Accessibilita** (Config > Accessibilita, oppure dal menu del tema): testo grande e molto grande, contrasto alto, colori adatti ai daltonici,
  riduci animazioni (contrasto e animazioni possono seguire il dispositivo). Link "Vai al contenuto", contorno ben visibile quando usi la tastiera,
  Esc chiude menu e finestre, pulsanti con nome per i lettori di schermo, messaggi annunciati, pulsanti piu grandi sui telefoni.
- **Icone nuove**: termometro (temperatura), banco di memoria (RAM e PSRAM), dischi sovrapposti (file), ruota dentata (Sistema), scheda SD (pronta per il futuro).
  Nel tab File un'icona per ogni tipo: cartella, testo, JSON, codice (html, js, cpp...), immagine, binario.
- Corretto: aprire un file in modifica non mostrava il titolo (errore JavaScript).

## 1.6.0 (3 ottobre 2026)
- **Terminale a pannello**: la shell web esce dalla scheda e diventa un pannello in basso, sempre disponibile da ogni scheda,
  ridimensionabile (si trascina la barra; pulsanti piccolo / medio / grande) e ricordato nel browser. Si apre dal pulsante in alto o con Ctrl + `.
  Su telefono sta sopra la barra delle icone. La scheda "Terminale" resta come scorciatoia.
- **Automazioni** (nuova scheda in Sistema): regole "Quando... Se... Allora..." che la scheda esegue da sola, anche senza rete.
  Quando: orario con giorni (sveglia), ogni N tempo, dopo N dall'avvio, all'avvio, Wi-Fi collegato/perso, temperatura sopra una soglia.
  Se: sempre, fascia oraria, certi giorni. Allora: colore/modo/luminosita del LED, LED aggiuntivo, pin acceso/spento, attesa,
  nota nel registro, aggiorna l'ora, riavvia. Editor a menu con frase di anteprima, modelli pronti (Sveglia, Dopo l'avvio, Allarme temperatura),
  "Prova ora", interruttore per ogni regola, protezione antiloop (oltre 10 esecuzioni al minuto la regola si ferma).
  Le regole stanno in `/rules.txt` (una riga per regola). Nuovo comando shell `rules [run <n>]`.
- **Ordine di avvio** (nuova scheda in Sistema): si sceglie in che ordine partono i servizi (Sistema, LED, Rete, Ora, Pagina web, Automazioni),
  trascinando o con le frecce. Ogni servizio dichiara cosa richiede e resta attaccato ad esso (vista ad albero); il firmware corregge sempre
  l'ordine perche nessun servizio parta prima di quelli che richiede. I servizi fissi (registro, pin, file e configurazione, lingua) partono sempre per primi.
  Se l'avvio con l'ordine scelto non riesce per 2 volte, la scheda torna da sola a quello predefinito. Comando shell `boot-order`.
- **Menu del tema** con scelta chiara e scritta del tema in uso (Automatico, Chiaro, Scuro), al posto del pulsante che girava tra i tre.
- **Scheda Ora**: nuovo pulsante "Aggiorna ora dalla rete" (richiede NTP acceso e Wi-Fi collegato).
- **Tema scuro corretto**: alcune variabili di colore (campi, bordi, riquadri dei messaggi) non erano definite e ora hanno i colori giusti.
- Pagina: link legali e GitHub in fondo, con versione e copyright.
- Nuove traduzioni (en, es, de) per tutte le novita; il controllo `mklang.py` ora verifica anche le liste di testi nei menu.

## 1.5.0 (3 ottobre 2026)
- README: tolta la sezione "Problemi noti" (nota sul LED del pin 38).
- **Scheda Task dinamica**: tabella che si aggiorna da sola ogni 2 secondi, ordinabile cliccando i titoli
  (nome, tipo, stato, priorita, stack libero, CPU se disponibile). Il tipo distingue Sistema, VesevOS e App.
  Si possono fermare solo i task consentiti (led, time, monitor), con conferma; gli altri hanno il lucchetto.
  Il task fermato riparte al riavvio. Nuovo comando shell `kill <nome>`. L'azione finisce nel log.

- **Nuova interfaccia a 5 tab con icone**: Home, Rete, Hardware, Sistema, Sicurezza. Barra laterale sul computer,
  barra fissa in basso sul telefono, sotto-schede dentro Hardware (Pin, LED) e Sistema (Task, Stato, File, Ora, Shell, Config).
- **Home control room**: anelli colorati verde/giallo/rosso (CPU, RAM, PSRAM, File, Wi-Fi, Temperatura) cliccabili,
  carta d'identita della scheda (chip, core, memoria, ID unico dal MAC, ore di vita), risorse, rete, grafici CPU e temperatura,
  campanella con gli allarmi, pulsante "Trova questa scheda" (il LED fa l'arcobaleno per 10 secondi).
- **Tema** automatico / chiaro / scuro, ricordato nel browser.
- **Tab Sicurezza**: cambio password (spostato da Config) e **interruttore per la password sulla seriale**
  (predefinito acceso; comando `serial-auth on|off`; BOOT 8 s e ripristino di fabbrica la riaccendono).
- Sul telefono restano fissi la barra in alto, la barra in basso e le sotto-schede.
- I messaggi verdi di conferma (Salvato, Copiato...) compaiono con una dissolvenza e spariscono da soli dopo 3 secondi; gli errori restano.
- Il firmware ora fornisce alla pagina chip, revisione, core, flash, canale Wi-Fi e dispositivi collegati all'AP.

## 1.4.3 (3 ottobre 2026)
- README rinnovato: banner, missione, visione, filosofia, schermate, mappa del progetto.
- README in inglese (`README.en.md`), banner con il Vesuvio, `assets/vesuvio.svg`.
- Pagina: logo a chip in alto a sinistra (intestazione e login), Vesuvio nel login, icona SVG della scheda del browser.
- Corretto il numero di versione scritto nel firmware (era rimasto 1.4.0).
- Link al GitHub del progetto: in fondo alla pagina, nel saluto sulla seriale e nel nuovo comando `about`.
- **Shell web migliorata** (solo pagina): aspetto da terminale con colori (errori rossi, avvisi gialli),
  cronologia con le frecce su/giu salvata nel browser (`passwd` mai salvata), completamento con Tab
  (comandi e opzioni), filtri `| grep`, `| head`, `| tail`, comandi `clear` e `history`, Ctrl+L e Ctrl+C,
  incolla su piu righe con conferma, pulsante "Copia tutto", tasti rapidi per il telefono,
  conferma prima di `reboot` e `factory-reset`.
- **Scheda Rete** (prima "Wi-Fi") con quattro sotto-schede: Wi-Fi (cerca reti, SSID, password), Indirizzo IP,
  Nome (nome host e dominio, spostati qui da Config), Punto di accesso.
  I campi IP, mask, gateway e DNS sono sempre scritti ma disattivati quando non si possono cambiare
  (DHCP: valori assegnati dal router; punto di accesso: indirizzo fisso; non connesso: vuoti).
  Con "Statico" si attivano gia precompilati con i valori in uso.
  Il firmware ora fornisce davvero mask, gateway, DNS 1 e DNS 2 e lo stato della rete.
  Corretto: durante la scansione in modo AP l'indirizzo mostrato poteva essere 0.0.0.0.
- **Contaore di vita** (come un contachilometri): ore totali di accensione della scheda, salvate ogni 10 minuti
  in memoria NVS. Non si azzera col ripristino di fabbrica. Visibile nel Riepilogo e nel comando `uptime`.

## 1.4.2 (3 ottobre 2026)
- Titolare del software: Domenico Paolella. Nome inserito nelle note legali, in `NOTICE.txt`
  e nelle intestazioni di copyright di tutti i sorgenti.

## 1.4.1 (3 ottobre 2026)
- **Prova dei pin**: nella scheda Pin i pin sono cliccabili (verde = provabile, blu = in uso, grigio = vietato).
  Si puo mettere un pin Alto, Basso, farlo Lampeggiare o Leggerlo (con resistenza verso 3,3 V o massa).
  La prova si spegne da sola (20 s le uscite, 60 s la lettura). Un popup avvisa dei rischi per la scheda.
  Pin vietati: USB, LED RGB, BOOT, pin di avvio, flash/PSRAM, pin gia usati dal sistema.
- Comando shell `pin <n> [high|low|blink|read [up|down]|off]`; API `/api/pinmap` e `/api/pintest`.

## 1.4.0 (3 ottobre 2026)
- **Traduzioni separate dal firmware**: italiano nel firmware, altre lingue come file `lang/<codice>.json`
  caricabili dalla pagina (Config > Lingue). Incluse inglese, spagnolo e tedesco. Valgono per pagina,
  shell e messaggi. Selettore di lingua nella pagina (anche al login), comando shell `lang`.
- **Licenze e note legali nel firmware**: GPL v3, LGPL v3, LGPL v2.1, Apache 2.0 e nota legale con
  titolarita e riferimenti normativi. Si leggono da Config > Licenze, dal piede di pagina e con il comando
  shell `license`. File `NOTICE.txt`.
- Doppia licenza GPL v3 + commerciale (vedi `COMMERCIAL.md`).
- Strumenti: `tools/mklang.py` (genera e controlla le lingue), `tools/mklicense.py` (testi legali).

## Licenza
- Doppia licenza: GPL v3 o successiva + licenza commerciale. Intestazione SPDX nei sorgenti.

## 1.3.6 (3 ottobre 2026)
- LED aggiuntivo comandato solo acceso/spento (digitalWrite), senza PWM. Pin predefinito 38.
- Comando shell `led2-invert on|off`; `led2` senza argomenti mostra lo stato.

## 1.3.5
- Nome host e dominio configurabili (pagina, shell, configurazione).
- Uptime senza valori a zero iniziali.

## 1.3.4
- Correzioni: fine riga nella shell web, riconnessione Wi-Fi in AP, motivo del reset.

## 1.3.0 - 1.3.3 (fase 2)
- Ora e NTP (fuso, formati data/ora, server NTP), scheda File, velocita CPU automatica o fissa,
  allarme temperatura, LED aggiuntivo, nuovi comandi shell.

## 1.2.0 (fase 1)
- Base: Wi-Fi AP + client, pagina web, shell web e seriale, password (SHA-256), LED RGB,
  scheda Pin, configurazione in stile OpenWrt, log.
