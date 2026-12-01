/* GERADO por tools/gen_4882de_full.py -- NAO editar a mao.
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
    /* (card t_392ed144) tag=3: relatorio DEPOIS do push da view do player local.
     * Imprime so' quando a lista tem algo (o caso interessante), ate' 40 vezes. */
    if (tag == 3){
        static int k3 = 0;
        uint32_t pb = mem_is_committed(mgr + 0x20u) ? MR32(mgr + 0x20u) : 0u;
        uint32_t pe = mem_is_committed(mgr + 0x24u) ? MR32(mgr + 0x24u) : 0u;
        int nn = (int)((pe - pb) / 0x90u);
        if (nn > 0 && k3 < 40){
            k3++;
            { uint32_t f0 = (pb && mem_is_committed(pb)) ? MR32(pb) : 0u;
              uint32_t f0vt = (f0 && mem_is_committed(f0)) ? MR32(f0) : 0u;
              fprintf(stderr, "[cdpush] #%d mgr=%08x list n=%d first=%08x vt=%08x\n",
                      k3, mgr, nn, f0, f0vt); }
            fflush(stderr);
        }
        return;
    }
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

void sub_004882de(CPU *restrict c) {
    cdbg(c, c->ecx, 0);
    goto L_004882de;
L_004882de:; /* --- block --- */
    PUSH32(0x7cu);
    c->eax = (uint32_t)(0xbc15b6u);
    PUSH32(0x4882eau); sub_008adf27(c);
    c->esi = (uint32_t)(c->ecx);
    { uint32_t _a=MR8(c->esi),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    if(CC_E) goto L_004886ad;
    goto L_004882f5;
L_004882f5:; /* --- block --- */
    PUSH32(0xd4a8a0u);
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x488303u); DISPATCH_CALL(c, _ct); }
    c->ecx = (uint32_t)(MR32(0x11df160u));
    c->eax = (uint32_t)(MR32(c->ecx));
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) & (0x0u); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    c->edx = (uint32_t)((c->ebp+0xffffffb8u));
    PUSH32(c->edx);
    { uint32_t _ct = MR32(c->eax+0x48u); PUSH32(0x488316u); DISPATCH_CALL(c, _ct); }
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    c->edi = (uint32_t)(c->eax);
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x488325u); DISPATCH_CALL(c, _ct); }
    FPUSH(0.0);
    c->eax = (uint32_t)(MR32(c->esi+0x4u));
    MRF32(c->ebp+0xfffffff0u) = (float)ST(0);
    FPOP();
    MR32(c->ebp+0xffffffecu) = (c->eax);
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x38u); }
    if(CC_LE) goto L_00488352;
    goto L_00488334;
L_00488334:; /* --- block --- */
    FPUSH((double)(int32_t)MR32(c->ebp+0xffffffecu));
    { double _d=ST(0), _s=(MRF64(0xd43d18u)); ST(0)=x87_r2(_d,_s,_d / _s); }
    MRF32(c->ebp+0xffffffecu) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(c->ebp+0x8u));
    { double _d=ST(0), _s=((double)MRF32(c->ebp+0xcu)); ST(0)=x87_r2(_d,_s,_d - _s); }
    MRF32(c->ebp+0x8u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(c->ebp+0x8u));
    { double _d=ST(0), _s=((double)MRF32(c->ebp+0xffffffecu)); ST(0)=x87_r2(_d,_s,_d / _s); }
    MRF32(c->ebp+0xfffffff0u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(0xd4abecu));
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    MRF32(c->esp+0x8u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(0xd4abe8u));
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    PUSH32(0x488374u); sub_00406680(c);
    MRF32(c->ebp+0xfffffff0u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    MRF32(c->esi+0x8u) = (float)ST(0);
    FPOP();
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    c->eax = (uint32_t)(MR32(c->ecx));
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x488388u); DISPATCH_CALL(c, _ct); }
    { uint32_t _r=(MR32(c->ebp+0x8u)) & (0x0u); FLAGS_LOG_M(_r,32,0x04u); MR32(c->ebp+0x8u) = (_r); }
    MR32(c->ebp+0xcu) = (c->eax);
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    if(CC_E) goto L_004883a8;
    goto L_00488393;
