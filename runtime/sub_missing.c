/* GERADO por tools/lift_missing.py — NÃO editar à mão.
 *
 * Funções alcançadas só por vtable (o exe não tem .reloc, então o genall
 * não as descobre).  Lista de origem: MISSFILE de uma rodada medida.
 * missing_install() registra cada corpo em g_dtab (dispatch_patch). */
#include "cpu.h"
#include "decls.h"
#include <math.h>
void dispatch_indirect(CPU*,uint32_t);
void dispatch_tail(CPU*);
void cpuid_shim(CPU*);
uint64_t rdtsc_shim(void);
void dispatch_patch(uint32_t, void (*)(struct CPU*));
void sub_00401046(CPU *c);
void sub_004010d2(CPU *c);
void sub_0040329c(CPU *c);
void sub_004067a3(CPU *c);
void sub_00406c04(CPU *c);
void sub_0044ea40(CPU *c);
void sub_0044ea9a(CPU *c);
void sub_00464120(CPU *c);
void sub_00465d6f(CPU *c);
void sub_0046659c(CPU *c);
void sub_004665a9(CPU *c);
void sub_004665ec(CPU *c);
void sub_00469c37(CPU *c);
void sub_0046ceab(CPU *c);
void sub_0047f4ac(CPU *c);
void sub_00490f74(CPU *c);
void sub_0049155b(CPU *c);
void sub_0049293f(CPU *c);
void sub_00492989(CPU *c);
void sub_004929d6(CPU *c);
void sub_0049332d(CPU *c);
void sub_00493988(CPU *c);
void sub_004946c3(CPU *c);
void sub_004947ba(CPU *c);
void sub_00496a01(CPU *c);
void sub_004b8dfc(CPU *c);
void sub_004bc8b7(CPU *c);
void sub_004e97e4(CPU *c);
void sub_004f0580(CPU *c);
void sub_004f0dfa(CPU *c);
void sub_004f0ee5(CPU *c);
void sub_004f1150(CPU *c);
void sub_004f2565(CPU *c);
void sub_004f2d53(CPU *c);
void sub_004f3073(CPU *c);
void sub_005014d3(CPU *c);
void sub_00501cd9(CPU *c);
void sub_00501d0b(CPU *c);
void sub_0050e7ad(CPU *c);
void sub_0050fdd4(CPU *c);
void sub_005182d1(CPU *c);
void sub_0059f356(CPU *c);
void sub_0059f53a(CPU *c);
void sub_0065b65b(CPU *c);
void sub_006632ae(CPU *c);
void sub_00665326(CPU *c);
void sub_006b3652(CPU *c);
void sub_006bf11c(CPU *c);
void sub_0082c2b9(CPU *c);
void sub_0082cdc9(CPU *c);
void sub_0082d271(CPU *c);
void sub_00859640(CPU *c);
void sub_00864982(CPU *c);
void sub_00864e67(CPU *c);
void sub_0086527b(CPU *c);
void sub_008a703f(CPU *c);
void sub_008a7b9a(CPU *c);
void sub_008adf27(CPU *c);
void sub_008adf90(CPU *c);
void sub_008adfff(CPU *c);
void sub_008ae013(CPU *c);
void sub_008ae610(CPU *c);
void sub_008ae82a(CPU *c);
void sub_008b0ef5(CPU *c);
void sub_008b183e(CPU *c);
void sub_008b7bdc(CPU *c);
void sub_008b9950(CPU *c);
void sub_008bb13b(CPU *c);
void sub_008bb568(CPU *c);
void sub_008bbea8(CPU *c);
void sub_008c2339(CPU *c);
void sub_008c2345(CPU *c);
void sub_008c2351(CPU *c);
void sub_008c235d(CPU *c);
void sub_008c2366(CPU *c);
void sub_008c2378(CPU *c);
void sub_008c238a(CPU *c);
void sub_008c239a(CPU *c);
void sub_008c2788(CPU *c);
void sub_008c2836(CPU *c);
void sub_008c2866(CPU *c);
void sub_008c289f(CPU *c);
void sub_008c2c6e(CPU *c);
void sub_008c2c8f(CPU *c);
void sub_008c2c94(CPU *c);
void sub_008ca2fd(CPU *c);
void sub_008cadb9(CPU *c);
void sub_008cb4d2(CPU *c);
void sub_008cb4df(CPU *c);
void sub_008cb50d(CPU *c);
void sub_008cb50e(CPU *c);
void sub_008cb511(CPU *c);
void sub_008cb526(CPU *c);
void sub_008cb52a(CPU *c);
void sub_008cb52e(CPU *c);
void sub_008cb543(CPU *c);
void sub_008cb547(CPU *c);
void sub_008cb8da(CPU *c);
void sub_008cbdd2(CPU *c);
void sub_008cdbc0(CPU *c);
void sub_008d2719(CPU *c);
void sub_008e6efc(CPU *c);
void sub_008e6f4d(CPU *c);
void sub_008e9ee9(CPU *c);
void sub_008f7501(CPU *c);
void sub_008f750b(CPU *c);
void sub_008f75aa(CPU *c);
void sub_008f7702(CPU *c);
void sub_008f772e(CPU *c);
void sub_008f7a67(CPU *c);
void sub_008f8167(CPU *c);
void sub_008f84a5(CPU *c);
void sub_008f8b0e(CPU *c);
void sub_008f8b6c(CPU *c);
void sub_008f97b8(CPU *c);
void sub_008f9ecd(CPU *c);
void sub_008f9edd(CPU *c);
void sub_008fad9d(CPU *c);
void sub_008fadc4(CPU *c);
void sub_008fc0b0(CPU *c);
void sub_008fe511(CPU *c);
void sub_008fe6cf(CPU *c);
void sub_008fec81(CPU *c);
void sub_0090a210(CPU *c);
void sub_0090a595(CPU *c);
void sub_0090a599(CPU *c);
void sub_0090a5a1(CPU *c);
void sub_0090a5a9(CPU *c);
void sub_0090a5ad(CPU *c);
void sub_0090a5b1(CPU *c);
void sub_0090a5b8(CPU *c);
void sub_0090a612(CPU *c);
void sub_0090a61a(CPU *c);
void sub_0090aa1d(CPU *c);
void sub_00945dbf(CPU *c);
void sub_00949b5c(CPU *c);
void sub_0094cdfb(CPU *c);
void sub_0098d5d9(CPU *c);
void sub_0098d5e4(CPU *c);
void sub_0098d6b0(CPU *c);
void sub_0098d6b8(CPU *c);
void sub_0098da7b(CPU *c);
void sub_0098e19a(CPU *c);
void sub_009a6277(CPU *c);
void sub_009c3e91(CPU *c);
void sub_009d14bd(CPU *c);
void sub_009f33bc(CPU *c);
void sub_009fb5fc(CPU *c);
void missing_install(void){
    dispatch_patch(0x004b8dfcu, sub_004b8dfc);
    dispatch_patch(0x004067a3u, sub_004067a3);
    dispatch_patch(0x008cb547u, sub_008cb547);
    dispatch_patch(0x008f8b6cu, sub_008f8b6c);
    dispatch_patch(0x008fe511u, sub_008fe511);
    dispatch_patch(0x008cb4d2u, sub_008cb4d2);
    dispatch_patch(0x008cb50du, sub_008cb50d);
    dispatch_patch(0x008cb50eu, sub_008cb50e);
    dispatch_patch(0x008cb511u, sub_008cb511);
    dispatch_patch(0x008cb526u, sub_008cb526);
    dispatch_patch(0x008cb52au, sub_008cb52a);
    dispatch_patch(0x008cb52eu, sub_008cb52e);
    dispatch_patch(0x008cb543u, sub_008cb543);
    dispatch_patch(0x008f75aau, sub_008f75aa);
    dispatch_patch(0x008f7702u, sub_008f7702);
    dispatch_patch(0x008f772eu, sub_008f772e);
    dispatch_patch(0x008f9ecdu, sub_008f9ecd);
    dispatch_patch(0x008f7501u, sub_008f7501);
    dispatch_patch(0x008f750bu, sub_008f750b);
    dispatch_patch(0x008fc0b0u, sub_008fc0b0);
    dispatch_patch(0x008f9eddu, sub_008f9edd);
    dispatch_patch(0x008b183eu, sub_008b183e);
    dispatch_patch(0x008b9950u, sub_008b9950);
    dispatch_patch(0x008f97b8u, sub_008f97b8);
    dispatch_patch(0x0049155bu, sub_0049155b);
    dispatch_patch(0x00490f74u, sub_00490f74);
    dispatch_patch(0x004947bau, sub_004947ba);
    dispatch_patch(0x0050fdd4u, sub_0050fdd4);
    dispatch_patch(0x0044ea40u, sub_0044ea40);
    dispatch_patch(0x0044ea9au, sub_0044ea9a);
    dispatch_patch(0x0082c2b9u, sub_0082c2b9);
    dispatch_patch(0x008b7bdcu, sub_008b7bdc);
    dispatch_patch(0x008e9ee9u, sub_008e9ee9);
    dispatch_patch(0x008c2339u, sub_008c2339);
    dispatch_patch(0x008c2345u, sub_008c2345);
    dispatch_patch(0x008c2351u, sub_008c2351);
    dispatch_patch(0x008c235du, sub_008c235d);
    dispatch_patch(0x008c2366u, sub_008c2366);
    dispatch_patch(0x008c2378u, sub_008c2378);
    dispatch_patch(0x008c238au, sub_008c238a);
    dispatch_patch(0x008c239au, sub_008c239a);
    dispatch_patch(0x008fec81u, sub_008fec81);
    dispatch_patch(0x0090a595u, sub_0090a595);
    dispatch_patch(0x0090a599u, sub_0090a599);
    dispatch_patch(0x0090a5a1u, sub_0090a5a1);
    dispatch_patch(0x0090a5a9u, sub_0090a5a9);
    dispatch_patch(0x0090a5adu, sub_0090a5ad);
    dispatch_patch(0x0090a5b1u, sub_0090a5b1);
    dispatch_patch(0x0090a5b8u, sub_0090a5b8);
    dispatch_patch(0x0090a612u, sub_0090a612);
    dispatch_patch(0x0090aa1du, sub_0090aa1d);
    dispatch_patch(0x004f0dfau, sub_004f0dfa);
    dispatch_patch(0x004f3073u, sub_004f3073);
    dispatch_patch(0x00945dbfu, sub_00945dbf);
    dispatch_patch(0x0094cdfbu, sub_0094cdfb);
    dispatch_patch(0x00949b5cu, sub_00949b5c);
    dispatch_patch(0x009d14bdu, sub_009d14bd);
    dispatch_patch(0x008e6f4du, sub_008e6f4d);
    dispatch_patch(0x008e6efcu, sub_008e6efc);
}

