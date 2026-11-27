/* pool_walkprobe.c — card t_60081e67
 *
 * Instrumenta o walker de container `sub_009252af` = world::ObjectManager
 * vt[0xac] (vtable 0xe9cf24; RTTI .?AVObjectManager@world@hfe@dice@@).
 *
 * O walker percorre `[this+0x98]..[this+0x9c]` (vector de 4 bytes por
 * elemento), pega `obj = [[it]+4]` e faz, SEM empurrar argumento nenhum:
 *     0x9252de  call [obj->vt + 0x38]      (ret 0x9252e1)
 *     0x925307  call [obj->vt + 0x40]      (ret 0x92530a)
 *     0x925325  call [obj->vt + 0x54](0, 0x300000)
 * Logo, qualquer objeto que nao seja um world::Object com vt[0x38] sem
 * argumento faz o `ret N` do callee desalinhar a pilha do guest.
 *
 * Knobs (todos OFF por padrao):
 *   WALK=1        liga a sonda (so observa; nao muda comportamento)
 *   WALKMAX=<n>   invocacoes com dump completo da lista (default 6)
 *   WALKLIST=<n>  elementos por dump (default 24)
 *   WALKSKIP=1    SHIM ROTULADO: roda o walker com uma lista FILTRADA em
 *                 scratch (os elementos estrangeiros ficam de fora), para
 *                 que o laco nao faca a chamada que desalinha a pilha.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <execinfo.h>
#include "cpu.h"

extern void dispatch_patch(uint32_t, void (*)(struct CPU *));
extern void (*guest_fn_at_addr(uint32_t))(struct CPU *);
extern void guest_backtrace(CPU *, int);

#include "vts_names.h"

static const char *vt_name(uint32_t vt)
{
    for (unsigned i = 0; i < G_VT_NAMES_N; i++)
        if (g_vt_names[i].vt == vt) return g_vt_names[i].nm;
    return 0;
}

/* dword com checagem de pagina commitada e de overflow */
static uint32_t RD(uint32_t a, int *ok)
{
    if (a < 0x1000u || a > 0xFFFFFFF0u || !mem_is_committed(a)) { if (ok) *ok = 0; return 0xDEADBEEFu; }
    if (ok) *ok = 1;
    return MR32(a);
}

static int g_on = -1, g_skip = -1, g_snap = -1;
static long g_calls = 0;
static long g_maxdump = 6, g_listn = 24;
static uint32_t g_last_esp = 0;
static long g_in_walk = 0;      /* profundidade: >0 = dentro de orig_walk */
static long g_reg_in_walk = 0;  /* registros vistos DURANTE o walk */
static int g_drift_shown = 0;

/* memoria dos elementos vistos: detecta troca de vtable de um mesmo ponteiro
 * (sintoma de objeto destruido e heap reusado) */
#define TRK_MAX 512
static struct { uint32_t obj, vt; } g_trk[TRK_MAX];
static int g_trk_n = 0;
static long g_ntrk = 0;

/* vt[0x38] de um world::Object real e' um metodo sem argumentos (medido:
 * ControlPoint 0xdfb15c->0x6ded37 termina em `ret`; PCO 0xe06444->0x65b0c4
 * idem; ObjectManager 0xe9cf24->0x921d29 idem).  Um alvo COM
 * (0xE0000000|...) ou um setter stdcall de outra interface (PlayerManager
 * vt[0x38] = setLocalPlayer 0x4f5290, ret 4) e' objeto ESTRANGEIRO na lista. */
static int alien38(uint32_t v38)
{
    if (!v38) return 1;
    if (v38 >= 0xE0000000u) return 1;                  /* COM magic (D3D9/D3DX) */
    if (v38 == 0x004f5290u) return 1;                  /* PlayerManager: ret 4 */
    if (v38 < 0x401000u || v38 >= 0xD21000u) return 1; /* fora de .text */
    return 0;
}

static void elem_at(uint32_t lo, long i, uint32_t *slot, uint32_t *obj,
                    uint32_t *ovt, uint32_t *v38, uint32_t *v40)
{
    int ok1 = 0, ok2 = 0, ok3 = 0;
    *slot = RD(lo + 4u * (uint32_t)i, &ok1);
    *obj = ok1 && *slot >= 0x1000u ? RD(*slot + 4, &ok2) : 0;
    *ovt = ok2 && *obj >= 0x1000u ? RD(*obj, &ok3) : 0;
    *v38 = ok3 && *ovt >= 0x1000u ? RD(*ovt + 0x38, 0) : 0;
    *v40 = ok3 && *ovt >= 0x1000u ? RD(*ovt + 0x40, 0) : 0;
    if (!ok3) { *v38 = 0; *v40 = 0; }
}


