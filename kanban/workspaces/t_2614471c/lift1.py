#!/usr/bin/env python3
import os, sys
os.environ.setdefault('JTSWITCH', '1')
sys.path.insert(0, '/root/bfh-work/nfsu2-web-src/tools')
from lift import Lifter

L = Lifter('/root/bfh-work/poc/game/bfheroes.exe')
for a in sys.argv[1:]:
    e = int(a, 16)
    print("=" * 70)
    print("FUNC 0x%08x" % e)
    print("=" * 70)
    try:
        code, tg = L.lift(e)
        print(code)
        if tg:
            print("/* targets: %s */" % ", ".join("0x%x" % t for t in sorted(tg)))
    except Exception as ex:
        print("ERRO: %r" % (ex,))
