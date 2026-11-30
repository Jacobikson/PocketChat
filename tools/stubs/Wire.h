#pragma once
#include <Arduino.h>
struct TwoWire {
  bool begin(int = -1, int = -1, uint32_t = 0) { return true; }
  void beginTransmission(uint8_t) {}
  size_t write(uint8_t) { return 0; }
  uint8_t endTransmission() { return 0; }
  uint8_t requestFrom(uint8_t, uint8_t) { return 0; }
  int available() { return 0; }
  int read() { return 0; }
};
extern TwoWire Wire;
