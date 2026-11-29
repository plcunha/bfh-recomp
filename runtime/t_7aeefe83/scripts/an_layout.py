#!/usr/bin/env python3
"""card t_7aeefe83: reconstroi o layout dos 16 chunks a partir da continuidade
de borda (RMS < 0.05 m) e emite o offset de mundo de cada um.

Convencao: i->j em X  == "a borda leste de i casa com a oeste de j" => j esta a
LESTE de i (offset +128 em x local).  i->j em Z == "a borda z=0 de i casa com a
z=128 de j" => j esta no sentido +z local de i.
"""
import sys, glob, os
import numpy as np
from collections import deque

STRIDE = 24; S = 129

def grid(path):
    b = open(path, 'rb').read()
    a = np.frombuffer(b, dtype=np.uint8).reshape(-1, STRIDE)
    x = a[:, 1].astype(np.int32); z = a[:, 2].astype(np.int32)
    y = np.frombuffer(a[:, 4:8].tobytes(), dtype='<f4') / 256.0
    g = np.full((S, S), np.nan)
    for k in range(len(x)):
        if np.isnan(g[z[k], x[k]]):
            g[z[k], x[k]] = y[k]
    return g

def main(d, present='1400', thr=0.05):
    files = sorted(glob.glob(os.path.join(d, 'vb_%s_*.bin' % present)),
                   key=lambda p: int(p.rsplit('_', 1)[1].split('.')[0]))
    uniq, seen = [], set()
    for p in files:
        h = hash(open(p, 'rb').read())
        if h not in seen:
            seen.add(h); uniq.append((len(uniq), p))
    G = [grid(p) for _, p in uniq]
    n = len(G)
    ex, ez = [], []
    for i in range(n):
        for j in range(n):
            if i == j: continue
            rx = np.sqrt(np.nanmean((G[i][:, -1] - G[j][:, 0]) ** 2))
            rz = np.sqrt(np.nanmean((G[i][-1, :] - G[j][0, :]) ** 2))
            if rx < thr: ex.append((i, j, rx))
            if rz < thr: ez.append((i, j, rz))
    print('arestas X (i a oeste de j):', [(i, j) for i, j, _ in ex])
    print('arestas Z (i a "sul" de j):', [(i, j) for i, j, _ in ez])
    pos = {0: (0, 0)}
    q = deque([0])
    adj = {}
    for i, j, _ in ex: adj.setdefault(i, []).append((j, (1, 0))); adj.setdefault(j, []).append((i, (-1, 0)))
    for i, j, _ in ez: adj.setdefault(i, []).append((j, (0, 1))); adj.setdefault(j, []).append((i, (0, -1)))
    while q:
        u = q.popleft()
        for v, (dx, dz) in adj.get(u, []):
            if v in pos:
                continue
            pos[v] = (pos[u][0] + dx, pos[u][1] + dz)
            q.append(v)
    print('\nlayout (cx, cz) -> offset de mundo local (128*cx, 128*cz):')
    for i in range(n):
        if i in pos:
            cx, cz = pos[i]
            print('  chunk %2d  cx=%+d cz=%+d   offset=(%+d, %+d)' % (i, cx, cz, 128 * cx, 128 * cz))
        else:
            print('  chunk %2d  (sem ligacao com a componente principal)' % i)
    # checa se o layout e uma grade 4x4 completa
    cs = [pos[i] for i in pos]
    if len(cs) == n:
        xs = sorted(set(c[0] for c in cs)); zs = sorted(set(c[1] for c in cs))
        print('\ngrade: %d x %d (x: %s, z: %s)' % (len(xs), len(zs), xs, zs))
        print('mapa reconstruido: %.0f x %.0f unidades'
              % (128 * (max(xs) - min(xs) + 1), 128 * (max(zs) - min(zs) + 1)))
        # agrupamento de alturas por coluna/linha prova o gradiente
        for cz in sorted(zs):
            row = []
            for cx in sorted(xs):
                i = [k for k, v in pos.items() if v == (cx, cz)]
                row.append('%6.1f' % np.nanmean(G[i[0]]) if i else '   ---')
            print('  cz=%+d  %s' % (cz, ' '.join(row)))

if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else '/tmp/dipvb',
         sys.argv[2] if len(sys.argv) > 2 else '1400')
