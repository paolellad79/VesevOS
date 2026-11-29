<p align="center">
  <img src="assets/banner.svg" alt="VesevOS - una piattaforma, mille schede, ognuna con la sua identità" width="100%">
</p>

<p align="center">
  <img alt="Licenza" src="https://img.shields.io/badge/licenza-GPL%20v3%20%2B%20commerciale-3fa7ff">
  <img alt="Scheda" src="https://img.shields.io/badge/scheda-ESP32--S3%20%C2%B7%20ESP32--C3%20%C2%B7%20ESP32--C6-37e0b0">
  <img alt="ESP-IDF" src="https://img.shields.io/badge/ESP--IDF-5.5-e7352c">
  <img alt="Stato" src="https://img.shields.io/badge/stato-in%20sviluppo-orange">
  <img alt="Lingue" src="https://img.shields.io/badge/lingue-it%20%C2%B7%20en%20%C2%B7%20es%20%C2%B7%20de-blueviolet">
</p>

<p align="center"><a href="README.md"><b>Italiano</b></a> · <a href="README.en.md">English</a></p>

<p align="center"><b>Trasforma una scheda da pochi euro in un piccolo centro di controllo: semplice da usare, sicuro per impostazione, vivo anche dove internet non c'è. Per ESP32-S3, ESP32-C3 ed ESP32-C6.</b></p>

---

## In due parole

Colleghi la scheda, apri una pagina nel browser e hai già un piccolo sistema operativo:
rete Wi-Fi, ora, file, LED, pin, shell e tante altre cose, tutto protetto da una password che scegli tu.
**Niente cloud, niente account, niente abbonamenti.** La pagina e le lingue vivono dentro la scheda.

<p align="center">
  <img src="assets/screenshot-home.png" alt="La Home: anelli di stato, carta d'identità della scheda e risorse" width="48%">
  <img src="assets/screenshot-auto.png" alt="Automazioni: regole Quando, Se, Allora" width="48%">
  <img src="assets/screenshot-avvio.png" alt="Ordine di avvio dei servizi e terminale a pannello" width="48%">
  <img src="assets/screenshot-telefono.png" alt="La pagina sul telefono, con la barra delle icone in basso" width="24%">
</p>
<p align="center"><sub>Schermate della pagina di controllo (con dati di esempio): Home in tema scuro, Automazioni, ordine di avvio con il terminale a pannello, e la versione per telefono.</sub></p>

**Nuova grafica della Home (1.8.30k)**

<p align="center">
  <img src="assets/nuova-home-desktop-chiaro.png" alt="Nuova Home, tema chiaro" width="48%">
  <img src="assets/nuova-home-desktop-scuro.png" alt="Nuova Home, tema scuro" width="48%">
  <img src="assets/nuova-home-telefono-chiaro.png" alt="Nuova Home sul telefono, tema chiaro" width="24%">
  <img src="assets/nuova-home-telefono-scuro.png" alt="Nuova Home sul telefono, tema scuro" width="24%">
</p>


**Altre grafiche approvate (1.8.30k)**

<p align="center">
  <img src="assets/nuova-login-2026-11-20-desktop-chiaro.png" alt="Login, desktop chiaro" width="48%">
  <img src="assets/nuova-login-2026-11-20-desktop-scuro.png" alt="Login, desktop scuro" width="48%">
  <img src="assets/nuova-login-2026-11-20-telefono-chiaro.png" alt="Login, telefono chiaro" width="24%">
</p>

<p align="center">
  <img src="assets/nuova-login-2026-11-20-cornetto-grande-desktop-chiaro.png" alt="Login, cornetto grande, desktop chiaro" width="48%">
  <img src="assets/nuova-login-2026-11-20-cornetto-grande-desktop-scuro.png" alt="Login, cornetto grande, desktop scuro" width="48%">
  <img src="assets/nuova-login-2026-11-20-cornetto-grande-telefono-chiaro.png" alt="Login, cornetto grande, telefono chiaro" width="24%">
  <img src="assets/nuova-login-2026-11-20-cornetto-grande-telefono-scuro.png" alt="Login, cornetto grande, telefono scuro" width="24%">
</p>

