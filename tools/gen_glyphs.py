#!/usr/bin/env python3
"""Generate src/glyphs.h — the accented letters the panel font lacks.

The panel font (M5GFX font 1) is the classic 5x7 bitmap set: ASCII only, so
Polish, German, Spanish and French letters have no glyph and fall back to '?'.
Each accented letter here is composed from the *same* 5x7 base shape the font
already draws plus a designed mark, so it sits on the baseline, keeps the 6 px
advance of every other character, and looks like the rest of the typeface.

Rows are addressed relative to the text cell: row 0 is the top of a capital,
row 7 the last row the font uses. A mark may occupy rows above the cell (a
diacritic over a capital) or below it (an ogonek, a cedilla), so a glyph spans
rows -2..8 and the renderer only clips at the screen edge.

    python3 tools/gen_glyphs.py            # rewrite src/glyphs.h
    python3 tools/gen_glyphs.py --check    # exit 1 if src/glyphs.h is stale

The base font is bundled as tools/font5x7.bin so this runs offline and always
produces the same bytes.
"""
import os
import sys

FONT_FILE = "tools/font5x7.bin"
TARGET = "src/glyphs.h"
ROWS_ABOVE, ROWS_BELOW = 2, 1            # accent space above, tail space below
GLYPH_ROWS = 8 + ROWS_ABOVE + ROWS_BELOW

# Marks in cell coordinates. x 0..4, y negative above the cell, y 7..8 below it.
MARKS = {
    "acute":      [(2, -2), (2, -1), (3, -1)],
    "grave":      [(3, -2), (2, -1), (2, -2)],
    "dieresis":   [(1, -1), (3, -1)],
    "dot":        [(2, -1)],
    "ring":       [(1, -1), (2, -1), (1, -2), (2, -2)],
    "circumflex": [(2, -2), (1, -1), (3, -1)],
    "tilde":      [(1, -1), (2, -1), (3, -2)],
    "ogonek":     [(3, 7), (4, 8)],
    "cedilla":    [(2, 7), (1, 8)],
}
# Strokes drawn through a letter whose shape already carries the right form.
BARS = {
    "l": [(0, 5), (1, 4), (2, 3), (3, 2)],
    "L": [(0, 3), (1, 2), (2, 1), (3, 1)],
}

# codepoint: (base letter, mark, drop_top_rows)
# drop_top_rows removes the dot from 'i' before an accent goes above it.
GLYPHS = {
    # Polish
    0x0104: ("A", "ogonek", 0),   0x0105: ("a", "ogonek", 0),
    0x0106: ("C", "acute", 0),    0x0107: ("c", "acute", 0),
    0x0118: ("E", "ogonek", 0),   0x0119: ("e", "ogonek", 0),
    0x0141: ("L", "bar", 0),      0x0142: ("l", "bar", 0),
    0x0143: ("N", "acute", 0),    0x0144: ("n", "acute", 0),
    0x00D3: ("O", "acute", 0),    0x00F3: ("o", "acute", 0),
    0x015A: ("S", "acute", 0),    0x015B: ("s", "acute", 0),
    0x0179: ("Z", "acute", 0),    0x017A: ("z", "acute", 0),
    0x017B: ("Z", "dot", 0),      0x017C: ("z", "dot", 0),
    # German
    0x00C4: ("A", "dieresis", 0), 0x00E4: ("a", "dieresis", 0),
    0x00D6: ("O", "dieresis", 0), 0x00F6: ("o", "dieresis", 0),
    0x00DC: ("U", "dieresis", 0), 0x00FC: ("u", "dieresis", 0),
    0x00DF: ("s", "sharp", 0),
    # Spanish and French
    0x00C1: ("A", "acute", 0),    0x00E1: ("a", "acute", 0),
    0x00C9: ("E", "acute", 0),    0x00E9: ("e", "acute", 0),
    0x00CD: ("I", "acute", 0),    0x00ED: ("i", "acute", 1),
    0x00DA: ("U", "acute", 0),    0x00FA: ("u", "acute", 0),
    0x00D1: ("N", "tilde", 0),    0x00F1: ("n", "tilde", 0),
    0x00C0: ("A", "grave", 0),    0x00E0: ("a", "grave", 0),
    0x00C8: ("E", "grave", 0),    0x00E8: ("e", "grave", 0),
    0x00D9: ("U", "grave", 0),    0x00F9: ("u", "grave", 0),
    0x00C2: ("A", "circumflex", 0), 0x00E2: ("a", "circumflex", 0),
    0x00CA: ("E", "circumflex", 0), 0x00EA: ("e", "circumflex", 0),
    0x00CE: ("I", "circumflex", 0), 0x00EE: ("i", "circumflex", 1),
    0x00D4: ("O", "circumflex", 0), 0x00F4: ("o", "circumflex", 0),
    0x00DB: ("U", "circumflex", 0), 0x00FB: ("u", "circumflex", 0),
    0x00C7: ("C", "cedilla", 0),  0x00E7: ("c", "cedilla", 0),
}


