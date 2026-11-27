#!/usr/bin/env python3
"""Scan bfheroes.exe .text for direct call/jmp to the given target addresses.

usage: find_calls.py <target-hex> [target-hex ...]
"""
import struct
import sys

EXE = "/root/bfh-work/poc/game/bfheroes.exe"
TEXT_VA, TEXT_OFF, TEXT_SZ = 0x401000, 0x400, 0x91DA00


def scan(d, wants):
    res = {w: [] for w in wants}
    base = TEXT_VA
    text = d[TEXT_OFF:TEXT_OFF + TEXT_SZ]
    n = len(text)
    i = 0
    while i < n - 5:
        op = text[i]
        if op == 0xE8 or op == 0xE9:
            rel = struct.unpack_from("<i", text, i + 1)[0]
            tgt = base + i + 5 + rel
            if tgt in res:
                res[tgt].append((base + i, "call" if op == 0xE8 else "jmp"))
        i += 1
    return res


def main():
    d = open(EXE, "rb").read()
    wants = {int(a, 16) for a in sys.argv[1:]}
    res = scan(d, wants)
    for w in sorted(wants):
        print("== 0x%08x: %d" % (w, len(res[w])))
        for va, k in res[w]:
            print("   %s 0x%08x" % (k, va))


if __name__ == "__main__":
    main()
