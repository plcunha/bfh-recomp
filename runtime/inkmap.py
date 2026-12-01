#!/usr/bin/env python3
"""inkmap.py — mapa 2D de tinta + classificacao do preto (borda vs buraco interno).
Uso: inkmap.py IMG [IMG...] [--grid 40x24] [--thr 8]
Saida por imagem:
  - % tinta global, bbox, mean, cores
  - grade ASCII 40x24 (espaco=<1%, .=<10, :=<30, +=<60, #=<90, @=>=90)
  - preto de BORDA  = preto em linha/coluna sem tinta dos dois lados (aberto)
  - preto INTERNO  = preto com tinta a esquerda E a direita na mesma linha E
                     acima E abaixo na mesma coluna (buraco cercado de geometria)
"""
import sys
import numpy as np
from PIL import Image

def analyze(path, gw=40, gh=24, thr=8):
    a = np.asarray(Image.open(path).convert('RGB')).astype(np.int16)
    H, W, _ = a.shape
    ink = (a.max(axis=2) > thr)
    n = W * H
    ys, xs = np.nonzero(ink)
    print(f"== {path} {W}x{H}")
    if len(xs) == 0:
        print("   FRAME VAZIO (0% tinta)")
        return 0.0, 0.0, 0.0
    print(f"   tinta={100.0*ink.sum()/n:.2f}% ({ink.sum()}/{n}) "
          f"bbox=[{xs.min()},{ys.min()}..{xs.max()},{ys.max()}] "
          f"mean=({a[:,:,0].mean():.1f},{a[:,:,1].mean():.1f},{a[:,:,2].mean():.1f}) "
          f"cores(sample7)={len(set(map(tuple, a[::7,::7].reshape(-1,3))))}")

    # borda preta: preto alcancavel a partir da moldura sem cruzar tinta (flood 4-viz)
    black = ~ink
    reach = np.zeros_like(black)
    reach[0, :] = black[0, :]; reach[-1, :] = black[-1, :]
    reach[:, 0] |= black[:, 0]; reach[:, -1] |= black[:, -1]
    while True:
        grown = reach.copy()
        grown[1:, :] |= reach[:-1, :]
        grown[:-1, :] |= reach[1:, :]
        grown[:, 1:] |= reach[:, :-1]
        grown[:, :-1] |= reach[:, 1:]
        grown &= black
        if grown.sum() == reach.sum():
            break
        reach = grown
    border_black = reach.sum()
    interior_black = black.sum() - border_black
    print(f"   preto={100.0*black.sum()/n:.2f}%  borda(aberto)={100.0*border_black/n:.2f}%  "
          f"interno(cercado)={100.0*interior_black/n:.2f}%")

    gy, gx = np.mgrid[0:gh, 0:gw]
    cy = (gy * H // gh); cx = (gx * W // gw)
    cell = np.zeros((gh, gw))
    for yy in range(gh):
        y0, y1 = yy*H//gh, max(yy*H//gh+1, (yy+1)*H//gh)
        for xx in range(gw):
            x0, x1 = xx*W//gw, max(xx*W//gw+1, (xx+1)*W//gw)
            cell[yy, xx] = 100.0*ink[y0:y1, x0:x1].mean()
    print('     ' + ''.join(str((i//10) % 10) for i in range(gw)))
    print('     ' + ''.join(str(i % 10) for i in range(gw)))
    for yy in range(gh):
        line = ''.join(' ' if v < 1 else ('.' if v < 10 else (':' if v < 30 else
                       ('+' if v < 60 else ('#' if v < 90 else '@')))) for v in cell[yy])
        print(f"{yy:3d}  {line}  {cell[yy].mean():5.1f}%")
    return ink.sum()/n, border_black/n, interior_black/n

if __name__ == '__main__':
    args = sys.argv[1:]
    gw, gh, thr = 40, 24, 8
    if '--grid' in args:
        i = args.index('--grid'); a = args[i+1]; gw, gh = map(int, a.split('x')); del args[i:i+2]
    if '--thr' in args:
        i = args.index('--thr'); thr = int(args[i+1]); del args[i:i+2]
    for p in args:
        analyze(p, gw, gh, thr)
