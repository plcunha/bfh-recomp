#!/usr/bin/env python3
"""Analyse a VBFILE dump: find the decode whose triangles are coherent.

VBFILE format: u32 nv, u32 stride, u32 decl, u32 nel, then nel*6 u32
(stream, offset, type, method, usage, usage_index), then nv*stride raw bytes.
"""
import struct, sys, itertools, math

def load(path):
    d = open(path, 'rb').read()
    nv, stride, decl, nel = struct.unpack_from('<4I', d, 0)
    els = []
    off = 16
    for _ in range(nel):
        els.append(struct.unpack_from('<6I', d, off)); off += 24
    body = d[off:off + nv*stride]
    verts = [body[i*stride:(i+1)*stride] for i in range(nv)]
    return nv, stride, decl, els, verts

def shorts(b):
    return list(struct.unpack('<%dh' % (len(b)//2), b[:len(b)//2*2]))
def ushorts(b):
    return list(struct.unpack('<%dH' % (len(b)//2), b[:len(b)//2*2]))
def f32(b, o=0):
    return struct.unpack_from('<f', b, o)[0]
def halves(b, o=0, n=1):
    return list(struct.unpack_from('<%de' % n, b, o))

def tri_stats(P):
    """P: list of (x,y,z). Return (median edge / bbox diag, bbox)."""
    if not P: return (9e9, None)
    xs=[p[0] for p in P]; ys=[p[1] for p in P]; zs=[p[2] for p in P]
    bb=(max(xs)-min(xs), max(ys)-min(ys), max(zs)-min(zs))
    diag=math.sqrt(sum(v*v for v in bb)) or 1e-9
    E=[]
    for i in range(0, len(P)-2, 3):
        a,b,c = P[i], P[i+1], P[i+2]
        for u,v in ((a,b),(b,c),(c,a)):
            E.append(math.dist(u,v))
    E.sort()
    if not E: return (9e9, bb)
    med = E[len(E)//2]
    return (med/diag, bb)

def show(name, P):
    r, bb = tri_stats(P)
    print(f"  {name:46s} med_edge/diag={r:.5f}  bbox=({bb[0]:.3g},{bb[1]:.3g},{bb[2]:.3g})")

def main(path):
    nv, stride, decl, els, V = load(path)
    print(f"decl=0x{decl:08x} stride={stride} nv={nv} nel={len(els)}")
    for e in els:
        print("   stream=%d off=%2d type=%2d method=%d usage=%d/%d" % e)
    # candidate decoders
    cands = {}
    cands['short@0 xyz /32767'] = lambda b: tuple(s/32767.0 for s in shorts(b, ))
    cands['short@0 xyz raw'] = lambda b: tuple(float(s) for s in shorts(b))
    cands['float y@4, short x,z@0 /32767'] = lambda b: (shorts(b)[0]/32767.0, f32(b,4), shorts(b)[1]/32767.0)
    cands['float y@4, short x,z@0 raw'] = lambda b: (float(shorts(b)[0]), f32(b,4), float(shorts(b)[1]))
    cands['float y@4, ushort x,z@0 raw'] = lambda b: (float(ushorts(b)[0]), f32(b,4), float(ushorts(b)[1]))
    cands['float3 @8'] = lambda b: tuple(f32(b,8+4*i) for i in range(3))
    cands['half4 @0'] = lambda b: tuple(halves(b,0,4))[:3]
    cands['half2@0 + half@6?'] = lambda b: (halves(b,0,1)[0], halves(b,6,1)[0], f32(b,4))
    cands['byte4@0 0..1'] = lambda b: tuple(b[i]/255.0 for i in range(3))
    cands['byte4@0 raw'] = lambda b: tuple(float(b[i]) for i in range(3))
    # 3x11-bit packing candidates
    def p11a(b):
        v = struct.unpack_from('<I', b, 0)[0]
        return ((v & 0x7FF)/2047.0, ((v>>11) & 0x7FF)/2047.0, ((v>>22) & 0x3FF)/1023.0)
    cands['11-11-10 @0'] = p11a
    def p10_10_10_2(b):
        v = struct.unpack_from('<I', b, 0)[0]
        return (((v>>22)&0x3FF)/1023.0, ((v>>12)&0x3FF)/1023.0, ((v>>2)&0x3FF)/1023.0)
    cands['10-10-10 @0'] = p10_10_10_2
    best=[]
    for name, fn in cands.items():
        try:
            P=[fn(b) for b in V]
        except Exception as e:
            print(f"  {name}: ERR {e}"); continue
        r,bb=tri_stats(P)
        best.append((r,name))
        show(name, P)
    best.sort()
    print("BEST:", best[:3])
    # raw sample of first 4 verts
    for i in range(min(4,nv)):
        b=V[i]
        print("v%d:" % i, ' '.join('%02x'%c for c in b),
              '| shorts', shorts(b), '| f@4', f32(b,4), '| f3@8', tuple(round(f32(b,8+4*j),4) for j in range(3)),
              '| u4@20', list(b[20:24]))

if __name__ == '__main__':
    main(sys.argv[1])
