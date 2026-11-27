#!/usr/bin/env python3
"""uifind.py <canvas.png> <buffer_w> <buffer_h>
Imprime: blobs laranja (PLAY NOW), palavras OCR com coords de GUEST (0..buffer) e
um mapa ASCII grosseiro. Usa o buffer do canvas como sistema de coordenadas do guest.
"""
import sys, subprocess, collections
from PIL import Image

path = sys.argv[1]
bw = int(sys.argv[2]) if len(sys.argv) > 2 else 800
bh = int(sys.argv[3]) if len(sys.argv) > 3 else 600

im = Image.open(path).convert("RGB")
W, H = im.size
px = im.load()
sx, sy = bw / W, bh / H
print(f"# {path} page={W}x{H} guestbuf={bw}x{bh} scale=({sx:.4f},{sy:.4f})")


def gx(x): return x * sx
def gy(y): return y * sy


def is_orange(r, g, b):
    return r > 150 and 50 < g < 175 and b < 105 and (r - b) > 65


# orange blobs, coarse
cells = collections.Counter()
for y in range(0, H, 3):
    for x in range(0, W, 3):
        r, g, b = px[x, y]
        if is_orange(r, g, b):
            cells[(x // 24, y // 24)] += 1
tot = sum(cells.values())
print(f"# orange px ~{tot}")
for (cx, cy), c in cells.most_common(14):
    if c < 12:
        break
    print(f"  orange blob page=({cx*24}-{cx*24+24},{cy*24}-{cy*24+24}) guest=({gx(cx*24):.0f}-{gx(cx*24+24):.0f},{gy(cy*24):.0f}-{gy(cy*24+24):.0f}) n={c}")

# OCR
tsv = subprocess.run(["tesseract", path, "-", "--psm", "11", "tsv"],
                     capture_output=True, text=True).stdout
print("# OCR words (guest coords of bbox center):")
for line in tsv.splitlines()[1:]:
    f = line.split("\t")
    if len(f) < 12:
        continue
    txt = f[11].strip()
    if not txt or f[10] == "-1":
        continue
    try:
        conf = float(f[10])
    except ValueError:
        continue
    if conf < 40:
        continue
    x, y, w, h = int(f[6]), int(f[7]), int(f[8]), int(f[9])
    cxg, cyg = gx(x + w / 2), gy(y + h / 2)
    print(f"  '{txt}' page=({x},{y},{w}x{h}) guest_center=({cxg:.0f},{cyg:.0f}) conf={conf:.0f}")
