// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_thread_int.h
// STRATO 1 (Driver): parte INTERNA del driver Thread, solo per i suoi file (vos_drv_thread.cpp, vos_drv_thread_ingresso.cpp).
// Nessun altro la include: il contratto pubblico resta vos_drv_thread.h.
#pragma once
#include "../boards/vos_packages.h"   // VOS_WITH_THREAD (senza includere vos_drv_thread.h: niente ciclo tra i due)

#if VOS_WITH_THREAD
#include <openthread/instance.h>

otInstance* drvThreadPrendi();   // pila avviata e blocco di OpenThread preso (al massimo THREAD_BLOCCO_MS); nullptr = no
void        drvThreadLascia();   // rilascia il blocco preso con drvThreadPrendi
#endif
