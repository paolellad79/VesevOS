<p align="center">
  <img src="assets/banner.en.svg" alt="VesevOS - one platform, a thousand boards, each with its own identity" width="100%">
</p>

<p align="center">
  <img alt="License" src="https://img.shields.io/badge/license-GPL%20v3%20%2B%20commercial-3fa7ff">
  <img alt="Board" src="https://img.shields.io/badge/board-ESP32--S3%20%C2%B7%20ESP32--C3%20%C2%B7%20ESP32--C6-37e0b0">
  <img alt="ESP-IDF" src="https://img.shields.io/badge/ESP--IDF-5.5-e7352c">
  <img alt="Status" src="https://img.shields.io/badge/status-in%20development-orange">
  <img alt="Languages" src="https://img.shields.io/badge/languages-it%20%C2%B7%20en%20%C2%B7%20es%20%C2%B7%20de-blueviolet">
</p>

<p align="center"><a href="README.md">Italiano</a> · <a href="README.en.md"><b>English</b></a></p>

<p align="center"><b>Turn a few-euro board into a small control centre: easy to use, secure by default, alive even where there is no internet. For ESP32-S3, ESP32-C3 and ESP32-C6.</b></p>

---

## In a nutshell

Plug in the board, open a page in your browser, and you already have a small operating system:
Wi-Fi, clock, files, LEDs, pins, a shell and much more, all protected by a password you choose.
**No cloud, no account, no subscription.** The web page and the languages live inside the board.

<p align="center">
  <img src="assets/screenshot-home.en.png" alt="The Home: status rings, board identity card and resources" width="48%">
  <img src="assets/screenshot-auto.en.png" alt="Automations: When, If, Then rules" width="48%">
  <img src="assets/screenshot-avvio.en.png" alt="Startup order of the services and the bottom terminal panel" width="48%">
  <img src="assets/screenshot-telefono.en.png" alt="The page on a phone, with the icon bar at the bottom" width="24%">
</p>
<p align="center"><sub>Screenshots of the control page (with sample data): Home in dark theme, Automations, startup order with the bottom terminal panel, and the phone layout.</sub></p>

**New Home graphics (1.8.30k)**

<p align="center">
  <img src="assets/nuova-home-desktop-chiaro.png" alt="New Home, light theme" width="48%">
  <img src="assets/nuova-home-desktop-scuro.png" alt="New Home, dark theme" width="48%">
  <img src="assets/nuova-home-telefono-chiaro.png" alt="New Home on the phone, light theme" width="24%">
  <img src="assets/nuova-home-telefono-scuro.png" alt="New Home on the phone, dark theme" width="24%">
</p>


**More approved graphics (1.8.30k)**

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


> **Status:** version 1.8.38, for ESP32-S3, ESP32-C3 and ESP32-C6 (the H2 is under test). The project grows in stages: see "Where we are going".

## Why "VesevOS"?

**Vesevo** (Latin *Vesevus*) is the ancient name of **Mount Vesuvius**, the volcano that has always watched over the Bay of Naples.
We liked it because it tells the idea well: an always-lit energy, small but reliable, that stays in place
even when everything around falls silent. Hence the volcano in the banner.

## Mission

> **To make it simple and safe to turn an ESP32 board into a useful device, even for people just starting out.**

Beginners in electronics often hit a wall: libraries to choose, settings to write, security to invent.
VesevOS removes the wall. It gives you a ready-made, well-built foundation, explained in plain words,
on which to build what you need.

## Vision

> **A common platform for a thousand boards, where each one has its own identity and its own function, chosen by the user.**

Today VesevOS is the **standard base**: the same core for every board. Tomorrow each board will have its own
role (weather station, sensor node, repeater, communication point...) with a guided path to choose the function,
connect "plug and play" accessories and put it to work. We are thinking of boards that work
**even where the network does not reach**: in the countryside on a solar panel, in an emergency,
in radio silence when needed, or communicating in alternative ways.

## Philosophy

