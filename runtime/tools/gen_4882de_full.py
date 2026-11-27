#!/usr/bin/env python3
"""Gera sub_004882de_full.c: a mesma funcao liftada de gen/all2/shard_0030.c
com probes de coleta (COLLECTDBG) inseridos nos pontos medidos."""
import io

SRC = '/root/bfh-work/nfsu2-web-src/gen/all2/shard_0030.c'
OUT = '/root/bfh-work/bfh-runtime/sub_004882de_full.c'

lines = open(SRC).read().split('\n')
# function body: from the 'void sub_004882de(' line to the matching closing '}'
start = next(i for i, l in enumerate(lines) if l.startswith('void sub_004882de('))
end = next(i for i in range(start, len(lines)) if lines[i] == '}')
body = '\n'.join(lines[start:end + 1])

HEAD = r'''/* GERADO por tools/gen_4882de_full.py -- NAO editar a mao.
 *
 * (card t_d0c61f18) Copia da funcao liftada `sub_004882de` (a COLETA de views do
 * frame, 431 insns / 46 blocos, /root/bfh-work/nfsu2-web-src/gen/all2/shard_0030.c)
 * com probes inseridos nos pontos exatos medidos no disassembly:
 *
 *   0x4883a8  push 0 / lea ebx,[esi+0xc] / call 0x489273   -> limpa o vetor
 *   0x4883c7  renderer service -> vt+0x54                   (a interface)
 *   0x4883eb  interface->vt+0x74(&vec, 1, &temp, 0, 0)      -> COLETA as views
 *   0x4883f5  [0x11fd0ac]->vt+0x48(eax)
 *   0x4883f7  for (p = [mgr+0x10]; p != [mgr+0x14]; p += 4)
 *                 0x4880dd(mgr, *p, dt)                    -> push de cada view
 *   0x48841f  0x658aed / 0x657e2e                            (begin/end do frame)
 *   0x488438  a view do PLAYER local (vt+0x54 -> 0x91cb47) tambem e' empurrada
 *
 * O probe `cdbg(mgr, tag)` responde a pergunta que faltava: o servico "Renderer"
 * COLETA alguma view em [mgr+0x10..+0x14)?  (o parent tinha medido o vetor so'
 * FORA do frame, quando 0x4886b5 ja' o limpou -- n=0 ali nao significa nada).
 *   COLLECTDBG=1  -> as 6 primeiras chamadas; 2 -> a cada 200; 3 -> 1a e depois a cada 60
 *   COLLECTDBG_AT=<n> -> so' a partir da n-esima chamada
 * Saida: [cd] com n de cada vetor, vtables dos elementos, e o estado do mgr.
 */
#include "cpu.h"
#include "decls.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void dispatch_indirect(CPU*, uint32_t);
void dispatch_tail(CPU*);

static void cdbg(CPU *c, uint32_t mgr, int tag){
    static int on = -1, every = 1, at = 1, n = 0;
    if (on < 0){
        const char *e = getenv("COLLECTDBG");
        on = (e && *e) ? atoi(e) : 0;
        every = (on == 2) ? 200 : (on == 3 ? 60 : 1);
        { const char *a = getenv("COLLECTDBG_AT"); if (a && *a) at = atoi(a); }
    }
    if (!on || !mgr) return;
    n++;
    if (n < at) return;
    if (!(on == 1 ? (n <= 6) : (((n - at) % every) == 0))) return;
    { uint32_t b1 = mem_is_committed(mgr + 0x10u) ? MR32(mgr + 0x10u) : 0u;
      uint32_t e1 = mem_is_committed(mgr + 0x14u) ? MR32(mgr + 0x14u) : 0u;
      uint32_t b2 = mem_is_committed(mgr + 0x20u) ? MR32(mgr + 0x20u) : 0u;
      uint32_t e2 = mem_is_committed(mgr + 0x24u) ? MR32(mgr + 0x24u) : 0u;
      uint32_t v = mem_is_committed(0x115cdc8u) ? MR32(0x115cdc8u) : 0u;
      fprintf(stderr, "[cd] #%d tag=%d mgr=%08x b0=%u +4=%d +8=%.4f uiview=%08x"
                      " | v[+10..14)=%08x..%08x n=%d | v[+20..24)=%08x..%08x n=%d\n",
              n, tag, mgr,
              mem_is_committed(mgr) ? MR8(mgr) : 0u,
              mem_is_committed(mgr + 4u) ? (int)MR32(mgr + 4u) : 0,
              mem_is_committed(mgr + 8u) ? (double)MRF32(mgr + 8u) : 0.0,
              v, b1, e1, (int)((e1 - b1) / 4u), b2, e2, (int)((e2 - b2) / 4u));
      if (tag == 1 && b1 && e1 > b1 && (e1 - b1) <= 0x400u){
          for (uint32_t p = b1, k = 0; p < e1 && k < 8; p += 4u, k++){
              uint32_t o = MR32(p), vt = (o && mem_is_committed(o)) ? MR32(o) : 0u;
              fprintf(stderr, "[cd]   [%d] obj=%08x vt=%08x | +18=%08x +24=%08x +34=%08x +38=%08x"
                              " and[+18]=%08x and[+24]=%08x and[+34]=%08x\n",
                      (int)k, o, vt,
                      (o && mem_is_committed(o + 0x18u)) ? MR32(o + 0x18u) : 0u,
                      (o && mem_is_committed(o + 0x24u)) ? MR32(o + 0x24u) : 0u,
                      (o && mem_is_committed(o + 0x34u)) ? MR32(o + 0x34u) : 0u,
                      (o && mem_is_committed(o + 0x38u)) ? MR32(o + 0x38u) : 0u,
                      (o && mem_is_committed(o + 0x18u) && MR32(o + 0x18u) && mem_is_committed(MR32(o + 0x18u))) ? MR32(MR32(o + 0x18u)) : 0u,
                      (o && mem_is_committed(o + 0x24u) && MR32(o + 0x24u) && mem_is_committed(MR32(o + 0x24u))) ? MR32(MR32(o + 0x24u)) : 0u,
                      (o && mem_is_committed(o + 0x34u) && MR32(o + 0x34u) && mem_is_committed(MR32(o + 0x34u))) ? MR32(MR32(o + 0x34u)) : 0u);
          }
      }
      fflush(stderr); }
}

'''

body = body.replace('void sub_004882de(CPU *restrict c) {\n    goto L_004882de;',
                    'void sub_004882de(CPU *restrict c) {\n    cdbg(c, c->ecx, 0);\n    goto L_004882de;', 1)

probe_loop = ('    cdbg(c, c->esi, 1);\n'
              '    c->edi = (uint32_t)(MR32(c->esi+0x10u));\n'
              '    c->eax = (uint32_t)(MR32(c->esi+0x14u));')
old_loop = ('    c->edi = (uint32_t)(MR32(c->esi+0x10u));\n'
            '    c->eax = (uint32_t)(MR32(c->esi+0x14u));')
cnt = body.count(old_loop)
body = body.replace(old_loop, probe_loop)

body = body.replace('L_0048841f:; /* --- block --- */\n',
                    'L_0048841f:; /* --- block --- */\n    cdbg(c, c->esi, 2);\n', 1)

open(OUT, 'w').write(HEAD + body + '\n')
print(f'wrote {OUT}: {len(body.splitlines())} body lines, {cnt} loop probe(s)')
