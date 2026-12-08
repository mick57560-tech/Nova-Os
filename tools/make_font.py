#!/usr/bin/env python3
"""Génère la police 8x16 intégrée au noyau (kernel/font8x16.c) à partir de
DejaVu Sans Mono (licence libre Bitstream Vera / DejaVu), dans l'ordre de la
page de codes 437, plus « È » (0x9E) et « œ » (0x9F) comme la police VGA retouchée.
Utilisée quand il n'y a pas de police VGA à lire (démarrage UEFI)."""
import sys
from PIL import Image, ImageDraw, ImageFont

TTF = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
cp437 = bytes(range(256)).decode("cp437")
chars = list(cp437)
chars[0] = " "
# 0x01-0x1F et 0x7F : symboles de la page 437 (et non des caractères de contrôle)
for i, c in enumerate("☺☻♥♦♣♠•◘○◙♂♀♪♫☼►◄↕‼¶§▬↨↑↓→←∟↔▲▼", start=1):
    chars[i] = c
chars[0x7F] = "⌂"
chars[0x9E] = "È"
chars[0x9F] = "œ"

font = ImageFont.truetype(TTF, 14, layout_engine=ImageFont.Layout.BASIC)
asc, desc = font.getmetrics()
glyphs = []
for ch in chars:
    img = Image.new("L", (8, 16), 0)
    d = ImageDraw.Draw(img)
    w = font.getlength(ch)
    y = 16 - (asc + desc)
    top = font.getbbox(ch)[1] + y                  # haut réel du dessin (accent des majuscules)
    if top < 0:
        y -= top                                   # on le redescend dans la case de 16 pixels
    d.text(((8 - w) / 2, y), ch, font=font, fill=255)
    rows = []
    for y in range(16):
        b = 0
        for x in range(8):
            if img.getpixel((x, y)) >= 110:
                b |= 0x80 >> x
        rows.append(b)
    glyphs.append(rows)
# É et È : le « E » normal (même hauteur que les autres lettres) + un accent dessiné
# dans les lignes libres au-dessus de lui
E = glyphs[ord("E")]
top = next(i for i, b in enumerate(E) if b)
for code, accent in ((0x90, (0x0C, 0x18)), (0x9E, (0x30, 0x18))):     # aigu, grave
    g = list(E)
    for k, b in enumerate(accent):
        r = top - 2 - (len(accent) - 1 - k) if top >= 3 else k
        if 0 <= r < top: g[r] = b
    glyphs[code] = g
# les caractères de dessin de cadres doivent toucher les bords : on garde ceux de DejaVu tels quels

out = sys.argv[1] if len(sys.argv) > 1 else "kernel/font8x16.c"
with open(out, "w") as f:
    f.write("/* Police 8x16 générée par tools/make_font.py depuis DejaVu Sans Mono (licence libre). */\n")
    f.write('#include "hermes.h"\n\nconst u8 builtin_font[256 * 16] = {\n')
    for i, g in enumerate(glyphs):
        f.write("    " + ", ".join(f"0x{b:02x}" for b in g) + f",  /* {i:02x} */\n")
    f.write("};\n")
# aperçu
prev = Image.new("L", (32 * 9, 8 * 17), 0)
for i, g in enumerate(glyphs):
    for y, b in enumerate(g):
        for x in range(8):
            if b & (0x80 >> x):
                prev.putpixel(((i % 32) * 9 + x, (i // 32) * 17 + y), 255)
prev.resize((prev.width * 3, prev.height * 3), Image.NEAREST).save(sys.argv[2] if len(sys.argv) > 2 else "/dev/null", "PNG")
