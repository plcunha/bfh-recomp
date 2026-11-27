/* sub_0067b598 — COMPLETO, com a jump table resolvida (JTSWITCH=1).
 *
 * Por que este arquivo existe (card t_cd63d679, medido no R39):
 *   sub_0067b598 e' o laco de UI do front end que trata o clique na linha da
 *   persona.  O shard gerado (gen/all2/shard_0032.c) veio SEM JTSWITCH=1, entao
 *   o switch MSVC em 0x67b608
 *
 *       67b600  jmp dword [eax*4+0x67b978]     ; tabela em .text
 *
 *   virou `DISPATCH_TAIL(c, MR32(c->eax*4+0x67b978u))` e os alvos (0x67b65e,
 *   0x67b5d0, ...) nao existem como bloco nem como funcao registrada.  Resultado
 *   medido no gate R39: `[missing] tail dispatch a 0x0067b65e`.
 *
 *   O arquivo abaixo e' a MESMA funcao liftada com JTSWITCH=1.  Diff verificado
 *   antes de usar: 83 blocos contra 8, 75 adicionados, 0 removidos (aditivo).
 *   O .o do shard tem o simbolo renomeado para sub_0067b598_partial por
 *   build_f3d.sh, entao fntab e os call-sites diretos resolvem para este corpo.
 */
