/* sub_008ba509 — completa (jump table resolvida).  Card t_1842e036 (R30).
 *
 * Por que este arquivo existe (medido no gate R30g): depois do winsock entrar,
 * o cliente Magma do front end completou o handshake de verdade —
 *
 *   [net] recv/send na 0x5a0c0008 ...
 *   [printf] conn made
 *   [printf] ->N req fsys ... {TXN=Hello, clientString=bfwest-pc, sku=125170, ...}
 *   [printf] <-N res fsys ... {TXN=Hello, domainPartition.domain=eagames, ...}
 *
 * — e em seguida morreu num DISPATCH_TAIL sem corpo:
 *
 *   [missing] tail dispatch a 0x008ba55a ... (esp=0x05fee604, topo=0x05fee668)
 *   [fatal] SIGSEGV ... eip=0x00000000 esp=0xffffffa2 ebp=0x0000001e
 *
 * sub_008ba509 é pequena mas tem um switch de MSVC:
 *
 *   8ba51b  jmp dword ptr [eax*4 + 0x8ba581]     ; tabela em .text
 *
 * O lift que está em gen/all2/shard_0033.c foi gerado SEM JTSWITCH=1, então
 * esse jump virou um DISPATCH_TAIL para 0x8ba522/0x8ba55a/0x8ba55e, que não são
 * blocos da função nem funções em g_dtab: o dispatcher engolia o jump SEM
 * empilhar retorno e ainda assim fazia POP32 — a pilha ia para 0xffffffa2 e o
 * `ret` seguinte saltava para 0x00000000.  (É o mesmo modo de falha de
 * sub_00401078/shard_0010, documentado em sub_00401078_full.c.)
 *
 * Este é o MESMO lift gerado com JTSWITCH=1
 * (`JTSWITCH=1 tools/lift.py bfheroes.exe 0x8ba509`): os blocos que já existiam
 * continuam iguais e os cases (0x8ba522/0x8ba55a/0x8ba55e) passam a ser labels
 * dentro do corpo, ligados pelo `switch`.  O shard NÃO é tocado: o símbolo
 * sub_008ba509 de /tmp/bfhobj4/shard_0033.o é renomeado para
 * sub_008ba509_partial no build (build_f3d.sh), então a fntab e os call-sites
 * diretos resolvem aqui.
 */
#include "cpu.h"
#include <math.h>
void dispatch_indirect(CPU*,uint32_t);
void dispatch_tail(CPU*);
void cpuid_shim(CPU*);
uint64_t rdtsc_shim(void);

void sub_008ba509(CPU *c);

