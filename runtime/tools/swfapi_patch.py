#!/usr/bin/env python3
"""SwiffPlayer host-API probe builder (card t_7093e0b0).

The Flash front end (SwiffPlayer.dll, lifted at 0x70500000) reaches the game
through ~240 named stubs, one per host call ("getString", "getSound", "cancel",
"getSoldierCount", ...).  The stub of each name is chosen by a -- th (const
char* name) -> fn chain inside the module; parsing that chain out of
gen/swf/shard_*.c gives the (stub address -> host call name) table, and the
mapping is what makes an instrumented run readable:

    [swfapi] 70505916 ecx=05fed744 a1=15519d88 a2=00000001   <- getString entry
    [swfms]  out obj=05fed40c sz=0 res=15 ""                 <- its KEY

This tool writes a patched copy of the swf shards into /tmp/swfdbg with
`swf_ev2(stub, ecx, a1, a2)` on entry of every stub (SWFAPI=1 in the runtime
enables the print; debug.c owns the helper), so the trace shows the host calls
in order, interleaved with the movie's own trace() output.

Usage:
    python3 tools/swfapi_patch.py            # write /tmp/swfdbg + names table
    # then (only the touched shards need recompiling):
    cd /tmp/swfdbg && ls *.c | xargs -P 8 -I{} sh -c \\
        'b=$(basename {} .c); gcc -O0 -w -I/root/bfh-work/bfh-runtime \\
         -I/root/bfh-work/nfsu2-web-src/gen/swf -c {} -o /tmp/swfobj2/$b.o'
    mkdir -p /tmp/swfobj2 && cp -p /tmp/swfobj/*.o /tmp/swfobj2/
    cd /root/bfh-work/bfh-runtime && SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-swfapi ./build_f3d.sh
    SWFAPI=1 TXTT=1 ./R261_pair.sh
"""
import glob
import os
import re
import struct

GEN = '/root/bfh-work/nfsu2-web-src/gen/swf'
DLL = '/root/bfh-work/poc/game/SwiffPlayer.dll'
OUT = '/tmp/swfdbg'
MARK = '/* SWFAPI probe */'

# The dispatch chain in the lift is a linear if/else built from
#   MR32(c->ebp+0xffffffccu) = (<stub>u);   ...   PUSH32(<key literal>u);
STUB_RE = re.compile(r'MR32\(c->ebp\+0xffffffccu\) = \((0x[0-9a-f]+)u\);')
KEY_RE = re.compile(r'PUSH32\((0x[0-9a-f]+)u\);')


def pe_strings(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = pe + 24
    base = struct.unpack_from('<I', d, opt + 28)[0]
    secs = []
    off = opt + struct.unpack_from('<H', d, pe + 20)[0]
    for i in range(nsec):
        s = d[off + i * 40: off + (i + 1) * 40]
        vsize, vaddr, rsize, raddr = struct.unpack_from('<IIII', s, 8)
        secs.append((vaddr, vsize, raddr, rsize))

    def rd(va, n=64):
        rva = va - base
        for vaddr, vsize, raddr, rsize in secs:
            if vaddr <= rva < vaddr + rsize:
                f = raddr + (rva - vaddr)
                return d[f:f + n].split(b'\x00')[0].decode('latin1')
        return None
    return base, rd


def main():
    base, rd = pe_strings(DLL)
    # the module is lifted at 0x70500000; the literals appear relocated by that delta
    delta = 0x70500000 - base
    pairs = {}
    for fn in sorted(glob.glob(GEN + '/shard_*.c')):
        lines = open(fn, errors='replace').read().split('\n')
        for i, l in enumerate(lines):
            m = STUB_RE.search(l)
            if not m:
                continue
            stub = m.group(1)
            for j in range(i + 1, min(i + 5, len(lines))):
                mk = KEY_RE.search(lines[j])
                if mk:
                    pairs.setdefault(stub, set()).add(mk.group(1))
                    break
    names = {}
    for stub, keys in pairs.items():
        cand = [rd(int(k, 16) - delta) for k in keys]
        cand = [c for c in cand if c and len(c) > 2]
        names[stub] = cand[0] if cand else '?'
    with open('/tmp/swf_stub_names.txt', 'w') as fh:
        for stub in sorted(names):
            fh.write('%s %s\n' % (stub, names[stub]))
    print('%d stubs -> /tmp/swf_stub_names.txt' % len(names))

    os.makedirs(OUT, exist_ok=True)
    stubs = [s for s in pairs if int(s, 16) > 0x1000]
    byfile = {}
    for fn in sorted(glob.glob(GEN + '/shard_*.c')):
        txt = open(fn, errors='replace').read()
        for s in stubs:
            name = 'sub_' + s[2:].zfill(8)
            if re.search(r'^void ' + name + r'\(CPU \*restrict c\) \{', txt, re.M):
                byfile.setdefault(fn, []).append((name, s))
    total = 0
    for fn, items in byfile.items():
        txt = open(fn, errors='replace').read()
        for name, s in items:
            head = 'void %s(CPU *restrict c) {\n' % name
            if head + MARK in txt:
                continue
            txt = txt.replace(head, head +
                              '    { extern void swf_ev2(unsigned,unsigned,unsigned,unsigned); '
                              + MARK + ' swf_ev2(0x%su, c->ecx, MR32(c->esp+4u), MR32(c->esp+8u)); }\n'
                              % s[2:], 1)
            total += 1
        open(os.path.join(OUT, os.path.basename(fn)), 'w').write(txt)
    print('patched %d stubs in %d shards -> %s' % (total, len(byfile), OUT))

    # getString in/out: the host call inside the stub is the ONE place that shows
    # both the KEY the ActionScript passed (a std::string) and the wide string the
    # host wrote back -- that pair is what separated "empty key" from "empty text"
    # in card t_7093e0b0.  The call site is `call [eax+0xb0]` with ecx = hostobj,
    # arg1 = &result(wstring at value+0x40), arg2 = &key(std::string at ebp-0x2c).
    gs = os.path.join(OUT, 'shard_0015.c')
    if os.path.exists(gs):
        txt = open(gs, errors='replace').read()
        needle = '    { uint32_t _ct = MR32(c->eax+0xb0u); PUSH32(0x70529f6eu); DISPATCH_CALL(c, _ct); }\n'
        dump = ("    { extern void swf_ms(const char*,unsigned); extern void swf_ev2(unsigned,unsigned,unsigned,unsigned);\n"
                "      unsigned vt = MR32(c->edi), fn = vt ? MR32(vt + 0xb0u) : 0u;\n"
                "      swf_ev2(0x6b657921u, vt, fn, MR32(c->esi));\n"
                "      swf_ms(\"key\", c->esi + 0x40u);   /* resultado (widestring) */\n"
                "      swf_ms(\"out\", c->ebp + 0xffffffd4u); } /* KEY passada pelo AS */\n")
        if dump not in txt:
            n = txt.count(needle)
            txt = txt.replace(needle, needle + dump)
            open(gs, 'w').write(txt)
            print('getString dumps: %d call site(s) in shard_0015.c' % n)


if __name__ == '__main__':
    main()
