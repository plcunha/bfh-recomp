#!/usr/bin/env python3
"""Scan a live host process' readable memory for sentence-like strings.

The guest (bfheroes.exe) runs as lifted C inside the host process, so every
string the game or SwiffPlayer builds lives in this process' address space.
Usage: memstr.py <pid> <out.txt> [regex] [minlen]
"""
import re, sys, os

def main():
    pid = int(sys.argv[1])
    out_path = sys.argv[2]
    pat_rx = sys.argv[3] if len(sys.argv) > 3 else r'(?i)(connect|server|error|fail|timeout|session|login|log in|join|kick|disconnect|unable|invalid|refused|denied|unavailable|full|try again|network|lost|queue|host|player|match)'
    minlen = int(sys.argv[4]) if len(sys.argv) > 4 else 10
    int_rx = re.compile(pat_rx.encode())
    ascii_rx = re.compile(rb'[\x20-\x7e]{%d,}' % minlen)
    utf16_rx = re.compile(rb'(?:[\x20-\x7e]\x00){%d,}' % minlen)

    regions = []
    with open(f'/proc/{pid}/maps') as f:
        for line in f:
            p = line.split()
            if len(p) < 2 or 'r' not in p[1]:
                continue
            a, b = p[0].split('-')
            path = p[5] if len(p) > 5 else ''
            if path.endswith('.so') or path.startswith('/usr') or path.startswith('/lib') \
               or path.endswith('.so.6') or '/nvidia' in path:
                continue
            regions.append((int(a, 16), int(b, 16)))

    seen = set()
    n = 0
    with open(out_path, 'w') as out, open(f'/proc/{pid}/mem', 'rb', 0) as mem:
        for a, b in regions:
            off = 0
            CH = 16 << 20
            while off < b - a:
                try:
                    mem.seek(a + off)
                    data = mem.read(min(CH, b - a - off))
                except Exception:
                    break
                if not data:
                    break
                for m in ascii_rx.finditer(data):
                    s = m.group()
                    if not int_rx.search(s):
                        continue
                    if s in seen:
                        continue
                    seen.add(s)
                    out.write('%08x A %s\n' % (a + off + m.start(), s.decode('latin1')))
                    n += 1
                for m in utf16_rx.finditer(data):
                    s = m.group().decode('utf-16le', 'replace')
                    if not int_rx.search(s.encode()):
                        continue
                    if s in seen:
                        continue
                    seen.add(s)
                    out.write('%08x W %s\n' % (a + off + m.start(), s))
                    n += 1
                off += len(data)
    print('hits', n, 'regions', len(regions))

main()
