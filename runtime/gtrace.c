/* gtrace.c -- GTRACE: wrap lifted guest functions with an entry/exit log.
 *
 * Why this exists: the boot's failure path runs entirely inside the exe's own
 * lifted code (no HLE involved), so there is nothing to print.  A function in
 * the dispatch table can be swapped for a wrapper at run time
 * (dispatch_patch), which is exactly what this does: log the arguments on
 * entry, call the real lifted body, log eax (and, when eax points at a
 * std::string, its text) on exit.
 *
 *   GTRACE=0x40c058,0x8570cc     wrap those guest addresses
 *   GTRACE_ARGS=1                also dump the 6 stack words (default on)
 *
 * Cost when the variable is unset is one cached getenv per process.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void (*gt_fn)(CPU*);
gt_fn guest_fn_at_addr(uint32_t);      /* dispatch.c: raw lifted pointer */
void  dispatch_patch(uint32_t, gt_fn);
#include "module.h"                    /* module_fn_at: corpo liftado de uma DLL */

#define GT_MAX 8
static uint32_t g_gt_addr[GT_MAX];
static gt_fn    g_gt_orig[GT_MAX];
static int      g_gt_n;
static int      g_gt_on;
static int      g_gt_depth;
static uint32_t g_gt_this[GT_MAX];      /* ecx at entry, per traced function */
static uint32_t g_gt_this_off;          /* GTRACE_THIS: field read at exit (0 = off) */
static uint32_t g_gt_dump_addr;         /* GTRACE_DUMP: funcao cujo eax e' despejado no exit */
/* GTRACE_REGS=1: also snapshot ebx/esi/edi at entry and compare at exit.  Every
 * MSVC function preserves them, so a change names (by guest address) the traced
 * function that fails to restore the register -- and this works for the calls
 * the lift resolves through the FAST path (g_dtab), where dispatch_indirect is
 * never reached and BFHREG/CSCCHK cannot see anything. */
static int      g_gt_regs;
static uint32_t g_gt_bx[GT_MAX], g_gt_si[GT_MAX], g_gt_di[GT_MAX];

static int gt_text(uint32_t from, char *out, size_t on){
    out[0] = 0;
    if (from < 0x1000u || !mem_is_committed(from)) return 0;
    int j = 0;
    for (; j < (int)on - 1; j++){
        if (!mem_is_committed(from + (uint32_t)j)) break;
        uint8_t ch = MR8(from + (uint32_t)j);
        if (!ch) break;
        if (ch < 32 || ch >= 127) { out[0] = 0; return 0; }
        out[j] = (char)ch;
    }
    out[j] = 0;
    return j;
}
/* One MSVC9 std::string layout: _Bx at o+bx (16 bytes; _Ptr when _Myres>15),
 * _Mysize/_Myres at sz/cap.  Returns the text length, 0 when it does not fit. */
static int gt_str_layout(uint32_t o, int bx, int sz, int cap, char *out, size_t on){
    out[0] = 0;
    if (o < 0x1000u || !mem_is_committed(o) || !mem_is_committed(o + (uint32_t)cap + 3u))
        return 0;
    uint32_t s = MR32(o + (uint32_t)sz), c = MR32(o + (uint32_t)cap);
    if (c > 0x400u || s > c) return 0;
    uint32_t src = (c <= 15u) ? o + (uint32_t)bx : MR32(o + (uint32_t)bx);
    int n = gt_text(src, out, on);
    if (!n) return 0;
    if ((uint32_t)n != s) return 0;
    return n;
}
/* text of a pointer that may be a std::string object, a C string, or neither */
static void gt_render(uint32_t p, char *out, size_t on){
    char a[80], b[80], c[80];
    if (gt_str_layout(p, 0, 16, 20, a, sizeof a) > 0){ snprintf(out, on, "\"%s\"{L0}", a); return; }
    if (gt_str_layout(p, 4, 20, 24, b, sizeof b) > 0){ snprintf(out, on, "\"%s\"{L4}", b); return; }
    if (gt_text(p, c, sizeof c) >= 2){
        snprintf(out, on, "str:\"%s\"", c); return;
    }
    out[0] = 0;
}

