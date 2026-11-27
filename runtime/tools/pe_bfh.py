#!/usr/bin/env python3
"""Minimal PE VA<->file-offset helper for /root/bfh-work/poc/game/bfheroes.exe."""
import struct, sys

EXE = "/root/bfh-work/poc/game/bfheroes.exe"
_d = open(EXE, "rb").read()
_off = struct.unpack_from("<I", _d, 0x3C)[0]
_n = struct.unpack_from("<H", _d, _off + 6)[0]
_opt = struct.unpack_from("<H", _d, _off + 20)[0]
BASE = struct.unpack_from("<I", _d, _off + 24 + 28)[0]
_sh = _off + 24 + _opt
SECS = []
for _i in range(_n):
    b = _sh + _i * 40
    _nm = _d[b:b + 8].rstrip(b"\x00").decode("latin1")
    _vs = struct.unpack_from("<I", _d, b + 8)[0]
    _va = struct.unpack_from("<I", _d, b + 12)[0]
    _rs = struct.unpack_from("<I", _d, b + 16)[0]
    _ro = struct.unpack_from("<I", _d, b + 20)[0]
    SECS.append((_nm, BASE + _va, _vs, _rs, _ro))


def va2off(va):
    for nm, sva, vs, rs, ro in SECS:
        if sva <= va < sva + max(vs, rs):
            return ro + (va - sva)
    return None


def off2va(o):
    for nm, sva, vs, rs, ro in SECS:
        if ro <= o < ro + rs:
            return sva + (o - ro)
    return None


def rd(va, n):
    o = va2off(va)
    if o is None:
        return b""
    return _d[o:o + n]


def cstr(va, maxlen=300):
    b = rd(va, maxlen)
    z = b.find(b"\x00")
    if z >= 0:
        b = b[:z]
    return b.decode("latin1", "replace")


def find_str(s):
    b = s.encode() if isinstance(s, str) else s
    out = []
    i = 0
    while True:
        i = _d.find(b, i)
        if i < 0:
            break
        va = off2va(i)
        if va is not None:
            out.append((va, i))
        i += 1
    return out


def xrefs_to(va):
    """Find 4-byte little-endian occurrences of va in the file (immediates/tables)."""
    pat = struct.pack("<I", va)
    out = []
    i = 0
    while True:
        i = _d.find(pat, i)
        if i < 0:
            break
        v = off2va(i)
        if v is not None:
            out.append(v)
        i += 1
    return out


if __name__ == "__main__":
    cmd = sys.argv[1]
    if cmd == "str":
        for va, o in find_str(sys.argv[2]):
            print(hex(va), hex(o), hex(SECS[0][1]))
    elif cmd == "xref":
        for v in xrefs_to(int(sys.argv[2], 16)):
            print(hex(v))
    elif cmd == "rd":
        va = int(sys.argv[2], 16)
        n = int(sys.argv[3], 0) if len(sys.argv) > 3 else 64
        print(rd(va, n).hex(" "))
    elif cmd == "secs":
        for s in SECS:
            print(s[0], hex(s[1]), hex(s[2]), hex(s[3]), hex(s[4]))
