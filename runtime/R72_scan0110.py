#!/usr/bin/env python3
"""Varre TODO o .text do bfheroes.exe por `mov byte [reg+0x110], imm`
para provar por eliminacao quem pode ligar o flag de shutdown do NetClient."""
import pefile

pe = pefile.PE('/root/bfh-work/poc/game/bfheroes.exe')
ib = pe.OPTIONAL_HEADER.ImageBase
REGS = ['eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi']
for s in pe.sections:
    if b'.text' not in s.Name:
        continue
    data = s.get_data()
    va = ib + s.VirtualAddress
    hits = []
    for i in range(len(data) - 7):
        if data[i] != 0xC6:
            continue
        md = data[i + 1]
        # c6 /0 = mov r/m8, imm8.  Aqui interessa o disp32 = 0x110:
        # mod=10 (0x80), reg=000 (imm8), rm = registrador base (4=SIB, 5=sem base)
        if (md >> 6) != 2 or ((md >> 3) % 8) != 0:
            continue
        if data[i + 2:i + 6] != b'\x10\x01\x00\x00':
            continue
        hits.append((va + i, md % 8, data[i + 6]))
    print(".text 0x%08x..0x%08x (%d bytes): %d x mov byte [reg+0x110],imm8"
          % (va, va + len(data), len(data), len(hits)))
    for a, r, imm in hits:
        print("  0x%08x  [%s+0x110] = %d" % (a, REGS[r], imm))
