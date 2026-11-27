#!/usr/bin/env python3
"""Soldier host-call probe (card t_daf65f29).

The Flash front end reaches the soldier list through SwiffPlayer stubs that the
swfapi_patch table never saw (their dispatch slot is ebp+0xffffffbc, not
+0xffffffcc), so R261's "no getter de soldado e' chamado" was an instrument gap,
not a fact.  The stubs (name -> stub address, measured from the literal the
dispatch chain pushes):

    getSoldierCount    0x70504b1f     loginSoldier        0x70501979
    getSoldierName     0x70503805     isLoggedInSoldier   0x70501a78
    getSoldierLevel    0x7050519b
    getSoldierClass    0x70502275

This tool patches a COPY of the swf shards (/tmp/swfdbg, produced by
tools/swfapi_patch.py) so every call logs on entry ([swfsold]) and on every
return path ([swfret]) with the value the movie gets.  Build:

    python3 tools/swfapi_patch.py && python3 tools/swfsold_patch.py
    cd /tmp/swfdbg && ls *.c | xargs -P 8 -I{} sh -c 'b=$(basename {} .c); \
       gcc -O0 -w -I/root/bfh-work/bfh-runtime -I/root/bfh-work/nfsu2-web-src/gen/swf \
       -c {} -o /tmp/swfobj2/$b.o'
    mkdir -p /tmp/swfobj2 && cp -p /tmp/swfobj/*.o /tmp/swfobj2/
    cd /root/bfh-work/bfh-runtime && SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-sold ./build_f3d.sh
"""
import glob
import os
import re

OUT = '/tmp/swfdbg'
MARK = '/* SWFSOLD probe */'
STUBS = {
    '70504b1f': 'getSoldierCount',
    '70503805': 'getSoldierName',
    '7050519b': 'getSoldierLevel',
    '70502275': 'getSoldierClass',
    '70501979': 'loginSoldier',
    '70501a78': 'isLoggedInSoldier',
}


def patch(txt, name, addr, label):
    head = 'void %s(CPU *restrict c) {\n' % name
    if head + MARK in txt:
        return txt, False
    i = txt.find(head)
    if i < 0:
        return txt, False
    j = txt.find('\n}\n', i)
    body = txt[i:j]
    entry = (head +
             '    { extern void swf_sold(const char*, unsigned, unsigned, unsigned); ' + MARK + '\n'
             '      swf_sold("%s", c->ecx, MR32(c->esp+4u), MR32(c->esp+8u)); }\n' % label)
    body = body.replace(head, entry, 1)
    ret = ('    { extern void swf_ret(const char*, unsigned); swf_ret("%s", c->eax); }\n'
           '    POP32(c->eip);' % label)
    nret = body.count('    POP32(c->eip);')
    body = body.replace('    POP32(c->eip);', ret)
    txt = txt[:i] + body + txt[j:]
    return txt, True


def main():
    total = 0
    for fn in sorted(glob.glob(OUT + '/shard_*.c')):
        txt = open(fn, errors='replace').read()
        changed = False
        for addr, label in STUBS.items():
            name = 'sub_' + addr
            txt, ok = patch(txt, name, addr, label)
            if ok:
                total += 1
                changed = True
                print('patched %s (%s) in %s' % (name, label, os.path.basename(fn)))
        if changed:
            open(fn, 'w').write(txt)
    print('patched %d stub bodies' % total)


if __name__ == '__main__':
    main()
