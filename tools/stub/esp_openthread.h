// Stub per tools/stub/compila.sh e la prova dei profili C6/H2: solo le firme usate da drivers/vos_drv_thread.cpp.
// Firme copiate da ESP-IDF 5.5.5 (components/openthread/include/esp_openthread.h). Gli header openthread/*.h veri si passano con -I.
#pragma once
#include "esp_err.h"
#include "esp_openthread_types.h"
#include <openthread/instance.h>
esp_err_t   esp_openthread_start(const esp_openthread_config_t* config);
esp_err_t   esp_openthread_stop(void);
otInstance* esp_openthread_get_instance(void);
