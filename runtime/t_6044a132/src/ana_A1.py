#!/usr/bin/env python3
"""t_6044a132 — le o log do cliente e resume o que o gate pede:
   - [declraw]/[declstat] de cada declaracao (com o bloco de elementos)
   - [tri] dos draws stride=12 no present pedido (present, draw#, sum_px, gt1px, nt, ndc)
   - [drawlog] do mesmo present (decl, stride, nv)
   - [rtdump]/[census] e md5 do frame
   - [fatal]/crash
Uso: ana_A1.py <client.log> [present=850] [stride=12]
"""
import re, sys, collections

log = sys.argv[1]
want_present = int(sys.argv[2]) if len(sys.argv) > 2 else 850
want_stride = int(sys.argv[3]) if len(sys.argv) > 3 else 12

tri = re.compile(r"\[tri\] present=(\d+) draw#(\d+) rt=(\d+) scn=(\d+) pt=(\d+) nv=(\d+) "
                 r"stride=(\d+) nt=(\d+) zero=(\d+) sub1px=(\d+) gt1px=(\d+) behindv=(\d+) "
                 r"sum_px=([-\d.eE+]+) ndc=\[([-\d.]+)\.\.([-\d.]+)\]x\[([-\d.]+)\.\.([-\d.]+)\]")
drawlog = re.compile(r"\[drawlog\] #(\d+) rt=(\d+) tex=(\d+) pt=(\d+) nv=(\d+) tris=(\d+) "
                     r"stride=(\d+) vs=(\d+) decl=0x([0-9a-f]+) nel=(\d+) fvf=0x([0-9a-f]+) eip=0x([0-9a-f]+)")

rows = collections.defaultdict(list)
decls = collections.Counter()
perp = collections.defaultdict(lambda: {"nt": 0, "sub": 0, "gt1": 0, "px": 0.0, "n": 0, "zero": 0,
                                         "minx": 1e9, "maxx": -1e9, "miny": 1e9, "maxy": -1e9})
fatal = []
declraw = []
declstat = []
present = None
with open(log, errors="replace") as f:
    for line in f:
        if "[fatal]" in line or "crash" in line.lower() and "rc=" in line:
            fatal.append(line.rstrip())
        if "[declraw] decl=" in line or "[declstat]" in line:
            (declraw if "declraw] decl=" in line else declstat).append(line.rstrip())
        m = tri.search(line)
        if m:
            g = m.groups()
            p, drift, drt, scn, pt, nv, stride, nt = (int(g[0]), int(g[1]), int(g[2]), int(g[3]),
                                                     int(g[4]), int(g[5]), int(g[6]), int(g[7]))
            zero, sub, gt1, px = int(g[8]), int(g[9]), int(g[10]), float(g[12])
            ndc = tuple(float(x) for x in g[13:17])
            if stride == want_stride:
                d = perp[p if p != want_present else p]
                e = perp[p]
                e["n"] += 1; e["nt"] += nt; e["sub"] += sub; e["gt1"] += gt1
                e["px"] += px; e["zero"] += zero
                e["minx"] = min(e["minx"], ndc[0]); e["maxx"] = max(e["maxx"], ndc[1])
                e["miny"] = min(e["miny"], ndc[2]); e["maxy"] = max(e["maxy"], ndc[3])
                if p == want_present:
                    rows[p].append((drift, drt, pt, nv, stride, nt, zero, sub, gt1, px, ndc))
        m = drawlog.search(line)
        if m:
            decls["0x" + m.group(9)] += 1

print("== declraw (todas as declaracoes vistas) ==")
for l in declraw[:40]:
    print(l)
print("\n== declstat ==")
for l in declstat[:40]:
    print(l)
print("\n== draws com stride=%d por present (agregado) ==" % want_stride)
for p in sorted(perp):
    e = perp[p]
    print("present=%d draws=%d tris=%d sub1px=%d gt1px=%d zero=%d sum_px=%.1f ndc-x=[%.3f..%.3f] ndc-y=[%.3f..%.3f]"
          % (p, e["n"], e["nt"], e["sub"], e["gt1"], e["zero"], e["px"],
             e["minx"], e["maxx"], e["miny"], e["maxy"]))
print("\n== present %d, stride=%d: por draw ==" % (want_present, want_stride))
for r in rows[want_present]:
    print("  #%d rt=%d pt=%d nv=%d nt=%d zero=%d sub1px=%d gt1px=%d sum_px=%.1f ndc=[%.3f..%.3f]x[%.3f..%.3f]"
          % (r[0], r[1], r[2], r[3], r[5], r[6], r[7], r[8], r[9], r[10][0], r[10][1], r[10][2], r[10][3]))
print("\n== declaracoes usadas (contagem de draws) ==")
for k, v in decls.most_common(12):
    print("  decl=%s draws=%d" % (k, v))
print("\n== mpos (bbox por draw decodificado) ==")
import subprocess
for l in open(log, errors="replace"):
    if "[mpos]" in l: print("  " + l.strip())
print("\n== fatal/crash ==")
for l in fatal[-6:]:
    print(l)
