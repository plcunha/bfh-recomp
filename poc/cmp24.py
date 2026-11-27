#!/usr/bin/env python3
"""Pixel discriminators for the acceptance run in out/ev24 (no OCR: PIL only, run after the
emulator is closed so it cannot steal CPU from the guest).

Each row answers one question the report has to be able to stand behind:
  * did clicking "My Stuff" really change the section (and did Home bring it back)?
  * did hovering PLAY NOW really expand the panel the checkbox lives in?
  * did the "Play Tutorial" click really change the checkbox itself?
  * is the final surface the Seaside Skirmish loading screen (vs the reference capture)?
"""
import sys
from PIL import Image, ImageChops

EV = '/root/bfh-work/out/ev24'
REF = '/root/bfh-work/out/39-loading-seaside.png'


def diff(a, b, box=None):
    ia, ib = Image.open(a).convert('RGB'), Image.open(b).convert('RGB')
    if ia.size != ib.size:
        ib = ib.resize(ia.size)
    if box:
        ia, ib = ia.crop(box), ib.crop(box)
    d = ImageChops.difference(ia, ib).convert('L')
    px = d.getdata()
    changed = sum(1 for v in px if v > 24)
    return changed / len(px)


pairs = [
    ('section changed by "My Stuff"', f'{EV}/c0-before.png', f'{EV}/c1-mystuff.png', None),
    ('Home restores the section', f'{EV}/c0-before.png', f'{EV}/c2-home.png', None),
    ('PLAY NOW panel expands on hover', f'{EV}/c2-home.png', f'{EV}/c3-hover.png', None),
    ('checkbox region after the tick', f'{EV}/c3-hover.png', f'{EV}/c4-tutbox.png', (556, 46, 606, 96)),
    ('surface after PLAY NOW (loading)', f'{EV}/c3-hover.png', f'{EV}/c5-playnow.png', None),
    ('final vs menu', f'{EV}/c2-home.png', f'{EV}/c6-loading.png', None),
    ('final vs reference loading', REF, f'{EV}/c6-loading.png', None),
]
for label, a, b, box in pairs:
    try:
        print(f'{diff(a, b, box) * 100:7.2f}%  {label}')
    except FileNotFoundError as e:
        print(f'   n/a   {label}  ({e.filename} missing)')
