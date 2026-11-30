// Regression test for the text layer in src/ui.h.
//
// Two bugs are guarded here, both found by looking at rendered screens:
//   1. accented letters were drawn in a colour of their own instead of the
//      colour of the text around them, so on the light theme they vanished;
//   2. a glyph wider than five columns would overlap its neighbour and change
//      the 6 px advance the rest of the layout is measured in.
//
// Build and run with tools/test_glyphs.sh.
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <map>
#include <set>
#include <vector>
#include "ui.h"

struct RecordingCanvas {
  struct Pixel { int x, y; uint16_t c; };
  std::vector<Pixel> pixels;
  int cx = 0, cy = 0;
  void setTextColor(uint16_t, uint16_t) {}
  void setCursor(int x, int y) { cx = x; cy = y; }
  void write(char) { cx += 6; }
  void fillRect(int, int, int, int, uint16_t) {}
  void drawPixel(int x, int y, uint16_t c) { pixels.push_back({x, y, c}); }
};

static int failures = 0;
static void check(bool ok, const char *what) {
  std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) failures++;
}

int main() {
  const uint32_t codepoints[] = {
      0x0105, 0x0107, 0x0119, 0x0142, 0x0144, 0x00F3, 0x015B, 0x017A, 0x017C,
      0x0104, 0x0106, 0x0118, 0x0141, 0x0143, 0x00D3, 0x015A, 0x0179, 0x017B,
      0x00E4, 0x00F6, 0x00FC, 0x00DF, 0x00E9, 0x00F1, 0x00E8, 0x00EA, 0x00E7,
  };

  // 1. every glyph the languages need exists
  for (uint32_t cp : codepoints) {
    char name[32];
    std::snprintf(name, sizeof(name), "U+%04X has a glyph", cp);
    check(ui::accented(cp) != nullptr, name);
  }

  // 2. glyphs stay inside their cell: columns 0..4, rows within the declared span
  for (uint32_t cp : codepoints) {
    const AccentedGlyph *g = ui::accented(cp);
    if (!g) continue;
    bool ok = true;
    for (int r = 0; r < GLYPH_ROWS; r++)
      if (g->rows[r] & 0xE0) ok = false;      // bits 5,6,7 would spill into the next cell
    char name[48];
    std::snprintf(name, sizeof(name), "U+%04X is 5 columns wide", cp);
    check(ok, name);
  }

  // 3. text() paints every lit pixel in the colour it was given, once
  const uint16_t colours[] = {0x0000, 0xFFFF, 0x07E0, 0xFD20};
  for (uint16_t colour : colours) {
    RecordingCanvas d;
    ui::text(d, 0, 10, "\xC4\x85\xC4\x87\xC4\x99\xC5\x82\xC5\x84\xC3\xB3\xC5\x9B\xC5\xBA\xC5\xBC", colour);
    bool allSame = !d.pixels.empty();
    for (const auto &p : d.pixels)
      if (p.c != colour) allSame = false;
    char name[64];
    std::snprintf(name, sizeof(name), "%u accent pixels drawn in the text colour", (unsigned)d.pixels.size());
    check(allSame, name);
  }

  // 4. the advance is 6 px per character, whatever the string
  {
    RecordingCanvas d, d2;
    const int end = ui::text(d, 0, 0, "Zaz\xC3\xB3\xC5\x82\xC4\x87 g\xC4\x99\xC5\x9Bl\xC4\x85 ja\xC5\xBA\xC5\x84", 0xFFFF);
    check(end == 17 * 6, "17 characters advance 102 px");
    check(ui::textWidth("Zaz\xC3\xB3\xC5\x82\xC4\x87") == ui::text(d2, 0, 0, "Zaz\xC3\xB3\xC5\x82\xC4\x87", 0xFFFF), "textWidth agrees with text()");
  }

  // 5. every character used by the translation table is drawable
  {
    const char *samples[] = {
        "\xC5\x81\xC3\xB3\xC5\xBC", "Gr\xC3\xBC\xC3\x9F" "e", "Espa\xC3\xB1ol", "Fran\xC3\xA7" "ais",
        "\xC5\x9A\xC3\x93\xC5\xB9\xC5\xBB", "\xC3\x84\xC3\x96\xC3\x9C\xC3\x9F",
    };
    bool ok = true;
    for (const char *s : samples) {
      const char *p = s;
      while (*p) {
        int n = 0;
        const uint32_t cp = ui::decode(p, n);
        p += n;
        if (cp >= 0x80 && !ui::accented(cp) && cp != 0x00B7 && cp != 0x2013 && cp != 0x2014) ok = false;
      }
    }
    check(ok, "every non-ASCII character in the samples has a glyph");
  }

  if (failures) {
    std::printf("\n%d check(s) failed\n", failures);
    return 1;
  }
  std::puts("\nall checks passed");
  return 0;
}
