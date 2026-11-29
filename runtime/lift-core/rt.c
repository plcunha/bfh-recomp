#include "rt.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Out-of-window guest access: divert to a private scratch cell (16-aligned so M64/H64-style derefs
 * stay aligned) and log. Cap is flood control only — never a diagnostic gate: the first 100k hits
 * keep the full addr/size, which is the signal the strict accessors exist to produce.
 *
 * Whitelist: data imports (MSVCR90!_acmdln, std::string::npos, cout objects, ...) are BY DESIGN
 * host variables whose address is published into a guest IAT slot; the guest CRT dereferences them
 * during init. The host registers each published range with rt_oob_allow() at boot, and rt_oob()
 * lets those addresses through instead of diverting them. Checked only on the slow OOB path, so
 * the hot in-window access stays a single compare. */
uint8_t rt_oob_scratch[64] __attribute__((aligned(16))) = {0};
static unsigned rt_oob_n;
static struct { uint32_t base, size; } rt_oob_ok[64];
static int rt_oob_ok_n;
void rt_oob_allow(uint32_t addr, uint32_t size) {
    if (!addr || !size) return;
    if (rt_oob_ok_n < (int)(sizeof rt_oob_ok / sizeof rt_oob_ok[0])) {
        rt_oob_ok[rt_oob_ok_n].base = addr;
        rt_oob_ok[rt_oob_ok_n].size = size;
        rt_oob_ok_n++;
    } else if (rt_oob_n == 0) {
        fprintf(stderr, "OOB-ALLOW table full (64); widen rt_oob_ok\n");
        fflush(stderr);
    }
}
uintptr_t rt_oob(uint32_t addr, unsigned size) {
    for (int i = 0; i < rt_oob_ok_n; i++)
        if (addr >= rt_oob_ok[i].base && addr - rt_oob_ok[i].base < rt_oob_ok[i].size) return addr;
    if (rt_oob_n < 100000u) {
        fprintf(stderr, "OOB-ACCESS addr=%08x size=%u\n", addr, size);
        fflush(stderr);
    }
    rt_oob_n++;
    return (uintptr_t)rt_oob_scratch;
}

void rt_fatal(const char* fmt, ...);
void rt_call_host_raw(CPU* c, uint32_t target);
void rt_log(const char* fmt, ...);
const char* rt_host_name(uint32_t addr);
void rt_describe_arg(uint32_t v, char* out, unsigned size);
int rt_api_trace;

void rt_call_host(CPU* c, uint32_t target) {
    if (rt_api_trace) {
        uint32_t* sp = (uint32_t*)(uintptr_t)c->esp;
        const char* name = rt_host_name(target);
        char d[4][96];
        for (int k = 0; k < 4; k++) rt_describe_arg(sp[k + 1], d[k], sizeof d[k]);
        rt_log("api %08x %s(%s, %s, %s, %s) from %08x", target, name ? name : "?", d[0], d[1], d[2], d[3], sp[0]);
        rt_call_host_raw(c, target);
        rt_log("    -> %08x", c->eax);
        return;
    }
    rt_call_host_raw(c, target);
}

/* Is this address executable guest code (the main image or a lifted plugin module)? */
typedef struct RtMod RtMod;
static RtMod* find_mod(uint32_t a);
static int is_guest(uint32_t a) {
    if (a >= rt_code_lo && a < rt_code_hi) return 1;
    return find_mod(a) != 0;
}

/* Indirect calls and jumps (virtual methods, callbacks, jump tables) resolve through a flat table over the code
   range instead of a binary search over every label. Where an address is a label in several functions, the first
   one in rt_labels wins, as the search did. */
static int is_guest(uint32_t a);

static RtFn* label_fn;
static uint8_t* label_is_entry;

/* Lifted plugin modules (the client's DLLs), each rebased to a range of its own. See rt_module_register. */
#define RT_MAX_MODULES 8
typedef struct RtMod {
    uint32_t lo, hi;
    const RtLabel* labels;
    uint32_t count;
    RtFn* fn;
    uint8_t* entry;
} RtMod;
static RtMod rt_mods[RT_MAX_MODULES];
static int rt_mod_n;

void rt_module_register(uint32_t lo, uint32_t hi, const RtLabel* labels, uint32_t count) {
    if (rt_mod_n >= RT_MAX_MODULES || !labels || hi <= lo) return;
    rt_mods[rt_mod_n].lo = lo;
    rt_mods[rt_mod_n].hi = hi;
    rt_mods[rt_mod_n].labels = labels;
    rt_mods[rt_mod_n].count = count;
    rt_mods[rt_mod_n].fn = 0;
    rt_mods[rt_mod_n].entry = 0;
    rt_mod_n++;
}

