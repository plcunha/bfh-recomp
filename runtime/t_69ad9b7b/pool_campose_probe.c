/* pool_campose_probe.c — card t_69ad9b7b
 *
 * Pergunta: QUEM calcula a matriz que chega ao setter de basis de um
 * hfe::dx9rend::RenderView (vt+0x60 = 0x100c1406, que copia 12 bytes para
 * this+0x3c) e, portanto, onde morre a pose da camera do jogador?
 *
 * Dois lados, o mesmo instrumento:
 *   A) lado EXE  — sub_009cefde (o corpo que faz `call [[this+0x6e0]]->vt[0x60]`,
 *      cujo return address e' 0x9cf02e).  Wrapper por objcopy --redefine-sym
 *      (build_f3d.sh): sub_009cefde -> sub_009cefde_lifted, e este arquivo
 *      define sub_009cefde, entao TODOS os callers (diretos e virtuais) passam
 *      por aqui.
 *   B) lado RendDX9 — o proprio setter vt+0x60, instrumentado em
 *      pool_render_probe.c (CPBT=1), que mostra o MESMO dados quando a chamada
 *      vem do engine (ret=0x1007c41d) em vez do exe.
 *
 * Alem disso, CPGATE=1 arma os elos da cadeia da camera do jogador
 * (Game::vt[0xb8]=0x46667d, CameraTemplate::vt[0x50]=0x74e45f,
 * PlayerManager::vt[0x30]=0x4f528c getLocalPlayer, Player::vt[0x108]=0x6c49ff
 * -> camera, Player::vt[0x60]=0x6c491a -> slot, PM::vt[0x78]=0x4f5493
 * createPlayer) para comparar CLIENTE x HOST com o mesmo medidor.
 *
 * Knobs:  CPDEF=<n>  quantas entradas de sub_009cefde despejar (default 6)
 *         CPGATE=1   arma a cadeia da camera
 *         CPTALK=1   loga cada elo da cadeia (senao so' conta)
 * Sem CPDEF e sem CPGATE nada e' armado e nada e' impresso.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "module.h"

extern void dispatch_patch(uint32_t addr, void (*fn)(CPU*));
extern void *guest_fn_at_addr(uint32_t addr);
extern uint32_t module_nearest_fn(uint32_t addr, const char **mod);
extern unsigned long com_present_total(void);

static float f32(uint32_t a){ uint32_t u = MR32(a); float f; memcpy(&f, &u, 4); return f; }
static int env_on(const char *k){ const char *v = getenv(k); return v && *v && *v != '0'; }
static long env_l(const char *k, long d){ const char *v = getenv(k); return v && *v ? atol(v) : d; }

static void cp_bt(CPU *c, int maxn, uint32_t ra0){
    uint32_t bp = c->ebp, sp = c->esp;
    fprintf(stderr, "        cadeia EBP (ebp=0x%08x esp=0x%08x):\n", bp, sp);
    { const char *mn = 0; uint32_t mf = module_nearest_fn(ra0, &mn);
      fprintf(stderr, "        [ 0] ret 0x%08x%s%s sub_%08x +0x%x\n", ra0,
              mn ? " (" : "", mn ? mn : "", mn ? mf : 0u, mn ? ra0 - mf : 0u); }
    for (int i = 1; i <= maxn; i++){
        if (bp <= sp || bp > sp + 0x40000u || (bp & 3u)) break;
        if (!mem_is_committed(bp) || !mem_is_committed(bp + 4u)) break;
        uint32_t nb = MR32(bp), ra = MR32(bp + 4u);
        if (!ra || (ra & 3u)) break;
        { const char *mn = 0; uint32_t mf = module_nearest_fn(ra, &mn);
          if (mn) fprintf(stderr, "        [%2d] ret 0x%08x   (%s sub_%08x +0x%x)\n",
                          i, ra, mn, mf, ra - mf);
          else    fprintf(stderr, "        [%2d] ret 0x%08x   (exe/fora de modulo)\n", i, ra); }
        if (nb <= bp) break;
        bp = nb;
    }
    fflush(stderr);
}

static void cp_dump_rv(const char *tag, uint32_t rv){
    if (!rv || !mem_is_committed(rv + 0x78u)){ fprintf(stderr, "        %s rv=0x%08x n/c\n", tag, rv); return; }
    fprintf(stderr, "        %s rv=0x%08x vt=0x%08x mode=0x%08x fov=%.4f zn=%.4f zf=%.4f"
                    " +30=%.4f +34=%.4f +38=%.4f flags420=0x%08x 424=0x%08x\n",
            tag, rv, MR32(rv), MR32(rv + 0x18u), f32(rv + 0x24u), f32(rv + 0x28u),
            f32(rv + 0x2cu), f32(rv + 0x30u), f32(rv + 0x34u), f32(rv + 0x38u),
            MR32(rv + 0x420u), MR32(rv + 0x424u));
    fprintf(stderr, "        basis +3c=(%.4f %.4f %.4f) +4c=(%.4f %.4f %.4f)"
                    " +5c=(%.4f %.4f %.4f) +6c=(%.4f %.4f %.4f)\n",
            f32(rv+0x3cu), f32(rv+0x40u), f32(rv+0x44u),
            f32(rv+0x4cu), f32(rv+0x50u), f32(rv+0x54u),
            f32(rv+0x5cu), f32(rv+0x60u), f32(rv+0x64u),
            f32(rv+0x6cu), f32(rv+0x70u), f32(rv+0x74u));
}

/* ================= A) o lado EXE: sub_009cefde ============================ */
void sub_009cefde_lifted(CPU *c);
static long g_def_n, g_def_cap = 6;
static uint32_t g_def_last_this, g_def_last_rv;

