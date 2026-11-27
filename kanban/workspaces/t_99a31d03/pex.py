#!/usr/bin/env python3
"""Minimal PE helpers for bfheroes.exe static work.

usage:  pex.py call <hexaddr> [...]      -> call sites (e8/e9 rel32) targeting addr
        pex.py imm  <hexaddr> [...]      -> absolute dword references to addr
        pex.py dis  <start> <stop>       -> objdump disassembly in range
        pex.py str  <substring>          -> find ascii strings + virtual addrs
        pex.py funcstart <hexaddr> [back] -> candidate function entry (55 8b ec / padding)
"""
import subprocess, struct, sys, os

EXE = '/root/bfh-work/poc/game/bfheroes.exe'
TEXT_VA, TEXT_OFF, TEXT_SIZE = 0x401000, 0x400, 0x91d9af
SECS = [('.text', 0x401000, 0x400, 0x91d9af),
        ('.rdata', 0xd1f000, 0x91de00, 0x3d1ae6),
        ('.data', 0x10f1000, 0xcefa00, 0x65a00),
        ('.idata', 0x12b8000, 0xd55400, 0x8462)]

def load():
    return open(EXE, 'rb').read()

def va2off(va):
    for n, v, o, s in SECS:
        if v <= va < v + s: return o + (va - v)
    return None

def off2va(off):
    for n, v, o, s in SECS:
        if o <= off < o + s: return v + (off - o)
    return None

def calls(d, target):
    out = []
    lo, hi = TEXT_OFF, TEXT_OFF + TEXT_SIZE - 5
    i = lo
    while i < hi:
        op = d[i]
        if op in (0xe8, 0xe9):
            rel = struct.unpack('<i', d[i+1:i+5])[0]
            dst = off2va(i) + 5 + rel
            if dst == target: out.append(off2va(i))
            i += 5
        else:
            i += 1
    return out

def imms(d, target):
    b = struct.pack('<I', target)
    out, s = [], 0
    while True:
        i = d.find(b, s)
        if i < 0: break
        out.append(off2va(i)); s = i + 1
    return out

def dis(start, stop):
    r = subprocess.run(['objdump', '-D', '--start-address=%d' % start,
                        '--stop-address=%d' % stop, EXE],
                       capture_output=True, text=True)
    return r.stdout

def main():
    d = load()
    cmd = sys.argv[1]
    if cmd == 'call':
        for a in sys.argv[2:]:
            print(hex(int(a, 16)), '->', [hex(x) for x in calls(d, int(a, 16))])
    elif cmd == 'imm':
        for a in sys.argv[2:]:
            print(hex(int(a, 16)), '->', [hex(x) for x in imms(d, int(a, 16))])
    elif cmd == 'dis':
        print(dis(int(sys.argv[2], 16), int(sys.argv[3], 16)))
    elif cmd == 'str':
        s = sys.argv[2].encode()
        i = 0
        while True:
            j = d.find(s, i)
            if j < 0: break
            print(hex(off2va(j)), repr(d[max(0, j-8):j+len(s)+8]))
            i = j + 1
    elif cmd == 'funcstart':
        a = int(sys.argv[2], 16)
        back = int(sys.argv[3]) if len(sys.argv) > 3 else 0x800
        fo = va2off(a)
        best = None
        for i in range(fo, fo - back, -1):
            if d[i:i+3] == b'\x55\x8b\xec':
                if all(c in (0xcc, 0x90) for c in d[i-3:i]):
                    best = i; break
                if best is None: best = i
        print(hex(off2va(best)) if best else None)

if __name__ == '__main__':
    main()
