/* MSVCP90 std::string (MSVC9 layout) as HLE.
 *
 * Layout (32-bit, x86): union _Bxty { char _Buf[16]; char *_Ptr; } _Bx (16 B),
 * size_type _Mysize (+16), size_type _Myres (+20) -> 24 bytes.
 * Invariant: _Myres >= 16 (char) / 8 (wchar_t) means _Bx._Ptr is a heap block,
 * otherwise the text lives inline in _Buf and _Myres is 15 (char) / 7 (wchar_t).
 * _BUF_SIZE is 16 / sizeof(element) and the inline _Myres is _BUF_SIZE - 1, so
 * a basic_string<wchar_t> has SEVEN characters inline and anything that reads
 * the layout back (e.g. the CRT's `_Myres >= 8 ? _Ptr : _Buf` for a wstring)
 * gets a NULL pointer if the threshold is taken as 16.  That bug handed WinMain
 * an empty wstring command line: `cmp [_Mysize],0 / cmp [_Myres],8` in the
 * exe's own cmdline getter read the object as "on the heap, _Ptr = 0".
 *
 * Every method here is __thiscall ('this' in ecx) except the operator+
 * overloads and the comparison functors, which are __cdecl with a hidden
 * return-string first argument.  The lifted call sites push the stack arguments
 * and pop them back for __cdecl (MSVCR90/MSVCP90 free functions), while
 * __thiscall methods are popped here from the import table's count.
 *
 * Text for strings longer than the inline buffer comes from a private bump
 * arena (STR_BASE..STR_TOP) so nothing ever frees it with the wrong allocator;
 * a dtor of such a string returns nothing (the arena is reused per process).
 */
#include "cpu.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>     /* getenv/strtoul: WITHOUT this the implicit declaration
                         * returns int and the pointer gets truncated -- any
                         * tool that kept the getenv() RESULT (MSVDBG, and the
                         * new STRWATCH) then handed strtoul a 0xffffffff.....
                         * pointer and crashed the boot with a guest SIGSEGV at
                         * 0xcd3995.  Boolean uses (`getenv(x) ? 1 : 0`) hid it. */

/* The bump arena must NOT touch 0x70000000: that is where the renderer
 * (RendDX9.dll) is mapped, and its .data holds the engine's own singletons
 * (0x7043d064 = TextureManager, 0x70444c0c = LightManager, ...).  With the old
 * 0x6E000000 base the arena ran out during the boot and a stringstream's fake
 * string was written at 0x7043d064 -- over the TextureManager pointer -- and
 * the next cache lookup walked a NULL tree root forever.  Keep 192 MB below
 * the module and log exhaustion instead of writing past the top. */
#define STR_BASE 0x71000000u   /* above RendDX9.dll (0x70000000-0x704b8000), below the 0xE0000000 fake-vtable page */
#define STR_TOP  0xD0000000u        /* 1.5 GB window: the arena is still bump-ish and the boot needs a lot */
static uint64_t str_ptr = (uint64_t)STR_BASE;   /* 64-bit: a huge `bytes` must not wrap the guard */
static unsigned long long str_bytes;
static void str_arena_full(uint32_t need){
    static int n = 0;
    if (n++ < 3) fprintf(stderr, "[msvcp] string arena exhausted: need %u bytes, ptr=%llx used %llu of %u\n",
                         need, (unsigned long long)str_ptr, str_bytes, (unsigned)(STR_TOP - STR_BASE));
}

#define SIZE(s)   MR32((s) + 20u)
#define RES(s)    MR32((s) + 24u)
/* THE LAYOUT OF THIS BINARY'S basic_string.
 *
 * The plain MSVC9 layout is _Bx at +0, _Mysize at +16, _Myres at +20 (24 B).  In
 * THIS exe the objects derive from _Container_base with _HAS_ITERATOR_DEBUGGING
 * on, which adds a 4-byte `_Myproxy` at +0: _Bx at +4, _Mysize at +20, _Myres at
 * +24, object 28 B.  Measured in the guest's own inline accessors, not guessed:
 *   0x859bb4 (UTF-8 -> wstring widening), reading a std::string<char>:
 *       cmp [esi+0x18], 0x10 / mov ecx,[esi+0x14] / lea eax,[esi+4] / jb / mov eax,[eax]
 *   0x836a40 (immediately before FindFirstFileW), reading a std::wstring:
 *       cmp [ebp-0x14], 8 / mov eax,[ebp-0x28] / jae / lea eax,[ebp-0x28]
 *   with the object at [ebp-0x2c] -> _Ptr at +4, _Myres at +0x18, inline _Buf at +4.
 * With the 4-byte-younger offsets this file used to assume, the guest read
 * _Myres as "size", the 4 bytes AFTER the object as "capacity" and bytes 4..8 of
 * the inline buffer as the text pointer -- which is how MultiByteToWideChar got
 * lpMultiByteStr = NULL and the engine asked FindFirstFileW("").
 * `_Myproxy` at +0 is never touched here: it is only read by the debug iterator
 * machinery, which the engine's hot paths do not use. */
#define BUF(s)    ((s) + 4u)          /* address of the _Bx union */
/* inline capacity / heap threshold depend on the element size */
static uint32_t str_inline_res(unsigned el){ return el == 2u ? 7u : 15u; }
static uint32_t str_min_heap(unsigned el){ return el == 2u ? 8u : 16u; }
/* Block size for a HEAP text buffer.  _Myres is `elements - 1`, and a value
 * below _BUF_SIZE means "the text is inline in _Bx", so a block that ends up
 * with bytes/el - 1 == the inline capacity marks a HEAP pointer as inline and
 * every reader then takes `_Bx` itself as the text.  That is exactly what bit
 * this boot: a 15-character char string (16 bytes) and a 3-character wstring
 * (16 bytes / 2 - 1 = 7) both landed on the inline marker, so the guest read
 * the arena pointer's own bytes as the name and asked for the file
 * "0x6e08_0x90f5".  Grow until the marker is unambiguous. */
static uint32_t str_heap_bytes(uint32_t bytes, unsigned el){
    while (bytes / el <= str_inline_res(el)) bytes += 16u;
    return bytes;
}
#define DATA_EL(s, el) ((RES(s) >= str_min_heap(el)) ? MR32(BUF(s)) : BUF(s))
#define DATA(s)        DATA_EL(s, 1u)
#define ELEM(e)   ((e) == 2 ? 2u : 1u)          /* wchar_t is 2 bytes on Win32 */

static void str_init_el(uint32_t s, unsigned el){
    MR32(BUF(s)) = 0; SIZE(s) = 0; RES(s) = str_inline_res(el);
}
static void str_init(uint32_t s){ str_init_el(s, 1u); }
static void str_set_inline(uint32_t s, const void *src, uint32_t n, unsigned el){
    uint32_t cap = 15u / el;
    if (n > cap) n = cap;
    if (src && n) memcpy(g_mem + BUF(s), src, (size_t)n * el);
    memset(g_mem + BUF(s) + n * el, 0, el);
    SIZE(s) = n;
}
/* ---- arena reuse ---------------------------------------------------------
 * The text arena used to be bump-only: every >15-char assignment took a new
 * block and a string's destructor returned nothing, so a boot that builds
 * temporary strings per draw call walked through the whole arena -- measured
 * 192 MB, then a write PAST STR_TOP, which landed in RendDX9.dll's .data and
 * zeroed the engine's own singleton pointers (0x7043d064 TextureManager,
 * 0x70444c0c LightManager).  The next cache lookup then walked a NULL tree
 * root and the boot spun forever inside sub_70039e30 (the MSVCP operator<).
 * Destructors now return their arena block to a small free list and the three
 * grow paths reuse it, so the arena is bounded by the live string volume
 * instead of by the number of assignments. */
#define STR_FREE_MAX 8192
static struct { uint32_t buf, bytes; } g_strfree[STR_FREE_MAX];
static int g_strfree_n;
static uint32_t str_take(uint32_t bytes){
    for (int i = 0; i < g_strfree_n; i++)
        if (g_strfree[i].bytes >= bytes && g_strfree[i].buf && mem_is_committed(g_strfree[i].buf)){
            uint32_t p = g_strfree[i].buf;
            g_strfree[i] = g_strfree[--g_strfree_n];
            memset(g_mem + p, 0, bytes);       /* callers rely on the NUL terminator */
            return p;
        }
    if (str_ptr + bytes > STR_TOP){ str_arena_full(bytes); return 0; }
    { uint32_t p = (uint32_t)str_ptr; str_ptr += bytes; str_bytes += bytes;
      mem_commit(p, bytes); memset(g_mem + p, 0, bytes); return p; }
}
static void str_give(uint32_t s, unsigned el){
    uint32_t res = RES(s);
    if (res < str_min_heap(el)) return;                /* text is inline */
    { uint32_t buf = MR32(BUF(s)), bytes = (res + 1u) * el;
      if (!buf || buf < STR_BASE || buf >= STR_TOP || !mem_is_committed(buf)) return;
      if (g_strfree_n < STR_FREE_MAX){
          g_strfree[g_strfree_n].buf = buf; g_strfree[g_strfree_n].bytes = bytes; g_strfree_n++; } }
}
/* reserve room for n elements; keeps the current contents */
static void str_audit(uint32_t s, unsigned el);
static int str_reserve(uint32_t s, uint32_t n, unsigned el){
    uint32_t need = (n + 1u) * el;
    if (RES(s) >= str_min_heap(el) && RES(s) >= n) return 1;
    if (n <= 15u / el){ return 1; }
    { uint32_t bytes = str_heap_bytes((need + 15u) & ~15u, el);
      uint32_t p = str_take(bytes);
      if (!p) return 0;
      uint32_t cur = SIZE(s), from = DATA_EL(s, el);
      if (cur) memcpy(g_mem + p, g_mem + from, (size_t)cur * el);
      MR32(BUF(s)) = p; RES(s) = bytes / el - 1u;
      str_audit(s, el);
      return 1;
    }
}
static uint32_t g_ms_ret;                 /* return address of the current MSVCP call */
void guest_backtrace(struct CPU*, int);   /* dispatch.c: guest stack trace */
static const char *g_ms_name = "";        /* its mangled name (diagnostics) */
/* Audit hook: print every string whose text starts with "mods" -- the path the
 * engine builds for its own assets -- together with the MSVCP call that wrote
 * it.  How a path gets doubled is otherwise invisible, because the string is
 * only ever an ARGUMENT of the calls that copy it around. */
static void str_audit(uint32_t s, unsigned el){
    static int on = -1;
    if (on < 0) on = getenv("STRAUDIT") ? 1 : 0;
    if (!on) return;
    uint32_t n = SIZE(s);
    if (n < 1 || n > 400) return;      /* n<4 is only reported under STRAUDIT2 */
    if (el == 1){
        const char *d = (const char *)(g_mem + DATA_EL(s, 1));
        { static int c2 = 0;
          int hit = (n >= 4) && !memcmp(d, "mods", 4);
          if (!hit && getenv("STRAUDIT2") && n == 1 && c2++ < 400) hit = 1;
          if (!hit) return; }
        fprintf(stderr, "[audit] %-34.34s obj=%08x sz=%-3u from 0x%08x \"%.80s\"\n",
                g_ms_name, s, n, g_ms_ret, d);
        return;
    }
    /* WIDE side: the mod path is a std::wstring, and the value that finally
     * reaches CreateFileW is the LAST assignment in this chain -- so log every
     * wide string that mentions "mods"/".desc", with the call that wrote it. */
    char t[168]; uint32_t k;
    for (k = 0; k < n && k < 160; k++){
        unsigned c = MR16(DATA_EL(s, 2) + 2u*k);
        t[k] = (c >= 32 && c < 127) ? (char)c : '?';
    }
    t[k] = 0;
    { static int c = 0;                       /* also name SHORT wide strings:
                                               * the mod name that reached
                                               * CreateFileW as "b" starts life
                                               * as a 1-character wstring. */
      if (!strstr(t, "mods") && !strstr(t, ".desc") && !strstr(t, "Mod.desc")){
          if (!getenv("STRAUDIT2") || n > 3 || c++ > 200) return; } }
    fprintf(stderr, "[waudit] %-40.40s obj=%08x sz=%-3u from 0x%08x \"%.150s\"\n",
            g_ms_name, s, n, g_ms_ret, t);
}
static void str_assign(uint32_t s, const void *src, uint32_t n, unsigned el){
    /* Catches EVERY path that copies text into a char string, including the
     * (ptr,count) constructors that do not go through the strlen-based code:
     * if the source really is UTF-16, the "string" is a truncated wide one. */
    if (el == 1 && src && n >= 1 && n <= 4){
        static int on = -1; static int shown = 0;
        if (on < 0) on = getenv("BFH_WIDE2A") ? 1 : 0;
        const uint8_t *b = (const uint8_t *)src;
        if (on && shown < 40 && b[1] == 0 && b[2] != 0 && b[3] == 0){
            char t[40]; uint32_t k = 0;
            while (k < 32 && b[2*k] && !b[2*k+1]) { t[k] = (char)b[2*k]; k++; }
            t[k] = 0; shown++;
            fprintf(stderr, "[msvcp] char string built from UTF-16 (n=%u) \"%s\" %s from 0x%08x\n",
                    n, t, g_ms_name, g_ms_ret);
        }
    }
    uint32_t need = n + 1u;
    /* (card t_33e73ec6) TEXDBG: toda copia de texto passa por aqui.  Imprime
     * as que carregam um nome de textura de atlas ("....dds," / "@@ABSOLUTE@@")
     * para mostrar QUEM copia e QUEM reescreve o nome com o basename cortado. */
    { static int on = -1;
      if (on < 0) on = getenv("TEXDBG") ? 1 : 0;
      if (on && el == 1 && src && n >= 5 && n <= 200){
          const char *p = (const char *)src; uint32_t k; int hit = 0;
          for (k = 0; k + 5u <= n; k++)
              if (!memcmp(p + k, ".dds,", 5)) { hit = 1; break; }
          if (hit){
              char t[100]; uint32_t k2 = 0;
              for (; k2 < n && k2 < sizeof t - 1u; k2++){
                  unsigned ch = (unsigned char)p[k2];
                  t[k2] = (ch >= 32 && ch < 127) ? (char)ch : '.';
              }
              t[k2] = 0;
              fprintf(stderr, "[tex] assign(dst=%08x n=%u) \"%s\" ret@%08x\n",
                      s, n, t, g_ms_ret);
              fflush(stderr); } } }
    if (need <= 16u / el){                       /* _BUF_SIZE elements, NUL included */
        /* goes back inline */
        if (src) memmove(g_mem + BUF(s), src, (size_t)n * el);
        memset(g_mem + BUF(s) + n * el, 0, el);
        SIZE(s) = n; RES(s) = str_inline_res(el);
        str_audit(s, el);
        return;
    }
    uint32_t old = DATA_EL(s, el), oldres = RES(s);
    uint32_t bytes = str_heap_bytes(((need * el) + 15u) & ~15u, el);
    if (need > 0x00100000u) return;                     /* refuse a bogus length */
    if (oldres >= str_min_heap(el) && oldres >= n){ /* keep the block */
        if (src) memmove(g_mem + old, src, (size_t)n * el);
        memset(g_mem + old + n * el, 0, el);
        SIZE(s) = n;
        str_audit(s, el);          /* this branch used to skip the audit */
        return;
    }
    { uint32_t p = str_take(bytes);
      if (!p) return;
      if (src) memmove(g_mem + p, src, (size_t)n * el);
      MR32(BUF(s)) = p; SIZE(s) = n; RES(s) = bytes / el - 1u; }
    str_audit(s, el);
}
/* card t_926a4937: montar uma std::string DO GUEST com o layout que o runtime
 * implementa (usada por win32_ext.c para passar a linha de comando ao executor
 * real do console, sem arriscar layout a mao). */
void bfh_str_build(uint32_t s, const char *src, uint32_t n){
    str_init(s);
    if (n) str_assign(s, src, n, 1u);
}

/* Build (or re-assign) a basic_string<wchar_t> at guest address `dst` from the
 * UTF-16 source `wsrc`.  Exported for the <name> guard (card t_faec1773,
 * bfh_easyweb.c): the callee it emulates (0x94dc0d, vtable+0x3c of the string
 * manager) writes a WSTRING at the out pointer -- the caller destroys that
 * temporary with ??1?$basic_string@G...QAE@XZ, so writing a char string there
 * makes the dtor read the inline bytes as a heap pointer (RES=15 > 7 for el=2)
 * and free() garbage.  Same object layout rules as every other wide string. */
void bfh_wstr_build(uint32_t dst, uint32_t wsrc){
    uint32_t n = 0;
    if (wsrc && mem_is_committed(wsrc))
        while (n < 4095u && mem_is_committed(wsrc + 2u + 2u*n) && MR16(wsrc + 2u*n)) n++;
    str_init_el(dst, 2u);
    if (n) str_assign(dst, g_mem + wsrc, n, 2u);
}

/* Is `s` shaped like an MSVC9 std::string?  The engine sometimes hands over a
 * block that is not one (an uninitialised temporary, a stale iterator), and
 * copying its _Mysize verbatim asked memset for ~4 GB: the guest died with the
 * demand pager refusing g_mem+4G.  A bad object is treated as empty and
 * reported once. */
static uint32_t g_ms_self;                /* diagnostics: `this` of the current MSVCP call */
unsigned g_ms_nargs;                      /* the import table's argument count (win32.c) */
/* Ring of the last calls into the MSVCP layer + MultiByteToWideChar.  It is
 * printed when a bogus string object is met, so the few calls that produced it
 * are visible without tracing millions of them. */
