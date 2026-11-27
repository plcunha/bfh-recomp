/* Second guest modules: game DLLs lifted next to SPEED2.EXE.
 *
 * Today that is one module, server.dll, EA's LAN server, which the game loads
 * when a player hosts a LAN game (SPEED2.EXE 0x5FA300: LoadLibraryA("server"),
 * GetProcAddress StartServer/StopServer/IsServerRunning, StartServer(...)).
 * gen.sh lifts it at the fixed guest base 0x00A00000 (its preferred base
 * 0x10000000 is the guest heap) into gen/server; this file maps the ORIGINAL
 * file from the game folder at that base the way the Windows loader does:
 *
 *   1. the file must be the one the code was lifted from (SHA-256 pinned at
 *      gen time); anything else is refused and logged, hosting then fails in
 *      the game's own "problem starting the LAN server" dialog;
 *   2. headers and sections are copied, the rest of SizeOfImage is zero;
 *   3. the file's own HIGHLOW base relocations are applied for the new base,
 *      which reproduces the analysis copy the lifter saw (prepare_module.py);
 *   4. the IAT is bound to the runtime's HLE: slot j holds IMP_MAGIC + the
 *      module's first index in the combined import table + j, so a lifted
 *      `call [iat]` lands in win32_call like the exe's own imports;
 *   5. DllMain(DLL_PROCESS_ATTACH) runs on the loading thread, with the guest
 *      lock held (Windows: under the loader lock);
 *   6. FreeLibrary of the last reference runs DllMain(DLL_PROCESS_DETACH).
 *      The pages stay committed, so a thread that is still inside the module
 *      reads stale data instead of faulting; the next load copies a fresh
 *      image, so .data and BSS start over as on Windows.
 *
 * Module handles are base addresses.  The DLL's exports are cdecl, its
 * imports stdcall; nothing about calling conventions differs from the exe. */
#include "cpu.h"
#include "module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#ifdef __wasm__
void nfsu2_sha256(const void *data, size_t n, uint8_t out[32]);   /* runtime/web/sha256.c: no CommonCrypto */
#define CC_SHA256_DIGEST_LENGTH 32
#define CC_SHA256(b, n, d) nfsu2_sha256((b), (n), (d))
#define CC_LONG size_t
#elif defined(__APPLE__)
#include <CommonCrypto/CommonDigest.h>
#else
/* Linux host build (BFH F2 harness): the module's identity check only needs a
 * SHA-256, OpenSSL has one. */
#include <openssl/sha.h>
#define CC_SHA256_DIGEST_LENGTH 32
#define CC_SHA256(b, n, d) SHA256((const unsigned char *)(b), (size_t)(n), (d))
#define CC_LONG size_t
#endif
#include <fcntl.h>
#include <unistd.h>

typedef struct { uint32_t iat; const char*dll; const char*name; int nargs; } ImpEnt;
extern const ImpEnt g_imp[];     extern const uint32_t g_imp_count;
extern const ImpEnt g_srv_imp[]; extern const uint32_t g_srv_imp_count;
extern const uint32_t g_srv_fn_addr[]; extern const mod_fn g_srv_fn_ptr[]; extern const uint32_t g_srv_fn_count;
extern const ModInfo g_srv_modinfo;
/* renddx9.dll: BFH's D3D9 renderer, lifted at 0x70000000 (F2) */
extern const ImpEnt g_rdx_imp[]; extern const uint32_t g_rdx_imp_count;
extern const uint32_t g_rdx_fn_addr[]; extern const mod_fn g_rdx_fn_ptr[]; extern const uint32_t g_rdx_fn_count;
extern const ModInfo g_rdx_modinfo;
/* swiffplayer.dll: the Flash/Scaleform player the front end creates its UI
 * objects from, lifted at 0x70500000.  It is NOT optional: the exe's
 * HFE::SwiffModule::ensureLoaded (0x47115f) does LoadLibraryA(".\\SwiffPlayer.dll")
 * and then asks the engine's class registry for "SwiffPlayer"/"SwiffHost"; the
 * DLL's initDll registers them.  Without the module the create returns 0 and
 * the caller dereferences the null interface (measured: /GS at 0x410a72). */
