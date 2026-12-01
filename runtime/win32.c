/* Stage 3 seed: the Win32 API subset needed to boot + tracing for the rest. */
#include <stdatomic.h>
#include "enhance.h"
#include "cpu.h"
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <time.h>
#include <setjmp.h>
#include <stdarg.h>
#include <unistd.h>
#include <execinfo.h>

#include "setting.h"      /* ENVC: getenv once per call site (per-draw paths) */
#include "msvcp_args.h"   /* generated: argument slots from each export's epilogue */
/* CryptGenRandom's entropy (below).  The gate build links -lcrypto already
 * (build_f3d.sh) — the fallback is /dev/urandom, so a build without the
 * OpenSSL headers still has a real entropy source instead of a silent stub. */
#if defined(__has_include)
#  if __has_include(<openssl/rand.h>)
#    include <openssl/rand.h>
#    define BFH_HAVE_OPENSSL 1
#  endif
#endif
/* Card t_9959ae01: the front end's Magma ("nucleus") calls go out through
 * WINHTTP.dll, which Windows implements with its own TLS.  Here the HLE is the
 * client, so a real TLS client is needed: OpenSSL (the gate build links -lssl
 * -lcrypto).  Without the headers the https path fails honestly and says so. */
#if defined(__has_include)
#  if __has_include(<openssl/ssl.h>)
#    include <openssl/ssl.h>
#    include <openssl/err.h>
#    define BFH_HAVE_SSL 1
#  endif
#endif
/* The WinHTTP handlers below are a real HTTP/1.1 client on top of the host's
 * sockets (the same ones bfh_winsock.c exposes to the guest). */
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>

jmp_buf g_exit_jmp;
int g_exit_code = 0;
int g_exit_armed = 0;

typedef struct { uint32_t iat; const char*dll; const char*name; int nargs; } ImpEnt;
extern const ImpEnt g_imp[]; extern const uint32_t g_imp_count;
/* One import index space for SPEED2.EXE and the lifted DLLs (module.c):
 * the exe's g_imp first, then server.dll's g_srv_imp.  IAT slot values are
 * IMP_MAGIC + index into this table. */
extern const ImpEnt g_srv_imp[]; extern const uint32_t g_srv_imp_count;
extern const ImpEnt g_rdx_imp[]; extern const uint32_t g_rdx_imp_count;
/* SwiffPlayer.dll (module 3): its 209 imports MUST be in this table.  They were
 * missing -> g_nimps stopped at the exe+server+renderer count, so every
 * `call [iat]` from inside SwiffPlayer.dll hit `if (idx >= g_nimps) return 0`
 * and became a silent NO-OP: initDll's
 *   std::string s("SettingsRepostitory");  iface->Create(s);
 * never constructed `s` (the stack slot kept its garbage, _Mysize=0xdeadbeef),
 * the class registry's Find compared garbage and found nothing, the created
 * interface stayed NULL and the front end died in the /GS epilogue at 0x410a72. */
extern const ImpEnt g_swf_imp[]; extern const uint32_t g_swf_imp_count;
/* dice_py.dll (embedded CPython 2.3.4): a lifted module, so its 203 imports
 * (MSVCR71/KERNEL32/zlib122/WSOCK32) sit at the END of the combined table. */
extern const ImpEnt g_dp_imp[]; extern const uint32_t g_dp_imp_count;
static ImpEnt *g_imps; static uint32_t g_nimps;
#include "module.h"
int modheap_owns(uint32_t h); uint32_t modheap_create(void); int modheap_destroy(uint32_t h);
uint32_t modheap_alloc(uint32_t h, uint32_t n, uint32_t flags); int modheap_free(uint32_t h, uint32_t u);
uint32_t modheap_realloc(uint32_t h, uint32_t u, uint32_t n, uint32_t flags); uint32_t modheap_size(uint32_t h, uint32_t u);
void modheap_report(void);
void mem_commit(uint32_t,uint32_t);
int win32_call(CPU*, uint32_t);            /* defined below; the CRT self-tests call it */
void guest_backtrace(CPU*,int);
int win32_ext_call(CPU*, const char*, uint32_t*);
void win32_note_caller_dll(const char*);   /* win32_ext.c: ctype table is per-CRT */
int f5_group_off(const char *grp);        /* win32_ext.c: NOF5=A,B,C,D bisect knob */
void guest_fair_yield(void);
int fileio_call(CPU*, const char*, uint32_t*);
void fileio_report(void);
int winsock_call(CPU*, const char*, const char*, uint32_t*);   /* ws2_32, netapi32 (winsock.c) */
void winsock_report(void);
uint64_t win32_ext_threads(void);
uint64_t win32_ext_threads_exited(void);
uint32_t com_direct3dcreate9(void);
uint32_t com_d3dxbuf_new(const void *src, uint32_t len);
uint32_t com_d3dxline_new(uint32_t dev);
uint32_t com_d3dxfont_new(uint32_t dev, int32_t height, uint32_t width, uint32_t weight,
                          uint32_t mips, uint32_t italic, uint32_t charset, uint32_t outprec,
                          uint32_t quality, uint32_t pitchfam, const char *face);
uint32_t com_d3dxeffect_new(uint32_t dev, uint32_t src, uint32_t len, uint32_t pool);
uint32_t com_d3dxeffcomp_new(uint32_t src, uint32_t len);
uint32_t com_d3dxeffpool_new(void);
uint32_t com_d3dxtex_from_mem(uint32_t dev, uint32_t w, uint32_t h, uint32_t levels,
                              uint32_t fmt, const void *pix, uint32_t pixlen, uint32_t iff);
uint32_t com_d3dxtex_set_png(uint32_t t, uint32_t src, uint32_t len);
int com_d3dx_upload_surface(uint32_t dsurf, uint32_t srcmem, uint32_t srcfmt,
                            uint32_t srcpitch, uint32_t drect, uint32_t srect);
int com_d3dx_copy_surface(uint32_t dsurf, uint32_t ssurf);
uint32_t com_directinput8create(uint32_t);
uint32_t com_directsoundcreate(uint32_t);
void com_init(void);
int g_bt_on = 0;

#define IMP_MAGIC 0xF0000000u

/* Guest heap, VirtualAlloc and friends: runtime/heap.c. */
void     heap_init(void);
void     heap_report(void);
int      heap_api_kind(const char *name);
uint32_t heap_api(CPU *c, int kind);
uint32_t gheap_alloc(int heap, uint32_t n, int zero);
uint32_t gheap_usize(uint32_t p);
void     heap_totals(uint64_t *live, uint64_t *peak, uint64_t *va, uint64_t *held);
/* ---- HYBRID virtual clock ---------------------------------------------
 * Tried:
 *   (a) fixed increment per call -> irregular time, animations broken
 *   (b) real monotonic clock     -> the emulator is slow, so the game sees a
 *       huge "elapsed time" every frame and enters its catch-up loop (20->1 fps)
 *   (c) only 16.67 ms per frame -> frame pacing right BUT code that waits on
 *       time without presenting a frame (video player) goes into an ENDLESS
 *       LOOP: measured, timeGetTime was called 231 million times.
 *   (d) CHOSEN: 16.67 ms per frame + creep forward slowly when the clock is
 *       polled many times and no frame arrives.  That keeps the pacing right
 *       and guarantees progress for loops that wait on time.          */
static _Atomic uint64_t g_vclock_base  = 0;   /* virtual time at frame start */
static _Atomic uint64_t g_vclock_creep = 0;   /* busy-wait compensation     */
static _Atomic uint64_t g_real_base    = 0;   /* real time of that frame    */
static _Atomic uint32_t g_vclock_polls = 0;
static _Atomic int      g_vclock_fast  = 0;   /* NFSU2_FAST: track the highest reading */
static _Atomic uint64_t g_vclock_hw    = 0;   /* ... of this frame (vclock_tick)       */
/* card t_f3f2907e: ja' houve algum vclock_tick()?  Enquanto for 0 o relogio
 * anda em TEMPO REAL a partir da primeira leitura (ver host_us); depois vale
 * o passo por frame.  Era 0 durante a rodada inteira do front end: o tick so'
 * existia no handler de Present do DEVICE e o BFH apresenta pelo swap chain,
 * entao base=0/real_base=0 e todo o tempo do guest era "50 ms + 1 us por
 * leitura de QPC". */
static _Atomic int      g_vclock_ticked = 0;

#ifdef __wasm__
#include "web/host_abi.h"
#endif
static uint64_t real_us(void){
#ifdef __wasm__
    /* The guest's most frequent host call (QueryPerformanceCounter, timeGetTime:
     * ~1,000 a race frame).  The page's monotonic clock without WASI's
     * clock_time_get, whose i64 argument costs a BigInt on every call into JS. */
    return (uint64_t)(nfsu2_now_ms() * 1000.0);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ull + (uint64_t)ts.tv_nsec / 1000ull;
#endif
}

/* Virtual clock.
 * BETWEEN frames it advances exactly 16.667 ms: animation speed stays
 * independent of the emulator's speed.  WITHIN a frame it runs smoothly,
 * proportional to real time -- because the game measures the frame time by
 * sampling the clock TWICE within a frame and taking the difference
 * (0x005812d5).  The old clock, which jumped in one step, made it conclude
 * "the frame took zero", so the front-end tick [0x8651a8] never advanced
 * and every animation/timed transition froze. */
/* Measure the ratio of virtual time to real time: clock changes must not
 * speed the game up (it once ran at 2.01x). */
static _Atomic uint64_t g_vt_last = 0, g_rt_start = 0, g_vt_start = 0;
void vclock_report(void){
    uint64_t v0 = atomic_load(&g_vt_start), r0 = atomic_load(&g_rt_start);
    uint64_t v1 = atomic_load(&g_vt_last),  r1 = real_us();
    if (!r0 || r1 <= r0) return;
    fprintf(stderr, "  virtual clock     : %.3f x real time (%.1f s virtual / %.1f s real)\n",
            (double)(v1 - v0) / (double)(r1 - r0),
            (double)(v1 - v0)/1e6, (double)(r1 - r0)/1e6);
}
void vclock_tick(void){
    uint64_t cr = atomic_exchange(&g_vclock_creep, 0ull);
    uint64_t now = real_us();
    /* Per-frame advance.
     *   VCLOCK=fixed : exactly 16.667 ms per frame (old behaviour).  When the
     *                  emulator drops below 60 fps the GAME RUNS IN SLOW
     *                  MOTION -- and since the music is also played from
     *                  the game's clock, its pitch drops.  That was exactly
     *                  the user's "music slows down when fps drops"
     *                  (measured: at 50 fps virtual/real = 0.885, i.e. ~2
     *                  semitones flat).
     *   VCLOCK=real  : REAL elapsed time (default).  Game and music both
     *                  run in real time.  The per-frame step is capped at
     *                  50 ms so the game does not enter its catch-up loop.
     *   NFSU2_FAST   : (framerate.c, tests) the game time of the frame (one
     *                  slot; 33.3 ms in a 30 fps cutscene), whatever the wall
     *                  clock did, but never less than the frame's own
     *                  readings ran ahead (g_vclock_hw): no step back. */
    { static _Atomic int mode = -1;
      int m = atomic_load(&mode);
      if (m < 0){ const char *e = ENVC("VCLOCK"); int hfr_fast(void);
                  m = hfr_fast() ? 2 : (e && *e == 'f') ? 0 : 1; atomic_store(&mode, m);
                  if (m == 2) atomic_store(&g_vclock_fast, 1); }
      uint64_t rb = atomic_load(&g_real_base);
      uint64_t step = 16667ull;
      if (m == 2){
          uint64_t hfr_fast_frame_us(void); step = hfr_fast_frame_us();
          uint64_t hw = atomic_exchange(&g_vclock_hw, 0ull), b = atomic_load(&g_vclock_base);
          if (hw > b + cr && hw - b - cr >= step) step = hw - b - cr + 1ull;
      } else if (m && rb && now > rb){
          step = now - rb;
          /* above 250 fps: clamp.  The floor is 4 ms up to 120 fps content and
           * lower for 240 / uncapped (framerate.c), where frames routinely
           * come in under 4 ms. */
          { uint64_t hfr_vclock_floor_us(void); uint64_t fl = hfr_vclock_floor_us();
            if (step < fl) step = fl; }
          /* card t_f3f2907e: no PRIMEIRO tick o tempo decorrido pode ser de
           * segundos -- host_us() andou em TEMPO REAL desde a primeira leitura
           * (nenhum tick ainda) e o guest ja' viu esse valor.  Cortar em 50 ms
           * aqui faria o relogio VOLTAR (e o dt de um frame poderia sair
           * negativo).  Sem tick anterior o passo e' o tempo real inteiro; do
           * segundo tick em diante vale o teto de sempre. */
          if (step > 50000ull && atomic_load(&g_vclock_ticked)) step = 50000ull;
      }
      atomic_fetch_add(&g_vclock_base, step + cr);
      /* card t_2d4474e4: VCLKDBG=1 -- de quanto em quanto o relogio VIRTUAL
       * (QPC/GetTickCount) anda por tick, e quantas vezes por segundo ele e'
       * chamado.  Explica por que o dt do front end e' ~1e-5 s. */
      { static int dbg = -1; static long n;
        if (dbg < 0){ const char *e = ENVC("VCLKDBG"); dbg = (e && *e && *e != '0') ? 1 : 0; }
        if (dbg && (n++ % 200) == 0)
            fprintf(stderr, "[vclktick] #%ld mode=%d step=%llu cr=%llu base=%llu real=%llu rb=%llu\n",
                    n, m, (unsigned long long)step, (unsigned long long)cr,
                    (unsigned long long)atomic_load(&g_vclock_base),
                    (unsigned long long)now, (unsigned long long)rb); } }
    atomic_store(&g_real_base, now);
    atomic_store(&g_vclock_polls, 0);
    atomic_store(&g_vclock_ticked, 1);
    { uint64_t v = atomic_load(&g_vclock_base);
      if (!atomic_load(&g_rt_start)){ atomic_store(&g_rt_start, real_us());
                                      atomic_store(&g_vt_start, v); }
      atomic_store(&g_vt_last, v); }
}

/* oracle.c (cmp): the clock stands still while one guest function runs
 * twice (under the emulator, then lifted), so both see the same QPC/ms. */
_Atomic uint64_t g_vclock_freeze = 0;
uint64_t host_us(void){
    { uint64_t fz = atomic_load(&g_vclock_freeze); if (__builtin_expect(fz != 0, 0)) return fz; }
    /* card t_2d4474e4 -- VCLKREAL=1: relogio REAL para o guest.
     *
     * MEDIDO: neste build vclock_tick() (o unico escritor de g_vclock_base e
     * g_real_base) NUNCA roda no front end (base=0 real_base=0 depois de 4000
     * frames), entao host_us() = 0 + min(now-0, maxd) + creep = 50 ms + creep,
     * e o creep so' anda 1 us por leitura de QPC: o app ve dt ~1e-5..6e-4 s por
     * frame de ~50-70 ms reais.  Este knob devolve tempo REAL monotonico (com
     * continuidade em relacao ao valor virtual corrente) para testar a
     * consequencia: com o relogio no ritmo real, o filme e os timers do AS
     * voltam?  Default OFF. */
    { static int rl = -1; static _Atomic uint64_t t0, v0;
      if (rl < 0){ const char *e = ENVC("VCLKREAL"); rl = (e && *e && *e != '0') ? 1 : 0; }
      if (rl){ uint64_t now = real_us(), b0 = atomic_load(&t0);
          if (!b0){ atomic_store(&v0, atomic_load(&g_vclock_base) + atomic_load(&g_vclock_creep) + 50000ull);
                    atomic_store(&t0, now); b0 = now; }
          return atomic_load(&v0) + (now - b0); } }
    uint64_t base = atomic_load(&g_vclock_base);
    uint64_t rb   = atomic_load(&g_real_base);
    uint64_t now  = real_us();
    /* card t_f3f2907e -- o relogio do guest tem de ANDAR mesmo sem tick.
     *
     * MEDIDO (t_2d4474e4/t_7b321ef6): vclock_tick() so' era chamado no handler
     * de Present do DEVICE (com.c:5308) e o BFH apresenta por
     * IDirect3DSwapChain9::Present -> base=0 e real_base=0 a rodada inteira.
     * Com real_base=0 o termo `now - rb` fica preso no teto de 50 ms e o unico
     * componente que anda e' o creep (1 us por leitura de QPC): o filme faz
     * 0,042 s em 27,6 s reais e o setInterval de 30 ms do login nunca vence.
     *
     * Conserto em duas partes (o tick no swap chain esta' em com.c):
     *  (1) ancora: a primeira leitura fixa real_base (CAS) em vez de deixar 0;
     *  (2) sem NENHUM tick ainda nao ha' frame para o qual limitar o passo:
     *      devolve tempo real desde a ancora, sem teto.  O primeiro tick dobra
     *      esse tempo inteiro em g_vclock_base (sem teto na primeira vez), logo
     *      a continuidade e' exata e o relogio nunca anda para trás.
     */
    if (__builtin_expect(rb == 0, 0)){
        uint64_t z = 0;
        atomic_compare_exchange_strong(&g_real_base, &z, now);
        rb = atomic_load(&g_real_base);
    }
    if (__builtin_expect(!atomic_load(&g_vclock_ticked), 0)){
        uint64_t d0 = (now > rb) ? (now - rb) : 0ull;
        return base + d0 + atomic_load(&g_vclock_creep);
    }
    uint64_t d    = (now > rb) ? (now - rb) : 0ull;
    /* Cap on the advance WITHIN a frame.  16 ms was FAR TOO TIGHT: code that
     * waits more than 16 ms of GAME time in one frame (the pre-race cut
     * scene) hit the cap and could only move on through the safety valve
     * below (after 200 ms) -> every frame was forced to take ~235 ms (4.6 fps,
     * measured).  Removing the cap entirely does not work either: the game
     * sees the real elapsed time and enters its catch-up loop.  A three-frame
     * budget is a good middle ground. */
    { static _Atomic uint64_t maxd = 0;
      uint64_t m = atomic_load(&maxd);
      if (!m){ const char *e = ENVC("VCLOCK_MAXD");
               m = (e && *e) ? (uint64_t)strtoull(e,0,0) : 50000ull;
               if (m < 16000ull) m = 16000ull;
               atomic_store(&maxd, m); }
      if (d > m) d = m; }

    /* Safety valve for loops that spin on the clock without producing a frame.
     *
     * NOTE: the criterion used to be the POLL COUNT (>2000 polls per frame ->
     * 400 us every 64 polls, 2 ms above 20000...).  More than 20 thousand
     * clock polls in a busy race frame is NORMAL; this added ~100 ms of fake
     * time per frame.  Measured: 2.04 s virtual in 1.01 s real (ratio 2.01)
     * -- cut scenes and the race ran twice as fast.  Now the criterion is
     * REAL TIME: it only kicks in when the frame has taken longer than
     * 200 ms (i.e. really stalled) and adds at most 100 ms per frame. */
    uint32_t n = atomic_fetch_add(&g_vclock_polls, 1);
    uint64_t stalled = (now > rb) ? (now - rb) : 0ull;      /* unclamped */
    /* Safety valve: threshold 200 ms -> 60 ms, step 2 ms -> 4 ms.  Since the
     * cap went up, this path now only runs on REAL stalls. */
    if (stalled > 60000ull){
        if (atomic_load(&g_vclock_creep) < 200000ull){
            if ((n & 15u) == 15u) atomic_fetch_add(&g_vclock_creep, 4000ull);
        } else
            /* Past the 200 ms the clock must still move, or a busy-wait in
             * the same long frame never sees its deadline: 0x45A630 waits
             * 20 ticks for each sound object it destroys on the way into a
             * race, and the career hung there for good when that frame had
             * already run long (career-46/seg08).  1 us per read keeps the
             * frame's extra game time small. */
            atomic_fetch_add(&g_vclock_creep, 1ull);
    }
    uint64_t v = base + d + atomic_load(&g_vclock_creep);
    if (__builtin_expect(atomic_load_explicit(&g_vclock_fast, memory_order_relaxed), 0)){
        uint64_t h = atomic_load(&g_vclock_hw);
        while (v > h && !atomic_compare_exchange_weak(&g_vclock_hw, &h, v)) {}
    }
    return v;
}
/* the virtual clock for another thread that only watches it (audio_web.c's
 * mixer under NFSU2_FAST): no poll counted, no safety valve; the base and the
 * frame's own real time, uncapped.  A frame that runs for seconds (a replay's
 * start, 11-04: 15 s in sub_005e6c10) waits on the DirectSound cursor, so the
 * mixer must keep moving in real time as it does without NFSU2_FAST; with the
 * time capped at one step it stood still and the game froze.  The reading
 * raises the high-water mark, so the next frame's base is never behind it. */
uint64_t vclock_peek_us(void){
    uint64_t base = atomic_load(&g_vclock_base), rb = atomic_load(&g_real_base), now = real_us();
    uint64_t d = (now > rb) ? (now - rb) : 0ull;
    uint64_t v = base + d + atomic_load(&g_vclock_creep);
    if (atomic_load(&g_vclock_fast)){
        uint64_t h = atomic_load(&g_vclock_hw);
        while (v > h && !atomic_compare_exchange_weak(&g_vclock_hw, &h, v)) {}
    }
    return v;
}
/* card t_2d4474e4: leitura do estado do relogio virtual (so' diagnostico) */
void vclock_state(uint64_t *base, uint64_t *rb, uint64_t *creep){
    *base  = atomic_load(&g_vclock_base);
    *rb    = atomic_load(&g_real_base);
    *creep = atomic_load(&g_vclock_creep);
}
uint32_t host_ms(void){ return (uint32_t)(host_us() / 1000ull) + 1000u; }
uint64_t host_qpc(void){ return host_us(); }

uint32_t win32_block_size(uint32_t u){ return gheap_usize(u); }
/* guest address space the heap has reserved (the bump pointer with
 * NFSU2_HEAP=bump), and the bytes in live heap blocks (status line "heap=") */
uint32_t win32_heap_used(void){ uint64_t v = 0; heap_totals(0, 0, &v, 0); return (uint32_t)v; }
uint32_t win32_heap_live(void){ uint64_t l = 0; heap_totals(&l, 0, 0, 0); return (uint32_t)l; }

/* --- tracing --- */
typedef struct { uint32_t calls; uint32_t unimpl; } ImpStat;
static ImpStat *stat_;
static uint32_t *g_imp_last_ip;      /* IMPTOP: where each import was last called from */
static uint32_t trace_n = 0, trace_max = 0, trace_skip = 0;
static uint32_t trace_ipn = 0;                       /* W32IP-only counter */
static uint32_t trace_ip_lo = 0, trace_ip_hi = 0;   /* W32IP=lo:hi: only calls made from this range */
void win32_set_trace_max(uint32_t v){ trace_max = v; }
static uint32_t unimpl_first = 0xffffffffu;
static const char *unimpl_name = 0;
uint64_t g_win32_calls = 0, g_win32_unimpl = 0;
/* the last WinHttpReadData destination (card t_b402c487 diagnostics) */
uint32_t g_last_body_buf = 0, g_last_body_len = 0;

static uint32_t tls_slot[128]; static int tls_next = 0;
static uint32_t tls_free[128]; static int tls_nfree = 0;
int win32_tls_in_use(void){ return tls_next - tls_nfree; }
static uint32_t g_cmdline = 0;
uint32_t win32_g_cmdline(void){ return g_cmdline; }
static uint64_t tick0;

static uint32_t ARG(CPU*c,int i){ return MR32(c->esp + 4u*(uint32_t)i); }  /* after the return address has been POPped */

/* SITECNT=1: census of import call sites.  A spin *inside the guest* (a lifted
 * parser that never returns) is invisible to a wall-clock sample unless the
 * thread is stopped; the only thing it does that the runtime sees is call
 * imports.  Counting by (guest return address, import name) names the loop and
 * carries the last arguments, so the length/character that feeds it is on the
 * same line.  Dumps the top of the table every SITECNT_EVERY calls (default
 * 400000) and on SITECNT_STOP calls (the last dump before the timeout). */
#define SITECNT_SLOTS 65536u
typedef struct { uint32_t ip; uint64_t n; uint32_t a0, a1, self, last; const char *nm; } SiteRec;
static SiteRec g_sites[SITECNT_SLOTS];
static uint32_t g_sites_live; static uint64_t g_sites_total; static int g_sites_on = -1;
static uint32_t g_sites_every = 400000u, g_sites_stop;
static int site_cmp(const void *x, const void *y){
    const SiteRec *a = x, *b = y;
    return (a->n < b->n) - (a->n > b->n);
}
static void sitecnt_dump(const char *why){
    uint32_t i, k, n = 0; uint64_t sum = 0, mx = 0;
    for (i = 0; i < SITECNT_SLOTS; i++) if (g_sites[i].ip){ n++; sum += g_sites[i].n; if (g_sites[i].n > mx) mx = g_sites[i].n; }
    fprintf(stderr, "\n[site] %s: %llu calls, %u sites, max(n)=%llu, sum(n)=%llu; top 24:\n", why,
            (unsigned long long)g_sites_total, n, (unsigned long long)mx, (unsigned long long)sum);
    /* selection instead of qsort: 24 passes over the table, no comparator */
    { uint32_t chosen[24];
      for (k = 0; k < 24u; k++){
        uint32_t best = SITECNT_SLOTS; uint64_t bn = 0;
        for (i = 0; i < SITECNT_SLOTS; i++){
            uint32_t j, seen = 0;
            if (!g_sites[i].ip || !g_sites[i].n) continue;
            for (j = 0; j < k; j++) if (chosen[j] == i){ seen = 1; break; }
            if (seen) continue;
            if (g_sites[i].n > bn || best == SITECNT_SLOTS){ bn = g_sites[i].n; best = i; }
        }
        if (best == SITECNT_SLOTS) break;
        chosen[k] = best;
        fprintf(stderr, "[site]  %10llu  ret=0x%08x %-42.42s a0=%08x a1=%08x this=%08x last=%08x\n",
                (unsigned long long)g_sites[best].n, g_sites[best].ip, g_sites[best].nm ? g_sites[best].nm : "?",
                g_sites[best].a0, g_sites[best].a1, g_sites[best].self, g_sites[best].last);
      } }
    fflush(stderr);
}
static void sitecnt_note(CPU *c, const ImpEnt *e){
    if (g_sites_on < 0){
        g_sites_on = getenv("SITECNT") ? 1 : 0;
        { const char *v = getenv("SITECNT_EVERY"); if (v) g_sites_every = (uint32_t)strtoul(v, 0, 0); }
        { const char *v = getenv("SITECNT_STOP"); if (v) g_sites_stop = (uint32_t)strtoul(v, 0, 0); }
    }
    if (!g_sites_on) return;
    g_sites_total++;
    { uint32_t h = (c->eip * 2654435761u) >> 12; SiteRec *r = &g_sites[h & (SITECNT_SLOTS - 1u)];
      if (r->ip != c->eip){ memset(r, 0, sizeof *r); r->ip = c->eip; g_sites_live++; }
      r->n++; r->a0 = ARG(c, 0); r->a1 = ARG(c, 1);
      r->self = c->ecx; r->last = e->iat; r->nm = e->name; }
    if (g_sites_every && !(g_sites_total % g_sites_every)){
        sitecnt_dump("periodic");
        /* SITECNT_RESET=1: each dump covers only its own window, so the last
         * dump before a timeout is the loop that is spinning right then. */
        { static int rst = -1; if (rst < 0) rst = getenv("SITECNT_RESET") ? 1 : 0;
          if (rst){ memset(g_sites, 0, sizeof g_sites); g_sites_live = 0; } }
    }
    if (g_sites_stop && g_sites_total == g_sites_stop) sitecnt_dump("at SITECNT_STOP");
}

/* QPCWHO=1: who calls QueryPerformanceCounter (thread, return address, one
 * frame up).  At 120 fps ~21 thousand calls per frame were seen (~2
 * thousand at 60 fps PACE60): a time-based wait loop.  The call runs under
 * the GIL, the table is lock-free. */
typedef struct { uint32_t tid, ra, ra2; uint64_t n; } QpcWho;
static QpcWho g_qw[128];
static void qpc_report(void){
    fprintf(stderr, "\n=== QPCWHO: QueryPerformanceCounter callers ===\n");
    for (int k = 0; k < 128; k++){
        int b = -1;
        for (int i = 0; i < 128; i++) if (g_qw[i].n && (b < 0 || g_qw[i].n > g_qw[b].n)) b = i;
        if (b < 0 || k >= 24) break;
        fprintf(stderr, "  %12llu  thread %5u  return 0x%08x  parent 0x%08x\n",
                (unsigned long long)g_qw[b].n, g_qw[b].tid, g_qw[b].ra, g_qw[b].ra2);
        g_qw[b].n = 0;
    }
}
/* ---- The game's frame wait loop: sleep instead of spinning ----
 * sub_0057ead0 (0x57eb4e..0x57eb7e), when the frame time dt is below target:
 *     start = GetTicks(); target = (X - dt) * k;
 *     do { elapsed = Diff(start, GetTicks()); } while (elapsed < target);
 * GetTicks = sub_0043bdf0 = QPC >> [0x8284e4]; Diff = sub_0043be20 =
 * (now - start) * 2^S * [0x828028] seconds.  The loop only looks at the
 * clock; at 120 fps ~19 thousand QPCs per frame and ALL of the game
 * thread's idle time (8.2 ms of CPU per frame, 98%) burned here: every ms
 * saved in D3DX went here, the power draw did not change.
 * On a QPC from the loop (return 0x43bdfe, its caller 0x57eb69) the time
 * left is computed with the game's own formula and we sleep for (left -
 * margin); the final margin is still waited out spinning.  The exit
 * condition and the clock are the same, so the game's timing does not
 * change, only the CPU goes idle.  The sleep uses kevent NOTE_CRITICAL
 * (guest_sleep_ns): nanosleep woke 447 us late on average, kevent 41 us
 * (98% <= 200 us).
 * SPINSLEEP=<margin us> (default 200), SPINSLEEP=0 disables it.
 * Stack: after POP32 [esp+0xc] = 0x57eb69, E = esp+0x14 (0057ead0's local
 * base), target float [E+0xc] = [esp+0x20], start = EBX. */
static int g_spin_margin = -1;
static uint64_t g_spin_n, g_spin_us, g_spin_late[7];   /* late wake-up: <=25,50,100,200,400,800,>800 us */
static void spin_report(void){
    fprintf(stderr, "\n=== SPINSLEEP: the frame wait loop slept %llu times, %.2f s in total (margin %d us) ===\n",
            (unsigned long long)g_spin_n, g_spin_us / 1e6, g_spin_margin);
    fprintf(stderr, "  late wake-ups: <=25us %llu  <=50 %llu  <=100 %llu  <=200 %llu  <=400 %llu  <=800 %llu  >800 %llu\n",
            (unsigned long long)g_spin_late[0], (unsigned long long)g_spin_late[1], (unsigned long long)g_spin_late[2],
            (unsigned long long)g_spin_late[3], (unsigned long long)g_spin_late[4], (unsigned long long)g_spin_late[5],
            (unsigned long long)g_spin_late[6]);
    extern uint64_t g_sleep_late_ns, g_sleep_gil_ns, g_sleep_n;
    if (g_sleep_n) fprintf(stderr, "  average: nanosleep lateness %.0f us, lock wait on wake-up %.0f us\n",
                           g_sleep_late_ns / 1e3 / g_sleep_n, g_sleep_gil_ns / 1e3 / g_sleep_n);
}
uint64_t spin_slept_us(void){ return g_spin_us; }   /* perflog: frame limiter sleep */
static void qpc_spin_sleep(CPU *c){
    if (MR32(c->esp + 0xcu) != 0x57eb69u) return;
    if (g_spin_margin < 0){ const char *e = getenv("SPINSLEEP"); g_spin_margin = e ? atoi(e) : 200;
                            if (g_spin_margin && ENVC("QPCWHO")) atexit(spin_report); }
    if (!g_spin_margin) return;
    /* the game's units: F = [0x828028] per QPC tick (measured 0.001 = ms,
     * k = [0x784550] = 1000), X = [0x865558] = 1/120 s frame target */
    uint32_t S = MR32(0x8284e4u) & 31u;
    float F = MRF32(0x828028u), target = MRF32(c->esp + 0x20u);
    if (!(F > 0.0f) || !(target > 0.0f)) return;
    uint64_t now = host_qpc();
    int32_t d = (int32_t)((uint32_t)(now >> S) - c->ebx); if (d < 0) d = 0;
    double left = (double)target - (double)d * (double)(1u << S) * (double)F;
    double us = left / (double)F - (double)g_spin_margin;      /* QPC tick = us (QPF 1 MHz) */
    if (us < 50.0 || us > 100000.0) return;                  /* short: spin; >0.1 s: unexpected */
    void guest_sleep_ns(int64_t ns);
    guest_sleep_ns((int64_t)(us * 1000.0));
    g_spin_n++; g_spin_us += (uint64_t)us;
    { double late = (double)(host_qpc() - now) - us;         /* us slept beyond what was asked */
      int b = late <= 25 ? 0 : late <= 50 ? 1 : late <= 100 ? 2 : late <= 200 ? 3 : late <= 400 ? 4 : late <= 800 ? 5 : 6;
      g_spin_late[b]++; }
}
static void qpc_who(CPU *c){
    static int init = 0; static uint64_t tot = 0;
    if (!init){ init = 1; atexit(qpc_report); }
    if ((++tot & 0xFFFFFu) == 0){ long metal_frames(void);
        fprintf(stderr, "  [qpc] %llu M calls, frame %ld\n", (unsigned long long)(tot >> 20), metal_frames()); }
    uint32_t tid = (c->fs_base && mem_is_committed(c->fs_base+0x24u)) ? MR32(c->fs_base+0x24u) : 0u;
    uint32_t ra = c->eip;                       /* after POP32: return address */
    /* sub_0043bdf0 (the game's time wrapper): sub esp,8; push arg; call.
     * After POP32 [esp]=arg, [esp+4..0xb]=locals, [esp+0xc]=its caller. */
    uint32_t ra2 = ra == 0x43bdfeu ? MR32(c->esp+0xcu)
                 : (c->ebp && mem_is_committed(c->ebp+4u)) ? MR32(c->ebp+4u) : 0u;
    uint32_t h = (tid * 2654435761u ^ ra * 40503u ^ ra2) & 127u;
    for (int i = 0; i < 128; i++, h = (h + 1) & 127u){
        QpcWho *w = &g_qw[h];
        if (!w->n){ w->tid = tid; w->ra = ra; w->ra2 = ra2; w->n = 1; return; }
        if (w->tid == tid && w->ra == ra && w->ra2 == ra2){ w->n++; return; }
    }
}

/* Import index -> heap.c API kind (0 = not a heap call), filled in win32_init. */
static int8_t *g_hk; static int g_hk_heapalloc;
/* HeapAlloc debugging aids (unchanged from the bump allocator days). */
static void heapalloc_debug(CPU *c, uint32_t r){
    uint32_t sz = ARG(c,2);
    { const char *w = ENVC("TRACE_ALLOC");
      if (w){ uint32_t want = (uint32_t)strtoul(w,0,0);
        if (sz == want){ extern uint32_t g_watch_prev_ip;
          fprintf(stderr,"      [alloc] HeapAlloc(%u) -> 0x%08x   calling guest instruction: 0x%08x\n",
                  sz, r, g_watch_prev_ip);
          guest_backtrace(c, 12); } } }
    /* WATCHALLOC=<size>: set a watchpoint at +16 of the first allocation of
     * that size.  The constant block is written only once, so this is the
     * only way to catch the write. */
    /* WATCHAT=<address>: set a watchpoint on the allocation that returns exactly that address */
    { const char *wa = ENVC("WATCHAT");
      if (wa && r){ static int armed2 = 0;
        uint32_t want3 = (uint32_t)strtoul(wa,0,0);
        if (!armed2 && r == want3){ armed2 = 1;
          void watch_arm(uint32_t);
          const char *wo = ENVC("WATCHOFF");
          uint32_t off3 = wo ? (uint32_t)strtoul(wo,0,0) : 0u;
          fprintf(stderr,"      [alloc] target block 0x%08x (%u bytes) allocated, watching +%u\n",
                  r, sz, off3);
          watch_arm(r + off3);
          if (ENVC("MPROT")){ void mprot_arm(uint32_t); mprot_arm(r + off3); }
        } } }
    { const char *w2 = ENVC("WATCHALLOC");
      if (w2 && r){ static int armed = 0; static int seen = 0;
        uint32_t want2 = (uint32_t)strtoul(w2,0,0);
        const char *ws = ENVC("WATCHALLOC_N");
        int wantn = ws ? atoi(ws) : 1;
        if (!armed && sz == want2 && ++seen == wantn){ armed = 1;
          void watch_arm(uint32_t);
          fprintf(stderr,"      [alloc] %u-byte block 0x%08x allocated; watchpoint at +16\n", sz, r);
          watch_arm(r); } } }
    static int shown=0;
    if (ENVC("VERBOSE") && shown<2 && sz>0x100000u){ shown++;
        fprintf(stderr,"      [heap] HeapAlloc(size=0x%08x) SUSPICIOUS. ebp=0x%08x esp=0x%08x\n", sz, c->ebp, c->esp);
        fprintf(stderr,"        stack (from esp):");
        for(int k=0;k<14;k++) fprintf(stderr," %s%08x", k?"":"", MR32(c->esp+4u*k));
        fprintf(stderr,"\n        around ebp    :");
        for(int k=-4;k<=6;k++) fprintf(stderr," %s%08x", k==0?">":"", MR32(c->ebp+4u*(uint32_t)k));
        fprintf(stderr,"\n        esi=%08x edi=%08x ebx=%08x\n", c->esi,c->edi,c->ebx); }
}

