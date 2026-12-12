/* Core of the portable host: PE image, import trampolines, TEB/PEB/TLS, guest stack, and the entry call. */
#define _GNU_SOURCE
/* System headers first: rt.h names the CPU fields after the x86 registers and would collide with signal.h. */
#include <stdlib.h>
#include <stdarg.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#ifndef __EMSCRIPTEN__
#include <sys/mman.h>
#include <pthread.h>
#include <sys/personality.h>
#endif
#include "port.h"

CPU* g_cpu;
void hle_symbol_hint(uint32_t addr, char* out, size_t n);
static void dump_ring(CPU* c, const char* tag);
uint32_t g_image_base, g_image_end;
char g_guest_path[260];
char g_guest_cmdline[1024];
int g_guest_argc;
const char* g_guest_argv[16];
int g_trace_api;
int g_trace_alloc;
int g_check_heap;

static FILE* log_file;
static uint32_t last_error_value;
static const char* last_api;
static uint32_t last_api_from;
const char* rt_host_name(uint32_t addr);

/* ---- logging ---- */

static void vlog(const char* tag, const char* fmt, va_list ap) {
    char buf[2048];
    vsnprintf(buf, sizeof buf, fmt, ap);
    if (tag) fprintf(stderr, "%s %s\n", tag, buf);
    else fprintf(stderr, "%s\n", buf);
    if (log_file) { fprintf(log_file, "%s%s\n", tag ? tag : "", buf); fflush(log_file); }
}

void port_log(const char* fmt, ...) { va_list ap; va_start(ap, fmt); vlog(0, fmt, ap); va_end(ap); }
void port_note(const char* fmt, ...) { va_list ap; va_start(ap, fmt); vlog("BOOT", fmt, ap); va_end(ap); }
void rt_log(const char* fmt, ...) { va_list ap; va_start(ap, fmt); vlog(0, fmt, ap); va_end(ap); }

static void dump_state(CPU* c) {
    if (!c) return;
    port_log("  eax=%08x ecx=%08x edx=%08x ebx=%08x esp=%08x ebp=%08x esi=%08x edi=%08x",
             c->r[0].d, c->r[1].d, c->r[2].d, c->r[3].d, c->r[4].d, c->r[5].d, c->r[6].d, c->r[7].d);
    for (int k = 16; k > 0; k--) {
        uint32_t p = (c->trace_pos - k) & RT_RING_MASK;
        if (c->trace[p * 4]) port_log("  trace -%02d: %08x (ret %08x)", k, c->trace[p * 4], c->trace[p * 4 + 1]);
    }
}

void port_fatal(const char* fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    port_log("FATAL: %s", buf);
    dump_state(g_cpu);
    if (log_file) { fprintf(log_file, "FATAL: %s\n", buf); fflush(log_file); }
    _exit(3);
}

void rt_fatal(const char* fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    port_fatal("%s", buf);
}

/* ---- guest memory ----
 *
 * Guest allocations come out of the guest window, not out of the host's malloc arena. Two reasons: Windows hands a
 * 32-bit process addresses in the low 2 GB and the client stores pointers in `int`-sized fields, and under
 * Emscripten there is no host heap to point at - the whole guest address space is the linear memory below
 * GLOBAL_BASE. The allocator is a first-fit free list with coalescing, so the client's frees return memory instead
 * of leaking the window. Blocks carry an 8-byte header; payloads stay 16-byte aligned. */

/* The heap starts above the region Emscripten gives its own stack. Under wasm the runtime's stack sits directly
 * below GLOBAL_BASE (--no-stack-first), and a 44 MB stack from 0x01400000 collides with a heap at 0x02000000 -
 * which is what stopped the wasm build from ever booting. Keeping the same constants in both builds means the
 * native and wasm runs place the guest at identical addresses, so a log line means the same thing in both. */
#define GUEST_HEAP_BASE 0x04100000u
#define GUEST_HEAP_END  0x0e000000u

/* Block header. The invariant is that the payload a caller gets is `start + 8` and is always 16-byte aligned, so a
 * block start is always 8 mod 16. Keeping the alignment in the *header* address rather than in a variable pad is
 * what makes free() able to find the header again: p - 8 is the header for every block, always.
 *
 * `size` is the payload span of the block starting at the header (it includes the 8 bytes of slack a split leaves
 * behind, so a block is [start, start + 8 + size) and the next block starts exactly there). */
typedef struct Blk {
    uint32_t span;      /* whole block, header included, always a multiple of 16 */
    uint32_t used;
    uint32_t pad[2];    /* keeps the payload 16-aligned and the header a round 16 bytes */
} Blk;

static uint32_t heap_top;       /* one past the last block of the window */

/* Recent heap operations, so a chain that goes bad can be traced to the call that broke it. */
typedef struct { uint32_t op, ptr, size; } HeapOp;
static HeapOp heap_ring[64];
static uint32_t heap_ring_pos;

static void heap_note(uint32_t op, uint32_t ptr, uint32_t size) {
    HeapOp* e = &heap_ring[heap_ring_pos++ & 63];
    e->op = op; e->ptr = ptr; e->size = size;
}

static void heap_dump_ring(const char* why) {
    port_log("heap: %s; last operations:", why);
    for (int k = 63; k >= 0; k--) {
        HeapOp* e = &heap_ring[(heap_ring_pos - k - 1) & 63];
        if (!e->op) continue;
        port_log("  %s %08x size %u", e->op == 1 ? "alloc" : "free ", e->ptr, e->size);
    }
}

/* First block whose header cannot be true, or 0 when the whole chain adds up to the window.
 * Keeps the last few good blocks so a break can be read as "block X (payload P, span S) claims to end at the bad
 * address" - which is what tells an overrun (span too small for what was written) from a bad free. */
static uint32_t heap_last_good[8];
static uint32_t heap_last_n;

static uint32_t heap_first_bad(void) {
    uint32_t p = GUEST_HEAP_BASE;
    heap_last_n = 0;
    while (p < heap_top) {
        Blk* b = (Blk*)(uintptr_t)p;
        if ((p & 15u) || b->used > 1 || b->span < 16 || (b->span & 15u) || b->span > GUEST_HEAP_END - p) return p;
        heap_last_good[heap_last_n++ & 7] = p;
        p += b->span;
    }
    return p == heap_top ? 0 : p;
}

static void heap_dump_chain(uint32_t bad) {
    port_log("heap: break at %08x; preceding blocks (newest last):", bad);
    uint32_t n = heap_last_n < 8 ? heap_last_n : 8;
    for (uint32_t k = n; k > 0; k--) {
        uint32_t start = heap_last_good[(heap_last_n - k) & 7];
        Blk* b = (Blk*)(uintptr_t)start;
        port_log("  blk %08x span %08x used %u payload %08x ends %08x", start, b->span, b->used, start + 16,
                 start + b->span);
    }
}

/* The client dereferences null and near-null pointers routinely - a failed lookup returns 0 and the caller reads a
   member of it anyway. On Windows that reads the first page, which is mapped but unreadable, so it faults; here it
   would take the whole process down identically. Mapping the low 64 KB as zeroed memory turns those into the harmless
   reads they were in the original runtime and keeps the boot moving. */
static int g_null_page;

