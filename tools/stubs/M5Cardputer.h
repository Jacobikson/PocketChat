// Stub of the M5Cardputer API surface main.cpp touches. Type-checking only.
#pragma once
#include <Arduino.h>
#include <vector>
#include <cstdio>
#include <cstdlib>

struct KeyValue { const char *first; const char *second; };

namespace Keyboard_Class_ns {}
struct KeyState {
  bool tab = false, fn = false, shift = false, ctrl = false, opt = false, alt = false;
  bool del = false, enter = false, space = false;
  uint8_t modifiers = 0;
  std::vector<char> word;
  std::vector<uint8_t> hid_keys;
};
struct Keyboard_Class {
  using KeysState = KeyState;
  bool isChange() { return false; }
  uint8_t isPressed() { return 0; }
  KeysState &keysState() { static KeysState s; return s; }
  void begin() {}
};
struct Speaker_Class { void tone(int, int) {} void tone(float, uint32_t) {} void stop() {} void setVolume(uint8_t) {} };
struct Display_Class {
  void setBrightness(uint8_t) {}
  void fillScreen(uint16_t) {}
  int width() { return 240; }
  int height() { return 135; }
};
struct M5Canvas {
  // Draws into an RGB565 buffer so the firmware's own screens can be rendered
  // offline. The API mirrors M5GFX's M5Canvas: 6 px advance, 8 px cell.
  int w = 240, h = 135;
  std::vector<uint16_t> px;
  int cx = 0, cy = 0;
  struct TextStyle { uint32_t fore_rgb888 = 0xFFFFFF; uint32_t back_rgb888 = 0; } style;
  uint16_t bg = 0;
  M5Canvas(void *) {}
  const TextStyle &getTextStyle() const { return style; }
  void setColorDepth(int) {}
  void *createSprite(int width, int height) { w = width; h = height; px.assign(w * h, 0); return this; }
  void setTextFont(int) {}
  void setTextSize(float, float = 0) {}
  void setTextWrap(bool) {}
  // Adafruit-style background handling, same as M5GFX: a background equal to
  // the foreground means transparent. Any other background fills the 6x8 cell,
  // so a screen that forgets to clear under text shows up in the render.
  void setTextColor(uint16_t fg, uint16_t b) { style.fore_rgb888 = fg; bg = b; }
  void setCursor(int x, int y) { cx = x; cy = y; }
  int getCursorX() { return cx; }
  int getCursorY() { return cy; }
  void put(int x, int y, uint16_t c) { if (x >= 0 && x < w && y >= 0 && y < h) px[y * w + x] = c; }
  void fillScreen(uint16_t c) { for (auto &p : px) p = c; }
  void fillRect(int x, int y, int rw, int rh, uint16_t c) {
    for (int j = y; j < y + rh; j++) for (int i = x; i < x + rw; i++) put(i, j, c);
  }
  void drawRect(int x, int y, int rw, int rh, uint16_t c) {
    fillRect(x, y, rw, 1, c); fillRect(x, y + rh - 1, rw, 1, c);
    fillRect(x, y, 1, rh, c); fillRect(x + rw - 1, y, 1, rh, c);
  }
  void fillRoundRect(int x, int y, int rw, int rh, int, uint16_t c) { fillRect(x, y, rw, rh, c); }
  void drawRoundRect(int x, int y, int rw, int rh, int, uint16_t c) { drawRect(x, y, rw, rh, c); }
  void drawPixel(int x, int y, uint16_t c) { put(x, y, c); }
  void drawLine(int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    while (true) {
      put(x0, y0, c);
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }
  void fillCircle(int x, int y, int r, uint16_t c) {
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++)
      if (i * i + j * j <= r * r) put(x + i, y + j, c);
  }
  size_t write(uint8_t ch) {
    if (bg != (uint16_t)style.fore_rgb888) fillRect(cx, cy, 6, 8, bg);
    glyph5x7(ch, cx, cy); cx += 6; return 1;
  }
  size_t print(const char *s) { while (*s) write((uint8_t)*s++); return 0; }
  size_t print(int v) { char b[16]; snprintf(b, sizeof(b), "%d", v); return print(b); }
  size_t print(unsigned v) { char b[16]; snprintf(b, sizeof(b), "%u", v); return print(b); }
  size_t print(unsigned long v) { char b[24]; snprintf(b, sizeof(b), "%lu", v); return print(b); }
  size_t print(double v) { char b[24]; snprintf(b, sizeof(b), "%.1f", v); return print(b); }
  size_t print(const String &v) { return print(v.c_str()); }
  void pushSprite(int, int) {}
  void glyph5x7(uint8_t ch, int x, int y) {
    static const uint8_t *font = nullptr;
    if (!font) font = M5Canvas_font();
    for (int i = 0; i < 5; i++) {
      uint8_t col = font[ch * 5 + i];
      for (int r = 0; r < 8; r++)
        if (col & (1 << r)) put(x + i, y + r, (uint16_t)style.fore_rgb888);
    }
  }
  static const uint8_t *M5Canvas_font() { extern const uint8_t *M5Canvas_font_ptr; return M5Canvas_font_ptr; }
};

namespace m5 { namespace board_t { enum { board_M5CardputerADV = 2, board_M5Cardputer = 1 }; } }
struct M5ConfigStub { int a = 0; };
struct M5_Stub { int getBoard() { return 0; } M5ConfigStub config() { return M5ConfigStub(); } };
extern M5_Stub M5;
struct M5_CARDPUTER {
  Display_Class Display;
  Keyboard_Class Keyboard;
  Speaker_Class Speaker;
  void begin(M5ConfigStub &, bool = false) {}
  void begin() {}
  void update() {}
};
extern M5_CARDPUTER M5Cardputer;
extern SerialStub Serial;
