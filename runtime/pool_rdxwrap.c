/* Instrumentation: RDXLOOP probe around sub_701bf22d (RendDX9 render-object walk).
 * Wrapping the lifted RendDX9 symbol via objcopy --redefine-sym in build_f3d.sh.
 *
 * MEASURED (t_09a57850, CGLSRV=1): sub_701bf22d is called with `ecx`/`esi` =
 * FLOAT bit patterns (0x3fff0000, 0x7f800000 = +Inf) after the first valid
 * call.  The body dereferences esi+0x4 -> 0x7f800004, walking uncommitted
 * pages page-by-page -> the 199k host-fault spin, presents stop at 1040.
 * The caller sub_70125f2e walks a render-object list that, in the CGLSRV=1
 * path with no built camera/entities, holds float data instead of pointers.
 *
 * ---- card t_d624f20f (this file, second pass) --------------------------------
 * Static reading of RendDX9.dll (module base 0x70000000; sub_701bf22d =
 * RVA 0x1bf22d, 0x101bf22d in the image, body 0x101bf22d..0x101bfbc1):
 *
 *   call site 0x101262b6 (inside sub_70125f2e, the per-frame render tick):
 *     0x1012628b  mov  eax,[edi+4]        ; container->first   (edi = cont)
 *     0x1012628e  mov  [ebp-0x14],eax     ; iter = first
 *     0x10126291  cmp  eax,[edi+8]        ; == container->last ?
 *     0x10126294  je   done
 *     0x10126296  mov  eax,[ebp-0x14]     ; eax = iter
 *     0x10126299  mov  eax,[eax]          ; E  = *iter      (draw entry)
 *     0x1012629b  mov  eax,[eax]          ; R  = *E         (renderable)
 *     0x101262a3  push 0
 *     0x101262a4  push [eax+0x4c]
 *     0x101262aa  call 0x10003521
 *     0x101262af  mov  ecx,[ebp-0x20]     ; this = R
 *     0x101262b2  lea  eax,[ebp-0x14]
 *     0x101262b5  push eax                ; ARG = &iter   <-- in/out cursor
 *     0x101262b6  call 0x101bf22d
 *     0x101262cd  mov  eax,[edi+8] ; cmp [ebp-0x14],eax ; jne loop
 *
 *   so:  ecx = renderable R, arg1 = &iter  (the CALLER's cursor, 4-byte stride)
 *   and `cont` = sub_1019220a([R+0x34c]) = [R+0x34c]+0x38  (0x1019220a is
 *   literally `lea eax,[ecx+0x38]; ret`) -- the same object the caller keeps
 *   in edi.  Its +4/+8/+0xc are first/last/cap of a pointer vector whose
 *   elements E are draw entries with E[0] == R.
 *
 *   The body's own loop (0x101bf82d / 0x101bf6b5):
 *       E = *iter ; if (E[0] != R) exit ; use E[+0xf8] (+0x100, +4) as an
 *       index into E[+4] ; ... ; iter += 4 ; if (iter == cont->last) exit
 *   -> the ONLY two stop conditions are `E[0] != R` and `iter == cont->last`.
 *   If R == 0 every zero-filled page satisfies `E[0] == R` and if cont->last is
 *   garbage the walk becomes a linear sweep of guest memory: one demand-pager
 *   page per 0x1000 = the measured `rdi += 0x1000` fault signature.
 *
 * Knobs (all OFF by default, no ABI change):
 *   RDXPROBE=<n>   trace first <n> entry calls (registers + key fields)
 *   RDXKILL=<n>    from call index <n> on, skip the body via a stack-safe
 *                  RET 4 emulation (pops retaddr + arg) so the caller
 *                  continues; <n>=0 means skip every call.
 *   RDXZEROFLAG=1  when scn is valid but byte[scn+0x354]!=0, force it 0 so
 *                  the body takes the empty-scene exit path.
 *   RDXWALK=<n>    (t_d624f20f) dump the walk state on the first <n> calls and
 *                  on every call whose state is BAD (bounded to 200 bad dumps):
 *                  R, &iter, iter, cont, first/last/cap, n=(last-first)/4 and
 *                  the first draw entry E with E[0]/E[4]/E[+0xf8]/E[+0x100].
 *   RDXSUMMARY=1   (t_d624f20f) one line every 2000 calls with the counters.
 *   RDXGUARD=1     (t_d624f20f) SHIM, labeled: when the walk state is BAD,
 *                  (a) if cont is committed and n is insane/negative, set
 *                  cont->last = iter so the CALLER's own `cmp iter,last` exits
 *                  after this element, and (b) skip the body with the same
 *                  stack-safe RET 4 emulation as RDXKILL, after advancing the
 *                  caller's cursor by 4 (the body always advances it at least
 *                  once -- 0x101bf6a5 -- so the caller must not be left on the
 *                  same element).
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void sub_701bf22d_lifted(CPU *c);
/* demand-pager: touch a guest page so a read below cannot raise a host fault */
extern int  mem_is_committed(uint32_t a);
extern unsigned long com_present_total(void);

