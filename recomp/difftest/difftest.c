/* difftest: runs one recompiled function and the original x86 bytes in an emulator from the same initial state, and
 * compares everything a caller can observe - general registers, flags, the x87 stack, and the whole guest memory.
 *
 * Nothing Windows runs here: the emulator is Unicorn (instruction-level x86 machine model, no PE loader, no OS) and
 * the other side is the C the lifter produced. Every sample runs in its own fork, so a bad translation shows up as a
 * difference or a fault in one child and the run continues.
 *
 * usage: difftest <bfheroes.exe> <sample.tsv> [--verbose]
 */
#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#include <unicorn/unicorn.h>

#include "rt.h"

/* Guest address window. The image base comes from the PE header, so the same harness tests the exe (0x00400000) and
   the DLLs (0x10000000 and up) without rebuilding. */
static uint32_t map_lo, map_hi, map_sz;
#define SENTINEL 0x0BADF00Du
#define MAX_INSNS 40000

static int dbg;
#define DBG(...) do { if (dbg) { fprintf(stderr, "[%d] ", getpid()); fprintf(stderr, __VA_ARGS__); fprintf(stderr, "\n"); fflush(stderr); } } while (0)

static uint8_t* mem;
static uint32_t img_end, img_base;      /* first byte after the image inside the map */
static uint32_t scratch_lo;   /* pattern-seeded arena above the image */
static uint32_t stack_top;

/* ---- the sample table, built from the generated C by gen_table.py ---- */
typedef struct { uint32_t entry; RtFn fn; } TestEntry;
extern const TestEntry test_entries[];
extern const uint32_t test_entry_count;

static RtFn rt_lookup_test(uint32_t entry) {
    for (uint32_t i = 0; i < test_entry_count; i++)
        if (test_entries[i].entry == entry) return test_entries[i].fn;
    fprintf(stderr, "entry 0x%08x is not in the table\n", entry);
    _exit(98);
}

/* ---- runtime symbols the generated code references but this harness never reaches ---- */
void rt_fatal(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    _exit(97);
}
/* rt.c supplies rt_lookup/rt_call/rt_jump/rt_act_*; the import bridge is ours and never reached by a sample. */
void rt_log(const char* fmt, ...) { va_list ap; va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap); }
const char* rt_host_name(uint32_t a) { (void)a; return "?"; }
void rt_describe_arg(uint32_t v, char* out, unsigned size) { (void)v; if (size) out[0] = 0; }
uint32_t rt_call_host_raw(uint32_t a, const uint32_t* args, int n) { (void)a; (void)args; (void)n; _exit(95); }

/* ---- PE image ---- */
static uint32_t load_image(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) { perror(path); exit(2); }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* raw = malloc(n);
    if (fread(raw, 1, n, f) != (size_t)n) { fprintf(stderr, "short read\n"); exit(2); }
    fclose(f);
    uint32_t pe = *(uint32_t*)(raw + 0x3C);
    uint16_t nsec = *(uint16_t*)(raw + pe + 6);
    uint16_t optsz = *(uint16_t*)(raw + pe + 20);
    uint8_t* sh = raw + pe + 24 + optsz;
    uint32_t end = 0;
    for (int i = 0; i < nsec; i++, sh += 40) {
        uint32_t va = *(uint32_t*)(sh + 12), vsz = *(uint32_t*)(sh + 8), rsz = *(uint32_t*)(sh + 16);
        uint32_t off = *(uint32_t*)(sh + 20);
        if (!vsz) continue;
        if (off + rsz > (uint32_t)n) { fprintf(stderr, "section past EOF\n"); exit(2); }
        memcpy(mem + (img_base + va - map_lo), raw + off, rsz);       /* virtual size >= raw size; the rest stays zero */
        if (va + vsz > end) end = va + vsz;
    }
    free(raw);
    return end;
}

/* ---- deterministic state ---- */
static uint64_t rng(uint64_t* s) {
    uint64_t x = *s;
    x ^= x << 13; x ^= x >> 7; x ^= x << 17;
    *s = x;
    return x;
}

/* A random pointer into the arena: without plausible pointers most functions would dereference a small integer and
   fault long before the translated code is exercised. Both sides get the same value. */
static uint32_t aptr(uint64_t* s) {
    uint32_t lo = scratch_lo + 0x1000, hi = stack_top - 0x8000;
    return (lo + (uint32_t)(rng(s) % (hi - lo))) & ~3u;
}