static void guest_null_page_map(void) {
    void* p = mmap((void*)0, 0x10000, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    g_null_page = (p == (void*)0);
    port_note("null page %s", g_null_page ? "mapped at 0 (near-null dereferences read as zero)" : "NOT mapped");
}

static void guest_heap_init(void) {
    /* Zero the window first: the client must never see host leftovers, and the header goes in afterwards. */
    memset((void*)(uintptr_t)GUEST_HEAP_BASE, 0, GUEST_HEAP_END - GUEST_HEAP_BASE);
    Blk* b = (Blk*)(uintptr_t)GUEST_HEAP_BASE;
    b->span = GUEST_HEAP_END - GUEST_HEAP_BASE;
    b->used = 0;
    heap_top = GUEST_HEAP_END;
}

/* Allocation histogram: when the guest heap runs out, "who" is only half the answer - the sizes tell you whether it
   is one runaway array or a thousand small objects that are never released. Kept tiny and always on. */
#define HIST_N 64
static struct { uint32_t size, count, bytes; } g_hist[HIST_N];
static int g_hist_n;
static void hist_add(uint32_t size) {
    int i;
    for (i = 0; i < g_hist_n; i++)
        if (g_hist[i].size == size) { g_hist[i].count++; g_hist[i].bytes += size; return; }
    if (g_hist_n < HIST_N) { g_hist[g_hist_n].size = size; g_hist[g_hist_n].count = 1; g_hist[g_hist_n].bytes = size; g_hist_n++; }
}
static void hist_dump(void) {
    int i, j;
    for (i = 0; i < g_hist_n; i++)
        for (j = i + 1; j < g_hist_n; j++)
            if (g_hist[j].bytes > g_hist[i].bytes) { typeof(g_hist[0]) t = g_hist[i]; g_hist[i] = g_hist[j]; g_hist[j] = t; }
    for (i = 0; i < g_hist_n && i < 12; i++)
        port_log("HEAPTOP #%d size %u x %u = %u bytes", i + 1, g_hist[i].size, g_hist[i].count, g_hist[i].bytes);
}

/* The console skips an entire script line when its keyword-filter string pointer is null. Nothing the port runs ever
   constructs that string, so every command in ServerArchives.con is discarded. Build one empty small string on demand
   and hand it out; the dispatcher will simply not find "include"/"run"/"rem" in it and dispatch the command normally. */
/* The client refuses to start unless its command line carries "+sessionId": without it, it shows a MessageBox
   pointing at the official launcher and returns 666. GetCommandLineA/W were not implemented at all, so every run
   took that path. These buffers are built at boot and also published in the PEB process parameters, which is where
   the CRT and the client read the command line before any API call. */
uint32_t g_cmdline_a;
uint32_t g_cmdline_w;

/* Print the tail of the execution ring restricted to one guest range: used to see exactly which instructions a
   guest function ran before it returned, instead of instrumenting every branch by hand. */
void port_dump_ring(CPU* c, uint32_t lo, uint32_t hi, int max_lines) {
    uint32_t total = c->trace_pos;
    uint32_t start = total > 65536u ? total - 65536u : 0u;
    int shown = 0;
    for (uint32_t i = total; i > start && shown < max_lines; i--) {
        uint32_t p = (i - 1u) & 65535u;
        uint32_t e = c->trace[p * 4 + 0];
        uint32_t r = c->trace[p * 4 + 1];
        if (e >= lo && e < hi) {
            port_log("  ring #%u entry=%08x ret=%08x", i - 1u, e, r);
            shown++;
        }
    }
    if (!shown) port_log("  ring: no entries in %08x..%08x", lo, hi);
}

uint32_t port_console_filter(void) {
    static uint32_t s;
    /* A function-local static lives in .bss, and a wild guest store can reach it: the diagnostic counter in hle_crt.c
       was found holding "gma " for exactly that reason. Never hand out a value from here without checking that it is
       still a guest pointer. */
    if (s && (s < 0x04100000u || s >= 0x0e000000u)) {
        static int warns;
        if (warns++ < 4) port_log("CONSOLE-FILTER ptr corrupted (0x%08x); rebuilding", s);
        s = 0;
    }
    if (!s) {
        /* The dispatcher reads its context from this object and the lookup then returns nothing, so the commands are
           still not executed - but supplying it does get the client past the null check and into the dispatch path,
           which is where the remaining work is. Pointing it at the command container instead crashes the dispatcher,
           so that guess was wrong. */
        s = guest_alloc(28, 4);
        if (!s) return 0;
        memset((void*)(uintptr_t)s, 0, 28);
        H32(s + 0x14u) = 0;
        H32(s + 0x18u) = 15;
        H8(s + 4u) = 0;
        port_note("console dispatch context at %08x", s);
    }
    return s;
}

/* Live-byte accounting: the heap is a first-fit chain with a 16-byte header per block, so if the client is leaking
   the window fills no matter how good the allocator is. Logging the balance every 10k requests says whether the run
   is leaking (live grows without bound) or genuinely needs more than 166 MB. */
static uint64_t g_live_bytes;
static uint32_t g_alloc_calls, g_free_calls;

uint32_t guest_alloc(uint32_t size, uint32_t align) {
    /* A runaway allocation loop used to consume the whole 166 MB window before reporting, which made every debug run
       expensive. Counting allocations bounds the damage: the storm is reported with the call ring while the run is
       still cheap, and the ceiling is far above anything the client legitimately needs at boot. */
    {
        static uint32_t calls;
        if (++calls > 400000u) {
            port_log("allocation storm: %u calls, top %08x, size %u", calls, heap_top, size);
            port_fatal("allocation storm (%u calls); aborting instead of draining the heap", calls);
        }
    }
    (void)align;                                    /* every payload is 16-aligned by construction */
    uint32_t need = ((size < 1 ? 1 : size) + 15u) & ~15u;
    if (g_check_heap) {
        uint32_t bad = heap_first_bad();
        if (bad) {
            port_log("heap: chain broken at %08x (request %u)", bad, size);
            heap_dump_chain(bad);
            heap_dump_ring("broken");
            port_fatal("heap corruption");
        }
    }
    uint32_t p = GUEST_HEAP_BASE;
    while (p < heap_top) {
        Blk* b = (Blk*)(uintptr_t)p;
        /* A header that cannot describe a block means something wrote over it. Advancing by its value would either
           loop forever or step out of the window, so step over the damaged 16 bytes and keep serving the rest of the
           heap: one lost header must not cost the whole run. */
        if (b->span < 16u || (b->span & 15u) || b->span > GUEST_HEAP_END - p) {
            static int once;
            if (!once++) port_log("heap: damaged header at %08x (span %08x, used %u); stepping over it", p, b->span, b->used);
            p += 16;
            continue;
        }
        if (!b->used && b->span >= need + 16) {
            if (b->span >= 16u + need + 16u) {                  /* split the tail off */
                Blk* nb = (Blk*)(uintptr_t)(p + 16 + need);
                nb->span = b->span - 16 - need;
                nb->used = 0;
                b->span = 16 + need;
            }
            b->used = 1;
            g_live_bytes += b->span;
            if ((++g_alloc_calls % 10000u) == 0u) {
                port_log("HEAP live=%lluKB allocs=%u frees=%u top=%08x",
                         (unsigned long long)(g_live_bytes / 1024u), g_alloc_calls, g_free_calls, heap_top);
                /* Where is the run spending its time? The last few guest functions entered answer that better than
                   any guess about which loop is spinning. */
                if (g_cpu) {
                    for (uint32_t i = g_cpu->trace_pos; i > (g_cpu->trace_pos > 24u ? g_cpu->trace_pos - 24u : 0u); i--) {
                        uint32_t q = (i - 1u) & RT_RING_MASK;
                        port_log("    spinring entry=%08x ret=%08x", g_cpu->trace[q * 4], g_cpu->trace[q * 4 + 1]);
                    }
                }
            }
            memset((void*)(uintptr_t)(p + 16), 0, need);
            if (g_trace_alloc) fprintf(stderr, "alloc %08x size %u\n", p + 16, size);
            if (size > 4096u) {
                static uint32_t big;
                if (big++ < 24) {
                    uint32_t cs = g_cpu ? g_cpu->trace[((g_cpu->trace_pos - 1u) & RT_RING_MASK) * 4u] : 0;
                    uint32_t cs2 = g_cpu ? g_cpu->trace[((g_cpu->trace_pos - 2u) & RT_RING_MASK) * 4u] : 0;
                    char sym[96], sym2[96];
                    hle_symbol_hint(cs, sym, sizeof sym);
                    hle_symbol_hint(cs2, sym2, sizeof sym2);
                    port_log("BIGALLOC %u bytes -> %08x from %08x %s | caller %08x %s", size, p + 16, cs, sym, cs2, sym2);
                    if (big == 1u && g_cpu) dump_ring(g_cpu, "BIGALLOC-RING");
                }
            }
            /* Periodic sample of who is allocating: the guest address at the top of the call ring. A leak shows up
               here as the same caller repeated while the heap shrinks, which beats guessing from a final dump. */
            {
                static uint32_t sample;
                if (++sample % 2000u == 0u && g_cpu) {
                    uint32_t idx = (g_cpu->trace_pos - 1u) & RT_RING_MASK;
                    uint32_t caller = g_cpu->trace[idx * 4];
                    char sym[128];
                    hle_symbol_hint(caller, sym, sizeof sym);
                    port_log("ALLOCSAMPLE %u: caller %08x %s size %u top %08x", sample, caller, sym, size, heap_top);
                }
            }
            heap_note(1, p + 16, need);
            hist_add(size);
            return p + 16;
        }
        p += b->span;
    }
    if (g_trace_alloc) fprintf(stderr, "alloc FAILED size %u\n", size);
    {
        uint32_t p2 = GUEST_HEAP_BASE, free_bytes = 0, free_blocks = 0, biggest = 0;
        while (p2 < heap_top) {
            Blk* b2 = (Blk*)(uintptr_t)p2;
            if (!b2->used) { free_bytes += b2->span - 16; free_blocks++; if (b2->span > biggest) biggest = b2->span; }
            if (b2->span < 16 || (b2->span & 15u) || b2->span > GUEST_HEAP_END - p2) {
                /* The walk stopped inside a bad block header: that is corruption, not exhaustion, and the address is
                   the only thing that says which allocation was overrun. */
                port_log("heap walk broke at %08x: span=%08x used=%u (top %08x)", p2, b2->span, b2->used, heap_top);
                heap_dump_chain(p2);
                break;
            }
            p2 += b2->span;
        }
        port_log("heap: top %08x, free %u bytes in %u blocks, largest %u, requested %u", heap_top, free_bytes,
                 free_blocks, biggest, size);
    }
    hist_dump();
    port_fatal("guest heap exhausted (%u bytes requested, window %08x..%08x)",
               size, GUEST_HEAP_BASE, GUEST_HEAP_END);
    return 0;
}

/* A block start is 16-aligned and its span fits in the window. Used to catch a free() of an interior pointer before
   it corrupts the chain. */
static int heap_block_valid(uint32_t start) {
    if (start < GUEST_HEAP_BASE || start >= GUEST_HEAP_END || (start & 15u)) return 0;
    Blk* b = (Blk*)(uintptr_t)start;
    return b->span >= 16 && (b->span & 15u) == 0 && b->span <= GUEST_HEAP_END - start;
}

void guest_free(uint32_t p) {
    if (!p || p < GUEST_HEAP_BASE + 16 || p >= GUEST_HEAP_END) return;
    if (!heap_block_valid(p - 16)) {
        static int n;
        if (n++ < 8) {
            Blk* hb = (Blk*)(uintptr_t)(p - 16);
            port_log("heap: free of %08x is not a block payload (header %08x invalid: span=%08x used=%u)",
                     p, p - 16, hb->span, hb->used);
            {   /* Raw neighbourhood: a zero header means the block was never formatted here (interior pointer) or
                   something wrote over it. Sixteen dwords either side is enough to recognise a block chain. */
                const uint32_t* w = (const uint32_t*)(uintptr_t)(p - 32);
                port_log("heap: raw %08x: %08x %08x %08x %08x | %08x %08x %08x %08x",
                         p - 32, w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7]);
            }
            heap_dump_ring("invalid-free");
        }
        return;
    }
    heap_note(2, p, 0);
    Blk* b = (Blk*)(uintptr_t)(p - 16);
    if (b->used) { g_free_calls++; if (g_live_bytes >= b->span) g_live_bytes -= b->span; else g_live_bytes = 0; }
    b->used = 0;
    /* Coalesce with the following block while it is free. */
    for (;;) {
        uint32_t next = (p - 16) + b->span;
        if (next >= heap_top) break;
        Blk* nb = (Blk*)(uintptr_t)next;
        /* A zeroed neighbour header (span 0, used 0) looked free and added 0 forever: the boot hung here inside
           0x803ee4's string dtor. Never merge into a header that cannot describe a block; guest_alloc steps over it. */
        if (nb->used || !heap_block_valid(next)) break;
        b->span += nb->span;
    }
}

