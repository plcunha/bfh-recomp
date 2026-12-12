/* MSVCR90 + MSVCP90. The client was linked /MD, so its CRT and its C++ standard library live in those two DLLs and
 * the lifted code reaches them through the import table. This file implements the symbols the client actually
 * imports. The C++ string is MSVC9's `_String_val`: a 16-byte union (_Buf / _Ptr) followed by _Mysize and _Myres,
 * where _Myres >= 16 means the heap pointer is in use. Getting that layout right is what makes std::string work. */
#include "port.h"
#include <stdlib.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

/* ---- MSVC9 std::string ---- */

/* MSVCP90 9.0.21022's basic_string<char> is a 4-byte header followed by {_Bx,_Mysize,_Myres}.
 * Measured, not guessed, from the DLL the client actually links: `??0?$basic_string@D...@XZ` writes
 * _Myres at +0x18, its _Construct helper writes _Mysize at +0x14 and the byte at _Ptr/_Buf, and
 * `??1...@XZ` chooses between `mov eax,[esi+4]` and `lea eax,[esi+4]` on `cmp [esi+0x18],0x10`.
 * Reading it as a plain {_Bx,_Mysize,_Myres} shifts every field by four bytes, which makes the
 * client's own inline code read a stale stack dword as _Mysize. */
/* The layout the client's own inline code agrees with: a spare dword, then the character buffer, _Mysize at +0x14 and
   _Myres at +0x18. Switching to the MSVCP90 textbook offsets (buffer at +0, size at +0x10) was tried and moved the
   failure earlier - the client's inline string code in this build uses these offsets, so this is the shape to keep. */
/* LAYOUT NOTE: the client's own inline string code writes the characters at +0 with _Mysize at +0x10 (_Myres at
   +0x14), i.e. a 24-byte object, while this port keeps them at +4/+0x14/+0x18 - 28 bytes. Switching this model to the
   binary's shape was tried twice and breaks the boot much earlier (hle_stricmp faults before any file is opened),
   because a large amount of the port and the lifted code interlock on the current offsets. Until that refactor is done
   properly, the mismatch shows up as string CONTENTS appearing where an object pointer is expected. */
/* LAYOUT: the binary's std::basic_string here is 28 bytes - capacity at +0x18 and the buffer at +4, confirmed by the
   client's own inline code at 0x475365/0x47536b. A 24-byte shape (buffer at +0, size at +0x10) also exists in this
   executable, but it belongs to a DIFFERENT string class; using it for these functions breaks the boot immediately.
   Both shapes appear in the same run, which is why string pointers sometimes look like they hold text. */
/* The binary contains BOTH string shapes: a 24-byte one (content +0, size +0x10, cap +0x14) and the 28-byte one this
   port models (content +4, size +0x14, cap +0x18). Switching this model to the 24-byte shape was attempted three times;
   each time the boot regressed to before the first file open (a null virtual call, then a C++ throw), because a large
   part of the port's own arithmetic and several lifted call sites interlock on the current offsets. The mismatch is
   therefore known and real - a 28-byte string dropped into a 24-byte slot overruns by four bytes - but fixing it is a
   coordinated refactor of the whole string layer plus the call sites that assume these offsets, not a struct edit. */
typedef struct { uint32_t hdr; uint32_t bx; uint32_t pad[3]; uint32_t size; uint32_t res; } MsStr;
/* A null (or near-null) `this` reaches the string members when the client calls one on an object whose construction
   failed upstream. Dereferencing it takes the whole process down at the first such call and hides the real cause,
   so every member entry point treats it as a no-op. */
/* A `this` outside the guest window cannot be an object: the client calls string members on whatever a failed lookup
   returned, and that value is sometimes far above the window entirely. Rejecting the whole range, not just the null
   page, is what stops those calls from faulting inside our own helpers. */
#define MS_BAD_THIS(p) ((p) < 0x1000u || (p) >= GUEST_WINDOW_END)
/* The guest window runs to 0x10000000, but only two bands are actually mapped: the image at the bottom and the heap
   above it. A pointer into the gap between them (for instance 0x0f000000, just past the heap) faults on first touch,
   so it has to be rejected exactly like a null one. */
/* Image, heap and guest stack. The stack sits above the heap (0x0e000000..0x10000000) and is a perfectly valid place
   for a string's characters to live: leaving it out made every copy from a stack local look like a wild pointer, and
   the console loop spun on those rejections instead of making progress. */
#define MS_PTR_OK(p) (((p) >= GUEST_BASE && (p) < 0x01400000u) || ((p) >= 0x04100000u && (p) < GUEST_WINDOW_END))
/* Readers that work for both string shapes the client uses; defined further down. */
static char* ms_data(uint32_t p);
static const char* ms_rd(uint32_t p);
static uint32_t ms_len(uint32_t p);
#define MS_BUFOFF   4u    /* where the characters live inside the object */
#define MS_SIZE_OFF 0x14u  /* _Mysize */
#define MS_RES_OFF  0x18u  /* _Myres  */

static void ms_init(uint32_t p) {
    if (p >= 0x04198d00u && p < 0x04198d40u) {
        static int i_; if (i_++ < 6) port_log("INIT-IN-CONSOLE obj=%08x", p);
    }
    MsStr* s = (MsStr*)(uintptr_t)p; s->size = 0; s->res = 15; *(char*)(uintptr_t)(p + MS_BUFOFF) = 0; }
/* Every string access funnels through here, so this is the one place that has to distrust the object: a slot the
   client never constructed holds 0xCC bytes (MSVC's uninitialised fill), which reads back as a capacity larger than
   any real one, and following that as a pointer lands on 0xCCCCCCCC. Normalising to an empty string first keeps
   every string method total instead of faulting on garbage. */
/* A null (or near-null) `this` reaches the string members when the client calls one on an object whose construction
   failed upstream. Dereferencing it takes the whole process down at the first such call and hides the real cause, so
   every entry point treats it as an empty scratch string: the operation is a no-op and the run continues. */
static char* ms_data(uint32_t p) {
    static char scratch[8];
    MsStr* s;
    char* d;
    if (MS_BAD_THIS(p)) { scratch[0] = 0; return scratch; }
    s = (MsStr*)(uintptr_t)p;
    /* A capacity field that is not a capacity means the object was never built as a string - the pointer is something
       else entirely. Re-initialising it in place is what corrupted the heap: `res` sits at +0x18, and for a caller
       whose object is only 24 bytes that offset already belongs to the next allocation's header. Hand back scratch
       memory instead and leave the object untouched. */
    if (s->res > 0x01000000u) { static char pad8[8]; pad8[0] = 0; return pad8; }
    d = s->res >= 16 ? *(char**)(uintptr_t)(p + MS_BUFOFF) : (char*)(uintptr_t)(p + MS_BUFOFF);
    /* A heap-capacity object whose buffer pointer is null is half-constructed (the client's own _Tidy ran, or an
       assignment threw): returning it hands the caller address 0 to write into. Rebuild it as an empty SSO string. */
    /* A capacity that says "heap" plus a pointer that is not a guest address means the object is either foreign or
       half-built; the characters are then not where the capacity claims. Rebuild it as an empty SSO string rather
       than handing the caller a wild pointer to write through. */
    if (s->res >= 16u && !MS_PTR_OK((uint32_t)(uintptr_t)d)) {
        static char pad8b[8];
        pad8b[0] = 0;
        return pad8b;                     /* same reasoning: never rewrite an object that is not a string */
    }
    return d;
}
/* The guest return address of the string operation currently running. ms_free_buf has no CPU to read it from, and
   when it rejects an object the only useful next fact is which call site supplied that object. */
static uint32_t g_str_caller;

static void ms_free_buf(uint32_t p) {
    MsStr* s;
    if (MS_BAD_THIS(p)) return;
    s = (MsStr*)(uintptr_t)p;
    /* An object whose capacity field is not a plausible capacity was never constructed by us (or by the client's
       inline constructor, which we would see as _Myres == 15). Treating its "pointer" as a heap block is what
       walked the allocator chain with an interior address, so such an object is normalised to an empty string
       instead: the caller is about to assign into it anyway. */
    if (s->res > 0x01000000u) {
        static int n;
        if (n++ < 4)
            port_log("string _Tidy: obj %08x looks unconstructed (res=%08x size=%08x); re-initialising",
                     p, s->res, s->size);
        ms_init(p);
        return;
    }
    if (s->res < 16) return;                       /* SSO: the payload lives inside the object, nothing to free */
    uint32_t buf = *(uint32_t*)(uintptr_t)(p + MS_BUFOFF);
    {
        /* Only the suspicious releases are worth a line: a buffer whose 16-byte header does not look like a block is
           exactly the one guest_free is about to reject, so this names the object and its fields at the failure. */
        uint32_t span;
        if (!MS_PTR_OK(buf) || !MS_PTR_OK(buf - 16u)) { ms_init(p); return; }   /* not a guest buffer: nothing to release */
        span = *(uint32_t*)(uintptr_t)(buf - 16);
        if (span < 16 || (span & 15u)) {
            const uint32_t* w = (const uint32_t*)(uintptr_t)p;
            port_log("string _Tidy: BAD obj=%08x res=%u size=%u buf=%08x hdr_span=%08x caller=%08x",
                     p, s->res, s->size, buf, span, g_str_caller);
            port_log("string _Tidy: BAD obj raw: %08x %08x %08x %08x %08x %08x %08x",
                     w[0], w[1], w[2], w[3], w[4], w[5], w[6]);
        }
    }
    if (buf < GUEST_BASE || buf >= GUEST_WINDOW_END) {
        /* A string object whose buffer pointer is not inside the guest window is not one of ours: either the field
           layout does not match what the caller wrote, or the object is being destroyed twice. Freeing it would
           walk the heap chain with a wild pointer, so report the fields and drop it. */
        port_log("string _Tidy: obj %08x escaping (res=%u size=%u buf=%08x, window %08x..%08x)",
                 p, s->res, s->size, buf, GUEST_BASE, GUEST_WINDOW_END);
        return;
    }
    guest_free(buf);
}
/* A string object the client hands us must be one of ours before we trust its _Ptr/_Mysize/_Myres. Inline code
   paths can reach an HLE method with a raw stack slot that was never constructed (its fields are whatever the
   previous frame left there), and reading _Ptr out of that writes through a wild address. Normalising first turns
   those into an empty string, which is what the caller is about to overwrite anyway. */
static void ms_normalize(uint32_t p) {
    MsStr* s = (MsStr*)(uintptr_t)p;
    if (s->res > 0x01000000u) ms_init(p);
}
static void ms_assign(uint32_t p, const char* d, uint32_t n) {
    if (p >= 0x04198d00u && p < 0x04198d40u) {
        static int a_; if (a_++ < 6) {
            char t_[18]; uint32_t q_;
            for (q_ = 0; q_ < 16u && q_ < n; q_++) { uint8_t ch_ = (uint8_t)d[q_]; t_[q_] = (ch_ >= 32 && ch_ < 127) ? (char)ch_ : '.'; }
            t_[16] = 0;
            port_log("ASSIGN-IN-CONSOLE dst=%08x n=%u text='%s'", p, n, t_);
        }
    }
    ms_normalize(p);
    MsStr* s = (MsStr*)(uintptr_t)p;
    if (n > s->res) {
        uint32_t cap = n;
        if (cap < 2 * s->res + 2) cap = 2 * s->res + 2;
        char* nb = GSTR(guest_alloc(cap + 1, 16));
        memcpy(nb, d, n); nb[n] = 0;
        ms_free_buf(p);
        *(char**)(uintptr_t)(p + MS_BUFOFF) = nb;
        s->res = cap;
    } else {
        char* b = ms_data(p);
        memmove(b, d, n); b[n] = 0;
    }
    s->size = n;
}
static void ms_reserve(uint32_t p, uint32_t n) {
    if (p >= 0x04198d00u && p < 0x04198d40u) {
        static int r_; if (r_++ < 6) port_log("RESERVE-IN-CONSOLE obj=%08x n=%u", p, n);
    }
    if (MS_BAD_THIS(p)) return;
    ms_normalize(p);
    MsStr* s = (MsStr*)(uintptr_t)p;
    if (n <= s->res) return;
    char* nb = GSTR(guest_alloc(n + 1, 16));
    /* Keep the existing characters across the growth, but only when the size field can be trusted: a half-built or
       foreign object carries whatever was on the stack there, and copying that many bytes walks straight off the end
       of the mapped region. */
    uint32_t keep = s->size;
    if (keep > s->res || keep > 0x01000000u) keep = 0;
    memcpy(nb, ms_data(p), keep + 1);
    ms_free_buf(p);
    *(char**)(uintptr_t)(p + MS_BUFOFF) = nb;
    s->res = n;
}
static void ms_set(uint32_t p, const char* z) { ms_assign(p, z, (uint32_t)strlen(z)); }
static void ms_append_bytes(uint32_t p, const void* src, uint32_t n) {
    uint32_t cur = ((MsStr*)(uintptr_t)p)->size;
    ms_reserve(p, cur + n);
    memmove(ms_data(p) + cur, src, n);
    ms_data(p)[cur + n] = 0;
    ((MsStr*)(uintptr_t)p)->size = cur + n;
}

/* A string object outside the guest window, or with a size/_Myres pair that cannot describe a real buffer, means
   the value that reached the callee is not a string at all: say so instead of walking off the end of a mapping. */
static void ms_check(uint32_t o, const char* where) {
    /* Same mapped-band test the readers use: the window has a hole between the image and the heap, and a pointer into
       it passes a naive ">= base" check and then faults on the first read. */
    int outside = !MS_PTR_OK(o) || !MS_PTR_OK(o + 0x1cu);
    if (outside) { port_note("STRING? %s source=%08x outside the guest window (not dereferenced)", where, o); return; }
    const MsStr* s = (const MsStr*)(uintptr_t)o;
    (void)outside;
    if (outside || s->res > 0x10000000u || s->size > s->res + 1) {
        port_note("STRING? %s source=%08x outside_guest=%d bx=%08x size=%08x res=%08x",
                  where, o, outside, *(const uint32_t*)(uintptr_t)(o + MS_BUFOFF), s->size, s->res);
        const unsigned char* b = (const unsigned char*)(uintptr_t)o;
        char line[200];
        int n = 0;
        for (int i = 0; i < 64; i++)
            n += snprintf(line + n, sizeof line - (size_t)n, "%02x", b[i]);
        port_note("        bytes: %s", line);
        n = 0;
        for (int i = 0; i < 64; i++)
            line[i] = (b[i] >= 32 && b[i] < 127) ? (char)b[i] : '.';
        line[64] = 0;
        port_note("        ascii: %s", line);
        {
            uint32_t q = *(const uint32_t*)(uintptr_t)(o + MS_BUFOFF);
            const unsigned char* b2 = (const unsigned char*)(uintptr_t)q;
            n = 0;
            for (int i = 0; i < 48; i++) n += snprintf(line + n, sizeof line - (size_t)n, "%02x", b2[i]);
            port_note("        at %08x: %s", q, line);
            for (int i = 0; i < 48; i++) line[i] = (b2[i] >= 32 && b2[i] < 127) ? (char)b2[i] : '.';
            line[48] = 0;
            port_note("        ascii:    %s", line);
        }
        FILE* m = fopen("/proc/self/maps", "r");
        if (m) {
            char l[512];
            while (fgets(l, sizeof l, m)) {
                unsigned long lo = 0, hi = 0;
                if (sscanf(l, "%lx-%lx", &lo, &hi) == 2 && o >= lo && o < hi) {
                    size_t k = strlen(l);
                    while (k && (l[k - 1] == '\n')) l[--k] = 0;
                    port_note("        maps: %s", l);
                    break;
                }
            }
            fclose(m);
        }
    }
}

/* ---- exceptions (std::exception lives in the client's own objects) ---- */

static const char* g_exc_what = "std::exception";

/* ---- helpers ---- */

static uint32_t this_ptr(CPU* c) { return c->ecx; }
static char* fmt_arg(CPU* c, int i) { return GSTR(ARG(i)); }

typedef struct { const char* p; } VA;
static uint32_t next_int(CPU* c, int* i) { return ARG((*i)++); }
static double next_dbl(CPU* c, int* i) { double v; memcpy(&v, (void*)(uintptr_t)(c->esp + 4 + 4u * (uint32_t)(*i)), 8); *i += 2; return v; }
static const char* next_str(CPU* c, int* i) { return GSTR(ARG((*i)++)); }

/* ---- CRT core ---- */

static void hle_malloc(CPU* c) { c->eax = guest_alloc(ARG(0), 16); }
static void hle_calloc(CPU* c) { c->eax = guest_alloc(ARG(0) * ARG(1), 16); }   /* guest_alloc zero-fills */
static void hle_free(CPU* c) { if (ARG(0)) guest_free(ARG(0)); }
static void hle_realloc(CPU* c) {
    uint32_t p = ARG(0), n = ARG(1);
    if (!p) { c->eax = guest_alloc(n, 16); return; }
    if (!n) { guest_free(p); c->eax = 0; return; }
    uint32_t np = guest_alloc(n, 16);
    if (np) { memcpy((void*)(uintptr_t)np, (void*)(uintptr_t)p, n); guest_free(p); }
    c->eax = np;
}
static void hle_memcpy(CPU* c) { memcpy((void*)(uintptr_t)ARG(0), (void*)(uintptr_t)ARG(1), ARG(2)); c->eax = ARG(0); }
static void hle_memmove(CPU* c) { memmove((void*)(uintptr_t)ARG(0), (void*)(uintptr_t)ARG(1), ARG(2)); c->eax = ARG(0); }
static void hle_memset(CPU* c) { memset((void*)(uintptr_t)ARG(0), (int)ARG(1), ARG(2)); c->eax = ARG(0); }

