# Cronologia per ogni cosa che produciamo

Ogni cosa consegnata ha il suo file, con la sua versione. Le versioni non si seguono tra loro.

| Cosa | File | Versione attuale | Fonte della versione |
|---|---|---|---|
| Firmware | [../CHANGELOG.md](../CHANGELOG.md) | 1.8.30k (sorgente) | `VOS_VERSION` in `VesevOS/src/core/vos_common.h` |
| Recovery | [recovery.md](recovery.md) | 0.5.4f | intestazione del file recovery |
| Risorse (pagina, manuale, lingue, licenze) | [risorse.md](risorse.md) | vedi tabella | `tools/data/versioni_risorse.txt` |
| Driver | [driver.md](driver.md) | da registrare | `store/driver.json` |
| Script | [script.md](script.md) | da registrare | `store/` |
| App | [app.md](app.md) | da registrare | `store/app.json` |
| Sito | [sito.md](sito.md) | da registrare | `sito-github/` |
| Store | [store.md](store.md) | da registrare | `store/` |

Regola: a ogni compilazione o rilascio si aggiunge una voce nel file della cosa cambiata, presa dal registro `docs/progetto/COSE-DA-FARE.md`.
