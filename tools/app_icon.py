"""Draws the Pixel Quest app icon (a light crystal over a night sky) as 32x32 pixel art and
scales it up without smoothing. Usage: python3 tools/app_icon.py <size> <out.png|out.jpg>"""
import sys
from PIL import Image

W = 32
img = Image.new("RGB", (W, W))
px = img.load()
for y in range(W):
    for x in range(W):
        t = y / (W - 1)
        px[x, y] = (int(22 + 30 * t), int(12 + 10 * t), int(48 + 40 * t))
# stars
for (x, y) in [(3, 4), (27, 3), (6, 14), (25, 12), (12, 2), (29, 22), (2, 24)]:
    px[x, y] = (220, 220, 255)
# ground
for y in range(26, W):
    for x in range(W):
        px[x, y] = (40, 110, 60) if y == 26 else (70, 48, 40)
# crystal: a diamond with light and dark halves
cx, top, mid, bot = 16, 4, 13, 24
for y in range(top, bot + 1):
    half = (y - top) * 7 // (mid - top) if y <= mid else (bot - y) * 7 // (bot - mid)
    for x in range(cx - half, cx + half + 1):
        light = x < cx
        edge = x in (cx - half, cx + half)
        c = (255, 246, 200) if edge else ((140, 240, 255) if light else (80, 170, 230))
        px[x, y] = c
# glow
for (x, y) in [(cx - 9, mid), (cx + 9, mid), (cx, top - 2), (cx, bot + 1)]:
    if 0 <= y < W:
        px[x, y] = (255, 240, 150)

size = int(sys.argv[1])
out = sys.argv[2]
big = img.resize((size, size), Image.NEAREST)
if out.lower().endswith((".jpg", ".jpeg")):
    big.save(out, quality=95)
else:
    big.save(out)
