/* BFH runtime stubs for the NFSU2-specific heap/watchdog the recompiled BFH
 * does not use: BFH's heap is its own MSVCR90 CRT heap (recompiled), so these
 * are no-ops / a simple bump allocator on the guest memory. */
#include "cpu.h"
#include <stdio.h>
#include <string.h>
#include <execinfo.h>

void mem_commit(uint32_t addr, uint32_t size);

void heap_init(void) { }
int  heap_api_kind(const char *name) { (void)name; return 0; }
void watchdog_start(void) { }

/* The arena CANNOT live at 0x0F000000 any more: that is where this runtime
 * keeps its CRT scratch (win32.c binds _acmdln at 0x0F020020, _fmode/__argv at
 * 0x0F0300xx; fileio.c uses 0x0F06..0x0F0B).  The bump pointer crossed
 * 0x0F020000 within the first seconds of the boot and gheap_alloc's memset
 * zeroed `_acmdln`, so __tmainCRTStartup's `mov eax,[_acmdln]; mov esi,[eax]`
 * handed WinMain lpCmdLine = NULL, the game's launch check
 * (strstr(lpCmdLine, "+sessionId")) wrote its "not started properly" box and
 * called exit() in an endless loop — the boot never reached the file layer.
 * 0x10000000-0x2F000000 is the range heap.c gives the guest heap (and the one
 * overrides.c's out-of-bounds guard already scans), so use it and stop there
 * instead of running into the string arena at 0x6E000000. */
#define BFH_HEAP_BASE 0x10000000u
#define BFH_HEAP_END  0x2F000000u
/* (card t_060d786d) 0x40000000 era o comeco desta segunda arena e TAMBEM
 * estava dentro da faixa do gbuf do back end (com.c: buffers de Lock/textura
 * subiam de 0x38000000 ate 0x60000000).  Os dois ponteiros bump cresciam um
 * sobre o outro: medido com watchpoint de hardware, o D3DX escrevia os PNGs
 * decodificados por cima dos nos da lista do RendDX9 em 0x460xxxxx e o
 * teardown congelava.  Agora o mapa e' disjunto e o gbuf termina exatamente
 * aqui: COM 0x30000000..0x34000000, GBUF 0x34000000..0x50000000,
 * heap2 0x50000000..0x6D000000 (o _Static_assert de com.c trava GBUF_MAX). */