/* Which plugin module owns this address, or NULL. */
static RtMod* find_mod(uint32_t a) {
    for (int m = 0; m < rt_mod_n; m++)
        if (a >= rt_mods[m].lo && a < rt_mods[m].hi) return &rt_mods[m];
    return 0;
}

static void build_label_table(void) {
    uint32_t span = rt_code_hi - rt_code_lo;
    label_fn = (RtFn*)calloc(span, sizeof *label_fn);
    label_is_entry = (uint8_t*)calloc(span, 1);
    for (uint32_t k = 0; k < rt_label_count; k++) {
        uint32_t off = rt_labels[k].addr - rt_code_lo;
        if (off >= span || label_fn[off]) continue;
        label_fn[off] = rt_labels[k].fn;
        label_is_entry[off] = (uint8_t)rt_labels[k].is_entry;
    }
    /* Blocks the lifted ranges do not cover, when the host build supplies them. The main table wins on a clash. */
    if (rt_extra_labels) {
        uint32_t n = 0;
        const RtLabel* extra = rt_extra_labels(&n);
        for (uint32_t k = 0; extra && k < n; k++) {
            uint32_t off = extra[k].addr - rt_code_lo;
            if (off >= span || label_fn[off]) continue;
            label_fn[off] = extra[k].fn;
            label_is_entry[off] = (uint8_t)extra[k].is_entry;
        }
    }
    /* Plugin modules: same dense-map trick over each module's own rebased range. A module table may cover a span
       with holes (padding, data), which is why the map is byte-indexed rather than keyed on a sorted list. */
    for (int m = 0; m < rt_mod_n; m++) {
        RtMod* mo = &rt_mods[m];
        uint32_t mspan = mo->hi - mo->lo;
        if (!mspan) continue;
        mo->fn = (RtFn*)calloc(mspan, sizeof *mo->fn);
        mo->entry = (uint8_t*)calloc(mspan, 1);
        for (uint32_t k = 0; k < mo->count; k++) {
            uint32_t off = mo->labels[k].addr - mo->lo;
            if (off >= mspan || mo->fn[off]) continue;
            mo->fn[off] = mo->labels[k].fn;
            mo->entry[off] = (uint8_t)mo->labels[k].is_entry;
        }
    }
}

RtFn rt_lookup(uint32_t addr, uint32_t* is_entry) {
    if (!label_fn) build_label_table();
    if (addr >= rt_code_lo && addr < rt_code_hi) {
        uint32_t off = addr - rt_code_lo;
        if (label_fn[off] && is_entry) *is_entry = label_is_entry[off];
        return label_fn[off];
    }
    /* A plugin module owns the address: its own dense map decides, and an address inside the module's range with no
       label is a real miss (mid-function entry the lift owes), never a fall-through to another module. */
    {
        RtMod* mo = find_mod(addr);
        if (mo && mo->fn) {
            uint32_t off = addr - mo->lo;
            if (mo->fn[off] && is_entry) *is_entry = mo->entry[off];
            return mo->fn[off];
        }
    }
    return 0;
}

/* Discovery mode: a branch can land on an address the static pass left without a label (a routine interrupted by a
   `jmp` into the next, a table entry inside a covered range). Instead of dying on the first one, the address is
   reported and the call skipped, so a single run lists every block the lift still owes. */
static int soft_missing(void) {
    static int v = -1;
    if (v < 0) v = getenv("BFH_SOFT_MISSING") != 0;
    return v;
}

