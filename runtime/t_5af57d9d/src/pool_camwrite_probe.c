/* pool_camwrite_probe.c — card t_5af57d9d
 *
 * Pergunta: por que a matriz em camera+0x11c (a "view"/pose que o Camera::vt[0x18]
 * = 0x75163f grava via 0x478dfc(f_00750da2(ctrl, 0.0f))) sai NaN/default?
 *
 * Mede os TRES elos, cada um por objcopy --redefine-sym no shard + wrapper aqui
 * (todos os callers, diretos e virtuais, passam por aqui):
 *   0x75163f  sub_0075163f  Camera::vt[0x18]  -> chama 0x750da2 e 0x478dfc
 *   0x750da2  sub_00750da2  monta a matriz no proprio ctrl+0x2b0 (= camera+0x11c)
 *   0x850ef1  sub_00850ef1  o construtor de matriz (pos/rot -> 4x4)
 *
 * Knobs:
 *   CW=1            arma (sem isso nada imprime; os corpos continuam chamados)
 *   CW_CAP=<n>      chamadas despejadas por elo (default 8)
 *   CW_EVERY=<n>    depois do cap, 1 a cada n (default 200)
 *   CW_MIN=<n>      so' despeja de present >= n (default 0)
 *   CW_MAX=<n>      so' despeja ate' present <= n (default 0 = sem teto)
 *   CW_BT=1         cadeia EBP na entrada de 0x75163f
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "module.h"

extern unsigned long com_present_total(void);

static float f32(uint32_t a){ uint32_t u = MR32(a); float f; memcpy(&f, &u, 4); return f; }
static int env_on(const char *k){ const char *v = getenv(k); return v && *v && *v != '0'; }
static long env_l(const char *k, long d){ const char *v = getenv(k); return v && *v ? atol(v) : d; }

static int g_on = -1;
static long g_cap = 8, g_every = 200, g_min = 0, g_max = 0;
static int g_bt = 0;
static int g_mode_override = -1;   /* CWMODE=<n>: A/B do arg passado a Camera::vt[0x18] */
static int g_tgt_on = -1;          /* CWTGT=1: chama FreeCamera::updateTarget antes do update */
static int g_dap_on = -1;          /* CWDAP=1: chama o CONSTRUTOR de matriz do jogo (0x750da2) direto */
static void cw_cfg(void){
    if (g_on >= 0) return;
    g_on = env_on("CW");
    g_cap = env_l("CW_CAP", 8);
    g_every = env_l("CW_EVERY", 200);
    if (g_every < 1) g_every = 200;
    g_min = env_l("CW_MIN", 0);
    g_max = env_l("CW_MAX", 0);
    g_bt = env_on("CW_BT");
    g_tgt_on = env_on("CWTGT");
    g_dap_on = env_on("CWDAP");
    { const char *v = getenv("CWMODE"); if (v && *v) g_mode_override = (int)strtol(v, 0, 0); }
}
static int cw_want(long n){
    unsigned long p = com_present_total();
    if (!g_on) return 0;
    if (g_min && p < (unsigned long)g_min) return 0;
    if (g_max && p > (unsigned long)g_max) return 0;
    return (n <= g_cap) || (g_every && (n % g_every) == 0);
}
static void cw_mat(const char *tag, uint32_t a){
    if (!a || !mem_is_committed(a + 60u)){ fprintf(stderr, "      [cw] %s @%08x n/c\n", tag, a); return; }
    for (int r = 0; r < 4; r++)
        fprintf(stderr, "      [cw] %s[%d] = %+13.6f %+13.6f %+13.6f %+13.6f\n", tag, r,
                (double)f32(a + 16u*(uint32_t)r), (double)f32(a + 16u*(uint32_t)r + 4u),
                (double)f32(a + 16u*(uint32_t)r + 8u), (double)f32(a + 16u*(uint32_t)r + 12u));
}
static void cw_v3(const char *tag, uint32_t a){
    if (!a || !mem_is_committed(a + 8u)){ fprintf(stderr, "      [cw] %s @%08x n/c\n", tag, a); return; }
    fprintf(stderr, "      [cw] %s @%08x = (%+13.6f %+13.6f %+13.6f)\n", tag, a,
            (double)f32(a), (double)f32(a + 4u), (double)f32(a + 8u));
}
static int cw_ok(uint32_t a){ return a > 0x1000u && mem_is_committed(a + 12u); }

