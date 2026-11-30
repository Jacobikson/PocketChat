// Shared drawing layer.
//
// Everything here is a template over the canvas type, so the same code runs on
// the device (M5Canvas) and in tools/ui_preview.cpp against a plain pixel
// buffer. That is the point: the screens are reviewed as pictures of the code
// that ships, not as a mock-up next to it.
//
// The design is one grid. A screen is a header, a body and a footer:
//
//   0   ┌──────────────────────────────────────┐
//       │ ▌ TITLE                     status ● │  header, 22 px, panel fill
//   22  ├──────────────────────────────────────┤  hairline, accent
//       │                                      │
//       │                body                  │  content
//       │                                      │
//   108 ├──────────────────────────────────────┤
//       │ hint text                            │  footer, 8 px line
//   135 └──────────────────────────────────────┘
//
// Text is the 5x7 font at 6 px advance; every headline is uppercase because the
// font has no lowercase ascenders to carry a hierarchy on its own, and colour
// does the rest: ink for content, muted for chrome, accent for what is live.
#pragma once
#include <stdint.h>
#include <string.h>
#include "glyphs.h"

namespace ui {

static constexpr int W = 240;
static constexpr int H = 135;
static constexpr int CHAR_W = 6;
static constexpr int CHAR_H = 8;

static constexpr int HEADER_H = 22;
static constexpr int HAIRLINE_Y = 21;
static constexpr int BODY_TOP = 26;
static constexpr int FOOTER_Y = 118;
static constexpr int BODY_BOTTOM = 112;

struct Palette {
  uint16_t bg;      // screen background
  uint16_t panel;   // header, cards
  uint16_t panel2;  // selection, insets
  uint16_t ink;     // primary text
  uint16_t muted;   // chrome, secondary text
  uint16_t accent;  // live things: own messages, values, the current item
  uint16_t ok;
  uint16_t warn;
  uint16_t bad;
};

static inline int textWidth(const char *s) {
  int n = 0;
  while (s && *s) {
    uint8_t c = (uint8_t)*s;
    if (c < 0x80) { s++; }
    else if ((c & 0xE0) == 0xC0 && s[1]) { s += 2; }
    else if ((c & 0xF0) == 0xE0 && s[1] && s[2]) { s += 3; }
    else if ((c & 0xF8) == 0xF0 && s[1] && s[2] && s[3]) { s += 4; }
    else { s++; }
    n++;
  }
  return n * CHAR_W;
}

// Decode one code point. Returns the number of bytes consumed.
static inline uint32_t decode(const char *s, int &bytes) {
  uint8_t a = (uint8_t)s[0];
  if (a < 0x80) { bytes = 1; return a; }
  if ((a & 0xE0) == 0xC0 && s[1]) { bytes = 2; return ((a & 0x1F) << 6) | ((uint8_t)s[1] & 0x3F); }
  if ((a & 0xF0) == 0xE0 && s[1] && s[2]) { bytes = 3; return ((a & 0x0F) << 12) | (((uint8_t)s[1] & 0x3F) << 6) | ((uint8_t)s[2] & 0x3F); }
  bytes = 1; return '?';
}

static inline const AccentedGlyph *accented(uint32_t cp) {
  for (int i = 0; i < ACCENTED_GLYPH_COUNT; i++)
    if (ACCENTED_GLYPHS[i].codepoint == cp) return &ACCENTED_GLYPHS[i];
  return nullptr;
}

// A D is anything with fillRect / drawPixel / setCursor / write, i.e. the panel
// and the preview buffer alike.
template <class D>
static void glyph(D &d, uint32_t cp, int x, int y, uint16_t fg) {
  if (const AccentedGlyph *g = accented(cp)) {
    for (int r = 0; r < GLYPH_ROWS; r++) {
      uint8_t bits = g->rows[r];
      if (!bits) continue;
      int ry = y + (r - GLYPH_ROWS_ABOVE);
      for (int c = 0; c < 5; c++)
        if (bits & (1 << c)) d.drawPixel(x + c, ry, fg);
    }
    return;
  }
  switch (cp) {
    case 0x2588:  // full block
      d.fillRect(x, y, CHAR_W, CHAR_H, fg); return;
    case 0x2592:  // 50 % shade
      for (int i = 0; i < CHAR_W; i++)
        for (int j = 0; j < CHAR_H; j++)
          if (((i + j) & 1) == 0) d.drawPixel(x + i, y + j, fg);
      return;
    case 0x2022:  // bullet
      d.fillRect(x + 1, y + 3, 3, 2, fg); d.drawPixel(x + 2, y + 2, fg); d.drawPixel(x + 2, y + 5, fg); return;
    case 0x00B7:  // middle dot
      d.fillRect(x + 2, y + 3, 2, 2, fg); return;
    case 0x2013: case 0x2014:  // dashes
      d.fillRect(x, y + 4, CHAR_W, 1, fg); return;
    case 0x2713:  // check
      d.drawPixel(x + 0, y + 4, fg); d.drawPixel(x + 1, y + 5, fg); d.drawPixel(x + 2, y + 6, fg);
      d.drawPixel(x + 3, y + 4, fg); d.drawPixel(x + 4, y + 2, fg); d.drawPixel(x + 5, y + 1, fg); return;
    case 0x25B6:  // small right triangle, for the selected row
      d.drawPixel(x + 1, y + 2, fg); d.drawPixel(x + 1, y + 3, fg); d.drawPixel(x + 2, y + 3, fg);
      d.drawPixel(x + 1, y + 4, fg); d.drawPixel(x + 1, y + 5, fg); return;
    case 0x2591:  // empty meter cell
      d.drawPixel(x + 1, y + 2, fg); d.drawPixel(x + 2, y + 2, fg); d.drawPixel(x + 1, y + 5, fg); d.drawPixel(x + 2, y + 5, fg);
      return;
    default:
      d.setCursor(x, y); d.write('?'); return;
  }
}

// Draw a UTF-8 string. Returns the x after the last character.
template <class D>
static int text(D &d, int x, int y, const char *s, uint16_t fg) {
  if (!s) return x;
  // M5GFX follows Adafruit here: a background equal to the foreground means
  // "do not fill the cell". That keeps text transparent over cards, selection
  // bars and images, which is what every screen relies on.
  d.setTextColor(fg, fg);
  while (*s) {
    int n = 0;
    uint32_t cp = decode(s, n);
    if (cp < 0x80) { d.setCursor(x, y); d.write((char)cp); }
    else glyph(d, cp, x, y, fg);
    x += CHAR_W;
    s += n;
  }
  return x;
}

// Right-aligned text: the end of the string lands on xRight.
template <class D>
static void textRight(D &d, int xRight, int y, const char *s, uint16_t fg) {
  text(d, xRight - textWidth(s), y, s, fg);
}

// Text clipped to maxChars, with a trailing ellipsis when it does not fit.
template <class D>
static void textEllipsis(D &d, int x, int y, const char *s, int maxChars, uint16_t fg) {
  int count = 0;
  const char *walk = s;
  while (*walk) { int n = 0; decode(walk, n); walk += n; count++; }
  if (count <= maxChars) { text(d, x, y, s, fg); return; }
  char buf[96];
  int out = 0, chars = 0;
  const char *p = s;
  while (*p && chars < maxChars - 1) {
    int n = 0; decode(p, n);
    if (out + n >= (int)sizeof(buf) - 1) break;
    memcpy(buf + out, p, n); out += n; p += n; chars++;
  }
  buf[out++] = '.'; buf[out++] = '.'; buf[out] = '\0';
  text(d, x, y, buf, fg);
}

// ── chrome ────────────────────────────────────────────────────────────────

// Header: accent tab, title in ink, an optional right-hand status.
template <class D>
static void header(D &d, const Palette &p, const char *title, const char *status, uint16_t statusColor) {
  d.fillRect(0, 0, W, HEADER_H, p.panel);
  d.fillRect(0, 0, 3, HEADER_H, p.accent);          // the tab that says "this is an app"
  text(d, 10, 7, title, p.ink);
  if (status) textRight(d, statusColor == p.muted ? 228 : 222, 7, status, statusColor);
  if (status && statusColor != p.muted) d.fillRect(228, 9, 5, 5, statusColor);  // live dot
  d.fillRect(0, HAIRLINE_Y, W, 1, p.panel2);
}

// Footer hint. Uppercase key names, muted, one line.
template <class D>
static void footer(D &d, const Palette &p, const char *hint) {
  text(d, 10, FOOTER_Y + 4, hint, p.muted);
}

// A menu row: number badge, label, right-aligned value.
// `selected` paints the row as the cursor target; `dim` makes it look disabled.
template <class D>
static void row(D &d, const Palette &p, int y, char key, const char *label, const char *value,
                bool selected, bool dim = false, uint16_t valueColor = 0) {
  const int h = 13;
  if (selected) {
    d.fillRoundRect(4, y - 2, W - 8, h, 4, p.panel2);
  }
  uint16_t labelColor = dim ? p.muted : p.ink;
  if (selected) labelColor = p.ink;
  // key badge
  d.drawRoundRect(6, y, 9, 9, 2, selected ? p.accent : p.muted);
  char keyText[2] = {key, 0};
  text(d, 8, y + 1, keyText, selected ? p.accent : p.muted);
  textEllipsis(d, 20, y + 1, label, 24, labelColor);
  if (value && value[0]) {
    uint16_t c = valueColor ? valueColor : (selected ? p.accent : p.muted);
    textRight(d, W - 8, y + 1, value, c);
  }
}

// A text field: sunken panel, left-aligned content with a caret.
template <class D>
static void field(D &d, const Palette &p, int x, int y, int w, int h, const char *content, bool caret) {
  d.fillRoundRect(x, y, w, h, 3, p.panel2);
  d.drawRect(x, y, w, h, p.panel2);
  int baseline = y + (h - CHAR_H) / 2;
  int tx = text(d, x + 5, baseline, content, p.ink);
  if (caret) text(d, tx, baseline, "_", p.accent);
}

// A modal card, centred. Returns nothing; caller draws into the body.
template <class D>
static void card(D &d, const Palette &p, int x, int y, int w, int h) {
  d.fillRoundRect(x, y, w, h, 8, p.panel);
  d.fillRoundRect(x, y, w, 3, 8, p.accent);
}

// A status chip: a rounded pill with a dot and a label.
template <class D>
static void chip(D &d, int x, int y, const char *label, uint16_t color, uint16_t bg) {
  int w = textWidth(label) + 14;
  d.fillRoundRect(x, y, w, 12, 6, bg);
  d.fillRect(x + 5, y + 5, 3, 3, color);
  text(d, x + 11, y + 2, label, color);
  (void)bg;
}

// Horizontal meter, 0..100. Empty cells are drawn as dots so the track exists
// even when the value is zero.
template <class D>
static void meter(D &d, int x, int y, int width, int percent, uint16_t color, uint16_t track) {
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;
  d.fillRect(x, y, width, 5, track);
  d.fillRect(x, y, (width * percent) / 100, 5, color);
}

}  // namespace ui
