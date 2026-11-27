#!/usr/bin/env python3
"""R73_regs.py <pid> [amostras] -- dump dos registradores de cada thread guest
(g_cpureg: CPU tem eax..edi em +0x00..0x1c e eip em +0x20)."""
import os, struct, subprocess, sys, time

pid = int(sys.argv[1], 0)
n = int(sys.argv[2]) if len(sys.argv) > 2 else 1


def sym(name):
    out = subprocess.check_output(["nm", "/tmp/bfh-crt"], text=True, errors="replace")
    for line in out.splitlines():
        f = line.split()
        if len(f) == 3 and f[2] == name:
            return int(f[0], 16)
    raise SystemExit("simbolo %s nao encontrado" % name)


G = sym("g_cpureg")
exe = os.path.realpath("/proc/%d/exe" % pid)
base = None
for line in open("/proc/%d/maps" % pid):
    p = line.split()
    if len(p) >= 6 and int(p[2], 16) == 0 and os.path.realpath(p[5]) == exe:
        base = int(p[0].split("-")[0], 16)
        break
mem = open("/proc/%d/mem" % pid, "rb", 0)
mem.seek(base + G)
ptrs = struct.unpack("<64Q", mem.read(64 * 8))
regs = ["eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi", "eip"]
for _ in range(n):
    for i, p in enumerate(ptrs):
        if not p:
            continue
        try:
            mem.seek(p)
            cpu = mem.read(0x24)
        except OSError:
            continue
        if len(cpu) < 0x24:
            continue
        v = struct.unpack("<9I", cpu)
        print("cpu#%d " % i + " ".join("%s=%08x" % (r, x) for r, x in zip(regs, v)))
    print("--")
    time.sleep(0.5)