/* Per-thread last error in the TEB (+0x34, the Windows layout): GetLastError /
 * SetLastError, the same slot WSAGetLastError / WSASetLastError use
 * (winsock.c); module.c (server.dll) calls win32_set_last_error too. */
/* The pop count the dispatcher will use for an import, read from the table
 * (the winsock selftest in bfh_winsock.c checks each of them against the
 * Windows prototype: a missing fix[] entry shows up as FAIL there instead of
 * as a drifted guest frame later). */
int win32_import_nargs(const char *dll, const char *name){
    for (uint32_t i = 0; i < g_nimps; i++)
        if (!strcasecmp(g_imps[i].dll, dll) && !strcmp(g_imps[i].name, name))
            return (int)g_imps[i].nargs;
    return -1;
}
void win32_set_last_error(CPU *c, uint32_t e){
    if (c && c->fs_base && mem_is_committed(c->fs_base + 0x34u)) MR32(c->fs_base + 0x34u) = e;
}
uint32_t win32_get_last_error(CPU *c){
    return (c && c->fs_base && mem_is_committed(c->fs_base + 0x34u)) ? MR32(c->fs_base + 0x34u) : 0u;
}
/* GetModuleHandleA: our exe and the DLLs it imports are "loaded" (they all
 * map to the image, as before, and GetProcAddress resolves by import name);
 * anything else (d3d9d.dll, mscoree.dll, ...) is not. */
static int module_known(uint32_t p){
    if (!mem_is_committed(p)) return 0;
    char nm[64]; snprintf(nm, sizeof nm, "%s", (const char *)(g_mem + p));
    const char *b = nm;
    for (const char *q = nm; *q; q++) if (*q == '\\' || *q == '/') b = q + 1;
    size_t l = strlen(b);
    if (!strcasecmp(b, "speed2.exe") || !strcasecmp(b, "speed2")) return 1;
    for (uint32_t i = 0; i < g_nimps; i++){            /* the exe's and server.dll's imports */
        const char *d = g_imps[i].dll; size_t dl = strlen(d);
        if (!strcasecmp(b, d)) return 1;
        if (!strchr(b, '.') && dl == l + 4 && !strncasecmp(b, d, l) && !strcasecmp(d + l, ".dll")) return 1;
    }
    return 0;
}
/* RaiseException(code, flags, nargs, args): log everything useful. */
static void raise_exception_report(CPU *c){
    uint32_t code = ARG(c,0), fl = ARG(c,1), na = ARG(c,2), pa = ARG(c,3);
    const char *what = code == 0xE06D7363u ? "C++ exception (throw)"
                     : code == 0xC000008Eu ? "float divide by zero" : code == 0xC000008Fu ? "float inexact result"
                     : code == 0xC0000090u ? "float invalid operation" : code == 0xC0000091u ? "float overflow"
                     : code == 0xC0000093u ? "float underflow" : code == 0xC000008Du ? "float denormal operand"
                     : code == 0xC0000092u ? "float stack check" : "?";
    fprintf(stderr, "\n*** GUEST RAISEEXCEPTION: code 0x%08x (%s), flags 0x%x, %u args, from 0x%08x (thread %u)\n",
            code, what, fl, na, c->eip,
            (c->fs_base && mem_is_committed(c->fs_base + 0x24u)) ? MR32(c->fs_base + 0x24u) : 0u);
    fprintf(stderr, "    x87 control word 0x%04x (exception mask 0x%02x%s, PC %u, RC %u), status 0x%04x\n",
            c->fcw, c->fcw & 0x3Fu, (c->fcw & 0x3Fu) == 0x3Fu ? " = all masked" : " -- UNMASKED exceptions",
            (c->fcw >> 8) & 3u, (c->fcw >> 10) & 3u, c->fsw);
    for (uint32_t i = 0; i < na && i < 8 && pa && mem_is_committed(pa + 4u * i + 3u); i++)
        fprintf(stderr, "    arg[%u] = 0x%08x\n", i, MR32(pa + 4u * i));
    /* MSVC C++ throw: args = { magic, object, ThrowInfo* }; name the type */
    if (code == 0xE06D7363u && na >= 3 && pa && mem_is_committed(pa + 11)){
        uint32_t ti = MR32(pa + 8);
        uint32_t cta = (ti && mem_is_committed(ti + 15)) ? MR32(ti + 12) : 0;
        uint32_t ct  = (cta && mem_is_committed(cta + 7)) ? MR32(cta + 4) : 0;
        uint32_t td  = (ct && mem_is_committed(ct + 7)) ? MR32(ct + 4) : 0;
        if (td && mem_is_committed(td + 8)) fprintf(stderr, "    thrown type %.80s\n", (const char *)(g_mem + td + 8));
        else if (!ti) fprintf(stderr, "    rethrow (throw;) of the current exception\n");
    }
    guest_backtrace(c, 16);
}
/* NFSU2_NETLOG=1: log every network-related import call (ws2_32, netapi32,
 * tapi32, plus LoadLibraryA/GetProcAddress/FreeLibrary) with its raw
 * arguments, a few decoded ones and the result.  Research aid for the LAN
 * track; off by default.  Must run before the stdcall stack cleanup. */
static void netlog(CPU *c, const ImpEnt *e, uint32_t r, int handled){
    static int on = -1;
    if (on < 0){ const char *v = getenv("NFSU2_NETLOG"); on = v && *v && *v != '0'; }
    if (!on) return;
    const char *d = e->dll, *n = e->name;
    int net = !strncasecmp(d, "ws2_32", 6) || !strncasecmp(d, "netapi32", 8) || !strncasecmp(d, "tapi32", 6);
    if (!net && strcmp(n, "LoadLibraryA") && strcmp(n, "GetProcAddress") && strcmp(n, "FreeLibrary")) return;
    char a[160]; int k = 0; a[0] = 0;
    for (int i = 0; i < e->nargs && i < 9 && k < (int)sizeof a - 12; i++)
        k += snprintf(a + k, sizeof a - (size_t)k, "%s0x%x", i ? "," : "", ARG(c, i));
    char x[128]; x[0] = 0;
    int si = !strcmp(n, "LoadLibraryA") || !strcmp(n, "gethostbyname") ? 0 : !strcmp(n, "GetProcAddress") ? 1 : -1;
    int sa = !strcmp(n, "bind") || !strcmp(n, "connect") ? 1 : !strcmp(n, "sendto") ? 4 : -1;
    if (si >= 0){ uint32_t p = ARG(c, si);
        if (p > 0xffffu && mem_is_committed(p) && mem_is_committed(p + 95u))
            snprintf(x, sizeof x, " \"%.96s\"", (const char *)(g_mem + p)); }
    if (sa >= 0){ uint32_t p = ARG(c, sa);
        if (p && mem_is_committed(p) && mem_is_committed(p + 15u))
            snprintf(x, sizeof x, " {af %u %u.%u.%u.%u:%u}", MR16(p), MR8(p + 4), MR8(p + 5), MR8(p + 6), MR8(p + 7),
                     (unsigned)(MR8(p + 2) << 8 | MR8(p + 3))); }
    long metal_frames(void);
    uint32_t tid = (c->fs_base && mem_is_committed(c->fs_base + 0x24u)) ? MR32(c->fs_base + 0x24u) : 0u;
    fprintf(stderr, "[net] f=%ld tid=%u %s!%s(%s)%s -> 0x%x%s from 0x%08x\n",
            metal_frames(), tid, d, n, a, x, r, handled ? "" : " [stub]", c->eip);
    /* NFSU2_NETLOG=2: also the first 64 bytes of each outgoing payload */
    if (*getenv("NFSU2_NETLOG") == '2' && (!strcmp(n, "sendto") || !strcmp(n, "send"))){
        uint32_t p = ARG(c, 1), len = ARG(c, 2), m = len < 64u ? len : 64u;
        if (p && mem_is_committed(p) && mem_is_committed(p + m)){
            char h[200]; int hk = 0;
            for (uint32_t i = 0; i < m; i++) hk += snprintf(h + hk, sizeof h - (size_t)hk, "%02x", MR8(p + i));
            fprintf(stderr, "[net]   payload %u bytes: %s%s\n", len, h, len > m ? "..." : "");
        }
    }
}

/* Which module's import is being served on this thread: 0 = SPEED2.EXE,
 * 1 = server.dll (win32_ext.c gives the lifted DLL Windows' thread exit
 * semantics without changing what the exe has always been told). */
static _Thread_local int tl_imp_mod = 0;
int win32_caller_module(void){ return tl_imp_mod; }
/* Real monotonic milliseconds (server.dll's GetTickCount, see win32_call). */
static uint32_t real_ms(void){ return (uint32_t)(real_us() / 1000ull) + 1000u; }


/* USER32 wsprintfW / wsprintfA: __cdecl, variadic.  The exe's call site
 * (0x4096e2) cleans the 32 bytes itself, so the import table's nargs=8 is
 * wrong for the CLEANUP -- but the arguments really are on the stack.  They
 * are read here directly and the count is forced to 0 in fix[] below.
 * Supported: %[flags][width][.prec][l|h]d/i/u/x/X/c/s and %%.  A wide format
 * takes its %s arguments wide, a narrow one narrow (as on Windows). */
static int w32_wsprintf(CPU *c, uint32_t buf, uint32_t fmt, int wide){
    if (!buf || !fmt) return 0;
    uint32_t out = 0; int ai = 0;
    for (uint32_t i = 0; i < 2048u; i++){
        uint32_t ch = wide ? MR16(fmt + i * 2u) : MR8(fmt + i);
        if (!ch) break;
        if (ch != '%'){
            if (wide) MR16(buf + out * 2u) = (uint16_t)ch; else MR8(buf + out) = (uint8_t)ch;
            out++; continue; }
        char spec[24]; int sp = 0; spec[sp++] = '%';
        uint32_t conv = 0, j = i + 1;
        for (; j < i + 20u; j++){
            uint32_t t = wide ? MR16(fmt + j * 2u) : MR8(fmt + j);
            if (!t) break;
            if (t == 'l' || t == 'h' || t == 'L' || t == 'I') continue;  /* modifiers: int */
            if (t == 'd' || t == 'i' || t == 'u' || t == 'x' || t == 'X' || t == 'c'
                || t == 's' || t == '%' || t == 'S'){ conv = t; break; }
            if (sp < (int)sizeof spec - 2) spec[sp++] = (char)t;
        }
        i = j;
        if (!conv) continue;
        if (conv == '%'){ if (wide) MR16(buf + out * 2u) = '%'; else MR8(buf + out) = '%'; out++; continue; }
        uint32_t val = MR32(c->esp + 8u + (uint32_t)(4 * ai)); ai++;
        if (conv == 's' || conv == 'S'){
            int srcwide = (conv == 's') ? wide : !wide;   /* %S switches width */
            uint32_t k = 0;
            for (; k < 1024u; k++){
                uint32_t t = srcwide ? MR16(val + k * 2u) : MR8(val + k);
                if (!t) break;
                if (wide) MR16(buf + (out + k) * 2u) = (uint16_t)t; else MR8(buf + out + k) = (uint8_t)t;
            }
            out += k; continue; }
        spec[sp++] = (char)conv; spec[sp] = 0;
        char tmp[64];
        if (conv == 'c') snprintf(tmp, sizeof tmp, spec, (int)(val & 0xFFu));
        else if (conv == 'd' || conv == 'i') snprintf(tmp, sizeof tmp, spec, (int)val);
        else snprintf(tmp, sizeof tmp, spec, (unsigned)val);
        for (int k = 0; tmp[k]; k++, out++){
            if (wide) MR16(buf + out * 2u) = (uint16_t)(uint8_t)tmp[k]; else MR8(buf + out) = (uint8_t)tmp[k]; }
    }
    if (wide) MR16(buf + out * 2u) = 0; else MR8(buf + out) = 0;
    return (int)out;
}

/* ---- MSVCR90 CRT: atoi / srand / rand / sscanf_s (card t_7966fed3) --------
 * RendDX9 links the CRT dynamically and its font/text path (measured at the
 * gate) calls these four:
 *   atoi      0x10209935  (the result is dropped right after the call -- the
 *                          optimizer kept a dead one; still must not corrupt
 *                          the frame, and `nargs` is 0 because it is __cdecl)
 *   srand     0x10215065  (renderer seed)
 *   rand      0x101904cf  (Fisher-Yates shuffle of a 100-entry table)
 *   sscanf_s  0x101ec7d5  (the material description: "Texture = %s",
 *                          "TextureWidth = %d", "BetweenWidth = %d",
 *                          "AlphaTest = %d", "AlphaBlend = %d", "%c %f %f %f")
 * All are __cdecl: the call site pops, win32_call pops nothing (MSVCR90 rule).
 */
static int crt_isspace_c(int ch){
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v';
}
static int32_t crt_atoi(const char *s){
    if (!s) return 0;
    long long v = 0; int neg = 0;
    while (crt_isspace_c((unsigned char)*s)) s++;
    if (*s == '+' || *s == '-'){ neg = (*s == '-'); s++; }
    while (*s >= '0' && *s <= '9'){
        if (v < 0x7fffffffLL) v = v * 10 + (*s - '0');
        s++;
    }
    if (v > 0x7fffffffLL) v = 0x7fffffffLL;
    return (int32_t)(neg ? -v : v);
}
/* MSVC's rand(): seed = seed*214013+2531011, answer = (seed>>16)&0x7fff.  The
 * renderer shuffles a table with it, so the exact sequence does not matter --
 * what matters is that it is deterministic and inside 0..0x7fff (the call site
 * does `cdq; idiv 100` on it). */
static uint32_t g_crt_seed = 1;
static uint32_t crt_rand(void){
    g_crt_seed = g_crt_seed * 214013u + 2531011u;
    return (g_crt_seed >> 16) & 0x7fffu;
}
/* ---- MSVCR90 strncpy_s (card t_29368737) --------------------------------
 * WHY: the connect datagram assembler 0x82b82f fills three fields (4/32/32 B)
 * with `call [0x12b97f8]`, and IATWHO measured that slot as
 * MSVCR90.dll!strncpy_s (IATWHO=12b97f8 -> slot 012b97f8 idx=341).  This file
 * had no handler for the name, so the call fell through to win32_ext's
 * `strcat_s || strncpy_s -> return 0` no-op: it copied NOTHING and reported
 * success.  Measured cost (R70_EVIDENCIA.md §2): the two source std::strings
 * were byte-identical before and after the call, and the three destinations
 * kept stack garbage -- which is exactly what went on the wire (frame local
 * ebp-0x50 == packet block 1, byte for byte).  A no-op that returns 0 is worse
 * than an unimplemented import, because nothing anywhere reports the loss.
 *
 * errno_t strncpy_s(char *dst, size_t dstsz, const char *src, size_t count)
 *   dst == NULL || dstsz == 0        -> EINVAL, nothing written
 *   src == NULL                      -> dst[0] = 0, EINVAL      (MSVC)
 *   count == (size_t)-1 (_TRUNCATE)  -> at most dstsz-1 chars + NUL, ret 0
 *   otherwise copied = min(strlen(src), count)
 *     copied >= dstsz                -> dst[0] = 0, ERANGE (never a partial copy)
 *     else dst[copied] = 0, ret 0
 * The source scan never reads past `count`/`dstsz` bytes (past dstsz the answer
 * is ERANGE anyway) and stops at uncommitted guest memory instead of faulting.
 */
#define W32_EINVAL 22u
#define W32_ERANGE 34u
static uint32_t crt_strncpy_s(uint32_t dst, uint32_t dstsz, uint32_t src, uint32_t count){
    if (!dst || !dstsz) return W32_EINVAL;              /* nothing is written */
    if (!src){ mem_commit(dst, 1u); MR8(dst) = 0u; return W32_EINVAL; }
    if (count == 0xFFFFFFFFu){                           /* _TRUNCATE */
        uint32_t k = 0;
        while (k + 1u < dstsz && mem_is_committed(src + k) && MR8(src + k)) k++;
        if (k) mem_commit(dst, k);
        if (k) memcpy(g_mem + dst, g_mem + src, k);
        mem_commit(dst + k, 1u); MR8(dst + k) = 0u;
        return 0; }
    { uint32_t k = 0;
      while (k < count && k < dstsz && mem_is_committed(src + k) && MR8(src + k)) k++;
      if (k >= dstsz){ mem_commit(dst, 1u); MR8(dst) = 0u; return W32_ERANGE; }
      if (!mem_is_committed(src + k)){          /* string runs into unmapped memory */
          mem_commit(dst, 1u); MR8(dst) = 0u; return W32_EINVAL; }
      if (k) mem_commit(dst, k);
      if (k) memcpy(g_mem + dst, g_mem + src, k);
      mem_commit(dst + k, 1u); MR8(dst + k) = 0u;
      return 0; }
}
/* sscanf_s(buffer, format, ...).  Conversions: d i u x X o, f e g, c, s, %%.
 * Handles the `*` suppression, a field width, and the MSVC `_s` buffer-size
 * argument that follows the pointer of every %s/%c.  Returns the number of
 * assigned fields, or -1 (EOF) when the input is unusable. */
static int crt_sscanf_s(CPU *c, uint32_t src, uint32_t fmt){
    if (!src || !fmt || !mem_is_committed(src) || !mem_is_committed(fmt)) return -1;
    const char *s = (const char *)(g_mem + src);
    const char *f = (const char *)(g_mem + fmt);
    int argi = 2, assigned = 0;
    for (;;){
        unsigned char fc = (unsigned char)*f;
        if (!fc) break;
        if (crt_isspace_c(fc)){
            while (crt_isspace_c((unsigned char)*f)) f++;
            while (crt_isspace_c((unsigned char)*s)) s++;
            continue; }
        if (fc != '%'){ if ((unsigned char)*s != fc) break; s++; f++; continue; }
        f++;
        if (*f == '%'){ if (*s != '%') break; s++; f++; continue; }
        int suppress = 0, width = 0, lmod = 0;
        if (*f == '*'){ suppress = 1; f++; }
        while (*f >= '0' && *f <= '9'){ width = width * 10 + (*f - '0'); f++; }
        if (*f == 'h'){ lmod = 2; f++; if (*f == 'h') f++; }
        else if (*f == 'l'){ lmod = 1; f++; if (*f == 'l') f++; }
        else if (*f == 'L'){ lmod = 1; f++; }
        else if (*f == 'I'){ f++; if (*f == '6'){ f++; if (*f == '4') f++; lmod = 3; }
                             else if (*f == '3'){ f++; lmod = 2; } else lmod = 1; }
        unsigned char conv = (unsigned char)*f;
        if (!conv) break;
        f++;
        uint32_t dst = suppress ? 0u : ARG(c, argi);
        switch (conv){
        case 'd': case 'i': case 'u': case 'x': case 'X': case 'o': {
            int base = (conv == 'x' || conv == 'X') ? 16 : (conv == 'o' ? 8 : 10);
            char *end = 0; long long v;
            while (crt_isspace_c((unsigned char)*s)) s++;
            if (conv == 'i' && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) base = 16;
            v = strtoll(s, &end, base);
            if (end == s) goto done;
            s = end;
            if (!suppress && dst){
                if (lmod == 2){ mem_commit(dst,2); MR16(dst) = (uint16_t)v; }
                else if (lmod == 3){ mem_commit(dst,8); MR32(dst) = (uint32_t)v; MR32(dst+4) = (uint32_t)((uint64_t)v >> 32); }
                else { mem_commit(dst,4); MR32(dst) = (uint32_t)v; }
                assigned++; }
            break; }
        case 'f': case 'e': case 'g': case 'E': case 'G': case 'a': case 'A': {
            char *end = 0; double d;
            while (crt_isspace_c((unsigned char)*s)) s++;
            d = strtod(s, &end);
            if (end == s) goto done;
            s = end;
            if (!suppress && dst){
                if (lmod == 1){ uint64_t u; memcpy(&u, &d, 8); mem_commit(dst,8);
                                MR32(dst) = (uint32_t)u; MR32(dst+4) = (uint32_t)(u >> 32); }
                else { float fl = (float)d; uint32_t u; memcpy(&u, &fl, 4); mem_commit(dst,4); MR32(dst) = u; }
                assigned++; }
            break; }
        case 'c': {
            int n = width ? width : 1;
            uint32_t cap = suppress ? 0u : ARG(c, argi + 1);      /* the _s size */
            if (!suppress && dst){
                uint32_t ok = 0;
                mem_commit(dst, (uint32_t)n);
                for (int k = 0; k < n; k++){
                    if (!*s || (cap && ok + 1u > cap)) break;
                    MR8(dst + (uint32_t)k) = (uint8_t)*s; s++; ok++;
                }
                assigned++; }
            else for (int k = 0; k < n && *s; k++) s++;
            break; }
        case 's': {
            uint32_t cap = suppress ? 0u : ARG(c, argi + 1);      /* the _s size */
            int n = 0;
            while (crt_isspace_c((unsigned char)*s)) s++;
            if (!suppress && dst){
                uint32_t lim = cap ? cap - 1u : 0xfffu;
                mem_commit(dst, lim + 1u);
                while (*s && !crt_isspace_c((unsigned char)*s) && (!width || n < width)
                       && (uint32_t)n < lim){
                    MR8(dst + (uint32_t)n) = (uint8_t)*s; s++; n++; }
                MR8(dst + (uint32_t)n) = 0;
                assigned++; }
            else while (*s && !crt_isspace_c((unsigned char)*s) && (!width || n < width)){ s++; n++; }
            break; }
        default:
            fprintf(stderr, "[crt] sscanf_s: \"%%%c\" not implemented (format \"%.40s\")\n",
                    conv, (const char *)(g_mem + fmt));
            goto done;
        }
        if (!suppress){ argi++; if (conv == 's' || conv == 'c' || conv == '[') argi++; }
    }
done:
    return assigned;
}

/* CRTSELFTEST=1 (from win32_init, after heap_init): the three CRT holes this
 * card closed are proven by behaviour, not by their absence from the log.
 * atoi/sscanf_s return what their callers read; rand() stays in 0..0x7fff and
 * is the MSVC sequence (the call site does `cdq; idiv 100` on it). */
static int fsel_sscanf(CPU *c, uint32_t stk, const char *input, const char *format,
                       const uint32_t *extra, int nextra){
    strcpy((char *)(g_mem + stk + 0x400u), input);
    strcpy((char *)(g_mem + stk + 0x500u), format);
    MR32(stk) = stk + 0x400u; MR32(stk + 4u) = stk + 0x500u;
    for (int i = 0; i < nextra; i++) MR32(stk + 8u + 4u*(uint32_t)i) = extra[i];
    c->esp = stk;
    return crt_sscanf_s(c, stk + 0x400u, stk + 0x500u);
}
/* One real HLE call of MSVCR90!strncpy_s through win32_call: the return address
 * at [sp] (the dispatcher pops it), then the four __cdecl arguments.  *esp_ok
 * reports whether esp ended at sp+4 -- i.e. the dispatcher popped only the
 * return address, which is the nargs=0 rule MSVCR90 gets. */
static uint32_t strncpy_s_hle_call(CPU *c, uint32_t idx, uint32_t sp, uint32_t dst,
                                 uint32_t dstsz, uint32_t src, uint32_t count, int *esp_ok){
    uint32_t st[5];
    st[0] = 0x0F40FFF0u;                 /* return address */
    st[1] = dst; st[2] = dstsz; st[3] = src; st[4] = count;
    memcpy(g_mem + sp, st, sizeof st);
    c->esp = sp; c->eax = 0xDEADBEEFu;
    win32_call(c, idx);
    *esp_ok = (c->esp == sp + 4u);
    return c->eax;
}

int win32_crt_selftest(void){
    int fails = 0; CPU cpu; memset(&cpu, 0, sizeof cpu);
    uint32_t base = 0x0F408000u;
    mem_commit(base, 0x1000);
    memset(g_mem + base, 0, 0x1000);
    /* ---- atoi ---- */
    { struct { const char *s; int32_t want; } t[] = {
          {"   -42xyz", -42}, {"512", 512}, {"", 0}, {"  +7", 7} };
      for (unsigned k = 0; k < sizeof t / sizeof t[0]; k++){   /* NEL lives in com.c only */
          strcpy((char *)(g_mem + base + 0x600u), t[k].s);
          int32_t got = crt_atoi((const char *)(g_mem + base + 0x600u));
          int ok = got == t[k].want;
          fails += !ok;
          fprintf(stderr, "[crtsel] atoi(\"%s\") -> %d  %s\n", t[k].s, (int)got, ok ? "OK" : "FAIL"); } }
    /* ---- rand: MSVC's sequence, first answer from seed 1 is 41 ---- */
    g_crt_seed = 1;
    { uint32_t r0 = crt_rand(), bad = 0;
      for (int k = 0; k < 1000; k++) if (crt_rand() > 0x7fffu) bad++;
      int ok = (r0 == 41u) && !bad;
      fails += !ok;
      fprintf(stderr, "[crtsel] rand() seed=1 -> %u, 1000 in range  %s\n", r0, ok ? "OK" : "FAIL"); }
    /* ---- sscanf_s: the four formats of the font descriptor ---- */
    { uint32_t dst = base + 0x100u, val = base + 0x200u, extra[2];
      extra[0] = dst; extra[1] = 0x100u;
      int n = fsel_sscanf(&cpu, base + 0x800u, "Texture = Fonts/BF1942\r", "Texture = %s", extra, 2);
      int ok = n == 1 && !strcmp((char *)(g_mem + dst), "Fonts/BF1942");
      fails += !ok;
      fprintf(stderr, "[crtsel] sscanf_s(\"Texture = %s\") -> %d \"%s\"  %s\n", "%s", n,
              (char *)(g_mem + dst), ok ? "OK" : "FAIL");
      extra[0] = val;
      n = fsel_sscanf(&cpu, base + 0x800u, "TextureWidth = 128\r", "TextureWidth = %d", extra, 1);
      ok = n == 1 && MR32(val) == 128u;
      fails += !ok;
      fprintf(stderr, "[crtsel] sscanf_s(\"TextureWidth = %%d\") -> %d %d  %s\n", n,
              (int)MR32(val), ok ? "OK" : "FAIL");
      uint32_t f3 = base + 0x300u, f2 = base + 0x304u, f1 = base + 0x308u, ch = base + 0x30cu;
      extra[0] = ch; extra[1] = 4u; extra[2] = f1; extra[3] = f2; extra[4] = f3;
      n = fsel_sscanf(&cpu, base + 0x800u, "! 1 2 3", "%c %f %f %f", extra, 5);
      float v1, v2, v3; memcpy(&v1, &MR32(f1), 4); memcpy(&v2, &MR32(f2), 4);
      memcpy(&v3, &MR32(f3), 4);
      ok = n == 4 && MR8(ch) == '!' && v1 == 1.0f && v2 == 2.0f && v3 == 3.0f;
      fails += !ok;
      fprintf(stderr, "[crtsel] sscanf_s(\"%%c %%f %%f %%f\") -> %d '%c' %g %g %g  %s\n", n,
              (char)MR8(ch), v1, v2, v3, ok ? "OK" : "FAIL");
      /* the _s buffer size must truncate, not overrun */
      uint32_t small = base + 0x400u;
      extra[0] = small; extra[1] = 4u;
      n = fsel_sscanf(&cpu, base + 0x800u, "abcdef", "%s", extra, 2);
      ok = n == 1 && !strcmp((char *)(g_mem + small), "abc") && MR8(small + 3) == 0;
      fails += !ok;
      fprintf(stderr, "[crtsel] sscanf_s(\"%%s\", cap 4) -> %d \"%s\"  %s\n", n,
              (char *)(g_mem + small), ok ? "OK" : "FAIL"); }
    fprintf(stderr, "[crtsel] font-path CRT: %s (%d failures)\n", fails ? "FAIL" : "PASS", fails);
    return fails;
}

/* ---- MSVCR90 strncpy_s: the import the connect assembler calls ------------
 * Separate entry point (STRNCPYSELFTEST=1), called from win32_init AFTER the
 * import tables are final (stat_, g_hk and the MSVCR90 nargs=0 rule) -- calling
 * win32_call before g_hk exists indexes a NULL table with the import idx
 * (measured: SIGSEGV at addr 0x155 = idx 341).  The test goes through
 * win32_call itself, i.e. the same path a guest `call [0x12b97f8]` takes:
 * import index, arguments on a guest stack, dispatcher pop.  A handler that
 * returns 0 without copying is the bug this card kills, so every case checks
 * the DESTINATION BYTES, not just the return value. */
static int strncpy_s_selftest(CPU *c){
    int fails = 0;
    uint32_t base = 0x0F40A000u, sp = base + 0x800u, dst = base + 0x100u, src = base + 0x200u;
    uint32_t idx = 0xFFFFFFFFu;
    mem_commit(base, 0x1000);
    memset(g_mem + base, 0, 0x1000);
    for (uint32_t i = 0; i < g_nimps; i++)
        if (g_imps[i].dll && !strcmp(g_imps[i].dll, "MSVCR90.dll")
            && !strcmp(g_imps[i].name, "strncpy_s")){ idx = i; break; }
    if (idx == 0xFFFFFFFFu){
        fprintf(stderr, "[strncpy_s] import MSVCR90.dll!strncpy_s ausente na tabela  FAIL\n");
        return 1; }
    fprintf(stderr, "[strncpy_s] import MSVCR90.dll!strncpy_s idx=%u nargs=%d (__cdecl)\n",
            idx, (int)g_imps[idx].nargs);
    { int ok, esp_ok; uint32_t ret;
      /* (a) fits: "ABC", count 8, dstsz 8 -> 0, "ABC\0", byte 4 untouched */
      memset(g_mem + dst, 0xCC, 8);
      strcpy((char *)(g_mem + src), "ABC");
      ret = strncpy_s_hle_call(c, idx, sp, dst, 8u, src, 8u, &esp_ok);
      ok = (ret == 0u) && (MR8(dst) == 'A') && (MR8(dst + 1u) == 'B')
           && (MR8(dst + 2u) == 'C') && (MR8(dst + 3u) == 0u)
           && (MR8(dst + 4u) == 0xCCu) && esp_ok;
      fails += !ok;
      fprintf(stderr, "[strncpy_s] (\"ABC\", count 8, dstsz 8) -> ret=%u dst=\"%s\""
              " dst[3]=0 dst[4]=0x%02x esp+=4  %s\n",
              ret, (char *)(g_mem + dst), MR8(dst + 4u), ok ? "OK" : "FAIL");
      /* (b) count >= dstsz and no NUL inside -> ERANGE, dst[0]=0, no partial copy */
      memset(g_mem + dst, 0xCC, 8);
      strcpy((char *)(g_mem + src), "ABCDEFGHI");
      ret = strncpy_s_hle_call(c, idx, sp, dst, 8u, src, 8u, &esp_ok);
      ok = ret == W32_ERANGE && MR8(dst) == 0u && MR8(dst + 1u) == 0xCCu && esp_ok;
      fails += !ok;
      fprintf(stderr, "[strncpy_s] (9 chars, count 8, dstsz 8) -> ret=%u"
              " dst[0]=0x%02x dst[1]=0x%02x  %s\n",
              ret, MR8(dst), MR8(dst + 1u), ok ? "OK" : "FAIL");
      /* (c) _TRUNCATE -> dstsz-1 chars + NUL, ret 0 */
      memset(g_mem + dst, 0xCC, 8);
      ret = strncpy_s_hle_call(c, idx, sp, dst, 8u, src, 0xFFFFFFFFu, &esp_ok);
      ok = ret == 0u && !strcmp((char *)(g_mem + dst), "ABCDEFG") && esp_ok;
      fails += !ok;
      fprintf(stderr, "[strncpy_s] (9 chars, _TRUNCATE, dstsz 8) -> ret=%u dst=\"%s\"  %s\n",
              ret, (char *)(g_mem + dst), ok ? "OK" : "FAIL");
      /* (d) dstsz 0 / dst NULL -> EINVAL, destination untouched */
      memset(g_mem + dst, 0xCC, 8);
      ret = strncpy_s_hle_call(c, idx, sp, dst, 0u, src, 8u, &esp_ok);
      ok = ret == W32_EINVAL && MR8(dst) == 0xCCu && esp_ok;
      fails += !ok;
      fprintf(stderr, "[strncpy_s] (dstsz 0) -> ret=%u dst[0]=0x%02x (intacto)  %s\n",
              ret, MR8(dst), ok ? "OK" : "FAIL");
      ret = strncpy_s_hle_call(c, idx, sp, 0u, 8u, src, 8u, &esp_ok);
      ok = ret == W32_EINVAL && esp_ok;
      fails += !ok;
      fprintf(stderr, "[strncpy_s] (dst NULL) -> ret=%u  %s\n", ret, ok ? "OK" : "FAIL"); }
    fprintf(stderr, "[strncpy_s] MSVCR90 strncpy_s: %s (%d failures)\n",
            fails ? "FAIL" : "PASS", fails);
    return fails;
}

/* ---- ADVAPI32 Crypt*: the front end's entropy step (card t_31f52e70) ------
 * WHY THIS EXISTS (measured, R28_EVIDENCIA.md §5): the BFH front end seeds its
 * per-frame RNG with CryptAcquireContextA + CryptGenRandom and throws
 * std::runtime_error (ThrowInfo 0x00fdf3a0) when either returns FALSE.  Both
 * were UNIMPLEMENTED, so the HLE returned 0 and EVERY frame raised two
 * exceptions from 0x4b6a91 / 0x4b6b76, never reached geometry submission and
 * leaked ~337 KB of guest heap (1 241 frames and 2 482 throws in 240 s; the
 * 1 200 s run exhausted the arena at 0x2effff80 after ~2 235 frames).
 *
 * The three call sites in bfheroes.exe (objdump, not guessed):
 *   0x4b69f7  push 0xf0000000 / push 1 / push 0 / push 0 / push &this+4
 *   0x4b6a08  call [0x12b9074] = CryptAcquireContextA   -> 5 __stdcall args
 *   0x4b6ae4  push pbBuffer / push dwLen / push [ecx+4] (the hProv we handed out)
 *   0x4b6aed  call [0x12b9078] = CryptGenRandom         -> 3 __stdcall args
 *   0x4b4a75  push 0 / push hProv
 *   0x4b4a7a  call [0x12b9070] = CryptReleaseContext    -> 2 __stdcall args
 * None of those sites pops the arguments, so the counts in the import table
 * MUST be exact (fix[] in win32_init): a 0 there would leak 20/12/8 bytes of
 * guest stack per call and shift the caller's frame -- the failure mode that
 * cost the previous rounds days.
 *
 * The HCRYPTPROV is a HANDLE: it is stored in the C++ object and only ever
 * handed back to us, so the value is an ASCII-tagged id in a range no guest
 * region (image 0x00400000..0x012c3000, stack ~0x05fexxxx, arena
 * 0x10000000..0x30000000, lifted DLLs 0x70000000+) uses.  Never a host
 * pointer, never a guest address.
 *
 * Entropy comes from OpenSSL's RAND_bytes (the runtime already links -lcrypto)
 * with /dev/urandom as the fallback.  If BOTH fail the answer is FALSE -- the
 * app already knows how to report that, and inventing bytes would hide a real
 * failure. */
#define CRYPT_PROV_MAX   8
#define CRYPT_HANDLE_TAG 0x43525900u          /* "CRY\0" | slot (1..8) */
static struct { int used; uint32_t provtype, flags; } g_cryptprov[CRYPT_PROV_MAX];
static uint64_t g_crypt_acquired, g_crypt_bytes, g_crypt_fail;

static int crypt_entropy(void *dst, uint32_t len){
    if (len == 0) return 1;
    if (!dst) return 0;
#ifdef BFH_HAVE_OPENSSL
    if (RAND_bytes((unsigned char *)dst, (int)len) == 1) return 1;
#endif
    { FILE *f = fopen("/dev/urandom", "rb");
      if (f){ size_t got = fread(dst, 1, len, f); fclose(f); if (got == len) return 1; } }
    return 0;
}

static int crypt_prov_index(uint32_t h){
    if ((h & 0xFFFFFF00u) != CRYPT_HANDLE_TAG) return -1;
    unsigned i = h & 0xFFu;
    if (i < 1 || i > CRYPT_PROV_MAX) return -1;
    if (!g_cryptprov[i - 1].used) return -1;
    return (int)(i - 1);
}

/* CryptAcquireContextA(phProv, szContainer, szProvider, dwProvType, dwFlags).
 * CRYPT_VERIFYCONTEXT (0xF0000000) is what the caller passes: it explicitly
 * does NOT want a key container, so there is nothing to persist or look up. */
