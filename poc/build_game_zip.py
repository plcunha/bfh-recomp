#!/usr/bin/env python3
"""Build a flat app zip (mounts at c:/files) from poc/game for Boxedwine.

Skips backups/scratch files. Deterministic ordering and timestamps.
"""
import hashlib
import os
import sys
import zipfile

SRC = "/root/bfh-work/poc/game"
DEST = sys.argv[1] if len(sys.argv) > 1 else "/root/bfh-work/poc/bfheroes-game2.zip"
SKIP = {"bfheroes.exe.bak", "_SERVER_ERR.txt", "GameManager.con.orig", "run.bat"}

files = []
for root, dirs, names in os.walk(SRC):
    for n in names:
        p = os.path.join(root, n)
        rel = os.path.relpath(p, SRC).replace(os.sep, "/")
        if n in SKIP:
            continue
        files.append((p, rel))
files.sort(key=lambda x: x[1])

dirs = set()
for _, arc in files:
    parts = arc.split("/")[:-1]
    for i in range(1, len(parts) + 1):
        dirs.add("/".join(parts[:i]) + "/")

total = 0
with zipfile.ZipFile(DEST, "w", zipfile.ZIP_DEFLATED, compresslevel=1) as z:
    for d in sorted(dirs):
        zi = zipfile.ZipInfo(d, date_time=(1980, 1, 1, 0, 0, 0))
        zi.compress_type = zipfile.ZIP_STORED
        zi.external_attr = (0o40755 << 16) | 0x10
        z.writestr(zi, b"")
    for p, arc in files:
        zi = zipfile.ZipInfo(arc, date_time=(1980, 1, 1, 0, 0, 0))
        zi.compress_type = zipfile.ZIP_DEFLATED
        zi.external_attr = 0o644 << 16
        data = open(p, "rb").read()
        total += len(data)
        z.writestr(zi, data, compresslevel=1)

size = os.path.getsize(DEST)
h = hashlib.sha256(open(DEST, "rb").read()).hexdigest()
print(f"entries={len(files)} raw={total/1e6:.1f}MB zip={size/1e6:.1f}MB sha256={h}")
print("con in zip:", [f for f in files if "GameManager.con" in f[1]])
