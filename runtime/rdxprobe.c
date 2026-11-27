/* F3e probe — the renderer's load path (LoadLibraryA/GetProcAddress of
 * RendDX9.dll) driven by the GAME'S OWN CODE, not by the harness.
 *
 * The exe loads the renderer in `DllLoad::load` (0x864d32, reached in the real
 * flow from 0x473343):
 *
 *     LoadLibraryA(".\\RendDX9.dll");        // ecx = name, at 0x864dc8
 *     GetProcAddress(h, "initDll");          // at 0x864e0c
 *     if (!initDll(*(void**)0x11df160)) {    // at 0x864e1f (locator global)
 *         FreeLibrary(h); return 0; }
 *     memory_update_modules(name);           // MemoryDll.dll
 *     return h;
 *
 * This program sets up the same process state as the boot (PE image, TEB,
 * stack, dispatch, win32 HLE), preloads RendDX9.dll into module.c's registry
 * (the boot does it in main.c), and then CALLS THAT GUEST FUNCTION.  The
 * two loader calls therefore come from the exe's own code and IAT: the log
 * lines carry the exe's return addresses (0x00864dce and 0x00864e12).
 *
 * After that it covers the name/ABI matrix the game may use (case, no ".dll",
 * a full path, LoadLibraryExA with flags), the failure path (unknown DLL,
 * unknown export: NULL + last error) and the reference count.
 *
 *   RDXLOAD=1 /tmp/bfh-rdxload        (needs the game folder next to the exe)
 */
#include "cpu.h"
#include "decls.h"
#include "module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/mman.h>
#include <stdint.h>

/* same layout as win32.c/module.c's ImpEnt (the exe's own imports are first in
 * the combined table, so an index into g_imp[] IS the win32_call index) */
typedef struct { uint32_t iat; const char *dll; const char *name; int nargs; } ImpEntX;
extern const ImpEntX g_imp[];
extern const uint32_t g_imp_count;
int  mem_load_pe(const char *path);
void mem_init(void);
void mem_commit(uint32_t addr, uint32_t size);
void dispatch_init(void);
void win32_init(void);
void fileio_set_root(const char*);
void module_report(void);
int  win32_call(CPU *c, uint32_t idx);
uint32_t call_guest(CPU *c, uint32_t fn, int nargs, const uint32_t *args);
uint32_t com_scratch(uint32_t n);
uint32_t com_new_service_locator(void);

#define TEB_BASE 0x00C00000u
#define PEB_BASE 0x00C10000u
#define STACK_LO 0x05000000u
#define STACK_HI 0x05FF0000u
#define RDX_BASE      0x70000000u
#define RDX_INITDLL   0x7020b3e7u
#define RDX_DEINITDLL 0x7020b7f1u
#define DL_LOAD       0x00864d32u   /* DllLoad::load(const char* name) — name in ecx */
#define DL_LOCATOR    0x011df160u   /* the global it hands to initDll */

static CPU cpu2; static CPU *const c = &cpu2;

static uint32_t segv_page(uintptr_t a){
    uintptr_t base = (uintptr_t)g_mem;
    if (a >= base && a < base + GSZ) return (uint32_t)(a - base);
    return 0xFFFFFFFFu;
}
static void on_segv(int sig, siginfo_t *si, void *uc){
    (void)uc;
    uint32_t g = segv_page((uintptr_t)si->si_addr);
    if (g != 0xFFFFFFFFu){
        if (mprotect((void*)((uintptr_t)si->si_addr & ~(uintptr_t)4095), 4096, PROT_READ|PROT_WRITE) == 0) return;
    }
    fprintf(stderr, "\n[probe] SIGSEGV addr=%p guest eip=0x%08x esp=0x%08x\n",
            si->si_addr, c->eip, c->esp);
    signal(sig, SIG_DFL); raise(sig);
}