static int crypt_acquire(uint32_t phProv_addr, uint32_t szContainer, uint32_t szProvider,
                         uint32_t provtype, uint32_t flags){
    (void)szContainer; (void)szProvider;
    if (!phProv_addr) return 0;
    for (int i = 0; i < CRYPT_PROV_MAX; i++){
        if (g_cryptprov[i].used) continue;
        g_cryptprov[i].used = 1;
        g_cryptprov[i].provtype = provtype;
        g_cryptprov[i].flags = flags;
        mem_commit(phProv_addr, 4);
        MR32(phProv_addr) = CRYPT_HANDLE_TAG | (uint32_t)(i + 1);
        g_crypt_acquired++;
        return 1;
    }
    return 0;                                  /* slot table full: honest failure */
}

static int crypt_gen_random(uint32_t hProv, uint32_t len, uint32_t buf){
    if (crypt_prov_index(hProv) < 0) return 0;
    if (len == 0) return 1;
    if (!buf) return 0;
    mem_commit(buf, len);                      /* the buffer is the caller's */
    if (!crypt_entropy(g_mem + buf, len)){ g_crypt_fail++; return 0; }
    g_crypt_bytes += len;
    return 1;
}

static int crypt_release(uint32_t hProv){
    int i = crypt_prov_index(hProv);
    if (i < 0) return 0;
    g_cryptprov[i].used = 0;
    return 1;
}

/* Dispatcher by import name; the ADVAPI32 module is served by the same
 * win32_call, so no module switch is needed.  Returns 1 when it handled the
 * call (and the caller applies the stdcall cleanup from the table). */
static int crypt_call(CPU *c, const char *n, uint32_t *rp){
    static const char *lg = 0; static int got = 0;
    if (!got){ got = 1; lg = getenv("CRYPTLOG"); }
    if (!strcmp(n, "CryptAcquireContextA")){
        uint32_t ph = ARG(c, 0), cont = ARG(c, 1), prov = ARG(c, 2);
        uint32_t ptype = ARG(c, 3), flags = ARG(c, 4);
        int ok = crypt_acquire(ph, cont, prov, ptype, flags);
        if (ok){
            if (g_crypt_acquired == 1 || lg)
                fprintf(stderr, "[crypt] CryptAcquireContextA(ptype=%u flags=0x%08x%s) -> hProv=0x%08x  TRUE\n",
                        ptype, flags, (flags & 0xF0000000u) == 0xF0000000u ? " CRYPT_VERIFYCONTEXT" : "",
                        MR32(ph));
        } else {
            win32_set_last_error(c, 0x80090016u);    /* NTE_BAD_KEYSET */
            if (lg || g_crypt_acquired == 0)
                fprintf(stderr, "[crypt] CryptAcquireContextA -> FALSE (no provider slot / bad out-pointer 0x%08x)\n", ph);
        }
        *rp = ok ? 1u : 0u;
        return 1; }
    if (!strcmp(n, "CryptGenRandom")){
        uint32_t h = ARG(c, 0), len = ARG(c, 1), buf = ARG(c, 2);
        int ok = crypt_gen_random(h, len, buf);
        if (ok){
            if (lg) fprintf(stderr, "[crypt] CryptGenRandom(hProv=0x%08x len=%u) -> TRUE\n", h, len);
        } else {
            win32_set_last_error(c, crypt_prov_index(h) < 0 ? 0x80090008u : 0x80090006u);
            fprintf(stderr, "[crypt] CryptGenRandom(hProv=0x%08x len=%u buf=0x%08x) -> FALSE\n", h, len, buf);
        }
        *rp = ok ? 1u : 0u;
        return 1; }
    if (!strcmp(n, "CryptReleaseContext")){
        uint32_t h = ARG(c, 0), flags = ARG(c, 1);
        int ok = crypt_release(h);
        if (lg) fprintf(stderr, "[crypt] CryptReleaseContext(hProv=0x%08x flags=%u) -> %s\n",
                        h, flags, ok ? "TRUE" : "FALSE");
        if (!ok) win32_set_last_error(c, 0x80090008u);   /* NTE_INVALID_PARAMETER */
        *rp = ok ? 1u : 0u;
        return 1; }
    return 0;
}

/* CRYPTSELFTEST=1: the same three handlers the guest reaches, driven through a
 * fake guest stack so the __stdcall argument order AND the pop count are
 * exercised exactly like the real call site (the caller pops 4*nargs).  This is
 * what catches a swapped argument (phProv vs flags) before the game does.
 * The expected pop count is READ FROM THE IMPORT TABLE (not hardcoded), so a
 * fix[] entry that is missing or wrong shows up here as a FAIL. */
static int crypt_nargs_of(const char *n){
    for (uint32_t i = 0; i < g_nimps; i++)
        if (!strcasecmp(g_imps[i].dll, "ADVAPI32.dll") && !strcmp(g_imps[i].name, n))
            return (int)g_imps[i].nargs;
    return -1;
}
static int crypt_selftest(CPU *c){
    int fails = 0;
    uint32_t base = 0x0F410000u, sp = base + 0x800u, out = base + 0x100u, buf = base + 0x200u;
    mem_commit(base, 0x2000);
    memset(g_mem + base, 0, 0x2000);
    uint32_t save_esp = c->esp;
    int na_acq = crypt_nargs_of("CryptAcquireContextA");
    int na_gen = crypt_nargs_of("CryptGenRandom");
    int na_rel = crypt_nargs_of("CryptReleaseContext");
    if (na_acq != 5 || na_gen != 3 || na_rel != 2){
        fails++;
        fprintf(stderr, "[cryptsel] import table nargs = %d/%d/%d, expected 5/3/2  FAIL\n",
                na_acq, na_gen, na_rel); }
    /* --- acquire: pushes flags, ptype, provider, container, &phProv --- */
    { uint32_t st[6] = { out, 0u, 0u, 1u, 0xF0000000u, 0xDEADBEEFu };
      memcpy(g_mem + sp, st, sizeof st);
      c->esp = sp;
      int ok = crypt_call(c, "CryptAcquireContextA", &c->eax);
      c->esp += 4u * 5u;                       /* what win32_call does: nargs=5 */
      uint32_t h = MR32(out);
      int good = ok && c->eax == 1u && h == (CRYPT_HANDLE_TAG | 1u)
                 && c->esp == sp + 4u * (uint32_t)na_acq;
      fails += !good;
      fprintf(stderr, "[cryptsel] AcquireContextA -> ret=%u hProv=0x%08x esp+=20  %s\n",
              c->eax, h, good ? "OK" : "FAIL"); }
    /* --- gen random: the bytes must be non-zero and not all equal --- */
    { uint32_t h = MR32(out);
      /* the dispatcher has already popped the return address, so ARG(i) is
       * MR32(esp + 4i): slot 0 = hProv, slot 1 = dwLen, slot 2 = pbBuffer */
      uint32_t st[4] = { h, 32u, buf, 0xDEADBEEFu };
      memcpy(g_mem + sp, st, sizeof st);
      c->esp = sp;
      int ok = crypt_call(c, "CryptGenRandom", &c->eax);
      c->esp += 4u * 3u;
      int nz = 0, diff = 0; uint32_t first = MR8(buf);
      for (uint32_t k = 0; k < 32u; k++){ if (MR8(buf + k)) nz++; if (MR8(buf + k) != first) diff++; }
      int good = ok && c->eax == 1u && nz > 8 && diff > 8 && c->esp == sp + 4u * (uint32_t)na_gen;
      fails += !good;
      fprintf(stderr, "[cryptsel] GenRandom(32) -> ret=%u nonzero=%d differing=%d esp+=12  %s\n",
              c->eax, nz, diff, good ? "OK" : "FAIL"); }
    /* --- a bogus handle must FAIL, not silently succeed --- */
    { uint32_t st[4] = { 0x12345678u, 16u, buf };
      memcpy(g_mem + sp, st, sizeof st);
      c->esp = sp;
      int ok = crypt_call(c, "CryptGenRandom", &c->eax);
      c->esp += 4u * 3u;
      int good = ok && c->eax == 0u;
      fails += !good;
      fprintf(stderr, "[cryptsel] GenRandom(bogus hProv) -> ret=%u  %s\n", c->eax, good ? "OK" : "FAIL"); }
    /* --- release: TRUE once, FALSE the second time --- */
    { uint32_t h = MR32(out), st[3] = { h, 0u, 0xDEADBEEFu };
      memcpy(g_mem + sp, st, sizeof st);
      c->esp = sp;
      int ok = crypt_call(c, "CryptReleaseContext", &c->eax);
      c->esp += 4u * 2u;
      int first = ok && c->eax == 1u && c->esp == sp + 4u * (uint32_t)na_rel;
      c->esp = sp;
      memcpy(g_mem + sp, st, sizeof st);
      ok = crypt_call(c, "CryptReleaseContext", &c->eax);
      c->esp += 4u * 2u;
      int second = ok && c->eax == 0u;
      int good = first && second;
      fails += !good;
      fprintf(stderr, "[cryptsel] ReleaseContext -> first=TRUE second=FALSE esp+=8  %s\n",
              good ? "OK" : "FAIL"); }
    c->esp = save_esp;
    /* leave the provider table clean for the guest */
    for (int i = 0; i < CRYPT_PROV_MAX; i++) g_cryptprov[i].used = 0;
    g_crypt_acquired = 0; g_crypt_bytes = 0; g_crypt_fail = 0;
    fprintf(stderr, "[cryptsel] ADVAPI32 Crypt: %s (%d failures)\n", fails ? "FAIL" : "PASS", fails);
    return fails;
}

/* ---- WINHTTP.dll: the front end's backend session (card t_31f52e70) ------
 * The wall that R29 measured after the Crypt* fix (see R29_EVIDENCIA.md §4):
 * swiffplayer's state machine (0x1004a0ff..0x1004a121) calls the app's
 * "initialize backend" vtable slot [eax+0x10] every frame.  That slot is
 * bfheroes.exe sub_004b4e46 ("Initializing EABackend", settings keys
 * magmaEnvironment/plasmaEnvironment, /Settings/BackendSettings.con) and its
 * final gate is:
 *   0x684c51: WinHttpOpen("bfwest-pc", 0, 0, 0, 0)
 *             mov %eax,4(%esi) ; test eax,eax ; je -> xor al,al ; ret   (FALSE)
 * WinHttpOpen was UNIMPLEMENTED, so it returned 0, the callback answered FALSE,
 * the state machine stayed at state < 2 and re-entered the whole frame
 * callback: 1 246 builds in 240 s, each one allocating the entire backend
 * object again (~232 KB/frame, the [setctor] this rising monotonically).
 *
 * The handles below are HLE ids (tag "WHT\0" | slot), never host pointers.
 * The session is OFFLINE but coherent: open/connect/open-request succeed, a
 * request sends and receives an EMPTY response (ReadData reports 0 bytes), so
 * the app's own offline/error parsing runs instead of the retry loop.  Nothing
 * is invented as content -- there is no body.  Every call is logged (the first
 * 40 always, all of them with HTTPLOG=1), and an unknown/stale handle fails
 * honestly instead of pretending.
 *
 * Argument counts are the __stdcall ones measured from the call sites (all
 * eleven were 0 in the import table, and none of the call sites pops):
 *   0x684c52 Open(5) 0x685198 Connect(4) 0x68512d SetTimeouts(5)
 *   0x6850c9 OpenRequest(7) 0x68500f SendRequest(7) 0x684f43 AddRequestHeaders(4)
 *   0x684e0b ReceiveResponse(2) 0x684a31 CloseHandle(1) 0x685145 SetOption(4)
 *   0x68528d CrackUrl(4)   ReadData(4) from the header. */
#define HTTP_H_MAX       32
#define HTTP_HANDLE_TAG  0x57485400u          /* "WHT\0" | slot */
enum { HTTP_SESSION = 1, HTTP_CONNECT = 2, HTTP_REQUEST = 3 };
#define HX_HOST_MAX      128
#define HX_OBJ_MAX       512
#define HX_HDR_MAX       1024
typedef struct {
    int used, type; uint32_t parent;
    /* filled by Connect / OpenRequest; a request carries its own copy so a
     * session can talk to more than one backend (fsys, acct, magma) */
    int scheme;                               /* 1 http, 2 https */
    char host[HX_HOST_MAX]; unsigned port;
    char verb[16], obj[HX_OBJ_MAX], hdrs[HX_HDR_MAX]; size_t hdrs_len;
    /* POST body, kept OUT of the header block: the request line and headers
     * must be terminated by a blank line BEFORE the body, and stuffing the body
     * into hdrs (the old shape) produced `…Content-Length: 41\r\n<body>\r\n`,
     * i.e. no blank line -- the local Magma server answered 400/never answered,
     * hx_transfer saw no valid status line and WinHttpSendRequest returned
     * FALSE.  Measured on POST /relationships/status/nucleus:1 (41-byte body):
     * the ingame startup sat in the 30 s WinHttp timeout loop with
     * "[http] POST 127.0.0.1:443 -> empty response after 0 reads". */
    char *body; size_t body_len;
    char agent[64];
    /* response, one-shot: Send does the transfer, ReadData drains it */
    char *resp; size_t resp_len, body_off, body_pos;
    int status, done, failed;
} hx_obj;
static hx_obj g_http[HTTP_H_MAX];
static uint64_t g_http_calls, g_http_bodies;
static int hx_ok, hx_fail, hx_tls;

static uint32_t http_new(int type, uint32_t parent){
    for (int i = 0; i < HTTP_H_MAX; i++){
        if (g_http[i].used) continue;
        free(g_http[i].body);                     /* POST body of the previous life */
        memset(&g_http[i], 0, sizeof g_http[i]);
        g_http[i].used = 1; g_http[i].type = type; g_http[i].parent = parent;
        return HTTP_HANDLE_TAG | (uint32_t)(i + 1); }
    return 0;
}
static int http_slot(uint32_t h, int type){
    if ((h & 0xFFFFFF00u) != HTTP_HANDLE_TAG) return -1;
    unsigned i = h & 0xFFu;
    if (i < 1 || i > HTTP_H_MAX) return -1;
    if (!g_http[i - 1].used) return -1;
    if (type && g_http[i - 1].type != type) return -1;
    return (int)(i - 1);
}
/* The WinHTTP names are WIDE strings (LPCWSTR): render them for the log
 * instead of printing the low byte of each 16-bit unit. */
static void http_w2a(uint32_t p, char *out, size_t on){
    out[0] = 0; if (!p || !on) return;
    size_t k = 0;
    for (; k + 1 < on; k++){
        if (!mem_is_committed(p + (uint32_t)(2 * k)) || !mem_is_committed(p + (uint32_t)(2 * k) + 1u)) break;
        uint32_t ch = MR16(p + (uint32_t)(2 * k));
        if (!ch) break;
        out[k] = (ch >= 32 && ch < 127) ? (char)ch : '?'; }
    out[k] = 0;
}
static void http_log(CPU *c, const char *what, const char *fmt, ...){
    static int on = -1, shown = 0;
    if (on < 0) on = getenv("HTTPLOG") ? 1 : 0;
    if (!on && shown >= 40) return;
    shown++;
    fprintf(stderr, "[http] %-18s", what);
    va_list ap; va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    fprintf(stderr, "  (ret=%08x)\n", c->eip);
}
/* ---- the real client (card t_9959ae01) ----------------------------------
 * The guest's WinHTTP chain is: CrackUrl -> Connect -> OpenRequest ->
 * SendRequest -> ReceiveResponse -> ReadData -> CloseHandle.  Everything below
 * is one honest HTTP/1.1 exchange on the host: a socket to the backend, a TLS
 * handshake when the scheme is https, the request line + headers, and the whole
 * response body in a host buffer that ReadData hands to the guest in slices.
 * Nothing is synthesized: what the guest parses is what the server sent. */
struct hx_url { char scheme[8]; char host[HX_HOST_MAX]; unsigned port; char path[HX_OBJ_MAX]; };
static int hx_parse_url(const char *s, struct hx_url *u){
    const char *p = strstr(s, "://");
    u->port = 0;
    if (p){ size_t sl = (size_t)(p - s); if (sl >= sizeof u->scheme) sl = sizeof u->scheme - 1;
            memcpy(u->scheme, s, sl); u->scheme[sl] = 0; p += 3; }
    else { snprintf(u->scheme, sizeof u->scheme, "http"); p = s; }
    const char *slash = strchr(p, '/');
    const char *hend = slash ? slash : p + strlen(p), *colon = 0;
    for (const char *q = p; q < hend; q++) if (*q == ':') colon = q;
    size_t hl = (size_t)((colon ? colon : hend) - p);
    if (hl >= sizeof u->host) hl = sizeof u->host - 1;
    memcpy(u->host, p, hl); u->host[hl] = 0;
    if (colon) u->port = (unsigned)strtoul(colon + 1, 0, 10);
    snprintf(u->path, sizeof u->path, "%s", (slash && *slash) ? slash : "/");
    return u->host[0] ? 1 : 0; }
/* URL_COMPONENTS hands back LPCWSTRs that live in guest memory.  They are
 * copied into an HLE scratch page (NUL-terminated, rotating slots) instead of
 * being carved out of the caller's buffer: Windows is free to modify that
 * buffer, but a read-only .rdata literal would fault, and this way both the
 * "-1 => point into the string" and the "caller's buffer" contracts get a
 * well-formed answer. */
#define HX_SCRATCH 0x6F000000u
#define HX_SLOT    0x200u
static unsigned hx_scr;
static uint32_t hx_put(const char *s){
    uint32_t base = HX_SCRATCH + HX_SLOT * (hx_scr++ % 8);
    mem_commit(base, HX_SLOT);
    size_t n = strlen(s); if (n > HX_SLOT / 2 - 1) n = HX_SLOT / 2 - 1;
    for (size_t i = 0; i < n; i++) MR16(base + (uint32_t)(2 * i)) = (uint16_t)(unsigned char)s[i];
    MR16(base + (uint32_t)(2 * n)) = 0;
    return base; }
#define HX_COMP(comp, poff, loff, val) do {                                  \
    uint32_t _p = MR32((comp) + (poff)), _l = MR32((comp) + (loff));          \
    size_t _n = strlen(val);                                                 \
    if (_l == 0xFFFFFFFFu || !_p){ MR32((comp)+(poff)) = hx_put(val);         \
        MR32((comp)+(loff)) = (uint32_t)_n; }                                \
    else { if (_n + 1 > _l) _n = _l ? _l - 1 : 0;                            \
        mem_commit(_p, (uint32_t)(2 * (_n + 1)));                            \
        for (size_t _i = 0; _i < _n; _i++)                                   \
            MR16(_p + (uint32_t)(2 * _i)) = (uint16_t)(unsigned char)val[_i]; \
        MR16(_p + (uint32_t)(2 * _n)) = 0; MR32((comp)+(loff)) = (uint32_t)_n; } \
} while (0)
static ssize_t hx_send(int fd, void *sslp, const char *p, size_t n){
#ifdef BFH_HAVE_SSL
    if (sslp) return (ssize_t)SSL_write((SSL *)sslp, p, (int)n);
#endif
    (void)sslp; return send(fd, p, n, MSG_NOSIGNAL); }
static ssize_t hx_recv(int fd, void *sslp, char *p, size_t n){
#ifdef BFH_HAVE_SSL
    if (sslp){ int r = SSL_read((SSL *)sslp, p, (int)n); return r; }
#endif
    (void)sslp; return recv(fd, p, n, 0); }
/* Transfer-Encoding: chunked -> the plain body, in place. */
static size_t hx_dechunk(char *b, size_t len){
    size_t in = 0, out = 0;
    while (in < len){
        size_t sz = 0; int any = 0;
        while (in < len && b[in] != '\r'){ int d = b[in]; sz = sz * 16 + (size_t)((d>='0'&&d<='9')?d-'0':(d|32)-'a'+10); in++; any = 1; }
        while (in < len && b[in] != '\n') in++;
        in++;
        if (!any || !sz) break;
        if (in + sz > len) sz = len - in;
        memmove(b + out, b + in, sz); out += sz; in += sz;
        while (in < len && (b[in] == '\r' || b[in] == '\n')) in++;
    }
    return out; }
/* One whole request/response.  Returns 1 and fills resp/body_off when the
 * server answered; 0 (with a logged reason) otherwise. */
static int hx_transfer(int i){
    hx_obj *o = &g_http[i];
    if (o->done) return !o->failed;
    o->done = 1; o->failed = 1;
    unsigned port = o->port ? o->port : (o->scheme == 2 ? 443u : 80u);
    struct addrinfo hints, *res = 0, *rp;
    memset(&hints, 0, sizeof hints); hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    char ps[16], show[96]; snprintf(ps, sizeof ps, "%u", port);
    snprintf(show, sizeof show, "%s:%u", o->host, port);
    int gai = getaddrinfo(o->host, ps, &hints, &res);
    if (gai != 0){   /* the exe still names EA's hosts in .rdata; the backend is local */
        fprintf(stderr, "[http] host \"%s\" did not resolve (%s) -> 127.0.0.1:%u (local backend)\n",
                o->host, gai_strerror(gai), port);
        snprintf(show, sizeof show, "127.0.0.1:%u", port);
        gai = getaddrinfo("127.0.0.1", ps, &hints, &res);
        if (gai != 0){ fprintf(stderr, "[http] connect %s -> FAILED (no address)\n", show); hx_fail++; return 0; }
    }
    int fd = -1;
    for (rp = res; rp; rp = rp->ai_next){
        fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) continue;
        int fl = fcntl(fd, F_GETFL, 0); fcntl(fd, F_SETFL, fl | O_NONBLOCK);
        int cc = connect(fd, rp->ai_addr, rp->ai_addrlen);
        if (cc != 0 && errno == EINPROGRESS){
            fd_set wf; FD_ZERO(&wf); FD_SET(fd, &wf);
            struct timeval tv = { 3, 0 };
            if (select(fd + 1, 0, &wf, 0, &tv) == 1){
                int so = 0; socklen_t sl = sizeof so;
                getsockopt(fd, SOL_SOCKET, SO_ERROR, &so, &sl);
                if (!so) cc = 0;
            }
        }
        if (cc == 0) break;
        close(fd); fd = -1;
    }
    freeaddrinfo(res);
    if (fd < 0){ fprintf(stderr, "[http] connect %s -> FAILED (%s)\n", show, strerror(errno)); hx_fail++; return 0; }
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) & ~O_NONBLOCK);
    struct timeval tv = { 5, 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
    void *ssl = 0;
    if (o->scheme == 2){
#ifdef BFH_HAVE_SSL
        static SSL_CTX *ctx;
        if (!ctx){ ctx = SSL_CTX_new(TLS_client_method());
            if (ctx){ SSL_CTX_set_verify(ctx, SSL_VERIFY_NONE, 0);
                      SSL_CTX_set_min_proto_version(ctx, TLS1_VERSION); } }
        if (!ctx){ fprintf(stderr, "[http] %s: SSL_CTX_new failed\n", show); close(fd); hx_fail++; return 0; }
        SSL *s = SSL_new(ctx); SSL_set_fd(s, fd);
        SSL_set_tlsext_host_name(s, o->host);
        if (SSL_connect(s) != 1){
            unsigned long e = ERR_get_error();
            fprintf(stderr, "[http] %s: TLS handshake FAILED (%s)\n", show,
                    e ? ERR_error_string(e, 0) : "no detail");
            SSL_free(s); close(fd); hx_fail++; return 0; }
        ssl = s; hx_tls++;
#else
        fprintf(stderr, "[http] %s: https requested but this build has no OpenSSL TLS\n", show);
        close(fd); hx_fail++; return 0;
#endif
    }
    /* request */
    char *req = malloc(o->hdrs_len + 2048); size_t rn = 0;
    const char *verb = o->verb[0] ? o->verb : "GET";
    const char *path = o->obj[0] ? o->obj : "/";
    int defp = (o->scheme == 2) ? 443 : 80;
    if (port == (unsigned)defp)
        rn += (size_t)snprintf(req + rn, 2048, "%s %s HTTP/1.1\r\nHost: %s\r\n", verb, path, o->host);
    else
        rn += (size_t)snprintf(req + rn, 2048, "%s %s HTTP/1.1\r\nHost: %s:%u\r\n", verb, path, o->host, port);
    rn += (size_t)snprintf(req + rn, 2048 - rn, "User-Agent: %s\r\nAccept: */*\r\nConnection: close\r\n",
                           o->agent[0] ? o->agent : "BFHeroesINet");
    if (o->hdrs_len){ memcpy(req + rn, o->hdrs, o->hdrs_len); rn += o->hdrs_len;
        if (rn >= 2 && req[rn - 2] == '\r' && req[rn - 1] == '\n'){ } else { memcpy(req + rn, "\r\n", 2); rn += 2; } }
    /* blank line: END OF HEADERS.  Without it the body below would be parsed as
     * headers (the measured failure). */
    memcpy(req + rn, "\r\n", 2); rn += 2;
    if (o->body && o->body_len){
        char *nr = malloc(rn + o->body_len);
        if (nr){ memcpy(nr, req, rn); memcpy(nr + rn, o->body, o->body_len);
                 free(req); req = nr; rn += o->body_len; } }
    size_t sent = 0;
    while (sent < rn){ ssize_t w = hx_send(fd, ssl, req + sent, rn - sent);
        if (w <= 0) break; sent += (size_t)w; }
    free(req);
    /* response */
    size_t cap = 8192, len = 0; char *buf = malloc(cap);
    int reads = 0;
    for (;;){
        if (len + 4096 + 1 > cap){ cap *= 2; buf = realloc(buf, cap); }
        ssize_t r = hx_recv(fd, ssl, buf + len, cap - len - 1);
        if (r <= 0) break;
        len += (size_t)r; reads++;
        if (len > (1u << 20)) break;
    }
    buf[len] = 0;
#ifdef BFH_HAVE_SSL
    if (ssl){ SSL_shutdown((SSL *)ssl); SSL_free((SSL *)ssl); }
#endif
    close(fd);
    if (!len){ fprintf(stderr, "[http] %s %s -> empty response after %d reads\n", verb, show, reads); free(buf); hx_fail++; return 0; }
    o->status = (buf[0] == 'H') ? atoi(buf + 9) : 0;
    char *he = strstr(buf, "\r\n\r\n");
    o->resp = buf; o->resp_len = len;
    o->body_off = he ? (size_t)(he - buf) + 4 : len;
    if (he && strstr(buf, "Transfer-Encoding: chunked") && strstr(buf, "Transfer-Encoding: chunked") < he){
        size_t b = hx_dechunk(buf + o->body_off, len - o->body_off);
        o->resp_len = o->body_off + b; buf[o->resp_len] = 0; }
    o->body_pos = o->body_off; o->failed = 0; hx_ok++;
    { char prev[140] = "";
      size_t bl = o->resp_len - o->body_off, k = 0;
      for (; k + 1 < sizeof prev && k < bl; k++){
          unsigned char ch = (unsigned char)buf[o->body_off + k];
          prev[k] = (ch >= 32 && ch < 127) ? (char)ch : (ch == '\n' ? ' ' : '.'); }
      prev[k] = 0;
      fprintf(stderr, "[http] %s %s -> %d, %zu body bytes  \"%s\"\n", verb, show, o->status, bl, prev); }
    return 1; }

static int http_call(CPU *c, const char *n, uint32_t *rp){
    g_http_calls++;
    if (!strcmp(n, "WinHttpOpen")){
        /* (pszAgent, dwAccessType, pszProxyW, pszProxyBypassW, dwFlags) */
        uint32_t h = http_new(HTTP_SESSION, 0);
        char ag[64] = ""; http_w2a(ARG(c, 0), ag, sizeof ag);   /* LPCWSTR */
        if (h) snprintf(g_http[(h & 0xFFu) - 1].agent, sizeof g_http[0].agent, "%s", ag);
        http_log(c, "WinHttpOpen", "agent=\"%s\" flags=%u -> %s 0x%08x",
                 ag, ARG(c, 4), h ? "TRUE" : "FALSE", h);
        *rp = h; return 1; }
    if (!strcmp(n, "WinHttpConnect")){
        /* (hSession, pswzServerName, nServerPort, dwReserved) */
        uint32_t hs = ARG(c, 0), name = ARG(c, 1), port = ARG(c, 2);
        char b[80] = ""; http_w2a(name, b, sizeof b);   /* LPCWSTR */
        uint32_t h = http_slot(hs, HTTP_SESSION) < 0 ? 0 : http_new(HTTP_CONNECT, hs);
        if (h){ hx_obj *o = &g_http[(h & 0xFFu) - 1];
            snprintf(o->host, sizeof o->host, "%s", b);
            o->port = (port == 0xFFFFFFFFu || port == 0) ? 0u : port;
            o->scheme = (o->port == 443u || (!o->port && port == 0xFFFFFFFFu)) ? 2 : 1;
            snprintf(o->agent, sizeof o->agent, "%s",
                     g_http[http_slot(hs, HTTP_SESSION)].agent); }
        http_log(c, "WinHttpConnect", "session=0x%08x \"%s\" port=%u -> %s 0x%08x",
                 hs, b, port, h ? "TRUE" : "FALSE", h);
        *rp = h; return 1; }
    if (!strcmp(n, "WinHttpOpenRequest")){
        /* (hConnect, pwszVerb, pwszObjectName, pwszVersion, pwszReferrer,
         *  ppwszAcceptTypes, dwFlags) */
        uint32_t hc = ARG(c, 0), verb = ARG(c, 1), obj = ARG(c, 2), flags = ARG(c, 6);
        char vb[24] = "", ob[400] = "";                 /* both LPCWSTR */
        http_w2a(verb, vb, sizeof vb);
        http_w2a(obj, ob, sizeof ob);
        int hp = http_slot(hc, HTTP_CONNECT);
        uint32_t h = hp < 0 ? 0 : http_new(HTTP_REQUEST, hc);
        if (h){ hx_obj *o = &g_http[(h & 0xFFu) - 1], *p = &g_http[hp];
            snprintf(o->verb, sizeof o->verb, "%s", vb[0] ? vb : "GET");
            snprintf(o->host, sizeof o->host, "%s", p->host);
            o->port = p->port; o->scheme = p->scheme;
            snprintf(o->agent, sizeof o->agent, "%s", p->agent);
            struct hx_url u;
            if (hx_parse_url(ob, &u) && strstr(ob, "://")){   /* absolute URL wins */
                snprintf(o->host, sizeof o->host, "%s", u.host);
                if (u.port) o->port = u.port;
                o->scheme = !strcmp(u.scheme, "https") ? 2 : 1;
                snprintf(o->obj, sizeof o->obj, "%s", u.path);
            } else snprintf(o->obj, sizeof o->obj, "%s", ob[0] ? ob : "/"); }
        http_log(c, "WinHttpOpenRequest", "connect=0x%08x %s \"%s\" flags=0x%08x -> %s 0x%08x",
                 hc, vb, ob, flags, h ? "TRUE" : "FALSE", h);
        *rp = h; return 1; }
    if (!strcmp(n, "WinHttpSendRequest")){
        /* (hRequest, lpszHeaders, dwHeadersLength, lpOptional, dwOptionalLength,
         *  dwTotalLength, dwContext) */
        uint32_t h = ARG(c, 0), hl = ARG(c, 2), ol = ARG(c, 4);
        int i = http_slot(h, HTTP_REQUEST);
        if (i < 0){ http_log(c, "WinHttpSendRequest", "request=0x%08x -> FALSE (stale handle)", h);
                    *rp = 0; return 1; }
        {   /* the body the guest passes becomes the POST body of the exchange */
            hx_obj *o = &g_http[i];
            if (hl && ARG(c, 1) && mem_is_committed(ARG(c, 1)) && hl < HX_HDR_MAX){
                size_t cp = hl < HX_HDR_MAX - 1 ? hl : HX_HDR_MAX - 1;
                memcpy(o->hdrs, g_mem + ARG(c, 1), cp); o->hdrs[cp] = 0; o->hdrs_len = cp; }
            if (ol && ARG(c, 3) && mem_is_committed(ARG(c, 3)) && ol < (1u << 20)){
                /* keep the body apart from the header block (see hx_obj): the
                 * blank line that ends the headers goes in hx_transfer, and the
                 * body follows it verbatim */
                free(o->body); o->body = malloc(ol);
                if (o->body){ memcpy(o->body, g_mem + ARG(c, 3), ol); o->body_len = ol; }
                { char cl[40]; int k = snprintf(cl, sizeof cl, "Content-Length: %u\r\n", ol);
                  if (o->hdrs_len + (size_t)k + 3 < HX_HDR_MAX){
                      memcpy(o->hdrs + o->hdrs_len, cl, (size_t)k);
                      o->hdrs_len += (size_t)k; o->hdrs[o->hdrs_len] = 0; } } } }
        { int ok = hx_transfer(i);
          http_log(c, "WinHttpSendRequest", "request=0x%08x headers=%u body=%u -> %s",
                   h, hl, ol, ok ? "TRUE" : "FALSE");
          *rp = ok ? 1u : 0u; }
        return 1; }
    if (!strcmp(n, "WinHttpAddRequestHeaders")){
        uint32_t h = ARG(c, 0), len = ARG(c, 2), mod = ARG(c, 3);
        int i = http_slot(h, HTTP_REQUEST);
        char b[120] = "";
        if (i >= 0 && len && ARG(c, 1) && mem_is_committed(ARG(c, 1))){
            hx_obj *o = &g_http[i];
            size_t cp = len < HX_HDR_MAX - o->hdrs_len - 3 ? len : HX_HDR_MAX - o->hdrs_len - 3;
            memcpy(o->hdrs + o->hdrs_len, g_mem + ARG(c, 1), cp);
            o->hdrs_len += cp;
            if (o->hdrs_len < 2 || o->hdrs[o->hdrs_len - 1] != '\n'){
                memcpy(o->hdrs + o->hdrs_len, "\r\n", 2); o->hdrs_len += 2; }
            o->hdrs[o->hdrs_len] = 0;
            snprintf(b, sizeof b, "%.60s", o->hdrs); }
        http_log(c, "WinHttpAddReqHeaders", "request=0x%08x mods=0x%08x \"%s\" -> %s",
                 h, mod, b, i >= 0 ? "TRUE" : "FALSE");
        *rp = i >= 0 ? 1u : 0u; return 1; }
    if (!strcmp(n, "WinHttpReceiveResponse")){
        uint32_t h = ARG(c, 0), res = ARG(c, 1);
        int i = http_slot(h, HTTP_REQUEST);
        int ok = i >= 0 && hx_transfer(i);
        http_log(c, "WinHttpReceiveResp", "request=0x%08x reserved=0x%08x -> %s",
                 h, res, ok ? "TRUE" : "FALSE");
        *rp = ok ? 1u : 0u; return 1; }
    if (!strcmp(n, "WinHttpReadData")){
        /* (hRequest, lpBuffer, dwNumberOfBytesToRead, lpdwNumberOfBytesRead) */
        uint32_t h = ARG(c, 0), buf = ARG(c, 1), want = ARG(c, 2), got = ARG(c, 3);
        int i = http_slot(h, HTTP_REQUEST);
        uint32_t n = 0;
        if (i >= 0){
            hx_obj *o = &g_http[i];
            size_t left = o->resp_len > o->body_pos ? o->resp_len - o->body_pos : 0;
            n = (uint32_t)(left < want ? left : want);
            if (n && buf && mem_is_committed(buf)){
                mem_commit(buf, n);
                memcpy(g_mem + buf, o->resp + o->body_pos, n);
                o->body_pos += n;
                /* Card t_b402c487: the nucleus authToken handler hands this
                 * buffer to TiXml as a C string, so whatever follows the body
                 * has to be a terminator.  On Windows the buffer is a fresh
                 * heap block (pages read as zero, so it works by luck); here it
                 * was left with the previous contents and the XML parse failed
                 * -> error 6001 -> "magma rejected request" -> Backend Error
                 * #1002.  Zero the rest of the requested window. */
                if (want > n && want <= 0x10000u){
                    uint32_t z = want - n;
                    { static int shown = 0;
                      if (getenv("NEXTBYTES") && shown++ < 4){
                          fprintf(stderr, "  [http] body ends at +%u; next 16 bytes before zeroing:", n);
                          for (uint32_t k = 0; k < 16u; k++)
                              fprintf(stderr, " %02x", mem_is_committed(buf+n+k) ? MR8(buf+n+k) : 0xff);
                          fprintf(stderr, "\n"); } }
                    mem_commit(buf + n, z);
                    memset(g_mem + buf + n, 0, z);
                }
            } else n = 0;
            if (got && mem_is_committed(got)){ mem_commit(got, 4); MR32(got) = n; } }
        g_http_bodies++;
        { extern uint32_t g_last_body_buf, g_last_body_len;
          if (n){ g_last_body_buf = buf; g_last_body_len = n; } }
        http_log(c, "WinHttpReadData", "request=0x%08x want=%u -> %s %u bytes",
                 h, want, i >= 0 ? "TRUE" : "FALSE", n);
        *rp = i >= 0 ? 1u : 0u; return 1; }
    if (!strcmp(n, "WinHttpSetTimeouts")){
        /* measured R31: the front end calls SetTimeouts on the REQUEST handle,
         * not the session (Windows accepts all three levels).  Answering FALSE
         * here made it drop the request and re-open a new one forever. */
        uint32_t h = ARG(c, 0);
        int ok = http_slot(h, 0) >= 0;
        http_log(c, "WinHttpSetTimeouts", "h=0x%08x resolve=%u connect=%u send=%u recv=%u -> %s",
                 h, ARG(c,1), ARG(c,2), ARG(c,3), ARG(c,4), ok ? "TRUE" : "FALSE");
        *rp = ok ? 1u : 0u; return 1; }
    if (!strcmp(n, "WinHttpSetOption")){
        uint32_t h = ARG(c, 0), opt = ARG(c, 1), pb = ARG(c, 2), len = ARG(c, 3);
        int ok = http_slot(h, 0) >= 0;
        http_log(c, "WinHttpSetOption", "h=0x%08x option=0x%08x buf=0x%08x len=%u%s -> %s",
                 h, opt, pb, len, (pb && len && mem_is_committed(pb) && len <= 8) ? "" : "", ok ? "TRUE" : "FALSE");
        *rp = ok ? 1u : 0u; return 1; }
    if (!strcmp(n, "WinHttpCloseHandle")){
        uint32_t h = ARG(c, 0);
        int i = http_slot(h, 0);
        if (i >= 0){ free(g_http[i].resp); memset(&g_http[i], 0, sizeof g_http[i]); }
        http_log(c, "WinHttpCloseHandle", "h=0x%08x -> %s", h, i >= 0 ? "TRUE" : "FALSE");
        *rp = i >= 0 ? 1u : 0u; return 1; }
    if (!strcmp(n, "WinHttpCrackUrl")){
        /* (pwszUrl, dwUrlLength, dwFlags, lpUrlComponents).  The app calls it
         * with dwUrlLength=0 (NUL-terminated).  This is the call that stopped
         * the front end (R31: "https://127.0.0.1/nucleus/authToken -> FALSE"):
         * it now splits the URL and fills URL_COMPONENTS (60 bytes on x86, in
         * the guest's own layout) with wide strings the guest can read. */
        uint32_t u = ARG(c, 0), flags = ARG(c, 2), comp = ARG(c, 3);
        char b[400] = "";                               /* LPCWSTR */
        http_w2a(u, b, sizeof b);
        struct hx_url url; memset(&url, 0, sizeof url);
        int ok = b[0] && hx_parse_url(b, &url);
        if (ok && comp && mem_is_committed(comp)){
            mem_commit(comp, 60);
            MR32(comp + 0) = 60;                        /* dwStructSize */
            HX_COMP(comp, 4, 8, url.scheme);
            MR32(comp + 12) = !strcmp(url.scheme, "https") ? 2u : 1u;  /* nScheme */
            HX_COMP(comp, 16, 20, url.host);
            MR32(comp + 24) = url.port ? url.port : (!strcmp(url.scheme, "https") ? 443u : 80u);
            HX_COMP(comp, 28, 32, "");                  /* lpszUserName */
            HX_COMP(comp, 36, 40, "");                  /* lpszPassword */
            HX_COMP(comp, 44, 48, url.path);
            HX_COMP(comp, 52, 56, "");                  /* lpszExtraInfo */
        }
        http_log(c, "WinHttpCrackUrl", "\"%s\" flags=0x%08x -> %s host=%s port=%u path=%s",
                 b, flags, ok ? "TRUE" : "FALSE", url.host,
                 url.port ? url.port : (!strcmp(url.scheme, "https") ? 443u : 80u), url.path);
        *rp = ok ? 1u : 0u; return 1; }
    return 0;
}

