#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
void dispatch_indirect(CPU*,uint32_t);
void dispatch_tail(CPU*);
void cpuid_shim(CPU*);
uint64_t rdtsc_shim(void);

void sub_0040b342(CPU *c);
void sub_0040c059(CPU *c);
void sub_00413a7b(CPU *c);
void sub_004163aa(CPU *c);
void sub_00416a18(CPU *c);
void sub_00416a52(CPU *c);
void sub_0044de04(CPU *c);
void sub_0044de9b(CPU *c);
void sub_0046659c(CPU *c);
void sub_004665a2(CPU *c);
void sub_004665af(CPU *c);
void sub_004850c7(CPU *c);
void sub_0048b7b3(CPU *c);
void sub_0048b7b6(CPU *c);
void sub_0048c6a9(CPU *c);
void sub_0048ca38(CPU *c);
void sub_0048cb07(CPU *c);
void sub_0085945a(CPU *c);
void sub_008adf18(CPU *c);
void sub_008adf27(CPU *c);

/* ===== sub_0040c059  (4393 insns, 274 blocks) ===== */
void sub_0040c059(CPU *restrict c) {
    /* PROBE t_99a31d03 (C059DBG=1): este corpo e' usado ou o interpretador roda
     * a funcao?  (o `jmp *[eax*4+0x40f69b]` de 0x40d2c7 e' a tabela de handlers
     * de comando do console; se o interpretador rodar a funcao, o salto sai como
     * DISPATCH_TAIL e o alvo 0x40d2ce aparece como [missing]). */
    { static int on = -1, n = 0;
      if (on < 0) on = getenv("C059DBG") ? 1 : 0;
      if (on && n++ < 4) fprintf(stderr, "[c059] lift body entered: ecx=0x%08x eax=0x%08x esp=0x%08x ret=0x%08x\n",
                                 c->ecx, c->eax, c->esp, (mem_is_committed(c->esp)?MR32(c->esp):0)); }
    goto L_0040c059;
L_0040c059:; /* --- block --- */
    /* 0040c059  sub esp, 0x70 */
    { uint32_t _a=c->esp,_b=0x70u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x04u); c->esp = (uint32_t)(_r); }
    /* 0040c05c  lea ebp, [esp - 4] */
    c->ebp = (uint32_t)((c->esp+0xfffffffcu));
    /* 0040c060  mov eax, dword ptr [0x1135bd0] */
    c->eax = (uint32_t)(MR32(0x1135bd0u));
    /* 0040c065  xor eax, ebp */
    { uint32_t _r=(c->eax) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 0040c067  mov dword ptr [ebp + 0x70], eax */
    MR32(c->ebp+0x70u) = (c->eax);
    /* 0040c06a  push 0xb0c */
    PUSH32(0xb0cu);
    /* 0040c06f  mov eax, 0xba25d1 */
    c->eax = (uint32_t)(0xba25d1u);
    /* 0040c074  call 0x8adf27 */
    PUSH32(0x40c079u); sub_008adf27(c);
    /* 0040c079  mov esi, dword ptr [ebp + 0x7c] */
    c->esi = (uint32_t)(MR32(c->ebp+0x7cu));
    /* 0040c07c  mov dword ptr [ebp - 0x50], ecx */
    MR32(c->ebp+0xffffffb0u) = (c->ecx);
    /* 0040c07f  lea ecx, [ebp + 0x1c] */
    c->ecx = (uint32_t)((c->ebp+0x1cu));
    /* 0040c082  call dword ptr [0x12b952c] */
    { uint32_t _ct = MR32(0x12b952cu); PUSH32(0x40c088u); DISPATCH_CALL(c, _ct); }
    /* 0040c088  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0040c08a  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x01u); c->edi = (uint32_t)(_r); }
    /* 0040c08c  inc ebx */
    { uint32_t _a=c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; c->ebx = (uint32_t)(_r); }
    /* 0040c08d  push 0xd26e08 */
    PUSH32(0xd26e08u);
    /* 0040c092  lea ecx, [ebp + 0x38] */
    c->ecx = (uint32_t)((c->ebp+0x38u));
    /* 0040c095  mov dword ptr [ebp - 4], edi */
    MR32(c->ebp+0xfffffffcu) = (c->edi);
    /* 0040c098  mov byte ptr [ebp - 0xd], bl */
    MR8(c->ebp+0xfffffff3u) = ((uint8_t)c->ebx);
    /* 0040c09b  mov byte ptr [ebp - 0xf], 0 */
    MR8(c->ebp+0xfffffff1u) = (0x0u);
    /* 0040c09f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c0a5u); DISPATCH_CALL(c, _ct); }
    /* 0040c0a5  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 0040c0a8  mov byte ptr [ebp - 4], bl */
    MR8(c->ebp+0xfffffffcu) = ((uint8_t)c->ebx);
    /* 0040c0ab  mov byte ptr [ebp - 0x11], 0 */
    MR8(c->ebp+0xffffffefu) = (0x0u);
    /* 0040c0af  call dword ptr [0x12b952c] */
    { uint32_t _ct = MR32(0x12b952cu); PUSH32(0x40c0b5u); DISPATCH_CALL(c, _ct); }
    /* 0040c0b5  push esi */
    PUSH32(c->esi);
    /* 0040c0b6  lea ecx, [ebp + 0x54] */
    c->ecx = (uint32_t)((c->ebp+0x54u));
    /* 0040c0b9  mov byte ptr [ebp - 4], 2 */
    MR8(c->ebp+0xfffffffcu) = (0x2u);
    /* 0040c0bd  mov dword ptr [ebp - 0xe8], 3 */
    MR32(c->ebp+0xffffff18u) = (0x3u);
    /* 0040c0c7  mov dword ptr [ebp - 0xec], ebx */
    MR32(c->ebp+0xffffff14u) = (c->ebx);
    /* 0040c0cd  mov dword ptr [ebp - 0xc4], 0x50 */
    MR32(c->ebp+0xffffff3cu) = (0x50u);
    /* 0040c0d7  mov byte ptr [ebp - 0x10], bl */
    MR8(c->ebp+0xfffffff0u) = ((uint8_t)c->ebx);
    /* 0040c0da  call dword ptr [0x12b9540] */
    { uint32_t _ct = MR32(0x12b9540u); PUSH32(0x40c0e0u); DISPATCH_CALL(c, _ct); }
    /* 0040c0e0  mov ecx, dword ptr [ebp - 0x50] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffb0u));
    /* 0040c0e3  push esi */
    PUSH32(c->esi);
    /* 0040c0e4  add ecx, 0x68 */
    { uint32_t _a=c->ecx,_b=0x68u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0040c0e7  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040c0eb  call dword ptr [0x12b9520] */
    { uint32_t _ct = MR32(0x12b9520u); PUSH32(0x40c0f1u); DISPATCH_CALL(c, _ct); }
    /* 0040c0f1  cmp dword ptr [ebp + 0x68], edi */
    { uint32_t _a=MR32(c->ebp+0x68u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040c0f4  je 0x40ede9 */
    if(CC_E) goto L_0040ede9;
    goto L_0040c0fa;
L_0040c0fa:; /* --- block --- */
    /* 0040c0fa  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c100  call 0x416a52 */
    PUSH32(0x40c105u); sub_00416a52(c);
    /* 0040c105  push 0xd26e8c */
    PUSH32(0xd26e8cu);
    /* 0040c10a  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c10d  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c111  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c117u); DISPATCH_CALL(c, _ct); }
    /* 0040c117  push 0xd26ea0 */
    PUSH32(0xd26ea0u);
    /* 0040c11c  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c11f  mov byte ptr [ebp - 4], 8 */
    MR8(c->ebp+0xfffffffcu) = (0x8u);
    /* 0040c123  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c129u); DISPATCH_CALL(c, _ct); }
    /* 0040c129  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c12c  push eax */
    PUSH32(c->eax);
    /* 0040c12d  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c130  push eax */
    PUSH32(c->eax);
    /* 0040c131  push 0x34 */
    PUSH32(0x34u);
    /* 0040c133  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c139  mov byte ptr [ebp - 4], 9 */
    MR8(c->ebp+0xfffffffcu) = (0x9u);
    /* 0040c13d  call 0x48ca38 */
    PUSH32(0x40c142u); sub_0048ca38(c);
    /* 0040c142  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c145  mov byte ptr [ebp - 4], 8 */
    MR8(c->ebp+0xfffffffcu) = (0x8u);
    /* 0040c149  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c14fu); DISPATCH_CALL(c, _ct); }
    /* 0040c14f  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c152  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c156  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c15cu); DISPATCH_CALL(c, _ct); }
    /* 0040c15c  push 0xd26ea8 */
    PUSH32(0xd26ea8u);
    /* 0040c161  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c164  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c16au); DISPATCH_CALL(c, _ct); }
    /* 0040c16a  push 0xd26eb8 */
    PUSH32(0xd26eb8u);
    /* 0040c16f  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c172  mov byte ptr [ebp - 4], 0xa */
    MR8(c->ebp+0xfffffffcu) = (0xau);
    /* 0040c176  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c17cu); DISPATCH_CALL(c, _ct); }
    /* 0040c17c  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c17f  push eax */
    PUSH32(c->eax);
    /* 0040c180  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c183  push eax */
    PUSH32(c->eax);
    /* 0040c184  push 0x35 */
    PUSH32(0x35u);
    /* 0040c186  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c18c  mov byte ptr [ebp - 4], 0xb */
    MR8(c->ebp+0xfffffffcu) = (0xbu);
    /* 0040c190  call 0x48ca38 */
    PUSH32(0x40c195u); sub_0048ca38(c);
    /* 0040c195  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c198  mov byte ptr [ebp - 4], 0xa */
    MR8(c->ebp+0xfffffffcu) = (0xau);
    /* 0040c19c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c1a2u); DISPATCH_CALL(c, _ct); }
    /* 0040c1a2  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c1a5  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c1a9  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c1afu); DISPATCH_CALL(c, _ct); }
    /* 0040c1af  push 0xd26ebc */
    PUSH32(0xd26ebcu);
    /* 0040c1b4  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c1b7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c1bdu); DISPATCH_CALL(c, _ct); }
    /* 0040c1bd  push 0xd26edc */
    PUSH32(0xd26edcu);
    /* 0040c1c2  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c1c5  mov byte ptr [ebp - 4], 0xc */
    MR8(c->ebp+0xfffffffcu) = (0xcu);
    /* 0040c1c9  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c1cfu); DISPATCH_CALL(c, _ct); }
    /* 0040c1cf  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c1d2  push eax */
    PUSH32(c->eax);
    /* 0040c1d3  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c1d6  push eax */
    PUSH32(c->eax);
    /* 0040c1d7  push edi */
    PUSH32(c->edi);
    /* 0040c1d8  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c1de  mov byte ptr [ebp - 4], 0xd */
    MR8(c->ebp+0xfffffffcu) = (0xdu);
    /* 0040c1e2  call 0x48ca38 */
    PUSH32(0x40c1e7u); sub_0048ca38(c);
    /* 0040c1e7  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c1ea  mov byte ptr [ebp - 4], 0xc */
    MR8(c->ebp+0xfffffffcu) = (0xcu);
    /* 0040c1ee  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c1f4u); DISPATCH_CALL(c, _ct); }
    /* 0040c1f4  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c1f7  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c1fb  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c201u); DISPATCH_CALL(c, _ct); }
    /* 0040c201  push 0xd26ee8 */
    PUSH32(0xd26ee8u);
    /* 0040c206  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c209  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c20fu); DISPATCH_CALL(c, _ct); }
    /* 0040c20f  push 0xd26f10 */
    PUSH32(0xd26f10u);
    /* 0040c214  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c217  mov byte ptr [ebp - 4], 0xe */
    MR8(c->ebp+0xfffffffcu) = (0xeu);
    /* 0040c21b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c221u); DISPATCH_CALL(c, _ct); }
    /* 0040c221  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c224  push eax */
    PUSH32(c->eax);
    /* 0040c225  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c228  push eax */
    PUSH32(c->eax);
    /* 0040c229  push ebx */
    PUSH32(c->ebx);
    /* 0040c22a  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c230  mov byte ptr [ebp - 4], 0xf */
    MR8(c->ebp+0xfffffffcu) = (0xfu);
    /* 0040c234  call 0x48ca38 */
    PUSH32(0x40c239u); sub_0048ca38(c);
    /* 0040c239  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c23c  mov byte ptr [ebp - 4], 0xe */
    MR8(c->ebp+0xfffffffcu) = (0xeu);
    /* 0040c240  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c246u); DISPATCH_CALL(c, _ct); }
    /* 0040c246  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c249  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c24d  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c253u); DISPATCH_CALL(c, _ct); }
    /* 0040c253  push 0xd26f18 */
    PUSH32(0xd26f18u);
    /* 0040c258  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c25b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c261u); DISPATCH_CALL(c, _ct); }
    /* 0040c261  push 0xd26f48 */
    PUSH32(0xd26f48u);
    /* 0040c266  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c269  mov byte ptr [ebp - 4], 0x10 */
    MR8(c->ebp+0xfffffffcu) = (0x10u);
    /* 0040c26d  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c273u); DISPATCH_CALL(c, _ct); }
    /* 0040c273  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c276  push eax */
    PUSH32(c->eax);
    /* 0040c277  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c27a  push eax */
    PUSH32(c->eax);
    /* 0040c27b  push 6 */
    PUSH32(0x6u);
    /* 0040c27d  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c283  mov byte ptr [ebp - 4], 0x11 */
    MR8(c->ebp+0xfffffffcu) = (0x11u);
    /* 0040c287  call 0x48ca38 */
    PUSH32(0x40c28cu); sub_0048ca38(c);
    /* 0040c28c  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c28f  mov byte ptr [ebp - 4], 0x10 */
    MR8(c->ebp+0xfffffffcu) = (0x10u);
    /* 0040c293  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c299u); DISPATCH_CALL(c, _ct); }
    /* 0040c299  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c29c  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c2a0  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c2a6u); DISPATCH_CALL(c, _ct); }
    /* 0040c2a6  push 0xd26f50 */
    PUSH32(0xd26f50u);
    /* 0040c2ab  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c2ae  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c2b4u); DISPATCH_CALL(c, _ct); }
    /* 0040c2b4  push 0xd26f80 */
    PUSH32(0xd26f80u);
    /* 0040c2b9  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c2bc  mov byte ptr [ebp - 4], 0x12 */
    MR8(c->ebp+0xfffffffcu) = (0x12u);
    /* 0040c2c0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c2c6u); DISPATCH_CALL(c, _ct); }
    /* 0040c2c6  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c2c9  push eax */
    PUSH32(c->eax);
    /* 0040c2ca  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c2cd  push eax */
    PUSH32(c->eax);
    /* 0040c2ce  push 7 */
    PUSH32(0x7u);
    /* 0040c2d0  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c2d6  mov byte ptr [ebp - 4], 0x13 */
    MR8(c->ebp+0xfffffffcu) = (0x13u);
    /* 0040c2da  call 0x48ca38 */
    PUSH32(0x40c2dfu); sub_0048ca38(c);
    /* 0040c2df  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c2e2  mov byte ptr [ebp - 4], 0x12 */
    MR8(c->ebp+0xfffffffcu) = (0x12u);
    /* 0040c2e6  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c2ecu); DISPATCH_CALL(c, _ct); }
    /* 0040c2ec  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c2ef  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c2f3  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c2f9u); DISPATCH_CALL(c, _ct); }
    /* 0040c2f9  push 0xd26f88 */
    PUSH32(0xd26f88u);
    /* 0040c2fe  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c301  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c307u); DISPATCH_CALL(c, _ct); }
    /* 0040c307  push 0xd26fec */
    PUSH32(0xd26fecu);
    /* 0040c30c  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c30f  mov byte ptr [ebp - 4], 0x14 */
    MR8(c->ebp+0xfffffffcu) = (0x14u);
    /* 0040c313  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c319u); DISPATCH_CALL(c, _ct); }
    /* 0040c319  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c31c  push eax */
    PUSH32(c->eax);
    /* 0040c31d  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c320  push eax */
    PUSH32(c->eax);
    /* 0040c321  push 0x3d */
    PUSH32(0x3du);
    /* 0040c323  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c329  mov byte ptr [ebp - 4], 0x15 */
    MR8(c->ebp+0xfffffffcu) = (0x15u);
    /* 0040c32d  call 0x48ca38 */
    PUSH32(0x40c332u); sub_0048ca38(c);
    /* 0040c332  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c335  mov byte ptr [ebp - 4], 0x14 */
    MR8(c->ebp+0xfffffffcu) = (0x14u);
    /* 0040c339  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c33fu); DISPATCH_CALL(c, _ct); }
    /* 0040c33f  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c342  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c346  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c34cu); DISPATCH_CALL(c, _ct); }
    /* 0040c34c  push 0xd26ff4 */
    PUSH32(0xd26ff4u);
    /* 0040c351  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c354  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c35au); DISPATCH_CALL(c, _ct); }
    /* 0040c35a  push 0xd2701c */
    PUSH32(0xd2701cu);
    /* 0040c35f  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c362  mov byte ptr [ebp - 4], 0x16 */
    MR8(c->ebp+0xfffffffcu) = (0x16u);
    /* 0040c366  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c36cu); DISPATCH_CALL(c, _ct); }
    /* 0040c36c  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c36f  push eax */
    PUSH32(c->eax);
    /* 0040c370  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c373  push eax */
    PUSH32(c->eax);
    /* 0040c374  push 2 */
    PUSH32(0x2u);
    /* 0040c376  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c37c  mov byte ptr [ebp - 4], 0x17 */
    MR8(c->ebp+0xfffffffcu) = (0x17u);
    /* 0040c380  call 0x48ca38 */
    PUSH32(0x40c385u); sub_0048ca38(c);
    /* 0040c385  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c388  mov byte ptr [ebp - 4], 0x16 */
    MR8(c->ebp+0xfffffffcu) = (0x16u);
    /* 0040c38c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c392u); DISPATCH_CALL(c, _ct); }
    /* 0040c392  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c395  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c399  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c39fu); DISPATCH_CALL(c, _ct); }
    /* 0040c39f  push 0xd27028 */
    PUSH32(0xd27028u);
    /* 0040c3a4  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c3a7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c3adu); DISPATCH_CALL(c, _ct); }
    /* 0040c3ad  push 0xd27050 */
    PUSH32(0xd27050u);
    /* 0040c3b2  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c3b5  mov byte ptr [ebp - 4], 0x18 */
    MR8(c->ebp+0xfffffffcu) = (0x18u);
    /* 0040c3b9  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c3bfu); DISPATCH_CALL(c, _ct); }
    /* 0040c3bf  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c3c2  push eax */
    PUSH32(c->eax);
    /* 0040c3c3  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c3c6  push eax */
    PUSH32(c->eax);
    /* 0040c3c7  push 0x3c */
    PUSH32(0x3cu);
    /* 0040c3c9  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c3cf  mov byte ptr [ebp - 4], 0x19 */
    MR8(c->ebp+0xfffffffcu) = (0x19u);
    /* 0040c3d3  call 0x48ca38 */
    PUSH32(0x40c3d8u); sub_0048ca38(c);
    /* 0040c3d8  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c3db  mov byte ptr [ebp - 4], 0x18 */
    MR8(c->ebp+0xfffffffcu) = (0x18u);
    /* 0040c3df  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c3e5u); DISPATCH_CALL(c, _ct); }
    /* 0040c3e5  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c3e8  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c3ec  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c3f2u); DISPATCH_CALL(c, _ct); }
    /* 0040c3f2  push 0xd27058 */
    PUSH32(0xd27058u);
    /* 0040c3f7  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c3fa  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c400u); DISPATCH_CALL(c, _ct); }
    /* 0040c400  push 0xd27088 */
    PUSH32(0xd27088u);
    /* 0040c405  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c408  mov byte ptr [ebp - 4], 0x1a */
    MR8(c->ebp+0xfffffffcu) = (0x1au);
    /* 0040c40c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c412u); DISPATCH_CALL(c, _ct); }
    /* 0040c412  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c415  push eax */
    PUSH32(c->eax);
    /* 0040c416  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c419  push eax */
    PUSH32(c->eax);
    /* 0040c41a  push 5 */
    PUSH32(0x5u);
    /* 0040c41c  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c422  mov byte ptr [ebp - 4], 0x1b */
    MR8(c->ebp+0xfffffffcu) = (0x1bu);
    /* 0040c426  call 0x48ca38 */
    PUSH32(0x40c42bu); sub_0048ca38(c);
    /* 0040c42b  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c42e  mov byte ptr [ebp - 4], 0x1a */
    MR8(c->ebp+0xfffffffcu) = (0x1au);
    /* 0040c432  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c438u); DISPATCH_CALL(c, _ct); }
    /* 0040c438  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c43b  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c43f  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c445u); DISPATCH_CALL(c, _ct); }
    /* 0040c445  push 0xd27094 */
    PUSH32(0xd27094u);
    /* 0040c44a  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c44d  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c453u); DISPATCH_CALL(c, _ct); }
    /* 0040c453  push 0xd270c0 */
    PUSH32(0xd270c0u);
    /* 0040c458  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c45b  mov byte ptr [ebp - 4], 0x1c */
    MR8(c->ebp+0xfffffffcu) = (0x1cu);
    /* 0040c45f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c465u); DISPATCH_CALL(c, _ct); }
    /* 0040c465  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c468  push eax */
    PUSH32(c->eax);
    /* 0040c469  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c46c  push eax */
    PUSH32(c->eax);
    /* 0040c46d  push 0x2c */
    PUSH32(0x2cu);
    /* 0040c46f  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c475  mov byte ptr [ebp - 4], 0x1d */
    MR8(c->ebp+0xfffffffcu) = (0x1du);
    /* 0040c479  call 0x48ca38 */
    PUSH32(0x40c47eu); sub_0048ca38(c);
    /* 0040c47e  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c481  mov byte ptr [ebp - 4], 0x1c */
    MR8(c->ebp+0xfffffffcu) = (0x1cu);
    /* 0040c485  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c48bu); DISPATCH_CALL(c, _ct); }
    /* 0040c48b  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c48e  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c492  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c498u); DISPATCH_CALL(c, _ct); }
    /* 0040c498  push 0xd26163 */
    PUSH32(0xd26163u);
    /* 0040c49d  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c4a0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c4a6u); DISPATCH_CALL(c, _ct); }
    /* 0040c4a6  push 0xd270c8 */
    PUSH32(0xd270c8u);
    /* 0040c4ab  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c4ae  mov byte ptr [ebp - 4], 0x1e */
    MR8(c->ebp+0xfffffffcu) = (0x1eu);
    /* 0040c4b2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c4b8u); DISPATCH_CALL(c, _ct); }
    /* 0040c4b8  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c4bb  push eax */
    PUSH32(c->eax);
    /* 0040c4bc  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c4bf  push eax */
    PUSH32(c->eax);
    /* 0040c4c0  push 0xb */
    PUSH32(0xbu);
    /* 0040c4c2  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c4c8  mov byte ptr [ebp - 4], 0x1f */
    MR8(c->ebp+0xfffffffcu) = (0x1fu);
    /* 0040c4cc  call 0x48ca38 */
    PUSH32(0x40c4d1u); sub_0048ca38(c);
    /* 0040c4d1  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c4d4  mov byte ptr [ebp - 4], 0x1e */
    MR8(c->ebp+0xfffffffcu) = (0x1eu);
    /* 0040c4d8  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c4deu); DISPATCH_CALL(c, _ct); }
    /* 0040c4de  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c4e1  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c4e5  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c4ebu); DISPATCH_CALL(c, _ct); }
    /* 0040c4eb  push 0xd270cc */
    PUSH32(0xd270ccu);
    /* 0040c4f0  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c4f3  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c4f9u); DISPATCH_CALL(c, _ct); }
    /* 0040c4f9  push 0xd270e8 */
    PUSH32(0xd270e8u);
    /* 0040c4fe  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c501  mov byte ptr [ebp - 4], 0x20 */
    MR8(c->ebp+0xfffffffcu) = (0x20u);
    /* 0040c505  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c50bu); DISPATCH_CALL(c, _ct); }
    /* 0040c50b  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c50e  push eax */
    PUSH32(c->eax);
    /* 0040c50f  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c512  push eax */
    PUSH32(c->eax);
    /* 0040c513  push 0x13 */
    PUSH32(0x13u);
    /* 0040c515  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c51b  mov byte ptr [ebp - 4], 0x21 */
    MR8(c->ebp+0xfffffffcu) = (0x21u);
    /* 0040c51f  call 0x48ca38 */
    PUSH32(0x40c524u); sub_0048ca38(c);
    /* 0040c524  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c527  mov byte ptr [ebp - 4], 0x20 */
    MR8(c->ebp+0xfffffffcu) = (0x20u);
    /* 0040c52b  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c531u); DISPATCH_CALL(c, _ct); }
    /* 0040c531  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c534  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c538  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c53eu); DISPATCH_CALL(c, _ct); }
    /* 0040c53e  push 0xd270f0 */
    PUSH32(0xd270f0u);
    /* 0040c543  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c546  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c54cu); DISPATCH_CALL(c, _ct); }
    /* 0040c54c  push 0xd27128 */
    PUSH32(0xd27128u);
    /* 0040c551  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c554  mov byte ptr [ebp - 4], 0x22 */
    MR8(c->ebp+0xfffffffcu) = (0x22u);
    /* 0040c558  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c55eu); DISPATCH_CALL(c, _ct); }
    /* 0040c55e  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c561  push eax */
    PUSH32(c->eax);
    /* 0040c562  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c565  push eax */
    PUSH32(c->eax);
    /* 0040c566  push 0x38 */
    PUSH32(0x38u);
    /* 0040c568  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c56e  mov byte ptr [ebp - 4], 0x23 */
    MR8(c->ebp+0xfffffffcu) = (0x23u);
    /* 0040c572  call 0x48ca38 */
    PUSH32(0x40c577u); sub_0048ca38(c);
    /* 0040c577  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c57a  mov byte ptr [ebp - 4], 0x22 */
    MR8(c->ebp+0xfffffffcu) = (0x22u);
    /* 0040c57e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c584u); DISPATCH_CALL(c, _ct); }
    /* 0040c584  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c588  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c58b  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c591u); DISPATCH_CALL(c, _ct); }
    /* 0040c591  push 0xd27134 */
    PUSH32(0xd27134u);
    /* 0040c596  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c599  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c59fu); DISPATCH_CALL(c, _ct); }
    /* 0040c59f  push 0xd27160 */
    PUSH32(0xd27160u);
    /* 0040c5a4  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c5a7  mov byte ptr [ebp - 4], 0x24 */
    MR8(c->ebp+0xfffffffcu) = (0x24u);
    /* 0040c5ab  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c5b1u); DISPATCH_CALL(c, _ct); }
    /* 0040c5b1  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c5b4  push eax */
    PUSH32(c->eax);
    /* 0040c5b5  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c5b8  push eax */
    PUSH32(c->eax);
    /* 0040c5b9  push 0x36 */
    PUSH32(0x36u);
    /* 0040c5bb  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c5c1  mov byte ptr [ebp - 4], 0x25 */
    MR8(c->ebp+0xfffffffcu) = (0x25u);
    /* 0040c5c5  call 0x48ca38 */
    PUSH32(0x40c5cau); sub_0048ca38(c);
    /* 0040c5ca  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c5cd  mov byte ptr [ebp - 4], 0x24 */
    MR8(c->ebp+0xfffffffcu) = (0x24u);
    /* 0040c5d1  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c5d7u); DISPATCH_CALL(c, _ct); }
    /* 0040c5d7  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c5da  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c5de  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c5e4u); DISPATCH_CALL(c, _ct); }
    /* 0040c5e4  push 0xd27168 */
    PUSH32(0xd27168u);
    /* 0040c5e9  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c5ec  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c5f2u); DISPATCH_CALL(c, _ct); }
    /* 0040c5f2  push 0xd271a0 */
    PUSH32(0xd271a0u);
    /* 0040c5f7  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c5fa  mov byte ptr [ebp - 4], 0x26 */
    MR8(c->ebp+0xfffffffcu) = (0x26u);
    /* 0040c5fe  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c604u); DISPATCH_CALL(c, _ct); }
    /* 0040c604  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c607  push eax */
    PUSH32(c->eax);
    /* 0040c608  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c60b  push eax */
    PUSH32(c->eax);
    /* 0040c60c  push 0x4b */
    PUSH32(0x4bu);
    /* 0040c60e  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c614  mov byte ptr [ebp - 4], 0x27 */
    MR8(c->ebp+0xfffffffcu) = (0x27u);
    /* 0040c618  call 0x48ca38 */
    PUSH32(0x40c61du); sub_0048ca38(c);
    /* 0040c61d  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c620  mov byte ptr [ebp - 4], 0x26 */
    MR8(c->ebp+0xfffffffcu) = (0x26u);
    /* 0040c624  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c62au); DISPATCH_CALL(c, _ct); }
    /* 0040c62a  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c62d  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c631  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c637u); DISPATCH_CALL(c, _ct); }
    /* 0040c637  push 0xd271ac */
    PUSH32(0xd271acu);
    /* 0040c63c  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c63f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c645u); DISPATCH_CALL(c, _ct); }
    /* 0040c645  push 0xd271d0 */
    PUSH32(0xd271d0u);
    /* 0040c64a  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c64d  mov byte ptr [ebp - 4], 0x28 */
    MR8(c->ebp+0xfffffffcu) = (0x28u);
    /* 0040c651  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c657u); DISPATCH_CALL(c, _ct); }
    /* 0040c657  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c65a  push eax */
    PUSH32(c->eax);
    /* 0040c65b  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c65e  push eax */
    PUSH32(c->eax);
    /* 0040c65f  push 0x4c */
    PUSH32(0x4cu);
    /* 0040c661  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c667  mov byte ptr [ebp - 4], 0x29 */
    MR8(c->ebp+0xfffffffcu) = (0x29u);
    /* 0040c66b  call 0x48ca38 */
    PUSH32(0x40c670u); sub_0048ca38(c);
    /* 0040c670  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c673  mov byte ptr [ebp - 4], 0x28 */
    MR8(c->ebp+0xfffffffcu) = (0x28u);
    /* 0040c677  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c67du); DISPATCH_CALL(c, _ct); }
    /* 0040c67d  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c680  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c684  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c68au); DISPATCH_CALL(c, _ct); }
    /* 0040c68a  push 0xd271e4 */
    PUSH32(0xd271e4u);
    /* 0040c68f  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c692  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c698u); DISPATCH_CALL(c, _ct); }
    /* 0040c698  push 0xd27208 */
    PUSH32(0xd27208u);
    /* 0040c69d  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c6a0  mov byte ptr [ebp - 4], 0x2a */
    MR8(c->ebp+0xfffffffcu) = (0x2au);
    /* 0040c6a4  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c6aau); DISPATCH_CALL(c, _ct); }
    /* 0040c6aa  mov byte ptr [ebp - 4], 0x2b */
    MR8(c->ebp+0xfffffffcu) = (0x2bu);
    /* 0040c6ae  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c6b1  push eax */
    PUSH32(c->eax);
    /* 0040c6b2  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c6b5  push eax */
    PUSH32(c->eax);
    /* 0040c6b6  push 0x4d */
    PUSH32(0x4du);
    /* 0040c6b8  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c6be  call 0x48ca38 */
    PUSH32(0x40c6c3u); sub_0048ca38(c);
    /* 0040c6c3  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c6c6  mov byte ptr [ebp - 4], 0x2a */
    MR8(c->ebp+0xfffffffcu) = (0x2au);
    /* 0040c6ca  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c6d0u); DISPATCH_CALL(c, _ct); }
    /* 0040c6d0  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c6d3  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c6d7  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c6ddu); DISPATCH_CALL(c, _ct); }
    /* 0040c6dd  push 0xd2721c */
    PUSH32(0xd2721cu);
    /* 0040c6e2  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c6e5  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c6ebu); DISPATCH_CALL(c, _ct); }
    /* 0040c6eb  push 0xd27238 */
    PUSH32(0xd27238u);
    /* 0040c6f0  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c6f3  mov byte ptr [ebp - 4], 0x2c */
    MR8(c->ebp+0xfffffffcu) = (0x2cu);
    /* 0040c6f7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c6fdu); DISPATCH_CALL(c, _ct); }
    /* 0040c6fd  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c700  push eax */
    PUSH32(c->eax);
    /* 0040c701  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c704  push eax */
    PUSH32(c->eax);
    /* 0040c705  push 0x4e */
    PUSH32(0x4eu);
    /* 0040c707  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c70d  mov byte ptr [ebp - 4], 0x2d */
    MR8(c->ebp+0xfffffffcu) = (0x2du);
    /* 0040c711  call 0x48ca38 */
    PUSH32(0x40c716u); sub_0048ca38(c);
    /* 0040c716  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c719  mov byte ptr [ebp - 4], 0x2c */
    MR8(c->ebp+0xfffffffcu) = (0x2cu);
    /* 0040c71d  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c723u); DISPATCH_CALL(c, _ct); }
    /* 0040c723  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c726  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c72a  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c730u); DISPATCH_CALL(c, _ct); }
    /* 0040c730  push 0xd27240 */
    PUSH32(0xd27240u);
    /* 0040c735  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c738  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c73eu); DISPATCH_CALL(c, _ct); }
    /* 0040c73e  push 0xd27258 */
    PUSH32(0xd27258u);
    /* 0040c743  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c746  mov byte ptr [ebp - 4], 0x2e */
    MR8(c->ebp+0xfffffffcu) = (0x2eu);
    /* 0040c74a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c750u); DISPATCH_CALL(c, _ct); }
    /* 0040c750  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c753  push eax */
    PUSH32(c->eax);
    /* 0040c754  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c757  push eax */
    PUSH32(c->eax);
    /* 0040c758  push 0x4f */
    PUSH32(0x4fu);
    /* 0040c75a  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c760  mov byte ptr [ebp - 4], 0x2f */
    MR8(c->ebp+0xfffffffcu) = (0x2fu);
    /* 0040c764  call 0x48ca38 */
    PUSH32(0x40c769u); sub_0048ca38(c);
    /* 0040c769  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c76c  mov byte ptr [ebp - 4], 0x2e */
    MR8(c->ebp+0xfffffffcu) = (0x2eu);
    /* 0040c770  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c776u); DISPATCH_CALL(c, _ct); }
    /* 0040c776  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c779  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c77d  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c783u); DISPATCH_CALL(c, _ct); }
    /* 0040c783  push 0xd2725c */
    PUSH32(0xd2725cu);
    /* 0040c788  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c78b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c791u); DISPATCH_CALL(c, _ct); }
    /* 0040c791  push 0xd2727c */
    PUSH32(0xd2727cu);
    /* 0040c796  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c799  mov byte ptr [ebp - 4], 0x30 */
    MR8(c->ebp+0xfffffffcu) = (0x30u);
    /* 0040c79d  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c7a3u); DISPATCH_CALL(c, _ct); }
    /* 0040c7a3  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c7a6  push eax */
    PUSH32(c->eax);
    /* 0040c7a7  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c7aa  push eax */
    PUSH32(c->eax);
    /* 0040c7ab  push 0x12 */
    PUSH32(0x12u);
    /* 0040c7ad  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c7b3  mov byte ptr [ebp - 4], 0x31 */
    MR8(c->ebp+0xfffffffcu) = (0x31u);
    /* 0040c7b7  call 0x48ca38 */
    PUSH32(0x40c7bcu); sub_0048ca38(c);
    /* 0040c7bc  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c7bf  mov byte ptr [ebp - 4], 0x30 */
    MR8(c->ebp+0xfffffffcu) = (0x30u);
    /* 0040c7c3  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c7c9u); DISPATCH_CALL(c, _ct); }
    /* 0040c7c9  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c7cd  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c7d0  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c7d6u); DISPATCH_CALL(c, _ct); }
    /* 0040c7d6  push 0xd27288 */
    PUSH32(0xd27288u);
    /* 0040c7db  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c7de  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c7e4u); DISPATCH_CALL(c, _ct); }
    /* 0040c7e4  push 0xd272a4 */
    PUSH32(0xd272a4u);
    /* 0040c7e9  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c7ec  mov byte ptr [ebp - 4], 0x32 */
    MR8(c->ebp+0xfffffffcu) = (0x32u);
    /* 0040c7f0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c7f6u); DISPATCH_CALL(c, _ct); }
    /* 0040c7f6  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c7f9  push eax */
    PUSH32(c->eax);
    /* 0040c7fa  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c7fd  push eax */
    PUSH32(c->eax);
    /* 0040c7fe  push 0x2f */
    PUSH32(0x2fu);
    /* 0040c800  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c806  mov byte ptr [ebp - 4], 0x33 */
    MR8(c->ebp+0xfffffffcu) = (0x33u);
    /* 0040c80a  call 0x48ca38 */
    PUSH32(0x40c80fu); sub_0048ca38(c);
    /* 0040c80f  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c812  mov byte ptr [ebp - 4], 0x32 */
    MR8(c->ebp+0xfffffffcu) = (0x32u);
    /* 0040c816  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c81cu); DISPATCH_CALL(c, _ct); }
    /* 0040c81c  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c81f  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c823  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c829u); DISPATCH_CALL(c, _ct); }
    /* 0040c829  push 0xd272b0 */
    PUSH32(0xd272b0u);
    /* 0040c82e  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c831  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c837u); DISPATCH_CALL(c, _ct); }
    /* 0040c837  push 0xd272c8 */
    PUSH32(0xd272c8u);
    /* 0040c83c  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c83f  mov byte ptr [ebp - 4], 0x34 */
    MR8(c->ebp+0xfffffffcu) = (0x34u);
    /* 0040c843  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c849u); DISPATCH_CALL(c, _ct); }
    /* 0040c849  lea eax, [ebp - 0x4c] */
    c->eax = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c84c  push eax */
    PUSH32(c->eax);
    /* 0040c84d  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c850  push eax */
    PUSH32(c->eax);
    /* 0040c851  push 0x30 */
    PUSH32(0x30u);
    /* 0040c853  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c859  mov byte ptr [ebp - 4], 0x35 */
    MR8(c->ebp+0xfffffffcu) = (0x35u);
    /* 0040c85d  call 0x48ca38 */
    PUSH32(0x40c862u); sub_0048ca38(c);
    /* 0040c862  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c865  mov byte ptr [ebp - 4], 0x34 */
    MR8(c->ebp+0xfffffffcu) = (0x34u);
    /* 0040c869  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c86fu); DISPATCH_CALL(c, _ct); }
    /* 0040c86f  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040c872  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c876  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c87cu); DISPATCH_CALL(c, _ct); }
    /* 0040c87c  push 0xd272e0 */
    PUSH32(0xd272e0u);
    /* 0040c881  lea ecx, [ebp - 0x354] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcacu));
    /* 0040c887  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c88du); DISPATCH_CALL(c, _ct); }
    /* 0040c88d  push 0xd27374 */
    PUSH32(0xd27374u);
    /* 0040c892  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c895  mov byte ptr [ebp - 4], 0x36 */
    MR8(c->ebp+0xfffffffcu) = (0x36u);
    /* 0040c899  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c89fu); DISPATCH_CALL(c, _ct); }
    /* 0040c89f  lea eax, [ebp - 0x354] */
    c->eax = (uint32_t)((c->ebp+0xfffffcacu));
    /* 0040c8a5  push eax */
    PUSH32(c->eax);
    /* 0040c8a6  lea eax, [ebp - 0x30] */
    c->eax = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c8a9  push eax */
    PUSH32(c->eax);
    /* 0040c8aa  push 0x50 */
    PUSH32(0x50u);
    /* 0040c8ac  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c8b2  mov byte ptr [ebp - 4], 0x37 */
    MR8(c->ebp+0xfffffffcu) = (0x37u);
    /* 0040c8b6  call 0x48ca38 */
    PUSH32(0x40c8bbu); sub_0048ca38(c);
    /* 0040c8bb  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040c8be  mov byte ptr [ebp - 4], 0x36 */
    MR8(c->ebp+0xfffffffcu) = (0x36u);
    /* 0040c8c2  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c8c8u); DISPATCH_CALL(c, _ct); }
    /* 0040c8c8  lea ecx, [ebp - 0x354] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcacu));
    /* 0040c8ce  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c8d2  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c8d8u); DISPATCH_CALL(c, _ct); }
    /* 0040c8d8  push 0xd27380 */
    PUSH32(0xd27380u);
    /* 0040c8dd  lea ecx, [ebp - 0x3c4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc3cu));
    /* 0040c8e3  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c8e9u); DISPATCH_CALL(c, _ct); }
    /* 0040c8e9  push 0xd273c8 */
    PUSH32(0xd273c8u);
    /* 0040c8ee  lea ecx, [ebp - 0x354] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcacu));
    /* 0040c8f4  mov byte ptr [ebp - 4], 0x38 */
    MR8(c->ebp+0xfffffffcu) = (0x38u);
    /* 0040c8f8  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c8feu); DISPATCH_CALL(c, _ct); }
    /* 0040c8fe  mov byte ptr [ebp - 4], 0x39 */
    MR8(c->ebp+0xfffffffcu) = (0x39u);
    /* 0040c902  lea eax, [ebp - 0x3c4] */
    c->eax = (uint32_t)((c->ebp+0xfffffc3cu));
    /* 0040c908  push eax */
    PUSH32(c->eax);
    /* 0040c909  lea eax, [ebp - 0x354] */
    c->eax = (uint32_t)((c->ebp+0xfffffcacu));
    /* 0040c90f  push eax */
    PUSH32(c->eax);
    /* 0040c910  push 0x5c */
    PUSH32(0x5cu);
    /* 0040c912  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c918  call 0x48ca38 */
    PUSH32(0x40c91du); sub_0048ca38(c);
    /* 0040c91d  lea ecx, [ebp - 0x354] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcacu));
    /* 0040c923  mov byte ptr [ebp - 4], 0x38 */
    MR8(c->ebp+0xfffffffcu) = (0x38u);
    /* 0040c927  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c92du); DISPATCH_CALL(c, _ct); }
    /* 0040c92d  lea ecx, [ebp - 0x3c4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc3cu));
    /* 0040c933  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c937  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c93du); DISPATCH_CALL(c, _ct); }
    /* 0040c93d  push 0xd273d8 */
    PUSH32(0xd273d8u);
    /* 0040c942  lea ecx, [ebp - 0x3fc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc04u));
    /* 0040c948  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c94eu); DISPATCH_CALL(c, _ct); }
    /* 0040c94e  push 0xd2741c */
    PUSH32(0xd2741cu);
    /* 0040c953  lea ecx, [ebp - 0x3c4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc3cu));
    /* 0040c959  mov byte ptr [ebp - 4], 0x3a */
    MR8(c->ebp+0xfffffffcu) = (0x3au);
    /* 0040c95d  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c963u); DISPATCH_CALL(c, _ct); }
    /* 0040c963  lea eax, [ebp - 0x3fc] */
    c->eax = (uint32_t)((c->ebp+0xfffffc04u));
    /* 0040c969  push eax */
    PUSH32(c->eax);
    /* 0040c96a  lea eax, [ebp - 0x3c4] */
    c->eax = (uint32_t)((c->ebp+0xfffffc3cu));
    /* 0040c970  push eax */
    PUSH32(c->eax);
    /* 0040c971  push 0x52 */
    PUSH32(0x52u);
    /* 0040c973  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c979  mov byte ptr [ebp - 4], 0x3b */
    MR8(c->ebp+0xfffffffcu) = (0x3bu);
    /* 0040c97d  call 0x48ca38 */
    PUSH32(0x40c982u); sub_0048ca38(c);
    /* 0040c982  lea ecx, [ebp - 0x3c4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc3cu));
    /* 0040c988  mov byte ptr [ebp - 4], 0x3a */
    MR8(c->ebp+0xfffffffcu) = (0x3au);
    /* 0040c98c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c992u); DISPATCH_CALL(c, _ct); }
    /* 0040c992  lea ecx, [ebp - 0x3fc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc04u));
    /* 0040c998  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040c99c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c9a2u); DISPATCH_CALL(c, _ct); }
    /* 0040c9a2  push 0xd27430 */
    PUSH32(0xd27430u);
    /* 0040c9a7  lea ecx, [ebp - 0x3a8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc58u));
    /* 0040c9ad  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c9b3u); DISPATCH_CALL(c, _ct); }
    /* 0040c9b3  push 0xd27444 */
    PUSH32(0xd27444u);
    /* 0040c9b8  lea ecx, [ebp - 0x3fc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc04u));
    /* 0040c9be  mov byte ptr [ebp - 4], 0x3c */
    MR8(c->ebp+0xfffffffcu) = (0x3cu);
    /* 0040c9c2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40c9c8u); DISPATCH_CALL(c, _ct); }
    /* 0040c9c8  lea eax, [ebp - 0x3a8] */
    c->eax = (uint32_t)((c->ebp+0xfffffc58u));
    /* 0040c9ce  push eax */
    PUSH32(c->eax);
    /* 0040c9cf  lea eax, [ebp - 0x3fc] */
    c->eax = (uint32_t)((c->ebp+0xfffffc04u));
    /* 0040c9d5  push eax */
    PUSH32(c->eax);
    /* 0040c9d6  push 0x53 */
    PUSH32(0x53u);
    /* 0040c9d8  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040c9de  mov byte ptr [ebp - 4], 0x3d */
    MR8(c->ebp+0xfffffffcu) = (0x3du);
    /* 0040c9e2  call 0x48ca38 */
    PUSH32(0x40c9e7u); sub_0048ca38(c);
    /* 0040c9e7  lea ecx, [ebp - 0x3fc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc04u));
    /* 0040c9ed  mov byte ptr [ebp - 4], 0x3c */
    MR8(c->ebp+0xfffffffcu) = (0x3cu);
    /* 0040c9f1  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40c9f7u); DISPATCH_CALL(c, _ct); }
    /* 0040c9f7  lea ecx, [ebp - 0x3a8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc58u));
    /* 0040c9fd  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040ca01  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ca07u); DISPATCH_CALL(c, _ct); }
    /* 0040ca07  push 0xd2744c */
    PUSH32(0xd2744cu);
    /* 0040ca0c  lea ecx, [ebp - 0x2e4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd1cu));
    /* 0040ca12  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ca18u); DISPATCH_CALL(c, _ct); }
    /* 0040ca18  push 0xd27484 */
    PUSH32(0xd27484u);
    /* 0040ca1d  lea ecx, [ebp - 0x3a8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc58u));
    /* 0040ca23  mov byte ptr [ebp - 4], 0x3e */
    MR8(c->ebp+0xfffffffcu) = (0x3eu);
    /* 0040ca27  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ca2du); DISPATCH_CALL(c, _ct); }
    /* 0040ca2d  lea eax, [ebp - 0x2e4] */
    c->eax = (uint32_t)((c->ebp+0xfffffd1cu));
    /* 0040ca33  push eax */
    PUSH32(c->eax);
    /* 0040ca34  lea eax, [ebp - 0x3a8] */
    c->eax = (uint32_t)((c->ebp+0xfffffc58u));
    /* 0040ca3a  push eax */
    PUSH32(c->eax);
    /* 0040ca3b  push 0x54 */
    PUSH32(0x54u);
    /* 0040ca3d  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040ca43  mov byte ptr [ebp - 4], 0x3f */
    MR8(c->ebp+0xfffffffcu) = (0x3fu);
    /* 0040ca47  call 0x48ca38 */
    PUSH32(0x40ca4cu); sub_0048ca38(c);
    /* 0040ca4c  lea ecx, [ebp - 0x3a8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc58u));
    /* 0040ca52  mov byte ptr [ebp - 4], 0x3e */
    MR8(c->ebp+0xfffffffcu) = (0x3eu);
    /* 0040ca56  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ca5cu); DISPATCH_CALL(c, _ct); }
    /* 0040ca5c  lea ecx, [ebp - 0x2e4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd1cu));
    /* 0040ca62  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040ca66  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ca6cu); DISPATCH_CALL(c, _ct); }
    /* 0040ca6c  push 0xd27494 */
    PUSH32(0xd27494u);
    /* 0040ca71  lea ecx, [ebp - 0x38c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc74u));
    /* 0040ca77  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ca7du); DISPATCH_CALL(c, _ct); }
    /* 0040ca7d  push 0xd274cc */
    PUSH32(0xd274ccu);
    /* 0040ca82  lea ecx, [ebp - 0x2e4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd1cu));
    /* 0040ca88  mov byte ptr [ebp - 4], 0x40 */
    MR8(c->ebp+0xfffffffcu) = (0x40u);
    /* 0040ca8c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ca92u); DISPATCH_CALL(c, _ct); }
    /* 0040ca92  lea eax, [ebp - 0x38c] */
    c->eax = (uint32_t)((c->ebp+0xfffffc74u));
    /* 0040ca98  push eax */
    PUSH32(c->eax);
    /* 0040ca99  lea eax, [ebp - 0x2e4] */
    c->eax = (uint32_t)((c->ebp+0xfffffd1cu));
    /* 0040ca9f  push eax */
    PUSH32(c->eax);
    /* 0040caa0  push 0x55 */
    PUSH32(0x55u);
    /* 0040caa2  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040caa8  mov byte ptr [ebp - 4], 0x41 */
    MR8(c->ebp+0xfffffffcu) = (0x41u);
    /* 0040caac  call 0x48ca38 */
    PUSH32(0x40cab1u); sub_0048ca38(c);
    /* 0040cab1  lea ecx, [ebp - 0x2e4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd1cu));
    /* 0040cab7  mov byte ptr [ebp - 4], 0x40 */
    MR8(c->ebp+0xfffffffcu) = (0x40u);
    /* 0040cabb  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cac1u); DISPATCH_CALL(c, _ct); }
    /* 0040cac1  lea ecx, [ebp - 0x38c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc74u));
    /* 0040cac7  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cacb  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cad1u); DISPATCH_CALL(c, _ct); }
    /* 0040cad1  push 0xd274e4 */
    PUSH32(0xd274e4u);
    /* 0040cad6  lea ecx, [ebp - 0x1cc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe34u));
    /* 0040cadc  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cae2u); DISPATCH_CALL(c, _ct); }
    /* 0040cae2  push 0xd27518 */
    PUSH32(0xd27518u);
    /* 0040cae7  lea ecx, [ebp - 0x38c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc74u));
    /* 0040caed  mov byte ptr [ebp - 4], 0x42 */
    MR8(c->ebp+0xfffffffcu) = (0x42u);
    /* 0040caf1  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40caf7u); DISPATCH_CALL(c, _ct); }
    /* 0040caf7  lea eax, [ebp - 0x1cc] */
    c->eax = (uint32_t)((c->ebp+0xfffffe34u));
    /* 0040cafd  push eax */
    PUSH32(c->eax);
    /* 0040cafe  lea eax, [ebp - 0x38c] */
    c->eax = (uint32_t)((c->ebp+0xfffffc74u));
    /* 0040cb04  push eax */
    PUSH32(c->eax);
    /* 0040cb05  push 0x56 */
    PUSH32(0x56u);
    /* 0040cb07  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cb0d  mov byte ptr [ebp - 4], 0x43 */
    MR8(c->ebp+0xfffffffcu) = (0x43u);
    /* 0040cb11  call 0x48ca38 */
    PUSH32(0x40cb16u); sub_0048ca38(c);
    /* 0040cb16  lea ecx, [ebp - 0x38c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc74u));
    /* 0040cb1c  mov byte ptr [ebp - 4], 0x42 */
    MR8(c->ebp+0xfffffffcu) = (0x42u);
    /* 0040cb20  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cb26u); DISPATCH_CALL(c, _ct); }
    /* 0040cb26  lea ecx, [ebp - 0x1cc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe34u));
    /* 0040cb2c  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cb30  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cb36u); DISPATCH_CALL(c, _ct); }
    /* 0040cb36  push 0xd2752c */
    PUSH32(0xd2752cu);
    /* 0040cb3b  lea ecx, [ebp - 0x3e0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc20u));
    /* 0040cb41  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cb47u); DISPATCH_CALL(c, _ct); }
    /* 0040cb47  push 0xd27568 */
    PUSH32(0xd27568u);
    /* 0040cb4c  lea ecx, [ebp - 0x1cc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe34u));
    /* 0040cb52  mov byte ptr [ebp - 4], 0x44 */
    MR8(c->ebp+0xfffffffcu) = (0x44u);
    /* 0040cb56  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cb5cu); DISPATCH_CALL(c, _ct); }
    /* 0040cb5c  lea eax, [ebp - 0x3e0] */
    c->eax = (uint32_t)((c->ebp+0xfffffc20u));
    /* 0040cb62  push eax */
    PUSH32(c->eax);
    /* 0040cb63  lea eax, [ebp - 0x1cc] */
    c->eax = (uint32_t)((c->ebp+0xfffffe34u));
    /* 0040cb69  push eax */
    PUSH32(c->eax);
    /* 0040cb6a  push 0x57 */
    PUSH32(0x57u);
    /* 0040cb6c  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cb72  mov byte ptr [ebp - 4], 0x45 */
    MR8(c->ebp+0xfffffffcu) = (0x45u);
    /* 0040cb76  call 0x48ca38 */
    PUSH32(0x40cb7bu); sub_0048ca38(c);
    /* 0040cb7b  lea ecx, [ebp - 0x1cc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe34u));
    /* 0040cb81  mov byte ptr [ebp - 4], 0x44 */
    MR8(c->ebp+0xfffffffcu) = (0x44u);
    /* 0040cb85  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cb8bu); DISPATCH_CALL(c, _ct); }
    /* 0040cb8b  lea ecx, [ebp - 0x3e0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc20u));
    /* 0040cb91  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cb95  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cb9bu); DISPATCH_CALL(c, _ct); }
    /* 0040cb9b  push 0xd2757c */
    PUSH32(0xd2757cu);
    /* 0040cba0  lea ecx, [ebp - 0x204] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040cba6  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cbacu); DISPATCH_CALL(c, _ct); }
    /* 0040cbac  push 0xd275a0 */
    PUSH32(0xd275a0u);
    /* 0040cbb1  lea ecx, [ebp - 0x3e0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc20u));
    /* 0040cbb7  mov byte ptr [ebp - 4], 0x46 */
    MR8(c->ebp+0xfffffffcu) = (0x46u);
    /* 0040cbbb  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cbc1u); DISPATCH_CALL(c, _ct); }
    /* 0040cbc1  lea eax, [ebp - 0x204] */
    c->eax = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040cbc7  mov byte ptr [ebp - 4], 0x47 */
    MR8(c->ebp+0xfffffffcu) = (0x47u);
    /* 0040cbcb  push eax */
    PUSH32(c->eax);
    /* 0040cbcc  lea eax, [ebp - 0x3e0] */
    c->eax = (uint32_t)((c->ebp+0xfffffc20u));
    /* 0040cbd2  push eax */
    PUSH32(c->eax);
    /* 0040cbd3  push 0x25 */
    PUSH32(0x25u);
    /* 0040cbd5  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cbdb  call 0x48ca38 */
    PUSH32(0x40cbe0u); sub_0048ca38(c);
    /* 0040cbe0  lea ecx, [ebp - 0x3e0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc20u));
    /* 0040cbe6  mov byte ptr [ebp - 4], 0x46 */
    MR8(c->ebp+0xfffffffcu) = (0x46u);
    /* 0040cbea  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cbf0u); DISPATCH_CALL(c, _ct); }
    /* 0040cbf0  lea ecx, [ebp - 0x204] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040cbf6  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cbfa  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cc00u); DISPATCH_CALL(c, _ct); }
    /* 0040cc00  push 0xd275a8 */
    PUSH32(0xd275a8u);
    /* 0040cc05  lea ecx, [ebp - 0x31c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040cc0b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cc11u); DISPATCH_CALL(c, _ct); }
    /* 0040cc11  push 0xd275c0 */
    PUSH32(0xd275c0u);
    /* 0040cc16  lea ecx, [ebp - 0x204] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040cc1c  mov byte ptr [ebp - 4], 0x48 */
    MR8(c->ebp+0xfffffffcu) = (0x48u);
    /* 0040cc20  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cc26u); DISPATCH_CALL(c, _ct); }
    /* 0040cc26  lea eax, [ebp - 0x31c] */
    c->eax = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040cc2c  push eax */
    PUSH32(c->eax);
    /* 0040cc2d  lea eax, [ebp - 0x204] */
    c->eax = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040cc33  push eax */
    PUSH32(c->eax);
    /* 0040cc34  push 9 */
    PUSH32(0x9u);
    /* 0040cc36  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cc3c  mov byte ptr [ebp - 4], 0x49 */
    MR8(c->ebp+0xfffffffcu) = (0x49u);
    /* 0040cc40  call 0x48ca38 */
    PUSH32(0x40cc45u); sub_0048ca38(c);
    /* 0040cc45  lea ecx, [ebp - 0x204] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040cc4b  mov byte ptr [ebp - 4], 0x48 */
    MR8(c->ebp+0xfffffffcu) = (0x48u);
    /* 0040cc4f  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cc55u); DISPATCH_CALL(c, _ct); }
    /* 0040cc55  lea ecx, [ebp - 0x31c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040cc5b  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cc5f  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cc65u); DISPATCH_CALL(c, _ct); }
    /* 0040cc65  push 0xd275cc */
    PUSH32(0xd275ccu);
    /* 0040cc6a  lea ecx, [ebp - 0x23c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040cc70  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cc76u); DISPATCH_CALL(c, _ct); }
    /* 0040cc76  push 0xd275e0 */
    PUSH32(0xd275e0u);
    /* 0040cc7b  lea ecx, [ebp - 0x31c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040cc81  mov byte ptr [ebp - 4], 0x4a */
    MR8(c->ebp+0xfffffffcu) = (0x4au);
    /* 0040cc85  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cc8bu); DISPATCH_CALL(c, _ct); }
    /* 0040cc8b  lea eax, [ebp - 0x23c] */
    c->eax = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040cc91  push eax */
    PUSH32(c->eax);
    /* 0040cc92  lea eax, [ebp - 0x31c] */
    c->eax = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040cc98  push eax */
    PUSH32(c->eax);
    /* 0040cc99  push 4 */
    PUSH32(0x4u);
    /* 0040cc9b  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cca1  mov byte ptr [ebp - 4], 0x4b */
    MR8(c->ebp+0xfffffffcu) = (0x4bu);
    /* 0040cca5  call 0x48ca38 */
    PUSH32(0x40ccaau); sub_0048ca38(c);
    /* 0040ccaa  lea ecx, [ebp - 0x31c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040ccb0  mov byte ptr [ebp - 4], 0x4a */
    MR8(c->ebp+0xfffffffcu) = (0x4au);
    /* 0040ccb4  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ccbau); DISPATCH_CALL(c, _ct); }
    /* 0040ccba  lea ecx, [ebp - 0x23c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040ccc0  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040ccc4  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cccau); DISPATCH_CALL(c, _ct); }
    /* 0040ccca  push 0xd275ec */
    PUSH32(0xd275ecu);
    /* 0040cccf  lea ecx, [ebp - 0x338] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcc8u));
    /* 0040ccd5  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ccdbu); DISPATCH_CALL(c, _ct); }
    /* 0040ccdb  push 0xd27628 */
    PUSH32(0xd27628u);
    /* 0040cce0  lea ecx, [ebp - 0x23c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040cce6  mov byte ptr [ebp - 4], 0x4c */
    MR8(c->ebp+0xfffffffcu) = (0x4cu);
    /* 0040ccea  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ccf0u); DISPATCH_CALL(c, _ct); }
    /* 0040ccf0  lea eax, [ebp - 0x338] */
    c->eax = (uint32_t)((c->ebp+0xfffffcc8u));
    /* 0040ccf6  push eax */
    PUSH32(c->eax);
    /* 0040ccf7  lea eax, [ebp - 0x23c] */
    c->eax = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040ccfd  push eax */
    PUSH32(c->eax);
    /* 0040ccfe  push 0x48 */
    PUSH32(0x48u);
    /* 0040cd00  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cd06  mov byte ptr [ebp - 4], 0x4d */
    MR8(c->ebp+0xfffffffcu) = (0x4du);
    /* 0040cd0a  call 0x48ca38 */
    PUSH32(0x40cd0fu); sub_0048ca38(c);
    /* 0040cd0f  lea ecx, [ebp - 0x23c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040cd15  mov byte ptr [ebp - 4], 0x4c */
    MR8(c->ebp+0xfffffffcu) = (0x4cu);
    /* 0040cd19  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cd1fu); DISPATCH_CALL(c, _ct); }
    /* 0040cd1f  lea ecx, [ebp - 0x338] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcc8u));
    /* 0040cd25  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cd29  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cd2fu); DISPATCH_CALL(c, _ct); }
    /* 0040cd2f  push 0xd27634 */
    PUSH32(0xd27634u);
    /* 0040cd34  lea ecx, [ebp - 0x274] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040cd3a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cd40u); DISPATCH_CALL(c, _ct); }
    /* 0040cd40  push 0xd27650 */
    PUSH32(0xd27650u);
    /* 0040cd45  lea ecx, [ebp - 0x338] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcc8u));
    /* 0040cd4b  mov byte ptr [ebp - 4], 0x4e */
    MR8(c->ebp+0xfffffffcu) = (0x4eu);
    /* 0040cd4f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cd55u); DISPATCH_CALL(c, _ct); }
    /* 0040cd55  lea eax, [ebp - 0x274] */
    c->eax = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040cd5b  push eax */
    PUSH32(c->eax);
    /* 0040cd5c  lea eax, [ebp - 0x338] */
    c->eax = (uint32_t)((c->ebp+0xfffffcc8u));
    /* 0040cd62  push eax */
    PUSH32(c->eax);
    /* 0040cd63  push 0x49 */
    PUSH32(0x49u);
    /* 0040cd65  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cd6b  mov byte ptr [ebp - 4], 0x4f */
    MR8(c->ebp+0xfffffffcu) = (0x4fu);
    /* 0040cd6f  call 0x48ca38 */
    PUSH32(0x40cd74u); sub_0048ca38(c);
    /* 0040cd74  lea ecx, [ebp - 0x338] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcc8u));
    /* 0040cd7a  mov byte ptr [ebp - 4], 0x4e */
    MR8(c->ebp+0xfffffffcu) = (0x4eu);
    /* 0040cd7e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cd84u); DISPATCH_CALL(c, _ct); }
    /* 0040cd84  lea ecx, [ebp - 0x274] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040cd8a  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cd8e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cd94u); DISPATCH_CALL(c, _ct); }
    /* 0040cd94  push 0xd27660 */
    PUSH32(0xd27660u);
    /* 0040cd99  lea ecx, [ebp - 0x178] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040cd9f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cda5u); DISPATCH_CALL(c, _ct); }
    /* 0040cda5  push 0xd276c8 */
    PUSH32(0xd276c8u);
    /* 0040cdaa  lea ecx, [ebp - 0x274] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040cdb0  mov byte ptr [ebp - 4], 0x50 */
    MR8(c->ebp+0xfffffffcu) = (0x50u);
    /* 0040cdb4  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cdbau); DISPATCH_CALL(c, _ct); }
    /* 0040cdba  lea eax, [ebp - 0x178] */
    c->eax = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040cdc0  push eax */
    PUSH32(c->eax);
    /* 0040cdc1  lea eax, [ebp - 0x274] */
    c->eax = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040cdc7  push eax */
    PUSH32(c->eax);
    /* 0040cdc8  push 0x4a */
    PUSH32(0x4au);
    /* 0040cdca  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cdd0  mov byte ptr [ebp - 4], 0x51 */
    MR8(c->ebp+0xfffffffcu) = (0x51u);
    /* 0040cdd4  call 0x48ca38 */
    PUSH32(0x40cdd9u); sub_0048ca38(c);
    /* 0040cdd9  lea ecx, [ebp - 0x274] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040cddf  mov byte ptr [ebp - 4], 0x50 */
    MR8(c->ebp+0xfffffffcu) = (0x50u);
    /* 0040cde3  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cde9u); DISPATCH_CALL(c, _ct); }
    /* 0040cde9  lea ecx, [ebp - 0x178] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040cdef  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cdf3  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cdf9u); DISPATCH_CALL(c, _ct); }
    /* 0040cdf9  push 0xd276d4 */
    PUSH32(0xd276d4u);
    /* 0040cdfe  lea ecx, [ebp - 0x2ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040ce04  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ce0au); DISPATCH_CALL(c, _ct); }
    /* 0040ce0a  push 0xd27708 */
    PUSH32(0xd27708u);
    /* 0040ce0f  lea ecx, [ebp - 0x178] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040ce15  mov byte ptr [ebp - 4], 0x52 */
    MR8(c->ebp+0xfffffffcu) = (0x52u);
    /* 0040ce19  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ce1fu); DISPATCH_CALL(c, _ct); }
    /* 0040ce1f  lea eax, [ebp - 0x2ac] */
    c->eax = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040ce25  push eax */
    PUSH32(c->eax);
    /* 0040ce26  lea eax, [ebp - 0x178] */
    c->eax = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040ce2c  push eax */
    PUSH32(c->eax);
    /* 0040ce2d  push 0x47 */
    PUSH32(0x47u);
    /* 0040ce2f  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040ce35  mov byte ptr [ebp - 4], 0x53 */
    MR8(c->ebp+0xfffffffcu) = (0x53u);
    /* 0040ce39  call 0x48ca38 */
    PUSH32(0x40ce3eu); sub_0048ca38(c);
    /* 0040ce3e  lea ecx, [ebp - 0x178] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040ce44  mov byte ptr [ebp - 4], 0x52 */
    MR8(c->ebp+0xfffffffcu) = (0x52u);
    /* 0040ce48  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ce4eu); DISPATCH_CALL(c, _ct); }
    /* 0040ce4e  lea ecx, [ebp - 0x2ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040ce54  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040ce58  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ce5eu); DISPATCH_CALL(c, _ct); }
    /* 0040ce5e  push 0xd2616b */
    PUSH32(0xd2616bu);
    /* 0040ce63  lea ecx, [ebp - 0x370] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040ce69  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ce6fu); DISPATCH_CALL(c, _ct); }
    /* 0040ce6f  push 0xd2771c */
    PUSH32(0xd2771cu);
    /* 0040ce74  lea ecx, [ebp - 0x2ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040ce7a  mov byte ptr [ebp - 4], 0x54 */
    MR8(c->ebp+0xfffffffcu) = (0x54u);
    /* 0040ce7e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ce84u); DISPATCH_CALL(c, _ct); }
    /* 0040ce84  lea eax, [ebp - 0x370] */
    c->eax = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040ce8a  push eax */
    PUSH32(c->eax);
    /* 0040ce8b  mov byte ptr [ebp - 4], 0x55 */
    MR8(c->ebp+0xfffffffcu) = (0x55u);
    /* 0040ce8f  lea eax, [ebp - 0x2ac] */
    c->eax = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040ce95  push eax */
    PUSH32(c->eax);
    /* 0040ce96  push 3 */
    PUSH32(0x3u);
    /* 0040ce98  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040ce9e  call 0x48ca38 */
    PUSH32(0x40cea3u); sub_0048ca38(c);
    /* 0040cea3  lea ecx, [ebp - 0x2ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040cea9  mov byte ptr [ebp - 4], 0x54 */
    MR8(c->ebp+0xfffffffcu) = (0x54u);
    /* 0040cead  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ceb3u); DISPATCH_CALL(c, _ct); }
    /* 0040ceb3  lea ecx, [ebp - 0x370] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040ceb9  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cebd  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cec3u); DISPATCH_CALL(c, _ct); }
    /* 0040cec3  push 0xd27728 */
    PUSH32(0xd27728u);
    /* 0040cec8  lea ecx, [ebp - 0x194] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040cece  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ced4u); DISPATCH_CALL(c, _ct); }
    /* 0040ced4  push 0xd27754 */
    PUSH32(0xd27754u);
    /* 0040ced9  lea ecx, [ebp - 0x370] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040cedf  mov byte ptr [ebp - 4], 0x56 */
    MR8(c->ebp+0xfffffffcu) = (0x56u);
    /* 0040cee3  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cee9u); DISPATCH_CALL(c, _ct); }
    /* 0040cee9  lea eax, [ebp - 0x194] */
    c->eax = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040ceef  push eax */
    PUSH32(c->eax);
    /* 0040cef0  lea eax, [ebp - 0x370] */
    c->eax = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040cef6  push eax */
    PUSH32(c->eax);
    /* 0040cef7  push 8 */
    PUSH32(0x8u);
    /* 0040cef9  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040ceff  mov byte ptr [ebp - 4], 0x57 */
    MR8(c->ebp+0xfffffffcu) = (0x57u);
    /* 0040cf03  call 0x48ca38 */
    PUSH32(0x40cf08u); sub_0048ca38(c);
    /* 0040cf08  lea ecx, [ebp - 0x370] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040cf0e  mov byte ptr [ebp - 4], 0x56 */
    MR8(c->ebp+0xfffffffcu) = (0x56u);
    /* 0040cf12  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cf18u); DISPATCH_CALL(c, _ct); }
    /* 0040cf18  lea ecx, [ebp - 0x194] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040cf1e  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cf22  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cf28u); DISPATCH_CALL(c, _ct); }
    /* 0040cf28  push 0xd27760 */
    PUSH32(0xd27760u);
    /* 0040cf2d  lea ecx, [ebp - 0x1b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040cf33  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cf39u); DISPATCH_CALL(c, _ct); }
    /* 0040cf39  push 0xd27774 */
    PUSH32(0xd27774u);
    /* 0040cf3e  lea ecx, [ebp - 0x194] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040cf44  mov byte ptr [ebp - 4], 0x58 */
    MR8(c->ebp+0xfffffffcu) = (0x58u);
    /* 0040cf48  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cf4eu); DISPATCH_CALL(c, _ct); }
    /* 0040cf4e  lea eax, [ebp - 0x1b0] */
    c->eax = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040cf54  push eax */
    PUSH32(c->eax);
    /* 0040cf55  lea eax, [ebp - 0x194] */
    c->eax = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040cf5b  push eax */
    PUSH32(c->eax);
    /* 0040cf5c  push 0x2b */
    PUSH32(0x2bu);
    /* 0040cf5e  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cf64  mov byte ptr [ebp - 4], 0x59 */
    MR8(c->ebp+0xfffffffcu) = (0x59u);
    /* 0040cf68  call 0x48ca38 */
    PUSH32(0x40cf6du); sub_0048ca38(c);
    /* 0040cf6d  lea ecx, [ebp - 0x194] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040cf73  mov byte ptr [ebp - 4], 0x58 */
    MR8(c->ebp+0xfffffffcu) = (0x58u);
    /* 0040cf77  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cf7du); DISPATCH_CALL(c, _ct); }
    /* 0040cf7d  lea ecx, [ebp - 0x1b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040cf83  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cf87  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cf8du); DISPATCH_CALL(c, _ct); }
    /* 0040cf8d  push 0xd27780 */
    PUSH32(0xd27780u);
    /* 0040cf92  lea ecx, [ebp - 0x1e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040cf98  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cf9eu); DISPATCH_CALL(c, _ct); }
    /* 0040cf9e  push 0xd27794 */
    PUSH32(0xd27794u);
    /* 0040cfa3  lea ecx, [ebp - 0x1b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040cfa9  mov byte ptr [ebp - 4], 0x5a */
    MR8(c->ebp+0xfffffffcu) = (0x5au);
    /* 0040cfad  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40cfb3u); DISPATCH_CALL(c, _ct); }
    /* 0040cfb3  lea eax, [ebp - 0x1e8] */
    c->eax = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040cfb9  push eax */
    PUSH32(c->eax);
    /* 0040cfba  lea eax, [ebp - 0x1b0] */
    c->eax = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040cfc0  push eax */
    PUSH32(c->eax);
    /* 0040cfc1  push 0x2a */
    PUSH32(0x2au);
    /* 0040cfc3  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040cfc9  mov byte ptr [ebp - 4], 0x5b */
    MR8(c->ebp+0xfffffffcu) = (0x5bu);
    /* 0040cfcd  call 0x48ca38 */
    PUSH32(0x40cfd2u); sub_0048ca38(c);
    /* 0040cfd2  lea ecx, [ebp - 0x1b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040cfd8  mov byte ptr [ebp - 4], 0x5a */
    MR8(c->ebp+0xfffffffcu) = (0x5au);
    /* 0040cfdc  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cfe2u); DISPATCH_CALL(c, _ct); }
    /* 0040cfe2  lea ecx, [ebp - 0x1e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040cfe8  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040cfec  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40cff2u); DISPATCH_CALL(c, _ct); }
    /* 0040cff2  push 0xd26172 */
    PUSH32(0xd26172u);
    /* 0040cff7  lea ecx, [ebp - 0x220] */
    c->ecx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040cffd  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d003u); DISPATCH_CALL(c, _ct); }
    /* 0040d003  push 0xd277a0 */
    PUSH32(0xd277a0u);
    /* 0040d008  lea ecx, [ebp - 0x1e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040d00e  mov byte ptr [ebp - 4], 0x5c */
    MR8(c->ebp+0xfffffffcu) = (0x5cu);
    /* 0040d012  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d018u); DISPATCH_CALL(c, _ct); }
    /* 0040d018  lea eax, [ebp - 0x220] */
    c->eax = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d01e  push eax */
    PUSH32(c->eax);
    /* 0040d01f  lea eax, [ebp - 0x1e8] */
    c->eax = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040d025  push eax */
    PUSH32(c->eax);
    /* 0040d026  push 0x59 */
    PUSH32(0x59u);
    /* 0040d028  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040d02e  mov byte ptr [ebp - 4], 0x5d */
    MR8(c->ebp+0xfffffffcu) = (0x5du);
    /* 0040d032  call 0x48ca38 */
    PUSH32(0x40d037u); sub_0048ca38(c);
    /* 0040d037  lea ecx, [ebp - 0x1e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040d03d  mov byte ptr [ebp - 4], 0x5c */
    MR8(c->ebp+0xfffffffcu) = (0x5cu);
    /* 0040d041  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d047u); DISPATCH_CALL(c, _ct); }
    /* 0040d047  lea ecx, [ebp - 0x220] */
    c->ecx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d04d  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040d051  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d057u); DISPATCH_CALL(c, _ct); }
    /* 0040d057  push 0xd26173 */
    PUSH32(0xd26173u);
    /* 0040d05c  lea ecx, [ebp - 0x258] */
    c->ecx = (uint32_t)((c->ebp+0xfffffda8u));
    /* 0040d062  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d068u); DISPATCH_CALL(c, _ct); }
    /* 0040d068  push 0xd277ac */
    PUSH32(0xd277acu);
    /* 0040d06d  lea ecx, [ebp - 0x220] */
    c->ecx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d073  mov byte ptr [ebp - 4], 0x5e */
    MR8(c->ebp+0xfffffffcu) = (0x5eu);
    /* 0040d077  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d07du); DISPATCH_CALL(c, _ct); }
    /* 0040d07d  lea eax, [ebp - 0x258] */
    c->eax = (uint32_t)((c->ebp+0xfffffda8u));
    /* 0040d083  push eax */
    PUSH32(c->eax);
    /* 0040d084  lea eax, [ebp - 0x220] */
    c->eax = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d08a  push eax */
    PUSH32(c->eax);
    /* 0040d08b  push 0x5a */
    PUSH32(0x5au);
    /* 0040d08d  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040d093  mov byte ptr [ebp - 4], 0x5f */
    MR8(c->ebp+0xfffffffcu) = (0x5fu);
    /* 0040d097  call 0x48ca38 */
    PUSH32(0x40d09cu); sub_0048ca38(c);
    /* 0040d09c  lea ecx, [ebp - 0x220] */
    c->ecx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d0a2  mov byte ptr [ebp - 4], 0x5e */
    MR8(c->ebp+0xfffffffcu) = (0x5eu);
    /* 0040d0a6  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d0acu); DISPATCH_CALL(c, _ct); }
    /* 0040d0ac  lea ecx, [ebp - 0x258] */
    c->ecx = (uint32_t)((c->ebp+0xfffffda8u));
    /* 0040d0b2  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040d0b6  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d0bcu); DISPATCH_CALL(c, _ct); }
    /* 0040d0bc  push 0xd2617a */
    PUSH32(0xd2617au);
    /* 0040d0c1  lea ecx, [ebp - 0x290] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd70u));
    /* 0040d0c7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d0cdu); DISPATCH_CALL(c, _ct); }
    /* 0040d0cd  push 0xd277b4 */
    PUSH32(0xd277b4u);
    /* 0040d0d2  lea ecx, [ebp - 0x258] */
    c->ecx = (uint32_t)((c->ebp+0xfffffda8u));
    /* 0040d0d8  mov byte ptr [ebp - 4], 0x60 */
    MR8(c->ebp+0xfffffffcu) = (0x60u);
    /* 0040d0dc  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d0e2u); DISPATCH_CALL(c, _ct); }
    /* 0040d0e2  lea eax, [ebp - 0x290] */
    c->eax = (uint32_t)((c->ebp+0xfffffd70u));
    /* 0040d0e8  push eax */
    PUSH32(c->eax);
    /* 0040d0e9  lea eax, [ebp - 0x258] */
    c->eax = (uint32_t)((c->ebp+0xfffffda8u));
    /* 0040d0ef  push eax */
    PUSH32(c->eax);
    /* 0040d0f0  push 0x5b */
    PUSH32(0x5bu);
    /* 0040d0f2  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040d0f8  mov byte ptr [ebp - 4], 0x61 */
    MR8(c->ebp+0xfffffffcu) = (0x61u);
    /* 0040d0fc  call 0x48ca38 */
    PUSH32(0x40d101u); sub_0048ca38(c);
    /* 0040d101  lea ecx, [ebp - 0x258] */
    c->ecx = (uint32_t)((c->ebp+0xfffffda8u));
    /* 0040d107  mov byte ptr [ebp - 4], 0x60 */
    MR8(c->ebp+0xfffffffcu) = (0x60u);
    /* 0040d10b  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d111u); DISPATCH_CALL(c, _ct); }
    /* 0040d111  lea ecx, [ebp - 0x290] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd70u));
    /* 0040d117  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040d11b  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d121u); DISPATCH_CALL(c, _ct); }
    /* 0040d121  push 0xd277bc */
    PUSH32(0xd277bcu);
    /* 0040d126  lea ecx, [ebp - 0x2c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd38u));
    /* 0040d12c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d132u); DISPATCH_CALL(c, _ct); }
    /* 0040d132  push 0xd277f8 */
    PUSH32(0xd277f8u);
    /* 0040d137  lea ecx, [ebp - 0x290] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd70u));
    /* 0040d13d  mov byte ptr [ebp - 4], 0x62 */
    MR8(c->ebp+0xfffffffcu) = (0x62u);
    /* 0040d141  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d147u); DISPATCH_CALL(c, _ct); }
    /* 0040d147  lea eax, [ebp - 0x2c8] */
    c->eax = (uint32_t)((c->ebp+0xfffffd38u));
    /* 0040d14d  push eax */
    PUSH32(c->eax);
    /* 0040d14e  lea eax, [ebp - 0x290] */
    c->eax = (uint32_t)((c->ebp+0xfffffd70u));
    /* 0040d154  mov byte ptr [ebp - 4], 0x63 */
    MR8(c->ebp+0xfffffffcu) = (0x63u);
    /* 0040d158  push eax */
    PUSH32(c->eax);
    /* 0040d159  push 0x5d */
    PUSH32(0x5du);
    /* 0040d15b  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040d161  call 0x48ca38 */
    PUSH32(0x40d166u); sub_0048ca38(c);
    /* 0040d166  lea ecx, [ebp - 0x290] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd70u));
    /* 0040d16c  mov byte ptr [ebp - 4], 0x62 */
    MR8(c->ebp+0xfffffffcu) = (0x62u);
    /* 0040d170  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d176u); DISPATCH_CALL(c, _ct); }
    /* 0040d176  lea ecx, [ebp - 0x2c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd38u));
    /* 0040d17c  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040d180  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d186u); DISPATCH_CALL(c, _ct); }
    /* 0040d186  push 0xd27800 */
    PUSH32(0xd27800u);
    /* 0040d18b  lea ecx, [ebp - 0x300] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d191  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d197u); DISPATCH_CALL(c, _ct); }
    /* 0040d197  push 0xd27834 */
    PUSH32(0xd27834u);
    /* 0040d19c  lea ecx, [ebp - 0x2c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd38u));
    /* 0040d1a2  mov byte ptr [ebp - 4], 0x64 */
    MR8(c->ebp+0xfffffffcu) = (0x64u);
    /* 0040d1a6  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d1acu); DISPATCH_CALL(c, _ct); }
    /* 0040d1ac  lea eax, [ebp - 0x300] */
    c->eax = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d1b2  push eax */
    PUSH32(c->eax);
    /* 0040d1b3  lea eax, [ebp - 0x2c8] */
    c->eax = (uint32_t)((c->ebp+0xfffffd38u));
    /* 0040d1b9  push eax */
    PUSH32(c->eax);
    /* 0040d1ba  push 0x5e */
    PUSH32(0x5eu);
    /* 0040d1bc  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040d1c2  mov byte ptr [ebp - 4], 0x65 */
    MR8(c->ebp+0xfffffffcu) = (0x65u);
    /* 0040d1c6  call 0x48ca38 */
    PUSH32(0x40d1cbu); sub_0048ca38(c);
    /* 0040d1cb  lea ecx, [ebp - 0x2c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd38u));
    /* 0040d1d1  mov byte ptr [ebp - 4], 0x64 */
    MR8(c->ebp+0xfffffffcu) = (0x64u);
    /* 0040d1d5  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d1dbu); DISPATCH_CALL(c, _ct); }
    /* 0040d1db  lea ecx, [ebp - 0x300] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d1e1  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040d1e5  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d1ebu); DISPATCH_CALL(c, _ct); }
    /* 0040d1eb  push 0xd27844 */
    PUSH32(0xd27844u);
    /* 0040d1f0  lea ecx, [ebp - 0x418] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbe8u));
    /* 0040d1f6  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d1fcu); DISPATCH_CALL(c, _ct); }
    /* 0040d1fc  push 0xd27874 */
    PUSH32(0xd27874u);
    /* 0040d201  lea ecx, [ebp - 0x300] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d207  mov byte ptr [ebp - 4], 0x66 */
    MR8(c->ebp+0xfffffffcu) = (0x66u);
    /* 0040d20b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d211u); DISPATCH_CALL(c, _ct); }
    /* 0040d211  lea eax, [ebp - 0x418] */
    c->eax = (uint32_t)((c->ebp+0xfffffbe8u));
    /* 0040d217  push eax */
    PUSH32(c->eax);
    /* 0040d218  lea eax, [ebp - 0x300] */
    c->eax = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d21e  push eax */
    PUSH32(c->eax);
    /* 0040d21f  push 0x5f */
    PUSH32(0x5fu);
    /* 0040d221  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040d227  mov byte ptr [ebp - 4], 0x67 */
    MR8(c->ebp+0xfffffffcu) = (0x67u);
    /* 0040d22b  call 0x48ca38 */
    PUSH32(0x40d230u); sub_0048ca38(c);
    /* 0040d230  lea ecx, [ebp - 0x300] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d236  mov byte ptr [ebp - 4], 0x66 */
    MR8(c->ebp+0xfffffffcu) = (0x66u);
    /* 0040d23a  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d240u); DISPATCH_CALL(c, _ct); }
    /* 0040d240  lea ecx, [ebp - 0x418] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbe8u));
    /* 0040d246  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040d24a  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d250u); DISPATCH_CALL(c, _ct); }
    /* 0040d250  lea ecx, [ebp - 0x114] */
    c->ecx = (uint32_t)((c->ebp+0xfffffeecu));
    /* 0040d256  mov byte ptr [ebp - 0x8c], 0x2b */
    MR8(c->ebp+0xffffff74u) = (0x2bu);
    /* 0040d25d  call 0x413a7b */
    PUSH32(0x40d262u); sub_00413a7b(c);
    /* 0040d262  mov dword ptr [ebp - 0x110], eax */
    MR32(c->ebp+0xfffffef0u) = (c->eax);
    /* 0040d268  mov dword ptr [ebp - 0x10c], edi */
    MR32(c->ebp+0xfffffef4u) = (c->edi);
    /* 0040d26e  lea eax, [ebp - 0x114] */
    c->eax = (uint32_t)((c->ebp+0xfffffeecu));
    /* 0040d274  push eax */
    PUSH32(c->eax);
    /* 0040d275  lea eax, [ebp + 0x54] */
    c->eax = (uint32_t)((c->ebp+0x54u));
    /* 0040d278  push eax */
    PUSH32(c->eax);
    /* 0040d279  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040d27f  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d283  call 0x48cb07 */
    PUSH32(0x40d288u); sub_0048cb07(c);
    /* 0040d288  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040d28a  je 0x40edcb */
    if(CC_E) goto L_0040edcb;
    goto L_0040d290;
L_0040d290:; /* --- block --- */
    /* 0040d290  mov ecx, dword ptr [ebp - 0x110] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffef0u));
    /* 0040d296  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d298  mov dword ptr [ebp - 0xe4], eax */
    MR32(c->ebp+0xffffff1cu) = (c->eax);
    /* 0040d29e  cmp eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d2a0  je 0x40edcb */
    if(CC_E) goto L_0040edcb;
    goto L_0040d2a6;
L_0040d2a6:; /* --- block --- */
    /* 0040d2a6  mov ebx, dword ptr [0x12b95ac] */
    c->ebx = (uint32_t)(MR32(0x12b95acu));
    /* 0040d2ac  mov edi, dword ptr [0x12b98c0] */
    c->edi = (uint32_t)(MR32(0x12b98c0u));
    /* 0040d2b2  mov esi, dword ptr [ebp - 0xe4] */
    c->esi = (uint32_t)(MR32(c->ebp+0xffffff1cu));
    /* 0040d2b8  mov eax, dword ptr [esi + 8] */
    c->eax = (uint32_t)(MR32(c->esi+0x8u));
    /* 0040d2bb  add esi, 0xc */
    { uint32_t _a=c->esi,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->esi = (uint32_t)(_r); }
    /* 0040d2be  cmp eax, 0x5f */
    { uint32_t _a=c->eax,_b=0x5fu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d2c1  ja 0x40edaf */
    if(CC_A) goto L_0040edaf;
    goto L_0040d2c7;
L_0040d2b2:; /* --- block --- */
    /* 0040d2b2  mov esi, dword ptr [ebp - 0xe4] */
    c->esi = (uint32_t)(MR32(c->ebp+0xffffff1cu));
    /* 0040d2b8  mov eax, dword ptr [esi + 8] */
    c->eax = (uint32_t)(MR32(c->esi+0x8u));
    /* 0040d2bb  add esi, 0xc */
    { uint32_t _a=c->esi,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->esi = (uint32_t)(_r); }
    /* 0040d2be  cmp eax, 0x5f */
    { uint32_t _a=c->eax,_b=0x5fu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d2c1  ja 0x40edaf */
    if(CC_A) goto L_0040edaf;
    goto L_0040d2c7;
L_0040d2c7:; /* --- block --- */
    /* 0040d2c7  jmp dword ptr [eax*4 + 0x40f69b] */
    switch (c->eax) {   /* jump table 0x40f69b */
    case 0u: if (MR32(0x40f69bu) == 0x40d2ceu) goto L_0040d2ce; break;
    case 1u: if (MR32(0x40f69fu) == 0x40d2e5u) goto L_0040d2e5; break;
    case 2u: if (MR32(0x40f6a3u) == 0x40d340u) goto L_0040d340; break;
    case 3u: if (MR32(0x40f6a7u) == 0x40d3d5u) goto L_0040d3d5; break;
    case 4u: if (MR32(0x40f6abu) == 0x40e483u) goto L_0040e483; break;
    case 5u: if (MR32(0x40f6afu) == 0x40d3a2u) goto L_0040d3a2; break;
    case 6u: if (MR32(0x40f6b3u) == 0x40d3f0u) goto L_0040d3f0; break;
    case 7u: if (MR32(0x40f6b7u) == 0x40d3fbu) goto L_0040d3fb; break;
    case 8u: if (MR32(0x40f6bbu) == 0x40d439u) goto L_0040d439; break;
    case 9u: if (MR32(0x40f6bfu) == 0x40d48du) goto L_0040d48d; break;
    case 10u: if (MR32(0x40f6c3u) == 0x40d4abu) goto L_0040d4ab; break;
    case 11u: if (MR32(0x40f6c7u) == 0x40d4c9u) goto L_0040d4c9; break;
    case 12u: if (MR32(0x40f6cbu) == 0x40d4e4u) goto L_0040d4e4; break;
    case 13u: if (MR32(0x40f6cfu) == 0x40d518u) goto L_0040d518; break;
    case 14u: if (MR32(0x40f6d3u) == 0x40d53au) goto L_0040d53a; break;
    case 15u: if (MR32(0x40f6d7u) == 0x40d5cbu) goto L_0040d5cb; break;
    case 16u: if (MR32(0x40f6dbu) == 0x40d65cu) goto L_0040d65c; break;
    case 17u: if (MR32(0x40f6dfu) == 0x40d73au) goto L_0040d73a; break;
    case 18u: if (MR32(0x40f6e3u) == 0x40d6aeu) goto L_0040d6ae; break;
    case 19u: if (MR32(0x40f6e7u) == 0x40d78bu) goto L_0040d78b; break;
    case 20u: if (MR32(0x40f6ebu) == 0x40d7f1u) goto L_0040d7f1; break;
    case 21u: if (MR32(0x40f6efu) == 0x40d824u) goto L_0040d824; break;
    case 22u: if (MR32(0x40f6f3u) == 0x40d944u) goto L_0040d944; break;
    case 23u: if (MR32(0x40f6f7u) == 0x40d982u) goto L_0040d982; break;
    case 24u: if (MR32(0x40f6fbu) == 0x40d9c0u) goto L_0040d9c0; break;
    case 25u: if (MR32(0x40f6ffu) == 0x40d849u) goto L_0040d849; break;
    case 26u: if (MR32(0x40f703u) == 0x40d89bu) goto L_0040d89b; break;
    case 27u: if (MR32(0x40f707u) == 0x40d8edu) goto L_0040d8ed; break;
    case 28u: if (MR32(0x40f70bu) == 0x40da1bu) goto L_0040da1b; break;
    case 29u: if (MR32(0x40f70fu) == 0x40da6du) goto L_0040da6d; break;
    case 30u: if (MR32(0x40f713u) == 0x40db0cu) goto L_0040db0c; break;
    case 31u: if (MR32(0x40f717u) == 0x40db46u) goto L_0040db46; break;
    case 32u: if (MR32(0x40f71bu) == 0x40db6bu) goto L_0040db6b; break;
    case 33u: if (MR32(0x40f71fu) == 0x40db7fu) goto L_0040db7f; break;
    case 34u: if (MR32(0x40f723u) == 0x40dba9u) goto L_0040dba9; break;
    case 35u: if (MR32(0x40f727u) == 0x40dbf5u) goto L_0040dbf5; break;
    case 36u: if (MR32(0x40f72bu) == 0x40dc41u) goto L_0040dc41; break;
    case 37u: if (MR32(0x40f72fu) == 0x40dc68u) goto L_0040dc68; break;
    case 38u: if (MR32(0x40f733u) == 0x40dcb3u) goto L_0040dcb3; break;
    case 39u: if (MR32(0x40f737u) == 0x40dcedu) goto L_0040dced; break;
    case 40u: if (MR32(0x40f73bu) == 0x40dd1eu) goto L_0040dd1e; break;
    case 41u: if (MR32(0x40f73fu) == 0x40dd39u) goto L_0040dd39; break;
    case 42u: if (MR32(0x40f743u) == 0x40dddbu) goto L_0040dddb; break;
    case 43u: if (MR32(0x40f747u) == 0x40dd79u) goto L_0040dd79; break;
    case 44u: if (MR32(0x40f74bu) == 0x40d45au) goto L_0040d45a; break;
    case 45u: if (MR32(0x40f74fu) == 0x40dd58u) goto L_0040dd58; break;
    case 46u: if (MR32(0x40f753u) == 0x40edafu) goto L_0040edaf; break;
    case 47u: if (MR32(0x40f757u) == 0x40de8fu) goto L_0040de8f; break;
    case 48u: if (MR32(0x40f75bu) == 0x40de9eu) goto L_0040de9e; break;
    case 49u: if (MR32(0x40f75fu) == 0x40deadu) goto L_0040dead; break;
    case 50u: if (MR32(0x40f763u) == 0x40e008u) goto L_0040e008; break;
    case 51u: if (MR32(0x40f767u) == 0x40e059u) goto L_0040e059; break;
    case 52u: if (MR32(0x40f76bu) == 0x40eeedu) goto L_0040eeed; break;
    case 53u: if (MR32(0x40f76fu) == 0x40eeedu) goto L_0040eeed; break;
    case 54u: if (MR32(0x40f773u) == 0x40df3du) goto L_0040df3d; break;
    case 55u: if (MR32(0x40f777u) == 0x40dfb7u) goto L_0040dfb7; break;
    case 56u: if (MR32(0x40f77bu) == 0x40d7beu) goto L_0040d7be; break;
    case 57u: if (MR32(0x40f77fu) == 0x40e08cu) goto L_0040e08c; break;
    case 58u: if (MR32(0x40f783u) == 0x40e0ddu) goto L_0040e0dd; break;
    case 59u: if (MR32(0x40f787u) == 0x40e102u) goto L_0040e102; break;
    case 60u: if (MR32(0x40f78bu) == 0x40d353u) goto L_0040d353; break;
    case 61u: if (MR32(0x40f78fu) == 0x40d406u) goto L_0040d406; break;
    case 62u: if (MR32(0x40f793u) == 0x40e154u) goto L_0040e154; break;
    case 63u: if (MR32(0x40f797u) == 0x40e18eu) goto L_0040e18e; break;
    case 64u: if (MR32(0x40f79bu) == 0x40e1c1u) goto L_0040e1c1; break;
    case 65u: if (MR32(0x40f79fu) == 0x40e219u) goto L_0040e219; break;
    case 66u: if (MR32(0x40f7a3u) == 0x40e271u) goto L_0040e271; break;
    case 67u: if (MR32(0x40f7a7u) == 0x40e2bdu) goto L_0040e2bd; break;
    case 68u: if (MR32(0x40f7abu) == 0x40e325u) goto L_0040e325; break;
    case 69u: if (MR32(0x40f7afu) == 0x40e376u) goto L_0040e376; break;
    case 70u: if (MR32(0x40f7b3u) == 0x40e3c7u) goto L_0040e3c7; break;
    case 71u: if (MR32(0x40f7b7u) == 0x40e418u) goto L_0040e418; break;
    case 72u: if (MR32(0x40f7bbu) == 0x40e44bu) goto L_0040e44b; break;
    case 73u: if (MR32(0x40f7bfu) == 0x40e48eu) goto L_0040e48e; break;
    case 74u: if (MR32(0x40f7c3u) == 0x40e4c1u) goto L_0040e4c1; break;
    case 75u: if (MR32(0x40f7c7u) == 0x40e4f4u) goto L_0040e4f4; break;
    case 76u: if (MR32(0x40f7cbu) == 0x40e545u) goto L_0040e545; break;
    case 77u: if (MR32(0x40f7cfu) == 0x40e813u) goto L_0040e813; break;
    case 78u: if (MR32(0x40f7d3u) == 0x40e90du) goto L_0040e90d; break;
    case 79u: if (MR32(0x40f7d7u) == 0x40e940u) goto L_0040e940; break;
    case 80u: if (MR32(0x40f7dbu) == 0x40e9e8u) goto L_0040e9e8; break;
    case 81u: if (MR32(0x40f7dfu) == 0x40e997u) goto L_0040e997; break;
    case 82u: if (MR32(0x40f7e3u) == 0x40edafu) goto L_0040edaf; break;
    case 83u: if (MR32(0x40f7e7u) == 0x40ea8au) goto L_0040ea8a; break;
    case 84u: if (MR32(0x40f7ebu) == 0x40eadbu) goto L_0040eadb; break;
    case 85u: if (MR32(0x40f7efu) == 0x40eb43u) goto L_0040eb43; break;
    case 86u: if (MR32(0x40f7f3u) == 0x40eb94u) goto L_0040eb94; break;
    case 87u: if (MR32(0x40f7f7u) == 0x40ec06u) goto L_0040ec06; break;
    case 88u: if (MR32(0x40f7fbu) == 0x40df7du) goto L_0040df7d; break;
    case 89u: if (MR32(0x40f7ffu) == 0x40ec97u) goto L_0040ec97; break;
    case 90u: if (MR32(0x40f803u) == 0x40eccau) goto L_0040ecca; break;
    case 91u: if (MR32(0x40f807u) == 0x40ecfdu) goto L_0040ecfd; break;
    case 92u: if (MR32(0x40f80bu) == 0x40ea39u) goto L_0040ea39; break;
    case 93u: if (MR32(0x40f80fu) == 0x40ed4fu) goto L_0040ed4f; break;
    case 94u: if (MR32(0x40f813u) == 0x40eda0u) goto L_0040eda0; break;
    case 95u: if (MR32(0x40f817u) == 0x40eda4u) goto L_0040eda4; break;
    }
    DISPATCH_TAIL(c, MR32(c->eax*4+0x40f69bu));   /* indirect tail call */
L_0040d2ce:; /* --- block --- */
    /* 0040d2ce  push 0xd278ac */
    PUSH32(0xd278acu);
    /* 0040d2d3  push esi */
    PUSH32(c->esi);
    /* 0040d2d4  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40d2d6u); DISPATCH_CALL(c, _ct); }
    /* 0040d2d6  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0040d2d8  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d2d9  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040d2dc  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d2dd  mov byte ptr [ebp - 0xf], al */
    MR8(c->ebp+0xfffffff1u) = ((uint8_t)c->eax);
    /* 0040d2e0  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d2e5:; /* --- block --- */
    /* 0040d2e5  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d2e9  jb 0x40d2f0 */
    if(CC_B) goto L_0040d2f0;
    goto L_0040d2eb;
L_0040d2eb:; /* --- block --- */
    /* 0040d2eb  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d2ee  jmp 0x40d2f3 */
    goto L_0040d2f3;
L_0040d2f0:; /* --- block --- */
    /* 0040d2f0  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d2f3  push esi */
    PUSH32(c->esi);
    /* 0040d2f4  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d2f6u); DISPATCH_CALL(c, _ct); }
    /* 0040d2f6  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040d2f8  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040d2fb  lea ecx, [ebp - 0x418] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbe8u));
    /* 0040d301  mov byte ptr [ebp - 0x5d], al */
    MR8(c->ebp+0xffffffa3u) = ((uint8_t)c->eax);
    /* 0040d304  mov dword ptr [esp], 0xd2790c */
    MR32(c->esp) = (0xd2790cu);
    /* 0040d30b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d311u); DISPATCH_CALL(c, _ct); }
    /* 0040d311  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d317  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d319  lea edx, [ebp - 0x5d] */
    c->edx = (uint32_t)((c->ebp+0xffffffa3u));
    /* 0040d31c  push edx */
    PUSH32(c->edx);
    /* 0040d31d  lea edx, [ebp - 0x418] */
    c->edx = (uint32_t)((c->ebp+0xfffffbe8u));
    /* 0040d323  push edx */
    PUSH32(c->edx);
    /* 0040d324  mov byte ptr [ebp - 4], 0x6c */
    MR8(c->ebp+0xfffffffcu) = (0x6cu);
    /* 0040d328  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d32bu); DISPATCH_CALL(c, _ct); }
    /* 0040d32b  lea ecx, [ebp - 0x418] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbe8u));
    /* 0040d331  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d335  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d33bu); DISPATCH_CALL(c, _ct); }
    /* 0040d33b  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d2f3:; /* --- block --- */
    /* 0040d2f3  push esi */
    PUSH32(c->esi);
    /* 0040d2f4  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d2f6u); DISPATCH_CALL(c, _ct); }
    /* 0040d2f6  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040d2f8  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040d2fb  lea ecx, [ebp - 0x418] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbe8u));
    /* 0040d301  mov byte ptr [ebp - 0x5d], al */
    MR8(c->ebp+0xffffffa3u) = ((uint8_t)c->eax);
    /* 0040d304  mov dword ptr [esp], 0xd2790c */
    MR32(c->esp) = (0xd2790cu);
    /* 0040d30b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d311u); DISPATCH_CALL(c, _ct); }
    /* 0040d311  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d317  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d319  lea edx, [ebp - 0x5d] */
    c->edx = (uint32_t)((c->ebp+0xffffffa3u));
    /* 0040d31c  push edx */
    PUSH32(c->edx);
    /* 0040d31d  lea edx, [ebp - 0x418] */
    c->edx = (uint32_t)((c->ebp+0xfffffbe8u));
    /* 0040d323  push edx */
    PUSH32(c->edx);
    /* 0040d324  mov byte ptr [ebp - 4], 0x6c */
    MR8(c->ebp+0xfffffffcu) = (0x6cu);
    /* 0040d328  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d32bu); DISPATCH_CALL(c, _ct); }
    /* 0040d32b  lea ecx, [ebp - 0x418] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbe8u));
    /* 0040d331  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d335  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d33bu); DISPATCH_CALL(c, _ct); }
    /* 0040d33b  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d331:; /* --- block --- */
    /* 0040d331  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d335  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d33bu); DISPATCH_CALL(c, _ct); }
    /* 0040d33b  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d340:; /* --- block --- */
    /* 0040d340  mov byte ptr [ebp - 0xd], 0 */
    MR8(c->ebp+0xfffffff3u) = (0x0u);
    /* 0040d344  lea ecx, [ebp + 0x1c] */
    c->ecx = (uint32_t)((c->ebp+0x1cu));
    /* 0040d347  push esi */
    PUSH32(c->esi);
    /* 0040d348  call dword ptr [0x12b9520] */
    { uint32_t _ct = MR32(0x12b9520u); PUSH32(0x40d34eu); DISPATCH_CALL(c, _ct); }
    /* 0040d34e  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d347:; /* --- block --- */
    /* 0040d347  push esi */
    PUSH32(c->esi);
    /* 0040d348  call dword ptr [0x12b9520] */
    { uint32_t _ct = MR32(0x12b9520u); PUSH32(0x40d34eu); DISPATCH_CALL(c, _ct); }
    /* 0040d34e  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d353:; /* --- block --- */
    /* 0040d353  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d357  jb 0x40d35e */
    if(CC_B) goto L_0040d35e;
    goto L_0040d359;
L_0040d359:; /* --- block --- */
    /* 0040d359  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d35c  jmp 0x40d361 */
    goto L_0040d361;
L_0040d35e:; /* --- block --- */
    /* 0040d35e  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d361  push esi */
    PUSH32(c->esi);
    /* 0040d362  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d364u); DISPATCH_CALL(c, _ct); }
    /* 0040d364  lea ecx, [ebp - 0x300] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d36a  mov dword ptr [ebp - 0x120], eax */
    MR32(c->ebp+0xfffffee0u) = (c->eax);
    /* 0040d370  mov dword ptr [esp], 0xd27928 */
    MR32(c->esp) = (0xd27928u);
    /* 0040d377  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d37du); DISPATCH_CALL(c, _ct); }
    /* 0040d37d  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d383  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d385  lea edx, [ebp - 0x120] */
    c->edx = (uint32_t)((c->ebp+0xfffffee0u));
    /* 0040d38b  push edx */
    PUSH32(c->edx);
    /* 0040d38c  lea edx, [ebp - 0x300] */
    c->edx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d392  push edx */
    PUSH32(c->edx);
    /* 0040d393  mov byte ptr [ebp - 4], 0x6d */
    MR8(c->ebp+0xfffffffcu) = (0x6du);
    /* 0040d397  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d39au); DISPATCH_CALL(c, _ct); }
    /* 0040d39a  lea ecx, [ebp - 0x300] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d3a0  jmp 0x40d331 */
    goto L_0040d331;
L_0040d361:; /* --- block --- */
    /* 0040d361  push esi */
    PUSH32(c->esi);
    /* 0040d362  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d364u); DISPATCH_CALL(c, _ct); }
    /* 0040d364  lea ecx, [ebp - 0x300] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d36a  mov dword ptr [ebp - 0x120], eax */
    MR32(c->ebp+0xfffffee0u) = (c->eax);
    /* 0040d370  mov dword ptr [esp], 0xd27928 */
    MR32(c->esp) = (0xd27928u);
    /* 0040d377  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d37du); DISPATCH_CALL(c, _ct); }
    /* 0040d37d  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d383  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d385  lea edx, [ebp - 0x120] */
    c->edx = (uint32_t)((c->ebp+0xfffffee0u));
    /* 0040d38b  push edx */
    PUSH32(c->edx);
    /* 0040d38c  lea edx, [ebp - 0x300] */
    c->edx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d392  push edx */
    PUSH32(c->edx);
    /* 0040d393  mov byte ptr [ebp - 4], 0x6d */
    MR8(c->ebp+0xfffffffcu) = (0x6du);
    /* 0040d397  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d39au); DISPATCH_CALL(c, _ct); }
    /* 0040d39a  lea ecx, [ebp - 0x300] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd00u));
    /* 0040d3a0  jmp 0x40d331 */
    goto L_0040d331;
L_0040d3a2:; /* --- block --- */
    /* 0040d3a2  push 0xd27930 */
    PUSH32(0xd27930u);
    /* 0040d3a7  lea ecx, [ebp - 0x2c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd38u));
    /* 0040d3ad  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d3b3u); DISPATCH_CALL(c, _ct); }
    /* 0040d3b3  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d3b9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d3bb  push esi */
    PUSH32(c->esi);
    /* 0040d3bc  lea edx, [ebp - 0x2c8] */
    c->edx = (uint32_t)((c->ebp+0xfffffd38u));
    /* 0040d3c2  push edx */
    PUSH32(c->edx);
    /* 0040d3c3  mov byte ptr [ebp - 4], 0x6e */
    MR8(c->ebp+0xfffffffcu) = (0x6eu);
    /* 0040d3c7  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40d3cau); DISPATCH_CALL(c, _ct); }
    /* 0040d3ca  lea ecx, [ebp - 0x2c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd38u));
    /* 0040d3d0  jmp 0x40d331 */
    goto L_0040d331;
L_0040d3d5:; /* --- block --- */
    /* 0040d3d5  push 0xd2793c */
    PUSH32(0xd2793cu);
    /* 0040d3da  push esi */
    PUSH32(c->esi);
    /* 0040d3db  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40d3ddu); DISPATCH_CALL(c, _ct); }
    /* 0040d3dd  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d3de  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d3df  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0040d3e1  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040d3e7;
L_0040d3e7:; /* --- block --- */
    /* 0040d3e7  mov byte ptr [ebp - 0xd], 1 */
    MR8(c->ebp+0xfffffff3u) = (0x1u);
    /* 0040d3eb  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d3f0:; /* --- block --- */
    /* 0040d3f0  mov ecx, dword ptr [0x1174d94] */
    c->ecx = (uint32_t)(MR32(0x1174d94u));
    /* 0040d3f6  jmp 0x40d347 */
    goto L_0040d347;
L_0040d3fb:; /* --- block --- */
    /* 0040d3fb  mov ecx, dword ptr [0x117656c] */
    c->ecx = (uint32_t)(MR32(0x117656cu));
    /* 0040d401  jmp 0x40d347 */
    goto L_0040d347;
L_0040d406:; /* --- block --- */
    /* 0040d406  push 0xd27940 */
    PUSH32(0xd27940u);
    /* 0040d40b  lea ecx, [ebp - 0x290] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd70u));
    /* 0040d411  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d417u); DISPATCH_CALL(c, _ct); }
    /* 0040d417  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d41d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d41f  push esi */
    PUSH32(c->esi);
    /* 0040d420  lea edx, [ebp - 0x290] */
    c->edx = (uint32_t)((c->ebp+0xfffffd70u));
    /* 0040d426  push edx */
    PUSH32(c->edx);
    /* 0040d427  mov byte ptr [ebp - 4], 0x6f */
    MR8(c->ebp+0xfffffffcu) = (0x6fu);
    /* 0040d42b  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40d42eu); DISPATCH_CALL(c, _ct); }
    /* 0040d42e  lea ecx, [ebp - 0x290] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd70u));
    /* 0040d434  jmp 0x40d331 */
    goto L_0040d331;
L_0040d439:; /* --- block --- */
    /* 0040d439  push 0x4000 */
    PUSH32(0x4000u);
    /* 0040d43e  call dword ptr [0x12b9300] */
    { uint32_t _ct = MR32(0x12b9300u); PUSH32(0x40d444u); DISPATCH_CALL(c, _ct); }
    /* 0040d444  push eax */
    PUSH32(c->eax);
    /* 0040d445  call dword ptr [0x12b92fc] */
    { uint32_t _ct = MR32(0x12b92fcu); PUSH32(0x40d44bu); DISPATCH_CALL(c, _ct); }
    /* 0040d44b  mov eax, dword ptr [ebp - 0x50] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffb0u));
    /* 0040d44e  mov byte ptr [eax + 0xa4], 1 */
    MR8(c->eax+0xa4u) = (0x1u);
    /* 0040d455  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d45a:; /* --- block --- */
    /* 0040d45a  push 0xd27954 */
    PUSH32(0xd27954u);
    /* 0040d45f  lea ecx, [ebp - 0x258] */
    c->ecx = (uint32_t)((c->ebp+0xfffffda8u));
    /* 0040d465  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d46bu); DISPATCH_CALL(c, _ct); }
    /* 0040d46b  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d471  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d473  push esi */
    PUSH32(c->esi);
    /* 0040d474  lea edx, [ebp - 0x258] */
    c->edx = (uint32_t)((c->ebp+0xfffffda8u));
    /* 0040d47a  push edx */
    PUSH32(c->edx);
    /* 0040d47b  mov byte ptr [ebp - 4], 0x70 */
    MR8(c->ebp+0xfffffffcu) = (0x70u);
    /* 0040d47f  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40d482u); DISPATCH_CALL(c, _ct); }
    /* 0040d482  lea ecx, [ebp - 0x258] */
    c->ecx = (uint32_t)((c->ebp+0xfffffda8u));
    /* 0040d488  jmp 0x40d331 */
    goto L_0040d331;
L_0040d48d:; /* --- block --- */
    /* 0040d48d  push 0xd26182 */
    PUSH32(0xd26182u);
    /* 0040d492  push esi */
    PUSH32(c->esi);
    /* 0040d493  call dword ptr [0x12b95cc] */
    { uint32_t _ct = MR32(0x12b95ccu); PUSH32(0x40d499u); DISPATCH_CALL(c, _ct); }
    /* 0040d499  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d49a  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d49b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040d49d  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040d4a3;
L_0040d4a3:; /* --- block --- */
    /* 0040d4a3  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 0040d4a6  jmp 0x40d347 */
    goto L_0040d347;
L_0040d4ab:; /* --- block --- */
    /* 0040d4ab  push 0xd26183 */
    PUSH32(0xd26183u);
    /* 0040d4b0  push esi */
    PUSH32(c->esi);
    /* 0040d4b1  call dword ptr [0x12b95cc] */
    { uint32_t _ct = MR32(0x12b95ccu); PUSH32(0x40d4b7u); DISPATCH_CALL(c, _ct); }
    /* 0040d4b7  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d4b8  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d4b9  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040d4bb  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040d4c1;
L_0040d4c1:; /* --- block --- */
    /* 0040d4c1  lea ecx, [ebp + 0x38] */
    c->ecx = (uint32_t)((c->ebp+0x38u));
    /* 0040d4c4  jmp 0x40d347 */
    goto L_0040d347;
L_0040d4c9:; /* --- block --- */
    /* 0040d4c9  push 0xd27964 */
    PUSH32(0xd27964u);
    /* 0040d4ce  push esi */
    PUSH32(c->esi);
    /* 0040d4cf  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40d4d1u); DISPATCH_CALL(c, _ct); }
    /* 0040d4d1  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d4d2  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d4d3  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0040d4d5  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040d4db;
L_0040d4db:; /* --- block --- */
    /* 0040d4db  mov byte ptr [ebp - 0x11], 1 */
    MR8(c->ebp+0xffffffefu) = (0x1u);
    /* 0040d4df  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d4e4:; /* --- block --- */
    /* 0040d4e4  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d4e7  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d4e9  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040d4ec  push esi */
    PUSH32(c->esi);
    /* 0040d4ed  call dword ptr [0x12b9540] */
    { uint32_t _ct = MR32(0x12b9540u); PUSH32(0x40d4f3u); DISPATCH_CALL(c, _ct); }
    /* 0040d4f3  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d4f6  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d4f8  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040d4fb  mov byte ptr [ebp - 4], 0x71 */
    MR8(c->ebp+0xfffffffcu) = (0x71u);
    /* 0040d4ff  push 0xd27968 */
    PUSH32(0xd27968u);
    /* 0040d504  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d50au); DISPATCH_CALL(c, _ct); }
    /* 0040d50a  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d50e  call 0x44de9b */
    PUSH32(0x40d513u); sub_0044de9b(c);
    /* 0040d513  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d504:; /* --- block --- */
    /* 0040d504  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d50au); DISPATCH_CALL(c, _ct); }
    /* 0040d50a  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d50e  call 0x44de9b */
    PUSH32(0x40d513u); sub_0044de9b(c);
    /* 0040d513  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d518:; /* --- block --- */
    /* 0040d518  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d51b  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d51d  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040d520  push esi */
    PUSH32(c->esi);
    /* 0040d521  call dword ptr [0x12b9540] */
    { uint32_t _ct = MR32(0x12b9540u); PUSH32(0x40d527u); DISPATCH_CALL(c, _ct); }
    /* 0040d527  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d52a  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d52c  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040d52f  mov byte ptr [ebp - 4], 0x72 */
    MR8(c->ebp+0xfffffffcu) = (0x72u);
    /* 0040d533  push 0xd27978 */
    PUSH32(0xd27978u);
    /* 0040d538  jmp 0x40d504 */
    goto L_0040d504;
L_0040d53a:; /* --- block --- */
    /* 0040d53a  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d53e  jb 0x40d545 */
    if(CC_B) goto L_0040d545;
    goto L_0040d540;
L_0040d540:; /* --- block --- */
    /* 0040d540  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d543  jmp 0x40d548 */
    goto L_0040d548;
L_0040d545:; /* --- block --- */
    /* 0040d545  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d548  push esi */
    PUSH32(c->esi);
    /* 0040d549  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d54bu); DISPATCH_CALL(c, _ct); }
    /* 0040d54b  lea ecx, [ebp - 0x220] */
    c->ecx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d551  mov dword ptr [ebp - 0x140], eax */
    MR32(c->ebp+0xfffffec0u) = (c->eax);
    /* 0040d557  mov dword ptr [esp], 0xd27988 */
    MR32(c->esp) = (0xd27988u);
    /* 0040d55e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d564u); DISPATCH_CALL(c, _ct); }
    /* 0040d564  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d56a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d56c  lea edx, [ebp - 0x140] */
    c->edx = (uint32_t)((c->ebp+0xfffffec0u));
    /* 0040d572  push edx */
    PUSH32(c->edx);
    /* 0040d573  lea edx, [ebp - 0x220] */
    c->edx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d579  push edx */
    PUSH32(c->edx);
    /* 0040d57a  mov byte ptr [ebp - 4], 0x73 */
    MR8(c->ebp+0xfffffffcu) = (0x73u);
    /* 0040d57e  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d581u); DISPATCH_CALL(c, _ct); }
    /* 0040d581  lea ecx, [ebp - 0x220] */
    c->ecx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d587  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d58b  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d591u); DISPATCH_CALL(c, _ct); }
    /* 0040d591  push 0xd27998 */
    PUSH32(0xd27998u);
    /* 0040d596  lea ecx, [ebp - 0x1e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040d59c  mov byte ptr [ebp - 0x5f], 1 */
    MR8(c->ebp+0xffffffa1u) = (0x1u);
    /* 0040d5a0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d5a6u); DISPATCH_CALL(c, _ct); }
    /* 0040d5a6  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d5ac  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d5ae  lea edx, [ebp - 0x5f] */
    c->edx = (uint32_t)((c->ebp+0xffffffa1u));
    /* 0040d5b1  push edx */
    PUSH32(c->edx);
    /* 0040d5b2  lea edx, [ebp - 0x1e8] */
    c->edx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040d5b8  push edx */
    PUSH32(c->edx);
    /* 0040d5b9  mov byte ptr [ebp - 4], 0x74 */
    MR8(c->ebp+0xfffffffcu) = (0x74u);
    /* 0040d5bd  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d5c0u); DISPATCH_CALL(c, _ct); }
    /* 0040d5c0  lea ecx, [ebp - 0x1e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040d5c6  jmp 0x40d331 */
    goto L_0040d331;
L_0040d548:; /* --- block --- */
    /* 0040d548  push esi */
    PUSH32(c->esi);
    /* 0040d549  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d54bu); DISPATCH_CALL(c, _ct); }
    /* 0040d54b  lea ecx, [ebp - 0x220] */
    c->ecx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d551  mov dword ptr [ebp - 0x140], eax */
    MR32(c->ebp+0xfffffec0u) = (c->eax);
    /* 0040d557  mov dword ptr [esp], 0xd27988 */
    MR32(c->esp) = (0xd27988u);
    /* 0040d55e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d564u); DISPATCH_CALL(c, _ct); }
    /* 0040d564  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d56a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d56c  lea edx, [ebp - 0x140] */
    c->edx = (uint32_t)((c->ebp+0xfffffec0u));
    /* 0040d572  push edx */
    PUSH32(c->edx);
    /* 0040d573  lea edx, [ebp - 0x220] */
    c->edx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d579  push edx */
    PUSH32(c->edx);
    /* 0040d57a  mov byte ptr [ebp - 4], 0x73 */
    MR8(c->ebp+0xfffffffcu) = (0x73u);
    /* 0040d57e  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d581u); DISPATCH_CALL(c, _ct); }
    /* 0040d581  lea ecx, [ebp - 0x220] */
    c->ecx = (uint32_t)((c->ebp+0xfffffde0u));
    /* 0040d587  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d58b  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d591u); DISPATCH_CALL(c, _ct); }
    /* 0040d591  push 0xd27998 */
    PUSH32(0xd27998u);
    /* 0040d596  lea ecx, [ebp - 0x1e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040d59c  mov byte ptr [ebp - 0x5f], 1 */
    MR8(c->ebp+0xffffffa1u) = (0x1u);
    /* 0040d5a0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d5a6u); DISPATCH_CALL(c, _ct); }
    /* 0040d5a6  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d5ac  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d5ae  lea edx, [ebp - 0x5f] */
    c->edx = (uint32_t)((c->ebp+0xffffffa1u));
    /* 0040d5b1  push edx */
    PUSH32(c->edx);
    /* 0040d5b2  lea edx, [ebp - 0x1e8] */
    c->edx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040d5b8  push edx */
    PUSH32(c->edx);
    /* 0040d5b9  mov byte ptr [ebp - 4], 0x74 */
    MR8(c->ebp+0xfffffffcu) = (0x74u);
    /* 0040d5bd  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d5c0u); DISPATCH_CALL(c, _ct); }
    /* 0040d5c0  lea ecx, [ebp - 0x1e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe18u));
    /* 0040d5c6  jmp 0x40d331 */
    goto L_0040d331;
L_0040d5cb:; /* --- block --- */
    /* 0040d5cb  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d5cf  jb 0x40d5d6 */
    if(CC_B) goto L_0040d5d6;
    goto L_0040d5d1;
L_0040d5d1:; /* --- block --- */
    /* 0040d5d1  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d5d4  jmp 0x40d5d9 */
    goto L_0040d5d9;
L_0040d5d6:; /* --- block --- */
    /* 0040d5d6  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d5d9  push esi */
    PUSH32(c->esi);
    /* 0040d5da  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d5dcu); DISPATCH_CALL(c, _ct); }
    /* 0040d5dc  lea ecx, [ebp - 0x1b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040d5e2  mov dword ptr [ebp - 0x118], eax */
    MR32(c->ebp+0xfffffee8u) = (c->eax);
    /* 0040d5e8  mov dword ptr [esp], 0xd279b0 */
    MR32(c->esp) = (0xd279b0u);
    /* 0040d5ef  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d5f5u); DISPATCH_CALL(c, _ct); }
    /* 0040d5f5  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d5fb  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d5fd  lea edx, [ebp - 0x118] */
    c->edx = (uint32_t)((c->ebp+0xfffffee8u));
    /* 0040d603  push edx */
    PUSH32(c->edx);
    /* 0040d604  lea edx, [ebp - 0x1b0] */
    c->edx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040d60a  push edx */
    PUSH32(c->edx);
    /* 0040d60b  mov byte ptr [ebp - 4], 0x75 */
    MR8(c->ebp+0xfffffffcu) = (0x75u);
    /* 0040d60f  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d612u); DISPATCH_CALL(c, _ct); }
    /* 0040d612  lea ecx, [ebp - 0x1b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040d618  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d61c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d622u); DISPATCH_CALL(c, _ct); }
    /* 0040d622  push 0xd279c0 */
    PUSH32(0xd279c0u);
    /* 0040d627  lea ecx, [ebp - 0x194] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040d62d  mov byte ptr [ebp - 0x7d], 1 */
    MR8(c->ebp+0xffffff83u) = (0x1u);
    /* 0040d631  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d637u); DISPATCH_CALL(c, _ct); }
    /* 0040d637  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d63d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d63f  lea edx, [ebp - 0x7d] */
    c->edx = (uint32_t)((c->ebp+0xffffff83u));
    /* 0040d642  push edx */
    PUSH32(c->edx);
    /* 0040d643  lea edx, [ebp - 0x194] */
    c->edx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040d649  push edx */
    PUSH32(c->edx);
    /* 0040d64a  mov byte ptr [ebp - 4], 0x76 */
    MR8(c->ebp+0xfffffffcu) = (0x76u);
    /* 0040d64e  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d651u); DISPATCH_CALL(c, _ct); }
    /* 0040d651  lea ecx, [ebp - 0x194] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040d657  jmp 0x40d331 */
    goto L_0040d331;
L_0040d5d9:; /* --- block --- */
    /* 0040d5d9  push esi */
    PUSH32(c->esi);
    /* 0040d5da  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d5dcu); DISPATCH_CALL(c, _ct); }
    /* 0040d5dc  lea ecx, [ebp - 0x1b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040d5e2  mov dword ptr [ebp - 0x118], eax */
    MR32(c->ebp+0xfffffee8u) = (c->eax);
    /* 0040d5e8  mov dword ptr [esp], 0xd279b0 */
    MR32(c->esp) = (0xd279b0u);
    /* 0040d5ef  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d5f5u); DISPATCH_CALL(c, _ct); }
    /* 0040d5f5  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d5fb  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d5fd  lea edx, [ebp - 0x118] */
    c->edx = (uint32_t)((c->ebp+0xfffffee8u));
    /* 0040d603  push edx */
    PUSH32(c->edx);
    /* 0040d604  lea edx, [ebp - 0x1b0] */
    c->edx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040d60a  push edx */
    PUSH32(c->edx);
    /* 0040d60b  mov byte ptr [ebp - 4], 0x75 */
    MR8(c->ebp+0xfffffffcu) = (0x75u);
    /* 0040d60f  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d612u); DISPATCH_CALL(c, _ct); }
    /* 0040d612  lea ecx, [ebp - 0x1b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe50u));
    /* 0040d618  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d61c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d622u); DISPATCH_CALL(c, _ct); }
    /* 0040d622  push 0xd279c0 */
    PUSH32(0xd279c0u);
    /* 0040d627  lea ecx, [ebp - 0x194] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040d62d  mov byte ptr [ebp - 0x7d], 1 */
    MR8(c->ebp+0xffffff83u) = (0x1u);
    /* 0040d631  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d637u); DISPATCH_CALL(c, _ct); }
    /* 0040d637  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d63d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d63f  lea edx, [ebp - 0x7d] */
    c->edx = (uint32_t)((c->ebp+0xffffff83u));
    /* 0040d642  push edx */
    PUSH32(c->edx);
    /* 0040d643  lea edx, [ebp - 0x194] */
    c->edx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040d649  push edx */
    PUSH32(c->edx);
    /* 0040d64a  mov byte ptr [ebp - 4], 0x76 */
    MR8(c->ebp+0xfffffffcu) = (0x76u);
    /* 0040d64e  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d651u); DISPATCH_CALL(c, _ct); }
    /* 0040d651  lea ecx, [ebp - 0x194] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe6cu));
    /* 0040d657  jmp 0x40d331 */
    goto L_0040d331;
L_0040d65c:; /* --- block --- */
    /* 0040d65c  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d660  jb 0x40d667 */
    if(CC_B) goto L_0040d667;
    goto L_0040d662;
L_0040d662:; /* --- block --- */
    /* 0040d662  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d665  jmp 0x40d66a */
    goto L_0040d66a;
L_0040d667:; /* --- block --- */
    /* 0040d667  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d66a  push esi */
    PUSH32(c->esi);
    /* 0040d66b  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d66du); DISPATCH_CALL(c, _ct); }
    /* 0040d66d  lea ecx, [ebp - 0x370] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040d673  mov dword ptr [ebp - 0x138], eax */
    MR32(c->ebp+0xfffffec8u) = (c->eax);
    /* 0040d679  mov dword ptr [esp], 0xd279d8 */
    MR32(c->esp) = (0xd279d8u);
    /* 0040d680  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d686u); DISPATCH_CALL(c, _ct); }
    /* 0040d686  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d68c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d68e  lea edx, [ebp - 0x138] */
    c->edx = (uint32_t)((c->ebp+0xfffffec8u));
    /* 0040d694  push edx */
    PUSH32(c->edx);
    /* 0040d695  lea edx, [ebp - 0x370] */
    c->edx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040d69b  push edx */
    PUSH32(c->edx);
    /* 0040d69c  mov byte ptr [ebp - 4], 0x77 */
    MR8(c->ebp+0xfffffffcu) = (0x77u);
    /* 0040d6a0  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d6a3u); DISPATCH_CALL(c, _ct); }
    /* 0040d6a3  lea ecx, [ebp - 0x370] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040d6a9  jmp 0x40d331 */
    goto L_0040d331;
L_0040d66a:; /* --- block --- */
    /* 0040d66a  push esi */
    PUSH32(c->esi);
    /* 0040d66b  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d66du); DISPATCH_CALL(c, _ct); }
    /* 0040d66d  lea ecx, [ebp - 0x370] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040d673  mov dword ptr [ebp - 0x138], eax */
    MR32(c->ebp+0xfffffec8u) = (c->eax);
    /* 0040d679  mov dword ptr [esp], 0xd279d8 */
    MR32(c->esp) = (0xd279d8u);
    /* 0040d680  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d686u); DISPATCH_CALL(c, _ct); }
    /* 0040d686  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d68c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d68e  lea edx, [ebp - 0x138] */
    c->edx = (uint32_t)((c->ebp+0xfffffec8u));
    /* 0040d694  push edx */
    PUSH32(c->edx);
    /* 0040d695  lea edx, [ebp - 0x370] */
    c->edx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040d69b  push edx */
    PUSH32(c->edx);
    /* 0040d69c  mov byte ptr [ebp - 4], 0x77 */
    MR8(c->ebp+0xfffffffcu) = (0x77u);
    /* 0040d6a0  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d6a3u); DISPATCH_CALL(c, _ct); }
    /* 0040d6a3  lea ecx, [ebp - 0x370] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc90u));
    /* 0040d6a9  jmp 0x40d331 */
    goto L_0040d331;
L_0040d6ae:; /* --- block --- */
    /* 0040d6ae  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d6b2  jb 0x40d6b9 */
    if(CC_B) goto L_0040d6b9;
    goto L_0040d6b4;
L_0040d6b4:; /* --- block --- */
    /* 0040d6b4  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d6b7  jmp 0x40d6bc */
    goto L_0040d6bc;
L_0040d6b9:; /* --- block --- */
    /* 0040d6b9  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d6bc  push esi */
    PUSH32(c->esi);
    /* 0040d6bd  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d6bfu); DISPATCH_CALL(c, _ct); }
    /* 0040d6bf  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040d6c1  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040d6c4  lea ecx, [ebp - 0x2ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040d6ca  mov byte ptr [ebp - 0x12], al */
    MR8(c->ebp+0xffffffeeu) = ((uint8_t)c->eax);
    /* 0040d6cd  mov dword ptr [esp], 0xd279e4 */
    MR32(c->esp) = (0xd279e4u);
    /* 0040d6d4  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d6dau); DISPATCH_CALL(c, _ct); }
    /* 0040d6da  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d6e0  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d6e2  lea edx, [ebp - 0x12] */
    c->edx = (uint32_t)((c->ebp+0xffffffeeu));
    /* 0040d6e5  push edx */
    PUSH32(c->edx);
    /* 0040d6e6  lea edx, [ebp - 0x2ac] */
    c->edx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040d6ec  push edx */
    PUSH32(c->edx);
    /* 0040d6ed  mov byte ptr [ebp - 4], 0x78 */
    MR8(c->ebp+0xfffffffcu) = (0x78u);
    /* 0040d6f1  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d6f4u); DISPATCH_CALL(c, _ct); }
    /* 0040d6f4  lea ecx, [ebp - 0x2ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040d6fa  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d6fe  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d704u); DISPATCH_CALL(c, _ct); }
    /* 0040d704  push 0xd279f8 */
    PUSH32(0xd279f8u);
    /* 0040d709  lea ecx, [ebp - 0x178] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040d70f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d715u); DISPATCH_CALL(c, _ct); }
    /* 0040d715  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d71b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d71d  lea edx, [ebp - 0x12] */
    c->edx = (uint32_t)((c->ebp+0xffffffeeu));
    /* 0040d720  push edx */
    PUSH32(c->edx);
    /* 0040d721  lea edx, [ebp - 0x178] */
    c->edx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040d727  push edx */
    PUSH32(c->edx);
    /* 0040d728  mov byte ptr [ebp - 4], 0x79 */
    MR8(c->ebp+0xfffffffcu) = (0x79u);
    /* 0040d72c  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d72fu); DISPATCH_CALL(c, _ct); }
    /* 0040d72f  lea ecx, [ebp - 0x178] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040d735  jmp 0x40d331 */
    goto L_0040d331;
L_0040d6bc:; /* --- block --- */
    /* 0040d6bc  push esi */
    PUSH32(c->esi);
    /* 0040d6bd  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d6bfu); DISPATCH_CALL(c, _ct); }
    /* 0040d6bf  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040d6c1  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040d6c4  lea ecx, [ebp - 0x2ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040d6ca  mov byte ptr [ebp - 0x12], al */
    MR8(c->ebp+0xffffffeeu) = ((uint8_t)c->eax);
    /* 0040d6cd  mov dword ptr [esp], 0xd279e4 */
    MR32(c->esp) = (0xd279e4u);
    /* 0040d6d4  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d6dau); DISPATCH_CALL(c, _ct); }
    /* 0040d6da  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d6e0  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d6e2  lea edx, [ebp - 0x12] */
    c->edx = (uint32_t)((c->ebp+0xffffffeeu));
    /* 0040d6e5  push edx */
    PUSH32(c->edx);
    /* 0040d6e6  lea edx, [ebp - 0x2ac] */
    c->edx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040d6ec  push edx */
    PUSH32(c->edx);
    /* 0040d6ed  mov byte ptr [ebp - 4], 0x78 */
    MR8(c->ebp+0xfffffffcu) = (0x78u);
    /* 0040d6f1  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d6f4u); DISPATCH_CALL(c, _ct); }
    /* 0040d6f4  lea ecx, [ebp - 0x2ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd54u));
    /* 0040d6fa  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040d6fe  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40d704u); DISPATCH_CALL(c, _ct); }
    /* 0040d704  push 0xd279f8 */
    PUSH32(0xd279f8u);
    /* 0040d709  lea ecx, [ebp - 0x178] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040d70f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d715u); DISPATCH_CALL(c, _ct); }
    /* 0040d715  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d71b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d71d  lea edx, [ebp - 0x12] */
    c->edx = (uint32_t)((c->ebp+0xffffffeeu));
    /* 0040d720  push edx */
    PUSH32(c->edx);
    /* 0040d721  lea edx, [ebp - 0x178] */
    c->edx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040d727  push edx */
    PUSH32(c->edx);
    /* 0040d728  mov byte ptr [ebp - 4], 0x79 */
    MR8(c->ebp+0xfffffffcu) = (0x79u);
    /* 0040d72c  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d72fu); DISPATCH_CALL(c, _ct); }
    /* 0040d72f  lea ecx, [ebp - 0x178] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe88u));
    /* 0040d735  jmp 0x40d331 */
    goto L_0040d331;
L_0040d73a:; /* --- block --- */
    /* 0040d73a  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d73e  jb 0x40d745 */
    if(CC_B) goto L_0040d745;
    goto L_0040d740;
L_0040d740:; /* --- block --- */
    /* 0040d740  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d743  jmp 0x40d748 */
    goto L_0040d748;
L_0040d745:; /* --- block --- */
    /* 0040d745  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d748  push esi */
    PUSH32(c->esi);
    /* 0040d749  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d74bu); DISPATCH_CALL(c, _ct); }
    /* 0040d74b  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040d74d  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040d750  lea ecx, [ebp - 0x274] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040d756  mov byte ptr [ebp - 0x7f], al */
    MR8(c->ebp+0xffffff81u) = ((uint8_t)c->eax);
    /* 0040d759  mov dword ptr [esp], 0xd27a08 */
    MR32(c->esp) = (0xd27a08u);
    /* 0040d760  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d766u); DISPATCH_CALL(c, _ct); }
    /* 0040d766  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d76c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d76e  lea edx, [ebp - 0x7f] */
    c->edx = (uint32_t)((c->ebp+0xffffff81u));
    /* 0040d771  push edx */
    PUSH32(c->edx);
    /* 0040d772  lea edx, [ebp - 0x274] */
    c->edx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040d778  push edx */
    PUSH32(c->edx);
    /* 0040d779  mov byte ptr [ebp - 4], 0x7a */
    MR8(c->ebp+0xfffffffcu) = (0x7au);
    /* 0040d77d  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d780u); DISPATCH_CALL(c, _ct); }
    /* 0040d780  lea ecx, [ebp - 0x274] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040d786  jmp 0x40d331 */
    goto L_0040d331;
L_0040d748:; /* --- block --- */
    /* 0040d748  push esi */
    PUSH32(c->esi);
    /* 0040d749  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d74bu); DISPATCH_CALL(c, _ct); }
    /* 0040d74b  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040d74d  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040d750  lea ecx, [ebp - 0x274] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040d756  mov byte ptr [ebp - 0x7f], al */
    MR8(c->ebp+0xffffff81u) = ((uint8_t)c->eax);
    /* 0040d759  mov dword ptr [esp], 0xd27a08 */
    MR32(c->esp) = (0xd27a08u);
    /* 0040d760  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d766u); DISPATCH_CALL(c, _ct); }
    /* 0040d766  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d76c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d76e  lea edx, [ebp - 0x7f] */
    c->edx = (uint32_t)((c->ebp+0xffffff81u));
    /* 0040d771  push edx */
    PUSH32(c->edx);
    /* 0040d772  lea edx, [ebp - 0x274] */
    c->edx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040d778  push edx */
    PUSH32(c->edx);
    /* 0040d779  mov byte ptr [ebp - 4], 0x7a */
    MR8(c->ebp+0xfffffffcu) = (0x7au);
    /* 0040d77d  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d780u); DISPATCH_CALL(c, _ct); }
    /* 0040d780  lea ecx, [ebp - 0x274] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd8cu));
    /* 0040d786  jmp 0x40d331 */
    goto L_0040d331;
L_0040d78b:; /* --- block --- */
    /* 0040d78b  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0040d78f  jb 0x40d796 */
    if(CC_B) goto L_0040d796;
    goto L_0040d791;
L_0040d791:; /* --- block --- */
    /* 0040d791  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d794  jmp 0x40d799 */
    goto L_0040d799;
L_0040d796:; /* --- block --- */
    /* 0040d796  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->esi = (uint32_t)(_r); }
    /* 0040d799  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d79c  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d79e  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040d7a1  push esi */
    PUSH32(c->esi);
    /* 0040d7a2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d7a8u); DISPATCH_CALL(c, _ct); }
    /* 0040d7a8  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d7ab  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d7ad  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040d7b0  mov byte ptr [ebp - 4], 0x7b */
    MR8(c->ebp+0xfffffffcu) = (0x7bu);
    /* 0040d7b4  push 0xd27a1c */
    PUSH32(0xd27a1cu);
    /* 0040d7b9  jmp 0x40d504 */
    goto L_0040d504;
L_0040d799:; /* --- block --- */
    /* 0040d799  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d79c  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d79e  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040d7a1  push esi */
    PUSH32(c->esi);
    /* 0040d7a2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d7a8u); DISPATCH_CALL(c, _ct); }
    /* 0040d7a8  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d7ab  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d7ad  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040d7b0  mov byte ptr [ebp - 4], 0x7b */
    MR8(c->ebp+0xfffffffcu) = (0x7bu);
    /* 0040d7b4  push 0xd27a1c */
    PUSH32(0xd27a1cu);
    /* 0040d7b9  jmp 0x40d504 */
    goto L_0040d504;
L_0040d7be:; /* --- block --- */
    /* 0040d7be  push 0xd27a28 */
    PUSH32(0xd27a28u);
    /* 0040d7c3  lea ecx, [ebp - 0x338] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcc8u));
    /* 0040d7c9  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d7cfu); DISPATCH_CALL(c, _ct); }
    /* 0040d7cf  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d7d5  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d7d7  push esi */
    PUSH32(c->esi);
    /* 0040d7d8  lea edx, [ebp - 0x338] */
    c->edx = (uint32_t)((c->ebp+0xfffffcc8u));
    /* 0040d7de  push edx */
    PUSH32(c->edx);
    /* 0040d7df  mov byte ptr [ebp - 4], 0x7c */
    MR8(c->ebp+0xfffffffcu) = (0x7cu);
    /* 0040d7e3  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40d7e6u); DISPATCH_CALL(c, _ct); }
    /* 0040d7e6  lea ecx, [ebp - 0x338] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcc8u));
    /* 0040d7ec  jmp 0x40d331 */
    goto L_0040d331;
L_0040d7f1:; /* --- block --- */
    /* 0040d7f1  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x01u); }
    /* 0040d7f5  jb 0x40d7fc */
    if(CC_B) goto L_0040d7fc;
    goto L_0040d7f7;
L_0040d7f7:; /* --- block --- */
    /* 0040d7f7  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d7fa  jmp 0x40d7ff */
    goto L_0040d7ff;
L_0040d7fc:; /* --- block --- */
    /* 0040d7fc  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->esi = (uint32_t)(_r); }
    /* 0040d7ff  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d802  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d804  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040d807  push esi */
    PUSH32(c->esi);
    /* 0040d808  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d80eu); DISPATCH_CALL(c, _ct); }
    /* 0040d80e  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d811  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d813  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040d816  mov byte ptr [ebp - 4], 0x7d */
    MR8(c->ebp+0xfffffffcu) = (0x7du);
    /* 0040d81a  push 0xd27a38 */
    PUSH32(0xd27a38u);
    /* 0040d81f  jmp 0x40d504 */
    goto L_0040d504;
L_0040d7ff:; /* --- block --- */
    /* 0040d7ff  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d802  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d804  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040d807  push esi */
    PUSH32(c->esi);
    /* 0040d808  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d80eu); DISPATCH_CALL(c, _ct); }
    /* 0040d80e  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d811  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d813  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040d816  mov byte ptr [ebp - 4], 0x7d */
    MR8(c->ebp+0xfffffffcu) = (0x7du);
    /* 0040d81a  push 0xd27a38 */
    PUSH32(0xd27a38u);
    /* 0040d81f  jmp 0x40d504 */
    goto L_0040d504;
L_0040d824:; /* --- block --- */
    /* 0040d824  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d827  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d829  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040d82c  push esi */
    PUSH32(c->esi);
    /* 0040d82d  call dword ptr [0x12b9540] */
    { uint32_t _ct = MR32(0x12b9540u); PUSH32(0x40d833u); DISPATCH_CALL(c, _ct); }
    /* 0040d833  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040d836  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040d838  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040d83b  mov byte ptr [ebp - 4], 0x7e */
    MR8(c->ebp+0xfffffffcu) = (0x7eu);
    /* 0040d83f  push 0xd27a4c */
    PUSH32(0xd27a4cu);
    /* 0040d844  jmp 0x40d504 */
    goto L_0040d504;
L_0040d849:; /* --- block --- */
    /* 0040d849  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d84d  jb 0x40d854 */
    if(CC_B) goto L_0040d854;
    goto L_0040d84f;
L_0040d84f:; /* --- block --- */
    /* 0040d84f  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d852  jmp 0x40d857 */
    goto L_0040d857;
L_0040d854:; /* --- block --- */
    /* 0040d854  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d857  push esi */
    PUSH32(c->esi);
    /* 0040d858  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d85au); DISPATCH_CALL(c, _ct); }
    /* 0040d85a  lea ecx, [ebp - 0x23c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040d860  mov dword ptr [ebp - 0x130], eax */
    MR32(c->ebp+0xfffffed0u) = (c->eax);
    /* 0040d866  mov dword ptr [esp], 0xd27a5c */
    MR32(c->esp) = (0xd27a5cu);
    /* 0040d86d  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d873u); DISPATCH_CALL(c, _ct); }
    /* 0040d873  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d879  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d87b  lea edx, [ebp - 0x130] */
    c->edx = (uint32_t)((c->ebp+0xfffffed0u));
    /* 0040d881  push edx */
    PUSH32(c->edx);
    /* 0040d882  lea edx, [ebp - 0x23c] */
    c->edx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040d888  push edx */
    PUSH32(c->edx);
    /* 0040d889  mov byte ptr [ebp - 4], 0x7f */
    MR8(c->ebp+0xfffffffcu) = (0x7fu);
    /* 0040d88d  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d890u); DISPATCH_CALL(c, _ct); }
    /* 0040d890  lea ecx, [ebp - 0x23c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040d896  jmp 0x40d331 */
    goto L_0040d331;
L_0040d857:; /* --- block --- */
    /* 0040d857  push esi */
    PUSH32(c->esi);
    /* 0040d858  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d85au); DISPATCH_CALL(c, _ct); }
    /* 0040d85a  lea ecx, [ebp - 0x23c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040d860  mov dword ptr [ebp - 0x130], eax */
    MR32(c->ebp+0xfffffed0u) = (c->eax);
    /* 0040d866  mov dword ptr [esp], 0xd27a5c */
    MR32(c->esp) = (0xd27a5cu);
    /* 0040d86d  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d873u); DISPATCH_CALL(c, _ct); }
    /* 0040d873  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d879  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d87b  lea edx, [ebp - 0x130] */
    c->edx = (uint32_t)((c->ebp+0xfffffed0u));
    /* 0040d881  push edx */
    PUSH32(c->edx);
    /* 0040d882  lea edx, [ebp - 0x23c] */
    c->edx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040d888  push edx */
    PUSH32(c->edx);
    /* 0040d889  mov byte ptr [ebp - 4], 0x7f */
    MR8(c->ebp+0xfffffffcu) = (0x7fu);
    /* 0040d88d  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d890u); DISPATCH_CALL(c, _ct); }
    /* 0040d890  lea ecx, [ebp - 0x23c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdc4u));
    /* 0040d896  jmp 0x40d331 */
    goto L_0040d331;
L_0040d89b:; /* --- block --- */
    /* 0040d89b  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d89f  jb 0x40d8a6 */
    if(CC_B) goto L_0040d8a6;
    goto L_0040d8a1;
L_0040d8a1:; /* --- block --- */
    /* 0040d8a1  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d8a4  jmp 0x40d8a9 */
    goto L_0040d8a9;
L_0040d8a6:; /* --- block --- */
    /* 0040d8a6  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d8a9  push esi */
    PUSH32(c->esi);
    /* 0040d8aa  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d8acu); DISPATCH_CALL(c, _ct); }
    /* 0040d8ac  lea ecx, [ebp - 0x31c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040d8b2  mov dword ptr [ebp - 0x11c], eax */
    MR32(c->ebp+0xfffffee4u) = (c->eax);
    /* 0040d8b8  mov dword ptr [esp], 0xd27a6c */
    MR32(c->esp) = (0xd27a6cu);
    /* 0040d8bf  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d8c5u); DISPATCH_CALL(c, _ct); }
    /* 0040d8c5  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d8cb  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d8cd  lea edx, [ebp - 0x11c] */
    c->edx = (uint32_t)((c->ebp+0xfffffee4u));
    /* 0040d8d3  push edx */
    PUSH32(c->edx);
    /* 0040d8d4  lea edx, [ebp - 0x31c] */
    c->edx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040d8da  push edx */
    PUSH32(c->edx);
    /* 0040d8db  mov byte ptr [ebp - 4], 0x80 */
    MR8(c->ebp+0xfffffffcu) = (0x80u);
    /* 0040d8df  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d8e2u); DISPATCH_CALL(c, _ct); }
    /* 0040d8e2  lea ecx, [ebp - 0x31c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040d8e8  jmp 0x40d331 */
    goto L_0040d331;
L_0040d8a9:; /* --- block --- */
    /* 0040d8a9  push esi */
    PUSH32(c->esi);
    /* 0040d8aa  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d8acu); DISPATCH_CALL(c, _ct); }
    /* 0040d8ac  lea ecx, [ebp - 0x31c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040d8b2  mov dword ptr [ebp - 0x11c], eax */
    MR32(c->ebp+0xfffffee4u) = (c->eax);
    /* 0040d8b8  mov dword ptr [esp], 0xd27a6c */
    MR32(c->esp) = (0xd27a6cu);
    /* 0040d8bf  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d8c5u); DISPATCH_CALL(c, _ct); }
    /* 0040d8c5  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d8cb  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d8cd  lea edx, [ebp - 0x11c] */
    c->edx = (uint32_t)((c->ebp+0xfffffee4u));
    /* 0040d8d3  push edx */
    PUSH32(c->edx);
    /* 0040d8d4  lea edx, [ebp - 0x31c] */
    c->edx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040d8da  push edx */
    PUSH32(c->edx);
    /* 0040d8db  mov byte ptr [ebp - 4], 0x80 */
    MR8(c->ebp+0xfffffffcu) = (0x80u);
    /* 0040d8df  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40d8e2u); DISPATCH_CALL(c, _ct); }
    /* 0040d8e2  lea ecx, [ebp - 0x31c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffce4u));
    /* 0040d8e8  jmp 0x40d331 */
    goto L_0040d331;
L_0040d8ed:; /* --- block --- */
    /* 0040d8ed  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040d8f1  jb 0x40d8f8 */
    if(CC_B) goto L_0040d8f8;
    goto L_0040d8f3;
L_0040d8f3:; /* --- block --- */
    /* 0040d8f3  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040d8f6  jmp 0x40d8fb */
    goto L_0040d8fb;
L_0040d8f8:; /* --- block --- */
    /* 0040d8f8  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040d8fb  push esi */
    PUSH32(c->esi);
    /* 0040d8fc  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d8feu); DISPATCH_CALL(c, _ct); }
    /* 0040d8fe  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040d900  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040d903  lea ecx, [ebp - 0x204] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040d909  mov byte ptr [ebp - 0x81], al */
    MR8(c->ebp+0xffffff7fu) = ((uint8_t)c->eax);
    /* 0040d90f  mov dword ptr [esp], 0xd27a7c */
    MR32(c->esp) = (0xd27a7cu);
    /* 0040d916  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d91cu); DISPATCH_CALL(c, _ct); }
    /* 0040d91c  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d922  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d924  lea edx, [ebp - 0x81] */
    c->edx = (uint32_t)((c->ebp+0xffffff7fu));
    /* 0040d92a  push edx */
    PUSH32(c->edx);
    /* 0040d92b  lea edx, [ebp - 0x204] */
    c->edx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040d931  push edx */
    PUSH32(c->edx);
    /* 0040d932  mov byte ptr [ebp - 4], 0x81 */
    MR8(c->ebp+0xfffffffcu) = (0x81u);
    /* 0040d936  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d939u); DISPATCH_CALL(c, _ct); }
    /* 0040d939  lea ecx, [ebp - 0x204] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040d93f  jmp 0x40d331 */
    goto L_0040d331;
L_0040d8fb:; /* --- block --- */
    /* 0040d8fb  push esi */
    PUSH32(c->esi);
    /* 0040d8fc  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40d8feu); DISPATCH_CALL(c, _ct); }
    /* 0040d8fe  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040d900  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040d903  lea ecx, [ebp - 0x204] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040d909  mov byte ptr [ebp - 0x81], al */
    MR8(c->ebp+0xffffff7fu) = ((uint8_t)c->eax);
    /* 0040d90f  mov dword ptr [esp], 0xd27a7c */
    MR32(c->esp) = (0xd27a7cu);
    /* 0040d916  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40d91cu); DISPATCH_CALL(c, _ct); }
    /* 0040d91c  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040d922  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040d924  lea edx, [ebp - 0x81] */
    c->edx = (uint32_t)((c->ebp+0xffffff7fu));
    /* 0040d92a  push edx */
    PUSH32(c->edx);
    /* 0040d92b  lea edx, [ebp - 0x204] */
    c->edx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040d931  push edx */
    PUSH32(c->edx);
    /* 0040d932  mov byte ptr [ebp - 4], 0x81 */
    MR8(c->ebp+0xfffffffcu) = (0x81u);
    /* 0040d936  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40d939u); DISPATCH_CALL(c, _ct); }
    /* 0040d939  lea ecx, [ebp - 0x204] */
    c->ecx = (uint32_t)((c->ebp+0xfffffdfcu));
    /* 0040d93f  jmp 0x40d331 */
    goto L_0040d331;
L_0040d944:; /* --- block --- */
    /* 0040d944  push 0xd27a90 */
    PUSH32(0xd27a90u);
    /* 0040d949  push esi */
    PUSH32(c->esi);
    /* 0040d94a  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40d94cu); DISPATCH_CALL(c, _ct); }
    /* 0040d94c  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d94d  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d94e  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040d950  je 0x40d961 */
    if(CC_E) goto L_0040d961;
    goto L_0040d952;
L_0040d952:; /* --- block --- */
    /* 0040d952  mov dword ptr [ebp - 0xe8], 2 */
    MR32(c->ebp+0xffffff18u) = (0x2u);
    /* 0040d95c  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d961:; /* --- block --- */
    /* 0040d961  push 0xd27a94 */
    PUSH32(0xd27a94u);
    /* 0040d966  push esi */
    PUSH32(c->esi);
    /* 0040d967  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40d969u); DISPATCH_CALL(c, _ct); }
    /* 0040d969  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d96a  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d96b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0040d96d  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040d973;
L_0040d973:; /* --- block --- */
    /* 0040d973  mov dword ptr [ebp - 0xe8], 3 */
    MR32(c->ebp+0xffffff18u) = (0x3u);
    /* 0040d97d  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d982:; /* --- block --- */
    /* 0040d982  push 0xd27a98 */
    PUSH32(0xd27a98u);
    /* 0040d987  push esi */
    PUSH32(c->esi);
    /* 0040d988  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40d98au); DISPATCH_CALL(c, _ct); }
    /* 0040d98a  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d98b  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d98c  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040d98e  je 0x40d99f */
    if(CC_E) goto L_0040d99f;
    goto L_0040d990;
L_0040d990:; /* --- block --- */
    /* 0040d990  mov dword ptr [ebp - 0xec], 1 */
    MR32(c->ebp+0xffffff14u) = (0x1u);
    /* 0040d99a  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d99f:; /* --- block --- */
    /* 0040d99f  push 0xd27a9c */
    PUSH32(0xd27a9cu);
    /* 0040d9a4  push esi */
    PUSH32(c->esi);
    /* 0040d9a5  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40d9a7u); DISPATCH_CALL(c, _ct); }
    /* 0040d9a7  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d9a8  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d9a9  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0040d9ab  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040d9b1;
L_0040d9b1:; /* --- block --- */
    /* 0040d9b1  mov dword ptr [ebp - 0xec], 2 */
    MR32(c->ebp+0xffffff14u) = (0x2u);
    /* 0040d9bb  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d9c0:; /* --- block --- */
    /* 0040d9c0  push 0xd27aa0 */
    PUSH32(0xd27aa0u);
    /* 0040d9c5  push esi */
    PUSH32(c->esi);
    /* 0040d9c6  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40d9c8u); DISPATCH_CALL(c, _ct); }
    /* 0040d9c8  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d9c9  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d9ca  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040d9cc  je 0x40d9dd */
    if(CC_E) goto L_0040d9dd;
    goto L_0040d9ce;
L_0040d9ce:; /* --- block --- */
    /* 0040d9ce  mov dword ptr [ebp - 0xc4], 0x20 */
    MR32(c->ebp+0xffffff3cu) = (0x20u);
    /* 0040d9d8  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d9dd:; /* --- block --- */
    /* 0040d9dd  push 0xd27aa4 */
    PUSH32(0xd27aa4u);
    /* 0040d9e2  push esi */
    PUSH32(c->esi);
    /* 0040d9e3  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40d9e5u); DISPATCH_CALL(c, _ct); }
    /* 0040d9e5  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d9e6  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040d9e7  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040d9e9  je 0x40d9fa */
    if(CC_E) goto L_0040d9fa;
    goto L_0040d9eb;
L_0040d9eb:; /* --- block --- */
    /* 0040d9eb  mov dword ptr [ebp - 0xc4], 0x40 */
    MR32(c->ebp+0xffffff3cu) = (0x40u);
    /* 0040d9f5  jmp 0x40edaf */
    goto L_0040edaf;
L_0040d9fa:; /* --- block --- */
    /* 0040d9fa  push 0xd27aa8 */
    PUSH32(0xd27aa8u);
    /* 0040d9ff  push esi */
    PUSH32(c->esi);
    /* 0040da00  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40da02u); DISPATCH_CALL(c, _ct); }
    /* 0040da02  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040da03  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040da04  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0040da06  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040da0c;
L_0040da0c:; /* --- block --- */
    /* 0040da0c  mov dword ptr [ebp - 0xc4], 0x50 */
    MR32(c->ebp+0xffffff3cu) = (0x50u);
    /* 0040da16  jmp 0x40edaf */
    goto L_0040edaf;
L_0040da1b:; /* --- block --- */
    /* 0040da1b  push 0xd27aac */
    PUSH32(0xd27aacu);
    /* 0040da20  push esi */
    PUSH32(c->esi);
    /* 0040da21  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40da23u); DISPATCH_CALL(c, _ct); }
    /* 0040da23  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040da24  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040da25  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040da27  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040da2d;
L_0040da2d:; /* --- block --- */
    /* 0040da2d  push 0xd27ab0 */
    PUSH32(0xd27ab0u);
    /* 0040da32  lea ecx, [ebp - 0x3e0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc20u));
    /* 0040da38  mov byte ptr [ebp - 0x83], 1 */
    MR8(c->ebp+0xffffff7du) = (0x1u);
    /* 0040da3f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40da45u); DISPATCH_CALL(c, _ct); }
    /* 0040da45  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040da4b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040da4d  lea edx, [ebp - 0x83] */
    c->edx = (uint32_t)((c->ebp+0xffffff7du));
    /* 0040da53  push edx */
    PUSH32(c->edx);
    /* 0040da54  lea edx, [ebp - 0x3e0] */
    c->edx = (uint32_t)((c->ebp+0xfffffc20u));
    /* 0040da5a  push edx */
    PUSH32(c->edx);
    /* 0040da5b  mov byte ptr [ebp - 4], 0x82 */
    MR8(c->ebp+0xfffffffcu) = (0x82u);
    /* 0040da5f  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40da62u); DISPATCH_CALL(c, _ct); }
    /* 0040da62  lea ecx, [ebp - 0x3e0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc20u));
    /* 0040da68  jmp 0x40d331 */
    goto L_0040d331;
L_0040da6d:; /* --- block --- */
    /* 0040da6d  push 0xd27ac0 */
    PUSH32(0xd27ac0u);
    /* 0040da72  push esi */
    PUSH32(c->esi);
    /* 0040da73  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40da75u); DISPATCH_CALL(c, _ct); }
    /* 0040da75  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040da76  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040da77  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040da79  je 0x40dac0 */
    if(CC_E) goto L_0040dac0;
    goto L_0040da7b;
L_0040da7b:; /* --- block --- */
    /* 0040da7b  push 0xd27ac4 */
    PUSH32(0xd27ac4u);
    /* 0040da80  lea ecx, [ebp - 0x1cc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe34u));
    /* 0040da86  mov byte ptr [ebp - 0x85], 0 */
    MR8(c->ebp+0xffffff7bu) = (0x0u);
    /* 0040da8d  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40da93u); DISPATCH_CALL(c, _ct); }
    /* 0040da93  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040da99  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040da9b  lea edx, [ebp - 0x85] */
    c->edx = (uint32_t)((c->ebp+0xffffff7bu));
    /* 0040daa1  push edx */
    PUSH32(c->edx);
    /* 0040daa2  lea edx, [ebp - 0x1cc] */
    c->edx = (uint32_t)((c->ebp+0xfffffe34u));
    /* 0040daa8  push edx */
    PUSH32(c->edx);
    /* 0040daa9  mov byte ptr [ebp - 4], 0x83 */
    MR8(c->ebp+0xfffffffcu) = (0x83u);
    /* 0040daad  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40dab0u); DISPATCH_CALL(c, _ct); }
    /* 0040dab0  lea ecx, [ebp - 0x1cc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffe34u));
    /* 0040dab6  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040daba  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40dac0u); DISPATCH_CALL(c, _ct); }
    /* 0040dac0  push 0xd27ad8 */
    PUSH32(0xd27ad8u);
    /* 0040dac5  push esi */
    PUSH32(c->esi);
    /* 0040dac6  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40dac8u); DISPATCH_CALL(c, _ct); }
    /* 0040dac8  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dac9  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040daca  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040dacc  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040dad2;
L_0040dac0:; /* --- block --- */
    /* 0040dac0  push 0xd27ad8 */
    PUSH32(0xd27ad8u);
    /* 0040dac5  push esi */
    PUSH32(c->esi);
    /* 0040dac6  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40dac8u); DISPATCH_CALL(c, _ct); }
    /* 0040dac8  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dac9  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040daca  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040dacc  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040dad2;
L_0040dad2:; /* --- block --- */
    /* 0040dad2  push 0xd27adc */
    PUSH32(0xd27adcu);
    /* 0040dad7  lea ecx, [ebp - 0x38c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc74u));
    /* 0040dadd  mov byte ptr [ebp - 0x80], 1 */
    MR8(c->ebp+0xffffff80u) = (0x1u);
    /* 0040dae1  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40dae7u); DISPATCH_CALL(c, _ct); }
    /* 0040dae7  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040daed  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040daef  lea edx, [ebp - 0x80] */
    c->edx = (uint32_t)((c->ebp+0xffffff80u));
    /* 0040daf2  push edx */
    PUSH32(c->edx);
    /* 0040daf3  lea edx, [ebp - 0x38c] */
    c->edx = (uint32_t)((c->ebp+0xfffffc74u));
    /* 0040daf9  push edx */
    PUSH32(c->edx);
    /* 0040dafa  mov byte ptr [ebp - 4], 0x84 */
    MR8(c->ebp+0xfffffffcu) = (0x84u);
    /* 0040dafe  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40db01u); DISPATCH_CALL(c, _ct); }
    /* 0040db01  lea ecx, [ebp - 0x38c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc74u));
    /* 0040db07  jmp 0x40d331 */
    goto L_0040d331;
L_0040db0c:; /* --- block --- */
    /* 0040db0c  push 0xd27af0 */
    PUSH32(0xd27af0u);
    /* 0040db11  lea ecx, [ebp - 0x2e4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd1cu));
    /* 0040db17  mov byte ptr [ebp - 0x54], 1 */
    MR8(c->ebp+0xffffffacu) = (0x1u);
    /* 0040db1b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40db21u); DISPATCH_CALL(c, _ct); }
    /* 0040db21  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040db27  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040db29  lea edx, [ebp - 0x54] */
    c->edx = (uint32_t)((c->ebp+0xffffffacu));
    /* 0040db2c  push edx */
    PUSH32(c->edx);
    /* 0040db2d  lea edx, [ebp - 0x2e4] */
    c->edx = (uint32_t)((c->ebp+0xfffffd1cu));
    /* 0040db33  push edx */
    PUSH32(c->edx);
    /* 0040db34  mov byte ptr [ebp - 4], 0x85 */
    MR8(c->ebp+0xfffffffcu) = (0x85u);
    /* 0040db38  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40db3bu); DISPATCH_CALL(c, _ct); }
    /* 0040db3b  lea ecx, [ebp - 0x2e4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffd1cu));
    /* 0040db41  jmp 0x40d331 */
    goto L_0040d331;
L_0040db46:; /* --- block --- */
    /* 0040db46  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040db49  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040db4b  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040db4e  push esi */
    PUSH32(c->esi);
    /* 0040db4f  call dword ptr [0x12b9540] */
    { uint32_t _ct = MR32(0x12b9540u); PUSH32(0x40db55u); DISPATCH_CALL(c, _ct); }
    /* 0040db55  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040db58  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040db5a  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040db5d  mov byte ptr [ebp - 4], 0x86 */
    MR8(c->ebp+0xfffffffcu) = (0x86u);
    /* 0040db61  push 0xd27b0c */
    PUSH32(0xd27b0cu);
    /* 0040db66  jmp 0x40d504 */
    goto L_0040d504;
L_0040db6b:; /* --- block --- */
    /* 0040db6b  mov edx, 0xd27b24 */
    c->edx = (uint32_t)(0xd27b24u);
    /* 0040db70  mov ecx, 0xd27b28 */
    c->ecx = (uint32_t)(0xd27b28u);
    /* 0040db75  call 0x44de04 */
    PUSH32(0x40db7au); sub_0044de04(c);
    /* 0040db7a  jmp 0x40edaf */
    goto L_0040edaf;
L_0040db75:; /* --- block --- */
    /* 0040db75  call 0x44de04 */
    PUSH32(0x40db7au); sub_0044de04(c);
    /* 0040db7a  jmp 0x40edaf */
    goto L_0040edaf;
L_0040db7f:; /* --- block --- */
    /* 0040db7f  push 0xd27b48 */
    PUSH32(0xd27b48u);
    /* 0040db84  push esi */
    PUSH32(c->esi);
    /* 0040db85  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40db87u); DISPATCH_CALL(c, _ct); }
    /* 0040db87  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040db88  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040db89  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040db8b  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040db91;
L_0040db91:; /* --- block --- */
    /* 0040db91  push 0x18cba80 */
    PUSH32(0x18cba80u);
    /* 0040db96  call dword ptr [0x12b99fc] */
    { uint32_t _ct = MR32(0x12b99fcu); PUSH32(0x40db9cu); DISPATCH_CALL(c, _ct); }
    /* 0040db9c  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040db9d  mov cl, 1 */
    c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)((0x1u)&0xffu);
    /* 0040db9f  call 0x4665af */
    PUSH32(0x40dba4u); sub_004665af(c);
    /* 0040dba4  jmp 0x40edaf */
    goto L_0040edaf;
L_0040dba9:; /* --- block --- */
    /* 0040dba9  push 0xd27b4c */
    PUSH32(0xd27b4cu);
    /* 0040dbae  push esi */
    PUSH32(c->esi);
    /* 0040dbaf  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40dbb1u); DISPATCH_CALL(c, _ct); }
    /* 0040dbb1  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dbb2  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dbb3  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040dbb5  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040dbbb;
L_0040dbbb:; /* --- block --- */
    /* 0040dbbb  push 0xd27b50 */
    PUSH32(0xd27b50u);
    /* 0040dbc0  lea ecx, [ebp - 0x3a8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc58u));
    /* 0040dbc6  mov byte ptr [ebp - 0x61], 1 */
    MR8(c->ebp+0xffffff9fu) = (0x1u);
    /* 0040dbca  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40dbd0u); DISPATCH_CALL(c, _ct); }
    /* 0040dbd0  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dbd6  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dbd8  lea edx, [ebp - 0x61] */
    c->edx = (uint32_t)((c->ebp+0xffffff9fu));
    /* 0040dbdb  push edx */
    PUSH32(c->edx);
    /* 0040dbdc  lea edx, [ebp - 0x3a8] */
    c->edx = (uint32_t)((c->ebp+0xfffffc58u));
    /* 0040dbe2  push edx */
    PUSH32(c->edx);
    /* 0040dbe3  mov byte ptr [ebp - 4], 0x87 */
    MR8(c->ebp+0xfffffffcu) = (0x87u);
    /* 0040dbe7  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40dbeau); DISPATCH_CALL(c, _ct); }
    /* 0040dbea  lea ecx, [ebp - 0x3a8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc58u));
    /* 0040dbf0  jmp 0x40d331 */
    goto L_0040d331;
L_0040dbf5:; /* --- block --- */
    /* 0040dbf5  push 0xd27b60 */
    PUSH32(0xd27b60u);
    /* 0040dbfa  push esi */
    PUSH32(c->esi);
    /* 0040dbfb  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40dbfdu); DISPATCH_CALL(c, _ct); }
    /* 0040dbfd  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dbfe  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dbff  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040dc01  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040dc07;
L_0040dc07:; /* --- block --- */
    /* 0040dc07  push 0xd27b64 */
    PUSH32(0xd27b64u);
    /* 0040dc0c  lea ecx, [ebp - 0x3fc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc04u));
    /* 0040dc12  mov byte ptr [ebp - 0x55], 1 */
    MR8(c->ebp+0xffffffabu) = (0x1u);
    /* 0040dc16  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40dc1cu); DISPATCH_CALL(c, _ct); }
    /* 0040dc1c  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dc22  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dc24  lea edx, [ebp - 0x55] */
    c->edx = (uint32_t)((c->ebp+0xffffffabu));
    /* 0040dc27  push edx */
    PUSH32(c->edx);
    /* 0040dc28  lea edx, [ebp - 0x3fc] */
    c->edx = (uint32_t)((c->ebp+0xfffffc04u));
    /* 0040dc2e  push edx */
    PUSH32(c->edx);
    /* 0040dc2f  mov byte ptr [ebp - 4], 0x88 */
    MR8(c->ebp+0xfffffffcu) = (0x88u);
    /* 0040dc33  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40dc36u); DISPATCH_CALL(c, _ct); }
    /* 0040dc36  lea ecx, [ebp - 0x3fc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc04u));
    /* 0040dc3c  jmp 0x40d331 */
    goto L_0040d331;
L_0040dc41:; /* --- block --- */
    /* 0040dc41  push 0xd27b78 */
    PUSH32(0xd27b78u);
    /* 0040dc46  push esi */
    PUSH32(c->esi);
    /* 0040dc47  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40dc49u); DISPATCH_CALL(c, _ct); }
    /* 0040dc49  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dc4a  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dc4b  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040dc4d  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040dc53;
L_0040dc53:; /* --- block --- */
    /* 0040dc53  mov eax, dword ptr [ebp - 0x50] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffb0u));
    /* 0040dc56  mov ecx, dword ptr [eax + 0xa0] */
    c->ecx = (uint32_t)(MR32(c->eax+0xa0u));
    /* 0040dc5c  push 1 */
    PUSH32(0x1u);
    /* 0040dc5e  call 0x4850c7 */
    PUSH32(0x40dc63u); sub_004850c7(c);
    /* 0040dc63  jmp 0x40edaf */
    goto L_0040edaf;
L_0040dc68:; /* --- block --- */
    /* 0040dc68  push 0xd27b7c */
    PUSH32(0xd27b7cu);
    /* 0040dc6d  lea ecx, [ebp - 0x3c4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc3cu));
    /* 0040dc73  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40dc79u); DISPATCH_CALL(c, _ct); }
    /* 0040dc79  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dc7f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dc81  push esi */
    PUSH32(c->esi);
    /* 0040dc82  lea edx, [ebp - 0x3c4] */
    c->edx = (uint32_t)((c->ebp+0xfffffc3cu));
    /* 0040dc88  push edx */
    PUSH32(c->edx);
    /* 0040dc89  mov byte ptr [ebp - 4], 0x89 */
    MR8(c->ebp+0xfffffffcu) = (0x89u);
    /* 0040dc8d  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40dc90u); DISPATCH_CALL(c, _ct); }
    /* 0040dc90  lea ecx, [ebp - 0x3c4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffc3cu));
    /* 0040dc96  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040dc9a  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40dca0u); DISPATCH_CALL(c, _ct); }
    /* 0040dca0  mov eax, dword ptr [ebp - 0x50] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffb0u));
    /* 0040dca3  mov byte ptr [eax + 0x84], 0 */
    MR8(c->eax+0x84u) = (0x0u);
    /* 0040dcaa  mov byte ptr [ebp - 0xd], 0 */
    MR8(c->ebp+0xfffffff3u) = (0x0u);
    /* 0040dcae  jmp 0x40edaf */
    goto L_0040edaf;
L_0040dcb3:; /* --- block --- */
    /* 0040dcb3  push 0xd27b84 */
    PUSH32(0xd27b84u);
    /* 0040dcb8  lea ecx, [ebp - 0x354] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcacu));
    /* 0040dcbe  mov byte ptr [ebp - 0x7e], 1 */
    MR8(c->ebp+0xffffff82u) = (0x1u);
    /* 0040dcc2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40dcc8u); DISPATCH_CALL(c, _ct); }
    /* 0040dcc8  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dcce  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dcd0  lea edx, [ebp - 0x7e] */
    c->edx = (uint32_t)((c->ebp+0xffffff82u));
    /* 0040dcd3  push edx */
    PUSH32(c->edx);
    /* 0040dcd4  lea edx, [ebp - 0x354] */
    c->edx = (uint32_t)((c->ebp+0xfffffcacu));
    /* 0040dcda  push edx */
    PUSH32(c->edx);
    /* 0040dcdb  mov byte ptr [ebp - 4], 0x8a */
    MR8(c->ebp+0xfffffffcu) = (0x8au);
    /* 0040dcdf  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40dce2u); DISPATCH_CALL(c, _ct); }
    /* 0040dce2  lea ecx, [ebp - 0x354] */
    c->ecx = (uint32_t)((c->ebp+0xfffffcacu));
    /* 0040dce8  jmp 0x40d331 */
    goto L_0040d331;
L_0040dced:; /* --- block --- */
    /* 0040dced  push 0xd27b98 */
    PUSH32(0xd27b98u);
    /* 0040dcf2  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040dcf5  mov byte ptr [ebp - 0x56], 1 */
    MR8(c->ebp+0xffffffaau) = (0x1u);
    /* 0040dcf9  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40dcffu); DISPATCH_CALL(c, _ct); }
    /* 0040dcff  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dd05  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dd07  lea edx, [ebp - 0x56] */
    c->edx = (uint32_t)((c->ebp+0xffffffaau));
    /* 0040dd0a  push edx */
    PUSH32(c->edx);
    /* 0040dd0b  lea edx, [ebp - 0x30] */
    c->edx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040dd0e  push edx */
    PUSH32(c->edx);
    /* 0040dd0f  mov byte ptr [ebp - 4], 0x8b */
    MR8(c->ebp+0xfffffffcu) = (0x8bu);
    /* 0040dd13  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40dd16u); DISPATCH_CALL(c, _ct); }
    /* 0040dd16  lea ecx, [ebp - 0x30] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd0u));
    /* 0040dd19  jmp 0x40d331 */
    goto L_0040d331;
L_0040dd1e:; /* --- block --- */
    /* 0040dd1e  push 0xd27bb0 */
    PUSH32(0xd27bb0u);
    /* 0040dd23  push esi */
    PUSH32(c->esi);
    /* 0040dd24  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40dd26u); DISPATCH_CALL(c, _ct); }
    /* 0040dd26  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dd27  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dd28  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0040dd2a  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040dd30;
L_0040dd30:; /* --- block --- */
    /* 0040dd30  mov byte ptr [ebp - 0x10], 0 */
    MR8(c->ebp+0xfffffff0u) = (0x0u);
    /* 0040dd34  jmp 0x40edaf */
    goto L_0040edaf;
L_0040dd39:; /* --- block --- */
    /* 0040dd39  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040dd3d  jb 0x40dd44 */
    if(CC_B) goto L_0040dd44;
    goto L_0040dd3f;
L_0040dd3f:; /* --- block --- */
    /* 0040dd3f  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040dd42  jmp 0x40dd47 */
    goto L_0040dd47;
L_0040dd44:; /* --- block --- */
    /* 0040dd44  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040dd47  push esi */
    PUSH32(c->esi);
    /* 0040dd48  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40dd4au); DISPATCH_CALL(c, _ct); }
    /* 0040dd4a  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dd4b  mov ecx, dword ptr [0x12b9df8] */
    c->ecx = (uint32_t)(MR32(0x12b9df8u));
    /* 0040dd51  mov dword ptr [ecx], eax */
    MR32(c->ecx) = (c->eax);
    /* 0040dd53  jmp 0x40edaf */
    goto L_0040edaf;
L_0040dd47:; /* --- block --- */
    /* 0040dd47  push esi */
    PUSH32(c->esi);
    /* 0040dd48  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40dd4au); DISPATCH_CALL(c, _ct); }
    /* 0040dd4a  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dd4b  mov ecx, dword ptr [0x12b9df8] */
    c->ecx = (uint32_t)(MR32(0x12b9df8u));
    /* 0040dd51  mov dword ptr [ecx], eax */
    MR32(c->ecx) = (c->eax);
    /* 0040dd53  jmp 0x40edaf */
    goto L_0040edaf;
L_0040dd58:; /* --- block --- */
    /* 0040dd58  push 0xd27bb4 */
    PUSH32(0xd27bb4u);
    /* 0040dd5d  push esi */
    PUSH32(c->esi);
    /* 0040dd5e  call ebx */
    { uint32_t _ct = c->ebx; PUSH32(0x40dd60u); DISPATCH_CALL(c, _ct); }
    /* 0040dd60  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dd61  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040dd62  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0040dd64  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040dd6a;
L_0040dd6a:; /* --- block --- */
    /* 0040dd6a  mov eax, dword ptr [ebp - 0x50] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffffb0u));
    /* 0040dd6d  mov byte ptr [eax + 0x84], 0 */
    MR8(c->eax+0x84u) = (0x0u);
    /* 0040dd74  jmp 0x40edaf */
    goto L_0040edaf;
L_0040dd79:; /* --- block --- */
    /* 0040dd79  push 0xd27bc8 */
    PUSH32(0xd27bc8u);
    /* 0040dd7e  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040dd81  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40dd87u); DISPATCH_CALL(c, _ct); }
    /* 0040dd87  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dd8d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dd8f  push esi */
    PUSH32(c->esi);
    /* 0040dd90  lea edx, [ebp - 0x4c] */
    c->edx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040dd93  push edx */
    PUSH32(c->edx);
    /* 0040dd94  mov byte ptr [ebp - 4], 0x8d */
    MR8(c->ebp+0xfffffffcu) = (0x8du);
    /* 0040dd98  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40dd9bu); DISPATCH_CALL(c, _ct); }
    /* 0040dd9b  lea ecx, [ebp - 0x4c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb4u));
    /* 0040dd9e  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040dda2  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40dda8u); DISPATCH_CALL(c, _ct); }
    /* 0040dda8  push 0xd27bd4 */
    PUSH32(0xd27bd4u);
    /* 0040ddad  lea ecx, [ebp - 0x664] */
    c->ecx = (uint32_t)((c->ebp+0xfffff99cu));
    /* 0040ddb3  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ddb9u); DISPATCH_CALL(c, _ct); }
    /* 0040ddb9  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ddbf  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ddc1  push esi */
    PUSH32(c->esi);
    /* 0040ddc2  lea edx, [ebp - 0x664] */
    c->edx = (uint32_t)((c->ebp+0xfffff99cu));
    /* 0040ddc8  push edx */
    PUSH32(c->edx);
    /* 0040ddc9  mov byte ptr [ebp - 4], 0x8e */
    MR8(c->ebp+0xfffffffcu) = (0x8eu);
    /* 0040ddcd  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40ddd0u); DISPATCH_CALL(c, _ct); }
    /* 0040ddd0  lea ecx, [ebp - 0x664] */
    c->ecx = (uint32_t)((c->ebp+0xfffff99cu));
    /* 0040ddd6  jmp 0x40d331 */
    goto L_0040d331;
L_0040dddb:; /* --- block --- */
    /* 0040dddb  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040dddf  lea ebx, [esi + 4] */
    c->ebx = (uint32_t)((c->esi+0x4u));
    /* 0040dde2  jb 0x40dde8 */
    if(CC_B) goto L_0040dde8;
    goto L_0040dde4;
L_0040dde4:; /* --- block --- */
    /* 0040dde4  mov eax, dword ptr [ebx] */
    c->eax = (uint32_t)(MR32(c->ebx));
    /* 0040dde6  jmp 0x40ddea */
    goto L_0040ddea;
L_0040dde8:; /* --- block --- */
    /* 0040dde8  mov eax, ebx */
    c->eax = (uint32_t)(c->ebx);
    /* 0040ddea  push eax */
    PUSH32(c->eax);
    /* 0040ddeb  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ddedu); DISPATCH_CALL(c, _ct); }
    /* 0040dded  lea ecx, [ebp - 0xa70] */
    c->ecx = (uint32_t)((c->ebp+0xfffff590u));
    /* 0040ddf3  mov dword ptr [ebp - 0x124], eax */
    MR32(c->ebp+0xfffffedcu) = (c->eax);
    /* 0040ddf9  mov dword ptr [esp], 0xd27bec */
    MR32(c->esp) = (0xd27becu);
    /* 0040de00  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40de06u); DISPATCH_CALL(c, _ct); }
    /* 0040de06  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040de0c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040de0e  lea edx, [ebp - 0x124] */
    c->edx = (uint32_t)((c->ebp+0xfffffedcu));
    /* 0040de14  push edx */
    PUSH32(c->edx);
    /* 0040de15  lea edx, [ebp - 0xa70] */
    c->edx = (uint32_t)((c->ebp+0xfffff590u));
    /* 0040de1b  push edx */
    PUSH32(c->edx);
    /* 0040de1c  mov byte ptr [ebp - 4], 0x8f */
    MR8(c->ebp+0xfffffffcu) = (0x8fu);
    /* 0040de20  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40de23u); DISPATCH_CALL(c, _ct); }
    /* 0040de23  lea ecx, [ebp - 0xa70] */
    c->ecx = (uint32_t)((c->ebp+0xfffff590u));
    /* 0040de29  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040de2d  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40de33u); DISPATCH_CALL(c, _ct); }
    /* 0040de33  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040de37  jb 0x40de3b */
    if(CC_B) goto L_0040de3b;
    goto L_0040de39;
L_0040ddea:; /* --- block --- */
    /* 0040ddea  push eax */
    PUSH32(c->eax);
    /* 0040ddeb  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ddedu); DISPATCH_CALL(c, _ct); }
    /* 0040dded  lea ecx, [ebp - 0xa70] */
    c->ecx = (uint32_t)((c->ebp+0xfffff590u));
    /* 0040ddf3  mov dword ptr [ebp - 0x124], eax */
    MR32(c->ebp+0xfffffedcu) = (c->eax);
    /* 0040ddf9  mov dword ptr [esp], 0xd27bec */
    MR32(c->esp) = (0xd27becu);
    /* 0040de00  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40de06u); DISPATCH_CALL(c, _ct); }
    /* 0040de06  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040de0c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040de0e  lea edx, [ebp - 0x124] */
    c->edx = (uint32_t)((c->ebp+0xfffffedcu));
    /* 0040de14  push edx */
    PUSH32(c->edx);
    /* 0040de15  lea edx, [ebp - 0xa70] */
    c->edx = (uint32_t)((c->ebp+0xfffff590u));
    /* 0040de1b  push edx */
    PUSH32(c->edx);
    /* 0040de1c  mov byte ptr [ebp - 4], 0x8f */
    MR8(c->ebp+0xfffffffcu) = (0x8fu);
    /* 0040de20  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40de23u); DISPATCH_CALL(c, _ct); }
    /* 0040de23  lea ecx, [ebp - 0xa70] */
    c->ecx = (uint32_t)((c->ebp+0xfffff590u));
    /* 0040de29  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040de2d  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40de33u); DISPATCH_CALL(c, _ct); }
    /* 0040de33  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040de37  jb 0x40de3b */
    if(CC_B) goto L_0040de3b;
    goto L_0040de39;
L_0040de39:; /* --- block --- */
    /* 0040de39  mov ebx, dword ptr [ebx] */
    c->ebx = (uint32_t)(MR32(c->ebx));
    /* 0040de3b  push ebx */
    PUSH32(c->ebx);
    /* 0040de3c  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40de3eu); DISPATCH_CALL(c, _ct); }
    /* 0040de3e  lea ecx, [ebp - 0xaa8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff558u));
    /* 0040de44  mov dword ptr [ebp - 0x12c], eax */
    MR32(c->ebp+0xfffffed4u) = (c->eax);
    /* 0040de4a  mov dword ptr [esp], 0xd27c00 */
    MR32(c->esp) = (0xd27c00u);
    /* 0040de51  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40de57u); DISPATCH_CALL(c, _ct); }
    /* 0040de57  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040de5d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040de5f  lea edx, [ebp - 0x12c] */
    c->edx = (uint32_t)((c->ebp+0xfffffed4u));
    /* 0040de65  push edx */
    PUSH32(c->edx);
    /* 0040de66  lea edx, [ebp - 0xaa8] */
    c->edx = (uint32_t)((c->ebp+0xfffff558u));
    /* 0040de6c  push edx */
    PUSH32(c->edx);
    /* 0040de6d  mov byte ptr [ebp - 4], 0x90 */
    MR8(c->ebp+0xfffffffcu) = (0x90u);
    /* 0040de71  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40de74u); DISPATCH_CALL(c, _ct); }
    /* 0040de74  lea ecx, [ebp - 0xaa8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff558u));
    /* 0040de7a  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040de7e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40de84u); DISPATCH_CALL(c, _ct); }
    /* 0040de84  mov ebx, dword ptr [0x12b95ac] */
    c->ebx = (uint32_t)(MR32(0x12b95acu));
    /* 0040de8a  jmp 0x40edaf */
    goto L_0040edaf;
L_0040de3b:; /* --- block --- */
    /* 0040de3b  push ebx */
    PUSH32(c->ebx);
    /* 0040de3c  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40de3eu); DISPATCH_CALL(c, _ct); }
    /* 0040de3e  lea ecx, [ebp - 0xaa8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff558u));
    /* 0040de44  mov dword ptr [ebp - 0x12c], eax */
    MR32(c->ebp+0xfffffed4u) = (c->eax);
    /* 0040de4a  mov dword ptr [esp], 0xd27c00 */
    MR32(c->esp) = (0xd27c00u);
    /* 0040de51  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40de57u); DISPATCH_CALL(c, _ct); }
    /* 0040de57  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040de5d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040de5f  lea edx, [ebp - 0x12c] */
    c->edx = (uint32_t)((c->ebp+0xfffffed4u));
    /* 0040de65  push edx */
    PUSH32(c->edx);
    /* 0040de66  lea edx, [ebp - 0xaa8] */
    c->edx = (uint32_t)((c->ebp+0xfffff558u));
    /* 0040de6c  push edx */
    PUSH32(c->edx);
    /* 0040de6d  mov byte ptr [ebp - 4], 0x90 */
    MR8(c->ebp+0xfffffffcu) = (0x90u);
    /* 0040de71  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40de74u); DISPATCH_CALL(c, _ct); }
    /* 0040de74  lea ecx, [ebp - 0xaa8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff558u));
    /* 0040de7a  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040de7e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40de84u); DISPATCH_CALL(c, _ct); }
    /* 0040de84  mov ebx, dword ptr [0x12b95ac] */
    c->ebx = (uint32_t)(MR32(0x12b95acu));
    /* 0040de8a  jmp 0x40edaf */
    goto L_0040edaf;
L_0040de7a:; /* --- block --- */
    /* 0040de7a  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040de7e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40de84u); DISPATCH_CALL(c, _ct); }
    /* 0040de84  mov ebx, dword ptr [0x12b95ac] */
    c->ebx = (uint32_t)(MR32(0x12b95acu));
    /* 0040de8a  jmp 0x40edaf */
    goto L_0040edaf;
L_0040de8f:; /* --- block --- */
    /* 0040de8f  mov edx, 0xd27c1c */
    c->edx = (uint32_t)(0xd27c1cu);
    /* 0040de94  mov ecx, 0xd27c20 */
    c->ecx = (uint32_t)(0xd27c20u);
    /* 0040de99  jmp 0x40db75 */
    goto L_0040db75;
L_0040de9e:; /* --- block --- */
    /* 0040de9e  mov edx, 0xd27c30 */
    c->edx = (uint32_t)(0xd27c30u);
    /* 0040dea3  mov ecx, 0xd27c34 */
    c->ecx = (uint32_t)(0xd27c34u);
    /* 0040dea8  jmp 0x40db75 */
    goto L_0040db75;
L_0040dead:; /* --- block --- */
    /* 0040dead  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040deb1  jb 0x40deb8 */
    if(CC_B) goto L_0040deb8;
    goto L_0040deb3;
L_0040deb3:; /* --- block --- */
    /* 0040deb3  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040deb6  jmp 0x40debb */
    goto L_0040debb;
L_0040deb8:; /* --- block --- */
    /* 0040deb8  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040debb  push esi */
    PUSH32(c->esi);
    /* 0040debc  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40debeu); DISPATCH_CALL(c, _ct); }
    /* 0040debe  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040dec0  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040dec3  lea ecx, [ebp - 0xae0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff520u));
    /* 0040dec9  mov byte ptr [ebp - 0x71], al */
    MR8(c->ebp+0xffffff8fu) = ((uint8_t)c->eax);
    /* 0040decc  mov dword ptr [esp], 0xd27c4c */
    MR32(c->esp) = (0xd27c4cu);
    /* 0040ded3  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ded9u); DISPATCH_CALL(c, _ct); }
    /* 0040ded9  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dedf  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dee1  lea edx, [ebp - 0x71] */
    c->edx = (uint32_t)((c->ebp+0xffffff8fu));
    /* 0040dee4  push edx */
    PUSH32(c->edx);
    /* 0040dee5  lea edx, [ebp - 0xae0] */
    c->edx = (uint32_t)((c->ebp+0xfffff520u));
    /* 0040deeb  push edx */
    PUSH32(c->edx);
    /* 0040deec  mov byte ptr [ebp - 4], 0x91 */
    MR8(c->ebp+0xfffffffcu) = (0x91u);
    /* 0040def0  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40def3u); DISPATCH_CALL(c, _ct); }
    /* 0040def3  lea ecx, [ebp - 0xae0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff520u));
    /* 0040def9  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040defd  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40df03u); DISPATCH_CALL(c, _ct); }
    /* 0040df03  push 0xd27c64 */
    PUSH32(0xd27c64u);
    /* 0040df08  lea ecx, [ebp - 0xb18] */
    c->ecx = (uint32_t)((c->ebp+0xfffff4e8u));
    /* 0040df0e  mov byte ptr [ebp - 0x58], 1 */
    MR8(c->ebp+0xffffffa8u) = (0x1u);
    /* 0040df12  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40df18u); DISPATCH_CALL(c, _ct); }
    /* 0040df18  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040df1e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040df20  lea edx, [ebp - 0x58] */
    c->edx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 0040df23  push edx */
    PUSH32(c->edx);
    /* 0040df24  lea edx, [ebp - 0xb18] */
    c->edx = (uint32_t)((c->ebp+0xfffff4e8u));
    /* 0040df2a  push edx */
    PUSH32(c->edx);
    /* 0040df2b  mov byte ptr [ebp - 4], 0x92 */
    MR8(c->ebp+0xfffffffcu) = (0x92u);
    /* 0040df2f  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40df32u); DISPATCH_CALL(c, _ct); }
    /* 0040df32  lea ecx, [ebp - 0xb18] */
    c->ecx = (uint32_t)((c->ebp+0xfffff4e8u));
    /* 0040df38  jmp 0x40d331 */
    goto L_0040d331;
L_0040debb:; /* --- block --- */
    /* 0040debb  push esi */
    PUSH32(c->esi);
    /* 0040debc  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40debeu); DISPATCH_CALL(c, _ct); }
    /* 0040debe  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040dec0  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040dec3  lea ecx, [ebp - 0xae0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff520u));
    /* 0040dec9  mov byte ptr [ebp - 0x71], al */
    MR8(c->ebp+0xffffff8fu) = ((uint8_t)c->eax);
    /* 0040decc  mov dword ptr [esp], 0xd27c4c */
    MR32(c->esp) = (0xd27c4cu);
    /* 0040ded3  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ded9u); DISPATCH_CALL(c, _ct); }
    /* 0040ded9  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dedf  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dee1  lea edx, [ebp - 0x71] */
    c->edx = (uint32_t)((c->ebp+0xffffff8fu));
    /* 0040dee4  push edx */
    PUSH32(c->edx);
    /* 0040dee5  lea edx, [ebp - 0xae0] */
    c->edx = (uint32_t)((c->ebp+0xfffff520u));
    /* 0040deeb  push edx */
    PUSH32(c->edx);
    /* 0040deec  mov byte ptr [ebp - 4], 0x91 */
    MR8(c->ebp+0xfffffffcu) = (0x91u);
    /* 0040def0  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40def3u); DISPATCH_CALL(c, _ct); }
    /* 0040def3  lea ecx, [ebp - 0xae0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff520u));
    /* 0040def9  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040defd  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40df03u); DISPATCH_CALL(c, _ct); }
    /* 0040df03  push 0xd27c64 */
    PUSH32(0xd27c64u);
    /* 0040df08  lea ecx, [ebp - 0xb18] */
    c->ecx = (uint32_t)((c->ebp+0xfffff4e8u));
    /* 0040df0e  mov byte ptr [ebp - 0x58], 1 */
    MR8(c->ebp+0xffffffa8u) = (0x1u);
    /* 0040df12  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40df18u); DISPATCH_CALL(c, _ct); }
    /* 0040df18  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040df1e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040df20  lea edx, [ebp - 0x58] */
    c->edx = (uint32_t)((c->ebp+0xffffffa8u));
    /* 0040df23  push edx */
    PUSH32(c->edx);
    /* 0040df24  lea edx, [ebp - 0xb18] */
    c->edx = (uint32_t)((c->ebp+0xfffff4e8u));
    /* 0040df2a  push edx */
    PUSH32(c->edx);
    /* 0040df2b  mov byte ptr [ebp - 4], 0x92 */
    MR8(c->ebp+0xfffffffcu) = (0x92u);
    /* 0040df2f  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40df32u); DISPATCH_CALL(c, _ct); }
    /* 0040df32  lea ecx, [ebp - 0xb18] */
    c->ecx = (uint32_t)((c->ebp+0xfffff4e8u));
    /* 0040df38  jmp 0x40d331 */
    goto L_0040d331;
L_0040df3d:; /* --- block --- */
    /* 0040df3d  push 0xd27c78 */
    PUSH32(0xd27c78u);
    /* 0040df42  lea ecx, [ebp - 0x46c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb94u));
    /* 0040df48  mov byte ptr [ebp - 0x82], 1 */
    MR8(c->ebp+0xffffff7eu) = (0x1u);
    /* 0040df4f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40df55u); DISPATCH_CALL(c, _ct); }
    /* 0040df55  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040df5b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040df5d  lea edx, [ebp - 0x82] */
    c->edx = (uint32_t)((c->ebp+0xffffff7eu));
    /* 0040df63  push edx */
    PUSH32(c->edx);
    /* 0040df64  lea edx, [ebp - 0x46c] */
    c->edx = (uint32_t)((c->ebp+0xfffffb94u));
    /* 0040df6a  push edx */
    PUSH32(c->edx);
    /* 0040df6b  mov byte ptr [ebp - 4], 0x93 */
    MR8(c->ebp+0xfffffffcu) = (0x93u);
    /* 0040df6f  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40df72u); DISPATCH_CALL(c, _ct); }
    /* 0040df72  lea ecx, [ebp - 0x46c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb94u));
    /* 0040df78  jmp 0x40d331 */
    goto L_0040d331;
L_0040df7d:; /* --- block --- */
    /* 0040df7d  push 0xd27c84 */
    PUSH32(0xd27c84u);
    /* 0040df82  lea ecx, [ebp - 0x974] */
    c->ecx = (uint32_t)((c->ebp+0xfffff68cu));
    /* 0040df88  mov byte ptr [ebp - 0x5a], 1 */
    MR8(c->ebp+0xffffffa6u) = (0x1u);
    /* 0040df8c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40df92u); DISPATCH_CALL(c, _ct); }
    /* 0040df92  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040df98  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040df9a  lea edx, [ebp - 0x5a] */
    c->edx = (uint32_t)((c->ebp+0xffffffa6u));
    /* 0040df9d  push edx */
    PUSH32(c->edx);
    /* 0040df9e  lea edx, [ebp - 0x974] */
    c->edx = (uint32_t)((c->ebp+0xfffff68cu));
    /* 0040dfa4  push edx */
    PUSH32(c->edx);
    /* 0040dfa5  mov byte ptr [ebp - 4], 0x94 */
    MR8(c->ebp+0xfffffffcu) = (0x94u);
    /* 0040dfa9  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40dfacu); DISPATCH_CALL(c, _ct); }
    /* 0040dfac  lea ecx, [ebp - 0x974] */
    c->ecx = (uint32_t)((c->ebp+0xfffff68cu));
    /* 0040dfb2  jmp 0x40d331 */
    goto L_0040d331;
L_0040dfb7:; /* --- block --- */
    /* 0040dfb7  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040dfbb  jb 0x40dfc2 */
    if(CC_B) goto L_0040dfc2;
    goto L_0040dfbd;
L_0040dfbd:; /* --- block --- */
    /* 0040dfbd  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040dfc0  jmp 0x40dfc5 */
    goto L_0040dfc5;
L_0040dfc2:; /* --- block --- */
    /* 0040dfc2  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040dfc5  push esi */
    PUSH32(c->esi);
    /* 0040dfc6  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40dfc8u); DISPATCH_CALL(c, _ct); }
    /* 0040dfc8  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040dfca  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040dfcd  lea ecx, [ebp - 0x4a4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb5cu));
    /* 0040dfd3  mov byte ptr [ebp - 0x79], al */
    MR8(c->ebp+0xffffff87u) = ((uint8_t)c->eax);
    /* 0040dfd6  mov dword ptr [esp], 0xd27c98 */
    MR32(c->esp) = (0xd27c98u);
    /* 0040dfdd  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40dfe3u); DISPATCH_CALL(c, _ct); }
    /* 0040dfe3  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dfe9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dfeb  lea edx, [ebp - 0x79] */
    c->edx = (uint32_t)((c->ebp+0xffffff87u));
    /* 0040dfee  push edx */
    PUSH32(c->edx);
    /* 0040dfef  lea edx, [ebp - 0x4a4] */
    c->edx = (uint32_t)((c->ebp+0xfffffb5cu));
    /* 0040dff5  push edx */
    PUSH32(c->edx);
    /* 0040dff6  mov byte ptr [ebp - 4], 0x95 */
    MR8(c->ebp+0xfffffffcu) = (0x95u);
    /* 0040dffa  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40dffdu); DISPATCH_CALL(c, _ct); }
    /* 0040dffd  lea ecx, [ebp - 0x4a4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb5cu));
    /* 0040e003  jmp 0x40d331 */
    goto L_0040d331;
L_0040dfc5:; /* --- block --- */
    /* 0040dfc5  push esi */
    PUSH32(c->esi);
    /* 0040dfc6  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40dfc8u); DISPATCH_CALL(c, _ct); }
    /* 0040dfc8  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040dfca  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040dfcd  lea ecx, [ebp - 0x4a4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb5cu));
    /* 0040dfd3  mov byte ptr [ebp - 0x79], al */
    MR8(c->ebp+0xffffff87u) = ((uint8_t)c->eax);
    /* 0040dfd6  mov dword ptr [esp], 0xd27c98 */
    MR32(c->esp) = (0xd27c98u);
    /* 0040dfdd  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40dfe3u); DISPATCH_CALL(c, _ct); }
    /* 0040dfe3  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040dfe9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040dfeb  lea edx, [ebp - 0x79] */
    c->edx = (uint32_t)((c->ebp+0xffffff87u));
    /* 0040dfee  push edx */
    PUSH32(c->edx);
    /* 0040dfef  lea edx, [ebp - 0x4a4] */
    c->edx = (uint32_t)((c->ebp+0xfffffb5cu));
    /* 0040dff5  push edx */
    PUSH32(c->edx);
    /* 0040dff6  mov byte ptr [ebp - 4], 0x95 */
    MR8(c->ebp+0xfffffffcu) = (0x95u);
    /* 0040dffa  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40dffdu); DISPATCH_CALL(c, _ct); }
    /* 0040dffd  lea ecx, [ebp - 0x4a4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb5cu));
    /* 0040e003  jmp 0x40d331 */
    goto L_0040d331;
L_0040e008:; /* --- block --- */
    /* 0040e008  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e00c  jb 0x40e013 */
    if(CC_B) goto L_0040e013;
    goto L_0040e00e;
L_0040e00e:; /* --- block --- */
    /* 0040e00e  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e011  jmp 0x40e016 */
    goto L_0040e016;
L_0040e013:; /* --- block --- */
    /* 0040e013  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e016  push esi */
    PUSH32(c->esi);
    /* 0040e017  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e019u); DISPATCH_CALL(c, _ct); }
    /* 0040e019  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e01b  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e01e  lea ecx, [ebp - 0x7ec] */
    c->ecx = (uint32_t)((c->ebp+0xfffff814u));
    /* 0040e024  mov byte ptr [ebp - 0x5c], al */
    MR8(c->ebp+0xffffffa4u) = ((uint8_t)c->eax);
    /* 0040e027  mov dword ptr [esp], 0xd27cac */
    MR32(c->esp) = (0xd27cacu);
    /* 0040e02e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e034u); DISPATCH_CALL(c, _ct); }
    /* 0040e034  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e03a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e03c  lea edx, [ebp - 0x5c] */
    c->edx = (uint32_t)((c->ebp+0xffffffa4u));
    /* 0040e03f  push edx */
    PUSH32(c->edx);
    /* 0040e040  lea edx, [ebp - 0x7ec] */
    c->edx = (uint32_t)((c->ebp+0xfffff814u));
    /* 0040e046  push edx */
    PUSH32(c->edx);
    /* 0040e047  mov byte ptr [ebp - 4], 0x96 */
    MR8(c->ebp+0xfffffffcu) = (0x96u);
    /* 0040e04b  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e04eu); DISPATCH_CALL(c, _ct); }
    /* 0040e04e  lea ecx, [ebp - 0x7ec] */
    c->ecx = (uint32_t)((c->ebp+0xfffff814u));
    /* 0040e054  jmp 0x40d331 */
    goto L_0040d331;
L_0040e016:; /* --- block --- */
    /* 0040e016  push esi */
    PUSH32(c->esi);
    /* 0040e017  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e019u); DISPATCH_CALL(c, _ct); }
    /* 0040e019  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e01b  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e01e  lea ecx, [ebp - 0x7ec] */
    c->ecx = (uint32_t)((c->ebp+0xfffff814u));
    /* 0040e024  mov byte ptr [ebp - 0x5c], al */
    MR8(c->ebp+0xffffffa4u) = ((uint8_t)c->eax);
    /* 0040e027  mov dword ptr [esp], 0xd27cac */
    MR32(c->esp) = (0xd27cacu);
    /* 0040e02e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e034u); DISPATCH_CALL(c, _ct); }
    /* 0040e034  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e03a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e03c  lea edx, [ebp - 0x5c] */
    c->edx = (uint32_t)((c->ebp+0xffffffa4u));
    /* 0040e03f  push edx */
    PUSH32(c->edx);
    /* 0040e040  lea edx, [ebp - 0x7ec] */
    c->edx = (uint32_t)((c->ebp+0xfffff814u));
    /* 0040e046  push edx */
    PUSH32(c->edx);
    /* 0040e047  mov byte ptr [ebp - 4], 0x96 */
    MR8(c->ebp+0xfffffffcu) = (0x96u);
    /* 0040e04b  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e04eu); DISPATCH_CALL(c, _ct); }
    /* 0040e04e  lea ecx, [ebp - 0x7ec] */
    c->ecx = (uint32_t)((c->ebp+0xfffff814u));
    /* 0040e054  jmp 0x40d331 */
    goto L_0040d331;
L_0040e059:; /* --- block --- */
    /* 0040e059  push 0xd27cc0 */
    PUSH32(0xd27cc0u);
    /* 0040e05e  lea ecx, [ebp - 0x4dc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb24u));
    /* 0040e064  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e06au); DISPATCH_CALL(c, _ct); }
    /* 0040e06a  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e070  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e072  push esi */
    PUSH32(c->esi);
    /* 0040e073  lea edx, [ebp - 0x4dc] */
    c->edx = (uint32_t)((c->ebp+0xfffffb24u));
    /* 0040e079  push edx */
    PUSH32(c->edx);
    /* 0040e07a  mov byte ptr [ebp - 4], 0x97 */
    MR8(c->ebp+0xfffffffcu) = (0x97u);
    /* 0040e07e  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e081u); DISPATCH_CALL(c, _ct); }
    /* 0040e081  lea ecx, [ebp - 0x4dc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb24u));
    /* 0040e087  jmp 0x40d331 */
    goto L_0040d331;
L_0040e08c:; /* --- block --- */
    /* 0040e08c  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e090  jb 0x40e097 */
    if(CC_B) goto L_0040e097;
    goto L_0040e092;
L_0040e092:; /* --- block --- */
    /* 0040e092  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e095  jmp 0x40e09a */
    goto L_0040e09a;
L_0040e097:; /* --- block --- */
    /* 0040e097  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e09a  push esi */
    PUSH32(c->esi);
    /* 0040e09b  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e09du); DISPATCH_CALL(c, _ct); }
    /* 0040e09d  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e09f  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e0a2  lea ecx, [ebp - 0xa54] */
    c->ecx = (uint32_t)((c->ebp+0xfffff5acu));
    /* 0040e0a8  mov byte ptr [ebp - 0x7a], al */
    MR8(c->ebp+0xffffff86u) = ((uint8_t)c->eax);
    /* 0040e0ab  mov dword ptr [esp], 0xd27cd0 */
    MR32(c->esp) = (0xd27cd0u);
    /* 0040e0b2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e0b8u); DISPATCH_CALL(c, _ct); }
    /* 0040e0b8  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e0be  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e0c0  lea edx, [ebp - 0x7a] */
    c->edx = (uint32_t)((c->ebp+0xffffff86u));
    /* 0040e0c3  push edx */
    PUSH32(c->edx);
    /* 0040e0c4  lea edx, [ebp - 0xa54] */
    c->edx = (uint32_t)((c->ebp+0xfffff5acu));
    /* 0040e0ca  push edx */
    PUSH32(c->edx);
    /* 0040e0cb  mov byte ptr [ebp - 4], 0x98 */
    MR8(c->ebp+0xfffffffcu) = (0x98u);
    /* 0040e0cf  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e0d2u); DISPATCH_CALL(c, _ct); }
    /* 0040e0d2  lea ecx, [ebp - 0xa54] */
    c->ecx = (uint32_t)((c->ebp+0xfffff5acu));
    /* 0040e0d8  jmp 0x40d331 */
    goto L_0040d331;
L_0040e09a:; /* --- block --- */
    /* 0040e09a  push esi */
    PUSH32(c->esi);
    /* 0040e09b  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e09du); DISPATCH_CALL(c, _ct); }
    /* 0040e09d  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e09f  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e0a2  lea ecx, [ebp - 0xa54] */
    c->ecx = (uint32_t)((c->ebp+0xfffff5acu));
    /* 0040e0a8  mov byte ptr [ebp - 0x7a], al */
    MR8(c->ebp+0xffffff86u) = ((uint8_t)c->eax);
    /* 0040e0ab  mov dword ptr [esp], 0xd27cd0 */
    MR32(c->esp) = (0xd27cd0u);
    /* 0040e0b2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e0b8u); DISPATCH_CALL(c, _ct); }
    /* 0040e0b8  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e0be  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e0c0  lea edx, [ebp - 0x7a] */
    c->edx = (uint32_t)((c->ebp+0xffffff86u));
    /* 0040e0c3  push edx */
    PUSH32(c->edx);
    /* 0040e0c4  lea edx, [ebp - 0xa54] */
    c->edx = (uint32_t)((c->ebp+0xfffff5acu));
    /* 0040e0ca  push edx */
    PUSH32(c->edx);
    /* 0040e0cb  mov byte ptr [ebp - 4], 0x98 */
    MR8(c->ebp+0xfffffffcu) = (0x98u);
    /* 0040e0cf  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e0d2u); DISPATCH_CALL(c, _ct); }
    /* 0040e0d2  lea ecx, [ebp - 0xa54] */
    c->ecx = (uint32_t)((c->ebp+0xfffff5acu));
    /* 0040e0d8  jmp 0x40d331 */
    goto L_0040d331;
L_0040e0dd:; /* --- block --- */
    /* 0040e0dd  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040e0e0  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040e0e2  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040e0e5  push esi */
    PUSH32(c->esi);
    /* 0040e0e6  call dword ptr [0x12b9540] */
    { uint32_t _ct = MR32(0x12b9540u); PUSH32(0x40e0ecu); DISPATCH_CALL(c, _ct); }
    /* 0040e0ec  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040e0ef  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040e0f1  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040e0f4  mov byte ptr [ebp - 4], 0x99 */
    MR8(c->ebp+0xfffffffcu) = (0x99u);
    /* 0040e0f8  push 0xd27cdc */
    PUSH32(0xd27cdcu);
    /* 0040e0fd  jmp 0x40d504 */
    goto L_0040d504;
L_0040e102:; /* --- block --- */
    /* 0040e102  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e106  jb 0x40e10d */
    if(CC_B) goto L_0040e10d;
    goto L_0040e108;
L_0040e108:; /* --- block --- */
    /* 0040e108  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e10b  jmp 0x40e110 */
    goto L_0040e110;
L_0040e10d:; /* --- block --- */
    /* 0040e10d  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e110  push esi */
    PUSH32(c->esi);
    /* 0040e111  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e113u); DISPATCH_CALL(c, _ct); }
    /* 0040e113  lea ecx, [ebp - 0x514] */
    c->ecx = (uint32_t)((c->ebp+0xfffffaecu));
    /* 0040e119  mov dword ptr [ebp - 0x134], eax */
    MR32(c->ebp+0xfffffeccu) = (c->eax);
    /* 0040e11f  mov dword ptr [esp], 0xd27cec */
    MR32(c->esp) = (0xd27cecu);
    /* 0040e126  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e12cu); DISPATCH_CALL(c, _ct); }
    /* 0040e12c  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e132  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e134  lea edx, [ebp - 0x134] */
    c->edx = (uint32_t)((c->ebp+0xfffffeccu));
    /* 0040e13a  push edx */
    PUSH32(c->edx);
    /* 0040e13b  lea edx, [ebp - 0x514] */
    c->edx = (uint32_t)((c->ebp+0xfffffaecu));
    /* 0040e141  push edx */
    PUSH32(c->edx);
    /* 0040e142  mov byte ptr [ebp - 4], 0x9a */
    MR8(c->ebp+0xfffffffcu) = (0x9au);
    /* 0040e146  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40e149u); DISPATCH_CALL(c, _ct); }
    /* 0040e149  lea ecx, [ebp - 0x514] */
    c->ecx = (uint32_t)((c->ebp+0xfffffaecu));
    /* 0040e14f  jmp 0x40d331 */
    goto L_0040d331;
L_0040e110:; /* --- block --- */
    /* 0040e110  push esi */
    PUSH32(c->esi);
    /* 0040e111  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e113u); DISPATCH_CALL(c, _ct); }
    /* 0040e113  lea ecx, [ebp - 0x514] */
    c->ecx = (uint32_t)((c->ebp+0xfffffaecu));
    /* 0040e119  mov dword ptr [ebp - 0x134], eax */
    MR32(c->ebp+0xfffffeccu) = (c->eax);
    /* 0040e11f  mov dword ptr [esp], 0xd27cec */
    MR32(c->esp) = (0xd27cecu);
    /* 0040e126  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e12cu); DISPATCH_CALL(c, _ct); }
    /* 0040e12c  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e132  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e134  lea edx, [ebp - 0x134] */
    c->edx = (uint32_t)((c->ebp+0xfffffeccu));
    /* 0040e13a  push edx */
    PUSH32(c->edx);
    /* 0040e13b  lea edx, [ebp - 0x514] */
    c->edx = (uint32_t)((c->ebp+0xfffffaecu));
    /* 0040e141  push edx */
    PUSH32(c->edx);
    /* 0040e142  mov byte ptr [ebp - 4], 0x9a */
    MR8(c->ebp+0xfffffffcu) = (0x9au);
    /* 0040e146  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40e149u); DISPATCH_CALL(c, _ct); }
    /* 0040e149  lea ecx, [ebp - 0x514] */
    c->ecx = (uint32_t)((c->ebp+0xfffffaecu));
    /* 0040e14f  jmp 0x40d331 */
    goto L_0040d331;
L_0040e154:; /* --- block --- */
    /* 0040e154  push 0xd27cf8 */
    PUSH32(0xd27cf8u);
    /* 0040e159  lea ecx, [ebp - 0x824] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7dcu));
    /* 0040e15f  mov byte ptr [ebp - 0x5e], 1 */
    MR8(c->ebp+0xffffffa2u) = (0x1u);
    /* 0040e163  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e169u); DISPATCH_CALL(c, _ct); }
    /* 0040e169  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e16f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e171  lea edx, [ebp - 0x5e] */
    c->edx = (uint32_t)((c->ebp+0xffffffa2u));
    /* 0040e174  push edx */
    PUSH32(c->edx);
    /* 0040e175  lea edx, [ebp - 0x824] */
    c->edx = (uint32_t)((c->ebp+0xfffff7dcu));
    /* 0040e17b  push edx */
    PUSH32(c->edx);
    /* 0040e17c  mov byte ptr [ebp - 4], 0x9b */
    MR8(c->ebp+0xfffffffcu) = (0x9bu);
    /* 0040e180  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e183u); DISPATCH_CALL(c, _ct); }
    /* 0040e183  lea ecx, [ebp - 0x824] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7dcu));
    /* 0040e189  jmp 0x40d331 */
    goto L_0040d331;
L_0040e18e:; /* --- block --- */
    /* 0040e18e  push 0xd27d04 */
    PUSH32(0xd27d04u);
    /* 0040e193  lea ecx, [ebp - 0x54c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffab4u));
    /* 0040e199  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e19fu); DISPATCH_CALL(c, _ct); }
    /* 0040e19f  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e1a5  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e1a7  push esi */
    PUSH32(c->esi);
    /* 0040e1a8  lea edx, [ebp - 0x54c] */
    c->edx = (uint32_t)((c->ebp+0xfffffab4u));
    /* 0040e1ae  push edx */
    PUSH32(c->edx);
    /* 0040e1af  mov byte ptr [ebp - 4], 0x9c */
    MR8(c->ebp+0xfffffffcu) = (0x9cu);
    /* 0040e1b3  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e1b6u); DISPATCH_CALL(c, _ct); }
    /* 0040e1b6  lea ecx, [ebp - 0x54c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffab4u));
    /* 0040e1bc  jmp 0x40d331 */
    goto L_0040d331;
L_0040e1c1:; /* --- block --- */
    /* 0040e1c1  mov eax, dword ptr [0x12b95c8] */
    c->eax = (uint32_t)(MR32(0x12b95c8u));
    /* 0040e1c6  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 0040e1c8  push 4 */
    PUSH32(0x4u);
    /* 0040e1ca  push eax */
    PUSH32(c->eax);
    /* 0040e1cb  push 0xd27d10 */
    PUSH32(0xd27d10u);
    /* 0040e1d0  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040e1d2  call dword ptr [0x12b95c4] */
    { uint32_t _ct = MR32(0x12b95c4u); PUSH32(0x40e1d8u); DISPATCH_CALL(c, _ct); }
    /* 0040e1d8  mov ecx, dword ptr [0x12b95c8] */
    c->ecx = (uint32_t)(MR32(0x12b95c8u));
    /* 0040e1de  cmp eax, dword ptr [ecx] */
    { uint32_t _a=c->eax,_b=MR32(c->ecx),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e1e0  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040e1e6;
L_0040e1e6:; /* --- block --- */
    /* 0040e1e6  push 0xd27d18 */
    PUSH32(0xd27d18u);
    /* 0040e1eb  lea ecx, [ebp - 0x9ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffff654u));
    /* 0040e1f1  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e1f7u); DISPATCH_CALL(c, _ct); }
    /* 0040e1f7  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e1fd  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e1ff  push esi */
    PUSH32(c->esi);
    /* 0040e200  lea edx, [ebp - 0x9ac] */
    c->edx = (uint32_t)((c->ebp+0xfffff654u));
    /* 0040e206  push edx */
    PUSH32(c->edx);
    /* 0040e207  mov byte ptr [ebp - 4], 0x9d */
    MR8(c->ebp+0xfffffffcu) = (0x9du);
    /* 0040e20b  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e20eu); DISPATCH_CALL(c, _ct); }
    /* 0040e20e  lea ecx, [ebp - 0x9ac] */
    c->ecx = (uint32_t)((c->ebp+0xfffff654u));
    /* 0040e214  jmp 0x40d331 */
    goto L_0040d331;
L_0040e219:; /* --- block --- */
    /* 0040e219  mov eax, dword ptr [0x12b95c8] */
    c->eax = (uint32_t)(MR32(0x12b95c8u));
    /* 0040e21e  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 0040e220  push 4 */
    PUSH32(0x4u);
    /* 0040e222  push eax */
    PUSH32(c->eax);
    /* 0040e223  push 0xd27d24 */
    PUSH32(0xd27d24u);
    /* 0040e228  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040e22a  call dword ptr [0x12b95c4] */
    { uint32_t _ct = MR32(0x12b95c4u); PUSH32(0x40e230u); DISPATCH_CALL(c, _ct); }
    /* 0040e230  mov ecx, dword ptr [0x12b95c8] */
    c->ecx = (uint32_t)(MR32(0x12b95c8u));
    /* 0040e236  cmp eax, dword ptr [ecx] */
    { uint32_t _a=c->eax,_b=MR32(c->ecx),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e238  je 0x40edaf */
    if(CC_E) goto L_0040edaf;
    goto L_0040e23e;
L_0040e23e:; /* --- block --- */
    /* 0040e23e  push 0xd27d2c */
    PUSH32(0xd27d2cu);
    /* 0040e243  lea ecx, [ebp - 0x584] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa7cu));
    /* 0040e249  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e24fu); DISPATCH_CALL(c, _ct); }
    /* 0040e24f  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e255  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e257  push esi */
    PUSH32(c->esi);
    /* 0040e258  lea edx, [ebp - 0x584] */
    c->edx = (uint32_t)((c->ebp+0xfffffa7cu));
    /* 0040e25e  push edx */
    PUSH32(c->edx);
    /* 0040e25f  mov byte ptr [ebp - 4], 0x9e */
    MR8(c->ebp+0xfffffffcu) = (0x9eu);
    /* 0040e263  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e266u); DISPATCH_CALL(c, _ct); }
    /* 0040e266  lea ecx, [ebp - 0x584] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa7cu));
    /* 0040e26c  jmp 0x40d331 */
    goto L_0040d331;
L_0040e271:; /* --- block --- */
    /* 0040e271  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e275  jb 0x40e27c */
    if(CC_B) goto L_0040e27c;
    goto L_0040e277;
L_0040e277:; /* --- block --- */
    /* 0040e277  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e27a  jmp 0x40e27f */
    goto L_0040e27f;
L_0040e27c:; /* --- block --- */
    /* 0040e27c  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e27f  push esi */
    PUSH32(c->esi);
    /* 0040e280  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e282u); DISPATCH_CALL(c, _ct); }
    /* 0040e282  lea ecx, [ebp - 0x85c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7a4u));
    /* 0040e288  mov dword ptr [ebp - 0x68], eax */
    MR32(c->ebp+0xffffff98u) = (c->eax);
    /* 0040e28b  mov dword ptr [esp], 0xd27d30 */
    MR32(c->esp) = (0xd27d30u);
    /* 0040e292  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e298u); DISPATCH_CALL(c, _ct); }
    /* 0040e298  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e29e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e2a0  lea edx, [ebp - 0x68] */
    c->edx = (uint32_t)((c->ebp+0xffffff98u));
    /* 0040e2a3  push edx */
    PUSH32(c->edx);
    /* 0040e2a4  lea edx, [ebp - 0x85c] */
    c->edx = (uint32_t)((c->ebp+0xfffff7a4u));
    /* 0040e2aa  push edx */
    PUSH32(c->edx);
    /* 0040e2ab  mov byte ptr [ebp - 4], 0x9f */
    MR8(c->ebp+0xfffffffcu) = (0x9fu);
    /* 0040e2af  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40e2b2u); DISPATCH_CALL(c, _ct); }
    /* 0040e2b2  lea ecx, [ebp - 0x85c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7a4u));
    /* 0040e2b8  jmp 0x40d331 */
    goto L_0040d331;
L_0040e27f:; /* --- block --- */
    /* 0040e27f  push esi */
    PUSH32(c->esi);
    /* 0040e280  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e282u); DISPATCH_CALL(c, _ct); }
    /* 0040e282  lea ecx, [ebp - 0x85c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7a4u));
    /* 0040e288  mov dword ptr [ebp - 0x68], eax */
    MR32(c->ebp+0xffffff98u) = (c->eax);
    /* 0040e28b  mov dword ptr [esp], 0xd27d30 */
    MR32(c->esp) = (0xd27d30u);
    /* 0040e292  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e298u); DISPATCH_CALL(c, _ct); }
    /* 0040e298  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e29e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e2a0  lea edx, [ebp - 0x68] */
    c->edx = (uint32_t)((c->ebp+0xffffff98u));
    /* 0040e2a3  push edx */
    PUSH32(c->edx);
    /* 0040e2a4  lea edx, [ebp - 0x85c] */
    c->edx = (uint32_t)((c->ebp+0xfffff7a4u));
    /* 0040e2aa  push edx */
    PUSH32(c->edx);
    /* 0040e2ab  mov byte ptr [ebp - 4], 0x9f */
    MR8(c->ebp+0xfffffffcu) = (0x9fu);
    /* 0040e2af  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40e2b2u); DISPATCH_CALL(c, _ct); }
    /* 0040e2b2  lea ecx, [ebp - 0x85c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7a4u));
    /* 0040e2b8  jmp 0x40d331 */
    goto L_0040d331;
L_0040e2bd:; /* --- block --- */
    /* 0040e2bd  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e2c1  jb 0x40e2c8 */
    if(CC_B) goto L_0040e2c8;
    goto L_0040e2c3;
L_0040e2c3:; /* --- block --- */
    /* 0040e2c3  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e2c6  jmp 0x40e2cb */
    goto L_0040e2cb;
L_0040e2c8:; /* --- block --- */
    /* 0040e2c8  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e2cb  push esi */
    PUSH32(c->esi);
    /* 0040e2cc  lea ecx, [ebp - 0xac4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff53cu));
    /* 0040e2d2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e2d8u); DISPATCH_CALL(c, _ct); }
    /* 0040e2d8  push 0xd27d48 */
    PUSH32(0xd27d48u);
    /* 0040e2dd  lea ecx, [ebp - 0x5bc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa44u));
    /* 0040e2e3  mov byte ptr [ebp - 4], 0xa0 */
    MR8(c->ebp+0xfffffffcu) = (0xa0u);
    /* 0040e2e7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e2edu); DISPATCH_CALL(c, _ct); }
    /* 0040e2ed  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e2f3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e2f5  lea edx, [ebp - 0xac4] */
    c->edx = (uint32_t)((c->ebp+0xfffff53cu));
    /* 0040e2fb  push edx */
    PUSH32(c->edx);
    /* 0040e2fc  lea edx, [ebp - 0x5bc] */
    c->edx = (uint32_t)((c->ebp+0xfffffa44u));
    /* 0040e302  push edx */
    PUSH32(c->edx);
    /* 0040e303  mov byte ptr [ebp - 4], 0xa1 */
    MR8(c->ebp+0xfffffffcu) = (0xa1u);
    /* 0040e307  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e30au); DISPATCH_CALL(c, _ct); }
    /* 0040e30a  lea ecx, [ebp - 0x5bc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa44u));
    /* 0040e310  mov byte ptr [ebp - 4], 0xa0 */
    MR8(c->ebp+0xfffffffcu) = (0xa0u);
    /* 0040e314  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e31au); DISPATCH_CALL(c, _ct); }
    /* 0040e31a  lea ecx, [ebp - 0xac4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff53cu));
    /* 0040e320  jmp 0x40d331 */
    goto L_0040d331;
L_0040e2cb:; /* --- block --- */
    /* 0040e2cb  push esi */
    PUSH32(c->esi);
    /* 0040e2cc  lea ecx, [ebp - 0xac4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff53cu));
    /* 0040e2d2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e2d8u); DISPATCH_CALL(c, _ct); }
    /* 0040e2d8  push 0xd27d48 */
    PUSH32(0xd27d48u);
    /* 0040e2dd  lea ecx, [ebp - 0x5bc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa44u));
    /* 0040e2e3  mov byte ptr [ebp - 4], 0xa0 */
    MR8(c->ebp+0xfffffffcu) = (0xa0u);
    /* 0040e2e7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e2edu); DISPATCH_CALL(c, _ct); }
    /* 0040e2ed  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e2f3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e2f5  lea edx, [ebp - 0xac4] */
    c->edx = (uint32_t)((c->ebp+0xfffff53cu));
    /* 0040e2fb  push edx */
    PUSH32(c->edx);
    /* 0040e2fc  lea edx, [ebp - 0x5bc] */
    c->edx = (uint32_t)((c->ebp+0xfffffa44u));
    /* 0040e302  push edx */
    PUSH32(c->edx);
    /* 0040e303  mov byte ptr [ebp - 4], 0xa1 */
    MR8(c->ebp+0xfffffffcu) = (0xa1u);
    /* 0040e307  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e30au); DISPATCH_CALL(c, _ct); }
    /* 0040e30a  lea ecx, [ebp - 0x5bc] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa44u));
    /* 0040e310  mov byte ptr [ebp - 4], 0xa0 */
    MR8(c->ebp+0xfffffffcu) = (0xa0u);
    /* 0040e314  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e31au); DISPATCH_CALL(c, _ct); }
    /* 0040e31a  lea ecx, [ebp - 0xac4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff53cu));
    /* 0040e320  jmp 0x40d331 */
    goto L_0040d331;
L_0040e325:; /* --- block --- */
    /* 0040e325  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e329  jb 0x40e330 */
    if(CC_B) goto L_0040e330;
    goto L_0040e32b;
L_0040e32b:; /* --- block --- */
    /* 0040e32b  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e32e  jmp 0x40e333 */
    goto L_0040e333;
L_0040e330:; /* --- block --- */
    /* 0040e330  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e333  push esi */
    PUSH32(c->esi);
    /* 0040e334  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e336u); DISPATCH_CALL(c, _ct); }
    /* 0040e336  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e338  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e33b  lea ecx, [ebp - 0x5f4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa0cu));
    /* 0040e341  mov byte ptr [ebp - 0x7b], al */
    MR8(c->ebp+0xffffff85u) = ((uint8_t)c->eax);
    /* 0040e344  mov dword ptr [esp], 0xd27d58 */
    MR32(c->esp) = (0xd27d58u);
    /* 0040e34b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e351u); DISPATCH_CALL(c, _ct); }
    /* 0040e351  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e357  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e359  lea edx, [ebp - 0x7b] */
    c->edx = (uint32_t)((c->ebp+0xffffff85u));
    /* 0040e35c  push edx */
    PUSH32(c->edx);
    /* 0040e35d  lea edx, [ebp - 0x5f4] */
    c->edx = (uint32_t)((c->ebp+0xfffffa0cu));
    /* 0040e363  push edx */
    PUSH32(c->edx);
    /* 0040e364  mov byte ptr [ebp - 4], 0xa2 */
    MR8(c->ebp+0xfffffffcu) = (0xa2u);
    /* 0040e368  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e36bu); DISPATCH_CALL(c, _ct); }
    /* 0040e36b  lea ecx, [ebp - 0x5f4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa0cu));
    /* 0040e371  jmp 0x40d331 */
    goto L_0040d331;
L_0040e333:; /* --- block --- */
    /* 0040e333  push esi */
    PUSH32(c->esi);
    /* 0040e334  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e336u); DISPATCH_CALL(c, _ct); }
    /* 0040e336  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e338  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e33b  lea ecx, [ebp - 0x5f4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa0cu));
    /* 0040e341  mov byte ptr [ebp - 0x7b], al */
    MR8(c->ebp+0xffffff85u) = ((uint8_t)c->eax);
    /* 0040e344  mov dword ptr [esp], 0xd27d58 */
    MR32(c->esp) = (0xd27d58u);
    /* 0040e34b  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e351u); DISPATCH_CALL(c, _ct); }
    /* 0040e351  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e357  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e359  lea edx, [ebp - 0x7b] */
    c->edx = (uint32_t)((c->ebp+0xffffff85u));
    /* 0040e35c  push edx */
    PUSH32(c->edx);
    /* 0040e35d  lea edx, [ebp - 0x5f4] */
    c->edx = (uint32_t)((c->ebp+0xfffffa0cu));
    /* 0040e363  push edx */
    PUSH32(c->edx);
    /* 0040e364  mov byte ptr [ebp - 4], 0xa2 */
    MR8(c->ebp+0xfffffffcu) = (0xa2u);
    /* 0040e368  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e36bu); DISPATCH_CALL(c, _ct); }
    /* 0040e36b  lea ecx, [ebp - 0x5f4] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa0cu));
    /* 0040e371  jmp 0x40d331 */
    goto L_0040d331;
L_0040e376:; /* --- block --- */
    /* 0040e376  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e37a  jb 0x40e381 */
    if(CC_B) goto L_0040e381;
    goto L_0040e37c;
L_0040e37c:; /* --- block --- */
    /* 0040e37c  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e37f  jmp 0x40e384 */
    goto L_0040e384;
L_0040e381:; /* --- block --- */
    /* 0040e381  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e384  push esi */
    PUSH32(c->esi);
    /* 0040e385  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e387u); DISPATCH_CALL(c, _ct); }
    /* 0040e387  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e389  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e38c  lea ecx, [ebp - 0x894] */
    c->ecx = (uint32_t)((c->ebp+0xfffff76cu));
    /* 0040e392  mov byte ptr [ebp - 0x60], al */
    MR8(c->ebp+0xffffffa0u) = ((uint8_t)c->eax);
    /* 0040e395  mov dword ptr [esp], 0xd27d6c */
    MR32(c->esp) = (0xd27d6cu);
    /* 0040e39c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e3a2u); DISPATCH_CALL(c, _ct); }
    /* 0040e3a2  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e3a8  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e3aa  lea edx, [ebp - 0x60] */
    c->edx = (uint32_t)((c->ebp+0xffffffa0u));
    /* 0040e3ad  push edx */
    PUSH32(c->edx);
    /* 0040e3ae  lea edx, [ebp - 0x894] */
    c->edx = (uint32_t)((c->ebp+0xfffff76cu));
    /* 0040e3b4  push edx */
    PUSH32(c->edx);
    /* 0040e3b5  mov byte ptr [ebp - 4], 0xa3 */
    MR8(c->ebp+0xfffffffcu) = (0xa3u);
    /* 0040e3b9  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e3bcu); DISPATCH_CALL(c, _ct); }
    /* 0040e3bc  lea ecx, [ebp - 0x894] */
    c->ecx = (uint32_t)((c->ebp+0xfffff76cu));
    /* 0040e3c2  jmp 0x40d331 */
    goto L_0040d331;
L_0040e384:; /* --- block --- */
    /* 0040e384  push esi */
    PUSH32(c->esi);
    /* 0040e385  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e387u); DISPATCH_CALL(c, _ct); }
    /* 0040e387  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e389  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e38c  lea ecx, [ebp - 0x894] */
    c->ecx = (uint32_t)((c->ebp+0xfffff76cu));
    /* 0040e392  mov byte ptr [ebp - 0x60], al */
    MR8(c->ebp+0xffffffa0u) = ((uint8_t)c->eax);
    /* 0040e395  mov dword ptr [esp], 0xd27d6c */
    MR32(c->esp) = (0xd27d6cu);
    /* 0040e39c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e3a2u); DISPATCH_CALL(c, _ct); }
    /* 0040e3a2  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e3a8  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e3aa  lea edx, [ebp - 0x60] */
    c->edx = (uint32_t)((c->ebp+0xffffffa0u));
    /* 0040e3ad  push edx */
    PUSH32(c->edx);
    /* 0040e3ae  lea edx, [ebp - 0x894] */
    c->edx = (uint32_t)((c->ebp+0xfffff76cu));
    /* 0040e3b4  push edx */
    PUSH32(c->edx);
    /* 0040e3b5  mov byte ptr [ebp - 4], 0xa3 */
    MR8(c->ebp+0xfffffffcu) = (0xa3u);
    /* 0040e3b9  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e3bcu); DISPATCH_CALL(c, _ct); }
    /* 0040e3bc  lea ecx, [ebp - 0x894] */
    c->ecx = (uint32_t)((c->ebp+0xfffff76cu));
    /* 0040e3c2  jmp 0x40d331 */
    goto L_0040d331;
L_0040e3c7:; /* --- block --- */
    /* 0040e3c7  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e3cb  jb 0x40e3d2 */
    if(CC_B) goto L_0040e3d2;
    goto L_0040e3cd;
L_0040e3cd:; /* --- block --- */
    /* 0040e3cd  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e3d0  jmp 0x40e3d5 */
    goto L_0040e3d5;
L_0040e3d2:; /* --- block --- */
    /* 0040e3d2  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e3d5  push esi */
    PUSH32(c->esi);
    /* 0040e3d6  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e3d8u); DISPATCH_CALL(c, _ct); }
    /* 0040e3d8  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e3da  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e3dd  lea ecx, [ebp - 0x62c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff9d4u));
    /* 0040e3e3  mov byte ptr [ebp - 0x7c], al */
    MR8(c->ebp+0xffffff84u) = ((uint8_t)c->eax);
    /* 0040e3e6  mov dword ptr [esp], 0xd27d80 */
    MR32(c->esp) = (0xd27d80u);
    /* 0040e3ed  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e3f3u); DISPATCH_CALL(c, _ct); }
    /* 0040e3f3  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e3f9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e3fb  lea edx, [ebp - 0x7c] */
    c->edx = (uint32_t)((c->ebp+0xffffff84u));
    /* 0040e3fe  push edx */
    PUSH32(c->edx);
    /* 0040e3ff  lea edx, [ebp - 0x62c] */
    c->edx = (uint32_t)((c->ebp+0xfffff9d4u));
    /* 0040e405  push edx */
    PUSH32(c->edx);
    /* 0040e406  mov byte ptr [ebp - 4], 0xa4 */
    MR8(c->ebp+0xfffffffcu) = (0xa4u);
    /* 0040e40a  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e40du); DISPATCH_CALL(c, _ct); }
    /* 0040e40d  lea ecx, [ebp - 0x62c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff9d4u));
    /* 0040e413  jmp 0x40d331 */
    goto L_0040d331;
L_0040e3d5:; /* --- block --- */
    /* 0040e3d5  push esi */
    PUSH32(c->esi);
    /* 0040e3d6  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e3d8u); DISPATCH_CALL(c, _ct); }
    /* 0040e3d8  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e3da  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e3dd  lea ecx, [ebp - 0x62c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff9d4u));
    /* 0040e3e3  mov byte ptr [ebp - 0x7c], al */
    MR8(c->ebp+0xffffff84u) = ((uint8_t)c->eax);
    /* 0040e3e6  mov dword ptr [esp], 0xd27d80 */
    MR32(c->esp) = (0xd27d80u);
    /* 0040e3ed  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e3f3u); DISPATCH_CALL(c, _ct); }
    /* 0040e3f3  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e3f9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e3fb  lea edx, [ebp - 0x7c] */
    c->edx = (uint32_t)((c->ebp+0xffffff84u));
    /* 0040e3fe  push edx */
    PUSH32(c->edx);
    /* 0040e3ff  lea edx, [ebp - 0x62c] */
    c->edx = (uint32_t)((c->ebp+0xfffff9d4u));
    /* 0040e405  push edx */
    PUSH32(c->edx);
    /* 0040e406  mov byte ptr [ebp - 4], 0xa4 */
    MR8(c->ebp+0xfffffffcu) = (0xa4u);
    /* 0040e40a  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e40du); DISPATCH_CALL(c, _ct); }
    /* 0040e40d  lea ecx, [ebp - 0x62c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff9d4u));
    /* 0040e413  jmp 0x40d331 */
    goto L_0040d331;
L_0040e418:; /* --- block --- */
    /* 0040e418  push 0xd27d8c */
    PUSH32(0xd27d8cu);
    /* 0040e41d  lea ecx, [ebp - 0x9e4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff61cu));
    /* 0040e423  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e429u); DISPATCH_CALL(c, _ct); }
    /* 0040e429  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e42f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e431  push esi */
    PUSH32(c->esi);
    /* 0040e432  lea edx, [ebp - 0x9e4] */
    c->edx = (uint32_t)((c->ebp+0xfffff61cu));
    /* 0040e438  push edx */
    PUSH32(c->edx);
    /* 0040e439  mov byte ptr [ebp - 4], 0xa5 */
    MR8(c->ebp+0xfffffffcu) = (0xa5u);
    /* 0040e43d  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e440u); DISPATCH_CALL(c, _ct); }
    /* 0040e440  lea ecx, [ebp - 0x9e4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff61cu));
    /* 0040e446  jmp 0x40d331 */
    goto L_0040d331;
L_0040e44b:; /* --- block --- */
    /* 0040e44b  push 0xd27da0 */
    PUSH32(0xd27da0u);
    /* 0040e450  lea ecx, [ebp - 0x434] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbccu));
    /* 0040e456  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e45cu); DISPATCH_CALL(c, _ct); }
    /* 0040e45c  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e462  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e464  push esi */
    PUSH32(c->esi);
    /* 0040e465  lea edx, [ebp - 0x434] */
    c->edx = (uint32_t)((c->ebp+0xfffffbccu));
    /* 0040e46b  push edx */
    PUSH32(c->edx);
    /* 0040e46c  mov byte ptr [ebp - 4], 0xa6 */
    MR8(c->ebp+0xfffffffcu) = (0xa6u);
    /* 0040e470  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e473u); DISPATCH_CALL(c, _ct); }
    /* 0040e473  lea ecx, [ebp - 0x434] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbccu));
    /* 0040e479  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040e47d  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e483u); DISPATCH_CALL(c, _ct); }
    /* 0040e483  mov ecx, dword ptr [ebp - 0x50] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffb0u));
    /* 0040e486  add ecx, 0x4c */
    { uint32_t _a=c->ecx,_b=0x4cu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0040e489  jmp 0x40d347 */
    goto L_0040d347;
L_0040e483:; /* --- block --- */
    /* 0040e483  mov ecx, dword ptr [ebp - 0x50] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffb0u));
    /* 0040e486  add ecx, 0x4c */
    { uint32_t _a=c->ecx,_b=0x4cu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0040e489  jmp 0x40d347 */
    goto L_0040d347;
L_0040e48e:; /* --- block --- */
    /* 0040e48e  push 0xd27dac */
    PUSH32(0xd27dacu);
    /* 0040e493  lea ecx, [ebp - 0x8cc] */
    c->ecx = (uint32_t)((c->ebp+0xfffff734u));
    /* 0040e499  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e49fu); DISPATCH_CALL(c, _ct); }
    /* 0040e49f  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e4a5  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e4a7  push esi */
    PUSH32(c->esi);
    /* 0040e4a8  lea edx, [ebp - 0x8cc] */
    c->edx = (uint32_t)((c->ebp+0xfffff734u));
    /* 0040e4ae  push edx */
    PUSH32(c->edx);
    /* 0040e4af  mov byte ptr [ebp - 4], 0xa7 */
    MR8(c->ebp+0xfffffffcu) = (0xa7u);
    /* 0040e4b3  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e4b6u); DISPATCH_CALL(c, _ct); }
    /* 0040e4b6  lea ecx, [ebp - 0x8cc] */
    c->ecx = (uint32_t)((c->ebp+0xfffff734u));
    /* 0040e4bc  jmp 0x40d331 */
    goto L_0040d331;
L_0040e4c1:; /* --- block --- */
    /* 0040e4c1  push 0xd27db8 */
    PUSH32(0xd27db8u);
    /* 0040e4c6  lea ecx, [ebp - 0x69c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff964u));
    /* 0040e4cc  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e4d2u); DISPATCH_CALL(c, _ct); }
    /* 0040e4d2  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e4d8  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e4da  push esi */
    PUSH32(c->esi);
    /* 0040e4db  lea edx, [ebp - 0x69c] */
    c->edx = (uint32_t)((c->ebp+0xfffff964u));
    /* 0040e4e1  push edx */
    PUSH32(c->edx);
    /* 0040e4e2  mov byte ptr [ebp - 4], 0xa8 */
    MR8(c->ebp+0xfffffffcu) = (0xa8u);
    /* 0040e4e6  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e4e9u); DISPATCH_CALL(c, _ct); }
    /* 0040e4e9  lea ecx, [ebp - 0x69c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff964u));
    /* 0040e4ef  jmp 0x40d331 */
    goto L_0040d331;
L_0040e4f4:; /* --- block --- */
    /* 0040e4f4  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e4f8  jb 0x40e4ff */
    if(CC_B) goto L_0040e4ff;
    goto L_0040e4fa;
L_0040e4fa:; /* --- block --- */
    /* 0040e4fa  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e4fd  jmp 0x40e502 */
    goto L_0040e502;
L_0040e4ff:; /* --- block --- */
    /* 0040e4ff  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e502  push esi */
    PUSH32(c->esi);
    /* 0040e503  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e505u); DISPATCH_CALL(c, _ct); }
    /* 0040e505  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e507  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e50a  lea ecx, [ebp - 0xa8c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff574u));
    /* 0040e510  mov byte ptr [ebp - 0x62], al */
    MR8(c->ebp+0xffffff9eu) = ((uint8_t)c->eax);
    /* 0040e513  mov dword ptr [esp], 0xd27dc4 */
    MR32(c->esp) = (0xd27dc4u);
    /* 0040e51a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e520u); DISPATCH_CALL(c, _ct); }
    /* 0040e520  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e526  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e528  lea edx, [ebp - 0x62] */
    c->edx = (uint32_t)((c->ebp+0xffffff9eu));
    /* 0040e52b  push edx */
    PUSH32(c->edx);
    /* 0040e52c  lea edx, [ebp - 0xa8c] */
    c->edx = (uint32_t)((c->ebp+0xfffff574u));
    /* 0040e532  push edx */
    PUSH32(c->edx);
    /* 0040e533  mov byte ptr [ebp - 4], 0xa9 */
    MR8(c->ebp+0xfffffffcu) = (0xa9u);
    /* 0040e537  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e53au); DISPATCH_CALL(c, _ct); }
    /* 0040e53a  lea ecx, [ebp - 0xa8c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff574u));
    /* 0040e540  jmp 0x40d331 */
    goto L_0040d331;
L_0040e502:; /* --- block --- */
    /* 0040e502  push esi */
    PUSH32(c->esi);
    /* 0040e503  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e505u); DISPATCH_CALL(c, _ct); }
    /* 0040e505  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e507  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e50a  lea ecx, [ebp - 0xa8c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff574u));
    /* 0040e510  mov byte ptr [ebp - 0x62], al */
    MR8(c->ebp+0xffffff9eu) = ((uint8_t)c->eax);
    /* 0040e513  mov dword ptr [esp], 0xd27dc4 */
    MR32(c->esp) = (0xd27dc4u);
    /* 0040e51a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e520u); DISPATCH_CALL(c, _ct); }
    /* 0040e520  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e526  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e528  lea edx, [ebp - 0x62] */
    c->edx = (uint32_t)((c->ebp+0xffffff9eu));
    /* 0040e52b  push edx */
    PUSH32(c->edx);
    /* 0040e52c  lea edx, [ebp - 0xa8c] */
    c->edx = (uint32_t)((c->ebp+0xfffff574u));
    /* 0040e532  push edx */
    PUSH32(c->edx);
    /* 0040e533  mov byte ptr [ebp - 4], 0xa9 */
    MR8(c->ebp+0xfffffffcu) = (0xa9u);
    /* 0040e537  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e53au); DISPATCH_CALL(c, _ct); }
    /* 0040e53a  lea ecx, [ebp - 0xa8c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff574u));
    /* 0040e540  jmp 0x40d331 */
    goto L_0040d331;
L_0040e545:; /* --- block --- */
    /* 0040e545  push 0xd27dd0 */
    PUSH32(0xd27dd0u);
    /* 0040e54a  lea ecx, [ebp - 0x6d4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff92cu));
    /* 0040e550  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e556u); DISPATCH_CALL(c, _ct); }
    /* 0040e556  lea edx, [ebp - 0x6d4] */
    c->edx = (uint32_t)((c->ebp+0xfffff92cu));
    /* 0040e55c  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040e55e  mov byte ptr [ebp - 4], 0xaa */
    MR8(c->ebp+0xfffffffcu) = (0xaau);
    /* 0040e562  call 0x85945a */
    PUSH32(0x40e567u); sub_0085945a(c);
    /* 0040e567  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0040e569  neg ebx */
    { uint32_t _a=c->ebx,_r=(uint32_t)0-_a; FLAGS_SUB_M((uint32_t)0,_a,_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    /* 0040e56b  sbb bl, bl */
    { uint32_t _ci=c->cf&1u,_a=(uint8_t)c->ebx,_b=(uint8_t)c->ebx,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,8,0x01u); c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e56d  lea ecx, [ebp - 0x6d4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff92cu));
    /* 0040e573  inc bl */
    { uint32_t _a=(uint8_t)c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,8,0x3fu|F_CF); c->cf=_cf; c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e575  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040e579  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e57fu); DISPATCH_CALL(c, _ct); }
    /* 0040e57f  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040e581  je 0x40e5e1 */
    if(CC_E) goto L_0040e5e1;
    goto L_0040e583;
L_0040e583:; /* --- block --- */
    /* 0040e583  push 0xd27dd8 */
    PUSH32(0xd27dd8u);
    /* 0040e588  lea ecx, [ebp - 0x70c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8f4u));
    /* 0040e58e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e594u); DISPATCH_CALL(c, _ct); }
    /* 0040e594  push 0xd27de0 */
    PUSH32(0xd27de0u);
    /* 0040e599  lea ecx, [ebp - 0x904] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6fcu));
    /* 0040e59f  mov byte ptr [ebp - 4], 0xab */
    MR8(c->ebp+0xfffffffcu) = (0xabu);
    /* 0040e5a3  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e5a9u); DISPATCH_CALL(c, _ct); }
    /* 0040e5a9  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e5af  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e5b1  lea edx, [ebp - 0x70c] */
    c->edx = (uint32_t)((c->ebp+0xfffff8f4u));
    /* 0040e5b7  push edx */
    PUSH32(c->edx);
    /* 0040e5b8  lea edx, [ebp - 0x904] */
    c->edx = (uint32_t)((c->ebp+0xfffff6fcu));
    /* 0040e5be  push edx */
    PUSH32(c->edx);
    /* 0040e5bf  mov byte ptr [ebp - 4], 0xac */
    MR8(c->ebp+0xfffffffcu) = (0xacu);
    /* 0040e5c3  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e5c6u); DISPATCH_CALL(c, _ct); }
    /* 0040e5c6  lea ecx, [ebp - 0x904] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6fcu));
    /* 0040e5cc  mov byte ptr [ebp - 4], 0xab */
    MR8(c->ebp+0xfffffffcu) = (0xabu);
    /* 0040e5d0  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e5d6u); DISPATCH_CALL(c, _ct); }
    /* 0040e5d6  lea ecx, [ebp - 0x70c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8f4u));
    /* 0040e5dc  jmp 0x40de7a */
    goto L_0040de7a;
L_0040e5e1:; /* --- block --- */
    /* 0040e5e1  push 0xd27df4 */
    PUSH32(0xd27df4u);
    /* 0040e5e6  lea ecx, [ebp - 0xa1c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff5e4u));
    /* 0040e5ec  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e5f2u); DISPATCH_CALL(c, _ct); }
    /* 0040e5f2  lea edx, [ebp - 0xa1c] */
    c->edx = (uint32_t)((c->ebp+0xfffff5e4u));
    /* 0040e5f8  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040e5fa  mov byte ptr [ebp - 4], 0xad */
    MR8(c->ebp+0xfffffffcu) = (0xadu);
    /* 0040e5fe  call 0x85945a */
    PUSH32(0x40e603u); sub_0085945a(c);
    /* 0040e603  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0040e605  neg ebx */
    { uint32_t _a=c->ebx,_r=(uint32_t)0-_a; FLAGS_SUB_M((uint32_t)0,_a,_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    /* 0040e607  sbb bl, bl */
    { uint32_t _ci=c->cf&1u,_a=(uint8_t)c->ebx,_b=(uint8_t)c->ebx,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,8,0x01u); c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e609  lea ecx, [ebp - 0xa1c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff5e4u));
    /* 0040e60f  inc bl */
    { uint32_t _a=(uint8_t)c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,8,0x3fu|F_CF); c->cf=_cf; c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e611  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040e615  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e61bu); DISPATCH_CALL(c, _ct); }
    /* 0040e61b  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040e61d  je 0x40e67d */
    if(CC_E) goto L_0040e67d;
    goto L_0040e61f;
L_0040e61f:; /* --- block --- */
    /* 0040e61f  push 0xd27df8 */
    PUSH32(0xd27df8u);
    /* 0040e624  lea ecx, [ebp - 0x93c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6c4u));
    /* 0040e62a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e630u); DISPATCH_CALL(c, _ct); }
    /* 0040e630  push 0xd27dfc */
    PUSH32(0xd27dfcu);
    /* 0040e635  lea ecx, [ebp - 0x744] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8bcu));
    /* 0040e63b  mov byte ptr [ebp - 4], 0xae */
    MR8(c->ebp+0xfffffffcu) = (0xaeu);
    /* 0040e63f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e645u); DISPATCH_CALL(c, _ct); }
    /* 0040e645  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e64b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e64d  lea edx, [ebp - 0x93c] */
    c->edx = (uint32_t)((c->ebp+0xfffff6c4u));
    /* 0040e653  push edx */
    PUSH32(c->edx);
    /* 0040e654  lea edx, [ebp - 0x744] */
    c->edx = (uint32_t)((c->ebp+0xfffff8bcu));
    /* 0040e65a  push edx */
    PUSH32(c->edx);
    /* 0040e65b  mov byte ptr [ebp - 4], 0xaf */
    MR8(c->ebp+0xfffffffcu) = (0xafu);
    /* 0040e65f  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e662u); DISPATCH_CALL(c, _ct); }
    /* 0040e662  lea ecx, [ebp - 0x744] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8bcu));
    /* 0040e668  mov byte ptr [ebp - 4], 0xae */
    MR8(c->ebp+0xfffffffcu) = (0xaeu);
    /* 0040e66c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e672u); DISPATCH_CALL(c, _ct); }
    /* 0040e672  lea ecx, [ebp - 0x93c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6c4u));
    /* 0040e678  jmp 0x40de7a */
    goto L_0040de7a;
L_0040e67d:; /* --- block --- */
    /* 0040e67d  push 0xd27e10 */
    PUSH32(0xd27e10u);
    /* 0040e682  lea ecx, [ebp - 0x77c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff884u));
    /* 0040e688  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e68eu); DISPATCH_CALL(c, _ct); }
    /* 0040e68e  lea edx, [ebp - 0x77c] */
    c->edx = (uint32_t)((c->ebp+0xfffff884u));
    /* 0040e694  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040e696  mov byte ptr [ebp - 4], 0xb0 */
    MR8(c->ebp+0xfffffffcu) = (0xb0u);
    /* 0040e69a  call 0x85945a */
    PUSH32(0x40e69fu); sub_0085945a(c);
    /* 0040e69f  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0040e6a1  neg ebx */
    { uint32_t _a=c->ebx,_r=(uint32_t)0-_a; FLAGS_SUB_M((uint32_t)0,_a,_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    /* 0040e6a3  sbb bl, bl */
    { uint32_t _ci=c->cf&1u,_a=(uint8_t)c->ebx,_b=(uint8_t)c->ebx,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,8,0x01u); c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e6a5  lea ecx, [ebp - 0x77c] */
    c->ecx = (uint32_t)((c->ebp+0xfffff884u));
    /* 0040e6ab  inc bl */
    { uint32_t _a=(uint8_t)c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,8,0x3fu|F_CF); c->cf=_cf; c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e6ad  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040e6b1  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e6b7u); DISPATCH_CALL(c, _ct); }
    /* 0040e6b7  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040e6b9  je 0x40e719 */
    if(CC_E) goto L_0040e719;
    goto L_0040e6bb;
L_0040e6bb:; /* --- block --- */
    /* 0040e6bb  push 0xd27e18 */
    PUSH32(0xd27e18u);
    /* 0040e6c0  lea ecx, [ebp - 0x7b4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff84cu));
    /* 0040e6c6  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e6ccu); DISPATCH_CALL(c, _ct); }
    /* 0040e6cc  push 0xd27e20 */
    PUSH32(0xd27e20u);
    /* 0040e6d1  lea ecx, [ebp - 0xafc] */
    c->ecx = (uint32_t)((c->ebp+0xfffff504u));
    /* 0040e6d7  mov byte ptr [ebp - 4], 0xb1 */
    MR8(c->ebp+0xfffffffcu) = (0xb1u);
    /* 0040e6db  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e6e1u); DISPATCH_CALL(c, _ct); }
    /* 0040e6e1  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e6e7  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e6e9  lea edx, [ebp - 0x7b4] */
    c->edx = (uint32_t)((c->ebp+0xfffff84cu));
    /* 0040e6ef  push edx */
    PUSH32(c->edx);
    /* 0040e6f0  lea edx, [ebp - 0xafc] */
    c->edx = (uint32_t)((c->ebp+0xfffff504u));
    /* 0040e6f6  push edx */
    PUSH32(c->edx);
    /* 0040e6f7  mov byte ptr [ebp - 4], 0xb2 */
    MR8(c->ebp+0xfffffffcu) = (0xb2u);
    /* 0040e6fb  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e6feu); DISPATCH_CALL(c, _ct); }
    /* 0040e6fe  lea ecx, [ebp - 0xafc] */
    c->ecx = (uint32_t)((c->ebp+0xfffff504u));
    /* 0040e704  mov byte ptr [ebp - 4], 0xb1 */
    MR8(c->ebp+0xfffffffcu) = (0xb1u);
    /* 0040e708  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e70eu); DISPATCH_CALL(c, _ct); }
    /* 0040e70e  lea ecx, [ebp - 0x7b4] */
    c->ecx = (uint32_t)((c->ebp+0xfffff84cu));
    /* 0040e714  jmp 0x40de7a */
    goto L_0040de7a;
L_0040e719:; /* --- block --- */
    /* 0040e719  push 0xd27e34 */
    PUSH32(0xd27e34u);
    /* 0040e71e  lea ecx, [ebp - 0x450] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbb0u));
    /* 0040e724  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e72au); DISPATCH_CALL(c, _ct); }
    /* 0040e72a  lea edx, [ebp - 0x450] */
    c->edx = (uint32_t)((c->ebp+0xfffffbb0u));
    /* 0040e730  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040e732  mov byte ptr [ebp - 4], 0xb3 */
    MR8(c->ebp+0xfffffffcu) = (0xb3u);
    /* 0040e736  call 0x85945a */
    PUSH32(0x40e73bu); sub_0085945a(c);
    /* 0040e73b  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0040e73d  neg ebx */
    { uint32_t _a=c->ebx,_r=(uint32_t)0-_a; FLAGS_SUB_M((uint32_t)0,_a,_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    /* 0040e73f  sbb bl, bl */
    { uint32_t _ci=c->cf&1u,_a=(uint8_t)c->ebx,_b=(uint8_t)c->ebx,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,8,0x01u); c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e741  lea ecx, [ebp - 0x450] */
    c->ecx = (uint32_t)((c->ebp+0xfffffbb0u));
    /* 0040e747  inc bl */
    { uint32_t _a=(uint8_t)c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,8,0x3fu|F_CF); c->cf=_cf; c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e749  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040e74d  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e753u); DISPATCH_CALL(c, _ct); }
    /* 0040e753  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040e755  je 0x40e7b5 */
    if(CC_E) goto L_0040e7b5;
    goto L_0040e757;
L_0040e757:; /* --- block --- */
    /* 0040e757  push 0xd27e3c */
    PUSH32(0xd27e3cu);
    /* 0040e75c  lea ecx, [ebp - 0x4c0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb40u));
    /* 0040e762  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e768u); DISPATCH_CALL(c, _ct); }
    /* 0040e768  push 0xd27e44 */
    PUSH32(0xd27e44u);
    /* 0040e76d  lea ecx, [ebp - 0x488] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb78u));
    /* 0040e773  mov byte ptr [ebp - 4], 0xb4 */
    MR8(c->ebp+0xfffffffcu) = (0xb4u);
    /* 0040e777  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e77du); DISPATCH_CALL(c, _ct); }
    /* 0040e77d  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e783  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e785  lea edx, [ebp - 0x4c0] */
    c->edx = (uint32_t)((c->ebp+0xfffffb40u));
    /* 0040e78b  push edx */
    PUSH32(c->edx);
    /* 0040e78c  lea edx, [ebp - 0x488] */
    c->edx = (uint32_t)((c->ebp+0xfffffb78u));
    /* 0040e792  push edx */
    PUSH32(c->edx);
    /* 0040e793  mov byte ptr [ebp - 4], 0xb5 */
    MR8(c->ebp+0xfffffffcu) = (0xb5u);
    /* 0040e797  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e79au); DISPATCH_CALL(c, _ct); }
    /* 0040e79a  lea ecx, [ebp - 0x488] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb78u));
    /* 0040e7a0  mov byte ptr [ebp - 4], 0xb4 */
    MR8(c->ebp+0xfffffffcu) = (0xb4u);
    /* 0040e7a4  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e7aau); DISPATCH_CALL(c, _ct); }
    /* 0040e7aa  lea ecx, [ebp - 0x4c0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb40u));
    /* 0040e7b0  jmp 0x40de7a */
    goto L_0040de7a;
L_0040e7b5:; /* --- block --- */
    /* 0040e7b5  push 0xd27e58 */
    PUSH32(0xd27e58u);
    /* 0040e7ba  lea ecx, [ebp - 0x530] */
    c->ecx = (uint32_t)((c->ebp+0xfffffad0u));
    /* 0040e7c0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e7c6u); DISPATCH_CALL(c, _ct); }
    /* 0040e7c6  push 0xd27e60 */
    PUSH32(0xd27e60u);
    /* 0040e7cb  lea ecx, [ebp - 0x4f8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb08u));
    /* 0040e7d1  mov byte ptr [ebp - 4], 0xb6 */
    MR8(c->ebp+0xfffffffcu) = (0xb6u);
    /* 0040e7d5  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e7dbu); DISPATCH_CALL(c, _ct); }
    /* 0040e7db  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e7e1  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e7e3  lea edx, [ebp - 0x530] */
    c->edx = (uint32_t)((c->ebp+0xfffffad0u));
    /* 0040e7e9  push edx */
    PUSH32(c->edx);
    /* 0040e7ea  lea edx, [ebp - 0x4f8] */
    c->edx = (uint32_t)((c->ebp+0xfffffb08u));
    /* 0040e7f0  push edx */
    PUSH32(c->edx);
    /* 0040e7f1  mov byte ptr [ebp - 4], 0xb7 */
    MR8(c->ebp+0xfffffffcu) = (0xb7u);
    /* 0040e7f5  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e7f8u); DISPATCH_CALL(c, _ct); }
    /* 0040e7f8  lea ecx, [ebp - 0x4f8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffb08u));
    /* 0040e7fe  mov byte ptr [ebp - 4], 0xb6 */
    MR8(c->ebp+0xfffffffcu) = (0xb6u);
    /* 0040e802  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e808u); DISPATCH_CALL(c, _ct); }
    /* 0040e808  lea ecx, [ebp - 0x530] */
    c->ecx = (uint32_t)((c->ebp+0xfffffad0u));
    /* 0040e80e  jmp 0x40de7a */
    goto L_0040de7a;
L_0040e813:; /* --- block --- */
    /* 0040e813  push 0xd27e74 */
    PUSH32(0xd27e74u);
    /* 0040e818  lea ecx, [ebp - 0x568] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa98u));
    /* 0040e81e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e824u); DISPATCH_CALL(c, _ct); }
    /* 0040e824  lea edx, [ebp - 0x568] */
    c->edx = (uint32_t)((c->ebp+0xfffffa98u));
    /* 0040e82a  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0040e82c  mov byte ptr [ebp - 4], 0xb8 */
    MR8(c->ebp+0xfffffffcu) = (0xb8u);
    /* 0040e830  call 0x85945a */
    PUSH32(0x40e835u); sub_0085945a(c);
    /* 0040e835  mov ebx, eax */
    c->ebx = (uint32_t)(c->eax);
    /* 0040e837  neg ebx */
    { uint32_t _a=c->ebx,_r=(uint32_t)0-_a; FLAGS_SUB_M((uint32_t)0,_a,_r,32,0x01u); c->ebx = (uint32_t)(_r); }
    /* 0040e839  sbb bl, bl */
    { uint32_t _ci=c->cf&1u,_a=(uint8_t)c->ebx,_b=(uint8_t)c->ebx,_r=_a-_b-_ci; FLAGS_SBB_M(_a,_b,_ci,_r,8,0x01u); c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e83b  lea ecx, [ebp - 0x568] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa98u));
    /* 0040e841  inc bl */
    { uint32_t _a=(uint8_t)c->ebx,_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,8,0x3fu|F_CF); c->cf=_cf; c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040e843  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040e847  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e84du); DISPATCH_CALL(c, _ct); }
    /* 0040e84d  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040e84f  je 0x40e8af */
    if(CC_E) goto L_0040e8af;
    goto L_0040e851;
L_0040e851:; /* --- block --- */
    /* 0040e851  push 0xd27e7c */
    PUSH32(0xd27e7cu);
    /* 0040e856  lea ecx, [ebp - 0x5d8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa28u));
    /* 0040e85c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e862u); DISPATCH_CALL(c, _ct); }
    /* 0040e862  push 0xd27e84 */
    PUSH32(0xd27e84u);
    /* 0040e867  lea ecx, [ebp - 0x5a0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa60u));
    /* 0040e86d  mov byte ptr [ebp - 4], 0xb9 */
    MR8(c->ebp+0xfffffffcu) = (0xb9u);
    /* 0040e871  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e877u); DISPATCH_CALL(c, _ct); }
    /* 0040e877  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e87d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e87f  lea edx, [ebp - 0x5d8] */
    c->edx = (uint32_t)((c->ebp+0xfffffa28u));
    /* 0040e885  push edx */
    PUSH32(c->edx);
    /* 0040e886  lea edx, [ebp - 0x5a0] */
    c->edx = (uint32_t)((c->ebp+0xfffffa60u));
    /* 0040e88c  push edx */
    PUSH32(c->edx);
    /* 0040e88d  mov byte ptr [ebp - 4], 0xba */
    MR8(c->ebp+0xfffffffcu) = (0xbau);
    /* 0040e891  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e894u); DISPATCH_CALL(c, _ct); }
    /* 0040e894  lea ecx, [ebp - 0x5a0] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa60u));
    /* 0040e89a  mov byte ptr [ebp - 4], 0xb9 */
    MR8(c->ebp+0xfffffffcu) = (0xb9u);
    /* 0040e89e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e8a4u); DISPATCH_CALL(c, _ct); }
    /* 0040e8a4  lea ecx, [ebp - 0x5d8] */
    c->ecx = (uint32_t)((c->ebp+0xfffffa28u));
    /* 0040e8aa  jmp 0x40de7a */
    goto L_0040de7a;
L_0040e8af:; /* --- block --- */
    /* 0040e8af  push 0xd27e98 */
    PUSH32(0xd27e98u);
    /* 0040e8b4  lea ecx, [ebp - 0x648] */
    c->ecx = (uint32_t)((c->ebp+0xfffff9b8u));
    /* 0040e8ba  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e8c0u); DISPATCH_CALL(c, _ct); }
    /* 0040e8c0  push 0xd27ea0 */
    PUSH32(0xd27ea0u);
    /* 0040e8c5  lea ecx, [ebp - 0x610] */
    c->ecx = (uint32_t)((c->ebp+0xfffff9f0u));
    /* 0040e8cb  mov byte ptr [ebp - 4], 0xbb */
    MR8(c->ebp+0xfffffffcu) = (0xbbu);
    /* 0040e8cf  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e8d5u); DISPATCH_CALL(c, _ct); }
    /* 0040e8d5  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e8db  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e8dd  lea edx, [ebp - 0x648] */
    c->edx = (uint32_t)((c->ebp+0xfffff9b8u));
    /* 0040e8e3  push edx */
    PUSH32(c->edx);
    /* 0040e8e4  lea edx, [ebp - 0x610] */
    c->edx = (uint32_t)((c->ebp+0xfffff9f0u));
    /* 0040e8ea  push edx */
    PUSH32(c->edx);
    /* 0040e8eb  mov byte ptr [ebp - 4], 0xbc */
    MR8(c->ebp+0xfffffffcu) = (0xbcu);
    /* 0040e8ef  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e8f2u); DISPATCH_CALL(c, _ct); }
    /* 0040e8f2  lea ecx, [ebp - 0x610] */
    c->ecx = (uint32_t)((c->ebp+0xfffff9f0u));
    /* 0040e8f8  mov byte ptr [ebp - 4], 0xbb */
    MR8(c->ebp+0xfffffffcu) = (0xbbu);
    /* 0040e8fc  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40e902u); DISPATCH_CALL(c, _ct); }
    /* 0040e902  lea ecx, [ebp - 0x648] */
    c->ecx = (uint32_t)((c->ebp+0xfffff9b8u));
    /* 0040e908  jmp 0x40de7a */
    goto L_0040de7a;
L_0040e90d:; /* --- block --- */
    /* 0040e90d  push 0xd27eb4 */
    PUSH32(0xd27eb4u);
    /* 0040e912  lea ecx, [ebp - 0x680] */
    c->ecx = (uint32_t)((c->ebp+0xfffff980u));
    /* 0040e918  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e91eu); DISPATCH_CALL(c, _ct); }
    /* 0040e91e  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e924  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e926  push esi */
    PUSH32(c->esi);
    /* 0040e927  lea edx, [ebp - 0x680] */
    c->edx = (uint32_t)((c->ebp+0xfffff980u));
    /* 0040e92d  push edx */
    PUSH32(c->edx);
    /* 0040e92e  mov byte ptr [ebp - 4], 0xbd */
    MR8(c->ebp+0xfffffffcu) = (0xbdu);
    /* 0040e932  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40e935u); DISPATCH_CALL(c, _ct); }
    /* 0040e935  lea ecx, [ebp - 0x680] */
    c->ecx = (uint32_t)((c->ebp+0xfffff980u));
    /* 0040e93b  jmp 0x40d331 */
    goto L_0040d331;
L_0040e940:; /* --- block --- */
    /* 0040e940  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e944  jb 0x40e94b */
    if(CC_B) goto L_0040e94b;
    goto L_0040e946;
L_0040e946:; /* --- block --- */
    /* 0040e946  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e949  jmp 0x40e94e */
    goto L_0040e94e;
L_0040e94b:; /* --- block --- */
    /* 0040e94b  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e94e  push esi */
    PUSH32(c->esi);
    /* 0040e94f  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e951u); DISPATCH_CALL(c, _ct); }
    /* 0040e951  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e953  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e956  lea ecx, [ebp - 0x6b8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff948u));
    /* 0040e95c  mov byte ptr [ebp - 0x84], al */
    MR8(c->ebp+0xffffff7cu) = ((uint8_t)c->eax);
    /* 0040e962  mov dword ptr [esp], 0xd27ebc */
    MR32(c->esp) = (0xd27ebcu);
    /* 0040e969  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e96fu); DISPATCH_CALL(c, _ct); }
    /* 0040e96f  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e975  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e977  lea edx, [ebp - 0x84] */
    c->edx = (uint32_t)((c->ebp+0xffffff7cu));
    /* 0040e97d  push edx */
    PUSH32(c->edx);
    /* 0040e97e  lea edx, [ebp - 0x6b8] */
    c->edx = (uint32_t)((c->ebp+0xfffff948u));
    /* 0040e984  push edx */
    PUSH32(c->edx);
    /* 0040e985  mov byte ptr [ebp - 4], 0xbe */
    MR8(c->ebp+0xfffffffcu) = (0xbeu);
    /* 0040e989  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e98cu); DISPATCH_CALL(c, _ct); }
    /* 0040e98c  lea ecx, [ebp - 0x6b8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff948u));
    /* 0040e992  jmp 0x40d331 */
    goto L_0040d331;
L_0040e94e:; /* --- block --- */
    /* 0040e94e  push esi */
    PUSH32(c->esi);
    /* 0040e94f  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e951u); DISPATCH_CALL(c, _ct); }
    /* 0040e951  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e953  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e956  lea ecx, [ebp - 0x6b8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff948u));
    /* 0040e95c  mov byte ptr [ebp - 0x84], al */
    MR8(c->ebp+0xffffff7cu) = ((uint8_t)c->eax);
    /* 0040e962  mov dword ptr [esp], 0xd27ebc */
    MR32(c->esp) = (0xd27ebcu);
    /* 0040e969  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e96fu); DISPATCH_CALL(c, _ct); }
    /* 0040e96f  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e975  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e977  lea edx, [ebp - 0x84] */
    c->edx = (uint32_t)((c->ebp+0xffffff7cu));
    /* 0040e97d  push edx */
    PUSH32(c->edx);
    /* 0040e97e  lea edx, [ebp - 0x6b8] */
    c->edx = (uint32_t)((c->ebp+0xfffff948u));
    /* 0040e984  push edx */
    PUSH32(c->edx);
    /* 0040e985  mov byte ptr [ebp - 4], 0xbe */
    MR8(c->ebp+0xfffffffcu) = (0xbeu);
    /* 0040e989  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e98cu); DISPATCH_CALL(c, _ct); }
    /* 0040e98c  lea ecx, [ebp - 0x6b8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff948u));
    /* 0040e992  jmp 0x40d331 */
    goto L_0040d331;
L_0040e997:; /* --- block --- */
    /* 0040e997  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e99b  jb 0x40e9a2 */
    if(CC_B) goto L_0040e9a2;
    goto L_0040e99d;
L_0040e99d:; /* --- block --- */
    /* 0040e99d  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e9a0  jmp 0x40e9a5 */
    goto L_0040e9a5;
L_0040e9a2:; /* --- block --- */
    /* 0040e9a2  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e9a5  push esi */
    PUSH32(c->esi);
    /* 0040e9a6  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e9a8u); DISPATCH_CALL(c, _ct); }
    /* 0040e9a8  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e9aa  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e9ad  lea ecx, [ebp - 0x6f0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff910u));
    /* 0040e9b3  mov byte ptr [ebp - 0x69], al */
    MR8(c->ebp+0xffffff97u) = ((uint8_t)c->eax);
    /* 0040e9b6  mov dword ptr [esp], 0xd27ec0 */
    MR32(c->esp) = (0xd27ec0u);
    /* 0040e9bd  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e9c3u); DISPATCH_CALL(c, _ct); }
    /* 0040e9c3  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e9c9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e9cb  lea edx, [ebp - 0x69] */
    c->edx = (uint32_t)((c->ebp+0xffffff97u));
    /* 0040e9ce  push edx */
    PUSH32(c->edx);
    /* 0040e9cf  lea edx, [ebp - 0x6f0] */
    c->edx = (uint32_t)((c->ebp+0xfffff910u));
    /* 0040e9d5  push edx */
    PUSH32(c->edx);
    /* 0040e9d6  mov byte ptr [ebp - 4], 0xbf */
    MR8(c->ebp+0xfffffffcu) = (0xbfu);
    /* 0040e9da  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e9ddu); DISPATCH_CALL(c, _ct); }
    /* 0040e9dd  lea ecx, [ebp - 0x6f0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff910u));
    /* 0040e9e3  jmp 0x40d331 */
    goto L_0040d331;
L_0040e9a5:; /* --- block --- */
    /* 0040e9a5  push esi */
    PUSH32(c->esi);
    /* 0040e9a6  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e9a8u); DISPATCH_CALL(c, _ct); }
    /* 0040e9a8  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e9aa  setne al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 0040e9ad  lea ecx, [ebp - 0x6f0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff910u));
    /* 0040e9b3  mov byte ptr [ebp - 0x69], al */
    MR8(c->ebp+0xffffff97u) = ((uint8_t)c->eax);
    /* 0040e9b6  mov dword ptr [esp], 0xd27ec0 */
    MR32(c->esp) = (0xd27ec0u);
    /* 0040e9bd  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40e9c3u); DISPATCH_CALL(c, _ct); }
    /* 0040e9c3  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040e9c9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040e9cb  lea edx, [ebp - 0x69] */
    c->edx = (uint32_t)((c->ebp+0xffffff97u));
    /* 0040e9ce  push edx */
    PUSH32(c->edx);
    /* 0040e9cf  lea edx, [ebp - 0x6f0] */
    c->edx = (uint32_t)((c->ebp+0xfffff910u));
    /* 0040e9d5  push edx */
    PUSH32(c->edx);
    /* 0040e9d6  mov byte ptr [ebp - 4], 0xbf */
    MR8(c->ebp+0xfffffffcu) = (0xbfu);
    /* 0040e9da  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40e9ddu); DISPATCH_CALL(c, _ct); }
    /* 0040e9dd  lea ecx, [ebp - 0x6f0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff910u));
    /* 0040e9e3  jmp 0x40d331 */
    goto L_0040d331;
L_0040e9e8:; /* --- block --- */
    /* 0040e9e8  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040e9ec  jb 0x40e9f3 */
    if(CC_B) goto L_0040e9f3;
    goto L_0040e9ee;
L_0040e9ee:; /* --- block --- */
    /* 0040e9ee  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040e9f1  jmp 0x40e9f6 */
    goto L_0040e9f6;
L_0040e9f3:; /* --- block --- */
    /* 0040e9f3  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040e9f6  push esi */
    PUSH32(c->esi);
    /* 0040e9f7  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e9f9u); DISPATCH_CALL(c, _ct); }
    /* 0040e9f9  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e9fb  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040e9fe  lea ecx, [ebp - 0x728] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8d8u));
    /* 0040ea04  mov byte ptr [ebp - 0x53], al */
    MR8(c->ebp+0xffffffadu) = ((uint8_t)c->eax);
    /* 0040ea07  mov dword ptr [esp], 0xd27ecc */
    MR32(c->esp) = (0xd27eccu);
    /* 0040ea0e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ea14u); DISPATCH_CALL(c, _ct); }
    /* 0040ea14  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ea1a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ea1c  lea edx, [ebp - 0x53] */
    c->edx = (uint32_t)((c->ebp+0xffffffadu));
    /* 0040ea1f  push edx */
    PUSH32(c->edx);
    /* 0040ea20  lea edx, [ebp - 0x728] */
    c->edx = (uint32_t)((c->ebp+0xfffff8d8u));
    /* 0040ea26  push edx */
    PUSH32(c->edx);
    /* 0040ea27  mov byte ptr [ebp - 4], 0xc0 */
    MR8(c->ebp+0xfffffffcu) = (0xc0u);
    /* 0040ea2b  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ea2eu); DISPATCH_CALL(c, _ct); }
    /* 0040ea2e  lea ecx, [ebp - 0x728] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8d8u));
    /* 0040ea34  jmp 0x40d331 */
    goto L_0040d331;
L_0040e9f6:; /* --- block --- */
    /* 0040e9f6  push esi */
    PUSH32(c->esi);
    /* 0040e9f7  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40e9f9u); DISPATCH_CALL(c, _ct); }
    /* 0040e9f9  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040e9fb  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040e9fe  lea ecx, [ebp - 0x728] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8d8u));
    /* 0040ea04  mov byte ptr [ebp - 0x53], al */
    MR8(c->ebp+0xffffffadu) = ((uint8_t)c->eax);
    /* 0040ea07  mov dword ptr [esp], 0xd27ecc */
    MR32(c->esp) = (0xd27eccu);
    /* 0040ea0e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ea14u); DISPATCH_CALL(c, _ct); }
    /* 0040ea14  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ea1a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ea1c  lea edx, [ebp - 0x53] */
    c->edx = (uint32_t)((c->ebp+0xffffffadu));
    /* 0040ea1f  push edx */
    PUSH32(c->edx);
    /* 0040ea20  lea edx, [ebp - 0x728] */
    c->edx = (uint32_t)((c->ebp+0xfffff8d8u));
    /* 0040ea26  push edx */
    PUSH32(c->edx);
    /* 0040ea27  mov byte ptr [ebp - 4], 0xc0 */
    MR8(c->ebp+0xfffffffcu) = (0xc0u);
    /* 0040ea2b  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ea2eu); DISPATCH_CALL(c, _ct); }
    /* 0040ea2e  lea ecx, [ebp - 0x728] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8d8u));
    /* 0040ea34  jmp 0x40d331 */
    goto L_0040d331;
L_0040ea39:; /* --- block --- */
    /* 0040ea39  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ea3d  jb 0x40ea44 */
    if(CC_B) goto L_0040ea44;
    goto L_0040ea3f;
L_0040ea3f:; /* --- block --- */
    /* 0040ea3f  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040ea42  jmp 0x40ea47 */
    goto L_0040ea47;
L_0040ea44:; /* --- block --- */
    /* 0040ea44  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040ea47  push esi */
    PUSH32(c->esi);
    /* 0040ea48  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ea4au); DISPATCH_CALL(c, _ct); }
    /* 0040ea4a  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040ea4c  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040ea4f  lea ecx, [ebp - 0x760] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8a0u));
    /* 0040ea55  mov byte ptr [ebp - 0x52], al */
    MR8(c->ebp+0xffffffaeu) = ((uint8_t)c->eax);
    /* 0040ea58  mov dword ptr [esp], 0xd27ed8 */
    MR32(c->esp) = (0xd27ed8u);
    /* 0040ea5f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ea65u); DISPATCH_CALL(c, _ct); }
    /* 0040ea65  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ea6b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ea6d  lea edx, [ebp - 0x52] */
    c->edx = (uint32_t)((c->ebp+0xffffffaeu));
    /* 0040ea70  push edx */
    PUSH32(c->edx);
    /* 0040ea71  lea edx, [ebp - 0x760] */
    c->edx = (uint32_t)((c->ebp+0xfffff8a0u));
    /* 0040ea77  push edx */
    PUSH32(c->edx);
    /* 0040ea78  mov byte ptr [ebp - 4], 0xc1 */
    MR8(c->ebp+0xfffffffcu) = (0xc1u);
    /* 0040ea7c  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ea7fu); DISPATCH_CALL(c, _ct); }
    /* 0040ea7f  lea ecx, [ebp - 0x760] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8a0u));
    /* 0040ea85  jmp 0x40d331 */
    goto L_0040d331;
L_0040ea47:; /* --- block --- */
    /* 0040ea47  push esi */
    PUSH32(c->esi);
    /* 0040ea48  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ea4au); DISPATCH_CALL(c, _ct); }
    /* 0040ea4a  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040ea4c  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040ea4f  lea ecx, [ebp - 0x760] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8a0u));
    /* 0040ea55  mov byte ptr [ebp - 0x52], al */
    MR8(c->ebp+0xffffffaeu) = ((uint8_t)c->eax);
    /* 0040ea58  mov dword ptr [esp], 0xd27ed8 */
    MR32(c->esp) = (0xd27ed8u);
    /* 0040ea5f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ea65u); DISPATCH_CALL(c, _ct); }
    /* 0040ea65  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ea6b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ea6d  lea edx, [ebp - 0x52] */
    c->edx = (uint32_t)((c->ebp+0xffffffaeu));
    /* 0040ea70  push edx */
    PUSH32(c->edx);
    /* 0040ea71  lea edx, [ebp - 0x760] */
    c->edx = (uint32_t)((c->ebp+0xfffff8a0u));
    /* 0040ea77  push edx */
    PUSH32(c->edx);
    /* 0040ea78  mov byte ptr [ebp - 4], 0xc1 */
    MR8(c->ebp+0xfffffffcu) = (0xc1u);
    /* 0040ea7c  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ea7fu); DISPATCH_CALL(c, _ct); }
    /* 0040ea7f  lea ecx, [ebp - 0x760] */
    c->ecx = (uint32_t)((c->ebp+0xfffff8a0u));
    /* 0040ea85  jmp 0x40d331 */
    goto L_0040d331;
L_0040ea8a:; /* --- block --- */
    /* 0040ea8a  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ea8e  jb 0x40ea95 */
    if(CC_B) goto L_0040ea95;
    goto L_0040ea90;
L_0040ea90:; /* --- block --- */
    /* 0040ea90  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040ea93  jmp 0x40ea98 */
    goto L_0040ea98;
L_0040ea95:; /* --- block --- */
    /* 0040ea95  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040ea98  push esi */
    PUSH32(c->esi);
    /* 0040ea99  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ea9bu); DISPATCH_CALL(c, _ct); }
    /* 0040ea9b  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040ea9d  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040eaa0  lea ecx, [ebp - 0x798] */
    c->ecx = (uint32_t)((c->ebp+0xfffff868u));
    /* 0040eaa6  mov byte ptr [ebp - 0x51], al */
    MR8(c->ebp+0xffffffafu) = ((uint8_t)c->eax);
    /* 0040eaa9  mov dword ptr [esp], 0xd27ee4 */
    MR32(c->esp) = (0xd27ee4u);
    /* 0040eab0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eab6u); DISPATCH_CALL(c, _ct); }
    /* 0040eab6  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040eabc  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040eabe  lea edx, [ebp - 0x51] */
    c->edx = (uint32_t)((c->ebp+0xffffffafu));
    /* 0040eac1  push edx */
    PUSH32(c->edx);
    /* 0040eac2  lea edx, [ebp - 0x798] */
    c->edx = (uint32_t)((c->ebp+0xfffff868u));
    /* 0040eac8  push edx */
    PUSH32(c->edx);
    /* 0040eac9  mov byte ptr [ebp - 4], 0xc2 */
    MR8(c->ebp+0xfffffffcu) = (0xc2u);
    /* 0040eacd  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ead0u); DISPATCH_CALL(c, _ct); }
    /* 0040ead0  lea ecx, [ebp - 0x798] */
    c->ecx = (uint32_t)((c->ebp+0xfffff868u));
    /* 0040ead6  jmp 0x40d331 */
    goto L_0040d331;
L_0040ea98:; /* --- block --- */
    /* 0040ea98  push esi */
    PUSH32(c->esi);
    /* 0040ea99  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ea9bu); DISPATCH_CALL(c, _ct); }
    /* 0040ea9b  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040ea9d  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040eaa0  lea ecx, [ebp - 0x798] */
    c->ecx = (uint32_t)((c->ebp+0xfffff868u));
    /* 0040eaa6  mov byte ptr [ebp - 0x51], al */
    MR8(c->ebp+0xffffffafu) = ((uint8_t)c->eax);
    /* 0040eaa9  mov dword ptr [esp], 0xd27ee4 */
    MR32(c->esp) = (0xd27ee4u);
    /* 0040eab0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eab6u); DISPATCH_CALL(c, _ct); }
    /* 0040eab6  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040eabc  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040eabe  lea edx, [ebp - 0x51] */
    c->edx = (uint32_t)((c->ebp+0xffffffafu));
    /* 0040eac1  push edx */
    PUSH32(c->edx);
    /* 0040eac2  lea edx, [ebp - 0x798] */
    c->edx = (uint32_t)((c->ebp+0xfffff868u));
    /* 0040eac8  push edx */
    PUSH32(c->edx);
    /* 0040eac9  mov byte ptr [ebp - 4], 0xc2 */
    MR8(c->ebp+0xfffffffcu) = (0xc2u);
    /* 0040eacd  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ead0u); DISPATCH_CALL(c, _ct); }
    /* 0040ead0  lea ecx, [ebp - 0x798] */
    c->ecx = (uint32_t)((c->ebp+0xfffff868u));
    /* 0040ead6  jmp 0x40d331 */
    goto L_0040d331;
L_0040eadb:; /* --- block --- */
    /* 0040eadb  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040eadf  jb 0x40eae6 */
    if(CC_B) goto L_0040eae6;
    goto L_0040eae1;
L_0040eae1:; /* --- block --- */
    /* 0040eae1  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040eae4  jmp 0x40eae9 */
    goto L_0040eae9;
L_0040eae6:; /* --- block --- */
    /* 0040eae6  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040eae9  push esi */
    PUSH32(c->esi);
    /* 0040eaea  lea ecx, [ebp - 0x808] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7f8u));
    /* 0040eaf0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eaf6u); DISPATCH_CALL(c, _ct); }
    /* 0040eaf6  push 0xd27ef0 */
    PUSH32(0xd27ef0u);
    /* 0040eafb  lea ecx, [ebp - 0x7d0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff830u));
    /* 0040eb01  mov byte ptr [ebp - 4], 0xc3 */
    MR8(c->ebp+0xfffffffcu) = (0xc3u);
    /* 0040eb05  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eb0bu); DISPATCH_CALL(c, _ct); }
    /* 0040eb0b  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040eb11  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040eb13  lea edx, [ebp - 0x808] */
    c->edx = (uint32_t)((c->ebp+0xfffff7f8u));
    /* 0040eb19  push edx */
    PUSH32(c->edx);
    /* 0040eb1a  lea edx, [ebp - 0x7d0] */
    c->edx = (uint32_t)((c->ebp+0xfffff830u));
    /* 0040eb20  push edx */
    PUSH32(c->edx);
    /* 0040eb21  mov byte ptr [ebp - 4], 0xc4 */
    MR8(c->ebp+0xfffffffcu) = (0xc4u);
    /* 0040eb25  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40eb28u); DISPATCH_CALL(c, _ct); }
    /* 0040eb28  lea ecx, [ebp - 0x7d0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff830u));
    /* 0040eb2e  mov byte ptr [ebp - 4], 0xc3 */
    MR8(c->ebp+0xfffffffcu) = (0xc3u);
    /* 0040eb32  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40eb38u); DISPATCH_CALL(c, _ct); }
    /* 0040eb38  lea ecx, [ebp - 0x808] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7f8u));
    /* 0040eb3e  jmp 0x40d331 */
    goto L_0040d331;
L_0040eae9:; /* --- block --- */
    /* 0040eae9  push esi */
    PUSH32(c->esi);
    /* 0040eaea  lea ecx, [ebp - 0x808] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7f8u));
    /* 0040eaf0  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eaf6u); DISPATCH_CALL(c, _ct); }
    /* 0040eaf6  push 0xd27ef0 */
    PUSH32(0xd27ef0u);
    /* 0040eafb  lea ecx, [ebp - 0x7d0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff830u));
    /* 0040eb01  mov byte ptr [ebp - 4], 0xc3 */
    MR8(c->ebp+0xfffffffcu) = (0xc3u);
    /* 0040eb05  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eb0bu); DISPATCH_CALL(c, _ct); }
    /* 0040eb0b  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040eb11  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040eb13  lea edx, [ebp - 0x808] */
    c->edx = (uint32_t)((c->ebp+0xfffff7f8u));
    /* 0040eb19  push edx */
    PUSH32(c->edx);
    /* 0040eb1a  lea edx, [ebp - 0x7d0] */
    c->edx = (uint32_t)((c->ebp+0xfffff830u));
    /* 0040eb20  push edx */
    PUSH32(c->edx);
    /* 0040eb21  mov byte ptr [ebp - 4], 0xc4 */
    MR8(c->ebp+0xfffffffcu) = (0xc4u);
    /* 0040eb25  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40eb28u); DISPATCH_CALL(c, _ct); }
    /* 0040eb28  lea ecx, [ebp - 0x7d0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff830u));
    /* 0040eb2e  mov byte ptr [ebp - 4], 0xc3 */
    MR8(c->ebp+0xfffffffcu) = (0xc3u);
    /* 0040eb32  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40eb38u); DISPATCH_CALL(c, _ct); }
    /* 0040eb38  lea ecx, [ebp - 0x808] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7f8u));
    /* 0040eb3e  jmp 0x40d331 */
    goto L_0040d331;
L_0040eb43:; /* --- block --- */
    /* 0040eb43  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040eb47  jb 0x40eb4e */
    if(CC_B) goto L_0040eb4e;
    goto L_0040eb49;
L_0040eb49:; /* --- block --- */
    /* 0040eb49  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040eb4c  jmp 0x40eb51 */
    goto L_0040eb51;
L_0040eb4e:; /* --- block --- */
    /* 0040eb4e  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040eb51  push esi */
    PUSH32(c->esi);
    /* 0040eb52  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40eb54u); DISPATCH_CALL(c, _ct); }
    /* 0040eb54  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040eb56  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040eb59  lea ecx, [ebp - 0x840] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7c0u));
    /* 0040eb5f  mov byte ptr [ebp - 0x57], al */
    MR8(c->ebp+0xffffffa9u) = ((uint8_t)c->eax);
    /* 0040eb62  mov dword ptr [esp], 0xd27f00 */
    MR32(c->esp) = (0xd27f00u);
    /* 0040eb69  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eb6fu); DISPATCH_CALL(c, _ct); }
    /* 0040eb6f  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040eb75  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040eb77  lea edx, [ebp - 0x57] */
    c->edx = (uint32_t)((c->ebp+0xffffffa9u));
    /* 0040eb7a  push edx */
    PUSH32(c->edx);
    /* 0040eb7b  lea edx, [ebp - 0x840] */
    c->edx = (uint32_t)((c->ebp+0xfffff7c0u));
    /* 0040eb81  push edx */
    PUSH32(c->edx);
    /* 0040eb82  mov byte ptr [ebp - 4], 0xc5 */
    MR8(c->ebp+0xfffffffcu) = (0xc5u);
    /* 0040eb86  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40eb89u); DISPATCH_CALL(c, _ct); }
    /* 0040eb89  lea ecx, [ebp - 0x840] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7c0u));
    /* 0040eb8f  jmp 0x40d331 */
    goto L_0040d331;
L_0040eb51:; /* --- block --- */
    /* 0040eb51  push esi */
    PUSH32(c->esi);
    /* 0040eb52  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40eb54u); DISPATCH_CALL(c, _ct); }
    /* 0040eb54  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040eb56  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040eb59  lea ecx, [ebp - 0x840] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7c0u));
    /* 0040eb5f  mov byte ptr [ebp - 0x57], al */
    MR8(c->ebp+0xffffffa9u) = ((uint8_t)c->eax);
    /* 0040eb62  mov dword ptr [esp], 0xd27f00 */
    MR32(c->esp) = (0xd27f00u);
    /* 0040eb69  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eb6fu); DISPATCH_CALL(c, _ct); }
    /* 0040eb6f  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040eb75  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040eb77  lea edx, [ebp - 0x57] */
    c->edx = (uint32_t)((c->ebp+0xffffffa9u));
    /* 0040eb7a  push edx */
    PUSH32(c->edx);
    /* 0040eb7b  lea edx, [ebp - 0x840] */
    c->edx = (uint32_t)((c->ebp+0xfffff7c0u));
    /* 0040eb81  push edx */
    PUSH32(c->edx);
    /* 0040eb82  mov byte ptr [ebp - 4], 0xc5 */
    MR8(c->ebp+0xfffffffcu) = (0xc5u);
    /* 0040eb86  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40eb89u); DISPATCH_CALL(c, _ct); }
    /* 0040eb89  lea ecx, [ebp - 0x840] */
    c->ecx = (uint32_t)((c->ebp+0xfffff7c0u));
    /* 0040eb8f  jmp 0x40d331 */
    goto L_0040d331;
L_0040eb94:; /* --- block --- */
    /* 0040eb94  push 0xd27f18 */
    PUSH32(0xd27f18u);
    /* 0040eb99  lea ecx, [ebp - 0x878] */
    c->ecx = (uint32_t)((c->ebp+0xfffff788u));
    /* 0040eb9f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eba5u); DISPATCH_CALL(c, _ct); }
    /* 0040eba5  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ebab  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ebad  push esi */
    PUSH32(c->esi);
    /* 0040ebae  lea edx, [ebp - 0x878] */
    c->edx = (uint32_t)((c->ebp+0xfffff788u));
    /* 0040ebb4  push edx */
    PUSH32(c->edx);
    /* 0040ebb5  mov byte ptr [ebp - 4], 0xc6 */
    MR8(c->ebp+0xfffffffcu) = (0xc6u);
    /* 0040ebb9  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40ebbcu); DISPATCH_CALL(c, _ct); }
    /* 0040ebbc  lea ecx, [ebp - 0x878] */
    c->ecx = (uint32_t)((c->ebp+0xfffff788u));
    /* 0040ebc2  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040ebc6  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ebccu); DISPATCH_CALL(c, _ct); }
    /* 0040ebcc  push 0xd27f2c */
    PUSH32(0xd27f2cu);
    /* 0040ebd1  lea ecx, [ebp - 0x8b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff750u));
    /* 0040ebd7  mov byte ptr [ebp - 0x59], 1 */
    MR8(c->ebp+0xffffffa7u) = (0x1u);
    /* 0040ebdb  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ebe1u); DISPATCH_CALL(c, _ct); }
    /* 0040ebe1  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ebe7  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ebe9  lea edx, [ebp - 0x59] */
    c->edx = (uint32_t)((c->ebp+0xffffffa7u));
    /* 0040ebec  push edx */
    PUSH32(c->edx);
    /* 0040ebed  lea edx, [ebp - 0x8b0] */
    c->edx = (uint32_t)((c->ebp+0xfffff750u));
    /* 0040ebf3  push edx */
    PUSH32(c->edx);
    /* 0040ebf4  mov byte ptr [ebp - 4], 0xc7 */
    MR8(c->ebp+0xfffffffcu) = (0xc7u);
    /* 0040ebf8  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ebfbu); DISPATCH_CALL(c, _ct); }
    /* 0040ebfb  lea ecx, [ebp - 0x8b0] */
    c->ecx = (uint32_t)((c->ebp+0xfffff750u));
    /* 0040ec01  jmp 0x40d331 */
    goto L_0040d331;
L_0040ec06:; /* --- block --- */
    /* 0040ec06  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ec0a  jb 0x40ec11 */
    if(CC_B) goto L_0040ec11;
    goto L_0040ec0c;
L_0040ec0c:; /* --- block --- */
    /* 0040ec0c  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040ec0f  jmp 0x40ec14 */
    goto L_0040ec14;
L_0040ec11:; /* --- block --- */
    /* 0040ec11  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040ec14  push esi */
    PUSH32(c->esi);
    /* 0040ec15  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ec17u); DISPATCH_CALL(c, _ct); }
    /* 0040ec17  lea ecx, [ebp - 0x8e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff718u));
    /* 0040ec1d  mov dword ptr [ebp - 0x128], eax */
    MR32(c->ebp+0xfffffed8u) = (c->eax);
    /* 0040ec23  mov dword ptr [esp], 0xd27f44 */
    MR32(c->esp) = (0xd27f44u);
    /* 0040ec2a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ec30u); DISPATCH_CALL(c, _ct); }
    /* 0040ec30  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ec36  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ec38  lea edx, [ebp - 0x128] */
    c->edx = (uint32_t)((c->ebp+0xfffffed8u));
    /* 0040ec3e  push edx */
    PUSH32(c->edx);
    /* 0040ec3f  lea edx, [ebp - 0x8e8] */
    c->edx = (uint32_t)((c->ebp+0xfffff718u));
    /* 0040ec45  push edx */
    PUSH32(c->edx);
    /* 0040ec46  mov byte ptr [ebp - 4], 0xc8 */
    MR8(c->ebp+0xfffffffcu) = (0xc8u);
    /* 0040ec4a  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40ec4du); DISPATCH_CALL(c, _ct); }
    /* 0040ec4d  lea ecx, [ebp - 0x8e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff718u));
    /* 0040ec53  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040ec57  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ec5du); DISPATCH_CALL(c, _ct); }
    /* 0040ec5d  push 0xd27f58 */
    PUSH32(0xd27f58u);
    /* 0040ec62  lea ecx, [ebp - 0x920] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6e0u));
    /* 0040ec68  mov byte ptr [ebp - 0x5b], 1 */
    MR8(c->ebp+0xffffffa5u) = (0x1u);
    /* 0040ec6c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ec72u); DISPATCH_CALL(c, _ct); }
    /* 0040ec72  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ec78  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ec7a  lea edx, [ebp - 0x5b] */
    c->edx = (uint32_t)((c->ebp+0xffffffa5u));
    /* 0040ec7d  push edx */
    PUSH32(c->edx);
    /* 0040ec7e  lea edx, [ebp - 0x920] */
    c->edx = (uint32_t)((c->ebp+0xfffff6e0u));
    /* 0040ec84  push edx */
    PUSH32(c->edx);
    /* 0040ec85  mov byte ptr [ebp - 4], 0xc9 */
    MR8(c->ebp+0xfffffffcu) = (0xc9u);
    /* 0040ec89  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ec8cu); DISPATCH_CALL(c, _ct); }
    /* 0040ec8c  lea ecx, [ebp - 0x920] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6e0u));
    /* 0040ec92  jmp 0x40d331 */
    goto L_0040d331;
L_0040ec14:; /* --- block --- */
    /* 0040ec14  push esi */
    PUSH32(c->esi);
    /* 0040ec15  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ec17u); DISPATCH_CALL(c, _ct); }
    /* 0040ec17  lea ecx, [ebp - 0x8e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff718u));
    /* 0040ec1d  mov dword ptr [ebp - 0x128], eax */
    MR32(c->ebp+0xfffffed8u) = (c->eax);
    /* 0040ec23  mov dword ptr [esp], 0xd27f44 */
    MR32(c->esp) = (0xd27f44u);
    /* 0040ec2a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ec30u); DISPATCH_CALL(c, _ct); }
    /* 0040ec30  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ec36  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ec38  lea edx, [ebp - 0x128] */
    c->edx = (uint32_t)((c->ebp+0xfffffed8u));
    /* 0040ec3e  push edx */
    PUSH32(c->edx);
    /* 0040ec3f  lea edx, [ebp - 0x8e8] */
    c->edx = (uint32_t)((c->ebp+0xfffff718u));
    /* 0040ec45  push edx */
    PUSH32(c->edx);
    /* 0040ec46  mov byte ptr [ebp - 4], 0xc8 */
    MR8(c->ebp+0xfffffffcu) = (0xc8u);
    /* 0040ec4a  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40ec4du); DISPATCH_CALL(c, _ct); }
    /* 0040ec4d  lea ecx, [ebp - 0x8e8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff718u));
    /* 0040ec53  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040ec57  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ec5du); DISPATCH_CALL(c, _ct); }
    /* 0040ec5d  push 0xd27f58 */
    PUSH32(0xd27f58u);
    /* 0040ec62  lea ecx, [ebp - 0x920] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6e0u));
    /* 0040ec68  mov byte ptr [ebp - 0x5b], 1 */
    MR8(c->ebp+0xffffffa5u) = (0x1u);
    /* 0040ec6c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ec72u); DISPATCH_CALL(c, _ct); }
    /* 0040ec72  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ec78  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ec7a  lea edx, [ebp - 0x5b] */
    c->edx = (uint32_t)((c->ebp+0xffffffa5u));
    /* 0040ec7d  push edx */
    PUSH32(c->edx);
    /* 0040ec7e  lea edx, [ebp - 0x920] */
    c->edx = (uint32_t)((c->ebp+0xfffff6e0u));
    /* 0040ec84  push edx */
    PUSH32(c->edx);
    /* 0040ec85  mov byte ptr [ebp - 4], 0xc9 */
    MR8(c->ebp+0xfffffffcu) = (0xc9u);
    /* 0040ec89  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ec8cu); DISPATCH_CALL(c, _ct); }
    /* 0040ec8c  lea ecx, [ebp - 0x920] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6e0u));
    /* 0040ec92  jmp 0x40d331 */
    goto L_0040d331;
L_0040ec97:; /* --- block --- */
    /* 0040ec97  push 0xd27f74 */
    PUSH32(0xd27f74u);
    /* 0040ec9c  lea ecx, [ebp - 0x958] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6a8u));
    /* 0040eca2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eca8u); DISPATCH_CALL(c, _ct); }
    /* 0040eca8  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ecae  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ecb0  push esi */
    PUSH32(c->esi);
    /* 0040ecb1  lea edx, [ebp - 0x958] */
    c->edx = (uint32_t)((c->ebp+0xfffff6a8u));
    /* 0040ecb7  push edx */
    PUSH32(c->edx);
    /* 0040ecb8  mov byte ptr [ebp - 4], 0xca */
    MR8(c->ebp+0xfffffffcu) = (0xcau);
    /* 0040ecbc  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40ecbfu); DISPATCH_CALL(c, _ct); }
    /* 0040ecbf  lea ecx, [ebp - 0x958] */
    c->ecx = (uint32_t)((c->ebp+0xfffff6a8u));
    /* 0040ecc5  jmp 0x40d331 */
    goto L_0040d331;
L_0040ecca:; /* --- block --- */
    /* 0040ecca  push 0xd27f88 */
    PUSH32(0xd27f88u);
    /* 0040eccf  lea ecx, [ebp - 0x990] */
    c->ecx = (uint32_t)((c->ebp+0xfffff670u));
    /* 0040ecd5  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ecdbu); DISPATCH_CALL(c, _ct); }
    /* 0040ecdb  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ece1  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ece3  push esi */
    PUSH32(c->esi);
    /* 0040ece4  lea edx, [ebp - 0x990] */
    c->edx = (uint32_t)((c->ebp+0xfffff670u));
    /* 0040ecea  push edx */
    PUSH32(c->edx);
    /* 0040eceb  mov byte ptr [ebp - 4], 0xcb */
    MR8(c->ebp+0xfffffffcu) = (0xcbu);
    /* 0040ecef  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40ecf2u); DISPATCH_CALL(c, _ct); }
    /* 0040ecf2  lea ecx, [ebp - 0x990] */
    c->ecx = (uint32_t)((c->ebp+0xfffff670u));
    /* 0040ecf8  jmp 0x40d331 */
    goto L_0040d331;
L_0040ecfd:; /* --- block --- */
    /* 0040ecfd  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ed01  jb 0x40ed08 */
    if(CC_B) goto L_0040ed08;
    goto L_0040ed03;
L_0040ed03:; /* --- block --- */
    /* 0040ed03  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040ed06  jmp 0x40ed0b */
    goto L_0040ed0b;
L_0040ed08:; /* --- block --- */
    /* 0040ed08  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040ed0b  push esi */
    PUSH32(c->esi);
    /* 0040ed0c  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ed0eu); DISPATCH_CALL(c, _ct); }
    /* 0040ed0e  lea ecx, [ebp - 0x9c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff638u));
    /* 0040ed14  mov dword ptr [ebp - 0x13c], eax */
    MR32(c->ebp+0xfffffec4u) = (c->eax);
    /* 0040ed1a  mov dword ptr [esp], 0xd27f9c */
    MR32(c->esp) = (0xd27f9cu);
    /* 0040ed21  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ed27u); DISPATCH_CALL(c, _ct); }
    /* 0040ed27  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ed2d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ed2f  lea edx, [ebp - 0x13c] */
    c->edx = (uint32_t)((c->ebp+0xfffffec4u));
    /* 0040ed35  push edx */
    PUSH32(c->edx);
    /* 0040ed36  lea edx, [ebp - 0x9c8] */
    c->edx = (uint32_t)((c->ebp+0xfffff638u));
    /* 0040ed3c  push edx */
    PUSH32(c->edx);
    /* 0040ed3d  mov byte ptr [ebp - 4], 0xcc */
    MR8(c->ebp+0xfffffffcu) = (0xccu);
    /* 0040ed41  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40ed44u); DISPATCH_CALL(c, _ct); }
    /* 0040ed44  lea ecx, [ebp - 0x9c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff638u));
    /* 0040ed4a  jmp 0x40d331 */
    goto L_0040d331;
L_0040ed0b:; /* --- block --- */
    /* 0040ed0b  push esi */
    PUSH32(c->esi);
    /* 0040ed0c  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ed0eu); DISPATCH_CALL(c, _ct); }
    /* 0040ed0e  lea ecx, [ebp - 0x9c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff638u));
    /* 0040ed14  mov dword ptr [ebp - 0x13c], eax */
    MR32(c->ebp+0xfffffec4u) = (c->eax);
    /* 0040ed1a  mov dword ptr [esp], 0xd27f9c */
    MR32(c->esp) = (0xd27f9cu);
    /* 0040ed21  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ed27u); DISPATCH_CALL(c, _ct); }
    /* 0040ed27  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ed2d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ed2f  lea edx, [ebp - 0x13c] */
    c->edx = (uint32_t)((c->ebp+0xfffffec4u));
    /* 0040ed35  push edx */
    PUSH32(c->edx);
    /* 0040ed36  lea edx, [ebp - 0x9c8] */
    c->edx = (uint32_t)((c->ebp+0xfffff638u));
    /* 0040ed3c  push edx */
    PUSH32(c->edx);
    /* 0040ed3d  mov byte ptr [ebp - 4], 0xcc */
    MR8(c->ebp+0xfffffffcu) = (0xccu);
    /* 0040ed41  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40ed44u); DISPATCH_CALL(c, _ct); }
    /* 0040ed44  lea ecx, [ebp - 0x9c8] */
    c->ecx = (uint32_t)((c->ebp+0xfffff638u));
    /* 0040ed4a  jmp 0x40d331 */
    goto L_0040d331;
L_0040ed4f:; /* --- block --- */
    /* 0040ed4f  cmp dword ptr [esi + 0x18], 0x10 */
    { uint32_t _a=MR32(c->esi+0x18u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ed53  jb 0x40ed5a */
    if(CC_B) goto L_0040ed5a;
    goto L_0040ed55;
L_0040ed55:; /* --- block --- */
    /* 0040ed55  mov esi, dword ptr [esi + 4] */
    c->esi = (uint32_t)(MR32(c->esi+0x4u));
    /* 0040ed58  jmp 0x40ed5d */
    goto L_0040ed5d;
L_0040ed5a:; /* --- block --- */
    /* 0040ed5a  add esi, 4 */
    { uint32_t _a=c->esi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 0040ed5d  push esi */
    PUSH32(c->esi);
    /* 0040ed5e  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ed60u); DISPATCH_CALL(c, _ct); }
    /* 0040ed60  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040ed62  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040ed65  lea ecx, [ebp - 0xa00] */
    c->ecx = (uint32_t)((c->ebp+0xfffff600u));
    /* 0040ed6b  mov byte ptr [ebp - 0xe], al */
    MR8(c->ebp+0xfffffff2u) = ((uint8_t)c->eax);
    /* 0040ed6e  mov dword ptr [esp], 0xd27fac */
    MR32(c->esp) = (0xd27facu);
    /* 0040ed75  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ed7bu); DISPATCH_CALL(c, _ct); }
    /* 0040ed7b  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ed81  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ed83  lea edx, [ebp - 0xe] */
    c->edx = (uint32_t)((c->ebp+0xfffffff2u));
    /* 0040ed86  push edx */
    PUSH32(c->edx);
    /* 0040ed87  lea edx, [ebp - 0xa00] */
    c->edx = (uint32_t)((c->ebp+0xfffff600u));
    /* 0040ed8d  push edx */
    PUSH32(c->edx);
    /* 0040ed8e  mov byte ptr [ebp - 4], 0xcd */
    MR8(c->ebp+0xfffffffcu) = (0xcdu);
    /* 0040ed92  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ed95u); DISPATCH_CALL(c, _ct); }
    /* 0040ed95  lea ecx, [ebp - 0xa00] */
    c->ecx = (uint32_t)((c->ebp+0xfffff600u));
    /* 0040ed9b  jmp 0x40d331 */
    goto L_0040d331;
L_0040ed5d:; /* --- block --- */
    /* 0040ed5d  push esi */
    PUSH32(c->esi);
    /* 0040ed5e  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x40ed60u); DISPATCH_CALL(c, _ct); }
    /* 0040ed60  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 0040ed62  setg al */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((CC_G) ? 1u : 0u)&0xffu);
    /* 0040ed65  lea ecx, [ebp - 0xa00] */
    c->ecx = (uint32_t)((c->ebp+0xfffff600u));
    /* 0040ed6b  mov byte ptr [ebp - 0xe], al */
    MR8(c->ebp+0xfffffff2u) = ((uint8_t)c->eax);
    /* 0040ed6e  mov dword ptr [esp], 0xd27fac */
    MR32(c->esp) = (0xd27facu);
    /* 0040ed75  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ed7bu); DISPATCH_CALL(c, _ct); }
    /* 0040ed7b  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ed81  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ed83  lea edx, [ebp - 0xe] */
    c->edx = (uint32_t)((c->ebp+0xfffffff2u));
    /* 0040ed86  push edx */
    PUSH32(c->edx);
    /* 0040ed87  lea edx, [ebp - 0xa00] */
    c->edx = (uint32_t)((c->ebp+0xfffff600u));
    /* 0040ed8d  push edx */
    PUSH32(c->edx);
    /* 0040ed8e  mov byte ptr [ebp - 4], 0xcd */
    MR8(c->ebp+0xfffffffcu) = (0xcdu);
    /* 0040ed92  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40ed95u); DISPATCH_CALL(c, _ct); }
    /* 0040ed95  lea ecx, [ebp - 0xa00] */
    c->ecx = (uint32_t)((c->ebp+0xfffff600u));
    /* 0040ed9b  jmp 0x40d331 */
    goto L_0040d331;
L_0040eda0:; /* --- block --- */
    /* 0040eda0  push 1 */
    PUSH32(0x1u);
    /* 0040eda2  jmp 0x40eda6 */
    goto L_0040eda6;
L_0040eda4:; /* --- block --- */
    /* 0040eda4  push 0 */
    PUSH32(0x0u);
    /* 0040eda6  mov ecx, dword ptr [ebp - 0x50] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffb0u));
    /* 0040eda9  push esi */
    PUSH32(c->esi);
    /* 0040edaa  call 0x40b342 */
    PUSH32(0x40edafu); sub_0040b342(c);
    /* 0040edaf  mov eax, dword ptr [ebp - 0xe4] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffff1cu));
    /* 0040edb5  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 0040edb7  mov dword ptr [ebp - 0xe4], eax */
    MR32(c->ebp+0xffffff1cu) = (c->eax);
    /* 0040edbd  cmp eax, dword ptr [ebp - 0x110] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xfffffef0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0040edc3  jne 0x40d2b2 */
    if(CC_NE) goto L_0040d2b2;
    goto L_0040edc9;
L_0040eda6:; /* --- block --- */
    /* 0040eda6  mov ecx, dword ptr [ebp - 0x50] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xffffffb0u));
    /* 0040eda9  push esi */
    PUSH32(c->esi);
    /* 0040edaa  call 0x40b342 */
    PUSH32(0x40edafu); sub_0040b342(c);
    /* 0040edaf  mov eax, dword ptr [ebp - 0xe4] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffff1cu));
    /* 0040edb5  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 0040edb7  mov dword ptr [ebp - 0xe4], eax */
    MR32(c->ebp+0xffffff1cu) = (c->eax);
    /* 0040edbd  cmp eax, dword ptr [ebp - 0x110] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xfffffef0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0040edc3  jne 0x40d2b2 */
    if(CC_NE) goto L_0040d2b2;
    goto L_0040edc9;
L_0040edaf:; /* --- block --- */
    /* 0040edaf  mov eax, dword ptr [ebp - 0xe4] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffff1cu));
    /* 0040edb5  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 0040edb7  mov dword ptr [ebp - 0xe4], eax */
    MR32(c->ebp+0xffffff1cu) = (c->eax);
    /* 0040edbd  cmp eax, dword ptr [ebp - 0x110] */
    { uint32_t _a=c->eax,_b=MR32(c->ebp+0xfffffef0u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 0040edc3  jne 0x40d2b2 */
    if(CC_NE) goto L_0040d2b2;
    goto L_0040edc9;
L_0040edc9:; /* --- block --- */
    /* 0040edc9  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x3fu); c->edi = (uint32_t)(_r); }
    /* 0040edcb  lea ecx, [ebp - 0x114] */
    c->ecx = (uint32_t)((c->ebp+0xfffffeecu));
    /* 0040edd1  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040edd5  call 0x4163aa */
    PUSH32(0x40eddau); sub_004163aa(c);
    /* 0040edda  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040ede0  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040ede4  call 0x416a18 */
    PUSH32(0x40ede9u); sub_00416a18(c);
    /* 0040ede9  mov eax, dword ptr [0x1174d94] */
    c->eax = (uint32_t)(MR32(0x1174d94u));
    /* 0040edee  mov esi, dword ptr [0x12b959c] */
    c->esi = (uint32_t)(MR32(0x12b959cu));
    /* 0040edf4  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040edf7  jne 0x40f029 */
    if(CC_NE) goto L_0040f029;
    goto L_0040edfd;
L_0040edcb:; /* --- block --- */
    /* 0040edcb  lea ecx, [ebp - 0x114] */
    c->ecx = (uint32_t)((c->ebp+0xfffffeecu));
    /* 0040edd1  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040edd5  call 0x4163aa */
    PUSH32(0x40eddau); sub_004163aa(c);
    /* 0040edda  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040ede0  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040ede4  call 0x416a18 */
    PUSH32(0x40ede9u); sub_00416a18(c);
    /* 0040ede9  mov eax, dword ptr [0x1174d94] */
    c->eax = (uint32_t)(MR32(0x1174d94u));
    /* 0040edee  mov esi, dword ptr [0x12b959c] */
    c->esi = (uint32_t)(MR32(0x12b959cu));
    /* 0040edf4  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040edf7  jne 0x40f029 */
    if(CC_NE) goto L_0040f029;
    goto L_0040edfd;
L_0040ede9:; /* --- block --- */
    /* 0040ede9  mov eax, dword ptr [0x1174d94] */
    c->eax = (uint32_t)(MR32(0x1174d94u));
    /* 0040edee  mov esi, dword ptr [0x12b959c] */
    c->esi = (uint32_t)(MR32(0x12b959cu));
    /* 0040edf4  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040edf7  jne 0x40f029 */
    if(CC_NE) goto L_0040f029;
    goto L_0040edfd;
L_0040edfd:; /* --- block --- */
    /* 0040edfd  push 0xd26191 */
    PUSH32(0xd26191u);
    /* 0040ee02  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040ee08  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ee0eu); DISPATCH_CALL(c, _ct); }
    /* 0040ee0e  push 0xd28034 */
    PUSH32(0xd28034u);
    /* 0040ee13  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040ee19  mov byte ptr [ebp - 4], 0xd1 */
    MR8(c->ebp+0xfffffffcu) = (0xd1u);
    /* 0040ee1d  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ee23u); DISPATCH_CALL(c, _ct); }
    /* 0040ee23  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ee29  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ee2b  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040ee31  push edx */
    PUSH32(c->edx);
    /* 0040ee32  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040ee38  push edx */
    PUSH32(c->edx);
    /* 0040ee39  mov byte ptr [ebp - 4], 0xd2 */
    MR8(c->ebp+0xfffffffcu) = (0xd2u);
    /* 0040ee3d  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40ee40u); DISPATCH_CALL(c, _ct); }
    /* 0040ee40  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040ee43  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040ee49  sete bl */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_E) ? 1u : 0u)&0xffu);
    /* 0040ee4c  mov byte ptr [ebp - 4], 0xd1 */
    MR8(c->ebp+0xfffffffcu) = (0xd1u);
    /* 0040ee50  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ee56u); DISPATCH_CALL(c, _ct); }
    /* 0040ee56  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040ee5c  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040ee60  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ee66u); DISPATCH_CALL(c, _ct); }
    /* 0040ee66  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040ee6c  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040ee6e  je 0x40ef99 */
    if(CC_E) goto L_0040ef99;
    goto L_0040ee74;
L_0040ee74:; /* --- block --- */
    /* 0040ee74  push 0xd28064 */
    PUSH32(0xd28064u);
    /* 0040ee79  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ee7fu); DISPATCH_CALL(c, _ct); }
    /* 0040ee7f  push 0xd28074 */
    PUSH32(0xd28074u);
    /* 0040ee84  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040ee8a  mov byte ptr [ebp - 4], 0xd3 */
    MR8(c->ebp+0xfffffffcu) = (0xd3u);
    /* 0040ee8e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40ee94u); DISPATCH_CALL(c, _ct); }
    /* 0040ee94  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040ee9a  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040ee9c  push 0xd28044 */
    PUSH32(0xd28044u);
    /* 0040eea1  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040eea7  push edx */
    PUSH32(c->edx);
    /* 0040eea8  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040eeae  push edx */
    PUSH32(c->edx);
    /* 0040eeaf  mov byte ptr [ebp - 4], 0xd4 */
    MR8(c->ebp+0xfffffffcu) = (0xd4u);
    /* 0040eeb3  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40eeb6u); DISPATCH_CALL(c, _ct); }
    /* 0040eeb6  push eax */
    PUSH32(c->eax);
    /* 0040eeb7  lea eax, [ebp - 0x108] */
    c->eax = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040eebd  push eax */
    PUSH32(c->eax);
    /* 0040eebe  call esi */
    { uint32_t _ct = c->esi; PUSH32(0x40eec0u); DISPATCH_CALL(c, _ct); }
    /* 0040eec0  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040eec3  mov ecx, dword ptr [0x1174d94] */
    c->ecx = (uint32_t)(MR32(0x1174d94u));
    /* 0040eec9  push eax */
    PUSH32(c->eax);
    /* 0040eeca  mov byte ptr [ebp - 4], 0xd5 */
    MR8(c->ebp+0xfffffffcu) = (0xd5u);
    /* 0040eece  call dword ptr [0x12b9520] */
    { uint32_t _ct = MR32(0x12b9520u); PUSH32(0x40eed4u); DISPATCH_CALL(c, _ct); }
    /* 0040eed4  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040eeda  mov byte ptr [ebp - 4], 0xd4 */
    MR8(c->ebp+0xfffffffcu) = (0xd4u);
    /* 0040eede  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40eee4u); DISPATCH_CALL(c, _ct); }
    /* 0040eee4  mov byte ptr [ebp - 4], 0xd3 */
    MR8(c->ebp+0xfffffffcu) = (0xd3u);
    /* 0040eee8  jmp 0x40f00d */
    goto L_0040f00d;
L_0040eeed:; /* --- block --- */
    /* 0040eeed  push 0xd27bb8 */
    PUSH32(0xd27bb8u);
    /* 0040eef2  lea ecx, [ebp - 0xa38] */
    c->ecx = (uint32_t)((c->ebp+0xfffff5c8u));
    /* 0040eef8  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40eefeu); DISPATCH_CALL(c, _ct); }
    /* 0040eefe  lea eax, [ebp - 0xa38] */
    c->eax = (uint32_t)((c->ebp+0xfffff5c8u));
    /* 0040ef04  push eax */
    PUSH32(c->eax);
    /* 0040ef05  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040ef0b  mov byte ptr [ebp - 4], 0x8c */
    MR8(c->ebp+0xfffffffcu) = (0x8cu);
    /* 0040ef0f  call 0x48c6a9 */
    PUSH32(0x40ef14u); sub_0048c6a9(c);
    /* 0040ef14  lea ecx, [ebp - 0xa38] */
    c->ecx = (uint32_t)((c->ebp+0xfffff5c8u));
    /* 0040ef1a  mov byte ptr [ebp - 4], 0x68 */
    MR8(c->ebp+0xfffffffcu) = (0x68u);
    /* 0040ef1e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ef24u); DISPATCH_CALL(c, _ct); }
    /* 0040ef24  lea ecx, [ebp - 0x114] */
    c->ecx = (uint32_t)((c->ebp+0xfffffeecu));
    /* 0040ef2a  mov byte ptr [ebp - 4], 7 */
    MR8(c->ebp+0xfffffffcu) = (0x7u);
    /* 0040ef2e  call 0x4163aa */
    PUSH32(0x40ef33u); sub_004163aa(c);
    /* 0040ef33  lea ecx, [ebp - 0xa4] */
    c->ecx = (uint32_t)((c->ebp+0xffffff5cu));
    /* 0040ef39  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040ef3d  call 0x416a18 */
    PUSH32(0x40ef42u); sub_00416a18(c);
    /* 0040ef42  xor bl, bl */
    { uint32_t _r=((uint8_t)c->ebx) ^ ((uint8_t)c->ebx); FLAGS_LOG_M(_r,8,0x3fu); c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 0040ef44  lea ecx, [ebp + 0x54] */
    c->ecx = (uint32_t)((c->ebp+0x54u));
    /* 0040ef47  mov byte ptr [ebp - 4], 2 */
    MR8(c->ebp+0xfffffffcu) = (0x2u);
    /* 0040ef4b  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ef51u); DISPATCH_CALL(c, _ct); }
    /* 0040ef51  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 0040ef54  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 0040ef58  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ef5eu); DISPATCH_CALL(c, _ct); }
    /* 0040ef5e  lea ecx, [ebp + 0x38] */
    c->ecx = (uint32_t)((c->ebp+0x38u));
    /* 0040ef61  mov byte ptr [ebp - 4], 0 */
    MR8(c->ebp+0xfffffffcu) = (0x0u);
    /* 0040ef65  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ef6bu); DISPATCH_CALL(c, _ct); }
    /* 0040ef6b  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0040ef6f  lea ecx, [ebp + 0x1c] */
    c->ecx = (uint32_t)((c->ebp+0x1cu));
    /* 0040ef72  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ef78u); DISPATCH_CALL(c, _ct); }
    /* 0040ef78  mov al, bl */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((uint8_t)c->ebx)&0xffu);
    /* 0040ef7a  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0040ef7d  mov dword ptr fs:[0], ecx */
    MR32(c->fs_base) = (c->ecx);
    /* 0040ef84  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040ef85  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0040ef86  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0040ef87  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0040ef88  mov ecx, dword ptr [ebp + 0x70] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x70u));
    /* 0040ef8b  xor ecx, ebp */
    { uint32_t _r=(c->ecx) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0040ef8d  call 0x8adf18 */
    PUSH32(0x40ef92u); sub_008adf18(c);
    /* 0040ef92  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 0040ef95  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 0040ef96  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_0040ef44:; /* --- block --- */
    /* 0040ef44  lea ecx, [ebp + 0x54] */
    c->ecx = (uint32_t)((c->ebp+0x54u));
    /* 0040ef47  mov byte ptr [ebp - 4], 2 */
    MR8(c->ebp+0xfffffffcu) = (0x2u);
    /* 0040ef4b  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ef51u); DISPATCH_CALL(c, _ct); }
    /* 0040ef51  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 0040ef54  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 0040ef58  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ef5eu); DISPATCH_CALL(c, _ct); }
    /* 0040ef5e  lea ecx, [ebp + 0x38] */
    c->ecx = (uint32_t)((c->ebp+0x38u));
    /* 0040ef61  mov byte ptr [ebp - 4], 0 */
    MR8(c->ebp+0xfffffffcu) = (0x0u);
    /* 0040ef65  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ef6bu); DISPATCH_CALL(c, _ct); }
    /* 0040ef6b  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 0040ef6f  lea ecx, [ebp + 0x1c] */
    c->ecx = (uint32_t)((c->ebp+0x1cu));
    /* 0040ef72  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40ef78u); DISPATCH_CALL(c, _ct); }
    /* 0040ef78  mov al, bl */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)(((uint8_t)c->ebx)&0xffu);
    /* 0040ef7a  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 0040ef7d  mov dword ptr fs:[0], ecx */
    MR32(c->fs_base) = (c->ecx);
    /* 0040ef84  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0040ef85  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 0040ef86  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0040ef87  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0040ef88  mov ecx, dword ptr [ebp + 0x70] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x70u));
    /* 0040ef8b  xor ecx, ebp */
    { uint32_t _r=(c->ecx) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 0040ef8d  call 0x8adf18 */
    PUSH32(0x40ef92u); sub_008adf18(c);
    /* 0040ef92  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 0040ef95  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 0040ef96  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_0040ef99:; /* --- block --- */
    /* 0040ef99  push 0xd26192 */
    PUSH32(0xd26192u);
    /* 0040ef9e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40efa4u); DISPATCH_CALL(c, _ct); }
    /* 0040efa4  push 0xd280a0 */
    PUSH32(0xd280a0u);
    /* 0040efa9  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040efaf  mov byte ptr [ebp - 4], 0xd6 */
    MR8(c->ebp+0xfffffffcu) = (0xd6u);
    /* 0040efb3  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40efb9u); DISPATCH_CALL(c, _ct); }
    /* 0040efb9  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040efbf  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040efc1  push 0xd28084 */
    PUSH32(0xd28084u);
    /* 0040efc6  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040efcc  push edx */
    PUSH32(c->edx);
    /* 0040efcd  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040efd3  push edx */
    PUSH32(c->edx);
    /* 0040efd4  mov byte ptr [ebp - 4], 0xd7 */
    MR8(c->ebp+0xfffffffcu) = (0xd7u);
    /* 0040efd8  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40efdbu); DISPATCH_CALL(c, _ct); }
    /* 0040efdb  push eax */
    PUSH32(c->eax);
    /* 0040efdc  lea eax, [ebp - 0x108] */
    c->eax = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040efe2  push eax */
    PUSH32(c->eax);
    /* 0040efe3  call esi */
    { uint32_t _ct = c->esi; PUSH32(0x40efe5u); DISPATCH_CALL(c, _ct); }
    /* 0040efe5  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040efe8  mov ecx, dword ptr [0x1174d94] */
    c->ecx = (uint32_t)(MR32(0x1174d94u));
    /* 0040efee  push eax */
    PUSH32(c->eax);
    /* 0040efef  mov byte ptr [ebp - 4], 0xd8 */
    MR8(c->ebp+0xfffffffcu) = (0xd8u);
    /* 0040eff3  call dword ptr [0x12b9520] */
    { uint32_t _ct = MR32(0x12b9520u); PUSH32(0x40eff9u); DISPATCH_CALL(c, _ct); }
    /* 0040eff9  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040efff  mov byte ptr [ebp - 4], 0xd7 */
    MR8(c->ebp+0xfffffffcu) = (0xd7u);
    /* 0040f003  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f009u); DISPATCH_CALL(c, _ct); }
    /* 0040f009  mov byte ptr [ebp - 4], 0xd6 */
    MR8(c->ebp+0xfffffffcu) = (0xd6u);
    /* 0040f00d  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f013  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f019u); DISPATCH_CALL(c, _ct); }
    /* 0040f019  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f01f  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f023  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f029u); DISPATCH_CALL(c, _ct); }
    /* 0040f029  mov ecx, dword ptr [0x11764dc] */
    c->ecx = (uint32_t)(MR32(0x11764dcu));
    /* 0040f02f  call 0x48b7b3 */
    PUSH32(0x40f034u); sub_0048b7b3(c);
    /* 0040f034  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040f037  jne 0x40f1b6 */
    if(CC_NE) goto L_0040f1b6;
    goto L_0040f03d;
L_0040f00d:; /* --- block --- */
    /* 0040f00d  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f013  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f019u); DISPATCH_CALL(c, _ct); }
    /* 0040f019  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f01f  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f023  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f029u); DISPATCH_CALL(c, _ct); }
    /* 0040f029  mov ecx, dword ptr [0x11764dc] */
    c->ecx = (uint32_t)(MR32(0x11764dcu));
    /* 0040f02f  call 0x48b7b3 */
    PUSH32(0x40f034u); sub_0048b7b3(c);
    /* 0040f034  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040f037  jne 0x40f1b6 */
    if(CC_NE) goto L_0040f1b6;
    goto L_0040f03d;
L_0040f029:; /* --- block --- */
    /* 0040f029  mov ecx, dword ptr [0x11764dc] */
    c->ecx = (uint32_t)(MR32(0x11764dcu));
    /* 0040f02f  call 0x48b7b3 */
    PUSH32(0x40f034u); sub_0048b7b3(c);
    /* 0040f034  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040f037  jne 0x40f1b6 */
    if(CC_NE) goto L_0040f1b6;
    goto L_0040f03d;
L_0040f03d:; /* --- block --- */
    /* 0040f03d  push 0xd26193 */
    PUSH32(0xd26193u);
    /* 0040f042  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f048  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f04eu); DISPATCH_CALL(c, _ct); }
    /* 0040f04e  push 0xd280b0 */
    PUSH32(0xd280b0u);
    /* 0040f053  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f059  mov byte ptr [ebp - 4], 0xd9 */
    MR8(c->ebp+0xfffffffcu) = (0xd9u);
    /* 0040f05d  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f063u); DISPATCH_CALL(c, _ct); }
    /* 0040f063  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f069  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f06b  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f071  push edx */
    PUSH32(c->edx);
    /* 0040f072  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f078  push edx */
    PUSH32(c->edx);
    /* 0040f079  mov byte ptr [ebp - 4], 0xda */
    MR8(c->ebp+0xfffffffcu) = (0xdau);
    /* 0040f07d  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40f080u); DISPATCH_CALL(c, _ct); }
    /* 0040f080  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040f083  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f089  sete bl */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_E) ? 1u : 0u)&0xffu);
    /* 0040f08c  mov byte ptr [ebp - 4], 0xd9 */
    MR8(c->ebp+0xfffffffcu) = (0xd9u);
    /* 0040f090  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f096u); DISPATCH_CALL(c, _ct); }
    /* 0040f096  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f09c  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f0a0  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f0a6u); DISPATCH_CALL(c, _ct); }
    /* 0040f0a6  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f0ac  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040f0ae  je 0x40f125 */
    if(CC_E) goto L_0040f125;
    goto L_0040f0b0;
L_0040f0b0:; /* --- block --- */
    /* 0040f0b0  push 0xd280dc */
    PUSH32(0xd280dcu);
    /* 0040f0b5  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f0bbu); DISPATCH_CALL(c, _ct); }
    /* 0040f0bb  push 0xd280ec */
    PUSH32(0xd280ecu);
    /* 0040f0c0  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f0c6  mov byte ptr [ebp - 4], 0xdb */
    MR8(c->ebp+0xfffffffcu) = (0xdbu);
    /* 0040f0ca  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f0d0u); DISPATCH_CALL(c, _ct); }
    /* 0040f0d0  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f0d6  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f0d8  push 0xd280c0 */
    PUSH32(0xd280c0u);
    /* 0040f0dd  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f0e3  push edx */
    PUSH32(c->edx);
    /* 0040f0e4  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f0ea  push edx */
    PUSH32(c->edx);
    /* 0040f0eb  mov byte ptr [ebp - 4], 0xdc */
    MR8(c->ebp+0xfffffffcu) = (0xdcu);
    /* 0040f0ef  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40f0f2u); DISPATCH_CALL(c, _ct); }
    /* 0040f0f2  push eax */
    PUSH32(c->eax);
    /* 0040f0f3  lea eax, [ebp - 0x108] */
    c->eax = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f0f9  push eax */
    PUSH32(c->eax);
    /* 0040f0fa  call esi */
    { uint32_t _ct = c->esi; PUSH32(0x40f0fcu); DISPATCH_CALL(c, _ct); }
    /* 0040f0fc  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040f0ff  mov ecx, dword ptr [0x11764dc] */
    c->ecx = (uint32_t)(MR32(0x11764dcu));
    /* 0040f105  push eax */
    PUSH32(c->eax);
    /* 0040f106  mov byte ptr [ebp - 4], 0xdd */
    MR8(c->ebp+0xfffffffcu) = (0xddu);
    /* 0040f10a  call 0x48b7b6 */
    PUSH32(0x40f10fu); sub_0048b7b6(c);
    /* 0040f10f  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f115  mov byte ptr [ebp - 4], 0xdc */
    MR8(c->ebp+0xfffffffcu) = (0xdcu);
    /* 0040f119  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f11fu); DISPATCH_CALL(c, _ct); }
    /* 0040f11f  mov byte ptr [ebp - 4], 0xdb */
    MR8(c->ebp+0xfffffffcu) = (0xdbu);
    /* 0040f123  jmp 0x40f198 */
    goto L_0040f198;
L_0040f125:; /* --- block --- */
    /* 0040f125  push 0xd2619a */
    PUSH32(0xd2619au);
    /* 0040f12a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f130u); DISPATCH_CALL(c, _ct); }
    /* 0040f130  push 0xd28118 */
    PUSH32(0xd28118u);
    /* 0040f135  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f13b  mov byte ptr [ebp - 4], 0xde */
    MR8(c->ebp+0xfffffffcu) = (0xdeu);
    /* 0040f13f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f145u); DISPATCH_CALL(c, _ct); }
    /* 0040f145  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f14b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f14d  push 0xd280fc */
    PUSH32(0xd280fcu);
    /* 0040f152  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f158  push edx */
    PUSH32(c->edx);
    /* 0040f159  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f15f  push edx */
    PUSH32(c->edx);
    /* 0040f160  mov byte ptr [ebp - 4], 0xdf */
    MR8(c->ebp+0xfffffffcu) = (0xdfu);
    /* 0040f164  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40f167u); DISPATCH_CALL(c, _ct); }
    /* 0040f167  push eax */
    PUSH32(c->eax);
    /* 0040f168  lea eax, [ebp - 0x108] */
    c->eax = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f16e  push eax */
    PUSH32(c->eax);
    /* 0040f16f  call esi */
    { uint32_t _ct = c->esi; PUSH32(0x40f171u); DISPATCH_CALL(c, _ct); }
    /* 0040f171  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040f174  mov ecx, dword ptr [0x11764dc] */
    c->ecx = (uint32_t)(MR32(0x11764dcu));
    /* 0040f17a  push eax */
    PUSH32(c->eax);
    /* 0040f17b  mov byte ptr [ebp - 4], 0xe0 */
    MR8(c->ebp+0xfffffffcu) = (0xe0u);
    /* 0040f17f  call 0x48b7b6 */
    PUSH32(0x40f184u); sub_0048b7b6(c);
    /* 0040f184  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f18a  mov byte ptr [ebp - 4], 0xdf */
    MR8(c->ebp+0xfffffffcu) = (0xdfu);
    /* 0040f18e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f194u); DISPATCH_CALL(c, _ct); }
    /* 0040f194  mov byte ptr [ebp - 4], 0xde */
    MR8(c->ebp+0xfffffffcu) = (0xdeu);
    /* 0040f198  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f19e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f1a4u); DISPATCH_CALL(c, _ct); }
    /* 0040f1a4  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f1aa  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f1ae  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f1b4u); DISPATCH_CALL(c, _ct); }
    /* 0040f1b4  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0040f1b6  mov eax, dword ptr [0x117656c] */
    c->eax = (uint32_t)(MR32(0x117656cu));
    /* 0040f1bb  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040f1be  jne 0x40f33d */
    if(CC_NE) goto L_0040f33d;
    goto L_0040f1c4;
L_0040f198:; /* --- block --- */
    /* 0040f198  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f19e  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f1a4u); DISPATCH_CALL(c, _ct); }
    /* 0040f1a4  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f1aa  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f1ae  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f1b4u); DISPATCH_CALL(c, _ct); }
    /* 0040f1b4  xor edi, edi */
    { uint32_t _r=(c->edi) ^ (c->edi); FLAGS_LOG_M(_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 0040f1b6  mov eax, dword ptr [0x117656c] */
    c->eax = (uint32_t)(MR32(0x117656cu));
    /* 0040f1bb  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040f1be  jne 0x40f33d */
    if(CC_NE) goto L_0040f33d;
    goto L_0040f1c4;
L_0040f1b6:; /* --- block --- */
    /* 0040f1b6  mov eax, dword ptr [0x117656c] */
    c->eax = (uint32_t)(MR32(0x117656cu));
    /* 0040f1bb  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040f1be  jne 0x40f33d */
    if(CC_NE) goto L_0040f33d;
    goto L_0040f1c4;
L_0040f1c4:; /* --- block --- */
    /* 0040f1c4  push 0xd2619b */
    PUSH32(0xd2619bu);
    /* 0040f1c9  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f1cf  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f1d5u); DISPATCH_CALL(c, _ct); }
    /* 0040f1d5  push 0xd28128 */
    PUSH32(0xd28128u);
    /* 0040f1da  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f1e0  mov byte ptr [ebp - 4], 0xe1 */
    MR8(c->ebp+0xfffffffcu) = (0xe1u);
    /* 0040f1e4  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f1eau); DISPATCH_CALL(c, _ct); }
    /* 0040f1ea  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f1f0  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f1f2  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f1f8  push edx */
    PUSH32(c->edx);
    /* 0040f1f9  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f1ff  push edx */
    PUSH32(c->edx);
    /* 0040f200  mov byte ptr [ebp - 4], 0xe2 */
    MR8(c->ebp+0xfffffffcu) = (0xe2u);
    /* 0040f204  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40f207u); DISPATCH_CALL(c, _ct); }
    /* 0040f207  cmp dword ptr [eax + 0x14], edi */
    { uint32_t _a=MR32(c->eax+0x14u),_b=c->edi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0040f20a  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f210  sete bl */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)(((CC_E) ? 1u : 0u)&0xffu);
    /* 0040f213  mov byte ptr [ebp - 4], 0xe1 */
    MR8(c->ebp+0xfffffffcu) = (0xe1u);
    /* 0040f217  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f21du); DISPATCH_CALL(c, _ct); }
    /* 0040f21d  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f223  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f227  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f22du); DISPATCH_CALL(c, _ct); }
    /* 0040f22d  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f233  test bl, bl */
    { uint32_t _r=(uint8_t)c->ebx & (uint8_t)c->ebx; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040f235  je 0x40f2ad */
    if(CC_E) goto L_0040f2ad;
    goto L_0040f237;
L_0040f237:; /* --- block --- */
    /* 0040f237  push 0xd28150 */
    PUSH32(0xd28150u);
    /* 0040f23c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f242u); DISPATCH_CALL(c, _ct); }
    /* 0040f242  push 0xd28160 */
    PUSH32(0xd28160u);
    /* 0040f247  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f24d  mov byte ptr [ebp - 4], 0xe3 */
    MR8(c->ebp+0xfffffffcu) = (0xe3u);
    /* 0040f251  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f257u); DISPATCH_CALL(c, _ct); }
    /* 0040f257  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f25d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f25f  push 0xd28138 */
    PUSH32(0xd28138u);
    /* 0040f264  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f26a  push edx */
    PUSH32(c->edx);
    /* 0040f26b  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f271  push edx */
    PUSH32(c->edx);
    /* 0040f272  mov byte ptr [ebp - 4], 0xe4 */
    MR8(c->ebp+0xfffffffcu) = (0xe4u);
    /* 0040f276  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40f279u); DISPATCH_CALL(c, _ct); }
    /* 0040f279  push eax */
    PUSH32(c->eax);
    /* 0040f27a  lea eax, [ebp - 0x108] */
    c->eax = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f280  push eax */
    PUSH32(c->eax);
    /* 0040f281  call esi */
    { uint32_t _ct = c->esi; PUSH32(0x40f283u); DISPATCH_CALL(c, _ct); }
    /* 0040f283  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040f286  mov ecx, dword ptr [0x117656c] */
    c->ecx = (uint32_t)(MR32(0x117656cu));
    /* 0040f28c  push eax */
    PUSH32(c->eax);
    /* 0040f28d  mov byte ptr [ebp - 4], 0xe5 */
    MR8(c->ebp+0xfffffffcu) = (0xe5u);
    /* 0040f291  call dword ptr [0x12b9520] */
    { uint32_t _ct = MR32(0x12b9520u); PUSH32(0x40f297u); DISPATCH_CALL(c, _ct); }
    /* 0040f297  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f29d  mov byte ptr [ebp - 4], 0xe4 */
    MR8(c->ebp+0xfffffffcu) = (0xe4u);
    /* 0040f2a1  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f2a7u); DISPATCH_CALL(c, _ct); }
    /* 0040f2a7  mov byte ptr [ebp - 4], 0xe3 */
    MR8(c->ebp+0xfffffffcu) = (0xe3u);
    /* 0040f2ab  jmp 0x40f321 */
    goto L_0040f321;
L_0040f2ad:; /* --- block --- */
    /* 0040f2ad  push 0xd261aa */
    PUSH32(0xd261aau);
    /* 0040f2b2  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f2b8u); DISPATCH_CALL(c, _ct); }
    /* 0040f2b8  push 0xd28188 */
    PUSH32(0xd28188u);
    /* 0040f2bd  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f2c3  mov byte ptr [ebp - 4], 0xe6 */
    MR8(c->ebp+0xfffffffcu) = (0xe6u);
    /* 0040f2c7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f2cdu); DISPATCH_CALL(c, _ct); }
    /* 0040f2cd  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f2d3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f2d5  push 0xd28170 */
    PUSH32(0xd28170u);
    /* 0040f2da  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f2e0  push edx */
    PUSH32(c->edx);
    /* 0040f2e1  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f2e7  push edx */
    PUSH32(c->edx);
    /* 0040f2e8  mov byte ptr [ebp - 4], 0xe7 */
    MR8(c->ebp+0xfffffffcu) = (0xe7u);
    /* 0040f2ec  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x40f2efu); DISPATCH_CALL(c, _ct); }
    /* 0040f2ef  push eax */
    PUSH32(c->eax);
    /* 0040f2f0  lea eax, [ebp - 0x108] */
    c->eax = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f2f6  push eax */
    PUSH32(c->eax);
    /* 0040f2f7  call esi */
    { uint32_t _ct = c->esi; PUSH32(0x40f2f9u); DISPATCH_CALL(c, _ct); }
    /* 0040f2f9  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040f2fc  mov ecx, dword ptr [0x117656c] */
    c->ecx = (uint32_t)(MR32(0x117656cu));
    /* 0040f302  push eax */
    PUSH32(c->eax);
    /* 0040f303  mov byte ptr [ebp - 4], 0xe8 */
    MR8(c->ebp+0xfffffffcu) = (0xe8u);
    /* 0040f307  call dword ptr [0x12b9520] */
    { uint32_t _ct = MR32(0x12b9520u); PUSH32(0x40f30du); DISPATCH_CALL(c, _ct); }
    /* 0040f30d  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f313  mov byte ptr [ebp - 4], 0xe7 */
    MR8(c->ebp+0xfffffffcu) = (0xe7u);
    /* 0040f317  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f31du); DISPATCH_CALL(c, _ct); }
    /* 0040f31d  mov byte ptr [ebp - 4], 0xe6 */
    MR8(c->ebp+0xfffffffcu) = (0xe6u);
    /* 0040f321  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f327  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f32du); DISPATCH_CALL(c, _ct); }
    /* 0040f32d  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f333  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f337  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f33du); DISPATCH_CALL(c, _ct); }
    /* 0040f33d  push 0xd2829c */
    PUSH32(0xd2829cu);
    /* 0040f342  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f348  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f34eu); DISPATCH_CALL(c, _ct); }
    /* 0040f34e  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f354  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f356  lea edx, [ebp - 0xd] */
    c->edx = (uint32_t)((c->ebp+0xfffffff3u));
    /* 0040f359  push edx */
    PUSH32(c->edx);
    /* 0040f35a  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f360  push edx */
    PUSH32(c->edx);
    /* 0040f361  mov byte ptr [ebp - 4], 0xef */
    MR8(c->ebp+0xfffffffcu) = (0xefu);
    /* 0040f365  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f368u); DISPATCH_CALL(c, _ct); }
    /* 0040f368  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f36e  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f372  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f378u); DISPATCH_CALL(c, _ct); }
    /* 0040f378  push 0xd282a8 */
    PUSH32(0xd282a8u);
    /* 0040f37d  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f383  mov byte ptr [ebp - 0xe], 1 */
    MR8(c->ebp+0xfffffff2u) = (0x1u);
    /* 0040f387  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f38du); DISPATCH_CALL(c, _ct); }
    /* 0040f38d  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f393  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f395  lea edx, [ebp - 0xe] */
    c->edx = (uint32_t)((c->ebp+0xfffffff2u));
    /* 0040f398  push edx */
    PUSH32(c->edx);
    /* 0040f399  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f39f  push edx */
    PUSH32(c->edx);
    /* 0040f3a0  mov byte ptr [ebp - 4], 0xf0 */
    MR8(c->ebp+0xfffffffcu) = (0xf0u);
    /* 0040f3a4  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x40f3a7u); DISPATCH_CALL(c, _ct); }
    /* 0040f3a7  mov al, byte ptr [eax] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 0040f3a9  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f3af  mov byte ptr [ebp - 0xd], al */
    MR8(c->ebp+0xfffffff3u) = ((uint8_t)c->eax);
    /* 0040f3b2  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f3b6  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f3bcu); DISPATCH_CALL(c, _ct); }
    /* 0040f3bc  push 0xd282b4 */
    PUSH32(0xd282b4u);
    /* 0040f3c1  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f3c7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f3cdu); DISPATCH_CALL(c, _ct); }
    /* 0040f3cd  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f3d3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f3d5  lea edx, [ebp - 0xf] */
    c->edx = (uint32_t)((c->ebp+0xfffffff1u));
    /* 0040f3d8  push edx */
    PUSH32(c->edx);
    /* 0040f3d9  lea edx, [ebp - 0x15c] */
    c->edx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f3df  push edx */
    PUSH32(c->edx);
    /* 0040f3e0  mov byte ptr [ebp - 4], 0xf1 */
    MR8(c->ebp+0xfffffffcu) = (0xf1u);
    /* 0040f3e4  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f3e7u); DISPATCH_CALL(c, _ct); }
    /* 0040f3e7  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f3ed  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f3f1  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f3f7u); DISPATCH_CALL(c, _ct); }
    /* 0040f3f7  mov cl, byte ptr [ebp - 0xf] */
    c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)((MR8(c->ebp+0xfffffff1u))&0xffu);
    /* 0040f3fa  call 0x4665a2 */
    PUSH32(0x40f3ffu); sub_004665a2(c);
    /* 0040f3ff  call 0x46659c */
    PUSH32(0x40f404u); sub_0046659c(c);
    /* 0040f404  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040f406  je 0x40f43b */
    if(CC_E) goto L_0040f43b;
    goto L_0040f408;
L_0040f321:; /* --- block --- */
    /* 0040f321  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f327  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f32du); DISPATCH_CALL(c, _ct); }
    /* 0040f32d  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f333  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f337  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f33du); DISPATCH_CALL(c, _ct); }
    /* 0040f33d  push 0xd2829c */
    PUSH32(0xd2829cu);
    /* 0040f342  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f348  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f34eu); DISPATCH_CALL(c, _ct); }
    /* 0040f34e  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f354  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f356  lea edx, [ebp - 0xd] */
    c->edx = (uint32_t)((c->ebp+0xfffffff3u));
    /* 0040f359  push edx */
    PUSH32(c->edx);
    /* 0040f35a  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f360  push edx */
    PUSH32(c->edx);
    /* 0040f361  mov byte ptr [ebp - 4], 0xef */
    MR8(c->ebp+0xfffffffcu) = (0xefu);
    /* 0040f365  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f368u); DISPATCH_CALL(c, _ct); }
    /* 0040f368  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f36e  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f372  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f378u); DISPATCH_CALL(c, _ct); }
    /* 0040f378  push 0xd282a8 */
    PUSH32(0xd282a8u);
    /* 0040f37d  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f383  mov byte ptr [ebp - 0xe], 1 */
    MR8(c->ebp+0xfffffff2u) = (0x1u);
    /* 0040f387  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f38du); DISPATCH_CALL(c, _ct); }
    /* 0040f38d  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f393  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f395  lea edx, [ebp - 0xe] */
    c->edx = (uint32_t)((c->ebp+0xfffffff2u));
    /* 0040f398  push edx */
    PUSH32(c->edx);
    /* 0040f399  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f39f  push edx */
    PUSH32(c->edx);
    /* 0040f3a0  mov byte ptr [ebp - 4], 0xf0 */
    MR8(c->ebp+0xfffffffcu) = (0xf0u);
    /* 0040f3a4  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x40f3a7u); DISPATCH_CALL(c, _ct); }
    /* 0040f3a7  mov al, byte ptr [eax] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 0040f3a9  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f3af  mov byte ptr [ebp - 0xd], al */
    MR8(c->ebp+0xfffffff3u) = ((uint8_t)c->eax);
    /* 0040f3b2  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f3b6  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f3bcu); DISPATCH_CALL(c, _ct); }
    /* 0040f3bc  push 0xd282b4 */
    PUSH32(0xd282b4u);
    /* 0040f3c1  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f3c7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f3cdu); DISPATCH_CALL(c, _ct); }
    /* 0040f3cd  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f3d3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f3d5  lea edx, [ebp - 0xf] */
    c->edx = (uint32_t)((c->ebp+0xfffffff1u));
    /* 0040f3d8  push edx */
    PUSH32(c->edx);
    /* 0040f3d9  lea edx, [ebp - 0x15c] */
    c->edx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f3df  push edx */
    PUSH32(c->edx);
    /* 0040f3e0  mov byte ptr [ebp - 4], 0xf1 */
    MR8(c->ebp+0xfffffffcu) = (0xf1u);
    /* 0040f3e4  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f3e7u); DISPATCH_CALL(c, _ct); }
    /* 0040f3e7  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f3ed  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f3f1  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f3f7u); DISPATCH_CALL(c, _ct); }
    /* 0040f3f7  mov cl, byte ptr [ebp - 0xf] */
    c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)((MR8(c->ebp+0xfffffff1u))&0xffu);
    /* 0040f3fa  call 0x4665a2 */
    PUSH32(0x40f3ffu); sub_004665a2(c);
    /* 0040f3ff  call 0x46659c */
    PUSH32(0x40f404u); sub_0046659c(c);
    /* 0040f404  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040f406  je 0x40f43b */
    if(CC_E) goto L_0040f43b;
    goto L_0040f408;
L_0040f33d:; /* --- block --- */
    /* 0040f33d  push 0xd2829c */
    PUSH32(0xd2829cu);
    /* 0040f342  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f348  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f34eu); DISPATCH_CALL(c, _ct); }
    /* 0040f34e  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f354  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f356  lea edx, [ebp - 0xd] */
    c->edx = (uint32_t)((c->ebp+0xfffffff3u));
    /* 0040f359  push edx */
    PUSH32(c->edx);
    /* 0040f35a  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f360  push edx */
    PUSH32(c->edx);
    /* 0040f361  mov byte ptr [ebp - 4], 0xef */
    MR8(c->ebp+0xfffffffcu) = (0xefu);
    /* 0040f365  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f368u); DISPATCH_CALL(c, _ct); }
    /* 0040f368  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f36e  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f372  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f378u); DISPATCH_CALL(c, _ct); }
    /* 0040f378  push 0xd282a8 */
    PUSH32(0xd282a8u);
    /* 0040f37d  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f383  mov byte ptr [ebp - 0xe], 1 */
    MR8(c->ebp+0xfffffff2u) = (0x1u);
    /* 0040f387  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f38du); DISPATCH_CALL(c, _ct); }
    /* 0040f38d  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f393  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f395  lea edx, [ebp - 0xe] */
    c->edx = (uint32_t)((c->ebp+0xfffffff2u));
    /* 0040f398  push edx */
    PUSH32(c->edx);
    /* 0040f399  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f39f  push edx */
    PUSH32(c->edx);
    /* 0040f3a0  mov byte ptr [ebp - 4], 0xf0 */
    MR8(c->ebp+0xfffffffcu) = (0xf0u);
    /* 0040f3a4  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x40f3a7u); DISPATCH_CALL(c, _ct); }
    /* 0040f3a7  mov al, byte ptr [eax] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->eax))&0xffu);
    /* 0040f3a9  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f3af  mov byte ptr [ebp - 0xd], al */
    MR8(c->ebp+0xfffffff3u) = ((uint8_t)c->eax);
    /* 0040f3b2  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f3b6  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f3bcu); DISPATCH_CALL(c, _ct); }
    /* 0040f3bc  push 0xd282b4 */
    PUSH32(0xd282b4u);
    /* 0040f3c1  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f3c7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f3cdu); DISPATCH_CALL(c, _ct); }
    /* 0040f3cd  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f3d3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f3d5  lea edx, [ebp - 0xf] */
    c->edx = (uint32_t)((c->ebp+0xfffffff1u));
    /* 0040f3d8  push edx */
    PUSH32(c->edx);
    /* 0040f3d9  lea edx, [ebp - 0x15c] */
    c->edx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f3df  push edx */
    PUSH32(c->edx);
    /* 0040f3e0  mov byte ptr [ebp - 4], 0xf1 */
    MR8(c->ebp+0xfffffffcu) = (0xf1u);
    /* 0040f3e4  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f3e7u); DISPATCH_CALL(c, _ct); }
    /* 0040f3e7  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f3ed  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f3f1  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f3f7u); DISPATCH_CALL(c, _ct); }
    /* 0040f3f7  mov cl, byte ptr [ebp - 0xf] */
    c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)((MR8(c->ebp+0xfffffff1u))&0xffu);
    /* 0040f3fa  call 0x4665a2 */
    PUSH32(0x40f3ffu); sub_004665a2(c);
    /* 0040f3ff  call 0x46659c */
    PUSH32(0x40f404u); sub_0046659c(c);
    /* 0040f404  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0040f406  je 0x40f43b */
    if(CC_E) goto L_0040f43b;
    goto L_0040f408;
L_0040f408:; /* --- block --- */
    /* 0040f408  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040f40b  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040f40d  mov dword ptr [ebp - 0x78], esp */
    MR32(c->ebp+0xffffff88u) = (c->esp);
    /* 0040f410  push 0xd282c0 */
    PUSH32(0xd282c0u);
    /* 0040f415  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f41bu); DISPATCH_CALL(c, _ct); }
    /* 0040f41b  sub esp, 0x1c */
    { uint32_t _a=c->esp,_b=0x1cu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 0040f41e  mov ecx, esp */
    c->ecx = (uint32_t)(c->esp);
    /* 0040f420  mov dword ptr [ebp - 0x70], esp */
    MR32(c->ebp+0xffffff90u) = (c->esp);
    /* 0040f423  push 0xd282c4 */
    PUSH32(0xd282c4u);
    /* 0040f428  mov byte ptr [ebp - 4], 0xf2 */
    MR8(c->ebp+0xfffffffcu) = (0xf2u);
    /* 0040f42c  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f432u); DISPATCH_CALL(c, _ct); }
    /* 0040f432  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f436  call 0x44de9b */
    PUSH32(0x40f43bu); sub_0044de9b(c);
    /* 0040f43b  mov eax, dword ptr [ebp - 0xe8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffff18u));
    /* 0040f441  push 0xd282d0 */
    PUSH32(0xd282d0u);
    /* 0040f446  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f44c  mov dword ptr [ebp - 0x68], eax */
    MR32(c->ebp+0xffffff98u) = (c->eax);
    /* 0040f44f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f455u); DISPATCH_CALL(c, _ct); }
    /* 0040f455  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f45b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f45d  lea edx, [ebp - 0x68] */
    c->edx = (uint32_t)((c->ebp+0xffffff98u));
    /* 0040f460  push edx */
    PUSH32(c->edx);
    /* 0040f461  lea edx, [ebp - 0x15c] */
    c->edx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f467  push edx */
    PUSH32(c->edx);
    /* 0040f468  mov byte ptr [ebp - 4], 0xf3 */
    MR8(c->ebp+0xfffffffcu) = (0xf3u);
    /* 0040f46c  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40f46fu); DISPATCH_CALL(c, _ct); }
    /* 0040f46f  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f475  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f479  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f47fu); DISPATCH_CALL(c, _ct); }
    /* 0040f47f  mov eax, dword ptr [ebp - 0xec] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffff14u));
    /* 0040f485  push 0xd282e0 */
    PUSH32(0xd282e0u);
    /* 0040f48a  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f490  mov dword ptr [ebp - 0x68], eax */
    MR32(c->ebp+0xffffff98u) = (c->eax);
    /* 0040f493  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f499u); DISPATCH_CALL(c, _ct); }
    /* 0040f499  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f49f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f4a1  lea edx, [ebp - 0x68] */
    c->edx = (uint32_t)((c->ebp+0xffffff98u));
    /* 0040f4a4  push edx */
    PUSH32(c->edx);
    /* 0040f4a5  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f4ab  push edx */
    PUSH32(c->edx);
    /* 0040f4ac  mov byte ptr [ebp - 4], 0xf4 */
    MR8(c->ebp+0xfffffffcu) = (0xf4u);
    /* 0040f4b0  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40f4b3u); DISPATCH_CALL(c, _ct); }
    /* 0040f4b3  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f4b9  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f4bd  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f4c3u); DISPATCH_CALL(c, _ct); }
    /* 0040f4c3  mov eax, dword ptr [ebp - 0xc4] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffff3cu));
    /* 0040f4c9  push 0xd282f0 */
    PUSH32(0xd282f0u);
    /* 0040f4ce  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f4d4  mov dword ptr [ebp - 0x68], eax */
    MR32(c->ebp+0xffffff98u) = (c->eax);
    /* 0040f4d7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f4ddu); DISPATCH_CALL(c, _ct); }
    /* 0040f4dd  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f4e3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f4e5  lea edx, [ebp - 0x68] */
    c->edx = (uint32_t)((c->ebp+0xffffff98u));
    /* 0040f4e8  push edx */
    PUSH32(c->edx);
    /* 0040f4e9  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f4ef  push edx */
    PUSH32(c->edx);
    /* 0040f4f0  mov byte ptr [ebp - 4], 0xf5 */
    MR8(c->ebp+0xfffffffcu) = (0xf5u);
    /* 0040f4f4  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40f4f7u); DISPATCH_CALL(c, _ct); }
    /* 0040f4f7  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f4fd  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f501  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f507u); DISPATCH_CALL(c, _ct); }
    /* 0040f507  push 0xd28304 */
    PUSH32(0xd28304u);
    /* 0040f50c  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f512  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f518u); DISPATCH_CALL(c, _ct); }
    /* 0040f518  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f51e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f520  lea edx, [ebp - 0x10] */
    c->edx = (uint32_t)((c->ebp+0xfffffff0u));
    /* 0040f523  push edx */
    PUSH32(c->edx);
    /* 0040f524  lea edx, [ebp - 0x108] */
    c->edx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f52a  push edx */
    PUSH32(c->edx);
    /* 0040f52b  mov byte ptr [ebp - 4], 0xf6 */
    MR8(c->ebp+0xfffffffcu) = (0xf6u);
    /* 0040f52f  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f532u); DISPATCH_CALL(c, _ct); }
    /* 0040f532  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f538  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f53c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f542u); DISPATCH_CALL(c, _ct); }
    /* 0040f542  cmp byte ptr [ebp - 0xd], 0 */
    { uint32_t _a=MR8(c->ebp+0xfffffff3u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0040f546  jne 0x40f57e */
    if(CC_NE) goto L_0040f57e;
    goto L_0040f548;
L_0040f43b:; /* --- block --- */
    /* 0040f43b  mov eax, dword ptr [ebp - 0xe8] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffff18u));
    /* 0040f441  push 0xd282d0 */
    PUSH32(0xd282d0u);
    /* 0040f446  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f44c  mov dword ptr [ebp - 0x68], eax */
    MR32(c->ebp+0xffffff98u) = (c->eax);
    /* 0040f44f  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f455u); DISPATCH_CALL(c, _ct); }
    /* 0040f455  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f45b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f45d  lea edx, [ebp - 0x68] */
    c->edx = (uint32_t)((c->ebp+0xffffff98u));
    /* 0040f460  push edx */
    PUSH32(c->edx);
    /* 0040f461  lea edx, [ebp - 0x15c] */
    c->edx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f467  push edx */
    PUSH32(c->edx);
    /* 0040f468  mov byte ptr [ebp - 4], 0xf3 */
    MR8(c->ebp+0xfffffffcu) = (0xf3u);
    /* 0040f46c  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40f46fu); DISPATCH_CALL(c, _ct); }
    /* 0040f46f  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f475  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f479  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f47fu); DISPATCH_CALL(c, _ct); }
    /* 0040f47f  mov eax, dword ptr [ebp - 0xec] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffff14u));
    /* 0040f485  push 0xd282e0 */
    PUSH32(0xd282e0u);
    /* 0040f48a  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f490  mov dword ptr [ebp - 0x68], eax */
    MR32(c->ebp+0xffffff98u) = (c->eax);
    /* 0040f493  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f499u); DISPATCH_CALL(c, _ct); }
    /* 0040f499  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f49f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f4a1  lea edx, [ebp - 0x68] */
    c->edx = (uint32_t)((c->ebp+0xffffff98u));
    /* 0040f4a4  push edx */
    PUSH32(c->edx);
    /* 0040f4a5  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f4ab  push edx */
    PUSH32(c->edx);
    /* 0040f4ac  mov byte ptr [ebp - 4], 0xf4 */
    MR8(c->ebp+0xfffffffcu) = (0xf4u);
    /* 0040f4b0  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40f4b3u); DISPATCH_CALL(c, _ct); }
    /* 0040f4b3  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f4b9  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f4bd  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f4c3u); DISPATCH_CALL(c, _ct); }
    /* 0040f4c3  mov eax, dword ptr [ebp - 0xc4] */
    c->eax = (uint32_t)(MR32(c->ebp+0xffffff3cu));
    /* 0040f4c9  push 0xd282f0 */
    PUSH32(0xd282f0u);
    /* 0040f4ce  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f4d4  mov dword ptr [ebp - 0x68], eax */
    MR32(c->ebp+0xffffff98u) = (c->eax);
    /* 0040f4d7  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f4ddu); DISPATCH_CALL(c, _ct); }
    /* 0040f4dd  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f4e3  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f4e5  lea edx, [ebp - 0x68] */
    c->edx = (uint32_t)((c->ebp+0xffffff98u));
    /* 0040f4e8  push edx */
    PUSH32(c->edx);
    /* 0040f4e9  lea edx, [ebp - 0xe0] */
    c->edx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f4ef  push edx */
    PUSH32(c->edx);
    /* 0040f4f0  mov byte ptr [ebp - 4], 0xf5 */
    MR8(c->ebp+0xfffffffcu) = (0xf5u);
    /* 0040f4f4  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x40f4f7u); DISPATCH_CALL(c, _ct); }
    /* 0040f4f7  lea ecx, [ebp - 0xe0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff20u));
    /* 0040f4fd  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f501  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f507u); DISPATCH_CALL(c, _ct); }
    /* 0040f507  push 0xd28304 */
    PUSH32(0xd28304u);
    /* 0040f50c  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f512  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f518u); DISPATCH_CALL(c, _ct); }
    /* 0040f518  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f51e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f520  lea edx, [ebp - 0x10] */
    c->edx = (uint32_t)((c->ebp+0xfffffff0u));
    /* 0040f523  push edx */
    PUSH32(c->edx);
    /* 0040f524  lea edx, [ebp - 0x108] */
    c->edx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f52a  push edx */
    PUSH32(c->edx);
    /* 0040f52b  mov byte ptr [ebp - 4], 0xf6 */
    MR8(c->ebp+0xfffffffcu) = (0xf6u);
    /* 0040f52f  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f532u); DISPATCH_CALL(c, _ct); }
    /* 0040f532  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f538  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f53c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f542u); DISPATCH_CALL(c, _ct); }
    /* 0040f542  cmp byte ptr [ebp - 0xd], 0 */
    { uint32_t _a=MR8(c->ebp+0xfffffff3u),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0040f546  jne 0x40f57e */
    if(CC_NE) goto L_0040f57e;
    goto L_0040f548;
L_0040f548:; /* --- block --- */
    /* 0040f548  push 0xd2831c */
    PUSH32(0xd2831cu);
    /* 0040f54d  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f553  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f559u); DISPATCH_CALL(c, _ct); }
    /* 0040f559  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f55f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f561  lea edx, [ebp + 0x1c] */
    c->edx = (uint32_t)((c->ebp+0x1cu));
    /* 0040f564  push edx */
    PUSH32(c->edx);
    /* 0040f565  lea edx, [ebp - 0x108] */
    c->edx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f56b  push edx */
    PUSH32(c->edx);
    /* 0040f56c  mov byte ptr [ebp - 4], 0xf7 */
    MR8(c->ebp+0xfffffffcu) = (0xf7u);
    /* 0040f570  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40f573u); DISPATCH_CALL(c, _ct); }
    /* 0040f573  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f579  jmp 0x40f612 */
    goto L_0040f612;
L_0040f57e:; /* --- block --- */
    /* 0040f57e  push 0xd261b3 */
    PUSH32(0xd261b3u);
    /* 0040f583  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f589  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f58fu); DISPATCH_CALL(c, _ct); }
    /* 0040f58f  push 0xd2832c */
    PUSH32(0xd2832cu);
    /* 0040f594  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f59a  mov byte ptr [ebp - 4], 0xf8 */
    MR8(c->ebp+0xfffffffcu) = (0xf8u);
    /* 0040f59e  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f5a4u); DISPATCH_CALL(c, _ct); }
    /* 0040f5a4  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f5aa  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f5ac  lea edx, [ebp - 0x15c] */
    c->edx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f5b2  push edx */
    PUSH32(c->edx);
    /* 0040f5b3  lea edx, [ebp - 0x108] */
    c->edx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f5b9  push edx */
    PUSH32(c->edx);
    /* 0040f5ba  mov byte ptr [ebp - 4], 0xf9 */
    MR8(c->ebp+0xfffffffcu) = (0xf9u);
    /* 0040f5be  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40f5c1u); DISPATCH_CALL(c, _ct); }
    /* 0040f5c1  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f5c7  mov byte ptr [ebp - 4], 0xf8 */
    MR8(c->ebp+0xfffffffcu) = (0xf8u);
    /* 0040f5cb  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f5d1u); DISPATCH_CALL(c, _ct); }
    /* 0040f5d1  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f5d7  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f5db  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f5e1u); DISPATCH_CALL(c, _ct); }
    /* 0040f5e1  push 0xd2833c */
    PUSH32(0xd2833cu);
    /* 0040f5e6  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f5ec  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f5f2u); DISPATCH_CALL(c, _ct); }
    /* 0040f5f2  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f5f8  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f5fa  lea edx, [ebp] */
    c->edx = (uint32_t)((c->ebp));
    /* 0040f5fd  push edx */
    PUSH32(c->edx);
    /* 0040f5fe  lea edx, [ebp - 0xc0] */
    c->edx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f604  push edx */
    PUSH32(c->edx);
    /* 0040f605  mov byte ptr [ebp - 4], 0xfa */
    MR8(c->ebp+0xfffffffcu) = (0xfau);
    /* 0040f609  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40f60cu); DISPATCH_CALL(c, _ct); }
    /* 0040f60c  lea ecx, [ebp - 0xc0] */
    c->ecx = (uint32_t)((c->ebp+0xffffff40u));
    /* 0040f612  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f616  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f61cu); DISPATCH_CALL(c, _ct); }
    /* 0040f61c  push 0xd28348 */
    PUSH32(0xd28348u);
    /* 0040f621  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f627  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f62du); DISPATCH_CALL(c, _ct); }
    /* 0040f62d  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f633  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f635  lea edx, [ebp + 0x38] */
    c->edx = (uint32_t)((c->ebp+0x38u));
    /* 0040f638  push edx */
    PUSH32(c->edx);
    /* 0040f639  lea edx, [ebp - 0x108] */
    c->edx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f63f  push edx */
    PUSH32(c->edx);
    /* 0040f640  mov byte ptr [ebp - 4], 0xfb */
    MR8(c->ebp+0xfffffffcu) = (0xfbu);
    /* 0040f644  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40f647u); DISPATCH_CALL(c, _ct); }
    /* 0040f647  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f64d  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f651  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f657u); DISPATCH_CALL(c, _ct); }
    /* 0040f657  push 0xd28350 */
    PUSH32(0xd28350u);
    /* 0040f65c  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f662  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f668u); DISPATCH_CALL(c, _ct); }
    /* 0040f668  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f66e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f670  lea edx, [ebp - 0x11] */
    c->edx = (uint32_t)((c->ebp+0xffffffefu));
    /* 0040f673  push edx */
    PUSH32(c->edx);
    /* 0040f674  lea edx, [ebp - 0x15c] */
    c->edx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f67a  push edx */
    PUSH32(c->edx);
    /* 0040f67b  mov byte ptr [ebp - 4], 0xfc */
    MR8(c->ebp+0xfffffffcu) = (0xfcu);
    /* 0040f67f  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f682u); DISPATCH_CALL(c, _ct); }
    /* 0040f682  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f688  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f68c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f692u); DISPATCH_CALL(c, _ct); }
    /* 0040f692  mov bl, 1 */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((0x1u)&0xffu);
    /* 0040f694  jmp 0x40ef44 */
    goto L_0040ef44;
L_0040f612:; /* --- block --- */
    /* 0040f612  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f616  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f61cu); DISPATCH_CALL(c, _ct); }
    /* 0040f61c  push 0xd28348 */
    PUSH32(0xd28348u);
    /* 0040f621  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f627  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f62du); DISPATCH_CALL(c, _ct); }
    /* 0040f62d  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f633  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f635  lea edx, [ebp + 0x38] */
    c->edx = (uint32_t)((c->ebp+0x38u));
    /* 0040f638  push edx */
    PUSH32(c->edx);
    /* 0040f639  lea edx, [ebp - 0x108] */
    c->edx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f63f  push edx */
    PUSH32(c->edx);
    /* 0040f640  mov byte ptr [ebp - 4], 0xfb */
    MR8(c->ebp+0xfffffffcu) = (0xfbu);
    /* 0040f644  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x40f647u); DISPATCH_CALL(c, _ct); }
    /* 0040f647  lea ecx, [ebp - 0x108] */
    c->ecx = (uint32_t)((c->ebp+0xfffffef8u));
    /* 0040f64d  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f651  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f657u); DISPATCH_CALL(c, _ct); }
    /* 0040f657  push 0xd28350 */
    PUSH32(0xd28350u);
    /* 0040f65c  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f662  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x40f668u); DISPATCH_CALL(c, _ct); }
    /* 0040f668  mov ecx, dword ptr [0x11df15c] */
    c->ecx = (uint32_t)(MR32(0x11df15cu));
    /* 0040f66e  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0040f670  lea edx, [ebp - 0x11] */
    c->edx = (uint32_t)((c->ebp+0xffffffefu));
    /* 0040f673  push edx */
    PUSH32(c->edx);
    /* 0040f674  lea edx, [ebp - 0x15c] */
    c->edx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f67a  push edx */
    PUSH32(c->edx);
    /* 0040f67b  mov byte ptr [ebp - 4], 0xfc */
    MR8(c->ebp+0xfffffffcu) = (0xfcu);
    /* 0040f67f  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x40f682u); DISPATCH_CALL(c, _ct); }
    /* 0040f682  lea ecx, [ebp - 0x15c] */
    c->ecx = (uint32_t)((c->ebp+0xfffffea4u));
    /* 0040f688  mov byte ptr [ebp - 4], 3 */
    MR8(c->ebp+0xfffffffcu) = (0x3u);
    /* 0040f68c  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x40f692u); DISPATCH_CALL(c, _ct); }
    /* 0040f692  mov bl, 1 */
    c->ebx = (c->ebx & 0xffffff00u) | (uint32_t)((0x1u)&0xffu);
    /* 0040f694  jmp 0x40ef44 */
    goto L_0040ef44;
}
