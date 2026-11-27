/* sub_0093f3ce — COMPLETA, com a jump table resolvida (JTSWITCH=1).
 *
 * Por que este arquivo existe (card t_a57c9794, medido no R63):
 *   sub_0093f3ce (0x93f3ce-0x9403e5, ~4 KB) e' um decodificador de fluxo
 *   comprimido (testa o magic 0x8b1f = gzip) com um switch de MSVC em
 *   0x93f440/0x93f478:
 *
 *       93f440  jmp dword ptr [eax*4 + 0x9403e6]     ; tabela em .text
 *
 *   O shard gerado (gen/all2/shard_0011.c) veio SEM JTSWITCH=1, entao esse
 *   jmp virou DISPATCH_TAIL e o case 0 (0x93f447) nao existe como funcao
 *   registrada.  Resultado medido no gate R63 (depois de o loadTemplates
 *   rodar e o startLevel seguir para 0x514be3):
 *
 *     [missing] tail dispatch a 0x0093f447 ... (esp=0x05fee310, topo=0x00000144)
 *     [fatal] host fault rip=... (laco de faults com o mesmo rip)
 *
 *   O dispatcher engolia o jmp e a pilha ficava com o topo do frame do
 *   chamador, o que travava a execucao.  Com a tabela resolvida, o case 0 vai
 *   direto para L_0093f447 e o switch inteiro (29 casos) deixa de passar pelo
 *   dispatcher.  Mesmo tratamento de sub_00401078_full.c / sub_008ba509_full.c
 *   / sub_0067b598_full.c: o simbolo do shard e' renomeado para
 *   sub_0093f3ce_partial em build_f3d.sh e este arquivo fornece o corpo bom.
 */
#include "cpu.h"
#include <math.h>
void dispatch_indirect(CPU*,uint32_t);
void dispatch_tail(CPU*);
void cpuid_shim(CPU*);
uint64_t rdtsc_shim(void);

void sub_008ae82a(CPU *c);
void sub_0093f2de(CPU *c);
void sub_0093f2fb(CPU *c);
void sub_0093f3ce(CPU *c);
void sub_00942247(CPU *c);
void sub_00942389(CPU *c);
void sub_00942767(CPU *c);
void sub_00942b5b(CPU *c);