uint32_t guest_strdup(const char* s) {
    uint32_t p = guest_alloc((uint32_t)strlen(s) + 1, 16);
    strcpy(GSTR(p), s);
    return p;
}

uint32_t guest_strdup_w(const uint16_t* s) {
    uint32_t n = 0;
    while (s[n]) n++;
    uint32_t p = guest_alloc((n + 1) * 2, 16);
    memcpy(GWSTR(p), s, (n + 1) * 2);
    return p;
}

/* ---- import trampolines ---- */

typedef struct {
    const char* dll;
    const char* name;
    uint8_t argc;
    HleFn fn;
    int logged;
} Tramp;

static Tramp* tramps;
static int tramp_count, tramp_cap;
static const Hle* reg_tables[64];
static int reg_counts[64], reg_n;
static const HleData* data_tables[8];
static int data_counts[8], data_n;

void hle_register(const Hle* table, int count) {
    if (reg_n < 64) { reg_tables[reg_n] = table; reg_counts[reg_n] = count; reg_n++; }
}
void hle_register_data(const HleData* table, int count) {
    if (data_n < 8) { data_tables[data_n] = table; data_counts[data_n] = count; data_n++; }
}

static const Hle* find_hle(const char* dll, const char* name) {
    for (int t = 0; t < reg_n; t++)
        for (int i = 0; i < reg_counts[t]; i++) {
            const Hle* h = &reg_tables[t][i];
            if (!strcasecmp(h->dll, dll) && !strcmp(h->name, name)) return h;
        }
    return 0;
}

static const HleData* find_data(const char* dll, const char* name) {
    for (int t = 0; t < data_n; t++)
        for (int i = 0; i < data_counts[t]; i++) {
            const HleData* h = &data_tables[t][i];
            if (!strcasecmp(h->dll, dll) && !strcmp(h->name, name)) return h;
        }
    return 0;
}

int hle_implemented(const char* dll, const char* name) { return find_hle(dll, name) != 0; }

uint32_t hle_trampoline(const char* dll, const char* name) {
    const HleData* d = find_data(dll, name);
    if (d) {
        /* Data import: the IAT slot holds the address of a HOST variable the guest dereferences
         * (MSVCR90!_acmdln, string npos, cout objects, ...). Register the range so the strict guest
         * accessors let this one legitimate host<-guest crossing through. */
        rt_oob_allow((uint32_t)(uintptr_t)d->value, d->size);
        return (uint32_t)(uintptr_t)d->value;          /* data import: IAT slot holds the address */
    }
    for (int i = 0; i < tramp_count; i++)
        if (!strcasecmp(tramps[i].dll, dll) && !strcmp(tramps[i].name, name))
            return TRAMP_BASE + (uint32_t)i * 16u;
    if (tramp_count >= tramp_cap) {
        tramp_cap = tramp_cap ? tramp_cap * 2 : 1024;
        tramps = realloc(tramps, (size_t)tramp_cap * sizeof *tramps);
    }
    const Hle* h = find_hle(dll, name);
    Tramp* t = &tramps[tramp_count];
    t->dll = dll; t->name = name;
    t->argc = h ? h->argc : CDECL_ARGS;
    t->fn = h ? h->fn : 0;
    t->logged = 0;
    if (!h) {
        static int warned;
        if (warned++ < 0) {}
    }
    return TRAMP_BASE + (uint32_t)tramp_count++ * 16u;
}