#define BFH_HEAP2_BASE 0x50000000u
#define BFH_HEAP2_END  0x6D000000u
static int g_bump2_used = 0;
static uint32_t g_bump = BFH_HEAP_BASE;
uint32_t gheap_alloc(int heap, uint32_t n, int zero){
    (void)heap;
    /* A request this big is never legitimate: name the caller instead of only
     * reporting that the arena ran out.  (1650552696 == "unab" read as a
     * length is how bad_alloc reached _CxxThrowException.) */
    if (n > 0x01000000u){
        static int shown_big = 0;
        if (shown_big++ < 4){
            extern CPU *bfh_cpu_ptr(void);
            void guest_backtrace(CPU*, int);
            CPU *cc = bfh_cpu_ptr();
            fprintf(stderr, "[heap] BIG alloc %u (0x%08x) requested (ebp chain):\n", n, n);
            { uint32_t fp = cc->ebp;
              for (int i = 0; i < 12 && fp > 0x05000000u && fp < 0x06000000u; i++){
                  uint32_t ret = *(uint32_t *)(g_mem + fp + 4), prev = *(uint32_t *)(g_mem + fp);
                  fprintf(stderr, "      [%2d] ebp=%08x ret=0x%08x\n", i, fp, ret);
                  if (prev <= fp) break;
                  fp = prev; } }
            guest_backtrace(cc, 10);
            { uint32_t sv = MR32(0x11d99d0u);
              fprintf(stderr, "[heap] svc global [0x11d99d0]=%08x", sv);
              if (sv && sv >= 0x10000000u){
                  uint32_t vt = MR32(sv);
                  fprintf(stderr, " vtbl=%08x  +0x24=%08x +0x30=%08x +0x34=%08x +0x40=%08x",
                          vt, MR32(vt+0x24u), MR32(vt+0x30u), MR32(vt+0x34u), MR32(vt+0x40u)); }
              fprintf(stderr, "\n");
              /* the vector whose _Buy overflowed: sub_004b2455 keeps it in esi */
              { uint32_t v = cc->esi, e = cc->edi;
                fprintf(stderr, "[heap] vec(esi)=%08x [%08x]=%08x [%08x]=%08x [%08x]=%08x (edi=%08x)\n",
                        v, v+4, MR32(v+4u), v+8, MR32(v+8u), v+12, MR32(v+12u), e); } }
            { void *bt[40]; int nb = backtrace(bt, 40);
              fprintf(stderr, "[heap] HOST backtrace (real C call chain, no guessing):\n");
              backtrace_symbols_fd(bt, nb, 2); }
        }
    }
    uint32_t sz = (n + 15u) & ~15u;
    uint32_t a = g_bump;
    /* (card t_8d23372f) O carregamento de um nivel BFH passa de 495 MB e o
     * bump arena 0x10000000..0x2F000000 estoura ("arena exhausted"), o que
     * aborta o cliente no meio da cauda.  0x30000000 e' COM_BASE e
     * 0x38000000 GBUF_BASE (com.c), 0x6E000000 e' a arena de strings e
     * 0x70000000+ os modulos -- 0x40000000..0x6D000000 esta livre nesta
     * configuracao.  Quando o primeiro bloco acaba, continuamos la' (uma vez,
     * com log) em vez de devolver NULL. */
    if ((uint64_t)a + sz > BFH_HEAP_END){
        if (!g_bump2_used){
            g_bump2_used = 1;
            g_bump = BFH_HEAP2_BASE;
            a = g_bump;
            fprintf(stderr, "[heap] arena 0x10000000..0x2F000000 esgotada em 0x%08x;"
                            " continuando em 0x%08x..0x%08x\n", a, BFH_HEAP2_BASE, BFH_HEAP2_END);
            if ((uint64_t)a + sz > BFH_HEAP2_END) return 0;
        } else if ((uint64_t)a + sz > BFH_HEAP2_END){
            static int shown = 0;
            if (shown++ < 4)
                fprintf(stderr, "[heap] arena 2 exhausted at 0x%08x (+%u): returning NULL\n", a, n);
            return 0;
        }
    }
    mem_commit(a, sz);
    if (zero) memset(g_mem + a, 0, sz);
    g_bump += sz;
    return a;
}

/* The module registry is real now (module.c, F2: renddx9.dll), so the
 * name/handle stubs that BFH needed while it had no lifted modules are gone. */

/* (card t_b06ae0e3) Limites das DUAS arenas deste bump allocator.  O FAULTBATCH
 * do main.c precisa delas: a faixa da rajada (0x5bd..0x5ef) esta' na arena 2
 * (0x50000000..0x6D000000) e NAO no VA manager do heap.c, entao o recorte por
 * heap_va_bounds caia para "1 pagina" e o commit em bloco nunca acontecia ali.
 * Retorna 1/2 = arena que contem `a` (0 = nenhuma). Leitura pura. */
int heap_arena_bounds(uint32_t a, uint32_t *lo, uint32_t *hi){
    if (a >= BFH_HEAP_BASE && a < BFH_HEAP_END){
        if (lo) *lo = BFH_HEAP_BASE;
        if (hi) *hi = BFH_HEAP_END;
        return 1;
    }
    if (a >= BFH_HEAP2_BASE && a < BFH_HEAP2_END){
        if (lo) *lo = BFH_HEAP2_BASE;
        if (hi) *hi = BFH_HEAP2_END;
        return 2;
    }
    return 0;
}

/* --- winsock: the real layer is bfh_winsock.c (card t_1842e036) ---
 * The stub that used to live here returned 0 for every ws2_32/netapi32 name,
 * which is what left WSAStartup/WSAWaitForMultipleEvents "UNIMPLEMENTED" and
 * made the front end's net threads spin. */

/* --- heap.c API used by com.c ---
 * BFH has no heap.c (its allocator is the recompiled MSVCR90 heap).  Bump
 * mode: com.c keeps its own COM / Lock-buffer arenas (COM_BASE 0x30000000,
 * GBUF_BASE 0x38000000) and asks nothing of a guest heap. */
