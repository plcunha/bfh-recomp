#!/usr/bin/env python3
"""card t_7aeefe83: os 16 VBs sao chunks de um mapa 4x4? Teste de continuidade
de BORDA: a borda x=128 de um chunk deve casar com a borda x=0 do vizinho leste
(e z=128 com z=0 do vizinho sul), se forem pedacos do MESMO heightfield."""
import sys, glob, os
import numpy as np

STRIDE = 24; S = 129

def grid(path):
    b = open(path, 'rb').read()
    a = np.frombuffer(b, dtype=np.uint8).reshape(-1, STRIDE)
    x = a[:, 1].astype(np.int32); z = a[:, 2].astype(np.int32)
    y = np.frombuffer(a[:, 4:8].tobytes(), dtype='<f4') / 256.0   # altura real
    g = np.full((S, S), np.nan)
    for k in range(len(x)):
        if np.isnan(g[z[k], x[k]]):
            g[z[k], x[k]] = y[k]
    return g

def main(d, present='1400'):
    files = sorted(glob.glob(os.path.join(d, 'vb_%s_*.bin' % present)),
                   key=lambda p: int(p.rsplit('_', 1)[1].split('.')[0]))
    uniq, seen = [], set()
    for p in files:
        h = hash(open(p, 'rb').read())
        if h not in seen:
            seen.add(h); uniq.append((len(uniq), p))
    G = [(i, os.path.basename(p), grid(p)) for i, p in uniq]
    print('chunks:', len(G))
    hdr = '  %-4s %-8s ' % ('id', 'y') + ' '.join('%7s' % ('E%d' % j[0]) for j in G)
    print('== borda LESTE de i (x=128) vs borda OESTE de j (x=0): RMS em metros ==')
    print(hdr)
    for (i, ni, gi) in G:
        row = '  %-4d %-8.1f ' % (i, np.nanmean(gi))
        for (j, nj, gj) in G:
            d2 = np.sqrt(np.nanmean((gi[:, -1] - gj[:, 0]) ** 2))
            row += ' %7.2f' % d2
        print(row)
    print('\n== borda NORTE de i (z=0) vs borda SUL de j (z=128) ==')
    print(hdr)
    for (i, ni, gi) in G:
        row = '  %-4d %-8.1f ' % (i, np.nanmean(gi))
        for (j, nj, gj) in G:
            d2 = np.sqrt(np.nanmean((gi[-1, :] - gj[0, :]) ** 2))
            row += ' %7.2f' % d2
        print(row)

if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else '/tmp/dipvb',
         sys.argv[2] if len(sys.argv) > 2 else '1400')
