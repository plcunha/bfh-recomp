#!/usr/bin/env python3
"""Seeds for the regions of bfheroes.exe .text that the IDA list (out/seeds.txt)
does not cover.

That list is a closure from named functions, so a third of the .text -- C++
virtual methods, callbacks and template instantiations only ever reached through
a pointer table -- has no entry at all.  Interpreting those with genexec is what
breaks the boot: it runs off the end of a function into data.  They are lifted
like everything else, from seeds found by a linear sweep of each gap:

  * the first byte of the region,
  * the first byte after a terminator (ret/retn) and the padding behind it,
  * the first byte after a run of >=2 int3,
  * an in-region target of a call/jmp rel32,
  * a "push ebp" prologue (55 8b ec | 55 8d 6c 24 | 55 83 ec | 55 81 ec) and
    the MSVC hot-patch form (8b ff 55 ...), where the byte before is padding.

A false entry only costs a wasted function (nothing calls it); a missed one is a
function the interpreter would have to run, so the sweep errs on the side of
more entries.

Usage: tools/gap_seeds.py <exe> <seeds-in> <seeds-out> [min-gap]
"""
import sys
import pefile
from capstone import *

EXE = sys.argv[1]
SEEDS_IN = sys.argv[2]
OUT = sys.argv[3]
MIN_GAP = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0x400

pe = pefile.PE(EXE)
IB = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()
text = [s for s in pe.sections if s.Name.startswith(b'.text')][0]
T0 = IB + text.VirtualAddress
T1 = T0 + text.Misc_VirtualSize

have = set()
for ln in open(SEEDS_IN):
    ln = ln.strip()
    if ln and not ln.startswith('#'):
        have.add(int(ln, 16))
addrs = sorted(a for a in have if T0 <= a < T1)

gaps = []
prev = T0
for a in addrs:
    if a - prev > MIN_GAP:
        gaps.append((prev, a))
    prev = max(prev, a + 1)
if T1 - prev > MIN_GAP:
    gaps.append((prev, T1))

md = Cs(CS_ARCH_X86, CS_MODE_32)
TD = img
TERM = ('ret', 'retf', 'retn')
PAD = (0xcc, 0x90)

def pread(a):
    return TD[a - IB]

def is_prologue(p):
    o = p - IB
    if o + 4 > len(TD):
        return False
    c = TD[o]
    if c == 0x55:
        n = TD[o + 1:o + 4]
        if n[0] == 0x8b and n[1] == 0xec: return True
        if n[0] == 0x8d and n[1] == 0x6c and n[2] == 0x24: return True
        if n[0] in (0x83, 0x81) and n[1] == 0xec: return True
        return False
    return c == 0x8b and TD[o + 1] == 0xff          # mov edi,edi (hot patch)

seeds = set()
stats = {'gap_start': 0, 'after_term': 0, 'after_int3': 0, 'call': 0, 'prologue': 0}

for g0, g1 in gaps:
    seeds.add(g0); stats['gap_start'] += 1
    p = g0
    while p < g1:
        # a new function may start here (after a terminator/int3 run, or as a
        # prologue right after padding)
        for addr, size, mn, ops in md.disasm_lite(bytes(TD[p - IB:p - IB + 16]), p):
            if mn in TERM:
                q = p + size
                while q < g1 and pread(q) in PAD:
                    q += 1
                if q < g1:
                    seeds.add(q); stats['after_term'] += 1
                    p = q
                else:
                    p = q
                break
            if mn == 'int3':
                q = p
                while q < g1 and pread(q) == 0xcc:
                    q += 1
                if q < g1 and q != p:
                    seeds.add(q); stats['after_int3'] += 1
                    p = q
                else:
                    p = q
                break
            if mn in ('call', 'jmp') and '0x' in ops:
                try:
                    t = int(ops.split()[0], 16)
                except ValueError:
                    t = -1
                if g0 <= t < g1:
                    seeds.add(t); stats['call'] += 1
            if is_prologue(p) and (p == g0 or pread(p - 1) in PAD or pread(p - 1) in (0xc3, 0xc2)):
                if p != g0:
                    seeds.add(p); stats['prologue'] += 1
            p += size
            break
        else:
            p += 1

new = seeds - have
with open(OUT, 'w') as f:
    for a in sorted(have | seeds):
        f.write(f"{a:08x}\n")
print(f"gaps {len(gaps)}  covering {sum(b_ - a for a, b_ in gaps) / 1048576:.2f} MB of .text")
print("seed sources:", stats)
print(f"new seeds {len(new)}   total {len(have | seeds)}")