void sub_009cefde(CPU *c){
    static int on = -1;
    if (on < 0){ on = (getenv("CPDEF") || env_on("CPGATE")) ? 1 : 0;
                 g_def_cap = env_l("CPDEF", 6); }
    if (on){
        uint32_t self = c->ecx;
        uint32_t ra   = mem_is_committed(c->esp) ? MR32(c->esp) : 0u;
        uint32_t rv   = (self && mem_is_committed(self + 0x6e0u)) ? MR32(self + 0x6e0u) : 0u;
        g_def_n++;
        g_def_last_this = self; g_def_last_rv = rv;
        if (g_def_n <= g_def_cap || (g_def_n % 500) == 0){
            fprintf(stderr, "[cp] sub_009cefde #%ld this=0x%08x ret=0x%08x"
                            " [this+0x6e0]=rv 0x%08x  (present=%lu)\n",
                    g_def_n, self, ra, rv, (unsigned long)com_present_total());
            cp_dump_rv("rv:", rv);
            cp_bt(c, 10, ra);
        }
    }
    sub_009cefde_lifted(c);
}

/* ================= A2) quem FORNECE a matriz: 0x473d18 e 0x6b946a ==========
 * 0x473d18(&out4x4, transform) = Matrix4::fromTransform: zero + 4 copias de
 *   16 bytes de transform[0x00/0x10/0x20/0x30] (0x463a28).  Se a matriz que
 *   chega ao setter tem NaN, o transform de origem tambem tem.
 * 0x6b946a = Player::vt[0x1e8] (o getter da camera do jogador local): o
 *   SITE 0x472d9e/0x472db9 do passe do mundo chama exatamente este slot.
 */
