#include "cpu.h"
#include "decls.h"
#include <math.h>
/* ===== sub_008aedfc  (21 insns, 5 blocks) ===== */
void sub_008aedfc(CPU *restrict c) {
    goto L_008aedfc;
L_008aedfc:; /* --- block --- */
    /* 008aedfc  mov edi, edi */
    c->edi = (uint32_t)(c->edi);
    /* 008aedfe  push esi */
    PUSH32(c->esi);
    /* 008aedff  mov eax, 0xfb40e8 */
    c->eax = (uint32_t)(0xfb40e8u);
    /* 008aee04  mov esi, 0xfb41e8 */
    c->esi = (uint32_t)(0xfb41e8u);
    /* 008aee09  push edi */
    PUSH32(c->edi);
    /* 008aee0a  mov edi, eax */
    c->edi = (uint32_t)(c->eax);
    /* 008aee0c  cmp eax, esi */
    { uint32_t _a=c->eax,_b=c->esi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008aee0e  jae 0x8aee1f */
    if(CC_AE) goto L_008aee1f;
    goto L_008aee10;
L_008aee10:; /* --- block --- */
    /* 008aee10  mov eax, dword ptr [edi] */
    c->eax = (uint32_t)(MR32(c->edi));
    /* 008aee12  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 008aee14  je 0x8aee18 */
    if(CC_E) goto L_008aee18;
    goto L_008aee16;
L_008aee16:; /* --- block --- */
    /* 008aee16  call eax */
    { uint32_t _ct = c->eax; PUSH32(0x8aee18u); DISPATCH_CALL(c, _ct); }
    /* 008aee18  add edi, 4 */
    { uint32_t _a=c->edi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 008aee1b  cmp edi, esi */
    { uint32_t _a=c->edi,_b=c->esi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008aee1d  jb 0x8aee10 */
    if(CC_B) goto L_008aee10;
    goto L_008aee1f;
L_008aee18:; /* --- block --- */
    /* 008aee18  add edi, 4 */
    { uint32_t _a=c->edi,_b=0x4u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x00u); c->edi = (uint32_t)(_r); }
    /* 008aee1b  cmp edi, esi */
    { uint32_t _a=c->edi,_b=c->esi,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008aee1d  jb 0x8aee10 */
    if(CC_B) goto L_008aee10;
    goto L_008aee1f;
L_008aee1f:; /* --- block --- */
    /* 008aee1f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008aee20  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008aee21  ret  */
    POP32(c->eip); return;
}
void bfh_crt_register(void){
  g_dtab[0x008aedfcu - DISPATCH_TEXT_BASE] = sub_008aedfc;
}