/* Stack bytes a MSVC-mangled function cleans up itself, or 0 when the name says nothing useful.
 *
 * A stub that returns without popping its arguments leaves esp below where the caller expects it, and the caller's
 * next `ret` then reads a stale slot — which shows up as a wild jump, not as a missing stub. The qualifier group after
 * the class name is <access><cv><callconv>, and the call convention decides who pops: A=__cdecl (caller pops),
 * E=__thiscall, G=__stdcall, I=__fastcall (callee pops). Every x86 stack slot is at least 4 bytes, so each parameter
 * is one dword and `this` is one more. */
static const char* mangled_skip_type(const char* p) {
    while (*p == 'P' || *p == 'Q' || *p == 'R' || *p == 'S' || *p == 'A' || *p == 'B') p++;
    if (*p == 'V' || *p == 'U') {                    /* class/struct/enum name: up to its terminating '@' */
        p++;
        while (*p && *p != '@') p++;
        if (*p) p++;
        while (*p == '@') p++;
        return p;
    }
    if (*p == '?') {                                 /* nested qualified name: stop after its closing '@@' */
        const char* q = strstr(p, "@@");
        if (!q) return p + strlen(p);
        return q + 2;
    }
    return *p ? p + 1 : p;
}

static int mangled_stack_dwords(const char* name) {
    if (!name || name[0] != '?') return 0;
    const char* q = 0;
    for (const char* s = name; (s = strstr(s, "@@")) != 0; s += 2) {
        const char* r = s + 2;
        if (r[0] >= 'A' && r[0] <= 'Z' && r[1] >= 'A' && r[1] <= 'Z' && strchr("AEGI", r[2])) { q = r; break; }
    }
    if (!q) return 0;
    char cc = q[2];
    if (cc != 'E' && cc != 'G' && cc != 'I') return 0;
    const char* p = q + 3;
    if (*p == '@') p++;                              /* no return type given (ctors/dtors/operators) */
    else if (*p) p = mangled_skip_type(p);
    int nparams = 0;
    if (*p == 'X') p++;                              /* void parameter list */
    else
        while (*p && *p != 'Z' && nparams < 24) {
            p = mangled_skip_type(p);
            nparams++;
            while (*p == '@') p++;
        }
    return 1 + nparams;                              /* + `this` */
}

/* Called by rt_call() for any target outside the recompiled code range. */
void rt_call_host_raw(CPU* c, uint32_t target) {
    if (target >= TRAMP_BASE && target < TRAMP_LIMIT && ((target - TRAMP_BASE) % 16) == 0) {
        Tramp* t = &tramps[(target - TRAMP_BASE) / 16];
        uint32_t from = H32(c->esp);
        if (target == 0x0ff02360u) port_log("TRAMP566 = %s!%s", t->dll, t->name);
        if (target == 0x0ff003e0u) port_log("TRAMP62(WinMain) = %s!%s", t->dll, t->name);
        if (!t->fn) {
            if (!t->logged++) port_log("STUB %s!%s (unimplemented, returns 0) first called from %08x", t->dll, t->name, from);
            if (getenv("BFH_DBG_STUBCALLS"))
                port_log("STUBCALL %s!%s from %08x ecx=%08x args %08x %08x %08x %08x", t->dll, t->name, from, c->ecx,
                         H32(c->esp + 4), H32(c->esp + 8), H32(c->esp + 12), H32(c->esp + 16));
            c->eax = 0;
            /* The stub must leave esp pointing at the caller's own return address. The mangling gives the intended
               count; if it disagrees with what is on the stack (templates in a parameter list are easy to mis-count),
               the real count is recovered by looking for the first slot that holds recompiled code. */
            int guess = mangled_stack_dwords(t->name);
            if (guess > 0 && rt_lookup(H32(c->esp + 4u * (uint32_t)(guess + 1)), 0)) {
                c->esp += 4u * (uint32_t)(guess + 1);
                return;
            }
            for (unsigned d = 0; d < 12; d++)
                if (rt_lookup(H32(c->esp + 4u + 4u * d), 0)) { c->esp += 4u + 4u * d; return; }
            c->esp += guess > 0 ? 4u * (uint32_t)(guess + 1) : 4u;
            return;
        }
        if (g_trace_api) port_log("api %s!%s from %08x args %08x %08x %08x %08x", t->dll, t->name, from,
                                  H32(c->esp + 4), H32(c->esp + 8), H32(c->esp + 12), H32(c->esp + 16));
        last_api = rt_host_name(target);
        last_api_from = from;
        t->fn(c);
        if (g_trace_api) port_log("    -> %08x", c->eax);
        /* After a correct call the stack top must hold the caller's next instruction. When it does not, this import
           cleaned up the wrong number of argument dwords and every later frame in the caller is shifted. */
        if (t->argc != CDECL_ARGS && !c->pend && !rt_lookup(H32(c->esp), 0)) {
            static int pm_;
            if (pm_++ < 12) port_log("POPMISMATCH %s!%s argc=%d next=%08x", t->dll, t->name, t->argc, H32(c->esp));
        }
        if (!c->pend) c->esp += 4 + (t->argc == CDECL_ARGS ? 0 : 4u * t->argc);
        return;
    }
    /* A call through a null vtable slot is what a failed lookup looks like once nothing else masks it. The client's
       own code cannot recover from it, but aborting the whole run teaches us nothing: return zero and unwind the
       arguments the way the stub path does, and the console keeps going to the next command. */
    if (target == 0u) {
        /* A virtual call through a null slot. Guessing how many argument dwords the missing callee would have
           cleaned used to hide the real damage: a wrong guess leaves esp off by 4/8/12 bytes and the next `ret`
           pops data, which then looks like a mysterious jump into the heap. Pop exactly the return address, say
           who called, and let the frame error surface where it actually happens. */
        uint32_t retaddr = H32(c->esp);
        uint32_t esp_before = c->esp;
        c->eax = 0;
        c->esp += 4u;
        static int n0;
        if (n0++ < 16)
            port_log("NULLCALL from=%08x esp=%08x ecx=%08x ebp=%08x arg1=%08x [arg1]=%08x args=%08x %08x %08x", retaddr, esp_before, c->ecx, c->ebp,
                     (c->ebp ? H32(c->ebp + 0x20cu) : 0u), (c->ebp && H32(c->ebp + 0x20cu) ? H32(H32(c->ebp + 0x20cu)) : 0u),
                     H32(esp_before + 4u), H32(esp_before + 8u), H32(esp_before + 12u));
        return;
    }
    port_fatal("call to unknown host address %08x (bytes %02x %02x %02x %02x, from %08x)", target, H8(target),
               H8(target + 1), H8(target + 2), H8(target + 3), H32(c->esp));
}

static char g_namebuf[192];
const char* rt_host_name(uint32_t addr) {
    char* buf = g_namebuf;
    if (addr >= TRAMP_BASE && addr < TRAMP_LIMIT && ((addr - TRAMP_BASE) % 16) == 0) {
        Tramp* t = &tramps[(addr - TRAMP_BASE) / 16];
        snprintf(buf, sizeof g_namebuf, "%s!%s", t->dll, t->name);
        return buf;
    }
    snprintf(buf, sizeof g_namebuf, "host@%08x", addr);
    return buf;
}
void rt_describe_arg(uint32_t v, char* out, unsigned size) { snprintf(out, size, "%08x", v); }

/* Names from the RTTI map (work/symbols-compact.tsv), so a call ring reads as classes, not bare addresses. */
static uint32_t* sym_addr;
static const char** sym_name;
static int sym_count;

