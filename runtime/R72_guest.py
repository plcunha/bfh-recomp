#!/usr/bin/env python3
"""R72_guest.py <pid> <guest_addr> [n] -- le n dwords da memoria guest.

Memoria guest = *(void*)g_mem + addr.  g_mem e' um simbolo do binario host
(PIE): a base vem de /proc/<pid>/maps.  Nao intrusivo (nao para o processo).
"""
import sys, os, struct

def sym(name):
    """endereco do simbolo no binario host (nm) -- o build muda os offsets"""
    import subprocess
    out = subprocess.check_output(["nm", "/tmp/bfh-crt"], text=True, errors="replace")
    for line in out.splitlines():
        f = line.split()
        if len(f) == 3 and f[2] == name:
            return int(f[0], 16)
    raise SystemExit("simbolo %s nao encontrado" % name)

G_MEM_SYM = sym("g_mem")

def pie_base(pid):
    exe = os.path.realpath("/proc/%d/exe" % pid)
    for line in open("/proc/%d/maps" % pid):
        p = line.split()
        if len(p) < 6: continue
        if int(p[2], 16) == 0 and os.path.realpath(p[5]) == exe:
            return int(p[0].split("-")[0], 16)
    return None

pid = int(sys.argv[1], 0)
addr = int(sys.argv[2], 0)
n = int(sys.argv[3]) if len(sys.argv) > 3 else 16
base = pie_base(pid)
mem = open("/proc/%d/mem" % pid, "rb", 0)
def rd(a, k):
    mem.seek(a); return mem.read(k)
g_mem = struct.unpack("<Q", rd(base + G_MEM_SYM, 8))[0]
print("base=0x%x g_mem=0x%x guest@0x%08x" % (base, g_mem, addr))
raw = rd(g_mem + addr, 4 * n)
vals = struct.unpack("<%dI" % n, raw)
for i, v in enumerate(vals):
    print("  +0x%02x = 0x%08x" % (i * 4, v))
