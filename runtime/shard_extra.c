#include "cpu.h"
#include "decls.h"
#include <math.h>
/* ===== sub_008ae41e  (109 insns, 15 blocks) ===== */
void sub_008ae41e(CPU *restrict c) {
    goto L_008ae41e;
L_008ae41e:; /* --- block --- */
    /* 008ae41e  mov eax, 0x5a4d */
    c->eax = (uint32_t)(0x5a4du);
    /* 008ae423  cmp word ptr [0x400000], ax */
    { uint32_t _a=MR16(0x400000u),_b=(uint16_t)c->eax,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,16,0x0cu); }
    /* 008ae42a  je 0x8ae430 */
    if(CC_E) goto L_008ae430;
    goto L_008ae42c;
L_008ae42c:; /* --- block --- */
    /* 008ae42c  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008ae42e  jmp 0x8ae47d */
    goto L_008ae47d;
L_008ae430:; /* --- block --- */
    /* 008ae430  mov eax, dword ptr [0x40003c] */
    c->eax = (uint32_t)(MR32(0x40003cu));
    /* 008ae435  lea eax, [eax + 0x400000] */
    c->eax = (uint32_t)((c->eax+0x400000u));
    /* 008ae43b  cmp dword ptr [eax], 0x4550 */
    { uint32_t _a=MR32(c->eax),_b=0x4550u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 008ae441  jne 0x8ae42c */
    if(CC_NE) goto L_008ae42c;
    goto L_008ae443;
L_008ae443:; /* --- block --- */
    /* 008ae443  movzx ecx, word ptr [eax + 0x18] */
    c->ecx = (uint32_t)((uint32_t)(MR16(c->eax+0x18u)));
    /* 008ae447  cmp ecx, 0x10b */
    { uint32_t _a=c->ecx,_b=0x10bu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 008ae44d  je 0x8ae46a */
    if(CC_E) goto L_008ae46a;
    goto L_008ae44f;
L_008ae44f:; /* --- block --- */
    /* 008ae44f  cmp ecx, 0x20b */
    { uint32_t _a=c->ecx,_b=0x20bu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0cu); }
    /* 008ae455  jne 0x8ae42c */
    if(CC_NE) goto L_008ae42c;
    goto L_008ae457;
L_008ae457:; /* --- block --- */
    /* 008ae457  cmp dword ptr [eax + 0x84], 0xe */
    { uint32_t _a=MR32(c->eax+0x84u),_b=0xeu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0du); }
    /* 008ae45e  jbe 0x8ae42c */
    if(CC_BE) goto L_008ae42c;
    goto L_008ae460;
L_008ae460:; /* --- block --- */
    /* 008ae460  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 008ae462  cmp dword ptr [eax + 0xf8], ecx */
    { uint32_t _a=MR32(c->eax+0xf8u),_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008ae468  jmp 0x8ae478 */
    goto L_008ae478;
L_008ae46a:; /* --- block --- */
    /* 008ae46a  cmp dword ptr [eax + 0x74], 0xe */
    { uint32_t _a=MR32(c->eax+0x74u),_b=0xeu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x0du); }
    /* 008ae46e  jbe 0x8ae42c */
    if(CC_BE) goto L_008ae42c;
    goto L_008ae470;