| | Principle | What it means |
|---|---|---|
| 🧭 | **Simple first** | Plain words, guided paths, nothing you are forced to understand. Dig deeper if you want to. |
| 🔐 | **Secure by default** | The password protects the page, the shell and the API. Anything risky asks for confirmation. |
| 📴 | **Works without internet** | No cloud dependency. Page, languages and licenses are inside the board. |
| 🔍 | **Open and transparent** | Readable code, no hidden tracking. If statistics are ever needed, they will be **only with your consent**. |
| 🧩 | **Modular** | Only what you need is switched on: every service has its own switch and uses power only when active. |
| 🌍 | **For everyone** | Italian, English, Spanish and German, and a new language is just one file. |
| 🔋 | **Reliable and frugal** | Built to survive blackouts and to use little power, even on battery. |

## What's new in 1.8.30k

- **Three boards, one system**: VesevOS now also runs on the **ESP32-C3**, besides the ESP32-S3 and the ESP32-C6.
- **Deep sleep**: `standby profondo tempo <seconds>`. On power-up the board starts from zero, like a scheduled power-on.
- **Internal graphics rewritten**, with a new look.
- **Resource files carry their version and dependencies**, new `.vgz` format and an internal SHA-256 fingerprint.
- **Home page** with the cornet above the VesevOS name.
- **Build guide for every board**, step by step (in Italian): [docs/COMPILARE.md](docs/COMPILARE.md).

## What's new in 1.8.24c

- **Two boards, one system**: VesevOS now runs on the **ESP32-S3** and on the **ESP32-C6** (Wi-Fi 6 and Bluetooth 5). Same page, same features, same way of working: pick your board and VesevOS does the rest.
- **Lighter and faster**: the page, the manual, the languages, the licences, the municipalities data and the radio table are now **their own files on the board** (`/usr/share/vesevos/`), each one checked with SHA-256. The firmware is leaner and leaves more room for your ideas.
- **Load from file, everywhere**: every section has a button to load firmware, recovery, packages and resource files from your computer. One gesture, always the same.
- **Help at your fingertips**: the Help tab gives you the essentials in a few lines; the detailed, complete guide is on the project's GitHub site.
- **Your board talks with its LED**: a small flash code tells you what is going on, even without a screen or a computer. On the single-colour LED the heartbeat fades all the way to off, so you can spot it at a glance.
- **First activation in a moment**: at the first power-up **press the BOOT button and the guided installation starts**. Step by step you choose language, password and network.

## What's new in 1.8.16

- **One way to install drivers**: `.vdb` (VesevOS functions) or `.vde` (ELF), from the Drivers page or with `vesevos-driver list|info|install|pins|remove`. Pins are suggested and you can change them.
- **Programs**: `.vsb` scripts, `.vab` apps and `.vae` ELF apps live in the Scripts and Apps pages; running programs show up in **Tasks** with stop and restart, and have **auto start** in the Start-up panel.
- **Features** (System): one switch per group of primitives (log, sd, dev, gpio, i2c, spi, time, files, ble) to decide what programs may use.
- **microSD**: mounts by itself, is browsed in `/media/sd` with `cd`, `ls`, `cat`, `cp`, `mv`, `rm`, `mkdir`, and is formatted as FAT32 from the panel or with `vesevos-drive_manager format` (without blocking the shell). Programs can also start from the card.
- **App data**: apps that save data choose between flash (`/var/lib/<name>/`) and microSD (`/media/sd/app/<name>/`).
- **Pin page**: board diagram, front and back, with peripheral blocks, the possible functions of each pin, and the `lspin` shell command.
- **ELF built in**: ELF modules load without warnings, with the same primitives as VesevOS function programs.
- **Install page** in [`flash/`](flash/README.md) with a choice of the parts to write: you can **keep** the settings, restart counter and uptime, or do the full installation.
- **Site and packages**: start page, a list of drivers, apps and scripts with SHA-256, and a Technologies and licenses page (folders `store/`, `aggiorna/`, `licenze/`).

## Earlier news (1.8.0b)

