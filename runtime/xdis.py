#!/usr/bin/env python3
"""xdis.py <start_hex> <stop_hex> [file] -- imprime so as linhas de disassembly
cujo endereco (hex, no comeco da linha apos 2 espacos) esta em [start, stop)."""
import sys, re

start = int(sys.argv[1], 16)
stop = int(sys.argv[2], 16)
path = sys.argv[3] if len(sys.argv) > 3 else "/root/.hermes/kanban/boards/bfh-recomp/workspaces/t_54f5d2d9/full_dis.txt"
pat = re.compile(r"^  ([0-9a-f]{5,8}):")
out = []
with open(path, "r", errors="replace") as f:
    for line in f:
        m = pat.match(line)
        if not m:
            continue
        a = int(m.group(1), 16)
        if a < start:
            continue
        if a >= stop:
            break
        out.append(line.rstrip("\n"))
print("\n".join(out))