/* HTTPSELFTEST=1: the whole session flow through the same handlers, with the
 * pop counts READ FROM THE IMPORT TABLE.  It catches a wrong nargs (which would
 * drift the guest frame) and a handle that the next call does not accept. */
static int http_nargs_of(const char *n){
    for (uint32_t i = 0; i < g_nimps; i++)
        if (!strcasecmp(g_imps[i].dll, "WINHTTP.dll") && !strcmp(g_imps[i].name, n))
            return (int)g_imps[i].nargs;
    return -1;
}
/* Call one WinHTTP handler exactly as the dispatcher would: args at c->esp
 * (arg0 first, the return address already consumed) and, afterwards, the
 * __stdcall cleanup of 4*nargs taken from the TABLE.  Returns eax, and leaves
 * *pop the byte count the dispatcher would have added. */
static uint32_t http_sel_call(CPU *c, uint32_t sp, const char *n, const uint32_t *a, int na, int *pop){
    int tn = http_nargs_of(n);
    memcpy(g_mem + sp, a, sizeof(uint32_t) * (size_t)na);
    c->esp = sp;
    if (!http_call(c, n, &c->eax)) c->eax = 0xDEADBEEFu;   /* handler did not answer */
    *pop = tn >= 0 ? 4 * tn : -1;
    c->esp = sp + (uint32_t)(*pop > 0 ? *pop : 0);
    return c->eax;
}
static int http_selftest(CPU *c){
    int fails = 0;
    uint32_t base = 0x0F412000u, sp = base + 0x800u;
    mem_commit(base, 0x2000); memset(g_mem + base, 0, 0x2000);
    uint32_t save = c->esp;
    static const struct { const char *n; int a; } want[] = {
        {"WinHttpOpen",5},{"WinHttpConnect",4},{"WinHttpSetTimeouts",5},
        {"WinHttpOpenRequest",7},{"WinHttpSendRequest",7},
        {"WinHttpAddRequestHeaders",4},{"WinHttpReceiveResponse",2},
        {"WinHttpReadData",4},{"WinHttpSetOption",4},
        {"WinHttpCrackUrl",4},{"WinHttpCloseHandle",1} };
    for (unsigned k = 0; k < sizeof want / sizeof want[0]; k++){
        int a = http_nargs_of(want[k].n);
        int ok = a == want[k].a; fails += !ok;
        fprintf(stderr, "[httpsel] table %-22.22s nargs=%d (want %d)  %s\n",
                want[k].n, a, want[k].a, ok ? "OK" : "FAIL"); }
    /* wide strings for the agent / url / verb */
    uint32_t agent = base + 0x400u, url = base + 0x440u, verb = base + 0x760u, obj = base + 0x780u;
    const char *as = "BFH", *us = "https://127.0.0.1/nucleus/authToken", *vs = "GET";
    for (int i = 0; as[i]; i++) MR16(agent + 2u*(uint32_t)i) = (uint16_t)as[i];
    for (int i = 0; us[i]; i++) MR16(url + 2u*(uint32_t)i) = (uint16_t)us[i];
    for (int i = 0; vs[i]; i++) MR16(verb + 2u*(uint32_t)i) = (uint16_t)vs[i];
    uint32_t comp = base + 0x300u, got = base + 0x500u, buf = base + 0x600u;
    int pop = 0;
    uint32_t a[8]; memset(a, 0, sizeof a);
    a[0] = agent; a[4] = 0;
    uint32_t hses = http_sel_call(c, sp, "WinHttpOpen", a, 5, &pop);
    int ok = hses && pop == 20; fails += !ok;
    fprintf(stderr, "[httpsel] WinHttpOpen -> hSession=0x%08x esp+=%d  %s\n", hses, pop, ok ? "OK" : "FAIL");
    /* the cracked URL: scheme/host/port/path must land in the guest's struct */
    memset(a, 0, sizeof a); a[0] = url; a[3] = comp;
    uint32_t rck = http_sel_call(c, sp, "WinHttpCrackUrl", a, 4, &pop);
    char chost[64] = ""; { uint32_t p = MR32(comp + 16);
        for (int i = 0; i < 63 && mem_is_committed(p + 2u*(uint32_t)i); i++){
            uint32_t w = MR16(p + 2u*(uint32_t)i); if (!w) break; chost[i] = (char)w; chost[i+1] = 0; } }
    ok = rck == 1 && pop == 16 && MR32(comp + 24) == 443u && !strcmp(chost, "127.0.0.1")
         && MR32(comp + 12) == 2u;
    fails += !ok;
    fprintf(stderr, "[httpsel] WinHttpCrackUrl -> %u host=\"%s\" port=%u scheme=%u esp+=%d  %s\n",
            rck, chost, MR32(comp + 24), MR32(comp + 12), pop, ok ? "OK" : "FAIL");
    memset(a, 0, sizeof a); a[0] = hses; a[1] = MR32(comp + 16); a[2] = MR32(comp + 24);
    uint32_t hcon = http_sel_call(c, sp, "WinHttpConnect", a, 4, &pop);
    ok = hcon && pop == 16; fails += !ok;
    fprintf(stderr, "[httpsel] WinHttpConnect -> hConnect=0x%08x esp+=%d  %s\n", hcon, pop, ok ? "OK" : "FAIL");
    memset(a, 0, sizeof a); a[0] = hcon; a[1] = verb; a[2] = MR32(comp + 44);
    uint32_t hreq = http_sel_call(c, sp, "WinHttpOpenRequest", a, 7, &pop);
    ok = hreq && pop == 28; fails += !ok;
    fprintf(stderr, "[httpsel] WinHttpOpenRequest -> hRequest=0x%08x esp+=%d  %s\n", hreq, pop, ok ? "OK" : "FAIL");
    { int p1 = 0, p2 = 0; char body[600] = ""; size_t bl = 0; uint32_t total = 0;
      memset(a, 0, sizeof a); a[0] = hreq;
      uint32_t r1 = http_sel_call(c, sp, "WinHttpSendRequest", a, 7, &p1);
      uint32_t r2 = http_sel_call(c, sp, "WinHttpReceiveResponse", a, 2, &p2);
      uint32_t r3 = r1;
      for (int k = 0; k < 8 && r3 == 1; k++){
          int p3 = 0; memset(a, 0, sizeof a); a[0] = hreq; a[1] = buf; a[2] = 200u; a[3] = got;
          r3 = http_sel_call(c, sp, "WinHttpReadData", a, 4, &p3);
          uint32_t n = MR32(got);
          if (!n) break;
          p3 = 0; total += n;
          if (bl + n < sizeof body){ memcpy(body + bl, g_mem + buf, n); bl += n; body[bl] = 0; } }
      /* the local Magma backend answers <success><token .../></success> */
      int real = bl > 20 && strstr(body, "<success>") && strstr(body, "token");
      ok = r1 == 1 && r2 == 1 && r3 == 1 && p1 == 28 && p2 == 8 && real;
      fails += !ok;
      fprintf(stderr, "[httpsel] GET /nucleus/authToken -> %u/%u/%u total=%u body=%.60s  %s\n",
              r1, r2, r3, total, body, ok ? "OK" : "FAIL (backend not answering?)"); }
    {   /* bogus handle must fail everywhere */
      int p1 = 0, p2 = 0;
      memset(a, 0, sizeof a); a[0] = 0x11111111u;
      uint32_t r1 = http_sel_call(c, sp, "WinHttpSendRequest", a, 7, &p1);
      uint32_t r2 = http_sel_call(c, sp, "WinHttpCloseHandle", a, 1, &p2);
      ok = r1 == 0 && r2 == 0 && p1 == 28 && p2 == 4; fails += !ok;
      fprintf(stderr, "[httpsel] bogus handle -> Send=%u Close=%u  %s\n", r1, r2, ok ? "OK" : "FAIL"); }
    {   /* close the real chain: every close must answer TRUE once */
      int p1 = 0, p2 = 0, p3 = 0;
      memset(a, 0, sizeof a); a[0] = hreq;
      uint32_t r1 = http_sel_call(c, sp, "WinHttpCloseHandle", a, 1, &p1);
      memset(a, 0, sizeof a); a[0] = hcon;
      uint32_t r2 = http_sel_call(c, sp, "WinHttpCloseHandle", a, 1, &p2);
      memset(a, 0, sizeof a); a[0] = hses;
      uint32_t r3 = http_sel_call(c, sp, "WinHttpCloseHandle", a, 1, &p3);
      ok = r1 == 1 && r2 == 1 && r3 == 1; fails += !ok;
      fprintf(stderr, "[httpsel] Close request/connect/session -> %u/%u/%u  %s\n", r1, r2, r3, ok ? "OK" : "FAIL"); }
    c->esp = save;
    for (int i = 0; i < HTTP_H_MAX; i++) g_http[i].used = 0;
    g_http_calls = 0; g_http_bodies = 0;
    fprintf(stderr, "[httpsel] WINHTTP: %s (%d failures)\n", fails ? "FAIL" : "PASS", fails);
    return fails;
}

/* (card t_97049c84) AS FORMAS MANIPULADORAS de stream
 * (`??5?$basic_istream...@P6AAAV01@AAV01@@Z@Z` / `??6?$basic_ostream...`, i.e.
 * `ss >> std::ws`, `os << std::endl` com um MANIPULADOR) sao __thiscall com
 * UM argumento de 4 bytes e terminam em `ret 4`; a tabela gerada
 * (msvcp_args.h) traz **nargs=0** para todas elas, entao cada chamada deixava
 * 4 bytes de argumento na pilha do chamador.
 *
 * Consequencia medida (R364A): o splitter de argumentos do Console (0x809514)
 * faz `*is >> std::ws` por argumento; o vazamento desalinha a pilha dele e o
 * epilogo compartilhado __EH_epilog3 (0x8adfff, `pop ecx; pop edi; pop edi;
 * pop esi; pop ebx`) restaura edi/esi/ebx dos slots errados -- o `esi` do
 * CHAMADOR (que e' o Console, 0x011dbd10) voltava 0xa298633c e o `ebx` (o
 * ponteiro do token) voltava o endereco de outra string.  Com esi/ebx
 * perdidos, a checagem `token[dot] == '.'` (0x80b0ad) lia lixo e a linha
 * morria em "Wrong syntax!" -- TODO `ObjectTemplate.create` do jogo.
 */
static uint32_t imp_nargs_fix(const char *n, const ImpEnt *e){
    uint32_t na = e->nargs;
    if ((!strncmp(n, "??5?$basic_istream", 18) || !strncmp(n, "??6?$basic_ostream", 18))
        && strstr(n, "@P6AAAV"))
        na = 1;                       /* ret 4: o callee limpa o argumento */
    /* (card t_7ed88b2a) gen/rdx/impargs.c says 7 for MSVCR90!wcstombs_s, whose
     * real signature has five parameters (pReturnValue, mbstr, sizeInBytes,
     * wcstr, count) and is __cdecl: the lifted call site pops the 20 bytes
     * itself.  Popping 28 here drains 8 bytes of the caller's frame per call --
     * the same drift that turned the level path into a fault storm when
     * SystemTimeToTzSpecificLocalTime was served with nargs=0. */
    if (!strcmp(n, "wcstombs_s"))
        na = 0;
    return na;
}
/* Every MSVC function preserves ebx/esi/edi.  An import handler that leaves
 * one of them changed silently corrupts its caller's frame -- measured: the
 * `this` of the ModInfo scan (edi) turned into a pointer into .rdata across a
 * std::string call, and the mod list's vector became 0x00d52dc8 (the "mod.desc"
 * literal) so push_back asked for 1.65 GB.  The three registers are restored
 * after EVERY MSVCP call; HLEGUARD=1 names the handler that broke them. */
static int msvcp_guarded(CPU *c, const char *n){
    uint32_t se = c->esi, sb = c->ebx, sd = c->edi;
    int ok = msvcp90_call(c, n);
    if (c->esi != se || c->ebx != sb || c->edi != sd){
        static int on = -1;
        if (on < 0) on = getenv("HLEGUARD") ? 1 : 0;
        if (on) fprintf(stderr, "[hle-reg] %-.40s changed esi %08x->%08x ebx %08x->%08x edi %08x->%08x\n",
                        n, se, c->esi, sb, c->ebx, sd, c->edi);
        c->esi = se; c->ebx = sb; c->edi = sd;
    }
    return ok;
}
/* ---- d3dx9_29 matrix family (card t_95e3ff80) ---------------------------
 *
 * D3DXMATRIX is 16 floats, ROW-major, and the result pointer is the FIRST
 * __stdcall argument (d3dx9 also returns it in eax).  RendDX9.dll calls these
 * through d3dx9_29's import table -- 0x7018ae1d is D3DXMatrixMultiply -- and
 * while they were UNIMPLEMENTED every matrix the front end built kept
 * whatever the caller's stack happened to hold: the projection and the
 * world/view stack never existed, so SetTransform was fed zeros and the menu
 * renderer submitted no geometry (Draw and SetTexture counts 0 in the boot log).
 * The whole family is the same block of arithmetic, so it goes in together;
 * `r` is the out pointer for every one of them (Inverse returns NULL when the
 * matrix is singular, like the real D3DX).
 */
static inline float dxm_f(uint32_t u){ float f; memcpy(&f, &u, 4); return f; }
static void dxm_get(float *M, uint32_t p){
    uint32_t u[16]; memcpy(u, g_mem + p, 64);
    for (int k = 0; k < 16; k++) memcpy(&M[k], &u[k], 4);
}
static void dxm_put(uint32_t p, const float *M){
    mem_commit(p, 64);
    for (int k = 0; k < 16; k++){ uint32_t u; memcpy(&u, &M[k], 4); MR32(p + 4u*(uint32_t)k) = u; }
}
static void dxm_ident(float *M){ memset(M, 0, 64); M[0] = M[5] = M[10] = M[15] = 1.0f; }
/* out = a * b, each output element accumulated in double and rounded once
 * (the x87 D3DX does the same: the product of two floats is exact, the sum of
 * four is not, so the intermediate precision is visible in the result). */
static void dxm_mulm(float *R, const float *A, const float *B){
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++){
            double p0 = (double)A[i*4+0] * (double)B[0*4+j];
            double p1 = (double)A[i*4+1] * (double)B[1*4+j];
            double p2 = (double)A[i*4+2] * (double)B[2*4+j];
            double p3 = (double)A[i*4+3] * (double)B[3*4+j];
            R[i*4+j] = (float)((p2 + p0) + (p1 + p3));
        }
}
static int dxm_is(const char *n){
    return !strcmp(n, "D3DXMatrixMultiply") || !strcmp(n, "D3DXMatrixIdentity")
        || !strcmp(n, "D3DXMatrixTranspose") || !strcmp(n, "D3DXMatrixTranslation")
        || !strcmp(n, "D3DXMatrixScaling")   || !strcmp(n, "D3DXMatrixRotationX")
        || !strcmp(n, "D3DXMatrixRotationY") || !strcmp(n, "D3DXMatrixRotationZ")
        || !strcmp(n, "D3DXMatrixPerspectiveFovLH") || !strcmp(n, "D3DXMatrixPerspectiveLH")
        || !strcmp(n, "D3DXMatrixOrthoLH")   || !strcmp(n, "D3DXMatrixOrthoOffCenterLH")
        || !strcmp(n, "D3DXMatrixLookAtLH")  || !strcmp(n, "D3DXMatrixInverse");
}
static uint32_t dxm_hle(CPU *c, const char *n){
    uint32_t out = ARG(c, 0);
    float A[16], B[16], R[16];
    { static unsigned nlog = 0;
      if (!strcmp(n, "D3DXMatrixMultiply") && nlog < 6 && out && mem_is_committed(out)){
          nlog++;
          fprintf(stderr, "[d3dx] D3DXMatrixMultiply(out=0x%08x, a=0x%08x, b=0x%08x)"
                          " from 0x%08x\n", out, ARG(c,1), ARG(c,2), c->eip); } }
    if (!out || !mem_is_committed(out) || !mem_is_committed(out + 0x3cu)) return out;
    if (!strcmp(n, "D3DXMatrixIdentity")){ dxm_ident(R); dxm_put(out, R); return out; }
    if (!strcmp(n, "D3DXMatrixTranspose")){
        uint32_t m = ARG(c, 1);
        if (!m || !mem_is_committed(m + 0x3cu)) return out;
        dxm_get(A, m);
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) R[i*4+j] = A[j*4+i];
        dxm_put(out, R); return out; }
    if (!strcmp(n, "D3DXMatrixMultiply")){
        uint32_t a = ARG(c, 1), b = ARG(c, 2);
        if (!a || !b || !mem_is_committed(a + 0x3cu) || !mem_is_committed(b + 0x3cu)) return out;
        dxm_get(A, a); dxm_get(B, b);            /* both read before the store:
                                                    out may alias a or b */
        dxm_mulm(R, A, B); dxm_put(out, R); return out; }
    dxm_ident(R);
    if (!strcmp(n, "D3DXMatrixTranslation")){
        R[12] = dxm_f(ARG(c,1)); R[13] = dxm_f(ARG(c,2)); R[14] = dxm_f(ARG(c,3)); }
    else if (!strcmp(n, "D3DXMatrixScaling")){
        R[0] = dxm_f(ARG(c,1)); R[5] = dxm_f(ARG(c,2)); R[10] = dxm_f(ARG(c,3)); }
    else if (!strcmp(n, "D3DXMatrixRotationX")){
        float a = dxm_f(ARG(c,1)), s = sinf(a), co = cosf(a);
        R[5] = co; R[6] = s; R[9] = -s; R[10] = co; }
    else if (!strcmp(n, "D3DXMatrixRotationY")){
        float a = dxm_f(ARG(c,1)), s = sinf(a), co = cosf(a);
        R[0] = co; R[2] = -s; R[8] = s; R[10] = co; }
    else if (!strcmp(n, "D3DXMatrixRotationZ")){
        float a = dxm_f(ARG(c,1)), s = sinf(a), co = cosf(a);
        R[0] = co; R[1] = s; R[4] = -s; R[5] = co; }
    else if (!strcmp(n, "D3DXMatrixPerspectiveFovLH")){
        /* (fovy, aspect, zn, zf): h = cot(fovy/2), w = h/aspect */
        float fovy = dxm_f(ARG(c,1)), aspect = dxm_f(ARG(c,2));
        float zn = dxm_f(ARG(c,3)), zf = dxm_f(ARG(c,4));
        float hh = 1.0f / tanf(fovy * 0.5f), ww = hh / aspect;
        memset(R, 0, 64);
        R[0] = ww; R[5] = hh; R[10] = zf / (zf - zn); R[11] = 1.0f;
        R[14] = -zn * zf / (zf - zn); }
    else if (!strcmp(n, "D3DXMatrixOrthoLH")){
        float w = dxm_f(ARG(c,1)), h = dxm_f(ARG(c,2));
        float zn = dxm_f(ARG(c,3)), zf = dxm_f(ARG(c,4));
        memset(R, 0, 64);
        R[0] = 2.0f / w; R[5] = 2.0f / h; R[10] = 1.0f / (zf - zn);
        R[12] = R[13] = -0.0f; R[14] = -zn / (zf - zn); R[15] = 1.0f; }
    else if (!strcmp(n, "D3DXMatrixOrthoOffCenterLH")){
        float l = dxm_f(ARG(c,1)), rr = dxm_f(ARG(c,2)), bb = dxm_f(ARG(c,3));
        float t = dxm_f(ARG(c,4)), zn = dxm_f(ARG(c,5)), zf = dxm_f(ARG(c,6));
        memset(R, 0, 64);
        R[0] = 2.0f / (rr - l); R[5] = 2.0f / (t - bb); R[10] = 1.0f / (zf - zn);
        R[12] = (l + rr) / (l - rr); R[13] = (t + bb) / (bb - t);
        R[14] = zn / (zn - zf); R[15] = 1.0f; }
    else if (!strcmp(n, "D3DXMatrixLookAtLH")){
        uint32_t pe = ARG(c,1), pa = ARG(c,2), pu = ARG(c,3);
        if (!pe || !pa || !pu || !mem_is_committed(pe+11) || !mem_is_committed(pa+11)
            || !mem_is_committed(pu+11)) return out;
        float eye[3], at[3], up[3];
        for (int k = 0; k < 3; k++){
            memcpy(&eye[k], g_mem + pe + 4u*(uint32_t)k, 4);
            memcpy(&at[k],  g_mem + pa + 4u*(uint32_t)k, 4);
            memcpy(&up[k],  g_mem + pu + 4u*(uint32_t)k, 4); }
        float z[3] = { at[0]-eye[0], at[1]-eye[1], at[2]-eye[2] };
        float zn = sqrtf(z[0]*z[0] + z[1]*z[1] + z[2]*z[2]);
        if (zn == 0.0f) return 0;
        for (int k = 0; k < 3; k++) z[k] /= zn;
        float x[3] = { up[1]*z[2] - up[2]*z[1], up[2]*z[0] - up[0]*z[2], up[0]*z[1] - up[1]*z[0] };
        float xn = sqrtf(x[0]*x[0] + x[1]*x[1] + x[2]*x[2]);
        if (xn == 0.0f) return 0;
        for (int k = 0; k < 3; k++) x[k] /= xn;
        float y[3] = { z[1]*x[2] - z[2]*x[1], z[2]*x[0] - z[0]*x[2], z[0]*x[1] - z[1]*x[0] };
        memset(R, 0, 64);
        R[0] = x[0]; R[1] = y[0]; R[2] = z[0];
        R[4] = x[1]; R[5] = y[1]; R[6] = z[1];
        R[8] = x[2]; R[9] = y[2]; R[10] = z[2];
        R[12] = -(x[0]*eye[0] + x[1]*eye[1] + x[2]*eye[2]);
        R[13] = -(y[0]*eye[0] + y[1]*eye[1] + y[2]*eye[2]);
        R[14] = -(z[0]*eye[0] + z[1]*eye[1] + z[2]*eye[2]);
        R[15] = 1.0f; }
    else if (!strcmp(n, "D3DXMatrixInverse")){
        /* (out, pDeterminant, m): Gauss-Jordan on the augmented 4x8. */
        uint32_t pdet = ARG(c,1), m = ARG(c,2);
        if (!m || !mem_is_committed(m + 0x3cu)) return 0;
        dxm_get(A, m);
        double a[4][8];
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 8; j++)
                a[i][j] = (j < 4) ? (double)A[i*4+j] : (i == j-4 ? 1.0 : 0.0);
        double det = 1.0;
        for (int col = 0; col < 4; col++){
            int piv = col;
            for (int i = col+1; i < 4; i++)
                if (fabs(a[i][col]) > fabs(a[piv][col])) piv = i;
            if (fabs(a[piv][col]) < 1e-12){ 
                if (pdet){ mem_commit(pdet,4); { uint32_t z = 0; memcpy(&z, &(float){0.0f}, 4); MR32(pdet) = z; } }
                return 0; }
            if (piv != col){ for (int j = 0; j < 8; j++){ double t = a[col][j]; a[col][j] = a[piv][j]; a[piv][j] = t; } det = -det; }
            double d = a[col][col]; det *= d;
            for (int j = 0; j < 8; j++) a[col][j] /= d;
            for (int i = 0; i < 4; i++){
                if (i == col) continue;
                double f = a[i][col];
                if (f == 0.0) continue;
                for (int j = 0; j < 8; j++) a[i][j] -= f * a[col][j]; } }
        for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) R[i*4+j] = (float)a[i][j+4];
        if (pdet){ mem_commit(pdet,4); float d = (float)det; uint32_t u; memcpy(&u, &d, 4); MR32(pdet) = u; }
        dxm_put(out, R); return out; }
    dxm_put(out, R);
    return out;
}

/* ---- MSVCRT qsort / qsort_s --------------------------------------------
 *
 * SwiffPlayer.dll sorts a list at 0x7059baf3 through MSVCR90!qsort, and the
 * comparator is GUEST code: every comparison is a dispatched guest call, the
 * same mechanic _initterm uses.  Two things make this safe:
 *   - call_guest saves the WHOLE CPU and restores it, so a comparison cannot
 *     leak a clobbered register (or esp) into the C frame that is sorting --
 *     the genexec-bail lesson: esp alone is not enough.
 *   - the elements live contiguously inside g_mem, so the array handed to
 *     libc's qsort IS the guest buffer: no copy, and the comparator's writes
 *     are visible (the guest comparator may compare-then-swap).
 * Nesting is supported with a small context stack (a comparator that sorts).
 */
#define QS_NEST 8
static struct { CPU *c; uint32_t fn, ctx; int nargs; } g_qs_s[QS_NEST];
static int g_qs_d = 0;
static unsigned long long g_qs_calls = 0, g_qs_cmp = 0;
static int qs_thunk(const void *a, const void *b){
    int d = g_qs_d - 1;
    if (d < 0) return 0;
    uint32_t pa = (uint32_t)((const uint8_t *)a - (const uint8_t *)g_mem);
    uint32_t pb = (uint32_t)((const uint8_t *)b - (const uint8_t *)g_mem);
    uint32_t args[3]; int na = 0;
    if (g_qs_s[d].nargs == 3) args[na++] = g_qs_s[d].ctx;
    args[na++] = pa; args[na++] = pb;
    g_qs_cmp++;
    return (int)call_guest(g_qs_s[d].c, g_qs_s[d].fn, na, args);
}
static uint32_t qsort_hle(CPU *c, int cs){
    uint32_t base = ARG(c,0), num = ARG(c,1), wid = ARG(c,2), fn = ARG(c,3);
    uint32_t ctx = cs ? ARG(c,4) : 0;
    uint64_t bytes = (uint64_t)num * (uint64_t)wid;
    if (!fn || !wid || num < 2u || num > 0x2000000u || bytes > 0x4000000u) return 0;
    if (!base || !mem_is_committed(base) || !mem_is_committed(base + (uint32_t)bytes - 1u)) return 0;
    if (g_qs_d >= QS_NEST) return 0;
    g_qs_s[g_qs_d].c = c; g_qs_s[g_qs_d].fn = fn; g_qs_s[g_qs_d].ctx = ctx;
    g_qs_s[g_qs_d].nargs = cs ? 3 : 2;
    g_qs_d++; g_qs_calls++;
    unsigned long long before = g_qs_cmp;
    qsort(g_mem + base, (size_t)num, (size_t)wid, qs_thunk);
    g_qs_d--;
    if (g_qs_calls <= 4)
        fprintf(stderr, "[msvcrt] %s(base=0x%08x, n=%u, size=%u, compar=0x%08x) -> sorted,"
                        " %llu guest comparisons\n", cs ? "qsort_s" : "qsort",
                base, num, wid, fn, g_qs_cmp - before);
    return 0;
}

/* ---- image header sniffing for the D3DX texture-info/creation family ------
 * One parser for both imports: D3DXGetImageInfoFromFileInMemory asks what the
 * blob is, D3DXCreateTextureFromFileInMemory then builds the texture the same
 * header describes.  Formats measured in the mod: DDS (1192), TGA (688), PNG
 * (484, the Flash menu panels), JPEG.  Anything else fails with
 * D3DXERR_INVALIDDATA instead of inventing a size.
 * out = { width, height, depth, mips, format, file-format }. */
static int d3dx_img_info(uint32_t src, uint32_t len, uint32_t out[6]){
    uint32_t w = 0, h = 0, depth = 0, mips = 1, fmt = 0, iff = 0xffffffffu;
    /* Only the HEADER has to be committed, never the whole blob: the 1 MB DDS
     * of the menu minimap (map_CombatArea32.dds) is served with its last page
     * not present, and a `mem_is_committed(src + len - 1)` guard rejected it. */
    if (src && len >= 0x12u && mem_is_committed(src) && mem_is_committed(src + 0x11u)){
        if (len >= 0x80u && MR32(src) == 0x20534444u /* "DDS " */
            && mem_is_committed(src + 0x6cu)){
            /* DDS_HEADER starts at +4: dwHeight +0x0c, dwWidth +0x10,
             * dwDepth +0x18, dwMipMapCount +0x1c; DDS_PIXELFORMAT at
             * +0x4c: dwSize, dwFlags, dwFourCC +0x54, dwRGBBitCount +0x58,
             * masks +0x5c..+0x68. */
            h = MR32(src + 0x0cu); w = MR32(src + 0x10u);
            depth = MR32(src + 0x18u); mips = MR32(src + 0x1cu);
            if (!depth || depth == 0xffffffffu) depth = 0;
            if (!mips || mips == 0xffffffffu) mips = 1;
            { uint32_t fourcc = MR32(src + 0x54u), bits = MR32(src + 0x58u);
              uint32_t rm = MR32(src + 0x5cu), am = MR32(src + 0x68u);
              if (fourcc) fmt = fourcc;              /* DXT1/3/5 == its own fourcc */
              else if (bits == 32u) fmt = (rm == 0xffu) ? 50u        /* L8        */
                                        : am ? 21u                  /* A8R8G8B8  */
                                             : 22u;                 /* X8R8G8B8  */
              else if (bits == 24u) fmt = 20u;                        /* R8G8B8    */
              else if (bits == 16u) fmt = (rm == 0xf800u) ? 23u      /* R5G6B5    */
                                        : (rm == 0xf00u)  ? 26u     /* A4R4G4B4  */
                                                          : 25u;   /* A1R5G5B5  */
              else if (bits == 8u)  fmt = 50u; }
            iff = 4u; }                                  /* D3DXIFF_DDS */
        else if ((MR8(src + 2u) == 2u || MR8(src + 2u) == 10u) && MR8(src + 0u) == 0u){
            w = MR16(src + 0x0cu); h = MR16(src + 0x0eu);
            { uint32_t bits = MR8(src + 0x10u);
              fmt = (bits == 32u) ? 21u : (bits == 24u) ? 20u
                  : (bits == 16u) ? 23u : 50u; }
            iff = 2u; }                                  /* D3DXIFF_TGA */
        /* PNG: the Flash menu (SwiffPlayer) hands its panel art through here --
         * 484 .png under Menu/External/FlashMenu/images, and the two blobs that
         * used to fail (4461 = 01_fgTabWide.png, 85955 = 08_bgPopup_blue.png)
         * are exactly those.  Layout: signature 8 bytes, then IHDR length (BE)
         * + "IHDR", width/height big-endian at +16/+20, bit depth +24, colour
         * type +25. */
        else if (len >= 0x24u && MR32(src) == 0x474E5089u       /* \x89PNG */
                 && MR32(src + 4u) == 0x0A1A0A0Du
                 && MR32(src + 12u) == 0x52444849u){            /* IHDR */
            uint32_t wb = MR32(src + 0x10u), hb = MR32(src + 0x14u);
            w = (wb >> 24) | ((wb >> 8) & 0xff00u) | ((wb << 8) & 0xff0000u) | (wb << 24);
            h = (hb >> 24) | ((hb >> 8) & 0xff00u) | ((hb << 8) & 0xff0000u) | (hb << 24);
            { uint32_t bd = MR8(src + 0x18u), ct = MR8(src + 0x19u);
              switch (ct){
              case 6u: fmt = 21u; break;      /* RGBA   -> A8R8G8B8 */
              case 2u: fmt = (bd == 16u) ? 23u : 22u; break;  /* RGB -> X8R8G8B8 / R5G6B5 */
              case 4u: fmt = 51u; break;      /* grey+A -> A8L8      */
              case 3u: fmt = 21u; break;      /* palette: D3DX expands to 32-bit */
              default: fmt = 50u; break; } }  /* grey   -> L8        */
            iff = 3u; }                                  /* D3DXIFF_PNG */
        /* JPEG: 0xFFD8FFE0/JFIF.  Walk the markers to the first SOFn frame
         * header: precision +4, height (BE) +5, width (BE) +7, components +9. */
        else if (MR8(src) == 0xFFu && MR8(src + 1u) == 0xD8u && MR8(src + 2u) == 0xFFu){
            uint32_t pos = 2u, guard = 0;
            while (pos + 9u < len && guard++ < 4096u){
                if (!mem_is_committed(src + pos) || !mem_is_committed(src + pos + 8u)) break;
                if (MR8(src + pos) != 0xFFu){ pos++; continue; }
                { uint32_t mk = MR8(src + pos + 1u);
                  if (mk == 0xD8u || mk == 0xD9u || mk == 0x01u || (mk >= 0xD0u && mk <= 0xD7u)){
                      pos += 2u; continue; }
                  { uint32_t sl = ((uint32_t)MR8(src + pos + 2u) << 8) | MR8(src + pos + 3u);
                    if (mk >= 0xC0u && mk <= 0xCFu && mk != 0xC4u && mk != 0xC8u && mk != 0xCCu){
                        h = ((uint32_t)MR8(src + pos + 5u) << 8) | MR8(src + pos + 6u);
                        w = ((uint32_t)MR8(src + pos + 7u) << 8) | MR8(src + pos + 8u);
                        fmt = (MR8(src + pos + 9u) == 1u) ? 50u : 22u;   /* grey / no alpha */
                        iff = 1u;                                        /* D3DXIFF_JPG */
                        break; }
                    if (sl < 2u) break;
                    pos += 2u + sl; } } }
        }
    }
    if (iff == 0xffffffffu || !w || !h) return 0;
    out[0] = w; out[1] = h; out[2] = depth; out[3] = mips; out[4] = fmt; out[5] = iff;
    return 1;
}
static const char *d3dx_iff_name(uint32_t iff){
    return iff == 4u ? "dds" : iff == 3u ? "png" : iff == 2u ? "tga"
         : iff == 1u ? "jpg" : "?";
}