static int rdx_on = -1, rdx_probe_cap = 0, rdx_kill_at = -1, rdx_zero_flag = 0;
static long rdx_calls = 0;
/* card t_3d412960 — RDXAT=<presents>: um dump por call nos presents listados
 * (R, vtable do renderable, iter, cont e n = tamanho da lista de draw entries).
 * E' o que separa "a lista de renderaveis veio vazia" de "o walker pulou". */
static int w_at = 0, w_at_max = 400;
static const char *w_at_s = 0;
static int rdx_at_has(long p){
    const char *q = w_at_s;
    if (!q) return 0;
    while (*q){ char *end = 0; long x = strtol(q, &end, 10);
        if (end == q) break;
        if (x == p) return 1;
        q = end; while (*q == ' ' || *q == ',') q++; }
    return 0;
}

/* card t_d624f20f */
static int  w_on = -1, w_cap = 0, w_bad_cap = 200, w_summary = 0, w_guard = 0;
static long w_bad_shown = 0, w_bad_n = 0, w_guard_n = 0, w_r0 = 0, w_cont_bad = 0;
static uint32_t w_last_cont = 0, w_last_first = 0, w_last_last = 0, w_last_cap = 0;
/* last container object proved reachable through a valid R (so a garbage R
 * later in the same frame can still be measured against the real list) */
static uint32_t w_cache_cont = 0;
static uint32_t w_iter_before = 0, w_cont_before = 0;
/* the caller's own loop-bound object (its edi) and the bound recorded when the
 * current walk started -- the shim truncates the list at that value */
static uint32_t w_bound = 0, w_bound_obj = 0;
static long w_bound_n = 0;
static int fixreg = -1;
/* (card t_60081e67) RDXFIXEBP=1: `ebp` TAMBEM e' callee-saved e o chamador
 * (sub_70125f2e) usa `[ebp-0x14]` como cursor do walk.  Medido na rodada N2/N3
 * (com NILFIX, depois do load retornar): o processo morre logo apos o 6o
 * `regfix` com `guest eip=0x0 esp=0xfffffffd ebp=0x0` -- assinatura de frame
 * pointer destruido.  Restaurar ebp e' o mesmo contrato ABI; knob separado para
 * a atribuicao ficar limpa. */
static int fixebp = -1;

static uint32_t RD(uint32_t a, int *ok)
{
    if (a < 0x10000u || a > 0xFFFFFFF0u || !mem_is_committed(a)) { if (ok) *ok = 0; return 0xDEADBEEFu; }
    if (ok) *ok = 1;
    return MR32(a);
}

/* A container is only believed when its own triple is a plausible pointer
 * vector.  Without this a garbage R sends us to [R+4]+0x34c+0x38, which lands
 * on random committed dwords and looks like a "container" (measured: the first
 * version of this probe reported nonsense containers from call #172 on). */
