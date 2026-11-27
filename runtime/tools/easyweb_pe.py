#!/usr/bin/env python3
"""Dump PE data at an RVA + the EasyWeb vtables, straight from the file bytes."""
import struct, sys

PATH = "/root/bfh-work/poc/game/EasyWeb.dll"
d = open(PATH, "rb").read()

pe = struct.unpack_from("<I", d, 0x3c)[0]
nsec = struct.unpack_from("<H", d, pe + 6)[0]
optsz = struct.unpack_from("<H", d, pe + 20)[0]
opt = pe + 24
imagebase = struct.unpack_from("<I", d, opt + 28)[0]
secs = []
so = opt + optsz
for i in range(nsec):
    o = so + 40 * i
    name = d[o:o+8].rstrip(b"\0").decode()
    vsz, vma, rawsz, rawptr = struct.unpack_from("<IIII", d, o + 8)
    secs.append((name, vma, vsz, rawptr, rawsz))

def rva2off(rva):
    for name, vma, vsz, rawptr, rawsz in secs:
        if vma <= rva < vma + max(vsz, rawsz):
            return rawptr + (rva - vma)
    return None

def sec_of(rva):
    for name, vma, vsz, rawptr, rawsz in secs:
        if vma <= rva < vma + max(vsz, rawsz):
            return name
    return "?"

def dw(rva):
    o = rva2off(rva)
    return struct.unpack_from("<I", d, o)[0]

def dump_vt(rva, maxn=40):
    print(f"--- vtable @ RVA 0x{rva:x} (VA 0x{imagebase+rva:x}) in {sec_of(rva)}")
    for i in range(maxn):
        v = dw(rva + 4 * i)
        print(f"  [{i:2d}] +0x{4*i:02x}  0x{v:08x}  {sec_of(v-0x10000000 if v >= 0x10000000 else 0) if v>=0x10000000 else ''}")

if __name__ == "__main__":
    for a in sys.argv[1:]:
        if a.startswith("0x"):
            rva = int(a, 16)
            if rva >= imagebase:
                rva -= imagebase
            dump_vt(rva)
