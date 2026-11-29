# Cronologia delle app

Le versioni delle app stanno in `store/app.json`.

## Stato al 25/11/2026
- `store/app.json` non ha ancora nessuna app (`voci` vuoto). Nessuna versione da registrare.

## 27/11/2026 - App Thread (consegna/app/, non ancora nello store)

- `thread-router`: crea la rete Thread con il nome scelto, la scheda fa da capo; finestra di ingresso regolabile.
- `thread-client`: la scheda entra in una rete Thread come dispositivo, con il codice di ingresso.
- `thread-mappa`: radar della rete Thread (anelli = segnale, raggi = collegamenti, numero = salti).
- `thread-nat`: ponte tra la rete Thread e il Wi-Fi con NAT64 (solo schede con Wi-Fi e Thread).
- Icone nuove (esagono a maglia), comandi da terminale con `app set <nome> ...` e `app out`.

| File | Versione | Stato | Righe | Dimensione |
|---|---|---|---|---|
| `thread-router.vab` | 1 | nuovo | 161 | 4186 byte |
| `thread-client.vab` | 1 | nuovo | 139 | 3513 byte |
| `thread-mappa.vab` | 1 | nuovo | 71 | 1865 byte |
| `thread-nat.vab` | 1 | nuovo | 155 | 4430 byte |

## 28/11/2026 - thread-mappa versione 2: reti Thread vicine (firmware 1.8.37, C6 e H2)

- Tasto nuovo "Cerca reti vicine" e riga "Reti vicine": cerca le ALTRE reti Thread intorno (la propria non risponde) con la funzione nuova `thread_cerca_reti()`. Il risultato arriva dopo circa 5 secondi: l'app riprova da sola ogni secondo (on_tick) finche la ricerca non finisce. La riga dice il riassunto ("3 reti, 1 aperte (app out)"); l'elenco completo (nome, canale, PAN, rssi, lqi, ingresso aperto o chiuso) va nell'uscita dell'app.
- Dal terminale: `app set thread-mappa cerca 1`, poi `app out` dopo qualche secondo. Sulle schede senza app (H2) la stessa ricerca si fa con `vsh print(thread_cerca_reti())` (vedi CHANGELOG 1.8.37).
- Serve il firmware 1.8.37: con uno piu vecchio (senza `thread_cerca_reti`) l'app non parte (un nome di funzione mancante e un errore di sintassi).
- Funzioni nuove `riga_rete`, `mostra_reti`, `cerca`; `on_set` e `on_tick` cambiate; variabile `cercando`. 6 controlli (tetto 12), etichette entro 24 caratteri.

| File | Versione | Stato | Righe | Dimensione |
|---|---|---|---|---|
| `thread-mappa.vab` | 2 | modificato (+50 righe, -2) | 119 | 3364 byte |

## 27/11/2026 - thread-nat versione 2: configuratore della modalita Thread ponte (firmware 1.8.36, solo C6)

- Nella stessa app (stesso nome e stessa icona) ci sono ora i parametri della MODALITA PONTE: nome della rete, codice di ingresso (segreto: non si mostra e non si rilegge; vuoto = resta quello salvato) e ponte verso internet (NAT64). La scheda entra sempre come dispositivo: il ruolo non si sceglie.
- Primo OK = salva i parametri; secondo OK (senza cambi in mezzo) = la scheda si riavvia in modalita ponte, con Thread acceso e senza pagina web. Per tornare al modo normale: 2 click sul tasto BOOT o `vesevos-thread off`.
- Il controllo del ponte della versione 1 resta com'era. Sulla H2 la parte nuova dice "non presente su questa scheda".
- Usa le funzioni nuove `thread_modo()`, `thread_modo_imposta(rete, codice, ponte)`, `thread_modo_entra()` (firmware 1.8.36): con un firmware piu vecchio l'app non parte.
- `thread-client.vab` invariata.

| File | Versione | Stato | Righe | Dimensione |
|---|---|---|---|---|
| `thread-nat.vab` | 2 | modificato (+77 righe; funzioni nuove `leggi_modo`, `ok`; `on_set` cambiata) | 232 | 6930 byte |

## 27/11/2026 - thread-client versione 2 (configuratore della modalita client) e thread-nat sempre in modalita ponte (firmware 1.8.36, solo C6)

- `thread-client` versione 2: oltre ai controlli della versione 1 (Thread acceso, codice dei 4 click) c'e il configuratore della MODALITA CLIENT: nome della rete e codice di ingresso (lo stesso campo "Codice di ingresso"; vuoto = resta quello salvato). Primo OK = salva (senza ponte); secondo OK = la scheda si riavvia in modalita client: solo dispositivo della rete, senza ponte e senza pagina web. Riga nuova "Modalita della scheda" (normale, client, ponte). Sulla H2 la parte nuova dice "non presente su questa scheda". Funzioni nuove `leggi_modo`, `ok`; `on_set` cambiata.
- `thread-nat` (resta versione 2, non ancora distribuita): tolto l'interruttore "verso internet (NAT64)": l'app salva sempre la MODALITA PONTE (ponte NAT64 acceso); per la scheda senza ponte c'e thread-client. La riga "Modalita della scheda" dice normale, client o ponte. `leggi_modo`, `ok`, `on_set` cambiate.
- Dal terminale: `vesevos-thread set client|ponte <codice|-> <rete>` e `vesevos-thread on`.
- `thread-router.vab` invariata: sulla C6 (finestra e rete nuova spente nel firmware) mostra "non presente su questa scheda" nella riga Esito.

| File | Versione | Stato | Righe | Dimensione |
|---|---|---|---|---|
| `thread-client.vab` | 2 | modificato (+69 righe) | 208 | 5833 byte |
| `thread-nat.vab` | 2 | modificato (-3 righe rispetto alla prima versione 2) | 229 | 6915 byte |

## 27/11/2026 - Correzione di thread-client e thread-nat versione 2 (prima del caricamento)
- La scheda rifiutava thread-nat: "Riga 22: Testo non valido (1-24 caratteri)". Etichette accorciate: "Nome della rete Thread" e "Codice di ingresso" (erano 31-34 caratteri).
- Le due app avevano piu dei 12 controlli ammessi (APP_CTL_MAX): thread-client 14 -> 12 (tolti "Indirizzo 2" e "Come entrare"), thread-nat 13 -> 12 (tolto "Indirizzo 2"), con le righe di codice che li riempivano.
- Prove nell'interprete vero: thread-nat C6 29 ok, H2 8 ok; thread-client ok.

## 27/11/2026 - thread-client e thread-nat versione 2: due pulsanti espliciti (richiesta dell'utente)
- Al posto del doppio "OK": pulsante "1 - Salva parametri" (esito "Parametri salvati: ora premi 2") e pulsante "2 - Riavvia in Thread" (se mancano i parametri: "Prima premi 1: salva i parametri").
- La riga di aiuto lascia il posto al secondo pulsante (12 controlli). Sulle schede senza modalita Thread la riga "Modalita della scheda" dice "non presente su questa scheda" e la riga Esito resta libera.
- File: consegna/app/thread-client.vab (funzioni salva_modo, riavvia_modo, on_set; tolta ok), consegna/app/thread-nat.vab (stesse funzioni). Solo app: firmware invariato.
- Prove nell'interprete vero: thread-nat C6 28 ok, H2 8 ok; thread-client C6 ok, H2 ok.