/* Leitura dos knobs UMA vez (chamada no boot por pool_walkprobe_init e
 * re-checada no primeiro walk): o caminho antigo tinha dois blocos lazy e o
 * de wk_reg nao lia WALSNAP, deixando g_snap = -1 (que o `if (g_snap)` trata
 * como LIGADO) -- medido: uma rodada WALK=1 sem WALSNAP snapou de qualquer
 * forma.  Agora e' um lugar so'. */
static void wk_cfg(void)
{
    const char *e;
    if (g_on >= 0) return;
    e = getenv("WALK");      g_on   = (e && *e && e[0] != '0');
    e = getenv("WALKSKIP");  g_skip = (e && *e && e[0] != '0');
    e = getenv("WALSNAP");   g_snap = (e && *e && e[0] != '0');
    if (getenv("WALKMAX"))  g_maxdump = strtol(getenv("WALKMAX"), 0, 0);
    if (getenv("WALKLIST")) g_listn = strtol(getenv("WALKLIST"), 0, 0);
}

static void (*orig_walk)(CPU *) = 0;

/* ---- ObjectManager::vt[0xa8] (0x92525a) = addObject -------------------
 * 0x92525a:  ... obj = [ebp+8]; if (obj->[0xa1]) return; obj->[0xa1]=1;
 *             node = obj->vt[0x18](&obj);  vector[+0x94].push_back(node);
 * Este e' o UNICO caminho que escreve o vector que o walker percorre:
 * medir o call site (ret), a classe do objeto registrado e o `node`
 * devolvido por vt[0x18] separa "lista correta" de "registraram o objeto
 * errado". */
static void (*orig_reg)(CPU *) = 0;
static long g_reg_n = 0;

static void wk_reg(CPU *c)
{
    wk_cfg();
    if (g_on || (getenv("WALKREG") && getenv("WALKREG")[0] != '0')) {
        long n = ++g_reg_n;
        uint32_t self = c->ecx, obj = MR32(c->esp + 4);
        uint32_t ret = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
        uint32_t ovt = (obj && mem_is_committed(obj)) ? MR32(obj) : 0;
        const char *cn = vt_name(ovt);
        uint32_t lo = RD(self + 0x98, 0), hi = RD(self + 0x9c, 0), cap = RD(self + 0xa0, 0);
        int inw = (g_in_walk > 0);
        if (inw) g_reg_in_walk++;
        if (n <= 40 || !ovt || (inw && g_reg_in_walk <= 20))
            fprintf(stderr, "[reg] #%ld addObject(0x92525a)%s this=0x%08x obj=0x%08x vt=0x%08x(%s)"
                            " flag[a1]=%u ret=0x%08x | vec n=%ld cap=0x%08x\n",
                    n, inw ? " **DURANTE O WALK**" : "", self, obj, ovt, cn ? cn : "?",
                    (obj && mem_is_committed(obj + 0xa1)) ? MR8(obj + 0xa1) : 0,
                    ret, (hi >= lo && !(hi & 3)) ? (long)((hi - lo) >> 2) : -1,
                    RD(self + 0xa0, 0));
        if (n <= 6 && (!ovt || (ovt != 0x00dfb15cu && ovt != 0x00e06444u)))
            guest_backtrace(c, 10);
        if (orig_reg) orig_reg(c);
        return;
    }
    if (orig_reg) orig_reg(c);
}