static void hle_strlen_(CPU* c) { c->eax = (uint32_t)strlen(GSTR(ARG(0))); }
static void hle_strcpy(CPU* c) { c->eax = (uint32_t)(uintptr_t)strcpy(GSTR(ARG(0)), GSTR(ARG(1))); }
static void hle_strncpy(CPU* c) { c->eax = (uint32_t)(uintptr_t)strncpy(GSTR(ARG(0)), GSTR(ARG(1)), ARG(2)); }
static void hle_strcmp(CPU* c) { c->eax = (uint32_t)strcmp(GSTR(ARG(0)), GSTR(ARG(1))); }
static void hle_strncmp(CPU* c) { c->eax = (uint32_t)strncmp(GSTR(ARG(0)), GSTR(ARG(1)), ARG(2)); }
static void hle_stricmp(CPU* c) { c->eax = (uint32_t)strcasecmp(GSTR(ARG(0)), GSTR(ARG(1))); }
static void hle_strnicmp(CPU* c) { c->eax = (uint32_t)strncasecmp(GSTR(ARG(0)), GSTR(ARG(1)), ARG(2)); }
static void hle_strchr(CPU* c) { c->eax = (uint32_t)(uintptr_t)strchr(GSTR(ARG(0)), (int)ARG(1)); }
static void hle_strrchr(CPU* c) { c->eax = (uint32_t)(uintptr_t)strrchr(GSTR(ARG(0)), (int)ARG(1)); }
static void hle_strstr(CPU* c) {
    if (getenv("BFH_TRACE_STRSTR")) {
        char h[120] = {0}, n[64] = {0};
        snprintf(h, sizeof h, "%s", (const char*)(uintptr_t)ARG(0));
        snprintf(n, sizeof n, "%s", (const char*)(uintptr_t)ARG(1));
        port_log("strstr(%08x \"%s\", \"%s\")", ARG(0), h, n);
    }
    c->eax = (uint32_t)(uintptr_t)strstr(GSTR(ARG(0)), GSTR(ARG(1)));
}
static void hle_strpbrk(CPU* c) { c->eax = (uint32_t)(uintptr_t)strpbrk(GSTR(ARG(0)), GSTR(ARG(1))); }
static void hle_strtok(CPU* c) { c->eax = (uint32_t)(uintptr_t)strtok(GSTR(ARG(0)), GSTR(ARG(1))); }
static void hle_strtol(CPU* c) { c->eax = (uint32_t)strtol(GSTR(ARG(0)), (char**)(uintptr_t)ARG(1), (int)ARG(2)); }
static void hle_strtoul(CPU* c) { c->eax = (uint32_t)strtoul(GSTR(ARG(0)), (char**)(uintptr_t)ARG(1), (int)ARG(2)); }
static void hle_atoi(CPU* c) { c->eax = (uint32_t)atoi(GSTR(ARG(0))); }
static void hle_atol(CPU* c) { c->eax = (uint32_t)atol(GSTR(ARG(0))); }
static void hle_atoi64(CPU* c) { c->eax = (uint32_t)(uintptr_t)atoll(GSTR(ARG(0))); c->edx = (uint32_t)((uint64_t)atoll(GSTR(ARG(0))) >> 32); }
static void hle_atof(CPU* c) { FPUSH(atof(GSTR(ARG(0)))); }
static void hle_isalpha(CPU* c) { c->eax = isalpha((int)ARG(0)) ? 1 : 0; }
static void hle_isspace(CPU* c) { c->eax = isspace((int)ARG(0)) ? 1 : 0; }
static void hle_isalnum(CPU* c) { c->eax = isalnum((int)ARG(0)) ? 1 : 0; }
static void hle_isprint(CPU* c) { c->eax = isprint((int)ARG(0)) ? 1 : 0; }
static void hle_tolower(CPU* c) { c->eax = (uint32_t)tolower((int)ARG(0)); }
static void hle_toupper(CPU* c) { c->eax = (uint32_t)toupper((int)ARG(0)); }
static void hle_strcpy_s(CPU* c) { strcpy(GSTR(ARG(0)), GSTR(ARG(2))); c->eax = 0; }
static void hle_strncpy_s(CPU* c) {
    uint32_t d = ARG(0), ds = ARG(1), s = ARG(2), n = ARG(3);
    if (!d || !ds) { c->eax = 22; return; }
    uint32_t i = 0;
    if (n == (uint32_t)-1) { strcpy(GSTR(d), GSTR(s)); c->eax = 0; return; }
    for (; i < n && GSTR(s)[i]; i++) GSTR(d)[i] = GSTR(s)[i];
    GSTR(d)[i] = 0;
    c->eax = 0;
}
/* memmove_s(void* _Dst, size_t _DstSize, const void* _Src, size_t _Count): four arguments, and the second is the
   capacity of the destination, not the source. */
static void hle_memmove_s(CPU* c) {
    uint32_t dst = ARG(0), dstsz = ARG(1), src = ARG(2), n = ARG(3);
    if (n > dstsz) { c->eax = 22; return; }
    memmove((void*)(uintptr_t)dst, (void*)(uintptr_t)src, n);
    c->eax = 0;
}
static void hle__finite(CPU* c) { double v; memcpy(&v, (void*)(uintptr_t)(c->esp + 4), 8); c->eax = isfinite(v) ? 1 : 0; }

/* printf family: the format string and all %s arguments are guest pointers, which are host pointers too. */
static void hle_printf(CPU* c) { c->eax = (uint32_t)vprintf(GSTR(ARG(0)), (va_list)(uintptr_t)(c->esp + 8)); }
static void hle_fprintf(CPU* c) { c->eax = (uint32_t)vfprintf((FILE*)(uintptr_t)ARG(0), GSTR(ARG(1)), (va_list)(uintptr_t)(c->esp + 12)); }
static void hle_sprintf(CPU* c) { c->eax = (uint32_t)vsprintf(GSTR(ARG(0)), GSTR(ARG(1)), (va_list)(uintptr_t)(c->esp + 12)); }
static void hle_sprintf_s(CPU* c) { c->eax = (uint32_t)vsprintf(GSTR(ARG(0)), GSTR(ARG(2)), (va_list)(uintptr_t)(c->esp + 16)); }
static void hle_vsprintf(CPU* c) { c->eax = (uint32_t)vsprintf(GSTR(ARG(0)), GSTR(ARG(1)), (va_list)(uintptr_t)ARG(2)); }
static void hle_vsprintf_s(CPU* c) { c->eax = (uint32_t)vsprintf(GSTR(ARG(0)), GSTR(ARG(2)), (va_list)(uintptr_t)ARG(3)); }
static void hle__snprintf(CPU* c) { c->eax = (uint32_t)vsnprintf(GSTR(ARG(0)), ARG(1), GSTR(ARG(2)), (va_list)(uintptr_t)(c->esp + 16)); }
static void hle__vsnprintf(CPU* c) { c->eax = (uint32_t)vsnprintf(GSTR(ARG(0)), ARG(1), GSTR(ARG(2)), (va_list)(uintptr_t)ARG(3)); }
static void hle_sscanf(CPU* c) { c->eax = (uint32_t)vsscanf(GSTR(ARG(0)), GSTR(ARG(1)), (va_list)(uintptr_t)(c->esp + 12)); }
static void hle_sscanf_s(CPU* c) { c->eax = (uint32_t)vsscanf(GSTR(ARG(0)), GSTR(ARG(1)), (va_list)(uintptr_t)(c->esp + 12)); }
static void hle_vswprintf_s(CPU* c) {
    uint32_t out = ARG(0), fmt = ARG(2);
    char tmp[4096]; char f8[2048];
    /* the wide format is ASCII in this client */
    uint32_t i = 0;
    while (GWSTR(fmt)[i] && i < 2047) { f8[i] = (char)GWSTR(fmt)[i]; i++; }
    f8[i] = 0;
    int n = vsnprintf(tmp, sizeof tmp, f8, (va_list)(uintptr_t)ARG(3));
    for (int k = 0; k <= n && k < 2047; k++) GWSTR(out)[k] = (uint16_t)(unsigned char)tmp[k];
    c->eax = (uint32_t)n;
}
static void hle__vswprintf(CPU* c) { hle_vswprintf_s(c); }

/* stdio */
static void hle_fopen(CPU* c) { c->eax = (uint32_t)(uintptr_t)fopen(GSTR(ARG(0)), GSTR(ARG(1))); }
static void hle_fclose(CPU* c) { c->eax = (uint32_t)fclose((FILE*)(uintptr_t)ARG(0)); }
static void hle_fread(CPU* c) { c->eax = (uint32_t)fread((void*)(uintptr_t)ARG(0), ARG(1), ARG(2), (FILE*)(uintptr_t)ARG(3)); }
static void hle_fwrite(CPU* c) { c->eax = (uint32_t)fwrite((void*)(uintptr_t)ARG(0), ARG(1), ARG(2), (FILE*)(uintptr_t)ARG(3)); }
static void hle_fseek(CPU* c) { c->eax = (uint32_t)fseek((FILE*)(uintptr_t)ARG(0), (long)(int32_t)ARG(1), (int)ARG(2)); }
static void hle_ftell(CPU* c) { c->eax = (uint32_t)ftell((FILE*)(uintptr_t)ARG(0)); }
static void hle_fgets(CPU* c) { c->eax = (uint32_t)(uintptr_t)fgets(GSTR(ARG(0)), (int)ARG(1), (FILE*)(uintptr_t)ARG(2)); }
static void hle_fputs(CPU* c) { c->eax = (uint32_t)fputs(GSTR(ARG(0)), (FILE*)(uintptr_t)ARG(1)); }
static void hle_fflush(CPU* c) { c->eax = (uint32_t)fflush((FILE*)(uintptr_t)ARG(0)); }
static void hle_ferror(CPU* c) { c->eax = (uint32_t)ferror((FILE*)(uintptr_t)ARG(0)); }
static void hle__read(CPU* c) { c->eax = (uint32_t)read((int)ARG(0), (void*)(uintptr_t)ARG(1), ARG(2)); }
static void hle__write(CPU* c) { c->eax = (uint32_t)write((int)ARG(0), (void*)(uintptr_t)ARG(1), ARG(2)); }
static void hle_remove_(CPU* c) { c->eax = (uint32_t)remove(GSTR(ARG(0))); }
static void hle_rename_(CPU* c) { c->eax = (uint32_t)rename(GSTR(ARG(0)), GSTR(ARG(1))); }
static void hle__chmod(CPU* c) { c->eax = 0; }
static void hle__mkdir(CPU* c) { c->eax = (uint32_t)mkdir(GSTR(ARG(0)), 0755); }
static void hle__chdir(CPU* c) { c->eax = (uint32_t)chdir(GSTR(ARG(0))); }
static void hle__getcwd(CPU* c) { c->eax = getcwd(GSTR(ARG(0)), (size_t)ARG(1)) ? ARG(0) : 0; }
static void hle__splitpath(CPU* c) {
    const char* p = GSTR(ARG(0));
    char drv[8] = "", dir[512] = "", name[256] = "", ext[64] = "";
    const char* s = p;
    const char* last = strrchr(p, '/');
    const char* lastb = strrchr(p, '\\');
    if (lastb > last) last = lastb;
    if (last) { size_t n = (size_t)(last - p) + 1; if (n > 511) n = 511; memcpy(dir, p, n); dir[n] = 0; s = last + 1; }
    const char* dot = strrchr(s, '.');
    if (dot) { size_t n = (size_t)(dot - s); if (n > 255) n = 255; memcpy(name, s, n); name[n] = 0; snprintf(ext, sizeof ext, "%s", dot); }
    else snprintf(name, sizeof name, "%s", s);
    if (ARG(1)) snprintf(GSTR(ARG(1)), 4, "%s", drv);
    if (ARG(2)) snprintf(GSTR(ARG(2)), 512, "%s", dir);
    if (ARG(3)) snprintf(GSTR(ARG(3)), 256, "%s", name);
    if (ARG(4)) snprintf(GSTR(ARG(4)), 64, "%s", ext);
}
static void hle__itoa(CPU* c) {
    char tmp[40];
    int base = (int)ARG(2);
    int32_t v = (int32_t)ARG(0);
    if (base == 10) snprintf(tmp, sizeof tmp, "%d", v);
    else if (base == 16) snprintf(tmp, sizeof tmp, "%x", (uint32_t)v);
    else snprintf(tmp, sizeof tmp, "%d", v);
    strcpy(GSTR(ARG(1)), tmp);
    c->eax = ARG(1);
}
static void hle_ldiv(CPU* c) {
    int32_t a = (int32_t)ARG(0), b = (int32_t)ARG(1);
    if (!b) b = 1;
    c->eax = (uint32_t)(a / b);
    c->edx = (uint32_t)(a % b);
}

/* time */
static void hle__time64(CPU* c) { c->eax = (uint32_t)time(ARG(0) ? (time_t*)(uintptr_t)ARG(0) : 0); }
static void hle__difftime64(CPU* c) {
    int64_t a = (int64_t)(((uint64_t)ARG(3) << 32) | ARG(2));
    int64_t b = (int64_t)(((uint64_t)ARG(1) << 32) | ARG(0));
    FPUSH(difftime((time_t)a, (time_t)b));
}
static void hle__localtime64(CPU* c) {
    int64_t t = (int64_t)(((uint64_t)ARG(1) << 32) | ARG(0));
    time_t tt = (time_t)t;
    struct tm* r = localtime(&tt);
    static uint32_t buf;
    if (!buf) buf = guest_alloc(64, 16);
    int32_t* o = (int32_t*)(uintptr_t)buf;
    if (r) { o[0] = r->tm_sec; o[1] = r->tm_min; o[2] = r->tm_hour; o[3] = r->tm_mday; o[4] = r->tm_mon; o[5] = r->tm_year; o[6] = r->tm_wday; o[7] = r->tm_yday; o[8] = r->tm_isdst; }
    c->eax = buf;
}
static void hle__gmtime64(CPU* c) {
    int64_t t = (int64_t)(((uint64_t)ARG(1) << 32) | ARG(0));
    time_t tt = (time_t)t;
    struct tm* r = gmtime(&tt);
    static uint32_t buf;
    if (!buf) buf = guest_alloc(64, 16);
    int32_t* o = (int32_t*)(uintptr_t)buf;
    if (r) { o[0] = r->tm_sec; o[1] = r->tm_min; o[2] = r->tm_hour; o[3] = r->tm_mday; o[4] = r->tm_mon; o[5] = r->tm_year; o[6] = r->tm_wday; o[7] = r->tm_yday; o[8] = r->tm_isdst; }
    c->eax = buf;
}
static void hle__localtime64_s(CPU* c) {
    CPU tmp; (void)tmp;
    int64_t t = (int64_t)(((uint64_t)ARG(3) << 32) | ARG(2));
    time_t tt = (time_t)t;
    struct tm* r = localtime(&tt);
    int32_t* o = (int32_t*)(uintptr_t)ARG(0);
    if (r) { o[0] = r->tm_sec; o[1] = r->tm_min; o[2] = r->tm_hour; o[3] = r->tm_mday; o[4] = r->tm_mon; o[5] = r->tm_year; o[6] = r->tm_wday; o[7] = r->tm_yday; o[8] = r->tm_isdst; }
    c->eax = r ? 0 : 22;
}
static void hle__mktime64(CPU* c) {
    int32_t* o = (int32_t*)(uintptr_t)ARG(0);
    struct tm t;
    memset(&t, 0, sizeof t);
    t.tm_sec = o[0]; t.tm_min = o[1]; t.tm_hour = o[2]; t.tm_mday = o[3]; t.tm_mon = o[4]; t.tm_year = o[5];
    t.tm_isdst = o[8];
    time_t r = mktime(&t);
    o[0] = t.tm_sec; o[1] = t.tm_min; o[2] = t.tm_hour; o[3] = t.tm_mday; o[4] = t.tm_mon; o[5] = t.tm_year; o[6] = t.tm_wday; o[7] = t.tm_yday; o[8] = t.tm_isdst;
    c->eax = (uint32_t)r; c->edx = (uint32_t)((uint64_t)(int64_t)r >> 32);
}
static void hle_strftime(CPU* c) {
    int32_t* o = (int32_t*)(uintptr_t)ARG(2);
    struct tm t;
    memset(&t, 0, sizeof t);
    t.tm_sec = o[0]; t.tm_min = o[1]; t.tm_hour = o[2]; t.tm_mday = o[3]; t.tm_mon = o[4]; t.tm_year = o[5]; t.tm_wday = o[6]; t.tm_yday = o[7]; t.tm_isdst = o[8];
    c->eax = (uint32_t)strftime(GSTR(ARG(0)), ARG(1), GSTR(ARG(3)), &t);
}
static void hle_asctime(CPU* c) {
    int32_t* o = (int32_t*)(uintptr_t)ARG(0);
    struct tm t;
    memset(&t, 0, sizeof t);
    t.tm_sec = o[0]; t.tm_min = o[1]; t.tm_hour = o[2]; t.tm_mday = o[3]; t.tm_mon = o[4]; t.tm_year = o[5]; t.tm_wday = o[6]; t.tm_yday = o[7]; t.tm_isdst = o[8];
    c->eax = (uint32_t)(uintptr_t)asctime(&t);
}

/* math intrinsics: one double argument on the stack, result in ST(0) */
#define MATH1(name, expr) static void hle_##name(CPU* c) { double x; memcpy(&x, (void*)(uintptr_t)(c->esp + 4), 8); FPUSH(expr); }
MATH1(_CIsin, sin(x))
MATH1(_CIcos, cos(x))
MATH1(_CItan, tan(x))
MATH1(_CIatan, atan(x))
MATH1(_CIasin, asin(x))
MATH1(_CIacos, acos(x))
MATH1(_CIexp, exp(x))
MATH1(_CIlog, log(x))
MATH1(_CIsqrt, sqrt(x))
static void hle__CIpow(CPU* c) { double a, b; memcpy(&a, (void*)(uintptr_t)(c->esp + 4), 8); memcpy(&b, (void*)(uintptr_t)(c->esp + 12), 8); FPUSH(pow(a, b)); }
static void hle__CIatan2(CPU* c) { double a, b; memcpy(&a, (void*)(uintptr_t)(c->esp + 4), 8); memcpy(&b, (void*)(uintptr_t)(c->esp + 12), 8); FPUSH(atan2(a, b)); }
static void hle__CIfmod(CPU* c) { double a, b; memcpy(&a, (void*)(uintptr_t)(c->esp + 4), 8); memcpy(&b, (void*)(uintptr_t)(c->esp + 12), 8); FPUSH(fmod(a, b)); }
static void hle_modf(CPU* c) { double x, ip; memcpy(&x, (void*)(uintptr_t)(c->esp + 4), 8); double fr = modf(x, &ip); *(double*)(uintptr_t)ARG(2) = ip; FPUSH(fr); }
static void hle_ceil(CPU* c) { double x; memcpy(&x, (void*)(uintptr_t)(c->esp + 4), 8); FPUSH(ceil(x)); }
static void hle_floor(CPU* c) { double x; memcpy(&x, (void*)(uintptr_t)(c->esp + 4), 8); FPUSH(floor(x)); }

static void hle_srand(CPU* c) { srand(ARG(0)); }
static void hle_rand(CPU* c) { c->eax = (uint32_t)rand(); }

/* ---- startup / process ---- */

