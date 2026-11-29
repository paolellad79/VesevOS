# Cronologia delle risorse

Le risorse hanno una versione propria per ogni file, intera, che sale di 1 solo quando cambia il contenuto (regola del 16/11/2026). Non seguono la versione del firmware.

## Versioni attuali

| File | Versione | Firmware minimo |
|---|---|---|
| pagina (`html.vrs`) | 10 | 1.8.30 |
| radio (`radio.txt`) | 2 | 1.8.30 |
| manuale (`manuale.txt`) | 4 | 1.8.30 |
| comuni (`comuni.vgz`) | 1 | 1.8.30 |
| licenza Apache 2 | 1 | 1.8.30 |
| licenza BSD 3 | 1 | 1.8.30 |
| licenza MIT | 1 | 1.8.30 |

Fonte: `tools/data/versioni_risorse.txt`.

## Modifiche per versione

- Il registro `COSE-DA-FARE.md` non riporta per ogni file la storia delle versioni. Da qui in avanti, ogni alzata di versione va scritta in questo file con la data e la modifica.

## 27/11/2026 - Pagina 8, 9, 10 e manuale 4 (non pubblicati)

- Pagina 8: standard Wi-Fi negoziato, controlli "info" delle app.
- Pagina 9: controllo "radar" delle app con fasce colorate (grafica approvata).
- Pagina 10: logo centrato sulla colonna azzurra, righe "info" leggibili (classe propria `.apinfo`), limitatore delle app avviate insieme.
- Manuale 4: voci del tasto (`@tasto`, `@tasto-lungo`) e voce `@app` (piu app insieme, `app limit`).
- File: `consegna/risorse/html-10.vrs` (165.964 byte), `consegna/risorse/manuale-4.txt` (6.714 byte). Firmware minimo invariato.
- Righe cambiate nei sorgenti della pagina: vedi la tabella in `CHANGELOG.md`, versione 1.8.34 (`web/src/`).
