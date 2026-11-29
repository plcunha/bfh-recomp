#!/usr/bin/env python3
"""card t_7aeefe83: compara APENAS os vertices que o draw realmente usa
(o sub-grid 33x33, passo 4 em x e z = os 2048 triangulos do IB comum)."""
import sys, glob, os
import numpy as np

STRIDE = 24
S = 129

def grid(path):
    b = open(path, 'rb').read()
    a = np.frombuffer(b, dtype=np.uint8).reshape(-1, STRIDE)
    x = a[:, 1].astype(np.int32); z = a[:, 2].astype(np.int32)
    y = np.round(np.frombuffer(a[:, 4:8].tobytes(), dtype='<f4') * 256.0).astype(np.int32)
    g = np.full((S, S), -2**31, dtype=np.int32)
    for k in range(len(x)):
        if g[z[k], x[k]] == -2**31:
            g[z[k], x[k]] = y[k]
    return g

if __name__ == '__main__':
    d = sys.argv[1]; present = sys.argv[2] if len(sys.argv) > 2 else '1400'
    files = sorted(glob.glob(os.path.join(d, 'vb_%s_*.bin' % present)),
                   key=lambda p: int(p.rsplit('_', 1)[1].split('.')[0]))
    uniq, seen = [], set()
    for p in files:
        h = hash(open(p, 'rb').read())
        if h not in seen:
            seen.add(h); uniq.append(p)
    gs = [grid(p) for p in uniq]
    sub = [g[::4, ::4] for g in gs]      # 33x33 = o que o IB referencia
    print('VBs:', len(uniq), 'sub-grid:', sub[0].shape, 'min/max y (drawn):')
    for p, s in zip(uniq, sub):
        print('  %-16s y %.2f..%.2f' % (os.path.basename(p), s.min()/256, s.max()/256))
    print('\n== igualdade no sub-grid desenhado (mesmo x,z) ==')
    base = sub[0]
    for p, s in zip(uniq[1:], sub[1:]):
        eq = int((base == s).sum())
        print('  vs %-16s iguais=%d/%d (%.1f%%)  maxdiff=%.2f'
              % (os.path.basename(p), eq, base.size, 100.0*eq/base.size,
                 np.abs(base-s).max()/256))
    print('\n== alturas do sub-grid de vb#0 (linha 0, colunas 0..32) ==')
    print('  ', [round(v/256, 1) for v in sub[0][0]][:12])
    print('\n== normais do sub-grid (dword@+20) ==')
    b = open(uniq[0], 'rb').read()
    a = np.frombuffer(b, dtype=np.uint8).reshape(-1, STRIDE)
    print('  ', [a[i, 20:24].tobytes().hex() for i in range(0, 24)])
