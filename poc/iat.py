#!/usr/bin/env python3
"""Minimal PE import-table resolver: IAT RVA -> (dll, symbol)."""
import struct, sys

def parse(path):
    d = open(path, 'rb').read()
    e_lfanew = struct.unpack_from('<I', d, 0x3c)[0]
    assert d[e_lfanew:e_lfanew+4] == b'PE\0\0'
    coff = e_lfanew + 4
    nsec, = struct.unpack_from('<H', d, coff+2)
    opt_size, = struct.unpack_from('<H', d, coff+16)
    opt = coff + 20
    magic, = struct.unpack_from('<H', d, opt)
    pe32p = magic == 0x20b
    dd_off = opt + (112 if pe32p else 96)
    imp_rva, imp_size = struct.unpack_from('<II', d, dd_off + 8*1)
    secs = []
    so = opt + opt_size
    for i in range(nsec):
        b = so + 40*i
        name = d[b:b+8].rstrip(b'\0').decode()
        vsize, vaddr, rsize, raddr = struct.unpack_from('<IIII', d, b+8)
        secs.append((name, vaddr, max(vsize, rsize), raddr))
    def rva2off(rva):
        for name, vaddr, size, raddr in secs:
            if vaddr <= rva < vaddr + size:
                return raddr + (rva - vaddr)
        return None
    out = {}
    o = rva2off(imp_rva)
    while True:
        ilt, ts, fc, name_rva, iat = struct.unpack_from('<IIIII', d, o)
        if name_rva == 0 and iat == 0:
            break
        dll = d[rva2off(name_rva):d[rva2off(name_rva)]+64].split(b'\0')[0].decode()
        t = rva2off(ilt or iat)
        k = 0
        while True:
            v, = struct.unpack_from('<I', d, t + 4*k)
            if v == 0:
                break
            if v & 0x80000000:
                out[iat + 4*k] = (dll, f"ord_{v & 0xffff}")
            else:
                hn = rva2off(v & 0x7fffffff)
                nm = d[hn+2:hn+2+128].split(b'\0')[0].decode(errors='replace')
                out[iat + 4*k] = (dll, nm)
            k += 1
        o += 20
    return out

if __name__ == '__main__':
    path = sys.argv[1]
    table = parse(path)
    for a in sys.argv[2:]:
        rva = int(a, 0) - (0x400000 if int(a, 0) >= 0x400000 else 0)
        # accept either RVA or VA assuming image base from header
        hit = table.get(rva)
        print(a, '->', hit)