void rt_call(CPU* c, uint32_t t, uint32_t ret) {
    /* BFH_FORCE_SESSION (diagnostic): the online-session readiness check FUN_00812187 returns false because
       no backend is connected, so the engine never enters its main loop (FUN_004012ca). Forcing it to return
       true lets us prove the engine runs past the backend-session gate (offline). Simulate `mov eax,1; ret`. */
    if (t == 0x00812187u && getenv("BFH_FORCE_SESSION")) {
        rt_log("FORCE-SESSION-BYPASS fired ret=%08x esp=%08x", ret, c->esp);
        c->esp += 8;                 /* pop ret + the 0x3f stack arg (thiscall: callee cleans) */
        c->eax = 1;                  /* eax = 1 (session ready) */
        return;
    }
    /* A call whose target lands in the guest heap is never legitimate: it means a data pointer was used as a
       function pointer (bad struct offset, missing vtable, or a handler table filled with objects). Naming the
       return address points straight at the instruction responsible. */
    if (t >= 0x04100000u && t < 0x0e000000u)
        rt_log("CALL-TO-HEAP target=%08x from=%08x", t, ret);
    if (is_guest(t)) {
        RtFn f = rt_lookup(t, 0);
        if (!f) {
            if (soft_missing()) { rt_log("MISSINGCODE %08x", t); return; }
            rt_fatal("no recompiled code for guest address %08x (return %08x)", t, ret);
        }
        /* ebx/esi/edi are callee-saved in every MSVC x86 function, so a guest callee that changes them without
           restoring broke a frame somewhere; naming the call site is far cheaper than bisecting the run. */
        uint32_t sv_b = c->r[3].d, sv_s = c->r[6].d, sv_d = c->r[7].d;
        f(c, t, ret);
        if (c->pend && c->pend_target == 0x0068693bu) rt_log("PENDSET-6869 call_target=%08x ret=%08x", t, ret);
        /* 0x8ad000-0x8ae500 are the CRT/compiler helpers (__chkstk, EH thunks) and 0x48c249 is one of their
           wrappers: they legitimately do not preserve anything, so counting them would bury a real violation. */
        int crt_helper = (t >= 0x8ad000u && t < 0x8ae500u) || t == 0x48c249u;
        if (!crt_helper && !c->pend && (c->r[3].d != sv_b || c->r[6].d != sv_s || c->r[7].d != sv_d)) {
            /* getenv, not a static cap: a 400-line counter was spent by noisy callees before 0x47752a's one-slot
               shift happened, so the real violation was never reported (RETOMAR §7). Off by default. */
            if (getenv("BFH_DBG_CLOBBER"))
                rt_log("CLOBBER callee=%08x ebx %08x->%08x esi %08x->%08x edi %08x->%08x", t,
                       sv_b, c->r[3].d, sv_s, c->r[6].d, sv_d, c->r[7].d);
        }
    } else {
        rt_call_host(c, t);
    }
}

void rt_jump(CPU* c, uint32_t t, uint32_t ret) { rt_call(c, t, ret); }

int rt_fn_has_label(RtFn fn, uint32_t addr) {
    uint32_t lo = 0, hi = rt_label_count;
    while (lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (rt_labels[mid].addr < addr) lo = mid + 1;
        else hi = mid;
    }
    for (; lo < rt_label_count && rt_labels[lo].addr == addr; lo++)
        if (rt_labels[lo].fn == fn) return 1;
    return 0;
}

/* kind 1: indirect jmp; kind 2: ret to an address that is not this activation's return address. */
void rt_jump_ind(CPU* c, uint32_t t, uint32_t ret, int kind) {
    uint32_t entry = 0;
    RtFn f;
    if (kind == 2 && !is_guest(t))
        rt_log("RET-GARBAGE entry_of_frame expected=%08x popped=%08x esp=%08x", ret, t, c->esp);
    if (t >= 0x04100000u && t < 0x0e000000u) {
        rt_log("INDIRECT-TO-HEAP target=%08x from=%08x kind=%d stack=%08x %08x", t, ret, kind, ((uint32_t*)(uintptr_t)c->esp)[0], ((uint32_t*)(uintptr_t)c->esp)[1]);
        for (uint32_t i = c->trace_pos; i > (c->trace_pos > 8u ? c->trace_pos - 8u : 0u); i--) {
            uint32_t p = (i - 1u) & 65535u;
            rt_log("    ring #%u entry=%08x ret=%08x esp=%08x", i - 1u, c->trace[p * 4], c->trace[p * 4 + 1], c->trace[p * 4 + 2]);
        }
    }
    if (!is_guest(t)) {
        if (kind == 1) { rt_call_host(c, t); return; }
        c->pend = 1; c->pend_target = t; return;
    }
    f = rt_lookup(t, &entry);
    if (!f) rt_fatal("no recompiled code for indirect jump target %08x", t);
    if (entry) { f(c, t, ret); return; }
    c->pend = 1;
    c->pend_target = t;
}

void rt_act_push(CPU* c, RtAct* a) { a->prev = c->acts; c->acts = a; }

void rt_act_pop(CPU* c, RtAct* a) {
    RtAct** p = &c->acts;
    while (*p && *p != a) p = &(*p)->prev;
    if (*p) *p = a->prev;
}

