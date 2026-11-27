#!/usr/bin/env python3
"""Find .rdata slots that hold a given function address, and guess the vtable base.

usage: vtable_of.py <func-hex> [func-hex ...]
"""
import struct
import sys

EXE = "/root/bfh-work/poc/game/bfheroes.exe"
RD_VA, RD_OFF, RD_SZ = 0xD1F000, 0x91DE00, 0x3D1C00
TEXT_LO, TEXT_HI = 0x401000, 0xD1F000


def main():
    d = open(EXE, "rb").read()
    rd = d[RD_OFF:RD_OFF + RD_SZ]

    def is_text(v):
        return TEXT_LO <= v < TEXT_HI

    for a in sys.argv[1:]:
        t = int(a, 16)
        pat = struct.pack("<I", t)
        idx = 0
        print("== 0x%08x" % t)
        while True:
            j = rd.find(pat, idx)
            if j < 0 or j % 4:
                if j < 0:
                    break
                idx = j + 1
                continue
            va = RD_VA + j
            # walk back while previous dwords are text pointers
            k = j
            while k >= 4:
                prev = struct.unpack_from("<I", rd, k - 4)[0]
                if is_text(prev):
                    k -= 4
                else:
                    break
            base = RD_VA + k
            print("   slot 0x%08x  (vtable-ish base 0x%08x, index %d)"
                  % (va, base, (j - k) // 4))
            idx = j + 1


if __name__ == "__main__":
    main()
