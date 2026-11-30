#pragma once
#include <Arduino.h>
typedef uint8_t esp_now_send_status_t;
struct esp_now_peer_info_t { uint8_t peer_addr[6]; uint8_t lmk[16]; uint8_t channel; uint8_t ifidx; bool encrypt; };
enum { ESP_NOW_SEND_SUCCESS = 0 };
typedef void (*esp_now_recv_cb_t)(const uint8_t *, const uint8_t *, int);
typedef void (*esp_now_send_cb_t)(const uint8_t *, esp_now_send_status_t);
static inline int esp_now_init() { return 0; }
static inline int esp_now_register_recv_cb(esp_now_recv_cb_t) { return 0; }
static inline int esp_now_register_send_cb(esp_now_send_cb_t) { return 0; }
static inline int esp_now_add_peer(const esp_now_peer_info_t *) { return 0; }
static inline int esp_now_send(const uint8_t *, const uint8_t *, size_t) { return 0; }
static inline int esp_now_unregister_recv_cb() { return 0; }