<p align="center">
  <img src="assets/nuova-login-2026-11-20-vesuvio-centrato-desktop-chiaro.png" alt="Login, Vesuvio centrato, desktop chiaro" width="48%">
  <img src="assets/nuova-login-2026-11-20-vesuvio-centrato-desktop-scuro.png" alt="Login, Vesuvio centrato, desktop scuro" width="48%">
  <img src="assets/nuova-login-2026-11-20-vesuvio-centrato-telefono-chiaro.png" alt="Login, Vesuvio centrato, telefono chiaro" width="24%">
  <img src="assets/nuova-login-2026-11-20-vesuvio-centrato-telefono-scuro.png" alt="Login, Vesuvio centrato, telefono scuro" width="24%">
</p>


> **Stato:** versione 1.8.38, per ESP32-S3, ESP32-C3 ed ESP32-C6 (la H2 e in prova). Il progetto cresce a fasi: guarda "Dove stiamo andando".

## Perché si chiama VesevOS

**Vesevo** (in latino *Vesevus*) è l'antico nome del **Vesuvio**, il vulcano che da sempre veglia sul golfo di Napoli.
Ci è piaciuto perché racconta bene l'idea: un'energia sempre accesa, piccola ma affidabile, che resta al suo posto
anche quando intorno tutto tace. Da qui il vulcano nel banner.

## Missione

> **Rendere semplice e sicuro trasformare una scheda ESP32 in un dispositivo utile, anche per chi comincia adesso.**

Chi si avvicina all'elettronica spesso si ferma davanti a un muro: librerie da scegliere, configurazioni
da scrivere, sicurezza da inventare. VesevOS toglie il muro. Ti dà una base già pronta, ben fatta e
spiegata con parole semplici, su cui costruire quello che ti serve.

## Visione

> **Una piattaforma comune per mille schede, dove ognuna ha la sua identità e la sua funzione, scelta dall'utente.**

Oggi VesevOS è la **base standard**: il nucleo uguale per tutte le schede. Domani ogni scheda avrà il suo
ruolo (stazione meteo, nodo sensore, ripetitore, punto di comunicazione...) con un percorso guidato per
scegliere la funzione, collegare gli accessori "plug and play" e metterla al lavoro. Pensiamo a
schede che funzionano **anche dove la rete non arriva**: in campagna con un pannello solare, in
una situazione di emergenza, in silenzio radio quando serve, o comunicando in modi alternativi.

## Filosofia

| | Principio | Cosa significa |
|---|---|---|
| 🧭 | **Semplice prima di tutto** | Parole semplici, percorsi guidati, niente da capire per forza. Chi vuole può andare a fondo. |
| 🔐 | **Sicuro per impostazione** | La password protegge pagina, shell e API. Quello che è pericoloso chiede conferma. |
| 📴 | **Funziona senza internet** | Nessuna dipendenza dal cloud. Pagina, lingue e licenze sono dentro la scheda. |
| 🔍 | **Aperto e trasparente** | Codice leggibile, nessun tracciamento nascosto. Se un giorno servirà una statistica, sarà **solo con il tuo consenso**. |
| 🧩 | **Modulare** | Si accende solo ciò che serve: ogni servizio ha il suo interruttore e consuma solo se attivo. |
| 🌍 | **Per tutti** | Italiano, inglese, spagnolo e tedesco, e si può aggiungere una lingua con un solo file. |
| 🔋 | **Affidabile e frugale** | Pensato per reggere i blackout e per consumare poco, anche con la batteria. |

## Novità della 1.8.30k

- **Tre schede, un solo sistema**: VesevOS gira ora anche su **ESP32-C3**, oltre a ESP32-S3 e ESP32-C6.
- **Sonno profondo**: `standby profondo tempo <secondi>`. Alla riaccensione la scheda riparte da zero, come una riaccensione programmata.
- **Grafica interna riscritta**, con un nuovo stile.
- **File di risorse con versione e dipendenze nel file**, nuovo formato `.vgz` e impronta SHA-256 interna.
- **Pagina iniziale** con il cornetto sopra la scritta VesevOS.
- **Guida per compilare ogni scheda**, passo per passo: [docs/COMPILARE.md](docs/COMPILARE.md).

## Novità della 1.8.24c

