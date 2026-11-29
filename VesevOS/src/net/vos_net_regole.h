// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_net_regole.h
// Regole del task di rete su Wi-Fi di casa, hotspot e radio spenta (rfkill, 28/11/2026). Funzioni pure, senza stato: le usa
// vos_net.cpp e le prova il computer (build/tests). Nessun include: solo valori semplici.
#pragma once

// Wi-Fi di casa usabile: accesa, con una rete scritta e non bloccata con rfkill.
inline bool regolaWifiCasa(bool staAcceso, bool haRete, bool bloccato) { return staAcceso && haRete && !bloccato; }

// L'hotspot parte se il servizio e acceso, oppure se non c'e nessuna Wi-Fi di casa usabile (la scheda resta raggiungibile).
// Bloccato con rfkill non parte mai, nemmeno di soccorso.
inline bool regolaHotspot(bool apAcceso, bool casaOk, bool bloccato) { return !bloccato && (apAcceso || !casaOk); }

// Radio Wi-Fi spenta del tutto: modalita Thread client, oppure ne Wi-Fi di casa ne hotspot possono partire.
inline bool regolaWifiSpento(bool threadClient, bool casaOk, bool hotspotOk) { return threadClient || (!casaOk && !hotspotOk); }