static void watch(const char* where, int idx) {
    static uint32_t w1, w2;
    uint32_t a = H32(0x115d2bc), b = H32(0x115d2c0);
    if (idx == 0) { w1 = a; w2 = b; return; }
    if (a != w1 || b != w2) {
        port_note("WATCH: %s #%d changed [115d2bc] %08x->%08x  [115d2c0] %08x->%08x", where, idx, w1, a, w2, b);
        w1 = a; w2 = b;
    }
}

static void hle__initterm(CPU* c) {
    uint32_t b = ARG(0), e = ARG(1);
    int n = 0, idx = 0;
    watch("initterm", 0);
    for (uint32_t p = b; p < e; p += 4) {
        uint32_t fn = H32(p);
        idx++;
        if (fn) { guest_call(c, fn, 0); n++; watch("initterm", idx); }
    }
    port_note("_initterm(%08x..%08x): %d initializers ran", b, e, n);
}
static void hle__initterm_e(CPU* c) {
    uint32_t b = ARG(0), e = ARG(1);
    int n = 0;
    for (uint32_t p = b; p < e; p += 4) {
        uint32_t fn = H32(p);
        if (fn) { port_note("_initterm_e: calling initializer at %08x", fn); if (guest_call(c, fn, 0)) { c->eax = 1; return; } n++; }
    }
    port_note("_initterm_e(%08x..%08x): %d initializers ran", b, e, n);
    c->eax = 0;
}
static void hle__getmainargs(CPU* c) {
    int* argc = (int*)(uintptr_t)ARG(0);
    char*** argv = (char***)(uintptr_t)ARG(1);
    char*** env = (char***)(uintptr_t)ARG(2);
    static uint32_t argbuf, av[16], eb[2];
    argbuf = guest_strdup(g_guest_cmdline);
    for (int i = 0; i < g_guest_argc && i < 15; i++) av[i] = guest_strdup(g_guest_argv[i]);
    eb[0] = 0;
    if (argc) *argc = g_guest_argc;
    if (argv) *argv = (char**)av;
    if (env) *env = (char**)eb;
    c->eax = 0;
}
static void hle_exit(CPU* c) { port_note("guest called exit(%d)", (int)ARG(0)); port_fatal("exit(%d)", (int)ARG(0)); }
static void hle__exit(CPU* c) { port_note("guest called _exit(%d)", (int)ARG(0)); port_fatal("_exit(%d)", (int)ARG(0)); }
static void hle__cexit(CPU* c) { (void)c; port_note("_cexit"); }
static void hle__amsg_exit(CPU* c) { port_fatal("_amsg_exit(%d)", (int)ARG(0)); }
static void hle__XcptFilter(CPU* c) { c->eax = 0; }
static void hle__crt_debugger_hook(CPU* c) { (void)c; }
static void hle__invoke_watson(CPU* c) { port_fatal("_invoke_watson (CRT fatal error)"); }
static void hle__purecall(CPU* c) { (void)c; port_fatal("pure virtual call"); }
static void hle__wassert(CPU* c) {
    port_log("ASSERT FAILED: %ls:%ls (%ls)", (wchar_t*)(uintptr_t)ARG(0), (wchar_t*)(uintptr_t)ARG(2), (wchar_t*)(uintptr_t)ARG(1));
    port_fatal("_wassert");
}
static void hle__lock(CPU* c) { (void)c; }
static void hle__unlock(CPU* c) { (void)c; }
static void hle__decode_pointer(CPU* c) { c->eax = ARG(0); }
static void hle__encode_pointer(CPU* c) { c->eax = ARG(0); }
static void hle__onexit(CPU* c) { c->eax = ARG(0); }
static void hle___dllonexit(CPU* c) { c->eax = ARG(0); }
static void hle__controlfp_s(CPU* c) {
    uint32_t cur = ARG(0), nv = ARG(1), mask = ARG(2);
    if (nv) c->fcw = (uint16_t)((c->fcw & ~mask) | (nv & mask));
    if (cur) *(uint32_t*)(uintptr_t)cur = c->fcw;
    c->eax = 0;
}
static void hle__configthreadlocale(CPU* c) { c->eax = 0; }
static void hle__setusermatherr(CPU* c) { (void)c; }
static void hle__adjust_fdiv(CPU* c) { (void)c; }
static void hle___set_app_type(CPU* c) { (void)c; }
static void hle__ismbblead(CPU* c) { c->eax = ((ARG(0) & 0x80) != 0); }
static void hle__except_handler4_common(CPU* c) { c->eax = 1; }
static void hle___CxxFrameHandler3(CPU* c) { port_log("__CxxFrameHandler3 (unwind) — returning continue-search"); c->eax = 1; }
static void hle__CxxThrowException(CPU* c) {
    port_log("C++ exception thrown: object %08x, throw info %08x", ARG(0), ARG(1));
    port_fatal("_CxxThrowException");
}
static void hle_terminate(CPU* c) { (void)c; port_fatal("std::terminate called"); }
static void hle_type_info_dtor(CPU* c) { (void)c; }
static void hle__beginthreadex(CPU* c) {
    port_note("_beginthreadex(start=%08x, arg=%08x)", ARG(2), ARG(3));
    c->eax = 1;   /* a thread handle that CloseHandle can forget about */
}

static uint32_t g_fmode = 0, g_commode = 0;
static char* g_acmdln;
static void hle__p__fmode(CPU* c) { rt_oob_allow((uint32_t)(uintptr_t)&g_fmode, 4); c->eax = (uint32_t)(uintptr_t)&g_fmode; }
static void hle__p__commode(CPU* c) { rt_oob_allow((uint32_t)(uintptr_t)&g_commode, 4); c->eax = (uint32_t)(uintptr_t)&g_commode; }

/* ---- MSVCP90: std::string ---- */

static void hle_s_ctor(CPU* c) { ms_init(this_ptr(c)); c->eax = this_ptr(c); }
static void hle_s_ctor_cstr(CPU* c) { uint32_t p = this_ptr(c), src = ARG(0);
    if (MS_BAD_THIS(p)) { c->eax = src; return; }
    /* The caller sometimes hands over a value that is not a guest pointer at all. Dereferencing it takes the process
       down inside strcpy, which says nothing about where the value came from; an empty string keeps the object valid
       and lets the run reach the next real failure. */
    if (src && (src < 0x1000u || src >= GUEST_WINDOW_END)) {
        static int nc_; if (nc_++ < 8) port_log("CTOR-CSTR bad src=%08x (from %08x)", src, H32(c->esp));
        ms_init(p); c->eax = p; return;
    }
    ms_init(p); ms_set(p, GSTR(src)); c->eax = p; }
static void hle_s_ctor_cstr_n(CPU* c) { uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; } ms_init(p); ms_assign(p, GSTR(ARG(0)), ARG(1)); c->eax = p; }
static void hle_s_ctor_n_ch(CPU* c) { uint32_t n = ARG(0); uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; } ms_init(p); ms_reserve(p, n); char* d = ms_data(p); memset(d, (int)ARG(1), n); d[n] = 0; ((MsStr*)(uintptr_t)p)->size = n; c->eax = p; }
static void hle_s_ctor_copy(CPU* c) {
    uint32_t o = ARG(0), p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    if (o < 0x10000 && getenv("BFH_DBG_STR"))       /* ungated, a guest loop on a bad src wrote 3 M lines / 30 s */
        port_note("CTOR_COPY this=%08x src=%08x edx=%08x esp=%08x ebp=%08x ret=%08x", p, o, c->edx, c->esp, c->ebp, H32(c->esp));
    if (p >= 0x04198d00u && p < 0x04198d40u)
        port_log("CTOR-IN-CONSOLE this=%08x src=%08x ret=%08x", p, o, H32(c->esp));
    ms_check(o, "ctor_copy");
    ms_init(p);
    if (o >= GUEST_BASE && o + 0x1c < GUEST_WINDOW_END)
        ms_assign(p, ms_rd(o), ms_len(o));
    c->eax = p;
}
static void hle_s_ctor_sub(CPU* c) {
    uint32_t o = ARG(0), p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    ms_init(p);
    uint32_t sz = ((MsStr*)(uintptr_t)o)->size;
    uint32_t off = ARG(1), n = ARG(2);
    if (off > sz) off = sz;
    if (n == (uint32_t)-1 || off + n > sz) n = sz - off;
    ms_assign(p, ms_data(o) + off, n);
    c->eax = p;
}
static void hle_s_dtor(CPU* c) {
    /* A destructor invoked on an object whose capacity field is not a capacity means the client called it with the
       wrong `this`. Naming the guest return address says which call site chose it - the same way the EBX invariant
       named the console clobber. */
    uint32_t p = this_ptr(c);
    if (!MS_BAD_THIS(p)) {
        MsStr* s_ = (MsStr*)(uintptr_t)p;
        if (s_->res > 0x01000000u)
            port_log("DTOR-BADOBJ obj=%08x res=%08x size=%08x caller=%08x", p, s_->res, s_->size, H32(c->esp));
    }
    ms_free_buf(p); ms_init(p);
}
static void hle_s_assign_copy(CPU* c) {
    uint32_t o = ARG(0), p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    if (o == p) return;
    uint32_t n = ((MsStr*)(uintptr_t)o)->size;
    char* tmp = malloc(n + 1);
    memcpy(tmp, ms_data(o), n); tmp[n] = 0;
    ms_assign(p, tmp, n);
    free(tmp);
    c->eax = p;
}
static void hle_s_assign_cstr(CPU* c) { g_str_caller = H32(c->esp); ms_set(this_ptr(c), GSTR(ARG(0))); c->eax = this_ptr(c); }
static void hle_s_assign_cstr_n(CPU* c) { ms_assign(this_ptr(c), GSTR(ARG(0)), ARG(1)); c->eax = this_ptr(c); }
static void hle_s_append_ch(CPU* c) {
    uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    char ch = (char)ARG(0);
    ms_append_bytes(p, &ch, 1);
    c->eax = p;
}
static void hle_s_append_cstr(CPU* c) { uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; } const char* z = GSTR(ARG(0)); ms_append_bytes(p, z, (uint32_t)strlen(z)); c->eax = p; }
static void hle_s_append(CPU* c) {
    uint32_t p = this_ptr(c), o = ARG(0);
    uint32_t n = ((MsStr*)(uintptr_t)o)->size;
    char* tmp = malloc(n + 1);
    memcpy(tmp, ms_data(o), n); tmp[n] = 0;
    uint32_t cur = ((MsStr*)(uintptr_t)p)->size;
    ms_reserve(p, cur + n);
    memcpy(ms_data(p) + cur, tmp, n);
    ((MsStr*)(uintptr_t)p)->size = cur + n;
    ms_data(p)[cur + n] = 0;
    free(tmp);
    c->eax = p;
}
static void hle_s_append_pbd(CPU* c) {
    uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    ms_append_bytes(p, (void*)(uintptr_t)ARG(0), ARG(1));
    c->eax = p;
}
static void hle_s_append_id(CPU* c) {
    uint32_t p = this_ptr(c), n = ARG(0), ch = ARG(1);
    uint32_t cur = ((MsStr*)(uintptr_t)p)->size;
    { static int n_; if (n_++ < 12) port_log("APPEND_ID p=%08x n=%u ch=%02x cur=%u", p, n, ch & 0xFFu, cur); }
    ms_reserve(p, cur + n);
    memset(ms_data(p) + cur, (int)ch, n);
    ((MsStr*)(uintptr_t)p)->size = cur + n;
    ms_data(p)[cur + n] = 0;
    c->eax = p;
}
static void hle_s_push_back(CPU* c) {
    uint32_t p = this_ptr(c), cur = ((MsStr*)(uintptr_t)p)->size;
    ms_reserve(p, cur + 1);
    ms_data(p)[cur] = (char)ARG(0);
    ms_data(p)[cur + 1] = 0;
    ((MsStr*)(uintptr_t)p)->size = cur + 1;
}
static void hle_s_resize(CPU* c) {
    uint32_t p = this_ptr(c), n = ARG(0), cur = ((MsStr*)(uintptr_t)p)->size;
    if (n > cur) { ms_reserve(p, n); memset(ms_data(p) + cur, 0, n - cur); }
    ((MsStr*)(uintptr_t)p)->size = n;
    ms_data(p)[n] = 0;
}
static void hle_s_reserve(CPU* c) { ms_reserve(this_ptr(c), ARG(0)); }
static void hle_s_clear(CPU* c) { uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; } ((MsStr*)(uintptr_t)p)->size = 0; ms_data(p)[0] = 0; }
static void hle_s_c_str(CPU* c) { c->eax = (uint32_t)(uintptr_t)ms_data(this_ptr(c)); }
static void hle_s_size(CPU* c) { c->eax = ((MsStr*)(uintptr_t)this_ptr(c))->size; }
static void hle_s_empty(CPU* c) { c->eax = ((MsStr*)(uintptr_t)this_ptr(c))->size == 0; }
static void hle_s_capacity(CPU* c) { c->eax = ((MsStr*)(uintptr_t)this_ptr(c))->res; }
static void hle_s_at(CPU* c) { c->eax = (uint32_t)(uintptr_t)(ms_data(this_ptr(c)) + ARG(0)); }
static void hle_s_operator_idx(CPU* c) { c->eax = (uint32_t)(uintptr_t)(ms_data(this_ptr(c)) + ARG(0)); }
static void hle_s_find_cstr(CPU* c) {
    uint32_t p = this_ptr(c), pos = ARG(1);
    if (!p || !ARG(0)) { c->eax = (uint32_t)-1; return; }   /* null object or needle: npos, never a dereference */
    char* d = ms_data(p); uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    if (pos > sz) { c->eax = (uint32_t)-1; return; }
    char* r = strstr(d + pos, GSTR(ARG(0)));
    c->eax = r ? (uint32_t)(r - d) : (uint32_t)-1;
}
static void hle_s_find_cstr_n(CPU* c) {
    /* No `static` here: in this build the function-local statics in this translation unit are not zero-initialised -
       the counter came up holding "gam " (0x20616d67), so any `if (n_++ < N)` gate silently never fired and every
       diagnostic placed behind one looked like dead code. Gate on the environment instead. */
    { extern char* getenv(const char*); if (getenv("BFH_DBG_FIND")) {
        char pb[16] = {0}; uint32_t pt = ARG(0);
        for (uint32_t i = 0; i < ARG(2) && i < 15u; i++) { unsigned char ch = (unsigned char)H8(pt + i); pb[i] = (ch >= 32 ? (char)ch : '.'); }
        char hb[120] = {0}; uint32_t hs = this_ptr(c);
        { const char* hd = ms_rd(hs); for (int i = 0; i < 110 && hd[i]; i++) hb[i] = (char)((uint8_t)hd[i] >= 32u ? hd[i] : '.'); }
        fprintf(stderr, "FIND '%s' in '%s' pos=%u len=%u\n", pb, hb, ARG(1), ARG(2));
        fflush(stderr); } }
    uint32_t p = this_ptr(c), pos = ARG(1), n = ARG(2);
    char* d; uint32_t sz;
    /* port_log output from this handler never reached the file even though gdb proves the function runs. Write with
       fprintf and flush explicitly: if these lines appear, the anomaly is in vlog; if they do not, the calls in the
       trace are landing somewhere else entirely. */
    { static int q_; if (q_++ < 3) {
        char pb[16] = {0}; uint32_t pat = ARG(0);
        for (uint32_t i = 0; i < n && i < 15u; i++) { unsigned char ch = (unsigned char)H8(pat + i); pb[i] = (ch >= 32 ? (char)ch : '.'); }
        fprintf(stderr, "FIND-DIRECT pat=%08x len=%u '%s' hay=%08x pos=%u\n", pat, n, pb, p, pos);
        fflush(stderr);
    } }
    /* 1.8M calls in 40 s land here: a search that never matches. Showing pattern and haystack together separates
       "the data is wrong" from "the search is wrong". */
    { static int q_; if (q_++ < 6) { char pb[16] = {0}, hb[64] = {0};
        uint32_t pat = ARG(0);
        for (uint32_t i = 0; i < n && i < 15u; i++) pb[i] = (char)(H8(pat + i) >= 32u ? H8(pat + i) : '.');
        if (p) { const char* hd = ms_rd(p); for (int i = 0; i < 60 && hd[i]; i++) hb[i] = (char)((uint8_t)hd[i] >= 32u ? hd[i] : '.'); }
        port_log("FIND pat=%08x.len=%u '%s' | hay=%08x '%s' pos=%u", pat, n, pb, p, hb, pos); } }
    if (!p) { c->eax = (uint32_t)-1; return; }
    d = ms_data(p); sz = ((MsStr*)(uintptr_t)p)->size;
    const char* needle;
    c->eax = (uint32_t)-1;
    if (!ARG(0) || pos > sz) return;
    needle = GSTR(ARG(0));
    for (uint32_t i = pos; i + n <= sz; i++) if (!memcmp(d + i, needle, n)) { c->eax = i; return; }
}
static void hle_s_find_str(CPU* c) {
    uint32_t p = this_ptr(c), o = ARG(0), pos = ARG(1);
    char* d = ms_data(p); uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    char* nd = ms_data(o); uint32_t n = ((MsStr*)(uintptr_t)o)->size;
    c->eax = (uint32_t)-1;
    if (pos > sz) return;
    for (uint32_t i = pos; i + n <= sz; i++) if (!memcmp(d + i, nd, n)) { c->eax = i; return; }
}
static void hle_s_rfind_cstr(CPU* c) {
    uint32_t p = this_ptr(c), pos = ARG(1);
    char* d = ms_data(p); uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    const char* nd = GSTR(ARG(0));
    uint32_t n = (uint32_t)strlen(nd);
    if (pos > sz) pos = sz;
    if (n > sz) { c->eax = (uint32_t)-1; return; }
    for (int64_t i = (int64_t)pos; i >= 0; i--) if (i + n <= sz && !memcmp(d + i, nd, n)) { c->eax = (uint32_t)i; return; }
    c->eax = (uint32_t)-1;
}
static void hle_s_rfind_str(CPU* c) {
    uint32_t p = this_ptr(c), o = ARG(0), pos = ARG(1);
    char* d = ms_data(p); uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    char* nd = ms_data(o); uint32_t n = ((MsStr*)(uintptr_t)o)->size;
    if (pos > sz) pos = sz;
    if (n > sz) { c->eax = (uint32_t)-1; return; }
    for (int64_t i = (int64_t)pos; i >= 0; i--) if (i + n <= sz && !memcmp(d + i, nd, n)) { c->eax = (uint32_t)i; return; }
    c->eax = (uint32_t)-1;
}
static void hle_s_find_first_of_cstr(CPU* c) {
    uint32_t p = this_ptr(c), pos = ARG(1), n = ARG(2);
    char* d = ms_data(p); uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    const char* set = GSTR(ARG(0));
    c->eax = (uint32_t)-1;
    for (uint32_t i = pos; i < sz && (n == (uint32_t)-1 || i < pos + n); i++)
        for (const char* s = set; *s; s++) if (d[i] == *s) { c->eax = i; return; }
}
static void hle_s_find_first_of_str(CPU* c) {
    uint32_t p = this_ptr(c), o = ARG(0), pos = ARG(1);
    char* d = ms_data(p); uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    char* set = ms_data(o); uint32_t sn = ((MsStr*)(uintptr_t)o)->size;
    c->eax = (uint32_t)-1;
    for (uint32_t i = pos; i < sz; i++)
        for (uint32_t k = 0; k < sn; k++) if (d[i] == set[k]) { c->eax = i; return; }
}
static void hle_s_find_first_not_of_cstr(CPU* c) {
    uint32_t p = this_ptr(c), pos = ARG(1), n = ARG(2);
    char* d = ms_data(p); uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    const char* set = GSTR(ARG(0));
    c->eax = (uint32_t)-1;
    for (uint32_t i = pos; i < sz && (n == (uint32_t)-1 || i < pos + n); i++) {
        int found = 0;
        for (const char* s = set; *s; s++) if (d[i] == *s) { found = 1; break; }
        if (!found) { c->eax = i; return; }
    }
}
static void hle_s_find_last_of_str(CPU* c) {
    uint32_t p = this_ptr(c), o = ARG(0), pos = ARG(1);
    char* d = ms_data(p); uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    char* set = ms_data(o); uint32_t sn = ((MsStr*)(uintptr_t)o)->size;
    if (pos > sz) pos = sz;
    c->eax = (uint32_t)-1;
    for (int64_t i = (int64_t)pos; i >= 0; i--)
        for (uint32_t k = 0; k < sn; k++) if (d[i] == set[k]) { c->eax = (uint32_t)i; return; }
}
static void hle_s_compare(CPU* c) {
    uint32_t p = this_ptr(c), o = ARG(0);
    uint32_t a = ((MsStr*)(uintptr_t)p)->size, b = ((MsStr*)(uintptr_t)o)->size;
    uint32_t n = a < b ? a : b;
    int r = memcmp(ms_data(p), ms_data(o), n);
    c->eax = (uint32_t)(r ? r : (int)a - (int)b);
}
static void hle_s_compare_cstr(CPU* c) {
    uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    int r = strcmp(ms_data(p), GSTR(ARG(0)));
    c->eax = (uint32_t)r;
}
static void hle_s_compare_ii_pbd_i(CPU* c) {
    uint32_t p = this_ptr(c), off = ARG(0), n = ARG(1), src = ARG(2);
    uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    if (off > sz) off = sz;
    uint32_t av = sz - off; if (av > n) av = n;
    int r = memcmp(ms_data(p) + off, (void*)(uintptr_t)src, av);
    c->eax = (uint32_t)(r ? r : (int)av - (int)n);
}
/* int compare(size_type _Off, size_type _N0, const basic_string& _Right, size_type _Roff, size_type _Count) */
static void hle_s_compare_ii_str_ii(CPU* c) {
    uint32_t p = this_ptr(c), off = ARG(0), n = ARG(1), o = ARG(2), roff = ARG(3), rn = ARG(4);
    uint32_t psz = ((MsStr*)(uintptr_t)p)->size, osz = ((MsStr*)(uintptr_t)o)->size;
    if (off > psz) off = psz;
    if (roff > osz) roff = osz;
    uint32_t av = psz - off; if (av > n) av = n;
    uint32_t bv = osz - roff; if (bv > rn) bv = rn;
    uint32_t m = av < bv ? av : bv;
    int r = memcmp(ms_data(p) + off, ms_data(o) + roff, m);
    c->eax = (uint32_t)(r ? r : (int)av - (int)bv);
}
static void hle_s_substr(CPU* c) {
    uint32_t p = this_ptr(c), out = ARG(0), off = ARG(1), n = ARG(2);
    uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    if (off > sz) off = sz;
    if (n == (uint32_t)-1 || off + n > sz) n = sz - off;
    ms_init(out);
    ms_assign(out, ms_data(p) + off, n);
    c->eax = out;
}
static void hle_s_erase_ii(CPU* c) {
    uint32_t p = this_ptr(c), off = ARG(0), n = ARG(1);
    uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    if (off > sz) off = sz;
    if (n == (uint32_t)-1 || off + n > sz) n = sz - off;
    char* d = ms_data(p);
    memmove(d + off, d + off + n, sz - off - n);
    ((MsStr*)(uintptr_t)p)->size = sz - n;
    d[sz - n] = 0;
    c->eax = p;
}
static void hle_s_replace_ii_str(CPU* c) {
    uint32_t p = this_ptr(c), off = ARG(0), n = ARG(1), o = ARG(2);
    uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    if (off > sz) off = sz;
    if (n == (uint32_t)-1 || off + n > sz) n = sz - off;
    char* repl = malloc(((MsStr*)(uintptr_t)o)->size + 1);
    memcpy(repl, ms_data(o), ((MsStr*)(uintptr_t)o)->size); repl[((MsStr*)(uintptr_t)o)->size] = 0;
    uint32_t rn = (uint32_t)strlen(repl);
    char* tmp = malloc(sz + rn + 1);
    memcpy(tmp, ms_data(p), off);
    memcpy(tmp + off, repl, rn);
    memcpy(tmp + off + rn, ms_data(p) + off + n, sz - off - n);
    tmp[sz - n + rn] = 0;
    ms_assign(p, tmp, sz - n + rn);
    free(repl); free(tmp);
    c->eax = p;
}
static void hle_s_replace_ii_cstr(CPU* c) {
    uint32_t p = this_ptr(c), off = ARG(0), n = ARG(1), src = ARG(2);
    uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    if (off > sz) off = sz;
    if (n == (uint32_t)-1 || off + n > sz) n = sz - off;
    uint32_t rn = (uint32_t)strlen(GSTR(src));
    char* tmp = malloc(sz + rn + 1);
    memcpy(tmp, ms_data(p), off);
    memcpy(tmp + off, GSTR(src), rn);
    memcpy(tmp + off + rn, ms_data(p) + off + n, sz - off - n);
    tmp[sz - n + rn] = 0;
    ms_assign(p, tmp, sz - n + rn);
    free(tmp);
    c->eax = p;
}
static void hle_s_replace_ii_cstr_n(CPU* c) {
    uint32_t p = this_ptr(c), off = ARG(0), n = ARG(1), src = ARG(2), sl = ARG(3);
    uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    if (off > sz) off = sz;
    if (n == (uint32_t)-1 || off + n > sz) n = sz - off;
    char* tmp = malloc(sz + sl + 1);
    memcpy(tmp, ms_data(p), off);
    memcpy(tmp + off, (void*)(uintptr_t)src, sl);
    memcpy(tmp + off + sl, ms_data(p) + off + n, sz - off - n);
    tmp[sz - n + sl] = 0;
    ms_assign(p, tmp, sz - n + sl);
    free(tmp);
    c->eax = p;
}
static void hle_s_insert_istr(CPU* c) {
    uint32_t p = this_ptr(c), off = ARG(0), o = ARG(1);
    uint32_t sz = ((MsStr*)(uintptr_t)p)->size;
    if (off > sz) off = sz;
    uint32_t n = ((MsStr*)(uintptr_t)o)->size;
    char* tmp = malloc(sz + n + 1);
    memcpy(tmp, ms_data(p), off);
    memcpy(tmp + off, ms_data(o), n);
    memcpy(tmp + off + n, ms_data(p) + off, sz - off);
    tmp[sz + n] = 0;
    ms_assign(p, tmp, sz + n);
    free(tmp);
    c->eax = p;
}
static void hle_s_swap(CPU* c) {
    uint32_t a = this_ptr(c), b = ARG(0);
    MsStr ta, tb;
    memcpy(&ta, (void*)(uintptr_t)a, sizeof ta);
    memcpy(&tb, (void*)(uintptr_t)b, sizeof tb);
    memcpy((void*)(uintptr_t)a, &tb, sizeof tb);
    memcpy((void*)(uintptr_t)b, &ta, sizeof ta);
    c->eax = a;
}
/* _Tidy(bool _Built, size_type _Newsize), MSVC 2008: inline constructors call it with _Built == false on RAW storage
   to initialise it, so it must free nothing then. Freeing unconditionally released whatever stale pointer the stack
   slot held: FUN_0094f152 (wstring -> string, via 0x686942/0x686915) did that once per .desc string, freeing live
   heap blocks and zeroing header 042a7f90. With _Built and a heap buffer it keeps the first _Newsize chars inline. */