void rt_unimpl(CPU* c, uint32_t addr, const char* what) { rt_fatal("unimplemented instruction at %08x: %s", addr, what); }
void rt_divzero(CPU* c, uint32_t addr) {
    volatile int zero = 0;
    (void)addr;
    c->r[0].d = 1 / zero;
}
/* int3 in this client is a live assert macro: `test al,al; jne ok; int3; jmp fail_path`. The instruction after the
 * int3 is a real branch, so with BFH_SOFT_INT3 the assert is recorded and execution continues down the failure path -
 * which is how a missing host behavior behind the assert becomes visible as the next blocker instead of a dead end. */
void rt_int3(CPU* c, uint32_t addr) {
    static int soft = -1;
    if (soft < 0) soft = getenv("BFH_SOFT_INT3") != 0;
    /* Diagnostic for the first live assert the port hits (0x408170 = ASSERT(lexicon_ready())): the two globals
       the predicate reads, sampled at the exact instruction, so the port never has to infer them from a stack walk. */
    if (addr == 0x00408170u) {
        uint32_t cfg = *(volatile uint32_t*)(uintptr_t)0x11df15c;
        uint32_t vt = cfg ? *(volatile uint32_t*)(uintptr_t)cfg : 0;
        uint32_t s40 = vt ? *(volatile uint32_t*)(uintptr_t)(vt + 0x40) : 0;
        uint32_t s54 = vt ? *(volatile uint32_t*)(uintptr_t)(vt + 0x54) : 0;
        rt_log("ASSERT-CTX 0x408170: lexicon[0x11d99f8]=%08x GSDedicated[0x1174d99]=%02x",
               *(volatile uint32_t*)(uintptr_t)0x11d99f8,
               *(volatile uint8_t*)(uintptr_t)0x1174d99);
        rt_log("ASSERT-CTX cfg[0x11df15c]=%08x vtbl=%08x slot40=%08x slot54=%08x",
               cfg, vt, s40, s54);
    }
    if (soft) { rt_log("ASSERT-BYPASS at %08x", addr); return; }
    rt_fatal("int3 at %08x", addr);
}
void rt_trap(CPU* c, uint32_t addr, const char* what) { rt_fatal("%s at %08x", what, addr); }

/* Segment selectors. The lifted code only ever stores them into an exception frame or pushes them in a prologue;
   nothing in the client compares them, and a flat 32-bit process has no visible segments, so the canonical flat
   selectors of a Windows user process are recorded and never used for address arithmetic. */
void rt_seg_load(CPU* c, uint32_t sel, const char* reg) { (void)c; (void)sel; (void)reg; }

/* rdtsc: a monotonic tick counter. The client uses it for timing only (one site in the whole image). */
void rt_rdtsc(CPU* c) {
    static uint64_t ticks;
    ticks += 4096;
    c->eax = (uint32_t)ticks;
    c->edx = (uint32_t)(ticks >> 32);
}


void rt_cpuid(CPU* c) {
    int r[4] = {0, 0, 0, 0};
#ifdef RT_PORTABLE
    if (c->eax == 0) { r[0] = 1; r[1] = 0x756e6547; r[3] = 0x49656e69; r[2] = 0x6c65746e; }
    else if (c->eax == 1) { r[0] = 0x00000f29; r[3] = 0x0383fbff; }
#else
    __cpuidex(r, (int)c->eax, (int)c->ecx);
#endif
    c->eax = (uint32_t)r[0]; c->ebx = (uint32_t)r[1]; c->ecx = (uint32_t)r[2]; c->edx = (uint32_t)r[3];
}

uint32_t rt_get_eflags(CPU* c) {
    return 0x202u | (c->cf & 1) | ((c->pf & 1) << 2) | ((c->zf & 1) << 6) | ((c->sf & 1) << 7) | ((c->df & 1) << 10) | ((c->of & 1) << 11);
}

void rt_set_eflags(CPU* c, uint32_t v) {
    c->cf = v & 1; c->pf = (v >> 2) & 1; c->zf = (v >> 6) & 1; c->sf = (v >> 7) & 1; c->df = (v >> 10) & 1; c->of = (v >> 11) & 1;
}

/* SHLD/SHRD: SF/ZF/PF come from the result, CF from the last bit shifted out. OF is defined
   only for count == 1: XOR of the MSB of the original destination and the MSB of the result
   (for SHRD that is the same pair x86 documents as bit31 ^ bit30 of the result, since
   bit31(r) = s[0] and bit30(r) = d[31]). For any other count OF is undefined and left as-is.
   n is never 0 here: the lifter guards `if (n)` (count 0 leaves dest and flags untouched). */