/* ===================== 0x75163f  Camera::vt[0x18] ========================= */
extern void sub_00758630_lifted(CPU *c);   /* FreeCamera::updateTarget() */
extern void sub_00750da2_lifted(CPU *c);   /* construtor de matriz do controlador */
/* o corpo foi renomeado (build_f3d.sh); os callers diretos do exe continuam
 * chamando sub_00758630, entao o simbolo tem de existir aqui. */
void sub_00758630(CPU *c){ sub_00758630_lifted(c); }
void sub_0075163f_lifted(CPU *c);
static long g_n63 = 0;
static uint32_t g_last63 = 0;
static long g_mode[16];

void sub_0075163f(CPU *c){
    cw_cfg();
    uint32_t self = c->ecx;
    uint32_t arg  = c->esp && mem_is_committed(c->esp + 4u) ? MR32(c->esp + 4u) : 0xffffffffu;
    uint32_t ra   = c->esp && mem_is_committed(c->esp) ? MR32(c->esp) : 0;
    g_n63++; g_last63 = self;
    if (arg < 16u) g_mode[arg]++;
    int show = cw_want(g_n63);
    if (show){
        fprintf(stderr, "[cw] 75163f #%ld present=%lu this=%08x arg=%u ret=%08x m84=%08x m9c=%08x"
                        " lst34=%08x tgt198=%08x\n",
                g_n63, com_present_total(), self, arg, ra,
                cw_ok(self + 0x88u) ? MR32(self + 0x84u) : 0,
                cw_ok(self + 0xa0u) ? MR32(self + 0x9cu) : 0,
                cw_ok(self + 0x38u) ? MR32(self + 0x34u) : 0,
                cw_ok(self + 0x19cu) ? MR32(self + 0x198u) : 0);
        cw_mat("pre 11c", self + 0x11cu);
        { uint32_t ctrl = self - 0x194u;
          fprintf(stderr, "      [cw] ctrl=%08x +14=%08x +34=%08x +f4=%08x\n", ctrl,
                  cw_ok(ctrl + 0x18u) ? MR32(ctrl + 0x14u) : 0,
                  cw_ok(ctrl + 0x38u) ? MR32(ctrl + 0x34u) : 0,
                  cw_ok(ctrl + 0xf8u) ? MR32(ctrl + 0xf4u) : 0);
          cw_mat("ctrl.b0", ctrl + 0xb0u); }
        if (g_bt && c->ebp > c->esp && (uint32_t)(c->ebp - c->esp) < 0x40000u){
            uint32_t bp = c->ebp;
            for (int i = 1; i <= 6; i++){
                if (bp <= c->esp || (bp & 3u) || !mem_is_committed(bp + 4u)) break;
                uint32_t nb = MR32(bp), r = MR32(bp + 4u);
                fprintf(stderr, "      [cw] bt[%d] ret=%08x\n", i, r);
                if (nb <= bp) break; bp = nb;
            }
        }
    }
    if (g_tgt_on && arg == 9u && c->esp && mem_is_committed(c->esp + 4u)){
        uint32_t save = c->ecx;
        c->ecx = self;
        PUSH32(0x00c0ffeeu);
        sub_00758630_lifted(c);          /* FreeCamera::updateTarget() -- a propria logica do jogo */
        c->ecx = save;
        if (show) fprintf(stderr, "[cw] 75163f #%ld CWTGT -> +198=%08x +19c=%02x\n", g_n63,
                          cw_ok(self + 0x19cu) ? MR32(self + 0x198u) : 0,
                          cw_ok(self + 0x1a0u) ? MR8(self + 0x19cu) : 0);
    }
    if (g_dap_on && arg == 9u){
        uint32_t ctrl = self - 0x194u, save_ecx = c->ecx, save_eip = c->eip;
        PUSH32(0u);                    /* float 0.0f: o MESMO argumento que o modo 6 passa */
        PUSH32(0x00c0ff11u);           /* retorno falso (o corpo faz ret 4) */
        c->ecx = ctrl;
        sub_00750da2_lifted(c);        /* construtor de matriz do PROPRIO jogo */
        c->ecx = save_ecx; c->eip = save_eip;
        if (cw_ok(self + 0x12cu))
            for (int i = 0; i < 16; i++) MR32(self + 0x11cu + (uint32_t)i * 4u) = MR32(c->eax + (uint32_t)i * 4u);
        if (show){ fprintf(stderr, "[cw] 75163f #%ld CWDAP -> 11c:\n", g_n63);
                   cw_mat("  dap", self + 0x11cu); }
    }
    if (g_mode_override >= 0 && arg == 9u && c->esp && mem_is_committed(c->esp + 4u)){
        MR32(c->esp + 4u) = (uint32_t)g_mode_override;
        arg = (uint32_t)g_mode_override;
        if (show) fprintf(stderr, "[cw] 75163f #%ld OVERRIDE arg 9 -> %d\n", g_n63, g_mode_override);
    }
    sub_0075163f_lifted(c);
    if (show){
        fprintf(stderr, "[cw] 75163f #%ld <- done eax=%08x m84=%08x\n", g_n63, c->eax,
                cw_ok(self + 0x88u) ? MR32(self + 0x84u) : 0);
        cw_mat("post11c", self + 0x11cu);
        fflush(stderr);
    }
}
/* ===================== 0x7515a0  Camera::vt[0x10] =========================
 * O getter da view usado pelo passe do mundo (0x472dd3 -> 0x472ddc).  Com
 * arg != 0 ele RECALCULA a matriz: modo 6 -> 0x750da2; qualquer outro modo ->
 * controller(-0x194)->vt[0x78] (0x92b8d3) -> copia para camera+0x11c.  Com
 * arg == 0 devolve o cache camera+0x11c.  Knob CW (mesmo). */
