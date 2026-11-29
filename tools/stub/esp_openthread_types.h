// Stub: solo i tipi usati da drivers/vos_drv_thread.cpp. Campi e nomi da ESP-IDF 5.5.5 (components/openthread/include/esp_openthread_types.h).
#pragma once
#include <stdint.h>
#include "esp_netif.h"
typedef enum { RADIO_MODE_NATIVE = 0, RADIO_MODE_UART_RCP, RADIO_MODE_SPI_RCP } esp_openthread_radio_mode_t;
typedef enum { HOST_CONNECTION_MODE_NONE = 0 } esp_openthread_host_connection_mode_t;
typedef struct { esp_openthread_radio_mode_t radio_mode; } esp_openthread_radio_config_t;
typedef struct { esp_openthread_host_connection_mode_t host_connection_mode; } esp_openthread_host_connection_config_t;
typedef struct { const char* storage_partition_name; uint8_t netif_queue_size; uint8_t task_queue_size; } esp_openthread_port_config_t;
typedef struct {
  esp_openthread_radio_config_t           radio_config;
  esp_openthread_host_connection_config_t host_config;
  esp_openthread_port_config_t            port_config;
} esp_openthread_platform_config_t;
typedef struct { const void* base; const void* driver; const void* stack; } esp_openthread_netif_config_stub_t;
typedef struct {
  esp_openthread_netif_config_stub_t netif_config;
  esp_openthread_platform_config_t   platform_config;
} esp_openthread_config_t;