L_00488352:; /* --- block --- */
    FPUSH((double)MRF32(0xd4abecu));
    { uint32_t _a=c->esp,_b=0xcu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    MRF32(c->esp+0x8u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(0xd4abe8u));
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    PUSH32(0x488374u); sub_00406680(c);
    MRF32(c->ebp+0xfffffff0u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    MRF32(c->esi+0x8u) = (float)ST(0);
    FPOP();
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    c->eax = (uint32_t)(MR32(c->ecx));
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x488388u); DISPATCH_CALL(c, _ct); }
    { uint32_t _r=(MR32(c->ebp+0x8u)) & (0x0u); FLAGS_LOG_M(_r,32,0x04u); MR32(c->ebp+0x8u) = (_r); }
    MR32(c->ebp+0xcu) = (c->eax);
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    if(CC_E) goto L_004883a8;
    goto L_00488393;
L_00488393:; /* --- block --- */
    c->edx = (uint32_t)(MR32(c->eax));
    c->ecx = (uint32_t)(c->eax);
    { uint32_t _ct = MR32(c->edx+0x54u); PUSH32(0x48839au); DISPATCH_CALL(c, _ct); }
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    if(CC_E) goto L_004883a8;
    goto L_0048839e;
L_0048839e:; /* --- block --- */
    c->ecx = (uint32_t)(c->eax);
    PUSH32(0x4883a5u); sub_0091cb47(c);
    MR32(c->ebp+0x8u) = (c->eax);
    PUSH32(0x0u);
    c->ebx = (uint32_t)((c->esi+0xcu));
    PUSH32(0x0u);
    c->ecx = (uint32_t)(c->ebx);
    PUSH32(0x4883b6u); sub_00489273(c);
    PUSH32(0x100000au);
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    PUSH32(0x4883c3u); sub_00920419(c);
    c->eax = (uint32_t)(MR32(c->edi));
    c->ecx = (uint32_t)(c->edi);
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x4883cau); DISPATCH_CALL(c, _ct); }
    FPUSH(0.0);
    c->ecx = (uint32_t)(MR32(0x11fd0acu));
    c->edi = (uint32_t)(MR32(c->ecx));
    c->edx = (uint32_t)(MR32(c->eax));
    PUSH32(c->ecx);
    PUSH32(c->ecx);
    MRF32(c->esp+0x4u) = (float)ST(0);
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    PUSH32(0x1u);
    PUSH32(c->ecx);
    PUSH32(c->ebx);
    c->ecx = (uint32_t)(c->eax);
    { uint32_t _a=c->edi,_b=0x48u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->edi = (uint32_t)(_r); }
    { uint32_t _ct = MR32(c->edx+0x74u); PUSH32(0x4883eeu); DISPATCH_CALL(c, _ct); }
    c->ecx = (uint32_t)(MR32(0x11fd0acu));
    PUSH32(c->eax);
    { uint32_t _ct = MR32(c->edi); PUSH32(0x4883f7u); DISPATCH_CALL(c, _ct); }
    cdbg(c, c->esi, 1);
    c->edi = (uint32_t)(MR32(c->esi+0x10u));
    c->eax = (uint32_t)(MR32(c->esi+0x14u));
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_0048841f;
    goto L_00488401;