#include "cpu.h"
#include "decls.h"
#include <math.h>
void dispatch_indirect(CPU*,uint32_t);
void dispatch_tail(CPU*);
void sub_0067b598(CPU *restrict c) {
    goto L_0067b598;
L_0067b598:; /* --- block --- */
    /* 0067b598  push ebx */
    PUSH32(c->ebx);
    /* 0067b599  push esi */
    PUSH32(c->esi);
    /* 0067b59a  mov esi, ecx */
    c->esi = (uint32_t)(c->ecx);
    /* 0067b59c  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b59f  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 0067b5a1  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b5a3  je 0x67b5c1 */
    if(CC_E) goto L_0067b5c1;
    goto L_0067b5a5;
L_0067b5a5:; /* --- block --- */
    /* 0067b5a5  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b5a7  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x67b5aau); DISPATCH_CALL(c, _ct); }
    /* 0067b5aa  cmp eax, 0xb */
    { uint32_t _a=c->eax,_b=0xbu,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b5ad  jne 0x67b5c1 */
    if(CC_NE) goto L_0067b5c1;
    goto L_0067b5af;
L_0067b5af:; /* --- block --- */
    /* 0067b5af  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b5b2  mov byte ptr [esi + 0x1d], bl */
    MR8(c->esi+0x1du) = ((uint8_t)c->ebx);
    /* 0067b5b5  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b5b7  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x67b5bau); DISPATCH_CALL(c, _ct); }
    /* 0067b5ba  mov dword ptr [esi + 0x18], 8 */
    MR32(c->esi+0x18u) = (0x8u);
    /* 0067b5c1  mov eax, dword ptr [esi + 0x18] */
    c->eax = (uint32_t)(MR32(c->esi+0x18u));
    /* 0067b5c4  cmp eax, 8 */
    { uint32_t _a=c->eax,_b=0x8u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b5c7  ja 0x67b5f4 */
    if(CC_A) goto L_0067b5f4;
    goto L_0067b5c9;
L_0067b5c1:; /* --- block --- */
    /* 0067b5c1  mov eax, dword ptr [esi + 0x18] */
    c->eax = (uint32_t)(MR32(c->esi+0x18u));
    /* 0067b5c4  cmp eax, 8 */
    { uint32_t _a=c->eax,_b=0x8u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b5c7  ja 0x67b5f4 */
    if(CC_A) goto L_0067b5f4;
    goto L_0067b5c9;
L_0067b5c9:; /* --- block --- */
    /* 0067b5c9  jmp dword ptr [eax*4 + 0x67b978] */
    switch (c->eax) {   /* jump table 0x67b978 */
    case 0u: if (MR32(0x67b978u) == 0x67b5d0u) goto L_0067b5d0; break;
    case 1u: if (MR32(0x67b97cu) == 0x67b60du) goto L_0067b60d; break;
    case 2u: if (MR32(0x67b980u) == 0x67b65eu) goto L_0067b65e; break;
    case 3u: if (MR32(0x67b984u) == 0x67b6c3u) goto L_0067b6c3; break;
    case 4u: if (MR32(0x67b988u) == 0x67b7c1u) goto L_0067b7c1; break;
    case 5u: if (MR32(0x67b98cu) == 0x67b85fu) goto L_0067b85f; break;
    case 6u: if (MR32(0x67b990u) == 0x67b8fdu) goto L_0067b8fd; break;
    case 7u: if (MR32(0x67b994u) == 0x67b956u) goto L_0067b956; break;
    case 8u: if (MR32(0x67b998u) == 0x67b63bu) goto L_0067b63b; break;
    }
    DISPATCH_TAIL(c, MR32(c->eax*4+0x67b978u));   /* indirect tail call */
L_0067b5d0:; /* --- block --- */
    /* 0067b5d0  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0067b5d3  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b5d5  jne 0x67b5e4 */
    if(CC_NE) goto L_0067b5e4;
    goto L_0067b5d7;
L_0067b5d7:; /* --- block --- */
    /* 0067b5d7  mov ecx, dword ptr [esi + 0xc] */
    c->ecx = (uint32_t)(MR32(c->esi+0xcu));
    /* 0067b5da  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b5dc  call dword ptr [eax + 0x20] */
    { uint32_t _ct = MR32(c->eax+0x20u); PUSH32(0x67b5dfu); DISPATCH_CALL(c, _ct); }
    /* 0067b5df  mov dword ptr [esi + 0x10], eax */
    MR32(c->esi+0x10u) = (c->eax);
    /* 0067b5e2  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b5e4:; /* --- block --- */
    /* 0067b5e4  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b5e6  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x67b5e9u); DISPATCH_CALL(c, _ct); }
    /* 0067b5e9  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0067b5eb  je 0x67b5fb */
    if(CC_E) goto L_0067b5fb;
    goto L_0067b5ed;
L_0067b5ed:; /* --- block --- */
    /* 0067b5ed  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0067b5ef  call 0x67b581 */
    PUSH32(0x67b5f4u); sub_0067b581(c);
    /* 0067b5f4  mov dword ptr [esi + 0x18], 1 */
    MR32(c->esi+0x18u) = (0x1u);
    /* 0067b5fb  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b5fe  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0067b5ff  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b601  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0067b602  je 0x67b975 */
    if(CC_E) goto L_0067b975;
    goto L_0067b608;
L_0067b5f4:; /* --- block --- */
    /* 0067b5f4  mov dword ptr [esi + 0x18], 1 */
    MR32(c->esi+0x18u) = (0x1u);
    /* 0067b5fb  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b5fe  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0067b5ff  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b601  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0067b602  je 0x67b975 */
    if(CC_E) goto L_0067b975;
    goto L_0067b608;
L_0067b5fb:; /* --- block --- */
    /* 0067b5fb  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b5fe  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 0067b5ff  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b601  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 0067b602  je 0x67b975 */
    if(CC_E) goto L_0067b975;
    goto L_0067b608;
L_0067b608:; /* --- block --- */
    /* 0067b608  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b60a  jmp dword ptr [eax + 0x3c] */
    DISPATCH_TAIL(c, MR32(c->eax+0x3cu));   /* indirect tail call */
L_0067b60d:; /* --- block --- */
    /* 0067b60d  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0067b610  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b612  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x67b615u); DISPATCH_CALL(c, _ct); }
    /* 0067b615  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0067b617  je 0x67b5fb */
    if(CC_E) goto L_0067b5fb;
    goto L_0067b619;
L_0067b619:; /* --- block --- */
    /* 0067b619  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0067b61c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b61e  call dword ptr [eax + 0x18] */
    { uint32_t _ct = MR32(c->eax+0x18u); PUSH32(0x67b621u); DISPATCH_CALL(c, _ct); }
    /* 0067b621  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0067b623  mov dword ptr [esi + 0x14], eax */
    MR32(c->esi+0x14u) = (c->eax);
    /* 0067b626  call 0x67b548 */
    PUSH32(0x67b62bu); sub_0067b548(c);
    /* 0067b62b  mov ecx, esi */
    c->ecx = (uint32_t)(c->esi);
    /* 0067b62d  call 0x67b50f */
    PUSH32(0x67b632u); sub_0067b50f(c);
    /* 0067b632  mov dword ptr [esi + 0x18], 2 */
    MR32(c->esi+0x18u) = (0x2u);
    /* 0067b639  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b632:; /* --- block --- */
    /* 0067b632  mov dword ptr [esi + 0x18], 2 */
    MR32(c->esi+0x18u) = (0x2u);
    /* 0067b639  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b63b:; /* --- block --- */
    /* 0067b63b  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b63e  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b640  je 0x67b652 */
    if(CC_E) goto L_0067b652;
    goto L_0067b642;
L_0067b642:; /* --- block --- */
    /* 0067b642  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b644  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x67b647u); DISPATCH_CALL(c, _ct); }
    /* 0067b647  cmp eax, 1 */
    { uint32_t _a=c->eax,_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0067b64a  jne 0x67b652 */
    if(CC_NE) goto L_0067b652;
    goto L_0067b64c;
L_0067b64c:; /* --- block --- */
    /* 0067b64c  mov dword ptr [esi + 0x28], ebx */
    MR32(c->esi+0x28u) = (c->ebx);
    /* 0067b64f  mov dword ptr [esi + 0x2c], ebx */
    MR32(c->esi+0x2cu) = (c->ebx);
    /* 0067b652  cmp dword ptr [esi + 0x28], ebx */
    { uint32_t _a=MR32(c->esi+0x28u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0067b655  jne 0x67b5fb */
    if(CC_NE) goto L_0067b5fb;
    goto L_0067b657;
L_0067b652:; /* --- block --- */
    /* 0067b652  cmp dword ptr [esi + 0x28], ebx */
    { uint32_t _a=MR32(c->esi+0x28u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0067b655  jne 0x67b5fb */
    if(CC_NE) goto L_0067b5fb;
    goto L_0067b657;
L_0067b657:; /* --- block --- */
    /* 0067b657  cmp dword ptr [esi + 0x2c], ebx */
    { uint32_t _a=MR32(c->esi+0x2cu),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0067b65a  jne 0x67b5fb */
    if(CC_NE) goto L_0067b5fb;
    goto L_0067b65c;
L_0067b65c:; /* --- block --- */
    /* 0067b65c  jmp 0x67b632 */
    goto L_0067b632;
L_0067b65e:; /* --- block --- */
    /* 0067b65e  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0067b661  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b663  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x67b666u); DISPATCH_CALL(c, _ct); }
    /* 0067b666  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0067b668  je 0x67b5f4 */
    if(CC_E) goto L_0067b5f4;
    goto L_0067b66a;
L_0067b66a:; /* --- block --- */
    /* 0067b66a  cmp byte ptr [esi + 0x1c], bl */
    { uint32_t _a=MR8(c->esi+0x1cu),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 0067b66d  je 0x67b5fb */
    if(CC_E) goto L_0067b5fb;
    goto L_0067b66f;
L_0067b66f:; /* --- block --- */
    /* 0067b66f  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b672  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0067b674  je 0x67b5fb */
    if(CC_E) goto L_0067b5fb;
    goto L_0067b676;
L_0067b676:; /* --- block --- */
    /* 0067b676  mov eax, dword ptr [esi + 0x2c] */
    c->eax = (uint32_t)(MR32(c->esi+0x2cu));
    /* 0067b679  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b67b  je 0x67b5fb */
    if(CC_E) goto L_0067b5fb;
    goto L_0067b681;
L_0067b681:; /* --- block --- */
    /* 0067b681  mov edx, dword ptr [ecx] */
    c->edx = (uint32_t)(MR32(c->ecx));
    /* 0067b683  push eax */
    PUSH32(c->eax);
    /* 0067b684  call dword ptr [edx + 0x4c] */
    { uint32_t _ct = MR32(c->edx+0x4cu); PUSH32(0x67b687u); DISPATCH_CALL(c, _ct); }
    /* 0067b687  mov dword ptr [esi + 0x24], ebx */
    MR32(c->esi+0x24u) = (c->ebx);
    /* 0067b68a  mov byte ptr [esi + 0x1f], bl */
    MR8(c->esi+0x1fu) = ((uint8_t)c->ebx);
    /* 0067b68d  mov byte ptr [esi + 0x20], bl */
    MR8(c->esi+0x20u) = ((uint8_t)c->ebx);
    /* 0067b690  mov byte ptr [esi + 0x1e], bl */
    MR8(c->esi+0x1eu) = ((uint8_t)c->ebx);
    /* 0067b693  mov byte ptr [esi + 0x1c], bl */
    MR8(c->esi+0x1cu) = ((uint8_t)c->ebx);
    /* 0067b696  mov byte ptr [esi + 0x1d], bl */
    MR8(c->esi+0x1du) = ((uint8_t)c->ebx);
    /* 0067b699  mov byte ptr [esi + 0x21], bl */
    MR8(c->esi+0x21u) = ((uint8_t)c->ebx);
    /* 0067b69c  mov byte ptr [esi + 0x22], bl */
    MR8(c->esi+0x22u) = ((uint8_t)c->ebx);
    /* 0067b69f  call dword ptr [0x12b9314] */
    { uint32_t _ct = MR32(0x12b9314u); PUSH32(0x67b6a5u); DISPATCH_CALL(c, _ct); }
    /* 0067b6a5  mov dword ptr [0x11c8a64], eax */
    MR32(0x11c8a64u) = (c->eax);
    /* 0067b6aa  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 0067b6ab  mov ecx, 0x3e8 */
    c->ecx = (uint32_t)(0x3e8u);
    /* 0067b6b0  idiv ecx */
    { int64_t _n=(int64_t)(((uint64_t)c->edx<<32)|c->eax); int32_t _d=(int32_t)(c->ecx); if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 0067b6b2  mov dword ptr [esi + 0x18], 3 */
    MR32(c->esi+0x18u) = (0x3u);
    /* 0067b6b9  mov dword ptr [0x11c8a60], eax */
    MR32(0x11c8a60u) = (c->eax);
    /* 0067b6be  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b6c3:; /* --- block --- */
    /* 0067b6c3  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0067b6c6  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b6c8  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x67b6cbu); DISPATCH_CALL(c, _ct); }
    /* 0067b6cb  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0067b6cd  je 0x67b5f4 */
    if(CC_E) goto L_0067b5f4;
    goto L_0067b6d3;
L_0067b6d3:; /* --- block --- */
    /* 0067b6d3  cmp dword ptr [esi + 0x28], ebx */
    { uint32_t _a=MR32(c->esi+0x28u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b6d6  jne 0x67b6f4 */
    if(CC_NE) goto L_0067b6f4;
    goto L_0067b6d8;
L_0067b6d8:; /* --- block --- */
    /* 0067b6d8  mov dword ptr [esi + 0x18], 2 */
    MR32(c->esi+0x18u) = (0x2u);
    /* 0067b6df  mov dword ptr [esi + 0x24], 0xbbd */
    MR32(c->esi+0x24u) = (0xbbdu);
    /* 0067b6e6  mov byte ptr [esi + 0x1f], bl */
    MR8(c->esi+0x1fu) = ((uint8_t)c->ebx);
    /* 0067b6e9  mov byte ptr [esi + 0x20], bl */
    MR8(c->esi+0x20u) = ((uint8_t)c->ebx);
    /* 0067b6ec  mov byte ptr [esi + 0x1c], bl */
    MR8(c->esi+0x1cu) = ((uint8_t)c->ebx);
    /* 0067b6ef  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b6f4:; /* --- block --- */
    /* 0067b6f4  call dword ptr [0x12b9314] */
    { uint32_t _ct = MR32(0x12b9314u); PUSH32(0x67b6fau); DISPATCH_CALL(c, _ct); }
    /* 0067b6fa  mov dword ptr [0x11c8a5c], eax */
    MR32(0x11c8a5cu) = (c->eax);
    /* 0067b6ff  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 0067b700  mov ecx, 0x3e8 */
    c->ecx = (uint32_t)(0x3e8u);
    /* 0067b705  idiv ecx */
    { int64_t _n=(int64_t)(((uint64_t)c->edx<<32)|c->eax); int32_t _d=(int32_t)(c->ecx); if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 0067b707  cmp eax, dword ptr [0x11c8a60] */
    { uint32_t _a=c->eax,_b=MR32(0x11c8a60u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b70d  je 0x67b714 */
    if(CC_E) goto L_0067b714;
    goto L_0067b70f;
L_0067b70f:; /* --- block --- */
    /* 0067b70f  mov dword ptr [0x11c8a60], eax */
    MR32(0x11c8a60u) = (c->eax);
    /* 0067b714  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b717  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b719  call dword ptr [eax + 0x68] */
    { uint32_t _ct = MR32(c->eax+0x68u); PUSH32(0x67b71cu); DISPATCH_CALL(c, _ct); }
    /* 0067b71c  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0067b71e  je 0x67b739 */
    if(CC_E) goto L_0067b739;
    goto L_0067b720;
L_0067b714:; /* --- block --- */
    /* 0067b714  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b717  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b719  call dword ptr [eax + 0x68] */
    { uint32_t _ct = MR32(c->eax+0x68u); PUSH32(0x67b71cu); DISPATCH_CALL(c, _ct); }
    /* 0067b71c  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0067b71e  je 0x67b739 */
    if(CC_E) goto L_0067b739;
    goto L_0067b720;
L_0067b720:; /* --- block --- */
    /* 0067b720  mov dword ptr [esi + 0x24], 0xbbe */
    MR32(c->esi+0x24u) = (0xbbeu);
    /* 0067b727  mov byte ptr [esi + 0x20], bl */
    MR8(c->esi+0x20u) = ((uint8_t)c->ebx);
    /* 0067b72a  mov byte ptr [esi + 0x1f], bl */
    MR8(c->esi+0x1fu) = ((uint8_t)c->ebx);
    /* 0067b72d  mov dword ptr [esi + 0x18], 7 */
    MR32(c->esi+0x18u) = (0x7u);
    /* 0067b734  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b727:; /* --- block --- */
    /* 0067b727  mov byte ptr [esi + 0x20], bl */
    MR8(c->esi+0x20u) = ((uint8_t)c->ebx);
    /* 0067b72a  mov byte ptr [esi + 0x1f], bl */
    MR8(c->esi+0x1fu) = ((uint8_t)c->ebx);
    /* 0067b72d  mov dword ptr [esi + 0x18], 7 */
    MR32(c->esi+0x18u) = (0x7u);
    /* 0067b734  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b739:; /* --- block --- */
    /* 0067b739  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b73c  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b73e  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x67b741u); DISPATCH_CALL(c, _ct); }
    /* 0067b741  cmp eax, 0xa */
    { uint32_t _a=c->eax,_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b744  jne 0x67b753 */
    if(CC_NE) goto L_0067b753;
    goto L_0067b746;
L_0067b746:; /* --- block --- */
    /* 0067b746  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b749  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b74b  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x67b74eu); DISPATCH_CALL(c, _ct); }
    /* 0067b74e  mov dword ptr [esi + 0x24], eax */
    MR32(c->esi+0x24u) = (c->eax);
    /* 0067b751  jmp 0x67b727 */
    goto L_0067b727;
L_0067b753:; /* --- block --- */
    /* 0067b753  cmp eax, 0x10 */
    { uint32_t _a=c->eax,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b756  jne 0x67b777 */
    if(CC_NE) goto L_0067b777;
    goto L_0067b758;
L_0067b758:; /* --- block --- */
    /* 0067b758  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b75b  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b75d  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x67b760u); DISPATCH_CALL(c, _ct); }
    /* 0067b760  mov dword ptr [esi + 0x24], eax */
    MR32(c->esi+0x24u) = (c->eax);
    /* 0067b763  mov byte ptr [esi + 0x20], 1 */
    MR8(c->esi+0x20u) = (0x1u);
    /* 0067b767  mov byte ptr [esi + 0x1e], 1 */
    MR8(c->esi+0x1eu) = (0x1u);
    /* 0067b76b  mov dword ptr [esi + 0x18], 4 */
    MR32(c->esi+0x18u) = (0x4u);
    /* 0067b772  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b777:; /* --- block --- */
    /* 0067b777  cmp eax, 7 */
    { uint32_t _a=c->eax,_b=0x7u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b77a  jne 0x67b79d */
    if(CC_NE) goto L_0067b79d;
    goto L_0067b77c;
L_0067b77c:; /* --- block --- */
    /* 0067b77c  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b77f  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b781  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x67b784u); DISPATCH_CALL(c, _ct); }
    /* 0067b784  mov dword ptr [esi + 0x24], eax */
    MR32(c->esi+0x24u) = (c->eax);
    /* 0067b787  mov eax, dword ptr [0x11c8a5c] */
    c->eax = (uint32_t)(MR32(0x11c8a5cu));
    /* 0067b78c  mov dword ptr [0x11c8a58], eax */
    MR32(0x11c8a58u) = (c->eax);
    /* 0067b791  mov dword ptr [esi + 0x18], 5 */
    MR32(c->esi+0x18u) = (0x5u);
    /* 0067b798  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b79d:; /* --- block --- */
    /* 0067b79d  cmp eax, 9 */
    { uint32_t _a=c->eax,_b=0x9u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b7a0  jne 0x67b5fb */
    if(CC_NE) goto L_0067b5fb;
    goto L_0067b7a6;
L_0067b7a6:; /* --- block --- */
    /* 0067b7a6  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b7a9  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b7ab  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x67b7aeu); DISPATCH_CALL(c, _ct); }
    /* 0067b7ae  mov byte ptr [esi + 0x1f], 1 */
    MR8(c->esi+0x1fu) = (0x1u);
    /* 0067b7b2  mov dword ptr [esi + 0x24], eax */
    MR32(c->esi+0x24u) = (c->eax);
    /* 0067b7b5  mov dword ptr [esi + 0x18], 6 */
    MR32(c->esi+0x18u) = (0x6u);
    /* 0067b7bc  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b7ae:; /* --- block --- */
    /* 0067b7ae  mov byte ptr [esi + 0x1f], 1 */
    MR8(c->esi+0x1fu) = (0x1u);
    /* 0067b7b2  mov dword ptr [esi + 0x24], eax */
    MR32(c->esi+0x24u) = (c->eax);
    /* 0067b7b5  mov dword ptr [esi + 0x18], 6 */
    MR32(c->esi+0x18u) = (0x6u);
    /* 0067b7bc  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b7c1:; /* --- block --- */
    /* 0067b7c1  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0067b7c4  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b7c6  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x67b7c9u); DISPATCH_CALL(c, _ct); }
    /* 0067b7c9  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0067b7cb  je 0x67b5f4 */
    if(CC_E) goto L_0067b5f4;
    goto L_0067b7d1;
L_0067b7d1:; /* --- block --- */
    /* 0067b7d1  cmp byte ptr [esi + 0x1d], bl */
    { uint32_t _a=MR8(c->esi+0x1du),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 0067b7d4  jne 0x67b7da */
    if(CC_NE) goto L_0067b7da;
    goto L_0067b7d6;
L_0067b7d6:; /* --- block --- */
    /* 0067b7d6  mov byte ptr [esi + 0x1d], 1 */
    MR8(c->esi+0x1du) = (0x1u);
    /* 0067b7da  cmp byte ptr [esi + 0x21], bl */
    { uint32_t _a=MR8(c->esi+0x21u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0067b7dd  je 0x67b81d */
    if(CC_E) goto L_0067b81d;
    goto L_0067b7df;
L_0067b7da:; /* --- block --- */
    /* 0067b7da  cmp byte ptr [esi + 0x21], bl */
    { uint32_t _a=MR8(c->esi+0x21u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0067b7dd  je 0x67b81d */
    if(CC_E) goto L_0067b81d;
    goto L_0067b7df;
L_0067b7df:; /* --- block --- */
    /* 0067b7df  call 0x8b0ef5 */
    PUSH32(0x67b7e4u); sub_008b0ef5(c);
    /* 0067b7e4  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0067b7e6  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0067b7e8  call dword ptr [edx + 0x34] */
    { uint32_t _ct = MR32(c->edx+0x34u); PUSH32(0x67b7ebu); DISPATCH_CALL(c, _ct); }
    /* 0067b7eb  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0067b7ed  push ebx */
    PUSH32(c->ebx);
    /* 0067b7ee  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0067b7f0  call dword ptr [edx + 0x2c] */
    { uint32_t _ct = MR32(c->edx+0x2cu); PUSH32(0x67b7f3u); DISPATCH_CALL(c, _ct); }
    /* 0067b7f3  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b7f5  je 0x67b7fe */
    if(CC_E) goto L_0067b7fe;
    goto L_0067b7f7;
L_0067b7f7:; /* --- block --- */
    /* 0067b7f7  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0067b7f9  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0067b7fb  call dword ptr [edx + 0xc] */
    { uint32_t _ct = MR32(c->edx+0xcu); PUSH32(0x67b7feu); DISPATCH_CALL(c, _ct); }
    /* 0067b7fe  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b801  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b803  je 0x67b810 */
    if(CC_E) goto L_0067b810;
    goto L_0067b805;
L_0067b7fe:; /* --- block --- */
    /* 0067b7fe  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b801  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b803  je 0x67b810 */
    if(CC_E) goto L_0067b810;
    goto L_0067b805;
L_0067b805:; /* --- block --- */
    /* 0067b805  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b807  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x67b80au); DISPATCH_CALL(c, _ct); }
    /* 0067b80a  mov dword ptr [esi + 0x28], ebx */
    MR32(c->esi+0x28u) = (c->ebx);
    /* 0067b80d  mov dword ptr [esi + 0x2c], ebx */
    MR32(c->esi+0x2cu) = (c->ebx);
    /* 0067b810  mov byte ptr [esi + 0x21], bl */
    MR8(c->esi+0x21u) = ((uint8_t)c->ebx);
    /* 0067b813  mov byte ptr [esi + 0x1e], bl */
    MR8(c->esi+0x1eu) = ((uint8_t)c->ebx);
    /* 0067b816  mov dword ptr [esi + 0x18], 2 */
    MR32(c->esi+0x18u) = (0x2u);
    /* 0067b81d  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b820  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b822  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x67b825u); DISPATCH_CALL(c, _ct); }
    /* 0067b825  cmp eax, 0xa */
    { uint32_t _a=c->eax,_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b828  jne 0x67b83d */
    if(CC_NE) goto L_0067b83d;
    goto L_0067b82a;
L_0067b810:; /* --- block --- */
    /* 0067b810  mov byte ptr [esi + 0x21], bl */
    MR8(c->esi+0x21u) = ((uint8_t)c->ebx);
    /* 0067b813  mov byte ptr [esi + 0x1e], bl */
    MR8(c->esi+0x1eu) = ((uint8_t)c->ebx);
    /* 0067b816  mov dword ptr [esi + 0x18], 2 */
    MR32(c->esi+0x18u) = (0x2u);
    /* 0067b81d  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b820  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b822  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x67b825u); DISPATCH_CALL(c, _ct); }
    /* 0067b825  cmp eax, 0xa */
    { uint32_t _a=c->eax,_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b828  jne 0x67b83d */
    if(CC_NE) goto L_0067b83d;
    goto L_0067b82a;
L_0067b81d:; /* --- block --- */
    /* 0067b81d  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b820  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b822  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x67b825u); DISPATCH_CALL(c, _ct); }
    /* 0067b825  cmp eax, 0xa */
    { uint32_t _a=c->eax,_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b828  jne 0x67b83d */
    if(CC_NE) goto L_0067b83d;
    goto L_0067b82a;
L_0067b82a:; /* --- block --- */
    /* 0067b82a  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b82d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b82f  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x67b832u); DISPATCH_CALL(c, _ct); }
    /* 0067b832  mov dword ptr [esi + 0x24], eax */
    MR32(c->esi+0x24u) = (c->eax);
    /* 0067b835  mov byte ptr [esi + 0x1e], bl */
    MR8(c->esi+0x1eu) = ((uint8_t)c->ebx);
    /* 0067b838  jmp 0x67b727 */
    goto L_0067b727;
L_0067b83d:; /* --- block --- */
    /* 0067b83d  cmp eax, 7 */
    { uint32_t _a=c->eax,_b=0x7u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b840  je 0x67b77c */
    if(CC_E) goto L_0067b77c;
    goto L_0067b846;
L_0067b846:; /* --- block --- */
    /* 0067b846  cmp eax, 9 */
    { uint32_t _a=c->eax,_b=0x9u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b849  jne 0x67b5fb */
    if(CC_NE) goto L_0067b5fb;
    goto L_0067b84f;
L_0067b84f:; /* --- block --- */
    /* 0067b84f  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b852  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b854  call dword ptr [eax + 0x44] */
    { uint32_t _ct = MR32(c->eax+0x44u); PUSH32(0x67b857u); DISPATCH_CALL(c, _ct); }
    /* 0067b857  mov byte ptr [esi + 0x1e], bl */
    MR8(c->esi+0x1eu) = ((uint8_t)c->ebx);
    /* 0067b85a  jmp 0x67b7ae */
    goto L_0067b7ae;
L_0067b85f:; /* --- block --- */
    /* 0067b85f  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0067b862  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b864  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x67b867u); DISPATCH_CALL(c, _ct); }
    /* 0067b867  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0067b869  je 0x67b5f4 */
    if(CC_E) goto L_0067b5f4;
    goto L_0067b86f;
L_0067b86f:; /* --- block --- */
    /* 0067b86f  call dword ptr [0x12b9314] */
    { uint32_t _ct = MR32(0x12b9314u); PUSH32(0x67b875u); DISPATCH_CALL(c, _ct); }
    /* 0067b875  mov dword ptr [0x11c8a5c], eax */
    MR32(0x11c8a5cu) = (c->eax);
    /* 0067b87a  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 0067b87b  mov ecx, 0x3e8 */
    c->ecx = (uint32_t)(0x3e8u);
    /* 0067b880  idiv ecx */
    { int64_t _n=(int64_t)(((uint64_t)c->edx<<32)|c->eax); int32_t _d=(int32_t)(c->ecx); if(_d){ c->eax=(uint32_t)(_n/_d); c->edx=(uint32_t)(_n%_d); } }
    /* 0067b882  cmp eax, dword ptr [0x11c8a60] */
    { uint32_t _a=c->eax,_b=MR32(0x11c8a60u),_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b888  je 0x67b88f */
    if(CC_E) goto L_0067b88f;
    goto L_0067b88a;
L_0067b88a:; /* --- block --- */
    /* 0067b88a  mov dword ptr [0x11c8a60], eax */
    MR32(0x11c8a60u) = (c->eax);
    /* 0067b88f  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b892  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b894  call dword ptr [eax + 0x68] */
    { uint32_t _ct = MR32(c->eax+0x68u); PUSH32(0x67b897u); DISPATCH_CALL(c, _ct); }
    /* 0067b897  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0067b899  jne 0x67b720 */
    if(CC_NE) goto L_0067b720;
    goto L_0067b89f;
L_0067b88f:; /* --- block --- */
    /* 0067b88f  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b892  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b894  call dword ptr [eax + 0x68] */
    { uint32_t _ct = MR32(c->eax+0x68u); PUSH32(0x67b897u); DISPATCH_CALL(c, _ct); }
    /* 0067b897  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x3fu); }
    /* 0067b899  jne 0x67b720 */
    if(CC_NE) goto L_0067b720;
    goto L_0067b89f;
L_0067b89f:; /* --- block --- */
    /* 0067b89f  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b8a2  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b8a4  call dword ptr [eax + 0x40] */
    { uint32_t _ct = MR32(c->eax+0x40u); PUSH32(0x67b8a7u); DISPATCH_CALL(c, _ct); }
    /* 0067b8a7  cmp eax, 0xa */
    { uint32_t _a=c->eax,_b=0xau,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b8aa  je 0x67b82a */
    if(CC_E) goto L_0067b82a;
    goto L_0067b8b0;
L_0067b8b0:; /* --- block --- */
    /* 0067b8b0  cmp eax, 9 */
    { uint32_t _a=c->eax,_b=0x9u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b8b3  je 0x67b84f */
    if(CC_E) goto L_0067b84f;
    goto L_0067b8b5;
L_0067b8b5:; /* --- block --- */
    /* 0067b8b5  cmp eax, 0x10 */
    { uint32_t _a=c->eax,_b=0x10u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b8b8  jne 0x67b8d2 */
    if(CC_NE) goto L_0067b8d2;
    goto L_0067b8ba;
L_0067b8ba:; /* --- block --- */
    /* 0067b8ba  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b8bd  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b8bf  call dword ptr [eax + 0x6c] */
    { uint32_t _ct = MR32(c->eax+0x6cu); PUSH32(0x67b8c2u); DISPATCH_CALL(c, _ct); }
    /* 0067b8c2  cmp eax, 0xbb8 */
    { uint32_t _a=c->eax,_b=0xbb8u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b8c7  jle 0x67b5fb */
    if(CC_LE) goto L_0067b5fb;
    goto L_0067b8cd;
L_0067b8cd:; /* --- block --- */
    /* 0067b8cd  jmp 0x67b758 */
    goto L_0067b758;
L_0067b8d2:; /* --- block --- */
    /* 0067b8d2  push 3 */
    PUSH32(0x3u);
    /* 0067b8d4  pop ecx */
    { uint32_t _t; POP32(_t); c->ecx = (uint32_t)(_t); }
    /* 0067b8d5  cmp eax, ecx */
    { uint32_t _a=c->eax,_b=c->ecx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0067b8d7  je 0x67b8ec */
    if(CC_E) goto L_0067b8ec;
    goto L_0067b8d9;
L_0067b8d9:; /* --- block --- */
    /* 0067b8d9  cmp eax, 2 */
    { uint32_t _a=c->eax,_b=0x2u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0067b8dc  je 0x67b8ec */
    if(CC_E) goto L_0067b8ec;
    goto L_0067b8de;
L_0067b8de:; /* --- block --- */
    /* 0067b8de  cmp eax, 0x13 */
    { uint32_t _a=c->eax,_b=0x13u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0067b8e1  je 0x67b8ec */
    if(CC_E) goto L_0067b8ec;
    goto L_0067b8e3;
L_0067b8e3:; /* --- block --- */
    /* 0067b8e3  cmp eax, 1 */
    { uint32_t _a=c->eax,_b=0x1u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x08u); }
    /* 0067b8e6  jne 0x67b5fb */
    if(CC_NE) goto L_0067b5fb;
    goto L_0067b8ec;
L_0067b8ec:; /* --- block --- */
    /* 0067b8ec  mov byte ptr [esi + 0x1f], bl */
    MR8(c->esi+0x1fu) = ((uint8_t)c->ebx);
    /* 0067b8ef  mov byte ptr [esi + 0x20], bl */
    MR8(c->esi+0x20u) = ((uint8_t)c->ebx);
    /* 0067b8f2  mov byte ptr [esi + 0x1e], bl */
    MR8(c->esi+0x1eu) = ((uint8_t)c->ebx);
    /* 0067b8f5  mov dword ptr [esi + 0x18], ecx */
    MR32(c->esi+0x18u) = (c->ecx);
    /* 0067b8f8  jmp 0x67b5fb */
    goto L_0067b5fb;
L_0067b8fd:; /* --- block --- */
    /* 0067b8fd  mov ecx, dword ptr [esi + 0x10] */
    c->ecx = (uint32_t)(MR32(c->esi+0x10u));
    /* 0067b900  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b902  call dword ptr [eax + 0x14] */
    { uint32_t _ct = MR32(c->eax+0x14u); PUSH32(0x67b905u); DISPATCH_CALL(c, _ct); }
    /* 0067b905  test al, al */
    { uint32_t _r=(uint8_t)c->eax & (uint8_t)c->eax; FLAGS_LOG_M(_r,8,0x08u); }
    /* 0067b907  je 0x67b5f4 */
    if(CC_E) goto L_0067b5f4;
    goto L_0067b90d;
L_0067b90d:; /* --- block --- */
    /* 0067b90d  cmp byte ptr [esi + 0x1d], bl */
    { uint32_t _a=MR8(c->esi+0x1du),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x08u); }
    /* 0067b910  jne 0x67b916 */
    if(CC_NE) goto L_0067b916;
    goto L_0067b912;
L_0067b912:; /* --- block --- */
    /* 0067b912  mov byte ptr [esi + 0x1d], 1 */
    MR8(c->esi+0x1du) = (0x1u);
    /* 0067b916  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b919  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b91b  je 0x67b928 */
    if(CC_E) goto L_0067b928;
    goto L_0067b91d;
L_0067b916:; /* --- block --- */
    /* 0067b916  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b919  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b91b  je 0x67b928 */
    if(CC_E) goto L_0067b928;
    goto L_0067b91d;
L_0067b91d:; /* --- block --- */
    /* 0067b91d  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b91f  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x67b922u); DISPATCH_CALL(c, _ct); }
    /* 0067b922  mov dword ptr [esi + 0x28], ebx */
    MR32(c->esi+0x28u) = (c->ebx);
    /* 0067b925  mov dword ptr [esi + 0x2c], ebx */
    MR32(c->esi+0x2cu) = (c->ebx);
    /* 0067b928  cmp byte ptr [esi + 0x22], bl */
    { uint32_t _a=MR8(c->esi+0x22u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0067b92b  je 0x67b5fb */
    if(CC_E) goto L_0067b5fb;
    goto L_0067b931;
L_0067b928:; /* --- block --- */
    /* 0067b928  cmp byte ptr [esi + 0x22], bl */
    { uint32_t _a=MR8(c->esi+0x22u),_b=(uint8_t)c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,8,0x3fu); }
    /* 0067b92b  je 0x67b5fb */
    if(CC_E) goto L_0067b5fb;
    goto L_0067b931;
L_0067b931:; /* --- block --- */
    /* 0067b931  call 0x8b0ef5 */
    PUSH32(0x67b936u); sub_008b0ef5(c);
    /* 0067b936  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0067b938  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0067b93a  call dword ptr [edx + 0x34] */
    { uint32_t _ct = MR32(c->edx+0x34u); PUSH32(0x67b93du); DISPATCH_CALL(c, _ct); }
    /* 0067b93d  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0067b93f  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0067b941  call dword ptr [edx + 0x24] */
    { uint32_t _ct = MR32(c->edx+0x24u); PUSH32(0x67b944u); DISPATCH_CALL(c, _ct); }
    /* 0067b944  cmp eax, ebx */
    { uint32_t _a=c->eax,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b946  je 0x67b94e */
    if(CC_E) goto L_0067b94e;
    goto L_0067b948;
L_0067b948:; /* --- block --- */
    /* 0067b948  mov edx, dword ptr [eax] */
    c->edx = (uint32_t)(MR32(c->eax));
    /* 0067b94a  mov ecx, eax */
    c->ecx = (uint32_t)(c->eax);
    /* 0067b94c  call dword ptr [edx] */
    { uint32_t _ct = MR32(c->edx); PUSH32(0x67b94eu); DISPATCH_CALL(c, _ct); }
    /* 0067b94e  mov byte ptr [esi + 0x22], bl */
    MR8(c->esi+0x22u) = ((uint8_t)c->ebx);
    /* 0067b951  jmp 0x67b632 */
    goto L_0067b632;
L_0067b94e:; /* --- block --- */
    /* 0067b94e  mov byte ptr [esi + 0x22], bl */
    MR8(c->esi+0x22u) = ((uint8_t)c->ebx);
    /* 0067b951  jmp 0x67b632 */
    goto L_0067b632;
L_0067b956:; /* --- block --- */
    /* 0067b956  mov ecx, dword ptr [esi + 0x28] */
    c->ecx = (uint32_t)(MR32(c->esi+0x28u));
    /* 0067b959  mov byte ptr [esi + 0x1d], 1 */
    MR8(c->esi+0x1du) = (0x1u);
    /* 0067b95d  cmp ecx, ebx */
    { uint32_t _a=c->ecx,_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 0067b95f  je 0x67b632 */
    if(CC_E) goto L_0067b632;
    goto L_0067b965;
L_0067b965:; /* --- block --- */
    /* 0067b965  mov eax, dword ptr [ecx] */
    c->eax = (uint32_t)(MR32(c->ecx));
    /* 0067b967  call dword ptr [eax + 0x54] */
    { uint32_t _ct = MR32(c->eax+0x54u); PUSH32(0x67b96au); DISPATCH_CALL(c, _ct); }
    /* 0067b96a  mov dword ptr [esi + 0x28], ebx */
    MR32(c->esi+0x28u) = (c->ebx);
    /* 0067b96d  mov dword ptr [esi + 0x2c], ebx */
    MR32(c->esi+0x2cu) = (c->ebx);
    /* 0067b970  jmp 0x67b632 */
    goto L_0067b632;
L_0067b975:; /* --- block --- */
    /* 0067b975  ret  */
    POP32(c->eip); return;
}
