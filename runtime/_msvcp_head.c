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

#define STR_BASE 0x6E000000u
#define STR_TOP  0x70000000u        /* renddx9.dll is mapped at 0x70000000 */
static uint32_t str_ptr = STR_BASE;
static unsigned long long str_bytes;

#define SIZE(s)   MR32((s) + 16u)
#define RES(s)    MR32((s) + 20u)
/* inline capacity / heap threshold depend on the element size */
static uint32_t str_inline_res(unsigned el){ return el == 2u ? 7u : 15u; }
static uint32_t str_min_heap(unsigned el){ return el == 2u ? 8u : 16u; }
#define DATA_EL(s, el) ((RES(s) >= str_min_heap(el)) ? MR32(s) : (s))
#define DATA(s)        DATA_EL(s, 1u)
#define ELEM(e)   ((e) == 2 ? 2u : 1u)          /* wchar_t is 2 bytes on Win32 */

static void str_init_el(uint32_t s, unsigned el){
    MR32(s) = 0; SIZE(s) = 0; RES(s) = str_inline_res(el);
}
static void str_init(uint32_t s){ str_init_el(s, 1u); }
static void str_set_inline(uint32_t s, const void *src, uint32_t n, unsigned el){
    uint32_t cap = 15u / el;
    if (n > cap) n = cap;
    if (src && n) memcpy(g_mem + s, src, (size_t)n * el);
    memset(g_mem + s + n * el, 0, el);
    SIZE(s) = n;
}
/* reserve room for n elements; keeps the current contents */
static int str_reserve(uint32_t s, uint32_t n, unsigned el){
    uint32_t need = (n + 1u) * el;
    if (RES(s) >= str_min_heap(el) && RES(s) >= n) return 1;
    if (n <= 15u / el){ return 1; }
    { uint32_t bytes = (need + 15u) & ~15u;
      if (str_ptr + bytes > STR_TOP) return 0;
      uint32_t p = str_ptr; str_ptr += bytes; str_bytes += bytes;
      mem_commit(p, bytes);
      memset(g_mem + p, 0, bytes);
      uint32_t cur = SIZE(s), from = DATA_EL(s, el);
      if (cur) memcpy(g_mem + p, g_mem + from, (size_t)cur * el);
      MR32(s) = p; RES(s) = bytes / el - 1u;
      return 1;
    }
}
static void str_assign(uint32_t s, const void *src, uint32_t n, unsigned el){
    uint32_t need = n + 1u;
    if (need <= 15u / el){
        /* goes back inline */
        if (src) memmove(g_mem + s, src, (size_t)n * el);
        memset(g_mem + s + n * el, 0, el);
        SIZE(s) = n; RES(s) = str_inline_res(el);
        return;
    }
    uint32_t old = DATA_EL(s, el), oldres = RES(s);
    uint32_t bytes = ((need * el) + 15u) & ~15u;
    if (need > 0x00100000u) return;                     /* refuse a bogus length */
    if (oldres >= str_min_heap(el) && oldres >= n){ /* keep the block */
        if (src) memmove(g_mem + old, src, (size_t)n * el);
        memset(g_mem + old + n * el, 0, el);
        SIZE(s) = n;
        return;
    }
    if (str_ptr + bytes > STR_TOP) return;
    uint32_t p = str_ptr; str_ptr += bytes; str_bytes += bytes;
    mem_commit(p, bytes); memset(g_mem + p, 0, bytes);
    if (src) memmove(g_mem + p, src, (size_t)n * el);
    MR32(s) = p; SIZE(s) = n; RES(s) = bytes / el - 1u;
}
/* Is `s` shaped like an MSVC9 std::string?  The engine sometimes hands over a
 * block that is not one (an uninitialised temporary, a stale iterator), and
 * copying its _Mysize verbatim asked memset for ~4 GB: the guest died with the
 * demand pager refusing g_mem+4G.  A bad object is treated as empty and
 * reported once. */
static int str_valid(uint32_t s, unsigned el){
    uint32_t n = SIZE(s), res = RES(s);
    if (n > 0x00100000u) return 0;                  /* no real string is 1M long */
    if (res == str_inline_res(el)) return n <= 15u / el;   /* inline buffer */
    if (res < str_min_heap(el)) return 0;
    if (n > res) return 0;
    { uint32_t d = MR32(s); if (!d || !mem_is_committed(d)) return 0; }
    return 1;
}
static void str_copy(uint32_t dst, uint32_t src, unsigned el){
    if (src && !str_valid(src, el)){
        static int warned = 0;
        if (!warned++) fprintf(stderr, "[msvcp] bad string object 0x%08x (size=%u res=%u p=%08x) -> empty\n",
                               src, SIZE(src), RES(src), MR32(src));
        str_init_el(dst, el);
        return;
    }
    uint32_t n = src ? SIZE(src) : 0;
    str_assign(dst, src ? g_mem + DATA_EL(src, el) : 0, n, el);
}
/* append n elements */
static void str_append(uint32_t s, const void *src, uint32_t n, unsigned el){
    uint32_t cur = SIZE(s);
    uint32_t need = cur + n + 1u;
    if (need > RES(s) || RES(s) < str_min_heap(el)){
        /* grow into a new block preserving the prefix */
        uint32_t bytes = ((need * el) + 15u) & ~15u;
        if (need > 0x00100000u) return;
        if ((uint64_t)str_ptr + bytes > STR_TOP) return;
        uint32_t p = str_ptr; str_ptr += bytes; str_bytes += bytes;
        mem_commit(p, bytes); memset(g_mem + p, 0, bytes);
        if (cur) memcpy(g_mem + p, g_mem + DATA_EL(s, el), (size_t)cur * el);
        if (n) memcpy(g_mem + p + cur * el, src, (size_t)n * el);
        MR32(s) = p; SIZE(s) = cur + n; RES(s) = bytes / el - 1u;
        return;
    }
    if (n) memmove(g_mem + DATA_EL(s, el) + cur * el, src, (size_t)n * el);
    SIZE(s) = cur + n;
    if (RES(s) < str_min_heap(el)) memset(g_mem + s + (cur + n) * el, 0, el);
    else MR8(DATA_EL(s, el) + (cur + n) * el) = 0;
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
static int str_cmp(uint32_t a, const void *b, uint32_t blen, unsigned el){
    uint32_t an = SIZE(a); const char *ap = (const char *)(g_mem + DATA_EL(a, el));
    uint32_t n = an < blen ? an : blen;
    int c = n ? memcmp(ap, b, (size_t)n * el) : 0;
    if (c) return c;
    return an < blen ? -1 : (an > blen ? 1 : 0);
}