extern void sub_007515a0_lifted(CPU *c);
static long g_n510 = 0;
void sub_007515a0(CPU *c){
    cw_cfg();
    uint32_t self = c->ecx;
    float arg = (c->esp && mem_is_committed(c->esp + 4u)) ? f32(c->esp + 4u) : 0.0f;
    uint32_t ra = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    g_n510++;
    sub_007515a0_lifted(c);
    if (cw_want(g_n510)){
        fprintf(stderr, "[cw] 7515a0 #%ld present=%lu this=%08x arg=%.6f ret=%08x -> %08x m84=%08x\n",
                g_n510, com_present_total(), self, (double)arg, ra, c->eax,
                cw_ok(self + 0x88u) ? MR32(self + 0x84u) : 0);
        cw_mat("view", c->eax);
        fflush(stderr);
    }
}

/* ===================== 0x750da2  construtor da matriz ==================== */
void sub_00750da2_lifted(CPU *c);
static long g_n0d = 0;
void sub_00750da2(CPU *c){
    cw_cfg();
    uint32_t ctrl = c->ecx;
    float t = (c->esp && mem_is_committed(c->esp + 4u)) ? f32(c->esp + 4u) : -1.0f;
    g_n0d++;
    int show = cw_want(g_n0d);
    if (show){
        fprintf(stderr, "[cw] 750da2 #%ld present=%lu ctrl=%08x t=%.6f ret=%08x\n",
                g_n0d, com_present_total(), ctrl, (double)t,
                (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0);
        cw_v3("  c+300", ctrl + 0x300u);
        cw_v3("  c+2f0", ctrl + 0x2f0u);
        cw_v3("  c+310", ctrl + 0x310u);
        fprintf(stderr, "      [cw]   c+2fc=%+.6f c+31c=%+.6f c+32c=%08x c+33c=%08x\n",
                (double)f32(ctrl + 0x2fcu), (double)f32(ctrl + 0x31cu),
                MR32(ctrl + 0x32cu), cw_ok(ctrl + 0x340u) ? MR32(ctrl + 0x33cu) : 0);
    }
    sub_00750da2_lifted(c);
    if (show){
        fprintf(stderr, "[cw] 750da2 #%ld <- eax=%08x\n", g_n0d, c->eax);
        cw_mat("out", c->eax);
        fflush(stderr);
    }
}

/* ===================== 0x850ef1  monta a 4x4 ============================= */
void sub_00850ef1_lifted(CPU *c);
static long g_n0e = 0;
void sub_00850ef1(CPU *c){
    cw_cfg();
    uint32_t out = c->ecx, edx = c->edx;
    uint32_t a1 = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    uint32_t a2 = (c->esp && mem_is_committed(c->esp + 8u)) ? MR32(c->esp + 8u) : 0;
    uint32_t a3 = (c->esp && mem_is_committed(c->esp + 12u)) ? MR32(c->esp + 12u) : 0;
    g_n0e++;
    int show = cw_want(g_n0e);
    if (show){
        fprintf(stderr, "[cw] 850ef1 #%ld present=%lu out=%08x edx=%08x a1=%08x a2=%08x a3=%08x ret=%08x\n",
                g_n0e, com_present_total(), out, edx, a1, a2, a3,
                (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0);
        cw_v3("  edx ", edx);
        cw_v3("  a1  ", a1);
        cw_v3("  a2  ", a2);
        cw_v3("  a3  ", a3);
    }
    sub_00850ef1_lifted(c);
    if (show){ cw_mat("out0ef1", c->eax && c->eax == out ? c->eax : out); fflush(stderr); }
}

/* nome da classe a partir da vtable (RTTI MSVC x86):
 * vt[-4] = CompleteObjectLocator {sig,off,cd,pTypeDescriptor,pClassDescriptor}
 * pTypeDescriptor+8 = o proprio nome (".?AV<Classe>@@", inline). */
static void cw_class(const char *tag, uint32_t vt){
    char out[96]; out[0] = 0;
    if (vt > 0x1000u && mem_is_committed(vt - 4u)){
        uint32_t col = MR32(vt - 4u);
        if (col > 0x1000u && mem_is_committed(col + 0x10u)){
            uint32_t td = MR32(col + 0xcu);
            if (td > 0x1000u && mem_is_committed(td + 12u)){
                int j = 0;
                for (; j < 90; j++){
                    if (!mem_is_committed(td + 8u + (uint32_t)j)) break;
                    uint8_t ch = MR8(td + 8u + (uint32_t)j);
                    if (!ch) break;
                    out[j] = (char)ch;
                }
                out[j] = 0;
            }
        }
    }
    fprintf(stderr, "      [cw] class(%s) vt=%08x = %s\n", tag, vt, out[0] ? out : "?");
}

/* ============ CW_CHAIN: quem decide o arg passado a Camera::vt[0x18] ========
 * sub_006b3c0b (0x6b3c0b) e' o tick do controlador da camera: ele chama
 * camera.vt[0x18](state=[ctrl+0xac],0,0,0).  Medido na rodada CW1: o state e'
 * SEMPRE 9 (nunca 6 = o caminho que monta a matriz), entao a matriz de
 * camera+0x11c nunca e' recalculada.  Aqui se nomeia a origem do 9:
 *   ctrl->vt[0x54]() -> find(vt[0xc]==0xe9982c) (0x465d6f) -> obj->vt[0x1b8]()
 *   -> [ctrl+0xac]
 * Knob: CW_CHAIN=1
 */
extern void sub_006b3c0b_lifted(CPU *c);
extern void sub_00465d6f_lifted(CPU *c);
typedef void (*cw_fn)(CPU *c);
extern void *guest_fn_raw(uint32_t addr);
extern void dispatch_patch(uint32_t addr, cw_fn fn);

static int g_chain = -1;
static int cw_chain_on(void){ if (g_chain < 0) g_chain = env_on("CW_CHAIN"); return g_chain; }
static long g_nctrl, g_nfind, g_nfind2, g_nstate;
/* Um wrapper por alvo (dispatch_patch nao carrega contexto: se dois alvos
 * compartilhassem o MESMO wrapper, g_orig apontaria para o corpo do ultimo e a
 * chamada iria para outra funcao).  Tabela de slots, como o gtrace. */
#define CW_SLOT 8
static cw_fn   g_slot_orig[CW_SLOT];
static uint32_t g_slot_tgt[CW_SLOT];
static int     g_slot_n;

#define CW_WRAP(k) static void cw_st##k(CPU *c){ \
    cw_fn f = g_slot_orig[k]; if (f) f(c); \
    g_nstate++; \
    if (cw_want(g_nstate)) \
        fprintf(stderr, "[cw] state1b8(%08x) #%ld present=%lu this=%08x -> eax=%d (0x%x)\n", \
                g_slot_tgt[k], g_nstate, com_present_total(), c->ecx, (int)c->eax, c->eax); }
CW_WRAP(0) CW_WRAP(1) CW_WRAP(2) CW_WRAP(3)
CW_WRAP(4) CW_WRAP(5) CW_WRAP(6) CW_WRAP(7)
static cw_fn cw_slot_fn[CW_SLOT] = { cw_st0, cw_st1, cw_st2, cw_st3, cw_st4, cw_st5, cw_st6, cw_st7 };

void sub_006b3c0b(CPU *c){
    cw_cfg();
    uint32_t ctrl = c->ecx;
    g_nctrl++;
    uint32_t vt = cw_ok(ctrl + 3u) ? MR32(ctrl) : 0;
    uint32_t t1e8 = vt ? MR32(vt + 0x1e8u) : 0;
    uint32_t t54  = vt ? MR32(vt + 0x54u)  : 0;
    uint32_t t1c  = vt ? MR32(vt + 0x1cu)  : 0;
    uint32_t t18  = vt ? MR32(vt + 0x18u)  : 0;
    int show = cw_chain_on() && cw_want(g_nctrl);
    if (show){
        fprintf(stderr, "[cw] 6b3c0b #%ld present=%lu ctrl=%08x vt=%08x dt=%.6f"
                        " st=0x%x | vt1e8=%08x vt54=%08x vt1c=%08x vt18=%08x\n",
                g_nctrl, com_present_total(), ctrl, vt,
                (c->esp && mem_is_committed(c->esp + 4u)) ? (double)f32(c->esp + 4u) : -1.0,
                cw_ok(ctrl + 0xb0u) ? MR32(ctrl + 0xacu) : 0,
                t1e8, t54, t1c, t18);
        cw_class("ctrl", vt);
    }
    sub_006b3c0b_lifted(c);
    if (show)
        fprintf(stderr, "[cw] 6b3c0b #%ld <- st=0x%x\n", g_nctrl,
                cw_ok(ctrl + 0xb0u) ? MR32(ctrl + 0xacu) : 0);
}

void sub_00465d6f(CPU *c){
    cw_cfg();
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    uint32_t list = c->ecx, tag = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    g_nfind++;
    sub_00465d6f_lifted(c);
    if (!cw_chain_on() || ret != 0x6b3d22u) return;   /* so' o site do Player::tickCamera */
    g_nfind2++;
    uint32_t obj = c->eax, v = cw_ok(obj + 3u) ? MR32(obj) : 0;
    uint32_t t = v ? MR32(v + 0x1b8u) : 0;
    if (cw_want(g_nfind2)){
        fprintf(stderr, "[cw] 465d6f(site) #%ld present=%lu list=%08x tag=%08x found=%08x vt=%08x vt1b8=%08x\n",
                g_nfind2, com_present_total(), list, tag, obj, v, t);
        cw_class("list", cw_ok(list + 3u) ? MR32(list) : 0);
        cw_class("found", v);
    }
    if (t){
        int slot = -1;
        for (int i = 0; i < g_slot_n; i++) if (g_slot_tgt[i] == t) { slot = i; break; }
        if (slot < 0 && g_slot_n < CW_SLOT){
            slot = g_slot_n++;
            void *raw = guest_fn_raw(t);
            if (raw){ g_slot_orig[slot] = (cw_fn)raw; g_slot_tgt[slot] = t;
                      dispatch_patch(t, cw_slot_fn[slot]);
                      fprintf(stderr, "[cw] dispatch_patch vt+0x1b8 = %08x (slot %d)\n", t, slot); }
        }
    }
}

void pool_camwrite_probe_init(void){
    cw_cfg();
    if (!g_on){ fprintf(stderr, "[cw] CW off (wrappers inertes)\n"); return; }
    fprintf(stderr, "[cw] camwrite probe on (cap=%ld every=%ld min=%ld max=%ld bt=%d chain=%d)\n",
            g_cap, g_every, g_min, g_max, g_bt, cw_chain_on());
}
