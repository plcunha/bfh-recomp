#!/usr/bin/env python3
"""Find direct call rel32 references to one or more target VAs, plus raw dword refs."""
import struct, sys
import pefile

PE_PATH = '/root/bfh-work/recomp/bin/bfheroes.exe'
pe = pefile.PE(PE_PATH, fast_load=True)
IB = pe.OPTIONAL_HEADER.ImageBase
SECS = [(IB + s.VirtualAddress, s.PointerToRawData, s.SizeOfRawData, s.Name.rstrip(b'\0').decode()) for s in pe.sections]
RAW = open(PE_PATH, 'rb').read()

def va_to_off(va):
    for base, ptr, size, name in SECS:
        if base <= va < base + size:
            return ptr + (va - base)
    return None

def off_to_va(off):
    for base, ptr, size, name in SECS:
        if ptr <= off < ptr + size:
            return (IB + (off - ptr) + (base - IB)), name
    return None, None

targets = [int(x, 16) for x in sys.argv[1:]]
for t in targets:
    print(f"=== target {t:#x} ===")
    # call rel32 = E8 <rel32>
    hits = []
    for base, ptr, size, name in SECS:
        if name != '.text':
            continue
        blob = RAW[ptr:ptr+size]
        # E8 followed by rel32
        i = 0
        while True:
            i = blob.find(b'\xe8', i)
            if i < 0:
                break
            if i + 5 <= len(blob):
                rel = struct.unpack('<i', blob[i+1:i+5])[0]
                src_va = base + i
                if (src_va + 5 + rel) & 0xffffffff == t:
                    hits.append(src_va)
            i += 1
    print("  direct calls:", [hex(h) for h in hits])
    # raw dword pointer refs anywhere (vtables, descriptors)
    pat = struct.pack('<I', t)
    refs = []
    start = 0
    while True:
        j = RAW.find(pat, start)
        if j < 0:
            break
        va, name = off_to_va(j)
        refs.append((hex(va) if va else hex(j), name))
        start = j + 1
    print("  dword refs:", refs[:40], f"(total {len(refs)})")