/* ---- argument count from an MSVC (VC8/VC9) mangled C++ name -------------
 * The generated import tables (gen/<module>/impargs.c) get their counts from
 * argcount.py, which reads the ILT and cannot decode a C++ mangled name, so it
 * guesses -- and the four tables disagree with each other for the SAME import
 * (measured: `??4?$basic_string@GU...@PBG@Z` is 2 in renddx9's table and 1 in
 * swiffplayer's).  win32_call pops 4*nargs after every import, so a wrong count
 * shifts the caller's frame on every call: the /GS epilogue then restores a
 * callee-saved register from the wrong slot.  That is how ebx came back as
 * 0x7037c240 (the vbptr of a local difstream, card t_f09a6e95) and, one wall
 * later, how SwiffPlayer's text layout lost its stack (esp -> heap) after
 * RendDX9 called `??4?$basic_string@GU...@PBG@Z` (a thiscall with ONE argument
 * that the table said was 2).
 *
 * The ABI is fully described by the mangling, so the count is derived from it:
 *   ?name@Class@@QAEAAV01@PBG@Z
 *   \__________/ \__/ \_______/
 *      symbol      |     params          QAE/QBE/IAE/UAE... = __thiscall
 *              conv+return               @@YA/@@CA/@@SA... = __cdecl (0: the
 *                                        call site cleans in this /Gd build)
 * A class returned BY VALUE (?A...) means the caller passes a hidden pointer as
 * the last argument, so it counts as one more stack argument.  `X` alone as the
 * parameter list means (void).  tools/msvc_nargs.py is the same algorithm in
 * Python, with the test cases this was verified against.
 * Returns -1 when it cannot tell; the table's value is kept then. */
static const char *mn_name(const char *p){        /* one qualified name component */
    int depth = 0;
    while (*p){
        if (*p == '?'){ depth++; p++; continue; }
        if (*p == '@'){
            if (p[1] == '@'){ p += 2; continue; }   /* "::" between components */
            p++;
            if (depth){ depth--; continue; }
            return p;
        }
        p++;
    }
    return p;
}
static const char *mn_template(const char *p){    /* p at "?$" */
    p += 2;
    while (*p){
        if (*p == '@'){ p++; if (*p == '@'){ p += 2; continue; } return p; }
        if (*p == '?'){ p = mn_template(p); continue; }
        if (strchr("PFQRA", *p)){ p++; continue; }
        p++;
    }
    return p;
}
static const char *mn_type(const char *p, int *byval){
    *byval = 0;
    if (*p == 'P' || *p == 'Q' || *p == 'R' || *p == 'S' || *p == 'A'){
        p++;
        if ((*p == 'A' || *p == 'B' || *p == 'C' || *p == 'D') && !(p[0] == 'B' && p[1] == '@')) p++;
        if (*p == 'V'){ p++; p = mn_name(p); if (*p == '@') p++; }
        else if (*p == '?') p = mn_template(p);
        else p = mn_type(p, byval);
        return p;
    }
    if (*p == '?'){ p = mn_template(p); *byval = 1; return p; }
    if (*p == 'V'){ p++; p = mn_name(p); if (*p == '@') p++; *byval = 1; return p; }
    if (*p == '_') return p + 2;
    if (*p) return p + 1;
    return p;
}
static int mang_nargs(const char *m){
    static const char *const pref[] = { "QAE","QBE","QEE","IAE","IBE","IEE","UAE","UBE","UEE",
        "MAE","MBE","AAE","ABE","SAE","SBE","CA","SA","AA","YA","YG","CG","SG","AG","EG","EA","IA","QA" };
    const char *sep = 0;
    for (const char *q = strstr(m, "@@"); q; q = strstr(q + 1, "@@")){
        for (unsigned k = 0; k < sizeof pref / sizeof pref[0]; k++)
            if (!strncmp(q + 2, pref[k], strlen(pref[k]))){ sep = q; break; }
        if (sep) break;
    }
    if (!sep) return -1;
    const char *p = sep + 2;
    if (!strncmp(p,"YA",2) || !strncmp(p,"CA",2) || !strncmp(p,"SA",2)
        || !strncmp(p,"YG",2) || !strncmp(p,"CG",2) || !strncmp(p,"SG",2)) return 0;
    if (p[2] != 'E') return -1;                     /* not a __thiscall member */
    p += 3;
    int hidden = 0, byval = 0;
    if (p[0] == '?' && p[1] == 'A'){
        if (p[2] == 'V' && p[3] == '?') return -1;  /* by-value template return: cannot delimit */
        p += 2; p = mn_type(p, &byval); hidden = 1; }
    else if (*p == '?'){ p = mn_template(p); hidden = 1; }
    else { p = mn_type(p, &byval); hidden = byval ? 1 : 0; }
    if (p[0] == 'X' && p[1] == 'Z') return hidden;
    if (strchr(p, '?')) return -1;      /* nested template in the parameters:
                                         * the delimiters are ambiguous here */
    int n = 0;
    while (*p){
        if (*p == 'Z') break;
        if (*p == '@'){ p++; if (*p == 'Z') break; continue; }
        p = mn_type(p, &byval);
        if (++n > 24) return -1;
    }
    return n + hidden;
}

/* ---- MSVCP90 basic_string::insert (card t_7ed88b2a) ---------------------
 * `?insert@?$basic_string@DU…@QAEAAV12@IABV12@@Z`, i.e.
 *   basic_string& insert(size_type pos, const basic_string& str)
 * is what RendDX9's command builder (0x101d2b7c) uses to splice the Console's
 * arguments into the line it just built.  It was UNIMPLEMENTED: the callee
 * returned 0, left the object untouched and the "line" stayed whatever it was
 * before the insert -- a command with the argument missing.
 *
 * The object layout is the ONE this exe uses and msvcp_str.c documents
 * (_HAS_ITERATOR_DEBUGGING on): _Myproxy at +0, _Bx at +4 (16 bytes inline),
 * _Mysize at +20, _Myres at +24.  The new text is written here (not in
 * msvcp_str.c, which is a shared hotspot) using the same invariants: _Myres is
 * `elements - 1`, a value below the inline capacity means "the text lives in
 * _Bx".  Long blocks come from the runtime's general guest allocator
 * (com_scratch -> heap.c) and are zero-filled, so a later dtor that finds them
 * outside the msvcp arena simply keeps them.
 *
 * All overloads the binary imports are handled, char and wchar_t (the mangled
 * name carries @GU for the wide one), including the (pos,n,ch) and
 * (pos,ptr,len) forms -- an insert that silently does nothing corrupts the
 * string, which is worse than an UNIMPLEMENTED import. */
#define BFS_BUF(s)   ((s) + 4u)
#define BFS_SIZE(s)  MR32((s) + 20u)
#define BFS_RES(s)   MR32((s) + 24u)
static uint32_t bfs_data(uint32_t s, unsigned el){
    return (BFS_RES(s) >= (el == 2u ? 8u : 16u)) ? MR32(BFS_BUF(s)) : BFS_BUF(s);
}
static void bfs_write(uint32_t s, const void *txt, uint32_t n, unsigned el){
    uint32_t cap = 16u / el;                       /* inline elements */
    if (n < cap){                                  /* fits inline */
        if (n) memcpy(g_mem + BFS_BUF(s), txt, (size_t)n * el);
        memset(g_mem + BFS_BUF(s) + n * el, 0, (size_t)(cap - n) * el);
        BFS_SIZE(s) = n; BFS_RES(s) = cap - 1u;
        return;
    }
    {
        uint32_t need = (n + 1u) * el, bytes = (need + 15u) & ~15u, p;
        while (bytes / el <= cap - 1u) bytes += 16u;
        if (BFS_RES(s) >= cap && (BFS_RES(s) + 1u) * el >= need && MR32(BFS_BUF(s)))
            p = MR32(BFS_BUF(s));                  /* the block is big enough */
        else {
            extern uint32_t com_scratch(uint32_t);
            p = com_scratch(bytes);
            if (!p) return;
            MR32(BFS_BUF(s)) = p; BFS_RES(s) = bytes / el - 1u;
        }
        if (n) memcpy(g_mem + p, txt, (size_t)n * el);
        memset(g_mem + p + n * el, 0, el);
        BFS_SIZE(s) = n;
    }
}
/* `tail` is what follows "QAEAAV12@I" in the mangled name.  Returns 0 when the
 * overload is not one of the ones this binary imports. */
static int bfs_insert(CPU *c, const char *n, uint32_t *ret){
    uint32_t self = c->ecx, pos = ARG(c,0), size, ins_n = 0, i;
    unsigned el = strstr(n, "@GU") ? 2u : 1u;
    const char *tail, *parg = 0;
    uint32_t chv = 0;
    void *tmp;
    if (!self || !mem_is_committed(self + 27u)) return 0;
    tail = strstr(n, "QAEAAV12@I");
    if (!tail) return 0;
    tail += 10;
    if (!strncmp(tail, "ABV12@II", 8)){                    /* pos, str, subpos, sublen */
        uint32_t ost = ARG(c,1), sub = ARG(c,2), subl = ARG(c,3);
        uint32_t osz = ost ? BFS_SIZE(ost) : 0u, od;
        if (sub > osz) sub = osz;
        if (subl > osz - sub) subl = osz - sub;
        od = ost ? bfs_data(ost, el) : 0u;
        parg = (const char *)(od ? g_mem + od + sub * el : 0);
        ins_n = subl;
    } else if (!strncmp(tail, "ABV12@", 6)){                /* pos, const string& */
        uint32_t ost = ARG(c,1), od = ost ? bfs_data(ost, el) : 0u;
        parg = (const char *)(od ? g_mem + od : 0);
        ins_n = ost ? BFS_SIZE(ost) : 0u;
    } else if (!strncmp(tail, "PBDI", 4) || !strncmp(tail, "PBGI", 4)){  /* pos, ptr, n */
        uint32_t sp = ARG(c,1);
        parg = (sp && mem_is_committed(sp)) ? (const char *)(g_mem + sp) : 0;
        ins_n = ARG(c,2);
    } else if (!strncmp(tail, "PBD", 3) || !strncmp(tail, "PBG", 3)){     /* pos, ptr */
        uint32_t sp = ARG(c,1), k = 0;
        parg = (sp && mem_is_committed(sp)) ? (const char *)(g_mem + sp) : 0;
        if (parg) for (;;){ uint32_t v = (el == 2u) ? MR16(sp + 2u*k) : MR8(sp + k); if (!v) break; k++; }
        ins_n = k;
    } else if (!strncmp(tail, "ID@", 3) || !strncmp(tail, "IG@", 3)){     /* pos, n, ch */
        ins_n = ARG(c,1);
        chv = ARG(c,2);
    } else return 0;
    size = BFS_SIZE(self);
    if (pos > size) pos = size;
    if (ins_n > (1u << 20)) ins_n = 1u << 20;
    { uint32_t total = size + ins_n, dd = bfs_data(self, el);
      if (total > (1u << 20)) return 0;
      tmp = malloc((size_t)(total + 2u) * el);
      if (!tmp) return 0;
      /* old[0..pos) */
      if (pos) memcpy(tmp, g_mem + dd, (size_t)pos * el);
      /* the inserted run */
      if (ins_n){
          if (parg){
              /* parg may point INTO this very string (insert of itself):
               * copy by hand so an overlap cannot corrupt the source. */
              for (i = 0; i < ins_n; i++){
                  if (el == 2u) memcpy((char *)tmp + (size_t)(pos + i) * 2u, parg + 2u * i, 2u);
                  else ((char *)tmp)[pos + i] = parg[i];
              }
          } else {
              for (i = 0; i < ins_n; i++){
                  if (el == 2u){ uint16_t v = (uint16_t)chv;
                                 memcpy((char *)tmp + (size_t)(pos + i) * 2u, &v, 2u); }
                  else ((char *)tmp)[pos + i] = (char)(uint8_t)chv;
              }
          }
      }
      /* old[pos..size) */
      if (size > pos) memcpy((char *)tmp + (size_t)(pos + ins_n) * el,
                             g_mem + dd + (size_t)pos * el, (size_t)(size - pos) * el);
      bfs_write(self, tmp, total, el);
      free(tmp); }
    { static int dbg = -1;
      if (dbg < 0) dbg = getenv("INSERTDBG") ? 1 : 0;
      if (dbg){
          uint32_t dd2 = bfs_data(self, el), k, nn = BFS_SIZE(self);
          char t[160]; uint32_t m = 0;
          for (k = 0; k < nn && m < sizeof t - 1u; k++){
              uint32_t v = (el == 2u) ? MR16(dd2 + 2u*k) : MR8(dd2 + k);
              t[m++] = (v >= 32 && v < 127) ? (char)v : '.';
          }
          t[m] = 0;
          fprintf(stderr, "[insert] %-52.52s pos=%u n=%u -> size=%u \"%s\"\n",
                  n, pos, ins_n, nn, t);
      } }
    if (ret) *ret = self;
    return 1;
}

/* ---- FXINC=1: pega o texto DECIFRADO dos #include -------------------------
 * O .fx que chega em D3DXCreateEffect e' texto claro, mas os arquivos do pack
 * (mods/bfheroes/Shaders/*.fx) estao cifrados (`#[ 07 02 "cg"`, entropia 7.7).
 * Quem decifra e' o objeto que o renderer passa em pInclude: aqui chamamos o
 * mesmo Open(type, nome, parent, &data, &len) que o D3DX chamaria e gravamos o
 * resultado. Nada e' inventado, e' o que o D3DX usaria para compilar.
 * ORDEM DOS SLOTS (medida com FXINC=2, nao suposta): esta vtable NAO segue a
 * ordem COM. Open = slot 0 (0x70004c32) e Close = slot 1 (thunk 14 bytes
 * depois). O slot 3 aponta para DADOS e o despachante acusa
 * [UNRESOLVED INDIRECT CALL] - a ordem COM ingenua (3/4) falhava calada. */
#define FXINC_SCRATCH 0x6F002000u
static uint32_t fxinc_cstr(const char *s, unsigned slot){
    uint32_t base = FXINC_SCRATCH + 0x400u * (slot % 4u);
    size_t n = strlen(s);
    mem_commit(base, 0x400);
    if (n > 0x3FDu) n = 0x3FDu;
    memcpy(g_mem + base, s, n); g_mem[base + n] = 0;
    return base; }
static void fxinc_dump(CPU *c, uint32_t src, uint32_t len, uint32_t pInc){
    char tmp[0x80000];
    uint32_t vt, openf, closef, ninc = 0;
    int slot = 0;
    char *p;
    if (!pInc || !src || !len || len > 0x7FFF0u || !mem_is_committed(src)) return;
    vt = MR32(pInc);
    if (!vt || !mem_is_committed(vt)) return;
    openf  = MR32(vt + 0 * 4);
    closef = MR32(vt + 1 * 4);
    if (!openf) return;
    memcpy(tmp, (const char *)(g_mem + src), len); tmp[len] = 0;
    fprintf(stderr, "[fxinc] include obj=0x%08x vt=0x%08x open=0x%08x close=0x%08x\n",
            pInc, vt, openf, closef);
    p = tmp;
    while ((p = strstr(p, "#include")) && slot < 16){
        char nm[260]; int k = 0;
        uint32_t gp, ppD = FXINC_SCRATCH + 0x1000u, ppN = FXINC_SCRATCH + 0x1010u;
        uint32_t args[6], hr, d, n;
        const char *b; char path[160];
        p += 8;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p != '"') continue;
        p++;
        while (*p && *p != '"' && *p != '\n' && k < 259) nm[k++] = *p++;
        nm[k] = 0;
        if (*p == '"') p++;
        if (!k) continue;
        gp = fxinc_cstr(nm, (unsigned)slot++);
        mem_commit(ppD, 4); mem_commit(ppN, 4);
        MR32(ppD) = 0; MR32(ppN) = 0;
        args[0] = pInc;               /* this */
        args[1] = 0u;                 /* D3DXINC_LOCAL */
        args[2] = gp; args[3] = src; args[4] = ppD; args[5] = ppN;
        hr = call_guest(c, openf, 6, args);
        d = MR32(ppD); n = MR32(ppN);
        fprintf(stderr, "[fxinc]   %s -> hr=0x%08x data=0x%08x len=%u\n", nm, hr, d, n);
        if (!hr && d && n && n < 0x3F000u && mem_is_committed(d)){
            b = strrchr(nm, '/'); b = b ? b + 1 : nm;
            snprintf(path, sizeof path, "/tmp/fxsrc/inc_%s", b);
            { FILE *f = fopen(path, "wb");
              if (f){ fwrite(g_mem + d, 1, n, f); fclose(f); ninc++; } }
            if (closef){ uint32_t a2[2]; a2[0] = pInc; a2[1] = d; call_guest(c, closef, 2, a2); }
        } }
    fprintf(stderr, "[fxinc] total de includes gravados: %u\n", ninc); }