/* dice_py.dll: the embedded CPython 2.3.4 that the whole game logic is written
 * in (mods/bfheroes/python/game/gamemodes/*.py, python/bf2/*.py).  It is a
 * STATIC import of bfheroes.exe (47 entries: Py_Initialize, PyRun_SimpleString,
 * Py_InitModule4, PyObject_Call, ... plus the exported DATA objects
 * _Py_NoneStruct / PyExc_* / PyInt_Type / ...), so it is mapped at boot by
 * module_preload and its exports are written straight into the exe's IAT
 * (win32.c), not served through the HLE.  Lifted at 0x70800000 because
 * 0x70000000 (RendDX9) and 0x70500000 (SwiffPlayer) are taken. */
extern const ImpEnt g_dp_imp[]; extern const uint32_t g_dp_imp_count;
extern const uint32_t g_dp_fn_addr[]; extern const mod_fn g_dp_fn_ptr[]; extern const uint32_t g_dp_fn_count;
extern const ModInfo g_dp_modinfo;
extern const ImpEnt g_swf_imp[]; extern const uint32_t g_swf_imp_count;
extern const uint32_t g_swf_fn_addr[]; extern const mod_fn g_swf_fn_ptr[]; extern const uint32_t g_swf_fn_count;
extern const ModInfo g_swf_modinfo;
uint32_t call_guest(CPU *c, uint32_t fn, int nargs, const uint32_t *args);
void mem_commit(uint32_t, uint32_t);
int fileio_resolve_game(const char *win, char *out, size_t outsz);

#define IMP_MAGIC 0xF0000000u
#define DLL_PROCESS_DETACH 0u
#define DLL_PROCESS_ATTACH 1u

typedef struct {
    const ModInfo *info;
    const ImpEnt *imp; const uint32_t *imp_count;
    const uint32_t *fn_addr; const mod_fn *fn_ptr; const uint32_t *fn_count;
    uint32_t *idx;                  /* .text offset -> fn index + 1 */
    int refs, mapped, refused;
    /* noio: the image belongs to the loader registry, not to the file system.
     * module_preload() sets it when it maps the module at boot, so a later
     * LoadLibrary (module_load) NEVER goes back to the game folder for it --
     * on Windows an already-loaded module is answered from the module list. */
    int noio;
    /* inited: DllMain(DLL_PROCESS_ATTACH) has run (the CRT static
     * initialisers included).  A module mapped by module_preload() starts
     * with inited=0: preload reproduces the loader's *mapping* half only, and
     * the initialisation half runs on the thread that first calls
     * LoadLibrary -- which is where Windows runs it. */
    int inited;
    char path[1024];                /* host file it was mapped from */
    uint64_t loads, unloads;
    /* sockets the module opened and has not closed (guest SOCKET handles),
     * and the process's open host fds when it was loaded: what an unload
     * leaves behind is logged */
    uint32_t socks[256]; int nsocks, fds_at_load;
} GuestMod;

static GuestMod g_mods[4] = {
    { .info = &g_srv_modinfo, .imp = g_srv_imp, .imp_count = &g_srv_imp_count,
      .fn_addr = g_srv_fn_addr, .fn_ptr = g_srv_fn_ptr, .fn_count = &g_srv_fn_count },
    { .info = &g_rdx_modinfo, .imp = g_rdx_imp, .imp_count = &g_rdx_imp_count,
      .fn_addr = g_rdx_fn_addr, .fn_ptr = g_rdx_fn_ptr, .fn_count = &g_rdx_fn_count },
    { .info = &g_swf_modinfo, .imp = g_swf_imp, .imp_count = &g_swf_imp_count,
      .fn_addr = g_swf_fn_addr, .fn_ptr = g_swf_fn_ptr, .fn_count = &g_swf_fn_count },
    { .info = &g_dp_modinfo, .imp = g_dp_imp, .imp_count = &g_dp_imp_count,
      .fn_addr = g_dp_fn_addr, .fn_ptr = g_dp_fn_ptr, .fn_count = &g_dp_fn_count },
};
#define NMOD ((int)(sizeof g_mods / sizeof g_mods[0]))

static int mod_lifted(const GuestMod *m){ return m->info->name[0] && *m->fn_count; }

static int host_fds_open(void){
#ifdef __wasm__
    return 0;                   /* no host fds behind a guest socket in the browser (runtime/web/net_lan.c) */
#else
    int n = 0, max = getdtablesize();
    for (int fd = 0; fd < max && fd < 4096; fd++) n += fcntl(fd, F_GETFD) != -1;
    return n;
#endif
}
/* win32_call, after a ws2_32 import of a lifted module returned */
void module_note_socket_call(int mod, const char *name, uint32_t arg0, uint32_t r){
    if (mod < 1 || mod > NMOD) return;
    GuestMod *m = &g_mods[mod - 1];
    if ((!strcmp(name, "socket") || !strcmp(name, "accept")) && r != 0xFFFFFFFFu && r){
        if (m->nsocks < 256) m->socks[m->nsocks++] = r;
    } else if (!strcmp(name, "closesocket") && r == 0){
        for (int i = 0; i < m->nsocks; i++)
            if (m->socks[i] == arg0){ m->socks[i] = m->socks[--m->nsocks]; break; }
    }
}

