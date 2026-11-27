#include "cpu.h"
#include <math.h>
void dispatch_indirect(CPU*,uint32_t);
void dispatch_tail(CPU*);
void cpuid_shim(CPU*);
uint64_t rdtsc_shim(void);

void sub_008c23ca(CPU *c);

/* ===== sub_008c23ca  (308 insns, 12 blocks) ===== */
void sub_008c23ca(CPU *restrict c) {
    goto L_008c23ca;
L_008c23ca:; /* --- block --- */
    /* 008c23ca  push ebx */
    PUSH32(c->ebx);
    /* 008c23cb  xor ebx, ebx */
    { uint32_t _r=(c->ebx) ^ (c->ebx); FLAGS_LOG_M(_r,32,0x00u); c->ebx = (uint32_t)(_r); }
    /* 008c23cd  cmp dword ptr [ecx + 0x414], ebx */
    { uint32_t _a=MR32(c->ecx+0x414u),_b=c->ebx,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008c23d3  jne 0x8c2491 */
    if(CC_NE) goto L_008c2491;
    goto L_008c23d9;
L_008c23d9:; /* --- block --- */
    /* 008c23d9  mov eax, dword ptr [esp + 0xc] */
    c->eax = (uint32_t)(MR32(c->esp+0xcu));
    /* 008c23dd  mov ecx, dword ptr [esp + 8] */
    c->ecx = (uint32_t)(MR32(c->esp+0x8u));
    /* 008c23e1  dec eax */
    { uint32_t _a=c->eax,_r=_a-1; uint32_t _cf=c->cf; FLAGS_SUB_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; c->eax = (uint32_t)(_r); }
    /* 008c23e2  mov dword ptr [ecx], ebx */
    MR32(c->ecx) = (c->ebx);
    /* 008c23e4  mov dword ptr [ecx + 4], ebx */
    MR32(c->ecx+0x4u) = (c->ebx);
    /* 008c23e7  cmp eax, 7 */
    { uint32_t _a=c->eax,_b=0x7u,_r=_a-_b; FLAGS_SUB_M(_a,_b,_r,32,0x3fu); }
    /* 008c23ea  ja 0x8c2491 */
    if(CC_A) goto L_008c2491;
    goto L_008c23f0;
L_008c23f0:; /* --- block --- */
    /* 008c23f0  push esi */
    PUSH32(c->esi);
    /* 008c23f1  mov esi, dword ptr [esp + 0x18] */
    c->esi = (uint32_t)(MR32(c->esp+0x18u));
    /* 008c23f5  push edi */
    PUSH32(c->edi);
    /* 008c23f6  mov edi, dword ptr [esp + 0x18] */
    c->edi = (uint32_t)(MR32(c->esp+0x18u));
    /* 008c23fa  jmp dword ptr [eax*4 + 0x8c2496] */
    switch (c->eax) {   /* jump table 0x8c2496 */
    case 0u: if (MR32(0x8c2496u) == 0x8c2481u) goto L_008c2481; break;
    case 1u: if (MR32(0x8c249au) == 0x8c246cu) goto L_008c246c; break;
    case 2u: if (MR32(0x8c249eu) == 0x8c2457u) goto L_008c2457; break;
    case 3u: if (MR32(0x8c24a2u) == 0x8c2442u) goto L_008c2442; break;
    case 4u: if (MR32(0x8c24a6u) == 0x8c2434u) goto L_008c2434; break;
    case 5u: if (MR32(0x8c24aau) == 0x8c2423u) goto L_008c2423; break;
    case 6u: if (MR32(0x8c24aeu) == 0x8c2412u) goto L_008c2412; break;
    case 7u: if (MR32(0x8c24b2u) == 0x8c2401u) goto L_008c2401; break;
    }
    DISPATCH_TAIL(c, MR32(c->eax*4+0x8c2496u));   /* indirect tail call */
L_008c2401:; /* --- block --- */
    /* 008c2401  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2403  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2407  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2408  shl eax, 0x18 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c240b  mov dword ptr [ecx], ebx */
    MR32(c->ecx) = (c->ebx);
    /* 008c240d  mov dword ptr [ecx + 4], eax */
    MR32(c->ecx+0x4u) = (c->eax);
    /* 008c2410  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2412  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2414  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2418  or dword ptr [ecx], ebx */
    { uint32_t _r=(MR32(c->ecx)) | (c->ebx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c241a  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c241b  shl eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c241e  or dword ptr [ecx + 4], eax */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2421  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2423  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2425  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2429  or dword ptr [ecx], ebx */
    { uint32_t _r=(MR32(c->ecx)) | (c->ebx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c242b  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c242c  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c242f  or dword ptr [ecx + 4], eax */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2432  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2434  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2436  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c243a  or dword ptr [ecx], ebx */
    { uint32_t _r=(MR32(c->ecx)) | (c->ebx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c243c  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c243d  or dword ptr [ecx + 4], eax */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2440  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2442  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2444  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2448  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2449  shld edx, eax, 0x18 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c244d  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2450  shl eax, 0x18 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2453  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c2455  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2457  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2459  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c245d  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c245e  shld edx, eax, 0x10 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2462  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2465  shl eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2468  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c246a  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c246c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c246e  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2472  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2473  shld edx, eax, 8 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2477  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c247a  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c247d  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c247f  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2481  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2483  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2487  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2488  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c248a  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x01u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c248d  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c248f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c2490  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c2491  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c2492  ret 0x10 */
    POP32(c->eip); c->esp += 16u; return;
L_008c2412:; /* --- block --- */
    /* 008c2412  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2414  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2418  or dword ptr [ecx], ebx */
    { uint32_t _r=(MR32(c->ecx)) | (c->ebx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c241a  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c241b  shl eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c241e  or dword ptr [ecx + 4], eax */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2421  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2423  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2425  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2429  or dword ptr [ecx], ebx */
    { uint32_t _r=(MR32(c->ecx)) | (c->ebx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c242b  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c242c  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c242f  or dword ptr [ecx + 4], eax */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2432  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2434  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2436  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c243a  or dword ptr [ecx], ebx */
    { uint32_t _r=(MR32(c->ecx)) | (c->ebx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c243c  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c243d  or dword ptr [ecx + 4], eax */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2440  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2442  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2444  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2448  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2449  shld edx, eax, 0x18 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c244d  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2450  shl eax, 0x18 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2453  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c2455  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2457  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2459  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c245d  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c245e  shld edx, eax, 0x10 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2462  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2465  shl eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2468  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c246a  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c246c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c246e  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2472  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2473  shld edx, eax, 8 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2477  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c247a  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c247d  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c247f  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2481  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2483  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2487  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2488  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c248a  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x01u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c248d  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c248f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c2490  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c2491  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c2492  ret 0x10 */
    POP32(c->eip); c->esp += 16u; return;
L_008c2423:; /* --- block --- */
    /* 008c2423  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2425  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2429  or dword ptr [ecx], ebx */
    { uint32_t _r=(MR32(c->ecx)) | (c->ebx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c242b  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c242c  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c242f  or dword ptr [ecx + 4], eax */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2432  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2434  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2436  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c243a  or dword ptr [ecx], ebx */
    { uint32_t _r=(MR32(c->ecx)) | (c->ebx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c243c  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c243d  or dword ptr [ecx + 4], eax */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2440  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2442  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2444  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2448  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2449  shld edx, eax, 0x18 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c244d  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2450  shl eax, 0x18 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2453  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c2455  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2457  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2459  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c245d  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c245e  shld edx, eax, 0x10 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2462  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2465  shl eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2468  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c246a  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c246c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c246e  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2472  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2473  shld edx, eax, 8 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2477  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c247a  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c247d  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c247f  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2481  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2483  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2487  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2488  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c248a  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x01u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c248d  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c248f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c2490  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c2491  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c2492  ret 0x10 */
    POP32(c->eip); c->esp += 16u; return;
L_008c2434:; /* --- block --- */
    /* 008c2434  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2436  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c243a  or dword ptr [ecx], ebx */
    { uint32_t _r=(MR32(c->ecx)) | (c->ebx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c243c  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c243d  or dword ptr [ecx + 4], eax */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2440  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2442  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2444  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2448  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2449  shld edx, eax, 0x18 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c244d  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2450  shl eax, 0x18 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2453  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c2455  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2457  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2459  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c245d  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c245e  shld edx, eax, 0x10 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2462  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2465  shl eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2468  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c246a  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c246c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c246e  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2472  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2473  shld edx, eax, 8 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2477  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c247a  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c247d  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c247f  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2481  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2483  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2487  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2488  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c248a  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x01u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c248d  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c248f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c2490  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c2491  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c2492  ret 0x10 */
    POP32(c->eip); c->esp += 16u; return;
L_008c2442:; /* --- block --- */
    /* 008c2442  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2444  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2448  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2449  shld edx, eax, 0x18 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x18u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c244d  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2450  shl eax, 0x18 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x18u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2453  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c2455  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2457  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2459  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c245d  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c245e  shld edx, eax, 0x10 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2462  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2465  shl eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2468  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c246a  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c246c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c246e  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2472  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2473  shld edx, eax, 8 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2477  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c247a  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c247d  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c247f  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2481  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2483  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2487  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2488  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c248a  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x01u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c248d  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c248f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c2490  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c2491  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c2492  ret 0x10 */
    POP32(c->eip); c->esp += 16u; return;
L_008c2457:; /* --- block --- */
    /* 008c2457  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2459  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c245d  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c245e  shld edx, eax, 0x10 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x10u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2462  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c2465  shl eax, 0x10 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x10u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c2468  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c246a  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c246c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c246e  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2472  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2473  shld edx, eax, 8 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2477  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c247a  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c247d  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c247f  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2481  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2483  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2487  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2488  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c248a  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x01u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c248d  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c248f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c2490  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c2491  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c2492  ret 0x10 */
    POP32(c->eip); c->esp += 16u; return;
L_008c246c:; /* --- block --- */
    /* 008c246c  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c246e  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2472  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2473  shld edx, eax, 8 */
    { uint32_t _d=c->edx, _v=c->eax, _s=(0x8u)&31u; if(_s){ uint32_t _r=(_d << _s) | (_v >> (32u-_s)); FLAGS_LOG_M(_r,32,0x00u); c->cf=((_d >> (32u-_s))&1u); c->edx = (uint32_t)(_r); } }
    /* 008c2477  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c247a  shl eax, 8 */
    { uint32_t _v=c->eax & 0xffffffffu, _s=(0x8u)&31u; if(_s){ uint32_t _cf=((_v >> (32u - _s)) & 1u); uint32_t _r=_v << _s; uint32_t _rm=_r & 0xffffffffu; SETZSP_M(_rm,32,0x00u); c->cf=_cf & 1u; c->of=(((_rm >> (31u)) & 1u) ^ (_cf & 1u)); c->af=0; c->eax = (uint32_t)(_rm); } }
    /* 008c247d  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c247f  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x00u|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c2481  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2483  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2487  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2488  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c248a  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x01u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c248d  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c248f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c2490  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c2491  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c2492  ret 0x10 */
    POP32(c->eip); c->esp += 16u; return;
L_008c2481:; /* --- block --- */
    /* 008c2481  mov eax, dword ptr [esi] */
    c->eax = (uint32_t)(MR32(c->esi));
    /* 008c2483  movzx eax, byte ptr [eax + edi] */
    c->eax = (uint32_t)((uint32_t)(MR8(c->eax+c->edi)));
    /* 008c2487  cdq  */
    c->edx = (uint32_t)((int32_t)c->eax >> 31);
    /* 008c2488  or dword ptr [ecx], eax */
    { uint32_t _r=(MR32(c->ecx)) | (c->eax); FLAGS_LOG_M(_r,32,0x00u); MR32(c->ecx) = (_r); }
    /* 008c248a  or dword ptr [ecx + 4], edx */
    { uint32_t _r=(MR32(c->ecx+0x4u)) | (c->edx); FLAGS_LOG_M(_r,32,0x01u); MR32(c->ecx+0x4u) = (_r); }
    /* 008c248d  inc dword ptr [esi] */
    { uint32_t _a=MR32(c->esi),_r=_a+1; uint32_t _cf=c->cf; FLAGS_ADD_M(_a,1u,_r,32,0x3fu|F_CF); c->cf=_cf; MR32(c->esi) = (_r); }
    /* 008c248f  pop edi */
    { uint32_t _t; POP32(_t); c->edi = (uint32_t)(_t); }
    /* 008c2490  pop esi */
    { uint32_t _t; POP32(_t); c->esi = (uint32_t)(_t); }
    /* 008c2491  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c2492  ret 0x10 */
    POP32(c->eip); c->esp += 16u; return;
L_008c2491:; /* --- block --- */
    /* 008c2491  pop ebx */
    { uint32_t _t; POP32(_t); c->ebx = (uint32_t)(_t); }
    /* 008c2492  ret 0x10 */
    POP32(c->eip); c->esp += 16u; return;
}