int g_gh_com, g_gh_gbuf;
int  gheap_bump(void) { return 1; }
uint32_t gheap_alloc_c(CPU *c, int heap, uint32_t n, int zero) { (void)c; (void)heap; return gheap_alloc(0, n, zero); }
void     gheap_free_c(CPU *c, int heap, uint32_t p) { (void)c; (void)heap; (void)p; }
uint32_t gheap_usize(uint32_t p) { (void)p; return 0; }
int      gheap_check_block(CPU *c, uint32_t p, const char *what) { (void)c; (void)p; (void)what; return 1; }
uint32_t gheap_scratch(int lock, uint32_t n) { (void)lock; return gheap_alloc(0, n, 1); }


/* VECDBG=1: every std::vector<312-byte element>::_Insert_n entry, printed with
 * the vector's own triple (first/last/cap) and the call site.  Called from a
 * shard object compiled only for this diagnostic (/tmp/obj40/shard_0040.o), so
 * the shipping build has no reference to it. */
void bfh_dbg_vec(CPU *c){
    static int on = -1, shown = 0;
    if (on < 0) on = getenv("VECDBG") ? 1 : 0;
    if (!on) return;
    uint32_t t = c->ecx;
    uint32_t a = t ? MR32(t + 4u) : 0, b = t ? MR32(t + 8u) : 0, e = t ? MR32(t + 12u) : 0;
    uint32_t d = b - a;
    if (t && d <= 0x100000u && shown >= 8) return;
    if (shown++ < 80){
        void guest_backtrace(CPU*, int);
        fprintf(stderr, "[vec] this=%08x first=%08x last=%08x cap=%08x diff=%08x ret=%08x a0=%08x a1=%08x a2=%08x\n",
                t, a, b, e, d, MR32(c->esp), MR32(c->esp+4), MR32(c->esp+8), MR32(c->esp+12));
        guest_backtrace(c, 10); }
}

/* PUSHBDBG=1: the exact state at the ModInfo scan's push_back call site
 * (sub_004af573+0x106), printed from the instrumented shard object. */
void bfh_dbg_pb(CPU *c){
    static int on = -1, n = 0;
    if (on < 0) on = getenv("PUSHBDBG") ? 1 : 0;
    if (!on || n++ >= 40) return;
    { uint32_t e = c->edi;
      fprintf(stderr, "[pb] #%d edi=%08x ecx=%08x edi+8=%08x edi+0xc=%08x edi+0x10=%08x value=%08x\n",
              n, e, c->ecx, MR32(e + 8u), MR32(e + 12u), MR32(e + 16u), MR32(c->esp)); }
}

void bfh_dbg_tag(CPU *c, const char *tag){
    static int on = -1, n = 0;
    if (on < 0) on = getenv("PUSHBDBG") ? 1 : 0;
    if (!on || n++ >= 60) return;
    fprintf(stderr, "[tag] %-14s edi=%08x esi=%08x ebx=%08x ebp=%08x esp=%08x\n",
            tag, c->edi, c->esi, c->ebx, c->ebp, c->esp);
}

/* ---- enhance.h stubs ----------------------------------------------------
 * com.c's render-target path calls enh_rt_size() on every
 * D3DUSAGE_RENDERTARGET texture, and the upstream enhance.c is NOT part of
 * this tree.  With -Wl,--unresolved-symbols=ignore-all the call linked to a
 * hole in .plt.sec (0x405ee0, zero bytes): executing it did `add %al,(%rax)`
 * with rax = the *guest* return address and the boot died with
 * SIGSEGV addr=0x700374ba right after the first 1920x1080 target
 * (TextureManager::loadTexture -> CreateTexture, com_call+40284).  The
 * interface is what it says: no enlargement, no MSAA, no anisotropy, so the
 * frame stays the original's. */
#include "enhance.h"
int enh_rt_size(uint32_t ret, uint32_t bb_w, uint32_t bb_h, uint32_t *w, uint32_t *h){
    (void)ret; (void)bb_w; (void)bb_h; (void)w; (void)h;
    return ENH_NONE;
}
float enh_blur(void){ return 0.0f; }
int   enh_msaa_samples(int *autop){ if (autop) *autop = 0; return 1; }
int   enh_aniso(void){ return 0; }
void  enh_report(void){}
const char *enh_build_name(void){ return "original"; }

