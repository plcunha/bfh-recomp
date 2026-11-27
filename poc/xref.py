#!/usr/bin/env python3
"""Cheap xref hunter for a PE32: find `push imm32` references to strings."""
import re
import struct
import subprocess
import sys

PE = "/root/.hermes/cache/scratch/bfh/bfheroes.exe"
IMG = 0x400000
SECTS = [(".text", 4096, 9558447, 1024, 9558528), (".rdata", 9564160, 4004582, 9559552, 4004864)]


def f2va(fo):
    for name, va, vsize, roff, rsize in SECTS:
        if roff <= fo < roff + rsize:
            return IMG + va + (fo - roff)
    return None


def find(xref_strings):
    data = open(PE, "rb").read()
    out = {}
    for s in xref_strings:
        needle = s.encode()
        off = data.find(needle)
        if off < 0:
            print(f"!! not found: {s}")
            continue
        va = f2va(off)
        pr = struct.pack("<I", va)
        sites = [m.start() for m in re.finditer(re.escape(pr), data)]
        out[s] = (off, va, [f2va(h) for h in sites])
        print(f"{va:#x}  {s!r}  xrefs={[hex(x) for x in out[s][2] if x]}")
    return out


def disasm(addrs, pad=0x90):
    for a in addrs:
        if not a:
            continue
        start, stop = a - pad, a + pad
        print(f"\n=== disasm around {a:#x} ===")
        r = subprocess.run(
            ["objdump", "-d", f"--start-address={start:#x}", f"--stop-address={stop:#x}",
             "-M", "intel", PE],
            capture_output=True, text=True)
        print(r.stdout)


if __name__ == "__main__":
    strings = sys.argv[1:] or ["MagmaNewNucleusTokenResult: %s"]
    info = find(strings)
    if "--disasm" in " ".join(sys.argv):
        pass
    for s, (off, va, sites) in info.items():
        disasm(sites)
