// Stub: firme da ESP-IDF 5.5.5 (components/openthread/include/esp_openthread_border_router.h), solo quelle usate da
// drivers/vos_drv_thread_ponte.cpp. Gli header openthread/*.h veri si passano con -I.
#pragma once
#include "esp_err.h"
#include "esp_netif.h"
void        esp_openthread_set_backbone_netif(esp_netif_t* backbone_netif);
esp_err_t   esp_openthread_border_router_init(void);
esp_err_t   esp_openthread_border_router_deinit(void);
esp_netif_t* esp_openthread_get_backbone_netif(void);
