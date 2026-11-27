#!/usr/bin/env python3
"""Callers BFS over bfheroes.exe .text.

usage: callers_bfs.py <target-hex> [depth]
prints every path target <- caller <- caller...
"""
import struct
import sys

EXE = "/root/bfh-work/poc/game/bfheroes.exe"
TEXT_VA, TEXT_OFF, TEXT_SZ = 0x401000, 0x400, 0x91DA00


def build(d):
    """map target -> list of call-site VAs"""
    m = {}
    text = d[TEXT_OFF:TEXT_OFF + TEXT_SZ]
    n = len(text)
    for i in range(n - 5):
        op = text[i]
        if op == 0xE8 or op == 0xE9:
            rel = struct.unpack_from("<i", text, i + 1)[0]
            tgt = TEXT_VA + i + 5 + rel
            m.setdefault(tgt, []).append(TEXT_VA + i)
    return m


def main():
    d = open(EXE, "rb").read()
    m = build(d)
    t = int(sys.argv[1], 16)
    depth = int(sys.argv[2]) if len(sys.argv) > 2 else 4
    seen = set()
    layer = [(t, "")]
    for dpt in range(depth):
        nxt = []
        for va, path in layer:
            for c in m.get(va, []):
                p = " <- 0x%08x%s" % (c, path)
                print("0x%08x%s" % (va, p))
                if c not in seen:
                    seen.add(c)
                    nxt.append((c, p))
        layer = nxt
        if not layer:
            break
        print("-- depth %d done" % (dpt + 1))


if __name__ == "__main__":
    main()