static void hle_s_Tidy(CPU* c) {
    uint32_t p = this_ptr(c), n = ARG(1);
    if (MS_BAD_THIS(p)) return;
    MsStr* s = (MsStr*)(uintptr_t)p;
    char keep[16];
    if (n > 15u) n = 15u;
    if ((ARG(0) & 0xFFu) && s->res >= 16u && s->res <= 0x01000000u) {
        uint32_t b = H32(p + MS_BUFOFF);
        if (MS_PTR_OK(b)) { memcpy(keep, (void*)(uintptr_t)b, n); memcpy((void*)(uintptr_t)(p + MS_BUFOFF), keep, n); guest_free(b); }
    }
    s->res = 15u; s->size = n; *(char*)(uintptr_t)(p + MS_BUFOFF + n) = 0;
}
static void hle_s_Xran(CPU* c) { (void)c; port_log("std::string out_of_range"); port_fatal("std::string::_Xran"); }
static void hle__Xran(CPU* c) { (void)c; port_fatal("std::_Xran"); }
static void hle_alloc_alloc(CPU* c) { c->eax = guest_alloc(ARG(0), 16); }
/* std::allocator<wchar_t>::allocate(n): n ELEMENTS, not n bytes. Sharing the char implementation here handed back a
 * block half the needed size, and the wstring that filled it walked into the next heap block header. */
static void hle_alloc_alloc_w(CPU* c) { c->eax = guest_alloc(ARG(0) * 2u, 16); }
static void hle_alloc_dealloc(CPU* c) { if (ARG(0)) guest_free(ARG(0)); }
static void hle_alloc_construct(CPU* c) { *(uint16_t*)(uintptr_t)ARG(0) = (uint16_t)ARG(1); }
static void hle_alloc_destroy(CPU* c) { (void)c; }

/* ---- std::wstring, MSVC 2008 layout (28 bytes, frozen): characters inline at +4 (8 wchar_t) or a heap pointer there,
   _Mysize at +0x14 and _Myres at +0x18 counted in CHARACTERS, heap iff _Myres >= 8. These fields are guest ABI: the
   client's inline code reads them itself (FUN_00859b0a hands _Mysize to WideCharToMultiByte as cchWideChar, inline
   dtors free when _Myres >= 8). Storing byte counts here doubled every length the game read and made 4..7-char
   strings look heap-backed. All wide handlers go through these helpers; none uses the narrow ms_* sizing. */
#define WS_SSO   8u
#define WS_BAD(p) (MS_BAD_THIS(p) || ((MsStr*)(uintptr_t)(p))->res > 0x00800000u)   /* never a wstring: leave it */
static uint16_t ws_scratch[8];
static uint32_t wz_len(uint32_t src) { uint32_t n = 0; if (!MS_PTR_OK(src)) return 0; while (GWSTR(src)[n]) n++; return n; }
static void ws_init(uint32_t p) {
    if (MS_BAD_THIS(p)) return;
    MsStr* s = (MsStr*)(uintptr_t)p; s->size = 0; s->res = WS_SSO - 1; *(uint16_t*)(uintptr_t)(p + MS_BUFOFF) = 0; }
static uint16_t* ws_data(uint32_t p) {
    if (WS_BAD(p)) { ws_scratch[0] = 0; return ws_scratch; }
    if (((MsStr*)(uintptr_t)p)->res < WS_SSO) return (uint16_t*)(uintptr_t)(p + MS_BUFOFF);
    uint32_t b = H32(p + MS_BUFOFF);
    if (!MS_PTR_OK(b)) { ws_scratch[0] = 0; return ws_scratch; }
    return (uint16_t*)(uintptr_t)b;
}
static uint32_t ws_len(uint32_t p) {
    if (WS_BAD(p)) return 0;
    MsStr* s = (MsStr*)(uintptr_t)p; return s->size <= s->res ? s->size : s->res; }
static void ws_free(uint32_t p) {
    if (WS_BAD(p) || ((MsStr*)(uintptr_t)p)->res < WS_SSO) return;
    uint32_t b = H32(p + MS_BUFOFF);
    if (MS_PTR_OK(b)) guest_free(b);
}
static void ws_reserve(uint32_t p, uint32_t n) {              /* room for n chars (+ terminator), contents kept */
    if (MS_BAD_THIS(p)) return;
    if (WS_BAD(p)) ws_init(p);
    MsStr* s = (MsStr*)(uintptr_t)p;
    if (n <= s->res) return;
    uint32_t keep = ws_len(p), nb = guest_alloc((n + 1u) * 2u, 16);
    memcpy((void*)(uintptr_t)nb, ws_data(p), keep * 2u);
    ((uint16_t*)(uintptr_t)nb)[keep] = 0;
    ws_free(p);
    H32(p + MS_BUFOFF) = nb;
    s->res = n;
}
static void ws_setlen(uint32_t p, uint32_t n) { if (MS_BAD_THIS(p)) return; ws_data(p)[n] = 0; ((MsStr*)(uintptr_t)p)->size = n; }
/* Replace characters [off, off+cut) of p with src[0..n). src may alias p, so it is copied first. */
static void ws_splice(uint32_t p, uint32_t off, uint32_t cut, const uint16_t* src, uint32_t n) {
    if (MS_BAD_THIS(p)) return;
    if (WS_BAD(p)) ws_init(p);
    uint32_t len = ws_len(p);
    if (off > len) off = len;
    if (cut > len - off) cut = len - off;
    uint16_t* t = malloc((n ? n : 1u) * 2u);
    if (n) memcpy(t, src, n * 2u);
    uint32_t tail = len - off - cut, nl = len - cut + n;
    ws_reserve(p, nl);
    uint16_t* d = ws_data(p);
    memmove(d + off + n, d + off + cut, tail * 2u);
    if (n) memcpy(d + off, t, n * 2u);
    free(t);
    ws_setlen(p, nl);
}
static void ws_assign(uint32_t p, const uint16_t* src, uint32_t n) { ws_splice(p, 0, 0xFFFFFFFFu, src, n); }
static void ws_append(uint32_t p, const uint16_t* src, uint32_t n) { ws_splice(p, 0xFFFFFFFFu, 0, src, n); }

