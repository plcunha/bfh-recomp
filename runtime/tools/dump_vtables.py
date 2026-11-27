import struct

with open('/root/bfh-work/poc/game/bfheroes.exe', 'rb') as f:
    data = f.read()

# Guest address = 0x400000 + RVA. Convert guest->file_offset.
def guest_to_file(gaddr):
    rva = gaddr - 0x400000
    if 0x1000 <= rva < 0x1000 + 0x91da00:      # .text
        return rva - 0x1000 + 0x400
    elif 0x91f000 <= rva < 0x91f000 + 0x3d1c00:  # .rdata
        return rva - 0x91f000 + 0x91de00
    elif 0xcf1000 <= rva < 0xcf1000 + 0x65a00:   # .data raw
        return rva - 0xcf1000 + 0xcefa00
    else:
        return None

def dump_vtable(gaddr, nslots=70, label=""):
    fo = guest_to_file(gaddr)
    print(f"\n=== {label} vtable @ guest 0x{gaddr:08x} (file 0x{fo if fo else 0:x}) ===")
    if fo is None:
        print("  NOT MAPPABLE (BSS / runtime)")
        return
    for i in range(nslots):
        off = fo + i*4
        if off + 4 > len(data): break
        val = struct.unpack('<I', data[off:off+4])[0]
        if 0x00400000 <= val <= 0x00FFFFFF:
            tag = "code"
        elif val == 0:
            tag = "NULL"
        else:
            tag = "data"
        marker = ""
        if val == 0x74e45f: marker = "  <<< FACTORY"
        if val == 0x46667d: marker = "  <<< CREATOR"
        if val == 0x74d4e0: marker = "  <<< CTOR"
        if val in (0x008ae58a,): tag = "stub"
        print(f"  +0x{i*4:03x} [slot {i:2d}] = 0x{val:08x} ({tag}){marker}")

# esi vtable = 0xe1e864 (should have factory at +0x108)
dump_vtable(0xe1e864, 80, "esi/scene-manager (has factory@0xe1e96c=base+0x108)")
# Camera vtable
dump_vtable(0xe1eb3c, 40, "Camera instance")

# Now the 3 vtables containing creator: base unknown. Find base by scanning backward.
for occ_rva, label in [(0x944074, "creator-vt-A"), (0x96bffc, "creator-vt-B"), (0x96fc1c, "creator-vt-C")]:
    occ_guest = 0x400000 + occ_rva
    # scan back to find start: a run preceded by something that is not a code pointer
    fo = guest_to_file(occ_guest)
    print(f"\n=== {label}: creator@guest 0x{occ_guest:08x}, scanning back for base ===")
    # Find a plausible base: scan back until we hit a slot that is 0 or a data ptr or runs into a different vtable
    for back in range(0, 0x400, 4):
        off = fo - back
        if off < 4: break
        val = struct.unpack('<I', data[off-4:off])[0]
        # candidate base: previous slot is not code pointer (= start of vtable)
        if not (0x00400000 <= val <= 0x00FFFFFF) or val == 0:
            base_guest = occ_guest - back
            slot_off = back
            print(f"  candidate base @ guest 0x{base_guest:08x}, creator at slot offset +0x{slot_off:x} (slot {slot_off//4})")
            # Check a few: what's at base-4?
            prev = struct.unpack('<I', data[off-8:off-4])[0] if off-8>=0 else 0xffffffff
            print(f"    base-4 = 0x{prev:08x}")
            break
