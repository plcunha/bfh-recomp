#include "cpu.h"
#include "decls.h"
#include <math.h>
/* ===== sub_008af019  (2 insns, 1 blocks) ===== */
void sub_008af019(CPU *restrict c) {
    goto L_008af019;
L_008af019:; /* --- block --- */
    /* 008af019  xor eax, eax */
    { uint32_t _r=(c->eax) ^ (c->eax); FLAGS_LOG_M(_r,32,0x3fu); c->eax = (uint32_t)(_r); }
    /* 008af01b  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008aefe4  (21 insns, 3 blocks) ===== */
void sub_008aefe4(CPU *restrict c) {
    goto L_008aefe4;
L_008aefe4:; /* --- block --- */
    /* 008aefe4  mov edi, edi */
    c->edi = (uint32_t)(c->edi);
    /* 008aefe6  push esi */
    PUSH32(c->esi);
    /* 008aefe7  push 0x30000 */
    PUSH32(0x30000u);
    /* 008aefec  push 0x10000 */
    PUSH32(0x10000u);
    /* 008aeff1  xor esi, esi */
    { uint32_t _r=(c->esi) ^ (c->esi); FLAGS_LOG_M(_r,32,0x3fu); c->esi = (uint32_t)(_r); }
    /* 008aeff3  push esi */
    PUSH32(c->esi);
    /* 008aeff4  call 0x8af196 */
    PUSH32(0x8aeff9u); sub_008af196(c);
    /* 008aeff9  add esp, 0xc */
    { uint32_t _a=c->esp,_b=0xcu,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x04u); c->esp = (uint32_t)(_r); }
    /* 008aeffc  test eax, eax */
    { uint32_t _r=c->eax & c->eax; FLAGS_LOG_M(_r,32,0x3fu); }
    /* 008aeffe  je 0x8af00d */
    if(CC_E) goto L_008af00d;
    goto L_008af000;
L_008af000:; /* --- block --- */
    /* 008af000  push esi */
    PUSH32(c->esi);
    /* 008af001  push esi */
    PUSH32(c->esi);
    /* 008af002  push esi */
    PUSH32(c->esi);
    /* 008af003  push esi */
    PUSH32(c->esi);
    /* 008af004  push esi */
    PUSH32(c->esi);
    /* 008af005  call 0x8af190 */
    PUSH32(0x8af00au); sub_008af190(c);
    /* 008af00a  add esp, 0x14 */
    { uint32_t _a=c->esp,_b=0x14u,_r=_a+_b; FLAGS_ADD_M(_a,_b,_r,32,0x3fu); c->esp = (uint32_t)(_r); }
    /* 008af00d  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008af00e  ret  */
    POP32(c->eip); return;
L_008af00d:; /* --- block --- */
    /* 008af00d  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008af00e  ret  */
    POP32(c->eip); return;
}
/* ===== sub_008af190  (1 insns, 1 blocks) ===== */
void sub_008af190(CPU *restrict c) {
    goto L_008af190;
L_008af190:; /* --- block --- */
    /* 008af190  jmp dword ptr [0x12b9770] */
    DISPATCH_TAIL(c, MR32(0x12b9770u));   /* indirect tail call */
}
/* ===== sub_008af196  (1 insns, 1 blocks) ===== */
void sub_008af196(CPU *restrict c) {
    goto L_008af196;
L_008af196:; /* --- block --- */
    /* 008af196  jmp dword ptr [0x12b976c] */
    DISPATCH_TAIL(c, MR32(0x12b976cu));   /* indirect tail call */
}
void bfh_crt_register2(void){
  g_dtab[0x008af019u - DISPATCH_TEXT_BASE] = sub_008af019;
  g_dtab[0x008aefe4u - DISPATCH_TEXT_BASE] = sub_008aefe4;
  g_dtab[0x008af190u - DISPATCH_TEXT_BASE] = sub_008af190;
  g_dtab[0x008af196u - DISPATCH_TEXT_BASE] = sub_008af196;
}