static void build_index(GuestMod *m){
    if (m->idx || !mod_lifted(m)) return;
    const ModInfo *mi = m->info;
    m->idx = calloc(mi->text_size, sizeof *m->idx);
    if (!m->idx){ fprintf(stderr, "[module] %s: no memory for the dispatch index\n", mi->name); return; }
    for (uint32_t i = 0; i < *m->fn_count; i++){
        uint32_t off = m->fn_addr[i] - mi->text;
        if (off < mi->text_size) m->idx[off] = i + 1;
    }
}

/* "server", "SERVER.DLL", "C:\\x\\server.dll" -> "server.dll" (Windows adds
 * ".dll" when the name has no extension; a trailing dot means none). */
static void norm_name(const char *in, char *out, size_t n){
    const char *b = in;
    for (const char *p = in; *p; p++) if (*p == '\\' || *p == '/') b = p + 1;
    size_t k = 0;
    for (; b[k] && k + 5 < n; k++) out[k] = (char)tolower((unsigned char)b[k]);
    out[k] = 0;
    if (k && out[k-1] == '.') out[k-1] = 0;
    else if (!strchr(out, '.') && k + 5 < n) strcat(out, ".dll");
}
static GuestMod *by_name(const char *name){
    char nm[260]; norm_name(name, nm, sizeof nm);
    for (int i = 0; i < NMOD; i++) if (g_mods[i].info->name[0] && !strcmp(nm, g_mods[i].info->name)) return &g_mods[i];
    return 0;
}
static GuestMod *by_handle(uint32_t h){
    for (int i = 0; i < NMOD; i++) if (g_mods[i].info->name[0] && h == g_mods[i].info->base) return &g_mods[i];
    return 0;
}

static void hexsha(const uint8_t *buf, size_t n, char out[65]){
    uint8_t d[CC_SHA256_DIGEST_LENGTH];
    CC_SHA256(buf, (CC_LONG)n, d);
    for (int i = 0; i < CC_SHA256_DIGEST_LENGTH; i++) snprintf(out + 2*i, 3, "%02x", d[i]);
}

