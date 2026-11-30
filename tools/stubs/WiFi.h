#pragma once
#include <Arduino.h>
struct WiFiClass {
  int status() { return 0; }
  String SSID() { return String(); }
  String macAddress() { return String(); }
  int macAddress(uint8_t *) { return 0; }
  int RSSI() { return 0; }
  IPAddress localIP() { return IPAddress(); }
  IPAddress subnetMask() { return IPAddress(); }
  void mode(int, int = 0) {}
  void begin(const char *, const char *) {}
  void disconnect(bool = false, bool = false) {}
  void setSleep(bool) {}
  int16_t scanNetworks(bool = false, bool = false) { return 0; }
  int16_t scanComplete() { return 0; }
  void scanDelete() {}
  String SSID(uint8_t) { return String(); }
  int32_t RSSI(uint8_t) { return 0; }
};
extern WiFiClass WiFi;