static int cont_ok(uint32_t c)
{
    uint32_t f, l, p;
    if (c < 0x10000u || c > 0xFFFFFFC0u || !mem_is_committed(c + 0xcu)) return 0;
    f = MR32(c + 4u); l = MR32(c + 8u); p = MR32(c + 0xcu);
    if (f < 0x10000u || l < f || p < l) return 0;
    if (((l - f) & 3u) || ((p - f) & 3u)) return 0;
    if (p - f > (1u << 20)) return 0;
    return 1;
}

static void cfg_once(void)
{
    const char *e;
    if (rdx_on >= 0) return;
    rdx_probe_cap = 0;
    e = getenv("RDXPROBE"); if (e && *e) rdx_probe_cap = atoi(e);
    e = getenv("RDXKILL");  if (e && *e){ rdx_kill_at = atoi(e); if (rdx_kill_at < 0) rdx_kill_at = 0; }
    e = getenv("RDXZEROFLAG"); if (e && *e && *e != '0') rdx_zero_flag = 1;
    w_cap = 0;
    e = getenv("RDXWALK"); if (e && *e) w_cap = atoi(e);
    e = getenv("RDXBADMAX"); if (e && *e) w_bad_cap = atoi(e);
    e = getenv("RDXSUMMARY"); if (e && *e && *e != '0') w_summary = 1;
    e = getenv("RDXAT"); if (e && *e){ w_at = 1; w_at_s = e; }
    e = getenv("RDXAT_N"); if (e && *e) w_at_max = atoi(e);
    e = getenv("RDXGUARD"); if (e && *e && *e != '0') w_guard = 1;
    rdx_on = 1;
    if (w_cap || w_guard || w_summary)
        fprintf(stderr, "[rdxw] cfg: RDXWALK=%d RDXBADMAX=%d RDXGUARD=%d RDXSUMMARY=%d RDXKILL=%d\n",
                w_cap, w_bad_cap, w_guard, w_summary, rdx_kill_at);
}

static void dump_state(const char *tag, long n, uint32_t R, uint32_t argp,
                       uint32_t iter, uint32_t cont, uint32_t first, uint32_t last,
                       uint32_t cap, long cnt, uint32_t vt, const char *vtname)
{
    fprintf(stderr, "[rdxw] %s #%ld R=0x%08x vt=0x%08x(%s) &iter=0x%08x iter=0x%08x"
                    " cont=0x%08x first=0x%08x last=0x%08x cap=0x%08x n=%ld\n",
            tag, n, R, vt, vtname ? vtname : "?", argp, iter, cont, first, last, cap, cnt);
    if (iter >= 0x10000u && mem_is_committed(iter) && cnt > 0) {
        long lim = 6;
        for (long i = 0; i < lim; i++) {
            int ok = 0;
            uint32_t E = RD(iter + 4u * (uint32_t)i, &ok);
            uint32_t E0 = 0, E4 = 0, E8 = 0, Ef8 = 0, E100 = 0;
            if (ok && E >= 0x10000u) {
                E0 = RD(E, 0); E4 = RD(E + 4, 0); Ef8 = RD(E + 0xf8, 0); E100 = RD(E + 0x100, 0);
            }
            fprintf(stderr, "[rdxw]   [%ld] E=0x%08x E[0]=0x%08x (R? %s) E[4]=0x%08x"
                            " E[+f8]=0x%08x E[+100]=0x%08x\n",
                    i, E, E0, E0 == R ? "SIM" : "nao", E4, Ef8, E100);
        }
    }
}

