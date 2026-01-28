from PIL import Image, ImageDraw, ImageFont

FONT_PATH = "DejaVuSansMono.ttf"
FONT_SIZE = 24
FIRST = 32
LAST  = 126
GLYPH_W = 24
GLYPH_H = 24
Y_SHIFT = -3

font = ImageFont.truetype(FONT_PATH, FONT_SIZE)

def render_char(c):
    img = Image.new("1", (GLYPH_W, GLYPH_H), 0)
    d = ImageDraw.Draw(img)
    d.text((0, Y_SHIFT), c, 1, font=font)

    rows = []
    for y in range(GLYPH_H):
        row = 0
        for x in range(GLYPH_W):
            row = (row << 1) | img.getpixel((x, y))
        rows.append(row)
    return rows

with open("font24x24.txt", "w") as f:
    f.write("#pragma once\n#include <avr/pgmspace.h>\n\n")
    f.write("const uint8_t font24x24[] PROGMEM = {\n")

    for c in range(FIRST, LAST + 1):
        rows = render_char(chr(c))
        f.write(f"  // '{chr(c)}' 0x{c:02X}\n")
        for r in rows:
            f.write(
                f"  0x{(r>>16)&0xFF:02X}, "
                f"0x{(r>>8)&0xFF:02X}, "
                f"0x{r&0xFF:02X},\n"
            )

    f.write("};\n")

