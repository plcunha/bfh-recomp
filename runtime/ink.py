#!/usr/bin/env python3
"""ink.py — tinta/cores/bbox de um PNG de frame (card t_017c1fc6).

Uso: ink.py <dir> <img...>   (ex.: ink.py /tmp/matchTER73A bb_0400 rt27_0400 frame_0400)
Mesma metrica do ab400.py: tinta = pixel com max(canal) > 8; borda = preto
alcancavel da moldura (flood fill, 4-vizinhos); interno = preto cercado.
"""
import os
import sys
import numpy as np
from PIL import Image


def stats(p):
    a = np.asarray(Image.open(p).convert('RGB')).astype(np.int16)
    ink = a.max(axis=2) > 8
    black = ~ink
    reach = np.zeros_like(black)
    reach[0, :] = black[0, :]; reach[-1, :] = black[-1, :]
    reach[:, 0] |= black[:, 0]; reach[:, -1] |= black[:, -1]
    while True:
        g = reach.copy()
        g[1:, :] |= reach[:-1, :]; g[:-1, :] |= reach[1:, :]
        g[:, 1:] |= reach[:, :-1]; g[:, :-1] |= reach[:, 1:]
        g &= black
        if g.sum() == reach.sum():
            break
        reach = g
    border = reach.sum()
    ys, xs = np.nonzero(ink)
    bbox = (int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())) if len(xs) else None
    colors = len(np.unique(a.reshape(-1, 3), axis=0))
    mean = tuple(round(float(v), 1) for v in a.reshape(-1, 3).mean(axis=0))
    return dict(ink=100.0 * ink.mean(), border=100.0 * border / ink.size,
                interior=100.0 * (black.sum() - border) / ink.size,
                colors=colors, mean=mean, bbox=bbox)


def main(d, imgs):
    print(f"{'img':12s} {'tinta%':>7s} {'borda%':>7s} {'interno%':>8s} {'cores':>6s} {'mean':>20s} bbox")
    for n in imgs:
        p = os.path.join(d, n if n.endswith('.png') else n + '.png')
        if not os.path.exists(p):
            print(f"{n:12s} (ausente)")
            continue
        s = stats(p)
        print(f"{n:12s} {s['ink']:7.2f} {s['border']:7.2f} {s['interior']:8.2f}"
              f" {s['colors']:6d} {str(s['mean']):>20s} {s['bbox']}")


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2:] or ['bb_0400', 'bb_0402'])
