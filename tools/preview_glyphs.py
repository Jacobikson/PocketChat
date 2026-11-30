#!/usr/bin/env python3
"""Draw src/glyphs.h as the panel would, with the real 5x7 base letters.

    python3 tools/preview_glyphs.py out.png [--theme dark|light] [--size 3]

The point is to judge the marks by eye before flashing: a diacritic that touches
the letter, an ogonek that does not reach the baseline, or a capital whose mark
runs off the top of the cell all show up here and nowhere else.
"""
import argparse, re, sys

BLACK, INK, MUTED = (9, 12, 17), (255, 255, 255), (150, 150, 160)
LIGHT_BG, LIGHT_INK, LIGHT_MUTED = (255, 253, 240), (0, 0, 0), (100, 100, 110)

SAMPLES = [
    "Zażółć gęślą jaźń",
    "ĄĆĘŁŃÓŚŹŻ ąćęłńóśźż",
    "POKÓJ PUBLICZNY / USTAWIENIA",
    "Grüße aus München, schön",
    "Español: mañana, corazón",
    "Français : élève, garçon, où",
]


def load_glyphs(path):
    text = open(path, encoding="utf-8").read()
    glyphs = {}
    for m in re.finditer(r"\{0x([0-9A-F]{4}), \{([^}]*)\}\}", text):
        cp = int(m.group(1), 16)
        rows = [int(v, 16) for v in re.findall(r"0x([0-9A-F]{2})", m.group(2))]
        glyphs[cp] = rows
    return glyphs


def load_base(path):
    data = open(path, "rb").read()

    def glyph(ch):
        i = ord(ch) * 5
        return [data[i + c] for c in range(5)]

    return glyph


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--theme", default="dark", choices=["dark", "light"])
    ap.add_argument("--size", type=int, default=3)
    args = ap.parse_args()

    from PIL import Image, ImageDraw

    glyphs = load_glyphs("src/glyphs.h")
    base = load_base("tools/font5x7.bin")
    bg, ink, muted = (BLACK, INK, MUTED) if args.theme == "dark" else (LIGHT_BG, LIGHT_INK, LIGHT_MUTED)

    s = args.size
    line_h = 8 * s
    pad = 8 * s
    width = max(len(t) for t in SAMPLES) * 6 * s + pad * 2
    height = len(SAMPLES) * (line_h + 5 * s) + pad * 2
    img = Image.new("RGB", (width, height), bg)
    d = ImageDraw.Draw(img)

    for row, sample in enumerate(SAMPLES):
        x0, y0 = pad, pad + row * (line_h + 5 * s)
        # baseline guides: the cell is 8 rows tall, columns advance 6 px
        d.line([(x0, y0), (x0, y0 + line_h)], fill=(60, 60, 70) if args.theme == "dark" else (220, 220, 210))
        cx = x0
        for ch in sample:
            cp = ord(ch)
            if cp in glyphs:
                rows = glyphs[cp]
                for ry, bits in enumerate(rows):
                    y = y0 + (ry - 2) * s
                    for bit in range(6):
                        if bits & (1 << bit):
                            d.rectangle([cx + bit * s, y, cx + bit * s + s - 1, y + s - 1], fill=ink)
            else:
                cols = base(ch) if cp < 128 else [0x7C, 0x04, 0x18, 0x20, 0x7C]
                for c, col in enumerate(cols):
                    for r in range(8):
                        if col & (1 << r):
                            d.rectangle([cx + c * s, y0 + r * s, cx + c * s + s - 1, y0 + r * s + s - 1], fill=ink)
            cx += 6 * s
    img.save(args.out)
    print(f"wrote {args.out} ({img.width}x{img.height})")


if __name__ == "__main__":
    main()
