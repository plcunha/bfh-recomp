import struct

with open('/root/bfh-work/poc/game/bfheroes.exe', 'rb') as f:
    data = f.read()

# .rdata: raw=0x91de00, RVA=0x91f000, size=0x3d1c00
# .text: raw=0x400, RVA=0x1000, size=0x91da00

def raw_to_rva(raw_off):
    if 0x400 <= raw_off < 0x400 + 0x91da00:
        return raw_off - 0x400 + 0x1000
    elif 0x91de00 <= raw_off < 0x91de00 + 0x3d1c00:
        return raw_off - 0x91de00 + 0x91f000
    elif 0xcefa00 <= raw_off < 0xcefa00 + 0x65a00:
        return raw_off - 0xcefa00 + 0xcf1000
    else:
        return raw_off  # can't map

# 1. Identify which RVA has 0x74e45f and find its vtable base
target1 = struct.pack('<I', 0x74e45f)
idx = data.find(target1)
rva_74e45f = raw_to_rva(idx)
print(f"=== 0x74e45f at RVA 0x{rva_74e45f:x} ===")
print(f"  raw=0x{idx:x}")
for offset in [0x00, 0x40, 0x80, 0x100, 0x108]:
    check_rva = rva_74e45f - offset
    check_raw = idx - offset
    if check_raw >= 0 and check_raw < len(data):
        val = struct.unpack('<I', data[check_raw:check_raw+4])[0]
        print(f"  vtable_base-0x{offset:x} (RVA 0x{check_rva:x}): contains 0x{val:08x}")

# 2. For each occurrence of 0x46667d, identify vtable base and slot offset
target2 = struct.pack('<I', 0x46667d)
idx = 0
occ = 0
while True:
    idx = data.find(target2, idx)
    if idx == -1: break
    rva = raw_to_rva(idx)
    print(f"\n=== 0x46667d occurrence #{occ} at RVA 0x{rva:x} (raw=0x{idx:x}) ===")
    
    # Scan backwards to find vtable base (look for 0x008ae58a sentinel or non-function pattern)
    # The vtables have 0x008ae58a as a sentinel for unimplemented pure virtual
    base_guess = idx
    for search_offset in [0x00, -0x40, -0x80, -0xc0, -0x100, -0x140, -0x180]:
        check_idx = idx + search_offset
        if check_idx < 0: continue
        if search_offset == 0:
            est_slot = 0
            print(f"  At this position: slot offset 0x00 from search start")
        else:
            print(f"  If vtable_base at -0x{-search_offset:x}: slot offset = 0x{-search_offset:x}")
    
    # Show 20 entries before and after
    start = idx - 0x30
    end = min(len(data), idx + 0x60)
    print(f"  Vtable entries (hex dump {start:x}-{end:x}):")
    for row_start in range(start, end, 0x20):
        row = data[row_start:min(end, row_start+0x20)]
        hex_str = ' '.join(f'{b:02x}' for b in row)
        print(f"  0x{raw_to_rva(row_start):05x}: {hex_str}")
        # decode u32
        words = []
        for w in range(0, min(len(row), 0x20), 4):
            if row_start + w + 4 <= len(data):
                v = struct.unpack('<I', data[row_start+w:row_start+w+4])[0]
                words.append(f"0x{v:08x}")
        print(f"                {' '.join(words)}")
    
    idx += 4
    occ += 1

# 3. Find the known vtables: e06444, e06254, e1eb3c, e1ed2c
print("\n=== Known vtable addresses in .rdata ===")
for vaddr in [0xe06444, 0xe06254, 0xe1eb3c, 0xe1ed2c, 0xd2b0fc]:
    # For these addresses in the exe: they're RVAs since the exe is loaded at 0x00400000
    # But in the file, .rdata starts at RVA 0x91f000, so addresses below that are in .text or elsewhere
    # Actually, the guest address is the RVA: 0xe06444 is in .rdata range (0x91f000 to 0xcefae6)
    # File offset = (RVA - 0x91f000) + 0x91de00
    if 0x91f000 <= vaddr < 0x91f000 + 0x3d1c00:
        file_off = vaddr - 0x91f000 + 0x91de00
    elif 0x1000 <= vaddr < 0x1000 + 0x91da00:
        file_off = vaddr - 0x1000 + 0x400
    else:
        print(f"  vtable 0x{vaddr:05x}: can't map")
        continue
    
    if file_off < len(data):
        print(f"  vtable 0x{vaddr:05x} at file_offset=0x{file_off:x}:")
        # Read first 20 entries
        for i in range(20):
            off = file_off + i*4
            if off + 4 <= len(data):
                val = struct.unpack('<I', data[off:off+4])[0]
                print(f"    slot[{i}] = +0x{i*4:x}: 0x{val:08x}")