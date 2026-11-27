import struct
with open('/root/bfh-work/poc/game/bfheroes.exe', 'rb') as f:
    data = f.read()

targets = [
    (0x74e45f, "0x74e45f (Camera factory)"),
    (0x46667d, "0x46667d (Camera creator)"),
    (0x74d4e0, "0x74d4e0 (Camera ctor)"),
    (0xe1eb3c, "0xe1eb3c (Camera vtable)"),
    (0xe06444, "0xe06444 (PCO vtable)"),
    (0xe06254, "0xe06254 (PCO sub-vtable)"),
]

for val, label in targets:
    target = struct.pack('<I', val)
    idx = 0
    count = 0
    print(f"=== {label} ===")
    while True:
        idx = data.find(target, idx)
        if idx == -1 or count >= 12:
            break
        print(f"  file_offset=0x{idx:x}")
        start = max(0, idx - 12)
        end = min(len(data), idx + 16 + len(target))
        ctx = data[start:end]
        # Determine ELF section: .text starts ~0x1000, .rdata starts ~0xc00000+
        if idx < 0xc00000:
            section = "likely .text or code"
        else:
            section = "likely .rdata data/vtable"
        print(f"    {section}: {ctx.hex()}")
        idx += 4
        count += 1
    if count == 0:
        print("  (not found)")
    print()