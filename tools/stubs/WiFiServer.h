#pragma once
#include <Arduino.h>
#include <WiFiClient.h>
struct WiFiServer {
  WiFiServer(uint16_t) {}
  void begin() {}
  void end() {}
  void setNoDelay(bool) {}
  WiFiClient available() { return WiFiClient(); }
};