#define MSRING 48
static struct { char t[176]; } g_msring[MSRING];
static int g_msring_n;
void msvdbg_note(const char *fmt, ...){
    static int on = -1;
    if (on < 0) on = getenv("MSRING") ? 1 : 0;
    if (!on) return;                      /* off by default: one vsnprintf per call */
    va_list ap; char b[176];
    va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    snprintf(g_msring[g_msring_n % MSRING].t, 176, "%s", b); g_msring_n++;
}
static void msring_dump(const char *why){
    int n = g_msring_n < MSRING ? g_msring_n : MSRING;
    if (!n) return;
    fprintf(stderr, "[msring] last %d calls before %s:\n", n, why);
    for (int i = 0; i < n; i++)
        fprintf(stderr, "[msring]   %s\n", g_msring[(g_msring_n - n + i) % MSRING].t);
}
static int str_valid(uint32_t s, unsigned el){
    uint32_t n = SIZE(s), res = RES(s);
    if (n > 0x00100000u) return 0;                  /* no real string is 1M long */
    if (res == str_inline_res(el)) return n <= 15u / el;   /* inline buffer */
    if (res < str_min_heap(el)) return 0;
    if (n > res) return 0;
    { uint32_t d = MR32(BUF(s)); if (!d || !mem_is_committed(d)) return 0; }
    return 1;
}
static void str_copy(uint32_t dst, uint32_t src, unsigned el){
    if (src && !str_valid(src, el)){
        static int warned = 0;
        if (!warned++){ fprintf(stderr, "[msvcp] bad string object 0x%08x (size=%u res=%u p=%08x) -> empty  [%s from 0x%08x dst=0x%08x]\n",
                               src, SIZE(src), RES(src), MR32(src), g_ms_name, g_ms_ret, dst);
            { static int bt = -1; if (bt < 0) bt = getenv("STRBADBT") ? 1 : 0;
              if (bt){ extern CPU *bfh_cpu_ptr(void); extern void guest_backtrace(CPU*, int);
                       guest_backtrace(bfh_cpu_ptr(), 16); } }
            msring_dump("the bad object");
            for (int i = -2; i < 8; i++)
                fprintf(stderr, "[msvcp]   %08x: %08x %08x %08x %08x\n", src + 16u*(uint32_t)i,
                        MR32(src + 16u*(uint32_t)i), MR32(src + 4u + 16u*(uint32_t)i),
                        MR32(src + 8u + 16u*(uint32_t)i), MR32(src + 12u + 16u*(uint32_t)i)); }
        str_init_el(dst, el);
        return;
    }
    uint32_t n = src ? SIZE(src) : 0;
    /* Wide object copied into a char string: SIZE matches but the bytes are
     * UTF-16 (X\0Y\0), so the "text" starts with one visible character and the
     * rest is NULs -- how "bfheroes" became "b" in the mod path. */
    if (el == 1 && src && n >= 2){
        static int on = -1; static int shown = 0;
        if (on < 0) on = getenv("BFH_WIDE2A") ? 1 : 0;
        const uint8_t *b = (const uint8_t *)(g_mem + DATA_EL(src, 1));
        if (on && shown < 20 && b[1] == 0 && b[2] != 0 && b[3] == 0){
            char t[40]; uint32_t k = 0;
            while (k < 32 && b[2*k] && !b[2*k+1]) { t[k] = (char)b[2*k]; k++; }
            t[k] = 0; shown++;
            fprintf(stderr, "[msvcp] COPY of a UTF-16 object into a char string (sz=%u) \"%s\" %s from 0x%08x dst=%08x\n",
                    n, t, g_ms_name, g_ms_ret, dst);
        }
    }
    str_assign(dst, src ? g_mem + DATA_EL(src, el) : 0, n, el);
}
/* append n elements */
static void str_append(uint32_t s, const void *src, uint32_t n, unsigned el){
    uint32_t cur = SIZE(s);
    uint32_t need = cur + n + 1u;
    /* A string that still fits in _Bx must STAY inline: MSVC only grows when
     * the text does not fit, and the guest's own accessors branch on _Myres.
     * Growing a 3-character wstring into a 16-byte block used to leave
     * _Myres == 7 == the inline marker, so the guest then read the arena
     * pointer instead of the text. */
    if (RES(s) < str_min_heap(el) && need <= 16u / el){
        if (n) memmove(g_mem + BUF(s) + cur * el, src, (size_t)n * el);
        memset(g_mem + BUF(s) + (cur + n) * el, 0, el);
        SIZE(s) = cur + n;
        str_audit(s, el);
        return;
    }
    if (need > RES(s) || RES(s) < str_min_heap(el)){
        /* grow into a new block preserving the prefix */
        uint32_t bytes = str_heap_bytes(((need * el) + 15u) & ~15u, el);
        if (need > 0x00100000u) return;
        uint32_t p = str_take(bytes);
        if (!p) return;
        if (cur) memcpy(g_mem + p, g_mem + DATA_EL(s, el), (size_t)cur * el);
        if (n) memcpy(g_mem + p + cur * el, src, (size_t)n * el);
        MR32(BUF(s)) = p; SIZE(s) = cur + n; RES(s) = bytes / el - 1u;
        str_audit(s, el);
        return;
    }
    if (n) memmove(g_mem + DATA_EL(s, el) + cur * el, src, (size_t)n * el);
    SIZE(s) = cur + n;
    if (RES(s) < str_min_heap(el)) memset(g_mem + BUF(s) + (cur + n) * el, 0, el);
    else MR8(DATA_EL(s, el) + (cur + n) * el) = 0;
    str_audit(s, el);
    /* MSGROW=1: log every doubling of a std::string's size together with its
     * text prefix and the MSVCP call that made it grow.  A guest-side string
     * that ends up asking for a 32 MB buffer is otherwise anonymous: the
     * import name says "append", never which text is accumulating. */
    { static int on = -1; static uint32_t next = 4096u;
      if (on < 0) on = getenv("MSGROW") ? 1 : 0;
      if (on && SIZE(s) >= next){
          char t[80]; uint32_t k, n2 = SIZE(s), d2 = DATA_EL(s, el);
          for (k = 0; k < 64u && k < n2; k++){
              unsigned ch = (el == 2) ? MR16(d2 + 2u*k) : MR8(d2 + k);
              t[k] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
          t[k] = 0;
          fprintf(stderr, "[msgrow] sz=%-9u res=%-9u from 0x%08x %-30.30s \"%s\"\n",
                  n2, RES(s), g_ms_ret, g_ms_name, t);
          next = (n2 < 0x00800000u) ? n2 * 2u : 0xffffffffu; } }
}
/* Compare s[pos..pos+n) with p[0..plen): the bounded form that ?compare@ and
 * ?substr@ need (str_cmp compares a whole string against a buffer). */
static int str_cmp_rng(uint32_t s, uint32_t pos, uint32_t n, const void *p, uint32_t plen, unsigned el){
    uint32_t sn = SIZE(s);
    if (pos > sn) pos = sn;
    if (n == 0xFFFFFFFFu || n > sn - pos) n = sn - pos;
    const char *sp = (const char *)(g_mem + DATA_EL(s, el) + pos * el);
    uint32_t k = n < plen ? n : plen;
    int c = k ? memcmp(sp, p, (size_t)k * el) : 0;
    if (c) return c;
    return n < plen ? -1 : (n > plen ? 1 : 0);
}
static void str_substr(uint32_t dst, uint32_t src, uint32_t pos, uint32_t n, unsigned el){
    uint32_t sn = SIZE(src);
    if (pos > sn) pos = sn;
    if (n == 0xFFFFFFFFu || n > sn - pos) n = sn - pos;
    str_init_el(dst, el);
    if (n) str_assign(dst, g_mem + DATA_EL(src, el) + pos * el, n, el);
}
static uint32_t str_find(uint32_t s, const void *needle, uint32_t nlen, uint32_t from, unsigned el){
    uint32_t n = SIZE(s);
    const char *hay = (const char *)(g_mem + DATA_EL(s, el));
    if (from > n) return 0xFFFFFFFFu;
    if (!nlen) return from;
    if (nlen > n) return 0xFFFFFFFFu;
    for (uint32_t i = from; i + nlen <= n; i++)
        if (!memcmp(hay + (size_t)i * el, needle, (size_t)nlen * el)) return i;
    return 0xFFFFFFFFu;
}
/* find_first_of / find_last_of against a SET of elements (the engine uses them
 * to split a path at the last '\\' or '.'). */
static uint32_t str_find_of(uint32_t s, const void *set, uint32_t setlen, uint32_t from,
                            int last, unsigned el){
    uint32_t n = SIZE(s);
    const char *hay = (const char *)(g_mem + DATA_EL(s, el));
    if (!set || !setlen || !n) return 0xFFFFFFFFu;
    if (last){
        if (from == 0xFFFFFFFFu || from >= n) from = n - 1u;
        for (int32_t i = (int32_t)from; i >= 0; i--)
            for (uint32_t k = 0; k < setlen; k++)
                if (!memcmp(hay + (size_t)i * el, (const char *)set + (size_t)k * el, el)) return (uint32_t)i;
        return 0xFFFFFFFFu;
    }
    if (from > n) return 0xFFFFFFFFu;
    for (uint32_t i = from; i < n; i++)
        for (uint32_t k = 0; k < setlen; k++)
            if (!memcmp(hay + (size_t)i * el, (const char *)set + (size_t)k * el, el)) return i;
    return 0xFFFFFFFFu;
}
static int str_cmp(uint32_t a, const void *b, uint32_t blen, unsigned el){
    uint32_t an = SIZE(a); const char *ap = (const char *)(g_mem + DATA_EL(a, el));
    uint32_t n = an < blen ? an : blen;
    int c = n ? memcmp(ap, b, (size_t)n * el) : 0;
    if (c) return c;
    return an < blen ? -1 : (an > blen ? 1 : 0);
}

/* ---- stringstream side table + fake vtable ---------------------------- */
#define SS_MAX 48
static struct { uint32_t obj, str; unsigned used, pos; int eof; } g_ss[SS_MAX];
static int g_ss_ready;
void ss_stub_fn(CPU *c){                                 /* every virtual slot lands here */
    uint32_t t; POP32(t); c->eip = t; c->eax = 0;
}
static void ss_vtable(uint32_t obj){
    /* one page of slots, all pointing at the same patched stub: a virtual call
     * on the stream (`call [eax+0x40]` in 0x40b028) then returns instead of
     * jumping to address 0. */
    const uint32_t base = 0x0E000000u;
    if (!g_ss_ready){
        g_ss_ready = 1;
        mem_commit(base, 0x400);
        for (uint32_t k = 0; k < 0x100u; k += 4u) MR32(base + k) = base + 0x300u;
        void dispatch_patch(uint32_t, void (*)(CPU *));
        dispatch_patch(base + 0x300u, ss_stub_fn);
    }
    mem_commit(obj, 4);
    MR32(obj) = base;                                    /* primary vptr */
    /* (card t_5b4f909d) A VBTABLE que o `operator<<(ostream&, char const*)`
     * inline do exe consulta e'  B = [vptr+4] (= base+0x300) e o streambuf e'
     * lido em [B + obj + 0x28] (0x402fda).  Como `obj` so' e' conhecido aqui,
     * este e' o unico lugar onde da' para plantar o ponteiro: escrevemos o
     * PROPRIO endereco do objeto nessa posicao, que e' exatamente o que
     * ss_slot()/ss_find_exact() resolvem para a entrada do stream.  Antes so'
     * existia MR32(obj)=base e o load caia em memoria virgem (=0) => sputn
     * recebia ecx=0 e o ultimo segmento do caminho era descartado. */
    {
        uint32_t vb = MR32(base + 4u);                   /* = base + 0x300 */
        uint32_t a  = vb + obj + 0x28u;
        mem_commit(a & ~4095u, 4096u);
        MR32(a) = obj;                                   /* "streambuf" */
    }
}
static uint32_t ss_register(uint32_t obj){
    if (!obj) return 0;
    { static int dbg=-1; if(dbg<0) dbg=getenv("SSDBG")?1:0;
      if(dbg) fprintf(stderr,"[ss] ctor obj=%08x\n", obj); }
    { int i;
      /* A guest stack address is RE-USED: the texture-list parser builds a new
       * istringstream at the same frame slot on every iteration (measured: 1.6M
       * ctors at one address).  Reusing the entry keeps the side table bounded
       * and, unlike allocating a fresh one, keeps the text the caller seeds
       * right after the ctor in the same place. */
      for (i = 0; i < SS_MAX; i++)
          if (g_ss[i].used && g_ss[i].obj == obj) break;
      if (i >= SS_MAX)
          for (i = 0; i < SS_MAX; i++) if (!g_ss[i].used) break;
      if (i >= SS_MAX) return 0;
      if (!g_ss[i].str){
          if (str_ptr + 32u > STR_TOP){                    /* never write into renddx9's image */
              str_arena_full(32u); g_ss[i].used = 0; return 0; }
          g_ss[i].str = (uint32_t)str_ptr;                   /* a std::string of our arena */
          str_init_el(g_ss[i].str, 1);
          str_ptr += 32; str_bytes += 32; mem_commit(g_ss[i].str, 32);
      } else {
          SIZE(g_ss[i].str) = 0; MR8(DATA_EL(g_ss[i].str, 1)) = 0;   /* fresh stream: empty text */
      }
      g_ss[i].used = 1; g_ss[i].obj = obj;
      g_ss[i].pos = 0; g_ss[i].eof = 0;
      ss_vtable(obj);
      return g_ss[i].str;
    }
}
/* Resolve a guest pointer to a stream entry.
 *
 * The guest may call through a base subobject, so an entry has to answer for
 * the whole [obj, obj+0x100) range -- but two DIFFERENT streams can live
 * closer than that on the guest stack (measured in renddx9's texture-list
 * parser 0x70006316: the outer istringstream at ebp-0x198 and the per-line one
 * at ebp-0xf8, 0xa0 apart).  The old rule (first entry whose window contains p)
 * resolved the inner stream to the OUTER entry: the inner ctor reset the outer
 * cursor and the inner dtor freed the outer slot, so getline stopped updating
 * the iostate bit the guest tests and the loop spun forever (17.8M
 * operator<() calls, constant esp).  Exact match wins, else the NEAREST entry
 * at or below p (its base subobject). */
/* Dump the text of a std::string in this exe's layout (debug: _Bx@+4,
 * _Mysize@+0x14, _Myres@+0x18), el=1 char / 2 wchar_t. */
static void ms_dump_txt(uint32_t o, unsigned el, char *out, size_t n){
    out[0] = 0;
    if (!o || !SIZE(o)) return;
    uint32_t sz = SIZE(o);
    if (sz > n - 1u) sz = (uint32_t)n - 1u;
    uint32_t d = DATA_EL(o, el);
    for (uint32_t i = 0; i < sz; i++){
        if (!mem_is_committed(d + i * el)) break;
        unsigned ch = el == 2 ? MR16(d + 2u * i) : MR8(d + i);
        out[i] = (ch >= 32 && ch < 127) ? (char)ch : '.';
    }
    out[sz] = 0;
}
/* (card t_97049c84) sonda do cursor de um istringstream da side table, para o
 * wrapper do splitter de argumentos do Console (bfh_easyweb.c, knob SDBG).
 * Devolve o `pos` e escreve em out o texto a partir do cursor. */
static int ss_slot(uint32_t p);
uint32_t ms_ss_probe(uint32_t obj, char *out, int n){
    if (out && n > 0) out[0] = 0;
    int ix = ss_slot(obj);
    if (ix < 0) return 0xFFFFFFFFu;
    if (out && n > 0){
        uint32_t tx = g_ss[ix].str, tn = tx ? SIZE(tx) : 0u;
        uint32_t tp = (tx && tn) ? DATA_EL(tx, 1) : 0u;
        int k = 0;
        for (uint32_t p = g_ss[ix].pos; p < tn && k < n - 1; p++, k++)
            out[k] = mem_is_committed(tp + p) ? (char)MR8(tp + p) : '.';
        out[k] = 0;
    }
    return g_ss[ix].pos;
}
/* (card t_a1092b67) tamanho do texto do stream (o `pos` sai de ms_ss_probe):
 * pos == tn e' o "fim do texto" que o splitter do Console testa. */
int ms_ss_tn(uint32_t obj){
    int ix = ss_slot(obj);
    if (ix < 0) return -1;
    { uint32_t tx = g_ss[ix].str; return (int)(tx ? SIZE(tx) : 0u); }
}
static int ss_slot(uint32_t p){
    int best = -1; uint32_t bd = 0x100u;
    for (int i = 0; i < SS_MAX; i++){
        if (!g_ss[i].used) continue;
        if (g_ss[i].obj == p) return i;
        if (p > g_ss[i].obj && p - g_ss[i].obj < bd){ bd = p - g_ss[i].obj; best = i; }
    }
    return best;
}
static uint32_t ss_find(uint32_t p){
    int i = ss_slot(p);
    if (i >= 0) return g_ss[i].str;
    { static int dbg=-1; static int n=0; if(dbg<0) dbg=getenv("SSDBG")?1:0;
      if(dbg && n++ < 12) fprintf(stderr,"[ss] MISS obj=%08x\n", p); }
    return 0;
}
static void ss_forget(uint32_t p){
    int i = ss_slot(p);
    if (i >= 0) g_ss[i].used = 0;
}
/* Exact-object lookup (no "nearest below" heuristic). */
static uint32_t ss_find_exact(uint32_t p){
    if (!p) return 0;
    for (int i = 0; i < SS_MAX; i++)
        if (g_ss[i].used && g_ss[i].obj == p) return g_ss[i].str;
    return 0;
}
/* (card t_5b4f909d) O `operator<<(ostream&, char const*)` INLINE do exe (0x402f3a)
 * resolve o streambuf pela VBTABLE do objeto:
 *     0x402f5f  mov (%esi),%eax        ; esi = ostream&
 *     0x402f61  mov 4(%eax),%eax       ; [vptr+4] = valor da vbtable
 *     0x402fda  mov 0x28(%eax,%esi,1),%ecx   ; streambuf = [B + obj + 0x28]
 * A nossa vtable falsa (ss_vtable) so preenche UMA pagina de slots, entao esse
 * `ecx` cai fora de qualquer stream registrado e `ss_find` erra -> sputn
 * devolve 0 -> badbit -> o ultimo segmento do caminho
 * ("/GamePlayObjects.con" no laco 0x5147aa..0x514819) era descartado.
 * Aqui, quando o ponteiro calculado nao resolve, caem-se os registradores que
 * AINDA seguram o ostream& no call site (0x402f58 faz `mov 0x8(%ebp),%esi`;
 * 0x402f7d/0x402f8b guardam o mesmo em ebx/edi) e, por ultimo, a pilha do
 * guest. */
static uint32_t ss_resolve_buf(CPU *c, uint32_t sb){
    uint32_t st = ss_find_exact(sb);
    if (st) return st;
    if ((st = ss_find_exact(c->esi)) != 0) return st;
    if ((st = ss_find_exact(c->edi)) != 0) return st;
    if ((st = ss_find_exact(c->ebx)) != 0) return st;
    st = ss_find(sb);                       /* o caminho antigo: base subobject */
    if (st) return st;
    for (uint32_t p = c->esp; p < c->esp + 0x200u; p += 4u){
        if (!mem_is_committed(p)) break;
        uint32_t v = MR32(p);
        if (v && (st = ss_find_exact(v)) != 0) return st;
    }
    return 0;
}
/* MSVC9's iostream state test in this exe (the getline loop at
 * 0x80de3d..0x80de47) is
 *      mov ecx,[this] ; mov ecx,[ecx+4] ; test byte [ecx+this+8],1
 * i.e. the guest dereferences a byte derived from the object's own first two
 * dwords.  The stream object is opaque to us, so instead of emulating
 * MSVC's vbtable we MIRROR the iostate bit into the exact byte the guest
 * will read, per stream (the address depends on `this`).  Without it the
 * test read a zeroed page, `eof` never became true and the .con parser
 * (0x80de28) spun forever -- measured with bfh_cpu_ptr() + gdb: guest
 * eip=0x0080de3d at 99% CPU. */
static void ss_state_bit(uint32_t obj, int on){
    if (!obj) return;
    for (int k = 0; k < 2; k++){
        uint32_t o = obj;
        if (k){ int ix = ss_slot(obj); if (ix < 0 || g_ss[ix].obj == obj) break;
                o = g_ss[ix].obj; }      /* also the canonical object's byte */
        uint32_t a = MR32(MR32(o) + 4u) + o + 8u;
        if (!mem_is_committed(a)){ mem_commit(a & ~4095u, 4096u); }
        if (mem_is_committed(a)){
            uint8_t v = MR8(a);
            /* bit0 = the "eof" the .con parser tests (0x80de3d tests `&1`);
             * bit1 = eofbit, which the GameServer loadLevel loop at 0x4e7f18
             * tests with `and cl,6` (eofbit|failbit).  Mirroring only bit0
             * left that loop with a permanent goodbit (card t_3f91fbec). */
            if (on) v |= 0x03u; else v &= (uint8_t)~0x03u;
            MR8(a) = v;
        }
    }
}
/* name helpers ------------------------------------------------------------- */
static int has(const char *n, const char *s){ return strstr(n, s) != 0; }
/* how many `I` (unsigned int) parameters follow `tok` in a mangled name:
 * 0 = (const _Elem *), 1 = (ptr, size_type), 2 = (ptr, size_type, size_type) */
static int str_has_I_after(const char *n, const char *tok){
    const char *p = strstr(n, tok);
    if (!p) return -1;
    int k = 0;
    for (p += strlen(tok); *p && *p != '@'; p++) if (*p == 'I') k++;
    return k;
}

/* A std::string object can never live in the import area.  A garbage `this`
 * used to be written to anyway, and one ?swap@ call with this = 0x12b9540 (the
 * IAT slot of the copy constructor) wrote 16 bytes over .idata and turned a bad
 * pointer into an unbootable cascade: the slot became 0, so every later call to
 * that import jumped to address 0.  Refuse such an object instead of writing. */
static int not_a_string(uint32_t p){
    return p >= 0x012b8000u && p < 0x012c3000u;      /* .idata + .rsrc */
}
/* A NARROW (char) string API handed a UTF-16 buffer keeps only the first
 * character: "bfheroes" arrives as L"bfheroes" -> bytes 62 00 66 00 ... ->
 * strlen = 1 -> "b".  That is exactly how the engine asked for
 * `mods\b\mod.desc`.  Flag it, with the caller, so the site gets fixed instead
 * of the symptom.  Off by default (BFH_WIDE2A=1). */
static void note_wide_given_narrow(const char *what, uint32_t p, uint32_t len, unsigned el){
    static int on = -1; static int shown = 0;
    if (on < 0) on = getenv("BFH_WIDE2A") ? 1 : 0;
    if (!on || shown > 24 || !p || el != 1 || len > 16) return;
    const uint8_t *b = (const uint8_t *)(g_mem + p);
    if (len == 0 || b[1] != 0 || b[2] == 0 || b[3] != 0) return;   /* not UTF-16 ASCII */
    char t[40]; uint32_t k = 0;
    while (k < 32 && b[2*k] && !b[2*k+1]) { t[k] = (char)b[2*k]; k++; }
    t[k] = 0;
    if (k < 2) return;
    shown++;
    fprintf(stderr, "[msvcp] %s: narrow API on a UTF-16 buffer (len=%u) \"%s\" from 0x%08x\n",
            what, len, t, g_ms_ret);
}
/* --- instrument: dump an object as raw words + both candidate basic_string
 * layouts (MSVC9 release = _Bx@0/_Mysize@16/_Myres@20 24 B; the debug-iterator
 * layout this exe uses = _Myproxy@0/_Bx@4/_Mysize@20/_Myres@24 28 B). */
static void dbg_obj(const char *tag, uint32_t a, unsigned el){
    if (!a){ fprintf(stderr, "[obj] %-22s (null)\n", tag); return; }
    fprintf(stderr, "[obj] %-22s @%08x  el=%u\n", tag, a, el);
    for (int i = -6; i < 12; i++){
        uint32_t p = a + 4u*(uint32_t)i;
        if (!mem_is_committed(p)){ fprintf(stderr, "[obj]   %08x: <unmapped>\n", p); continue; }
        char t[48]; int k = 0;
        for (; k < 16; k++){
            uint8_t b = MR8(p + (uint32_t)k);
            t[k] = (b >= 0x20 && b < 0x7f) ? (char)b : '.';
        }
        t[16] = 0;
        fprintf(stderr, "[obj]   %08x: %08x %08x %08x %08x  |%s|\n", p,
                MR32(p), MR32(p+4), MR32(p+8), MR32(p+12), t);
    }
    for (int shift = 0; shift <= 4; shift += 4){
        uint32_t base = a + (uint32_t)shift;
        uint32_t sz = MR32(base + 16u), rs = MR32(base + 20u);
        uint32_t ptr = MR32(base);
        const char *lay = shift ? "28B(debug)" : "24B(release)";
        fprintf(stderr, "[obj]   as %s: size=%u res=%u ptr=%08x", lay, sz, rs, ptr);
        if (rs >= str_min_heap(el) && sz <= 0x1000u && ptr && mem_is_committed(ptr)){
            char t[44]; uint32_t k = 0;
            for (; k < 40 && k < sz && mem_is_committed(ptr + k); k++){
                uint8_t b = MR8(ptr + k);
                t[k] = (b >= 0x20 && b < 0x7f) ? (char)b : '.';
            }
            t[k] = 0; fprintf(stderr, " text=\"%s\"", t);
        } else if (rs < str_min_heap(el) && sz <= 16u){
            char t[44]; uint32_t k = 0;
            for (; k < 16 && k <= sz && mem_is_committed(base + 4u + k); k++){
                uint8_t b = MR8(base + 4u + k);
                t[k] = (b >= 0x20 && b < 0x7f) ? (char)b : '.';
            }
            t[k] = 0; fprintf(stderr, " inline=\"%s\"", t);
        }
        fprintf(stderr, "\n");
    }
}
/* Does the text appear anywhere in the string arena?  Tells "the ctor never
 * ran" apart from "the ctor ran and wrote the object somewhere else". */
static void dbg_find_text(const char *txt, unsigned len){
    uint32_t hit = 0, n = 0;
    for (uint64_t p = STR_BASE; p + len < str_ptr && n < 3; p += 1u){
        if (!mem_is_committed((uint32_t)p)) continue;
        if (!memcmp(g_mem + p, txt, len)){ fprintf(stderr, "[obj]   text \"%s\" found at %08x\n", txt, (uint32_t)p); hit++; n++; }
    }
    if (!hit) fprintf(stderr, "[obj]   text \"%s\" NOT in the arena\n", txt);
}
/* Dump the SwiffPlayer IAT slots around the two MSVCP90 imports used by
 * initDll's "build a std::string and ask the registry for it" sequence, so the
 * binding can be checked against gen/swf/impargs.c. */
typedef struct { uint32_t iat; const char *dll; const char *name; int nargs; } ImpEntX;
extern const ImpEntX g_swf_imp[];
extern const uint32_t g_swf_imp_count;
uint32_t module_imp_first(int m);
static void dbg_iat(void){
    uint32_t first = module_imp_first(3);
    fprintf(stderr, "[iat] module 3 first_imp_index=%u imp_count=%u\n", first, g_swf_imp_count);
    for (uint32_t j = 0; j < g_swf_imp_count; j++){
        if (g_swf_imp[j].iat < 0x7064c640u || g_swf_imp[j].iat > 0x7064c664u) continue;
        uint32_t slot = MR32(g_swf_imp[j].iat);
        fprintf(stderr, "[iat] slot %08x = %08x (want %08x = IMP_MAGIC+%u)  j=%-3u nargs=%d %-30.30s %s\n",
                g_swf_imp[j].iat, slot, 0xF0000000u + first + j, first + j, j, g_swf_imp[j].nargs,
                g_swf_imp[j].dll, g_swf_imp[j].name);
    }
}
/* STRWATCH=hhhhhhhh: log every MSVCP90 call that mentions one object. */
static void str_watch(CPU *c, const char *n){
    static uint32_t w = 0; static int got = 0;
    if (!got){ got = 1; { const char *e = getenv("STRWATCH"); if (e) w = (uint32_t)strtoul(e, 0, 16); } }
    if (!w) return;
    uint32_t a0 = MR32(c->esp), a1 = MR32(c->esp + 4), a2 = MR32(c->esp + 8);
    if (c->ecx != w && a0 != w && a1 != w && a2 != w) return;
    fprintf(stderr, "[strw] %-46.46s this=%08x a0=%08x a1=%08x a2=%08x ret=%08x nargs=%u\n",
            n, c->ecx, a0, a1, a2, c->eip, g_ms_nargs);
    if (c->ecx == w) dbg_obj("watched", w, 1);
}
static void warn_bad_obj(uint32_t p, const char *n){
    static int warned = 0;
    if (warned++) return;
    fprintf(stderr, "[msvcp90] refusing string object at 0x%08x (import area): %s\n", p, n);
}

/* ---- strstreambuf + basic_istream over a GUEST text buffer ---------------
 * (card t_72b2f2fc) RendDX9 parses the .dif font metrics through a memory
 * stream it builds for itself.  The file is plain TEXT (measured, byte for
 * byte, from mods/bfheroes/Fonts/westCounter_22.dif):
 *
 *     header\r\n2\r\nCentury Gothic\r\n512\r\n512\r\n27.000000\r\n
 *     glyphs\r\n328\r\n32\t-5.000000\t0.125000\t15.000000\t18\t0\t-4\t-2\t-6\r\n…
 *
 * and the loader (0x1014e423) hands it to the wrapper built at 0x1014aca6:
 *
 *      [obj]      = 0x1037c240                ; its own vbtable, dword[1]=0x5c
 *      [obj+8]    = strstreambuf(ptr, size)   ; IAT 0x1046bd38
 *      [obj]      = basic_istream(sb, bool)   ; IAT 0x1046bd3c
 *      [obj+0x5c] = basic_istream vtable      ; IAT 0x1046bd48's value
 *
 * then reads with  >>string (0x1046bcb8), >>int (0x1046bd18) and >>float
 * (0x1046bca8), and tests the basic_ios iostate byte at
 *      obj + [obj+4] + 8   ==  obj + 0x5c + 8
 * (the very mirror `ss_state_bit` already keeps for the .con istringstream
 * parser).  The tokens are compared against "header"/"kerning"/"glyphs"
 * (literals at 0x1039afb4/bc/c4, `?compare@…QBEHIIPBDI` at 0x101ee53b).
 *
 * This is NOT a basic_stringstream: the text is the guest's buffer (the packed
 * .dif), so the per-stream table stores {data,size,cursor} and every extraction
 * walks the guest bytes.  Before this, the two ctors and the strstreambuf dtor
 * were UNIMPLEMENTED, `>>string` was a silent no-op, the token stayed empty, no
 * case matched, and the run spun in a std::map comparator (`??$?M right
 * operand 0x0000000c`) until the gate timeout.
 */
#define MS_MAX 16
typedef struct {
    uint32_t obj;        /* the guest object: strstreambuf or basic_istream */
    uint32_t data;       /* strstreambuf entry: guest pointer to the text */
    uint32_t size;       /*               and its length in bytes */
    uint32_t pos;        /* stream entry: read cursor */
    uint32_t sb;         /* stream entry: the streambuf it was built on */
    int eof, fail;
    unsigned char bound, kind, used;   /* kind 1 = strstreambuf, 2 = istream */
} memstream_t;
static memstream_t g_ms[MS_MAX];

static int ms_space(int ch){
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
}
static memstream_t *ms_slot_get(uint32_t obj, int kind){
    for (int i = 0; i < MS_MAX; i++)
        if (g_ms[i].used && g_ms[i].obj == obj && (kind == 0 || g_ms[i].kind == (unsigned char)kind))
            return &g_ms[i];
    return 0;
}
static memstream_t *ms_slot_new(uint32_t obj, int kind){
    memstream_t *e = ms_slot_get(obj, 0);
    if (!e) for (int i = 0; i < MS_MAX; i++) if (!g_ms[i].used){ e = &g_ms[i]; break; }
    if (!e){ static int n = 0; if (n++ < 3) fprintf(stderr, "[memstream] side table full (%d slots)\n", MS_MAX);
             return 0; }
    memset(e, 0, sizeof *e);
    e->used = 1; e->obj = obj; e->kind = (unsigned char)kind;
    return e;
}
static void ms_slot_drop(uint32_t obj){ memstream_t *e = ms_slot_get(obj, 0); if (e) e->used = 0; }
/* The stream may be constructed before its streambuf (measured order at
 * 0x1014acea/0x1014ad07), so the binding is resolved lazily. */
static memstream_t *ms_stream(uint32_t obj){
    memstream_t *e = ms_slot_get(obj, 2);
    if (!e) return 0;
    if (!e->bound && e->sb){
        memstream_t *b = ms_slot_get(e->sb, 1);
        if (b && b->bound){ e->data = b->data; e->size = b->size; e->bound = 1; }
    }
    return e->bound ? e : 0;
}
static int ms_peek(memstream_t *e, uint32_t off){
    uint32_t i = e->pos + off;
    if (!e->bound || i >= e->size || !mem_is_committed(e->data + i)) return -1;
    return (int)MR8(e->data + i);
}
static void ms_state(memstream_t *e){
    if (ms_peek(e, 0) < 0) e->eof = 1;
    ss_state_bit(e->obj, e->eof);          /* the byte the guest's loop tests */
}
static void ms_skip_ws(memstream_t *e){ int ch; while ((ch = ms_peek(e, 0)) >= 0 && ms_space(ch)) e->pos++; }
static void ms_log(const char *what, memstream_t *e, uint32_t obj, const char *txt){
    static int on = -1; static int n = 0;
    if (on < 0) on = getenv("MSSTREAM") ? 1 : 0;
    if (!on || n >= 80) return;
    n++;
    fprintf(stderr, "[mstream] %-8s obj=%08x pos=%u/%u eof=%d fail=%d %s%s\n",
            what, obj, e->pos, e->size, e->eof, e->fail,
            txt ? "text=\"" : "", txt ? txt : "");
}
/* One numeric extraction.  MSVC's num_get skips leading whitespace, takes as
 * many characters as can belong to the number and leaves the rest in place, so
 * the cursor advances by strtol/strtod's `end`, not by the token length. */
static void ms_numeric(memstream_t *e, uint32_t dst, const char *n){
    char buf[80]; uint32_t k = 0; char *end = buf;
    ms_skip_ws(e);
    while (k + 1u < sizeof buf){ int ch = ms_peek(e, k); if (ch < 0) break; buf[k++] = (char)ch; }
    buf[k] = 0;
    if (has(n, "AAM@Z")){                       /* float  */
        double v = strtod(buf, &end);
        if (end == buf) e->fail = 1; else MRF32(dst) = (float)v;
    } else if (has(n, "AAN@Z") || has(n, "AAO@Z")){   /* double / long double */
        double v = strtod(buf, &end);
        if (end == buf) e->fail = 1; else MRF64(dst) = v;
    } else {                                    /* integer forms */
        long long v = strtoll(buf, &end, 10);
        if (end == buf) e->fail = 1;
        else if (has(n, "AA_N@Z"))                 MR8(dst)  = (uint8_t)(v ? 1 : 0);
        else if (has(n, "AAG@Z"))                  MR16(dst) = (uint16_t)v;
        else if (has(n, "AA_J@Z") || has(n, "AA_K@Z") || has(n, "AAPAX@Z"))
            MR32(dst) = (uint32_t)((unsigned long long)v & 0xFFFFFFFFu),
            MR32(dst + 4u) = (uint32_t)(((unsigned long long)v) >> 32);
        else                                       MR32(dst) = (uint32_t)v;
    }
    e->pos += (uint32_t)(end - buf);
    ms_state(e);
    ms_log(">>num", e, e->obj, buf);
}
/* operator>>(istream&, string&): skip whitespace, take the token up to the
 * next whitespace (which is NOT consumed) and REPLACE the target's text. */
static void ms_token(memstream_t *e, uint32_t str){
    uint32_t n = 0;
    ms_skip_ws(e);
    while (ms_peek(e, n) >= 0 && !ms_space(ms_peek(e, n))) n++;
    /* (card t_33e73ec6) TEXDBG: o parser de .tai (RendDX9 TextureAtlas.cpp,
     * 0x10034dfd/0x10034e27) le' DOIS tokens com ?operator>>(istream&,string&)
     * e o segundo (o caminho do atlas) chega ao TextureManager::getTexture ja'
     * SEM o basename ("Objects/Effects/Decals/Textures/Atlas/").  Imprimir o
     * token CRU diz se o corte aconteceu aqui (HLE) ou depois (codigo do
     * engine). */
    { static int on = -1;
      if (on < 0) on = getenv("TEXDBG") ? 1 : 0;
      if (on && n && e && e->data){
          uint32_t k; int hit = 0;
          for (k = 0; k + 4u <= n; k++){
              if (!mem_is_committed(e->data + e->pos + k)) break;
              if (!memcmp(g_mem + e->data + e->pos + k, ".dds", 4)) { hit = 1; break; } }
          if (hit){
              char t[120]; uint32_t k2 = 0;
              for (; k2 < n && k2 < sizeof t - 1u; k2++){
                  uint8_t ch = mem_is_committed(e->data + e->pos + k2) ? MR8(e->data + e->pos + k2) : 0;
                  t[k2] = (ch >= 32 && ch < 127) ? (char)ch : '.';
              }
              t[k2] = 0;
              fprintf(stderr, "[tex] token(%u) \"%s\" -> obj=%08x pos=%u/%u\n", n, t, str, e->pos, e->size);
              fflush(stderr); } } }
    if (n){
        if (str) str_assign(str, g_mem + e->data + e->pos, n, 1);
        e->pos += n;
        ms_log(">>string", e, e->obj, (const char *)(g_mem + e->data + e->pos - n));
    } else {
        if (str) str_assign(str, "", 0, 1);
        e->fail = 1;
        ms_log(">>string", e, e->obj, "<empty>");
    }
    ms_state(e);
}
/* Every stream method that maps onto this table.  Returns 1 when handled.
 * Objects that are NOT in the table fall through to the stringstream path, so
 * the .con/settings parser (side table g_ss) is untouched. */
static int ms_stream_call(CPU *c, const char *n){
    uint32_t self = c->ecx;
    if (has(n, "@GU")) return 0;                       /* only the char streams */
    /* --- std::strstreambuf ------------------------------------------------ */
    if (has(n, "strstreambuf")){
        if (!strncmp(n, "??0", 3)){
            uint32_t p; int32_t sz; memstream_t *e;
            if (!self) return 0;
            p = MR32(c->esp); sz = (int32_t)MR32(c->esp + 4);
            e = ms_slot_new(self, 1);
            if (e){
                if (sz < 0){         /* NUL-terminated form: measure, as MSVC does */
                    uint32_t k = 0;
                    while (k < 0x00400000u && mem_is_committed(p + k) && MR8(p + k)) k++;
                    sz = (int32_t)k;
                }
                e->data = p; e->size = (uint32_t)sz;
                e->bound = (p && sz >= 0 && mem_is_committed(p)) ? 1 : 0;
                { static int on = -1; if (on < 0) on = getenv("MSSTREAM") ? 1 : 0;
                  if (on) fprintf(stderr, "[mstream] strstreambuf obj=%08x buf=%08x size=%d\n",
                                  self, p, sz); }
            }
            c->eax = self; return 1;
        }
        if (!strncmp(n, "??1", 3) || !strncmp(n, "??_D", 4)){ ms_slot_drop(self); c->eax = 0; return 1; }
        c->eax = self; return 1;      /* _Init/_Tidy/freeze: the buffer is foreign */
    }
    /* --- basic_istream(streambuf*, bool[, bool]) -------------------------- */
    if (has(n, "basic_istream") && !strncmp(n, "??0", 3)){
        memstream_t *e;
        if (!self || !has(n, "PAV?$basic_streambuf@")) return 0;
        e = ms_slot_new(self, 2);
        if (!e) return 0;
        e->sb = MR32(c->esp);
        { static int on = -1; if (on < 0) on = getenv("MSSTREAM") ? 1 : 0;
          if (on) fprintf(stderr, "[mstream] istream obj=%08x <- streambuf %08x\n", self, e->sb); }
        c->eax = self; return 1;
    }
    if ((has(n, "basic_istream") || has(n, "basic_ios@") || has(n, "basic_iostream"))
        && (!strncmp(n, "??1", 3) || !strncmp(n, "??_D", 4))){
        if (!ms_slot_get(self, 2)) return 0;           /* a stringstream's dtor */
        ms_slot_drop(self); c->eax = 0; return 1;
    }
    if (has(n, "_Ios_base_dtor")){ c->eax = 0; return 1; }
    /* --- extractions ------------------------------------------------------ */
    if (!strncmp(n, "??$?5", 5)){                      /* free operator>> */
        uint32_t is = MR32(c->esp), arg = MR32(c->esp + 4);
        memstream_t *e = ms_stream(is);
        if (!e) return 0;
        if (has(n, "basic_string")) ms_token(e, arg);
        else if (has(n, "AAD@Z")){
            /* operator>>(stream, char&) is a FORMATTED extraction: its sentry
             * skips leading whitespace (measured consequence: the .dif header
             * handler reads >>uint(2) then >>char, which must land on the 'C'
             * of the next line, NOT on the '\r'; without the skip, getline
             * returned "\r" as the font name and every following number
             * failed to parse). */
            int ch;
            ms_skip_ws(e);
            ch = ms_peek(e, 0);
            if (ch < 0) e->fail = 1; else { MR8(arg) = (uint8_t)ch; e->pos++; }
            ms_state(e); ms_log(">>char", e, is, 0);
        } else return 0;
        c->eax = is; return 1;
    }
    if (has(n, "??5?$basic_istream")){                 /* member operator>> */
        memstream_t *e = ms_stream(self);
        if (!e) return 0;
        ms_numeric(e, MR32(c->esp), n);
        c->eax = self; return 1;
    }
    if (has(n, "?getline@") && has(n, "basic_istream")){
        memstream_t *e = ms_stream(self);
        uint32_t buf, cnt; int delim, ch;
        if (!e) return 0;
        buf = MR32(c->esp); cnt = (uint32_t)(int32_t)MR32(c->esp + 4);
        delim = has(n, "@PADHD@Z") ? (int)MR32(c->esp + 8) : '\n';
        if (buf && cnt){
            uint32_t i = 0;
            mem_commit(buf, cnt);
            while (i + 1u < cnt && (ch = ms_peek(e, 0)) >= 0){
                e->pos++;
                if (ch == delim) break;
                MR8(buf + i) = (uint8_t)ch; i++;
            }
            MR8(buf + i) = 0;
            /* (card t_5b4f909d) CONDBG=1: idem ao handler do side table --
             * filtra as linhas que criam/registram objeto. */
            { static int cd = -1;
              if (cd < 0) cd = getenv("CONDBG") ? 1 : 0;
              if (cd && i >= 4){
                  char t[160]; uint32_t k = 0;
                  for (; k < i && k < sizeof t - 1u; k++){
                      unsigned chh = MR8(buf + k);
                      t[k] = (chh >= 32 && chh < 127) ? (char)chh : '.';
                  }
                  t[k] = 0;
                  if (strstr(t, "Object") || strstr(t, "Create") ||
                      strstr(t, "create") || strstr(t, "Template")){
                      static int n = 0;
                      if (n++ < 5000) fprintf(stderr, "[con-ms] line \"%s\"\n", t);
                  } } }
        }
        ms_state(e); ms_log("getline", e, self, 0);
        c->eax = self; return 1;
    }
    if (has(n, "?get@") && has(n, "basic_istream") && has(n, "AAD@Z")){
        memstream_t *e = ms_stream(self);
        int ch;
        if (!e) return 0;
        ch = ms_peek(e, 0);
        if (ch < 0) e->fail = 1; else { uint32_t d = MR32(c->esp); MR8(d) = (uint8_t)ch; e->pos++; }
        ms_state(e); ms_log("get", e, self, 0);
        c->eax = self; return 1;
    }
    if (has(n, "?tellg@")){                            /* returns fpos by value */
        memstream_t *e = ms_stream(self);
        uint32_t ret;
        if (!e) return 0;
        ret = MR32(c->esp);
        if (ret){ if (!mem_is_committed(ret)) mem_commit(ret, 16);
                  MR32(ret) = e->pos; MR32(ret + 4u) = 0; MR32(ret + 8u) = 0; c->eax = ret; }
        else c->eax = 0;
        return 1;
    }
    if (has(n, "?putback@")){
        memstream_t *e = ms_stream(self);
        if (!e) return 0;
        if (e->pos) e->pos--;
        e->eof = 0; ms_state(e); ms_log("putback", e, self, 0);
        c->eax = self; return 1;
    }
    return 0;
}
/* element width of the string type a mangled name mentions (1 = char) */

/* Returns 1 when the call was handled (c->eax set), 0 when it is not ours. */
int msvcp90_call(CPU *c, const char *n){
    if (n[0] != '?') return 0;
    /* (card t_ecf4d30e) OBSERVACAO, nao correcao: `?swap@?$basic_string@…` cai em
     * "[hle] UNIMPLEMENTED MSVCP90.dll!?swap@…" (medido: primeira chamada de
     * 0x7002d02b, o lift do RendDX9) e o handler do fim deste arquivo nao e'
     * alcancado.  Um handler no TOPO foi tentado e REVERTIDO: ele trocava
     * objetos mesmo quando o 1o "argumento" nao era string (a tabela gerada
     * pode deixar nargs=0 nessa import, e ai [esp] e' o endereco de retorno) e
     * com `this` fora da area de string estourava a guarda `not_a_string` ->
     * boot quebrado (medido: `guest exit(666)` com 48 929 import calls contra o
     * baseline `exit(0)` com 21 724 980).  Alem disso, com o handler ativo o
     * `[heap] BIG alloc` do RendDX9 continuou igual (19,6 -> 148,8 MB), logo o
     * crescimento do buffer NAO era o swap.  Fica como pista do proximo card. */
    /* ---- streambuf / stream primitives, before the string gate ----------
     * The exe carries its own (inline) `operator<<(ostream&,const char*)`,
     * which writes the text one byte at a time through
     * `basic_streambuf::sputc` and pads it `width()` times with `fill()`.
     * Neither of those belongs to a type matched by the gate below, so both
     * stayed UNIMPLEMENTED -- and the stub answer 0 is "not EOF", so the
     * padding loop ran the *garbage* width the fake stream object carries
     * (measured on the dedicated-server banner: `sputc` 1.8M times in 15 s,
     * guest eip pinned at 0x00402fc6, ebx = 0x05a634ef ~ 95M iterations).
     * Answering EOF (`-1`, what a full streambuf does) sets badbit on the
     * first byte and the caller's loop ends immediately.  The `_Lock`/_Osfx/
     * flush/uncaught_exception companions are pure CRT state: no-ops that
     * return what their signature promises (`this` for flush). */
    if (strstr(n, "?sputc@?$basic_streambuf@") || strstr(n, "?sputn@?$basic_streambuf@")){
        /* card t_a57c9794: `?sputn@` e' um FORWARDER de 15 bytes
         * (`mov eax,[ecx] ; jmp [eax+0x20]` -> ?xsputn@), e o ?xsputn@ do
         * msvcp90.dll termina em `ret 8` (medido: rva 0x7519, `ret 8` em
         * 0x7595) porque o exe empurra 2 dwords em 0x402fdf/0x402fe0 -- o unico
         * call site de ?sputn@ no bfheroes.exe e' 0x402fe2.  A tabela gerada
         * deixa nargs=0 (o gerador nao le epilogo de forwarder virtual), e sem
         * o pop o frame de quem chama fica 8 bytes torto: medido, o
         * `__SEH_epilog4` de `operator<<(ostream&, char const*)` (0x402f3a)
         * restaura ebx/esi/edi dos slots errados e o `startLevel` perde
         * `this` = ebx (0x122a8110 -> 0x011dbcf0 -> 0x14), e o
         * `[eax+0x374]` do loadTemplates acaba lendo 0.
         * Fica atras de knob porque com o pop o FRONT END vai um passo alem no
         * shutdown e morre em 0x4024c0 (ebp=1, esp=0x10, `or [ebp-4],-1`
         * depois de `[0x11df2c0]->vt+0x28`): o baseline sem env tem de
         * continuar `exit 0` / 0 SIGSEGV.  Knob: LVLSTACK=1. */
        { static int on = -1; if (on < 0) on = getenv("LVLSTACK") ? 1 : 0;
          if (on && strstr(n, "?sputn@")){ c->eax = 0xFFFFFFFFu;
                                           c->esp += 8u;      /* xsputn ret 8 */
                                           return 1; } }
        /* (card t_698a6c10) O sputn TEM de escrever e devolver o numero de
         * caracteres.  O `operator<<(basic_ostream&, char const*)` INLINE do
         * proprio exe (0x402f3a, unico call site de ?sputn@ = 0x402fe2) faz
         *   cmp eax,edi (n) ; je ok ; senao |= badbit
         * e com -1 o stream entra em badbit e o sufixo NUNCA e' escrito:
         * medido no laco 0x5147aa..0x514819, onde
         *   oss << prefixo << "GameModes/gpm_tdm/" << (short)N << "/GamePlayObjects.con"
         * produzia so "Levels/seaside_skirmish/GameModes/gpm_tdm/16" -- o
         * "/GamePlayObjects.con" era descartado na escrita que falhava.
         * O callee real (?xsputn@ do msvcp90) termina em `ret 8`, logo o pop
         * tambem e' necessario: sem ele o frame de 0x402f3a fica 8 bytes
         * torto e o __SEH_epilog4 restaura ebx/esi/edi dos slots errados
         * (o startLevel perde `this`).  O texto vai para o side table do
         * stream, resolvido pelo endereco do streambuf (subobjeto do mesmo
         * objeto que o ctor do ostringstream registrou). */
        if (strstr(n, "?sputn@")){
            uint32_t sb = c->ecx, s = MR32(c->esp), cnt = MR32(c->esp + 4u);
            uint32_t st = ss_resolve_buf(c, sb);
            /* (card t_5b4f909d) SONDA DIRETA do ultimo segmento do caminho:
             * sem knob, 1 linha por ocorrencia -- e' o que diz se o
             * `operator<<(ostream&, char const*)` inline (0x402f3a) chegou aqui. */
            if (cnt == 20u && s && mem_is_committed(s) &&
                !memcmp(g_mem + s, "/GamePlayObjects.con", 20)){
                static int k; if (k < 12){ k++;
                    fprintf(stderr, "[probe] sputn LAST(%u) ecx=%08x esi=%08x st=%08x ret=%08x\n",
                            cnt, sb, c->esi, st, c->eip); fflush(stderr); } }
            { static int dbg=-1; static int n2=0; if(dbg<0) dbg=getenv("SSDBG")?1:0;
              if(dbg && c->eip == 0x00402fe8u && n2++ < 80)
                  fprintf(stderr,"[ss] sputn ret=%08x ecx=%08x esi=%08x edi=%08x ebx=%08x st=%08x n=%u txt=\"%.32s\"\n",
                          c->eip, sb, c->esi, c->edi, c->ebx, st, cnt,
                          (s && cnt && cnt < 0x00100000u) ? (const char *)(g_mem + s) : ""); }
            if (st && s && cnt && cnt < 0x00100000u){ str_append(st, g_mem + s, cnt, 1); c->eax = cnt; }
            else c->eax = 0;
            g_ms_ret = c->eip; g_ms_self = sb;
            c->esp += 8u;                            /* ?xsputn@ -> ret 8 */
            return 1; }
        c->eax = 0xFFFFFFFFu;                       /* EOF / 0 chars written */
        return 1; }
    if (strstr(n, "?_Lock@_Mutex@std@@") || strstr(n, "?_Unlock@_Mutex@std@@")){
        c->eax = 0; return 1; }
    if (strstr(n, "?flush@?$basic_ostream@")){ c->eax = c->ecx; return 1; }
    if (strstr(n, "?_Osfx@?$basic_ostream@")){ c->eax = 0; return 1; }
    if (!strcmp(n, "?uncaught_exception@std@@YA_NXZ")){ c->eax = 0; return 1; }
    g_ms_ret = c->eip; g_ms_self = c->ecx; g_ms_name = n;
    /* (card t_ea9ec990) O fault rip `msvcp90_call+0x59d` (996 repeticoes,
     * msvcp90_call <- msvcp_guarded <- win32_call <- di_inner <-
     * dispatch_indirect) e' a leitura de `SIZE(c->ecx)` = MR32(ecx+20) ABAIXO,
     * cujos argumentos sao avaliados mesmo com o log desligado: quando o guest
     * chama o import com `this` fora da memoria mapeada (argumento podre de um
     * CRT `_s`), o probe e' que estoura.  Aqui o probe nomeia o import e os
     * quatro argumentos crus (dst/dstsz/src/count) e nao le o objeto. */
    if (!mem_is_committed(c->ecx) || !mem_is_committed(c->ecx + 24u)){
        static int nb = 0;
        if (nb < 60){ nb++;
            fprintf(stderr, "[ms-badthis] name=\"%s\" eip=%08x this=%08x esp=%08x"
                            " a0(dst)=%08x a1(dstsz)=%08x a2(src)=%08x a3(count)=%08x\n",
                    n, c->eip, c->ecx, c->esp,
                    mem_is_committed(c->esp) ? MR32(c->esp) : 0u,
                    mem_is_committed(c->esp + 4u) ? MR32(c->esp + 4u) : 0u,
                    mem_is_committed(c->esp + 8u) ? MR32(c->esp + 8u) : 0u,
                    mem_is_committed(c->esp + 12u) ? MR32(c->esp + 12u) : 0u); }
    } else
    msvdbg_note("#%-3d %-38.38s this=%08x sz=%u esp=%08x a0=%08x ret=%08x n=%u",
                g_msring_n, n, c->ecx, SIZE(c->ecx), c->esp, MR32(c->esp + 4), c->eip, g_ms_nargs);
    str_watch(c, n);
    /* MSVDBG=hhhhhhhh: trace every MSVCP90 method called from that return
     * address (self, size, and the first stack arguments). */
    { static const char *w = 0; static int got = 0;
      if (!got){ got = 1; w = getenv("MSVDBG"); }
      if (w && (uint32_t)strtoul(w, 0, 16) == c->eip){
          fprintf(stderr, "[msvdbg] %-70.70s self=%08x sz=%u res=%u a0=%08x a1=%08x a2=%08x"
                          " esp=%08x ebp=%08x eax=%08x ebx=%08x esi=%08x edi=%08x\n",
                  n, c->ecx, SIZE(c->ecx), RES(c->ecx), MR32(c->esp), MR32(c->esp+4), MR32(c->esp+8),
                  c->esp, c->ebp, c->eax, c->ebx, c->esi, c->edi); } }
    /* std::allocator<T>::allocate / deallocate: the wstring paths call them
     * directly (not through basic_string).  A bump from this file's arena;
     * deallocate is a no-op for the same reason the string dtors are. */
    if (has(n, "?allocate@?$allocator@")){
        uint32_t cnt = MR32(c->esp);
        unsigned el2 = has(n, "?$allocator@G@") ? 2u : 1u;
        uint32_t bytes = (cnt * el2 + 15u) & ~15u;
        if (!bytes || cnt > 0x00100000u) bytes = 16;
        if (str_ptr + bytes > STR_TOP) { str_arena_full(bytes); c->eax = 0; return 1; }
        uint32_t p = (uint32_t)str_ptr; str_ptr += bytes; str_bytes += bytes;
        mem_commit(p, bytes); memset(g_mem + p, 0, bytes);
        c->eax = p; return 1;
    }
    if (has(n, "?deallocate@?$allocator@")){ c->eax = 0; return 1; }
    if (!has(n, "basic_string") && !has(n, "stringstream") && !has(n, "basic_ostream")
        && !has(n, "basic_istream") && !has(n, "basic_iostream") && !has(n, "basic_ios")
        && !has(n, "strstreambuf") && !has(n, "ios_base"))
        return 0;
    unsigned el = has(n, "basic_string@GU") ? 2u : 1u;
    uint32_t self = c->ecx;
    /* strstreambuf/basic_istream over a guest text buffer (the .dif font
     * parser): handled before the gate below because the free operator>>
     * overloads are __cdecl and carry no meaningful ecx. */
    if (ms_stream_call(c, n)) return 1;
    /* operator+ and the comparison functors (??$?M/8/9/O) are __cdecl free
     * functions: `this` is meaningless there, everything arrives on the stack.
     * Requiring ecx dropped them, and a std::map<string,...> needs ??$?M. */
    int cdecl_op = has(n, "??$?M") || has(n, "??$?8") || has(n, "??$?9") || has(n, "??$?O") || has(n, "??$?H")
                || has(n, "??$?6");   /* t_698a6c10: operator<< LIVRE e' cdecl */
    if (!cdecl_op){
        if (!self) return 0;
        if (not_a_string(self)){ warn_bad_obj(self, n); c->eax = self; return 1; }
    }
    /* ---- basic_stringstream / basic_*stream (minimal HLE) ---------------
     * The engine formats ids and keys with `std::stringstream`, and the CRT's
     * /GS path destroys one right after the launch check: with no ctor the
     * object had `[obj] == 0`, `call [eax+0x40]` went to address 0, the
     * dispatch swallowed it and the process died in
     * TerminateProcess(0xC0000409) (STATUS_STACK_BUFFER_OVERRUN).
     * The object is opaque to the guest, so a side table (object range -> text)
     * plus a fake primary vtable whose slots all land in one stub is enough;
     * `str()` hands the text back as a std::string. */
    if (has(n, "stringstream") || has(n, "basic_ostream") || has(n, "basic_istream")
        || has(n, "basic_iostream") || has(n, "basic_stringbuf") || has(n, "basic_ios")){
        { static int dbg = -1;                        /* card t_926a4937 */
          if (dbg < 0) dbg = getenv("MSDBG2") ? 1 : 0;
          if (dbg) fprintf(stderr, "[ms2] ss-branch self=0x%08x name=%s\n", c->ecx, n); }
        if (!strncmp(n, "??0", 3)){                       /* ctor */
            /* only the stream itself owns the side-table entry and the fake
             * primary vptr: the base subobjects (basic_ios/ostream/istream/
             * stringbuf) are constructed into the same block and writing a vptr
             * at their offsets would break the vbtable arithmetic.
             * `stringstream` also matches basic_istringstream / basic_ostringstream
             * (they are "i"/"o" + "stringstream"); the earlier test looked for
             * the literal "basic_stringstream" and therefore missed
             * basic_istringstream entirely -- the ctor stayed UNIMPLEMENTED and
             * the settings parser (0x80da32) had a stream with no vtable. */
            if (has(n, "stringstream")){
                uint32_t st = ss_register(self);
                /* basic_istringstream(const string&, int): seed the text. */
                if (st && has(n, "ABV?$basic_string@D")){
                    uint32_t src = MR32(c->esp);
                    if (src) str_copy(st, src, 1);
                    { static int dbg = -1;                 /* card t_926a4937 */
                      if (dbg < 0) dbg = getenv("MSDBG2") ? 1 : 0;
                      if (dbg) fprintf(stderr, "[ms2] istringstream ctor self=0x%08x src=0x%08x "
                                               "src{size=%u res=%u} st=0x%08x text{size=%u} \"%.*s\"\n",
                                       self, src, src ? SIZE(src) : 0u, src ? RES(src) : 0u, st,
                                       SIZE(st), (int)(SIZE(st) > 48u ? 48u : SIZE(st)),
                                       (const char *)(g_mem + DATA_EL(st, 1))); }
                }
                { int ix = ss_slot(self); if (ix >= 0){ g_ss[ix].pos = 0; g_ss[ix].eof = 0; } }
                ss_state_bit(self, 0);            /* fresh stream = goodbit */
            }
            c->eax = self; return 1;
        }
        if (!strncmp(n, "??_D", 4) || !strncmp(n, "??1", 3)){   /* vbase dtor / dtor */
            ss_forget(self); c->eax = 0; return 1;
        }
        /* (card t_698a6c10) operator<< LIVRE com std::string / const char*
         *   ??$?6DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA…AAV10@ABV…  ->  (ostream&, string const&)
         *   ??$?6U?$char_traits@D@std@@@std@@YA…AAV10@PBD@Z                  ->  (ostream&, const char*)
         * Sao __cdecl: o ostream vem em [esp] e o operando em [esp+4]; `this`
         * (ecx) nao significa nada.  NAO havia handler: caia no `return 1`
         * final do bloco, sem escrever nada e devolvendo eax intocado.
         * Consequencia MEDIDA (R323, exe bfheroes.exe @0x5147d8/0x5147e1): o
         * laco de enumeracao de GamePlayObjects escreve
         *     oss << <prefixo> << "GameModes/gpm_tdm/" << (short)N << "/GamePlayObjects.con";
         * e so o `<< (short)` (membro ??6…F@Z, tratado abaixo) chegava ao
         * texto -- por isso `FileManager::open` recebia path="16". */
        if (!strncmp(n, "??$?6", 5)){
            uint32_t os  = MR32(c->esp);
            uint32_t arg = MR32(c->esp + 4u);
            uint32_t st  = ss_find(os);
            if (st && arg){
                if (has(n, "basic_string")){
                    if (str_valid(arg, 1))
                        str_append(st, g_mem + DATA_EL(arg, 1), SIZE(arg), 1);
                } else {
                    const char *p = (const char *)(g_mem + arg);
                    str_append(st, p, (uint32_t)strlen(p), 1);
                }
            }
            c->eax = os; return 1;
        }
        if (!strncmp(n, "??6", 3)){                       /* operator<< */
            uint32_t st = ss_find(self);
            if (st){
                uint32_t a0 = MR32(c->esp);
                char buf[64]; int len = -1;
                if (has(n, "@PBD@Z") || has(n, "@PBG@Z")){
                    if (a0) { str_append(st, g_mem + a0, (uint32_t)strlen((const char *)(g_mem + a0)), 1); }
                    len = 0;
                } else if (has(n, "@ABV") && has(n, "basic_string")){
                    if (a0) str_append(st, g_mem + DATA_EL(a0, 1), SIZE(a0), 1);
                    len = 0;
                } else if (has(n, "@M@Z") || has(n, "@N@Z")){
                    double v = has(n, "@M@Z") ? (double)MRF32(c->esp) : MRF64(c->esp);
                    len = snprintf(buf, sizeof buf, "%g", v);
                } else if (has(n, "@D@Z")){
                    char ch = (char)(a0 & 0xFF); str_append(st, &ch, 1, 1); len = 0;
                } else if (has(n, "@_J@Z") || has(n, "@_K@Z")){
                    len = snprintf(buf, sizeof buf, has(n, "@_J@Z") ? "%lld" : "%llu",
                                   has(n, "@_J@Z") ? (long long)((int64_t)MR32(c->esp+4) << 32 | MR32(c->esp))
                                                   : (unsigned long long)(((uint64_t)MR32(c->esp+4) << 32) | MR32(c->esp)));
                } else if (has(n, "@F@Z")){         /* t_698a6c10: short COM sinal */
                    len = snprintf(buf, sizeof buf, "%d", (int)(int16_t)(a0 & 0xFFFFu));
                } else if (has(n, "@G@Z")){         /* unsigned short */
                    len = snprintf(buf, sizeof buf, "%u", (unsigned)(a0 & 0xFFFFu));
                } else {
                    len = snprintf(buf, sizeof buf, "%u", a0);
                }
                if (len > 0) str_append(st, buf, (uint32_t)len, 1);
            }
            c->eax = self; return 1;
        }
        /* (card t_97049c84) `ss >> std::ws` -- a forma MANIPULADORA
         * (`??5?$basic_istream@DU...@P6AAAV01@AAV01@@Z@Z`, isto e',
         * `basic_istream::operator>>(basic_istream&(*)(basic_istream&))`).
         * Ela nao consumia NADA: o handler de `??5` exige `is_str || is_scalar`
         * e a forma manipuladora nao e' nenhuma das duas, entao caia no
         * `return 1` generico sem mexer no cursor.
         *
         * Quem depende disso e' o SPLITTER DE ARGUMENTOS do Console
         * (0x809514): ele faz `ss >> ws` e depois le' char a char com
         * `istream::get()`; com o ws inerte o `get()` devolve o ESPACO, o
         * token do argumento nasce vazio e o splitter devolve **-1**
         * (0x8096f8/0x809722) -> 0x80a45a devolve 2 e a linha morre ANTES do
         * lookup do registro de comandos (0x80b1fc).  Medido no R350A: mapa
         * com 3221 comandos, `Customization+addRemoveGroup` resolve, e NENHUM
         * `ObjectTemplate.*` chega ao lookup.
         *
         * O arg empurrado e' `push dword [IAT]`, isto e', o MAGIC do import
         * (0xF0000000+n) do `?ws@std@@YA...`; um ponteiro de funcao real seria
         * um endereco de .text.  A unica manipuladora de istream da stdlib com
         * essa assinatura e' `std::ws`, entao: magic de stream -> pula
         * espaco. */
        if (!strncmp(n, "??5?$basic_istream", 18) && strstr(n, "@P6AAAV")){
            int ix = ss_slot(self);
            uint32_t fn = MR32(c->esp);
            if (ix >= 0 && fn >= 0xF0000000u){
                uint32_t tx = g_ss[ix].str, tn = tx ? SIZE(tx) : 0u;
                uint32_t tp = (tx && tn) ? DATA_EL(tx, 1) : 0u;
                while (g_ss[ix].pos < tn){
                    char ch = (char)MR8(tp + g_ss[ix].pos);
                    if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') break;
                    g_ss[ix].pos++;
                }
                g_ss[ix].eof = (g_ss[ix].pos >= tn);
                ss_state_bit(self, g_ss[ix].eof);
                { static int on = -1;
                  if (on < 0) on = getenv("WSDBG") ? 1 : 0;
                  if (on) fprintf(stderr, "[ws] self=%08x fn=%08x pos=%u/%u eof=%d\n",
                                  self, fn, g_ss[ix].pos, tn, g_ss[ix].eof); }
            }
            c->eax = self; return 1;
        }
        /* card t_3f91fbec: EXTRACAO da side table.  Faltava: `??$?5`
         * (operator>>(istream&, string&), cdecl) e `??5?$basic_istream`
         * (operator>>(int&)) caiam no "return 1" final e nao consumiam nada.
         * O laco do GameServer em 0x4e7f2f..0x4e7fde
         * (`while (ss >> nome >> n >> valor) { this+0x1b0[nome] = valor }`)
         * re-testa o iostate e girava para sempre com goodbit eterno
         * (medido com gdb: 99% CPU, eip dentro de 0x4e7f.., chamado de
         * Game::loadLevel 0x4e8f5f). */
        if (!strncmp(n, "??$?5", 5) || has(n, "??5?$basic_istream")){
            int free_fn = !strncmp(n, "??$?5", 5);
            /* SO os tipos escalares: a forma manipuladora
             * (`??5?$basic_istream...@P6AAAV01@AAV01@@Z@Z`, i.e. `>> std::ws`)
             * chega aqui com o "arg" = endereco de um bridge do Win32
             * (0xf00001xx) e escrever nele era um [fatal] host fault. */
            int is_scalar = has(n, "@AAH@Z") || has(n, "@AAI@Z") || has(n, "@AAG@Z")
                         || has(n, "@AAE@Z") || has(n, "@AAF@Z") || has(n, "@AAM@Z")
                         || has(n, "@AAN@Z") || has(n, "@AA_J@Z") || has(n, "@AA_K@Z")
                         || has(n, "@AAD@Z");
            int is_str = has(n, "basic_string");
            uint32_t is = free_fn ? MR32(c->esp) : self;
            uint32_t arg = free_fn ? MR32(c->esp + 4u) : MR32(c->esp);
            int ix = ss_slot(is);
            if (ix >= 0 && arg && (is_str || is_scalar)){
                uint32_t tx = g_ss[ix].str, tn = tx ? SIZE(tx) : 0u;
                uint32_t tp = (tx && tn) ? DATA_EL(tx, 1) : 0u, p0;
                while (g_ss[ix].pos < tn){              /* sentry: pula espaco */
                    char ch = (char)MR8(tp + g_ss[ix].pos);
                    if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') break;
                    g_ss[ix].pos++;
                }
                p0 = g_ss[ix].pos;
                if (has(n, "basic_string")){            /* token ate o espaco */
                    uint32_t k = 0;
                    while (p0 + k < tn){
                        char ch = (char)MR8(tp + p0 + k);
                        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') break;
                        k++;
                    }
                    /* (card t_5b4f909d) SONDA: cada `>>` num istringstream e' o
                     * tokenizador do Console (0x80db71 recebe
                     * `operator>>(istream&, string&)` = IAT 0x12b95d0).  Imprime
                     * os tokens que decidem o gate do nivel ("host"/"client") e
                     * os nomes de comando Object* -- e' o que separa "o script
                     * host rodou" de "o if v_arg1 == host foi falso".  Knob:
                     * OBJDBG=1. */
                    { static int on = -1, shown = 0;
                      if (on < 0) on = getenv("OBJDBG") ? 1 : 0;
                      if (on && k && shown < 200 && k < 40u){
                          const char *tk = g_mem + tp + p0;
                          /* so o que decide o gate e o que ele instancia: os
                           * ~2781 .con de Objects/ despejam ObjectTemplate.* e
                           * afogariam a amostra. */
                          if ((k == 13u && !memcmp(tk, "Object.create", 13)) ||
                              (k == 4u && !memcmp(tk, "host", 4)) ||
                              (k == 6u && !memcmp(tk, "client", 6)) ||
                              (k == 2u && !memcmp(tk, "if", 2)) ||
                              (k == 4u && !memcmp(tk, "else", 4))){
                              shown++;
                              fprintf(stderr, "[ms2] tok \"%.*s\" (pos=%u/%u eof=%d)\n",
                                      (int)k, tk, p0, tn, g_ss[ix].eof); fflush(stderr);
                          }
                      } }
                    if (k) str_assign(arg, g_mem + tp + p0, k, 1);
                    else   str_assign(arg, "", 0, 1);
                    g_ss[ix].pos = p0 + k;
                    if (!k) g_ss[ix].eof = 1;
                    else if (g_ss[ix].pos >= tn) g_ss[ix].eof = 1;
                } else {                                /* numero */
                    char buf[64]; uint32_t k = 0; long long v = 0;
                    while (p0 + k < tn && k < sizeof buf - 1u){
                        char ch = (char)MR8(tp + p0 + k);
                        int ok = (ch >= '0' && ch <= '9') || ((k == 0) && (ch == '-' || ch == '+'));
                        if (!ok) break;
                        buf[k++] = ch;
                    }
                    buf[k] = 0;
                    if (!k) g_ss[ix].eof = 1; else v = strtoll(buf, 0, 10);
                    if (has(n, "@AA_J@Z") || has(n, "@AA_K@Z")){
                        MR32(arg) = (uint32_t)v; MR32(arg + 4u) = (uint32_t)((unsigned long long)v >> 32); }
                    else if (has(n, "@AAG@Z")) MR32(arg) = (uint32_t)(uint16_t)v;
                    else if (has(n, "@AAE@Z") || has(n, "@AAD@Z")) MR8(arg) = (uint8_t)v;
                    else MR32(arg) = (uint32_t)v;
                    g_ss[ix].pos = p0 + k;
                    if (g_ss[ix].pos >= tn) g_ss[ix].eof = 1;
                }
                ss_state_bit(is, g_ss[ix].eof);
                { static int dbg = -1;
                  if (dbg < 0) dbg = getenv("MSDBG2") ? 1 : 0;
                  if (dbg) fprintf(stderr, "[ms2] >> self=0x%08x ix=%d arg=0x%08x pos=%u/%u eof=%d name=%.40s\n",
                                   is, ix, arg, g_ss[ix].pos, tn, g_ss[ix].eof, n); }
                c->eax = is; return 1;
            }
        }
        /* card t_3f91fbec: ?get@/?peek@ da side table.  istream::get() tem de
         * devolver o proximo char (ou -1 no fim); sem handler ele caia no
         * "return 1" final e devolvia `this` (nao-zero), entao um
         * `while ((c = is.get()) != -1)` girava para sempre
         * (medido: 11,3M chamadas, 99% CPU no loadLevel). */
        if (has(n, "?get@?$basic_istream@DU") || has(n, "?peek@?$basic_istream@DU")){
            int ix = ss_slot(self);
            if (ix >= 0){
                uint32_t tx = g_ss[ix].str, tn = tx ? SIZE(tx) : 0u;
                uint32_t tp = (tx && tn) ? DATA_EL(tx, 1) : 0u;
                int peek = has(n, "?peek@"), to_arg = has(n, "@AAD@Z"), ch = -1;
                uint32_t arg = MR32(c->esp);
                if (g_ss[ix].pos < tn){
                    ch = (int)MR8(tp + g_ss[ix].pos);
                    if (!peek) g_ss[ix].pos++;
                    /* (card t_a1092b67) SEMANTICA MSVC, nao "cheguei ao fim":
                     * get()/peek() marcam eofbit SO' quando a propria extraccao
                     * bate no fim (sbumpc/sgetc devolve eof), nunca ao consumir o
                     * ULTIMO caractere.  O bit ansioso aqui fazia o divisor de
                     * argumentos do Console (0x809514) ver "eof" imediatamente
                     * depois da ASPA que fecha um argumento no fim da linha ->
                     * 0x809602 testa o bit, acha-o ligado, cai em 0x80960e com
                     * inQuotes ainda 1 -> 0x809707 "no closing '\"'" -> -1 -> a
                     * linha inteira e' descartada por 0x80a801 (`push 2`).  E'
                     * a MESMA regra que o ?getline@ já aplica acima ("getline
                     * sets eofbit only when it runs out of text WITHOUT finding
                     * the delimiter"). */
                    g_ss[ix].eof = 0;
                } else g_ss[ix].eof = 1;
                ss_state_bit(self, g_ss[ix].eof);
                if (to_arg){ if (arg) MR8(arg) = (uint8_t)(ch < 0 ? 0xFF : ch); c->eax = self; }
                else c->eax = (uint32_t)ch;             /* -1 = eof */
                return 1;
            }
        }
        if (has(n, "?str@")){                             /* string str() const */
            uint32_t ret = MR32(c->esp);
            if (!ret) { c->eax = 0; return 1; }
            str_init(ret);
            { uint32_t st = ss_find(self);
              if (st) str_copy(ret, st, 1); }
            /* (card t_5b4f909d) sonda: qual texto o `oss.str()` do laco entrega */
            { uint32_t sz = SIZE(ret);
              if (sz && sz < 0x400u && mem_is_committed(DATA_EL(ret,1))){
                  const char *tx = (const char *)(g_mem + DATA_EL(ret, 1));
                  static int k; if (k < 30 && strstr(tx, "GameModes/gpm_tdm")){
                      k++; fprintf(stderr, "[probe] str() ret=%08x sz=%u \"%.120s\"\n", c->eip, sz, tx); fflush(stderr); } } }
            c->eax = ret; return 1;
        }
        /* ?getline@?$basic_istream@D...(char *buf, int count[, char delim]):
         * the engine parses every .con/settings file with it (call site
         * 0x80da32ff builds the istringstream, then reads line by line into a
         * stack buffer).  Text lives in the side table; `pos` is the cursor. */
        if (has(n, "?getline@")){
            int ix = ss_slot(self);
            uint32_t buf = MR32(c->esp), cnt = (uint32_t)(int32_t)MR32(c->esp + 4);
            int delim = has(n, "@PADHD@Z") ? (int)MR32(c->esp + 8) : '\n';
            if (ix >= 0 && buf && cnt){
                uint32_t tx = g_ss[ix].str, n = SIZE(tx), i = 0;
                int hit_delim = 0;                    /* card t_926a4937 */
                mem_commit(buf, cnt);
                while (i + 1u < cnt && g_ss[ix].pos < n){
                    char ch = (char)MR8(DATA_EL(tx, 1) + g_ss[ix].pos);
                    g_ss[ix].pos++;
                    if ((int)ch == delim){ hit_delim = 1; break; }
                    MR8(buf + i) = (uint8_t)ch; i++;
                }
                MR8(buf + i) = 0;
                /* (card t_5b4f909d) CONDBG=1: mostra as linhas que o
                 * interpretador de .con le, filtradas nas que criam objeto
                 * (Object.create / ObjectTemplate / Create).  Sem filtro o
                 * volume e' de todos os .con do jogo. */
                { static int cd = -1;
                  if (cd < 0) cd = getenv("CONDBG") ? 1 : 0;
                  if (cd && i >= 2){
                      char t[200]; uint32_t k = 0;
                      for (; k < i && k < sizeof t - 1u; k++){
                          unsigned ch = MR8(buf + k);
                          t[k] = (ch >= 32 && ch < 127) ? (char)ch : '.';
                      }
                      t[k] = 0;
                      /* (card t_5b4f909d) o GamePlayObjects.con do gpm_tdm tem
                       * 73639 B; imprime TODAS as linhas DESSE stream (982) e,
                       * nos outros, so' as de criacao de objeto.  Assim da' para
                       * ver em que linha o interpretador para. */
                      int gp = (n >= 70000u && n <= 78000u);
                      if (gp || strstr(t, "CPNAME") || !strncmp(t, "Object.create", 13)){
                          static int gpn = 0, gpc = 0;
                          if (gp){ gpn++;
                              fprintf(stderr, "[con] GP[%d] n=%u pos=%u eof=%d \"%s\"\n",
                                      gpn, n, g_ss[ix].pos, g_ss[ix].eof, t);
                          } else if (gpc++ < 200)
                              fprintf(stderr, "[con] obj n=%u \"%s\"\n", n, t);
                      }
                      if (gp && g_ss[ix].eof){
                          static int once = 0;
                          if (!once){ once = 1;
                              fprintf(stderr, "[con] GP EOF atingido pos=%u n=%u\n", g_ss[ix].pos, n); }
                      }
                  } }
                /* MSVC: getline sets eofbit only when it runs out of text
                 * WITHOUT finding the delimiter.  Setting it whenever the
                 * cursor reached the end made a line that ends with '\n'
                 * (every console/rcon command) look like "stream already
                 * exhausted", and the guest's loop test at 0x80de3d then
                 * skipped the line it had just read. */
                if (hit_delim) g_ss[ix].eof = 0;
                else g_ss[ix].eof = (g_ss[ix].pos >= n);
                if (!hit_delim && g_ss[ix].pos == 0) g_ss[ix].eof = 1;
                ss_state_bit(self, g_ss[ix].eof);   /* the bit the guest tests */
                { static int dbg = -1;              /* card t_926a4937 */
                  if (dbg < 0) dbg = getenv("MSDBG2") ? 1 : 0;
                  if (dbg) fprintf(stderr, "[ms2] getline self=0x%08x ix=%d n=%u pos=%u eof=%d buf=\"%.*s\"\n",
                                   self, ix, n, g_ss[ix].pos, g_ss[ix].eof, (int)i, (const char *)(g_mem + buf)); }
            }
            else { static int dbg = -1;
                   if (dbg < 0) dbg = getenv("MSDBG2") ? 1 : 0;
                   if (dbg) fprintf(stderr, "[ms2] getline MISS self=0x%08x buf=0x%08x cnt=%u\n", self, buf, cnt); }
            c->eax = self; return 1;
        }
        /* iostate predicates.  These MUST return the flag: they used to fall
         * into the no-op list below and return `this` (non-zero), so a
         * `while (!ss.eof())` parser never terminated. */
        if (has(n, "?eof@")){ int ix = ss_slot(self); c->eax = (ix >= 0) ? (uint32_t)g_ss[ix].eof : 1u; return 1; }
        if (has(n, "?fail@") || has(n, "?bad@")){ c->eax = 0; return 1; }
        if (has(n, "?good@")){ int ix = ss_slot(self); c->eax = (ix >= 0 && !g_ss[ix].eof) ? 1u : 0u; return 1; }
        if (has(n, "?rdbuf@") || has(n, "?setstate@") || has(n, "?clear@")
            || has(n, "?fill@") || has(n, "?width@") || has(n, "?precision@")
            || has(n, "?flags@") || has(n, "?tie@")
            || has(n, "?seekg@") || has(n, "?seekp@")){
            c->eax = self; return 1;                      /* no-ops */
        }
        return 1;                                         /* never leave a vtable hole */
    }
    /* constructors: ??0 */
    if (!strncmp(n, "??0", 3)){
        if (has(n, "QAE@XZ")){ str_init_el(self, el); c->eax = self; return 1; }
        /* ctor(const _Elem *ptr, size_type count) -- RendDX9's font/metrics
         * path builds its name strings this way (0x7014ad0d's neighbourhood) and
         * an unhandled ctor left the OBJECT UNINITIALISED: the following
         * std::map lookup then compared against 0x0000000c and the run spun. */
        if (has(n, "QAE@PBDI@Z") || has(n, "QAE@PBGI@Z") || has(n, "QAE@PB_WI@Z")){
            uint32_t p = MR32(c->esp), cnt = MR32(c->esp + 4u);
            const void *src = (p && mem_is_committed(p) && cnt <= 0x00100000u) ? (const void *)(g_mem + p) : 0;
            str_init_el(self, el);
            if (src && cnt) str_assign(self, src, cnt, el);
            c->eax = self; return 1;
        }
        if (has(n, "QAE@PBD@Z") || has(n, "QAE@PBG@Z")){
            uint32_t p = MR32(c->esp);
            const void *src = p ? (const void *)(g_mem + p) : 0;
            uint32_t len = 0;
            if (src){ if (el == 2){ const uint16_t *w = src; while (w[len]) len++; }
                      else len = (uint32_t)strlen((const char *)src); }
            if (el == 1) note_wide_given_narrow("ctor(PBD)", p, len, el);
            str_init_el(self, el); if (len) str_assign(self, src, len, el);
            c->eax = self; return 1;
        }
        /* ctor(str, pos, len) / ctor(str, pos).  ORDER MATTERS: this test must
         * come FIRST, because "QAE@ABV01@" is a substring of
         * "QAE@ABV01@II@Z" -- the plain copy ctor used to swallow it and every
         * substring construction silently became a FULL copy (a wrong string,
         * not an empty one, so nothing complained). */
        if (has(n, "QAE@ABV01@II@Z") || has(n, "QAE@ABV01@I@Z")){
            uint32_t src = MR32(c->esp), pos = MR32(c->esp + 4);
            uint32_t len = has(n, "@II@Z") ? MR32(c->esp + 8) : 0xFFFFFFFFu;
            str_init_el(self, el);
            if (src){
                uint32_t sn = SIZE(src); if (pos > sn) pos = sn;
                if (len == 0xFFFFFFFFu || pos + len > sn) len = sn - pos;
                str_assign(self, g_mem + DATA_EL(src, el) + pos * el, len, el);
            }
            c->eax = self; return 1;
        }
        if (has(n, "QAE@ABV01@")){
            uint32_t src = MR32(c->esp);
            str_init_el(self, el); if (src) str_copy(self, src, el);
            c->eax = self; return 1;
        }
        return 0;
    }
    if (!strncmp(n, "??1", 3)){                   /* dtor: give the arena block back */
        str_give(self, el);
        MR32(BUF(self)) = 0; SIZE(self) = 0; RES(self) = str_inline_res(el);
        return 1;
    }
    /* ?clear@: back to the empty inline string (the dtor's dtor is never
     * called here because the text lives in this file's arena). */
    /* ?_Tidy(bool _Built = false, size_type _Newsize = 0): "initialize the
     * buffer, deallocating any storage".  MSVC9 ends it with
     *     _Myres = _BUF_SIZE - 1;  _Mysize = _Newsize;
     * unconditionally -- so a string on which _Tidy ran is a VALID EMPTY
     * INLINE string from then on, whatever it held before.  It used to be a
     * no-op here ("the arena text is never freed"), so `assign(first,last)`,
     * which starts with `_Tidy(0,0)`, left the 28 bytes untouched: the
     * wstring that the UTF-8 -> UTF-16 conversion is built into came out with
     * ~0x05fec0ec of "capacity" and never received a single character, and the
     * engine asked FindFirstFileW("").  The arena is still never freed. */
    if (has(n, "?_Tidy@?$basic_string") || has(n, "?_Tidy@?$basic_string@")){
        uint32_t newsize = MR32(c->esp + 4);
        str_give(self, el);
        MR32(BUF(self)) = 0;
        RES(self) = str_inline_res(el);
        SIZE(self) = (newsize <= 15u / el) ? newsize : 0;
        c->eax = 0; return 1; }
    if (has(n, "?_Tidy@")){ c->eax = 0; return 1; }   /* arena text is never freed */
    if (has(n, "?clear@")){ str_init_el(self, el); c->eax = 0; return 1; }
    /* ?erase@(pos, count) / ?erase@(pos): the engine trims a token with it
     * while parsing, and an unsupported erase left the string unchanged, so
     * the caller's `while (find(...))` never ended (3 G of log in 3 min). */
    if (has(n, "?erase@")){
        uint32_t pos = MR32(c->esp);
        { static int d=-1; static int nn=0; if(d<0) d=getenv("STRDBG2")?1:0;
          if(d && nn++<40) fprintf(stderr,"[erase] obj=%08x size=%u pos=%u cnt=%u\n", self, SIZE(self), pos, MR32(c->esp+4)); }
        uint32_t cnt = has(n, "@II@Z") ? MR32(c->esp + 4)
                     : (has(n, "@I@Z") ? 0xFFFFFFFFu : 0xFFFFFFFFu);
        uint32_t sn = SIZE(self);
        if (pos > sn) pos = sn;                       /* out_of_range: clamp */
        if (cnt == 0xFFFFFFFFu || cnt > sn - pos) cnt = sn - pos;
        if (cnt){
            uint32_t d = DATA_EL(self, el);
            uint32_t tail = sn - pos - cnt;
            if (tail) memmove(g_mem + d + pos * el, g_mem + d + (pos + cnt) * el,
                              (size_t)tail * el);
            if (el == 2) MR16(d + (pos + tail) * 2u) = 0;
            else         MR8(d + pos + tail) = 0;
            SIZE(self) = pos + tail;
        }
        str_audit(self, el);              /* an erase can leave a 1-char name */
        c->eax = self; return 1;
    }
    /* ?replace@(pos, n, const basic_string& | const _Elem* | const _Elem*, n)
     * — MSVC9 basic_string::replace.  The renderer's name builder does
     * `while (find(...)) replace(pos, len, x)`: with replace UNIMPLEMENTED the
     * string never changed, so the while never ended (rodada 15: 0x0094efb3
     * girando para sempre no overload wchar_t, 94% de CPU e g_com_calls
     * congelado em 1735 — um spin sem nenhuma chamada COM/import).
     * Rebuild the text once (head + new + tail) and assign it: walking the
     * buffer in place would have to handle the overlap with the source string,
     * which can be `self` itself.  A length above the 1 MB str_assign limit is
     * refused instead of clamped: that size is a corrupt object, not text. */
    if (has(n, "?replace@")){
        uint32_t pos = MR32(c->esp), cnt = MR32(c->esp + 4);
        const void *src = 0; uint32_t nlen = 0;
        if (has(n, "ABV12@")){                       /* (pos, n, const string&) */
            uint32_t o = MR32(c->esp + 8);
            if (o && str_valid(o, el)){ src = g_mem + DATA_EL(o, el); nlen = SIZE(o); }
        } else if (has(n, "PBG@I@Z") || has(n, "PBD@I@Z")){   /* (pos, n, ptr, len) */
            uint32_t p = MR32(c->esp + 8);
            if (p){ src = g_mem + p; nlen = MR32(c->esp + 12); }
        } else if (has(n, "PBG@Z") || has(n, "PBD@Z")){       /* (pos, n, ptr) */
            uint32_t p = MR32(c->esp + 8);
            if (p){ src = g_mem + p;
                    if (el == 2){ const uint16_t *w = (const uint16_t *)src;
                                  while (w[nlen] && nlen < 0x00100000u) nlen++; }
                    else nlen = (uint32_t)strlen((const char *)src); }
        } else { c->eax = self; return 1; }   /* iterator overloads: no-op */
        uint32_t sn = SIZE(self);
        if (pos > sn) pos = sn;                       /* out_of_range: clamp */
        if (cnt > sn - pos) cnt = sn - pos;
        uint32_t total = sn - cnt + nlen;
        { static int d = -1;
          if (d < 0) d = getenv("STRDBG2") ? 1 : 0;
          if (d) fprintf(stderr, "[replace] obj=%08x size=%u pos=%u cnt=%u add=%u -> %u\n",
                         self, sn, pos, cnt, nlen, total); }
        if (total > 0x00100000u){ c->eax = self; return 1; }
        { uint32_t d0 = DATA_EL(self, el);
          uint8_t *tmp = (uint8_t *)malloc((size_t)total * el + el);
          if (tmp){
              size_t head = (size_t)pos * el;
              memcpy(tmp, g_mem + d0, head);
              if (nlen) memcpy(tmp + head, src, (size_t)nlen * el);
              memcpy(tmp + head + (size_t)nlen * el,
                     g_mem + d0 + (size_t)(pos + cnt) * el,
                     (size_t)(sn - pos - cnt) * el);
              str_assign(self, tmp, total, el);
              free(tmp);
          } }
        str_audit(self, el);
        c->eax = self; return 1;
    }
    /* ?begin@ / ?end@ / ?cbegin@ / ?cend@: return a _String_const_iterator BY
     * VALUE (hidden sret pointer as the first stack argument).  MSVC9's
     * _String_const_iterator is two pointers -- { _Myptr, _Mycont } -- which is
     * exactly what the caller reads: `push [eax+4]; push [eax]; push [esi+4];
     * push [esi]` at 0x68696d..0x686977, passing (begin, end) as four dwords.
     * UNIMPLEMENTED they left the sret buffer untouched, so the "iterators"
     * were whatever the callee's frame held -- two stale pointers -- and the
     * wstring built from that range held three characters of a POINTER (that is
     * why the engine asked for the file "0x6e08_0x90f5"). */
    if (has(n, "?begin@?$basic_string") || has(n, "?end@?$basic_string")
        || has(n, "?cbegin@?$basic_string") || has(n, "?cend@?$basic_string")){
        uint32_t ret = MR32(c->esp);
        /* BFH_CONVDBG=1: the engine's own wstring->std::string converter calls
         * begin()/end() from 0x686959/0x686967.  Printing the SOURCE object's
         * text there shows what is being narrowed, which is the only way to
         * tell a truncated source from a truncated conversion. */
        { static int on = -1; static int shown = 0;
          if (on < 0) on = getenv("BFH_CONVDBG") ? 1 : 0;
          if (on && el == 2 && (g_ms_ret == 0x68695f || g_ms_ret == 0x68696d)
              && SIZE(self) <= 3 && shown++ < 60){
              char t[120]; uint32_t k, n2 = SIZE(self);
              for (k = 0; k < n2 && k < 110; k++){
                  unsigned ch = MR16(DATA_EL(self, 2) + 2u*k);
                  t[k] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
              t[k] = 0;
              fprintf(stderr, "[conv] %s obj=%08x sz=%u \"%.110s\"\n",
                      has(n, "?end@") ? "end  " : "begin", self, n2, t); } }
        /* BFH_CONV2=1: the converter is also fed objects that are NOT
         * std::wstring (it is a plain member-pointer based helper).  Printing
         * every call with an implausible size, plus who called it, separates
         * "the source string is corrupt" from "the caller passed the wrong
         * object" -- the two have very different fixes. */
        { static int on2 = -1;
          if (on2 < 0) on2 = getenv("BFH_CONV2") ? 1 : 0;
          if (on2 && el == 2 && (g_ms_ret == 0x68695f || g_ms_ret == 0x68696d)){
              static int cnt2 = 0;
              if (cnt2++ < 5000){
                  char t2[80]; uint32_t k2, n2 = SIZE(self);
                  for (k2 = 0; k2 < n2 && k2 < 60; k2++){
                      unsigned ch = MR16(DATA_EL(self, 2) + 2u*k2);
                      t2[k2] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
                  t2[k2] = 0;
                  fprintf(stderr, "[conv2] %d %s obj=%08x sz=%u res=%u data=%08x \"%s\"\n",
                          cnt2, has(n, "?end@") ? "end  " : "begin", self,
                          n2, RES(self), DATA_EL(self, el), t2); } } }
        if (ret){
            uint32_t off = has(n, "?end@") ? SIZE(self) : 0;
            /* EIGHT bytes: _String_const_iterator is { _Myptr, _Mycont }.
             * It used to write a third dword at ret+8 "just in case", and the
             * call site at 0x686951 hands the sret buffer as [ebp-8] -- so the
             * extra dword zeroed the SAVED EBP SLOT of the caller.  Its
             * `leave` then restored ebp=0, the shared /GS+SEH epilogue did
             * `mov esp,ebp` => esp=0, and the boot died as a /GS failure at
             * 0x8ae01d with a stack pointer of 0xfffffcdc, 800 lines before
             * the renderer.  Never write past the object the ABI declares. */
            /* The FIELD ORDER is measured, not assumed.  The converter the
             * engine uses to narrow a wstring into a std::string
             * (sub_00686915 -> sub_006866ff) treats the iterator's SECOND
             * dword as the character pointer: it advances [+0xc] by 2 per
             * step and bounds the loop by [+0x14], while reserving
             * ([+0x14]-[+0xc])/2 elements -- i.e. { _Mycont, _Myptr }.
             * With the other order both dwords held `self`, the loop was
             * empty and EVERY converted field came out as "" (the language
             * column scan then compared "" against "ENG_US" and App::init
             * gave up). */
            mem_commit(ret, 8);
            /* BFH_ITER=ptr puts the old order back ({_Myptr,_Mycont}) so the
             * A/B is one env var away: the engine's own narrowing converter
             * needs {_Mycont,_Myptr}, but if some other consumer assumed the
             * old order this is how that shows up. */
            { static int ord = -1;
              if (ord < 0){ const char *e = getenv("BFH_ITER"); ord = (e && !strcmp(e, "ptr")) ? 0 : 1; }
              if (ord){ MR32(ret)     = self;                        /* _Mycont */
                        MR32(ret + 4) = DATA_EL(self, el) + off * el; }  /* _Myptr */
              else    { MR32(ret)     = DATA_EL(self, el) + off * el;   /* _Myptr  */
                        MR32(ret + 4) = self; } }                        /* _Mycont */
        }
        c->eax = ret; return 1;
    }
    /* small accessors the renderer's string building uses */
    if (has(n, "?length@") || has(n, "?size@")){ c->eax = SIZE(self); return 1; }
    if (has(n, "?empty@")){ c->eax = SIZE(self) ? 0u : 1u; return 1; }
    if (has(n, "?c_str@") || has(n, "?data@")){
        /* CSTRDBG=1: name every call site that hands out a character pointer
         * INSIDE the image's read-only data.  A literal address arriving where
         * an object pointer is expected (`this` = 0x00d52da4, inside the
         * __FILE__ string of ModInfo.cpp) is how a char* becomes a `this`. */
        { static int on = -1; static int shown = 0;
          if (on < 0) on = getenv("CSTRDBG") ? 1 : 0;
          uint32_t p = DATA_EL(self, el);
          if (on && p >= 0x00400000u && p < 0x00d70000u && shown++ < 40)
              fprintf(stderr, "[cstr] obj=%08x res=%u sz=%u -> %08x from 0x%08x (%s)\n",
                      self, RES(self), SIZE(self), p, g_ms_ret, n); }
        c->eax = DATA_EL(self, el); return 1; }
    if (has(n, "?reserve@")){ uint32_t want = MR32(c->esp);
        /* BFH_RESDBG=1: a template append/assign(first,last) reserves exactly
         * (last-first)/size-of-element, so a tiny count from an ELEMENT-COUNTED
         * call site names whoever handed over a range of one character. */
        { static int on = -1; static int shown = 0;
          if (on < 0) on = getenv("BFH_RESDBG") ? 1 : 0;
          if (on && el == 2 && want <= 3 && shown++ < 30){
              void guest_backtrace(CPU*, int);
              fprintf(stderr, "[msvcp] wide reserve(%u) obj=%08x from 0x%08x\n", want, self, g_ms_ret);
              guest_backtrace(c, 10); } }
        str_reserve(self, want, el); c->eax = 0; return 1; }
    /* ?push_back(elem) / ?resize(newsize[, fill]) -- the SwiffPlayer builds its
     * per-glyph std::wstring with exactly these two (calls at 0x70583462 and
     * 0x705834ec, right after the mbstowcs at 0x70583364 fixed in win32_ext.c).
     * UNIMPLEMENTED they returned nothing and left the object untouched, so the
     * string the text layout walks stayed empty: no glyph, no display item.
     * Same object model as every other method here (28-byte MSVC9 string with
     * an iterator-debugging _Myproxy at +0), so only the growth path is new. */
    if (has(n, "?push_back@?$basic_string")){
        uint32_t ch = MR32(c->esp);
        if (el == 2){ uint16_t w = (uint16_t)ch; str_append(self, &w, 1, 2); }
        else        { char cbc = (char)ch;        str_append(self, &cbc, 1, 1); }
        c->eax = 0; return 1;
    }
    if (has(n, "?resize@?$basic_string")){
        uint32_t want = MR32(c->esp), cur = SIZE(self);
        /* ?resize@...QAEXI@Z pops one argument, ?resize@...QAEXIG@Z (with the
         * fill character) pops two. */
        int with_fill = !has(n, "QAEXI@Z");
        if (want > 0x00400000u){ c->eax = 0; return 1; }        /* refuse absurd */
        if (want <= cur){
            if (el == 2){ mem_commit(DATA_EL(self,2) + 2u*want, 2); MR16(DATA_EL(self,2) + 2u*want) = 0; }
            else         MR8(DATA_EL(self,1) + want) = 0;
            SIZE(self) = want; c->eax = 0; return 1;
        }
        { uint32_t f = with_fill ? MR32(c->esp + 4u) : 0u;
          uint32_t left = want - cur;
          while (left){
              uint32_t chunk = left > 64u ? 64u : left;
              if (el == 2){ uint16_t tmp[64]; for (uint32_t i2 = 0; i2 < chunk; i2++) tmp[i2] = (uint16_t)f;
                            str_append(self, tmp, chunk, 2); }
              else        { char tmp[64]; memset(tmp, (int)(f & 0xFFu), chunk); str_append(self, tmp, chunk, 1); }
              left -= chunk;
          } }
        c->eax = 0; return 1;
    }
    if (!strncmp(n, "??4", 3)){                   /* operator= */
        if (has(n, "QAEAAV01@ABV01@")){ uint32_t src = MR32(c->esp); if (src) str_copy(self, src, el); c->eax = self; return 1; }
        if (has(n, "QAEAAV01@PBD@Z") || has(n, "QAEAAV01@PBG@Z")){
            uint32_t p = MR32(c->esp);
            uint32_t len = 0;
            if (p){ if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + p); while (w[len]) len++; }
                    else len = (uint32_t)strlen((const char *)(g_mem + p)); }
            if (el == 1) note_wide_given_narrow("operator=(PBD)", p, len, el);
            str_assign(self, p ? g_mem + p : 0, len, el); c->eax = self; return 1; }
        if (has(n, "QAEAAV01@D@Z") || has(n, "QAEAAV01@G@Z")){ uint32_t ch = MR32(c->esp); str_assign(self, &ch, 1, el); c->eax = self; return 1; }
        return 0;
    }
    if (!strncmp(n, "??Y", 3)){                   /* operator+= */
        /* (card t_97049c84) APPYDBG=1: mede o `*arg += temp` do splitter de
         * argumentos do Console (0x8095e0).  O splitter escreve UM char no
         * buffer do temp (0x8095d8) e chama += : se o tamanho do temp nao
         * acompanhar, NADA e' anexado, o argumento fica vazio e o splitter
         * devolve -1 (0x8095f8) -> a linha inteira falha. */
        { static int on = -1;
          if (on < 0) on = getenv("APPYDBG") ? 1 : 0;
          if (on && g_ms_ret == 0x8095e0u){
              static int shown = 0;
              uint32_t src = MR32(c->esp);
              if (shown < 40){
                  char ds[80], s2[80];
                  ms_dump_txt(self, el, ds, sizeof ds);
                  ms_dump_txt(src, el, s2, sizeof s2);
                  fprintf(stderr, "[appy] dest=%08x sz=%u \"%s\" += src=%08x sz=%u \"%s\""
                                  " raw32=%08x %08x %08x\n", self, SIZE(self), ds, src,
                          src ? SIZE(src) : 0u, s2,
                          src ? MR32(src) : 0u, src ? MR32(src + 4u) : 0u,
                          src ? MR32(src + 8u) : 0u);
                  fflush(stderr); shown++;
              }
          } }
        if (has(n, "QAEAAV01@ABV01@")){ uint32_t src = MR32(c->esp);
            { static int on = -1;
              if (on < 0) on = getenv("BFH_SRCHEX") ? 1 : 0;
              if (on && el == 1 && src && SIZE(src) == 1){
                  static int shown = 0;
                  fprintf(stderr, "[msvcp] op+= from a %u-char string obj=%08x:", SIZE(src), src);
                  for (int i = 0; i < 7; i++) fprintf(stderr, " %08x", MR32(src + 4u*(uint32_t)i));
                  fprintf(stderr, "\n");
                  if (shown++ < 3){ void guest_backtrace(CPU*, int); guest_backtrace(c, 14); } } }
            if (src) str_append(self, g_mem + DATA_EL(src, el), SIZE(src), el); c->eax = self; return 1; }
        if (has(n, "QAEAAV01@PBD@Z") || has(n, "QAEAAV01@PBG@Z")){
            uint32_t p = MR32(c->esp); uint32_t len = 0;
            if (p){ if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + p); while (w[len]) len++; }
                    else len = (uint32_t)strlen((const char *)(g_mem + p)); }
            str_append(self, p ? g_mem + p : 0, len, el); c->eax = self; return 1; }
        if (has(n, "QAEAAV01@D@Z") || has(n, "QAEAAV01@G@Z")){ uint32_t ch = MR32(c->esp); str_append(self, &ch, 1, el); c->eax = self; return 1; }
        return 0;
    }
    if (has(n, "?append@")){
        uint32_t a0 = MR32(c->esp);
        if (has(n, "ABV12@II")){                      /* append(str, pos, n) */
            uint32_t pos = MR32(c->esp + 4), cnt = MR32(c->esp + 8);
            uint32_t sn = a0 ? SIZE(a0) : 0; if (pos > sn) pos = sn;
            if (cnt == 0xFFFFFFFFu || cnt > sn - pos) cnt = sn - pos;
            if (a0 && cnt) str_append(self, g_mem + DATA_EL(a0, el) + pos * el, cnt, el);
            c->eax = self; return 1; }
        if (has(n, "ABV12")){ if (a0) str_append(self, g_mem + DATA_EL(a0, el), SIZE(a0), el); c->eax = self; return 1; }
        /* append(const _Elem *) / append(const _Elem *, count): the mangled
         * name says PBD for char and PBG for wchar_t, and the old check only
         * looked for PBD -- so `wstring::append(L".ini")`, the call that
         * finishes the asset path at 0x83671a, did nothing and the engine asked
         * for an empty file name. */
        if (has(n, "PBG") || has(n, "PBD")){
            uint32_t len;
            int nI = str_has_I_after(n, has(n, "PBG") ? "PBG" : "PBD");
            if (nI >= 1) len = MR32(c->esp + 4);
            else if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + a0); len = 0;
                               while (len < 0x100000u && w[len]) len++; }
            else len = (uint32_t)strlen((const char *)(g_mem + a0));
            if (el == 1) note_wide_given_narrow("append(PBD)", a0, len, el);
            if (a0) str_append(self, g_mem + a0, len, el);
            c->eax = self; return 1; }
        if (has(n, "@ID@Z") || has(n, "@IG@Z")){ uint32_t cnt = a0, ch = MR32(c->esp + 4);
            { static int on = -1;
              if (on < 0) on = getenv("BFH_RESDBG") ? 1 : 0;
              if (on && el == 2 && cnt == 1 && SIZE(self) >= 5){
                  uint32_t d = DATA_EL(self, 2), cur = SIZE(self);
                  if (MR16(d + 2u*(cur-1)) == '/' && MR16(d + 2u*(cur-2)) == 's'
                      && MR16(d + 2u*(cur-3)) == 'd' && MR16(d + 2u*(cur-4)) == 'o'){
                      void guest_backtrace(CPU*, int);
                      fprintf(stderr, "[msvcp] appending '%c' to a path ending in ...mods/ (obj=%08x) from 0x%08x\n",
                              (int)ch, self, g_ms_ret);
                      guest_backtrace(c, 12); } } }
            for (uint32_t i = 0; i < cnt; i++) str_append(self, &ch, 1, el); c->eax = self; return 1; }
        return 0;
    }
    if (has(n, "?assign@")){
        uint32_t a0 = MR32(c->esp);
        if (has(n, "PBG") || has(n, "PBD")){       /* assign(const _Elem *, [count]) */
            uint32_t len;
            int nI = str_has_I_after(n, has(n, "PBG") ? "PBG" : "PBD");
            if (nI >= 1) len = MR32(c->esp + 4);
            else if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + a0); len = 0;
                               while (len < 0x100000u && w[len]) len++; }
            else len = (uint32_t)strlen((const char *)(g_mem + a0));
            if (el == 1) note_wide_given_narrow("assign(PBD)", a0, len, el);
            str_assign(self, a0 ? g_mem + a0 : 0, len, el); c->eax = self; return 1; }
        /* assign(str, pos, len) / assign(str, pos) -- same substring trap as
         * the constructor above. */
        if (has(n, "ABV12@II") || (has(n, "ABV12@I@Z"))){
            uint32_t src = a0, pos = MR32(c->esp + 4);
            uint32_t cnt = has(n, "ABV12@II") ? MR32(c->esp + 8) : 0xFFFFFFFFu;
            if (src){
                uint32_t sn = SIZE(src); if (pos > sn) pos = sn;
                if (cnt == 0xFFFFFFFFu || pos + cnt > sn) cnt = sn - pos;
                str_assign(self, g_mem + DATA_EL(src, el) + pos * el, cnt, el);
            } else str_init_el(self, el);
            c->eax = self; return 1; }
        if (has(n, "ABV12")){ if (a0) str_copy(self, a0, el); c->eax = self; return 1; }
        return 0;
    }
    if (has(n, "?find_last_of@") || has(n, "?find_first_of@")){
        /* (const _Elem *[, off[, count]]) or (_Elem ch, off) */
        int last = has(n, "?find_last_of@");
        uint32_t a0 = MR32(c->esp), a1 = MR32(c->esp + 4), a2 = MR32(c->esp + 8);
        const void *set; uint32_t setlen = 0, from = 0xFFFFFFFFu;
        if (has(n, "ABV12")){
            /* find_[first|last]_of(const basic_string&, pos): the SET is another
             * string object.  Untreated this fell into the (_Elem ch, off) branch
             * and searched for one character taken from the low byte of a
             * POINTER -- the FileManager's archive-type test
             * ("ZIP PK3" find_first_of in the path's extension) never matched
             * and FileManager::mountArchive refused every .zip. */
            set = a0 ? g_mem + DATA_EL(a0, el) : "";
            setlen = a0 ? SIZE(a0) : 0u;
            from = a1;
        } else if (has(n, "PBG") || has(n, "PBD")){
            int nI = str_has_I_after(n, has(n, "PBG") ? "PBG" : "PBD");
            set = g_mem + a0;
            if (nI >= 1) from = a1;
            if (nI >= 2) setlen = a2;
            else if (el == 2){ const uint16_t *w = (const uint16_t *)set;
                               while (setlen < 0x100000u && w[setlen]) setlen++; }
            else setlen = (uint32_t)strlen((const char *)set);
        } else {
            static uint32_t chbuf;                 /* one element of the set */
            chbuf = a0 & (el == 2 ? 0xFFFFu : 0xFFu);
            set = &chbuf; setlen = 1; from = a1;
        }
        c->eax = str_find_of(self, set, setlen, from, last, el);
        return 1;
    }
    if (has(n, "?find@") && has(n, "QBEI")){
        if (has(n, "ABV12@I@Z")){ uint32_t src = MR32(c->esp), from = MR32(c->esp + 4);
            c->eax = src ? str_find(self, g_mem + DATA_EL(src, el), SIZE(src), from, el) : 0xFFFFFFFFu; return 1; }
        if (has(n, "PBG") || has(n, "PBD")){ uint32_t p = MR32(c->esp), from = MR32(c->esp + 4);
            int nI = str_has_I_after(n, has(n, "PBG") ? "PBG" : "PBD");
            uint32_t len = nI >= 2 ? MR32(c->esp + 8) : 0;
            if (!len && p){ if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + p); while (len < 0x100000u && w[len]) len++; }
                            else len = (uint32_t)strlen((const char *)(g_mem + p)); }
            c->eax = str_find(self, g_mem + p, len, from, el);
            { static int d=-1; static int nn=0; if(d<0) d=getenv("STRDBG2")?1:0;
              if(d && nn++<40) fprintf(stderr,"[find] obj=%08x size=%u hay=\"%.40s\" needle=\"%.20s\" len=%u from=%u -> %d\n", self, SIZE(self), (const char*)(g_mem+DATA_EL(self,el)), p?(const char*)(g_mem+p):"(null)", len, from, (int)c->eax); }
            return 1; }
        if (has(n, "IGI@Z") || has(n, "IDI@Z")){ uint32_t ch = MR32(c->esp), from = MR32(c->esp + 4);
            c->eax = str_find(self, &ch, 1, from, el); return 1; }
        return 0;
    }
    if (has(n, "?rfind@")){
        /* rfind(value, pos = npos, n = npos): the LAST occurrence at or before
         * pos.  UNIMPLEMENTED it returned garbage, a caller sized a stack
         * buffer from it and the /GS check fired (TerminateProcess
         * 0xC0000409 = STATUS_STACK_BUFFER_OVERRUN) during the engine init. */
        uint32_t arg0 = MR32(c->esp), pos = MR32(c->esp + 4);
        uint32_t nlen;
        const void *needle;
        if (has(n, "ABV12")){
            uint32_t src = arg0;
            if (!src || !str_valid(src, el)) { c->eax = 0xFFFFFFFFu; return 1; }
            nlen = SIZE(src); needle = g_mem + DATA_EL(src, el);
        } else {
            uint32_t p = arg0;
            if (!p) { c->eax = 0xFFFFFFFFu; return 1; }
            if (has(n, "PBDII") || has(n, "PBGII")) {
                nlen = MR32(c->esp + 8);
                if (nlen == 0xFFFFFFFFu || nlen == 0){
                    nlen = 0;
                    if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + p); while (nlen < 0x100000u && w[nlen]) nlen++; }
                    else nlen = (uint32_t)strlen((const char *)(g_mem + p));
                }
            } else {
                uint32_t ch = MR32(c->esp);
                static char cbuf[2]; static uint32_t cw;
                if (has(n, "QBEIDI@Z") || has(n, "QBEIGI@Z")){ cbuf[0] = (char)(ch & 0xFF); cw = (uint32_t)(unsigned char)(ch & 0xFF); needle = &cw; nlen = 1; }
                else { cbuf[0] = (char)(ch & 0xFF); needle = cbuf; nlen = 1; }
                p = 0;
            }
            if (p) needle = g_mem + p;
        }
        uint32_t sn = SIZE(self);
        if (!nlen || nlen > sn) { c->eax = 0xFFFFFFFFu; return 1; }
        if (pos == 0xFFFFFFFFu || pos > sn - nlen) pos = sn - nlen;
        uint32_t found = 0xFFFFFFFFu;
        const char *hay = (const char *)(g_mem + DATA_EL(self, el));
        for (int32_t i = (int32_t)pos; i >= 0; i--)
            if (!memcmp(hay + (size_t)i * el, needle, (size_t)nlen * el)){ found = (uint32_t)i; break; }
        c->eax = found; return 1;
    }
    if (has(n, "?compare@") && has(n, "QBEHIIABV12@II@Z")){
        /* compare(pos1, n1, str, off2, n2): the bounded MSVC9 overload the
         * engine's name/key parsing uses (it was UNIMPLEMENTED, so every such
         * comparison returned a garbage eax out of a stub). */
        uint32_t pos = MR32(c->esp), n1 = MR32(c->esp + 4);
        uint32_t src = MR32(c->esp + 8), off = MR32(c->esp + 12), n2 = MR32(c->esp + 16);
        int cmp = 0;
        if (src && str_valid(src, el)){
            uint32_t sn = SIZE(src);
            if (off > sn) off = sn;
            if (n2 == 0xFFFFFFFFu || n2 > sn - off) n2 = sn - off;
            cmp = str_cmp_rng(self, pos, n1, g_mem + DATA_EL(src, el) + off * el, n2, el);
        } else cmp = str_cmp_rng(self, pos, n1, g_mem, 0, el);
        c->eax = (uint32_t)cmp; return 1;
    }
    if (has(n, "?compare@") && has(n, "QBEHII") && (has(n, "PBD") || has(n, "PBG"))){
        /* compare(pos, n, const char *ptr [, count]) -- the bounded overload
         * RendDX9's font/metrics parser uses at 0x701ee53b.  UNIMPLEMENTED it
         * returned 0, i.e. "EQUAL" for any two strings: a std::map<string,...>
         * lookup built on it descends to the wrong node, and the run ended in
         * the `??$?M right operand 0x0000000c is not a string` spin right after
         * the font metrics were read.
         * MSVC semantics: pos beyond size() is clamped, n is clamped to
         * size()-pos, then the substring is compared with [ptr, ptr+count). */
        uint32_t pos = MR32(c->esp), n1 = MR32(c->esp + 4u);
        uint32_t p = MR32(c->esp + 8u);
        int has_count = has(n, "PBDI@Z") || has(n, "PBGI@Z") || has(n, "PB_WI@Z") || has(n, "PBDI@");
        uint32_t n2 = 0;
        if (has_count) n2 = MR32(c->esp + 12u);
        else if (p && mem_is_committed(p)){
            if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + p); while (w[n2]) n2++; }
            else n2 = (uint32_t)strlen((const char *)(g_mem + p));
        }
        { int cmp = str_cmp_rng(self, pos, n1, p ? (const void *)(g_mem + p) : (const void *)g_mem,
                                p ? n2 : 0u, el);
          { static int shown = 0;
            if (shown++ < 8){
                char a[64]; uint32_t k, sn = SIZE(self), d2 = DATA_EL(self, el), pos2 = pos;
                if (pos2 > sn) pos2 = sn; uint32_t m = n1; if (m == 0xFFFFFFFFu || m > sn - pos2) m = sn - pos2;
                if (m > 40) m = 40;
                for (k = 0; k < m; k++) a[k] = (char)MR8(d2 + (pos2 + k) * el);
                a[k] = 0;
                fprintf(stderr, "  [compare] \"%.40s\"[%u+%u] vs \"%.40s\"[%u] -> %d\n",
                        a, pos, m, p && mem_is_committed(p) ? (const char *)(g_mem + p) : "(null)", n2, cmp); } }
          c->eax = (uint32_t)cmp; return 1; }
    }
    if (has(n, "?substr@")){
        /* substr(pos = 0, n = npos) const: __thiscall, hidden sret first */
        uint32_t ret = MR32(c->esp), pos = MR32(c->esp + 4), cnt = MR32(c->esp + 8);
        if (!ret) { c->eax = 0; return 1; }
        { static int lg = -1; if (lg < 0) lg = getenv("BFH_WSTRLOG") ? 1 : 0;
          if (lg) fprintf(stderr, "[wstr] substr el=%u self=%08x size=%u inline=%d pos=%u cnt=%u\n",
                          el, self, SIZE(self), (int)(RES(self) <= 15u), pos, cnt); }
        str_substr(ret, self, pos, cnt, el);
        { static int lg = -1; if (lg < 0) lg = getenv("BFH_WSTRLOG") ? 1 : 0;
          if (lg) fprintf(stderr, "[wstr]   -> dst=%08x size=%u text=\"%.40s\"\n",
                          ret, SIZE(ret), el == 2 ? "(wide)" : (const char*)(g_mem + DATA_EL(ret, el))); }
        c->eax = ret; return 1;
    }
    if (has(n, "?compare@")){
        if (has(n, "QBEHABV12@@Z") || has(n, "QBEHABV12@II@Z") || has(n, "QBEHPBD@Z") || has(n, "QBEHPBDI@Z")){
            uint32_t p = MR32(c->esp);
            if (has(n, "ABV12")){ uint32_t src = MR32(c->esp); c->eax = (uint32_t)str_cmp(self, g_mem + DATA_EL(src, el), SIZE(src), el); }
            else { uint32_t len = 0; if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + p); while (w[len]) len++; } else len = (uint32_t)strlen((const char *)(g_mem + p));
                   c->eax = (uint32_t)str_cmp(self, g_mem + p, len, el); }
            return 1;
        }
        return 0;
    }
    /* comparison operators (__cdecl, ABV/ABV or ABV/PBD): return a bool in al */
    if (has(n, "??$?M") || has(n, "??$?8") || has(n, "??$?9") || has(n, "??$?O")){
        uint32_t a = MR32(c->esp), b = MR32(c->esp + 4);
        int cmp = 0;
        /* Validate BOTH sides: a std::map's tree nodes hold whatever the game's
         * allocator gave them, and a node whose value is not a string object
         * would make str_cmp memcmp `_Mysize` bytes of garbage (the descent then
         * spends seconds inside one comparison).  An invalid object is empty. */
        if (a && !str_valid(a, el)){
            static int warned_a = 0;
            if (!warned_a++) fprintf(stderr, "[msvcp] ??$?M left operand 0x%08x is not a string (size=%u res=%u)\n",
                                    a, SIZE(a), RES(a));
            if (warned_a <= 2){
                /* the descent's stack, so the caller can be named: at this call
                 * [esp]=ret of ??$?M, [esp+4]=a, [esp+8]=b, [esp+0xc]=saved edi
                 * (= the std::map/'this' of the _Lbound caller in the
                 * renddx9 map< string, X > wrapper), [esp+0x10]=saved esi. */
                fprintf(stderr, "[msvcp] ??$?M bad-left call site: ret=0x%08x b=0x%08x\n", g_ms_ret, b);
                fprintf(stderr, "[msvcp] ??$?M stack:");
                for (int k = 0; k < 8; k++) fprintf(stderr, " %08x", MR32(c->esp + 4u*(uint32_t)k));
                fprintf(stderr, "\n");
                { static int did = 0;
                  if (!did++){ dbg_obj("LEFT(a)", a, el); dbg_obj("RIGHT(node+0xc)", b, el);
                               dbg_find_text("SettingsRepostitory", 19);
                               dbg_find_text("MainConsoleObjects", 18);
                               dbg_iat(); } }
                guest_backtrace(c, 10); }
            a = 0;
        }
        if (b && !has(n, "PBD") && !str_valid(b, el)){
            static int warned_b = 0;
            if (!warned_b++) fprintf(stderr, "[msvcp] ??$?M right operand 0x%08x is not a string (size=%u res=%u)\n",
                                    b, SIZE(b), RES(b));
            if (warned_b <= 2){
                /* WHO asked: the comparison is called from the map descent, so
                 * the return address, the frame chain and the map head name the
                 * container.  Measured on this path: _Lbound's saved ebx (the
                 * caller's) = 0x7037c240, the const blob that holds the
                 * memory-stream class vbtable, and its "+0x10 map" is the .rdata
                 * constants after it — an unconstructed std::map, so the descent
                 * walks a NULL root (48M+ comparator calls, the gate timeout). */
                msring_dump("???M right operand");
                fprintf(stderr, "[msvcp] ??$?M bad-right call site: ret=0x%08x a=0x%08x n=%u\n",
                        g_ms_ret, a, g_ms_nargs);
                fprintf(stderr, "[msvcp] ??$?M stack:");
                for (int k = 0; k < 48; k++) fprintf(stderr, " %08x", MR32(c->esp + 4u*(uint32_t)k));
                fprintf(stderr, "\n[msvcp] ??$?M code words on the stack (frame returns):");
                for (int k = 0; k < 400; k++){
                    uint32_t w = MR32(c->esp + 4u*(uint32_t)k);
                    if ((w - 0x70000000u) < 0x600000u || (w - 0x00400000u) < 0x400000u)
                        fprintf(stderr, " [%d]=%08x", k, w);
                }
                fprintf(stderr, "\n");
                { uint32_t map = c->ecx, head = 0, root = 0;
                  if (map && mem_is_committed(map + 8u)) head = MR32(map + 4u);
                  if (head && mem_is_committed(head + 12u)) root = MR32(head + 4u);
                  fprintf(stderr, "[msvcp] regs ecx(map)=%08x ebx=%08x esi=%08x edi=%08x ebp=%08x\n",
                          c->ecx, c->ebx, c->esi, c->edi, c->ebp);
                  fprintf(stderr, "[msvcp] map=%08x head=%08x root=%08x node=%08x\n",
                          map, head, root, c->esi);
                  if (head && mem_is_committed(head + 0x30u))
                      fprintf(stderr, "[msvcp] head: l=%08x r=%08x p=%08x isNil=%02x\n",
                              MR32(head), MR32(head + 4u), MR32(head + 8u), MR8(head + 0x2du)); }
                { uint32_t fp = c->ebp;
                  for (int f2 = 0; f2 < 8 && fp && mem_is_committed(fp + 8u); f2++){
                      uint32_t ret = MR32(fp + 4u), nb = MR32(fp);
                      fprintf(stderr, "[msvcp] frame %d ebp=%08x ret=%08x\n", f2, fp, ret);
                      if (nb <= fp || nb - fp > 0x20000u) break;
                      fp = nb; } }
            }
            b = 0;
        }
        if (a && b){
            uint32_t bl; const void *bp;
            if (has(n, "PBD")){ bl = (uint32_t)strlen((const char *)(g_mem + b)); bp = g_mem + b; }
            else { bl = SIZE(b); bp = g_mem + DATA_EL(b, el); }
            cmp = str_cmp(a, bp, bl, el);
        } else cmp = (a != b) ? 1 : 0;
        int res = has(n, "??$?M") ? (cmp < 0) : has(n, "??$?O") ? (cmp > 0)
                : has(n, "??$?9") ? (cmp != 0) : (cmp == 0);
        /* CMPDBG=1 (card t_99a31d03): a busca do console (0x4933d1, retorno em
         * 0x49xxxx) falha para TODO nome; imprimir quem chama e com que
         * operandos diz se o par (a,b) e' (string,string), (string,char*) no
         * slot errado, ou um objeto que nao e' string. */
        { static int cd = -1, cn = 0;
          if (cd < 0) cd = getenv("CMPDBG") ? 1 : 0;
          if (cd && cn < 60 && g_ms_ret >= 0x490000u && g_ms_ret < 0x4a0000u){
              cn++;
              char ta[48], tb[48]; int k;
              ta[0] = tb[0] = 0;
              if (a && str_valid(a, el)){ uint32_t sz = SIZE(a), d2 = DATA_EL(a, el);
                  if (sz > 40) sz = 40;
                  for (k = 0; k < (int)sz; k++){ unsigned ch = MR8(d2 + (uint32_t)k);
                      ta[k] = (ch >= 32 && ch < 127) ? (char)ch : '.'; } ta[k] = 0; }
              if (b && str_valid(b, el)){ uint32_t sz = SIZE(b), d2 = DATA_EL(b, el);
                  if (sz > 40) sz = 40;
                  for (k = 0; k < (int)sz; k++){ unsigned ch = MR8(d2 + (uint32_t)k);
                      tb[k] = (ch >= 32 && ch < 127) ? (char)ch : '.'; } tb[k] = 0; }
              fprintf(stderr, "[cmpdbg] ret=%08x a=\"%s\"(sz=%u) b=\"%s\"(sz=%u) res=%d\n",
                      g_ms_ret, ta, a ? SIZE(a) : 0u, tb, b ? SIZE(b) : 0u, res); } }
        { /* volume probe: is the map descent looping or just long? */
          static int dbg = -1; static unsigned long long nc = 0;
          if (dbg < 0) dbg = getenv("MSVCPDBG") ? 1 : 0;
          if (!dbg) { c->eax = res ? 1u : 0u; return 1; }
          if (++nc <= 10ull)
              fprintf(stderr, "[msvcp] ??$?M a=%08x(b=%u) b=%08x(l=%u) cmp=%d res=%d\n",
                      a, a ? SIZE(a) : 0u, b, b ? SIZE(b) : 0u, cmp, res);
          else if ((nc & 0xFFFFFull) == 0ull)
              fprintf(stderr, "[msvcp] ??$?M calls=%llu esp=%08x ret=%08x a=%08x b=%08x\n", nc, c->esp, g_ms_ret, a, b); }
        c->eax = res ? 1u : 0u;
        return 1;
    }
    /* ?swap@: exchange the two objects field by field (_Myproxy, _Bx, _Mysize,
     * _Myres) instead of a blind 24-byte copy: the debug layout is 28 bytes. */
    if (has(n, "?swap@")){
        uint32_t other = MR32(c->esp);
        if (not_a_string(other)){ warn_bad_obj(other, n); c->eax = 0; return 1; }
        if (other && other != self){
            for (uint32_t i = 0; i < 20u; i += 4u){        /* _Myproxy + _Bx (16 B) */
                uint32_t t = MR32(self + i);
                MR32(self + i) = MR32(other + i);
                MR32(other + i) = t;
            }
            uint32_t t = SIZE(self); SIZE(self) = SIZE(other); SIZE(other) = t;
            t = RES(self); RES(self) = RES(other); RES(other) = t;
        }
        c->eax = 0; return 1;
    }
    /* operator+ (__cdecl, hidden return string): ret = lhs + rhs.
     * Five overloads exist and the old code only knew two of them: a
     * `(string, string)` call fell into the `(string, const char*)` branch, so
     * the right operand's OBJECT was read as text -- `strlen` over _Myproxy gave
     * three bytes (the low half of a heap pointer) and the engine asked for the
     * file named after them.  The overload
     * is spelled out by the mangled parameter list, so it is matched exactly. */
    if (has(n, "??$?H")){
        uint32_t ret = MR32(c->esp), a = MR32(c->esp + 4), b = MR32(c->esp + 8);
        if (!ret) return 1;
        str_init_el(ret, el);
        int a_str = 1, b_str = 1, b_elem = 0, a_elem = 0;
        /* The second parameter of the (string, string) overload is mangled as a
         * back-reference to the first -- `ABV10@0@Z`, not `ABV10@ABV10@`. */
        if (has(n, "ABV10@0@Z") || has(n, "ABV10@ABV10@")){ /* (string, string) */ }
        else if (has(n, "ABV10@PBD@Z") || has(n, "ABV10@PBG@Z")) b_str = 0;
        else if (has(n, "PBDABV10@") || has(n, "PBGABV10@")) a_str = 0;
        else if (has(n, "ABV10@D@Z") || has(n, "ABV10@G@Z")){ b_str = 0; b_elem = 1; }
        else if (has(n, "DABV10@") || has(n, "GABV10@")){ a_str = 0; a_elem = 1; }
        else b_str = 0;                                  /* (string, const _Elem *) */
        if (a_str){ if (a) str_append(ret, g_mem + DATA_EL(a, el), SIZE(a), el); }
        else if (a_elem){ if (a) str_append(ret, &a, 1, el); }
        else if (a){ uint32_t ln = 0;
            /* ELEMENT SIZE MATTERS: for a wstring the const pointer is a
             * wchar_t*, and strlen() on it stops at the FIRST byte of the
             * second unit -- `operator+(wstring, L"bfheroes")` appended one
             * character and the engine asked for "mods\b\mod.desc". */
            if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + a); while (w[ln]) ln++; }
            else ln = (uint32_t)strlen((const char *)(g_mem + a));
            str_append(ret, g_mem + a, ln, el); }
        if (getenv("OPLOG"))
            fprintf(stderr, "[op] %-28.28s a=%08x(%u,\"%.40s\") b=%08x(%u,\"%.40s\") ret=%08x from %08x\n",
                    n, a, a_str && a ? SIZE(a) : 0u,
                    (a && a_str && str_valid(a, el)) ? (const char *)(g_mem + DATA_EL(a, el)) : "",
                    b, b_str && b ? SIZE(b) : 0u,
                    (b && b_str && str_valid(b, el)) ? (const char *)(g_mem + DATA_EL(b, el)) : "",
                    ret, c->eip);
        /* (card t_33e73ec6) TEXDBG=1: o loader de textura monta o nome com
         * operator+ e o resultado sai so' com a extensao (".dds"/".tga").  Este
         * probe imprime os DOIS operandos quando qualquer um deles for uma
         * extensao de textura -- e' o que separa "o lado esquerdo ja' chegou
         * vazio" de "o operator+ perdeu o lado esquerdo".  Volume baixo: so'
         * dispara nas construcoes de nome de textura. */
        { static int on = -1;
          if (on < 0) on = getenv("TEXDBG") ? 1 : 0;
          if (on && el == 1){
              char la[72] = "", rb[72] = "";
              uint32_t lasz = 0, rbsz = 0;
              if (a_str){ if (a && str_valid(a, 1)){ lasz = SIZE(a); ms_dump_txt(a, 1, la, sizeof la); } }
              else if (a && mem_is_committed(a)){
                  const char *p = (const char *)(g_mem + a); size_t k = 0;
                  while (k < sizeof la - 1u && mem_is_committed(a + (uint32_t)k) && p[k]) { la[k] = p[k]; k++; }
                  la[k] = 0; lasz = (uint32_t)k; }
              if (b_str){ if (b && str_valid(b, 1)){ rbsz = SIZE(b); ms_dump_txt(b, 1, rb, sizeof rb); } }
              else if (b && mem_is_committed(b)){
                  const char *p = (const char *)(g_mem + b); size_t k = 0;
                  while (k < sizeof rb - 1u && mem_is_committed(b + (uint32_t)k) && p[k]) { rb[k] = p[k]; k++; }
                  rb[k] = 0; rbsz = (uint32_t)k; }
              if (strstr(la, ".dds") || strstr(rb, ".dds") || strstr(la, ".tga") || strstr(rb, ".tga")){
                  fprintf(stderr, "[tex] op+(%s,%s) L=%08x(sz=%u)\"%s\" + R=%08x(sz=%u)\"%s\" sret=%08x ret@%08x\n",
                          a_str ? "str" : "chr", b_str ? "str" : "chr",
                          a, lasz, la, b, rbsz, rb, ret, c->eip);
                  fflush(stderr);
              } } }
        if (b_str){ if (b) str_append(ret, g_mem + DATA_EL(b, el), SIZE(b), el); }
        else if (b_elem){ if (b) str_append(ret, &b, 1, el); }
        else if (b){ uint32_t ln = 0;              /* same element-size rule */
            if (el == 2){ const uint16_t *w = (const uint16_t *)(g_mem + b); while (w[ln]) ln++; }
            else ln = (uint32_t)strlen((const char *)(g_mem + b));
            str_append(ret, g_mem + b, ln, el); }
        c->eax = ret; return 1;
    }
    return 0;
}
unsigned long long msvcp90_bytes(void){ return str_bytes; }

