#!/usr/bin/env python3
"""Conta cores distintas (24-bit) de um PNG e resume o histograma.
uso: ncolors.py a.png [b.png ...]"""
import sys
from PIL import Image

for p in sys.argv[1:]:
    im = Image.open(p).convert('RGB')
    cols = im.getcolors(maxcolors=1 << 24) or []
    n = len(cols)
    tot = im.size[0] * im.size[1]
    top = sorted(cols, reverse=True)[:5]
    print(f"{p}: {im.size[0]}x{im.size[1]} colors={n} px={tot} top=" +
          ", ".join(f"{c}px {rgb}" for c, rgb in top))