def load_font():
    data = open(FONT_FILE, "rb").read()
    if len(data) < 256 * 5:
        raise SystemExit(f"{FONT_FILE} is not a 256-glyph 5x7 font")

    def columns(ch):
        i = ord(ch) * 5
        return list(data[i:i + 5])

    return columns


def compose(columns, base, mark, drop_top_rows):
    grid = [[0] * 5 for _ in range(GLYPH_ROWS)]
    for x, col in enumerate(columns(base)):
        for y in range(drop_top_rows, 8):
            if (col >> y) & 1:
                grid[y + ROWS_ABOVE][x] = 1
    if mark == "bar":
        for x, y in BARS[base]:
            grid[y + ROWS_ABOVE][x] = 1
    elif mark == "sharp":
        # The German sharp s: the font's s is 5 rows tall, the letter has an
        # ascender, so add one to the left stroke above the bowl.
        grid[0 + ROWS_ABOVE][0] = 1
        grid[1 + ROWS_ABOVE][0] = 1
        grid[1 + ROWS_ABOVE][1] = 1
    else:
        for x, y in MARKS[mark]:
            grid[y + ROWS_ABOVE][x] = 1
    return grid


def render(glyphs):
    names = {
        0x0104: "A ogonek", 0x0105: "a ogonek", 0x0106: "C acute", 0x0107: "c acute",
        0x0118: "E ogonek", 0x0119: "e ogonek", 0x0141: "L stroke", 0x0142: "l stroke",
        0x0143: "N acute", 0x0144: "n acute", 0x00D3: "O acute", 0x00F3: "o acute",
        0x015A: "S acute", 0x015B: "s acute", 0x0179: "Z acute", 0x017A: "z acute",
        0x017B: "Z dot", 0x017C: "z dot",
    }
    out = [
        "// Generated by tools/gen_glyphs.py — do not edit by hand.",
        "//",
        "// The panel font is 5x7 ASCII. These are the accented letters PocketChat",
        "// needs for Polish, German, Spanish and French, built from the same base",
        "// shapes so they sit on the baseline and keep the 6 px advance of the font.",
        "//",
        f"// A glyph spans rows -{ROWS_ABOVE}..{7 + ROWS_BELOW} of the text cell: the mark above a",
        "// capital and the tail below a descender both have to live somewhere.",
        "#pragma once",
        "#include <stdint.h>",
        "",
        f"static constexpr int GLYPH_ROWS = {GLYPH_ROWS};",
        f"static constexpr int GLYPH_ROWS_ABOVE = {ROWS_ABOVE};",
        f"static constexpr int GLYPH_ROWS_BELOW = {ROWS_BELOW};",
        "",
        "struct AccentedGlyph {",
        "  uint32_t codepoint;",
        "  // One byte per row, bit 0 = leftmost column. Bits 5..7 are unused.",
        "  uint8_t rows[GLYPH_ROWS];",
        "};",
        "",
        "static const AccentedGlyph ACCENTED_GLYPHS[] = {",
    ]
    for cp in sorted(glyphs):
        packed = []
        for row in glyphs[cp]:
            v = 0
            for x, bit in enumerate(row):
                if bit:
                    v |= 1 << x
            packed.append(v)
        comment = names.get(cp, "")
        entry = "  {0x%04X, {%s}}," % (cp, ", ".join("0x%02X" % v for v in packed))
        if comment:
            entry += "  // " + comment
        out.append(entry)
    out += [
        "};",
        "static constexpr int ACCENTED_GLYPH_COUNT =",
        "    sizeof(ACCENTED_GLYPHS) / sizeof(ACCENTED_GLYPHS[0]);",
        "",
    ]
    return "\n".join(out)


def build():
    columns = load_font()
    return {cp: compose(columns, base, mark, drop)
            for cp, (base, mark, drop) in GLYPHS.items()}


def main():
    text = render(build())
    if "--check" in sys.argv:
        current = open(TARGET, encoding="utf-8").read() if os.path.exists(TARGET) else ""
        if current != text:
            raise SystemExit(f"{TARGET} is stale — run tools/gen_glyphs.py")
        print(f"{TARGET} is up to date")
        return
    open(TARGET, "w", encoding="utf-8").write(text)
    print(f"wrote {TARGET}: {len(GLYPHS)} glyphs, {GLYPH_ROWS} rows each")


if __name__ == "__main__":
    main()
