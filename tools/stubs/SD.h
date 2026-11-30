#pragma once
#include <Arduino.h>
#define FILE_READ "r"
#define FILE_WRITE "w"
struct File {
  operator bool() const { return false; }
  size_t read(uint8_t *, size_t) { return 0; }
  size_t write(const uint8_t *, size_t) { return 0; }
  bool seek(uint32_t) { return false; }
  uint32_t size() { return 0; }
  bool isDirectory() { return false; }
  const char *name() { return ""; }
  void close() {}
  File openNextFile() { return File(); }
};
struct SDClass {
  bool begin(int = -1, SPIClass & = *(SPIClass *)nullptr, uint32_t = 0) { return false; }
  File open(const char *, const char * = "") { return File(); }
  bool exists(const char *) { return false; }
  bool mkdir(const char *) { return false; }
  bool remove(const char *) { return false; }
};
extern SDClass SD;