static void hle_ws_ctor(CPU* c) { ws_init(this_ptr(c)); c->eax = this_ptr(c); }
static void hle_ws_ctor_cstr(CPU* c) {
    uint32_t p = this_ptr(c), src = ARG(0);
    if (MS_BAD_THIS(p)) { c->eax = src; return; }
    ws_init(p); ws_assign(p, GWSTR(src), wz_len(src)); c->eax = p;
}
static void hle_ws_ctor_copy(CPU* c) {
    uint32_t o = ARG(0), p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    ws_init(p); ws_assign(p, ws_data(o), ws_len(o)); c->eax = p;
}
static void hle_ws_dtor(CPU* c) { ws_free(this_ptr(c)); ws_init(this_ptr(c)); }
static void hle_ws_assign_copy(CPU* c) {
    uint32_t o = ARG(0), p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    if (o != p) ws_assign(p, ws_data(o), ws_len(o));
    c->eax = p;
}
static void hle_ws_assign_pg(CPU* c) { uint32_t p = this_ptr(c); ws_assign(p, GWSTR(ARG(0)), wz_len(ARG(0))); c->eax = p; }
static void hle_ws_append_pg(CPU* c) { uint32_t p = this_ptr(c); ws_append(p, GWSTR(ARG(0)), wz_len(ARG(0))); c->eax = p; }
static void hle_ws_append_g(CPU* c) { uint32_t p = this_ptr(c); uint16_t ch = (uint16_t)ARG(0); ws_append(p, &ch, 1); c->eax = p; }
static void hle_ws_append_copy(CPU* c) { uint32_t p = this_ptr(c), o = ARG(0); ws_append(p, ws_data(o), ws_len(o)); c->eax = p; }
static void hle_ws_append_ws(CPU* c) { hle_ws_append_copy(c); }
/* append(size_type _Count, wchar_t _Ch) - the (count, character) overload, not (pointer, count). */
static void hle_ws_append_ig(CPU* c) {
    uint32_t p = this_ptr(c), n = ARG(0);
    if (n > 0x00100000u) n = 0;                       /* a count that large is garbage, not a request */
    uint16_t* t = malloc((n ? n : 1u) * 2u);
    for (uint32_t i = 0; i < n; i++) t[i] = (uint16_t)ARG(1);
    ws_append(p, t, n); free(t); c->eax = p;
}
static void hle_ws_clear(CPU* c) { uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; } if (WS_BAD(p)) ws_init(p); ws_setlen(p, 0); }
static void hle_ws_resize(CPU* c) {
    uint32_t p = this_ptr(c), n = ARG(0), cur = ws_len(p);
    if (MS_BAD_THIS(p)) return;
    if (n > cur) { ws_reserve(p, n); memset(ws_data(p) + cur, 0, (n - cur) * 2u); }
    ws_setlen(p, n);
}
static void hle_ws_reserve(CPU* c) { ws_reserve(this_ptr(c), ARG(0)); }
static void hle_ws_c_str(CPU* c) { c->eax = (uint32_t)(uintptr_t)ws_data(this_ptr(c)); }
static void hle_ws_size(CPU* c) { c->eax = ws_len(this_ptr(c)); }
static void hle_ws_substr(CPU* c) {
    uint32_t p = this_ptr(c), out = ARG(0), off = ARG(1), n = ARG(2), sz = ws_len(p);
    if (off > sz) off = sz;
    if (n > sz - off) n = sz - off;
    ws_init(out); ws_assign(out, ws_data(p) + off, n);   /* out is the caller's raw return slot */
    c->eax = out;
}
static uint32_t ws_find(uint32_t p, const uint16_t* pat, uint32_t n, uint32_t pos) {
    uint32_t sz = ws_len(p); const uint16_t* d = ws_data(p);
    if (pos > sz) return (uint32_t)-1;
    for (uint32_t i = pos; i + n <= sz; i++) if (!memcmp(d + i, pat, n * 2u)) return i;
    return (uint32_t)-1;
}
static uint32_t ws_rfind(uint32_t p, const uint16_t* pat, uint32_t n, uint32_t pos) {
    uint32_t sz = ws_len(p); const uint16_t* d = ws_data(p);
    if (n > sz) return (uint32_t)-1;
    if (pos > sz - n) pos = sz - n;
    for (int64_t i = (int64_t)pos; i >= 0; i--) if (!memcmp(d + i, pat, n * 2u)) return (uint32_t)i;
    return (uint32_t)-1;
}
static void hle_ws_find_pg(CPU* c) { c->eax = ws_find(this_ptr(c), GWSTR(ARG(0)), wz_len(ARG(0)), ARG(1)); }
static void hle_ws_find_g(CPU* c) { uint16_t ch = (uint16_t)ARG(0); c->eax = ws_find(this_ptr(c), &ch, 1, ARG(1)); }
static void hle_ws_find_str(CPU* c) { uint32_t o = ARG(0); c->eax = ws_find(this_ptr(c), ws_data(o), ws_len(o), ARG(1)); }
static void hle_ws_rfind_pg(CPU* c) { c->eax = ws_rfind(this_ptr(c), GWSTR(ARG(0)), wz_len(ARG(0)), ARG(1)); }
static void hle_ws_rfind_g(CPU* c) { uint16_t ch = (uint16_t)ARG(0); c->eax = ws_rfind(this_ptr(c), &ch, 1, ARG(1)); }
/* find_first_of(const wchar_t*, size_type pos): two arguments, no count. */
static void hle_ws_find_first_of_pg(CPU* c) {
    uint32_t p = this_ptr(c), pos = ARG(1), sz = ws_len(p), n = wz_len(ARG(0));
    const uint16_t* d = ws_data(p); const uint16_t* set = GWSTR(ARG(0));
    c->eax = (uint32_t)-1;
    for (uint32_t i = pos; i < sz; i++) for (uint32_t k = 0; k < n; k++) if (d[i] == set[k]) { c->eax = i; return; }
}
/* find_last_of(wchar_t ch, size_type pos): the character overload (export ...QBEIGI@Z). */
static void hle_ws_find_last_of_g(CPU* c) {
    uint16_t ch = (uint16_t)ARG(0);
    c->eax = ws_rfind(this_ptr(c), &ch, 1, ARG(1));
}
static int ws_cmp(const uint16_t* a, uint32_t an, const uint16_t* b, uint32_t bn) {
    uint32_t n = an < bn ? an : bn;
    for (uint32_t i = 0; i < n; i++) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return an < bn ? -1 : an > bn;
}
static void hle_ws_compare(CPU* c) {
    uint32_t p = this_ptr(c), o = ARG(0);
    c->eax = (uint32_t)ws_cmp(ws_data(p), ws_len(p), ws_data(o), ws_len(o));
}
static void hle_ws_erase_ii(CPU* c) { uint32_t p = this_ptr(c); ws_splice(p, ARG(0), ARG(1), 0, 0); c->eax = p; }
static void hle_ws_Tidy(CPU* c) {               /* same contract as hle_s_Tidy, with an 8-wchar_t inline buffer */
    uint32_t p = this_ptr(c), n = ARG(1);
    if (MS_BAD_THIS(p)) return;
    MsStr* s = (MsStr*)(uintptr_t)p;
    uint16_t keep[8];
    if (n > WS_SSO - 1u) n = WS_SSO - 1u;
    if ((ARG(0) & 0xFFu) && !WS_BAD(p) && s->res >= WS_SSO) {
        uint32_t b = H32(p + MS_BUFOFF);
        if (MS_PTR_OK(b)) { memcpy(keep, (void*)(uintptr_t)b, n * 2u); memcpy((void*)(uintptr_t)(p + MS_BUFOFF), keep, n * 2u); guest_free(b); }
    }
    s->res = WS_SSO - 1u; s->size = n; ((uint16_t*)(uintptr_t)(p + MS_BUFOFF))[n] = 0;
}

/* operator+ and comparisons */
/* The client carries TWO string shapes. std::basic_string (ours) keeps a zero at +0, its characters at +4 and the
   size at +0x14; the engine's own string keeps its characters at +0 and has no size in that slot. Treating the second
   shape as the first reads a bogus size and uses the characters themselves as a data pointer. Both readers below
   answer from whichever shape the object actually has, so a concatenation across the two types is well defined. */
/* A client-supplied char* is not guaranteed to be terminated inside mapped memory, and strlen has no way to stop:
   it walks into the hole between the image and the heap and faults. Bounding the scan to mapped addresses keeps the
   port alive on malformed input instead of dying inside the CRT. */
static uint32_t ms_cstr(uint32_t p) {
    uint32_t i = 0;
    if (!MS_PTR_OK(p)) return 0;
    while (i < 0x100000u) {
        if (!MS_PTR_OK(p + i)) break;
        if (!H8(p + i)) break;
        i++;
    }
    return i;
}
static int ms_foreign(uint32_t p) {
    uint32_t res, ptr;
    if (p < 0x1000u) return 0;
    res = H32(p + MS_RES_OFF);                                   /* capacity, not the size field */
    if (res < 16u) return 0;                                     /* SSO string: characters at MS_BUFOFF */
    ptr = H32(p + MS_BUFOFF);
    if (MS_PTR_OK(ptr)) return 0;                                /* heap std::string: a real guest buffer */
    return 1;                                                     /* neither shape: the characters are at +0 */
}
static const char* ms_rd(uint32_t p) {
    if (ms_foreign(p)) return (const char*)(uintptr_t)p;
    return ms_data(p);
}
static uint32_t ms_len(uint32_t p) {
    uint32_t n, r;
    if (p < 0x1000u) return 0;
    if (ms_foreign(p)) return ms_cstr(p);
    n = ((MsStr*)(uintptr_t)p)->size;
    r = ((MsStr*)(uintptr_t)p)->res;
    /* The length can never exceed what the object can hold. A size that does is a corrupt or stale field, and
       trusting it is what made a copy walk off the mapped region - so clamp to the real capacity instead. */
    if (r < 16u) return n <= r ? n : 15u;          /* SSO: at most 15 bytes live inside the object */
    if (r > 0x01000000u) return 0;                 /* capacity itself is garbage */
    return n <= r ? n : r;
}
/* operator+ returns a value into a caller slot that the compiler reuses for the left operand, so `out` can be the
   same object as a source. Assembling into a scratch block first is what makes that case correct, and committing it
   with ms_reserve reuses the destination's own buffer instead of abandoning it - which is where a per-iteration
   allocation used to leak. */
static void hle_s_concat_commit(CPU* c, uint32_t out, const char* parts[], const uint32_t lens[], int nparts) {
    uint32_t total = 0, at = 0, i, tmp;
    char* t;
    for (i = 0; i < (uint32_t)nparts; i++) total += lens[i];
    tmp = guest_alloc(total + 1, 8);
    if (!tmp) { c->eax = out; return; }
    t = (char*)(uintptr_t)tmp;
    for (i = 0; i < (uint32_t)nparts; i++) { if (lens[i]) memcpy(t + at, parts[i], lens[i]); at += lens[i]; }
    t[at] = 0;
    /* `out` is the caller's raw return slot (MSVCP90 constructs it fresh, like every ws_concat here). Reading it as a
       live string freed and wrote through a stale stack _Ptr: that zeroed heap header 0426edc0, freed a live list node
       and sent 0x4af573's walk into next==NULL (the CTOR_COPY src=8 spin). Parts are already in tmp, so aliasing is safe. */
    if (MS_BAD_THIS(out)) { guest_free(tmp); c->eax = out; return; }
    ms_init(out);
    ms_reserve(out, total);
    memcpy(ms_data(out), t, total + 1);
    ((MsStr*)(uintptr_t)out)->size = total;
    guest_free(tmp);
    c->eax = out;
}
static void hle_s_concat_cstr_str(CPU* c) {
    uint32_t out = ARG(0), o = ARG(2);
    const char* p1 = GSTR(ARG(1));
    uint32_t n1 = ms_cstr(ARG(1));
    const char* parts[2] = { p1, ms_rd(o) };
    uint32_t lens[2] = { n1, ms_len(o) };
    hle_s_concat_commit(c, out, parts, lens, 2);
}
static void hle_s_concat_str_str(CPU* c) {
    uint32_t out = ARG(0), a = ARG(1), b = ARG(2);
    const char* parts[2] = { ms_rd(a), ms_rd(b) };
    uint32_t lens[2] = { ms_len(a), ms_len(b) };
    hle_s_concat_commit(c, out, parts, lens, 2);
}
static void hle_s_concat_str_cstr(CPU* c) {
    uint32_t out = ARG(0), a = ARG(1);
    const char* p2;
    /* Log only the calls whose char* argument cannot be a guest pointer: that is the shape that used to fault, and
       logging every call would drown the trace. */
    if (ARG(2) && !MS_PTR_OK(ARG(2)))
        port_log("CC BADARG2 out=%08x a=%08x arg2=%08x esp=%08x ret=%08x", out, a, ARG(2), c->esp, H32(c->esp));
    p2 = GSTR(ARG(2));
    const char* parts[2] = { ms_rd(a), p2 };
    uint32_t lens[2] = { ms_len(a), ms_cstr(ARG(2)) };
    hle_s_concat_commit(c, out, parts, lens, 2);
}
static void hle_s_concat_str_ch(CPU* c) {
    uint32_t out = ARG(0), a = ARG(1);
    char one[2];
    const char* parts[2];
    uint32_t lens[2];
    one[0] = (char)ARG(2); one[1] = 0;
    parts[0] = ms_rd(a); lens[0] = ms_len(a);
    parts[1] = one;      lens[1] = 1;
    hle_s_concat_commit(c, out, parts, lens, 2);
}
static void hle_s_eq_str_cstr(CPU* c) { c->eax = strcmp(ms_data(ARG(0)), GSTR(ARG(1))) == 0; }
static void hle_s_ne_str_cstr(CPU* c) { c->eax = strcmp(ms_data(ARG(0)), GSTR(ARG(1))) != 0; }
static void hle_s_lt_str_cstr(CPU* c) { c->eax = strcmp(ms_data(ARG(0)), GSTR(ARG(1))) < 0; }
static void hle_s_eq_str_str(CPU* c) {
    uint32_t a = ARG(0), b = ARG(1);
    /* Both operands are dereferenced here before anything validates them. An operand that is not a guest pointer
       faults inside the call, the signal handler recovers, and the caller just sees a comparison that produced
       nothing - which a lookup loop reads as "not found" and keeps inserting. Treat a foreign operand as empty. */
    if (!MS_PTR_OK(a) || !MS_PTR_OK(b)) {
        static int q_; if (q_++ < 6) port_log("EQ-foreign a=%08x b=%08x", a, a);
        c->eax = (MS_PTR_OK(a) ? 1u : 0u) == (MS_PTR_OK(b) ? 1u : 0u);
        return;
    }
    uint32_t an = ((MsStr*)(uintptr_t)a)->size, bn = ((MsStr*)(uintptr_t)b)->size;
    c->eax = an == bn && !memcmp(ms_data(a), ms_data(b), an);
    { static int q_; if (q_++ < 4) fprintf(stderr, "STREQ a=%08x len=%u b=%08x len=%u -> %d\n", a, an, b, bn, (int)c->eax); }
}
static void hle_s_ne_str_str(CPU* c) { hle_s_eq_str_str(c); c->eax = !c->eax; }
static void hle_s_lt_str_str(CPU* c) {
    uint32_t a = ARG(0), b = ARG(1);
    uint32_t an = ((MsStr*)(uintptr_t)a)->size, bn = ((MsStr*)(uintptr_t)b)->size;
    uint32_t n = an < bn ? an : bn;
    int r = memcmp(ms_data(a), ms_data(b), n);
    c->eax = r < 0 || (r == 0 && an < bn);
}
static void hle_ws_eq_pg(CPU* c) {
    uint32_t p = ARG(0), q = ARG(1);
    c->eax = ws_cmp(ws_data(p), ws_len(p), GWSTR(q), wz_len(q)) == 0;
}
static void hle_ws_ne_pg(CPU* c) { hle_ws_eq_pg(c); c->eax = !c->eax; }
/* operator+ returns into the caller's raw slot `out`: assemble in a host buffer first (operands may alias out),
   then construct out fresh. */
static void ws_concat(CPU* c, uint32_t out, const uint16_t* a, uint32_t an, const uint16_t* b, uint32_t bn) {
    uint16_t* t = malloc((an + bn + 1u) * 2u);
    memcpy(t, a, an * 2u); memcpy(t + an, b, bn * 2u);
    if (!MS_BAD_THIS(out)) { ws_init(out); ws_assign(out, t, an + bn); }
    free(t);
    c->eax = out;
}
static void hle_ws_concat_str_str(CPU* c) {      /* (const wstring&, const wstring&) */
    uint32_t a = ARG(1), b = ARG(2);
    ws_concat(c, ARG(0), ws_data(a), ws_len(a), ws_data(b), ws_len(b));
}
static void hle_ws_concat_pg_str(CPU* c) {       /* (const wchar_t*, const wstring&) */
    uint32_t b = ARG(2);
    ws_concat(c, ARG(0), GWSTR(ARG(1)), wz_len(ARG(1)), ws_data(b), ws_len(b));
}
static void hle_ws_concat_str_pg(CPU* c) {       /* (const wstring&, const wchar_t*) */
    uint32_t a = ARG(1);
    ws_concat(c, ARG(0), ws_data(a), ws_len(a), GWSTR(ARG(2)), wz_len(ARG(2)));
}
static void hle_ws_concat_str_g(CPU* c) {        /* (const wstring&, wchar_t) */
    uint32_t a = ARG(1); uint16_t ch = (uint16_t)ARG(2);
    ws_concat(c, ARG(0), ws_data(a), ws_len(a), &ch, 1);
}
static void hle_ws_replace_ii_str(CPU* c) {
    uint32_t p = this_ptr(c), o = ARG(2);
    ws_splice(p, ARG(0), ARG(1), ws_data(o), ws_len(o));
    c->eax = p;
}
/* begin()/end() return a _String_const_iterator BY VALUE into the hidden first argument: {container, wchar_t*}. */
static void hle_ws_begin(CPU* c) {
    uint32_t dst = ARG(0), p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    if (dst) { H32(dst) = p; H32(dst + 4) = (uint32_t)(uintptr_t)ws_data(p); }
    c->eax = dst;
}
static void hle_ws_end(CPU* c) {
    uint32_t dst = ARG(0), p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    if (dst) { H32(dst) = p; H32(dst + 4) = (uint32_t)(uintptr_t)(ws_data(p) + ws_len(p)); }
    c->eax = dst;
}
static void hle_ws_push_back(CPU* c) { hle_ws_append_g(c); }

/* ---- std::stringstream ----
 *
 * MSVC9's stringstream is a deep iostream hierarchy that lives in MSVCP90.dll: basic_stringstream is a basic_iostream
 * plus a basic_stringbuf, and the formatting goes through num_put, all of it virtual and none of it in the client.
 * The client only ever reaches it through the imported members, so the host keeps its own state per live stream and
 * implements those members. The object itself stays the client's (it allocates it on its own stack or heap), so the
 * state is a table keyed by the object address, and a magic word written into the object marks it as a stream - that
 * is how the operator<< implementations below tell a stringstream from std::cout. */
#define STREAM_MAGIC 0x5354524du
#define STREAM_MAX   64
typedef struct {
    uint32_t base;
    uint32_t used;
    uint32_t mode;
    uint32_t len;
    uint32_t cap;
    uint32_t buf;       /* guest buffer holding the accumulated text */
    uint32_t pos;       /* read cursor: getline/operator>> consume from here */
} Stream;

static Stream streams[STREAM_MAX];

static Stream* stream_find(uint32_t p) {
    for (int i = 0; i < STREAM_MAX; i++)
        if (streams[i].used && p >= streams[i].base && p < streams[i].base + 0x200) return &streams[i];
    return 0;
}
static Stream* stream_open(uint32_t p, uint32_t mode) {
    Stream* s = stream_find(p);
    if (s) return s;
    for (int i = 0; i < STREAM_MAX; i++) {
        if (streams[i].used) continue;
        memset(&streams[i], 0, sizeof streams[i]);
        streams[i].used = 1;
        streams[i].base = p;
        streams[i].mode = mode;
        return &streams[i];
    }
    return 0;
}
static void stream_close(uint32_t p) {
    Stream* s = stream_find(p);
    if (!s) return;
    s->used = 0;
    H32(p + 4) = 0;
}
static void stream_put(Stream* s, const char* d, uint32_t n) {
    if (!n) return;
    if (s->len + n + 1 > s->cap) {
        uint32_t cap = s->cap ? s->cap : 256;
        while (cap < s->len + n + 1) cap *= 2;
        uint32_t nb = guest_alloc(cap, 16);
        if (s->buf) { memcpy((void*)(uintptr_t)nb, (void*)(uintptr_t)s->buf, s->len); guest_free(s->buf); }
        s->buf = nb;
        s->cap = cap;
    }
    memcpy((void*)(uintptr_t)(s->buf + s->len), d, n);
    s->len += n;
    GSTR(s->buf)[s->len] = 0;
}
/* Writes to whichever ostream this is: a live stringstream, or stdout for std::cout. */
/* Writes to the stream object p: a live stringstream, or stdout for std::cout. The stream is the member function's
   ECX, not the first stack argument - these operators are __thiscall members that return the stream, and mixing the
   two made `cout << a << b` return the value as if it were the stream, so the second << dereferenced it. */
static void hle_out_at(uint32_t p, const char* d, uint32_t n) {
    Stream* s = stream_find(p);
    if (s) stream_put(s, d, n);
    else fwrite(d, 1, n, stdout);
}
static void hle_out_raw(CPU* c, const char* d, uint32_t n) { hle_out_at(this_ptr(c), d, n); }

/* basic_ifstream<...>::basic_ifstream(const char* path, int mode, int prot) and the matching open(). The client's
   Python VM loads its .py modules through this stream type, and with no implementation the open silently failed and
   the VM dereferenced a null buffer. The whole file is loaded into the stream table here, so the shared operator>>
   and getline implementations can serve it exactly like a stringstream. */