L_008ae470:; /* --- block --- */
    /* 008ae470  xor ecx, ecx */
    { uint32_t _r=(c->ecx) ^ (c->ecx); FLAGS_LOG_M(_r,32,0x00u); c->ecx = (uint32_t)(_r); }
    /* 008ae472  cmp dword ptr [eax + 0xe8], ecx */
    { uint32_t _a=MR32(c->eax+0xe8u),_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008ae478  setne cl */
    c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 008ae47b  mov eax, ecx */
    c->eax = (uint32_t)(c->ecx);
    /* 008ae47d  push 2 */
    PUSH32(0x2u);
    /* 008ae47f  mov dword ptr [0x11fc4d0], eax */
    MR32(0x11fc4d0u) = (c->eax);
    /* 008ae484  call dword ptr [0x12b977c] */
    { uint32_t _ct = MR32(0x12b977cu); PUSH32(0x8ae48au); DISPATCH_CALL(c, _ct); }
    /* 008ae48a  push -1 */
    PUSH32(0xffffffffu);
    /* 008ae48c  call dword ptr [0x12b97c8] */
    { uint32_t _ct = MR32(0x12b97c8u); PUSH32(0x8ae492u); DISPATCH_CALL(c, _ct); }
    /* 008ae492  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008ae493  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008ae494  mov dword ptr [0x12b797c], eax */
    MR32(0x12b797cu) = (c->eax);
    /* 008ae499  mov dword ptr [0x12b798c], eax */
    MR32(0x12b798cu) = (c->eax);
    /* 008ae49e  call dword ptr [0x12b9784] */
    { uint32_t _ct = MR32(0x12b9784u); PUSH32(0x8ae4a4u); DISPATCH_CALL(c, _ct); }
    /* 008ae4a4  mov ecx, dword ptr [0x11fc81c] */
    c->ecx = (uint32_t)(MR32(0x11fc81cu));
    /* 008ae4aa  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 008ae4ac  call dword ptr [0x12b9788] */
    { uint32_t _ct = MR32(0x12b9788u); PUSH32(0x8ae4b2u); DISPATCH_CALL(c, _ct); }
    /* 008ae4b2  mov ecx, dword ptr [0x11fc818] */
    c->ecx = (uint32_t)(MR32(0x11fc818u));
    /* 008ae4b8  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 008ae4ba  mov eax, dword ptr [0x12b978c] */
    c->eax = (uint32_t)(MR32(0x12b978cu));
    /* 008ae4bf  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 008ae4c1  mov dword ptr [0x12b7958], eax */
    MR32(0x12b7958u) = (c->eax);
    /* 008ae4c6  call 0x8aedfc */
    PUSH32(0x8ae4cbu); sub_008aedfc(c);
    /* 008ae4cb  call 0x8af019 */
    PUSH32(0x8ae4d0u); sub_008af019(c);
    /* 008ae4d0  cmp dword ptr [0x1135bfc], 0 */
    { uint32_t _a=MR32(0x1135bfcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008ae4d7  jne 0x8ae4e5 */
    if(CC_NE) goto L_008ae4e5;
    goto L_008ae4d9;
L_008ae478:; /* --- block --- */
    /* 008ae478  setne cl */
    c->ecx = (c->ecx & 0xffffff00u) | (uint32_t)(((CC_NE) ? 1u : 0u)&0xffu);
    /* 008ae47b  mov eax, ecx */
    c->eax = (uint32_t)(c->ecx);
    /* 008ae47d  push 2 */
    PUSH32(0x2u);
    /* 008ae47f  mov dword ptr [0x11fc4d0], eax */
    MR32(0x11fc4d0u) = (c->eax);
    /* 008ae484  call dword ptr [0x12b977c] */
    { uint32_t _ct = MR32(0x12b977cu); PUSH32(0x8ae48au); DISPATCH_CALL(c, _ct); }
    /* 008ae48a  push -1 */
    PUSH32(0xffffffffu);
    /* 008ae48c  call dword ptr [0x12b97c8] */
    { uint32_t _ct = MR32(0x12b97c8u); PUSH32(0x8ae492u); DISPATCH_CALL(c, _ct); }
    /* 008ae492  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008ae493  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008ae494  mov dword ptr [0x12b797c], eax */
    MR32(0x12b797cu) = (c->eax);
    /* 008ae499  mov dword ptr [0x12b798c], eax */
    MR32(0x12b798cu) = (c->eax);
    /* 008ae49e  call dword ptr [0x12b9784] */
    { uint32_t _ct = MR32(0x12b9784u); PUSH32(0x8ae4a4u); DISPATCH_CALL(c, _ct); }
    /* 008ae4a4  mov ecx, dword ptr [0x11fc81c] */
    c->ecx = (uint32_t)(MR32(0x11fc81cu));
    /* 008ae4aa  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 008ae4ac  call dword ptr [0x12b9788] */
    { uint32_t _ct = MR32(0x12b9788u); PUSH32(0x8ae4b2u); DISPATCH_CALL(c, _ct); }
    /* 008ae4b2  mov ecx, dword ptr [0x11fc818] */
    c->ecx = (uint32_t)(MR32(0x11fc818u));
    /* 008ae4b8  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 008ae4ba  mov eax, dword ptr [0x12b978c] */
    c->eax = (uint32_t)(MR32(0x12b978cu));
    /* 008ae4bf  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 008ae4c1  mov dword ptr [0x12b7958], eax */
    MR32(0x12b7958u) = (c->eax);
    /* 008ae4c6  call 0x8aedfc */
    PUSH32(0x8ae4cbu); sub_008aedfc(c);
    /* 008ae4cb  call 0x8af019 */
    PUSH32(0x8ae4d0u); sub_008af019(c);
    /* 008ae4d0  cmp dword ptr [0x1135bfc], 0 */
    { uint32_t _a=MR32(0x1135bfcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008ae4d7  jne 0x8ae4e5 */
    if(CC_NE) goto L_008ae4e5;
    goto L_008ae4d9;
L_008ae47d:; /* --- block --- */
    /* 008ae47d  push 2 */
    PUSH32(0x2u);
    /* 008ae47f  mov dword ptr [0x11fc4d0], eax */
    MR32(0x11fc4d0u) = (c->eax);
    /* 008ae484  call dword ptr [0x12b977c] */
    { uint32_t _ct = MR32(0x12b977cu); PUSH32(0x8ae48au); DISPATCH_CALL(c, _ct); }
    /* 008ae48a  push -1 */
    PUSH32(0xffffffffu);
    /* 008ae48c  call dword ptr [0x12b97c8] */
    { uint32_t _ct = MR32(0x12b97c8u); PUSH32(0x8ae492u); DISPATCH_CALL(c, _ct); }
    /* 008ae492  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008ae493  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008ae494  mov dword ptr [0x12b797c], eax */
    MR32(0x12b797cu) = (c->eax);
    /* 008ae499  mov dword ptr [0x12b798c], eax */
    MR32(0x12b798cu) = (c->eax);
    /* 008ae49e  call dword ptr [0x12b9784] */
    { uint32_t _ct = MR32(0x12b9784u); PUSH32(0x8ae4a4u); DISPATCH_CALL(c, _ct); }
    /* 008ae4a4  mov ecx, dword ptr [0x11fc81c] */
    c->ecx = (uint32_t)(MR32(0x11fc81cu));
    /* 008ae4aa  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 008ae4ac  call dword ptr [0x12b9788] */
    { uint32_t _ct = MR32(0x12b9788u); PUSH32(0x8ae4b2u); DISPATCH_CALL(c, _ct); }
    /* 008ae4b2  mov ecx, dword ptr [0x11fc818] */
    c->ecx = (uint32_t)(MR32(0x11fc818u));
    /* 008ae4b8  mov dword ptr [eax], ecx */
    MR32(c->eax) = (c->ecx);
    /* 008ae4ba  mov eax, dword ptr [0x12b978c] */
    c->eax = (uint32_t)(MR32(0x12b978cu));
    /* 008ae4bf  mov eax, dword ptr [eax] */
    c->eax = (uint32_t)(MR32(c->eax));
    /* 008ae4c1  mov dword ptr [0x12b7958], eax */
    MR32(0x12b7958u) = (c->eax);
    /* 008ae4c6  call 0x8aedfc */
    PUSH32(0x8ae4cbu); sub_008aedfc(c);
    /* 008ae4cb  call 0x8af019 */
    PUSH32(0x8ae4d0u); sub_008af019(c);
    /* 008ae4d0  cmp dword ptr [0x1135bfc], 0 */
    { uint32_t _a=MR32(0x1135bfcu),_b=0x0u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008ae4d7  jne 0x8ae4e5 */
    if(CC_NE) goto L_008ae4e5;
    goto L_008ae4d9;
L_008ae4d9:; /* --- block --- */
    /* 008ae4d9  push 0x8af016 */
    PUSH32(0x8af016u);
    /* 008ae4de  call dword ptr [0x12b9790] */
    { uint32_t _ct = MR32(0x12b9790u); PUSH32(0x8ae4e4u); DISPATCH_CALL(c, _ct); }
    /* 008ae4e4  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008ae4e5  call 0x8aefe4 */
    PUSH32(0x8ae4eau); sub_008aefe4(c);
    /* 008ae4ea  cmp dword ptr [0x1135bf8], -1 */
    { uint32_t _a=MR32(0x1135bf8u),_b=0xffffffffu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008ae4f1  jne 0x8ae4fc */
    if(CC_NE) goto L_008ae4fc;
    goto L_008ae4f3;
L_008ae4e5:; /* --- block --- */
    /* 008ae4e5  call 0x8aefe4 */
    PUSH32(0x8ae4eau); sub_008aefe4(c);
    /* 008ae4ea  cmp dword ptr [0x1135bf8], -1 */
    { uint32_t _a=MR32(0x1135bf8u),_b=0xffffffffu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008ae4f1  jne 0x8ae4fc */
    if(CC_NE) goto L_008ae4fc;
    goto L_008ae4f3;
L_008ae4f3:; /* --- block --- */
    /* 008ae4f3  push -1 */
    PUSH32(0xffffffffu);
    /* 008ae4f5  call dword ptr [0x12b9794] */
    { uint32_t _ct = MR32(0x12b9794u); PUSH32(0x8ae4fbu); DISPATCH_CALL(c, _ct); }
    /* 008ae4fb  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 008ae4fc  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008ae4fe  ret  */
    POP32(c->eip); return;
L_008ae4fc:; /* --- block --- */
    /* 008ae4fc  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008ae4fe  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008af176  (4 insns, 1 blocks) ===== */
void sub_008af176(CPU *restrict c) {
    goto L_008af176;
L_008af176:; /* --- block --- */
    /* 008af176  call 0x8af114 */
    PUSH32(0x8af17bu); sub_008af114(c);
    /* 008af17b  mov dword ptr [0x12b794c], eax */
    MR32(0x12b794cu) = (c->eax);
    /* 008af180  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008af182  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008aede2  (4 insns, 1 blocks) ===== */
void sub_008aede2(CPU *restrict c) {
    goto L_008aede2;
L_008aede2:; /* --- block --- */
    /* 008aede2  push 0x8aeda0 */
    PUSH32(0x8aeda0u);
    /* 008aede7  call dword ptr [0x12b92e8] */
    { uint32_t _ct = MR32(0x12b92e8u); PUSH32(0x8aededu); DISPATCH_CALL(c, _ct); }
    /* 008aeded  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008aedef  ret  */
    POP32(c->eip); return;
}
/* ===== sub_004ba644  (202 insns, 9 blocks) -- FORA da lista de funcoes do lift
 * Vtable slot +0x7c do objeto [esi+0x10] em sub_004c5728 aponta para ca; como
 * o endereco nao esta em bfheroes.functions.txt nem em nenhum call direto, ele
 * nunca foi liftado: a chamada indireta caia em dispatch_indirect ->
 * run_generated (interprete) -> falhava -> o call era ENGOLIDO com POP32(eip),
 * deixando os 4 bytes de argumento na pilha.  Medido com ECADBG (pre/pos de
 * cada call em sub_004c5728): esp ficava -4 depois deste call, o epilogo de
 * sub_00406eca restaurava esi/ebp dos slots errados -> /GS em 0x410a72.
 * Corpo gerado por `tools/lift.py <exe> 0x4ba644` (byte-fiel; ret 4). */
/* ===== sub_004ba644  (202 insns, 9 blocks) ===== */
void sub_004ba644(CPU *restrict c) {
    goto L_004ba644;
L_004ba644:; /* --- block --- */
    /* 004ba644  push ebp */
    PUSH32(c->ebp);
    /* 004ba645  sub esp, 0x70 */
    { uint32_t _a=c->esp,_b=0x70u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x04u); c->esp = (uint32_t)(_r); }
    /* 004ba648  lea ebp, [esp - 4] */
    c->ebp = (uint32_t)((c->esp+0xfffffffcu));
    /* 004ba64c  mov eax, dword ptr [0x1135bd0] */
    c->eax = (uint32_t)(MR32(0x1135bd0u));
    /* 004ba651  xor eax, ebp */
    { uint32_t _r=(c->eax) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 004ba653  mov dword ptr [ebp + 0x70], eax */
    MR32(c->ebp+0x70u) = (c->eax);
    /* 004ba656  push 0x38 */
    PUSH32(0x38u);
    /* 004ba658  mov eax, 0xbc9f7b */
    c->eax = (uint32_t)(0xbc9f7bu);
    /* 004ba65d  call 0x8adf27 */
    PUSH32(0x4ba662u); sub_008adf27(c);
    /* 004ba662  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 004ba664  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 004ba666  cmp byte ptr [0x1177330], bl */
    { uint32_t _a=MR8(0x1177330u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 004ba66c  jne 0x4ba795 */
    if(CC_NE) goto L_004ba795;
    goto L_004ba672;
L_004ba672:; /* --- block --- */
    /* 004ba672  push 0xd589a4 */
    PUSH32(0xd589a4u);
    /* 004ba677  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 004ba67a  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4ba680u); DISPATCH_CALL(c, _ct); }
    /* 004ba680  mov ecx, dword ptr [0x11d99d0] */
    c->ecx = (uint32_t)(MR32(0x11d99d0u));
    /* 004ba686  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004ba688  push 1 */
    PUSH32(0x1u);
    /* 004ba68a  lea edx, [ebp] */
    c->edx = (uint32_t)((c->ebp));
    /* 004ba68d  push edx */
    PUSH32(c->edx);
    /* 004ba68e  lea edx, [ebp + 0x54] */
    c->edx = (uint32_t)((c->ebp+0x54u));
    /* 004ba691  push edx */
    PUSH32(c->edx);
    /* 004ba692  mov dword ptr [ebp - 4], ebx */
    MR32(c->ebp+0xfffffffcu) = (c->ebx);
    /* 004ba695  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x4ba698u); DISPATCH_CALL(c, _ct); }
    /* 004ba698  lea ecx, [ebp] */
    c->ecx = (uint32_t)((c->ebp));
    /* 004ba69b  mov byte ptr [ebp - 4], 2 */
    MR8(c->ebp+0xfffffffcu) = (0x2u);
    /* 004ba69f  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba6a5u); DISPATCH_CALL(c, _ct); }
    /* 004ba6a5  cmp dword ptr [ebp + 0x6c], 0x10 */
    { uint32_t _a=MR32(c->ebp+0x6cu),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004ba6a9  mov eax, dword ptr [ebp + 0x58] */
    c->eax = (uint32_t)(MR32(c->ebp+0x58u));
    /* 004ba6ac  jae 0x4ba6b1 */
    if(CC_AE) goto L_004ba6b1;
    goto L_004ba6ae;
L_004ba6ae:; /* --- block --- */
    /* 004ba6ae  lea eax, [ebp + 0x58] */
    c->eax = (uint32_t)((c->ebp+0x58u));
    /* 004ba6b1  mov edi, dword ptr [0x12b9b70] */
    c->edi = (uint32_t)(MR32(0x12b9b70u));
    /* 004ba6b7  push eax */
    PUSH32(c->eax);
    /* 004ba6b8  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x4ba6bau); DISPATCH_CALL(c, _ct); }
    /* 004ba6ba  push 0xd58a84 */
    PUSH32(0xd58a84u);
    /* 004ba6bf  lea ecx, [ebp - 0x28] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd8u));
    /* 004ba6c2  mov dword ptr [esi + 0x348], eax */
    MR32(c->esi+0x348u) = (c->eax);
    /* 004ba6c8  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4ba6ceu); DISPATCH_CALL(c, _ct); }
    /* 004ba6ce  mov ecx, dword ptr [0x11d99d0] */
    c->ecx = (uint32_t)(MR32(0x11d99d0u));
    /* 004ba6d4  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004ba6d6  push 1 */
    PUSH32(0x1u);
    /* 004ba6d8  lea edx, [ebp - 0x28] */
    c->edx = (uint32_t)((c->ebp+0xffffffd8u));
    /* 004ba6db  push edx */
    PUSH32(c->edx);
    /* 004ba6dc  lea edx, [ebp + 0x38] */
    c->edx = (uint32_t)((c->ebp+0x38u));
    /* 004ba6df  push edx */
    PUSH32(c->edx);
    /* 004ba6e0  mov byte ptr [ebp - 4], 6 */
    MR8(c->ebp+0xfffffffcu) = (0x6u);
    /* 004ba6e4  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x4ba6e7u); DISPATCH_CALL(c, _ct); }
    /* 004ba6e7  lea ecx, [ebp - 0x28] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd8u));
    /* 004ba6ea  mov byte ptr [ebp - 4], 8 */
    MR8(c->ebp+0xfffffffcu) = (0x8u);
    /* 004ba6ee  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba6f4u); DISPATCH_CALL(c, _ct); }
    /* 004ba6f4  cmp dword ptr [ebp + 0x50], 0x10 */
    { uint32_t _a=MR32(c->ebp+0x50u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004ba6f8  mov eax, dword ptr [ebp + 0x3c] */
    c->eax = (uint32_t)(MR32(c->ebp+0x3cu));
    /* 004ba6fb  jae 0x4ba700 */
    if(CC_AE) goto L_004ba700;
    goto L_004ba6fd;
L_004ba6b1:; /* --- block --- */
    /* 004ba6b1  mov edi, dword ptr [0x12b9b70] */
    c->edi = (uint32_t)(MR32(0x12b9b70u));
    /* 004ba6b7  push eax */
    PUSH32(c->eax);
    /* 004ba6b8  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x4ba6bau); DISPATCH_CALL(c, _ct); }
    /* 004ba6ba  push 0xd58a84 */
    PUSH32(0xd58a84u);
    /* 004ba6bf  lea ecx, [ebp - 0x28] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd8u));
    /* 004ba6c2  mov dword ptr [esi + 0x348], eax */
    MR32(c->esi+0x348u) = (c->eax);
    /* 004ba6c8  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4ba6ceu); DISPATCH_CALL(c, _ct); }
    /* 004ba6ce  mov ecx, dword ptr [0x11d99d0] */
    c->ecx = (uint32_t)(MR32(0x11d99d0u));
    /* 004ba6d4  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004ba6d6  push 1 */
    PUSH32(0x1u);
    /* 004ba6d8  lea edx, [ebp - 0x28] */
    c->edx = (uint32_t)((c->ebp+0xffffffd8u));
    /* 004ba6db  push edx */
    PUSH32(c->edx);
    /* 004ba6dc  lea edx, [ebp + 0x38] */
    c->edx = (uint32_t)((c->ebp+0x38u));
    /* 004ba6df  push edx */
    PUSH32(c->edx);
    /* 004ba6e0  mov byte ptr [ebp - 4], 6 */
    MR8(c->ebp+0xfffffffcu) = (0x6u);
    /* 004ba6e4  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x4ba6e7u); DISPATCH_CALL(c, _ct); }
    /* 004ba6e7  lea ecx, [ebp - 0x28] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd8u));
    /* 004ba6ea  mov byte ptr [ebp - 4], 8 */
    MR8(c->ebp+0xfffffffcu) = (0x8u);
    /* 004ba6ee  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba6f4u); DISPATCH_CALL(c, _ct); }
    /* 004ba6f4  cmp dword ptr [ebp + 0x50], 0x10 */
    { uint32_t _a=MR32(c->ebp+0x50u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004ba6f8  mov eax, dword ptr [ebp + 0x3c] */
    c->eax = (uint32_t)(MR32(c->ebp+0x3cu));
    /* 004ba6fb  jae 0x4ba700 */
    if(CC_AE) goto L_004ba700;
    goto L_004ba6fd;
L_004ba6fd:; /* --- block --- */
    /* 004ba6fd  lea eax, [ebp + 0x3c] */
    c->eax = (uint32_t)((c->ebp+0x3cu));
    /* 004ba700  push eax */
    PUSH32(c->eax);
    /* 004ba701  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x4ba703u); DISPATCH_CALL(c, _ct); }
    /* 004ba703  push 0xd58b64 */
    PUSH32(0xd58b64u);
    /* 004ba708  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004ba70b  mov dword ptr [esi + 0x34c], eax */
    MR32(c->esi+0x34cu) = (c->eax);
    /* 004ba711  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4ba717u); DISPATCH_CALL(c, _ct); }
    /* 004ba717  mov ecx, dword ptr [0x11d99d0] */
    c->ecx = (uint32_t)(MR32(0x11d99d0u));
    /* 004ba71d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004ba71f  push 1 */
    PUSH32(0x1u);
    /* 004ba721  lea edx, [ebp - 0x44] */
    c->edx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004ba724  push edx */
    PUSH32(c->edx);
    /* 004ba725  lea edx, [ebp + 0x1c] */
    c->edx = (uint32_t)((c->ebp+0x1cu));
    /* 004ba728  push edx */
    PUSH32(c->edx);
    /* 004ba729  mov byte ptr [ebp - 4], 0xc */
    MR8(c->ebp+0xfffffffcu) = (0xcu);
    /* 004ba72d  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x4ba730u); DISPATCH_CALL(c, _ct); }
    /* 004ba730  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004ba733  mov byte ptr [ebp - 4], 0xe */
    MR8(c->ebp+0xfffffffcu) = (0xeu);
    /* 004ba737  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba73du); DISPATCH_CALL(c, _ct); }
    /* 004ba73d  cmp dword ptr [ebp + 0x34], 0x10 */
    { uint32_t _a=MR32(c->ebp+0x34u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004ba741  mov eax, dword ptr [ebp + 0x20] */
    c->eax = (uint32_t)(MR32(c->ebp+0x20u));
    /* 004ba744  jae 0x4ba749 */
    if(CC_AE) goto L_004ba749;
    goto L_004ba746;
L_004ba700:; /* --- block --- */
    /* 004ba700  push eax */
    PUSH32(c->eax);
    /* 004ba701  call edi */
    { uint32_t _ct = c->edi; PUSH32(0x4ba703u); DISPATCH_CALL(c, _ct); }
    /* 004ba703  push 0xd58b64 */
    PUSH32(0xd58b64u);
    /* 004ba708  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004ba70b  mov dword ptr [esi + 0x34c], eax */
    MR32(c->esi+0x34cu) = (c->eax);
    /* 004ba711  call dword ptr [0x12b9514] */
    { uint32_t _ct = MR32(0x12b9514u); PUSH32(0x4ba717u); DISPATCH_CALL(c, _ct); }
    /* 004ba717  mov ecx, dword ptr [0x11d99d0] */
    c->ecx = (uint32_t)(MR32(0x11d99d0u));
    /* 004ba71d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004ba71f  push 1 */
    PUSH32(0x1u);
    /* 004ba721  lea edx, [ebp - 0x44] */
    c->edx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004ba724  push edx */
    PUSH32(c->edx);
    /* 004ba725  lea edx, [ebp + 0x1c] */
    c->edx = (uint32_t)((c->ebp+0x1cu));
    /* 004ba728  push edx */
    PUSH32(c->edx);
    /* 004ba729  mov byte ptr [ebp - 4], 0xc */
    MR8(c->ebp+0xfffffffcu) = (0xcu);
    /* 004ba72d  call dword ptr [eax + 0x50] */
    { uint32_t _ct = MR32(c->eax+0x50u); PUSH32(0x4ba730u); DISPATCH_CALL(c, _ct); }
    /* 004ba730  lea ecx, [ebp - 0x44] */
    c->ecx = (uint32_t)((c->ebp+0xffffffbcu));
    /* 004ba733  mov byte ptr [ebp - 4], 0xe */
    MR8(c->ebp+0xfffffffcu) = (0xeu);
    /* 004ba737  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba73du); DISPATCH_CALL(c, _ct); }
    /* 004ba73d  cmp dword ptr [ebp + 0x34], 0x10 */
    { uint32_t _a=MR32(c->ebp+0x34u),_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004ba741  mov eax, dword ptr [ebp + 0x20] */
    c->eax = (uint32_t)(MR32(c->ebp+0x20u));
    /* 004ba744  jae 0x4ba749 */
    if(CC_AE) goto L_004ba749;
    goto L_004ba746;
L_004ba746:; /* --- block --- */
    /* 004ba746  lea eax, [ebp + 0x20] */
    c->eax = (uint32_t)((c->ebp+0x20u));
    /* 004ba749  push 0x8010 */
    PUSH32(0x8010u);
    /* 004ba74e  push ebx */
    PUSH32(c->ebx);
    /* 004ba74f  push ebx */
    PUSH32(c->ebx);
    /* 004ba750  push 2 */
    PUSH32(0x2u);
    /* 004ba752  push eax */
    PUSH32(c->eax);
    /* 004ba753  push ebx */
    PUSH32(c->ebx);
    /* 004ba754  call dword ptr [0x12b9318] */
    { uint32_t _ct = MR32(0x12b9318u); PUSH32(0x4ba75au); DISPATCH_CALL(c, _ct); }
    /* 004ba75a  push eax */
    PUSH32(c->eax);
    /* 004ba75b  call dword ptr [0x12b9b74] */
    { uint32_t _ct = MR32(0x12b9b74u); PUSH32(0x4ba761u); DISPATCH_CALL(c, _ct); }
    /* 004ba761  lea ecx, [ebp + 0x1c] */
    c->ecx = (uint32_t)((c->ebp+0x1cu));
    /* 004ba764  mov dword ptr [esi + 0x350], eax */
    MR32(c->esi+0x350u) = (c->eax);
    /* 004ba76a  mov byte ptr [0x1177330], 1 */
    MR8(0x1177330u) = (0x1u);
    /* 004ba771  mov byte ptr [ebp - 4], 8 */
    MR8(c->ebp+0xfffffffcu) = (0x8u);
    /* 004ba775  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba77bu); DISPATCH_CALL(c, _ct); }
    /* 004ba77b  lea ecx, [ebp + 0x38] */
    c->ecx = (uint32_t)((c->ebp+0x38u));
    /* 004ba77e  mov byte ptr [ebp - 4], 2 */
    MR8(c->ebp+0xfffffffcu) = (0x2u);
    /* 004ba782  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba788u); DISPATCH_CALL(c, _ct); }
    /* 004ba788  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004ba78c  lea ecx, [ebp + 0x54] */
    c->ecx = (uint32_t)((c->ebp+0x54u));
    /* 004ba78f  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba795u); DISPATCH_CALL(c, _ct); }
    /* 004ba795  mov eax, dword ptr [ebp + 0x7c] */
    c->eax = (uint32_t)(MR32(c->ebp+0x7cu));
    /* 004ba798  mov eax, dword ptr [esi + eax*4 + 0x348] */
    c->eax = (uint32_t)(MR32(c->esi+c->eax*4+0x348u));
    /* 004ba79f  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 004ba7a2  mov dword ptr fs:[0], ecx */
    MR32(c->fs_base) = (c->ecx);
    /* 004ba7a9  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004ba7aa  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 004ba7ab  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 004ba7ac  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 004ba7ad  mov ecx, dword ptr [ebp + 0x70] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x70u));
    /* 004ba7b0  xor ecx, ebp */
    { uint32_t _r=(c->ecx) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 004ba7b2  call 0x8adf18 */
    PUSH32(0x4ba7b7u); sub_008adf18(c);
    /* 004ba7b7  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 004ba7ba  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 004ba7bb  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_004ba749:; /* --- block --- */
    /* 004ba749  push 0x8010 */
    PUSH32(0x8010u);
    /* 004ba74e  push ebx */
    PUSH32(c->ebx);
    /* 004ba74f  push ebx */
    PUSH32(c->ebx);
    /* 004ba750  push 2 */
    PUSH32(0x2u);
    /* 004ba752  push eax */
    PUSH32(c->eax);
    /* 004ba753  push ebx */
    PUSH32(c->ebx);
    /* 004ba754  call dword ptr [0x12b9318] */
    { uint32_t _ct = MR32(0x12b9318u); PUSH32(0x4ba75au); DISPATCH_CALL(c, _ct); }
    /* 004ba75a  push eax */
    PUSH32(c->eax);
    /* 004ba75b  call dword ptr [0x12b9b74] */
    { uint32_t _ct = MR32(0x12b9b74u); PUSH32(0x4ba761u); DISPATCH_CALL(c, _ct); }
    /* 004ba761  lea ecx, [ebp + 0x1c] */
    c->ecx = (uint32_t)((c->ebp+0x1cu));
    /* 004ba764  mov dword ptr [esi + 0x350], eax */
    MR32(c->esi+0x350u) = (c->eax);
    /* 004ba76a  mov byte ptr [0x1177330], 1 */
    MR8(0x1177330u) = (0x1u);
    /* 004ba771  mov byte ptr [ebp - 4], 8 */
    MR8(c->ebp+0xfffffffcu) = (0x8u);
    /* 004ba775  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba77bu); DISPATCH_CALL(c, _ct); }
    /* 004ba77b  lea ecx, [ebp + 0x38] */
    c->ecx = (uint32_t)((c->ebp+0x38u));
    /* 004ba77e  mov byte ptr [ebp - 4], 2 */
    MR8(c->ebp+0xfffffffcu) = (0x2u);
    /* 004ba782  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba788u); DISPATCH_CALL(c, _ct); }
    /* 004ba788  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004ba78c  lea ecx, [ebp + 0x54] */
    c->ecx = (uint32_t)((c->ebp+0x54u));
    /* 004ba78f  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4ba795u); DISPATCH_CALL(c, _ct); }
    /* 004ba795  mov eax, dword ptr [ebp + 0x7c] */
    c->eax = (uint32_t)(MR32(c->ebp+0x7cu));
    /* 004ba798  mov eax, dword ptr [esi + eax*4 + 0x348] */
    c->eax = (uint32_t)(MR32(c->esi+c->eax*4+0x348u));
    /* 004ba79f  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 004ba7a2  mov dword ptr fs:[0], ecx */
    MR32(c->fs_base) = (c->ecx);
    /* 004ba7a9  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004ba7aa  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 004ba7ab  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 004ba7ac  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 004ba7ad  mov ecx, dword ptr [ebp + 0x70] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x70u));
    /* 004ba7b0  xor ecx, ebp */
    { uint32_t _r=(c->ecx) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 004ba7b2  call 0x8adf18 */
    PUSH32(0x4ba7b7u); sub_008adf18(c);
    /* 004ba7b7  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 004ba7ba  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 004ba7bb  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_004ba795:; /* --- block --- */
    /* 004ba795  mov eax, dword ptr [ebp + 0x7c] */
    c->eax = (uint32_t)(MR32(c->ebp+0x7cu));
    /* 004ba798  mov eax, dword ptr [esi + eax*4 + 0x348] */
    c->eax = (uint32_t)(MR32(c->esi+c->eax*4+0x348u));
    /* 004ba79f  mov ecx, dword ptr [ebp - 0xc] */
    c->ecx = (uint32_t)(MR32(c->ebp+0xfffffff4u));
    /* 004ba7a2  mov dword ptr fs:[0], ecx */
    MR32(c->fs_base) = (c->ecx);
    /* 004ba7a9  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004ba7aa  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 004ba7ab  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 004ba7ac  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 004ba7ad  mov ecx, dword ptr [ebp + 0x70] */
    c->ecx = (uint32_t)(MR32(c->ebp+0x70u));
    /* 004ba7b0  xor ecx, ebp */
    { uint32_t _r=(c->ecx) ^ (c->ebp); FLAGS_LOG_M(_r,32,0x3fu); c->ecx = (uint32_t)(_r); }
    /* 004ba7b2  call 0x8adf18 */
    PUSH32(0x4ba7b7u); sub_008adf18(c);
    /* 004ba7b7  add ebp, 0x74 */
    { uint32_t _a=c->ebp,_b=0x74u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->ebp = (uint32_t)(_r); }
    /* 004ba7ba  leave  */
    c->esp = c->ebp;
    { uint32_t _t; POP32(_t); c->ebp=_t; }
    /* 004ba7bb  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
}
/* ===== sub_004c6a03 (267 linhas) -- FORA da lista do lift, alcancada so por
 * vtable: `call *0x4c(%edx)` em 0x4c6d24 (sub_004c6dcb, o mesmo caminho de
 * menu Flash), com 1 argumento empilhado e `ret 4` no binario.  Sem o corpo o
 * dispatch engolia o call: 4 bytes de argumento ficavam na pilha e eax voltava
 * com o proprio endereco do alvo (0x4c6a03), nao com o bool do callee.
 * Corpo gerado por `tools/lift.py <exe> 0x4c6a03`. */
/* ===== sub_004c6a03  (118 insns, 9 blocks) ===== */
void sub_004c6a03(CPU *restrict c) {
    goto L_004c6a03;
L_004c6a03:; /* --- block --- */
    /* 004c6a03  push 0x44 */
    PUSH32(0x44u);
    /* 004c6a05  mov eax, 0xbcb78e */
    c->eax = (uint32_t)(0xbcb78eu);
    /* 004c6a0a  call 0x8adf90 */
    PUSH32(0x4c6a0fu); sub_008adf90(c);
    /* 004c6a0f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004c6a11  mov esi, dword ptr [ebp + 8] */
    c->esi = (uint32_t)(MR32(c->ebp+0x8u));
    /* 004c6a14  lea edx, [ebp - 0x2c] */
    c->edx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004c6a17  push edx */
    PUSH32(c->edx);
    /* 004c6a18  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x4c6a1bu); DISPATCH_CALL(c, _ct); }
    /* 004c6a1b  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x3fu); c->ebx = (uint32_t)(_r); }
    /* 004c6a1d  push esi */
    PUSH32(c->esi);
    /* 004c6a1e  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004c6a21  mov dword ptr [ebp - 4], ebx */
    MR32(c->ebp+0xfffffffcu) = (c->ebx);
    /* 004c6a24  call dword ptr [0x12b9594] */
    { uint32_t _ct = MR32(0x12b9594u); PUSH32(0x4c6a2au); DISPATCH_CALL(c, _ct); }
    /* 004c6a2a  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 004c6a2d  call dword ptr [0x12b952c] */
    { uint32_t _ct = MR32(0x12b952cu); PUSH32(0x4c6a33u); DISPATCH_CALL(c, _ct); }
    /* 004c6a33  mov ecx, dword ptr [0x11d99d0] */
    c->ecx = (uint32_t)(MR32(0x11d99d0u));
    /* 004c6a39  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004c6a3b  push ebx */
    PUSH32(c->ebx);
    /* 004c6a3c  push ebx */
    PUSH32(c->ebx);
    /* 004c6a3d  push 2 */
    PUSH32(0x2u);
    /* 004c6a3f  lea edx, [ebp - 0x2c] */
    c->edx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004c6a42  push edx */
    PUSH32(c->edx);
    /* 004c6a43  mov byte ptr [ebp - 4], 1 */
    MR8(c->ebp+0xfffffffcu) = (0x1u);
    /* 004c6a47  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x4c6a4au); DISPATCH_CALL(c, _ct); }
    /* 004c6a4a  mov esi, eax */
    c->esi = (uint32_t)(c->eax);
    /* 004c6a4c  cmp esi, ebx */
    { uint32_t _a=c->esi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004c6a4e  jne 0x4c6a73 */
    if(CC_NE) goto L_004c6a73;
    goto L_004c6a50;
L_004c6a50:; /* --- block --- */
    /* 004c6a50  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 004c6a53  mov byte ptr [ebp - 4], bl */
    MR8(c->ebp+0xfffffffcu) = ((uint8_t)c->ebx);
    /* 004c6a56  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4c6a5cu); DISPATCH_CALL(c, _ct); }
    /* 004c6a5c  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004c6a60  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004c6a63  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4c6a69u); DISPATCH_CALL(c, _ct); }
    /* 004c6a69  xor al, al */
    { uint32_t _r=((uint8_t)c->eax) ^ ((uint8_t)c->eax); FLAGS_LOG_M(_r,8,0x3fu); c->eax = (c->eax & 0xffffff00u) | (uint32_t)((_r)&0xffu); }
    /* 004c6a6b  call 0x8ae013 */
    PUSH32(0x4c6a70u); sub_008ae013(c);
    /* 004c6a70  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_004c6a6b:; /* --- block --- */
    /* 004c6a6b  call 0x8ae013 */
    PUSH32(0x4c6a70u); sub_008ae013(c);
    /* 004c6a70  ret 4 */
    POP32(c->eip); c->esp += 4u; return;
L_004c6a73:; /* --- block --- */
    /* 004c6a73  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 004c6a75  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004c6a77  call dword ptr [eax + 0x38] */
    { uint32_t _ct = MR32(c->eax+0x38u); PUSH32(0x4c6a7au); DISPATCH_CALL(c, _ct); }
    /* 004c6a7a  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 004c6a7c  lea eax, [edi + 1] */
    c->eax = (uint32_t)((c->edi+0x1u));
    /* 004c6a7f  push eax */
    PUSH32(c->eax);
    /* 004c6a80  call 0x4032af */
    PUSH32(0x4c6a85u); sub_004032af(c);
    /* 004c6a85  mov dword ptr [ebp - 0x50], eax */
    MR32(c->ebp+0xffffffb0u) = (c->eax);
    /* 004c6a88  lea eax, [edi + 1] */
    c->eax = (uint32_t)((c->edi+0x1u));
    /* 004c6a8b  push eax */
    PUSH32(c->eax);
    /* 004c6a8c  push ebx */
    PUSH32(c->ebx);
    /* 004c6a8d  push dword ptr [ebp - 0x50] */
    PUSH32(MR32(c->ebp+0xffffffb0u));
    /* 004c6a90  call 0x8ae046 */
    PUSH32(0x4c6a95u); sub_008ae046(c);
    /* 004c6a95  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 004c6a97  add esp, 0x10 */
    { uint32_t _a=c->esp,_b=0x10u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 004c6a9a  push edi */
    PUSH32(c->edi);
    /* 004c6a9b  push dword ptr [ebp - 0x50] */
    PUSH32(MR32(c->ebp+0xffffffb0u));
    /* 004c6a9e  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004c6aa0  call dword ptr [eax + 0x10] */
    { uint32_t _ct = MR32(c->eax+0x10u); PUSH32(0x4c6aa3u); DISPATCH_CALL(c, _ct); }
    /* 004c6aa3  push dword ptr [ebp - 0x50] */
    PUSH32(MR32(c->ebp+0xffffffb0u));
    /* 004c6aa6  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 004c6aa9  call dword ptr [0x12b95a8] */
    { uint32_t _ct = MR32(0x12b95a8u); PUSH32(0x4c6aafu); DISPATCH_CALL(c, _ct); }
    /* 004c6aaf  cmp dword ptr [ebp - 0x50], ebx */
    { uint32_t _a=MR32(c->ebp+0xffffffb0u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004c6ab2  je 0x4c6abd */
    if(CC_E) goto L_004c6abd;
    goto L_004c6ab4;
L_004c6ab4:; /* --- block --- */
    /* 004c6ab4  push dword ptr [ebp - 0x50] */
    PUSH32(MR32(c->ebp+0xffffffb0u));
    /* 004c6ab7  call 0x4032c8 */
    PUSH32(0x4c6abcu); sub_004032c8(c);
    /* 004c6abc  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 004c6abd  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 004c6abf  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004c6ac1  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x4c6ac4u); DISPATCH_CALL(c, _ct); }
    /* 004c6ac4  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004c6ac6  jne 0x4c6ae9 */
    if(CC_NE) goto L_004c6ae9;
    goto L_004c6ac8;
L_004c6abd:; /* --- block --- */
    /* 004c6abd  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 004c6abf  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 004c6ac1  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x4c6ac4u); DISPATCH_CALL(c, _ct); }
    /* 004c6ac4  cmp edi, ebx */
    { uint32_t _a=c->edi,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 004c6ac6  jne 0x4c6ae9 */
    if(CC_NE) goto L_004c6ae9;
    goto L_004c6ac8;
L_004c6ac8:; /* --- block --- */
    /* 004c6ac8  mov byte ptr [ebp - 0x49], bl */
    MR8(c->ebp+0xffffffb7u) = ((uint8_t)c->ebx);
    /* 004c6acb  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 004c6ace  mov byte ptr [ebp - 4], bl */
    MR8(c->ebp+0xfffffffcu) = ((uint8_t)c->ebx);
    /* 004c6ad1  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4c6ad7u); DISPATCH_CALL(c, _ct); }
    /* 004c6ad7  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004c6adb  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004c6ade  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4c6ae4u); DISPATCH_CALL(c, _ct); }
    /* 004c6ae4  mov al, byte ptr [ebp - 0x49] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->ebp+0xffffffb7u))&0xffu);
    /* 004c6ae7  jmp 0x4c6a6b */
    goto L_004c6a6b;
L_004c6acb:; /* --- block --- */
    /* 004c6acb  lea ecx, [ebp - 0x48] */
    c->ecx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 004c6ace  mov byte ptr [ebp - 4], bl */
    MR8(c->ebp+0xfffffffcu) = ((uint8_t)c->ebx);
    /* 004c6ad1  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4c6ad7u); DISPATCH_CALL(c, _ct); }
    /* 004c6ad7  or dword ptr [ebp - 4], 0xffffffff */
    { uint32_t _r=(MR32(c->ebp+0xfffffffcu)) | (0xffffffffu); FLAGS_LOG_M(_r,32,0x3fu); MR32(c->ebp+0xfffffffcu) = (_r); }
    /* 004c6adb  lea ecx, [ebp - 0x2c] */
    c->ecx = (uint32_t)((c->ebp+0xffffffd4u));
    /* 004c6ade  call dword ptr [0x12b9510] */
    { uint32_t _ct = MR32(0x12b9510u); PUSH32(0x4c6ae4u); DISPATCH_CALL(c, _ct); }
    /* 004c6ae4  mov al, byte ptr [ebp - 0x49] */
    c->eax = (c->eax & 0xffffff00u) | (uint32_t)((MR8(c->ebp+0xffffffb7u))&0xffu);
    /* 004c6ae7  jmp 0x4c6a6b */
    goto L_004c6a6b;
L_004c6ae9:; /* --- block --- */
    /* 004c6ae9  mov ecx, dword ptr [0x112fe80] */
    c->ecx = (uint32_t)(MR32(0x112fe80u));
    /* 004c6aef  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004c6af1  call dword ptr [eax + 0x98] */
    { uint32_t _ct = MR32(c->eax+0x98u); PUSH32(0x4c6af7u); DISPATCH_CALL(c, _ct); }
    /* 004c6af7  mov ecx, dword ptr [0x112fe80] */
    c->ecx = (uint32_t)(MR32(0x112fe80u));
    /* 004c6afd  mov esi, eax */
    c->esi = (uint32_t)(c->eax);
    /* 004c6aff  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004c6b01  push 2 */
    PUSH32(0x2u);
    /* 004c6b03  call dword ptr [eax + 0x94] */
    { uint32_t _ct = MR32(c->eax+0x94u); PUSH32(0x4c6b09u); DISPATCH_CALL(c, _ct); }
    /* 004c6b09  mov ecx, dword ptr [0x112fe80] */
    c->ecx = (uint32_t)(MR32(0x112fe80u));
    /* 004c6b0f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004c6b11  push ebx */
    PUSH32(c->ebx);
    /* 004c6b12  push ebx */
    PUSH32(c->ebx);
    /* 004c6b13  push ebx */
    PUSH32(c->ebx);
    /* 004c6b14  push ebx */
    PUSH32(c->ebx);
    /* 004c6b15  push ebx */
    PUSH32(c->ebx);
    /* 004c6b16  push ebx */
    PUSH32(c->ebx);
    /* 004c6b17  push 0x11dbcf0 */
    PUSH32(0x11dbcf0u);
    /* 004c6b1c  lea edx, [ebp - 0x48] */
    c->edx = (uint32_t)((c->ebp+0xffffffb8u));
    /* 004c6b1f  push edx */
    PUSH32(c->edx);
    /* 004c6b20  call dword ptr [eax + 8] */
    { uint32_t _ct = MR32(c->eax+0x8u); PUSH32(0x4c6b23u); DISPATCH_CALL(c, _ct); }
    /* 004c6b23  mov ecx, dword ptr [0x112fe80] */
    c->ecx = (uint32_t)(MR32(0x112fe80u));
    /* 004c6b29  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 004c6b2b  push esi */
    PUSH32(c->esi);
    /* 004c6b2c  call dword ptr [eax + 0x94] */
    { uint32_t _ct = MR32(c->eax+0x94u); PUSH32(0x4c6b32u); DISPATCH_CALL(c, _ct); }
    /* 004c6b32  mov byte ptr [ebp - 0x49], 1 */
    MR8(c->ebp+0xffffffb7u) = (0x1u);
    /* 004c6b36  jmp 0x4c6acb */
    goto L_004c6acb;
}
