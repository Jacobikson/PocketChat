// Minimal Arduino/ESP32 API used by src/main.cpp, for type-checking only.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

typedef uint8_t byte;
#define IRAM_ATTR
#define FSPI 1
#define WL_CONNECTED 3
#define WIFI_SCAN_RUNNING 1
struct SerialStub { void begin(unsigned long) {} size_t printf(const char *, ...) { return 0; } template<class T> void print(T) {} template<class T> void println(T) {} };
#define WIFI_MODE_STA 1
#define WIFI_MODE_NULL 0
#ifndef UINT32_MAX
#define UINT32_MAX 0xFFFFFFFFu
#endif

static inline uint32_t millis() { return 0; }
static inline void delay(uint32_t) {}
static inline uint32_t micros() { return 0; }
static inline void esp_fill_random(void *b, size_t n) { memset(b, 0, n); }
static inline uint32_t esp_random() { return 0; }
static inline void esp_restart() {}
static inline uint32_t esp_get_free_heap_size() { return 0; }

struct String {
  String() {}
  String(const char *) {}
  String(char) {}
  String(unsigned) {}
  String(int) {}
  String(unsigned long) {}
  const char *c_str() const { return ""; }
  size_t length() const { return 0; }
  bool operator==(const char *) const { return false; }
  char operator[](size_t) const { return 0; }
  String &operator=(const char *) { return *this; }
  String &operator+=(const char *) { return *this; }
  bool operator!=(const char *) const { return false; }
  bool endsWith(const char *) const { return false; }
  bool startsWith(const char *) const { return false; }
  void remove(unsigned) {}
  void reserve(unsigned) {}
  void toLowerCase() {}
  int lastIndexOf(char) const { return -1; }
  String substring(unsigned) const { return String(); }
  String substring(unsigned, unsigned) const { return String(); }
  friend String operator+(const String &, const String &) { return String(); }
  friend String operator+(const String &, const char *) { return String(); }
  friend String operator+(const char *, const String &) { return String(); }
  int compareTo(const String &) const { return 0; }
  int compareTo(const char *) const { return 0; }
  bool equals(const char *) const { return false; }
  const char *begin() const { return ""; }
};

struct IPAddress {
  IPAddress() {}
  IPAddress(int, int, int, int) {}
  bool operator!=(const IPAddress &) const { return false; }
  bool operator==(const IPAddress &) const { return true; }
  uint8_t operator[](int) const { return 0; }
  String toString() const { return String(); }
};

struct portMUX_TYPE { int x; };
#define portMUX_INITIALIZER_UNLOCKED {0}
static inline void portENTER_CRITICAL(portMUX_TYPE *) {}
static inline void portEXIT_CRITICAL(portMUX_TYPE *) {}

struct Preferences {
  bool begin(const char *, bool = false) { return true; }
  void end() {}
  uint8_t getUChar(const char *, uint8_t d = 0) { return d; }
  void putUChar(const char *, uint8_t) {}
  uint32_t getUInt(const char *, uint32_t d = 0) { return d; }
  void putUInt(const char *, uint32_t) {}
  bool getBool(const char *, bool d = false) { return d; }
  void putBool(const char *, bool) {}
  String getString(const char *, const String &d = String()) { return d; }
  void putString(const char *, const String &) {}
  size_t getBytes(const char *, void *, size_t) { return 0; }
  size_t putBytes(const char *, const void *, size_t) { return 0; }
  size_t getBytesLength(const char *) { return 0; }
  void remove(const char *) {}
};

extern SerialStub Serial;
