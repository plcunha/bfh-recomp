import struct
with open('/root/bfh-work/poc/game/bfheroes.exe', 'rb') as f:
    data = f.read()

# PE info
# .text is typically first, .rdata is after
# Let's find the sections
# DOS header -> e_lfanew at 0x3C
e_lfanew = struct.unpack('<I', data[0x3C:0x40])[0]
print(f"e_lfanew = 0x{e_lfanew:x}")

# NT headers
num_sections = struct.unpack('<H', data[e_lfanew+6:e_lfanew+8])[0]
sections_offset = e_lfanew + 0xF8  # for PE32

print(f"Number of sections: {num_sections}")
for i in range(num_sections):
    sec = sections_offset + i * 40
    name = data[sec:sec+8].rstrip(b'\x00').decode('ascii', errors='replace')
    vaddr = struct.unpack('<I', data[sec+12:sec+16])[0]
    vsize = struct.unpack('<I', data[sec+8:sec+12])[0]
    raw_off = struct.unpack('<I', data[sec+20:sec+24])[0]
    raw_sz = struct.unpack('<I', data[sec+16:sec+20])[0]
    print(f"  {name}: vaddr=0x{vaddr:05x} vsize=0x{vsize:x} raw=0x{raw_off:x} raw_sz=0x{raw_sz:x}")

# Now let's analyze the 0x74e45f context
target = struct.pack('<I', 0x74e45f)
idx = data.find(target)
print(f"\n=== 0x74e45f at file_offset=0x{idx:x} ===")
# Let's read the whole table it's in - show 0x40 bytes before and after
start = idx - 0x40
end = min(len(data), idx + 0x80)
chunk = data[start:end]
print(f"Hex ({start:x}-{end:x}):")
print(chunk.hex())
print("\nAs u32 table (offset, value, type):")
for i in range(0, len(chunk), 4):
    off = start + i
    val = struct.unpack('<I', chunk[i:i+4])[0]
    # Determine if it's a text pointer
    if 0x00400000 <= val <= 0x00FFFFFF:
        kind = "code" if (0x00400000 <= val <= 0x00B00000) else "rdata"
        print(f"  0x{off:x}: 0x{val:08x} <- .{kind}")

# Now analyze each of the 3 occurrences of 0x46667d 
print("\n=== 0x46667d occurrences ===")
target2 = struct.pack('<I', 0x46667d)
idx = 0
while True:
    idx = data.find(target2, idx)
    if idx == -1: break
    print(f"\nAt file_offset=0x{idx:x}:")
    start = max(0, idx - 0x40)
    end = min(len(data), idx + 0x80)
    chunk = data[start:end]
    print(f"Hex ({start:x}-{end:x}):")
    print(chunk.hex())
    print("As u32 table:")
    for i in range(0, min(len(chunk), 0x80), 4):
        off = start + i
        if off + 4 > len(data): break
        val = struct.unpack('<I', data[off:off+4])[0]
        if 0x00400000 <= val <= 0x00FFFFFF:
            kind = "code" if (0x00400000 <= val <= 0x00B00000) else "rdata"
            print(f"  0x{off:x}: 0x{val:08x} ({kind})")
        elif val == 0:
            print(f"  0x{off:x}: 0x00000000 (NULL)")
        elif val < 0x00400000:
            print(f"  0x{off:x}: 0x{val:08x} (low)")
        else:
            print(f"  0x{off:x}: 0x{val:08x}")
    idx += 1