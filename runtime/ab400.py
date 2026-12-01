#!/usr/bin/env python3
"""ab400.py — tabela A/B do frame 400 (card t_97aa2d2d).

Para cada TAG: /tmp/match<TAG>/{frame_0400,rt26_0400,rt27_0400,bb_0400}.png
 + /tmp/<TAG>_client.log (linhas [scnprev], [rtdump], [census] present 400).
Colunas: tinta/preto-borda/preto-interno do frame e de cada alvo, cores, bbox.
"""
import os
import re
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
    bbox = (xs.min(), ys.min(), xs.max(), ys.max()) if len(xs) else None
    colors = len(np.unique(a.reshape(-1, 3), axis=0))
    return dict(ink=100.0 * ink.mean(), border=100.0 * border / ink.size,
                interior=100.0 * (black.sum() - border) / ink.size,
                colors=colors, mean=tuple(round(float(v), 1) for v in a.reshape(-1, 3).mean(axis=0)),
                bbox=bbox)


def main(tags):
    print(f"{'tag':8s} {'img':10s} {'tinta%':>7s} {'borda%':>7s} {'interno%':>8s} {'cores':>6s} {'mean':>18s} bbox")
    for t in tags:
        for img in ('frame_0400', 'rt27_0400', 'rt26_0400', 'bb_0400'):
            p = f"/tmp/match{t}/{img}.png"
            if not os.path.exists(p):
                continue
            s = stats(p)
            print(f"{t:8s} {img:10s} {s['ink']:7.2f} {s['border']:7.2f} {s['interior']:8.2f}"
                  f" {s['colors']:6d} {str(s['mean']):>18s} {s['bbox']}")
        log = f"/tmp/{t}_client.log"
        if os.path.exists(log):
            txt = open(log, errors='replace').read()
            for m in re.finditer(r"\[gl\] frame (\w+)@400[^\n]*", txt):
                print('   log:', m.group(0).strip())
            for m in re.finditer(r"\[census\] present 400: 2 offscreen[^\n]*", txt):
                print('   log:', m.group(0).strip())
            sp = re.findall(r"\[scnprev\] present=400 [^\n]*", txt)
            if sp:
                print('   log:', sp[-1].strip())
            bb = re.findall(r"\[scnbb\] present=400 draw#(\d+) decl=(\S+) n=\d+ mn=\(([^)]*)\) mx=\(([^)]*)\) scn=(\d)", txt)
            if bb:
                d, decl, mn, mx, scn = bb[-1]
                print(f"   log: [scnbb] last draw#{d} decl={decl} mn=({mn}) mx=({mx}) scn={scn}  (n={len(bb)} draws with bbox)")


if __name__ == '__main__':
    main(sys.argv[1:] or ['TER70A', 'TER70B', 'TER70C', 'TER70D', 'TER70E', 'TER70F'])
