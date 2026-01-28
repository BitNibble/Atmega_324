import math

# Star parameters
SIZE = 42           # width/height
POINTS = 5          # 5-pointed star

# Initialize a 36x36 0-bit array
bitmap = [[0 for _ in range(SIZE)] for _ in range(SIZE)]

# Center
cx = SIZE // 2
cy = SIZE // 2
r_outer = SIZE // 2 - 1
r_inner = int(r_outer * 0.382)  # inner radius ~ golden ratio

# Generate star vertices (outer, inner alternately)
vertices = []
for i in range(POINTS * 2):
    angle = math.pi/2 + i * math.pi / POINTS
    r = r_outer if i % 2 == 0 else r_inner
    x = cx + int(round(math.cos(angle) * r))
    y = cy - int(round(math.sin(angle) * r))
    vertices.append((x, y))

# Triangle filling function using barycentric coordinates
def fill_triangle(p0, p1, p2):
    # Bounding box
    min_x = max(min(p0[0], p1[0], p2[0], SIZE-1), 0)
    max_x = min(max(p0[0], p1[0], p2[0], 0), SIZE-1)
    min_y = max(min(p0[1], p1[1], p2[1], SIZE-1), 0)
    max_y = min(max(p0[1], p1[1], p2[1], 0), SIZE-1)

    for y in range(min_y, max_y+1):
        for x in range(min_x, max_x+1):
            # Barycentric coordinates
            detT = (p1[1]-p2[1])*(p0[0]-p2[0]) + (p2[0]-p1[0])*(p0[1]-p2[1])
            if detT == 0:
                continue
            a = ((p1[1]-p2[1])*(x - p2[0]) + (p2[0]-p1[0])*(y - p2[1])) / detT
            b = ((p2[1]-p0[1])*(x - p2[0]) + (p0[0]-p2[0])*(y - p2[1])) / detT
            c = 1 - a - b
            if 0 <= a <= 1 and 0 <= b <= 1 and 0 <= c <= 1:
                bitmap[y][x] = 1

# Decompose star into 10 triangles (center + two consecutive points)
for i in range(len(vertices)):
    p0 = (cx, cy)
    p1 = vertices[i]
    p2 = vertices[(i+1) % len(vertices)]
    fill_triangle(p0, p1, p2)

# Convert to C PROGMEM array (MSB first)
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
with open("five_point_star_filled.txt", "w") as f:
    f.write(f"const uint8_t star36x36_filled[{len(c_array)}] PROGMEM = {{\n")
    for i, byte in enumerate(c_array):
        f.write(f"0x{byte:02X},")
        if (i+1) % 12 == 0:
            f.write("\n")
    f.write("\n};\n")

print("five_point_star_filled.txt generated successfully!")

