/* COM bridge: offers the guest COM objects with native implementations.
 * Guest object: [obj+0]=vtable.  vtable entry: 0xE0000000|(iface<<16)|method
 * All methods are stdcall, first argument 'this'.                       */
#include <time.h>
#include <stdatomic.h>
#include <unistd.h>
#include <sys/syscall.h>
#include "cpu.h"
#include "game.h"
#include "d3d9_tables.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "setting.h"      /* ENVC: getenv once per call site (per-draw paths) */


void mem_commit(uint32_t,uint32_t);
void guest_backtrace(CPU*,int);
void dispatch_indirect(CPU*,uint32_t);
static int g_verbose = -1;
static int VB(void){ if(g_verbose<0) g_verbose = ENVC("VERBOSE")?1:0; return g_verbose; }
/* Metal bridge (metal.m) - inert when absent */
int  metal_available(void);
void metal_set_clear_color(unsigned argb);
void metal_present(void);
long metal_frames(void);
long metal_tris(void);
long metal_frames_dropped(void);
long metal_tex_created(void);
long metal_tex_uploaded(void);
void metal_begin_frame(void);
#include "gfx.h"
#include "vsemu.h"
#ifdef __wasm__
/* The browser renderer takes WGSL instead of MSL. */
#include "web/wgsl.h"
#define SHADER_TEXT_CAP (256*1024)
#else
#define SHADER_TEXT_CAP (16384)
#endif
#include "widescreen.h"
#include "enhance.h"

/* COM dispatch compares the method NAME: a run has 144 MILLION com_calls
 * and each one did dozens of strcmps in an if-else chain (in the profile
 * strcmp+_platform_strcmp was 3.6% of the guest thread, com_call itself
 * 9.3%).  The name is already fixed by the (interface, slot) pair; but
 * instead of rewriting the whole chain, make the comparison CHEAP: almost
 * all mismatches are rejected on the first character, so skip the call. */
#define NMEQ(nmv_, lit_) ((nmv_)[0] == (lit_)[0] && !strcmp((nmv_), (lit_)))
unsigned metal_create_texture(unsigned w, unsigned h, unsigned levels, unsigned d3dfmt);
unsigned metal_create_texture_ex(unsigned w, unsigned h, unsigned levels,
                                 unsigned d3dfmt, unsigned is_rt);
void     metal_set_render_target(unsigned texid);
void     metal_clear_target(unsigned argb);
void     metal_set_blend(unsigned key, float alpha_ref);
void     metal_upload_texture(unsigned id_, unsigned level, const void *data,
                              unsigned pitch, unsigned w, unsigned h, unsigned d3dfmt);
unsigned metal_level_pitch(unsigned w, unsigned level, unsigned d3dfmt);
unsigned metal_level_rows(unsigned h, unsigned level, unsigned d3dfmt);
#include "texrep.h"     /* optional texture packs; inert unless configured */
void     metal_fill_mouse(unsigned char *dst, unsigned n);
void     metal_get_cursor(int *x, int *y);
#define NEL(a) ((unsigned)(sizeof(a)/sizeof(*(a))))

#define COM_MAGIC 0xE0000000u
/* v12na: COM objects and Lock buffers come from two internal guest heaps
 * (heap.c) and are freed on the last Release.  NFSU2_HEAP=bump keeps the old
 * bump arenas below (nothing is ever reused there). */
uint32_t gheap_alloc_c(CPU *c, int heap, uint32_t n, int zero);
void     gheap_free_c(CPU *c, int heap, uint32_t p);
int      gheap_bump(void);
int      gheap_check_block(CPU *c, uint32_t p, const char *what);
extern int g_gh_com, g_gh_gbuf;
static CPU *g_com_cpu;                   /* com_call's CPU: call sites for heap stats/checks */
static uint64_t g_com_bytes = 0, g_gbuf_bytes = 0;   /* live, heap mode */
#define COM_BASE  0x30000000u
#define COM_MAX   0x34000000u
static uint32_t com_ptr = COM_BASE;
/* (card t_060d786d) O MAPA DE ARENAS NAO PODE SOBREPOR -- medido, nao deduzido.
 *
 * Um watchpoint de HARDWARE (gdb, `watch *(int*)(g_mem+0x4606a7a0)`, com a
 * pagina commitada por WATCHPRE=) disparou no instante exato em que o campo
 * `next` do no' da _List do RendDX9 deixou de ser o sentinela e virou
 * 0xffa49987.  A pilha host nomeou o escritor:
 *
 *   com_d3dxtex_set_png  <- win32_call (D3DXCreateTextureFromFileInMemory)
 *     <- dispatch_indirect <- sub_7021703c <- sub_701e4537 <- sub_7018a48d
 *
 * e o valor escrito e' um PIXEL ARGB (0xffa49987 = alfa ff, a4 99 87 tan;
 * 0xff8e3434 = um marrom) do PNG decodificado.  Ou seja: o buffer de textura
 * caia em cima do heap do guest.
 *
 * Por que: gbuf subia de 0x38000000 ate 0x60000000 e o heap, quando a
 * primeira arena (0x10000000..0x2F000000, 496 MB) enche, continua em
 * 0x40000000..0x6D000000 (bfh_stubs.c BFH_HEAP2_*).  Com o cliente ja' em
 * 0x460xxxxx (repost de tela: o level passa de 495 MB), o bf_malloc entregou
 * 0x460507e0 e 0x4606a7a0 como NOS DA LISTA e o D3DX escreveu o PNG por cima
 * deles (o dump dos dois nos no processo congelado mostra a pagina inteira
 * preenchida com o mesmo pixel).  A caminhada find() do teardown
 * (0x1001777a) nunca mais achou o sentinela -> laco sem chamada -> congelou.
 *
 * Agora as faixas sao disjuntas por construcao:
 *   COM   0x30000000..0x34000000  ( 64 MB)
 *   GBUF  0x34000000..0x50000000  (448 MB; medido: ~224 MB em uso no repost)
 *   heap2 0x50000000..0x6D000000  (464 MB; medido: ~131 MB em uso)
 * heap1 0x10000000..0x2F000000 continua sendo a primeira (496 MB).
 * _Static_assert abaixo impede que uma proxima edicao recoloque a sobreposicao. */
#define GBUF_BASE 0x34000000u
#define GBUF_MAX  0x50000000u
#define HEAP2_BASE_MIN 0x50000000u   /* deve casar com BFH_HEAP2_BASE (bfh_stubs.c) */
_Static_assert(GBUF_MAX <= HEAP2_BASE_MIN,
               "GBUF_MAX entrou na faixa do heap2 do guest: os buffers de textura "
               "vão escrever por cima dos nos da lista do RendDX9 (card t_060d786d)");
static uint32_t gbuf_ptr = GBUF_BASE;
static uint32_t com_alloc(uint32_t n){
    n=(n+15)&~15u;
    if (!gheap_bump()){ uint32_t p = gheap_alloc_c(g_com_cpu, g_gh_com, n, 1); if (p) g_com_bytes += n; return p; }
    if (com_ptr+n > COM_MAX) return 0;
    uint32_t p=com_ptr; com_ptr+=n; mem_commit(p,n); memset(g_mem+p,0,n); return p;
}
static void com_free(uint32_t p, uint32_t n){
    if (!p || gheap_bump()) return;
    gheap_free_c(g_com_cpu, g_gh_com, p); g_com_bytes -= (n + 15u) & ~15u;
}
/* guest-side general allocator (for Lock etc.) -- faixas definidas no bloco do
 * card t_060d786d, acima, junto com COM_BASE: GBUF 0x34000000..0x50000000. */
/* Lock buffers get a little slack past the computed size: the bump arena
 * used to commit 1 MB extra after each buffer because some paths wrote a
 * bit beyond it.  Under NFSU2_HEAPCHECK there is no slack, so the tail canary
 * reports such writes (checked at Unlock). */
static uint32_t gbuf_slack(void){
    static int s = -1;
    if (s < 0){ const char *e = getenv("NFSU2_HEAPCHECK"); s = (e && *e && *e != '0') ? 0 : 256; }
    return (uint32_t)s;
}
static uint32_t gbuf_alloc(uint32_t n){
    if (!gheap_bump()){
        uint32_t p = gheap_alloc_c(g_com_cpu, g_gh_gbuf, n + gbuf_slack(), 1);
        if (p) g_gbuf_bytes += n + gbuf_slack();
        return p; }
    /* (card t_060d786d) prova de mapa: a primeira alocacao imprime as faixas e
     * um aviso quando o gbuf passa de 80% da janela (se ele chegar ao fim, o
     * png deixa de ser decodificado em vez de escrever por cima do heap). */
    { static int said = 0;
      if (!said){ said = 1;
          fprintf(stderr, "[arena] COM 0x%08x..0x%08x GBUF 0x%08x..0x%08x (heap2 do guest "
                          "comeca em 0x%08x: sem sobreposicao)\n",
                  COM_BASE, COM_MAX, GBUF_BASE, GBUF_MAX, HEAP2_BASE_MIN); } }
    n=(n+63)&~63u;
    if (gbuf_ptr+n > GBUF_MAX) return 0;
    { static int hi = 0;
      if (!hi && (gbuf_ptr - GBUF_BASE) + n > (GBUF_MAX - GBUF_BASE) / 5u * 4u){
          hi = 1;
          fprintf(stderr, "[arena] gbuf a 80%% da janela: 0x%08x de 0x%08x usados (base %08x)\n",
                  (gbuf_ptr - GBUF_BASE) + n, GBUF_MAX - GBUF_BASE, GBUF_BASE); } }
    uint32_t p=gbuf_ptr; gbuf_ptr+=n;
    /* Each buffer commits its FULL size + a safety margin.  Some game
     * paths (high texture/LOD settings) write a little more than we
     * compute; what followed was not committed, so it crashed
     * (measured: 0x38098000).  The margin removes this class of crash;
     * mmap is lazy, so no physical memory is spent. */
    mem_commit(p, n + (1u<<20));
    return p;
}
/* guest scratch memory for runtime/dinput_pad.c (callback structs) */
uint32_t com_scratch(uint32_t n){ return gbuf_alloc(n); }
/* runtime/dinput_pad.c: the DirectInput gamepad (device kind 3) */
int      dipad_guid(uint32_t guid);
void     dipad_created(uint32_t dev, uint32_t guid);
int      dipad_enum(CPU *c, uint32_t devtype, uint32_t cb, uint32_t ref, uint32_t flags);
uint32_t dipad_call(CPU *c, uint32_t self, const char *nm, int nargs, const uint32_t *args);
/* ... and its force-feedback effects (IDirectInputEffect) */
uint32_t dipad_effect_call(CPU *c, uint32_t self, const char *nm, int nargs, const uint32_t *args);
void     dipad_effect_free(uint32_t obj);
/* runtime/dinput_kbd.c: the DirectInput keyboard (device kind 1) */
void     dikbd_created(uint32_t dev);
uint32_t dikbd_call(CPU *c, uint32_t self, const char *nm, int nargs, const uint32_t *args);
void     dikbd_report(void);
uint32_t gheap_usize(uint32_t p);
static void gbuf_free(uint32_t p){
    if (!p || gheap_bump()) return;
    uint32_t n = gheap_usize(p);
    gheap_free_c(g_com_cpu, g_gh_gbuf, p); g_gbuf_bytes -= n;
}
/* A Lock whose buffer the guest heap cannot give (the window full): the game
 * checks no Lock's result (0x5CE170's LockRect, the vertex buffer lockers'
 * Lock at 0x5CC280: they write at the pointer at once), and with a pointer
 * of 0 it wrote megabytes of texels and vertices at guest address 0 and up.
 * It gets the scratch area instead (heap.c gheap_scratch), D3D_OK as before;
 * nothing keeps the buffer, so the next Lock tries the heap again.  A
 * texture level locked there is uploaded from it at UnlockRect if no other
 * Lock took the area meanwhile (g_scr_slot). */
uint32_t gheap_scratch(int lock, uint32_t n);
static uint32_t g_scr_slot;                    /* the texture level (its slot) whose texels are in the scratch area */
static uint64_t g_scr_locks;
static uint32_t lock_scratch(uint32_t need, const char *what){
    uint32_t p = gheap_scratch(1, need);
    g_scr_locks++; g_scr_slot = 0;
    if (g_scr_locks <= 8 || !(g_scr_locks & 255))
        fprintf(stderr, "[com] no memory for a %s's Lock buffer of %u bytes: %s (%llu times)\n", what, need,
                p ? "the scratch area instead" : "too big for the scratch area, pointer 0", (unsigned long long)g_scr_locks);
    return p;
}

typedef struct { const char *name; const Method *m; unsigned n; } Iface;
static const Iface g_if[] = {
    {"?",              0,         0},
    {"IDirect3D9",       M_D3D9,    NEL(M_D3D9)},
    {"IDirect3DDevice9", M_DEVICE,  NEL(M_DEVICE)},
    {"IDirect3DTexture9",M_TEXTURE, NEL(M_TEXTURE)},
    {"IDirect3DVertexBuffer9", M_VBUF, NEL(M_VBUF)},
    {"IDirect3DIndexBuffer9",  M_IBUF, NEL(M_IBUF)},
    {"IDirect3DSurface9",      M_SURFACE, NEL(M_SURFACE)},
    {"IDirect3DSimple",        M_SIMPLE,  NEL(M_SIMPLE)},
    {"IDirect3DVertexShader9",   M_VSHADER,    NEL(M_VSHADER)},
    {"IDirect3DVertexDeclaration9", M_VDECL,   NEL(M_VDECL)},
    {"IDirect3DStateBlock9",     M_STATEBLOCK, NEL(M_STATEBLOCK)},
    {"IDirect3DSwapChain9",      M_SWAPCHAIN,  NEL(M_SWAPCHAIN)},
    {"IDirect3DQuery9",          M_QUERY,      NEL(M_QUERY)},
    {"IDirectInput8",            M_DI8,        NEL(M_DI8)},
    {"IDirectInputDevice8",      M_DIDEV,      NEL(M_DIDEV)},
    {"IDirectSound",             M_DS,         NEL(M_DS)},
    {"IDirectSoundBuffer",       M_DSBUF,      NEL(M_DSBUF)},
    {"IDirectInputEffect",       M_DIEFF,      NEL(M_DIEFF)},
    {"IRdxServiceLocator",       M_SVC,        NEL(M_SVC)},
    {"IRdxServiceStub",          M_STUB,       NEL(M_STUB)},
    {"IDxDiagProvider",          M_DXDIAG,     NEL(M_DXDIAG)},
    {"IDxDiagContainer",         M_DXDIAGC,    NEL(M_DXDIAGC)},
    {"ID3DXBuffer",              M_D3DXBUF,    NEL(M_D3DXBUF)},
    {"ID3DXEffect",              M_D3DXEFFECT, NEL(M_D3DXEFFECT)},
    {"ID3DXEffectCompiler",      M_D3DXEFFCOMP, NEL(M_D3DXEFFCOMP)},
    {"ID3DXEffectPool",          M_EFFPOOL,    NEL(M_EFFPOOL)},
    {"ID3DXLine",                M_D3DXLINE,   NEL(M_D3DXLINE)},
    {"ID3DXFont",                M_D3DXFONT,   NEL(M_D3DXFONT)},
    {"ID3DXMesh",                M_D3DXMESH,   NEL(M_D3DXMESH)},
};
enum { IF_D3D9=1, IF_DEV, IF_TEX, IF_VB, IF_IB, IF_SURF, IF_SIMPLE,
       IF_VSHADER, IF_VDECL, IF_STATEBLOCK, IF_SWAPCHAIN, IF_QUERY,
       IF_DI8, IF_DIDEV, IF_DS, IF_DSBUF, IF_DIEFF, IF_SVC, IF_STUB,
       IF_DXDIAG, IF_DXDIAGC, IF_D3DXBUF, IF_D3DXEFFECT, IF_D3DXEFFCOMP,
       IF_EFFPOOL, IF_D3DXLINE, IF_D3DXFONT, IF_D3DXMESH };

static uint64_t g_com_new_n[NEL(g_if)];   /* per interface: objects created */
static uint64_t g_com_del_n[NEL(g_if)];   /* ... and destroyed (last Release) */
/* --- COM object lifetime (v12na) --------------------------------------------
 * Every object carries a 16-byte header in front of it, in the same block:
 * reference count, flags, parent (surfaces of a texture), interface.  The
 * vtable is shared per interface, so "obj+0 == that vtable" identifies one
 * of our objects.  Semantics follow D3D9: Create* and Get* hand out a
 * reference, the device holds one on every bound resource (SetTexture,
 * SetStreamSource, SetIndices, SetRenderTarget, SetDepthStencilSurface) and
 * state blocks on the resources they record; a texture's surfaces share the
 * texture's count; device-owned objects (back buffer, implicit depth
 * surface, device, swap chain) are never destroyed.  On the last Release
 * the object, its Lock buffers and its Metal texture are freed (metal.m
 * delays the Metal side until no recorded frame can use it).
 * NFSU2_COMFREE=0 (escape hatch): counts are kept but nothing is destroyed. */
#define CH_REF(o)    MR32((o) - 16u)
#define CH_FLAGS(o)  MR32((o) - 12u)
#define CH_PARENT(o) MR32((o) - 8u)
#define CH_IFACE(o)  MR32((o) - 4u)
#define CF_CUBE   1u      /* cube texture */
#define CF_DEVICE 2u      /* owned by the device: Release never destroys it */
#define CF_CHILD  4u      /* surface of a texture: AddRef/Release go to the parent */
#define CF_DEAD   8u
static uint32_t g_vtab[NEL(g_if)];
static uint64_t g_com_live = 0, g_com_overrel = 0, g_com_bad = 0;
int com_frees(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("NFSU2_COMFREE"); v = !(e && *e == '0'); }
    return v;
}
static uint32_t com_new(uint32_t iface, uint32_t extra){
    unsigned n = g_if[iface].n;
    g_com_new_n[iface]++;
    uint32_t vt = g_vtab[iface];
    if (!vt){
        vt = com_alloc(n*4u);
        for (unsigned i=0;i<n;i++) MR32(vt+4u*i) = COM_MAGIC | (iface<<16) | i;
        g_vtab[iface] = vt;
    }
    uint32_t blk = com_alloc(16u+4u+extra);
    if (!blk) return 0;
    uint32_t obj = blk + 16u;
    CH_REF(obj) = 1; CH_FLAGS(obj) = 0; CH_PARENT(obj) = 0; CH_IFACE(obj) = iface | (extra << 16);
    g_com_live++;
    if (ENVC("NFSU2_COMLOG"))                         /* test-only: lifetime trace */
        fprintf(stderr, "[com] create %s 0x%08x (caller 0x%08x)\n", g_if[iface].name, obj, g_com_cpu ? g_com_cpu->eip : 0u);
    /* ZERO the extra area.  Object fields (size, format, texture id,
     * cube face index...) are always read assuming "0 = not set";
     * if com_alloc does not return fresh memory, garbage is read. */
    for (uint32_t q = 0; q < 4u + extra; q += 4u) MR32(obj + q) = 0u;
    MR32(obj) = vt;
    return obj;
}

/* dinput_pad.c CreateEffect: a new IDirectInputEffect (16 bytes of its own) */
uint32_t com_new_dieffect(void){ return com_new(IF_DIEFF, 16u); }
/* card F4: a DirectInput device object for bfh_input.c's contract selftest
 * (same allocation the CreateDevice path uses). */
uint32_t com_new_didev(void){ return com_new(IF_DIDEV, 128u); }

/* --- ID3DXBuffer (d3dx9_29) ------------------------------------------------
 * D3DX9 API objects are COM objects like the D3D9 ones: the buffer the
 * renderer gets back from D3DXAssembleShader has to be a real object with
 * GetBufferPointer at slot 0xc, because the lifted code does
 * `mov eax,[ppShader]; mov ecx,[eax] ; call [ecx+0xc]` and a NULL there is a
 * call through address 0 (host SIGSEGV addr=nil).  obj+4 = guest pointer to
 * the payload, obj+8 = its size in bytes. */
uint32_t com_d3dxbuf_new(const void *src, uint32_t len){
    uint32_t o = com_new(IF_D3DXBUF, 8u);
    if (!o) return 0;
    CH_FLAGS(o) |= CF_DEVICE;                 /* kept: callers hold it, never freed */
    uint32_t p = 0;
    if (len){
        p = com_scratch(len + 1u);
        if (!p) return 0;
        if (src) memcpy(g_mem + p, src, len);
        MR8(p + len) = 0;
    }
    MR32(o + 4u) = p;                          /* GetBufferPointer */
    MR32(o + 8u) = len;                        /* GetBufferSize    */
    return o;
}

/* --- ID3DXEffect / ID3DXEffectCompiler / ID3DXEffectPool (d3dx9_29) --------
 * The lifted renderer compiles the .fx programs of mods/<mod>/Shaders with
 * D3DXCreateEffect and then drives the object it gets back: in sub_70059a7d it
 * reads the source out of an ID3DXBuffer, calls D3DXCreateEffect(device, src,
 * len, NULL, NULL, flags, pool, &effect, &errors) and then requires BOTH of
 *
 *     effect->FindNextValidTechnique(NULL, &data)   slot 61 (0xf4)
 *     effect->OnLostDevice()                        slot 69 (0x114)
 *     ... and data != 0,   effect != 0              <- the success test
 *
 * before it stores the effect (0x1005bd03..0x1005bd14 of the lift).  An
 * unimplemented D3DXCreateEffect left *ppEffect = 0, so the very next
 * `mov ecx,[eax]` was a call through NULL -- the 5 [nullobj] of the gate.
 *
 * THE VTABLE IS THE REAL ONE (see d3d9_tables.h): 79 slots, IUnknown +
 * ID3DXBaseEffect(54) + ID3DXEffect(22), the layout of d3dx9_29.dll's own
 * 0x413eb0 table.  There is no HLSL compiler in this runtime, so the object
 * is a valid, inert effect: it reports one technique with one pass, hands out
 * STABLE non-NULL handles for every name it is asked about (a handle is a
 * guest record holding the name, so a caller that binds
 * GetParameterByName("WorldViewProj") once and compares it later keeps
 * working), and every Set* is accepted.  What it does not do is apply state
 * to the device -- that needs the compiled program, and is the next step.
 *
 * Guest layout (extra = 64 bytes):
 *   +4  device            +8  current technique handle
 *   +12 current pass      +16 Begin depth        +20 passes (1)
 *   +24 handle list       +28 handle count       +32 pool
 *   +36 source ptr        +40 source len         +44 create flags
 */
#define FX_DEV(o)     MR32((o) + 4u)
#define FX_TECH(o)    MR32((o) + 8u)
#define FX_PASS(o)    MR32((o) + 12u)
#define FX_DEPTH(o)   MR32((o) + 16u)
#define FX_PASSES(o)  MR32((o) + 20u)
#define FX_HDL(o)     MR32((o) + 24u)
#define FX_NHDL(o)    MR32((o) + 28u)
#define FX_POOL(o)    MR32((o) + 32u)
#define FX_SRC(o)     MR32((o) + 36u)
#define FX_LEN(o)     MR32((o) + 40u)
#define FX_FLAGS(o)   MR32((o) + 44u)
#define FX_MGR(o)     MR32((o) + 48u)     /* ID3DXEffectStateManager the renderer installs */
#define D3DERR_INVALIDCALL_ 0x8876086Cu
#define D3DERR_NOTFOUND_    0x88760866u

/* A D3DXHANDLE of this runtime: an 8-byte record with the name it was asked
 * for.  Never dereferenced by the caller (D3DX handles are opaque), but a
 * real guest address, so it survives being stored in the game's structures
 * and compared for identity.  Records live in the COM area and are kept for
 * the life of the process (an effect is never destroyed here). */
static uint32_t fx_handle(uint32_t self, const char *name){
    uint32_t h = FX_HDL(self);
    int guard = 0;
    while (h && guard++ < 4096){
        if (!strcmp((const char *)(g_mem + MR32(h + 4u)), name)) return h;
        h = MR32(h + 0u);
    }
    size_t n = strlen(name) + 1u;
    uint32_t rec = com_alloc(8u + (uint32_t)n);
    if (!rec) return 0;
    memcpy(g_mem + rec + 8u, name, n);
    MR32(rec + 4u) = rec + 8u;
    MR32(rec + 0u) = FX_HDL(self);
    FX_HDL(self) = rec;
    FX_NHDL(self)++;
    return rec;
}
/* the name behind a handle ("" for NULL/unknown) */
static unsigned long long g_scn_draws = 0, g_scn_verts = 0, g_scn_comp = 0;
static const char *fx_hname(uint32_t h){
    if (h < 0x1000u || !mem_is_committed(h + 7u)) return "";
    uint32_t s = MR32(h + 4u);
    if (s < 0x1000u || !mem_is_committed(s)) return "";
    return (const char *)(g_mem + s);
}
/* one technique, "Technique0", one pass, "Pass0"; index 0 only */
#define FX_TECH_NAME "Technique0"
#define FX_PASS_NAME "Pass0"
#define E_FAIL_FX   0x80004005u

/* ===================================================================== *
 * card t_08405ee6 — a TABELA DE PARAMETROS do efeito vem do proprio .fx.
 *
 * Medido: o QuadDrawer (hfe::geom::QuadDrawer) tem, em +0x1c..+0x50, os
 * D3DXHANDLEs dos parametros de "Shaders/PortedMenuShader" que ele mesmo
 * consulta por nome (matWORLD, matVIEW, ALPHABLEND, SRCBLEND, DESTBLEND,
 * ALPHATEST, ...).  Todos sao 0 -> o /Oy (sub_701f6c0b) monta ecx=0 e a
 * chamada virtual cai em 0.
 *
 * Eles sao 0 porque a enumeracao do efeito devolvia UM parametro inventado
 * ("param0"): GetParameter(NULL, 0) respondia "param0" e GetParameter(NULL, i>0)
 * respondia 0, entao a tabela nome->handles que o DiceEffect monta no load
 * ficava sem um unico nome real e todo GetParameterByName("matWORLD") caia em
 * "nao existe".
 *
 * Aqui a lista de nomes sai do FONTE que o proprio renderer entregou ao
 * D3DXCreateEffect (FX_SRC/FX_LEN, o mesmo buffer que fx_stage_from_source ja
 * varre para achar os samplers): declaracoes de nivel de arquivo, fora de
 * blocos (`technique`/`sampler_state`), sem prototipos/funcoes.  Nada e'
 * inventado: o nome e' o identificador declarado no shader.
 * ===================================================================== */
#define FXP_MAXE 192
#define FXP_MAXN 96
static struct fxp_e { uint32_t fx; int n; uint32_t nm[FXP_MAXN], sem[FXP_MAXN];
                      uint8_t cls[FXP_MAXN], typ[FXP_MAXN], rows[FXP_MAXN], cols[FXP_MAXN]; }
    g_fxp[FXP_MAXE];
static int g_fxp_n;

static int fxp_modifier(const char *t){
    static const char *const mods[] = { "uniform","static","const","extern","shared",
                                        "volatile","row_major","column_major", NULL };
    for (int i = 0; mods[i]; i++) if (!strcmp(t, mods[i])) return 1;
    return 0;
}
/* tipo do HLSL -> (class, type, rows, cols) do D3DX*_DESC; 0 = nao e' tipo */
static int fxp_type(const char *t, int *cls, int *typ, int *rows, int *cols){
    static const struct { const char *n; int cls, typ, rows, cols; } tab[] = {
        {"float",0,3,1,1},{"float1",0,3,1,1},{"int",0,2,1,1},{"int1",0,2,1,1},
        {"bool",0,1,1,1},{"bool1",0,1,1,1},{"double",0,3,1,1},
        {"float2",1,3,1,2},{"float3",1,3,1,3},{"float4",1,3,1,4},
        {"int2",1,2,1,2},{"int3",1,2,1,3},{"int4",1,2,1,4},
        {"bool2",1,1,1,2},{"bool3",1,1,1,3},{"bool4",1,1,1,4},
        {"half2",1,3,1,2},{"half3",1,3,1,3},{"half4",1,3,1,4},{"half",0,3,1,1},
        {"float1x1",2,3,1,1},{"float2x2",2,3,2,2},{"float3x3",2,3,3,3},{"float4x4",2,3,4,4},
        {"float2x3",2,3,2,3},{"float2x4",2,3,2,4},{"float3x2",2,3,3,2},
        {"float3x4",2,3,3,4},{"float4x2",2,3,4,2},{"float4x3",2,3,4,3},
        {"matrix",2,3,4,4},{"vector",1,3,1,4},{"string",4,4,1,1},
        {"texture",4,5,1,1},{"texture1D",4,6,1,1},{"texture2D",4,7,1,1},
        {"texture3D",4,8,1,1},{"textureCUBE",4,9,1,1},
        {"sampler",4,10,1,1},{"sampler1D",4,11,1,1},{"sampler2D",4,12,1,1},
        {"sampler3D",4,13,1,1},{"samplerCUBE",4,14,1,1},
        {"dword",0,19,1,1},{"uint",0,19,1,1},{"unsigned",0,19,1,1},{"long",0,2,1,1},
        {"byte",0,19,1,1},{"word",0,19,1,1},{"dword2",1,19,1,2},{"dword4",1,19,1,4},
        {NULL,0,0,0,0} };
    for (int i = 0; tab[i].n; i++)
        if (!strcmp(t, tab[i].n)){ *cls = tab[i].cls; *typ = tab[i].typ;
                                   *rows = tab[i].rows; *cols = tab[i].cols; return 1; }
    return 0;
}
static uint32_t fx_str_store(const char *s){
    size_t n; uint32_t p;
    if (!s || !*s) return 0;
    n = strlen(s) + 1u;
    p = com_alloc((uint32_t)n);
    if (p) memcpy(g_mem + p, s, n);
    return p;
}
static void fxp_add(int idx, const char *name, const char *sem, int cls, int typ, int rows, int cols){
    if (!name || !*name || strlen(name) > 62) return;
    if (idx < 0 || idx >= FXP_MAXE || g_fxp[idx].n >= FXP_MAXN) return;
    for (int i = 0; i < g_fxp[idx].n; i++)
        if (!strcmp((const char *)(g_mem + MR32(g_fxp[idx].nm[i] + 4u)), name)) return;
    g_fxp[idx].nm[g_fxp[idx].n] = fx_handle(g_fxp[idx].fx, name);
    g_fxp[idx].sem[g_fxp[idx].n] = fx_str_store(sem);
    g_fxp[idx].cls[g_fxp[idx].n] = (uint8_t)cls; g_fxp[idx].typ[g_fxp[idx].n] = (uint8_t)typ;
    g_fxp[idx].rows[g_fxp[idx].n] = (uint8_t)rows; g_fxp[idx].cols[g_fxp[idx].n] = (uint8_t)cols;
    g_fxp[idx].n++;
}
/* uma declaracao (texto entre ';' de nivel 0) */
static void fxp_take(int idx, const char *s, int n){
    char w[8][64]; int nw = 0, i = 0;
    const char *name; int cls = 0, typ = 3, rows = 1, cols = 1, p = 0;
    for (i = 0; i < n; i++) if (s[i] == '(') return;      /* funcao/prototipo */
    i = 0;
    while (i < n && nw < 8){
        int b, l;
        while (i < n && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) i++;
        if (i >= n) break;
        b = i;
        while (i < n && !(s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) i++;
        l = i - b; if (l > 62) l = 62;
        memcpy(w[nw], s + b, (size_t)l); w[nw][l] = 0; nw++;
    }
    while (p < nw && fxp_modifier(w[p])) p++;
    if (p >= nw) return;
    if (!fxp_type(w[p], &cls, &typ, &rows, &cols)) return;
    p++;
    if (p >= nw) return;
    { size_t nl = strlen(w[p]);            /* `texture texture0: TEXLAYER0` */
      while (nl && (w[p][nl-1] == ',' || w[p][nl-1] == ';')) nl--;
      if (nl && w[p][nl-1] == ':'){
          w[p][nl-1] = 0;                    /* o ':' colado no nome */
          if (p + 1 < nw && w[p+1][0] != ':'){
              size_t tl = strlen(w[p+1]);
              if (tl < 62){ memmove(w[p+1] + 1, w[p+1], tl + 1); w[p+1][0] = ':'; } } }
      else w[p][nl] = 0; }
    name = w[p];
    if (!*name) return;
    if (!strcmp(name, "if") || !strcmp(name, "return") || !strcmp(name, "else")) return;
    /* semantica: `tipo var :SEMANTICA` — e' o nome que o ENGINE usa
     * (QuadDrawer pede "ALPHABLEND"; o .fx declara `bool bAlphaBlend :ALPHABLEND`). */
    { char sem[64]; sem[0] = 0;
      if (p + 1 < nw){
          const char *t = w[p + 1];
          if (t[0] == ':'){ if (t[1]) { strncpy(sem, t + 1, 63); sem[63] = 0; }
                            else if (p + 2 < nw){ strncpy(sem, w[p + 2], 63); sem[63] = 0; } } }
      if (sem[0]){
          size_t sl = strlen(sem);
          while (sl && (sem[sl-1] == ',' || sem[sl-1] == ';')) sem[--sl] = 0; }
      fxp_add(idx, name, sem, cls, typ, rows, cols); }
}
static int fxp_parse(uint32_t self){
    uint32_t src = FX_SRC(self), len = FX_LEN(self), i;
    int idx; char stmt[192]; int sl = 0, depth = 0;
    for (idx = 0; idx < g_fxp_n; idx++) if (g_fxp[idx].fx == self) return idx;
    if (src < 0x1000u || !len || len > 0x40000u || !mem_is_committed(src)) return -1;
    if (g_fxp_n >= FXP_MAXE) return -1;
    idx = g_fxp_n++;
    g_fxp[idx].fx = self; g_fxp[idx].n = 0;
    for (i = 0; i < len; i++){
        unsigned char ch = g_mem[src + i];
        if (ch == '/' && i + 1u < len && g_mem[src + i + 1u] == '/'){ while (i < len && g_mem[src + i] != '\n') i++; sl = 0; continue; }
        if (ch == '/' && i + 1u < len && g_mem[src + i + 1u] == '*'){ i += 2u; while (i + 1u < len && !(g_mem[src+i] == '*' && g_mem[src+i+1u] == '/')) i++; i++; continue; }
        if (ch == '"'){ i++; while (i < len && g_mem[src + i] != '"') i++; continue; }
        if (ch == '#'){ while (i < len && g_mem[src + i] != '\n') i++; continue; }
        if (ch == '{'){ if (depth == 0) fxp_take(idx, stmt, sl);   /* `sampler s = sampler_state` */
                        depth++; sl = 0; continue; }
        if (ch == '}'){ if (depth > 0) depth--; sl = 0; continue; }
        if (depth > 0) continue;
        if (ch == ';'){ fxp_take(idx, stmt, sl); sl = 0; continue; }
        if (sl < (int)sizeof stmt - 1) stmt[sl++] = (char)ch; else sl = 0;
    }
    return idx;
}
static uint32_t fx_param_at(uint32_t self, uint32_t i){
    int idx = fxp_parse(self);
    if (idx < 0 || i >= (uint32_t)g_fxp[idx].n) return 0;
    return g_fxp[idx].nm[i];
}
static int fx_param_find(uint32_t self, uint32_t h, uint32_t *sem, int *cls, int *typ,
                         int *rows, int *cols){
    int idx = fxp_parse(self);
    if (idx < 0 || !h) return 0;
    for (int i = 0; i < g_fxp[idx].n; i++)
        if (g_fxp[idx].nm[i] == h){
            if (sem) *sem = g_fxp[idx].sem[i];
            if (cls) *cls = g_fxp[idx].cls[i];
            if (typ) *typ = g_fxp[idx].typ[i];
            if (rows) *rows = g_fxp[idx].rows[i];
            if (cols) *cols = g_fxp[idx].cols[i];
            return 1;
        }
    return 0;
}

/* The descriptions: D3DXEFFECT_DESC { Creator, Parameters, Techniques,
 * Functions } and D3DXTECHNIQUE_DESC { Creator, Name, Annotations, Passes }
 * and D3DXPASS_DESC { Name, Annotations, pVSFunction, pPSFunction } are four
 * dwords each; D3DXFUNCTION_DESC is three and D3DXPARAMETER_DESC is ten.  Only
 * what the caller allocated is written - a desc is always full of pointers and
 * counts that a caller READS. */
static void fx_zero(uint32_t p, uint32_t words){
    if (!p) return;
    mem_commit(p, words * 4u);
    for (uint32_t i = 0; i < words; i++) MR32(p + 4u*i) = 0;
}
static uint32_t A(CPU *c, int i);       /* com.c's argument reader, defined below */
/* One place where a texture reaches the device state (R32).  Both the real
 * IDirect3DDevice9::SetTexture and the effect pass state (ID3DXEffect::SetTexture
 * + BeginPass/CommitChanges) go through it, so g_raw_tex / g_bind_tex /
 * g_tex_stage / g_cur_tex and the counters cannot disagree. */
static void dev_bind_texture(uint32_t stage, uint32_t tex, uint32_t site,
                             uint32_t from_fx, const char *pname);

/* ---- ID3DXEffect pass state -> device (card t_65d3172d) -------------------
 * Measured (R32, 90 s of front end): the renderer issues 19 549
 * ID3DXEffect::SetTexture, 17 239 BeginPass and 18 394 CommitChanges, while
 * the DEVICE receives zero SetTexture / SetRenderState / SetVertexShader /
 * SetFVF -- every draw ran with no state at all.  Material state never goes
 * to the device directly: it is handed to the effect, and the effect's pass
 * is supposed to apply it.  So the effect object keeps the parameters it is
 * given and applies them when a pass becomes current.                        */
#define FX_TEX_SLOTS 256
static struct { uint32_t fx, param, tex; int stage; } g_fxtex[FX_TEX_SLOTS];
static int g_fxtex_n = 0;
static int g_fxtex_rr = 0;   /* ring de despejo quando os slots enchem */
static unsigned g_fx_apply_n = 0;
/* R200: the effect's parameter setters sit ABOVE the rest of the census state,
 * so their counters live here.  SetMatrix* / SetVector are what would carry a
 * WorldView into the menu (and a camera into the world). */
static uint64_t g_cz_fxmat = 0, g_cz_fxvec = 0;
static float    g_cz_fxm[16]; static char g_cz_fxm_nm[48]; static uint32_t g_cz_fxm_site = 0;
static uint32_t g_present_no;
static int envlist_has(const char *v, long f);
static float g_fx_w[16], g_fx_v[16], g_fx_p[16];
static int   g_fx_w_ok, g_fx_v_ok, g_fx_p_ok;
/* matriz "WorldView" do efeito do terreno (42 SetMatrix por frame no mundo) */
static float g_fx_wv[16];
static int   g_fx_wv_ok;
static unsigned long g_fx_stamp;
static unsigned g_fx_dumps;
static int fx_is(const char *a, const char *b){
    if (!a || !b) return 0;
    for (; *a && *b; a++, b++){
        char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
        char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
        if (ca != cb) return 0;
    }
    return *a == 0 && *b == 0;
}

static float    g_cz_fxv[4];  static char g_cz_fxv_nm[48];

/* The D3D9 sampler register a texture parameter belongs to.  The .fx source
 * the renderer compiles declares its samplers in order:
 *   sampler TexMapSampler = sampler_state { Texture = <TexMap>; ... };
 * D3D9 numbers the stages in that declaration order, so the index of the first
 * sampler whose `Texture = <name>` names the parameter IS its stage.
 * Returns -1 when the name is unknown (this build resolves the parameter
 * itself and passes a NULL handle) or not declared in the source. */
static int fx_stage_from_source(uint32_t self, const char *pname){
    if (!pname || !*pname) return -1;
    uint32_t src = FX_SRC(self), len = FX_LEN(self);
    if (src < 0x1000u || !len || len > 0x40000u || !mem_is_committed(src)) return -1;
    size_t n = strlen(pname);
    int idx = 0;
    for (uint32_t i = 0; i + 8u < len; i++){
        if (memcmp(g_mem + src + i, "sampler", 7) != 0) continue;
        uint32_t end = i + 600u; if (end > len) end = len;
        int found = 0;
        for (uint32_t j = i; j + 10u < end; j++){
            if (memcmp(g_mem + src + j, "Texture", 7) != 0) continue;
            uint32_t k = j + 7u;
            while (k < end && (g_mem[src+k] == ' ' || g_mem[src+k] == '=' ||
                               g_mem[src+k] == '\t' || g_mem[src+k] == '\n')) k++;
            if (k >= end || g_mem[src+k] != '<') continue;
            k++;
            while (k < end && (g_mem[src+k] == ' ' || g_mem[src+k] == '\t')) k++;
            if (k + n < end && memcmp(g_mem + src + k, pname, n) == 0 &&
                (g_mem[src+k+n] == '>' || g_mem[src+k+n] == ' ' || g_mem[src+k+n] == '\r')){
                found = 1; break; }
        }
        if (found) return idx;
        idx++;
        if (end > i) i = end - 1u;
    }
    return -1;
}
static void fx_record_texture(uint32_t self, uint32_t param, uint32_t tex){
    for (int k = 0; k < g_fxtex_n; k++)
        if (g_fxtex[k].fx == self && g_fxtex[k].param == param){
            g_fxtex[k].tex = tex; return; }
    /* MEDIDO: com 32 slots fixos e sem despejo, esta funcao enchia e passava a
     * DESCARTAR em silencio toda textura seguinte.  O parametro que carrega o
     * material do mundo (TexMap, 3325 binds reais) caia justamente depois do
     * teto: o censo do frame dava texd=0/12 -- nenhum draw com textura ligada,
     * apesar de 3227 binds nao-zero no mesmo processo.  Ring: quando enche,
     * sobrescreve o slot mais antigo em vez de jogar o bind fora. */
    int idx;
    if (g_fxtex_n < FX_TEX_SLOTS) idx = g_fxtex_n++;
    else { idx = g_fxtex_rr; g_fxtex_rr = (g_fxtex_rr + 1) % FX_TEX_SLOTS; }
    int st = fx_stage_from_source(self, fx_hname(param));
    if (st < 0){                                  /* unknown parameter name */
        st = 0;
        for (int k = 0; k < idx; k++)
            if (g_fxtex[k].fx == self && g_fxtex[k].stage >= st) st = g_fxtex[k].stage + 1;
        if (st > 7) st = 7;
    }
    g_fxtex[idx].fx = self; g_fxtex[idx].param = param;
    g_fxtex[idx].tex = tex; g_fxtex[idx].stage = st;
    if (ENVC("D3DXFXLG"))
        fprintf(stderr, "  [fx]   parameter %s -> stage %d (effect %08x)\n",
                fx_hname(param), st, self);
}
uint32_t call_guest(CPU *c, uint32_t fn, int nargs, const uint32_t *args);  /* below */
static int g_ms_done;
static int matprobe_here(void);
/* FXMGR=<slot>: MEASUREMENT.  Real D3DX does not write the pass state to the
 * device: it calls the ID3DXEffectStateManager the renderer installed
 * (SetStateManager, 20 calls).  The renderer's manager caches by stage and
 * flushes on its own, so calling the right slot is the architecturally correct
 * route.  The slot order was read from the renderer's own vtable
 * (0x702e68f4, dumped at runtime): slot 9 is SetTextureStageState — the only
 * method comparing its type argument against 0x18 (D3DTSS_TEXTURETRANSFORMFLAGS)
 * and forwarding to device slot 0x10c — which pins SetTexture at slot 8, the
 * one that indexes `base + stage*16` and compares a texture pointer. */
static int g_fxmgr_slot = -2;
static void fx_mgr_texture(CPU *c, uint32_t self, uint32_t stage, uint32_t tex){
    uint32_t mgr = FX_MGR(self);
    if (!mgr || !mem_is_committed(mgr)) return;
    /* Default: ON, slot 8 (verified below by cause and effect).  FXMGR=0
     * turns it off, FXMGR=<n> probes another slot. */
    if (g_fxmgr_slot == -2){ const char *e = ENVC("FXMGR");
                             g_fxmgr_slot = e ? atoi(e) : 8; }
    if (g_fxmgr_slot <= 0) return;
    uint32_t vt = MR32(mgr);
    if (!vt || !mem_is_committed(vt + 4u*(uint32_t)g_fxmgr_slot + 3u)) return;
    uint32_t fn = MR32(vt + 4u*(uint32_t)g_fxmgr_slot);
    if (!fn) return;
    uint32_t a[3] = { mgr, stage, tex };
    uint32_t ret = call_guest(c, fn, 3, a);
    static unsigned lg = 0;
    if (lg < 8){ lg++;
        fprintf(stderr, "  [fxmgr] slot %d SetTexture(stage=%u tex=0x%08x) -> 0x%08x\n",
                g_fxmgr_slot, stage, tex, ret); }
}
static void fx_apply_textures(CPU *c, uint32_t self, uint32_t site){
    for (int k = 0; k < g_fxtex_n; k++){
        if (g_fxtex[k].fx != self) continue;
        if (g_fxtex[k].stage < 0) continue;
        /* MEDIDO (notex, present 750): o passe do mundo desenha 66 draws com
         * raw=0 em TODOS os estagios.  Esta funcao roda a cada SetTexture e
         * reaplica o valor guardado de CADA parametro do efeito — inclusive os
         * NULL que o jogo passou antes.  Um bind bom ligado entre um NULL e o
         * draw era desfeito por esta varredura.  Aqui o NULL nao reaplica: quem
         * desliga textura e' o SetTexture do device, que continua passando. */
        if (!g_fxtex[k].tex) continue;
        dev_bind_texture((uint32_t)g_fxtex[k].stage, g_fxtex[k].tex, site,
                         self, fx_hname(g_fxtex[k].param));
        if (c) fx_mgr_texture(c, self, (uint32_t)g_fxtex[k].stage, g_fxtex[k].tex);
    }
}

static uint32_t fx_call(CPU *c, uint32_t iface, int m){
    uint32_t self = A(c,0);
    uint32_t a1 = A(c,1), a2 = A(c,2), a3 = A(c,3);
    static int lg = -1;
    /* card t_08405ee6: FXPQ=1 loga SO' a enumeracao de parametros (GetDesc,
     * GetParameterDesc, GetParameter, GetParameterByName) com o call-site, para
     * nomear quem monta a tabela de nomes que o QuadDrawer consulta. */
    { static int pq = -1; static long pn = 0;
      if (pq < 0){ const char *e9 = ENVC("FXPQ"); pq = (e9 && *e9 && *e9 != '0'); }
      if (pq && pn < 300 && (m == 3 || m == 4 || m == 8 || m == 9)){
          uint32_t from = mem_is_committed(c->esp) ? MR32(c->esp) : 0;
          const char *nm = "";
          if (m == 9 && a2 >= 0x1000u && mem_is_committed(a2)) nm = (const char *)(g_mem + a2);
          pn++;
          fprintf(stderr, "  [fxq] m%-2d self=0x%08x a1=%d a2=0x%08x name=\"%s\" from=0x%08x\n",
                  m, self, (int)a1, a2, nm, from);
      } }
    if (lg < 0) lg = ENVC("D3DXFXLG") ? 1 : 0;
    /* card t_7aeefe83: EVERY effect vtable call with its guest call-site.
     * The world pass sets only mWorld/mView/mProj per frame (3 matrix calls);
     * the per-renderable parameter that RendDX9 pushes at 0x701262af from
     * [renderable+0x4c] would be a 4th+ call from that site.  m = byte
     * offset/4 in the effect vtable (20 = SetValue, 38 = SetMatrix,
     * 52 = SetTexture, 34/36 = SetVector...). */
    { static int fsite = -1; static long fn = 0;
      if (fsite < 0){ const char *e9 = ENVC("FXSITE"); fsite = (e9 && *e9) ? 1 : 0; }
      /* TERRAIN: amostrar por PRESENTE nao funciona — a carga do mundo e'
       * assincrona e varia 2x entre rodadas (medido: present 340 e 700 no
       * mesmo tempo de execucao). O criterio util e' a cena existir:
       * g_scn_draws > 2000 so' acontece quando os chunks do mundo entram. */
      if (fsite && (envlist_has(ENVC("FXSITE"), (long)g_present_no)
                    || g_scn_draws > 2000) && fn < 400){
          fn++;
          fprintf(stderr, "  [fxsite] present=%u m=%d %s::%s self=0x%08x a1=0x%08x"
                          " a2=0x%08x a3=%u site=0x%08x",
                  g_present_no, m, g_if[iface].name, g_if[iface].m[m].name, self,
                  a1, a2, a3, c->eip);
          if (a1 && m >= 20 && m <= 56 && mem_is_committed(a1))
              fprintf(stderr, " pname=\"%s\"", fx_hname(a1));
          if (a2 && mem_is_committed(a2 + 12u))
              fprintf(stderr, " d=%.5g %.5g %.5g %.5g", (double)MRF32(a2), (double)MRF32(a2+4),
                      (double)MRF32(a2+8), (double)MRF32(a2+12));
          fprintf(stderr, "\n"); fflush(stderr);
      } }
    if (lg && m > 2)
        fprintf(stderr, "  [fx] %s::%-28s self=%08x a1=%08x a2=%08x a3=%08x from=%08x\n",
                g_if[iface].name, g_if[iface].m[m].name, self, a1, a2, a3, c->eip);
    if (iface == IF_EFFPOOL) return 0;
    if (iface == IF_D3DXEFFCOMP){
        /* the base slots behave like the effect's; the compiler adds 57..60 */
        if (m == 59){                          /* CompileEffect(Flags, &ppEffect, &ppErrorMsgs) */
            uint32_t buf = com_d3dxbuf_new("\x01\x09\xff\xfe", 4u);   /* the "compiled" magic */
            if (a2){ mem_commit(a2, 4); MR32(a2) = buf; }
            if (a3){ mem_commit(a3, 4); MR32(a3) = 0; }
            if (lg) fprintf(stderr, "  [fx] CompileEffect(flags=0x%x) -> ID3DXBuffer 0x%08x (pp=%08x)\n",
                            a1, buf, a2);
            return buf ? 0u : E_FAIL_FX;
        }
        if (m == 60){    /* CompileShader(fn, target, flags, &shader, &err, &ctable) */
            /* card t_905fd3d8: the empty "vs_3_0 + END" stub below is a SILENT
             * success: every HLSL shader the game compiles becomes a program
             * with no inputs, so every draw of the world falls into the
             * fixed-function fallback with no world matrix.  D3DXFAIL=1 makes
             * the compile FAIL instead, so the question "does the renderer have
             * a fixed-function world path?" can be measured instead of guessed. */
            static int cfail = -1;
            if (cfail < 0){ const char *e8 = ENVC("D3DXFAIL"); cfail = (e8 && *e8 && *e8 != '0'); }
            if (cfail){
                if (A(c,4)){ mem_commit(A(c,4), 4); MR32(A(c,4)) = 0; }
                if (A(c,5)){ mem_commit(A(c,5), 4); MR32(A(c,5)) = 0; }
                if (A(c,6)){ mem_commit(A(c,6), 4); MR32(A(c,6)) = 0; }
                static int cf_n = 0;
                if (cf_n++ < 8)
                    fprintf(stderr, "  [fx] CompileShader -> E_FAIL (D3DXFAIL): target=0x%08x\n", a2);
                return E_FAIL_FX;
            }
            /* BANCO DE SHADERS COMPILADOS.
             * O compilador de verdade existe fora do runtime (ver
             * tools/LEIA_hlslc.md: wine + d3dcompiler_43 -> vkd3d-shader 1.10).
             * Aqui so' procuramos o bytecode ja' compilado por (entry, target).
             * Sem isso a funcao devolve um programa VAZIO: zero registradores,
             * nenhuma matriz chega ao desenho e o mundo sai preto. */
            { static int sc = -1;
              if (sc < 0){ const char *d = ENVC("SHADERCACHE");
                           sc = (d && *d) ? 0 : 0; }
              const char *cdir = ENVC("SHADERCACHE");
              if (cdir && *cdir && a1 && a2 &&
                  mem_is_committed(a1) && mem_is_committed(a2)){
                  const char *fn = (const char *)(g_mem + a1);
                  const char *tg = (const char *)(g_mem + a2);
                  /* copia com limite: as strings vem da memoria do jogo */
                  char key[192]; int kn = 0;
                  for (const char *p = fn; *p && kn < 150; p++, kn++){
                      char ch = *p; if (ch == '/' || ch == '\\' || ch == ':') ch = '_';
                      key[kn] = ch;
                  }
                  key[kn++] = '_';
                  for (const char *p = tg; *p && kn < 186; p++) key[kn++] = *p;
                  key[kn] = 0;
                  char path[320];
                  snprintf(path, sizeof path, "%s/%s.cso", cdir, key);
                  FILE *sf = fopen(path, "rb");
                  if (!sf){
                      /* alguns efeitos declaram o entry com sufixo de tecnica */
                      snprintf(path, sizeof path, "%s/%s.cso", cdir, key);
                  }
                  if (sf){
                      fseek(sf, 0, SEEK_END); long sl = ftell(sf); fseek(sf, 0, SEEK_SET);
                      if (sl > 0 && sl < (1 << 20)){
                          unsigned char *b = (unsigned char *)malloc((size_t)sl);
                          if (b && fread(b, 1, (size_t)sl, sf) == (size_t)sl){
                              uint32_t shb = com_d3dxbuf_new(b, (uint32_t)sl);
                              free(b); fclose(sf);
                              if (shb){
                                  static int scn = 0;
                                  if (scn++ < 12)
                                      fprintf(stderr, "  [shader] %s -> %ld bytes (bytecode real)\n",
                                              key, sl);
                                  if (A(c,4)){ mem_commit(A(c,4), 4); MR32(A(c,4)) = shb; }
                                  if (A(c,5)){ mem_commit(A(c,5), 4); MR32(A(c,5)) = 0; }
                                  if (A(c,6)){ mem_commit(A(c,6), 4); MR32(A(c,6)) = 0; }
                                  return 0u;
                              }
                          } else { if (b) free(b); fclose(sf); }
                      } else fclose(sf);
                  }
              } }
            uint32_t tok[2] = { 0xFFFE0300u, 0x0000FFFFu };   /* vs_3_0 + END */
            if (a2 >= 0x1000u && mem_is_committed(a2) && MR8(a2) == 'p') tok[0] = 0xFFFF0300u;
            uint32_t sh = com_d3dxbuf_new(tok, sizeof tok);
            if (A(c,4)){ mem_commit(A(c,4), 4); MR32(A(c,4)) = sh; }
            if (A(c,5)){ mem_commit(A(c,5), 4); MR32(A(c,5)) = 0; }
            if (A(c,6)){ mem_commit(A(c,6), 4); MR32(A(c,6)) = 0; }
            return sh ? 0u : E_FAIL_FX;
        }
        if (m >= 57 && m <= 58) return 0;               /* SetLiteral / GetLiteral */
    }
    switch (m){
    /* --- descriptions --- */
    /* (card t_1761e352) ARGUMENT ORDER: every Get*Desc on this interface is
     * `GetXDesc(HANDLE h, D3DX*_DESC *pDesc)` -- `call [eax+0x10]` arrives as
     * (self, h, &desc).  Measured in R145A with D3DXFXLG=1:
     *     [fx] ID3DXEffectCompiler::GetParameterDesc self=3000ac90
     *          a1=3000ad00 a2=05fedb34 from=700671e7
     * a1 is the HANDLE and a2 the descriptor.  The old code wrote the
     * descriptor through a1: it zeroed/clobbered the handle object and never
     * touched the caller's D3DXPARAMETER_DESC, so RendDX9 read Elements
     * (desc+0x18, = [ebp+0x50] at 0x100671eb) out of stale stack and ran a
     * push_back loop over it -- that is the std::vector<std::string> that grew
     * 19,6 -> 29,4 -> 44,1 -> 66,1 ... -> 148,8 MB until `arena exhausted`
     * (same for GetString, which wrote the NULL into the handle instead of
     * into *ppString).  Nothing here invents data: a scalar parameter has
     * Elements == 0, the caller's own test at 0x100671eb is `Elements <= 0 ->
     * no elements`, and the handle's name is the only field the engine reads. */
    case 3:  fx_zero(a1, 4u);                                   /* GetDesc(&desc) */
             if (a1){ int pi = fxp_parse(self);
                      MR32(a1) = 0;
                      MR32(a1 + 4u) = (pi >= 0) ? (uint32_t)g_fxp[pi].n : 0u;  /* Parameters */
                      MR32(a1 + 8u) = 1u; }                    /* 1 technique    */
             return 0;
    case 4:  { uint32_t h = a1, dp = a2;                         /* GetParameterDesc(h, &desc) */
               int cls, typ, rows, cols; uint32_t sem = 0;
               fx_zero(dp, 10u);
               if (dp) MR32(dp) = (h && mem_is_committed(h + 7u)) ? MR32(h + 4u) : 0u;
               if (dp && fx_param_find(self, h, &sem, &cls, &typ, &rows, &cols)){
                   if (sem) MR32(dp + 4u) = sem;      /* Semantic (nome do engine) */
                   MR32(dp + 8u)  = (uint32_t)cls;    /* Class   */
                   MR32(dp + 12u) = (uint32_t)typ;    /* Type    */
                   MR32(dp + 16u) = (uint32_t)rows;   /* Rows    */
                   MR32(dp + 20u) = (uint32_t)cols; } /* Columns */
               return 0; }                                        /* Elements = 0   */
    case 5:  { uint32_t dp = a2;                                 /* GetTechniqueDesc(h, &desc) */
               fx_zero(dp, 4u);
               if (dp){ MR32(dp) = 0;
                        MR32(dp + 4u) = MR32(fx_handle(self, FX_TECH_NAME) + 4u);
                        MR32(dp + 12u) = 1u; }                    /* Passes = 1     */
               return 0; }
    case 6:  { uint32_t dp = a2;                                 /* GetPassDesc(h, &desc) */
               fx_zero(dp, 2u);                                   /* {Name, Annotations} */
               if (dp) MR32(dp) = MR32(fx_handle(self, FX_PASS_NAME) + 4u);
               return 0; }
    case 7:  { uint32_t dp = a2;                                 /* GetFunctionDesc(h, &desc) */
               fx_zero(dp, 3u);
               if (dp) MR32(dp + 4u) = MR32(fx_handle(self, "fn0") + 4u);
               return 0; }
    /* --- handle lookup: never NULL for a name, so a caller that binds a
     *     parameter and later writes it keeps a usable handle --- */
    case 8:  if (a1) return 0;                                  /* GetParameter(parent, i): */
             return fx_param_at(self, a2);                       /*   enumera os nomes do .fx */
    case 9:  { char nm[96]; nm[0] = 0;
               if (a2 >= 0x1000u && mem_is_committed(a2)){
                   const char *s = (const char *)(g_mem + a2); int i = 0;
                   for (; i < 95 && s[i]; i++) nm[i] = s[i];
                   nm[i] = 0; }
               if (!nm[0]) return 0;
               return fx_handle(self, nm); }                    /* GetParameterByName */
    case 10: { char sm[64]; int idx2;                            /* GetParameterBySemantic */
               sm[0] = 0;
               if (a1) return 0;
               if (a2 >= 0x1000u && mem_is_committed(a2)){
                   const char *q = (const char *)(g_mem + a2); int i2 = 0;
                   for (; i2 < 63 && q[i2]; i2++) sm[i2] = q[i2]; sm[i2] = 0; }
               if (!sm[0]) return 0;
               idx2 = fxp_parse(self);
               if (idx2 < 0) return 0;
               for (int i2 = 0; i2 < g_fxp[idx2].n; i2++)
                   if (g_fxp[idx2].sem[i2] &&
                       !strcmp((const char *)(g_mem + g_fxp[idx2].sem[i2]), sm))
                       return g_fxp[idx2].nm[i2];
               return 0; }
    case 11: return a2 == 0 ? fx_handle(self, "element0") : 0;    /* GetParameterElement */
    case 12: return a1 == 0 ? fx_handle(self, FX_TECH_NAME) : 0; /* GetTechnique(i) */
    case 13: return fx_handle(self, a1 ? fx_hname(a1) : FX_TECH_NAME); /* GetTechniqueByName */
    case 14: return a2 == 0 ? fx_handle(self, FX_PASS_NAME) : 0; /* GetPass */
    case 15: return fx_handle(self, a2 ? fx_hname(a2) : FX_PASS_NAME); /* GetPassByName */
    case 16: return a1 == 0 ? fx_handle(self, "fn0") : 0;        /* GetFunction */
    case 17: return fx_handle(self, a1 ? fx_hname(a1) : "fn0");  /* GetFunctionByName */
    case 18: case 19: return 0;                                  /* annotations */
    /* --- values: accepted into this object, no device state (header) --- */
    case 20:                                                     /* SetValue(h, pData, bytes) */
        if (lg && a1) fprintf(stderr, "  [fx] SetValue(\"%s\", %u bytes)\n", fx_hname(a1), a3);
        /* card t_ae21cbf7: this is the ONE channel that still carries data into
         * an effect and that the HLE drops on the floor.  FXVALS=<presents>
         * logs every SetValue/SetRawValue there with its name and first dwords,
         * which is where a per-chunk offset would travel (the world effect
         * receives only mWorld/mView/mProj once per frame). */
        { static int fvs = -1;
          if (fvs < 0){ const char *e9 = ENVC("FXVALS"); fvs = (e9 && *e9) ? 1 : 0; }
          if (fvs && envlist_has(ENVC("FXVALS"), (long)g_present_no)){
              fprintf(stderr, "  [fxval] present=%u SetValue \"%s\" bytes=%u data=0x%08x:",
                      g_present_no, a1 ? fx_hname(a1) : "?", a3, a2);
              for (int q6 = 0; a2 && q6 < 8 && mem_is_committed(a2 + 4u*(unsigned)q6); q6++)
                  fprintf(stderr, " %.5g", (double)MRF32(a2 + 4u*(unsigned)q6));
              fprintf(stderr, "\n"); fflush(stderr);
          } }
        return 0;
    case 21: if (a2 && a3 && a3 < 0x10000u) fx_zero(a2, (a3 + 3u) / 4u);  /* GetValue */
             return 0;
    case 22: case 24: case 26: case 28: case 30: case 32:        /* SetBool/Array, SetInt/Array, */
    case 34: case 36: case 38: case 40: case 42:                 /* SetFloat/Vector/Matrix... */
    case 44: case 46: case 48:                                   /* ...transpose variants */
        /* CARD D: the menu's shapes take their colour, projection and UV
         * matrices from these parameters (SwiffMenu.fx: DiffuseColor,
         * WorldView, TexGenS, TexGenT).  Logging them shows which slot the
         * renderer uses and what it writes, which is what the fixed-function
         * fallback has to reproduce. */
        { static int fv = -1; static int nv2 = 0;
          /* R200: count them per frame even when FXVEC is off.  The menu's
           * WorldView/TexGenS/TexGenT (SwiffMenu.fx) would arrive here; a zero
           * count is the measurement that they never do. */
          if (m == 38 || m == 40 || m == 42 || m == 44 || m == 46 || m == 48){
              g_cz_fxmat++;
              if (a1){
                  const char *hn = fx_hname(a1);
                  int q3 = 0; for (; q3 < 47 && hn[q3]; q3++) g_cz_fxm_nm[q3] = hn[q3];
                  g_cz_fxm_nm[q3] = 0;
              }
              if (a2) for (int q4 = 0; q4 < 16; q4++) g_cz_fxm[q4] = MRF32(a2 + 4u*(unsigned)q4);
              g_cz_fxm_site = c->eip;
              /* card t_ae21cbf7: the world's own matrices, by parameter name */
              if (a1 && a2){
                  const char *hn2 = fx_hname(a1);
                  float mm[16]; int ok2 = 0;
                  for (int q5 = 0; q5 < 16; q5++){
                      mm[q5] = MRF32(a2 + 4u*(unsigned)q5);
                      if (mm[q5] != mm[q5]) ok2 = 1;
                  }
                  if (!ok2){
                      if (fx_is(hn2, "mView")){ for (int q5 = 0; q5 < 16; q5++) g_fx_v[q5] = mm[q5]; g_fx_v_ok = 1; }
                      else if (fx_is(hn2, "mProj")){ for (int q5 = 0; q5 < 16; q5++) g_fx_p[q5] = mm[q5]; g_fx_p_ok = 1; }
                      else if (fx_is(hn2, "mWorld")){ for (int q5 = 0; q5 < 16; q5++) g_fx_w[q5] = mm[q5]; g_fx_w_ok = 1; }
                      /* O mundo NAO usa os nomes acima.  Medido em FXSITE: o
                       * terreno chama SetMatrix com pname="WorldView" 42x por
                       * frame (uma por chunk) e o codigo antigo nao casava com
                       * nenhum nome, entao a matriz era lida e jogada fora —
                       * dai `xform V=0 P=0 W=0` no censo e o mundo sem
                       * transformacao.  Aqui ela e' guardada. */
                      else if (fx_is(hn2, "WorldView") || fx_is(hn2, "WorldViewProj")){
                          for (int q5 = 0; q5 < 16; q5++) g_fx_wv[q5] = mm[q5];
                          g_fx_wv_ok = 1; }
                  }
                  { static int fw = -1; static int fwn = 0;
                    if (fw < 0){ const char *e3 = ENVC("FXWVLOG"); fw = (e3 && *e3) ? atoi(e3) : 0; }
                    if (fw && g_present_no >= (unsigned)fw && fwn < 24 &&
                        (fx_is(hn2, "WorldView") || fx_is(hn2, "WorldViewProj"))){
                        fwn++;
                        fprintf(stderr, "  [fxwv] present=%u \"%s\":", g_present_no, hn2);
                        for (int q5 = 0; q5 < 16; q5++) fprintf(stderr, " %.6g", (double)mm[q5]);
                        fprintf(stderr, "\n"); fflush(stderr);
                    } }
                  g_fx_stamp = (unsigned long)g_present_no;
                  { static int fa = -1;
                    if (fa < 0){ const char *e2 = ENVC("FXMATALL"); fa = (e2 && *e2) ? 1 : 0; }
                    if (fa && envlist_has(ENVC("FXMATALL"), (long)g_present_no)){
                        fprintf(stderr, "  [fxmat] present=%u \"%s\" site=0x%08x:", g_present_no, hn2, c->eip);
                        for (int q5 = 0; q5 < 16; q5++) fprintf(stderr, " %.5g", (double)mm[q5]);
                        fprintf(stderr, "\n"); fflush(stderr);
                    } }
              }
          }
          if (m == 34 || m == 36){
              g_cz_fxvec++;
              if (a1){
                  const char *hn = fx_hname(a1);
                  int q3 = 0; for (; q3 < 47 && hn[q3]; q3++) g_cz_fxv_nm[q3] = hn[q3];
                  g_cz_fxv_nm[q3] = 0;
              }
              if (a2) for (int q4 = 0; q4 < 4; q4++) g_cz_fxv[q4] = MRF32(a2 + 4u*(unsigned)q4);
          }
          if (fv < 0) fv = ENVC("FXVEC") ? 1 : 0;
          if (fv && nv2 < 40 && a1){
              nv2++;
              fprintf(stderr, "  [fxset] case=%d \"%s\" count=%u data=0x%08x:",
                      m, a1 ? fx_hname(a1) : "?", a3, a2);
              for (int q = 0; a2 && q < 8 && mem_is_committed(a2 + 4u*(unsigned)q); q++)
                  fprintf(stderr, " %.4g", (double)MRF32(a2 + 4u*(unsigned)q));
              fprintf(stderr, "\n"); } }
          /* ESTADO DE RENDER VIA EFEITO.
           * O efeito dos objetos do mundo NAO usa SetRenderState: ele
           * configura z e blend por parametros D3DXEffect (medido no present
           * 756, self=0x30034b40): dwZFunc=8 (D3DCMP_ALWAYS),
           * bZWriteEnable=0, bAlphaBlend=1, dwSrcBlend=5, dwDestBlend=6.
           * Sem este mapeamento o GL fica com o default do device
           * (ZENABLE=1, ZFUNC=LESSEQUAL, ZWRITE=1) e rejeita os fragmentos
           * do mundo no depth buffer. */
          if ((m == 26 || m == 22) && a1){
              extern uint32_t g_rs[256];
              const char *pn = fx_hname(a1);
              unsigned v = a2;
              if      (!strcmp(pn, "dwZFunc"))      g_rs[23] = v;   /* D3DRS_ZFUNC */
              else if (!strcmp(pn, "bZWriteEnable")) g_rs[14] = v;  /* D3DRS_ZWRITEENABLE */
              else if (!strcmp(pn, "bZEnable"))      g_rs[7]  = v;  /* D3DRS_ZENABLE */
              else if (!strcmp(pn, "dwSrcBlend"))    g_rs[19] = v;  /* D3DRS_SRCBLEND */
              else if (!strcmp(pn, "dwDestBlend"))   g_rs[20] = v;  /* D3DRS_DESTBLEND */
              else if (!strcmp(pn, "bAlphaBlend"))   g_rs[27] = v;  /* D3DRS_ALPHABLENDENABLE */
              else if (!strcmp(pn, "bAlphaTest"))    g_rs[15] = v;  /* D3DRS_ALPHATESTENABLE */
          }
        return 0;
    case 50: return 0;                                           /* SetString */
    case 51: if (a2){ mem_commit(a2, 4); MR32(a2) = 0; } return 0; /* GetString(h, &pStr)
             * (card t_1761e352) the out pointer is the SECOND argument; writing
             * through a1 wrote NULL into the caller's handle and left *ppString
             * with stale stack -- that is the `[msvcp90] refusing string object
             * at 0x012b8018 (import area)` seen in R144A (std::string built from
             * the garbage 0x012b8018). */
    case 52:                                                     /* SetTexture(h, pTex) */
        if (lg && a1) fprintf(stderr, "  [fx] SetTexture(\"%s\", tex=%08x)\n", fx_hname(a1), a2);
        /* R32: D3DX stores the parameter and applies it with the pass.  This
         * stub used to only log it, and since the renderer never calls the
         * device's SetTexture itself, NO texture ever reached a draw. */
        fx_record_texture(self, a1, a2);
        fx_apply_textures(c, self, c->eip);
        return 0;
    case 53: if (a2){ mem_commit(a2, 4); MR32(a2) = 0; } return 0; /* GetTexture */
    case 54: if (a2){ mem_commit(a2, 4); MR32(a2) = 0; } return 0; /* GetPixelShader */
    case 55: if (a2){ mem_commit(a2, 4); MR32(a2) = 0; } return 0; /* GetVertexShader */
    case 56: return 0;                                           /* SetArrayRange */
    /* --- ID3DXEffect --- */
    case 23: case 25: case 27: case 29: case 31: case 33:        /* the Get* mirrors */
    case 35: case 37: case 39: case 41: case 43: case 45: case 47: case 49:
        return 0;
    case 57: if (a2){ mem_commit(a2, 4); MR32(a2) = FX_POOL(self); } return 0;  /* GetPool */
    case 58: FX_TECH(self) = a1 ? a1 : fx_handle(self, FX_TECH_NAME); return 0; /* SetTechnique */
    case 59: return FX_TECH(self) ? FX_TECH(self) : fx_handle(self, FX_TECH_NAME); /* GetCurrentTechnique */
    case 60: return 0;                                           /* ValidateTechnique -> S_OK */
    case 61:                                                     /* FindNextValidTechnique(h, pData) */
        /* d3dx9_29 (0x50a6cb / 0x50a6fa): *pData = 0 and S_FALSE when there is
         * no technique left, *pData = an opaque non-zero and S_OK when there
         * is.  The renderer's success test is exactly `data != 0`
         * (0x1005bd08), so this value is what unblocks it. */
        if (a2){ mem_commit(a2, 4); MR32(a2) = a1 ? 0u : 0xFFFFFFFFu; }
        return a1 ? 1u : 0u;                     /* past the first one: S_FALSE */
    case 62: return 0;                                           /* IsParameterUsed */
    case 63:                                                     /* Begin(&passes, flags) */
        if (a1){ mem_commit(a1, 4); MR32(a1) = FX_PASSES(self); }
        FX_DEPTH(self)++;
        FX_FLAGS(self) = a2;
        return 0;
    case 64: FX_PASS(self) = a1; fx_apply_textures(c, self, c->eip); return 0; /* BeginPass(hPass) */
    case 65: fx_apply_textures(c, self, c->eip); return 0;          /* CommitChanges */
    case 66: FX_PASS(self) = 0xFFFFFFFFu; return 0;               /* EndPass */
    case 67: if (FX_DEPTH(self)) FX_DEPTH(self)--; return 0;      /* End */
    case 68: if (a1){ mem_commit(a1, 4); MR32(a1) = FX_DEV(self); } return 0;  /* GetDevice */
    case 69: case 70: return 0;                                  /* OnLostDevice / OnResetDevice */
    case 71:                                                     /* SetStateManager(pMgr) */
        /* R32: the renderer installs a state manager (20 calls).  In real D3DX
         * the pass state is NOT written to the device directly: it is delivered
         * to this object's ID3DXEffectStateManager methods (SetTexture(stage,
         * tex), SetRenderState, SetVertexShader, ...).  The stub ignored it, so
         * nothing was applied by either route.  Log the object and its vtable
         * so the slot order can be read from the renderer's own code. */
        FX_MGR(self) = a1;
        { static unsigned nm2 = 0;
          if (nm2 < 8){ nm2++;
              uint32_t vt = (a1 && mem_is_committed(a1)) ? MR32(a1) : 0u;
              fprintf(stderr, "  [fx] SetStateManager(mgr=0x%08x vtbl=0x%08x)", a1, vt);
              if (vt && mem_is_committed(vt) && mem_is_committed(vt + 4u*32u)){
                  fprintf(stderr, " slots:");
                  for (int k = 0; k < 30; k++) fprintf(stderr, " %u:%08x", k, MR32(vt + 4u*(uint32_t)k));
              }
              fprintf(stderr, "\n"); } }
        return 0;
    case 72: return FX_MGR(self);                               /* GetStateManager */
    case 73: case 74: case 75: case 76: return 0;                 /* parameter blocks */
    case 77: if (a2){ mem_commit(a2, 4); MR32(a2) = 0; } return 0;/* CloneEffect */
    case 78:                                                     /* SetRawValue */
        { static int fvr = -1;
          if (fvr < 0){ const char *e9 = ENVC("FXVALS"); fvr = (e9 && *e9) ? 1 : 0; }
          if (fvr && envlist_has(ENVC("FXVALS"), (long)g_present_no)){
              fprintf(stderr, "  [fxval] present=%u SetRawValue \"%s\" bytes=%u data=0x%08x:",
                      g_present_no, a1 ? fx_hname(a1) : "?", a3, a2);
              for (int q7 = 0; a2 && q7 < 8 && mem_is_committed(a2 + 4u*(unsigned)q7); q7++)
                  fprintf(stderr, " %.5g", (double)MRF32(a2 + 4u*(unsigned)q7));
              fprintf(stderr, "\n"); fflush(stderr);
          } }
        return 0;
    }
    return 0;
}
static uint32_t fx_new(uint32_t iface, uint32_t dev, uint32_t src, uint32_t len, uint32_t pool){
    uint32_t o = com_new(iface, 64u);
    if (!o) return 0;
    CH_FLAGS(o) |= CF_DEVICE;                 /* kept: the renderer holds it */
    FX_DEV(o) = dev; FX_POOL(o) = pool;
    FX_SRC(o) = src; FX_LEN(o) = len;
    FX_PASSES(o) = 1u; FX_PASS(o) = 0xFFFFFFFFu;
    FX_TECH(o) = fx_handle(o, FX_TECH_NAME);
    if (iface == IF_D3DXEFFCOMP) FX_TECH(o) = 0;
    /* FXSRC=<dir>: write every effect program the renderer compiles to a file.
     * The pass state (textures, blend, shaders) is written in this source, so
     * it is the only place that says WHICH stage a SetTexture parameter is.
     * Without it the stub can only log. */
    { static const char *d = 0; static int n = 0;
      if (!d) d = ENVC("FXSRC");
      if (d && src >= 0x1000u && len && len < 0x100000u && mem_is_committed(src)){
          char p[256];
          snprintf(p, sizeof p, "%s/fx%02d_%u_%08x.hlsl", d, n++, len, o);
          FILE *f = fopen(p, "wb");
          if (f){ uint32_t i = 0;
              for (; i < len && mem_is_committed(src + i) && MR8(src + i); i++);
              fwrite(g_mem + src, 1, i, f); fclose(f);
              fprintf(stderr, "  [fxsrc] %s (%u bytes)\n", p, i); } } }
    return o;
}
uint32_t com_d3dxeffect_new(uint32_t dev, uint32_t src, uint32_t len, uint32_t pool){
    return fx_new(IF_D3DXEFFECT, dev, src, len, pool);
}
uint32_t com_d3dxeffcomp_new(uint32_t src, uint32_t len){
    return fx_new(IF_D3DXEFFCOMP, 0u, src, len, 0u);
}
uint32_t com_d3dxeffpool_new(void){ return com_new(IF_EFFPOOL, 8u); }

/* --- ID3DXLine (d3dx9_29) --------------------------------------------------
 * D3DXCreateLine(pDevice, ppLine) hands back a 0x60-byte object whose first
 * word is the table above (d3d9_tables.h).  RendDX9's renderer init stores it
 * at [renderer+0x5c] and then calls slots 0x34/0x3c on it (SetAntialias(TRUE)
 * and SetGLLines(TRUE)) before it goes on; with the import unimplemented the
 * out-pointer kept heap garbage, those two calls went to addresses that are
 * not code, the dispatcher popped only their return addresses (0x10 of guest
 * esp) and the __SEH_epilog4 of 0x7018b1e9 restored a ZEROED esi -- which made
 * MainMenuLogic::init call Player->LoadMovie with ecx=0 and no movie ever
 * loaded (no Present).  So this object only has to be a real, inert line.
 *
 * Layout (extra = 0x5c, i.e. the same 0x60 bytes the real one allocates):
 *   +4  flags the real object also starts with (0)
 *   +8  device
 *   +0x2c width (FLOAT bits), +0x30 antialias, +0x34 GL lines, +0x3c lost flag
 * Nothing here draws: Begin/Draw/DrawTransform/End are accepted no-ops, which
 * is what a line object with no geometry to submit does anyway.  The object is
 * flagged CF_DEVICE so a missed AddRef can never free it under the renderer. */
uint32_t com_d3dxline_new(uint32_t dev){
    uint32_t o = com_new(IF_D3DXLINE, 0x5cu);
    if (!o) return 0;
    CH_FLAGS(o) |= CF_DEVICE;
    MR32(o + 8u) = dev;
    MRF32(o + 0x2cu) = 1.0f;                   /* D3DX default width */
    MR8(o + 0x30u) = 0;                        /* GetAntialias         */
    MR8(o + 0x34u) = 0;                        /* GetGLLines           */
    MR8(o + 0x3cu) = 0;                        /* not a lost device    */
    return o;
}

/* --- ID3DXFont (d3dx9_29) --------------------------------------------------
 * D3DXCreateFontA(pDevice, Height, Width, Weight, MipLevels, Italic, CharSet,
 *                 OutputPrecision, Quality, PitchAndFamily, pFaceName,
 *                 ppFont)                                  [12 __stdcall args]
 * RendDX9 asks for a font right after the .dif parse, at 0x10209c59 (the call
 * the gate reports as `from 0x70209c5e`): the descriptor is built in
 * 0x101f16ff and the two candidates are tried with height from the .dif and a
 * default 0x320/0x258 when it is missing.  While this import was
 * UNIMPLEMENTED the out-pointer kept whatever the frame held, the renderer
 * stored that value at map+0xc (0x1020a256) and no text object ever existed --
 * [draw]/[SetTexture] stayed 0.
 *
 * The object is a real ID3DXFont: 18 vtable slots whose ORDER AND ARGUMENT
 * COUNTS were measured from d3dx9_29.dll's own table at 0x401650 (see
 * d3d9_tables.h), so the guest's `call [eax+0x38]` (DrawTextA) pops exactly 7
 * arguments and not one more.  It answers the read-back methods from its own
 * description (GetDevice / GetDescA / GetDescW / GetTextMetricsA / GetDC),
 * hands out a glyph atlas texture for GetGlyphData, measures text for
 * DT_CALCRECT in DrawTextA, and never submits geometry itself -- that is the
 * submission path (card C), not this object.
 *
 * Guest layout (extra = 0x54):
 *   +0x04 device      +0x08 Height (INT, negative = char height)
 *   +0x0c Width       +0x10 Weight      +0x14 MipLevels   +0x18 Italic
 *   +0x1c CharSet     +0x20 OutPrecision +0x24 Quality    +0x28 PitchAndFamily
 *   +0x2c FaceName[32]                   +0x4c glyph atlas (IDirect3DTexture9)
 */
uint32_t com_d3dxfont_new(uint32_t dev, int32_t height, uint32_t width, uint32_t weight,
                          uint32_t mips, uint32_t italic, uint32_t charset, uint32_t outprec,
                          uint32_t quality, uint32_t pitchfam, const char *face){
    uint32_t o = com_new(IF_D3DXFONT, 0x54u);
    if (!o) return 0;
    CH_FLAGS(o) |= CF_DEVICE;                  /* the renderer keeps it for good */
    MR32(o + 0x04u) = dev;
    MR32(o + 0x08u) = (uint32_t)height;
    MR32(o + 0x0cu) = width;
    MR32(o + 0x10u) = weight ? weight : 400u;
    MR32(o + 0x14u) = mips;
    MR32(o + 0x18u) = italic;
    MR32(o + 0x1cu) = charset;
    MR32(o + 0x20u) = outprec;
    MR32(o + 0x24u) = quality;
    MR32(o + 0x28u) = pitchfam;
    for (uint32_t k = 0; k < 32u; k++) MR8(o + 0x2cu + k) = (face && face[k]) ? (uint8_t)face[k] : 0u;
    MR32(o + 0x4cu) = 0;                       /* glyph atlas, built on demand */
    return o;
}

/* --- ID3DXMesh (d3dx9_29, card t_7ed88b2a) --------------------------------
 * D3DXCreateBox / D3DXCreateCylinder / D3DXCreateSphere hand the renderer a
 * REAL mesh: RendDX9's setup at 0x1011a906 creates the three unit primitives,
 * clones each one with CloneMeshFVF(0x660, D3DFVF_XYZ, device, &clone), keeps
 * the clone's vertex buffer (slot 0x34), index buffer (0x38) and the counts
 * (slots 0x14/0x10), and releases every mesh object.  What the world draw
 * path binds afterwards is exactly those two buffers.
 *
 * So this object is not a placeholder: it owns an IDirect3DVertexBuffer9 and
 * an IDirect3DIndexBuffer9 in the SAME layout CreateVertexBuffer/
 * CreateIndexBuffer build (com.c: +4 size, +8 guest data, +12 format for the
 * IB, +48 mirror serial), filled with the D3DX geometry.  The vtable is the
 * DLL's own 30-slot table (d3d9_tables.h, measured).
 *
 * Guest layout (extra = 0x40):
 *   +0x04 device      +0x08 FVF        +0x0c options   +0x10 numVertices
 *   +0x14 numFaces    +0x18 stride     +0x1c VB obj    +0x20 IB obj
 *   +0x24 index size  +0x28 VB data    +0x2c IB data   +0x30 numIndices
 *   +0x34 id (log)    +0x38 default subset (0)
 */
#define MESH_DEV(o)     MR32((o) + 0x04u)
#define MESH_FVF(o)     MR32((o) + 0x08u)
#define MESH_OPT(o)     MR32((o) + 0x0cu)
#define MESH_NV(o)      MR32((o) + 0x10u)
#define MESH_NF(o)      MR32((o) + 0x14u)
#define MESH_STRIDE(o)  MR32((o) + 0x18u)
#define MESH_VB(o)      MR32((o) + 0x1cu)
#define MESH_IB(o)      MR32((o) + 0x20u)
#define MESH_ISZ(o)     MR32((o) + 0x24u)
#define MESH_VDATA(o)   MR32((o) + 0x28u)
#define MESH_IDATA(o)   MR32((o) + 0x2cu)
#define MESH_NIDX(o)    MR32((o) + 0x30u)
#define MESH_ID(o)      MR32((o) + 0x34u)

/* bytes per vertex of an FVF (the subset D3DX/D3D9 use here; the creators
 * below emit XYZ[|NORMAL][|TEX1] and the clone the renderer asks for is the
 * bare XYZ one). */
static uint32_t mesh_fvf_stride(uint32_t fvf){
    uint32_t n = 0;
    if (fvf & 0x002u) n += 12u;                        /* D3DFVF_XYZ      */
    if (fvf & 0x004u) n += 8u;                         /* D3DFVF_XYZRHW   */
    if (fvf & 0x010u) n += 12u;                        /* D3DFVF_NORMAL   */
    if (fvf & 0x040u) n += 4u;                         /* D3DFVF_DIFFUSE  */
    if (fvf & 0x080u) n += 4u;                         /* D3DFVF_SPECULAR */
    if (fvf & 0x100u){
        uint32_t t = (fvf >> 8) & 0x0fu;
        if (!t) t = 1u;
        n += 8u * t;                                   /* TEXCOORDn (2D)  */
    }
    return n ? n : 12u;
}
/* canonical vertex the creators and the cloner pass around: pos(3) nrm(3) uv(2) */
#define MESH_CANON 8u
static uint32_t g_mesh_id;
static int mesh_dbg(void){ static int v = -1; if (v < 0) v = ENVC("MESHDBG") ? 1 : 0; return v; }
/* MESHDBG=2 (card t_7ed88b2a): log WHICH mesh methods the renderer calls and with
 * what, so "the engine uses the object" is a measurement instead of an inference.
 * 0 = the creation/clone summary, 1 = quiet, 2 = quiet + one line per call. */
static int mesh_dbg2(void){ static int v = -1; if (v < 0) v = ENVC("MESHDBG") ? atoi(getenv("MESHDBG")) : 0; return v >= 2; }

static uint32_t buf_serial(void);      /* defined below; the mirror generation */

/* A vertex/index buffer object exactly like the device's Create*Buffer builds
 * them, flagged CF_DEVICE so a missed AddRef can never free the buffer the
 * renderer keeps in its own fields. */
static uint32_t mesh_buf_new(int is_ib, uint32_t bytes){
    uint32_t b = com_new(is_ib ? IF_IB : IF_VB, 64u);
    if (!b) return 0;
    CH_FLAGS(b) |= CF_DEVICE;
    if (bytes < 16u) bytes = 16u;
    uint32_t p = gbuf_alloc(bytes);
    if (!p) return 0;
    memset(g_mem + p, 0, bytes);
    MR32(b + 4u) = bytes;
    MR32(b + 8u) = p;
    MR32(b + 48u) = buf_serial();
    return b;
}
/* Build a mesh from the canonical vertices (canon[8*v]) and a 16-bit index
 * list.  `fvf` decides the layout actually written into the vertex buffer. */
static uint32_t mesh_build(uint32_t dev, uint32_t fvf, uint32_t options,
                           uint32_t nv, uint32_t nf,
                           const float *canon, const uint16_t *idx){
    uint32_t stride = mesh_fvf_stride(fvf);
    uint32_t nind = nf * 3u, v;
    uint32_t o = com_new(IF_D3DXMESH, 0x40u);
    if (!o) return 0;
    CH_FLAGS(o) |= CF_DEVICE;                 /* the renderer releases the mesh
                                               * right after taking its buffers */
    uint32_t vb = mesh_buf_new(0, nv * stride);
    uint32_t ib = mesh_buf_new(1, (nind ? nind : 1u) * 2u);
    if (!vb || !ib) return 0;
    uint32_t vd = MR32(vb + 8u), id = MR32(ib + 8u);
    for (v = 0; v < nv; v++){
        const float *c = canon + (size_t)v * MESH_CANON;
        uint32_t p = vd + v * stride, off = 0;
        if (fvf & 0x002u){ memcpy(g_mem + p + off, c, 12); off += 12u; }
        if (fvf & 0x004u){ float rhw[2] = { 1.f, 1.f }; memcpy(g_mem + p + off, rhw, 8); off += 8u; }
        if (fvf & 0x010u){ memcpy(g_mem + p + off, c + 3, 12); off += 12u; }
        if (fvf & 0x040u){ uint32_t d = 0xffffffffu; memcpy(g_mem + p + off, &d, 4); off += 4u; }
        if (fvf & 0x080u){ uint32_t d = 0; memcpy(g_mem + p + off, &d, 4); off += 4u; }
        if (fvf & 0x100u){
            uint32_t t = (fvf >> 8) & 0x0fu, k;
            if (!t) t = 1u;
            for (k = 0; k < t; k++){
                if (k == 0) memcpy(g_mem + p + off, c + 6, 8);
                else memset(g_mem + p + off + 8u*k, 0, 8);
            }
        }
    }
    if (nind) memcpy(g_mem + id, idx, (size_t)nind * 2u);
    MR32(ib + 12u) = 101u;                    /* D3DFMT_INDEX16 */
    MESH_DEV(o) = dev;    MESH_FVF(o) = fvf;  MESH_OPT(o) = options;
    MESH_NV(o)  = nv;     MESH_NF(o)  = nf;   MESH_STRIDE(o) = stride;
    MESH_VB(o)  = vb;     MESH_IB(o)  = ib;   MESH_ISZ(o) = 2u;
    MESH_VDATA(o) = vd;   MESH_IDATA(o) = id; MESH_NIDX(o) = nind;
    MESH_ID(o) = ++g_mesh_id;
    if (!mesh_dbg()){
        fprintf(stderr, "[d3dx] ID3DXMesh #%u 0x%08x: %u verts x %u bytes, %u faces, fvf=0x%03x,"
                        " opt=0x%x VB 0x%08x (%u bytes @0x%08x) IB 0x%08x (%u u16 @0x%08x)\n",
                MESH_ID(o), o, nv, stride, nf, fvf, options, vb, nv*stride, vd, ib, nind, id);
    }
    return o;
}
/* CloneMeshFVF: same geometry, converted to the requested FVF.  The source
 * always carries pos/dir/uv in the order the creators wrote them (XYZ,
 * NORMAL, TEX1), which is what the renderer's own vertex shader wants. */
static uint32_t mesh_clone(uint32_t src, uint32_t fvf, uint32_t options){
    uint32_t nv = MESH_NV(src), nf = MESH_NF(src), sstr = MESH_STRIDE(src);
    uint32_t sfvf = MESH_FVF(src), vd = MESH_VDATA(src), id = MESH_IDATA(src);
    uint32_t o, v;
    if (!nv || !nf || !sstr || !vd) return 0;
    float *canon = (float *)calloc((size_t)nv * MESH_CANON, sizeof(float));
    uint16_t *idx = (uint16_t *)calloc((size_t)nf * 3u, sizeof(uint16_t));
    if (!canon || !idx){ free(canon); free(idx); return 0; }
    for (v = 0; v < nv; v++){
        const uint8_t *p = g_mem + vd + v * sstr;
        float *c = canon + (size_t)v * MESH_CANON;
        memcpy(c, p, 12);                                   /* position */
        if (sfvf & 0x010u) memcpy(c + 3, p + 12, 12);       /* normal   */
        else { c[5] = 1.f; }
        if (sfvf & 0x100u) memcpy(c + 6, p + 24, 8);        /* uv       */
    }
    if (MESH_ISZ(src) == 2u) memcpy(idx, g_mem + id, (size_t)nf * 3u * 2u);
    o = mesh_build(MESH_DEV(src), fvf, options, nv, nf, canon, idx);
    free(canon); free(idx);
    if (o && !mesh_dbg())
        fprintf(stderr, "[d3dx] ID3DXMesh #%u 0x%08x = CloneMeshFVF(#%u 0x%08x, opt=0x%x, fvf=0x%03x)"
                        " -> %u verts x %u bytes, %u faces, VB 0x%08x\n",
                MESH_ID(o), o, MESH_ID(src), src, options, fvf,
                MESH_NV(o), MESH_STRIDE(o), MESH_NF(o), MESH_VB(o));
    return o;
}
/* the three D3DX procedural primitives (unit-size, centred at the origin) */
uint32_t com_d3dxmesh_box(uint32_t dev, float w, float h, float d){
    static const int N[6][3] = {{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
    float half[3];
    float *c = (float *)calloc(24u * MESH_CANON, sizeof(float));
    uint16_t *ix = (uint16_t *)calloc(36u, sizeof(uint16_t));
    uint32_t o, f;
    half[0] = w * 0.5f; half[1] = h * 0.5f; half[2] = d * 0.5f;
    if (!c || !ix){ free(c); free(ix); return 0; }
    for (f = 0; f < 6u; f++){
        uint32_t na = 0, ua, va, k;
        while (na < 3u && N[f][na] == 0) na++;     /* the face's normal axis  */
        ua = (na + 1u) % 3u;
        va = (na + 2u) % 3u;
        for (k = 0; k < 4u; k++){
            float su = (k == 0u || k == 3u) ? -1.f : 1.f;
            float sv = (k < 2u) ? -1.f : 1.f;
            float *v = c + (size_t)(f * 4u + k) * MESH_CANON;
            float p[3];
            p[na] = (float)N[f][na] * half[na];
            p[ua] = su * half[ua];
            p[va] = sv * half[va];
            v[0] = p[0]; v[1] = p[1]; v[2] = p[2];
            v[3] = (float)N[f][0]; v[4] = (float)N[f][1]; v[5] = (float)N[f][2];
            v[6] = (su + 1.f) * 0.5f; v[7] = (sv + 1.f) * 0.5f;
        }
        /* u x v points along +axis (x^y=z, y^z=x, z^x=y), so the (su,sv) quad
         * is counter-clockwise around +axis: the -axis faces need the reverse
         * order to keep every face wound outward. */
        { uint16_t b = (uint16_t)(f * 4u);
          if (N[f][na] > 0){
              ix[f*6+0] = b; ix[f*6+1] = (uint16_t)(b+1u); ix[f*6+2] = (uint16_t)(b+2u);
              ix[f*6+3] = b; ix[f*6+4] = (uint16_t)(b+2u); ix[f*6+5] = (uint16_t)(b+3u);
          } else {
              ix[f*6+0] = b; ix[f*6+1] = (uint16_t)(b+2u); ix[f*6+2] = (uint16_t)(b+1u);
              ix[f*6+3] = b; ix[f*6+4] = (uint16_t)(b+3u); ix[f*6+5] = (uint16_t)(b+2u);
          } }
    }
    o = mesh_build(dev, 0x112u, 0x220u /* D3DXMESH_MANAGED */, 24u, 12u, c, ix);
    free(c); free(ix);
    return o;
}
uint32_t com_d3dxmesh_sphere(uint32_t dev, float r, uint32_t slices, uint32_t stacks){
    uint32_t S = slices ? slices : 8u, T = stacks ? stacks : 8u;
    uint32_t nv = (S + 1u) * (T + 1u), nf = S * T * 2u, o, i, j, k = 0;
    float *c; uint16_t *ix;
    if (S > 512u) S = 512u;
    if (T > 512u) T = 512u;
    nv = (S + 1u) * (T + 1u); nf = S * T * 2u;
    c = (float *)calloc((size_t)nv * MESH_CANON, sizeof(float));
    ix = (uint16_t *)calloc((size_t)nf * 3u, sizeof(uint16_t));
    if (!c || !ix){ free(c); free(ix); return 0; }
    for (i = 0; i <= T; i++){
        double phi = 3.14159265358979323846 * (double)i / (double)T;
        for (j = 0; j <= S; j++){
            double th = 6.28318530717958647692 * (double)j / (double)S;
            float nx = (float)(sin(phi) * cos(th)), ny = (float)cos(phi), nz = (float)(sin(phi) * sin(th));
            float *v = c + (size_t)(i * (S + 1u) + j) * MESH_CANON;
            v[0] = nx * r; v[1] = ny * r; v[2] = nz * r;
            v[3] = nx; v[4] = ny; v[5] = nz;
            v[6] = (float)j / (float)S; v[7] = (float)i / (float)T;
        }
    }
    for (i = 0; i < T; i++)
        for (j = 0; j < S; j++){
            uint16_t a = (uint16_t)(i*(S+1u)+j), b = (uint16_t)(a+1),
                     d = (uint16_t)((i+1u)*(S+1u)+j), e = (uint16_t)(d+1);
            ix[k++] = a; ix[k++] = d; ix[k++] = b;
            ix[k++] = b; ix[k++] = d; ix[k++] = e;
        }
    o = mesh_build(dev, 0x212u, 0x220u, nv, nf, c, ix);
    free(c); free(ix);
    return o;
}
uint32_t com_d3dxmesh_cylinder(uint32_t dev, float r1, float r2, float len,
                               uint32_t slices, uint32_t stacks){
    uint32_t S = slices ? slices : 8u, T = stacks ? stacks : 1u;
    uint32_t nv, nf, o, i, j, k = 0, cb, ct;
    float *c; uint16_t *ix;
    if (S > 512u) S = 512u;
    if (T > 512u) T = 512u;
    nv = (S + 1u) * (T + 1u) + 2u;
    nf = S * T * 2u + 2u * S;
    c = (float *)calloc((size_t)nv * MESH_CANON, sizeof(float));
    ix = (uint16_t *)calloc((size_t)nf * 3u, sizeof(uint16_t));
    if (!c || !ix){ free(c); free(ix); return 0; }
    for (i = 0; i <= T; i++){
        float t = (float)i / (float)T;
        float rad = r1 + (r2 - r1) * t;
        float z = -len * 0.5f + len * t;
        double slope = (T && len != 0.f) ? ((double)(r2 - r1) / (double)len) : 0.0;
        for (j = 0; j <= S; j++){
            double th = 6.28318530717958647692 * (double)j / (double)S;
            float cx = (float)cos(th), sy = (float)sin(th);
            float *v = c + (size_t)(i * (S + 1u) + j) * MESH_CANON;
            float nx = cx, ny = sy, nz = (float)-slope;
            float nl = (float)sqrt((double)(nx*nx + ny*ny + nz*nz));
            if (nl > 1e-6f){ nx /= nl; ny /= nl; nz /= nl; }
            v[0] = cx * rad; v[1] = sy * rad; v[2] = z;      /* axis = Z, like D3DX */
            v[3] = nx; v[4] = ny; v[5] = nz;
            v[6] = (float)j / (float)S; v[7] = t;
        }
    }
    for (i = 0; i < T; i++)
        for (j = 0; j < S; j++){
            uint16_t a = (uint16_t)(i*(S+1u)+j), b = (uint16_t)(a+1),
                     d = (uint16_t)((i+1u)*(S+1u)+j), e = (uint16_t)(d+1);
            ix[k++] = a; ix[k++] = d; ix[k++] = b;
            ix[k++] = b; ix[k++] = d; ix[k++] = e;
        }
    cb = (S + 1u) * (T + 1u);                  /* bottom cap centre (z = -len/2) */
    ct = cb + 1u;                              /* top cap centre               */
    { float *v = c + (size_t)cb * MESH_CANON;
      v[2] = -len * 0.5f; v[4] = 0.f; v[5] = -1.f; v[6] = 0.5f; v[7] = 0.5f; }
    { float *v = c + (size_t)ct * MESH_CANON;
      v[2] =  len * 0.5f; v[4] = 0.f; v[5] =  1.f; v[6] = 0.5f; v[7] = 0.5f; }
    for (j = 0; j < S; j++){
        uint16_t b0 = (uint16_t)j, b1 = (uint16_t)(j + 1u);
        uint16_t t0 = (uint16_t)(T * (S + 1u) + j), t1 = (uint16_t)(t0 + 1u);
        ix[k++] = (uint16_t)cb; ix[k++] = b1; ix[k++] = b0;
        ix[k++] = (uint16_t)ct; ix[k++] = t0; ix[k++] = t1;
    }
    o = mesh_build(dev, 0x212u, 0x220u, nv, nf, c, ix);
    free(c); free(ix);
    return o;
}
/* face count of a mesh object (win32.c builds ppAdjacency from it) */
uint32_t com_d3dxmesh_faces(uint32_t o){ return o ? MESH_NF(o) : 0u; }

/* the cell height the described font renders at (D3DX takes |Height|) */
static uint32_t ft_h(uint32_t o){
    int32_t h = (int32_t)MR32(o + 0x08u);
    if (h < 0) h = -h;
    if (h == 0) h = 12;
    if (h > 1024) h = 1024;
    return (uint32_t)h;
}
static uint32_t ft_ave(uint32_t o){
    uint32_t w = MR32(o + 0x0cu);
    if (w) return w;
    w = ft_h(o) / 2u;
    return w ? w : 1u;
}

/* Pixel-level creation for D3DXCreateTextureFromFileInMemory: the object is
 * the SAME IF_TEX CreateTexture builds (obj+4 width, +8 height, +20 format,
 * +24 levels, +28 Metal id), so GetLevelDesc/GetLevelCount/LockRect answer
 * like a real texture instead of a gap.  `pix` is the level-0 payload when the
 * caller could derive it (a DDS: everything after the 128-byte header), and
 * the upload only happens when the back end exists.  PNG/JPEG/TGA decoding is
 * NOT done here: the object is created with the right geometry and the log
 * says so rather than pretending the bytes were uploaded. */
uint32_t com_d3dxtex_from_mem(uint32_t dev, uint32_t w, uint32_t h, uint32_t levels,
                              uint32_t fmt, const void *pix, uint32_t pixlen, uint32_t iff){
    (void)dev;
    if (!w || !h || w > 8192u || h > 8192u) return 0;
    if (!levels) levels = 1u;
    if (!fmt) fmt = 22u;
    uint32_t t = com_new(IF_TEX, 160u);
    if (!t) return 0;
    MR32(t + 4u) = w; MR32(t + 8u) = h; MR32(t + 20u) = fmt; MR32(t + 24u) = levels;
    /* MEDIDO (notex): o guard `iff==4||2` servia para decidir se havia PIXELS
     * para subir (DDS), mas estava barrando tambem a CRIACAO da textura no back
     * end.  Toda textura vinda de D3DXCreateTexture (bitmaps do SwiffPlayer)
     * saia com +28==0: o objeto existia, o SetTexture chegava, e o draw ficava
     * sem textura (texd contava o buraco).  Criar sempre; o upload dos pixels
     * continua condicionado a existir blob DDS. */
    if (metal_available()){
        uint32_t tid = metal_create_texture_ex(w, h, levels, fmt, 0u);
        MR32(t + 28u) = tid;
        if (tid && pix && pixlen && (iff == 4u || iff == 2u)){
            /* DDS level 0: the surface the header declares; the pitch comes
             * from the format, not from the blob length. */
            unsigned pitch = metal_level_pitch(w, 0u, fmt);
            metal_upload_texture(tid, 0u, pix, pitch, w, h, fmt); }
        if (tid) texrep_created(tid, w, h, levels, fmt, 0u, 1u);
    }
    return t;
}

/* ---- D3DX surface uploads (card t_9959ae01) -------------------------------
 * D3DXLoadSurfaceFromMemory is how a renderer fills a texture it just created:
 * the destination is a surface object, its level buffer is the one LockRect
 * hands out (texture + 32 + 4*level), and the pixels are the caller's.  The
 * copy is row by row with the SOURCE pitch, because the source rectangle can
 * be a window into a bigger bitmap.  When the back end is there the level goes
 * to the GPU as well, so a later SetTexture binds real content. */
static uint32_t tex_level_of(uint32_t t, uint32_t sf){
    for (uint32_t k = 0; k < 10u; k++)
        if (MR32(t + 64u + 4u * k) == sf) return k;
    return 0u; }
static int com_valid(uint32_t o);            /* defined further down */
static int rng_ok(uint32_t a, uint32_t n){   /* is [a, a+n) inside committed memory? */
    if (!a) return 0;
    return mem_is_committed(a) && (!n || mem_is_committed(a + n - 1u)); }
int com_d3dx_upload_surface(uint32_t dsurf, uint32_t srcmem, uint32_t srcfmt,
                            uint32_t srcpitch, uint32_t drect, uint32_t srect){
    (void)srcfmt;
    if (!dsurf || !com_valid(dsurf) || !srcmem) return 0x8876086cu;   /* INVALIDCALL */
    uint32_t t = CH_PARENT(dsurf);
    uint32_t level = 0;
    if (!t || !com_valid(t)){ t = 0; }                                 /* a plain surface */
    if (t) level = tex_level_of(t, dsurf);
    uint32_t w = t ? MR32(t + 4u) : MR32(dsurf + 4u);
    uint32_t h = t ? MR32(t + 8u) : MR32(dsurf + 8u);
    uint32_t fmt = t ? MR32(t + 20u) : MR32(dsurf + 20u);
    uint32_t mid = t ? MR32(t + 28u) : MR32(dsurf + 28u);
    if (!w || !h) return 0x8876086cu;
    if (level > 7u) level = 7u;
    uint32_t lw = w >> level, lh = h >> level;
    if (!lw) lw = 1; if (!lh) lh = 1;
    uint32_t pitch = metal_available() ? metal_level_pitch(w, level, fmt) : 0;
    if (!pitch) pitch = lw * 4u;
    /* destination window: a NULL pDestRect is the whole level */
    uint32_t dw = lw, dh = lh, dx = 0, dy = 0;
    if (rng_ok(drect, 16)){
        int32_t l = (int32_t)MR32(drect), tp = (int32_t)MR32(drect + 4u);
        int32_t rr = (int32_t)MR32(drect + 8u), bt = (int32_t)MR32(drect + 12u);
        if (rr > l && bt > tp){ dx = (uint32_t)l; dy = (uint32_t)tp;
                                dw = (uint32_t)(rr - l); dh = (uint32_t)(bt - tp); } }
    if (dx + dw > lw) dw = lw > dx ? lw - dx : 0;
    if (dy + dh > lh) dh = lh > dy ? lh - dy : 0;
    if (!dw || !dh) return 0;
    uint32_t spitch = srcpitch ? srcpitch : pitch;
    /* where the pixels go: the texture's own level buffer (LockRect's slot) */
    uint32_t slot = t ? (t + 32u + 4u * level) : (dsurf + 32u + 4u * level);
    uint32_t buf = MR32(slot);
    if (!buf){ buf = gbuf_alloc(pitch * lh + 64u); if (!buf) return 0x8007000eu;
               MR32(slot) = buf; }
    for (uint32_t y = 0; y < dh; y++){
        uint32_t so = srcmem + (y + dy) * spitch;
        uint32_t dof = (uint32_t)buf + (y + dy) * pitch + dx * 4u;
        if (!rng_ok(so, spitch) || !rng_ok(dof, pitch)) continue;
        memcpy(g_mem + dof, g_mem + so, spitch < pitch ? spitch : pitch); }
    if (metal_available() && mid){
        void metal_upload_texture_face(unsigned, unsigned, unsigned, const void *,
                                       unsigned, unsigned, unsigned, unsigned);
        metal_upload_texture_face(mid, level, 0u, g_mem + buf, pitch, dw, dh, fmt); }
    static unsigned ulog = 0;
    if (ulog < 40){ ulog++;
        fprintf(stderr, "[d3dx] upload surface 0x%08x (tex 0x%08x level %u) %ux%u at %u,%u "
                        "pitch=%u -> buffer 0x%08x%s\n", dsurf, t, level, dw, dh, dx, dy, spitch, buf,
                mid ? " [GPU]" : " (no back end)"); }
    return 0; }
int com_d3dx_copy_surface(uint32_t dsurf, uint32_t ssurf){
    if (!dsurf || !ssurf || !com_valid(dsurf) || !com_valid(ssurf)) return 0;
    uint32_t st = CH_PARENT(ssurf), dt = CH_PARENT(dsurf);
    if (!st || !dt) return 0;
    uint32_t slev = tex_level_of(st, ssurf), dlev = tex_level_of(dt, dsurf);
    uint32_t sbuf = MR32(st + 32u + 4u * slev), dbuf = MR32(dt + 32u + 4u * dlev);
    uint32_t w = MR32(st + 4u), h = MR32(st + 8u), fmt = MR32(st + 20u);
    if (!sbuf || !w || !h) return 0;                       /* nothing readable */
    uint32_t pitch = metal_available() ? metal_level_pitch(w, 0u, fmt) : w * 4u;
    if (!dbuf){ dbuf = gbuf_alloc(pitch * h + 64u); if (!dbuf) return 0;
                MR32(dt + 32u + 4u * dlev) = dbuf; }
    if (rng_ok(sbuf, pitch * h)) memcpy(g_mem + dbuf, g_mem + sbuf, pitch * h);
    uint32_t dmid = MR32(dt + 28u);
    if (metal_available() && dmid){
        void metal_upload_texture_face(unsigned, unsigned, unsigned, const void *,
                                       unsigned, unsigned, unsigned, unsigned);
        metal_upload_texture_face(dmid, dlev, 0u, g_mem + dbuf, pitch, w, h, fmt); }
    return 1; }

/* ---- PNG pixels for D3DXCreateTextureFromFileInMemory (card t_65d3172d) ----
 * The object was built with the geometry the header declares and then left
 * empty ("pixels not decoded"), so a renderer that binds it binds nothing.
 * D3DXCreateTextureFromFileInMemory takes no size: the file's size IS the
 * texture's size, and the file's colour type is converted into the format the
 * caller asked for.  This does the same, into the level-0 buffer that LockRect
 * hands out (t + 32 + 4*level), and uploads when there is a back end.
 * JPEG stays undecoded and says so: there is no JPEG decoder in this tree and
 * a wrong guess would look like a rendering bug, not a missing decoder. */
unsigned *png_decode_bgra32(const unsigned char *d, size_t n, unsigned *ow,
                            unsigned *oh, char *err, size_t errsz);
uint32_t com_d3dxtex_set_png(uint32_t t, uint32_t src, uint32_t len){
    static unsigned nlog = 0;
    if (!t || !com_valid(t) || !src || !len) return 0;
    if (!mem_is_committed(src)) return 0;
    /* the blob can have pages that were never touched (the 1 MB minimap DDS
     * is served that way), so copy page by page and zero what is not there */
    unsigned char *host = malloc(len);
    if (!host) return 0;
    for (uint32_t i = 0; i < len; i += 4096u){
        uint32_t k = (len - i) < 4096u ? (len - i) : 4096u;
        if (mem_is_committed(src + i)) memcpy(host + i, g_mem + src + i, k);
        else memset(host + i, 0, k); }
    unsigned w = 0, h = 0; char err[80]; err[0] = 0;
    unsigned *px = png_decode_bgra32(host, len, &w, &h, err, sizeof err);
    free(host);
    if (!px){
        if (nlog < 8){ nlog++;
            fprintf(stderr, "[d3dx] png decode FAILED for texture 0x%08x (%u bytes): %s\n",
                    t, len, err[0] ? err : "?"); }
        return 0; }
    uint32_t tw = MR32(t + 4u), th = MR32(t + 8u), fmt = MR32(t + 20u);
    if (!tw || !th){ tw = w; th = h; MR32(t + 4u) = w; MR32(t + 8u) = h; }
    if (fmt != 22u) fmt = 21u;                 /* both are 4 bytes per pixel */
    MR32(t + 20u) = fmt;
    uint32_t pitch = tw * 4u;
    uint32_t buf = MR32(t + 32u);
    /* (card t_060d786d) reaproveita o buffer so' se ele for DESTE runtime:
     * rng_ok(a,n) olha apenas as duas pontas do intervalo, e qualquer ponteiro
     * dentro do heap do guest (que o bump commita em blocos) passa nesse teste.
     * Foi assim que o decode escreveu os PNGs por cima dos nos da lista do
     * RendDX9 quando a arena do gbuf cruzou a do heap.  Fora da janela do gbuf,
     * aloca um novo. */
    if (buf && !(buf >= GBUF_BASE && (uint64_t)buf + (uint64_t)pitch * th <= (uint64_t)gbuf_ptr))
        buf = 0;
    if (!buf || !rng_ok(buf, pitch * th)){ buf = gbuf_alloc(pitch * th + 64u);
                                           if (!buf){ free(px); return 0; }
                                           MR32(t + 32u) = buf; }
    /* nearest neighbour when the caller's texture is not the file's size: it is
     * a size conversion, and saying so is better than pretending it filtered */
    uint32_t sum = 2166136261u;
    for (uint32_t y = 0; y < th; y++){
        uint32_t sy = (h == th) ? y : (y * h) / th;
        if (sy >= h) sy = h - 1u;
        for (uint32_t x = 0; x < tw; x++){
            uint32_t sx = (w == tw) ? x : (x * w) / tw;
            if (sx >= w) sx = w - 1u;
            uint32_t c = px[(size_t)sy * w + sx];
            MR32(buf + y * pitch + x * 4u) = c;
            sum = (sum ^ c) * 16777619u;
        }
    }
    if (metal_available()){
        uint32_t tid = MR32(t + 28u);
        if (!tid) tid = metal_create_texture_ex(tw, th, 1u, fmt, 0u);
        if (tid){ MR32(t + 28u) = tid;
            void metal_upload_texture(unsigned, unsigned, const void *, unsigned,
                                      unsigned, unsigned, unsigned);
            metal_upload_texture(tid, 0u, g_mem + buf, pitch, tw, th, fmt); } }
    if (nlog < 12){ nlog++;
        fprintf(stderr, "[d3dx] png decode %ux%u -> texture 0x%08x %ux%u fmt=%u"
                        " level0=0x%08x pitch=%u fnv=%08x%s\n",
                w, h, t, tw, th, fmt, buf, pitch, sum,
                metal_available() ? " [GPU]" : " (no back end)"); }
    if (ENVC("PNGDUMP")){
        char path[160];
        snprintf(path, sizeof path, "/tmp/bfh_png_%08x.ppm", t);
        FILE *f = fopen(path, "wb");
        if (f){ fprintf(f, "P6\n%u %u\n255\n", tw, th);
            for (uint32_t y = 0; y < th; y++) for (uint32_t x = 0; x < tw; x++){
                uint32_t c = MR32(buf + y * pitch + x * 4u);
                unsigned char rgb[3] = { (unsigned char)(c >> 16),
                                         (unsigned char)(c >> 8),
                                         (unsigned char)c };
                fwrite(rgb, 1, 3, f); }
            fclose(f); } }
    free(px);
    return 1;
}

 /* ---- DxDiag: the DirectX version probe (BFH F2) ---------------------------
 * The renderer asks Windows which DirectX is installed before it touches
 * Direct3DCreate9.  Here the runtime is the Direct3D implementation, so the
 * answer it gives is the capability it really provides (vs_3_0/ps_3_0 are
 * declared by this file's caps): 9.0c.  Only the properties the lifted
 * renderer reads are answered; anything else fails like a missing property.
 * Guest object layout: obj+4 = role (0 root, 1 DxDiag_SystemInfo,
 * 2 DxDiag_DisplayDevices.0, 3 other child). */
#define DXROLE(o)  ((o) ? MR32((o)+4u) : -1)
#define VT_UI4_ 0x13u
#define VT_BSTR_ 0x08u
#define E_FAIL_ 0x80004005u
static uint32_t bstr_new(const char *s){
    uint32_t n = (uint32_t)strlen(s), p = com_alloc(4u + 2u*(n+1u));
    if (!p) return 0;
    MR32(p) = n*2u;                                   /* BSTR byte length prefix */
    for (uint32_t i = 0; i < n; i++) MR16(p + 4u + 2u*i) = (uint16_t)(unsigned char)s[i];
    MR16(p + 4u + 2u*n) = 0;
    return p + 4u;
}
static void var_reset(uint32_t pv){
    if (!pv) return;
    mem_commit(pv, 16);
    for (int i = 0; i < 16; i += 4) MR32(pv + (uint32_t)i) = 0;
}
static void var_ui4(uint32_t pv, uint32_t v){
    if (!pv) return; var_reset(pv);
    MR16(pv) = VT_UI4_; MR32(pv + 8u) = v;
}
static void var_bstr(uint32_t pv, const char *s){
    if (!pv) return; var_reset(pv);
    MR16(pv) = VT_BSTR_; MR32(pv + 8u) = bstr_new(s);
}
static int wstr_is(uint32_t p, const char *a){
    if (!p || !mem_is_committed(p + 2u*(uint32_t)strlen(a))) return 0;
    for (uint32_t i = 0; a[i]; i++)
        if (MR16(p + 2u*i) != (uint16_t)(unsigned char)a[i]) return 0;
    return MR16(p + 2u*(uint32_t)strlen(a)) == 0;
}
static const char *wstr_tmp(uint32_t p, char *buf, int n){
    int i = 0;
    if (!p) { buf[0] = 0; return buf; }
    for (; i < n-1; i++){ uint16_t ch = MR16(p + 2u*(uint32_t)i); if (!ch) break; buf[i] = (char)(ch & 0xff); }
    buf[i] = 0; return buf;
}
uint32_t com_dxdiag_create(void){
    uint32_t o = com_new(IF_DXDIAG, 16u);
    if (o) MR32(o + 4u) = 0;
    if (ENVC("F2_DXDIAGLOG")) fprintf(stderr, "com: IDxDiagProvider 0x%08x\n", o);
    return o;
}
static uint32_t dxdiag_child(uint32_t role){
    uint32_t o = com_new(IF_DXDIAGC, 16u);
    if (o) MR32(o + 4u) = role;
    if (ENVC("F2_DXDIAGLOG")) fprintf(stderr, "com: IDxDiagContainer 0x%08x (role %u)\n", o, role);
    return o;
}
/* the property table this renderer actually reads */
static uint32_t dxdiag_getprop(uint32_t self, uint32_t pname, uint32_t pvar){
    char nm[80]; wstr_tmp(pname, nm, (int)sizeof nm);
    if (ENVC("F2_DXDIAGLOG")) fprintf(stderr, "  [dxdiag] GetProp(\"%s\") on role %d (caller 0x%08x)\n", nm, DXROLE(self), g_com_cpu ? g_com_cpu->eip : 0u);
    if (!strcmp(nm,"dwDirectXVersionMajor")){ var_ui4(pvar, 9u);  return 0; }
    if (!strcmp(nm,"dwDirectXVersionMinor")){ var_ui4(pvar, 0u);  return 0; }
    if (!strcmp(nm,"szDirectXVersionLetter")){ var_bstr(pvar, "c"); return 0; }
    if (!strcmp(nm,"szDisplayMemoryEnglish")){
        /* what our device really has to spend on textures: the D3D9 caps
         * report the same number through GetAvailableTextureMem */
        var_bstr(pvar, "512.0 MB"); return 0; }
    if (!strncmp(nm,"szDirectXVersion",16) && !strcmp(nm,"szDirectXVersionEnglish")){
        var_bstr(pvar, "DirectX 9.0c"); return 0; }
    var_reset(pvar);
    return E_FAIL_;
}
static uint32_t dxdiag_getchild(uint32_t self, uint32_t pname, uint32_t pout){
    (void)self;
    char nm[80]; wstr_tmp(pname, nm, (int)sizeof nm);
    if (ENVC("F2_DXDIAGLOG")) fprintf(stderr, "  [dxdiag] GetChildContainer(\"%s\") (caller 0x%08x)\n", nm, g_com_cpu ? g_com_cpu->eip : 0u);
    uint32_t role = 3;
    if (!strcmp(nm,"DxDiag_SystemInfo"))            role = 1;
    else if (!strcmp(nm,"DxDiag_DisplayDevices.0")) role = 2;
    else if (strncmp(nm,"DxDiag_",7)){ if (pout) MR32(pout) = 0; return E_FAIL_; }
    /* a plain "DxDiag_DisplayDevices" is the container the renderer walks to
     * fill its display-device info block; hand it out as a generic child. */
    uint32_t o = dxdiag_child(role), pp = pout;
    if (!pp) return E_FAIL_;
    mem_commit(pp, 4); MR32(pp) = o;
    return o ? 0u : E_FAIL_;
}

#define PSCUBE 256   /* must MATCH metal.m: cube ps variant */
uint64_t g_com_calls=0, g_com_unimpl=0;
/* per-method call counter: the work list for the render layer */
#define MSTAT_IF 20
#define MSTAT_M  128
static uint64_t g_mstat[MSTAT_IF][MSTAT_M];
static uint64_t g_present=0, g_draw=0;
static uint32_t g_d3d9=0, g_dev=0, g_cur_decl=0, g_cur_fvf=0, g_cur_tex=0;

/* ---------------- vertex shader (interpreted on the CPU) ----------------
 * NFSU2 does all its drawing with DrawPrimitiveUP and the positions are RAW
 * (POSITION, not POSITIONT): placing them correctly on screen requires
 * running the vertex shader.  See runtime/vsemu.c                     */
#define MAXVS 1024
static VSProg  *g_vsprog[MAXVS];
static unsigned g_vsprogn = 1;          /* 0 = "no shader" */
void mprot_arm(uint32_t);
/* CoreAudio output (runtime/audio.m) */
int      audio_register(uint32_t data, uint32_t bytes, uint32_t rate,
                        uint32_t chans, uint32_t bits);
void     audio_play(int id, int loop);
void     audio_stop(int id);
uint32_t audio_cursor(int id);
void     audio_set_volume(int id, long millibel);
void     audio_init(void);
void     audio_report(void);
void cov_reset(void);
static VSConst  g_vsk;                  /* c#/i#/b# constant file */
static unsigned g_cur_vs = 0;
static uint64_t g_vs_draws = 0, g_ff_draws = 0;
static uint64_t g_v_in = 0, g_v_out = 0, g_v_badw = 0;
static uint64_t g_tex_fail = 0;
static uint64_t g_dikey_calls=0, g_dikey_hits=0;
static uint64_t g_mat_ok=0, g_mat_bad=0;
static uint64_t g_di_enum=0, g_di_objs=0;
/* --- vertex/index buffer draw path (3D models) ------------------
 * The game draws 3D geometry with DrawIndexedPrimitive; the UI with
 * DrawPrimitiveUP.  While this path was not implemented ALL 3D model
 * geometry (including the car in the menu) was silently dropped.   */
static uint32_t g_ss_vb = 0, g_ss_off = 0, g_ss_stride = 0;
/* card t_6044a132: D3D9 permite declaracao MULTI-STREAM (POSITION0 no
 * stream 0, POSITION1 no stream 1, NORMAL0 no stream 3 ...).  Ate agora
 * so' o stream 0 era guardado.  Guarda os quatro: o probe STRMLOG le o
 * cabecalho do VB de cada um e o render pode juntar os componentes. */
static uint32_t g_ss_n_vb[4], g_ss_n_off[4], g_ss_n_stride[4];

static void decl_fetch(uint32_t addr, unsigned type, float out[4]);
/* card t_6044a132 — POSICAO MULTI-STREAM.
 * MEDIDO (probe STRMLOG/DECLRAW, present 760/850): a declaracao do passe do
 * mundo em rt27 (0x300169d0 / 0x300143e0, stride 12) e' uma
 * D3DVERTEXELEMENT9 de VERDADE (iface=9, size=48, 5 elementos + END) e ela
 * reparte a posicao entre QUATRO streams:
 *   elem0 stream0 of0  SHORT2  usage 0/0   -> x e z (indices da grade)
 *   elem1 stream0 of4  FLOAT2 usage 5/0   -> uv (x/128, z/128)
 *   elem2 stream1 of0  FLOAT1 usage 0/1   -> y (altura, unidades de mundo)
 *   elem3 stream2 of0  FLOAT4 usage 0/2   -> (nao usado pela posicao)
 *   elem4 stream3 of0  FLOAT3 usage 3/0   -> normal
 * O parser antigo so' olhava o stream 0 (`if (st != 0) continue`), entao a
 * posicao saia (x, z, 0): a malha deitada no plano z=0, um sliver.
 * Aqui a leitura junta os componentes de cada stream, no vertice certo. */
static float g_posv[4096*3];      /* posicao por vertice do draw corrente */
static int   g_posv_n = 0;        /* == nv quando valida (draw_up a consome) */
static int   g_strmscale = -1;    /* indice -> unidade de mundo (medido: 4) */
typedef struct { uint32_t stream, off; unsigned type, ui; } PosEl;
static int decl_pos_elems(uint32_t decl, PosEl out[4]){
    int n = 0;
    if (!decl || !mem_is_committed(decl + 8)) return 0;
    uint32_t ep = MR32(decl + 4), bytes = MR32(decl + 8);
    if (!ep || !mem_is_committed(ep)) return 0;
    for (uint32_t k = 0; k < 16u && n < 4; k++){
        uint32_t e = ep + 8u*k;
        if (bytes && 8u*(k+1u) > bytes) break;
        if (!mem_is_committed(e + 7)) break;
        unsigned st = MR16(e), ty = MR8(e + 4), us = MR8(e + 6);
        if (st == 0xFFu && ty == 17u) break;
        if (us != 0u) continue;                       /* POSITION only */
        out[n].stream = st; out[n].off = MR16(e + 2);
        out[n].type = ty;   out[n].ui = MR8(e + 7); n++;
    }
    return n;
}
/* 1 = a posicao tem componente em stream != 0 (precisa da leitura conjunta) */
static int decl_pos_multistream(uint32_t decl, PosEl pe[4], int *npe){
    /* (card t_c722120a) KNOB DE INVESTIGACAO, DEFAULT OFF -- decisao do dono.
     *
     * O conserto do card t_6044a132 (commit a2eb1a1) ligou a leitura conjunta
     * da posicao multi-stream por DEFAULT.  Medido no frame 850 da mesma build
     * limpa, mesmo present, mesma config do gate do mapa:
     *
     *   multi-stream ON  (como a2eb1a1 entregou) -> md5 53a29ffa, 15.397 cores:
     *       bloco retangular isolado, faces laterais cinza chapado, horizonte
     *       inclinado, SEM ceu -- camera CLARAMENTE FORA do mundo.
     *   multi-stream OFF (este default)          -> md5 71da44385f, 18.398 cores:
     *       cena de jogo vista de dentro: pico com neve, encostas, agua,
     *       skybox e faixa de ceu no topo -- camera DENTRO do mundo.
     *
     * Logo o "conserto" piora a imagem: o gate do mapa exige 71da44385f.
     * Fica como knob para investigacao: DECLMS=1 liga o comportamento antigo.
     * Sem a variavel (ou 0/vazio) a posicao volta a ser lida so do stream 0. */
    { const char *e = ENVC("DECLMS");
      if (!e || !*e || atoi(e) == 0){ if (npe) *npe = 0; return 0; } }
    int n = decl_pos_elems(decl, pe);
    *npe = n;
    if (n <= 0) return 0;
    int maxs = 0;
    for (int i = 0; i < n; i++) if ((int)pe[i].stream > maxs) maxs = (int)pe[i].stream;
    return maxs > 0;
}
static int strmscale(void){
    if (g_strmscale < 0){ const char *e = ENVC("STRMSCALE");
        g_strmscale = (e && *e) ? atoi(e) : 4;
        if (g_strmscale <= 0) g_strmscale = 1; }
    return g_strmscale;
}
/* posicao do vertice `gi` (indice do VB; basev soma) lendo cada componente no
 * stream que a declaracao manda.  Devolve 1 quando conseguiu. */
static int posv_fill(uint32_t gi, uint32_t basev, const PosEl *pe, int npe, float o[3]){
    float c[4][4];
    for (int i = 0; i < 4; i++){ c[i][0]=c[i][1]=c[i][2]=0.f; c[i][3]=1.f; }
    int got0 = 0;
    for (int i = 0; i < npe && i < 4; i++){
        uint32_t s = pe[i].stream;
        if (s > 3u) continue;
        uint32_t vb = g_ss_n_vb[s];
        if (!vb || !mem_is_committed(vb + 11u)) continue;
        uint32_t dp = MR32(vb + 8), st = g_ss_n_stride[s], of = g_ss_n_off[s];
        if (!dp || !st) continue;
        uint32_t a = dp + of + (basev + gi) * st + pe[i].off;
        if (!mem_is_committed(a + 3u)) continue;
        decl_fetch(a, pe[i].type, c[i]);
        if (i == 0) got0 = 1;
    }
    if (!got0) return 0;
    float S = (float)strmscale();
    if (pe[0].type == 6){                 /* SHORT2: x,z como indices da grade */
        o[0] = c[0][0] * S; o[2] = c[0][1] * S; o[1] = 0.f;
    } else if (pe[0].type == 4){          /* D3DCOLOR: xz 16.8 + FLOAT1 y*256 */
        o[0] = c[0][0]; o[2] = c[0][2]; o[1] = c[0][1];
    } else {                              /* FLOATn: x,y,z direto */
        o[0] = c[0][0]; o[1] = c[0][1]; o[2] = c[0][2];
    }
    for (int i = 1; i < npe && i < 4; i++){
        if (pe[i].ui == 1u){ o[1] = c[i][0]; break; }   /* POSITION1 = y */
    }
    return 1;
}
/* estatistica por draw (probe MPOS=1), preenchida pelo scatter */
static struct { int on; uint32_t decl; int draws; float amn, amx, bmn, bmx, ymn, ymx;
                float ox, oz; } g_mpos = { 0, 0, 0, 1e30f, -1e30f, 1e30f, -1e30f, 1e30f, -1e30f, 0.f, 0.f };
static void mpos_note(const PosEl *pe, int npe, uint32_t gi, uint32_t basev){
    if (!g_mpos.on) { const char *e = ENVC("MPOS"); g_mpos.on = (e && *e) ? 1 : 0; }
    if (!g_mpos.on || npe <= 0) return;
    uint32_t s = pe[0].stream;
    if (s > 3u) return;
    uint32_t vb = g_ss_n_vb[s];
    if (!vb || !mem_is_committed(vb + 11u)) return;
    uint32_t dp = MR32(vb + 8), st = g_ss_n_stride[s], of = g_ss_n_off[s];
    if (!dp || !st) return;
    uint32_t a = dp + of + (basev + gi) * st + pe[0].off;
    if (!mem_is_committed(a + 3u)) return;
    float v[4]; decl_fetch(a, pe[0].type, v);
    if (v[0] < g_mpos.amn) g_mpos.amn = v[0];
    if (v[0] > g_mpos.amx) g_mpos.amx = v[0];
    if (v[1] < g_mpos.bmn) g_mpos.bmn = v[1];
    if (v[1] > g_mpos.bmx) g_mpos.bmx = v[1];
    g_mpos.decl = g_cur_decl;
}
static uint32_t g_ib_obj = 0;
static uint32_t g_idx_scratch = 0;
static uint64_t g_dip_draws = 0, g_dip_skip = 0, g_dip_tris = 0;
/* TEXDRAWN: draws do frame com textura ligada no instante do draw */
unsigned long long g_tex_drawn = 0, g_draw_total = 0;
static uint32_t *g_lk_tid=0; static unsigned *g_lk_cnt=0; static uint64_t *g_lk_byt=0;
static uint32_t *g_lock_obj=0; static unsigned *g_lock_cnt=0; static int g_lock_n=0;
static uint64_t g_snd_bytes=0, g_snd_nonzero=0, g_snd_zero=0, g_snd_play=0;
static uint32_t g_cur_rt = 0;
/* card t_0f2b6f29: last render target that received geometry this frame --
 * the composite into the back buffer binds it (SetTexture for it never comes) */
static uint32_t g_last_scn_rt = 0;
/* card t_f6fa51c0: the composite has to sample the target that holds the LEVEL.
 * Measured on the 66-draw frame (present 760): the level pass writes rt26
 * (32 draws, 1.116.589 px of heightfield) and then rt27 (33 draws = the same
 * 32 + the background container 0x300029c0, nv=1500, 11.299.666 px = 12.3
 * screens, drawn LAST).  g_last_scn_rt therefore points at the target the
 * background just covered.  These two track, per present, the FIRST target that
 * received scene geometry and the target that took the background object
 * (g_scn_pdraw, the eye-inside perspective fit), so the composite can prefer
 * the level target when the last one is the background's. */
static uint32_t g_scn_first_rt = 0, g_scn_bg_rt = 0;
/* card t_e04b4821: 1 = o backdrop deste present foi para o plano FAR (z=w),
 * entao ele NAO cobre mais o nivel e o desvio COMPBG (que existe para o caso
 * "o fundo cobriu o target") nao deve disparar. */
static int g_scn_bg_far = 0;
static int COMPDBG_ON(void){ static int v = -1; if (v < 0){ const char *e = getenv("COMPDBG"); v = (e && *e && *e != '0'); } return v; }
/* card t_0f2b6f29: world vertex pipeline counters (defined here because
 * com_census_frame, above draw_up, reports them) */
/* g_scn_* declarados no topo (o FXSITE, mais acima, precisa deles) */
/* D3DRENDERSTATETYPE values; the defaults are D3D9's initial state */
/* Resolutions offered in the game's settings menu (desktop last). */
/* The game's OWN internal resolution table.  Measured experimentally:
 * g_RacingResolution in the registry is an index into this table; 6 and
 * above OVERRUN the game's own array (CreateDevice received garbage like
 * 8126268x268571776).  Earlier 12 modes were advertised here, so the
 * settings menu showed more than the 6 rows the game supports and picking
 * an extra row caused an array overrun -> crash.  Vanilla NFSU2 supports
 * only 4:3/5:4; there is no widescreen. */
/* Why we do not extend the table: ADVERTISING a 7th mode overruns the
 * game's own array and produces a garbage size (8126268x268571776 every
 * time); the game keeps it and creates its render targets at that size.
 * Patching the table in guest memory was tried too; it could not be found
 * as a contiguous {w,h} array.  So the row count stays at 6; only the
 * LABELS and the real device size are ours. */
/* --- Resolution rows in the settings menu ---------------------------
 * The game's internal table (g_RacingResolution 0..5, selected row
 * [0x870d1c]) is fixed and all 4:3.  The menu text comes from READY-MADE
 * strings in .rdata (sub_0049b690: row -> "640x480".."1600x1200"; display
 * only, the size is not read from this text).  The EnumAdapterModes list
 * only decides which rows CAN BE SELECTED: the game looks up the table
 * value in the list.  Measured (2026-09-27, the user's display): with the
 * list replaced by the labels the arrows could not reach any row; before
 * that, because the desktop mode was reported as 1920x1080, the 1600x1200
 * row (the so-called "1080p") could never be selected.
 *
 * Layout: list = the game's table (all 6 rows selectable), desktop
 * mode >= 1600x1200, the menu strings are rewritten in memory and the
 * device is set up at the row's REAL resolution (aspect difference Hor+,
 * res_pick).  Text slots are 8/8/12/12/12/12 bytes: short labels for the
 * first two rows.
 * NOWIDE=1: the game's original table and strings. */
static const uint32_t g_tbl[6][2] = {
    {640,480},{800,600},{1024,768},{1280,960},{1280,1024},{1600,1200},
};
static uint32_t g_modes[6][2] = {
    {1280,720},{1920,1080},{2560,1440},{0,0},{3840,2160},{1600,1200},
};
#define ROW_NATIVE 3
static const uint32_t g_lbl_addr[6] = {0x0078fa1cu,0x0078fa14u,0x0078fa08u,0x0078f9fcu,0x0078f9f0u,0x0078f9e4u};
static const uint32_t g_lbl_cap[6]  = {8,8,12,12,12,12};
static void label_put(int row, const char *txt){
    uint32_t a = g_lbl_addr[row], n = (uint32_t)strlen(txt);
    if (n + 1 > g_lbl_cap[row] || !mem_is_committed(a) || !mem_is_committed(a + g_lbl_cap[row] - 1)) return;
    /* is the expected original text in place (do not write into another EXE version) */
    uint8_t c0 = MR8(a);
    if (!(c0 >= '0' && c0 <= '9')) return;
    memset(g_mem + a, 0, g_lbl_cap[row]); memcpy(g_mem + a, txt, n);
}
static int g_cur_row = -1;             /* the game's active row (-1 = unknown) */
static int g_row4_on = 1;              /* is the 4K row selectable (see modes_refresh) */
static int modemap_on(void){ return !ENVC("NOWIDE"); }
/* The rows are derived from the VIEW's (window / full screen) aspect:
 * "1080p" = 1080 lines at the view's aspect.  So the drawable fills the
 * window without bars, and the resolution only changes the quality.  The
 * "Screen" row is the view's own pixel count (1:1, 9 MP upper limit);
 * 1600x1200 stays 4:3 on purpose (the original look, bars at the sides). */
static void modes_refresh(void){
    unsigned vw = 0, vh = 0;
    void metal_view_size(unsigned*, unsigned*); metal_view_size(&vw, &vh);
    if (!vw || !vh){ vw = 2560; vh = 1600; }
    static const unsigned hts[6] = {720, 1080, 1440, 0, 2160, 0};
    for (int i = 0; i < 6; i++){
        if (!hts[i]) continue;
        unsigned hh = hts[i], ww = (unsigned)((double)hh * vw / vh + 0.5) & ~1u;
        g_modes[i][0] = ww; g_modes[i][1] = hh;
    }
    /* NFSU2_RENDER (widescreen.c): backing pixels, panel pixels or a scale.
     * NFSMAXPIX bounds the size at a scale of 1 and below; a scale above 1 is
     * chosen to go beyond it and multiplies the bounded size (bounded after
     * the scale, 150% and 200% both came out at ~104% on a 4K screen), up to
     * 8192 a side: WebGPU's default texture limit (gpu/index.ts asks for no
     * more). */
    double rf = ws_render_factor(), up = rf > 1.0 ? rf : 1.0;
    double dw = vw * rf / up, dh = vh * rf / up;
    double maxpix = ws_max_pixels();
    if (maxpix > 1.0e5 && dw * dh > maxpix){ double k = sqrt(maxpix / (dw * dh)); dw *= k; dh *= k; }
    dw *= up; dh *= up;
    if (dw > 8192.0 || dh > 8192.0){ double k = 8192.0 / (dw > dh ? dw : dh); dw *= k; dh *= k; }
    unsigned w = (unsigned)dw & ~1u, h = (unsigned)dh & ~1u;
    g_modes[ROW_NATIVE][0] = w; g_modes[ROW_NATIVE][1] = h;
    /* The 4K row only if the display can show it (screen row >= 2160).
     * On a smaller display (MacBook ~3K) 4K was shown downscaled: ~1.6x
     * the pixels, no gain on screen, the laptop heats up (user request
     * 2026-10-14).  The row cannot be removed (the table has 6 rows); it is
     * reported to the game as NOT SELECTABLE: EnumAdapterModes does not
     * return 1280x1024 in its 5th entry.  Read from the game code:
     * sub_005be5a0 marks availability ([0x86e880+4*row]) by looking up the
     * table value in the list, sub_0049b600 skips an unavailable row with
     * the arrows, sub_005be690 drops to the next available row below when
     * the saved row is unavailable (4K -> screen).  If this row is reached
     * anyway, the screen resolution and its label are used. */
    g_row4_on = 2160u <= h;
    if (!g_row4_on){ g_modes[4][0] = w; g_modes[4][1] = h; }
    if (!modemap_on()) return;
    static const char *fixed[6] = {"720p","1080p","1440p",0,"4K","1600x1200"};
    char nb[16];
    for (int i = 0; i < 6; i++){
        if (fixed[i] && (i != 4 || g_row4_on)) label_put(i, fixed[i]);
        else { snprintf(nb, sizeof nb, "%ux%u", w, h); label_put(i, nb); }
    }
}
static const uint32_t *mode_label(unsigned i){
    if (!modemap_on()) return g_tbl[i];
    if (i == ROW_NATIVE && !g_modes[i][0]) modes_refresh();
    return g_modes[i];
}
static int tbl_row(uint32_t w, uint32_t h){
    for (int i = 0; i < 6; i++) if (g_tbl[i][0] == w && g_tbl[i][1] == h) return i;
    return -1;
}

uint32_t g_rs[256] = {0};        /* also read by d3dx_hle.c's in-line no-op check */
/* RSLOG=1: measure WHICH render states the game sets.  Instead of applying
 * a state we do not handle on a blind guess, first confirm it is used. */
static uint32_t g_rs_hits[256] = {0};
static uint32_t g_rs_vals[256][4];        /* first 4 distinct values */
static uint8_t  g_rs_nval[256] = {0};

/* ---- D3D9 state blocks ------------------------------------------------
 * The game records state with BeginStateBlock/EndStateBlock, then saves
 * and restores it around effect passes with Capture/Apply (in the trace
 * 367 recordings, 418 Captures, 326 Applies).  These used to come back as
 * EMPTY objects, so Apply restored nothing: blend mode, alpha test and
 * texture stage operations leaked over from the previous pass -> overly
 * bright light streaks and wrongly dark surfaces. */
#define MAXSB     512
#define MAXSBREC  128
typedef struct { uint32_t magic; uint32_t a[8]; int nargs; } SBRec;
typedef struct { SBRec r[MAXSBREC]; int n; int used; } SBlock;
static SBlock  g_sb[MAXSB];
static int     g_sbn = 1;          /* 0 = invalid */
int     g_sb_rec = 0;       /* block being recorded, 0 = not recording (read by d3dx_hle.c) */
int     g_sb_replay = 0;
static uint64_t g_sb_applied = 0, g_sb_captured = 0, g_sb_dropped = 0, g_sb_full = 0;

/* Raw state shadows: Capture reads from these (the values the game SET). */
static uint32_t g_raw_vs = 0, g_raw_ps = 0, g_raw_decl = 0, g_raw_fvf = 0;
static uint32_t g_raw_tex[8] = {0};
/* The D3D DEFAULT of D3DTSS_TEXCOORDINDEX is the stage number, NOT 0.
 * With the table starting at zero, stages 1 and 2 -- the headlight texture
 * and the falloff ramp -- were sampled with the road's own (repeating)
 * diffuse UV; the headlight cone was copied all along the road and the
 * whole surface glowed in blotches.  The game never writes this state
 * because the default should already be right. */
uint32_t g_tss_raw[8][40] = {
    [0] = { [11] = 0u }, [1] = { [11] = 1u }, [2] = { [11] = 2u },
    [3] = { [11] = 3u }, [4] = { [11] = 4u }, [5] = { [11] = 5u },
    [6] = { [11] = 6u }, [7] = { [11] = 7u },
};
uint32_t g_smp_raw[16][20];

/* Is this method recorded into a state block? */
/* --- method IDENTITY ----------------------------------------------------
 * Dispatch used to compare the method NAME.  NMEQ's first-letter filter
 * did not help: almost all D3D9 device methods start with
 * "Set"/"Get"/"Draw", so every step of the chain still ran a FULL
 * strcmp (measured: 11% of the guest thread was strcmp, 2335 samples of
 * it from com_call).  The identity is now resolved ONCE per method
 * ((iface,slot) -> id cache), and the chain is all integer
 * comparisons.  A run has 377 million com_calls. */
enum {
    MID__none = 0,
    MID_SetRenderState,
    MID_SetTextureStageState,
    MID_SetSamplerState,
    MID_SetTexture,
    MID_SetVertexShader,
    MID_SetPixelShader,
    MID_SetVertexDeclaration,
    MID_SetFVF,
    MID_SetVertexShaderConstantF,
    MID_SetPixelShaderConstantF,
    MID_SetVertexShaderConstantI,
    MID_SetVertexShaderConstantB,
    MID_SetTransform,
    MID_SetMaterial,
    MID_SetLight,
    MID_LightEnable,
    MID_SetStreamSource,
    MID_SetIndices,
    MID_SetViewport,
    MID_SetScissorRect,
    MID_SetNPatchMode,
    MID_SetClipPlane,
    MID_GetSurfaceLevel,
    MID_GetCubeMapSurface,
    MID_LockRect,
    MID_UnlockRect,
    MID_AddDirtyRect,
    MID_QueryInterface,
    MID_AddRef,
    MID_Release,
    MID_GetAdapterCount,
    MID_GetAdapterModeCount,
    MID_EnumAdapterModes,
    MID_GetAdapterDisplayMode,
    MID_GetAdapterIdentifier,
    MID_GetDeviceCaps,
    MID_CheckDeviceMultiSampleType,
    MID_CreateDevice,
    MID_TestCooperativeLevel,
    MID_GetAvailableTextureMem,
    MID_GetDirect3D,
    MID_GetDisplayMode,
    MID_Clear,
    MID_BeginScene,
    MID_EndScene,
    MID_Present,
    MID_StretchRect,
    MID_SetRenderTarget,
    MID_Reset,
    MID_DrawIndexedPrimitive,
    MID_DrawPrimitive,
    MID_DrawPrimitiveUP,
    MID_CreateTexture,
    MID_CreateCubeTexture,
    MID_CreateVolumeTexture,
    MID_CreateVertexBuffer,
    MID_CreateIndexBuffer,
    MID_CreateRenderTarget,
    MID_CreateDepthStencilSurface,
    MID_CreateOffscreenPlainSurface,
    MID_GetBackBuffer,
    MID_GetRenderTarget,
    MID_GetDepthStencilSurface,
    MID_SetDepthStencilSurface,
    MID_CreateVertexDeclaration,
    MID_CreateVertexShader,
    MID_CreatePixelShader,
    MID_BeginStateBlock,
    MID_CreateStateBlock,
    MID_CreateQuery,
    MID_EndStateBlock,
    MID_CreateAdditionalSwapChain,
    MID_GetSwapChain,
    MID_GetNumberOfSwapChains,
    MID_GetTransform,
    MID_GetMaterial,
    MID_GetLight,
    MID_GetViewport,
    MID_GetScissorRect,
    MID_GetClipStatus,
    MID_GetCreationParameters,
    MID_GetRasterStatus,
    MID_GetGammaRamp,
    MID_GetClipPlane,
    MID_GetDevice,
    MID_Lock,
    MID_GetLevelCount,
    MID_GetType,
    MID_GetDesc,
    MID_GetLevelDesc,
    MID_CreateSoundBuffer,
    MID_GetCaps,
    MID_SetCooperativeLevel,
    MID_GetSpeakerConfig,
    MID_DuplicateSoundBuffer,
    MID_Unlock,
    MID_Play,
    MID_Stop,
    MID_SetVolume,
    MID_SetFrequency,
    MID_GetStatus,
    MID_GetCurrentPosition,
    MID_GetFormat,
    MID_EnumDevices,
    MID_EnumDevicesBySemantics,
    MID_GetDeviceStatus,
    MID_Initialize,
    MID_FindDevice,
    MID_EnumObjects,
    MID_GetObjectInfo,
    MID_GetDeviceInfo,
    MID_SetDataFormat,
    MID_Acquire,
    MID_Unacquire,
    MID_Poll,
    MID_GetDeviceState,
    MID_BuildActionMap,
    MID_SetActionMap,
    MID_GetDeviceData,
    MID_GetCapabilities,
    MID_GetProperty,
    MID_SetProperty,
    MID_SetEventNotification,
    MID_GetDataSize,
    MID_GetData,
    MID_Apply,
    MID_Capture,
    MID_GetFunction,
    MID_GetDeclaration,
    MID_GetService,
    MID__count
};
static const char *const g_midname[MID__count] = {
    "",
    "SetRenderState",
    "SetTextureStageState",
    "SetSamplerState",
    "SetTexture",
    "SetVertexShader",
    "SetPixelShader",
    "SetVertexDeclaration",
    "SetFVF",
    "SetVertexShaderConstantF",
    "SetPixelShaderConstantF",
    "SetVertexShaderConstantI",
    "SetVertexShaderConstantB",
    "SetTransform",
    "SetMaterial",
    "SetLight",
    "LightEnable",
    "SetStreamSource",
    "SetIndices",
    "SetViewport",
    "SetScissorRect",
    "SetNPatchMode",
    "SetClipPlane",
    "GetSurfaceLevel",
    "GetCubeMapSurface",
    "LockRect",
    "UnlockRect",
    "AddDirtyRect",
    "QueryInterface",
    "AddRef",
    "Release",
    "GetAdapterCount",
    "GetAdapterModeCount",
    "EnumAdapterModes",
    "GetAdapterDisplayMode",
    "GetAdapterIdentifier",
    "GetDeviceCaps",
    "CheckDeviceMultiSampleType",
    "CreateDevice",
    "TestCooperativeLevel",
    "GetAvailableTextureMem",
    "GetDirect3D",
    "GetDisplayMode",
    "Clear",
    "BeginScene",
    "EndScene",
    "Present",
    "StretchRect",
    "SetRenderTarget",
    "Reset",
    "DrawIndexedPrimitive",
    "DrawPrimitive",
    "DrawPrimitiveUP",
    "CreateTexture",
    "CreateCubeTexture",
    "CreateVolumeTexture",
    "CreateVertexBuffer",
    "CreateIndexBuffer",
    "CreateRenderTarget",
    "CreateDepthStencilSurface",
    "CreateOffscreenPlainSurface",
    "GetBackBuffer",
    "GetRenderTarget",
    "GetDepthStencilSurface",
    "SetDepthStencilSurface",
    "CreateVertexDeclaration",
    "CreateVertexShader",
    "CreatePixelShader",
    "BeginStateBlock",
    "CreateStateBlock",
    "CreateQuery",
    "EndStateBlock",
    "CreateAdditionalSwapChain",
    "GetSwapChain",
    "GetNumberOfSwapChains",
    "GetTransform",
    "GetMaterial",
    "GetLight",
    "GetViewport",
    "GetScissorRect",
    "GetClipStatus",
    "GetCreationParameters",
    "GetRasterStatus",
    "GetGammaRamp",
    "GetClipPlane",
    "GetDevice",
    "Lock",
    "GetLevelCount",
    "GetType",
    "GetDesc",
    "GetLevelDesc",
    "CreateSoundBuffer",
    "GetCaps",
    "SetCooperativeLevel",
    "GetSpeakerConfig",
    "DuplicateSoundBuffer",
    "Unlock",
    "Play",
    "Stop",
    "SetVolume",
    "SetFrequency",
    "GetStatus",
    "GetCurrentPosition",
    "GetFormat",
    "EnumDevices",
    "EnumDevicesBySemantics",
    "GetDeviceStatus",
    "Initialize",
    "FindDevice",
    "EnumObjects",
    "GetObjectInfo",
    "GetDeviceInfo",
    "SetDataFormat",
    "Acquire",
    "Unacquire",
    "Poll",
    "GetDeviceState",
    "BuildActionMap",
    "SetActionMap",
    "GetDeviceData",
    "GetCapabilities",
    "GetProperty",
    "SetProperty",
    "SetEventNotification",
    "GetDataSize",
    "GetData",
    "Apply",
    "Capture",
    "GetFunction",
    "GetDeclaration",
    "GetService",
};
static int mid_resolve(const char *nm){
    for (int i = 1; i < MID__count; i++)
        if (nm[0] == g_midname[i][0] && !strcmp(nm, g_midname[i])) return i;
    return -1;                       /* unknown: do not search again */
}
#define MIDIF 32
#define MIDM 160
static int16_t g_midc[MIDIF][MIDM];  /* 0 = not resolved yet */
#define MID(x_) (mid == MID_##x_)

static int sb_recordable(int mid){
    return MID(SetRenderState)       || MID(SetTextureStageState)
        || MID(SetSamplerState)      || MID(SetTexture)
        || MID(SetVertexShader)      || MID(SetPixelShader)
        || MID(SetVertexDeclaration) || MID(SetFVF)
        || MID(SetVertexShaderConstantF) || MID(SetPixelShaderConstantF)
        || MID(SetVertexShaderConstantI) || MID(SetVertexShaderConstantB)
        || MID(SetTransform)         || MID(SetMaterial)
        || MID(SetLight)             || MID(LightEnable)
        || MID(SetStreamSource)      || MID(SetIndices)
        || MID(SetViewport)          || MID(SetScissorRect)
        || MID(SetNPatchMode)        || MID(SetClipPlane);
}
static int g_rs_init = 0;
/* 19=SRCBLEND 20=DESTBLEND 22=CULLMODE 27=ALPHABLENDENABLE
 * 15=ALPHATESTENABLE 24=ALPHAREF 25=ALPHAFUNC 168=COLORWRITEENABLE 171=BLENDOP */
/* If g_rs[] has not changed, rs_apply() is pure waste: in a run the game
 * calls SetRenderState 91.5 MILLION times and most of those rewrite the
 * same value.  rs_apply derives entirely from g_rs, so skipping it gives
 * exactly the same result.  The flag is STICKY: changes made while metal
 * is not ready yet are still applied once the device arrives. */
int g_rs_dirty = 1;
static uint64_t g_rs_skip = 0, g_rs_run = 0;
static void rs_apply(void){
    g_rs_run++;
    if (!g_rs_init){ g_rs_init=1;
        g_rs[19]=5; g_rs[20]=6; g_rs[27]=0; g_rs[168]=0xF; g_rs[171]=1;
        g_rs[22]=3;                            /* CULLMODE default: CCW */
        g_rs[15]=0; g_rs[24]=0; g_rs[25]=8;
        g_rs[7]=1; g_rs[14]=1; g_rs[23]=4;     /* Z defaults: on */
        g_rs[193]=0xFFFFFFFFu; }               /* BLENDFACTOR default: white */
    unsigned key = (g_rs[27]?1u:0u)
                 | ((g_rs[19] & 31u) << 1)
                 | ((g_rs[20] & 31u) << 6)
                 | ((g_rs[171] & 7u) << 11)
                 | ((g_rs[168] & 15u) << 14);
    /* alpha test: we only support the "greater/greater-equal" form */
    float aref = 0.f;
    if (g_rs[15] && (g_rs[25]==5 || g_rs[25]==6 || g_rs[25]==7))
        aref = (float)(g_rs[24] & 0xFFu) / 255.0f;
    metal_set_blend(key, aref);
    /* D3DRS_BLENDFACTOR (193): when SRCBLEND/DESTBLEND = BLENDFACTOR /
     * INVBLENDFACTOR the blend cross-fades with this CONSTANT colour.
     * In Metal this is encoder state (setBlendColor), not pipeline state. */
    { void metal_set_blendcolor(uint32_t argb);
      metal_set_blendcolor(g_rs[193]); }
    /* D3DRS_CULLMODE (22): 1=NONE 2=CW 3=CCW.  It was never applied; since
     * Metal's default is CullModeNone, the BACK FACES of everything were
     * drawn too.  The far side of a closed body then races the near side in
     * depth -> constantly flickering patches on the car's doors/bumpers, on
     * building edges and along the sky line. */
    { void metal_set_cull(unsigned);
      metal_set_cull(g_rs[22] ? g_rs[22] : 3u); }
    /* D3DRS_FOGENABLE (28) + D3DRS_FOGCOLOR (34).  With a vertex shader
     * the fog factor comes from oFog; the fixed-function stage blends the
     * pixel towards FOGCOLOR.  Measured: FOGENABLE is set 5.3M times, 6 of
     * the 18 vertex shaders write oFog. */
    { void metal_set_fog(unsigned, unsigned);
      metal_set_fog(g_rs[28], g_rs[34]); }
    /* Depth: 7=ZENABLE 14=ZWRITEENABLE 23=ZFUNC (default LESSEQUAL=4).
     * The UI draws with Z off, so this must be carried per draw. */
    { void metal_set_depth(unsigned);
      unsigned zf = g_rs[23] ? (g_rs[23] & 7u) : 4u;
      unsigned dm = (g_rs[7] ? 1u : 0u) | (g_rs[14] ? 2u : 0u) | (zf << 2);
      metal_set_depth(dm); }
}
static uint64_t g_rt_set=0, g_rt_screen=0;
static uint64_t g_rt_tex=0;
static uint32_t g_bb_w = 1280, g_bb_h = 720;   /* back buffer size */
void com_backbuffer_size(unsigned *w, unsigned *h){ *w = g_bb_w; *h = g_bb_h; }
/* MULTISAMPLING (the game's Full Scene Anti-Aliasing option, browser only).
 * The game asks CheckDeviceMultiSampleType(A8R8G8B8, NONMASKABLE) when it
 * makes the device (0x5D24D0) and keeps quality levels - 1 as the option's
 * maximum [0x876520] (0x5BE690 clamps g_FSAALevel 0x870D08 to it; the
 * presets of 0x5BE870 set 1 at Level Of Detail 5).  With FSAA above 0 it
 * creates the device and Resets it with MultiSampleType NONMASKABLE and
 * MultiSampleQuality = the level (0x5B9A60: present parameters 0x86F870),
 * and makes a render target of its view's size with the same (0x5BB840:
 * 0x86F2E0).  A traced race frame with it on: the scene in the screen's
 * passes, then the glows and light trails in that target, tested against
 * the implicit Z, and StretchRect from it into the post passes' texture
 * (with it off they are drawn into that texture straight).  WebGPU
 * guarantees one count above 1: 4 samples.  So NONMASKABLE has 2 quality
 * levels (the option is off or on) and 4_SAMPLES its one, on the colour and
 * depth formats; a device, Reset or render target with one of them is drawn
 * at 4 samples (the page's GW_BB_SAMPLES and GW_TF_MS: a 4-sample twin
 * resolved into the target at the end of every pass).  Anything else has 1
 * sample, as before.  NFSU2_FSAA = off (phones: the page's device default)
 * offers none: the option keeps its maximum of -1, as it always had here.
 * The Mac renderer has no 4-sample targets: none offered there. */
static uint32_t g_bb_ms = 0, g_bb_msq = 0;     /* the device's MultiSampleType and quality, as drawn */
static int fsaa_offered(void){
#ifdef __wasm__
    static int v = -1;
    if (v < 0) v = setting_bool("NFSU2_FSAA", 1);
    return v;
#else
    return 0;
#endif
}
static int fmt_ms_colour(uint32_t f){ return f == 21u || f == 22u; }          /* A8R8G8B8, X8R8G8B8 */
static int fmt_ms_depth(uint32_t f){ return f == 75u || f == 77u || f == 79u || f == 80u; }  /* D24S8 D24X8 D24X4S4 D16 */
/* a MultiSampleType and quality drawn at 4 samples: NONMASKABLE below quality 2, 4_SAMPLES with 0 */
static int ms_offered(uint32_t ty, uint32_t q){ return fsaa_offered() && ((ty == 1u && q < 2u) || (ty == 4u && q == 0u)); }
/* the present parameters' MultiSampleType and MultiSampleQuality (pp + 16, + 20), at CreateDevice and Reset */
static void bb_multisample(uint32_t pp){
    uint32_t ty = 0, q = 0;
    if (pp && mem_is_committed(pp + 23u)){ ty = MR32(pp + 16u); q = MR32(pp + 20u); }
    if (!ms_offered(ty, q)){
        if (ty) fprintf(stderr, "com: multisample type %u quality %u not offered: the back buffer has 1 sample\n", ty, q);
        ty = q = 0;
    }
    if (ty != g_bb_ms || q != g_bb_msq)
        fprintf(stderr, "com: back buffer multisampling %s (type %u, quality %u)\n", ty ? "4 samples" : "off", ty, q);
    g_bb_ms = ty; g_bb_msq = q;
    if (fsaa_offered() && metal_available()){ void metal_set_bb_samples(unsigned); metal_set_bb_samples(ty ? 4u : 1u); }
}
/* Cube textures share the IDirect3DTexture9 vtable.  v12na: the cube
 * flag lives in the object header (CF_CUBE).  The old address bitmap was
 * only valid while COM memory was never reused, and that table had to be
 * unbounded because the game recreates its two cube maps on every Reset. */
static unsigned g_cube_n = 0;
static void cube_mark(uint32_t obj){
    if (obj && mem_is_committed(obj - 12u)){ CH_FLAGS(obj) |= CF_CUBE; g_cube_n++; }
}
static int is_cube_tex(uint32_t obj){
    return obj && !(obj & 15u) && mem_is_committed(obj - 12u) && (CH_FLAGS(obj) & CF_CUBE);
}

/* ---- reference counting (see com_new) ------------------------------------ */
void metal_free_texture(unsigned);
void metal_mirror_forget(uint32_t);
static uint32_t g_bind_tex[8], g_bind_vb[4], g_bind_ib, g_bind_rt[4], g_bind_ds;
static uint64_t g_child_uncached = 0;
static int com_valid(uint32_t o){
    if (!o || (o & 15u) || !mem_is_committed(o - 16u) || !mem_is_committed(o + 3u)) return 0;
    uint32_t i = CH_IFACE(o) & 0xFFFFu;
    return i > 0 && i < NEL(g_if) && g_vtab[i] && MR32(o) == g_vtab[i];
}
static uint32_t com_addref(uint32_t o){
    if (!com_valid(o)) return 1;
    if (CH_FLAGS(o) & CF_CHILD){ uint32_t p = CH_PARENT(o); return com_valid(p) ? com_addref(p) : 1u; }
    return ++CH_REF(o);
}
static void com_destroy(uint32_t o);
static void sb_destroy(uint32_t o);
static uint32_t com_release(uint32_t o){
    if (!com_valid(o)){ g_com_bad++; return 0; }
    if (CH_FLAGS(o) & CF_CHILD){ uint32_t p = CH_PARENT(o); return com_valid(p) ? com_release(p) : 0u; }
    uint32_t r = CH_REF(o);
    if (!r){                                      /* more Releases than references: keep it */
        if (g_com_overrel++ < 8)
            fprintf(stderr, "[com] Release on %s 0x%08x with no reference left (caller 0x%08x)%s\n",
                    g_if[CH_IFACE(o) & 0xFFFFu].name, o, g_com_cpu ? g_com_cpu->eip : 0u,
                    (CH_FLAGS(o) & CF_DEVICE) ? ", device-owned" : "");
        return 0; }
    CH_REF(o) = --r;
    if (!r && !(CH_FLAGS(o) & CF_DEVICE)){
        if (com_frees()) com_destroy(o);
        else if ((CH_IFACE(o) & 0xFFFFu) == IF_STATEBLOCK) sb_destroy(o);   /* the slot table is finite */
    }
    return r;
}
/* d3dx_hle.c: the native effect SetTexture path counts its references.  It
 * runs outside com_call, so it names its CPU: a last Release frees through
 * gheap_free_c(g_com_cpu), and the CPU of the last COM call may belong to a
 * thread that has ended since (its CPU lived on that thread's stack). */
uint32_t com_obj_addref(CPU *c, uint32_t o){ g_com_cpu = c; return com_addref(o); }
uint32_t com_obj_release(CPU *c, uint32_t o){ g_com_cpu = c; return com_release(o); }
/* n AddRefs (n > 0) or -n Releases of o in a row (d3dx_hle.c n8_ring) */
void com_obj_refn(CPU *c, uint32_t o, int32_t n){
    g_com_cpu = c;
    for (; n > 0; n--) com_addref(o);
    for (; n < 0; n++) com_release(o);
}
/* win32_ext.c: a guest thread ends; its CPU must not be used again. */
void com_forget_cpu(CPU *c){ if (g_com_cpu == c) g_com_cpu = 0; }
/* The device holds a reference on whatever is bound. */
static void bind_set(uint32_t *slot, uint32_t o){
    uint32_t old = *slot;
    if (old == o) return;
    if (o) com_addref(o);
    *slot = o;
    if (old) com_release(old);
}
/* Surface (face, level) of texture t.  One cached child per slot at
 * +64..+103 (2D: level; cube: face + 6*level); it shares the texture's
 * count.  GetSurfaceLevel used to create a new object on every call. */
static uint32_t tex_child(uint32_t t, uint32_t face, uint32_t level, int cube){
    uint32_t k = cube ? face + 6u * level : level;
    uint32_t slot = (k < 10u) ? t + 64u + 4u * k : 0u;
    uint32_t sf = slot ? MR32(slot) : 0u;
    if (sf && com_valid(sf) && CH_PARENT(sf) == t) return sf;
    sf = com_new(IF_SURF, 64);
    if (!sf) return 0;
    CH_FLAGS(sf) |= CF_CHILD; CH_PARENT(sf) = t; CH_REF(sf) = 0;
    if (slot) MR32(slot) = sf; else g_child_uncached++;
    return sf;
}
static uint32_t g_present_no;
/* MATPROBE=<present>: true on the listed present (see the camera probe). */
static int matprobe_here(void){
    static long f = -3;
    if (f == -3){ const char *e = ENVC("MATPROBE"); f = (e && *e) ? atol(e) : -2; }
    return f >= 0 && (unsigned long)f == g_present_no;
}
static void com_drop(uint32_t o){
    uint32_t iv = CH_IFACE(o), iface = iv & 0xFFFFu, extra = iv >> 16;
    if (ENVC("NFSU2_COMLOG"))                         /* test-only: lifetime trace */
        fprintf(stderr, "[com] destroy %s 0x%08x (frame %u, caller 0x%08x)\n",
                iface < NEL(g_if) ? g_if[iface].name : "?", o, g_present_no, g_com_cpu ? g_com_cpu->eip : 0u);
    CH_FLAGS(o) |= CF_DEAD; MR32(o) = 0;              /* a stale call now faults loudly */
    if (iface < NEL(g_if)) g_com_del_n[iface]++;
    g_com_live--;
    com_free(o - 16u, 16u + 4u + extra);
}
static void sb_destroy(uint32_t o);
/* Created depth-surface ids (metal.m g_ztex; 1 = the implicit surface).
 * A released id is not handed out again for three presents: frames recorded
 * before the release may still be encoded on the main thread, and the first
 * pass that names a re-created id drops its Metal depth texture
 * (metal_z_forget) and sizes the new one by its own target.  At a Reset the
 * game releases its 8 depth surfaces and creates 8 new ones at once; with
 * the ids reused at once (last in, first out) a pre-Reset pass on the old
 * 128x128 target could take the forget meant for the new 1024x1024 mirror
 * depth, and the mirror, road and car reflections drew without a Z test
 * until the next Reset.  As with textures (metal.m
 * g_tfq): metal_present waits for the main thread's previous frame, so three
 * presents after the release no recorded frame names the old surface. */
#define ZID_QUARANTINE 3u
static uint8_t  g_zid_state[64];                  /* 0 free, 1 live, 2 released */
static uint32_t g_zid_freed_at[64];               /* g_present_no at the release */
static uint32_t g_zid_next = 2;                    /* where the next search starts */
static uint32_t g_present_no;
static void zid_release(uint32_t zid){
    if (zid < 2u || zid >= 64u) return;
    g_zid_state[zid] = 2; g_zid_freed_at[zid] = g_present_no;
}
static uint32_t zid_take(void){
    uint32_t pick = 0, oldest = 0;
    for (uint32_t k = 0; k < 62u; k++){
        uint32_t z = 2u + (g_zid_next - 2u + k) % 62u;
        if (g_zid_state[z] == 1) continue;
        uint32_t age = g_present_no - g_zid_freed_at[z];
        if (g_zid_state[z] == 0 || age >= ZID_QUARANTINE){ pick = z; break; }
        if (!pick || age > oldest){ pick = z; oldest = age; }   /* none free yet: the longest released */
    }
    if (!pick) pick = g_zid_next;                  /* 62 live surfaces: share an id (as before) */
    g_zid_next = pick + 1u >= 64u ? 2u : pick + 1u;
    g_zid_state[pick] = 1;
    return pick;
}
/* DirectSound buffers: a duplicate shares the original's PCM block, which
 * is freed when the last buffer using it goes. */
static struct { uint32_t data; int n; } g_dsshare[64];
static void ds_share(uint32_t data, int d){
    if (!data) return;
    for (int i = 0; i < 64; i++) if (g_dsshare[i].data == data){
        g_dsshare[i].n += d;
        if (g_dsshare[i].n <= 0){ g_dsshare[i].data = 0; gbuf_free(data); }
        return; }
    if (d > 0) for (int i = 0; i < 64; i++) if (!g_dsshare[i].data){ g_dsshare[i].data = data; g_dsshare[i].n = d; return; }
    /* table full / unknown block: keep it (a leak, never a use after free) */
}
static void com_destroy(uint32_t o){
    uint32_t iface = CH_IFACE(o) & 0xFFFFu;
    switch (iface){
    case IF_TEX: {
        uint32_t tid = MR32(o + 28u);
        if (tid && metal_available()) metal_free_texture(tid);
        for (uint32_t k = 0; k < 8u; k++){ gbuf_free(MR32(o + 32u + 4u*k)); MR32(o + 32u + 4u*k) = 0; }
        if (CH_FLAGS(o) & CF_CUBE)
            for (uint32_t k = 0; k < 8u; k++){ gbuf_free(MR32(o + 104u + 4u*k)); MR32(o + 104u + 4u*k) = 0; }
        for (uint32_t k = 0; k < 10u; k++){
            uint32_t sf = MR32(o + 64u + 4u*k);
            if (sf && com_valid(sf) && CH_PARENT(sf) == o){ gbuf_free(MR32(sf + 32u)); com_drop(sf); }
        }
        break; }
    case IF_VB: case IF_IB:
        gbuf_free(MR32(o + 8u)); MR32(o + 8u) = 0;
        if (metal_available()){ metal_mirror_forget(o); if (iface == IF_IB) metal_mirror_forget(o + 2u); }
        break;
    case IF_SURF:
        if (MR32(o + 40u) == 3u && MR32(o + 28u) && metal_available()) metal_free_texture(MR32(o + 28u));
        if (MR32(o + 56u) == 0x5A535246u) zid_release(MR32(o + 52u));   /* CreateDepthStencilSurface id (ZSURF_MAGIC) */
        gbuf_free(MR32(o + 32u));
        break;
    case IF_STATEBLOCK: sb_destroy(o); break;
    case IF_QUERY: case IF_SWAPCHAIN: break;
    case IF_DSBUF: {
        /* the game silences buffers by releasing them (see Release); the
         * mixer forgets the slot first, then the PCM block can go */
        void audio_unregister(int);
        if (MR32(o + 28u)) audio_unregister((int)MR32(o + 28u));
        MR32(o + 28u) = 0;
        ds_share(MR32(o + 8u), -1);
        break; }
    case IF_DIEFF: dipad_effect_free(o); break;
    default: return;                    /* devices, input, sound: never freed */
    }
    com_drop(o);
}
/* State blocks hold a reference on the textures and buffers they record. */
static int rec_mid(uint32_t magic){
    uint32_t mm = magic & 0xFFFFu, ifc = (magic >> 16) & 0x1FFFu;
    if (ifc >= NEL(g_if) || mm >= g_if[ifc].n) return 0;
    if (ifc < MIDIF && mm < MIDM){
        int md = g_midc[ifc][mm];
        if (!md) md = g_midc[ifc][mm] = (int16_t)mid_resolve(g_if[ifc].m[mm].name);
        return md;
    }
    return mid_resolve(g_if[ifc].m[mm].name);
}
static int sb_objarg(int mid){
    return MID(SetTexture) || MID(SetStreamSource) ? 2 : MID(SetIndices) ? 1 : 0;
}
static void sb_destroy(uint32_t o){
    int bi = mem_is_committed(o + 11u) ? (int)MR32(o + 8u) : 0;
    if (bi <= 0 || bi >= MAXSB) return;
    SBlock *B = &g_sb[bi];
    for (int k = 0; k < B->n; k++){
        int oa = sb_objarg(rec_mid(B->r[k].magic));
        if (oa && B->r[k].a[oa]){ uint32_t x = B->r[k].a[oa]; B->r[k].a[oa] = 0; com_release(x); }
    }
    B->used = 0; B->n = 0;
    if (g_sb_rec == bi) g_sb_rec = 0;
    MR32(o + 8u) = 0;
}

/* Device-owned singletons: back buffer, implicit depth surface, "no depth". */
static uint32_t g_bb_surf = 0, g_zimp_surf = 0, g_znull_surf = 0;
static uint32_t g_swap0 = 0;
static uint32_t dev_surface_kind(uint32_t *slot, uint32_t iface){
    if (!*slot){ *slot = com_new(iface, 64); if (*slot){ CH_FLAGS(*slot) |= CF_DEVICE; CH_REF(*slot) = 0; } }
    return *slot;
}
/* Lock-generation seed per VB/IB (+48): metal_mirror keys on (address,
 * generation), and addresses are reused now. */
static uint32_t buf_serial(void){ static uint32_t n = 0; return (++n) << 12; }

static uint64_t g_st_ok=0, g_st_null=0, g_st_zero=0, g_st_other=0;
static uint32_t g_tex_stage[4] = {0,0,0,0};
static float    g_psc[32][4];                    /* ps constants c0..c31 */
static uint32_t g_psc_max = 0;                   /* highest index seen + 1 */
static uint32_t g_psc_drop = 0;                  /* writes above 32 (dropped) */
static int      g_cur_ps_id = 0;                 /* active ps id */
static int      g_psn = 0;                       /* number of registered ps */
static uint64_t g_stage_hist[4] = {0,0,0,0};
static float g_rmin[3] = { 1e30f, 1e30f, 1e30f };
static float g_rmax[3] = { -1e30f, -1e30f, -1e30f };
/* CARD D: raw range of the draws that arrived in the Flash UI's 1/16 px
 * space, plus how many of them this frame got the fallback transform.  The
 * evidence for "the grid is 16" is max(|x|)/backbuffer and the same for y. */
static float g_ui_min[2] = { 1e30f, 1e30f }, g_ui_max[2] = { -1e30f, -1e30f };
static unsigned long g_ui_draws = 0, g_ui_draws_last = 0, g_ui_white = 0;
void com_ui_space_report(unsigned present){
    if (g_ui_draws == 0 || g_ui_max[0] < -1e29f) return;
    fprintf(stderr, "  [ui-space] present %u: %lu draws in ui space, raw x=[%.1f %.1f]"
                    " y=[%.1f %.1f] -> |x|max/%u=%.3f |y|max/%u=%.3f\n",
            present, g_ui_draws, g_ui_min[0], g_ui_max[0], g_ui_min[1], g_ui_max[1],
            g_bb_w, fabsf(g_ui_max[0]) / (float)(g_bb_w ? g_bb_w : 1),
            g_bb_h, fabsf(g_ui_max[1]) / (float)(g_bb_h ? g_bb_h : 1));
    g_ui_draws_last = g_ui_draws;
}
/* ---- R200 CENSUS: who draws, in which space, PER FRAME -------------------
 * The [ui-space] line above was CUMULATIVE: g_ui_draws was never cleared at
 * the present, so "present 1440: 16292 draws in ui space" was the whole run
 * (1440 frames x ~11), not one frame -- the same lie g_tris told (R160).  This
 * block keeps one frame's worth and records, alongside it, what the game
 * itself declares: SetTransform(WORLD/VIEW/PROJECTION) and the effect's
 * SetMatrix/SetVector.  That is the measurement the card asks for: which of
 * the two draw paths a frame takes, and whether a world (perspective) matrix
 * ever arrives.  CENSUS=0 turns the line off; the counters still run. */
static uint64_t g_cz_draw=0, g_cz_sh=0, g_cz_ff=0, g_cz_ui=0, g_cz_rt=0, g_cz_lines=0;
static uint64_t g_cz_vsc=0, g_cz_vscm=0;            /* SetVertexShaderConstantF: all / matrix-shaped */
static float    g_cz_m4[16];                        /* last matrix-shaped upload */
static uint32_t g_cz_m4_site=0;
static uint32_t g_cz_fui_site=0;                    /* guest call site of the frame's first ui draw */
static uint32_t g_cz_fui_vs=0, g_cz_fui_decl=0; static int g_cz_fui_ps=0; static int g_cz_fui_snap=0;
/* (g_cz_fxmat / g_cz_fxvec and the effect matrices are declared above, in the
 * FX section: fx_call needs them and sits earlier in the file.) */
/* SetTransform: index 0 = VIEW(2), 1 = PROJECTION(3), 2 = WORLD(256..259) */
static uint64_t g_cz_xf[3]; static float g_xf_m[3][16]; static uint32_t g_xf_site[3]; static int g_xf_seen[3];
static void com_census_reset(void);
/* last 8 SetVertexShaderConstantF calls (for diagnostics) */
static struct { uint32_t sr, pd, n; } g_sc[8];
static unsigned g_scn = 0;

/* ---- card t_905fd3d8: WHICH TARGET each draw of the frame writes -----------
 * "rt=65" says 65 draws went into offscreen targets; it does NOT say where the
 * frame's content ends up.  Two probes answer that with pixels, not inference:
 *   DRAWLOG=<f[,g,...]>  every draw and every target/clear op of that present,
 *                        in order, with the bound target and the guest call site
 *   RTDUMP=<f[,g,...]>   at that present, the CONTENT of the back buffer and of
 *                        each target the frame wrote (colours/mean/bbox)
 * RTSUM prints, once per reported frame, the per-target draw/tris split. */
#define RTW_MAX 128
static struct { uint32_t id; unsigned draws; unsigned long tris; } g_rtw[RTW_MAX];
static int g_rtw_n;
static int envlist_has(const char *v, long f){
    if (!v || !*v) return 0;
    while (*v){
        char *end = 0;
        long x = strtol(v, &end, 10);
        if (end == v) break;
        if (x == f) return 1;
        v = end;
        while (*v == ' ' || *v == ',') v++;
    }
    return 0;
}
static int drawlog_on(void){
    static int on = -1;
    if (on < 0){ const char *e = ENVC("DRAWLOG"); on = (e && *e) ? 1 : 0; }
    return on;
}
static uint32_t g_present_no;            /* tentative def, real one below */
static int drawlog_here(void){
    return drawlog_on() && envlist_has(ENVC("DRAWLOG"), (long)g_present_no);
}
static int rtprobe_on(void){
    static int on = -1;
    if (on < 0){ const char *a = ENVC("RTLOG"), *b = ENVC("RTDUMP");
                 on = ((a && *a) || (b && *b)) ? 1 : 0; }
    return on;
}
static void rtw_note(uint32_t id, unsigned long tris){
    if (!id) return;
    for (int i = 0; i < g_rtw_n; i++)
        if (g_rtw[i].id == id){ g_rtw[i].draws++; g_rtw[i].tris += tris; return; }
    if (g_rtw_n >= RTW_MAX) return;
    g_rtw[g_rtw_n].id = id; g_rtw[g_rtw_n].draws = 1;
    g_rtw[g_rtw_n].tris = tris; g_rtw_n++;
}
/* card t_905fd3d8: WHICH guest code submits this draw.  The COM dispatch hides
 * the caller (every draw returns to the renderer's one submit wrapper), so the
 * only cheap way to tell "world pass" from "composite pass" from "HUD" is the
 * guest stack itself: return addresses land in the executable's code ranges. */
static void guest_bt_draw(char tag, int slot){
    uint32_t sp = g_com_cpu ? g_com_cpu->esp : 0;
    if (!sp) return;
    fprintf(stderr, "  [guestbt] draw%c#%d eip=0x%08x esp=0x%08x chain:", tag, slot,
            g_com_cpu ? g_com_cpu->eip : 0u, sp);
    int shown = 0;
    for (unsigned off = 0; off <= 0x300u && shown < 14; off += 4){
        if (!mem_is_committed(sp + off)) break;
        uint32_t v = MR32(sp + off);
        if ((v >= 0x00400000u && v < 0x00a00000u) ||
            (v >= 0x70000000u && v < 0x70600000u) ||
            (v >= 0x10040000u && v < 0x100a0000u)){
            fprintf(stderr, " +%x:0x%08x", off, v); shown++;
        }
    }
    fprintf(stderr, "\n");
}

/* card t_3d412960 — DBT: cadeia de retorno VALIDADA no draw.
 * O guestbt antigo listava qualquer palavra da pilha que caisse em faixa de
 * codigo (foi por isso que a cadeia do card anterior tinha frames falsos).  Aqui
 * cada candidato so' entra se os bytes IMEDIATAMENTE antes dele forem um `call`
 * (E8 rel32, FF15 abs, FF50..FF57 reg, FF90 disp32, FFD0..FFD7 reg), e a cadeia
 * EBP e' seguida separadamente.  DBT=<presents> DBT_N=<max draws> DBT_STRIDE=<s>
 */
extern uint32_t module_nearest_fn(uint32_t a, const char **mod);
static int dbt_ret(uint32_t ra, uint32_t *tgt, const char **kind){
    *tgt = 0; *kind = 0;
    if (ra >= 6 && ra < 0xff000000u && mem_is_committed(ra - 6)){
        uint8_t b6 = MR8(ra - 6), b5 = MR8(ra - 5);
        if (b5 == 0xE8){ *tgt = ra + (uint32_t)(int32_t)MR32(ra - 4); *kind = "call"; return 1; }
        if (b6 == 0xFF){
            if (MR8(ra - 5) == 0x15){ *tgt = MR32(ra - 4); *kind = "call[]"; return 1; }
        }
    }
    if (ra >= 2 && mem_is_committed(ra - 2)){
        uint8_t b2 = MR8(ra - 2), b1 = MR8(ra - 1);
        if (b2 == 0xFF && ((b1 >= 0x50u && b1 <= 0x57u) || (b1 >= 0xD0u && b1 <= 0xD7u))){
            *kind = "callr"; return 1; }
        if (b2 == 0xE8){ *tgt = ra + (uint32_t)(int32_t)MR32(ra - 1); *kind = "call"; return 1; }
    }
    return 0;
}
static void dbt_draw(char tag, int slot){
    uint32_t sp = g_com_cpu ? g_com_cpu->esp : 0;
    uint32_t bp = g_com_cpu ? g_com_cpu->ebp : 0;
    if (!sp) return;
    fprintf(stderr, "  [dbt] draw%c#%d eip=0x%08x esp=0x%08x ebp=0x%08x\n", tag, slot,
            g_com_cpu->eip, sp, bp);
    { uint32_t b = bp; int n = 0;
      while (b && n < 20 && mem_is_committed(b + 7)){
          uint32_t ra = MR32(b + 4), prev = MR32(b), t = 0; const char *k = 0, *mod = 0;
          uint32_t fn = module_nearest_fn(ra, &mod);
          fprintf(stderr, "  [dbt]   ebp=%08x ra=%08x %s", b, ra, dbt_ret(ra, &t, &k) ? k : "--");
          if (t) fprintf(stderr, " ->%08x", t);
          fprintf(stderr, " mod=%s fn=%08x\n", mod ? mod : "-", fn);
          if (prev <= b) break;
          b = prev; n++; } }
    { int shown = 0;
      for (unsigned off = 0; off <= 0x400u && shown < 20; off += 4){
          if (!mem_is_committed(sp + off)) break;
          uint32_t v = MR32(sp + off), t = 0; const char *k = 0, *mod = 0;
          if (!dbt_ret(v, &t, &k)) continue;
          { uint32_t fn = module_nearest_fn(v, &mod);
            fprintf(stderr, "  [dbt]   +%03x sp=%08x %s", off, v, k);
            if (t) fprintf(stderr, " ->%08x", t);
            fprintf(stderr, " mod=%s fn=%08x\n", mod ? mod : "-", fn); }
          shown++; } }
    fflush(stderr);
}

/* card t_e04b4821 — INK por target: quanta AREA NDC os draws de cena cobriram
 * neste present.  O composite do jogo escolhe sozinho qual dos targets do passe
 * e' o "frame" (DRAWLOG=750: tex=26; 850: tex=27) e no present 840 escolheu o
 * que so' tem o backdrop (rt27: 2.5M px de ceu) enquanto o mapa estava no rt26
 * (95.982 px).  Um draw com area >= 1.5 telas e' o backdrop e NAO conta como
 * "nivel"; o resto soma. */
#define INK_MAX 16
static struct { uint32_t id; float ink, bg; } g_ink[INK_MAX];
static int g_ink_n;
static void scn_ink_reset(void){ g_ink_n = 0; }
static void scn_ink_note(uint32_t id, float ar){
    int i;
    for (i = 0; i < g_ink_n; i++) if (g_ink[i].id == id) break;
    if (i == g_ink_n){
        if (g_ink_n >= INK_MAX) return;
        g_ink[i].id = id; g_ink[i].ink = 0.f; g_ink[i].bg = 0.f; g_ink_n++;
    }
    if (ar >= 1.5f) g_ink[i].bg += ar; else g_ink[i].ink += ar;
}
static float scn_ink_of(uint32_t id){
    for (int i = 0; i < g_ink_n; i++) if (g_ink[i].id == id) return g_ink[i].ink;
    return 0.f;
}
static uint32_t scn_ink_best(void){
    uint32_t b = 0; float bv = 0.f;
    for (int i = 0; i < g_ink_n; i++) if (g_ink[i].ink > bv){ bv = g_ink[i].ink; b = g_ink[i].id; }
    return b;
}
static void com_census_reset(void){
    g_cz_draw = g_cz_sh = g_cz_ff = g_cz_ui = g_cz_rt = g_cz_lines = 0;
    g_tex_drawn = g_draw_total = 0;
    g_cz_vsc = g_cz_vscm = 0;
    g_cz_fxmat = g_cz_fxvec = 0;
    g_cz_fui_snap = 0;
    g_ui_draws = 0;
    scn_ink_reset();                      /* card t_e04b4821: ink por target */
    g_scn_bg_far = 0;                     /* card t_e04b4821: backdrop no far? */
    g_ui_min[0] = g_ui_min[1] = 1e30f;
    g_ui_max[0] = g_ui_max[1] = -1e30f;
    g_rtw_n = 0;                          /* card t_905fd3d8: per-frame targets */
    for (int i = 0; i < 3; i++) g_cz_xf[i] = 0;
}
/* One line per reported frame: the frame's own draws split by path, the tris
 * of THAT frame, and the transforms the game declared during it (counts), plus
 * the matrices themselves the first time they are non-degenerate. */
/* card t_f0fe5666: PER-THREAD present counters.  The card asks which thread
 * stops calling Present; this records the OS thread of every Present (device
 * vs swap-chain separately, because BFH's renderer presents through the
 * additional swap chain and only that one feeds com_census_frame). */
#define PP_TN 6
static struct { long tid; unsigned long sw, dv; } g_pp_t[PP_TN];
static int g_pp_nt = 0;
static void com_pp_note(int dev){
    long tid = (long)syscall(SYS_gettid);
    int i;
    for (i = 0; i < g_pp_nt; i++) if (g_pp_t[i].tid == tid) break;
    if (i == g_pp_nt){
        if (g_pp_nt >= PP_TN) return;
        g_pp_t[i].tid = tid; g_pp_t[i].sw = 0; g_pp_t[i].dv = 0; g_pp_nt++;
    }
    if (dev) g_pp_t[i].dv++; else g_pp_t[i].sw++;
}
unsigned long com_present_total(void){ return (unsigned long)g_present_no; }
unsigned long com_present_swap(void){ return (unsigned long)g_present; }
void com_present_threads(char *out, size_t n){
    int k = 0;
    if (!out || !n) return;
    out[0] = 0;
    for (int i = 0; i < g_pp_nt && k < (int)n - 1; i++)
        k += snprintf(out + k, n - (size_t)k, "%stid%ld sw=%lu dev=%lu",
                      i ? " | " : "", g_pp_t[i].tid, g_pp_t[i].sw, g_pp_t[i].dv);
}

void com_census_frame(unsigned present){
    static int on = -1;
    if (on < 0){ const char *e = ENVC("CENSUS"); on = (e && *e == '0') ? 0 : 1; }
    long tris = 0; { long metal_tris_frame(void); tris = metal_tris_frame(); }
    if (on && (present <= 3u || (present % 20u) == 0u)){
        fprintf(stderr, "  [census] present %u: draws=%llu shader=%llu ff=%llu ui=%llu"
                        " lines=%llu rt=%llu tris=%ld | vsc=%llu mat=%llu | fx mat=%llu vec=%llu"
                        " | xform V=%llu P=%llu W=%llu | scene=%llu/%llu comp=%llu"
                        " | texd=%llu/%llu\n",
                present, (unsigned long long)g_cz_draw, (unsigned long long)g_cz_sh,
                (unsigned long long)g_cz_ff, (unsigned long long)g_cz_ui,
                (unsigned long long)g_cz_lines, (unsigned long long)g_cz_rt, tris,
                (unsigned long long)g_cz_vsc, (unsigned long long)g_cz_vscm,
                (unsigned long long)g_cz_fxmat, (unsigned long long)g_cz_fxvec,
                (unsigned long long)g_cz_xf[0], (unsigned long long)g_cz_xf[1],
                (unsigned long long)g_cz_xf[2],
                g_scn_draws, g_scn_verts, g_scn_comp,
                g_tex_drawn, g_draw_total);
        if (g_cz_ui && g_cz_fui_snap)
            fprintf(stderr, "  [census]   first ui draw: vs=0x%08x(prog=%s) decl=0x%08x ps=%d site=0x%08x\n",
                    g_cz_fui_vs, (g_cz_fui_vs && g_cz_fui_vs < MAXVS && g_vsprog[g_cz_fui_vs]) ? "yes" : "NO",
                    g_cz_fui_decl, g_cz_fui_ps, g_cz_fui_site);
        /* (card t_a4ec92b7) CAMCHAIN: dump the live Game object and the vtable
         * slots the Camera chain depends on.  Game = [0x11fd0b4]; factory
         * 0x74e45f lives at slot +0x108 of the scene-manager vtable; creator
         * 0x46667d is Game::vt[0xc4].  This reads whether the LIVE slot really
         * points at the creator/stub, answering "why it never dispatches". */
        { const char *cc = ENVC("CAMCHAIN"); 
          if (cc && *cc != '0'){
            uint32_t game = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0;
            uint32_t gvt = (game && mem_is_committed(game)) ? MR32(game) : 0;
            uint32_t d164 = mem_is_committed(0x11df164u) ? MR32(0x11df164u) : 0;
            uint32_t d164vt = (d164 && mem_is_committed(d164)) ? MR32(d164) : 0;
            fprintf(stderr, "  [chain] present %u: game[0x11fd0b4]=0x%08x gvt=0x%08x", present, game, gvt);
            if (gvt && mem_is_committed(gvt + 0x10cu)){
                uint32_t s2c=MR32(gvt+0x2cu), s30=MR32(gvt+0x30u), s60=MR32(gvt+0x60u),
                         sc4=MR32(gvt+0xc4u), s48=MR32(gvt+0x108u);
                fprintf(stderr, " | vt[0x2c]=0x%08x%s vt[0x30]=0x%08x vt[0x60]=0x%08x vt[0xc4]=0x%08x%s vt[0x108]=0x%08x",
                        s2c, s2c==0x4e8f5f?"(loadLevel!)":"", s30, s60,
                        sc4, sc4==0x46667d?"(CREATOR!)":(sc4==0x8ae58a?"(stub)":""), s48);
            }
            fprintf(stderr, " | d164=0x%08x d164vt=0x%08x", d164, d164vt);
            if (d164vt && mem_is_committed(d164vt+0x14u))
                fprintf(stderr, " d164vt[0x14]=0x%08x", MR32(d164vt+0x14u));
            /* engine->vt[0x30] returns [game+0x6c]; if NULL the creator bails
             * (esi==0 -> 0x4666be) and the Camera factory is never reached. */
            if (game && mem_is_committed(game+0x6cu)){
                uint32_t sm = MR32(game+0x6cu);
                uint32_t smvt = (sm && mem_is_committed(sm)) ? MR32(sm) : 0;
                fprintf(stderr, " | sceneMgr[game+0x6c]=0x%08x smvt=0x%08x%s", sm, smvt,
                        smvt==0xe1e864?"(sceneMgr-vt!)":(sm==0?"(NULL!)":""));
                if (smvt==0xe1e864 && mem_is_committed(smvt+0x108u))
                    fprintf(stderr, " smvt[0x108]=0x%08x%s", MR32(smvt+0x108u),
                            MR32(smvt+0x108u)==0x74e45f?"(FACTORY!)":"");
            }
            fprintf(stderr, "\n");
          } }
        /* the matrices the game itself sent, once each (they are the evidence
         * for "is there a world/camera path at all") */
        for (int i = 0; i < 3; i++) if (g_xf_seen[i]){
            static const char *tn[3] = { "VIEW", "PROJECTION", "WORLD" };
            fprintf(stderr, "  [census]   SetTransform(%s) last matrix (caller 0x%08x):\n", tn[i], g_xf_site[i]);
            for (int rw = 0; rw < 4; rw++)
                fprintf(stderr, "  [census]     %10.4f %10.4f %10.4f %10.4f\n",
                        g_xf_m[i][rw*4], g_xf_m[i][rw*4+1], g_xf_m[i][rw*4+2], g_xf_m[i][rw*4+3]);
            g_xf_seen[i] = 0;              /* once */
        }
        if (g_cz_vscm){
            fprintf(stderr, "  [census]   SetVertexShaderConstantF matrix (site 0x%08x):\n", g_cz_m4_site);
            for (int rw = 0; rw < 4; rw++)
                fprintf(stderr, "  [census]     %10.4f %10.4f %10.4f %10.4f\n",
                        g_cz_m4[rw*4], g_cz_m4[rw*4+1], g_cz_m4[rw*4+2], g_cz_m4[rw*4+3]);
        }
        if (g_cz_fxmat){
            fprintf(stderr, "  [census]   effect SetMatrix \"%s\" (site 0x%08x):\n", g_cz_fxm_nm, g_cz_fxm_site);
            for (int rw = 0; rw < 4; rw++)
                fprintf(stderr, "  [census]     %10.4f %10.4f %10.4f %10.4f\n",
                        g_cz_fxm[rw*4], g_cz_fxm[rw*4+1], g_cz_fxm[rw*4+2], g_cz_fxm[rw*4+3]);
        }
        if (g_cz_fxvec)
            fprintf(stderr, "  [census]   effect SetVector \"%s\" = (%.4g %.4g %.4g %.4g)\n",
                    g_cz_fxv_nm, (double)g_cz_fxv[0], (double)g_cz_fxv[1],
                    (double)g_cz_fxv[2], (double)g_cz_fxv[3]);
        com_ui_space_report(present);          /* now one frame's worth */
    }
    /* card t_905fd3d8: OUTSIDE the "every 20th present" gate — the frames that
     * matter here are 400/401/402, and the gate never printed them. */
    { const char *rl = ENVC("RTLOG");
      if (g_rtw_n && rl && *rl && envlist_has(rl, (long)present)){
          fprintf(stderr, "  [census] present %u: %d offscreen target(s) written this frame:",
                  present, g_rtw_n);
          for (int i = 0; i < g_rtw_n && i < 24; i++)
              fprintf(stderr, " id%u=%ud/%lut", g_rtw[i].id, g_rtw[i].draws, g_rtw[i].tris);
          fprintf(stderr, "\n");
      } }
    { const char *rd = ENVC("RTDUMP");
      if (rd && *rd && envlist_has(rd, (long)present)){
          void metal_fbo_stats(const char *);
          void metal_tex_stats_at(unsigned, const char *, long);
          char tg[64];
          fprintf(stderr, "  [rtdump] present %u: %d offscreen target(s) written\n",
                  present, g_rtw_n);
          { void metal_rt_depth_stats(unsigned, const char *);
            for (int i = 0; i < g_rtw_n && i < 4; i++)
                metal_rt_depth_stats(g_rtw[i].id, "rtdump");
            fprintf(stderr, "  [depth] estado no presente: depthtest=%s func=%d zmask=%d\n",
                    g_rs[7] ? "on" : "off", (int)g_rs[23], (int)g_rs[14]); }
          for (int i = 0; i < g_rtw_n; i++){
              snprintf(tg, sizeof tg, "rt%u@%u(%ud,%lut)", g_rtw[i].id, present,
                       g_rtw[i].draws, g_rtw[i].tris);
              metal_tex_stats_at(g_rtw[i].id, tg, (long)present);
          }
          snprintf(tg, sizeof tg, "BACKBUF@%u", present);
          metal_fbo_stats(tg);
      } }
    com_census_reset();
}

/* D3DDECLTYPE -> read 4 floats into a v# register */
static void decl_fetch(uint32_t addr, unsigned type, float out[4]){
    out[0]=out[1]=out[2]=0.f; out[3]=1.f;
    switch (type){
    case 0: out[0]=MRF32(addr); break;                                   /* FLOAT1 */
    case 1: out[0]=MRF32(addr); out[1]=MRF32(addr+4); break;             /* FLOAT2 */
    case 2: out[0]=MRF32(addr); out[1]=MRF32(addr+4);
            out[2]=MRF32(addr+8); break;                                 /* FLOAT3 */
    case 3: out[0]=MRF32(addr); out[1]=MRF32(addr+4);
            out[2]=MRF32(addr+8); out[3]=MRF32(addr+12); break;          /* FLOAT4 */
    case 4: /* D3DCOLOR: B,G,R,A in memory -> (R,G,B,A) */
            out[0]=MR8(addr+2)/255.f; out[1]=MR8(addr+1)/255.f;
            out[2]=MR8(addr)/255.f;   out[3]=MR8(addr+3)/255.f; break;
    case 5: out[0]=MR8(addr); out[1]=MR8(addr+1);
            out[2]=MR8(addr+2); out[3]=MR8(addr+3); break;               /* UBYTE4 */
    case 8: out[0]=MR8(addr)/255.f; out[1]=MR8(addr+1)/255.f;
            out[2]=MR8(addr+2)/255.f; out[3]=MR8(addr+3)/255.f; break;   /* UBYTE4N */
    case 6: out[0]=(int16_t)MR16(addr); out[1]=(int16_t)MR16(addr+2); break;
    case 7: out[0]=(int16_t)MR16(addr);   out[1]=(int16_t)MR16(addr+2);
            out[2]=(int16_t)MR16(addr+4); out[3]=(int16_t)MR16(addr+6); break;
    case 9: out[0]=(int16_t)MR16(addr)/32767.f;
            out[1]=(int16_t)MR16(addr+2)/32767.f; break;
    case 10:out[0]=(int16_t)MR16(addr)/32767.f;   out[1]=(int16_t)MR16(addr+2)/32767.f;
            out[2]=(int16_t)MR16(addr+4)/32767.f; out[3]=(int16_t)MR16(addr+6)/32767.f; break;
    case 11:out[0]=MR16(addr)/65535.f; out[1]=MR16(addr+2)/65535.f; break;
    case 12:out[0]=MR16(addr)/65535.f;   out[1]=MR16(addr+2)/65535.f;
            out[2]=MR16(addr+4)/65535.f; out[3]=MR16(addr+6)/65535.f; break;
    default: break;
    }
}

/* --- DRAWDUMP=<frame#>: dump every draw of that frame in detail --- */
static uint32_t g_present_no;
/* card F4: which presenter the game uses.  The input tick must run exactly
 * once per frame, so the swap-chain path (the one BFH uses) owns it and the
 * device path only ticks while no swap-chain Present has been seen. */
static int g_swap_present_seen = 0;
#define ZSURF_MAGIC 0x5A535246u   /* 'ZSRF': Z surface object, +52 = id */
static uint32_t g_cur_zid = 1;           /* bound Z surface (0 = none) */
/* Back buffer surface (+40 = 1); its size follows Reset. */
static uint32_t bb_surface(void){
    uint32_t sf = dev_surface_kind(&g_bb_surf, IF_SURF);
    if (sf){ MR32(sf+4)=g_bb_w; MR32(sf+8)=g_bb_h; MR32(sf+20)=22u; MR32(sf+40)=1; }
    return sf;
}
/* Implicit depth surface (zid 1) and the "no depth" surface (zid 0). */
static uint32_t z_surface(uint32_t zid){
    uint32_t sf = dev_surface_kind(zid ? &g_zimp_surf : &g_znull_surf, IF_SURF);
    if (sf){ MR32(sf+4)=g_bb_w; MR32(sf+8)=g_bb_h; MR32(sf+20)=80u; MR32(sf+40)=4;
             MR32(sf+52)=zid; MR32(sf+56)=ZSURF_MAGIC; }
    return sf;
}
/* --- device loss / re-creation -----------------------------------------
 * When the window mode changes (full screen <-> window) the drawing
 * resolution must change too; the game's render targets depend on the
 * device size, so ONLY the game itself can do that, with Reset.  As on
 * Windows at alt-tab we report the device as "lost": Present returns
 * D3DERR_DEVICELOST, TestCooperativeLevel D3DERR_DEVICENOTRESET, the game
 * releases its resources and calls Reset, res_pick picks a size for the
 * new mode. */
static _Atomic int g_lost = 0;
static unsigned long g_tcl_n = 0, g_tcl_lost_n = 0, g_lost_presents = 0, g_resets = 0;
void com_request_reset(void){
    if (!g_dev) return;          /* no device yet: CreateDevice will see the new mode anyway */
    atomic_store(&g_lost, 1); }
static int g_wc_armed = 0, g_wc_after = 0;
static int      g_dd_want    = -1;
static int dd_on(void){
    static int init=0;
    if (!init){ init=1; const char *e=ENVC("DRAWDUMP"); g_dd_want = e&&*e ? atoi(e) : -1; }
    return g_dd_want >= 0 && (uint32_t)g_dd_want == g_present_no;
}
static void dd_decl(uint32_t d){
    uint32_t el = (d && mem_is_committed(d+4)) ? MR32(d+4) : 0;
    static const char *TY[]={"FLOAT1","FLOAT2","FLOAT3","FLOAT4","D3DCOLOR","UBYTE4",
        "SHORT2","SHORT4","UBYTE4N","SHORT2N","SHORT4N","USHORT2N","USHORT4N",
        "UDEC3","DEC3N","FLOAT16_2","FLOAT16_4","UNUSED"};
    static const char *US[]={"POSITION","BLENDWEIGHT","BLENDINDICES","NORMAL","PSIZE",
        "TEXCOORD","TANGENT","BINORMAL","TESSFACTOR","POSITIONT","COLOR","FOG",
        "DEPTH","SAMPLE"};
    if (!el){ fprintf(stderr,"      decl=0x%08x (no declaration)\n", d); return; }
    fprintf(stderr,"      decl=0x%08x:", d);
    for (uint32_t k=0;k<16;k++){
        uint32_t e=el+8u*k;
        if (!mem_is_committed(e+7)) break;
        uint32_t of=MR16(e+2), ty=MR8(e+4), us=MR8(e+6), ui=MR8(e+7);
        if (MR16(e)==0xFFu && ty==17u) break;
        fprintf(stderr," %u:%s/%s%u", of, ty<18?TY[ty]:"?", us<14?US[us]:"?", ui);
    }
    fprintf(stderr,"\n");
}
static const char *g_last_nm=""; static int g_last_m=-1;
const char *com_last_name(void){ return g_last_nm; }
int com_last_method(void){ return g_last_m; }
int g_com_trace = 0;
void com_set_trace(int v){ g_com_trace=v; }
void draw_stats_save(uint64_t*,uint64_t*);
/* During replay (state block Apply) the arguments come from the record,
 * not from the guest stack. */
static const uint32_t *g_arg_ovr = 0;
static uint32_t A(CPU*c,int i){
    if (g_arg_ovr) return g_arg_ovr[i & 7];
    return MR32(c->esp + 4u*(uint32_t)i);
}

/* --- run a guest callback as stdcall --------------------
 * DirectInput's EnumDevices family works with callbacks.  If the callback
 * is never made the game finds NO input device at all: the mouse cursor
 * is read but menu actions are bound to nothing.
 * The CPU state is preserved; with stdcall the callee pops the arguments. */
uint32_t call_guest(CPU *c, uint32_t fn, int nargs, const uint32_t *args){
    if (!fn) return 0;
    CPU save = *c;
    for (int i = nargs - 1; i >= 0; i--) PUSH32(args[i]);
    PUSH32(0xDEADBEEFu);                    /* fake return address */
    dispatch_indirect(c, fn);
    uint32_t ret = c->eax;
    *c = save;                              /* back to the pre-call state */
    return ret;
}

/* GUID_SysKeyboard / GUID_SysMouse (DirectInput system devices) */
static void put_guid(uint32_t p, uint32_t d1, uint16_t d2, uint16_t d3,
                     const uint8_t d4[8]){
    MR32(p)=d1; MR16(p+4)=d2; MR16(p+6)=d3;
    for (int i=0;i<8;i++) MR8(p+8+i)=d4[i];
}

/* Fill a DIDEVICEINSTANCEA (580 bytes) and return its address. */
static uint32_t make_devinst(int keyboard);
uint32_t com_devinst(int keyboard){ return make_devinst(keyboard); }   /* dinput_kbd.c */
static uint32_t make_devinst(int keyboard){
    static uint32_t kb = 0, ms = 0;
    uint32_t *slot = keyboard ? &kb : &ms;
    if (*slot) return *slot;
    uint32_t p = gbuf_alloc(600);
    memset(g_mem+p, 0, 600);
    MR32(p) = 580u;                                   /* dwSize */
    static const uint8_t tail[8] = {0xBF,0xC7,0x44,0x45,0x53,0x54,0x00,0x00};
    put_guid(p+4,  keyboard?0x6F1D2B61u:0x6F1D2B60u, 0xD5A0, 0x11CF, tail);
    put_guid(p+20, keyboard?0x6F1D2B61u:0x6F1D2B60u, 0xD5A0, 0x11CF, tail);
    /* dwDevType: subtype << 8 | type.  0x13=KEYBOARD (PCENH), 0x12=MOUSE */
    MR32(p+36) = keyboard ? 0x0413u : 0x0212u;
    snprintf((char*)(g_mem+p+40),  260, "%s", keyboard ? "Keyboard" : "Mouse");
    snprintf((char*)(g_mem+p+300), 260, "%s", keyboard ? "Keyboard" : "Mouse");
    *slot = p;
    return p;
}

static void fill_caps(uint32_t p);


/* --- vertex processing: gather inputs per the declaration, run the shader --- */
typedef struct { uint16_t off; uint8_t type; int8_t reg; } DElem;

static int g_fixmat = -1;
static uint64_t g_t_draw_ns = 0, g_v_xform = 0;
static uint64_t g_t_vs_ns = 0;
static uint64_t g_v_per_vs[64] = {0};
/* Draw path timing statistics (exit report) only with DRAWTIME=1: two clock
 * reads per draw were ~0.8% of the guest thread in the real game. */
static inline uint64_t now_ns(void){
    static int on = -1;
    if (on < 0) on = getenv("DRAWTIME") != NULL;
    if (!on) return 0;
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts);
    return (uint64_t)ts.tv_sec*1000000000ull + (uint64_t)ts.tv_nsec;
}
/* GPU shader id for a (vertex shader, vertex declaration) pair.  The
 * same bytecode can be used with different declarations, so the key is
 * the two together. */
#define MAXGVS 256
static struct { uint32_t vs, decl; int gid, state; } g_gvs[MAXGVS];
static int g_gvsn = 0, g_gvs_next = 1;
static int g_gvs_nk[MAXGVS];
static int g_gpuvs = -1;
static uint64_t g_gpuvs_draws = 0, g_gpuvs_fail = 0, g_gpuvs_drop = 0;

static int gpuvs_id(const VSProg *prog, uint32_t vs, uint32_t decl,
                    const DElem *el, int nel){
    for (int i = 0; i < g_gvsn; i++)
        if (g_gvs[i].vs == vs && g_gvs[i].decl == decl)
            return g_gvs[i].state > 0 ? g_gvs[i].gid : -1;
    if (g_gvsn >= MAXGVS || g_gvs_next >= MAXGVS) return -1;
    int slot = g_gvsn++;
    g_gvs[slot].vs = vs; g_gvs[slot].decl = decl;
    g_gvs[slot].state = -1; g_gvs[slot].gid = 0;

    int dcl[16][2];
    for (int i = 0; i < 16; i++){ dcl[i][0] = -1; dcl[i][1] = 0; }
    for (int k = 0; k < nel; k++){
        int rg = el[k].reg;
        if (rg >= 0 && rg < 16){ dcl[rg][0] = (int)el[k].off; dcl[rg][1] = (int)el[k].type; }
    }
    int gid = g_gvs_next;
    /* GPUVSMASK: which translated shaders are allowed (bit0=vs_1).
     * For bisecting an image bug shader by shader. */
    { static long long mask = -1;        /* 64 bits on wasm32 too (ids go past 32) */
      if (mask < 0){ const char *em = ENVC("GPUVSMASK");
                     mask = (em && *em) ? strtoll(em, 0, 0) : -1LL; }
      if (mask >= 0 && !((mask >> (gid-1)) & 1LL)){
          if (ENVC("GPUVSLOG"))
              fprintf(stderr, "  [gpuvs] shader=%u decl=%08x -> outside the mask, on the CPU\n", vs, decl);
          g_gvs_next++;         /* consume the id anyway so the mask bits do not shift */
          return -1;
      } }
    static char msl[160*1024];          /* HD: + capture kernel */
#ifdef __wasm__
    int len = vs_to_wgsl(prog, gid, (const int (*)[2])dcl, msl, sizeof msl);
    if (wgsl_dump_on()) wgsl_dump_vs(gid, (int)vs, decl, (const int (*)[2])dcl, msl, len);
#else
    int len = vs_to_msl(prog, gid, (const int (*)[2])dcl, msl, sizeof msl);
#endif
    if (len <= 0){ g_gpuvs_fail++; return -1; }
    void metal_register_vs(int, const char *);
    int  metal_vs_ready(int);
    metal_register_vs(gid, msl);
    if (!metal_vs_ready(gid)){ g_gpuvs_fail++; return -1; }
    g_gvs_next++;
    g_gvs[slot].gid = gid; g_gvs[slot].state = 1;
    g_gvs_nk[gid] = vs_kmax(prog);
#ifdef __wasm__
    /* the falloff of a lit shader (oT2.x = s * w + o) for the other cars' headlights */
    { float rp[2]; void headlights_vs_ramp(float, float);
      if (vs_light_creg(prog, rp) >= 0) headlights_vs_ramp(rp[0], rp[1]); }
#endif
#if NFS_ENHANCED
    /* HD ray tracing experiment: offset/type of the position element, the
     * constant register of the position matrix and whether it is skinned
     * (BLENDINDICES = usage 2). */
    { int pr = vs_input_reg(prog, 0, 0), po = -1, pty = -1, cw = -1;
      for (int k = 0; k < nel; k++) if (el[k].reg == pr){ po = (int)el[k].off; pty = (int)el[k].type; }
      int cx = vs_pos_creg(prog, &cw);
      float ramp[2] = { 0.005f, 0.5f };
      int lr = vs_light_creg(prog, ramp);
      void metal_hd_vs_info(int, int, int, int, int, int, int, float, float);
      metal_hd_vs_info(gid, po, pty, (cw == cx + 3) ? cx : -1,
                       vs_input_reg(prog, 2, 0) >= 0 || vs_input_reg(prog, 1, 0) >= 0,
                       vs_fog_creg(prog), lr, ramp[0], ramp[1]); }
#endif
    if (ENVC("GPUVSLOG"))
        fprintf(stderr, "  [gpuvs] shader=%u decl=%08x -> vs_%d (%u instructions, %d constants)%s\n",
                vs, decl, gid, vs_ninstr(prog), g_gvs_nk[gid],
                vs_writes_fog(prog) ? "  [WRITES oFog]" : "");
    /* GPUVSDUMP=<gid>: print the generated MSL and the source bytecode. */
    { const char *dv = ENVC("GPUVSDUMP");
      if (dv && *dv && atoi(dv) == gid){
          fprintf(stderr, "--- vs_%d source disassembly ---\n", gid);
          vs_disasm(prog, stderr);
          fprintf(stderr, "--- vs_%d generated MSL ---\n%s\n", gid, msl);
      } }
    return gid;
}

/* The game's front-end WorldViewProj matrix arrives broken (only rows 2
 * and 3 are written).  FIXMAT: if it is broken, put in a sensible matrix.
 * The decision does not change during a draw, so it is made once OUTSIDE
 * the vertex loop; the CPU and GPU paths use the same helper so the two
 * do not diverge. */
/* --- Widescreen (Hor+) -------------------------------------------------
 * NFSU2 is designed for 4:3: ALL 6 rows of the internal resolution table
 * are 4:3 and index 6+ overruns the array, so 1080p cannot be picked in
 * the menu.  With the device at 1920x1080 the game renders the same 4:3
 * image and STRETCHES it horizontally (measured: the 1080p frame is a
 * pure stretch of the 4:3 frame -- difference 2.03, vertical-crop
 * hypothesis 34.2).
 * Fix: in perspective draws scale clip-space x by game_aspect/device_aspect.
 * The proportions are corrected and MORE of the scene shows horizontally
 * (Hor+).  Telling them apart: oPos.w = dot(v, c3); c3.w=0 in perspective,
 * c3.w=1 in the orthographic (UI) matrix.  The UI is left alone. */
static float g_aspfix = 1.f;
/* Hor+ factor (for clip-space x); the HD composite pass uses it to bring
 * the camera into the same space as the geometry drawn on screen. */
float com_aspfix(void){ return ws_persp_x(); }
#if NFS_ENHANCED
static VSProg *g_psprog[256];
/* Reflection-separation variant: base ps (cube=1 for the cube variant),
 * reflection stage k, Metal id vid.  1 on success. */
int com_ps_refl_variant(int base, int cube, int k, int vid){
    if (base <= 0 || base >= 256 || !g_psprog[base]) return 0;
    static char msl[32768];
    if (ps_to_msl_ex2(g_psprog[base], vid, msl, sizeof msl, cube ? 1u : 0u, k) <= 0) return 0;
    void metal_register_ps(int, const char *);
    metal_register_ps(vid, msl);
    fprintf(stderr, "[HD] reflection variant: ps %d%s stage %d -> %d\n",
            base, cube ? " (cube)" : "", k, vid);
    return 1;
}
#endif
static uint32_t g_req_w = 0, g_req_h = 0;   /* the resolution the game believes it has */
unsigned long g_asp_persp = 0, g_asp_ortho = 0;
/* Perspective draws the renderer rescaled into an off-screen target
 * (NFSU2_FOV=renderer): cube map faces and other render targets. */
static unsigned long g_asp_cube = 0, g_asp_rt = 0;
/* Resolution the game asks for -> resolution the device REALLY draws at.
 * Three rules are gathered in one place: the NFSRES pin, the widescreen
 * choice from the menu and the Retina pixel density.  CreateDevice and
 * Reset MUST use the same rule: Reset used to pass the raw value through,
 * so changing the resolution in game silently undid the correction. */
static void res_pick(uint32_t gw, uint32_t gh, uint32_t *dw, uint32_t *dh){
    static int rdone = 0, pinned = 0;
    static uint32_t rw = 0, rh = 0;
    *dw = gw; *dh = gh;
    /* The cursor must be in the space the game BELIEVES in, not on the drawable. */
    { void metal_set_game_size(unsigned,unsigned); metal_set_game_size(gw, gh); }
    if (!rdone){ rdone = 1; const char *e = ENVC("NFSRES");
        if (e && *e){ unsigned a = 0, b = 0;
            if (sscanf(e, "%ux%u", &a, &b) == 2 && a >= 640 && b >= 480
                && a <= 8192 && b <= 8192){ rw = a; rh = b; pinned = 1; } } }
    uint32_t aw = rw, ah = rh;
    int row = tbl_row(gw, gh);
    g_cur_row = row;
    if (modemap_on()) modes_refresh();                 /* screen row + menu strings */
    if (!pinned && row >= 0 && modemap_on()){
        aw = g_modes[row][0]; ah = g_modes[row][1];
        fprintf(stderr,"com: menu row %d -> %ux%u\n", row + 1, aw, ah);
    }
    else if (!pinned){
        uint32_t bw = aw ? aw : gw, bh = ah ? ah : gh;
        const char *nv = ENVC("NFSNATIVE");
        if (bw && bh && !(nv && nv[0] == '0')){
            void metal_native_size(unsigned,unsigned,unsigned*,unsigned*);
            unsigned nw = bw, nh = bh;
            metal_native_size(bw, bh, &nw, &nh);
            if (nw > bw || nh > bh){ aw = nw; ah = nh; } }
    }
    if (!aw || !ah){
        /* No override: device = what the game asked for.  Values left over
         * from an earlier CreateDevice must not go stale after a Reset
         * (RT resizing and GetDisplayMode look at them). */
        g_req_w = g_req_h = 0; g_aspfix = 1.f;
        ws_set_mapping(1.f);
        { void metal_set_ui_aspect(float, float); metal_set_ui_aspect(1.f, 1.f); }
        return;
    }
    g_req_w = gw; g_req_h = gh;
    /* The game keeps drawing for its own aspect; we compensate for the
     * difference in clip space.  If the aspect is kept exactly, this
     * factor stays 1.0. */
    if (gw && gh){
        float ga = (float)gw / (float)gh, da = (float)aw / (float)ah;
        g_aspfix = ga / da;
        const char *ov = ENVC("ASPFIX");
        if (ov && *ov) g_aspfix = (float)atof(ov);
    }
    *dw = aw; *dh = ah;
    /* widescreen.c decides what the renderer and the game hooks do with
     * the ratio; the mouse maps onto the 4:3 HUD the same way. */
    ws_set_mapping(g_aspfix);
    { void metal_set_ui_aspect(float, float); metal_set_ui_aspect(ws_ui_x(), ws_ui_y()); }
    fprintf(stderr,"com: device resolution %ux%u -> %ux%u (aspfix=%.4f)\n",
            gw, gh, aw, ah, (double)g_aspfix);
}
/* Copy ONLY the part of the constant file this shader reads.
 * Previously the whole file (4416 bytes) was copied per draw just to
 * scale one row (16 bytes): 1316 copies per frame in a race, 5.7 MB,
 * 0.14 ms (measured).  Downstream never reads outside [0, vs_kmax): the
 * GPU path hands metal_draw_raw exactly vs_kmax rows, and the CPU path
 * vs_run stays within that bound too (with relative addressing vs_kmax
 * is 256 anyway). */
static int16_t g_vs_kmax[MAXVS];          /* 0 = not looked up yet */
static void vsk_copy_used(VSConst *dst, const VSConst *src, const VSProg *prog){
    unsigned vs = g_cur_vs;
    int n = (vs < MAXVS) ? g_vs_kmax[vs] : 0;
    if (n <= 0){ n = vs_kmax(prog); if (n < 1) n = 1; if (n > 256) n = 256;
                 if (vs < MAXVS) g_vs_kmax[vs] = (int16_t)n; }
    memcpy(dst->f, src->f, (size_t)n * sizeof dst->f[0]);
    memcpy(dst->i, src->i, sizeof dst->i);
    memcpy(dst->b, src->b, sizeof dst->b);
}
/* The constant register of the position matrix differs per shader; resolve
 * it once and keep it (-2 = not looked up yet). */
static int8_t g_pos_cx[MAXVS], g_pos_cy[MAXVS], g_pos_cw[MAXVS]; static uint8_t g_pos_seen[MAXVS];
static unsigned long g_asp_np[MAXVS], g_asp_no[MAXVS]; static float g_asp_cw3[MAXVS];
/* WSLOG=1 (diagnostic): first draw of every (target, shader, kind) with the
 * position rows, so it is visible which passes the aspect fix touches. */
static void ws_log_draw(const char *kind, const VSConst *vsk, int cx, int cw){
    static int on = -1, n = 0;
    static struct { unsigned rt, vs; char k; } seen[512];
    if (on < 0) on = ENVC("WSLOG") != NULL;
    if (!on || n >= 512) return;
    for (int i = 0; i < n; i++)
        if (seen[i].rt == g_cur_rt && seen[i].vs == g_cur_vs && seen[i].k == kind[0]) return;
    seen[n].rt = g_cur_rt; seen[n].vs = g_cur_vs; seen[n].k = kind[0]; n++;
    unsigned w = 0, h = 0; void metal_tex_size(unsigned, unsigned*, unsigned*);
    metal_tex_size(g_cur_rt, &w, &h);
    fprintf(stderr, "  [ws] f=%u rt=%u (%ux%u) vs=%u ps=%d %s", g_present_no, g_cur_rt, w, h,
            g_cur_vs, g_cur_ps_id, kind);
    if (cx >= 0) fprintf(stderr, " cx=c%d(%.5f %.5f %.5f %.5f)", cx,
            vsk->f[cx][0], vsk->f[cx][1], vsk->f[cx][2], vsk->f[cx][3]);
    if (cw >= 0) fprintf(stderr, " cw=c%d(%.5f %.5f %.5f %.5f)", cw,
            vsk->f[cw][0], vsk->f[cw][1], vsk->f[cw][2], vsk->f[cw][3]);
    fprintf(stderr, "\n");
}
/* this draw's 2D UI band (aspect_apply), 1 = none */
static float g_ui_clip = 1.f;
static const VSConst *aspect_apply(const VSConst *vsk, const VSProg *prog){
    if (g_aspfix == 1.f || !prog) return vsk;
    unsigned vs = g_cur_vs;
    if (vs >= MAXVS) return vsk;
    if (!g_pos_seen[vs]){
        int w = -1; int x = vs_pos_creg(prog, &w), y = vs_pos_creg_y(prog);
        g_pos_cx[vs] = (int8_t)((x >= 0 && x <= 120) ? x : -1);
        g_pos_cy[vs] = (int8_t)((y >= 0 && y <= 121) ? y : -1);
        g_pos_cw[vs] = (int8_t)((w >= 0 && w <= 123) ? w : -1);
        g_pos_seen[vs] = 1;
    }
    int cx = g_pos_cx[vs], cy = g_pos_cy[vs], cw = g_pos_cw[vs];
    if (cx < 0 || cw < 0){ g_asp_ortho++; ws_log_draw("none", vsk, cx, cw); return vsk; }
    /* Perspective?  oPos.w = dot(v, c[cw]).  In an orthographic/screen matrix
     * this row is (0,0,0,1): w is constant 1.  In a perspective one the xyz
     * part is the view axis and is NOT ZERO (the w component is the camera
     * distance -- measured: 5.79 / 222.0 / -86.5, so a "w==0" test was wrong). */
    g_asp_cw3[vs] = vsk->f[cw][3];
    float sx, sy;
    float ax = fabsf(vsk->f[cw][0]) + fabsf(vsk->f[cw][1]) + fabsf(vsk->f[cw][2]);
    int ortho = ax < 1e-6f;
    if (ortho){
        g_asp_ortho++; g_asp_no[vs]++; ws_log_draw("ortho", vsk, cx, cw);
        /* The 4:3 HUD is shown in the middle of the screen, so circles stay
         * circles (HUDFIX=0: stretched).  Full-screen post-processing quads
         * have no position matrix and never get here.  Only for the screen
         * (and screen-sized targets): the rear-view mirror's rounded mask is
         * an identity-matrix quad drawn into its own 256x256 target, and
         * narrowing it left the target's corners unmasked (stale content
         * beside the mirror). */
        sx = ws_ui_x(); sy = ws_ui_y();
        if (g_cur_rt){
            static unsigned rt_seen = 0; static int rt_screen = 0;
            if (g_cur_rt != rt_seen){
                unsigned w = 0, h = 0; void metal_tex_size(unsigned, unsigned *, unsigned *);
                metal_tex_size(g_cur_rt, &w, &h);
                rt_seen = g_cur_rt; rt_screen = (w == g_bb_w && h == g_bb_h);
            }
            if (!rt_screen) sx = sy = 1.f;
        }
        /* A quad the game draws over the whole target (the rain tint) is in
         * HUD units too, but must cover the whole screen (widescreen.c). */
        if (ws_fill_target()) sx = sy = 1.f;
        /* Narrower than 4:3 the HUD space is a band across the middle, and
         * what the game parks outside 640x480 would show above and below it:
         * the draw is kept to the band (gpu_web.c metal_set_ui_clip), but for
         * the cutscene bars, which belong on the picture's edges. */
        if (sy < 1.f && !ws_take_border_quad()) g_ui_clip = sy;
        if (ENVC("ASPLOG")){ static int no = 0;
            if (no < 6){ no++;
                fprintf(stderr,"  [asp-ortho] vs=%u cx=%d cw=%d  c%d=(%.4f %.4f %.4f %.4f)"
                        "  c%d=(%.4f %.4f %.4f %.4f)\n", vs, cx, cw,
                        cx, vsk->f[cx][0],vsk->f[cx][1],vsk->f[cx][2],vsk->f[cx][3],
                        cw, vsk->f[cw][0],vsk->f[cw][1],vsk->f[cw][2],vsk->f[cw][3]); } }
    } else {
        g_asp_persp++; g_asp_np[vs]++; ws_log_draw("persp", vsk, cx, cw);
        /* Hor+ is applied in the game's projection setup (widescreen.c);
         * NFSU2_FOV=renderer scales every perspective draw here instead. */
        sx = ws_persp_x(); sy = ws_persp_y();
    }
    if (sx == 1.f && (sy == 1.f || cy < 0)) return vsk;
    if (!ortho && g_cur_rt){ int metal_tex_is_cube(unsigned);
        if (metal_tex_is_cube(g_cur_rt)) g_asp_cube++; else g_asp_rt++; }
    static VSConst tmp;
    vsk_copy_used(&tmp, vsk, prog);
    for (int k = 0; k < 4; k++){
        tmp.f[cx][k] *= sx;
        if (cy >= 0) tmp.f[cy][k] *= sy;
    }
    if (!ortho && ENVC("ASPLOG")){ static int n = 0;
        if (n < 6){ n++;
            fprintf(stderr,"  [asp] vs=%u c%d=(%.4f %.4f %.4f %.4f) -> (%.4f %.4f %.4f %.4f)"
                    "  c%d=(%.3f %.3f %.3f %.3f)\n", g_cur_vs, cx,
                    vsk->f[cx][0],vsk->f[cx][1],vsk->f[cx][2],vsk->f[cx][3],
                    tmp.f[cx][0],tmp.f[cx][1],tmp.f[cx][2],tmp.f[cx][3],
                    cw, vsk->f[cw][0],vsk->f[cw][1],vsk->f[cw][2],vsk->f[cw][3]); } }
    return &tmp;
}

uint64_t g_fixmat_hits = 0;      /* v12na: how often the "broken WVP" pattern was seen */
static const VSConst *fixmat_apply(const VSConst *vsk){
    if (!(vsk->f[3][3] == 0.f && vsk->f[3][0] == 0.f &&
          vsk->f[0][0] == 0.f && vsk->f[1][1] == 0.f)) return vsk;
    if (g_fixmat_hits++ == 0) fprintf(stderr, "com: FIXMAT pattern seen for the first time (FIXMAT=%s)\n",
                                      ENVC("FIXMAT") ? ENVC("FIXMAT") : "-");
    if (g_fixmat < 0){ const char *e6 = ENVC("FIXMAT");
                       g_fixmat = (e6 && *e6 && *e6 != '0') ? 1 : 0; }
    if (!g_fixmat) return vsk;
    static VSConst tmp;
    static int mode = -1;
    if (mode < 0){ const char *e4 = ENVC("FIXMAT_MODE"); mode = e4 ? atoi(e4) : 0; }
    memcpy(&tmp, vsk, sizeof tmp);
    if (mode == 4){
        static float t4 = -1e30f;
        if (t4 == -1e30f){ const char *e9 = ENVC("FIXMAT_YOFF");
                           t4 = e9 ? (float)atof(e9) : 0.f; }
        memset(tmp.f, 0, sizeof tmp.f);
        tmp.f[0][0]=1.f; tmp.f[1][1]=1.f; tmp.f[1][3]=t4;
        tmp.f[2][2]=1.f; tmp.f[3][3]=1.f;
        return &tmp;
    }
    if (mode == 3){
        /* The raw positions are already in clip space; the matrix the
         * game meant to write is the identity. */
        memset(tmp.f, 0, sizeof tmp.f);
        tmp.f[0][0]=1.f; tmp.f[1][1]=1.f; tmp.f[2][2]=1.f; tmp.f[3][3]=1.f;
        return &tmp;
    }
    if (mode == 1 || mode == 2){
        float ys = (mode == 1) ? -1.f : 1.f;
        float yb = (mode == 1) ?  1.f : -1.f;
        tmp.f[0][0]=0.75f; tmp.f[0][1]=0; tmp.f[0][2]=0; tmp.f[0][3]=0;
        tmp.f[1][0]=0; tmp.f[1][1]=ys; tmp.f[1][2]=0; tmp.f[1][3]=yb;
        tmp.f[2][0]=0; tmp.f[2][1]=0; tmp.f[2][2]=1.f; tmp.f[2][3]=0;
        tmp.f[3][0]=0; tmp.f[3][1]=0; tmp.f[3][2]=0; tmp.f[3][3]=1.f;
        return &tmp;
    }
    tmp.f[0][0]=0.75f; tmp.f[0][1]=0; tmp.f[0][2]=0; tmp.f[0][3]=0;
    { static float yoff = -1e30f, ysc = 1.f;
      if (yoff == -1e30f){
          const char *e2 = ENVC("FIXMAT_YOFF");
          const char *e3 = ENVC("FIXMAT_YSCALE");
          yoff = e2 ? (float)atof(e2) : 0.f;
          ysc  = e3 ? (float)atof(e3) : 1.f; }
      tmp.f[1][0]=0; tmp.f[1][1]=ysc; tmp.f[1][2]=0; tmp.f[1][3]=-yoff; }
    tmp.f[2][0]=0; tmp.f[2][1]=0; tmp.f[2][2]=1.f; tmp.f[2][3]=0;
    tmp.f[3][0]=0; tmp.f[3][1]=0; tmp.f[3][2]=0; tmp.f[3][3]=1.f;
    return &tmp;
}

/* Per stage: "which coordinate set + projective divide".
 * D3DTSS_TEXCOORDINDEX = 11, D3DTSS_TEXTURETRANSFORMFLAGS = 24.
 * Encoding: index + 16*mode  (mode 0 = no divide, 1 = /z, 2 = /w).
 * In the trace, across 422 thousand calls, stages 1 and 2 use COORDINATE 0;
 * we were giving stage N coordinate N. */
/* Carry the game's D3DSAMP_* state over to the Metal sampler.
 * D3DSAMP: 1=ADDRESSU 2=ADDRESSV 5=MAGFILTER 6=MINFILTER 7=MIPFILTER
 *          9=MAXMIPLEVEL 10=MAXANISOTROPY
 * Previously all of it was ignored and everything was drawn linear+mip-linear. */
static void smp_push(void){
    void metal_set_samplers(const unsigned k[4]);
    unsigned k[4];
    for (int st = 0; st < 4; st++){
        unsigned mn = g_smp_raw[st][6], mg = g_smp_raw[st][5], mp = g_smp_raw[st][7];
        unsigned au = g_smp_raw[st][1], av = g_smp_raw[st][2], an = g_smp_raw[st][10];
        if (mn < 1u || mn > 3u) mn = 2u;          /* invalid/unset -> LINEAR */
        if (mg < 1u || mg > 3u) mg = 2u;
        if (mp > 2u) mp = 0u;
        if (au < 1u || au > 5u) au = 1u;          /* -> WRAP */
        if (av < 1u || av > 5u) av = 1u;
        if (an < 1u) an = 1u; if (an > 16u) an = 16u;
        unsigned al = 0; while ((1u << al) < an) al++;
        k[st] = (mn & 3u) | ((mg & 3u) << 2) | ((mp & 3u) << 4)
              | ((au & 7u) << 6) | ((av & 7u) << 9) | ((al & 7u) << 12);
    }
    metal_set_samplers(k);
}

static void texproj_push(void){
    void metal_set_texproj(const float[4]);
    float sel[4];
    for (int st = 0; st < 4; st++){
        unsigned ci  = g_tss_raw[st][11] & 0xFFFFu;
        unsigned ttf = g_tss_raw[st][24];
        if (ci > 3u) ci = (unsigned)st;
        int pm = 0;
        if (ttf & 0x100u){                 /* D3DTTFF_PROJECTED */
            /* NFSU2 writes this with a COUNT FIELD of 0 (measured: all 28
             * calls in the trace are exactly "D3DTTFF_PROJECTED").  The vertex
             * shader produces a 4-component coordinate (oT1.xyz = dot(v0,c4..c6),
             * oT1.w = r0.x), so count 0 -> divide by W.
             * Without the divide the headlight texture spreads over the surface
             * instead of forming a cone: that is the "headlight streaks" the
             * user saw and the streaky reflections on the ground (stage 3 = reflected_sampler). */
            unsigned cnt = ttf & 7u;
            pm = (cnt == 3u) ? 1 : 2;      /* 3 -> xy/z, others -> xy/w */
        }
        sel[st] = (float)(ci + 16u*(unsigned)pm);
    }
    metal_set_texproj(sel);
}

/* vertices of a DrawPrimitiveUP call with n primitives: D3DPT_POINTLIST 1,
 * LINELIST 2, LINESTRIP 3, TRIANGLELIST 4, TRIANGLESTRIP 5, TRIANGLEFAN 6 */
static uint32_t prim_verts(uint32_t pt, uint32_t n){
    switch (pt){
    case 1: return n;
    case 2: return n * 2u;
    case 3: return n + 1u;
    case 4: return n * 3u;
    default: return n + 2u;
    }
}

/* The renderers draw triangles only: each line segment becomes a quad across
 * its minor axis (the diamond rule covers one pixel per column of an x-major
 * line), from the transformed vertices.  D3D9 lines are one pixel wide, a
 * hairline at today's sizes: these are one HUD pixel (of 640x480) wide, in
 * whole pixels.  The dyno chart draws its curves and rpm marker as
 * one-segment line strips (0x50dcd0): taken for a triangle strip, each got
 * a third vertex from the game's stack, near the middle of the screen. */
static void draw_lines(const TVert *tv, uint32_t nv, uint32_t pt){
    void metal_tex_size(unsigned, unsigned *, unsigned *);
    void metal_set_cull(unsigned);
    unsigned w = g_bb_w, h = g_bb_h;
    if (g_cur_rt) metal_tex_size(g_cur_rt, &w, &h);
    if (!w || !h) return;
    float px = fminf((float)w / 640.f, (float)h / 480.f);
    px = px < 1.f ? 1.f : roundf(px);
    static TVert q[64 * 6];
    unsigned nq = 0;
    uint32_t nseg = (pt == 2u) ? nv / 2u : nv - 1u;
    metal_set_cull(1u);                      /* lines are never culled */
    for (uint32_t s = 0; s < nseg; s++){
        const TVert *a = &tv[(pt == 2u) ? 2u * s : s], *b = a + 1;
        if (a->w <= 0.f || b->w <= 0.f) continue;
        float dx = (b->x / b->w - a->x / a->w) * (float)w;
        float dy = (b->y / b->w - a->y / a->w) * (float)h;
        if (dx == 0.f && dy == 0.f) continue;
        /* half the width either side: NDC spans 2 / size per pixel */
        float ox = 0.f, oy = 0.f;
        if (fabsf(dx) >= fabsf(dy)) oy = px / (float)h; else ox = px / (float)w;
        TVert *o = &q[nq];
        o[0] = *a; o[0].x += ox * a->w; o[0].y += oy * a->w;
        o[1] = *b; o[1].x += ox * b->w; o[1].y += oy * b->w;
        o[2] = *a; o[2].x -= ox * a->w; o[2].y -= oy * a->w;
        o[3] = o[2]; o[4] = o[1];
        o[5] = *b; o[5].x -= ox * b->w; o[5].y -= oy * b->w;
        nq += 6;
        if (nq == sizeof q / sizeof q[0]){ metal_draw_tv(q, nq, 4u, g_cur_tex); nq = 0; }
    }
    if (nq) metal_draw_tv(q, nq, 4u, g_cur_tex);
    metal_set_cull(g_rs[22] ? g_rs[22] : 3u);
}

/* dip_indexed -> draw_up: this draw's vertices are to be read by index from
 * the copies in the pool (while n > 0).  If draw_up cannot take the GPU path
 * it returns 0 and the caller falls back to the old (index expansion) path. */
static struct { uint32_t n, vbo, ibo, isz; int32_t base; uint64_t gh; } g_ix;
static uint64_t g_dip_ix = 0, g_dip_ixfb[6];
/* ============ card t_0f2b6f29: SCENE VERTEX PIPELINE (SCENEXP) ===========
 * Measured (TER25..TER31): the world's 66 draws reach this path with nel==0 --
 * the effect's vertex program is the 8-byte vs_3_0+END stub, because this
 * runtime has no HLSL compiler -- so nothing transforms them and the only
 * matrix in play is the Flash UI ortho (1/16 px), which collapses every vertex
 * to clip (-0.999995, 0.999989, 0.5, 1): triangles of area zero, rt26/rt27
 * and the back buffer all come out one colour.
 *
 * There is NO matrix to borrow for these draws: in the same runs the device
 * received zero SetTransform (xform V=P=W=0), zero SetVertexShaderConstantF
 * (vsc=0) and the effects received zero SetMatrix (fx mat=0) -- the game's
 * camera object is never instantiated in a client-only run (t_a4ec92b7).  The
 * world's vertices are packed as well: POSITION0 is a D3DCOLOR-typed element
 * that carries 2x16-bit tile coordinates, followed by a FLOAT1 height and a
 * FLOAT3 POSITION2, i.e. the stream is only unpacked inside the (missing)
 * vertex shader (`vec4(input.Pos.xyz * PosUnpack, 1)` in StaticMesh.fx).
 *
 * What this block does is the minimum that gives the world a vertex pipeline
 * instead of the UI ortho:
 *   - decode the declaration's position element for real (2x u16 x/z + the
 *     FLOAT1 height when POSITION0 is the packed form; FLOAT3/FLOAT4 otherwise),
 *   - fit ONE camera per vertex declaration from the geometry seen so far
 *     (bbox -> lookAt -> ortho), so every chunk of the level lands in the same
 *     space and the same frame, instead of being multiplied by a UI matrix,
 *   - write clip-space vertices, with depth shading standing in for the
 *     material that is never submitted (SetTexture freezes at present 360).
 * It is deliberately applied ONLY to draws into a render target (rt != 0):
 * the back-buffer draws are clip-space UI/composite geometry already.  Nothing
 * else in the pipeline changes, and the geometry is the game's own bytes.
 *
 * Knobs: SCENEXP=0 disables; SCENELOG=1 prints the fitted matrix and the first
 * transformed vertices of each declaration (per-draw evidence). */
#define SCN_MAXDECL 12
static struct { uint32_t decl; float mn[3], mx[3]; int n; } g_scn_bb[SCN_MAXDECL];
/* card t_7aeefe83: per-chunk world offset applied to the terrain's LOCAL
 * vertices by the scene path (CHUNKOFF=1; the table and the identity probe are
 * defined next to dip_indexed, the guest never sends this offset itself). */
static float g_chunk_ox = 0.f, g_chunk_oz = 0.f;
static int g_scn_nbb = 0;
/* card t_97aa2d2d: union of the PREVIOUS present's scene (SCNUNION=2). */
static float g_scn_pmn[3] = { 0, 0, 0 }, g_scn_pmx[3] = { 0, 0, 0 };
static int g_scn_pok = 0;
/* card t_f6fa51c0: the same union with the BACKGROUND object removed.  The level
 * pass draws 32 heightfield draws that ALL share one declaration and then the
 * backdrop container (which gets the eye-inside perspective fit, g_scn_pdraw).
 * With the background in the union the camera has to frame a 1560-unit sphere
 * plus a 2048-unit terrain, and with a per-draw prefix union each chunk gets its
 * own camera (measured: 20.4% of rt26 inked, in diagonal bands).  The level
 * alone is one bbox, hence one camera for every draw of the pass. */
static float g_scn_lmn[3] = { 0, 0, 0 }, g_scn_lmx[3] = { 0, 0, 0 };
static int g_scn_lok = 0;
static uint32_t g_scn_bg_decl = 0;
/* ---- card t_017c1fc6: depth, eye and per-object measurement in the scn pass.
 * Knobs (all default OFF, so the default binary keeps the measured behaviour):
 *   SCNDEPTH=1        emit real per-vertex depth from the camera's clip z
 *                     (o4[2]) instead of the constant -1, and clear the shared
 *                     depth buffer to 1.0 (far) once per present.  Without the
 *                     clear the pass is a submission-order paint: rt26's own
 *                     clear is colour-only (flags=0x1) and the depth
 *                     renderbuffer is SHARED between rt26/rt27.
 *   SCNOFF=<hex>      keep the draw's bbox in the camera (so the camera does not
 *                     move) but do not rasterise it -- measures one object's
 *                     coverage without the SKIPDECL camera side effect.
 *   SCNWHO=<present>  per draw and at the end of the present: does this object's
 *                     bbox contain every other object's bbox, how many other 3D
 *                     draws the present has, and which slot was drawn last.
 *   SCNEYE=1          put the eye at the bbox CENTRE instead of 3r in front of
 *                     it (a camera inside a sky sphere) and open the depth range
 *                     to [-1.1r..1.1r] so the inside of the sphere is visible.
 */
static long g_scn_run = 0;          /* scn draws emitted in the current present */
static int  g_scn_last_slot = -1;   /* slot of the last scn draw of the present */
static int scn_depth_on(void){
    static int v = -1;
    /* card t_f6fa51c0: DEFAULT is now ON.  Measured on the 66-draw frame: with
     * every scene vertex at z = -1 (depth 0) the heightfield writes NOTHING into
     * the level target -- COMPSRC=26 (PC27) shows rt26 96.3% pure black with a
     * 113-colour sky blob while [tri] reports 1.116.589 px of potential
     * coverage for the same 32 draws.  The far clear per (present,target) +
     * real per-vertex depth is what makes them land (PC29).  SCNDEPTH=0 keeps
     * the old constant-depth path for A/B. */
    if (v < 0){ const char *e = ENVC("SCNDEPTH"); v = (e && *e == '0') ? 0 : 1; }
    return v;
}
static int scn_eye_on(void){
    static int v = -1;
    if (v < 0){ const char *e = ENVC("SCNEYE"); v = (e && *e && *e != '0') ? 1 : 0; }
    return v;
}
/* ---- card t_749cec8e: PERSPECTIVE camera for the object that contains the
 * scene.  The shared fit is an ORTHO projection with square pixels (hw=hh*asp),
 * so a sphere seen from inside projects to a CIRCLE of diameter <= frame height
 * and can cover at most pi*360^2/(1280*720) = 44.18% of a 16:9 frame; the black
 * lateral bands are unreachable by ANY ortho fit or eye position (measured in
 * t_017c1fc6).  Perspective is the projection the guest itself uses.
 *   SCNPERSP=1   apply it to the measured "hero": the declaration that (a) was
 *                the last 3D draw of the previous, completed present and (b)
 *                contains every other declaration's bbox of THIS present, and
 *                (c) is not the first 3D draw of this present.  (c) is what
 *                keeps present 402 -- the scoreboard, where the SAME decl is the
 *                FIRST draw and the subject -- byte-identical.
 *   SCNPERSP=2   measurement override: apply it to SCNPERSPDECL (or the hero)
 *                with no order test, to measure the raster coverage of the sky
 *                alone (with SKIPDECL dropping the terrain).
 *   SCNPERSPDECL=<hex>  explicit target for SCNPERSP=2.
 * Default is 1 (ON) since t930 -- the level frame goes from 36.21% ink (63.79%
 * false black in the 16:9 bands) to 100.00% ink with the terrain untouched
 * (measured: 0 of 333.698 terrain px change) and the scoreboard byte-identical.
 * SCNPERSP=0 restores the t926 frame exactly. */
static int scn_persp_on(void){
    static int v = -1;
    if (v < 0){ const char *e = ENVC("SCNPERSP");
                v = (e && *e) ? atoi(e) : 1;
                if (v < 0) v = 0; if (v > 2) v = 2; }
    return v;
}
static uint32_t scn_persp_decl(void){
    static uint32_t v = 0; static int got = 0;
    if (!got){ const char *e = ENVC("SCNPERSPDECL"); got = 1;
               if (e && *e) v = (uint32_t)strtoul(e, 0, 0); }
    return v;
}
/* measured hero of the last COMPLETED present: contains every other bbox and
 * was its last 3D draw.  Present 400 -> decl 0x30001b80 (slot1, last);
 * present 402 -> same decl contains everything but is slot0 (first), so the
 * hero stays what 401 measured: the decl, with the order test doing the work. */
static uint32_t g_scn_hero_decl = 0;
static int g_scn_hero_ok = 0;
/* per-draw state set by the scn draw block, read by the vertex loop */
static int g_scn_pdraw = 0;    /* this draw uses the perspective (sky) camera */
static int g_scn_zdepth = 0;   /* emit real per-vertex depth for this draw */
static uint32_t scn_off_decl(void){
    static uint32_t v = 0xFFFFFFFFu; static int got = 0;
    if (!got){ const char *e = ENVC("SCNOFF"); got = 1;
               if (e && *e) v = (uint32_t)strtoul(e, 0, 0); }
    return v;
}
static long scn_who(void){
    static long v = -2;
    if (v == -2){ const char *e = ENVC("SCNWHO"); v = (e && *e) ? 1 : 0; }
    return v;
}
/* SCNWHO/DRAWLOG take a LIST of presents (envlist_has), not just the first */
static int scn_who_here(long f){
    const char *e = ENVC("SCNWHO");
    return e && *e && envlist_has(e, f);
}
/* how many of the other slots of this present this slot's bbox contains */
static void scn_contains(int s, int *ntot, int *ncont){
    *ntot = 0; *ncont = 0;
    for (int j = 0; j < g_scn_nbb; j++){
        if (j == s || !g_scn_bb[j].n || !g_scn_bb[s].n) continue;
        (*ntot)++;
        int inside = 1;
        for (int k = 0; k < 3; k++)
            if (g_scn_bb[j].mn[k] < g_scn_bb[s].mn[k] ||
                g_scn_bb[j].mx[k] > g_scn_bb[s].mx[k]) inside = 0;
        *ncont += inside;
    }
}
static int scn_on(void){
    static int v = -1;
    if (v < 0){ const char *e = ENVC("SCENEXP"); v = (e && *e == '0') ? 0 : 1; }
    return v;
}
static int scn_log(void){
    static int v = -1;
    if (v < 0){ const char *e = ENVC("SCENELOG"); v = (e && *e && *e != '0') ? 1 : 0; }
    return v;
}
static int scn_slot(uint32_t decl){
    /* card t_848200e0: the table is per FRAME.  It never being reset was a real
     * defect: SCN_MAXDECL is 12, the session walks through the menu's and the
     * level's declarations, and from then on scn_slot() returned -1 for every
     * NEW declaration -- scn_matrix() gave 0, the scene path was skipped, and
     * the draw fell through to the magnitude heuristic that squashes world
     * geometry into the 1/16 px UI grid.  Measured at present 401: the level's
     * 1500-vertex mesh (decl 0x30001b80) and its sibling quad (0x30001bc0) are
     * the first new declarations of the session and neither got a camera.
     * Accumulating inside one present is the intended behaviour ("frame this
     * draw with its own chunk and the level seen so far"), so the reset is keyed
     * on the present number, not on the draw. */
    static uint32_t scn_present = 0xFFFFFFFFu;
    if (g_present_no != scn_present){
        /* card t_97aa2d2d: keep the union of the frame that just ENDED.  The
         * guest submits the backdrop (decl 0x30001b80) AFTER the 64 terrain
         * draws, so with a running union the terrain is framed by the terrain
         * bbox and the backdrop by terrain+backdrop -- two cameras in one
         * frame, and the backdrop lands as a 28%-wide ellipse in the middle
         * (measured, present 400).  SCNUNION=2 gives every draw of a present
         * the camera of the previous present's full scene, which for a steady
         * frame IS this frame's union: one camera, computed before the first
         * draw. */
        float mn[3], mx[3]; int any = 0;
        for (int k = 0; k < 3; k++){ mn[k] = 1e30f; mx[k] = -1e30f; }
        for (int i = 0; i < g_scn_nbb; i++){
            if (!g_scn_bb[i].n) continue;
            any = 1;
            for (int k = 0; k < 3; k++){
                if (g_scn_bb[i].mn[k] < mn[k]) mn[k] = g_scn_bb[i].mn[k];
                if (g_scn_bb[i].mx[k] > mx[k]) mx[k] = g_scn_bb[i].mx[k];
            }
        }
        if (any){
            for (int k = 0; k < 3; k++){ g_scn_pmn[k] = mn[k]; g_scn_pmx[k] = mx[k]; }
            g_scn_pok = 1;
        }
        /* card t_f6fa51c0: the same, without the background declaration. */
        { float lmn[3], lmx[3]; int lany = 0;
          for (int k = 0; k < 3; k++){ lmn[k] = 1e30f; lmx[k] = -1e30f; }
          for (int i = 0; i < g_scn_nbb; i++){
              if (!g_scn_bb[i].n) continue;
              if (g_scn_bg_decl && g_scn_bb[i].decl == g_scn_bg_decl) continue;
              lany = 1;
              for (int k = 0; k < 3; k++){
                  if (g_scn_bb[i].mn[k] < lmn[k]) lmn[k] = g_scn_bb[i].mn[k];
                  if (g_scn_bb[i].mx[k] > lmx[k]) lmx[k] = g_scn_bb[i].mx[k];
              }
          }
          if (lany){
              for (int k = 0; k < 3; k++){ g_scn_lmn[k] = lmn[k]; g_scn_lmx[k] = lmx[k]; }
              g_scn_lok = 1;
              if (scn_log() && envlist_has(ENVC("SCNLOGL"), (long)scn_present))
                  fprintf(stderr, "  [scnlvl] present=%u level union (bg decl 0x%08x excluded)"
                                  " mn=(%.4g %.4g %.4g) mx=(%.4g %.4g %.4g)\n",
                          scn_present, g_scn_bg_decl, (double)lmn[0], (double)lmn[1],
                          (double)lmn[2], (double)lmx[0], (double)lmx[1], (double)lmx[2]);
          }
        }
        /* card t_017c1fc6: the present that just ENDED is complete here, so this
         * is the only place where "contains every other object of the present"
         * is a fact and not a prefix. */
        if (scn_who_here((long)scn_present)){
            fprintf(stderr, "  [scnwho] present=%u END scn_draws=%ld slots=%d last_slot=%d\n",
                    scn_present, g_scn_run, g_scn_nbb, g_scn_last_slot);
            for (int i = 0; i < g_scn_nbb; i++){
                if (!g_scn_bb[i].n) continue;
                int tot = 0, cont = 0;
                scn_contains(i, &tot, &cont);
                fprintf(stderr, "  [scnwho]   slot=%d decl=0x%08x n=%d"
                                " mn=(%.5g %.5g %.5g) mx=(%.5g %.5g %.5g)"
                                " contains=%d/%d last=%d\n",
                        i, g_scn_bb[i].decl, g_scn_bb[i].n,
                        (double)g_scn_bb[i].mn[0], (double)g_scn_bb[i].mn[1],
                        (double)g_scn_bb[i].mn[2], (double)g_scn_bb[i].mx[0],
                        (double)g_scn_bb[i].mx[1], (double)g_scn_bb[i].mx[2],
                        cont, tot, (i == g_scn_last_slot));
            }
        }
        /* card t_749cec8e: the hero of the present that just ENDED.  It is the
         * only place where "contains every other object" AND "is the last 3D
         * draw" are both facts (during the present they are prefixes).  This is
         * the discriminator the previous card measured: 400 -> slot1
         * contains=1/1 last=1; 402 -> the same decl is slot0 (first), so the
         * present has no hero even though its bbox contains everything. */
        {   int hs = g_scn_last_slot;
            if (hs >= 0 && hs < g_scn_nbb && g_scn_bb[hs].n){
                int tot = 0, cont = 0;
                scn_contains(hs, &tot, &cont);
                if (tot > 0 && cont == tot){
                    g_scn_hero_decl = g_scn_bb[hs].decl; g_scn_hero_ok = 1;
                }
            }
        }
        scn_present = g_present_no; g_scn_nbb = 0;
        g_scn_run = 0; g_scn_last_slot = -1;
    }
    for (int i = 0; i < g_scn_nbb; i++) if (g_scn_bb[i].decl == decl) return i;
    if (g_scn_nbb >= SCN_MAXDECL) return -1;
    int s = g_scn_nbb++;
    g_scn_bb[s].decl = decl; g_scn_bb[s].n = 0;
    return s;
}
static void scn_bb_add(uint32_t decl, const float p[3]){
    int s = scn_slot(decl);
    if (s < 0) return;
    if (!g_scn_bb[s].n){
        for (int k = 0; k < 3; k++){ g_scn_bb[s].mn[k] = p[k]; g_scn_bb[s].mx[k] = p[k]; }
        g_scn_bb[s].n = 1; return;
    }
    for (int k = 0; k < 3; k++){
        if (p[k] < g_scn_bb[s].mn[k]) g_scn_bb[s].mn[k] = p[k];
        if (p[k] > g_scn_bb[s].mx[k]) g_scn_bb[s].mx[k] = p[k];
    }
}
/* row-vector 4x4: out = a * b, out_row_j = sum_i v_i * M[i][j] (D3D layout) */
static void scn_mul(const float a[16], const float b[16], float o[16]){
    float t[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++){
            float s = 0.f;
            for (int k = 0; k < 4; k++) s += a[i*4+k] * b[k*4+j];
            t[i*4+j] = s;
        }
    for (int i = 0; i < 16; i++) o[i] = t[i];
}
static void scn_xform(const float m[16], const float v[4], float o[4]){
    for (int j = 0; j < 4; j++)
        o[j] = v[0]*m[j] + v[1]*m[4+j] + v[2]*m[8+j] + v[3]*m[12+j];
}
/* the packed POSITION0 this game uses.  card t_2bdeff39 measured the layout on
 * the level's own VBO (4095 verts, stride 24, dumped at present 400):
 *   byte0 = frac_x, byte1 = int_x (0..128), byte2 = int_z (0..128),
 *   byte3 = frac_z, then FLOAT1 y = height * 256 (int only: 29166..35435).
 * The old decode read the whole dword as 2x u16 (x = lo, z = hi), which
 * inflated x by 256x (32770) while z stayed 128 and y stayed 6269 -- a 256:1
 * sliver, which is exactly the "diagonal band" that covered 19% of the frame.
 * With the bytes read as integers the patch is 128 x 128 with 24.5 of relief.
 * SCNPACK=0 restores the old u16 reading (A/B). */
static void scn_decode(const uint8_t *e, int p_off, int p_type, float o[3]){
    static int pack = -1;
    if (pack < 0){ const char *e9 = ENVC("SCNPACK"); pack = (e9 && *e9 == '0') ? 0 : 1; }
    if (p_type == 4 && p_off >= 0){
        float y = 0.f;
        memcpy(&y, e + p_off + 4, 4);
        if (!(y > -1e30f && y < 1e30f)) y = 0.f;
        if (pack){
            unsigned b0 = e[p_off], b1 = e[p_off+1], b2 = e[p_off+2], b3 = e[p_off+3];
            o[0] = (float)b1 + (float)b0 / 256.f;
            o[2] = (float)b2 + (float)b3 / 256.f;
            o[1] = y * (1.f / 256.f);
        } else {
            unsigned x = (unsigned)e[p_off] | ((unsigned)e[p_off+1] << 8);
            unsigned z = (unsigned)e[p_off+2] | ((unsigned)e[p_off+3] << 8);
            o[0] = (float)x; o[1] = y; o[2] = (float)z;
        }
    } else if (p_type >= 0){
        float v[4] = { 0.f, 0.f, 0.f, 0.f };
        /* card t_848200e0: the callers pass a HOST pointer (g_mem + offset) --
         * that is what the packed branch above needs, it reads raw bytes -- but
         * decl_fetch() reads GUEST addresses (MRF32/MR8).  Handing it the host
         * pointer made every non-packed position decode as (0,0,0): the bbox of
         * the 1500-vertex mesh of present 401 collapsed to the origin, its
         * half-extent came out 0, scn_fit() refused to build a camera and the
         * draw fell through to the magnitude heuristic that squashed 1560 world
         * units into a 45 px blob (measured: n=1 mn=(0 0 0) mx=(0 0 0) scn=0).
         * Convert back to the guest offset. */
        decl_fetch((uint32_t)(size_t)(e - (const uint8_t *)g_mem) + (unsigned)p_off,
                   (unsigned)p_type, v);
        o[0] = v[0]; o[1] = v[1]; o[2] = v[2];
    } else { o[0] = o[1] = o[2] = 0.f; }
}
/* fit one ortho camera to a world bbox */
static int scn_fit(const float mn0[3], const float mx0[3], float M[16]){
    float c[3], r = 0.f;
    for (int k = 0; k < 3; k++){
        c[k] = 0.5f * (mn0[k] + mx0[k]);
        float e = 0.5f * (mx0[k] - mn0[k]);
        if (e > r) r = e;
    }
    if (!(r > 1e-6f)) return 0;
    float dir[3] = { 0.62f, -0.55f, 0.56f };
    float dl = sqrtf(dir[0]*dir[0] + dir[1]*dir[1] + dir[2]*dir[2]);
    if (!(dl > 1e-6f)) return 0;
    for (int k = 0; k < 3; k++) dir[k] /= dl;
    float up[3] = { 0.f, 1.f, 0.f };
    float dist = 3.f * r;
    float eye[3];
    int eyeinside = scn_eye_on();
    for (int k = 0; k < 3; k++) eye[k] = eyeinside ? c[k] : c[k] - dir[k] * dist;
    /* xaxis = normalize(cross(up, zaxis)); zaxis = dir (LH: +z in front) */
    float xa[3] = { up[1]*dir[2] - up[2]*dir[1],
                    up[2]*dir[0] - up[0]*dir[2],
                    up[0]*dir[1] - up[1]*dir[0] };
    float xl = sqrtf(xa[0]*xa[0] + xa[1]*xa[1] + xa[2]*xa[2]);
    if (!(xl > 1e-6f)){ xa[0] = 1.f; xa[1] = 0.f; xa[2] = 0.f; xl = 1.f; }
    for (int k = 0; k < 3; k++) xa[k] /= xl;
    float ya[3] = { dir[1]*xa[2] - dir[2]*xa[1],
                    dir[2]*xa[0] - dir[0]*xa[2],
                    dir[0]*xa[1] - dir[1]*xa[0] };
    float V[16] = {
        xa[0], ya[0], dir[0], 0.f,
        xa[1], ya[1], dir[1], 0.f,
        xa[2], ya[2], dir[2], 0.f,
        -(xa[0]*eye[0] + xa[1]*eye[1] + xa[2]*eye[2]),
        -(ya[0]*eye[0] + ya[1]*eye[1] + ya[2]*eye[2]),
        -(dir[0]*eye[0] + dir[1]*eye[1] + dir[2]*eye[2]), 1.f };
    float asp = (g_bb_h > 0u) ? (float)g_bb_w / (float)g_bb_h : 1.f;
    if (!(asp > 0.f)) asp = 1.f;
    /* card t_2bdeff39: the bbox is axis-aligned in WORLD space, but the camera
     * is oblique, so what has to fit the frame is its PROJECTION onto the view
     * axes -- not r = max half-extent, which over-frames both axes.  Measured on
     * the level frame with the r fit: the whole world used only 33% of the
     * width (ndc x -0.329..0.329) and left 80% of the frame black.  Fit the
     * projected extents (8 corners of the box) instead. */
    float ix1 = 0.f, iy1 = 0.f;
    for (int k8 = 0; k8 < 8; k8++){
        float p8[3], d8[3];
        for (int ax = 0; ax < 3; ax++)
            p8[ax] = (k8 >> ax) & 1 ? mx0[ax] : mn0[ax];
        for (int ax = 0; ax < 3; ax++) d8[ax] = p8[ax] - c[ax];
        float px8 = d8[0]*xa[0] + d8[1]*xa[1] + d8[2]*xa[2];
        float py8 = d8[0]*ya[0] + d8[1]*ya[1] + d8[2]*ya[2];
        if (fabsf(px8) > ix1) ix1 = fabsf(px8);
        if (fabsf(py8) > iy1) iy1 = fabsf(py8);
    }
    float hh, hw;
    static int fitr = -1;   /* SCNFITR=1 keeps the old r-only fit, for A/B */
    if (fitr < 0){ const char *e9 = ENVC("SCNFITR"); fitr = (e9 && *e9 == '1') ? 1 : 0; }
    /* card t_97aa2d2d: the margin the fit leaves around the projected box.
     * SCNMARG=<f> overrides the default (SCNMARG=0 means 1.0, i.e. touch the
     * box).  A/B on the level frame (present 400) of the SAME binary, ink
     * measured over the whole 1280x720 frame with the 2x2 composite tiling
     * gone (see the composite note above -- the old 63.8% "ink" of this frame
     * was that tiling, not coverage):
     *   SCNMARG=1.15 -> 28.48% ink, 163 colours, bbox [334,50..1279,719]
     *   SCNMARG=1.0  -> 37.67% ink, 163 colours, bbox [288, 4..1279,719]
     * The margin is pure loss: it buys nothing the guest asked for and costs
     * 9.19 points of frame.  1.15 was a stopgap from when the fit was believed
     * to be clipping; the A/B says it never was.  The default is now the exact
     * fit plus one hair (1.02) so a vertex exactly on the edge cannot land on
     * a viewport-boundary rounding.  SCNMARG=1.15 restores the old framing. */
    {   static float gm = -1.f;
        if (gm < 0.f){ const char *e9 = ENVC("SCNMARG");
                       gm = (e9 && *e9) ? (float)atof(e9) : 1.02f;
                       if (!(gm > 0.f)) gm = 1.f; }
        if (fitr || !(ix1 > 1e-6f) || !(iy1 > 1e-6f)){
            hh = r * gm; hw = hh * asp;
        } else {
            hh = iy1 * gm; hw = ix1 * gm;
            if (hw > hh * asp) hh = hw / asp; else hw = hh * asp;
        }
    }
    float zn = dist * 0.5f, zf = dist * 2.5f;
    /* card t_017c1fc6: with the eye at the CENTRE the view-space depth of the
     * bbox spans -r..+r, so the old 1.5r..7.5r range would clip everything.
     * Open it symmetrically; the near plane stays negative on purpose so the
     * inside of the sphere (both hemispheres) is measurable. */
    if (eyeinside){ zn = -1.1f * r; zf = 1.1f * r; }
    float P[16] = { 1.f/hw, 0.f, 0.f, 0.f,
                    0.f, 1.f/hh, 0.f, 0.f,
                    0.f, 0.f, 1.f/(zf-zn), 0.f,
                    0.f, 0.f, zn/(zn-zf), 1.f };
    scn_mul(V, P, M);
    return 1;
}
/* card t_749cec8e: the same view, with a PERSPECTIVE projection.
 *
 * The eye is INSIDE the box (the background/sky object surrounds the scene) and
 * the fov is derived from the box itself: at distance `dist` from the centre the
 * half-height that has to be covered is the projected extent iy1, so
 *   tan(vfov/2) = iy1 / dist   (SCNFOV=<deg> overrides, for A/B only)
 * which is the card's fov = 2*atan(r_extent/dist) with r_extent = iy1.
 *
 * Any half-angle >= asin(dist/r) already reaches the object's own limb, and
 * beyond that the frame is filled completely -- that is exactly what an ortho
 * fit can never do (44.18% ceiling in 16:9).  The near plane is small and
 * positive: the whole point of perspective here is the w divide, so vertices
 * behind the eye must be CLIPPED by the GPU instead of folded over it. */
static int scn_fit_persp(const float mn0[3], const float mx0[3], float M[16]){
    float c[3], r = 0.f;
    for (int k = 0; k < 3; k++){
        c[k] = 0.5f * (mn0[k] + mx0[k]);
        float e = 0.5f * (mx0[k] - mn0[k]);
        if (e > r) r = e;
    }
    if (!(r > 1e-6f)) return 0;
    float dir[3] = { 0.62f, -0.55f, 0.56f };
    float dl = sqrtf(dir[0]*dir[0] + dir[1]*dir[1] + dir[2]*dir[2]);
    if (!(dl > 1e-6f)) return 0;
    for (int k = 0; k < 3; k++) dir[k] /= dl;
    float up[3] = { 0.f, 1.f, 0.f };
    /* eye INSIDE: half way from the centre to the box surface along the view
     * axis, so the eye sees the object's own interior in every direction. */
    float dist = 0.5f * r;
    float eye[3];
    for (int k = 0; k < 3; k++) eye[k] = c[k] + dir[k] * dist;
    float xa[3] = { up[1]*dir[2] - up[2]*dir[1],
                    up[2]*dir[0] - up[0]*dir[2],
                    up[0]*dir[1] - up[1]*dir[0] };
    float xl = sqrtf(xa[0]*xa[0] + xa[1]*xa[1] + xa[2]*xa[2]);
    if (!(xl > 1e-6f)){ xa[0] = 1.f; xa[1] = 0.f; xa[2] = 0.f; xl = 1.f; }
    for (int k = 0; k < 3; k++) xa[k] /= xl;
    float ya[3] = { dir[1]*xa[2] - dir[2]*xa[1],
                    dir[2]*xa[0] - dir[0]*xa[2],
                    dir[0]*xa[1] - dir[1]*xa[0] };
    float V[16] = {
        xa[0], ya[0], dir[0], 0.f,
        xa[1], ya[1], dir[1], 0.f,
        xa[2], ya[2], dir[2], 0.f,
        -(xa[0]*eye[0] + xa[1]*eye[1] + xa[2]*eye[2]),
        -(ya[0]*eye[0] + ya[1]*eye[1] + ya[2]*eye[2]),
        -(dir[0]*eye[0] + dir[1]*eye[1] + dir[2]*eye[2]), 1.f };
    float asp = (g_bb_h > 0u) ? (float)g_bb_w / (float)g_bb_h : 1.f;
    if (!(asp > 0.f)) asp = 1.f;
    /* projected half-extents of the box around the EYE (same 8 corners the
     * ortho fit uses, so both cameras frame the same thing the same way) */
    float ix1 = 0.f, iy1 = 0.f;
    for (int k8 = 0; k8 < 8; k8++){
        float p8[3], d8[3];
        for (int ax = 0; ax < 3; ax++)
            p8[ax] = (k8 >> ax) & 1 ? mx0[ax] : mn0[ax];
        for (int ax = 0; ax < 3; ax++) d8[ax] = p8[ax] - eye[ax];
        float px8 = d8[0]*xa[0] + d8[1]*xa[1] + d8[2]*xa[2];
        float py8 = d8[0]*ya[0] + d8[1]*ya[1] + d8[2]*ya[2];
        if (fabsf(px8) > ix1) ix1 = fabsf(px8);
        if (fabsf(py8) > iy1) iy1 = fabsf(py8);
    }
    if (!(iy1 > 1e-6f) || !(ix1 > 1e-6f)) return 0;
    float hh = iy1 / dist, hw = ix1 / dist;      /* tan(half fov) */
    static float ov = -1.f;                      /* SCNFOV=<deg>, A/B only */
    if (ov < 0.f){ const char *e9 = ENVC("SCNFOV");
                   ov = (e9 && *e9) ? (float)atof(e9) : 0.f;
                   if (!(ov > 0.f)) ov = 0.f; }
    if (ov > 0.f){
        float t = tanf(ov * 3.14159265f / 360.f);
        hh = t; hw = t * asp;
    }
    /* one hair of margin, same reason as the ortho fit */
    hh *= 1.02f; hw *= 1.02f;
    float zn = 0.02f * r, zf = 6.f * r;
    float P[16] = { 1.f/hw, 0.f, 0.f, 0.f,
                    0.f, 1.f/hh, 0.f, 0.f,
                    0.f, 0.f, zf/(zf-zn), 1.f,
                    0.f, 0.f, -(zn*zf)/(zf-zn), 0.f };
    scn_mul(V, P, M);
    return 1;
}
/* which bbox the camera frames.  SCNUNION=1 (the default, chosen by A/B on the
 * 401+ frames) frames the union of every object seen this present: the draws of
 * a frame are objects of ONE scene, so they must share ONE camera or their
 * relative scale and position are invented.  Measured at present 402 with the
 * 3D background sphere (r 780..960) and its 46-unit quad: per-declaration
 * cameras inflated both objects to the frame (16.1% ink, two overlapping wedges,
 * 200 colours), one camera per frame keeps the quad a 66 px sliver inside the
 * sphere (10.5% ink, 134 colours, a coherently shaded ball).  The level frame at
 * present 400 is byte-identical either way (63.8% ink, 4096 colours) because its
 * draws are chunks of one surface and the bbox accumulates to the same box.
 * SCNUNION=0 restores the per-declaration fit (A/B). */
/* ---- card t_ae21cbf7: a camera POSED from the map, with the game's own
 * projection parameters.  When neither the RenderView pose nor the world
 * effect's matrices exist, the honest fallback is: the projection the game
 * itself asks for (fov/near/far captured from the RenderView the game code
 * configures, exe 0x9cecc2..0x9cf02e) and a viewpoint on the geometry the
 * map supplies.  No fit-to-frame, no zoom: the pose is a real eye.
 *   CAMLOOK=1           use it for the inert 3D draws
 *   CAMEYE=x,y,z        explicit eye
 *   CAMAT=x,y,z         explicit target point
 *   CAMUP=x,y,z         up axis (default 0,0,1 -- the map's Z-up)
 *   CAMBACK=<mul>       distance multiplier (default 1.0 of the framing dist)
 *   CAMFOV=<deg>        override the fov (default: the RenderView's +0x24)
 */
static uint32_t g_rv_obj;
/* CAMSHADE=1: the pass has no material at all (tex=0, no COLOUR element), so
 * the only thing that can give the map a readable surface is the geometry
 * itself: an elevation ramp over the map's own height range plus a light from
 * above.  Named as a substitute, not as the game's material. */
static int camshade_on(void){
    /* card t_e04b4821: MEDIDO — o passe do mundo nao tem material nenhum
     * (SetTexture nunca liga nada para ele: tex=0 em todos os 66 draws) e o
     * shader do jogo e' stub (ninstr=0, nel=0), entao o fallback do com.c e'
     * quem escolhe a cor.  Com zf=4000/zn=0.25 a razao de profundidade sobre o
     * nivel (z 300..1500) varia 0.0007 -- MENOS de 1 LSB em 8 bits: o terreno,
     * o ceu e a montanha saem TODOS (73,77,85) e o frame fica com 2 cores
     * (medido no E1/R_T_E04B4821: rt26 e rt27 com 2 cores, md5 472e83f0).
     * Por isso a rampa de elevacao (altura do PROPRIO vertice sobre a altura
     * do PROPRIO mapa) passa a ser o default; CAMSHADE=0 volta ao sh de
     * profundidade, CAMSHADE=2 usa a normal empacotada do stream. */
    static int v = -1;
    if (v < 0){ const char *e = ENVC("CAMSHADE"); v = (e && *e) ? ((*e == '0') ? 0 : 1) : 1; }
    return v;
}
static void camshade_rgb(float h, float h0, float h1, float o[3]){
    float t = (h1 > h0) ? (h - h0) / (h1 - h0) : 0.5f;
    if (t < 0.f) t = 0.f; if (t > 1.f) t = 1.f;
    /* deep water -> sand -> grass -> rock -> snow */
    const float st[5] = { 0.00f, 0.22f, 0.30f, 0.72f, 0.90f };
    const float cr[5] = { 0.13f, 0.58f, 0.34f, 0.42f, 0.92f };
    const float cg[5] = { 0.30f, 0.55f, 0.55f, 0.40f, 0.94f };
    const float cb[5] = { 0.55f, 0.42f, 0.30f, 0.36f, 0.96f };
    int i = 0; while (i < 3 && t > st[i+1]) i++;
    float u = (t - st[i]) / (st[i+1] - st[i]);
    o[0] = cr[i] + (cr[i+1]-cr[i]) * u;
    o[1] = cg[i] + (cg[i+1]-cg[i]) * u;
    o[2] = cb[i] + (cb[i+1]-cb[i]) * u;
}
static int camlook_on(void){
    static int v = -1;
    if (v < 0){ const char *e = ENVC("CAMLOOK"); v = (e && *e && *e != '0') ? 1 : 0; }
    return v;
}
static int cam_vec(const char *env, float o[3]){
    const char *e = ENVC(env);
    if (!e || !*e) return 0;
    float a[3]; char *end = 0;
    for (int i = 0; i < 3; i++){
        a[i] = (float)strtod(e, &end);
        if (end == e) return 0;
        e = end;
        while (*e == ',' || *e == ' ') e++;
    }
    o[0] = a[0]; o[1] = a[1]; o[2] = a[2];
    return 1;
}
/* the map's own extent: every vertex the scene pass has ever decoded */
static float g_cam_mn[3] = { 1e30f, 1e30f, 1e30f };
static float g_cam_mx[3] = { -1e30f, -1e30f, -1e30f };
static int   g_cam_any = 0;
static void cam_bb_add(const float p[3]){
    /* CAMBBR=<n>: ignore vertices farther than n from the origin.  The sky
     * sphere (r 780..960) is the only thing outside the map's own extent, and
     * a bbox that contains it puts the eye 2 km away. */
    { static float lim = -1.f;
      if (lim < 0.f){ const char *e = ENVC("CAMBBR"); lim = (e && *e) ? (float)atof(e) : 0.f; }
      if (lim > 0.f){
          for (int k = 0; k < 3; k++) if (p[k] > lim || p[k] < -lim) return;
      } }
    for (int k = 0; k < 3; k++){
        if (p[k] < g_cam_mn[k]) g_cam_mn[k] = p[k];
        if (p[k] > g_cam_mx[k]) g_cam_mx[k] = p[k];
    }
    g_cam_any = 1;
}
static int cam_mat4_inv_ok;
/* 1 = matrix valid in M */
static int camlook_matrix(float M[16]){
    if (!g_cam_any) return 0;
    float mn[3], mx[3];
    { static int sm = -2;
      if (sm == -2){ const char *e = ENVC("CAMBBSMALL"); sm = (e && *e && *e != '0') ? 1 : 0; }
      int picked = 0;
      if (sm){
          /* the map's own patches: the declaration whose bbox is SMALL and has
           * real vertices (the sky sphere's bbox is ~2000 wide and would put the
           * eye 2 km away). */
          float best = 1e30f;
          for (int i = 0; i < g_scn_nbb; i++){
              if (g_scn_bb[i].n < 500) continue;
              float d = 0.f;
              for (int k = 0; k < 3; k++){ float h = g_scn_bb[i].mx[k] - g_scn_bb[i].mn[k]; d += h*h; }
              d = sqrtf(d);
              if (d < best && d > 1.f){ best = d; picked = i + 1; }
          }
          if (picked){
              int i = picked - 1;
              for (int k = 0; k < 3; k++){ mn[k] = g_scn_bb[i].mn[k]; mx[k] = g_scn_bb[i].mx[k]; }
          }
      }
      if (!picked){ for (int k = 0; k < 3; k++){ mn[k] = g_cam_mn[k]; mx[k] = g_cam_mx[k]; } } }
    float c[3], r = 0.f;
    for (int k = 0; k < 3; k++) c[k] = 0.5f * (mn[k] + mx[k]);
    for (int k = 0; k < 3; k++){ float h = 0.5f * (mx[k] - mn[k]); r += h*h; }
    r = sqrtf(r); if (!(r > 0.f)) return 0;
    float eye[3], at[3], up[3] = { 0.f, 0.f, 1.f };
    cam_vec("CAMAT", at) ? (void)0 : (void)0;
    if (!cam_vec("CAMAT", at)){ at[0]=c[0]; at[1]=c[1]; at[2]=c[2]; }
    if (!cam_vec("CAMUP", up)){ up[0]=0.f; up[1]=0.f; up[2]=1.f; }
    float fov = 60.f;
    { const char *e = ENVC("CAMFOV"); if (e && *e) fov = (float)atof(e); }
    float back = 1.f;
    { const char *e = ENVC("CAMBACK"); if (e && *e) back = (float)atof(e); }
    if (!cam_vec("CAMEYE", eye)){
        /* default pose: from -Y and above, looking at the map's centre, at a
         * distance that contains the map's own extent in the chosen fov */
        float half = (fov * 0.5f) * 3.14159265f / 180.f;
        float d = (back > 0.f) ? (r / tanf(half)) * back : -back;
        if (!(d > 1.f)) d = 1.f;
        eye[0] = c[0] + 0.28f * d;
        eye[1] = c[1] - 0.93f * d;
        eye[2] = c[2] + 0.30f * d;
    }
    float f3[3] = { at[0]-eye[0], at[1]-eye[1], at[2]-eye[2] };
    float fl = sqrtf(f3[0]*f3[0]+f3[1]*f3[1]+f3[2]*f3[2]);
    if (!(fl > 1e-6f)) return 0;
    for (int k = 0; k < 3; k++) f3[k] /= fl;
    float rt[3] = { f3[1]*up[2]-f3[2]*up[1], f3[2]*up[0]-f3[0]*up[2], f3[0]*up[1]-f3[1]*up[0] };
    float rl = sqrtf(rt[0]*rt[0]+rt[1]*rt[1]+rt[2]*rt[2]);
    if (!(rl > 1e-6f)){ /* up parallel to forward: pick X */ rt[0]=1.f; rt[1]=0.f; rt[2]=0.f; rl = 1.f; }
    for (int k = 0; k < 3; k++) rt[k] /= rl;
    float u2[3] = { f3[1]*rt[2]-f3[2]*rt[1], f3[2]*rt[0]-f3[0]*rt[2], f3[0]*rt[1]-f3[1]*rt[0] };
    float view[16] = {
        rt[0], rt[1], rt[2], 0.f,
        u2[0], u2[1], u2[2], 0.f,
        f3[0], f3[1], f3[2], 0.f,
        -(eye[0]*rt[0]+eye[1]*rt[1]+eye[2]*rt[2]),
        -(eye[0]*u2[0]+eye[1]*u2[1]+eye[2]*u2[2]),
        -(eye[0]*f3[0]+eye[1]*f3[1]+eye[2]*f3[2]), 1.f
    };
    /* projection: the game's own fov/near/far when the RenderView has them */
    float zn = 0.25f, zf = 2000.f;
    if (g_fx_p_ok){ /* unused: the RV fields are read by cam_use_rv_fov() */ }
    if (g_rv_obj && mem_is_committed(g_rv_obj + 0x2cu)){
        float f2 = MRF32(g_rv_obj + 0x24u), n2 = MRF32(g_rv_obj + 0x28u), z2 = MRF32(g_rv_obj + 0x2cu);
        if (f2 > 0.01f && f2 < 3.1f && !ENVC("CAMFOV")) fov = f2 * 180.f / 3.14159265f;
        if (n2 > 0.f && n2 < 10.f) zn = n2;
        if (z2 > 1.f && z2 < 1e6f) zf = z2;
    }
    if (!(zf > zn)) zf = zn + 1000.f;
    float ff = 1.f / tanf((fov * 0.5f) * 3.14159265f / 180.f);
    float asp = 1280.f / 720.f;
    if (g_rv_obj && mem_is_committed(g_rv_obj + 0x78u)){
        float w2 = MRF32(g_rv_obj + 0x34u), h2 = MRF32(g_rv_obj + 0x38u);
        if (w2 > 10.f && h2 > 10.f) asp = w2 / h2;
    }
    float proj[16] = {
        ff/asp, 0.f, 0.f, 0.f,
        0.f, ff, 0.f, 0.f,
        0.f, 0.f, zf/(zf-zn), 1.f,
        0.f, 0.f, -(zn*zf)/(zf-zn), 0.f
    };
    scn_mul(view, proj, M);
    { static int shown = 0;
      if (shown < 3 || envlist_has(ENVC("CAMDUMP"), (long)g_present_no)){
          shown++;
          fprintf(stderr, "  [camlook] present=%u eye=(%.2f %.2f %.2f) at=(%.2f %.2f %.2f)"
                          " fov=%.2f zn=%.3f zf=%.1f asp=%.3f mapbb mn=(%.1f %.1f %.1f)"
                          " mx=(%.1f %.1f %.1f)\n",
                  g_present_no, (double)eye[0], (double)eye[1], (double)eye[2],
                  (double)at[0], (double)at[1], (double)at[2], (double)fov,
                  (double)zn, (double)zf, (double)asp,
                  (double)mn[0], (double)mn[1], (double)mn[2],
                  (double)mx[0], (double)mx[1], (double)mx[2]);
          fflush(stderr);
      } }
    (void)cam_mat4_inv_ok;
    return 1;
}

/* ============ card t_ae21cbf7: the WORLD effect's own matrices ============
 * Measured at the level present (census, present 700): the world's effect
 * receives exactly 3 SetMatrix per frame, named mProj (ortho diag
 * 1/400,1/300,1/200), and the sited call is RendDX9 0x7004477d -- the same
 * place the renderable walk (0x101262a4: `push [R+0x4c]; call SetMatrix`)
 * delivers the per-object matrix.  These knobs capture them by name so the
 * inert scene pass can be driven by the GAME's matrix instead of a fit.
 *   FXMATALL=<presents>  print every effect SetMatrix/SetVector there
 *   CAMFX=1              use mProj*mView(*mWorld) for the inert 3D draws
 *   CAMFXORD=1           try the other multiplication order (column-vector)
 */
static int camfx_on(void){
    static int v = -1;
    if (v < 0){ const char *e = ENVC("CAMFX"); v = (e && *e && *e != '0') ? 1 : 0; }
    return v;
}
static int fx_sane(const float m[16]){
    /* a projection or a view: at least one non-zero element and no NaN/Inf */
    int nz = 0;
    for (int i = 0; i < 16; i++){
        if (m[i] != m[i]) return 0;
        if (m[i] > 1e12f || m[i] < -1e12f) return 0;
        if (m[i] != 0.f) nz++;
    }
    return nz >= 4;
}
/* 1 = matrix valid in M */
static int fx_matrix(float M[16]){
    static int ord = -2;
    if (ord == -2){ const char *e = ENVC("CAMFXORD"); ord = (e && *e) ? atoi(e) : 0; }
    /* the setters run at the frame boundary; the draws of the same frame can be
     * submitted before them, so the last captured matrices are used and the
     * capture's present is printed with the first use. */
    if (!(g_fx_v_ok && g_fx_p_ok)) return 0;
    float a[16], b[16];
    if (g_fx_w_ok && fx_sane(g_fx_w)){
        if (ord) { scn_mul(g_fx_p, g_fx_v, a); scn_mul(a, g_fx_w, M); }
        else     { scn_mul(g_fx_w, g_fx_v, a); scn_mul(a, g_fx_p, M); }
    } else {
        if (ord) scn_mul(g_fx_p, g_fx_v, M);
        else     scn_mul(g_fx_v, g_fx_p, M);
    }
    (void)b;
    return 1;
}

/* ================= card t_ae21cbf7: the GAME's own camera ==================
 * The world's view/projection are fields of one hfe::dx9rend::RenderView
 * (vtable 0x1035c304).  hfe::geom::Terrain reads them back through vt+0x6c
 * (view) and vt+0x68 (projection) and vt+0x84 (0x100c123b) multiplies the two
 * into +0xfc and returns that pointer.  The level's draws have NO program
 * (inert), so they never go through Terrain -- the pass has been using a
 * camera FITTED to the vertex bbox instead of the game's.  This reads the real
 * object out of guest memory and (CAMREAL=1) hands its product to the pass.
 *   CAMREAL=1           use the RenderView product for every inert 3D draw
 *   CAMDUMP=<presents>  dump the RenderView fields + view/proj/product there
 *   CAMRV=<hex>         pin the RenderView object (skips the heap scan)
 *   CAMPOSE=<n>         force a re-read of the matrices every n presents (1)
 * Default: off; the synthetic fit is untouched.
 */
static int camreal_on(void){
    static int v = -1;
    if (v < 0){ const char *e = ENVC("CAMREAL"); v = (e && *e && *e != '0') ? 1 : 0; }
    return v;
}
/* card t_558d87cd — CAMGAME: UMA camera por present, DERIVADA DO JOGO.
 * O controlador do jogo (0x750da2, chamado por setMode/getTransform) compoe
 * camera+0x11c a partir do PCO colocado (olho/alvo/distancia).  O harness
 * guarda essa view (cw_cam_snapshot) e o passe de cena usa ELA para todos os
 * draws inertes, em vez do fit por bbox (que da 16 chunks x 16 cameras =
 * bandas diagonais).  Nenhuma pose e' inventada: view = a do jogo; a projecao
 * usa fov/CAMFOV e far/CAMZFAR (o far do RenderView de hero nao contem o nivel).
 * CAMCOPY/CAMLOOK seguem OFF. */
extern int cw_cam_snapshot(float *out);
static int camgame_on(void){
    static int v = -1;
    if (v < 0){ const char *e = ENVC("CAMGAME"); v = (e && *e && *e != '0') ? 1 : 0; }
    return v;
}
static int camgame_matrix(float M[16]){
    float V[16];
    if (!cw_cam_snapshot(V)) return 0;
    float fov = 60.f;
    { const char *e = ENVC("CAMFOV"); if (e && *e) fov = (float)atof(e); }
    if (fov < 5.f || fov > 170.f) fov = 60.f;
    float zn = 0.25f, zf = 4000.f;
    { const char *e = ENVC("CAMZFAR"); if (e && *e){ float z = (float)atof(e); if (z > 1.f) zf = z; } }
    float asp = 1280.f / 720.f;
    float ff = 1.f / tanf((fov * 0.5f) * 3.14159265f / 180.f);
    float P[16] = {
        ff/asp, 0.f, 0.f, 0.f,
        0.f, ff, 0.f, 0.f,
        0.f, 0.f, zf/(zf-zn), 1.f,
        0.f, 0.f, -(zn*zf)/(zf-zn), 0.f
    };
    scn_mul(V, P, M);
    return 1;
}
static uint32_t g_rv_obj = 0;          /* the RenderView instance */
static int      g_rv_searched = 0;
static float    g_rvM[16];             /* view*proj as the game built it */
static unsigned long g_rv_stamp = 0;   /* present the matrix was read at */
static int      g_rv_ok = 0;
static unsigned g_rv_dumps = 0;

static void rv_dump_obj(const char *tag, uint32_t rv){
    if (!rv || !mem_is_committed(rv + 0x78u)){
        fprintf(stderr, "  [camreal] %s rv=0x%08x not committed\n", tag, rv); return; }
    fprintf(stderr, "  [camreal] %s rv=0x%08x vt=0x%08x mode[+18]=0x%08x fov[+24]=%.4f"
                    " zn[+28]=%.5f zf[+2c]=%.5f +30=%.4f +34=%.4f +38=%.4f\n",
            tag, rv, MR32(rv), MR32(rv + 0x18u), (double)MRF32(rv + 0x24u),
            (double)MRF32(rv + 0x28u), (double)MRF32(rv + 0x2cu),
            (double)MRF32(rv + 0x30u), (double)MRF32(rv + 0x34u),
            (double)MRF32(rv + 0x38u));
    fprintf(stderr, "  [camreal]        basis +3c=(%.4f %.4f %.4f) +4c=(%.4f %.4f %.4f)"
                    " +5c=(%.4f %.4f %.4f) +6c=(%.4f %.4f %.4f)\n",
            (double)MRF32(rv + 0x3cu), (double)MRF32(rv + 0x40u), (double)MRF32(rv + 0x44u),
            (double)MRF32(rv + 0x4cu), (double)MRF32(rv + 0x50u), (double)MRF32(rv + 0x54u),
            (double)MRF32(rv + 0x5cu), (double)MRF32(rv + 0x60u), (double)MRF32(rv + 0x64u),
            (double)MRF32(rv + 0x6cu), (double)MRF32(rv + 0x70u), (double)MRF32(rv + 0x74u));
    fprintf(stderr, "  [camreal]        flags[+420]=%08x [+424]=%08x\n",
            MR32(rv + 0x420u), MR32(rv + 0x424u));
}
static void rv_dump_mat(const char *tag, uint32_t p){
    if (!p || !mem_is_committed(p + 60u)){
        fprintf(stderr, "  [camreal] %s @0x%08x not committed\n", tag, p); return; }
    for (int r = 0; r < 4; r++)
        fprintf(stderr, "  [camreal] %s[%d] = %10.5f %10.5f %10.5f %10.5f\n", tag, r,
                (double)MRF32(p + 16u*(uint32_t)r + 0u), (double)MRF32(p + 16u*(uint32_t)r + 4u),
                (double)MRF32(p + 16u*(uint32_t)r + 8u), (double)MRF32(p + 16u*(uint32_t)r + 12u));
}
/* does this object look like a RenderView with a usable pose? */
static int rv_sane(uint32_t rv){
    if (!rv || !mem_is_committed(rv + 0x78u)) return 0;
    if (MR32(rv) != 0x1035c304u && MR32(rv) != 0x7035c304u) return 0;
    uint32_t mode = MR32(rv + 0x18u);
    float fov = MRF32(rv + 0x24u), zn = MRF32(rv + 0x28u), zf = MRF32(rv + 0x2cu);
    if (mode > 8u) return 0;
    if (!(fov > 1.f && fov < 179.f)) return 0;
    if (!(zf > 0.f)) return 0;
    (void)zn;
    return 1;
}
/* card t_7caafd16: com a camera do jogo instalada existem VARIOS RenderView no
 * heap e o primeiro "sane" era um de basis IDENTIDADE (fov 60 graus), que jogava
 * o passe inerte numa view sem pose.  A escolha passa a ser por ESCORE: basis
 * nao-identidade (a pose que o jogo acabou de compor) > fov plausivel em
 * radianos > zf > 0. */
static int rv_basis_ident(uint32_t rv){
    float b[9];
    for (int i = 0; i < 9; i++)
        b[i] = MRF32(rv + 0x3cu + 0x10u*(uint32_t)(i / 3) + 4u*(uint32_t)(i % 3));
    return (b[0] == 1.f && b[1] == 0.f && b[2] == 0.f &&
            b[3] == 0.f && b[4] == 1.f && b[5] == 0.f &&
            b[6] == 0.f && b[7] == 0.f && b[8] == 1.f);
}
static int rv_score(uint32_t rv){
    if (!rv || !mem_is_committed(rv + 0x78u)) return -1;
    if (MR32(rv) != 0x1035c304u && MR32(rv) != 0x7035c304u) return -1;
    if (MR32(rv + 0x18u) > 8u) return -1;
    float fov = MRF32(rv + 0x24u), zf = MRF32(rv + 0x2cu);
    if (!(zf > 0.f)) return -1;
    int s = 0;
    if (!rv_basis_ident(rv)) s += 4;
    if (fov > 0.1f && fov < 3.2f) s += 2;          /* radianos (0.82 = 47 graus) */
    else if (fov > 5.f && fov < 179.f) s += 1;     /* graus */
    return s;
}
/* heap scan for the RenderView: bounded, once per run */
static uint32_t rv_find(void){
    uint32_t cand[8]; int nc = 0; long hits = 0;
    for (uint32_t p = 0x10000000u; p < 0x18000000u; p += 0x1000u){
        if (!mem_is_committed(p)) continue;
        for (uint32_t o = 0; o < 0x1000u; o += 4u){
            uint32_t a = p + o;
            if (!mem_is_committed(a)) continue;
            if (MR32(a) != 0x1035c304u && MR32(a) != 0x7035c304u) continue;
            hits++;
            if (nc < 8) cand[nc++] = a;
        }
    }
    fprintf(stderr, "  [camreal] heap scan: %ld object(s) with vt 0x1035c304\n", hits);
    for (int i = 0; i < nc; i++) rv_dump_obj(i ? "cand" : "cand", cand[i]);
    { int best = -1, bs = -1;
      for (int i = 0; i < nc; i++){
          int s = rv_score(cand[i]);
          fprintf(stderr, "  [camreal] cand[%d]=%08x score=%d basis_ident=%d\n",
                  i, cand[i], s, (s < 0) ? -1 : rv_basis_ident(cand[i]));
          if (s > bs){ bs = s; best = i; }
      }
      if (best >= 0 && bs >= 4){
          fprintf(stderr, "  [camreal] pick cand[%d]=%08x (score=%d)\n", best, cand[best], bs);
          return cand[best];
      }
    }
    for (int i = 0; i < nc; i++) if (rv_sane(cand[i])) return cand[i];
    return 0;
}
/* read the game's view/proj/product.  1 = matrix valid in M. */
static int rv_matrix(float M[16]){
    static int sp = -1;
    if (sp < 0){ const char *e = ENVC("CAMPOSE"); sp = (e && *e) ? atoi(e) : 1; if (sp < 1) sp = 1; }
    if (!g_rv_searched){
        g_rv_searched = 1;
        const char *pin = ENVC("CAMRV");
        g_rv_obj = (pin && *pin) ? (uint32_t)strtoul(pin, 0, 0) : rv_find();
            if (g_rv_obj) rv_dump_obj("use", g_rv_obj);
    }
    if (!g_rv_obj) return 0;
    if (MR32(g_rv_obj) != 0x1035c304u && MR32(g_rv_obj) != 0x7035c304u){ g_rv_obj = 0; return 0; }
    if (g_rv_stamp && (unsigned long)g_present_no < g_rv_stamp + (unsigned long)sp){
        memcpy(M, g_rvM, sizeof g_rvM); return g_rv_ok;
    }
    CPU *c = g_com_cpu;
    uint32_t vt = MR32(g_rv_obj), pv = 0, pp = 0, ppr = 0;
    if (!c || !vt) return 0;
    /* card t_69ad9b7b: CAMCOPY=<hex> — a pose do RenderView que o JOGO configura
     * (mode/fov/zn/zf + as 4 linhas de basis) e' copiada para o RenderView que o
     * passe le, ANTES de derivar as matrizes, e as flags de "sujo" sao marcadas.
     * Permite A/B: o passe enxerga a camera configurada pelo exe. */
    { static int ccopy = -2; static long cat = -2;
      if (ccopy == -2){ const char *e = ENVC("CAMCOPY"); ccopy = (e && *e) ? (int)strtoul(e, 0, 0) : 0; }
      if (cat == -2){ const char *e = ENVC("CAMCOPYAT"); cat = (e && *e) ? atol(e) : 0; }
      if (ccopy && (long)g_present_no >= cat && g_rv_obj != (uint32_t)ccopy && mem_is_committed((uint32_t)ccopy + 0x78u) &&
          mem_is_committed(g_rv_obj + 0x78u)){
          for (uint32_t i = 0x18u; i <= 0x74u; i += 4u)
              MR32(g_rv_obj + i) = MR32((uint32_t)ccopy + i);
          MR32(g_rv_obj + 0x420u) = 3u; MR32(g_rv_obj + 0x424u) = 0xfu;
          if (mem_is_committed(g_rv_obj + 0x429u)){ MR8(g_rv_obj + 0x428u) = 1u; MR8(g_rv_obj + 0x429u) = 1u; }
      } }
    { CPU save = *c;
      c->ecx = g_rv_obj; PUSH32(0xDEADBEEFu);
      dispatch_indirect(c, MR32(vt + 0x6cu));
      pv = c->eax; *c = save; }
    { CPU save = *c;
      c->ecx = g_rv_obj; PUSH32(0xDEADBEEFu);
      dispatch_indirect(c, MR32(vt + 0x68u));
      pp = c->eax; *c = save; }
    /* card t_69ad9b7b: a semantica REAL dos getters, lida no corpo liftado:
     *   vt+0x68 (0x100c11df -> 0x1020e9dc) monta a VIEW  em +0x7c a partir das
     *           4 linhas +0x3c/+0x4c/+0x5c/+0x6c (basis + olho);
     *   vt+0x6c (0x100c1431 -> 0x100c12f0) monta a PROJECAO em +0x13c a partir
     *           de mode/fov/zn/zf (+0x18/+0x24..+0x38).
     * O codigo antigo chamava-as trocadas.  CAMV2=1 usa o par certo e
     * multiplica em row-major (M = V*P), que e' o que scn_xform consome. */
    { static int v2 = -1;
      /* card t_7caafd16: MEDIDO — vt+0x68 devolve a VIEW (a partir de
       * basis+olho) e vt+0x6c a PROJECAO; o par estava trocado e o produto
       * saia sem pose.  O par correto (V*P, row-major) passa a ser o DEFAULT;
       * CAMV2=0 reativa o caminho antigo so' para A/B.  Isto NAO injeta matriz
       * de camera: as duas vem do RenderView do JOGO. */
      if (v2 < 0){ const char *e = ENVC("CAMV2"); v2 = (e && *e) ? (*e != '0') : 1; }
      if (v2 && pp && pv && mem_is_committed(pp + 60u) && mem_is_committed(pv + 60u)){
          float V[16], P[16];
          for (int i = 0; i < 16; i++){ V[i] = MRF32(pp + 4u*(uint32_t)i); P[i] = MRF32(pv + 4u*(uint32_t)i); }
          int ok = 1;
          for (int i = 0; i < 16 && ok; i++)
              if (!(V[i] > -1e30f && V[i] < 1e30f) || !(P[i] > -1e30f && P[i] < 1e30f)) ok = 0;
          for (int r = 0; r < 4; r++) for (int k2 = 0; k2 < 4; k2++){
              float s2 = 0.f;
              for (int m2 = 0; m2 < 4; m2++) s2 += V[r*4 + m2] * P[m2*4 + k2];
              g_rvM[r*4 + k2] = s2;
          }
          /* card t_558d87cd — CAMZFAR: o RenderView do JOGO carrega a projecao
           * de uma camera de HERO (zf 14.84 aqui).  Com a pose do jogador a
           * 200~600 unidades o nivel inteiro cai fora do far e nada escreve.
           * CAMZFAR=<f> RECONSTROI so' a projecao (mesmo fov/zn/aspect do
           * RenderView, far que contem o nivel) e refaz produto.  Nenhuma pose
           * de camera e' injetada: view/fov/zn continuam os do jogo. */
          { static float zf_env = -1.f;
            if (zf_env < 0.f){ const char *e = ENVC("CAMZFAR"); zf_env = (e && *e) ? (float)atof(e) : 0.f; }
            if (zf_env > 0.f){
                float rvf = MRF32(g_rv_obj + 0x24u), rzn = MRF32(g_rv_obj + 0x28u);
                float fov = (rvf > 0.1f && rvf < 3.2f) ? rvf : 1.0472f;
                float zn  = (rzn > 0.f && rzn < 10.f) ? rzn : 0.1f;
                float asp = 16.f / 9.f;
                { float w2 = MRF32(g_rv_obj + 0x34u), h2 = MRF32(g_rv_obj + 0x38u);
                  if (w2 > 10.f && h2 > 10.f) asp = w2 / h2; }
                float ff = 1.f / tanf(fov * 0.5f);
                P[0] = ff/asp; P[1] = 0.f; P[2] = 0.f;  P[3] = 0.f;
                P[4] = 0.f;    P[5] = ff;  P[6] = 0.f;  P[7] = 0.f;
                P[8] = 0.f;    P[9] = 0.f; P[10] = zf_env/(zf_env-zn); P[11] = 1.f;
                P[12] = 0.f;   P[13] = 0.f; P[14] = -(zn*zf_env)/(zf_env-zn); P[15] = 0.f;
                for (int r = 0; r < 4; r++) for (int k2 = 0; k2 < 4; k2++){
                    float s2 = 0.f;
                    for (int m2 = 0; m2 < 4; m2++) s2 += V[r*4 + m2] * P[m2*4 + k2];
                    g_rvM[r*4 + k2] = s2;
                }
                /* card t_c987ca72: o ok acima e' medido ANTES desta reconstrucao
                 * e cai para 0 quando o fov do RenderView do mundo e' 0 (a proj
                 * do jogo vira inf).  Com a proj reconstruida (fov>0, zn/zf
                 * validos) quem decide e' so' a VIEW — recomputa ok. */
                { int ok2 = 1;
                  for (int i = 0; i < 16; i++)
                      if (!(V[i] > -1e30f && V[i] < 1e30f)) ok2 = 0;
                  if (ok2 != ok){
                      fprintf(stderr, "  [camreal] ok %d -> %d (proj reconstruida pelo CAMZFAR; rv fov era %.4f)\n",
                              ok, ok2, (double)MRF32(g_rv_obj + 0x24u));
                      ok = ok2; } }
                if (g_rv_dumps < 6 || envlist_has(ENVC("CAMDUMP"), (long)g_present_no))
                    fprintf(stderr, "  [camreal] CAMZFAR=%.1f fov=%.4f zn=%.4f (rv zf era %.4f)\n",
                            (double)zf_env, (double)fov, (double)zn, (double)MRF32(g_rv_obj + 0x2cu));
            } }
          g_rv_ok = ok;
          g_rv_stamp = (unsigned long)g_present_no;
          if (g_rv_dumps < 6 || envlist_has(ENVC("CAMDUMP"), (long)g_present_no)){
              g_rv_dumps++;
              fprintf(stderr, "  [camreal] present=%u CAMV2 rv=0x%08x view@0x%08x proj@0x%08x ok=%d\n",
                      g_present_no, g_rv_obj, pp, pv, ok);
              rv_dump_obj("at", g_rv_obj);
              for (int r = 0; r < 4; r++)
                  fprintf(stderr, "  [camreal] view[%d] = %+10.5f %+10.5f %+10.5f %+10.5f\n", r,
                          (double)V[r*4], (double)V[r*4+1], (double)V[r*4+2], (double)V[r*4+3]);
              rv_dump_mat("proj", pv);
              for (int r = 0; r < 4; r++)
                  fprintf(stderr, "  [camreal] M[%d]   = %+10.5f %+10.5f %+10.5f %+10.5f\n", r,
                          (double)g_rvM[r*4], (double)g_rvM[r*4+1], (double)g_rvM[r*4+2], (double)g_rvM[r*4+3]);
              fflush(stderr);
          }
          if (g_rv_ok) memcpy(M, g_rvM, sizeof g_rvM);
          return g_rv_ok;
      } }
    { CPU save = *c;
      c->ecx = g_rv_obj; PUSH32(0xDEADBEEFu);
      dispatch_indirect(c, MR32(vt + 0x84u));
      ppr = c->eax; *c = save; }
    g_rv_ok = 0;
    if (ppr && mem_is_committed(ppr + 60u)){
        for (int i = 0; i < 16; i++) g_rvM[i] = MRF32(ppr + 4u*(uint32_t)i);
        g_rv_ok = 1;
    }
    g_rv_stamp = (unsigned long)g_present_no;
    if (g_rv_dumps < 6 || envlist_has(ENVC("CAMDUMP"), (long)g_present_no)){
        g_rv_dumps++;
        fprintf(stderr, "  [camreal] present=%u rv=0x%08x view=0x%08x proj=0x%08x product=0x%08x ok=%d\n",
                g_present_no, g_rv_obj, pv, pp, ppr, g_rv_ok);
        rv_dump_obj("at", g_rv_obj);
        rv_dump_mat("view", pv);
        rv_dump_mat("proj", pp);
        rv_dump_mat("M   ", ppr);
        fflush(stderr);
    }
    if (g_rv_ok) memcpy(M, g_rvM, sizeof g_rvM);
    return g_rv_ok;
}

static int scn_matrix(uint32_t decl, float M[16]){
    int s = scn_slot(decl);
    if (s < 0 || !g_scn_bb[s].n) return 0;
    static int ubase = -2;
    if (ubase == -2){ const char *e = ENVC("SCNUNION");
                    ubase = (e && *e) ? atoi(e) : 1;
                    if (ubase < 0 || ubase > 3) ubase = (ubase < 0) ? 0 : 1; }
    /* card t_f6fa51c0: decided per call -- the background declaration is only
     * known after the first level present (the first call happens before it). */
    int uni = ubase;
    if (uni == 1 && g_scn_bg_decl) uni = 3;
    if (uni == 3){
        if (!g_scn_lok) return scn_fit(g_scn_bb[s].mn, g_scn_bb[s].mx, M);
        { static uint32_t lp3 = 0xFFFFFFFFu;
          if (lp3 != g_present_no){ lp3 = g_present_no;
              if (scn_log())
                  fprintf(stderr, "  [scnlvl] present=%u camera = level union (background"
                                  " excluded) mn=(%.4g %.4g %.4g) mx=(%.4g %.4g %.4g)\n",
                          g_present_no, (double)g_scn_lmn[0], (double)g_scn_lmn[1],
                          (double)g_scn_lmn[2], (double)g_scn_lmx[0], (double)g_scn_lmx[1],
                          (double)g_scn_lmx[2]); } }
        return scn_fit(g_scn_lmn, g_scn_lmx, M);
    }
    if (uni == 2){
        /* one camera for the whole present: the union of the previous present's
         * scene, i.e. the same frame's full bbox for a steady frame. */
        if (!g_scn_pok) return scn_fit(g_scn_bb[s].mn, g_scn_bb[s].mx, M);
        { static uint32_t lp = 0xFFFFFFFFu;
          if (lp != g_present_no){ lp = g_present_no;
              if (scn_log())
                  fprintf(stderr, "  [scnprev] present=%u camera = previous present union"
                                  " mn=(%.4g %.4g %.4g) mx=(%.4g %.4g %.4g)\n",
                          g_present_no, (double)g_scn_pmn[0], (double)g_scn_pmn[1],
                          (double)g_scn_pmn[2], (double)g_scn_pmx[0], (double)g_scn_pmx[1],
                          (double)g_scn_pmx[2]); } }
        return scn_fit(g_scn_pmn, g_scn_pmx, M);
    }
    if (!uni) return scn_fit(g_scn_bb[s].mn, g_scn_bb[s].mx, M);
    { float mn[3], mx[3]; int any = 0;
      for (int k = 0; k < 3; k++){ mn[k] = 1e30f; mx[k] = -1e30f; }
      for (int i = 0; i < g_scn_nbb; i++){
          if (!g_scn_bb[i].n) continue;
          any = 1;
          for (int k = 0; k < 3; k++){
              if (g_scn_bb[i].mn[k] < mn[k]) mn[k] = g_scn_bb[i].mn[k];
              if (g_scn_bb[i].mx[k] > mx[k]) mx[k] = g_scn_bb[i].mx[k];
          }
      }
      if (!any) return 0;
      return scn_fit(mn, mx, M);
    }
}
/* ---- card t_848200e0: the SPACE of a draw, read from its DECLARATION ------
 * D3D9's usage codes describe WHAT the data is, not where it happens to sit
 * this frame, so they survive a change of screen.  Measured on the two geometry
 * draws of present 401 (the frame this card is about):
 *   Flash UI 1/16 px grid -> POSITION + (COLOR), one stream, no NORMAL, nothing
 *                            beyond TEXCOORD0
 *   3D geometry           -> POSITION(FLOAT3) + NORMAL + TEXCOORD0, plus a
 *                            SECOND STREAM carrying TEXCOORD1; raw world range
 *                            x -780..774, y -960..795
 * The old rule -- "max |x|,|y| > 1.5 means the 1/16 px grid" -- cannot tell
 * those apart: it took the 3D mesh as UI and squashed 1560 world units into a
 * 45 px blob, and it would also catch any 2D draw larger than 24 px.
 * A declaration that carries NORMAL/TANGENT/BINORMAL, a texture coordinate set
 * beyond index 0, or any element in stream != 0 is geometry a matrix has to
 * place, so it must never be routed through the 2D grid mapping.
 * DECL3D=0 disables (A/B).  POSITIONT (usage 9) is already screen space and is
 * deliberately NOT folded in here (no draw in this build uses it). */
static int decl_is3d(uint32_t decl){
    static int on = -1;
    if (on < 0){ const char *e = ENVC("DECL3D"); on = (e && *e == '0') ? 0 : 1; }
    if (!on || !decl) return 0;
    uint32_t ep = mem_is_committed(decl + 8) ? MR32(decl + 4) : 0;
    if (!ep) return 0;
    for (int k = 0; k < 32; k++){
        uint32_t e = ep + 8u*(uint32_t)k;
        if (!mem_is_committed(e + 7)) break;
        unsigned st = MR16(e), ty = MR8(e + 4), us = MR8(e + 6), ui = MR8(e + 7);
        if (st == 0xFFu && ty == 17u) break;
        if (st != 0) return 1;                             /* a second stream */
        if (us == 3u || us == 6u || us == 7u) return 1;    /* NORMAL/TANGENT/BINORMAL */
        if (us == 5u && ui > 0u) return 1;                 /* TEXCOORD1.. */
    }
    return 0;
}
/* does this declaration look like scene geometry (not a UI quad)? */
static int scn_decl_ok(uint32_t decl, int p_type){
    if (!decl || p_type == 3) return 0;              /* FLOAT4 = clip space */
    uint32_t ep = mem_is_committed(decl + 8) ? MR32(decl + 4) : 0;
    if (!ep) return 0;
    int n = 0;
    for (int k = 0; k < 32; k++){
        uint32_t e = ep + 8u*(uint32_t)k;
        if (!mem_is_committed(e + 7)) break;
        unsigned st = MR16(e), ty = MR8(e + 4);
        if (st == 0xFFu && ty == 17u) break;
        n++;
    }
    return n >= 3;
}

/* card t_2bdeff39: which decode of the packed POSITION0 makes the mesh a
 * surface instead of a sliver?  For each candidate layout, fit the SAME ortho
 * camera the scn path uses (bbox of the chunk) and measure the NDC area of
 * every triangle.  The correct layout has real area; a wrong one collapses the
 * mesh to slivers (that is the "19% of the pixels" symptom). */
static void tridbg_decode_test(uint32_t vp, uint32_t stride, uint32_t nv)
{
    static const char *nm[5] = { "A u16pair x=e01 z=e23 +y@4",
                                 "B u8int+frac x=e1+e0/255 z=e2+e3/255 +y@4",
                                 "C u16pair/16 +y@4",
                                 "D u16pair/256 +y@4",
                                 "E u8 only x=e1 z=e2 +y@4" };
    double pxscale = (double)g_bb_w * (double)g_bb_h * 0.25;
    for (int c = 0; c < 5; c++){
        double mn[3] = { 1e30, 1e30, 1e30 }, mx[3] = { -1e30, -1e30, -1e30 };
        unsigned n = 0;
        for (uint32_t i = 0; i < nv; i++){
            const uint8_t *e = g_mem + vp + i*stride;
            if (!mem_is_committed(vp + i*stride + 4u)) break;
            float x, z, y = 0.f;
            unsigned lo = (unsigned)e[0] | ((unsigned)e[1] << 8);
            unsigned hi = (unsigned)e[2] | ((unsigned)e[3] << 8);
            memcpy(&y, e + 4, 4);
            if (!(y > -1e30f && y < 1e30f)) y = 0.f;
            switch (c){
            case 0: x = (float)lo; z = (float)hi; break;
            case 1: x = (float)e[1] + (float)e[0] / 255.f;
                    z = (float)e[2] + (float)e[3] / 255.f; break;
            case 2: x = (float)lo / 16.f; z = (float)hi / 16.f; break;
            case 3: x = (float)lo / 256.f; z = (float)hi / 256.f; break;
            default: x = (float)e[1]; z = (float)e[2]; break;
            }
            float p[3] = { x, y, z };
            for (int k = 0; k < 3; k++){
                if (p[k] < mn[k]) mn[k] = p[k];
                if (p[k] > mx[k]) mx[k] = p[k];
            }
            n++;
        }
        if (n < 3u) continue;
        double cen[3], r = 0.0;
        for (int k = 0; k < 3; k++){
            cen[k] = 0.5 * ((double)mn[k] + (double)mx[k]);
            double ex = 0.5 * ((double)mx[k] - (double)mn[k]);
            if (ex > r) r = ex;
        }
        if (!(r > 1e-6)) { fprintf(stderr, "  [tri]   decode %s: DEGENERATE bbox\n", nm[c]); continue; }
        /* same fit as scn_matrix: hh = 1.15 r, hw = hh*aspect, view from dir */
        const double dr[3] = { 0.62, -0.55, 0.56 }, up[3] = { 0.0, 1.0, 0.0 };
        double dl = sqrt(dr[0]*dr[0] + dr[1]*dr[1] + dr[2]*dr[2]);
        double d[3] = { dr[0]/dl, dr[1]/dl, dr[2]/dl };
        double xa[3] = { up[1]*d[2]-up[2]*d[1], up[2]*d[0]-up[0]*d[2], up[0]*d[1]-up[1]*d[0] };
        double xl = sqrt(xa[0]*xa[0]+xa[1]*xa[1]+xa[2]*xa[2]);
        if (!(xl > 1e-6)) xl = 1.0;
        for (int k = 0; k < 3; k++) xa[k] /= xl;
        double ya[3] = { d[1]*xa[2]-d[2]*xa[1], d[2]*xa[0]-d[0]*xa[2], d[0]*xa[1]-d[1]*xa[0] };
        double eye[3], dist = 3.0 * r;
        for (int k = 0; k < 3; k++) eye[k] = cen[k] - d[k]*dist;
        double asp = (g_bb_h > 0u) ? (double)g_bb_w / (double)g_bb_h : 1.0;
        double hh = r * 1.15, hw = hh * asp;
        long nt = 0, nzero = 0, nbig = 0;
        double sumpx = 0.0;
        for (uint32_t i = 0; i + 2u < nv; i += 3u){
            double X[3], Y[3];
            for (int q = 0; q < 3; q++){
                const uint8_t *e = g_mem + vp + (i + (uint32_t)q)*stride;
                float x, z, y = 0.f;
                unsigned lo = (unsigned)e[0] | ((unsigned)e[1] << 8);
                unsigned hi = (unsigned)e[2] | ((unsigned)e[3] << 8);
                memcpy(&y, e + 4, 4);
                if (!(y > -1e30f && y < 1e30f)) y = 0.f;
                switch (c){
                case 0: x = (float)lo; z = (float)hi; break;
                case 1: x = (float)e[1] + (float)e[0]/255.f; z = (float)e[2] + (float)e[3]/255.f; break;
                case 2: x = (float)lo/16.f; z = (float)hi/16.f; break;
                case 3: x = (float)lo/256.f; z = (float)hi/256.f; break;
                default: x = (float)e[1]; z = (float)e[2]; break;
                }
                double p[3] = { x, y, z }, vx[3];
                for (int k = 0; k < 3; k++) vx[k] = p[k] - eye[k];
                X[q] = (vx[0]*xa[0] + vx[1]*xa[1] + vx[2]*xa[2]) / hw;
                Y[q] = (vx[0]*ya[0] + vx[1]*ya[1] + vx[2]*ya[2]) / hh;
            }
            double area = 0.5 * fabs((X[1]-X[0])*(Y[2]-Y[0]) - (Y[1]-Y[0])*(X[2]-X[0]));
            double apx = area * pxscale;
            nt++; sumpx += apx;
            if (area <= 0.0) nzero++; else if (apx >= 1.0) nbig++;
        }
        fprintf(stderr, "  [tri]   decode %s: verts=%u bbox=[%.4g %.4g %.4g..%.4g %.4g %.4g]"
                        " tris=%ld zero=%ld gt1px=%ld sum_px=%.0f (%.1f screens)\n",
                nm[c], n, mn[0], mn[1], mn[2], mx[0], mx[1], mx[2],
                nt, nzero, nbig, sumpx, sumpx / ((double)g_bb_w*(double)g_bb_h));
    }
}

/* ---- card t_2bdeff39: census in TRIANGLE space (TRIDBG=<present>) ---------
 * "32768 triangles paint 19% of rt26 in a diagonal band" is consistent with two
 * very different causes: the fit camera frames geometry that really occupies
 * only that band, or the index expansion feeds sliver/degenerate triangles so
 * each one covers a fraction of a pixel.  Counting the NDC (and pixel) area of
 * every triangle separates the two by measurement.  Also dumps the raw dwords
 * and the clip-space position of the first triangles of the first two draws. */
static const char *g_draw_path = "?";   /* card t_6044a132: qual caminho chamou draw_up */
static int g_draw_posv_dbg = -1;
static void tridbg_draw(uint32_t pt, uint32_t nv, const TVert *tv,
                        uint32_t rt, uint32_t stride, uint32_t vp, int scn)
{
    static long want = -2;
    static unsigned long lastp = 0xffffffffUL;
    static long a_nt = 0, a_zero = 0, a_sub = 0, a_big = 0, a_beh = 0;
    static double a_px = 0.0;
    static int nshow = 0;
    if (want == -2){ const char *e = ENVC("TRIDBG"); want = (e && *e) ? atol(e) : -1; }
    if (want < 0) return;
    if (lastp != 0xffffffffUL && lastp != (unsigned long)g_present_no){
        if (a_nt > 0)
            fprintf(stderr, "  [tri] SUMMARY present=%lu tris=%ld zero=%ld sub1px=%ld gt1px=%ld"
                            " behindv=%ld sum_px=%.1f\n",
                    lastp, a_nt, a_zero, a_sub, a_big, a_beh, a_px);
        a_nt = a_zero = a_sub = a_big = a_beh = 0; a_px = 0.0; nshow = 0;
    }
    lastp = (unsigned long)g_present_no;
    if ((unsigned long)want != (unsigned long)g_present_no || nv < 3u) return;
    long nt = (pt == 4u) ? (long)(nv / 3u) : (long)nv - 2;
    if (nt <= 0) return;
    double pxscale = (double)g_bb_w * (double)g_bb_h * 0.25;   /* NDC area -> px */
    long nzero = 0, nsub = 0, nbig = 0, vbeh = 0;
    double sumpx = 0.0;
    double x0 = 1e30, x1 = -1e30, y0 = 1e30, y1 = -1e30;
    for (uint32_t i = 0; i < nv; i++){
        double w = (double)tv[i].w;
        if (!(w > 0.0)) { vbeh++; continue; }
        double X = (double)tv[i].x / w, Y = (double)tv[i].y / w;
        if (X < x0) x0 = X; if (X > x1) x1 = X;
        if (Y < y0) y0 = Y; if (Y > y1) y1 = Y;
    }
    for (long t = 0; t < nt; t++){
        uint32_t i0, i1, i2;
        if (pt == 4u){ i0 = (uint32_t)(3*t); i1 = i0 + 1u; i2 = i0 + 2u; }
        else if (pt == 6u){ i0 = 0u; i1 = (uint32_t)(t + 1); i2 = (uint32_t)(t + 2);
                            if (t & 1){ i1 = (uint32_t)(t + 2); i2 = (uint32_t)(t + 1); } }
        else { i0 = (uint32_t)t; i1 = (uint32_t)(t + 1); i2 = (uint32_t)(t + 2);
               if (t & 1){ i1 = (uint32_t)(t + 2); i2 = (uint32_t)(t + 1); } }
        if (i2 >= nv) break;
        double w0 = (double)tv[i0].w, w1 = (double)tv[i1].w, w2 = (double)tv[i2].w;
        if (!(w0 > 0.0) || !(w1 > 0.0) || !(w2 > 0.0)){ vbeh += 3; continue; }
        double ax = (double)tv[i0].x/w0, ay = (double)tv[i0].y/w0;
        double bx = (double)tv[i1].x/w1, by = (double)tv[i1].y/w1;
        double cx = (double)tv[i2].x/w2, cy = (double)tv[i2].y/w2;
        double area = 0.5 * fabs((bx-ax)*(cy-ay) - (by-ay)*(cx-ax));
        double apx = area * pxscale;
        if (area <= 0.0) nzero++;
        else if (apx < 1.0) nsub++;
        else nbig++;
        sumpx += apx;
        a_nt++; a_px += apx;
        if (area <= 0.0) a_zero++; else if (apx < 1.0) a_sub++; else a_big++;
        if (nshow < 2 && t < 3){
            fprintf(stderr, "  [tri] t%ld obj/clip: (%g %g %g w=%g)->(%.4f %.4f)"
                            " | (%g %g %g w=%g)->(%.4f %.4f) | (%g %g %g w=%g)->(%.4f %.4f)"
                            " area_ndc=%g px=%g\n",
                    t,
                    (double)tv[i0].r, (double)tv[i0].g, (double)tv[i0].b, (double)w0, ax, ay,
                    (double)tv[i1].r, (double)tv[i1].g, (double)tv[i1].b, (double)w1, bx, by,
                    (double)tv[i2].r, (double)tv[i2].g, (double)tv[i2].b, (double)w2, cx, cy,
                    area, apx);
        }
    }
    a_beh += vbeh;
    fprintf(stderr, "  [tri] path=%s posv_n=%d", g_draw_path, g_posv_n);
    fprintf(stderr, " present=%u draw#%ld rt=%u scn=%d pt=%u nv=%u stride=%u"
                    " nt=%ld zero=%ld sub1px=%ld gt1px=%ld behindv=%ld sum_px=%.1f"
                    " ndc=[%.3f..%.3f]x[%.3f..%.3f]\n",
            g_present_no, (long)g_cz_draw, rt, scn, pt, nv, stride,
            nt, nzero, nsub, nbig, vbeh, sumpx,
            x0 > x1 ? 0.0 : x0, x0 > x1 ? 0.0 : x1, y0 > y1 ? 0.0 : y0, y0 > y1 ? 0.0 : y1);
    if (nshow < 2){
        nshow++;
        for (uint32_t i = 0; i < nv && i < 3u; i++){
            uint32_t o = vp + i*stride;
            fprintf(stderr, "  [tri]   raw v%u:", i);
            for (unsigned w9 = 0; w9 < stride/4u && w9 < 8u; w9++)
                if (mem_is_committed(o + 4u*w9 + 3))
                    fprintf(stderr, " %08x(%.6g)", MR32(o + 4u*w9), (double)MRF32(o + 4u*w9));
            fprintf(stderr, "\n");
        }
        if (scn){   /* packed POSITION0 only */
            char fn[64];
            snprintf(fn, sizeof fn, "/tmp/vb_%u_%ld.bin", g_present_no, (long)g_cz_draw);
            FILE *f8 = fopen(fn, "wb");
            if (f8){
                fwrite(g_mem + vp, 1, (size_t)nv * stride, f8); fclose(f8);
                uint32_t ep9 = (g_cur_decl && mem_is_committed(g_cur_decl + 8))
                               ? MR32(g_cur_decl + 4) : 0;
                snprintf(fn, sizeof fn, "/tmp/vbdecl_%u.bin", g_present_no);
                f8 = fopen(fn, "wb");
                if (f8){
                    if (ep9) fwrite(g_mem + ep9, 1, 8u * 32u, f8);
                    fclose(f8);
                }
                fprintf(stderr, "  [tri]   dumped VBO nv=%u stride=%u decl=0x%08x ep=0x%08x\n",
                        nv, stride, g_cur_decl, ep9);
            }
            tridbg_decode_test(vp, stride, nv);
        }
    }
}

/* ---- card t_2bdeff39: what a back-buffer blit really samples --------------
 * BLITDBG=<p0>,<p1>[,<maxdraws>] logs every draw of those presents (target,
 * path, vertices, clip, uv) and, when it is textured from a render target,
 * reads that texture back and prints the RGBA each vertex's UV actually hits.
 * "the second blit paints black" then becomes "uv out of [0,1] / uv degenerate
 * / texture black at that texel", measured instead of guessed. */
static void blitdbg_draw(uint32_t pt, uint32_t nv, const TVert *tv, uint32_t rt,
                         uint32_t stride, uint32_t vp, int scn, int comp, int uiunit,
                         int prog, int nel, uint32_t tex)
{
    static int on = -1; static long p0 = -1, p1 = -1, maxd = 24;
    if (on < 0){ const char *e = ENVC("BLITDBG"); on = 0;
        if (e && *e){ on = 1; p0 = atol(e);
            const char *c1 = strchr(e, ',');
            p1 = c1 ? atol(c1 + 1) : p0;
            if (c1){ const char *c2 = strchr(c1 + 1, ',');
                     if (c2) maxd = atol(c2 + 1); } } }
    if (!on) return;
    if ((long)g_present_no < p0 || (long)g_present_no > p1) return;
    if (maxd-- <= 0) return;
    extern int metal_read_texture(unsigned, void *, unsigned, unsigned);
    extern int metal_tex_info(unsigned, unsigned *, unsigned *, unsigned *, unsigned *, unsigned *);
    unsigned tw = 0, th = 0, used = 0, isrt = 0, glid = 0;
    metal_tex_info(tex, &tw, &th, &used, &isrt, &glid);
    fprintf(stderr, "  [blit] present=%u draw#%ld rt=%u nv=%u pt=%u stride=%u tex=%u"
                    " path=%s%s%s%s prog=%d nel=%d | tex %ux%u used=%d rt=%d gl=%u\n",
            g_present_no, (long)g_cz_draw, rt, nv, pt, stride, tex,
            scn ? "scn+" : "", comp ? "comp+" : "", uiunit ? "uiunit+" : "",
            (!scn && !comp && !uiunit) ? "plain" : "", prog, nel, tw, th, used, isrt, glid);
    unsigned char *px = 0;
    if (isrt && tw && th){
        px = malloc((size_t)tw * th * 4u);
        if (px && !metal_read_texture(tex, px, tw, th)){ free(px); px = 0; }
    }
    for (uint32_t i = 0; i < nv && i < 8u; i++){
        uint32_t o = vp + i*stride;
        fprintf(stderr, "  [blit]   raw v%u:", i);
        for (unsigned w9 = 0; w9 < stride/4u && w9 < 10u; w9++)
            if (mem_is_committed(o + 4u*w9 + 3))
                fprintf(stderr, " %08x(%.6g)", MR32(o + 4u*w9), (double)MRF32(o + 4u*w9));
        fprintf(stderr, "\n");
        double u = (double)tv[i].t[0][0], v = (double)tv[i].t[0][1];
        fprintf(stderr, "  [blit]   v%u clip=(%.4f %.4f %.4f %.4f) rgba=(%.3f %.3f %.3f %.3f)"
                        " uv=(%.5f %.5f)", i, (double)tv[i].x, (double)tv[i].y,
                (double)tv[i].z, (double)tv[i].w, (double)tv[i].r, (double)tv[i].g,
                (double)tv[i].b, (double)tv[i].a, u, v);
        if (px){
            long sx = (long)(u * (double)(tw - 1)), sy = (long)(v * (double)(th - 1));
            long syf = (long)((1.0 - v) * (double)(th - 1));
            #define SAMP(yy) (((yy) < 0 || (yy) >= (long)th || sx < 0 || sx >= (long)tw) ? -1 : \
                (int)((yy)*(long)tw + sx))
            int si = SAMP(sy), sif = SAMP(syf);
            if (si >= 0) fprintf(stderr, " tex[v]=%3u,%3u,%3u,%3u",
                    px[si*4], px[si*4+1], px[si*4+2], px[si*4+3]);
            else         fprintf(stderr, " tex[v]=OUT(u%s v%s)", u < 0 || u > 1 ? "!" : "", v < 0 || v > 1 ? "!" : "");
            if (sif >= 0) fprintf(stderr, " tex[1-v]=%3u,%3u,%3u,%3u",
                    px[sif*4], px[sif*4+1], px[sif*4+2], px[sif*4+3]);
            #undef SAMP
        }
        fprintf(stderr, "\n");
    }
    free(px);
}

/* ---- card t_848200e0: ANAT=<p0>[,<p1>[,<maxdraws>]] ----------------------
 * The card asks for a SPACE discriminator that is not "the coordinate is big":
 * magnitude alone cannot tell the Flash 1/16 px grid from a HUD quad in its own
 * units from a vertex that is simply off-screen.  The properties that CAN carry
 * that meaning are all in the state the draw arrives with, so this prints
 * exactly those, per draw:
 *   - who submitted it (guest return address), target, texture, vs/ps, fvf
 *   - the declaration ELEMENT BY ELEMENT: stream/offset/type/method/usage/
 *     usageIndex.  POSITIONT (usage 9) literally means "already transformed to
 *     screen space"; POSITION (usage 0) with no vertex program means some
 *     matrix has to map it and only the submit site says which space.
 *   - the position range over the whole stream and the raw first dwords
 *   - the transforms the game declared during the frame and the last
 *     SetVertexShaderConstantF uploads (did a WVP reach the device at all?)
 * Measurement only: no state is changed. */
static const char *anat_usg(unsigned u){
    static const char *n[] = { "POSITION","BLENDWEIGHT","BLENDINDICES","NORMAL",
        "PSIZE","TEXCOORD","TANGENT","BINORMAL","TESSFACTOR","POSITIONT",
        "COLOR","FOG","DEPTH","SAMPLE" };
    static char b[24];
    if (u < 14u) return n[u];
    snprintf(b, sizeof b, "usage%u", u); return b;
}
static const char *anat_ty(unsigned t){
    static const char *n[] = { "FLOAT1","FLOAT2","FLOAT3","FLOAT4","D3DCOLOR",
        "UBYTE4","SHORT2","SHORT4","UBYTE4N","SHORT2N","SHORT4N","USHORT2N",
        "USHORT4N","UDEC3","DEC3N","FLOAT16_2","FLOAT16_4","UNUSED" };
    static char b[24];
    if (t < 18u) return n[t];
    snprintf(b, sizeof b, "type%u", t); return b;
}
static void anat_dump(uint32_t pt, uint32_t nv, uint32_t vp, uint32_t stride,
                      int p_off, int p_type, int c_off, int c_type,
                      int t_off, int t_type, int nel, const VSProg *prog,
                      int scn, int comp, int uiunit){
    static long a0 = -3, a1 = -3, aleft = 0;
    if (a0 == -3){
        const char *e = ENVC("ANAT"); a0 = a1 = -2; aleft = 400;
        if (e && *e){ a0 = atol(e); a1 = a0;
            const char *c1 = strchr(e, ','); if (c1){ a1 = atol(c1 + 1);
                const char *c2 = strchr(c1 + 1, ','); if (c2) aleft = atol(c2 + 1); } } }
    if ((long)g_present_no < a0 || (long)g_present_no > a1) return;
    if (aleft-- <= 0) return;
    uint32_t site = g_com_cpu ? g_com_cpu->eip : 0u;
    fprintf(stderr, "  [anat] p=%u #%llu rt=%u tex=%u pt=%u nv=%u stride=%u vs=%u ps=%d"
                    " decl=0x%08x nel=%d prog=%s%s fvf=0x%08x | scn=%d comp=%d ui=%d"
                    " xf=V%llu/P%llu/W%llu vsc=%llu vscm=%llu site=0x%08x\n",
            g_present_no, (unsigned long long)g_cz_draw, g_cur_rt, g_cur_tex, pt, nv,
            stride, g_cur_vs, g_cur_ps_id, g_cur_decl, nel,
            prog ? (vs_ninstr(prog) ? "live" : "stub") : "none",
            (prog && vs_ninstr(prog) == 0u) ? "(inert)" : "",
            g_cur_fvf, scn, comp, uiunit,
            (unsigned long long)g_cz_xf[0], (unsigned long long)g_cz_xf[1],
            (unsigned long long)g_cz_xf[2], (unsigned long long)g_cz_vsc,
            (unsigned long long)g_cz_vscm, site);
    /* the declaration, element by element, straight from guest memory: the
     * parsed list only keeps the ones a live program mapped (nel), and the
     * whole point here is the ones it did NOT map */
    { uint32_t ep = (g_cur_decl && mem_is_committed(g_cur_decl + 8))
                    ? MR32(g_cur_decl + 4) : 0;
      int nn = 0;
      for (int k = 0; ep && k < 24; k++){
          uint32_t e = ep + 8u*(uint32_t)k;
          if (!mem_is_committed(e + 7)) break;
          unsigned s = MR16(e), o = MR16(e + 2), ty = MR8(e + 4),
                   me = MR8(e + 5), us = MR8(e + 6), ui = MR8(e + 7);
          if (s == 0xFFu && ty == 17u) break;
          int rg = prog ? vs_input_reg(prog, (int)us, (int)ui) : -1;
          fprintf(stderr, "  [anat]   decl 0x%08x e%d st=%u off=%-3u type=%-9u method=%u"
                          " usage=%-12s idx=%u -> v%d\n",
                  g_cur_decl, nn, s, o, ty, me, anat_usg(us), ui, rg);
          nn++;
      }
      if (!nn) fprintf(stderr, "  [anat]   decl 0x%08x has NO readable elements"
                               " (offsets guessed: p@%d c@%d t@%d)\n",
                       g_cur_decl, p_off, c_off, t_off); }
    /* position field range over the WHOLE stream + the raw dwords of the first
     * vertices: the layout question and the space question in one shot */
    { float mn[3] = { 1e30f, 1e30f, 1e30f }, mx[3] = { -1e30f, -1e30f, -1e30f };
      int ok = 1; uint32_t bad = 0;
      for (uint32_t i = 0; i < nv; i++){
          uint32_t o = vp + i*stride;
          if (!mem_is_committed(o + stride - 1u)){ bad++; continue; }
          float p[4]; decl_fetch(o + (unsigned)p_off, (unsigned)p_type, p);
          for (int a = 0; a < 3; a++){
              if (!(p[a] > -1e18f && p[a] < 1e18f)){ ok = 0; continue; }
              if (p[a] < mn[a]) mn[a] = p[a];
              if (p[a] > mx[a]) mx[a] = p[a];
          }
      }
      fprintf(stderr, "  [anat]   posrange over %u verts: x[%g..%g] y[%g..%g] z[%g..%g]"
                      " (p_off=%d p_type=%s finite=%d uncommitted=%u)\n",
              nv, (double)mn[0], (double)mx[0], (double)mn[1], (double)mx[1],
              (double)mn[2], (double)mx[2], p_off, anat_ty((unsigned)p_type), ok, bad); }
    for (uint32_t i = 0; i < nv && i < 3u; i++){
        uint32_t o = vp + i*stride;
        fprintf(stderr, "  [anat]   raw v%u:", i);
        for (unsigned w = 0; w < stride/4u && w < 10u; w++)
            if (mem_is_committed(o + 4u*w + 3u))
                fprintf(stderr, " %08x(%.6g)", MR32(o + 4u*w), (double)MRF32(o + 4u*w));
        fprintf(stderr, "\n");
    }
    /* what the device holds for the vertex shader right now */
    fprintf(stderr, "  [anat]   vsk c0=[%.6g %.6g %.6g %.6g] c1=[%.6g %.6g %.6g %.6g]"
                    " c2=[%.6g %.6g %.6g %.6g] c3=[%.6g %.6g %.6g %.6g]\n",
            (double)g_vsk.f[0][0], (double)g_vsk.f[0][1], (double)g_vsk.f[0][2], (double)g_vsk.f[0][3],
            (double)g_vsk.f[1][0], (double)g_vsk.f[1][1], (double)g_vsk.f[1][2], (double)g_vsk.f[1][3],
            (double)g_vsk.f[2][0], (double)g_vsk.f[2][1], (double)g_vsk.f[2][2], (double)g_vsk.f[2][3],
            (double)g_vsk.f[3][0], (double)g_vsk.f[3][1], (double)g_vsk.f[3][2], (double)g_vsk.f[3][3]);
    for (int q = 1; q <= 3 && q <= (int)g_scn; q++){
        unsigned ix = (g_scn - q) & 7;
        fprintf(stderr, "  [anat]   const upload -%d: sr=%u n=%u pd=0x%08x",
                q, g_sc[ix].sr, g_sc[ix].n, g_sc[ix].pd);
        if (g_sc[ix].pd && mem_is_committed(g_sc[ix].pd + 63u))
            fprintf(stderr, " first=[%.6g %.6g %.6g %.6g]",
                    (double)MRF32(g_sc[ix].pd), (double)MRF32(g_sc[ix].pd + 4u),
                    (double)MRF32(g_sc[ix].pd + 8u), (double)MRF32(g_sc[ix].pd + 12u));
        fprintf(stderr, "\n");
    }
}

static int draw_up(uint32_t pt, uint32_t nv, uint32_t vp, uint32_t stride){
    uint64_t _t0 = now_ns();
    /* card t_97aa2d2d: SKIPDECL=<hex>[,<hex>...] drops draws by their vertex
     * declaration so one object's contribution to a frame can be measured by
     * A/B (the level's backdrop sphere is decl 0x30001b80). */
    { static long sk[8]; static int skn = -2;
      if (skn == -2){ const char *e = ENVC("SKIPDECL"); skn = 0;
          if (e){ const char *p9 = e;
              while (*p9 && skn < 8){ char *e9 = 0; sk[skn++] = strtol(p9, &e9, 0);
                                     if (!e9 || e9 == p9) break; p9 = e9; if (*p9 == ',') p9++; } } }
      for (int q9 = 0; q9 < skn; q9++)
          if ((uint32_t)sk[q9] == g_cur_decl){
              static int nsk = 0;
              if (nsk++ < 8)
                  fprintf(stderr, "  [skip] decl=0x%08x skipped (SKIPDECL) present=%u\n",
                          g_cur_decl, g_present_no);
              return 0; } }
    static TVert tv[4096];
    const VSConst *vsk = &g_vsk;
    if (g_fixmat < 0){ const char *e6 = ENVC("FIXMAT");
        g_fixmat = (e6 && *e6 && *e6 != '0') ? 1 : 0; }
    if (g_gpuvs < 0){ const char *e8 = ENVC("GPUVS");
        g_gpuvs = (e8 && *e8 && *e8 != '0') ? 1 : 0; }
    const VSProg *prog = (g_cur_vs && g_cur_vs < MAXVS) ? g_vsprog[g_cur_vs] : 0;
    vsk = fixmat_apply(vsk);
    g_ui_clip = 1.f;
    vsk = aspect_apply(vsk, prog);
#ifdef __wasm__
    { void metal_set_ui_clip(float); metal_set_ui_clip(g_ui_clip); }
#endif

    /* Declaration parsing ONCE per (declaration, shader).
     * Previously every draw rebuilt it from scratch, reading up to 32
     * elements from guest memory and testing each with mem_is_committed
     * (~1300 times per frame).  Safe: declaration objects are copied when
     * created and never change, and com_alloc does not reuse addresses. */
    static struct { uint32_t decl; const VSProg *prog; int nel, p_off, p_type, c_off, c_type,
                    t_off, t_type, t_missing, ok; DElem el[16]; } dcc[64];
    uint32_t d = g_cur_decl;
    unsigned dci = (unsigned)(((uintptr_t)prog >> 4) ^ (d >> 3) ^ (d >> 11)) & 63u;
    int dlog = ENVC("DECLLOG") != NULL;
    /* -------- card t_6044a132: STRMLOG=<decl|*> — os streams do draw -------
     * Imprime, por stream 0..3, o objeto VB (valido?), tamanho, ponteiro,
     * OffsetInBytes, Stride e os primeiros 8 bytes de dados.  Mostra se a
     * declaracao multi-stream (POSITION0 s0 / POSITION1 s1 / NORMAL0 s3) tem
     * os outros streams realmente ligados e o que ha neles. */
    { const char *sl = ENVC("STRMLOG");
      if (sl && *sl && d){
        int want = (*sl == '*') || ((uint32_t)strtoul(sl, 0, 0) == d);
        static uint32_t sl_seen[32]; static int sl_n = 0;
        int newone = 1;
        for (int q = 0; q < sl_n; q++) if (sl_seen[q] == d) newone = 0;
        if (want && newone && sl_n < 32){
            sl_seen[sl_n++] = d;
            fprintf(stderr, "  [strmlog] decl=0x%08x stride0=%u nv=%u pt=%u\n",
                    d, g_ss_stride, nv, pt);
            for (uint32_t k = 0; k < 4u; k++){
                uint32_t vb = g_ss_n_vb[k];
                int val = vb ? com_valid(vb) : 0;
                uint32_t sz = (vb && mem_is_committed(vb + 11u)) ? MR32(vb + 4) : 0;
                uint32_t dp = (vb && mem_is_committed(vb + 11u)) ? MR32(vb + 8) : 0;
                fprintf(stderr, "  [strmlog]   s%u vb=0x%08x valid=%d size=%u data=0x%08x off=%u stride=%u",
                        k, vb, val, sz, dp, g_ss_n_off[k], g_ss_n_stride[k]);
                if (dp && g_ss_n_stride[k] && mem_is_committed(dp + g_ss_n_off[k] + 2u*g_ss_n_stride[k])){
                    fprintf(stderr, "  v0..2:");
                    for (uint32_t v = 0; v < 3u; v++){
                        const uint8_t *b = g_mem + dp + g_ss_n_off[k] + v*g_ss_n_stride[k];
                        fprintf(stderr, " |");
                        for (uint32_t q = 0; q < g_ss_n_stride[k] && q < 16u; q++) fprintf(stderr, "%02x", b[q]);
                    }
                }
                fprintf(stderr, "\n");
            }
        }
      } }

    /* -------- card t_6044a132: what IS the object at g_cur_decl? --------
     * DECLRAW=<decl|*>: dump the object header (iface/ref/size), the raw
     * words at d, the element bytes at MR32(d+4) and the first vertices of
     * the bound stream, both as declared and as the packed-terrain decode
     * would read them.  Env-gated and printed once per declaration. */
    { const char *drw = ENVC("DECLRAW");
      if (drw && *drw && d){
        int want = (*drw == '*') || ((uint32_t)strtoul(drw, 0, 0) == d);
        static uint32_t drw_seen[24]; static int drw_n = 0;
        int newone = 1;
        for (int q = 0; q < drw_n; q++) if (drw_seen[q] == d) newone = 0;
        if (want && newone && drw_n < 24 && mem_is_committed(d+8) && mem_is_committed(d-8)){
            drw_seen[drw_n++] = d;
            uint32_t epx = mem_is_committed(d+4) ? MR32(d+4) : 0;
            fprintf(stderr, "  [declraw] decl=0x%08x valid=%d iface=%u ref=%u flags=0x%x size=%u ep=0x%08x vtw=0x%08x vtvdecl=0x%08x\n",
                    d, com_valid(d), MR32(d-4) & 0xFFFFu, MR32(d-16), MR32(d-12),
                    MR32(d+8), epx, MR32(d), g_vtab[IF_VDECL]);
            fprintf(stderr, "  [declraw]   obj words:");
            for (int k = -4; k < 8; k++) fprintf(stderr, " [%+d]=0x%08x", k*4, MR32(d + 4*k));
            fprintf(stderr, "\n");
            if (epx && mem_is_committed(epx + 79)){
                const uint8_t *b = g_mem + epx;
                for (int k = 0; k < 80; k++){
                    if (k % 16 == 0) fprintf(stderr, "  [declraw]   ep+%02d:", k);
                    fprintf(stderr, " %02x", b[k]);
                    if (k % 16 == 15) fprintf(stderr, "\n");
                }
                for (int k = 0; k < 10; k++){
                    uint32_t e = epx + 8u*(uint32_t)k;
                    if (!mem_is_committed(e+7)) break;
                    fprintf(stderr, "  [declraw]   elem[%d] st=%u of=%-4u ty=%u me=%u us=%u ui=%u  (bytes %02x %02x %02x %02x %02x %02x %02x %02x)\n",
                            k, MR16(e), MR16(e+2), MR8(e+4), MR8(e+5), MR8(e+6), MR8(e+7),
                            MR8(e),MR8(e+1),MR8(e+2),MR8(e+3),MR8(e+4),MR8(e+5),MR8(e+6),MR8(e+7));
                }
            }
            /* field statistics over the whole draw: which bytes really move
             * and with what magnitude (identifies the position fields). */
            if (vp && stride && stride <= 24u && nv > 8u &&
                mem_is_committed(vp + (nv-1u)*stride + stride - 1u)){
                float lo[8], hi[8]; int set[8] = {0};
                for (int k = 0; k < 8; k++){ lo[k] = 1e30f; hi[k] = -1e30f; }
                for (uint32_t v = 0; v < nv; v++){
                    const uint8_t *b = g_mem + vp + v*stride;
                    float f[8];
                    f[0] = (float)(uint16_t)(b[0] | (b[1]<<8));
                    f[1] = (float)(uint16_t)(b[2] | (b[3]<<8));
                    float y4; memcpy(&y4, b+4, 4);
                    f[2] = y4;
                    f[3] = (float)(int16_t)(b[0] | (b[1]<<8));
                    f[4] = (float)(int16_t)(b[2] | (b[3]<<8));
                    f[5] = stride > 10u ? (float)(uint16_t)(b[8] | (b[9]<<8)) : 0.f;
                    f[6] = stride > 11u ? (float)(uint16_t)(b[10] | (b[11]<<8)) : 0.f;
                    f[7] = (float)v;
                    for (int k = 0; k < 8; k++){
                        if (!(f[k] >= -1e30f)) continue;
                        if (!set[k]){ lo[k] = hi[k] = f[k]; set[k] = 1; }
                        else { if (f[k] < lo[k]) lo[k] = f[k]; if (f[k] > hi[k]) hi[k] = f[k]; }
                    }
                }
                fprintf(stderr, "  [declstat] decl=0x%08x nv=%u stride=%u"
                                " u16@0=[%.0f..%.0f] u16@2=[%.0f..%.0f] f32@4=[%.4g..%.4g]"
                                " i16@0=[%.0f..%.0f] i16@2=[%.0f..%.0f]"
                                " u16@8=[%.0f..%.0f] u16@10=[%.0f..%.0f]\n",
                        d, nv, stride, (double)lo[0], (double)hi[0], (double)lo[1], (double)hi[1],
                        (double)lo[2], (double)hi[2], (double)lo[3], (double)hi[3],
                        (double)lo[4], (double)hi[4], (double)lo[5], (double)hi[5],
                        (double)lo[6], (double)hi[6]);
            }
            if (vp && stride && mem_is_committed(vp + 4*stride + stride - 1u)){
                for (uint32_t v = 0; v < 4u && v < nv; v++){
                    const uint8_t *b = g_mem + vp + v*stride;
                    fprintf(stderr, "  [declraw]   v%u:", v);
                    for (uint32_t k = 0; k < stride && k < 24u; k++) fprintf(stderr, " %02x", b[k]);
                    float py; memcpy(&py, b+4, 4);
                    fprintf(stderr, "   -> SHORT2=(%d,%d) FLOAT@4=%.4g packed=(%.4f,%.4f,%.4f)\n",
                            (int)(int16_t)(b[0] | (b[1]<<8)), (int)(int16_t)(b[2] | (b[3]<<8)), (double)py,
                            (double)((float)b[1] + (float)b[0]/256.f),
                            (double)(py*(1.f/256.f)),
                            (double)((float)b[2] + (float)b[3]/256.f));
                }
            }
        }
      } }

    if (dlog || !dcc[dci].ok || dcc[dci].decl != d || dcc[dci].prog != prog){
    DElem el[16]; int nel = 0;
    int p_off = -1, p_type = 2, c_off = -1, c_type = 4, t_off = -1, t_type = 1, t_found = 0;
    uint32_t ep = (d && mem_is_committed(d+8)) ? MR32(d+4) : 0;
    if (ep){
        for (int k = 0; k < 32 && nel < 16; k++){
            uint32_t e = ep + 8u*k;
            if (!mem_is_committed(e+7)) break;
            unsigned st=MR16(e), of=MR16(e+2), ty=MR8(e+4), us=MR8(e+6), ui=MR8(e+7);
            if (st == 0xFFu && ty == 17u) break;
            if (st != 0) continue;                       /* stream 0 only */
            /* DECLLOG=<ps>: print only the declarations drawn with that
             * pixel shader, once, with ALL their elements. */
            { const char *dl = ENVC("DECLLOG");
              if (dl && atoi(dl) == g_cur_ps_id){
                static uint32_t seen[32]; static int sn = 0; int nw = 1;
                for (int q=0;q<sn;q++) if (seen[q]==d) nw = 0;
                if (nw && k == 0 && sn < 32){ seen[sn++] = d;
                    fprintf(stderr,"  [decl] ps=%d decl=0x%08x stride=%u vs=%u\n",
                            g_cur_ps_id, d, stride, g_cur_vs);
                    for (int q2 = 0; q2 < 24; q2++){
                        uint32_t e2 = ep + 8u*q2;
                        if (!mem_is_committed(e2+7)) break;
                        unsigned s2=MR16(e2), o2=MR16(e2+2), t2=MR8(e2+4),
                                 u2=MR8(e2+6), i2=MR8(e2+7);
                        if (s2 == 0xFFu && t2 == 17u) break;
                        int rg2 = prog ? vs_input_reg(prog,(int)u2,(int)i2) : -2;
                        fprintf(stderr,"       stream=%u offset=%2u type=%u usage=%u/%u -> v%d\n",
                                s2,o2,t2,u2,i2,rg2);
                    }
                }
              } }
            if (us == 0 && ui == 0){ p_off = (int)of; p_type = (int)ty; }
            else if (us == 10 && ui == 0){ c_off = (int)of; c_type = (int)ty; }
            else if (us == 5 && ui == 0){ t_off = (int)of; t_type = (int)ty; t_found = 1; }
            if (prog){
                int rg = vs_input_reg(prog, (int)us, (int)ui);
                if (rg >= 0){ el[nel].off=(uint16_t)of; el[nel].type=(uint8_t)ty;
                              el[nel].reg=(int8_t)rg; nel++; }
            }
        }
    }
    /* without a declaration, NFSU2's standard layout: pos@0 color@12 uv@16 */
    if (p_off < 0){ p_off = 0;  p_type = 2; }
    /* SEM elemento de cor (c_off ficou -1 = nenhum USAGE=10 achado): nao ha
     * cor no stream. O fallback do NFSU2 (offset 12) so' vale quando a
     * declaracao realmente tem esse layout; num decl pos+normal (stride 24)
     * o offset 12 e' a NORMAL, e le-la como D3DCOLOR devolve bytes quase
     * zero => preto. Marca c_type=99 ("sem cor") para o draw usar identidade. */
    if (c_off < 0){ c_off = 12; c_type = 99; }
    if (t_off < 0){ t_off = 16; t_type = 1; }
    dcc[dci].decl = d; dcc[dci].prog = prog; dcc[dci].nel = nel;
    dcc[dci].p_off = p_off; dcc[dci].p_type = p_type; dcc[dci].c_off = c_off;
    dcc[dci].c_type = c_type; dcc[dci].t_off = t_off; dcc[dci].t_type = t_type;
    dcc[dci].t_missing = (t_off == 16 && t_type == 1 && !t_found);
    memcpy(dcc[dci].el, el, sizeof el); dcc[dci].ok = 1;
    }
    const DElem *el = dcc[dci].el; int nel = dcc[dci].nel;
    int p_off = dcc[dci].p_off, p_type = dcc[dci].p_type, c_off = dcc[dci].c_off,
        c_type = dcc[dci].c_type, t_off = dcc[dci].t_off, t_type = dcc[dci].t_type;
    int t_missing = dcc[dci].t_missing;

    /* -------- card t_0f2b6f29: raw stream + camera probe (default OFF) -----
     * The world's vertex data is PACKED, so the only way to learn the layout
     * is the bytes themselves.  VBFILE=<path> writes the whole stream of the
     * first scene draw (prog inert, NORMAL0 in the decl) plus the declaration,
     * so the decode can be worked out offline instead of guessed.
     * MATPROBE=<present> resolves the renderer's view/projection exactly as
     * the Terrain render does (RendDX9 0x1020a54e..0x1020a73:
     * [[0x1043d060]] -> vt[0x5c]() -> E, E->vt[0x6c]() and E->vt[0x68]()). */
    int inert = (!prog || vs_ninstr(prog) == 0u);
    { static int vbw = -1; static uint32_t vbseen[8]; static int vbn = 0;
      if (vbw < 0){ vbw = ENVC("VBFILE") ? 0 : -9; }
      int vbnew = 1;
      /* card t_ae21cbf7: key on (decl, first vertex) so two DIFFERENT terrain
       * patches with the same declaration are both dumped (VBN=<n>, max 8). */
      uint32_t vbkey = g_cur_decl ^ (vp * 2654435761u) ^ ((uint32_t)nv * 40503u);
      for (int q = 0; q < vbn; q++) if (vbseen[q] == vbkey) vbnew = 0;
      if (vbw == 0 && vbnew && vbn < 8 && inert && nel == 0 && nv && stride && stride <= 256u &&
          mem_is_committed(vp + (nv-1)*stride + stride - 1u)){
          uint32_t ep3 = (g_cur_decl && mem_is_committed(g_cur_decl + 8)) ? MR32(g_cur_decl + 4) : 0;
          int hasnormal = 0;
          for (int k3 = 0; ep3 && k3 < 24; k3++){
              uint32_t e3 = ep3 + 8u*(uint32_t)k3;
              if (!mem_is_committed(e3 + 7)) break;
              unsigned s3 = MR16(e3), t3 = MR8(e3 + 4), u3 = MR8(e3 + 6);
              if (s3 == 0xFFu && t3 == 17u) break;
              if (u3 == 3u) hasnormal = 1;
          }
          if (hasnormal){
              vbseen[vbn++] = vbkey;
              char vpath[256];
              snprintf(vpath, sizeof vpath, "%s_%08x.bin", ENVC("VBFILE"), g_cur_decl);
              const char *pf = vpath;
              FILE *f = fopen(pf, "wb");
              if (f){
                  uint32_t hdr[4] = { nv, stride, g_cur_decl, 0u };
                  fwrite(hdr, 4, 4, f);
                  for (int k3 = 0; ep3 && k3 < 24; k3++){
                      uint32_t e3 = ep3 + 8u*(uint32_t)k3;
                      if (!mem_is_committed(e3 + 7)) break;
                      unsigned s3 = MR16(e3), o3 = MR16(e3+2), t3 = MR8(e3+4),
                               m3 = MR8(e3+5), u3 = MR8(e3+6), i3 = MR8(e3+7);
                      if (s3 == 0xFFu && t3 == 17u) break;
                      uint32_t row[6] = { s3, o3, t3, m3, u3, i3 };
                      fwrite(row, 4, 6, f);
                      hdr[3]++;
                  }
                  fseek(f, 12, SEEK_SET); fwrite(&hdr[3], 4, 1, f); fseek(f, 0, SEEK_END);
                  fwrite(g_mem + vp, 1, (size_t)nv * stride, f);
                  fclose(f);
                  fprintf(stderr, "  [vbfile] %s nv=%u stride=%u decl=0x%08x nel=%u\n",
                          pf, nv, stride, g_cur_decl, hdr[3]);
              }
          }
      } }
    { static long mp = -3;
      if (mp == -3){ const char *e = ENVC("MATPROBE"); mp = (e && *e) ? atol(e) : -2; }
      if (mp >= 0 && (unsigned long)mp == g_present_no && inert && nel == 0 && nv){
          mp = -2;
          uint32_t gp = 0x1043d060u, o = 0, vt = 0, E = 0, vtE = 0, A = 0, B = 0;
          if (mem_is_committed(gp + 3u)) o = MR32(gp);
          if (o && mem_is_committed(o + 3u)) vt = MR32(o);
          CPU *c = g_com_cpu;
          if (c && vt && mem_is_committed(vt + 0x5cu + 3u)){
              CPU save = *c;
              c->ecx = o; PUSH32(0xDEADBEEFu);
              dispatch_indirect(c, MR32(vt + 0x5cu));
              E = c->eax; *c = save;
          }
          if (c && E && mem_is_committed(E + 3u)) vtE = MR32(E);
          if (c && vtE && mem_is_committed(vtE + 0x6cu + 3u)){
              CPU save = *c;
              c->ecx = E; PUSH32(0xDEADBEEFu);
              dispatch_indirect(c, MR32(vtE + 0x6cu));
              A = c->eax; *c = save;
              save = *c;
              c->ecx = E; PUSH32(0xDEADBEEFu);
              dispatch_indirect(c, MR32(vtE + 0x68u));
              B = c->eax; *c = save;
          }
          fprintf(stderr, "  [matprobe] present=%u glob=0x%08x obj=0x%08x vt=0x%08x E=0x%08x vtE=0x%08x"
                          " view(+6c)=0x%08x proj(+68)=0x%08x\n",
                  g_present_no, gp, o, vt, E, vtE, A, B);
          for (int which = 0; which < 2; which++){
              uint32_t p = which ? B : A;
              const char *nm = which ? "proj(+68)" : "view(+6c)";
              fprintf(stderr, "  [matprobe] %s @0x%08x:", nm, p);
              if (p && mem_is_committed(p + 60u))
                  for (int r4 = 0; r4 < 4; r4++)
                      fprintf(stderr, " [%d] %.6g %.6g %.6g %.6g", r4,
                              (double)MRF32(p+16u*(uint32_t)r4), (double)MRF32(p+16u*(uint32_t)r4+4u),
                              (double)MRF32(p+16u*(uint32_t)r4+8u), (double)MRF32(p+16u*(uint32_t)r4+12u));
              fprintf(stderr, "\n");
          }
          fprintf(stderr, "  [matprobe] draw: vp=0x%08x nv=%u stride=%u decl=0x%08x\n",
                  vp, nv, stride, g_cur_decl);
          { uint32_t g2 = 0x1043d074u, o2 = 0, vt2 = 0;
            if (mem_is_committed(g2 + 3u)) o2 = MR32(g2);
            if (o2 && mem_is_committed(o2 + 3u)) vt2 = MR32(o2);
            fprintf(stderr, "  [matprobe] glob2=0x%08x obj2=0x%08x vt2=0x%08x\n", g2, o2, vt2);
            if (vt2 && mem_is_committed(vt2 + 0x100u)){
                fprintf(stderr, "  [matprobe] vt2 slots:");
                for (int k = 0; k < 64; k++) fprintf(stderr, " %d:%08x", k, MR32(vt2 + 4u*(uint32_t)k));
                fprintf(stderr, "\n"); } }
      } }

    /* VBRANGE=1: for every scene draw, the raw ranges of the packed fields.
     * Decides whether the packed xz are WORLD (each draw a different slice of
     * the 0..255 range) or chunk-LOCAL (all draws 0..N, needing an offset). */
    { static int vr = -1;
      if (vr < 0){ vr = ENVC("VBRANGE") ? 1 : 0; }
      if (vr && inert && g_cur_rt && nv && stride && stride <= 256u &&
          mem_is_committed(vp + (nv-1)*stride + stride - 1u)){
          int rmin=999, rmax=-999, gmin=999, gmax=-999;
          double ymin=1e30, ymax=-1e30; int ok = 1;
          for (uint32_t i = 0; i < nv; i++){
              uint32_t o = vp + i*stride;
              if (!mem_is_committed(o + stride - 1u)){ ok = 0; break; }
              int R = MR8(o + 2u), G = MR8(o + 1u);
              float Y = MRF32(o + 4u);
              if (R < rmin) rmin = R; if (R > rmax) rmax = R;
              if (G < gmin) gmin = G; if (G > gmax) gmax = G;
              if (Y < ymin) ymin = Y; if (Y > ymax) ymax = Y;
          }
          static int vrn = 0;
          if (ok && vrn < 400){ vrn++;
              fprintf(stderr, "  [vbrange] #%d decl=0x%08x nv=%u stride=%u R=%d..%d G=%d..%d"
                              " Y=%.4g..%.4g vp=0x%08x rt=%u\n",
                      vrn, g_cur_decl, nv, stride, rmin, rmax, gmin, gmax,
                      ymin, ymax, vp, g_cur_rt); }
      } }

    /* MEMSCAN=<addr>[,<len>]: at the MATPROBE draw, look inside the renderer's
     * ID3DXEffectStateManager object for a D3D projection/view matrix.  The
     * engine drives the world's meshes through effects that NEVER set a matrix
     * (measured: 0 SetMatrix/SetVector/SetRawValue in the whole run), so the
     * only place a WVP can be is the renderer's own state cache. */
    { static int ms = -1; static uint32_t ma = 0; static uint32_t ml = 0;
      if (ms < 0){
          const char *e = ENVC("MEMSCAN");
          if (e && *e){ ma = (uint32_t)strtoul(e, NULL, 0); ml = 0x2000;
                        const char *cm = strchr(e, ','); if (cm) ml = (uint32_t)strtoul(cm+1, NULL, 0);
                        ms = 1; }
          else ms = 0;
      }
      if (ms && matprobe_here() && inert && nv && !g_ms_done){
          g_ms_done = 1;
          int pp = 0, pv = 0;
          for (uint32_t o = ma; o + 64u <= ma + ml; o += 4u){
              if (!mem_is_committed(o + 63u)) continue;
              float m[16];
              int allz = 1;
              for (int i = 0; i < 16; i++){ m[i] = MRF32(o + 4u*(uint32_t)i);
                  if (m[i] != 0.f) allz = 0; }
              if (allz) continue;
              int fin = 1;
              for (int i = 0; i < 16; i++)
                  if (!(m[i] > -1e7f && m[i] < 1e7f)) fin = 0;
              if (!fin) continue;
              if (pp < 6 && m[11] != 0.f && fabsf(m[11] - 1.f) < 0.01f && m[15] == 0.f &&
                  fabsf(m[0]) > 0.2f && fabsf(m[5]) > 0.2f){
                  pp++;
                  fprintf(stderr, "  [memscan] PROJ? @0x%08x:", o);
                  for (int r = 0; r < 4; r++)
                      fprintf(stderr, " [%d] %.5g %.5g %.5g %.5g", r, (double)m[4*r], (double)m[4*r+1],
                              (double)m[4*r+2], (double)m[4*r+3]);
                  fprintf(stderr, "\n");
              }
              if (pv < 6 && m[3] == 0.f && m[7] == 0.f && m[11] == 0.f &&
                  fabsf(m[15] - 1.f) < 0.01f){
                  float n0 = m[0]*m[0]+m[1]*m[1]+m[2]*m[2];
                  float n1 = m[4]*m[4]+m[5]*m[5]+m[6]*m[6];
                  if (fabsf(n0 - 1.f) < 0.02f && fabsf(n1 - 1.f) < 0.02f){
                      pv++;
                      fprintf(stderr, "  [memscan] VIEW? @0x%08x:", o);
                      for (int r = 0; r < 4; r++)
                          fprintf(stderr, " [%d] %.5g %.5g %.5g %.5g", r, (double)m[4*r], (double)m[4*r+1],
                                  (double)m[4*r+2], (double)m[4*r+3]);
                      fprintf(stderr, "\n");
                  }
              }
          }
          fprintf(stderr, "  [memscan] range 0x%08x..0x%08x proj=%d view=%d\n",
                  ma, ma + ml, pp, pv);
      } }

    /* ---------------- GPU vertex shader (GPUVS) ----------------
     * Measured: ~45% of the run time was in the CPU vs_run interpreter,
     * ceiling ~3.5 M vertices/s.  The game's own bytecode is translated to
     * MSL and run on the GPU; vertices are sent RAW, and the fetch layout is
     * taken from the D3D declaration and baked into the shader.
     * A shader that cannot be translated (flow control etc.) does not run
     * silently wrong: vs_to_msl returns 0 and we fall back to the proven CPU path.
     * Lines take the CPU path: draw_lines widens them from the transformed vertices. */
    int lines = (pt == 2u || pt == 3u);
    /* ---- card t_0f2b6f29: scene vertex pipeline + composite texture ---- */
    int scn = 0, comp = 0, scnoff = 0; float scnM[16];
    uint32_t tex_saved = g_cur_tex;
    /* card t_848200e0: GATE=<present> prints WHY the scene path was not taken,
     * condition by condition.  The 401+ draws failed the gate while every
     * condition looked true from the outside, so the failure has to be named,
     * not argued about. */
    { static long gq = -2;
      if (gq == -2){ const char *e = ENVC("GATE"); gq = (e && *e) ? atol(e) : -1; }
      if (gq >= 0 && (unsigned long)gq == g_present_no)
          fprintf(stderr, "  [anatgate] #%ld pt=%u scn_on=%d printf=%s prog_nel=%d rt=%u lines=%d nv=%u"
                          " stride=%u decl_ok=%d commit=%d decl=0x%08x p_type=%d nel=%d"
                          " nbb=%d\n",
                  (long)g_cz_draw, pt, scn_on(), ENVC("SCENEXP") ? ENVC("SCENEXP") : "(unset)",
                  (prog && nel) ? 1 : 0, g_cur_rt, lines, nv,
                  stride, scn_decl_ok(g_cur_decl, p_type),
                  mem_is_committed(vp + (nv - 1u)*stride + stride - 1u) ? 1 : 0,
                  g_cur_decl, p_type, nel, g_scn_nbb);
    }
    if (scn_on() && !(prog && nel) && g_cur_rt && !lines && nv >= 3u && stride &&
        stride <= 128u && scn_decl_ok(g_cur_decl, p_type) &&
        mem_is_committed(vp + (nv - 1u)*stride + stride - 1u)){
        /* one pass over the draw to extend the bbox BEFORE fitting the camera,
         * so this draw is framed with its own chunk and the level seen so far */
        int posv_here = (g_posv_n == (int)nv && nv <= 4096u);
        float pvmn[3] = { 1e30f, 1e30f, 1e30f }, pvmx[3] = { -1e30f, -1e30f, -1e30f };
        for (uint32_t i6 = 0; i6 < nv; i6++) {
            float p6[3];
            if (posv_here){                       /* card t_6044a132 */
                p6[0] = g_posv[i6*3u+0u]; p6[1] = g_posv[i6*3u+1u]; p6[2] = g_posv[i6*3u+2u];
            } else {
                scn_decode(g_mem + vp + i6*stride, p_off, p_type, p6);
                /* card t_7aeefe83: local chunk -> world (CHUNKOFF) */
                if (g_chunk_ox != 0.f || g_chunk_oz != 0.f){
                    p6[0] += g_chunk_ox; p6[2] += g_chunk_oz;
                }
            }
            if (posv_here)
                for (int k9 = 0; k9 < 3; k9++){
                    if (p6[k9] < pvmn[k9]) pvmn[k9] = p6[k9];
                    if (p6[k9] > pvmx[k9]) pvmx[k9] = p6[k9];
                }
            scn_bb_add(g_cur_decl, p6);
            cam_bb_add(p6);
        }
        { static int mo = -1;
          if (mo < 0) mo = ENVC("MPOS") ? 1 : 0;
          if (mo && posv_here)
              fprintf(stderr, "  [mpos] present=%u draw#%ld decl=0x%08x nv=%u chunk=(%.1f,%.1f)"
                              " world=[%.4g %.4g %.4g]..[%.4g %.4g %.4g] idx=[%.4g..%.4g]x[%.4g..%.4g] S=%d\n",
                      g_present_no, (long)g_cz_draw, g_cur_decl, nv,
                      (double)g_chunk_ox, (double)g_chunk_oz,
                      (double)pvmn[0], (double)pvmn[1], (double)pvmn[2],
                      (double)pvmx[0], (double)pvmx[1], (double)pvmx[2],
                      (double)((pvmn[0]-g_chunk_ox)/strmscale()), (double)((pvmx[0]-g_chunk_ox)/strmscale()),
                      (double)((pvmn[2]-g_chunk_oz)/strmscale()), (double)((pvmx[2]-g_chunk_oz)/strmscale()),
                      strmscale()); }
        scn = scn_matrix(g_cur_decl, scnM);
        /* card t_ae21cbf7: CAMREAL=1 -> the game's own view*proj instead of
         * the synthetic fit.  Depth comes from the real w (g_scn_zdepth), so
         * the "sky to the far plane" hack is not used on this path. */
        int camreal = 0;
        int camwant = camreal_on() ||
                      (ENVC("CAMDUMP") && envlist_has(ENVC("CAMDUMP"), (long)g_present_no));
        if (camlook_on() && camlook_matrix(scnM)){
            scn = 1; camreal = 1;
        }
        if (!camreal && camfx_on() && fx_matrix(scnM)){
            scn = 1; camreal = 1;
            if (g_scn_run == 0){
                int s8 = scn_slot(g_cur_decl);
                float v0[4] = {0,0,0,1}, c0[4];
                if (s8 >= 0 && g_scn_bb[s8].n){
                    scn_decode(g_mem + vp, p_off, p_type, v0);
                    scn_xform(scnM, v0, c0);
                    fprintf(stderr, "  [camfx] present=%u (mats@%lu) decl=0x%08x v0=(%.4g %.4g %.4g)"
                                    " clip=(%.4g %.4g %.4g %.4g) bbox mn=(%.4g %.4g %.4g)"
                                    " mx=(%.4g %.4g %.4g)\n",
                            g_present_no, g_fx_stamp, g_cur_decl, (double)v0[0], (double)v0[1], (double)v0[2],
                            (double)c0[0], (double)c0[1], (double)c0[2], (double)c0[3],
                            (double)g_scn_bb[s8].mn[0], (double)g_scn_bb[s8].mn[1],
                            (double)g_scn_bb[s8].mn[2], (double)g_scn_bb[s8].mx[0],
                            (double)g_scn_bb[s8].mx[1], (double)g_scn_bb[s8].mx[2]);
                }
            }
        }
        if (!camreal && camgame_on() && camgame_matrix(scnM)){
            scn = 1; camreal = 1;
        }
        if (!camreal && camwant && rv_matrix(scnM)){
            if (camreal_on()){ scn = 1; camreal = 1; }
            if (g_scn_run == 0){
                int s8 = scn_slot(g_cur_decl);
                if (s8 >= 0)
                    fprintf(stderr, "  [camreal] present=%u first draw decl=0x%08x bbox"
                                    " mn=(%.4g %.4g %.4g) mx=(%.4g %.4g %.4g)\n",
                            g_present_no, g_cur_decl,
                            (double)g_scn_bb[s8].mn[0], (double)g_scn_bb[s8].mn[1],
                            (double)g_scn_bb[s8].mn[2], (double)g_scn_bb[s8].mx[0],
                            (double)g_scn_bb[s8].mx[1], (double)g_scn_bb[s8].mx[2]);
            }
        }
        /* card t_749cec8e: is THIS draw the object that contains the scene?
         * The order test is the whole discriminator: on the level the container
         * is the LAST 3D draw (a background, drawn after the terrain), on the
         * scoreboard the very same declaration is the FIRST (it is the subject),
         * and there the present must stay exactly as the default binary draws
         * it. */
        g_scn_pdraw = 0; g_scn_zdepth = camreal ? 1 : scn_depth_on();
        {   int pv = scn_persp_on();
            if (pv){
                uint32_t tgt = (pv == 2) ? (scn_persp_decl() ? scn_persp_decl()
                                                            : g_scn_hero_decl)
                                         : g_scn_hero_decl;
                int s9 = scn_slot(g_cur_decl), hero = 0;
                if (tgt && g_cur_decl == tgt && s9 >= 0 && g_scn_bb[s9].n){
                    if (pv == 2) hero = 1;
                    else {
                        int tot = 0, cont = 0;
                        scn_contains(s9, &tot, &cont);
                        hero = (g_scn_run >= 1 && tot >= 1 && cont == tot);
                    }
                }
                /* card t_e04b4821: com CAMREAL a matriz e' a do JOGO e nao se
                 * re-ajusta camera nenhuma -- mas o CONTAINER de fundo continua
                 * tendo que ir para o plano FAR (z = w).  Medido no E7: sem
                 * isso o hemisferio proximo do ceu (d ~ 207) tem z = 0,9975 e
                 * ganha do terreno (d >= 250, z = 0,9985) no teste de
                 * profundidade, cobrindo o mapa (rt27 = 94,4 % ceu, 1347 cores,
                 * o mapa do rt26 nao aparece). */
                if (hero && camreal){
                    g_scn_pdraw = 1; g_scn_bg_far = 1; scn = 1;
                    g_scn_bg_decl = g_cur_decl;
                    if (scn_log())
                        fprintf(stderr, "  [scnpersp] present=%u draw#%ld decl=0x%08x"
                                        " CAMREAL -> backdrop no plano FAR (z=w)\n",
                                g_present_no, (long)g_cz_draw, g_cur_decl);
                }
                if (hero && !camreal && scn_fit_persp(g_scn_bb[s9].mn, g_scn_bb[s9].mx, scnM)){
                    g_scn_pdraw = 1; scn = 1;
                    g_scn_bg_decl = g_cur_decl;   /* card t_f6fa51c0 */
                    if (scn_log()){
                        static int npersp = 0;
                        fprintf(stderr, "  [scnpersp] present=%u draw#%ld decl=0x%08x"
                                        " slot=%d PERSPECTIVE eye-inside fov-derived"
                                        " bbox mn=(%.4g %.4g %.4g) mx=(%.4g %.4g %.4g)\n",
                                g_present_no, (long)g_cz_draw, g_cur_decl, s9,
                                (double)g_scn_bb[s9].mn[0], (double)g_scn_bb[s9].mn[1],
                                (double)g_scn_bb[s9].mn[2], (double)g_scn_bb[s9].mx[0],
                                (double)g_scn_bb[s9].mx[1], (double)g_scn_bb[s9].mx[2]);
                        /* the projection itself: the w column of rows 2/3 is what
                         * an ORTHO matrix can never have (w = 1 for every vertex) */
                        if (npersp++ < 2){
                            fprintf(stderr, "  [scnpersp]   M[0] = %9.6f %9.6f %9.6f %9.6f\n",
                                    (double)scnM[0],(double)scnM[1],(double)scnM[2],(double)scnM[3]);
                            fprintf(stderr, "  [scnpersp]   M[1] = %9.6f %9.6f %9.6f %9.6f\n",
                                    (double)scnM[4],(double)scnM[5],(double)scnM[6],(double)scnM[7]);
                            fprintf(stderr, "  [scnpersp]   M[2] = %9.6f %9.6f %9.6f %9.6f\n",
                                    (double)scnM[8],(double)scnM[9],(double)scnM[10],(double)scnM[11]);
                            fprintf(stderr, "  [scnpersp]   M[3] = %9.6f %9.6f %9.6f %9.6f\n",
                                    (double)scnM[12],(double)scnM[13],(double)scnM[14],(double)scnM[15]);
                        }
                    }
                }
                /* the sky has to sit BEHIND the terrain, which it can only do
                 * through the depth buffer: real per-vertex depth for the rest of
                 * the pass + one far clear per (present,target).  A present whose
                 * FIRST 3D draw is the hero (the scoreboard) never turns this on,
                 * so that frame is untouched. */
                if (pv == 2) g_scn_zdepth = 1;
                else {
                    static int pp = -1; static uint32_t ppno = 0xFFFFFFFFu;
                    if (ppno != g_present_no){
                        ppno = g_present_no;
                        pp = (g_scn_hero_ok && g_cur_decl != g_scn_hero_decl) ? 1 : 0;
                    }
                    if (pp) g_scn_zdepth = 1;
                }
            }
        }
        if (scn){ g_scn_draws++; g_scn_verts += nv; g_last_scn_rt = g_cur_rt;
                  /* card t_f6fa51c0: per present, FIRST target with scene
                   * geometry and the target that took the background object. */
                  { static uint32_t fp = 0xFFFFFFFFu, frt = 0, bp = 0xFFFFFFFFu, brt = 0;
                    if (fp != g_present_no){ fp = g_present_no; frt = g_cur_rt; }
                    if (g_scn_pdraw){ bp = g_present_no; brt = g_cur_rt; }
                    g_scn_first_rt = (fp == g_present_no) ? frt : 0;
                    g_scn_bg_rt    = (bp == g_present_no) ? brt : 0; }
                  g_scn_run++; g_scn_last_slot = scn_slot(g_cur_decl); }
        /* card t_017c1fc6: the shared depth buffer arrives holding whatever an
         * earlier pass left (rt26's clear is colour-only, flags=0x1), so a real
         * per-vertex depth needs one far clear per present before the first scn
         * draw.  Depth only: the colour of the pass is the guest's. */
        if (scn && g_scn_zdepth){
            /* keyed on (present, target): the level pass writes rt26 AND rt27,
             * and with GLRTDEPTH each target has its own depth surface. */
            static uint32_t dclr_p = 0xFFFFFFFFu, dclr_rt = 0xFFFFFFFFu;
            if (dclr_p != g_present_no || dclr_rt != g_cur_rt){
                dclr_p = g_present_no; dclr_rt = g_cur_rt;
                void metal_clear_target_ex(unsigned, unsigned, float);
                metal_clear_target_ex(0u, 2u, 1.f);
            }
        }
        /* card t_017c1fc6: per draw, how this object's bbox relates to the rest
         * of the present (prefix: later draws are not accumulated yet). */
        if (scn && scn_who_here((long)g_present_no)){
            int sl2 = scn_slot(g_cur_decl), tot = 0, cont = 0;
            scn_contains(sl2, &tot, &cont);
            fprintf(stderr, "  [scnwho] present=%u draw#%ld decl=0x%08x slot=%d"
                            " scn=%d others=%d contains=%d last_so_far=%d\n",
                    g_present_no, (long)g_cz_draw, g_cur_decl, sl2, scn,
                    tot, cont, (sl2 == g_scn_last_slot));
        }
        /* card t_017c1fc6: measurement only -- this object keeps its place in
         * the camera (its bbox was just accumulated) but writes no pixels. */
        if (scn && scn_off_decl() == g_cur_decl){
            scnoff = 1;
            static int n0 = 0;
            if (n0++ < 8)
                fprintf(stderr, "  [scnoff] decl=0x%08x kept in camera, out of raster"
                                " (SCNOFF) present=%u\n", g_cur_decl, g_present_no);
        }
        /* card t_2bdeff39: the fitted camera only makes sense if the bbox it is
         * fitted to is the geometry's; print it per draw for the measured frame */
        { static int tq = -2;
          if (tq == -2){ const char *e = ENVC("TRIDBG"); tq = (e && *e) ? 1 : 0; }
          if (tq > 0 && envlist_has(ENVC("TRIDBG"), (long)g_present_no)){
              int sl2 = scn_slot(g_cur_decl);
              if (sl2 >= 0)
                  fprintf(stderr, "  [scnbb] present=%u draw#%ld decl=0x%08x n=%d"
                                  " mn=(%.5g %.5g %.5g) mx=(%.5g %.5g %.5g) scn=%d\n",
                          g_present_no, (long)g_cz_draw, g_cur_decl, g_scn_bb[sl2].n,
                          (double)g_scn_bb[sl2].mn[0], (double)g_scn_bb[sl2].mn[1],
                          (double)g_scn_bb[sl2].mn[2], (double)g_scn_bb[sl2].mx[0],
                          (double)g_scn_bb[sl2].mx[1], (double)g_scn_bb[sl2].mx[2], scn);
          } }
    }
    /* The composite (#66: 3-vertex full-screen triangle into the back buffer,
     * decl 0x30002340 = FLOAT4 pos + TEXCOORD0) arrives with tex=0 because
     * SetTexture froze at present 360, so it would paint the pass colour over
     * an empty sampler.  The pass exists to blit the scene target: bind the
     * last target that received geometry (rt27) as its texture. */
    /* card t_c5596296: COMPSRC=<rt> chooses the composite's source target by
     * hand (default: the last target that received scene geometry).  Needed
     * because the frame has TWO 1280x720 offscreen passes of the same terrain
     * (rt26 then rt27, DRAWLOG=400) and "which one is the frame" has to be an
     * A/B on the same binary, not an argument from the log. */
    /* card t_e04b4821: o convidado passou a LIGAR a textura do composite
     * (DRAWLOG=750: tex=26, 850: tex=27), entao o gate antigo `!g_cur_tex`
     * nunca abria e o COMPBG nunca disparava.  Aceita o composite com textura
     * quando ela e' um dos targets deste mesmo present. */
    if (!(prog && nel) && !g_cur_rt && nv >= 3u && nv <= 8u && stride <= 40u &&
        (!g_cur_tex || g_cur_tex == g_last_scn_rt || g_cur_tex == g_scn_first_rt)){
        static long csrc = -2;
        if (csrc == -2){ const char *e = ENVC("COMPSRC"); csrc = (e && *e) ? atol(e) : -1; }
        /* COMPSRC only re-points an EXISTING composite: with no scene target in
         * the present (g_last_scn_rt==0, e.g. the menus) it changes nothing, so
         * the A/B isolates WHICH target the composite samples and nothing else. */
        uint32_t src = (csrc > 0 && g_last_scn_rt) ? (uint32_t)csrc
                     : (g_cur_tex ? g_cur_tex : g_last_scn_rt);
        /* card t_e04b4821: escolha MEDIDA pelo ink NDC do present (ver
         * scn_ink_note): se o target que o convidado amostra cobriu menos da
         * metade do que outro target cobriu com o nivel, o composite tem que
         * ler o outro.  Ex.: present 840 -> o convidado amostra rt27, que tem
         * so' o backdrop (4.0 telas, excluido do ink) + 0.08 de sliver,
         * enquanto o mapa esta no rt26 (ink ~2.0). */
        { static int cink = -1; int ifix = 0;
          if (cink < 0){ const char *e = ENVC("COMPINK"); cink = (e && *e == '0') ? 0 : 1; }
          if (cink && !(csrc > 0)){
              uint32_t best = scn_ink_best();
              float ip = scn_ink_of(src), ib = scn_ink_of(best);
              if (best && best != src && ip < 0.30f && ip < 0.5f * ib){
                  if (COMPDBG_ON() || g_scn_comp <= 2)
                      fprintf(stderr, "  [comp] present=%u composite: rt%u (ink %.3f) -> rt%u"
                                      " (ink %.3f) COMPINK\n",
                              g_present_no, src, (double)ip, best, (double)ib);
                  src = best; ifix = 1;
              }
          }
          /* card t_f6fa51c0: quando o ULTIMO target que recebeu geometria e'
           * tambem o que o backdrop pintou (g_scn_pdraw), esse target nao
           * mostra mais o nivel -- o fundo cobriu.  O nivel esta no PRIMEIRO
           * target do mesmo present.  COMPSRC ainda sobrescreve; COMPBG=0
           * restaura a escolha antiga (A/B). */
          { static int cbg = -1; int cfix = ifix;
            if (cbg < 0){ const char *e = ENVC("COMPBG"); cbg = (e && *e == '0') ? 0 : 1; }
            if (cbg && !g_scn_bg_far && !(csrc > 0 && g_last_scn_rt) && g_scn_bg_rt && g_scn_first_rt &&
                g_scn_bg_rt == src && g_scn_first_rt != g_scn_bg_rt){
                src = g_scn_first_rt; cfix = 1;
            }
            if (cfix && (COMPDBG_ON() || g_scn_comp <= 2))
                fprintf(stderr, "  [comp] present=%u composite source: rt%u (last_scn_rt=rt%u"
                                " is the background target) COMPBG\n",
                        g_present_no, src, g_last_scn_rt);
          }
        }
        if (src){
            g_cur_tex = src; comp = 1; g_scn_comp++;
            if (csrc > 0 && (COMPDBG_ON() || g_scn_comp <= 3))
                fprintf(stderr, "  [comp] present=%u idx=%llu COMPSRC=%u (last_scn_rt=%u)"
                                " -> composite samples rt%u\n",
                        g_present_no, (unsigned long long)g_cz_draw, (unsigned)csrc,
                        g_last_scn_rt, g_cur_tex);
        }
    }
    /* card t_2bdeff39: a blit quad whose vertices are far outside the clip box
     * is not in clip space at all -- the vertex shader that would have mapped it
     * (world/ortho -> clip) never runs (nel=0), so its raw units are used as if
     * they were NDC.  Measured on the guest's own blit at present 401: quad
     * +-23.2674 with uv 0..1, i.e. it covered the screen while sampling only
     * the central 4.3% of rt27 -> a uniform black frame (AFTERBLIT distinct=1).
     * A blit quad with full-texture uv intends to map its own bbox onto the
     * screen; fit that bbox to [-1,1] when the raw extent is more than twice the
     * clip box.  COMPFIT=0 disables (for A/B). */
    float cf_sx = 1.f, cf_sy = 1.f, cf_ox = 0.f, cf_oy = 0.f; int compfit = 0;
    if (comp){
        static int cfit = -1;
        if (cfit < 0){ const char *e7 = ENVC("COMPFIT"); cfit = (e7 && *e7 == '0') ? 0 : 1; }
        /* card t_97aa2d2d: a FLOAT4 position (decl type 3) carrying w IS clip
         * space, and the canonical full-screen triangle proves it -- measured on
         * the composite of present 400/401 (decl 0x30002340 = FLOAT4 + TEXCOORD0):
         * pos (-1,1)(3,1)(-1,-3), w=1, uv (0,0)(2,0)(0,2), i.e. uv = (pos+1)/2,
         * so the VISIBLE part [-1,1]^2 already maps to uv 0..1 exactly.  The
         * old condition (`mny < -2`) fired on that -2.998, rescaled the triangle
         * to [-1,1] and left uv 0..2 on screen -> with GL_REPEAT the target came
         * out TILED 2x2 (measured: the same lit blob painted four times, ink
         * 14.2% with the target's margins repeated inside the frame).  Fit only
         * the raw-unit blits (no w): those really do arrive unscaled. */
        if (cfit && p_type != 3){
            float mnx = 1e30f, mxx = -1e30f, mny = 1e30f, mxy = -1e30f; int nn = 0;
            for (uint32_t i8 = 0; i8 < nv; i8++){
                uint32_t o8 = vp + i8*stride;
                if (!mem_is_committed(o8 + (unsigned)p_off + 7)) break;
                float q8[4]; decl_fetch(o8 + (unsigned)p_off, (unsigned)p_type, q8);
                if (q8[0] < mnx) mnx = q8[0]; if (q8[0] > mxx) mxx = q8[0];
                if (q8[1] < mny) mny = q8[1]; if (q8[1] > mxy) mxy = q8[1];
                nn++;
            }
            if (nn >= 3 && (mxx - mnx) > 1e-6f && (mxy - mny) > 1e-6f &&
                (mxx - mnx > 4.f || mny < -2.f || mxy > 2.f)){
                cf_sx = 2.f / (mxx - mnx); cf_ox = -1.f - mnx * cf_sx;
                cf_sy = 2.f / (mxy - mny); cf_oy = -1.f - mny * cf_sy;
                compfit = 1;
                if (COMPDBG_ON())
                    fprintf(stderr, "  [comp] present=%u idx=%llu blit quad fit:"
                                    " raw x[%g..%g] y[%g..%g] -> [-1,1]"
                                    " (sx=%g sy=%g)\n",
                            g_present_no, (unsigned long long)g_cz_draw, mnx, mxx, mny, mxy,
                            (double)cf_sx, (double)cf_sy);
            }
        }
        /* card t_97aa2d2d: say WHICH composite path ran for the frames under
         * measurement, so "the frame is tiled / the quad was fitted" is a log
         * line and not an inference. */
        if (COMPDBG_ON() && g_present_no >= 390u && g_present_no <= 402u)
            fprintf(stderr, "  [comp] present=%u idx=%llu tex=%u pt=%u nv=%u fit=%d (%s)\n",
                    g_present_no, (unsigned long long)g_cz_draw, g_cur_tex, p_type, nv,
                    compfit,
                    compfit ? "raw-unit blit fitted to the screen"
                            : (p_type == 3 ? "clip space: pos and uv already agree"
                                           : "no fit: bbox already near the clip box"));
    }
    /* card t_504589ee: SCNLOG_AT=<f[,g,...]> despeja, naquele present e
     * independente do teto global de 200 linhas, as MESMAS linhas `[scene]`
     * (draw + matrix + v0) — e' o que falta para comparar 400 (66 draws) com
     * 402+ (16 draws) sem supor qual camera/transform o pass usa. */
    if (scn && scn_log()){
        static long slat = -2;
        if (slat == -2){ const char *e = ENVC("SCNLOG_AT"); slat = (e && *e) ? 1 : 0; }
        if (slat && envlist_has(ENVC("SCNLOG_AT"), (long)g_present_no)){
            static uint32_t p_at = 0xFFFFFFFFu; static int n_at = 0;
            if (p_at != g_present_no){ p_at = g_present_no; n_at = 0; }
            if (n_at < 8){
                n_at++;
                fprintf(stderr, "  [scnlogat] present=%u draw#%d rt=%u pt=%u nv=%u decl=0x%08x\n",
                        g_present_no, n_at, g_cur_rt, pt, nv, g_cur_decl);
                for (int r6 = 0; r6 < 4; r6++)
                    fprintf(stderr, "  [scnlogat]   M[%d] = %9.4f %9.4f %9.4f %9.4f\n", r6,
                            (double)scnM[4*r6], (double)scnM[4*r6+1],
                            (double)scnM[4*r6+2], (double)scnM[4*r6+3]);
                for (uint32_t i7 = 0; i7 < nv && i7 < 2u; i7++){
                    float p7[3], c7[4] = { 0,0,0,1 }, o7[4];
                    scn_decode(g_mem + vp + i7*stride, p_off, p_type, p7);
                    c7[0] = p7[0]; c7[1] = p7[1]; c7[2] = p7[2];
                    scn_xform(scnM, c7, o7);
                    fprintf(stderr, "  [scnlogat]   v%u obj=(%.4g %.4g %.4g) clip=(%.4f %.4f %.4f %.4f)\n",
                            i7, (double)p7[0], (double)p7[1], (double)p7[2],
                            (double)o7[0], (double)o7[1], (double)o7[2], (double)o7[3]);
                }
                fflush(stderr);
            }
        }
    }
    if (scn && scn_log()){
        static uint32_t shown[SCN_MAXDECL]; static int nsh = 0;
        static int nsl = 0;
        /* g_scn_draws so' passa de zero quando os chunks do mundo entram:
         * sem isso os 200 registros sao gastos no menu antes de existir cena. */
        if (nsl < 200 && g_cur_tex == 27 && g_cur_rt != 27){ nsl++;
            fprintf(stderr, "  [scene] draw#%d rt=%u pt=%u nv=%u decl=0x%08x tidy: zwrite=%u zfunc=%u zmask=%u"
                            " blend=%u cull=%u cw=0x%x atest=%u tex=%u\n",
                    nsl, g_cur_rt, pt, nv, g_cur_decl, g_rs[14], g_rs[23], g_rs[7], g_rs[27],
                    g_rs[22], g_rs[168], g_rs[15], g_cur_tex); }
        int f = 0; for (int q = 0; q < nsh; q++) if (shown[q] == g_cur_decl) f = 1;
        if (!f && nsh < SCN_MAXDECL){
            shown[nsh++] = g_cur_decl;
            fprintf(stderr, "  [scene] decl=0x%08x nv=%u stride=%u p_off=%d p_type=%d\n",
                    g_cur_decl, nv, stride, p_off, p_type);
            for (int r6 = 0; r6 < 4; r6++)
                fprintf(stderr, "  [scene]   M[%d] = %9.4f %9.4f %9.4f %9.4f\n", r6,
                        (double)scnM[4*r6], (double)scnM[4*r6+1],
                        (double)scnM[4*r6+2], (double)scnM[4*r6+3]);
            for (uint32_t i7 = 0; i7 < nv && i7 < 3u; i7++){
                float p7[3], c7[4] = { 0,0,0,1 }, o7[4];
                scn_decode(g_mem + vp + i7*stride, p_off, p_type, p7);
                c7[0] = p7[0]; c7[1] = p7[1]; c7[2] = p7[2];
                scn_xform(scnM, c7, o7);
                fprintf(stderr, "  [scene]   v%u obj=(%.4g %.4g %.4g) clip=(%.4f %.4f %.4f %.4f)\n",
                        i7, (double)p7[0], (double)p7[1], (double)p7[2],
                        (double)o7[0], (double)o7[1], (double)o7[2], (double)o7[3]);
            }
        }
    }
    g_cz_draw++;
    { unsigned long dt = (pt == 4u) ? (unsigned long)(nv / 3u)
                       : ((pt == 5u || pt == 6u) ? (unsigned long)(nv >= 2u ? nv - 2u : 0u)
                       : ((pt == 2u || pt == 3u) ? (unsigned long)(nv / 2u) : 0ul));
      if (g_cur_rt && rtprobe_on()) rtw_note(g_cur_rt, dt);
      { const char *gb = ENVC("GUESTBT"); static int gbn = 0;
        if (gb && *gb && envlist_has(gb, (long)g_present_no) && gbn < 6){
            guest_bt_draw(g_cur_rt ? 'T' : 'B', ++gbn); } }
      /* card t_3d412960: cadeia validada (ver dbt_draw) */
      { const char *db = ENVC("DBT"); static int dbn = 0;
        if (db && *db && envlist_has(db, (long)g_present_no)){
            const char *ns = getenv("DBT_N");
            long nmax = (ns && *ns) ? atol(ns) : 3, ws = 0;
            const char *ss = getenv("DBT_STRIDE");
            if (ss && *ss) ws = atol(ss);
            if (dbn < (int)nmax && (!ws || ws == (long)stride))
                dbt_draw(g_cur_rt ? 'T' : 'B', ++dbn); } }
      /* card t_905fd3d8: the FIRST draw of a DRAWLOG frame also prints the
       * declaration as the guest wrote it and whether each element maps to a
       * shader input.  nel==0 is the difference between "the shader runs" and
       * "the CPU falls back to fixed function with guessed offsets". */
      { static uint32_t dshown = 0;
        if (drawlog_here() && dshown != g_cur_decl){
            dshown = g_cur_decl;
            fprintf(stderr, "  [decl] 0x%08x stride=%u vs=%u prog=%s ninstr=%u nel=%d"
                            " p_off=%d p_type=%d t_off=%d t_type=%d\n",
                    g_cur_decl, stride, g_cur_vs, prog ? "yes" : "no",
                    prog ? vs_ninstr(prog) : 0u, nel, p_off, p_type, t_off, t_type);
            uint32_t ep2 = (g_cur_decl && mem_is_committed(g_cur_decl + 8)) ? MR32(g_cur_decl + 4) : 0;
            for (int k2 = 0; ep2 && k2 < 12; k2++){
                uint32_t e2 = ep2 + 8u * (unsigned)k2;
                if (!mem_is_committed(e2 + 7)) break;
                unsigned s2 = MR16(e2), o2 = MR16(e2 + 2), t2 = MR8(e2 + 4),
                         u2 = MR8(e2 + 6), i2 = MR8(e2 + 7);
                if (s2 == 0xFFu && t2 == 17u) break;
                fprintf(stderr, "  [decl]   stream=%u off=%2u type=%u usage=%u/%u -> v%d\n",
                        s2, o2, t2, u2, i2, prog ? vs_input_reg(prog, (int)u2, (int)i2) : -2);
            }
        } }
      /* MEDIDO (notex, present 740): os 66 draws do mundo chegam com o material
       * no ESTAGIO 1 (st=0,26,0,0 raw=0,0x30006200,0,0).  MAS o id 26 daquele
       * estagio e' o PROPRIO render target que esta sendo desenhado (rt26):
       * liga-lo como textura cria feedback (amostra o alvo enquanto escreve) e
       * o GL devolve preto.  Foi exatamente a regressao medida contra o build
       * anterior: rt26/rt27 saiam com 1 cor em vez de ~1.1k/4.7k.  Entao o
       * estagio 0 continua preferido e o fallback descarta auto-referencia. */
      { uint32_t m0 = (g_raw_tex[0] && mem_is_committed(g_raw_tex[0] + 28u))
                      ? MR32(g_raw_tex[0] + 28u) : 0u;
        g_cur_tex = (m0 && m0 != g_cur_rt) ? m0 : 0u;
        if (!g_cur_tex) for (int s = 1; s < 4; s++){
            uint32_t tt = g_raw_tex[s];
            uint32_t mm = (tt && mem_is_committed(tt + 28u)) ? MR32(tt + 28u) : 0u;
            if (!mm || mm == g_cur_rt) continue;      /* nao amostrar o proprio alvo */
            g_cur_tex = mm; break; } }
      { extern unsigned long long g_tex_drawn, g_draw_total;
        g_draw_total++; if (g_cur_tex) g_tex_drawn++; }
      if (!g_cur_tex && g_cur_rt){ static int nx = -1; static unsigned nl = 0;
        if (nx < 0){ const char *e = ENVC("NOTEXLOG"); nx = (e && *e) ? 1 : 0; }
        /* filtra por RENDER TARGET, nao por presente: a fase do mundo varia de
         * uma rodada para outra (740 numa, 760 noutra, mais tarde em outra), e
         * amarrar o log a um numero fazia a janela inteira passar em branco. */
        if (nx && nl < 80){ nl++;
          fprintf(stderr, "  [notex] present=%u #%llu rt=%u pt=%u nv=%u stride=%u"
                          " vs=%u decl=0x%08x eip=0x%08x st=%u,%u,%u,%u"
                          " raw=%08x,%08x,%08x,%08x\n",
                  g_present_no, (unsigned long long)g_cz_draw, g_cur_rt, pt, nv, stride,
                  g_cur_vs, g_cur_decl, g_com_cpu ? g_com_cpu->eip : 0u,
                  g_tex_stage[0], g_tex_stage[1], g_tex_stage[2], g_tex_stage[3],
                  g_raw_tex[0], g_raw_tex[1], g_raw_tex[2], g_raw_tex[3]); } }
      if (drawlog_here())
          fprintf(stderr, "  [drawlog] #%llu rt=%u tex=%u pt=%u nv=%u tris=%lu stride=%u"
                          " vs=%u decl=0x%08x nel=%d fvf=0x%08x eip=0x%08x%s\n",
                  (unsigned long long)g_cz_draw, g_cur_rt, g_cur_tex, pt, nv, dt, stride,
                  g_cur_vs, g_cur_decl, nel, g_cur_fvf,
                  g_com_cpu ? g_com_cpu->eip : 0u, lines ? " lines" : ""); }
    if (g_cur_rt) g_cz_rt++;
    if (lines) g_cz_lines++;
    if (prog && nel && stride && stride <= 256u && g_gpuvs && !lines){
        int gid = gpuvs_id(prog, g_cur_vs, g_cur_decl, el, nel);
        if (gid > 0){
            int  metal_draw_raw(const void*, unsigned, unsigned, unsigned,
                                unsigned, int, const float*, unsigned);
            void metal_set_stage_tex(unsigned,unsigned,unsigned);
            void metal_set_ps(int, const float *);
            metal_set_stage_tex(g_tex_stage[1], g_tex_stage[2], g_tex_stage[3]);
            metal_set_ps(g_cur_ps_id, &g_psc[0][0]);
            texproj_push(); smp_push();
            if (g_ix.n){
                int metal_draw_ix(unsigned, unsigned, unsigned, unsigned, unsigned, int,
                                  unsigned, int, const float *, unsigned, unsigned long long);
                if (metal_draw_ix(g_ix.vbo, stride, g_ix.ibo, g_ix.isz, g_ix.n, g_ix.base,
                                  g_cur_tex, gid, &vsk->f[0][0], (unsigned)g_gvs_nk[gid], g_ix.gh)){
                    g_vs_draws++; g_gpuvs_draws++; g_v_xform += nv;
                    g_t_draw_ns += now_ns() - _t0;
                    return 1;
                }
                return 0;
            }
            if (metal_draw_raw(g_mem + vp, nv, stride, pt, g_cur_tex, gid,
                               &vsk->f[0][0], (unsigned)g_gvs_nk[gid])){
                g_vs_draws++; g_gpuvs_draws++; g_v_xform += nv;
                g_t_draw_ns += now_ns() - _t0;
                return 1;
            }
            /* Could not be queued (arena overflow): let the CPU path carry on --
             * silently dropping it made geometry disappear. */
            g_gpuvs_drop++;
        }
    }
    if (g_ix.n) return 0;           /* an indexed source cannot go to the CPU path */

    /* ---- CARD D: fixed-function fallback for the Flash UI's ui space -------
     * The renderer hands the menu's shapes over as POSITION+COLOR0 with no
     * TEXCOORD, and their positions are NOT clip space: the first frame's
     * screen quad comes in as x=-0.5..20479.5, y=-0.5..11519.5.  Divided by
     * the back buffer that is exactly 16 (20479.5/1279.97 and
     * 11519.5/719.97), i.e. **1/16 px** -- the fixed-point subpixel grid the
     * Flash rasteriser works in -- and the effect (SwiffMenu.fx,
     * `VSShapeTexture`: `Out.Position = mul(float4(Position.xy,0,1), WorldView)`)
     * expects WorldView to be the ortho from that grid to clip space.
     *
     * WorldView never arrives here (the effect's SetMatrix is not forwarded to
     * the device's constants -- the HLSL is not compiled in this build, so
     * there is no register assignment to forward it to).  The fallback below
     * IS that matrix, derived from the data: it is applied per DRAW and only
     * when the vertices are outside the clip volume, so the draws that really
     * do arrive in clip space (`VSShape`, the glyph strips) are untouched.
     * GLUIORTHO=0 disables it, GLUIORTHO=2 forces it, GLUIUNIT=<n> changes the
     * grid (the geometry says 16).
     *
     * card t_848200e0: the grid mapping is only correct for a 2D declaration.
     * The gate below used to be the coordinate MAGNITUDE alone, which cannot
     * tell a Flash shape from world geometry: at present 401 (the scoreboard
     * screen) it took the 3D background mesh -- POSITION FLOAT3 + NORMAL, plus a
     * second stream carrying TEXCOORD1, world range x -780..774 y -960..795 --
     * and squashed it into a 45x45 px blob at ndc x -1.07..-0.92.  decl_is3d()
     * now decides by what the declaration SAYS the data is, and the magnitude
     * test stays only as the "definitely not clip space" half of the condition. */
    int uiunit = 0;
    /* t_958b2604: NOT for the composite.  Its vertices are already CLIP SPACE
     * -- measured: (-1 1) (3 1) (-1 -3), the canonical full-screen triangle --
     * but |x|=3 trips the mm > 1.5 "this must be the 1/16 px Flash grid"
     * heuristic below, which then maps them through 2/20480 into
     * x=(-1.0001..-0.9997) y=(0.9998..1.0005): a 0.5 px triangle in the top
     * left corner that covers NOTHING, which is why the composite ran with
     * rt27 bound and the back buffer stayed byte-identical. */
    if (!(prog && nel) && !comp){
        static int uio = -1;
        if (uio < 0) uio = ENVC("GLUIORTHO") ? atoi(ENVC("GLUIORTHO")) : 1;
        if (uio){
            float mm = 0.f;
            for (uint32_t i4 = 0; i4 < nv; i4++){
                uint32_t o4 = vp + i4*stride;
                if (!mem_is_committed(o4 + (unsigned)p_off + 11)) break;
                float X = MRF32(o4 + (unsigned)p_off), Y = MRF32(o4 + (unsigned)p_off + 4);
                if (fabsf(X) > mm) mm = fabsf(X);
                if (fabsf(Y) > mm) mm = fabsf(Y);
            }
            if (uio == 2 || (mm > 1.5f && !decl_is3d(g_cur_decl))){
                static int un = -1;
                if (un < 0) un = ENVC("GLUIUNIT") ? atoi(ENVC("GLUIUNIT")) : 16;
                uiunit = un > 0 ? un : 16;
                /* raw range of the draws this frame, for the evidence line */
                for (uint32_t i5 = 0; i5 < nv; i5++){
                    uint32_t o5 = vp + i5*stride;
                    if (!mem_is_committed(o5 + (unsigned)p_off + 7)) break;
                    float X = MRF32(o5 + (unsigned)p_off), Y = MRF32(o5 + (unsigned)p_off + 4);
                    if (X < g_ui_min[0]) g_ui_min[0] = X;
                    if (X > g_ui_max[0]) g_ui_max[0] = X;
                    if (Y < g_ui_min[1]) g_ui_min[1] = Y;
                    if (Y > g_ui_max[1]) g_ui_max[1] = Y;
                }
                g_ui_draws++;
                g_cz_ui++;
                if (!g_cz_fui_snap){
                    g_cz_fui_snap = 1;
                    g_cz_fui_vs = g_cur_vs; g_cz_fui_decl = g_cur_decl;
                    g_cz_fui_ps = g_cur_ps_id;
                    g_cz_fui_site = g_com_cpu ? g_com_cpu->eip : 0u;
                    /* WHY this draw is not on the shader path: prog binds but
                     * no declaration element maps to one of its inputs (nel==0)
                     * when the program is the empty D3DXCompileShader stub.
                     * BTAT=<present> walks the guest stack ONCE, at that frame:
                     * it names the game function that submits this draw. */
                    if ((g_present_no % 20u) == 0u || g_present_no <= 3u)
                        fprintf(stderr, "  [census]   ff draw: prog=%s nel=%d stride=%u lines=%d\n",
                                prog ? "yes" : "NO", nel, stride, lines);
                    static long btat = -2;
                    if (btat == -2){ const char *e = ENVC("BTAT"); btat = (e && *e) ? atol(e) : -1; }
                    if (btat >= 0 && (unsigned long)btat == g_present_no){
                        btat = -1;
                        void guest_backtrace(CPU*, int);
                        if (g_com_cpu) guest_backtrace(g_com_cpu, 26);
                    }
                }
            }
        }
    }

    anat_dump(pt, nv, vp, stride, p_off, p_type, c_off, c_type, t_off, t_type,
              nel, prog, scn, comp, uiunit);

    for (uint32_t i = 0; i < nv; i++){
        uint32_t o = vp + i*stride;
        TVert *out = &tv[i];
        if (prog && nel){
            /* DIAGNOSTIC (FIXMAT=1): the game's WVP matrix arrives as diag(0,0,1,1) --
             * X/Y scale zero.  While the root cause is hunted, put in a sensible
             * orthographic matrix so the rest of the pipeline can be seen. */
            /* Is the matrix sane per draw?  If some draws arrive with a correct
             * matrix, the front end is using two different spaces. */
            { int degenerate = (vsk->f[3][3] == 0.f && vsk->f[3][0] == 0.f &&
                                vsk->f[0][0] == 0.f && vsk->f[1][1] == 0.f);
              if (degenerate){ g_mat_bad++;
                  static uint32_t seen[8]; static int ns=0;
                  int f4=0; for(int q=0;q<ns;q++) if(seen[q]==g_cur_vs) f4=1;
                  if(!f4 && ns<8 && ENVC("MATLOG")){ seen[ns++]=g_cur_vs;
                      fprintf(stderr,"  [matrix-BAD] shader=%u tex=%u last upload sr=%u n=%u pd=%08x\n",
                              g_cur_vs, g_cur_tex,
                              g_scn?g_sc[(g_scn-1)&7].sr:0,
                              g_scn?g_sc[(g_scn-1)&7].n:0,
                              g_scn?g_sc[(g_scn-1)&7].pd:0); } }
              else {
                  g_mat_ok++;
                  static uint32_t seenok[8]; static int nsok=0;
                  int f5=0; for(int q=0;q<nsok;q++) if(seenok[q]==g_cur_vs) f5=1;
                  if(!f5 && nsok<8 && ENVC("MATLOG")){ seenok[nsok++]=g_cur_vs;
                      fprintf(stderr,"  [matrix-VALID] shader=%u tex=%u pd=%08x\n",
                              g_cur_vs, g_cur_tex, g_scn?g_sc[(g_scn-1)&7].pd:0); }
                  static int shown = 0;
                  if (0){ shown++;
                      fprintf(stderr,"  [matrix-REAL] draw %llu:\n",
                              (unsigned long long)g_vs_draws);
                      for (int rw=0; rw<4; rw++)
                          fprintf(stderr,"      %9.4f %9.4f %9.4f %9.4f\n",
                                  vsk->f[rw][0], vsk->f[rw][1],
                                  vsk->f[rw][2], vsk->f[rw][3]);
                  }
              } }
            float v[16][4];
            for (int r2 = 0; r2 < 16; r2++){ v[r2][0]=v[r2][1]=v[r2][2]=0.f; v[r2][3]=1.f; }
            for (int k = 0; k < nel; k++)
                decl_fetch(o + el[k].off, el[k].type, v[el[k].reg]);
            VSOut so;
            /* NOVS=1: MEASUREMENT only.  Skips the vertex shader interpreter
             * to see whether this really is the bottleneck. */
            static int novs = -1;
            if (novs < 0){ const char *e7 = ENVC("NOVS"); novs = (e7 && *e7 && *e7!='0'); }
            if (novs){ memset(&so, 0, sizeof so);
                       so.pos[0]=v[0][0]; so.pos[1]=v[0][1];
                       so.pos[2]=v[0][2]; so.pos[3]=1.f;
                       so.col[0][0]=so.col[0][1]=so.col[0][2]=so.col[0][3]=1.f; }
            else { uint64_t _v0 = now_ns();
                   vs_run(prog, vsk, (const float (*)[4])v, &so);
                   g_t_vs_ns += now_ns() - _v0; }
            out->x=so.pos[0]; out->y=so.pos[1]; out->z=so.pos[2]; out->w=so.pos[3];
            out->r=so.col[0][0]; out->g=so.col[0][1];
            out->b=so.col[0][2]; out->a=so.col[0][3];
            out->r1=so.col[1][0]; out->g1=so.col[1][1];
            out->b1=so.col[1][2]; out->a1=so.col[1][3];
            /* On the GPU path the vertex shader makes this selection; the CPU
             * path must apply the SAME permutation or the two paths diverge. */
            for (int ts = 0; ts < 4; ts++){
                unsigned ci = g_tss_raw[ts][11] & 0xFFFFu;
                if (ci > 3u) ci = (unsigned)ts;
                for (int tc = 0; tc < 4; tc++) out->t[ts][tc] = so.tex[ci][tc];
            }
        } else {
            float pos[4], col[4], uv[4];
            decl_fetch(o + (unsigned)p_off, (unsigned)p_type, pos);
            if (c_type == 99){ col[0] = col[1] = col[2] = col[3] = 1.f; }
            else decl_fetch(o + (unsigned)c_off, (unsigned)c_type, col);
            decl_fetch(o + (unsigned)t_off, (unsigned)t_type, uv);
            if (comp){
                /* scene blit: the colour is the sampler's, and the stream
                 * carries none, so the vertex colour must be the identity */
                col[0] = col[1] = col[2] = col[3] = 1.f;
            }
            if (scn){
                float wp[3], c4[4], o4[4];
                if (g_posv_n == (int)nv && nv <= 4096u){
                    wp[0] = g_posv[i*3u+0u]; wp[1] = g_posv[i*3u+1u]; wp[2] = g_posv[i*3u+2u];
                } else {
                    scn_decode(g_mem + o, p_off, p_type, wp);
                    /* card t_7aeefe83: local chunk -> world (CHUNKOFF) */
                    if (g_chunk_ox != 0.f || g_chunk_oz != 0.f){
                        wp[0] += g_chunk_ox; wp[2] += g_chunk_oz;
                    }
                }
                c4[0] = wp[0]; c4[1] = wp[1]; c4[2] = wp[2]; c4[3] = 1.f;
                scn_xform(scnM, c4, o4);
                out->x = o4[0]; out->y = o4[1];
                /* card t_017c1fc6: real per-vertex depth.  The scn camera is an
                 * ortho D3D projection with w=1, so o4[2] is the D3D depth in
                 * [0,1]; GL wants NDC z = 2*depth-1 for the same value in the
                 * depth buffer.  Without SCNDEPTH the constant -1 (= depth 0,
                 * nearest) stays, which paints the pass in submission order.
                 * card t_749cec8e: with the perspective camera o4[3] is the view
                 * depth (w), so the same conversion is z = 2*z_d3d - w. */
                if (g_scn_pdraw){
                    /* The sky goes to the FAR plane on purpose.  Its perspective
                     * depth and the terrain's ortho depth are two different
                     * scales; comparing them would cut arbitrary holes in the
                     * terrain.  Far = "behind everything", which is what a sky
                     * is, and it is the only thing that keeps the terrain
                     * intact while the sky fills the bands the ortho fit could
                     * never reach.  Vertices behind the eye (w <= 0) are clipped
                     * by the rasteriser; give them z = 0 so nothing is inverted. */
                    out->z = (o4[3] > 0.f) ? o4[3] : 0.f;
                } else if (g_scn_zdepth){
                    /* card t_e04b4821: MEDIDO — dn = 2*z_clip - w ESCALA COM w
                     * (para o ceu, w ~ 2000 -> dn ~ 2000).  O clamp antigo
                     * (`if (dn > 1) dn = 1`) comparava o z de CLIP com 1, entao
                     * TODO vertice com w > 1 saia com z_ndc = 1/w ~ 0, ou seja
                     * colado no plano NEAR: o passe pintava em ORDEM DE
                     * SUBMISSAO e o backdrop (desenhado depois do terreno)
                     * cobria o mapa.  Medido no E5: rt27 = 94,4 % de ceu, o mapa
                     * do rt26 (10,4 % de ink, 533 cores) nao aparece no frame.
                     * O correto e' clampar o NDC (dn/w) e devolver z = ndc*w,
                     * que preserva a divisao perspectiva de x/y (w nao muda). */
                    float wz = o4[3];
                    float dn = (wz != 0.f) ? (2.f * o4[2] - wz) / wz : -1.f;
                    if (!(dn >= -1.f)) dn = -1.f;
                    if (dn > 1.f) dn = 1.f;
                    out->z = dn * wz;
                } else {
                    out->z = -1.f;
                }
                out->w = o4[3];
                /* z = -1 (NDC) = depth 0 = the nearest possible value, on
                 * purpose.  The metal layer shares ONE depth renderbuffer
                 * across every offscreen target and only clears it when the
                 * guest asks; rt26's own clear is colour-only (flags=0x1) and
                 * everything this pass draws is inert, so the depth buffer
                 * arrives holding 0.0 and D3D's LESSEQUAL rejected every
                 * fragment even with a complete FBO and correct clip
                 * coordinates (measured: draw into rt26 with 4095 verts, NDC
                 * box [-0.33..0.33]x[-0.50..0.22] and not one pixel written).
                 * Depth 0 is <= any value.  All scene vertices share it, so the
                 * pass paints in submission order. */
                {   /* depth shading stands in for the material of this pass:
                     * nothing is submitted for it (SetTexture froze at 360).
                     * t_958b2604: the colour MUST go through `col[]`, not
                     * straight into `out`: the shared tail of this else-branch
                     * does `out->r = col[0] ...` unconditionally, and the world
                     * declaration carries no COLOUR element, so writing only
                     * out->* left col[] = (0,0,0,0) and the tail overwrote the
                     * shading with black.  Measured with GLMINI=1 in the live
                     * rt26 pass: the draw DID rasterise (393 px covered on a
                     * magenta clear) but every fragment was (0,0,0,0) -- black
                     * on a black clear, i.e. invisible to colour statistics. */
                    float zc = (o4[3] != 0.f) ? (o4[2] / o4[3]) : 0.f;
                    if (zc < 0.f) zc = 0.f;
                    if (zc > 1.f) zc = 1.f;
                    if (camshade_on() && g_cam_any && o4[3] > 0.f){
                        /* card t_ae21cbf7: elevation ramp + a light from the
                         * upper left, attenuated by the real view depth */
                        float rgb[3];
                        /* card t_e04b4821: a rampa usa a altura do NIVEL (a
                         * uniao das declaracoes SEM a declaracao de fundo) e
                         * nao o bbox acumulado de tudo.  Medido no E3: com o
                         * ceu (raio ~900) dentro da faixa, o mapa inteiro
                         * (0..217) caia em ~12% da rampa e o quadro saia um
                         * degrade liso (4355 cores, nenhuma encosta legivel);
                         * o nivel e' (0 0 0)..(512 217 512) no [scnlvl]. */
                        const float *rmn = g_scn_lok ? g_scn_lmn : g_cam_mn;
                        const float *rmx = g_scn_lok ? g_scn_lmx : g_cam_mx;
                        camshade_rgb(wp[2], rmn[2], rmx[2], rgb);
                        float l = 0.92f - 0.35f * zc;
                        /* CAMSHADE=2: the stream's own packed NORMAL (the
                         * declaration's element at offset 20, D3DCOLOR), which
                         * carries 56 distinct values on the level's VBO, lit by
                         * a fixed sun.  CAMNOFF overrides the offset. */
                        static int shm = -2, noff = -1;
                        if (shm == -2){
                            const char *e8 = ENVC("CAMSHADE");
                            shm = (e8 && *e8) ? atoi(e8) : 1;
                            const char *e9 = ENVC("CAMNOFF");
                            noff = (e9 && *e9) ? atoi(e9) : 20;
                        }
                        if (shm >= 2 && stride >= (unsigned)noff + 4u && mem_is_committed(o + (unsigned)noff + 3u)){
                            uint32_t nw = MR32(o + (unsigned)noff);
                            float nx = (float)((nw >> 16) & 255u) / 255.f * 2.f - 1.f;
                            float ny = (float)((nw >>  8) & 255u) / 255.f * 2.f - 1.f;
                            float nz = (float)( nw        & 255u) / 255.f * 2.f - 1.f;
                            float nl = sqrtf(nx*nx + ny*ny + nz*nz);
                            if (nl > 1e-4f){ nx /= nl; ny /= nl; nz /= nl; }
                            const float lx = 0.408f, ly = 0.816f, lz = 0.408f;  /* sun above/left */
                            float d = nx*lx + ny*ly + nz*lz;
                            if (d < 0.f) d = -d;
                            l = 0.35f + 0.85f * d;
                            l *= (0.98f - 0.22f * zc);
                            if (l > 1.45f) l = 1.45f;
                        }
                        out->r = rgb[0] * l; out->g = rgb[1] * l; out->b = rgb[2] * l;
                    } else {
                        float sh = 1.20f - 0.85f * zc;
                        out->r = sh * 0.82f; out->g = sh * 0.86f; out->b = sh * 0.95f;
                    }
                    out->a = 1.f;
                    col[0] = out->r; col[1] = out->g; col[2] = out->b; col[3] = 1.f; }
                out->r1 = 0.f; out->g1 = 0.f; out->b1 = 0.f; out->a1 = 1.f;
                for (int ts = 0; ts < 4; ts++){
                    out->t[ts][0] = uv[0]; out->t[ts][1] = uv[1];
                    out->t[ts][2] = 0.f;   out->t[ts][3] = 1.f;
                }
            } else if (uiunit){
                /* 1/16 px grid -> clip space, the WorldView the effect would
                 * have applied (see the comment before the loop) */
                float uw = (float)uiunit * (float)g_bb_w, uh = (float)uiunit * (float)g_bb_h;
                out->x = pos[0] * (2.f / (uw > 0.f ? uw : 1.f)) - 1.f;
                out->y = 1.f - pos[1] * (2.f / (uh > 0.f ? uh : 1.f));
                out->z = 0.5f; out->w = 1.f;
                /* UV: the declaration has no TEXCOORD and the effect's
                 * TexGenS/T are never written by the renderer (measured:
                 * zero SetVector/SetMatrix on any effect).  The fallback is
                 * the stage-normalised position, which is EXACTLY what a
                 * TexGen that maps the stage to [0,1] produces for the
                 * full-stage quad (x = -0.5 .. W*16-0.5).  For sub-rect
                 * quads it is an affine approximation, named as such. */
                if (t_missing){
                    uv[0] = pos[0] / (uw > 0.f ? uw : 1.f);
                    uv[1] = pos[1] / (uh > 0.f ? uh : 1.f);
                }
                /* Diffuse: SwiffMenu.fx's textured passes do
                 *   color.rgb = tex * DiffuseColor * Selector + DiffuseColor*(1-Selector)
                 * with DiffuseColor an EFFECT CONSTANT -- and the renderer sets
                 * no constant at all (measured: zero SetVector/SetMatrix/SetValue
                 * on any effect, zero SetVertexShaderConstantF on the device).
                 * The vertex stream carries (0,0,0,0) there, which would
                 * multiply the art to black.  White is the identity of that
                 * modulation, so a textured ui-space draw with a zero vertex
                 * colour is drawn at full intensity (GLUIDIFFUSE=0 turns this
                 * off).  Untextured ui-space draws keep the vertex colour:
                 * those go through PSDiffuse, where it IS the colour. */
                /* measured: those vertices carry D3DCOLOR 0x01010101 (all four
                 * channels 1/255), i.e. the stream's colour is an index, not a
                 * diffuse.  Anything at or below 1/255 is treated as "no
                 * colour". */
                if (g_cur_tex && col[0] <= 0.006f && col[1] <= 0.006f && col[2] <= 0.006f){
                    static int ud = -1;
                    if (ud < 0) ud = ENVC("GLUIDIFFUSE") ? atoi(ENVC("GLUIDIFFUSE")) : 1;
                    if (ud){ col[0] = col[1] = col[2] = col[3] = 1.f; g_ui_white++; }
                }
            } else if (compfit){
                /* card t_2bdeff39: blit quad in raw (non-clip) units -> its own
                 * bbox onto the screen, so the sampler sees the whole target */
                out->x = pos[0] * cf_sx + cf_ox;
                out->y = pos[1] * cf_sy + cf_oy;
                out->z = 0.f; out->w = 1.f;
            } else {
                out->x=pos[0]; out->y=pos[1]; out->z=pos[2];
                out->w=(p_type==3)?pos[3]:1.f;
            }
            out->r=col[0]; out->g=col[1]; out->b=col[2]; out->a=col[3];
            out->r1=0.f; out->g1=0.f; out->b1=0.f; out->a1=0.f;
            for (int ts = 0; ts < 4; ts++){
                out->t[ts][0]=uv[0]; out->t[ts][1]=uv[1];
                out->t[ts][2]=0.f;   out->t[ts][3]=1.f;
            }
        }
    }
    /* card t_2bdeff39: measured, not guessed -- see the two probes above */
    tridbg_draw(pt, nv, tv, g_cur_rt, stride, vp, scn);
    /* card t_e04b4821: area NDC que este draw de cena cobre no target atual.
     * E' o criterio MEDIDO (nao o tipo de decl, nao a ordem) para o composite
     * decidir qual target tem o nivel: no present 840 o rt26 cobre ~2.0 de
     * NDC com o mapa e o rt27 leva 0.08 de sliver + 4.0 de backdrop. */
    if (scn && !comp && g_cur_rt){
        float x0=1e30f, x1=-1e30f, y0=1e30f, y1=-1e30f; int np = 0;
        for (uint32_t i = 0; i < nv; i++){
            float wz = tv[i].w;
            if (!(wz > 0.f)) continue;
            float nx = tv[i].x / wz, ny = tv[i].y / wz;
            if (!(nx > -1e30f && nx < 1e30f && ny > -1e30f && ny < 1e30f)) continue;
            if (nx < x0) x0 = nx; if (nx > x1) x1 = nx;
            if (ny < y0) y0 = ny; if (ny > y1) y1 = ny;
            np++;
        }
        if (np){
            float ax = x1 - x0, ay = y1 - y0;
            if (ax < 0.f) ax = -ax; if (ay < 0.f) ay = -ay;
            if (ax > 3.f) ax = 3.f; if (ay > 3.f) ay = 3.f;
            scn_ink_note(g_cur_rt, ax * ay);
        }
    }
    blitdbg_draw(pt, nv, tv, g_cur_rt, stride, vp, scn, comp, uiunit, prog, nel, g_cur_tex);
    if (prog && nel){
        g_vs_draws++;
        g_cz_sh++;
        /* RAW position range of shader draws: shows which space the UI is
         * in and what the matrix has to do. */
        for (uint32_t i3 = 0; i3 < nv; i3++){
            uint32_t o3 = vp + i3*stride;
            if (!mem_is_committed(o3 + (unsigned)p_off + 11)) break;
            float rx = MRF32(o3 + (unsigned)p_off);
            float ry = MRF32(o3 + (unsigned)p_off + 4);
            float rz = MRF32(o3 + (unsigned)p_off + 8);
            if (rx < g_rmin[0]) g_rmin[0] = rx;  if (rx > g_rmax[0]) g_rmax[0] = rx;
            if (ry < g_rmin[1]) g_rmin[1] = ry;  if (ry > g_rmax[1]) g_rmax[1] = ry;
            if (rz < g_rmin[2]) g_rmin[2] = rz;  if (rz > g_rmax[2]) g_rmax[2] = rz;
        }
    } else { g_ff_draws++; g_cz_ff++; }
    /* Are the transformed vertices on screen?  Go from clip space to NDC and count. */
    { for (uint32_t i2 = 0; i2 < nv; i2++){
        float w2 = tv[i2].w;
        if (w2 <= 0.f){ g_v_badw++; continue; }
        float nx = tv[i2].x / w2, ny = tv[i2].y / w2;
        if (nx >= -1.f && nx <= 1.f && ny >= -1.f && ny <= 1.f) g_v_in++;
        else g_v_out++;
      } }
    { void metal_set_stage_tex(unsigned,unsigned,unsigned);
      void metal_set_ps(int, const float *);
      metal_set_stage_tex(g_tex_stage[1], g_tex_stage[2], g_tex_stage[3]);
      metal_set_ps(g_cur_ps_id, &g_psc[0][0]);
      texproj_push(); smp_push();
      if (ENVC("PSC0")){ static int n5=0;
          if (n5<6 && g_tex_stage[1]){ n5++;
              fprintf(stderr,"  [ps] ps=%d c0=(%.3f %.3f %.3f %.3f) tex=%u/%u/%u/%u\n",
                      g_cur_ps_id,
                      (double)g_psc[0][0],(double)g_psc[0][1],
                      (double)g_psc[0][2],(double)g_psc[0][3],
                      g_tex_stage[0], g_tex_stage[1],
                      g_tex_stage[2], g_tex_stage[3]); } } }
    { int nstage=0; for(int q=0;q<4;q++) if (g_tex_stage[q]) nstage++;
      if (nstage>0 && nstage<=4) g_stage_hist[nstage-1]++;
      static int shown=0;
      if (ENVC("STAGEDUMP") && nstage>=2 && shown<8){ shown++;
          fprintf(stderr,"  [stage] draw: tex0=%u tex1=%u tex2=%u tex3=%u  verts=%u\n",
                  g_tex_stage[0],g_tex_stage[1],g_tex_stage[2],g_tex_stage[3], nv); } }
    g_t_draw_ns += now_ns() - _t0; g_v_xform += nv;
    if (prog && g_cur_vs < 64u) g_v_per_vs[g_cur_vs] += nv;
    if (dd_on()){
        static int nd = 0;
        if (nd++ < 60){
            fprintf(stderr,"   >>> draw type=%u verts=%u stride=%u tex=%u shader=%u elements=%d\n",
                    pt, nv, stride, g_cur_tex, g_cur_vs, nel);
            if (prog) vs_disasm(prog, stderr);
            for (int k=0;k<nel;k++)
                fprintf(stderr,"      element: offset=%u type=%u -> v%d\n",
                        el[k].off, el[k].type, el[k].reg);
            for (uint32_t i=0;i<nv && i<3;i++){
                uint32_t o = vp + i*stride;
                if (prog && nel){
                    float v[16][4];
                    for (int r2=0;r2<16;r2++){ v[r2][0]=v[r2][1]=v[r2][2]=0.f; v[r2][3]=1.f; }
                    for (int k=0;k<nel;k++) decl_fetch(o+el[k].off, el[k].type, v[el[k].reg]);
                    for (int k=0;k<nel;k++)
                        fprintf(stderr,"        v%d = %g %g %g %g\n", el[k].reg,
                                v[el[k].reg][0],v[el[k].reg][1],v[el[k].reg][2],v[el[k].reg][3]);
                }
                fprintf(stderr,"        -> pos=(%g %g %g %g) colour=(%.3g %.3g %.3g %.3g) uv=(%g %g)\n",
                        tv[i].x,tv[i].y,tv[i].z,tv[i].w,
                        tv[i].r,tv[i].g,tv[i].b,tv[i].a, tv[i].t[0][0],tv[i].t[0][1]);
                /* card t_905fd3d8: with elements==0 the shader never runs and
                 * the CPU guesses the offsets, so the RAW dwords are the only
                 * way to tell a wrong offset from wrong data. */
                if (!nel){
                    fprintf(stderr, "        raw v%u:", i);
                    for (unsigned w2 = 0; w2 < (unsigned)stride/4u && w2 < 8u; w2++){
                        if (!mem_is_committed(o + 4u*w2 + 3u)) break;
                        fprintf(stderr, " %08x(%.4g)", MR32(o + 4u*w2), (double)MRF32(o + 4u*w2));
                    }
                    fprintf(stderr, "  [p_off=%d p_type=%d]\n", p_off, p_type);
                }
            }
            fprintf(stderr,"      last constant uploads (newest first):\n");
            for (int q=1; q<=4 && q<=(int)g_scn; q++){
                unsigned ix = (g_scn - q) & 7;
                fprintf(stderr,"        sr=%-3u n=%-3u pd=%08x", g_sc[ix].sr, g_sc[ix].n, g_sc[ix].pd);
                if (g_sc[ix].pd && mem_is_committed(g_sc[ix].pd+63))
                    fprintf(stderr,"  first4=[%.4g %.4g %.4g %.4g][%.4g %.4g %.4g %.4g]",
                        MRF32(g_sc[ix].pd), MRF32(g_sc[ix].pd+4),
                        MRF32(g_sc[ix].pd+8), MRF32(g_sc[ix].pd+12),
                        MRF32(g_sc[ix].pd+16), MRF32(g_sc[ix].pd+20),
                        MRF32(g_sc[ix].pd+24), MRF32(g_sc[ix].pd+28));
                fprintf(stderr,"\n");
            }
            /* c0..c7 in use */
            for (int q=0;q<8;q++)
                fprintf(stderr,"        c%d = %g %g %g %g\n", q,
                        g_vsk.f[q][0],g_vsk.f[q][1],g_vsk.f[q][2],g_vsk.f[q][3]);
        }
    }
    if (comp){   /* t_958b2604: the composite fired but painted nothing; name its
                  * source space and the clip box it actually submits */
        static int cd = -1;
        if (cd < 0) cd = ENVC("COMPDBG") ? 1 : 0;
        if (cd){ static int ncd = 0;
            if (ncd < 12 || (g_present_no >= 390u && g_present_no <= 402u)){ ncd++;
                fprintf(stderr, "  [comp] present=%u idx=%llu nv=%u pt=%u stride=%u tex=%u"
                                " p_off=%d p_type=%d t_off=%d t_type=%d depth=0x%x blend=0x%x\n",
                        g_present_no, (unsigned long long)g_cz_draw, nv, pt, stride, g_cur_tex, p_off, p_type,
                        t_off, t_type, g_rs[14] | (g_rs[23] << 2), g_rs[27]);
                for (uint32_t k = 0; k < nv && k < 4u; k++){
                    uint32_t o9 = vp + k*stride;
                    fprintf(stderr, "  [comp]   raw v%u:", k);
                    for (unsigned w9 = 0; w9 < (unsigned)stride/4u && w9 < 6u; w9++)
                        if (mem_is_committed(o9 + 4u*w9 + 3))
                            fprintf(stderr, " %08x(%.6g)", MR32(o9 + 4u*w9), (double)MRF32(o9 + 4u*w9));
                    fprintf(stderr, "\n");
                }
                for (uint32_t k = 0; k < nv && k < 4u; k++)
                    fprintf(stderr, "  [comp]   v%u clip=(%.4f %.4f %.4f %.4f)"
                                    " rgba=(%.3f %.3f %.3f %.3f) uv=(%.4f %.4f)\n",
                            k, (double)tv[k].x, (double)tv[k].y, (double)tv[k].z,
                            (double)tv[k].w, (double)tv[k].r, (double)tv[k].g,
                            (double)tv[k].b, (double)tv[k].a,
                            (double)tv[k].t[0][0], (double)tv[k].t[0][1]); } } }
    if (scnoff){ g_cur_tex = tex_saved; return 1; }
    if (lines) draw_lines(tv, nv, pt);
    else if (comp){ void metal_draw_tv_blit(const TVert*, unsigned, unsigned, unsigned);
                    metal_draw_tv_blit(tv, nv, pt, g_cur_tex);
                    /* does the blit actually land in the back buffer? read it
                     * back right here, at these presents only (costly) */
                    if (COMPDBG_ON() && g_present_no >= 390u && g_present_no <= 402u){
                        void metal_fbo_stats(const char *);
                        char tg[48]; snprintf(tg, sizeof tg, "AFTERBLIT@%u", g_present_no);
                        metal_fbo_stats(tg);
                    } }
    else metal_draw_tv(tv, nv, pt, g_cur_tex);
    if (comp) g_cur_tex = tex_saved;         /* the bind was for this draw only */
    return 1;
}

/* ---- card t_7aeefe83: per-draw geometry identity (DIPBB=<presents>) ----------
 * The "32 draws of the level have the SAME local bbox 0..128" measurement came
 * from [scnbb], whose bbox is the ACCUMULATED union of the present (n is only a
 * "has data" flag), so it cannot tell "chunks piled at the origin" from "chunks
 * of one mesh".  This probe answers it on the draw itself: which VB, which IB,
 * which index range, which vertex range, and the bbox of ONLY the vertices the
 * index range references. */
static void dipbb_pos(uint32_t decl, int *p_off, int *p_type){
    *p_off = 0; *p_type = 2;
    if (!decl || !mem_is_committed(decl + 8u)) return;
    uint32_t ep = MR32(decl + 4);
    if (!ep) return;
    for (int k = 0; k < 32; k++){
        uint32_t e = ep + 8u*k;
        if (!mem_is_committed(e + 7u)) break;
        unsigned st = MR16(e), of = MR16(e+2), ty = MR8(e+4), us = MR8(e+6), ui = MR8(e+7);
        if (st == 0xFFu && ty == 17u) break;
        if (st == 0 && us == 0 && ui == 0){ *p_off = (int)of; *p_type = (int)ty; }
    }
}
static void dipbb_probe(uint32_t pt, uint32_t basev, uint32_t minidx, uint32_t numv,
                        uint32_t starti, uint32_t nprim){
    uint32_t vba = g_ss_vb ? MR32(g_ss_vb + 8) : 0, vsz = g_ss_vb ? MR32(g_ss_vb + 4) : 0;
    uint32_t iba = g_ib_obj ? MR32(g_ib_obj + 8) : 0;
    uint32_t ifmt = g_ib_obj ? MR32(g_ib_obj + 12) : 0;
    uint32_t isz = (ifmt == 102u) ? 4u : 2u, stride = g_ss_stride, so = g_ss_off;
    int p_off, p_type;
    dipbb_pos(g_cur_decl, &p_off, &p_type);
    uint32_t ni = nprim * 3u;
    uint32_t imn = 0xFFFFFFFFu, imx = 0;
    float mn[3] = {1e30f,1e30f,1e30f}, mx[3] = {-1e30f,-1e30f,-1e30f};
    uint64_t hsum = 1469598103934665603ull, hn = 0;
    int ok = 1;
    if (!vba || !iba || !stride || stride > 256u || !mem_is_committed(iba + isz - 1u)) ok = 0;
    if (ok){
        for (uint32_t k = 0; k < ni; k++){
            uint32_t ia = iba + (starti + k) * isz;
            if (!mem_is_committed(ia + isz - 1u)){ ok = 0; break; }
            uint32_t vi = (isz == 2u) ? MR16(ia) : MR32(ia);
            if (vi < imn) imn = vi;
            if (vi > imx) imx = vi;
            uint32_t src = vba + (basev + vi) * stride;
            if (!mem_is_committed(src + stride - 1u)){ ok = 0; break; }
            float p[3];
            scn_decode(g_mem + src, p_off, p_type, p);
            for (int a = 0; a < 3; a++){
                if (p[a] < mn[a]) mn[a] = p[a];
                if (p[a] > mx[a]) mx[a] = p[a];
            }
            for (uint32_t w = 0; w < stride; w += 4u){
                hsum ^= MR32(src + w); hsum *= 1099511628211ull; hn++;
            }
        }
    }
    fprintf(stderr, "  [dipbb] present=%u draw#%ld decl=0x%08x pt=%u basev=%u starti=%u"
                    " nprim=%u ni=%u minidx=%u numv=%u\n",
            g_present_no, (long)g_cz_draw, g_cur_decl, pt, basev, starti, nprim, ni,
            minidx, numv);
    /* DIPVBFILE=<dir>: dump the VB, the index slice and the first 16 index values
     * so the layout can be decided offline (contiguous chunk vs scattered phase
     * vs local-vs-absolute coordinates) instead of argued from a bbox. */
    { static const char *vbd = NULL; static int vbi = -1;
      if (vbi < 0){ vbd = ENVC("DIPVBFILE"); vbi = (vbd && *vbd) ? 0 : 1; }
      if (!vbi && ok && g_cz_draw < 64 && g_ss_stride){
          char path[512]; FILE *fp;
          snprintf(path, sizeof path, "%s/vb_%u_%ld.bin", vbd, g_present_no, (long)g_cz_draw);
          if ((fp = fopen(path, "wb"))){
              if (mem_is_committed(vba) && mem_is_committed(vba + (vsz ? vsz : 1u) - 1u))
                  fwrite(g_mem + vba, 1, vsz, fp);
              fclose(fp); }
          snprintf(path, sizeof path, "%s/ib_%u_%ld.bin", vbd, g_present_no, (long)g_cz_draw);
          if ((fp = fopen(path, "wb"))){
              size_t nb = (size_t)ni * isz, off2 = (size_t)(starti * isz);
              if (mem_is_committed(iba + off2) && mem_is_committed(iba + off2 + nb - 1u))
                  fwrite(g_mem + iba + off2, 1, nb, fp);
              fclose(fp); }
          fprintf(stderr, "  [dipvb] present=%u draw#%ld vb=%s ib=%s idx[0..15]:", g_present_no,
                  (long)g_cz_draw, "ok", "ok");
          for (uint32_t k = 0; k < 16 && k < ni; k++){
              uint32_t ia = iba + (starti + k) * isz;
              uint32_t vi = (isz == 2u) ? MR16(ia) : MR32(ia);
              fprintf(stderr, " %u", vi);
          }
          fprintf(stderr, "\n");
      } }
    fprintf(stderr, "  [dipbb]   vb=0x%08x vsz=%u off=%u stride=%u ib=0x%08x fmt=%u"
                    " isz=%u p_off=%d p_type=%d ok=%d\n",
            vba, vsz, so, stride, iba, ifmt, isz, p_off, p_type, ok);
    if (ok)
        fprintf(stderr, "  [dipbb]   idx=%u..%u vtx=%u..%u bb mn=(%.4g %.4g %.4g)"
                        " mx=(%.4g %.4g %.4g) h=%016llx hw=%llu\n",
                imn, imx, basev + imn, basev + imx,
                (double)mn[0], (double)mn[1], (double)mn[2],
                (double)mx[0], (double)mx[1], (double)mx[2],
                (unsigned long long)hsum, (unsigned long long)hn);
}

/* ---- card t_7aeefe83: per-chunk offset of the terrain (CHUNKOFF=1) ---------
 * Measured (DIPBB + DIPVBFILE, present 1400): the level's 32 scene draws are 16
 * vertex buffers x 2 passes.  Each VB is a COMPLETE 129x129 heightfield
 * (16641 verts, 24 B stride) in LOCAL coordinates 0..128, and all of them are
 * drawn with the SAME index slice of ONE shared index buffer (starti=122880,
 * 2048 tris = the 33x33 sub-grid of every 4th vertex).  The 16 VBs are the 16
 * chunks of one 512x512 map: sibling borders agree EXACTLY (RMS 0.00 m) --
 * chunk i's x=128 column equals chunk j's x=0 column, and i's z=128 row equals
 * j's z=0 row -- which fixes every chunk's world offset at (128*cx, 128*cz).
 * The guest never sends that offset through any channel we can see (3 matrices
 * + 4 vectors + 3 floats per FRAME, per draw only SetTexture+CommitChanges,
 * SetValue/SetVertexShaderConstantF/SetTransform = 0), so the runtime restores
 * it from the chunk's identity: the sum of the heights of the vertices the
 * shared index slice references, a 32-bit signature that is distinct for the
 * 16 chunks of this map. */
static const struct { uint32_t sig; short ox, oz; } g_chunk_tab[16] = {
    { 0xf9e856deu,   0,   0 }, { 0xc9a2a4c9u,   0, 128 },
    { 0x812e10f0u, 128,   0 }, { 0x17944ea2u, 128, 128 },
    { 0x893be03au,   0, 256 }, { 0x3a92333eu,   0, 384 },
    { 0x7f9e2360u, 128, 256 }, { 0x0997a884u, 128, 384 },
    { 0x455aa7bau, 256,   0 }, { 0xf3966b8fu, 256, 128 },
    { 0xafb2bf26u, 384,   0 }, { 0xd35d1d51u, 384, 128 },
    { 0x69e1c9cbu, 256, 256 }, { 0x9c222a66u, 256, 384 },
    { 0x10b98245u, 384, 256 }, { 0xa2494a30u, 384, 384 },
};
static int chunkoff_on(void){
    static int v = -1;
    if (v < 0){ const char *e = ENVC("CHUNKOFF"); v = (e && *e && *e != '0') ? 1 : 0; }
    return v;
}
/* signature of the VB as the draw uses it: sum of the height dwords of the
 * vertices referenced by the shared index slice (0 when it cannot be read) */
static uint32_t chunkoff_sig(uint32_t vba, uint32_t iba, uint32_t isz,
                             uint32_t starti, uint32_t ni){
    if (!vba || !iba || !g_ss_stride || g_ss_stride < 8u) return 0u;
    if (!mem_is_committed(vba) || !mem_is_committed(iba)) return 0u;
    uint32_t s = 0u;
    for (uint32_t k = 0; k < ni; k++){
        uint32_t ia = iba + (starti + k) * isz;
        if (!mem_is_committed(ia + isz - 1u)) return 0u;
        uint32_t vi = (isz == 2u) ? MR16(ia) : MR32(ia);
        uint32_t o = vba + vi * g_ss_stride + 4u;
        if (!mem_is_committed(o + 3u)) return 0u;
        s += MR32(o);
    }
    return s;
}
static void chunkoff_pick(uint32_t vba, uint32_t iba, uint32_t isz,
                          uint32_t starti, uint32_t ni){
    g_chunk_ox = g_chunk_oz = 0.f;
    if (!chunkoff_on()) return;
    uint32_t s = chunkoff_sig(vba, iba, isz, starti, ni);
    if (!s) return;
    for (int i = 0; i < 16; i++)
        if (g_chunk_tab[i].sig == s){
            g_chunk_ox = (float)g_chunk_tab[i].ox;
            g_chunk_oz = (float)g_chunk_tab[i].oz;
            return;
        }
}

/* DrawIndexedPrimitive fast path: a static VB/IB is mirrored into the pool and
 * drawn indexed (see metal.m PERSISTENT VERTEX / INDEX POOL).  0 = not applicable,
 * the caller falls back to the index expansion path. */
static int dip_indexed(uint32_t pt, uint32_t basev, uint32_t starti, uint32_t ntri, uint32_t isz){
    int metal_mirror(uint32_t, uint32_t, const void *, uint32_t, unsigned, uint32_t *, uint32_t *);
    const uint8_t *metal_pool_cpu(void);
    static int off = -1;             /* NOIX=1: off (A/B measurement, safety) */
    if (off < 0){ const char *e = ENVC("NOIX"); off = (e && *e && *e != '0'); }
    if (off) return 0;
    if (pt != 4u || !g_gpuvs){ g_dip_ixfb[0]++; return 0; }         /* strip/fan: old path */
    uint32_t vb = g_ss_vb, ib = g_ib_obj, stride = g_ss_stride, so = g_ss_off;
    if (!mem_is_committed(vb+63) || !mem_is_committed(ib+63)){ g_dip_ixfb[1]++; return 0; }
    uint32_t vsz = MR32(vb+4), vba = MR32(vb+8), isb = MR32(ib+4), iba = MR32(ib+8);
    /* locked in the last 4 frames, so its contents may be changing: rather than
     * re-mirror every frame, take the old path (dynamic buffers always go there) */
    if ((uint32_t)g_present - MR32(vb+52) < 4u || (uint32_t)g_present - MR32(ib+52) < 4u){
        g_dip_ixfb[2]++; return 0; }
    uint32_t ni = ntri * 3u;
    if ((stride & 3u) || (so & 3u) || (int32_t)basev < 0 || !vba || !iba || !vsz || !isb ||
        (uint64_t)(starti + ni) * isz > isb ||
        !mem_is_committed(vba + vsz - 1u) || !mem_is_committed(iba + isb - 1u)){
        g_dip_ixfb[3]++; return 0; }
    /* A Metal index offset must be a multiple of 4; for an odd start with
     * 16-bit indices a second mirror of the IB, shifted by 2 bytes, is used
     * (key ib+2: com_alloc aligns to 16, so it collides with no other object).
     * Measured: without this 19% of DIP draws fell back to the old path. */
    uint32_t sh = ((starti * isz) & 3u) ? 2u : 0u;
    if (sh && isz != 2u){ g_dip_ixfb[3]++; return 0; }
    uint32_t voff, ioff, imax;
    if (!metal_mirror(vb, MR32(vb+48), g_mem + vba, vsz, 0, &voff, NULL) ||
        !metal_mirror(ib + sh, MR32(ib+48), g_mem + iba + sh, isb - sh, isz, &ioff, &imax)){
        g_dip_ixfb[4]++; return 0; }
    /* Bound: if the largest index of the whole IB fits this VB, no scan;
     * if not (one IB serves several VBs), scan the draw's range. */
    if ((uint64_t)so + ((uint64_t)basev + imax + 1u) * stride > vsz){
        const uint8_t *P = metal_pool_cpu() + ioff + (size_t)starti * isz - sh;
        uint32_t mx = 0;
        if (isz == 2u){ const uint16_t *x = (const uint16_t *)P; for (uint32_t k = 0; k < ni; k++) if (x[k] > mx) mx = x[k]; }
        else          { const uint32_t *x = (const uint32_t *)P; for (uint32_t k = 0; k < ni; k++) if (x[k] > mx) mx = x[k]; }
        if ((uint64_t)so + ((uint64_t)basev + mx + 1u) * stride > vsz){ g_dip_ixfb[5]++; return 0; }
    }
    /* geometry identity (HD ray tracing cache): same mirror + same range =
     * same geometry; when the generation changes, so does the identity */
    uint64_t gh = 1469598103934665603ull;
    uint32_t kv[9] = { vb, MR32(vb+48), ib, MR32(ib+48), starti, ni, basev, stride, so };
    for (int q = 0; q < 9; q++){ gh = (gh ^ kv[q]) * 1099511628211ull; gh ^= gh >> 29; }
    g_ix.n = ni; g_ix.vbo = voff + so; g_ix.ibo = ioff + starti * isz - sh; g_ix.isz = isz;
    g_ix.base = (int32_t)basev; g_ix.gh = gh | 1ull;
    g_draw_path = "dip_indexed";
    int ok = draw_up(4u, ni, 0u, stride);
    g_ix.n = 0;
    if (ok) g_dip_ix++;
    return ok;
}

/* ---- D3DX HLE stage 2: call recording and no-op check (dxrec.h) --------
 * D3DX's state assignment (sub_00669286) issues ~36 thousand device calls
 * per frame, and 96% of them rewrite the value the device already has.
 * Here we check whether the values a handler would write if the call were
 * made NOW equal the current state, by repeating the handler's own logic.
 * Only the 8 methods below are supported; any other device call
 * invalidates the record (nothing is skipped).                           */
#include "dxrec.h"
#define DXREC_DEPTH 8
static DxRec *g_dxrec[DXREC_DEPTH];
int    g_dxrec_depth = 0;
const char *dxrec_mid_name(int mid){ return (mid > 0 && mid < MID__count) ? g_midname[mid] : "?"; }
int dxrec_sb_recording(void){ return g_sb_rec != 0 || g_sb_replay != 0; }
void dxrec_begin(DxRec *r, int kind){
    int in_state = 0, same = 0;
    for (int i = 0; i < g_dxrec_depth && i < DXREC_DEPTH; i++){
        if (g_dxrec[i]->kind == DXREC_STATE) in_state = 1;
        if (g_dxrec[i]->kind == kind) same = 1;
    }
    if (in_state || (same && kind == DXREC_PASS))
        for (int i = 0; i < g_dxrec_depth && i < DXREC_DEPTH; i++) g_dxrec[i]->ok = 0;
    r->kind = (uint8_t)kind; r->ok = 1; r->ncall = 0; r->ndata = 0; r->allred = 1;
    if (g_dxrec_depth < DXREC_DEPTH) g_dxrec[g_dxrec_depth] = r; else r->ok = 0;
    g_dxrec_depth++;
}
void dxrec_append(const DxRec *src){
    int lim = g_dxrec_depth < DXREC_DEPTH ? g_dxrec_depth : DXREC_DEPTH;
    for (int i = 0; i < lim; i++){
        DxRec *r = g_dxrec[i];
        if (!r->ok) continue;
        if (!src->ok || r->ncall + src->ncall > r->maxcall
            || r->ndata + src->ndata > r->maxdata){ r->ok = 0; continue; }
        for (int k = 0; k < src->ncall; k++){
            DxCall *d = &r->call[r->ncall++];
            *d = src->call[k];
            d->doff = (uint16_t)(src->call[k].doff + r->ndata);
        }
        memcpy(r->data + r->ndata, src->data, src->ndata);
        r->ndata = (uint16_t)(r->ndata + src->ndata);
    }
}
void dxrec_end(void){ if (g_dxrec_depth > 0) g_dxrec_depth--; }

/* Number of bytes to copy/compare for the constant methods that take a data
 * pointer (same bounds as the handler's). */
static uint32_t dxrec_datalen(int mid, const uint32_t *a){
    if (MID(SetVertexShaderConstantF)){ uint32_t n = a[2]; if (a[0] >= 256u) return 0;
        if (a[0] + n > 256u) n = 256u - a[0]; return n*16u; }
    if (MID(SetPixelShaderConstantF)){ uint32_t n = a[2]; if (a[0] >= 32u) return 0;
        if (a[0] + n > 32u) n = 32u - a[0]; return n*16u; }
    return 0;
}
/* a[]: the arguments after this; d: constant data (dlen bytes). */
static int dxrec_call_redundant(int mid, const uint32_t *a, const uint8_t *d, uint32_t dlen){
    if (MID(SetRenderState))
        return a[0] >= 256u || (g_rs[a[0]] == a[1] && !g_rs_dirty);
    if (MID(SetSamplerState))
        return !(a[0] < 16u && a[1] < 20u) || g_smp_raw[a[0]][a[1]] == a[2];
    if (MID(SetTextureStageState))
        return !(a[0] < 8u && a[1] < 40u) || g_tss_raw[a[0]][a[1]] == a[2];
    if (MID(SetTexture)){
        uint32_t stg = a[0], to = a[1];
        if (stg >= 8u) return 1;
        uint32_t der = (to && mem_is_committed(to+28)) ? MR32(to+28) : 0;
        if (g_raw_tex[stg] != to) return 0;
        if (stg < 4u && g_tex_stage[stg] != der) return 0;
        if (stg == 0 && g_cur_tex != der) return 0;
        return 1;
    }
    if (MID(SetVertexShader)){
        uint32_t h = a[0];
        unsigned der = (h && mem_is_committed(h+15)) ? MR32(h+12) : 0;
        if (der >= MAXVS) der = 0;
        return g_raw_vs == h && g_cur_vs == der;
    }
    if (MID(SetPixelShader)){
        uint32_t h = a[0];
        int der = (h && mem_is_committed(h+15)) ? (int)MR32(h+12) : 0;
        return g_raw_ps == h && g_cur_ps_id == der;
    }
    if (MID(SetVertexShaderConstantF))
        return dlen == 0 || !memcmp(g_vsk.f[a[0]], d, dlen);
    if (MID(SetPixelShaderConstantF))
        return dlen == 0 || !memcmp(g_psc[a[0]], d, dlen);
    return 0;
}
/* D3DX native path (d3dx_hle.c, stage 4): would this device call be a no-op
 * if made NOW?  If so the caller skips it entirely (saves the guest dispatch
 * + com_call).  During state block recording/replay, an open dxrec record or
 * an FXTRACE frame the answer is NO: the call must really be made so it
 * lands in the record/trace.
 * kind: 1 SetRenderState(a0, a1), 2 SetTextureStageState(a0, a1, a2),
 *       3 SetSamplerState(a0, a1, a2), 4 SetTexture(a0, a1),
 *       5/6 Set{Vertex,Pixel}ShaderConstantF(a0, a1=data, a2), 7/8 Set{Vertex,Pixel}Shader(a0). */
int fxtr_now(void); extern int g_fxtr;
int dxn_skip(int kind, uint32_t a0, uint32_t a1, uint32_t a2){
    if (g_sb_rec || g_sb_replay || g_dxrec_depth) return 0;
    if (g_fxtr && fxtr_now()) return 0;
    uint32_t a[3] = { a0, a1, a2 };
    int mid = kind == 1 ? MID_SetRenderState : kind == 2 ? MID_SetTextureStageState
            : kind == 3 ? MID_SetSamplerState : kind == 4 ? MID_SetTexture
            : kind == 5 ? MID_SetVertexShaderConstantF : kind == 6 ? MID_SetPixelShaderConstantF
            : kind == 7 ? MID_SetVertexShader : kind == 8 ? MID_SetPixelShader : 0;
    if (!mid) return 0;
    if (kind == 5 || kind == 6){                 /* a1: guest data pointer */
        uint32_t dlen = dxrec_datalen(mid, a);
        if (!dlen) return 0;
        if (!a1 || !mem_is_committed(a1) || !mem_is_committed(a1 + dlen - 1u)) return 0;
        return dxrec_call_redundant(mid, a, g_mem + a1, dlen);
    }
    return dxrec_call_redundant(mid, a, NULL, 0);
}
static int dxrec_supported(int mid){
    return MID(SetRenderState) || MID(SetSamplerState) || MID(SetTextureStageState)
        || MID(SetTexture) || MID(SetVertexShader) || MID(SetPixelShader)
        || MID(SetVertexShaderConstantF) || MID(SetPixelShaderConstantF);
}
/* From com_call, BEFORE the handler: append to every open record. */
static void dxrec_note(CPU *c, int iface, int mid, int nargs){
    /* Reference count calls that are no-ops for us (texture AddRef/Release) do not spoil the record. */
    if ((MID(AddRef) || MID(Release)) && iface != IF_STATEBLOCK
        && iface != IF_DS && iface != IF_DSBUF) return;
    int okc = iface == IF_DEV && dxrec_supported(mid) && !dxrec_sb_recording()
              && nargs >= 2;
    uint32_t a[3] = { 0, 0, 0 };
    for (int i = 0; i < 3 && i + 1 < nargs; i++) a[i] = A(c, i+1);
    uint32_t dlen = okc ? dxrec_datalen(mid, a) : 0;
    const uint8_t *dp = NULL;
    if (dlen){
        uint32_t pd = a[1];
        if (!pd || !mem_is_committed(pd) || !mem_is_committed(pd+dlen-1u)) okc = 0;
        else dp = g_mem + pd;
    }
    int red = okc && dxrec_call_redundant(mid, a, dp, dlen);
    int lim = g_dxrec_depth < DXREC_DEPTH ? g_dxrec_depth : DXREC_DEPTH;
    for (int i = 0; i < lim; i++){
        DxRec *r = g_dxrec[i];
        if (!r->ok) continue;
        if (!okc || r->ncall >= r->maxcall || r->ndata + dlen > r->maxdata){ r->ok = 0; continue; }
        DxCall *k = &r->call[r->ncall++];
        k->mid = (int16_t)mid; k->a[0] = a[0]; k->a[1] = a[1]; k->a[2] = a[2];
        k->doff = r->ndata; k->dlen = (uint16_t)dlen; k->red = (uint8_t)red;
        if (dlen){ memcpy(r->data + r->ndata, dp, dlen); r->ndata += dlen; }
        if (!red) r->allred = 0;
    }
}
int dxrec_redundant(const DxRec *r){
    if (!r->ok || dxrec_sb_recording()) return 0;
    for (int i = 0; i < r->ncall; i++){
        const DxCall *k = &r->call[i];
        if (!dxrec_call_redundant(k->mid, k->a, r->data + k->doff, k->dlen)) return 0;
    }
    return 1;
}

/* COMSTAT=<frame>: IDirect3DDevice9 method counts, whether they came from
 * INSIDE or OUTSIDE D3DX BeginPass / CommitChanges, and the REDUNDANT share
 * (same as the device's last value).  For D3DX HLE stage 2; use together
 * with D3DXSTAT (that wrapper keeps the BeginPass depth). */
extern int g_dx_in_pass;
static int g_cs_on = -1; static long g_cs_from = 0, g_cs_f0 = -1;
static uint64_t cs_n[MID__count][2], cs_red[MID__count][2];
typedef struct { uint32_t k0, k1; uint64_t v; } CsSlot;
#define CS_CAP (1u<<15)
static CsSlot *cs_tab;
static void comstat(CPU *c, int mid, int nargs){
    long metal_frames(void);
    long f = metal_frames();
    if (f < g_cs_from || mid <= 0) return;
    if (g_cs_f0 < 0) g_cs_f0 = f;
    if (!cs_tab) cs_tab = calloc(CS_CAP, sizeof *cs_tab);
    int in = g_dx_in_pass > 0;
    cs_n[mid][in]++;
    const char *nm = g_midname[mid];
    if (nm[0] != 'S' || nm[1] != 'e' || nm[2] != 't') return;
    int nkey = (MID(SetSamplerState) || MID(SetTextureStageState)) ? 2 : (nargs >= 3 ? 1 : 0);
    uint32_t k1 = 0; for (int i = 0; i < nkey; i++) k1 = k1*0x10001u + A(c, 1+i);
    uint64_t v = 0xcbf29ce484222325ull;
    for (int i = 1 + nkey; i < nargs; i++){ v ^= A(c,i); v *= 0x100000001b3ull; }
    uint32_t dp = 0, db = 0;
    if (MID(SetVertexShaderConstantF) || MID(SetPixelShaderConstantF)
        || MID(SetVertexShaderConstantI)){ dp = A(c,2); db = A(c,3)*16u; }
    else if (MID(SetTransform) || MID(SetMaterial)){ dp = A(c, nargs-1); db = 64u; }
    if (dp && db <= 4096u && mem_is_committed(dp) && mem_is_committed(dp+db-1u))
        for (uint32_t i = 0; i < db; i++){ v ^= MR8(dp+i); v *= 0x100000001b3ull; }
    uint32_t h = ((uint32_t)mid * 0x9E3779B1u) ^ (k1 * 0x85EBCA77u);
    for (uint32_t j = 0; j < CS_CAP; j++){
        CsSlot *t = &cs_tab[(h + j) & (CS_CAP-1)];
        if (t->k0 == 0){ t->k0 = (uint32_t)mid; t->k1 = k1; t->v = v; return; }
        if (t->k0 == (uint32_t)mid && t->k1 == k1){
            if (t->v == v) cs_red[mid][in]++;
            t->v = v; return; }
    }
}
void comstat_report(void){
    if (g_cs_f0 < 0) return;
    long metal_frames(void);
    double fr = (double)(metal_frames() - g_cs_f0); if (fr < 1) fr = 1;
    fprintf(stderr, "\n=== COMSTAT (%.0f frames): IDirect3DDevice9 calls/frame ===\n", fr);
    fprintf(stderr, "  %-28s %10s %10s %9s %10s %9s\n", "method", "BeginPass", "redundant",
            "", "outside", "redundant");
    for (int pass = 0; pass < 40; pass++){
        int best = -1; uint64_t bv = 0;
        for (int i = 1; i < MID__count; i++){
            uint64_t t = cs_n[i][0] + cs_n[i][1];
            if (t > bv){ bv = t; best = i; } }
        if (best < 0 || bv < (uint64_t)fr) break;
        int i = best;
        fprintf(stderr, "  %-28s %10.1f %9.1f%% %9s %10.1f %8.1f%%\n", g_midname[i],
            cs_n[i][1]/fr, cs_n[i][1] ? 100.0*cs_red[i][1]/cs_n[i][1] : 0.0, "",
            cs_n[i][0]/fr, cs_n[i][0] ? 100.0*cs_red[i][0]/cs_n[i][0] : 0.0);
        cs_n[i][0] = cs_n[i][1] = 0;
    }
}

/* FXTRACE=<frame>[,<frame>...]: in those frames print every device call
 * (arguments, constant/matrix data) and the effect method markers from
 * d3dx_hle.c, in order.  Behaviour reference so the native ID3DXEffect
 * produces the same device state as D3DX (D3DX HLE stage 4). */
int g_fxtr = 0;
static uint32_t g_fxtr_fr[8]; static int g_fxtr_nf;
__attribute__((constructor)) static void fxtr_init(void){
    const char *e = getenv("FXTRACE");
    for (; e && *e && g_fxtr_nf < 8; ){
        g_fxtr_fr[g_fxtr_nf++] = (uint32_t)strtoul(e, (char**)&e, 10);
        if (*e == ',') e++; else break;
    }
    g_fxtr = g_fxtr_nf > 0;
}
int fxtr_now(void){
    for (int i = 0; i < g_fxtr_nf; i++) if (g_fxtr_fr[i] == g_present_no) return 1;
    return 0;
}
static void fxtr_floats(uint32_t p, uint32_t n){
    for (uint32_t i = 0; i < n; i++){
        float f; uint32_t u = (p && mem_is_committed(p+4u*i)) ? MR32(p+4u*i) : 0u;
        memcpy(&f, &u, 4); fprintf(stderr, "%s%g", (i&3) ? "," : (i ? " | " : " "), f);
    }
}
static void fxtr_dev(CPU *c, int iface, int mid, int nargs, const char *nm){
    if (iface != IF_DEV){
        if (iface == IF_STATEBLOCK || ((MID(AddRef) || MID(Release)) && iface == IF_TEX))
            fprintf(stderr, "D  [%d]%s %08x\n", iface, nm, A(c,0));
        return;
    }
    fprintf(stderr, "D  %s", nm);
    for (int i = 1; i < nargs && i < 7; i++) fprintf(stderr, " %x", A(c,i));
    if (MID(SetVertexShaderConstantF) || MID(SetPixelShaderConstantF)) fxtr_floats(A(c,2), A(c,3)*4u);
    else if (MID(SetTransform)) fxtr_floats(A(c,2), 16u);
    fprintf(stderr, "\n");
}

/* --- BFH_SVCLOG: WHO asks the service locator for WHAT --------------------
 * The renderer's initDll() asks the exe's IRdxServiceLocator (slot 0x48) for
 * a fixed list of named singletons; this runtime answers every one of them
 * with an IRdxServiceStub whose methods all return 0.  When the boot dies
 * inside a stub slot the diagnosis needs the pair (service name, slot), not
 * just "last COM=s14": the request is logged here and the object handed back
 * is remembered, so a later stub call can be attributed to its service.
 * Everything below is one cached getenv when BFH_SVCLOG is unset (zero work
 * on the hot path) and a side table -- guest memory is never touched, so the
 * semantics of the HLE do not change when the log is on. */
static int svclog_on(void){
    static int v = -1;
    if (v < 0) v = ENVC("BFH_SVCLOG") ? 1 : 0;
    return v;
}
#define SVC_REG_MAX 64
static struct { uint32_t obj; char name[48]; } g_svc_reg[SVC_REG_MAX];
static int g_svc_reg_n = 0;
static const char *svc_obj_lookup(uint32_t obj){
    if (!obj) return 0;
    for (int i = g_svc_reg_n - 1; i >= 0; i--)
        if (g_svc_reg[i].obj == obj) return g_svc_reg[i].name;
    return 0;
}
/* A printable run at `from` (0 when it is not text). */
static int svc_text_at(uint32_t from, char *out, size_t on){
    out[0] = 0;
    if (from < 0x1000u || !mem_is_committed(from)) return 0;
    int j = 0;
    for (; j < (int)on - 1; j++){
        if (!mem_is_committed(from + (uint32_t)j)) break;
        uint8_t ch = MR8(from + (uint32_t)j);
        if (!ch) break;
        if (ch < 32 || ch >= 127) return 0;
        out[j] = (char)ch;
    }
    out[j] = 0;
    return j;
}
typedef struct { uint32_t sz, cap, src; int bx_off; } SvcStr;
/* One std::string layout: _Bx at o+bx_off (16 bytes inline), _Mysize and
 * _Myres at the given offsets.  Returns 2 when the text length matches
 * _Mysize, 1 when only the buffer is text, 0 when the layout does not fit. */
static int svc_str_layout(uint32_t o, int bx_off, int sz_off, int cap_off,
                          char *out, size_t on, SvcStr *r){
    if (o < 0x1000u || !mem_is_committed(o) || !mem_is_committed(o + (uint32_t)cap_off + 3u))
        return 0;
    uint32_t sz = MR32(o + (uint32_t)sz_off), cap = MR32(o + (uint32_t)cap_off);
    if (cap > 0x400u || sz > cap) return 0;             /* not a string object */
    uint32_t src = (cap <= 15u) ? o + (uint32_t)bx_off : MR32(o + (uint32_t)bx_off);
    int n = svc_text_at(src, out, on);
    if (!n) return 0;
    if (r){ r->sz = sz; r->cap = cap; r->src = src; r->bx_off = bx_off; }
    return (n == (int)sz) ? 2 : 1;
}
/* GetService(const std::string&): the object the renderer passes is an
 * MSVCP90 string, but in this build it arrives 4 bytes into its own frame
 * slot -- measured (BFH_SVCLOG=1, initDll): the text sits at a0+4, _Mysize at
 * a0+20, _Myres at a0+24, while the plain layout (0/16/20) holds the frame's
 * leftovers.  Both layouts are scored, so either shape resolves. */
static int svc_str_obj(uint32_t o, char *out, size_t on, SvcStr *res){
    char ta[64], tb[64]; SvcStr ra, rb;
    int sa = svc_str_layout(o, 0, 16, 20, ta, sizeof ta, &ra);
    int sb = svc_str_layout(o, 4, 20, 24, tb, sizeof tb, &rb);
    if (sb > sa){ snprintf(out, on, "%s", tb); if (res) *res = rb; return sb; }
    if (sa)     { snprintf(out, on, "%s", ta); if (res) *res = ra; return sa; }
    out[0] = 0;
    return 0;
}
/* The real ABI is thiscall GetService(const std::string&), but the bridge
 * layout makes the argument index depend on the lift, so probe every slot
 * that gets used here and keep the best-scoring name. */
static int svc_name_from_args(CPU *c, char *out, size_t on, SvcStr *res){
    uint32_t cand[4]; int nc = 0, best = 0;
    cand[nc++] = A(c,0); cand[nc++] = c->ecx; cand[nc++] = A(c,1); cand[nc++] = A(c,2);
    out[0] = 0;
    for (int i = 0; i < nc; i++){
        char tmp[64]; SvcStr rs;
        if (i && cand[i] == cand[i-1]) continue;
        int s = svc_str_obj(cand[i], tmp, sizeof tmp, &rs);
        if (s > best){ best = s; snprintf(out, on, "%s", tmp); if (res) *res = rs; }
    }
    for (int i = 0; i < nc && !best; i++){        /* plain char* (older ABI) */
        char tmp[64];
        if (cand[i] > 0x1000u && svc_text_at(cand[i], tmp, sizeof tmp) >= 2){
            snprintf(out, on, "%s", tmp);
            if (res){ res->sz = res->cap = 0; res->src = cand[i]; res->bx_off = -1; }
            best = 1;
        }
    }
    return best;
}

/* ID3DXLine (d3dx9_29) method dispatch by vtable slot (M_D3DXLINE, com.c's
 * g_if).  The renderer's init sets antialias and GL-lines and never draws a
 * line of its own, so the drawing slots are accepted no-ops; what matters is
 * that com_call pops exactly the arguments the real object's `ret 8` pops.
 * Return values that the caller can read back (GetDevice / GetWidth /
 * GetAntialias / GetGLLines) answer from the object's own fields. */
static uint32_t line_call(CPU *c, unsigned m){
    uint32_t o = A(c,0), a1 = A(c,1);
    switch (m){
    case 3:  if (a1){ mem_commit(a1,4); MR32(a1) = MR32(o+8u); } return 0;  /* GetDevice    */
    case 11: MR32(o+0x2cu) = a1; return 0;                                  /* SetWidth     */
    case 12: return MR32(o+0x2cu);                                          /* GetWidth     */
    case 13: MR8(o+0x30u) = (uint8_t)a1; return 0;                          /* SetAntialias */
    case 14: return (uint32_t)MR8(o+0x30u);                                 /* GetAntialias */
    case 15: MR8(o+0x34u) = (uint8_t)a1; return 0;                          /* SetGLLines   */
    case 16: return (uint32_t)MR8(o+0x34u);                                 /* GetGLLines   */
    default: return 0;   /* Begin/Draw/DrawTransform/SetPattern/OnLost·Reset: accepted */
    }
}

/* ID3DXFont (d3dx9_29) method dispatch by vtable slot (M_D3DXFONT).  Slot
 * numbers, order and argument counts are the real object's (measured from
 * d3dx9_29.dll's table at 0x401650 and from each body's `ret N`, see
 * d3d9_tables.h).  Every method that the renderer can read back answers from
 * the object's own description; nothing here submits geometry. */
static uint32_t font_call(CPU *c, unsigned m){
    uint32_t o = A(c,0);
    switch (m){
    /* --- 3 GetDevice(IDirect3DDevice9 **ppDevice) --- */
    case 3: {
        uint32_t pp = A(c,1);
        if (!pp) return 0x8876086cu;                       /* D3DERR_INVALIDCALL */
        mem_commit(pp,4); MR32(pp) = MR32(o+0x04u);
        return 0; }
    /* --- 4 GetDescA / 5 GetDescW(D3DXFONT_DESC*) ---------------------------
     * D3DXFONT_DESCA is the nine DWORDs we stored at obj+8 (Height, Width,
     * Weight, MipLevels, Italic, CharSet, OutputPrecision, Quality,
     * PitchAndFamily) followed by FaceName[32] at obj+0x2c. */
    case 4: case 5: {
        uint32_t d = A(c,1); int wide = (m == 5);
        if (!d) return 0x8876086cu;
        mem_commit(d, wide ? 0x64u : 0x44u);
        for (unsigned i = 0; i < 9u; i++) MR32(d + 4u*i) = MR32(o + 0x08u + 4u*i);
        for (unsigned k = 0; k < 32u; k++){
            uint32_t ch = MR8(o + 0x2cu + k);
            if (wide) MR16(d + 0x24u + 2u*k) = ch; else MR8(d + 0x24u + k) = (uint8_t)ch;
        }
        return 0; }
    /* --- 6/7 GetTextMetricsA/W --------------------------------------------
     * TEXTMETRICA: 11 LONGs then 9 BYTEs.  The renderer measures its text with
     * this or with DrawTextA/DT_CALCRECT; both have to agree, so the same
     * numbers are derived from the same description here. */
    case 6: case 7: {
        uint32_t t = A(c,1); int wide = (m == 7);
        if (!t) return 0;
        uint32_t h = ft_h(o), asc = (h * 4u) / 5u, ave = ft_ave(o);
        mem_commit(t, wide ? 0x70u : 0x38u);
        struct { uint32_t v; } L[11] = {{h},{asc},{h - asc},{0},{0},
                                       {ave},{ave},{MR32(o+0x10u)},{0},{96},{96}};
        for (unsigned i = 0; i < 11u; i++) MR32(t + 4u*i) = L[i].v;
        /* TEXTMETRICA's trailing BYTEs (offset 0x2c); TEXTMETRICW is all
         * 16-bit/32-bit fields, so only the A variant has them. */
        if (!wide){
            uint8_t tail[12] = { 32, 255, 31, 32, (uint8_t)(MR32(o+0x14u) ? 1 : 0),
                                 0, 0, (uint8_t)MR32(o+0x28u), (uint8_t)MR32(o+0x1cu) };
            for (unsigned i = 0; i < 12u; i++) MR8(t + 0x2cu + i) = tail[i];
        }
        return 1; }
    /* --- 8 GetDC: no GDI device context exists in this runtime ------------ */
    case 8: {
        static int said = 0;
        if (!said++) fprintf(stderr, "[font] GetDC -> 0 (no GDI DC in this runtime)\n");
        return 0; }
    /* --- 9 GetGlyphData(Glyph, ppTexture, pBlackBox, pCellInc) ------------
     * The glyph atlas is one texture object per font, built on the first call:
     * a real IF_TEX (so LockRect/GetLevelDesc work) with no pixels decoded --
     * the renderer may fill the cells itself, and if it only samples them the
     * texture is blank, not invalid. */
    case 9: {
        uint32_t pp = A(c,2), bb = A(c,3), inc = A(c,4);
        uint32_t t = MR32(o + 0x4cu);
        if (!t){
            uint32_t cell = ft_h(o);
            t = com_d3dxtex_from_mem(MR32(o + 0x04u), 256u, 256u, 1u, 21u /* A8R8G8B8 */,
                                     0, 0u, 4u /* D3DXIFF_DDS: no decode attempted */);
            MR32(o + 0x4cu) = t;
            fprintf(stderr, "[font] glyph atlas: IDirect3DTexture9 0x%08x 256x256 A8R8G8B8 (cell %u)\n",
                    t, cell);
        }
        if (pp){ mem_commit(pp,4); MR32(pp) = t; }
        if (bb){ mem_commit(bb,16); MR32(bb) = 0; MR32(bb+4) = 0;
                 MR32(bb+8) = ft_h(o); MR32(bb+12) = ft_h(o); }
        if (inc){ mem_commit(inc,8); MR32(inc) = ft_ave(o); MR32(inc+4) = 0; }
        return t ? 0 : 0x8007000eu; }
    /* --- 10..13 PreloadCharacters / PreloadGlyphs / PreloadTextA/W ------- */
    case 10: case 11: case 12: case 13:
        return 0;
    /* --- 14/15 DrawTextA/W(pSprite, pString, Count, pRect, Format, Color) --
     * Measured text, not drawn text: the quad submission is the renderer's
     * job (card C).  DT_CALCRECT (0x400) writes the computed box, which is
     * what a layout pass reads back before it builds the geometry. */
    case 14: case 15: {
        uint32_t str = A(c,2); int count = (int)A(c,3);
        uint32_t rect = A(c,4), fmt = A(c,5);
        int wide = (m == 15);
        uint32_t h = ft_h(o), ave = ft_ave(o);
        uint32_t maxlen = 0, cur = 0, lines = 0;
        if (str && mem_is_committed(str)){
            for (int i = 0; (count < 0 || i < count); i++){
                uint32_t ch = wide ? MR16(str + 2u*(uint32_t)i) : MR8(str + (uint32_t)i);
                if (!ch) break;
                if (ch == '\n' || ch == '\r'){ if (ch == '\n' || !wide) { if (cur > maxlen) maxlen = cur; cur = 0; lines++; } continue; }
                cur++;
            }
            if (cur > maxlen) maxlen = cur;
            lines++; if (!lines) lines = 1;
        } else lines = 0;
        uint32_t w = maxlen * ave, hh = lines * h;
        if (rect && (fmt & 0x400u) && lines){                  /* DT_CALCRECT */
            mem_commit(rect,16);
            MR32(rect + 8u) = MR32(rect) + w;
            MR32(rect + 12u) = MR32(rect + 4u) + hh;
        }
        { static unsigned n = 0;
          if (n < 120u || !(n % 500u)){
              char tmp[40]; unsigned k = 0;
              if (str && mem_is_committed(str))
                  for (; k < sizeof tmp - 1u && (count < 0 || (int)k < count); k++){
                      uint32_t ch = wide ? MR16(str + 2u*k) : MR8(str + k);
                      if (!ch) break;
                      tmp[k] = (ch >= 32 && ch < 127) ? (char)ch : '.';
                  }
              tmp[k] = 0;
              fprintf(stderr, "[font] DrawText%c #%u \"%s\" n=%d fmt=0x%x rect=(%d,%d,%d,%d)"
                              " -> h=%u w=%u lines=%u\n",
                      wide ? 'W' : 'A', n, tmp, count, fmt,
                      rect ? (int)MR32(rect) : 0, rect ? (int)MR32(rect+4) : 0,
                      rect ? (int)MR32(rect+8) : 0, rect ? (int)MR32(rect+12) : 0,
                      hh, w, lines);
              n++; }
        }
        return hh; }
    /* --- 16/17 OnLostDevice / OnResetDevice ------------------------------ */
    case 16: case 17: return 0;
    default: return 0;
    }
}

/* ID3DXMesh (d3dx9_29, card t_7ed88b2a): method dispatch by vtable slot on the
 * table above (M_D3DXMESH, measured from the DLL's 0x405950).  RendDX9 creates
 * the three procedural primitives, asks for a CloneMeshFVF(0x660, XYZ, dev,
 * &clone) and then keeps ONLY the clone's vertex buffer (slot 13), index
 * buffer (14) and the counts (4/5) -- those two buffers are what the world
 * draw path binds, so the mesh has to own REAL buffers, not stubs. */
static uint32_t mesh_call(CPU *c, unsigned m){
    uint32_t o = A(c,0), a1 = A(c,1);
    switch (m){
    case 0: {                                   /* QueryInterface */
        uint32_t pp = A(c,2);
        if (pp){ mem_commit(pp,4); MR32(pp) = o; }
        return 0; }
    case 1: return 2;                            /* AddRef  */
    case 2: return 1;                            /* Release (CF_DEVICE: kept) */
    case 3: {                                    /* DrawSubset(AttribId) */
        /* nothing calls it in this build (the renderer binds the buffers
         * itself); keep it correct instead of silent. */
        static int said = 0;
        if (!said++){
            fprintf(stderr, "[d3dx] ID3DXMesh #%u DrawSubset(%u): the renderer binds"
                            " VB 0x%08x / IB 0x%08x directly\n",
                    MESH_ID(o), a1, MESH_VB(o), MESH_IB(o)); }
        return 0; }
    case 4:  return MESH_NF(o);                  /* GetNumFaces      */
    case 5:  return MESH_NV(o);                  /* GetNumVertices   */
    case 6:  return MESH_FVF(o);                 /* GetFVF           */
    case 7: {                                    /* GetDeclaration(D3DVERTEXELEMENT9*) */
        uint32_t d = a1, fvf = MESH_FVF(o);
        if (!d) return 0x8876086cu;
        mem_commit(d, 8u * 8u);
        uint32_t k = 0, off = 0;
        static const uint8_t TY[4] = { 2,2,2,1 };   /* FLOAT3 ... (usage order) */
        (void)TY;
        if (fvf & 0x002u){ MR16(d+8u*k)=0; MR16(d+8u*k+2)=(uint16_t)off; MR8(d+8u*k+4)=2; MR8(d+8u*k+5)=0; MR8(d+8u*k+6)=0; MR8(d+8u*k+7)=0; off+=12u; k++; }
        if (fvf & 0x010u){ MR16(d+8u*k)=0; MR16(d+8u*k+2)=(uint16_t)off; MR8(d+8u*k+4)=2; MR8(d+8u*k+5)=0; MR8(d+8u*k+6)=3; MR8(d+8u*k+7)=0; off+=12u; k++; }
        if (fvf & 0x040u){ MR16(d+8u*k)=0; MR16(d+8u*k+2)=(uint16_t)off; MR8(d+8u*k+4)=4; MR8(d+8u*k+5)=0; MR8(d+8u*k+6)=10; MR8(d+8u*k+7)=0; off+=4u; k++; }
        if (fvf & 0x080u){ MR16(d+8u*k)=0; MR16(d+8u*k+2)=(uint16_t)off; MR8(d+8u*k+4)=4; MR8(d+8u*k+5)=0; MR8(d+8u*k+6)=11; MR8(d+8u*k+7)=0; off+=4u; k++; }
        if (fvf & 0x100u){
            uint32_t t = (fvf >> 8) & 0x0fu, q;
            if (!t) t = 1u;
            for (q = 0; q < t && k < 7u; q++, k++){
                MR16(d+8u*k)=0; MR16(d+8u*k+2)=(uint16_t)off;
                MR8(d+8u*k+4)=1; MR8(d+8u*k+5)=0; MR8(d+8u*k+6)=5; MR8(d+8u*k+7)=(uint8_t)q;
                off += 8u;
            }
        }
        /* D3DDECL_END(): Stream=0xFF, Type=17 (UNUSED) */
        MR16(d+8u*k)=0xffu; MR16(d+8u*k+2)=0; MR8(d+8u*k+4)=17u;
        MR8(d+8u*k+5)=0; MR8(d+8u*k+6)=0; MR8(d+8u*k+7)=0;
        return 0; }
    case 8:  return MESH_STRIDE(o);              /* GetNumBytesPerVertex */
    case 9:  return MESH_OPT(o);                 /* GetOptions           */
    case 10: {                                   /* GetDevice(ppDevice)  */
        uint32_t pp = a1;
        if (!pp) return 0x8876086cu;
        mem_commit(pp,4); MR32(pp) = MESH_DEV(o);
        return 0; }
    case 11: {                                   /* CloneMeshFVF(Options,FVF,dev,ppClone) */
        uint32_t fvf = A(c,2), pp = A(c,4), clone;
        if (!pp) return 0x8876086cu;
        clone = mesh_clone(o, fvf, a1);
        mem_commit(pp,4); MR32(pp) = clone;
        return clone ? 0 : 0x8007000eu; }
    case 12: {                                   /* CloneMesh(Options,pDecl,dev,ppClone) */
        /* the renderer uses CloneMeshFVF; derive an FVF from the declaration
         * when one is given (POSITION FLOAT3 -> XYZ, +NORMAL, +TEXCOORD0). */
        uint32_t d = a1, pp = A(c,4), fvf = MESH_FVF(o);
        if (d && mem_is_committed(d + 8u*7u)){
            uint32_t k, f = 0;
            for (k = 0; k < 8u; k++){
                uint32_t e = d + 8u*k, ty = MR8(e+4), us = MR8(e+6);
                if (MR8(e) == 0xffu && ty == 17u) break;
                if (us == 0 && ty == 2) f |= 0x002u;              /* POSITION  */
                else if (us == 3 && ty == 2) f |= 0x010u;         /* NORMAL    */
                else if (us == 10 && ty == 4) f |= 0x040u;        /* COLOR     */
                else if (us == 5 && ty == 1) f |= 0x100u;         /* TEXCOORD0 */
            }
            if (f) fvf = f;
        }
        if (!pp) return 0x8876086cu;
        { uint32_t clone = mesh_clone(o, fvf, A(c,1));
          mem_commit(pp,4); MR32(pp) = clone;
          return clone ? 0 : 0x8007000eu; } }
    case 13: {                                   /* GetVertexBuffer(ppVB) */
        uint32_t pp = a1;
        if (!pp) return 0x8876086cu;
        mem_commit(pp,4); MR32(pp) = MESH_VB(o);
        return 0; }
    case 14: {                                   /* GetIndexBuffer(ppIB)  */
        uint32_t pp = a1;
        if (!pp) return 0x8876086cu;
        mem_commit(pp,4); MR32(pp) = MESH_IB(o);
        return 0; }
    case 15: case 17: {                          /* LockVertexBuffer/LockIndexBuffer */
        uint32_t pp = A(c,2), buf = (m == 15) ? MESH_VB(o) : MESH_IB(o);
        if (!pp) return 0x8876086cu;
        mem_commit(pp,4); MR32(pp) = buf ? MR32(buf + 8u) : 0u;
        if (mesh_dbg())
            fprintf(stderr, "[d3dx] ID3DXMesh #%u %s(flags=0x%x) -> 0x%08x\n",
                    MESH_ID(o), (m == 15) ? "LockVertexBuffer" : "LockIndexBuffer",
                    a1, buf ? MR32(buf + 8u) : 0u);
        return 0; }
    case 16: case 18: {                          /* UnlockVertex/IndexBuffer */
        uint32_t buf = (m == 16) ? MESH_VB(o) : MESH_IB(o);
        if (buf){ MR32(buf + 48u) = buf_serial(); MR32(buf + 52u) = 0u; }
        return 0; }
    default: return 0;
    }
}

/* MESHDBG=2 (card t_7ed88b2a): one line per mesh method the renderer calls.
 * The mesh object only matters if the engine asks it things, so this prints the
 * call and the answer; MESHDBG=1 stays quiet (the creation summary is what the
 * gate reads), MESHDBG unset prints the creation/clone summary. */
static uint32_t mesh_call_log(CPU *c, unsigned m){
    uint32_t o = A(c,0), arg = A(c,1), r = mesh_call(c, m);
    if (mesh_dbg2() && (m == 3 || m == 4 || m == 5 || m == 11 || m == 12 ||
                        m == 13 || m == 14 || m == 16 || m == 18)){
        static const char *nm[] = { "QueryInterface","AddRef","Release","DrawSubset",
            "GetNumFaces","GetNumVertices","GetFVF","GetDeclaration","GetNumBytesPerVertex",
            "GetOptions","GetDevice","CloneMeshFVF","CloneMesh","GetVertexBuffer",
            "GetIndexBuffer","LockVertexBuffer","UnlockVertexBuffer","LockIndexBuffer",
            "UnlockIndexBuffer", "m19","m20","m21","m22","m23","LockAttributeBuffer",
            "UnlockAttributeBuffer","Optimize","OptimizeInplace","SetAttributeTable","m29" };
        fprintf(stderr, "[d3dx] ID3DXMesh #%u %s(0x%08x) -> 0x%08x\n",
                MESH_ID(o), m < 30u ? nm[m] : "?", arg, r);
    }
    return r;
}

/* The single path a texture takes into the device state, shared by
 * IDirect3DDevice9::SetTexture and by the effect pass state (declared at the
 * top of this file).  `site` is the guest return address of the call that
 * caused the bind; `from_fx` names the effect when the bind comes from a pass,
 * so the log always says WHERE a bind came from. */
static void dev_bind_texture(uint32_t stage, uint32_t tex, uint32_t site,
                             uint32_t from_fx, const char *pname){
    uint32_t stg = stage, to = tex;
    if (envlist_has(ENVC("TEXLOG"), (long)g_present_no))
        fprintf(stderr, "  [texlog] SetTexture stage=%u obj=0x%08x tid=%u site=0x%08x fx=%u p=%s\n",
                stage, tex, (tex && mem_is_committed(tex + 31)) ? MR32(tex + 28) : 0u,
                site, from_fx, pname ? pname : "-");
    if (ENVC("CUBELOG") && to && is_cube_tex(to)){
        static unsigned n2 = 0;
        if (n2 < 8){ n2++;
            fprintf(stderr,"  [cube] SetTexture stage=%u tex=0x%08x vs=%u\n",
                    stg, to, g_cur_vs); }
    }
    if (stg < 8u){ g_raw_tex[stg] = to; bind_set(&g_bind_tex[stg], to); }
    if (stg < 4u)
        g_tex_stage[stg] = (to && mem_is_committed(to+28)) ? MR32(to+28) : 0;
    if (stg == 0){
        static unsigned stlog = 0, szero = 0;
        uint32_t metal = (to && mem_is_committed(to+28)) ? MR32(to+28) : 0u;
        if (!to) szero++;
        if (to && stlog < 8){ stlog++;
            fprintf(stderr, "  [SetTexture] NON-ZERO #%u stage=%u tex=0x%08x metal=%u"
                            " from 0x%08x fx=0x%08x%s%s\n",
                    stlog, stg, to, metal, site, from_fx,
                    from_fx ? " param=" : "", from_fx ? pname : ""); }
        else if (!to && szero == 1){
            fprintf(stderr, "  [SetTexture] stage=%u tex=0x%08x metal=%u from 0x%08x fx=0x%08x\n",
                    stg, to, metal, site, from_fx); }
        g_cur_tex = metal;
        if (!to) g_st_null++;
        else if (!metal){ g_st_zero++;
            static int sd = 0;
            if (sd < 4 && mem_is_committed(to+31)){ sd++;
                uint32_t vt = MR32(to);
                uint32_t mg = (vt && mem_is_committed(vt)) ? MR32(vt) : 0;
                fprintf(stderr,"  [SetTexture] object=%08x vtable=%08x first-entry=%08x"
                        " -> interface=%u  fields: +4=%u +8=%u +14=%u(fmt) +18=%u +1c=%u\n",
                        to, vt, mg, (mg>>16)&0x1FFFu,
                        MR32(to+4), MR32(to+8), MR32(to+0x14),
                        MR32(to+0x18), MR32(to+0x1c));
            }
        } else g_st_ok++;
    } else g_st_other++;
}

/* card F4 (t_6d5775f1): the game's clock per FRAME.
 *
 * These two knobs used to live only in IDirect3DDevice9::Present -- a path BFH
 * never takes (it presents through its additional swap chain), so they could
 * never take effect in this build and the front end's tick stayed frozen.
 * They are now the frame clock of whichever presenter fires, called once per
 * frame from both.  FETICK advances the front-end tick [0x8651a8] by one per
 * frame; FIXFRAMETIME sets the target frame time [0x865558], which the game
 * never initialises (its setter sub_00576cb0 is never called), leaving the
 * frame delta at 1/1800 s. */
static void com_frame_tick(void){
    if (ENVC("FETICK") && mem_is_committed(0x008651a8u))
        MR32(0x008651a8u) = MR32(0x008651a8u) + 1u;
    { const char *ff = ENVC("FIXFRAMETIME");
      static int done_ft = 0;
      if (ff && *ff && ff[0] != '0' && !done_ft && g_present_no >= 2u){
          done_ft = 1;
          float v = (float)atof(ff);
          /* "1" / "on" / "auto" mean "use whatever the game itself declares",
           * not one second per frame: a frame time at or above 0.5 s can only
           * be a flag.  And the declared default has to be READ, not assumed:
           * [0x7fb710] is only 1/120 in the NFSU2 tree -- in BFH it holds
           * something else (measured: -1.5e23), so an insane default is
           * refused instead of being written into the frame clock. */
          float def = mem_is_committed(0x007fb710u) ? MRF32(0x007fb710u) : 0.f;
          if (!(def > 0.f) || def >= 0.5f) def = 1.f/120.f;
          if (!(v > 0.f) || v >= 0.5f) v = def;
          if (mem_is_committed(0x00865558u)){
              MRF32(0x00865558u) = v;
              fprintf(stderr,"  [frame-time] [0x865558] set to %g (game default %g)\n",
                      (double)v, (double)def);
          }
      } }
    /* TICKLOG=1: does the game's clock actually advance?  The front end's tick
     * [0x8651a8] and the frame delta [0x865558] once per 60 frames. */
    { const char *tl = ENVC("TICKLOG");
      if (tl && *tl && *tl != '0' && (g_present_no % 60u) == 0u &&
          mem_is_committed(0x008651a8u))
          fprintf(stderr, "  [tick] present=%u fe_tick=%u frame_time=%g\n", g_present_no,
                  MR32(0x008651a8u),
                  mem_is_committed(0x00865558u) ? (double)MRF32(0x00865558u) : -1.0);
    }
}

int com_call(CPU *c, uint32_t magic){
    uint32_t    iface=(magic>>16)&0x1FFFu, m=magic&0xFFFFu;
    g_com_calls++;
    g_com_cpu = c;
    if (!g_com_trace && ENVC("COMTRACE")) g_com_trace = 1;   /* COMTRACE=1: method trace */
    if (!g_sb_replay) POP32(c->eip);
    if (iface==0 || iface>=NEL(g_if) || m>=g_if[iface].n){
        /* card t_81e9b6ed: um slot de vtable com valor LIXO chega aqui como
         * addr>=0xE0000000 (dispatch.c:507) e o iface/m cai fora da tabela.  O
         * log antigo so' dizia "interface:metodo"; aqui a PRIMEIRA ocorrencia
         * imprime quem chamou (eip), o objeto (ecx) e a pilha do guest, para
         * nomear o objeto corrompido em vez de adivinhar. */
        { static int shown = 0;
          if (shown < 5){
              extern void guest_backtrace(CPU*, int);
              shown++;
              fprintf(stderr, "[COMBAD] #%d magic=0x%08x iface=%u m=%u eip=0x%08x esp=0x%08x "
                              "ecx=0x%08x eax=0x%08x ebx=0x%08x esi=0x%08x edi=0x%08x presents=%lu\n",
                      shown, magic, iface, m, c->eip, c->esp, c->ecx, c->eax, c->ebx,
                      c->esi, c->edi, com_present_total());
              if (c->ecx >= 0x1000u && c->ecx < 0xE0000000u && mem_is_committed(c->ecx)){
                  uint32_t vt = MR32(c->ecx);
                  fprintf(stderr, "[COMBAD]   this=%08x vt=%08x slots: %08x %08x %08x %08x\n",
                          c->ecx, vt,
                          (vt && mem_is_committed(vt)) ? MR32(vt) : 0u,
                          (vt && mem_is_committed(vt+4u)) ? MR32(vt+4u) : 0u,
                          (vt && mem_is_committed(vt+8u)) ? MR32(vt+8u) : 0u,
                          (vt && mem_is_committed(vt+0xcu)) ? MR32(vt+0xcu) : 0u); }
              guest_backtrace(c, 12);
              fflush(stderr); } }
        { static unsigned long nb = 0;
          if (nb++ < 40)
              fprintf(stderr,"  [COM] invalid interface/method %u:%u\n", iface, m); }
        c->eax=0x80004001u; return 1;
    }
    if (iface < MSTAT_IF && m < MSTAT_M) g_mstat[iface][m]++;
    const Method *M=&g_if[iface].m[m];
    int nargs=M->nargs; uint32_t r=0; int impl=1;
    const char *nm=M->name;
    int mid;
    if (iface < MIDIF && m < MIDM){
        mid = g_midc[iface][m];
        if (!mid) mid = g_midc[iface][m] = (int16_t)mid_resolve(nm);
    } else mid = mid_resolve(nm);

    /* STLOG=1 (card t_65d3172d): one line per state method the draw path
     * depends on.  The effect is supposed to produce these; seeing them here
     * (or not) separates "state missing" from "state applied". */
    if (iface == IF_DEV && mid > 0 && mid < MID__count &&
        (MID(SetVertexShader) || MID(SetPixelShader) || MID(SetFVF) ||
         MID(SetTransform) || MID(SetVertexDeclaration))){
        static uint32_t stseen[MID__count];
        if (stseen[mid] < 4 && ENVC("STLOG")){ stseen[mid]++;
            fprintf(stderr, "  [state] %s %x %x %x (#%u) from 0x%08x\n",
                    nm, A(c,1), A(c,2), A(c,3), stseen[mid], c->eip); } }
    if (g_dxrec_depth) dxrec_note(c, (int)iface, mid, nargs);
    if (g_fxtr && fxtr_now()) fxtr_dev(c, (int)iface, mid, nargs, nm);
    /* ZSEQ=<frame>: the order of target / Z surface / Clear / Z state in that frame (diagnostic) */
    if (iface==IF_DEV && ENVC("ZSEQ") && g_present_no == (uint32_t)atoi(ENVC("ZSEQ"))){
        static unsigned nd = 0;
        if (nm[0]=='D' && nm[1]=='r'){ nd++; }
        else if (MID(SetRenderTarget) || MID(SetDepthStencilSurface) || MID(Clear)
                 || (MID(SetRenderState) && (A(c,1)==7||A(c,1)==14||A(c,1)==23))
                 || MID(BeginScene) || MID(EndScene) || MID(StretchRect)){
            if (nd){ fprintf(stderr, "  [zseq]   .. %u draws\n", nd); nd = 0; }
            uint32_t s2 = A(c,2);
            fprintf(stderr, "  [zseq] %s %x %x %x %x  (rt=%u", nm, A(c,1), A(c,2), A(c,3), A(c,4), g_cur_rt);
            if ((MID(SetRenderTarget)||MID(SetDepthStencilSurface)) && s2 && mem_is_committed(s2+47))
                fprintf(stderr, " surface tid=%u %ux%u type=%u", MR32(s2+28), MR32(s2+4), MR32(s2+8), MR32(s2+40));
            if (MID(SetDepthStencilSurface) && A(c,1) && mem_is_committed(A(c,1)+47))
                fprintf(stderr, " zsurface %ux%u type=%u", MR32(A(c,1)+4), MR32(A(c,1)+8), MR32(A(c,1)+40));
            fprintf(stderr, ")\n");
        }
    }
    if (g_cs_on && iface==IF_DEV){
        if (g_cs_on < 0){ const char *e = getenv("COMSTAT"); g_cs_on = e != NULL; g_cs_from = e ? atol(e) : 0; }
        if (g_cs_on) comstat(c, mid, nargs);
    }

    /* --- CUBE TEXTURE: same vtable slot, ONE MORE argument ---------------
     * IDirect3DCubeTexture9 methods sit in the same slots as their 2D
     * counterparts but take a leading FaceType parameter.  The function
     * bodies already told them apart; but the STACK CLEANUP (nargs) had not
     * been fixed, so every call leaked 4 bytes.  With reflections on, the
     * game calls GetCubeMapSurface for the 6 cube faces and the stack slips
     * by exactly 24 bytes: the caller's epilogue pops from the wrong place,
     * esi and the return address are corrupted and the game crashed on the
     * first frame (reproduced exactly with g_CarEnvironmentMapEnable=1). */
    /* Check the CHEAP method id first: is_cube_tex() reads guest MEMORY
     * and used to run on EVERY texture call -- in a run,
     * IDirect3DTexture9 AddRef+Release alone are 96.8 million calls. */
    if (iface==IF_TEX &&
        (MID(GetSurfaceLevel) || MID(GetCubeMapSurface) ||
         MID(LockRect) || MID(UnlockRect) ||
         MID(AddDirtyRect)) && is_cube_tex(A(c,0)))
        nargs++;

    /* --- state block RECORDING -----------------------------------------
     * In D3D9 the device state does NOT change while recording; the call
     * is only written into the block. */
    if (g_sb_rec && iface==IF_DEV && !g_sb_replay && sb_recordable(mid)){
        SBlock *B = &g_sb[g_sb_rec];
        if (B->n < MAXSBREC){
            SBRec *R = &B->r[B->n++];
            R->magic = magic; R->nargs = nargs;
            for (int i2 = 0; i2 < 8; i2++) R->a[i2] = (i2 < nargs) ? A(c,i2) : 0u;
            { int oa = sb_objarg(mid); if (oa && R->a[oa]) com_addref(R->a[oa]); }
        } else g_sb_dropped++;
        c->eax = 0;
        c->esp += 4u*(uint32_t)nargs;
        return 1;
    }

    /* --- common: IUnknown --- */
    if      (MID(QueryInterface)){
        /* In DirectSound8, CreateSoundBuffer returns an IDirectSoundBuffer;
         * the game calls QueryInterface to get the IDirectSoundBuffer8.
         * Returning E_NOINTERFACE may leave those sounds never used at all
         * (measured: 4 buffers are created but none is written to).
         * We return the same object - the vtable slots are shared anyway.
         *
         * The same answer is right for EVERY object of this runtime, and it is
         * what unblocked the renderer's texture path (F3e): the first texture
         * it creates (8x8, `CreateTexture` at 0x700374b7) is immediately asked
         * for IID_IDirect3DBaseTexture9 (580ca87e-1d3c-4d54-991d-b7d3e3c298ce,
         * the GUID at 0x102f83bc) and E_NOINTERFACE left the renderer's out
         * pointer NULL -- five virtual calls on NULL followed (0x700337d5,
         * 0x70037581, 0x700375ac, 0x700375b5, 0x700338bf).  Every one of this
         * runtime's interfaces is the same object with a superset of the slots
         * a narrower interface declares, so a QI for anything we can read hands
         * the object back; only a NULL riid fails (E_POINTER). */
        uint32_t riid = (nargs >= 3) ? A(c,1) : 0u;
        uint32_t ppv  = (nargs >= 3) ? A(c,2) : 0u;
        if (!riid || !mem_is_committed(riid + 15u)) r = 0x80004003u;   /* E_POINTER */
        else if (!ppv) r = 0x80004003u;
        else {
            mem_commit(ppv,4); MR32(ppv) = A(c,0); r = 0;
            com_addref(A(c,0));                 /* a new interface is a reference */
            { static int ql = -1;               /* COMQILOG: the GUIDs asked for */
              if (ql < 0) ql = ENVC("COMQILOG") ? 1 : 0;
              if (ql) fprintf(stderr, "  [qi] %-24s self=%08x iid=%02x%02x%02x%02x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x\n",
                              g_if[iface].name, A(c,0), MR8(riid),MR8(riid+1),MR8(riid+2),MR8(riid+3),
                              MR16(riid+4),MR16(riid+6),MR8(riid+8),MR8(riid+9),
                              MR8(riid+10),MR8(riid+11),MR8(riid+12),MR8(riid+13),MR8(riid+14),MR8(riid+15)); }
        }
    }
    else if (MID(AddRef))  r = com_addref(A(c,0));
    else if (MID(Release)){
        /* The game silences a sound buffer with Release, NOT with Stop
         * (measured: in a 3-minute session Stop=0, Release=7).  Without stopping
         * it, the menu music looped stale contents for the whole race and
         * clashed with the race audio. */
        /* State blocks give their slot back when destroyed (sb_destroy):
         * the game creates and drops blocks all session long. */
        if (iface==IF_DSBUF){
            uint32_t self0=A(c,0);
            if (self0 && mem_is_committed(self0+31) && MR32(self0+28)){
                void audio_stop(int);
                audio_stop((int)MR32(self0+28));
                MR32(self0+12)=0;
            }
        }
        r = com_release(A(c,0)); }
    /* --- IDirect3D9 --- */
    else if (iface==IF_D3D9){
        if      (MID(GetAdapterCount))     r=1;
        /* The resolution list used to be ONE row (1280x720), so the
         * resolution could not be changed in the game's settings menu.  We
         * give a real list; the chosen mode reaches Metal via CreateDevice/Reset. */
        else if (MID(GetAdapterModeCount)) r=(uint32_t)NEL(g_modes);
        else if (MID(EnumAdapterModes)){
            uint32_t mode=A(c,3), pm=A(c,4);
            if (mode >= NEL(g_modes)) { r=0x8876086Cu; }
            else { uint32_t fmt=A(c,2); if(!fmt) fmt=22u;   /* echo the requested format */
                   if (mode == 0 && modemap_on()) modes_refresh();   /* menu labels */
                   const uint32_t *ml = g_tbl[mode];   /* selectability: the game's table */
                   if (mode == 4 && modemap_on() && !g_row4_on)
                       ml = g_tbl[ROW_NATIVE];         /* 4K not selectable: see modes_refresh */
                   if(pm){ mem_commit(pm,16);
                           MR32(pm)   = ml[0];
                           MR32(pm+4) = ml[1];
                           MR32(pm+8) = 60;
                           MR32(pm+12)= fmt; }
                   r=0; } }
        else if (MID(GetAdapterDisplayMode)){
            uint32_t pm=A(c,2);
            if(pm){ mem_commit(pm,16);
                    /* Desktop mode: the game drops rows larger than this
                     * (which is why 1600x1200 could never be selected). */
                    const uint32_t *nl = mode_label(ROW_NATIVE);
                    MR32(pm)   = nl[0] > 1600u ? nl[0] : 1600u;
                    MR32(pm+4) = nl[1] > 1200u ? nl[1] : 1200u;
                    MR32(pm+8)=60; MR32(pm+12)=22; }
            r=0; }
        else if (MID(GetAdapterIdentifier)){
            uint32_t p=A(c,3);
            /* D3DADAPTER_IDENTIFIER9 (1100 bytes): Driver[512] Description[512]
             * DeviceName[32] DriverVersion@1056 VendorId@1064 DeviceId@1068
             * SubSysId@1072 Revision@1076 GUID@1080 WHQLLevel@1096.
             * The game's first-run "system check" looks at VendorId/DeviceId
             * ([0x86C548]/[0x86C54C]); reporting 0 made it fall into the
             * unknown-vendor case, turn off ALL effects and pick 640x480.
             * NVIDIA GeForce 6800 (0x10DE/0x0040) is the cleanest path.
             * Can be changed with
             * NFSU2_GPU_VENDOR / NFSU2_GPU_DEVICE. */
            if(p){ mem_commit(p,1100); memset(g_mem+p,0,1100);
                   strcpy((char*)(g_mem+p),"nv4_disp.dll");
                   strcpy((char*)(g_mem+p+512),"NFSU2 Native Renderer (Metal, reports GeForce 6800)");
                   strcpy((char*)(g_mem+p+1024),"\\\\.\\DISPLAY1");
                   MR32(p+1056) = 0x00000A55u; MR32(p+1060) = 0x00060000u;   /* 6.x.0.2645 */
                   const char *gv = ENVC("NFSU2_GPU_VENDOR"), *gd = ENVC("NFSU2_GPU_DEVICE");
                   MR32(p+1064) = gv && *gv ? (uint32_t)strtoul(gv,0,0) : 0x10DEu;
                   MR32(p+1068) = gd && *gd ? (uint32_t)strtoul(gd,0,0) : 0x0040u;
                   MR32(p+1076) = 0xA1u; MR32(p+1096) = 1u; }
            r=0; }
        else if (MID(GetDeviceCaps)){ uint32_t pc=A(c,3); if(pc) fill_caps(pc); r=0; }
        else if (MID(CheckDeviceMultiSampleType)){
            /* (this, Adapter, DeviceType, SurfaceFormat, Windowed, MultiSampleType, pQualityLevels): NONE with its
             * one quality level; with FSAA offered (see MULTISAMPLING) NONMASKABLE with 2 and 4_SAMPLES with 1 on
             * the colour and depth formats; every other type D3DERR_NOTAVAILABLE with none */
            uint32_t q = A(c,6), ty = A(c,5), f = A(c,3), lv = ty == 0u ? 1u : 0u;
            if (fsaa_offered() && (fmt_ms_colour(f) || fmt_ms_depth(f))){
                if (ty == 1u) lv = 2u;
                else if (ty == 4u) lv = 1u;
            }
            if (q){ mem_commit(q,4); MR32(q) = lv; }
            r = lv ? 0u : 0x8876086Au; }
        else if (MID(CreateDevice)){
            if(!g_dev){ g_dev=com_new(IF_DEV,256); CH_FLAGS(g_dev) |= CF_DEVICE; }
            /* (this, Adapter, DeviceType, hFocusWindow, BehaviorFlags,
             *  pPresentationParameters, ppReturnedDeviceInterface)
             * pPresentationParameters was NEVER READ: whatever resolution
             * the game asked for, we stayed at 1280x720.
             * That is why changing the resolution in the settings menu had
             * no effect -- the game recreates the device with the new size,
             * and we handed back the same device and ignored the size. */
            uint32_t ppp=A(c,5);
            /* x87 state, as Direct3D 9 leaves it: without
             * D3DCREATE_FPU_PRESERVE (0x2) the calling thread's control
             * word becomes single precision, round to nearest, all
             * exceptions masked (PC=00, RC=00: cw & ~0xF3F | 0x3F).  The
             * game passes 0x50/0x20 (0x5B9B88/0x5B9BB5), so its main
             * thread runs at PC=24.  Only binaries lifted with X87PC=1 round
             * to it (tools/lift.py); NFSU2_FPU_PRESERVE=1 keeps the old
             * word for A/B runs. */
            if (!(A(c,4) & 0x2u) && !ENVC("NFSU2_FPU_PRESERVE")){
                uint16_t ocw = c->fcw;
                c->fcw = (uint16_t)((c->fcw & ~0x0F3Fu) | 0x003Fu);
                fprintf(stderr, "com: CreateDevice flags 0x%x: x87 control word %04x -> %04x\n",
                        A(c,4), ocw, c->fcw);
            }
            if (ppp && mem_is_committed(ppp+7)){
                uint32_t w4=MR32(ppp), h4=MR32(ppp+4);
                uint32_t win4 = mem_is_committed(ppp+35) ? MR32(ppp+32) : 1u;
                fprintf(stderr,"com: CreateDevice request %ux%u (%s)\n",
                        w4, h4, win4 ? "windowed" : "fullscreen");
                if (w4 > 8192u || h4 > 8192u){      /* the game's array overrun */
                    fprintf(stderr,"com: invalid size ignored, keeping %ux%u\n",
                            g_bb_w, g_bb_h);
                    w4 = h4 = 0;
                }
                /* NFSRES=<w>x<h>: override the resolution the game asks for.
                 * The game's own internal table has 6 rows, all 4:3; 1080p
                 * cannot be picked from the menu (index 6+ overruns the array). */
                { uint32_t dw = w4, dh = h4;
                  res_pick(w4, h4, &dw, &dh);
                  w4 = dw; h4 = dh; }
                if (w4 && h4){
                    g_bb_w = w4; g_bb_h = h4;
                    void metal_want_size(unsigned,unsigned);
                    metal_want_size(w4,h4);              /* if the window is not open yet */
                    if (metal_available()){ void metal_resize(unsigned,unsigned);
                                            metal_resize(w4,h4); }
                }
            }
            bb_multisample(ppp);
            /* RESSCAN=1: find the game's OWN resolution table in guest memory.
             * The table is not stored plainly in the EXE but built at run
             * time; patching it is the only clean way to carry 1080p into
             * every part of the game (aspect ratio, render targets, viewport). */
            if (ENVC("RESSCAN")){
                static const uint32_t want[12] = {640,480,800,600,1024,768,
                                                  1280,960,1280,1024,1600,1200};
                struct { uint32_t lo, hi; } rng[] = {
                    {0x00400000u,0x00940000u},          /* image */
                    {0x10000000u,0x18000000u},          /* heap  */
                };
                int found = 0;
                for (unsigned q = 0; q < sizeof rng/sizeof *rng && found < 8; q++)
                    for (uint32_t a = rng[q].lo; a + 48u < rng[q].hi && found < 8; a += 4u){
                        if (!mem_is_committed(a) || !mem_is_committed(a+47u)) continue;
                        int ok = 1;
                        for (int k = 0; k < 12; k++)
                            if (MR32(a + 4u*(uint32_t)k) != want[k]){ ok = 0; break; }
                        if (ok){ fprintf(stderr,"com: [resscan] table 0x%08x\n", a); found++; }
                    }
                /* If the full sequence is not found, report just the 1600x1200 pairs */
                if (!found){
                    int n2 = 0;
                    for (unsigned q = 0; q < sizeof rng/sizeof *rng && n2 < 12; q++)
                        for (uint32_t a = rng[q].lo; a + 8u < rng[q].hi && n2 < 12; a += 4u){
                            if (!mem_is_committed(a) || !mem_is_committed(a+7u)) continue;
                            if (MR32(a)==1600u && MR32(a+4u)==1200u){
                                fprintf(stderr,"com: [resscan] 1600x1200 @ 0x%08x  "
                                        "before: %u %u %u %u\n", a,
                                        mem_is_committed(a-16u)?MR32(a-16u):0,
                                        mem_is_committed(a-12u)?MR32(a-12u):0,
                                        mem_is_committed(a-8u)?MR32(a-8u):0,
                                        mem_is_committed(a-4u)?MR32(a-4u):0);
                                n2++; }
                        }
                    if (!n2) fprintf(stderr,"com: [resscan] table not found\n");
                }
            }
            uint32_t pp=A(c,6); if(pp) MR32(pp)=g_dev;
            fprintf(stderr,"com: IDirect3DDevice9 created 0x%08x (%ux%u)\n",
                    g_dev, g_bb_w, g_bb_h);
            /* F2 bring-up hook: let the harness take over right after the
             * renderer created its device (it stops inside the caller before
             * the shader build, which is still out of the HLE's reach). */
            if (getenv("F2_STOP_DEV")){ extern void f2_stop_hook(void); f2_stop_hook(); }
            r=0; }
        else r=0;                       /* Check* -> D3D_OK */
    }
    /* --- IDirect3DDevice9 --- */
    else if (iface==IF_DEV){if (MID(SetRenderState)){
            uint32_t st=A(c,1), val=A(c,2);
            if (st < 256u){
                if (g_rs[st] != val){ g_rs[st] = val; g_rs_dirty = 1;
                    int seen=0; for(int k=0;k<g_rs_nval[st];k++) if(g_rs_vals[st][k]==val) seen=1;
                    if(!seen && g_rs_nval[st]<4) g_rs_vals[st][g_rs_nval[st]++]=val;
                }
                g_rs_hits[st]++;
            }
            if (g_rs_dirty){ if (metal_available()){ rs_apply(); g_rs_dirty = 0; } }
            else g_rs_skip++;
            r=0; }
        else if (MID(SetSamplerState)){
            uint32_t sm=A(c,1), ty=A(c,2), val=A(c,3);
            if (sm < 16u && ty < 20u) g_smp_raw[sm][ty] = val;
            if (ENVC("SMPLOG") && sm < 4u && ty < 20u){
                static uint32_t seen[4][20];
                if (seen[sm][ty] != val + 1u){ seen[sm][ty] = val + 1u;
                    const char *tn = ty==1?"ADDRESSU":ty==2?"ADDRESSV":ty==3?"ADDRESSW":
                                     ty==5?"MAGFILTER":ty==6?"MINFILTER":ty==7?"MIPFILTER":
                                     ty==8?"MIPMAPLODBIAS":ty==9?"MAXMIPLEVEL":
                                     ty==10?"MAXANISOTROPY":ty==11?"SRGB":"?";
                    fprintf(stderr,"  [smp] stage%u %s(%u) = %u\n", sm, tn, ty, val); } }
            r=0; }
        else if (MID(SetTextureStageState)){
            uint32_t stg=A(c,1), ty=A(c,2), val=A(c,3);
            if (stg < 8u && ty < 40u) g_tss_raw[stg][ty] = val;
            r=0; }
        else if (MID(SetTexture)){
            /* The device's SetTexture was tracked but NEVER logged, so every
             * gate that counted "SetTexture" in the log read 0 no matter what
             * the renderer did (card t_9959ae01 measured this).  The bind and
             * its evidence live in dev_bind_texture(), shared with the effect
             * pass path (card t_65d3172d). */
            dev_bind_texture(A(c,1), A(c,2), c->eip, 0u, 0);
            r=0; }
        else if (!strncmp(nm,"Draw",4)){
            g_draw++;
            { static const char *seen[8]; static int ns=0;
              int f=0; for(int q=0;q<ns;q++) if(seen[q]==nm) f=1;   /* names come from the g_if table: the pointer suffices */
              if(!f && ns<8){ seen[ns++]=nm;
                  fprintf(stderr,"  [draw-name] \"%s\"\n", nm); } }
            /* R32: the point of binding the effect's texture is that a DRAW
             * sees it.  Print the first draws that arrive with a texture in
             * stage 0, with the primitive count and the shader state, so the
             * evidence is "texture at the draw", not "texture at the effect". */
            { static unsigned dl = 0;
              /* keyed on the OBJECT bound in stage 0, not on the back end's
               * id: this build has no rasteriser (metal_available() == 0), so
               * g_cur_tex is 0 even when a real texture is bound. */
              if (g_raw_tex[0] && dl < 8){ dl++;
                  uint32_t dpt = A(c,1);
                  uint32_t dnp = MID(DrawPrimitiveUP) ? A(c,2)
                               : !strcmp(nm, "DrawPrimitive") ? A(c,3) : 0u;
                  uint32_t dnv = 0;
                  switch (dpt){ case 1: dnv = dnp; break; case 2: dnv = dnp*2u; break;
                                case 3: dnv = dnp+1u; break; case 4: dnv = dnp*3u; break;
                                default: dnv = dnp+2u; }
                  fprintf(stderr, "  [draw] #%u %s pt=%u prims=%u verts=%u tex=0x%08x"
                                  " metal=%u vs=%u ps=%d stage=%u,%u,%u from 0x%08x\n",
                          dl, nm, dpt, dnp, dnv, g_raw_tex[0], g_cur_tex,
                          g_cur_vs, g_cur_ps_id, g_tex_stage[1], g_tex_stage[2],
                          g_tex_stage[3], c->eip); } }
            if (MID(DrawIndexedPrimitive)){
                /* (this, Type, BaseVertexIndex, MinIndex, NumVertices,
                 *  StartIndex, PrimitiveCount) */
                uint32_t pt=A(c,1), basev=A(c,2), starti=A(c,5), nprim=A(c,6);
                r=0;
                { static int db = -2;
                  if (db == -2){ const char *e = ENVC("DIPBB"); db = (e && *e) ? 1 : 0; }
                  if (db > 0 && envlist_has(ENVC("DIPBB"), (long)g_present_no))
                      dipbb_probe(pt, basev, A(c,3), A(c,4), starti, nprim);
                }
                /* card t_7aeefe83: the chunk's world offset, keyed on the VB the
                 * draw references (see chunkoff_pick).  Off by default. */
                if (chunkoff_on()){
                    uint32_t ifmt2 = g_ib_obj ? MR32(g_ib_obj + 12) : 0;
                    chunkoff_pick(g_ss_vb ? MR32(g_ss_vb + 8) : 0,
                                  g_ib_obj ? MR32(g_ib_obj + 8) : 0,
                                  (ifmt2 == 102u) ? 4u : 2u,
                                  starti, nprim * 3u);
                }
                if (metal_available() && g_ss_vb && g_ib_obj && g_ss_stride &&
                    nprim && nprim < 200000u){
                    uint32_t vbase = MR32(g_ss_vb+8) + g_ss_off;
                    uint32_t ibase = MR32(g_ib_obj+8);
                    uint32_t ifmt  = MR32(g_ib_obj+12);
                    uint32_t isz   = (ifmt==102u) ? 4u : 2u;   /* INDEX32 : INDEX16 */
                    uint32_t ntri  = (pt==4u||pt==5u||pt==6u) ? nprim : 0u;
                    if (!ntri || !vbase || !ibase){ g_dip_skip++; }
                    else if (dip_indexed(pt, basev, starti, ntri, isz)){
                        g_dip_draws++; g_dip_tris += ntri; }
                    else {
                        if (!g_idx_scratch) g_idx_scratch = gbuf_alloc(4096u*64u);
                        uint32_t maxv = 4095u / 3u * 3u;       /* draw_up limit */
                        uint32_t done = 0;
                        /* card t_6044a132: posicao espalhada por 4 streams.  Se a
                         * declaracao declara POSITION em stream != 0, cada vertice
                         * espalhado tambem recolhe a posicao COMPLETA dos streams
                         * (x,z do s0, y do s1) para draw_up usar no lugar do
                         * decode do stream 0 sozinho. */
                        PosEl mpe[4]; int mnpe = 0;
                        int multi = decl_pos_multistream(g_cur_decl, mpe, &mnpe);
                        while (done < ntri && g_ss_stride <= 64u){
                            uint32_t chunk = ntri - done;
                            if (chunk*3u > maxv) chunk = maxv/3u;
                            uint32_t nv = chunk*3u, ok = 1;
                            int posv_ok = multi && nv <= 4096u;   /* chunk-local: g_posv e' do chunk */
                            if (posv_ok) g_posv_n = 0;
                            for (uint32_t t=0; t<chunk && ok; t++){
                                uint32_t g = done + t, i0,i1,i2;
                                if (pt==4u){ i0=g*3u; i1=g*3u+1u; i2=g*3u+2u; }
                                else if (pt==5u){ i0=g; i1=g+1u; i2=g+2u;
                                                  if (g&1u){ uint32_t tmp=i1; i1=i2; i2=tmp; } }
                                else { i0=0u; i1=g+1u; i2=g+2u; }
                                uint32_t idx[3] = { i0, i1, i2 };
                                for (int k=0;k<3;k++){
                                    uint32_t ia = ibase + (starti + idx[k])*isz;
                                    if (!mem_is_committed(ia+isz-1u)){ ok=0; break; }
                                    uint32_t vi = (isz==2u) ? MR16(ia) : MR32(ia);
                                    uint32_t src = vbase + (basev + vi)*g_ss_stride;
                                    uint32_t dst = g_idx_scratch + (t*3u+(uint32_t)k)*g_ss_stride;
                                    if (!mem_is_committed(src + g_ss_stride - 1u)){ ok=0; break; }
                                    memcpy(g_mem+dst, g_mem+src, g_ss_stride);
                                    if (posv_ok){
                                        float pv[3];
                                        if (posv_fill(vi, basev, mpe, mnpe, pv)){
                                            pv[0] += g_chunk_ox; pv[2] += g_chunk_oz;
                                            g_posv[(t*3u+(uint32_t)k)*3u + 0u] = pv[0];
                                            g_posv[(t*3u+(uint32_t)k)*3u + 1u] = pv[1];
                                            g_posv[(t*3u+(uint32_t)k)*3u + 2u] = pv[2];
                                        } else posv_ok = 0;
                                        mpos_note(mpe, mnpe, vi, basev);
                                    }
                                }
                            }
                            if (!ok){ g_dip_skip++; break; }
                            if (posv_ok) g_posv_n = (int)nv;
                            g_draw_path = "dip_scatter";
                            { static int sc = -1; static uint32_t sseen[8]; static int ssn = 0;
                              if (sc < 0) sc = ENVC("PDRAW") ? 1 : 0;
                              int snew = 1;
                              for (int q = 0; q < ssn; q++) if (sseen[q] == g_cur_decl) snew = 0;
                              if (sc && snew && ssn < 8){ sseen[ssn++] = g_cur_decl;
                                  fprintf(stderr, "  [scat] decl=0x%08x ntri=%u nv=%u multi=%d npe=%d"
                                                  " posv_ok=%d s0vb=0x%08x s1vb=0x%08x s1st=%u s1off=%u\n",
                                          g_cur_decl, ntri, nv, multi, mnpe, posv_ok,
                                          g_ss_n_vb[0], g_ss_n_vb[1], g_ss_n_stride[1], g_ss_n_off[1]); } }
                            draw_up(4u, nv, g_idx_scratch, g_ss_stride);
                            g_posv_n = 0;
                            g_dip_draws++; g_dip_tris += chunk;
                            done += chunk;
                        }
                    }
                }
            }
            else if (MID(DrawPrimitive)){
                /* (this, PrimitiveType, StartVertex, PrimitiveCount)
                 * CARD D: the BFH renderer draws with SetStreamSource +
                 * DrawPrimitive (measured: 14-15 per frame, pt=4/5).  This
                 * method had NO submission at all -- the generic Draw branch
                 * only handled DrawIndexedPrimitive and DrawPrimitiveUP, so the
                 * menu's geometry stopped at a log line.  StartVertex indexes
                 * the bound stream: data = VB payload + offset + start*stride. */
                uint32_t pt=A(c,1), sv=A(c,2), nprim=A(c,3);
                uint32_t vbdata = g_ss_vb ? MR32(g_ss_vb + 8) : 0;
                uint32_t nv = prim_verts(pt, nprim);
                /* card t_7aeefe83: a non-indexed draw is not a terrain chunk */
                if (chunkoff_on()) g_chunk_ox = g_chunk_oz = 0.f;
                uint32_t vp = vbdata + g_ss_off + sv * g_ss_stride;
                { static int vbd = -1, vbn = 0;
                  if (vbd < 0) vbd = ENVC("VBDUMP") ? 1 : 0;
                  if (vbd && vbn < 4 && nv >= 3 && nv < 4096 && vbdata && g_ss_stride){
                      vbn++;
                      fprintf(stderr,"  [vb] DrawPrimitive pt=%u start=%u prims=%u nv=%u stride=%u"
                                     " vb=0x%08x off=%u vp=0x%08x decl=0x%08x\n",
                              pt, sv, nprim, nv, g_ss_stride, g_ss_vb, g_ss_off, vp, g_cur_decl);
                      dd_decl(g_cur_decl);
                      for (uint32_t v=0; v<nv && v<6; v++){
                          uint32_t o = vp + v*g_ss_stride;
                          if (!mem_is_committed(o+g_ss_stride-1u)) break;
                          fprintf(stderr,"        v%u:", v);
                          for (unsigned w2=0; w2 < g_ss_stride/4u && w2 < 32u; w2++)
                              fprintf(stderr," %.4g", (double)MRF32(o+4u*w2));
                          fprintf(stderr,"\n");
                      }
                      fprintf(stderr,"        constants c0..c7:\n");
                      for (int cr = 0; cr < 8; cr++)
                          fprintf(stderr,"          c%d = [%9.4f %9.4f %9.4f %9.4f]\n", cr,
                                  g_vsk.f[cr][0], g_vsk.f[cr][1], g_vsk.f[cr][2], g_vsk.f[cr][3]);
                      fprintf(stderr,"        cur vs=%u fvf=0x%08x bb=%ux%u\n",
                              g_cur_vs, g_cur_fvf, g_bb_w, g_bb_h);
                  } }
                /* One draw_up per call: draw_up's vertex stage is a 4096-entry
                 * buffer, and everything the renderer submits is far below it
                 * (measured: 4..126 vertices).  Bigger batches are refused by
                 * name instead of being silently truncated. */
                if (metal_available() && vbdata && g_ss_stride && g_ss_stride <= 256u &&
                    nprim && pt >= 2u && pt <= 6u && nv >= 2u){
                    if (nv > 4090u){ g_dip_skip++; }
                    else if (mem_is_committed(vp) &&
                             mem_is_committed(vp + nv*g_ss_stride - 1u)){
                        /* card t_6044a132: declaracao multi-stream tambem no
                         * caminho nao indexado */
                        PosEl dpe[4]; int dnpe = 0;
                        int dmulti = decl_pos_multistream(g_cur_decl, dpe, &dnpe);
                        g_posv_n = 0;
                        if (dmulti && nv <= 4096u){
                            int okp = 1;
                            for (uint32_t v = 0; v < nv && okp; v++){
                                float pv[3];
                                if (!posv_fill(sv + v, 0u, dpe, dnpe, pv)){ okp = 0; break; }
                                pv[0] += g_chunk_ox; pv[2] += g_chunk_oz;
                                g_posv[v*3u+0u] = pv[0]; g_posv[v*3u+1u] = pv[1];
                                g_posv[v*3u+2u] = pv[2];
                                mpos_note(dpe, dnpe, sv + v, 0u);
                            }
                            if (okp) g_posv_n = (int)nv;
                        }
                        g_draw_path = "dp";
                        draw_up(pt, nv, vp, g_ss_stride);
                        g_posv_n = 0;
                        g_dip_draws++;
                        g_dip_tris += (pt == 4u) ? nprim : (pt >= 5u ? nprim : 0u);
                    } else g_dip_skip++;
                }
            }
            else if (MID(DrawPrimitiveUP)){
                /* (this, PrimitiveType, PrimitiveCount, pVertexData, VertexStride) */
                static uint64_t ptype[8], stride_hist[64];
                static int sh = 0;
                uint32_t pt=A(c,1), stride=A(c,4);
                if (pt<8) ptype[pt]++;
                if (stride < 64*4 && (stride&3)==0) stride_hist[stride/4]++;
                draw_stats_save(ptype, stride_hist);
                if (metal_available()){
                    uint32_t nprim=A(c,2), vp=A(c,3);
                    uint32_t nv = prim_verts(pt, nprim);
                    /* points: never drawn by the game */
                    if (vp && stride && pt >= 2u && pt <= 6u && nv >= 2u && nv < 4096u &&
                        mem_is_committed(vp) && mem_is_committed(vp + nv*stride - 1)){
                        g_draw_path = "up";
                        draw_up(pt, nv, vp, stride); }
                }
                if (dd_on()){
                    static uint32_t last_decl = 0xFFFFFFFFu; static int nd = 0;
                    uint32_t nprim=A(c,2), vp=A(c,3);
                    uint32_t nv = prim_verts(pt, nprim);
                    if (g_cur_decl != last_decl){ last_decl = g_cur_decl; dd_decl(g_cur_decl); }
                    if (nd++ < 40){
                        fprintf(stderr,"   #%-3d type=%u verts=%-4u stride=%u tex=%u\n",
                                nd, pt, nv, stride, g_cur_tex);
                        for (uint32_t v=0; v<nv && v<4; v++){
                            uint32_t o = vp + v*stride;
                            if (!mem_is_committed(o+31)) break;
                            fprintf(stderr,"        [%u] ", v);
                            for (int w2=0; w2<8; w2++)
                                fprintf(stderr,"%s%.4g", w2?" ":"", (double)MRF32(o+4*w2));
                            fprintf(stderr,"  | raw:");
                            for (int w2=0; w2<8; w2++) fprintf(stderr," %08x", MR32(o+4*w2));
                            fprintf(stderr,"\n");
                        }
                    }
                }
                if (VB() && sh < 6){
                    sh++;
                    uint32_t d  = g_cur_decl;
                    uint32_t el = (d && mem_is_committed(d+4)) ? MR32(d+4) : 0;
                    fprintf(stderr,"  [draw] type=%u count=%u stride=%u decl=0x%08x fvf=0x%08x elements=0x%08x\n",
                            pt, A(c,2), stride, d, g_cur_fvf, el);
                    /* dump the first vertices' data */
                    { uint32_t vp = A(c,3), nprim = A(c,2);
                      uint32_t nv = prim_verts(pt, nprim);
                      if (nv > 6) nv = 6;
                      for (uint32_t v=0; v<nv; v++){
                        uint32_t o = vp + v*stride;
                        if (!mem_is_committed(o+24)) break;
                        fprintf(stderr,"        v%u: pos=(%.2f, %.2f, %.2f) colour=0x%08x uv=(%.3f, %.3f)\n",
                                v, MRF32(o), MRF32(o+4), MRF32(o+8), MR32(o+12),
                                MRF32(o+16), MRF32(o+20));
                      } }
                    for (uint32_t k = 0; el && k < 16; k++){
                        uint32_t e = el + 8u*k;
                        if (!mem_is_committed(e+7)) break;
                        uint32_t st=MR16(e), of=MR16(e+2), ty=MR8(e+4), us=MR8(e+6);
                        if (st == 0xFFu && ty == 17u) break;
                        fprintf(stderr,"        offset=%-3u type=%-2u usage=%u\n", of, ty, us);
                    }
                }
            }
            r=0; }
        else if (MID(SetVertexShader)){
            uint32_t h=A(c,1); g_raw_vs = h;
            g_cur_vs = (h && mem_is_committed(h+15)) ? MR32(h+12) : 0;
            if (g_cur_vs >= MAXVS) g_cur_vs = 0;
            r=0; }
        else if (MID(SetPixelShader)){
            uint32_t sh=A(c,1); g_raw_ps = sh;
            g_cur_ps_id = (sh && mem_is_committed(sh+15)) ? (int)MR32(sh+12) : 0;
            r=0; }
        else if (MID(SetVertexShaderConstantF)){
            /* (this, StartRegister, pConstantData, Vector4fCount) */
            uint32_t sr=A(c,1), pd=A(c,2), n=A(c,3);
            static int sh=0;
            g_cz_vsc++;
            if (sr == 0u && n >= 4u && pd && mem_is_committed(pd + 63u)){
                g_cz_vscm++;
                for (int k2 = 0; k2 < 16; k2++) g_cz_m4[k2] = MRF32(pd + 4u*(unsigned)k2);
                g_cz_m4_site = c->eip;
            }
            g_sc[g_scn & 7].sr = sr; g_sc[g_scn & 7].pd = pd;
            g_sc[g_scn & 7].n = n; g_scn++;
            for (uint32_t k=0; k<n && sr+k<256; k++){
                uint32_t o=pd+16u*k;
                if (!mem_is_committed(o+15)) break;
                memcpy(g_vsk.f[sr+k], g_mem+o, 16);
            }
            /* VSKDUMP: dump the AREA AROUND pd.  If the matrix is shifted by
             * 2 vectors, the right rows should sit at pd-32. */
            /* WATCHVSK: who writes this buffer?  Make the page read-only right
             * after the upload; the next frame's writer gets caught. */
            /* PDLIST: list the distinct pd values and whether the matrix is
             * broken.  For comparing good/broken blocks. */
            if (ENVC("PDLIST") && sr==0 && n>=4 && pd && mem_is_committed(pd+63)){
                static uint32_t seen[32]; static int ns=0;
                int f=0; for (int q=0;q<ns;q++) if (seen[q]==pd) f=1;
                if (!f && ns<32){ seen[ns++]=pd;
                    float m00=MRF32(pd), m11=MRF32(pd+20), m33=MRF32(pd+60);
                    int bad = (m00==0.f && m11==0.f && m33==0.f);
                    fprintf(stderr,"  [pd] %08x n=%u %s  m00=%g m11=%g m33=%g\n",
                            pd, n, bad?"BAD ":"good", m00, m11, m33);
                }
            }
            /* OWNERSCAN: find the structure on the heap that points at pd, look for a name in it. */
            if (ENVC("OWNERSCAN") && sr==0 && n==5 && pd){
                static int os_=0, oseen=0;
                oseen++;
                if (oseen > 400 && !os_){ os_=1;
                    fprintf(stderr,"  [owner] structures pointing at pd=%08x:\n", pd);
                    int found = 0;
                    for (uint64_t A2 = 0x10000000ull; A2 < 0x30000000ull && found < 12; A2 += 4){
                        uint32_t a3 = (uint32_t)A2;
                        if ((a3 & 0x3FFFu) == 0 && !mem_is_committed(a3)) { A2 += 0x3FFCull; continue; }
                        if (!mem_is_committed(a3+3)) continue;
                        if (MR32(a3) != pd) continue;
                        found++;
                        fprintf(stderr,"    structure field %08x:\n", a3);
                        uint32_t base = (a3 > 0x80u) ? a3 - 0x80u : 0x10000u;
                        for (uint32_t q = base; q <= a3 + 0x80u; q += 4u){
                            if (!mem_is_committed(q+3)) continue;
                            uint32_t P = MR32(q);
                            if (P < 0x10000u || !mem_is_committed(P+48u)) continue;
                            const char *t = (const char*)(g_mem+P);
                            int ok = 1, L = 0;
                            while (L < 44 && t[L]){
                                unsigned char ch = (unsigned char)t[L];
                                if (ch < 0x20u || ch > 0x7Eu){ ok = 0; break; }
                                L++; }
                            if (ok && L >= 3 && L < 44 && t[L] == 0)
                                fprintf(stderr,"        %08x (pd%+d) -> \"%s\"\n",
                                        q, (int)q - (int)a3, t);
                        }
                    }
                    if (!found) fprintf(stderr,"    (no pointer to it found)\n");
                }
            }
            /* PARAMNAME: scan the pointers on the stack to find the NAME of
             * the D3DX effect parameter.  To learn which parameter is never
             * set. */
            if (ENVC("PARAMNAME") && sr==0 && n==5 && pd){
                static int pn=0, pseen=0;
                pseen++;
                if (pseen > 400 && pn < 1){ pn=1;
                    fprintf(stderr,"  [param] stack scan for pd=%08x:\n", pd);
                    for (uint32_t off=0; off<0x120u; off+=4u){
                        uint32_t sp2 = c->esp + off;
                        if (!mem_is_committed(sp2+3)) continue;
                        uint32_t V = MR32(sp2);
                        if (V < 0x10000u || !mem_is_committed(V+0x67u)) continue;
                        for (uint32_t q=0; q<0x64u; q+=4u){
                            uint32_t P = MR32(V+q);
                            if (P < 0x10000u || !mem_is_committed(P+40u)) continue;
                            const char *t = (const char*)(g_mem+P);
                            int ok=1, L=0;
                            while (L<40 && t[L]){
                                unsigned char ch=(unsigned char)t[L];
                                if (ch<0x20u || ch>0x7Eu){ ok=0; break; }
                                L++; }
                            if (ok && L>=4 && L<40 && t[L]==0)
                                fprintf(stderr,"      stack+%03x -> structure %08x +%02x -> \"%s\"\n",
                                        off, V, q, t);
                        }
                    }
                }
            }
            /* VSKBT: the guest call chain that uploads the matrix */
            if (ENVC("VSKBT") && sr==0 && n==5 && pd){
                static int bt=0, bseen=0;
                bseen++;
                if (bseen > atoi(ENVC("VSKBT")) && bt<2){ bt++;
                    fprintf(stderr,"  [vsk-caller] upload #%d pd=%08x\n", bseen, pd);
                    guest_backtrace(c, 14); }
            }
            if (ENVC("WATCHVSK") && sr==0 && n==5 && pd){
                static int wv=0, wseen=0;
                wseen++;
                if (wseen > atoi(ENVC("WATCHVSK")) && !wv){ wv=1; mprot_arm(pd); }
            }
            if (ENVC("VSKDUMP") && sr==0 && n==5 && pd){
                static int vd=0, vseen=0;
                vseen++;
                if (vseen>500 && vd<3){ vd++;
                    fprintf(stderr,"  [vsk] around pd=%08x n=%u:\n", pd, n);
                    for (int q=-4; q<8; q++){
                        uint32_t o2 = pd + (uint32_t)(16*q);
                        if (!mem_is_committed(o2+15)) { fprintf(stderr,"      %+3d: (none)\n", q); continue; }
                        fprintf(stderr,"      %+3d (%08x): %14.7g %14.7g %14.7g %14.7g\n", q, o2,
                                MRF32(o2), MRF32(o2+4), MRF32(o2+8), MRF32(o2+12));
                    }
                }
            }
            if (ENVC("CONSTDUMP") && sr==0 && n==5 && pd && mem_is_committed(pd+79)){
                static int cd=0;
                if (cd<2){ cd++;
                    for (uint32_t bp2=(pd & ~15u); bp2>=0x10000000u; bp2-=16u){
                        if (!mem_is_committed(bp2+4)) break;
                        if (MR32(bp2+4)==0xA110C8EDu){
                            fprintf(stderr,"  [block] pd=%08x  block start=%08x size=%u"
                                    "  -> pd offset=%d\n",
                                    pd, bp2+16u, MR32(bp2), (int)(pd-(bp2+16u)));
                            break; } }
                    fprintf(stderr,"  [consts] pd=%08x n=%u  (including the 2 vec4 before the block)\n", pd, n);
                    for (int rw=-2; rw<(int)n && rw<11; rw++){
                        uint32_t a2 = pd + (uint32_t)(rw*16);
                        if (!mem_is_committed(a2+15)) continue;
                        fprintf(stderr,"      c%-3d %11.5g %11.5g %11.5g %11.5g\n", rw,
                                MRF32(a2), MRF32(a2+4), MRF32(a2+8), MRF32(a2+12));
                    }
                }
            }
            /* MATCHECK: is the matrix sane? for c0..c3: last row like (0,0,0,1)
             * or at least one element of reasonable magnitude (a count every
             * 20,000 uploads, ~5 lines a second in a race: players' logs were
             * mostly these) */
            if (ENVC("MATCHECK") && sr==0 && n>=4 && pd && mem_is_committed(pd+63)){
                static uint64_t good=0, bad=0, zero=0; static int shown=0;
                int nz=0, big=0;
                for (int q=0;q<16;q++){
                    float fv = MRF32(pd+4u*q);
                    if (fv != 0.f) nz++;
                    if (fabsf(fv) > 1e6f) big++;
                }
                if (nz==0) zero++;
                else if (big){ bad++;
                    if (ENVC("WATCHALLOC") && !g_wc_armed){
                        g_wc_armed = 1;
                        void watch_dump(const char*, int);
                        void watch_arm(uint32_t);
                        watch_dump("constant block writer", 30);
                        watch_arm(0);
                    }
                    if (0){
                        if (++g_wc_after == 40){
                            void watch_dump(const char*, int);
                            void watch_arm(uint32_t);
                            watch_dump("constant block writer", 24);
                            watch_arm(0);              /* stop watching */
                            g_wc_armed = 0;
                        }
                    }
                    /* c->eip = just past the guest instruction that called
                     * SetVertexShaderConstantF (POP32'd on entry to com_call) */
                    static uint32_t caller[8]; static int ncall=0;
                    int seen=0;
                    for (int q=0;q<ncall;q++) if (caller[q]==c->eip) seen=1;
                    if (!seen && ncall<8){ caller[ncall++]=c->eip;
                        fprintf(stderr,"  [matrix-BAD] pd=%08x  caller return=0x%08x  n=%u\n",
                                pd, c->eip, n);
                        /* The caller uses an ebp-based frame and ebp is live:
                         * [ebp-8] = parameter descriptor (see 0x00669d77). */
                        /* which heap block is pd in? (header: +0 size, +4 0xA110C8ED) */
                        for (uint32_t bp = (pd & ~15u); bp >= 0x10000000u; bp -= 16u){
                            if (!mem_is_committed(bp+4)) break;
                            if (MR32(bp+4) == 0xA110C8EDu){
                                uint32_t bsz = MR32(bp);
                                fprintf(stderr,"      pd block: start=%08x size=%u  pd offset=%d\n",
                                        bp+16u, bsz, (int)(pd - (bp+16u)));
                                fprintf(stderr,"      first 64 bytes of the block:");
                                for (int q=0;q<64;q++){ if(q%32==0) fprintf(stderr,"\n        ");
                                    fprintf(stderr,"%02x ", MR8(bp+16u+q)); }
                                fprintf(stderr,"\n        ascii: ");
                                for (int q=0;q<64;q++){ uint8_t ch=MR8(bp+16u+q);
                                    fputc((ch>=32&&ch<127)?ch:'.', stderr); }
                                fprintf(stderr,"\n");
                                break;
                            }
                        }
                        /* Set a watchpoint to catch the next write:
                         * the block is refilled every frame, so setting
                         * it now is enough. */
                        if (ENVC("WATCHCONST")){
                            void watch_arm(uint32_t);
                            watch_arm(pd + 16u);
                            g_wc_armed = 1;
                        }
                        /* Search memory for the semantic hash (h=h*33+c): do the game
                         * side and the effect side hold the same value? */
                        /* Find the "WorldViewProj" string and the structures pointing at it:
                         * to see the parameter descriptor's type field directly. */
                        if (ENVC("FINDPARAM")){
                            static const char *needle = "WorldViewProj";
                            size_t nl = strlen(needle);
                            uint32_t found[8]; int nf = 0;
                            for (uint32_t a = 0x10000000u; a < 0x10400000u && nf < 8; a += 4){
                                if (!mem_is_committed(a + 32)) { a += 0x3FFCu; continue; }
                                if (!memcmp(g_mem + a, needle, nl) && MR8(a+nl) == 0)
                                    found[nf++] = a;
                            }
                            fprintf(stderr,"      'WorldViewProj' found: in %d places\n", nf);
                            for (int k = 0; k < nf; k++){
                                fprintf(stderr,"        @%08x\n", found[k]);
                                /* look for dwords pointing at this address */
                                int np = 0;
                                for (uint32_t a = 0x10000000u; a < 0x10400000u && np < 6; a += 4){
                                    if (!mem_is_committed(a + 4)) { a += 0x3FFCu; continue; }
                                    if (MR32(a) != found[k]) continue;
                                    np++;
                                    /* which field of a structure is the pointer in? try assuming +8 */
                                    for (int off = 0; off <= 0x10; off += 4){
                                        uint32_t base = a - (uint32_t)off;
                                        if (!mem_is_committed(base + 0x5F)) continue;
                                        fprintf(stderr,"          pointer@%08x (structure start %08x, field +%02x)"
                                                "  +54=%u +56=%u +04=%u +00=%u\n",
                                                a, base, off, MR16(base+0x54), MR16(base+0x56),
                                                MR32(base+4), MR32(base));
                                    }
                                }
                            }
                        }
                        uint32_t desc = mem_is_committed(c->ebp) ? MR32(c->ebp - 8u) : 0;
                        fprintf(stderr,"      ebp=%08x descriptor=%08x\n", c->ebp, desc);
                        if (desc && mem_is_committed(desc+0x5F)){
                            for (int rw2=0; rw2<0x60; rw2+=16){
                                fprintf(stderr,"        +%02x:", rw2);
                                for (int q=0;q<16;q++) fprintf(stderr," %02x", MR8(desc+rw2+q));
                                fprintf(stderr,"  ");
                                for (int q=0;q<16;q++){ uint8_t ch=MR8(desc+rw2+q);
                                    fputc((ch>=32&&ch<127)?ch:'.', stderr); }
                                fprintf(stderr,"\n");
                            }
                            fprintf(stderr,"        reg=%u count=%u flag30=%02x\n",
                                    MR16(desc+0x54), MR16(desc+0x56), MR8(desc+0x30));
                            for (int f=0; f<0x60; f+=4){
                                uint32_t v = MR32(desc+f);
                                if (v > 0x10000000u && v < 0x30000000u && mem_is_committed(v+15)){
                                    fprintf(stderr,"        [+%02x]->%08x (pd delta %+d):", f, v, (int)(v - pd));
                                    for (int q=0;q<16;q++) fprintf(stderr," %02x", MR8(v+q));
                                    fprintf(stderr,"  ");
                                    for (int q=0;q<16;q++){ uint8_t ch=MR8(v+q);
                                        fputc((ch>=32&&ch<127)?ch:'.', stderr); }
                                    fprintf(stderr,"\n");
                                }
                            }
                        }
                        for (uint32_t rw=0; rw<n && rw<13; rw++){
                            if (!mem_is_committed(pd+rw*16+15)) break;
                            fprintf(stderr,"      c%-2u %12.4g %12.4g %12.4g %12.4g\n", rw,
                                MRF32(pd+rw*16), MRF32(pd+rw*16+4),
                                MRF32(pd+rw*16+8), MRF32(pd+rw*16+12));
                        }
                        /* BEFORE the buffer: the game sometimes passes a pointer
                         * shifted backwards; the real data may be there */
                        if (pd >= 64 && mem_is_committed(pd-64)){
                            fprintf(stderr,"      --- 4 vec4 before pd ---\n");
                            for (int rw=-4; rw<0; rw++)
                                fprintf(stderr,"      c%-2d %12.4g %12.4g %12.4g %12.4g\n", rw,
                                    MRF32(pd+rw*16), MRF32(pd+rw*16+4),
                                    MRF32(pd+rw*16+8), MRF32(pd+rw*16+12));
                        }
                    }
                    static int bt=0;
                    if (ENVC("MATBT") && bt<2){ bt++;
                        fprintf(stderr,"  [matrix-BAD] pd=%08x, call stack:\n", pd);
                        guest_backtrace(c, 14); } }
                else { good++;
                       if (shown<3){ shown++;
                         fprintf(stderr,"  [matrix-GOOD] pd=%08x\n", pd);
                         for (int rw=0;rw<4;rw++)
                           fprintf(stderr,"      %9.4f %9.4f %9.4f %9.4f\n",
                             MRF32(pd+rw*16),MRF32(pd+rw*16+4),
                             MRF32(pd+rw*16+8),MRF32(pd+rw*16+12)); } }
                if (((good+bad+zero) % 20000)==0)
                    fprintf(stderr,"  [matrix] good=%llu bad=%llu zero=%llu\n",
                            (unsigned long long)good,(unsigned long long)bad,
                            (unsigned long long)zero);
            }
            if (ENVC("VSCDUMP") && sh<6 && sr==0 && n>=4 && pd && mem_is_committed(pd+63)){
                sh++;
                fprintf(stderr,"  [vsconst] esp=%08x pd=%08x sr=%u n=%u  stack:",
                        c->esp, pd, sr, n);
                for (int q=0;q<6;q++) fprintf(stderr," %08x", MR32(c->esp+4u*q));
                fprintf(stderr,"\n            raw@pd:");
                for (int q=0;q<16;q++){ if(q%8==0) fprintf(stderr,"\n              ");
                    fprintf(stderr," %08x", MR32(pd+4u*q)); }
                fprintf(stderr,"\n");
            }
            if (VB() && sh<8 && sr==0 && n>=4 && pd && mem_is_committed(pd+63)){
                sh++;
                fprintf(stderr,"  [vsconst] c0..c3 (StartRegister=%u, %u vectors):\n", sr, n);
                for (uint32_t rw=0; rw<4; rw++)
                    fprintf(stderr,"     [%8.3f %8.3f %8.3f %8.3f]\n",
                            MRF32(pd+rw*16), MRF32(pd+rw*16+4),
                            MRF32(pd+rw*16+8), MRF32(pd+rw*16+12));
            }
            r=0; }
        else if (MID(SetStreamSource)){
            /* (this, StreamNumber, pStreamData, OffsetInBytes, Stride) */
            if (A(c,1)==0u){ g_ss_vb=A(c,2); g_ss_off=A(c,3); g_ss_stride=A(c,4); }
            if (A(c,1) < 4u){ g_ss_n_vb[A(c,1)]=A(c,2); g_ss_n_off[A(c,1)]=A(c,3);
                              g_ss_n_stride[A(c,1)]=A(c,4); }
            if (A(c,1) < 4u) bind_set(&g_bind_vb[A(c,1)], A(c,2));
            r=0; }
        else if (MID(SetIndices)){ g_ib_obj=A(c,1); bind_set(&g_bind_ib, A(c,1)); r=0; }
        else if (MID(SetPixelShaderConstantF)){
            /* (this, StartRegister, pConstantData, Vector4fCount) */
            uint32_t sr2=A(c,1), pd2=A(c,2), n2=A(c,3);
            if (sr2+n2 > g_psc_max) g_psc_max = sr2+n2;
            if (sr2+n2 > 32u) g_psc_drop++;
            for (uint32_t q4=0; q4<n2 && sr2+q4<32u; q4++){
                uint32_t off = pd2 + 16u*q4;
                if (!pd2 || !mem_is_committed(off+15)) break;
                for (int c4=0;c4<4;c4++) g_psc[sr2+q4][c4] = MRF32(off+4u*(uint32_t)c4);
            }
            r=0; }
        
        else if      (MID(TestCooperativeLevel)){
            g_tcl_n++;
            /* Device loss (fullscreen switch): as on D3D9 the game releases
             * its D3DPOOL_DEFAULT resources and calls Reset. */
            r = atomic_load(&g_lost) ? 0x88760869u /* D3DERR_DEVICENOTRESET */ : 0u;
            if (r && g_tcl_lost_n++ < 4) fprintf(stderr,"com: TestCooperativeLevel -> DEVICENOTRESET\n"); }
        else if (MID(GetAvailableTextureMem)) r=256u*1024u*1024u;
        else if (MID(GetDeviceCaps)){ uint32_t pc=A(c,1); if(pc) fill_caps(pc); r=0; }
        else if (MID(GetDirect3D)){ uint32_t p=A(c,1); if(p) MR32(p)=g_d3d9; com_addref(g_d3d9); r=0; }
        else if (MID(GetDisplayMode)){
            /* Must be the CURRENT size; with a fixed 1280x720 the game's
             * settings screen could not find the selected row in the list.
             * For the same reason, when the device is larger than the game
             * thinks (Retina scale, NFSRES) we report the size the game ITSELF
             * picked, not the real one (e.g. 2448x1836): that is not in its table. */
            uint32_t pm=A(c,2);
            uint32_t dmw = g_req_w ? g_req_w : g_bb_w;
            uint32_t dmh = g_req_h ? g_req_h : g_bb_h;

            if(pm){mem_commit(pm,16);MR32(pm)=dmw;MR32(pm+4)=dmh;
                   MR32(pm+8)=60;MR32(pm+12)=22;} r=0; }
        else if (MID(Clear)){
            /* Clear(this,Count,pRects,Flags,Color,Z,Stencil) -> Color = arg4 */
            /* Flags: 1=TARGET 2=ZBUFFER 4=STENCIL; Z = arg5 (float) */
            if (drawlog_here())
                fprintf(stderr, "  [drawlog] Clear count=%u flags=0x%x color=0x%08x rt=%u zid=%u %ux%u eip=0x%08x\n",
                        A(c,1), A(c,3), A(c,4), g_cur_rt, g_cur_zid, g_bb_w, g_bb_h, c->eip);
            if (metal_available()){
                void metal_clear_target_ex(unsigned, unsigned, float);
                uint32_t zb = A(c,5); float zf; memcpy(&zf, &zb, 4);
                metal_set_clear_color(A(c,4)); metal_clear_target_ex(A(c,4), A(c,3), zf); }
            r=0; }
        else if (MID(BeginScene)){ if (drawlog_here())
                fprintf(stderr, "  [drawlog] BeginScene rt=%u eip=0x%08x\n", g_cur_rt, c->eip);
            if (metal_available()) metal_begin_frame(); r=0; }
        else if (MID(EndScene)){ if (drawlog_here())
                fprintf(stderr, "  [drawlog] EndScene rt=%u eip=0x%08x\n", g_cur_rt, c->eip);
            r=0; }
        else if (MID(Present)){ g_present_no++;
            /* card t_e45b2718: quem chama Present na janela do join (351..405)?
             * O frame do front end (sub_00406eca) esta' parado (frames=349), e
             * mesmo assim presents 352..401 acontecem: nomear o chamador. */
            { const char *jw = ENVC("PRESENTWHO");
              if (jw && *jw && g_present_no >= 351u && g_present_no <= 405u){
                  fprintf(stderr, "[preswho] #%u eip=0x%08x esp=0x%08x", g_present_no,
                          c->eip, c->esp);
                  for (int i = 1; i <= 6; i++){
                      uint32_t a = c->esp + 4u*(uint32_t)i;
                      if (!mem_is_committed(a)) break;
                      fprintf(stderr, " r%d=0x%08x", i, MR32(a));
                  }
                  fprintf(stderr, "\n"); fflush(stderr); } }
            com_pp_note(1);   /* card t_f0fe5666: device Present, per thread */
            /* F2 evidence: the gate is "the renderer calls Present".  COMTRACE
             * skips Present on purpose (the NFSU2 build calls it 60x/s), so log
             * it explicitly for the first frames / when asked. */
            if (g_present_no <= 3 || ENVC("F2_PRESENTLOG"))
                fprintf(stderr, "com: IDirect3DDevice9::Present #%u (slot 0x44) -> S_OK\n", g_present_no);
            /* card F4: input tick (see g_swap_present_seen). */
            if (!g_swap_present_seen){ void bfh_input_on_present(CPU*); bfh_input_on_present(c); }
            if (!getenv("F2_BARE")){
                { extern void autotest_on_present(CPU*); autotest_on_present(c); }
                { void watchdog_on_present(void); watchdog_on_present(); }
                if (!getenv("F2_NODISCORD")){ extern void discord_on_present(void); discord_on_present(); }
                texrep_frame();
                { extern void guest_cpu_mark(void); guest_cpu_mark(); }
            }
            /* card F4: the frame clock (FETICK/FIXFRAMETIME) -- this path is
             * the one BFH actually presents through, so the tick runs here.
             * (It used to be only in the device's Present, which this game
             * never calls; see com_frame_tick.) */
            if (!g_swap_present_seen) com_frame_tick();
            /* DATADIFF: which global variables change between two
             * frames?  A frozen counter/clock shows up directly. */
            { const char *dd2 = ENVC("DATADIFF");
              static uint8_t *snap = 0; static int taken = 0;
              const uint32_t DLO = 0x007E0000u, DHI = 0x008A0000u;
              if (dd2 && *dd2){
                  uint32_t at = (uint32_t)atoi(dd2);
                  if (!taken && g_present_no == at){
                      snap = malloc(DHI - DLO);
                      if (snap){ memcpy(snap, g_mem + DLO, DHI - DLO); taken = 1;
                                 fprintf(stderr,"  [diff] frame %u: snapshot taken\n", at); }
                  } else if (taken == 1 && g_present_no == at + 600u){
                      taken = 2; int n = 0;
                      fprintf(stderr,"  [diff] changed between frames %u and %u:\n", at, at+600u);
                      for (uint32_t o = 0; o + 4 <= DHI - DLO; o += 4){
                          uint32_t oldv, newv;
                          memcpy(&oldv, snap + o, 4);
                          memcpy(&newv, g_mem + DLO + o, 4);
                          if (oldv == newv) continue;
                          if (++n > 40) break;
                          float fo, fn2; memcpy(&fo,&oldv,4); memcpy(&fn2,&newv,4);
                          fprintf(stderr,"     0x%08x: %10u -> %-10u  (%g -> %g)\n",
                                  DLO + o, oldv, newv, (double)fo, (double)fn2);
                      }
                      fprintf(stderr,"  [diff] changed dwords in total (first 40 shown)\n");
                  }
              } }
            /* FORCESWITCH: we were stuck at the splash.  Trigger the
             * transition by hand and measure whether the next screen
             * (profile / main menu) loads.  DIAGNOSTIC only. */
            { const char *fs2 = ENVC("FORCESWITCH");
              static int fired = 0;
              extern uint32_t g_fe_mgr;
              if (fs2 && *fs2 && !fired && g_present_no >= 2500u && g_fe_mgr){
                  fired = 1;
                  uint32_t from = 0x0078ea60u;              /* UG_LS_Splash.fng */
                  uint32_t to   = (atoi(fs2) == 2) ? 0x0078f530u   /* UI_Main.fng */
                                                   : 0x0078ea4cu;  /* MC_Background.fng */
                  fprintf(stderr,"  [force] SwitchFEngPackages(manager=%08x, \"%s\" -> \"%s\")\n",
                          g_fe_mgr, (const char*)(g_mem+from), (const char*)(g_mem+to));
                  { CPU save = *c;
                    if (atoi(fs2) == 3){
                        /* sub_004c4f50(current_package_name, 0): advances the
                         * boot flow; finds the target in its own list
                         * and switches BY LOADING it. */
                        PUSH32(0u); PUSH32(from);
                        PUSH32(0xDEADBEEFu);
                        dispatch_indirect(c, 0x004c4f50u);
                    } else {
                        PUSH32(to); PUSH32(from);
                        PUSH32(0xDEADBEEFu);
                        c->ecx = g_fe_mgr;
                        dispatch_indirect(c, 0x0051cba0u);
                    }
                    *c = save; }
                  fprintf(stderr,"  [force] call returned\n");
              } }
            /* BOOTFLOW: walk the preload flow list (0x836488).
             * Shows directly what the splash screen is waiting for. */
            if (ENVC("BOOTFLOW") && (g_present_no % 900u) == 5u){
                uint32_t head = mem_is_committed(0x00836488u) ? MR32(0x00836488u) : 0;
                { /* Front-end clock chain:
                   *   [0x865194] = frame delta (dt, seconds)
                   *   [0x865140] = accumulator remainder
                   *   [0x8651a8] = front-end tick (dt rounded to 60 Hz)
                   * Animations and timed screen transitions hang off this tick. */
                  fprintf(stderr,"  [fe-clock] frame %u: dt(865194)=%g  left(865140)=%g"
                          "  TICK(8651a8)=%d  frame(865148)=%d  target(865558)=%g\n", g_present_no,
                          mem_is_committed(0x00865194u)?(double)MRF32(0x00865194u):-1.0,
                          mem_is_committed(0x00865140u)?(double)MRF32(0x00865140u):-1.0,
                          mem_is_committed(0x008651a8u)?(int)MR32(0x008651a8u):-1,
                          mem_is_committed(0x00865148u)?(int)MR32(0x00865148u):-1,
                          mem_is_committed(0x00865558u)?(double)MRF32(0x00865558u):-1.0);
                  { uint64_t host_us(void);
                    uint64_t t1 = host_us(); volatile int sp=0;
                    for (int q=0;q<200000;q++) sp+=q;
                    uint64_t t2 = host_us();
                    { /* __ftol (sub_0075bed4) accuracy: call it with
                       * ST(0)=value and compare the result.  The only suspect
                       * primitive in the frame-delta chain. */
                      static int ft_done = 0;
                      if (!ft_done){ ft_done = 1;
                        const double tv[5] = { 90.5, 15.5, 1.5, 0.5, 30000.5 };
                        for (int q = 0; q < 5; q++){
                            CPU sv = *c;
                            c->top = (c->top - 1) & 7; c->st[c->top] = tv[q];
                            PUSH32(0xDEADBEEFu);
                            dispatch_indirect(c, 0x0075bed4u);
                            fprintf(stderr,"           __ftol(%g) = %d %s\n",
                                    tv[q], (int)c->eax,
                                    ((int)c->eax == (int)tv[q]) ? "" : "  <-- WRONG");
                            *c = sv;
                        } } }
                    fprintf(stderr,"           STEP esi(86513c)=%d  left after int2(865144)=%g\n",
                            mem_is_committed(0x0086513cu)?(int)MR32(0x0086513cu):-1,
                            mem_is_committed(0x00865144u)?(double)MRF32(0x00865144u):-1.0);
                    { /* sub_0057ead0 writes the measured frame time every
                       * frame to 0x8647a8 + (frame%100)*16 + 4. */
                      uint32_t fr = mem_is_committed(0x00865148u)?MR32(0x00865148u):0;
                      fprintf(stderr,"           MEASURED frame time (last 4 frames):");
                      for (int q=0;q<4;q++){
                          uint32_t idx = (fr - (uint32_t)q) % 100u;
                          uint32_t a4 = 0x008647a8u + idx*16u + 4u;
                          fprintf(stderr,"  %g", mem_is_committed(a4)?(double)MRF32(a4):-1.0);
                      }
                      fprintf(stderr,"\n"); }
                    fprintf(stderr,"           ms/tick(828028)=%g  shift(8284e4)=%u\n",
                            mem_is_committed(0x00828028u)?(double)MRF32(0x00828028u):-1.0,
                            mem_is_committed(0x008284e4u)?MR32(0x008284e4u):0);
                    fprintf(stderr,"           QPC divisor(8284e4)=%u  scale(78435c)=%g"
                            "  host_us within the frame: %llu -> %llu (delta %llu us)\n",
                            mem_is_committed(0x008284e4u)?MR32(0x008284e4u):0,
                            mem_is_committed(0x0078435cu)?(double)MRF32(0x0078435cu):0.0,
                            (unsigned long long)t1,(unsigned long long)t2,
                            (unsigned long long)(t2-t1)); }
                  fprintf(stderr,"           input(7fb714)=%g  mode(7fb700)=%u  left2(865144)=%g\n",
                          mem_is_committed(0x007fb714u)?(double)MRF32(0x007fb714u):-1.0,
                          mem_is_committed(0x007fb700u)?MR32(0x007fb700u):0,
                          mem_is_committed(0x00865144u)?(double)MRF32(0x00865144u):-1.0); }
                { /* Game clock: sub_0057a1a0 => [0x865134] * constant.
                   * If this counter does not advance, front-end animations freeze. */
                  fprintf(stderr,"  [gameclock] tick(865134)=%d  (865138)=%08x  sel(7fb700)=%u"
                          "  scale=%g/%g  fe_t(864720)=%g\n",
                          mem_is_committed(0x00865134u)?(int)MR32(0x00865134u):-1,
                          mem_is_committed(0x00865138u)?MR32(0x00865138u):0,
                          mem_is_committed(0x007fb700u)?MR32(0x007fb700u):0,
                          mem_is_committed(0x007851c0u)?(double)MRF32(0x007851c0u):0.0,
                          mem_is_committed(0x007875bcu)?(double)MRF32(0x007875bcu):0.0,
                          mem_is_committed(0x00864720u)?(double)MRF32(0x00864720u):0.0); }
                { uint64_t host_us(void); uint32_t host_ms(void);
                  fprintf(stderr,"  [clock] frame %u: host_us=%llu  host_ms=%u\n",
                          g_present_no, (unsigned long long)host_us(), host_ms()); }
                fprintf(stderr,"  [preload] frame %u  list=%08x  flag(83648c)=%u  (836498)=%08x\n",
                        g_present_no, head,
                        mem_is_committed(0x0083648cu) ? MR8(0x0083648cu) : 999u,
                        mem_is_committed(0x00836498u) ? MR32(0x00836498u) : 0);
                if (head && mem_is_committed(head+0x40u)){
                    for (uint32_t q = 0; q < 0x40u; q += 4u){
                        uint32_t V = MR32(head+q);
                        const char *t = 0;
                        if (V > 0x10000u && mem_is_committed(V+40u)){
                            const char *z = (const char*)(g_mem+V);
                            int ok=1, L=0;
                            while (L<38 && z[L]){ unsigned char ch=(unsigned char)z[L];
                                if (ch<0x20u||ch>0x7Eu){ ok=0; break; } L++; }
                            if (ok && L>=3 && z[L]==0) t = z;
                        }
                        fprintf(stderr,"      +%02x = %08x%s%s\n", q, V,
                                t ? "  -> " : "", t ? t : "");
                    }
                }
            }
            /* FLOWLOG: read the game's own flow tracker.
             * 0x86549c and 0x864f88 hold the NAME of the step running now. */
            if (ENVC("FLOWLOG") && (g_present_no % 500u) == 1u){
                static char last[160] = {0};
                char cur[160]; cur[0] = 0;
                uint32_t gl[2] = { 0x0086549cu, 0x00864f88u };
                for (int q = 0; q < 2; q++){
                    const char *t = "(?)";
                    if (mem_is_committed(gl[q]+3)){
                        uint32_t P = MR32(gl[q]);
                        if (P > 0x10000u && mem_is_committed(P+2)) t = (const char*)(g_mem+P);
                    }
                    strncat(cur, t, 70);
                    strncat(cur, " | ", 4);
                }
                if (strcmp(cur, last)){
                    snprintf(last, sizeof last, "%s", cur);
                    fprintf(stderr,"  [flow] frame %u: %s  flag(865498)=%u (8654a4)=%u\n",
                            g_present_no, cur,
                            mem_is_committed(0x00865498u)?MR8(0x00865498u):999u,
                            mem_is_committed(G_FLOW)?MR32(G_FLOW):999u);
                }
            }
            /* PRESENTBT: work out the structure of the main loop. */
            { const char *pb = ENVC("PRESENTBT");
              static int nb = 0;
              if (pb && nb < 2 && g_present_no >= (uint32_t)atoi(pb)){ nb++;
                  fprintf(stderr,"  [main-loop] Present #%u:\n", g_present_no);
                  guest_backtrace(c, 26); } }
            /* To measure the steady state: at the given frame, reset
             * coverage and start the sampler.  That shows "what is running
             * now" rather than "everything since startup". */
            { static int done = 0; const char *ra2 = ENVC("COVRESET_AT");
              uint32_t at = ra2 ? (uint32_t)atoi(ra2) : 0;
              if (!done && at && g_present_no >= at){ done = 1;
                  cov_reset();
                  fprintf(stderr,"  [measure] frame %u: coverage reset, sampler started\n",
                          g_present_no); }
              }
            g_present++;
            /* card t_f3f2907e: o tick do relogio virtual fecha o frame.  Aqui
             * ele so' roda quando o jogo usa o Present do DEVICE; se quem
             * apresenta e' o swap chain (o caso do BFH) o tick esta' no handler
             * IF_SWAPCHAIN e este fica desligado para nao fechar o frame duas
             * vezes. */
            if (!g_swap_present_seen){ void vclock_tick(void); vclock_tick(); }
            /* Game speed = real fps / 60, so throttle the frame to 60 Hz
             * (DEFAULT: NO throttle; PACE60=1 locks it to 60 Hz). */
            { void frame_pace(void); frame_pace(); }
            /* COVRESET=<Present#>: reset coverage from that frame on so the
             * report shows ONLY the code that runs in the steady state. */
            { const char *cr = ENVC("COVRESET");
              if (cr && g_present_no == (uint32_t)atoi(cr)){
                  void cov_reset(void); cov_reset();
                  fprintf(stderr,"  coverage reset (Present %u)\n", g_present_no);
              } }
            if (metal_available()) metal_present();
            { extern int g_perflog; void perflog_guest_frame(void);
              if (g_perflog) perflog_guest_frame(); }
            { void mprot_rearm(void); mprot_rearm(); }
            /* the wait for the next frame's slot, before the game reads its input (framerate.c) */
            { void hfr_after_present(void); hfr_after_present(); }
            /* The game's own slot pools: an exhausted one prints its name in
             * red on screen.  List 0x828538 (tail) -> +4 (previous) ... 0x828534. */
            if (ENVC("POOLS") && (g_present_no % 150) == 20){
                fprintf(stderr,"  --- slot pools (list head 0x828530=%u) ---\n",
                        mem_is_committed(0x828530u) ? MR32(0x828530u) : 0xFFFFFFFFu);
                /* pools known directly: EventHandler (0x883e38), Event (0x883e34?) */
                { uint32_t known[] = {0x883e38u, 0x883e34u};
                  for (int q=0;q<2;q++){
                    if (!mem_is_committed(known[q]+4)) continue;
                    uint32_t po = MR32(known[q]);
                    if (!po || !mem_is_committed(po+0x2f)) continue;
                    uint32_t np2 = MR32(po+0x0c);
                    char nm3[48]; nm3[0]=0;
                    if (np2 && mem_is_committed(np2))
                        for (int k2=0;k2<40;k2++){ uint8_t ch=MR8(np2+k2);
                            if (ch<32||ch>126){ nm3[k2]=0; break; } nm3[k2]=(char)ch; nm3[k2+1]=0; }
                    fprintf(stderr,"    [0x%08x] %-24s capacity=%u free=%u element=%u"
                            "  (+08=%u +10=%u +18=%u +1c=%u)\n",
                            known[q], nm3, MR32(po+0x24), MR32(po+0x2c), MR32(po+0x28),
                            MR32(po+8), MR32(po+0x10), MR32(po+0x18), MR32(po+0x1c));
                  } }
                uint32_t n2 = mem_is_committed(0x828538u) ? MR32(0x828538u) : 0;
                int guard2 = 0;
                while (n2 && n2 != 0x828534u && guard2++ < 400){
                    if (!mem_is_committed(n2+0x2f)) break;
                    uint32_t nameptr = MR32(n2+0x0c);
                    uint32_t cap = MR32(n2+0x24), esz = MR32(n2+0x28), fr = MR32(n2+0x2c);
                    char nm2[48]; nm2[0]=0;
                    if (nameptr && mem_is_committed(nameptr))
                        for (int q=0;q<40;q++){ uint8_t ch=MR8(nameptr+q);
                            if (ch<32||ch>126){ nm2[q]=0; break; } nm2[q]=(char)ch; nm2[q+1]=0; }
                    if (cap && cap < 100000u)
                        fprintf(stderr,"    %-28s capacity=%-6u free=%-6u element=%u%s\n",
                                nm2, cap, fr, esz, (fr==0)?"   <<< EXHAUSTED":"");
                    n2 = MR32(n2+4);
                }
            }
            if (g_present_no == 100){
                if (ENVC("HASHSCAN")){
                    static const uint32_t want[] = {0x3EE7363Fu, 0x04191C37u};
                    static const char *nmz[] = {"WORLDVIEWPROJECTION","TEXTUREOFFSET"};
                    for (int hz=0; hz<2; hz++){
                        int cnt=0; uint32_t first[6]; int nf2=0;
                        for (uint32_t a=0x10000000u; a<0x10800000u; a+=4){
                            if (!mem_is_committed(a+4)){ a += 0x3FFCu; continue; }
                            if (MR32(a)==want[hz]){ cnt++; if(nf2<6) first[nf2++]=a; }
                        }
                        fprintf(stderr,"  [hash] %-20s 0x%08X -> in %d places:",
                                nmz[hz], want[hz], cnt);
                        for (int q=0;q<nf2;q++) fprintf(stderr," %08x", first[q]);
                        fprintf(stderr,"\n");
                    }
                }
            }
            /* RESETAT=<frame>: cause a device loss at that frame (test) */
            { const char *ra = ENVC("RESETAT");   /* several frames, comma-separated */
              int hitr = 0;
              for (const char *q = ra; q && *q; ){ if ((uint32_t)atoi(q) == g_present_no) hitr = 1;
                  while (*q && *q != ',') q++; if (*q) q++; }
              if (hitr){
                  fprintf(stderr,"com: RESETAT: device lost at frame %u\n", g_present_no);
                  com_request_reset(); } }
            r=0;
            if (atomic_load(&g_lost)){ r = 0x88760868u;   /* D3DERR_DEVICELOST */
                if (g_lost_presents++ < 4) fprintf(stderr,"com: Present -> DEVICELOST\n"); }
            }
        else if (MID(StretchRect)){
            /* (this, pSrcSurface, pSrcRect, pDstSurface, pDstRect, Filter)
             * had NEVER been implemented (measured: 2261 calls in a session).
             * The game uses it to copy the scene from the back buffer into a
             * texture; post-processing (bleach bypass / motion blur / DOF)
             * reads from that texture.  Without the copy the source stayed
             * empty and the composite came out BLACK -- that was why the main
             * menu went completely dark at high detail.
             * Surface layout: +28 = Metal texture id, +40 = origin
             * (1 = back buffer, 2 = texture surface, 4 = active target). */
            uint32_t ss=A(c,1), ds=A(c,3);
            uint32_t stex = (ss && mem_is_committed(ss+31)) ? MR32(ss+28) : 0u;
            uint32_t dtex = (ds && mem_is_committed(ds+31)) ? MR32(ds+28) : 0u;
#ifdef __wasm__
            /* Cube surfaces share a texture id; preserve the selected face
             * in the ordered copy record, as SetRenderTarget already does. */
            if (stex && ss && mem_is_committed(ss+47)) stex |= (MR32(ss+44) & 7u) << 16;
            if (dtex && ds && mem_is_committed(ds+47)) dtex |= (MR32(ds+44) & 7u) << 16;
#endif
            if (stex == 27u || dtex == 27u){
                static int n27 = 0;
                if (n27 < 60){ n27++;
                    uint32_t so27=(ss&&mem_is_committed(ss+43))?MR32(ss+40):0;
                    uint32_t do27=(ds&&mem_is_committed(ds+43))?MR32(ds+40):0;
                    fprintf(stderr,"  [blit27] #%d present=%u origem tex=%u org=%u (%ux%u) -> destino tex=%u org=%u (%ux%u)\n",
                            n27, g_present_no, stex, so27, ss?MR32(ss+4):0, ss?MR32(ss+8):0,
                            dtex, do27, ds?MR32(ds+4):0, ds?MR32(ds+8):0); }
            }
            if (ENVC("BLITLOG")){
                static int nb2=0;
                if (nb2 < 8){ nb2++;
                    uint32_t so=(ss&&mem_is_committed(ss+43))?MR32(ss+40):0;
                    uint32_t doo=(ds&&mem_is_committed(ds+43))?MR32(ds+40):0;
                    fprintf(stderr,"  [blit] source tex=%u origin=%u (%ux%u) -> target tex=%u origin=%u (%ux%u)\n",
                            stex, so, ss?MR32(ss+4):0, ss?MR32(ss+8):0,
                            dtex, doo, ds?MR32(ds+4):0, ds?MR32(ds+8):0); }
            }
            /* A source rectangle (the cover shoot's picture, 0x5C3120: the
             * middle of the screen) is in the screen the game believes it has
             * (g_req_w x g_req_h), whose 640x480 menus res_pick shows in the
             * middle of the back buffer, ws_ui_x/y of its size: one from the
             * back buffer is mapped the same way.  The destination is whole. */
            uint32_t srp = A(c,2);
            int sr[4], *srq = NULL;
            if (srp && mem_is_committed(srp+15)){
                for (int k = 0; k < 4; k++) sr[k] = (int)MR32(srp + 4u*(uint32_t)k);
                uint32_t so = (ss && mem_is_committed(ss+43)) ? MR32(ss+40) : 0;
                if (so == 1u && g_req_w && g_req_h){
                    float ux = ws_ui_x(), uy = ws_ui_y();
                    for (int k = 0; k < 4; k += 2){
                        sr[k]   = (int)lroundf((float)g_bb_w * (0.5f + ((float)sr[k]   / (float)g_req_w - 0.5f) * ux));
                        sr[k+1] = (int)lroundf((float)g_bb_h * (0.5f + ((float)sr[k+1] / (float)g_req_h - 0.5f) * uy));
                    }
                }
                srq = sr;
            }
#ifdef __wasm__
            int split_blur_region(uint32_t, uint32_t, uint32_t, uint32_t, int *);
            if (!srp && !A(c,4) && split_blur_region(A(c,0), ss, ds, A(c,5), sr)) srq = sr;
#endif
            if (metal_available() && (stex || dtex) && stex != dtex){
                void metal_blit_rect(unsigned,unsigned,const int*);
                metal_blit_rect(stex, dtex, srq);
            }
            r=0; }
        else if (MID(SetRenderTarget)){
            if (ENVC("CUBELOG")){
                static unsigned n3 = 0;
                uint32_t sf2 = A(c,2);
                if (n3 < 8 && sf2 && mem_is_committed(sf2+43) && MR32(sf2+40)==2u){
                    n3++;
                    fprintf(stderr,"  [cube] SetRenderTarget CUBE FACE 0x%08x\n", sf2);
                }
            }
            /* (this, RenderTargetIndex, pRenderTarget) */
            uint32_t idx=A(c,1), surf=A(c,2);
            if (drawlog_here())
                fprintf(stderr, "  [drawlog] SetRenderTarget idx=%u surf=0x%08x tid=%u type=%u %ux%u rt=%u eip=0x%08x\n",
                        idx, surf,
                        (surf && mem_is_committed(surf+35)) ? MR32(surf+28) : 0u,
                        (surf && mem_is_committed(surf+43)) ? MR32(surf+40) : 0u,
                        (surf && mem_is_committed(surf+11)) ? MR32(surf+4) : 0u,
                        (surf && mem_is_committed(surf+11)) ? MR32(surf+8) : 0u,
                        g_cur_rt, c->eip);
            if (idx < 4u) bind_set(&g_bind_rt[idx], surf);
            if (idx==0 && metal_available()){
                uint32_t tid = (surf && mem_is_committed(surf+35)) ? MR32(surf+28) : 0;
                { static uint64_t org[8]; static int shown=0;
                  uint32_t o5 = (surf && mem_is_committed(surf+43)) ? MR32(surf+40) : 7;
                  if (o5 < 8) org[o5]++;
                  if (ENVC("RTLOG") && !shown && (org[0]+org[1]+org[2]+org[3]+org[4]+org[7]) % 400 == 0){
                    fprintf(stderr,"  [RT] origin counts: none=%llu backbuf=%llu surfaceLvl=%llu"
                            " created=%llu getRT=%llu unknown=%llu\n",
                            (unsigned long long)org[0],(unsigned long long)org[1],
                            (unsigned long long)org[2],(unsigned long long)org[3],
                            (unsigned long long)org[4],(unsigned long long)org[7]); } }
                uint32_t face = (surf && mem_is_committed(surf+47)) ? MR32(surf+44) : 0u;
                { /* RTMAP=27:26 — remapeia o alvo para TESTE: se a segunda metade do
                   * mapa (chunks #33..#64) deveria cair no mesmo alvo da primeira,
                   * forcar aqui deve completar o mapa na tela. */
                  const char *rm = ENVC("RTMAP");
                  unsigned ra = 0, rb = 0;
                  if (rm && *rm && sscanf(rm, "%u:%u", &ra, &rb) == 2 && tid == ra){
                      static int nrm = 0; if (nrm < 8){ nrm++;
                          fprintf(stderr, "  [rtmap] alvo %u remapeado para %u (present %u)\n", tid, rb, g_present_no); }
                      tid = rb; } }
                g_cur_rt = tid;
                metal_set_render_target(tid | ((face & 7u) << 16));
#ifdef __wasm__
                { uint32_t region[4]; int split_backbuffer_region(uint32_t, uint32_t[4]);
                  void web_set_viewport(unsigned, unsigned, unsigned, unsigned, float, float);
                  if (split_backbuffer_region(surf, region)) web_set_viewport(region[0], region[1], region[2], region[3], 0.f, 1.f); }
#endif
                if (tid) g_rt_set++; else g_rt_screen++;
            }
            r=0; }
        else if (MID(SetTransform)){
            static int nt=0;
            uint32_t ty=A(c,1), mp=A(c,2);
            /* R200: keep what the game declares.  This is the signal that
             * separates UI from world in D3D9's fixed-function pipeline, and
             * until now the HLE threw it away (r=0, nothing stored), so the
             * only way to tell the two spaces apart was the vertex data. */
            if (mp && mem_is_committed(mp+63)){
                int sl = (ty == 2u) ? 0 : (ty == 3u) ? 1 : (ty >= 256u && ty <= 259u) ? 2 : -1;
                if (sl >= 0){
                    g_cz_xf[sl]++;
                    for (int k2 = 0; k2 < 16; k2++) g_xf_m[sl][k2] = MRF32(mp + 4u*(unsigned)k2);
                    g_xf_site[sl] = c->eip;
                    /* a degenerate (all-zero) matrix is not a camera: only flag
                     * it for the report when it can actually transform */
                    g_xf_seen[sl] = (g_xf_m[sl][3] != 0.f || g_xf_m[sl][7] != 0.f ||
                                     g_xf_m[sl][11] != 0.f || g_xf_m[sl][15] != 0.f);
                }
            }
            /* XFORMAT=<frame>: ALL SetTransform calls of that frame only. */
            { static long xa = -2; if (xa == -2){ const char *e = ENVC("XFORMAT"); xa = e ? atol(e) : -1; }
              if (xa >= 0 && (long)g_present_no == xa && mp && mem_is_committed(mp+63)){
                const char *tn = ty==2?"VIEW":(ty==3?"PROJECTION":(ty==256?"WORLD":"?"));
                fprintf(stderr,"  [xf@%ld] type=%u(%s) caller=0x%08x\n", xa, ty, tn, c->eip);
                for (int rw=0; rw<4; rw++)
                    fprintf(stderr,"      %10.4f %10.4f %10.4f %10.4f\n",
                            MRF32(mp+rw*16), MRF32(mp+rw*16+4),
                            MRF32(mp+rw*16+8), MRF32(mp+rw*16+12)); } }
            if (ENVC("XFORM") && nt<9 && mp && mem_is_committed(mp+63)){ nt++;
                const char *tn = ty==2?"VIEW":(ty==3?"PROJECTION":(ty==256?"WORLD":"?"));
                fprintf(stderr,"  [SetTransform] type=%u(%s)\n", ty, tn);
                for (int rw=0; rw<4; rw++)
                    fprintf(stderr,"      %10.4f %10.4f %10.4f %10.4f\n",
                            MRF32(mp+rw*16), MRF32(mp+rw*16+4),
                            MRF32(mp+rw*16+8), MRF32(mp+rw*16+12));
            }
            r=0; }
        else if (MID(SetViewport)){
            static int nv2=0;
            uint32_t vp2=A(c,1);
#ifdef __wasm__
            if (vp2 && mem_is_committed(vp2 + 23)){
                void web_set_viewport(unsigned, unsigned, unsigned, unsigned, float, float);
                int split_backbuffer_region(uint32_t, uint32_t[4]);
                uint32_t region[4];
                if (!MR32(vp2) && !MR32(vp2+4) && split_backbuffer_region(g_bind_rt[0], region))
                    web_set_viewport(region[0], region[1], region[2], region[3], MRF32(vp2+16), MRF32(vp2+20));
                /* The existing widescreen port uses a virtual 4:3 guest
                 * viewport (e.g. 1280x960 on a 1280x720 target). Its shaders
                 * already apply that correction. Only split cells describe
                 * physical target pixels; ordinary views fill their target
                 * (all zero, as SetRenderTarget leaves it, so draws still merge). */
                else web_set_viewport(0, 0, 0, 0, 0.f, 0.f);
            }
#endif
            if (ENVC("XFORM") && nv2<6 && vp2 && mem_is_committed(vp2+23)){ nv2++;
                fprintf(stderr,"  [SetViewport] x=%u y=%u g=%u y=%u minZ=%.3f maxZ=%.3f\n",
                        MR32(vp2), MR32(vp2+4), MR32(vp2+8), MR32(vp2+12),
                        MRF32(vp2+16), MRF32(vp2+20));
            }
            r=0; }
        else if (MID(SetVertexShaderConstantI)){
            uint32_t sr=A(c,1), pd=A(c,2), n=A(c,3);
            for (uint32_t k=0; k<n && sr+k<16; k++){
                uint32_t o=pd+16u*k;
                if (!mem_is_committed(o+15)) break;
                for (int j2=0;j2<4;j2++) g_vsk.i[sr+k][j2]=(int32_t)MR32(o+4u*j2);
            }
            r=0; }
        else if (MID(SetVertexShaderConstantB)){
            uint32_t sr=A(c,1), pd=A(c,2), n=A(c,3);
            for (uint32_t k=0; k<n && sr+k<16; k++){
                uint32_t o=pd+4u*k;
                if (!mem_is_committed(o+3)) break;
                g_vsk.b[sr+k]=(int32_t)MR32(o);
            }
            r=0; }
        else if (MID(SetVertexDeclaration)){ g_cur_decl=A(c,1); g_raw_decl=g_cur_decl; r=0; }
        else if (MID(Reset)){
            /* (this, D3DPRESENT_PARAMETERS*)
             * The game resets the device when resolution/graphics detail changes.
             * This method had NEVER been implemented; changing a setting crashed. */
            uint32_t pp3=A(c,1);
            if (pp3 && mem_is_committed(pp3+7)){
                uint32_t w3=MR32(pp3), h3=MR32(pp3+4);
                fprintf(stderr,"  [D3D] Reset: %ux%u\n", w3, h3);
                if (w3 > 8192u || h3 > 8192u) w3 = h3 = 0;   /* garbage size */
                /* The SAME rule as CreateDevice must apply: Reset used to
                 * pass the raw value through, so changing the resolution
                 * in game made the picture blurry again. */
                if (w3 && h3){ uint32_t d3w = w3, d3h = h3;
                    res_pick(w3, h3, &d3w, &d3h); w3 = d3w; h3 = d3h; }
                if (w3 && h3){ g_bb_w = w3; g_bb_h = h3; }
                if (w3 && h3){
                    void metal_want_size(unsigned,unsigned); metal_want_size(w3,h3);
                    if (metal_available()){ void metal_resize(unsigned,unsigned);
                                            metal_resize(w3,h3); } }
            }
            bb_multisample(pp3);
            g_resets++;
            /* The game must have released every render target before Reset
             * (D3D9 rule); release them on the Metal side too, otherwise every
             * resolution change leaked all of them. */
            if (metal_available()){ void metal_reset_rts(void); metal_reset_rts(); }
            if (atomic_exchange(&g_lost, 0))
                fprintf(stderr,"com: device loss closed by Reset (TCL %lu calls)\n", g_tcl_n);
            /* After Reset the state returns to defaults.  D3D9: target 0 goes
             * back to the back buffer, the Z surface to the IMPLICIT Z
             * (EnableAutoDepthStencil), and the game relies on that and never
             * sets either again.  On the Metal side the last target/Z used to
             * stay as it was.  The fullscreen switch hits Reset MID-FRAME via
             * the device-loss path: at that moment a draw into texture 7 with
             * no Z (NULL) was in progress (measured).  Afterwards the main
             * scene was drawn without a Z test -> car inside out, ground
             * reflection black.  Old behaviour: NORTRESET=1 (3/3 broken). */
            if (g_cur_zid != 1u)
                fprintf(stderr, "com: Reset: bound Z surface %u -> implicit Z\n", g_cur_zid);
            /* D3D9 Reset returns ALL device state (render/sampler/stage
             * states) to defaults and the game relies on it: it resets its
             * own state shadow too and never writes again the states it
             * thinks are "already set".  We kept the old values (a Reset
             * landing mid-frame leaked the current pass's state).  No
             * visible difference in the measured runs; done per the D3D9 rule. */
            if (!ENVC("NORSRESET")){
                memset(g_rs, 0, sizeof g_rs); g_rs_init = 0; g_rs_dirty = 1;
                memset(g_smp_raw, 0, sizeof g_smp_raw);
                memset(g_tss_raw, 0, sizeof g_tss_raw);
                for (int q7 = 0; q7 < 8; q7++) g_tss_raw[q7][11] = (uint32_t)q7;
                if (metal_available()){ rs_apply(); g_rs_dirty = 0; }
            }
            if (g_cur_rt)
                fprintf(stderr, "com: Reset: bound render target tex %u -> back buffer\n", g_cur_rt);
            if (!ENVC("NORTRESET")){
            g_cur_zid = 1;
            if (metal_available()){ void metal_set_zsurf(unsigned); metal_set_zsurf(1);
                                    metal_set_render_target(0); } }
            g_cur_tex = 0; g_cur_rt = 0; g_cur_ps_id = 0;
            for (int q6=0;q6<4;q6++) g_tex_stage[q6]=0;
            /* v12na: Reset also unbinds every texture, stream, index buffer,
             * render target and Z surface (D3D9), so the device's references
             * go and the game's releases can free them. */
            if (com_frees()){
                for (int q8 = 0; q8 < 8; q8++){ g_raw_tex[q8] = 0; bind_set(&g_bind_tex[q8], 0); }
                for (int q8 = 0; q8 < 4; q8++){ bind_set(&g_bind_vb[q8], 0); bind_set(&g_bind_rt[q8], 0); }
                bind_set(&g_bind_ib, 0); bind_set(&g_bind_ds, 0);
                g_ss_vb = 0; g_ib_obj = 0;
            }
            r=0; }
        else if (MID(SetFVF)){ g_cur_fvf=A(c,1); g_raw_fvf=g_cur_fvf; r=0; }
        else if (MID(CreateTexture)){
            /* (this,W,H,Levels,Usage,Format,Pool,ppTex,pShared) */
            uint32_t w=A(c,1), h=A(c,2), lev=A(c,3), usage=A(c,4), fmt=A(c,5), pool=A(c,6);
            /* With NFSRES active the game creates its post-processing
             * targets at the resolution IT believes in (1280x1024).  The
             * scene is drawn at 1920x1080, then copied into that smaller
             * target and scaled back up: both a resolution loss and a scaled
             * blit.  Pulling full-screen targets to the device size makes
             * the chain 1:1 from start to end. */
            if ((usage & 1u) && g_req_w && w == g_req_w && h == g_req_h){
                static int sr4 = 0;
                if (sr4 < 3){ sr4++;
                    fprintf(stderr,"  [RT-tex] %ux%u -> %ux%u (NFSRES)\n", w,h,g_bb_w,g_bb_h); }
                w = g_bb_w; h = g_bb_h;
            }
            uint32_t pp=A(c,7); uint32_t t=com_new(IF_TEX,160);   /* +64..+103: child surfaces */
            MR32(t+4)=w; MR32(t+8)=h; MR32(t+20)=fmt; MR32(t+24)=lev?lev:1u;
            /* HD build: reflection targets grow in Metal while the game keeps
             * seeing the old size (not compiled in the original build). */
            uint32_t mw = w, mh = h, mlev = lev ? lev : 1u;
            int ekind = (usage & 1u) ? enh_rt_size(c->eip, g_bb_w, g_bb_h, &mw, &mh) : ENH_NONE;
            /* Road reflection: full mip chain for the blur pass (see enhance.c). */
            if (ekind == ENH_ROAD){ mlev = 1u; for (uint32_t q = mw > mh ? mw : mh; q > 1u; q >>= 1) mlev++; }
            if (metal_available()){
                /* D3DUSAGE_RENDERTARGET = 1 */
                uint32_t tid = metal_create_texture_ex(mw,mh,mlev,fmt,(usage & 1u)?1u:0u);
                MR32(t+28)=tid;
                if (ekind == ENH_ROAD && tid){ void metal_hd_mark_road(unsigned,unsigned,unsigned);
                                               metal_hd_mark_road(tid, w, h); }
                if ((usage & 1u) && ENVC("RTIDLOG"))
                    fprintf(stderr,"  [RT-id] %ux%u (metal %ux%u) id=%u caller=0x%08x\n",
                            w, h, mw, mh, tid, c->eip);
                if (usage & 1u){ g_rt_tex++;
                    static int sr3=0;
                    if (sr3<6){ sr3++;
                        fprintf(stderr,"  [RT-tex] %ux%u fmt=%u levels=%u -> id=%u\n",
                                w,h,fmt,lev?lev:1u,tid); } }
                if (tid && !(usage & 1u)) texrep_created(tid, w, h, mlev, fmt, usage, pool);
                if (!tid){ g_tex_fail++;
                    static uint32_t bad[16]; static int nb=0; int seen=0;
                    for (int q=0;q<nb;q++) if (bad[q]==fmt) seen=1;
                    if (!seen && nb<16){ bad[nb++]=fmt;
                        fprintf(stderr,"  [tex] UNSUPPORTED format %u (0x%x) %ux%u usage=0x%x\n",
                                fmt, fmt, w, h, usage); }
                }
            }
            { static uint64_t fmt_hist[64]; static int sh=0;
              /* D3DFMT: 21=A8R8G8B8 22=X8R8G8B8 23=R5G6B5 25=A1R5G5B5 26=A4R4G4B4
                 827611204='DXT1' 861165636='DXT3' 894720068='DXT5' */
              const char *fn2 = "?";
              switch(fmt){ case 21: fn2="A8R8G8B8"; break; case 22: fn2="X8R8G8B8"; break;
                           case 23: fn2="R5G6B5"; break; case 25: fn2="A1R5G5B5"; break;
                           case 26: fn2="A4R4G4B4"; break; case 28: fn2="A8"; break;
                           case 0x31545844: fn2="DXT1"; break; case 0x33545844: fn2="DXT3"; break;
                           case 0x35545844: fn2="DXT5"; break; case 41: fn2="L8"; break; }
              if (fmt<64) fmt_hist[fmt]++;
              if (VB() && sh<12){ sh++;
                fprintf(stderr,"  [tex] %ux%u lev=%u usage=0x%x fmt=%u(%s) pool=%u\n",
                        w,h,lev,usage,fmt,fn2,pool); } }
            if(pp) MR32(pp)=t; r=0; }
        else if (MID(CreateCubeTexture)){
            /* (this, EdgeLength, Levels, Usage, Format, Pool, ppCubeTexture, pShared)
             * Used to return an empty COM object: no size/format, no Metal
             * texture -> the reflection path read garbage values. */
            uint32_t edge=A(c,1), lev=A(c,2), usage=A(c,3), fmt=A(c,4), pp=A(c,6);
            uint32_t t2=com_new(IF_TEX,160);        /* wide enough for the face buffers */
            if (!edge || edge > 4096u) edge = 256u;
            MR32(t2+4)=edge; MR32(t2+8)=edge; MR32(t2+20)=fmt?fmt:22u;
            MR32(t2+24)=lev?lev:1u;
            uint32_t medge = edge, medge2 = edge;
            if (usage & 1u) enh_rt_size(c->eip, g_bb_w, g_bb_h, &medge, &medge2);
            if (metal_available()){
                unsigned metal_create_texture_cube(unsigned,unsigned,unsigned,unsigned);
                /* A cube texture is ALWAYS a render target: the game draws the
                 * environment map into the six faces and then samples it. */
                MR32(t2+28)= getenv("NOCUBE")
                    ? metal_create_texture_ex(medge,medge,lev?lev:1u,fmt?fmt:22u,1u)
                    : metal_create_texture_cube(medge,lev?lev:1u,fmt?fmt:22u,1u);
            }
            cube_mark(t2);                          /* CUBE TEXTURE record */
            if(pp) MR32(pp)=t2; r=0; }
        else if (MID(GetCubeMapSurface)){
            /* (this, FaceType, Level, ppCubeMapSurface) */
            uint32_t self2=A(c,0), pp=A(c,3); uint32_t sf=tex_child(self2, A(c,1) < 6u ? A(c,1) : 0u, A(c,2), 1);
            if (!sf){ if(pp) MR32(pp)=0; r=0x8007000Eu; goto cube_done; }
            com_addref(self2);
            MR32(sf+40)=2;
            /* +44: FACE index + 1 (0 = not a cube surface).  SetRenderTarget
             * packs this into the target field; otherwise all six faces are
             * drawn on top of each other into the same texture. */
            { uint32_t face = A(c,1); MR32(sf+44) = (face < 6u) ? face + 1u : 1u; }
            if (self2 && mem_is_committed(self2+31)){
                MR32(sf+4)=MR32(self2+4); MR32(sf+8)=MR32(self2+8);
                MR32(sf+20)=MR32(self2+20); MR32(sf+28)=MR32(self2+28);
            }
            if(pp) MR32(pp)=sf; r=0;
          cube_done:; }
        else if (MID(CreateVolumeTexture)){ uint32_t pp=A(c,8); if(pp) MR32(pp)=com_new(IF_TEX,160); r=0; }   /* same layout as 2D (child slots) */
        else if (MID(CreateVertexBuffer)){
            uint32_t pp=A(c,5); uint32_t b=com_new(IF_VB,64);
            MR32(b+4)=A(c,1); MR32(b+8)=gbuf_alloc(A(c,1)?A(c,1):64);
            MR32(b+48)=buf_serial();        /* mirror generation: unique even if the address is reused */
            if(pp) MR32(pp)=b; r=0; }
        else if (MID(CreateIndexBuffer)){
            uint32_t pp=A(c,5); uint32_t b=com_new(IF_IB,64);
            MR32(b+4)=A(c,1); MR32(b+8)=gbuf_alloc(A(c,1)?A(c,1):64);
            MR32(b+48)=buf_serial();
            MR32(b+12)=A(c,3);              /* Format: 101=16bit, 102=32bit */
            if(pp) MR32(pp)=b; r=0; }
        else if (MID(CreateRenderTarget)){
            /* (this,W,H,Format,MultiSample,MSQuality,Lockable,ppSurface,pShared) */
            uint32_t w2=A(c,1), h2=A(c,2), f2=A(c,3), pp=A(c,7);
            /* the size the game believes the screen has (its FSAA target, 0x5BBA7E: the view size 0x870980): the
             * device's, as CreateTexture's full-screen targets.  Its passes test against the implicit Z, the screen's
             * size; at the game's 4:3 size their 4-sample Z was another, empty one (glows and the neon drawn
             * through the cars) */
            if (g_req_w && w2 == g_req_w && h2 == g_req_h){ w2 = g_bb_w; h2 = g_bb_h; }
            uint32_t sf=com_new(IF_SURF,64);
            MR32(sf+4)=w2; MR32(sf+8)=h2; MR32(sf+20)=f2; MR32(sf+40)=3;
            /* a type offered is drawn at 4 samples (see MULTISAMPLING: is_rt 3 = GW_TF_MS) */
            uint32_t ms2 = ms_offered(A(c,4), A(c,5)) && fmt_ms_colour(f2);
            if (A(c,4) && !ms2) fprintf(stderr, "com: CreateRenderTarget %ux%u multisample type %u quality %u: drawn with 1 sample\n",
                                        w2, h2, A(c,4), A(c,5));
            if (metal_available()) MR32(sf+28)=metal_create_texture_ex(w2,h2,1,f2,ms2 ? 3u : 1u);
            if(pp) MR32(pp)=sf; r=0; }
        else if (MID(CreateDepthStencilSurface)){
            uint32_t pp=A(c,7); uint32_t sf=com_new(IF_SURF,64);
            MR32(sf+4)=A(c,1); MR32(sf+8)=A(c,2); MR32(sf+20)=A(c,3); MR32(sf+40)=5;
            /* Z surface id (metal.m g_ztex): 1 implicit, >=2 created.
             * Never a live surface's id, and a released one only three
             * presents later (zid_take); the texture is reset below. */
            uint32_t zid = zid_take();
            MR32(sf+52) = zid; MR32(sf+56) = ZSURF_MAGIC;
            if (metal_available()){ void metal_z_forget(unsigned); metal_z_forget(zid); }
            if(pp) MR32(pp)=sf; r=0; }
        else if (MID(CreateOffscreenPlainSurface)){ uint32_t pp=A(c,5); if(pp) MR32(pp)=com_new(IF_SURF,64); r=0; }
        else if (MID(GetBackBuffer)){ uint32_t pp=A(c,4); uint32_t sf=bb_surface();
            if (sf) com_addref(sf);
            if(pp) MR32(pp)=sf; r=0; }
        else if (MID(GetRenderTarget)){
            /* v12na: the surface that is bound (D3D9), with a reference; the
             * back buffer for target 0 when nothing else is.  Each call used
             * to create a new surface object. */
            uint32_t idx=A(c,1), pp=A(c,2), sf = idx < 4u ? g_bind_rt[idx] : 0u;
            if (!sf && idx == 0u) sf = bb_surface();
            if (sf){ com_addref(sf); r=0; } else r=0x88760866u;   /* D3DERR_NOTFOUND */
            if(pp) MR32(pp)=sf; }
        else if (MID(GetDepthStencilSurface)){
            /* The bound Z surface; before any SetDepthStencilSurface the
             * implicit one, after SetDepthStencilSurface(NULL) a "no depth"
             * surface the game can bind back (it does). */
            uint32_t pp=A(c,1), sf=g_bind_ds;
            if (!sf) sf = z_surface(g_cur_zid ? 1u : 0u);
            if (sf) com_addref(sf);
            if(pp) MR32(pp)=sf; r=0; }
        else if (MID(SetDepthStencilSurface)){
            /* (this, pNewZStencil).  NULL -> Z test/write disabled. */
            uint32_t sf=A(c,1), zid=0;
            bind_set(&g_bind_ds, sf);
            if (sf){
                zid = 1;   /* unrecognised surface: implicit */
                if (mem_is_committed(sf+59) && MR32(sf+56)==ZSURF_MAGIC) zid = MR32(sf+52);
            }
            g_cur_zid = zid;
            if (metal_available()){ void metal_set_zsurf(unsigned); metal_set_zsurf(zid); }
            r=0; }
        else if (MID(CreateVertexDeclaration)){
            uint32_t el=A(c,1), pp=A(c,2);
            { static int sh=0;
              if (VB() && sh<16 && el){ sh++;
                static const char *TY[]={"FLOAT1","FLOAT2","FLOAT3","FLOAT4","D3DCOLOR",
                    "UBYTE4","SHORT2","SHORT4","UBYTE4N","SHORT2N","SHORT4N","USHORT2N",
                    "USHORT4N","UDEC3","DEC3N","FLOAT16_2","FLOAT16_4","UNUSED"};
                static const char *US[]={"POSITION","BLENDWEIGHT","BLENDINDICES","NORMAL",
                    "PSIZE","TEXCOORD","TANGENT","BINORMAL","TESSFACTOR","POSITIONT",
                    "COLOR","FOG","DEPTH","SAMPLE"};
                fprintf(stderr,"  [vdecl] declaration:\n");
                for (uint32_t k=0;k<32;k++){
                    uint32_t e=el+8u*k;
                    if (!mem_is_committed(e+7)) break;
                    uint32_t st=MR16(e), of=MR16(e+2);
                    uint32_t ty=MR8(e+4), me=MR8(e+5), us=MR8(e+6), ui=MR8(e+7);
                    if (st==0xFFu && ty==17u){ fprintf(stderr,"     [%u] END\n",k); break; }
                    fprintf(stderr,"     [%u] stream=%u offset=%-3u type=%-8s usage=%-10s idx=%u (method=%u)\n",
                            k, st, of, ty<18?TY[ty]:"?", us<14?US[us]:"?", ui, me);
                }
              } }
            uint32_t h=com_new(IF_VDECL,32);
            /* Declarations and shaders are kept for the session: the GPU
             * vertex-shader cache (gpuvs_id) and the compiled programs are
             * keyed by them, and a reused address would hit a stale entry.
             * The game creates them once (79 + 68 objects). */
            CH_FLAGS(h) |= CF_DEVICE;
            uint32_t n=0;
            if (el){
                for(; n<64; n++){
                    uint32_t e=el+8u*n;
                    if (!mem_is_committed(e+7)) break;
                    if (MR16(e)==0xFFu && MR8(e+4)==17u){ n++; break; }
                }
            }
            uint32_t bytes = 8u*n;
            uint32_t copy = bytes ? gbuf_alloc(bytes) : 0;
            if (copy && el) memcpy(g_mem+copy, g_mem+el, bytes);
            MR32(h+4)=copy; MR32(h+8)=bytes;
#ifdef __wasm__
            if (wgsl_dump_on() && copy) wgsl_dump_decl(h, g_mem+copy, bytes);
#endif
            if(pp) MR32(pp)=h; r=0; }
        else if (MID(CreateVertexShader)||MID(CreatePixelShader)){
            uint32_t fn=A(c,1), pp=A(c,2);
            uint32_t h=com_new(IF_VSHADER,32);
            CH_FLAGS(h) |= CF_DEVICE;                   /* kept: see CreateVertexDeclaration */
            /* scan the shader token stream: up to the 0x0000FFFF END token */
            uint32_t sz=0;
            if (fn){ uint32_t k=0;
                for (; k<16384; k++){
                    if (!mem_is_committed(fn+4u*k)) break;
                    uint32_t t=MR32(fn+4u*k); if(t==0x0000FFFFu){ k++; break; }
                }
                sz = 4u*k; }
            uint32_t copy = sz ? gbuf_alloc(sz) : 0;
            if (copy && fn) memcpy(g_mem+copy, g_mem+fn, sz);
            MR32(h+4)=copy; MR32(h+8)=sz; MR32(h+12)=0;
            /* PSDUMP: pixel shaders use the same token format; compile and
             * disassemble them to see WHAT they do. */
            if (MID(CreatePixelShader) && copy && sz >= 8 && ENVC("PSDUMP")){
                static int pn = 0;
                if (pn < atoi(ENVC("PSDUMP"))){
                    VSProg *pp2 = vs_compile((const uint32_t *)(g_mem+copy), sz/4u);
                    if (pp2 && vs_ninstr(pp2) < 5u){ pp2 = 0; }   /* skip simple UI */
                    if (pp2){ pn++;
                        fprintf(stderr,"  --- PIXEL SHADER #%d (%u instructions) ---\n",
                                pn, vs_ninstr(pp2));
                        vs_disasm(pp2, stderr);
                        { static char msl[16384];
                          int len = ps_to_msl(pp2, pn, msl, sizeof msl);
                          if (len > 0) fprintf(stderr, "--- GENERATED MSL ---\n%s\n", msl);
                          else fprintf(stderr, "--- MSL not generated ---\n"); }
                    }
                }
            }
            /* Translate the pixel shader to MSL and register it with Metal:
             * the game's own shader runs on the GPU UNCHANGED. */
            if (MID(CreatePixelShader) && copy && sz >= 8){
                VSProg *pp3 = vs_compile((const uint32_t *)(g_mem+copy), sz/4u);
                if (pp3){
                    static char msl[SHADER_TEXT_CAP];
                    int id = ++g_psn;
                    void metal_register_ps(int, const char *);
#ifdef __wasm__
                    if (wgsl_dump_on()) wgsl_dump_obj("ps", id, g_mem+copy, sz, pp3);
                    int pl = ps_to_wgsl(pp3, id, msl, sizeof msl);
                    if (wgsl_dump_on()) wgsl_dump_ps(id, id, msl, pl);
#else
                    int pl = ps_to_msl(pp3, id, msl, sizeof msl);
#endif
                    if (pl > 0){
                        metal_register_ps(id, msl);
                        MR32(h+12) = (uint32_t)id;
                    }
                    /* CUBE VARIANT (id + PSCUBE): in D3D9, ps_1_x does not
                     * declare the texture TYPE; the type comes from the
                     * binding.  The car environment map binds a cube texture
                     * to stage 0; if a shader expecting texture2d is bound
                     * to that slot, Metal rejects the draw
                     * (validateCommonDrawErrors).  The variant is chosen at
                     * draw time from the bound texture. */
#ifdef __wasm__
                    if (id < PSCUBE){
                        int cl = ps_to_wgsl_ex(pp3, id + PSCUBE, msl, sizeof msl, 1u);
                        if (wgsl_dump_on()) wgsl_dump_ps(id + PSCUBE, id, msl, cl);
                        if (cl > 0) metal_register_ps(id + PSCUBE, msl);
                    }
#else
                    if (id < PSCUBE &&
                        ps_to_msl_ex(pp3, id + PSCUBE, msl, sizeof msl, 1u) > 0)
                        metal_register_ps(id + PSCUBE, msl);
#endif
#if NFS_ENHANCED
                    /* HD: the reflection-split variant is generated at draw
                     * time when needed (com_ps_refl_variant); the program is kept. */
                    if (id < PSCUBE && !g_psprog[id]) g_psprog[id] = pp3;
                    else
#endif
                    vs_free(pp3);
                }
            }
            if (MID(CreateVertexShader) && copy && sz >= 8 && g_vsprogn < MAXVS){
                VSProg *vp2 = vs_compile((const uint32_t *)(g_mem+copy), sz/4u);
                if (vp2){ g_vsprog[g_vsprogn] = vp2; MR32(h+12) = g_vsprogn++;
#ifdef __wasm__
                    if (wgsl_dump_on()) wgsl_dump_obj("vs", (int)g_vsprogn - 1, g_mem+copy, sz, vp2);
#endif
                    if (ENVC("VSDUMP")){
                        static int vd2 = 0;
                        if (vd2 < atoi(ENVC("VSDUMP")) && vs_ninstr(vp2) >= 10u){ vd2++;
                            static int dcl[16][2];
                            for (int q7=0;q7<16;q7++){ dcl[q7][0]=-1; dcl[q7][1]=0; }
                            dcl[0][0]=0;  dcl[0][1]=2;    /* pos  FLOAT3 @0  */
                            dcl[1][0]=12; dcl[1][1]=4;    /* col  D3DCOLOR   */
                            dcl[2][0]=16; dcl[2][1]=1;    /* uv   FLOAT2     */
                            static char msl2[24576];
                            int L2 = vs_to_msl(vp2, (int)g_vsprogn, dcl, msl2, sizeof msl2);
                            fprintf(stderr,"--- VERTEX SHADER #%u (%u instructions) MSL ---\n%s\n",
                                    g_vsprogn, vs_ninstr(vp2), L2>0?msl2:"(not generated)");
                        }
                    }
                }
            }
            if(pp) MR32(pp)=h; r=0; }
        else if (MID(BeginStateBlock)){
            /* D3D9: a nested Begin is INVALID (the second returns
             * D3DERR_INVALIDCALL).  The game does it (845 and 846 back to
             * back in the trace); counting the second as a new block lost
             * the outer one. */
            if (g_sb_rec) r=0x8876086Cu;          /* D3DERR_INVALIDCALL */
            else {
                int slot = 0;
                for (int q = 1; q < g_sbn; q++) if (!g_sb[q].used){ slot = q; break; }
                if (!slot && g_sbn < MAXSB) slot = g_sbn++;
                if (slot){ g_sb_rec = slot; g_sb[slot].n = 0; g_sb[slot].used = 1; }
                else { g_sb_rec = 0; g_sb_full++; }
                r=0;
            } }
        else if (MID(CreateStateBlock)){
            /* Captures a predefined set (D3DSBT_ALL etc.).  Never used in
             * the trace; we leave an empty block. */
            uint32_t pp=A(c,2);
            if(pp){ uint32_t o=com_new(IF_STATEBLOCK,32); MR32(o+8)=0; MR32(pp)=o; }
            r=0; }
        else if (MID(CreateQuery)){ uint32_t pp=A(c,2); if(pp) MR32(pp)=com_new(IF_QUERY,32); r=0; }
        else if (MID(EndStateBlock)){
            uint32_t pp=A(c,1);
            uint32_t o=com_new(IF_STATEBLOCK,32);
            MR32(o+8) = (uint32_t)g_sb_rec;         /* block index */
            g_sb_rec = 0;
            if(pp) MR32(pp)=o;
            r=0; }
        else if (MID(CreateAdditionalSwapChain)){ uint32_t pp=A(c,2); uint32_t so=com_new(IF_SWAPCHAIN,32);
            if(pp) MR32(pp)=so;
            if (getenv("F2_ADSC")) fprintf(stderr,"  [adsc] new swapchain 0x%08x pp=0x%08x\n", so, pp);
            r=0; }
        else if (MID(GetSwapChain)){ uint32_t pp=A(c,2), sc = dev_surface_kind(&g_swap0, IF_SWAPCHAIN);
            if (sc) com_addref(sc);
            if(pp) MR32(pp)=sc; r=0; }
        else if (MID(GetNumberOfSwapChains)) r=1;
        else if (!strncmp(nm,"Get",3) && nargs>=2){
            /* fill the output parameter with a safe default */
            uint32_t p=A(c,nargs-1); uint32_t sz=4;
            if      (MID(GetTransform))           sz=64;
            else if (MID(GetMaterial))            sz=68;
            else if (MID(GetLight))               sz=104;
            else if (MID(GetViewport))            sz=24;
            else if (MID(GetScissorRect))         sz=16;
            else if (MID(GetClipStatus))          sz=8;
            else if (MID(GetCreationParameters))  sz=16;
            else if (MID(GetRasterStatus))        sz=8;
            else if (MID(GetGammaRamp))           sz=1536;
            else if (MID(GetClipPlane))           sz=16;
            else if (!strncmp(nm,"GetVertexShaderConstant",23)
                  || !strncmp(nm,"GetPixelShaderConstant",22)) sz=16*4;
            if (p && p < 0xE0000000u){ mem_commit(p,sz); memset(g_mem+p,0,sz); }
            if (MID(GetViewport) && p){ MR32(p+8)=1280; MR32(p+12)=720; MRF32(p+20)=1.0f; }
            r=0; }
        else r=0;                        /* remaining Set* -> D3D_OK */
    }
    /* --- resources --- */
    else if (iface==IF_TEX || iface==IF_VB || iface==IF_IB || iface==IF_SURF){
        uint32_t self=A(c,0);
        if      (MID(GetDevice)){ uint32_t p=A(c,1); if(p) MR32(p)=g_dev; com_addref(g_dev); r=0; }   /* D3D9: a reference */
        else if (MID(Lock)){
            uint32_t off=A(c,1), sz=A(c,2), pp=A(c,3);
            /* PERSISTENT POOL: the contents may change -> advance the mirror
             * generation and treat the buffer as "volatile" for a few frames
             * (see dip_indexed). */
            if (self && (iface==IF_VB || iface==IF_IB)){
                MR32(self+48) = MR32(self+48) + 1u; MR32(self+52) = (uint32_t)g_present; }
            uint32_t base = self?MR32(self+8):0;
            if(!base){ base=gbuf_alloc(sz?sz:65536); if(self) MR32(self+8)=base; }
            if(!base) base = lock_scratch(off + (sz?sz:65536u), iface==IF_IB ? "index buffer" : "vertex buffer");
            if(pp) MR32(pp)=base+off; r=0; }
        else if (MID(LockRect)){
            /* 2D texture  : (Level, pLockedRect, pRect, Flags)
             * CUBE texture: (FaceType, Level, pLockedRect, pRect, Flags)
             * Surface     : (pLockedRect, pRect, Flags)
             * If the cube signature is treated like 2D, Level is read as
             * pLockedRect; the game's real struct is NOT filled and it
             * crashes on a garbage pointer (measured: guest address 0x400). */
            int is_cube = (iface==IF_TEX && is_cube_tex(self));
            uint32_t face  = is_cube ? A(c,1) : 0u;
            uint32_t level = is_cube ? A(c,2) : ((iface==IF_TEX) ? A(c,1) : 0u);
            uint32_t plr   = is_cube ? A(c,3) : ((iface==IF_TEX) ? A(c,2) : A(c,1));
            uint32_t w = self?MR32(self+4):256, h = self?MR32(self+8):256;
            uint32_t fmt = self?MR32(self+20):21u;
            if(!w) w=256; if(!h) h=256;
            if(w>8192) w=8192; if(h>8192) h=8192;
            if(level>7) level=7;
            uint32_t pitch = metal_available() ? metal_level_pitch(w,level,fmt) : 0;
            uint32_t rows  = metal_available() ? metal_level_rows(h,level,fmt)  : 0;
            if(!pitch){ uint32_t lw=w>>level; if(!lw)lw=1; pitch=lw*4u; }
            if(!rows){  uint32_t lh=h>>level; if(!lh)lh=1; rows=lh; }
            uint32_t slot = self ? (is_cube ? (self + 104u + 4u*(face & 7u))
                                            : (self + 32u + 4u*level)) : 0;
            uint32_t buf = slot ? MR32(slot) : 0;
            if(!buf){ buf = gbuf_alloc(pitch*rows + 64u); if(slot) MR32(slot)=buf; }
            if(!buf){ buf = lock_scratch(pitch*rows + 64u, iface==IF_SURF ? "surface" : "texture"); if(buf) g_scr_slot = slot; }
            /* a render target the game made lockable (CreateRenderTarget):
             * what the GPU drew there, the cover shoot's picture (gpu_web.c) */
            if (iface==IF_SURF && self && MR32(self+40)==3u && MR32(self+28) && metal_available()){
                int metal_read_texture(unsigned, void *, unsigned, unsigned);
                metal_read_texture(MR32(self+28), g_mem+buf, pitch, rows);
            }
            if(plr){ mem_commit(plr,8); MR32(plr)=pitch; MR32(plr+4)=buf; }
            r=0; }
        else if (MID(UnlockRect)){
            /* 2D: (Level)  |  CUBE: (FaceType, Level)  |  Surface: () */
            int is_cube2 = (iface==IF_TEX && is_cube_tex(self));
            uint32_t face2 = is_cube2 ? A(c,1) : 0u;
            uint32_t level = is_cube2 ? A(c,2) : ((iface==IF_TEX) ? A(c,1) : 0u);
            if(level>7) level=7;
            uint32_t w = self?MR32(self+4):0, h = self?MR32(self+8):0;
            uint32_t fmt = self?MR32(self+20):21u, mid = self?MR32(self+28):0;
            uint32_t uslot = self ? (is_cube2 ? self + 104u + 4u*(face2 & 7u) : self + 32u + 4u*level) : 0;
            uint32_t buf = uslot ? MR32(uslot) : 0;
            if (!buf && uslot && uslot == g_scr_slot){ buf = gheap_scratch(1, 0); g_scr_slot = 0; }   /* its texels in the scratch area */
            gheap_check_block(c, buf, "LOCK BUFFER OVERRUN (UnlockRect)");   /* NFSU2_HEAPCHECK only */
            /* a cube's face goes to its own layer: the menus' car environment map (a 256-pixel cube the game
             * fills with LockRect, face by face) had all six faces written into face 0, and the cars in the
             * menus reflected black past it */
            if (metal_available() && mid && buf && w && h){
                void metal_upload_texture_face(unsigned, unsigned, unsigned, const void *, unsigned, unsigned, unsigned, unsigned);
                metal_upload_texture_face(mid, level, is_cube2 ? (face2 < 6u ? face2 : 0u) : 0u, g_mem+buf,
                                          metal_level_pitch(w,level,fmt), w, h, fmt);
            }
            if (metal_available() && mid && buf && w && h && iface==IF_TEX && !is_cube2)
                texrep_uploaded(mid, level, g_mem+buf, metal_level_pitch(w,level,fmt), metal_level_rows(h,level,fmt));
            else if (iface==IF_SURF && mid) texrep_surface_written(mid);   /* the car skin composite */
            if (ENVC("LOCKLOG") && w==640 && h==480){
                static int nl=0;
                if (nl<3){ nl++;
                    fprintf(stderr,"  [lock] %ux%u fmt=%u lev=%u mid=%u pitch=%u  first 32 bytes:\n    ",
                            w,h,fmt,level,mid, metal_level_pitch(w,level,fmt));
                    for (int q=0;q<32;q++) fprintf(stderr,"%02x ", MR8(buf+q));
                    fprintf(stderr,"\n    second row: ");
                    uint32_t pt = metal_level_pitch(w,level,fmt);
                    for (int q=0;q<16;q++) fprintf(stderr,"%02x ", MR8(buf+pt+q));
                    fprintf(stderr,"\n");
                }
            }
            r=0; }
        else if (MID(Unlock) && (iface==IF_VB || iface==IF_IB)){
            gheap_check_block(c, self ? MR32(self+8) : 0u, "LOCK BUFFER OVERRUN (Unlock)");
            r=0; }
        else if (MID(GetLevelCount)) r=(self&&MR32(self+24))?MR32(self+24):1u;
        else if (MID(GetType)) r=(iface==IF_TEX)?3u:(iface==IF_SURF?1u:(iface==IF_VB?4u:5u));
        else if (MID(GetSurfaceLevel)||MID(GetCubeMapSurface)){
            /* The surface must carry the Metal id of the texture it belongs
             * to; otherwise SetRenderTarget cannot know which texture to draw to.
             * A CUBE texture uses the same vtable slot but a different signature:
             *   2D   : GetSurfaceLevel(Level, ppSurface)
             *   CUBE : GetCubeMapSurface(FaceType, Level, ppSurface)
             * Treated like 2D, the pointer is written to the WRONG argument. */
            uint32_t self0=A(c,0);
            int cube3 = is_cube_tex(self0);
            uint32_t pp = cube3 ? A(c,3) : A(c,2);
            /* v12na: the texture's own (cached) surface; it shares the texture's
             * reference count, as in D3D9 */
            uint32_t face3 = cube3 ? (A(c,1) < 6u ? A(c,1) : 0u) : 0u, lvl3 = cube3 ? A(c,2) : A(c,1);
            uint32_t sf = tex_child(self0, face3, lvl3, cube3);
            if (!sf){ if(pp) MR32(pp)=0; r=0x8007000Eu; goto surf_done; }
            com_addref(self0);
            MR32(sf+40)=2;
            MR32(sf+44)=cube3 ? face3 + 1u : 0u;
            uint32_t self=A(c,0);
            if (self && mem_is_committed(self+31)){
                MR32(sf+4)=MR32(self+4); MR32(sf+8)=MR32(self+8);
                MR32(sf+20)=MR32(self+20); MR32(sf+28)=MR32(self+28);
            }
            if(pp) MR32(pp)=sf; r=0;
          surf_done:; }
        else if (MID(GetDesc)||MID(GetLevelDesc)){
            /* D3DSURFACE_DESC layout:
             *   0 Format, 4 Type, 8 Usage, 12 Pool,
             *  16 MultiSampleType, 20 MultiSampleQuality,
             *  24 Width, 28 Height
             * Width/height USED TO be written to 16/20 (i.e. the
             * MultiSample fields) -> the game read a size of 0, computed a
             * garbage pointer at high detail and crashed. */
            uint32_t p=A(c,nargs-1);
            if(p){ mem_commit(p,32); memset(g_mem+p,0,32);
                uint32_t fw = self?MR32(self+4):256, fh = self?MR32(self+8):256;
                uint32_t ff = self?MR32(self+20):0;
                if (!fw) fw = 640; if (!fh) fh = 480;
                if (!ff) ff = 22;                    /* D3DFMT_X8R8G8B8 */
                MR32(p)    = ff;                     /* Format          */
                MR32(p+4)  = (iface==IF_TEX) ? 3u : 1u;  /* Type: TEXTURE/SURFACE */
                MR32(p+8)  = 0;                      /* Usage           */
                MR32(p+12) = 0;                      /* Pool: DEFAULT   */
                MR32(p+16) = 0;                      /* MultiSampleType */
                MR32(p+20) = 0;                      /* MS Quality      */
                MR32(p+24) = fw;                     /* Width           */
                MR32(p+28) = fh;                     /* Height          */
            }
            r=0; }
        else r=0;
    }
    /* --- DirectSound --- */
    else if (iface==IF_DS){
        if      (MID(CreateSoundBuffer)){
            uint32_t desc=A(c,1), pp=A(c,2);
            uint32_t b=com_new(IF_DSBUF,64);
            /* DSBUFFERDESC: dwSize@0 dwFlags@4 dwBufferBytes@8 dwReserved@12
             *               lpwfxFormat@16 guid3DAlgorithm@20
             * NOTE: the size used to be read from +12 (dwReserved) -> always
             * 0, falling back to 65536.  The game feeds its stream buffer by
             * the size IT asked for; with our cursor wrapping much faster the
             * game streamed the song too fast and wrote silence where it
             * could not keep up -- "music plays fast and cuts out". */
            uint32_t bytes = (desc && mem_is_committed(desc+11)) ? MR32(desc+8) : 0;
            if (ENVC("SNDBUF"))
                fprintf(stderr, "  [sound] CreateSoundBuffer requested=%u bytes "
                        "(flags=%08x, old-wrong-field=%u)\n",
                        bytes, desc?MR32(desc+4):0, desc?MR32(desc+12):0);
            /* DSLOG=1: which guest subsystem created this buffer?  The SFX
             * buffers (#1-#4) never play, so finding their owner is essential. */
            if (ENVC("DSLOG")){
                fprintf(stderr, "  [sound] --- CreateSoundBuffer #%d call chain ---\n",
                        (int)g_snd_play);
                guest_backtrace(c, 10);
            }
            if(!bytes || bytes>0x400000u) bytes=65536u;
            MR32(b+4)=bytes; MR32(b+8)=gbuf_alloc(bytes); MR32(b+12)=0;
            ds_share(MR32(b+8), +1);
            /* Bytes/second from WAVEFORMATEX: the play cursor must advance
             * REALISTICALLY.  The video player drives frames by the audio
             * clock; with a fake cursor playback never ends. */
            { uint32_t bps = 176400u;                /* default 44.1k 16-bit stereo */
              uint32_t pfmt = (desc && mem_is_committed(desc+19)) ? MR32(desc+16) : 0;
              if (pfmt && mem_is_committed(pfmt+15)){
                  uint32_t v = MR32(pfmt+8);         /* nAvgBytesPerSec */
                  if (v >= 8000u && v <= 1000000u) bps = v;
              }
              MR32(b+20)=bps; MR32(b+24)=0;
              /* Register with the CoreAudio mixer.  The primary buffer
               * (DSBCAPS_PRIMARYBUFFER = 0x1) is not played. */
              uint32_t flags = (desc && mem_is_committed(desc+7)) ? MR32(desc+4) : 0;
              uint32_t rate = 44100u, chans = 2u, bits = 16u;
              if (pfmt && mem_is_committed(pfmt+15)){
                  uint32_t ch = MR16(pfmt+2), sr = MR32(pfmt+4), bt = MR16(pfmt+14);
                  if (ch>=1u && ch<=2u) chans = ch;
                  if (sr>=4000u && sr<=192000u) rate = sr;
                  if (bt==8u || bt==16u) bits = bt;
              }
              MR32(b+28)=0;
              if (!(flags & 0x1u)){
                  audio_init();
                  MR32(b+28) = (uint32_t)audio_register(MR32(b+8), bytes, rate, chans, bits);
              } }
            if(pp) MR32(pp)=b; r=0; }
        else if (MID(GetCaps)){
            /* DSCAPS: dwSize@0 dwFlags@4 dwMinSecondarySampleRate@8
             *         dwMaxSecondarySampleRate@12 dwPrimaryBuffers@16
             *         dwMaxHwMixingAllBuffers@20 ...
             * The flags used to be only 0x200 (SECONDARYSTEREO) and
             * dwPrimaryBuffers got 100000.  The game learns the sound
             * capabilities from here. */
            uint32_t p=A(c,1);
            if(p){ uint32_t sz=MR32(p); if(!sz||sz>256u) sz=0x64u; mem_commit(p,sz);
                   memset(g_mem+p,0,sz); MR32(p)=sz;
                   MR32(p+4)=0x00000F1Fu;   /* primary mono/stereo/8/16 +
                                             * secondary mono/stereo/8/16 +
                                             * CONTINUOUSRATE */
                   MR32(p+8)=100u; MR32(p+12)=100000u;
                   MR32(p+16)=1u;           /* dwPrimaryBuffers */
                   MR32(p+20)=64; MR32(p+24)=64;
                   MR32(p+28)=64; MR32(p+32)=64;
                   MR32(p+36)=0x7FFFFFFFu;  /* dwTotalHwMemBytes  */
                   MR32(p+40)=0x7FFFFFFFu;  /* dwFreeHwMemBytes   */
                   MR32(p+44)=0x7FFFFFFFu;
                   MR32(p+48)=64; MR32(p+52)=64; MR32(p+56)=64; }
            r=0; }
        else if (MID(SetCooperativeLevel)) r=0;
        else if (MID(GetSpeakerConfig)){ uint32_t p=A(c,1); if(p){mem_commit(p,4);MR32(p)=0x00000006u;} r=0; }
        else if (MID(DuplicateSoundBuffer)){
            /* (this, pOriginal, ppDuplicate) - the copy shares the same PCM
             * data.  It used to return an EMPTY COM object: no size, no
             * data, no voice in the mixer.  The game plays its concurrent
             * effects (engine, menu clicks) this way, so ALL of them were silent. */
            uint32_t src=A(c,1), pp=A(c,2);
            uint32_t b=com_new(IF_DSBUF,64);
            if (src && mem_is_committed(src+31)){
                MR32(b+4)=MR32(src+4);          /* size    */
                MR32(b+8)=MR32(src+8);          /* data    */
                ds_share(MR32(b+8), +1);
                MR32(b+20)=MR32(src+20);        /* bytes/s */
                MR32(b+12)=0; MR32(b+16)=0; MR32(b+24)=0;
                int audio_duplicate(int);
                MR32(b+28)=(uint32_t)audio_duplicate((int)MR32(src+28));
            }
            if(pp) MR32(pp)=b; r=0; }
        else r=0;
    }
    else if (iface==IF_DSBUF){
        uint32_t self=A(c,0);
        uint32_t sz = self?MR32(self+4):65536u, buf = self?MR32(self+8):0;
        if      (MID(Lock)){
            /* Which buffer object is being locked?  SFX events lock a
             * buffer but are not heard; they may be writing to an
             * unregistered buffer (the primary, or one not in the report). */
            /* Which THREAD is locking?  The stream (music) is on a separate
             * thread; SFX events come from the MAIN thread.  Telling the two
             * apart is the most direct way to show whether SFX data is
             * really being written. */
            { uint32_t tid = (c->fs_base && mem_is_committed(c->fs_base+0x24u))
                             ? MR32(c->fs_base+0x24u) : 0u;
              static uint32_t tl[8]; static unsigned tc[8]; static uint64_t tb[8];
              int ti=-1; for(int q=0;q<8;q++) if(tl[q]==tid+1u) ti=q;
              if(ti<0) for(int q=0;q<8;q++) if(!tl[q]){ tl[q]=tid+1u; ti=q; break; }
              if(ti>=0){ tc[ti]++; tb[ti]+=A(c,2); }
              g_lk_tid=tl; g_lk_cnt=tc; g_lk_byt=tb; }
            { static uint32_t obj[16]; static unsigned cnt[16]; static int nobj=0;
              static int reg_atexit=0;
              int fi=-1; for(int q=0;q<nobj;q++) if(obj[q]==self) fi=q;
              if(fi<0 && nobj<16){ fi=nobj++; obj[fi]=self; cnt[fi]=0; }
              if(fi>=0) cnt[fi]++;
              (void)reg_atexit;
              g_lock_obj = obj; g_lock_cnt = cnt; g_lock_n = nobj; }
            if (ENVC("DSLOG")){ static int nl3=0;
                if (nl3 < 2){ nl3++;
                    fprintf(stderr,"  [sound] --- Lock call chain (buffer %u) ---\n",
                            self?MR32(self+28):0);
                    guest_backtrace(c, 12); } }
            /* (this, dwOffset, dwBytes, ppv1, pcb1, ppv2, pcb2, dwFlags)
             *
             * A DirectSound buffer is CIRCULAR: if the requested range runs
             * past the end, TWO regions are returned (up to the end + the rest
             * from the start).  It used to hand out one flat region; the part
             * that belonged at the start of the buffer was never written, and
             * every wrap left a silent gap. */
            uint32_t off=A(c,1), want=A(c,2), pp1=A(c,3), pn1=A(c,4),
                     pp2=A(c,5), pn2=A(c,6), fl=A(c,7);
            if(!buf){ buf=gbuf_alloc(sz?sz:65536u); if(self) MR32(self+8)=buf; }
            if(!buf) buf = lock_scratch(sz?sz:65536u, "sound buffer");
            if(!sz) sz = 65536u;
            if (fl & 0x2u){ off = 0; want = sz; }        /* ENTIREBUFFER */
            off %= sz;
            if (!want || want > sz) want = sz;
            uint32_t avail = sz - off;
            uint32_t b1 = (want <= avail) ? want : avail;
            uint32_t b2 = want - b1;
            if (ENVC("SNDLOG")){
                static int nl=0;
                uint32_t sid2 = (self && mem_is_committed(self+31)) ? MR32(self+28) : 0;
                if (nl<40 && sid2){ nl++;
                    uint32_t rp=0, rw=0;
                    void audio_cursors(int, uint32_t*, uint32_t*);
                    audio_cursors((int)sid2, &rp, &rw);
                    fprintf(stderr,"  [snd] lock ofs=%6u size=%6u  |  play=%6u write=%6u"
                            "  buffer=%u  ahead=%d\n", off, want, rp, rw, sz,
                            (int)((off + sz - rp) % sz));
                }
            }
            if(pp1){ mem_commit(pp1,4); MR32(pp1)=buf+off; }
            if(pn1){ mem_commit(pn1,4); MR32(pn1)=b1; }
            if(pp2){ mem_commit(pp2,4); MR32(pp2)= b2 ? buf : 0u; }
            if(pn2){ mem_commit(pn2,4); MR32(pn2)= b2; }
            r=0; }
        else if (MID(Unlock)){
            /* VOICELOG=1: the game's OWN sound channel table.
             * sub_00725378 walks the table with address [0x8b466c], stride
             * 0x90, count [0x8b460c] (int16); it tests byte +0x26 as "in use".
             * The only way to measure directly whether SFX events open a
             * channel. */
            if (ENVC("VOICELOG")){
                static unsigned nu=0; static int peak=0;
                if ((nu++ % 120u) == 0u){
                    uint32_t tb = mem_is_committed(0x8b466cu) ? MR32(0x8b466cu) : 0u;
                    int cnt = mem_is_committed(0x8b460cu) ? (int)(int16_t)MR16(0x8b460cu) : 0;
                    int act = 0;
                    if (tb && cnt > 0 && cnt < 256)
                        for (int q=0;q<cnt;q++){
                            uint32_t e = tb + (uint32_t)q*0x90u;
                            if (mem_is_committed(e+0x26u) && MR8(e+0x26u)) act++;
                        }
                    if (act > peak) peak = act;
                    /* Change ACROSS the table: even if my reading (+0x26) is
                     * wrong, this shows whether any field is being written. */
                    unsigned nz = 0, ent_nz = 0;
                    if (tb && cnt > 0 && cnt < 256)
                        for (int q=0;q<cnt;q++){
                            uint32_t e = tb + (uint32_t)q*0x90u; unsigned any=0;
                            if (!mem_is_committed(e+0x8fu)) continue;
                            for (unsigned k=0;k<0x90u;k++) if (MR8(e+k)){ nz++; any=1; }
                            if (any) ent_nz++;
                        }
                    /* Volume globals: sub_0072d3ec scales the sound as
                     * ((uint16)[0x8b44c6] << 8) * param. */
                    fprintf(stderr,"  [level] [0x8b44c6]=%u  [0x8b44c4]=%u  [0x8b44c8]=%u"
                            "  [0x8b44ca]=%u  [0x8b44cc]=%u\n",
                            mem_is_committed(0x8b44c6u)?MR16(0x8b44c6u):0xFFFFu,
                            mem_is_committed(0x8b44c4u)?MR16(0x8b44c4u):0xFFFFu,
                            mem_is_committed(0x8b44c8u)?MR16(0x8b44c8u):0xFFFFu,
                            mem_is_committed(0x8b44cau)?MR16(0x8b44cau):0xFFFFu,
                            mem_is_committed(0x8b44ccu)?MR16(0x8b44ccu):0xFFFFu);
                    fprintf(stderr,"  [channel] table=0x%08x count=%d active=%d (peak=%d)"
                            "  non-zero entries=%u bytes=%u\n",
                            tb, cnt, act, peak, ent_nz, nz);
                }
            }
            /* Is the game writing real PCM into this buffer?  If so, the sound
             * engine (and so the front-end logic) IS running. */
            uint32_t p1=A(c,1), n1=A(c,2);
            if (p1 && n1 && n1 < 1u<<22 && mem_is_committed(p1+ (n1>16?15:0))){
                uint32_t nz=0, lim = n1 < 4096u ? n1 : 4096u;
                for (uint32_t q=0;q<lim;q++) if (MR8(p1+q)) nz++;
                if (nz){ g_snd_bytes += n1; g_snd_nonzero++; }
                else      g_snd_zero++;
                { uint32_t sid4 = (self && mem_is_committed(self+31)) ? MR32(self+28) : 0;
                  if (sid4){ void audio_note_write_stat(int, uint32_t, int);
                             audio_note_write_stat((int)sid4, n1, nz ? 1 : 0); } }
                /* SNDZERO: report regions written as ENTIRELY ZERO, with the
                 * calling guest address.  Measured: every 30 s exactly the game
                 * WRITES ~50-95 ms of silence (not a starved buffer: empty data). */
                if (ENVC("SNDZERO")){
                    double audio_time(void);
                    double _t = audio_time();
                    /* The buffer clears at startup are not of interest; the
                     * real event happens AFTER the first 20 s, while the 30 s
                     * stream block is refreshed.  Look at the whole region (not
                     * the first 4 KB): the second half of the write may be empty. */
                    if (_t > 20.0 && n1 >= 1024u){
                        uint32_t nz2 = 0, lim2 = n1 < 65536u ? n1 : 65536u;
                        for (uint32_t q = 0; q < lim2; q++) if (MR8(p1+q)) nz2++;
                        if (nz2 * 4u < lim2){          /* more than 75% zero */
                            static int nzl = 0;
                            if (nzl < 120){ nzl++;
                                fprintf(stderr, "  [zero-write] t=%.3f s  ofs=%u size=%u "
                                        "full=%.1f%%  caller=guest:%08x\n",
                                        _t, p1 - (self?MR32(self+8):0), n1,
                                        100.0*nz2/lim2, c->eip);
                            }
                        }
                    }
                }
                /* Tell the mixer the write position (for the servo).
                 * NOTE: the lock may have WRAPPED -- the second region (pv2,cb2)
                 * continues from the START of the buffer.  Looking only at the
                 * first region made a wrap look like the write cursor was at
                 * the end of the buffer and fed the servo wrong values. */
                { uint32_t sid3 = (self && mem_is_committed(self+31)) ? MR32(self+28) : 0;
                  uint32_t base3 = self ? MR32(self+8) : 0;
                  uint32_t n2u   = A(c,4);
                  if (sid3 && base3 && p1 >= base3){
                      void audio_note_write(int, uint32_t);
                      if (n2u && n2u < 1u<<22)
                          audio_note_write((int)sid3, n2u);          /* continues from the start */
                      else
                          audio_note_write((int)sid3, (p1 - base3) + n1);
                  } }
            }
            r=0; }
        else if (MID(Play)){
            if(self){ MR32(self+12)=1; uint64_t host_us(void);
                      MR32(self+24)=(uint32_t)(host_us()/1000ull);
                      /* (this, Reserved, Priority, Flags); DSBPLAY_LOOPING=1 */
                      if (MR32(self+28)) audio_play((int)MR32(self+28), (A(c,3) & 1u) ? 1 : 0); }
            g_snd_play++;
            if (ENVC("DSLOG")){
                fprintf(stderr, "  [sound] --- Play call chain (buffer %u) ---\n",
                        self?MR32(self+28):0);
                guest_backtrace(c, 10);
            }
            r=0; }
        else if (MID(Stop)){
            if(self){ MR32(self+12)=0; MR32(self+24)=0;
                      if (MR32(self+28)) audio_stop((int)MR32(self+28)); }
            r=0; }
        else if (MID(SetVolume)){
            if(self && MR32(self+28)) audio_set_volume((int)MR32(self+28), (long)(int32_t)A(c,1));
            r=0; }
        else if (MID(SetFrequency)){
            if(self && MR32(self+28)){ void audio_set_freq(int, uint32_t);
                                       audio_set_freq((int)MR32(self+28), A(c,1)); }
            r=0; }
        else if (MID(GetStatus)){
            uint32_t p=A(c,1); if(p){mem_commit(p,4); MR32(p)= (self&&MR32(self+12))?1u:0u;} r=0; }
        else if (MID(GetCurrentPosition)){
            int break_gcp = 0;
            /* The play cursor advances by ELAPSED TIME (not a fake fixed
             * step): the video player drives its frames by this clock. */
            uint32_t p1=A(c,1), p2=A(c,2);
            uint64_t host_us(void);
            uint32_t bps = (self && mem_is_committed(self+27)) ? MR32(self+20) : 176400u;
            if (!bps) bps = 176400u;
            uint32_t playing = self ? MR32(self+12) : 0;
            uint32_t t0 = self ? MR32(self+24) : 0;
            uint64_t now = host_us();
            if (playing && !t0){ t0 = (uint32_t)(now/1000ull); if(self) MR32(self+24)=t0; }
            uint32_t pos = 0;
            /* If registered with the mixer, use the REAL play cursor: the
             * game's streaming logic picks where to write from it; if an
             * estimated clock drifts from real playback, the sound breaks up. */
            { uint32_t sid = (self && mem_is_committed(self+31)) ? MR32(self+28) : 0;
              if (sid && playing){
                  uint32_t rp=0, rw=0;
                  void audio_cursors(int, uint32_t*, uint32_t*);
                  audio_cursors((int)sid, &rp, &rw);
                  if (p1){ mem_commit(p1,4); MR32(p1)=rp; }
                  if (p2){ mem_commit(p2,4); MR32(p2)=rw; }
                  if (self) MR32(self+16)=rp;
                  r=0; break_gcp = 1;
              } }
            if (!break_gcp && playing && t0){
                uint64_t ms = (now/1000ull) - (uint64_t)t0;
                uint64_t byt = ms * (uint64_t)bps / 1000ull;
                pos = sz ? (uint32_t)(byt % (uint64_t)sz) : 0;
            } else if (self) pos = MR32(self+16);
            if (!break_gcp){
                if(self) MR32(self+16)=pos;
                if(p1){mem_commit(p1,4); MR32(p1)=pos;}
                if(p2){mem_commit(p2,4); MR32(p2)=sz?((pos+2048u)%sz):0;}
            }
            r=0; }
        else if (MID(GetFormat)){
            uint32_t p=A(c,1), avail=A(c,2), pw=A(c,3);
            if(p && avail>=18u){ mem_commit(p,18); memset(g_mem+p,0,18);
                MR16(p)=1; MR16(p+2)=2; MR32(p+4)=44100; MR32(p+8)=44100*4;
                MR16(p+12)=4; MR16(p+14)=16; }
            if(pw){mem_commit(pw,4); MR32(pw)=18;}
            r=0; }
        else if (MID(GetCaps)){
            uint32_t p=A(c,1);
            if(p){ uint32_t s2=MR32(p); if(!s2||s2>256u) s2=16u; mem_commit(p,s2);
                   memset(g_mem+p,0,s2); MR32(p)=s2; MR32(p+8)=sz; }
            r=0; }
        else if (!strncmp(nm,"Get",3) && nargs>=2){
            uint32_t p=A(c,nargs-1);
            if(p && p<0xE0000000u){ mem_commit(p,8); memset(g_mem+p,0,8); }
            r=0; }
        else r=0;
    }
    /* --- DirectInput8 --- */
    else if (iface==IF_DI8){
        if      (MID(CreateDevice)){
            /* (rguid, lplpDirectInputDevice, pUnkOuter) */
            uint32_t g=A(c,1), pp=A(c,2); uint32_t d=com_new(IF_DIDEV,128);
            uint32_t kind = 0;
            if (g && mem_is_committed(g+15)){
                uint32_t d1 = MR32(g);
                if (d1 == 0x6F1D2B61u) kind = 1;        /* GUID_SysKeyboard */
                else if (d1 == 0x6F1D2B60u) kind = 2;   /* GUID_SysMouse    */
                else if (dipad_guid(g)) kind = 3;       /* the game pad     */
                fprintf(stderr,"  [DI] CreateDevice GUID %08x-%04x-%04x -> %s\n",
                        d1, MR16(g+4), MR16(g+6),
                        kind==1?"KEYBOARD":(kind==2?"MOUSE":(kind==3?"GAMEPAD":"unknown")));
            }
            MR32(d+8) = kind;
            if (kind == 1) dikbd_created(d);
            if (kind == 3) dipad_created(d, g);
            if(pp) MR32(pp)=d; r=0; }
        else if (MID(EnumDevices)){
            /* (dwDevType, lpCallback, pvRef, dwFlags)
             * REALLY call the callback: report a keyboard and a mouse. */
            uint32_t devtype=A(c,1), cb=A(c,2), ref=A(c,3);
            /* game controllers: the virtual pad (runtime/dinput_pad.c) */
            if (cb && dipad_enum(c, devtype, cb, ref, A(c,4))) cb = 0;
            if (cb && ENVC("DI_ENUM")){
                for (int k=0;k<2;k++){
                    int is_kb = (k==0);
                    uint32_t t = is_kb ? 0x13u : 0x12u;
                    /* 0 = DI8DEVCLASS_ALL -> all of them */
                    if (devtype && (devtype & 0xFFu) != t && devtype > 4u) continue;
                    uint32_t args[2] = { make_devinst(is_kb), ref };
                    if (call_guest(c, cb, 2, args) == 0) break;   /* DIENUM_STOP */
                }
                g_di_enum++;
            }
            r=0; }
        else if (MID(EnumDevicesBySemantics)){
            /* (ptszUserName, lpdiActionFormat, lpCallback, pvRef, dwFlags)
             * callback: (lpddi, lpdid, dwFlags, dwRemaining, pvRef) */
            uint32_t cb=A(c,3), ref=A(c,4);
            if (cb && !ENVC("DI_NO_SEM")){
                for (int k=0;k<2;k++){
                    int is_kb = (k==0);
                    uint32_t dev = com_new(IF_DIDEV,128);
                    MR32(dev+8) = is_kb ? 1u : 2u;     /* device kind marker */
                    if (is_kb) dikbd_created(dev);
                    uint32_t args[5] = { make_devinst(is_kb), dev,
                                         0x00000001u,          /* DIEDBS_MAPPEDPRI1 */
                                         (uint32_t)(1-k), ref };
                    if (call_guest(c, cb, 5, args) == 0) break;
                }
                g_di_enum++;
            }
            r=0; }
        else if (MID(GetDeviceStatus)) r=0;
        else if (MID(Initialize))      r=0;
        else if (MID(FindDevice))      r=0x80070002u;
        else r=0;
    }
    else if (iface==IF_DIEFF){
        uint32_t av[8] = {0};
        for (int i = 0; i < nargs && i < 8; i++) av[i] = A(c,i);
        r = dipad_effect_call(c, A(c,0), nm, nargs, av);
    }
    else if (iface==IF_DIDEV){
        uint32_t self=A(c,0);
        uint32_t dkind = (self && mem_is_committed(self+11)) ? MR32(self+8) : 0;
        /* DITRACE=1: per-device call chain.  The game sets up the keyboard
         * device but never reads it; see where the chain breaks off. */
        int di_tr = 0;
        { static int n2 = 0;
          if (ENVC("DITRACE") && n2 < 140){ n2++; di_tr = 1;
              fprintf(stderr,"  [DI%u/%08x] %-24s", dkind, self, nm); } }
        { static int mt = -1; static int mt_n = 0;
          if (mt < 0) mt = getenv("MTRACE") != 0;
          if (mt && dkind == 2u && mt_n < 120 && strcmp(nm,"QueryInterface") && strcmp(nm,"AddRef")){
              mt_n++;
              fprintf(stderr,"  [mtrace] mouse %-22s nargs=%d a1=0x%08x a2=0x%08x a3=0x%08x\n",
                      nm, nargs, nargs>0?A(c,1):0u, nargs>1?A(c,2):0u, nargs>2?A(c,3):0u); } }
        if ((dkind == 1u || dkind == 3u) && !MID(AddRef) && !MID(Release) && !MID(QueryInterface)){
            uint32_t av[8] = {0};
            for (int i = 0; i < nargs && i < 8; i++) av[i] = A(c,i);
            /* card t_cd63d679: real DirectInput AUTO-ACQUIRES a device whose
             * cooperative level is FOREGROUND while the app is active; the
             * engine relies on that and never calls Acquire itself (measured:
             * no Acquire on either device in a 200 s run).  Without it every
             * GetDeviceData/GetDeviceState answered DIERR_NOTACQUIRED and the
             * whole input system -- keyboard AND the UI it drives -- was dead. */
            if (dkind == 1u && (MID(GetDeviceData) || MID(GetDeviceState))){
                uint32_t acq[1] = { self };
                dikbd_call(c, self, "Acquire", 1, acq);
            }
            r = dkind == 1u ? dikbd_call(c, self, nm, nargs, av)      /* keyboard */
                            : dipad_call(c, self, nm, nargs, av);     /* game pad */
            if (dkind == 1u && MID(EnumObjects)) g_di_objs++;
        }
        /* the mouse (kind 2) and anything else */
        else if (MID(EnumObjects)) r=0;
        else if (MID(GetDeviceInfo)){
            uint32_t p=A(c,1);
            if (p && mem_is_committed(p+3)){
                uint32_t sz=MR32(p); if(!sz||sz>700u) sz=580u;
                uint32_t src = make_devinst(dkind != 2u);
                mem_commit(p, sz);
                memcpy(g_mem+p, g_mem+src, sz < 580u ? sz : 580u);
                MR32(p)=sz;
            }
            r=0; }
        else
        if      (MID(SetDataFormat)){ if(self) MR32(self+4)=A(c,1);
            /* card F4: what the engine ITSELF declares, so the state buffer can
             * be filled in its own layout instead of a guessed one.  A
             * DIDATAFORMAT carries dwNumObjs in dwReserved1 (+16) and lprgodf in
             * dwReserved2 (+20), the way DirectInput's c_dfDI* tables do. */
            { uint32_t df = A(c,1);
              if (df && mem_is_committed(df+23)){
                  uint32_t sz=MR32(df), osz=MR32(df+4), fl=MR32(df+8), dsz=MR32(df+12),
                           nobj=MR32(df+16), rg=MR32(df+20);
                  if (dkind==1 || ENVC("DITRACE"))
                      fprintf(stderr,"  [DI%u] SetDataFormat 0x%08x: size=%u objSize=%u flags=0x%x"
                                     " dataSize=%u objects=%u rgodf=0x%08x\n",
                              dkind, df, sz, osz, fl, dsz, nobj, rg);
                  if (dkind!=1 && self && mem_is_committed(self+11)) MR32(self+12)=dsz; /* +12 = data size (NOT +0: that is the vptr) */
              } }
            r=0; }
        else if (MID(SetCooperativeLevel)) r=0;
        else if (MID(Acquire)||MID(Unacquire)||MID(Poll)) r=0;
        else if (MID(GetDeviceState)){
            uint32_t cb=A(c,1), p=A(c,2);
            { static uint32_t seen_cb[8]; static int ns=0;
              int f2=0; for (int q=0;q<ns;q++) if (seen_cb[q]==cb) f2=1;
              if (!f2 && ns<8){ seen_cb[ns++]=cb;
                fprintf(stderr,"  [input] GetDeviceState size=%u (dataFormat=0x%08x device=%u)\n",
                        cb, self?MR32(self+4):0,
                        (self && mem_is_committed(self+11)) ? MR32(self+8) : 0); } }
            if(p && cb && cb<4096u){
                mem_commit(p,cb); memset(g_mem+p,0,cb);
                /* The mouse: real host state, placed where THIS device's
                 * DIDATAFORMAT says (the engine asks for DIJOYSTATE2-sized
                 * buffers on it -- measured: cb=272), falling back to the
                 * DIMOUSESTATE2 layout when it declared no object list. */
                unsigned char m[20];
                if (metal_available()) metal_fill_mouse(m, 20);
                else memset(m, 0, sizeof m);
                uint32_t df = self ? MR32(self+4) : 0;
                int placed = 0;
                if (df && mem_is_committed(df+23)){
                    uint32_t osz=MR32(df+4), dsz=MR32(df+12), nobj=MR32(df+16), rg=MR32(df+20);
                    if (osz>=16u && osz<=64u && nobj && nobj<=64u && rg &&
                        mem_is_committed(rg + (nobj-1u)*osz + 15u)){
                        int nax=0, nb=0;
                        for (uint32_t i=0;i<nobj;i++){
                            uint32_t o=rg+i*osz, ofs=MR32(o+4), type=MR32(o+8);
                            if (ofs + 4u > cb) continue;
                            if (type & 0x000C0000u){              /* DIDFT_AXIS */
                                int v = nax < 3 ? (int)(int8_t)m[nax] : 0;
                                MR32(p+ofs) = (uint32_t)v; nax++; placed++;
                            } else if ((type & 0xFFu) == 0x0Cu){   /* DIDFT_PSHBUTTON */
                                if (12+nb < 20 && (m[12+nb] & 0x80)) MR8(p+ofs)=0x80;
                                nb++; placed++;
                            }
                        }
                    }
                }
                if (!placed && cb >= 16u){                       /* DIMOUSESTATE(2) */
                    memcpy(g_mem+p, m, cb < 20u ? 16u : 20u);
                }
                if (dkind == 2u){ g_dikey_calls++;
                    for (uint32_t q=12;q<20;q++) if (MR8(p+q)){ g_dikey_hits++; break; } }
            }
            r=0; }
        else if (MID(GetDeviceData)){                     /* the game polls the mouse state */
            uint32_t pcnt=A(c,3);
            if (pcnt && mem_is_committed(pcnt+3)) MR32(pcnt)=0;
            r=0; }
        else if (MID(GetCapabilities)){
            uint32_t p=A(c,1);
            if(p){ uint32_t sz=MR32(p); if(!sz||sz>256u) sz=44u; mem_commit(p,sz);
                   memset(g_mem+p,0,sz); MR32(p)=sz;
                   MR32(p+4)=0x00000001u;   /* DIDC_ATTACHED */
                   MR32(p+8)=0x00000212u;   /* DI8DEVTYPE_MOUSE */
                   MR32(p+12)=3; MR32(p+16)=8; }   /* dwAxes, dwButtons */
            r=0; }
        else if (MID(GetProperty)){
            uint32_t p=A(c,2);
            if(p){ uint32_t sz=MR32(p); if(sz && sz<=256u){ mem_commit(p,sz);
                   memset(g_mem+p+16,0,sz-16>0?sz-16:0); } }
            r=0; }
        else if (MID(SetProperty)) r=0;
        else if (MID(GetObjectInfo)){
            uint32_t p=A(c,nargs-1);
            if(p){ uint32_t sz=MR32(p); if(!sz||sz>512u) sz=32u; mem_commit(p,sz);
                   memset(g_mem+p,0,sz); MR32(p)=sz; }
            r=0; }
        else if (MID(SetEventNotification)) r=0;
        else if (!strncmp(nm,"Get",3) && nargs>=2){
            uint32_t p=A(c,nargs-1);
            if(p && p<0xE0000000u){ mem_commit(p,32); memset(g_mem+p,0,32); }
            r=0; }
        else r=0;
        if (di_tr) fprintf(stderr, " -> 0x%08x\n", r);
    }
    else if (iface==IF_QUERY){
        if      (MID(GetDevice)){ uint32_t p=A(c,1); if(p) MR32(p)=g_dev; com_addref(g_dev); r=0; }   /* D3D9: a reference */
        else if (MID(GetDataSize)) r=4;
        else if (MID(GetData)){ uint32_t p=A(c,1); if(p){mem_commit(p,4);MR32(p)=0;} r=0; }
        else r=0;
    }
    else if (iface==IF_SWAPCHAIN){
        if      (MID(GetDevice)){ uint32_t p=A(c,1); if(p) MR32(p)=g_dev; com_addref(g_dev); r=0; }   /* D3D9: a reference */
        else if (MID(GetBackBuffer)){ uint32_t pp=A(c,3), sf=bb_surface();      /* swap chain */
            if (sf) com_addref(sf);
            if(pp) MR32(pp)=sf; r=0; }
        else if (MID(Present)){ g_present++;
            /* card t_49b00e8a: quem chama o Present do SWAP CHAIN na janela do
             * join?  (O do device nunca e' usado por este jogo.) */
            { const char *jw = ENVC("PRESENTWHO");
              if (jw && *jw && g_present_no >= 340u && g_present_no <= 410u){
                  fprintf(stderr, "[preswho] sc #%u eip=0x%08x esp=0x%08x", g_present_no,
                          c->eip, c->esp);
                  for (int i = 0; i <= 7; i++){
                      uint32_t a = c->esp + 4u*(uint32_t)i;
                      if (!mem_is_committed(a)) break;
                      fprintf(stderr, " r%d=0x%08x", i, MR32(a));
                  }
                  fprintf(stderr, "\n"); fflush(stderr); } }
            /* A frame presented through a swap chain is a frame: it was
             * counted but never logged, so a swap-chain presenter read as
             * "Present 0" in every gate log.  Same evidence as the device's. */
            com_pp_note(0);   /* card t_f0fe5666: swap-chain Present, per thread */
            g_present_no++;
            if (g_present_no <= 3 || ENVC("F2_PRESENTLOG"))
                fprintf(stderr, "com: IDirect3DSwapChain9::Present #%u (slot) -> S_OK\n", g_present_no);
            /* R32: the process is killed by the gate's timeout, so the exit
             * report (com_report) never runs and every counter was unreadable.
             * Print a compact line every 60 frames instead: frames, draws,
             * where the textures in the device state came from, and the state
             * the draw path will see. */
            if (g_present_no % 60u == 0u){
                char loopst[192] = "";
                { void win32_loop_stats(char*, size_t); win32_loop_stats(loopst, sizeof loopst); }
                fprintf(stderr, "  [stats] present=%u draws=%llu settex ok=%llu null=%llu"
                                " zero=%llu stage!=0=%llu tex0=0x%08x metal0=%u vs=%u ps=%d"
                                " stage=%u,%u,%u fxtex=%d %s\n",
                        g_present_no, (unsigned long long)g_draw,
                        (unsigned long long)g_st_ok, (unsigned long long)g_st_null,
                        (unsigned long long)g_st_zero, (unsigned long long)g_st_other,
                        g_raw_tex[0], g_cur_tex, g_cur_vs, g_cur_ps_id,
                        g_tex_stage[1], g_tex_stage[2], g_tex_stage[3], g_fxtex_n, loopst); }
            { extern void autotest_on_present(CPU*); autotest_on_present(c); }
            /* card F4: the frame boundary is where the game samples input, so
             * a scheduled key change lands here (bfh_input.c). */
            g_swap_present_seen = 1;
            { void bfh_input_on_present(CPU*); bfh_input_on_present(c); }
            /* card F4: and the game's own clock for this frame (FETICK /
             * FIXFRAMETIME) -- it only ever ran in the device's Present, which
             * BFH never calls, so the front end's tick never advanced here. */
            com_frame_tick();
            /* card t_f3f2907e: e o relogio VIRTUAL do harness, que fecha o
             * frame aqui (IDirect3DSwapChain9::Present e' o frame boundary real
             * desta build -- medido 4.800/4.800 frames).  Sem isto ele so'
             * existia no Present do DEVICE, que o BFH nunca chama: base=0,
             * real_base=0 e o guest via 50 ms + 1 us por leitura de QPC. */
            { void vclock_tick(void); vclock_tick(); }
            /* card t_ea9737f1: quem ticka a LOGICA DE TELA depois da transicao?
             * O Present do swap chain e' a fronteira real do frame desta build
             * (o do device nunca e' chamado), entao e' aqui que se le, por frame,
             * o ponteiro global da logica ativa (0x115cdc8) que 0x406eef e
             * 0x419781 desreferenciam com `call *0x28(vt)`.
             *   LOGICGL=<n>          ledger do global a cada n presents
             *   INGBT=<p[,p2,...]>   pilha guest + global nos presents dados
             * (so' imprime quando as variaveis existem; custo zero fora disso) */
            { static long lg_step = -2;
              if (lg_step == -2){ const char *e = ENVC("LOGICGL"); lg_step = (e && *e) ? atol(e) : 0; }
              if (lg_step > 0 && (g_present_no % (uint32_t)lg_step) == 0u){
                  uint32_t L = mem_is_committed(0x115cdc8u) ? MR32(0x115cdc8u) : 0xFFFFFFFFu;
                  fprintf(stderr, "  [lg] present=%u logic=0x%08x", g_present_no, L);
                  if (L > 0x1000u && L != 0xFFFFFFFFu && mem_is_committed(L + 0x88u))
                      fprintf(stderr, " vt=0x%08x s4=0x%08x flag84=%u",
                              MR32(L), MR32(L + 4u), MR8(L + 0x84u));
                  fprintf(stderr, "\n"); fflush(stderr); }
              { static int ib_n = -1, ib_i = 0; static uint32_t ib_at[8];
                if (ib_n == -1){ ib_n = 0; const char *e = ENVC("INGBT");
                    while (e && *e && ib_n < 8){ ib_at[ib_n++] = (uint32_t)strtoul(e, 0, 0);
                        e = strchr(e, ','); if (e) e++; } }
                if (ib_i < ib_n && g_present_no >= ib_at[ib_i]){ ib_i++;
                    uint32_t L = mem_is_committed(0x115cdc8u) ? MR32(0x115cdc8u) : 0xFFFFFFFFu;
                    fprintf(stderr, "  [ingbt] Present #%u: logic=0x%08x\n", g_present_no, L);
                    guest_backtrace(c, 30); fflush(stderr); } } }
            { void watchdog_on_present(void); watchdog_on_present(); }
            texrep_frame();
            { extern void guest_cpu_mark(void); guest_cpu_mark(); }
            /* CARD D: this is the frame boundary the BFH renderer actually
             * uses (IDirect3DSwapChain9::Present from CreateAdditionalSwapChain
             * -- measured: 7 200 presents, device Present is never called).
             * Without this call the rasteriser never read the frame back. */
            { void com_census_frame(unsigned);
              if (g_present_no <= 3 || (g_present_no % 20u) == 0u || 1)
                  com_census_frame(g_present_no); }
            /* card t_d5f6a3d7 — timeline da lista de draw entries do viewport
             * (VPL=1): n/first/last/cap quando mudam, 1x por Present. */
            { void vpl_present_probe(unsigned); vpl_present_probe(g_present_no); }
            if (metal_available()) metal_present();
            r=0; }
        else if (!strncmp(nm,"Get",3) && nargs>=2){ uint32_t p=A(c,nargs-1);
            if(p && p<0xE0000000u){ mem_commit(p,64); memset(g_mem+p,0,64);} r=0; }
        else r=0;
    }
    else if (iface==IF_VSHADER || iface==IF_VDECL || iface==IF_STATEBLOCK || iface==IF_SIMPLE){
        if (iface==IF_STATEBLOCK && MID(Apply)){
            uint32_t self5=A(c,0);
            int bi = (self5 && mem_is_committed(self5+11)) ? (int)MR32(self5+8) : 0;
            if (bi > 0 && bi < MAXSB && g_sb[bi].used){
                SBlock *B = &g_sb[bi];
                const uint32_t *save_ovr = g_arg_ovr;
                int save_rep = g_sb_replay, save_rec = g_sb_rec;
                g_sb_replay = 1; g_sb_rec = 0;
                for (int k = 0; k < B->n; k++){
                    g_arg_ovr = B->r[k].a;
                    com_call(c, B->r[k].magic);
                }
                g_arg_ovr = save_ovr; g_sb_replay = save_rep; g_sb_rec = save_rec;
                g_sb_applied++;
            }
            r=0; }
        else if (iface==IF_STATEBLOCK && MID(Capture)){
            /* Rewrite every state in the block with its CURRENT value.  This
             * is how the game builds its save/restore idiom: record once,
             * Capture before changing, then Apply. */
            uint32_t self6=A(c,0);
            int bi = (self6 && mem_is_committed(self6+11)) ? (int)MR32(self6+8) : 0;
            if (bi > 0 && bi < MAXSB && g_sb[bi].used){
                SBlock *B = &g_sb[bi];
                for (int k = 0; k < B->n; k++){
                    SBRec *R = &B->r[k];
                    uint32_t mm = R->magic & 0xFFFFu;
                    uint32_t ifc = (R->magic>>16) & 0x1FFFu;
                    if (ifc >= NEL(g_if) || mm >= g_if[ifc].n) continue;
                    /* a cached numeric id instead of the method name: D3DX Begin
                     * captures 5 blocks per effect, the name compare was a hot spot */
                    int md;
                    if (ifc < MIDIF && mm < MIDM){
                        md = g_midc[ifc][mm];
                        if (!md) md = g_midc[ifc][mm] = (int16_t)mid_resolve(g_if[ifc].m[mm].name);
                    } else md = mid_resolve(g_if[ifc].m[mm].name);
                    if      (md == MID_SetRenderState){
                        if (R->a[1] < 256u) R->a[2] = g_rs[R->a[1]]; }
                    else if (md == MID_SetTextureStageState){
                        if (R->a[1] < 8u && R->a[2] < 40u) R->a[3] = g_tss_raw[R->a[1]][R->a[2]]; }
                    else if (md == MID_SetSamplerState){
                        if (R->a[1] < 16u && R->a[2] < 20u) R->a[3] = g_smp_raw[R->a[1]][R->a[2]]; }
                    else if (md == MID_SetTexture){
                        if (R->a[1] < 8u && R->a[2] != g_raw_tex[R->a[1]]){
                            uint32_t old = R->a[2];
                            R->a[2] = g_raw_tex[R->a[1]];
                            if (R->a[2]) com_addref(R->a[2]);
                            if (old) com_release(old); } }
                    else if (md == MID_SetVertexShader)      R->a[1] = g_raw_vs;
                    else if (md == MID_SetPixelShader)       R->a[1] = g_raw_ps;
                    else if (md == MID_SetVertexDeclaration) R->a[1] = g_raw_decl;
                    else if (md == MID_SetFVF)               R->a[1] = g_cur_fvf;
                }
                g_sb_captured++;
            }
            r=0; }
        else if (MID(GetDevice)){ uint32_t p=A(c,1); if(p) MR32(p)=g_dev; com_addref(g_dev); r=0; }   /* D3D9: a reference */
        else if (MID(GetFunction)||MID(GetDeclaration)){
            uint32_t self2=A(c,0), pdata=A(c,1), psize=A(c,2);
            uint32_t src = self2?MR32(self2+4):0, sz = self2?MR32(self2+8):0;
            if (pdata && src && sz){ mem_commit(pdata,sz); memcpy(g_mem+pdata, g_mem+src, sz); }
            if (psize){ mem_commit(psize,4); MR32(psize)=sz; }
            r=0; }
        else r=0;
    }
    /* BFH renderer services (F2): the locator hands out a stub for every name;
     * the stub answers everything else with 0 (missing settings read as 0 and
     * the renderer falls back to its defaults) so its D3D9 path can be traced
     * before the exe's real singletons are lifted. */
    else if (iface==IF_SVC){
        if (MID(GetService)){
            uint32_t pn=A(c,1);
            char sname[64]; SvcStr sstr; int have = 0;
            memset(&sstr, 0, sizeof sstr);
            /* ~20 calls per boot: resolving the name always keeps the old
             * "[svc] GetService(\"...\")" grep surface working (BFH_SVCLOG adds
             * the call site, the slot, the string fields and the stub id). */
            have = svc_name_from_args(c, sname, sizeof sname, &sstr);
            /* SVCDBG=1: the renderer asks for ~17 services while initDll runs.
             * The name is a std::string's c_str() built by the DLL itself, so a
             * bug in the string HLE shows up here as a garbage or empty name:
             * log the pointer, the raw text of every stack slot that looks like
             * a string, and the object handed back. */
            if (ENVC("SVCDBG")){
                static int n = 0;
                char tb[3][64];
                for (int k = 0; k < 3; k++){
                    uint32_t p = A(c,(uint32_t)k);
                    tb[k][0] = 0;
                    if (p > 0x1000u && mem_is_committed(p) && mem_is_committed(p + 40)){
                        int j = 0;
                        for (; j < 60; j++){ uint8_t ch = MR8(p + (uint32_t)j);
                            if (!ch) break;
                            tb[k][j] = (ch >= 32 && ch < 127) ? (char)ch : '.';
                        }
                        tb[k][j] = 0;
                    }
                }
                fprintf(stderr, "[svcdbg] #%d from 0x%08x a0=0x%08x \"%s\" | a1=0x%08x \"%s\" | a2=0x%08x \"%s\"\n",
                        n++, c->eip, A(c,0), tb[0], A(c,1), tb[1], A(c,2), tb[2]);
                { /* the real signature is GetService(const std::string&): dump the
                   * object the first argument points at, in MSVC9 string layout */
                  uint32_t o = A(c,0);
                  if (o > 0x1000u && mem_is_committed(o) && mem_is_committed(o + 27u)){
                      uint32_t sz = MR32(o + 16u), rs2 = MR32(o + 20u), p = MR32(o);
                      char txt[80]; int j = 0;
                      uint32_t dd = (rs2 >= 16u) ? p : o;
                      if (mem_is_committed(dd)){
                          for (; j < 64 && mem_is_committed(dd + (uint32_t)j); j++){
                              uint8_t ch = MR8(dd + (uint32_t)j); if (!ch) break;
                              txt[j] = (ch >= 32 && ch < 127) ? (char)ch : '.';
                          }
                      }
                      txt[j] = 0;
                      fprintf(stderr, "[svcdbg]   str@0x%08x size=%u res=%u _Bx=0x%08x -> \"%s\"\n",
                              o, sz, rs2, p, txt);
                  } }
            }
            r = com_new(IF_STUB, 32);
            /* Same line the F2 evidence was grepped with, now carrying the name
             * the renderer actually passed (a0, an MSVCP90 std::string). */
            if (have)
                fprintf(stderr, "[svc] GetService(\"%s\") -> 0x%08x\n", sname, r);
            else { char t[64];
                if (pn && mem_is_committed(pn) && svc_text_at(pn, t, sizeof t) >= 2)
                    fprintf(stderr, "[svc] GetService(\"%s\") -> 0x%08x\n", t, r); }
            if (svclog_on()){
                static int ns = 0;
                int id = g_svc_reg_n;
                if (g_svc_reg_n < SVC_REG_MAX){
                    g_svc_reg[g_svc_reg_n].obj = r;
                    snprintf(g_svc_reg[g_svc_reg_n].name, sizeof g_svc_reg[0].name,
                             "%s", have ? sname : "<unnamed>");
                    g_svc_reg_n++;
                }
                if (have)
                    fprintf(stderr, "[svclog] #%d s18 GetService(\"%s\") sz=%u cap=%u text@0x%08x ret=0x%08x -> STUB 0x%08x (id %d; no implementation: the exe's singleton is not lifted)\n",
                            ns++, sname, sstr.sz, sstr.cap, sstr.src, c->eip, r, id);
                else
                    fprintf(stderr, "[svclog] #%d s18 GetService(<NAME UNRESOLVED>) ret=0x%08x a0=0x%08x a1=0x%08x a2=0x%08x ecx=0x%08x -> STUB 0x%08x (id %d)\n",
                            ns++, c->eip, A(c,0), A(c,1), A(c,2), c->ecx, r, id);
                /* the argument object, 8 dwords: settles the std::string layout
                 * when the name does not resolve (see msvcp_str.c) */
                { uint32_t o = A(c,0);
                  if (o > 0x1000u && mem_is_committed(o) && mem_is_committed(o + 31u))
                      fprintf(stderr, "[svclog]    arg0 blob 0x%08x: %08x %08x %08x %08x %08x %08x %08x %08x\n",
                              o, MR32(o), MR32(o+4), MR32(o+8), MR32(o+12),
                              MR32(o+16), MR32(o+20), MR32(o+24), MR32(o+28)); }
            }
        }
        else if (MID(AddRef)) r=2;
        else if (MID(Release)) r=1;
        else r=0;
    }
    else if (iface==IF_STUB){
        /* Every slot of a service stub answers 0.  BFH_SVCLOG names the
         * service this object came from and the slot, so a crash that
         * reports only "last COM=s14 m14" can be pinned to
         * "<service>::s14" and to the caller that asked for it. */
        if (svclog_on()){
            /* 'this' is in ECX for the thiscall sites (measured: RendDX9's
             * ctor does `mov ecx,[0x70467960]; mov eax,[ecx]; call
             * [eax+0x38]`), in the first stack slot for the ones that call
             * through the vtable pointer.  Try both against the registry. */
            uint32_t cands[2] = { c->ecx, A(c,0) };
            const char *sn = 0; uint32_t self = 0;
            for (int i = 0; i < 2 && !sn; i++){
                const char *n = svc_obj_lookup(cands[i]);
                if (n){ sn = n; self = cands[i]; }
            }
            if (!sn){ sn = "<?, not an object from GetService>"; self = c->ecx; }
            fprintf(stderr, "[svclog] STUB %s::s%u self=0x%08x ret=0x%08x"
                            " a1=0x%08x a2=0x%08x a3=0x%08x -> 0 (stub default)\n",
                    sn, m, self, c->eip, A(c,0), A(c,1), A(c,2));
        }
        r=0; }
    /* ID3DXBuffer (F2): GetBufferPointer@0xc / GetBufferSize@0x10.  The D3DX
     * API is not vtable-indexed into M_DEVICE-style ids, so dispatch by slot. */
    else if (iface==IF_D3DXBUF){
        if (m==3){ r = MR32(A(c,0)+4u); }        /* GetBufferPointer */
        else if (m==4){ r = MR32(A(c,0)+8u); }   /* GetBufferSize    */
        else r = 0;
    }
    /* ID3DXLine (F3f): the object D3DXCreateLine hands the renderer; its
     * vtable is d3dx9_29's own 20-slot layout (d3d9_tables.h), so dispatch by
     * slot like the effect/buffer objects above. */
    else if (iface==IF_D3DXLINE){
        r = line_call(c, m); }
    /* ID3DXFont (F4): the object D3DXCreateFontA hands RendDX9's FontManager;
     * its vtable is d3dx9_29's own 18-slot layout (d3d9_tables.h). */
    else if (iface==IF_D3DXFONT){
        r = font_call(c, m); }
    /* ID3DXMesh (d3dx9_29, card t_7ed88b2a): the objects D3DXCreateBox/
     * Cylinder/Sphere hand the renderer; 30-slot table measured from the
     * DLL's own 0x405950 (d3d9_tables.h). */
    else if (iface==IF_D3DXMESH){
        r = mesh_call_log(c, (unsigned)m); }
    /* ID3DXEffect / ID3DXEffectCompiler / ID3DXEffectPool (F3e): the objects
     * D3DXCreateEffect* hand to the renderer.  fx_call dispatches by slot
     * because the D3DX vtables are not D3D9's (see d3d9_tables.h). */
    else if (iface==IF_D3DXEFFECT || iface==IF_D3DXEFFCOMP || iface==IF_EFFPOOL){
        r = fx_call(c, iface, (int)m); }
    /* DxDiag (F2): the DirectX version probe of the lifted renderer. */
    else if (iface==IF_DXDIAG || iface==IF_DXDIAGC){
        uint32_t bx0 = c->ebx;
        if (ENVC("DXREGDBG")) fprintf(stderr, "  [dxreg] %s m%u ebx in=%08x", g_if[iface].name, m, bx0);
        if (MID(AddRef)) r = 2;
        else if (MID(Release)) r = 1;
        else if (iface==IF_DXDIAG && m==3){          /* Initialize(params) */
            uint32_t pp = A(c,1);
            if (pp && mem_is_committed(pp+15)){ MR32(pp+8) = 1; }  /* bValid */
            r = 0; }
        else if (iface==IF_DXDIAG && m==4){          /* GetRootContainer(&c) */
            uint32_t out = A(c,1), o = dxdiag_child(0);
            if (out){ mem_commit(out,4); MR32(out) = o; }
            r = 0; }
        else if (iface==IF_DXDIAGC && m==3){         /* GetNumberOfChildContainers(&n) */
            /* the containers the renderer walks ("DxDiag_DisplayDevices") hold
             * per-adapter children; our adapter is the D3D9 device it creates
             * later, and the version/memory properties it reads are answered
             * directly, so there is nothing to enumerate here. */
            uint32_t out = A(c,1);
            if (out){ mem_commit(out,4); MR32(out) = 0; }
            r = 0; }
        else if (m==5) r = dxdiag_getchild(A(c,0), A(c,1), A(c,2));  /* child container */
        else if (m==8) r = dxdiag_getprop (A(c,0), A(c,1), A(c,2));  /* property        */
        else r = 0;
        if (ENVC("DXREGDBG")) fprintf(stderr, " ebx out=%08x r=%08x\n", c->ebx, r);
        (void)bx0; }
    else r=0;

    g_last_nm = nm; g_last_m = (int)m;
    /* COMWHO=1: one line per (method,call site) for the frame-boundary
     * methods.  It answers "who starts a scene that never ends?" with the
     * guest return address instead of a guess. */
    { static int on = -1;
      if (on < 0) on = getenv("COMWHO") ? 1 : 0;
      if (on && (MID(BeginScene)||MID(Clear)||MID(EndScene)||MID(Present)||
                 MID(DrawPrimitive)||MID(DrawPrimitiveUP)||MID(DrawIndexedPrimitive))){
          static char seen[48][24]; static uint32_t sites[48]; static int ns = 0;
          int dup = 0;
          for (int i = 0; i < ns; i++) if (sites[i] == c->eip && !strcmp(seen[i], nm)){ dup = 1; break; }
          if (!dup && ns < 48){ sites[ns] = c->eip; snprintf(seen[ns], 24, "%s", nm); ns++;
              fprintf(stderr, "  [comwho] %-12s from 0x%08x\n", nm, c->eip); } } }
    { static int all = -1;
      if (all < 0) all = getenv("COMTRACEALL") ? 1 : 0;
      if (all){ static long nb = 0;
          if (nb++ < 30000) fprintf(stderr,"  [seq] %s::%s (%d) from 0x%08x -> 0x%08x\n",
                  g_if[iface].name, nm, nargs, c->eip, r); } }
    if (g_com_trace && !MID(Present) && strncmp(nm,"Draw",4)
        && !MID(SetRenderState) && !MID(SetTextureStageState))
        fprintf(stderr,"  [COM] %s::%-28s (%d arg) -> 0x%08x%s\n",
                g_if[iface].name, nm, nargs, r, impl?"":" [MISSING]");
    if(!impl) g_com_unimpl++;
    c->eax=r;
    if (!g_sb_replay) c->esp += 4u*(uint32_t)nargs;
    return 1;
}

static uint32_t g_ds = 0;
/* DirectSoundCreate(lpGuid, ppDS, pUnkOuter) */
uint32_t com_directsoundcreate(uint32_t ppDS){
    if (!g_ds){ g_ds = com_new(IF_DS, 64); CH_FLAGS(g_ds) |= CF_DEVICE;
        fprintf(stderr,"com: IDirectSound object 0x%08x\n", g_ds); }
    else com_addref(g_ds);                  /* every create hands out a reference */
    if (ppDS) MR32(ppDS) = g_ds;
    return 0;
}

static uint32_t g_di8 = 0;
/* DirectInput8Create(hinst, dwVersion, riidltf, ppvOut, punkOuter) */
uint32_t com_directinput8create(uint32_t ppvOut){
    if (!g_di8){ g_di8 = com_new(IF_DI8, 64); CH_FLAGS(g_di8) |= CF_DEVICE;
        fprintf(stderr,"com: IDirectInput8 object 0x%08x\n", g_di8); }
    else com_addref(g_di8);
    if (ppvOut) MR32(ppvOut) = g_di8;
    return 0;                       /* DI_OK */
}

/* the harness creates objects before any com_call: give them the CPU */
void com_set_cpu(CPU *c){ g_com_cpu = c; }
uint32_t com_new_stub_obj(void){ return com_new(IF_STUB, 32); }
/* A 0x400-byte page whose EVERY dword is a valid IRdxServiceStub bridge
 * address.  Some guest code stores a 32-bit value in a member and later
 * calls through it as if it were an object's vptr (`mov ecx,[esi+0x10];
 * mov eax,[ecx]; call [eax+0x40]` in the destructor at 0x40b01a, measured:
 * the member held GdiplusStartup's token).  Handing out this page as the
 * token keeps such a call inside the COM stub layer instead of jumping to
 * address 0 and destroying the caller's stack. */
uint32_t com_new_stub_table(void){
    unsigned n = g_if[IF_STUB].n; if (!n) return 0;
    uint32_t p = com_alloc(0x400);
    if (!p) return 0;
    for (uint32_t i = 0; i < 0x100; i++) MR32(p + 4u*i) = COM_MAGIC | (IF_STUB<<16) | (i % n);
    return p;
}
/* the renderer's service locator (renddx9 initDll's argument object) */
uint32_t com_new_service_locator(void){ return com_new(IF_SVC, 8); }

uint32_t com_device_obj(void){ return g_dev; }
uint32_t com_direct3dcreate9(void){
    if(!g_d3d9){ g_d3d9=com_new(IF_D3D9,64); CH_FLAGS(g_d3d9) |= CF_DEVICE;
        fprintf(stderr,"com: IDirect3D9 object 0x%08x\n", g_d3d9); }
    else com_addref(g_d3d9);
    return g_d3d9;
}
/* NFSU2_COMLIVE=1 (test-only): live objects per interface on every [status]. */
int com_live_line(char *buf, size_t n){
    static const char *const ab[] = { "?", "d3d", "dev", "tex", "vb", "ib", "surf", "simple", "vs", "decl",
                                      "sb", "swap", "query", "di", "didev", "ds", "dsbuf" };
    int k = 0;
    for (unsigned i = 1; i < NEL(g_if) && k < (int)n - 24; i++){
        uint64_t live = g_com_new_n[i] - g_com_del_n[i];
        if (live) k += snprintf(buf + k, n - (size_t)k, " %s=%llu", i < NEL(ab) ? ab[i] : "?", (unsigned long long)live);
    }
    return k;
}
/* [status] com=/gbuf=: COM object and Lock-buffer arenas (heap.c). */
void com_mem_stats(uint64_t *com_bytes, uint64_t *buf_bytes, uint64_t *objs){
    if (gheap_bump()){ *com_bytes = com_ptr - COM_BASE; *buf_bytes = gbuf_ptr - GBUF_BASE; }
    else { *com_bytes = g_com_bytes; *buf_bytes = g_gbuf_bytes; }
    *objs = g_com_live;
}
void com_init(void){
#ifndef __wasm__
    mem_commit(COM_BASE,0x10000);
#endif
   
    { extern char **environ; (void)environ; }
}
static uint64_t *g_ptype = 0, *g_stride = 0;
void draw_stats_save(uint64_t *a, uint64_t *b){ g_ptype=a; g_stride=b; }

void com_report(void){
    fprintf(stderr,"\n=== COM / D3D9 LAYER ===\n");
    ws_report();
#ifdef __wasm__
    { void headlights_report(void); headlights_report(); }
#endif
    if (g_aspfix != 1.f)
        { fprintf(stderr,"  widescreen       : aspfix %.4f, %lu perspective / %lu orthographic draws\n",
                  g_aspfix, g_asp_persp, g_asp_ortho);
          fprintf(stderr,"  renderer Hor+ into render targets: %lu cube face draws, %lu other\n",
                  g_asp_cube, g_asp_rt);
          for (unsigned v2 = 0; v2 < MAXVS; v2++)
              if (g_asp_np[v2] || g_asp_no[v2])
                  fprintf(stderr,"     vs=%-3u cx=%-3d cw=%-3d  persp %8lu / ortho %8lu  c[cw].w=%.3f\n",
                          v2, g_pos_cx[v2], g_pos_cw[v2], g_asp_np[v2], g_asp_no[v2], g_asp_cw3[v2]); }
    if (ENVC("RSLOG")){
        /* the states rs_apply() actually uses */
        static const unsigned handled[] = {7,14,15,19,20,22,23,24,25,27,168,171,193};
        fprintf(stderr,"  --- SetRenderState use (UNHANDLED ones starred) ---\n");
        for (unsigned i=0;i<256;i++){
            if (!g_rs_hits[i]) continue;
            int h=0; for (unsigned k=0;k<sizeof handled/sizeof*handled;k++) if(handled[k]==i) h=1;
            fprintf(stderr,"   %c st=%-3u %8u times  values:", h?' ':'*', i, g_rs_hits[i]);
            for (int k=0;k<g_rs_nval[i];k++){
                float f; memcpy(&f,&g_rs_vals[i][k],4);
                fprintf(stderr," 0x%x(%g)", g_rs_vals[i][k], f);
            }
            fprintf(stderr,"%s\n", g_rs_nval[i]>=4?" ...":"");
        }
    }
    fprintf(stderr,"  SetRenderState    : %llu applied, %llu SKIPPED (%.1f%% were redundant)\n",
            (unsigned long long)g_rs_run, (unsigned long long)g_rs_skip,
            100.0*(double)g_rs_skip/(double)((g_rs_skip+g_rs_run) ? (g_rs_skip+g_rs_run) : 1));
    fprintf(stderr,"  COM calls in total : %llu\n",(unsigned long long)g_com_calls);
    fprintf(stderr,"  Present (frames)   : %llu\n",(unsigned long long)g_present);
    if (metal_available())
        fprintf(stderr,"  Metal presents     : %ld frames, %ld triangles\n"
                       "  Metal textures     : %ld created, %ld uploads\n",
                metal_frames(), metal_tris(),
                metal_tex_created(), metal_tex_uploaded());
    fprintf(stderr,"  Draw* calls        : %llu\n",(unsigned long long)g_draw);
    fprintf(stderr,"  ps constant file   : highest used c%u, %u writes at 32 and above\n",
            g_psc_max ? g_psc_max-1u : 0u, g_psc_drop);
    fprintf(stderr,"  COM objects by interface (created / destroyed / AddRef calls / Release calls):%s\n",
            com_frees() ? "" : "  [NFSU2_COMFREE=0: never destroyed]");
    for (unsigned i = 1; i < NEL(g_if) && i < MSTAT_IF; i++)
        if (g_com_new_n[i] || g_mstat[i][1] || g_mstat[i][2])
            fprintf(stderr,"    %-28s %9llu / %9llu / %10llu / %10llu\n", g_if[i].name, (unsigned long long)g_com_new_n[i],
                    (unsigned long long)g_com_del_n[i], (unsigned long long)g_mstat[i][1], (unsigned long long)g_mstat[i][2]);
    { unsigned long metal_tex_released(void);
      fprintf(stderr,"  COM lifetime      : %llu live objects, %llu over-released (kept), %llu calls on non-objects,"
                     " %llu uncached child surfaces; Metal textures released %lu\n",
              (unsigned long long)g_com_live, (unsigned long long)g_com_overrel, (unsigned long long)g_com_bad,
              (unsigned long long)g_child_uncached, metal_available() ? metal_tex_released() : 0ul); }
    { uint64_t cb, bb, ob; com_mem_stats(&cb, &bb, &ob);
      fprintf(stderr,"  guest COM heap     : %llu KB\n", (unsigned long long)(cb / 1024u));
      fprintf(stderr,"  guest buffer heap  : %llu KB\n", (unsigned long long)(bb / 1024u)); }
    if (g_ptype){
        static const char *PT[] = {"?","POINTLIST","LINELIST","LINESTRIP",
                                   "TRIANGLELIST","TRIANGLESTRIP","TRIANGLEFAN","?"};
        fprintf(stderr,"  --- DrawPrimitiveUP: primitive types ---\n");
        for (int i=0;i<8;i++) if (g_ptype[i])
            fprintf(stderr,"    %-16s %llu\n", PT[i], (unsigned long long)g_ptype[i]);
        fprintf(stderr,"  --- vertex strides ---\n");
        for (int i=0;i<64;i++) if (g_stride[i])
            fprintf(stderr,"    %3d bytes %llu\n", i*4, (unsigned long long)g_stride[i]);
    }
    fprintf(stderr,"  --- DirectInput / DirectSound calls ---\n");
    { int any=0;
      for (unsigned i=1;i<NEL(g_if) && i<MSTAT_IF;i++){
        if (i!=IF_DI8 && i!=IF_DIDEV && i!=IF_DIEFF && i!=IF_DS && i!=IF_DSBUF && i!=IF_QUERY) continue;
        for (unsigned j=0;j<g_if[i].n && j<MSTAT_M;j++)
            if (g_mstat[i][j]){ any=1;
                fprintf(stderr,"    %-26s %-26s %llu\n",
                        g_if[i].name, g_if[i].m[j].name,
                        (unsigned long long)g_mstat[i][j]); }
      }
      if(!any) fprintf(stderr,"    (no calls)\n");
    }
    fprintf(stderr,"  vertex shaders    : %llu draws with a shader, %llu without, %u compiled\n",
            (unsigned long long)g_vs_draws, (unsigned long long)g_ff_draws, g_vsprogn-1);
    fprintf(stderr,"  state blocks      : %d slots, %llu Apply, %llu Capture, "
            "%llu records overflowed, %llu found no slot\n",
            g_sbn-1, (unsigned long long)g_sb_applied,
            (unsigned long long)g_sb_captured, (unsigned long long)g_sb_dropped,
            (unsigned long long)g_sb_full);
    fprintf(stderr,"  GPU vertex shaders: %llu draws on the GPU, %llu translations rejected,"
            " %d/%d (shader,decl) pairs registered\n",
            (unsigned long long)g_gpuvs_draws, (unsigned long long)g_gpuvs_fail,
            g_gvs_next-1, g_gvsn);
    fprintf(stderr,"  indexed draws      : %llu from the pool, old path: strip/fan %llu, object %llu, new lock %llu, "
            "align/bounds %llu, mirror %llu, index out of range %llu\n",
            (unsigned long long)g_dip_ix, (unsigned long long)g_dip_ixfb[0], (unsigned long long)g_dip_ixfb[1],
            (unsigned long long)g_dip_ixfb[2], (unsigned long long)g_dip_ixfb[3], (unsigned long long)g_dip_ixfb[4],
            (unsigned long long)g_dip_ixfb[5]);
    { unsigned ovrv=0, ovkb=0; void metal_raw_overflow(unsigned*,unsigned*);
      metal_raw_overflow(&ovrv,&ovkb);
      if (ovrv || ovkb || g_gpuvs_drop)
          fprintf(stderr,"  GPU vertex arena overflow : %u verts, %u constants, %llu draws went back to the CPU\n",
                  ovrv, ovkb, (unsigned long long)g_gpuvs_drop); }
    if (metal_available())
        fprintf(stderr,"  dropped frames    : %ld\n", metal_frames_dropped());
    { extern uint64_t g_icall_hits;
      if (ENVC("ICALL"))
          fprintf(stderr,"  ICALL hits        : %llu\n", (unsigned long long)g_icall_hits); }
    { const char *cp = ENVC("COVREPORT");
      if (cp){ void cov_report(const char*); cov_report(cp); } }
    { extern uint64_t g_timer_ticks;
      fprintf(stderr,"  timer ticks       : %llu\n", (unsigned long long)g_timer_ticks); }
    fprintf(stderr,"  draw matrices     : %llu valid, %llu bad\n",
            (unsigned long long)g_mat_ok,(unsigned long long)g_mat_bad);
    fprintf(stderr,"  FIXMAT pattern    : %llu times (bad front-end WVP matrix)\n", (unsigned long long)g_fixmat_hits);
    dikbd_report();
    fprintf(stderr,"  DI device enum    : %llu enumerations, %llu object enumerations\n",
            (unsigned long long)g_di_enum, (unsigned long long)g_di_objs);
    for (int q2 = 0; g_lk_tid && q2 < 8; q2++){
        if (!g_lk_tid[q2]) continue;
        fprintf(stderr,"  [lock] tid=%u  locks=%u  total=%.1f KB\n",
                g_lk_tid[q2]-1u, g_lk_cnt[q2], g_lk_byt[q2]/1024.0);
    }
    for (int q2 = 0; q2 < g_lock_n; q2++){
        uint32_t o2 = g_lock_obj[q2];
        fprintf(stderr,"  [lock] object 0x%08x  sound-id=%u  size=%u  locks=%u\n",
                o2, (o2 && mem_is_committed(o2+31)) ? MR32(o2+28) : 0u,
                (o2 && mem_is_committed(o2+7)) ? MR32(o2+4) : 0u, g_lock_cnt[q2]);
    }
    fprintf(stderr,"  sound buffers     : %llu non-empty writes, %llu empty writes, %.1f KB, %llu Play\n",
            (unsigned long long)g_snd_nonzero,(unsigned long long)g_snd_zero,
            g_snd_bytes/1024.0,(unsigned long long)g_snd_play);
    audio_report();
    fprintf(stderr,"  keyboard reads    : %llu calls, %llu with a key down\n",
            (unsigned long long)g_dikey_calls,(unsigned long long)g_dikey_hits);
    fprintf(stderr,"  RT textures created: %llu\n",(unsigned long long)g_rt_tex);
    { void metal_miplevel_report(void); if (metal_available()) metal_miplevel_report(); }
    texrep_report();
    fprintf(stderr,"  render target     : to a texture %llu, to the screen %llu\n",
            (unsigned long long)g_rt_set,(unsigned long long)g_rt_screen);
    fprintf(stderr,"  SetTexture        : valid %llu, NULL %llu, id=0 %llu, stage!=0 %llu\n",
            (unsigned long long)g_st_ok,(unsigned long long)g_st_null,
            (unsigned long long)g_st_zero,(unsigned long long)g_st_other);
    fprintf(stderr,"  texture creation  : %llu failed\n", (unsigned long long)g_tex_fail);
    fprintf(stderr,"  of which vs_run   : %.2f s\n", g_t_vs_ns/1e9);
    fprintf(stderr,"  --- VERTICES PER SHADER ---\n");
    for (int q=0;q<8;q++){
        uint64_t best=0; int bi=-1;
        for (int w=0;w<64;w++) if (g_v_per_vs[w]>best){ best=g_v_per_vs[w]; bi=w; }
        if (bi<0) break;
        fprintf(stderr,"     vs%-3d %12llu verts (%.1f%%)  %u instructions\n", bi,
                (unsigned long long)best,
                g_v_xform ? 100.0*(double)best/(double)g_v_xform : 0.0,
                (bi>0 && (unsigned)bi<g_vsprogn && g_vsprog[bi]) ? vs_ninstr(g_vsprog[bi]) : 0u);
        g_v_per_vs[bi]=0;
    }
    fprintf(stderr,"  draw path time    : %.2f s (with DRAWTIME=1), %llu verts transformed (%.1f M verts/s)\n",
            g_t_draw_ns/1e9, (unsigned long long)g_v_xform,
            g_t_draw_ns ? (double)g_v_xform/(g_t_draw_ns/1000.0) : 0.0);
    fprintf(stderr,"  bound tex stages  : 1: %llu, 2: %llu, 3: %llu, 4: %llu draws\n",
            (unsigned long long)g_stage_hist[0],(unsigned long long)g_stage_hist[1],
            (unsigned long long)g_stage_hist[2],(unsigned long long)g_stage_hist[3]);
    fprintf(stderr,"  indexed draws    : %llu draws, %llu triangles, %llu skipped\n",
            (unsigned long long)g_dip_draws,(unsigned long long)g_dip_tris,
            (unsigned long long)g_dip_skip);
    fprintf(stderr,"  raw position range: x[%.4g..%.4g] y[%.4g..%.4g] z[%.4g..%.4g]\n",
            g_rmin[0],g_rmax[0],g_rmin[1],g_rmax[1],g_rmin[2],g_rmax[2]);
    fprintf(stderr,"  vertex positions  : on screen %llu, off %llu, w<=0 %llu\n",
            (unsigned long long)g_v_in, (unsigned long long)g_v_out,
            (unsigned long long)g_v_badw);
    for (unsigned q=1; q<g_vsprogn && q<6; q++)
        fprintf(stderr,"     vs%u: version %u.%u, %u instructions, %u unknown\n", q,
                vs_version(g_vsprog[q])>>8, vs_version(g_vsprog[q])&0xFF,
                vs_ninstr(g_vsprog[q]), vs_unknown(g_vsprog[q]));
    fprintf(stderr,"  --- MOST CALLED D3D9/COM METHODS ---\n");
    for (int k=0;k<120;k++){
        uint64_t best=0; int bi=0,bm=0;
        for (unsigned i=1;i<NEL(g_if) && i<MSTAT_IF;i++)
            for (unsigned j=0;j<g_if[i].n && j<MSTAT_M;j++)
                if (g_mstat[i][j]>best){ best=g_mstat[i][j]; bi=(int)i; bm=(int)j; }
        if (!best) break;
        fprintf(stderr,"    %-26s %-28s %llu\n",
                g_if[bi].name, g_if[bi].m[bm].name, (unsigned long long)best);
        g_mstat[bi][bm]=0;
    }
}

static void fill_caps(uint32_t p){
    /* sizeof(D3DCAPS9) = 0x130 (its last field, MaxPixelShader30InstructionSlots, is at 0x12C): clearing
     * more wrote over whatever the caller keeps after its copy */
    mem_commit(p,0x130); memset(g_mem+p,0,0x130);
    MR32(p+0x00)=1; MR32(p+0x08)=0x00020000; MR32(p+0x0C)=0x00000002;
    MR32(p+0x10)=0x00000020; MR32(p+0x14)=0x80000001; MR32(p+0x18)=1;
    MR32(p+0x1C)=0x001BBEF0; MR32(p+0x20)=0x0000033F; MR32(p+0x24)=0x0F730191;
    MR32(p+0x28)=0x000000FF; MR32(p+0x2C)=0x00003FFF; MR32(p+0x30)=0x00003FFF;
    MR32(p+0x34)=0x000000FF; MR32(p+0x38)=0x0008FFFF; MR32(p+0x3C)=0x0021EDA5;
    MR32(p+0x40)=0x07030700; MR32(p+0x44)=0x07030700; MR32(p+0x48)=0x07030700;
    MR32(p+0x4C)=0x0000003F; MR32(p+0x50)=0x0000003F; MR32(p+0x54)=0x0000001F;
    MR32(p+0x58)=4096; MR32(p+0x5C)=4096; MR32(p+0x60)=256; MR32(p+0x64)=8192;
    MR32(p+0x68)=4096; MR32(p+0x6C)=16;
    MRF32(p+0x70)=1.0e10f; MRF32(p+0x74)=-32768.0f; MRF32(p+0x78)=-32768.0f;
    MRF32(p+0x7C)=32768.0f; MRF32(p+0x80)=32768.0f; MRF32(p+0x84)=0.0f;
    MR32(p+0x88)=0x000001FF; MR32(p+0x8C)=0x00100008; MR32(p+0x90)=0x03FFFFFF;
    MR32(p+0x94)=8; MR32(p+0x98)=8; MR32(p+0x9C)=0x0000013B;
    MR32(p+0xA0)=8; MR32(p+0xA4)=6; MR32(p+0xA8)=4; MR32(p+0xAC)=8;
    MRF32(p+0xB0)=256.0f; MR32(p+0xB4)=1048575; MR32(p+0xB8)=1048575;
    MR32(p+0xBC)=16; MR32(p+0xC0)=508;
    { /* Shader version settable from the environment (SM=0 -> fixed function) */
      const char *sm = ENVC("D3D_SM");
      uint32_t vs=0xFFFE0200u, ps=0xFFFF0200u;
      if (sm){ int v=atoi(sm);
        if (v==0){ vs=0; ps=0; }
        else if (v==11){ vs=0xFFFE0101u; ps=0xFFFF0101u; }
        else if (v==14){ vs=0xFFFE0101u; ps=0xFFFF0104u; }
      }
      MR32(p+0xC4)=vs; MR32(p+0xC8)=256; MR32(p+0xCC)=ps; }
    MRF32(p+0xD0)=8.0f; MR32(p+0xD4)=0x00000051;
}

/* ---- FONTSELFTEST=1: prove the ID3DXFont object by CALLING it ------------
 * The gate can only show that D3DXCreateFontA now returns a real object (8 of
 * them in r28) and that the guest stored it; RendDX9 does not call a font
 * method inside the 240 s window.  So the object's contract is proven here,
 * through the SAME entry the guest's `call [vtbl+0x38]` reaches -- com_call --
 * with a synthetic CPU and a scratch stack:
 *   - the ESP delta after each call is 4*nargs of the measured table (a wrong
 *     count is exactly the class of bug r27 chased in the import tables);
 *   - GetDevice/GetDescA/GetTextMetricsA/GetGlyphData answer from the object;
 *   - DrawTextA measures the string and writes the DT_CALCRECT box.
 * Called from win32_init right after com_init (heap + vtables live by then).
 */
static uint32_t fsel_base;
static uint32_t fsel_call(CPU *c, uint32_t obj, unsigned slot, const uint32_t *a, int n, uint32_t *esp_out){
    /* only the argument frame is wiped: the string / RECT / DESC buffers live
     * at +0x200 and must survive into the call. */
    memset(g_mem + fsel_base, 0, 0x100);
    MR32(fsel_base) = 0xDEADBEEFu;                       /* the return address */
    for (int i = 0; i < n; i++) MR32(fsel_base + 4u + 4u*(uint32_t)i) = a[i];
    c->esp = fsel_base; c->eax = 0xFFFFFFFFu;
    com_call(c, COM_MAGIC | (IF_D3DXFONT << 16) | slot);
    *esp_out = c->esp;
    return c->eax;
}
int com_font_selftest(void){
    int fails = 0;
    CPU cpu; memset(&cpu, 0, sizeof cpu);
    fsel_base = com_scratch(0x800);
    if (!fsel_base){ fprintf(stderr, "[fontsel] no scratch memory\n"); return 1; }
    uint32_t str = fsel_base + 0x200u, rect = fsel_base + 0x240u, pp = fsel_base + 0x260u;
    uint32_t tm = fsel_base + 0x280u, desc = fsel_base + 0x2c0u, bb = fsel_base + 0x2e0u;
    uint32_t inc = fsel_base + 0x2f0u;
    strcpy((char *)(g_mem + str), "AB\nCDE");

    uint32_t f = com_d3dxfont_new(0x30000840u, 20, 0, 700, 0, 0, 0, 4, 4, 0, "Century Gothic");
    printf("[fontsel] D3DXCreateFontA(h=20) -> 0x%08x vtbl=0x%08x slots=%u  %s\n",
           f, f ? MR32(f) : 0u, (unsigned)NEL(M_D3DXFONT), f ? "OK" : "FAIL");
    if (!f) return 1;

    {   /* 3 GetDevice(ppDevice) = 0x30000840, esp += 4*2 */
        uint32_t a[2] = { f, pp }, esp = 0;
        uint32_t r = fsel_call(&cpu, f, 3, a, 2, &esp);
        int ok = (r == 0) && (MR32(pp) == 0x30000840u) && (esp == fsel_base + 4u + 8u);
        fails += !ok;
        fprintf(stderr, "[fontsel] GetDevice -> *pp=0x%08x esp+=%u  %s\n",
                MR32(pp), esp - fsel_base, ok ? "OK" : "FAIL"); }
    {   /* 4 GetDescA(desc): Height=20 Weight=700 FaceName */
        uint32_t a[2] = { f, desc }, esp = 0;
        uint32_t r = fsel_call(&cpu, f, 4, a, 2, &esp);
        int ok = (r == 0) && (MR32(desc) == 20u) && (MR32(desc+8) == 700u)
                 && !strcmp((char *)(g_mem + desc + 0x24u), "Century Gothic")
                 && (esp == fsel_base + 4u + 8u);
        fails += !ok;
        fprintf(stderr, "[fontsel] GetDescA -> h=%d wt=%u face=\"%s\"  %s\n",
                (int)MR32(desc), MR32(desc+8), (char *)(g_mem + desc + 0x24u), ok ? "OK" : "FAIL"); }
    {   /* 6 GetTextMetricsA: tmHeight=20 tmAscent=16 tmAveCharWidth=10 */
        uint32_t a[2] = { f, tm }, esp = 0;
        uint32_t r = fsel_call(&cpu, f, 6, a, 2, &esp);
        int ok = (r == 1) && (MR32(tm) == 20u) && (MR32(tm+4) == 16u) && (MR32(tm+20) == 10u)
                 && (esp == fsel_base + 4u + 8u);
        fails += !ok;
        fprintf(stderr, "[fontsel] GetTextMetricsA -> tmHeight=%d ascent=%d ave=%d  %s\n",
                (int)MR32(tm), (int)MR32(tm+4), (int)MR32(tm+20), ok ? "OK" : "FAIL"); }
    {   /* 9 GetGlyphData(glyph, ppTexture, pBlackBox, pCellInc) */
        uint32_t a[5] = { f, 'A', pp, bb, inc }, esp = 0;
        uint32_t r = fsel_call(&cpu, f, 9, a, 5, &esp);
        int ok = (r == 0) && MR32(pp) != 0 && (MR32(bb+8) == 20u) && (MR32(inc) == 10u)
                 && (esp == fsel_base + 4u + 20u);
        fails += !ok;
        fprintf(stderr, "[fontsel] GetGlyphData -> tex=0x%08x box=%dx%d cell=%d esp+=%u  %s\n",
                MR32(pp), (int)MR32(bb+8), (int)MR32(bb+12), (int)MR32(inc),
                esp - fsel_base, ok ? "OK" : "FAIL"); }
    {   /* 14 DrawTextA(sprite, str, count=-1, rect, DT_CALCRECT, color) */
        MR32(rect) = 10; MR32(rect+4) = 5; MR32(rect+8) = 0; MR32(rect+12) = 0;
        uint32_t a[7] = { f, 0, str, (uint32_t)-1, rect, 0x400u, 0xFFFFFFFFu }, esp = 0;
        uint32_t r = fsel_call(&cpu, f, 14, a, 7, &esp);
        int ok = (r == 40u) && (MR32(rect+8) == 10u + 3u*10u) && (MR32(rect+12) == 5u + 2u*20u)
                 && (esp == fsel_base + 4u + 28u);
        fails += !ok;
        fprintf(stderr, "[fontsel] DrawTextA(\"AB\\nCDE\", -1, DT_CALCRECT) -> ret=%u rect=(%d,%d,%d,%d)"
                        " esp+=%u  %s\n", r, (int)MR32(rect), (int)MR32(rect+4), (int)MR32(rect+8),
                (int)MR32(rect+12), esp - fsel_base, ok ? "OK" : "FAIL"); }
    {   /* 16/17/8: the remaining no-op slots still pop exactly their `this` */
        uint32_t a[1] = { f }, esp = 0;
        uint32_t r = fsel_call(&cpu, f, 17, a, 1, &esp);
        int ok = (r == 0) && (esp == fsel_base + 4u + 4u);
        fails += !ok;
        fprintf(stderr, "[fontsel] OnResetDevice -> ret=%u esp+=%u  %s\n", r, esp - fsel_base,
                ok ? "OK" : "FAIL"); }
    fprintf(stderr, "[fontsel] %s (%d failures)\n", fails ? "FAIL" : "PASS", fails);
    return fails;
}
