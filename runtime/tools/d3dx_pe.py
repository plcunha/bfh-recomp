#!/usr/bin/env python3
"""Minimal PE32 export reader + d3dx9_29 vtable probe helpers."""
import struct, sys

P = "/root/bfh-work/poc/game/d3dx9_29.dll"
d = open(P, "rb").read()

e_lfanew = struct.unpack_from("<I", d, 0x3c)[0]
assert d[e_lfanew:e_lfanew+4] == b"PE\0\0"
coff = e_lfanew + 4
nsec, = struct.unpack_from("<H", d, coff + 2)
optsz, = struct.unpack_from("<H", d, coff + 16)
opt = coff + 20
magic, = struct.unpack_from("<H", d, opt)
imagebase, = struct.unpack_from("<I", d, opt + 28)
dd = opt + 96
exp_rva, exp_sz = struct.unpack_from("<II", d, dd)

secs = []
so = opt + optsz
for i in range(nsec):
    b = so + 40*i
    name = d[b:b+8].rstrip(b"\0").decode()
    vsz, vsa, rsz, rptr = struct.unpack_from("<IIII", d, b + 8)
    secs.append((name, vsa, vsz, rptr, rsz))

def rva2off(rva):
    for name, vsa, vsz, rptr, rsz in secs:
        if vsa <= rva < vsa + max(vsz, rsz):
            return rptr + (rva - vsa)
    raise ValueError("rva %x" % rva)

def u32(rva):
    return struct.unpack_from("<I", d, rva2off(rva))[0]

def exports():
    nfun, nname = u32(exp_rva + 20), u32(exp_rva + 24)
    afun, aname, aord = u32(exp_rva + 28), u32(exp_rva + 32), u32(exp_rva + 36)
    out = {}
    for i in range(nname):
        nrva = u32(aname + 4*i)
        off = rva2off(nrva)
        end = d.index(b"\0", off)
        nm = d[off:end].decode()
        ordi, = struct.unpack_from("<H", d, rva2off(aord) + 2*i)
        out[nm] = u32(afun + 4*ordi)
    return out

if __name__ == "__main__":
    ex = exports()
    print("imagebase %08x  sections %s" % (imagebase, [(s[0], hex(s[1]), hex(s[3])) for s in secs]))
    for a in sys.argv[1:]:
        if a in ex:
            print("%-32s RVA=%06x  VA=%08x" % (a, ex[a], imagebase + ex[a]))
        else:
            print("%-32s NOT FOUND" % a)