static void seed(uint64_t s) {
    size_t off = scratch_lo - map_lo;
    memset(mem + off, 0, map_sz - off);
    size_t n = (map_sz - off) / 4;
    uint32_t* p = (uint32_t*)(mem + off);
    /* Half the arena is a pointer graph (so two-level dereferences stay mapped), a quarter float bit patterns, a
       quarter raw noise. Identical bytes on both sides; only variety matters. */
    for (size_t i = 0; i < n; i++) {
        switch (rng(&s) & 3) {
        case 0: case 1: p[i] = aptr(&s); break;
        case 2: p[i] = 0x3F000000u + (uint32_t)(rng(&s) & 0xFFFFF); break;
        default: p[i] = (uint32_t)rng(&s);
        }
    }
    /* A stack full of sentinels: any pop past the frame stops the emulator instead of running into data. */
    for (uint32_t a = stack_top - 0x4000; a < stack_top; a += 4) *(uint32_t*)(mem + (a - map_lo)) = SENTINEL;
}

/* 80-bit x87 value to double, for comparing the emulator's ST registers with the lifted ones. */
static double x87_to_double(const uint8_t* b) {
    uint64_t mant; uint16_t se;
    memcpy(&mant, b, 8); memcpy(&se, b + 8, 2);
    int exp = se & 0x7FFF;
    if (exp == 0 && mant == 0) return se >> 15 ? -0.0 : 0.0;
    if (exp == 0x7FFF) return mant ? 0.0 / 0.0 : (se >> 15 ? -1.0 / 0.0 : 1.0 / 0.0);
    double v = ldexp((double)mant, exp - 16383 - 63);
    return se >> 15 ? -v : v;
}

static int same_double(double a, double b) {
    if (a != a || b != b) return (a != a) && (b != b);
    if (a == b) return 1;
    double d = a > b ? a - b : b - a, m = fabs(a) > fabs(b) ? fabs(a) : fabs(b);
    return m > 0 && d <= m * 1e-15;
}

typedef struct { uint32_t entry; uint32_t lo, hi; } Sample;