/* stdcall call through the import table, exactly like a lifted `call [iat]` */
static uint32_t hle(CPU *cc, uint32_t idx, int nargs, const uint32_t *args){
    uint32_t sp = cc->esp;
    cc->esp = sp - 4u * (uint32_t)nargs;
    for (int i = 0; i < nargs; i++) MR32(cc->esp + 4u * i) = args[i];
    cc->esp -= 4u;                       /* return address (discarded) */
    MR32(cc->esp) = 0x0BADF00Du;
    win32_call(cc, idx);
    cc->esp = sp;                        /* our own frame, untouched */
    return cc->eax;                      /* the guest result, like on Windows */
}
static int imp_index(const char *name){
    for (uint32_t i = 0; i < g_imp_count; i++)
        if (!strcmp(g_imp[i].name, name)) return (int)i;
    return -1;
}
/* com.c's scratch arena: outside the guest heap, so nothing the DLL mallocs
 * through the HLE heap can overwrite the probe's own strings */
static uint32_t guest_str(const char *s){
    static uint32_t p = 0;
    if (!p) p = com_scratch(0x400);
    snprintf((char *)(g_mem + p), 0x400, "%s", s);
    return p;
}

static int ill, igp, ifl, igle, iglw, ierr;
static int bad;

/* LoadLibrary* through the HLE, with the value GetLastError reports after it */
static uint32_t load_call(int idx, const uint32_t *args, int nargs, const char *what, uint32_t want){
    uint32_t n0 = module_map_attempts();
    uint32_t r = hle(c, (uint32_t)idx, nargs, args);
    uint32_t e = hle(c, (uint32_t)ierr, 0, 0);
    uint32_t maps = module_map_attempts() - n0;
    /* On success Windows does NOT clear the last error, so only the failure
     * path is checked against it; what matters for every call in this test is
     * that none of them read the game folder. */
    int ok = (r == want) && maps == 0 && (r || e == 126);
    bad += !ok;
    fprintf(stderr, "[probe] %-46s -> 0x%08x  last_error=%-3u file_mappings=%u  %s\n",
            what, r, e, maps, ok ? "ok" : "FAIL");
    return r;
}

