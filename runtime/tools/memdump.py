#!/usr/bin/env python3
"""Dump neighbourhoods of interesting strings in a live host process' memory.

The BFH guest runs as lifted C inside the host process, so the movie's string
pool / action buffers are in this address space.  usage:
    memdump.py <pid> <out.bin> <needle>[,<needle>...] [before] [after]
Writes a text file with each hit: offset, and the raw bytes ±window in hex+ascii.
"""
import sys, os, re

pid = int(sys.argv[1])
out_path = sys.argv[2]
needles = [n.encode() for n in sys.argv[3].split(',')]
before = int(sys.argv[4]) if len(sys.argv) > 4 else 4096
after = int(sys.argv[5]) if len(sys.argv) > 5 else 4096

regions = []
with open(f'/proc/{pid}/maps') as f:
    for line in f:
        parts = line.split()
        if len(parts) < 2 or 'r' not in parts[1]:
            continue
        a, b = parts[0].split('-')
        regions.append((int(a, 16), int(b, 16), parts[-1] if len(parts) > 5 else ''))

out = open(out_path, 'w')
total = 0
with open(f'/proc/{pid}/mem', 'rb', buffering=0) as mem:
    for start, end, name in regions:
        if end - start > 512 * 1024 * 1024:
            continue
        try:
            mem.seek(start)
            data = mem.read(end - start)
        except Exception:
            continue
        for needle in needles:
            pos = 0
            while True:
                i = data.find(needle, pos)
                if i < 0:
                    break
                pos = i + 1
                total += 1
                lo = max(0, i - before)
                hi = min(len(data), i + after)
                va = start + i
                out.write(f'=== hit {needle!r} at va=0x{va:x} region={name} (file off {i})\n')
                chunk = data[lo:hi]
                for off in range(0, len(chunk), 16):
                    row = chunk[off:off + 16]
                    hexs = ' '.join(f'{b:02x}' for b in row)
                    asc = ''.join(chr(b) if 32 <= b < 127 else '.' for b in row)
                    out.write(f'  0x{start+lo+off:08x}  {hexs:<47}  {asc}\n')
out.close()
print('hits', total, '->', out_path)