- **Shell with classic commands**: `pwd`, `cd`, `ls`, prompt `user@hostname:folder$`, Tab, `man`, `whoami`, `id`, `df`, `uname`, `ping`, `gzip`/`unzip`/`tar`/`zip`, `cpu` and the `vesevos-*` commands (cpuinfo, services, bugreport, config, network, led_control, cleaner, drive_manager, backup, update).
- **Serial login** with user, password and MFA code; roles for each subcommand; the password stays out of the history; suspend and power off with confirmation, `/api/sleep` for Admin only.
- **LED triggers** (flash, wifi, cpu) and colors of your choice. On the LED/QR page the Admin is now recognized (1.8.0b fix).
- **Minimal HTTP server** for the redirect to HTTPS (less RAM), fix for the panic after changing the host name, wider and editable watchdogs, CPU governor (ondemand/conservative/schedutil).
- **Recovery 0.5.1**: the one-time token also works for a normal boot, new page, clearer access messages.
- **[`firmware/`](firmware/LEGGIMI.md) folder**: ready-made firmware and recovery files (1.8.30k for S3, C3 and C6, Recovery 0.5.4f, 0.5.3, 0.5.2 and 0.5.1, and earlier versions) with SHA-256 and an `indice.json` list (the folder guide is in Italian).
- **First-install page** in [`flash/`](flash/README.md): writes the board from the browser (Web Serial), checking every file before writing.
- Built only with ESP-IDF 5.5, no Arduino.
- **Updates with no cable and no SD card** (since 1.7.45): from the user menu choose *Update via recovery*; the recovery checks the file is really a VesevOS firmware (header, marker, size, SHA-256) before activating it.
- About origin checks: SHA-256 tells you the file is not corrupted, NOT who made it. There is no digital signature (for now): see [SECURITY.md](SECURITY.md).

## What it does today

- **Network**: AP mode (the board creates its own Wi-Fi network) and client mode, automatic or fixed IP, network scan, configurable host name and domain (`name.local` with mDNS).
- **Web page** with categories Home, Network, Services, Peripherals, System, Security; **guided first setup** (6 steps, with home Wi-Fi check).
- **Pin tests**: tap a pin to set an output high or low, make it blink or read it, with warnings about the risks. The test switches off by itself.
- **Shell**, on the web and on the serial port, with many commands (type `help`).
- **Security**: random hotspot password for every board, no factory panel password, HMAC sign-in (the password never travels), **HTTPS** with a unique certificate, up to 8 **users with roles**, per-IP lock-out, **IP filter**, **configuration checks** with alarms and change log.
- **Services** (off by default): **MQTT** (also encrypted, mqtts), **board network** over ESP-NOW with signed messages and up to 3 hops, **Bluetooth** for phones and apps (turned on by the page, the shell or an app).
- **Watchdog**: restarts hung services or the board, with an anti-loop limit.
- **Localization**: country, radio channels and power following the country's rules, antenna, time zone, formats.
- **Time**: NTP, manual date and time, local NTP server.
- **Files**: internal memory (LittleFS) with folders, upload/download/edit.
- **CPU**: automatic or fixed speed (80/160/240 MHz), internal temperature, alarm when too hot.
- **LED**: WS2812 RGB LED (system status, heartbeat tied to CPU load, fixed color).
- **Configuration** in OpenWrt style (`/vesevos.conf`), downloadable and restorable.
- **Languages**: Italian inside the firmware; English, Spanish and German as files (`lang/`) to upload in the first-run wizard ("Add a language") or in System > Localization. Flags, and switching from the serial too (number keys). Since 1.7.59 English is no longer inside the firmware (59 KB less).
- **Legal notes**, software list (SBOM) and manual in the page and in the shell (`legal`, `license`). Manual: [docs/manual.en.md](docs/manual.en.md).

## Where we are going

These are ideas and plans, not promises: the order may change.