/* ===== sub_0093f3ce  (1732 insns, 308 blocks) ===== */
void sub_0093f3ce(CPU *restrict c) {
    goto L_0093f3ce;
L_0093f3ce:; /* --- block --- */
    /* 0093f3ce  push ebp */
    PUSH32(c->ebp);
    /* 0093f3cf  mov ebp, esp */
    c->ebp = (uint32_t)(c->esp);
    /* 0093f3d1  sub esp, 0x34 */
    { uint32_t _a=c->esp,_b=0x34u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->esp = (uint32_t)(_r); }
    /* 0093f3d4  push ebx */
    PUSH32(c->ebx);
    /* 0093f3d5  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093f3d7  push esi */
    PUSH32(c->esi);
    /* 0093f3d8  push edi */
    PUSH32(c->edi);
    /* 0093f3d9  mov dword ptr [ebp - 0x34], edx */
    MR32(c->ebp+0xffffffccu) = (c->edx);
    /* 0093f3dc  mov dword ptr [ebp - 0xc], ecx */
    MR32(c->ebp+0xfffffff4u) = (c->ecx);
    /* 0093f3df  cmp ecx, eax */
    { uint32_t _a=c->ecx,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f3e1  je 0x93f435 */
    if(CC_E) goto L_0093f435;
    goto L_0093f3e3;
L_0093f3e3:; /* --- block --- */
    /* 0093f3e3  mov esi, dword ptr [ecx + 0x1c] */
    c->esi = (uint32_t)(MR32(c->ecx+0x1cu));
    /* 0093f3e6  cmp esi, eax */
    { uint32_t _a=c->esi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f3e8  je 0x93f435 */
    if(CC_E) goto L_0093f435;
    goto L_0093f3ea;
L_0093f3ea:; /* --- block --- */
    /* 0093f3ea  cmp dword ptr [ecx + 0xc], eax */
    { uint32_t _a=MR32(c->ecx+0xcu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f3ed  je 0x93f435 */
    if(CC_E) goto L_0093f435;
    goto L_0093f3ef;
L_0093f3ef:; /* --- block --- */
    /* 0093f3ef  cmp dword ptr [ecx], eax */
    { uint32_t _a=MR32(c->ecx),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f3f1  jne 0x93f3f8 */
    if(CC_NE) goto L_0093f3f8;
    goto L_0093f3f3;
L_0093f3f3:; /* --- block --- */
    /* 0093f3f3  cmp dword ptr [ecx + 4], eax */
    { uint32_t _a=MR32(c->ecx+0x4u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f3f6  jne 0x93f435 */
    if(CC_NE) goto L_0093f435;
    goto L_0093f3f8;
L_0093f3f8:; /* --- block --- */
    /* 0093f3f8  cmp dword ptr [esi], 0xb */
    { uint32_t _a=MR32(c->esi),_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f3fb  jne 0x93f403 */
    if(CC_NE) goto L_0093f403;
    goto L_0093f3fd;
L_0093f3fd:; /* --- block --- */
    /* 0093f3fd  mov dword ptr [esi], 0xc */
    MR32(c->esi) = (0xcu);
    /* 0093f403  and dword ptr [ebp - 0x28], 0 */
    { uint32_t _r=(MR32(c->ebp+0xffffffd8u)) & (0x0u); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ebp+0xffffffd8u) = (_r); }
    /* 0093f407  mov ebx, dword ptr [esi + 0x30] */
    c->ebx = (uint32_t)(MR32(c->esi+0x30u));
    /* 0093f40a  mov edi, dword ptr [esi + 0x34] */
    c->edi = (uint32_t)(MR32(c->esi+0x34u));
    /* 0093f40d  mov eax, ecx */
    c->eax = (uint32_t)(c->ecx);
    /* 0093f40f  mov ecx, dword ptr [eax + 0xc] */
    c->ecx = (uint32_t)(MR32(c->eax+0xcu));
    /* 0093f412  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0093f414  mov dword ptr [ebp - 0x1c], ecx */
    MR32(c->ebp+0xffffffe4u) = (c->ecx);
    /* 0093f417  mov ecx, dword ptr [eax + 0x10] */
    c->ecx = (uint32_t)(MR32(c->eax+0x10u));
    /* 0093f41a  mov eax, dword ptr [eax + 4] */
    c->eax = (uint32_t)(MR32(c->eax+0x4u));
    /* 0093f41d  mov dword ptr [ebp - 4], eax */
    MR32(c->ebp+0xfffffffcu) = (c->eax);
    /* 0093f420  mov dword ptr [ebp - 0x30], eax */
    MR32(c->ebp+0xffffffd0u) = (c->eax);
    /* 0093f423  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0093f425  mov dword ptr [ebp - 8], edx */
    MR32(c->ebp+0xfffffff8u) = (c->edx);
    /* 0093f428  mov edx, ecx */
    c->edx = (uint32_t)(c->ecx);
    /* 0093f42a  mov dword ptr [ebp - 0x14], ecx */
    MR32(c->ebp+0xffffffecu) = (c->ecx);
    /* 0093f42d  mov dword ptr [ebp - 0x20], edx */
    MR32(c->ebp+0xffffffe0u) = (c->edx);
    /* 0093f430  cmp eax, 0x1c */
    { uint32_t _a=c->eax,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f433  jbe 0x93f440 */
    if(CC_BE) goto L_0093f440;
    goto L_0093f435;
L_0093f403:; /* --- block --- */
    /* 0093f403  and dword ptr [ebp - 0x28], 0 */
    { uint32_t _r=(MR32(c->ebp+0xffffffd8u)) & (0x0u); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ebp+0xffffffd8u) = (_r); }
    /* 0093f407  mov ebx, dword ptr [esi + 0x30] */
    c->ebx = (uint32_t)(MR32(c->esi+0x30u));
    /* 0093f40a  mov edi, dword ptr [esi + 0x34] */
    c->edi = (uint32_t)(MR32(c->esi+0x34u));
    /* 0093f40d  mov eax, ecx */
    c->eax = (uint32_t)(c->ecx);
    /* 0093f40f  mov ecx, dword ptr [eax + 0xc] */
    c->ecx = (uint32_t)(MR32(c->eax+0xcu));
    /* 0093f412  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0093f414  mov dword ptr [ebp - 0x1c], ecx */
    MR32(c->ebp+0xffffffe4u) = (c->ecx);
    /* 0093f417  mov ecx, dword ptr [eax + 0x10] */
    c->ecx = (uint32_t)(MR32(c->eax+0x10u));
    /* 0093f41a  mov eax, dword ptr [eax + 4] */
    c->eax = (uint32_t)(MR32(c->eax+0x4u));
    /* 0093f41d  mov dword ptr [ebp - 4], eax */
    MR32(c->ebp+0xfffffffcu) = (c->eax);
    /* 0093f420  mov dword ptr [ebp - 0x30], eax */
    MR32(c->ebp+0xffffffd0u) = (c->eax);
    /* 0093f423  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0093f425  mov dword ptr [ebp - 8], edx */
    MR32(c->ebp+0xfffffff8u) = (c->edx);
    /* 0093f428  mov edx, ecx */
    c->edx = (uint32_t)(c->ecx);
    /* 0093f42a  mov dword ptr [ebp - 0x14], ecx */
    MR32(c->ebp+0xffffffecu) = (c->ecx);
    /* 0093f42d  mov dword ptr [ebp - 0x20], edx */
    MR32(c->ebp+0xffffffe0u) = (c->edx);
    /* 0093f430  cmp eax, 0x1c */
    { uint32_t _a=c->eax,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f433  jbe 0x93f440 */
    if(CC_BE) goto L_0093f440;
    goto L_0093f435;
L_0093f435:; /* --- block --- */
    /* 0093f435  push -2 */
    PUSH32(0xfffffffeu);
    /* 0093f437  pop eax */
    { uint32_t _t; POP32(_t); c->eax = (uint32_t)(_t); }
    /* 0093f438  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0093f439  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0093f43a  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0093f43b  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 0093f43c  ret  */
    POP32(c->eip); return;
L_0093f437:; /* --- block --- */
    /* 0093f437  pop eax */
    { uint32_t _t; POP32(_t); c->eax = (uint32_t)(_t); }
    /* 0093f438  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0093f439  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0093f43a  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0093f43b  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 0093f43c  ret  */
    POP32(c->eip); return;
L_0093f438:; /* --- block --- */
    /* 0093f438  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0093f439  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0093f43a  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0093f43b  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 0093f43c  ret  */
    POP32(c->eip); return;
L_0093f43d:; /* --- block --- */
    /* 0093f43d  mov edx, dword ptr [ebp - 0x20] */
    c->edx = (uint32_t)(MR32(c->ebp+0xffffffe0u));
    /* 0093f440  jmp dword ptr [eax*4 + 0x9403e6] */
    switch (c->eax) {   /* jump table 0x9403e6 */
    case 0u: if (MR32(0x9403e6u) == 0x93f447u) goto L_0093f447; break;
    case 1u: if (MR32(0x9403eau) == 0x93f56du) goto L_0093f56d; break;
    case 2u: if (MR32(0x9403eeu) == 0x93f5ecu) goto L_0093f5ec; break;
    case 3u: if (MR32(0x9403f2u) == 0x93f64eu) goto L_0093f64e; break;
    case 4u: if (MR32(0x9403f6u) == 0x93f67fu) goto L_0093f67f; break;
    case 5u: if (MR32(0x9403fau) == 0x93f6ddu) goto L_0093f6dd; break;
    case 6u: if (MR32(0x9403feu) == 0x93f732u) goto L_0093f732; break;
    case 7u: if (MR32(0x940402u) == 0x93f792u) goto L_0093f792; break;
    case 8u: if (MR32(0x940406u) == 0x93f7f2u) goto L_0093f7f2; break;
    case 9u: if (MR32(0x94040au) == 0x93f874u) goto L_0093f874; break;
    case 10u: if (MR32(0x94040eu) == 0x93f8aeu) goto L_0093f8ae; break;
    case 11u: if (MR32(0x940412u) == 0x93f8d2u) goto L_0093f8d2; break;
    case 12u: if (MR32(0x940416u) == 0x93f8dcu) goto L_0093f8dc; break;
    case 13u: if (MR32(0x94041au) == 0x93f971u) goto L_0093f971; break;
    case 14u: if (MR32(0x94041eu) == 0x93f9ceu) goto L_0093f9ce; break;
    case 15u: if (MR32(0x940422u) == 0x93fa43u) goto L_0093fa43; break;
    case 16u: if (MR32(0x940426u) == 0x93fae1u) goto L_0093fae1; break;
    case 17u: if (MR32(0x94042au) == 0x93fd4eu) goto L_0093fd4e; break;
    case 18u: if (MR32(0x94042eu) == 0x93fdb6u) goto L_0093fdb6; break;
    case 19u: if (MR32(0x940432u) == 0x93ff50u) goto L_0093ff50; break;
    case 20u: if (MR32(0x940436u) == 0x93ff96u) goto L_0093ff96; break;
    case 21u: if (MR32(0x94043au) == 0x9400aeu) goto L_009400ae; break;
    case 22u: if (MR32(0x94043eu) == 0x940113u) goto L_00940113; break;
    case 23u: if (MR32(0x940442u) == 0x94019au) goto L_0094019a; break;
    case 24u: if (MR32(0x940446u) == 0x9401bdu) goto L_009401bd; break;
    case 25u: if (MR32(0x94044au) == 0x94026fu) goto L_0094026f; break;
    case 26u: if (MR32(0x94044eu) == 0x9402f7u) goto L_009402f7; break;
    case 27u: if (MR32(0x940452u) == 0x940300u) goto L_00940300; break;
    case 28u: if (MR32(0x940456u) == 0x940352u) goto L_00940352; break;
    }
    DISPATCH_TAIL(c, MR32(c->eax*4+0x9403e6u));   /* indirect tail call */
L_0093f440:; /* --- block --- */
    /* 0093f440  jmp dword ptr [eax*4 + 0x9403e6] */
    switch (c->eax) {   /* jump table 0x9403e6 */
    case 0u: if (MR32(0x9403e6u) == 0x93f447u) goto L_0093f447; break;
    case 1u: if (MR32(0x9403eau) == 0x93f56du) goto L_0093f56d; break;
    case 2u: if (MR32(0x9403eeu) == 0x93f5ecu) goto L_0093f5ec; break;
    case 3u: if (MR32(0x9403f2u) == 0x93f64eu) goto L_0093f64e; break;
    case 4u: if (MR32(0x9403f6u) == 0x93f67fu) goto L_0093f67f; break;
    case 5u: if (MR32(0x9403fau) == 0x93f6ddu) goto L_0093f6dd; break;
    case 6u: if (MR32(0x9403feu) == 0x93f732u) goto L_0093f732; break;
    case 7u: if (MR32(0x940402u) == 0x93f792u) goto L_0093f792; break;
    case 8u: if (MR32(0x940406u) == 0x93f7f2u) goto L_0093f7f2; break;
    case 9u: if (MR32(0x94040au) == 0x93f874u) goto L_0093f874; break;
    case 10u: if (MR32(0x94040eu) == 0x93f8aeu) goto L_0093f8ae; break;
    case 11u: if (MR32(0x940412u) == 0x93f8d2u) goto L_0093f8d2; break;
    case 12u: if (MR32(0x940416u) == 0x93f8dcu) goto L_0093f8dc; break;
    case 13u: if (MR32(0x94041au) == 0x93f971u) goto L_0093f971; break;
    case 14u: if (MR32(0x94041eu) == 0x93f9ceu) goto L_0093f9ce; break;
    case 15u: if (MR32(0x940422u) == 0x93fa43u) goto L_0093fa43; break;
    case 16u: if (MR32(0x940426u) == 0x93fae1u) goto L_0093fae1; break;
    case 17u: if (MR32(0x94042au) == 0x93fd4eu) goto L_0093fd4e; break;
    case 18u: if (MR32(0x94042eu) == 0x93fdb6u) goto L_0093fdb6; break;
    case 19u: if (MR32(0x940432u) == 0x93ff50u) goto L_0093ff50; break;
    case 20u: if (MR32(0x940436u) == 0x93ff96u) goto L_0093ff96; break;
    case 21u: if (MR32(0x94043au) == 0x9400aeu) goto L_009400ae; break;
    case 22u: if (MR32(0x94043eu) == 0x940113u) goto L_00940113; break;
    case 23u: if (MR32(0x940442u) == 0x94019au) goto L_0094019a; break;
    case 24u: if (MR32(0x940446u) == 0x9401bdu) goto L_009401bd; break;
    case 25u: if (MR32(0x94044au) == 0x94026fu) goto L_0094026f; break;
    case 26u: if (MR32(0x94044eu) == 0x9402f7u) goto L_009402f7; break;
    case 27u: if (MR32(0x940452u) == 0x940300u) goto L_00940300; break;
    case 28u: if (MR32(0x940456u) == 0x940352u) goto L_00940352; break;
    }
    DISPATCH_TAIL(c, MR32(c->eax*4+0x9403e6u));   /* indirect tail call */
L_0093f447:; /* --- block --- */
    /* 0093f447  mov eax, dword ptr [esi + 8] */
    c->eax = (uint32_t)(MR32(c->esi+0x8u));
    /* 0093f44a  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093f44c  jne 0x93f478 */
    if(CC_NE) goto L_0093f478;
    goto L_0093f44e;
L_0093f44e:; /* --- block --- */
    /* 0093f44e  mov dword ptr [esi], 0xc */
    MR32(c->esi) = (0xcu);
    /* 0093f454  jmp 0x9402b6 */
    goto L_009402b6;
L_0093f459:; /* --- block --- */
    /* 0093f459  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f45d  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f463;
L_0093f463:; /* --- block --- */
    /* 0093f463  mov ecx, dword ptr [ebp - 8] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f466  movzx edx, byte ptr [ecx] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ecx)));
    /* 0093f469  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f46c  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f46e  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093f470  add ebx, edx */
    { uint32_t _a=c->ebx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f472  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f475  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f478  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f47b  jb 0x93f459 */
    if(CC_B) goto L_0093f459;
    goto L_0093f47d;
L_0093f478:; /* --- block --- */
    /* 0093f478  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f47b  jb 0x93f459 */
    if(CC_B) goto L_0093f459;
    goto L_0093f47d;
L_0093f47d:; /* --- block --- */
    /* 0093f47d  test al, 2 */
    { uint32_t _r=(uint8_t)c->eax & 0x2u; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0093f47f  je 0x93f4bd */
    if(CC_E) goto L_0093f4bd;
    goto L_0093f481;
L_0093f481:; /* --- block --- */
    /* 0093f481  cmp ebx, 0x8b1f */
    { uint32_t _a=c->ebx,_b=0x8b1fu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0093f487  jne 0x93f4bd */
    if(CC_NE) goto L_0093f4bd;
    goto L_0093f489;
L_0093f489:; /* --- block --- */
    /* 0093f489  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x04u); c->edi = (uint32_t)(_r); }
    /* 0093f48b  push edi */
    PUSH32(c->edi);
    /* 0093f48c  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x04u); c->edx = (uint32_t)(_r); }
    /* 0093f48e  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0093f490  call 0x942247 */
    PUSH32(0x93f495u); sub_00942247(c);
    /* 0093f495  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f498  mov byte ptr [ebp - 0x18], 0x1f */
    MR8(c->ebp+0xffffffe8u) = (0x1fu);
    /* 0093f49c  mov byte ptr [ebp - 0x17], 0x8b */
    MR8(c->ebp+0xffffffe9u) = (0x8bu);
    /* 0093f4a0  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 0093f4a3  push 2 */
    PUSH32(0x2u);
    /* 0093f4a5  lea edx, [ebp - 0x18] */
    c->edx = (uint32_t)((c->ebp+0xffffffe8u));
    /* 0093f4a8  call 0x942247 */
    PUSH32(0x93f4adu); sub_00942247(c);
    /* 0093f4ad  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f4b0  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f4b2  mov dword ptr [esi], 1 */
    MR32(c->esi) = (0x1u);
    /* 0093f4b8  jmp 0x9402b6 */
    goto L_009402b6;
L_0093f4bd:; /* --- block --- */
    /* 0093f4bd  and dword ptr [esi + 0x10], 0 */
    { uint32_t _r=(MR32(c->esi+0x10u)) & (0x0u); FLAGS_LOG_M(_r,32,0x00u); MR32(c->esi+0x10u) = (_r); }
    /* 0093f4c1  test al, 1 */
    { uint32_t _r=(uint8_t)c->eax & 0x1u; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0093f4c3  je 0x93f53f */
    if(CC_E) goto L_0093f53f;
    goto L_0093f4c5;
L_0093f4c5:; /* --- block --- */
    /* 0093f4c5  movzx eax, bl */
    c->eax = (uint32_t)((uint32_t)((uint8_t)c->ebx));
    /* 0093f4c8  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f4cb  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0093f4cd  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093f4d0  add eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093f4d2  push 0x1f */
    PUSH32(0x1fu);
    /* 0093f4d4  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093f4d6  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0093f4d7  div ecx */
    { uint64_t _n=((uint64_t)c->edx<<32)|c->eax; uint32_t _d=c->ecx; if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 0093f4d9  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093f4db  jne 0x93f53f */
    if(CC_NE) goto L_0093f53f;
    goto L_0093f4dd;
L_0093f4dd:; /* --- block --- */
    /* 0093f4dd  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093f4df  and al, 0xf */
    { uint32_t _r=((uint8_t)c->eax) & (0xfu); FLAGS_LOG_M(_r,8,0x00u); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0093f4e1  cmp al, 8 */
    { uint32_t _a=(uint8_t)c->eax,_b=0x8u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 0093f4e3  je 0x93f4f4 */
    if(CC_E) goto L_0093f4f4;
    goto L_0093f4e5;
L_0093f4e5:; /* --- block --- */
    /* 0093f4e5  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f4e8  mov dword ptr [eax + 0x18], 0x11382c8 */
    MR32(c->eax+0x18u) = (0x11382c8u);
    /* 0093f4ef  jmp 0x9402b0 */
    goto L_009402b0;
L_0093f4f4:; /* --- block --- */
    /* 0093f4f4  shr ebx, 4 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x4u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f4f7  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093f4f9  and eax, 0xf */
    { uint32_t _r=(c->eax) & (0xfu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093f4fc  add eax, 8 */
    { uint32_t _a=c->eax,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093f4ff  sub edi, 4 */
    { uint32_t _a=c->edi,_b=0x4u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f502  cmp eax, dword ptr [esi + 0x1c] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x1cu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0du); }
    /* 0093f505  jbe 0x93f516 */
    if(CC_BE) goto L_0093f516;
    goto L_0093f507;
L_0093f507:; /* --- block --- */
    /* 0093f507  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f50a  mov dword ptr [eax + 0x18], 0x11382e4 */
    MR32(c->eax+0x18u) = (0x11382e4u);
    /* 0093f511  jmp 0x9402b0 */
    goto L_009402b0;
L_0093f516:; /* --- block --- */
    /* 0093f516  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x04u); c->edi = (uint32_t)(_r); }
    /* 0093f518  push edi */
    PUSH32(c->edi);
    /* 0093f519  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x04u); c->edx = (uint32_t)(_r); }
    /* 0093f51b  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0093f51d  call 0x942b5b */
    PUSH32(0x93f522u); sub_00942b5b(c);
    /* 0093f522  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f525  shr ebx, 8 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f528  not ebx */
    c->ebx = (uint32_t)(~(c->ebx));
    /* 0093f52a  and ebx, 2 */
    { uint32_t _r=(c->ebx) & (0x2u); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f52d  or ebx, 9 */
    { uint32_t _r=(c->ebx) | (0x9u); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f530  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f533  mov dword ptr [ecx + 0x30], eax */
    MR32(c->ecx+0x30u) = (c->eax);
    /* 0093f536  mov dword ptr [esi], ebx */
    MR32(c->esi) = (c->ebx);
    /* 0093f538  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f53a  jmp 0x9402b6 */
    goto L_009402b6;
L_0093f53f:; /* --- block --- */
    /* 0093f53f  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f542  mov dword ptr [eax + 0x18], 0x11382b0 */
    MR32(c->eax+0x18u) = (0x11382b0u);
    /* 0093f549  jmp 0x9402b0 */
    goto L_009402b0;
L_0093f54e:; /* --- block --- */
    /* 0093f54e  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f552  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f558;
L_0093f558:; /* --- block --- */
    /* 0093f558  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f55b  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093f55e  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f561  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f563  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f565  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f567  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f56a  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f56d  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f570  jb 0x93f54e */
    if(CC_B) goto L_0093f54e;
    goto L_0093f572;
L_0093f56d:; /* --- block --- */
    /* 0093f56d  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f570  jb 0x93f54e */
    if(CC_B) goto L_0093f54e;
    goto L_0093f572;
L_0093f572:; /* --- block --- */
    /* 0093f572  mov dword ptr [esi + 0x10], ebx */
    MR32(c->esi+0x10u) = (c->ebx);
    /* 0093f575  cmp bl, 8 */
    { uint32_t _a=(uint8_t)c->ebx,_b=0x8u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x0cu); }
    /* 0093f578  je 0x93f589 */
    if(CC_E) goto L_0093f589;
    goto L_0093f57a;
L_0093f57a:; /* --- block --- */
    /* 0093f57a  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f57d  mov dword ptr [eax + 0x18], 0x11382f8 */
    MR32(c->eax+0x18u) = (0x11382f8u);
    /* 0093f584  jmp 0x9402b0 */
    goto L_009402b0;
L_0093f589:; /* --- block --- */
    /* 0093f589  test ebx, 0xe000 */
    { uint32_t _r=c->ebx & 0xe000u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f58f  je 0x93f5a0 */
    if(CC_E) goto L_0093f5a0;
    goto L_0093f591;
L_0093f591:; /* --- block --- */
    /* 0093f591  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f594  mov dword ptr [eax + 0x18], 0x1138314 */
    MR32(c->eax+0x18u) = (0x1138314u);
    /* 0093f59b  jmp 0x9402b0 */
    goto L_009402b0;
L_0093f5a0:; /* --- block --- */
    /* 0093f5a0  test ebx, 0x200 */
    { uint32_t _r=c->ebx & 0x200u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f5a6  je 0x93f5c1 */
    if(CC_E) goto L_0093f5c1;
    goto L_0093f5a8;
L_0093f5a8:; /* --- block --- */
    /* 0093f5a8  mov byte ptr [ebp - 0x18], bl */
    MR8(c->ebp+0xffffffe8u) = ((uint8_t)c->ebx);
    /* 0093f5ab  shr ebx, 8 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x3fu); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f5ae  mov byte ptr [ebp - 0x17], bl */
    MR8(c->ebp+0xffffffe9u) = ((uint8_t)c->ebx);
    /* 0093f5b1  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 0093f5b4  push 2 */
    PUSH32(0x2u);
    /* 0093f5b6  lea edx, [ebp - 0x18] */
    c->edx = (uint32_t)((c->ebp+0xffffffe8u));
    /* 0093f5b9  call 0x942247 */
    PUSH32(0x93f5beu); sub_00942247(c);
    /* 0093f5be  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f5c1  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f5c3  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f5c5  mov dword ptr [esi], 2 */
    MR32(c->esi) = (0x2u);
    /* 0093f5cb  jmp 0x93f5ec */
    goto L_0093f5ec;
L_0093f5c1:; /* --- block --- */
    /* 0093f5c1  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f5c3  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f5c5  mov dword ptr [esi], 2 */
    MR32(c->esi) = (0x2u);
    /* 0093f5cb  jmp 0x93f5ec */
    goto L_0093f5ec;
L_0093f5cd:; /* --- block --- */
    /* 0093f5cd  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f5d1  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f5d7;
L_0093f5d7:; /* --- block --- */
    /* 0093f5d7  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f5da  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093f5dd  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f5e0  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f5e2  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f5e4  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f5e6  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f5e9  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f5ec  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093f5ef  jb 0x93f5cd */
    if(CC_B) goto L_0093f5cd;
    goto L_0093f5f1;
L_0093f5ec:; /* --- block --- */
    /* 0093f5ec  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093f5ef  jb 0x93f5cd */
    if(CC_B) goto L_0093f5cd;
    goto L_0093f5f1;
L_0093f5f1:; /* --- block --- */
    /* 0093f5f1  test dword ptr [esi + 0x10], 0x200 */
    { uint32_t _r=MR32(c->esi+0x10u) & 0x200u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f5f8  je 0x93f623 */
    if(CC_E) goto L_0093f623;
    goto L_0093f5fa;
L_0093f5fa:; /* --- block --- */
    /* 0093f5fa  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093f5fc  shr eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x04u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f5ff  mov byte ptr [ebp - 0x17], al */
    MR8(c->ebp+0xffffffe9u) = ((uint8_t)c->eax);
    /* 0093f602  mov byte ptr [ebp - 0x18], bl */
    MR8(c->ebp+0xffffffe8u) = ((uint8_t)c->ebx);
    /* 0093f605  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093f607  shr eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x04u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f60a  shr ebx, 0x18 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x3fu); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f60d  mov byte ptr [ebp - 0x16], al */
    MR8(c->ebp+0xffffffeau) = ((uint8_t)c->eax);
    /* 0093f610  mov byte ptr [ebp - 0x15], bl */
    MR8(c->ebp+0xffffffebu) = ((uint8_t)c->ebx);
    /* 0093f613  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 0093f616  push 4 */
    PUSH32(0x4u);
    /* 0093f618  lea edx, [ebp - 0x18] */
    c->edx = (uint32_t)((c->ebp+0xffffffe8u));
    /* 0093f61b  call 0x942247 */
    PUSH32(0x93f620u); sub_00942247(c);
    /* 0093f620  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f623  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f625  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f627  mov dword ptr [esi], 3 */
    MR32(c->esi) = (0x3u);
    /* 0093f62d  jmp 0x93f64e */
    goto L_0093f64e;
L_0093f623:; /* --- block --- */
    /* 0093f623  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f625  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f627  mov dword ptr [esi], 3 */
    MR32(c->esi) = (0x3u);
    /* 0093f62d  jmp 0x93f64e */
    goto L_0093f64e;
L_0093f62f:; /* --- block --- */
    /* 0093f62f  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f633  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f639;
L_0093f639:; /* --- block --- */
    /* 0093f639  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f63c  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093f63f  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f642  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f644  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f646  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f648  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f64b  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f64e  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093f651  jb 0x93f62f */
    if(CC_B) goto L_0093f62f;
    goto L_0093f653;
L_0093f64e:; /* --- block --- */
    /* 0093f64e  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093f651  jb 0x93f62f */
    if(CC_B) goto L_0093f62f;
    goto L_0093f653;
L_0093f653:; /* --- block --- */
    /* 0093f653  test dword ptr [esi + 0x10], 0x200 */
    { uint32_t _r=MR32(c->esi+0x10u) & 0x200u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f65a  je 0x93f675 */
    if(CC_E) goto L_0093f675;
    goto L_0093f65c;
L_0093f65c:; /* --- block --- */
    /* 0093f65c  mov byte ptr [ebp - 0x18], bl */
    MR8(c->ebp+0xffffffe8u) = ((uint8_t)c->ebx);
    /* 0093f65f  shr ebx, 8 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x3fu); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f662  mov byte ptr [ebp - 0x17], bl */
    MR8(c->ebp+0xffffffe9u) = ((uint8_t)c->ebx);
    /* 0093f665  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 0093f668  push 2 */
    PUSH32(0x2u);
    /* 0093f66a  lea edx, [ebp - 0x18] */
    c->edx = (uint32_t)((c->ebp+0xffffffe8u));
    /* 0093f66d  call 0x942247 */
    PUSH32(0x93f672u); sub_00942247(c);
    /* 0093f672  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f675  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x04u); c->ebx = (uint32_t)(_r); }
    /* 0093f677  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x04u); c->edi = (uint32_t)(_r); }
    /* 0093f679  mov dword ptr [esi], 4 */
    MR32(c->esi) = (0x4u);
    /* 0093f67f  test dword ptr [esi + 0x10], 0x400 */
    { uint32_t _r=MR32(c->esi+0x10u) & 0x400u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f686  je 0x93f6d7 */
    if(CC_E) goto L_0093f6d7;
    goto L_0093f688;
L_0093f675:; /* --- block --- */
    /* 0093f675  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x04u); c->ebx = (uint32_t)(_r); }
    /* 0093f677  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x04u); c->edi = (uint32_t)(_r); }
    /* 0093f679  mov dword ptr [esi], 4 */
    MR32(c->esi) = (0x4u);
    /* 0093f67f  test dword ptr [esi + 0x10], 0x400 */
    { uint32_t _r=MR32(c->esi+0x10u) & 0x400u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f686  je 0x93f6d7 */
    if(CC_E) goto L_0093f6d7;
    goto L_0093f688;
L_0093f67f:; /* --- block --- */
    /* 0093f67f  test dword ptr [esi + 0x10], 0x400 */
    { uint32_t _r=MR32(c->esi+0x10u) & 0x400u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f686  je 0x93f6d7 */
    if(CC_E) goto L_0093f6d7;
    goto L_0093f688;
L_0093f688:; /* --- block --- */
    /* 0093f688  jmp 0x93f6a9 */
    goto L_0093f6a9;
L_0093f68a:; /* --- block --- */
    /* 0093f68a  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f68e  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f694;
L_0093f694:; /* --- block --- */
    /* 0093f694  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f697  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093f69a  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f69d  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f69f  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f6a1  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f6a3  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f6a6  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f6a9  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093f6ac  jb 0x93f68a */
    if(CC_B) goto L_0093f68a;
    goto L_0093f6ae;
L_0093f6a9:; /* --- block --- */
    /* 0093f6a9  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093f6ac  jb 0x93f68a */
    if(CC_B) goto L_0093f68a;
    goto L_0093f6ae;
L_0093f6ae:; /* --- block --- */
    /* 0093f6ae  test dword ptr [esi + 0x10], 0x200 */
    { uint32_t _r=MR32(c->esi+0x10u) & 0x200u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f6b5  mov dword ptr [esi + 0x38], ebx */
    MR32(c->esi+0x38u) = (c->ebx);
    /* 0093f6b8  je 0x93f6d3 */
    if(CC_E) goto L_0093f6d3;
    goto L_0093f6ba;
L_0093f6ba:; /* --- block --- */
    /* 0093f6ba  mov byte ptr [ebp - 0x18], bl */
    MR8(c->ebp+0xffffffe8u) = ((uint8_t)c->ebx);
    /* 0093f6bd  shr ebx, 8 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x3fu); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f6c0  mov byte ptr [ebp - 0x17], bl */
    MR8(c->ebp+0xffffffe9u) = ((uint8_t)c->ebx);
    /* 0093f6c3  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 0093f6c6  push 2 */
    PUSH32(0x2u);
    /* 0093f6c8  lea edx, [ebp - 0x18] */
    c->edx = (uint32_t)((c->ebp+0xffffffe8u));
    /* 0093f6cb  call 0x942247 */
    PUSH32(0x93f6d0u); sub_00942247(c);
    /* 0093f6d0  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f6d3  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x04u); c->ebx = (uint32_t)(_r); }
    /* 0093f6d5  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x04u); c->edi = (uint32_t)(_r); }
    /* 0093f6d7  mov dword ptr [esi], 5 */
    MR32(c->esi) = (0x5u);
    /* 0093f6dd  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0093f6e0  test ecx, 0x400 */
    { uint32_t _r=c->ecx & 0x400u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f6e6  je 0x93f72c */
    if(CC_E) goto L_0093f72c;
    goto L_0093f6e8;
L_0093f6d3:; /* --- block --- */
    /* 0093f6d3  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x04u); c->ebx = (uint32_t)(_r); }
    /* 0093f6d5  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x04u); c->edi = (uint32_t)(_r); }
    /* 0093f6d7  mov dword ptr [esi], 5 */
    MR32(c->esi) = (0x5u);
    /* 0093f6dd  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0093f6e0  test ecx, 0x400 */
    { uint32_t _r=c->ecx & 0x400u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f6e6  je 0x93f72c */
    if(CC_E) goto L_0093f72c;
    goto L_0093f6e8;
L_0093f6d7:; /* --- block --- */
    /* 0093f6d7  mov dword ptr [esi], 5 */
    MR32(c->esi) = (0x5u);
    /* 0093f6dd  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0093f6e0  test ecx, 0x400 */
    { uint32_t _r=c->ecx & 0x400u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f6e6  je 0x93f72c */
    if(CC_E) goto L_0093f72c;
    goto L_0093f6e8;
L_0093f6dd:; /* --- block --- */
    /* 0093f6dd  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0093f6e0  test ecx, 0x400 */
    { uint32_t _r=c->ecx & 0x400u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f6e6  je 0x93f72c */
    if(CC_E) goto L_0093f72c;
    goto L_0093f6e8;
L_0093f6e8:; /* --- block --- */
    /* 0093f6e8  mov eax, dword ptr [esi + 0x38] */
    c->eax = (uint32_t)(MR32(c->esi+0x38u));
    /* 0093f6eb  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f6ee  cmp eax, dword ptr [ebp - 4] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xfffffffcu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0du); }
    /* 0093f6f1  jbe 0x93f6f9 */
    if(CC_BE) goto L_0093f6f9;
    goto L_0093f6f3;
L_0093f6f3:; /* --- block --- */
    /* 0093f6f3  mov eax, dword ptr [ebp - 4] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffffcu));
    /* 0093f6f6  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f6f9  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f6fb  je 0x93f722 */
    if(CC_E) goto L_0093f722;
    goto L_0093f6fd;
L_0093f6f9:; /* --- block --- */
    /* 0093f6f9  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f6fb  je 0x93f722 */
    if(CC_E) goto L_0093f722;
    goto L_0093f6fd;
L_0093f6fd:; /* --- block --- */
    /* 0093f6fd  test ecx, 0x200 */
    { uint32_t _r=c->ecx & 0x200u; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0093f703  je 0x93f719 */
    if(CC_E) goto L_0093f719;
    goto L_0093f705;
L_0093f705:; /* --- block --- */
    /* 0093f705  push dword ptr [ebp - 0x10] */
    PUSH32(MR32(c->ebp+0xfffffff0u));
    /* 0093f708  mov edx, dword ptr [ebp - 8] */
    c->edx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f70b  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 0093f70e  call 0x942247 */
    PUSH32(0x93f713u); sub_00942247(c);
    /* 0093f713  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f716  mov eax, dword ptr [ebp - 0x10] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff0u));
    /* 0093f719  sub dword ptr [ebp - 4], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f71c  add dword ptr [ebp - 8], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f71f  sub dword ptr [esi + 0x38], eax */
    { uint32_t _a=MR32(c->esi+0x38u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->esi+0x38u) = (_r); }
    /* 0093f722  cmp dword ptr [esi + 0x38], 0 */
    { uint32_t _a=MR32(c->esi+0x38u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0093f726  jne 0x940307 */
    if(CC_NE) goto L_00940307;
    goto L_0093f72c;
L_0093f719:; /* --- block --- */
    /* 0093f719  sub dword ptr [ebp - 4], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f71c  add dword ptr [ebp - 8], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f71f  sub dword ptr [esi + 0x38], eax */
    { uint32_t _a=MR32(c->esi+0x38u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->esi+0x38u) = (_r); }
    /* 0093f722  cmp dword ptr [esi + 0x38], 0 */
    { uint32_t _a=MR32(c->esi+0x38u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0093f726  jne 0x940307 */
    if(CC_NE) goto L_00940307;
    goto L_0093f72c;
L_0093f722:; /* --- block --- */
    /* 0093f722  cmp dword ptr [esi + 0x38], 0 */
    { uint32_t _a=MR32(c->esi+0x38u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0093f726  jne 0x940307 */
    if(CC_NE) goto L_00940307;
    goto L_0093f72c;
L_0093f72c:; /* --- block --- */
    /* 0093f72c  mov dword ptr [esi], 6 */
    MR32(c->esi) = (0x6u);
    /* 0093f732  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0093f735  test ecx, 0x800 */
    { uint32_t _r=c->ecx & 0x800u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f73b  je 0x93f78c */
    if(CC_E) goto L_0093f78c;
    goto L_0093f73d;
L_0093f732:; /* --- block --- */
    /* 0093f732  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0093f735  test ecx, 0x800 */
    { uint32_t _r=c->ecx & 0x800u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f73b  je 0x93f78c */
    if(CC_E) goto L_0093f78c;
    goto L_0093f73d;
L_0093f73d:; /* --- block --- */
    /* 0093f73d  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f741  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f747;
L_0093f747:; /* --- block --- */
    /* 0093f747  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093f749  mov edx, dword ptr [ebp - 8] */
    c->edx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f74c  movzx edx, byte ptr [eax + edx] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->eax+c->edx)));
    /* 0093f750  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x04u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093f751  mov dword ptr [ebp - 0x24], edx */
    MR32(c->ebp+0xffffffdcu) = (c->edx);
    /* 0093f754  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f757  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f759  je 0x93f760 */
    if(CC_E) goto L_0093f760;
    goto L_0093f75b;
L_0093f749:; /* --- block --- */
    /* 0093f749  mov edx, dword ptr [ebp - 8] */
    c->edx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f74c  movzx edx, byte ptr [eax + edx] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->eax+c->edx)));
    /* 0093f750  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x04u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093f751  mov dword ptr [ebp - 0x24], edx */
    MR32(c->ebp+0xffffffdcu) = (c->edx);
    /* 0093f754  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f757  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f759  je 0x93f760 */
    if(CC_E) goto L_0093f760;
    goto L_0093f75b;
L_0093f75b:; /* --- block --- */
    /* 0093f75b  cmp eax, dword ptr [ebp - 4] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xfffffffcu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093f75e  jb 0x93f749 */
    if(CC_B) goto L_0093f749;
    goto L_0093f760;
L_0093f760:; /* --- block --- */
    /* 0093f760  test ecx, 0x2000 */
    { uint32_t _r=c->ecx & 0x2000u; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0093f766  je 0x93f77c */
    if(CC_E) goto L_0093f77c;
    goto L_0093f768;
L_0093f768:; /* --- block --- */
    /* 0093f768  push dword ptr [ebp - 0x10] */
    PUSH32(MR32(c->ebp+0xfffffff0u));
    /* 0093f76b  mov edx, dword ptr [ebp - 8] */
    c->edx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f76e  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 0093f771  call 0x942247 */
    PUSH32(0x93f776u); sub_00942247(c);
    /* 0093f776  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f779  mov eax, dword ptr [ebp - 0x10] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff0u));
    /* 0093f77c  sub dword ptr [ebp - 4], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f77f  add dword ptr [ebp - 8], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f782  cmp dword ptr [ebp - 0x24], 0 */
    { uint32_t _a=MR32(c->ebp+0xffffffdcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0093f786  jne 0x940307 */
    if(CC_NE) goto L_00940307;
    goto L_0093f78c;
L_0093f77c:; /* --- block --- */
    /* 0093f77c  sub dword ptr [ebp - 4], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f77f  add dword ptr [ebp - 8], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f782  cmp dword ptr [ebp - 0x24], 0 */
    { uint32_t _a=MR32(c->ebp+0xffffffdcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0093f786  jne 0x940307 */
    if(CC_NE) goto L_00940307;
    goto L_0093f78c;
L_0093f78c:; /* --- block --- */
    /* 0093f78c  mov dword ptr [esi], 7 */
    MR32(c->esi) = (0x7u);
    /* 0093f792  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0093f795  test ecx, 0x1000 */
    { uint32_t _r=c->ecx & 0x1000u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f79b  je 0x93f7ec */
    if(CC_E) goto L_0093f7ec;
    goto L_0093f79d;
L_0093f792:; /* --- block --- */
    /* 0093f792  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0093f795  test ecx, 0x1000 */
    { uint32_t _r=c->ecx & 0x1000u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f79b  je 0x93f7ec */
    if(CC_E) goto L_0093f7ec;
    goto L_0093f79d;
L_0093f79d:; /* --- block --- */
    /* 0093f79d  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f7a1  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f7a7;
L_0093f7a7:; /* --- block --- */
    /* 0093f7a7  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093f7a9  mov edx, dword ptr [ebp - 8] */
    c->edx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f7ac  movzx edx, byte ptr [eax + edx] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->eax+c->edx)));
    /* 0093f7b0  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x04u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093f7b1  mov dword ptr [ebp - 0x24], edx */
    MR32(c->ebp+0xffffffdcu) = (c->edx);
    /* 0093f7b4  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f7b7  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f7b9  je 0x93f7c0 */
    if(CC_E) goto L_0093f7c0;
    goto L_0093f7bb;
L_0093f7a9:; /* --- block --- */
    /* 0093f7a9  mov edx, dword ptr [ebp - 8] */
    c->edx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f7ac  movzx edx, byte ptr [eax + edx] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->eax+c->edx)));
    /* 0093f7b0  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x04u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093f7b1  mov dword ptr [ebp - 0x24], edx */
    MR32(c->ebp+0xffffffdcu) = (c->edx);
    /* 0093f7b4  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f7b7  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f7b9  je 0x93f7c0 */
    if(CC_E) goto L_0093f7c0;
    goto L_0093f7bb;
L_0093f7bb:; /* --- block --- */
    /* 0093f7bb  cmp eax, dword ptr [ebp - 4] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xfffffffcu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093f7be  jb 0x93f7a9 */
    if(CC_B) goto L_0093f7a9;
    goto L_0093f7c0;
L_0093f7c0:; /* --- block --- */
    /* 0093f7c0  test ecx, 0x2000 */
    { uint32_t _r=c->ecx & 0x2000u; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0093f7c6  je 0x93f7dc */
    if(CC_E) goto L_0093f7dc;
    goto L_0093f7c8;
L_0093f7c8:; /* --- block --- */
    /* 0093f7c8  push dword ptr [ebp - 0x10] */
    PUSH32(MR32(c->ebp+0xfffffff0u));
    /* 0093f7cb  mov edx, dword ptr [ebp - 8] */
    c->edx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f7ce  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 0093f7d1  call 0x942247 */
    PUSH32(0x93f7d6u); sub_00942247(c);
    /* 0093f7d6  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f7d9  mov eax, dword ptr [ebp - 0x10] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff0u));
    /* 0093f7dc  sub dword ptr [ebp - 4], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f7df  add dword ptr [ebp - 8], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f7e2  cmp dword ptr [ebp - 0x24], 0 */
    { uint32_t _a=MR32(c->ebp+0xffffffdcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0093f7e6  jne 0x940307 */
    if(CC_NE) goto L_00940307;
    goto L_0093f7ec;
L_0093f7dc:; /* --- block --- */
    /* 0093f7dc  sub dword ptr [ebp - 4], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f7df  add dword ptr [ebp - 8], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f7e2  cmp dword ptr [ebp - 0x24], 0 */
    { uint32_t _a=MR32(c->ebp+0xffffffdcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0093f7e6  jne 0x940307 */
    if(CC_NE) goto L_00940307;
    goto L_0093f7ec;
L_0093f7ec:; /* --- block --- */
    /* 0093f7ec  mov dword ptr [esi], 8 */
    MR32(c->esi) = (0x8u);
    /* 0093f7f2  test dword ptr [esi + 0x10], 0x200 */
    { uint32_t _r=MR32(c->esi+0x10u) & 0x200u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f7f9  je 0x93f83c */
    if(CC_E) goto L_0093f83c;
    goto L_0093f7fb;
L_0093f7f2:; /* --- block --- */
    /* 0093f7f2  test dword ptr [esi + 0x10], 0x200 */
    { uint32_t _r=MR32(c->esi+0x10u) & 0x200u; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 0093f7f9  je 0x93f83c */
    if(CC_E) goto L_0093f83c;
    goto L_0093f7fb;
L_0093f7fb:; /* --- block --- */
    /* 0093f7fb  jmp 0x93f81c */
    goto L_0093f81c;
L_0093f7fd:; /* --- block --- */
    /* 0093f7fd  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f801  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f807;
L_0093f807:; /* --- block --- */
    /* 0093f807  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f80a  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093f80d  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f810  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f812  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f814  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f816  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f819  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f81c  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f81f  jb 0x93f7fd */
    if(CC_B) goto L_0093f7fd;
    goto L_0093f821;
L_0093f81c:; /* --- block --- */
    /* 0093f81c  cmp edi, 0x10 */
    { uint32_t _a=c->edi,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f81f  jb 0x93f7fd */
    if(CC_B) goto L_0093f7fd;
    goto L_0093f821;
L_0093f821:; /* --- block --- */
    /* 0093f821  movzx eax, word ptr [esi + 0x14] */
    c->eax = (uint32_t)((uint32_t)(MR16(c->esi+0x14u)));
    /* 0093f825  cmp ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0093f827  je 0x93f838 */
    if(CC_E) goto L_0093f838;
    goto L_0093f829;
L_0093f829:; /* --- block --- */
    /* 0093f829  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f82c  mov dword ptr [eax + 0x18], 0x1138330 */
    MR32(c->eax+0x18u) = (0x1138330u);
    /* 0093f833  jmp 0x9402b0 */
    goto L_009402b0;
L_0093f838:; /* --- block --- */
    /* 0093f838  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x04u); c->ebx = (uint32_t)(_r); }
    /* 0093f83a  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x04u); c->edi = (uint32_t)(_r); }
    /* 0093f83c  push 0 */
    PUSH32(0x0u);
    /* 0093f83e  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x04u); c->edx = (uint32_t)(_r); }
    /* 0093f840  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0093f842  call 0x942247 */
    PUSH32(0x93f847u); sub_00942247(c);
    /* 0093f847  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f84a  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f84d  mov dword ptr [ecx + 0x30], eax */
    MR32(c->ecx+0x30u) = (c->eax);
    /* 0093f850  jmp 0x93ff23 */
    goto L_0093ff23;
L_0093f83c:; /* --- block --- */
    /* 0093f83c  push 0 */
    PUSH32(0x0u);
    /* 0093f83e  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x04u); c->edx = (uint32_t)(_r); }
    /* 0093f840  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0093f842  call 0x942247 */
    PUSH32(0x93f847u); sub_00942247(c);
    /* 0093f847  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f84a  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f84d  mov dword ptr [ecx + 0x30], eax */
    MR32(c->ecx+0x30u) = (c->eax);
    /* 0093f850  jmp 0x93ff23 */
    goto L_0093ff23;
L_0093f855:; /* --- block --- */
    /* 0093f855  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f859  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f85f;
L_0093f85f:; /* --- block --- */
    /* 0093f85f  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f862  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093f865  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f868  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f86a  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f86c  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f86e  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f871  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f874  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f877  jb 0x93f855 */
    if(CC_B) goto L_0093f855;
    goto L_0093f879;
L_0093f874:; /* --- block --- */
    /* 0093f874  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f877  jb 0x93f855 */
    if(CC_B) goto L_0093f855;
    goto L_0093f879;
L_0093f879:; /* --- block --- */
    /* 0093f879  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0093f87b  mov eax, 0xff00 */
    c->eax = (uint32_t)(0xff00u);
    /* 0093f880  and ecx, eax */
    { uint32_t _r=(c->ecx) & (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093f882  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 0093f884  shl edx, 0x10 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093f887  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093f889  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 0093f88b  shr edx, 8 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093f88e  shl ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093f891  and edx, eax */
    { uint32_t _r=(c->edx) & (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093f893  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093f895  shr ebx, 0x18 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f898  lea eax, [ecx + ebx] */
    c->eax = (uint32_t)((c->ecx+c->ebx));
    /* 0093f89b  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f89e  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f8a1  mov dword ptr [ecx + 0x30], eax */
    MR32(c->ecx+0x30u) = (c->eax);
    /* 0093f8a4  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f8a6  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f8a8  mov dword ptr [esi], 0xa */
    MR32(c->esi) = (0xau);
    /* 0093f8ae  cmp dword ptr [esi + 0xc], 0 */
    { uint32_t _a=MR32(c->esi+0xcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f8b2  je 0x9402c6 */
    if(CC_E) goto L_009402c6;
    goto L_0093f8b8;
L_0093f8ae:; /* --- block --- */
    /* 0093f8ae  cmp dword ptr [esi + 0xc], 0 */
    { uint32_t _a=MR32(c->esi+0xcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f8b2  je 0x9402c6 */
    if(CC_E) goto L_009402c6;
    goto L_0093f8b8;
L_0093f8b8:; /* --- block --- */
    /* 0093f8b8  push 0 */
    PUSH32(0x0u);
    /* 0093f8ba  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x04u); c->edx = (uint32_t)(_r); }
    /* 0093f8bc  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0093f8be  call 0x942b5b */
    PUSH32(0x93f8c3u); sub_00942b5b(c);
    /* 0093f8c3  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f8c6  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0093f8c9  mov dword ptr [ecx + 0x30], eax */
    MR32(c->ecx+0x30u) = (c->eax);
    /* 0093f8cc  mov dword ptr [esi], 0xb */
    MR32(c->esi) = (0xbu);
    /* 0093f8d2  cmp dword ptr [ebp - 0x34], 5 */
    { uint32_t _a=MR32(c->ebp+0xffffffccu),_b=0x5u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f8d6  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f8dc;
L_0093f8d2:; /* --- block --- */
    /* 0093f8d2  cmp dword ptr [ebp - 0x34], 5 */
    { uint32_t _a=MR32(c->ebp+0xffffffccu),_b=0x5u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f8d6  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f8dc;
L_0093f8dc:; /* --- block --- */
    /* 0093f8dc  cmp dword ptr [esi + 4], 0 */
    { uint32_t _a=MR32(c->esi+0x4u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f8e0  je 0x93f915 */
    if(CC_E) goto L_0093f915;
    goto L_0093f8e2;
L_0093f8e2:; /* --- block --- */
    /* 0093f8e2  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f8e4  and ecx, 7 */
    { uint32_t _r=(c->ecx) & (0x7u); FLAGS_LOG_M(_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093f8e7  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f8e9  sub edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f8eb  mov dword ptr [esi], 0x18 */
    MR32(c->esi) = (0x18u);
    /* 0093f8f1  jmp 0x9402b6 */
    goto L_009402b6;
L_0093f8f6:; /* --- block --- */
    /* 0093f8f6  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f8fa  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f900;
L_0093f900:; /* --- block --- */
    /* 0093f900  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f903  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093f906  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f909  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f90b  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f90d  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f90f  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f912  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f915  cmp edi, 3 */
    { uint32_t _a=c->edi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f918  jb 0x93f8f6 */
    if(CC_B) goto L_0093f8f6;
    goto L_0093f91a;
L_0093f915:; /* --- block --- */
    /* 0093f915  cmp edi, 3 */
    { uint32_t _a=c->edi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f918  jb 0x93f8f6 */
    if(CC_B) goto L_0093f8f6;
    goto L_0093f91a;
L_0093f91a:; /* --- block --- */
    /* 0093f91a  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093f91c  and eax, 1 */
    { uint32_t _r=(c->eax) & (0x1u); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093f91f  shr ebx, 1 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x1u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f921  mov dword ptr [esi + 4], eax */
    MR32(c->esi+0x4u) = (c->eax);
    /* 0093f924  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093f926  and eax, 3 */
    { uint32_t _r=(c->eax) & (0x3u); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093f929  dec edi */
    { uint32_t _a=c->edi,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edi = (uint32_t)(_r); }
    /* 0093f92a  sub eax, 0 */
    { uint32_t _a=c->eax,_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); c->eax = (uint32_t)(_r); }
    /* 0093f92d  je 0x93f961 */
    if(CC_E) goto L_0093f961;
    goto L_0093f92f;
L_0093f92f:; /* --- block --- */
    /* 0093f92f  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093f930  je 0x93f952 */
    if(CC_E) goto L_0093f952;
    goto L_0093f932;
L_0093f932:; /* --- block --- */
    /* 0093f932  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x08u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093f933  je 0x93f94a */
    if(CC_E) goto L_0093f94a;
    goto L_0093f935;
L_0093f935:; /* --- block --- */
    /* 0093f935  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x08u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093f936  jne 0x93f967 */
    if(CC_NE) goto L_0093f967;
    goto L_0093f938;
L_0093f938:; /* --- block --- */
    /* 0093f938  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f93b  mov dword ptr [eax + 0x18], 0x1138344 */
    MR32(c->eax+0x18u) = (0x1138344u);
    /* 0093f942  mov dword ptr [esi], 0x1b */
    MR32(c->esi) = (0x1bu);
    /* 0093f948  jmp 0x93f967 */
    goto L_0093f967;
L_0093f94a:; /* --- block --- */
    /* 0093f94a  mov dword ptr [esi], 0xf */
    MR32(c->esi) = (0xfu);
    /* 0093f950  jmp 0x93f967 */
    goto L_0093f967;
L_0093f952:; /* --- block --- */
    /* 0093f952  mov eax, esi */
    c->eax = (uint32_t)(c->esi);
    /* 0093f954  call 0x93f2de */
    PUSH32(0x93f959u); sub_0093f2de(c);
    /* 0093f959  mov dword ptr [esi], 0x12 */
    MR32(c->esi) = (0x12u);
    /* 0093f95f  jmp 0x93f967 */
    goto L_0093f967;
L_0093f961:; /* --- block --- */
    /* 0093f961  mov dword ptr [esi], 0xd */
    MR32(c->esi) = (0xdu);
    /* 0093f967  shr ebx, 2 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x2u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f96a  dec edi */
    { uint32_t _a=c->edi,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edi = (uint32_t)(_r); }
    /* 0093f96b  dec edi */
    { uint32_t _a=c->edi,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edi = (uint32_t)(_r); }
    /* 0093f96c  jmp 0x9402b6 */
    goto L_009402b6;
L_0093f967:; /* --- block --- */
    /* 0093f967  shr ebx, 2 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x2u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f96a  dec edi */
    { uint32_t _a=c->edi,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edi = (uint32_t)(_r); }
    /* 0093f96b  dec edi */
    { uint32_t _a=c->edi,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edi = (uint32_t)(_r); }
    /* 0093f96c  jmp 0x9402b6 */
    goto L_009402b6;
L_0093f971:; /* --- block --- */
    /* 0093f971  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f973  and ecx, 7 */
    { uint32_t _r=(c->ecx) & (0x7u); FLAGS_LOG_M(_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093f976  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093f978  sub edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f97a  jmp 0x93f99b */
    goto L_0093f99b;
L_0093f97c:; /* --- block --- */
    /* 0093f97c  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f980  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f986;
L_0093f986:; /* --- block --- */
    /* 0093f986  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093f989  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093f98c  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093f98f  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093f991  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093f993  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f995  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093f998  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f99b  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f99e  jb 0x93f97c */
    if(CC_B) goto L_0093f97c;
    goto L_0093f9a0;
L_0093f99b:; /* --- block --- */
    /* 0093f99b  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093f99e  jb 0x93f97c */
    if(CC_B) goto L_0093f97c;
    goto L_0093f9a0;
L_0093f9a0:; /* --- block --- */
    /* 0093f9a0  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0093f9a2  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093f9a4  not ecx */
    c->ecx = (uint32_t)(~(c->ecx));
    /* 0093f9a6  and eax, 0xffff */
    { uint32_t _r=(c->eax) & (0xffffu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093f9ab  shr ecx, 0x10 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093f9ae  cmp eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093f9b0  je 0x93f9c1 */
    if(CC_E) goto L_0093f9c1;
    goto L_0093f9b2;
L_0093f9b2:; /* --- block --- */
    /* 0093f9b2  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093f9b5  mov dword ptr [eax + 0x18], 0x1138358 */
    MR32(c->eax+0x18u) = (0x1138358u);
    /* 0093f9bc  jmp 0x9402b0 */
    goto L_009402b0;
L_0093f9c1:; /* --- block --- */
    /* 0093f9c1  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093f9c3  mov dword ptr [esi + 0x38], eax */
    MR32(c->esi+0x38u) = (c->eax);
    /* 0093f9c6  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093f9c8  mov dword ptr [esi], 0xe */
    MR32(c->esi) = (0xeu);
    /* 0093f9ce  mov eax, dword ptr [esi + 0x38] */
    c->eax = (uint32_t)(MR32(c->esi+0x38u));
    /* 0093f9d1  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f9d4  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093f9d6  je 0x93ff23 */
    if(CC_E) goto L_0093ff23;
    goto L_0093f9dc;
L_0093f9ce:; /* --- block --- */
    /* 0093f9ce  mov eax, dword ptr [esi + 0x38] */
    c->eax = (uint32_t)(MR32(c->esi+0x38u));
    /* 0093f9d1  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f9d4  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093f9d6  je 0x93ff23 */
    if(CC_E) goto L_0093ff23;
    goto L_0093f9dc;
L_0093f9dc:; /* --- block --- */
    /* 0093f9dc  mov eax, dword ptr [ebp - 4] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffffcu));
    /* 0093f9df  cmp dword ptr [ebp - 0x10], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093f9e2  jbe 0x93f9e7 */
    if(CC_BE) goto L_0093f9e7;
    goto L_0093f9e4;
L_0093f9e4:; /* --- block --- */
    /* 0093f9e4  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f9e7  mov eax, dword ptr [ebp - 0x14] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 0093f9ea  cmp dword ptr [ebp - 0x10], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093f9ed  jbe 0x93f9f2 */
    if(CC_BE) goto L_0093f9f2;
    goto L_0093f9ef;
L_0093f9e7:; /* --- block --- */
    /* 0093f9e7  mov eax, dword ptr [ebp - 0x14] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 0093f9ea  cmp dword ptr [ebp - 0x10], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093f9ed  jbe 0x93f9f2 */
    if(CC_BE) goto L_0093f9f2;
    goto L_0093f9ef;
L_0093f9ef:; /* --- block --- */
    /* 0093f9ef  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093f9f2  cmp dword ptr [ebp - 0x10], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f9f6  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f9fc;
L_0093f9f2:; /* --- block --- */
    /* 0093f9f2  cmp dword ptr [ebp - 0x10], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093f9f6  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093f9fc;
L_0093f9fc:; /* --- block --- */
    /* 0093f9fc  push dword ptr [ebp - 0x10] */
    PUSH32(MR32(c->ebp+0xfffffff0u));
    /* 0093f9ff  push dword ptr [ebp - 8] */
    PUSH32(MR32(c->ebp+0xfffffff8u));
    /* 0093fa02  push dword ptr [ebp - 0x1c] */
    PUSH32(MR32(c->ebp+0xffffffe4u));
    /* 0093fa05  call 0x8ae82a */
    PUSH32(0x93fa0au); sub_008ae82a(c);
    /* 0093fa0a  mov eax, dword ptr [ebp - 0x10] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff0u));
    /* 0093fa0d  sub dword ptr [ebp - 4], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093fa10  add dword ptr [ebp - 8], eax */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fa13  sub dword ptr [ebp - 0x14], eax */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xffffffecu) = (_r); }
    /* 0093fa16  add dword ptr [ebp - 0x1c], eax */
    { uint32_t _a=MR32(c->ebp+0xffffffe4u),_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xffffffe4u) = (_r); }
    /* 0093fa19  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->esp = (uint32_t)(_r); }
    /* 0093fa1c  sub dword ptr [esi + 0x38], eax */
    { uint32_t _a=MR32(c->esi+0x38u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->esi+0x38u) = (_r); }
    /* 0093fa1f  jmp 0x9402b6 */
    goto L_009402b6;
L_0093fa24:; /* --- block --- */
    /* 0093fa24  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fa28  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093fa2e;
L_0093fa2e:; /* --- block --- */
    /* 0093fa2e  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093fa31  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093fa34  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093fa37  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093fa39  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fa3b  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093fa3d  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fa40  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fa43  cmp edi, 0xe */
    { uint32_t _a=c->edi,_b=0xeu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fa46  jb 0x93fa24 */
    if(CC_B) goto L_0093fa24;
    goto L_0093fa48;
L_0093fa43:; /* --- block --- */
    /* 0093fa43  cmp edi, 0xe */
    { uint32_t _a=c->edi,_b=0xeu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fa46  jb 0x93fa24 */
    if(CC_B) goto L_0093fa24;
    goto L_0093fa48;
L_0093fa48:; /* --- block --- */
    /* 0093fa48  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093fa4a  and eax, 0x1f */
    { uint32_t _r=(c->eax) & (0x1fu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fa4d  add eax, 0x101 */
    { uint32_t _a=c->eax,_b=0x101u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fa52  mov dword ptr [esi + 0x58], eax */
    MR32(c->esi+0x58u) = (c->eax);
    /* 0093fa55  shr ebx, 5 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x5u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fa58  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093fa5a  and eax, 0x1f */
    { uint32_t _r=(c->eax) & (0x1fu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fa5d  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fa5e  shr ebx, 5 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x5u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fa61  mov dword ptr [esi + 0x5c], eax */
    MR32(c->esi+0x5cu) = (c->eax);
    /* 0093fa64  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093fa66  and eax, 0xf */
    { uint32_t _r=(c->eax) & (0xfu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fa69  add eax, 4 */
    { uint32_t _a=c->eax,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fa6c  shr ebx, 4 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x4u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fa6f  sub edi, 0xe */
    { uint32_t _a=c->edi,_b=0xeu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fa72  cmp dword ptr [esi + 0x58], 0x11e */
    { uint32_t _a=MR32(c->esi+0x58u),_b=0x11eu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fa79  mov dword ptr [esi + 0x54], eax */
    MR32(c->esi+0x54u) = (c->eax);
    /* 0093fa7c  ja 0x93fa90 */
    if(CC_A) goto L_0093fa90;
    goto L_0093fa7e;
L_0093fa7e:; /* --- block --- */
    /* 0093fa7e  cmp dword ptr [esi + 0x5c], 0x1e */
    { uint32_t _a=MR32(c->esi+0x5cu),_b=0x1eu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fa82  ja 0x93fa90 */
    if(CC_A) goto L_0093fa90;
    goto L_0093fa84;
L_0093fa84:; /* --- block --- */
    /* 0093fa84  and dword ptr [esi + 0x60], 0 */
    { uint32_t _r=(MR32(c->esi+0x60u)) & (0x0u); FLAGS_LOG_M(_r,32,0x00u); MR32(c->esi+0x60u) = (_r); }
    /* 0093fa88  mov dword ptr [esi], 0x10 */
    MR32(c->esi) = (0x10u);
    /* 0093fa8e  jmp 0x93fae1 */
    goto L_0093fae1;
L_0093fa90:; /* --- block --- */
    /* 0093fa90  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093fa93  mov dword ptr [eax + 0x18], 0x1138378 */
    MR32(c->eax+0x18u) = (0x1138378u);
    /* 0093fa9a  jmp 0x9402b0 */
    goto L_009402b0;
L_0093fa9f:; /* --- block --- */
    /* 0093fa9f  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093faa3  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093faa9;
L_0093faa9:; /* --- block --- */
    /* 0093faa9  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093faac  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093faaf  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093fab2  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093fab4  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fab6  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093fab8  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fabb  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fabe  cmp edi, 3 */
    { uint32_t _a=c->edi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fac1  jb 0x93fa9f */
    if(CC_B) goto L_0093fa9f;
    goto L_0093fac3;
L_0093fabe:; /* --- block --- */
    /* 0093fabe  cmp edi, 3 */
    { uint32_t _a=c->edi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fac1  jb 0x93fa9f */
    if(CC_B) goto L_0093fa9f;
    goto L_0093fac3;
L_0093fac3:; /* --- block --- */
    /* 0093fac3  mov ecx, dword ptr [esi + 0x60] */
    c->ecx = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093fac6  movzx ecx, word ptr [ecx*2 + 0xea28e8] */
    c->ecx = (uint32_t)((uint32_t)(MR16(c->ecx*2+0xea28e8u)));
    /* 0093face  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093fad0  and eax, 7 */
    { uint32_t _r=(c->eax) & (0x7u); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fad3  mov word ptr [esi + ecx*2 + 0x68], ax */
    MR16(c->esi+c->ecx*2+0x68u) = ((uint16_t)c->eax);
    /* 0093fad8  inc dword ptr [esi + 0x60] */
    { uint32_t _a=MR32(c->esi+0x60u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi+0x60u) = (_r); }
    /* 0093fadb  shr ebx, 3 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x3u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fade  sub edi, 3 */
    { uint32_t _a=c->edi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fae1  mov eax, dword ptr [esi + 0x60] */
    c->eax = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093fae4  cmp eax, dword ptr [esi + 0x54] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x54u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fae7  jb 0x93fabe */
    if(CC_B) goto L_0093fabe;
    goto L_0093fae9;
L_0093fae1:; /* --- block --- */
    /* 0093fae1  mov eax, dword ptr [esi + 0x60] */
    c->eax = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093fae4  cmp eax, dword ptr [esi + 0x54] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x54u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fae7  jb 0x93fabe */
    if(CC_B) goto L_0093fabe;
    goto L_0093fae9;
L_0093fae9:; /* --- block --- */
    /* 0093fae9  jmp 0x93fb00 */
    goto L_0093fb00;
L_0093faeb:; /* --- block --- */
    /* 0093faeb  mov eax, dword ptr [esi + 0x60] */
    c->eax = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093faee  movzx eax, word ptr [eax*2 + 0xea28e8] */
    c->eax = (uint32_t)((uint32_t)(MR16(c->eax*2+0xea28e8u)));
    /* 0093faf6  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093faf8  mov word ptr [esi + eax*2 + 0x68], cx */
    MR16(c->esi+c->eax*2+0x68u) = ((uint16_t)c->ecx);
    /* 0093fafd  inc dword ptr [esi + 0x60] */
    { uint32_t _a=MR32(c->esi+0x60u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi+0x60u) = (_r); }
    /* 0093fb00  cmp dword ptr [esi + 0x60], 0x13 */
    { uint32_t _a=MR32(c->esi+0x60u),_b=0x13u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093fb04  jb 0x93faeb */
    if(CC_B) goto L_0093faeb;
    goto L_0093fb06;
L_0093fb00:; /* --- block --- */
    /* 0093fb00  cmp dword ptr [esi + 0x60], 0x13 */
    { uint32_t _a=MR32(c->esi+0x60u),_b=0x13u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x05u); }
    /* 0093fb04  jb 0x93faeb */
    if(CC_B) goto L_0093faeb;
    goto L_0093fb06;
L_0093fb06:; /* --- block --- */
    /* 0093fb06  lea eax, [esi + 0x528] */
    c->eax = (uint32_t)((c->esi+0x528u));
    /* 0093fb0c  lea ecx, [esi + 0x64] */
    c->ecx = (uint32_t)((c->esi+0x64u));
    /* 0093fb0f  mov dword ptr [ecx], eax */
    MR32(c->ecx) = (c->eax);
    /* 0093fb11  lea edx, [esi + 0x2e8] */
    c->edx = (uint32_t)((c->esi+0x2e8u));
    /* 0093fb17  push edx */
    PUSH32(c->edx);
    /* 0093fb18  mov dword ptr [esi + 0x44], eax */
    MR32(c->esi+0x44u) = (c->eax);
    /* 0093fb1b  lea eax, [esi + 0x4c] */
    c->eax = (uint32_t)((c->esi+0x4cu));
    /* 0093fb1e  push eax */
    PUSH32(c->eax);
    /* 0093fb1f  push ecx */
    PUSH32(c->ecx);
    /* 0093fb20  push 0x13 */
    PUSH32(0x13u);
    /* 0093fb22  lea edx, [esi + 0x68] */
    c->edx = (uint32_t)((c->esi+0x68u));
    /* 0093fb25  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0093fb27  mov dword ptr [eax], 7 */
    MR32(c->eax) = (0x7u);
    /* 0093fb2d  call 0x942767 */
    PUSH32(0x93fb32u); sub_00942767(c);
    /* 0093fb32  mov dword ptr [ebp - 0x28], eax */
    MR32(c->ebp+0xffffffd8u) = (c->eax);
    /* 0093fb35  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093fb37  je 0x93fb48 */
    if(CC_E) goto L_0093fb48;
    goto L_0093fb39;
L_0093fb39:; /* --- block --- */
    /* 0093fb39  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093fb3c  mov dword ptr [eax + 0x18], 0x113839c */
    MR32(c->eax+0x18u) = (0x113839cu);
    /* 0093fb43  jmp 0x9402b0 */
    goto L_009402b0;
L_0093fb48:; /* --- block --- */
    /* 0093fb48  and dword ptr [esi + 0x60], 0 */
    { uint32_t _r=(MR32(c->esi+0x60u)) & (0x0u); FLAGS_LOG_M(_r,32,0x00u); MR32(c->esi+0x60u) = (_r); }
    /* 0093fb4c  mov dword ptr [esi], 0x11 */
    MR32(c->esi) = (0x11u);
    /* 0093fb52  jmp 0x93fd4e */
    goto L_0093fd4e;
L_0093fb57:; /* --- block --- */
    /* 0093fb57  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fb5b  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093fb61;
L_0093fb61:; /* --- block --- */
    /* 0093fb61  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093fb64  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093fb67  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093fb6a  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093fb6c  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fb6e  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093fb70  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fb73  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fb76  mov ecx, dword ptr [esi + 0x4c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x4cu));
    /* 0093fb79  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fb7b  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fb7c  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fb7e  mov ecx, dword ptr [esi + 0x44] */
    c->ecx = (uint32_t)(MR32(c->esi+0x44u));
    /* 0093fb81  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fb82  and eax, ebx */
    { uint32_t _r=(c->eax) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fb84  mov eax, dword ptr [ecx + eax*4] */
    c->eax = (uint32_t)(MR32(c->ecx+c->eax*4));
    /* 0093fb87  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fb89  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093fb8c  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093fb8f  mov dword ptr [ebp - 0x24], eax */
    MR32(c->ebp+0xffffffdcu) = (c->eax);
    /* 0093fb92  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fb94  ja 0x93fb57 */
    if(CC_A) goto L_0093fb57;
    goto L_0093fb96;
L_0093fb76:; /* --- block --- */
    /* 0093fb76  mov ecx, dword ptr [esi + 0x4c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x4cu));
    /* 0093fb79  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fb7b  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fb7c  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fb7e  mov ecx, dword ptr [esi + 0x44] */
    c->ecx = (uint32_t)(MR32(c->esi+0x44u));
    /* 0093fb81  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fb82  and eax, ebx */
    { uint32_t _r=(c->eax) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fb84  mov eax, dword ptr [ecx + eax*4] */
    c->eax = (uint32_t)(MR32(c->ecx+c->eax*4));
    /* 0093fb87  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fb89  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093fb8c  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093fb8f  mov dword ptr [ebp - 0x24], eax */
    MR32(c->ebp+0xffffffdcu) = (c->eax);
    /* 0093fb92  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fb94  ja 0x93fb57 */
    if(CC_A) goto L_0093fb57;
    goto L_0093fb96;
L_0093fb96:; /* --- block --- */
    /* 0093fb96  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fb98  shr ecx, 0x10 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093fb9b  cmp cx, 0x10 */
    { uint32_t _a=(uint16_t)c->ecx,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,16,0x01u); }
    /* 0093fb9f  jae 0x93fbec */
    if(CC_AE) goto L_0093fbec;
    goto L_0093fba1;
L_0093fba1:; /* --- block --- */
    /* 0093fba1  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fba3  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093fba6  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093fba9  jmp 0x93fbcd */
    goto L_0093fbcd;
L_0093fbab:; /* --- block --- */
    /* 0093fbab  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fbaf  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093fbb5;
L_0093fbb5:; /* --- block --- */
    /* 0093fbb5  mov ecx, dword ptr [ebp - 8] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093fbb8  movzx edx, byte ptr [ecx] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ecx)));
    /* 0093fbbb  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093fbbe  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093fbc0  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093fbc2  movzx ecx, ah */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)(c->eax>>8)));
    /* 0093fbc5  add ebx, edx */
    { uint32_t _a=c->ebx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093fbc7  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fbca  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fbcd  cmp edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fbcf  jb 0x93fbab */
    if(CC_B) goto L_0093fbab;
    goto L_0093fbd1;
L_0093fbcd:; /* --- block --- */
    /* 0093fbcd  cmp edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fbcf  jb 0x93fbab */
    if(CC_B) goto L_0093fbab;
    goto L_0093fbd1;
L_0093fbd1:; /* --- block --- */
    /* 0093fbd1  movzx ecx, ah */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)(c->eax>>8)));
    /* 0093fbd4  mov eax, dword ptr [esi + 0x60] */
    c->eax = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093fbd7  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fbd9  sub edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fbdb  mov cx, word ptr [ebp - 0x22] */
    c->ecx = (c->ecx & 0xffff0000u) | (uint32_t)((MR16(c->ebp+0xffffffdeu))&0xffffu);
    /* 0093fbdf  mov word ptr [esi + eax*2 + 0x68], cx */
    MR16(c->esi+c->eax*2+0x68u) = ((uint16_t)c->ecx);
    /* 0093fbe4  inc dword ptr [esi + 0x60] */
    { uint32_t _a=MR32(c->esi+0x60u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi+0x60u) = (_r); }
    /* 0093fbe7  jmp 0x93fd4e */
    goto L_0093fd4e;
L_0093fbec:; /* --- block --- */
    /* 0093fbec  cmp word ptr [ebp - 0x22], 0x10 */
    { uint32_t _a=MR16(c->ebp+0xffffffdeu),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,16,0x08u); }
    /* 0093fbf1  jne 0x93fc49 */
    if(CC_NE) goto L_0093fc49;
    goto L_0093fbf3;
L_0093fbf3:; /* --- block --- */
    /* 0093fbf3  movzx eax, ah */
    c->eax = (uint32_t)((uint32_t)((uint8_t)(c->eax>>8)));
    /* 0093fbf6  jmp 0x93fc17 */
    goto L_0093fc17;
L_0093fbf8:; /* --- block --- */
    /* 0093fbf8  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fbfc  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093fc02;
L_0093fc02:; /* --- block --- */
    /* 0093fc02  mov ecx, dword ptr [ebp - 8] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093fc05  movzx edx, byte ptr [ecx] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ecx)));
    /* 0093fc08  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093fc0b  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093fc0d  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093fc0f  add ebx, edx */
    { uint32_t _a=c->ebx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093fc11  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fc14  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fc17  lea ecx, [eax + 2] */
    c->ecx = (uint32_t)((c->eax+0x2u));
    /* 0093fc1a  cmp edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fc1c  jb 0x93fbf8 */
    if(CC_B) goto L_0093fbf8;
    goto L_0093fc1e;
L_0093fc17:; /* --- block --- */
    /* 0093fc17  lea ecx, [eax + 2] */
    c->ecx = (uint32_t)((c->eax+0x2u));
    /* 0093fc1a  cmp edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fc1c  jb 0x93fbf8 */
    if(CC_B) goto L_0093fbf8;
    goto L_0093fc1e;
L_0093fc1e:; /* --- block --- */
    /* 0093fc1e  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fc20  sub edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fc22  mov eax, dword ptr [esi + 0x60] */
    c->eax = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093fc25  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fc27  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093fc29  je 0x93fd5f */
    if(CC_E) goto L_0093fd5f;
    goto L_0093fc2f;
L_0093fc2f:; /* --- block --- */
    /* 0093fc2f  movzx eax, word ptr [esi + eax*2 + 0x66] */
    c->eax = (uint32_t)((uint32_t)(MR16(c->esi+c->eax*2+0x66u)));
    /* 0093fc34  mov dword ptr [ebp - 0x24], eax */
    MR32(c->ebp+0xffffffdcu) = (c->eax);
    /* 0093fc37  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093fc39  and eax, 3 */
    { uint32_t _r=(c->eax) & (0x3u); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fc3c  add eax, 3 */
    { uint32_t _a=c->eax,_b=0x3u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fc3f  shr ebx, 2 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x2u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fc42  dec edi */
    { uint32_t _a=c->edi,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edi = (uint32_t)(_r); }
    /* 0093fc43  dec edi */
    { uint32_t _a=c->edi,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edi = (uint32_t)(_r); }
    /* 0093fc44  jmp 0x93fcce */
    goto L_0093fcce;
L_0093fc49:; /* --- block --- */
    /* 0093fc49  cmp word ptr [ebp - 0x22], 0x11 */
    { uint32_t _a=MR16(c->ebp+0xffffffdeu),_b=0x11u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,16,0x08u); }
    /* 0093fc4e  movzx edx, ah */
    c->edx = (uint32_t)((uint32_t)((uint8_t)(c->eax>>8)));
    /* 0093fc51  jne 0x93fcad */
    if(CC_NE) goto L_0093fcad;
    goto L_0093fc53;
L_0093fc53:; /* --- block --- */
    /* 0093fc53  jmp 0x93fc74 */
    goto L_0093fc74;
L_0093fc55:; /* --- block --- */
    /* 0093fc55  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fc59  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093fc5f;
L_0093fc5f:; /* --- block --- */
    /* 0093fc5f  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093fc62  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093fc65  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093fc68  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093fc6a  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fc6c  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093fc6e  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fc71  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fc74  lea eax, [edx + 3] */
    c->eax = (uint32_t)((c->edx+0x3u));
    /* 0093fc77  cmp edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fc79  jb 0x93fc55 */
    if(CC_B) goto L_0093fc55;
    goto L_0093fc7b;
L_0093fc74:; /* --- block --- */
    /* 0093fc74  lea eax, [edx + 3] */
    c->eax = (uint32_t)((c->edx+0x3u));
    /* 0093fc77  cmp edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fc79  jb 0x93fc55 */
    if(CC_B) goto L_0093fc55;
    goto L_0093fc7b;
L_0093fc7b:; /* --- block --- */
    /* 0093fc7b  mov ecx, edx */
    c->ecx = (uint32_t)(c->edx);
    /* 0093fc7d  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fc7f  push -3 */
    PUSH32(0xfffffffdu);
    /* 0093fc81  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093fc83  and eax, 7 */
    { uint32_t _r=(c->eax) & (0x7u); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fc86  add eax, 3 */
    { uint32_t _a=c->eax,_b=0x3u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fc89  shr ebx, 3 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x3u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fc8c  jmp 0x93fcc5 */
    goto L_0093fcc5;
L_0093fc8e:; /* --- block --- */
    /* 0093fc8e  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fc92  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093fc98;
L_0093fc98:; /* --- block --- */
    /* 0093fc98  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093fc9b  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093fc9e  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093fca1  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093fca3  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fca5  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093fca7  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fcaa  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fcad  lea eax, [edx + 7] */
    c->eax = (uint32_t)((c->edx+0x7u));
    /* 0093fcb0  cmp edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fcb2  jb 0x93fc8e */
    if(CC_B) goto L_0093fc8e;
    goto L_0093fcb4;
L_0093fcad:; /* --- block --- */
    /* 0093fcad  lea eax, [edx + 7] */
    c->eax = (uint32_t)((c->edx+0x7u));
    /* 0093fcb0  cmp edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fcb2  jb 0x93fc8e */
    if(CC_B) goto L_0093fc8e;
    goto L_0093fcb4;
L_0093fcb4:; /* --- block --- */
    /* 0093fcb4  mov ecx, edx */
    c->ecx = (uint32_t)(c->edx);
    /* 0093fcb6  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fcb8  push -7 */
    PUSH32(0xfffffff9u);
    /* 0093fcba  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0093fcbc  and eax, 0x7f */
    { uint32_t _r=(c->eax) & (0x7fu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fcbf  add eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fcc2  shr ebx, 7 */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=(0x7u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fcc5  and dword ptr [ebp - 0x24], 0 */
    { uint32_t _r=(MR32(c->ebp+0xffffffdcu)) & (0x0u); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ebp+0xffffffdcu) = (_r); }
    /* 0093fcc9  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0093fcca  sub ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093fccc  add edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fcce  mov edx, dword ptr [esi + 0x5c] */
    c->edx = (uint32_t)(MR32(c->esi+0x5cu));
    /* 0093fcd1  mov ecx, dword ptr [esi + 0x60] */
    c->ecx = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093fcd4  add edx, dword ptr [esi + 0x58] */
    { uint32_t _a=c->edx,_b=MR32(c->esi+0x58u),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093fcd7  add ecx, eax */
    { uint32_t _a=c->ecx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093fcd9  cmp ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fcdb  jbe 0x93fd4a */
    if(CC_BE) goto L_0093fd4a;
    goto L_0093fcdd;
L_0093fcc5:; /* --- block --- */
    /* 0093fcc5  and dword ptr [ebp - 0x24], 0 */
    { uint32_t _r=(MR32(c->ebp+0xffffffdcu)) & (0x0u); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ebp+0xffffffdcu) = (_r); }
    /* 0093fcc9  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0093fcca  sub ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093fccc  add edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fcce  mov edx, dword ptr [esi + 0x5c] */
    c->edx = (uint32_t)(MR32(c->esi+0x5cu));
    /* 0093fcd1  mov ecx, dword ptr [esi + 0x60] */
    c->ecx = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093fcd4  add edx, dword ptr [esi + 0x58] */
    { uint32_t _a=c->edx,_b=MR32(c->esi+0x58u),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093fcd7  add ecx, eax */
    { uint32_t _a=c->ecx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093fcd9  cmp ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fcdb  jbe 0x93fd4a */
    if(CC_BE) goto L_0093fd4a;
    goto L_0093fcdd;
L_0093fcce:; /* --- block --- */
    /* 0093fcce  mov edx, dword ptr [esi + 0x5c] */
    c->edx = (uint32_t)(MR32(c->esi+0x5cu));
    /* 0093fcd1  mov ecx, dword ptr [esi + 0x60] */
    c->ecx = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093fcd4  add edx, dword ptr [esi + 0x58] */
    { uint32_t _a=c->edx,_b=MR32(c->esi+0x58u),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093fcd7  add ecx, eax */
    { uint32_t _a=c->ecx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093fcd9  cmp ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fcdb  jbe 0x93fd4a */
    if(CC_BE) goto L_0093fd4a;
    goto L_0093fcdd;
L_0093fcdd:; /* --- block --- */
    /* 0093fcdd  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093fce0  mov dword ptr [eax + 0x18], 0x11383d4 */
    MR32(c->eax+0x18u) = (0x11383d4u);
    /* 0093fce7  mov dword ptr [esi], 0x1b */
    MR32(c->esi) = (0x1bu);
    /* 0093fced  cmp dword ptr [esi], 0x1b */
    { uint32_t _a=MR32(c->esi),_b=0x1bu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fcf0  je 0x9402b6 */
    if(CC_E) goto L_009402b6;
    goto L_0093fcf6;
L_0093fced:; /* --- block --- */
    /* 0093fced  cmp dword ptr [esi], 0x1b */
    { uint32_t _a=MR32(c->esi),_b=0x1bu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fcf0  je 0x9402b6 */
    if(CC_E) goto L_009402b6;
    goto L_0093fcf6;
L_0093fcf6:; /* --- block --- */
    /* 0093fcf6  lea eax, [esi + 0x528] */
    c->eax = (uint32_t)((c->esi+0x528u));
    /* 0093fcfc  lea ecx, [esi + 0x64] */
    c->ecx = (uint32_t)((c->esi+0x64u));
    /* 0093fcff  mov dword ptr [ecx], eax */
    MR32(c->ecx) = (c->eax);
    /* 0093fd01  lea edx, [esi + 0x2e8] */
    c->edx = (uint32_t)((c->esi+0x2e8u));
    /* 0093fd07  push edx */
    PUSH32(c->edx);
    /* 0093fd08  mov dword ptr [esi + 0x44], eax */
    MR32(c->esi+0x44u) = (c->eax);
    /* 0093fd0b  lea eax, [esi + 0x4c] */
    c->eax = (uint32_t)((c->esi+0x4cu));
    /* 0093fd0e  push eax */
    PUSH32(c->eax);
    /* 0093fd0f  push ecx */
    PUSH32(c->ecx);
    /* 0093fd10  push dword ptr [esi + 0x58] */
    PUSH32(MR32(c->esi+0x58u));
    /* 0093fd13  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x01u); c->ecx = (uint32_t)(_r); }
    /* 0093fd15  lea edx, [esi + 0x68] */
    c->edx = (uint32_t)((c->esi+0x68u));
    /* 0093fd18  inc ecx */
    { uint32_t _a=c->ecx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->ecx = (uint32_t)(_r); }
    /* 0093fd19  mov dword ptr [eax], 9 */
    MR32(c->eax) = (0x9u);
    /* 0093fd1f  call 0x942767 */
    PUSH32(0x93fd24u); sub_00942767(c);
    /* 0093fd24  mov dword ptr [ebp - 0x28], eax */
    MR32(c->ebp+0xffffffd8u) = (c->eax);
    /* 0093fd27  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0093fd29  je 0x93fd6e */
    if(CC_E) goto L_0093fd6e;
    goto L_0093fd2b;
L_0093fd2b:; /* --- block --- */
    /* 0093fd2b  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093fd2e  mov dword ptr [eax + 0x18], 0x11383f0 */
    MR32(c->eax+0x18u) = (0x11383f0u);
    /* 0093fd35  jmp 0x9402b0 */
    goto L_009402b0;
L_0093fd3a:; /* --- block --- */
    /* 0093fd3a  mov ecx, dword ptr [esi + 0x60] */
    c->ecx = (uint32_t)(MR32(c->esi+0x60u));
    /* 0093fd3d  mov dx, word ptr [ebp - 0x24] */
    c->edx = (c->edx & 0xffff0000u) | (uint32_t)((MR16(c->ebp+0xffffffdcu))&0xffffu);
    /* 0093fd41  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fd42  mov word ptr [esi + ecx*2 + 0x68], dx */
    MR16(c->esi+c->ecx*2+0x68u) = ((uint16_t)c->edx);
    /* 0093fd47  inc dword ptr [esi + 0x60] */
    { uint32_t _a=MR32(c->esi+0x60u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi+0x60u) = (_r); }
    /* 0093fd4a  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093fd4c  jne 0x93fd3a */
    if(CC_NE) goto L_0093fd3a;
    goto L_0093fd4e;
L_0093fd4a:; /* --- block --- */
    /* 0093fd4a  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093fd4c  jne 0x93fd3a */
    if(CC_NE) goto L_0093fd3a;
    goto L_0093fd4e;
L_0093fd4e:; /* --- block --- */
    /* 0093fd4e  mov eax, dword ptr [esi + 0x5c] */
    c->eax = (uint32_t)(MR32(c->esi+0x5cu));
    /* 0093fd51  add eax, dword ptr [esi + 0x58] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x58u),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fd54  cmp dword ptr [esi + 0x60], eax */
    { uint32_t _a=MR32(c->esi+0x60u),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fd57  jb 0x93fb76 */
    if(CC_B) goto L_0093fb76;
    goto L_0093fd5d;
L_0093fd5d:; /* --- block --- */
    /* 0093fd5d  jmp 0x93fced */
    goto L_0093fced;
L_0093fd5f:; /* --- block --- */
    /* 0093fd5f  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093fd62  mov dword ptr [eax + 0x18], 0x11383b8 */
    MR32(c->eax+0x18u) = (0x11383b8u);
    /* 0093fd69  jmp 0x9402b0 */
    goto L_009402b0;
L_0093fd6e:; /* --- block --- */
    /* 0093fd6e  lea ecx, [esi + 0x64] */
    c->ecx = (uint32_t)((c->esi+0x64u));
    /* 0093fd71  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0093fd73  mov dword ptr [esi + 0x48], eax */
    MR32(c->esi+0x48u) = (c->eax);
    /* 0093fd76  lea edx, [esi + 0x2e8] */
    c->edx = (uint32_t)((c->esi+0x2e8u));
    /* 0093fd7c  push edx */
    PUSH32(c->edx);
    /* 0093fd7d  lea eax, [esi + 0x50] */
    c->eax = (uint32_t)((c->esi+0x50u));
    /* 0093fd80  push eax */
    PUSH32(c->eax);
    /* 0093fd81  push ecx */
    PUSH32(c->ecx);
    /* 0093fd82  push dword ptr [esi + 0x5c] */
    PUSH32(MR32(c->esi+0x5cu));
    /* 0093fd85  mov dword ptr [eax], 6 */
    MR32(c->eax) = (0x6u);
    /* 0093fd8b  mov eax, dword ptr [esi + 0x58] */
    c->eax = (uint32_t)(MR32(c->esi+0x58u));
    /* 0093fd8e  push 2 */
    PUSH32(0x2u);
    /* 0093fd90  lea edx, [esi + eax*2 + 0x68] */
    c->edx = (uint32_t)((c->esi+c->eax*2+0x68u));
    /* 0093fd94  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0093fd95  call 0x942767 */
    PUSH32(0x93fd9au); sub_00942767(c);
    /* 0093fd9a  mov dword ptr [ebp - 0x28], eax */
    MR32(c->ebp+0xffffffd8u) = (c->eax);
    /* 0093fd9d  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093fd9f  je 0x93fdb0 */
    if(CC_E) goto L_0093fdb0;
    goto L_0093fda1;
L_0093fda1:; /* --- block --- */
    /* 0093fda1  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093fda4  mov dword ptr [eax + 0x18], 0x113840c */
    MR32(c->eax+0x18u) = (0x113840cu);
    /* 0093fdab  jmp 0x9402b0 */
    goto L_009402b0;
L_0093fdb0:; /* --- block --- */
    /* 0093fdb0  mov dword ptr [esi], 0x12 */
    MR32(c->esi) = (0x12u);
    /* 0093fdb6  cmp dword ptr [ebp - 4], 6 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x6u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fdba  jb 0x93fe12 */
    if(CC_B) goto L_0093fe12;
    goto L_0093fdbc;
L_0093fdb6:; /* --- block --- */
    /* 0093fdb6  cmp dword ptr [ebp - 4], 6 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x6u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093fdba  jb 0x93fe12 */
    if(CC_B) goto L_0093fe12;
    goto L_0093fdbc;
L_0093fdbc:; /* --- block --- */
    /* 0093fdbc  cmp dword ptr [ebp - 0x14], 0x102 */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=0x102u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0093fdc3  jb 0x93fe12 */
    if(CC_B) goto L_0093fe12;
    goto L_0093fdc5;
L_0093fdc5:; /* --- block --- */
    /* 0093fdc5  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093fdc8  mov eax, dword ptr [ebp - 0x1c] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 0093fdcb  mov edx, dword ptr [ebp - 0x20] */
    c->edx = (uint32_t)(MR32(c->ebp+0xffffffe0u));
    /* 0093fdce  mov dword ptr [ecx + 0xc], eax */
    MR32(c->ecx+0xcu) = (c->eax);
    /* 0093fdd1  mov eax, dword ptr [ebp - 0x14] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 0093fdd4  mov dword ptr [ecx + 0x10], eax */
    MR32(c->ecx+0x10u) = (c->eax);
    /* 0093fdd7  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093fdda  mov dword ptr [ecx], eax */
    MR32(c->ecx) = (c->eax);
    /* 0093fddc  mov eax, dword ptr [ebp - 4] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffffcu));
    /* 0093fddf  mov dword ptr [ecx + 4], eax */
    MR32(c->ecx+0x4u) = (c->eax);
    /* 0093fde2  mov dword ptr [esi + 0x30], ebx */
    MR32(c->esi+0x30u) = (c->ebx);
    /* 0093fde5  mov dword ptr [esi + 0x34], edi */
    MR32(c->esi+0x34u) = (c->edi);
    /* 0093fde8  call 0x942389 */
    PUSH32(0x93fdedu); sub_00942389(c);
    /* 0093fded  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093fdf0  mov ecx, dword ptr [eax + 0xc] */
    c->ecx = (uint32_t)(MR32(c->eax+0xcu));
    /* 0093fdf3  mov ebx, dword ptr [esi + 0x30] */
    c->ebx = (uint32_t)(MR32(c->esi+0x30u));
    /* 0093fdf6  mov edi, dword ptr [esi + 0x34] */
    c->edi = (uint32_t)(MR32(c->esi+0x34u));
    /* 0093fdf9  mov dword ptr [ebp - 0x1c], ecx */
    MR32(c->ebp+0xffffffe4u) = (c->ecx);
    /* 0093fdfc  mov ecx, dword ptr [eax + 0x10] */
    c->ecx = (uint32_t)(MR32(c->eax+0x10u));
    /* 0093fdff  mov dword ptr [ebp - 0x14], ecx */
    MR32(c->ebp+0xffffffecu) = (c->ecx);
    /* 0093fe02  mov ecx, dword ptr [eax] */
    c->ecx = (uint32_t)(MR32(c->eax));
    /* 0093fe04  mov eax, dword ptr [eax + 4] */
    c->eax = (uint32_t)(MR32(c->eax+0x4u));
    /* 0093fe07  mov dword ptr [ebp - 8], ecx */
    MR32(c->ebp+0xfffffff8u) = (c->ecx);
    /* 0093fe0a  mov dword ptr [ebp - 4], eax */
    MR32(c->ebp+0xfffffffcu) = (c->eax);
    /* 0093fe0d  jmp 0x9402b6 */
    goto L_009402b6;
L_0093fe12:; /* --- block --- */
    /* 0093fe12  mov ecx, dword ptr [esi + 0x4c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x4cu));
    /* 0093fe15  mov eax, dword ptr [esi + 0x44] */
    c->eax = (uint32_t)(MR32(c->esi+0x44u));
    /* 0093fe18  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093fe1a  inc edx */
    { uint32_t _a=c->edx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093fe1b  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093fe1d  dec edx */
    { uint32_t _a=c->edx,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093fe1e  and edx, ebx */
    { uint32_t _r=(c->edx) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093fe20  mov eax, dword ptr [eax + edx*4] */
    c->eax = (uint32_t)(MR32(c->eax+c->edx*4));
    /* 0093fe23  jmp 0x93fe55 */
    goto L_0093fe55;
L_0093fe25:; /* --- block --- */
    /* 0093fe25  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fe29  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093fe2f;
L_0093fe2f:; /* --- block --- */
    /* 0093fe2f  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093fe32  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093fe35  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093fe38  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093fe3a  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fe3c  mov ecx, dword ptr [esi + 0x4c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x4cu));
    /* 0093fe3f  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fe42  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093fe44  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fe47  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fe49  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fe4a  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fe4c  mov ecx, dword ptr [esi + 0x44] */
    c->ecx = (uint32_t)(MR32(c->esi+0x44u));
    /* 0093fe4f  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fe50  and eax, ebx */
    { uint32_t _r=(c->eax) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fe52  mov eax, dword ptr [ecx + eax*4] */
    c->eax = (uint32_t)(MR32(c->ecx+c->eax*4));
    /* 0093fe55  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fe57  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093fe5a  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093fe5d  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fe5f  ja 0x93fe25 */
    if(CC_A) goto L_0093fe25;
    goto L_0093fe61;
L_0093fe55:; /* --- block --- */
    /* 0093fe55  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fe57  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093fe5a  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093fe5d  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fe5f  ja 0x93fe25 */
    if(CC_A) goto L_0093fe25;
    goto L_0093fe61;
L_0093fe61:; /* --- block --- */
    /* 0093fe61  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0093fe63  je 0x93fefc */
    if(CC_E) goto L_0093fefc;
    goto L_0093fe69;
L_0093fe69:; /* --- block --- */
    /* 0093fe69  test al, 0xf0 */
    { uint32_t _r=(uint8_t)c->eax & 0xf0u; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0093fe6b  jne 0x93fefc */
    if(CC_NE) goto L_0093fefc;
    goto L_0093fe71;
L_0093fe71:; /* --- block --- */
    /* 0093fe71  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093fe74  shr dword ptr [ebp - 0x10], 8 */
    { uint32_t _v=MR32(c->ebp+0xfffffff0u) & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; MR32(c->ebp+0xfffffff0u) = (_rm); } }
    /* 0093fe78  movzx edx, byte ptr [ebp - 0x10] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ebp+0xfffffff0u)));
    /* 0093fe7c  mov dword ptr [ebp - 0x2c], edx */
    MR32(c->ebp+0xffffffd4u) = (c->edx);
    /* 0093fe7f  movzx ecx, al */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 0093fe82  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093fe84  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093fe86  inc edx */
    { uint32_t _a=c->edx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093fe87  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093fe89  mov ecx, dword ptr [ebp - 0x2c] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffd4u));
    /* 0093fe8c  mov dword ptr [ebp - 0x24], eax */
    MR32(c->ebp+0xffffffdcu) = (c->eax);
    /* 0093fe8f  shr eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fe92  dec edx */
    { uint32_t _a=c->edx,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093fe93  and edx, ebx */
    { uint32_t _r=(c->edx) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093fe95  shr edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093fe97  add edx, eax */
    { uint32_t _a=c->edx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093fe99  mov eax, dword ptr [esi + 0x44] */
    c->eax = (uint32_t)(MR32(c->esi+0x44u));
    /* 0093fe9c  mov eax, dword ptr [eax + edx*4] */
    c->eax = (uint32_t)(MR32(c->eax+c->edx*4));
    /* 0093fe9f  movzx edx, byte ptr [ebp - 0x10] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ebp+0xfffffff0u)));
    /* 0093fea3  jmp 0x93fee6 */
    goto L_0093fee6;
L_0093fea5:; /* --- block --- */
    /* 0093fea5  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093fea9  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093feaf;
L_0093feaf:; /* --- block --- */
    /* 0093feaf  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093feb2  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093feb5  movzx edx, byte ptr [ebp - 0x23] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ebp+0xffffffddu)));
    /* 0093feb9  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093febc  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093febe  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fec0  movzx ecx, byte ptr [ebp - 0x24] */
    c->ecx = (uint32_t)((uint32_t)(MR8(c->ebp+0xffffffdcu)));
    /* 0093fec4  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093fec6  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093fec9  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fecb  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093fecd  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fece  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093fed0  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fed3  mov ecx, edx */
    c->ecx = (uint32_t)(c->edx);
    /* 0093fed5  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093fed6  and eax, ebx */
    { uint32_t _r=(c->eax) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fed8  shr eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093feda  movzx ecx, word ptr [ebp - 0x22] */
    c->ecx = (uint32_t)((uint32_t)(MR16(c->ebp+0xffffffdeu)));
    /* 0093fede  add eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093fee0  mov ecx, dword ptr [esi + 0x44] */
    c->ecx = (uint32_t)(MR32(c->esi+0x44u));
    /* 0093fee3  mov eax, dword ptr [ecx + eax*4] */
    c->eax = (uint32_t)(MR32(c->ecx+c->eax*4));
    /* 0093fee6  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fee8  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093feeb  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093feee  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093fef0  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fef2  ja 0x93fea5 */
    if(CC_A) goto L_0093fea5;
    goto L_0093fef4;
L_0093fee6:; /* --- block --- */
    /* 0093fee6  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fee8  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093feeb  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093feee  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0093fef0  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093fef2  ja 0x93fea5 */
    if(CC_A) goto L_0093fea5;
    goto L_0093fef4;
L_0093fef4:; /* --- block --- */
    /* 0093fef4  movzx ecx, byte ptr [ebp - 0x23] */
    c->ecx = (uint32_t)((uint32_t)(MR8(c->ebp+0xffffffddu)));
    /* 0093fef8  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093fefa  sub edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093fefc  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fefe  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093ff01  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093ff04  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093ff06  sub edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093ff08  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093ff0a  shr ecx, 0x10 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093ff0d  mov dword ptr [esi + 0x38], ecx */
    MR32(c->esi+0x38u) = (c->ecx);
    /* 0093ff10  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0093ff12  jne 0x93ff1f */
    if(CC_NE) goto L_0093ff1f;
    goto L_0093ff14;
L_0093fefc:; /* --- block --- */
    /* 0093fefc  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093fefe  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093ff01  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093ff04  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093ff06  sub edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093ff08  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093ff0a  shr ecx, 0x10 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093ff0d  mov dword ptr [esi + 0x38], ecx */
    MR32(c->esi+0x38u) = (c->ecx);
    /* 0093ff10  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0093ff12  jne 0x93ff1f */
    if(CC_NE) goto L_0093ff1f;
    goto L_0093ff14;
L_0093ff14:; /* --- block --- */
    /* 0093ff14  mov dword ptr [esi], 0x17 */
    MR32(c->esi) = (0x17u);
    /* 0093ff1a  jmp 0x9402b6 */
    goto L_009402b6;
L_0093ff1f:; /* --- block --- */
    /* 0093ff1f  test al, 0x20 */
    { uint32_t _r=(uint8_t)c->eax & 0x20u; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0093ff21  je 0x93ff2e */
    if(CC_E) goto L_0093ff2e;
    goto L_0093ff23;
L_0093ff23:; /* --- block --- */
    /* 0093ff23  mov dword ptr [esi], 0xb */
    MR32(c->esi) = (0xbu);
    /* 0093ff29  jmp 0x9402b6 */
    goto L_009402b6;
L_0093ff2e:; /* --- block --- */
    /* 0093ff2e  test al, 0x40 */
    { uint32_t _r=(uint8_t)c->eax & 0x40u; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0093ff30  je 0x93ff41 */
    if(CC_E) goto L_0093ff41;
    goto L_0093ff32;
L_0093ff32:; /* --- block --- */
    /* 0093ff32  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0093ff35  mov dword ptr [eax + 0x18], 0x1138424 */
    MR32(c->eax+0x18u) = (0x1138424u);
    /* 0093ff3c  jmp 0x9402b0 */
    goto L_009402b0;
L_0093ff41:; /* --- block --- */
    /* 0093ff41  movzx eax, al */
    c->eax = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 0093ff44  and eax, 0xf */
    { uint32_t _r=(c->eax) & (0xfu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093ff47  mov dword ptr [esi + 0x40], eax */
    MR32(c->esi+0x40u) = (c->eax);
    /* 0093ff4a  mov dword ptr [esi], 0x13 */
    MR32(c->esi) = (0x13u);
    /* 0093ff50  mov eax, dword ptr [esi + 0x40] */
    c->eax = (uint32_t)(MR32(c->esi+0x40u));
    /* 0093ff53  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093ff55  je 0x93ff90 */
    if(CC_E) goto L_0093ff90;
    goto L_0093ff57;
L_0093ff50:; /* --- block --- */
    /* 0093ff50  mov eax, dword ptr [esi + 0x40] */
    c->eax = (uint32_t)(MR32(c->esi+0x40u));
    /* 0093ff53  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0093ff55  je 0x93ff90 */
    if(CC_E) goto L_0093ff90;
    goto L_0093ff57;
L_0093ff57:; /* --- block --- */
    /* 0093ff57  cmp edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093ff59  jae 0x93ff7f */
    if(CC_AE) goto L_0093ff7f;
    goto L_0093ff5b;
L_0093ff5b:; /* --- block --- */
    /* 0093ff5b  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093ff5f  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093ff65;
L_0093ff65:; /* --- block --- */
    /* 0093ff65  mov ecx, dword ptr [ebp - 8] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093ff68  movzx edx, byte ptr [ecx] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ecx)));
    /* 0093ff6b  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093ff6e  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093ff70  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093ff72  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093ff75  add ebx, edx */
    { uint32_t _a=c->ebx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093ff77  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093ff7a  cmp edi, dword ptr [esi + 0x40] */
    { uint32_t _a=c->edi,_b=MR32(c->esi+0x40u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0093ff7d  jb 0x93ff5b */
    if(CC_B) goto L_0093ff5b;
    goto L_0093ff7f;
L_0093ff7f:; /* --- block --- */
    /* 0093ff7f  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093ff81  inc edx */
    { uint32_t _a=c->edx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093ff82  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093ff84  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093ff86  dec edx */
    { uint32_t _a=c->edx,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093ff87  and edx, ebx */
    { uint32_t _r=(c->edx) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093ff89  add dword ptr [esi + 0x38], edx */
    { uint32_t _a=MR32(c->esi+0x38u),_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->esi+0x38u) = (_r); }
    /* 0093ff8c  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 0093ff8e  sub edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093ff90  mov dword ptr [esi], 0x14 */
    MR32(c->esi) = (0x14u);
    /* 0093ff96  mov ecx, dword ptr [esi + 0x50] */
    c->ecx = (uint32_t)(MR32(c->esi+0x50u));
    /* 0093ff99  mov eax, dword ptr [esi + 0x48] */
    c->eax = (uint32_t)(MR32(c->esi+0x48u));
    /* 0093ff9c  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093ff9e  inc edx */
    { uint32_t _a=c->edx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093ff9f  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093ffa1  dec edx */
    { uint32_t _a=c->edx,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093ffa2  and edx, ebx */
    { uint32_t _r=(c->edx) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093ffa4  mov eax, dword ptr [eax + edx*4] */
    c->eax = (uint32_t)(MR32(c->eax+c->edx*4));
    /* 0093ffa7  jmp 0x93ffd9 */
    goto L_0093ffd9;
L_0093ff90:; /* --- block --- */
    /* 0093ff90  mov dword ptr [esi], 0x14 */
    MR32(c->esi) = (0x14u);
    /* 0093ff96  mov ecx, dword ptr [esi + 0x50] */
    c->ecx = (uint32_t)(MR32(c->esi+0x50u));
    /* 0093ff99  mov eax, dword ptr [esi + 0x48] */
    c->eax = (uint32_t)(MR32(c->esi+0x48u));
    /* 0093ff9c  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093ff9e  inc edx */
    { uint32_t _a=c->edx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093ff9f  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093ffa1  dec edx */
    { uint32_t _a=c->edx,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093ffa2  and edx, ebx */
    { uint32_t _r=(c->edx) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093ffa4  mov eax, dword ptr [eax + edx*4] */
    c->eax = (uint32_t)(MR32(c->eax+c->edx*4));
    /* 0093ffa7  jmp 0x93ffd9 */
    goto L_0093ffd9;
L_0093ff96:; /* --- block --- */
    /* 0093ff96  mov ecx, dword ptr [esi + 0x50] */
    c->ecx = (uint32_t)(MR32(c->esi+0x50u));
    /* 0093ff99  mov eax, dword ptr [esi + 0x48] */
    c->eax = (uint32_t)(MR32(c->esi+0x48u));
    /* 0093ff9c  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093ff9e  inc edx */
    { uint32_t _a=c->edx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093ff9f  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0093ffa1  dec edx */
    { uint32_t _a=c->edx,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0093ffa2  and edx, ebx */
    { uint32_t _r=(c->edx) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0093ffa4  mov eax, dword ptr [eax + edx*4] */
    c->eax = (uint32_t)(MR32(c->eax+c->edx*4));
    /* 0093ffa7  jmp 0x93ffd9 */
    goto L_0093ffd9;
L_0093ffa9:; /* --- block --- */
    /* 0093ffa9  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0093ffad  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0093ffb3;
L_0093ffb3:; /* --- block --- */
    /* 0093ffb3  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0093ffb6  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0093ffb9  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0093ffbc  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0093ffbe  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093ffc0  mov ecx, dword ptr [esi + 0x50] */
    c->ecx = (uint32_t)(MR32(c->esi+0x50u));
    /* 0093ffc3  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0093ffc6  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0093ffc8  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 0093ffcb  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093ffcd  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093ffce  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0093ffd0  mov ecx, dword ptr [esi + 0x48] */
    c->ecx = (uint32_t)(MR32(c->esi+0x48u));
    /* 0093ffd3  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0093ffd4  and eax, ebx */
    { uint32_t _r=(c->eax) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0093ffd6  mov eax, dword ptr [ecx + eax*4] */
    c->eax = (uint32_t)(MR32(c->ecx+c->eax*4));
    /* 0093ffd9  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093ffdb  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093ffde  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093ffe1  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093ffe3  ja 0x93ffa9 */
    if(CC_A) goto L_0093ffa9;
    goto L_0093ffe5;
L_0093ffd9:; /* --- block --- */
    /* 0093ffd9  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0093ffdb  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0093ffde  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0093ffe1  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0093ffe3  ja 0x93ffa9 */
    if(CC_A) goto L_0093ffa9;
    goto L_0093ffe5;
L_0093ffe5:; /* --- block --- */
    /* 0093ffe5  test al, 0xf0 */
    { uint32_t _r=(uint8_t)c->eax & 0xf0u; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0093ffe7  jne 0x940078 */
    if(CC_NE) goto L_00940078;
    goto L_0093ffed;
L_0093ffed:; /* --- block --- */
    /* 0093ffed  mov dword ptr [ebp - 0x10], eax */
    MR32(c->ebp+0xfffffff0u) = (c->eax);
    /* 0093fff0  shr dword ptr [ebp - 0x10], 8 */
    { uint32_t _v=MR32(c->ebp+0xfffffff0u) & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; MR32(c->ebp+0xfffffff0u) = (_rm); } }
    /* 0093fff4  movzx edx, byte ptr [ebp - 0x10] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ebp+0xfffffff0u)));
    /* 0093fff8  mov dword ptr [ebp - 0x2c], edx */
    MR32(c->ebp+0xffffffd4u) = (c->edx);
    /* 0093fffb  movzx ecx, al */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 0093fffe  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 00940000  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 00940002  inc edx */
    { uint32_t _a=c->edx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 00940003  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 00940005  mov ecx, dword ptr [ebp - 0x2c] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffd4u));
    /* 00940008  mov dword ptr [ebp - 0x24], eax */
    MR32(c->ebp+0xffffffdcu) = (c->eax);
    /* 0094000b  shr eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0094000e  dec edx */
    { uint32_t _a=c->edx,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 0094000f  and edx, ebx */
    { uint32_t _r=(c->edx) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 00940011  shr edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 00940013  add edx, eax */
    { uint32_t _a=c->edx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 00940015  mov eax, dword ptr [esi + 0x48] */
    c->eax = (uint32_t)(MR32(c->esi+0x48u));
    /* 00940018  mov eax, dword ptr [eax + edx*4] */
    c->eax = (uint32_t)(MR32(c->eax+c->edx*4));
    /* 0094001b  movzx edx, byte ptr [ebp - 0x10] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ebp+0xfffffff0u)));
    /* 0094001f  jmp 0x940062 */
    goto L_00940062;
L_00940021:; /* --- block --- */
    /* 00940021  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940025  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0094002b;
L_0094002b:; /* --- block --- */
    /* 0094002b  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0094002e  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 00940031  movzx edx, byte ptr [ebp - 0x23] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ebp+0xffffffddu)));
    /* 00940035  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00940038  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0094003a  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0094003c  movzx ecx, byte ptr [ebp - 0x24] */
    c->ecx = (uint32_t)((uint32_t)(MR8(c->ebp+0xffffffdcu)));
    /* 00940040  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 00940042  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 00940045  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00940047  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 00940049  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 0094004a  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0094004c  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0094004f  mov ecx, edx */
    c->ecx = (uint32_t)(c->edx);
    /* 00940051  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 00940052  and eax, ebx */
    { uint32_t _r=(c->eax) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00940054  shr eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 00940056  movzx ecx, word ptr [ebp - 0x22] */
    c->ecx = (uint32_t)((uint32_t)(MR16(c->ebp+0xffffffdeu)));
    /* 0094005a  add eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0094005c  mov ecx, dword ptr [esi + 0x48] */
    c->ecx = (uint32_t)(MR32(c->esi+0x48u));
    /* 0094005f  mov eax, dword ptr [ecx + eax*4] */
    c->eax = (uint32_t)(MR32(c->ecx+c->eax*4));
    /* 00940062  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 00940064  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 00940067  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0094006a  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0094006c  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0094006e  ja 0x940021 */
    if(CC_A) goto L_00940021;
    goto L_00940070;
L_00940062:; /* --- block --- */
    /* 00940062  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 00940064  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 00940067  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 0094006a  add ecx, edx */
    { uint32_t _a=c->ecx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0094006c  cmp ecx, edi */
    { uint32_t _a=c->ecx,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0094006e  ja 0x940021 */
    if(CC_A) goto L_00940021;
    goto L_00940070;
L_00940070:; /* --- block --- */
    /* 00940070  movzx ecx, byte ptr [ebp - 0x23] */
    c->ecx = (uint32_t)((uint32_t)(MR8(c->ebp+0xffffffddu)));
    /* 00940074  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 00940076  sub edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 00940078  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0094007a  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0094007d  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 00940080  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 00940082  sub edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 00940084  test al, 0x40 */
    { uint32_t _r=(uint8_t)c->eax & 0x40u; FLAGS_LOG_M(_r,8,0x08u); }
    /* 00940086  je 0x940097 */
    if(CC_E) goto L_00940097;
    goto L_00940088;
L_00940078:; /* --- block --- */
    /* 00940078  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0094007a  shr ecx, 8 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0094007d  movzx ecx, cl */
    c->ecx = (uint32_t)((uint32_t)((uint8_t)c->ecx));
    /* 00940080  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 00940082  sub edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 00940084  test al, 0x40 */
    { uint32_t _r=(uint8_t)c->eax & 0x40u; FLAGS_LOG_M(_r,8,0x08u); }
    /* 00940086  je 0x940097 */
    if(CC_E) goto L_00940097;
    goto L_00940088;
L_00940088:; /* --- block --- */
    /* 00940088  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0094008b  mov dword ptr [eax + 0x18], 0x1138440 */
    MR32(c->eax+0x18u) = (0x1138440u);
    /* 00940092  jmp 0x9402b0 */
    goto L_009402b0;
L_00940097:; /* --- block --- */
    /* 00940097  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 00940099  movzx eax, al */
    c->eax = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 0094009c  shr ecx, 0x10 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 0094009f  and eax, 0xf */
    { uint32_t _r=(c->eax) & (0xfu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 009400a2  mov dword ptr [esi + 0x3c], ecx */
    MR32(c->esi+0x3cu) = (c->ecx);
    /* 009400a5  mov dword ptr [esi + 0x40], eax */
    MR32(c->esi+0x40u) = (c->eax);
    /* 009400a8  mov dword ptr [esi], 0x15 */
    MR32(c->esi) = (0x15u);
    /* 009400ae  mov eax, dword ptr [esi + 0x40] */
    c->eax = (uint32_t)(MR32(c->esi+0x40u));
    /* 009400b1  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 009400b3  je 0x9400ee */
    if(CC_E) goto L_009400ee;
    goto L_009400b5;
L_009400ae:; /* --- block --- */
    /* 009400ae  mov eax, dword ptr [esi + 0x40] */
    c->eax = (uint32_t)(MR32(c->esi+0x40u));
    /* 009400b1  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 009400b3  je 0x9400ee */
    if(CC_E) goto L_009400ee;
    goto L_009400b5;
L_009400b5:; /* --- block --- */
    /* 009400b5  cmp edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 009400b7  jae 0x9400dd */
    if(CC_AE) goto L_009400dd;
    goto L_009400b9;
L_009400b9:; /* --- block --- */
    /* 009400b9  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 009400bd  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_009400c3;
L_009400c3:; /* --- block --- */
    /* 009400c3  mov ecx, dword ptr [ebp - 8] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 009400c6  movzx edx, byte ptr [ecx] */
    c->edx = (uint32_t)((uint32_t)(MR8(c->ecx)));
    /* 009400c9  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 009400cc  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 009400ce  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 009400d0  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 009400d3  add ebx, edx */
    { uint32_t _a=c->ebx,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 009400d5  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 009400d8  cmp edi, dword ptr [esi + 0x40] */
    { uint32_t _a=c->edi,_b=MR32(c->esi+0x40u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 009400db  jb 0x9400b9 */
    if(CC_B) goto L_009400b9;
    goto L_009400dd;
L_009400dd:; /* --- block --- */
    /* 009400dd  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009400df  inc edx */
    { uint32_t _a=c->edx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 009400e0  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 009400e2  shl edx, cl */
    { uint32_t _v=c->edx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 009400e4  dec edx */
    { uint32_t _a=c->edx,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 009400e5  and edx, ebx */
    { uint32_t _r=(c->edx) & (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009400e7  add dword ptr [esi + 0x3c], edx */
    { uint32_t _a=MR32(c->esi+0x3cu),_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->esi+0x3cu) = (_r); }
    /* 009400ea  shr ebx, cl */
    { uint32_t _v=c->ebx & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ebx = (uint32_t)(_rm); } }
    /* 009400ec  sub edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 009400ee  mov eax, dword ptr [esi + 0x24] */
    c->eax = (uint32_t)(MR32(c->esi+0x24u));
    /* 009400f1  sub eax, dword ptr [ebp - 0x14] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xffffffecu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 009400f4  mov edx, dword ptr [ebp - 0x20] */
    c->edx = (uint32_t)(MR32(c->ebp+0xffffffe0u));
    /* 009400f7  add eax, edx */
    { uint32_t _a=c->eax,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 009400f9  cmp dword ptr [esi + 0x3c], eax */
    { uint32_t _a=MR32(c->esi+0x3cu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 009400fc  jbe 0x94010d */
    if(CC_BE) goto L_0094010d;
    goto L_009400fe;
L_009400ee:; /* --- block --- */
    /* 009400ee  mov eax, dword ptr [esi + 0x24] */
    c->eax = (uint32_t)(MR32(c->esi+0x24u));
    /* 009400f1  sub eax, dword ptr [ebp - 0x14] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xffffffecu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 009400f4  mov edx, dword ptr [ebp - 0x20] */
    c->edx = (uint32_t)(MR32(c->ebp+0xffffffe0u));
    /* 009400f7  add eax, edx */
    { uint32_t _a=c->eax,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 009400f9  cmp dword ptr [esi + 0x3c], eax */
    { uint32_t _a=MR32(c->esi+0x3cu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 009400fc  jbe 0x94010d */
    if(CC_BE) goto L_0094010d;
    goto L_009400fe;
L_009400fe:; /* --- block --- */
    /* 009400fe  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 00940101  mov dword ptr [eax + 0x18], 0x1138458 */
    MR32(c->eax+0x18u) = (0x1138458u);
    /* 00940108  jmp 0x9402b0 */
    goto L_009402b0;
L_0094010d:; /* --- block --- */
    /* 0094010d  mov dword ptr [esi], 0x16 */
    MR32(c->esi) = (0x16u);
    /* 00940113  cmp dword ptr [ebp - 0x14], 0 */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940117  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0094011d;
L_00940113:; /* --- block --- */
    /* 00940113  cmp dword ptr [ebp - 0x14], 0 */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940117  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_0094011d;
L_0094011d:; /* --- block --- */
    /* 0094011d  mov ecx, dword ptr [esi + 0x3c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x3cu));
    /* 00940120  mov eax, edx */
    c->eax = (uint32_t)(c->edx);
    /* 00940122  sub eax, dword ptr [ebp - 0x14] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xffffffecu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00940125  cmp ecx, eax */
    { uint32_t _a=c->ecx,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 00940127  jbe 0x940156 */
    if(CC_BE) goto L_00940156;
    goto L_00940129;
L_00940129:; /* --- block --- */
    /* 00940129  sub ecx, eax */
    { uint32_t _a=c->ecx,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0094012b  mov eax, dword ptr [esi + 0x2c] */
    c->eax = (uint32_t)(MR32(c->esi+0x2cu));
    /* 0094012e  mov dword ptr [ebp - 0x10], ecx */
    MR32(c->ebp+0xfffffff0u) = (c->ecx);
    /* 00940131  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 00940134  cmp dword ptr [ebp - 0x10], ecx */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 00940137  jbe 0x940144 */
    if(CC_BE) goto L_00940144;
    goto L_00940139;
L_00940139:; /* --- block --- */
    /* 00940139  add eax, dword ptr [esi + 0x20] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x20u),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0094013c  sub dword ptr [ebp - 0x10], ecx */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); MR32(c->ebp+0xfffffff0u) = (_r); }
    /* 0094013f  sub eax, dword ptr [ebp - 0x10] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xfffffff0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00940142  jmp 0x940149 */
    goto L_00940149;
L_00940144:; /* --- block --- */
    /* 00940144  sub eax, dword ptr [ebp - 0x10] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xfffffff0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00940147  add eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00940149  mov ecx, dword ptr [esi + 0x38] */
    c->ecx = (uint32_t)(MR32(c->esi+0x38u));
    /* 0094014c  mov dword ptr [ebp - 0x2c], ecx */
    MR32(c->ebp+0xffffffd4u) = (c->ecx);
    /* 0094014f  cmp dword ptr [ebp - 0x10], ecx */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 00940152  jbe 0x940164 */
    if(CC_BE) goto L_00940164;
    goto L_00940154;
L_00940149:; /* --- block --- */
    /* 00940149  mov ecx, dword ptr [esi + 0x38] */
    c->ecx = (uint32_t)(MR32(c->esi+0x38u));
    /* 0094014c  mov dword ptr [ebp - 0x2c], ecx */
    MR32(c->ebp+0xffffffd4u) = (c->ecx);
    /* 0094014f  cmp dword ptr [ebp - 0x10], ecx */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 00940152  jbe 0x940164 */
    if(CC_BE) goto L_00940164;
    goto L_00940154;
L_00940154:; /* --- block --- */
    /* 00940154  jmp 0x940161 */
    goto L_00940161;
L_00940156:; /* --- block --- */
    /* 00940156  mov eax, dword ptr [ebp - 0x1c] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 00940159  sub eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0094015b  mov ecx, dword ptr [esi + 0x38] */
    c->ecx = (uint32_t)(MR32(c->esi+0x38u));
    /* 0094015e  mov dword ptr [ebp - 0x2c], ecx */
    MR32(c->ebp+0xffffffd4u) = (c->ecx);
    /* 00940161  mov dword ptr [ebp - 0x10], ecx */
    MR32(c->ebp+0xfffffff0u) = (c->ecx);
    /* 00940164  mov ecx, dword ptr [ebp - 0x14] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 00940167  cmp dword ptr [ebp - 0x10], ecx */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0094016a  jbe 0x94016f */
    if(CC_BE) goto L_0094016f;
    goto L_0094016c;
L_00940161:; /* --- block --- */
    /* 00940161  mov dword ptr [ebp - 0x10], ecx */
    MR32(c->ebp+0xfffffff0u) = (c->ecx);
    /* 00940164  mov ecx, dword ptr [ebp - 0x14] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 00940167  cmp dword ptr [ebp - 0x10], ecx */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0094016a  jbe 0x94016f */
    if(CC_BE) goto L_0094016f;
    goto L_0094016c;
L_00940164:; /* --- block --- */
    /* 00940164  mov ecx, dword ptr [ebp - 0x14] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 00940167  cmp dword ptr [ebp - 0x10], ecx */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x09u); }
    /* 0094016a  jbe 0x94016f */
    if(CC_BE) goto L_0094016f;
    goto L_0094016c;
L_0094016c:; /* --- block --- */
    /* 0094016c  mov dword ptr [ebp - 0x10], ecx */
    MR32(c->ebp+0xfffffff0u) = (c->ecx);
    /* 0094016f  sub ecx, dword ptr [ebp - 0x10] */
    { uint32_t _a=c->ecx,_b=MR32(c->ebp+0xfffffff0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 00940172  mov dword ptr [ebp - 0x14], ecx */
    MR32(c->ebp+0xffffffecu) = (c->ecx);
    /* 00940175  mov ecx, dword ptr [ebp - 0x2c] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffd4u));
    /* 00940178  sub ecx, dword ptr [ebp - 0x10] */
    { uint32_t _a=c->ecx,_b=MR32(c->ebp+0xfffffff0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0094017b  mov dword ptr [esi + 0x38], ecx */
    MR32(c->esi+0x38u) = (c->ecx);
    /* 0094017e  mov edx, dword ptr [ebp - 0x1c] */
    c->edx = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 00940181  mov cl, byte ptr [eax] */
    c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 00940183  inc dword ptr [ebp - 0x1c] */
    { uint32_t _a=MR32(c->ebp+0xffffffe4u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xffffffe4u) = (_r); }
    /* 00940186  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 00940187  dec dword ptr [ebp - 0x10] */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x08u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff0u) = (_r); }
    /* 0094018a  mov byte ptr [edx], cl */
    MR8(c->edx) = ((uint8_t)c->ecx);
    /* 0094018c  jne 0x94017e */
    if(CC_NE) goto L_0094017e;
    goto L_0094018e;
L_0094016f:; /* --- block --- */
    /* 0094016f  sub ecx, dword ptr [ebp - 0x10] */
    { uint32_t _a=c->ecx,_b=MR32(c->ebp+0xfffffff0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 00940172  mov dword ptr [ebp - 0x14], ecx */
    MR32(c->ebp+0xffffffecu) = (c->ecx);
    /* 00940175  mov ecx, dword ptr [ebp - 0x2c] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffd4u));
    /* 00940178  sub ecx, dword ptr [ebp - 0x10] */
    { uint32_t _a=c->ecx,_b=MR32(c->ebp+0xfffffff0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0094017b  mov dword ptr [esi + 0x38], ecx */
    MR32(c->esi+0x38u) = (c->ecx);
    /* 0094017e  mov edx, dword ptr [ebp - 0x1c] */
    c->edx = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 00940181  mov cl, byte ptr [eax] */
    c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 00940183  inc dword ptr [ebp - 0x1c] */
    { uint32_t _a=MR32(c->ebp+0xffffffe4u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xffffffe4u) = (_r); }
    /* 00940186  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 00940187  dec dword ptr [ebp - 0x10] */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x08u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff0u) = (_r); }
    /* 0094018a  mov byte ptr [edx], cl */
    MR8(c->edx) = ((uint8_t)c->ecx);
    /* 0094018c  jne 0x94017e */
    if(CC_NE) goto L_0094017e;
    goto L_0094018e;
L_0094017e:; /* --- block --- */
    /* 0094017e  mov edx, dword ptr [ebp - 0x1c] */
    c->edx = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 00940181  mov cl, byte ptr [eax] */
    c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 00940183  inc dword ptr [ebp - 0x1c] */
    { uint32_t _a=MR32(c->ebp+0xffffffe4u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xffffffe4u) = (_r); }
    /* 00940186  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 00940187  dec dword ptr [ebp - 0x10] */
    { uint32_t _a=MR32(c->ebp+0xfffffff0u),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x08u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff0u) = (_r); }
    /* 0094018a  mov byte ptr [edx], cl */
    MR8(c->edx) = ((uint8_t)c->ecx);
    /* 0094018c  jne 0x94017e */
    if(CC_NE) goto L_0094017e;
    goto L_0094018e;
L_0094018e:; /* --- block --- */
    /* 0094018e  cmp dword ptr [esi + 0x38], 0 */
    { uint32_t _a=MR32(c->esi+0x38u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940192  jne 0x9402b6 */
    if(CC_NE) goto L_009402b6;
    goto L_00940198;
L_00940198:; /* --- block --- */
    /* 00940198  jmp 0x9401b2 */
    goto L_009401b2;
L_0094019a:; /* --- block --- */
    /* 0094019a  cmp dword ptr [ebp - 0x14], 0 */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094019e  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_009401a4;
L_009401a4:; /* --- block --- */
    /* 009401a4  mov ecx, dword ptr [ebp - 0x1c] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 009401a7  mov al, byte ptr [esi + 0x38] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->esi+0x38u))&0xffu);
    /* 009401aa  inc dword ptr [ebp - 0x1c] */
    { uint32_t _a=MR32(c->ebp+0xffffffe4u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xffffffe4u) = (_r); }
    /* 009401ad  dec dword ptr [ebp - 0x14] */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xffffffecu) = (_r); }
    /* 009401b0  mov byte ptr [ecx], al */
    MR8(c->ecx) = ((uint8_t)c->eax);
    /* 009401b2  mov dword ptr [esi], 0x12 */
    MR32(c->esi) = (0x12u);
    /* 009401b8  jmp 0x9402b6 */
    goto L_009402b6;
L_009401b2:; /* --- block --- */
    /* 009401b2  mov dword ptr [esi], 0x12 */
    MR32(c->esi) = (0x12u);
    /* 009401b8  jmp 0x9402b6 */
    goto L_009402b6;
L_009401bd:; /* --- block --- */
    /* 009401bd  cmp dword ptr [esi + 8], 0 */
    { uint32_t _a=MR32(c->esi+0x8u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 009401c1  je 0x940269 */
    if(CC_E) goto L_00940269;
    goto L_009401c7;
L_009401c7:; /* --- block --- */
    /* 009401c7  jmp 0x9401e8 */
    goto L_009401e8;
L_009401c9:; /* --- block --- */
    /* 009401c9  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 009401cd  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_009401d3;
L_009401d3:; /* --- block --- */
    /* 009401d3  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 009401d6  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 009401d9  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 009401dc  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 009401de  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 009401e0  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 009401e2  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 009401e5  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 009401e8  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 009401eb  jb 0x9401c9 */
    if(CC_B) goto L_009401c9;
    goto L_009401ed;
L_009401e8:; /* --- block --- */
    /* 009401e8  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 009401eb  jb 0x9401c9 */
    if(CC_B) goto L_009401c9;
    goto L_009401ed;
L_009401ed:; /* --- block --- */
    /* 009401ed  sub edx, dword ptr [ebp - 0x14] */
    { uint32_t _a=c->edx,_b=MR32(c->ebp+0xffffffecu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009401f0  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 009401f3  add dword ptr [eax + 0x14], edx */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->eax+0x14u) = (_r); }
    /* 009401f6  add dword ptr [esi + 0x18], edx */
    { uint32_t _a=MR32(c->esi+0x18u),_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->esi+0x18u) = (_r); }
    /* 009401f9  mov dword ptr [ebp - 0x20], edx */
    MR32(c->ebp+0xffffffe0u) = (c->edx);
    /* 009401fc  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x08u); }
    /* 009401fe  je 0x940225 */
    if(CC_E) goto L_00940225;
    goto L_00940200;
L_00940200:; /* --- block --- */
    /* 00940200  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 00940203  push edx */
    PUSH32(c->edx);
    /* 00940204  mov edx, dword ptr [ebp - 0x1c] */
    c->edx = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 00940207  sub edx, dword ptr [ebp - 0x20] */
    { uint32_t _a=c->edx,_b=MR32(c->ebp+0xffffffe0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 0094020a  cmp dword ptr [esi + 0x10], 0 */
    { uint32_t _a=MR32(c->esi+0x10u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094020e  je 0x940217 */
    if(CC_E) goto L_00940217;
    goto L_00940210;
L_00940210:; /* --- block --- */
    /* 00940210  call 0x942247 */
    PUSH32(0x940215u); sub_00942247(c);
    /* 00940215  jmp 0x94021c */
    goto L_0094021c;
L_00940217:; /* --- block --- */
    /* 00940217  call 0x942b5b */
    PUSH32(0x94021cu); sub_00942b5b(c);
    /* 0094021c  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0094021f  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 00940222  mov dword ptr [ecx + 0x30], eax */
    MR32(c->ecx+0x30u) = (c->eax);
    /* 00940225  cmp dword ptr [esi + 0x10], 0 */
    { uint32_t _a=MR32(c->esi+0x10u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940229  mov eax, dword ptr [ebp - 0x14] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 0094022c  mov dword ptr [ebp - 0x20], eax */
    MR32(c->ebp+0xffffffe0u) = (c->eax);
    /* 0094022f  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 00940231  jne 0x940254 */
    if(CC_NE) goto L_00940254;
    goto L_00940233;
L_0094021c:; /* --- block --- */
    /* 0094021c  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0094021f  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 00940222  mov dword ptr [ecx + 0x30], eax */
    MR32(c->ecx+0x30u) = (c->eax);
    /* 00940225  cmp dword ptr [esi + 0x10], 0 */
    { uint32_t _a=MR32(c->esi+0x10u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940229  mov eax, dword ptr [ebp - 0x14] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 0094022c  mov dword ptr [ebp - 0x20], eax */
    MR32(c->ebp+0xffffffe0u) = (c->eax);
    /* 0094022f  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 00940231  jne 0x940254 */
    if(CC_NE) goto L_00940254;
    goto L_00940233;
L_00940225:; /* --- block --- */
    /* 00940225  cmp dword ptr [esi + 0x10], 0 */
    { uint32_t _a=MR32(c->esi+0x10u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940229  mov eax, dword ptr [ebp - 0x14] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 0094022c  mov dword ptr [ebp - 0x20], eax */
    MR32(c->ebp+0xffffffe0u) = (c->eax);
    /* 0094022f  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 00940231  jne 0x940254 */
    if(CC_NE) goto L_00940254;
    goto L_00940233;
L_00940233:; /* --- block --- */
    /* 00940233  mov ecx, 0xff00 */
    c->ecx = (uint32_t)(0xff00u);
    /* 00940238  and eax, ecx */
    { uint32_t _r=(c->eax) & (c->ecx); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0094023a  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 0094023c  shl edx, 0x10 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 0094023f  add eax, edx */
    { uint32_t _a=c->eax,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00940241  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 00940243  shr edx, 8 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 00940246  and edx, ecx */
    { uint32_t _r=(c->edx) & (c->ecx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 00940248  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 0094024b  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0094024d  add eax, edx */
    { uint32_t _a=c->eax,_b=c->edx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0094024f  shr ecx, 0x18 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 00940252  add eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00940254  cmp eax, dword ptr [esi + 0x14] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x14u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940257  je 0x940265 */
    if(CC_E) goto L_00940265;
    goto L_00940259;
L_00940254:; /* --- block --- */
    /* 00940254  cmp eax, dword ptr [esi + 0x14] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0x14u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940257  je 0x940265 */
    if(CC_E) goto L_00940265;
    goto L_00940259;
L_00940259:; /* --- block --- */
    /* 00940259  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0094025c  mov dword ptr [eax + 0x18], 0x1138478 */
    MR32(c->eax+0x18u) = (0x1138478u);
    /* 00940263  jmp 0x9402b0 */
    goto L_009402b0;
L_00940265:; /* --- block --- */
    /* 00940265  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 00940267  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 00940269  mov dword ptr [esi], 0x19 */
    MR32(c->esi) = (0x19u);
    /* 0094026f  cmp dword ptr [esi + 8], 0 */
    { uint32_t _a=MR32(c->esi+0x8u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940273  je 0x9402f1 */
    if(CC_E) goto L_009402f1;
    goto L_00940275;
L_00940269:; /* --- block --- */
    /* 00940269  mov dword ptr [esi], 0x19 */
    MR32(c->esi) = (0x19u);
    /* 0094026f  cmp dword ptr [esi + 8], 0 */
    { uint32_t _a=MR32(c->esi+0x8u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940273  je 0x9402f1 */
    if(CC_E) goto L_009402f1;
    goto L_00940275;
L_0094026f:; /* --- block --- */
    /* 0094026f  cmp dword ptr [esi + 8], 0 */
    { uint32_t _a=MR32(c->esi+0x8u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940273  je 0x9402f1 */
    if(CC_E) goto L_009402f1;
    goto L_00940275;
L_00940275:; /* --- block --- */
    /* 00940275  cmp dword ptr [esi + 0x10], 0 */
    { uint32_t _a=MR32(c->esi+0x10u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940279  je 0x9402f1 */
    if(CC_E) goto L_009402f1;
    goto L_0094027b;
L_0094027b:; /* --- block --- */
    /* 0094027b  jmp 0x94029c */
    goto L_0094029c;
L_0094027d:; /* --- block --- */
    /* 0094027d  cmp dword ptr [ebp - 4], 0 */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940281  je 0x940307 */
    if(CC_E) goto L_00940307;
    goto L_00940287;
L_00940287:; /* --- block --- */
    /* 00940287  mov eax, dword ptr [ebp - 8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 0094028a  movzx eax, byte ptr [eax] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax)));
    /* 0094028d  dec dword ptr [ebp - 4] */
    { uint32_t _a=MR32(c->ebp+0xfffffffcu),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00940290  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 00940292  shl eax, cl */
    { uint32_t _v=c->eax & 0xffffffffu, _s=((uint8_t)c->ecx)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 00940294  add ebx, eax */
    { uint32_t _a=c->ebx,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 00940296  inc dword ptr [ebp - 8] */
    { uint32_t _a=MR32(c->ebp+0xfffffff8u),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xfffffff8u) = (_r); }
    /* 00940299  add edi, 8 */
    { uint32_t _a=c->edi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0094029c  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0094029f  jb 0x94027d */
    if(CC_B) goto L_0094027d;
    goto L_009402a1;
L_0094029c:; /* --- block --- */
    /* 0094029c  cmp edi, 0x20 */
    { uint32_t _a=c->edi,_b=0x20u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0094029f  jb 0x94027d */
    if(CC_B) goto L_0094027d;
    goto L_009402a1;
L_009402a1:; /* --- block --- */
    /* 009402a1  cmp ebx, dword ptr [esi + 0x18] */
    { uint32_t _a=c->ebx,_b=MR32(c->esi+0x18u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 009402a4  je 0x9402ed */
    if(CC_E) goto L_009402ed;
    goto L_009402a6;
L_009402a6:; /* --- block --- */
    /* 009402a6  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 009402a9  mov dword ptr [eax + 0x18], 0x1138490 */
    MR32(c->eax+0x18u) = (0x1138490u);
    /* 009402b0  mov dword ptr [esi], 0x1b */
    MR32(c->esi) = (0x1bu);
    /* 009402b6  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 009402b8  cmp eax, 0x1c */
    { uint32_t _a=c->eax,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 009402bb  jbe 0x93f43d */
    if(CC_BE) goto L_0093f43d;
    goto L_009402c1;
L_009402b0:; /* --- block --- */
    /* 009402b0  mov dword ptr [esi], 0x1b */
    MR32(c->esi) = (0x1bu);
    /* 009402b6  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 009402b8  cmp eax, 0x1c */
    { uint32_t _a=c->eax,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 009402bb  jbe 0x93f43d */
    if(CC_BE) goto L_0093f43d;
    goto L_009402c1;
L_009402b6:; /* --- block --- */
    /* 009402b6  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 009402b8  cmp eax, 0x1c */
    { uint32_t _a=c->eax,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 009402bb  jbe 0x93f43d */
    if(CC_BE) goto L_0093f43d;
    goto L_009402c1;
L_009402c1:; /* --- block --- */
    /* 009402c1  jmp 0x93f435 */
    goto L_0093f435;
L_009402c6:; /* --- block --- */
    /* 009402c6  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 009402c9  mov ecx, dword ptr [ebp - 0x1c] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 009402cc  mov dword ptr [eax + 0xc], ecx */
    MR32(c->eax+0xcu) = (c->ecx);
    /* 009402cf  mov ecx, dword ptr [ebp - 0x14] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 009402d2  mov dword ptr [eax + 0x10], ecx */
    MR32(c->eax+0x10u) = (c->ecx);
    /* 009402d5  mov ecx, dword ptr [ebp - 8] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 009402d8  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 009402da  mov ecx, dword ptr [ebp - 4] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffffcu));
    /* 009402dd  mov dword ptr [eax + 4], ecx */
    MR32(c->eax+0x4u) = (c->ecx);
    /* 009402e0  mov dword ptr [esi + 0x30], ebx */
    MR32(c->esi+0x30u) = (c->ebx);
    /* 009402e3  mov dword ptr [esi + 0x34], edi */
    MR32(c->esi+0x34u) = (c->edi);
    /* 009402e6  push 2 */
    PUSH32(0x2u);
    /* 009402e8  jmp 0x93f437 */
    goto L_0093f437;
L_009402ed:; /* --- block --- */
    /* 009402ed  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 009402ef  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 009402f1  mov dword ptr [esi], 0x1a */
    MR32(c->esi) = (0x1au);
    /* 009402f7  mov dword ptr [ebp - 0x28], 1 */
    MR32(c->ebp+0xffffffd8u) = (0x1u);
    /* 009402fe  jmp 0x940307 */
    goto L_00940307;
L_009402f1:; /* --- block --- */
    /* 009402f1  mov dword ptr [esi], 0x1a */
    MR32(c->esi) = (0x1au);
    /* 009402f7  mov dword ptr [ebp - 0x28], 1 */
    MR32(c->ebp+0xffffffd8u) = (0x1u);
    /* 009402fe  jmp 0x940307 */
    goto L_00940307;
L_009402f7:; /* --- block --- */
    /* 009402f7  mov dword ptr [ebp - 0x28], 1 */
    MR32(c->ebp+0xffffffd8u) = (0x1u);
    /* 009402fe  jmp 0x940307 */
    goto L_00940307;
L_00940300:; /* --- block --- */
    /* 00940300  mov dword ptr [ebp - 0x28], 0xfffffffd */
    MR32(c->ebp+0xffffffd8u) = (0xfffffffdu);
    /* 00940307  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0094030a  mov ecx, dword ptr [ebp - 0x1c] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 0094030d  mov dword ptr [eax + 0xc], ecx */
    MR32(c->eax+0xcu) = (c->ecx);
    /* 00940310  mov ecx, dword ptr [ebp - 0x14] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 00940313  mov dword ptr [eax + 0x10], ecx */
    MR32(c->eax+0x10u) = (c->ecx);
    /* 00940316  mov ecx, dword ptr [ebp - 8] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 00940319  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 0094031b  mov ecx, dword ptr [ebp - 4] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffffcu));
    /* 0094031e  mov dword ptr [eax + 4], ecx */
    MR32(c->eax+0x4u) = (c->ecx);
    /* 00940321  cmp dword ptr [esi + 0x20], 0 */
    { uint32_t _a=MR32(c->esi+0x20u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00940325  mov dword ptr [esi + 0x30], ebx */
    MR32(c->esi+0x30u) = (c->ebx);
    /* 00940328  mov dword ptr [esi + 0x34], edi */
    MR32(c->esi+0x34u) = (c->edi);
    /* 0094032b  jne 0x94033d */
    if(CC_NE) goto L_0094033d;
    goto L_0094032d;
L_00940307:; /* --- block --- */
    /* 00940307  mov eax, dword ptr [ebp - 0xc] */
    c->eax = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0094030a  mov ecx, dword ptr [ebp - 0x1c] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffe4u));
    /* 0094030d  mov dword ptr [eax + 0xc], ecx */
    MR32(c->eax+0xcu) = (c->ecx);
    /* 00940310  mov ecx, dword ptr [ebp - 0x14] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffecu));
    /* 00940313  mov dword ptr [eax + 0x10], ecx */
    MR32(c->eax+0x10u) = (c->ecx);
    /* 00940316  mov ecx, dword ptr [ebp - 8] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff8u));
    /* 00940319  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 0094031b  mov ecx, dword ptr [ebp - 4] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffffcu));
    /* 0094031e  mov dword ptr [eax + 4], ecx */
    MR32(c->eax+0x4u) = (c->ecx);
    /* 00940321  cmp dword ptr [esi + 0x20], 0 */
    { uint32_t _a=MR32(c->esi+0x20u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00940325  mov dword ptr [esi + 0x30], ebx */
    MR32(c->esi+0x30u) = (c->ebx);
    /* 00940328  mov dword ptr [esi + 0x34], edi */
    MR32(c->esi+0x34u) = (c->edi);
    /* 0094032b  jne 0x94033d */
    if(CC_NE) goto L_0094033d;
    goto L_0094032d;
L_0094032d:; /* --- block --- */
    /* 0094032d  cmp dword ptr [esi], 0x18 */
    { uint32_t _a=MR32(c->esi),_b=0x18u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x30u); }
    /* 00940330  jge 0x940359 */
    if(CC_GE) goto L_00940359;
    goto L_00940332;
L_00940332:; /* --- block --- */
    /* 00940332  mov eax, dword ptr [ebp - 0x20] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffe0u));
    /* 00940335  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 00940338  cmp eax, dword ptr [ecx + 0x10] */
    { uint32_t _a=c->eax,_b=MR32(c->ecx+0x10u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094033b  je 0x940359 */
    if(CC_E) goto L_00940359;
    goto L_0094033d;
L_0094033d:; /* --- block --- */
    /* 0094033d  mov eax, dword ptr [ebp - 0x20] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffe0u));
    /* 00940340  mov edi, dword ptr [ebp - 0xc] */
    c->edi = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 00940343  call 0x93f2fb */
    PUSH32(0x940348u); sub_0093f2fb(c);
    /* 00940348  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0094034a  je 0x940359 */
    if(CC_E) goto L_00940359;
    goto L_0094034c;
L_0094034c:; /* --- block --- */
    /* 0094034c  mov dword ptr [esi], 0x1c */
    MR32(c->esi) = (0x1cu);
    /* 00940352  push -4 */
    PUSH32(0xfffffffcu);
    /* 00940354  jmp 0x93f437 */
    goto L_0093f437;
L_00940352:; /* --- block --- */
    /* 00940352  push -4 */
    PUSH32(0xfffffffcu);
    /* 00940354  jmp 0x93f437 */
    goto L_0093f437;
L_00940359:; /* --- block --- */
    /* 00940359  mov edi, dword ptr [ebp - 0xc] */
    c->edi = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0094035c  mov eax, dword ptr [ebp - 0x30] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffd0u));
    /* 0094035f  sub eax, dword ptr [edi + 4] */
    { uint32_t _a=c->eax,_b=MR32(c->edi+0x4u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00940362  mov ebx, dword ptr [ebp - 0x20] */
    c->ebx = (uint32_t)(MR32(c->ebp+0xffffffe0u));
    /* 00940365  sub ebx, dword ptr [edi + 0x10] */
    { uint32_t _a=c->ebx,_b=MR32(c->edi+0x10u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 00940368  add dword ptr [edi + 8], eax */
    { uint32_t _a=MR32(c->edi+0x8u),_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->edi+0x8u) = (_r); }
    /* 0094036b  add dword ptr [edi + 0x14], ebx */
    { uint32_t _a=MR32(c->edi+0x14u),_b=c->ebx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->edi+0x14u) = (_r); }
    /* 0094036e  add dword ptr [esi + 0x18], ebx */
    { uint32_t _a=MR32(c->esi+0x18u),_b=c->ebx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); MR32(c->esi+0x18u) = (_r); }
    /* 00940371  cmp dword ptr [esi + 8], 0 */
    { uint32_t _a=MR32(c->esi+0x8u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00940375  mov dword ptr [ebp - 0x30], eax */
    MR32(c->ebp+0xffffffd0u) = (c->eax);
    /* 00940378  je 0x9403a2 */
    if(CC_E) goto L_009403a2;
    goto L_0094037a;
L_0094037a:; /* --- block --- */
    /* 0094037a  test ebx, ebx */
    { uint32_t _r=c->ebx & c->ebx; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0094037c  je 0x9403a2 */
    if(CC_E) goto L_009403a2;
    goto L_0094037e;
L_0094037e:; /* --- block --- */
    /* 0094037e  mov edx, dword ptr [edi + 0xc] */
    c->edx = (uint32_t)(MR32(c->edi+0xcu));
    /* 00940381  mov ecx, dword ptr [esi + 0x14] */
    c->ecx = (uint32_t)(MR32(c->esi+0x14u));
    /* 00940384  sub edx, ebx */
    { uint32_t _a=c->edx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 00940386  cmp dword ptr [esi + 0x10], 0 */
    { uint32_t _a=MR32(c->esi+0x10u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094038a  push ebx */
    PUSH32(c->ebx);
    /* 0094038b  je 0x940394 */
    if(CC_E) goto L_00940394;
    goto L_0094038d;
L_0094038d:; /* --- block --- */
    /* 0094038d  call 0x942247 */
    PUSH32(0x940392u); sub_00942247(c);
    /* 00940392  jmp 0x940399 */
    goto L_00940399;
L_00940394:; /* --- block --- */
    /* 00940394  call 0x942b5b */
    PUSH32(0x940399u); sub_00942b5b(c);
    /* 00940399  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0094039c  mov dword ptr [edi + 0x30], eax */
    MR32(c->edi+0x30u) = (c->eax);
    /* 0094039f  mov eax, dword ptr [ebp - 0x30] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffd0u));
    /* 009403a2  cmp dword ptr [esi], 0xb */
    { uint32_t _a=MR32(c->esi),_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 009403a5  jne 0x9403ae */
    if(CC_NE) goto L_009403ae;
    goto L_009403a7;
L_00940399:; /* --- block --- */
    /* 00940399  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0094039c  mov dword ptr [edi + 0x30], eax */
    MR32(c->edi+0x30u) = (c->eax);
    /* 0094039f  mov eax, dword ptr [ebp - 0x30] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffd0u));
    /* 009403a2  cmp dword ptr [esi], 0xb */
    { uint32_t _a=MR32(c->esi),_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 009403a5  jne 0x9403ae */
    if(CC_NE) goto L_009403ae;
    goto L_009403a7;
L_009403a2:; /* --- block --- */
    /* 009403a2  cmp dword ptr [esi], 0xb */
    { uint32_t _a=MR32(c->esi),_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 009403a5  jne 0x9403ae */
    if(CC_NE) goto L_009403ae;
    goto L_009403a7;
L_009403a7:; /* --- block --- */
    /* 009403a7  mov ecx, 0x80 */
    c->ecx = (uint32_t)(0x80u);
    /* 009403ac  jmp 0x9403b0 */
    goto L_009403b0;
L_009403ae:; /* --- block --- */
    /* 009403ae  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 009403b0  mov edx, dword ptr [esi + 4] */
    c->edx = (uint32_t)(MR32(c->esi+0x4u));
    /* 009403b3  neg edx */
    { uint32_t _a=c->edx,_r=(uint32_t)0-_a; FLAGS_SUB_M((uint32_t)0,_a,_r,32,0x01u); c->edx = (uint32_t)(_r); }
    /* 009403b5  sbb edx, edx */
    { uint32_t _ci=c->cf&1u,_a=c->edx,_b=c->edx,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009403b7  and edx, 0x40 */
    { uint32_t _r=(c->edx) & (0x40u); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009403ba  add edx, dword ptr [esi + 0x34] */
    { uint32_t _a=c->edx,_b=MR32(c->esi+0x34u),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009403bd  add edx, ecx */
    { uint32_t _a=c->edx,_b=c->ecx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009403bf  mov dword ptr [edi + 0x2c], edx */
    MR32(c->edi+0x2cu) = (c->edx);
    /* 009403c2  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 009403c4  jne 0x9403ca */
    if(CC_NE) goto L_009403ca;
    goto L_009403c6;
L_009403b0:; /* --- block --- */
    /* 009403b0  mov edx, dword ptr [esi + 4] */
    c->edx = (uint32_t)(MR32(c->esi+0x4u));
    /* 009403b3  neg edx */
    { uint32_t _a=c->edx,_r=(uint32_t)0-_a; FLAGS_SUB_M((uint32_t)0,_a,_r,32,0x01u); c->edx = (uint32_t)(_r); }
    /* 009403b5  sbb edx, edx */
    { uint32_t _ci=c->cf&1u,_a=c->edx,_b=c->edx,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009403b7  and edx, 0x40 */
    { uint32_t _r=(c->edx) & (0x40u); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009403ba  add edx, dword ptr [esi + 0x34] */
    { uint32_t _a=c->edx,_b=MR32(c->esi+0x34u),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009403bd  add edx, ecx */
    { uint32_t _a=c->edx,_b=c->ecx,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009403bf  mov dword ptr [edi + 0x2c], edx */
    MR32(c->edi+0x2cu) = (c->edx);
    /* 009403c2  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 009403c4  jne 0x9403ca */
    if(CC_NE) goto L_009403ca;
    goto L_009403c6;
L_009403c6:; /* --- block --- */
    /* 009403c6  test ebx, ebx */
    { uint32_t _r=c->ebx & c->ebx; FLAGS_LOG_M(_r,32,0x08u); }
    /* 009403c8  je 0x9403d0 */
    if(CC_E) goto L_009403d0;
    goto L_009403ca;
L_009403ca:; /* --- block --- */
    /* 009403ca  cmp dword ptr [ebp - 0x34], 4 */
    { uint32_t _a=MR32(c->ebp+0xffffffccu),_b=0x4u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 009403ce  jne 0x9403dd */
    if(CC_NE) goto L_009403dd;
    goto L_009403d0;
L_009403d0:; /* --- block --- */
    /* 009403d0  cmp dword ptr [ebp - 0x28], 0 */
    { uint32_t _a=MR32(c->ebp+0xffffffd8u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 009403d4  jne 0x9403dd */
    if(CC_NE) goto L_009403dd;
    goto L_009403d6;
L_009403d6:; /* --- block --- */
    /* 009403d6  mov dword ptr [ebp - 0x28], 0xfffffffb */
    MR32(c->ebp+0xffffffd8u) = (0xfffffffbu);
    /* 009403dd  mov eax, dword ptr [ebp - 0x28] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffd8u));
    /* 009403e0  jmp 0x93f438 */
    goto L_0093f438;
L_009403dd:; /* --- block --- */
    /* 009403dd  mov eax, dword ptr [ebp - 0x28] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffd8u));
    /* 009403e0  jmp 0x93f438 */
    goto L_0093f438;
}
