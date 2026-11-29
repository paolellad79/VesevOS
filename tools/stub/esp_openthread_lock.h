// Stub: firme da ESP-IDF 5.5.5 (components/openthread/include/esp_openthread_lock.h).
#pragma once
#include "freertos/FreeRTOS.h"
bool esp_openthread_lock_acquire(TickType_t block_ticks);
void esp_openthread_lock_release(void);
