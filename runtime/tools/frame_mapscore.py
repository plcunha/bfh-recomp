#!/usr/bin/env python3
"""Mede 'map-likeness' de um frame: extensao, componentes e distribuicao.

Uso: python3 frame_mapscore.py FRAME.png [FRAME2.png ...]

Nao e um classificador de jogo: e um filtro objetivo para NAO aceitar
'cores subiram' como prova de que o mapa apareceu. Um unico objeto central
empilhado tem poucos componentes e extensao vertical limitada.
"""
import sys
from PIL import Image

def score(path):
    im = Image.open(path).convert('RGB')
    w, h = im.size
    px = im.load()
    # fundo: cor mais frequente (amostrada)
    from collections import Counter
    c = Counter(im.getdata())
    bg, _ = c.most_common(1)[0]
    tol = 12
    def is_bg(p):
        return abs(p[0]-bg[0]) <= tol and abs(p[1]-bg[1]) <= tol and abs(p[2]-bg[2]) <= tol
    mask = bytearray(w*h)
    xs, ys = [], []
    for y in range(h):
        for x in range(w):
            if not is_bg(px[x, y]):
                mask[y*w+x] = 1
                xs.append(x); ys.append(y)
    n = len(xs)
    if not n:
        return dict(path=path, cores=len(c), fg=0, cobertura=0.0, comps=0,
                    ext_x=0.0, ext_y=0.0, score=0.0, bg=bg)
    # componentes conectados (4-vizinhos) via BFS iterativa
    seen = bytearray(w*h); comps = 0; maior = 0
    for i in range(w*h):
        if not mask[i] or seen[i]:
            continue
        comps += 1
        stack = [i]; seen[i] = 1; sz = 0
        while stack:
            j = stack.pop(); sz += 1
            y, x = divmod(j, w)
            for k in (j-1, j+1, j-w, j+w):
                if 0 <= k < w*h and mask[k] and not seen[k]:
                    seen[k] = 1; stack.append(k)
        maior = max(maior, sz)
    ext_x = (max(xs)-min(xs)+1)/w
    ext_y = (max(ys)-min(ys)+1)/h
    cobertura = n/(w*h)
    # heuristica: many components + wide/tall spread + background not dominant
    s = min(comps, 100)/100 * 0.4 + ext_x * 0.3 + ext_y * 0.2 + min(cobertura, 0.8)*0.1
    return dict(path=path, cores=len(c), fg=n, cobertura=round(cobertura,3),
                comps=comps, maior_comp=round(maior/n,3),
                ext_x=round(ext_x,3), ext_y=round(ext_y,3),
                score=round(s,3), bg=bg)

for p in sys.argv[1:]:
    r = score(p)
    print(f"{p}\n  cores={r['cores']} fundo=#{r['bg'][0]:02x}{r['bg'][1]:02x}{r['bg'][2]:02x} "
          f"cobertura={r['cobertura']*100:.1f}% componentes={r['comps']} "
          f"maior={r.get('maior_comp',0)*100:.1f}% ext_x={r['ext_x']:.2f} "
          f"ext_y={r['ext_y']:.2f} score={r['score']:.3f}")
