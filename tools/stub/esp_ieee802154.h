#pragma once
// STUB ricavato da esp_ieee802154.h e esp_ieee802154_types.h (ESP-IDF 5.5.5): solo cio che usa drivers/vos_drv_radio154.cpp
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
typedef enum { ESP_IEEE802154_TX_ERR_NONE, ESP_IEEE802154_TX_ERR_CCA_BUSY, ESP_IEEE802154_TX_ERR_ABORT, ESP_IEEE802154_TX_ERR_NO_ACK,
               ESP_IEEE802154_TX_ERR_INVALID_ACK, ESP_IEEE802154_TX_ERR_COEXIST, ESP_IEEE802154_TX_ERR_SECURITY } esp_ieee802154_tx_error_t;
typedef struct { bool pending; bool process; uint8_t channel; int8_t rssi; uint8_t lqi; uint64_t timestamp; int mpf_index; } esp_ieee802154_frame_info_t;
typedef void (*esp_ieee802154_receive_done_cb_t)(uint8_t* data, esp_ieee802154_frame_info_t* frame_info);
typedef void (*esp_ieee802154_receive_sfd_done_cb_t)(void);
typedef void (*esp_ieee802154_transmit_done_cb_t)(const uint8_t* frame, const uint8_t* ack, esp_ieee802154_frame_info_t* ack_frame_info);
typedef void (*esp_ieee802154_transmit_failed_cb_t)(const uint8_t* frame, esp_ieee802154_tx_error_t error);
typedef void (*esp_ieee802154_transmit_sfd_done_cb_t)(uint8_t* frame);
typedef void (*esp_ieee802154_energy_detect_done_cb_t)(int8_t power);
typedef esp_err_t (*esp_ieee802154_enh_ack_generator_cb_t)(uint8_t* frame, esp_ieee802154_frame_info_t* frame_info, uint8_t* enhack_frame);
typedef struct {
  esp_ieee802154_receive_done_cb_t rx_done_cb; esp_ieee802154_receive_sfd_done_cb_t rx_sfd_done_cb;
  esp_ieee802154_transmit_done_cb_t tx_done_cb; esp_ieee802154_transmit_failed_cb_t tx_failed_cb;
  esp_ieee802154_transmit_sfd_done_cb_t tx_sfd_done_cb; esp_ieee802154_energy_detect_done_cb_t ed_done_cb;
  esp_ieee802154_enh_ack_generator_cb_t enh_ack_generator_cb;
} esp_ieee802154_event_cb_list_t;
esp_err_t esp_ieee802154_enable(void);
esp_err_t esp_ieee802154_disable(void);
esp_err_t esp_ieee802154_set_channel(uint8_t channel);
esp_err_t esp_ieee802154_set_txpower(int8_t power);
esp_err_t esp_ieee802154_set_promiscuous(bool enable);
esp_err_t esp_ieee802154_set_rx_when_idle(bool enable);
esp_err_t esp_ieee802154_receive(void);
esp_err_t esp_ieee802154_transmit(const uint8_t* frame, bool cca);
esp_err_t esp_ieee802154_receive_handle_done(const uint8_t* frame);
esp_err_t esp_ieee802154_event_callback_list_register(esp_ieee802154_event_cb_list_t cb_list);
esp_err_t esp_ieee802154_event_callback_list_unregister(void);