static void wk_walk(CPU *c)
{
    wk_cfg();
    if (!g_on) { if (orig_walk) orig_walk(c); return; }
    if (g_calls == 0)
        fprintf(stderr, "[wk] walk #1 com knobs: skip=%d snap=%d listn=%ld maxdump=%ld\n",
                g_skip, g_snap, g_listn, g_maxdump);
    if (!g_on) { if (orig_walk) orig_walk(c); return; }

    long n = ++g_calls;
    uint32_t self = c->ecx;
    uint32_t svt = mem_is_committed(self) ? MR32(self) : 0;
    uint32_t lo = RD(self + 0x98, 0), hi = RD(self + 0x9c, 0), cap = RD(self + 0xa0, 0);
    uint32_t ret = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
    long cnt = 0;
    int bad = 0;
    if (hi >= lo && lo >= 0x1000u && !(hi & 3)) cnt = (long)((hi - lo) >> 2);
    if (cnt < 0 || cnt > 4096 || !mem_is_committed(lo) || (lo & 3)) bad = 1;

    if (n <= g_maxdump || bad) {
        const char *cn = vt_name(svt);
        fprintf(stderr, "[wk] #%ld this=0x%08x vt=0x%08x(%s) lo=0x%08x hi=0x%08x cap=0x%08x n=%ld%s"
                        " esp=0x%08x ret=0x%08x\n",
                n, self, svt, cn ? cn : "?", lo, hi, cap, cnt, bad ? " BAD!" : "",
                c->esp, ret);
        if (bad) { void *bt[24]; int nb = backtrace(bt, 24);
                   fprintf(stderr, "[wk] HOST bt:\n"); backtrace_symbols_fd(bt, nb, 2); }
    }
    if (g_last_esp && c->esp != g_last_esp && !g_drift_shown && n > 1) {
        g_drift_shown = 1;
        fprintf(stderr, "[wk] #%ld ESP DRIFT entre invocacoes: 0x%08x -> 0x%08x (%+d)\n",
                n, g_last_esp, c->esp, (int)(c->esp - g_last_esp));
    }
    g_last_esp = c->esp;

    /* percorre a lista (somente leitura) */
    int alien_seen = 0, alien_i = -1;
    uint32_t alien_v38 = 0, alien_vt = 0, alien_obj = 0;
    if (!bad) {
        long lim = cnt < g_listn ? cnt : g_listn;
        for (long i = 0; i < lim; i++) {
            uint32_t slot, obj, ovt, v38, v40;
            elem_at(lo, i, &slot, &obj, &ovt, &v38, &v40);
            const char *cn = vt_name(ovt);
            int al = ovt && alien38(v38);
            if (n <= g_maxdump || (al && !alien_seen))
                fprintf(stderr, "[wk]   [%ld] slot=0x%08x obj=0x%08x vt=0x%08x(%s) vt38=0x%08x vt40=0x%08x%s\n",
                        i, slot, obj, ovt, cn ? cn : "?", v38, v40, al ? "   <== ESTRANGEIRO" : "");
            if (al && !alien_seen) { alien_seen = 1; alien_i = (int)i; alien_v38 = v38; alien_vt = ovt; alien_obj = obj; }
            if (obj) {
                int found = -1;
                for (int k = 0; k < g_trk_n; k++) if (g_trk[k].obj == obj) { found = k; break; }
                if (found < 0) {
                    if (g_trk_n < TRK_MAX) { g_trk[g_trk_n].obj = obj; g_trk[g_trk_n].vt = ovt; g_trk_n++; g_ntrk++; }
                    if (n > g_maxdump && g_ntrk <= 40)
                        fprintf(stderr, "[wk] #%ld NEW obj=0x%08x vt=0x%08x(%s) em [%ld]\n",
                                n, obj, ovt, cn ? cn : "?", i);
                } else if (g_trk[found].vt != ovt) {
                    const char *c0 = vt_name(g_trk[found].vt);
                    fprintf(stderr, "[wk] #%ld **VT-CHANGE** obj=0x%08x 0x%08x(%s) -> 0x%08x(%s) em [%ld]\n",
                            n, obj, g_trk[found].vt, c0 ? c0 : "?", ovt, cn ? cn : "?", i);
                    g_trk[found].vt = ovt;
                }
            }
        }
    }
    if (alien_seen && n <= g_maxdump) {
        fprintf(stderr, "[wk] #%ld lista tem objeto ESTRANGEIRO em [%d]: obj=0x%08x vt=0x%08x(%s) vt38=0x%08x\n",
                n, alien_i, alien_obj, alien_vt, vt_name(alien_vt) ? vt_name(alien_vt) : "?", alien_v38);
        guest_backtrace(c, 10);
    }

    /* SHIM ROTULADO (WALKSKIP): vetor filtrado em scratch na pilha do guest */
    if (g_skip && alien_seen && cnt > 0 && cnt <= 4096) {
        uint32_t keep[4096];
        long nk = 0;
        for (long i = 0; i < cnt && nk < 4096; i++) {
            uint32_t slot, obj, ovt, v38, v40;
            elem_at(lo, i, &slot, &obj, &ovt, &v38, &v40);
            if (ovt && alien38(v38)) continue;
            keep[nk++] = slot;
        }
        uint32_t base = (c->esp - 0x800u - (uint32_t)(nk * 4)) & ~0x0Fu;
        if (nk > 0 && base >= 0x05010000u && base < c->esp) {
            uint32_t slo = MR32(self + 0x98), shi = MR32(self + 0x9c);
            for (long i = 0; i < nk; i++) MR32(base + 4u * (uint32_t)i) = keep[i];
            MR32(self + 0x98) = base; MR32(self + 0x9c) = base + 4u * (uint32_t)nk;
            if (n <= 40) fprintf(stderr, "[wk] #%ld SHIM: %ld de %ld elementos (skip %ld) base=0x%08x\n",
                                 n, nk, cnt, cnt - nk, base);
            if (orig_walk) orig_walk(c);
            MR32(self + 0x98) = slo; MR32(self + 0x9c) = shi;
            return;
        }
        if (n <= 40) fprintf(stderr, "[wk] #%ld SHIM NAO aplicado (base=0x%08x nk=%ld esp=0x%08x)\n",
                             n, base, nk, c->esp);
    }
    /* SHIM ROTULADO (WALSNAP): o vector de objetos PODE mudar durante o walk
     * (addObject -> push_back chamado de um callback).  Medido nesta rodada:
     * o iterador `ebp` do walker sobe de lo=0x2ad6c920 para 0x2ad751d0+ (= 8k+
     * elementos) com o vector com 18 no inicio -- o `last` relido a cada
     * volta passou a apontar para outro buffer e o laco andou por cima de
     * memoria liberada (ponteiros que sao ASCII: 0x4e657275, 0x736d6574...),
     * uma pagina de fault por elemento.  O snapshot congela a lista do
     * inicio da passada num buffer NOSSO (operator new do guest, cap grande)
     * de forma que nem realloc nem free invalidem o iterador. */
    if (g_snap && cnt > 0 && cnt <= 262144 && hi >= lo && mem_is_committed(lo) && !(lo & 3) && !(hi & 3)) {
        static uint32_t snap = 0, snap_cap = 0;
        if (!snap) {
            uint32_t sz = 0x100000u;             /* 1 MB = 262144 ponteiros */
            extern uint32_t bfh_gcall(CPU*, uint32_t, uint32_t, const uint32_t*, int);
            snap = bfh_gcall(c, 0x0040329cu, 0, &sz, 1);   /* operator new */
            snap_cap = sz;
            fprintf(stderr, "[wk] SNAP: buffer 0x%08x (%u bytes) via operator new 0x40329c\n", snap, sz);
        }
        if (snap && snap_cap >= (uint32_t)cnt * 4u + 4u) {
            uint32_t slo = MR32(self + 0x98), shi = MR32(self + 0x9c), scap = MR32(self + 0xa0);
            for (long i = 0; i < cnt; i++) MR32(snap + 4u * (uint32_t)i) = MR32(lo + 4u * (uint32_t)i);
            MR32(self + 0x98) = snap;
            MR32(self + 0x9c) = snap + 4u * (uint32_t)cnt;
            MR32(self + 0xa0) = snap + snap_cap - 4u;
            if (n <= 40) fprintf(stderr, "[wk] #%ld SNAP: %ld elementos 0x%08x..0x%08x (cap velho 0x%08x) -> 0x%08x..0x%08x (cap novo 0x%08x)\n",
                                 n, cnt, slo, shi, scap, snap, snap + 4u * (uint32_t)cnt, snap + snap_cap - 4u);
            g_in_walk++;
            if (orig_walk) orig_walk(c);
            g_in_walk--;
            { uint32_t a = MR32(self + 0x98), b = MR32(self + 0x9c);
              if (n <= 40) fprintf(stderr, "[wk] #%ld SNAP fim: first=0x%08x last=0x%08x%s\n",
                                   n, a, b, a == snap ? "" : "  (o jogo realocou: scratch liberado, novo buffer na proxima)");
              if (a != snap) snap = 0; }
            return;
        }
        if (n <= 40) fprintf(stderr, "[wk] #%ld SNAP sem buffer (snap=0x%08x cap=%u n=%ld)\n", n, snap, snap_cap, cnt);
    }

     /* medicao: o antes/depois de [this+0x98]/[this+0x9c] (prova de que o
      * walk muda o vector por dentro). */
    uint32_t lo0 = 0, hi0 = 0;
    if (!bad) { lo0 = MR32(self + 0x98); hi0 = MR32(self + 0x9c); }
    g_in_walk++;
    if (orig_walk) orig_walk(c);
    g_in_walk--;
    if (!bad) {
        uint32_t lo1 = mem_is_committed(self + 0x98) ? MR32(self + 0x98) : 0xFFFFFFFFu;
        uint32_t hi1 = mem_is_committed(self + 0x9c) ? MR32(self + 0x9c) : 0xFFFFFFFFu;
        if (lo1 != lo0 || hi1 != hi0) {
            static int shown = 0;
            if (shown++ < 12)
                fprintf(stderr, "[wk] #%ld **VECTOR MUDOU DURANTE O WALK** first 0x%08x->0x%08x%s"
                                "  last 0x%08x->0x%08x  (%ld -> %ld elementos)\n",
                        n, lo0, lo1, lo0 != lo1 ? " (REALOCOU!)" : "",
                        hi0, hi1, (long)((hi0 - lo0) >> 2), (long)((hi1 - lo1) >> 2));
        } else if (n <= g_maxdump) {
            fprintf(stderr, "[wk] #%ld END (vector intacto: 0x%08x..0x%08x)\n", n, lo0, hi0);
        }
    }
}