uint32_t rt_shld(CPU* c, uint32_t d, uint32_t s, uint32_t n) {
    uint32_t r = (d << n) | (s >> (32 - n));
    c->cf = (d >> (32 - n)) & 1; c->zf = r == 0; c->sf = r >> 31; c->pf = PARITY((uint8_t)r);
    if (n == 1) c->of = ((d >> 31) ^ (r >> 31)) & 1;
    return r;
}

uint32_t rt_shrd(CPU* c, uint32_t d, uint32_t s, uint32_t n) {
    uint32_t r = (d >> n) | (s << (32 - n));
    c->cf = (d >> (n - 1)) & 1; c->zf = r == 0; c->sf = r >> 31; c->pf = PARITY((uint8_t)r);
    if (n == 1) c->of = ((d >> 31) ^ (r >> 31)) & 1;
    return r;
}

/* ---- x87 ---- */

double rt_f80_load(uint32_t addr) {
    uint64_t mant = M64(addr);
    uint16_t se = M16(addr + 8);
    int sign = se >> 15, exp = se & 0x7fff;
    double v;
    if (exp == 0 && mant == 0) return sign ? -0.0 : 0.0;
    if (exp == 0x7fff) return (mant << 1) ? NAN : (sign ? -INFINITY : INFINITY);
    if (exp != 0 && !(mant >> 63)) return NAN;
    v = ldexp((double)mant, exp - 16383 - 63);
    return sign ? -v : v;
}

void rt_f80_store(uint32_t addr, double v) {
    uint64_t mant = 0;
    uint16_t se = 0;
    if (v != v) { mant = 0xC000000000000000ull; se = 0x7fff; }
    else if (isinf(v)) { mant = 0x8000000000000000ull; se = (uint16_t)(0x7fff | (v < 0 ? 0x8000 : 0)); }
    else if (v != 0) {
        int e;
        double m = frexp(fabs(v), &e);
        mant = (uint64_t)ldexp(m, 64);
        se = (uint16_t)((e - 1 + 16383) | (v < 0 ? 0x8000 : 0));
    } else if (signbit(v)) se = 0x8000;
    M64(addr) = mant;
    M16(addr + 8) = se;
}

double rt_frndint(CPU* c, double v) { return rt_fround(c, v); }

int64_t rt_fist64(CPU* c, double v) {
    double r = rt_fround(c, v);
    return (r >= -9223372036854775808.0 && r < 9223372036854775808.0) ? (int64_t)r : (int64_t)0x8000000000000000ull;
}

void rt_fbstp(CPU* c, uint32_t addr, double v) {
    int64_t n = rt_fist64(c, v);
    int neg = n < 0, k;
    uint64_t u = (uint64_t)(neg ? -n : n);
    for (k = 0; k < 9; k++) {
        uint8_t lo = (uint8_t)(u % 10); u /= 10;
        uint8_t hi = (uint8_t)(u % 10); u /= 10;
        M8(addr + k) = (uint8_t)(lo | (hi << 4));
    }
    M8(addr + 9) = neg ? 0x80 : 0;
}


void rt_fninit(CPU* c) { c->fcw = 0x37f; c->fsw = 0; c->ftop = 0; }

void rt_fxch(CPU* c, uint32_t k) {
    uint32_t a = c->ftop & 7, b = (c->ftop + k) & 7;
    double d = c->st[a]; int64_t q = c->st_i64[a]; uint8_t e = c->st_exact[a];
    c->st[a] = c->st[b]; c->st_i64[a] = c->st_i64[b]; c->st_exact[a] = c->st_exact[b];
    c->st[b] = d; c->st_i64[b] = q; c->st_exact[b] = e;
}

void rt_fcopy(CPU* c, uint32_t dst, uint32_t src) {
    uint32_t a = (c->ftop + dst) & 7, b = (c->ftop + src) & 7;
    c->st[a] = c->st[b]; c->st_i64[a] = c->st_i64[b]; c->st_exact[a] = c->st_exact[b];
}

void rt_fld_st(CPU* c, uint32_t k) {
    uint32_t b = (c->ftop + k) & 7, a = (c->ftop - 1) & 7;
    c->st[a] = c->st[b]; c->st_i64[a] = c->st_i64[b]; c->st_exact[a] = c->st_exact[b];
    c->ftop = a;
}