L_004883a8:; /* --- block --- */
    PUSH32(0x0u);
    c->ebx = (uint32_t)((c->esi+0xcu));
    PUSH32(0x0u);
    c->ecx = (uint32_t)(c->ebx);
    PUSH32(0x4883b6u); sub_00489273(c);
    PUSH32(0x100000au);
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    PUSH32(0x4883c3u); sub_00920419(c);
    c->eax = (uint32_t)(MR32(c->edi));
    c->ecx = (uint32_t)(c->edi);
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x4883cau); DISPATCH_CALL(c, _ct); }
    FPUSH(0.0);
    c->ecx = (uint32_t)(MR32(0x11fd0acu));
    c->edi = (uint32_t)(MR32(c->ecx));
    c->edx = (uint32_t)(MR32(c->eax));
    PUSH32(c->ecx);
    PUSH32(c->ecx);
    MRF32(c->esp+0x4u) = (float)ST(0);
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    PUSH32(0x1u);
    PUSH32(c->ecx);
    PUSH32(c->ebx);
    c->ecx = (uint32_t)(c->eax);
    { uint32_t _a=c->edi,_b=0x48u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->edi = (uint32_t)(_r); }
    { uint32_t _ct = MR32(c->edx+0x74u); PUSH32(0x4883eeu); DISPATCH_CALL(c, _ct); }
    c->ecx = (uint32_t)(MR32(0x11fd0acu));
    PUSH32(c->eax);
    { uint32_t _ct = MR32(c->edi); PUSH32(0x4883f7u); DISPATCH_CALL(c, _ct); }
    cdbg(c, c->esi, 1);
    c->edi = (uint32_t)(MR32(c->esi+0x10u));
    c->eax = (uint32_t)(MR32(c->esi+0x14u));
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_0048841f;
    goto L_00488401;
L_00488401:; /* --- block --- */
    c->eax = (uint32_t)(MR32(c->edi));
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0x8u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_00488417;
    goto L_00488408;
