# API di VesevOS (generato da `tools/mkapidoc.py`: non modificare a mano)

Versione API: **1** (campo `apiVersion` in `/api/status` e `/api/common`). Cambia solo per rotture; aggiungere campi e sempre permesso.

## Regole generali

- **Accesso:** cookie di sessione dopo `POST /api/login`. Livelli: `pubblico` (nessuna sessione), `ospite`, `operatore`, `admin` (ogni livello include i precedenti). Senza sessione: 401 `unauthorized`; ruolo insufficiente: 403 `forbidden`.
- **Risposta:** JSON. In errore sempre `{"ok":false,"err":"testo tradotto","code":"nome"}`; `code` e stabile (usalo nelle app), `err` cambia con la lingua.
- **Codici di errore** (il codice HTTP segue `code`):

| code | HTTP | quando |
|---|---|---|
| `error` | 400 | dato mancante o non valido (nessun cambiamento fatto) |
| `bad_login` | 403 | nome, password o codice errati |
| `forbidden` | 403 | ruolo insufficiente o azione non permessa |
| `https_only` | 403 | dalla rete di casa serve HTTPS |
| `csrf` | 403 | la richiesta che modifica arriva da un altro sito (non dalla pagina della scheda) |
| `notfound` | 404 | elemento non trovato |
| `state` | 409 | stato non adatto (es. spegnere l'hotspot senza Wi-Fi di casa) |
| `toobig` | 413 | dato troppo grande |
| `blocked` | 429 | troppi errori: IP bloccato |
| `off` | 503 | servizio spento o pacchetto assente |
| `unauthorized` | 401 | manca la sessione (solo questo caso usa 401) |

- **Limiti:** corpo massimo 48 KB; elenco file 200 voci, ricerca reti 40 reti (oltre: `more:true`). Date in secondi Unix (UTC), durate in secondi, dimensioni in byte.
- **Parametri:** `application/x-www-form-urlencoded`. Regola API 12: un valore non valido non deve cambiare nulla.
- **Caricamento file** (`multipart/form-data`, solo admin, fuori dalla tabella): `POST /api/fs/up?dir=` (file in memoria interna; un pacchetto che ne sostituisce uno installato si controlla prima, e `avviso` nella risposta segnala una versione piu bassa); `POST /api/recovery/up?sha=` (nuovo recovery: va tutto in PSRAM, si controlla e solo dopo si scrive; risponde `{"ok":true,"from":"0.4.3","to":"0.4.4"}`; `sha` facoltativo); `POST /api/risorse/carica` (un file `.vrs` della pagina: controlla intestazione, id, tetto di 256 KB, lunghezza e SHA-256 prima di sostituire quello installato, che resta intatto se il nuovo non e valido; oppure un file singolo di `/usr/share/vesevos` il cui nome e nell'elenco `SHA256SUMS` della scheda (il nome lo da l'elenco, non chi invia), accettato solo se lo SHA-256 coincide con la sua riga, con tetto di 64 KB e scrittura atomica; oppure `SHA256SUMS` stesso, solo con l'id del firmware; senza spazio per due copie il file e rifiutato; risponde `{"ok":true}` oppure `{"ok":false,"err":...,"code":...}`).
- **Caricamento a pezzi** (solo admin, fuori dalla tabella; la pagina lo usa per tutti i caricamenti, perche sulle schede con poca RAM contigua un invio unico fallisce): `POST /api/risorse/pezzo?n=<nome>&o=<byte gia inviati>&e=<1 se ultimo>` (risorse, stessi controlli di `/api/risorse/carica`), `POST /api/fs/pezzo?dir=&n=&o=&e=` (file, stessi controlli di `/api/fs/up`) e `POST /api/recovery/pezzo?t=<byte del file>&o=&e=&sha=` (recovery, come `/api/recovery/up`); corpo grezzo di al massimo 8 KB (la pagina ne manda 4 KB); il pezzo con `o=0` ricomincia, gli altri devono seguire quelli accettati: risposta `{"ok":true,"n":byte accettati}`, oppure `code:"state"` con `n` (si riparte da li).
- La colonna **Parametri** e la **Errori** sono lette dal codice (indicative: gli errori elencati sono quelli esplicitamente dati dalla rotta, oltre a quelli generali sopra).

## Rotte (192)

| Metodo | Percorso | Livello | Cosa fa | Parametri | Errori |
|---|---|---|---|---|---|
| GET | `/` | pubblico | La pagina web (dal file /usr/share/vesevos/html.vrs, compressa); se il file manca o non e valido, o se il file della lingua in uso e in errore, la pagina di emergenza | `ip` | - |
| GET | `/api/aggiorna` | admin | Pagina Aggiornamenti (solo Admin): versioni installate, scelte del controllo, esito, versione pubblicata trovata (fw, rec, recOk, modo, freq, giorno, ora, oraOk, corso, ult, esito, motivo, trovato, nuovo, uff, ver, dim, data, chi, verRec) e stato dei file di /usr/share/vesevos (ris: el, f[n, s, h, t]) | - | `off` |
| POST | `/api/aggiorna/imposta` | admin | Scelte del controllo (modo 0 spento, 1 notifica, 2 installa da solo; freq 0 giorno, 1 settimana, 2 mese; giorno; ora in minuti). Da spento serve confirm=1. Solo Admin | `confirm` | `bad_request`, `error` |
| POST | `/api/aggiorna/installa` | admin | Installa la versione trovata (confirm=1): solo ufficiale e piu alta; ordine al recovery e riavvio. Solo Admin | `confirm` | `bad_request`, `state` |
| GET | `/api/aggiorna/pacchetti` | admin | App e driver installati con la versione dichiarata (lista: n, e, v); il confronto con lo store lo fa la pagina. Solo Admin | - | `off` |
| POST | `/api/aggiorna/verifica` | admin | Avvia subito un controllo online sulla scheda (task proprio; lo stato si rilegge con GET /api/aggiorna). Solo Admin | - | `state` |
| POST | `/api/airplane` | operatore | Modo aereo: spegne o riaccende la radio (on, exit) | `exit`, `on`, `param` | `error` |
| GET | `/api/ap` | ospite | Hotspot: nome, stato, client | - | - |
| POST | `/api/ap` | admin | Cambia nome/password/QR dell'hotspot (new = nuova password casuale) | `new`, `pass`, `qr`, `ssid` | `error` |
| GET | `/api/app` | operatore | App: dettaglio e controllo di un file /apps/<name>.vab (permessi u, controlli ctl, icona, byte). L'operatore solo se who=oper | `name` | `error` |
| GET | `/api/app/limite` | admin | App: limite delle app avviate insieme (lim, 0 = senza limite) e app avviate adesso (in). Solo Admin | - | - |
| POST | `/api/app/limite` | admin | App: imposta il limite delle app avviate insieme (n da 0 a 32, 0 = senza limite) e salva la configurazione. Solo Admin | `n` | `error` |
| POST | `/api/app/set` | operatore | App: comando di un controllo della pagina (name, id, v): arriva all'app come on_set(id, valore); valori controllati | `id`, `name`, `v` | `error` |
| POST | `/api/app/start` | operatore | App: avvia un'app (name). Piu app insieme, a turno; rifiutata se manca la RAM, oltre il limite dell'Amministratore o se una risorsa esclusiva (LED, tasto, gpio:N) e gia usata. Esclude gli script. L'operatore solo se who=oper | `name` | `error` |
| GET | `/api/app/state` | operatore | App: stato dell'app (name) - run in esecuzione, busy uno script o un comando in corso (le altre app non contano), vals valori dei controlli (n numero, s testo, a punti del grafico), out e err ultima uscita | `name` | `error` |
| POST | `/api/app/stop` | operatore | App: ferma l'app in corso (name). L'operatore solo se who=oper | `name` | `state` |
| GET | `/api/apps` | operatore | App: elenco di /apps/*.vab con controllo del formato (n, ok, t titolo, v versione, a autore, w chi la usa, u permessi, c controlli, icon, e errore). L'operatore vede solo le app valide con who=oper | - | `error` |
| GET | `/api/audit` | operatore | Allarmi di configurazione e storico | - | `off` |
| POST | `/api/audit/ack` | operatore | Segna come letto un allarme | `n` | - |
| GET | `/api/auth` | pubblico | Stato dell'accesso: utente, ruolo, pacchetti presenti, impronta del certificato; ml = messaggio della pagina di accesso (testo pubblico, vuoto se non c'e); nm = nome della scheda e bd = modello, per le variabili del messaggio | - | `off` |
| GET | `/api/ban` | admin | Elenco IP bloccati e regole di blocco | - | - |
| POST | `/api/ban/set` | admin | Imposta tentativi e secondi di blocco | `fails`, `secs` | `error` |
| POST | `/api/ban/unban` | admin | Sblocca un IP | `ip` | `notfound` |
| GET | `/api/boot` | operatore | Ordine di avvio dei servizi | - | `error` |
| POST | `/api/boot` | admin | Salva l'ordine di avvio | `order` | `error` |
| POST | `/api/boot/reset` | admin | Ordine di avvio predefinito | - | - |
| GET | `/api/boots` | operatore | Diario dei riavvii | - | - |
| POST | `/api/boots/clear` | admin | Cancella il diario dei riavvii | - | - |
| GET | `/api/btn` | operatore | Tasto BOOT: act (azione di 1, 2 e 3 click: 0 libero (per gli script), 1 esce dal modo aereo, 2 WPS, 3 trova la scheda), opt (azioni possibili con il nome), wpsClicks (click che avviano il WPS, 0 = nessuno), wpsOn (WPS consentito), free (per ogni gesto: libero per gli script), script (c'e uno script che legge i click), test (secondi rimasti di prova, 0 = spenta), down, heldMs, seq, last (ultimo gesto capito in prova) | - | - |
| POST | `/api/btn` | admin | Tasto BOOT (solo Admin): c1, c2, c3 = azione (0-3) per 1, 2, 3 click; test=1 | `test` | `error` |
| GET | `/api/casuale` | ospite | 32 byte casuali dal generatore del chip (rnd, esadecimale); la pagina li combina con i suoi per la password Massima. Non in cache, non nel registro | - | - |
| GET | `/api/common` | pubblico | Dati comuni (paesi, regole radio, librerie, apiVersion), in cache 24 ore; vengono dal file /usr/share/vesevos/comuni.json.gz (controllato con SHA256SUMS): se manca o non e valido risponde 503 | - | - |
| GET | `/api/config/download` | admin | Scarica la configurazione preparata | - | `error` |
| POST | `/api/config/export` | admin | Prepara la configurazione da scaricare (acc = accetto avviso, pw = frase per i segreti) | `acc`, `pw` | `error` |
| POST | `/api/config/restore` | admin | Ripristina la configurazione da file (t = testo, pw = frase) | `pw`, `t` | `error`, `toobig` |
| GET | `/api/coproc` | operatore | Coprocessore (sola lettura): ulp, lp, mem (byte), prog, wake (causa dell'ultimo risveglio) | - | - |
| POST | `/api/cpu` | admin | Modo CPU (automatico o fisso) | `down`, `gov`, `hold`, `mode`, `up` | `error` |
| GET | `/api/crash` | operatore | Rapporti degli ultimi crash (motivo, task, PC, backtrace), testo | - | - |
| GET | `/api/dev` | operatore | Elenco periferiche del Device Manager, o una sola (id) | `id` | `error` |
| POST | `/api/dev/act` | operatore | Azione di una periferica (a, arg) | `a`, `arg`, `id` | `error` |
| POST | `/api/dev/set` | admin | Accende o spegne una periferica | `id`, `on` | `error` |
| GET | `/api/elf` | operatore | App ELF: .vae installati con controllo del file e stato, permessi che chiedono (u), funzionalita spenta che chiedono (m), moduli in corso e ultimi finiti | - | `error` |
| POST | `/api/elf` | admin | App ELF: act=run (name: parte con i gruppi che il modulo chiede), kill (name), unq (name, toglie dalla quarantena) | `act`, `name` | `error` |
| GET | `/api/eventi` | admin | Eventi di sicurezza in RAM, si azzerano al riavvio (lista: k tipo, c canale, i indirizzo, u utente, n volte, q epoch, s secondi fa; ora, ult24, tot). Azzera il numero dei blocchi nuovi. Solo Admin | - | `off` |
| POST | `/api/eventi/svuota` | admin | Cancella gli Eventi di sicurezza e i contatori (confirm=1); i blocchi attivi restano. Solo Admin | `confirm` | `bad_request` |
| GET | `/api/events` | operatore | Ultimi eventi del sistema (Event Bus; argomenti: svc.state, net.state, mqtt.link, ble.link, mesh.node, time.sync, sec.ban, sec.unban, audit.new, audit.clear): since = ultimo numero visto, n = quanti (1-40, 20 di fabbrica); lost = persi | `n`, `since` | `off` |
| POST | `/api/factory` | admin | Ripristino di fabbrica e riavvio: vuole nonce e mac come /api/login (password di chi e collegato, un errore conta nel blocco accessi); la parola AZZERA e controllata solo dalla pagina | - | - |
| POST | `/api/firstpass` | pubblico | Crea la password del primo amministratore | `p` | `error`, `forbidden`, `state` |
| POST | `/api/fs/copy` | admin | Copia file | `from`, `to` | `error` |
| POST | `/api/fs/del` | admin | Cancella file o cartella | `path` | `error` |
| GET | `/api/fs/dirs` | operatore | Elenco delle sole cartelle | - | `error` |
| GET | `/api/fs/get` | operatore | Scarica un file | `path` | - |
| GET | `/api/fs/list` | operatore | Elenco di una cartella (max 200 voci, more:true se tagliato) | `path` | `error` |
| POST | `/api/fs/mkdir` | admin | Crea cartella | `path` | `error` |
| POST | `/api/fs/ren` | admin | Rinomina o sposta | `from`, `to` | `error` |
| POST | `/api/fs/save` | admin | Salva un file di testo (new = file nuovo) | `new`, `path`, `text` | `error` |
| GET | `/api/fs/text` | operatore | Legge un file di testo | `path` | - |
| GET | `/api/func` | operatore | Funzionalita: i gruppi di funzioni che i programmi possono usare (id, descrizione, ruolo di lettura e di scrittura, acceso, programmi che la usano ora) | - | `error` |
| POST | `/api/func` | admin | Concede o toglie una funzionalita: id, on=0 | `id`, `on` | `error` |
| GET | `/api/fw` | admin | Regole del firewall (filtro IP) | - | `error` |
| POST | `/api/fw` | admin | Salva il filtro IP (mode, regole, ntp) | `mode`, `ntp`, `rules` | `error` |
| POST | `/api/fw/confirm` | admin | Conferma il filtro IP dopo la prova | - | - |
| GET | `/api/home` | ospite | Dati dei widget della Home (un solo pezzo) | - | `off` |
| POST | `/api/identify` | operatore | Fa lampeggiare il LED per riconoscere la scheda | - | - |
| GET | `/api/io` | operatore | Periferiche a classi (rele, led, pin, ingresso, analogico, i2c, sd): max, sdp[] pin proposti per la microSD, io[] con n nome, c classe, g GPIO (la microSD: CS; g2 MOSI, g3 SCK, g4 MISO, k kHz), f opzioni (1 attivo basso, 2 pull-up, 4 pull-down), v valore, out uscita | - | `error` |
| POST | `/api/io/add` | admin | Crea una periferica (cls classe, gpio pin, name facoltativo, opt inv/up/down; per la microSD cls=sd, gpio=CS e opt "mosi=N sck=N miso=N khz=N", khz da 400 a 20000). Il pin e controllato; risponde con il nome | `cls`, `gpio`, `name`, `opt` | `error` |
| POST | `/api/io/del` | admin | Toglie una periferica (n nome): l'uscita si spegne e il pin torna libero | `n` | `error` |
| POST | `/api/io/rename` | admin | Cambia il nome di una periferica (n nome, to nuovo nome) | `n`, `to` | `error` |
| GET | `/api/ip6` | operatore | IPv6 della Wi-Fi di casa (Operatore): presente (il firmware ha IPv6), acceso, fisso (modo con indirizzo fisso in piu), ind (indirizzo fisso), collegato, prefisso (sempre 64), elenco (a = indirizzo, t = 0 locale / 1 globale / 2 privato / 3 altro, p = in uso). gw e dns = gateway e DNS IPv6 scritti a mano (vuoti = automatici, dal router) | - | `off` |
| POST | `/api/ip6` | admin | IPv6 (solo Admin): acceso=0 | `acceso`, `dns`, `fisso`, `gw`, `ind` | `error`, `off` |
| POST | `/api/lang` | admin | Lingua della scheda | - | `error` |
| GET | `/api/langfile` | pubblico | Frasi della pagina in una lingua (file .vlp, gzip) | `code` | - |
| GET | `/api/langs` | pubblico | Lingue disponibili | - | `error` |
| POST | `/api/led` | operatore | Colore, modo, luminosita, correzione dei canali e tonalita degli stati del LED | `br`, `color`, `mode`, `thr` | `error` |
| POST | `/api/led/anteprima` | operatore | Prova di un colore sul LED senza salvare (calibrazione, 20 s) | `c`, `fine`, `g0`, `g1`, `g2` | `error` |
| GET | `/api/license` | pubblico | Testo di una licenza (id) o elenco; notice e gpl3 sono nel firmware, apache2, mit e bsd3 nei file di /usr/share/vesevos (se il file manca o non e valido il testo e un messaggio) | `id` | - |
| GET | `/api/log` | ospite | Registro (testo) | - | - |
| POST | `/api/log/clear` | admin | Svuota il registro | - | - |
| GET | `/api/log/level` | ospite | Livello del registro | - | - |
| POST | `/api/log/level` | admin | Cambia livello del registro (lv) | `lv` | - |
| POST | `/api/login` | pubblico | Accesso con nome e password (prova HMAC: nonce, hp, mac) | `hp`, `mac`, `nonce`, `pw`, `u` | `bad_login`, `blocked`, `error` |
| POST | `/api/login/mfa` | pubblico | Secondo passaggio con codice MFA | `code`, `now`, `tok` | `bad_login`, `blocked`, `error` |
| POST | `/api/login/start` | pubblico | Inizio accesso: chiede nonce e prova di lavoro | `u` | `blocked` |
| POST | `/api/logout` | pubblico | Esce e chiude la sessione | - | - |
| GET | `/api/mesh` | ospite | Stato della rete tra schede (ESP-NOW) | - | - |
| POST | `/api/mesh` | admin | Impostazioni della rete tra schede | `auto`, `ch`, `key`, `newkey`, `role` | `error` |
| POST | `/api/mesh/key` | admin | Genera una nuova chiave | - | - |
| POST | `/api/mesh/run` | admin | Accende, spegne, riavvia (a) | `a` | `error` |
| POST | `/api/mesh/send` | operatore | Invia testo o comando a una scheda | `cmd`, `text`, `to` | `error` |
| GET | `/api/mfa` | ospite | Stato MFA dell'utente | - | - |
| POST | `/api/mfa/begin` | ospite | Inizia l'attivazione MFA | - | `error`, `forbidden` |
| POST | `/api/mfa/confirm` | ospite | Conferma con un codice | `code` | `error` |
| POST | `/api/mfa/off` | ospite | Spegne MFA | `i` | `forbidden` |
| POST | `/api/mfa/recovery` | ospite | Nuovi codici di recupero | - | `forbidden`, `state` |
| POST | `/api/mfa/set` | admin | Impostazioni MFA (admin) | `nt`, `pow` | `error` |
| GET | `/api/mod` | operatore | Una scheda modulo (name): dettagli, livello del segnale (lv: 3V3 o 5V), componenti da aggiungere (parts: k serie | `name` | `error` |
| POST | `/api/mod/del` | admin | Elimina una scheda modulo (name); le periferiche gia create restano | `name` | `error` |
| POST | `/api/mod/install` | admin | Installa una scheda modulo (name, prefix facoltativo): crea le periferiche sui pin proposti, tutto o niente | `name`, `pins`, `prefix` | `error` |
| POST | `/api/mod/save` | admin | Controlla e salva una scheda modulo /devs/<name>.vdb (name, text); un file non valido viene rifiutato; `avviso` se la versione e piu bassa di quella installata | `name`, `text` | `error` |
| GET | `/api/mods` | operatore | Schede modulo .vdb in /devs: elenco (n nome, ok, t titolo, c classe, p alimentazione, ns segnali, v versione, a autore, l licenza, w avviso, sig segnali, icon svg, e errore) | - | `error` |
| GET | `/api/mqtt` | operatore | Stato MQTT | - | - |
| POST | `/api/mqtt` | admin | Impostazioni MQTT | `auto`, `clearpass`, `every`, `ha`, `pass`, `port`, `tls` | `error`, `toobig` |
| POST | `/api/mqtt/ca` | admin | Carica il certificato CA del broker | `pem` | `error` |
| POST | `/api/mqtt/run` | operatore | Accende, spegne, riavvia (a) | `a` | `error`, `state` |
| POST | `/api/passwd` | ospite | Cambia la propria password (o = vecchia, n = nuova) | `n`, `o` | `bad_login`, `error` |
| GET | `/api/pinmap` | ospite | Mappa dei pin | - | - |
| GET | `/api/pinnotes` | ospite | Note dei pin | - | - |
| POST | `/api/pinnotes` | admin | Salva le note di un pin | `g`, `name` | `error` |
| GET | `/api/pins` | ospite | Stato dei pin: per ogni GPIO usato, owner (chi lo usa), note (classe o bus), sig (segnale: CS, MOSI, SCK, MISO, SDA, SCL; vuoto se non c'e) e fixed (riservato dal sistema) | - | - |
| GET | `/api/pins/info` | ospite | Informazioni sui pin | - | - |
| GET | `/api/pintest` | ospite | Stato della prova pin | - | - |
| POST | `/api/pintest` | operatore | Prova un pin (action, gpio, pull) | `action`, `gpio`, `pull` | `error` |
| GET | `/api/power` | operatore | Risparmio energia: modo e tempi | - | `error` |
| POST | `/api/power` | admin | Cambia modo e tempi | `awake`, `mode`, `sleep` | `error` |
| GET | `/api/progboot` | operatore | Programmi con avvio automatico, nell'ordine di avvio (k, nome, regola r 0 permesso 1 obbligatorio 2 vietato, f obbligatorio, ok il file c'e) | - | `error` |
| POST | `/api/progboot` | admin | Salva l'elenco di avvio automatico: list="s:nome,b:nome,e:nome" nell'ordine di avvio (massimo 8; un'app obbligatoria parte comunque, una vietata e rifiutata) | `list` | `error` |
| GET | `/api/progdata` | operatore | Dove le app tengono i dati: sd = la microSD si puo usare adesso, list = le app (k b | - | `error` |
| POST | `/api/progdata` | admin | Sceglie dove una app salva i dati: k=b | `k`, `name`, `where` | `error` |
| GET | `/api/progs` | operatore | Programmi in corso (script, app VesevOS, app ELF: k s | - | - |
| POST | `/api/progs` | admin | Un programma: act=stop (name), start o restart (k s | - | - |
| POST | `/api/reboot` | operatore | Riavvia la scheda | - | - |
| GET | `/api/rec` | operatore | Registratore di dati: stato, impostazioni, fonti, file, punti del grafico e ultime azioni | - | - |
| POST | `/api/rec/set` | admin | Cambia le impostazioni del registratore (on, sec, where, maxkb, limite, t, r, dev1-dev4, sec1-sec4, sect, secr, azioni, evmax) | - | `error` |
| GET | `/api/recovery` | admin | Dice se il recovery e presente e la sua versione (present 0/1, kb, ver) | - | - |
| POST | `/api/recovery` | admin | Riavvia nel recovery per caricare un nuovo firmware (risponde con ip) | - | `state` |
| GET | `/api/region` | ospite | Paese, fuso, lingua, radio | - | `error` |
| POST | `/api/region` | admin | Cambia paese, fuso, formati di data e ora (anche scritti a mano, controllati prima di salvare), taratura della temperatura, antenna, potenza | `antenna`, `country`, `datacortatesto`, `datalungafmt`, `datalungatesto`, `datefmt`, `decsep`, `gain`, `ntp`, `oralungafmt`, `oralungasec`, `oralungatesto`, `tarext`, `tarsoc`, `tempunit`, `timefmt`, `txpower`, `tz`, `tzname`, `weekstart` | `error` |
| GET | `/api/rfkill` | operatore | rfkill (Operatore): una voce per radio, r = [{n nome: wifi, hotspot, bluetooth, thread, espnow; s stato: 0 non presente nel chip, 1 non nel firmware, 2 attiva, 3 bloccata (anche con il modo aereo)}] | - | - |
| POST | `/api/rfkill` | admin | rfkill (solo Admin): radio = wifi (anche wlan), hotspot, bluetooth, thread, espnow oppure all; blocca = 1 blocca, 0 sblocca. La scelta si salva e vale al riavvio; all bloccato = modo aereo fisso, all sbloccato = via tutti i blocchi e il modo aereo. Ritorna lo stato come il GET | `blocca`, `radio` | `error` |
| GET | `/api/rules` | operatore | Testo delle automazioni | - | `off` |
| POST | `/api/rules` | operatore | Salva le automazioni | `text` | `error` |
| POST | `/api/rules/run` | operatore | Esegue una regola (i) | `i` | `error` |
| GET | `/api/script` | admin | Script: elenco di /scripts (n, s = byte), in corso (busy, name), ultima uscita (out, err), limite max | - | `error` |
| GET | `/api/script/api` | operatore | Funzioni VesevOS della scheda: scheda, funzioni (n = nome, g = gruppo, r = ruolo op/admin) | - | `error` |
| POST | `/api/script/run` | admin | Avvia uno script di /scripts in sottofondo (name) | `name` | `error`, `state` |
| POST | `/api/script/stop` | admin | Ferma lo script in corso | - | `state` |
| GET | `/api/selftest` | admin | Stato dell'autotest | - | `off` |
| POST | `/api/selftest` | admin | Avvia autotest, cancella (active, clear, names) | `active`, `clear`, `names` | `error` |
| GET | `/api/selftest/report` | admin | Rapporto dell'autotest | - | `notfound`, `off` |
| GET | `/api/serial` | admin | Impostazioni della seriale | - | `error` |
| POST | `/api/serial` | admin | Cambia una impostazione (k, v) | `k`, `v` | `error` |
| POST | `/api/serialauth` | admin | Password sulla seriale acceso/spento (on) | `on` | - |
| GET | `/api/settings` | ospite | Impostazioni generali (per la pagina); il campo alias da, per ogni periferica con alias o descrizione, nome vero -> {a alias, d descrizione} | - | `off` |
| POST | `/api/settings` | admin | Alias e descrizione di una periferica (n nome vero, alias, descrizione; un campo assente resta com'e, vuoto lo toglie; alias max 24 byte, descrizione max 120 byte, UTF-8 senza controlli ne < > " \). Risposta con dup = nome di un'altra periferica con lo stesso alias (solo avviso). Solo Admin | `alias`, `descrizione`, `n` | `error` |
| POST | `/api/setup/done` | admin | Chiude la guida (ntp = tieni NTP) | `ntp` | - |
| POST | `/api/shell` | operatore | Esegue un comando della shell (c) | `c`, `pw`, `tab` | `error` |
| POST | `/api/sleep` | admin | Mette la scheda in sonno per min minuti | `min` | `error` |
| GET | `/api/stats` | operatore | Statistiche d'uso (JSON) | - | - |
| POST | `/api/stats` | admin | Accende, spegne, azzera (on, reset) | `on`, `reset` | - |
| GET | `/api/stats.csv` | operatore | Statistiche in CSV | - | - |
| GET | `/api/status` | ospite | Stato completo (versione, apiVersion, RAM, rete, CPU; per l'Admin anche agg, ris = file di risorse con problemi: k, n, s, lerr = lingua in errore: k (0 o 1), c (codice), m (motivo 1-5), ed evb) | - | `off` |
| POST | `/api/sub` | admin | Sottosistema vdb o vde: id, on=0 | - | - |
| GET | `/api/svc` | ospite | Servizi di rete: hotspot, HTTP, HTTPS, porte, DHCP, mDNS | - | - |
| POST | `/api/svc` | admin | Cambia i servizi di rete | `apOn`, `captive`, `dhcpOn`, `elf`, `httpOn`, `httpPort`, `httpsOn`, `httpsPort`, `lease`, `mdnsOn` | `error`, `state` |
| POST | `/api/system` | admin | Nome della scheda (hostname) e dominio; messaggiologin (facoltativo): messaggio della pagina di accesso, al massimo 200 caratteri ASCII con a capo, senza barra rovesciata; assente = resta com'e, vuoto = lo toglie | `messaggiologin` | `error` |
| POST | `/api/taskkill` | admin | Ferma un task (name) | `name` | `error` |
| GET | `/api/tasklist` | operatore | Task in JSON | - | `error` |
| POST | `/api/taskrestart` | admin | Riavvia un task (name) | `name` | `error` |
| GET | `/api/tasks` | operatore | Task in testo | - | `off` |
| GET | `/api/time` | ospite | Ora e impostazioni NTP | - | `error` |
| POST | `/api/time` | admin | Impostazioni NTP | `every`, `ntp`, `serve`, `server2` | `error` |
| POST | `/api/time/set` | admin | Imposta l'ora a mano (epoch o local) | `epoch`, `local` | `error` |
| POST | `/api/time/sync` | operatore | Sincronizza ora con NTP | - | `state` |
| GET | `/api/tls` | ospite | Stato HTTPS e certificato | - | - |
| POST | `/api/tls` | admin | HTTPS: acceso, certificato, chiave, rigenera | `cert`, `key`, `on`, `regen` | `error` |
| GET | `/api/tls/cert` | ospite | Scarica il certificato | - | `state` |
| GET | `/api/updorder` | admin | Aggiornamento tramite recovery (solo Admin): ultimo esito scritto dal recovery (res, text, msg, ver, fresh), recovery presente, nome host e prefisso GitHub consentito. Leggerlo segna l'esito come visto | - | `off` |
| POST | `/api/updorder/file` | admin | Modo 2 (solo Admin, confirm=1): scrive l'ordine con gettone monouso legato all'IP, risponde con url e urlIp (http://.../#g=gettone, il gettone sta SOLO qui) e riavvia nel recovery | - | `bad_request`, `state` |
| POST | `/api/updorder/net` | admin | Modo 1 (solo Admin, confirm=1): url https consentito (lista bianca: Release ufficiali su GitHub, cartella firmware/ del repository, /updurl.txt), sha 64 cifre, ver e size facoltativi; scrive l'ordine e riavvia nel recovery, che scarica e controlla | `size` | `bad_request`, `error`, `toobig` |
| GET | `/api/users` | admin | Utenti | - | - |
| POST | `/api/users/add` | admin | Aggiunge un utente | `name`, `pass`, `role` | `error` |
| POST | `/api/users/del` | admin | Elimina un utente (i) | `i` | `error` |
| POST | `/api/users/pass` | admin | Cambia la password di un utente | `i`, `pass` | `error` |
| POST | `/api/users/set` | admin | Cambia ruolo o attivo | `i`, `on`, `role` | `error` |
| GET | `/api/vde` | operatore | Driver in ELF (.vde) in /devs: stato, bus, segnali, pin dati, alimentazione (pw), avviso (w), icona (ic, solo se installato) e se il file e valido | - | `error` |
| POST | `/api/vde` | admin | Driver in ELF: act=install (name, pins opzionali "21,22": senza, quelli proposti dal firmware), pins (name, pins: altri pin a un driver installato), del (name, toglie pin e file) | - | `error` |
| GET | `/api/wd` | operatore | Watchdog: regole e stato | - | `error` |
| POST | `/api/wd` | admin | Salva le regole del watchdog | `at`, `days`, `defaults`, `net`, `netmin`, `ram`, `ramperc`, `task`, `twdt`, `updays` | `error` |
| GET | `/api/who` | admin | Chi e collegato dal web e cosa sta facendo (utente, ruolo, ip, via http/https, da quanto, ultima azione) | - | `off` |
| POST | `/api/wifi/ap` | admin | Passa a solo hotspot (spegne il Wi-Fi di casa) | - | - |
| POST | `/api/wifi/save` | admin | Salva il Wi-Fi di casa (ssid, pass, IP) | `cleanup`, `d1`, `d2`, `dhcp`, `gw`, `ip`, `later`, `mask`, `pass`, `ssid` | `error` |
| GET | `/api/wifi/scan` | operatore | Risultato della ricerca reti (max 40, more:true se tagliato) | - | `off` |
| POST | `/api/wifi/scan` | operatore | Avvia la ricerca reti | - | - |
| GET | `/api/wifi/test` | admin | Esito dell'ultima prova di connessione | - | - |
| POST | `/api/wifi/test` | admin | Prova la connessione a una rete senza salvare | `pass`, `ssid` | `error` |
| GET | `/api/wps` | admin | Stato del WPS (solo Admin): avail, on (servizio acceso), allowed, pinOk (metodo PIN consentito), btn (con quanti click del tasto BOOT parte il WPS, 0 = nessuno), setup (prima configurazione), net, state (0 fermo, 1 in attesa, 2 riuscito, 3 errore), method (pbc o pin), left (secondi rimasti), pin (solo mentre aspetta con il PIN), ssid (dopo il successo, mai la password), err | - | - |
| POST | `/api/wps` | admin | WPS (solo Admin): on (accende o spegne il servizio), pinOk (impostazione), start=pbc | `on`, `pinOk`, `start`, `stop` | `error`, `state` |
| GET | `/apple-touch-icon.png` | pubblico | Icona PNG 180x180 per la schermata Home di iPhone e iPad, dentro il firmware. Pubblica | - | - |
| GET | `/icon-192.png` | pubblico | Icona PNG 192x192 dell'app web, dentro il firmware. Pubblica | - | - |
| GET | `/icon-512.png` | pubblico | Icona PNG 512x512 dell'app web, dentro il firmware. Pubblica | - | - |
| GET | `/manifest.webmanifest` | pubblico | Manifest dell'app web, con il nome della scheda (name, short_name, start_url, display standalone, icone 192 e 512). Pubblico | - | - |
| GET | `/tema.css` | pubblico | Il tema della pagina (file /etc/tema.css, solo se valido: al massimo 32 KB, senza @import, url(), barra rovesciata e <); altrimenti un commento e l'aspetto di fabbrica. Pubblica (serve anche alla schermata di accesso). Intestazione X-VOS-Tema: ok, fabbrica o il motivo del rifiuto | - | - |