#define CP_SRC_CAP 6
void sub_00473d18_lifted(CPU *c);
static long g_mtx_n, g_mtx_w;
void sub_00473d18(CPU *c){
    static int on = -1;
    if (on < 0) on = (getenv("CPDEF") || env_on("CPSRC")) ? 1 : 0;
    if (on){
        uint32_t tr = mem_is_committed(c->esp + 4u) ? MR32(c->esp + 4u) : 0u;
        uint32_t ra = mem_is_committed(c->esp) ? MR32(c->esp) : 0u;
        g_mtx_n++;
        int world = (ra == 0x472ddcu);      /* o site do passe do mundo */
        if (world && g_mtx_w < CP_SRC_CAP) g_mtx_w++;
        if ((world && g_mtx_w <= CP_SRC_CAP) || (g_mtx_n % 2000) == 0){
            fprintf(stderr, "[cp] Matrix4::fromTransform #%ld out=0x%08x transform=0x%08x ret=0x%08x"
                            " present=%lu\n", g_mtx_n, c->ecx, tr, ra,
                    (unsigned long)com_present_total());
            if (mem_is_committed(tr + 60u))
                for (int r = 0; r < 4; r++)
                    fprintf(stderr, "[cp]   tr[%d] = %+11.6f %+11.6f %+11.6f %+11.6f\n", r,
                            (double)f32(tr + 16u*(uint32_t)r + 0u), (double)f32(tr + 16u*(uint32_t)r + 4u),
                            (double)f32(tr + 16u*(uint32_t)r + 8u), (double)f32(tr + 16u*(uint32_t)r + 12u));
            else fprintf(stderr, "[cp]   transform 0x%08x nao commitado\n", tr);
            fflush(stderr);
        }
    }
    sub_00473d18_lifted(c);
}

void sub_006b946a_lifted(CPU *c);
static long g_cam_n;
static uint32_t g_cam_last_this, g_cam_last_ret;
void sub_006b946a(CPU *c){
    static int on = -1;
    if (on < 0) on = (getenv("CPDEF") || env_on("CPSRC")) ? 1 : 0;
    if (on){
        uint32_t self = c->ecx;
        uint32_t ra = mem_is_committed(c->esp) ? MR32(c->esp) : 0u;
        g_cam_n++; g_cam_last_this = self; g_cam_last_ret = ra;
        sub_006b946a_lifted(c);
        if (g_cam_n <= CP_SRC_CAP || (g_cam_n % 300) == 0){
            uint32_t o = c->eax;
            fprintf(stderr, "[cp]   -> camera=0x%08x%s vt=0x%08x present=%lu\n", o,
                    (o && mem_is_committed(o)) ? "" : " (n/c)",
                    (o && mem_is_committed(o)) ? MR32(o) : 0u, (unsigned long)com_present_total());
            if (o && mem_is_committed(o + 0x50u))
                fprintf(stderr, "[cp]   cam[+00..+4c] = %08x %08x %08x %08x %08x %08x %08x %08x"
                                " %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x\n",
                        MR32(o), MR32(o+4), MR32(o+8), MR32(o+0xc), MR32(o+0x10), MR32(o+0x14),
                        MR32(o+0x18), MR32(o+0x1c), MR32(o+0x20), MR32(o+0x24), MR32(o+0x28),
                        MR32(o+0x2c), MR32(o+0x30), MR32(o+0x34), MR32(o+0x38), MR32(o+0x3c),
                        MR32(o+0x40), MR32(o+0x44), MR32(o+0x48), MR32(o+0x4c));
            if (o && mem_is_committed(o + 0x124u)){
                fprintf(stderr, "[cp]   cam state: +0x84=%u +0x88=%u +0x8c=%u | transform@+0x11c:\n",
                        MR32(o + 0x84u), MR32(o + 0x88u), MR32(o + 0x8cu));
                for (int r = 0; r < 4; r++)
                    fprintf(stderr, "[cp]     cam+11c[%d] = %+11.6f %+11.6f %+11.6f %+11.6f\n", r,
                            (double)f32(o + 0x11cu + 16u*(uint32_t)r + 0u),
                            (double)f32(o + 0x11cu + 16u*(uint32_t)r + 4u),
                            (double)f32(o + 0x11cu + 16u*(uint32_t)r + 8u),
                            (double)f32(o + 0x11cu + 16u*(uint32_t)r + 12u));
            }
            fflush(stderr);
        }
        return;
    }
    sub_006b946a_lifted(c);
}

/* ================= B) a cadeia da camera (virtual) ======================== */
typedef struct { const char *name; uint32_t va; void (*orig)(CPU*); long n;
                 uint32_t last_this, last_ret; int dump_ret_this; } cp_link;