**Next releases**
- [ ] **"Control room" home page**: tiles for CPU, memory, disk, temperature, Wi-Fi signal and alarms; one click opens the right tab. Polished graphics with light SVG icons, light, dark or automatic theme.
- [ ] A single **Network** tab (Wi-Fi, IP, name, access point) and a dynamic, sortable **Tasks** tab.
- [ ] A simple **firewall**: blocking of repeated failed logins, rules for addresses, limits on connections.
- [ ] **Advanced pins**: voltage and frequency measurements, PWM, correction of values with a multimeter, animated pins.
- [ ] A more comfortable **web shell** (history, completion, colors).
- [ ] **Firmware update from the page** (OTA).

**Further ahead**
- [ ] **Guided first-time setup** (language, password, country, Wi-Fi, time).
- [ ] **SD card** and **apps** confined to a "cage" on the SD card.
- [ ] **Plug-and-play accessory catalog**: pick the sensor from a list and VesevOS shows how to wire it and installs what is needed.
- [ ] **Update from the internet** of your choice (never automatic by default), with the firmware origin clearly shown.
- [ ] **Radio silence mode** and **power saving** for solar-powered use.
- [ ] **SSH** server.

## Requirements

- An **ESP32-S3 SuperMini** board (ESP32-S3FH4R2: 4 MB flash, 2 MB PSRAM) an **ESP32-C3 SuperMini** (4 MB flash) or an **ESP32-C6 SuperMini** (4 MB flash).
- **ESP-IDF 5.5** (VesevOS is pure ESP-IDF; 5.5.5 is used), installed in `~/esp/esp-idf`. Python 3 and a network connection the first time (the component manager downloads `mdns`, `esp_littlefs` and `esp-nimble-cpp`).
- Components in the project (`idf/components` folder): **PsychicHttp** 3.1.2 (MIT, modified copy) and **aj_json** (ArduinoJson 7.x, MIT).
- For cable-free updates: Python 3 and `esptool` (only for the first install, see the guide).
- Bluetooth can be left out to save memory: `#define VOS_WITH_BLE 0` in `vos_common.h`.

## Building (ESP-IDF 5.5)

The ESP-IDF project lives in the `idf/` folder, **next to** the repository (not inside it): `main/` builds the sources in `VesevOS/src`
and `idf/components/` carries PsychicHttp (modified copy) and aj_json. The recovery is a second project, `idf-recovery/`, which builds
the sources in `recovery/VesevOS_Recovery_IDF/`.

```
export PATH=/usr/bin:$PATH
. ~/esp/esp-idf/export.sh
cd idf
VOS_CFG=vesevos idf.py -B <build folder> build
```

| Item | Value |
|---|---|
| Board / chip | ESP32-S3, 4 MB flash, 2 MB PSRAM (QSPI) |
| Partitions | nvs, otadata, `rec` (recovery, 1 MB, 0x10000), `app0` (VesevOS, 0x110000), `spiffs` (files) |
| Firmware size limit | app0 = **2,424,832 bytes** (0x250000): the `.bin` must stay below it |
| Configuration | `idf/sdkconfig.defaults.vesevos` (selected with `VOS_CFG=vesevos`) |

`VesevOS/VesevOS.ino` only holds an `#error` and is not used.

## Installation

There are three ways (the first is the easiest for a new board):

1. **First-install page** ([`flash/`](flash/README.md), enabled with GitHub Pages): connect the board with a browser that has the serial port (Web Serial), choose "Update and keep data" (board already used) or "Full installation" (new board; it also writes the VesevOS files into the file space: page, manual, licenses, data), you can also tick the single parts, and press Write. An update never touches the file space. It checks every file before writing.
2. **Ready-made files in [`firmware/`](firmware/LEGGIMI.md)** with `esptool` (recovery at `0x10000`, firmware at `0x110000`) or, on a board that already runs VesevOS, from the *Update via recovery* menu (file from your computer, or URL + SHA-256 from `indice.json`). Always check the SHA-256.
3. **Build it yourself**: set up ESP-IDF as above, build VesevOS (`idf/` folder) and the recovery (`idf-recovery/` folder, same command) and follow the guide [docs/PREPARE-THE-BOARD.md](docs/PREPARE-THE-BOARD.md).