static int ifstream_load(uint32_t p, const char* guest_path) {
    char host[1024];
    FILE* f;
    long n;
    Stream* s;
    uint32_t buf, cap;
    size_t got;
    if (!guest_path || !*guest_path) return 0;
    port_host_path(guest_path, host, sizeof host);
    f = fopen(host, "rb");
    if (!f) f = fopen(guest_path, "rb");
    if (!f) { port_log("IFSTREAM cannot open '%s' (host '%s')", guest_path, host); return 0; }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return 0; }
    n = ftell(f);
    if (n < 0) { fclose(f); return 0; }
    rewind(f);
    s = stream_open(p, 1);
    if (!s) { fclose(f); return 0; }
    cap = (uint32_t)n + 1;
    buf = guest_alloc(cap, 16);
    if (!buf) { fclose(f); return 0; }
    got = fread((void*)(uintptr_t)buf, 1, (size_t)n, f);
    fclose(f);
    GSTR(buf)[got] = 0;
    if (s->buf) guest_free(s->buf);
    s->buf = buf;
    s->cap = cap;
    s->len = (uint32_t)got;
    s->pos = 0;
    H32(p) = STREAM_MAGIC;          /* marks the object so the operator implementations recognise the stream */
    port_log("IFSTREAM opened '%s' (%u bytes)", guest_path, (unsigned)got);
    return 1;
}
static void hle_ifstream_ctor_pc(CPU* c) {
    uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    ifstream_load(p, GSTR(ARG(0)));
    c->eax = p;
}
static void hle_ifstream_open_pc(CPU* c) {
    uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    ifstream_load(p, GSTR(ARG(0)));
    c->eax = p;
}
/* istream& operator>>(istream&, char&) - one raw character, no whitespace skipping, as the standard specifies. */
static void hle_istream_extract_char(CPU* c) {
    uint32_t is = ARG(0), out = ARG(1);
    Stream* s = stream_find(is);
    if (s && s->pos < s->len) {
        if (out) GSTR(out)[0] = GSTR(s->buf)[s->pos];
        s->pos++;
    }
    c->eax = is;
}
/* istream& operator>>(istream&, basic_string<char>&) - skipped leading whitespace then one token, replacing the
   destination's contents (the standard's behaviour; appending was the classic mistake here). */
static void hle_istream_extract_str(CPU* c) {
    uint32_t is = ARG(0), o = ARG(1);
    Stream* s = stream_find(is);
    { static int x_; if (x_++ < 6) { char tb_[24]; int q_; uint32_t st_ = s ? s->pos : 0u;
        for (q_ = 0; q_ < 22; q_++) { uint8_t ch_ = (s && st_ + (uint32_t)q_ < s->len) ? H8(s->buf + st_ + (uint32_t)q_) : 0; tb_[q_] = (ch_ >= 32 && ch_ < 127) ? (char)ch_ : '.'; }
        tb_[22] = 0; port_log("XSTR is=%08x out=%08x known=%d pos=%u len=%u next='%s'", is, o, s != 0, s ? s->pos : 0u, s ? s->len : 0u, tb_); } }
    const char* b;
    uint32_t start, n;
    if (!s || !o) { c->eax = is; return; }
    b = (const char*)(uintptr_t)s->buf;
    while (s->pos < s->len && isspace((unsigned char)b[s->pos])) s->pos++;
    start = s->pos;
    while (s->pos < s->len && !isspace((unsigned char)b[s->pos])) s->pos++;
    n = s->pos - start;
    ms_reserve(o, n);
    if (n) memcpy(ms_data(o), b + start, n);
    ((MsStr*)(uintptr_t)o)->size = n;
    ms_data(o)[n] = 0;
    c->eax = is;
}
/* The stream object starts with a vbptr, not a vfptr: the client reads [obj] to get a virtual-base table and then
   uses vbtable[1] (+4) as the byte offset from the object to its virtual base basic_ios. It never calls through
   that table - it only computes addresses with it - so two dwords are enough, but they must exist and be readable
   or the first `while (!ss.eof())` dereferences null. ios_base::_Mystate then sits at basic_ios+8, i.e. obj+0x18. */
static uint32_t stream_vbtable(uint32_t to_ios) {
    static uint32_t vt;
    if (!vt) {
        vt = guest_alloc(16, 16);
        H32(vt) = 0;
        H32(vt + 4) = 0x10;      /* the istringstream/basic_ios case; the stringstream second subobject uses 0x08 */
    }
    if (to_ios != 0x10) { H32(vt + 4) = to_ios; }
    { static int once; if (!once++) port_log("STREAM-VBTABLE at %08x", vt); }
    return vt;
}
/* The stream object also carries, at +8, a pointer to its stringbuf-facing sub-object. The client reads that field
   and uses it as a real object (`mov ecx,[esi+8]` then `mov ecx,[edi]`), so leaving it zero makes it dereference 0
   and -1 on the paths that store a sentinel there. A small zeroed block whose first field is a valid empty string
   keeps those reads total. */
static uint32_t stream_subobj(void) {
    static uint32_t sub;
    if (!sub) {
        sub = guest_alloc(0x40, 16);
        memset((void*)(uintptr_t)sub, 0, 0x40);
        ms_init(sub);
    }
    return sub;
}
static void hle_ss_ctor(CPU* c) {
    uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    /* See hle_ss_ctor_str: the guest object must look like a real basic_stringstream to its own inline code. */
    stream_open(p, ARG(0));
    port_log("STREAM-CTOR ss p=%08x mode=%08x", p, ARG(0));
    H32(p) = stream_vbtable(0x10);
    H32(p + 8) = stream_subobj();
    H32(p + 0x18) = 0;                 /* fake ios_base::_Mystate = goodbit */
    c->eax = p;
}
/* basic_stringstream(const basic_string& _Str, int _Mode) and its istringstream sibling: start from the text. */
static void ss_ctor_common(CPU* c, const char* data, uint32_t nbytes) {
    uint32_t p = this_ptr(c), src = ARG(0);
    Stream* s = stream_open(p, ARG(1));
    if (!s) return;
    H32(p) = stream_vbtable(0x10);
    H32(p + 8) = stream_subobj();
    H32(p + 0x18) = 0;                 /* fake ios_base::_Mystate, so eof()/fail() answer without a vtable */
    if (src) stream_put(s, data, nbytes);
    port_log("STREAM-CTOR str p=%08x mode=%08x filled=%u src=%08x ret=%08x",
             p, ARG(1), s->len, src, H32(c->esp));
    c->eax = p;
}
static void hle_ss_ctor_str(CPU* c) {
    uint32_t src = ARG(0);
    ss_ctor_common(c, src ? ms_data(src) : "", src ? ((MsStr*)(uintptr_t)src)->size : 0);
}
static void hle_wss_ctor_str(CPU* c) {           /* basic_stringstream<wchar_t>(const wstring&): bytes = 2 * chars */
    uint32_t src = ARG(0);
    ss_ctor_common(c, (const char*)ws_data(src), ws_len(src) * 2u);
}
static void hle_ss_dtor(CPU* c) { stream_close(this_ptr(c)); }
/* basic_string::str() const: MSVC returns the string through a hidden pointer, which is the first stack argument. */
static void hle_ss_str_get(CPU* c) {
    Stream* s = stream_find(this_ptr(c));
    uint32_t out = ARG(0);
    ms_init(out);
    if (s && s->len) ms_assign(out, GSTR(s->buf), s->len);
    c->eax = out;
}
/* basic_stringstream::str(const basic_string&): replace the contents. */
static void hle_ss_str_set(CPU* c) {
    Stream* s = stream_find(this_ptr(c));
    uint32_t src = ARG(0);
    if (!s || !src) return;
    s->len = 0;
    stream_put(s, ms_data(src), ((MsStr*)(uintptr_t)src)->size);
}

/* ostream: std::cout prints to stdout and a std::stringstream accumulates in its own buffer. Both arrive here as
   `this` plus the value, so the routing is decided by whether the object is a live stream. */
static uint8_t g_cout_obj[64];
static uint8_t g_cin_obj[64];
static void hle_cout_flush(CPU* c) { fflush(stdout); c->eax = ARG(0); }
static void hle_cout_endl(CPU* c) { hle_out_raw(c, "\n", 1); c->eax = this_ptr(c); }
static void hle_cout_putc(CPU* c) { char ch = (char)ARG(0); hle_out_raw(c, &ch, 1); c->eax = this_ptr(c); }
static void hle_cout_puts(CPU* c) { const char* s = GSTR(ARG(0)); hle_out_raw(c, s, (uint32_t)strlen(s)); c->eax = this_ptr(c); }
/* operator<<(basic_ostream<char>&, const basic_string<char>&): a free cdecl function, stream in ARG(0). As a soft stub it
   returned 0 and dropped the text, so the engine's fatal message reached MessageBox as a bare "232". */
static void hle_os_put_string(CPU* c) { uint32_t os = ARG(0), s = ARG(1); hle_out_at(os, ms_rd(s), ms_len(s)); c->eax = os; }
static void hle_cout_putstr(CPU* c) { uint32_t s = ARG(0); hle_out_raw(c, ms_data(s), ((MsStr*)(uintptr_t)s)->size); c->eax = this_ptr(c); }
static void hle_cout_putint(CPU* c) { char b[32]; int n = snprintf(b, sizeof b, "%d", (int)ARG(0)); hle_out_raw(c, b, (uint32_t)n); c->eax = this_ptr(c); }
static void hle_cout_putuint(CPU* c) { char b[32]; int n = snprintf(b, sizeof b, "%u", ARG(0)); hle_out_raw(c, b, (uint32_t)n); c->eax = this_ptr(c); }
static void hle_cout_putlonglong(CPU* c) {
    int64_t v = (int64_t)(((uint64_t)ARG(0) << 32) | ARG(0));
    char b[32]; int n = snprintf(b, sizeof b, "%lld", (long long)v);
    hle_out_raw(c, b, (uint32_t)n); c->eax = this_ptr(c);
}
static void hle_cout_putdouble(CPU* c) {
    double v; memcpy(&v, (void*)(uintptr_t)(c->esp + 4), 8);
    char b[64]; int n = snprintf(b, sizeof b, "%g", v);
    hle_out_raw(c, b, (uint32_t)n); c->eax = this_ptr(c);
}
static void hle_cout_putfloat(CPU* c) {
    float v; memcpy(&v, (void*)(uintptr_t)(c->esp + 4), 4);
    char b[64]; int n = snprintf(b, sizeof b, "%g", (double)v);
    hle_out_raw(c, b, (uint32_t)n); c->eax = this_ptr(c);
}
static void hle_cout_putptr(CPU* c) { char b[32]; int n = snprintf(b, sizeof b, "%p", (void*)(uintptr_t)ARG(0)); hle_out_raw(c, b, (uint32_t)n); c->eax = this_ptr(c); }
static void hle_cout_putbool(CPU* c) { char b[8]; int n = snprintf(b, sizeof b, "%d", (int)ARG(0)); hle_out_raw(c, b, (uint32_t)n); c->eax = this_ptr(c); }
/* One line out of a stream's side-table text, newline consumed. Returns the number of bytes copied. */
static uint32_t stream_getline(Stream* s, uint32_t dst, uint32_t cap) {
    uint32_t i = 0;
    if (!s || !s->len) return 0;
    while (i + 1 < cap && s->pos < s->len && GSTR(s->buf)[s->pos] != '\n')
        GSTR(dst)[i++] = GSTR(s->buf)[s->pos++];
    if (s->pos < s->len && GSTR(s->buf)[s->pos] == '\n') s->pos++;
    GSTR(dst)[i] = 0;
    return i;
}
/* istream::getline(char* _Buf, streamsize _Count[, char _Delim]) - thiscall, so `this` is ECX and the first stack
 * argument is the buffer. The client parses its localization archive from an istringstream, so this must read the
 * stream's own text and NOT stdin. It must also return `*this` unconditionally: at end of input the standard sets
 * failbit and still returns the stream, and the caller immediately does `mov ecx,[eax]` on the result - returning 0
 * there is a null dereference, not a clean end of file. */
static void hle_istream_getline_cstr(CPU* c) {
    uint32_t is = this_ptr(c), buf = ARG(0);
    uint32_t n = ARG(1);
    if (!buf || !n) { c->eax = is; return; }
    Stream* s = stream_find(is);
    { static int gn; if (gn++ < 6) port_log("GETLINE this=%08x known=%d n=%u buf=%08x (vtbl=%08x)",
                                            is, s != 0, n, buf, is ? H32(is) : 0); }
    { static uint32_t calls; if (++calls % 100000u == 0u) port_log("GETLINE count=%u pos=%u len=%u ret=%08x", calls, s ? s->pos : 0u, s ? s->len : 0u, H32(c->esp)); }
    uint32_t got = stream_getline(s, buf, n);
    /* basic_ios::fail() in this binary tests bit 0 of the byte at [ [stream] + 4 ] + stream + 8, which for our
       layout lands at stream+0x18. Leaving it clear meant `while (getline(...))` never ended: the console executed
       one extra, empty line, looked up a command name in it, and dispatched a non-command. Raising failbit at end of
       input is what ends the loop. */
    if (is) GSTR(is)[0x18] = (char)((got == 0 && s && s->pos >= s->len) ? 1 : 0);
    { static int g2_; if (g2_++ < 6) { char tb_[22]; int q_; for (q_ = 0; q_ < 20; q_++) { uint8_t ch_ = got ? H8(buf + (uint32_t)q_) : 0; tb_[q_] = (ch_ >= 32 && ch_ < 127) ? (char)ch_ : '.'; } tb_[20] = 0;
        port_log("GLM is=%08x got=%u pos=%u len=%u text='%s' fail=%d", is, got, s ? s->pos : 0u, s ? s->len : 0u, tb_, is ? (int)H8(is + 0x18u) : -1); } }
    if (s && s->pos >= s->len) H32(is + 0x18) = 2 | 1;      /* eofbit|failbit on the fake ios state */
    if (!s || (!got && s->pos >= s->len)) H32(is + 0x18) = 2 | 1;
    c->eax = is;
}
/* std::getline(istream&, string&[, char]) - free function, args on the stack. */
static void hle_istream_getline_str(CPU* c) {
    uint32_t is = ARG(0), out = ARG(1), cap;
    Stream* s = stream_find(is);
    { static int g_; if (g_++ < 6) port_log("GLS is=%08x out=%08x known=%d pos=%u len=%u", is, out, s != 0, s ? s->pos : 0u, s ? s->len : 0u); }
    ms_normalize(out);
    ((MsStr*)(uintptr_t)out)->size = 0;
    ms_data(out)[0] = 0;
    if (!s || !s->len) { H32(is + 0x18) = 2 | 1; c->eax = is; return; }
    cap = s->len - s->pos + 1;
    {
        char* tmp = (char*)malloc(cap + 1);
        if (!tmp) { c->eax = is; return; }
        stream_getline(s, (uint32_t)(uintptr_t)tmp, cap + 1);
        ms_assign(out, tmp, (uint32_t)strlen(tmp));
        free(tmp);
    }
    if (s->pos >= s->len) H32(is + 0x18) = 2 | 1;
    c->eax = is;
}
/* ---- istream extraction ----
 *
 * Every one of these reads from the stream's side-table text and returns `*this`, which is what the client stores
 * and immediately dereferences. They used to fall through to the "unimplemented" soft stub, whose zero return became
 * a null stream pointer at the call site. */
static void istream_skip_ws(Stream* s) {
    while (s && s->pos < s->len) {
        char ch = GSTR(s->buf)[s->pos];
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') s->pos++;
        else break;
    }
}
/* Next whitespace-delimited token into buf, NUL-terminated; returns its length. */
static uint32_t istream_token(Stream* s, char* buf, uint32_t cap) {
    uint32_t n = 0;
    if (!buf || cap < 2) return 0;
    istream_skip_ws(s);
    if (!s) { buf[0] = 0; return 0; }
    while (s->pos < s->len && n + 1 < cap) {
        char ch = GSTR(s->buf)[s->pos];
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') break;
        buf[n++] = ch;
        s->pos++;
    }
    buf[n] = 0;
    if (!n) H32(s->base + 0x18) = 2 | 1;
    return n;
}
static void hle_is_get_int(CPU* c) {
    uint32_t is = this_ptr(c), out = ARG(0);
    char b[64];
    if (out && istream_token(stream_find(is), b, sizeof b)) *(int*)(uintptr_t)out = (int)strtol(b, 0, 10);
    c->eax = is;
}
static void hle_is_get_uint(CPU* c) {
    uint32_t is = this_ptr(c), out = ARG(0);
    char b[64];
    if (out && istream_token(stream_find(is), b, sizeof b)) *(uint32_t*)(uintptr_t)out = (uint32_t)strtoul(b, 0, 10);
    c->eax = is;
}
static void hle_is_get_i64(CPU* c) {
    uint32_t is = this_ptr(c), out = ARG(0);
    char b[64];
    if (out && istream_token(stream_find(is), b, sizeof b)) *(int64_t*)(uintptr_t)out = (int64_t)strtoll(b, 0, 10);
    c->eax = is;
}
static void hle_is_get_double(CPU* c) {
    uint32_t is = this_ptr(c), out = ARG(0);
    char b[64];
    if (out && istream_token(stream_find(is), b, sizeof b)) *(double*)(uintptr_t)out = strtod(b, 0);
    c->eax = is;
}
static void hle_is_get_float(CPU* c) {
    uint32_t is = this_ptr(c), out = ARG(0);
    char b[64];
    if (out && istream_token(stream_find(is), b, sizeof b)) *(float*)(uintptr_t)out = (float)strtod(b, 0);
    c->eax = is;
}
static void hle_is_get_bool(CPU* c) {
    uint32_t is = this_ptr(c), out = ARG(0);
    char b[64];
    if (out && istream_token(stream_find(is), b, sizeof b)) *(uint8_t*)(uintptr_t)out = (uint8_t)(strtol(b, 0, 10) != 0);
    c->eax = is;
}
static void hle_is_get_wchar(CPU* c) { c->eax = this_ptr(c); }   /* >> wchar_t: not on the client's paths */
static void hle_is_get_manip(CPU* c) { c->eax = this_ptr(c); }
static void hle_is_get(CPU* c) {
    uint32_t is = this_ptr(c);
    Stream* s = stream_find(is);
    if (!s || s->pos >= s->len) { H32(is + 0x18) = 2 | 1; c->eax = 0xFFFFFFFFu; return; }
    c->eax = (uint32_t)(uint8_t)GSTR(s->buf)[s->pos++];
}
static void hle_is_peek(CPU* c) {
    uint32_t is = this_ptr(c);
    Stream* s = stream_find(is);
    if (!s || s->pos >= s->len) { c->eax = 0xFFFFFFFFu; return; }
    c->eax = (uint32_t)(uint8_t)GSTR(s->buf)[s->pos];
}
static void hle_is_putback(CPU* c) {
    uint32_t is = this_ptr(c);
    Stream* s = stream_find(is);
    if (s && s->pos) s->pos--;
    c->eax = is;
}
static void hle_ios_widen(CPU* c) { c->eax = ARG(0) & 0xFF; }
static void hle_sbuf_sputn(CPU* c) {
    uint32_t sb = this_ptr(c), src = ARG(0), n = ARG(1);
    Stream* s = stream_find(sb);
    if (s && src) stream_put(s, GSTR(src), n);
    c->eax = n;
}
static void hle_sbuf_sputc(CPU* c) {
    uint32_t sb = this_ptr(c);
    char ch = (char)(ARG(0) & 0xFF);
    Stream* s = stream_find(sb);
    if (s) stream_put(s, &ch, 1);
    c->eax = ARG(0) & 0xFF;
}
static void hle_osfx(CPU* c) { (void)c; }
static void hle_s_assign_ch(CPU* c) {
    uint32_t p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    char ch = (char)(ARG(0) & 0xFF);
    ms_normalize(p);
    ms_assign(p, &ch, 1);
    c->eax = p;
}
/* char begin()/end(): same hidden-destination convention as the wide variants. */
static void hle_s_begin(CPU* c) {
    uint32_t dst = ARG(0), p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    if (dst) { H32(dst) = p; H32(dst + 4) = (uint32_t)(uintptr_t)ms_data(p); }
    c->eax = dst;
}
static void hle_s_end(CPU* c) {
    uint32_t dst = ARG(0), p = this_ptr(c);
    if (MS_BAD_THIS(p)) { c->eax = ARG(0); return; }
    if (dst) {
        H32(dst) = p;
        H32(dst + 4) = (uint32_t)(uintptr_t)(ms_data(p) + ((MsStr*)(uintptr_t)p)->size);
    }
    c->eax = dst;
}