static void symbols_load(void) {
    const char* env = getenv("BFH_SYMBOLS");
    const char* path = env ? env : "/root/bfh-work/recomp/work/symbols-compact.tsv";
    FILE* f = fopen(path, "r");
    if (!f) return;
    int cap = 1 << 16;
    sym_addr = malloc((size_t)cap * sizeof *sym_addr);
    sym_name = malloc((size_t)cap * sizeof *sym_name);
    char buf[256];
    while (fgets(buf, sizeof buf, f)) {
        char* tab = strchr(buf, '\t');
        if (!tab) continue;
        if (sym_count >= cap) {
            cap *= 2;
            sym_addr = realloc(sym_addr, (size_t)cap * sizeof *sym_addr);
            sym_name = realloc(sym_name, (size_t)cap * sizeof *sym_name);
        }
        *tab = 0;
        sym_addr[sym_count] = (uint32_t)strtoul(buf, 0, 16);
        size_t k = strlen(tab + 1);
        while (k && (tab[1 + k - 1] == '\n' || tab[1 + k - 1] == '\r')) tab[1 + k-- - 1] = 0;
        sym_name[sym_count] = strdup(tab + 1);
        sym_count++;
    }
    fclose(f);
}

void hle_symbol_hint(uint32_t addr, char* out, size_t n) {
    out[0] = 0;
    if (!sym_count) { static int tried; if (!tried) { tried = 1; symbols_load(); } if (!sym_count) return; }
    int lo = 0, hi = sym_count - 1, hit = -1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (sym_addr[mid] == addr) { hit = mid; break; }
        if (sym_addr[mid] < addr) lo = mid + 1; else hi = mid - 1;
    }
    if (hit >= 0) snprintf(out, n, "%s", sym_name[hit]);
}

/* Dumps the recent guest call ring, oldest first, with the arguments the call was made with. */
static void dump_ring(CPU* c, const char* tag) {
    uint32_t total = c->trace_pos;
    uint32_t n = total > 1024u ? 1024u : total;
    uint32_t first = total - n;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t idx = (first + i) & RT_RING_MASK;
        uint32_t e = c->trace[idx * 4];
        if (!e) continue;
        uint32_t sp = c->trace[idx * 4 + 2];
        char sym[128];
        hle_symbol_hint(e, sym, sizeof sym);
        port_note("%s ring %04u: %08x %s%s esp=%08x args %08x %08x %08x %08x %08x %08x",
                  tag, i, e, sym, sym[0] ? "" : "", sp,
                  H32(sp + 4), H32(sp + 8), H32(sp + 12), H32(sp + 16), H32(sp + 20), H32(sp + 24));
    }
}

/* Last API the guest called, so a crash report says what it was doing. */
static const char* last_api = "-";
static uint32_t last_api_from;

static void on_fault(int sig, siginfo_t* si, void* uc) {
    (void)uc;
    port_log("*** SIGNAL %d (%s) at address %p", sig, strsignal(sig), si->si_addr);
    port_log("*** last host call: %s from %08x", last_api, last_api_from);
    if (g_cpu) {
        dump_state(g_cpu);
        dump_ring(g_cpu, "***");
    }
    if (log_file) fflush(log_file);
    _exit(4);
}

/* ---- module handles ---- */

typedef struct { char dll[64]; uint32_t base, size; } Module;
static Module modules[64];
static int module_count;

void hle_module_add(const char* dll, uint32_t base, uint32_t size) {
    if (module_count >= 64) return;
    snprintf(modules[module_count].dll, sizeof modules[0].dll, "%s", dll);
    modules[module_count].base = base;
    modules[module_count].size = size;
    module_count++;
}

uint32_t hle_module_handle(const char* dll) {
    for (int i = 0; i < module_count; i++)
        if (!strcasecmp(modules[i].dll, dll)) return modules[i].base;
    return 0;
}

const char* hle_module_name(uint32_t handle) {
    for (int i = 0; i < module_count; i++)
        if (modules[i].base == handle) return modules[i].dll;
    return 0;
}

/* Recompiled-module export table (name -> guest VA), filled by parse_exports when a plugin DLL is mapped. */
typedef struct { char dll[64]; char name[160]; uint32_t va; } Export;
static Export exports[8192];
static int export_count;

/* GetProcAddress for a stub module: hand back the trampoline, so LoadLibrary+GetProcAddress works. */
uint32_t hle_proc_address(const char* dll, const char* name) {
    /* A recompiled plugin module exports real code: return its guest VA, not a trampoline. */
    for (int i = 0; i < export_count; i++)
        if (!strcasecmp(exports[i].dll, dll) && !strcmp(exports[i].name, name)) return exports[i].va;
    for (int t = 0; t < reg_n; t++)
        for (int i = 0; i < reg_counts[t]; i++)
            if (!strcasecmp(reg_tables[t][i].dll, dll) && !strcmp(reg_tables[t][i].name, name)) return hle_trampoline(dll, name);
    for (int t = 0; t < data_n; t++)
        for (int i = 0; i < data_counts[t]; i++)
            if (!strcasecmp(data_tables[t][i].dll, dll) && !strcmp(data_tables[t][i].name, name)) return hle_trampoline(dll, name);
    return 0;
}

/* ---- recompiled plugin modules (the client's DLLs, lifted + rebased into the guest window) ---- */
static void map_fixed(uint32_t addr, uint32_t size, const char* what);
static uint8_t* read_file(const char* path, uint32_t* out_size);
static void fix_imports(uint32_t base);

/* DllMain entries of recompiled modules, run once after the CPU is set up (DLL_PROCESS_ATTACH). The PE
 * AddressOfEntryPoint is DllMainCRTStartup: it runs the module's CRT init (_initterm, security cookie)
 * before DllMain, which the game's LoadLibrary would normally do. Without it the module's globals are raw. */
static struct { uint32_t base, entry; } mod_dllmains[8];
static int mod_dllmain_n;

/* Read a mapped module's export directory and record name -> guest VA so GetProcAddress resolves real code. */
static void parse_exports(uint32_t base, const char* dll) {
    uint32_t pe = H32(base + 0x3C);
    uint32_t edir = H32(base + pe + 24 + 96 + 0);          /* DataDirectory[0].VirtualAddress */
    if (!edir) return;
    uint32_t e = base + edir;
    uint32_t nnames = H32(e + 24);                         /* NumberOfNames */
    uint32_t afunc = H32(e + 28), aname = H32(e + 32), aord = H32(e + 36);
    int added = 0;
    for (uint32_t i = 0; i < nnames; i++) {
        const char* nm = (const char*)(uintptr_t)(base + H32(base + aname + 4u * i));
        uint16_t ord = *(uint16_t*)(uintptr_t)(base + aord + 2u * i);
        uint32_t fva = H32(base + afunc + 4u * ord);
        if (!fva || export_count >= (int)(sizeof exports / sizeof exports[0])) continue;
        snprintf(exports[export_count].dll, sizeof exports[0].dll, "%s", dll);
        snprintf(exports[export_count].name, sizeof exports[0].name, "%s", nm);
        exports[export_count].va = base + fva;
        export_count++; added++;
    }
    port_note("module %s: %d named exports", dll, added);
}

/* Map a rebased DLL image into the guest window, bind its imports to HLE trampolines, register its lifted
 * code with the runtime dispatch, and record its exports. `reg` is the module's <prefix>_register() from
 * module_table.py (calls rt_module_register). The image must already be rebased to a free guest base. */
