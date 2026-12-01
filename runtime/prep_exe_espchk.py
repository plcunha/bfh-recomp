#!/usr/bin/env python3
"""card t_eb093bc6: instrumenta os shards (EXE ou RendDX9) para o guard de esp/ebp.

Transformacoes, todas 1 linha -> 1 linha (para __LINE__ continuar mapeando
1:1 no gen/*/shard_XXXX.c):
  1. `c->esp = c->ebp;`        -> ESP_SET_FROM_EBP();      (leave)
  2. `c->esp = (uint32_t)(X);` -> ESP_SETQ(X);             (mov esp,reg/mem,
                                                            pop esp, xchg esp,eax,
                                                            and esp,~N, add/sub esp,N)
  3. `c->ebp = (uint32_t)(X);` -> EBP_SETQ(X);             (mov ebp,esp / pop ebp /
                                                            mov ebp,reg); so' loga
                                                            quando um ebp de PILHA
                                                            vira valor fora das pilhas
  4. `void sub_XXXX(CPU *restrict c) {` -> ... { RDX_ENTER();   (entrada da funcao)
"""
import re, sys, os

SET_RE = re.compile('c->esp = [(]uint32_t[)][(](.*?)[)];')
BSET_RE = re.compile('c->ebp = [(]uint32_t[)][(](.*?)[)];')
FN_RE = re.compile(r'^void (sub_[0-9a-f]+)\\(CPU \\*restrict c\\) \\{$')

def conv(src, dst):
    n_leave = n_set = n_bset = n_enter = 0
    out = []
    for line in open(src):
        if 'c->esp = c->ebp;' in line:
            line = line.replace('c->esp = c->ebp;', 'ESP_SET_FROM_EBP();')
            n_leave += 1
        if 'c->esp = (uint32_t)(' in line:
            new, k = SET_RE.subn(r'ESP_SETQ(\1);', line)
            if k:
                line = new
                n_set += k
        if 'c->ebp = (uint32_t)(' in line:
            new, k = BSET_RE.subn(r'EBP_SETQ(\1);', line)
            if k:
                line = new
                n_bset += k
        if FN_RE.match(line):
            line = line[:-1] + ' RDX_ENTER();\n'
            n_enter += 1
        out.append(line)
    open(dst, 'w').writelines(out)
    return n_leave, n_set, n_bset, n_enter

if __name__ == '__main__':
    tot = [0, 0, 0, 0]
    for src in sys.argv[1:]:
        r = conv(src, os.path.join(os.environ['DSTDIR'], os.path.basename(src)))
        for i in range(4):
            tot[i] += r[i]
    print('leave=%d set=%d ebpset=%d enter=%d' % tuple(tot))