- **Due schede, un solo sistema**: VesevOS ora gira su **ESP32-S3** e su **ESP32-C6** (Wi-Fi 6 e Bluetooth 5). Stessa pagina, stesse funzioni, stesso modo di lavorare: scegli la scheda, il resto lo fa VesevOS.
- **Più leggero, più veloce**: pagina, manuale, lingue, licenze, dati dei comuni e tabella radio sono ora **file propri sulla scheda** (`/usr/share/vesevos/`), ognuno controllato con SHA-256. Il firmware è più snello e lascia più spazio alle tue idee.
- **Carica da file, ovunque**: in ogni sezione trovi il pulsante per caricare dal computer firmware, recovery, pacchetti e file di risorse. Un solo gesto, sempre lo stesso.
- **Aiuto a portata di mano**: la scheda Aiuto ti dà l'essenziale in poche righe; la guida dettagliata e completa è sul sito GitHub del progetto.
- **La scheda ti parla con il LED**: un piccolo codice a lampi racconta cosa sta succedendo, anche senza schermo e senza computer. Sul LED a un solo colore il battito arriva fino allo spento, per riconoscerlo a colpo d'occhio.
- **Prima attivazione in un attimo**: alla prima accensione **premi il tasto BOOT e parte l'installazione guidata**. Passo dopo passo scegli lingua, password e rete.

## Novità della 1.8.16

- **Driver unici**: un solo modo per installare i driver, `.vdb` (funzioni VesevOS) o `.vde` (ELF), dalla pagina Driver o con `vesevos-driver list|info|install|pins|remove`. I pin sono proposti e puoi cambiarli.
- **Programmi**: script `.vsb`, app `.vab` e app ELF `.vae` stanno nelle pagine Script e App; i programmi in esecuzione compaiono nei **Task** con ferma e riavvia, e hanno l'**avvio automatico** nel pannello Avvio.
- **Funzionalità** (Sistema): un interruttore per gruppo di primitive (log, sd, dev, gpio, i2c, spi, time, files, ble) per decidere cosa possono usare i programmi.
- **microSD**: si monta da sola, si naviga in `/media/sd` con `cd`, `ls`, `cat`, `cp`, `mv`, `rm`, `mkdir`, si formatta in FAT32 dal pannello o con `vesevos-drive_manager format` (senza bloccare la shell). I programmi si possono avviare anche dalla scheda.
- **Dati delle app**: le app che salvano dati scelgono tra memoria flash (`/var/lib/<nome>/`) e microSD (`/media/sd/app/<nome>/`).
- **Pagina Pin**: schema della scheda fronte e retro con i blocchi delle periferiche, le funzioni possibili di ogni pin e il comando `lspin` nella shell.
- **ELF di serie**: moduli ELF caricabili senza avvisi, con le stesse primitive dei programmi delle funzioni VesevOS.
- **Pagina di installazione** in [`flash/`](flash/README.md) con scelta delle parti da scrivere: puoi **conservare** le impostazioni, il contatore dei riavvii e il tempo di vita, oppure fare l'installazione completa.
- **Sito e pacchetti**: pagina iniziale, elenco di driver, app e script con SHA-256, e pagina Tecnologie e licenze (cartelle `store/`, `aggiorna/`, `licenze/`).

## Novità precedenti (1.8.0b)

- **Shell con comandi classici**: `pwd`, `cd`, `ls`, prompt `utente@hostname:cartella$`, Tab, `man`, `whoami`, `id`, `df`, `uname`, `ping`, `gzip`/`unzip`/`tar`/`zip`, `cpu` e i comandi `vesevos-*` (cpuinfo, services, bugreport, config, network, led_control, cleaner, drive_manager, backup, update).
- **Accesso alla seriale** con utente, password e codice MFA; ruoli per ogni sottocomando; la password non resta nella cronologia; spegnimento e sospensione con conferma, `/api/sleep` solo per l'Admin.
- **LED con trigger** (flash, wifi, cpu) e colori scelti da te. Nella pagina LED/QR l'Admin ora e riconosciuto (correzione della 1.8.0b).
- **Server HTTP minimo** per il redirect verso HTTPS (meno RAM), correzione del panico dopo il cambio del nome host, watchdog piu larghi e modificabili, governor della CPU (ondemand/conservative/schedutil).
- **Recovery 0.5.1**: il gettone monouso vale anche per l'avvio normale, pagina nuova, messaggi di accesso piu chiari.
- **Cartella [`firmware/`](firmware/LEGGIMI.md)**: firmware e recovery gia compilati (1.8.30k per S3, C3 e C6, Recovery 0.5.4f, 0.5.3, 0.5.2 e 0.5.1, e le versioni precedenti) con SHA-256 e un elenco `indice.json`.
- **Pagina di prima installazione** in [`flash/`](flash/README.md): scrive la scheda dal browser (Web Serial), controllando ogni file prima di scrivere.
- Costruito solo con ESP-IDF 5.5, senza Arduino.
- **Aggiornamento senza cavo e senza scheda SD** (dalla 1.7.45): dal menu utente scegli *Aggiorna tramite recovery*; il recovery controlla che il file sia davvero un firmware VesevOS (intestazione, marchio, dimensione, SHA-256) prima di attivarlo.
- Sul controllo dell'origine: lo SHA-256 dice che il file non e rotto, NON chi lo ha fatto. Non c'e una firma digitale (per ora): vedi [SECURITY.md](SECURITY.md).

