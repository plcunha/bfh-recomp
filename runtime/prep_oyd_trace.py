#!/usr/bin/env python3
"""card t_ea9ec990: localiza ONDE o esp deriva DENTRO de sub_701f6c0b (/Oy)
e dentro dos helpers que ele chama (sub_7000b6d6, sub_7000ab8c).

Roda sobre os shards JA' preparados (prep_exe_espchk.py) em $OUT/src e envolve
cada call-site das funcoes alvo com um checkpoint de esp:

  PUSH32(ret); sub_X(c);         -> { uint32_t _oe=c->esp; PUSH32(ret); sub_X(c);
                                      oy_chk("X:sub_X", ret, _oe, c->esp, 0); }
  {.._ct=..; PUSH32(ret); DISPATCH_CALL(c,_ct);} -> idem, com o alvo _ct

_oe = esp ANTES de empilhar o endereco de retorno; com N bytes de argumentos ja
empilhados, a chamada fecha correta quando esp_out == _oe + N.

Uso: prep_oyd_trace.py <arquivo.c> <funcao> [<arquivo.c> <funcao> ...]
"""
import re
import sys

CALL_RE = re.compile(r'^(\s*)PUSH32\((0x[0-9a-f]+u)\); (sub_[0-9a-f]+)\(c\);$')
DCALL_RE = re.compile(r'^(\s*)\{ uint32_t _ct = (.+?); PUSH32\((0x[0-9a-f]+u)\); DISPATCH_CALL\(c, _ct\); \}$')
EPI_RE = re.compile(r'^(\s*)\{ uint32_t _t; POP32\(_t\); c->edi = \(uint32_t\)\(_t\); \}$')
EPI2_RE = re.compile(r'^(\s*)POP32\(c->eip\);( c->esp \+= \d+u;)? return;$')


def instrument(path, fn, tag):
    src = open(path).read().split('\n')
    if 'extern void oy_chk(' not in ''.join(src[:10]):
        for i, l in enumerate(src):
            if l.startswith('#include <math.h>'):
                src.insert(i + 1, 'extern void oy_chk(const char*, unsigned, unsigned, unsigned, unsigned);')
                break
    start = None
    for i, l in enumerate(src):
        if l.startswith('void %s(CPU *restrict c) {' % fn):
            start = i
            break
    if start is None:
        raise SystemExit('nao achei a definicao de %s em %s' % (fn, path))
    end = None
    for i in range(start + 1, len(src)):
        if src[i] == '}':
            end = i
            break
    if end is None:
        raise SystemExit('nao achei o fim de %s' % fn)

    n_call = n_dcall = n_epi = 0
    body = src[start + 1:end]
    out = ['    uint32_t _oy_e0 = c->esp;']
    for l in body:
        m = CALL_RE.match(l)
        if m:
            ind, ret, callee = m.groups()
            out.append('%s{ uint32_t _oe = c->esp; PUSH32(%s); %s(c); oy_chk("%s:%s", %s, _oe, c->esp, 0); }'
                       % (ind, ret, callee, tag, callee, ret))
            n_call += 1
            continue
        m = DCALL_RE.match(l)
        if m:
            ind, ctex, ret = m.groups()
            out.append('%s{ uint32_t _oe = c->esp; uint32_t _ct = %s; PUSH32(%s); DISPATCH_CALL(c, _ct);'
                       ' oy_chk("%s:INDIRECT", %s, _oe, c->esp, _ct); }' % (ind, ctex, ret, tag, ret))
            n_dcall += 1
            continue
        m = EPI_RE.match(l)
        if m:
            out.append('%soy_chk("%s:EPI_INI", 0, _oy_e0, c->esp, 0);' % (m.group(1), tag))
            n_epi += 1
        elif EPI2_RE.match(l):
            ind = EPI2_RE.match(l).group(1)
            out.append('%soy_chk("%s:EPI", 0, _oy_e0, c->esp, 0);' % (ind, tag))
            n_epi += 1
        out.append(l)
    src[start + 1:end] = out
    open(path, 'w').write('\n'.join(src))
    print('oyd-trace: %s (%s) calls=%d indirect=%d epilogos=%d' % (fn, tag, n_call, n_dcall, n_epi))


if __name__ == '__main__':
    a = sys.argv[1:]
    if len(a) % 2:
        raise SystemExit('uso: prep_oyd_trace.py <arquivo.c> <funcao> [...]')
    for i in range(0, len(a), 2):
        instr_fn = a[i + 1]
        instrument(a[i], instr_fn, instr_fn.replace('sub_', ''))