L_00488408:; /* --- block --- */
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    PUSH32(c->ecx);
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    PUSH32(c->eax);
    c->ecx = (uint32_t)(c->esi);
    PUSH32(0x488417u); sub_004880dd(c);
    { uint32_t _a=c->edi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    { uint32_t _a=c->edi,_b=MR32(c->esi+0x14u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_NE) goto L_00488401;
    goto L_0048841f;
L_00488417:; /* --- block --- */
    { uint32_t _a=c->edi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    { uint32_t _a=c->edi,_b=MR32(c->esi+0x14u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_NE) goto L_00488401;
    goto L_0048841f;
L_0048841f:; /* --- block --- */
    cdbg(c, c->esi, 2);
    PUSH32(0x488424u); sub_00658aed(c);
    c->ecx = (uint32_t)(c->eax);
    PUSH32(0x48842bu); sub_00657e2e(c);
    c->eax = (uint32_t)(MR32(c->ebp+0x8u));
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_004886ad;
    goto L_00488438;
L_00488438:; /* --- block --- */
    c->ecx = (uint32_t)(MR32(c->eax+0x24u));
    c->eax = (uint32_t)(MR32(c->ecx));
    { uint32_t _ct = MR32(c->eax+0x10u); PUSH32(0x488440u); DISPATCH_CALL(c, _ct); }
    c->ecx = (uint32_t)(MR32(c->ebp+0xcu));
    { uint32_t _a=c->eax,_b=MR32(0xe99650u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    c->eax = (uint32_t)(MR32(c->ecx));
    PUSH32(c->ebx);
    if(CC_NE) goto L_0048846d;
    goto L_0048844e;
L_0048844e:; /* --- block --- */
    { uint32_t _ct = MR32(c->eax+0x1e8u); PUSH32(0x488454u); DISPATCH_CALL(c, _ct); }
    PUSH32(MR32(0xe9958cu));
    c->edx = (uint32_t)(MR32(c->eax));
    c->ecx = (uint32_t)(c->eax);
    { uint32_t _ct = MR32(c->edx+0xcu); PUSH32(0x488461u); DISPATCH_CALL(c, _ct); }
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    PUSH32(c->ecx);
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    goto L_004886a5;
L_0048846d:; /* --- block --- */
    { uint32_t _ct = MR32(c->eax+0x1e8u); PUSH32(0x488473u); DISPATCH_CALL(c, _ct); }
    PUSH32(MR32(0xe9958cu));
    c->edx = (uint32_t)(MR32(c->eax));
    c->ecx = (uint32_t)(c->eax);
    { uint32_t _ct = MR32(c->edx+0xcu); PUSH32(0x488480u); DISPATCH_CALL(c, _ct); }
    c->edi = (uint32_t)(MR32(c->eax+0x34u));
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_00488696;
    goto L_0048848b;
L_0048848b:; /* --- block --- */
    c->ecx = (uint32_t)(MR32(c->edi+0x24u));
    c->eax = (uint32_t)(MR32(c->ecx));
    { uint32_t _ct = MR32(c->eax+0x10u); PUSH32(0x488493u); DISPATCH_CALL(c, _ct); }
    { uint32_t _a=c->eax,_b=MR32(0xe99668u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_NE) goto L_00488696;
    goto L_0048849f;
L_0048849f:; /* --- block --- */
    PUSH32(MR32(0xe99878u));
    c->eax = (uint32_t)(MR32(c->edi));
    c->ecx = (uint32_t)(c->edi);
    { uint32_t _ct = MR32(c->eax+0xcu); PUSH32(0x4884acu); DISPATCH_CALL(c, _ct); }
    { uint32_t _a=MR32(c->edi+0x34u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    MR32(c->ebp+0xffffffecu) = (c->eax);
    c->eax = (uint32_t)(MR32(c->edi));
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    c->ecx = (uint32_t)(c->edi);
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_E) goto L_004884c5;
    goto L_004884bd;
L_004884bd:; /* --- block --- */
    { uint32_t _ct = MR32(c->eax+0xe4u); PUSH32(0x4884c3u); DISPATCH_CALL(c, _ct); }
    goto L_004884c8;
L_004884c5:; /* --- block --- */
    { uint32_t _ct = MR32(c->eax+0x78u); PUSH32(0x4884c8u); DISPATCH_CALL(c, _ct); }
    PUSH32(c->eax);
    c->ecx = (uint32_t)((c->ebp+0xffffff78u));
    PUSH32(0x4884d4u); sub_00473d18(c);
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    PUSH32(c->ecx);
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    PUSH32(MR32(c->ebp+0x8u));
    c->ecx = (uint32_t)(c->esi);
    PUSH32(0x4884e5u); sub_004880dd(c);
    c->eax = (uint32_t)(MR32(c->edi));
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_E) goto L_004884fc;
    goto L_004884eb;
L_004884c8:; /* --- block --- */
    PUSH32(c->eax);
    c->ecx = (uint32_t)((c->ebp+0xffffff78u));
    PUSH32(0x4884d4u); sub_00473d18(c);
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    PUSH32(c->ecx);
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    PUSH32(MR32(c->ebp+0x8u));
    c->ecx = (uint32_t)(c->esi);
    PUSH32(0x4884e5u); sub_004880dd(c);
    c->eax = (uint32_t)(MR32(c->edi));
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_E) goto L_004884fc;
    goto L_004884eb;
L_004884eb:; /* --- block --- */
    c->ecx = (uint32_t)((c->ebp+0xffffff78u));
    PUSH32(c->ecx);
    c->ecx = (uint32_t)(c->edi);
    { uint32_t _ct = MR32(c->eax+0xe8u); PUSH32(0x4884fau); DISPATCH_CALL(c, _ct); }
    goto L_0048851e;
L_004884fc:; /* --- block --- */
    c->ecx = (uint32_t)(c->edi);
    { uint32_t _ct = MR32(c->eax+0x78u); PUSH32(0x488501u); DISPATCH_CALL(c, _ct); }
    { uint32_t _a=c->eax,_b=0x30u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    PUSH32(c->eax);
    c->ecx = (uint32_t)((c->ebp+0xffffffa8u));
    PUSH32(0x48850du); sub_004128d2(c);
    c->eax = (uint32_t)(MR32(c->edi));
    c->ecx = (uint32_t)((c->ebp+0xffffff78u));
    PUSH32(c->ecx);
    c->ecx = (uint32_t)(c->edi);
    { uint32_t _ct = MR32(c->eax+0x80u); PUSH32(0x48851eu); DISPATCH_CALL(c, _ct); }
    FPUSH(0.0);
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    c->eax = (uint32_t)(MR32(c->ecx));
    MRF32(c->ebp+0xcu) = (float)ST(0);
    MRF32(c->ebp+0x8u) = (float)ST(0);
    FPOP();
    { uint32_t _ct = MR32(c->eax+0x3cu); PUSH32(0x48852eu); DISPATCH_CALL(c, _ct); }
    c->esi = (uint32_t)(c->eax);
    MR32(c->ebp+0xfffffff0u) = (c->esi);
    { uint32_t _r=c->esi & c->esi; FLAGS_LOG_M(_r,32,0x3fu); }
    if(CC_E) goto L_0048862d;
    goto L_0048853b;
L_0048851e:; /* --- block --- */
    FPUSH(0.0);
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    c->eax = (uint32_t)(MR32(c->ecx));
    MRF32(c->ebp+0xcu) = (float)ST(0);
    MRF32(c->ebp+0x8u) = (float)ST(0);
    FPOP();
    { uint32_t _ct = MR32(c->eax+0x3cu); PUSH32(0x48852eu); DISPATCH_CALL(c, _ct); }
    c->esi = (uint32_t)(c->eax);
    MR32(c->ebp+0xfffffff0u) = (c->esi);
    { uint32_t _r=c->esi & c->esi; FLAGS_LOG_M(_r,32,0x3fu); }
    if(CC_E) goto L_0048862d;
    goto L_0048853b;
L_0048853b:; /* --- block --- */
    c->eax = (uint32_t)(MR32(c->esi));
    c->ecx = (uint32_t)(c->esi);
    { uint32_t _ct = MR32(c->eax+0x56cu); PUSH32(0x488545u); DISPATCH_CALL(c, _ct); }
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_NE) goto L_0048862d;
    goto L_0048854d;
L_0048854d:; /* --- block --- */
    c->ecx = (uint32_t)(MR32(0x116f628u));
    c->eax = (uint32_t)(MR32(c->ecx));
    { uint32_t _ct = MR32(c->eax+0x158u); PUSH32(0x48855bu); DISPATCH_CALL(c, _ct); }
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_NE) goto L_00488576;
    goto L_0048855f;
L_0048855f:; /* --- block --- */
    c->ecx = (uint32_t)(MR32(0x116f628u));
    c->eax = (uint32_t)(MR32(c->ecx));
    { uint32_t _ct = MR32(c->eax+0x178u); PUSH32(0x48856du); DISPATCH_CALL(c, _ct); }
    { uint32_t _a=c->eax,_b=0x4u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_0048862d;
    goto L_00488576;
L_00488576:; /* --- block --- */
    c->ecx = (uint32_t)(MR32(0x11d99d8u));
    c->eax = (uint32_t)(MR32(c->ecx));
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    { uint32_t _a=c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->ebx = (uint32_t)(_r); }
    PUSH32(c->ebx);
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x488585u); DISPATCH_CALL(c, _ct); }
    c->edx = (uint32_t)(MR32(c->eax));
    c->ecx = (uint32_t)((c->ebp+0xffffffdcu));
    PUSH32(c->ecx);
    c->ecx = (uint32_t)((c->ebp+0xffffffe0u));
    PUSH32(c->ecx);
    c->ecx = (uint32_t)(c->eax);
    { uint32_t _ct = MR32(c->edx+0x38u); PUSH32(0x488594u); DISPATCH_CALL(c, _ct); }
    PUSH32(0xd4ab40u);
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4885a2u); DISPATCH_CALL(c, _ct); }
    c->ecx = (uint32_t)(MR32(0x11d99dcu));
    c->eax = (uint32_t)(MR32(c->ecx));
    c->edx = (uint32_t)((c->ebp+0xffffffb8u));
    PUSH32(c->edx);
    MR32(c->ebp+0xfffffffcu) = (0xcu);
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x4885b8u); DISPATCH_CALL(c, _ct); }
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    c->esi = (uint32_t)(c->eax);
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4885c7u); DISPATCH_CALL(c, _ct); }
    c->eax = (uint32_t)((c->ebp+0xffffffe8u));
    PUSH32(c->eax);
    c->eax = (uint32_t)((c->ebp+0xffffffe4u));
    { uint32_t _a=c->esi,_b=0x28u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    PUSH32(c->eax);
    c->ecx = (uint32_t)(c->esi);
    MR32(c->ebp+0xffffffe8u) = (0x4u);
    PUSH32(0x4885e0u); sub_00488f9e(c);
    c->edi = (uint32_t)(MR32(c->esi+0x4u));
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_004885fc;
    goto L_004885ea;
L_004885ea:; /* --- block --- */
    c->eax = (uint32_t)(MR32(c->eax+0x10u));
    { uint32_t _a=MR32(c->eax),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_004885f6;
    goto L_004885f1;
L_004885f1:; /* --- block --- */
    { uint32_t _a=MR32(c->eax+0x58u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_NE) goto L_004885fc;
    goto L_004885f6;
L_004885f6:; /* --- block --- */
    FPUSH((double)MRF32(c->ebp+0xffffffe0u));
    MRF32(c->ebp+0xcu) = (float)ST(0);
    FPOP();
    c->eax = (uint32_t)((c->ebp+0xffffffe4u));
    PUSH32(c->eax);
    c->eax = (uint32_t)((c->ebp+0xffffffe8u));
    PUSH32(c->eax);
    c->ecx = (uint32_t)(c->esi);
    MR32(c->ebp+0xffffffe4u) = (0x5u);
    PUSH32(0x488612u); sub_00488f9e(c);
    c->eax = (uint32_t)(MR32(c->eax));
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_0048862a;
    goto L_00488618;
L_004885fc:; /* --- block --- */
    c->eax = (uint32_t)((c->ebp+0xffffffe4u));
    PUSH32(c->eax);
    c->eax = (uint32_t)((c->ebp+0xffffffe8u));
    PUSH32(c->eax);
    c->ecx = (uint32_t)(c->esi);
    MR32(c->ebp+0xffffffe4u) = (0x5u);
    PUSH32(0x488612u); sub_00488f9e(c);
    c->eax = (uint32_t)(MR32(c->eax));
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_0048862a;
    goto L_00488618;
L_00488618:; /* --- block --- */
    c->eax = (uint32_t)(MR32(c->eax+0x10u));
    { uint32_t _a=MR32(c->eax),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_E) goto L_00488624;
    goto L_0048861f;
L_0048861f:; /* --- block --- */
    { uint32_t _a=MR32(c->eax+0x58u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    if(CC_NE) goto L_0048862a;
    goto L_00488624;
L_00488624:; /* --- block --- */
    FPUSH((double)MRF32(c->ebp+0xffffffdcu));
    MRF32(c->ebp+0x8u) = (float)ST(0);
    FPOP();
    c->esi = (uint32_t)(MR32(c->ebp+0xfffffff0u));
    c->ecx = (uint32_t)(MR32(0x115ca84u));
    PUSH32(0x488638u); sub_004068b2(c);
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_NE) goto L_00488672;
    goto L_0048863c;
L_0048862a:; /* --- block --- */
    c->esi = (uint32_t)(MR32(c->ebp+0xfffffff0u));
    c->ecx = (uint32_t)(MR32(0x115ca84u));
    PUSH32(0x488638u); sub_004068b2(c);
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_NE) goto L_00488672;
    goto L_0048863c;
L_0048862d:; /* --- block --- */
    c->ecx = (uint32_t)(MR32(0x115ca84u));
    PUSH32(0x488638u); sub_004068b2(c);
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_NE) goto L_00488672;
    goto L_0048863c;
L_0048863c:; /* --- block --- */
    c->eax = (uint32_t)(MR32(0x115ca84u));
    c->eax = (uint32_t)(MR32(c->eax+0x14u));
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x0cu); }
    if(CC_E) goto L_0048864d;
    goto L_00488648;
