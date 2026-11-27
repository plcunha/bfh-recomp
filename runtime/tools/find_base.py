import struct
with open('/root/bfh-work/poc/game/bfheroes.exe', 'rb') as f:
    data = f.read()

def guest_to_file(gaddr):
    rva = gaddr - 0x400000
    if 0x1000 <= rva < 0x1000 + 0x91da00: return rva - 0x1000 + 0x400
    if 0x91f000 <= rva < 0x91f000 + 0x3d1c00: return rva - 0x91f000 + 0x91de00
    if 0xcf1000 <= rva < 0xcf1000 + 0x65a00: return rva - 0xcf1000 + 0xcefa00
    return None

def is_codepen(v):
    return 0x00400000 <= v <= 0x00FFFFFF

def find_base(occ_guest):
    fo = guest_to_file(occ_guest)
    # walk backward: keep while previous entry is a code pointer AND not a stub
    # Base = first slot such that everything from base..occ are code ptrs and base-1 is not
    i = 0
    while True:
        off = fo - (i+1)*4
        if off < 0: break
        val = struct.unpack('<I', data[off:off+4])[0]
        if not is_codepen(val):
            # base is at off+4 = the entry we didn't reject; but if val==stub continue? no -> base boundary here
            base_guest = occ_guest - i*4
            return base_guest, i
        i += 1
    base_guest = occ_guest - i*4
    return base_guest, i

for occ_rva, label in [(0x944074,"A"),(0x96bffc,"B"),(0x96fc1c,"C")]:
    occ = 0x400000 + occ_rva
    base, nback = find_base(occ)
    slot_off = occ - base
    print(f"\n=== creator-vt-{label}: occ=0x{occ:08x} base=0x{base:08x} slot_offset=+0x{slot_off:x} (slot {slot_off//4}) ===")
    fo = guest_to_file(base)
    print(f"  base file=0x{fo:x}")
    # Dump from base, 60 slots, mark special
    specials = {0x74e45f:"FACTORY",0x46667d:"CREATOR",0x74d4e0:"CTOR",0x8ae58a:"stub"}
    for i in range(0, 64):
        off = fo + i*4
        if off < 0 or off+4 > len(data): break
        v = struct.unpack('<I', data[off:off+4])[0]
        m = specials.get(v,"")
        mstr = f"  <<< {m}" if m else ""
        print(f"    +0x{i*4:03x} [{i:2d}] = 0x{v:08x}{mstr}")
    print()