static void load_module(const char* path, const char* name, void (*reg)(void)) {
    uint32_t n; uint8_t* raw = read_file(path, &n);
    if (n < 0x400) port_fatal("%s is too small to be a PE", path);
    uint32_t pe = *(uint32_t*)(raw + 0x3C);
    if (memcmp(raw + pe, "PE\0\0", 4)) port_fatal("%s is not a PE", path);
    uint32_t base = *(uint32_t*)(raw + pe + 24 + 28);
    uint32_t imsz = *(uint32_t*)(raw + pe + 24 + 56);
    uint16_t nsec = *(uint16_t*)(raw + pe + 6);
    uint16_t optsz = *(uint16_t*)(raw + pe + 20);
    port_note("module %s: base %08x, image %u bytes, %u sections", name, base, imsz, nsec);
    map_fixed(base, (imsz + 0xFFFu) & ~0xFFFu, name);
    uint32_t hdrsz = *(uint32_t*)(raw + pe + 24 + 60);
    if (hdrsz > n) hdrsz = n;
    memcpy((void*)(uintptr_t)base, raw, hdrsz);
    uint8_t* sh = raw + pe + 24 + optsz;
    for (int i = 0; i < nsec; i++, sh += 40) {
        uint32_t vsz = *(uint32_t*)(sh + 8), va = *(uint32_t*)(sh + 12), rsz = *(uint32_t*)(sh + 16);
        uint32_t off = *(uint32_t*)(sh + 20);
        if (!vsz || !off) continue;
        if (off + rsz > n) port_fatal("module %s section %d past EOF", name, i);
        memcpy((void*)(uintptr_t)(base + va), raw + off, rsz);
    }
    free(raw);
    fix_imports(base);
    if (reg) reg();
    hle_module_add(name, base, imsz);
    parse_exports(base, name);
    uint32_t ep_rva = H32(base + H32(base + 0x3C) + 24 + 16);   /* AddressOfEntryPoint = DllMainCRTStartup */
    if (ep_rva && mod_dllmain_n < (int)(sizeof mod_dllmains / sizeof mod_dllmains[0])) {
        mod_dllmains[mod_dllmain_n].base = base;
        mod_dllmains[mod_dllmain_n].entry = base + ep_rva;
        mod_dllmain_n++;
    }
}

/* Run each recompiled module's DllMainCRTStartup with DLL_PROCESS_ATTACH, once the CPU exists. */
static void run_module_dllmains(void) {
    for (int i = 0; i < mod_dllmain_n; i++) {
        uint32_t args[3] = { mod_dllmains[i].base, 1u /* DLL_PROCESS_ATTACH */, 0u };
        port_note("module DllMain %08x (DLL_PROCESS_ATTACH)", mod_dllmains[i].entry);
        uint32_t r = guest_call_args(g_cpu, mod_dllmains[i].entry, 3, args);
        port_note("module DllMain -> %u", r);
    }
}

/* ---- last error ---- */

uint32_t hle_last_error(void) { return last_error_value; }
void hle_set_last_error(uint32_t e) { last_error_value = e; }

/* ---- guest calls from the host ---- */

static uint32_t call_depth;

uint32_t guest_call_args(CPU* c, uint32_t fn, int nargs, const uint32_t* args) {
    uint32_t ret = SENTINEL_BASE + 4 * (call_depth++ & 0xFFF);
    uint32_t saved_esp = c->esp;
    if (nargs > 0) c->esp -= 4u * (uint32_t)nargs;
    for (int i = 0; i < nargs; i++) H32(c->esp + 4u * (uint32_t)i) = args[i];
    PUSH(ret);
    uint32_t save = c->pend;
    c->pend = 0;
    RtFn f = rt_lookup(fn, 0);
    if (!f) {
        /* Discovery mode: an initializer list or a vtable can point at code the static pass could not attribute. In
           this mode the address is recorded and the call skipped, so one run reports every missing block instead of
           dying at the first one. A normal run still treats it as fatal. */
        if (getenv("BFH_SOFT_MISSING")) {
            port_log("MISSINGCODE %08x", fn);
            if (log_file) { fprintf(log_file, "MISSINGCODE %08x\n", fn); fflush(log_file); }
            c->eax = 0;
            return 0;
        }
        port_fatal("guest_call: no recompiled code at %08x", fn);
    }
    f(c, fn, ret);
    call_depth--;
    if (c->pend) { /* an indirect tail call escaped: follow it */
        uint32_t tgt = c->pend_target;
        c->pend = 0;
        RtFn g = rt_lookup(tgt, 0);
        if (g) g(c, tgt, ret);
    }
    c->pend = save;
    c->esp = saved_esp;      /* a call always returns with the caller's esp restored */
    return c->eax;
}

uint32_t guest_call(CPU* c, uint32_t fn, int nargs, ...) {
    uint32_t args[16];
    va_list ap;
    va_start(ap, nargs);
    for (int i = 0; i < nargs && i < 16; i++) args[i] = va_arg(ap, uint32_t);
    va_end(ap);
    return guest_call_args(c, fn, nargs, args);
}

/* ---- PE image ---- */

static void map_fixed(uint32_t addr, uint32_t size, const char* what) {
#ifdef __EMSCRIPTEN__
    /* WebAssembly has one linear memory: the region is already addressable, it only has to be inside the window the
       guest owns and clear of the runtime's own heap (which starts at GLOBAL_BASE). */
    if (addr + size > GUEST_WINDOW_END) port_fatal("%s at %08x+%x is outside the guest window", what, addr, size);
    memset((void*)(uintptr_t)addr, 0, size);
#else
    void* p = mmap((void*)(uintptr_t)addr, size, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p != (void*)(uintptr_t)addr) port_fatal("cannot map %s at %08x: %s", what, addr, strerror(errno));
#endif
}

static uint8_t* read_file(const char* path, uint32_t* out_size) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) port_fatal("cannot open %s: %s", path, strerror(errno));
    off_t n = lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET);
    uint8_t* b = malloc((size_t)n);
    if (read(fd, b, (size_t)n) != n) port_fatal("short read on %s", path);
    close(fd);
    *out_size = (uint32_t)n;
    return b;
}

/* Walks the import directory of the loaded image and writes a trampoline address into every IAT slot. */
static void fix_imports(uint32_t base) {
    uint32_t pe = H32(base + 0x3C);
    uint32_t idir = H32(base + pe + 24 + 96 + 8);          /* DataDirectory[1].VirtualAddress */
    uint32_t idir_size = H32(base + pe + 24 + 96 + 12);
    port_note("import directory: rva %08x size %08x (pe %08x)", idir, idir_size, pe);
    if (!idir) { port_note("no import directory"); return; }
    int total = 0, unknown = 0;
    for (uint32_t d = base + idir; d < base + idir + idir_size; d += 20) {
        uint32_t name_rva = H32(d + 12);
        if (!name_rva) break;
        const char* dll = (const char*)(uintptr_t)(base + name_rva);
        uint32_t oft = H32(d);          /* OriginalFirstThunk */
        uint32_t ft = H32(d + 16);      /* FirstThunk */
        if (!ft) continue;
        uint32_t thunk = oft ? oft : ft;
        for (int k = 0;; k++) {
            uint32_t v = H32(base + thunk + 4u * (uint32_t)k);
            if (!v) break;
            const char* fname = 0;
            if (!(v & 0x80000000u)) fname = (const char*)(uintptr_t)(base + v + 2);
            uint32_t slot = base + ft + 4u * (uint32_t)k;
            if (slot == 0x12b95b4u && fname) port_note("IATSLOT 12b95b4 = %s!%s", dll, fname);
            if ((slot == 0x12b9598u || slot == 0x12b9510u || slot == 0x12b9518u || slot == 0x12b9614u || slot == 0x12b9538u) && fname) port_note("IATSLOT %08x = %s!%s", slot, dll, fname);
            if (slot == 0x12b965cu && fname) port_note("IATSLOT 012b965c = %s!%s implemented=%d", dll, fname, hle_implemented(dll, fname));
            if ((slot == 0x12b942cu || slot == 0x12b9428u || slot == 0x12b941cu || slot == 0x12b9424u || slot == 0x12b9420u) && fname)
                port_note("IATSLOT %08x = %s!%s implemented=%d", slot, dll, fname, hle_implemented(dll, fname));
            if (fname) {
                if (!hle_implemented(dll, fname) && !find_data(dll, fname)) {
                    unknown++;
                    if (getenv("BFH_LIST_STUBS")) port_note("MISSING %s!%s", dll, fname);
                }
                H32(slot) = hle_trampoline(dll, fname);
                /* Two different operators share the "?8DU" prefix: (string,string) and (string,char*). If they end
                   up bound to the same handler the comparison silently reads the wrong operand and never matches,
                   which is exactly the shape of a lookup loop that inserts the same key forever. */
                if (strstr(fname, "?8DU")) {
                    uint32_t ta = H32(slot), idx = (ta - TRAMP_BASE) / 16u;
                    port_note("TRAMP %08x addr=%08x idx=%u argc=%d fn=%p tail=%s", slot, ta, idx,
                              (int)tramps[idx].argc, (void*)(uintptr_t)tramps[idx].fn, fname + strlen(fname) - 12);
                }
            } else {
                H32(slot) = hle_trampoline(dll, "__ordinal");
                unknown++;
            }
            total++;
        }
        /* Register the imported DLL by NAME only (base 0). Giving it the importing image's base collided
           handles: hle_module_name(module_base) then returned an imported DLL instead of the module itself,
           so GetProcAddress(RendDX9.dll, "initDll") resolved against the wrong name. HLE GetProcAddress
           searches the handler tables by name regardless; LoadLibraryA creates a real stub base on demand. */
        hle_module_add(dll, 0, 0);
    }
    port_note("imports: %d slots, %d without an implementation (soft stubs)", total, unknown);
    /* A name can be bound more than once if the two registrations disagree on the dll spelling; the second entry then
       reports the same name from a different address, which makes a missing handler look like it is being called. */
    {
        int dup = 0;
        for (int i = 0; i < tramp_count; i++)
            if (strstr(tramps[i].name, "?8DU")) {
                port_note("TRAMPDUP idx=%d dll=%s addr=%08x fn=%p tail=%s", i, tramps[i].dll,
                          TRAMP_BASE + (uint32_t)i * 16u, (void*)(uintptr_t)tramps[i].fn,
                          tramps[i].name + strlen(tramps[i].name) - 12);
                dup++;
            }
        port_note("TRAMPDUP ?8DU entries=%d (of %d)", dup, tramp_count);
    }
}