L_00488648:; /* --- block --- */
    { uint32_t _a=MR8(c->eax),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    if(CC_NE) goto L_00488672;
    goto L_0048864d;
L_0048864d:; /* --- block --- */
    c->ecx = (uint32_t)(MR32(0x12a1d68u));
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    if(CC_E) goto L_00488660;
    goto L_00488657;
L_00488657:; /* --- block --- */
    c->eax = (uint32_t)(MR32(c->ecx));
    { uint32_t _ct = MR32(c->eax+0x34u); PUSH32(0x48865cu); DISPATCH_CALL(c, _ct); }
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_NE) goto L_00488672;
    goto L_00488660;
L_00488660:; /* --- block --- */
    { uint32_t _r=c->esi & c->esi; FLAGS_LOG_M(_r,32,0x3fu); }
    if(CC_E) goto L_0048867a;
    goto L_00488664;
L_00488664:; /* --- block --- */
    c->eax = (uint32_t)(MR32(c->esi));
    c->ecx = (uint32_t)(c->esi);
    { uint32_t _ct = MR32(c->eax+0x3c8u); PUSH32(0x48866eu); DISPATCH_CALL(c, _ct); }
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    if(CC_NE) goto L_0048867a;
    goto L_00488672;
L_00488672:; /* --- block --- */
    FPUSH(0.0);
    MRF32(c->ebp+0x8u) = (float)ST(0);
    MRF32(c->ebp+0xcu) = (float)ST(0);
    FPOP();
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    FPUSH((double)MRF32(c->ebp+0x8u));
    c->eax = (uint32_t)(MR32(c->ecx));
    PUSH32(c->ecx);
    PUSH32(c->ecx);
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(c->ebp+0xcu));
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    { uint32_t _ct = MR32(c->eax+0x98u); PUSH32(0x488694u); DISPATCH_CALL(c, _ct); }
    goto L_004886ad;
