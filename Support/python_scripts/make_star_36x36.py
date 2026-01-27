import math

W = 36
H = 36

# Colors (RGB565)
GOLD = 0xFD20
TRANSPARENT = 0x0001  # skipped by dump function

cx = W // 2
cy = H // 2

outer_r = 16
inner_r = 7
points = 5

# Create buffer
img = [[TRANSPARENT for _ in range(W)] for _ in range(H)]

# Star vertices
vertices = []
for i in range(points * 2):
    angle = i * math.pi / points - math.pi / 2
    r = outer_r if i % 2 == 0 else inner_r
    x = cx + r * math.cos(angle)
    y = cy + r * math.sin(angle)
    vertices.append((x, y))

def inside_polygon(x, y, poly):
    inside = False
    j = len(poly) - 1
    for i in range(len(poly)):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if ((yi > y) != (yj > y)) and \
           (x < (xj - xi) * (y - yi) / (yj - yi + 1e-6) + xi):
            inside = not inside
        j = i
    return inside

# Rasterize star
for y in range(H):
    for x in range(W):
        if inside_polygon(x + 0.5, y + 0.5, vertices):
            img[y][x] = GOLD

# Write C array to file
with open("star36x36.txt", "w") as f:
    f.write("const uint16_t star36x36[36][36] = {\n")
    for row in img:
        f.write("    { " + ", ".join(f"0x{px:04X}" for px in row) + " },\n")
    f.write("};\n")

print("star36x36.txt generated successfully")

