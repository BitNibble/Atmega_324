from PIL import Image, ImageDraw, ImageFont

# ---------------- CONFIG ----------------
#FONT_FILE   = "arial.ttf"
FONT_FILE   = "DejaVuSansMono.ttf"
FONT_SIZE   = 16
FIRST_CHAR  = 32
LAST_CHAR   = 126
Y_TWEAK = 1
OUTPUT_FILE = "font16x16.txt"
# ---------------------------------------

font = ImageFont.truetype(FONT_FILE, FONT_SIZE)
ascent, descent = font.getmetrics()
baseline_y = ascent   # baseline reference

with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
    f.write('#include <avr/pgmspace.h>\n\n')
    f.write('const uint16_t PROGMEM font16x16[] = {\n\n')

    for ch in range(FIRST_CHAR, LAST_CHAR + 1):
        c = chr(ch)

        img = Image.new("1", (16, 16), 0)
        draw = ImageDraw.Draw(img)

        bbox = draw.textbbox((0, 0), c, font=font)
        if bbox:
            w = bbox[2] - bbox[0]

            # horizontal centering only
            #x = (16 - w) // 2 - bbox[0]
            
            # left-justified
            x = -bbox[0]


            # baseline-aligned Y
            y = baseline_y - bbox[3] - Y_TWEAK

            draw.text((x, y), c, font=font, fill=1)

        f.write(f"    // '{c}' ({ch})\n")

        for row in range(16):
            bits = 0
            for col in range(16):
                if img.getpixel((col, row)):
                    bits |= (1 << (15 - col))
            f.write(f"    0x{bits:04X},")

        f.write("\n")

    f.write("};\n")

print(f"Font written to {OUTPUT_FILE}")