static int run_one(Sample s, int attempt, int verbose, char* why, size_t whysz) {
    DBG("run_one 0x%08x", s.entry);
    uc_engine* uc;
    uc_err err;
    if (uc_open(UC_ARCH_X86, UC_MODE_32, &uc) != UC_ERR_OK) { snprintf(why, whysz, "uc_open"); return 3; }
    if (uc_mem_map(uc, map_lo, map_sz, UC_PROT_ALL) != UC_ERR_OK) { snprintf(why, whysz, "uc_mem_map"); return 3; }

    seed((uint64_t)s.entry * 2654435761u + 0x9E3779B97F4A7C15ull + 0x51ED270Bu * (uint64_t)attempt);
    if (uc_mem_write(uc, map_lo, mem, map_sz) != UC_ERR_OK) { snprintf(why, whysz, "uc_mem_write"); return 3; }

    /* Same starting registers on both sides: zero except a small spread so indexing is not always the same. */
    uint32_t regs[8] = {0, 0, 0, 0, stack_top - 4, 0, 0, 0};
    uint64_t rs = (uint64_t)s.entry * 0x2545F4914F6CDD1ull + 7 + 0x9E37u * (uint64_t)attempt;
    regs[0] = aptr(&rs);
    regs[1] = (uint32_t)(rng(&rs) & 0x3FF);          /* a counter-like value for index arithmetic */
    regs[2] = aptr(&rs);
    regs[3] = (uint32_t)(rng(&rs) & 0xFFF);
    regs[5] = aptr(&rs);
    regs[6] = aptr(&rs);
    regs[7] = (uint32_t)(rng(&rs) & 0xF0);
    /* Only CF/PF/ZF are seeded. OF and SF start clear: Unicorn's (QEMU's) fcomi updates CF/PF/ZF and leaves the
       integer OF/SF untouched, while the architecture clears them - measured, see the fcomi note in difftest.py. */
    uint32_t flags = (uint32_t)(rng(&rs) & 0x7);

    for (int i = 0; i < 8; i++) {
        int r = i == 0 ? UC_X86_REG_EAX : i == 1 ? UC_X86_REG_ECX : i == 2 ? UC_X86_REG_EDX : i == 3 ? UC_X86_REG_EBX
              : i == 4 ? UC_X86_REG_ESP : i == 5 ? UC_X86_REG_EBP : i == 6 ? UC_X86_REG_ESI : UC_X86_REG_EDI;
        if (uc_reg_write(uc, r, &regs[i]) != UC_ERR_OK) { snprintf(why, whysz, "uc_reg_write"); return 3; }
    }
    /* Parameter stack: plausible pointers, floats and small integers, so the callee can dereference what it reads.
       The slot at esp itself stays the sentinel return address that ends both runs. */
    for (uint32_t off = 4; off < 0x200; off += 4) {
        uint32_t v = (rng(&rs) & 3) == 0 ? (uint32_t)(0x3F800000u + (rng(&rs) & 0xFFF)) : aptr(&rs);
        *(uint32_t*)(mem + (regs[4] + off - map_lo)) = v;
        uc_mem_write(uc, regs[4] + off, &v, 4);
    }
    uint32_t efl = 0x202u | (flags & 1) | ((flags >> 1 & 1) << 2) | ((flags >> 2 & 1) << 6);
    uc_reg_write(uc, UC_X86_REG_EFLAGS, &efl);

    /* Emulated side first: if the original itself touches unmapped memory the sample has no meaning on either side
       and is reported as not comparable instead of as a fault of the recompiled code. */
    DBG("emulating from 0x%08x", s.entry);
    err = uc_emu_start(uc, s.entry, SENTINEL, 0, MAX_INSNS);
    DBG("emulated: %s", uc_strerror(err));
    if (err != UC_ERR_OK) { snprintf(why, whysz, "uc: %s", uc_strerror(err)); return 3; }
    uint32_t eip = 0;
    uc_reg_read(uc, UC_X86_REG_EIP, &eip);
    if (eip != SENTINEL) { snprintf(why, whysz, "emulator stopped at 0x%08x (loop?)", eip); return 4; }

    /* Lifted side. */
    CPU c;
    memset(&c, 0, sizeof c);
    for (int i = 0; i < 8; i++) c.r[i].d = regs[i];
    c.cf = flags & 1; c.pf = (flags >> 1) & 1; c.zf = (flags >> 2) & 1;
    c.fcw = 0x027F; c.fsw = 0; c.ftop = 0;

    RtFn fn = rt_lookup_test(s.entry);
    DBG("lifted");
    fn(&c, s.entry, SENTINEL);
    DBG("lifted done");

    /* Registers and flags. */
    const char* names[8] = {"eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi"};
    for (int i = 0; i < 8; i++) {
        int r = i == 0 ? UC_X86_REG_EAX : i == 1 ? UC_X86_REG_ECX : i == 2 ? UC_X86_REG_EDX : i == 3 ? UC_X86_REG_EBX
              : i == 4 ? UC_X86_REG_ESP : i == 5 ? UC_X86_REG_EBP : i == 6 ? UC_X86_REG_ESI : UC_X86_REG_EDI;
        uint32_t v = 0;
        uc_reg_read(uc, r, &v);
        if (v != c.r[i].d) {
            snprintf(why, whysz, "%s: lifted 0x%08x emulated 0x%08x", names[i], c.r[i].d, v);
            return 1;
        }
    }
    uint32_t uefl = 0;
    uc_reg_read(uc, UC_X86_REG_EFLAGS, &uefl);
    struct { const char* n; uint32_t ours, theirs; } fl[] = {
        {"cf", c.cf, uefl & 1}, {"pf", c.pf, (uefl >> 2) & 1}, {"zf", c.zf, (uefl >> 6) & 1},
        {"sf", c.sf, (uefl >> 7) & 1}, {"of", c.of, (uefl >> 11) & 1},
    };
    for (int i = 0; i < 5; i++)
        if (fl[i].ours != fl[i].theirs) {
            snprintf(why, whysz, "%s: lifted %u emulated %u", fl[i].n, fl[i].ours, fl[i].theirs);
            return 1;
        }

    /* x87 stack, when the function used it. */
    if (c.ftop != 0 || c.fsw != 0) {
        uint8_t raw[10];
        uint32_t fpsw = 0;
        uc_reg_read(uc, UC_X86_REG_FPSW, &fpsw);
        if (((fpsw >> 11) & 7) != c.ftop) { snprintf(why, whysz, "ftop: lifted %u emulated %u", c.ftop, (fpsw >> 11) & 7); return 1; }
        /* Only the occupied slots are defined: popping moves the top and leaves whatever was there in the empty
           registers, and the two sides keep different garbage there. */
        int depth = (8 - (c.ftop & 7)) & 7;
        if (depth == 0) depth = 8;
        for (int i = 0; i < depth; i++) {
            if (uc_reg_read(uc, UC_X86_REG_ST0 + i, raw) != UC_ERR_OK) break;
            double emu = x87_to_double(raw);
            /* c.st is indexed by absolute register number; ST(i) rotates with ftop. */
            double ours = c.st[(c.ftop + i) & 7];
            if (!same_double(ours, emu)) {
                snprintf(why, whysz, "st(%d): lifted %.17g emulated %.17g", i, ours, emu);
                return 1;
            }
        }
    }

    /* Memory: every byte of the mapped range, which covers the image, its data/bss, the stack and the arena. */
    uint8_t* theirs = malloc(map_sz);
    if (uc_mem_read(uc, map_lo, theirs, map_sz) != UC_ERR_OK) { free(theirs); snprintf(why, whysz, "uc_mem_read"); return 3; }
    size_t diff = 0; uint32_t at = 0;
    for (size_t i = 0; i < map_sz; i++)
        if (theirs[i] != mem[i]) {
            if (!diff) at = map_lo + (uint32_t)i;
            if (++diff > 4096) break;
        }
    if (diff) {
        uint32_t ma = map_lo + at, ua = 0;
        uc_mem_read(uc, at, &ua, 4);
        snprintf(why, whysz, "memory differs from 0x%08x (lifted 0x%08x emulated 0x%08x, %zu+ bytes)",
                 at, *(uint32_t*)(mem + (at - map_lo)), ua, diff);
        free(theirs);
        return 1;
    }
    free(theirs);
    uc_close(uc);
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <exe> <sample.tsv> [-v]\n", argv[0]); return 2; }
    int verbose = argc > 3;
    if (getenv("DIFF_DEBUG")) dbg = 1;
    {
        FILE* pf = fopen(argv[1], "rb");
        uint8_t hdr[0x400];
        if (!pf || fread(hdr, 1, sizeof hdr, pf) != sizeof hdr) { fprintf(stderr, "cannot read %s\n", argv[1]); return 2; }
        fclose(pf);
        uint32_t pe = *(uint32_t*)(hdr + 0x3C);
        uint32_t ib = *(uint32_t*)(hdr + pe + 24 + 28);
        uint32_t imsz = *(uint32_t*)(hdr + pe + 24 + 56);   /* SizeOfImage */
        /* Window: from just below the image (or 0x10000 for the exe, whose base leaves only a 4 MB gap) to 32 MB
           past its end. Small stray addresses formed from zeroed registers then land in mapped, identically seeded
           memory on both sides instead of faulting. */
        map_lo = (ib & ~0xFFFFu);
        map_lo = (ib <= 0x01000000u) ? 0x10000u : map_lo - 0x10000u;
        map_sz = ((ib + imsz + 0x2000000u + 0xFFFu) & ~0xFFFu) - map_lo;
        map_hi = map_lo + map_sz;
        img_base = ib;
    }
    fprintf(stderr, "window 0x%08x..0x%08x (%u MB)\n", map_lo, map_hi, (map_sz >> 20));
    mem = mmap((void*)(uintptr_t)map_lo, map_sz, PROT_READ | PROT_WRITE,
               MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (mem != (void*)(uintptr_t)map_lo) { perror("mmap"); return 2; }
    img_end = load_image(argv[1]);

    scratch_lo = (map_lo + img_end + 0xFFF) & ~0xFFFu;
    if (scratch_lo < map_lo + 0x01000000u) scratch_lo = map_lo + 0x01000000u;
    stack_top = map_hi - 0x1000;
    printf("image base 0x%08x, window 0x%08x..0x%08x, image end rva 0x%x; arena 0x%08x..0x%08x; stack top 0x%08x\n", img_base, map_lo, map_hi, img_end, scratch_lo, map_hi, stack_top);

    FILE* f = fopen(argv[2], "r");
    if (!f) { perror(argv[2]); return 2; }
    char line[256];
    int pass = 0, fail = 0, fault = 0, skip = 0, total = 0;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        Sample s = {0};
        unsigned lo, hi;
        if (sscanf(line, "%x %x-%x", &s.entry, &lo, &hi) < 1) continue;
        s.lo = lo; s.hi = hi;
        total++;
        /* A sample whose inputs lead the original into unmapped memory says nothing about the translation, so it is
           retried with different (still identical on both sides) inputs before being written off. */
        int rc = 3, st = 0;
        char why[256] = "";
        for (int attempt = 0; attempt < 4 && (rc == 3 || rc == 4); attempt++) {
            pid_t pid = fork();
            if (pid == 0) {
                signal(SIGALRM, SIG_DFL);
                alarm(15);
                int r = run_one(s, attempt, verbose, why, sizeof why);
                if (r == 1) { printf("%06d MISMATCH %08x %s\n", total, s.entry, why); fflush(stdout); }
                _exit(r);
            }
            waitpid(pid, &st, 0);
            if (WIFSIGNALED(st)) { rc = 2; break; }
            rc = WEXITSTATUS(st);
        }
        if (rc == 0) pass++;
        else if (rc == 1) fail++;
        else if (rc == 2) {
            fault++;
            printf("%06d FAULT %08x signal %d (%s)\n", total, s.entry, WTERMSIG(st), strsignal(WTERMSIG(st)));
        } else if (rc == 3 || rc == 4) {
            skip++;
            printf("%06d SKIP %08x %s\n", total, s.entry, why);
        } else fault++;
    }
    fclose(f);
    printf("\n%d samples: %d pass, %d mismatch, %d fault (host side), %d not comparable\n", total, pass, fail, fault, skip);
    printf("DIFFTEST-PASS %.2f%% (%d/%d)\n", total ? 100.0 * pass / total : 0.0, pass, total);
    return fail || fault ? 1 : 0;
}
