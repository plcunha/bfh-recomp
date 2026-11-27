#!/usr/bin/env python3
"""vtscan.py — find which vtables (and RTTI class names) reference a guest VA.

Usage: vtscan.py <exe> <VA-hex> [--near N]
Scans .rdata/.data for dwords equal to VA, prints the vtable base (first slot =
VA-4 when the match is not slot 0? no: the match address IS a slot) and follows
the RTTI Complete Object Locator at vtable[-4] to the mangled class name.
"""
import struct, sys

def load(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    optsz = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    secs = []
    off = pe + 24 + optsz
    for i in range(nsec):
        name, vsz, va, rsz, raw = struct.unpack_from('<8sIIII', d, off + i * 40)
        secs.append((name.rstrip(b'\0').decode('latin1'), va, vsz, raw, rsz))
    return d, base, secs

def rva2off(secs, base, va):
    rva = va - base
    for n, sva, vsz, raw, rsz in secs:
        if sva <= rva < sva + max(vsz, rsz):
            return raw + (rva - sva)
    return None

def cstr(d, o, n=200):
    e = d.find(b'\0', o, o + n)
    return d[o:e].decode('latin1', 'replace')

def main():
    exe = sys.argv[1]
    want = [int(x, 16) for x in sys.argv[2].split(',')]
    d, base, secs = load(exe)
    print(f"image base 0x{base:x}")
    for w in want:
        print(f"\n=== references to 0x{w:08x} ===")
        hits = []
        for n, sva, vsz, raw, rsz in secs:
            if n not in ('.rdata', '.data'):
                continue
            body = d[raw:raw + rsz]
            needle = struct.pack('<I', w)
            i = body.find(needle)
            while i >= 0:
                if i % 4 == 0:
                    hits.append((n, base + sva + i))
                i = body.find(needle, i + 4)
        for n, va in hits:
            # vtable base: the nearest preceding dword that has a COL pointer at -4
            vt = None
            for back in range(0, 4 * 400, 4):
                cand = va - back
                o = rva2off(secs, base, cand - 4)
                if o is None:
                    continue
                col = struct.unpack_from('<I', d, o)[0]
                if not (base + 0x1000 <= col < base + 0x1300000):
                    continue
                co = rva2off(secs, base, col)
                if co is None:
                    continue
                sig, rva_off, cd, ptd, pcd = struct.unpack_from('<IIIII', d, co)
                if sig != 0:
                    continue
                to = rva2off(secs, base, ptd)
                if to is None:
                    continue
                nm = cstr(d, to + 8) if to + 8 < len(d) else '?'
                vt = (cand, nm, col)
                break
            if vt:
                print(f"  {n} slot@0x{va:08x}  vtable=0x{vt[0]:08x}  class={vt[1]}")
            else:
                print(f"  {n} slot@0x{va:08x}  (no RTTI COL found walking back)")

if __name__ == '__main__':
    main()