L_0048867a:; /* --- block --- */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    FPUSH((double)MRF32(c->ebp+0x8u));
    c->eax = (uint32_t)(MR32(c->ecx));
    PUSH32(c->ecx);
    PUSH32(c->ecx);
    MRF32(c->esp+0x4u) = (float)ST(0);
    FPOP();
    FPUSH((double)MRF32(c->ebp+0xcu));
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    { uint32_t _ct = MR32(c->eax+0x98u); PUSH32(0x488694u); DISPATCH_CALL(c, _ct); }
    goto L_004886ad;
L_00488696:; /* --- block --- */
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    PUSH32(c->ecx);
    c->ecx = (uint32_t)(MR32(c->ebp+0x8u));
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    PUSH32(0x4886a5u); sub_0091cb47(c);
    PUSH32(c->eax);
    c->ecx = (uint32_t)(c->esi);
    PUSH32(0x4886adu); sub_004880dd(c);
    cdbg(c, c->esi, 3);            /* (card t_392ed144) lista DEPOIS do push do player */
    PUSH32(0x4886b2u); sub_008adfff(c);
    POP32(c->eip); c->esp += 8u; return;
L_004886a5:; /* --- block --- */
    PUSH32(c->eax);
    c->ecx = (uint32_t)(c->esi);
    PUSH32(0x4886adu); sub_004880dd(c);
    cdbg(c, c->esi, 3);            /* (card t_392ed144) lista DEPOIS do push do player */
    PUSH32(0x4886b2u); sub_008adfff(c);
    POP32(c->eip); c->esp += 8u; return;
L_004886ad:; /* --- block --- */
    PUSH32(0x4886b2u); sub_008adfff(c);
    POP32(c->eip); c->esp += 8u; return;
}