## Cosa fa oggi

- **Rete**: modo AP (la scheda crea la sua rete Wi-Fi) e modo client, IP automatico o fisso, scansione reti, nome host e dominio configurabili (`nome.local` con mDNS).
- **Pagina web** con categorie Home, Rete, Servizi, Periferiche, Sistema, Sicurezza; **prima configurazione guidata** (6 passi, con verifica del Wi-Fi di casa).
- **Prova dei pin**: tocca un pin per mettere un'uscita alta o bassa, farla lampeggiare o leggerla, con avvisi sui rischi. La prova si spegne da sola.
- **Shell** web e seriale con molti comandi (digita `help`).
- **Sicurezza**: password dell'hotspot casuale per ogni scheda, nessuna password di fabbrica, accesso con prova HMAC (la password non viaggia), **HTTPS** con certificato unico, fino a 8 **utenti con ruoli**, blocco per indirizzo IP, **filtro IP**, **controlli della configurazione** con allarmi e registro delle modifiche.
- **Servizi** (spenti di fabbrica): **MQTT** (anche cifrato, mqtts), **rete tra schede** ESP-NOW con messaggi firmati e fino a 3 salti, **Bluetooth** per telefoni e applicazioni (acceso da pagina, shell o app).
- **Watchdog**: riavvia servizi o scheda bloccati, con limite anti-giro.
- **Localizzazione**: paese, canali e potenza della radio secondo le regole del paese, antenna, fuso, formati.
- **Modo aereo** con scelta di come riaccendere la rete, **portale automatico** in modalità hotspot, **sleep** profondo e **registro** con filtro.
- **Ora**: NTP, data e ora a mano, server NTP locale.
- **File**: memoria interna (LittleFS) e microSD (`/media/sd`) con cartelle, carica/scarica/modifica.
- **Driver e programmi**: driver `.vdb` e `.vde`, app `.vab`/`.vae`, script `.vsb`, con Task, avvio automatico e pannello Funzionalità.
- **CPU**: velocità automatica o fissa (80/160/240 MHz), temperatura interna, allarme se troppo calda.
- **LED**: LED RGB WS2812 (stato del sistema, battito legato al carico CPU, colore fisso).
- **Configurazione** in stile OpenWrt (`/vesevos.conf`), scaricabile e ripristinabile.
- **Lingue**: italiano nel firmware; inglese, spagnolo e tedesco come file (`lang/`) da caricare nella guida iniziale ("Aggiungi una lingua") o in Sistema > Localizzazione. Bandiera e cambio anche dalla seriale (tasti numerici). Dalla 1.7.59 l'inglese non e piu dentro il firmware (59 KB in meno).
- **Note legali**, elenco del software usato (SBOM) e manuale nella pagina e nella shell (`legal`, `license`). Manuale: [docs/manuale.md](docs/manuale.md).

## Dove stiamo andando

Queste sono idee e progetti, non promesse: l'ordine può cambiare.

**Prossimi rilasci**
- [ ] **Home a "sala di controllo"**: riquadri con CPU, memoria, disco, temperatura, segnale Wi-Fi e allarmi; un clic porta alla scheda giusta. Grafica curata con icone SVG leggere, tema chiaro, scuro o automatico.
- [ ] **Scheda Rete** unica (Wi-Fi, IP, nome, punto di accesso) e **Task** dinamico e ordinabile.
- [ ] **Pin avanzati**: misure di tensione e frequenza, PWM, correzione dei valori con il tester, animazione dei pin.
- [ ] **Shell web** più comoda (cronologia, completamento, colori).
- [ ] **Aggiornamento del firmware dalla pagina** (OTA).