static void hle_uncaught_exception(CPU* c) { c->eax = 0; }
static void hle_setstate(CPU* c) { c->eax = 0; }
static void hle_clear_ios(CPU* c) { c->eax = 0; }
static void hle_ios_base_dtor(CPU* c) { (void)c; }
static void hle_Mutex_Lock(CPU* c) { (void)c; }
static void hle_Mutex_Unlock(CPU* c) { (void)c; }
static void hle_ws_npos(CPU* c) { (void)c; }

/* The std::string data members that live in msvcp90: npos is a constant, cout/cin are objects. */
static uint32_t g_npos = 0xFFFFFFFFu;
static uint32_t g_npos_w = 0xFFFFFFFFu;

/* ---- registration ---- */

static const Hle crt[] = {
    { "MSVCP90.dll", "??$?6DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YAAAV?$basic_ostream@DU?$char_traits@D@std@@@0@AAV10@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@@Z", CDECL_ARGS, hle_os_put_string },
    { "MSVCR90.dll", "malloc", CDECL_ARGS, hle_malloc },
    { "MSVCR90.dll", "free", CDECL_ARGS, hle_free },
    { "MSVCR90.dll", "realloc", CDECL_ARGS, hle_realloc },
    /* CRT-internal allocators (used by module DllMainCRTStartup initializers): same heap as malloc. */
    { "MSVCR90.dll", "_malloc_crt", CDECL_ARGS, hle_malloc },
    { "MSVCR90.dll", "_free_crt", CDECL_ARGS, hle_free },
    { "MSVCR90.dll", "_realloc_crt", CDECL_ARGS, hle_realloc },
    { "MSVCR90.dll", "_calloc_crt", CDECL_ARGS, hle_calloc },
    { "MSVCR90.dll", "calloc", CDECL_ARGS, hle_calloc },
    { "MSVCR90.dll", "memcpy", CDECL_ARGS, hle_memcpy },
    { "MSVCR90.dll", "memmove", CDECL_ARGS, hle_memmove },
    { "MSVCR90.dll", "memset", CDECL_ARGS, hle_memset },
    { "MSVCR90.dll", "strlen", CDECL_ARGS, hle_strlen_ },
    { "MSVCR90.dll", "strcpy", CDECL_ARGS, hle_strcpy },
    { "MSVCR90.dll", "strncpy", CDECL_ARGS, hle_strncpy },
    { "MSVCR90.dll", "strcmp", CDECL_ARGS, hle_strcmp },
    { "MSVCR90.dll", "strncmp", CDECL_ARGS, hle_strncmp },
    { "MSVCR90.dll", "_stricmp", CDECL_ARGS, hle_stricmp },
    { "MSVCR90.dll", "_strnicmp", CDECL_ARGS, hle_strnicmp },
    { "MSVCR90.dll", "_wcsicmp", CDECL_ARGS, hle_stricmp },
    { "MSVCR90.dll", "strchr", CDECL_ARGS, hle_strchr },
    { "MSVCR90.dll", "strrchr", CDECL_ARGS, hle_strrchr },
    { "MSVCR90.dll", "strstr", CDECL_ARGS, hle_strstr },
    { "MSVCR90.dll", "strpbrk", CDECL_ARGS, hle_strpbrk },
    { "MSVCR90.dll", "strtok", CDECL_ARGS, hle_strtok },
    { "MSVCR90.dll", "strtol", CDECL_ARGS, hle_strtol },
    { "MSVCR90.dll", "strtoul", CDECL_ARGS, hle_strtoul },
    { "MSVCR90.dll", "atoi", CDECL_ARGS, hle_atoi },
    { "MSVCR90.dll", "atol", CDECL_ARGS, hle_atol },
    { "MSVCR90.dll", "_atoi64", CDECL_ARGS, hle_atoi64 },
    { "MSVCR90.dll", "atof", CDECL_ARGS, hle_atof },
    { "MSVCR90.dll", "isalpha", CDECL_ARGS, hle_isalpha },
    { "MSVCR90.dll", "isspace", CDECL_ARGS, hle_isspace },
    { "MSVCR90.dll", "isalnum", CDECL_ARGS, hle_isalnum },
    { "MSVCR90.dll", "isprint", CDECL_ARGS, hle_isprint },
    { "MSVCR90.dll", "tolower", CDECL_ARGS, hle_tolower },
    { "MSVCR90.dll", "toupper", CDECL_ARGS, hle_toupper },
    { "MSVCR90.dll", "strcpy_s", CDECL_ARGS, hle_strcpy_s },
    { "MSVCR90.dll", "strncpy_s", CDECL_ARGS, hle_strncpy_s },
    { "MSVCR90.dll", "memmove_s", CDECL_ARGS, hle_memmove_s },
    { "MSVCR90.dll", "_finite", CDECL_ARGS, hle__finite },
    { "MSVCR90.dll", "printf", CDECL_ARGS, hle_printf },
    { "MSVCR90.dll", "fprintf", CDECL_ARGS, hle_fprintf },
    { "MSVCR90.dll", "sprintf", CDECL_ARGS, hle_sprintf },
    { "MSVCR90.dll", "sprintf_s", CDECL_ARGS, hle_sprintf_s },
    { "MSVCR90.dll", "vsprintf", CDECL_ARGS, hle_vsprintf },
    { "MSVCR90.dll", "vsprintf_s", CDECL_ARGS, hle_vsprintf_s },
    { "MSVCR90.dll", "_snprintf", CDECL_ARGS, hle__snprintf },
    { "MSVCR90.dll", "_vsnprintf", CDECL_ARGS, hle__vsnprintf },
    { "MSVCR90.dll", "sscanf", CDECL_ARGS, hle_sscanf },
    { "MSVCR90.dll", "sscanf_s", CDECL_ARGS, hle_sscanf_s },
    { "MSVCR90.dll", "vswprintf_s", CDECL_ARGS, hle_vswprintf_s },
    { "MSVCR90.dll", "_vswprintf", CDECL_ARGS, hle__vswprintf },
    { "MSVCR90.dll", "fopen", CDECL_ARGS, hle_fopen },
    { "MSVCR90.dll", "fclose", CDECL_ARGS, hle_fclose },
    { "MSVCR90.dll", "fread", CDECL_ARGS, hle_fread },
    { "MSVCR90.dll", "fwrite", CDECL_ARGS, hle_fwrite },
    { "MSVCR90.dll", "fseek", CDECL_ARGS, hle_fseek },
    { "MSVCR90.dll", "ftell", CDECL_ARGS, hle_ftell },
    { "MSVCR90.dll", "fgets", CDECL_ARGS, hle_fgets },
    { "MSVCR90.dll", "fputs", CDECL_ARGS, hle_fputs },
    { "MSVCR90.dll", "fflush", CDECL_ARGS, hle_fflush },
    { "MSVCR90.dll", "ferror", CDECL_ARGS, hle_ferror },
    { "MSVCR90.dll", "_read", CDECL_ARGS, hle__read },
    { "MSVCR90.dll", "_write", CDECL_ARGS, hle__write },
    { "MSVCR90.dll", "remove", CDECL_ARGS, hle_remove_ },
    { "MSVCR90.dll", "rename", CDECL_ARGS, hle_rename_ },
    { "MSVCR90.dll", "_chmod", CDECL_ARGS, hle__chmod },
    { "MSVCR90.dll", "_mkdir", CDECL_ARGS, hle__mkdir },
    { "MSVCR90.dll", "_chdir", CDECL_ARGS, hle__chdir },
    { "MSVCR90.dll", "_getcwd", CDECL_ARGS, hle__getcwd },
    { "MSVCR90.dll", "_splitpath", CDECL_ARGS, hle__splitpath },
    { "MSVCR90.dll", "_itoa", CDECL_ARGS, hle__itoa },
    { "MSVCR90.dll", "ldiv", CDECL_ARGS, hle_ldiv },
    { "MSVCR90.dll", "_time64", CDECL_ARGS, hle__time64 },
    { "MSVCR90.dll", "_difftime64", CDECL_ARGS, hle__difftime64 },
    { "MSVCR90.dll", "_localtime64", CDECL_ARGS, hle__localtime64 },
    { "MSVCR90.dll", "_gmtime64", CDECL_ARGS, hle__gmtime64 },
    { "MSVCR90.dll", "_localtime64_s", CDECL_ARGS, hle__localtime64_s },
    { "MSVCR90.dll", "_mktime64", CDECL_ARGS, hle__mktime64 },
    { "MSVCR90.dll", "strftime", CDECL_ARGS, hle_strftime },
    { "MSVCR90.dll", "asctime", CDECL_ARGS, hle_asctime },
    { "MSVCR90.dll", "_CIsin", CDECL_ARGS, hle__CIsin },
    { "MSVCR90.dll", "_CIcos", CDECL_ARGS, hle__CIcos },
    { "MSVCR90.dll", "_CItan", CDECL_ARGS, hle__CItan },
    { "MSVCR90.dll", "_CIatan", CDECL_ARGS, hle__CIatan },
    { "MSVCR90.dll", "_CIasin", CDECL_ARGS, hle__CIasin },
    { "MSVCR90.dll", "_CIacos", CDECL_ARGS, hle__CIacos },
    { "MSVCR90.dll", "_CIexp", CDECL_ARGS, hle__CIexp },
    { "MSVCR90.dll", "_CIlog", CDECL_ARGS, hle__CIlog },
    { "MSVCR90.dll", "_CIsqrt", CDECL_ARGS, hle__CIsqrt },
    { "MSVCR90.dll", "_CIpow", CDECL_ARGS, hle__CIpow },
    { "MSVCR90.dll", "_CIatan2", CDECL_ARGS, hle__CIatan2 },
    { "MSVCR90.dll", "_CIfmod", CDECL_ARGS, hle__CIfmod },
    { "MSVCR90.dll", "modf", CDECL_ARGS, hle_modf },
    { "MSVCR90.dll", "ceil", CDECL_ARGS, hle_ceil },
    { "MSVCR90.dll", "floor", CDECL_ARGS, hle_floor },
    { "MSVCR90.dll", "srand", CDECL_ARGS, hle_srand },
    { "MSVCR90.dll", "rand", CDECL_ARGS, hle_rand },
    { "MSVCR90.dll", "_initterm", CDECL_ARGS, hle__initterm },
    { "MSVCR90.dll", "_initterm_e", CDECL_ARGS, hle__initterm_e },
    { "MSVCR90.dll", "__getmainargs", CDECL_ARGS, hle__getmainargs },
    { "MSVCR90.dll", "exit", CDECL_ARGS, hle_exit },
    { "MSVCR90.dll", "_exit", CDECL_ARGS, hle__exit },
    { "MSVCR90.dll", "_cexit", CDECL_ARGS, hle__cexit },
    { "MSVCR90.dll", "_amsg_exit", CDECL_ARGS, hle__amsg_exit },
    { "MSVCR90.dll", "_XcptFilter", CDECL_ARGS, hle__XcptFilter },
    { "MSVCR90.dll", "_crt_debugger_hook", CDECL_ARGS, hle__crt_debugger_hook },
    { "MSVCR90.dll", "_invoke_watson", CDECL_ARGS, hle__invoke_watson },
    { "MSVCR90.dll", "_purecall", CDECL_ARGS, hle__purecall },
    { "MSVCR90.dll", "_wassert", CDECL_ARGS, hle__wassert },
    { "MSVCR90.dll", "_lock", CDECL_ARGS, hle__lock },
    { "MSVCR90.dll", "_unlock", CDECL_ARGS, hle__unlock },
    { "MSVCR90.dll", "_decode_pointer", CDECL_ARGS, hle__decode_pointer },
    { "MSVCR90.dll", "_encode_pointer", CDECL_ARGS, hle__encode_pointer },
    { "MSVCR90.dll", "_onexit", CDECL_ARGS, hle__onexit },
    { "MSVCR90.dll", "__dllonexit", CDECL_ARGS, hle___dllonexit },
    { "MSVCR90.dll", "_controlfp_s", CDECL_ARGS, hle__controlfp_s },
    { "MSVCR90.dll", "_configthreadlocale", CDECL_ARGS, hle__configthreadlocale },
    { "MSVCR90.dll", "__setusermatherr", CDECL_ARGS, hle__setusermatherr },
    { "MSVCR90.dll", "_adjust_fdiv", CDECL_ARGS, hle__adjust_fdiv },
    { "MSVCR90.dll", "__set_app_type", CDECL_ARGS, hle___set_app_type },
    { "MSVCR90.dll", "_ismbblead", CDECL_ARGS, hle__ismbblead },
    { "MSVCR90.dll", "_except_handler4_common", CDECL_ARGS, hle__except_handler4_common },
    { "MSVCR90.dll", "__CxxFrameHandler3", CDECL_ARGS, hle___CxxFrameHandler3 },
    { "MSVCR90.dll", "_CxxThrowException", CDECL_ARGS, hle__CxxThrowException },
    { "MSVCR90.dll", "?terminate@@YAXXZ", CDECL_ARGS, hle_terminate },
    { "MSVCR90.dll", "?_type_info_dtor_internal_method@type_info@@QAEXXZ", 0, hle_type_info_dtor },
    { "MSVCR90.dll", "_beginthreadex", CDECL_ARGS, hle__beginthreadex },
    { "MSVCR90.dll", "__p__fmode", CDECL_ARGS, hle__p__fmode },
    { "MSVCR90.dll", "__p__commode", CDECL_ARGS, hle__p__commode },

    /* std::string<char> */
    { "MSVCP90.dll", "??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ", 0, hle_s_ctor },
    { "MSVCP90.dll", "??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z", 1, hle_s_ctor_cstr },
    { "MSVCP90.dll", "??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBDI@Z", 2, hle_s_ctor_cstr_n },
    { "MSVCP90.dll", "??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ID@Z", 2, hle_s_ctor_n_ch },
    { "MSVCP90.dll", "??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV01@@Z", 1, hle_s_ctor_copy },
    { "MSVCP90.dll", "??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV01@II@Z", 3, hle_s_ctor_sub },
    { "MSVCP90.dll", "??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ", 0, hle_s_dtor },
    { "MSVCP90.dll", "??Y?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV01@D@Z", 1, hle_s_append_ch },
    { "MSVCP90.dll", "??Y?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV01@ABV01@@Z", 1, hle_s_append },
    { "MSVCP90.dll", "??Y?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV01@PBD@Z", 1, hle_s_append_cstr },
    { "MSVCP90.dll", "??Y?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV01@G@Z", 1, hle_ws_append_g },
    { "MSVCP90.dll", "??4?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV01@ABV01@@Z", 1, hle_s_assign_copy },
    { "MSVCP90.dll", "??4?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV01@PBD@Z", 1, hle_s_assign_cstr },
    { "MSVCP90.dll", "?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBD@Z", 1, hle_s_assign_cstr },
    { "MSVCP90.dll", "?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z", 2, hle_s_assign_cstr_n },
    { "MSVCP90.dll", "?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@@Z", 1, hle_s_append },
    { "MSVCP90.dll", "?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBD@Z", 1, hle_s_append_cstr },
    { "MSVCP90.dll", "?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z", 2, hle_s_append_pbd },
    { "MSVCP90.dll", "?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ID@Z", 2, hle_s_append_id },
    { "MSVCP90.dll", "?push_back@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXD@Z", 1, hle_s_push_back },
    { "MSVCP90.dll", "?resize@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXI@Z", 1, hle_s_resize },
    { "MSVCP90.dll", "?reserve@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXI@Z", 1, hle_s_reserve },
    { "MSVCP90.dll", "?clear@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXXZ", 0, hle_s_clear },
    { "MSVCP90.dll", "?c_str@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEPBDXZ", 0, hle_s_c_str },
    { "MSVCP90.dll", "?size@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ", 0, hle_s_size },
    { "MSVCP90.dll", "?length@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ", 0, hle_s_size },
    { "MSVCP90.dll", "?empty@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE_NXZ", 0, hle_s_empty },
    { "MSVCP90.dll", "?capacity@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ", 0, hle_s_capacity },
    { "MSVCP90.dll", "?at@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEADIXZ", 1, hle_s_at },
    { "MSVCP90.dll", "?find@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIPBDII@Z", 3, hle_s_find_cstr_n },
    { "MSVCP90.dll", "?find@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIPBDI@Z", 2, hle_s_find_cstr },
    { "MSVCP90.dll", "?find@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIABV12@I@Z", 2, hle_s_find_str },
    { "MSVCP90.dll", "?rfind@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIPBDI@Z", 2, hle_s_rfind_cstr },
    { "MSVCP90.dll", "?rfind@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIPBDII@Z", 3, hle_s_rfind_cstr },
    { "MSVCP90.dll", "?rfind@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIABV12@I@Z", 2, hle_s_rfind_str },
    { "MSVCP90.dll", "?find_first_of@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIPBDII@Z", 3, hle_s_find_first_of_cstr },
    { "MSVCP90.dll", "?find_first_of@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIABV12@I@Z", 2, hle_s_find_first_of_str },
    { "MSVCP90.dll", "?find_first_not_of@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIPBDII@Z", 3, hle_s_find_first_not_of_cstr },
    { "MSVCP90.dll", "?find_last_of@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIABV12@I@Z", 2, hle_s_find_last_of_str },
    { "MSVCP90.dll", "?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHABV12@@Z", 1, hle_s_compare },
    { "MSVCP90.dll", "?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHIIPBDI@Z", 4, hle_s_compare_ii_pbd_i },
    { "MSVCP90.dll", "?compare@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEHIIABV12@II@Z", 5, hle_s_compare_ii_str_ii },
    { "MSVCP90.dll", "?substr@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE?AV12@II@Z", 3, hle_s_substr },
    { "MSVCP90.dll", "?erase@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@II@Z", 2, hle_s_erase_ii },
    { "MSVCP90.dll", "?replace@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@IIABV12@@Z", 3, hle_s_replace_ii_str },
    { "MSVCP90.dll", "?replace@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@IIPBD@Z", 3, hle_s_replace_ii_cstr },
    { "MSVCP90.dll", "?replace@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@IIPBDI@Z", 4, hle_s_replace_ii_cstr_n },
    { "MSVCP90.dll", "?insert@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@IABV12@@Z", 2, hle_s_insert_istr },
    { "MSVCP90.dll", "?swap@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXAAV12@@Z", 1, hle_s_swap },
    { "MSVCP90.dll", "?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@IAEX_NI@Z", 2, hle_s_Tidy },
    { "MSVCP90.dll", "?_Xran@_String_base@std@@SAXXZ", CDECL_ARGS, hle_s_Xran },
    { "MSVCP90.dll", "?_Xran@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@SAXXZ", CDECL_ARGS, hle_s_Xran },
    { "MSVCP90.dll", "?allocate@?$allocator@D@std@@QAEPADI@Z", 1, hle_alloc_alloc },
    { "MSVCP90.dll", "?deallocate@?$allocator@D@std@@QAEXPADI@Z", 2, hle_alloc_dealloc },

    /* std::wstring */
    { "MSVCP90.dll", "??0?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAE@XZ", 0, hle_ws_ctor },
    { "MSVCP90.dll", "??0?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAE@PBG@Z", 1, hle_ws_ctor_cstr },
    { "MSVCP90.dll", "??0?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAE@ABV01@@Z", 1, hle_ws_ctor_copy },
    { "MSVCP90.dll", "??1?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAE@XZ", 0, hle_ws_dtor },
    { "MSVCP90.dll", "??4?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV01@ABV01@@Z", 1, hle_ws_assign_copy },
    { "MSVCP90.dll", "??4?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV01@PBG@Z", 1, hle_ws_assign_pg },
    { "MSVCP90.dll", "?append@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV12@PBG@Z", 1, hle_ws_append_pg },
    { "MSVCP90.dll", "?append@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV12@IG@Z", 2, hle_ws_append_ig },
    { "MSVCP90.dll", "?append@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV12@ABV12@@Z", 1, hle_ws_append_copy },
    { "MSVCP90.dll", "?clear@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXXZ", 0, hle_ws_clear },
    { "MSVCP90.dll", "?resize@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXI@Z", 1, hle_ws_resize },
    { "MSVCP90.dll", "?reserve@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXI@Z", 1, hle_ws_reserve },
    { "MSVCP90.dll", "?substr@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBE?AV12@II@Z", 3, hle_ws_substr },
    { "MSVCP90.dll", "?find@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEIPBGI@Z", 2, hle_ws_find_pg },
    { "MSVCP90.dll", "?find@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEIGI@Z", 2, hle_ws_find_g },
    { "MSVCP90.dll", "?find@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEIABV12@I@Z", 2, hle_ws_find_str },
    { "MSVCP90.dll", "?rfind@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEIPBGI@Z", 2, hle_ws_rfind_pg },
    { "MSVCP90.dll", "?rfind@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEIGI@Z", 2, hle_ws_rfind_g },
    { "MSVCP90.dll", "?find_first_of@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEIPBGI@Z", 2, hle_ws_find_first_of_pg },
    { "MSVCP90.dll", "?find_last_of@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEIGI@Z", 2, hle_ws_find_last_of_g },
    { "MSVCP90.dll", "?compare@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBEHABV12@@Z", 1, hle_ws_compare },
    { "MSVCP90.dll", "?erase@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV12@II@Z", 2, hle_ws_erase_ii },
    { "MSVCP90.dll", "?replace@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV12@IIABV12@@Z", 3, hle_ws_replace_ii_str },
    { "MSVCP90.dll", "?_Tidy@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@IAEX_NI@Z", 2, hle_ws_Tidy },
    { "MSVCP90.dll", "?allocate@?$allocator@G@std@@QAEPAGI@Z", 1, hle_alloc_alloc_w },
    { "MSVCP90.dll", "?deallocate@?$allocator@G@std@@QAEXPAGI@Z", 2, hle_alloc_dealloc },
    { "MSVCP90.dll", "?construct@?$allocator@G@std@@QAEXPAGABG@Z", 2, hle_alloc_construct },
    { "MSVCP90.dll", "?destroy@?$allocator@G@std@@QAEXPAG@Z", 1, hle_alloc_destroy },
    { "MSVCP90.dll", "??$?HDU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@0@Z", CDECL_ARGS, hle_s_concat_str_str },
    { "MSVCP90.dll", "??$?HDU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@PBD@Z", CDECL_ARGS, hle_s_concat_str_cstr },
    { "MSVCP90.dll", "??$?HDU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@PBDABV10@@Z", CDECL_ARGS, hle_s_concat_cstr_str },
    { "MSVCP90.dll", "??$?HDU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@D@Z", CDECL_ARGS, hle_s_concat_str_ch },
    { "MSVCP90.dll", "??$?8DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA_NABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@0@Z", CDECL_ARGS, hle_s_eq_str_str },
    { "MSVCP90.dll", "??$?9DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA_NABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@0@Z", CDECL_ARGS, hle_s_ne_str_str },
    { "MSVCP90.dll", "??$?8DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA_NABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@PBD@Z", CDECL_ARGS, hle_s_eq_str_cstr },
    { "MSVCP90.dll", "??$?9DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA_NABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@PBD@Z", CDECL_ARGS, hle_s_ne_str_cstr },
    { "MSVCP90.dll", "??$?MDU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA_NABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@0@Z", CDECL_ARGS, hle_s_lt_str_str },
    { "MSVCP90.dll", "??$?HGU?$char_traits@G@std@@V?$allocator@G@1@@std@@YA?AV?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@0@ABV10@0@Z", CDECL_ARGS, hle_ws_concat_str_str },
    { "MSVCP90.dll", "??$?HGU?$char_traits@G@std@@V?$allocator@G@1@@std@@YA?AV?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@0@PBGABV10@@Z", CDECL_ARGS, hle_ws_concat_pg_str },
    { "MSVCP90.dll", "??$?HGU?$char_traits@G@std@@V?$allocator@G@1@@std@@YA?AV?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@0@ABV10@G@Z", CDECL_ARGS, hle_ws_concat_str_g },
    { "MSVCP90.dll", "??$?HGU?$char_traits@G@std@@V?$allocator@G@1@@std@@YA?AV?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@0@ABV10@PBG@Z", CDECL_ARGS, hle_ws_concat_str_pg },
    { "MSVCP90.dll", "??$?8GU?$char_traits@G@std@@V?$allocator@G@1@@std@@YA_NABV?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@0@PBG@Z", CDECL_ARGS, hle_ws_eq_pg },
    { "MSVCP90.dll", "??$?9GU?$char_traits@G@std@@V?$allocator@G@1@@std@@YA_NABV?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@0@PBG@Z", CDECL_ARGS, hle_ws_ne_pg },
    { "MSVCP90.dll", "?begin@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBE?AV?$_String_const_iterator@GU?$char_traits@G@std@@V?$allocator@G@2@@2@XZ", 1, hle_ws_begin },
    { "MSVCP90.dll", "?end@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QBE?AV?$_String_const_iterator@GU?$char_traits@G@std@@V?$allocator@G@2@@2@XZ", 1, hle_ws_end },
    { "MSVCP90.dll", "?push_back@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXG@Z", 1, hle_ws_push_back },

    /* streams */
    { "MSVCP90.dll", "?flush@std@@YAAAV?$basic_ostream@DU?$char_traits@D@std@@@1@AAV21@@Z", CDECL_ARGS, hle_cout_flush },
    { "MSVCP90.dll", "?flush@?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV12@XZ", 0, hle_cout_flush },
    { "MSVCP90.dll", "?endl@std@@YAAAV?$basic_ostream@DU?$char_traits@D@std@@@1@AAV21@@Z", CDECL_ARGS, hle_cout_endl },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@P6AAAV01@AAV01@@Z@Z", 1, hle_cout_flush },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@P6AAAVios_base@1@AAV21@@Z@Z", 1, hle_cout_flush },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@D@Z", 1, hle_cout_putc },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@F@Z", 1, hle_cout_putint },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@H@Z", 1, hle_cout_putint },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@I@Z", 1, hle_cout_putuint },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@K@Z", 1, hle_cout_putuint },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@G@Z", 1, hle_cout_putint },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@_N@Z", 1, hle_cout_putbool },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@_J@Z", 2, hle_cout_putlonglong },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@M@Z", 1, hle_cout_putfloat },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@N@Z", 2, hle_cout_putdouble },
    { "MSVCP90.dll", "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@PBX@Z", 1, hle_cout_putptr },
    /* stringstream family: the ctors take the mode and (for the string-taking overloads) the initial text. Every
       call site in the client pushes two stack arguments for the int ctor, so that is what the callee pops. */
    { "MSVCP90.dll", "??0?$basic_stringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@H@Z", 2, hle_ss_ctor },
    { "MSVCP90.dll", "??0?$basic_ostringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@H@Z", 2, hle_ss_ctor },
    { "MSVCP90.dll", "??0?$basic_stringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@H@Z", 2, hle_ss_ctor_str },
    /* The istringstream ctor takes the (const string&, int) pair PLUS the hidden "construct virtual bases" flag, and
       its call site pushes all three (push 1; push 1; push &str). Registering it with 2 left esp four bytes short on
       every construction, and the drift showed up as a callee restoring a stack address into esi. */
    /* The (const string&, int) pair plus the hidden "construct virtual bases" flag, but the caller pops them itself:
       the code right after this call is `add esp, 0xc`. Cleaning here as well would move the caller's frame every
       single time a line is parsed. */
    { "MSVCP90.dll", "??0?$basic_istringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@H@Z", CDECL_ARGS, hle_ss_ctor_str },
    { "MSVCP90.dll", "??0?$basic_stringstream@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAE@ABV?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@1@H@Z", 2, hle_wss_ctor_str },
    { "MSVCP90.dll", "??_D?$basic_stringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXXZ", 0, hle_ss_dtor },
    { "MSVCP90.dll", "??_D?$basic_ostringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXXZ", 0, hle_ss_dtor },
    /* The `vbase destructor` form (??_D) is entered with the hidden "delete the object" flag on the stack; the caller
       pushes it, so the runtime has to pop it or the frame shrinks by four bytes on every parsed line. */
    { "MSVCP90.dll", "??_D?$basic_istringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXXZ", 1, hle_ss_dtor },
    { "MSVCP90.dll", "??_D?$basic_stringstream@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXXZ", 0, hle_ss_dtor },
    { "MSVCP90.dll", "?str@?$basic_stringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ", 1, hle_ss_str_get },
    { "MSVCP90.dll", "?str@?$basic_ostringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ", 1, hle_ss_str_get },
    { "MSVCP90.dll", "?str@?$basic_stringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEXABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@@Z", 1, hle_ss_str_set },
    { "MSVCP90.dll", "?uncaught_exception@std@@YA_NXZ", CDECL_ARGS, hle_uncaught_exception },
    { "MSVCP90.dll", "?setstate@?$basic_ios@DU?$char_traits@D@std@@@std@@QAEXH_N@Z", 2, hle_setstate },
    { "MSVCP90.dll", "?clear@?$basic_ios@DU?$char_traits@D@std@@@std@@QAEXH_N@Z", 2, hle_clear_ios },
    /* istream::getline family. The member forms take `this` in ECX (the stream) and pop their stack arguments;
       the std::getline free functions take the stream as their first stack argument and the caller pops. */
    { "MSVCP90.dll", "??0?$basic_ifstream@DU?$char_traits@D@std@@@std@@QAE@PBDHH@Z", 3, hle_ifstream_ctor_pc },
    { "MSVCP90.dll", "?open@?$basic_ifstream@DU?$char_traits@D@std@@@std@@QAEXPBDHH@Z", 3, hle_ifstream_open_pc },
    { "MSVCP90.dll", "??$?5DU?$char_traits@D@std@@@std@@YAAAV?$basic_istream@DU?$char_traits@D@std@@@0@AAV10@AAD@Z", 2, hle_istream_extract_char },
    { "MSVCP90.dll", "??$?5DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YAAAV?$basic_istream@DU?$char_traits@D@std@@@0@AAV10@AAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@@Z", 2, hle_istream_extract_str },
    { "MSVCP90.dll", "?getline@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV12@PADH@Z", 2, hle_istream_getline_cstr },
    { "MSVCP90.dll", "?getline@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV12@PADHD@Z", 3, hle_istream_getline_cstr },
    { "MSVCP90.dll", "??$getline@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@YAAAV?$basic_istream@DU?$char_traits@D@std@@@0@AAV10@AAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@@Z", CDECL_ARGS, hle_istream_getline_str },
    { "MSVCP90.dll", "??$getline@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@YAAAV?$basic_istream@DU?$char_traits@D@std@@@0@AAV10@AAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@D@Z", CDECL_ARGS, hle_istream_getline_str },
    { "MSVCP90.dll", "?widen@?$basic_ios@DU?$char_traits@D@std@@@std@@QBEDD@Z", 1, hle_ios_widen },
    { "MSVCP90.dll", "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAN@Z", 1, hle_is_get_double },
    { "MSVCP90.dll", "??4?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV01@D@Z", 1, hle_s_assign_ch },
    { "MSVCP90.dll", "?get@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEHXZ", 0, hle_is_get },
    { "MSVCP90.dll", "?peek@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEHXZ", 0, hle_is_peek },
    { "MSVCP90.dll", "?putback@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV12@D@Z", 1, hle_is_putback },
    { "MSVCP90.dll", "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AA_J@Z", 2, hle_is_get_i64 },
    { "MSVCP90.dll", "?_Osfx@?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEXXZ", 0, hle_osfx },
    { "MSVCP90.dll", "?sputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QAEHPBDH@Z", 2, hle_sbuf_sputn },
    { "MSVCP90.dll", "?sputc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QAEHD@Z", 1, hle_sbuf_sputc },
    { "MSVCP90.dll", "?begin@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE?AV?$_String_const_iterator@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ", 1, hle_s_begin },
    { "MSVCP90.dll", "?end@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBE?AV?$_String_const_iterator@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ", 1, hle_s_end },
    { "MSVCP90.dll", "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAH@Z", 1, hle_is_get_int },
    { "MSVCP90.dll", "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAM@Z", 1, hle_is_get_float },
    { "MSVCP90.dll", "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AA_N@Z", 1, hle_is_get_bool },
    { "MSVCP90.dll", "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAI@Z", 1, hle_is_get_uint },
    { "MSVCP90.dll", "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAG@Z", 1, hle_is_get_wchar },
    { "MSVCP90.dll", "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@P6AAAV01@AAV01@@Z@Z", 1, hle_is_get_manip },
    { "MSVCP90.dll", "?rend@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE?AV?$reverse_iterator@V?$_String_iterator@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@XZ", 1, hle_s_end },
    { "MSVCP90.dll", "?rbegin@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE?AV?$reverse_iterator@V?$_String_iterator@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@XZ", 1, hle_s_begin },
    { "MSVCP90.dll", "?begin@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE?AV?$_String_iterator@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ", 1, hle_s_begin },
    { "MSVCP90.dll", "?end@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE?AV?$_String_iterator@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ", 1, hle_s_end },
    { "MSVCP90.dll", "??Y?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEAAV01@ABV01@@Z", 1, hle_ws_append_ws },
    { "MSVCP90.dll", "?_Ios_base_dtor@ios_base@std@@CAXPAV12@@Z", CDECL_ARGS, hle_ios_base_dtor },
    { "MSVCP90.dll", "?_Lock@_Mutex@std@@QAEXXZ", 0, hle_Mutex_Lock },
    { "MSVCP90.dll", "?_Unlock@_Mutex@std@@QAEXXZ", 0, hle_Mutex_Unlock },
};