static cp_link g_ck[8];
static int g_ckn;
static int g_cptalk;

#define CP_LINK(idx, kind) \
    static void cp_l##idx(CPU *c){ \
        cp_link *_l = &g_ck[idx]; \
        _l->n++; _l->last_this = c->ecx; \
        _l->last_ret = mem_is_committed(c->esp) ? MR32(c->esp) : 0u; \
        if (g_cptalk && (_l->n <= 8 || (_l->n % 500) == 0)) \
            fprintf(stderr, "[ck] %-22s #%ld this=0x%08x ret=0x%08x\n", \
                    _l->name, _l->n, c->ecx, _l->last_ret); \
        _l->orig(c); \
        if (g_cptalk && (_l->n <= 8 || (_l->n % 500) == 0)) \
            fprintf(stderr, "[ck] %-22s    -> eax=0x%08x (kind %d)\n", \
                    _l->name, c->eax, kind); \
    }
CP_LINK(0,0) CP_LINK(1,1) CP_LINK(2,2) CP_LINK(3,3)
CP_LINK(4,4) CP_LINK(5,5) CP_LINK(6,6) CP_LINK(7,7)

static void cp_add(const char *name, uint32_t va, void (*repl)(CPU*)){
    if (g_ckn >= 8) return;
    void *o = guest_fn_at_addr(va);
    if (!o){ fprintf(stderr, "[ck] 0x%08x sem corpo\n", va); return; }
    g_ck[g_ckn].name = name; g_ck[g_ckn].va = va;
    g_ck[g_ckn].orig = (void (*)(CPU*))o; g_ck[g_ckn].n = 0;
    dispatch_patch(va, repl);
    g_ckn++;
}

static void cp_report(void){
    if (g_def_n)
        fprintf(stderr, "[cp] sub_009cefde: %ld chamadas, ultimo this=0x%08x rv=0x%08x\n",
                g_def_n, g_def_last_this, g_def_last_rv);
    if (g_mtx_n)
        fprintf(stderr, "[cp] Matrix4::fromTransform: %ld chamadas\n", g_mtx_n);
    if (g_cam_n)
        fprintf(stderr, "[cp] Player::vt[1e8]: %ld chamadas, ultimo this=0x%08x ret=0x%08x\n",
                g_cam_n, g_cam_last_this, g_cam_last_ret);
    for (int i = 0; i < g_ckn; i++)
        fprintf(stderr, "[ck] %-22s calls=%ld last_this=0x%08x last_ret=0x%08x\n",
                g_ck[i].name, g_ck[i].n, g_ck[i].last_this, g_ck[i].last_ret);
    fflush(stderr);
}

void pool_campose_probe_init(void){
    if (!getenv("CPDEF") && !env_on("CPGATE") && !env_on("CPSRC")){
        fprintf(stderr, "[cp] CPDEF/CPGATE off (sub_009cefde ainda instrumentado, inerte)\n");
        return;
    }
    g_cptalk = env_on("CPTALK");
    atexit(cp_report);
    fprintf(stderr, "[cp] campose probe on (CPDEF cap=%ld talk=%d)\n", g_def_cap, g_cptalk);
    /* os elos, na ordem em que a cadeia os chama */
    cp_add("Game::vt[b8] creator",     0x46667du, cp_l0);   /* 0x46667d */
    cp_add("CameraTemplate vt[50]",    0x74e45fu, cp_l1);   /* factory 0x74e45f  */
    cp_add("PM::vt[30] getLocalPlayer",0x4f528cu, cp_l2);
    cp_add("Player::vt[108] camera",   0x6c49ffu, cp_l3);
    cp_add("Player::vt[60] slot",      0x6c491au, cp_l4);
    cp_add("PM::vt[78] createPlayer",  0x4f5493u, cp_l5);
    cp_add("PM::vt[38] setLocalPlayer",0x4f5290u, cp_l6);
    cp_add("Player::vt[104] setCamSlot", 0x6b7179u, cp_l7);
    fflush(stderr);
}
