#!/usr/bin/env python3
"""Conta cores distintas de um PNG 8-bit RGB/RGBA usando so zlib (sem PIL)."""
import sys, zlib, struct

def read_png(path):
    d = open(path, 'rb').read()
    assert d[:8] == b'\x89PNG\r\n\x1a\n'
    i = 8; idat = b''; w = h = bd = ct = None
    while i < len(d):
        ln = struct.unpack_from('>I', d, i)[0]; typ = d[i+4:i+8]; data = d[i+8:i+8+ln]
        if typ == b'IHDR':
            w, h, bd, ct = struct.unpack('>IIBB', data[:10])
        elif typ == b'IDAT':
            idat += data
        elif typ == b'IEND':
            break
        i += 12 + ln
    raw = zlib.decompress(idat)
    ch = {0:1, 2:3, 3:1, 4:2, 6:4}[ct]
    bpp = ch * (bd // 8)
    stride = w * bpp
    out = bytearray(h * stride)
    prev = bytearray(stride)
    pos = 0
    for y in range(h):
        f = raw[pos]; pos += 1
        line = bytearray(raw[pos:pos+stride]); pos += stride
        if f == 1:
            for x in range(bpp, stride): line[x] = (line[x] + line[x-bpp]) & 0xff
        elif f == 2:
            for x in range(stride): line[x] = (line[x] + prev[x]) & 0xff
        elif f == 3:
            for x in range(stride):
                a = line[x-bpp] if x >= bpp else 0
                line[x] = (line[x] + ((a + prev[x]) >> 1)) & 0xff
        elif f == 4:
            for x in range(stride):
                a = line[x-bpp] if x >= bpp else 0
                b = prev[x]
                c = prev[x-bpp] if x >= bpp else 0
                p = a + b - c; pa, pb, pc = abs(p-a), abs(p-b), abs(p-c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[x] = (line[x] + pr) & 0xff
        out[y*stride:(y+1)*stride] = line
        prev = line
    return w, h, out, ch

from collections import Counter
for p in sys.argv[1:]:
    w, h, px, ch = read_png(p)
    cnt = Counter()
    dark = 0
    for i in range(0, len(px), ch):
        c = (px[i], px[i+1], px[i+2])
        cnt[c] += 1
        if c[0] + c[1] + c[2] < 60: dark += 1
    n = w*h
    print("%s: %dx%d colors=%d dark=%.1f%% top=%s" % (
        p, w, h, len(cnt), 100.0*dark/n, cnt.most_common(3)))