/* ---- subsystems the f3d link does NOT contain ---------------------------
 * build_f3d.sh links a subset of the runtime (the renderer harness), but
 * com.c / win32_ext.c / fileio.c / debug.c still call the audio, DirectInput,
 * keyboard, lifecycle, resource, language and profile layers.  With
 * -Wl,--unresolved-symbols=ignore-all those calls landed in EMPTY .plt.sec
 * slots (zero bytes): executing one did `add %al,(%rax)` with a guest pointer
 * in rax -- measured right after the DInput keyboard was created
 * (com_call -> dikbd_created, SIGSEGV addr=0x30004ac0).  Every one of these is
 * a no-op here: no sound, no input events, no parking, no localised text, no
 * profile bookkeeping.  They exist so the boot can reach the renderer instead
 * of jumping into a hole.  (features.c/lifecycle.c/keyboard.c/audio.m/
 * dinput_*.c/language.c/savegame.c are NFSU2's; linking them into BFH would
 * run the wrong game's code.) */
typedef struct CPU CPU;
void audio_init(void){}
void audio_report(void){}
int  audio_register(uint32_t data, uint32_t bytes, uint32_t rate, uint32_t chans, uint32_t bits){
    (void)data; (void)bytes; (void)rate; (void)chans; (void)bits; return 0; }
void audio_play(int id, int loop){ (void)id; (void)loop; }
void audio_stop(int id){ (void)id; }
void audio_unregister(int id){ (void)id; }
int  audio_duplicate(int id){ (void)id; return 0; }
uint32_t audio_cursor(int id){ (void)id; return 0; }
void audio_cursors(int id, uint32_t *rp, uint32_t *rw){ (void)id; if (rp) *rp = 0; if (rw) *rw = 0; }
void audio_set_volume(int id, long millibel){ (void)id; (void)millibel; }
void audio_set_freq(int id, uint32_t f){ (void)id; (void)f; }
void audio_set_muted(int on){ (void)on; }
double audio_time(void){ return 0.0; }
void audio_note_write(int id, uint32_t n){ (void)id; (void)n; }
void audio_note_write_stat(int id, uint32_t n, int st){ (void)id; (void)n; (void)st; }

int  dipad_guid(uint32_t guid){ (void)guid; return 0; }
void dipad_created(uint32_t dev, uint32_t guid){ (void)dev; (void)guid; }
int  dipad_enum(CPU *c, uint32_t devtype, uint32_t cb, uint32_t ref, uint32_t flags){
    (void)c; (void)devtype; (void)cb; (void)ref; (void)flags; return 0; }
uint32_t dipad_call(CPU *c, uint32_t self, const char *nm, int nargs, const uint32_t *args){
    (void)c; (void)self; (void)nm; (void)nargs; (void)args; return 0; }
uint32_t dipad_effect_call(CPU *c, uint32_t self, const char *nm, int nargs, const uint32_t *args){
    (void)c; (void)self; (void)nm; (void)nargs; (void)args; return 0; }
void dipad_effect_free(uint32_t obj){ (void)obj; }
uint32_t dipad_input_ctx(void){ return 0; }
/* card F4 (t_6d5775f1): the DirectInput KEYBOARD is no longer a stub --
 * runtime/keyboard.c + runtime/dinput_kbd.c are linked into this build (see
 * bfh_input.c for why and for the frame-scheduled key injector).  The game
 * pad and its force-feedback effects stay inert: BFH drives with the keyboard
 * in this build and nothing enumerates a controller. */

void lifecycle_pump(void){}
int  lifecycle_may_park(void){ return 0; }
int  lifecycle_game_parked(void){ return 0; }
void lifecycle_request_quit(const char *why){ (void)why; }
void lifecycle_simulate_blur(long ms){ (void)ms; }

uint32_t res_find(uint32_t h, uint32_t name, int wide){ (void)h; (void)name; (void)wide; return 0; }
uint32_t res_data(uint32_t r){ (void)r; return 0; }
uint32_t res_size(uint32_t r){ (void)r; return 0; }
const char *language_registry(void){ return "en"; }
uint32_t language_text(uint32_t hash){ (void)hash; return 0; }

void garage_profile_written(const char *path){ (void)path; }
void garage_profile_deleted(const char *path){ (void)path; }
void savegame_profile_written(void){}

int features_hook(CPU *c, uint32_t ip){ (void)c; (void)ip; return 0; }

/* module.c's view of the (absent) lifted server.dll: an EMPTY table, never a
 * NULL pointer, so its ModInfo initialisation stays valid. */
typedef void (*bfh_srv_fn)(CPU*);
const uint32_t g_srv_fn_addr[1] = { 0u };
const bfh_srv_fn g_srv_fn_ptr[1] = { 0 };
const uint32_t g_srv_fn_count = 0;