/* ===== sub_004b8dfc  (6 insns, 1 blocks) ===== */
void sub_004b8dfc(CPU *restrict c) {
    goto L_004b8dfc;
L_004b8dfc:; /* --- block --- */
    /* 004b8dfc  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 004b8dfe  cmp byte ptr [ecx + 0x325], al */
    { uint32_t _a=MR8(c->ecx+0x325u),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x0cu); }
    /* 004b8e04  movzx ecx, byte ptr [ecx + 0x324] */
    c->ecx = (uint32_t)((uint32_t)(MR8(c->ecx+0x324u)));
    /* 004b8e0b  sete al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_E) ? 1u : 0u)&0xffu);
    /* 004b8e0e  or eax, ecx */
    { uint32_t _r=(c->eax) | (c->ecx); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 004b8e10  ret  */
    POP32(c->eip); return;
}
/* ===== sub_004067a3  (62 insns, 13 blocks) ===== */
void sub_004067a3(CPU *restrict c) {
    goto L_004067a3;
L_004067a3:; /* --- block --- */
    /* 004067a3  push ebx */
    PUSH32(c->ebx);
    /* 004067a4  push esi */
    PUSH32(c->esi);
    /* 004067a5  mov ebx, edx */
    c->ebx = (uint32_t)(c->edx);
    /* 004067a7  cmp ebx, 3 */
    { uint32_t _a=c->ebx,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004067aa  push edi */
    PUSH32(c->edi);
    /* 004067ab  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 004067ad  jl 0x40680f */
    if(CC_L) goto L_0040680f;
    goto L_004067af;
L_004067af:; /* --- block --- */
    /* 004067af  movsx eax, byte ptr [esi] */
    c->eax = (uint32_t)((uint32_t)(int32_t)(int8_t)(MR8(c->esi)));
    /* 004067b2  mov edi, dword ptr [0x12b98c8] */
    c->edi = (uint32_t)(MR32(0x12b98c8u));
    /* 004067b8  push eax */
    PUSH32(c->eax);
    /* 004067b9  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x4067bbu); DISPATCH_CALL(c, _ct); }
    /* 004067bb  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004067bc  cmp eax, 0x50 */
    { uint32_t _a=c->eax,_b=0x50u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004067bf  jne 0x40680f */
    if(CC_NE) goto L_0040680f;
    goto L_004067c1;
L_004067c1:; /* --- block --- */
    /* 004067c1  movsx eax, byte ptr [esi + 1] */
    c->eax = (uint32_t)((uint32_t)(int32_t)(int8_t)(MR8(c->esi+0x1u)));
    /* 004067c5  push eax */
    PUSH32(c->eax);
    /* 004067c6  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x4067c8u); DISPATCH_CALL(c, _ct); }
    /* 004067c8  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004067c9  cmp eax, 0x42 */
    { uint32_t _a=c->eax,_b=0x42u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 004067cc  jne 0x40680f */
    if(CC_NE) goto L_0040680f;
    goto L_004067ce;
L_004067ce:; /* --- block --- */
    /* 004067ce  cmp byte ptr [esi + 2], 0x5f */
    { uint32_t _a=MR8(c->esi+0x2u),_b=0x5fu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x0cu); }
    /* 004067d2  jne 0x40680f */
    if(CC_NE) goto L_0040680f;
    goto L_004067d4;
L_004067d4:; /* --- block --- */
    /* 004067d4  cmp ebx, 6 */
    { uint32_t _a=c->ebx,_b=0x6u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004067d7  jl 0x406802 */
    if(CC_L) goto L_00406802;
    goto L_004067d9;
L_004067d9:; /* --- block --- */
    /* 004067d9  movsx eax, byte ptr [esi + 3] */
    c->eax = (uint32_t)((uint32_t)(int32_t)(int8_t)(MR8(c->esi+0x3u)));
    /* 004067dd  push eax */
    PUSH32(c->eax);
    /* 004067de  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x4067e0u); DISPATCH_CALL(c, _ct); }
    /* 004067e0  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004067e1  cmp eax, 0x53 */
    { uint32_t _a=c->eax,_b=0x53u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004067e4  jne 0x406802 */
    if(CC_NE) goto L_00406802;
    goto L_004067e6;
L_004067e6:; /* --- block --- */
    /* 004067e6  movsx eax, byte ptr [esi + 4] */
    c->eax = (uint32_t)((uint32_t)(int32_t)(int8_t)(MR8(c->esi+0x4u)));
    /* 004067ea  push eax */
    PUSH32(c->eax);
    /* 004067eb  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x4067edu); DISPATCH_CALL(c, _ct); }
    /* 004067ed  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004067ee  cmp eax, 0x56 */
    { uint32_t _a=c->eax,_b=0x56u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004067f1  jne 0x406802 */
    if(CC_NE) goto L_00406802;
    goto L_004067f3;
L_004067f3:; /* --- block --- */
    /* 004067f3  cmp byte ptr [esi + 5], 0x5f */
    { uint32_t _a=MR8(c->esi+0x5u),_b=0x5fu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004067f7  jne 0x406802 */
    if(CC_NE) goto L_00406802;
    goto L_004067f9;
L_004067f9:; /* --- block --- */
    /* 004067f9  push ebx */
    PUSH32(c->ebx);
    /* 004067fa  push esi */
    PUSH32(c->esi);
    /* 004067fb  call 0x8a7b9a */
    PUSH32(0x406800u); sub_008a7b9a(c);
    /* 00406800  jmp 0x406809 */
    goto L_00406809;
L_00406802:; /* --- block --- */
    /* 00406802  push ebx */
    PUSH32(c->ebx);
    /* 00406803  push esi */
    PUSH32(c->esi);
    /* 00406804  call 0x8a703f */
    PUSH32(0x406809u); sub_008a703f(c);
    /* 00406809  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040680a  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040680b  mov al, 1 */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((0x1u)&0xffu);
    /* 0040680d  jmp 0x406811 */
    goto L_00406811;
L_00406809:; /* --- block --- */
    /* 00406809  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040680a  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040680b  mov al, 1 */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((0x1u)&0xffu);
    /* 0040680d  jmp 0x406811 */
    goto L_00406811;
L_0040680f:; /* --- block --- */
    /* 0040680f  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 00406811  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 00406812  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 00406813  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 00406814  ret  */
    POP32(c->eip); return;
L_00406811:; /* --- block --- */
    /* 00406811  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 00406812  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 00406813  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 00406814  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008cb547  (52 insns, 5 blocks) ===== */
void sub_008cb547(CPU *restrict c) {
    goto L_008cb547;
L_008cb547:; /* --- block --- */
    /* 008cb547  mov eax, ecx */
    c->eax = (uint32_t)(c->ecx);
    /* 008cb549  dec dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x14u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008cb54b  mov ecx, dword ptr [eax] */
    c->ecx = (uint32_t)(MR32(c->eax));
    /* 008cb54d  js 0x8cb5ba */
    if(CC_S) goto L_008cb5ba;
    goto L_008cb54f;
L_008cb54f:; /* --- block --- */
    /* 008cb54f  cmp ecx, 0xa */
    { uint32_t _a=c->ecx,_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x34u); }
    /* 008cb552  jge 0x8cb5ba */
    if(CC_GE) goto L_008cb5ba;
    goto L_008cb554;
L_008cb554:; /* --- block --- */
    /* 008cb554  mov edx, dword ptr [esp + 4] */
    c->edx = (uint32_t)(MR32(c->esp+0x4u));
    /* 008cb558  imul ecx, ecx, 0x4c */
    { int64_t _p=(int64_t)(int32_t)(c->ecx)*(int64_t)(int32_t)(0x4cu); c->cf=c->of=((int64_t)(int32_t)_p!=_p); c->ecx = (uint32_t)((uint32_t)_p); }
    /* 008cb55b  push esi */
    PUSH32(c->esi);
    /* 008cb55c  lea esi, [ecx + eax + 0x1c] */
    c->esi = (uint32_t)((c->ecx+c->eax+0x1cu));
    /* 008cb560  push edi */
    PUSH32(c->edi);
    /* 008cb561  push 6 */
    PUSH32(0x6u);
    /* 008cb563  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008cb564  lea edi, [edx + 0x18] */
    c->edi = (uint32_t)((c->edx+0x18u));
    /* 008cb567  rep movsd dword ptr es:[edi], dword ptr [esi] */
    { int32_t _s = DFSTEP(4); while(c->ecx){ MR32(c->edi) = MR32(c->esi); c->esi += _s; c->edi += _s; c->ecx--; } }
    /* 008cb569  mov ecx, dword ptr [eax] */
    c->ecx = (uint32_t)(MR32(c->eax));
    /* 008cb56b  imul ecx, ecx, 0x4c */
    { int64_t _p=(int64_t)(int32_t)(c->ecx)*(int64_t)(int32_t)(0x4cu); c->cf=c->of=((int64_t)(int32_t)_p!=_p); c->ecx = (uint32_t)((uint32_t)_p); }
    /* 008cb56e  mov ecx, dword ptr [ecx + eax + 4] */
    c->ecx = (uint32_t)(MR32(c->ecx+c->eax+0x4u));
    /* 008cb572  mov dword ptr [edx], ecx */
    MR32(c->edx) = (c->ecx);
    /* 008cb574  mov ecx, dword ptr [eax] */
    c->ecx = (uint32_t)(MR32(c->eax));
    /* 008cb576  imul ecx, ecx, 0x4c */
    { int64_t _p=(int64_t)(int32_t)(c->ecx)*(int64_t)(int32_t)(0x4cu); c->cf=c->of=((int64_t)(int32_t)_p!=_p); c->ecx = (uint32_t)((uint32_t)_p); }
    /* 008cb579  mov ecx, dword ptr [ecx + eax + 8] */
    c->ecx = (uint32_t)(MR32(c->ecx+c->eax+0x8u));
    /* 008cb57d  mov dword ptr [edx + 4], ecx */
    MR32(c->edx+0x4u) = (c->ecx);
    /* 008cb580  mov ecx, dword ptr [eax] */
    c->ecx = (uint32_t)(MR32(c->eax));
    /* 008cb582  imul ecx, ecx, 0x4c */
    { int64_t _p=(int64_t)(int32_t)(c->ecx)*(int64_t)(int32_t)(0x4cu); c->cf=c->of=((int64_t)(int32_t)_p!=_p); c->ecx = (uint32_t)((uint32_t)_p); }
    /* 008cb585  lea esi, [ecx + eax + 0x34] */
    c->esi = (uint32_t)((c->ecx+c->eax+0x34u));
    /* 008cb589  push 6 */
    PUSH32(0x6u);
    /* 008cb58b  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008cb58c  lea edi, [edx + 0x30] */
    c->edi = (uint32_t)((c->edx+0x30u));
    /* 008cb58f  rep movsd dword ptr es:[edi], dword ptr [esi] */
    { int32_t _s = DFSTEP(4); while(c->ecx){ MR32(c->edi) = MR32(c->esi); c->esi += _s; c->edi += _s; c->ecx--; } }
    /* 008cb591  mov ecx, dword ptr [eax] */
    c->ecx = (uint32_t)(MR32(c->eax));
    /* 008cb593  inc ecx */
    { uint32_t _a=c->ecx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->ecx = (uint32_t)(_r); }
    /* 008cb594  imul ecx, ecx, 0x4c */
    { int64_t _p=(int64_t)(int32_t)(c->ecx)*(int64_t)(int32_t)(0x4cu); c->cf=c->of=((int64_t)(int32_t)_p!=_p); c->ecx = (uint32_t)((uint32_t)_p); }
    /* 008cb597  mov ecx, dword ptr [ecx + eax] */
    c->ecx = (uint32_t)(MR32(c->ecx+c->eax));
    /* 008cb59a  push ecx */
    PUSH32(c->ecx);
    /* 008cb59b  mov dword ptr [edx + 0x48], ecx */
    MR32(c->edx+0x48u) = (c->ecx);
    /* 008cb59e  mov ecx, dword ptr [eax] */
    c->ecx = (uint32_t)(MR32(c->eax));
    /* 008cb5a0  imul ecx, ecx, 0x4c */
    { int64_t _p=(int64_t)(int32_t)(c->ecx)*(int64_t)(int32_t)(0x4cu); c->cf=c->of=((int64_t)(int32_t)_p!=_p); c->ecx = (uint32_t)((uint32_t)_p); }
    /* 008cb5a3  lea eax, [ecx + eax + 0xc] */
    c->eax = (uint32_t)((c->ecx+c->eax+0xcu));
    /* 008cb5a7  push eax */
    PUSH32(c->eax);
    /* 008cb5a8  add edx, 8 */
    { uint32_t _a=c->edx,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->edx = (uint32_t)(_r); }
    /* 008cb5ab  push edx */
    PUSH32(c->edx);
    /* 008cb5ac  call 0x8ae82a */
    PUSH32(0x8cb5b1u); sub_008ae82a(c);
    /* 008cb5b1  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 008cb5b4  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008cb5b5  mov al, 1 */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((0x1u)&0xffu);
    /* 008cb5b7  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008cb5b8  jmp 0x8cb5bf */
    goto L_008cb5bf;
L_008cb5ba:; /* --- block --- */
    /* 008cb5ba  or dword ptr [eax], 0xffffffff */
    { uint32_t _r=(MR32(c->eax)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x04u); MR32(c->eax) = (_r); }
    /* 008cb5bd  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 008cb5bf  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_008cb5bf:; /* --- block --- */
    /* 008cb5bf  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008f8b6c  (142 insns, 19 blocks) ===== */
void sub_008f8b6c(CPU *restrict c) {
    goto L_008f8b6c;
L_008f8b6c:; /* --- block --- */
    /* 008f8b6c  push ebp */
    PUSH32(c->ebp);
    /* 008f8b6d  lea ebp, [esp - 0x74] */
    c->ebp = (uint32_t)((c->esp+0xffffff8cu));
    /* 008f8b71  sub esp, 0xa4 */
    { uint32_t _a=c->esp,_b=0xa4u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x00u); c->esp = (uint32_t)(_r); }
    /* 008f8b77  push ebx */
    PUSH32(c->ebx);
    /* 008f8b78  push esi */
    PUSH32(c->esi);
    /* 008f8b79  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 008f8b7b  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 008f8b7d  push edi */
    PUSH32(c->edi);
    /* 008f8b7e  cmp dword ptr [esi + 0x18], ebx */
    { uint32_t _a=MR32(c->esi+0x18u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008f8b81  jbe 0x8f8b8b */
    if(CC_BE) goto L_008f8b8b;
    goto L_008f8b83;
L_008f8b83:; /* --- block --- */
    /* 008f8b83  lea ecx, [esi - 8] */
    c->ecx = (uint32_t)((c->esi+0xfffffff8u));
    /* 008f8b86  call 0x8f8167 */
    PUSH32(0x8f8b8bu); sub_008f8167(c);
    /* 008f8b8b  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8b8e  call 0x8cb8da */
    PUSH32(0x8f8b93u); sub_008cb8da(c);
    /* 008f8b93  lea edi, [esi + 0x33cc] */
    c->edi = (uint32_t)((c->esi+0x33ccu));
    /* 008f8b99  jmp 0x8f8c34 */
    goto L_008f8c34;
L_008f8b8b:; /* --- block --- */
    /* 008f8b8b  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8b8e  call 0x8cb8da */
    PUSH32(0x8f8b93u); sub_008cb8da(c);
    /* 008f8b93  lea edi, [esi + 0x33cc] */
    c->edi = (uint32_t)((c->esi+0x33ccu));
    /* 008f8b99  jmp 0x8f8c34 */
    goto L_008f8c34;
L_008f8b9e:; /* --- block --- */
    /* 008f8b9e  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 008f8ba1  call 0x8bb13b */
    PUSH32(0x8f8ba6u); sub_008bb13b(c);
    /* 008f8ba6  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8ba9  call 0x8cb50e */
    PUSH32(0x8f8baeu); sub_008cb50e(c);
    /* 008f8bae  push eax */
    PUSH32(c->eax);
    /* 008f8baf  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 008f8bb2  call 0x8bb568 */
    PUSH32(0x8f8bb7u); sub_008bb568(c);
    /* 008f8bb7  lea eax, [ebp + 0x5c] */
    c->eax = (uint32_t)((c->ebp+0x5cu));
    /* 008f8bba  push eax */
    PUSH32(c->eax);
    /* 008f8bbb  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8bbe  call 0x8cb52e */
    PUSH32(0x8f8bc3u); sub_008cb52e(c);
    /* 008f8bc3  cmp dword ptr [eax], ebx */
    { uint32_t _a=MR32(c->eax),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008f8bc5  jne 0x8f8bcc */
    if(CC_NE) goto L_008f8bcc;
    goto L_008f8bc7;
L_008f8bc7:; /* --- block --- */
    /* 008f8bc7  cmp dword ptr [eax + 8], ebx */
    { uint32_t _a=MR32(c->eax+0x8u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008f8bca  je 0x8f8bf7 */
    if(CC_E) goto L_008f8bf7;
    goto L_008f8bcc;
L_008f8bcc:; /* --- block --- */
    /* 008f8bcc  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8bcf  call 0x8cb543 */
    PUSH32(0x8f8bd4u); sub_008cb543(c);
    /* 008f8bd4  push eax */
    PUSH32(c->eax);
    /* 008f8bd5  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8bd8  call 0x8cb52a */
    PUSH32(0x8f8bddu); sub_008cb52a(c);
    /* 008f8bdd  push eax */
    PUSH32(c->eax);
    /* 008f8bde  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 008f8be1  push eax */
    PUSH32(c->eax);
    /* 008f8be2  lea eax, [ebp + 0x5c] */
    c->eax = (uint32_t)((c->ebp+0x5cu));
    /* 008f8be5  push eax */
    PUSH32(c->eax);
    /* 008f8be6  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8be9  call 0x8cb52e */
    PUSH32(0x8f8beeu); sub_008cb52e(c);
    /* 008f8bee  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 008f8bf0  call 0x8f7a67 */
    PUSH32(0x8f8bf5u); sub_008f7a67(c);
    /* 008f8bf5  jmp 0x8f8c2c */
    goto L_008f8c2c;
L_008f8bf7:; /* --- block --- */
    /* 008f8bf7  lea eax, [ebp + 0x5c] */
    c->eax = (uint32_t)((c->ebp+0x5cu));
    /* 008f8bfa  push eax */
    PUSH32(c->eax);
    /* 008f8bfb  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8bfe  call 0x8cb511 */
    PUSH32(0x8f8c03u); sub_008cb511(c);
    /* 008f8c03  cmp dword ptr [eax], ebx */
    { uint32_t _a=MR32(c->eax),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008f8c05  jne 0x8f8c0c */
    if(CC_NE) goto L_008f8c0c;
    goto L_008f8c07;
L_008f8c07:; /* --- block --- */
    /* 008f8c07  cmp dword ptr [eax + 8], ebx */
    { uint32_t _a=MR32(c->eax+0x8u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008f8c0a  je 0x8f8c2c */
    if(CC_E) goto L_008f8c2c;
    goto L_008f8c0c;
L_008f8c0c:; /* --- block --- */
    /* 008f8c0c  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8c0f  call 0x8cb526 */
    PUSH32(0x8f8c14u); sub_008cb526(c);
    /* 008f8c14  push eax */
    PUSH32(c->eax);
    /* 008f8c15  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 008f8c18  push eax */
    PUSH32(c->eax);
    /* 008f8c19  lea eax, [ebp + 0x5c] */
    c->eax = (uint32_t)((c->ebp+0x5cu));
    /* 008f8c1c  push eax */
    PUSH32(c->eax);
    /* 008f8c1d  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8c20  call 0x8cb511 */
    PUSH32(0x8f8c25u); sub_008cb511(c);
    /* 008f8c25  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 008f8c27  call 0x8d2719 */
    PUSH32(0x8f8c2cu); sub_008d2719(c);
    /* 008f8c2c  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 008f8c2f  call 0x8bbea8 */
    PUSH32(0x8f8c34u); sub_008bbea8(c);
    /* 008f8c34  lea eax, [ebp + 0x10] */
    c->eax = (uint32_t)((c->ebp+0x10u));
    /* 008f8c37  push eax */
    PUSH32(c->eax);
    /* 008f8c38  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 008f8c3a  call 0x8cb547 */
    PUSH32(0x8f8c3fu); sub_008cb547(c);
    /* 008f8c3f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 008f8c41  jne 0x8f8b9e */
    if(CC_NE) goto L_008f8b9e;
    goto L_008f8c47;
L_008f8c2c:; /* --- block --- */
    /* 008f8c2c  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 008f8c2f  call 0x8bbea8 */
    PUSH32(0x8f8c34u); sub_008bbea8(c);
    /* 008f8c34  lea eax, [ebp + 0x10] */
    c->eax = (uint32_t)((c->ebp+0x10u));
    /* 008f8c37  push eax */
    PUSH32(c->eax);
    /* 008f8c38  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 008f8c3a  call 0x8cb547 */
    PUSH32(0x8f8c3fu); sub_008cb547(c);
    /* 008f8c3f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 008f8c41  jne 0x8f8b9e */
    if(CC_NE) goto L_008f8b9e;
    goto L_008f8c47;
L_008f8c34:; /* --- block --- */
    /* 008f8c34  lea eax, [ebp + 0x10] */
    c->eax = (uint32_t)((c->ebp+0x10u));
    /* 008f8c37  push eax */
    PUSH32(c->eax);
    /* 008f8c38  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 008f8c3a  call 0x8cb547 */
    PUSH32(0x8f8c3fu); sub_008cb547(c);
    /* 008f8c3f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 008f8c41  jne 0x8f8b9e */
    if(CC_NE) goto L_008f8b9e;
    goto L_008f8c47;
L_008f8c47:; /* --- block --- */
    /* 008f8c47  mov ecx, dword ptr [esi + 0x1c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x1cu));
    /* 008f8c4a  push dword ptr [ebp + 0x7c] */
    PUSH32(MR32(c->ebp+0x7cu));
    /* 008f8c4d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 008f8c4f  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x8f8c52u); DISPATCH_CALL(c, _ct); }
    /* 008f8c52  mov eax, dword ptr [esi + 0x14] */
    c->eax = (uint32_t)(MR32(c->esi+0x14u));
    /* 008f8c55  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 008f8c57  je 0x8f8c69 */
    if(CC_E) goto L_008f8c69;
    goto L_008f8c59;
L_008f8c59:; /* --- block --- */
    /* 008f8c59  cmp dword ptr [ebp + 0x7c], eax */
    { uint32_t _a=MR32(c->ebp+0x7cu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008f8c5c  jb 0x8f8c69 */
    if(CC_B) goto L_008f8c69;
    goto L_008f8c5e;
L_008f8c5e:; /* --- block --- */
    /* 008f8c5e  push dword ptr [ebp + 0x7c] */
    PUSH32(MR32(c->ebp+0x7cu));
    /* 008f8c61  lea ecx, [esi - 8] */
    c->ecx = (uint32_t)((c->esi+0xfffffff8u));
    /* 008f8c64  call 0x8f84a5 */
    PUSH32(0x8f8c69u); sub_008f84a5(c);
    /* 008f8c69  lea edi, [esi + 0x33bc] */
    c->edi = (uint32_t)((c->esi+0x33bcu));
    /* 008f8c6f  cmp dword ptr [edi], ebx */
    { uint32_t _a=MR32(c->edi),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008f8c71  je 0x8f8ca9 */
    if(CC_E) goto L_008f8ca9;
    goto L_008f8c73;
L_008f8c69:; /* --- block --- */
    /* 008f8c69  lea edi, [esi + 0x33bc] */
    c->edi = (uint32_t)((c->esi+0x33bcu));
    /* 008f8c6f  cmp dword ptr [edi], ebx */
    { uint32_t _a=MR32(c->edi),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008f8c71  je 0x8f8ca9 */
    if(CC_E) goto L_008f8ca9;
    goto L_008f8c73;
L_008f8c73:; /* --- block --- */
    /* 008f8c73  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 008f8c75  call 0x8cb4d2 */
    PUSH32(0x8f8c7au); sub_008cb4d2(c);
    /* 008f8c7a  push dword ptr [esi + 0x1c] */
    PUSH32(MR32(c->esi+0x1cu));
    /* 008f8c7d  push 0xe95088 */
    PUSH32(0xe95088u);
    /* 008f8c82  push eax */
    PUSH32(c->eax);
    /* 008f8c83  call 0x8f8b0e */
    PUSH32(0x8f8c88u); sub_008f8b0e(c);
    /* 008f8c88  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x04u); c->esp = (uint32_t)(_r); }
    /* 008f8c8b  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 008f8c8d  jne 0x8f8c98 */
    if(CC_NE) goto L_008f8c98;
    goto L_008f8c8f;
L_008f8c8f:; /* --- block --- */
    /* 008f8c8f  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 008f8c91  call 0x8cb4df */
    PUSH32(0x8f8c96u); sub_008cb4df(c);
    /* 008f8c96  jmp 0x8f8ca9 */
    goto L_008f8ca9;
L_008f8c98:; /* --- block --- */
    /* 008f8c98  call 0x8ca2fd */
    PUSH32(0x8f8c9du); sub_008ca2fd(c);
    /* 008f8c9d  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008f8c9f  push 0xe9504c */
    PUSH32(0xe9504cu);
    /* 008f8ca4  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 008f8ca6  call dword ptr [edx + 0x10] */
    { uint32_t _ct = MR32(c->edx+0x10u); PUSH32(0x8f8ca9u); DISPATCH_CALL(c, _ct); }
    /* 008f8ca9  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8cac  call 0x8cb50d */
    PUSH32(0x8f8cb1u); sub_008cb50d(c);
    /* 008f8cb1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008f8cb2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008f8cb3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008f8cb4  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 008f8cb7  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 008f8cb8  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_008f8ca9:; /* --- block --- */
    /* 008f8ca9  lea ecx, [ebp + 0x10] */
    c->ecx = (uint32_t)((c->ebp+0x10u));
    /* 008f8cac  call 0x8cb50d */
    PUSH32(0x8f8cb1u); sub_008cb50d(c);
    /* 008f8cb1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008f8cb2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008f8cb3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008f8cb4  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 008f8cb7  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 008f8cb8  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008fe511  (28 insns, 3 blocks) ===== */
void sub_008fe511(CPU *restrict c) {
    goto L_008fe511;
L_008fe511:; /* --- block --- */
    /* 008fe511  push ebx */
    PUSH32(c->ebx);
    /* 008fe512  push esi */
    PUSH32(c->esi);
    /* 008fe513  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x3fu); c->ebx = (uint32_t)(_r); }
    /* 008fe515  push ebx */
    PUSH32(c->ebx);
    /* 008fe516  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 008fe518  mov eax, dword ptr [esi + 4] */
    c->eax = (uint32_t)(MR32(c->esi+0x4u));
    /* 008fe51b  push ebx */
    PUSH32(c->ebx);
    /* 008fe51c  push ebx */
    PUSH32(c->ebx);
    /* 008fe51d  mov dword ptr [eax + 0x74], 1 */
    MR32(c->eax+0x74u) = (0x1u);
    /* 008fe524  call 0x9f33bc */
    PUSH32(0x8fe529u); sub_009f33bc(c);
    /* 008fe529  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->esp = (uint32_t)(_r); }
    /* 008fe52c  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x30u); }
    /* 008fe52e  setge al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_GE) ? 1u : 0u)&0xffu);
    /* 008fe531  mov byte ptr [esi + 0x10], al */
    MR8(c->esi+0x10u) = ((uint8_t)c->eax);
    /* 008fe534  cmp al, bl */
    { uint32_t _a=(uint8_t)c->eax,_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008fe536  jne 0x8fe54b */
    if(CC_NE) goto L_008fe54b;
    goto L_008fe538;
L_008fe538:; /* --- block --- */
    /* 008fe538  mov ecx, dword ptr [esi + 4] */
    c->ecx = (uint32_t)(MR32(c->esi+0x4u));
    /* 008fe53b  push ebx */
    PUSH32(c->ebx);
    /* 008fe53c  push 0xffffff37 */
    PUSH32(0xffffff37u);
    /* 008fe541  push 2 */
    PUSH32(0x2u);
    /* 008fe543  mov byte ptr [esi + 0x10], bl */
    MR8(c->esi+0x10u) = ((uint8_t)c->ebx);
    /* 008fe546  call 0x8cadb9 */
    PUSH32(0x8fe54bu); sub_008cadb9(c);
    /* 008fe54b  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008fe54c  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008fe54d  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_008fe54b:; /* --- block --- */
    /* 008fe54b  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008fe54c  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008fe54d  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008cb4d2  (7 insns, 3 blocks) ===== */
void sub_008cb4d2(CPU *restrict c) {
    goto L_008cb4d2;
L_008cb4d2:; /* --- block --- */
    /* 008cb4d2  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 008cb4d4  cmp dword ptr [ecx], eax */
    { uint32_t _a=MR32(c->ecx),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008cb4d6  je 0x8cb4de */
    if(CC_E) goto L_008cb4de;
    goto L_008cb4d8;
L_008cb4d8:; /* --- block --- */
    /* 008cb4d8  mov eax, dword ptr [ecx + 4] */
    c->eax = (uint32_t)(MR32(c->ecx+0x4u));
    /* 008cb4db  add eax, 4 */
    { uint32_t _a=c->eax,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008cb4de  ret  */
    POP32(c->eip); return;
L_008cb4de:; /* --- block --- */
    /* 008cb4de  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008cb50d  (1 insns, 1 blocks) ===== */
void sub_008cb50d(CPU *restrict c) {
    goto L_008cb50d;
L_008cb50d:; /* --- block --- */
    /* 008cb50d  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008cb50e  (2 insns, 1 blocks) ===== */
void sub_008cb50e(CPU *restrict c) {
    goto L_008cb50e;
L_008cb50e:; /* --- block --- */
    /* 008cb50e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 008cb510  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008cb511  (11 insns, 1 blocks) ===== */
void sub_008cb511(CPU *restrict c) {
    goto L_008cb511;
L_008cb511:; /* --- block --- */
    /* 008cb511  mov eax, dword ptr [esp + 4] */
    c->eax = (uint32_t)(MR32(c->esp+0x4u));
    /* 008cb515  push esi */
    PUSH32(c->esi);
    /* 008cb516  push edi */
    PUSH32(c->edi);
    /* 008cb517  push 6 */
    PUSH32(0x6u);
    /* 008cb519  lea esi, [ecx + 0x18] */
    c->esi = (uint32_t)((c->ecx+0x18u));
    /* 008cb51c  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008cb51d  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 008cb51f  rep movsd dword ptr es:[edi], dword ptr [esi] */
    { int32_t _s = DFSTEP(4); while(c->ecx){ MR32(c->edi) = MR32(c->esi); c->esi += _s; c->edi += _s; c->ecx--; } }
    /* 008cb521  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008cb522  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008cb523  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008cb526  (2 insns, 1 blocks) ===== */
void sub_008cb526(CPU *restrict c) {
    goto L_008cb526;
L_008cb526:; /* --- block --- */
    /* 008cb526  mov eax, dword ptr [ecx + 4] */
    c->eax = (uint32_t)(MR32(c->ecx+0x4u));
    /* 008cb529  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008cb52a  (2 insns, 1 blocks) ===== */
void sub_008cb52a(CPU *restrict c) {
    goto L_008cb52a;
L_008cb52a:; /* --- block --- */
    /* 008cb52a  lea eax, [ecx + 8] */
    c->eax = (uint32_t)((c->ecx+0x8u));
    /* 008cb52d  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008cb52e  (11 insns, 1 blocks) ===== */
void sub_008cb52e(CPU *restrict c) {
    goto L_008cb52e;
L_008cb52e:; /* --- block --- */
    /* 008cb52e  mov eax, dword ptr [esp + 4] */
    c->eax = (uint32_t)(MR32(c->esp+0x4u));
    /* 008cb532  push esi */
    PUSH32(c->esi);
    /* 008cb533  push edi */
    PUSH32(c->edi);
    /* 008cb534  push 6 */
    PUSH32(0x6u);
    /* 008cb536  lea esi, [ecx + 0x30] */
    c->esi = (uint32_t)((c->ecx+0x30u));
    /* 008cb539  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008cb53a  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 008cb53c  rep movsd dword ptr es:[edi], dword ptr [esi] */
    { int32_t _s = DFSTEP(4); while(c->ecx){ MR32(c->edi) = MR32(c->esi); c->esi += _s; c->edi += _s; c->ecx--; } }
    /* 008cb53e  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008cb53f  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008cb540  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008cb543  (2 insns, 1 blocks) ===== */
void sub_008cb543(CPU *restrict c) {
    goto L_008cb543;
L_008cb543:; /* --- block --- */
    /* 008cb543  mov eax, dword ptr [ecx + 0x48] */
    c->eax = (uint32_t)(MR32(c->ecx+0x48u));
    /* 008cb546  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008f75aa  (4 insns, 1 blocks) ===== */
void sub_008f75aa(CPU *restrict c) {
    goto L_008f75aa;
L_008f75aa:; /* --- block --- */
    /* 008f75aa  mov eax, dword ptr [esp + 4] */
    c->eax = (uint32_t)(MR32(c->esp+0x4u));
    /* 008f75ae  mov eax, dword ptr [eax + 0x1c] */
    c->eax = (uint32_t)(MR32(c->eax+0x1cu));
    /* 008f75b1  and eax, 0xffffff */
    { uint32_t _r=(c->eax) & (0xffffffu); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008f75b6  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008f7702  (14 insns, 5 blocks) ===== */
void sub_008f7702(CPU *restrict c) {
    goto L_008f7702;
L_008f7702:; /* --- block --- */
    /* 008f7702  mov eax, dword ptr [esp + 4] */
    c->eax = (uint32_t)(MR32(c->esp+0x4u));
    /* 008f7706  mov eax, dword ptr [eax + 0x24] */
    c->eax = (uint32_t)(MR32(c->eax+0x24u));
    /* 008f7709  and eax, 0xffffff */
    { uint32_t _r=(c->eax) & (0xffffffu); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 008f770e  or eax, 0x80000000 */
    { uint32_t _r=(c->eax) | (0x80000000u); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 008f7713  cmp byte ptr [esp + 0xc], 0 */
    { uint32_t _a=MR8(c->esp+0xcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 008f7718  je 0x8f771f */
    if(CC_E) goto L_008f771f;
    goto L_008f771a;
L_008f771a:; /* --- block --- */
    /* 008f771a  or eax, 0x30000000 */
    { uint32_t _r=(c->eax) | (0x30000000u); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 008f771f  cmp byte ptr [esp + 8], 0 */
    { uint32_t _a=MR8(c->esp+0x8u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008f7724  je 0x8f772b */
    if(CC_E) goto L_008f772b;
    goto L_008f7726;
L_008f771f:; /* --- block --- */
    /* 008f771f  cmp byte ptr [esp + 8], 0 */
    { uint32_t _a=MR8(c->esp+0x8u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008f7724  je 0x8f772b */
    if(CC_E) goto L_008f772b;
    goto L_008f7726;
L_008f7726:; /* --- block --- */
    /* 008f7726  or eax, 0x40000000 */
    { uint32_t _r=(c->eax) | (0x40000000u); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008f772b  ret 0xc */
    POP32(c->eip); c->esp += 12u; return;
L_008f772b:; /* --- block --- */
    /* 008f772b  ret 0xc */
    POP32(c->eip); c->esp += 12u; return;
}
/* ===== sub_008f772e  (2 insns, 1 blocks) ===== */
void sub_008f772e(CPU *restrict c) {
    goto L_008f772e;
L_008f772e:; /* --- block --- */
    /* 008f772e  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 008f7730  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008f9ecd  (6 insns, 3 blocks) ===== */
void sub_008f9ecd(CPU *restrict c) {
    goto L_008f9ecd;
L_008f9ecd:; /* --- block --- */
    /* 008f9ecd  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 008f9ecf  cmp byte ptr [esp + 8], al */
    { uint32_t _a=MR8(c->esp+0x8u),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008f9ed3  je 0x8f9eda */
    if(CC_E) goto L_008f9eda;
    goto L_008f9ed5;
L_008f9ed5:; /* --- block --- */
    /* 008f9ed5  mov eax, 0x40000000 */
    c->eax = (uint32_t)(0x40000000u);
    /* 008f9eda  ret 0xc */
    POP32(c->eip); c->esp += 12u; return;
L_008f9eda:; /* --- block --- */
    /* 008f9eda  ret 0xc */
    POP32(c->eip); c->esp += 12u; return;
}
/* ===== sub_008f7501  (2 insns, 1 blocks) ===== */
void sub_008f7501(CPU *restrict c) {
    goto L_008f7501;
L_008f7501:; /* --- block --- */
    /* 008f7501  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 008f7503  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008f750b  (2 insns, 1 blocks) ===== */
void sub_008f750b(CPU *restrict c) {
    goto L_008f750b;
L_008f750b:; /* --- block --- */
    /* 008f750b  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 008f750d  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008fc0b0  (2 insns, 1 blocks) ===== */
void sub_008fc0b0(CPU *restrict c) {
    goto L_008fc0b0;
L_008fc0b0:; /* --- block --- */
    /* 008fc0b0  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 008fc0b2  jmp dword ptr [eax + 0x10] */
    DISPATCH_TAIL(c, MR32(c->eax+0x10u));   /* indirect tail call */
}
/* ===== sub_008f9edd  (2 insns, 1 blocks) ===== */
void sub_008f9edd(CPU *restrict c) {
    goto L_008f9edd;
L_008f9edd:; /* --- block --- */
    /* 008f9edd  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 008f9edf  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008b183e  (7 insns, 3 blocks) ===== */
void sub_008b183e(CPU *restrict c) {
    goto L_008b183e;
L_008b183e:; /* --- block --- */
    /* 008b183e  mov eax, dword ptr [ecx + 4] */
    c->eax = (uint32_t)(MR32(c->ecx+0x4u));
    /* 008b1841  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 008b1843  je 0x8b184b */
    if(CC_E) goto L_008b184b;
    goto L_008b1845;
L_008b1845:; /* --- block --- */
    /* 008b1845  add eax, 0x84 */
    { uint32_t _a=c->eax,_b=0x84u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008b184a  ret  */
    POP32(c->eip); return;
L_008b184b:; /* --- block --- */
    /* 008b184b  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008b184d  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008b9950  (22 insns, 10 blocks) ===== */
void sub_008b9950(CPU *restrict c) {
    goto L_008b9950;
L_008b9929:; /* --- block --- */
    /* 008b9929  mov eax, dword ptr [ecx + 0x14] */
    c->eax = (uint32_t)(MR32(c->ecx+0x14u));
    /* 008b992c  cmp eax, 1 */
    { uint32_t _a=c->eax,_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 008b992f  je 0x8b994c */
    if(CC_E) goto L_008b994c;
    goto L_008b9931;
L_008b9931:; /* --- block --- */
    /* 008b9931  cmp eax, 2 */
    { uint32_t _a=c->eax,_b=0x2u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 008b9934  je 0x8b994c */
    if(CC_E) goto L_008b994c;
    goto L_008b9936;
L_008b9936:; /* --- block --- */
    /* 008b9936  cmp eax, 4 */
    { uint32_t _a=c->eax,_b=0x4u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 008b9939  je 0x8b994c */
    if(CC_E) goto L_008b994c;
    goto L_008b993b;
L_008b993b:; /* --- block --- */
    /* 008b993b  cmp eax, 3 */
    { uint32_t _a=c->eax,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 008b993e  jne 0x8b9949 */
    if(CC_NE) goto L_008b9949;
    goto L_008b9940;
L_008b9940:; /* --- block --- */
    /* 008b9940  cmp dword ptr [ecx + 0x230], 0 */
    { uint32_t _a=MR32(c->ecx+0x230u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 008b9947  je 0x8b994c */
    if(CC_E) goto L_008b994c;
    goto L_008b9949;
L_008b9949:; /* --- block --- */
    /* 008b9949  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008b994b  ret  */
    POP32(c->eip); return;
L_008b994c:; /* --- block --- */
    /* 008b994c  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x01u); c->eax = (uint32_t)(_r); }
    /* 008b994e  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 008b994f  ret  */
    POP32(c->eip); return;
L_008b9950:; /* --- block --- */
    /* 008b9950  mov ecx, dword ptr [ecx + 0x1e8] */
    c->ecx = (uint32_t)(MR32(c->ecx+0x1e8u));
    /* 008b9956  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 008b9958  je 0x8b995f */
    if(CC_E) goto L_008b995f;
    goto L_008b995a;
L_008b995a:; /* --- block --- */
    /* 008b995a  jmp 0x8b9929 */
    goto L_008b9929;
L_008b995f:; /* --- block --- */
    /* 008b995f  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 008b9961  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008f97b8  (21 insns, 3 blocks) ===== */
void sub_008f97b8(CPU *restrict c) {
    goto L_008f97b8;
L_008f97b8:; /* --- block --- */
    /* 008f97b8  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 008f97ba  push esi */
    PUSH32(c->esi);
    /* 008f97bb  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 008f97bd  mov dword ptr [esi + 0xc], eax */
    MR32(c->esi+0xcu) = (c->eax);
    /* 008f97c0  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 008f97c3  cmp byte ptr [esi + 0x18], al */
    { uint32_t _a=MR8(c->esi+0x18u),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008f97c6  je 0x8f97d3 */
    if(CC_E) goto L_008f97d3;
    goto L_008f97c8;
L_008f97c8:; /* --- block --- */
    /* 008f97c8  mov ecx, dword ptr [esi + 4] */
    c->ecx = (uint32_t)(MR32(c->esi+0x4u));
    /* 008f97cb  mov byte ptr [esi + 0x18], al */
    MR8(c->esi+0x18u) = ((uint8_t)c->eax);
    /* 008f97ce  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 008f97d0  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x8f97d3u); DISPATCH_CALL(c, _ct); }
    /* 008f97d3  push dword ptr [esi + 8] */
    PUSH32(MR32(c->esi+0x8u));
    /* 008f97d6  call 0x9fb5fc */
    PUSH32(0x8f97dbu); sub_009fb5fc(c);
    /* 008f97db  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008f97dc  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008f97dd  ret  */
    POP32(c->eip); return;
L_008f97d3:; /* --- block --- */
    /* 008f97d3  push dword ptr [esi + 8] */
    PUSH32(MR32(c->esi+0x8u));
    /* 008f97d6  call 0x9fb5fc */
    PUSH32(0x8f97dbu); sub_009fb5fc(c);
    /* 008f97db  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008f97dc  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008f97dd  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0049155b  (162 insns, 30 blocks) ===== */
void sub_0049155b(CPU *restrict c) {
    goto L_0049155b;
L_0049155b:; /* --- block --- */
    /* 0049155b  push 0x2c */
    PUSH32(0x2cu);
    /* 0049155d  mov eax, 0xbc331d */
    c->eax = (uint32_t)(0xbc331du);
    /* 00491562  call 0x8adf90 */
    PUSH32(0x491567u); sub_008adf90(c);
    /* 00491567  mov eax, dword ptr [0x1176570] */
    c->eax = (uint32_t)(MR32(0x1176570u));
    /* 0049156c  mov esi, dword ptr [ebp + 0xc] */
    c->esi = (uint32_t)(MR32(c->ebp+0xcu));
    /* 0049156f  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 00491571  cmp byte ptr [eax + 1], bl */
    { uint32_t _a=MR8(c->eax+0x1u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 00491574  je 0x491588 */
    if(CC_E) goto L_00491588;
    goto L_00491576;
L_00491576:; /* --- block --- */
    /* 00491576  mov eax, dword ptr [0x12b9d94] */
    c->eax = (uint32_t)(MR32(0x12b9d94u));
    /* 0049157b  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 0049157d  mov eax, dword ptr [0x12b9d94] */
    c->eax = (uint32_t)(MR32(0x12b9d94u));
    /* 00491582  call 0x8ae013 */
    PUSH32(0x491587u); sub_008ae013(c);
    /* 00491587  ret  */
    POP32(c->eip); return;
L_00491582:; /* --- block --- */
    /* 00491582  call 0x8ae013 */
    PUSH32(0x491587u); sub_008ae013(c);
    /* 00491587  ret  */
    POP32(c->eip); return;
L_00491588:; /* --- block --- */
    /* 00491588  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 0049158b  call dword ptr [0x12b952c] */
    { uint32_t _ct = MR32(0x12b952cu); PUSH32(0x491591u); DISPATCH_CALL(c, _ct); }
    /* 00491591  lea eax, [ebp - 0x34] */
    c->eax = (uint32_t)((c->ebp+0xffffffccu));
    /* 00491594  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x01u); c->edx = (uint32_t)(_r); }
    /* 00491596  push eax */
    PUSH32(c->eax);
    /* 00491597  inc edx */
    { uint32_t _a=c->edx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->edx = (uint32_t)(_r); }
    /* 00491598  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0049159a  mov dword ptr [ebp - 4], ebx */
    MR32(c->ebp+0xfffffffcu) = (c->ebx);
    /* 0049159d  mov dword ptr [ebp - 0x30], ebx */
    MR32(c->ebp+0xffffffd0u) = (c->ebx);
    /* 004915a0  call 0x49293f */
    PUSH32(0x4915a5u); sub_0049293f(c);
    /* 004915a5  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004915a7  lea eax, [ebp - 0x2c] */
    c->eax = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004915aa  push eax */
    PUSH32(c->eax);
    /* 004915ab  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x3fu); c->edx = (uint32_t)(_r); }
    /* 004915ad  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004915af  call 0x492989 */
    PUSH32(0x4915b4u); sub_00492989(c);
    /* 004915b4  add edi, eax */
    { uint32_t _a=c->edi,_b=c->eax,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->edi = (uint32_t)(_r); }
    /* 004915b6  je 0x4915d6 */
    if(CC_E) goto L_004915d6;
    goto L_004915b8;
L_004915b8:; /* --- block --- */
    /* 004915b8  mov eax, dword ptr [0x12b9d94] */
    c->eax = (uint32_t)(MR32(0x12b9d94u));
    /* 004915bd  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x04u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 004915bf  mov esi, dword ptr [0x12b9d94] */
    c->esi = (uint32_t)(MR32(0x12b9d94u));
    /* 004915c5  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004915c9  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004915cc  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4915d2u); DISPATCH_CALL(c, _ct); }
    /* 004915d2  mov eax, esi */
    c->eax = (uint32_t)(c->esi);
    /* 004915d4  jmp 0x491582 */
    goto L_00491582;
L_004915d6:; /* --- block --- */
    /* 004915d6  push esi */
    PUSH32(c->esi);
    /* 004915d7  call dword ptr [0x12b9e00] */
    { uint32_t _ct = MR32(0x12b9e00u); PUSH32(0x4915ddu); DISPATCH_CALL(c, _ct); }
    /* 004915dd  cmp eax, 3 */
    { uint32_t _a=c->eax,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004915e0  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004915e1  jl 0x4915f5 */
    if(CC_L) goto L_004915f5;
    goto L_004915e3;
L_004915e3:; /* --- block --- */
    /* 004915e3  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 004915e6  push eax */
    PUSH32(c->eax);
    /* 004915e7  push 2 */
    PUSH32(0x2u);
    /* 004915e9  pop edx */
    { uint32_t _t; POP32(_t); c->edx = (uint32_t)(_t); }
    /* 004915ea  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004915ec  call 0x4929d6 */
    PUSH32(0x4915f1u); sub_004929d6(c);
    /* 004915f1  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 004915f3  jne 0x4915b8 */
    if(CC_NE) goto L_004915b8;
    goto L_004915f5;
L_004915f5:; /* --- block --- */
    /* 004915f5  mov edi, dword ptr [ebp - 0x34] */
    c->edi = (uint32_t)(MR32(c->ebp+0xffffffccu));
    /* 004915f8  push edi */
    PUSH32(c->edi);
    /* 004915f9  call dword ptr [0x12b9de0] */
    { uint32_t _ct = MR32(0x12b9de0u); PUSH32(0x4915ffu); DISPATCH_CALL(c, _ct); }
    /* 004915ff  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00491600  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 00491602  jne 0x49161a */
    if(CC_NE) goto L_0049161a;
    goto L_00491604;
L_00491604:; /* --- block --- */
    /* 00491604  push 0xd4db30 */
    PUSH32(0xd4db30u);
    /* 00491609  mov eax, dword ptr [0x12b9da4] */
    c->eax = (uint32_t)(MR32(0x12b9da4u));
    /* 0049160e  push dword ptr [eax] */
    PUSH32(MR32(c->eax));
    /* 00491610  call dword ptr [0x12b9da0] */
    { uint32_t _ct = MR32(0x12b9da0u); PUSH32(0x491616u); DISPATCH_CALL(c, _ct); }
    /* 00491616  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00491617  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00491618  jmp 0x4915b8 */
    goto L_004915b8;
L_00491609:; /* --- block --- */
    /* 00491609  mov eax, dword ptr [0x12b9da4] */
    c->eax = (uint32_t)(MR32(0x12b9da4u));
    /* 0049160e  push dword ptr [eax] */
    PUSH32(MR32(c->eax));
    /* 00491610  call dword ptr [0x12b9da0] */
    { uint32_t _ct = MR32(0x12b9da0u); PUSH32(0x491616u); DISPATCH_CALL(c, _ct); }
    /* 00491616  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00491617  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00491618  jmp 0x4915b8 */
    goto L_004915b8;
L_0049161a:; /* --- block --- */
    /* 0049161a  mov eax, dword ptr [0x10fba98] */
    c->eax = (uint32_t)(MR32(0x10fba98u));
    /* 0049161f  mov esi, 0x10fba98 */
    c->esi = (uint32_t)(0x10fba98u);
    /* 00491624  jmp 0x49165e */
    goto L_0049165e;
L_00491626:; /* --- block --- */
    /* 00491626  cmp dword ptr [ebp - 0x14], 0x10 */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0049162a  mov ecx, dword ptr [ebp - 0x28] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffd8u));
    /* 0049162d  jae 0x491632 */
    if(CC_AE) goto L_00491632;
    goto L_0049162f;
L_0049162f:; /* --- block --- */
    /* 0049162f  lea ecx, [ebp - 0x28] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd8u));
    /* 00491632  mov dl, byte ptr [eax] */
    c->edx = (c->edx & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 00491634  cmp dl, byte ptr [ecx] */
    { uint32_t _a=(uint8_t)c->edx,_b=MR8(c->ecx),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x09u); }
    /* 00491636  jne 0x491650 */
    if(CC_NE) goto L_00491650;
    goto L_00491638;
L_00491632:; /* --- block --- */
    /* 00491632  mov dl, byte ptr [eax] */
    c->edx = (c->edx & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 00491634  cmp dl, byte ptr [ecx] */
    { uint32_t _a=(uint8_t)c->edx,_b=MR8(c->ecx),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x09u); }
    /* 00491636  jne 0x491650 */
    if(CC_NE) goto L_00491650;
    goto L_00491638;
L_00491638:; /* --- block --- */
    /* 00491638  cmp dl, bl */
    { uint32_t _a=(uint8_t)c->edx,_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 0049163a  je 0x49164c */
    if(CC_E) goto L_0049164c;
    goto L_0049163c;
L_0049163c:; /* --- block --- */
    /* 0049163c  mov dl, byte ptr [eax + 1] */
    c->edx = (c->edx & 0xffffff00u) | (uint32_t)((MR8(c->eax+0x1u))&0xffu);
    /* 0049163f  cmp dl, byte ptr [ecx + 1] */
    { uint32_t _a=(uint8_t)c->edx,_b=MR8(c->ecx+0x1u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x09u); }
    /* 00491642  jne 0x491650 */
    if(CC_NE) goto L_00491650;
    goto L_00491644;
L_00491644:; /* --- block --- */
    /* 00491644  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 00491645  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 00491646  inc ecx */
    { uint32_t _a=c->ecx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->ecx = (uint32_t)(_r); }
    /* 00491647  inc ecx */
    { uint32_t _a=c->ecx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->ecx = (uint32_t)(_r); }
    /* 00491648  cmp dl, bl */
    { uint32_t _a=(uint8_t)c->edx,_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 0049164a  jne 0x491632 */
    if(CC_NE) goto L_00491632;
    goto L_0049164c;
L_0049164c:; /* --- block --- */
    /* 0049164c  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0049164e  jmp 0x491655 */
    goto L_00491655;
L_00491650:; /* --- block --- */
    /* 00491650  sbb eax, eax */
    { uint32_t _ci=c->cf&1u,_a=c->eax,_b=c->eax,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,32,0x01u); c->eax = (uint32_t)(_r); }
    /* 00491652  sbb eax, -1 */
    { uint32_t _ci=c->cf&1u,_a=c->eax,_b=0xffffffffu,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00491655  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00491657  je 0x491669 */
    if(CC_E) goto L_00491669;
    goto L_00491659;
L_00491655:; /* --- block --- */
    /* 00491655  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00491657  je 0x491669 */
    if(CC_E) goto L_00491669;
    goto L_00491659;
L_00491659:; /* --- block --- */
    /* 00491659  add esi, 8 */
    { uint32_t _a=c->esi,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->esi = (uint32_t)(_r); }
    /* 0049165c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0049165e  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00491660  jne 0x491626 */
    if(CC_NE) goto L_00491626;
    goto L_00491662;
L_0049165e:; /* --- block --- */
    /* 0049165e  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00491660  jne 0x491626 */
    if(CC_NE) goto L_00491626;
    goto L_00491662;
L_00491662:; /* --- block --- */
    /* 00491662  push 0xd4dbd0 */
    PUSH32(0xd4dbd0u);
    /* 00491667  jmp 0x491609 */
    goto L_00491609;
L_00491669:; /* --- block --- */
    /* 00491669  mov eax, dword ptr [esi + 4] */
    c->eax = (uint32_t)(MR32(c->esi+0x4u));
    /* 0049166c  mov ecx, dword ptr [0x1176570] */
    c->ecx = (uint32_t)(MR32(0x1176570u));
    /* 00491672  shl eax, 4 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x4u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 00491675  add eax, dword ptr [ecx + 0x3c] */
    { uint32_t _a=c->eax,_b=MR32(c->ecx+0x3cu),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00491678  mov ecx, dword ptr [eax + 4] */
    c->ecx = (uint32_t)(MR32(c->eax+0x4u));
    /* 0049167b  mov eax, dword ptr [eax + 8] */
    c->eax = (uint32_t)(MR32(c->eax+0x8u));
    /* 0049167e  jmp 0x49168b */
    goto L_0049168b;
L_00491680:; /* --- block --- */
    /* 00491680  cmp dword ptr [ecx], edi */
    { uint32_t _a=MR32(c->ecx),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 00491682  je 0x4915b8 */
    if(CC_E) goto L_004915b8;
    goto L_00491688;
L_00491688:; /* --- block --- */
    /* 00491688  add ecx, 8 */
    { uint32_t _a=c->ecx,_b=0x8u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 0049168b  cmp ecx, eax */
    { uint32_t _a=c->ecx,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0049168d  jne 0x491680 */
    if(CC_NE) goto L_00491680;
    goto L_0049168f;
L_0049168b:; /* --- block --- */
    /* 0049168b  cmp ecx, eax */
    { uint32_t _a=c->ecx,_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0049168d  jne 0x491680 */
    if(CC_NE) goto L_00491680;
    goto L_0049168f;
L_0049168f:; /* --- block --- */
    /* 0049168f  cmp dword ptr [ebp - 0x30], ebx */
    { uint32_t _a=MR32(c->ebp+0xffffffd0u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x38u); }
    /* 00491692  push ecx */
    PUSH32(c->ecx);
    /* 00491693  setg dl */
    c->edx = (c->edx & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 00491696  mov eax, esp */
    c->eax = (uint32_t)(c->esp);
    /* 00491698  mov dword ptr [ebp - 0x34], esp */
    MR32(c->ebp+0xffffffccu) = (c->esp);
    /* 0049169b  mov dword ptr [eax], edi */
    MR32(c->eax) = (c->edi);
    /* 0049169d  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0049169f  je 0x4916a3 */
    if(CC_E) goto L_004916a3;
    goto L_004916a1;
L_004916a1:; /* --- block --- */
    /* 004916a1  inc dword ptr [edi] */
    { uint32_t _a=MR32(c->edi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->edi) = (_r); }
    /* 004916a3  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004916a6  call 0x49332d */
    PUSH32(0x4916abu); sub_0049332d(c);
    /* 004916ab  mov ecx, dword ptr [esi + 4] */
    c->ecx = (uint32_t)(MR32(c->esi+0x4u));
    /* 004916ae  push eax */
    PUSH32(c->eax);
    /* 004916af  mov eax, dword ptr [0x1176570] */
    c->eax = (uint32_t)(MR32(0x1176570u));
    /* 004916b4  shl ecx, 4 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x4u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 004916b7  add ecx, dword ptr [eax + 0x3c] */
    { uint32_t _a=c->ecx,_b=MR32(c->eax+0x3cu),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 004916ba  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 004916be  call 0x496a01 */
    PUSH32(0x4916c3u); sub_00496a01(c);
    /* 004916c3  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004916c6  mov byte ptr [ebp - 4], bl */
    MR8(c->ebp+0xfffffffcu) = ((uint8_t)c->ebx);
    /* 004916c9  call 0x47f4ac */
    PUSH32(0x4916ceu); sub_0047f4ac(c);
    /* 004916ce  jmp 0x4915b8 */
    goto L_004915b8;
L_004916a3:; /* --- block --- */
    /* 004916a3  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004916a6  call 0x49332d */
    PUSH32(0x4916abu); sub_0049332d(c);
    /* 004916ab  mov ecx, dword ptr [esi + 4] */
    c->ecx = (uint32_t)(MR32(c->esi+0x4u));
    /* 004916ae  push eax */
    PUSH32(c->eax);
    /* 004916af  mov eax, dword ptr [0x1176570] */
    c->eax = (uint32_t)(MR32(0x1176570u));
    /* 004916b4  shl ecx, 4 */
    { uint32_t _v=c->ecx & 0xffffffffu, _s=(0x4u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->ecx = (uint32_t)(_rm); } }
    /* 004916b7  add ecx, dword ptr [eax + 0x3c] */
    { uint32_t _a=c->ecx,_b=MR32(c->eax+0x3cu),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 004916ba  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 004916be  call 0x496a01 */
    PUSH32(0x4916c3u); sub_00496a01(c);
    /* 004916c3  lea ecx, [ebp - 0x38] */
    c->ecx = (uint32_t)((c->ebp+0xffffffc8u));
    /* 004916c6  mov byte ptr [ebp - 4], bl */
    MR8(c->ebp+0xfffffffcu) = ((uint8_t)c->ebx);
    /* 004916c9  call 0x47f4ac */
    PUSH32(0x4916ceu); sub_0047f4ac(c);
    /* 004916ce  jmp 0x4915b8 */
    goto L_004915b8;
}
/* ===== sub_00490f74  (122 insns, 20 blocks) ===== */
void sub_00490f74(CPU *restrict c) {
    goto L_00490f74;
L_00490f74:; /* --- block --- */
    /* 00490f74  push 0x40 */
    PUSH32(0x40u);
    /* 00490f76  mov eax, 0xbc326b */
    c->eax = (uint32_t)(0xbc326bu);
    /* 00490f7b  call 0x8adf90 */
    PUSH32(0x490f80u); sub_008adf90(c);
    /* 00490f80  mov esi, dword ptr [ebp + 0xc] */
    c->esi = (uint32_t)(MR32(c->ebp+0xcu));
    /* 00490f83  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 00490f86  call dword ptr [0x12b952c] */
    { uint32_t _ct = MR32(0x12b952cu); PUSH32(0x490f8cu); DISPATCH_CALL(c, _ct); }
    /* 00490f8c  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x3fu); c->ebx = (uint32_t)(_r); }
    /* 00490f8e  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 00490f91  mov dword ptr [ebp - 4], ebx */
    MR32(c->ebp+0xfffffffcu) = (c->ebx);
    /* 00490f94  call dword ptr [0x12b952c] */
    { uint32_t _ct = MR32(0x12b952cu); PUSH32(0x490f9au); DISPATCH_CALL(c, _ct); }
    /* 00490f9a  lea eax, [ebp - 0x48] */
    c->eax = (uint32_t)((c->ebp+0xffffffb8u));
    /* 00490f9d  push eax */
    PUSH32(c->eax);
    /* 00490f9e  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x3fu); c->edx = (uint32_t)(_r); }
    /* 00490fa0  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 00490fa2  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 00490fa6  call 0x492989 */
    PUSH32(0x490fabu); sub_00492989(c);
    /* 00490fab  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x09u); }
    /* 00490fad  je 0x490fdd */
    if(CC_E) goto L_00490fdd;
    goto L_00490faf;
L_00490faf:; /* --- block --- */
    /* 00490faf  mov eax, dword ptr [0x12b9d94] */
    c->eax = (uint32_t)(MR32(0x12b9d94u));
    /* 00490fb4  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 00490fb6  mov esi, dword ptr [0x12b9d94] */
    c->esi = (uint32_t)(MR32(0x12b9d94u));
    /* 00490fbc  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 00490fbf  mov byte ptr [ebp - 4], bl */
    MR8(c->ebp+0xfffffffcu) = ((uint8_t)c->ebx);
    /* 00490fc2  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x490fc8u); DISPATCH_CALL(c, _ct); }
    /* 00490fc8  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00490fcc  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 00490fcf  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x490fd5u); DISPATCH_CALL(c, _ct); }
    /* 00490fd5  mov eax, esi */
    c->eax = (uint32_t)(c->esi);
    /* 00490fd7  call 0x8ae013 */
    PUSH32(0x490fdcu); sub_008ae013(c);
    /* 00490fdc  ret  */
    POP32(c->eip); return;
L_00490fbc:; /* --- block --- */
    /* 00490fbc  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 00490fbf  mov byte ptr [ebp - 4], bl */
    MR8(c->ebp+0xfffffffcu) = ((uint8_t)c->ebx);
    /* 00490fc2  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x490fc8u); DISPATCH_CALL(c, _ct); }
    /* 00490fc8  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 00490fcc  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 00490fcf  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x490fd5u); DISPATCH_CALL(c, _ct); }
    /* 00490fd5  mov eax, esi */
    c->eax = (uint32_t)(c->esi);
    /* 00490fd7  call 0x8ae013 */
    PUSH32(0x490fdcu); sub_008ae013(c);
    /* 00490fdc  ret  */
    POP32(c->eip); return;
L_00490fdd:; /* --- block --- */
    /* 00490fdd  mov ecx, dword ptr [ebp - 0x34] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffccu));
    /* 00490fe0  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00490fe2  jne 0x490ff4 */
    if(CC_NE) goto L_00490ff4;
    goto L_00490fe4;
L_00490fe4:; /* --- block --- */
    /* 00490fe4  push 0xd4bdaa */
    PUSH32(0xd4bdaau);
    /* 00490fe9  call dword ptr [0x12b9dbc] */
    { uint32_t _ct = MR32(0x12b9dbcu); PUSH32(0x490fefu); DISPATCH_CALL(c, _ct); }
    /* 00490fef  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00490ff0  mov esi, eax */
    c->esi = (uint32_t)(c->eax);
    /* 00490ff2  jmp 0x490fbc */
    goto L_00490fbc;
L_00490fe9:; /* --- block --- */
    /* 00490fe9  call dword ptr [0x12b9dbc] */
    { uint32_t _ct = MR32(0x12b9dbcu); PUSH32(0x490fefu); DISPATCH_CALL(c, _ct); }
    /* 00490fef  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 00490ff0  mov esi, eax */
    c->esi = (uint32_t)(c->eax);
    /* 00490ff2  jmp 0x490fbc */
    goto L_00490fbc;
L_00490ff4:; /* --- block --- */
    /* 00490ff4  cmp dword ptr [ebp - 0x30], 0x10 */
    { uint32_t _a=MR32(c->ebp+0xffffffd0u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 00490ff8  mov eax, dword ptr [ebp - 0x44] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffbcu));
    /* 00490ffb  jae 0x491000 */
    if(CC_AE) goto L_00491000;
    goto L_00490ffd;
L_00490ffd:; /* --- block --- */
    /* 00490ffd  lea eax, [ebp - 0x44] */
    c->eax = (uint32_t)((c->ebp+0xffffffbcu));
    /* 00491000  cmp byte ptr [eax + ecx - 1], 0xa */
    { uint32_t _a=MR8(c->eax+c->ecx+0xffffffffu),_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 00491005  je 0x491015 */
    if(CC_E) goto L_00491015;
    goto L_00491007;
L_00491000:; /* --- block --- */
    /* 00491000  cmp byte ptr [eax + ecx - 1], 0xa */
    { uint32_t _a=MR8(c->eax+c->ecx+0xffffffffu),_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 00491005  je 0x491015 */
    if(CC_E) goto L_00491015;
    goto L_00491007;
L_00491007:; /* --- block --- */
    /* 00491007  push 0xd4dd18 */
    PUSH32(0xd4dd18u);
    /* 0049100c  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 0049100f  call dword ptr [0x12b95b0] */
    { uint32_t _ct = MR32(0x12b95b0u); PUSH32(0x491015u); DISPATCH_CALL(c, _ct); }
    /* 00491015  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 00491018  lea eax, [ebp - 0x48] */
    c->eax = (uint32_t)((c->ebp+0xffffffb8u));
    /* 0049101b  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0049101d  mov dword ptr [ebp - 0x4c], esp */
    MR32(c->ebp+0xffffffb4u) = (c->esp);
    /* 00491020  push eax */
    PUSH32(c->eax);
    /* 00491021  call dword ptr [0x12b9540] */
    { uint32_t _ct = MR32(0x12b9540u); PUSH32(0x491027u); DISPATCH_CALL(c, _ct); }
    /* 00491027  mov ecx, 0x117657c */
    c->ecx = (uint32_t)(0x117657cu);
    /* 0049102c  call 0x4947ba */
    PUSH32(0x491031u); sub_004947ba(c);
    /* 00491031  cmp al, bl */
    { uint32_t _a=(uint8_t)c->eax,_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 00491033  jne 0x49103c */
    if(CC_NE) goto L_0049103c;
    goto L_00491035;
L_00491015:; /* --- block --- */
    /* 00491015  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 00491018  lea eax, [ebp - 0x48] */
    c->eax = (uint32_t)((c->ebp+0xffffffb8u));
    /* 0049101b  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0049101d  mov dword ptr [ebp - 0x4c], esp */
    MR32(c->ebp+0xffffffb4u) = (c->esp);
    /* 00491020  push eax */
    PUSH32(c->eax);
    /* 00491021  call dword ptr [0x12b9540] */
    { uint32_t _ct = MR32(0x12b9540u); PUSH32(0x491027u); DISPATCH_CALL(c, _ct); }
    /* 00491027  mov ecx, 0x117657c */
    c->ecx = (uint32_t)(0x117657cu);
    /* 0049102c  call 0x4947ba */
    PUSH32(0x491031u); sub_004947ba(c);
    /* 00491031  cmp al, bl */
    { uint32_t _a=(uint8_t)c->eax,_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 00491033  jne 0x49103c */
    if(CC_NE) goto L_0049103c;
    goto L_00491035;
L_00491035:; /* --- block --- */
    /* 00491035  push 0xd4dd98 */
    PUSH32(0xd4dd98u);
    /* 0049103a  jmp 0x490fe9 */
    goto L_00490fe9;
L_0049103c:; /* --- block --- */
    /* 0049103c  mov ecx, dword ptr [0x112fe80] */
    c->ecx = (uint32_t)(MR32(0x112fe80u));
    /* 00491042  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00491044  push 1 */
    PUSH32(0x1u);
    /* 00491046  push ebx */
    PUSH32(c->ebx);
    /* 00491047  push ebx */
    PUSH32(c->ebx);
    /* 00491048  push ebx */
    PUSH32(c->ebx);
    /* 00491049  push ebx */
    PUSH32(c->ebx);
    /* 0049104a  push ebx */
    PUSH32(c->ebx);
    /* 0049104b  lea edx, [ebp - 0x2c] */
    c->edx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 0049104e  push edx */
    PUSH32(c->edx);
    /* 0049104f  lea edx, [ebp - 0x48] */
    c->edx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 00491052  push edx */
    PUSH32(c->edx);
    /* 00491053  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x491056u); DISPATCH_CALL(c, _ct); }
    /* 00491056  mov ecx, dword ptr [ebp - 0x18] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffe8u));
    /* 00491059  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0049105b  je 0x491070 */
    if(CC_E) goto L_00491070;
    goto L_0049105d;
L_0049105d:; /* --- block --- */
    /* 0049105d  cmp dword ptr [ebp - 0x14], 0x10 */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 00491061  mov eax, dword ptr [ebp - 0x28] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffd8u));
    /* 00491064  jae 0x491069 */
    if(CC_AE) goto L_00491069;
    goto L_00491066;
L_00491066:; /* --- block --- */
    /* 00491066  lea eax, [ebp - 0x28] */
    c->eax = (uint32_t)((c->ebp+0xffffffd8u));
    /* 00491069  cmp byte ptr [eax + ecx - 1], 0xa */
    { uint32_t _a=MR8(c->eax+c->ecx+0xffffffffu),_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0049106e  je 0x49107e */
    if(CC_E) goto L_0049107e;
    goto L_00491070;
L_00491069:; /* --- block --- */
    /* 00491069  cmp byte ptr [eax + ecx - 1], 0xa */
    { uint32_t _a=MR8(c->eax+c->ecx+0xffffffffu),_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0049106e  je 0x49107e */
    if(CC_E) goto L_0049107e;
    goto L_00491070;
L_00491070:; /* --- block --- */
    /* 00491070  push 0xd4ddb4 */
    PUSH32(0xd4ddb4u);
    /* 00491075  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 00491078  call dword ptr [0x12b967c] */
    { uint32_t _ct = MR32(0x12b967cu); PUSH32(0x49107eu); DISPATCH_CALL(c, _ct); }
    /* 0049107e  cmp dword ptr [ebp - 0x14], 0x10 */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00491082  mov eax, dword ptr [ebp - 0x28] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffd8u));
    /* 00491085  jae 0x49108a */
    if(CC_AE) goto L_0049108a;
    goto L_00491087;
L_0049107e:; /* --- block --- */
    /* 0049107e  cmp dword ptr [ebp - 0x14], 0x10 */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00491082  mov eax, dword ptr [ebp - 0x28] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffd8u));
    /* 00491085  jae 0x49108a */
    if(CC_AE) goto L_0049108a;
    goto L_00491087;
L_00491087:; /* --- block --- */
    /* 00491087  lea eax, [ebp - 0x28] */
    c->eax = (uint32_t)((c->ebp+0xffffffd8u));
    /* 0049108a  push eax */
    PUSH32(c->eax);
    /* 0049108b  jmp 0x490fe9 */
    goto L_00490fe9;
L_0049108a:; /* --- block --- */
    /* 0049108a  push eax */
    PUSH32(c->eax);
    /* 0049108b  jmp 0x490fe9 */
    goto L_00490fe9;
}
/* ===== sub_004947ba  (105 insns, 4 blocks) ===== */
void sub_004947ba(CPU *restrict c) {
    goto L_004947ba;
L_004947ba:; /* --- block --- */
    /* 004947ba  push 0x6c */
    PUSH32(0x6cu);
    /* 004947bc  mov eax, 0xbc3707 */
    c->eax = (uint32_t)(0xbc3707u);
    /* 004947c1  call 0x8adf90 */
    PUSH32(0x4947c6u); sub_008adf90(c);
    /* 004947c6  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 004947c8  push 1 */
    PUSH32(0x1u);
    /* 004947ca  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x3fu); c->edi = (uint32_t)(_r); }
    /* 004947cc  push edi */
    PUSH32(c->edi);
    /* 004947cd  push 0xd48e78 */
    PUSH32(0xd48e78u);
    /* 004947d2  lea ecx, [ebp + 8] */
    c->ecx = (uint32_t)((c->ebp+0x8u));
    /* 004947d5  mov dword ptr [ebp - 4], edi */
    MR32(c->ebp+0xfffffffcu) = (c->edi);
    /* 004947d8  call dword ptr [0x12b9614] */
    { uint32_t _ct = MR32(0x12b9614u); PUSH32(0x4947deu); DISPATCH_CALL(c, _ct); }
    /* 004947de  push eax */
    PUSH32(c->eax);
    /* 004947df  push edi */
    PUSH32(c->edi);
    /* 004947e0  lea eax, [ebp - 0x2c] */
    c->eax = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004947e3  push eax */
    PUSH32(c->eax);
    /* 004947e4  lea ecx, [ebp + 8] */
    c->ecx = (uint32_t)((c->ebp+0x8u));
    /* 004947e7  call dword ptr [0x12b9638] */
    { uint32_t _ct = MR32(0x12b9638u); PUSH32(0x4947edu); DISPATCH_CALL(c, _ct); }
    /* 004947ed  lea eax, [ebp - 0x78] */
    c->eax = (uint32_t)((c->ebp+0xffffff88u));
    /* 004947f0  push eax */
    PUSH32(c->eax);
    /* 004947f1  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004947f4  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 004947f8  call dword ptr [0x12b9678] */
    { uint32_t _ct = MR32(0x12b9678u); PUSH32(0x4947feu); DISPATCH_CALL(c, _ct); }
    /* 004947fe  mov ebx, dword ptr [eax] */
    c->ebx = (uint32_t)(MR32(c->eax));
    /* 00494800  mov eax, dword ptr [eax + 4] */
    c->eax = (uint32_t)(MR32(c->eax+0x4u));
    /* 00494803  mov dword ptr [ebp - 0x30], eax */
    MR32(c->ebp+0xffffffd0u) = (c->eax);
    /* 00494806  lea eax, [ebp - 0x68] */
    c->eax = (uint32_t)((c->ebp+0xffffff98u));
    /* 00494809  push eax */
    PUSH32(c->eax);
    /* 0049480a  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 0049480d  call dword ptr [0x12b9678] */
    { uint32_t _ct = MR32(0x12b9678u); PUSH32(0x494813u); DISPATCH_CALL(c, _ct); }
    /* 00494813  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 00494815  lea eax, [ebp - 0x58] */
    c->eax = (uint32_t)((c->ebp+0xffffffa8u));
    /* 00494818  push eax */
    PUSH32(c->eax);
    /* 00494819  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 0049481c  call dword ptr [0x12b9674] */
    { uint32_t _ct = MR32(0x12b9674u); PUSH32(0x494822u); DISPATCH_CALL(c, _ct); }
    /* 00494822  push dword ptr [edi + 4] */
    PUSH32(MR32(c->edi+0x4u));
    /* 00494825  mov edx, dword ptr [0x12b989c] */
    c->edx = (uint32_t)(MR32(0x12b989cu));
    /* 0049482b  push dword ptr [edi] */
    PUSH32(MR32(c->edi));
    /* 0049482d  lea ecx, [ebp - 0x70] */
    c->ecx = (uint32_t)((c->ebp+0xffffff90u));
    /* 00494830  push dword ptr [eax + 4] */
    PUSH32(MR32(c->eax+0x4u));
    /* 00494833  push dword ptr [eax] */
    PUSH32(MR32(c->eax));
    /* 00494835  call 0x4946c3 */
    PUSH32(0x49483au); sub_004946c3(c);
    /* 0049483a  push dword ptr [ebp - 0x30] */
    PUSH32(MR32(c->ebp+0xffffffd0u));
    /* 0049483d  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 00494840  push ebx */
    PUSH32(c->ebx);
    /* 00494841  push dword ptr [eax + 4] */
    PUSH32(MR32(c->eax+0x4u));
    /* 00494844  push dword ptr [eax] */
    PUSH32(MR32(c->eax));
    /* 00494846  lea eax, [ebp - 0x60] */
    c->eax = (uint32_t)((c->ebp+0xffffffa0u));
    /* 00494849  push eax */
    PUSH32(c->eax);
    /* 0049484a  call dword ptr [0x12b9670] */
    { uint32_t _ct = MR32(0x12b9670u); PUSH32(0x494850u); DISPATCH_CALL(c, _ct); }
    /* 00494850  lea edx, [ebp - 0x2c] */
    c->edx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 00494853  lea ecx, [ebp - 0x50] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb0u));
    /* 00494856  call 0x859640 */
    PUSH32(0x49485bu); sub_00859640(c);
    /* 0049485b  mov edi, dword ptr [esi + 8] */
    c->edi = (uint32_t)(MR32(c->esi+0x8u));
    /* 0049485e  mov ecx, dword ptr [esi + 4] */
    c->ecx = (uint32_t)(MR32(c->esi+0x4u));
    /* 00494861  push edi */
    PUSH32(c->edi);
    /* 00494862  push ecx */
    PUSH32(c->ecx);
    /* 00494863  mov edx, eax */
    c->edx = (uint32_t)(c->eax);
    /* 00494865  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 00494868  mov byte ptr [ebp - 4], 2 */
    MR8(c->ebp+0xfffffffcu) = (0x2u);
    /* 0049486c  call 0x493988 */
    PUSH32(0x494871u); sub_00493988(c);
    /* 00494871  cmp dword ptr [eax], edi */
    { uint32_t _a=MR32(c->eax),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00494873  lea ecx, [ebp - 0x50] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb0u));
    /* 00494876  setne bl */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 00494879  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 0049487d  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x494883u); DISPATCH_CALL(c, _ct); }
    /* 00494883  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00494885  jne 0x4948c9 */
    if(CC_NE) goto L_004948c9;
    goto L_00494887;
L_00494887:; /* --- block --- */
    /* 00494887  mov ecx, dword ptr [0x1174d94] */
    c->ecx = (uint32_t)(MR32(0x1174d94u));
    /* 0049488d  call 0x464120 */
    PUSH32(0x494892u); sub_00464120(c);
    /* 00494892  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 00494894  jne 0x4948c9 */
    if(CC_NE) goto L_004948c9;
    goto L_00494896;
L_00494896:; /* --- block --- */
    /* 00494896  lea edx, [ebp - 0x2c] */
    c->edx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 00494899  lea ecx, [ebp - 0x50] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb0u));
    /* 0049489c  call 0x859640 */
    PUSH32(0x4948a1u); sub_00859640(c);
    /* 004948a1  mov edi, dword ptr [esi + 0x18] */
    c->edi = (uint32_t)(MR32(c->esi+0x18u));
    /* 004948a4  mov esi, dword ptr [esi + 0x14] */
    c->esi = (uint32_t)(MR32(c->esi+0x14u));
    /* 004948a7  push edi */
    PUSH32(c->edi);
    /* 004948a8  push esi */
    PUSH32(c->esi);
    /* 004948a9  mov edx, eax */
    c->edx = (uint32_t)(c->eax);
    /* 004948ab  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 004948ae  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 004948b2  call 0x493988 */
    PUSH32(0x4948b7u); sub_00493988(c);
    /* 004948b7  cmp dword ptr [eax], edi */
    { uint32_t _a=MR32(c->eax),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004948b9  lea ecx, [ebp - 0x50] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb0u));
    /* 004948bc  setne bl */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 004948bf  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 004948c3  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4948c9u); DISPATCH_CALL(c, _ct); }
    /* 004948c9  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004948cc  mov byte ptr [ebp - 4], 0 */
    MR8(c->ebp+0xfffffffcu) = (0x0u);
    /* 004948d0  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4948d6u); DISPATCH_CALL(c, _ct); }
    /* 004948d6  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004948da  lea ecx, [ebp + 8] */
    c->ecx = (uint32_t)((c->ebp+0x8u));
    /* 004948dd  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4948e3u); DISPATCH_CALL(c, _ct); }
    /* 004948e3  mov al, bl */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((uint8_t)c->ebx)&0xffu);
    /* 004948e5  call 0x8ae013 */
    PUSH32(0x4948eau); sub_008ae013(c);
    /* 004948ea  ret 0x1c */
    POP32(c->eip); c->esp += 28u; return;
L_004948c9:; /* --- block --- */
    /* 004948c9  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004948cc  mov byte ptr [ebp - 4], 0 */
    MR8(c->ebp+0xfffffffcu) = (0x0u);
    /* 004948d0  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4948d6u); DISPATCH_CALL(c, _ct); }
    /* 004948d6  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004948da  lea ecx, [ebp + 8] */
    c->ecx = (uint32_t)((c->ebp+0x8u));
    /* 004948dd  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4948e3u); DISPATCH_CALL(c, _ct); }
    /* 004948e3  mov al, bl */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((uint8_t)c->ebx)&0xffu);
    /* 004948e5  call 0x8ae013 */
    PUSH32(0x4948eau); sub_008ae013(c);
    /* 004948ea  ret 0x1c */
    POP32(c->eip); c->esp += 28u; return;
}
/* ===== sub_0050fdd4  (146 insns, 13 blocks) ===== */
void sub_0050fdd4(CPU *restrict c) {
    goto L_0050fdd4;
L_0050fdd4:; /* --- block --- */
    /* 0050fdd4  push 0xfc */
    PUSH32(0xfcu);
    /* 0050fdd9  mov eax, 0xbd3f68 */
    c->eax = (uint32_t)(0xbd3f68u);
    /* 0050fdde  call 0x8adf27 */
    PUSH32(0x50fde3u); sub_008adf27(c);
    /* 0050fde3  mov eax, dword ptr [0x115ca84] */
    c->eax = (uint32_t)(MR32(0x115ca84u));
    /* 0050fde8  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0050fdea  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0050fdec  je 0x50fe17 */
    if(CC_E) goto L_0050fe17;
    goto L_0050fdee;
L_0050fdee:; /* --- block --- */
    /* 0050fdee  cmp dword ptr [eax + 8], ebx */
    { uint32_t _a=MR32(c->eax+0x8u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0050fdf1  je 0x50fe17 */
    if(CC_E) goto L_0050fe17;
    goto L_0050fdf3;
L_0050fdf3:; /* --- block --- */
    /* 0050fdf3  mov ecx, dword ptr [0x11df2c0] */
    c->ecx = (uint32_t)(MR32(0x11df2c0u));
    /* 0050fdf9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0050fdfb  push ebx */
    PUSH32(c->ebx);
    /* 0050fdfc  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x50fdffu); DISPATCH_CALL(c, _ct); }
    /* 0050fdff  mov eax, dword ptr [0x115ca84] */
    c->eax = (uint32_t)(MR32(0x115ca84u));
    /* 0050fe04  mov ecx, dword ptr [eax + 8] */
    c->ecx = (uint32_t)(MR32(c->eax+0x8u));
    /* 0050fe07  call 0x401046 */
    PUSH32(0x50fe0cu); sub_00401046(c);
    /* 0050fe0c  cmp al, bl */
    { uint32_t _a=(uint8_t)c->eax,_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0050fe0e  je 0x50fe17 */
    if(CC_E) goto L_0050fe17;
    goto L_0050fe10;
L_0050fe10:; /* --- block --- */
    /* 0050fe10  push ebx */
    PUSH32(c->ebx);
    /* 0050fe11  call dword ptr [0x12b98a8] */
    { uint32_t _ct = MR32(0x12b98a8u); PUSH32(0x50fe17u); DISPATCH_CALL(c, _ct); }
    /* 0050fe17  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 0050fe1d  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0050fe1f  je 0x50fe46 */
    if(CC_E) goto L_0050fe46;
    goto L_0050fe21;
L_0050fe17:; /* --- block --- */
    /* 0050fe17  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 0050fe1d  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0050fe1f  je 0x50fe46 */
    if(CC_E) goto L_0050fe46;
    goto L_0050fe21;
L_0050fe21:; /* --- block --- */
    /* 0050fe21  push dword ptr [0xd3a704] */
    PUSH32(MR32(0xd3a704u));
    /* 0050fe27  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0050fe29  call dword ptr [eax + 0xc] */
    { uint32_t _ct = MR32(c->eax+0xcu); PUSH32(0x50fe2cu); DISPATCH_CALL(c, _ct); }
    /* 0050fe2c  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0050fe2e  je 0x50fe46 */
    if(CC_E) goto L_0050fe46;
    goto L_0050fe30;
L_0050fe30:; /* --- block --- */
    /* 0050fe30  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 0050fe36  fld dword ptr [0xd2b170] */
    FPUSH((double)MRF32(0xd2b170u));
    /* 0050fe3c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0050fe3e  push ecx */
    PUSH32(c->ecx);
    /* 0050fe3f  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0050fe42  push ebx */
    PUSH32(c->ebx);
    /* 0050fe43  call dword ptr [eax + 0x2c] */
    { uint32_t _ct = MR32(c->eax+0x2cu); PUSH32(0x50fe46u); DISPATCH_CALL(c, _ct); }
    /* 0050fe46  mov ecx, dword ptr [0x115ca84] */
    c->ecx = (uint32_t)(MR32(0x115ca84u));
    /* 0050fe4c  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0050fe4e  je 0x50fe57 */
    if(CC_E) goto L_0050fe57;
    goto L_0050fe50;
L_0050fe46:; /* --- block --- */
    /* 0050fe46  mov ecx, dword ptr [0x115ca84] */
    c->ecx = (uint32_t)(MR32(0x115ca84u));
    /* 0050fe4c  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0050fe4e  je 0x50fe57 */
    if(CC_E) goto L_0050fe57;
    goto L_0050fe50;
L_0050fe50:; /* --- block --- */
    /* 0050fe50  push 1 */
    PUSH32(0x1u);
    /* 0050fe52  call 0x406c04 */
    PUSH32(0x50fe57u); sub_00406c04(c);
    /* 0050fe57  mov ecx, dword ptr [0x11e2418] */
    c->ecx = (uint32_t)(MR32(0x11e2418u));
    /* 0050fe5d  call 0x4bc8b7 */
    PUSH32(0x50fe62u); sub_004bc8b7(c);
    /* 0050fe62  fstp dword ptr [ebp - 0x10] */
    MRF32(c->ebp+0xfffffff0u) = (float)ST(0);
    FPOP();
    /* 0050fe65  call 0x46659c */
    PUSH32(0x50fe6au); sub_0046659c(c);
    /* 0050fe6a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0050fe6c  je 0x50ff1d */
    if(CC_E) goto L_0050ff1d;
    goto L_0050fe72;
L_0050fe57:; /* --- block --- */
    /* 0050fe57  mov ecx, dword ptr [0x11e2418] */
    c->ecx = (uint32_t)(MR32(0x11e2418u));
    /* 0050fe5d  call 0x4bc8b7 */
    PUSH32(0x50fe62u); sub_004bc8b7(c);
    /* 0050fe62  fstp dword ptr [ebp - 0x10] */
    MRF32(c->ebp+0xfffffff0u) = (float)ST(0);
    FPOP();
    /* 0050fe65  call 0x46659c */
    PUSH32(0x50fe6au); sub_0046659c(c);
    /* 0050fe6a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0050fe6c  je 0x50ff1d */
    if(CC_E) goto L_0050ff1d;
    goto L_0050fe72;
L_0050fe72:; /* --- block --- */
    /* 0050fe72  fld dword ptr [ebp - 0x10] */
    FPUSH((double)MRF32(c->ebp+0xfffffff0u));
    /* 0050fe75  call 0x8ae610 */
    PUSH32(0x50fe7au); sub_008ae610(c);
    /* 0050fe7a  mov esi, eax */
    c->esi = (uint32_t)(c->eax);
    /* 0050fe7c  cmp esi, dword ptr [0x10feedc] */
    { uint32_t _a=c->esi,_b=MR32(0x10feedcu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0050fe82  je 0x50ff1d */
    if(CC_E) goto L_0050ff1d;
    goto L_0050fe88;
L_0050fe88:; /* --- block --- */
    /* 0050fe88  push 0xd74819 */
    PUSH32(0xd74819u);
    /* 0050fe8d  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 0050fe90  mov dword ptr [0x10feedc], esi */
    MR32(0x10feedcu) = (c->esi);
    /* 0050fe96  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x50fe9cu); DISPATCH_CALL(c, _ct); }
    /* 0050fe9c  push 0xd76440 */
    PUSH32(0xd76440u);
    /* 0050fea1  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 0050fea4  mov dword ptr [ebp - 4], ebx */
    MR32(c->ebp+0xfffffffcu) = (c->ebx);
    /* 0050fea7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x50feadu); DISPATCH_CALL(c, _ct); }
    /* 0050fead  lea eax, [ebp - 0x48] */
    c->eax = (uint32_t)((c->ebp+0xffffffb8u));
    /* 0050feb0  push eax */
    PUSH32(c->eax);
    /* 0050feb1  push 0x6be */
    PUSH32(0x6beu);
    /* 0050feb6  lea eax, [ebp - 0x2c] */
    c->eax = (uint32_t)((c->ebp+0xffffffd4u));
    /* 0050feb9  push eax */
    PUSH32(c->eax);
    /* 0050feba  push 1 */
    PUSH32(0x1u);
    /* 0050febc  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0050fec2  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 0050fec6  call 0x864e67 */
    PUSH32(0x50fecbu); sub_00864e67(c);
    /* 0050fecb  push 0xd763c4 */
    PUSH32(0xd763c4u);
    /* 0050fed0  push esi */
    PUSH32(c->esi);
    /* 0050fed1  add eax, 0x40 */
    { uint32_t _a=c->eax,_b=0x40u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0050fed4  push 0xd7642c */
    PUSH32(0xd7642cu);
    /* 0050fed9  push eax */
    PUSH32(c->eax);
    /* 0050feda  mov byte ptr [ebp - 4], 2 */
    MR8(c->ebp+0xfffffffcu) = (0x2u);
    /* 0050fede  call 0x4010d2 */
    PUSH32(0x50fee3u); sub_004010d2(c);
    /* 0050fee3  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0050fee4  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0050fee5  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0050fee7  call dword ptr [0x12b95e4] */
    { uint32_t _ct = MR32(0x12b95e4u); PUSH32(0x50feedu); DISPATCH_CALL(c, _ct); }
    /* 0050feed  push eax */
    PUSH32(c->eax);
    /* 0050feee  call 0x4010d2 */
    PUSH32(0x50fef3u); sub_004010d2(c);
    /* 0050fef3  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0050fef4  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0050fef5  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0050fefb  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 0050feff  call 0x86527b */
    PUSH32(0x50ff04u); sub_0086527b(c);
    /* 0050ff04  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 0050ff07  mov byte ptr [ebp - 4], bl */
    MR8(c->ebp+0xfffffffcu) = ((uint8_t)c->ebx);
    /* 0050ff0a  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x50ff10u); DISPATCH_CALL(c, _ct); }
    /* 0050ff10  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0050ff14  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 0050ff17  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x50ff1du); DISPATCH_CALL(c, _ct); }
    /* 0050ff1d  mov ecx, dword ptr [0x11df164] */
    c->ecx = (uint32_t)(MR32(0x11df164u));
    /* 0050ff23  fldz  */
    FPUSH(0.0);
    /* 0050ff25  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0050ff27  push ecx */
    PUSH32(c->ecx);
    /* 0050ff28  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0050ff2b  lea edx, [ebp - 0x10] */
    c->edx = (uint32_t)((c->ebp+0xfffffff0u));
    /* 0050ff2e  push edx */
    PUSH32(c->edx);
    /* 0050ff2f  push 4 */
    PUSH32(0x4u);
    /* 0050ff31  push 0xa */
    PUSH32(0xau);
    /* 0050ff33  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x50ff36u); DISPATCH_CALL(c, _ct); }
    /* 0050ff36  fldz  */
    FPUSH(0.0);
    /* 0050ff38  mov ecx, dword ptr [0x11df164] */
    c->ecx = (uint32_t)(MR32(0x11df164u));
    /* 0050ff3e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0050ff40  push ecx */
    PUSH32(c->ecx);
    /* 0050ff41  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0050ff44  push ebx */
    PUSH32(c->ebx);
    /* 0050ff45  push 5 */
    PUSH32(0x5u);
    /* 0050ff47  push 5 */
    PUSH32(0x5u);
    /* 0050ff49  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x50ff4cu); DISPATCH_CALL(c, _ct); }
    /* 0050ff4c  call 0x8adfff */
    PUSH32(0x50ff51u); sub_008adfff(c);
    /* 0050ff51  ret  */
    POP32(c->eip); return;
L_0050ff1d:; /* --- block --- */
    /* 0050ff1d  mov ecx, dword ptr [0x11df164] */
    c->ecx = (uint32_t)(MR32(0x11df164u));
    /* 0050ff23  fldz  */
    FPUSH(0.0);
    /* 0050ff25  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0050ff27  push ecx */
    PUSH32(c->ecx);
    /* 0050ff28  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0050ff2b  lea edx, [ebp - 0x10] */
    c->edx = (uint32_t)((c->ebp+0xfffffff0u));
    /* 0050ff2e  push edx */
    PUSH32(c->edx);
    /* 0050ff2f  push 4 */
    PUSH32(0x4u);
    /* 0050ff31  push 0xa */
    PUSH32(0xau);
    /* 0050ff33  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x50ff36u); DISPATCH_CALL(c, _ct); }
    /* 0050ff36  fldz  */
    FPUSH(0.0);
    /* 0050ff38  mov ecx, dword ptr [0x11df164] */
    c->ecx = (uint32_t)(MR32(0x11df164u));
    /* 0050ff3e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0050ff40  push ecx */
    PUSH32(c->ecx);
    /* 0050ff41  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0050ff44  push ebx */
    PUSH32(c->ebx);
    /* 0050ff45  push 5 */
    PUSH32(0x5u);
    /* 0050ff47  push 5 */
    PUSH32(0x5u);
    /* 0050ff49  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x50ff4cu); DISPATCH_CALL(c, _ct); }
    /* 0050ff4c  call 0x8adfff */
    PUSH32(0x50ff51u); sub_008adfff(c);
    /* 0050ff51  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0044ea40  (47 insns, 9 blocks) ===== */
void sub_0044ea40(CPU *restrict c) {
    goto L_0044ea40;
L_0044ea40:; /* --- block --- */
    /* 0044ea40  push 4 */
    PUSH32(0x4u);
    /* 0044ea42  mov eax, 0xbb5829 */
    c->eax = (uint32_t)(0xbb5829u);
    /* 0044ea47  call 0x8adf27 */
    PUSH32(0x44ea4cu); sub_008adf27(c);
    /* 0044ea4c  mov edi, ecx */
    c->edi = (uint32_t)(c->ecx);
    /* 0044ea4e  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0044ea50  je 0x44ea56 */
    if(CC_E) goto L_0044ea56;
    goto L_0044ea52;
L_0044ea52:; /* --- block --- */
    /* 0044ea52  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0044ea54  jmp 0x44ea94 */
    goto L_0044ea94;
L_0044ea56:; /* --- block --- */
    /* 0044ea56  push 0x208 */
    PUSH32(0x208u);
    /* 0044ea5b  call 0x40329c */
    PUSH32(0x44ea60u); sub_0040329c(c);
    /* 0044ea60  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0044ea61  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0044ea63  mov dword ptr [ebp - 0x10], ecx */
    MR32(c->ebp+0xfffffff0u) = (c->ecx);
    /* 0044ea66  and dword ptr [ebp - 4], 0 */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) & (0x0u); FLAGS_LOG_M(_r,32,0x04u); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0044ea6a  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0044ea6c  je 0x44ea77 */
    if(CC_E) goto L_0044ea77;
    goto L_0044ea6e;
L_0044ea6e:; /* --- block --- */
    /* 0044ea6e  call 0x4e97e4 */
    PUSH32(0x44ea73u); sub_004e97e4(c);
    /* 0044ea73  mov esi, eax */
    c->esi = (uint32_t)(c->eax);
    /* 0044ea75  jmp 0x44ea79 */
    goto L_0044ea79;
L_0044ea77:; /* --- block --- */
    /* 0044ea77  xor esi, esi */
    { uint32_t _r=(c->esi) ^ (c->esi); FLAGS_LOG_M(_r,32,0x04u); c->esi = (uint32_t)(_r); }
    /* 0044ea79  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0044ea7b  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0044ea7f  push edi */
    PUSH32(c->edi);
    /* 0044ea80  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0044ea82  call dword ptr [eax + 0xc] */
    { uint32_t _ct = MR32(c->eax+0xcu); PUSH32(0x44ea85u); DISPATCH_CALL(c, _ct); }
    /* 0044ea85  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 0044ea87  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0044ea89  jne 0x44ea92 */
    if(CC_NE) goto L_0044ea92;
    goto L_0044ea8b;
L_0044ea79:; /* --- block --- */
    /* 0044ea79  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0044ea7b  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0044ea7f  push edi */
    PUSH32(c->edi);
    /* 0044ea80  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0044ea82  call dword ptr [eax + 0xc] */
    { uint32_t _ct = MR32(c->eax+0xcu); PUSH32(0x44ea85u); DISPATCH_CALL(c, _ct); }
    /* 0044ea85  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 0044ea87  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0044ea89  jne 0x44ea92 */
    if(CC_NE) goto L_0044ea92;
    goto L_0044ea8b;
L_0044ea8b:; /* --- block --- */
    /* 0044ea8b  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0044ea8d  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0044ea8f  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x44ea92u); DISPATCH_CALL(c, _ct); }
    /* 0044ea92  mov eax, edi */
    c->eax = (uint32_t)(c->edi);
    /* 0044ea94  call 0x8adfff */
    PUSH32(0x44ea99u); sub_008adfff(c);
    /* 0044ea99  ret  */
    POP32(c->eip); return;
L_0044ea92:; /* --- block --- */
    /* 0044ea92  mov eax, edi */
    c->eax = (uint32_t)(c->edi);
    /* 0044ea94  call 0x8adfff */
    PUSH32(0x44ea99u); sub_008adfff(c);
    /* 0044ea99  ret  */
    POP32(c->eip); return;
L_0044ea94:; /* --- block --- */
    /* 0044ea94  call 0x8adfff */
    PUSH32(0x44ea99u); sub_008adfff(c);
    /* 0044ea99  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0044ea9a  (47 insns, 9 blocks) ===== */
void sub_0044ea9a(CPU *restrict c) {
    goto L_0044ea9a;
L_0044ea9a:; /* --- block --- */
    /* 0044ea9a  push 4 */
    PUSH32(0x4u);
    /* 0044ea9c  mov eax, 0xbb584e */
    c->eax = (uint32_t)(0xbb584eu);
    /* 0044eaa1  call 0x8adf27 */
    PUSH32(0x44eaa6u); sub_008adf27(c);
    /* 0044eaa6  mov edi, ecx */
    c->edi = (uint32_t)(c->ecx);
    /* 0044eaa8  test edx, edx */
    { uint32_t _r=c->edx & c->edx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0044eaaa  je 0x44eab0 */
    if(CC_E) goto L_0044eab0;
    goto L_0044eaac;
L_0044eaac:; /* --- block --- */
    /* 0044eaac  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0044eaae  jmp 0x44eaee */
    goto L_0044eaee;
L_0044eab0:; /* --- block --- */
    /* 0044eab0  push 0x178 */
    PUSH32(0x178u);
    /* 0044eab5  call 0x40329c */
    PUSH32(0x44eabau); sub_0040329c(c);
    /* 0044eaba  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0044eabb  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0044eabd  mov dword ptr [ebp - 0x10], ecx */
    MR32(c->ebp+0xfffffff0u) = (c->ecx);
    /* 0044eac0  and dword ptr [ebp - 4], 0 */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) & (0x0u); FLAGS_LOG_M(_r,32,0x04u); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0044eac4  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0044eac6  je 0x44ead1 */
    if(CC_E) goto L_0044ead1;
    goto L_0044eac8;
L_0044eac8:; /* --- block --- */
    /* 0044eac8  call 0x4f0ee5 */
    PUSH32(0x44eacdu); sub_004f0ee5(c);
    /* 0044eacd  mov esi, eax */
    c->esi = (uint32_t)(c->eax);
    /* 0044eacf  jmp 0x44ead3 */
    goto L_0044ead3;
L_0044ead1:; /* --- block --- */
    /* 0044ead1  xor esi, esi */
    { uint32_t _r=(c->esi) ^ (c->esi); FLAGS_LOG_M(_r,32,0x04u); c->esi = (uint32_t)(_r); }
    /* 0044ead3  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0044ead5  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0044ead9  push edi */
    PUSH32(c->edi);
    /* 0044eada  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0044eadc  call dword ptr [eax + 0xc] */
    { uint32_t _ct = MR32(c->eax+0xcu); PUSH32(0x44eadfu); DISPATCH_CALL(c, _ct); }
    /* 0044eadf  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 0044eae1  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0044eae3  jne 0x44eaec */
    if(CC_NE) goto L_0044eaec;
    goto L_0044eae5;
L_0044ead3:; /* --- block --- */
    /* 0044ead3  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0044ead5  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0044ead9  push edi */
    PUSH32(c->edi);
    /* 0044eada  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0044eadc  call dword ptr [eax + 0xc] */
    { uint32_t _ct = MR32(c->eax+0xcu); PUSH32(0x44eadfu); DISPATCH_CALL(c, _ct); }
    /* 0044eadf  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 0044eae1  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0044eae3  jne 0x44eaec */
    if(CC_NE) goto L_0044eaec;
    goto L_0044eae5;
L_0044eae5:; /* --- block --- */
    /* 0044eae5  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0044eae7  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0044eae9  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x44eaecu); DISPATCH_CALL(c, _ct); }
    /* 0044eaec  mov eax, edi */
    c->eax = (uint32_t)(c->edi);
    /* 0044eaee  call 0x8adfff */
    PUSH32(0x44eaf3u); sub_008adfff(c);
    /* 0044eaf3  ret  */
    POP32(c->eip); return;
L_0044eaec:; /* --- block --- */
    /* 0044eaec  mov eax, edi */
    c->eax = (uint32_t)(c->edi);
    /* 0044eaee  call 0x8adfff */
    PUSH32(0x44eaf3u); sub_008adfff(c);
    /* 0044eaf3  ret  */
    POP32(c->eip); return;
L_0044eaee:; /* --- block --- */
    /* 0044eaee  call 0x8adfff */
    PUSH32(0x44eaf3u); sub_008adfff(c);
    /* 0044eaf3  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0082c2b9  (52 insns, 7 blocks) ===== */
void sub_0082c2b9(CPU *restrict c) {
    goto L_0082c2b9;
L_0082c2b9:; /* --- block --- */
    /* 0082c2b9  push 0x10 */
    PUSH32(0x10u);
    /* 0082c2bb  mov eax, 0xc5c33d */
    c->eax = (uint32_t)(0xc5c33du);
    /* 0082c2c0  call 0x8adf27 */
    PUSH32(0x82c2c5u); sub_008adf27(c);
    /* 0082c2c5  call dword ptr [0x12b922c] */
    { uint32_t _ct = MR32(0x12b922cu); PUSH32(0x82c2cbu); DISPATCH_CALL(c, _ct); }
    /* 0082c2cb  push 1 */
    PUSH32(0x1u);
    /* 0082c2cd  push eax */
    PUSH32(c->eax);
    /* 0082c2ce  call dword ptr [0x12b9228] */
    { uint32_t _ct = MR32(0x12b9228u); PUSH32(0x82c2d4u); DISPATCH_CALL(c, _ct); }
    /* 0082c2d4  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x3fu); c->ebx = (uint32_t)(_r); }
    /* 0082c2d6  mov dword ptr [ebp - 0x18], ebx */
    MR32(c->ebp+0xffffffe8u) = (c->ebx);
    /* 0082c2d9  mov dword ptr [ebp - 0x14], ebx */
    MR32(c->ebp+0xffffffecu) = (c->ebx);
    /* 0082c2dc  mov dword ptr [ebp - 0x10], ebx */
    MR32(c->ebp+0xfffffff0u) = (c->ebx);
    /* 0082c2df  mov esi, dword ptr [ebp + 8] */
    c->esi = (uint32_t)(MR32(c->ebp+0x8u));
    /* 0082c2e2  lea eax, [esi + 0xd8] */
    c->eax = (uint32_t)((c->esi+0xd8u));
    /* 0082c2e8  push eax */
    PUSH32(c->eax);
    /* 0082c2e9  lea ecx, [ebp - 0x1c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffe4u));
    /* 0082c2ec  mov dword ptr [ebp - 4], ebx */
    MR32(c->ebp+0xfffffffcu) = (c->ebx);
    /* 0082c2ef  call 0x82d271 */
    PUSH32(0x82c2f4u); sub_0082d271(c);
    /* 0082c2f4  jmp 0x82c33a */
    goto L_0082c33a;
L_0082c2f6:; /* --- block --- */
    /* 0082c2f6  mov ecx, dword ptr [0x11d99ec] */
    c->ecx = (uint32_t)(MR32(0x11d99ecu));
    /* 0082c2fc  fld dword ptr [0xd494ac] */
    FPUSH((double)MRF32(0xd494acu));
    /* 0082c302  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0082c304  push ecx */
    PUSH32(c->ecx);
    /* 0082c305  lea edx, [ebp - 0x1c] */
    c->edx = (uint32_t)((c->ebp+0xffffffe4u));
    /* 0082c308  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0082c30b  push edx */
    PUSH32(c->edx);
    /* 0082c30c  call dword ptr [eax + 0x24] */
    { uint32_t _ct = MR32(c->eax+0x24u); PUSH32(0x82c30fu); DISPATCH_CALL(c, _ct); }
    /* 0082c30f  push -1 */
    PUSH32(0xffffffffu);
    /* 0082c311  push dword ptr [esi + 0x108] */
    PUSH32(MR32(c->esi+0x108u));
    /* 0082c317  call dword ptr [0x12b9340] */
    { uint32_t _ct = MR32(0x12b9340u); PUSH32(0x82c31du); DISPATCH_CALL(c, _ct); }
    /* 0082c31d  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0082c31f  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0082c321  call dword ptr [eax + 0x38] */
    { uint32_t _ct = MR32(c->eax+0x38u); PUSH32(0x82c324u); DISPATCH_CALL(c, _ct); }
    /* 0082c324  cmp eax, 8 */
    { uint32_t _a=c->eax,_b=0x8u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0082c327  je 0x82c32e */
    if(CC_E) goto L_0082c32e;
    goto L_0082c329;
L_0082c31d:; /* --- block --- */
    /* 0082c31d  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0082c31f  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0082c321  call dword ptr [eax + 0x38] */
    { uint32_t _ct = MR32(c->eax+0x38u); PUSH32(0x82c324u); DISPATCH_CALL(c, _ct); }
    /* 0082c324  cmp eax, 8 */
    { uint32_t _a=c->eax,_b=0x8u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0082c327  je 0x82c32e */
    if(CC_E) goto L_0082c32e;
    goto L_0082c329;
L_0082c329:; /* --- block --- */
    /* 0082c329  cmp eax, 0xe */
    { uint32_t _a=c->eax,_b=0xeu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0082c32c  jne 0x82c31d */
    if(CC_NE) goto L_0082c31d;
    goto L_0082c32e;
L_0082c32e:; /* --- block --- */
    /* 0082c32e  push dword ptr [esi + 0x108] */
    PUSH32(MR32(c->esi+0x108u));
    /* 0082c334  call dword ptr [0x12b92d4] */
    { uint32_t _ct = MR32(0x12b92d4u); PUSH32(0x82c33au); DISPATCH_CALL(c, _ct); }
    /* 0082c33a  cmp byte ptr [esi + 0x110], bl */
    { uint32_t _a=MR8(c->esi+0x110u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0082c340  je 0x82c2f6 */
    if(CC_E) goto L_0082c2f6;
    goto L_0082c342;
L_0082c33a:; /* --- block --- */
    /* 0082c33a  cmp byte ptr [esi + 0x110], bl */
    { uint32_t _a=MR8(c->esi+0x110u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0082c340  je 0x82c2f6 */
    if(CC_E) goto L_0082c2f6;
    goto L_0082c342;
L_0082c342:; /* --- block --- */
    /* 0082c342  lea ecx, [ebp - 0x1c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffe4u));
    /* 0082c345  call 0x82cdc9 */
    PUSH32(0x82c34au); sub_0082cdc9(c);
    /* 0082c34a  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0082c34c  call 0x8adfff */
    PUSH32(0x82c351u); sub_008adfff(c);
    /* 0082c351  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_008b7bdc  (11 insns, 3 blocks) ===== */
void sub_008b7bdc(CPU *restrict c) {
    goto L_008b7bdc;
L_008b7bdc:; /* --- block --- */
    /* 008b7bdc  lea eax, [ecx + 0x94] */
    c->eax = (uint32_t)((c->ecx+0x94u));
    /* 008b7be2  cmp dword ptr [eax], 0 */
    { uint32_t _a=MR32(c->eax),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008b7be5  je 0x8b7bf4 */
    if(CC_E) goto L_008b7bf4;
    goto L_008b7be7;
L_008b7be7:; /* --- block --- */
    /* 008b7be7  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 008b7be9  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008b7beb  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 008b7bed  call dword ptr [edx + 0xc] */
    { uint32_t _ct = MR32(c->edx+0xcu); PUSH32(0x8b7bf0u); DISPATCH_CALL(c, _ct); }
    /* 008b7bf0  movzx eax, ax */
    c->eax = (uint32_t)((uint32_t)((uint16_t)c->eax));
    /* 008b7bf3  ret  */
    POP32(c->eip); return;
L_008b7bf4:; /* --- block --- */
    /* 008b7bf4  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008b7bf6  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008e9ee9  (6 insns, 3 blocks) ===== */
void sub_008e9ee9(CPU *restrict c) {
    goto L_008e9ee9;
L_008e9ee9:; /* --- block --- */
    /* 008e9ee9  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 008e9eeb  cmp byte ptr [ecx + 0x224], al */
    { uint32_t _a=MR8(c->ecx+0x224u),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008e9ef1  je 0x8e9ef9 */
    if(CC_E) goto L_008e9ef9;
    goto L_008e9ef3;
L_008e9ef3:; /* --- block --- */
    /* 008e9ef3  mov eax, dword ptr [ecx + 0x220] */
    c->eax = (uint32_t)(MR32(c->ecx+0x220u));
    /* 008e9ef9  ret  */
    POP32(c->eip); return;
L_008e9ef9:; /* --- block --- */
    /* 008e9ef9  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008c2339  (47 insns, 1 blocks) ===== */
void sub_008c2339(CPU *restrict c) {
    goto L_008c2339;
L_008c2339:; /* --- block --- */
    /* 008c2339  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c233b  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c233d  shr edx, 0x18 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 008c2340  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2343  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2345  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2347  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c2349  shr edx, 0x10 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 008c234c  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c234f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2351  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2353  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c2355  shr edx, 8 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 008c2358  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c235b  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c235d  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c235f  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c2361  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2364  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2366  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c2368  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c236a  shrd edx, edi, 0x18 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c236e  shr edi, 0x18 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2371  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2373  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2376  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2378  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c237a  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c237c  shrd edx, edi, 0x10 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2380  shr edi, 0x10 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2383  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2385  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2388  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c238a  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c238c  shrd edx, esi, 8 */
    { uint32_t _d=c->edx, _v=c->esi, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2390  shr esi, 8 */
    { uint32_t _v=c->esi & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x01u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->esi = (uint32_t)(_rm); } }
    /* 008c2393  mov esi, dword ptr [eax] */
    c->esi = (uint32_t)(MR32(c->eax));
    /* 008c2395  mov byte ptr [ecx + esi], dl */
    MR8(c->ecx+c->esi) = ((uint8_t)c->edx);
    /* 008c2398  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x01u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c239a  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008c239c  mov byte ptr [ecx + edx], bl */
    MR8(c->ecx+c->edx) = ((uint8_t)c->ebx);
    /* 008c239f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c23a1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c23a2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c23a3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c23a4  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 008c23a5  ret 0x14 */
    POP32(c->eip); c->esp += 20u; return;
}
/* ===== sub_008c2345  (42 insns, 1 blocks) ===== */
void sub_008c2345(CPU *restrict c) {
    goto L_008c2345;
L_008c2345:; /* --- block --- */
    /* 008c2345  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2347  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c2349  shr edx, 0x10 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 008c234c  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c234f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2351  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2353  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c2355  shr edx, 8 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 008c2358  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c235b  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c235d  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c235f  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c2361  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2364  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2366  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c2368  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c236a  shrd edx, edi, 0x18 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c236e  shr edi, 0x18 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2371  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2373  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2376  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2378  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c237a  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c237c  shrd edx, edi, 0x10 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2380  shr edi, 0x10 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2383  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2385  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2388  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c238a  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c238c  shrd edx, esi, 8 */
    { uint32_t _d=c->edx, _v=c->esi, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2390  shr esi, 8 */
    { uint32_t _v=c->esi & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x01u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->esi = (uint32_t)(_rm); } }
    /* 008c2393  mov esi, dword ptr [eax] */
    c->esi = (uint32_t)(MR32(c->eax));
    /* 008c2395  mov byte ptr [ecx + esi], dl */
    MR8(c->ecx+c->esi) = ((uint8_t)c->edx);
    /* 008c2398  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x01u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c239a  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008c239c  mov byte ptr [ecx + edx], bl */
    MR8(c->ecx+c->edx) = ((uint8_t)c->ebx);
    /* 008c239f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c23a1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c23a2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c23a3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c23a4  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 008c23a5  ret 0x14 */
    POP32(c->eip); c->esp += 20u; return;
}
/* ===== sub_008c2351  (37 insns, 1 blocks) ===== */
void sub_008c2351(CPU *restrict c) {
    goto L_008c2351;
L_008c2351:; /* --- block --- */
    /* 008c2351  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2353  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c2355  shr edx, 8 */
    { uint32_t _v=c->edx & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edx = (uint32_t)(_rm); } }
    /* 008c2358  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c235b  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c235d  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c235f  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c2361  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2364  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2366  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c2368  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c236a  shrd edx, edi, 0x18 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c236e  shr edi, 0x18 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2371  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2373  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2376  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2378  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c237a  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c237c  shrd edx, edi, 0x10 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2380  shr edi, 0x10 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2383  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2385  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2388  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c238a  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c238c  shrd edx, esi, 8 */
    { uint32_t _d=c->edx, _v=c->esi, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2390  shr esi, 8 */
    { uint32_t _v=c->esi & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x01u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->esi = (uint32_t)(_rm); } }
    /* 008c2393  mov esi, dword ptr [eax] */
    c->esi = (uint32_t)(MR32(c->eax));
    /* 008c2395  mov byte ptr [ecx + esi], dl */
    MR8(c->ecx+c->esi) = ((uint8_t)c->edx);
    /* 008c2398  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x01u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c239a  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008c239c  mov byte ptr [ecx + edx], bl */
    MR8(c->ecx+c->edx) = ((uint8_t)c->ebx);
    /* 008c239f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c23a1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c23a2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c23a3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c23a4  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 008c23a5  ret 0x14 */
    POP32(c->eip); c->esp += 20u; return;
}
/* ===== sub_008c235d  (32 insns, 1 blocks) ===== */
void sub_008c235d(CPU *restrict c) {
    goto L_008c235d;
L_008c235d:; /* --- block --- */
    /* 008c235d  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c235f  mov edx, esi */
    c->edx = (uint32_t)(c->esi);
    /* 008c2361  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2364  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2366  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c2368  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c236a  shrd edx, edi, 0x18 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c236e  shr edi, 0x18 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2371  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2373  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2376  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2378  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c237a  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c237c  shrd edx, edi, 0x10 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2380  shr edi, 0x10 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2383  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2385  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2388  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c238a  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c238c  shrd edx, esi, 8 */
    { uint32_t _d=c->edx, _v=c->esi, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2390  shr esi, 8 */
    { uint32_t _v=c->esi & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x01u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->esi = (uint32_t)(_rm); } }
    /* 008c2393  mov esi, dword ptr [eax] */
    c->esi = (uint32_t)(MR32(c->eax));
    /* 008c2395  mov byte ptr [ecx + esi], dl */
    MR8(c->ecx+c->esi) = ((uint8_t)c->edx);
    /* 008c2398  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x01u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c239a  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008c239c  mov byte ptr [ecx + edx], bl */
    MR8(c->ecx+c->edx) = ((uint8_t)c->ebx);
    /* 008c239f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c23a1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c23a2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c23a3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c23a4  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 008c23a5  ret 0x14 */
    POP32(c->eip); c->esp += 20u; return;
}
/* ===== sub_008c2366  (28 insns, 1 blocks) ===== */
void sub_008c2366(CPU *restrict c) {
    goto L_008c2366;
L_008c2366:; /* --- block --- */
    /* 008c2366  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c2368  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c236a  shrd edx, edi, 0x18 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c236e  shr edi, 0x18 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2371  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2373  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2376  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c2378  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c237a  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c237c  shrd edx, edi, 0x10 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2380  shr edi, 0x10 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2383  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2385  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2388  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c238a  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c238c  shrd edx, esi, 8 */
    { uint32_t _d=c->edx, _v=c->esi, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2390  shr esi, 8 */
    { uint32_t _v=c->esi & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x01u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->esi = (uint32_t)(_rm); } }
    /* 008c2393  mov esi, dword ptr [eax] */
    c->esi = (uint32_t)(MR32(c->eax));
    /* 008c2395  mov byte ptr [ecx + esi], dl */
    MR8(c->ecx+c->esi) = ((uint8_t)c->edx);
    /* 008c2398  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x01u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c239a  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008c239c  mov byte ptr [ecx + edx], bl */
    MR8(c->ecx+c->edx) = ((uint8_t)c->ebx);
    /* 008c239f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c23a1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c23a2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c23a3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c23a4  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 008c23a5  ret 0x14 */
    POP32(c->eip); c->esp += 20u; return;
}
/* ===== sub_008c2378  (21 insns, 1 blocks) ===== */
void sub_008c2378(CPU *restrict c) {
    goto L_008c2378;
L_008c2378:; /* --- block --- */
    /* 008c2378  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c237a  mov edi, esi */
    c->edi = (uint32_t)(c->esi);
    /* 008c237c  shrd edx, edi, 0x10 */
    { uint32_t _d=c->edx, _v=c->edi, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2380  shr edi, 0x10 */
    { uint32_t _v=c->edi & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->edi = (uint32_t)(_rm); } }
    /* 008c2383  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 008c2385  mov byte ptr [ecx + edi], dl */
    MR8(c->ecx+c->edi) = ((uint8_t)c->edx);
    /* 008c2388  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c238a  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c238c  shrd edx, esi, 8 */
    { uint32_t _d=c->edx, _v=c->esi, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2390  shr esi, 8 */
    { uint32_t _v=c->esi & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x01u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->esi = (uint32_t)(_rm); } }
    /* 008c2393  mov esi, dword ptr [eax] */
    c->esi = (uint32_t)(MR32(c->eax));
    /* 008c2395  mov byte ptr [ecx + esi], dl */
    MR8(c->ecx+c->esi) = ((uint8_t)c->edx);
    /* 008c2398  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x01u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c239a  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008c239c  mov byte ptr [ecx + edx], bl */
    MR8(c->ecx+c->edx) = ((uint8_t)c->ebx);
    /* 008c239f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c23a1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c23a2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c23a3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c23a4  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 008c23a5  ret 0x14 */
    POP32(c->eip); c->esp += 20u; return;
}
/* ===== sub_008c238a  (14 insns, 1 blocks) ===== */
void sub_008c238a(CPU *restrict c) {
    goto L_008c238a;
L_008c238a:; /* --- block --- */
    /* 008c238a  mov edx, ebx */
    c->edx = (uint32_t)(c->ebx);
    /* 008c238c  shrd edx, esi, 8 */
    { uint32_t _d=c->edx, _v=c->esi, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d >> _s) | (_v << (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (_s-1u))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2390  shr esi, 8 */
    { uint32_t _v=c->esi & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (_s - 1u)) & 1u); uint32_t _r=_v >> _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x01u); c->cf=_cf & 1u; c->of=((_v >> (31u)) & 1u); c->af=0; c->esi = (uint32_t)(_rm); } }
    /* 008c2393  mov esi, dword ptr [eax] */
    c->esi = (uint32_t)(MR32(c->eax));
    /* 008c2395  mov byte ptr [ecx + esi], dl */
    MR8(c->ecx+c->esi) = ((uint8_t)c->edx);
    /* 008c2398  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x01u|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c239a  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008c239c  mov byte ptr [ecx + edx], bl */
    MR8(c->ecx+c->edx) = ((uint8_t)c->ebx);
    /* 008c239f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c23a1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c23a2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c23a3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c23a4  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 008c23a5  ret 0x14 */
    POP32(c->eip); c->esp += 20u; return;
}
/* ===== sub_008c239a  (8 insns, 1 blocks) ===== */
void sub_008c239a(CPU *restrict c) {
    goto L_008c239a;
L_008c239a:; /* --- block --- */
    /* 008c239a  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 008c239c  mov byte ptr [ecx + edx], bl */
    MR8(c->ecx+c->edx) = ((uint8_t)c->ebx);
    /* 008c239f  inc dword ptr [eax] */
    { uint32_t _a=MR32(c->eax),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->eax) = (_r); }
    /* 008c23a1  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c23a2  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c23a3  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c23a4  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 008c23a5  ret 0x14 */
    POP32(c->eip); c->esp += 20u; return;
}
/* ===== sub_008fec81  (12 insns, 5 blocks) ===== */
void sub_008fec81(CPU *restrict c) {
    goto L_008fec81;
L_008fec81:; /* --- block --- */
    /* 008fec81  lea eax, [ecx + 0x55] */
    c->eax = (uint32_t)((c->ecx+0x55u));
    /* 008fec84  xor cl, cl */
    { uint32_t _r=((uint8_t)c->ecx) ^ ((uint8_t)c->ecx); FLAGS_LOG_M(_r,8,0x00u); c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 008fec86  cmp byte ptr [eax], cl */
    { uint32_t _a=MR8(c->eax),_b=(uint8_t)c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008fec88  jne 0x8fec9f */
    if(CC_NE) goto L_008fec9f;
    goto L_008fec8a;
L_008fec8a:; /* --- block --- */
    /* 008fec8a  cmp byte ptr [eax + 0x21], cl */
    { uint32_t _a=MR8(c->eax+0x21u),_b=(uint8_t)c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008fec8d  jne 0x8fec9f */
    if(CC_NE) goto L_008fec9f;
    goto L_008fec8f;
L_008fec8f:; /* --- block --- */
    /* 008fec8f  cmp byte ptr [eax + 0x42], cl */
    { uint32_t _a=MR8(c->eax+0x42u),_b=(uint8_t)c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 008fec92  jne 0x8fec9f */
    if(CC_NE) goto L_008fec9f;
    goto L_008fec94;
L_008fec94:; /* --- block --- */
    /* 008fec94  mov ecx, dword ptr [0x11fcce0] */
    c->ecx = (uint32_t)(MR32(0x11fcce0u));
    /* 008fec9a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 008fec9c  jmp dword ptr [eax + 0x4c] */
    DISPATCH_TAIL(c, MR32(c->eax+0x4cu));   /* indirect tail call */
L_008fec9f:; /* --- block --- */
    /* 008fec9f  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0090a595  (2 insns, 1 blocks) ===== */
void sub_0090a595(CPU *restrict c) {
    goto L_0090a595;
L_0090a595:; /* --- block --- */
    /* 0090a595  mov eax, dword ptr [ecx + 0x1c] */
    c->eax = (uint32_t)(MR32(c->ecx+0x1cu));
    /* 0090a598  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0090a599  (3 insns, 1 blocks) ===== */
void sub_0090a599(CPU *restrict c) {
    goto L_0090a599;
L_0090a599:; /* --- block --- */
    /* 0090a599  mov ecx, dword ptr [ecx + 0x1c] */
    c->ecx = (uint32_t)(MR32(c->ecx+0x1cu));
    /* 0090a59c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0090a59e  jmp dword ptr [eax + 4] */
    DISPATCH_TAIL(c, MR32(c->eax+0x4u));   /* indirect tail call */
}
/* ===== sub_0090a5a1  (3 insns, 1 blocks) ===== */
void sub_0090a5a1(CPU *restrict c) {
    goto L_0090a5a1;
L_0090a5a1:; /* --- block --- */
    /* 0090a5a1  mov ecx, dword ptr [ecx + 0x1c] */
    c->ecx = (uint32_t)(MR32(c->ecx+0x1cu));
    /* 0090a5a4  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0090a5a6  jmp dword ptr [eax + 8] */
    DISPATCH_TAIL(c, MR32(c->eax+0x8u));   /* indirect tail call */
}
/* ===== sub_0090a5a9  (2 insns, 1 blocks) ===== */
void sub_0090a5a9(CPU *restrict c) {
    goto L_0090a5a9;
L_0090a5a9:; /* --- block --- */
    /* 0090a5a9  mov eax, dword ptr [ecx + 0x10] */
    c->eax = (uint32_t)(MR32(c->ecx+0x10u));
    /* 0090a5ac  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0090a5ad  (2 insns, 1 blocks) ===== */
void sub_0090a5ad(CPU *restrict c) {
    goto L_0090a5ad;
L_0090a5ad:; /* --- block --- */
    /* 0090a5ad  mov eax, dword ptr [ecx + 0x14] */
    c->eax = (uint32_t)(MR32(c->ecx+0x14u));
    /* 0090a5b0  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0090a5b1  (3 insns, 1 blocks) ===== */
void sub_0090a5b1(CPU *restrict c) {
    goto L_0090a5b1;
L_0090a5b1:; /* --- block --- */
    /* 0090a5b1  mov eax, dword ptr [ecx + 0x20] */
    c->eax = (uint32_t)(MR32(c->ecx+0x20u));
    /* 0090a5b4  mov edx, dword ptr [ecx + 0x24] */
    c->edx = (uint32_t)(MR32(c->ecx+0x24u));
    /* 0090a5b7  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0090a5b8  (2 insns, 1 blocks) ===== */
void sub_0090a5b8(CPU *restrict c) {
    goto L_0090a5b8;
L_0090a5b8:; /* --- block --- */
    /* 0090a5b8  mov eax, dword ptr [ecx + 0x34] */
    c->eax = (uint32_t)(MR32(c->ecx+0x34u));
    /* 0090a5bb  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0090a612  (18 insns, 4 blocks) ===== */
void sub_0090a612(CPU *restrict c) {
    goto L_0090a612;
L_0090a612:; /* --- block --- */
    /* 0090a612  sub ecx, 4 */
    { uint32_t _a=c->ecx,_b=0x4u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0090a615  jmp 0x90ac06 */
    goto L_0090ac06;
L_0090ac06:; /* --- block --- */
    /* 0090ac06  push esi */
    PUSH32(c->esi);
    /* 0090ac07  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 0090ac09  call 0x90a61a */
    PUSH32(0x90ac0eu); sub_0090a61a(c);
    /* 0090ac0e  test byte ptr [esp + 8], 1 */
    { uint32_t _r=MR8(c->esp+0x8u) & 0x1u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0090ac13  je 0x90ac1f */
    if(CC_E) goto L_0090ac1f;
    goto L_0090ac15;
L_0090ac15:; /* --- block --- */
    /* 0090ac15  push 0x40 */
    PUSH32(0x40u);
    /* 0090ac17  push esi */
    PUSH32(c->esi);
    /* 0090ac18  call 0x8cbdd2 */
    PUSH32(0x90ac1du); sub_008cbdd2(c);
    /* 0090ac1d  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0090ac1e  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0090ac1f  mov eax, esi */
    c->eax = (uint32_t)(c->esi);
    /* 0090ac21  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0090ac22  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_0090ac1f:; /* --- block --- */
    /* 0090ac1f  mov eax, esi */
    c->eax = (uint32_t)(c->esi);
    /* 0090ac21  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0090ac22  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_0090aa1d  (141 insns, 4 blocks) ===== */
void sub_0090aa1d(CPU *restrict c) {
    goto L_0090aa1d;
L_0090aa1d:; /* --- block --- */
    /* 0090aa1d  push ebp */
    PUSH32(c->ebp);
    /* 0090aa1e  lea ebp, [esp - 0x74] */
    c->ebp = (uint32_t)((c->esp+0xffffff8cu));
    /* 0090aa22  sub esp, 0xac */
    { uint32_t _a=c->esp,_b=0xacu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0090aa28  push ebx */
    PUSH32(c->ebx);
    /* 0090aa29  push esi */
    PUSH32(c->esi);
    /* 0090aa2a  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 0090aa2c  push edi */
    PUSH32(c->edi);
    /* 0090aa2d  mov edi, dword ptr [ebp + 0x7c] */
    c->edi = (uint32_t)(MR32(c->ebp+0x7cu));
    /* 0090aa30  lea eax, [esi + 0x10] */
    c->eax = (uint32_t)((c->esi+0x10u));
    /* 0090aa33  push eax */
    PUSH32(c->eax);
    /* 0090aa34  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aa36  call 0x8c2836 */
    PUSH32(0x90aa3bu); sub_008c2836(c);
    /* 0090aa3b  lea eax, [esi + 0x14] */
    c->eax = (uint32_t)((c->esi+0x14u));
    /* 0090aa3e  push eax */
    PUSH32(c->eax);
    /* 0090aa3f  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aa41  call 0x8c2836 */
    PUSH32(0x90aa46u); sub_008c2836(c);
    /* 0090aa46  push 0x80 */
    PUSH32(0x80u);
    /* 0090aa4b  lea eax, [ebp - 0x38] */
    c->eax = (uint32_t)((c->ebp+0xffffffc8u));
    /* 0090aa4e  push eax */
    PUSH32(c->eax);
    /* 0090aa4f  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aa51  call 0x8c2c94 */
    PUSH32(0x90aa56u); sub_008c2c94(c);
    /* 0090aa56  lea eax, [ebp + 0x68] */
    c->eax = (uint32_t)((c->ebp+0x68u));
    /* 0090aa59  push eax */
    PUSH32(c->eax);
    /* 0090aa5a  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aa5c  call 0x8c2866 */
    PUSH32(0x90aa61u); sub_008c2866(c);
    /* 0090aa61  lea eax, [ebp + 0x7f] */
    c->eax = (uint32_t)((c->ebp+0x7fu));
    /* 0090aa64  push eax */
    PUSH32(c->eax);
    /* 0090aa65  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aa67  call 0x8c2c8f */
    PUSH32(0x90aa6cu); sub_008c2c8f(c);
    /* 0090aa6c  movsx eax, byte ptr [ebp + 0x7f] */
    c->eax = (uint32_t)((uint32_t)(int32_t)(int8_t)(MR8(c->ebp+0x7fu)));
    /* 0090aa70  mov dword ptr [esi + 0x28], eax */
    MR32(c->esi+0x28u) = (c->eax);
    /* 0090aa73  call 0x8b0ef5 */
    PUSH32(0x90aa78u); sub_008b0ef5(c);
    /* 0090aa78  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0090aa7a  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0090aa7c  call dword ptr [edx + 0x44] */
    { uint32_t _ct = MR32(c->edx+0x44u); PUSH32(0x90aa7fu); DISPATCH_CALL(c, _ct); }
    /* 0090aa7f  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0090aa81  mov eax, dword ptr [esi + 4] */
    c->eax = (uint32_t)(MR32(c->esi+0x4u));
    /* 0090aa84  cmp dword ptr [eax + 0x9c], 1 */
    { uint32_t _a=MR32(c->eax+0x9cu),_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0090aa8b  lea ecx, [ebp + 0x48] */
    c->ecx = (uint32_t)((c->ebp+0x48u));
    /* 0090aa8e  jne 0x90aa99 */
    if(CC_NE) goto L_0090aa99;
    goto L_0090aa90;
L_0090aa90:; /* --- block --- */
    /* 0090aa90  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0090aa92  push eax */
    PUSH32(c->eax);
    /* 0090aa93  push eax */
    PUSH32(c->eax);
    /* 0090aa94  push eax */
    PUSH32(c->eax);
    /* 0090aa95  push 6 */
    PUSH32(0x6u);
    /* 0090aa97  jmp 0x90aaa0 */
    goto L_0090aaa0;
L_0090aa99:; /* --- block --- */
    /* 0090aa99  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0090aa9b  push eax */
    PUSH32(c->eax);
    /* 0090aa9c  push eax */
    PUSH32(c->eax);
    /* 0090aa9d  push eax */
    PUSH32(c->eax);
    /* 0090aa9e  push 2 */
    PUSH32(0x2u);
    /* 0090aaa0  call 0x8fad9d */
    PUSH32(0x90aaa5u); sub_008fad9d(c);
    /* 0090aaa5  lea eax, [ebp - 0x38] */
    c->eax = (uint32_t)((c->ebp+0xffffffc8u));
    /* 0090aaa8  push eax */
    PUSH32(c->eax);
    /* 0090aaa9  push dword ptr [ebp + 0x6c] */
    PUSH32(MR32(c->ebp+0x6cu));
    /* 0090aaac  lea eax, [ebp + 0x48] */
    c->eax = (uint32_t)((c->ebp+0x48u));
    /* 0090aaaf  push dword ptr [ebp + 0x68] */
    PUSH32(MR32(c->ebp+0x68u));
    /* 0090aab2  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0090aab4  push eax */
    PUSH32(c->eax);
    /* 0090aab5  call 0x8cdbc0 */
    PUSH32(0x90aabau); sub_008cdbc0(c);
    /* 0090aaba  lea ecx, [ebp + 0x48] */
    c->ecx = (uint32_t)((c->ebp+0x48u));
    /* 0090aabd  mov dword ptr [esi + 0x18], eax */
    MR32(c->esi+0x18u) = (c->eax);
    /* 0090aac0  call 0x8fadc4 */
    PUSH32(0x90aac5u); sub_008fadc4(c);
    /* 0090aac5  lea eax, [ebp + 0x60] */
    c->eax = (uint32_t)((c->ebp+0x60u));
    /* 0090aac8  push eax */
    PUSH32(c->eax);
    /* 0090aac9  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aacb  call 0x8c289f */
    PUSH32(0x90aad0u); sub_008c289f(c);
    /* 0090aad0  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 0090aad3  lea eax, [ebp + 0x60] */
    c->eax = (uint32_t)((c->ebp+0x60u));
    /* 0090aad6  push eax */
    PUSH32(c->eax);
    /* 0090aad7  call 0x8fe6cf */
    PUSH32(0x90aadcu); sub_008fe6cf(c);
    /* 0090aadc  lea eax, [ebp + 0x73] */
    c->eax = (uint32_t)((c->ebp+0x73u));
    /* 0090aadf  push eax */
    PUSH32(c->eax);
    /* 0090aae0  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aae2  call 0x8c2788 */
    PUSH32(0x90aae7u); sub_008c2788(c);
    /* 0090aae7  movsx eax, byte ptr [ebp + 0x73] */
    c->eax = (uint32_t)((uint32_t)(int32_t)(int8_t)(MR8(c->ebp+0x73u)));
    /* 0090aaeb  push edi */
    PUSH32(c->edi);
    /* 0090aaec  lea ecx, [esi - 4] */
    c->ecx = (uint32_t)((c->esi+0xfffffffcu));
    /* 0090aaef  mov dword ptr [esi + 0x30], eax */
    MR32(c->esi+0x30u) = (c->eax);
    /* 0090aaf2  call 0x90a210 */
    PUSH32(0x90aaf7u); sub_0090a210(c);
    /* 0090aaf7  lea eax, [esi + 0x37] */
    c->eax = (uint32_t)((c->esi+0x37u));
    /* 0090aafa  push eax */
    PUSH32(c->eax);
    /* 0090aafb  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aafd  call 0x8c2c6e */
    PUSH32(0x90ab02u); sub_008c2c6e(c);
    /* 0090ab02  add esi, 0x1c */
    { uint32_t _a=c->esi,_b=0x1cu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0090ab05  push esi */
    PUSH32(c->esi);
    /* 0090ab06  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090ab08  call 0x8c2866 */
    PUSH32(0x90ab0du); sub_008c2866(c);
    /* 0090ab0d  mov eax, dword ptr [edi + 4] */
    c->eax = (uint32_t)(MR32(c->edi+0x4u));
    /* 0090ab10  mov eax, dword ptr [eax + 0x414] */
    c->eax = (uint32_t)(MR32(c->eax+0x414u));
    /* 0090ab16  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0090ab17  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0090ab18  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0090ab19  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 0090ab1c  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 0090ab1d  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_0090aaa0:; /* --- block --- */
    /* 0090aaa0  call 0x8fad9d */
    PUSH32(0x90aaa5u); sub_008fad9d(c);
    /* 0090aaa5  lea eax, [ebp - 0x38] */
    c->eax = (uint32_t)((c->ebp+0xffffffc8u));
    /* 0090aaa8  push eax */
    PUSH32(c->eax);
    /* 0090aaa9  push dword ptr [ebp + 0x6c] */
    PUSH32(MR32(c->ebp+0x6cu));
    /* 0090aaac  lea eax, [ebp + 0x48] */
    c->eax = (uint32_t)((c->ebp+0x48u));
    /* 0090aaaf  push dword ptr [ebp + 0x68] */
    PUSH32(MR32(c->ebp+0x68u));
    /* 0090aab2  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0090aab4  push eax */
    PUSH32(c->eax);
    /* 0090aab5  call 0x8cdbc0 */
    PUSH32(0x90aabau); sub_008cdbc0(c);
    /* 0090aaba  lea ecx, [ebp + 0x48] */
    c->ecx = (uint32_t)((c->ebp+0x48u));
    /* 0090aabd  mov dword ptr [esi + 0x18], eax */
    MR32(c->esi+0x18u) = (c->eax);
    /* 0090aac0  call 0x8fadc4 */
    PUSH32(0x90aac5u); sub_008fadc4(c);
    /* 0090aac5  lea eax, [ebp + 0x60] */
    c->eax = (uint32_t)((c->ebp+0x60u));
    /* 0090aac8  push eax */
    PUSH32(c->eax);
    /* 0090aac9  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aacb  call 0x8c289f */
    PUSH32(0x90aad0u); sub_008c289f(c);
    /* 0090aad0  mov ecx, dword ptr [esi + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esi+0x18u));
    /* 0090aad3  lea eax, [ebp + 0x60] */
    c->eax = (uint32_t)((c->ebp+0x60u));
    /* 0090aad6  push eax */
    PUSH32(c->eax);
    /* 0090aad7  call 0x8fe6cf */
    PUSH32(0x90aadcu); sub_008fe6cf(c);
    /* 0090aadc  lea eax, [ebp + 0x73] */
    c->eax = (uint32_t)((c->ebp+0x73u));
    /* 0090aadf  push eax */
    PUSH32(c->eax);
    /* 0090aae0  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aae2  call 0x8c2788 */
    PUSH32(0x90aae7u); sub_008c2788(c);
    /* 0090aae7  movsx eax, byte ptr [ebp + 0x73] */
    c->eax = (uint32_t)((uint32_t)(int32_t)(int8_t)(MR8(c->ebp+0x73u)));
    /* 0090aaeb  push edi */
    PUSH32(c->edi);
    /* 0090aaec  lea ecx, [esi - 4] */
    c->ecx = (uint32_t)((c->esi+0xfffffffcu));
    /* 0090aaef  mov dword ptr [esi + 0x30], eax */
    MR32(c->esi+0x30u) = (c->eax);
    /* 0090aaf2  call 0x90a210 */
    PUSH32(0x90aaf7u); sub_0090a210(c);
    /* 0090aaf7  lea eax, [esi + 0x37] */
    c->eax = (uint32_t)((c->esi+0x37u));
    /* 0090aafa  push eax */
    PUSH32(c->eax);
    /* 0090aafb  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090aafd  call 0x8c2c6e */
    PUSH32(0x90ab02u); sub_008c2c6e(c);
    /* 0090ab02  add esi, 0x1c */
    { uint32_t _a=c->esi,_b=0x1cu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0090ab05  push esi */
    PUSH32(c->esi);
    /* 0090ab06  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0090ab08  call 0x8c2866 */
    PUSH32(0x90ab0du); sub_008c2866(c);
    /* 0090ab0d  mov eax, dword ptr [edi + 4] */
    c->eax = (uint32_t)(MR32(c->edi+0x4u));
    /* 0090ab10  mov eax, dword ptr [eax + 0x414] */
    c->eax = (uint32_t)(MR32(c->eax+0x414u));
    /* 0090ab16  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0090ab17  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0090ab18  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0090ab19  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 0090ab1c  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 0090ab1d  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_004f0dfa  (10 insns, 4 blocks) ===== */
void sub_004f0dfa(CPU *restrict c) {
    goto L_004f0dfa;
L_004f0dfa:; /* --- block --- */
    /* 004f0dfa  mov eax, dword ptr [0x115ca84] */
    c->eax = (uint32_t)(MR32(0x115ca84u));
    /* 004f0dff  mov eax, dword ptr [eax + 0xf8] */
    c->eax = (uint32_t)(MR32(c->eax+0xf8u));
    /* 004f0e05  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x0cu); }
    /* 004f0e07  je 0x4f0e12 */
    if(CC_E) goto L_004f0e12;
    goto L_004f0e09;
L_004f0e09:; /* --- block --- */
    /* 004f0e09  cmp byte ptr [eax + 0x10], 0 */
    { uint32_t _a=MR8(c->eax+0x10u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004f0e0d  je 0x4f0e12 */
    if(CC_E) goto L_004f0e12;
    goto L_004f0e0f;
L_004f0e0f:; /* --- block --- */
    /* 004f0e0f  mov al, 1 */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((0x1u)&0xffu);
    /* 004f0e11  ret  */
    POP32(c->eip); return;
L_004f0e12:; /* --- block --- */
    /* 004f0e12  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 004f0e14  ret  */
    POP32(c->eip); return;
}
/* ===== sub_004f3073  (279 insns, 38 blocks) ===== */
void sub_004f3073(CPU *restrict c) {
    goto L_004f3073;
L_004f3073:; /* --- block --- */
    /* 004f3073  push 0x78 */
    PUSH32(0x78u);
    /* 004f3075  mov eax, 0xbd14be */
    c->eax = (uint32_t)(0xbd14beu);
    /* 004f307a  call 0x8adf27 */
    PUSH32(0x4f307fu); sub_008adf27(c);
    /* 004f307f  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 004f3081  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 004f3087  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 004f3089  mov byte ptr [ebp - 0xd], 1 */
    MR8(c->ebp+0xfffffff3u) = (0x1u);
    /* 004f308d  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f308f  je 0x4f3099 */
    if(CC_E) goto L_004f3099;
    goto L_004f3091;
L_004f3091:; /* --- block --- */
    /* 004f3091  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f3093  call dword ptr [eax + 0x88] */
    { uint32_t _ct = MR32(c->eax+0x88u); PUSH32(0x4f3099u); DISPATCH_CALL(c, _ct); }
    /* 004f3099  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f309b  call 0x4665ec */
    PUSH32(0x4f30a0u); sub_004665ec(c);
    /* 004f30a0  fstp qword ptr [ebp - 0x1c] */
    MRF64(c->ebp+0xffffffe4u) = ST(0);
    FPOP();
    /* 004f30a3  push 0xd6c46c */
    PUSH32(0xd6c46cu);
    /* 004f30a8  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004f30ab  mov byte ptr [ebp - 0xe], 1 */
    MR8(c->ebp+0xfffffff2u) = (0x1u);
    /* 004f30af  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4f30b5u); DISPATCH_CALL(c, _ct); }
    /* 004f30b5  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 004f30bb  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f30bd  lea edx, [ebp - 0xe] */
    c->edx = (uint32_t)((c->ebp+0xfffffff2u));
    /* 004f30c0  push edx */
    PUSH32(c->edx);
    /* 004f30c1  lea edx, [ebp - 0x44] */
    c->edx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004f30c4  push edx */
    PUSH32(c->edx);
    /* 004f30c5  mov dword ptr [ebp - 4], ebx */
    MR32(c->ebp+0xfffffffcu) = (c->ebx);
    /* 004f30c8  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x4f30cbu); DISPATCH_CALL(c, _ct); }
    /* 004f30cb  mov al, byte ptr [eax] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 004f30cd  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004f30d1  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004f30d4  mov byte ptr [esi + 0xfd], al */
    MR8(c->esi+0xfdu) = ((uint8_t)c->eax);
    /* 004f30da  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4f30e0u); DISPATCH_CALL(c, _ct); }
    /* 004f30e0  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 004f30e6  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f30e8  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x4f30ebu); DISPATCH_CALL(c, _ct); }
    /* 004f30eb  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004f30ed  call 0x4665a9 */
    PUSH32(0x4f30f2u); sub_004665a9(c);
    /* 004f30f2  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004f30f4  je 0x4f315a */
    if(CC_E) goto L_004f315a;
    goto L_004f30f6;
L_004f3099:; /* --- block --- */
    /* 004f3099  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f309b  call 0x4665ec */
    PUSH32(0x4f30a0u); sub_004665ec(c);
    /* 004f30a0  fstp qword ptr [ebp - 0x1c] */
    MRF64(c->ebp+0xffffffe4u) = ST(0);
    FPOP();
    /* 004f30a3  push 0xd6c46c */
    PUSH32(0xd6c46cu);
    /* 004f30a8  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004f30ab  mov byte ptr [ebp - 0xe], 1 */
    MR8(c->ebp+0xfffffff2u) = (0x1u);
    /* 004f30af  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4f30b5u); DISPATCH_CALL(c, _ct); }
    /* 004f30b5  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 004f30bb  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f30bd  lea edx, [ebp - 0xe] */
    c->edx = (uint32_t)((c->ebp+0xfffffff2u));
    /* 004f30c0  push edx */
    PUSH32(c->edx);
    /* 004f30c1  lea edx, [ebp - 0x44] */
    c->edx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004f30c4  push edx */
    PUSH32(c->edx);
    /* 004f30c5  mov dword ptr [ebp - 4], ebx */
    MR32(c->ebp+0xfffffffcu) = (c->ebx);
    /* 004f30c8  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x4f30cbu); DISPATCH_CALL(c, _ct); }
    /* 004f30cb  mov al, byte ptr [eax] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 004f30cd  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004f30d1  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004f30d4  mov byte ptr [esi + 0xfd], al */
    MR8(c->esi+0xfdu) = ((uint8_t)c->eax);
    /* 004f30da  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4f30e0u); DISPATCH_CALL(c, _ct); }
    /* 004f30e0  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 004f30e6  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f30e8  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x4f30ebu); DISPATCH_CALL(c, _ct); }
    /* 004f30eb  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004f30ed  call 0x4665a9 */
    PUSH32(0x4f30f2u); sub_004665a9(c);
    /* 004f30f2  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004f30f4  je 0x4f315a */
    if(CC_E) goto L_004f315a;
    goto L_004f30f6;
L_004f30f6:; /* --- block --- */
    /* 004f30f6  mov ecx, dword ptr [0x115cdb8] */
    c->ecx = (uint32_t)(MR32(0x115cdb8u));
    /* 004f30fc  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f30fe  call dword ptr [eax + 0x28] */
    { uint32_t _ct = MR32(c->eax+0x28u); PUSH32(0x4f3101u); DISPATCH_CALL(c, _ct); }
    /* 004f3101  mov eax, dword ptr [esi + 0xc0] */
    c->eax = (uint32_t)(MR32(c->esi+0xc0u));
    /* 004f3107  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 004f3109  je 0x4f3114 */
    if(CC_E) goto L_004f3114;
    goto L_004f310b;
L_004f310b:; /* --- block --- */
    /* 004f310b  mov byte ptr [0x1177df0], 1 */
    MR8(0x1177df0u) = (0x1u);
    /* 004f3112  jmp 0x4f3185 */
    goto L_004f3185;
L_004f3114:; /* --- block --- */
    /* 004f3114  cmp byte ptr [0x1177df0], bl */
    { uint32_t _a=MR8(0x1177df0u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004f311a  je 0x4f3185 */
    if(CC_E) goto L_004f3185;
    goto L_004f311c;
L_004f311c:; /* --- block --- */
    /* 004f311c  push 0xd6c514 */
    PUSH32(0xd6c514u);
    /* 004f3121  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004f3124  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4f312au); DISPATCH_CALL(c, _ct); }
    /* 004f312a  mov ecx, dword ptr [0x112fe80] */
    c->ecx = (uint32_t)(MR32(0x112fe80u));
    /* 004f3130  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f3132  push ebx */
    PUSH32(c->ebx);
    /* 004f3133  push ebx */
    PUSH32(c->ebx);
    /* 004f3134  push ebx */
    PUSH32(c->ebx);
    /* 004f3135  push ebx */
    PUSH32(c->ebx);
    /* 004f3136  push ebx */
    PUSH32(c->ebx);
    /* 004f3137  push ebx */
    PUSH32(c->ebx);
    /* 004f3138  push 0x11dbcf0 */
    PUSH32(0x11dbcf0u);
    /* 004f313d  lea edx, [ebp - 0x44] */
    c->edx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004f3140  push edx */
    PUSH32(c->edx);
    /* 004f3141  mov dword ptr [ebp - 4], 1 */
    MR32(c->ebp+0xfffffffcu) = (0x1u);
    /* 004f3148  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x4f314bu); DISPATCH_CALL(c, _ct); }
    /* 004f314b  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004f314f  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004f3152  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4f3158u); DISPATCH_CALL(c, _ct); }
    /* 004f3158  jmp 0x4f3185 */
    goto L_004f3185;
L_004f315a:; /* --- block --- */
    /* 004f315a  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f315c  je 0x4f3185 */
    if(CC_E) goto L_004f3185;
    goto L_004f315e;
L_004f315e:; /* --- block --- */
    /* 004f315e  mov ecx, dword ptr [0x116f628] */
    c->ecx = (uint32_t)(MR32(0x116f628u));
    /* 004f3164  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f3166  call dword ptr [eax + 0x178] */
    { uint32_t _ct = MR32(c->eax+0x178u); PUSH32(0x4f316cu); DISPATCH_CALL(c, _ct); }
    /* 004f316c  cmp eax, 1 */
    { uint32_t _a=c->eax,_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f316f  jne 0x4f3185 */
    if(CC_NE) goto L_004f3185;
    goto L_004f3171;
L_004f3171:; /* --- block --- */
    /* 004f3171  fld qword ptr [ebp - 0x1c] */
    FPUSH(MRF64(c->ebp+0xffffffe4u));
    /* 004f3174  push ecx */
    PUSH32(c->ecx);
    /* 004f3175  fstp dword ptr [ebp - 0x14] */
    MRF32(c->ebp+0xffffffecu) = (float)ST(0);
    FPOP();
    /* 004f3178  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 004f317a  fld dword ptr [ebp - 0x14] */
    FPUSH((double)MRF32(c->ebp+0xffffffecu));
    /* 004f317d  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004f3180  call 0x6bf11c */
    PUSH32(0x4f3185u); sub_006bf11c(c);
    /* 004f3185  mov ecx, dword ptr [esi + 0x13c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x13cu));
    /* 004f318b  mov edi, dword ptr [ebp + 8] */
    c->edi = (uint32_t)(MR32(c->ebp+0x8u));
    /* 004f318e  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f3190  je 0x4f31d2 */
    if(CC_E) goto L_004f31d2;
    goto L_004f3192;
L_004f3185:; /* --- block --- */
    /* 004f3185  mov ecx, dword ptr [esi + 0x13c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x13cu));
    /* 004f318b  mov edi, dword ptr [ebp + 8] */
    c->edi = (uint32_t)(MR32(c->ebp+0x8u));
    /* 004f318e  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f3190  je 0x4f31d2 */
    if(CC_E) goto L_004f31d2;
    goto L_004f3192;
L_004f3192:; /* --- block --- */
    /* 004f3192  call 0x59f356 */
    PUSH32(0x4f3197u); sub_0059f356(c);
    /* 004f3197  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 004f3199  je 0x4f31d2 */
    if(CC_E) goto L_004f31d2;
    goto L_004f319b;
L_004f319b:; /* --- block --- */
    /* 004f319b  mov byte ptr [ebp + 0xb], 1 */
    MR8(c->ebp+0xbu) = (0x1u);
    /* 004f319f  cmp byte ptr [esi + 0xfc], bl */
    { uint32_t _a=MR8(c->esi+0xfcu),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 004f31a5  jne 0x4f31bc */
    if(CC_NE) goto L_004f31bc;
    goto L_004f31a7;
L_004f31a7:; /* --- block --- */
    /* 004f31a7  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f31a9  je 0x4f31bc */
    if(CC_E) goto L_004f31bc;
    goto L_004f31ab;
L_004f31ab:; /* --- block --- */
    /* 004f31ab  fld dword ptr [ebp + 0xc] */
    FPUSH((double)MRF32(c->ebp+0xcu));
    /* 004f31ae  push ecx */
    PUSH32(c->ecx);
    /* 004f31af  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f31b1  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004f31b4  call 0x4f2d53 */
    PUSH32(0x4f31b9u); sub_004f2d53(c);
    /* 004f31b9  mov byte ptr [ebp - 0xd], al */
    MR8(c->ebp+0xfffffff3u) = ((uint8_t)c->eax);
    /* 004f31bc  cmp byte ptr [esi + 0x120], bl */
    { uint32_t _a=MR8(c->esi+0x120u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004f31c2  je 0x4f31d7 */
    if(CC_E) goto L_004f31d7;
    goto L_004f31c4;
L_004f31bc:; /* --- block --- */
    /* 004f31bc  cmp byte ptr [esi + 0x120], bl */
    { uint32_t _a=MR8(c->esi+0x120u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004f31c2  je 0x4f31d7 */
    if(CC_E) goto L_004f31d7;
    goto L_004f31c4;
L_004f31c4:; /* --- block --- */
    /* 004f31c4  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f31c6  call 0x4f2565 */
    PUSH32(0x4f31cbu); sub_004f2565(c);
    /* 004f31cb  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 004f31cd  jmp 0x4f331d */
    goto L_004f331d;
L_004f31d2:; /* --- block --- */
    /* 004f31d2  mov byte ptr [ebp + 0xb], bl */
    MR8(c->ebp+0xbu) = ((uint8_t)c->ebx);
    /* 004f31d5  jmp 0x4f31a7 */
    goto L_004f31a7;
L_004f31d7:; /* --- block --- */
    /* 004f31d7  cmp byte ptr [esi + 0xfc], bl */
    { uint32_t _a=MR8(c->esi+0xfcu),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004f31dd  je 0x4f32dc */
    if(CC_E) goto L_004f32dc;
    goto L_004f31e3;
L_004f31e3:; /* --- block --- */
    /* 004f31e3  lea eax, [esi + 0x160] */
    c->eax = (uint32_t)((c->esi+0x160u));
    /* 004f31e9  mov ecx, dword ptr [eax] */
    c->ecx = (uint32_t)(MR32(c->eax));
    /* 004f31eb  cmp edi, ecx */
    { uint32_t _a=c->edi,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x38u); }
    /* 004f31ed  jle 0x4f31f6 */
    if(CC_LE) goto L_004f31f6;
    goto L_004f31ef;
L_004f31ef:; /* --- block --- */
    /* 004f31ef  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x01u); c->edi = (uint32_t)(_r); }
    /* 004f31f1  inc edi */
    { uint32_t _a=c->edi,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->edi = (uint32_t)(_r); }
    /* 004f31f2  mov dword ptr [eax], edi */
    MR32(c->eax) = (c->edi);
    /* 004f31f4  jmp 0x4f31fe */
    goto L_004f31fe;
L_004f31f6:; /* --- block --- */
    /* 004f31f6  cmp ecx, 3 */
    { uint32_t _a=c->ecx,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f31f9  jge 0x4f31fe */
    if(CC_GE) goto L_004f31fe;
    goto L_004f31fb;
L_004f31fb:; /* --- block --- */
    /* 004f31fb  inc ecx */
    { uint32_t _a=c->ecx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->ecx = (uint32_t)(_r); }
    /* 004f31fc  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 004f31fe  fld qword ptr [ebp - 0x1c] */
    FPUSH(MRF64(c->ebp+0xffffffe4u));
    /* 004f3201  push ecx */
    PUSH32(c->ecx);
    /* 004f3202  push ecx */
    PUSH32(c->ecx);
    /* 004f3203  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f3205  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 004f3208  call 0x4f1150 */
    PUSH32(0x4f320du); sub_004f1150(c);
    /* 004f320d  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x09u); }
    /* 004f320f  jne 0x4f3218 */
    if(CC_NE) goto L_004f3218;
    goto L_004f3211;
L_004f31fe:; /* --- block --- */
    /* 004f31fe  fld qword ptr [ebp - 0x1c] */
    FPUSH(MRF64(c->ebp+0xffffffe4u));
    /* 004f3201  push ecx */
    PUSH32(c->ecx);
    /* 004f3202  push ecx */
    PUSH32(c->ecx);
    /* 004f3203  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f3205  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 004f3208  call 0x4f1150 */
    PUSH32(0x4f320du); sub_004f1150(c);
    /* 004f320d  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x09u); }
    /* 004f320f  jne 0x4f3218 */
    if(CC_NE) goto L_004f3218;
    goto L_004f3211;
L_004f3211:; /* --- block --- */
    /* 004f3211  inc al */
    { uint32_t _a=(uint8_t)c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,8,0x3fu|F_CF); c->cf=_cf; c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 004f3213  jmp 0x4f331d */
    goto L_004f331d;
L_004f3218:; /* --- block --- */
    /* 004f3218  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f321a  mov dword ptr [ebp - 0x14], ebx */
    MR32(c->ebp+0xffffffecu) = (c->ebx);
    /* 004f321d  jle 0x4f32dc */
    if(CC_LE) goto L_004f32dc;
    goto L_004f3223;
L_004f3223:; /* --- block --- */
    /* 004f3223  mov eax, dword ptr [0x115ca84] */
    c->eax = (uint32_t)(MR32(0x115ca84u));
    /* 004f3228  inc dword ptr [eax + 0x9c] */
    { uint32_t _a=MR32(c->eax+0x9cu),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->eax+0x9cu) = (_r); }
    /* 004f322e  cmp byte ptr [ebp + 0xb], bl */
    { uint32_t _a=MR8(c->ebp+0xbu),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004f3231  je 0x4f3241 */
    if(CC_E) goto L_004f3241;
    goto L_004f3233;
L_004f3233:; /* --- block --- */
    /* 004f3233  fld dword ptr [ebp + 0xc] */
    FPUSH((double)MRF32(c->ebp+0xcu));
    /* 004f3236  push ecx */
    PUSH32(c->ecx);
    /* 004f3237  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f3239  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004f323c  call 0x4f2d53 */
    PUSH32(0x4f3241u); sub_004f2d53(c);
    /* 004f3241  mov ecx, dword ptr [0x11d6a30] */
    c->ecx = (uint32_t)(MR32(0x11d6a30u));
    /* 004f3247  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f3249  call dword ptr [eax + 0x28] */
    { uint32_t _ct = MR32(c->eax+0x28u); PUSH32(0x4f324cu); DISPATCH_CALL(c, _ct); }
    /* 004f324c  fld dword ptr [ebp + 0xc] */
    FPUSH((double)MRF32(c->ebp+0xcu));
    /* 004f324f  push ecx */
    PUSH32(c->ecx);
    /* 004f3250  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f3252  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004f3255  call 0x6b3652 */
    PUSH32(0x4f325au); sub_006b3652(c);
    /* 004f325a  mov ecx, dword ptr [0x11d6a30] */
    c->ecx = (uint32_t)(MR32(0x11d6a30u));
    /* 004f3260  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f3262  call dword ptr [eax + 0x2c] */
    { uint32_t _ct = MR32(c->eax+0x2cu); PUSH32(0x4f3265u); DISPATCH_CALL(c, _ct); }
    /* 004f3265  lea eax, [edi - 1] */
    c->eax = (uint32_t)((c->edi+0xffffffffu));
    /* 004f3268  cmp dword ptr [ebp - 0x14], eax */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 004f326b  jne 0x4f32d0 */
    if(CC_NE) goto L_004f32d0;
    goto L_004f326d;
L_004f3241:; /* --- block --- */
    /* 004f3241  mov ecx, dword ptr [0x11d6a30] */
    c->ecx = (uint32_t)(MR32(0x11d6a30u));
    /* 004f3247  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f3249  call dword ptr [eax + 0x28] */
    { uint32_t _ct = MR32(c->eax+0x28u); PUSH32(0x4f324cu); DISPATCH_CALL(c, _ct); }
    /* 004f324c  fld dword ptr [ebp + 0xc] */
    FPUSH((double)MRF32(c->ebp+0xcu));
    /* 004f324f  push ecx */
    PUSH32(c->ecx);
    /* 004f3250  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f3252  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004f3255  call 0x6b3652 */
    PUSH32(0x4f325au); sub_006b3652(c);
    /* 004f325a  mov ecx, dword ptr [0x11d6a30] */
    c->ecx = (uint32_t)(MR32(0x11d6a30u));
    /* 004f3260  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f3262  call dword ptr [eax + 0x2c] */
    { uint32_t _ct = MR32(c->eax+0x2cu); PUSH32(0x4f3265u); DISPATCH_CALL(c, _ct); }
    /* 004f3265  lea eax, [edi - 1] */
    c->eax = (uint32_t)((c->edi+0xffffffffu));
    /* 004f3268  cmp dword ptr [ebp - 0x14], eax */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 004f326b  jne 0x4f32d0 */
    if(CC_NE) goto L_004f32d0;
    goto L_004f326d;
L_004f326d:; /* --- block --- */
    /* 004f326d  mov ecx, dword ptr [esi + 0x13c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x13cu));
    /* 004f3273  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f3275  je 0x4f32c4 */
    if(CC_E) goto L_004f32c4;
    goto L_004f3277;
L_004f3277:; /* --- block --- */
    /* 004f3277  call 0x59f356 */
    PUSH32(0x4f327cu); sub_0059f356(c);
    /* 004f327c  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 004f327e  je 0x4f32c4 */
    if(CC_E) goto L_004f32c4;
    goto L_004f3280;
L_004f3280:; /* --- block --- */
    /* 004f3280  lea ecx, [ebp - 0x84] */
    c->ecx = (uint32_t)((c->ebp+0xffffff7cu));
    /* 004f3286  call 0x469c37 */
    PUSH32(0x4f328bu); sub_00469c37(c);
    /* 004f328b  mov ecx, dword ptr [esi + 0x13c] */
    c->ecx = (uint32_t)(MR32(c->esi+0x13cu));
    /* 004f3291  push ebx */
    PUSH32(c->ebx);
    /* 004f3292  lea eax, [ebp - 0x84] */
    c->eax = (uint32_t)((c->ebp+0xffffff7cu));
    /* 004f3298  push eax */
    PUSH32(c->eax);
    /* 004f3299  call 0x59f53a */
    PUSH32(0x4f329eu); sub_0059f53a(c);
    /* 004f329e  fldz  */
    FPUSH(0.0);
    /* 004f32a0  mov ecx, dword ptr [0x11e2548] */
    c->ecx = (uint32_t)(MR32(0x11e2548u));
    /* 004f32a6  fst dword ptr [ebp - 0x28] */
    MRF32(c->ebp+0xffffffd8u) = (float)ST(0);
    /* 004f32a9  push ebx */
    PUSH32(c->ebx);
    /* 004f32aa  fst dword ptr [ebp - 0x24] */
    MRF32(c->ebp+0xffffffdcu) = (float)ST(0);
    /* 004f32ad  push ebx */
    PUSH32(c->ebx);
    /* 004f32ae  fstp dword ptr [ebp - 0x20] */
    MRF32(c->ebp+0xffffffe0u) = (float)ST(0);
    FPOP();
    /* 004f32b1  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f32b3  lea edx, [ebp - 0x28] */
    c->edx = (uint32_t)((c->ebp+0xffffffd8u));
    /* 004f32b6  push edx */
    PUSH32(c->edx);
    /* 004f32b7  lea edx, [ebp - 0x84] */
    c->edx = (uint32_t)((c->ebp+0xffffff7cu));
    /* 004f32bd  push edx */
    PUSH32(c->edx);
    /* 004f32be  push edi */
    PUSH32(c->edi);
    /* 004f32bf  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x4f32c2u); DISPATCH_CALL(c, _ct); }
    /* 004f32c2  jmp 0x4f32d0 */
    goto L_004f32d0;
L_004f32c4:; /* --- block --- */
    /* 004f32c4  mov ecx, dword ptr [0x11e2548] */
    c->ecx = (uint32_t)(MR32(0x11e2548u));
    /* 004f32ca  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f32cc  push edi */
    PUSH32(c->edi);
    /* 004f32cd  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x4f32d0u); DISPATCH_CALL(c, _ct); }
    /* 004f32d0  inc dword ptr [ebp - 0x14] */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xffffffecu) = (_r); }
    /* 004f32d3  cmp dword ptr [ebp - 0x14], edi */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f32d6  jl 0x4f3223 */
    if(CC_L) goto L_004f3223;
    goto L_004f32dc;
L_004f32d0:; /* --- block --- */
    /* 004f32d0  inc dword ptr [ebp - 0x14] */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->ebp+0xffffffecu) = (_r); }
    /* 004f32d3  cmp dword ptr [ebp - 0x14], edi */
    { uint32_t _a=MR32(c->ebp+0xffffffecu),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004f32d6  jl 0x4f3223 */
    if(CC_L) goto L_004f3223;
    goto L_004f32dc;
L_004f32dc:; /* --- block --- */
    /* 004f32dc  fld dword ptr [ebp + 0xc] */
    FPUSH((double)MRF32(c->ebp+0xcu));
    /* 004f32df  push ecx */
    PUSH32(c->ecx);
    /* 004f32e0  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 004f32e3  call 0x6632ae */
    PUSH32(0x4f32e8u); sub_006632ae(c);
    /* 004f32e8  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 004f32ea  call 0x665326 */
    PUSH32(0x4f32efu); sub_00665326(c);
    /* 004f32ef  fld qword ptr [ebp - 0x1c] */
    FPUSH(MRF64(c->ebp+0xffffffe4u));
    /* 004f32f2  push ecx */
    PUSH32(c->ecx);
    /* 004f32f3  push ecx */
    PUSH32(c->ecx);
    /* 004f32f4  fstp qword ptr [esp] */
    MRF64(c->esp) = ST(0);
    FPOP();
    /* 004f32f7  push edi */
    PUSH32(c->edi);
    /* 004f32f8  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004f32fa  call 0x4f0580 */
    PUSH32(0x4f32ffu); sub_004f0580(c);
    /* 004f32ff  lea ecx, [esi + 0x7c] */
    c->ecx = (uint32_t)((c->esi+0x7cu));
    /* 004f3302  call 0x46ceab */
    PUSH32(0x4f3307u); sub_0046ceab(c);
    /* 004f3307  cmp byte ptr [esi + 0x12d], bl */
    { uint32_t _a=MR8(c->esi+0x12du),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004f330d  je 0x4f331a */
    if(CC_E) goto L_004f331a;
    goto L_004f330f;
L_004f330f:; /* --- block --- */
    /* 004f330f  mov ecx, dword ptr [esi + 0x138] */
    c->ecx = (uint32_t)(MR32(c->esi+0x138u));
    /* 004f3315  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004f3317  call dword ptr [eax + 4] */
    { uint32_t _ct = MR32(c->eax+0x4u); PUSH32(0x4f331au); DISPATCH_CALL(c, _ct); }
    /* 004f331a  mov al, byte ptr [ebp - 0xd] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->ebp+0xfffffff3u))&0xffu);
    /* 004f331d  call 0x8adfff */
    PUSH32(0x4f3322u); sub_008adfff(c);
    /* 004f3322  ret 8 */
    POP32(c->eip); c->esp += 8u; return;
L_004f331a:; /* --- block --- */
    /* 004f331a  mov al, byte ptr [ebp - 0xd] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->ebp+0xfffffff3u))&0xffu);
    /* 004f331d  call 0x8adfff */
    PUSH32(0x4f3322u); sub_008adfff(c);
    /* 004f3322  ret 8 */
    POP32(c->eip); c->esp += 8u; return;
L_004f331d:; /* --- block --- */
    /* 004f331d  call 0x8adfff */
    PUSH32(0x4f3322u); sub_008adfff(c);
    /* 004f3322  ret 8 */
    POP32(c->eip); c->esp += 8u; return;
}
/* ===== sub_00945dbf  (27 insns, 7 blocks) ===== */
void sub_00945dbf(CPU *restrict c) {
    goto L_00945dbf;
L_00945dbf:; /* --- block --- */
    /* 00945dbf  push ebx */
    PUSH32(c->ebx);
    /* 00945dc0  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 00945dc2  push esi */
    PUSH32(c->esi);
    /* 00945dc3  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 00945dc5  cmp dword ptr [0x115cdc8], ebx */
    { uint32_t _a=MR32(0x115cdc8u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00945dcb  jne 0x945e05 */
    if(CC_NE) goto L_00945e05;
    goto L_00945dcd;
L_00945dcd:; /* --- block --- */
    /* 00945dcd  cmp dword ptr [0x116e390], ebx */
    { uint32_t _a=MR32(0x116e390u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00945dd3  je 0x945e05 */
    if(CC_E) goto L_00945e05;
    goto L_00945dd5;
L_00945dd5:; /* --- block --- */
    /* 00945dd5  cmp dword ptr [0x116f628], ebx */
    { uint32_t _a=MR32(0x116f628u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00945ddb  je 0x945e05 */
    if(CC_E) goto L_00945e05;
    goto L_00945ddd;
L_00945ddd:; /* --- block --- */
    /* 00945ddd  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 00945de3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 00945de5  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x945de8u); DISPATCH_CALL(c, _ct); }
    /* 00945de8  cmp byte ptr [esi + 0x428], bl */
    { uint32_t _a=MR8(c->esi+0x428u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 00945dee  je 0x945e05 */
    if(CC_E) goto L_00945e05;
    goto L_00945df0;
L_00945df0:; /* --- block --- */
    /* 00945df0  lea eax, [esi + 0xb8] */
    c->eax = (uint32_t)((c->esi+0xb8u));
    /* 00945df6  cmp dword ptr [eax], ebx */
    { uint32_t _a=MR32(c->eax),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 00945df8  je 0x945e05 */
    if(CC_E) goto L_00945e05;
    goto L_00945dfa;
L_00945dfa:; /* --- block --- */
    /* 00945dfa  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 00945dfc  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 00945dfe  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 00945dff  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 00945e01  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 00945e02  jmp dword ptr [edx + 0x48] */
    DISPATCH_TAIL(c, MR32(c->edx+0x48u));   /* indirect tail call */
L_00945e05:; /* --- block --- */
    /* 00945e05  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 00945e06  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 00945e07  ret  */
    POP32(c->eip); return;
}
/* ===== sub_0094cdfb  (1409 insns, 274 blocks) ===== */
void sub_0094cdfb(CPU *restrict c) {
    goto L_0094cdfb;
L_0094cdfb:; /* --- block --- */
    /* 0094cdfb  sub esp, 0x10 */
    { uint32_t _a=c->esp,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0094cdfe  push ebx */
    PUSH32(c->ebx);
    /* 0094cdff  push ebp */
    PUSH32(c->ebp);
    /* 0094ce00  push esi */
    PUSH32(c->esi);
    /* 0094ce01  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 0094ce03  mov ecx, dword ptr [0x12a1d68] */
    c->ecx = (uint32_t)(MR32(0x12a1d68u));
    /* 0094ce09  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094ce0b  push edi */
    PUSH32(c->edi);
    /* 0094ce0c  call dword ptr [eax + 0x4bc] */
    { uint32_t _ct = MR32(c->eax+0x4bcu); PUSH32(0x94ce12u); DISPATCH_CALL(c, _ct); }
    /* 0094ce12  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094ce14  jne 0x94dbcc */
    if(CC_NE) goto L_0094dbcc;
    goto L_0094ce1a;
L_0094ce1a:; /* --- block --- */
    /* 0094ce1a  mov ecx, dword ptr [esi + 0x138] */
    c->ecx = (uint32_t)(MR32(c->esi+0x138u));
    /* 0094ce20  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094ce22  call dword ptr [eax + 0x10] */
    { uint32_t _ct = MR32(c->eax+0x10u); PUSH32(0x94ce25u); DISPATCH_CALL(c, _ct); }
    /* 0094ce25  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094ce27  jne 0x94dbcc */
    if(CC_NE) goto L_0094dbcc;
    goto L_0094ce2d;
L_0094ce2d:; /* --- block --- */
    /* 0094ce2d  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0094ce2f  cmp byte ptr [esi + 0x82], bl */
    { uint32_t _a=MR8(c->esi+0x82u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 0094ce35  jne 0x94dc01 */
    if(CC_NE) goto L_0094dc01;
    goto L_0094ce3b;
L_0094ce3b:; /* --- block --- */
    /* 0094ce3b  cmp byte ptr [esi + 0x428], bl */
    { uint32_t _a=MR8(c->esi+0x428u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 0094ce41  je 0x94dc01 */
    if(CC_E) goto L_0094dc01;
    goto L_0094ce47;
L_0094ce47:; /* --- block --- */
    /* 0094ce47  cmp dword ptr [0x116e390], ebx */
    { uint32_t _a=MR32(0x116e390u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094ce4d  je 0x94dc01 */
    if(CC_E) goto L_0094dc01;
    goto L_0094ce53;
L_0094ce53:; /* --- block --- */
    /* 0094ce53  mov ecx, dword ptr [0x116f628] */
    c->ecx = (uint32_t)(MR32(0x116f628u));
    /* 0094ce59  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094ce5b  call dword ptr [eax + 0x178] */
    { uint32_t _ct = MR32(c->eax+0x178u); PUSH32(0x94ce61u); DISPATCH_CALL(c, _ct); }
    /* 0094ce61  cmp eax, 1 */
    { uint32_t _a=c->eax,_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094ce64  jne 0x94dc01 */
    if(CC_NE) goto L_0094dc01;
    goto L_0094ce6a;
L_0094ce6a:; /* --- block --- */
    /* 0094ce6a  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094ce6c  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094ce6e  call dword ptr [eax + 0x108] */
    { uint32_t _ct = MR32(c->eax+0x108u); PUSH32(0x94ce74u); DISPATCH_CALL(c, _ct); }
    /* 0094ce74  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094ce76  jne 0x94dae4 */
    if(CC_NE) goto L_0094dae4;
    goto L_0094ce7c;
L_0094ce7c:; /* --- block --- */
    /* 0094ce7c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094ce7e  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094ce80  call dword ptr [eax + 0x33c] */
    { uint32_t _ct = MR32(c->eax+0x33cu); PUSH32(0x94ce86u); DISPATCH_CALL(c, _ct); }
    /* 0094ce86  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094ce88  jne 0x94dae4 */
    if(CC_NE) goto L_0094dae4;
    goto L_0094ce8e;
L_0094ce8e:; /* --- block --- */
    /* 0094ce8e  mov edi, dword ptr [esi + 0x108] */
    c->edi = (uint32_t)(MR32(c->esi+0x108u));
    /* 0094ce94  mov ebp, dword ptr [esp + 0x24] */
    c->ebp = (uint32_t)(MR32(c->esp+0x24u));
    /* 0094ce98  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094ce9a  je 0x94ceb0 */
    if(CC_E) goto L_0094ceb0;
    goto L_0094ce9c;
L_0094ce9c:; /* --- block --- */
    /* 0094ce9c  push 0xb */
    PUSH32(0xbu);
    /* 0094ce9e  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094cea0  call 0x501cd9 */
    PUSH32(0x94cea5u); sub_00501cd9(c);
    /* 0094cea5  movzx eax, al */
    c->eax = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 0094cea8  push eax */
    PUSH32(c->eax);
    /* 0094cea9  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0094ceab  call 0x9a6277 */
    PUSH32(0x94ceb0u); sub_009a6277(c);
    /* 0094ceb0  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0094ceb6  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094ceb8  mov byte ptr [esp + 0x24], 1 */
    MR8(c->esp+0x24u) = (0x1u);
    /* 0094cebd  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x94cec0u); DISPATCH_CALL(c, _ct); }
    /* 0094cec0  mov dword ptr [esp + 0x10], eax */
    MR32(c->esp+0x10u) = (c->eax);
    /* 0094cec4  mov dword ptr [esp + 0x14], ebx */
    MR32(c->esp+0x14u) = (c->ebx);
    /* 0094cec8  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094ceca  je 0x94cf52 */
    if(CC_E) goto L_0094cf52;
    goto L_0094ced0;
L_0094ceb0:; /* --- block --- */
    /* 0094ceb0  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0094ceb6  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094ceb8  mov byte ptr [esp + 0x24], 1 */
    MR8(c->esp+0x24u) = (0x1u);
    /* 0094cebd  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x94cec0u); DISPATCH_CALL(c, _ct); }
    /* 0094cec0  mov dword ptr [esp + 0x10], eax */
    MR32(c->esp+0x10u) = (c->eax);
    /* 0094cec4  mov dword ptr [esp + 0x14], ebx */
    MR32(c->esp+0x14u) = (c->ebx);
    /* 0094cec8  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094ceca  je 0x94cf52 */
    if(CC_E) goto L_0094cf52;
    goto L_0094ced0;
L_0094ced0:; /* --- block --- */
    /* 0094ced0  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0094ced2  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0094ced4  call dword ptr [edx + 0x54] */
    { uint32_t _ct = MR32(c->edx+0x54u); PUSH32(0x94ced7u); DISPATCH_CALL(c, _ct); }
    /* 0094ced7  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 0094ced9  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cedb  je 0x94cf56 */
    if(CC_E) goto L_0094cf56;
    goto L_0094cedd;
L_0094cedd:; /* --- block --- */
    /* 0094cedd  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0094cedf  call 0x465d6f */
    PUSH32(0x94cee4u); sub_00465d6f(c);
    /* 0094cee4  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cee6  je 0x94cef2 */
    if(CC_E) goto L_0094cef2;
    goto L_0094cee8;
L_0094cee8:; /* --- block --- */
    /* 0094cee8  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0094ceea  push ebx */
    PUSH32(c->ebx);
    /* 0094ceeb  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0094ceed  call dword ptr [edx + 0x7c] */
    { uint32_t _ct = MR32(c->edx+0x7cu); PUSH32(0x94cef0u); DISPATCH_CALL(c, _ct); }
    /* 0094cef0  jmp 0x94cef4 */
    goto L_0094cef4;
L_0094cef2:; /* --- block --- */
    /* 0094cef2  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0094cef4  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0094cef6  je 0x94cf23 */
    if(CC_E) goto L_0094cf23;
    goto L_0094cef8;
L_0094cef4:; /* --- block --- */
    /* 0094cef4  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0094cef6  je 0x94cf23 */
    if(CC_E) goto L_0094cf23;
    goto L_0094cef8;
L_0094cef8:; /* --- block --- */
    /* 0094cef8  test byte ptr [eax + 0x14], 1 */
    { uint32_t _r=MR8(c->eax+0x14u) & 0x1u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094cefc  je 0x94cf02 */
    if(CC_E) goto L_0094cf02;
    goto L_0094cefe;
L_0094cefe:; /* --- block --- */
    /* 0094cefe  mov byte ptr [esp + 0x24], bl */
    MR8(c->esp+0x24u) = ((uint8_t)c->ebx);
    /* 0094cf02  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0094cf04  call 0x50e7ad */
    PUSH32(0x94cf09u); sub_0050e7ad(c);
    /* 0094cf09  mov dword ptr [esp + 0x14], eax */
    MR32(c->esp+0x14u) = (c->eax);
    /* 0094cf0d  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf0f  je 0x94cf23 */
    if(CC_E) goto L_0094cf23;
    goto L_0094cf11;
L_0094cf02:; /* --- block --- */
    /* 0094cf02  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0094cf04  call 0x50e7ad */
    PUSH32(0x94cf09u); sub_0050e7ad(c);
    /* 0094cf09  mov dword ptr [esp + 0x14], eax */
    MR32(c->esp+0x14u) = (c->eax);
    /* 0094cf0d  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf0f  je 0x94cf23 */
    if(CC_E) goto L_0094cf23;
    goto L_0094cf11;
L_0094cf11:; /* --- block --- */
    /* 0094cf11  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0094cf13  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0094cf15  call dword ptr [edx + 0x150] */
    { uint32_t _ct = MR32(c->edx+0x150u); PUSH32(0x94cf1bu); DISPATCH_CALL(c, _ct); }
    /* 0094cf1b  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0094cf1d  je 0x94cf23 */
    if(CC_E) goto L_0094cf23;
    goto L_0094cf1f;
L_0094cf1f:; /* --- block --- */
    /* 0094cf1f  mov byte ptr [esp + 0x24], bl */
    MR8(c->esp+0x24u) = ((uint8_t)c->ebx);
    /* 0094cf23  mov ecx, dword ptr [edi + 0x60] */
    c->ecx = (uint32_t)(MR32(c->edi+0x60u));
    /* 0094cf26  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf28  je 0x94cf3c */
    if(CC_E) goto L_0094cf3c;
    goto L_0094cf2a;
L_0094cf23:; /* --- block --- */
    /* 0094cf23  mov ecx, dword ptr [edi + 0x60] */
    c->ecx = (uint32_t)(MR32(c->edi+0x60u));
    /* 0094cf26  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf28  je 0x94cf3c */
    if(CC_E) goto L_0094cf3c;
    goto L_0094cf2a;
L_0094cf2a:; /* --- block --- */
    /* 0094cf2a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094cf2c  call dword ptr [eax + 0x80] */
    { uint32_t _ct = MR32(c->eax+0x80u); PUSH32(0x94cf32u); DISPATCH_CALL(c, _ct); }
    /* 0094cf32  mov al, byte ptr [eax + 0xf4] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->eax+0xf4u))&0xffu);
    /* 0094cf38  mov byte ptr [esp + 0x24], al */
    MR8(c->esp+0x24u) = ((uint8_t)c->eax);
    /* 0094cf3c  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 0094cf42  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf44  je 0x94cf56 */
    if(CC_E) goto L_0094cf56;
    goto L_0094cf46;
L_0094cf3c:; /* --- block --- */
    /* 0094cf3c  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 0094cf42  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf44  je 0x94cf56 */
    if(CC_E) goto L_0094cf56;
    goto L_0094cf46;
L_0094cf46:; /* --- block --- */
    /* 0094cf46  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094cf48  call dword ptr [eax + 0xe4] */
    { uint32_t _ct = MR32(c->eax+0xe4u); PUSH32(0x94cf4eu); DISPATCH_CALL(c, _ct); }
    /* 0094cf4e  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094cf50  je 0x94cf56 */
    if(CC_E) goto L_0094cf56;
    goto L_0094cf52;
L_0094cf52:; /* --- block --- */
    /* 0094cf52  mov byte ptr [esp + 0x24], bl */
    MR8(c->esp+0x24u) = ((uint8_t)c->ebx);
    /* 0094cf56  mov edi, dword ptr [esi + 0x108] */
    c->edi = (uint32_t)(MR32(c->esi+0x108u));
    /* 0094cf5c  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf5e  je 0x94cf6f */
    if(CC_E) goto L_0094cf6f;
    goto L_0094cf60;
L_0094cf56:; /* --- block --- */
    /* 0094cf56  mov edi, dword ptr [esi + 0x108] */
    c->edi = (uint32_t)(MR32(c->esi+0x108u));
    /* 0094cf5c  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf5e  je 0x94cf6f */
    if(CC_E) goto L_0094cf6f;
    goto L_0094cf60;
L_0094cf60:; /* --- block --- */
    /* 0094cf60  push 3 */
    PUSH32(0x3u);
    /* 0094cf62  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094cf64  call 0x5182d1 */
    PUSH32(0x94cf69u); sub_005182d1(c);
    /* 0094cf69  fstp dword ptr [edi + 0x6f0] */
    MRF32(c->edi+0x6f0u) = (float)ST(0);
    FPOP();
    /* 0094cf6f  mov edi, dword ptr [esi + 0x114] */
    c->edi = (uint32_t)(MR32(c->esi+0x114u));
    /* 0094cf75  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf77  je 0x94cf9a */
    if(CC_E) goto L_0094cf9a;
    goto L_0094cf79;
L_0094cf6f:; /* --- block --- */
    /* 0094cf6f  mov edi, dword ptr [esi + 0x114] */
    c->edi = (uint32_t)(MR32(c->esi+0x114u));
    /* 0094cf75  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cf77  je 0x94cf9a */
    if(CC_E) goto L_0094cf9a;
    goto L_0094cf79;
L_0094cf79:; /* --- block --- */
    /* 0094cf79  mov ebx, dword ptr [edi] */
    c->ebx = (uint32_t)(MR32(c->edi));
    /* 0094cf7b  push 0x32 */
    PUSH32(0x32u);
    /* 0094cf7d  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094cf7f  call 0x501cd9 */
    PUSH32(0x94cf84u); sub_00501cd9(c);
    /* 0094cf84  movzx eax, al */
    c->eax = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 0094cf87  push eax */
    PUSH32(c->eax);
    /* 0094cf88  push 0x33 */
    PUSH32(0x33u);
    /* 0094cf8a  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094cf8c  call 0x501cd9 */
    PUSH32(0x94cf91u); sub_00501cd9(c);
    /* 0094cf91  movzx eax, al */
    c->eax = (uint32_t)((uint32_t)((uint8_t)c->eax));
    /* 0094cf94  push eax */
    PUSH32(c->eax);
    /* 0094cf95  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0094cf97  call dword ptr [ebx + 0x14] */
    { uint32_t _ct = MR32(c->ebx+0x14u); PUSH32(0x94cf9au); DISPATCH_CALL(c, _ct); }
    /* 0094cf9a  push 0x32 */
    PUSH32(0x32u);
    /* 0094cf9c  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094cf9e  call 0x501cd9 */
    PUSH32(0x94cfa3u); sub_00501cd9(c);
    /* 0094cfa3  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094cfa5  jne 0x94cfb8 */
    if(CC_NE) goto L_0094cfb8;
    goto L_0094cfa7;
L_0094cf9a:; /* --- block --- */
    /* 0094cf9a  push 0x32 */
    PUSH32(0x32u);
    /* 0094cf9c  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094cf9e  call 0x501cd9 */
    PUSH32(0x94cfa3u); sub_00501cd9(c);
    /* 0094cfa3  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094cfa5  jne 0x94cfb8 */
    if(CC_NE) goto L_0094cfb8;
    goto L_0094cfa7;
L_0094cfa7:; /* --- block --- */
    /* 0094cfa7  push 0x33 */
    PUSH32(0x33u);
    /* 0094cfa9  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094cfab  call 0x501cd9 */
    PUSH32(0x94cfb0u); sub_00501cd9(c);
    /* 0094cfb0  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094cfb2  je 0x94d120 */
    if(CC_E) goto L_0094d120;
    goto L_0094cfb8;
L_0094cfb8:; /* --- block --- */
    /* 0094cfb8  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094cfba  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094cfbc  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94cfc2u); DISPATCH_CALL(c, _ct); }
    /* 0094cfc2  cmp eax, 0x13 */
    { uint32_t _a=c->eax,_b=0x13u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cfc5  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094cfcb;
L_0094cfcb:; /* --- block --- */
    /* 0094cfcb  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094cfcd  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094cfcf  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94cfd5u); DISPATCH_CALL(c, _ct); }
    /* 0094cfd5  cmp eax, 0x14 */
    { uint32_t _a=c->eax,_b=0x14u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cfd8  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094cfde;
L_0094cfde:; /* --- block --- */
    /* 0094cfde  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094cfe0  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094cfe2  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94cfe8u); DISPATCH_CALL(c, _ct); }
    /* 0094cfe8  cmp eax, 2 */
    { uint32_t _a=c->eax,_b=0x2u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cfeb  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094cff1;
L_0094cff1:; /* --- block --- */
    /* 0094cff1  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094cff3  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094cff5  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94cffbu); DISPATCH_CALL(c, _ct); }
    /* 0094cffb  cmp eax, 0x10 */
    { uint32_t _a=c->eax,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094cffe  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094d000;
L_0094d000:; /* --- block --- */
    /* 0094d000  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d002  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d004  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d00au); DISPATCH_CALL(c, _ct); }
    /* 0094d00a  cmp eax, 0x16 */
    { uint32_t _a=c->eax,_b=0x16u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d00d  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094d00f;
L_0094d00f:; /* --- block --- */
    /* 0094d00f  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d011  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d013  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d019u); DISPATCH_CALL(c, _ct); }
    /* 0094d019  cmp eax, 0x17 */
    { uint32_t _a=c->eax,_b=0x17u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d01c  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094d01e;
L_0094d01e:; /* --- block --- */
    /* 0094d01e  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d020  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d022  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d028u); DISPATCH_CALL(c, _ct); }
    /* 0094d028  cmp eax, 0x18 */
    { uint32_t _a=c->eax,_b=0x18u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d02b  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094d02d;
L_0094d02d:; /* --- block --- */
    /* 0094d02d  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d02f  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d031  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d037u); DISPATCH_CALL(c, _ct); }
    /* 0094d037  cmp eax, 0x19 */
    { uint32_t _a=c->eax,_b=0x19u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d03a  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094d03c;
L_0094d03c:; /* --- block --- */
    /* 0094d03c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d03e  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d040  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d046u); DISPATCH_CALL(c, _ct); }
    /* 0094d046  cmp eax, 0x21 */
    { uint32_t _a=c->eax,_b=0x21u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d049  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094d04b;
L_0094d04b:; /* --- block --- */
    /* 0094d04b  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d04d  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d04f  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d055u); DISPATCH_CALL(c, _ct); }
    /* 0094d055  cmp eax, 0x22 */
    { uint32_t _a=c->eax,_b=0x22u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d058  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094d05a;
L_0094d05a:; /* --- block --- */
    /* 0094d05a  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d05c  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d05e  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d064u); DISPATCH_CALL(c, _ct); }
    /* 0094d064  cmp eax, 0x12 */
    { uint32_t _a=c->eax,_b=0x12u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d067  je 0x94d07c */
    if(CC_E) goto L_0094d07c;
    goto L_0094d069;
L_0094d069:; /* --- block --- */
    /* 0094d069  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d06b  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d06d  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d073u); DISPATCH_CALL(c, _ct); }
    /* 0094d073  cmp eax, 0x15 */
    { uint32_t _a=c->eax,_b=0x15u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094d076  jne 0x94d120 */
    if(CC_NE) goto L_0094d120;
    goto L_0094d07c;
L_0094d07c:; /* --- block --- */
    /* 0094d07c  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0094d07f  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0094d081  mov dword ptr [esp + 0x34], esp */
    MR32(c->esp+0x34u) = (c->esp);
    /* 0094d085  push 0xea85d4 */
    PUSH32(0xea85d4u);
    /* 0094d08a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x94d090u); DISPATCH_CALL(c, _ct); }
    /* 0094d090  mov ecx, dword ptr [esi + 0xc4] */
    c->ecx = (uint32_t)(MR32(c->esi+0xc4u));
    /* 0094d096  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d098  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x94d09bu); DISPATCH_CALL(c, _ct); }
    /* 0094d09b  push 0x32 */
    PUSH32(0x32u);
    /* 0094d09d  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d09f  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0094d0a1  call 0x501cd9 */
    PUSH32(0x94d0a6u); sub_00501cd9(c);
    /* 0094d0a6  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d0a8  je 0x94d0af */
    if(CC_E) goto L_0094d0af;
    goto L_0094d0aa;
L_0094d0aa:; /* --- block --- */
    /* 0094d0aa  lea edi, [ebx + 1] */
    c->edi = (uint32_t)((c->ebx+0x1u));
    /* 0094d0ad  jmp 0x94d0bf */
    goto L_0094d0bf;
L_0094d0af:; /* --- block --- */
    /* 0094d0af  push 0x33 */
    PUSH32(0x33u);
    /* 0094d0b1  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d0b3  call 0x501cd9 */
    PUSH32(0x94d0b8u); sub_00501cd9(c);
    /* 0094d0b8  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094d0ba  je 0x94d120 */
    if(CC_E) goto L_0094d120;
    goto L_0094d0bc;
L_0094d0bc:; /* --- block --- */
    /* 0094d0bc  lea edi, [ebx - 1] */
    c->edi = (uint32_t)((c->ebx+0xffffffffu));
    /* 0094d0bf  cmp edi, 2 */
    { uint32_t _a=c->edi,_b=0x2u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x38u); }
    /* 0094d0c2  jle 0x94d0c9 */
    if(CC_LE) goto L_0094d0c9;
    goto L_0094d0c4;
L_0094d0bf:; /* --- block --- */
    /* 0094d0bf  cmp edi, 2 */
    { uint32_t _a=c->edi,_b=0x2u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x38u); }
    /* 0094d0c2  jle 0x94d0c9 */
    if(CC_LE) goto L_0094d0c9;
    goto L_0094d0c4;
L_0094d0c4:; /* --- block --- */
    /* 0094d0c4  push 2 */
    PUSH32(0x2u);
    /* 0094d0c6  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0094d0c7  jmp 0x94d0d4 */
    goto L_0094d0d4;
L_0094d0c9:; /* --- block --- */
    /* 0094d0c9  cmp edi, -1 */
    { uint32_t _a=c->edi,_b=0xffffffffu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094d0cc  jne 0x94d0d0 */
    if(CC_NE) goto L_0094d0d0;
    goto L_0094d0ce;
L_0094d0ce:; /* --- block --- */
    /* 0094d0ce  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0094d0d0  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x30u); }
    /* 0094d0d2  jl 0x94d120 */
    if(CC_L) goto L_0094d120;
    goto L_0094d0d4;
L_0094d0d0:; /* --- block --- */
    /* 0094d0d0  test edi, edi */
    { uint32_t _r=c->edi & c->edi; FLAGS_LOG_M(_r,32,0x30u); }
    /* 0094d0d2  jl 0x94d120 */
    if(CC_L) goto L_0094d120;
    goto L_0094d0d4;
L_0094d0d4:; /* --- block --- */
    /* 0094d0d4  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d0d6  je 0x94d120 */
    if(CC_E) goto L_0094d120;
    goto L_0094d0d8;
L_0094d0d8:; /* --- block --- */
    /* 0094d0d8  mov ecx, dword ptr [esi + 0xb8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xb8u));
    /* 0094d0de  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d0e0  call dword ptr [eax + 0xc0] */
    { uint32_t _ct = MR32(c->eax+0xc0u); PUSH32(0x94d0e6u); DISPATCH_CALL(c, _ct); }
    /* 0094d0e6  cmp eax, dword ptr [esi + 0xbc] */
    { uint32_t _a=c->eax,_b=MR32(c->esi+0xbcu),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d0ec  jne 0x94d120 */
    if(CC_NE) goto L_0094d120;
    goto L_0094d0ee;
L_0094d0ee:; /* --- block --- */
    /* 0094d0ee  mov ecx, dword ptr [esi + 0xc4] */
    c->ecx = (uint32_t)(MR32(c->esi+0xc4u));
    /* 0094d0f4  push edi */
    PUSH32(c->edi);
    /* 0094d0f5  call 0x98e19a */
    PUSH32(0x94d0fau); sub_0098e19a(c);
    /* 0094d0fa  fldz  */
    FPUSH(0.0);
    /* 0094d0fc  mov ecx, dword ptr [0x11df164] */
    c->ecx = (uint32_t)(MR32(0x11df164u));
    /* 0094d102  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d104  push ecx */
    PUSH32(c->ecx);
    /* 0094d105  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0094d108  push esi */
    PUSH32(c->esi);
    /* 0094d109  push 9 */
    PUSH32(0x9u);
    /* 0094d10b  push 2 */
    PUSH32(0x2u);
    /* 0094d10d  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x94d110u); DISPATCH_CALL(c, _ct); }
    /* 0094d110  mov ecx, dword ptr [0x12a1d68] */
    c->ecx = (uint32_t)(MR32(0x12a1d68u));
    /* 0094d116  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d118  push 0x40 */
    PUSH32(0x40u);
    /* 0094d11a  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d120u); DISPATCH_CALL(c, _ct); }
    /* 0094d120  mov edi, dword ptr [esp + 0x10] */
    c->edi = (uint32_t)(MR32(c->esp+0x10u));
    /* 0094d124  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0094d126  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d128  je 0x94d25a */
    if(CC_E) goto L_0094d25a;
    goto L_0094d12e;
L_0094d120:; /* --- block --- */
    /* 0094d120  mov edi, dword ptr [esp + 0x10] */
    c->edi = (uint32_t)(MR32(c->esp+0x10u));
    /* 0094d124  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0094d126  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d128  je 0x94d25a */
    if(CC_E) goto L_0094d25a;
    goto L_0094d12e;
L_0094d12e:; /* --- block --- */
    /* 0094d12e  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 0094d130  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0094d132  call dword ptr [eax + 0xc4] */
    { uint32_t _ct = MR32(c->eax+0xc4u); PUSH32(0x94d138u); DISPATCH_CALL(c, _ct); }
    /* 0094d138  mov edx, dword ptr [edi] */
    c->edx = (uint32_t)(MR32(c->edi));
    /* 0094d13a  mov ecx, edi */
    c->ecx = (uint32_t)(c->edi);
    /* 0094d13c  mov dword ptr [esp + 0x18], eax */
    MR32(c->esp+0x18u) = (c->eax);
    /* 0094d140  call dword ptr [edx + 0x54] */
    { uint32_t _ct = MR32(c->edx+0x54u); PUSH32(0x94d143u); DISPATCH_CALL(c, _ct); }
    /* 0094d143  mov ecx, dword ptr [esp + 0x18] */
    c->ecx = (uint32_t)(MR32(c->esp+0x18u));
    /* 0094d147  cmp eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d149  jne 0x94d25a */
    if(CC_NE) goto L_0094d25a;
    goto L_0094d14f;
L_0094d14f:; /* --- block --- */
    /* 0094d14f  push 0x22 */
    PUSH32(0x22u);
    /* 0094d151  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d153  call 0x501cd9 */
    PUSH32(0x94d158u); sub_00501cd9(c);
    /* 0094d158  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d15a  je 0x94d168 */
    if(CC_E) goto L_0094d168;
    goto L_0094d15c;
L_0094d15c:; /* --- block --- */
    /* 0094d15c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d15e  push 6 */
    PUSH32(0x6u);
    /* 0094d160  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d162  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d168u); DISPATCH_CALL(c, _ct); }
    /* 0094d168  push 3 */
    PUSH32(0x3u);
    /* 0094d16a  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d16c  call 0x501cd9 */
    PUSH32(0x94d171u); sub_00501cd9(c);
    /* 0094d171  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d173  je 0x94d181 */
    if(CC_E) goto L_0094d181;
    goto L_0094d175;
L_0094d168:; /* --- block --- */
    /* 0094d168  push 3 */
    PUSH32(0x3u);
    /* 0094d16a  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d16c  call 0x501cd9 */
    PUSH32(0x94d171u); sub_00501cd9(c);
    /* 0094d171  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d173  je 0x94d181 */
    if(CC_E) goto L_0094d181;
    goto L_0094d175;
L_0094d175:; /* --- block --- */
    /* 0094d175  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d177  push 4 */
    PUSH32(0x4u);
    /* 0094d179  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d17b  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d181u); DISPATCH_CALL(c, _ct); }
    /* 0094d181  push 3 */
    PUSH32(0x3u);
    /* 0094d183  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d185  call 0x501cd9 */
    PUSH32(0x94d18au); sub_00501cd9(c);
    /* 0094d18a  mov byte ptr [esi + 0x4dd], al */
    MR8(c->esi+0x4ddu) = ((uint8_t)c->eax);
    /* 0094d190  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 0094d192  jne 0x94d19c */
    if(CC_NE) goto L_0094d19c;
    goto L_0094d194;
L_0094d181:; /* --- block --- */
    /* 0094d181  push 3 */
    PUSH32(0x3u);
    /* 0094d183  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d185  call 0x501cd9 */
    PUSH32(0x94d18au); sub_00501cd9(c);
    /* 0094d18a  mov byte ptr [esi + 0x4dd], al */
    MR8(c->esi+0x4ddu) = ((uint8_t)c->eax);
    /* 0094d190  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x0cu); }
    /* 0094d192  jne 0x94d19c */
    if(CC_NE) goto L_0094d19c;
    goto L_0094d194;
L_0094d194:; /* --- block --- */
    /* 0094d194  fldz  */
    FPUSH(0.0);
    /* 0094d196  fstp dword ptr [esi + 0x4e0] */
    MRF32(c->esi+0x4e0u) = (float)ST(0);
    FPOP();
    /* 0094d19c  fld dword ptr [0xd2b0b0] */
    FPUSH((double)MRF32(0xd2b0b0u));
    /* 0094d1a2  fcomp dword ptr [esi + 0x4e0] */
    fcompare(c, ST(0), (double)MRF32(c->esi+0x4e0u));
    FPOP();
    /* 0094d1a8  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0094d1aa  test ah, 5 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x5u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d1ad  jp 0x94d1c3 */
    if(CC_P) goto L_0094d1c3;
    goto L_0094d1af;
L_0094d19c:; /* --- block --- */
    /* 0094d19c  fld dword ptr [0xd2b0b0] */
    FPUSH((double)MRF32(0xd2b0b0u));
    /* 0094d1a2  fcomp dword ptr [esi + 0x4e0] */
    fcompare(c, ST(0), (double)MRF32(c->esi+0x4e0u));
    FPOP();
    /* 0094d1a8  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0094d1aa  test ah, 5 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x5u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d1ad  jp 0x94d1c3 */
    if(CC_P) goto L_0094d1c3;
    goto L_0094d1af;
L_0094d1af:; /* --- block --- */
    /* 0094d1af  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d1b1  push 0x4c */
    PUSH32(0x4cu);
    /* 0094d1b3  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d1b5  call dword ptr [eax + 0x158] */
    { uint32_t _ct = MR32(c->eax+0x158u); PUSH32(0x94d1bbu); DISPATCH_CALL(c, _ct); }
    /* 0094d1bb  fldz  */
    FPUSH(0.0);
    /* 0094d1bd  fstp dword ptr [esi + 0x4e0] */
    MRF32(c->esi+0x4e0u) = (float)ST(0);
    FPOP();
    /* 0094d1c3  push 4 */
    PUSH32(0x4u);
    /* 0094d1c5  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d1c7  call 0x501cd9 */
    PUSH32(0x94d1ccu); sub_00501cd9(c);
    /* 0094d1cc  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d1ce  jne 0x94d1dd */
    if(CC_NE) goto L_0094d1dd;
    goto L_0094d1d0;
L_0094d1c3:; /* --- block --- */
    /* 0094d1c3  push 4 */
    PUSH32(0x4u);
    /* 0094d1c5  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d1c7  call 0x501cd9 */
    PUSH32(0x94d1ccu); sub_00501cd9(c);
    /* 0094d1cc  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d1ce  jne 0x94d1dd */
    if(CC_NE) goto L_0094d1dd;
    goto L_0094d1d0;
L_0094d1d0:; /* --- block --- */
    /* 0094d1d0  push 5 */
    PUSH32(0x5u);
    /* 0094d1d2  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d1d4  call 0x501cd9 */
    PUSH32(0x94d1d9u); sub_00501cd9(c);
    /* 0094d1d9  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d1db  je 0x94d1e9 */
    if(CC_E) goto L_0094d1e9;
    goto L_0094d1dd;
L_0094d1dd:; /* --- block --- */
    /* 0094d1dd  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d1df  push 3 */
    PUSH32(0x3u);
    /* 0094d1e1  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d1e3  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d1e9u); DISPATCH_CALL(c, _ct); }
    /* 0094d1e9  push 9 */
    PUSH32(0x9u);
    /* 0094d1eb  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d1ed  call 0x501cd9 */
    PUSH32(0x94d1f2u); sub_00501cd9(c);
    /* 0094d1f2  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d1f4  je 0x94d202 */
    if(CC_E) goto L_0094d202;
    goto L_0094d1f6;
L_0094d1e9:; /* --- block --- */
    /* 0094d1e9  push 9 */
    PUSH32(0x9u);
    /* 0094d1eb  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d1ed  call 0x501cd9 */
    PUSH32(0x94d1f2u); sub_00501cd9(c);
    /* 0094d1f2  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d1f4  je 0x94d202 */
    if(CC_E) goto L_0094d202;
    goto L_0094d1f6;
L_0094d1f6:; /* --- block --- */
    /* 0094d1f6  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d1f8  push 0xa */
    PUSH32(0xau);
    /* 0094d1fa  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d1fc  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d202u); DISPATCH_CALL(c, _ct); }
    /* 0094d202  push 0x28 */
    PUSH32(0x28u);
    /* 0094d204  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d206  call 0x501cd9 */
    PUSH32(0x94d20bu); sub_00501cd9(c);
    /* 0094d20b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d20d  je 0x94d21b */
    if(CC_E) goto L_0094d21b;
    goto L_0094d20f;
L_0094d202:; /* --- block --- */
    /* 0094d202  push 0x28 */
    PUSH32(0x28u);
    /* 0094d204  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d206  call 0x501cd9 */
    PUSH32(0x94d20bu); sub_00501cd9(c);
    /* 0094d20b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d20d  je 0x94d21b */
    if(CC_E) goto L_0094d21b;
    goto L_0094d20f;
L_0094d20f:; /* --- block --- */
    /* 0094d20f  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d211  push 0xb */
    PUSH32(0xbu);
    /* 0094d213  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d215  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d21bu); DISPATCH_CALL(c, _ct); }
    /* 0094d21b  push 0x27 */
    PUSH32(0x27u);
    /* 0094d21d  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d21f  call 0x501cd9 */
    PUSH32(0x94d224u); sub_00501cd9(c);
    /* 0094d224  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d226  je 0x94d240 */
    if(CC_E) goto L_0094d240;
    goto L_0094d228;
L_0094d21b:; /* --- block --- */
    /* 0094d21b  push 0x27 */
    PUSH32(0x27u);
    /* 0094d21d  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d21f  call 0x501cd9 */
    PUSH32(0x94d224u); sub_00501cd9(c);
    /* 0094d224  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d226  je 0x94d240 */
    if(CC_E) goto L_0094d240;
    goto L_0094d228;
L_0094d228:; /* --- block --- */
    /* 0094d228  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d22a  push 8 */
    PUSH32(0x8u);
    /* 0094d22c  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d22e  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d234u); DISPATCH_CALL(c, _ct); }
    /* 0094d234  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d236  push 0x4d */
    PUSH32(0x4du);
    /* 0094d238  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d23a  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d240u); DISPATCH_CALL(c, _ct); }
    /* 0094d240  push ebx */
    PUSH32(c->ebx);
    /* 0094d241  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d243  call 0x501cd9 */
    PUSH32(0x94d248u); sub_00501cd9(c);
    /* 0094d248  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d24a  je 0x94d286 */
    if(CC_E) goto L_0094d286;
    goto L_0094d24c;
L_0094d240:; /* --- block --- */
    /* 0094d240  push ebx */
    PUSH32(c->ebx);
    /* 0094d241  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d243  call 0x501cd9 */
    PUSH32(0x94d248u); sub_00501cd9(c);
    /* 0094d248  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d24a  je 0x94d286 */
    if(CC_E) goto L_0094d286;
    goto L_0094d24c;
L_0094d24c:; /* --- block --- */
    /* 0094d24c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d24e  push 9 */
    PUSH32(0x9u);
    /* 0094d250  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d252  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d258u); DISPATCH_CALL(c, _ct); }
    /* 0094d258  jmp 0x94d286 */
    goto L_0094d286;
L_0094d25a:; /* --- block --- */
    /* 0094d25a  push 0x31 */
    PUSH32(0x31u);
    /* 0094d25c  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d25e  call 0x501cd9 */
    PUSH32(0x94d263u); sub_00501cd9(c);
    /* 0094d263  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d265  je 0x94d286 */
    if(CC_E) goto L_0094d286;
    goto L_0094d267;
L_0094d267:; /* --- block --- */
    /* 0094d267  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d269  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d26b  call dword ptr [eax + 0x304] */
    { uint32_t _ct = MR32(c->eax+0x304u); PUSH32(0x94d271u); DISPATCH_CALL(c, _ct); }
    /* 0094d271  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0094d273  je 0x94d286 */
    if(CC_E) goto L_0094d286;
    goto L_0094d275;
L_0094d275:; /* --- block --- */
    /* 0094d275  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d277  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d279  call dword ptr [eax + 0x304] */
    { uint32_t _ct = MR32(c->eax+0x304u); PUSH32(0x94d27fu); DISPATCH_CALL(c, _ct); }
    /* 0094d27f  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0094d281  call 0x9c3e91 */
    PUSH32(0x94d286u); sub_009c3e91(c);
    /* 0094d286  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d288  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d28a  call dword ptr [eax + 0x280] */
    { uint32_t _ct = MR32(c->eax+0x280u); PUSH32(0x94d290u); DISPATCH_CALL(c, _ct); }
    /* 0094d290  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d292  je 0x94d2e1 */
    if(CC_E) goto L_0094d2e1;
    goto L_0094d294;
L_0094d286:; /* --- block --- */
    /* 0094d286  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d288  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d28a  call dword ptr [eax + 0x280] */
    { uint32_t _ct = MR32(c->eax+0x280u); PUSH32(0x94d290u); DISPATCH_CALL(c, _ct); }
    /* 0094d290  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d292  je 0x94d2e1 */
    if(CC_E) goto L_0094d2e1;
    goto L_0094d294;
L_0094d294:; /* --- block --- */
    /* 0094d294  push 3 */
    PUSH32(0x3u);
    /* 0094d296  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d298  call 0x5182d1 */
    PUSH32(0x94d29du); sub_005182d1(c);
    /* 0094d29d  fcomp dword ptr [0xd259c4] */
    fcompare(c, ST(0), (double)MRF32(0xd259c4u));
    FPOP();
    /* 0094d2a3  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0094d2a5  test ah, 0x44 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x44u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d2a8  jp 0x94d2d5 */
    if(CC_P) goto L_0094d2d5;
    goto L_0094d2aa;
L_0094d2aa:; /* --- block --- */
    /* 0094d2aa  push ebx */
    PUSH32(c->ebx);
    /* 0094d2ab  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d2ad  call 0x5182d1 */
    PUSH32(0x94d2b2u); sub_005182d1(c);
    /* 0094d2b2  fcomp dword ptr [0xd259c4] */
    fcompare(c, ST(0), (double)MRF32(0xd259c4u));
    FPOP();
    /* 0094d2b8  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0094d2ba  test ah, 0x44 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x44u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d2bd  jp 0x94d2d5 */
    if(CC_P) goto L_0094d2d5;
    goto L_0094d2bf;
L_0094d2bf:; /* --- block --- */
    /* 0094d2bf  push 0xd */
    PUSH32(0xdu);
    /* 0094d2c1  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d2c3  call 0x5182d1 */
    PUSH32(0x94d2c8u); sub_005182d1(c);
    /* 0094d2c8  fcomp dword ptr [0xd259c4] */
    fcompare(c, ST(0), (double)MRF32(0xd259c4u));
    FPOP();
    /* 0094d2ce  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0094d2d0  test ah, 0x44 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x44u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d2d3  jnp 0x94d2e1 */
    if(CC_NP) goto L_0094d2e1;
    goto L_0094d2d5;
L_0094d2d5:; /* --- block --- */
    /* 0094d2d5  fld dword ptr [esi + 0x488] */
    FPUSH((double)MRF32(c->esi+0x488u));
    /* 0094d2db  fstp dword ptr [esi + 0x48c] */
    MRF32(c->esi+0x48cu) = (float)ST(0);
    FPOP();
    /* 0094d2e1  mov edi, dword ptr [esi + 0x510] */
    c->edi = (uint32_t)(MR32(c->esi+0x510u));
    /* 0094d2e7  push edi */
    PUSH32(c->edi);
    /* 0094d2e8  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d2ea  call 0x501cd9 */
    PUSH32(0x94d2efu); sub_00501cd9(c);
    /* 0094d2ef  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d2f1  je 0x94d303 */
    if(CC_E) goto L_0094d303;
    goto L_0094d2f3;
L_0094d2e1:; /* --- block --- */
    /* 0094d2e1  mov edi, dword ptr [esi + 0x510] */
    c->edi = (uint32_t)(MR32(c->esi+0x510u));
    /* 0094d2e7  push edi */
    PUSH32(c->edi);
    /* 0094d2e8  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d2ea  call 0x501cd9 */
    PUSH32(0x94d2efu); sub_00501cd9(c);
    /* 0094d2ef  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d2f1  je 0x94d303 */
    if(CC_E) goto L_0094d303;
    goto L_0094d2f3;
L_0094d2f3:; /* --- block --- */
    /* 0094d2f3  fldz  */
    FPUSH(0.0);
    /* 0094d2f5  push ecx */
    PUSH32(c->ecx);
    /* 0094d2f6  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0094d2f9  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d2fb  push edi */
    PUSH32(c->edi);
    /* 0094d2fc  call 0x65b65b */
    PUSH32(0x94d301u); sub_0065b65b(c);
    /* 0094d301  jmp 0x94d30d */
    goto L_0094d30d;
L_0094d303:; /* --- block --- */
    /* 0094d303  mov dword ptr [esi + 0x510], 0x40 */
    MR32(c->esi+0x510u) = (0x40u);
    /* 0094d30d  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d30f  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d311  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d317u); DISPATCH_CALL(c, _ct); }
    /* 0094d317  push 8 */
    PUSH32(0x8u);
    /* 0094d319  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0094d31a  cmp eax, edi */
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d31c  je 0x94daac */
    if(CC_E) goto L_0094daac;
    goto L_0094d322;
L_0094d30d:; /* --- block --- */
    /* 0094d30d  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d30f  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d311  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d317u); DISPATCH_CALL(c, _ct); }
    /* 0094d317  push 8 */
    PUSH32(0x8u);
    /* 0094d319  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0094d31a  cmp eax, edi */
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d31c  je 0x94daac */
    if(CC_E) goto L_0094daac;
    goto L_0094d322;
L_0094d322:; /* --- block --- */
    /* 0094d322  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d324  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d326  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d32cu); DISPATCH_CALL(c, _ct); }
    /* 0094d32c  cmp eax, 5 */
    { uint32_t _a=c->eax,_b=0x5u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d32f  je 0x94daac */
    if(CC_E) goto L_0094daac;
    goto L_0094d335;
L_0094d335:; /* --- block --- */
    /* 0094d335  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d337  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d339  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d33fu); DISPATCH_CALL(c, _ct); }
    /* 0094d33f  cmp eax, 7 */
    { uint32_t _a=c->eax,_b=0x7u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d342  je 0x94daac */
    if(CC_E) goto L_0094daac;
    goto L_0094d348;
L_0094d348:; /* --- block --- */
    /* 0094d348  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d34a  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d34c  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d352u); DISPATCH_CALL(c, _ct); }
    /* 0094d352  cmp eax, 6 */
    { uint32_t _a=c->eax,_b=0x6u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d355  je 0x94daac */
    if(CC_E) goto L_0094daac;
    goto L_0094d35b;
L_0094d35b:; /* --- block --- */
    /* 0094d35b  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d35d  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d35f  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d365u); DISPATCH_CALL(c, _ct); }
    /* 0094d365  cmp eax, 0x1e */
    { uint32_t _a=c->eax,_b=0x1eu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d368  je 0x94daac */
    if(CC_E) goto L_0094daac;
    goto L_0094d36e;
L_0094d36e:; /* --- block --- */
    /* 0094d36e  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d370  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d372  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d378u); DISPATCH_CALL(c, _ct); }
    /* 0094d378  cmp eax, 0x1f */
    { uint32_t _a=c->eax,_b=0x1fu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d37b  je 0x94daac */
    if(CC_E) goto L_0094daac;
    goto L_0094d381;
L_0094d381:; /* --- block --- */
    /* 0094d381  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d383  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d385  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d38bu); DISPATCH_CALL(c, _ct); }
    /* 0094d38b  cmp eax, 0x23 */
    { uint32_t _a=c->eax,_b=0x23u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d38e  je 0x94daac */
    if(CC_E) goto L_0094daac;
    goto L_0094d394;
L_0094d394:; /* --- block --- */
    /* 0094d394  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d396  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d398  call dword ptr [eax + 0x280] */
    { uint32_t _ct = MR32(c->eax+0x280u); PUSH32(0x94d39eu); DISPATCH_CALL(c, _ct); }
    /* 0094d39e  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d3a0  jne 0x94d3fe */
    if(CC_NE) goto L_0094d3fe;
    goto L_0094d3a2;
L_0094d3a2:; /* --- block --- */
    /* 0094d3a2  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d3a4  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d3a6  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d3acu); DISPATCH_CALL(c, _ct); }
    /* 0094d3ac  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0094d3ae  je 0x94d3fe */
    if(CC_E) goto L_0094d3fe;
    goto L_0094d3b0;
L_0094d3b0:; /* --- block --- */
    /* 0094d3b0  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d3b2  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d3b4  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d3bau); DISPATCH_CALL(c, _ct); }
    /* 0094d3ba  cmp eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d3bd  je 0x94d3fe */
    if(CC_E) goto L_0094d3fe;
    goto L_0094d3bf;
L_0094d3bf:; /* --- block --- */
    /* 0094d3bf  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d3c1  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d3c3  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d3c9u); DISPATCH_CALL(c, _ct); }
    /* 0094d3c9  cmp eax, 2 */
    { uint32_t _a=c->eax,_b=0x2u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d3cc  je 0x94d3fe */
    if(CC_E) goto L_0094d3fe;
    goto L_0094d3ce;
L_0094d3ce:; /* --- block --- */
    /* 0094d3ce  xor esi, esi */
    { uint32_t _r=(c->esi) ^ (c->esi); FLAGS_LOG_M(_r,32,0x00u); c->esi = (uint32_t)(_r); }
    /* 0094d3d0  cmp esi, 3 */
    { uint32_t _a=c->esi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094d3d3  je 0x94d3f1 */
    if(CC_E) goto L_0094d3f1;
    goto L_0094d3d5;
L_0094d3d0:; /* --- block --- */
    /* 0094d3d0  cmp esi, 3 */
    { uint32_t _a=c->esi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094d3d3  je 0x94d3f1 */
    if(CC_E) goto L_0094d3f1;
    goto L_0094d3d5;
L_0094d3d5:; /* --- block --- */
    /* 0094d3d5  cmp esi, ebx */
    { uint32_t _a=c->esi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094d3d7  je 0x94d3f1 */
    if(CC_E) goto L_0094d3f1;
    goto L_0094d3d9;
L_0094d3d9:; /* --- block --- */
    /* 0094d3d9  cmp esi, 0x28 */
    { uint32_t _a=c->esi,_b=0x28u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094d3dc  je 0x94d3f1 */
    if(CC_E) goto L_0094d3f1;
    goto L_0094d3de;
L_0094d3de:; /* --- block --- */
    /* 0094d3de  cmp esi, 0xd */
    { uint32_t _a=c->esi,_b=0xdu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d3e1  je 0x94d3f1 */
    if(CC_E) goto L_0094d3f1;
    goto L_0094d3e3;
L_0094d3e3:; /* --- block --- */
    /* 0094d3e3  fldz  */
    FPUSH(0.0);
    /* 0094d3e5  push ecx */
    PUSH32(c->ecx);
    /* 0094d3e6  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0094d3e9  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d3eb  push esi */
    PUSH32(c->esi);
    /* 0094d3ec  call 0x65b65b */
    PUSH32(0x94d3f1u); sub_0065b65b(c);
    /* 0094d3f1  inc esi */
    { uint32_t _a=c->esi,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->esi = (uint32_t)(_r); }
    /* 0094d3f2  cmp esi, 0x40 */
    { uint32_t _a=c->esi,_b=0x40u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0094d3f5  jb 0x94d3d0 */
    if(CC_B) goto L_0094d3d0;
    goto L_0094d3f7;
L_0094d3f1:; /* --- block --- */
    /* 0094d3f1  inc esi */
    { uint32_t _a=c->esi,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->esi = (uint32_t)(_r); }
    /* 0094d3f2  cmp esi, 0x40 */
    { uint32_t _a=c->esi,_b=0x40u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0094d3f5  jb 0x94d3d0 */
    if(CC_B) goto L_0094d3d0;
    goto L_0094d3f7;
L_0094d3f7:; /* --- block --- */
    /* 0094d3f7  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x00u); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0094d3f9  jmp 0x94dc03 */
    goto L_0094dc03;
L_0094d3fe:; /* --- block --- */
    /* 0094d3fe  push edi */
    PUSH32(c->edi);
    /* 0094d3ff  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d401  call 0x501cd9 */
    PUSH32(0x94d406u); sub_00501cd9(c);
    /* 0094d406  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d408  je 0x94d5b9 */
    if(CC_E) goto L_0094d5b9;
    goto L_0094d40e;
L_0094d40e:; /* --- block --- */
    /* 0094d40e  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d410  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d412  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d418u); DISPATCH_CALL(c, _ct); }
    /* 0094d418  cmp eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d41b  jne 0x94d481 */
    if(CC_NE) goto L_0094d481;
    goto L_0094d41d;
L_0094d41d:; /* --- block --- */
    /* 0094d41d  mov ecx, dword ptr [esi + 0x124] */
    c->ecx = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d423  call 0x98d5e4 */
    PUSH32(0x94d428u); sub_0098d5e4(c);
    /* 0094d428  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d42a  jl 0x94d469 */
    if(CC_L) goto L_0094d469;
    goto L_0094d42c;
L_0094d42c:; /* --- block --- */
    /* 0094d42c  add eax, 0xf */
    { uint32_t _a=c->eax,_b=0xfu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 0094d42f  cmp eax, 0xe */
    { uint32_t _a=c->eax,_b=0xeu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d432  jle 0x94d43d */
    if(CC_LE) goto L_0094d43d;
    goto L_0094d434;
L_0094d434:; /* --- block --- */
    /* 0094d434  cmp eax, 0x18 */
    { uint32_t _a=c->eax,_b=0x18u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d437  jle 0x94d440 */
    if(CC_LE) goto L_0094d440;
    goto L_0094d439;
L_0094d439:; /* --- block --- */
    /* 0094d439  push 0x18 */
    PUSH32(0x18u);
    /* 0094d43b  jmp 0x94d43f */
    goto L_0094d43f;
L_0094d43d:; /* --- block --- */
    /* 0094d43d  push 0xe */
    PUSH32(0xeu);
    /* 0094d43f  pop eax */
    { uint32_t _t; POP32(_t); c->eax = (uint32_t)(_t); }
    /* 0094d440  push 1 */
    PUSH32(0x1u);
    /* 0094d442  push eax */
    PUSH32(c->eax);
    /* 0094d443  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d445  call 0x501d0b */
    PUSH32(0x94d44au); sub_00501d0b(c);
    /* 0094d44a  push ebx */
    PUSH32(c->ebx);
    /* 0094d44b  push edi */
    PUSH32(c->edi);
    /* 0094d44c  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d44e  call 0x501d0b */
    PUSH32(0x94d453u); sub_00501d0b(c);
    /* 0094d453  call 0x864982 */
    PUSH32(0x94d458u); sub_00864982(c);
    /* 0094d458  mov esi, dword ptr [esi + 0x124] */
    c->esi = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d45e  fadd qword ptr [esi + 0x30] */
    { double _d=ST(0), _s=(MRF64(c->esi+0x30u)); ST(0)=x87_r2(_d,_s,_d + _s); }
    /* 0094d461  fstp qword ptr [esi + 0x38] */
    MRF64(c->esi+0x38u) = ST(0);
    FPOP();
    /* 0094d464  jmp 0x94da72 */
    goto L_0094da72;
L_0094d43f:; /* --- block --- */
    /* 0094d43f  pop eax */
    { uint32_t _t; POP32(_t); c->eax = (uint32_t)(_t); }
    /* 0094d440  push 1 */
    PUSH32(0x1u);
    /* 0094d442  push eax */
    PUSH32(c->eax);
    /* 0094d443  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d445  call 0x501d0b */
    PUSH32(0x94d44au); sub_00501d0b(c);
    /* 0094d44a  push ebx */
    PUSH32(c->ebx);
    /* 0094d44b  push edi */
    PUSH32(c->edi);
    /* 0094d44c  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d44e  call 0x501d0b */
    PUSH32(0x94d453u); sub_00501d0b(c);
    /* 0094d453  call 0x864982 */
    PUSH32(0x94d458u); sub_00864982(c);
    /* 0094d458  mov esi, dword ptr [esi + 0x124] */
    c->esi = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d45e  fadd qword ptr [esi + 0x30] */
    { double _d=ST(0), _s=(MRF64(c->esi+0x30u)); ST(0)=x87_r2(_d,_s,_d + _s); }
    /* 0094d461  fstp qword ptr [esi + 0x38] */
    MRF64(c->esi+0x38u) = ST(0);
    FPOP();
    /* 0094d464  jmp 0x94da72 */
    goto L_0094da72;
L_0094d440:; /* --- block --- */
    /* 0094d440  push 1 */
    PUSH32(0x1u);
    /* 0094d442  push eax */
    PUSH32(c->eax);
    /* 0094d443  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d445  call 0x501d0b */
    PUSH32(0x94d44au); sub_00501d0b(c);
    /* 0094d44a  push ebx */
    PUSH32(c->ebx);
    /* 0094d44b  push edi */
    PUSH32(c->edi);
    /* 0094d44c  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d44e  call 0x501d0b */
    PUSH32(0x94d453u); sub_00501d0b(c);
    /* 0094d453  call 0x864982 */
    PUSH32(0x94d458u); sub_00864982(c);
    /* 0094d458  mov esi, dword ptr [esi + 0x124] */
    c->esi = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d45e  fadd qword ptr [esi + 0x30] */
    { double _d=ST(0), _s=(MRF64(c->esi+0x30u)); ST(0)=x87_r2(_d,_s,_d + _s); }
    /* 0094d461  fstp qword ptr [esi + 0x38] */
    MRF64(c->esi+0x38u) = ST(0);
    FPOP();
    /* 0094d464  jmp 0x94da72 */
    goto L_0094da72;
L_0094d469:; /* --- block --- */
    /* 0094d469  call 0x864982 */
    PUSH32(0x94d46eu); sub_00864982(c);
    /* 0094d46e  mov esi, dword ptr [esi + 0x124] */
    c->esi = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d474  fadd qword ptr [esi + 0x30] */
    { double _d=ST(0), _s=(MRF64(c->esi+0x30u)); ST(0)=x87_r2(_d,_s,_d + _s); }
    /* 0094d477  fstp qword ptr [esi + 0x38] */
    MRF64(c->esi+0x38u) = ST(0);
    FPOP();
    /* 0094d47a  push ebx */
    PUSH32(c->ebx);
    /* 0094d47b  push edi */
    PUSH32(c->edi);
    /* 0094d47c  jmp 0x94da6b */
    goto L_0094da6b;
L_0094d47a:; /* --- block --- */
    /* 0094d47a  push ebx */
    PUSH32(c->ebx);
    /* 0094d47b  push edi */
    PUSH32(c->edi);
    /* 0094d47c  jmp 0x94da6b */
    goto L_0094da6b;
L_0094d481:; /* --- block --- */
    /* 0094d481  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d483  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d485  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d48bu); DISPATCH_CALL(c, _ct); }
    /* 0094d48b  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0094d48d  je 0x94d4ad */
    if(CC_E) goto L_0094d4ad;
    goto L_0094d48f;
L_0094d48f:; /* --- block --- */
    /* 0094d48f  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d491  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d493  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d499u); DISPATCH_CALL(c, _ct); }
    /* 0094d499  cmp eax, 0xa */
    { uint32_t _a=c->eax,_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d49c  je 0x94d4ad */
    if(CC_E) goto L_0094d4ad;
    goto L_0094d49e;
L_0094d49e:; /* --- block --- */
    /* 0094d49e  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d4a0  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d4a2  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d4a8u); DISPATCH_CALL(c, _ct); }
    /* 0094d4a8  cmp eax, 2 */
    { uint32_t _a=c->eax,_b=0x2u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d4ab  jne 0x94d47a */
    if(CC_NE) goto L_0094d47a;
    goto L_0094d4ad;
L_0094d4ad:; /* --- block --- */
    /* 0094d4ad  mov eax, dword ptr [esi + 0x124] */
    c->eax = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d4b3  fld qword ptr [eax + 0x38] */
    FPUSH(MRF64(c->eax+0x38u));
    /* 0094d4b6  fstp qword ptr [esp + 0x18] */
    MRF64(c->esp+0x18u) = ST(0);
    FPOP();
    /* 0094d4ba  call 0x864982 */
    PUSH32(0x94d4bfu); sub_00864982(c);
    /* 0094d4bf  fcomp qword ptr [esp + 0x18] */
    fcompare(c, ST(0), MRF64(c->esp+0x18u));
    FPOP();
    /* 0094d4c3  fnstsw ax */
    c->eax = (c->eax & 0xffff0000u) | (uint32_t)fsw_get(c);
    /* 0094d4c5  test ah, 5 */
    { uint32_t _r=(uint8_t)(c->eax>>8) & 0x5u; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d4c8  jnp 0x94d47a */
    if(CC_NP) goto L_0094d47a;
    goto L_0094d4ca;
L_0094d4ca:; /* --- block --- */
    /* 0094d4ca  mov ecx, dword ptr [esi + 0xc8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xc8u));
    /* 0094d4d0  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d4d2  je 0x94d4dd */
    if(CC_E) goto L_0094d4dd;
    goto L_0094d4d4;
L_0094d4d4:; /* --- block --- */
    /* 0094d4d4  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d4d6  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d4d9u); DISPATCH_CALL(c, _ct); }
    /* 0094d4d9  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d4db  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d4dd;
L_0094d4dd:; /* --- block --- */
    /* 0094d4dd  mov ecx, dword ptr [esi + 0xcc] */
    c->ecx = (uint32_t)(MR32(c->esi+0xccu));
    /* 0094d4e3  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d4e5  je 0x94d4f0 */
    if(CC_E) goto L_0094d4f0;
    goto L_0094d4e7;
L_0094d4e7:; /* --- block --- */
    /* 0094d4e7  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d4e9  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d4ecu); DISPATCH_CALL(c, _ct); }
    /* 0094d4ec  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d4ee  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d4f0;
L_0094d4f0:; /* --- block --- */
    /* 0094d4f0  mov ecx, dword ptr [esi + 0xd4] */
    c->ecx = (uint32_t)(MR32(c->esi+0xd4u));
    /* 0094d4f6  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d4f8  je 0x94d507 */
    if(CC_E) goto L_0094d507;
    goto L_0094d4fa;
L_0094d4fa:; /* --- block --- */
    /* 0094d4fa  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d4fc  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d4ffu); DISPATCH_CALL(c, _ct); }
    /* 0094d4ff  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d501  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d507;
L_0094d507:; /* --- block --- */
    /* 0094d507  mov ecx, dword ptr [esi + 0xd0] */
    c->ecx = (uint32_t)(MR32(c->esi+0xd0u));
    /* 0094d50d  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d50f  je 0x94d51e */
    if(CC_E) goto L_0094d51e;
    goto L_0094d511;
L_0094d511:; /* --- block --- */
    /* 0094d511  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d513  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d516u); DISPATCH_CALL(c, _ct); }
    /* 0094d516  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d518  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d51e;
L_0094d51e:; /* --- block --- */
    /* 0094d51e  mov ecx, dword ptr [esi + 0xd8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xd8u));
    /* 0094d524  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d526  je 0x94d535 */
    if(CC_E) goto L_0094d535;
    goto L_0094d528;
L_0094d528:; /* --- block --- */
    /* 0094d528  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d52a  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d52du); DISPATCH_CALL(c, _ct); }
    /* 0094d52d  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d52f  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d535;
L_0094d535:; /* --- block --- */
    /* 0094d535  mov ecx, dword ptr [esi + 0xdc] */
    c->ecx = (uint32_t)(MR32(c->esi+0xdcu));
    /* 0094d53b  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d53d  je 0x94d54c */
    if(CC_E) goto L_0094d54c;
    goto L_0094d53f;
L_0094d53f:; /* --- block --- */
    /* 0094d53f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d541  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d544u); DISPATCH_CALL(c, _ct); }
    /* 0094d544  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d546  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d54c;
L_0094d54c:; /* --- block --- */
    /* 0094d54c  mov ecx, dword ptr [esi + 0xe4] */
    c->ecx = (uint32_t)(MR32(c->esi+0xe4u));
    /* 0094d552  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d554  je 0x94d563 */
    if(CC_E) goto L_0094d563;
    goto L_0094d556;
L_0094d556:; /* --- block --- */
    /* 0094d556  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d558  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d55bu); DISPATCH_CALL(c, _ct); }
    /* 0094d55b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d55d  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d563;
L_0094d563:; /* --- block --- */
    /* 0094d563  mov ecx, dword ptr [esi + 0xe0] */
    c->ecx = (uint32_t)(MR32(c->esi+0xe0u));
    /* 0094d569  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d56b  je 0x94d57a */
    if(CC_E) goto L_0094d57a;
    goto L_0094d56d;
L_0094d56d:; /* --- block --- */
    /* 0094d56d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d56f  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d572u); DISPATCH_CALL(c, _ct); }
    /* 0094d572  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d574  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d57a;
L_0094d57a:; /* --- block --- */
    /* 0094d57a  mov ecx, dword ptr [esi + 0xe8] */
    c->ecx = (uint32_t)(MR32(c->esi+0xe8u));
    /* 0094d580  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d582  je 0x94d591 */
    if(CC_E) goto L_0094d591;
    goto L_0094d584;
L_0094d584:; /* --- block --- */
    /* 0094d584  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d586  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d589u); DISPATCH_CALL(c, _ct); }
    /* 0094d589  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d58b  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d591;
L_0094d591:; /* --- block --- */
    /* 0094d591  mov ecx, dword ptr [esi + 0x134] */
    c->ecx = (uint32_t)(MR32(c->esi+0x134u));
    /* 0094d597  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d599  je 0x94d5a8 */
    if(CC_E) goto L_0094d5a8;
    goto L_0094d59b;
L_0094d59b:; /* --- block --- */
    /* 0094d59b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d59d  call dword ptr [eax + 0x1c] */
    { uint32_t _ct = MR32(c->eax+0x1cu); PUSH32(0x94d5a0u); DISPATCH_CALL(c, _ct); }
    /* 0094d5a0  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d5a2  je 0x94d47a */
    if(CC_E) goto L_0094d47a;
    goto L_0094d5a8;
L_0094d5a8:; /* --- block --- */
    /* 0094d5a8  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d5aa  push 5 */
    PUSH32(0x5u);
    /* 0094d5ac  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d5ae  call dword ptr [eax + 0x15c] */
    { uint32_t _ct = MR32(c->eax+0x15cu); PUSH32(0x94d5b4u); DISPATCH_CALL(c, _ct); }
    /* 0094d5b4  jmp 0x94da72 */
    goto L_0094da72;
L_0094d5b9:; /* --- block --- */
    /* 0094d5b9  push 0x21 */
    PUSH32(0x21u);
    /* 0094d5bb  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0094d5bc  push ebx */
    PUSH32(c->ebx);
    /* 0094d5bd  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d5bf  call 0x501cd9 */
    PUSH32(0x94d5c4u); sub_00501cd9(c);
    /* 0094d5c4  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d5c6  je 0x94d6e2 */
    if(CC_E) goto L_0094d6e2;
    goto L_0094d5cc;
L_0094d5cc:; /* --- block --- */
    /* 0094d5cc  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d5ce  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d5d0  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d5d6u); DISPATCH_CALL(c, _ct); }
    /* 0094d5d6  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0094d5d8  je 0x94d60f */
    if(CC_E) goto L_0094d60f;
    goto L_0094d5da;
L_0094d5da:; /* --- block --- */
    /* 0094d5da  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d5dc  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d5de  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d5e4u); DISPATCH_CALL(c, _ct); }
    /* 0094d5e4  cmp eax, 0xa */
    { uint32_t _a=c->eax,_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d5e7  je 0x94d60f */
    if(CC_E) goto L_0094d60f;
    goto L_0094d5e9;
L_0094d5e9:; /* --- block --- */
    /* 0094d5e9  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d5eb  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d5ed  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d5f3u); DISPATCH_CALL(c, _ct); }
    /* 0094d5f3  cmp eax, 2 */
    { uint32_t _a=c->eax,_b=0x2u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d5f6  je 0x94d60f */
    if(CC_E) goto L_0094d60f;
    goto L_0094d5f8;
L_0094d5f8:; /* --- block --- */
    /* 0094d5f8  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d5fa  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d5fc  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d602u); DISPATCH_CALL(c, _ct); }
    /* 0094d602  cmp eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d605  je 0x94d60f */
    if(CC_E) goto L_0094d60f;
    goto L_0094d607;
L_0094d607:; /* --- block --- */
    /* 0094d607  push 0 */
    PUSH32(0x0u);
    /* 0094d609  push ebx */
    PUSH32(c->ebx);
    /* 0094d60a  jmp 0x94da6b */
    goto L_0094da6b;
L_0094d609:; /* --- block --- */
    /* 0094d609  push ebx */
    PUSH32(c->ebx);
    /* 0094d60a  jmp 0x94da6b */
    goto L_0094da6b;
L_0094d60f:; /* --- block --- */
    /* 0094d60f  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d611  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d613  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d619u); DISPATCH_CALL(c, _ct); }
    /* 0094d619  cmp eax, 0xa */
    { uint32_t _a=c->eax,_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d61c  je 0x94d607 */
    if(CC_E) goto L_0094d607;
    goto L_0094d61e;
L_0094d61e:; /* --- block --- */
    /* 0094d61e  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0094d624  mov edi, dword ptr [esi] */
    c->edi = (uint32_t)(MR32(c->esi));
    /* 0094d626  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d628  add edi, 0x46c */
    { uint32_t _a=c->edi,_b=0x46cu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->edi = (uint32_t)(_r); }
    /* 0094d62e  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x94d631u); DISPATCH_CALL(c, _ct); }
    /* 0094d631  push eax */
    PUSH32(c->eax);
    /* 0094d632  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d634  call dword ptr [edi] */
    { uint32_t _ct = MR32(c->edi); PUSH32(0x94d636u); DISPATCH_CALL(c, _ct); }
    /* 0094d636  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094d638  je 0x94d6b9 */
    if(CC_E) goto L_0094d6b9;
    goto L_0094d63a;
L_0094d63a:; /* --- block --- */
    /* 0094d63a  cmp dword ptr [0x116f628], 0 */
    { uint32_t _a=MR32(0x116f628u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0094d641  je 0x94d6b9 */
    if(CC_E) goto L_0094d6b9;
    goto L_0094d643;
L_0094d643:; /* --- block --- */
    /* 0094d643  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 0094d649  test ecx, ecx */
    { uint32_t _r=c->ecx & c->ecx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0094d64b  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d651;
L_0094d651:; /* --- block --- */
    /* 0094d651  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d653  call dword ptr [eax + 0x108] */
    { uint32_t _ct = MR32(c->eax+0x108u); PUSH32(0x94d659u); DISPATCH_CALL(c, _ct); }
    /* 0094d659  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d65b  jne 0x94da72 */
    if(CC_NE) goto L_0094da72;
    goto L_0094d661;
L_0094d661:; /* --- block --- */
    /* 0094d661  mov ecx, dword ptr [0x116e390] */
    c->ecx = (uint32_t)(MR32(0x116e390u));
    /* 0094d667  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d669  call dword ptr [eax + 0x10c] */
    { uint32_t _ct = MR32(c->eax+0x10cu); PUSH32(0x94d66fu); DISPATCH_CALL(c, _ct); }
    /* 0094d66f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d671  jne 0x94da72 */
    if(CC_NE) goto L_0094da72;
    goto L_0094d677;
L_0094d677:; /* --- block --- */
    /* 0094d677  mov eax, dword ptr [0x116f628] */
    c->eax = (uint32_t)(MR32(0x116f628u));
    /* 0094d67c  mov edi, dword ptr [eax] */
    c->edi = (uint32_t)(MR32(c->eax));
    /* 0094d67e  mov ecx, dword ptr [0x11fd0b4] */
    c->ecx = (uint32_t)(MR32(0x11fd0b4u));
    /* 0094d684  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d686  push 0 */
    PUSH32(0x0u);
    /* 0094d688  add edi, 0x60 */
    { uint32_t _a=c->edi,_b=0x60u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->edi = (uint32_t)(_r); }
    /* 0094d68b  call dword ptr [eax + 0x30] */
    { uint32_t _ct = MR32(c->eax+0x30u); PUSH32(0x94d68eu); DISPATCH_CALL(c, _ct); }
    /* 0094d68e  mov ecx, dword ptr [0x116f628] */
    c->ecx = (uint32_t)(MR32(0x116f628u));
    /* 0094d694  push eax */
    PUSH32(c->eax);
    /* 0094d695  call dword ptr [edi] */
    { uint32_t _ct = MR32(c->edi); PUSH32(0x94d697u); DISPATCH_CALL(c, _ct); }
    /* 0094d697  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d699  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x3fu); c->edi = (uint32_t)(_r); }
    /* 0094d69b  push edi */
    PUSH32(c->edi);
    /* 0094d69c  push edi */
    PUSH32(c->edi);
    /* 0094d69d  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d69f  call dword ptr [eax + 0x250] */
    { uint32_t _ct = MR32(c->eax+0x250u); PUSH32(0x94d6a5u); DISPATCH_CALL(c, _ct); }
    /* 0094d6a5  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d6a7  push 1 */
    PUSH32(0x1u);
    /* 0094d6a9  push 1 */
    PUSH32(0x1u);
    /* 0094d6ab  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d6ad  call dword ptr [eax + 0x270] */
    { uint32_t _ct = MR32(c->eax+0x270u); PUSH32(0x94d6b3u); DISPATCH_CALL(c, _ct); }
    /* 0094d6b3  push edi */
    PUSH32(c->edi);
    /* 0094d6b4  jmp 0x94d609 */
    goto L_0094d609;
L_0094d6b9:; /* --- block --- */
    /* 0094d6b9  cmp dword ptr [esp + 0x10], 0 */
    { uint32_t _a=MR32(c->esp+0x10u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d6be  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d6c4;
L_0094d6c4:; /* --- block --- */
    /* 0094d6c4  mov ecx, dword ptr [0x11df164] */
    c->ecx = (uint32_t)(MR32(0x11df164u));
    /* 0094d6ca  fldz  */
    FPUSH(0.0);
    /* 0094d6cc  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094d6ce  push ecx */
    PUSH32(c->ecx);
    /* 0094d6cf  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0094d6d2  push dword ptr [esp + 0x14] */
    PUSH32(MR32(c->esp+0x14u));
    /* 0094d6d6  push 0x1f */
    PUSH32(0x1fu);
    /* 0094d6d8  push 2 */
    PUSH32(0x2u);
    /* 0094d6da  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x94d6ddu); DISPATCH_CALL(c, _ct); }
    /* 0094d6dd  jmp 0x94da72 */
    goto L_0094da72;
L_0094d6e2:; /* --- block --- */
    /* 0094d6e2  cmp byte ptr [esp + 0x24], 0 */
    { uint32_t _a=MR8(c->esp+0x24u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0094d6e7  je 0x94d950 */
    if(CC_E) goto L_0094d950;
    goto L_0094d6ed;
L_0094d6ed:; /* --- block --- */
    /* 0094d6ed  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d6ef  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d6f1  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d6f7u); DISPATCH_CALL(c, _ct); }
    /* 0094d6f7  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0094d6f9  je 0x94d70e */
    if(CC_E) goto L_0094d70e;
    goto L_0094d6fb;
L_0094d6fb:; /* --- block --- */
    /* 0094d6fb  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d6fd  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d6ff  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d705u); DISPATCH_CALL(c, _ct); }
    /* 0094d705  cmp eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d708  jne 0x94d950 */
    if(CC_NE) goto L_0094d950;
    goto L_0094d70e;
L_0094d70e:; /* --- block --- */
    /* 0094d70e  mov ebx, dword ptr [esi + 0x124] */
    c->ebx = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d714  test ebx, ebx */
    { uint32_t _r=c->ebx & c->ebx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0094d716  je 0x94d950 */
    if(CC_E) goto L_0094d950;
    goto L_0094d71c;
L_0094d71c:; /* --- block --- */
    /* 0094d71c  push 0x32 */
    PUSH32(0x32u);
    /* 0094d71e  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d720  call 0x501cd9 */
    PUSH32(0x94d725u); sub_00501cd9(c);
    /* 0094d725  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d727  je 0x94d772 */
    if(CC_E) goto L_0094d772;
    goto L_0094d729;
L_0094d729:; /* --- block --- */
    /* 0094d729  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d72b  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d72d  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d733u); DISPATCH_CALL(c, _ct); }
    /* 0094d733  cmp eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d736  je 0x94d762 */
    if(CC_E) goto L_0094d762;
    goto L_0094d738;
L_0094d738:; /* --- block --- */
    /* 0094d738  mov eax, dword ptr [esi + 0x124] */
    c->eax = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d73e  fld dword ptr [0xd2b0d4] */
    FPUSH((double)MRF32(0xd2b0d4u));
    /* 0094d744  mov byte ptr [eax + 0x99c], 1 */
    MR8(c->eax+0x99cu) = (0x1u);
    /* 0094d74b  mov eax, dword ptr [esi + 0x124] */
    c->eax = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d751  push 1 */
    PUSH32(0x1u);
    /* 0094d753  fstp dword ptr [eax + 0x24] */
    MRF32(c->eax+0x24u) = (float)ST(0);
    FPOP();
    /* 0094d756  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d758  push 0xb */
    PUSH32(0xbu);
    /* 0094d75a  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d75c  call dword ptr [eax + 0x270] */
    { uint32_t _ct = MR32(c->eax+0x270u); PUSH32(0x94d762u); DISPATCH_CALL(c, _ct); }
    /* 0094d762  mov ecx, dword ptr [esi + 0x124] */
    c->ecx = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d768  call 0x98d6b0 */
    PUSH32(0x94d76du); sub_0098d6b0(c);
    /* 0094d76d  jmp 0x94da72 */
    goto L_0094da72;
L_0094d762:; /* --- block --- */
    /* 0094d762  mov ecx, dword ptr [esi + 0x124] */
    c->ecx = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d768  call 0x98d6b0 */
    PUSH32(0x94d76du); sub_0098d6b0(c);
    /* 0094d76d  jmp 0x94da72 */
    goto L_0094da72;
L_0094d772:; /* --- block --- */
    /* 0094d772  push 0x33 */
    PUSH32(0x33u);
    /* 0094d774  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d776  call 0x501cd9 */
    PUSH32(0x94d77bu); sub_00501cd9(c);
    /* 0094d77b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d77d  je 0x94d7c8 */
    if(CC_E) goto L_0094d7c8;
    goto L_0094d77f;
L_0094d77f:; /* --- block --- */
    /* 0094d77f  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d781  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d783  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d789u); DISPATCH_CALL(c, _ct); }
    /* 0094d789  cmp eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d78c  je 0x94d7b8 */
    if(CC_E) goto L_0094d7b8;
    goto L_0094d78e;
L_0094d78e:; /* --- block --- */
    /* 0094d78e  mov eax, dword ptr [esi + 0x124] */
    c->eax = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d794  fld dword ptr [0xd2b0d4] */
    FPUSH((double)MRF32(0xd2b0d4u));
    /* 0094d79a  mov byte ptr [eax + 0x99c], 1 */
    MR8(c->eax+0x99cu) = (0x1u);
    /* 0094d7a1  mov eax, dword ptr [esi + 0x124] */
    c->eax = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d7a7  push 1 */
    PUSH32(0x1u);
    /* 0094d7a9  fstp dword ptr [eax + 0x24] */
    MRF32(c->eax+0x24u) = (float)ST(0);
    FPOP();
    /* 0094d7ac  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d7ae  push 0xb */
    PUSH32(0xbu);
    /* 0094d7b0  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d7b2  call dword ptr [eax + 0x270] */
    { uint32_t _ct = MR32(c->eax+0x270u); PUSH32(0x94d7b8u); DISPATCH_CALL(c, _ct); }
    /* 0094d7b8  mov ecx, dword ptr [esi + 0x124] */
    c->ecx = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d7be  call 0x98d6b8 */
    PUSH32(0x94d7c3u); sub_0098d6b8(c);
    /* 0094d7c3  jmp 0x94da72 */
    goto L_0094da72;
L_0094d7b8:; /* --- block --- */
    /* 0094d7b8  mov ecx, dword ptr [esi + 0x124] */
    c->ecx = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d7be  call 0x98d6b8 */
    PUSH32(0x94d7c3u); sub_0098d6b8(c);
    /* 0094d7c3  jmp 0x94da72 */
    goto L_0094da72;
L_0094d7c8:; /* --- block --- */
    /* 0094d7c8  push 0xf */
    PUSH32(0xfu);
    /* 0094d7ca  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d7cc  call 0x501cd9 */
    PUSH32(0x94d7d1u); sub_00501cd9(c);
    /* 0094d7d1  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d7d3  jne 0x94d834 */
    if(CC_NE) goto L_0094d834;
    goto L_0094d7d5;
L_0094d7d5:; /* --- block --- */
    /* 0094d7d5  push 0x10 */
    PUSH32(0x10u);
    /* 0094d7d7  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d7d9  call 0x501cd9 */
    PUSH32(0x94d7deu); sub_00501cd9(c);
    /* 0094d7de  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d7e0  jne 0x94d834 */
    if(CC_NE) goto L_0094d834;
    goto L_0094d7e2;
L_0094d7e2:; /* --- block --- */
    /* 0094d7e2  push 0x11 */
    PUSH32(0x11u);
    /* 0094d7e4  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d7e6  call 0x501cd9 */
    PUSH32(0x94d7ebu); sub_00501cd9(c);
    /* 0094d7eb  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d7ed  jne 0x94d834 */
    if(CC_NE) goto L_0094d834;
    goto L_0094d7ef;
L_0094d7ef:; /* --- block --- */
    /* 0094d7ef  push 0x12 */
    PUSH32(0x12u);
    /* 0094d7f1  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d7f3  call 0x501cd9 */
    PUSH32(0x94d7f8u); sub_00501cd9(c);
    /* 0094d7f8  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d7fa  jne 0x94d834 */
    if(CC_NE) goto L_0094d834;
    goto L_0094d7fc;
L_0094d7fc:; /* --- block --- */
    /* 0094d7fc  push 0x13 */
    PUSH32(0x13u);
    /* 0094d7fe  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d800  call 0x501cd9 */
    PUSH32(0x94d805u); sub_00501cd9(c);
    /* 0094d805  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d807  jne 0x94d834 */
    if(CC_NE) goto L_0094d834;
    goto L_0094d809;
L_0094d809:; /* --- block --- */
    /* 0094d809  push 0x14 */
    PUSH32(0x14u);
    /* 0094d80b  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d80d  call 0x501cd9 */
    PUSH32(0x94d812u); sub_00501cd9(c);
    /* 0094d812  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d814  jne 0x94d834 */
    if(CC_NE) goto L_0094d834;
    goto L_0094d816;
L_0094d816:; /* --- block --- */
    /* 0094d816  push 0x15 */
    PUSH32(0x15u);
    /* 0094d818  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d81a  call 0x501cd9 */
    PUSH32(0x94d81fu); sub_00501cd9(c);
    /* 0094d81f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d821  jne 0x94d834 */
    if(CC_NE) goto L_0094d834;
    goto L_0094d823;
L_0094d823:; /* --- block --- */
    /* 0094d823  push 0x16 */
    PUSH32(0x16u);
    /* 0094d825  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d827  call 0x501cd9 */
    PUSH32(0x94d82cu); sub_00501cd9(c);
    /* 0094d82c  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d82e  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d834;
L_0094d834:; /* --- block --- */
    /* 0094d834  push 0xf */
    PUSH32(0xfu);
    /* 0094d836  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d838  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x3fu); c->edi = (uint32_t)(_r); }
    /* 0094d83a  call 0x501cd9 */
    PUSH32(0x94d83fu); sub_00501cd9(c);
    /* 0094d83f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d841  je 0x94d846 */
    if(CC_E) goto L_0094d846;
    goto L_0094d843;
L_0094d843:; /* --- block --- */
    /* 0094d843  inc edi */
    { uint32_t _a=c->edi,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->edi = (uint32_t)(_r); }
    /* 0094d844  jmp 0x94d8bc */
    goto L_0094d8bc;
L_0094d846:; /* --- block --- */
    /* 0094d846  push 0x10 */
    PUSH32(0x10u);
    /* 0094d848  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d84a  call 0x501cd9 */
    PUSH32(0x94d84fu); sub_00501cd9(c);
    /* 0094d84f  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d851  je 0x94d857 */
    if(CC_E) goto L_0094d857;
    goto L_0094d853;
L_0094d853:; /* --- block --- */
    /* 0094d853  push 2 */
    PUSH32(0x2u);
    /* 0094d855  jmp 0x94d8bb */
    goto L_0094d8bb;
L_0094d857:; /* --- block --- */
    /* 0094d857  push 0x11 */
    PUSH32(0x11u);
    /* 0094d859  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d85b  call 0x501cd9 */
    PUSH32(0x94d860u); sub_00501cd9(c);
    /* 0094d860  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d862  je 0x94d868 */
    if(CC_E) goto L_0094d868;
    goto L_0094d864;
L_0094d864:; /* --- block --- */
    /* 0094d864  push 3 */
    PUSH32(0x3u);
    /* 0094d866  jmp 0x94d8bb */
    goto L_0094d8bb;
L_0094d868:; /* --- block --- */
    /* 0094d868  push 0x12 */
    PUSH32(0x12u);
    /* 0094d86a  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d86c  call 0x501cd9 */
    PUSH32(0x94d871u); sub_00501cd9(c);
    /* 0094d871  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d873  je 0x94d879 */
    if(CC_E) goto L_0094d879;
    goto L_0094d875;
L_0094d875:; /* --- block --- */
    /* 0094d875  push 4 */
    PUSH32(0x4u);
    /* 0094d877  jmp 0x94d8bb */
    goto L_0094d8bb;
L_0094d879:; /* --- block --- */
    /* 0094d879  push 0x13 */
    PUSH32(0x13u);
    /* 0094d87b  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d87d  call 0x501cd9 */
    PUSH32(0x94d882u); sub_00501cd9(c);
    /* 0094d882  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d884  je 0x94d88a */
    if(CC_E) goto L_0094d88a;
    goto L_0094d886;
L_0094d886:; /* --- block --- */
    /* 0094d886  push 5 */
    PUSH32(0x5u);
    /* 0094d888  jmp 0x94d8bb */
    goto L_0094d8bb;
L_0094d88a:; /* --- block --- */
    /* 0094d88a  push 0x14 */
    PUSH32(0x14u);
    /* 0094d88c  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d88e  call 0x501cd9 */
    PUSH32(0x94d893u); sub_00501cd9(c);
    /* 0094d893  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d895  je 0x94d89b */
    if(CC_E) goto L_0094d89b;
    goto L_0094d897;
L_0094d897:; /* --- block --- */
    /* 0094d897  push 6 */
    PUSH32(0x6u);
    /* 0094d899  jmp 0x94d8bb */
    goto L_0094d8bb;
L_0094d89b:; /* --- block --- */
    /* 0094d89b  push 0x15 */
    PUSH32(0x15u);
    /* 0094d89d  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d89f  call 0x501cd9 */
    PUSH32(0x94d8a4u); sub_00501cd9(c);
    /* 0094d8a4  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d8a6  je 0x94d8ac */
    if(CC_E) goto L_0094d8ac;
    goto L_0094d8a8;
L_0094d8a8:; /* --- block --- */
    /* 0094d8a8  push 7 */
    PUSH32(0x7u);
    /* 0094d8aa  jmp 0x94d8bb */
    goto L_0094d8bb;
L_0094d8ac:; /* --- block --- */
    /* 0094d8ac  push 0x16 */
    PUSH32(0x16u);
    /* 0094d8ae  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d8b0  call 0x501cd9 */
    PUSH32(0x94d8b5u); sub_00501cd9(c);
    /* 0094d8b5  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094d8b7  je 0x94d8bc */
    if(CC_E) goto L_0094d8bc;
    goto L_0094d8b9;
L_0094d8b9:; /* --- block --- */
    /* 0094d8b9  push 8 */
    PUSH32(0x8u);
    /* 0094d8bb  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0094d8bc  cmp dword ptr [ebx + 0x18], 0 */
    { uint32_t _a=MR32(c->ebx+0x18u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d8c0  jne 0x94d8c9 */
    if(CC_NE) goto L_0094d8c9;
    goto L_0094d8c2;
L_0094d8bb:; /* --- block --- */
    /* 0094d8bb  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0094d8bc  cmp dword ptr [ebx + 0x18], 0 */
    { uint32_t _a=MR32(c->ebx+0x18u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d8c0  jne 0x94d8c9 */
    if(CC_NE) goto L_0094d8c9;
    goto L_0094d8c2;
L_0094d8bc:; /* --- block --- */
    /* 0094d8bc  cmp dword ptr [ebx + 0x18], 0 */
    { uint32_t _a=MR32(c->ebx+0x18u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d8c0  jne 0x94d8c9 */
    if(CC_NE) goto L_0094d8c9;
    goto L_0094d8c2;
L_0094d8c2:; /* --- block --- */
    /* 0094d8c2  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0094d8c4  call 0x98da7b */
    PUSH32(0x94d8c9u); sub_0098da7b(c);
    /* 0094d8c9  mov ecx, dword ptr [esi + 0x124] */
    c->ecx = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d8cf  call 0x98d5d9 */
    PUSH32(0x94d8d4u); sub_0098d5d9(c);
    /* 0094d8d4  cmp eax, edi */
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d8d6  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d8dc;
L_0094d8c9:; /* --- block --- */
    /* 0094d8c9  mov ecx, dword ptr [esi + 0x124] */
    c->ecx = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d8cf  call 0x98d5d9 */
    PUSH32(0x94d8d4u); sub_0098d5d9(c);
    /* 0094d8d4  cmp eax, edi */
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d8d6  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d8dc;
L_0094d8dc:; /* --- block --- */
    /* 0094d8dc  mov eax, dword ptr [esi + 0x124] */
    c->eax = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d8e2  cmp edi, dword ptr [eax + 0x18] */
    { uint32_t _a=c->edi,_b=MR32(c->eax+0x18u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d8e5  jg 0x94da72 */
    if(CC_G) goto L_0094da72;
    goto L_0094d8eb;
L_0094d8eb:; /* --- block --- */
    /* 0094d8eb  mov ebx, dword ptr [esp + 0x14] */
    c->ebx = (uint32_t)(MR32(c->esp+0x14u));
    /* 0094d8ef  test ebx, ebx */
    { uint32_t _r=c->ebx & c->ebx; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0094d8f1  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d8f7;
L_0094d8f7:; /* --- block --- */
    /* 0094d8f7  mov eax, dword ptr [ebx] */
    c->eax = (uint32_t)(MR32(c->ebx));
    /* 0094d8f9  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0094d8fb  call dword ptr [eax + 0x1e4] */
    { uint32_t _ct = MR32(c->eax+0x1e4u); PUSH32(0x94d901u); DISPATCH_CALL(c, _ct); }
    /* 0094d901  cmp eax, edi */
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d903  jne 0x94da72 */
    if(CC_NE) goto L_0094da72;
    goto L_0094d909;
L_0094d909:; /* --- block --- */
    /* 0094d909  mov eax, dword ptr [ebx] */
    c->eax = (uint32_t)(MR32(c->ebx));
    /* 0094d90b  mov ecx, ebx */
    c->ecx = (uint32_t)(c->ebx);
    /* 0094d90d  call dword ptr [eax + 0x194] */
    { uint32_t _ct = MR32(c->eax+0x194u); PUSH32(0x94d913u); DISPATCH_CALL(c, _ct); }
    /* 0094d913  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d915  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d91b;
L_0094d91b:; /* --- block --- */
    /* 0094d91b  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d91d  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d91f  call dword ptr [eax + 0x274] */
    { uint32_t _ct = MR32(c->eax+0x274u); PUSH32(0x94d925u); DISPATCH_CALL(c, _ct); }
    /* 0094d925  cmp eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094d928  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d92e;
L_0094d92e:; /* --- block --- */
    /* 0094d92e  mov eax, dword ptr [esi + 0x124] */
    c->eax = (uint32_t)(MR32(c->esi+0x124u));
    /* 0094d934  fld dword ptr [0xdf4efc] */
    FPUSH((double)MRF32(0xdf4efcu));
    /* 0094d93a  push 1 */
    PUSH32(0x1u);
    /* 0094d93c  fstp dword ptr [eax + 0x24] */
    MRF32(c->eax+0x24u) = (float)ST(0);
    FPOP();
    /* 0094d93f  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d941  push 0xb */
    PUSH32(0xbu);
    /* 0094d943  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d945  call dword ptr [eax + 0x270] */
    { uint32_t _ct = MR32(c->eax+0x270u); PUSH32(0x94d94bu); DISPATCH_CALL(c, _ct); }
    /* 0094d94b  jmp 0x94da72 */
    goto L_0094da72;
L_0094d950:; /* --- block --- */
    /* 0094d950  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094d952  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094d954  call dword ptr [eax + 0x280] */
    { uint32_t _ct = MR32(c->eax+0x280u); PUSH32(0x94d95au); DISPATCH_CALL(c, _ct); }
    /* 0094d95a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d95c  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d962;
L_0094d962:; /* --- block --- */
    /* 0094d962  push 0xf */
    PUSH32(0xfu);
    /* 0094d964  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0094d965  push edi */
    PUSH32(c->edi);
    /* 0094d966  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d968  call 0x501cd9 */
    PUSH32(0x94d96du); sub_00501cd9(c);
    /* 0094d96d  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d96f  jne 0x94d9d0 */
    if(CC_NE) goto L_0094d9d0;
    goto L_0094d971;
L_0094d971:; /* --- block --- */
    /* 0094d971  push 0x10 */
    PUSH32(0x10u);
    /* 0094d973  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d975  call 0x501cd9 */
    PUSH32(0x94d97au); sub_00501cd9(c);
    /* 0094d97a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d97c  jne 0x94d9d0 */
    if(CC_NE) goto L_0094d9d0;
    goto L_0094d97e;
L_0094d97e:; /* --- block --- */
    /* 0094d97e  push 0x11 */
    PUSH32(0x11u);
    /* 0094d980  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d982  call 0x501cd9 */
    PUSH32(0x94d987u); sub_00501cd9(c);
    /* 0094d987  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d989  jne 0x94d9d0 */
    if(CC_NE) goto L_0094d9d0;
    goto L_0094d98b;
L_0094d98b:; /* --- block --- */
    /* 0094d98b  push 0x12 */
    PUSH32(0x12u);
    /* 0094d98d  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d98f  call 0x501cd9 */
    PUSH32(0x94d994u); sub_00501cd9(c);
    /* 0094d994  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d996  jne 0x94d9d0 */
    if(CC_NE) goto L_0094d9d0;
    goto L_0094d998;
L_0094d998:; /* --- block --- */
    /* 0094d998  push 0x13 */
    PUSH32(0x13u);
    /* 0094d99a  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d99c  call 0x501cd9 */
    PUSH32(0x94d9a1u); sub_00501cd9(c);
    /* 0094d9a1  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d9a3  jne 0x94d9d0 */
    if(CC_NE) goto L_0094d9d0;
    goto L_0094d9a5;
L_0094d9a5:; /* --- block --- */
    /* 0094d9a5  push 0x14 */
    PUSH32(0x14u);
    /* 0094d9a7  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d9a9  call 0x501cd9 */
    PUSH32(0x94d9aeu); sub_00501cd9(c);
    /* 0094d9ae  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d9b0  jne 0x94d9d0 */
    if(CC_NE) goto L_0094d9d0;
    goto L_0094d9b2;
L_0094d9b2:; /* --- block --- */
    /* 0094d9b2  push 0x15 */
    PUSH32(0x15u);
    /* 0094d9b4  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d9b6  call 0x501cd9 */
    PUSH32(0x94d9bbu); sub_00501cd9(c);
    /* 0094d9bb  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d9bd  jne 0x94d9d0 */
    if(CC_NE) goto L_0094d9d0;
    goto L_0094d9bf;
L_0094d9bf:; /* --- block --- */
    /* 0094d9bf  push 0x16 */
    PUSH32(0x16u);
    /* 0094d9c1  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d9c3  call 0x501cd9 */
    PUSH32(0x94d9c8u); sub_00501cd9(c);
    /* 0094d9c8  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d9ca  je 0x94da72 */
    if(CC_E) goto L_0094da72;
    goto L_0094d9d0;
L_0094d9d0:; /* --- block --- */
    /* 0094d9d0  push edi */
    PUSH32(c->edi);
    /* 0094d9d1  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d9d3  xor esi, esi */
    { uint32_t _r=(c->esi) ^ (c->esi); FLAGS_LOG_M(_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0094d9d5  call 0x501cd9 */
    PUSH32(0x94d9dau); sub_00501cd9(c);
    /* 0094d9da  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d9dc  jne 0x94da55 */
    if(CC_NE) goto L_0094da55;
    goto L_0094d9de;
L_0094d9de:; /* --- block --- */
    /* 0094d9de  push 0x10 */
    PUSH32(0x10u);
    /* 0094d9e0  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d9e2  call 0x501cd9 */
    PUSH32(0x94d9e7u); sub_00501cd9(c);
    /* 0094d9e7  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d9e9  je 0x94d9f0 */
    if(CC_E) goto L_0094d9f0;
    goto L_0094d9eb;
L_0094d9eb:; /* --- block --- */
    /* 0094d9eb  xor esi, esi */
    { uint32_t _r=(c->esi) ^ (c->esi); FLAGS_LOG_M(_r,32,0x00u); c->esi = (uint32_t)(_r); }
    /* 0094d9ed  inc esi */
    { uint32_t _a=c->esi,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->esi = (uint32_t)(_r); }
    /* 0094d9ee  jmp 0x94da55 */
    goto L_0094da55;
L_0094d9f0:; /* --- block --- */
    /* 0094d9f0  push 0x11 */
    PUSH32(0x11u);
    /* 0094d9f2  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094d9f4  call 0x501cd9 */
    PUSH32(0x94d9f9u); sub_00501cd9(c);
    /* 0094d9f9  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094d9fb  je 0x94da01 */
    if(CC_E) goto L_0094da01;
    goto L_0094d9fd;
L_0094d9fd:; /* --- block --- */
    /* 0094d9fd  push 2 */
    PUSH32(0x2u);
    /* 0094d9ff  jmp 0x94da54 */
    goto L_0094da54;
L_0094da01:; /* --- block --- */
    /* 0094da01  push 0x12 */
    PUSH32(0x12u);
    /* 0094da03  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da05  call 0x501cd9 */
    PUSH32(0x94da0au); sub_00501cd9(c);
    /* 0094da0a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094da0c  je 0x94da12 */
    if(CC_E) goto L_0094da12;
    goto L_0094da0e;
L_0094da0e:; /* --- block --- */
    /* 0094da0e  push 3 */
    PUSH32(0x3u);
    /* 0094da10  jmp 0x94da54 */
    goto L_0094da54;
L_0094da12:; /* --- block --- */
    /* 0094da12  push 0x13 */
    PUSH32(0x13u);
    /* 0094da14  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da16  call 0x501cd9 */
    PUSH32(0x94da1bu); sub_00501cd9(c);
    /* 0094da1b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094da1d  je 0x94da23 */
    if(CC_E) goto L_0094da23;
    goto L_0094da1f;
L_0094da1f:; /* --- block --- */
    /* 0094da1f  push 4 */
    PUSH32(0x4u);
    /* 0094da21  jmp 0x94da54 */
    goto L_0094da54;
L_0094da23:; /* --- block --- */
    /* 0094da23  push 0x14 */
    PUSH32(0x14u);
    /* 0094da25  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da27  call 0x501cd9 */
    PUSH32(0x94da2cu); sub_00501cd9(c);
    /* 0094da2c  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094da2e  je 0x94da34 */
    if(CC_E) goto L_0094da34;
    goto L_0094da30;
L_0094da30:; /* --- block --- */
    /* 0094da30  push 5 */
    PUSH32(0x5u);
    /* 0094da32  jmp 0x94da54 */
    goto L_0094da54;
L_0094da34:; /* --- block --- */
    /* 0094da34  push 0x15 */
    PUSH32(0x15u);
    /* 0094da36  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da38  call 0x501cd9 */
    PUSH32(0x94da3du); sub_00501cd9(c);
    /* 0094da3d  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094da3f  je 0x94da45 */
    if(CC_E) goto L_0094da45;
    goto L_0094da41;
L_0094da41:; /* --- block --- */
    /* 0094da41  push 6 */
    PUSH32(0x6u);
    /* 0094da43  jmp 0x94da54 */
    goto L_0094da54;
L_0094da45:; /* --- block --- */
    /* 0094da45  push 0x16 */
    PUSH32(0x16u);
    /* 0094da47  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da49  call 0x501cd9 */
    PUSH32(0x94da4eu); sub_00501cd9(c);
    /* 0094da4e  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094da50  je 0x94da55 */
    if(CC_E) goto L_0094da55;
    goto L_0094da52;
L_0094da52:; /* --- block --- */
    /* 0094da52  push 7 */
    PUSH32(0x7u);
    /* 0094da54  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0094da55  lea eax, [esi + 0xf] */
    c->eax = (uint32_t)((c->esi+0xfu));
    /* 0094da58  cmp eax, edi */
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094da5a  jle 0x94da66 */
    if(CC_LE) goto L_0094da66;
    goto L_0094da5c;
L_0094da54:; /* --- block --- */
    /* 0094da54  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0094da55  lea eax, [esi + 0xf] */
    c->eax = (uint32_t)((c->esi+0xfu));
    /* 0094da58  cmp eax, edi */
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094da5a  jle 0x94da66 */
    if(CC_LE) goto L_0094da66;
    goto L_0094da5c;
L_0094da55:; /* --- block --- */
    /* 0094da55  lea eax, [esi + 0xf] */
    c->eax = (uint32_t)((c->esi+0xfu));
    /* 0094da58  cmp eax, edi */
    { uint32_t _a=c->eax,_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094da5a  jle 0x94da66 */
    if(CC_LE) goto L_0094da66;
    goto L_0094da5c;
L_0094da5c:; /* --- block --- */
    /* 0094da5c  cmp eax, 0x16 */
    { uint32_t _a=c->eax,_b=0x16u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094da5f  jle 0x94da68 */
    if(CC_LE) goto L_0094da68;
    goto L_0094da61;
L_0094da61:; /* --- block --- */
    /* 0094da61  push 0x16 */
    PUSH32(0x16u);
    /* 0094da63  pop eax */
    { uint32_t _t; POP32(_t); c->eax = (uint32_t)(_t); }
    /* 0094da64  jmp 0x94da68 */
    goto L_0094da68;
L_0094da66:; /* --- block --- */
    /* 0094da66  mov eax, edi */
    c->eax = (uint32_t)(c->edi);
    /* 0094da68  push 0 */
    PUSH32(0x0u);
    /* 0094da6a  push eax */
    PUSH32(c->eax);
    /* 0094da6b  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da6d  call 0x501d0b */
    PUSH32(0x94da72u); sub_00501d0b(c);
    /* 0094da72  push 0x21 */
    PUSH32(0x21u);
    /* 0094da74  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da76  call 0x501cd9 */
    PUSH32(0x94da7bu); sub_00501cd9(c);
    /* 0094da7b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094da7d  je 0x94dc01 */
    if(CC_E) goto L_0094dc01;
    goto L_0094da83;
L_0094da68:; /* --- block --- */
    /* 0094da68  push 0 */
    PUSH32(0x0u);
    /* 0094da6a  push eax */
    PUSH32(c->eax);
    /* 0094da6b  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da6d  call 0x501d0b */
    PUSH32(0x94da72u); sub_00501d0b(c);
    /* 0094da72  push 0x21 */
    PUSH32(0x21u);
    /* 0094da74  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da76  call 0x501cd9 */
    PUSH32(0x94da7bu); sub_00501cd9(c);
    /* 0094da7b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094da7d  je 0x94dc01 */
    if(CC_E) goto L_0094dc01;
    goto L_0094da83;
L_0094da6b:; /* --- block --- */
    /* 0094da6b  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da6d  call 0x501d0b */
    PUSH32(0x94da72u); sub_00501d0b(c);
    /* 0094da72  push 0x21 */
    PUSH32(0x21u);
    /* 0094da74  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da76  call 0x501cd9 */
    PUSH32(0x94da7bu); sub_00501cd9(c);
    /* 0094da7b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094da7d  je 0x94dc01 */
    if(CC_E) goto L_0094dc01;
    goto L_0094da83;
L_0094da72:; /* --- block --- */
    /* 0094da72  push 0x21 */
    PUSH32(0x21u);
    /* 0094da74  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094da76  call 0x501cd9 */
    PUSH32(0x94da7bu); sub_00501cd9(c);
    /* 0094da7b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094da7d  je 0x94dc01 */
    if(CC_E) goto L_0094dc01;
    goto L_0094da83;
L_0094da83:; /* --- block --- */
    /* 0094da83  cmp dword ptr [esp + 0x10], 0 */
    { uint32_t _a=MR32(c->esp+0x10u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094da88  je 0x94dc01 */
    if(CC_E) goto L_0094dc01;
    goto L_0094da8e;
L_0094da8e:; /* --- block --- */
    /* 0094da8e  mov ecx, dword ptr [0x11df164] */
    c->ecx = (uint32_t)(MR32(0x11df164u));
    /* 0094da94  fldz  */
    FPUSH(0.0);
    /* 0094da96  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0094da98  push ecx */
    PUSH32(c->ecx);
    /* 0094da99  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0094da9c  push dword ptr [esp + 0x14] */
    PUSH32(MR32(c->esp+0x14u));
    /* 0094daa0  push 0x1f */
    PUSH32(0x1fu);
    /* 0094daa2  push 2 */
    PUSH32(0x2u);
    /* 0094daa4  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x94daa7u); DISPATCH_CALL(c, _ct); }
    /* 0094daa7  jmp 0x94dc01 */
    goto L_0094dc01;
L_0094daac:; /* --- block --- */
    /* 0094daac  xor esi, esi */
    { uint32_t _r=(c->esi) ^ (c->esi); FLAGS_LOG_M(_r,32,0x00u); c->esi = (uint32_t)(_r); }
    /* 0094daae  cmp esi, 3 */
    { uint32_t _a=c->esi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dab1  je 0x94dad9 */
    if(CC_E) goto L_0094dad9;
    goto L_0094dab3;
L_0094daae:; /* --- block --- */
    /* 0094daae  cmp esi, 3 */
    { uint32_t _a=c->esi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dab1  je 0x94dad9 */
    if(CC_E) goto L_0094dad9;
    goto L_0094dab3;
L_0094dab3:; /* --- block --- */
    /* 0094dab3  cmp esi, ebx */
    { uint32_t _a=c->esi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dab5  je 0x94dad9 */
    if(CC_E) goto L_0094dad9;
    goto L_0094dab7;
L_0094dab7:; /* --- block --- */
    /* 0094dab7  cmp esi, 0x28 */
    { uint32_t _a=c->esi,_b=0x28u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094daba  je 0x94dad9 */
    if(CC_E) goto L_0094dad9;
    goto L_0094dabc;
L_0094dabc:; /* --- block --- */
    /* 0094dabc  cmp esi, 0xd */
    { uint32_t _a=c->esi,_b=0xdu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dabf  je 0x94dad9 */
    if(CC_E) goto L_0094dad9;
    goto L_0094dac1;
L_0094dac1:; /* --- block --- */
    /* 0094dac1  cmp esi, 0x27 */
    { uint32_t _a=c->esi,_b=0x27u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dac4  je 0x94dad9 */
    if(CC_E) goto L_0094dad9;
    goto L_0094dac6;
L_0094dac6:; /* --- block --- */
    /* 0094dac6  cmp esi, 9 */
    { uint32_t _a=c->esi,_b=0x9u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094dac9  je 0x94dad9 */
    if(CC_E) goto L_0094dad9;
    goto L_0094dacb;
L_0094dacb:; /* --- block --- */
    /* 0094dacb  fldz  */
    FPUSH(0.0);
    /* 0094dacd  push ecx */
    PUSH32(c->ecx);
    /* 0094dace  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0094dad1  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094dad3  push esi */
    PUSH32(c->esi);
    /* 0094dad4  call 0x65b65b */
    PUSH32(0x94dad9u); sub_0065b65b(c);
    /* 0094dad9  inc esi */
    { uint32_t _a=c->esi,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->esi = (uint32_t)(_r); }
    /* 0094dada  cmp esi, 0x40 */
    { uint32_t _a=c->esi,_b=0x40u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0094dadd  jb 0x94daae */
    if(CC_B) goto L_0094daae;
    goto L_0094dadf;
L_0094dad9:; /* --- block --- */
    /* 0094dad9  inc esi */
    { uint32_t _a=c->esi,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->esi = (uint32_t)(_r); }
    /* 0094dada  cmp esi, 0x40 */
    { uint32_t _a=c->esi,_b=0x40u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0094dadd  jb 0x94daae */
    if(CC_B) goto L_0094daae;
    goto L_0094dadf;
L_0094dadf:; /* --- block --- */
    /* 0094dadf  jmp 0x94dc01 */
    goto L_0094dc01;
L_0094dae4:; /* --- block --- */
    /* 0094dae4  mov ebp, dword ptr [esp + 0x24] */
    c->ebp = (uint32_t)(MR32(c->esp+0x24u));
    /* 0094dae8  push 4 */
    PUSH32(0x4u);
    /* 0094daea  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094daec  call 0x5182d1 */
    PUSH32(0x94daf1u); sub_005182d1(c);
    /* 0094daf1  fstp dword ptr [esp + 0x24] */
    MRF32(c->esp+0x24u) = (float)ST(0);
    FPOP();
    /* 0094daf5  push 5 */
    PUSH32(0x5u);
    /* 0094daf7  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094daf9  call 0x5182d1 */
    PUSH32(0x94dafeu); sub_005182d1(c);
    /* 0094dafe  fstp dword ptr [esp + 0x18] */
    MRF32(c->esp+0x18u) = (float)ST(0);
    FPOP();
    /* 0094db02  push 6 */
    PUSH32(0x6u);
    /* 0094db04  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094db06  call 0x5182d1 */
    PUSH32(0x94db0bu); sub_005182d1(c);
    /* 0094db0b  fstp dword ptr [esp + 0x14] */
    MRF32(c->esp+0x14u) = (float)ST(0);
    FPOP();
    /* 0094db0f  push 7 */
    PUSH32(0x7u);
    /* 0094db11  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094db13  call 0x5182d1 */
    PUSH32(0x94db18u); sub_005182d1(c);
    /* 0094db18  fstp dword ptr [esp + 0x10] */
    MRF32(c->esp+0x10u) = (float)ST(0);
    FPOP();
    /* 0094db1c  lea edi, [esi + 0x4e4] */
    c->edi = (uint32_t)((c->esi+0x4e4u));
    /* 0094db22  cmp byte ptr [edi], bl */
    { uint32_t _a=MR8(c->edi),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0094db24  je 0x94db37 */
    if(CC_E) goto L_0094db37;
    goto L_0094db26;
L_0094db26:; /* --- block --- */
    /* 0094db26  push 3 */
    PUSH32(0x3u);
    /* 0094db28  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094db2a  call 0x5182d1 */
    PUSH32(0x94db2fu); sub_005182d1(c);
    /* 0094db2f  fstp dword ptr [esi + 0x4e8] */
    MRF32(c->esi+0x4e8u) = (float)ST(0);
    FPOP();
    /* 0094db35  mov byte ptr [edi], bl */
    MR8(c->edi) = ((uint8_t)c->ebx);
    /* 0094db37  push 0x40 */
    PUSH32(0x40u);
    /* 0094db39  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0094db3b  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0094db3c  mov edi, ebp */
    c->edi = (uint32_t)(c->ebp);
    /* 0094db3e  rep stosd dword ptr es:[edi], eax */
    { int32_t _s = DFSTEP(4); while(c->ecx){ MR32(c->edi) = c->eax; c->edi += _s; c->ecx--; } }
    /* 0094db40  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094db42  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094db44  call dword ptr [eax + 0x1dc] */
    { uint32_t _ct = MR32(c->eax+0x1dcu); PUSH32(0x94db4au); DISPATCH_CALL(c, _ct); }
    /* 0094db4a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094db4c  jne 0x94dc01 */
    if(CC_NE) goto L_0094dc01;
    goto L_0094db52;
L_0094db37:; /* --- block --- */
    /* 0094db37  push 0x40 */
    PUSH32(0x40u);
    /* 0094db39  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0094db3b  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0094db3c  mov edi, ebp */
    c->edi = (uint32_t)(c->ebp);
    /* 0094db3e  rep stosd dword ptr es:[edi], eax */
    { int32_t _s = DFSTEP(4); while(c->ecx){ MR32(c->edi) = c->eax; c->edi += _s; c->ecx--; } }
    /* 0094db40  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094db42  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094db44  call dword ptr [eax + 0x1dc] */
    { uint32_t _ct = MR32(c->eax+0x1dcu); PUSH32(0x94db4au); DISPATCH_CALL(c, _ct); }
    /* 0094db4a  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094db4c  jne 0x94dc01 */
    if(CC_NE) goto L_0094dc01;
    goto L_0094db52;
L_0094db52:; /* --- block --- */
    /* 0094db52  push 3 */
    PUSH32(0x3u);
    /* 0094db54  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094db56  call 0x5014d3 */
    PUSH32(0x94db5bu); sub_005014d3(c);
    /* 0094db5b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094db5d  je 0x94db68 */
    if(CC_E) goto L_0094db68;
    goto L_0094db5f;
L_0094db5f:; /* --- block --- */
    /* 0094db5f  fld dword ptr [esi + 0x4e8] */
    FPUSH((double)MRF32(c->esi+0x4e8u));
    /* 0094db65  fstp dword ptr [ebp + 0xc] */
    MRF32(c->ebp+0xcu) = (float)ST(0);
    FPOP();
    /* 0094db68  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094db6a  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094db6c  call dword ptr [eax + 0x33c] */
    { uint32_t _ct = MR32(c->eax+0x33cu); PUSH32(0x94db72u); DISPATCH_CALL(c, _ct); }
    /* 0094db72  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094db74  jne 0x94dc01 */
    if(CC_NE) goto L_0094dc01;
    goto L_0094db7a;
L_0094db68:; /* --- block --- */
    /* 0094db68  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 0094db6a  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0094db6c  call dword ptr [eax + 0x33c] */
    { uint32_t _ct = MR32(c->eax+0x33cu); PUSH32(0x94db72u); DISPATCH_CALL(c, _ct); }
    /* 0094db72  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094db74  jne 0x94dc01 */
    if(CC_NE) goto L_0094dc01;
    goto L_0094db7a;
L_0094db7a:; /* --- block --- */
    /* 0094db7a  push 4 */
    PUSH32(0x4u);
    /* 0094db7c  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094db7e  call 0x5014d3 */
    PUSH32(0x94db83u); sub_005014d3(c);
    /* 0094db83  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094db85  je 0x94db8e */
    if(CC_E) goto L_0094db8e;
    goto L_0094db87;
L_0094db87:; /* --- block --- */
    /* 0094db87  fld dword ptr [esp + 0x24] */
    FPUSH((double)MRF32(c->esp+0x24u));
    /* 0094db8b  fstp dword ptr [ebp + 0x10] */
    MRF32(c->ebp+0x10u) = (float)ST(0);
    FPOP();
    /* 0094db8e  push 5 */
    PUSH32(0x5u);
    /* 0094db90  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094db92  call 0x5014d3 */
    PUSH32(0x94db97u); sub_005014d3(c);
    /* 0094db97  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094db99  je 0x94dba2 */
    if(CC_E) goto L_0094dba2;
    goto L_0094db9b;
L_0094db8e:; /* --- block --- */
    /* 0094db8e  push 5 */
    PUSH32(0x5u);
    /* 0094db90  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094db92  call 0x5014d3 */
    PUSH32(0x94db97u); sub_005014d3(c);
    /* 0094db97  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094db99  je 0x94dba2 */
    if(CC_E) goto L_0094dba2;
    goto L_0094db9b;
L_0094db9b:; /* --- block --- */
    /* 0094db9b  fld dword ptr [esp + 0x18] */
    FPUSH((double)MRF32(c->esp+0x18u));
    /* 0094db9f  fstp dword ptr [ebp + 0x14] */
    MRF32(c->ebp+0x14u) = (float)ST(0);
    FPOP();
    /* 0094dba2  push 6 */
    PUSH32(0x6u);
    /* 0094dba4  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094dba6  call 0x5014d3 */
    PUSH32(0x94dbabu); sub_005014d3(c);
    /* 0094dbab  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094dbad  je 0x94dbb6 */
    if(CC_E) goto L_0094dbb6;
    goto L_0094dbaf;
L_0094dba2:; /* --- block --- */
    /* 0094dba2  push 6 */
    PUSH32(0x6u);
    /* 0094dba4  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094dba6  call 0x5014d3 */
    PUSH32(0x94dbabu); sub_005014d3(c);
    /* 0094dbab  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0094dbad  je 0x94dbb6 */
    if(CC_E) goto L_0094dbb6;
    goto L_0094dbaf;
L_0094dbaf:; /* --- block --- */
    /* 0094dbaf  fld dword ptr [esp + 0x14] */
    FPUSH((double)MRF32(c->esp+0x14u));
    /* 0094dbb3  fstp dword ptr [ebp + 0x18] */
    MRF32(c->ebp+0x18u) = (float)ST(0);
    FPOP();
    /* 0094dbb6  push 7 */
    PUSH32(0x7u);
    /* 0094dbb8  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094dbba  call 0x5014d3 */
    PUSH32(0x94dbbfu); sub_005014d3(c);
    /* 0094dbbf  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094dbc1  je 0x94dc01 */
    if(CC_E) goto L_0094dc01;
    goto L_0094dbc3;
L_0094dbb6:; /* --- block --- */
    /* 0094dbb6  push 7 */
    PUSH32(0x7u);
    /* 0094dbb8  mov ecx, ebp */
    c->ecx = (uint32_t)(c->ebp);
    /* 0094dbba  call 0x5014d3 */
    PUSH32(0x94dbbfu); sub_005014d3(c);
    /* 0094dbbf  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0094dbc1  je 0x94dc01 */
    if(CC_E) goto L_0094dc01;
    goto L_0094dbc3;
L_0094dbc3:; /* --- block --- */
    /* 0094dbc3  fld dword ptr [esp + 0x10] */
    FPUSH((double)MRF32(c->esp+0x10u));
    /* 0094dbc7  fstp dword ptr [ebp + 0x1c] */
    MRF32(c->ebp+0x1cu) = (float)ST(0);
    FPOP();
    /* 0094dbca  jmp 0x94dc01 */
    goto L_0094dc01;
L_0094dbcc:; /* --- block --- */
    /* 0094dbcc  xor esi, esi */
    { uint32_t _r=(c->esi) ^ (c->esi); FLAGS_LOG_M(_r,32,0x00u); c->esi = (uint32_t)(_r); }
    /* 0094dbce  cmp esi, 3 */
    { uint32_t _a=c->esi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dbd1  je 0x94dbfb */
    if(CC_E) goto L_0094dbfb;
    goto L_0094dbd3;
L_0094dbce:; /* --- block --- */
    /* 0094dbce  cmp esi, 3 */
    { uint32_t _a=c->esi,_b=0x3u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dbd1  je 0x94dbfb */
    if(CC_E) goto L_0094dbfb;
    goto L_0094dbd3;
L_0094dbd3:; /* --- block --- */
    /* 0094dbd3  test esi, esi */
    { uint32_t _r=c->esi & c->esi; FLAGS_LOG_M(_r,32,0x08u); }
    /* 0094dbd5  je 0x94dbfb */
    if(CC_E) goto L_0094dbfb;
    goto L_0094dbd7;
L_0094dbd7:; /* --- block --- */
    /* 0094dbd7  cmp esi, 0x28 */
    { uint32_t _a=c->esi,_b=0x28u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dbda  je 0x94dbfb */
    if(CC_E) goto L_0094dbfb;
    goto L_0094dbdc;
L_0094dbdc:; /* --- block --- */
    /* 0094dbdc  cmp esi, 0xd */
    { uint32_t _a=c->esi,_b=0xdu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dbdf  je 0x94dbfb */
    if(CC_E) goto L_0094dbfb;
    goto L_0094dbe1;
L_0094dbe1:; /* --- block --- */
    /* 0094dbe1  cmp esi, 0x27 */
    { uint32_t _a=c->esi,_b=0x27u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0094dbe4  je 0x94dbfb */
    if(CC_E) goto L_0094dbfb;
    goto L_0094dbe6;
L_0094dbe6:; /* --- block --- */
    /* 0094dbe6  cmp esi, 9 */
    { uint32_t _a=c->esi,_b=0x9u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0094dbe9  je 0x94dbfb */
    if(CC_E) goto L_0094dbfb;
    goto L_0094dbeb;
L_0094dbeb:; /* --- block --- */
    /* 0094dbeb  fldz  */
    FPUSH(0.0);
    /* 0094dbed  push ecx */
    PUSH32(c->ecx);
    /* 0094dbee  mov ecx, dword ptr [esp + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esp+0x28u));
    /* 0094dbf2  fstp dword ptr [esp] */
    MRF32(c->esp) = (float)ST(0);
    FPOP();
    /* 0094dbf5  push esi */
    PUSH32(c->esi);
    /* 0094dbf6  call 0x65b65b */
    PUSH32(0x94dbfbu); sub_0065b65b(c);
    /* 0094dbfb  inc esi */
    { uint32_t _a=c->esi,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->esi = (uint32_t)(_r); }
    /* 0094dbfc  cmp esi, 0x40 */
    { uint32_t _a=c->esi,_b=0x40u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0094dbff  jb 0x94dbce */
    if(CC_B) goto L_0094dbce;
    goto L_0094dc01;
L_0094dbfb:; /* --- block --- */
    /* 0094dbfb  inc esi */
    { uint32_t _a=c->esi,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->esi = (uint32_t)(_r); }
    /* 0094dbfc  cmp esi, 0x40 */
    { uint32_t _a=c->esi,_b=0x40u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0094dbff  jb 0x94dbce */
    if(CC_B) goto L_0094dbce;
    goto L_0094dc01;
L_0094dc01:; /* --- block --- */
    /* 0094dc01  mov al, 1 */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((0x1u)&0xffu);
    /* 0094dc03  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0094dc04  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0094dc05  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 0094dc06  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0094dc07  add esp, 0x10 */
    { uint32_t _a=c->esp,_b=0x10u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0094dc0a  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_0094dc03:; /* --- block --- */
    /* 0094dc03  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0094dc04  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0094dc05  pop ebp */
    { uint32_t _t; POP32(_t); c->ebp = (uint32_t)(_t); }
    /* 0094dc06  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0094dc07  add esp, 0x10 */
    { uint32_t _a=c->esp,_b=0x10u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0094dc0a  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_00949b5c  (13 insns, 6 blocks) ===== */
void sub_00949b5c(CPU *restrict c) {
    goto L_00949b5c;
L_00949b5c:; /* --- block --- */
    /* 00949b5c  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x00u); c->eax = (uint32_t)(_r); }
    /* 00949b5e  cmp byte ptr [ecx + 0x48], al */
    { uint32_t _a=MR8(c->ecx+0x48u),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 00949b61  jne 0x949b72 */
    if(CC_NE) goto L_00949b72;
    goto L_00949b63;
L_00949b63:; /* --- block --- */
    /* 00949b63  cmp byte ptr [ecx + 0x49], al */
    { uint32_t _a=MR8(c->ecx+0x49u),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 00949b66  jne 0x949b72 */
    if(CC_NE) goto L_00949b72;
    goto L_00949b68;
L_00949b68:; /* --- block --- */
    /* 00949b68  cmp byte ptr [ecx + 0x4a], al */
    { uint32_t _a=MR8(c->ecx+0x4au),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 00949b6b  jne 0x949b72 */
    if(CC_NE) goto L_00949b72;
    goto L_00949b6d;
L_00949b6d:; /* --- block --- */
    /* 00949b6d  cmp byte ptr [ecx + 0x4b], al */
    { uint32_t _a=MR8(c->ecx+0x4bu),_b=(uint8_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 00949b70  je 0x949b75 */
    if(CC_E) goto L_00949b75;
    goto L_00949b72;
L_00949b72:; /* --- block --- */
    /* 00949b72  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x01u); c->eax = (uint32_t)(_r); }
    /* 00949b74  inc eax */
    { uint32_t _a=c->eax,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 00949b75  ret  */
    POP32(c->eip); return;
L_00949b75:; /* --- block --- */
    /* 00949b75  ret  */
    POP32(c->eip); return;
}
/* ===== sub_009d14bd  (39 insns, 3 blocks) ===== */
void sub_009d14bd(CPU *restrict c) {
    goto L_009d14bd;
L_009d14bd:; /* --- block --- */
    /* 009d14bd  push 4 */
    PUSH32(0x4u);
    /* 009d14bf  mov eax, 0xc8e3c3 */
    c->eax = (uint32_t)(0xc8e3c3u);
    /* 009d14c4  call 0x8adf27 */
    PUSH32(0x9d14c9u); sub_008adf27(c);
    /* 009d14c9  xor edx, edx */
    { uint32_t _r=(c->edx) ^ (c->edx); FLAGS_LOG_M(_r,32,0x00u); c->edx = (uint32_t)(_r); }
    /* 009d14cb  lea eax, [ecx + 0x81] */
    c->eax = (uint32_t)((c->ecx+0x81u));
    /* 009d14d1  mov dword ptr [ebp - 4], edx */
    MR32(c->ebp+0xfffffffcu) = (c->edx);
    /* 009d14d4  cmp byte ptr [eax], dl */
    { uint32_t _a=MR8(c->eax),_b=(uint8_t)c->edx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 009d14d6  jne 0x9d14e7 */
    if(CC_NE) goto L_009d14e7;
    goto L_009d14d8;
L_009d14d8:; /* --- block --- */
    /* 009d14d8  mov ecx, dword ptr [ecx + 0x108] */
    c->ecx = (uint32_t)(MR32(c->ecx+0x108u));
    /* 009d14de  mov byte ptr [eax], 1 */
    MR8(c->eax) = (0x1u);
    /* 009d14e1  mov byte ptr [ecx + 0x574], dl */
    MR8(c->ecx+0x574u) = ((uint8_t)c->edx);
    /* 009d14e7  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 009d14ea  lea eax, [ebp + 8] */
    c->eax = (uint32_t)((c->ebp+0x8u));
    /* 009d14ed  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 009d14ef  mov dword ptr [ebp - 0x10], esp */
    MR32(c->ebp+0xfffffff0u) = (c->esp);
    /* 009d14f2  push eax */
    PUSH32(c->eax);
    /* 009d14f3  call dword ptr [0x12b9608] */
    { uint32_t _ct = MR32(0x12b9608u); PUSH32(0x9d14f9u); DISPATCH_CALL(c, _ct); }
    /* 009d14f9  mov ecx, dword ptr [0x115cdb4] */
    c->ecx = (uint32_t)(MR32(0x115cdb4u));
    /* 009d14ff  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 009d1501  call dword ptr [eax + 0x70] */
    { uint32_t _ct = MR32(c->eax+0x70u); PUSH32(0x9d1504u); DISPATCH_CALL(c, _ct); }
    /* 009d1504  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 009d1508  lea ecx, [ebp + 8] */
    c->ecx = (uint32_t)((c->ebp+0x8u));
    /* 009d150b  call dword ptr [0x12b9544] */
    { uint32_t _ct = MR32(0x12b9544u); PUSH32(0x9d1511u); DISPATCH_CALL(c, _ct); }
    /* 009d1511  call 0x8adfff */
    PUSH32(0x9d1516u); sub_008adfff(c);
    /* 009d1516  ret 0x1c */
    POP32(c->eip); c->esp += 28u; return;
L_009d14e7:; /* --- block --- */
    /* 009d14e7  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 009d14ea  lea eax, [ebp + 8] */
    c->eax = (uint32_t)((c->ebp+0x8u));
    /* 009d14ed  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 009d14ef  mov dword ptr [ebp - 0x10], esp */
    MR32(c->ebp+0xfffffff0u) = (c->esp);
    /* 009d14f2  push eax */
    PUSH32(c->eax);
    /* 009d14f3  call dword ptr [0x12b9608] */
    { uint32_t _ct = MR32(0x12b9608u); PUSH32(0x9d14f9u); DISPATCH_CALL(c, _ct); }
    /* 009d14f9  mov ecx, dword ptr [0x115cdb4] */
    c->ecx = (uint32_t)(MR32(0x115cdb4u));
    /* 009d14ff  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 009d1501  call dword ptr [eax + 0x70] */
    { uint32_t _ct = MR32(c->eax+0x70u); PUSH32(0x9d1504u); DISPATCH_CALL(c, _ct); }
    /* 009d1504  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 009d1508  lea ecx, [ebp + 8] */
    c->ecx = (uint32_t)((c->ebp+0x8u));
    /* 009d150b  call dword ptr [0x12b9544] */
    { uint32_t _ct = MR32(0x12b9544u); PUSH32(0x9d1511u); DISPATCH_CALL(c, _ct); }
    /* 009d1511  call 0x8adfff */
    PUSH32(0x9d1516u); sub_008adfff(c);
    /* 009d1516  ret 0x1c */
    POP32(c->eip); c->esp += 28u; return;
}
/* ===== sub_008e6f4d  (7 insns, 1 blocks) ===== */
void sub_008e6f4d(CPU *restrict c) {
    goto L_008e6f4d;
L_008e6f4d:; /* --- block --- */
    /* 008e6f4d  mov eax, dword ptr [esp + 4] */
    c->eax = (uint32_t)(MR32(c->esp+0x4u));
    /* 008e6f51  push dword ptr [esp + 0xc] */
    PUSH32(MR32(c->esp+0xcu));
    /* 008e6f55  mov ecx, dword ptr [eax + 0xc] */
    c->ecx = (uint32_t)(MR32(c->eax+0xcu));
    /* 008e6f58  push dword ptr [esp + 0xc] */
    PUSH32(MR32(c->esp+0xcu));
    /* 008e6f5c  add ecx, dword ptr [eax + 4] */
    { uint32_t _a=c->ecx,_b=MR32(c->eax+0x4u),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 008e6f5f  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x8e6f62u); DISPATCH_CALL(c, _ct); }
    /* 008e6f62  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008e6efc  (7 insns, 1 blocks) ===== */
void sub_008e6efc(CPU *restrict c) {
    goto L_008e6efc;
L_008e6efc:; /* --- block --- */
    /* 008e6efc  mov eax, dword ptr [esp + 4] */
    c->eax = (uint32_t)(MR32(c->esp+0x4u));
    /* 008e6f00  push dword ptr [esp + 0xc] */
    PUSH32(MR32(c->esp+0xcu));
    /* 008e6f04  mov ecx, dword ptr [eax + 0xc] */
    c->ecx = (uint32_t)(MR32(c->eax+0xcu));
    /* 008e6f07  push dword ptr [esp + 0xc] */
    PUSH32(MR32(c->esp+0xcu));
    /* 008e6f0b  add ecx, dword ptr [eax + 4] */
    { uint32_t _a=c->ecx,_b=MR32(c->eax+0x4u),_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 008e6f0e  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x8e6f11u); DISPATCH_CALL(c, _ct); }
    /* 008e6f11  ret  */
    POP32(c->eip); return;
}