// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_btn.h
// Click del tasto BOOT: da 1 a 4 click veloci, ognuno con l'azione scelta dalla pagina (Dispositivi > Tasto BOOT).
// Con la shell via Bluetooth i 3 click sono fissi (finestra di abbinamento).
// Le pressioni lunghe (2 s, 8 s, 20 s) restano fisse e stanno nel file principale: servono al recupero.
#pragma once
#include "../core/vos_errbuf.h"
#include "../core/vos_heapbuf.h"
#include <string>
#include "../core/vos_common.h"

// BA_THREAD = ingresso nella rete Thread con il codice di ingresso: si sceglie solo dove c'e (VOS_WITH_THREAD_INGRESSO).
// BA_MODO_THREAD = entra o esce dalla modalita Thread, client o ponte (riavvio): solo dove c'e (VOS_WITH_MODO_THREAD, C6).
// I numeri restano fissi: stanno in /etc/vesevos.conf (btn1..btn4) e nei file di scheda (VOS_BTN_FABBRICA_*).
enum BtnAct : uint8_t { BA_NONE = 0, BA_AIR_OFF = 1, BA_WPS = 2, BA_FIND = 3, BA_THREAD = 4, BA_MODO_THREAD = 5, BA_MAX = 6 };
#define BTN_CLICKS 4            // click gestiti
#define BTN_CLICKS_BLE 3        // click fissi della finestra Bluetooth (con la shell via Bluetooth)
#define BTN_GAP_MS 500          // dopo l'ultimo rilascio, tanto silenzio = il gesto e finito

void   btnClick();              // un click breve (tasto lasciato dopo meno di 2 s)
void   btnLongRelease();        // tasto lasciato dopo 2 s o piu: i click in sospeso si perdono
void   btnTick(bool down);      // dal loop: fa partire il gesto finito
uint8_t btnAction(int clicks);  // azione scelta per 1..4 click
bool   btnSetAction(int clicks, int act, ErrBuf& err);
bool   btnActDisponibile(int act); // l'azione esiste su questa scheda (BA_THREAD solo con l'ingresso Thread)
int    btnWpsClicks();          // con quanti click parte il WPS (0 = nessuno)
const char* btnActName(int act);
// Click LIBERI: un gesto con l'azione "Libero" non fa niente di suo; se un programma (script o app) e in esecuzione e li chiede
// con btn(), i click vanno a lui. Senza programma in esecuzione si perdono (niente click vecchi che arrivano dopo).
void   btnScriptAttach(bool on);       // dal task funzioni VesevOS: un programma prende (o lascia) i click liberi
int    btnScriptPop();                 // il click libero piu vecchio (1..4), 0 = nessuno. Non aspetta.
bool   btnScriptFree(int clicks);      // questo gesto e libero per i programmi?

// Modo prova (dalla pagina, 60 s al massimo): il tasto non fa NIENTE, nemmeno le pressioni lunghe; la pagina mostra cosa e stato capito.
#define BTN_TEST_MS 60000
void   btnTestSet(bool on);
bool   btnTestActive();
void   btnTestLong(uint32_t heldMs);   // tasto lasciato dopo 2 s o piu in modo prova: solo annotato
#define BTN_JSON_MAX 1024
bool   btnJson(HeapBuf& out);          // stato per la pagina (JSON); false = manca la memoria o supera il tetto
std::string btnText();

// Ingresso nella rete Thread (azione BA_THREAD): la politica sta in core/vos_thread; il collegamento lo fa src/vos_wire.cpp
// (regola di adiacenza). avvia: false = rifiutato (modo aereo, nessun codice...), err dice perche. Senza collegamento: rifiutato.
typedef bool (*BtnIngressoAvvia)(const char* chi, char* err, size_t cap);
void   btnIngressoCollega(BtnIngressoAvvia avvia);

// Modalita Thread (azione BA_MODO_THREAD): in modalita Thread torna al modo normale, altrimenti entra (riavvio). La politica sta in
// core/vos_thread_modo.cpp; il collegamento lo fa src/vos_wire.cpp. false = rifiutato (per esempio parametri non salvati), err dice perche.
typedef bool (*BtnModoCambia)(const char* chi, char* err, size_t cap);
void   btnModoCollega(BtnModoCambia cambia);
