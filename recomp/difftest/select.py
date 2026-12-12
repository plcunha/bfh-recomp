#!/usr/bin/env python3
"""Picks functions the differential test can execute in isolation.

A function qualifies when it is self contained: it calls nothing, every branch stays inside its own recorded
ranges, its last instruction is a ret, and it touches nothing the emulator cannot model (I/O ports, cpuid, rdtsc,
interrupts, the fs: segment). The instruction mix is reported so the sample can be checked for coverage of the forms
the lifter had to be extended with.
"""
import argparse
import collections
import random
import sys

import capstone

SKIP_MNEMONICS = {"call", "int", "int1", "int3", "into", "in", "out", "insb", "insw", "insd", "outsb", "outsw",
                  "outsd", "hlt", "iretd", "iret", "cpuid", "rdtsc", "rdrand", "lcall", "ljmp", "retf", "sysenter",
                  "sysexit", "ud2", "xlatb"}
FORCED = [0x406680]  # fcomi/fcmov{ b, nb } : the x87 forms added in this pass
# Instruction forms the lifter only learned in this pass. Any self-contained function that contains one is pulled into
# the sample, so the differential test covers the new translation and not just the old one.
TARGET_FORMS = {"fcomi", "fucomi", "fcomip", "fcmovb", "fcmovnb", "fcmove", "fcmovne", "loopne", "loope", "rdtsc",
                "movapd", "movaps", "cvttsd2si", "cvttss2si", "into", "movd"}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("exe")
    ap.add_argument("functions")
    ap.add_argument("out")
    ap.add_argument("--max", type=int, default=300)
    ap.add_argument("--seed", type=int, default=1234)
    a = ap.parse_args()

    data = open(a.exe, "rb").read()
    import pefile
    pe = pefile.PE(data=data, fast_load=True)
    sec = next(s for s in pe.sections if s.Name.startswith(b".text"))
    code_lo = pe.OPTIONAL_HEADER.ImageBase + sec.VirtualAddress
    code_hi = code_lo + sec.Misc_VirtualSize
    code = data[sec.PointerToRawData: sec.PointerToRawData + sec.SizeOfRawData]

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    def decode(lo, hi):
        out, pos = [], lo
        while pos < hi:
            i = next(md.disasm(code[pos - code_lo: pos - code_lo + 16], pos), None)
            if i is None:
                return None
            out.append(i)
            pos += i.size
        return out

    cands, forced = [], set()
    stats = collections.Counter()
    for line in open(a.functions):
        entry_s, _name, ranges_s = line.split()
        entry = int(entry_s, 16)
        rs = []
        ok = True
        for r in ranges_s.split(","):
            lo, hi = (int(x, 16) for x in r.split("-"))
            if lo < code_lo or hi > code_hi:
                ok = False
                break
            rs.append((lo, hi))
        if not ok:
            continue
        ins = []
        for lo, hi in rs:
            d = decode(lo, hi)
            if d is None:
                ins = None
                break
            ins.extend(d)
        if not ins or not (3 <= len(ins) <= 90):
            continue
        if ins[-1].mnemonic not in ("ret", "repz ret"):
            continue
        bad = False
        for i in ins:
            if i.mnemonic in SKIP_MNEMONICS or i.mnemonic.startswith("in") or i.mnemonic.startswith("out"):
                bad = True
                break
            if any(o.type == capstone.x86.X86_OP_MEM and o.mem.segment == capstone.x86.X86_REG_FS
                   for o in i.operands):
                bad = True
                break
            if i.mnemonic.startswith("j") and not (i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM):
                bad = True
                break
            if i.mnemonic.startswith("j") and i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM:
                t = i.operands[0].imm & 0xFFFFFFFF
                if not any(lo <= t < hi for lo, hi in rs):
                    bad = True
                    break
        if bad:
            continue
        for i in ins:
            stats[i.mnemonic] += 1
        if any(i.mnemonic in TARGET_FORMS or (i.mnemonic in ("push", "pop") and i.op_str.strip() in ("es", "ds", "cs", "ss", "fs", "gs"))
               for i in ins):
            stats["*target-form*"] += 1
            forced.add(entry)
        cands.append((entry, rs, len(ins)))

    random.seed(a.seed)
    random.shuffle(cands)
    picked, seen = [], set(forced)
    for entry, rs, n in cands:
        if entry in seen:
            continue
        picked.append((entry, rs, n))
        seen.add(entry)
        if len(picked) >= a.max:
            break
    picked = [(e, rs, n) for e, rs, n in cands if e in forced] + picked

    with open(a.out, "w") as f:
        f.write("# entry ranges ninsn\n")
        for entry, rs, n in picked:
            f.write(f"{entry:08x} {','.join(f'{lo:08x}-{hi:08x}' for lo, hi in rs)} {n}\n")
    total = sum(1 for _ in open(a.functions))
    print(f"{len(cands)} self-contained candidates out of {total} functions; wrote {len(picked)} to {a.out}")
    print("instruction mix of candidates:", dict(stats.most_common(25)))


if __name__ == "__main__":
    sys.exit(main())