void sub_701bf22d(CPU *c)
{
    cfg_once();

    uint32_t manager = c->esi;
    uint32_t scn     = mem_is_committed(manager + 4u) ? MR32(manager + 4u) : 0;
    uint32_t scn_vt  = (scn && mem_is_committed(scn)) ? MR32(scn) : 0;
    uint32_t flag_354 = 0xFF, flag_40a = 0xFF;
    if (scn && mem_is_committed(scn + 0x354u)) flag_354 = MR8(scn + 0x354u);
    if (scn && mem_is_committed(scn + 0x40au)) flag_40a  = MR8(scn + 0x40au);

    if (rdx_probe_cap > 0 && rdx_calls < (long)rdx_probe_cap){
        fprintf(stderr, "[rdx] sub_701bf22d calls=%ld manager=0x%08x scn=0x%08x vt=0x%08x"
                        " +354=%u +40a=%u\n", rdx_calls, manager, scn, scn_vt, flag_354, flag_40a);
        fflush(stderr);
    }

    /* RDXZEROFLAG: make the body take the empty-scene exit (L_701bf7b9). */
    if (rdx_zero_flag && scn && mem_is_committed(scn + 0x354u) && MR8(scn + 0x354u) != 0){
        MR8(scn + 0x354u) = 0;
        if (rdx_calls < 5) fprintf(stderr, "[rdx] RDXZEROFLAG: forced scn+0x354=0\n");
    }

    /* ------------------- card t_d624f20f: walk state ---------------------- */
    int    bad = 0;
    uint32_t R = c->ecx, argp = 0, iter = 0, cont = 0, first = 0, last = 0, cap = 0;
    long   cnt = -1;
    uint32_t rvt = 0;
    /* the CALLER's own loop bound: at entry to the callee, c->edi still holds
     * the caller's edi (the object whose +4/+8 the caller compares against). */
    uint32_t cedi = c->edi, cfirst = 0, clast = 0;
    int cedi_ok = 0;
    if (w_cap || w_guard || w_summary || w_at){
        int ok = 0;
        cedi_ok = cont_ok(cedi);
        if (cedi_ok){ cfirst = MR32(cedi + 4u); clast = MR32(cedi + 8u); }
        argp = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? RD(c->esp + 4u, &ok) : 0;
        iter = (ok && argp) ? RD(argp, 0) : 0xDEADBEEFu;
        /* renderer = [R+4]; container = [renderer+0x34c] + 0x38
         * (0x1019220a is literally `lea eax,[ecx+0x38]; ret`, and the caller
         *  keeps the same object in edi, so a cached value stays meaningful) */
        { uint32_t rnd = 0;
          rnd = (R && mem_is_committed(R + 4u)) ? MR32(R + 4u) : 0;
          if (rnd && mem_is_committed(rnd + 0x34cu)) {
              uint32_t cc = MR32(rnd + 0x34cu) + 0x38u;
              if (cont_ok(cc)) cont = cc;            /* only believe a real vector */
          } }
        rvt = (R && mem_is_committed(R)) ? MR32(R) : 0;
        if (cont) w_cache_cont = cont;
        else cont = w_cache_cont;              /* stale R: measure the real list */
        if (cont_ok(cont)) {
            first = MR32(cont + 4u); last = MR32(cont + 8u); cap = MR32(cont + 0xcu);
            cnt = (long)((last - first) >> 2);
        } else cont = 0;
        if (!R)                          { bad = 1; }
        if (!cont)                       { bad = 2; }
        else if (!first || !last)        { bad = 3; }
        else if (iter < first || iter > last || ((iter - first) & 3u)) { bad = 6; }
        /* the CALLER's bound, which is what actually stops the loop */
        if (cedi_ok){
            if (iter == cfirst){ w_bound_obj = cedi; w_bound = clast; }
            if (w_bound_obj == cedi && w_bound && iter >= w_bound) bad = 8;
        }

        long n = rdx_calls;
        /* card t_3d412960 — RDXAT: lista de renderaveis POR CALL nos presents
         * pedidos.  n = numero de draw entries da lista (o terreno tem 16). */
        if (w_at){
            static long at_p = -1; static int at_n = 0;
            long p = (long)com_present_total();
            if (p != at_p){ at_p = p; at_n = 0; }
            if (at_n < w_at_max && rdx_at_has(p)){
                at_n++;
                fprintf(stderr, "[rdxat] present=%ld #%ld R=%08x vt=%08x iter=%08x cont=%08x"
                                " n=%ld first=%08x last=%08x bad=%d\n",
                        p, n, R, rvt, iter, cont, cnt, first, last, bad);
                fflush(stderr);
            }
        }
        if (w_cap && (!bad ? (n < (long)w_cap) : (w_bad_shown < w_bad_cap))) {
            if (bad) w_bad_shown++;
            if (bad) dump_state("BAD!", n, R, argp, iter, cont, first, last, cap, cnt, rvt, 0);
            else fprintf(stderr, "[rdxw] call #%ld R=0x%08x vt=0x%08x iter=0x%08x"
                                 " cont=0x%08x first=0x%08x last=0x%08x cap=0x%08x n=%ld"
                                 " edi=0x%08x(ok=%d first=0x%08x last=0x%08x) bound=0x%08x"
                                 " esp=0x%08x ebp=0x%08x\n",
                         n, R, rvt, iter, cont, first, last, cap, cnt,
                         cedi, cedi_ok, cfirst, clast, w_bound, c->esp, c->ebp);
        }
        if (bad) {
            w_bad_n++;
            if (bad == 6) w_cont_bad++;
            if (bad == 8) w_bound_n++;
            if (!R) w_r0++;
        }
        if (w_summary && (n % 2000) == 0)
            fprintf(stderr, "[rdxw] summary calls=%ld bad=%ld R0=%ld iterout=%ld"
                            " cont=0x%08x first=0x%08x last=0x%08x cap=0x%08x\n",
                    n, w_bad_n, w_r0, w_cont_bad, cont, first, last, cap);
        /* any change of the container triple is an EVENT: names the call index
         * at which the render list was mutated under the walker */
        if (cont && (cont != w_last_cont || first != w_last_first ||
                     last != w_last_last || cap != w_last_cap)){
            fprintf(stderr, "[rdxw] MUT #%ld cont=0x%08x  first 0x%08x->0x%08x  last 0x%08x->0x%08x"
                            "  cap 0x%08x->0x%08x  (R=0x%08x iter=0x%08x %s)\n",
                    n, cont, w_last_first, first, w_last_last, last, w_last_cap, cap,
                    R, iter, bad ? "BAD" : "ok");
            w_last_cont = cont; w_last_first = first; w_last_last = last; w_last_cap = cap;
        }
        w_iter_before = iter;
        w_cont_before = cont;
    }

    /* ------------------- shim rotulado RDXGUARD ---------------------------
     * The caller's loop test is `iter != [edi+8]` (0x101262d0).  When the walk
     * reaches a bad element, the only reliable way to end it from here is to
     * move that bound onto the cursor we are about to have: skip the body,
     * advance the cursor by 4 (the body always advances it at least once --
     * 0x101bf6a5 / 0x101bfb97) and set [edi+8] = the new cursor.  The caller
     * then falls out of the loop and the frame finishes (Present happens);
     * the list is rebuilt next frame. */
    if (w_guard && bad) {
        uint32_t obj = cedi_ok ? cedi : (cont_ok(cont) ? cont : 0);
        w_guard_n++;
        if (w_guard_n <= 60)
            fprintf(stderr, "[rdxw] GUARD #%ld bad=%d R=0x%08x iter=0x%08x runbound=0x%08x"
                            " obj=0x%08x first=0x%08x last=0x%08x -> skip body, iter+=4,"
                            " [obj+8]=iter\n",
                    w_guard_n, bad, R, iter, w_bound, obj,
                    obj ? MR32(obj + 4u) : 0, obj ? MR32(obj + 8u) : 0);
        if (argp && mem_is_committed(argp)) MR32(argp) += 4u;
        if (obj && mem_is_committed(obj + 8u) && argp && mem_is_committed(argp))
            MR32(obj + 8u) = MR32(argp);
        if (cont_ok(obj)) w_last_last = MR32(obj + 8u);  /* do not re-report our write */
        { uint32_t _t; POP32(_t); c->eip = _t; }
        c->esp += 4u;
        rdx_calls++;
        return;
    }

    /* RDXKILL: stack-safe skip.  The caller does
     *     PUSH32(arg); PUSH32(0x701262bb); sub_701bf22d(c);
     * and the lifted body finishes with `add ebp,0x74; leave; ret 4`, i.e. it
     * consumes the return address and the argument.  Skipping must reproduce
     * that so the caller's esp stays balanced. */
    if (rdx_kill_at >= 0 && rdx_calls >= (long)rdx_kill_at){
        { uint32_t _t; POP32(_t); c->eip = _t; }   /* pop return address */
        c->esp += 4u;                              /* RET 4: drop the arg */
        rdx_calls++;
        return;
    }

    rdx_calls++;
    {
        uint32_t edi0 = c->edi, esi0 = c->esi, ebx0 = c->ebx, ebp0 = c->ebp;
        long n = rdx_calls - 1;
        sub_701bf22d_lifted(c);
        /* (t_d624f20f) sub_701bf22d is an x86 callee: edi/esi/ebx are callee
         * saved.  MEASURED: it returns with edi destroyed -- at call #1..N of
         * one frame `c->edi` is 0x701bf2e5 (the return address the body pushed
         * for its own `call 0x1000b59b`, i.e. a code address) instead of the
         * caller's render-list container it had at call #0.  The caller
         * (0x101262cd `mov eax,[edi+8]`) then reads RendDX9 .text as the list
         * end, so `iter != [edi+8]` is never true and the walk runs off the
         * 256-entry list into the heap.  RDXFIXREG=1 restores the three
         * callee-saved registers to their entry values, which is exactly the
         * ABI contract the original code relies on. */
        if (fixreg < 0){ const char *e = getenv("RDXFIXREG"); fixreg = (e && *e && *e != '0') ? 1 : 0;
                         if (fixreg) fprintf(stderr, "[rdxw] cfg: RDXFIXREG=1 (restore edi/esi/ebx no retorno)\n"); }
        if (fixreg){
            if (n < 6 || c->edi != edi0)
                if (n < 6) fprintf(stderr, "[rdxw] regfix #%ld edi 0x%08x -> 0x%08x  esi 0x%08x -> 0x%08x\n",
                                   n, edi0, c->edi, esi0, c->esi);
            c->edi = edi0; c->esi = esi0; c->ebx = ebx0;
        }
        if (fixebp < 0){ const char *e = getenv("RDXFIXEBP"); fixebp = (e && *e && *e != '0') ? 1 : 0;
                         if (fixebp) fprintf(stderr, "[rdxw] cfg: RDXFIXEBP=1 (restore ebp no retorno)\n"); }
        if (fixebp){
            if (n < 6 && c->ebp != ebp0)
                fprintf(stderr, "[rdxw] ebpfix #%ld ebp 0x%08x -> 0x%08x\n", n, ebp0, c->ebp);
            c->ebp = ebp0;
        }
        /* measured AFTER the body: how far the walker advanced the caller's
         * cursor, and whether the caller's own `cmp [ebp-0x14],[cont+8]` will
         * match.  This is what says whether the walk ends or runs away. */
        if (w_cap && n < (long)w_cap && argp && mem_is_committed(argp)){
            uint32_t it = MR32(argp);
            uint32_t c  = cont_ok(w_cont_before) ? w_cont_before : 0;
            fprintf(stderr, "[rdxw] exit #%ld iter=0x%08x adv=%+ld cont=0x%08x last=0x%08x %s\n",
                    n, it, (long)(int32_t)(it - w_iter_before), c,
                    c ? MR32(c + 8u) : 0,
                    (c && MR32(c + 8u) == it) ? "FIM" : "continua");
        }
        (void)w_iter_before;
    }
}
