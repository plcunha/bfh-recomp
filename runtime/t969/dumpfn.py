#!/usr/bin/env python3
"""dumpfn.py <addr-hex> — imprime o corpo liftado da funcao que comeca em addr."""
import sys, re, glob, os
GEN = "/root/bfh-work/recomp/lift/gen-exe-F"
addr = int(sys.argv[1], 16)
hdr = "void f_%08x(CPU* RT_RESTRICT" % addr
for path in sorted(glob.glob(os.path.join(GEN, "fn_*.c"))):
    lines = open(path, errors="replace").read().split("\n")
    for i, l in enumerate(lines):
        if l.startswith(hdr):
            out = []
            for k in range(i, len(lines)):
                out.append(lines[k])
                if lines[k] == "}":
                    break
            print("\n".join(out))
            sys.exit(0)
print("not found")