**Più avanti**
- [ ] **Scheda SD** e **app** protette in una "gabbia" sulla SD.
- [ ] **Catalogo di accessori plug and play**: scegli il sensore dall'elenco e VesevOS ti mostra come collegarlo e installa il necessario.
- [ ] **Aggiornamento da internet** scelto da te (mai automatico di fabbrica), con origine del firmware ben visibile.
- [ ] **Modalità silenzio radio** e **risparmio energetico** per l'uso con pannello solare.
- [ ] Server **SSH**.

## Requisiti

- Scheda **ESP32-S3 SuperMini** (ESP32-S3FH4R2: 4 MB flash, 2 MB PSRAM) **ESP32-C3 SuperMini** (4 MB flash) oppure **ESP32-C6 SuperMini** (4 MB flash).
- **ESP-IDF 5.5** (VesevOS e ESP-IDF puro; si usa 5.5.5), installato in `~/esp/esp-idf`. Python 3 e rete la prima volta (il gestore dei componenti scarica `mdns`, `esp_littlefs` e `esp-nimble-cpp`).
- Componenti nel progetto (cartella `idf/components`): **PsychicHttp** 3.1.2 (MIT, copia modificata) e **aj_json** (ArduinoJson 7.x, MIT).
- Per l'aggiornamento senza cavo: Python 3 ed `esptool` (solo per la prima installazione, vedi la guida).
- Il Bluetooth si puo togliere per risparmiare memoria: `#define VOS_WITH_BLE 0` in `vos_common.h`.

## Compilazione (ESP-IDF 5.5)

Il progetto ESP-IDF sta nella cartella `idf/`, **accanto** al repository (non dentro): `main/` compila i sorgenti di `VesevOS/src`
e `idf/components/` porta PsychicHttp (copia modificata) e aj_json. Il recovery e un secondo progetto, `idf-recovery/`, che compila
i sorgenti di `recovery/VesevOS_Recovery_IDF/`.

```
export PATH=/usr/bin:$PATH
. ~/esp/esp-idf/export.sh
cd idf
VOS_CFG=vesevos idf.py -B <cartella di build> build
```

| Voce | Valore |
|---|---|
| Scheda / chip | ESP32-S3, 4 MB flash, 2 MB PSRAM (QSPI) |
| Partizioni | nvs, otadata, `rec` (recovery, 1 MB, 0x10000), `app0` (VesevOS, 0x110000), `spiffs` (file) |
| Limite del firmware | app0 = **2.424.832 byte** (0x250000): il `.bin` deve stare sotto |
| Configurazione | `idf/sdkconfig.defaults.vesevos` (si sceglie con `VOS_CFG=vesevos`) |

Il file `VesevOS/VesevOS.ino` resta solo con un `#error` e non si usa.

## Installazione

Hai tre strade (la prima e quella piu semplice per una scheda nuova):

1. **Pagina di prima installazione** ([`flash/`](flash/README.md), da abilitare con GitHub Pages): collega la scheda con un browser che ha la porta seriale (Web Serial), scegli "Aggiorna e conserva i dati" (scheda gia usata) oppure "Installazione completa" (scheda nuova; scrive anche i file di VesevOS nello spazio dei file: pagina, manuale, licenze, dati), puoi anche spuntare le singole parti, e premi Scrivi. L'aggiornamento non tocca mai lo spazio dei file. Controlla ogni file prima di scrivere.
2. **File pronti in [`firmware/`](firmware/LEGGIMI.md)** con `esptool` (recovery a `0x10000`, firmware a `0x110000`) o, su una scheda gia con VesevOS, dal menu *Aggiorna tramite recovery* (file dal computer, oppure URL + SHA-256 da `indice.json`). Controlla sempre lo SHA-256.
3. **Compilare tu**: prepara ESP-IDF come sopra, compila VesevOS (cartella `idf/`) e il recovery (cartella `idf-recovery/`, stesso comando) compila con la guida [docs/COMPILARE.md](docs/COMPILARE.md) (passo per passo, una sezione per ogni scheda) e segui la guida [docs/GUIDA-PREPARARE-LA-SCHEDA.md](docs/GUIDA-PREPARARE-LA-SCHEDA.md).

Dopo la prima installazione aggiorni dalla pagina (*Aggiorna tramite recovery*), senza cavo. Fai un backup prima di ogni aggiornamento. Apri il monitor seriale a 115200 per vedere nome e password dell'hotspot.

## Primo accesso

1. Accendi la scheda e **premi il tasto BOOT**: parte l'**installazione guidata**.
2. Collegati alla rete **VesevOS** che la scheda apre per te e apri `http://192.168.4.1` (di solito si apre da sola).
3. Scegli la password del pannello (minimo 6 caratteri) e segui la configurazione guidata (LED arcobaleno).