static void gt_enter(CPU *c, int k){
    char buf[96];
    uint32_t ret = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
    g_gt_this[k] = c->ecx;                  /* para o GTRACE_THIS (o corpo clobbera ecx) */
    g_gt_bx[k] = c->ebx; g_gt_si[k] = c->esi; g_gt_di[k] = c->edi;
    fprintf(stderr, "[gt]%*s> %08x ret=%08x ecx=%08x esp=%08x", g_gt_depth * 2, "", g_gt_addr[k], ret, c->ecx, c->esp);
    for (int i = 1; i <= 4; i++){
        if (!mem_is_committed(c->esp + (uint32_t)(i * 4))) break;
        uint32_t a = MR32(c->esp + (uint32_t)(i * 4));
        gt_render(a, buf, sizeof buf);
        fprintf(stderr, " a%d=%08x%s%s", i, a, buf[0] ? "(" : "", buf);
        if (buf[0]) fprintf(stderr, ")");
    }
    fprintf(stderr, "\n");
    g_gt_depth++;
}
static void gt_exit(CPU *c, int k){
    char buf[96];
    g_gt_depth--;
    gt_render(c->eax, buf, sizeof buf);
    fprintf(stderr, "[gt]%*s< %08x eax=%08x %s", g_gt_depth * 2, "", g_gt_addr[k], c->eax, buf);
    if (g_gt_regs){
        const char *lost = "";
        if (g_gt_bx[k] != c->ebx) lost = " **PERDEU ebx";
        if (g_gt_si[k] != c->esi) lost = " **PERDEU esi";
        if (g_gt_di[k] != c->edi) lost = " **PERDEU edi(se esi nao for o caso)";
        fprintf(stderr, " ebx %08x->%08x esi %08x->%08x edi %08x->%08x%s",
                g_gt_bx[k], c->ebx, g_gt_si[k], c->esi, g_gt_di[k], c->edi, lost);
    }
    /* GTRACE_THIS=<offset>: a field of the `this` the call arrived with, read
     * AFTER the body returns -- exactly the question "o LoadMovie aceitou o
     * filme?" (player+0x14 != 0) sem instrumentar o shard da DLL. */
    if (g_gt_this_off && g_gt_this[k] && mem_is_committed(g_gt_this[k] + g_gt_this_off + 3u))
        fprintf(stderr, " this=%08x [+%x]=%08x", g_gt_this[k], g_gt_this_off,
                MR32(g_gt_this[k] + g_gt_this_off));
    if (g_gt_dump_addr && g_gt_addr[k] == g_gt_dump_addr && c->eax > 0x1000u &&
        mem_is_committed(c->eax + 0x40u)){
        uint32_t o = c->eax;
        fprintf(stderr, "\n[gt] DUMP *%08x: vt=%08x +4=%08x +8=%08x +c=%08x +10=%08x +14=%08x +18=%08x",
                o, MR32(o), MR32(o+4u), MR32(o+8u), MR32(o+0xcu), MR32(o+0x10u),
                MR32(o+0x14u), MR32(o+0x18u));
    }
    fprintf(stderr, "\n");
}

/* O corpo é resolvido no PRIMEIRO call, não no boot: SwiffPlayer.dll é carregada
 * pela própria guest (LoadLibraryA em DllLoad::load) muito depois de
 * gtrace_install(); no boot o índice dela ainda não existe.
 *
 * (card t_fd9afc1b) Usa guest_fn_raw (sem patches) e, quando o endereco nao
 * tem corpo liftado -- getters/estubs minusculos alcancados so' por vtable,
 * ex. 0x8b10ad (Net::vt[9]) e 0x8b45fa (driver->vt[0x10]) --, executa pelo
 * interpretador (run_generated), que e' quem roda esses enderecos no
 * dispatcher.  Sem isso o wrapper chamava a si mesmo (recursao infinita). */
extern gt_fn guest_fn_raw(uint32_t);
#define GT_WRAP(k) static void gt_w##k(CPU *c){ gt_enter(c, k); \
    int _interp = 0; \
    gt_fn _f = g_gt_orig[k]; \
    if (!_f){ \
        _f = guest_fn_raw(g_gt_addr[k]); \
        if (_f) g_gt_orig[k] = _f; else _interp = 1; \
    } \
    if (_f) _f(c); \
    else if (_interp){ extern int run_generated(CPU*, uint32_t); \
        if (!run_generated(c, g_gt_addr[k])) \
            fprintf(stderr, "[gt] %08x: interpretador parou; call engolido\n", g_gt_addr[k]); } \
    else { fprintf(stderr, "[gt] %08x: corpo indisponivel (nem exe nem modulo), call engolido\n", g_gt_addr[k]); POP32(c->eip); } \
    gt_exit(c, k); }
GT_WRAP(0) GT_WRAP(1) GT_WRAP(2) GT_WRAP(3)
GT_WRAP(4) GT_WRAP(5) GT_WRAP(6) GT_WRAP(7)

void gtrace_install(void){
    const char *e = getenv("GTRACE");
    { const char *t = getenv("GTRACE_THIS");
      if (t && *t) g_gt_this_off = (uint32_t)strtoul(t, 0, 16); }
    { const char *r = getenv("GTRACE_REGS"); if (r && *r && *r != '0') g_gt_regs = 1; }
    { const char *d = getenv("GTRACE_DUMP"); if (d && *d) g_gt_dump_addr = (uint32_t)strtoul(d, 0, 16); }
    if (!e || !*e) return;
    static gt_fn wrap[GT_MAX] = { gt_w0, gt_w1, gt_w2, gt_w3, gt_w4, gt_w5, gt_w6, gt_w7 };
    while (e && *e && g_gt_n < GT_MAX){
        uint32_t a = (uint32_t)strtoul(e, 0, 16);
        if (a){
            g_gt_addr[g_gt_n] = a; g_gt_orig[g_gt_n] = 0;   /* corpo lazy (gt_body) */
            dispatch_patch(a, wrap[g_gt_n]);
            fprintf(stderr, "[gt] tracing %08x\n", a);
            g_gt_n++;
        }
        e = strchr(e, ','); if (e) e++;
    }
    g_gt_on = g_gt_n > 0;
}
