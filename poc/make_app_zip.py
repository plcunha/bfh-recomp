#!/usr/bin/env python3
"""Build a Boxedwine app overlay zip for BFHeroes.

Files are placed at home/username/.wine/drive_c/<APP>/ so the Boxedwine web
shell can mount them over the root filesystem (same layout the upstream
prepare_demo_overlay.py produces).
"""
import os, sys, zipfile, hashlib

SRC = "/root/bfh-work/poc/game"
DEST = "/root/bfh-work/poc/bfheroes-app.zip"
DRIVE = "home/username/.wine/drive_c/BFHeroes/"
SKIP_NAMES = {"bfheroes.exe.bak", "_SERVER_ERR.txt"}

def main():
    files = []
    for root, dirs, names in os.walk(SRC):
        for n in names:
            p = os.path.join(root, n)
            rel = os.path.relpath(p, SRC).replace(os.sep, "/")
            if rel in SKIP_NAMES:
                continue
            files.append((p, DRIVE + rel))
    files.sort(key=lambda x: x[1])
    total = 0
    with zipfile.ZipFile(DEST, "w", zipfile.ZIP_DEFLATED, compresslevel=1) as z:
        for p, arc in files:
            zi = zipfile.ZipInfo(arc, date_time=(1980, 1, 1, 0, 0, 0))
            zi.compress_type = zipfile.ZIP_DEFLATED
            zi.external_attr = 0o644 << 16
            with open(p, "rb") as f:
                data = f.read()
            total += len(data)
            z.writestr(zi, data, compresslevel=1)
    size = os.path.getsize(DEST)
    h = hashlib.sha256(open(DEST, "rb").read()).hexdigest()
    print(f"entries={len(files)} raw={total/1e6:.1f}MB zip={size/1e6:.1f}MB sha256={h}")

if __name__ == "__main__":
    main()
