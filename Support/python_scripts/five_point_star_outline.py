import math

# Star parameters
SIZE = 36           # total width/height
POINTS = 5          # 5-pointed star

# Initialize a 36x36 0-bit array
bitmap = [[0 for _ in range(SIZE)] for _ in range(SIZE)]

# Center
cx = SIZE // 2
cy = SIZE // 2
r_outer = SIZE // 2 - 1
r_inner = int(r_outer * 0.382)  # golden ratio-ish for inner points

# Generate star points (x, y)
vertices = []
for i in range(POINTS * 2):
    angle = math.pi/2 + i * math.pi / POINTS  # start pointing up
    r = r_outer if i % 2 == 0 else r_inner
    x = cx + int(round(math.cos(angle) * r))
    y = cy - int(round(math.sin(angle) * r))  # inverted y for row
    vertices.append((x, y))

# Simple line-drawing function for 1-bit bitmap
def draw_line(x0, y0, x1, y1):
    dx = abs(x1 - x0)
    sx = 1 if x0 < x1 else -1
    dy = -abs(y1 - y0)
    sy = 1 if y0 < y1 else -1
    err = dx + dy
    while True:
        if 0 <= x0 < SIZE and 0 <= y0 < SIZE:
            bitmap[y0][x0] = 1
        if x0 == x1 and y0 == y1:
            break
        e2 = 2*err
        if e2 >= dy:
            err += dy
            x0 += sx
        if e2 <= dx:
            err += dx
            y0 += sy

# Connect star vertices
for i in range(len(vertices)):
    x0, y0 = vertices[i]
    x1, y1 = vertices[(i+1) % len(vertices)]
    draw_line(x0, y0, x1, y1)

# Convert to C PROGMEM array (MSB first per byte)
bytes_per_row = (SIZE + 7) // 8
c_array = []

for y in range(SIZE):
    for b in range(bytes_per_row):
        val = 0
        for bit in range(8):
            x = b*8 + bit
            if x < SIZE and bitmap[y][x]:
                val |= (1 << (7 - bit))  # MSB first
        c_array.append(val)

# Write to file
with open("five_point_star.txt", "w") as f:
    f.write(f"const uint8_t star36x36[{len(c_array)}] PROGMEM = {{\n")
    for i, byte in enumerate(c_array):
        f.write(f"0x{byte:02X},")
        if (i+1) % 12 == 0:
            f.write("\n")
    f.write("\n};\n")

print("five_point_star.txt generated successfully!")

