/* Second guest modules: game DLLs lifted next to SPEED2.EXE (server.dll).
 * tools/prepare_module.py writes a ModInfo for each into gen/<module>/modinfo.c;
 * runtime/module.c maps the original file, relocates and binds it, and runs
 * its DllMain. */
#ifndef MODULE_H
#define MODULE_H
#include <stdint.h>

typedef struct {
    const char *name;         /* lower-case file name, "" = not lifted into this build */
    const char *sha256;       /* of the original file the code was lifted from */
    uint32_t base;            /* guest base the code was lifted for */
    uint32_t pref;            /* the file's preferred ImageBase */
    uint32_t size;            /* SizeOfImage */
    uint32_t entry;           /* _DllMainCRTStartup, at base */
    uint32_t text, text_size; /* .text at base */
    uint32_t file_size;
} ModInfo;

struct CPU;
/* Module handles are the base addresses (as on Windows). */
uint32_t module_load(struct CPU *c, const char *name, uint32_t *err);  /* LoadLibraryA */
int      module_free(struct CPU *c, uint32_t h);                       /* FreeLibrary; 0 = not a module */
int      module_handle(uint32_t h);                    /* h is a lifted module (mapped or not) */
uint32_t module_by_name(const char *name);             /* GetModuleHandleA: base if mapped, else 0 */
int      module_known_name(const char *name);          /* name is a lifted module, mapped or not */
/* Boot-time preload of a lifted module's image (no DllMain).  After it, the
 * game's own LoadLibrary/GetProcAddress are served from the registry with no
 * file I/O; returns the base, or 0 if the image could not be read. */
uint32_t module_preload(const char *name);
unsigned module_map_attempts(void);                    /* images read from the game folder */
uint32_t module_proc(uint32_t h, uint32_t name_or_ord, uint32_t *err);  /* GetProcAddress */
/* Same lookup with a HOST string: used by win32.c when it binds a STATIC
 * import of a lifted module into the exe's IAT (dice_py.dll's Py_* and its
 * exported data objects), where the name is a compile-time C string. */
uint32_t module_proc_name(uint32_t h, const char *name);
int      module_file_name(uint32_t h, char *out, int n);                /* GetModuleFileNameA */
/* Import calls: the combined table index of a module's first import, and
 * which module an import index belongs to (0 = SPEED2.EXE, 1 = server.dll). */
uint32_t module_imp_first(int m);
int      module_of_import(uint32_t idx);
/* dispatch.c: lifted function at a module address, or 0 */
typedef void (*mod_fn)(struct CPU *);
mod_fn   module_fn_at(uint32_t addr);
/* card t_e006e96e: replace the body of the lifted module function that
 * CONTAINS `addr` with `repl` (entry watch).  The original body is returned by
 * module_fn_at() before the call, so the wrapper can chain to it.  Zero cost
 * while nothing is watched. */
void     module_watch(uint32_t addr, mod_fn repl);
uint32_t module_nearest_fn(uint32_t addr, const char **mod);  /* backtraces */
uint32_t module_fn_from_host(const void *pc);
void     module_report(void);
#endif