static void load_image(const char* path) {
    uint32_t n;
    uint8_t* raw = read_file(path, &n);
    if (n < 0x400) port_fatal("%s is too small to be a PE", path);
    uint32_t pe = *(uint32_t*)(raw + 0x3C);
    if (memcmp(raw + pe, "PE\0\0", 4)) port_fatal("%s is not a PE", path);
    uint16_t nsec = *(uint16_t*)(raw + pe + 6);
    uint16_t optsz = *(uint16_t*)(raw + pe + 20);
    uint32_t base = *(uint32_t*)(raw + pe + 24 + 28);
    uint32_t imsz = *(uint32_t*)(raw + pe + 24 + 56);
    uint32_t ep = *(uint32_t*)(raw + pe + 24 + 16);
    g_image_base = base;
    g_image_end = base + imsz;
    port_note("PE %s: base %08x, image %u bytes, %u sections, entry %08x", path, base, imsz, nsec, base + ep);
    map_fixed(base, (imsz + 0xFFFu) & ~0xFFFu, "image");
    /* The PE headers are not part of any section: the loader has to place them too, or e_lfanew reads as zero. */
    uint32_t hdrsz = *(uint32_t*)(raw + pe + 24 + 60);
    if (hdrsz > n) hdrsz = n;
    memcpy((void*)(uintptr_t)base, raw, hdrsz);
    uint8_t* sh = raw + pe + 24 + optsz;
    for (int i = 0; i < nsec; i++, sh += 40) {
        uint32_t vsz = *(uint32_t*)(sh + 8), va = *(uint32_t*)(sh + 12), rsz = *(uint32_t*)(sh + 16);
        uint32_t off = *(uint32_t*)(sh + 20);
        if (!vsz || !off) continue;
        if (off + rsz > n) port_fatal("section %d past EOF", i);
        memcpy((void*)(uintptr_t)(base + va), raw + off, rsz);
    }
    free(raw);
}

/* ---- TEB / PEB / TLS / stack ---- */

static uint32_t tls_block[8];

static void setup_thread_env(uint32_t stack_top) {
    map_fixed(GUEST_TEB, 0x20000, "TEB");   /* covers the TEB, the TLS array and the PEB */
    uint8_t* teb = (uint8_t*)(uintptr_t)GUEST_TEB;
    memset(teb, 0, 0x20000);
    uint32_t* t = (uint32_t*)teb;
    t[0x00 / 4] = 0xFFFFFFFFu;          /* ExceptionList: end of chain */
    t[0x04 / 4] = stack_top;            /* StackBase */
    t[0x08 / 4] = stack_top - GUEST_STACK_SIZE;  /* StackLimit */
    t[0x18 / 4] = GUEST_TEB;            /* Self */
    t[0x20 / 4] = 0x1234;               /* ClientId.ProcessId */
    t[0x24 / 4] = 0x1234;               /* ClientId.ThreadId */
    t[0x2C / 4] = GUEST_TLS;            /* ThreadLocalStoragePointer */
    t[0x30 / 4] = GUEST_PEB;            /* ProcessEnvironmentBlock */
    t[0x34 / 4] = 0;                    /* LastErrorValue */
    /* TLS array: one 4-byte pointer per module index; each points at a zeroed block so __declspec(thread) works. */
    for (int i = 0; i < 8; i++) {
        tls_block[i] = guest_alloc(0x1000, 16);
        H32(GUEST_TLS + 4 * i) = tls_block[i];
    }

    uint8_t* peb = (uint8_t*)(uintptr_t)GUEST_PEB;
    memset(peb, 0, 0x1000);
    uint32_t* p = (uint32_t*)peb;
    p[0x02 / 4] = 0;                    /* BeingDebugged = 0 */
    p[0x0C / 4] = 0;                    /* Ldr (not walked) */
    p[0x18 / 4] = 0;                    /* ProcessHeap (filled later) */
    p[0x2C / 4] = g_image_base;         /* ImageBaseAddress */
    p[0x64 / 4] = 4;                    /* NumberOfProcessors */
    p[0x68 / 4] = 0;                    /* NtGlobalFlag */
    p[0xA4 / 4] = 0x0A280105;           /* OSVersionInfo: 6.1 SP1 (as a Windows 7 report) */
}

/* ---- entry ---- */

static void boot(void);


int main(int argc, char** argv) {
#ifdef __EMSCRIPTEN__
    /* Under Emscripten the runtime already provides the stack, and there is no loader layout to protect. */
    (void)argc; (void)argv;
    const char* lp = getenv("BFH_BOOT_LOG");
    if (lp) log_file = fopen(lp, "w");
    g_trace_api = getenv("BFH_TRACE_API") != 0;
    g_trace_alloc = getenv("BFH_TRACE_ALLOC") != 0;
    g_check_heap = getenv("BFH_CHECK_HEAP") != 0;
    boot();
    if (log_file) fclose(log_file);
    return 0;
#else
    /* Deterministic layout: the fixed guest maps must not race with the loader's choices. */
    if (!getenv("BFH_NORAND")) {
        personality(ADDR_NO_RANDOMIZE);
        setenv("BFH_NORAND", "1", 1);
        execv("/proc/self/exe", argv);
    }
    const char* logpath = getenv("BFH_BOOT_LOG");
    if (logpath) log_file = fopen(logpath, "w");
    g_trace_api = getenv("BFH_TRACE_API") != 0;
    g_trace_alloc = getenv("BFH_TRACE_ALLOC") != 0;
    g_check_heap = getenv("BFH_CHECK_HEAP") != 0;

    /* The recompiled code is one C frame per guest frame, so the host needs a deep stack. */
    size_t stack = 192u << 20;
    void* p = mmap((void*)0x20000000, stack, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p != (void*)0x20000000) port_fatal("cannot reserve the host stack: %s", strerror(errno));
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstack(&attr, p, stack);
    pthread_t th;
    if (pthread_create(&th, &attr, (void* (*)(void*))boot, 0)) port_fatal("cannot start the boot thread");
    void* rv;
    pthread_join(th, &rv);
    if (log_file) fclose(log_file);
    return 0;
#endif
}

