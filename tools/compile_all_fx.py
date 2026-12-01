#!/usr/bin/env python3
"""Converte todos os .fx decifrados e compila cada (entry, profile) com o host.

Gera /tmp/cso2/<fx>_<entry>_<profile>.cso e um relatorio de sucesso/falha.
"""
import os, sys, subprocess, glob, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cg2hlsl as C

INCDIR = '/root/bfh-work/bfh-recomp/runtime/t_fxinc'
OUTH  = '/tmp/hlsl2'
OUTC  = '/tmp/cso2'

def main():
    os.makedirs(OUTH, exist_ok=True)
    os.makedirs(OUTC, exist_ok=True)
    batch, meta = [], []
    for fx in sorted(glob.glob(os.path.join(INCDIR, 'fx*.fx'))):
        txt = open(fx, encoding='latin1').read()
        hlsl = C.cg2hlsl(txt, incdir=INCDIR)
        base = os.path.basename(fx).rsplit('.', 1)[0]
        hp = os.path.join(OUTH, base + '.hlsl')
        open(hp, 'w', encoding='latin1').write(hlsl)
        for entry, prof, _args in C.entries(txt):
            cp = os.path.join(OUTC, f'{base}_{entry}_{prof}.cso')
            batch.append(f'{hp}|{entry}|{prof}|{cp}')
            meta.append((base, entry, prof, cp))
    lb = '/tmp/batch_all.txt'
    open(lb, 'w').write('\n'.join(batch) + '\n')
    print(f'{len(meta)} shaders, {len(set(m[0] for m in meta))} efeitos')
    r = subprocess.run(['wine', '/tmp/hlslc_host.exe', '--batch', lb],
                       capture_output=True, text=True,
                       env={**os.environ, 'WINEDEBUG': '-all'})
    errs = [l for l in (r.stdout + r.stderr).splitlines()
            if l.startswith('ERRO') or l.startswith('FALHA')]
    ok = sum(1 for m in meta if os.path.exists(m[3]) and os.path.getsize(m[3]) > 0)
    print(f'COMPILADOS {ok}/{len(meta)}')
    if errs:
        print('--- primeiras falhas ---')
        for l in errs[:14]:
            print(l[:220])
    # relatorio por efeito
    per = {}
    for base, entry, prof, cp in meta:
        d = per.setdefault(base, [0, 0])
        if os.path.exists(cp) and os.path.getsize(cp) > 0: d[0] += 1
        else: d[1] += 1
    print('--- por efeito (ok/falha) ---')
    for k in sorted(per):
        print(f'  {k:34s} {per[k][0]:3d}/{per[k][1]:3d}')

if __name__ == '__main__':
    main()
