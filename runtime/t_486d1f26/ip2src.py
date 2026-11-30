#!/usr/bin/env python3
"""ip2src.py <guest_hex_ip> [ctx] -- acha a instrucao no lift gerado e mostra a
funcao + as N linhas de contexto (o lift emite WCHK(0x<ip>u) por instrucao)."""
import sys, glob, re
ip = int(sys.argv[1], 0)
ctx = int(sys.argv[2]) if len(sys.argv) > 2 else 24
want = "WCHK(0x%xu)" % ip
dirs = ["/root/bfh-work/nfsu2-web-src/gen/rdx/*.c",
        "/root/bfh-work/nfsu2-web-src/gen/all2/*.c",
        "/root/bfh-work/nfsu2-web-src/gen/all/*.c"]
for pat in dirs:
    for f in glob.glob(pat):
        try: lines = open(f, errors="replace").read().split("\n")
        except Exception: continue
        for i, l in enumerate(lines):
            if want in l:
                fn = "?"
                for j in range(i, -1, -1):
                    m = re.search(r"===== (sub_[0-9a-f]+)\s+\((\d+) insns", lines[j])
                    if m: fn = "%s (%s insns) @ %s:%d" % (m.group(1), m.group(2), f, j+1); break
                print("FILE:", f, "LINE:", i+1)
                print("FUNC:", fn)
                for k in range(max(0, i-ctx), min(len(lines), i+ctx+1)):
                    print("%s%6d| %s" % (">" if k == i else " ", k+1, lines[k]))
                sys.exit(0)
print("ip 0x%x NAO encontrado no lift gerado" % ip)
