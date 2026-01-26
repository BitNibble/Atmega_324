#!/usr/bin/env python3
# -*- coding: utf-8 -*-

from PIL import Image, ImageFont, ImageDraw
import argparse

Y_TWEAK = 1

def generate_font_8x12(font_file, output_file, first_char=32, last_char=126, cell_width=8, cell_height=12):
    """
    Generate 8x12 PROGMEM font with horizontal centering of each character.
    Each char occupies a fixed 8x12 block. Vertical baseline alignment is kept.
    """
    font = ImageFont.truetype(font_file, 12)  # Font size 12 pixels
    lines = []

    for c in range(first_char, last_char + 1):
        char = chr(c)
        img = Image.new("1", (cell_width, cell_height), 0)
        draw = ImageDraw.Draw(img)

        # Measure character width
        bbox = draw.textbbox((0, 0), char, font=font)
        w = bbox[2] - bbox[0]

        # Horizontal centering
        x_offset = (cell_width - w) // 2
        y_offset = - Y_TWEAK  # baseline at top (no vertical centering)

        draw.text((x_offset, y_offset), char, font=font, fill=1)

        # Convert image to bytes (8 pixels per row, left to right)
        bitmap = []
        for row in range(cell_height):
            byte = 0
            for col in range(cell_width):
                bit = img.getpixel((col, row))
                byte = (byte << 1) | bit
            bitmap.append(byte)

        byte_line = ", ".join(f"0x{b:02X}" for b in bitmap)
        lines.append(f"// '{char}' ({c})\n{byte_line}")

    with open(output_file, "w") as f:
        f.write("// Generated PROGMEM 8x12 font\n")
        f.write(f"const uint8_t PROGMEM font8x12[] = {{\n")
        f.write(",\n".join(lines))
        f.write("\n};\n")

    print(f"8x12 font generated in {output_file}, chars {first_char}-{last_char}")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Generate 8x12 PROGMEM font with horizontal centering")
    parser.add_argument("--font-file", required=True, help="TTF font file")
    parser.add_argument("--output", required=True, help="Output file")
    args = parser.parse_args()

    generate_font_8x12(args.font_file, args.output)