After the first install you update from the page (*Update via recovery*), with no cable. Back up before every update. Open the serial monitor at 115200 to see the hotspot name and password.

## First access

1. Power up the board and **press the BOOT button**: the **guided installation** starts.
2. Join the **VesevOS** network the board opens for you and open `http://192.168.4.1` (it usually opens by itself).
3. Choose the panel password (at least 6 characters) and follow the guided setup (rainbow LED).

**BOOT button** (hold while running, then release): under 2 s leaves airplane mode; 2-7 s (light blue LED) turns off the IP filter;
8-19 s (yellow LED) clears the administrators' passwords and prints the Wi-Fi password on the serial; 20 s or more (red LED) factory reset.
Do not hold it at power-up: the board would enter download mode. Everything is explained in the [manual](docs/manual.en.md).

## RGB LED colors ("Status" mode)

| Color | Meaning |
|---|---|
| Orange | Starting up |
| Blue | AP mode (own network) |
| Yellow | Connecting to Wi-Fi |
| Green | Connected to Wi-Fi |
| Flashing red | Alarm (high temperature) |

## Repository layout

```
VesevOS/      firmware sources (src/ by topic; VesevOS.ino only holds an #error). The ESP-IDF project is in ../idf
web/          web page in HTML (source of vos_page.h, gzip-compressed)
firmware/     ready-made firmware and recovery files, with SHA-256 and indice.json (see firmware/LEGGIMI.md)
flash/        install page for the browser (GitHub Pages), with a choice of the parts to write
store/        packages to download (drivers, apps, scripts) with SHA-256 and index.json
aggiorna/     data for updates (latest.json)
licenze/      Technologies and licenses page (data taken from the SBOM)
recovery/     recovery 0.5.2 on ESP-IDF (VesevOS_Recovery_IDF) and install scripts
docs/         manual, known issues (KNOWN_ISSUES) and release guide (RELEASE_DEVELOPER), in Italian and English
assets/       README banner and screenshots
lang/         language files (en, es, de) - GENERATED from tools/lang_src.json; only Italian is inside the firmware
licenses/     license texts (GPL, Apache, MIT, BSD) and legal notice template
tools/        mkpage.py (page), mklang.py (languages), mklicense.py (legal texts), mkcommon.py (country list),
              stub/ (check every file without a board: compila.sh), data/ (country data source)
NOTICE.txt    legal notes: ownership, licenses, regulatory references
SBOM.spdx.json list of the software used (SPDX format)
SECURITY.md   how to report security problems, years of support
CHANGELOG.md  version history (in Italian)
```

If you edit `web/index.html`, regenerate the page with:

```
python3 tools/mkpage.py
```

The firmware sources use only ASCII characters.

## Languages

Italian is inside the firmware. For the other languages:

1. Open the page, tab **System > Localization** (Languages card).
2. Choose the file (for example `en.vld` and `en.vlp` from the `lang/` folder, also together) and press **Upload language**.
3. Pick the language from the menu at the top right. The board remembers it; from the shell: `lang en`.

Each language takes about 17 KB of internal memory. **To add a language**: copy an entry of
`tools/lang_src.json`, add a column with the new code under `langs` and in the entries, then run
`python3 tools/mklang.py`. The check warns you if any text is missing.

## Contributing

Ideas, tests on real boards and fixes are welcome. A translation too: it is just one file in `lang/`.
For code, read `CONTRIBUTING.md`.

## License

Dual license:

- **GPL v3 or later** (file `LICENSE`): free. Anyone who distributes a modified VesevOS, or one inside a
  product, must publish their code under the same license.
- **Commercial license**: for using VesevOS in closed products. See `COMMERCIAL.md`.

Ownership, third-party library licenses and regulatory references: see `NOTICE.txt` (also on the
page, Information > Legal notes tab, and in the shell with `license`).

Copyright (C) 2026 Domenico Paolella.