int main(int argc, char **argv){
    const char *exe = argc > 1 ? argv[1] : "/root/bfh-work/poc/game/bfheroes.exe";
    struct sigaction sa; memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_segv; sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, 0); sigaction(SIGBUS, &sa, 0);

    mem_init();
    if (mem_load_pe(exe)){ fprintf(stderr, "probe: mem_load_pe failed\n"); return 1; }
    mem_commit(TEB_BASE, 0x20000);
    mem_commit(PEB_BASE, 0x1000);
    mem_commit(STACK_LO, STACK_HI - STACK_LO);
    fileio_set_root(exe);
    dispatch_init();
    win32_init();

    MR32(TEB_BASE+0x00) = 0xFFFFFFFFu;
    MR32(TEB_BASE+0x04) = STACK_HI;
    MR32(TEB_BASE+0x08) = STACK_LO;
    MR32(TEB_BASE+0x18) = TEB_BASE;
    MR32(TEB_BASE+0x20) = 100;
    MR32(TEB_BASE+0x24) = 1;
    MR32(TEB_BASE+0x2C) = TEB_BASE+0x1000;
    MR32(TEB_BASE+0x30) = PEB_BASE;
    MR32(PEB_BASE+0x08) = 0x00400000u;
    memset(&cpu2, 0, sizeof cpu2);
    cpu2.esp = STACK_HI - 0x1000u;
    cpu2.fcw = 0x027f;
    cpu2.fs_base = TEB_BASE; cpu2.gs_base = TEB_BASE;
    { extern void com_set_cpu(CPU*); com_set_cpu(c); }

    /* exactly what main.c does at boot: the renderer goes into the registry
     * once, so every later LoadLibrary answers without touching the disk */
    unsigned m0 = module_map_attempts();
    uint32_t base = module_preload("renddx9.dll");
    fprintf(stderr, "[probe] module_preload(renddx9.dll) -> 0x%08x (%u image read(s) at boot, expected 1)\n",
            base, module_map_attempts() - m0);
    if (base != RDX_BASE)
        fprintf(stderr, "[probe] the renderer image is NOT in this folder: running the fail-closed scenario\n");

    ill  = imp_index("LoadLibraryA");   igle = imp_index("LoadLibraryExA");
    iglw = imp_index("LoadLibraryW");   igp  = imp_index("GetProcAddress");
    ifl  = imp_index("FreeLibrary");    ierr = imp_index("GetLastError");
    fprintf(stderr, "[probe] exe imports: LoadLibraryA=%d LoadLibraryExA=%d LoadLibraryW=%d"
                    " GetProcAddress=%d FreeLibrary=%d GetLastError=%d (of %u)\n",
            ill, igle, iglw, igp, ifl, ierr, g_imp_count);
    if (ill < 0 || igp < 0) return 2;

    /* The renderer's image is not in this folder (the boot runs without it):
     * the game's load must FAIL CLOSED -- 0 + ERROR_MOD_NOT_FOUND and still not
     * one file read, because module_preload already marked the module as
     * registry-only.  This is the second scenario this test runs (a folder with
     * bfheroes.exe and no RendDX9.dll). */
    if (base != RDX_BASE){
        fprintf(stderr, "[probe] ---- renderer absent: the loader must fail closed, without disk I/O ----\n");
        load_call(ill, (const uint32_t[]){ guest_str(".\\RendDX9.dll") }, 1,
                  "LoadLibraryA(\".\\RendDX9.dll\") [absent]", 0);
        load_call(ill, (const uint32_t[]){ guest_str("RendDX9.dll") }, 1,
                  "LoadLibraryA(\"RendDX9.dll\") [absent]", 0);
        module_report();
        fprintf(stderr, "[probe] %s\n", bad ? "FAIL" : "PASS (absent image): LoadLibrary returns 0 with"
                        " ERROR_MOD_NOT_FOUND and reads no file; the boot keeps running");
        return bad ? 3 : 0;
    }
    bad += (module_map_attempts() - m0) != 1;

    /* ---- 1. the exe's own loader: DllLoad::load("RendDX9.dll") --------------
     * Guest code, guest stack, the exe's IAT: LoadLibraryA at 0x864dc8 gets
     * the base back from the registry, GetProcAddress at 0x864e0c resolves
     * initDll to the lifted address, and the exe calls it with the locator
     * from its own global (0x11df160).  The locator is the HLE one here: in
     * the real boot the exe's BfGlobal layer builds that object, and wiring
     * the real one in is the next card. */
    { uint32_t loc = com_new_service_locator();
      MR32(DL_LOCATOR) = loc;
      uint32_t nm = guest_str("RendDX9.dll");
      unsigned n0 = module_map_attempts();
      fprintf(stderr, "[probe] ---- exe code: DllLoad::load(0x%08x) ecx=\"RendDX9.dll\", locator=0x%08x ----\n",
              DL_LOAD, loc);
      /* Call it the way the guest does, but keep the frame ourselves so the
       * stack balance of the whole path is measurable: the exe's function is
       * cdecl (it pops its own argument), so on return esp must be back at sp0.
       * A drift here is what makes the exe's own /GS check fail at 0x864df9. */
      uint32_t sp0 = c->esp;
      PUSH32(0x0BADF00Du);                 /* our return address */
      c->ecx = nm;
      dispatch_indirect(c, DL_LOAD);
      uint32_t h = c->eax;
      int32_t drift = (int32_t)(c->esp - sp0);
      c->esp = sp0;
      unsigned maps = module_map_attempts() - n0;
      fprintf(stderr, "[probe] DllLoad::load returned 0x%08x (expect 0x%08x), %u file mappings, stack drift %+d bytes\n",
              h, RDX_BASE, maps, drift);
      bad += (h != RDX_BASE) || maps != 0 || drift != 0;
      if (h != RDX_BASE) fprintf(stderr, "[probe] FAIL: the game's own loader did not get the module\n"); }

    /* ---- 2. the name/ABI matrix (same HLE entry the exe uses) -------------- */
    if (ill >= 0){
        load_call(ill, (const uint32_t[]){ guest_str("RENDDX9.DLL") }, 1,
                  "LoadLibraryA(\"RENDDX9.DLL\")", RDX_BASE);
        load_call(ill, (const uint32_t[]){ guest_str("renddx9") }, 1,
                  "LoadLibraryA(\"renddx9\")  (no .dll)", RDX_BASE);
        load_call(ill, (const uint32_t[]){ guest_str("C:\\bfh\\RendDX9.dll") }, 1,
                  "LoadLibraryA(\"C:\\bfh\\RendDX9.dll\")", RDX_BASE);
        load_call(ill, (const uint32_t[]){ guest_str("Nope.dll") }, 1,
                  "LoadLibraryA(\"Nope.dll\")", 0);
        load_call(ill, (const uint32_t[]){ 0 }, 1,
                  "LoadLibraryA(NULL)", 0);
    }
    if (igle >= 0)
        load_call(igle, (const uint32_t[]){ guest_str("RendDX9.dll"), 0, 8u /*LOAD_WITH_ALTERED_SEARCH_PATH*/ }, 3,
                  "LoadLibraryExA(\"RendDX9.dll\", 0, 0x8)", RDX_BASE);
    if (iglw >= 0){
        uint32_t w = guest_str("RendDX9.dll");            /* widen in place */
        char tmp[64]; snprintf(tmp, sizeof tmp, "%s", (const char *)(g_mem + w));
        for (int k = (int)strlen(tmp); k >= 0; k--) MR16(w + 2u*(uint32_t)k) = (uint16_t)tmp[k];
        load_call(iglw, (const uint32_t[]){ w }, 1, "LoadLibraryW(u\"RendDX9.dll\")", RDX_BASE);
    }

    /* ---- 3. GetProcAddress: both exports, and the failure path ------------- */
    { static const struct { const char *n; uint32_t want; } exps[] = {
          { "initDll",   0x7020b3e7u },
          { "deinitDll", 0x7020b7f1u },
          { "noSuchExport", 0u },
      };
      for (unsigned i = 0; i < sizeof exps / sizeof exps[0]; i++){
          uint32_t pn = guest_str(exps[i].n);
          uint32_t p = hle(c, (uint32_t)igp, 2, (const uint32_t[]){ RDX_BASE, pn });
          uint32_t e = hle(c, (uint32_t)ierr, 0, 0);
          int ok = p == exps[i].want && (p ? 1 : e == 127);
          bad += !ok;
          fprintf(stderr, "[probe] GetProcAddress(0x%08x, \"%-12s\") -> 0x%08x  last_error=%-3u  %s\n",
                  RDX_BASE, exps[i].n, p, e, ok ? "ok" : "FAIL");
      } }

    /* ---- 4. reference count: every successful load is one reference -------- */
    if (ifl >= 0){
        uint32_t f1 = hle(c, (uint32_t)ifl, 1, (const uint32_t[]){ RDX_BASE });
        fprintf(stderr, "[probe] FreeLibrary(0x%08x) -> %u, still loaded: %s\n",
                RDX_BASE, f1, module_by_name("renddx9") ? "yes" : "NO (unloaded too early)");
        bad += module_by_name("renddx9") == 0;
    }
    module_report();
    fprintf(stderr, "[probe] %s\n", bad ? "FAIL" : "PASS: the exe's own loader gets RendDX9.dll and initDll from the registry, no file I/O");
    return bad ? 3 : 0;
}
