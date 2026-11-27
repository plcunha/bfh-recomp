#!/usr/bin/env python3
"""Resolve a guest vtable VA -> C++ class name via MSVC RTTI (CompleteObjectLocator).

usage: vtclass.py 0xe06254 0xdf363c ...
       vtclass.py --slots 0xe06254     (also dump the first 60 slots)
Image base is 0x400000; COL/TypeDescriptor pointers are image-relative (RVA) on VC8.
"""
import struct, sys
sys.path.insert(0, "/root/bfh-work/bfh-runtime/tools")
import pe_bfh as P

BASE = 0x400000


def dw(va):
    d = P.rd(va, 4)
    if len(d) < 4:
        return None
    return struct.unpack("<I", d)[0]


def rd(va, n):
    return P.rd(va, n)


def cstr(va, n=256):
    d = rd(va, n)
    return d.split(b"\x00")[0].decode("latin1", "replace")


def vtclass(vt):
    col = dw(vt - 4)
    if not col:
        return None, "no COL ptr"
    if len(rd(col, 20)) < 20:
        return None, "COL unmappable"
    sig, off, cdoff, td, chd = struct.unpack("<IIIII", rd(col, 20))
    if sig != 0:
        return None, "bad signature 0x%x" % sig
    td_va = td              # absolute VA in this image (no reloc section)
    # TypeDescriptor: [0]=vftable [4]=spare [8..]=mangled name (inline)
    nm = cstr(td_va + 8)
    if not nm:
        return None, "empty name"
    return nm, "ok"


def dump(vt, n=60):
    cls, st = vtclass(vt)
    print("=== vtable 0x%08x  class=%s (%s)" % (vt, cls, st))
    for i in range(n):
        v = dw(vt + i * 4)
        if v is None:
            break
        tag = "code" if 0x400000 <= v < 0x1000000 else ("NULL" if v == 0 else "data")
        print("  +0x%03x [%2d] = 0x%08x (%s)" % (i * 4, i, v, tag))


if __name__ == "__main__":
    args = sys.argv[1:]
    slots = False
    if args and args[0] == "--slots":
        slots = True
        args = args[1:]
    for a in args:
        vt = int(a, 16)
        cls, st = vtclass(vt)
        print("0x%08x -> %s (%s)" % (vt, cls, st))
        if slots:
            dump(vt)
