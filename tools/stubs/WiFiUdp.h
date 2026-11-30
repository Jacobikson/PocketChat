#pragma once
#include <Arduino.h>
struct WiFiUDP {
  int begin(uint16_t) { return 1; }
  void stop() {}
  int beginPacket(IPAddress, uint16_t) { return 1; }
  int beginPacket(const char *, uint16_t) { return 1; }
  int endPacket() { return 1; }
  int parsePacket() { return 0; }
  int available() { return 0; }
  int read(uint8_t *, size_t) { return 0; }
  int read() { return -1; }
  size_t write(const uint8_t *, size_t) { return 0; }
  IPAddress remoteIP() { return IPAddress(); }
  uint16_t remotePort() { return 0; }
};