/* ---- string instructions ---- */

#define STEP(sz) (c->df ? -(int32_t)(sz) : (int32_t)(sz))

static void cmp_flags(CPU* c, uint32_t a, uint32_t b, uint32_t bits) {
    uint32_t mask = bits == 32 ? 0xFFFFFFFFu : ((1u << bits) - 1), msb = 1u << (bits - 1);
    uint32_t r = (a - b) & mask;
    c->cf = (a & mask) < (b & mask); c->zf = r == 0; c->sf = (r & msb) != 0;
    c->of = (((a ^ b) & (a ^ r)) & msb) != 0; c->pf = PARITY((uint8_t)r);
}


void rt_str_rep_movsb(CPU* c) {
    if (!c->df && c->ecx) { memmove((void*)(uintptr_t)c->edi, (void*)(uintptr_t)c->esi, c->ecx); c->esi += c->ecx; c->edi += c->ecx; c->ecx = 0; return; }
    while (c->ecx) { rt_str_movsb(c); c->ecx--; }
}
void rt_str_rep_movsw(CPU* c) { while (c->ecx) { rt_str_movsw(c); c->ecx--; } }
void rt_str_rep_movsd(CPU* c) {
    if (!c->df && c->ecx) { memmove((void*)(uintptr_t)c->edi, (void*)(uintptr_t)c->esi, c->ecx * 4); c->esi += c->ecx * 4; c->edi += c->ecx * 4; c->ecx = 0; return; }
    while (c->ecx) { rt_str_movsd(c); c->ecx--; }
}

void rt_str_rep_stosb(CPU* c) {
    if (!c->df && c->ecx) { memset((void*)(uintptr_t)c->edi, R8L(0), c->ecx); c->edi += c->ecx; c->ecx = 0; return; }
    while (c->ecx) { rt_str_stosb(c); c->ecx--; }
}
void rt_str_rep_stosw(CPU* c) {
    if (!c->df && c->ecx) {
        uint8_t* d = (uint8_t*)(uintptr_t)c->edi; uint16_t v = R16(0);
        for (uint32_t i = 0; i < c->ecx; i++) memcpy(d + 2 * i, &v, 2);
        c->edi += c->ecx * 2; c->ecx = 0; return;
    }
    while (c->ecx) { rt_str_stosw(c); c->ecx--; }
}
void rt_str_rep_stosd(CPU* c) {
    if (!c->df && c->ecx) {
        uint8_t* d = (uint8_t*)(uintptr_t)c->edi; uint32_t v = c->eax;
        if ((v & 0xFFu) * 0x01010101u == v) memset(d, (int)(v & 0xFFu), (size_t)c->ecx * 4);
        else for (uint32_t i = 0; i < c->ecx; i++) memcpy(d + 4 * i, &v, 4);
        c->edi += c->ecx * 4; c->ecx = 0; return;
    }
    while (c->ecx) { rt_str_stosd(c); c->ecx--; }
}


void rt_str_scasb(CPU* c) { cmp_flags(c, R8L(0), M8(c->edi), 8); c->edi += STEP(1); }
void rt_str_cmpsb(CPU* c) { cmp_flags(c, M8(c->esi), M8(c->edi), 8); c->esi += STEP(1); c->edi += STEP(1); }

void rt_str_repne_scasb(CPU* c) {
    while (c->ecx) { c->ecx--; rt_str_scasb(c); if (c->zf) break; }
}
void rt_str_repne_scasw(CPU* c) {
    while (c->ecx) { c->ecx--; cmp_flags(c, R16(0), M16(c->edi), 16); c->edi += STEP(2); if (c->zf) break; }
}
void rt_str_repe_scasb(CPU* c) {
    while (c->ecx) { c->ecx--; rt_str_scasb(c); if (!c->zf) break; }
}
void rt_str_repe_cmpsb(CPU* c) {
    while (c->ecx) { c->ecx--; rt_str_cmpsb(c); if (!c->zf) break; }
}
void rt_str_repe_cmpsw(CPU* c) {
    while (c->ecx) { c->ecx--; cmp_flags(c, M16(c->esi), M16(c->edi), 16); c->esi += STEP(2); c->edi += STEP(2); if (!c->zf) break; }
}
void rt_str_repe_cmpsd(CPU* c) {
    while (c->ecx) { c->ecx--; cmp_flags(c, M32(c->esi), M32(c->edi), 32); c->esi += STEP(4); c->edi += STEP(4); if (!c->zf) break; }
}
