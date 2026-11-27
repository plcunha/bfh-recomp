#!/usr/bin/env python3
"""rtti.py <exe> <vtableVA> — print class hierarchy (base classes) via RTTI."""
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

def cstr(d, o, n=300):
    e = d.find(b'\0', o, o + n)
    return d[o:e].decode('latin1', 'replace')

def main():
    d, base, secs = load(sys.argv[1])
    vt = int(sys.argv[2], 16)
    o = rva2off(secs, base, vt - 4)
    col = struct.unpack_from('<I', d, o)[0]
    co = rva2off(secs, base, col)
    sig, roff, cdoff, ptd, pcd = struct.unpack_from('<IIIII', d, co)
    to = rva2off(secs, base, ptd)
    td = rva2off(secs, base, ptd)
    tdname = cstr(d, td + 8)
    print(f"vtable 0x{vt:08x}  class {tdname}  (metas={cdoff:#x})")
    if not pcd:
        print("  no class descriptor"); return
    cd = rva2off(secs, base, pcd)
    # RTTIClassHierarchyDescriptor: signature, attributes, numBaseClasses, pBaseClassArray
    csig, attr, nbase, pbca = struct.unpack_from('<IIII', d, cd)
    print(f"  classdesc sig={csig} attr={attr} nbase={nbase}")
    boa = rva2off(secs, base, pbca)
    for i in range(nbase):
        pbc = struct.unpack_from('<I', d, boa + 4 * i)[0]
        bo = rva2off(secs, base, pbc)
        bca = rva2off(secs, base, pbc)
        # RTTIBaseClassDescriptor: pTypeDescriptor, numContainedBases, PMD(3 dwords), attributes
        ptd2, ncont, mdisp, pdisp, vdisp, battr = struct.unpack_from('<IIIIII', d, bo)
        t2 = rva2off(secs, base, ptd2)
        print(f"    base[{i}] {cstr(d, t2 + 8):55s} ncont={ncont} mdisp={mdisp:#x} attr={battr:#x}")

if __name__ == '__main__':
    main()