/* ---- STREAMSELFTEST: the .dif parser, driven through the REAL handlers ----
 * (card t_72b2f2fc) Same contract as the r25 CRTSELFTEST: an import only
 * leaves the UNIMPLEMENTED list when its behaviour has been shown, so this
 * rebuilds the object graph RendDX9's wrapper 0x1014aca6 builds — a vbtable
 * wrapper whose [obj] is a two-dword table, [obj+8] a strstreambuf and [obj]
 * a basic_istream — over a .dif-shaped text, and then asks the extractors for
 * the tokens, the ints and the floats the font loader asks for.
 *
 * Asserted:
 *   >>string   "header"        (the first token of every .dif)
 *   >>int      2               (format revision, line 2)
 *   >>string   "Century" "Gothic"   (>> stops at the space, as MSVC does)
 *   >>float    27.5            (the font's line height)
 *   >>string   "glyphs"
 *   >>int      328, then a glyph record: 32, -5.5, 0.125, 15.25, 18
 *   tellg      the cursor after those reads
 *   putback + get   the byte put back is the one read again
 *   at the end  >>string leaves the string empty, the fail bit is set AND the
 *               basic_ios state byte the guest tests (obj+0x28 here) has bit 0
 *   dtor       the three objects drop out of the table again
 * Returns the number of failed assertions.
 */