int win32_call(CPU *c, uint32_t idx){
    if (idx >= g_nimps) return 0;
    const ImpEnt *e = &g_imps[idx];
    { void win32_thread_term_check(CPU*); win32_thread_term_check(c); }   /* TerminateThread */
    int prev_mod = tl_imp_mod; tl_imp_mod = module_of_import(idx);
    stat_[idx].calls++; g_win32_calls++; g_imp_last_ip[idx] = c->eip;
    guest_fair_yield();          /* give the other guest threads a turn */
    POP32(c->eip);                      /* take the return address */
    { void loaddbg_note(CPU*); loaddbg_note(c); }
    sitecnt_note(c, e);
    int handled = 1;
    const char *n = e->name;
    { extern int bfh_ebp_guard(CPU*, const char*); if (bfh_ebp_guard(c, n)) { /* reported */ } }
    /* REGRANGE=<lo>,<hi>: em cada call de import feito de dentro do range,
     * imprime site, esp, ebp, esp-ebp e ebx/esi/edi.  BFHREG so amostra nas
     * chamadas INDIRETAS: um caminho que so faz chamadas resolvidas pelo
     * FAST path (g_dtab) + imports nao aparece la.  Aqui a mudanca de um
     * callee-saved fica visivel entre dois imports consecutivos da MESMA
     * funcao, e `esp-ebp` mostra o drift de um `nargs` errado. */
    { static int on = -1; static uint32_t lo = 0, hi = 0;
      if (on < 0){ const char *e = getenv("REGRANGE"); on = (e && *e) ? 1 : 0;
                   if (on){ lo = (uint32_t)strtoul(e, 0, 16);
                            const char *q = strchr(e, ','); if (q) hi = (uint32_t)strtoul(q + 1, 0, 16); } }
      if (on && c->eip >= lo && c->eip < hi)
          fprintf(stderr, "[rr] %-26.26s site=%08x esp=%08x ebp=%08x d=%08x ebx=%08x esi=%08x edi=%08x\n",
                  n, c->eip, c->esp, c->ebp, c->esp - c->ebp, c->ebx, c->esi, c->edi), fflush(stderr); }
    /* ESPRANGE=<lo>,<hi>: esp and the import name at every import call made
     * from inside the range.  A callee that does not pop what its caller
     * expects shows as esp drifting between two calls in the same frame. */
    { static int on = -1; static uint32_t lo = 0, hi = 0;
      if (on < 0){ const char *e = getenv("ESPRANGE"); on = (e && *e) ? 1 : 0;
                   if (on){ lo = (uint32_t)strtoul(e, 0, 16);
                            const char *q = strchr(e, ','); if (q) hi = (uint32_t)strtoul(q + 1, 0, 16); } }
      if (on && c->eip >= lo && c->eip < hi)
          fprintf(stderr, "[esp] %-28.28s site=%08x esp=%08x (after pop: %08x)\n",
                  n, c->eip, c->esp, c->esp + 4u * (uint32_t)e->nargs); }
    /* ESPWRAP=1: the FIRST import call made with a stack pointer outside the
     * guest's stack window.  esp turning into a small negative number means a
     * callee's epilogue restored it from a wrong slot (a `nargs` mismatch), and
     * the call site named here is the boundary: the caller was still sane. */
    { static int on = -1, shown = 0;
      if (on < 0) on = getenv("ESPWRAP") ? 1 : 0;
      if (on && shown < 3 && (c->esp < 0x04000000u || c->esp >= 0x07000000u)){
          shown++;
          fprintf(stderr, "\n[espwrap] %s at site=%08x esp=%08x ebp=%08x\n", n, c->eip, c->esp, c->ebp);
          /* The guest stack walk is useless once esp is garbage.  The HOST
           * backtrace is the real C call chain of lifted functions (each one
           * is sub_XXXXXXXX), so it names the frame that dropped the stack. */
          { void *bt[48]; int nb = backtrace(bt, 48);
            fprintf(stderr, "[espwrap] HOST backtrace:\n");
            backtrace_symbols_fd(bt, nb, 2); }
          { extern void guest_backtrace(CPU*, int); guest_backtrace(c, 10); } } }
    if (getenv("W32LOG")) fprintf(stderr, "W32 %s\n", n);
    if (getenv("W32LOG")) fprintf(stderr, "  chain %s\n", n);
    uint32_t r = 0;
    /* card t_7ed88b2a: basic_string::insert (all overloads) before the generic
     * MSVCP path, which does not handle it and would answer 0. */
    if (n[0] == '?' && !strncmp(n, "?insert@", 8)){
        uint32_t iv = 0;
        if (bfs_insert(c, n, &iv)){
            c->eax = iv;
            c->esp += 4u * imp_nargs_fix(n, e);
            tl_imp_mod = prev_mod;
            return 1;
        }
    }
    /* MSVCP90 std::string (msvcp_str.c): the BFH renderer builds its settings
     * keys with basic_string before every D3D9 call, so the layout has to be
     * the MSVC9 one for the lifted code to read the text back. */
    { extern int msvcp90_call(CPU*, const char*); extern unsigned g_ms_nargs;
      g_ms_nargs = imp_nargs_fix(n, e);
      /* (card t_47cfc895) `operator<<(ostream&, ios_base&(*)(ios_base&))` (e o
       * `>>` equivalente do istream) e' __thiscall com UM argumento de 4 bytes:
       * a implementacao real termina em `ret 4` e o chamador conta com isso.  A
       * tabela gerada (msvcp_args.h) traz **nargs=0** para as seis variantes
       * (D/G/_W x << / >>), entao o `c->esp += 4*e->nargs` do fim do dispatch
       * nao paga o argumento e o esp do CHAMADOR derrapa 4 bytes por chamada.
       *
       * Medido no R185A (knobs TIDPROBE/EPIRING/CSGUARD): o formatador
       * 0x6995c8 (sub_006995c8, "conta e formata" com um ostringstream) chama
       * `oss << 0x6991ad` -- 0x6991ad e' um MANIPULADOR de stream, logo o valor
       * empurrado fica na pilha -- dentro de um laco de 5 iteracoes; o esp sai
       * 0x14 torto, o `__EH_epilog3` compartilhado 0x8adfff restaura
       * `pop edi / pop edi / pop esi / pop ebx` dos slots errados e esi/edi
       * viram 0x6991ad.  O destrutor 0x6999f6, que guarda `this` em esi, calcula
       * `lea edi,[esi+0x38]` = 0x6991e5 (codigo) e o destrutor de container
       * 0x69a970 anda ~4e9 posicoes -> o laco de frame nunca volta
       * (present 1400 e' o ultimo).  Knob MANIPARG=1 (OFF por default: mexe em
       * TODA chamada de operator<</>> de stream do jogo -- A/B medido). */
      { static int on = -1;
        if (on < 0) on = getenv("MANIPARG") ? 1 : 0;
        if (on && strstr(n, "P6AAAVios_base@1@AAV21@@Z@Z")) g_ms_nargs = 1; }
      /* MSVCPGAP=1: every MSVCP90 method that the HLE does NOT handle.  A
       * swallowed string method (assign/replace/insert) is a silent semantic
       * hole -- much worse than an "UNIMPLEMENTED" import, because the string
       * just keeps its old contents. */
      { static int on = -1;
        if (on < 0) on = getenv("MSVCPGAP") ? 1 : 0;
        if (on && n[0] == '?'){
            int handled2 = msvcp_guarded(c, n);
            if (!handled2){
                static char seen[64][80]; static int nseen = 0;
                int i, dup = 0;
                for (i = 0; i < nseen; i++) if (!strcmp(seen[i], n)){ dup = 1; break; }
                if (!dup && nseen < 64){ snprintf(seen[nseen++], 80, "%s", n);
                    fprintf(stderr, "[msvcp-gap] 0x%08x %s\n", c->eip, n); }
            }
            if (handled2){
                c->esp += 4u * imp_nargs_fix(n, e); tl_imp_mod = prev_mod; return 1; }
        }
      }
      if (n[0] == '?' && msvcp_guarded(c, n)){
          /* STRALL=1: after every MSVCP90 call, show what the object's text is
           * now -- how a garbage std::string gets built is otherwise invisible. */
          { static const char *w = 0; static int got = 0;
            if (!got){ got = 1; w = getenv("STRALL"); }
            if (w && c->ecx && MR32(c->ecx + 20u) && MR32(c->ecx + 20u) <= (w[1] == '2' ? 60u : 40u)){
                unsigned sz = MR32(c->ecx + 20u), res = MR32(c->ecx + 24u);
                uint32_t d = (res >= (strstr(n, "@GU") ? 8u : 16u)) ? MR32(c->ecx + 4u) : c->ecx + 4u;
                char b[100]; unsigned k = 0;
                for (; k < sz && k < 24u; k++){
                    unsigned ch = strstr(n, "@GU") ? MR16(d + 2u*k) : MR8(d + k);
                    b[k] = (ch >= 32 && ch < 127) ? (char)ch : '.';
                }
                b[k] = 0;
                if (strchr(b, '.') || w[1] == '2')  /* STRALL=2: every string */
                    fprintf(stderr, "[strall] %-40.40s this=%08x sz=%-3u ret=%08x \"%s\"\n",
                            n, c->ecx, sz, c->eip, b); } }
          { static int d=-1; static int nn=0; if(d<0) d=getenv("STRDBG2")?1:0;
            if(d && (!strncmp(n,"?find@",6) || !strncmp(n,"?erase@",7)) && nn++<40) fprintf(stderr,"[msvcp] nargs=%u esp=%08x %s\n", e->nargs, c->esp, n); }
          c->esp += 4u * imp_nargs_fix(n, e); tl_imp_mod = prev_mod; return 1; } }

    /* QueryPerformanceCounter is the most frequent call (frame limiter); to
     * skip the name chain's ~20 strcmps the import index is cached on the
     * first match. */
    static uint32_t qpc_idx = 0xFFFFFFFFu;
    /* server.dll runs on real time.  The HLE's GetTickCount is the frame-paced
     * virtual clock, which nearly stops while the game does not present (loads,
     * hitches); the LAN server's ping/idle timeouts, its advert cadence and its
     * 33 ms service loop would stretch against Windows clients on real time.
     * Its time() comes from GetSystemTimeAsFileTime: real UTC as well (the
     * HLE's own is a counter that advances per call, which would end
     * StopServer's 10 s wait after 1,000 polls instead of 10 s). */
    if (idx >= g_imp_count && !strcmp(n,"GetTickCount")) r = real_ms();
    else if (idx >= g_imp_count && !strcmp(n,"GetSystemTimeAsFileTime")){
        uint32_t p = ARG(c,0);
        if (p){ struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
            uint64_t ft = ((uint64_t)ts.tv_sec + 11644473600ull) * 10000000ull + (uint64_t)ts.tv_nsec / 100u;
            mem_commit(p, 8); MR32(p) = (uint32_t)ft; MR32(p+4) = (uint32_t)(ft >> 32); }
        r = 0; }
    else if (idx == qpc_idx || (qpc_idx == 0xFFFFFFFFu && !strcmp(n,"QueryPerformanceCounter") && (qpc_idx = idx, 1))
             || (idx >= g_imp_count && !strcmp(n,"QueryPerformanceCounter"))){
        if (ENVC("QPCWHO")) qpc_who(c);
        if (c->eip == 0x43bdfeu) qpc_spin_sleep(c);
        uint64_t v = host_qpc(); uint32_t p=ARG(c,0);
        if(p){ MR32(p)=(uint32_t)v; MR32(p+4)=(uint32_t)(v>>32); } r=1; }
    /* A lifted DLL's own heaps (server.dll's CRT: HeapCreate from that DLL)
     * are modheap.c's, in guest memory nothing else uses
     * (0x01000000-0x0F000000); every other heap call is heap.c's. */
    else if (g_hk[idx] > 0 && idx >= g_imp_count && !strcmp(n,"HeapCreate")) r = modheap_create();
    else if (g_hk[idx] > 0 && n[0] == 'H' && !strncmp(n,"Heap",4) && modheap_owns(ARG(c,0))){
        uint32_t h = ARG(c,0);
        if      (!strcmp(n,"HeapDestroy")) r = (uint32_t)modheap_destroy(h);
        else if (!strcmp(n,"HeapAlloc"))   r = modheap_alloc(h, ARG(c,2), ARG(c,1));
        else if (!strcmp(n,"HeapFree"))    r = (uint32_t)modheap_free(h, ARG(c,2));
        else if (!strcmp(n,"HeapReAlloc")) r = modheap_realloc(h, ARG(c,2), ARG(c,3), ARG(c,1));
        else if (!strcmp(n,"HeapSize"))    r = modheap_size(h, ARG(c,2));
        else handled = 0; }
    else if (g_hk[idx] > 0){
        r = heap_api(c, g_hk[idx]);
        if (g_hk[idx] == g_hk_heapalloc) heapalloc_debug(c, r); }
    else if (!strcmp(n,"GetVersion"))            r = 0x0A280105u;      /* 5.1.2600 */
    else if (!strcmp(n,"GetModuleHandleA")){
        /* NULL and the DLLs the exe or server.dll import: the exe's base, as
         * before (GetProcAddress resolves by import name); a lifted module
         * (server.dll): its base while loaded, NULL otherwise; anything else
         * (d3d9d.dll, mscoree.dll, ...) is not loaded */
        uint32_t p = ARG(c,0);
        const char *nm = p && mem_is_committed(p) ? (const char*)(g_mem + p) : 0;
        if (nm && module_known_name(nm)) r = module_by_name(nm);
        else r = (!p || module_known(p)) ? 0x00400000u : 0u;
        if (!r) win32_set_last_error(c, 126);            /* ERROR_MOD_NOT_FOUND */
        if (p && mem_is_committed(p)){ static char seen[16][40]; static int ns = 0; int k;
            for (k = 0; k < ns && strncasecmp(seen[k], (const char*)(g_mem+p), 39); k++) ;
            if (k == ns && ns < 16){ snprintf(seen[ns++], 40, "%s", (const char*)(g_mem+p));
                fprintf(stderr,"[hle] GetModuleHandleA(\"%s\") -> 0x%08x (from 0x%08x)\n", seen[ns-1], r, c->eip); } } }
    else if (!strcmp(n,"GetCommandLineA"))       r = g_cmdline;
    else if (!strcmp(n,"GetEnvironmentStrings")||!strcmp(n,"GetEnvironmentStringsW")){
        static uint32_t env = 0;               /* empty block; FreeEnvironmentStrings is a no-op */
        if (!env) env = gheap_alloc(1, 8, 1);
        r = env; }
    else if (!strcmp(n,"FreeEnvironmentStringsA")||!strcmp(n,"FreeEnvironmentStringsW")) r=1;
    else if (!strcmp(n,"GetStartupInfoA")){ uint32_t p=ARG(c,0); if(p){ mem_commit(p,68); memset(g_mem+p,0,68); MR32(p)=68; } r=0; }
    else if (!strcmp(n,"GetStdHandle"))          r = 0x10u + (ARG(c,0) & 3u);
    else if (!strcmp(n,"GetFileType")){
        /* The CRT's _open asks right after CreateFileA: files are DISK, the
         * std handles (GetStdHandle: 0x10..0x13) CHAR, anything else UNKNOWN. */
        uint32_t h = ARG(c,0); extern int fileio_is_handle(uint32_t);
        if (h >= 0x10u && h <= 0x13u) r = 2;
        else if (fileio_is_handle(h)) r = 1;
        else { r = 0; win32_set_last_error(c, 6); } }
    else if (!strcmp(n,"SetHandleCount"))        r = ARG(c,0);
    else if (!strcmp(n,"GetVersionExA")||!strcmp(n,"GetVersionExW")){
        uint32_t p=ARG(c,0);
        if(p){ MR32(p+4)=5; MR32(p+8)=1; MR32(p+12)=2600; MR32(p+16)=2; }
        r = 1; }
    else if (!strcmp(n,"GetACP"))                r = 1252;
    else if (!strcmp(n,"GetOEMCP"))              r = 437;
    else if (!strcmp(n,"GetCPInfo")){ uint32_t p=ARG(c,1); if(p){ mem_commit(p,20); memset(g_mem+p,0,20); MR32(p)=1; } r=1; }
    else if (!strcmp(n,"IsValidCodePage"))       r = 1;
    else if (!strcmp(n,"TlsAlloc")){
        /* freed indices first (server.dll's CRT takes one per load and frees
         * it on unload; with no reuse, hosting would stop working after
         * ~120 sessions) */
        if (tls_nfree) r = tls_free[--tls_nfree];
        else r = (tls_next<128)? (uint32_t)tls_next++ : 0xffffffffu; }
    else if (!strcmp(n,"TlsSetValue")){
        uint32_t i=ARG(c,0), v=ARG(c,1);
        uint32_t arr = (c->fs_base && mem_is_committed(c->fs_base+0x2cu)) ? MR32(c->fs_base+0x2cu) : 0;
        if (arr && i<256u && mem_is_committed(arr+4u*i)){ MR32(arr+4u*i)=v; r=1; }
        else { if(i<128) tls_slot[i]=v; r=1; } }
    else if (!strcmp(n,"TlsGetValue")){
        uint32_t i=ARG(c,0);
        uint32_t arr = (c->fs_base && mem_is_committed(c->fs_base+0x2cu)) ? MR32(c->fs_base+0x2cu) : 0;
        if (arr && i<256u && mem_is_committed(arr+4u*i)) r = MR32(arr+4u*i);
        else r = (i<128)?tls_slot[i]:0; }
    else if (!strcmp(n,"TlsFree")){
        /* Windows clears the slot in every thread, so the next TlsAlloc of
         * this index reads NULL everywhere: here the main TEB, the created
         * threads' TEBs (0x00C20000 + 0x2000 n) and the timer thread's. */
        uint32_t i = ARG(c,0); r = 0;
        if (i < (uint32_t)tls_next){
            int dup = 0; for (int k = 0; k < tls_nfree; k++) dup |= tls_free[k] == i;
            if (!dup && tls_nfree < 128){
                tls_slot[i] = 0;
                for (uint32_t teb = 0x00C00000u; teb < 0x00D00000u; teb += 0x2000u)
                    if (mem_is_committed(teb + 0x2Cu) && MR32(teb + 0x18u) == teb){
                        uint32_t arr = MR32(teb + 0x2Cu);
                        if (arr && mem_is_committed(arr + 4u*i + 3u)) MR32(arr + 4u*i) = 0;
                    }
                tls_free[tls_nfree++] = i; r = 1; } } }
    /* Critical sections are NOT handled here; win32_ext.c implements them
     * with REAL recursive locks (see cs_for).  With a no-op stub the GIL's
     * fair sharing would break mutual exclusion. */
    else if (!strcmp(n,"GetCurrentThreadId")){
        /* the real thread id from the TEB (fs:[0x24]); every thread must be unique */
        r = (c->fs_base && mem_is_committed(c->fs_base+0x24u)) ? MR32(c->fs_base+0x24u) : 1u;
        if (!r) r = 1u; }
    else if (!strcmp(n,"GetCurrentProcessId"))   r = 100;
    else if (!strcmp(n,"GetCurrentProcess"))     r = 0xffffffffu;
    else if (!strcmp(n,"GetLastError"))          r = win32_get_last_error(c);
    else if (!strcmp(n,"SetLastError")){         win32_set_last_error(c, ARG(c,0)); r = 0; }
    else if (!strcmp(n,"GetTickCount")) r = host_ms();
    else if (!strcmp(n,"QueryPerformanceFrequency")){ uint32_t p=ARG(c,0); if(p){MR32(p)=1000000;MR32(p+4)=0;} r=1; }
    else if (!strcmp(n,"SetUnhandledExceptionFilter")) r = 0;
    else if (!strcmp(n,"UnhandledExceptionFilter"))    r = 0;
    else if (!strcmp(n,"IsProcessorFeaturePresent")){
        /* Truthful for a Pentium 4 class CPU: PF_COMPARE_EXCHANGE_DOUBLE (2),
         * PF_MMX (3), PF_XMMI (6), PF_RDTSC (8), PF_XMMI64 (10).  It used to
         * be TRUE for everything, so D3DX's PSGP selector (0x641790, the only
         * caller) installed its 3DNow! kernels (PF 7), which the lifter cannot
         * run (pswapd/pfacc...). */
        uint32_t f = ARG(c,0);
        r = (f == 2u || f == 3u || f == 6u || f == 8u || f == 10u) ? 1u : 0u;
        if (ENVC("NFSU2_PF_ALL")) r = 1;                 /* test-only: the old answer */
        { static uint32_t seen = 0; if (f < 32u && !(seen & (1u << f))){ seen |= 1u << f;
            fprintf(stderr,"[hle] IsProcessorFeaturePresent(%u) -> %u (from 0x%08x)\n", f, r, c->eip); } } }
    else if (!strcmp(n,"GetModuleFileNameA")){ uint32_t p=ARG(c,1),sz=ARG(c,2);
        const char*s="C:\\\\NFSU2\\\\SPEED2.EXE"; char ms[300];
        if (module_file_name(ARG(c,0), ms, sizeof ms)) s = ms;   /* server.dll: C:\NFSU2\server.dll */
        uint32_t l=(uint32_t)strlen(s);
        if(p&&sz){ if(l>=sz) l=sz-1; memcpy(g_mem+p,s,l); MR8(p+l)=0; } r=l; }
    else if (!strcmp(n,"ExitProcess")){ g_exit_code=(int)ARG(c,0);
        fprintf(stderr,"\n*** guest ExitProcess(%u) - exiting\n",ARG(c,0));
        { extern void discord_shutdown(void); discord_shutdown(); }   /* the game quit: clear the Discord presence */
        if(g_exit_armed) longjmp(g_exit_jmp,1); return -1; }
    /* exit/_exit/_cexit are noreturn on Windows.  Returning made the CRT fall
     * through into the argv-skipping loop of sub_008ae1e0, which called WinMain
     * again with a stack 4 bytes lower (lpCmdLine lost its first argument) and
     * then looped on the launch-failure MessageBox forever. */
    else if (!strcmp(n,"exit") || !strcmp(n,"_exit") || !strcmp(n,"_Exit")){
        g_exit_code=(int)ARG(c,0);
        fprintf(stderr,"\n*** guest %s(%d) - exiting (ret=0x%08x)\n", n, g_exit_code, c->eip);
        /* EXITBT=1: who asked to quit.  The dedicated server's boot ends in a
         * clean exit(0) whose cause no import names; the guest stack is the
         * only place that says which shutdown path it is.
         * EXITHOST=1 (card t_fc8f4cc3): the HOST stack of the emulator.  The
         * lift runs one C frame per guest frame (the interpreter is recursive),
         * so the host chain names the guest functions (sub_XXXXXXXX) that led
         * here -- which the guest stack cannot show once the CRT's exit() has
         * no frame pointer. */
        { static int on = -1; if (on < 0) on = getenv("EXITBT") ? 1 : 0;
          if (on){ void guest_backtrace(CPU*, int); guest_backtrace(c, 26); } }
        { static int on = -1; if (on < 0) on = getenv("EXITHOST") ? 1 : 0;
          if (on){ void *bt[96]; int nb = backtrace(bt, 96);
                   fprintf(stderr, "[exithost] host backtrace (%d frames):\n", nb);
                   backtrace_symbols_fd(bt, nb, 2); } }
        { extern void discord_shutdown(void); discord_shutdown(); }
        if(g_exit_armed) longjmp(g_exit_jmp,1); _exit(g_exit_code); }
    else if (!strcmp(n,"_cexit") || !strcmp(n,"_c_exit")){
        fprintf(stderr,"\n*** guest %s() - exiting (ret=0x%08x)\n", n, c->eip);
        if(g_exit_armed) longjmp(g_exit_jmp,1); _exit(g_exit_code); }
    /* abort() is noreturn on Windows.  It used to fall through to the generic
     * stub and return 0, and CPython 2.3.4's Py_FatalError() -- which prints
     * the message and then calls abort() -- continued executing right after the
     * fatal error, with the interpreter half built: the guest ran into
     * 0x708308c8 with ebp=0xa and died in a SIGSEGV that buried the real
     * message ("exceptions bootstrapping error").  Ending the process here is
     * what Windows does, and it keeps the fatal error as the last word. */
    else if (!strcmp(n,"abort")){
        g_exit_code = 3;
        fprintf(stderr,"\n*** guest abort() - process ends here (ret=0x%08x)\n", c->eip);
        { void guest_backtrace(CPU*, int); guest_backtrace(c, 40); }
        { extern void discord_shutdown(void); discord_shutdown(); }
        if(g_exit_armed) longjmp(g_exit_jmp,1); _exit(3); }
    else if (!strcmp(n,"LoadLibraryA")||!strcmp(n,"LoadLibraryW")
          ||!strcmp(n,"LoadLibraryExA")||!strcmp(n,"LoadLibraryExW")){
        /* A lifted module (renddx9.dll, server.dll) is served from module.c's
         * registry.  RendDX9 is preloaded at boot (module_preload) and its
         * image is in the registry already, so the exe's own
         * `LoadLibraryA(".\\RendDX9.dll")` (DllLoad::load, 0x864d32) is a
         * lookup: base back, reference count up, NO file I/O -- what Windows
         * does for a module that is already in the module list.
         *
         * LoadLibraryExA/W are the same call here.  The flags
         * (LOAD_WITH_ALTERED_SEARCH_PATH, LOAD_LIBRARY_AS_DATAFILE, ...) only
         * change how a FILE would be searched, and there is no file: the
         * handle is the mapped module's base in every case.
         *
         * Names are matched by module.c's norm_name: case-insensitive, any
         * directory prefix, ".dll" added when absent ("RENDDX9.DLL",
         * "renddx9", "C:\\bfh\\RendDX9.dll" all reach the same module). */
        char nm[260] = ""; uint32_t p0 = ARG(c,0), err = 0;
        int wide = n[11] == 'W' || n[13] == 'W';
        int ex   = n[11] == 'E';
        if (p0 && mem_is_committed(p0)){
            if (wide){ uint32_t k = 0; for (; k < sizeof nm - 1 && MR16(p0 + 2*k); k++) nm[k] = (char)MR16(p0 + 2*k); nm[k] = 0; }
            else snprintf(nm, sizeof nm, "%s", (const char*)(g_mem + p0)); }
        if (nm[0] && module_known_name(nm)){
            int was = module_by_name(nm) != 0;
            r = module_load(c, nm, &err);
            if (!r) win32_set_last_error(c, err);
            char ex_[48] = "";
            if (ex) snprintf(ex_, sizeof ex_, ", hFile=0x%x, flags 0x%x", ARG(c,1), ARG(c,2));
            const char *how = was ? "already in the registry, no file I/O"
                                  : (r ? "mapped now from the game folder" : "not available: the preload failed");
            fprintf(stderr, "[dll] %s(\"%s\"%s) -> 0x%08x (%s)%s  [ret=0x%08x]\n",
                    n, nm, ex_, r, how, r ? "" : ", last_error set", c->eip);
        }
        /* A DLL we have no lifted module for CANNOT be loaded: returning the
         * old 0x20000000 placeholder made the engine believe the module was
         * there (its "isLoaded" test is `handle != 0`) while GetProcAddress
         * returned 0, so its module/console init kept failing later on with no
         * trace of why.  Fail here instead, which is what the engine's own
         * error path expects (and what Windows does when the DLL is absent).
         * NFSU2_FAKE_DLL=1 restores the placeholder for comparison. */
        else if (getenv("NFSU2_FAKE_DLL")) r = 0x20000000u;
        else { void win32_set_last_error(CPU*, uint32_t); win32_set_last_error(c, 126u /*ERROR_MOD_NOT_FOUND*/); r = 0;
               if (ENVC("VERBOSE")) fprintf(stderr, "      [dll] %s(\"%s\") -> 0, last_error=126 (not a lifted module)\n", n, nm); }
        { static int sh=0; uint32_t p2=ARG(c,0);
          if (ENVC("VERBOSE") && sh<12){ sh++; fprintf(stderr,"      [dll] LoadLibrary(ptr=0x%08x) \"%s\"\n", p2, p2?(char*)(g_mem+p2):"(NULL)"); } } }
    else if (!strcmp(n,"GetProcAddress")){
        uint32_t pname = ARG(c,1); r = 0;
        if (module_handle(ARG(c,0))){              /* lifted module: its export table */
            uint32_t err = 0; r = module_proc(ARG(c,0), pname, &err);
            if (!r){ void win32_set_last_error(CPU*, uint32_t); win32_set_last_error(c, err); }
            /* The renderer's own bring-up starts here: the exe asks for
             * initDll right after the load (DllLoad::load, ret 0x864e12). */
            { char nmx[80]; if (pname > 0xffff && mem_is_committed(pname))
                  snprintf(nmx, sizeof nmx, "%.64s", (const char *)(g_mem + pname));
              else snprintf(nmx, sizeof nmx, "#%u", pname);
              fprintf(stderr, "[dll] GetProcAddress(0x%08x, \"%s\") -> 0x%08x%s  [ret=0x%08x]\n",
                      ARG(c,0), nmx, r, r ? " (lifted export)" : " NOT FOUND, last_error=127", c->eip); } }
        else if (pname > 0xffff){                  /* by name (not ordinal) */
            const char *want = (const char*)(g_mem + pname);
            for (uint32_t i=0;i<g_nimps;i++)
                if (!strcmp(g_imps[i].name, want)){ r = IMP_MAGIC + i; break; }
            { static int sh=0;
              if (ENVC("VERBOSE") && !r && sh<12){ sh++; fprintf(stderr,"      [dll] GetProcAddress(\"%s\") NOT FOUND\n", want); } }
        } }
    else if (!strcmp(n,"FreeLibrary")){ module_free(c, ARG(c,0)); r = 1; }
    else if (!strcmp(n,"InterlockedIncrement")){ uint32_t p=ARG(c,0); r=++MR32(p); }
    else if (!strcmp(n,"InterlockedDecrement")){ uint32_t p=ARG(c,0); r=--MR32(p); }
    else if (!strcmp(n,"InterlockedExchange")){ uint32_t p=ARG(c,0); r=MR32(p); MR32(p)=ARG(c,1); }
    else if (!strcmp(n,"MultiByteToWideChar")){ uint32_t src=ARG(c,2); int sl=(int)ARG(c,3);
        uint32_t dst=ARG(c,4); int dl=(int)ARG(c,5);
        if(sl<0) sl=(int)strlen((char*)(g_mem+src))+1;
        if(dl==0){ r=(uint32_t)sl; } else { int k=0; for(;k<sl&&k<dl;k++) MR16(dst+2u*k)=MR8(src+k); r=(uint32_t)k; }
        { extern void msvdbg_note(const char*,...);
          msvdbg_note("    MB2WC(cp=%u src=%08x sl=%d dst=%08x dl=%d) -> %u ret=%08x \"%.30s\"",
                      ARG(c,0), src, sl, dst, dl, r, c->eip, src && mem_is_committed(src) ? (const char*)(g_mem+src) : ""); }
        if (getenv("MWLOG") && src && mem_is_committed(src) && dl > 0)
            fprintf(stderr, "[mw] src=%08x sl=%d \"%.70s\" from 0x%08x\n", src, sl,
                    (const char *)(g_mem + src), c->eip); }
    else if (!strcmp(n,"WideCharToMultiByte")){ uint32_t src=ARG(c,2); int sl=(int)ARG(c,3);
        uint32_t dst=ARG(c,4); int dl=(int)ARG(c,5);
        if(sl<0){ sl=0; while(MR16(src+2u*sl)) sl++; sl++; }
        if(dl==0){ r=(uint32_t)sl; } else { int k=0; for(;k<sl&&k<dl;k++) MR8(dst+k)=(uint8_t)MR16(src+2u*k); r=(uint32_t)k; } }
    else if (!strcmp(n,"GetStringTypeW")||!strcmp(n,"GetStringTypeA")){
        /* A: (LCID,dwInfoType,src,cch,out)  W: (dwInfoType,src,cch,out) */
        int aform = (n[13]=='A');
        uint32_t info = ARG(c, aform?1:0);
        uint32_t src  = ARG(c, aform?2:1);
        int      cch  = (int)ARG(c, aform?3:2);
        uint32_t out  = ARG(c, aform?4:3);
        int wide = !aform;
        if (cch < 0){ cch = 0; if(wide){ while(MR16(src+2u*cch)) cch++; } else { while(MR8(src+cch)) cch++; } cch++; }
        if (info == 1 && out){                       /* CT_CTYPE1 */
            for (int k=0;k<cch;k++){
                uint32_t ch = wide ? MR16(src+2u*k) : MR8(src+k);
                uint16_t f = 0x0200;                 /* C1_DEFINED */
                if (ch<128){
                    if (ch>='A'&&ch<='Z') f |= 0x0001|0x0100;
                    if (ch>='a'&&ch<='z') f |= 0x0002|0x0100;
                    if (ch>='0'&&ch<='9') f |= 0x0004|0x0080;
                    if ((ch>='a'&&ch<='f')||(ch>='A'&&ch<='F')) f |= 0x0080;
                    if (ch==' ') f |= 0x0008|0x0040;
                    if (ch=='\t'||ch=='\n'||ch=='\r'||ch==0x0b||ch==0x0c) f |= 0x0008;
                    if (ch<0x20||ch==0x7f) f |= 0x0020;
                    if (ch>0x20&&ch<0x7f&&!(f&(0x0100|0x0004))) f |= 0x0010;
                } else f |= 0x0100;
                MR16(out+2u*k) = f;
            }
        }
        r = 1; }
    else if (!strcmp(n,"LCMapStringW")||!strcmp(n,"LCMapStringA")){
        int wide = (n[11]=='W');
        uint32_t flags = ARG(c,1), src = ARG(c,2); int cch = (int)ARG(c,3);
        uint32_t dst = ARG(c,4); int cchd = (int)ARG(c,5);
        if (cch < 0){ cch = 0; if(wide){ while(MR16(src+2u*cch)) cch++; } else { while(MR8(src+cch)) cch++; } cch++; }
        if (cchd == 0){ r = (uint32_t)cch; }
        else {
            int k=0;
            for (;k<cch && k<cchd;k++){
                uint32_t ch = wide ? MR16(src+2u*k) : MR8(src+k);
                if ((flags & 0x00000100u) && ch<128 && ch>='A' && ch<='Z') ch += 32;   /* LOWERCASE */
                if ((flags & 0x00000200u) && ch<128 && ch>='a' && ch<='z') ch -= 32;   /* UPPERCASE */
                if (wide) MR16(dst+2u*k)=(uint16_t)ch; else MR8(dst+k)=(uint8_t)ch;
            }
            r = (uint32_t)k;
        } }
    else if (!strcmp(n,"GetLocaleInfoA")||!strcmp(n,"GetLocaleInfoW")){
        int wide = (n[13]=='W');
        uint32_t lct = ARG(c,1) & 0xffffu, p = ARG(c,2); int cch = (int)ARG(c,3);
        const char *v = 0; char num[16];
        switch (lct){
        case 0x0001: v="0409"; break;                 /* ILANGUAGE            */
        case 0x0002: v="English"; break;              /* SLANGUAGE            */
        case 0x1001: v="English"; break;              /* SENGLANGUAGE         */
        case 0x1002: v="United States"; break;        /* SENGCOUNTRY          */
        case 0x0003: v="ENU"; break;                  /* SABBREVLANGNAME      */
        case 0x0005: v="US"; break;                   /* SABBREVCTRYNAME      */
        case 0x000E: v="."; break;                    /* SDECIMAL             */
        case 0x000F: v=","; break;                    /* STHOUSAND            */
        case 0x0014: v="2"; break;                    /* IDIGITS              */
        case 0x000B: snprintf(num,sizeof num,"%d",437);  v=num; break; /* IDEFAULTCODEPAGE */
        case 0x1004: snprintf(num,sizeof num,"%d",1252); v=num; break; /* IDEFAULTANSICODEPAGE */
        case 0x0019: v="$"; break;                    /* SCURRENCY            */
        case 0x001D: v="/"; break;                    /* SDATE                */
        case 0x001E: v=":"; break;                    /* STIME                */
        default:     v="";  break;
        }
        uint32_t len = (uint32_t)strlen(v) + 1;
        if (cch == 0) r = wide ? len : len;
        else if (p){ uint32_t k=0; for(;k<len-1 && k<(uint32_t)cch-1;k++){ if(wide) MR16(p+2u*k)=v[k]; else MR8(p+k)=v[k]; }
                     if(wide) MR16(p+2u*k)=0; else MR8(p+k)=0; r=k+1; }
        else r = 0; }
    else if (!strcmp(n,"MessageBoxA")){
        uint32_t txt=ARG(c,1), cap=ARG(c,2);
        fprintf(stderr,"\n*** GUEST MESSAGEBOX ***\n  title: %s\n  text : %s\n***\n",
                cap?(char*)(g_mem+cap):"(none)", txt?(char*)(g_mem+txt):"(none)");
        r = 1; }
    else if (!strcmp(n,"Direct3DCreate9")) r = com_direct3dcreate9();
    /* ---- D3DX9 (F2) ----------------------------------------------------
     * D3DXAssembleShader(pSrcData, SrcDataLen, pDefines, pInclude, Flags,
     *                    ppShader, ppErrorMsgs)                      [stdcall]
     * The lifted renderer assembles its vertex and pixel shaders, then reads
     * *ppShader (mov eax,[ppShader]; mov ecx,[eax]; call [ecx+0xc] =
     * ID3DXBuffer::GetBufferPointer) and hands the bytes to
     * CreateVertexShader/CreatePixelShader.  This runtime has no HLSL/asm
     * compiler, so it assembles a structurally valid EMPTY program for the
     * profile the source declares (the first word of the source is the
     * instruction "vs_2_0"/"ps_3_0"/...): version token + END token - exactly
     * the token stream our Create*Shader consumes.  The critical part is the
     * OUT parameter: returning S_OK with *ppShader unset is what made the
     * renderer call through NULL (that was the SIGSEGV addr=nil right before
     * CreateAdditionalSwapChain/Present). */
    else if (!strcmp(n,"D3DXAssembleShader")){
        uint32_t src = ARG(c,0), len = ARG(c,1), pp = ARG(c,5), perr = ARG(c,6);
        char head[40]; head[0] = 0;
        if (src && mem_is_committed(src)){
            const char *s = (const char*)(g_mem + src); uint32_t k = 0;
            while (k < sizeof head - 1u && s[k] && (unsigned char)s[k] > ' '){ head[k] = s[k]; k++; }
            head[k] = 0;
        }
        int ps = !strncmp(head, "ps_", 3);
        uint32_t tok[2] = { ps ? 0xFFFF0300u : 0xFFFE0300u, 0x0000FFFFu };
        uint32_t b = com_d3dxbuf_new(tok, sizeof tok);
        if (pp){ mem_commit(pp,4); MR32(pp) = b; }
        if (perr){ mem_commit(perr,4); MR32(perr) = 0; }
        fprintf(stderr,"[d3dx] D3DXAssembleShader(\"%.32s\", %u bytes) -> ID3DXBuffer 0x%08x "
                       "[%s_3_0 version + END, 8 bytes] ppShader=0x%08x\n",
                head, len, b, ps ? "ps" : "vs", pp);
        r = 0; }
    else if (!strcmp(n,"D3DXCreateBuffer")){
        uint32_t len = ARG(c,0), pp = ARG(c,1);
        uint32_t b = com_d3dxbuf_new(0, len ? len : 1u);
        if (pp){ mem_commit(pp,4); MR32(pp) = b; }
        fprintf(stderr,"[d3dx] D3DXCreateBuffer(%u) -> ID3DXBuffer 0x%08x (pp=0x%08x)\n", len, b, pp);
        r = 0; }
    /* D3DXCreateLine(pDevice, ppLine)  [stdcall, 2 - cleaned by the callee]
     * RendDX9's renderer init (0x7018b1e9) stores the object at [renderer+0x5c]
     * and immediately calls slots 0x34 (SetAntialias) and 0x3c (SetGLLines) on
     * it.  Unimplemented, the out-pointer kept garbage: those two calls went to
     * addresses that are not code, the dispatch layer swallowed them (only the
     * return address popped = +0x10 of guest esp) and the SEH epilogue of that
     * frame restored esi from the wrong slot (0), so MainMenuLogic::init called
     * Player->LoadMovie with ecx = 0 and no movie ever loaded: BeginScene every
     * frame, never EndScene/Present.  The object is com.c's IF_D3DXLINE. */
    else if (!strcmp(n,"D3DXCreateLine")){
        uint32_t dev = ARG(c,0), pp = ARG(c,1);
        if (!dev || !pp){ r = 0x8876086cu; }            /* D3DERR_INVALIDCALL */
        else {
            uint32_t o = com_d3dxline_new(dev);
            if (!o) r = 0x8007000eu;                    /* E_OUTOFMEMORY */
            else {
                mem_commit(pp,4); MR32(pp) = o; r = 0;
                fprintf(stderr, "[d3dx] D3DXCreateLine(dev=0x%08x) -> ID3DXLine 0x%08x"
                                " vtbl=0x%08x slots=20 (pp=0x%08x)\n", dev, o, MR32(o), pp); }
        } }
    /* ---- D3DX9 procedural geometry (card t_7ed88b2a) --------------------
     * RendDX9's mesh setup (0x1011a906 of the lifted DLL) creates three unit
     * primitives -- sphere(1.0, 20, 20), cylinder(0.0, 1.0, 1.0, 20, 20) and
     * box(1,1,1) -- then clones each one to D3DFVF_XYZ and keeps ONLY the
     * clone's vertex/index buffer and the counts.  Those buffers are the
     * world geometry.  Unimplemented, the out-pointer kept frame garbage and
     * the very next instruction (`mov ecx,[eax]` at 0x1011a936) walked a
     * non-object: no VB, no IB, no world draw.
     *   D3DXCreateSphere(dev, Radius, Slices, Stacks, ppMesh, ppAdjacency)   [6]
     *   D3DXCreateCylinder(dev, R1, R2, Len, Slices, Stacks, pp, ppAdj)      [8]
     *   D3DXCreateBox(dev, Width, Height, Depth, ppMesh, ppAdjacency)        [6]
     * ppAdjacency (NULL in this caller) gets a real ID3DXBuffer with the
     * D3DX zero adjacency when a caller does ask for one. */
    else if (!strcmp(n,"D3DXCreateSphere") || !strcmp(n,"D3DXCreateCylinder")
             || !strcmp(n,"D3DXCreateBox")){
        extern uint32_t com_d3dxmesh_box(uint32_t, float, float, float);
        extern uint32_t com_d3dxmesh_sphere(uint32_t, float, uint32_t, uint32_t);
        extern uint32_t com_d3dxmesh_cylinder(uint32_t, float, float, float, uint32_t, uint32_t);
        extern uint32_t com_d3dxmesh_faces(uint32_t);
        uint32_t dev = ARG(c,0), pp = 0, padj = 0, mesh = 0;
        char dims[96]; dims[0] = 0;
        if (!strcmp(n,"D3DXCreateSphere")){
            float rad = dxm_f(ARG(c,1));
            uint32_t sl = ARG(c,2), st = ARG(c,3);
            pp = ARG(c,4); padj = ARG(c,5);
            if (dev) mesh = com_d3dxmesh_sphere(dev, rad, sl, st);
            snprintf(dims, sizeof dims, "r=%.3f slices=%u stacks=%u", (double)rad, sl, st);
        } else if (!strcmp(n,"D3DXCreateCylinder")){
            float r1 = dxm_f(ARG(c,1)), r2 = dxm_f(ARG(c,2)), ln = dxm_f(ARG(c,3));
            uint32_t sl = ARG(c,4), st = ARG(c,5);
            pp = ARG(c,6); padj = ARG(c,7);
            if (dev) mesh = com_d3dxmesh_cylinder(dev, r1, r2, ln, sl, st);
            snprintf(dims, sizeof dims, "r1=%.3f r2=%.3f len=%.3f slices=%u stacks=%u",
                     (double)r1, (double)r2, (double)ln, sl, st);
        } else {
            float w = dxm_f(ARG(c,1)), h = dxm_f(ARG(c,2)), d = dxm_f(ARG(c,3));
            pp = ARG(c,4); padj = ARG(c,5);
            if (dev) mesh = com_d3dxmesh_box(dev, w, h, d);
            snprintf(dims, sizeof dims, "w=%.3f h=%.3f d=%.3f", (double)w, (double)h, (double)d);
        }
        if (!dev || !pp){ if (pp){ mem_commit(pp,4); MR32(pp) = 0; } r = 0x8876086cu; }
        else if (!mesh) { mem_commit(pp,4); MR32(pp) = 0; r = 0x8007000eu; }
        else {
            mem_commit(pp,4); MR32(pp) = mesh;
            if (padj){
                uint32_t nf = com_d3dxmesh_faces(mesh);
                uint32_t adj = com_d3dxbuf_new(0, (nf * 3u + 1u) * 4u);
                mem_commit(padj,4); MR32(padj) = adj;
            }
            fprintf(stderr, "[d3dx] %s(dev=0x%08x, %s) -> ID3DXMesh 0x%08x (pp=0x%08x adj=0x%08x)\n",
                    n, dev, dims, mesh, pp, padj);
            r = 0;
        } }
    /* D3DXGetShaderVersion(pShader) -> the shader's version token, 0 when
     * there is none.  The caller (0x10077666) takes `(v >> 8) & 0xFF` as the
     * shader MODEL, so the whole first DWORD has to come back (0xFFFE0300 ->
     * 3), not just the high half. */
    else if (!strcmp(n,"D3DXGetShaderVersion")){
        uint32_t p = ARG(c,0), v = 0;
        if (p && p > 0x1000u && mem_is_committed(p) && mem_is_committed(p + 3u)) v = MR32(p);
        if (ENVC("SVERDBG"))
            fprintf(stderr, "[d3dx] D3DXGetShaderVersion(0x%08x) -> 0x%08x (model %u) from 0x%08x\n",
                    p, v, (v >> 8) & 0xffu, c->eip);
        r = v; }
    /* MSVCR90!strlwr(char *s)  __cdecl (the call site pops): lowercase in
     * place, return s.  RendDX9 uses it on the Console's command line. */
    else if (!strcmp(n,"_strlwr") || !strcmp(n,"strlwr")){
        uint32_t p = ARG(c,0);
        if (p && p > 0x1000u && mem_is_committed(p)){
            uint32_t k;
            for (k = 0; k < 0x100000u; k++){
                uint8_t ch;
                if (!mem_is_committed(p + k)) break;
                ch = MR8(p + k);
                if (!ch) break;
                if (ch >= 'A' && ch <= 'Z') MR8(p + k) = (uint8_t)(ch + 32u);
            }
            r = p;
        } else r = 0; }
    /* ---- D3DX9 font (F4) ------------------------------------------------
     * D3DXCreateFontA(pDevice, Height, Width, Weight, MipLevels, Italic,
     *                 CharSet, OutputPrecision, Quality, PitchAndFamily,
     *                 pFaceName, ppFont)                      [12 __stdcall]
     *
     * RendDX9 builds the descriptor in 0x101f16ff and calls this at 0x10209c59
     * (logged as `from 0x70209c5e`) right after the .dif parse, then stores
     * *ppFont into its FontManager map (0x1020a256).  Unimplemented, the
     * out-pointer kept frame garbage and the renderer went on with a "font"
     * that was never an object: no text, [draw]/[SetTexture] 0.
     * The object is com.c's IF_D3DXFONT (real 18-slot d3dx9 vtable). */
    else if (!strcmp(n,"D3DXCreateFontA")){
        uint32_t dev = ARG(c,0);
        int32_t  height = (int32_t)ARG(c,1);
        uint32_t width = ARG(c,2), weight = ARG(c,3), mips = ARG(c,4);
        uint32_t italic = ARG(c,5), charset = ARG(c,6), outprec = ARG(c,7);
        uint32_t quality = ARG(c,8), pitchfam = ARG(c,9);
        uint32_t face = ARG(c,10), pp = ARG(c,11);
        char fname[33]; fname[0] = 0;
        if (face && mem_is_committed(face)){
            for (unsigned k = 0; k < 32u; k++){
                char ch = (char)MR8(face + k);
                fname[k] = ch; if (!ch) break;
                fname[k+1] = 0;
            }
        }
        if (!dev || !pp){ if (pp){ mem_commit(pp,4); MR32(pp) = 0; } r = 0x8876086cu; }
        else {
            uint32_t o = com_d3dxfont_new(dev, height, width, weight, mips, italic,
                                          charset, outprec, quality, pitchfam, fname);
            if (!o) r = 0x8007000eu;                        /* E_OUTOFMEMORY */
            else {
                mem_commit(pp,4); MR32(pp) = o; r = 0;
                fprintf(stderr, "[d3dx] D3DXCreateFontA(dev=0x%08x, h=%d, w=%u, wt=%u, mip=%u,"
                                " it=%u, cs=%u, op=%u, q=%u, pf=%u, \"%s\") -> ID3DXFont 0x%08x"
                                " vtbl=0x%08x slots=18 (pp=0x%08x)\n",
                        dev, (int)height, width, weight, mips, italic, charset, outprec,
                        quality, pitchfam, fname, o, MR32(o), pp); }
        } }
    /* ---- D3DX9 effect compiler / effect (F3e) ---------------------------
     * RendDX9.dll compiles the .fx of mods/<mod>/Shaders with these and then
     * REQUIRES a non-NULL effect plus a non-zero FindNextValidTechnique pData
     * (0x1005bd03..0x1005bd14 of the lift).  See com.c's ID3DXEffect block for
     * the object and d3d9_tables.h for the (measured) 79-slot vtable.
     *
     *   D3DXCreateEffect(pDevice, pSrcData, SrcDataLen, pDefines, pInclude,
     *                    Flags, pPool, ppEffect, ppCompilationErrors)      [9]
     *   D3DXCreateEffectEx(... pSkipConstants ...)                        [10]
     *   D3DXCreateEffectCompiler(pSrcData, SrcDataLen, pDefines, pInclude,
     *                            Flags, ppCompiler, ppParseErrors)          [7]
     *   D3DXCreateEffectPool(ppPool)                                       [1]
     */
    else if (!strcmp(n,"D3DXCreateEffect") || !strcmp(n,"D3DXCreateEffectEx")){
        int ex = !strcmp(n,"D3DXCreateEffectEx");
        uint32_t dev = ARG(c,0), src = ARG(c,1), len = ARG(c,2);
        uint32_t flags = ARG(c, ex ? 6 : 5), pool = ARG(c, ex ? 7 : 6);
        uint32_t pp = ARG(c, ex ? 8 : 7), perr = ARG(c, ex ? 9 : 8);
        if (perr){ mem_commit(perr,4); MR32(perr) = 0; }
        if (!dev || !src){ if (pp){ mem_commit(pp,4); MR32(pp) = 0; } r = 0x8876086cu; }
        else {
            uint32_t o;
            { const char *fe = ENVC("FXINC");
              if (fe && *fe && *fe != '0') fxinc_dump(c, src, len, ARG(c,4)); }
            o = com_d3dxeffect_new(dev, src, len, pool);
            if (pp){ mem_commit(pp,4); MR32(pp) = o; }
            { /* one line per compiled program: the first source line names the
               * .fx, and that is the evidence that the renderer is really
               * compiling shaders from the pack rather than failing early. */
              char head[60]; int hn = 0;
              if (src >= 0x1000u && mem_is_committed(src)){
                  const char *s = (const char *)(g_mem + src); int i = 0;
                  while (s[i] && s[i] != '\n' && s[i] != '\r' && i < 58){
                      unsigned char ch = (unsigned char)s[i];
                      head[hn++] = (ch >= 32 && ch < 127) ? (char)ch : '.'; i++; }
              }
              head[hn] = 0;
              /* card t_08405ee6: FXDUMP=1 grava o FONTE que o renderer entrega
               * (o .fx do pack chega cifrado; este e' o texto ja' decifrado). */
              { static int fd = -1, fn = 0;
                if (fd < 0){ const char *e = ENVC("FXDUMP"); fd = (e && *e && *e != '0') ? 1 : 0; }
                if (fd && src >= 0x1000u && len && len < 0x40000u && mem_is_committed(src) && fn < 400){
                    char p[80]; FILE *f;
                    snprintf(p, sizeof p, "/tmp/fxsrc/fx%03d_%u.fx", fn++, (unsigned)len);
                    f = fopen(p, "wb");
                    if (f){ fwrite(g_mem + src, 1, len, f); fclose(f); } } }
              fprintf(stderr, "[d3dx] %s(dev=0x%08x, %u bytes, flags=0x%x, pool=0x%08x)"
                              " -> ID3DXEffect 0x%08x [\"%s\"]\n",
                      n, dev, len, flags, pool, o, head); }
            r = o ? 0u : 0x8007000eu;      /* E_OUTOFMEMORY like the real one */
        } }
    else if (!strcmp(n,"D3DXCreateEffectCompiler")){
        uint32_t src = ARG(c,0), len = ARG(c,1), pp = ARG(c,5), perr = ARG(c,6);
        if (perr){ mem_commit(perr,4); MR32(perr) = 0; }
        uint32_t o = src ? com_d3dxeffcomp_new(src, len) : 0;
        if (pp){ mem_commit(pp,4); MR32(pp) = o; }
        fprintf(stderr, "[d3dx] D3DXCreateEffectCompiler(%u bytes) -> ID3DXEffectCompiler 0x%08x\n", len, o);
        r = o ? 0u : 0x8876086cu; }
    else if (!strcmp(n,"D3DXCreateEffectPool")){
        uint32_t pp = ARG(c,0), o = com_d3dxeffpool_new();
        if (pp){ mem_commit(pp,4); MR32(pp) = o; }
        fprintf(stderr, "[d3dx] D3DXCreateEffectPool -> ID3DXEffectPool 0x%08x\n", o);
        r = o ? 0u : 0x8876086cu; }
    /* d3dx9_29 matrix family (card t_95e3ff80).  RendDX9 builds the menu's
     * projection/world/view matrices through these imports; see dxm_hle. */
    else if (dxm_is(n)) r = dxm_hle(c, n);
    /* MSVCR90 qsort/qsort_s: the comparison callback is guest code. */
    else if (!strcmp(n,"qsort") || !strcmp(n,"qsort_s")) r = qsort_hle(c, n[5] != 0);
    /* D3DXGetImageInfoFromFileInMemory(pSrcData, SrcDataSize, pDest)
     *                                                          [stdcall, 3]
     * D3DXIMAGE_INFO is seven dwords: Width, Height, Depth, MipLevels, Format,
     * ResourceType, ImageFileFormat.  The renderer asks for it on every texture
     * it is handed as bytes and copies the whole 0x1c-byte block into its own
     * texture descriptor (sub_70037907: `rep movsl` 7 from pDest), so the old
     * UNIMPLEMENTED path (S_OK with *pDest untouched) handed it uninitialised
     * stack.  DDS and TGA cover every texture the mod ships; anything else
     * fails with D3DXERR_INVALIDDATA instead of lying about the size. */
    else if (!strcmp(n,"D3DXGetImageInfoFromFileInMemory")){
        uint32_t src = ARG(c,0), len = ARG(c,1), dst = ARG(c,2), info[6];
        if (!d3dx_img_info(src, len, info)){
            if (dst){ mem_commit(dst, 0x1cu); for (uint32_t k = 0; k < 0x1cu; k += 4u) MR32(dst + k) = 0; }
            fprintf(stderr, "[d3dx] D3DXGetImageInfoFromFileInMemory(%u bytes) -> unrecognised header"
                            " (src=0x%08x first=%08x %08x committed h=%d t=%d)\n",
                    len, src, (src && mem_is_committed(src)) ? MR32(src) : 0u,
                    (src && mem_is_committed(src + 4u)) ? MR32(src + 4u) : 0u,
                    (src && mem_is_committed(src)) ? 1 : 0,
                    (src && mem_is_committed(src + len - 1u)) ? 1 : 0);
            r = 0x88760b59u; }                               /* D3DXERR_INVALIDDATA */
        else {
            if (dst){ mem_commit(dst, 0x1cu);
                MR32(dst + 0x00u) = info[0]; MR32(dst + 0x04u) = info[1];
                MR32(dst + 0x08u) = info[2]; MR32(dst + 0x0cu) = info[3];
                MR32(dst + 0x10u) = info[4];
                MR32(dst + 0x14u) = 3u;                      /* D3DRTYPE_TEXTURE */
                MR32(dst + 0x18u) = info[5]; }
            fprintf(stderr, "[d3dx] D3DXGetImageInfoFromFileInMemory(%u bytes) -> %ux%u depth=%u mips=%u fmt=0x%x [%s]\n",
                    len, info[0], info[1], info[2], info[3], info[4], d3dx_iff_name(info[5]));
            r = 0; } }
    /* D3DXCreateTextureFromFileInMemory(pDevice, pSrcData, SrcDataSize,
     *                                   ppTexture)                [stdcall, 4]
     * The renderer's texture lookup (call site 0x701e4b90) asks this AFTER it
     * has the image info, and tests the HRESULT: on S_OK it goes on with the
     * texture it asked for.  UNIMPLEMENTED it returned 0 with *ppTexture
     * untouched, the renderer kept a garbage object, and the menu never bound
     * a texture (SetTexture stayed out of the log entirely).  The object comes
     * from com_d3dxtex_from_mem -- same IF_TEX layout CreateTexture builds. */
    else if (!strcmp(n,"D3DXCreateTextureFromFileInMemory")){
        uint32_t dev = ARG(c,0), src = ARG(c,1), len = ARG(c,2), pp = ARG(c,3), info[6];
        if (!dev || !pp){ r = 0x8876086cu; }                  /* D3DERR_INVALIDCALL */
        else if (!d3dx_img_info(src, len, info)){
            mem_commit(pp,4); MR32(pp) = 0; r = 0x88760b59u;  /* D3DXERR_INVALIDDATA */
            fprintf(stderr, "[d3dx] D3DXCreateTextureFromFileInMemory(%u bytes) -> unrecognised header\n", len); }
        else {
            const void *pix = 0; uint32_t pixlen = 0;
            if (info[5] == 4u && len > 0x80u){ pix = g_mem + src + 0x80u; pixlen = len - 0x80u; }
            uint32_t t = com_d3dxtex_from_mem(dev, info[0], info[1], info[3], info[4], pix, pixlen, info[5]);
            mem_commit(pp,4); MR32(pp) = t;
            /* card t_65d3172d: the pixels.  DDS already carries its level-0
             * payload; PNG is decoded here; JPEG has no decoder in this tree
             * and keeps saying so instead of uploading noise. */
            int pngok = 0;
            if (t && info[5] == 3u) pngok = (int)com_d3dxtex_set_png(t, src, len);
            static unsigned texlog = 0;
            if (texlog < 400){ texlog++;
                fprintf(stderr, "[d3dx] D3DXCreateTextureFromFileInMemory(dev=0x%08x, %u bytes) -> "
                                "IDirect3DTexture9 0x%08x %ux%u levels=%u fmt=0x%x [%s]%s\n",
                        dev, len, t, info[0], info[1], info[3], info[4], d3dx_iff_name(info[5]),
                        info[5] == 4u ? "" : info[5] == 3u ? (pngok ? " [png -> level 0]"
                                                                   : " [png UNDECODED]")
                                                          : " (pixels not decoded: no decoder)"); }
            r = t ? 0u : 0x8007000eu; } }                     /* E_OUTOFMEMORY */
    /* D3DXCreateTexture(pDevice, Width, Height, MipLevels, Usage, Format,
     *                   Pool, ppTexture)                     [stdcall, 8]
     * The Flash renderer (SwiffPlayer) builds its bitmaps through this, and it
     * was UNIMPLEMENTED: S_OK was never returned, *ppTexture stayed untouched
     * and the renderer never had a texture to bind -- the log's SetTexture 0.
     * The object is the same IF_TEX com_d3dxtex_from_mem already builds for
     * the DDS path (GetLevelDesc/LockRect/GetSurfaceLevel all work on it). */
    else if (!strcmp(n,"D3DXCreateTexture")){
        uint32_t dev = ARG(c,0), w = ARG(c,1), h = ARG(c,2), levels = ARG(c,3);
        uint32_t usage = ARG(c,4), fmt = ARG(c,5), pool = ARG(c,6), pp = ARG(c,7);
        if (!dev || !pp){ r = 0x8876086cu; }                 /* D3DERR_INVALIDCALL */
        else {
            uint32_t t = com_d3dxtex_from_mem(dev, w, h, levels, fmt ? fmt : 21u, 0, 0, 0);
            mem_commit(pp, 4); MR32(pp) = t;
            static unsigned ctlog = 0;
            if (ctlog < 40){ ctlog++;
                fprintf(stderr, "[d3dx] D3DXCreateTexture(dev=0x%08x %ux%u levels=%u usage=0x%x "
                                "fmt=0x%x pool=%u) -> 0x%08x  from 0x%08x\n",
                        dev, w, h, levels, usage, fmt, pool, t, c->eip); }
            r = t ? 0u : 0x8007000eu; } }                    /* E_OUTOFMEMORY */
    /* D3DXLoadSurfaceFromMemory(pDestSurface, pDestPalette, pDestRect,
     *                           pSrcMemory, SrcFormat, SrcPitch, pSrcPalette,
     *                           pSrcRect, Filter, ColorKey)      [stdcall, 10]
     * The pixels land in the destination texture's level buffer -- the same
     * one LockRect/UnlockRect use -- and are uploaded when the back end is
     * there, so the texture the renderer binds holds real content. */
    else if (!strcmp(n,"D3DXLoadSurfaceFromMemory")){
        uint32_t dsurf = ARG(c,0), drect = ARG(c,2), src = ARG(c,3);
        uint32_t srcfmt = ARG(c,4), srcpitch = ARG(c,5), srect = ARG(c,7);
        r = com_d3dx_upload_surface(dsurf, src, srcfmt, srcpitch, drect, srect); }
    else if (!strcmp(n,"D3DXLoadSurfaceFromSurface")){
        /* (pDestSurface, pDestPalette, pDestRect, pSrcSurface, pSrcPalette,
         *  pSrcRect, Filter, ColorKey): a copy between two of our own objects.
         *  The source's pixels are whatever LockRect holds for it; without a
         *  readable back end there is nothing to copy, and the log says so
         *  instead of pretending a blit happened. */
        uint32_t dsurf = ARG(c,0), ssurf = ARG(c,3);
        int ok = com_d3dx_copy_surface(dsurf, ssurf);
        static unsigned lslog = 0;
        if (lslog < 20){ lslog++;
            fprintf(stderr, "[d3dx] D3DXLoadSurfaceFromSurface(dst=0x%08x src=0x%08x) -> %s\n",
                    dsurf, ssurf, ok ? "S_OK" : "E_NOTIMPL (no readable source pixels)"); }
        r = ok ? 0u : 0x80004001u; }
    else if (!strcmp(n,"D3DXFilterTexture") || !strcmp(n,"D3DXFillTexture")){
        /* mip generation / procedural fill: the level buffers this runtime
         * keeps are one per level and already sized, so there is nothing to
         * compute; answer S_OK and say it in the log. */
        static unsigned flog = 0;
        if (flog < 10){ flog++;
            fprintf(stderr, "[d3dx] %s(0x%08x) -> S_OK (no-op: levels are allocated)\n",
                    n, ARG(c,0)); }
        r = 0; }
    else if (!strcmp(n,"_wtoi") || !strcmp(n,"_wtol")){
        uint32_t p = ARG(c,0); long v = 0; int neg = 0;
        if (p && mem_is_committed(p+1)){
            const uint16_t *w = (const uint16_t *)(g_mem + p);
            while (*w == 0x20 || *w == 9) w++;
            if (*w == '-'){ neg = 1; w++; } else if (*w == '+') w++;
            while (*w >= '0' && *w <= '9'){ v = v*10 + (long)(*w - '0'); w++; }
        }
        r = (uint32_t)(neg ? -v : v); }
    /* ---- MSVCR90 CRT hole-fillers (card t_7966fed3) ---------------------
     * atoi/srand/rand/sscanf_s on RendDX9's text path.  All __cdecl: the call
     * site pops, and the MSVCR90 rule already forces nargs=0, so nothing is
     * popped here -- ARG() reads the arguments off the caller's frame. */
    else if (!strcmp(n,"atoi") || !strcmp(n,"atol") || !strcmp(n,"_atoi64")){
        uint32_t p = ARG(c,0);
        r = (p && mem_is_committed(p)) ? (uint32_t)crt_atoi((const char *)(g_mem + p)) : 0; }
    else if (!strcmp(n,"srand")){ g_crt_seed = ARG(c,0); r = 0; }
    else if (!strcmp(n,"rand")){ r = crt_rand(); }
    else if (!strcmp(n,"sscanf_s") || !strcmp(n,"sscanf")){
        uint32_t src = ARG(c,0), f = ARG(c,1);
        int nset = crt_sscanf_s(c, src, f);
        { static unsigned nl = 0;
          if (nl < 40u && src && mem_is_committed(src) && mem_is_committed(f)){
              fprintf(stderr, "[crt] %s(\"%.48s\", \"%.32s\") -> %d\n", n, (char *)(g_mem + src),
                      (char *)(g_mem + f), nset);
              nl++; } }
        r = (uint32_t)nset; }
    /* ---- MSVCRT string/memory: the module's own CRT calls these through
     * its import table (RendDX9 links the CRT dynamically).  __cdecl, so the
     * call site cleans (nargs 0 in the tables) and the result is returned in
     * eax like the C function. */
    else if (!strcmp(n,"memset")){
        uint32_t d = ARG(c,0); int v = (int)ARG(c,1); uint32_t k = ARG(c,2);
        if (d && k){ if (k > 0x10000000u) k = 0x10000000u; mem_commit(d,k); memset(g_mem+d, v, k); }
        r = d; }
    else if (!strcmp(n,"memcpy") || !strcmp(n,"memmove") || !strcmp(n,"memcpy_s") || !strcmp(n,"memmove_s")){
        uint32_t d = ARG(c,0), s = ARG(c,1), k;
        if (!strcmp(n,"memcpy_s") || !strcmp(n,"memmove_s")){ k = ARG(c,3); }   /* (dst,dstsz,src,n) */
        else k = ARG(c,2);
        { static int dbg=-1; static unsigned long long nn=0;
          if(dbg<0) dbg=getenv("DCOPY")?1:0;
          if(dbg && nn++ < 30 && d >= 0x10000000u && d < 0x10100000u && k <= 512u)
              fprintf(stderr,"[dcopy] %s(dst=%08x, src=%08x, n=%u) src[0]=%08x src[1]=%08x dst[0]=%08x from=%08x\n",
                      n, d, s, k,
                      (s && mem_is_committed(s)) ? MR32(s) : 0xDEADu,
                      (s && mem_is_committed(s+4)) ? MR32(s+4u) : 0xDEADu,
                      (d && mem_is_committed(d)) ? MR32(d) : 0xDEADu, c->eip); }
        if (!strcmp(n,"memcpy_s") || !strcmp(n,"memmove_s")){
            /* errno_t memcpy_s(void *dst, size_t dstsz, const void *src, size_t n):
             * FOUR arguments - the source is the THIRD.  Reading it from the
             * second (dstsz) made every _s copy read guest address 4, 8, 12...
             * and the destination kept zeros: the engine's std::vector grow
             * (0x471bec -> memmove_s) lost element 0 of its service list and the
             * dispatch loop then called a virtual method with NULL, forever. */
            uint32_t dstsz = ARG(c,1); s = ARG(c,2);
            if (k > dstsz) r = 0x16u;       /* ERANGE */
            else { if (d && s && k){ if (k > 0x10000000u) k = 0x10000000u;
                                     mem_commit(d,k); memmove(g_mem+d, g_mem+s, k); } r = 0; }
        } else { if (d && s && k){ if (k > 0x10000000u) k = 0x10000000u; mem_commit(d,k); memmove(g_mem+d, g_mem+s, k); } r = d; } }
    else if (!strcmp(n,"memcmp")){
        uint32_t a = ARG(c,0), b = ARG(c,1), k = ARG(c,2);
        r = (a && b) ? (uint32_t)memcmp(g_mem+a, g_mem+b, k) : 0; }
    else if (!strcmp(n,"strlen")){ uint32_t s = ARG(c,0); r = (s && mem_is_committed(s)) ? (uint32_t)strlen((char*)(g_mem+s)) : 0; }
    else if (!strcmp(n,"strcpy")){ uint32_t d = ARG(c,0), s = ARG(c,1);
        if (d && s){ size_t k = strlen((char*)(g_mem+s)) + 1; mem_commit(d,(uint32_t)k); memcpy(g_mem+d, g_mem+s, k); } r = d; }
    else if (!strcmp(n,"strncpy")){ uint32_t d = ARG(c,0), s = ARG(c,1), k = ARG(c,2);
        if (d){ mem_commit(d,k); strncpy((char*)(g_mem+d), s?(char*)(g_mem+s):"", k); } r = d; }
    else if (!strcmp(n,"strncpy_s")){
        /* errno_t strncpy_s(char *dst, size_t dstsz, const char *src, size_t count)
         * -- the connect datagram assembler's three copies (card t_29368737).
         * MSVCR90 is __cdecl, so the call site pops; ARG() reads the four args
         * off the caller's frame and crt_strncpy_s() does the real MSVC copy.
         * STRNCPYDBG=1 traces each call (dst bytes included). */
        uint32_t d = ARG(c,0), dsz = ARG(c,1), s = ARG(c,2), cnt = ARG(c,3);
        r = crt_strncpy_s(d, dsz, s, cnt);
        { static int dbg = -1;
          if (dbg < 0) dbg = getenv("STRNCPYDBG") ? 1 : 0;
          if (dbg){
              char hex[3*8 + 1]; uint32_t k2 = 0;
              hex[0] = 0;
              for (; d && k2 < 8u && k2 < dsz && mem_is_committed(d + k2); k2++)
                  snprintf(hex + k2*3, 4, " %02x", MR8(d + k2));
              hex[k2*3] = 0;
              fprintf(stderr, "[strncpy_s] import idx=%u dst=0x%08x dstsz=%u src=0x%08x"
                              " count=%u -> %u dst:%s (from 0x%08x)\n",
                      idx, d, dsz, s, cnt, r, hex, c->eip); } } }
    else if (!strcmp(n,"strcat")){ uint32_t d = ARG(c,0), s = ARG(c,1);
        if (d && s){ size_t a = strlen((char*)(g_mem+d)), k = strlen((char*)(g_mem+s));
                     mem_commit(d,(uint32_t)(a+k+1)); memcpy(g_mem+d+a, g_mem+s, k+1); } r = d; }
    else if (!strcmp(n,"strcmp")){ uint32_t a = ARG(c,0), b = ARG(c,1);
        r = (a&&b) ? (uint32_t)strcmp((char*)(g_mem+a), (char*)(g_mem+b)) : 0;
        /* BFH_CMPDBG=<substring>: the string comparisons of the matching text.
         * A parser that "cannot find" a column shows its real field here. */
        { const char *cd = getenv("BFH_CMPDBG");
          if (cd && *cd && a && b){
              const char *sa = (const char*)(g_mem+a), *sb = (const char*)(g_mem+b);
              if (strstr(sa, cd) || strstr(sb, cd))
                  fprintf(stderr, "  [cmp] \"%.40s\" vs \"%.40s\" -> %d\n", sa, sb, (int)r); } } }
    /* Case-insensitive compares.  They were NOT bound, so win32_call's default
     * (r = 0 = "equal") answered every one of them: the engine's language
     * column scan matched the FIRST CSV header field, saw column 0 and gave
     * up, which failed App::init before the renderer was ever loaded.  A stub
     * that returns 0 is not neutral for a comparison -- it says "equal". */
    else if (!strcmp(n,"_stricmp") || !strcmp(n,"stricmp") || !strcmp(n,"_strcmpi")){
        uint32_t a = ARG(c,0), b = ARG(c,1);
        r = (a&&b) ? (uint32_t)strcasecmp((char*)(g_mem+a), (char*)(g_mem+b)) : 0;
        { const char *cd = getenv("BFH_CMPDBG");
          if (cd && *cd && a && b){
              const char *sa = (const char*)(g_mem+a), *sb = (const char*)(g_mem+b);
              if (strstr(sa, cd) || strstr(sb, cd))
                  fprintf(stderr, "  [cmp] (ci) \"%.40s\" vs \"%.40s\" -> %d\n", sa, sb, (int)r); } } }
    else if (!strcmp(n,"_strnicmp") || !strcmp(n,"strnicmp") || !strcmp(n,"_strncmpi")){
        uint32_t a = ARG(c,0), b = ARG(c,1), k = ARG(c,2);
        r = (a&&b) ? (uint32_t)strncasecmp((char*)(g_mem+a), (char*)(g_mem+b), k) : 0; }
    else if (!strcmp(n,"_wcsicmp")){                 /* wide, case-insensitive */
        uint32_t a = ARG(c,0), b = ARG(c,1); r = 0;
        if (a && b)
            for (;; a += 2, b += 2){
                uint32_t ca = MR16(a), cb = MR16(b);
                if (ca >= 'A' && ca <= 'Z') ca += 32;
                if (cb >= 'A' && cb <= 'Z') cb += 32;
                if (ca != cb){ r = (uint32_t)((int)ca - (int)cb); break; }
                if (!ca) break; } }
    else if (!strcmp(n,"lstrlenW")){ uint32_t p = ARG(c,0), k = 0;
        if (p) while (k < 0x10000u && MR16(p + k * 2u)) k++;
        r = k; }
    else if (!strcmp(n,"wsprintfW") || !strcmp(n,"wsprintfA")){
        r = (uint32_t)w32_wsprintf(c, ARG(c,0), ARG(c,1), n[8] == 'W'); }
    /* "is some other application's window up?" -- BF2/BF2142 check for MSN
     * Messenger to suppress popups.  No such window exists in this process,
     * so 0 (not found) is the truthful answer, not a stub. */
    else if (!strcmp(n,"FindWindowA") || !strcmp(n,"FindWindowExA")
          || !strcmp(n,"FindWindowW") || !strcmp(n,"FindWindowExW")) r = 0;
    else if (!strcmp(n,"strncmp")){ uint32_t a = ARG(c,0), b = ARG(c,1), k = ARG(c,2);
        r = (a&&b) ? (uint32_t)strncmp((char*)(g_mem+a), (char*)(g_mem+b), k) : 0; }
    else if (!strcmp(n,"strchr") || !strcmp(n,"strrchr")){
        uint32_t a = ARG(c,0); int ch = (int)ARG(c,1);
        if (a){ char *p = (!strcmp(n,"strchr")) ? strchr((char*)(g_mem+a), ch) : strrchr((char*)(g_mem+a), ch);
                r = p ? (uint32_t)((uint8_t*)p - g_mem) : 0; } }
    /* ole32: the BFH renderer probes the installed DirectX through a COM
     * object (CoCreateInstance + method calls).  Hand it a stub so the probe
     * returns values instead of jumping through a NULL interface. */
    else if (!strcmp(n,"CoInitialize") || !strcmp(n,"CoUninitialize")) r = 0;
    else if (!strcmp(n,"CoCreateInstance")){
        /* rclsid, punkOuter, dwClsContext, riid, ppv */
        uint32_t rclsid = ARG(c,0), ppv = ARG(c,4);
        static const unsigned char clsid_dxdiag[16] = {
            0x71,0x80,0x5b,0xa6, 0xfe,0x3b, 0x13,0x42,
            0x9a,0x5b,0x49,0x1d,0xa4,0x46,0x1c,0xa7 };   /* A65B8071-3BFE-4213-9A5B-491DA4461CA7 */
        int dxdiag = rclsid && mem_is_committed(rclsid+15)
                     && !memcmp(g_mem+rclsid, clsid_dxdiag, 16);
        uint32_t o = dxdiag ? com_dxdiag_create() : com_new_stub_obj();
        if (ppv){ mem_commit(ppv,4); MR32(ppv) = o; }
        fprintf(stderr,"[hle] CoCreateInstance%s -> 0x%08x (ppv 0x%08x)\n",
                dxdiag ? "(CLSID_DxDiagProvider)" : "", o, ppv);
        r = 0; }   /* S_OK */
    else if (!strcmp(n,"VariantInit")){ uint32_t p = ARG(c,0); if (p){ mem_commit(p,16); MR32(p)=0; MR32(p+4)=0; MR32(p+8)=0; MR32(p+12)=0; } r = 0; }
    else if (!strcmp(n,"VariantClear")){ r = 0; }
    else if (!strcmp(n,"DirectInput8Create")) r = com_directinput8create(ARG(c,3));
    else if (!strcmp(n,"DirectSoundCreate") || (!strcmp(n,"#1") && !strcasecmp(e->dll,"DSOUND.dll")))
        r = com_directsoundcreate(ARG(c,1));
    else if (!strcmp(n,"SetConsoleCtrlHandler")) r = 1;
    else if (!strcmp(n,"RtlUnwind"))             r = 0;
    else if (!strcmp(n,"RaiseException")){
        /* There is no guest SEH dispatch, so continuing after a raise is
         * undefined behaviour.  Stop loudly instead; NFSU2_RAISE=continue
         * (test-only) restores the old silent return. */
        raise_exception_report(c);
        if (!ENVC("NFSU2_RAISE") || strcmp(ENVC("NFSU2_RAISE"), "continue")){
            extern void (*g_report_fn)(void);
            if (g_report_fn) g_report_fn();
            fflush(stderr); _exit(5); }
        r = 0; }
    else if (!strcmp(n,"TerminateProcess")){ g_exit_code=(int)ARG(c,1);
        fprintf(stderr,"\n*** guest TerminateProcess(%u) - exiting\n",ARG(c,1));
        if ((uint32_t)ARG(c,1) == 0xC0000409u){       /* /GS failure: name the frame */
            void guest_backtrace(CPU*,int);
            /* __report_gsfailure (exe 0x8aec78) saves the failing frame in the
             * CRT's exception context: ExceptionAddress (0x11fc4f4) and the
             * saved return address (0x11fc5f8) are the instruction after the
             * call to __security_check_cookie, i.e. the function whose stack
             * cookie did not match. */
            fprintf(stderr,"[gs] failing frame: ExceptionAddress=0x%08x saved_ret=0x%08x"
                           " saved_ebp=0x%08x cookie_ecx=0x%08x global_cookie=0x%08x\n",
                    MR32(0x11fc4f4u), MR32(0x11fc5f8u), MR32(0x11fc5f4u),
                    MR32(0x11fc5ecu), MR32(0x1135bd0u));
            { uint32_t b = MR32(0x11fc5f4u);
              if (mem_is_committed(b) && mem_is_committed(b + 0x80)){
                  fprintf(stderr,"[gs] frame ebp=0x%08x: cookie slot [ebp+0x70]=0x%08x (expected 0x%08x)\n",
                          b, MR32(b + 0x70u), MR32(0x1135bd0u) ^ b);
                  for (uint32_t o = 0; o <= 0x74; o += 4)
                      fprintf(stderr,"[gs]   [ebp+0x%02x] = 0x%08x\n", o, MR32(b + o));
              } }
            fprintf(stderr, "[gs] stack at the /GS path (esp=%08x):\n", c->esp);
            for (int k = 0; k < 40; k++) fprintf(stderr, "[gs]   %08x: %08x\n", c->esp + 4u*(uint32_t)k, MR32(c->esp + 4u*(uint32_t)k));
            /* The reliable frame: ebp is callee-saved through
             * __security_check_cookie -> __report_gsfailure, so the guest's
             * current ebp IS the epilogue's frame.  The CRT context read above
             * is only trustworthy when it agrees. */
            { uint32_t b = c->ebp, g = MR32(0x1135bd0u);
              fprintf(stderr, "[gs] live frame ebp=0x%08x: cookie@[ebp+0x70]=0x%08x expected=0x%08x\n",
                      b, mem_is_committed(b + 0x70u) ? MR32(b + 0x70u) : 0xffffffffu, g ^ b);
              for (int o = -0x10; o <= 0x78; o += 4)
                  if (mem_is_committed((uint32_t)(b + (uint32_t)o)))
                      fprintf(stderr, "[gs]   [ebp%+04x] = 0x%08x\n", o, MR32((uint32_t)(b + (uint32_t)o))); }
            /* the front-end chain the previous round measured: the SwiffPlayer
             * module's own handles and the interface objects the registry
             * Create() filled in.  A still-NULL +0xc here means the UI object
             * was never created (module imports / class registration). */
            { uint32_t o1 = MR32(0x706424bcu), o2 = MR32(0x706424c4u);
              fprintf(stderr, "[gs] swf: SettingsRepostitory=0x%08x MainConsoleObjects=0x%08x"
                              " ensureLoaded_flag[0x1174d99]=%u\n", o1, o2, MR8(0x1174d99u));
              for (int i = 0; i < 2; i++){
                  uint32_t o = i ? o2 : o1;
                  if (!o || !mem_is_committed(o)) continue;
                  fprintf(stderr, "[gs]   obj 0x%08x: vtbl=0x%08x f+0=0x%08x f+4=0x%08x f+8=0x%08x f+0xc=0x%08x f+0x10=0x%08x\n",
                          o, MR32(o), MR32(o), MR32(o+4), MR32(o+8), MR32(o+0xc), MR32(o+0x10));
              }
              { uint32_t fo = 0x10a10cf0u;
                if (mem_is_committed(fo))
                    fprintf(stderr, "[gs]   frontend 0x%08x: vtbl=0x%08x f+0xc=0x%08x f+0x10=0x%08x\n",
                            fo, MR32(fo), MR32(fo+0xc), MR32(fo+0x10)); } }
            guest_backtrace(c, 24);
        }
        if(g_exit_armed) longjmp(g_exit_jmp,1); return -1; }
    else if (http_call(c, n, &r)) { /* WINHTTP: the front end backend session */ }
    else if (easyweb_call(c, e->dll, n, &r)) { /* EasyWeb.dll front-end core (bfh_easyweb.c) */ }
    else if (crypt_call(c, n, &r)) { /* ADVAPI32 Crypt*: entropy for the front end */ }
    else if (winsock_call(c, e->dll, n, &r)) { /* ws2_32, netapi32: winsock.c */ }
    else if (fileio_call(c, n, &r)) { /* file I/O */ }
    else if ((win32_note_caller_dll(e->dll), win32_ext_call(c, n, &r))) { /* second-round layer */ }   /* ext */
    /* ---- dice_py.dll: the embedded CPython the game logic is written in ----
     * Measured on the dedicated server's boot (`+dedicated 1 +soldierName X`):
     * Py_Initialize/PyRun_SimpleString/Py_InitModule4/PyImport_ImportModule are
     * import calls, i.e. the mod's game logic (mods/bfheroes/python/game/
     * gamemodes/gpm_tut.py, python/bf2/GameLogic.py) is Python and the map
     * start is driven from it.  Answering 0 keeps the boot alive; naming the
     * strings proves which layer is missing instead of guessing. */
    else if (!strncasecmp(e->dll, "dice_py", 7)){
        static int shown = 0;
        uint32_t s = 0;
        if (!strcmp(n, "PyRun_SimpleString") || !strcmp(n, "PyImport_ImportModule")
            || strstr(n, "FromString") || !strcmp(n, "Py_InitModule4")) s = ARG(c, 0);
        if (shown < 40 && s && mem_is_committed(s))
            fprintf(stderr, "[dice_py] %-28s arg=\"%.120s\"\n", n, (const char *)(g_mem + s)), shown++;
        else if (shown < 40 && !s)
            fprintf(stderr, "[dice_py] %-28s (no string arg)\n", n), shown++;
        r = 0; }
    /* _purecall: a virtual call landed on an abstract base's slot.  The guest
     * stack names the caller, and ecx names the object whose vtable is still
     * the base one -- the dedicated server's session thread dies exactly here
     * and the engine shuts down right after it. */
    else if (!strcmp(n, "_purecall")){
        uint32_t o = c->ecx, v = (o && mem_is_committed(o)) ? MR32(o) : 0;
        fprintf(stderr, "\n[purecall] from 0x%08x this/ecx=0x%08x vtable=0x%08x\n", c->eip, o, v);
        /* MSVC RTTI: vftable[-1] -> Complete Object Locator, COL+0x0c ->
         * TypeDescriptor, TD+0x08 -> the mangled class name. */
        if (v && mem_is_committed(v - 4u)){
            uint32_t col = MR32(v - 4u);
            if (col && mem_is_committed(col + 12u)){
                uint32_t td = MR32(col + 12u);
                if (td && mem_is_committed(td + 8u)){
                    char nm[160]; int j = 0;
                    for (; j < 159; j++){
                        if (!mem_is_committed(td + 8u + (uint32_t)j)) break;
                        char ch = (char)MR8(td + 8u + (uint32_t)j); if (!ch) break; nm[j] = ch; }
                    nm[j] = 0;
                    fprintf(stderr, "[purecall] class = \"%s\"\n", nm);
                } } }
        { void guest_backtrace(CPU*, int); guest_backtrace(c, 14); }
        r = 0; }
    else { handled = 0; g_win32_unimpl++; stat_[idx].unimpl++;
           { extern void autotest_note_unimpl(const char*,const char*,uint32_t);
             autotest_note_unimpl(e->dll, n, c->eip); }
           if (unimpl_first==0xffffffffu){ unimpl_first=idx; unimpl_name=n; } }

    if (g_bt_on && (!strcmp(n,"GetModuleFileNameA")||!strcmp(n,"ExitProcess")||!strcmp(n,"RaiseException")))
        guest_backtrace(c, 14);
    /* Two independent windows: a GLOBAL counter (W32TRACE=skip:count, for a boot
     * phase) and an IP-scoped one (W32IP=lo:hi, count from W32TRACE).  They used
     * to share `trace_n`, so a caller-scoped trace only printed if the phase of
     * interest fell inside the first `trace_max` calls of the whole run -- never
     * true for the Python host (19.2M import calls).
     * W32IP=70800000:70983000 W32TRACE=4000 = "the next 4000 dice_py imports". */
    if (trace_ip_lo){
        /* W32IPFROM=<substr>: only start printing once a call whose FIRST argument
         * is a string containing <substr> happens.  That is how the tail of a
         * 400k-call Python import is read without 25 MB of log. */
        static const char *ipfrom = 0; static int gotfrom = 0, armed = 0;
        if (!gotfrom){ gotfrom = 1; ipfrom = getenv("W32IPFROM"); armed = ipfrom ? 0 : 1; }
        if (!armed && ipfrom && *ipfrom){
            uint32_t s = ARG(c,0);
            if (s && s > 0x1000u && mem_is_committed(s) && mem_is_committed(s + 0x3fu)){
                char b[80]; int k = 0;
                for (; k < 64; k++){ char ch = (char)MR8(s + (uint32_t)k); if (!ch) break; b[k] = ch; }
                b[k] = 0;
                if (strstr(b, ipfrom)){ armed = 1; fprintf(stderr, "  [ip] --- armed at %s ---\n", n); }
            } }
        if (armed && c->eip >= trace_ip_lo && c->eip <= trace_ip_hi && trace_ipn++ < trace_max)
            fprintf(stderr, "  [ip %6u] ret=0x%08x %-14s %-30s a0=0x%08x a1=0x%08x a2=0x%08x %s-> 0x%08x\n",
                    trace_ipn, c->eip, e->dll, n, ARG(c,0), ARG(c,1), ARG(c,2),
                    handled ? "" : "[STUB] ", r);
    }
    else if (trace_n++ >= trace_skip && trace_n <= trace_skip + trace_max)
        fprintf(stderr, "  [%6u] ret=0x%08x %-14s %-32s (%d arg) %s-> 0x%08x\n",
                trace_n, c->eip, e->dll, n, e->nargs, handled ? "" : "[STUB] ", r);
    netlog(c, e, r, handled);
    if (idx >= g_imp_count && !strncasecmp(e->dll, "ws2_32", 6)){
        void module_note_socket_call(int, const char *, uint32_t, uint32_t);   /* module.c: unload report */
        module_note_socket_call(1, n, ARG(c,0), r);
    }

    c->eax = r;
    /* stdcall: the callee cleans up the arguments.  EXCEPT for dice_py.dll
     * (module 4): that DLL is plain C, its lifted call sites all pop their own
     * arguments (`add esp,N` after the call), so popping here too drained 4..16
     * bytes of the caller's frame per import call -- measured as
     * PyThreadState_New returning the interpreter pointer (the next `push 1`
     * landed on its local) and Py_Initialize never getting a module dictionary. */
    if (module_of_import(idx) != 4)
        c->esp += 4u * imp_nargs_fix(n, e);
    /* STACKGUARD=1: shout as soon as the guest's stack pointer leaves the boot
     * stack.  A `leave` in a frame whose ebp is 0 sets esp = 0 and the next
     * ret wraps it to 0xfffff..., which surfaces much later as a /GS in a
     * function that has nothing to do with the real cause.  Naming the import
     * that was being served at that moment is what identifies it. */
    { static const char *g = 0; static int got = 0;
      if (!got){ got = 1; g = getenv("STACKGUARD"); }
      if (g && (c->esp < 0x04000000u || c->esp > 0x07000000u))
          fprintf(stderr, "\n[stackguard] guest esp=0x%08x out of the boot stack while serving %s!%s"
                  " (nargs=%u, ret=0x%08x, eax=0x%08x ebp=0x%08x)\n",
                  c->esp, e->dll, n, e->nargs, c->eip, c->eax, c->ebp); }
    tl_imp_mod = prev_mod;
    return 1;
}

