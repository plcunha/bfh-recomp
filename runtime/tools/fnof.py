#!/usr/bin/env python3
"""Map guest addresses to their containing lifted function (fntab.c).

usage: fnof.py 0x828abf [0x...]
"""
import bisect
import re
import sys

FNTAB = "/root/bfh-work/nfsu2-web-src/gen/all2/fntab.c"
_cache = None


def addrs():
    global _cache
    if _cache is None:
        txt = open(FNTAB, "r", errors="replace").read()
        _cache = sorted(int(m, 16) for m in re.findall(r"0x([0-9a-fA-F]{8})u", txt))
    return _cache


def fnof(a):
    t = addrs()
    i = bisect.bisect_right(t, a) - 1
    return t[i] if i >= 0 else None


if __name__ == "__main__":
    for s in sys.argv[1:]:
        a = int(s, 16)
        print("0x%08x -> fn 0x%08x" % (a, fnof(a) or 0))
