#!/usr/bin/env python3
"""Build a Boxedwine *overlay* zip (files land in the writable Wine drive_c)."""
import os, zipfile, hashlib

SRC = "/root/bfh-work/poc/game"
DEST = "/root/bfh-work/poc/bfheroes-overlay.zip"
PREFIX = "home/username/.wine/drive_c/BFHeroes/"
SKIP = {"bfheroes.exe.bak", "_SERVER_ERR.txt"}

files = []
for root, dirs, names in os.walk(SRC):
    for n in names:
        p = os.path.join(root, n)
        rel = os.path.relpath(p, SRC).replace(os.sep, "/")
        if rel in SKIP:
            continue
        files.append((p, PREFIX + rel))
files.sort(key=lambda x: x[1])

with zipfile.ZipFile(DEST, "w", zipfile.ZIP_DEFLATED, compresslevel=1) as z:
    for p, arc in files:
        zi = zipfile.ZipInfo(arc, date_time=(1980, 1, 1, 0, 0, 0))
        zi.compress_type = zipfile.ZIP_DEFLATED
        zi.external_attr = 0o644 << 16
        z.writestr(zi, open(p, "rb").read(), compresslevel=1)

print(f"entries={len(files)} zip={os.path.getsize(DEST)/1e6:.1f}MB "
      f"sha256={hashlib.sha256(open(DEST,'rb').read()).hexdigest()}")
