#!/usr/bin/env python3
"""Generuje bitmapową czcionkę 6x11 (ASCII 32..126) z TTF do pliku C.
uzycie: genfont.py <font.ttf> <wyjscie.h>"""
import sys
from PIL import Image, ImageDraw, ImageFont
W, H, SIZE = 6, 11, 10
f = ImageFont.truetype(sys.argv[1], SIZE)
out = ["/* wygenerowane przez tools/genfont.py z Liberation Mono (SIL OFL 1.1) */",
       "#pragma once", "#include <stdint.h>",
       f"#define FONT_W {W}", f"#define FONT_H {H}",
       "static const uint8_t font6x11[95][FONT_H] = {"]
for c in range(32, 127):
    g = Image.new("L", (W, H), 0)
    ImageDraw.Draw(g).text((0, 0), chr(c), font=f, fill=255)
    rows = []
    for y in range(H):
        bits = 0
        for x in range(W):
            if g.getpixel((x, y)) > 100: bits |= 0x80 >> x
        rows.append(f"0x{bits:02x}")
    out.append(f"    {{{','.join(rows)}}}, /* {chr(c) if c != 92 else 'backslash'} */")
out.append("};")
open(sys.argv[2], "w").write("\n".join(out) + "\n")