void win32_init(void){
    /* kill -USR1 <pid> prints every guest thread's eip/esp/ebp + backtrace.
     * The Python host thread stops calling imports when it stalls, and a lifted
     * loop looks exactly like a deadlock in a log with no more lines. */
    { extern void guest_cpu_dump(void); void sigusr1_dump(int);
      signal(SIGUSR1, sigusr1_dump); }
    /* IMPTOP=<seconds>: every N seconds print the imports the guest is calling
     * RIGHT NOW (delta since the previous print).  A stall inside lifted code
     * has no stack to read in a browser or in a logs-only run, and "which
     * import is being hammered" is the first question: it names the loop.
     * Diagnostic only -- the counters are read without atomics on purpose. */
    { const char *e = getenv("IMPTOP");
      if (e && *e){
          extern ImpStat *win32_stat_table(uint32_t *n);
          int secs = atoi(e); if (secs <= 0) secs = 5;
          pthread_t th; static int args[1];
          args[0] = secs;
          extern void *win32_imptop_thread(void *);
          pthread_create(&th, 0, win32_imptop_thread, args);
          pthread_detach(th); } }
    /* W32TRACE=<count> or W32TRACE=<skip>:<count>: print import calls with their
     * call site.  The skip form is what makes the boot traceable: the CRT's
     * _initterm phase spends tens of thousands of calls before WinMain. */
    { const char *e = getenv("W32IP");
      if (e && *e){ const char *colon = strchr(e, ':');
        trace_ip_lo = (uint32_t)strtoul(e, 0, 16);
        trace_ip_hi = colon ? (uint32_t)strtoul(colon + 1, 0, 16) : 0xFFFFFFFFu;
        if (!trace_max) trace_max = 100000u; } }
    { const char *e = getenv("W32TRACE");
      if (e && *e){ const char *colon = strchr(e, ':');
        if (colon){ trace_skip = (uint32_t)strtoul(e, 0, 0); trace_max = (uint32_t)strtoul(colon + 1, 0, 0); }
        else trace_max = (uint32_t)strtoul(e, 0, 0); } }
    g_nimps = g_imp_count + g_srv_imp_count + g_rdx_imp_count + g_swf_imp_count + g_dp_imp_count;
    g_imps = calloc(g_nimps ? g_nimps : 1, sizeof *g_imps);
    memcpy(g_imps, g_imp, g_imp_count * sizeof *g_imps);
    if (g_srv_imp_count) memcpy(g_imps + g_imp_count, g_srv_imp, g_srv_imp_count * sizeof *g_imps);
    if (g_rdx_imp_count) memcpy(g_imps + g_imp_count + g_srv_imp_count, g_rdx_imp, g_rdx_imp_count * sizeof *g_imps);
    if (g_swf_imp_count) memcpy(g_imps + g_imp_count + g_srv_imp_count + g_rdx_imp_count,
                                g_swf_imp, g_swf_imp_count * sizeof *g_imps);
    if (g_dp_imp_count) memcpy(g_imps + g_imp_count + g_srv_imp_count + g_rdx_imp_count + g_swf_imp_count,
                               g_dp_imp, g_dp_imp_count * sizeof *g_imps);
    stat_ = calloc(g_nimps ? g_nimps : 1, sizeof *stat_);
    g_imp_last_ip = calloc(g_nimps ? g_nimps : 1, sizeof *g_imp_last_ip);
    heap_init();
    /* CRTSTEST=1: exercise the MSVCR90 stdio layer before the guest runs. */
    { extern int fileio_crt_selftest(void);
      if (getenv("CRTSTEST")) fileio_crt_selftest();
      /* CRTSELFTEST=1: the same for the MSVCR90 printf family / CRT holes and
       * the wstring methods this round implemented (win32_ext.c / msvcp_str.c). */
      { extern int ext_crt_selftest(void), win32_crt_selftest(void);
        if (getenv("CRTSELFTEST")){ ext_crt_selftest(); win32_crt_selftest(); } } }
    g_hk = calloc(g_nimps ? g_nimps : 1, 1);
    for (uint32_t i=0;i<g_nimps;i++) g_hk[i] = (int8_t)heap_api_kind(g_imps[i].name);
    /* The generated table (impargs.c) records the ARGUMENT COUNT, and win32_call
     * pops 4*nargs after every import.  That is right for __stdcall (the callee
     * cleans), but wrong for __cdecl imports: the lifted call sites already pop
     * the arguments themselves (pop ecx / add esp,N), so cleaning again leaks
     * stack on every call.  MSVC mangles __cdecl as "@@YA..." and __stdcall as
     * "@@YG...": zero the cleanup for __cdecl.  (bf_malloc from MemoryDll was
     * leaking 8 bytes per call, which shifted WinMain's frame and made the
     * launch check read lpCmdLine == NULL.)
     *
     * The SAME holds for a STATIC member function: "?name@class@@CAX..." is
     * static (C) + __cdecl (A) + return type.  `?_Ios_base_dtor` is the one
     * that bit here: the table said 1 argument, win32_call popped it, and every
     * destroyed std::istream/strstreambuf (the .dif font reader) leaked 4 bytes.
     * In 0x101ee423 (LoadDif) the drift moved the /GS epilogue's `pop ebx` one
     * dword up, into the difstream local that starts the frame -- so ebx came
     * back as 0x7037c240, the difstream's vbptr, instead of the FontManager
     * `this` the caller had saved.  LoadFont then registered the font in
     * `.rdata`+0x10 ("a std::map" with root 0) and the map descent spun for the
     * whole timeout.  Measured: ebx=7037c240 at 0x701f1684 before the fix,
     * 0x103ff980 (the real FontManager) after it. */
    for (uint32_t i=0;i<g_nimps;i++){
        const char *nm = g_imps[i].name;
        if (nm && (strstr(nm,"@@YA") || strstr(nm,"@@CA"))) g_imps[i].nargs = 0;
        /* dice_py.dll (module 4) is plain C compiled by MSVC 7.1: EVERY import
         * call site in its lifted code pops its own arguments (`add esp,N`
         * right after the call), i.e. __cdecl.  argcount.py infers the push
         * count, and win32_call popped it again -- measured: PyThreadState_New
         * leaked 4 bytes per import call, the frame's local [ebp-4] was
         * overwritten by the next push (0x1) and PyThreadState_New returned the
         * INTERPRETER pointer instead of the thread state, so Py_Initialize's
         * PyThreadState_Swap() stored the wrong object and every later
         * PyImport_GetModuleDict() found "no module dictionary".  (The
         * __stdcall imports of that DLL -- WSOCK32 -- are not reached by the
         * game scripts; if one ever is, it needs its count back here.) */
        else if (module_of_import(i) == 4) g_imps[i].nargs = 0;
        /* a MSVC C++ name carries its own ABI: derive the count from it */
        if (nm && nm[0] == '?'){
            int na = mang_nargs(nm);
            if (na >= 0){
                if (na != g_imps[i].nargs && getenv("IMPARGS"))
                    fprintf(stderr, "[impargs] %-60.60s table=%d mangled=%d\n",
                            nm, g_imps[i].nargs, na);
                g_imps[i].nargs = na; } }
        /* argcount.py cannot always recover the count from a DLL's ILT and
         * leaves 0 (or a guess) behind.  The callee cleans in __stdcall, so a
         * wrong count shifts the caller's frame on every call: CoCreateInstance
         * (0) leaked 20 bytes and VariantInit (3) *over*-popped 8 in the
         * renderer's DirectX version probe.  These are the Windows APIs whose
         * counts matter here; keep them exact. */
        if (nm){
            static const struct { const char *n; unsigned char a; } fix[] = {
                {"CoCreateInstance",5}, {"CoInitialize",1}, {"CoUninitialize",0},
                {"VariantInit",1}, {"VariantClear",1}, {"VariantCopy",2},
                {"VariantChangeType",4}, {"SysAllocString",1},
                {"SysFreeString",1}, {"SysStringLen",1}, {"StringFromGUID2",3},
                {"WideCharToMultiByte",8}, {"MultiByteToWideChar",6},
                {"_wtoi",0}, {"_wtol",0}, {"atoi",0}, {"atol",0},   /* __cdecl: the call site pops */
                {"vsprintf_s",0}, {"_vsprintf_s",0}, {"vsnprintf",0},   /* __cdecl */
                {"EnumDisplaySettingsA",3}, {"EnumDisplaySettingsExA",4},
                {"EnumDisplaySettingsW",3}, {"ChangeDisplaySettingsA",2},
                /* d3dx9_29 (F2): D3DXAssembleShader has SEVEN stdcall args and
                 * the lifted call site does NOT pop them (0x70023e8d pushes
                 * 7 and returns straight to ebp-relative locals).  With the
                 * generated nargs=0 the stack leaked 28 bytes per assembled
                 * shader, so the frame that ran right after got a shifted
                 * stack.  D3DXCreateBuffer(Size, ppBuffer) = 2. */
                /* W variants of the file API: argcount.py cannot read the
                 * count from kernel32's ILT and leaves 0, and the lifted
                 * __stdcall call sites do not pop, so every call would leak
                 * 4*nargs bytes of guest stack. */
                {"CreateFileW",7}, {"CreateDirectoryW",2}, {"DeleteFileW",1},
                {"MoveFileW",2}, {"CopyFileW",3}, {"FindFirstFileW",2},
                {"FindNextFileW",2}, {"GetCurrentDirectoryW",2},
                {"SHFileOperationW",1}, {"GetFullPathNameW",4},
                {"GetFileAttributesW",1}, {"SetCurrentDirectoryW",1},
                {"RemoveDirectoryW",1},
                {"D3DXAssembleShader",7}, {"D3DXCreateBuffer",2},
                /* d3dx9_29 effects (F3e): 9/10/7/1 stdcall arguments, all
                 * cleaned by the callee - the lifted call site of
                 * D3DXCreateEffect (0x7005b9ff) does NOT pop them (it returns
                 * straight to `mov eax,[ebp-0x14]`), so a wrong count here
                 * shifts the renderer's whole frame. */
                {"D3DXCreateEffect",9}, {"D3DXCreateEffectEx",10},
                {"D3DXCreateEffectCompiler",7}, {"D3DXCreateEffectPool",1},
                /* d3dx9_29, the font/line/texture-info family.  argcount.py
                 * cannot read d3dx9's ILT either, so these were left at 0 and
                 * EVERY call leaked its arguments' worth of guest stack.
                 * Measured with ESPRANGE=0x70037907,0x70037e10: the routine at
                 * 0x10037907 (a /GS+`_EH_prolog` frame, `ret $0x10`) calls
                 * D3DXGetImageInfoFromFileInMemory with THREE stdcall arguments
                 * and got back with esp 0x0c below its own prologue level, so
                 * its inlined epilogue (`pop ecx/edi/esi/ebx`) restored esi from
                 * the wrong slot and handed the caller a stale stack pointer.
                 * The caller (0x10038380, the renderer's texture lookup) then
                 * did `lea 0x1c(%esi)` and ran std::map<string,Texture*>::operator[]
                 * on garbage: 79.7M `??$?M` inside _Lbound, esp constant, no
                 * crash -- the boot stopped on a descent that never ends.
                 * Counts are the stdcall ones from the d3dx9 headers. */
                {"D3DXGetImageInfoFromFileInMemory",3},
                {"D3DXCreateTextureFromFileInMemory",4},
                {"D3DXCreateFontA",12}, {"D3DXCreateLine",2},
                /* card t_7ed88b2a: the procedural-geometry family.  argcount.py
                 * cannot read d3dx9's ILT either, so these were left at 0 and
                 * the lifted call sites do NOT pop (measured: 0x1011a92e ends
                 * straight at `mov eax,[ebp-0x18]`), i.e. every call leaked
                 * 4*nargs bytes of RendDX9's frame.  Counts are the d3dx9 ones:
                 *   D3DXCreateBox(dev,W,H,D,ppMesh,ppAdjacency)            6
                 *   D3DXCreateSphere(dev,Radius,Slices,Stacks,pp,padj)    6
                 *   D3DXCreateCylinder(dev,R1,R2,Len,Slices,Stacks,pp,pa) 8 */
                {"D3DXCreateBox",6}, {"D3DXCreateSphere",6},
                {"D3DXCreateCylinder",8},
                {"D3DXLoadSurfaceFromSurface",8}, {"D3DXLoadSurfaceFromMemory",10},
                {"D3DXCreateTexture",8}, {"D3DXFilterTexture",4}, {"D3DXFillTexture",3},
                {"D3DXFloat32To16Array",3}, {"D3DXGetShaderVersion",1},
                {"D3DXGetShaderConstantTable",2},
                {"D3DXMatrixInverse",3}, {"D3DXMatrixMultiply",3},
                {"D3DXMatrixIdentity",1}, {"D3DXMatrixRotationX",2}, {"D3DXMatrixRotationY",2},
                {"D3DXMatrixPerspectiveLH",6},
                {"D3DXMatrixTranspose",2}, {"D3DXMatrixScaling",4},
                {"D3DXMatrixTranslation",4}, {"D3DXMatrixRotationZ",2},
                {"D3DXMatrixLookAtLH",4}, {"D3DXMatrixOrthoLH",5},
                {"D3DXMatrixOrthoOffCenterLH",7}, {"D3DXMatrixPerspectiveFovLH",5},
                /* LoadLibraryExA(name, hFile, flags) is __stdcall with THREE
                 * args; argcount.py cannot read kernel32's ILT and left 0, so
                 * every call leaked 12 bytes of guest stack and the caller
                 * (sub_00869dcc, 0x869e29, the psapi.dll probe) continued with
                 * a shifted frame.  LoadLibraryW is 1, like LoadLibraryA. */
                {"LoadLibraryExA",3}, {"LoadLibraryExW",3}, {"LoadLibraryW",1},
                /* SetProcessWorkingSetSize(hProcess, dwMin, dwMax) is __stdcall
                 * with THREE args and the exe calls it from LevelManager::
                 * startLevel 0x514bd6/0x514bdd (`push -1; push -1; call
                 * GetCurrentProcess; push eax; call [0x12b9330]`), which does
                 * NOT pop them.  impargs.c has 0, so the guest leaked 12 bytes
                 * of the caller's frame on that one call -- measured with the
                 * REGRANGE probe: esp-ebp went from 0xfffffe44 (canonical, the
                 * __EH_prolog3 0x8adf27 level) to 0xfffffe38 right after
                 * 0x514be3 and stayed there.  The startLevel epilogue at
                 * 0x515615 (`pop ecx; pop edi; pop esi; pop ebx`) then read
                 * the shifted slots and handed loadLevel esi=0xffffffff,
                 * ebx=0x19358983, edi=0xffffffff -- so Game::loadLevel's
                 * `cmp [esi+0x9c],bl` at 0x4e9339 touched 0xFFFFFFFF and
                 * crossed the end of g_mem. */
                {"SetProcessWorkingSetSize",3},
                /* USER32 wsprintfW/A are __cdecl variadic: the call site at
                 * 0x4096e8 does `add esp,0x20` itself, so popping the table's
                 * 8 arguments here would corrupt the caller's stack by 32
                 * bytes.  FindWindowExA is __stdcall with 4. */
                {"wsprintfW",0}, {"wsprintfA",0}, {"wvsprintfW",0},
                {"FindWindowExA",4}, {"FindWindowA",2},
                {"FindWindowExW",4}, {"FindWindowW",2},
                /* ADVAPI32 Crypt* (card t_31f52e70): argcount.py cannot read
                 * advapi32's ILT and left all three at 0, while the lifted call
                 * sites do NOT pop (they return straight to the next local /
                 * epilogue).  Measured pushes: 5 at 0x4b69f7 (flags, provtype,
                 * provider, container, &phProv), 3 at 0x4b6ae4 (pbBuffer, dwLen,
                 * hProv) and 2 at 0x4b4a75 (dwFlags, hProv).  With 0 the guest
                 * leaked 20/12/8 bytes per call -- the drift class of bug. */
                {"CryptAcquireContextA",5}, {"CryptGenRandom",3},
                {"CryptReleaseContext",2},
                /* WINHTTP.dll (card t_31f52e70, second wall): every count was 0
                 * and no call site pops, so a reachable WinHttp call would leak
                 * its arguments' worth of guest stack on every use.  Counts are
                 * the WinHTTP ones, verified against each push sequence in
                 * bfheroes.exe (addresses in the block comment by http_call). */
                {"WinHttpOpen",5}, {"WinHttpConnect",4}, {"WinHttpSetTimeouts",5},
                {"WinHttpOpenRequest",7}, {"WinHttpSendRequest",7},
                {"WinHttpAddRequestHeaders",4}, {"WinHttpReceiveResponse",2},
                {"WinHttpReadData",4}, {"WinHttpSetOption",4},
                {"WinHttpCrackUrl",4}, {"WinHttpCloseHandle",1},
                /* WS2_32 / NETAPI32 (card t_1842e036).  argcount.py cannot read
                 * ws2_32's ILT for the event and overlapped calls and left them
                 * at 0, and WSASetLastError at 0 as well; every ws2_32/netapi32
                 * function is __stdcall and NO call site pops, so each of these
                 * leaked 4*nargs bytes of the caller's frame -- the drift class
                 * of bug that broke the earlier rounds.  Counts are the Winsock
                 * 2 ones; the ones the front end actually reaches in the gate
                 * (WSAStartup, WSAWaitForMultipleEvents, WSAResetEvent,
                 * Netbios) were verified against their call sites
                 * (0x008ac2ce pushes 2, 0x008ac1b2 pushes 5, 0x008ac203 pushes
                 * 1, 0x009f32b9 pushes 1).  WSAStartup/Netbios/WSACreateEvent
                 * were already right in imparts.c. */
                {"WSASetLastError",1}, {"WSAWaitForMultipleEvents",5},
                {"WSAResetEvent",1}, {"WSASetEvent",1}, {"WSACloseEvent",1},
                {"WSACreateEvent",0}, {"WSAGetOverlappedResult",5},
                {"WSARecv",7}, {"WSARecvFrom",9},
                /* card t_78954595: HGLOBAL/stream/GDI+ do caminho de decoracao
                 * MFC (exe 0x6622ac..0x6627e8) e os one-shots do CRT.  Todos
                 * __stdcall com a contagem da Win32 e nenhum call site liftado
                 * desempilha (medido: o call site de GlobalAlloc faz
                 * `push size; push 0x42; call` e continua, e o de
                 * CreateStreamOnHGlobal empilha 3 e testa eax em seguida). */
                {"CreateStreamOnHGlobal",3},
                {"GdipAlloc",1}, {"GdipFree",1},
                {"GdipCreateBitmapFromStream",2}, {"GdipCreateBitmapFromStreamICM",2},
                {"GdipCloneImage",2}, {"GdipDisposeImage",1},
                {"GdipGetImageWidth",2}, {"GdipGetImageHeight",2},
                {"GdipCreateFromHDC",2}, {"GdipDeleteGraphics",1},
                {"GdipDrawImageRectI",6},
                {"DisableThreadLibraryCalls",1},
                {"signal",0},          /* __cdecl: o call site desempilha */
            };
            for (unsigned k = 0; k < sizeof fix / sizeof *fix; k++)
                if (!strcmp(nm, fix[k].n)) g_imps[i].nargs = fix[k].a;
            /* F5 (R35).  The last imports that still fell through to the
             * generic stub.  Same drift class as everything above:
             * argcount.py cannot read these DLLs' ILT and left 0, no lifted
             * call site pops (they are __stdcall), so every call leaked its
             * arguments' worth of the caller's frame.  Counts are the Win32
             * ones.  gen/rdx/impargs.c also carries two wrong values of its own
             * (GlobalMemoryStatusEx=2, StringFromGUID2=1); this loop runs over
             * g_nimps (exe + server + renderer + swiffplayer), so it is what
             * corrects them too.
             *
             * Grouped because the window-decoration one-shots (B) change which
             * code path the MFC layer takes, and NOF5=<letters> is how each
             * group was bisected against the F4 build (see R35_EVIDENCIA.md).
             * NOF5=B restores exactly the pre-F5 behaviour for that group. */
            { static const struct { const char *n; unsigned char a; const char *g; } fix5[] = {
                /* A: renderer (RendDX9) and the window metrics it reads */
                {"GlobalMemoryStatusEx",1,"A"}, {"StringFromGUID2",3,"A"},
                {"InflateRect",3,"A"},
                /* B: window decoration / GDI handles */
                {"GlobalAlloc",2,"B"}, {"GlobalLock",1,"B"}, {"GlobalUnlock",1,"B"},
                {"GlobalFree",1,"B"}, {"GlobalSize",1,"B"}, {"GlobalHandle",1,"B"},
                {"CreateSolidBrush",1,"B"}, {"CreatePen",2,"B"},
                {"CreateRoundRectRgn",6,"B"}, {"CreateRectRgn",4,"B"},
                {"SetWindowRgn",3,"B"},
                /* C: input / USER32 */
                {"GetKeyState",1,"C"}, {"GetAsyncKeyState",1,"C"},
                {"RegisterWindowMessageA",1,"C"}, {"RegisterWindowMessageW",1,"C"},
                /* D: CRT / init one-shots */
                {"FindFirstChangeNotificationA",3,"D"}, {"FindNextChangeNotification",1,"D"},
                {"FindCloseChangeNotification",1,"D"},
                {"_splitpath",0,"D"}, {"_malloc_crt",0,"D"},      /* __cdecl */
            };
              for (unsigned k = 0; k < sizeof fix5 / sizeof *fix5; k++)
                  if (!strcmp(nm, fix5[k].n) && !f5_group_off(fix5[k].g))
                      g_imps[i].nargs = fix5[k].a; }
            /* PCRegExp.dll (card t_78954595).  PME's members are __thiscall
             * (`this` in ecx, declared arguments on the stack, callee pops) and
             * argcount.py cannot read that out of the DLL's ILT, so the table
             * kept 0 and every call would leak its arguments -- the drift class
             * of bug.  Counts from the game's own call sites: match(str,off)
             * pushes 2 (RendDX9 0x10066371/0x10066375), operator[](idx) pushes 2
             * (0x100663a2/0x100663a6), ctor(PBD,string) 2 (0x10067844/0x1006784a),
             * ctor(string,string) 2, the copy ctor 1, dtor/reset/IsValid 0,
             * getMarkers(uint) 1, options getter 0 / setter 1. */
            if (nm && g_imps[i].dll && !strcmp(g_imps[i].dll, "PCRegExp.dll")){
                unsigned char na = 0;
                if      (!strncmp(nm, "?match@PME", 10))      na = 2;
                else if (!strncmp(nm, "??APME", 6))           na = 2;
                else if (!strncmp(nm, "??0PME", 6))           na = strstr(nm, "ABV0@@Z") ? 1 : 2;
                else if (!strncmp(nm, "?getMarkers@PME", 15)) na = 1;
                else if (!strncmp(nm, "?options@PME", 12))    na = strstr(nm, "QAEX") ? 1 : 0;
                else                                          na = 0;
                g_imps[i].nargs = na;
            }
            /* MSVCR90 IS C: every one of its exports is __cdecl, so the LIFTED
             * call site pops the arguments itself (the guest's own `pop ecx` /
             * `add esp,N`, which the lift reproduces) and win32_call must pop
             * nothing.  argcount.py still fills the count from the ILT, and
             * using it here over-popped 4*nargs bytes on every call: _onexit(1)
             * inside _atexit drifted __SEH_prolog4's frame by 4, and
             * __SEH_epilog4 then restored esi from the wrong slot (esi=0).  The
             * caller's `mov ecx,eax` handed that 0 to std::_Tree::insert as the
             * map pointer, and the descent in _Tree::insert looped forever on
             * node 0 (no _Isnil set at 0x2d) — the "sub_00832b3b wall" of F3b.
             * The few __stdcall functions in the CRT (throw / SEH handlers) are
             * never returned into through this table. */
            if (g_imps[i].dll && !strcmp(g_imps[i].dll, "MSVCR90.dll")
                && !strstr(nm, "@@YG"))
                g_imps[i].nargs = 0;
            /* MSVCP90 methods are __thiscall: `this` in ecx and the declared
             * arguments on the stack, which the CALLEE pops.  argcount.py
             * cannot read the count out of a DLL import and leaves 0, so each
             * call leaked its arguments' worth of guest stack.  Inside a
             * std::vector fill loop that is fatal: ?swap@ leaked 4 bytes per
             * element, the SEH frame drifted 16 bytes, and __SEH_epilog4 then
             * restored ebx/esi/edi from the wrong slots. */
            if (nm && strstr(nm, "?swap@?$basic_string") && strstr(nm, "QAEXAAV12@@Z"))
                g_imps[i].nargs = 1;
            /* Same blind spot for the other MSVCP90 methods whose mangled
             * parameter list argcount.py cannot read (it leaves 0 = cdecl).
             * A zero there leaks 4 bytes per call: the wstring _Construct
             * pushed the allocator count, ?allocate@ popped nothing, and the
             * caller's POp edi/esi then read the leaked count/garbage -
             * edi=0x0F (the character count) went on to be called as the
             * MultiByteToWideChar pointer, the conversion produced nothing
             * and the boot asked FindFirstFileW(""). */
            else if (nm && strstr(nm, "?allocate@?$allocator@"))   g_imps[i].nargs = 1;
            else if (nm && strstr(nm, "?deallocate@?$allocator@")) g_imps[i].nargs = 2;
            else if (nm && strstr(nm, "?_Tidy@?$basic_string"))    g_imps[i].nargs = 2;
            /* Methods that return a class BY VALUE take the hidden return
             * pointer as their first stack argument (__thiscall, callee pops):
             * ?begin@/?end@ of a basic_string return a _String_const_iterator
             * (two pointers) that way.  With 0 the caller's `pop`/frame drift
             * desynchronised every later call in the function. */
            else if (nm && (strstr(nm, "?begin@?$basic_string") || strstr(nm, "?end@?$basic_string")
                            || strstr(nm, "?cbegin@?$basic_string") || strstr(nm, "?cend@?$basic_string")))
                g_imps[i].nargs = 1;
            /* operator+= is __thiscall with ONE stack argument, and its epilogue
             * in the real msvcp90.dll is `ret 4` (measured: RVA 0x9189 for
             * basic_string<char>::operator+=(const char*), 0x17fbf for the
             * wchar_t overload, and the copy overload returns `ret 4` three
             * times in a row).  gen_import_args.py left these out ("ambiguous")
             * and so did msvcp_args.h, so the table kept 0 -- and with 0 the
             * HLE popped NOTHING, leaving each pushed argument on the guest
             * stack.  Measured cost: two `s += "/"` / `s += "mod.desc"` calls in
             * sub_004ae8fd drifted its frame by 8 bytes, its epilogue restored
             * edi from the wrong slot (edi := 0x00d52dc0, the "/" literal), and
             * the ModInfo scan then pushed a mod entry into a "vector" at
             * 0x00d52dc8 (inside the .rdata string table) -- _Buy asked for
             * 1.65 GB, the arena returned NULL and std::bad_alloc ended the
             * boot. */
            else if (nm && strstr(nm, "??Y?$basic_string@")
                     && (strstr(nm, "@QAEAAV01@PBD@Z") || strstr(nm, "@QAEAAV01@PBG@Z")
                         || strstr(nm, "@QAEAAV01@ABV01@@Z")))
                g_imps[i].nargs = 1;
            /* The values above are hand fixes; msvcp_args.h is the systematic
             * answer and wins.  It holds, for every C++ import, the number of
             * stack dwords the CALLEE pops, read from that export's own
             * epilogue in the real msvcp90.dll (`ret N`), with __cdecl mapped
             * to 0 because the lifted call site pops those itself.  argcount.py
             * cannot read a __thiscall count out of a DLL's ILT and leaves 0,
             * and every wrong count here drifts the guest's frame by 4 bytes
             * per call.  Regenerate with tools/gen_import_args.py.
             *
             * MSVCR90 gets the same treatment for its C-LINKAGE exports only
             * (names with no '?' mangling): a plain C name carries no calling
             * convention, so the generator used to assume __cdecl and write 0
             * for all of them.  Measurement says otherwise for a handful --
             * `_CxxThrowException` ends with `leave; ret 8` (__stdcall), so the
             * HLE must pop 2 dwords or every throw leaves 8 bytes on the guest
             * stack and the caller's epilogue restores ebp/esi/edi from the
             * wrong slots.  The mangled MSVCR90 names keep the existing rule
             * (`nargs = 0` above): they are the CRT's own C++ helpers and were
             * verified in this boot's measured history. */
            if (nm && g_imps[i].dll
                && (!strcmp(g_imps[i].dll, "MSVCP90.dll")
                    || (!strcmp(g_imps[i].dll, "MSVCR90.dll") && nm[0] != '?'))
                && !getenv("NO_MSARGS")){
                unsigned char gen = g_imps[i].nargs;
                for (uint32_t k = 0; k < G_MSARGS_N; k++)
                    if (!strcmp(g_msargs[k].name, nm)){
                        g_imps[i].nargs = g_msargs[k].nargs;
                        if (getenv("MSARGS") && gen != g_msargs[k].nargs)
                            fprintf(stderr, "[msargs] %-64.64s %u -> %u\n", nm, gen, g_msargs[k].nargs);
                        break; }
            }
        }
    }
    g_hk_heapalloc = heap_api_kind("HeapAlloc");
    /* CRYPTSELFTEST=1: after the table fixes above, so the check reads the real
     * nargs the dispatcher will use.  A fake CPU is enough: the handlers only
     * touch eax/esp, and win32_set_last_error is null-guarded on fs_base. */
    if (getenv("CRYPTSELFTEST")){
        CPU cpu0; memset(&cpu0, 0, sizeof cpu0);
        cpu0.fs_base = 0x00c00000u;
        crypt_selftest(&cpu0);
    }
    /* STRNCPYSELFTEST=1 (card t_29368737): MSVCR90!strncpy_s through the real
     * dispatcher -- HERE and not with CRTSELFTEST, because win32_call reads
     * stat_/g_hk and the MSVCR90 nargs rule, which are only final after the
     * loops above (before them, g_hk is NULL and win32_call faults at
     * addr=idx, measured 0x155 = idx 341). */
    if (getenv("STRNCPYSELFTEST")){
        CPU cpu0; memset(&cpu0, 0, sizeof cpu0);
        cpu0.fs_base = 0x00c00000u;
        strncpy_s_selftest(&cpu0);
    }
    if (getenv("HTTPSELFTEST")){
        CPU cpu0; memset(&cpu0, 0, sizeof cpu0);
        cpu0.fs_base = 0x00c00000u;
        http_selftest(&cpu0);
    }
    /* WS2SELFTEST=1 (card t_1842e036): the ws2_32/netapi32 calls the front end's
     * net threads make, through the real handlers and with the pop counts taken
     * FROM THE TABLE (bfh_winsock.c). */
    if (getenv("WS2SELFTEST")){
        extern int winsock_selftest(CPU *);
        CPU cpu0; memset(&cpu0, 0, sizeof cpu0);
        cpu0.fs_base = 0x00c00000u;
        winsock_selftest(&cpu0);
    }
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts);
    tick0 = (uint64_t)ts.tv_sec*1000 + ts.tv_nsec/1000000;
    /* The command line lives in the runtime's own scratch, NOT in the guest
     * heap arena: gheap_alloc handed it 0x10000000 (the arena base) and the
     * guest heap reuses that range, so the bytes were zeroed a few calls
     * later -- measured: `strstr("+sessionId")` first got "+gameMode=1"
     * (already truncated) and then "" (acmdln@0x0F020020 still pointed there).
     * A fixed scratch address outside every allocator cannot be re-used. */
    g_cmdline = 0x0F010000u;
    mem_commit(g_cmdline, 512);                 /* card t_cd63d679: console commands need room */
    memset(g_mem + g_cmdline, 0, 512);
    strcpy((char*)(g_mem+g_cmdline), "bfheroes.exe +sessionId=0 +gameMode=1");
    { const char *v = getenv("BFH_CMDLINE");   /* test-only: another command line */
      if (v && *v){ snprintf((char*)(g_mem+g_cmdline), 512, "%s", v);
                    fprintf(stderr, "[cmdline] \"%s\"\n", (char*)(g_mem+g_cmdline)); } }
    /* fill the IAT with magic addresses */
    for (uint32_t i=0;i<g_imp_count;i++){
        /* Data imports (a DLL's exported VARIABLE): the IAT slot must hold the
         * guest ADDRESS of the variable, not the call magic - the CRT reads it
         * as `mov eax,[iat]; mov eax,[eax]`. */
        const char *nm = g_imp[i].name;
        if (!strcmp(nm,"_adjust_fdiv")){ mem_commit(0x0F030000u,4); MR32(0x0F030000u)=0; MR32(g_imp[i].iat)=0x0F030000u; }
        /* _acmdln IS the variable (char *), not a function: the IAT slot must
         * hold its ADDRESS, and the variable itself must hold the command
         * line.  The old binding added an extra hop (IAT -> 0x0F030010 ->
         * 0x0F020020) that was never initialised, so __tmainCRTStartup's
         * `mov eax,[iat]; mov esi,[eax]` handed WinMain the address of the
         * variable as lpCmdLine and the launch check (strstr(lpCmdLine,
         * "+sessionId")) saw garbage. */
        else if (!strcmp(nm,"_acmdln")||!strcmp(nm,"_wcmdln")){ mem_commit(0x0F020020u,4); MR32(0x0F020020u)=g_cmdline; MR32(g_imp[i].iat)=0x0F020020u; }
        /* std::string::npos / std::wstring::npos are exported VARIABLES, and
         * the engine compares a size_type against them straight through the
         * IAT: `mov ecx,[iat]; cmp eax,[ecx]`.  Bound as a call magic the slot
         * pointed at uncommitted memory (0), so the compare never matched and
         * a `while (s.find("//") != npos) s.erase(p,1)` loop spun forever
         * (sub_008592ae). */
        else if (strstr(nm, "?npos@?$basic_string")){
            uint32_t a = 0x0F030200u; mem_commit(a, 4); MR32(a) = 0xFFFFFFFFu;
            MR32(g_imp[i].iat) = a; }
        else if (!strcmp(nm,"_fmode")){ mem_commit(0x0F030020u,4); MR32(0x0F030020u)=0; MR32(g_imp[i].iat)=0x0F030020u; }
        else if (!strcmp(nm,"_commode")){ mem_commit(0x0F030024u,4); MR32(0x0F030024u)=0; MR32(g_imp[i].iat)=0x0F030024u; }
        else if (!strcmp(nm,"__argv")){ uint32_t a=0x0F030040u; mem_commit(a,0x100);
            MR32(a)=0x0F030050u; MR32(0x0F030050u)=g_cmdline; MR32(0x0F030054u)=0; MR32(g_imp[i].iat)=a; }
        /* STATIC imports of a LIFTED module (dice_py.dll): the slot must hold
         * the module's own export address -- for a function that is the lifted
         * body, for an exported DATA object (_Py_NoneStruct, PyExc_*,
         * PyInt_Type, PyImport_Inittab, ...) it is the address inside the
         * mapped image, which is what the CRT's `mov eax,[iat]` expects. */
        else if (!strncasecmp(g_imp[i].dll, "dice_py", 7)){
            uint32_t b = module_by_name("dice_py.dll");
            uint32_t ex = b ? module_proc_name(b, nm) : 0;
            if (ex) MR32(g_imp[i].iat) = ex;
            else { MR32(g_imp[i].iat) = IMP_MAGIC + i;
                   if (getenv("DPDBG")) fprintf(stderr, "[dice_py] no export for import '%s' (module base 0x%08x)\n", nm, b); } }
        else MR32(g_imp[i].iat) = IMP_MAGIC + i;
    }
    com_init();
    /* FONTSELFTEST=1: call the ID3DXFont object through com_call (the same entry
     * the guest's `call [vtbl+0x38]` reaches) and check values read back and the
     * ESP delta per slot.  Needs the COM vtables, so it runs after com_init. */
    { extern int com_font_selftest(void); if (getenv("FONTSELFTEST")) com_font_selftest(); }
    /* IATDBG=1: after binding, show what a few IAT slots hold.  A slot that is
     * still 0 is an import that was never bound, and the lifted code calls it
     * as address 0 (dispatch_indirect then swallows the call and leaves the
     * pushed arguments on the stack). */
    { const char *w = getenv("IATWHO");
      if (w){ /* lista separada por virgula: IATWHO=12b9578,12b957c,... */
          char buf[512]; snprintf(buf, sizeof buf, "%s", w);
          for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")){
              uint32_t want = (uint32_t)strtoul(tok, 0, 16);
              for (uint32_t i = 0; i < g_imp_count; i++)
                  if (g_imp[i].iat == want) fprintf(stderr,"[iatwho] slot %08x = %s!%s idx=%u nargs=%u\n", want, g_imp[i].dll, g_imp[i].name, i, g_imp[i].nargs);
          } } }
    if (getenv("IATDBG")){
        for (uint32_t i = 0; i < g_imp_count; i++)
            if (!MR32(g_imp[i].iat) && g_imp[i].name && strstr(g_imp[i].name, "basic_string"))
                fprintf(stderr, "[iatdbg] slot %08x is ZERO after bind: %s!%s (idx %u)\n",
                        g_imp[i].iat, g_imp[i].dll, g_imp[i].name, i);
        fprintf(stderr, "[iatdbg] 0x12b9540 = %08x   0x12b9510 = %08x   0x12b9514 = %08x\n",
                MR32(0x12b9540u), MR32(0x12b9510u), MR32(0x12b9514u));
    }
    { void watchdog_start(void); watchdog_start(); }      /* NFSU2_WATCHDOG */
    /* addresses to read later for diagnosing the CRT heap mode */
    fprintf(stderr,"win32: %u imports bound to the IAT\n", g_imp_count);
    if (g_srv_imp_count) fprintf(stderr,"win32: server.dll lifted into this build (%u imports, bound when it is loaded)\n", g_srv_imp_count);
}

