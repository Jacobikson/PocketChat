#pragma once
#include <Arduino.h>
struct WiFiClient {
  int connect(IPAddress, uint16_t, int32_t = 0) { return 1; }
  int connect(const char *, uint16_t) { return 1; }
  size_t write(const uint8_t *, size_t) { return 0; }
  int read(uint8_t *, size_t) { return 0; }
  int available() { return 0; }
  void stop() {}
  bool connected() { return false; }
  operator bool() const { return false; }
  uint16_t remotePort() { return 0; }
  IPAddress remoteIP() { return IPAddress(); }
  void setNoDelay(bool) {}
  void setTimeout(uint32_t) {}
};