/* ===== sub_008ba509  (62 insns, 18 blocks) ===== */
void sub_008ba509(CPU *restrict c) {
    goto L_008ba509;
L_008ba509:; /* --- block --- */
    /* 008ba509  movsx eax, byte ptr [ecx + 4] */
    c->eax = (uint32_t)((uint32_t)(int32_t)(int8_t)(MR8(c->ecx+0x4u)));
    /* 008ba50d  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 008ba50e  push esi */
    PUSH32(c->esi);
    /* 008ba50f  cmp eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008ba512  ja 0x8ba578 */
    if(CC_A) goto L_008ba578;
    goto L_008ba514;
L_008ba514:; /* --- block --- */
    /* 008ba514  movzx eax, byte ptr [eax + 0x8ba58d] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+0x8ba58du)));
    /* 008ba51b  jmp dword ptr [eax*4 + 0x8ba581] */
    switch (c->eax) {   /* jump table 0x8ba581 */
    case 0u: if (MR32(0x8ba581u) == 0x8ba55eu) goto L_008ba55e; break;
    case 1u: if (MR32(0x8ba585u) == 0x8ba522u) goto L_008ba522; break;
    case 2u: if (MR32(0x8ba589u) == 0x8ba55au) goto L_008ba55a; break;
    }
    DISPATCH_TAIL(c, MR32(c->eax*4+0x8ba581u));   /* indirect tail call */
L_008ba522:; /* --- block --- */
    /* 008ba522  movsx esi, word ptr [ecx + 6] */
    c->esi = (uint32_t)((uint32_t)(int32_t)(int16_t)(MR16(c->ecx+0x6u)));
    /* 008ba526  mov eax, esi */
    c->eax = (uint32_t)(c->esi);
    /* 008ba528  and eax, 0x80000003 */
    { uint32_t _r=(c->eax) & (0x80000003u); FLAGS_LOG_M(_r,32,0x1cu); c->eax = (uint32_t)(_r); }
    /* 008ba52d  jns 0x8ba534 */
    if(CC_NS) goto L_008ba534;
    goto L_008ba52f;
L_008ba52f:; /* --- block --- */
    /* 008ba52f  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 008ba530  or eax, 0xfffffffc */
    { uint32_t _r=(c->eax) | (0xfffffffcu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 008ba533  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x0cu|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 008ba534  jne 0x8ba544 */
    if(CC_NE) goto L_008ba544;
    goto L_008ba536;
L_008ba534:; /* --- block --- */
    /* 008ba534  jne 0x8ba544 */
    if(CC_NE) goto L_008ba544;
    goto L_008ba536;
L_008ba536:; /* --- block --- */
    /* 008ba536  push edi */
    PUSH32(c->edi);
    /* 008ba537  mov eax, esi */
    c->eax = (uint32_t)(c->esi);
    /* 008ba539  push 0x64 */
    PUSH32(0x64u);
    /* 008ba53b  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008ba53c  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008ba53d  idiv edi */
    { int64_t _n=(int64_t)(((uint64_t)c->edx<<32)|c->eax); int32_t _d=(int32_t)(c->edi); if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 008ba53f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008ba540  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 008ba542  jne 0x8ba552 */
    if(CC_NE) goto L_008ba552;
    goto L_008ba544;
L_008ba544:; /* --- block --- */
    /* 008ba544  mov eax, esi */
    c->eax = (uint32_t)(c->esi);
    /* 008ba546  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008ba547  mov esi, 0x190 */
    c->esi = (uint32_t)(0x190u);
    /* 008ba54c  idiv esi */
    { int64_t _n=(int64_t)(((uint64_t)c->edx<<32)|c->eax); int32_t _d=(int32_t)(c->esi); if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 008ba54e  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 008ba550  jne 0x8ba556 */
    if(CC_NE) goto L_008ba556;
    goto L_008ba552;
L_008ba552:; /* --- block --- */
    /* 008ba552  push 0x1d */
    PUSH32(0x1du);
    /* 008ba554  jmp 0x8ba560 */
    goto L_008ba560;
L_008ba556:; /* --- block --- */
    /* 008ba556  push 0x1c */
    PUSH32(0x1cu);
    /* 008ba558  jmp 0x8ba560 */
    goto L_008ba560;
L_008ba55a:; /* --- block --- */
    /* 008ba55a  push 0x1e */
    PUSH32(0x1eu);
    /* 008ba55c  jmp 0x8ba560 */
    goto L_008ba560;
L_008ba55e:; /* --- block --- */
    /* 008ba55e  push 0x1f */
    PUSH32(0x1fu);
    /* 008ba560  mov al, byte ptr [esp + 0xc] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->esp+0xcu))&0xffu);
    /* 008ba564  pop edx */
    { uint32_t _t; POP32(_t); c->edx = (uint32_t)(_t); }
    /* 008ba565  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 008ba567  jle 0x8ba574 */
    if(CC_LE) goto L_008ba574;
    goto L_008ba569;
L_008ba560:; /* --- block --- */
    /* 008ba560  mov al, byte ptr [esp + 0xc] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->esp+0xcu))&0xffu);
    /* 008ba564  pop edx */
    { uint32_t _t; POP32(_t); c->edx = (uint32_t)(_t); }
    /* 008ba565  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 008ba567  jle 0x8ba574 */
    if(CC_LE) goto L_008ba574;
    goto L_008ba569;
L_008ba569:; /* --- block --- */
    /* 008ba569  cmp al, dl */
    { uint32_t _a=(uint8_t)c->eax,_b=(uint8_t)c->edx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008ba56b  jg 0x8ba574 */
    if(CC_G) goto L_008ba574;
    goto L_008ba56d;
L_008ba56d:; /* --- block --- */
    /* 008ba56d  mov byte ptr [ecx + 5], al */
    MR8(c->ecx+0x5u) = ((uint8_t)c->eax);
    /* 008ba570  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008ba572  jmp 0x8ba57b */
    goto L_008ba57b;
L_008ba574:; /* --- block --- */
    /* 008ba574  push -3 */
    PUSH32(0xfffffffdu);
    /* 008ba576  jmp 0x8ba57a */
    goto L_008ba57a;
L_008ba578:; /* --- block --- */
    /* 008ba578  push -2 */
    PUSH32(0xfffffffeu);
    /* 008ba57a  pop eax */
    { uint32_t _t; POP32(_t); c->eax = (uint32_t)(_t); }
    /* 008ba57b  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008ba57c  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_008ba57a:; /* --- block --- */
    /* 008ba57a  pop eax */
    { uint32_t _t; POP32(_t); c->eax = (uint32_t)(_t); }
    /* 008ba57b  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008ba57c  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_008ba57b:; /* --- block --- */
    /* 008ba57b  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008ba57c  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
