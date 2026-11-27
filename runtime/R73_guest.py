#!/usr/bin/env python3
"""R73_guest.py <pid> <guest_addr> <nbytes> -- hexdump + ascii da memoria guest
viva (g_mem + addr), sem parar o processo.  Mesma base do R72_guest.py (que so
lia dwords); aqui le bytes porque o que interessa e' o std::string de nc+0x134.
"""
import struct
import subprocess
import sys
import os

addr = int(sys.argv[2], 0)
n = int(sys.argv[3], 0) if len(sys.argv) > 3 else 64
pid = int(sys.argv[1], 0)


def sym(name):
    out = subprocess.check_output(["nm", "/tmp/bfh-crt"], text=True, errors="replace")
    for line in out.splitlines():
        f = line.split()
        if len(f) == 3 and f[2] == name:
            return int(f[0], 16)
    raise SystemExit("simbolo %s nao encontrado" % name)


G_MEM = sym("g_mem")


def pie_base(pid):
    exe = os.path.realpath("/proc/%d/exe" % pid)
    for line in open("/proc/%d/maps" % pid):
        p = line.split()
        if len(p) < 6:
            continue
        if int(p[2], 16) == 0 and os.path.realpath(p[5]) == exe:
            return int(p[0].split("-")[0], 16)
    return None


base = pie_base(pid)
mem = open("/proc/%d/mem" % pid, "rb", 0)
mem.seek(base + G_MEM)
g_mem = struct.unpack("<Q", mem.read(8))[0]
mem.seek(g_mem + addr)
raw = mem.read(n)
print("guest@0x%08x n=%d" % (addr, n))
for i in range(0, len(raw), 16):
    chunk = raw[i:i + 16]
    asc = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
    print("  +%03x: %-47s |%s|" % (i, " ".join("%02x" % b for b in chunk), asc))
