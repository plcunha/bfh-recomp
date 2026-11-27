/* F2 harness: load the lifted renddx9.dll (0x70000000) as a second guest
 * module and drive its own D3D9 path — the renderer's code calls
 * Direct3DCreate9 / CreateDevice / Present through the runtime's HLE. */
#include "cpu.h"
#include "decls.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <setjmp.h>
#include <sys/mman.h>
#include <stdint.h>
#include <execinfo.h>

static CPU cpu; static CPU *const c = &cpu;      /* the guest CPU (declared before
                                                  * the SIGSEGV handler uses it) */
static void bfh_segv(int sig, siginfo_t *si, void *uc){
    (void)uc;
    uintptr_t a = (uintptr_t)si->si_addr, base = (uintptr_t)g_mem;
    if (a >= base && a < base + GSZ){
        uintptr_t pg = a & ~(uintptr_t)4095;
        if (mprotect((void*)pg, 4096, PROT_READ|PROT_WRITE) == 0) return;
    }
    { /* not guest memory (or not committable): show where before dying */
      void *bt[24]; int n = backtrace(bt, 24);
      fprintf(stderr, "\n[fatal] SIGSEGV sig=%d addr=%p g_mem=%p GSZ=0x%x\n", sig, si->si_addr, (void*)g_mem, (unsigned)GSZ);
      { extern int com_last_method(void); extern const char *com_last_name(void);
        fprintf(stderr, "[fatal] guest eip=0x%08x esp=0x%08x last COM=%s m%d\n", cpu.eip, cpu.esp, com_last_name(), com_last_method()); }
      backtrace_symbols_fd(bt, n, 2); }
    signal(sig, SIG_DFL); raise(sig);
}
int  mem_load_pe(const char *path);
void mem_init(void);
void mem_commit(uint32_t addr, uint32_t size);
void dispatch_init(void);
void win32_init(void);
void fileio_set_root(const char*);
uint32_t com_scratch(uint32_t n);
uint32_t com_new_service_locator(void);
uint32_t call_guest(CPU *c, uint32_t fn, int nargs, const uint32_t *args);
uint32_t module_map_for_test(const char *name);
void module_report(void);

#define TEB_BASE 0x00C00000u
#define PEB_BASE 0x00C10000u
#define STACK_LO 0x05000000u
#define STACK_HI 0x05FF0000u
#define RDX_INITDLL   0x7020b3e7u
#define RDX_RENDERER  0x7002484c      /* renderer create/init method (this=ecx, arg=locator) */
#define RDX_POSTD3D   0x700032b5u     /* called right after Direct3DCreate9 */
#define RDX_VTABLE    0x702d5cd4u     /* RendDX9::`vftable' (RTTI: .?AVRendDX9@dx9rend@hfe@dice@@) */
#define RDX_CTOR      0x70002950u     /* RendDX9::RendDX9() (sets the vtable, inits members) */

static jmp_buf f2_jb;
void f2_stop_hook(void){ longjmp(f2_jb, 1); }   /* called from com.c CreateDevice */

