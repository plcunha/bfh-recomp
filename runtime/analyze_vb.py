#!/usr/bin/env python3
"""card t_2bdeff39: resolve the packed POSITION0 layout from the dumped VBO."""
import struct, sys, collections

path = sys.argv[1] if len(sys.argv) > 1 else "/tmp/vb_400_1.bin"
stride = int(sys.argv[2]) if len(sys.argv) > 2 else 24
data = open(path, "rb").read()
nv = len(data) // stride
print("file", path, "bytes", len(data), "stride", stride, "nv", nv)

def words(i):
    off = i * stride
    return list(struct.unpack_from("<6I", data, off))

def f32off(i, o):
    return struct.unpack_from("<f", data, i * stride + o)[0]

print("\n-- first 24 vertices: dwords, bytes, (lo,hi), y@4, f@20 --")
for i in range(min(24, nv)):
    w = words(i)
    b = struct.unpack_from("<4B", data, i * stride)
    print(f"v{i:4d} {w[0]:08x} {w[1]:08x} {w[2]:08x} {w[3]:08x} {w[4]:08x} {w[5]:08x}"
          f" | b={b} lo={w[0]&0xffff:5d} hi={w[0]>>16:5d} y={f32off(i,4):12.4f} f20={f32off(i,20):10.4g}")

print("\n-- candidates: ranges + consecutive-delta structure --")
CANDS = {
    "A  lo,hi            ": lambda w, b: (float(w[0] & 0xffff), float(w[0] >> 16)),
    "B  b1+b0/256, b2+b3/256": lambda w, b: (b[1] + b[0] / 256.0, b[2] + b[3] / 256.0),
    "C  lo/256, hi/256   ": lambda w, b: ((w[0] & 0xffff) / 256.0, (w[0] >> 16) / 256.0),
    "D  lo/256, hi       ": lambda w, b: ((w[0] & 0xffff) / 256.0, float(w[0] >> 16)),
    "E  b1, b2           ": lambda w, b: (float(b[1]), float(b[2])),
    "F  b1+b0/256, b3+b2/256": lambda w, b: (b[1] + b[0] / 256.0, b[3] + b[2] / 256.0),
}
for name, fn in CANDS.items():
    pts = []
    for i in range(nv):
        w = words(i)
        b = struct.unpack_from("<4B", data, i * stride)
        pts.append(fn(w, b))
    xs = [p[0] for p in pts]; zs = [p[1] for p in pts]
    usx = len(set(xs)); usz = len(set(zs))
    # consecutive deltas
    dx = collections.Counter(round(pts[i+1][0]-pts[i][0], 5) for i in range(nv-1))
    dz = collections.Counter(round(pts[i+1][1]-pts[i][1], 5) for i in range(nv-1))
    print(f"{name}: x[{min(xs):.4g}..{max(xs):.4g}] ux={usx} z[{min(zs):.4g}..{max(zs):.4g}] uz={usz}")
    print(f"    top dx {dx.most_common(4)}  top dz {dz.most_common(4)}")

print("\n-- y@4 (float) stats under 3 scales --")
ys = [f32off(i, 4) for i in range(nv)]
print(f"y raw [{min(ys):.6g}..{max(ys):.6g}] uniq={len(set(ys))} span={max(ys)-min(ys):.6g}")
print(f"y/256 [{min(ys)/256:.4f}..{max(ys)/256:.4f}] span={(max(ys)-min(ys))/256:.4f}")
print("\n-- per-dword byte-plane ranges (which bytes carry the grid) --")
for byte in range(stride):
    vals = collections.Counter(data[i * stride + byte] for i in range(nv))
    print(f"byte{byte:2d}: {len(vals):3d} distinct, min={min(vals)} max={max(vals)} top={vals.most_common(3)}")

print("\n-- dword 5 (offset 20) sanity --")
c = collections.Counter(words(i)[5] for i in range(nv))
print("dword5 distinct", len(c), c.most_common(3))