/* ---- CB=1: medir o container por DENTRO do laco -------------------------
 * O walker chama `obj->vt[0x38]` (0x0065b0c4 nos world::Object) a cada
 * elemento.  Nessa entrada, [esp] = 0x9252e1 (o retorno do walker) e
 * [esp+0x14] = o `ecx` que o walker empilhou no prologo = o CONTAINER.
 * Aqui lemos first/last do container DURANTE a caminhada: se `last` andar
 * (ou `first` mudar) no meio, a lista foi mutada/reallocada por dentro. */
static void (*orig_cb)(CPU *) = 0;
static long g_cb_n = 0, g_cb_shown = 0;
static uint32_t g_cb_lo = 0, g_cb_hi = 0;

static void wk_cb(CPU *c)
{
    uint32_t ret = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
    if (ret == 0x009252e1u) {
        uint32_t cont = MR32(c->esp + 0x14);
        uint32_t lo = (cont && mem_is_committed(cont + 0x98)) ? MR32(cont + 0x98) : 0;
        uint32_t hi = (cont && mem_is_committed(cont + 0x9c)) ? MR32(cont + 0x9c) : 0;
        long n = ++g_cb_n;
        if (n <= 30 || !g_cb_lo || lo != g_cb_lo || hi != g_cb_hi || (n % 500) == 0) {
            if (g_cb_shown < 200) { g_cb_shown++;
                fprintf(stderr, "[cb] #%ld obj=0x%08x container=0x%08x first=0x%08x last=0x%08x n=%ld esp=0x%08x\n",
                        n, c->ecx, cont, lo, hi, (hi >= lo) ? (long)((hi - lo) >> 2) : -1, c->esp); }
            g_cb_lo = lo; g_cb_hi = hi;
        }
    }
    if (orig_cb) orig_cb(c);
}