/* IMPTOP: the imports being hammered right now (see win32_init).  Prints the
 * delta since the previous tick, so a loop that alternates between two imports
 * shows both, and names the guest call site of the top one. */
ImpStat *win32_stat_table(uint32_t *n){ *n = g_nimps; return stat_; }
void *win32_imptop_thread(void *a0){
    int secs = *(int *)a0;
    uint32_t *prev = calloc(g_nimps ? g_nimps : 1, sizeof *prev);
    for (;;){
        struct timespec ts = { secs, 0 };
        nanosleep(&ts, 0);
        if (!prev || !stat_) continue;
        uint32_t top[6] = {0}, tn[6] = {0};
        uint64_t tot = 0;
        for (uint32_t i = 0; i < g_nimps; i++){
            uint32_t c = stat_[i].calls, d = c - prev[i];
            prev[i] = c; tot += d;
            for (int k = 0; k < 6; k++)
                if (d > tn[k]){
                    for (int j = 5; j > k; j--){ tn[j] = tn[j-1]; top[j] = top[j-1]; }
                    tn[k] = d; top[k] = i; break; } }
        if (!tot) continue;
        fprintf(stderr, "[imptop] %llu calls in %ds:", (unsigned long long)tot, secs);
        for (int k = 0; k < 6 && tn[k]; k++)
            fprintf(stderr, " %s=%u%s", g_imps[top[k]].name, tn[k],
                    k < 3 ? "" : "");
        fprintf(stderr, " | sites:");
        for (int k = 0; k < 3 && tn[k]; k++)
            fprintf(stderr, " %s@%08x", g_imps[top[k]].name,
                    g_imp_last_ip ? g_imp_last_ip[top[k]] : 0u);
        fprintf(stderr, "\n"); }
    return 0;
}

/* The safe subset of win32_report(): every import that was CALLED and answered
 * by the default stub.  A stub returning 0 looks like success for a pointer
 * test and like "equal" for a comparison, so this list is where a silent
 * semantic bug hides -- and it is safe to call from the exit path, unlike the
 * full report (heap/res/audio state may already be gone). */
void win32_unimpl_report(void){
    fprintf(stderr, "\n=== NOT IMPLEMENTED (called, a stub returned 0) ===\n");
    for (uint32_t i=0;i<g_nimps;i++)
        if (stat_[i].unimpl)
            fprintf(stderr, "  %-12s %-44s %u times\n", g_imps[i].dll, g_imps[i].name, stat_[i].unimpl);
}

void win32_report(void){
    fprintf(stderr,"\n=== WIN32 LAYER ===\n");
    fprintf(stderr,"  import calls in total : %llu\n",(unsigned long long)g_win32_calls);
    fprintf(stderr,"  not implemented       : %llu\n",(unsigned long long)g_win32_unimpl);
    /* the most called unimplemented ones */
    fprintf(stderr,"  guest threads : %llu started, %llu exited\n",
            (unsigned long long)win32_ext_threads(),(unsigned long long)win32_ext_threads_exited());
    fileio_report();
    heap_report();
    winsock_report();
    { extern void win32_obj_report(void); win32_obj_report(); }
    { extern void res_report(void); res_report(); }
    { extern void overrides_report(void); overrides_report(); }
    module_report(); modheap_report();
    enh_report();
    { extern void d3dx_hle_report(void); d3dx_hle_report(); }
    fprintf(stderr,"  --- NOT IMPLEMENTED (called, a stub returned) ---\n");
    for (uint32_t i=0;i<g_nimps;i++)
        if (stat_[i].unimpl)
            fprintf(stderr,"    %s%-14s %-32s %u times\n", i >= g_imp_count ? "server!" : "", g_imps[i].dll, g_imps[i].name, stat_[i].unimpl);
    fprintf(stderr,"  --- 15 MOST CALLED ---\n");
    for (int k=0;k<15;k++){
        uint32_t best=0, bi=0;
        for (uint32_t i=0;i<g_nimps;i++) if (stat_[i].calls>best){ best=stat_[i].calls; bi=i; }
        if(!best) break;
        fprintf(stderr,"    %-14s %-32s %u\n", g_imps[bi].dll, g_imps[bi].name, best);
        stat_[bi].calls = 0;
    }
    int shown=0;
    for (uint32_t i=0;i<g_nimps && shown<15;i++)
        if (stat_[i].calls){
            /* we do not know whether it was handled; just show the frequently called ones */
        }
    for (uint32_t i=0;i<g_nimps;i++)
        if (stat_[i].calls>1 && shown<15){ fprintf(stderr,"    %-30s %u times\n", g_imps[i].name, stat_[i].calls); shown++; }
}
