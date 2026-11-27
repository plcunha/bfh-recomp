#!/usr/bin/env python3
"""Map bfheroes.exe IAT slots (the `call *0x12b9xxx` targets) to their import names.

The lift keeps the IAT indirection: an import call in the guest appears as
`call *0x12b9xxx`, and the offset inside the guest's IAT says WHICH Win32/CRT
entry the game is calling.  Without this map an address like 0x12b93d4 is
opaque, and "the HLE stub for X is wrong" cannot even be stated.

usage: iat_map.py [va ...]     (no args = dump every slot)
"""
import struct
import sys

EXE = "/root/bfh-work/poc/game/bfheroes.exe"

# sections measured with `objdump -h bfheroes.exe`
SEC = [
    (".text", 0x00401000, 0x00000400, 0x0091d9af),
    (".rdata", 0x00d1f000, 0x0091de00, 0x003d1ae6),
    (".data", 0x010f1000, 0x00cefa00, 0x00065a00),
    (".idata", 0x012b8000, 0x00d55400, 0x00008462),
    (".rsrc", 0x012c1000, 0x00d5da00, 0x0000131c),
]


def va2off(va):
    for _n, vma, off, size in SEC:
        if vma <= va < vma + size:
            return off + (va - vma)
    return None


def build(d):
    """Return {iat_va: 'dll!name'} for every import thunk."""
    m = {}
    o = va2off(0x012b8000)
    desc = o
    while True:
        ilt, _ts, _fc, name_rva, iat = struct.unpack_from("<5I", d, desc)
        if not any((ilt, name_rva, iat)):
            break
        dll_o = va2off(name_rva)
        dll = d[dll_o:d.index(b"\0", dll_o)].decode("ascii", "replace")
        t = va2off(ilt if ilt else iat)
        slot = iat
        while True:
            v = struct.unpack_from("<I", d, t)[0]
            if v == 0:
                break
            if v & 0x80000000:                      # import by ordinal
                nm = "#%u" % (v & 0xffff)
            else:
                o2 = va2off(v)
                if o2 is None:                      # ILT entries hold RVAs
                    o2 = va2off(v + 0x400000)
                if o2 is None:                      # neither VA nor RVA: not a name
                    slot += 4; t += 4; continue
                nm = d[o2 + 2:d.index(b"\0", o2 + 2)].decode("ascii", "replace")
            m[slot] = "%s!%s" % (dll, nm)
            slot += 4
            t += 4
        desc += 20
    return m


def main():
    d = open(EXE, "rb").read()
    m = build(d)
    want = [int(a, 16) for a in sys.argv[1:]]
    if not want:
        for va in sorted(m):
            print("%08x %s" % (va, m[va]))
        return
    for va in want:
        print("%08x %s" % (va, m.get(va, "<not an IAT slot>")))


if __name__ == "__main__":
    main()