static const HleData crt_data[] = {
    { "MSVCP90.dll", "?npos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@2IB", &g_npos, 4 },
    { "MSVCP90.dll", "?npos@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@2IB", &g_npos_w, 4 },
    { "MSVCP90.dll", "?cout@std@@3V?$basic_ostream@DU?$char_traits@D@std@@@1@A", g_cout_obj, sizeof g_cout_obj },
    { "MSVCP90.dll", "??_7?$basic_istream@DU?$char_traits@D@std@@@std@@6B@", g_cin_obj, 4 },
    { "MSVCP90.dll", "??_7ios_base@std@@6B@", g_cin_obj, 4 },
    { "MSVCP90.dll", "??_7?$basic_ios@DU?$char_traits@D@std@@@std@@6B@", g_cin_obj, 4 },
    { "MSVCP90.dll", "_FInf", &g_npos, 4 },
    { "MSVCR90.dll", "_acmdln", &g_acmdln, 4 },
    { "MSVCR90.dll", "_adjust_fdiv", &g_fmode, 4 },
};

void hle_crt_register(void) {
    hle_register(crt, (int)(sizeof crt / sizeof crt[0]));
    hle_register_data(crt_data, (int)(sizeof crt_data / sizeof crt_data[0]));
}

/* _acmdln is a data import: the IAT slot holds the address of a variable the guest dereferences to get the command
   line. The CRT parses it during initialisation (before _getmainargs), so it has to hold a real string by then. */
void hle_crt_boot(void) {
    if (!g_acmdln) g_acmdln = GSTR(guest_strdup(g_guest_cmdline));
}