static uint32_t rd32(const uint8_t *p){ return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t rd16(const uint8_t *p){ return (uint16_t)(p[0] | p[1] << 8); }

/* Map, relocate and bind.  Returns 0 and sets *err (Win32 error) on failure. */
static unsigned g_map_attempts;                 /* times a lifted image was read from disk */
unsigned module_map_attempts(void){ return g_map_attempts; }
static int map_image(GuestMod *m, uint32_t *err){
    const ModInfo *mi = m->info;
    char host[1024];
    g_map_attempts++;
    if (!fileio_resolve_game(mi->name, host, sizeof host)){
        fprintf(stderr, "[module] %s: not found in the game folder: LAN hosting is not available\n", mi->name);
        *err = 126u; return 0;                                   /* ERROR_MOD_NOT_FOUND */
    }
    FILE *f = fopen(host, "rb");
    if (!f){ fprintf(stderr, "[module] %s: cannot read %s\n", mi->name, host); *err = 126u; return 0; }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *buf = sz > 0 ? malloc((size_t)sz) : 0;
    if (!buf || fread(buf, 1, (size_t)sz, f) != (size_t)sz){ fclose(f); free(buf); *err = 126u; return 0; }
    fclose(f);
    char sha[65]; hexsha(buf, (size_t)sz, sha);
    if (strcmp(sha, mi->sha256)){
        if (!m->refused++)
            fprintf(stderr, "[module] %s in the game folder (%s, %ld bytes, sha256 %s) is not the file this build"
                            " was lifted from (sha256 %s, %u bytes): it is NOT loaded, LAN hosting is disabled."
                            " Restore the original server.dll of NFSU2 v1.2, or re-run gen.sh with this file.\n",
                    mi->name, host, sz, sha, mi->sha256, mi->file_size);
        free(buf); *err = 193u; return 0;                        /* ERROR_BAD_EXE_FORMAT */
    }
    /* The hash pins the file, so these only guard against a broken gen. */
    uint32_t lfa = rd32(buf + 0x3c);
    const uint8_t *nt = buf + lfa, *opt = nt + 24;
    uint16_t nsec = rd16(nt + 6), optsz = rd16(nt + 20);
    uint32_t pref = rd32(opt + 28), imgsz = rd32(opt + 56), hdrsz = rd32(opt + 60), ep = rd32(opt + 16);
    if (rd32(nt) != 0x4550u || pref != mi->pref || imgsz != mi->size || mi->base + ep != mi->entry){
        fprintf(stderr, "[module] %s: PE layout does not match gen/ (base 0x%x size 0x%x entry 0x%x)\n",
                mi->name, pref, imgsz, ep);
        free(buf); *err = 193u; return 0;
    }
    uint32_t base = mi->base, delta = base - pref;
    mem_commit(base, imgsz);
    memset(g_mem + base, 0, imgsz);
    memcpy(g_mem + base, buf, hdrsz < (uint32_t)sz ? hdrsz : (uint32_t)sz);
    const uint8_t *sh = opt + optsz;
    for (int i = 0; i < nsec; i++, sh += 40){
        uint32_t vs = rd32(sh + 8), va = rd32(sh + 12), rs = rd32(sh + 16), ro = rd32(sh + 20);
        uint32_t n = rs < vs ? rs : vs;
        if (va + n > imgsz || ro + n > (uint32_t)sz){ free(buf); *err = 193u; return 0; }
        memcpy(g_mem + base + va, buf + ro, n);
    }
    free(buf);
    /* base relocations (DataDirectory[5]) */
    uint32_t rva = MR32(base + lfa + 24 + 96 + 5*8), rsz = MR32(base + lfa + 24 + 96 + 5*8 + 4);
    uint32_t nfix = 0;
    for (uint32_t off = 0; off + 8 <= rsz; ){
        uint32_t page = MR32(base + rva + off), bsz = MR32(base + rva + off + 4);
        if (bsz < 8) break;
        for (uint32_t k = 8; k + 2 <= bsz; k += 2){
            uint16_t e = MR16(base + rva + off + k);
            uint32_t t = e >> 12, at = base + page + (e & 0xfffu);
            if (t == 0) continue;                                /* ABSOLUTE: padding */
            if (t != 3 || at + 4 > base + imgsz){
                fprintf(stderr, "[module] %s: unsupported relocation type %u at 0x%08x\n", mi->name, t, at);
                *err = 193u; return 0; }
            MR32(at) += delta; nfix++;
        }
        off += bsz;
    }
    MR32(base + lfa + 24 + 28) = base;                           /* the loader records the actual base */
    /* imports: one index space with the exe's (win32_call) */
    uint32_t first = module_imp_first((int)(m - g_mods) + 1);
    for (uint32_t j = 0; j < *m->imp_count; j++){
        uint32_t iat = m->imp[j].iat;
        if (iat - base >= imgsz){ *err = 193u; return 0; }
        /* Data imports (a DLL's exported VARIABLE) must hold the guest ADDRESS
         * of the variable, not the call magic: the renderer reads
         * `mov ecx,[iat]; cmp eax,[ecx]` for std::string/wstring::npos.  Bound
         * as IMP_MAGIC|idx the compare reads uncommitted memory (0) instead of
         * 0xFFFFFFFF, so `find(...) != npos` is always taken and the code
         * walks a branch that expects a different object -- measured as the
         * `_Lbound` on a NULL root that spins forever in sub_70039e30.  Same
         * class as the exe's own npos slot (see win32.c's IAT bind). */
        const char *inm = m->imp[j].name;
        if (inm && strstr(inm, "?npos@?$basic_string")){
            uint32_t cell = 0x0F030210u;
            mem_commit(cell, 4); MR32(cell) = 0xFFFFFFFFu;
            MR32(iat) = cell;
        }
        else MR32(iat) = IMP_MAGIC + first + j;
        /* _iob: the CRT's three FILE objects (stdin/stdout/stderr).  It is a
         * DATA import, and the magic scalar that the generic branch writes is
         * not an address: dice_py's `stderr` is then _iob+64, i.e. a u32 inside
         * the magic range, and CPython 2.3.4 -- which wraps these FILEs as
         * sys.stdin/out/err -- wrote every PySys_WriteStderr, every verbose
         * import line and every traceback into nowhere.  Hand out a real
         * 3-entry _iob[]; the stdio layer maps _file (+0x10) back to the
         * host's streams. */
        if (inm && !strcmp(inm, "_iob")){
            uint32_t arr = 0x0F0F0000u;
            mem_commit(arr, 3u * 0x20u);
            memset(g_mem + arr, 0, 3u * 0x20u);
            for (int k = 0; k < 3; k++){
                MR32(arr + (uint32_t)k*0x20u + 0x0cu) = k ? 0x0002u : 0x0001u;  /* _IOWRITE / _IOREAD */
                MR32(arr + (uint32_t)k*0x20u + 0x10u) = (uint32_t)k;            /* _file */
            }
            MR32(iat) = arr;
        }
    }
    snprintf(m->path, sizeof m->path, "%s", host);
    fprintf(stderr, "[module] %s mapped at 0x%08x-0x%08x from %s (sha256 ok, %u fixups, %u imports bound)\n",
            mi->name, base, base + imgsz, host, nfix, *m->imp_count);
    return 1;
}

/* DllMain(DLL_PROCESS_ATTACH) on the loading thread: Windows runs it inside
 * the first LoadLibrary, under the loader lock, BEFORE the caller gets the
 * handle back.  For a DLL that is already mapped (module_preload) this is the
 * step that must not be skipped: the MSVC9 entry point is _DllMainCRTStartup,
 * whose _initterm pass runs the C++ static constructors, and a renderer
 * module builds its class-descriptor list there (RendDX9 0x102b8492 fills the
 * table at [0x10440538] that initDll later hands to
 * ClassManager::registerModule).  Skipping it leaves that table NULL, the
 * registration loop in initDll is skipped, and every class the module owns
 * stays unknown to the engine. */
static int module_attach(CPU *c, GuestMod *m){
    m->nsocks = 0; m->fds_at_load = host_fds_open();
    const uint32_t args[3] = { m->info->base, DLL_PROCESS_ATTACH, 0 };
    uint32_t ok = call_guest(c, m->info->entry, 3, args);
    m->inited = 1;
    fprintf(stderr, "[module] %s: DllMain(PROCESS_ATTACH) -> %u (load %llu)\n", m->info->name, ok,
            (unsigned long long)(m->loads + 1));
    if (!ok){
        /* Windows: DETACH right away, then unload; LoadLibrary returns NULL */
        const uint32_t a2[3] = { m->info->base, DLL_PROCESS_DETACH, 0 };
        call_guest(c, m->info->entry, 3, a2);
        m->inited = 0;
    }
    return ok != 0;
}

uint32_t module_load(CPU *c, const char *name, uint32_t *err){
    GuestMod *m = by_name(name);
    *err = 126u;
    if (!m) return 0;
    if (!mod_lifted(m)){
        fprintf(stderr, "[module] %s: not lifted into this build (gen.sh found no %s next to SPEED2.EXE):"
                        " LAN hosting is not available\n", m->info->name, m->info->name);
        return 0;
    }
    if (m->mapped){
        /* Already mapped (boot preload, or a previous load).  The reference
         * count goes up; the FIRST load also initialises the module. */
        if (!m->inited && !module_attach(c, m)){
            m->mapped = 0; m->refs = 0;
            *err = 1114u;                                        /* ERROR_DLL_INIT_FAILED */
            return 0;
        }
        m->refs++; m->loads++; return m->info->base;
    }
    /* Preloaded at boot but not mapped (the image could not be read then):
     * LoadLibrary must NOT go to the file system now either.  Windows answers
     * from its module list; here the registry is the module list. */
    if (m->noio){ *err = 126u; return 0; }
    if (!map_image(m, err)) return 0;
    build_index(m);
    m->mapped = 1; m->refs = 1; m->loads++;
    if (!module_attach(c, m)){
        m->mapped = 0; m->refs = 0; m->unloads++;
        *err = 1114u;                                            /* ERROR_DLL_INIT_FAILED */
        return 0;
    }
    *err = 0;
    return m->info->base;
}

int module_free(CPU *c, uint32_t h){
    GuestMod *m = by_handle(h);
    if (!m) return 0;
    if (!m->mapped || m->refs <= 0) return 1;
    if (--m->refs > 0) return 1;
    if (!m->inited){ m->mapped = 0; m->unloads++; return 1; }
    const uint32_t args[3] = { m->info->base, DLL_PROCESS_DETACH, 0 };
    uint32_t r = call_guest(c, m->info->entry, 3, args);
    m->mapped = 0; m->inited = 0; m->unloads++;
    fprintf(stderr, "[module] %s: DllMain(PROCESS_DETACH) -> %u, unloaded (pages kept); %d of its sockets still open,"
                    " host fds %d (%d at load)\n", m->info->name, r, m->nsocks, host_fds_open(), m->fds_at_load);
    for (int i = 0; i < m->nsocks && i < 8; i++) fprintf(stderr, "[module]   still open: SOCKET 0x%x\n", m->socks[i]);
    return 1;
}

int module_handle(uint32_t h){ return by_handle(h) != 0; }
int module_known_name(const char *name){ return by_name(name) != 0; }

/* Boot-time preload: map a lifted module's image (and its dispatch index)
 * BEFORE the guest runs, so the game's own LoadLibrary
 * (`DllLoad::load` at 0x864d32: LoadLibraryA(".\\RendDX9.dll") ->
 * GetProcAddress("initDll")) is answered from the registry and never from
 * the file system.  That is what Windows does for a module that is already
 * loaded: LoadLibrary returns its base and bumps the reference count.
 *
 * DllMain is NOT run here: preload is the loader's mapping half.  The
 * initialisation half (the DLL's CRT init, hence its C++ static
 * constructors) runs in module_load(), inside the FIRST LoadLibrary, exactly
 * where Windows runs it.  Running it here instead would be the same code at a
 * different moment, with no ClassManager to register into yet.
 *
 * Returns the base, or 0 when the module is not lifted or its image could not
 * be read (the caller's LoadLibrary then gets ERROR_MOD_NOT_FOUND, and still
 * without any file I/O). */
uint32_t module_preload(const char *name){
    GuestMod *m = by_name(name);
    if (!m || !mod_lifted(m)) return 0;
    m->noio = 1;                          /* from here on: registry only */
    if (m->mapped) return m->info->base;
    uint32_t err = 0;
    if (!map_image(m, &err)){
        fprintf(stderr, "[module] %s: preload failed (win32 error %u); the game's LoadLibraryA(\"%s\") will get 0"
                        " with ERROR_MOD_NOT_FOUND\n", m->info->name, err, m->info->name);
        return 0;
    }
    build_index(m);
    m->mapped = 1; m->refs = 0;           /* zero: the game's first LoadLibrary is reference 1 */
    fprintf(stderr, "[module] %s preloaded at 0x%08x-0x%08x: image + dispatch index in the registry,"
                    " DllMain left to the game's own initDll\n",
            m->info->name, m->info->base, m->info->base + m->info->size);
    return m->info->base;
}
uint32_t module_by_name(const char *name){
    GuestMod *m = by_name(name);
    return m && m->mapped ? m->info->base : 0u;
}

/* GetProcAddress on a mapped module: export by name, or by ordinal when
 * the "name" is <= 0xFFFF. */
uint32_t module_proc(uint32_t h, uint32_t nm, uint32_t *err){
    GuestMod *m = by_handle(h);
    *err = 127u;                                                 /* ERROR_PROC_NOT_FOUND */
    if (!m || !m->mapped){ *err = 126u; return 0; }
    uint32_t base = m->info->base, lfa = MR32(base + 0x3c);
    uint32_t ed = MR32(base + lfa + 24 + 96), esz = MR32(base + lfa + 24 + 96 + 4);
    if (!ed) return 0;
    uint32_t E = base + ed;
    uint32_t obase = MR32(E + 0x10), nfun = MR32(E + 0x14), nnam = MR32(E + 0x18);
    uint32_t funs = base + MR32(E + 0x1c), nams = base + MR32(E + 0x20), ords = base + MR32(E + 0x24);
    uint32_t fi = 0xFFFFFFFFu;
    if (nm <= 0xFFFFu){ if (nm >= obase && nm - obase < nfun) fi = nm - obase; }
    else if (mem_is_committed(nm)){
        const char *want = (const char *)(g_mem + nm);
        for (uint32_t i = 0; i < nnam; i++)
            if (!strcmp((const char *)(g_mem + base + MR32(nams + 4*i)), want)){ fi = MR16(ords + 2*i); break; }
    }
    if (fi >= nfun) return 0;
    uint32_t frva = MR32(funs + 4*fi);
    if (!frva || (frva >= ed && frva < ed + esz)) return 0;      /* empty or forwarded */
    *err = 0;
    return base + frva;
}

/* Same export lookup, host string (static-import binding in win32.c). */
uint32_t module_proc_name(uint32_t h, const char *name){
    GuestMod *m = by_handle(h);
    if (!m || !m->mapped || !name) return 0;
    uint32_t base = m->info->base, lfa = MR32(base + 0x3c);
    uint32_t ed = MR32(base + lfa + 24 + 96), esz = MR32(base + lfa + 24 + 96 + 4);
    if (!ed) return 0;
    uint32_t E = base + ed;
    uint32_t nfun = MR32(E + 0x14), nnam = MR32(E + 0x18);
    uint32_t funs = base + MR32(E + 0x1c), nams = base + MR32(E + 0x20), ords = base + MR32(E + 0x24);
    for (uint32_t i = 0; i < nnam; i++)
        if (!strcmp((const char *)(g_mem + base + MR32(nams + 4*i)), name)){
            uint32_t fi = MR16(ords + 2*i);
            if (fi >= nfun) return 0;
            uint32_t frva = MR32(funs + 4*fi);
            if (!frva || (frva >= ed && frva < ed + esz)) return 0;
            return base + frva;
        }
    return 0;
}

int module_file_name(uint32_t h, char *out, int n){
    GuestMod *m = by_handle(h);
    if (!m || !m->mapped) return 0;
    snprintf(out, (size_t)n, "C:\\NFSU2\\%s", m->info->name);
    return 1;
}

/* Import index space: the exe's g_imp, then module 1's, then module 2's. */
uint32_t module_imp_first(int m){
    uint32_t first = g_imp_count;
    for (int i = 1; i < m && i <= NMOD; i++) first += *g_mods[i-1].imp_count;
    return first;
}
int module_of_import(uint32_t idx){
    if (idx < g_imp_count) return 0;
    uint32_t first = g_imp_count;
    for (int i = 0; i < NMOD; i++){
        first += *g_mods[i].imp_count;
        if (idx < first) return i + 1;
    }
    return NMOD + 1;                    /* out of range: caller falls back */
}

/* card t_e006e96e: entry watches on lifted module bodies (pool_render_probe.c).
 * module_fn_at resolves a guest address inside a module to its lifted body;
 * every indirect call into the module passes through here, so matching on the
 * BODY POINTER (not on the address) also catches the interior entry points the
 * index maps to the same function. */
#define MODW_MAX 16
static struct { mod_fn orig, repl; } g_modw[MODW_MAX];
static int g_modw_n = 0;
void module_watch(uint32_t addr, mod_fn repl){
    mod_fn orig = module_fn_at(addr);
    if (!orig){ fprintf(stderr, "[rp] module_watch: 0x%08x has no lifted body\n", addr); return; }
    for (int i = 0; i < g_modw_n; i++)
        if (g_modw[i].orig == orig){ g_modw[i].repl = repl; return; }
    if (g_modw_n >= MODW_MAX){ fprintf(stderr, "[rp] module_watch: table full\n"); return; }
    g_modw[g_modw_n].orig = orig; g_modw[g_modw_n].repl = repl; g_modw_n++;
    fprintf(stderr, "[rp] watch 0x%08x -> body %p\n", addr, (void *)(uintptr_t)orig);
}

mod_fn module_fn_at(uint32_t addr){
    for (int i = 0; i < NMOD; i++){
        GuestMod *m = &g_mods[i];
        uint32_t off = addr - m->info->text;
        if (off >= m->info->text_size) continue;
        if (!m->idx) return 0;
        uint32_t k = m->idx[off];
        if (!k) return 0;
        if (!m->mapped){
            static int said = 0;
            if (said++ < 4) fprintf(stderr, "[module] WARNING: call to 0x%08x in %s while it is not loaded\n",
                                    addr, m->info->name);
        }
        mod_fn f = m->fn_ptr[k - 1];
        if (g_modw_n)
            for (int w = 0; w < g_modw_n; w++)
                if (g_modw[w].orig == f) return g_modw[w].repl;
        return f;
    }
    return 0;
}

uint32_t module_nearest_fn(uint32_t a, const char **mod){
    for (int i = 0; i < NMOD; i++){
        GuestMod *m = &g_mods[i];
        if (!mod_lifted(m) || a - m->info->text >= m->info->text_size) continue;
        uint32_t lo = 0, hi = *m->fn_count, best = 0;
        while (lo < hi){ uint32_t md = (lo + hi) / 2;
            if (m->fn_addr[md] <= a){ best = m->fn_addr[md]; lo = md + 1; } else hi = md; }
        if (mod) *mod = m->info->name;
        return best;
    }
    return 0;
}

uint32_t module_fn_from_host(const void *pc){
    uintptr_t p = (uintptr_t)pc, best = 0; uint32_t bestg = 0;
    for (int i = 0; i < NMOD; i++){
        GuestMod *m = &g_mods[i];
        for (uint32_t k = 0; k < *m->fn_count; k++){
            uintptr_t f = (uintptr_t)m->fn_ptr[k];
            if (f <= p && f > best){ best = f; bestg = m->fn_addr[k]; }
        }
    }
    return bestg;
}

void module_report(void){
    for (int i = 0; i < NMOD; i++){
        GuestMod *m = &g_mods[i];
        if (!mod_lifted(m)){ fprintf(stderr, "  module %-10s : not lifted into this build (gen.sh found none)\n", m->info->name); continue; }
        fprintf(stderr, "  module %-10s : %u functions lifted, %llu loads, %llu unloads, %s%s\n",
                m->info->name, *m->fn_count, (unsigned long long)m->loads, (unsigned long long)m->unloads,
                m->mapped ? "loaded" : "not loaded", m->refused ? ", REFUSED (sha256 mismatch)" : "");
    }
}

/* ---- test: host start/stop cycles through the game's own glue ------------
 * Script command "srvcycle N [hold_ms]" (autotest.c), on the guest main
 * thread at Present: N times StartLANServer (SPEED2.EXE 0x5FA300, thiscall
 * on 0x89CF48: LoadLibraryA("server"), GetProcAddress x3, StartServer(name,
 * region)), keep it running hold_ms with the guest lock released, then
 * UnloadServer (0x5F08F0: StopServer, FreeLibrary).  Each cycle logs what
 * would leak: threads, kernel-object slots, TLS indices, heap bytes (the
 * bytes in live blocks of the game's heaps, heap.c: the reserved address
 * space would hide a leak, because freed space is reused). */
uint64_t win32_ext_threads(void); uint64_t win32_ext_threads_exited(void);
uint32_t win32_heap_live(void); int win32_tls_in_use(void); int win32_obj_live(void);
uint32_t com_scratch(uint32_t n);
void guest_sleep_ns(int64_t ns);             /* win32_ext.c (int64_t: a long is 32 bits on wasm) */
int module_test_cycle(CPU *c, int n, int hold_ms){
    static uint32_t nm = 0;
    if (!nm) nm = com_scratch(64);
    GuestMod *m = &g_mods[0];
    int bad = 0;
    for (int i = 1; i <= n; i++){
        uint64_t t0 = win32_ext_threads(), e0 = win32_ext_threads_exited();
        uint32_t h0 = win32_heap_live(); int tls0 = win32_tls_in_use(), ob0 = win32_obj_live();
        snprintf((char *)(g_mem + nm), 64, "CYCLE%02d", i);
        uint32_t ecx = c->ecx; c->ecx = 0x0089CF48u;
        uint32_t ok = call_guest(c, 0x005FA300u, 1, &nm) & 0xFFu;
        c->ecx = ecx;
        uint32_t isrun = MR32(0x00890128u), running = isrun ? call_guest(c, isrun, 0, 0) & 0xFFu : 0u;
        if (hold_ms > 0) guest_sleep_ns((int64_t)hold_ms * 1000000);
        uint32_t t1 = (uint32_t)(win32_ext_threads() - t0);
        c->ecx = 0x0089CF48u;
        call_guest(c, 0x005F08F0u, 0, 0);
        c->ecx = ecx;
        guest_sleep_ns((int64_t)100 * 1000000);  /* threads that were told to end, end */
        uint32_t ended = (uint32_t)(win32_ext_threads_exited() - e0);
        int dh = (int)(win32_heap_live() - h0), dtls = win32_tls_in_use() - tls0, dob = win32_obj_live() - ob0;
        int fail = !ok || !running || m->mapped || ended != t1 || dtls != 0;
        bad += fail;
        fprintf(stderr, "[srvcycle] %d/%d start=%u running=%u threads +%u started, %u ended; loaded after stop=%d;"
                        " heap %+d KB, TLS indices %+d, object slots %+d%s\n",
                i, n, ok, running, t1, ended, m->mapped, dh / 1024, dtls, dob, fail ? "  FAIL" : "");
    }
    fprintf(stderr, "[srvcycle] %d cycles, %d failed\n", n, bad);
    return bad;
}

/* tests/srvoracle.c: map and bind the module without running DllMain (the
 * differential test calls single functions of the lifted code). */
uint32_t module_map_for_test(const char *name){
    GuestMod *m = by_name(name);
    uint32_t err = 0;
    if (!m || !mod_lifted(m) || !map_image(m, &err)) return 0;
    build_index(m);
    m->mapped = 1; m->refs = 1;
    return m->info->base;
}
