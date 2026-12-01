#!/usr/bin/env python3
"""ab_compsrc.py — card t_c5596296.

Tabela da fonte do composite do present 400: tinta/cores/bbox/mean de cada
alvo e do frame composto com cada fonte, no mesmo binario (/tmp/bfh-t927).

Uso: ./ab_compsrc.py [dir]
Espera (nomes fixos, escritos pelos R_TER76/R_TER77):
  /tmp/matchTER77E/rt26_0400.png   alvo 26 (RTIMG=400)
  /tmp/matchTER77E/rt27_0400.png   alvo 27 (RTIMG=400)
  /tmp/matchTER77E/bb_0400.png     back buffer, fonte default (27)
  /tmp/matchTER76B/frame_0400.png  frame com COMPSRC=26
  /tmp/matchTER76C/frame_0400.png  frame com COMPSRC=27 (controle)
"""
import sys
import numpy as np
from PIL import Image, ImageChops


def stats(p):
    a = np.asarray(Image.open(p).convert('RGB')).astype(np.int16)
    ink = a.max(axis=2) > 8
    ys, xs = np.nonzero(ink)
    m = a.reshape(-1, 3).mean(axis=0)
    return dict(ink=100.0 * ink.mean(), colors=len(np.unique(a.reshape(-1, 3), axis=0)),
                bbox=(int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())),
                mean=tuple(round(float(v), 1) for v in m))


def diff(p1, p2):
    a = Image.open(p1).convert('RGB')
    b = Image.open(p2).convert('RGB')
    d = np.asarray(ImageChops.difference(a, b)).max(axis=2)
    return 100.0 * float((d > 8).mean()), int((d > 8).sum())


def row(name, p):
    s = stats(p)
    print(f"| {name:34s} | {s['ink']:6.2f}% | {s['colors']:4d} | {str(s['mean']):24s} |"
          f" {str(s['bbox']):26s} |")


def main():
    print("| imagem                             |  tinta  | cores | mean (r,g,b)             |"
          " bbox                       |")
    print("|------------------------------------|---------|-------|--------------------------|"
          "----------------------------|")
    row("rt26 (RTIMG=400, 32d/32768t)", "/tmp/matchTER77E/rt26_0400.png")
    row("rt27 (RTIMG=400, 33d/33268t)", "/tmp/matchTER77E/rt27_0400.png")
    row("BACKBUF default (fonte=27)", "/tmp/matchTER77E/bb_0400.png")
    row("frame COMPSRC=26", "/tmp/matchTER76B/frame_0400.png")
    row("frame COMPSRC=27 (controle)", "/tmp/matchTER76C/frame_0400.png")
    print()
    for l1, p1, l2, p2 in (
            ("rt27 dump", "/tmp/matchTER77E/rt27_0400.png", "bb default", "/tmp/matchTER77E/bb_0400.png"),
            ("rt26 dump", "/tmp/matchTER77E/rt26_0400.png", "frame COMPSRC=26", "/tmp/matchTER76B/frame_0400.png"),
            ("frame default", "/tmp/matchTER77E/bb_0400.png", "frame COMPSRC=26", "/tmp/matchTER76B/frame_0400.png"),
            ("frame default", "/tmp/matchTER77E/bb_0400.png", "frame COMPSRC=27", "/tmp/matchTER76C/frame_0400.png")):
        pct, n = diff(p1, p2)
        print(f"diff {l1:16s} x {l2:16s}: {pct:7.4f}% dos pixels ({n} de 921600)")


if __name__ == "__main__":
    main()
