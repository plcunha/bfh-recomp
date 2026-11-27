#!/usr/bin/env python3
"""fnof2.py <addr-hex> [--src N] : encontra a funcao do lift que contem addr e mostra N linhas de contexto.
Procura em /root/bfh-work/recomp/lift/gen-exe-F/fn_*.c (comentario com o endereco original)."""
import sys, re, glob, os

GEN = "/root/bfh-work/recomp/lift/gen-exe-F"
addr = int(sys.argv[1], 16)
ctx = int(sys.argv[3]) if len(sys.argv) > 3 and sys.argv[2] == "--src" else 0
want = "/* %08x:" % addr
for path in sorted(glob.glob(os.path.join(GEN, "fn_*.c"))):
    try:
        lines = open(path, errors="replace").read().split("\n")
    except OSError:
        continue
    for i, l in enumerate(lines):
        if want in l:
            # subir ate o cabecalho da funcao
            j = i
            while j > 0 and not re.match(r"^void f_[0-9a-f]{8}\(", lines[j]):
                j -= 1
            fname = lines[j].split("(")[0]
            print(f"{os.path.basename(path)}:{i+1}  func={fname} line='{l.strip()}'")
            if ctx:
                lo = max(j, i - ctx); hi = min(len(lines), i + ctx + 1)
                for k in range(lo, hi):
                    print(f"  {k+1}| {lines[k]}")
            sys.exit(0)
print("not found")
