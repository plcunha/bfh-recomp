#!/usr/bin/env python3
"""card t_7aeefe83: analisa os dumps de VB/IB do nivel (DIPVBFILE) offline.

VB: stride 24; byte0 frac_x, byte1 int_x, byte2 int_z, byte3 frac_z,
float@+4 altura*256, dword@+20 normal empacotada.
"""
import sys, glob, os, struct, collections

STRIDE = 24

def verts(path):
    b = open(path, 'rb').read()
    n = len(b) // STRIDE
    out = []
    for i in range(n):
        o = i * STRIDE
        b0, b1, b2, b3 = b[o], b[o+1], b[o+2], b[o+3]
        y = struct.unpack_from('<f', b, o+4)[0] / 256.0
        x = b1 + b0 / 256.0
        z = b2 + b3 / 256.0
        out.append((x, y, z, b[o+20:o+24].hex()))
    return out

def load_indices(path):
    b = open(path, 'rb').read()
    return list(struct.unpack('<%dH' % (len(b)//2), b[:len(b)//2*2]))

def main(vbdir):
    vbs = sorted(glob.glob(os.path.join(vbdir, 'vb_*.bin')))
    if not vbs:
        print('sem dumps'); return
    grids = {}
    for p in vbs:
        v = verts(p)
        xs = sorted(set(round(a[0], 3) for a in v))
        zs = sorted(set(round(a[2], 3) for a in v))
        ys = [a[1] for a in v]
        print(os.path.basename(p), 'nv=%d' % len(v), 'x: %d vals %.3f..%.3f' % (len(xs), xs[0], xs[-1]),
              'z: %d vals %.3f..%.3f' % (len(zs), zs[0], zs[-1]),
              'y %.2f..%.2f' % (min(ys), max(ys)))
        grids[p] = (v, xs, zs)
    # chave: (x,z) -> y  (so a primeira ocorrencia de cada par)
    maps = {}
    for p, (v, xs, zs) in grids.items():
        m = {}
        for (x, y, z, nrm) in v:
            k = (round(x, 3), round(z, 3))
            if k not in m: m[k] = y
        maps[p] = m
    keys = sorted(maps)
    print('\n== comparacao de alturas no mesmo (x,z) ==')
    base = keys[0]
    for p in keys[1:6]:
        common = set(maps[base]) & set(maps[p])
        diff = [abs(maps[base][k] - maps[p][k]) for k in common]
        same = sum(1 for d in diff if d < 0.01)
        print(os.path.basename(base), 'vs', os.path.basename(p),
              'comuns=%d iguais=%d maxdiff=%.3f' % (len(common), same, max(diff) if diff else -1))
    # o dump de IB e o mesmo para todos?
    ibs = sorted(glob.glob(os.path.join(vbdir, 'ib_*.bin')))
    hashes = collections.Counter()
    for p in ibs:
        hashes[hash(tuple(load_indices(p)))] += 1
    print('\n== IB dumps: %d arquivos, %d distintos ==' % (len(ibs), len(hashes)))
    if ibs:
        idx = load_indices(ibs[0])
        print('idx n=%d min=%d max=%d  primeiros 32: %s' % (len(idx), min(idx), max(idx), idx[:32]))
        xs = collections.Counter()
        for i in range(0, len(idx) - 2, 3):
            xs[idx[i] % 129] += 1
        print('histograma de coluna (vi%%129) nas 3 posicoes do triangulo:')
        for pos in range(3):
            h = collections.Counter(idx[pos::3][k] % 129 if pos + 3*k < len(idx) else 0
                                    for k in range(len(idx)//3))
            print('  pos%d: %d colunas distintas, top=%s' % (pos, len(h), h.most_common(6)))

if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else '/tmp/dipvb')
