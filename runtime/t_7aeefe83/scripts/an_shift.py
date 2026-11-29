#!/usr/bin/env python3
"""card t_7aeefe83: os 16 VBs sao janelas de UM heightfield maior?
Procura o deslocamento (dx,dz) que maximiza alturas iguais entre dois VBs.
"""
import sys, glob, os, struct
import numpy as np

STRIDE = 24
N = 16641            # 129*129
S = 129

def grid(path):
    b = open(path, 'rb').read()
    a = np.frombuffer(b, dtype=np.uint8).reshape(-1, STRIDE)
    x = a[:, 1].astype(np.int32)          # int_x
    z = a[:, 2].astype(np.int32)
    y = np.frombuffer(a[:, 4:8].tobytes(), dtype='<f4') / 256.0
    y = np.round(y * 256.0).astype(np.int32)   # altura quantizada
    g = np.full((S, S), np.iinfo(np.int32).min, dtype=np.int32)
    for k in range(len(x)):
        if 0 <= z[k] < S and 0 <= x[k] < S:
            if g[z[k], x[k]] == np.iinfo(np.int32).min:
                g[z[k], x[k]] = y[k]
    return g

def best_shift(g0, g1, rng=560, step=4, minov=200):
    best = None
    # dx,dz = quanto g1 esta deslocado em relacao a g0: g0[z,x] == g1[z-dz, x-dx]
    for dz in range(-rng, rng + 1, step):
        for dx in range(-rng, rng + 1, step):
            zs = np.arange(max(0, dz), min(S, S + dz))
            xs = np.arange(max(0, dx), min(S, S + dx))
            if len(zs) * len(xs) < minov:
                continue
            A = g0[np.ix_(zs, xs)]
            B = g1[np.ix_(zs - dz, xs - dx)]
            m = (A != np.iinfo(np.int32).min) & (B != np.iinfo(np.int32).min)
            if m.sum() < minov:
                continue
            eq = int((A[m] == B[m]).sum())
            frac = eq / m.sum()
            if best is None or frac > best[0]:
                best = (frac, dx, dz, eq, int(m.sum()))
    return best

if __name__ == '__main__':
    d = sys.argv[1] if len(sys.argv) > 1 else '/tmp/dipvb'
    present = sys.argv[2] if len(sys.argv) > 2 else '1400'
    files = sorted(glob.glob(os.path.join(d, 'vb_%s_*.bin' % present)),
                   key=lambda p: int(p.rsplit('_', 1)[1].split('.')[0]))
    # um VB por chunk: os pares (0,32),(2,34)... repetem; pega os draws 0..30 passo 2
    uniq = []
    seen = set()
    for p in files:
        h = hash(open(p, 'rb').read())
        if h in seen:
            continue
        seen.add(h)
        uniq.append(p)
    print('VBs distintos nesta presenca:', len(uniq))
    gs = {p: grid(p) for p in uniq}
    base = uniq[0]
    for p in uniq[1:]:
        b = best_shift(gs[base], gs[p])
        print('%-16s vs %-16s frac=%.3f dx=%+d dz=%+d eq=%d/%d' %
              (os.path.basename(base), os.path.basename(p), b[0], b[1], b[2], b[3], b[4]))