**Tasto BOOT** (tieni premuto a scheda accesa, poi lascia): meno di 2 s esce dal modo aereo; 2-7 s (LED azzurro) spegne il filtro IP;
8-19 s (LED giallo) azzera le password degli amministratori e riscrive la password Wi-Fi sulla seriale; 20 s o piu (LED rosso) fabbrica.
Non tenerlo premuto all'accensione: la scheda entrerebbe in modo download. Tutto spiegato nel [manuale](docs/manuale.md).

## Colori del LED RGB (modo "Stato")

| Colore | Significato |
|---|---|
| Arancio | Avvio |
| Blu | Modo AP (rete propria) |
| Giallo | Sto collegandomi al Wi-Fi |
| Verde | Collegata al Wi-Fi |
| Rosso lampeggiante | Allarme (temperatura alta) |

## Organizzazione del repository

```
VesevOS/      sorgenti del firmware (src/ per argomento; VesevOS.ino ha solo un #error). Il progetto ESP-IDF e in ../idf
web/          pagina web in HTML (sorgente di vos_page.h, compressa gzip)
firmware/     firmware e recovery gia compilati, con SHA-256 e indice.json (vedi firmware/LEGGIMI.md)
flash/        pagina di installazione dal browser (GitHub Pages), con scelta delle parti da scrivere
store/        pacchetti da scaricare (driver, app, script) con SHA-256 e index.json
aggiorna/     dati per gli aggiornamenti (latest.json)
licenze/      pagina Tecnologie e licenze (dati ricavati dall'SBOM)
recovery/     recovery 0.5.2 ESP-IDF (VesevOS_Recovery_IDF) e script di installazione
docs/         manuale, problemi noti (KNOWN_ISSUES) e guida per chi rilascia (RELEASE_DEVELOPER), in italiano e inglese
assets/       banner e schermate del README
lang/         lingue in file (en, es, de) - GENERATE da tools/lang_src.json; nel firmware c'e solo l'italiano
licenses/     testi delle licenze (GPL, Apache, MIT, BSD) e modello della nota legale
tools/        mkpage.py (pagina), mklang.py (lingue), mklicense.py (testi legali), mkcommon.py (elenco dei paesi),
              stub/ (controllo di tutti i file senza scheda: compila.sh), data/ (sorgente dei dati dei paesi)
NOTICE.txt    note legali: titolarita, licenze, riferimenti normativi
SBOM.spdx.json elenco del software usato (formato SPDX)
SECURITY.md   come segnalare problemi di sicurezza, anni di supporto
CHANGELOG.md  cronologia delle versioni
```

Se modifichi `web/index.html`, rigenera la pagina con:

```
python3 tools/mkpage.py
```

I sorgenti del firmware usano solo caratteri ASCII.

## Lingue

L'italiano e dentro il firmware. Per le altre lingue:

1. Apri la pagina, scheda **Sistema > Localizzazione** (carta Lingue).
2. Scegli il file (per esempio `en.vld` ed `en.vlp` dalla cartella `lang/`, anche insieme) e premi **Carica lingua**.
3. Scegli la lingua dal menu in alto a destra. La scheda la ricorda; da shell: `lang en`.

Ogni lingua occupa circa 17 KB della memoria interna. **Per aggiungere una lingua**: copia una
voce di `tools/lang_src.json`, aggiungi la colonna con il nuovo codice in `langs` e nelle voci,
poi esegui `python3 tools/mklang.py`. Il controllo avvisa se manca qualche testo.

## Contribuire

Le idee, le prove sulla scheda e le correzioni sono benvenute. Anche una traduzione: basta un file in `lang/`.
Per il codice leggi `CONTRIBUTING.md`.

## Licenza

Doppia licenza:

- **GPL v3 o successiva** (file `LICENSE`): gratuita. Chi distribuisce VesevOS modificato, o dentro un
  prodotto, deve pubblicare il proprio codice con la stessa licenza.
- **Licenza commerciale**: per usare VesevOS in prodotti chiusi. Vedi `COMMERCIAL.md`.

Titolarità, licenze delle librerie di terzi e riferimenti normativi: vedi `NOTICE.txt` (anche nella
pagina, scheda Informazioni > Note legali, e nella shell con `license`).

Copyright (C) 2026 Domenico Paolella.
