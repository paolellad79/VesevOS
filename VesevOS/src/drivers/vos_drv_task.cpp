// SPDX-License-Identifier: GPL-3.0-or-later (licenza commerciale alternativa: vedi COMMERCIAL.md)
// Copyright (C) 2026 Domenico Paolella
// VesevOS - vos_drv_task.cpp
// STRATO 1 (driver): il task riservato (vedi vos_drv_task.h). xTaskCreateStaticPinnedToCore: freertos/idf_additions.h di ESP-IDF 5.5.5;
// stack in byte (StackType_t = uint8_t, portmacro.h). Stack e descrittore stanno nella RAM interna: lo stack di un task non va in PSRAM.
#include "vos_drv_task.h"
#include <esp_heap_caps.h>

static TaskHandle_t  g_task = nullptr;
static void (*volatile g_lavoro)(void*) = nullptr;
static void* volatile g_arg = nullptr;
static volatile bool g_occupato = false;
static portMUX_TYPE  g_muxRiservato = portMUX_INITIALIZER_UNLOCKED;

// Il ciclo del task: aspetta la notifica, esegue il lavoro, torna libero.
static void ciclo(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    void (*fn)(void*) = g_lavoro;
    void* arg = g_arg;
    if (fn) fn(arg);
    portENTER_CRITICAL(&g_muxRiservato);
    g_lavoro = nullptr;
    g_arg = nullptr;
    g_occupato = false;
    portEXIT_CRITICAL(&g_muxRiservato);
  }
}

bool drvTaskRiservatoCrea(const char* name, uint32_t stackBytes, UBaseType_t priority) {
  if (g_task) return true;
  StackType_t* pila = (StackType_t*)heap_caps_malloc(stackBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  StaticTask_t* desc = (StaticTask_t*)heap_caps_malloc(sizeof(StaticTask_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (pila && desc) g_task = xTaskCreateStaticPinnedToCore(ciclo, name, stackBytes, nullptr, priority, pila, desc, DRV_CORE_ANY);
  if (g_task) return true;
  heap_caps_free(pila);                         // senza task la memoria torna libera
  heap_caps_free(desc);
  return false;
}

bool drvTaskRiservatoAvvia(void (*fn)(void*), void* arg) {
  bool preso = false;
  portENTER_CRITICAL(&g_muxRiservato);
  if (g_task && !g_occupato) {
    g_occupato = true;
    g_lavoro = fn;
    g_arg = arg;
    preso = true;
  }
  portEXIT_CRITICAL(&g_muxRiservato);
  if (preso) xTaskNotifyGive(g_task);
  return preso;
}

bool drvTaskRiservatoLibero() {
  bool libero;
  portENTER_CRITICAL(&g_muxRiservato);
  libero = g_task && !g_occupato;
  portEXIT_CRITICAL(&g_muxRiservato);
  return libero;
}
