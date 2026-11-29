#pragma once
#include <stdint.h>
typedef enum { CHIP_ESP32 = 1, CHIP_ESP32S2 = 2, CHIP_ESP32S3 = 9, CHIP_ESP32C3 = 5, CHIP_ESP32C6 = 13, CHIP_ESP32H2 = 16 } esp_chip_model_t;
// Bit delle radio come in ESP-IDF 5.5.5 (components/esp_hw_support/include/esp_chip_info.h)
#define CHIP_FEATURE_WIFI_BGN   (1u << 1)
#define CHIP_FEATURE_BLE        (1u << 4)
#define CHIP_FEATURE_BT         (1u << 5)
#define CHIP_FEATURE_IEEE802154 (1u << 6)
typedef struct { esp_chip_model_t model; uint32_t features; uint16_t revision; uint8_t cores; } esp_chip_info_t;
void esp_chip_info(esp_chip_info_t*);
