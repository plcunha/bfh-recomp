#!/usr/bin/env python3
"""vtdump.py <exe> <vtableVA> [nslots] — dump slots with RTTI class name and
matching lifted symbol names (from `nm /tmp/bfh-presstop`)."""
import struct, sys, subprocess, re, bisect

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

def symmap(binary):
    out = subprocess.run(['nm', '--defined-only', binary], capture_output=True, text=True).stdout
    m = {}
    for ln in out.splitlines():
        p = ln.split()
        if len(p) != 3:
            continue
        a, t, n = p
        if t.lower() not in ('t', 'w'):
            continue
        mm = re.match(r'(?:sub|swf_sub|sub)_([0-9a-fA-F]{8})(?:_lifted)?$', n)
        if mm:
            m.setdefault(int(mm.group(1), 16), []).append(n)
    return m

def main():
    exe, vt = sys.argv[1], int(sys.argv[2], 16)
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 60
    d, base, secs = load(exe)
    syms = symmap('/tmp/bfh-presstop')
    o = rva2off(secs, base, vt - 4)
    col = struct.unpack_from('<I', d, o)[0]
    co = rva2off(secs, base, col)
    sig, ro, cd, ptd, pcd = struct.unpack_from('<IIIII', d, co)
    to = rva2off(secs, base, ptd)
    print(f"vtable 0x{vt:08x} class {cstr(d, to + 8)}")
    for i in range(n):
        oo = rva2off(secs, base, vt + 4 * i)
        if oo is None:
            break
        f = struct.unpack_from('<I', d, oo)[0]
        nm = ','.join(syms.get(f, [])) if f else ''
        print(f"  [0x{4*i:03x}] 0x{f:08x}  {nm}" + ('  <-- COM magic' if f >= 0xE0000000 else ''))

if __name__ == '__main__':
    main()
