"""Writes res/pixelquest.ico: a pixel-art light crystal, PNG-in-ICO, stdlib only."""
import struct, zlib, os

def crystal(n):
    s = n / 32.0
    px = [[(0, 0, 0, 0)] * n for _ in range(n)]
    for y in range(n):
        for x in range(n):
            u, v = (x + 0.5) / s, (y + 0.5) / s
            # rounded dark-violet backdrop
            dx, dy = abs(u - 16), abs(v - 16)
            if max(dx, dy) < 15 and (dx - 11) ** 2 + (dy - 11) ** 2 < 17 or max(dx, dy) < 11 or (dx < 15 and dy < 11) or (dy < 15 and dx < 11):
                g = int(40 + 30 * (1 - v / 32))
                px[y][x] = (g // 2, g // 3, g, 255)
            # diamond crystal
            cy = 16
            if abs(u - 16) / 8 + abs(v - cy) / 13 <= 1:
                left = u < 16
                top = v < cy - 2
                base = (120, 230, 255) if left else (60, 160, 230)
                if top: base = tuple(min(255, c + 50) for c in base)
                if abs(u - 16) / 8 + abs(v - cy) / 13 > 0.86: base = (20, 40, 90)
                px[y][x] = base + (255,)
            if abs(u - 13) < 1 and 7 < v < 12: px[y][x] = (255, 255, 255, 255)
    return px

def png(px):
    n = len(px)
    raw = b''.join(b'\x00' + bytes(c for p in row for c in p) for row in px)
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', n, n, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b'')

sizes = [16, 32, 48, 256]
imgs = [png(crystal(n)) for n in sizes]
out = struct.pack('<HHH', 0, 1, len(sizes))
off = 6 + 16 * len(sizes)
for n, d in zip(sizes, imgs):
    out += struct.pack('<BBBBHHII', n % 256, n % 256, 0, 0, 1, 32, len(d), off); off += len(d)
os.makedirs('res', exist_ok=True)
open('res/pixelquest.ico', 'wb').write(out + b''.join(imgs))
