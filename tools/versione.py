#!/usr/bin/env python3
# versione.py - un solo punto di verita per la versione: VOS_VERSION in core/vos_common.h.
#
#   python3 tools/versione.py              mostra la versione e controlla i punti marcati
#   python3 tools/versione.py --aggiorna   riscrive i punti marcati alla versione attuale
#
# Un punto e una riga che contiene il marcatore <!-- versione -->. Nella riga viene
# cambiato solo il PRIMO numero di versione (es. 1.8.30k). Le righe di storia
# (novita, elenchi di file gia pubblicati) non si marcano e non si toccano.
# Esce con 1 se qualche punto non e allineato (controllo) o se manca VOS_VERSION.

import os
import re
import subprocess
import sys

MARCATORE = '<!-- versione -->'
REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
HEADER = os.path.join(REPO, 'VesevOS', 'src', 'core', 'vos_common.h')
VERSIONE_RE = re.compile(r'\b\d+\.\d+\.\d+[a-z]?\b')


def file_da_controllare():
    # I CLAUDE.md stanno fuori da git: si trovano dalla cartella del repo principale
    # (anche quando lo script gira in un worktree).
    comune = subprocess.run(['git', '-C', REPO, 'rev-parse', '--git-common-dir'],
                            capture_output=True, text=True, check=True).stdout.strip()
    principale = os.path.dirname(os.path.abspath(os.path.join(REPO, comune)))
    spazio = os.path.dirname(principale)
    return [
        os.path.join(REPO, 'README.md'),
        os.path.join(REPO, 'README.en.md'),
        os.path.join(REPO, 'flash', 'README.md'),
        os.path.join(principale, 'CLAUDE.md'),
        os.path.join(spazio, 'CLAUDE.md'),
    ]


def versione_firmware():
    with open(HEADER, encoding='ascii') as f:
        testo = f.read()
    m = re.search(r'#define\s+VOS_VERSION\s+"([^"]+)"', testo)
    if not m:
        sys.exit('VOS_VERSION non trovata in %s' % HEADER)
    return m.group(1)


def righe_marcate(percorso):
    # Ritorna (indice, riga) delle righe con il marcatore.
    with open(percorso, encoding='utf-8') as f:
        righe = f.readlines()
    return righe, [i for i, r in enumerate(righe) if MARCATORE in r]


def punti(versione, aggiorna):
    # Ritorna la lista di (file, numero riga, versione trovata) fuori allineamento.
    problemi = []
    for percorso in file_da_controllare():
        nome = os.path.relpath(percorso, REPO)
        if not os.path.isfile(percorso):
            continue
        righe, idx = righe_marcate(percorso)
        if not idx:
            problemi.append((nome, 0, 'nessun punto marcato'))
            continue
        cambiato = False
        for i in idx:
            m = VERSIONE_RE.search(righe[i])
            if not m:
                problemi.append((nome, i + 1, 'nessuna versione nella riga'))
                continue
            if m.group(0) == versione:
                continue
            if aggiorna:
                righe[i] = righe[i][:m.start()] + versione + righe[i][m.end():]
                cambiato = True
            else:
                problemi.append((nome, i + 1, m.group(0)))
        if cambiato:
            with open(percorso, 'w', encoding='utf-8') as f:
                f.writelines(righe)
    return problemi


def main():
    aggiorna = '--aggiorna' in sys.argv[1:]
    versione = versione_firmware()
    print('VOS_VERSION = %s' % versione)
    problemi = punti(versione, aggiorna)
    if aggiorna:
        rimasti = punti(versione, False)
        if rimasti:
            for nome, riga, cosa in rimasti:
                print('NON AGGIORNATO: %s riga %d (%s)' % (nome, riga, cosa))
            sys.exit(1)
        print('aggiornato: punti marcati alla %s' % versione)
        return
    if problemi:
        for nome, riga, cosa in problemi:
            print('FUORI: %s riga %d (%s)' % (nome, riga, cosa))
        print('Usa: python3 tools/versione.py --aggiorna')
        sys.exit(1)
    print('ok: tutti i punti marcati sono alla %s' % versione)


if __name__ == '__main__':
    main()
