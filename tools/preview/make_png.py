"""Combine the PPM previews into one contact sheet PNG (no Pillow needed)."""
import glob, struct, sys, zlib

prefix = sys.argv[1] if len(sys.argv) > 1 else "build/preview"
files = sorted(glob.glob(prefix + "-*.ppm"))
if not files:
    sys.exit("no previews found")

def read_ppm(path):
    data = open(path, "rb").read()
    parts = data.split(b"\n", 3)
    w, h = map(int, parts[1].split())
    return w, h, parts[3]

images = [read_ppm(f) for f in files]
cols = 3
cell = 360
rows = (len(images) + cols - 1) // cols
W, H = cols * cell, rows * cell
raw = bytearray(b"\x00" * 0)
canvas = [bytearray([40, 40, 40] * W) for _ in range(H)]
for idx, (w, h, pix) in enumerate(images):
    ox, oy = (idx % cols) * cell, (idx // cols) * cell
    for y in range(h):
        canvas[oy + y][ox * 3:(ox + w) * 3] = pix[y * w * 3:(y + 1) * w * 3]
body = b"".join(b"\x00" + bytes(row) for row in canvas)

def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(body, 9)) + chunk(b"IEND", b"")
out = prefix + "-sheet.png"
open(out, "wb").write(png)
print("wrote", out, f"({len(files)} images)")