int main(int argc, char **argv){
    const char *exe = "/root/bfh-work/poc/game/bfheroes.exe";
    if (!getenv("F2NOFAULT")){
    struct sigaction sa; memset(&sa,0,sizeof sa);
    sa.sa_sigaction = bfh_segv; sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV,&sa,0); sigaction(SIGBUS,&sa,0); }

    mem_init();
    if (mem_load_pe(exe)) { fprintf(stderr,"mem_load_pe failed\n"); return 1; }
    mem_commit(TEB_BASE, 0x20000);
    mem_commit(PEB_BASE, 0x1000);
    mem_commit(STACK_LO, STACK_HI - STACK_LO);
    fileio_set_root(exe);
    if (!getenv("F2_NODISPATCH")) dispatch_init();
    win32_init();

    MR32(TEB_BASE+0x00) = 0xFFFFFFFFu;
    MR32(TEB_BASE+0x04) = STACK_HI;
    MR32(TEB_BASE+0x08) = STACK_LO;
    MR32(TEB_BASE+0x18) = TEB_BASE;
    MR32(TEB_BASE+0x2C) = TEB_BASE+0x1000;
    MR32(TEB_BASE+0x30) = PEB_BASE;
    MR32(PEB_BASE+0x08) = 0x00400000u;
    memset(&cpu,0,sizeof cpu);
    cpu.esp = STACK_HI - 0x1000u; cpu.fcw = 0x027f;
    cpu.fs_base = TEB_BASE; cpu.gs_base = TEB_BASE;

    { extern void com_set_cpu(CPU*); com_set_cpu(c); }
    uint32_t base = module_map_for_test("renddx9.dll");
    if (!base){ fprintf(stderr,"[f2] renddx9.dll not mapped\n"); return 1; }
    fprintf(stderr,"[f2] renddx9.dll mapped at 0x%08x\n", base);

    uint32_t loc = com_new_service_locator();
    fprintf(stderr,"[f2] service locator 0x%08x\n", loc);

    const uint32_t a1[1] = { loc };
    fprintf(stderr,"[f2] ---- initDll(0x%08x) ----\n", loc);
    uint32_t ok = call_guest(c, RDX_INITDLL, 1, a1);
    fprintf(stderr,"[f2] initDll -> %u  (module registry count=0x%08x)\n", ok, MR32(0x70440538u));

    /* the renderer object the exe would new: a zeroed block, this in ecx.
     * [obj] must be the class's vtable (RendDX9::`vftable' @ 0x702d5cd4, found
     * through the RTTI descriptor .?AVRendDX9@dx9rend@hfe@dice@@): the renderer
     * calls back into its own virtual methods (slot 0x48 = 0x70008f21) while
     * creating the device, and a zeroed vptr made those calls land on 0. */
    uint32_t obj = com_scratch(0x1000);
    memset(g_mem + obj, 0, 0x1000);
    MR32(obj) = RDX_VTABLE;
    if (getenv("F2CTOR")){           /* run the real constructor first */
        fprintf(stderr, "[f2] ---- RendDX9 ctor 0x%08x (this=0x%08x) ----\n", RDX_CTOR, obj);
        c->ecx = obj;
        call_guest(c, RDX_CTOR, 1, (const uint32_t[]){ 0 });
        fprintf(stderr, "[f2] ctor returned; [obj]=0x%08x [obj+8]=0x%08x\n", MR32(obj), MR32(obj+8));
    }
    c->ecx = obj;
    fprintf(stderr,"[f2] ---- renderer method 0x%08x (this=0x%08x) ----\n", RDX_RENDERER, obj);
    call_guest(c, RDX_RENDERER, 2, (const uint32_t[]){ 0, 0 });
    fprintf(stderr, "[f2] after init: g[0x7043d060]=0x%08x [obj]=0x%08x [obj]=0x%08x vt48=0x%08x\n",
            MR32(0x7043d060u), MR32(obj), MR32(MR32(0x7043d060u)), MR32(MR32(MR32(0x7043d060u))+0x48u));
    /* the renderer creates the IDirect3D9 in that method; hand it the HLE one
     * (as if the settings path had run) and let Renderer::Init(0x700032b5)
     * drive CreateDevice through the renderer's own code. */
    { extern uint32_t com_direct3dcreate9(void); extern uint32_t com_device_obj(void);
      /* The init method stores `this` in the module's global singleton
       * (0x7043d060) at 0x70024da8, right before Direct3DCreate9 — but only on
       * the branch where the host settings object exists.  We bring the module
       * up without the exe's SettingsRepostitory, so publish the same global
       * ourselves: the renderer reads it for its own virtual calls
       * ([g]->[vtable+0x48] in 0x7002a299). */
      MR32(0x7043d060u) = obj;
      fprintf(stderr, "[f2] g_singleton 0x7043d060 = 0x%08x (vtable 0x%08x)\n", obj, MR32(obj));
      MR32(obj + 8) = com_direct3dcreate9();
      fprintf(stderr, "[f2] [obj+8] = IDirect3D9 0x%08x; calling Renderer::Init\n", MR32(obj + 8));
      c->ecx = obj;
      if (setjmp(f2_jb) == 0){
          call_guest(c, RDX_POSTD3D, 2, (const uint32_t[]){ 0, 0 });
          fprintf(stderr, "[f2] Renderer::Init returned\n");
      } else {
          fprintf(stderr, "[f2] stopped right after the renderer created its device\n");
      }
      fprintf(stderr, "[f2] HLE device 0x%08x\n", com_device_obj()); }
    fprintf(stderr,"[f2] [obj+0xc]=0x%08x (device?)\n", MR32(obj+0xcu));
    if (getenv("F2FRAME")){
        /* RendDX9's own frame function (0x10023951): it drives the device it
         * keeps at [this+0xc] — BeginScene, states, Present (slot 0x44),
         * Clear — so calling it exercises the HLE through lifted renderer
         * code, the same path the exe's frame loop uses. */
        extern uint32_t com_device_obj(void);
        extern uint32_t com_scratch(uint32_t n);
        MR32(obj + 0xcu) = com_device_obj();          /* [this+0xc] = D3D device */
        /* ... and the module's cached device global (0x7043d074): the frame
         * code calls Present (slot 0x44), Clear (0xac) and CreateTexture
         * (0x5c) on it.  In the real flow the renderer stores the device it
         * got from CreateDevice here (0x7002495e). */
        MR32(0x7043d074u) = com_device_obj();
        uint32_t label = com_scratch(16);
        memset(g_mem + label, 0, 16);
        int frames = getenv("F2FRAMES") ? atoi(getenv("F2FRAMES")) : 1;
        if (frames < 1) frames = 1;
        fprintf(stderr,"[f2] ---- frame/present 0x700043cc (this=0x%08x dev=0x%08x, %d frame(s)) ----\n",
                obj, MR32(obj+0xcu), frames);
        for (int i = 0; i < frames; i++){
            c->ecx = obj;
            call_guest(c, 0x700043ccu, 1, (const uint32_t[]){ label });
            fprintf(stderr,"[f2] frame %d returned (presents so far: see com: Present above)\n", i + 1);
        }
    }
    fprintf(stderr,"[f2] renderer method returned; [obj+8]=0x%08x\n", MR32(obj+8));
    module_report();
    return 0;
}
