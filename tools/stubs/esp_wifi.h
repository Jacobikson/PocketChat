#pragma once
typedef int wifi_interface_t;
#define WIFI_IF_STA 0
#define WIFI_STA 0
#define WIFI_SECOND_CHAN_NONE 0
#define ESP_OK 0
#define ESP_ERR_ESPNOW_EXIST 1
typedef int esp_err_t;
struct ESP_Stub { int getFreeHeap() { return 0; } void restart() {} };
extern ESP_Stub ESP;
static inline int esp_wifi_set_channel(uint8_t, int) { return 0; }
static inline int esp_wifi_get_mac(wifi_interface_t, uint8_t *) { return 0; }