static uint32_t ms_sel_base = 0x0F700000u;
static uint32_t ms_sel_call(CPU *c, uint32_t ecx, const char *name, uint32_t a0, uint32_t a1, uint32_t a2){
    uint32_t sp = ms_sel_base + 0x3000u;
    memset(g_mem + sp, 0, 0x40);
    MR32(sp) = a0; MR32(sp + 4u) = a1; MR32(sp + 8u) = a2;
    c->esp = sp; c->ecx = ecx; c->eax = 0; c->edx = 0;
    msvcp90_call(c, name);
    return c->eax;
}
int ms_stream_selftest(void){
    CPU cpu; int fails = 0;
    const char *text =
        "header\r\n2\r\nCentury Gothic\r\n512\r\n512\r\n27.000000\r\nglyphs\r\n328\r\n"
        "32\t-5.000000\t0.125000\t15.000000\t18\t0\t-4\t-2\t-6\r\n";
    uint32_t len = (uint32_t)strlen(text);
    uint32_t buf = ms_sel_base + 0x0000u;     /* the "file" */
    uint32_t obj = ms_sel_base + 0x1000u;     /* the wrapper: [obj]=vbtable */
    uint32_t vt  = ms_sel_base + 0x2000u;     /* vbtable: dword[1]=0x20 */
    uint32_t sb  = obj + 8u;
    uint32_t tok = ms_sel_base + 0x1800u;     /* std::string<char> scratch */
    uint32_t val = ms_sel_base + 0x1900u;     /* numeric destination */
    uint32_t ret = ms_sel_base + 0x1A00u;     /* fpos<H> return buffer */
    uint32_t st_sb = sb, st_is = obj;
    char got[64];
    memset(&cpu, 0, sizeof cpu);
    mem_commit(ms_sel_base, 0x4000);
    memset(g_mem + ms_sel_base, 0, 0x4000);
    memcpy(g_mem + buf, text, len);
    MR32(vt) = 0; MR32(vt + 4u) = 0x20u;      /* state byte = obj + 0x28 */
    MR32(obj) = vt;                            /* the wrapper's own vbtable */
    memset(g_mem + tok, 0, 32);
    MR32(tok + 20u) = 0; MR32(tok + 24u) = 15; /* empty MSVC9 string<char> */

    /* --- the wrapper's ctor sequence, in the order 0x1014acea/0x1014ad07 --- */
    ms_sel_call(&cpu, obj, "??0?$basic_istream@DU?$char_traits@D@std@@@std@@QAE@PAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z", sb, 1, 0);
    ms_sel_call(&cpu, sb, "??0strstreambuf@std@@QAE@PBDH@Z", buf, len, 0);
    if (!ms_slot_get(sb, 1) || !ms_stream(obj)){
        fprintf(stderr, "[streamsel] stream did not bind to the buffer  FAIL\n");
        fails++;
    }

    /* --- the header handler 0x101ed693, extraction by extraction -----------
     * >>string "header" (the section keyword), then its own sequence:
     * >>uint (version), >>char (sentry skips "\r\n"), putback, getline (the
     * family name), >>uint, >>uint (the two sizes), >>float (the line height).
     * Getting this order right IS the point: the >>char/putback/getline
     * dance is what turns "\r\nCentury Gothic\r\n" into the name. */
    { ms_sel_call(&cpu, 0, "??$?5DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YAAAV?$basic_istream@DU?$char_traits@D@std@@@0@AAV10@AAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@@Z", obj, tok, 0);
      uint32_t dn = MR32(tok + 24u) >= 16u ? MR32(tok + 4u) : tok + 4u, k = 0;
      for (; k < MR32(tok + 20u) && k < sizeof got - 1; k++) got[k] = (char)MR8(dn + k);
      got[k] = 0;
      int ok = !strcmp(got, "header");
      fprintf(stderr, "[streamsel] >>string  \"%s\"  %s\n", got, ok ? "OK" : "FAIL");
      if (!ok) fails++; }

    { MR32(val) = 0xDEADBEEFu;
      ms_sel_call(&cpu, obj, "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAI@Z", val, 0, 0);
      int ok = MR32(val) == 2u;
      fprintf(stderr, "[streamsel] >>uint    %u (format version)  %s\n", MR32(val), ok ? "OK" : "FAIL");
      if (!ok) fails++; }

    /* >>char: formatted, so it must skip "\r\n" and land on 'C' */
    { MR32(val) = 0;
      ms_sel_call(&cpu, 0, "??$?5DU?$char_traits@D@std@@@std@@YAAAV?$basic_istream@DU?$char_traits@D@std@@@0@AAV10@AAD@Z", obj, val, 0);
      int ok = MR8(val) == 'C';
      fprintf(stderr, "[streamsel] >>char    '%c' (whitespace skipped)  %s\n",
              (MR8(val) >= 32 && MR8(val) < 127) ? MR8(val) : '.', ok ? "OK" : "FAIL");
      if (!ok) fails++; }

    /* putback the char, then getline must return the WHOLE family name */
    { ms_sel_call(&cpu, obj, "?putback@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV12@D@Z", 'C', 0, 0);
      memset(g_mem + ret, 0x7F, 40);
      ms_sel_call(&cpu, obj, "?getline@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV12@PADH@Z", ret, 33, 0);
      char g2[40]; int k = 0;
      for (; k < 39 && MR8(ret + (uint32_t)k); k++) g2[k] = (char)MR8(ret + (uint32_t)k);
      g2[k] = 0;
      /* MSVC's getline(char*, n) stores everything before '\n' and DISCARDS
       * only the '\n', so a CRLF file keeps its '\r' — that is what the real
       * loader gets too (the pack hands out raw bytes). */
      int ok = !strncmp(g2, "Century Gothic", 14) && g2[14] == '\r';
      fprintf(stderr, "[streamsel] getline   \"%s\" (\\r kept: MSVC drops only \\n)  %s\n",
              g2, ok ? "OK" : "FAIL");
      if (!ok) fails++; }

    { MR32(val) = 0;
      ms_sel_call(&cpu, obj, "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAI@Z", val, 0, 0);
      uint32_t w1 = MR32(val);
      MR32(val) = 0;
      ms_sel_call(&cpu, obj, "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAI@Z", val, 0, 0);
      uint32_t w2 = MR32(val);
      int ok = (w1 == 512u) && (w2 == 512u);
      fprintf(stderr, "[streamsel] >>uint    %u x %u (atlas size)  %s\n", w1, w2, ok ? "OK" : "FAIL");
      if (!ok) fails++; }

    { MRF32(val) = 0;
      ms_sel_call(&cpu, obj, "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAM@Z", val, 0, 0);
      int ok = (MRF32(val) > 26.999f) && (MRF32(val) < 27.001f);
      fprintf(stderr, "[streamsel] >>float   %g (line height)  %s\n", (double)MRF32(val), ok ? "OK" : "FAIL");
      if (!ok) fails++; }

    /* --- the glyphs section 0x101ee274: keyword, count, then records ------- */
    { uint32_t dn, k = 0;
      ms_sel_call(&cpu, 0, "??$?5DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YAAAV?$basic_istream@DU?$char_traits@D@std@@@0@AAV10@AAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@@Z", obj, tok, 0);
      dn = MR32(tok + 24u) >= 16u ? MR32(tok + 4u) : tok + 4u;
      for (; k < MR32(tok + 20u) && k < sizeof got - 1; k++) got[k] = (char)MR8(dn + k);
      got[k] = 0;
      int ok = !strcmp(got, "glyphs");
      fprintf(stderr, "[streamsel] >>string  \"%s\"  %s\n", got, ok ? "OK" : "FAIL");
      if (!ok) fails++;
      MR32(val) = 0;
      ms_sel_call(&cpu, obj, "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAI@Z", val, 0, 0);
      ok = MR32(val) == 328u;
      fprintf(stderr, "[streamsel] >>uint    %u (glyph count)  %s\n", MR32(val), ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* one glyph record, exactly as the file spells it:
     *   32  -5.000000  0.125000  15.000000  18  0  -4  -2  -6 */
    { MR32(val) = 0;
      ms_sel_call(&cpu, obj, "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAH@Z", val, 0, 0);
      int ok = MR32(val) == 32u;
      fprintf(stderr, "[streamsel] glyph id  %u  %s\n", MR32(val), ok ? "OK" : "FAIL");
      if (!ok) fails++;
      double want[3] = { -5.0, 0.125, 15.0 }; int j;
      for (j = 0; j < 3; j++){
          MRF32(val) = 0;
          ms_sel_call(&cpu, obj, "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAM@Z", val, 0, 0);
          ok = (MRF32(val) > (float)want[j] - 0.001f) && (MRF32(val) < (float)want[j] + 0.001f);
          fprintf(stderr, "[streamsel] glyph f   %g  %s\n", (double)MRF32(val), ok ? "OK" : "FAIL");
          if (!ok) fails++;
      }
      { int wanti[5] = { 18, 0, -4, -2, -6 };
        for (j = 0; j < 5; j++){
            MR32(val) = 0xDEADBEEFu;
            ms_sel_call(&cpu, obj, "??5?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV01@AAH@Z", val, 0, 0);
            ok = (int32_t)MR32(val) == wanti[j];
            fprintf(stderr, "[streamsel] glyph i   %d  %s\n", (int32_t)MR32(val), ok ? "OK" : "FAIL");
            if (!ok) fails++;
        } } }
    /* --- tellg reports the cursor those reads left ------------------------ */
    { ms_sel_call(&cpu, obj, "?tellg@?$basic_istream@DU?$char_traits@D@std@@@std@@QAE?AV?$fpos@H@2@XZ", ret, 0, 0);
      /* the record ends with "\r\n", which a numeric extraction does not eat */
      int ok = (MR32(ret) == len - 2u);
      fprintf(stderr, "[streamsel] tellg     %u of %u (only the trailing \\r\\n left)  %s\n",
              MR32(ret), len, ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* --- putback then get: the byte the cursor was moved off comes back ---- */
    { uint32_t last = MR32(ret);
      ms_sel_call(&cpu, obj, "?putback@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV12@D@Z", '6', 0, 0);
      MR32(val) = 0;
      ms_sel_call(&cpu, obj, "?get@?$basic_istream@DU?$char_traits@D@std@@@std@@QAEAAV12@AAD@Z", val, 0, 0);
      int ok = (MR8(val) == MR8(buf + last - 1u));   /* the byte before the cursor */
      fprintf(stderr, "[streamsel] putback+get 0x%02x ('%c')  %s\n",
              MR8(val), (MR8(val) >= 32 && MR8(val) < 127) ? MR8(val) : '.', ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* --- exhausted buffer: empty token, and the guest's eof byte ---------- */
    { MR8(obj + 0x28u) = 0;
      ms_sel_call(&cpu, 0, "??$?5DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YAAAV?$basic_istream@DU?$char_traits@D@std@@@0@AAV10@AAV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@@Z", obj, tok, 0);
      int ok = (MR32(tok + 20u) == 0) && (MR8(obj + 0x28u) & 1u);
      fprintf(stderr, "[streamsel] eof: token size=%u, iostate byte=0x%02x (bit0 set)  %s\n",
              MR32(tok + 20u), MR8(obj + 0x28u), ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* --- dtors drop the objects (no stale entries for a reused stack slot) - */
    { ms_sel_call(&cpu, sb, "??1strstreambuf@std@@UAE@XZ", 0, 0, 0);
      ms_sel_call(&cpu, obj, "??1?$basic_istream@DU?$char_traits@D@std@@@std@@UAE@XZ", 0, 0, 0);
      ms_sel_call(&cpu, obj, "?_Ios_base_dtor@ios_base@std@@CAXPAV12@@Z", obj, 0, 0);
      int ok = !ms_slot_get(st_sb, 0) && !ms_slot_get(st_is, 0);
      fprintf(stderr, "[streamsel] dtors: streambuf=%s istream=%s  %s\n",
              ms_slot_get(st_sb, 0) ? "leaked" : "dropped",
              ms_slot_get(st_is, 0) ? "leaked" : "dropped", ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    return fails;
}


/* ---- build an MSVC9 std::string<char> at a guest address --------------------
 * (card t_78954595) PCRegExp's `std::string PME::operator[](int)` returns by
 * value: the caller hands a 28-byte return buffer and the HLE has to put a
 * VALID string there -- _Bx/ptr, _Mysize and _Myres consistent with the layout
 * this file already reads.  Same builders the string members use, exported for
 * win32_ext.c's PME layer. */
void msvcp_str_build(uint32_t obj, const void *src, uint32_t n){
    if (!obj || !mem_is_committed(obj + 27u)) return;
    str_init(obj);
    if (src && n) str_assign(obj, src, n, 1u);
    else if (n) str_assign(obj, "", 0, 1u);
}