void pool_walkprobe_init(void)
{
    static int done = 0;
    if (done) return;
    done = 1;
    wk_cfg();
    const char *e = getenv("WALK");
    const char *r = getenv("WALKREG");
    int want_walk = (e && *e && e[0] != '0');
    int want_reg  = (r && *r && r[0] != '0');
    const char *cbe = getenv("CB");
    int want_cb = (cbe && *cbe && cbe[0] != '0');
    if (!want_walk && !want_reg && !want_cb) return;
    if (want_walk) {
        orig_walk = (void (*)(CPU *))guest_fn_at_addr(0x009252afu);
        if (orig_walk) { dispatch_patch(0x009252afu, wk_walk);
            fprintf(stderr, "[wk] ObjectManager::vt[0xac] (0x9252af) patched (WALK), skip=%s\n",
                    getenv("WALKSKIP") ? getenv("WALKSKIP") : "0"); }
        else fprintf(stderr, "[wk] 0x9252af NOT in fntab\n");
    }
    { const char *cb = getenv("CB");
      if (cb && *cb && cb[0] != '0') {
          orig_cb = (void (*)(CPU *))guest_fn_at_addr(0x0065b0c4u);
          if (orig_cb) { dispatch_patch(0x0065b0c4u, wk_cb);
              fprintf(stderr, "[wk] world::Object::vt[0x38] (0x65b0c4) patched (CB)\n"); }
          else fprintf(stderr, "[wk] 0x65b0c4 NOT in fntab\n"); } }
    fprintf(stderr, "[wk] cfg: WALK=%d WALSNAP=%d WALKSKIP=%d WALKREG=%d CB=%d WALKMAX=%ld WALKLIST=%ld\n",
            g_on, g_snap, g_skip, want_reg,
            (getenv("CB") && getenv("CB")[0] != '0'), g_maxdump, g_listn);
    if (want_walk || want_reg) {
        orig_reg = (void (*)(CPU *))guest_fn_at_addr(0x0092525au);
        if (orig_reg) { dispatch_patch(0x0092525au, wk_reg);
            fprintf(stderr, "[wk] ObjectManager::vt[0xa8] (0x92525a) addObject patched (WALKREG)\n"); }
        else fprintf(stderr, "[wk] 0x92525a NOT in fntab\n");
    }
}
