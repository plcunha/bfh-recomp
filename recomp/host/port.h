/* Portable host for the recompiled Battlefield Heroes client.
 *
 * The guest address space IS the host address space: the lifter emits `M32(a) = *(uint32_t*)a`, so a 32-bit build
 * can place the PE image at its ImageBase (0x00400000) and let the recompiled code dereference real pointers.
 * Imports resolve to trampoline addresses outside the code range; rt_call() sees an address that is not guest code
 * and hands it to rt_call_host_raw(), which dispatches by (dll, name).
 *
 * No Windows is involved. Nothing from the original binary is executed: only the C the lifter produced runs.
 */
#pragma once
#include "rt.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* Guest address window. Everything the guest needs lives below 0x10000000 so that the same layout works natively and
 * under Emscripten, whose heap and stack start at GLOBAL_BASE = 0x10000000. */
#define GUEST_BASE        0x00400000u
#define GUEST_STACK_TOP   0x0f000000u
#define GUEST_STACK_SIZE  0x01000000u
#define GUEST_TEB         0x0fe00000u
#define GUEST_TLS         0x0fe01000u
#define GUEST_PEB         0x0fe10000u
#define TRAMP_BASE        0x0ff00000u
#define TRAMP_LIMIT       0x0ff10000u
#define GUEST_WINDOW_END  0x10000000u
/* Return addresses for host-to-guest calls. Never dereferenced; they sit above the image so the client does not
   mistake them for its own code. */
#define SENTINEL_BASE     0x0ffdf000u

#define ARG(n) M32(c->esp + 4 + 4 * (n))
#define GSTR(p) ((char*)(uintptr_t)(p))
#define GWSTR(p) ((uint16_t*)(uintptr_t)(p))
#define CDECL_ARGS 0xff

typedef void (*HleFn)(CPU*);
typedef struct {
    const char* dll;
    const char* name;
    uint8_t argc;   /* stdcall argument count; CDECL_ARGS = caller pops */
    HleFn fn;
} Hle;

/* A data import: the IAT slot holds the address of a variable instead of a trampoline. */
typedef struct {
    const char* dll;
    const char* name;
    void* value;
    uint32_t size;
} HleData;

void hle_register(const Hle* table, int count);
void hle_register_data(const HleData* table, int count);
uint32_t hle_trampoline(const char* dll, const char* name);
int hle_implemented(const char* dll, const char* name);

void port_log(const char* fmt, ...);
void port_fatal(const char* fmt, ...);
void port_note(const char* fmt, ...);   /* boot-progress marker, always shown */

uint32_t guest_alloc(uint32_t size, uint32_t align);
void guest_free(uint32_t p);
uint32_t guest_strdup(const char* s);
uint32_t guest_strdup_w(const uint16_t* s);
/* Calls a guest function from the host, the way a Windows caller would. */
uint32_t guest_call(CPU* c, uint32_t fn, int nargs, ...);
uint32_t guest_call_args(CPU* c, uint32_t fn, int nargs, const uint32_t* args);

extern CPU* g_cpu;
extern uint32_t g_image_base, g_image_end;
extern char g_guest_path[260];
extern char g_guest_cmdline[1024];
extern int g_guest_argc;
extern const char* g_guest_argv[16];
extern int g_trace_api;

uint32_t hle_last_error(void);
void hle_set_last_error(uint32_t e);
uint32_t hle_module_handle(const char* dll);
const char* hle_module_name(uint32_t handle);
void hle_module_add(const char* dll, uint32_t base, uint32_t size);
uint32_t hle_proc_address(const char* dll, const char* name);

void hle_crt_register(void);
void hle_crt_boot(void);
void hle_kernel32_register(void);
void hle_user32_register(void);
void hle_misc_register(void);

/* The install directory the guest sees (GetCurrentDirectory). port_host_path maps it back to port_game_root(): the
   guest only ever handles Windows-style paths, the Linux location never crosses into the image. */
#define GUEST_WIN_ROOT "C:\\BFHeroes"
void port_host_path(const char* guest, char* out, size_t n);
const char* port_game_root(void);
extern int g_window_created;
extern uint32_t g_window_hwnd;
