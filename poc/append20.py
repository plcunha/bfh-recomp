#!/usr/bin/env python3
"""Append session 4 (§20) to out/17-bottleship-report.md and set the final verdict line."""
import io, sys, re

P = "/root/bfh-work/out/17-bottleship-report.md"
src = io.open(P, encoding="utf-8").read()

sec = io.open("/root/bfh-work/out/20-section.md", encoding="utf-8").read()

# cut everything from the old verdict block (kept as §17.9's conclusion) — we append after it
if "## 20." in src:
    src = src.split("\n## 20.")[0]
src = src.rstrip() + "\n\n---\n\n" + sec.strip() + "\n"
io.open(P, "w", encoding="utf-8").write(src)
print("written", len(src), "chars")