static void boot(void) {
    guest_null_page_map();
    const char* exe = getenv("BFH_EXE") ? getenv("BFH_EXE") : "/root/bfh-work/poc/game/bfheroes.exe";

    snprintf(g_guest_path, sizeof g_guest_path, "%s", exe);
    /* The client refuses to start without +sessionId: it shows the "not started properly" box and exits 666. The
       launcher of the original game passes exactly these switches (poc/game/run.bat). BFH_GUEST_ARGS appends more
       switches (space separated) so a setting the engine looks up can be supplied without a rebuild. */
    {
        static const char* sw[] = { "+sessionId", "1", "+magma", "0", "+punkbuster", "0" };
        static char extra[512];
        static const char* all[64];
        int n = (int)(sizeof sw / sizeof sw[0]);
        for (int i = 0; i < n; i++) all[i] = sw[i];
        const char* more = getenv("BFH_GUEST_ARGS");
        if (more && *more) {
            snprintf(extra, sizeof extra, "%s", more);
            for (char* q = strtok(extra, " "); q && n < 60; q = strtok(0, " ")) all[n++] = q;
        }
        g_guest_argv[0] = g_guest_path;
        for (int i = 0; i < n; i++) g_guest_argv[i + 1] = all[i];
        g_guest_argc = n + 1;
        int p = snprintf(g_guest_cmdline, sizeof g_guest_cmdline, "\"%s\"", exe);
        for (int i = 0; i < n && p < (int)sizeof g_guest_cmdline - 8; i++)
            p += snprintf(g_guest_cmdline + p, sizeof g_guest_cmdline - (size_t)p, " %s", all[i]);
    }
    port_note("guest argv: argc=%d [%s] [%s] [%s] [%s] [%s] [%s]", g_guest_argc,
              g_guest_argv[0] ? g_guest_argv[0] : "(null)",
              g_guest_argv[1] ? g_guest_argv[1] : "(null)",
              g_guest_argv[2] ? g_guest_argv[2] : "(null)",
              g_guest_argv[3] ? g_guest_argv[3] : "(null)",
              g_guest_argv[4] ? g_guest_argv[4] : "(null)",
              g_guest_argv[5] ? g_guest_argv[5] : "(null)");
    port_game_root();

    hle_crt_register();
    hle_kernel32_register();
    hle_user32_register();
    hle_misc_register();

#ifndef __EMSCRIPTEN__
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_fault;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, 0);
    sigaction(SIGBUS, &sa, 0);
    sigaction(SIGFPE, &sa, 0);
    sigaction(SIGILL, &sa, 0);
#endif

    load_image(exe);
    fix_imports(g_image_base);

    map_fixed(GUEST_STACK_TOP - GUEST_STACK_SIZE, GUEST_STACK_SIZE, "guest stack");
    map_fixed(GUEST_HEAP_BASE, GUEST_HEAP_END - GUEST_HEAP_BASE, "guest heap");
    guest_heap_init();
    setup_thread_env(GUEST_STACK_TOP);
    hle_crt_boot();
    hle_module_add("bfheroes.exe", g_image_base, g_image_end - g_image_base);

#ifdef BFH_WITH_RDX9
    /* Load the recompiled renderer plugin (rebased RendDX9.dll) instead of the initDll HLE stub. Gated so the
     * verified boot is unchanged by default; BFH_PLUGIN_RECOMP=1 maps the real lifted module. */
    if (getenv("BFH_PLUGIN_RECOMP")) {
        extern void rdx9_register(void);
        const char* rp = getenv("BFH_RDX9_PATH");
        load_module(rp ? rp : "../work/rebased/RendDX9.dll", "RendDX9.dll", rdx9_register);
    }
#endif

    CPU c;
    memset(&c, 0, sizeof c);
    g_cpu = &c;
    c.fs_base = GUEST_TEB;
    c.fcw = 0x027F;
    c.fsw = 0;
    c.ftop = 0;
    c.esp = GUEST_STACK_TOP - 0x2000;
    { uint32_t v = SENTINEL_BASE; c.esp -= 4; H32(c.esp) = v; }
    /* Windows hands out freshly committed stack pages already zeroed, and the client relies on that: a std::string
       that has not been constructed yet reads _Myres == 0 and takes the small-string path. Filling the stack with a
       debug pattern instead makes those reads look like a heap string whose buffer pointer is the fill value, which is
       exactly the 0xcccccccc fault. Zero the whole area the run can reach. */
    memset((void*)(uintptr_t)(GUEST_STACK_TOP - 0x100000), 0, 0x100000);

    run_module_dllmains();   /* recompiled plugin DLLs: CRT init + DllMain(DLL_PROCESS_ATTACH) */

    uint32_t ep = g_image_base + H32(g_image_base + H32(g_image_base + 0x3C) + 24 + 16);
    port_note("entry point %08x; starting", ep);
    RtFn f = rt_lookup(ep, 0);
    if (!f) port_fatal("entry point %08x has no recompiled code", ep);
    /* Build the command line the client expects. The check is a strstr for "+sessionId"; everything else the
       launcher passes is optional for reaching the engine. */
    {
        /* Publish the command line the launcher would pass. The client does not call GetCommandLine: it reads the
           PEB process parameters, so both have to be filled. Without "+sessionId" it shows the "not started properly"
           box and returns 666. */
        const char* kCmd = g_guest_cmdline;
        size_t n_ = strlen(kCmd);
        g_cmdline_a = guest_alloc((uint32_t)n_ + 1u, 4);
        if (g_cmdline_a) memcpy((void*)(uintptr_t)g_cmdline_a, kCmd, n_ + 1);
        g_cmdline_w = guest_alloc((uint32_t)(n_ + 1u) * 2u, 4);
        if (g_cmdline_w)
            for (size_t i_ = 0; i_ <= n_; i_++)
                *(uint16_t*)(uintptr_t)(g_cmdline_w + (uint32_t)i_ * 2u) = (uint16_t)(unsigned char)kCmd[i_];
        if (g_cmdline_w) {
            uint32_t pp_ = guest_alloc(0x60, 4);
            if (pp_) {
                memset((void*)(uintptr_t)pp_, 0, 0x60);
                H32(pp_ + 0x40) = (uint32_t)(n_ * 2u);          /* CommandLine.Length        */
                H32(pp_ + 0x44) = (uint32_t)((n_ + 1u) * 2u);   /* CommandLine.MaximumLength */
                H32(pp_ + 0x48) = g_cmdline_w;                  /* CommandLine.Buffer        */
                H32(GUEST_PEB + 0x10) = pp_;                    /* PEB->ProcessParameters    */
            }
        }
        port_note("command line published: '%s'", kCmd);
    }
    if (getenv("BFH_NET_SELFTEST")) { extern uint32_t net_selftest(void); net_selftest(); }
    /* Does .bss really start zeroed, and does something write into it later? Two samples answer both. */
    if (getenv("BFH_BSS_PROBE")) {
        static uint32_t probe_;
        port_log("BSS-PROBE at boot: probe=%08x addr=%p", probe_, (void*)&probe_);
    }
    /* EXPERIMENT: the console tests [console+8] for null and skips the whole line when it is absent. That field is a
       pointer to a std::string used as a keyword filter ("include"/"run"/"rem"). Nothing in the console's own
       constructor builds it, so give it an empty small string and see whether commands finally dispatch. */
    { uint32_t s_ = guest_alloc(28, 4);
      if (s_) { memset((void*)(uintptr_t)s_, 0, 28);
          H32(s_ + 0x14) = 0;        /* _Mysize */
          H32(s_ + 0x18) = 15;       /* _Myres  */
          H8(s_ + 4) = 0;            /* SSO buffer, empty */
          H32(0x011dbd18u) = s_;     /* [static console + 8] */
          port_note("console filter string at %08x", s_); } }
    f(&c, ep, SENTINEL_BASE);
    port_note("guest returned from entry (eax=%08x)", c.eax);
    /* The last functions the client entered: the tail of the boot, which is what a silent exit has to be read from. */
    dump_ring(&c, "BOOT");
    port_note("BOOT-LOG-COMPLETE (returned without creating a window)");
}
