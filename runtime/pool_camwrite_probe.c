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
#include <math.h>
#include "module.h"

extern unsigned long com_present_total(void);
extern uint32_t bfh_gcall(CPU *c, uint32_t fn, uint32_t this_, const uint32_t *args, int nargs);
extern void bfh_str_build(uint32_t s, const char *src, uint32_t n);

/* (card t_94032453) SPAWNAT=<present>: UMA vez, mede os tres portoes do
 * deserializador de spawn 0x4e3d86 (o jogo o chama sozinho em 0x4e59c7, com o
 * nome do soldado, e ele aborta antes de Player::applySpawnData 0x6b4751):
 *   0x4e3e46  ClassManager[0x11df160]->vt[0x48]("Backend")   -> cls
 *   0x4e3e8e  cls->vt[0x20]()                                -> provedor
 *   0x4e3ea4  provedor->vt[0x18]()                           -> dados de spawn
 * Qualquer um nulo manda o deserializador para 0x4e3f68 (desiste: eax=-1,
 * applySpawnData nunca roda, player+0x164 fica 0xffffffff). */
static int g_sp_at = -1, g_sp_done = 0;
static void cw_spawn_stage(CPU *c){
    if (g_sp_at < 0){ const char *v = getenv("SPAWNAT"); g_sp_at = (v && *v) ? atoi(v) : 0; }
    if (!g_sp_at || g_sp_done) return;
    if ((long)com_present_total() < g_sp_at) return;
    g_sp_done = 1;
    {
        uint32_t cm = mem_is_committed(0x11df160u) ? MR32(0x11df160u) : 0;
        uint32_t cmvt = (cm && mem_is_committed(cm)) ? MR32(cm) : 0;
        uint32_t f48 = (cmvt && mem_is_committed(cmvt + 0x48u)) ? MR32(cmvt + 0x48u) : 0;
        uint32_t bstr, cls = 0, prov = 0, data = 0;
        fprintf(stderr, "[sp] SPAWNAT=%d ClassManager=%08x vt=%08x vt[0x48]=%08x\n",
                g_sp_at, cm, cmvt, f48);
        if (!f48 || !cm){ fflush(stderr); return; }
        bstr = (c->esp - 0x400u) & ~0x0fu;
        if (!mem_is_committed(bstr) || !mem_is_committed(bstr + 0x20u)){ fflush(stderr); return; }
        bfh_str_build(bstr, "Backend", 7);
        { uint32_t a[1]; a[0] = bstr; cls = bfh_gcall(c, f48, cm, a, 1); }
        fprintf(stderr, "[sp]  estagio2  ClassManager.vt[0x48](\"Backend\") -> %08x %s\n",
                cls, cls ? "" : " (NULL: o registrador Backend nao existe)");
        if (cls && mem_is_committed(cls)){
            uint32_t v = MR32(cls);
            prov = (v && mem_is_committed(v + 0x20)) ? bfh_gcall(c, MR32(v + 0x20), cls, 0, 0) : 0;
            fprintf(stderr, "[sp]  estagio2b cls->vt[0x20]() -> %08x %s\n",
                    prov, prov ? "" : " (NULL)");
            if (prov && mem_is_committed(prov)){
                uint32_t v2 = MR32(prov);
                data = (v2 && mem_is_committed(v2 + 0x18)) ? bfh_gcall(c, MR32(v2 + 0x18), prov, 0, 0) : 0;
                fprintf(stderr, "[sp]  estagio2c provedor->vt[0x18]() -> %08x %s\n", data,
                        data ? "(NAO-NULO: o spawn tem tudo p/ applySpawnData)"
                             : "(NULL: e' AQUI que o spawn morre)");
            }
        }
        fflush(stderr);
    }
}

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
    cw_spawn_stage(c);
    if (arg < 16u) g_mode[arg]++;
    /* (card t_94032453) detector de VINCULO: camera+0x34 (alvo) e camera+0x198
     * (ponteiro refcounted do alvo) mudando de valor.  Imprime SEMPRE, fora do
     * cap: se o possess/spawn instalar o alvo, a linha diz em que present. */
    if (cw_ok(self + 0x38u)){
        uint32_t v34 = MR32(self + 0x34u);
        uint32_t v198 = cw_ok(self + 0x19cu) ? MR32(self + 0x198u) : 0;
        static uint32_t l34 = 0xffffffffu, l198 = 0xffffffffu;
        if (v34 != l34 || v198 != l198){
            fprintf(stderr, "[cw] **BIND** present=%lu call#%ld this=%08x arg=%u"
                            " camera+0x34: %08x->%08x  camera+0x198: %08x->%08x"
                            " [198+4]=%08x\n",
                    com_present_total(), g_n63, self, arg, l34, v34, l198, v198,
                    (v198 && cw_ok(v198 + 8u)) ? MR32(v198 + 4u) : 0);
            l34 = v34; l198 = v198;
            fflush(stderr);
        }
    }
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
        { uint32_t ctrl = self - 0x194u;
          cw_v3("  pose ctrl+2f0", ctrl + 0x2f0u);
          cw_v3("  pose ctrl+300", ctrl + 0x300u);
          cw_v3("  pose ctrl+310", ctrl + 0x310u);
          fprintf(stderr, "      [cw]   ctrl+2fc=%+.6f ctrl+31c=%+.6f ctrl+330=%08x ctrl+334=%08x\n",
                  (double)f32(ctrl + 0x2fcu), (double)f32(ctrl + 0x31cu),
                  cw_ok(ctrl + 0x338u) ? MR32(ctrl + 0x330u) : 0,
                  cw_ok(ctrl + 0x338u) ? MR32(ctrl + 0x334u) : 0); }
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

/* ============ 0x7501fe — FreeCamera::composeViewFromPlayer ================
 * card t_c987ca72: e' o ramo "de jogo" de 0x7515a0 (modo 6 com cam+0x9c != -1).
 * Corpo (disasm 0x7501fe):
 *   player = PM.vt[0x20](base+0x230)        // mapa +0x54, chave = [player+0x140]
 *   if (!player) return base->vt[0x78]()    // fallback: cache base+0xb0
 *   if (!player->vt[0x7c]()) return base->vt[0x78]()   // <- bool [player+0x15d]
 *   cam = player->vt[0x1e8](0); no = cam->vt[0x0c](0xe9958c);  M = no->vt[0x78]()
 *   ... monta EYE a partir de M (linhas 0..2/3, translacao) e de base+0x27c,
 *       e chama 0x850ef1(out=base+0x2b0 (= cam+0x11c), eye, alvo, up)
 * O gate extra medido (PC4): [player+0x15d] == 0 nesta sessao (o ctor 0x4656b2
 * grava 1, o reset 0x6bfa5d grava 0) e o corpo sai pelo fallback NaN.
 * Knob: SPDBG=1 (log capturado; sem ele o wrapper e' pass-through).
 */
extern void sub_007501fe_lifted(CPU *c);
static uint32_t cw_get(uint32_t a);
static void cw_put(uint32_t a, uint32_t v);
static long g_n1fe;
static int cw1fe_want(long n){ return n < 6 || (n % 60) == 0; }
void sub_007501fe(CPU *c){
    int dbg = env_on("SPDBG");
    long n = g_n1fe++;
    uint32_t self = c->ecx;
    if (dbg && cw1fe_want(n)){
        uint32_t pm = cw_get(0x11fd0b4u), pmvt = pm ? cw_get(pm) : 0;
        uint32_t f20 = pmvt ? cw_get(pmvt + 0x20u) : 0;
        uint32_t key = cw_get(self + 0x230u), pl = 0;
        if (f20){ uint32_t a[1]; a[0] = key; pl = bfh_gcall(c, f20, pm, a, 1); }
        fprintf(stderr, "[c1fe] #%ld present=%lu base=%08x key(+230=cam+9c)=%08x player=%08x"
                        " flag(+15d)=%u mode(cam+84)=%u 34(+34)=%08x\n",
                n, com_present_total(), self, key, pl,
                (unsigned)MR8(pl + 0x15du), cw_get(self + 0x218u), cw_get(self + 0x34u));
        fprintf(stderr, "[c1fe]   M(base+b0):");
        for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(self + 0xb0u + 4u*(uint32_t)k));
        fprintf(stderr, "\n[c1fe]   base+27c=(%.4g %.4g %.4g) base+2f0=(%.4g %.4g %.4g) base+310=(%.4g %.4g %.4g)\n",
                (double)MRF32(self+0x27cu), (double)MRF32(self+0x280u), (double)MRF32(self+0x284u),
                (double)MRF32(self+0x2f0u), (double)MRF32(self+0x2f4u), (double)MRF32(self+0x2f8u),
                (double)MRF32(self+0x310u), (double)MRF32(self+0x314u), (double)MRF32(self+0x318u));
    }
    sub_007501fe_lifted(c);
    if (dbg && cw1fe_want(n)){
        fprintf(stderr, "[c1fe] #%ld <- eax=%08x:", n, c->eax);
        if (c->eax && mem_is_committed(c->eax + 60u))
            for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(c->eax + 4u*(uint32_t)k));
        fprintf(stderr, "\n");
    }
}


/* ============ LRSET (card t_08703d44) ====================================
 * Objetivo: identificar o PCO do JOGADOR LOCAL (objeto real do nivel) e
 * instalar o alvo no caminho EXISTENTE da camera, sem matriz sintetica:
 *
 *   - camera base = cam - 0x194 (cam = player->vt[0x1e8](0), vt 0xe20024)
 *   - cam+0x34  = campo de ALVO do FreeCamera (Entity*); o lift nao tem
 *                 escritor dele, entao o campo fica 0 e o update 0x751803
 *                 cai no ramo "sem alvo".
 *   - cam+0x198 = handle refcontado do alvo (o que 0x750da2 le em 0x32c)
 *   - 0x758630  = updateTarget do jogo: resolve cam+0x198 a partir de cam+0x34
 *   - 0x75163f  = Camera::vt[0x18] setMode(mode, alvo, 0, 1); modo 6 aceita
 *                 o alvo EXPLICITO em [ebp+0xc] (disasm 0x7516d1) e grava
 *                 cam+0x198 (refcount), cam+0xa0 (matriz do alvo) e chama
 *                 0x750da2 -> cam+0x11c.  E' o metodo do jogo.
 *
 * Criterio de identificacao do PCO local (medido, nao fabricado):
 *   a) o objeto que Player::tickCamera usa: player->vt[0x54]() -> 0x465d6f
 *      -> vt[0x1b8]() = estado da camera; se esse objeto tiver vt de
 *      PlayerControlObject (0xe06254/0xe06444) ele E' o PCO do jogador.
 *   b) varredura do heap por vt 0xe06254/0xe06444 e teste de vinculo:
 *      o ponteiro do Player aparece dentro do PCO (ou vice-versa) no
 *      intervalo [0,0x800); idem para [ClientInterface+0x2c].
 * Knobs: LR=1 LRAT=<present> LRCAP=<n> LRNOWRITE=1 LRWIN2_HI=0x2c000000
 *        LRMODE=<mode> (default 6)
 */
static int g_lr = -1, g_lr_at = -1, g_lr_done, g_lr_nowrite = -1, g_lr_cap = -1;
static uint32_t g_lr_win2_hi, g_lr_mode;
/* card t_558d87cd — CAMGAME: o harness guarda a view que o JOGO compos em
 * camera+0x11c (0x750da2, a partir do PCO colocado) e com.c usa-a para TODOS
 * os draws inertes do passe de cena (uma camera por present, nao o fit). */
static float g_cam_snap[16];
static int   g_cam_snap_ok;
int cw_cam_snapshot(float *out){
    if (!g_cam_snap_ok) return 0;
    for (int i = 0; i < 16; i++) out[i] = g_cam_snap[i];
    return 1;
}
static void cw_snap_cam(uint32_t cam){
    int ok = 1;
    for (int i = 0; i < 16; i++){
        float f = MRF32(cam + 0x11cu + 4u*(uint32_t)i);
        g_cam_snap[i] = f;
        if (!(f > -1e30f && f < 1e30f)) ok = 0;
    }
    g_cam_snap_ok = ok;
    fprintf(stderr, "[pw] CAMGAME snapshot cam+11c %s:", ok ? "ok" : "NaN");
    if (ok) for (int i = 0; i < 16; i++) fprintf(stderr, " %.4g", (double)g_cam_snap[i]);
    fprintf(stderr, "\n");
}
/* recompoe camera+0x11c pela orbita do jogo (0x750da2) depois de ajustar a
 * distancia ctrl+0x31c/0x2fc, e guarda a view.  t>0 escolhe o ramo
 * olho = alvo + dist*norm(-ctrl+0x2f0). */
/* card t_558d87cd — monta a view por look-at com a MESMA convencao que o
 * 0x850ef1 do jogo usa (medida): r=norm(f x up), u=f x r, linhas [r;u;f;t]
 * com t=-eye·axis.  Fonte da pose = o PCO (PLAT/PLEYE/PLDIST). */
static void cw_lookat_view(const float eye[3], const float at[3], const float upi[3], float V[16]){
    float f[3] = { at[0]-eye[0], at[1]-eye[1], at[2]-eye[2] };
    float fl = sqrtf(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]);
    if (!(fl > 1e-9f)){ f[0]=0; f[1]=0; f[2]=1; fl=1; }
    for (int k=0;k<3;k++) f[k] /= fl;
    float up[3] = { upi[0], upi[1], upi[2] };
    float r[3] = { f[1]*up[2]-f[2]*up[1], f[2]*up[0]-f[0]*up[2], f[0]*up[1]-f[1]*up[0] };
    float rl = sqrtf(r[0]*r[0]+r[1]*r[1]+r[2]*r[2]);
    if (!(rl > 1e-6f)){ r[0]=1; r[1]=0; r[2]=0; rl=1; }
    for (int k=0;k<3;k++) r[k] /= rl;
    float u[3] = { f[1]*r[2]-f[2]*r[1], f[2]*r[0]-f[0]*r[2], f[0]*r[1]-f[1]*r[0] };
    V[0]=r[0]; V[1]=r[1]; V[2]=r[2]; V[3]=0.f;
    V[4]=u[0]; V[5]=u[1]; V[6]=u[2]; V[7]=0.f;
    V[8]=f[0]; V[9]=f[1]; V[10]=f[2]; V[11]=0.f;
    V[12]=-(eye[0]*r[0]+eye[1]*r[1]+eye[2]*r[2]);
    V[13]=-(eye[0]*u[0]+eye[1]*u[1]+eye[2]*u[2]);
    V[14]=-(eye[0]*f[0]+eye[1]*f[1]+eye[2]*f[2]);
    V[15]=1.f;
}
static int cw_v3env(const char *k, float o[3]);
static void cw_camgame_settle(CPU *c, uint32_t cam){
    uint32_t cb = cam - 0x194u;
    /* o MESMO olho/alvo que a matriz do PCO carrega (linhas 3/4 do PLMTX):
     * reafirma nos campos do controlador do jogo, para a orbita de 0x750da2
     * nao depender de qual objeto (base/interface) o setMode leu. */
    { float e[3], a[3];
      if (cw_v3env("PLEYE", e)){ MRF32(cb+0x2f0u)=e[0]; MRF32(cb+0x2f4u)=e[1]; MRF32(cb+0x2f8u)=e[2]; }
      if (cw_v3env("PLAT", a)){ MRF32(cb+0x310u)=a[0]; MRF32(cb+0x314u)=a[1]; MRF32(cb+0x318u)=a[2]; } }
    float d = (float)env_l("PLDIST", 0);
    if (d > 0.f){ MRF32(cb + 0x31cu) = d; MRF32(cb + 0x2fcu) = d;
        fprintf(stderr, "[pw] PLDIST=%.3f -> ctrl+31c/2fc\n", (double)d); }
    { uint32_t a[1]; float t = 0.0666667f; memcpy(&a[0], &t, 4);
      bfh_gcall(c, 0x750da2u, cb, a, 1); }
    cw_snap_cam(cam);
}
static int cw_lr_on(void){
    if (g_lr < 0){
        g_lr = env_on("LR");
        { const char *v = getenv("LRAT");        g_lr_at = (v && *v) ? atol(v) : 700; }
        { const char *v = getenv("LRCAP");       g_lr_cap = (v && *v) ? atoi(v) : 40; }
        g_lr_nowrite = env_on("LRNOWRITE");
        { const char *v = getenv("LRWIN2_HI");   g_lr_win2_hi = (v && *v) ? (uint32_t)strtoul(v, 0, 0) : 0x2c000000u; }
        { const char *v = getenv("LRMODE");      g_lr_mode = (v && *v) ? (uint32_t)strtoul(v, 0, 0) : 6u; }
        if (g_lr) fprintf(stderr, "[lr] armado: at=%d cap=%d nowrite=%d win2hi=%08x mode=%u\n",
                          g_lr_at, g_lr_cap, g_lr_nowrite, g_lr_win2_hi, g_lr_mode);
    }
    return g_lr;
}
static void cw_put(uint32_t a, uint32_t v){
    if (mem_is_committed(a)) MR32(a) = v;
}
static uint32_t cw_get(uint32_t a){ return mem_is_committed(a) ? MR32(a) : 0; }
/* procura o dword val em [base, base+span) */
static uint32_t cw_findptr(uint32_t base, uint32_t span, uint32_t val, int *at){
    if (!base || !val || !mem_is_committed(base)) return 0;
    for (uint32_t o = 0; o + 4u <= span; o += 4u)
        if (mem_is_committed(base + o) && MR32(base + o) == val){ if (at) *at = (int)o; return base + o; }
    return 0;
}
/* varredura do heap pelo dword 0xe06254 (vtable de PlayerControlObject).  O
 * HEAPSCAN de T96A4/T96A5 (R381) contou 19 desses nesta topologia; aqui a
 * varredura e' a MESMA (hit bruto) e o dump mostra o que o hit e' de fato:
 * [hit], [hit-0x194], [hit+0x194], [hit+0x198]. */
static int cw_scan_pco(uint32_t *out, int max){
    int n = 0;
    /* janelas: heap do engine (0x2a..), heap do processo (0x54..0x5c) e a
     * antiga 0x10.. — o ASLR move o heap entre rodadas (medido: player em
     * 0x5691.. e 0x58fc..), por isso as tres. */
    static const uint32_t lo[3] = { 0x10000000u, 0x28000000u, 0x54000000u };
    static const uint32_t hi[3] = { 0x20000000u, 0x2e000000u, 0x5c000000u };
    for (int w = 0; w < 3; w++) {
        for (uint32_t p = lo[w]; p < hi[w] && n < max; p += 0x1000u){
            if (!mem_is_committed(p)) continue;
            for (uint32_t o = 0; o < 0x1000u && n < max; o += 4u){
                uint32_t a = p + o;
                if (!mem_is_committed(a) || MR32(a) != 0xe06254u) continue;
                out[n++] = a;
            }
        }
    }
    return n;
}
static uint32_t g_lr_parent;
static void cw_dump_obj(const char *tag, uint32_t b, uint32_t span){
    fprintf(stderr, "[lr]   dump %s @%08x dwords:\n", tag, b);
    for (uint32_t o = 0; o < span; o += 0x40u){
        fprintf(stderr, "[lr]     +%03x:", o);
        for (uint32_t k = 0; k < 0x10u; k += 4u) fprintf(stderr, " %08x", cw_get(b + o + k));
        fprintf(stderr, "\n");
    }
    fprintf(stderr, "[lr]   dump %s floats:\n", tag);
    for (uint32_t o = 0; o < span; o += 0x40u){
        fprintf(stderr, "[lr]     +%03x:", o);
        for (uint32_t k = 0; k < 0x10u; k += 4u)
            fprintf(stderr, " %.4g", (double)MRF32(b + o + k));
        fprintf(stderr, "\n");
    }
}
/* ---- card t_072ad0e7: provedor de spawn do Backend + PCO COLOCADO ----------
 * O spawn do engine (0x4e3d86) morre no 3o portao: ClientInterface vt[0x18]
 * (0x66f1f5) le [+0x38] e devolve 0 porque e' -1 e o vetor de clientes
 * (+0x2c/+0x30) nasce vazio.  Aqui emulamos o lado SERVIDOR fora do lift:
 * montamos o SpawnInfo com o ctor do proprio jogo (0x69ead3) e chamamos
 * Player::applySpawnData (0x6b4751) — o mesmo efeito que o backend produziria
 * (grava player+0x164 pelo vt[0x104], player+0x60 pelo vt[0x1cc], etc.).
 * Depois damos ao PCO do jogador um transform de MUNDO real (o "spawn point")
 * e deixamos a camera do jogo (0x92b8d3 + setMode(6) 0x75163f) compor a view:
 * NENHUMA matriz de camera e' escrita (CAMCOPY/CAMV2 OFF).
 *
 * Knobs: SPW=1 SPWID=<pco-id> SPWSLD=<soldier-id> SPCID=1
 *        PLACE=1 PLEYE=x,y,z PLAT=x,y,z PLUP=x,y,z PLMTX=0..3 PLTRY=1 PLFIX=1
 */
static int cw_v3env(const char *k, float o[3]){
    const char *e = getenv(k); if (!e || !*e) return 0;
    float a[3]; char *end;
    for (int i = 0; i < 3; i++){
        a[i] = (float)strtod(e, &end);
        if (end == e) return 0;
        e = end;
        while (*e == ',' || *e == ' ') e++;
    }
    o[0]=a[0]; o[1]=a[1]; o[2]=a[2];
    return 1;
}
/* monta a matriz de MUNDO da entidade (camera-world) a partir de eye/at/up.
 * layout 0: linhas = eixos, translacao na 4a linha (convencao vista em
 *           0x750da2/camera+0x11c);
 * layout 1: transposta (eixos em colunas, translacao na 4a coluna). */
static void cw_m4_build(int layout, const float eye[3], const float at[3],
                        const float up[3], float M[16]){
    float f3[3] = { at[0]-eye[0], at[1]-eye[1], at[2]-eye[2] };
    float fl = sqrtf(f3[0]*f3[0]+f3[1]*f3[1]+f3[2]*f3[2]);
    if (!(fl > 1e-6f)) fl = 1.f;
    for (int k = 0; k < 3; k++) f3[k] /= fl;
    float rt[3] = { f3[1]*up[2]-f3[2]*up[1], f3[2]*up[0]-f3[0]*up[2], f3[0]*up[1]-f3[1]*up[0] };
    float rl = sqrtf(rt[0]*rt[0]+rt[1]*rt[1]+rt[2]*rt[2]);
    if (!(rl > 1e-6f)){ rt[0]=1.f; rt[1]=0.f; rt[2]=0.f; rl=1.f; }
    for (int k = 0; k < 3; k++) rt[k] /= rl;
    float u2[3] = { f3[1]*rt[2]-f3[2]*rt[1], f3[2]*rt[0]-f3[0]*rt[2], f3[0]*rt[1]-f3[1]*rt[0] };
    if (layout == 12 || layout == 13){
        /* card t_7caafd16 — CONVENCAO MEDIDA do consumidor (0x75163f/0x750da2):
         *   matriz+0x20 (linha 3) -> camera+0x15c = POSICAO/OLHO da camera
         *   vt[0x60] = matriz+0x30 (linha 4, +0xe0) -> camera+0x17c = PONTO-ALVO
         * Entao a entidade colocada carrega o par (olho, alvo) nas linhas 3 e 4;
         * nada de camera+0x11c aqui (a matriz da view e' composta pelo jogo).
         * layout 13 = alvo com Y negado (A/B de sinal do Y do mundo). */
        float T[16] = { rt[0],rt[1],rt[2],0.f,
                        u2[0],u2[1],u2[2],0.f,
                        eye[0],eye[1],eye[2],0.f,
                        at[0],(layout == 13 ? -at[1] : at[1]),at[2],1.f };
        memcpy(M, T, sizeof T);
        return;
    }
    /* card t_a6db9058 — a CONVENCAO DA CAMERA DO JOGO, derivada do proprio
     * builder (0x850ef1, chamado por 0x750da2) e medida nos logs PC33:
     *   f3 = norm(at-eye) ; R = norm(up x f3) ; U = f3 x R
     *   linhas = (R, 0) (U, 0) (f3, 0) (eye, 1)      <- eixo "para onde olha"
     * Reproduz a saida medida do jogo (eye 221,-130,221 / at 256,-160,256):
     *   +0.707107 0 -0.707107 | +0.366508 +0.855186 +0.366508 |
     *   +0.604708 -0.518321 +0.604708 | 221 -130 221 1     -- 6 casas.
     * O layout 0 (o do PC50) e' a TRANSPOSTA disto: os eixos caem nas colunas,
     * o "right" ganha +y e o "up" aponta para baixo -> a camera olha para o
     * lado oposto ao alvo e o culling do passe do mundo descarta o terreno
     * (66 -> 8 draws). layout 20 = esta convencao; 21 = R/U negados. */
    if (layout == 20 || layout == 21){
        float R[3] = { up[1]*f3[2]-up[2]*f3[1], up[2]*f3[0]-up[0]*f3[2], up[0]*f3[1]-up[1]*f3[0] };
        float rl = sqrtf(R[0]*R[0]+R[1]*R[1]+R[2]*R[2]);
        if (!(rl > 1e-6f)){ R[0]=1.f; R[1]=0.f; R[2]=0.f; rl=1.f; }
        for (int k = 0; k < 3; k++) R[k] /= rl;
        float U[3] = { f3[1]*R[2]-f3[2]*R[1], f3[2]*R[0]-f3[0]*R[2], f3[0]*R[1]-f3[1]*R[0] };
        float s = (layout == 21) ? -1.f : 1.f;
        float T[16] = { s*R[0],         s*R[1],         s*R[2],         0.f,
                        s*U[0],         s*U[1],         s*U[2],         0.f,
                        f3[0],          f3[1],          f3[2],          0.f,
                        eye[0],         eye[1],         eye[2],         1.f };
        memcpy(M, T, sizeof T);
        return;
    }
    if (layout >= 4){
        /* convencoes em que o OLHO fica em +0x20 (elements 8..10): e' de la que
         * 0x75163f copia ctrl+0x2f0 (camera+0x15c), que 0x750da2 nega como
         * posicao da camera.  As linhas restantes recebem os eixos.
         * layouts 8..11 = 4..7 com o eixo f3 INVERTIDO (direcao da camera). */
        int L4 = layout & 3;
        if (layout >= 8){ f3[0]=-f3[0]; f3[1]=-f3[1]; f3[2]=-f3[2]; }
        float A[3],Bv[3],C[3];
        memcpy(A, (L4==0||L4==2)?rt:((L4==1)?f3:u2), sizeof A);
        memcpy(Bv,(L4==0||L4==1)?u2:((L4==2)?rt:f3), sizeof Bv);
        memcpy(C, (L4==0||L4==1)?f3:((L4==2)?u2:rt), sizeof C);
        float T[16] = { A[0],A[1],A[2],0.f,
                        Bv[0],Bv[1],Bv[2],0.f,
                        eye[0],eye[1],eye[2],0.f,
                        C[0],C[1],C[2],1.f };
        memcpy(M, T, sizeof T);
        return;
    }
    if (layout >= 2){ f3[0]=-f3[0]; f3[1]=-f3[1]; f3[2]=-f3[2]; }
    if ((layout & 1) == 0){
        float T[16] = { rt[0],u2[0],f3[0],0.f,
                        rt[1],u2[1],f3[1],0.f,
                        rt[2],u2[2],f3[2],0.f,
                        eye[0],eye[1],eye[2],1.f };
        memcpy(M, T, sizeof T);
    } else {
        float T[16] = { rt[0],rt[1],rt[2],eye[0],
                        u2[0],u2[1],u2[2],eye[1],
                        f3[0],f3[1],f3[2],eye[2],
                        0.f,0.f,0.f,1.f };
        memcpy(M, T, sizeof T);
    }
}
static void cw_place_pco(uint32_t pco, int layout){
    float eye[3] = { 700.f, -600.f, 700.f };
    float at[3]  = { 256.f, -160.f, 256.f };
    float up[3]  = { 0.f, 1.f, 0.f };
    float M[16];
    cw_v3env("PLEYE", eye); cw_v3env("PLAT", at); cw_v3env("PLUP", up);
    cw_m4_build(layout, eye, at, up, M);
    uint32_t pvt = cw_get(pco);
    uint32_t pf78 = (pvt > 0x401000u && pvt < 0xf00000u) ? cw_get(pvt + 0x78u) : 0;
    uint32_t off = (pf78 == 0x92b8d3u) ? 0xb0u : 0x68u;
    if (!mem_is_committed(pco + off + 60u)){ fprintf(stderr, "[pl] pco %08x sem +%x\n", pco, off); return; }
    for (int i = 0; i < 16; i++) MRF32(pco + off + 4u*(uint32_t)i) = M[i];
    if (off == 0xb0u){   /* base do PCO: vt[0x78]=0x92b8d3 devolve o cache +0xb0
                          * quando o bit 0x80000 esta' limpo */
        uint32_t fl = cw_get(pco + 0x14u);
        cw_put(pco + 0x14u, fl & ~0x88000u);
        fprintf(stderr, "[pl] base(+0x14) flags %08x -> %08x (sem recompose)\n", fl, cw_get(pco + 0x14u));
    }
    fprintf(stderr, "[pl] PLACE pco=%08x off=+%x layout=%d eye=(%.2f %.2f %.2f) at=(%.2f %.2f %.2f) up=(%.1f %.1f %.1f)\n",
            pco, off, layout, (double)eye[0],(double)eye[1],(double)eye[2],
            (double)at[0],(double)at[1],(double)at[2],(double)up[0],(double)up[1],(double)up[2]);
    fprintf(stderr, "[pl]   pco+%x:", off);
    for (int i = 0; i < 16; i++) fprintf(stderr, " %.4g", (double)MRF32(pco + off + 4u*(uint32_t)i));
    fprintf(stderr, "\n");
}
/* emula o Backend: monta o SpawnInfo (ctor do jogo) e chama applySpawnData */
static void cw_spawn_apply(CPU *c, uint32_t player){
    uint32_t id  = (uint32_t)env_l("SPWID", 0x2a);
    uint32_t sld = (uint32_t)env_l("SPWSLD", 1);
    uint32_t si = (c->esp - 0x800u) & ~0x0fu;
    if (!mem_is_committed(si) || !mem_is_committed(si + 0x60u)){
        fprintf(stderr, "[sp] sem scratch comprometido\n"); return; }
    for (uint32_t o = 0; o < 0x60u; o += 4u) MR32(si + o) = 0;
    bfh_gcall(c, 0x69ead3u, si, 0, 0);              /* SpawnInfo ctor */
    fprintf(stderr, "[sp] SpawnInfo @%08x vt=%08x (ctor 0x69ead3)\n", si, cw_get(si));
    MR32(si + 0x34u) = id;                          /* id do PCO  */
    MR32(si + 0x38u) = sld;                         /* id do soldado */
    uint32_t p164 = cw_get(player + 0x164u), p198 = cw_get(player + 0x198u);
    uint32_t a[1]; a[0] = si;
    uint32_t r = bfh_gcall(c, 0x6b4751u, player, a, 1);   /* applySpawnData */
    fprintf(stderr, "[sp] applySpawnData(0x6b4751) -> %08x | +164 %08x->%08x +60=%08x +198 %08x\n",
            r, p164, cw_get(player + 0x164u), cw_get(player + 0x60u), cw_get(player + 0x198u));
    if (env_on("SPCID")){
        uint32_t pvt = cw_get(player), f3e8 = pvt ? cw_get(pvt + 0x3e8u) : 0;
        if (f3e8){
            a[0] = id;
            uint32_t rr = bfh_gcall(c, f3e8, player, a, 1);  /* vt[0x3e8]: +0x198 = id */
            fprintf(stderr, "[sp] Player::vt[0x3e8](%u) -> %08x | +198=%08x\n",
                    id, rr, cw_get(player + 0x198u));
        }
    }
    uint32_t go = bfh_gcall(c, 0x6b4827u, player, 0, 0);
    fprintf(stderr, "[sp] getControlObject(0x6b4827) -> %08x\n", go);
    /* SPREG: o servidor registra o Player no PlayerManager (mapa +0x54, chave =
     * player->vt[0x60]() = [player+0x140]).  E' o que 0x7501fe/0x74f5f6
     * consultam para resolver a entidade do jogador local. */
    if (env_on("SPREG")){
        uint32_t pm = cw_get(0x11fd0b4u), pmvt = pm ? cw_get(pm) : 0;
        uint32_t f10 = pmvt ? cw_get(pmvt + 0x10u) : 0;
        uint32_t f20 = pmvt ? cw_get(pmvt + 0x20u) : 0;
        uint32_t key = cw_get(player + 0x140u);
        fprintf(stderr, "[sp] PM=%08x vt=%08x vt[0x10]=%08x vt[0x20]=%08x key(+140)=%08x\n",
                pm, pmvt, f10, f20, key);
        if (f10){ uint32_t a2[1]; a2[0] = player;
            uint32_t r = bfh_gcall(c, f10, pm, a2, 1);
            fprintf(stderr, "[sp] PM.vt[0x10](player) -> %08x\n", r); }
        if (f20){ uint32_t ks[4] = { key, 0x2au, 0xffu, cw_get(player + 0x164u) };
            for (int i = 0; i < 4; i++){ uint32_t a2[1]; a2[0] = ks[i];
                uint32_t e = bfh_gcall(c, f20, pm, a2, 1);
                fprintf(stderr, "[sp]   PM.vt[0x20](%08x) -> %08x vt=%08x\n", ks[i], e, e ? cw_get(e) : 0); } }
    }
}
/* instala o alvo pelo caminho do jogo e despeja camera+0x11c (A/B de layout) */
static void cw_try_layout(CPU *c, uint32_t cam, uint32_t pco, int layout){
    uint32_t b = cam - 0x194u;
    uint32_t fl0 = cw_get(b + 0x14u);
    cw_put(b + 0x34u, pco);
    cw_put(b + 0x14u, (fl0 & ~0x88000u) | 0x80000u);
    { uint32_t t = bfh_gcall(c, 0x92b8d3u, b, 0, 0);
      fprintf(stderr, "[pl] L%d 0x92b8d3 -> %08x: ", layout, t);
      for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(t + 4u*(uint32_t)k));
      fprintf(stderr, "\n"); }
    cw_put(cam + 0x19cu, 1u);
    bfh_gcall(c, 0x758630u, cam, 0, 0);
    { uint32_t a[4]; a[0] = 6; a[1] = pco; a[2] = 0; a[3] = 1;
      bfh_gcall(c, 0x75163fu, cam, a, 4); }
    fprintf(stderr, "[pl] L%d result cam+34=%08x cam+198=%08x ctrl+b0:",
            layout, cw_get(cam + 0x34u), cw_get(cam + 0x198u));
    for (int k = 0; k < 4; k++) fprintf(stderr, " %.4g", (double)MRF32(b + 0xb0u + 4u*(uint32_t)k));
    fprintf(stderr, "\n[pl] L%d cam+11c:", layout);
    for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0x11cu + 4u*(uint32_t)k));
    fprintf(stderr, "\n");
    cw_put(b + 0x14u, fl0);
}
static void cw_lr_run(CPU *c, uint32_t player){
    g_lr_done = 1;
    uint32_t pvt = cw_get(player), cam = 0, cvt = 0;
    uint32_t f1e8 = pvt ? cw_get(pvt + 0x1e8u) : 0;
    fprintf(stderr, "[lr] == LRSET present=%lu player=%08x vt=%08x vt1e8=%08x\n",
            com_present_total(), player, pvt, f1e8);
    cw_class("player", pvt);
    fprintf(stderr, "[lr]   player: +ac=%d +140=%08x +164=%08x +198=%08x +14c=%u +148=%u\n",
            (int)cw_get(player + 0xacu), cw_get(player + 0x140u), cw_get(player + 0x164u),
            cw_get(player + 0x198u), cw_get(player + 0x14cu), cw_get(player + 0x148u));
    if (f1e8){ uint32_t a[1]; a[0] = 0; cam = bfh_gcall(c, f1e8, player, a, 1); }
    cvt = cw_get(cam);
    fprintf(stderr, "[lr]   camera=%08x vt=%08x | +34=%08x +198=%08x +19c=%08x +84=%08x\n",
            cam, cvt, cw_get(cam + 0x34u), cw_get(cam + 0x198u), cw_get(cam + 0x19cu), cw_get(cam + 0x84u));
    cw_class("camera", cvt);
    if (!cam || !cvt){ fprintf(stderr, "[lr]   sem camera: nao instala\n"); fflush(stderr); return; }
    /* card t_558d87cd — CAMSNAP: UMA camera por present sem tocar no estado do
     * jogo.  Escreve os campos do PROPRIO controlador do FreeCamera (olho/alvo/
     * distancia) com a pose do PCO, chama o construtor do jogo (0x750da2) e
     * guarda camera+0x11c.  NAO chama setMode, NAO muda cam+0x34/+0x9c: o
     * caminho de render (e o culling) do jogo fica intacto (66 draws).  O passe
     * de cena usa a MESMA view via CAMGAME. */
    if (env_l("CAMSNAP", 0) != 0){
        uint32_t cb = cam - 0x194u;
        float e[3] = { 0.f, -1.f, 0.f }, a[3] = { 256.f, 165.f, 256.f }, up[3] = { 0.f, 1.f, 0.f };
        float d = (float)env_l("PLDIST", 350);
        cw_v3env("PLEYE", e); cw_v3env("PLAT", a); cw_v3env("PLUP", up);
        float dir[3] = { -e[0], -e[1], -e[2] };
        float L = sqrtf(dir[0]*dir[0] + dir[1]*dir[1] + dir[2]*dir[2]);
        if (!(L > 1e-6f)) { dir[0]=0.f; dir[1]=1.f; dir[2]=0.f; L=1.f; }
        float eye[3] = { a[0] + d*dir[0]/L, a[1] + d*dir[1]/L, a[2] + d*dir[2]/L };
        fprintf(stderr, "[pw] CAMSNAP(%ld) at=(%.3f %.3f %.3f) eye=(%.3f %.3f %.3f) dist=%.3f mode=%u\n",
                env_l("CAMSNAP",1), (double)a[0], (double)a[1], (double)a[2],
                (double)eye[0], (double)eye[1], (double)eye[2], (double)d, cw_get(cam + 0x84u));
        if (env_l("CAMSNAP",1) >= 2){
            /* a orbita do JOGO (0x750da2) colapsa o olho no alvo (a distancia
             * interna ~5,5 vence PLDIST).  A view e' montada AQUI com a mesma
             * convencao que 0x850ef1 (medida), da pose do PCO. */
            cw_lookat_view(eye, a, up, g_cam_snap);
            g_cam_snap_ok = 1;
            fprintf(stderr, "[pw] CAMGAME(mode2) view:"); 
            for (int i = 0; i < 16; i++) fprintf(stderr, " %.4g", (double)g_cam_snap[i]);
            fprintf(stderr, "\n");
        } else {
            /* modo 1: dirigir o compositor do JOGO. 0x750da2 com t=0 le o
             * olho de ctrl+0x320 (caminho medido no PC33) e o alvo de 0x310. */
            MRF32(cb + 0x310u) = a[0];   MRF32(cb + 0x314u) = a[1];   MRF32(cb + 0x318u) = a[2];
            MRF32(cb + 0x320u) = eye[0]; MRF32(cb + 0x324u) = eye[1]; MRF32(cb + 0x328u) = eye[2];
            MRF32(cb + 0x31cu) = d;      MRF32(cb + 0x2fcu) = d;
            MRF32(cb + 0x300u) = 0.f;    MRF32(cb + 0x304u) = 0.f;    MRF32(cb + 0x308u) = 0.f;
            { uint32_t A[1]; float t = 0.f; memcpy(&A[0], &t, 4);
              bfh_gcall(c, 0x750da2u, cb, A, 1); }
            cw_snap_cam(cam);
        }
        fflush(stderr);
        return;
    }
    /* base+0xf4 = matriz LOCAL do FreeCamera, usada por 0x92b8d3 (parent * local) */
    { uint32_t b = cam - 0x194u;
      fprintf(stderr, "[lr]   base+0xf4 (local):");
      for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(b + 0xf4u + 4u*(uint32_t)k));
      fprintf(stderr, "\n"); }
    /* card t_072ad0e7: emula o Backend (SpawnInfo + applySpawnData) */
    if (env_on("SPW")) cw_spawn_apply(c, player);
    /* CAMPATH1FE: resolve o jogador pelo PlayerManager e deixa o JOGO montar a
     * view pelo caminho 0x7501fe (camera+0x9c != -1). */
    if (env_on("SPREG") && env_on("CAMPATH1FE")){
        uint32_t b = cam - 0x194u, key = cw_get(player + 0x140u), tf = 0;
        cw_put(b + 0x230u, key);
        cw_put(cam + 0x9cu, 0u);
        cw_put(cam + 0x84u, 6u);
        uint32_t m1 = bfh_gcall(c, 0x7501feu, b, &tf, 1);
        fprintf(stderr, "[cp1fe] key(+140)=%08x 0x7501fe(base,0) -> %08x:", key, m1);
        if (m1 && mem_is_committed(m1 + 60u))
            for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(m1 + 4u*(uint32_t)k));
        fprintf(stderr, "\n");
        uint32_t m2 = bfh_gcall(c, 0x7515a0u, cam, &tf, 1);
        fprintf(stderr, "[cp1fe] 0x7515a0(cam,0) -> %08x (cam+11c:", m2);
        for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0x11cu + 4u*(uint32_t)k));
        fprintf(stderr, ")\n");
    }
    /* card t_c987ca72 — SPCAM: o caminho 0x7501fe com o jogador REGISTRADO.
     * base+0x230 == cam+0x9c e' a CHAVE do PlayerManager (mesmo campo que
     * 0x7515a0 testa contra -1 para escolher 0x7501fe).  O jogo grava ali o id
     * do jogador local quando a camera de follow entra em modo 6.
     *   SPCAM=1: registra + flag [player+0x15d]=1 + key + modo 6 + cam+0x9c=key
     *   SPCAM=2: idem + PCO COLOCADO como parent (base+0x34) e local identity,
     *            para base+0xb0 (= transform de mundo da camera) ser FINITO:
     *            0x7501fe monta olho/alvo a partir dele.
     *   SPHANDLER=1: usa o setter do jogo Player::vt[0x78](1) (0x6b3dc4) em vez
     *            do write direto do flag.
     *   SPCAMONLY=1: nao segue o resto do LRSET (isolamento do A/B).
     */
    if (env_l("SPCAM", 0) != 0){
        long mode = env_l("SPCAM", 1);
        uint32_t b = cam - 0x194u;
        uint32_t pm = cw_get(0x11fd0b4u), pmvt = pm ? cw_get(pm) : 0;
        uint32_t f10 = pmvt ? cw_get(pmvt + 0x10u) : 0;
        uint32_t f78p = pvt ? cw_get(pvt + 0x78u) : 0;
        uint32_t key = cw_get(player + 0x140u);
        fprintf(stderr, "[sc] SPCAM=%ld player=%08x pvt=%08x PM=%08x key(+140)=%08x"
                        " flag(+15d)=%u vt[0x7c]=%08x vt[0x78]=%08x cam+9c=%08x cam+84=%u\n",
                mode, player, pvt, pm, key, (unsigned)MR8(player + 0x15du),
                pvt ? cw_get(pvt + 0x7cu) : 0, f78p,
                cw_get(cam + 0x9cu), cw_get(cam + 0x84u));
        if (f10){ uint32_t a[1]; a[0] = player;
            fprintf(stderr, "[sc] PM.vt[0x10](player) -> %08x\n", bfh_gcall(c, f10, pm, a, 1)); }
        if (env_on("SPHANDLER") && f78p){
            uint32_t a[1]; a[0] = 1;
            fprintf(stderr, "[sc] Player::vt[0x78](1) (0x6b3dc4) -> %08x | +15d=%u +0x58c=%08x\n",
                    bfh_gcall(c, f78p, player, a, 1), (unsigned)MR8(player + 0x15du),
                    cw_get(player + 0x58cu));
        }
        MR8(player + 0x15du) = 1;      /* o bool que 0x7501fe testa (vt[0x7c]) */
        if (mode == 3){
            /* o transform de MUNDO da entidade camera, escrito no cache +0xb0
             * (0x92b8d3 devolve +0xb0 sem recompor quando o bit 0x80000 esta'
             * limpo; 0x92be9f copia +0xb0 -> cam+0x11c quando base+0x34==0).
             * Nada de view aqui: e' a POSE da entidade. */
            float e3[3] = { 0.f, 420.f, 0.f }, a3[3] = { 256.f, 165.f, 256.f }, u3[3] = { 0.f, 1.f, 0.f };
            float M[16];
            cw_v3env("PLEYE", e3); cw_v3env("PLAT", a3); cw_v3env("PLUP", u3);
            cw_m4_build((int)env_l("PLMTX", 0), e3, a3, u3, M);
            cw_put(b + 0x34u, 0u);
            { uint32_t fl = cw_get(b + 0x14u); cw_put(b + 0x14u, fl & ~0x88000u);
              fprintf(stderr, "[sc] base+14 %08x -> %08x (sem parent, sem recompose)\n", fl, cw_get(b + 0x14u)); }
            for (int k = 0; k < 16; k++) MRF32(b + 0xb0u + 4u*(uint32_t)k) = M[k];
            fprintf(stderr, "[sc] base+b0 escrito (layout=%ld): ey=%.1f %.1f %.1f at=%.1f %.1f %.1f\n",
                    env_l("PLMTX",0), (double)e3[0],(double)e3[1],(double)e3[2],
                    (double)a3[0],(double)a3[1],(double)a3[2]);
        }
        if (mode == 4){
            /* card t_c987ca72 — o elo que faltava: player->vt[0x54] (0x6b5da0) le
             * [player+0xa4] = HANDLE do objeto CONTROLADO ([h+4] = objeto).
             * Sem spawn real esse campo aponta para o FreeCamera; com o PCO
             * colocado + o handle que o PROPRIO jogo cria (cam+0x198, via
             * vt[0x18] dentro do setMode 6), 0x7501fe passa a resolver o no' do
             * PCO (0x465d6f -> vt[0xf0]/vt[0xf4]/vt[0x90] = olho/alvo). */
            uint32_t lst[64], I = 0, B = 0;
            int n2 = cw_scan_pco(lst, 64);
            for (int i = 0; i < n2; i++){
                uint32_t t = lst[i];
                if (cw_get(t) == 0xe06254u && cw_get(t - 0x194u) == 0xe06444u){ I = t; B = t - 0x194u; break; }
            }
            fprintf(stderr, "[sc4] PCO scan=%d I=%08x B=%08x", n2, I, B);
            if (I && B){
                cw_place_pco(I, (int)env_l("PLMTX", 0));
                for (int k = 0; k < 16; k++)
                    MRF32(b + 0xf4u + 4u*(uint32_t)k) = (float)((k % 5) == 0 ? 1 : 0);
                cw_put(b + 0x34u, I);
                { uint32_t fl = cw_get(b + 0x14u); cw_put(b + 0x14u, (fl & ~0x88000u) | 0x80000u);
                  fprintf(stderr, "\n[sc4] base+14 %08x -> %08x", fl, cw_get(b + 0x14u)); }
                cw_put(cam + 0x19cu, 1u);
                { uint32_t t = bfh_gcall(c, 0x92b8d3u, b, 0, 0);
                  fprintf(stderr, " 92b8d3 -> %08x M:", t);
                  for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(t + 4u*(uint32_t)k)); }
                fprintf(stderr, "\n[sc4] cam+198 antes=%08x", cw_get(cam + 0x198u));
                { uint32_t r = bfh_gcall(c, 0x758630u, cam, 0, 0);
                  fprintf(stderr, " 758630 -> %08x", r); }
                { uint32_t a4[4]; a4[0] = 6; a4[1] = I; a4[2] = 0; a4[3] = 1;
                  uint32_t r = bfh_gcall(c, 0x75163fu, cam, a4, 4);
                  fprintf(stderr, " setMode6 -> %08x", r); }
                fprintf(stderr, " cam+198=%08x cam+84=%u\n", cw_get(cam + 0x198u), cw_get(cam + 0x84u));
                { uint32_t h = cw_get(cam + 0x198u), o0 = cw_get(player + 0xa4u);
                  fprintf(stderr, "[sc4] player+0xa4 %08x -> %08x (handle=%08x [h+4]=%08x)\n",
                          o0, h, h, h ? cw_get(h + 4u) : 0u);
                  if (h) cw_put(player + 0xa4u, h); }
            } else fprintf(stderr, "\n");
            /* cadeia do control object */
            { uint32_t f54 = pvt ? cw_get(pvt + 0x54u) : 0;
              uint32_t c1 = f54 ? bfh_gcall(c, f54, player, 0, 0) : 0;
              uint32_t root = c1 ? bfh_gcall(c, 0x91cb47u, c1, 0, 0) : 0;
              uint32_t node = c1 ? bfh_gcall(c, 0x465d6fu, c1, 0, 0) : 0;
              uint32_t nvt = cw_get(node);
              fprintf(stderr, "[sc4] vt54=%08x ctrl=%08x vt=%08x root=%08x node=%08x nvt=%08x\n",
                      f54, c1, cw_get(c1), root, node, nvt);
              if (nvt){
                  uint32_t f0 = cw_get(nvt + 0xf0u), f4 = cw_get(nvt + 0xf4u), f90 = cw_get(nvt + 0x90u);
                  uint32_t pv = f0 ? bfh_gcall(c, f0, node, 0, 0) : 0;
                  fprintf(stderr, "[sc4]   node vt[0xf0]=%08x -> %08x (%.4g %.4g %.4g) vt[0xf4]=%08x vt[0x90]=%08x\n",
                          f0, pv, pv?(double)MRF32(pv):0.0, pv?(double)MRF32(pv+4u):0.0, pv?(double)MRF32(pv+8u):0.0, f4, f90);
                  fprintf(stderr, "[sc4]   node+0x88 = %.4g %.4g %.4g (o vec3 que vt[0xf0] devolve)\n",
                          (double)MRF32(node+0x88u), (double)MRF32(node+0x8cu), (double)MRF32(node+0x90u));
                  if (f90){ uint32_t v = bfh_gcall(c, f90, node, 0, 0);
                      fprintf(stderr, "[sc4]   vt[0x90]() -> eax=%08x (float vem em st(0))\n", v); }
              } }
        }
        if (mode == 5){
            /* card t_c987ca72 — versao limpa:
             *  - PCO colocado no cache do BASE (vt[0x78]=0x92b8d3, off +0xb0);
             *  - base+0x34 = PCO base (parent), local identity -> 0x92b8d3
             *    compoe M = M_pco * I  (finito, sem chamar setMode);
             *  - player+0xa4 e' um HANDLE ([h+4] = objeto): troca-se o objeto
             *    do handle existente (o do FreeCamera) pelo PCO, sem mexer no
             *    handle -> player->vt[0x54]() (0x6b5da0) passa a devolver o PCO
             *    e 0x7501fe resolve o no' do PCO para olho/alvo. */
            uint32_t lst[64], I = 0, B = 0;
            int n2 = cw_scan_pco(lst, 64);
            for (int i = 0; i < n2; i++){
                uint32_t t = lst[i];
                if (cw_get(t) == 0xe06254u && cw_get(t - 0x194u) == 0xe06444u){ I = t; B = t - 0x194u; break; }
            }
            fprintf(stderr, "[sc5] PCO scan=%d I=%08x B=%08x vtB=%08x\n", n2, I, B, B ? cw_get(B) : 0u);
            if (I && B){
                cw_place_pco(B, (int)env_l("PLMTX", 0));
                /* base+0xf4 e' PONTEIRO para a matriz LOCAL do FreeCamera
                 * (0x92b8d3 faz `push 0xf4(%esi)` e 0x8500ca desreferencia:
                 * out = local * parent).  O campo nasce com lixo nesta
                 * topologia -> aloca 0x40 bytes pelo allocator do JOGO
                 * (0x40329c) e escreve a identidade. */
                { uint32_t old = cw_get(b + 0xf4u), A[1]; A[0] = 0x40u;
                  uint32_t p = bfh_gcall(c, 0x40329c, 0, A, 1);
                  fprintf(stderr, "[sc5] local matrix: base+0xf4=%08x alloc(0x40)->%08x\n", old, p);
                  if (p && mem_is_committed(p + 60u)){
                      for (int k = 0; k < 16; k++) MRF32(p + 4u*(uint32_t)k) = (float)((k % 5) == 0 ? 1 : 0);
                      cw_put(b + 0xf4u, p);
                      fprintf(stderr, "[sc5]   base+0xf4=%08x (identidade)\n", cw_get(b + 0xf4u));
                  } }
                cw_put(b + 0x34u, B);
                { uint32_t fl = cw_get(b + 0x14u); cw_put(b + 0x14u, (fl & ~0x88000u) | 0x80000u);
                  fprintf(stderr, "[sc5] base+14 %08x -> %08x parent=B\n", fl, cw_get(b + 0x14u)); }
                { uint32_t t = bfh_gcall(c, 0x92b8d3u, b, 0, 0);
                  fprintf(stderr, "[sc5] 92b8d3 -> %08x M:", t);
                  for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(t + 4u*(uint32_t)k));
                  fprintf(stderr, "\n"); }
                { uint32_t h = cw_get(player + 0xa4u);
                  fprintf(stderr, "[sc5] handle(player+0xa4)=%08x [h]=%08x [h+4]=%08x",
                          h, h ? cw_get(h) : 0u, h ? cw_get(h + 4u) : 0u);
                  if (h){ cw_put(h + 4u, B);
                      fprintf(stderr, " -> [h+4]=%08x vt54()=%08x", cw_get(h + 4u),
                              pvt ? bfh_gcall(c, cw_get(pvt + 0x54u), player, 0, 0) : 0u); }
                  fprintf(stderr, "\n"); }
                /* cadeia do control object */
                { uint32_t f54 = pvt ? cw_get(pvt + 0x54u) : 0;
                  uint32_t c1 = f54 ? bfh_gcall(c, f54, player, 0, 0) : 0;
                  uint32_t root = c1 ? bfh_gcall(c, 0x91cb47u, c1, 0, 0) : 0;
                  uint32_t node = c1 ? bfh_gcall(c, 0x465d6fu, c1, 0, 0) : 0;
                  uint32_t nvt = node ? cw_get(node) : 0;
                  fprintf(stderr, "[sc5] vt54=%08x ctrl=%08x vt=%08x root=%08x node=%08x nvt=%08x\n",
                          f54, c1, c1 ? cw_get(c1) : 0u, root, node, nvt);
                  if (nvt)
                      fprintf(stderr, "[sc5]   node+0x88 = %.4g %.4g %.4g\n",
                              (double)MRF32(node+0x88u), (double)MRF32(node+0x8cu), (double)MRF32(node+0x90u)); }
            }
        }
        if (mode == 7){
            /* card t_c987ca72 — a view composta pelo JOGO a partir do PCO, sem o
             * ramo de jogador do 0x7501fe (que depende do NO' do objeto
             * controlado): com cam+0x84 fora de {6,7}, 0x7515a0 cai no ramo
             *   base->vt[0x78]()  = 0x92b8d3 = parent(+0x34)->vt[0x78]() * local(+0xf4)
             * e copia o produto para cam+0x11c.  parent = PCO COLOCADO, local =
             * identidade alocada -> o produto e' o transform do PCO.
             * A/B de layout (PLMTX) medido antes de deixar o escolhido. */
            uint32_t lst[64], I = 0, B = 0;
            int n2 = cw_scan_pco(lst, 64);
            for (int i = 0; i < n2; i++){
                uint32_t t = lst[i];
                if (cw_get(t) == 0xe06254u && cw_get(t - 0x194u) == 0xe06444u){ I = t; B = t - 0x194u; break; }
            }
            fprintf(stderr, "[sc7] PCO scan=%d I=%08x B=%08x\n", n2, I, B);
            if (I && B){
                { uint32_t old = cw_get(b + 0xf4u), A[1]; A[0] = 0x40u;
                  uint32_t p = bfh_gcall(c, 0x40329c, 0, A, 1);
                  if (p && mem_is_committed(p + 60u)){
                      for (int k = 0; k < 16; k++) MRF32(p + 4u*(uint32_t)k) = (float)((k % 5) == 0 ? 1 : 0);
                      cw_put(b + 0xf4u, p);
                      fprintf(stderr, "[sc7] local base+0xf4 %08x -> %08x (identidade)\n", old, p); } }
                cw_put(b + 0x34u, B);
                { uint32_t fl = cw_get(b + 0x14u); cw_put(b + 0x14u, (fl & ~0x88000u) | 0x80000u); }
                cw_put(cam + 0x84u, (uint32_t)env_l("LRMODE2", 1));
                cw_put(b + 0x230u, cw_get(player + 0x140u));
                for (int L = 0; L < 4; L++){
                    cw_place_pco(B, L);
                    cw_put(b + 0x14u, (cw_get(b + 0x14u) & ~0x88000u) | 0x80000u);
                    uint32_t t = bfh_gcall(c, 0x92b8d3u, b, 0, 0);
                    uint32_t tf = 0; uint32_t m = bfh_gcall(c, 0x7515a0u, cam, &tf, 1);
                    fprintf(stderr, "[sc7] L%d M(base+b0):", L);
                    for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(t + 4u*(uint32_t)k));
                    fprintf(stderr, "\n[sc7] L%d 92b8d3=%08x 7515a0=%08x cam+11c:", L, t, m);
                    int ok = 1;
                    for (int k = 0; k < 16; k++){
                        float f = MRF32(cam + 0x11cu + 4u*(uint32_t)k);
                        if (!(f > -1e30f && f < 1e30f)) ok = 0;
                        fprintf(stderr, " %.4g", (double)f); }
                    fprintf(stderr, "  [%s]\n", ok ? "FINITA" : "NaN");
                }
                cw_place_pco(B, (int)env_l("PLMTX", 0));
                cw_put(b + 0x14u, (cw_get(b + 0x14u) & ~0x88000u) | 0x80000u);
                fprintf(stderr, "[sc7] final: cam+84=%u base+34=%08x cam+9c=%08x\n",
                        cw_get(cam + 0x84u), cw_get(b + 0x34u), cw_get(cam + 0x9cu));
            }
        }
        if (mode == 2){
            uint32_t lst[64], I = 0, B = 0;
            int n2 = cw_scan_pco(lst, 64);
            for (int i = 0; i < n2; i++){
                uint32_t t = lst[i];
                if (cw_get(t) == 0xe06254u && cw_get(t - 0x194u) == 0xe06444u){ I = t; B = t - 0x194u; break; }
            }
            fprintf(stderr, "[sc] PCO scan=%d escolhido I=%08x B=%08x\n", n2, I, B);
            if (I && B){
                cw_place_pco(I, (int)env_l("PLMTX", 0));
                cw_put(b + 0x34u, I);                    /* parent da camera */
                { uint32_t fl = cw_get(b + 0x14u);
                  cw_put(b + 0x14u, (fl & ~0x88000u) | 0x80000u);
                  fprintf(stderr, "[sc] cam base+14 %08x -> %08x (recompose ON)\n", fl, cw_get(b + 0x14u)); }
                for (int k = 0; k < 16; k++)             /* local do FreeCamera = identidade */
                    MRF32(b + 0xf4u + 4u*(uint32_t)k) = (float)((k % 5) == 0 ? 1 : 0);
                { uint32_t t = bfh_gcall(c, 0x92b8d3u, b, 0, 0);
                  fprintf(stderr, "[sc] 0x92b8d3(cam base) -> %08x M:", t);
                  for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(t + 4u*(uint32_t)k));
                  fprintf(stderr, "\n"); }
                cw_put(cam + 0x19cu, 1u);
            }
        }
        cw_put(b + 0x230u, key);        /* == cam+0x9c: habilita 0x7501fe */
        cw_put(cam + 0x84u, 6u);        /* modo 6 */
        fprintf(stderr, "[sc] estado final cam+9c=%08x cam+84=%u base+34=%08x base+14=%08x\n",
                cw_get(cam + 0x9cu), cw_get(cam + 0x84u), cw_get(b + 0x34u), cw_get(b + 0x14u));
        fprintf(stderr, "[sc] base+b0:");
        for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(b + 0xb0u + 4u*(uint32_t)k));
        fprintf(stderr, "\n[sc] base+27c=(%.4g %.4g %.4g) base+4c=%08x base+90=%08x\n",
                (double)MRF32(b+0x27cu), (double)MRF32(b+0x280u), (double)MRF32(b+0x284u),
                cw_get(b + 0x4cu), cw_get(b + 0x90u));
        { uint32_t tf = 0, m1 = bfh_gcall(c, 0x7501feu, b, &tf, 1);
          fprintf(stderr, "[sc] 0x7501fe(base,0) -> %08x:", m1);
          if (m1 && mem_is_committed(m1 + 60u))
              for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(m1 + 4u*(uint32_t)k));
          fprintf(stderr, "\n"); }
        { uint32_t tf = 0, m2 = bfh_gcall(c, 0x7515a0u, cam, &tf, 1);
          fprintf(stderr, "[sc] 0x7515a0(cam,0) -> %08x cam+11c:", m2);
          for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0x11cu + 4u*(uint32_t)k));
          fprintf(stderr, "\n"); }
        fflush(stderr);
        if (env_on("SPCAMONLY")) return;
    }
    /* (a) o objeto que o Player::tickCamera consulta */
    uint32_t f54 = pvt ? cw_get(pvt + 0x54u) : 0;
    uint32_t p1 = f54 ? bfh_gcall(c, f54, player, 0, 0) : 0;
    uint32_t o1 = p1 ? bfh_gcall(c, 0x465d6fu, p1, 0, 0) : 0;
    uint32_t o1vt = cw_get(o1), o1state = o1vt ? cw_get(o1vt + 0x1b8u) : 0;
    fprintf(stderr, "[lr]   A: vt54=%08x p1=%08x found=%08x vt=%08x vt1b8=%08x",
            f54, p1, o1, o1vt, o1state);
    if (o1state) fprintf(stderr, " state=%d", (int)(int32_t)bfh_gcall(c, o1state, o1, 0, 0));
    fprintf(stderr, "\n");
    if (o1vt) cw_class("A:found", o1vt);
    /* (a2) ACESSOR DO PROPRIO JOGO para o objeto que ele controla:
     *   0x6b4827 = Player::getControlObject(): [player+0x54]() -> 0x4f8518
     *   (acha na cadeia +0x34 o no' com +0x44 != 0) -> vt[0x174]()          */
    uint32_t go = bfh_gcall(c, 0x6b4827u, player, 0, 0);
    uint32_t govt = cw_get(go);
    fprintf(stderr, "[lr]   A2: Player::getControlObject(0x6b4827) -> %08x vt=%08x\n", go, govt);
    if (govt){ cw_class("A2:go", govt);
        { int at = -1; uint32_t f = cw_findptr(go, 0x1000u, player, &at);
          fprintf(stderr, "[lr]       go->player=%08x(+%x)\n", f, at); } }
    /* (b) varredura de PCO: conta e classifica (dump so' dos 3 primeiros) */
    uint32_t ci = cw_get(0x11fd0acu);
    uint32_t lst[64]; int n = cw_scan_pco(lst, 64);
    fprintf(stderr, "[lr]   B: %d objetos com vt 0xe06254 (=PlayerControlObject)\n", n);
    uint32_t pco = 0;
    { const char *v = getenv("LRTGT"); if (v && *v) pco = (uint32_t)strtoul(v, 0, 0); }
    if (pco) fprintf(stderr, "[lr]   LRTGT forcado: %08x\n", pco);
    for (int i = 0; i < n && i < g_lr_cap; i++){
        uint32_t p = lst[i], at = 0, back = 0, back2 = 0, at2 = 0;
        back  = cw_findptr(p, 0x400u, player, &at);
        back2 = cw_findptr(player, 0x800u, p, &at2);
        if (i < 3 || back || back2)
            fprintf(stderr, "[lr]    obj[%d]=%08x vt=%08x vt2=%08x ref=%08x p0x0c=%08x"
                            " | p->player=%08x(+%x) player->p=%08x(+%x)\n",
                    i, p, cw_get(p), cw_get(p + 4u), cw_get(p + 8u), cw_get(p + 0xcu),
                    back, at, back2, at2);
        if (!pco){
            if (go && p == go) pco = p;
            else if (back || back2) pco = p;
        }
        /* (b1) o objeto tem transform de verdade? vt[0x78] do 0xe06254 */
        { uint32_t f78 = cw_get(0xe06254u + 0x78u);
          if (f78){
              uint32_t m = bfh_gcall(c, f78, p, 0, 0);
              int fin = 1;
              for (int k = 0; k < 12 && fin; k++){ float f = MRF32(m + 4u*(uint32_t)k);
                  if (!(f == f) || f > 1e7f || f < -1e7f) fin = 0; }
              fprintf(stderr, "[lr]      vt78(%08x)=%08x flags=%08x parent=%08x %s:",
                      f78, m, cw_get(p + 0x14u), cw_get(p + 0x34u), fin ? "FINITO" : "NaN");
              for (int k = 0; k < 12; k++) fprintf(stderr, " %.4g", (double)MRF32(m + 4u*(uint32_t)k));
              fprintf(stderr, "\n");
              if (!g_lr_parent && fin) g_lr_parent = p; } }
    }
    /* (b2) o "objeto de visao" do jogador pelo ACESSOR DO JOGO: 0x91cb47
     * (o MESMO que 0x7501fe/0x4882de usam em player->vt[0x54]()). */
    uint32_t vo = p1 ? bfh_gcall(c, 0x91cb47u, p1, 0, 0) : 0;
    uint32_t vovt = cw_get(vo), voflags = cw_get(vo + 0x14u);
    fprintf(stderr, "[lr]   B2: 0x91cb47(player->vt[0x54]()) = %08x vt=%08x +14=%08x bit1000000=%d\n",
            vo, vovt, voflags, (voflags & 0x1000000u) ? 1 : 0);
    if (vovt){ cw_class("B2:viewobj", vovt);
        { uint32_t f90 = cw_get(vovt + 0x90u), f78 = cw_get(vovt + 0x78u);
          fprintf(stderr, "[lr]       vt[0x78]=%08x vt[0x90]=%08x", f78, f90);
          if (f78){ uint32_t m = bfh_gcall(c, f78, vo, 0, 0); fprintf(stderr, " mat->%08x:", m);
              for (int k = 0; k < 12; k++) fprintf(stderr, " %.4g", (double)MRF32(m + 4u*(uint32_t)k)); }
          if (f90){ fprintf(stderr, " vt90=%.4g", (double)bfh_gcall(c, f90, vo, 0, 0)); }
          fprintf(stderr, "\n"); } }
    /* (b3) indice do jogador local no PlayerManager: vt[0x20](i) (o que
     * 0x7501fe faz com [camera_base+0x230]) */
    { uint32_t pm = cw_get(0x11fd0b4u), pmvt = cw_get(pm), f20 = cw_get(pmvt + 0x20u);
      int idx = -1;
      if (f20){ for (uint32_t i = 0; i < 64u; i++){ uint32_t a[1]; a[0] = i;
                    if (bfh_gcall(c, f20, pm, a, 1) == player){ idx = (int)i; break; } } }
      fprintf(stderr, "[lr]   B3: PlayerManager.vt[0x20] -> indice do jogador local = %d\n", idx);
      if (idx >= 0){ cw_put(cam - 0x194u + 0x230u, (uint32_t)idx);
          fprintf(stderr, "[lr]       camera_base+0x230 = %d (o indice que 0x7501fe consome)\n", idx); } }
    if (!pco && g_lr_parent){ pco = g_lr_parent;
        fprintf(stderr, "[lr]   ALVO = PCO real do nivel (interface vt 0xe06254) (%08x)\n", pco); }
    if (!pco && vo && vovt)
        fprintf(stderr, "[lr]   (objeto de visao %08x e' o proprio FreeCamera: NAO serve de alvo)\n", vo);
    /* card t_072ad0e7: PCO COLOCADO — da ao PCO um transform de MUNDO real
     * (o que o spawn do servidor gravaria).  Depois o caminho do JOGO
     * (0x92b8d3 parent -> 0x758630 updateTarget -> 0x75163f setMode(6))
     * compoe camera+0x11c.  PLTRY=1 testa as 4 convencoes e imprime o resultado
     * de cada uma; PLMTX escolhe a que fica instalada.
     * SO' um PCO REAL (interface vt 0xe06254) pode ser colocado/alvo: o objeto
     * de visao 0x91cb47 e' o proprio FreeCamera e escrever nele o corrompe. */
    int pco_real = (pco && (cw_get(pco) == 0xe06254u || cw_get(pco) == 0xe06444u));
    fprintf(stderr, "[lr]   pco=%08x vt=%08x REAL=%d\n", pco, pco ? cw_get(pco) : 0, pco_real);
    if (env_on("PCOBASE") && pco && cw_get(pco) == 0xe06254u){
        uint32_t base = pco - 0x194u, bvt = cw_get(base);
        uint32_t f78 = (bvt > 0x401000u && bvt < 0xf00000u) ? cw_get(bvt + 0x78u) : 0;
        fprintf(stderr, "[lr]   PCOBASE: base do PCO %08x vt=%08x vt[0x78]=%08x\n", base, bvt, f78);
        if (f78 == 0x92b8d3u){
            pco = base; pco_real = 1;
            fprintf(stderr, "[lr]   PCOBASE: alvo = base %08x (vt[0x78]=0x92b8d3 compoe)\n", pco);
        } else {
            /* card t_558d87cd: MEDIDO — nesta topologia pco-0x194 NAO e' a base
             * que compoe (vt=0x%08x, vt[0x78]=0x%08x).  O heuristico antigo
             * (0xcf0000..0xf00000) aceitava esse objeto, e o guard seguinte
             * (vt != 0xe06254/0xe06444) recusava o install: as rodadas ditas
             * "66 draws" nunca instalaram camera nenhuma.  Fica a INTERFACE,
             * que E' PCO real (vt 0xe06254) e compoe via setMode. */
            fprintf(stderr, "[lr]   PCOBASE: base vt=%08x vt[0x78]=%08x nao compoe -> fica a interface %08x\n",
                    bvt, f78, pco);
        }
    }
    if (env_on("PCOWORLD")){
        /* cadeia: interface I (+0x194, vt[0xe06254], vt[0x78]=this+0x68)
         *  -> base B = I-0x194 (vt 0xe06444, vt[0x78]/vt[0x60] = 0x92b8d3/
         *     0x92b898, que compõem parent*local em +0xb0/+0xe0).
         * Coloca a matriz em I+0x68; B.parent = I; B.local = identidade.  Assim
         * B.vt[0x78] e B.vt[0x60] devolvem a matriz de mundo e a camera (alvo B)
         * tem vt[0x18] de refcount válido -> camera+0x198 instala de verdade. */
        uint32_t I = 0, B = 0;
        for (int i = 0; i < n && i < 64; i++)
            if (cw_get(lst[i]) == 0xe06254u && cw_get(lst[i] - 0x194u) == 0xe06444u){ I = lst[i]; B = lst[i] - 0x194u; break; }
        fprintf(stderr, "[pw] interface=%08x base=%08x\n", I, B);
        if (!I || !B){ fprintf(stderr, "[pw] nenhum PCO com base vt 0xe06444\n"); }
        else {
            int last = (int)env_l("PLMTX", 0);
            int tryall = env_on("PLTRY");
            for (int L = 0; L < (tryall ? 12 : 1); L++){
                int lay = tryall ? L : last;
                cw_place_pco(I, lay);                        /* I+0x68 = M */
                uint32_t fl = cw_get(B + 0x14u);
                cw_put(B + 0x34u, I);                        /* B.parent = I */
                cw_put(B + 0x14u, (fl & ~0x88000u) | 0x80000u);
                /* base+0xf4 e' um PONTEIRO para a matriz LOCAL (0x92b8d3 faz
                 * `push [esi+0xf4]`), nao a matriz.  Identidade em scratch. */
                { uint32_t idm = (c->esp - 0xA00u) & ~0x0fu;
                  if (mem_is_committed(idm + 60u)){
                      for (int k = 0; k < 16; k++) MRF32(idm + 4u*(uint32_t)k) = (k % 5 == 0) ? 1.f : 0.f;
                      cw_put(B + 0xf4u, idm);
                      cw_put(cam - 0x194u + 0xf4u, idm);
                      fprintf(stderr, "[pw] local mat @%08x (identidade)\n", idm);
                  } else fprintf(stderr, "[pw] scratch da matriz local indisponivel\n"); }
                { uint32_t t = bfh_gcall(c, 0x92b8d3u, B, 0, 0);
                  fprintf(stderr, "[pw] L%d B.vt78 -> %08x:", lay, t);
                  for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(t + 4u*(uint32_t)k));
                  fprintf(stderr, "\n"); }
                /* camera segue B pelo caminho do jogo */
                cw_put(cam + 0x34u, B);
                cw_put(cam + 0x19cu, 1u);
                cw_put(cam + 0x84u, 6u);
                bfh_gcall(c, 0x758630u, cam, 0, 0);
                /* card t_7caafd16: ANTES do setMode, no CONTROLADOR da camera
                 * (cam-0x194): alvo ctrl+0x310 (camera+0x17c) e olho ctrl+0x2f0
                 * (camera+0x15c); ctrl+0x300 (camera+0x16c) e' o quaternion de
                 * orientacao que o update 0x750da2 preenche.  O PCO colocado
                 * (B) e' a FONTE: vt[0x78]+0x20 = olho, vt[0x60](+0xe0) = alvo. */
                { uint32_t cb = cam - 0x194u;
                  cw_v3("BEFORE alvo ctrl+310", cb + 0x310u);
                  cw_v3("BEFORE olho ctrl+2f0", cb + 0x2f0u);
                  cw_v3("BEFORE quat ctrl+300", cb + 0x300u); }
                { uint32_t a[4]; a[0] = 6; a[1] = B; a[2] = 0; a[3] = 1;
                  bfh_gcall(c, 0x75163fu, cam, a, 4); }
                /* card t_558d87cd — a orbita do modo 6: MEDIDO em 0x750da2 que
                 *   olho = alvo(ctrl+0x310) + dist*norm(-ctrl+0x2f0)
                 * com dist = ctrl+0x31c (destino) suavizado em ctrl+0x2fc
                 * (atual).  setMode(6) escreve ctrl+0x31c a partir de
                 * [alvo]->vt[0x8c]() = 3.0 (a distancia da camera de hero); aqui
                 * o MESMO campo e' levado ao raio que enquadra o nivel.  Nada de
                 * matriz de view injetada: o jogo compoe a matriz sozinho. */
                { uint32_t cb = cam - 0x194u;
                  float d = (float)env_l("PLDIST", 0);
                  float o31c = MRF32(cb + 0x31cu), o2fc = MRF32(cb + 0x2fcu);
                  if (d > 0.f){
                      MRF32(cb + 0x31cu) = d;
                      MRF32(cb + 0x2fcu) = d;
                      fprintf(stderr, "[pw] PLDIST=%.3f -> ctrl+31c/2fc (era 31c=%.3f 2fc=%.3f)\n",
                              (double)d, (double)o31c, (double)o2fc);
                  }
                  fprintf(stderr, "[pw] ctrl+2fc=%.3f ctrl+31c=%.3f ctrl+188=%.3f\n",
                          (double)MRF32(cb + 0x2fcu), (double)MRF32(cb + 0x31cu),
                          (double)MRF32(cb + 0x188u));
                }
                { uint32_t cb = cam - 0x194u;
                  cw_v3("AFTER  alvo ctrl+310", cb + 0x310u);
                  cw_v3("AFTER  olho ctrl+2f0", cb + 0x2f0u);
                  cw_v3("AFTER  quat ctrl+300", cb + 0x300u); }
                fprintf(stderr, "[pw] L%d cam+34=%08x cam+198=%08x cam+84=%u ctrl+b0:",
                        lay, cw_get(cam + 0x34u), cw_get(cam + 0x198u), cw_get(cam + 0x84u));
                for (int k = 0; k < 4; k++) fprintf(stderr, " %.4g", (double)MRF32(cam - 0x194u + 0xb0u + 4u*(uint32_t)k));
                fprintf(stderr, "\n[pw] L%d cam+11c:", lay);
                for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0x11cu + 4u*(uint32_t)k));
                fprintf(stderr, "\n");
            }
            cw_put(cam + 0x34u, B);   /* deixa a ultima instalacao */
            /* getTransform (0x7515a0) modo 6: com +0x9c == -1 usa 0x750da2
             * (compoe do cache +0xb0) em vez de 0x7501fe (PlayerManager).
             * card t_558d87cd: PLNOCACHE=1 deixa +0x9c em 0 (ramo
             * 0x7501fe/PlayerManager, o da topologia PLACE que sustenta os
             * 66 draws) para isolar QUAL campo derruba o render. */
            if (!env_on("PLNOCACHE")){
                cw_put(cam + 0x9cu, 0xffffffffu);
                fprintf(stderr, "[pw] cam+0x9c=-1 (cache 0x750da2)\n");
            } else fprintf(stderr, "[pw] PLNOCACHE: cam+0x9c permanece 0x%08x\n", cw_get(cam + 0x9cu));
            /* card t_7caafd16: PLPMODE=0 NAO pede modo 6 ao tickCamera (o jogo
             * chama setMode(1) em 736); com o modo padrao o renderizador do
             * nivel continua desenhando (66 draws) e a view que instalamos fica
             * so' em camera+0x11c -> RenderView. */
            if (env_l("PLPMODE", 1)) cw_put(player + 0xacu, 6u);
            fprintf(stderr, "[pw] cam+0x9c=-1 player+0xac=6 (getTransform compoe do cache)\n");
        }
        fflush(stderr);
        return;
    }
    if (env_on("PLACE")){
        uint32_t b = cam - 0x194u;
        /* PLFIX: base+0xf4 (matriz LOCAL do FreeCamera) nasce com lixo de
         * alocacao nesta topologia (2.9e-38 / 2.2e+15).  Restaura a identidade
         * que o ctor deveria deixar; NAO e' a matriz da view. */
        if (env_on("PLFIX") || !getenv("PLFIX") || 1){
            int ident = 1;
            for (int k = 0; k < 16; k++){ float e = (k % 5 == 0) ? 1.f : 0.f;
                if (MRF32(b + 0xf4u + 4u*(uint32_t)k) != e) ident = 0; }
            if (!ident){
                fprintf(stderr, "[pl] base+0xf4 nao-identidade -> identidade (PLFIX)\n");
                for (int k = 0; k < 16; k++) MRF32(b + 0xf4u + 4u*(uint32_t)k) = (k % 5 == 0) ? 1.f : 0.f;
            }
        }
        uint32_t tp = pco;
        if (!pco_real){ fprintf(stderr, "[pl] sem PCO REAL (vt 0xe06254) -> nao coloca\n"); }
        else if (env_on("PLTRY")){
            int last = (int)env_l("PLMTX", 0);
            for (int L = 0; L < 4; L++){ cw_place_pco(tp, L); cw_try_layout(c, cam, tp, L); }
            cw_place_pco(tp, last);
        } else {
            cw_place_pco(tp, (int)env_l("PLMTX", 0));
        }
    }
    /* (c0) PARENT do FreeCamera: base+0xb0 (a matriz do proprio controlador) e'
     * composta por 0x92b8d3 (vt[0x78]) a partir de [base+0x34] + escala
     * [base+0xf4], e so' quando o bit 0x80000 de [base+0x14] esta' setado.
     * Com [base+0x34]==0 o campo +0xb0 nunca e' escrito (garbage: 7fffff58).
     * Instalamos um PCO REAL como parent e deixamos o PROPRIO JOGO compor. */
    if (!g_lr_nowrite && g_lr_parent && !env_on("PCOBASE")){
        uint32_t fl0 = cw_get(cam - 0x194u + 0x14u);
        cw_put(cam - 0x194u + 0x34u, g_lr_parent);
        cw_put(cam - 0x194u + 0x14u, (fl0 & ~0x88000u) | 0x80000u);
        fprintf(stderr, "[lr]   parent(cam_base+0x34)=%08x flags %08x -> %08x\n",
                g_lr_parent, fl0, cw_get(cam - 0x194u + 0x14u));
        { uint32_t t = bfh_gcall(c, 0x92b8d3u, cam - 0x194u, 0, 0);
          fprintf(stderr, "[lr]   0x92b8d3 getTransform(base) -> %08x:", t);
          for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(t + 4u*(uint32_t)k));
          fprintf(stderr, "\n"); }
        /* LRRESTORE (default 1): devolve cam+0x34/flags ao estado original para
         * nao mudar o ramo do update 0x751803 (o +0xb0 composto fica em cache). */
        if (!env_on("LRNORESTORE")){
            cw_put(cam - 0x194u + 0x34u, 0u);
            cw_put(cam - 0x194u + 0x14u, fl0);
            fprintf(stderr, "[lr]   restore: cam_base+0x34=0 flags=%08x +b0:", fl0);
            for (int k = 0; k < 4; k++) fprintf(stderr, " %.4g", (double)MRF32(cam - 0x194u + 0xb0u + 4u*(uint32_t)k));
            fprintf(stderr, "\n"); } }
    if (env_on("LRNOINST")){
        fprintf(stderr, "[lr]   LRNOINST: sem setMode/alvo (so' a matriz do controlador)\n");
        fflush(stderr); return; }
    /* (c) instalacao pelo caminho do jogo */
    if (!pco || (cw_get(pco) != 0xe06254u && cw_get(pco) != 0xe06444u)){
        fprintf(stderr, "[lr]   SEM PCO REAL -> NAO instala alvo\n");
        fflush(stderr); return;
    }
    fprintf(stderr, "[lr]   ALVO = %08x (vinculo medido acima)\n", pco);
    cw_class("alvo", cw_get(pco));
    { uint32_t pvt2 = cw_get(pco), f78 = pvt2 ? cw_get(pvt2 + 0x78u) : 0;
      fprintf(stderr, "[lr]   alvo.vt[0x78]=%08x (matriz do objeto)", f78);
      if (f78 && f78 > 0x401000u && f78 < 0xd1e9afu){ uint32_t m = bfh_gcall(c, f78, pco, 0, 0);
          fprintf(stderr, " -> %08x:", m);
          for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(m + 4u*(uint32_t)k)); }
      fprintf(stderr, "\n"); }
    if (!g_lr_nowrite){
        cw_put(cam + 0x34u, pco);            /* campo de alvo do FreeCamera */
        cw_put(cam + 0x19cu, 1u);            /* flag de sujeira do updateTarget */
        { uint32_t r = bfh_gcall(c, 0x758630u, cam, 0, 0);
          fprintf(stderr, "[lr]   0x758630 updateTarget -> %08x +198=%08x\n", r, cw_get(cam + 0x198u)); }
    }
    { uint32_t a[4]; a[0] = g_lr_mode; a[1] = pco; a[2] = 0; a[3] = 1;
      uint32_t r = bfh_gcall(c, 0x75163fu, cam, a, 4);
      fprintf(stderr, "[lr]   0x75163f setMode(%u,pco,0,1) -> %08x +84=%u +198=%08x\n",
              g_lr_mode, r, cw_get(cam + 0x84u), cw_get(cam + 0x198u)); }
    /* card t_558d87cd: CAMGAME — recompoe a view pela orbita do jogo com a
     * distancia PLDIST e guarda a MESMA camera para o passe de cena. */
    if (env_on("CAMGAME")) cw_camgame_settle(c, cam);
    if (env_on("LRPMODE")){                   /* opcional: o tick reaplica o modo */
        cw_put(player + 0xacu, g_lr_mode);
        fprintf(stderr, "[lr]   player+0xac = %u (LRPMODE)\n", g_lr_mode); }
    { uint32_t b = cam - 0x194u;
      fprintf(stderr, "[lr]   depois: cam+34=%08x cam+198=%08x cam+84=%u ctrl+%x0=%08x ctrl+b0:",
              cw_get(cam + 0x34u), cw_get(cam + 0x198u), cw_get(cam + 0x84u), 0, 0);
      for (int k = 0; k < 4; k++) fprintf(stderr, " %08x", cw_get(b + 0xb0u + 4u*(uint32_t)k));
      fprintf(stderr, "\n[lr]   cam+11c:");
      for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0x11cu + 4u*(uint32_t)k));
      fprintf(stderr, "\n"); }
    fflush(stderr);
}
/* card t_a6db9058 — SPVT: o PREDICADO DE VISIBILIDADE por objeto do EXE.
 * O wrapper 0x7bffd6 (chamado de dentro do RendDX9 por objeto) faz:
 *     if (this->vt[0x9c](a,b) != 1) return 0;      <- visivel?
 *     o = this->vt[0x4c](a,b); if (!o) return 0;
 *     return o->vt[0x98](a,b);                     <- desenha (0x7d99ee/0x7dac08)
 * Aqui o wrapper e' interceptado (dispatch_patch), o slot vt[0x9c] do objeto e'
 * lido e o PROPRIO predicado passa a ser interceptado tambem, para contar por
 * objeto quantas vezes ele responde "visivel" (=1).  E' o que decide se o chunk
 * entra no frame; com a view NaN o culling nao rejeita nada (66 draws) e com a
 * view finita restam 8 (ceu/backdrop) -- este instrumento diz ONDE se perde.
 *   SPVT=1        liga
 *   SPVT_N=<n>    quantos objetos distintos logar (default 24) */
typedef void (*spvt_fn)(CPU *);
typedef struct { uint32_t self, vt, s9c; long n, vis; } spvt_ent;
static spvt_ent g_spvt[64]; static int g_spvt_n;
static long g_spvt_calls;
static uint32_t g_spvt_pred_addr;
static spvt_fn g_spvt_orig, g_spvt_pred_orig;
static int g_spvt_inst, g_spvt_logged;
static spvt_fn spvt_raw(uint32_t a){ return (spvt_fn)guest_fn_raw(a); }
static void spvt_pred(CPU *c){
    uint32_t self = c->ecx;
    int vis;
    if (!g_spvt_pred_orig) g_spvt_pred_orig = spvt_raw(g_spvt_pred_addr);
    if (g_spvt_pred_orig) g_spvt_pred_orig(c);
    else { extern int run_generated(CPU *, uint32_t);
           if (!run_generated(c, g_spvt_pred_addr)){ POP32(c->eip); return; } }
    vis = ((c->eax & 0xffu) == 1u);
    for (int i = 0; i < g_spvt_n; i++)
        if (g_spvt[i].self == self){ g_spvt[i].n++; g_spvt[i].vis += vis; return; }
    if (g_spvt_n < 64){
        g_spvt[g_spvt_n].self = self; g_spvt[g_spvt_n].vt = mem_is_committed(self) ? MR32(self) : 0;
        g_spvt[g_spvt_n].s9c = g_spvt_pred_addr;
        g_spvt[g_spvt_n].n = 1; g_spvt[g_spvt_n].vis = vis;
        g_spvt_n++;
    }
}
static void spvt_wrap(CPU *c){
    uint32_t self = c->ecx;
    if (!g_spvt_orig) g_spvt_orig = spvt_raw(0x7bffd6u);
    if (self && mem_is_committed(self) && mem_is_committed(self + 3u)){
        uint32_t vt = MR32(self);
        if (vt && mem_is_committed(vt + 0x9cu)){
            uint32_t s9c = MR32(vt + 0x9cu);
            if (s9c && !g_spvt_pred_addr){
                g_spvt_pred_addr = s9c;
                fprintf(stderr, "[spvt] objeto vt=%08x class=", vt);
                cw_class("spvt", vt);
                fprintf(stderr, "[spvt] vt[0x9c]=%08x vt[0x4c]=%08x vt[0x98]=%08x\n",
                        s9c, MR32(vt + 0x4cu), MR32(vt + 0x98u));
                dispatch_patch(s9c, spvt_pred);
            }
        }
    }
    g_spvt_calls++;
    if (g_spvt_orig) g_spvt_orig(c); else { POP32(c->eip); return; }
}
static void spvt_install(void){
    if (g_spvt_inst) return; g_spvt_inst = 1;
    if (!env_on("SPVT")) return;
    dispatch_patch(0x7bffd6u, spvt_wrap);
    fprintf(stderr, "[spvt] armado em 0x7bffd6 (predicado vt[0x9c] por objeto)\n");
}
static long g_spvt_prints;
static void spvt_report(void){
    long cap = env_l("SPVT_N", 24);
    unsigned long pres = com_present_total();
    if (!g_spvt_inst || !env_on("SPVT")) return;
    /* linha do tempo: imprime quando algo muda, no maximo 60 vezes */
    { static long last_n = -1, last_vis = -1; long v = 0;
      for (int i = 0; i < g_spvt_n; i++) v += g_spvt[i].vis;
      if (g_spvt_calls == last_n && v == last_vis) return;
      if (g_spvt_prints > 60) return;
      last_n = g_spvt_calls; last_vis = v; g_spvt_prints++;
      fprintf(stderr, "[spvt] present=%lu chamadas=%ld visiveis=%ld objetos=%d\n",
              pres, g_spvt_calls, v, g_spvt_n); }
    if (g_spvt_logged) return; g_spvt_logged = 1;
    for (int i = 0; i < g_spvt_n && i < (int)cap; i++){
        char nm[96]; nm[0] = 0;
        if (g_spvt[i].vt && mem_is_committed(g_spvt[i].vt - 4u)){
            uint32_t col = MR32(g_spvt[i].vt - 4u);
            if (col > 0x1000u && mem_is_committed(col + 0x10u)){
                uint32_t td = MR32(col + 0xcu);
                if (td > 0x1000u && mem_is_committed(td + 12u)){
                    int j = 0;
                    for (; j < 90; j++){
                        if (!mem_is_committed(td + 8u + (uint32_t)j)) break;
                        uint8_t ch = MR8(td + 8u + (uint32_t)j);
                        if (!ch) break;
                        nm[j] = (char)ch;
                    }
                    nm[j] = 0;
                }
            }
        }
        fprintf(stderr, "[spvt]   #%d self=%08x vt=%08x s9c=%08x class=%s n=%ld vis=%ld\n",
                i, g_spvt[i].self, g_spvt[i].vt, g_spvt[i].s9c, nm[0] ? nm : "?", g_spvt[i].n, g_spvt[i].vis);
    }
}
/* card t_a6db9058 — SPTR: o LOOP DE CELULAS do terreno no RendDX9.
 * A funcao 0x10120737 (modulo em 0x70000000; corpo liftado por module_fn_at) e'
 * o render do hfe::geom::Terrain: ela calcula a faixa de celulas visiveis e, por
 * celula, faz (disasm 0x101209dc..0x10120a1a):
 *     if (cell->0x34 + now >= t0) skip;      now=[0x1043ebe0]+0x724  t0=obj->vt[0x60]()
 *     if (cell->0x38 + now >= t0) skip;
 *     call 0x101bd13d                        ; SUBMIT da celula
 *     incl +0x3a8(terrain)                   ; contador de celulas desenhadas
 * ou seja: o descarte por celula NAO e' um teste de frustum puro -- e' um par de
 * campos de estado (+0x34/+0x38) comparados com um "agora" e com obj->vt[0x60]().
 * Este probe le, no present pedido (SPTRAT=740,780,900), o `this` do terreno, a
 * grade (+0x40 colunas, +0x14/+0x1c/+0x38), o array de celulas (+0x310) e os
 * campos das primeiras celulas -- que e' o que falta para saber se o descarte vem
 * do par (campos, t0) ou da faixa calculada antes do laco.
 *   SPTR=1  liga   SPTRAT=<lista>  presents do relatorio (default 740,780,900) */
static mod_fn g_tr_orig; static int g_tr_inst; static long g_tr_n;
static uint32_t g_tr_this;
static void tr_wrap(CPU *c){
    g_tr_n++; g_tr_this = c->ecx;
    if (g_tr_orig) g_tr_orig(c);
}
static void tr_install(void){
    if (g_tr_inst) return; g_tr_inst = 1;
    if (!env_on("SPTR")) return;
    { uint32_t va = 0x60000000u + 0x10120737u;
      g_tr_orig = module_fn_at(va);
      if (!g_tr_orig){ fprintf(stderr, "[sptr] 0x%08x sem corpo liftado\n", va); return; }
      module_watch(va, tr_wrap);
      fprintf(stderr, "[sptr] armado em 0x%08x (loop de celulas do terreno)\n", va); }
}
static int tr_at(unsigned long p){
    const char *e = getenv("SPTRAT"); static long done[8]; static int nd;
    if (!e || !*e) e = "740,780,900";
    { const char *q = e; long x;
      while (*q){
          char *end = 0; x = strtol(q, &end, 10);
          if (end == q) break;
          if ((unsigned long)x == p){
              for (int i = 0; i < nd; i++) if (done[i] == x) return 0;
              if (nd < 8) done[nd++] = x;
              return 1; }
          q = end; while (*q == ' ' || *q == ',') q++; } }
    return 0;
}
static void tr_report(void){
    uint32_t t = g_tr_this, arr;
    if (!g_tr_inst || !env_on("SPTR") || !t) return;
    if (!tr_at(com_present_total())) return;
    arr = mem_is_committed(t + 0x310u) ? MR32(t + 0x310u) : 0;
    fprintf(stderr, "[sptr] present=%lu chamadas=%ld this=%08x cols[+40]=%u +14=%u +1c=%u +38=%u arr[+310]=%08x draws[+3a8]=%u\n",
            com_present_total(), g_tr_n, t,
            mem_is_committed(t+0x40u)?MR32(t+0x40u):0u, mem_is_committed(t+0x14u)?MR32(t+0x14u):0u,
            mem_is_committed(t+0x1cu)?MR32(t+0x1cu):0u, mem_is_committed(t+0x38u)?MR32(t+0x38u):0u,
            arr, mem_is_committed(t+0x3acu)?MR32(t+0x3acu):0u);
    if (arr && mem_is_committed(arr + 4u*3u))
        for (int i = 0; i < 4; i++){
            uint32_t cl = MR32(arr + 4u*(uint32_t)i);
            if (cl && mem_is_committed(cl + 0x3bu))
                fprintf(stderr, "[sptr]   celula%d=%08x +30=%08x +34=%08x +38=%08x\n", i, cl,
                        MR32(cl+0x30u), MR32(cl+0x34u), MR32(cl+0x38u));
        }
    { uint32_t g = mem_is_committed(0x1043ebe0u) ? MR32(0x1043ebe0u) : 0;
      if (g && mem_is_committed(g + 0x727u))
          fprintf(stderr, "[sptr]   glob[0x1043ebe0]=%08x vt=%08x +724(agora)=%u\n",
                  g, MR32(g), MR32(g + 0x724u)); }
}
/* card t_3d412960 — SCT: readback do caminho VIVO do submit do terreno.
 *
 * Por que readback e nao hook: o unico caller de FUN_10120737 (o loop de
 * celulas do terreno, 0x10120737..0x10120a39) e' um `call` DIRETO dentro da
 * mesma DLL (0x1005165f).  O lift transforma call direto em chamada C, entao
 * module_watch/dispatch_patch NAO interceptam -- foi por isso que o SPTR
 * "armou" e nunca disparou (negativo honesto do card anterior).
 *
 * O que o loop deixa no heap, sem hook nenhum:
 *   e' o UNICO sitio que escreve terreno+0x3a8 (andl $0 em 0x101209cb,
 *   incl em 0x10120a1a) => o contador prova se o loop rodou e quantas celulas
 *   passaram no par (celula+0x34/+0x38 + agora >= t0).
 * Le tambem o terreno ([0x10444c20]), a grade (+0x40/+0x14/+0x1c/+0x38), o
 * array de celulas (+0x310), o "agora" ([0x1043ebe0]+0x724), o t0
 * ([0x1043ebe0]->vt[0x60]()) e, com SCT_FRUST=1, o objeto que o loop usa para
 * transformar os 8 cantos (RenderView->vt[0x74](), 8 vec3 em +0x68).
 *   SCT=1        liga   SCTAT=<lista>  presents (default 740,780,900)
 *   SCT_FRUST=1  chama rv->vt[0x74]() e despeja o objeto do frustum
 *   SCT_RV=<hex> RenderView (default 0x105ad690) */
static int sct_at(unsigned long p){
    const char *e = getenv("SCTAT"); static long done[16]; static int nd;
    if (!e || !*e) e = "780,900";
    { const char *q = e; long x;
      while (*q){
          char *end = 0; x = strtol(q, &end, 10);
          if (end == q) break;
          if ((unsigned long)x == p){
              for (int i = 0; i < nd; i++) if (done[i] == x) return 0;
              if (nd < 16) done[nd++] = x;
              return 1; }
          q = end; while (*q == ' ' || *q == ',') q++; } }
    return 0;
}
static void sct_vec(const char *tag, uint32_t a, int n){
    fprintf(stderr, "[sct]   %s:", tag);
    for (int i = 0; i < n; i++)
        fprintf(stderr, " %.5g", (double)(mem_is_committed(a + 4u*(uint32_t)i) ? MRF32(a + 4u*(uint32_t)i) : 0.0f));
    fprintf(stderr, "\n");
}
static void sct_report(CPU *c){
    if (!env_on("SCT")) return;
    { unsigned long p = com_present_total();
      if (!sct_at(p)) return;
      { uint32_t terr = mem_is_committed(0x10444c20u) ? MR32(0x10444c20u) : 0;
        uint32_t g = mem_is_committed(0x1043ebe0u) ? MR32(0x1043ebe0u) : 0;
        uint32_t rv = 0, rvd = 0;
        { const char *e = getenv("SCT_RV");
          rv = (e && *e) ? (uint32_t)strtoul(e, 0, 0) : 0x105ad690u; }
        /* o RenderView e' renderer->vt[0x5c](); se nao der, cai no CAMRV fixo */
        { uint32_t r = mem_is_committed(0x1043d060u) ? MR32(0x1043d060u) : 0;
          if (r && mem_is_committed(r)){
              uint32_t vt = MR32(r);
              if (vt && mem_is_committed(vt + 0x5fu)){
                  uint32_t f = MR32(vt + 0x5cu);
                  if (f){ uint32_t q = bfh_gcall(c, f, r, 0, 0); if (q) rv = q; } } } }
        fprintf(stderr, "[sct] present=%lu terr[0x10444c20]=%08x", p, terr);
        if (terr && mem_is_committed(terr + 0x3abu))
            fprintf(stderr, " cols[+40]=%u +14=%.4g +1c=%.4g +38=%.4g arr[+310]=%08x"
                            " subm[+3a8]=%u f[+2e8]=%u f[+2e9]=%u f[+2ec]=%u +2b4=%.4g +2b8=%.4g",
                    MR32(terr + 0x40u), (double)MRF32(terr + 0x14u), (double)MRF32(terr + 0x1cu),
                    (double)MRF32(terr + 0x38u),
                    mem_is_committed(terr + 0x313u) ? MR32(terr + 0x310u) : 0u,
                    MR32(terr + 0x3a8u), MR8(terr + 0x2e8u), MR8(terr + 0x2e9u), MR8(terr + 0x2ecu),
                    (double)MRF32(terr + 0x2b4u), (double)MRF32(terr + 0x2b8u));
        fprintf(stderr, "\n");
        if (terr && mem_is_committed(terr + 0x313u)){
            uint32_t arr = MR32(terr + 0x310u);
            for (int i = 0; arr && i < 4 && mem_is_committed(arr + 4u*(uint32_t)i + 3u); i++){
                uint32_t cl = MR32(arr + 4u*(uint32_t)i);
                if (cl && mem_is_committed(cl + 0x3bu))
                    fprintf(stderr, "[sct]   celula%d=%08x +30=%08x +34=%08x +38=%08x\n",
                            i, cl, MR32(cl + 0x30u), MR32(cl + 0x34u), MR32(cl + 0x38u));
            } }
        if (g && mem_is_committed(g + 0x727u)){
            uint32_t gvt = MR32(g), t0 = 0;
            if (gvt && mem_is_committed(gvt + 0x63u)){
                uint32_t f = MR32(gvt + 0x60u);
                if (f) t0 = bfh_gcall(c, f, g, 0, 0); }
            fprintf(stderr, "[sct]   clock=%08x vt=%08x agora[+724]=%u t0[vt+60]=%08x (%d)\n",
                    g, gvt, MR32(g + 0x724u), t0, (int)t0); }
        fprintf(stderr, "[sct]   rv=%08x", rv);
        if (rv && mem_is_committed(rv + 0x12fu))
            fprintf(stderr, " fov[+24]=%.4g zn=%.4g zf=%.4g asp=%.4g dirty+420=%u +424=%u",
                    (double)MRF32(rv + 0x24u), (double)MRF32(rv + 0x28u),
                    (double)MRF32(rv + 0x2cu), (double)MRF32(rv + 0x30u),
                    MR32(rv + 0x420u), MR32(rv + 0x424u));
        fprintf(stderr, "\n");
        if (env_on("SCT_FRUST") && rv && mem_is_committed(rv + 3u)){
            uint32_t vt = MR32(rv);
            if (vt && mem_is_committed(vt + 0x77u)){
                uint32_t f = MR32(vt + 0x74u);
                if (f){
                    rvd = bfh_gcall(c, f, rv, 0, 0);
                    fprintf(stderr, "[sct]   rv.vt[0x74]() = %08x\n", rvd);
                    if (rvd && mem_is_committed(rvd + 0xcbu))
                        for (int i = 0; i < 8; i++){
                            char t[24]; snprintf(t, sizeof t, "f+68[%d]", i);
                            sct_vec(t, rvd + 0x68u + 0xcu*(uint32_t)i, 3); }
                    if (rvd && mem_is_committed(rvd + 0xcbu))
                        sct_vec("rvd+60", rvd + 0x60u, 3);
                } } }
        fflush(stderr); } }
}
/* card t_3d412960 — TRH: hook do LOOP DE CELULAS do terreno (RendDX9
 * 0x10120737..0x10120a39) por RENOMEACAO DE SIMBOLO.
 *
 * Por que assim: o unico caller (0x1005165f, dentro de FUN_10051465) faz um
 * `call` DIRETO rel32; o lift o transforma em chamada C, entao module_watch e
 * dispatch_patch NAO o interceptam (foi o negativo honesto do SPTR).  O build
 * faz `objcopy --redefine-sym sub_70120737=sub_70120737_lifted` no shard que o
 * contem e este wrapper fica no lugar do simbolo -- chamada direta E fntab
 * passam por aqui.
 *
 * Mede, por chamada: `this` (o objeto com +0x40 colunas e +0x310 array de
 * celulas), o arg (8 cantos em +0x60) e, DEPOIS do corpo, +0x3a8 = numero de
 * celulas submetidas no laco, mais os campos das primeiras celulas e
 * ([0x1043ebe0], +0x724, vt[0x60]()).
 *   TRH=1              liga
 *   TRHAT=<lista>      presents a despejar (default 740,780,900)
 *   TRH_CAP=<n>        maximo de despejos (default 6) */
void sub_70120737_lifted(CPU *c);
static void trh_dump(CPU *c, const char *tag, uint32_t terr, uint32_t arg);
void sub_70120737(CPU *c){
    static int done[8]; static int nd; static long shots;
    uint32_t terr = c->ecx, arg = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    int show = 0;
    if (env_on("TRH")){
        const char *e = getenv("TRHAT"); if (!e || !*e) e = "740,780,900";
        long cur = (long)com_present_total();
        { const char *q = e; long x;
          while (*q){ char *end = 0; x = strtol(q, &end, 10);
              if (end == q) break;
              if (x == cur){ show = 1; break; }
              q = end; while (*q == ' ' || *q == ',') q++; } }
        if (show){ for (int i = 0; i < nd; i++) if (done[i] == (int)cur) show = 0; }
        if (show && nd < 8 && shots < env_l("TRH_CAP", 6)){
            done[nd++] = (int)cur; shots++; }
        else show = 0;
        if (show) trh_dump(c, "in", terr, arg);
    }
    sub_70120737_lifted(c);
    if (show) trh_dump(c, "out", terr, arg);
}
static void trh_dump(CPU *c, const char *tag, uint32_t terr, uint32_t arg){
    fprintf(stderr, "[trh] %s present=%lu terr=%08x arg=%08x", tag, com_present_total(), terr, arg);
    if (terr && mem_is_committed(terr + 0x3abu))
        fprintf(stderr, " cols[+40]=%d +14=%.5g +1c=%.5g +38=%d arr[+310]=%08x subm[+3a8]=%u"
                        " f2e8=%u f2e9=%u f2ec=%u",
                (int)MR32(terr + 0x40u), (double)MRF32(terr + 0x14u), (double)MRF32(terr + 0x1cu),
                (int)MR32(terr + 0x38u),
                mem_is_committed(terr + 0x313u) ? MR32(terr + 0x310u) : 0u,
                MR32(terr + 0x3a8u), MR8(terr + 0x2e8u), MR8(terr + 0x2e9u), MR8(terr + 0x2ecu));
    fprintf(stderr, "\n");
    if (arg && mem_is_committed(arg + 0xcbu)){
        for (int i = 0; i < 8; i++)
            fprintf(stderr, "[trh]    arg+%02x: %.6g %.6g %.6g\n", 0x60 + 0xc*i,
                    (double)MRF32(arg + 0x60u + 0xcu*(uint32_t)i),
                    (double)MRF32(arg + 0x64u + 0xcu*(uint32_t)i),
                    (double)MRF32(arg + 0x68u + 0xcu*(uint32_t)i));
    }
    if (terr && mem_is_committed(terr + 0x313u)){
        uint32_t arr = MR32(terr + 0x310u);
        for (int i = 0; arr && i < 8 && mem_is_committed(arr + 4u*(uint32_t)i + 3u); i++){
            uint32_t cl = MR32(arr + 4u*(uint32_t)i);
            if (cl && mem_is_committed(cl + 0x3bu))
                fprintf(stderr, "[trh]    cel%02d=%08x +30=%d +34=%d +38=%d\n", i, cl,
                        (int)MR32(cl + 0x30u), (int)MR32(cl + 0x34u), (int)MR32(cl + 0x38u));
        } }
    { uint32_t g = mem_is_committed(0x1043ebe0u) ? MR32(0x1043ebe0u) : 0;
      if (g && mem_is_committed(g + 0x727u))
          fprintf(stderr, "[trh]    clock=%08x agora[+724]=%u\n", g, MR32(g + 0x724u)); }
    fflush(stderr);
}
/* card t_c987ca72 — SPHOOK: reaplica o estado da camera TODO frame (o nivel
 * recria a camera na carga; um ajuste one-shot em LRAT se perde).  O que e'
 * reaplicado e' ESTADO (modo 1, parent = PCO colocado, local = identidade,
 * chave do PM) — a matriz da view continua sendo composta pelo jogo em
 * 0x7515a0 -> 0x92b8d3 -> 0x8500ca. */
static uint32_t g_hk_pcoB, g_hk_local, g_hk_key;
static int g_hk_ready, g_hk_dumped;
static int sphook_on(void){ static int v = -1; if (v < 0) v = env_on("SPHOOK"); return v; }
static void sphook_apply(CPU *c, uint32_t player){
    uint32_t pvt = cw_get(player), cam = 0;
    spvt_install();
    tr_install();
    tr_report();
    sct_report(c);            /* card t_3d412960: readback do submit do terreno */
    if (!pvt) return;
    if (!g_hk_ready){
        uint32_t f1e8 = cw_get(pvt + 0x1e8u);
        if (f1e8){ uint32_t a[1]; a[0] = 0; cam = bfh_gcall(c, f1e8, player, a, 1); }
        if (!cam) return;
        uint32_t lst[64], I = 0, B = 0;
        int n2 = cw_scan_pco(lst, 64);
        for (int i = 0; i < n2; i++){
            uint32_t t = lst[i];
            if (cw_get(t) == 0xe06254u && cw_get(t - 0x194u) == 0xe06444u){ I = t; B = t - 0x194u; break; }
        }
        if (!I || !B) return;
        cw_place_pco(B, (int)env_l("PLMTX", 0));
        { uint32_t b = cam - 0x194u, A[1]; A[0] = 0x40u;
          uint32_t p = bfh_gcall(c, 0x40329c, 0, A, 1);
          if (!p || !mem_is_committed(p + 60u)) return;
          /* card t_a6db9058 — PLMTX=99: matriz LOCAL = NaN.  Serve de CONTROLE:
           * o ESTADO da camera (parent/cam+0x34, chave, flag, modo) fica igual ao
           * do PLMTX=20, mas o produto 0x92b8d3 sai NaN -- isto e', a view volta a
           * ser a degenerada do PC50 SEM mexer no resto.  Se os 66 draws voltarem,
           * quem os derruba e' a VIEW (culling), nao o estado da camera. */
          if (env_l("PLMTX", 0) == 99){
              for (int k = 0; k < 16; k++) MR32(p + 4u*(uint32_t)k) = 0x7fc00000u;
          } else
              for (int k = 0; k < 16; k++) MRF32(p + 4u*(uint32_t)k) = (float)((k % 5) == 0 ? 1 : 0);
          g_hk_local = p; (void)b; }
        g_hk_pcoB = B; g_hk_key = cw_get(player + 0x140u);
        g_hk_ready = 1;
        fprintf(stderr, "[hks] pronto: player=%08x cam=%08x PCO I=%08x B=%08x local=%08x key=%08x\n",
                player, cam, I, B, g_hk_local, g_hk_key);
    }
    { uint32_t f1e8 = cw_get(pvt + 0x1e8u), b, fl;
      if (!f1e8) return;
      { uint32_t a[1]; a[0] = 0; cam = bfh_gcall(c, f1e8, player, a, 1); }
      if (!cam || cw_get(cam) != 0xe20024u) return;
      b = cam - 0x194u;
      fl = cw_get(b + 0x14u);
      cw_put(b + 0x34u, g_hk_pcoB);
      cw_put(b + 0xf4u, g_hk_local);
      cw_put(b + 0x14u, (fl & ~0x88000u) | 0x80000u);
      cw_put(cam + 0x84u, 1u);
      cw_put(cam + 0x9cu, g_hk_key);
      MR8(player + 0x15du) = 1;
      /* card t_a6db9058 — CAMSETF: os campos de PROJECAO do RenderView do passe
       * (fov +0x24 em RADIANOS, zn +0x28, zf +0x2c, aspecto +0x30) e as marcas
       * de sujeira (+0x420=3, +0x424=0xf, +0x428/+0x429=1).  Medido neste card:
       * o RV do passe (CAMRV) fica com fov=0 e zf=18 mesmo com a view valida --
       * e com a view NaN o culling nao rejeita nada (66 draws).  Se a projecao
       * que o culling usa sai daqui, fov=0/zf=18 descarta o mundo inteiro.
       * CAMSETF=<0|1|hex>: 0/ausente = off, 1 = usa CAMRV, hex = aquele RV. */
      { static int st = -1; static uint32_t rv = 0;
        if (st < 0){
            const char *e = getenv("CAMSETF");
            st = (e && *e && *e != '0') ? 1 : 0;
            if (st){
                uint32_t v = (uint32_t)strtoul(e, 0, 0);
                if (v > 1u) rv = v;
                else { const char *r = getenv("CAMRV"); if (r && *r) rv = (uint32_t)strtoul(r, 0, 0); }
            }
        }
        if (st && rv && mem_is_committed(rv + 0x430u)){
            float fov = 60.f, zn = 0.25f, zf = 4000.f, asp = 0.5625f;
            { const char *e = getenv("CAMFOV");    if (e && *e) fov = (float)atof(e); }
            { const char *e = getenv("CAMZN");     if (e && *e) zn  = (float)atof(e); }
            { const char *e = getenv("CAMZFAR");   if (e && *e) zf  = (float)atof(e); }
            { const char *e = getenv("CAMASPECT"); if (e && *e) asp = (float)atof(e); }
            if (!(fov > 1.f && fov < 179.f)) fov = 60.f;
            MRF32(rv + 0x24u) = fov * 3.14159265f / 180.f;
            MRF32(rv + 0x28u) = zn;
            MRF32(rv + 0x2cu) = zf;
            MRF32(rv + 0x30u) = asp;
            MR32(rv + 0x420u) = 3u; MR32(rv + 0x424u) = 0xfu;
            MR8(rv + 0x428u) = 1; MR8(rv + 0x429u) = 1;
            { static int once; if (!once){ once = 1;
                fprintf(stderr, "[hks] CAMSETF rv=%08x fov=%.4f rad (%.1f deg) zn=%.3f zf=%.1f asp=%.4f\n",
                        rv, (double)MRF32(rv + 0x24u), (double)fov, (double)zn, (double)zf, (double)asp); } } } }
      if (!g_hk_dumped){
          g_hk_dumped = 1;
          fprintf(stderr, "[hks] 1a aplicacao present=%lu cam=%08x base+34=%08x base+f4=%08x base+14=%08x 9c=%08x 84=%u\n",
                  com_present_total(), cam, cw_get(b + 0x34u), cw_get(b + 0xf4u), cw_get(b + 0x14u),
                  cw_get(cam + 0x9cu), cw_get(cam + 0x84u));
      }
      { const char *e = getenv("SPDUMPAT"); long at = (e && *e) ? atol(e) : 0;
        static int d2; unsigned long p = com_present_total();
        if (at && !d2 && (long)p >= at){
            d2 = 1;
            fprintf(stderr, "[hks] DUMP present=%lu cam=%08x b+34=%08x b+f4=%08x b+14=%08x 9c=%08x 84=%u\n",
                    p, cam, cw_get(b+0x34u), cw_get(b+0xf4u), cw_get(b+0x14u),
                    cw_get(cam+0x9cu), cw_get(cam+0x84u));
            fprintf(stderr, "[hks] DUMP base+b0:");
            for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(b + 0xb0u + 4u*(uint32_t)k));
            fprintf(stderr, "\n[hks] DUMP cam+11c:");
            for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0x11cu + 4u*(uint32_t)k));
            /* card t_a6db9058: os campos que o caminho do JOGO preenche no setMode
             * e que o 0x751803 NAO atualiza quando base+0x34 != 0 (o update sai
             * cedo): posicao do alvo (+0x15c), alvo (+0x17c), handle (+0x198),
             * matriz do alvo (+0xa0) e a posicao da camera (+0x19c). */
            fprintf(stderr, "\n[hks] DUMP cam+15c/alvo:");
            for (int k = 0; k < 3; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0x15cu + 4u*(uint32_t)k));
            fprintf(stderr, " cam+17c:");
            for (int k = 0; k < 3; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0x17cu + 4u*(uint32_t)k));
            fprintf(stderr, " cam+19c:");
            for (int k = 0; k < 3; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0x19cu + 4u*(uint32_t)k));
            fprintf(stderr, " +198=%08x +234=%08x", cw_get(cam + 0x198u), cw_get(cam + 0x234u));
            fprintf(stderr, "\n[hks] DUMP cam+a0:");
            for (int k = 0; k < 16; k++) fprintf(stderr, " %.4g", (double)MRF32(cam + 0xa0u + 4u*(uint32_t)k));
            fprintf(stderr, "\n"); } }
      spvt_report(); }
}
static void armw_try(void);
void sub_006b3c0b(CPU *c){
    cw_cfg();
    armw_try();   /* card t_8837ef94 — arma o watch do RV o quanto antes */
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
    if (cw_lr_on() && !g_lr_done && (long)com_present_total() >= g_lr_at && ctrl
        && mem_is_committed(ctrl) && cw_get(ctrl) && cw_get(0x11fd0b4u))
        cw_lr_run(c, ctrl);
    if (sphook_on() && cw_lr_on() && g_lr_done && (long)com_present_total() >= g_lr_at
        && ctrl && mem_is_committed(ctrl) && cw_get(ctrl))
        sphook_apply(c, ctrl);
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

/* card t_533e3a12 — TK: hook do TICK de render do RendDX9 (sub_70125f2e,
 * shard_0014) por RENOMEACAO DE SIMBOLO.  O unico caller (0x701269ec, dentro de
 * sub_701269c0, shard_0000) faz `call` direto intra-DLL -> module_watch nao ve;
 * o rename no shard_0014.o + este wrapper pega a chamada.
 *
 * Pergunta do card: a lista de draw entries que o tick percorre
 * (cont = [[scene+0x34c]] + 0x38) esta VAZIA com a view finita, ou cheia (e o
 * descarte e' no teste por renderable, sub_701be3b2)?  O dump e' na ENTRADA do
 * tick, ANTES de qualquer iteracao, so' lendo os campos que o proprio tick le
 * (scene+0x34c, cont+4/+8/+0xc) -- sem tocar em R de lixo, sem cont_ok().
 *
 *   TK=1              liga
 *   TKAT=<lista>      presents a despejar (default 740,780,900), 1 por present
 *   TK_CAP=<n>        maximo de despejos (default 4)
 *   TKN=<n>           entradas da lista a imprimir (default 16)
 *   TKW=<present>     nesse present, arma mprot_arm em cont+8 e cont+4 (uma vez)
 *                     para o SIGSEGV nomear a FUNCAO que escreve (o passe de
 *                     coleta do frame seguinte); MPROT cobre 1 pagina por vez,
 *                     entao arma primeiro cont+8 e depois cont+4 (TKW2).
 *   TKW2=<present>    idem, para cont+4 (first: push_back/reset do vetor)
 */
void sub_70125f2e_lifted(CPU *c);
static void tk_dump(CPU *c, uint32_t scene, const char *tag);
static void entry_scan(const char *tag, uint32_t first, uint32_t cap, long nmax);
static int tk_hits_done[16], tk_ndone;
static int tk_show_at(long cur){
    const char *e = getenv("TKAT");
    if (!e || !*e) e = "740,780,900";
    while (*e){ char *end = 0; long x = strtol(e, &end, 10);
        if (end == e) break;
        if (x == cur) return 1;
        e = end; while (*e == ' ' || *e == ',') e++; }
    return 0;
}
void sub_70125f2e(CPU *c){
    int show = 0;
    static uint32_t tk_scene;
    tk_scene = c->ecx;
    if (env_on("TK")){
        long cur = (long)com_present_total();
        show = tk_show_at(cur);
        if (show) for (int i = 0; i < tk_ndone; i++) if (tk_hits_done[i] == (int)cur) show = 0;
        if (show && tk_ndone < 16 && (long)tk_ndone < env_l("TK_CAP", 4)){ tk_hits_done[tk_ndone++] = (int)cur; }
        else show = 0;
        if (show) tk_dump(c, c->ecx, "in");
        { const char *w = getenv("TKW"); long wp = (w && *w) ? atol(w) : -1;
          if (wp >= 0 && cur == wp){
              uint32_t sc = c->ecx, sp = (sc && mem_is_committed(sc + 0x34fu)) ? MR32(sc + 0x34cu) : 0;
              if (sp && mem_is_committed(sp + 0x47u)){
                  extern void mprot_arm(uint32_t);
                  fprintf(stderr, "[tk] TKW arm cont+8 = %08x (present %ld)\n", sp + 0x38u + 8u, cur);
                  mprot_arm(sp + 0x38u + 8u);
              }
          }
          w = getenv("TKW2"); wp = (w && *w) ? atol(w) : -1;
          if (wp >= 0 && cur == wp){
              uint32_t sc = c->ecx, sp = (sc && mem_is_committed(sc + 0x34fu)) ? MR32(sc + 0x34cu) : 0;
              if (sp && mem_is_committed(sp + 0x47u)){
                  extern void mprot_arm(uint32_t);
                  fprintf(stderr, "[tk] TKW2 arm cont+4 = %08x (present %ld)\n", sp + 0x38u + 4u, cur);
                  mprot_arm(sp + 0x38u + 4u);
              }
          } }
    }
    sub_70125f2e_lifted(c);
    if (env_on("TK")){
        /* depois do tick: tamanho da lista VISIVEL que o pre-passe montou em
         * scene+0x3d8.. e o tamanho de cont (o tick pode te-la consumido) */
        long cur = (long)com_present_total();
        int sh = 0;
        for (int i = 0; i < tk_ndone; i++) if (tk_hits_done[i] == (int)cur) sh = 1;
        if (sh){
            uint32_t sc = tk_scene, sp = (sc && mem_is_committed(sc + 0x34fu)) ? MR32(sc + 0x34cu) : 0;
            fprintf(stderr, "[tk] out present=%ld scene=%08x", cur, sc);
            if (sp && mem_is_committed(sp + 0x47u)){
                uint32_t cont = sp + 0x38u;
                fprintf(stderr, " n_cont=%ld", (long)((int32_t)MR32(cont + 8u) - (int32_t)MR32(cont + 4u)) / 4);
            }
            if (sc && mem_is_committed(sc + 0x3e3u))
                fprintf(stderr, " n_vis=%ld (f3dc=%08x f3e0=%08x)",
                        (long)((int32_t)MR32(sc + 0x3e0u) - (int32_t)MR32(sc + 0x3dcu)) / 4,
                        MR32(sc + 0x3dcu), MR32(sc + 0x3e0u));
            fprintf(stderr, "\n");
        }
    }
}
static void tk_dump(CPU *c, uint32_t scene, const char *tag){
    uint32_t sp, cont, f, l, p;
    long n;
    long nmax = env_l("TKN", 16);
    fprintf(stderr, "[tk] %s present=%lu scene=%08x esp=%08x\n", tag, com_present_total(),
            scene, c->esp);
    if (!scene || !mem_is_committed(scene + 0x34fu)){ fprintf(stderr, "[tk]   (scene nao commitado)\n"); return; }
    sp = MR32(scene + 0x34cu);
    fprintf(stderr, "[tk]   [+34c]=%08x", sp);
    if (!sp || !mem_is_committed(sp + 0x47u)){ fprintf(stderr, " (sem container)\n"); return; }
    cont = sp + 0x38u;
    f = MR32(cont + 4u); l = MR32(cont + 8u); p = MR32(cont + 0xcu);
    n = (long)((int64_t)(int32_t)l - (int32_t)f) / 4;
    fprintf(stderr, " cont=%08x first=%08x last=%08x cap=%08x n=%ld\n", cont, f, l, p, n);
    if (env_on("TKB")) entry_scan("tk", f, p, env_l("TKB_N", 8));
    if (n > 0 && n <= 4096 && f && mem_is_committed(f) && mem_is_committed(f + 4u*(uint32_t)(n-1) + 3u)){
        long m = n < nmax ? n : nmax;
        for (long i = 0; i < m; i++){
            uint32_t E = MR32(f + 4u*(uint32_t)i), R, vt;
            if (!E || !mem_is_committed(E + 0xfb) || !mem_is_committed(E)){ fprintf(stderr, "[tk]     E[%ld]=%08x (nao commitado)\n", i, E); continue; }
            R = MR32(E);
            vt = (R && mem_is_committed(R + 3u)) ? MR32(R) : 0;
            fprintf(stderr, "[tk]     E[%ld]=%08x R=%08x vt=%08x", i, E, R, vt);
            if (R && mem_is_committed(R + 0x83u))
                fprintf(stderr, " bb=[%.4g %.4g %.4g %.4g] +4=%08x +4c=%08x E.f8=%u",
                        (double)MRF32(R + 0x74u), (double)MRF32(R + 0x78u),
                        (double)MRF32(R + 0x7cu), (double)MRF32(R + 0x80u),
                        MR32(R + 4u), mem_is_committed(R + 0x4fu) ? MR32(R + 0x4cu) : 0u,
                        MR32(E + 0xf8u));
            fprintf(stderr, "\n");
        }
        if (n > m) fprintf(stderr, "[tk]     ... (%ld entradas no total)\n", n);
    }
}

/* card t_d5f6a3d7 — SEPARAR "nunca empurrou" de "empurrou e truncou".
 *
 * O card pai mediu: cont = [[scene+0x34c]]+0x38 tem n=0 com a view finita e
 * n=256 com a NaN, e cap-first = 0x4F0 = 316 ponteiros NOS DOIS estados.  Num
 * std::vector do MSVC, capacidade 316 = a sequencia de crescimento depois de
 * 212 push_backs (1,2,3,4,6,9,13,19,28,42,63,94,141,211,316) -- entao um vetor
 * que "nunca recebeu push" nao teria essa capacidade.  Duas hipoteses:
 *   (a) o build NUNCA empurra (sai antes, com a view invalida);
 *   (b) o build empurra e TRUNCA (last = first) -- clear()/erase.
 *
 * Este instrumento responde sem mprot (que travava a carga):
 *   1. `entry_scan` le o CONTEUDO do buffer `first..cap`: num vector que fez
 *      clear()/erase os valores antigos continuam la' (o MSVC so' move last).
 *      Conta slots zerados, ponteiros plausiveis (commitados, E[0]=R commitado,
 *      R[0]=vtable commitada) e a corrida de passos 0x114 (o stride medido das
 *      draw entries).  Muitos ponteiros vivos = houve push.
 *   2. `vpl_present_probe` (chamado do frame do com.c, 1x por Present) segue o
 *      objeto de viewport registrado pelo ctor e imprime n/first/last/cap
 *      QUANDO MUDAM -> a lista foi zerada em algum present?  (truncamento com
 *      hora) ou nunca saiu de 0?
 *
 *   VPL=1             liga a timeline por present
 *   VPL_FROM=<p>      so' a partir desse present (default 0)
 *   VPL_EVERY=<n>     heartbeat a cada n presents (default 0 = so' mudancas)
 *   VPLAT=<lista>     presents a despejar sempre (default 700,740,760,780,800,900)
 *   VPBUF=1           varre o buffer sempre que despeja uma linha timbrada
 *   TKB=1             varre o buffer tambem no dump do tick (TK)
 */
static void entry_scan(const char *tag, uint32_t first, uint32_t cap, long nmax){
    long slots, zero = 0, nz = 0, ptr_ok = 0, ent_ok = 0, stride = 0;
    uint32_t prev = 0;
    if (!first || !cap || cap < first){
        fprintf(stderr, "[%s]   buffer: first/cap invalidos (%08x/%08x)\n", tag, first, cap);
        return;
    }
    slots = (long)((cap - first) / 4u);
    if (slots <= 0 || slots > 100000){
        fprintf(stderr, "[%s]   buffer: slots=%ld fora do razoavel (first=%08x cap=%08x)\n", tag, slots, first, cap);
        return;
    }
    if (!mem_is_committed(first) || !mem_is_committed(cap - 1u)){
        fprintf(stderr, "[%s]   buffer %08x..%08x NAO commitado (slots=%ld)\n", tag, first, cap, slots);
        return;
    }
    for (long i = 0; i < slots; i++){
        uint32_t w = MR32(first + 4u*(uint32_t)i);
        if (!w){ zero++; prev = 0; continue; }
        nz++;
        if (prev && w == prev + 0x114u) stride++;
        prev = w;
        if (mem_is_committed(w + 3u)){
            ptr_ok++;
            uint32_t R = MR32(w);
            if (R && mem_is_committed(R + 3u) && mem_is_committed(MR32(R) + 3u)) ent_ok++;
        }
    }
    fprintf(stderr, "[%s]   BUFFER %08x..%08x: slots=%ld zerados=%ld nao-zero=%ld "
                    "ptr_commitado=%ld entry_like(E[0]=R,vtable)=%ld passos_0x114=%ld\n",
            tag, first, cap, slots, zero, nz, ptr_ok, ent_ok, stride);
    /* amostra dos primeiros nao-zero: decodifica E -> R -> vtable */
    { long shown = 0;
      for (long i = 0; i < slots && shown < nmax; i++){
          uint32_t w = MR32(first + 4u*(uint32_t)i);
          if (!w) continue;
          fprintf(stderr, "[%s]     s[%ld]=%08x", tag, i, w);
          if (mem_is_committed(w + 3u)){
              uint32_t R = MR32(w);
              fprintf(stderr, " E0=%08x", R);
              if (R && mem_is_committed(R + 3u)) fprintf(stderr, " Rvt=%08x", MR32(R));
              if (mem_is_committed(w + 0xfbu)) fprintf(stderr, " Ef8=%u", MR32(w + 0xf8u));
              if (R && mem_is_committed(R + 0x83u))
                  fprintf(stderr, " bb=[%.4g %.4g %.4g %.4g]", (double)MRF32(R + 0x74u),
                          (double)MRF32(R + 0x78u), (double)MRF32(R + 0x7cu),
                          (double)MRF32(R + 0x80u));
          } else fprintf(stderr, " (nao commitado)");
          fprintf(stderr, "\n");
          shown++;
      } }
}

/* ===== card t_486d1f26 — VPW: watchpoint de GUEST no campo do vetor =======
 * O mprot na pagina do viewport NAO ve' a escrita (card pai: 0 faults com a
 * pagina protegida na janela; mem_commit/mem_release re-mapeiam a regiao).
 * O runtime ja' tem um watchpoint de guest: `watch_check()` (cpu.h) roda UMA
 * leitura de 4 bytes por instrucao liftada (o lift emite WCHK no inicio de
 * cada instrucao) e, quando o valor muda, chama
 * watch_report_change(ip_da_instrucao_anterior, old, new).  Logo o ip
 * reportado E' a instrucao que escreveu: nomear a funcao dela responde o card
 * sem gdb, no mesmo binario e na mesma rodada.
 *
 *   VPW=1         arma no primeiro present com n>0 (o mesmo instante do VPM)
 *   VPW_OFF=<n>   offset do alvo a partir de `cont` (= obj+0x38).  O vetor e'
 *                 {+4 first, +8 last, +0xc cap}: default 8 = `last`;
 *                 4 = `first`, 0xc = `cap`, 0 = inicio do objeto
 *   VPW_CAP=<n>   mudancas despejadas antes de desarmar (default 6)
 *   VPW_BT=0      nao imprime a cadeia de pilha do guest
 * O hook so' age com VPW ligado, para nao roubar o watch de outro card.
 */
static uint32_t vpw_addr, vpw_cont;
static long vpw_hits, vpw_cap = 6;
extern void watch_arm(uint32_t);
extern void (*g_backtrace_fn)(struct CPU*, int);
extern CPU *g_cur_cpu;

/* Ponto de parada para o gdb: o probe chama isto no instante do arm (primeiro
 * present com n>0) e o gdb le o argumento ($edi) para armar o watchpoint de
 * HARDWARE em g_mem+arg (o mprot da pagina nao ve' essa escrita: card pai).
 * Sem gdb e' uma chamada vazia. */
__attribute__((noinline)) void vpw_gdb_arm(uint32_t a){
    __asm__ __volatile__("" :: "r"(a) : "memory");
}

static uint32_t vpw_near_exe(uint32_t a){
    extern const uint32_t g_fn_addr[]; extern const uint32_t g_fn_count;
    uint32_t lo = 0, hi = g_fn_count, best = 0;
    while (lo < hi){ uint32_t m = (lo + hi) / 2;
        if (g_fn_addr[m] <= a){ best = g_fn_addr[m]; lo = m + 1; } else hi = m; }
    return best;
}
static void vpw_name(const char *tag, uint32_t ip){
    const char *mn = 0; uint32_t mf;
    if (ip - DISPATCH_TEXT_BASE < DISPATCH_TEXT_SIZE){
        uint32_t f = vpw_near_exe(ip);
        fprintf(stderr, "[vpw]   %s insn 0x%08x = exe sub_%08x + 0x%x\n", tag, ip, f, ip - f);
    } else if ((mf = module_nearest_fn(ip, &mn)) != 0){
        fprintf(stderr, "[vpw]   %s insn 0x%08x = %s sub_%08x + 0x%x\n", tag, ip,
                mn ? mn : "?", mf, ip - mf);
    } else {
        fprintf(stderr, "[vpw]   %s insn 0x%08x (fora do .text conhecido)\n", tag, ip);
    }
}
static void vpw_vec(const char *tag){
    uint32_t f = MR32(vpw_cont + 4u), l = MR32(vpw_cont + 8u), p = MR32(vpw_cont + 0xcu);
    fprintf(stderr, "[vpw]   %s vetor cont=%08x first=%08x last=%08x cap=%08x n=%ld\n",
            tag, vpw_cont, f, l, p, ((long)(int32_t)l - (long)(int32_t)f) / 4);
}
void bfh_watch_hook(uint32_t ip, uint32_t oldv, uint32_t newv){
    if (!vpw_addr) return;
    vpw_hits++;
    fprintf(stderr, "\n[vpw] MUDOU #%ld  %08x -> %08x   (alvo = cont+%u = %08x, eip=%08x)\n",
            vpw_hits, oldv, newv, vpw_addr - vpw_cont, vpw_addr,
            g_cur_cpu ? ((CPU*)g_cur_cpu)->eip : 0u);
    vpw_name("culpado", ip);
    vpw_name("proxima ", g_cur_cpu ? ((CPU*)g_cur_cpu)->eip : 0u);
    if (mem_is_committed(vpw_cont + 0xfu)) vpw_vec("depois:");
    if (env_on("VPW_BT") && g_backtrace_fn && g_cur_cpu)
        g_backtrace_fn((CPU*)g_cur_cpu, 14);
    fflush(stderr);
    if (vpw_hits >= vpw_cap){
        watch_arm(0);
        fprintf(stderr, "[vpw] watch desarmado (cap=%ld mudancas)\n", vpw_cap);
    }
}

static uint32_t vpl_objs[8]; static int vpl_nobj;
static uint32_t vpl_pf[8], vpl_pl[8], vpl_pc[8]; static long vpl_pn[8];
static int vpl_at(long p){
    const char *e = getenv("VPLAT");
    if (!e || !*e) e = "700,740,760,780,800,900";
    while (*e){ char *end = 0; long x = strtol(e, &end, 10);
        if (end == e) break;
        if (x == p) return 1;
        e = end; while (*e == ' ' || *e == ',') e++; }
    return 0;
}
void vpl_present_probe(unsigned present){
    const char *ev = getenv("VPL");
    long from, every;
    if (!ev || !*ev) return;
    from = env_l("VPL_FROM", 0); every = env_l("VPL_EVERY", 0);
    if ((long)present < from) return;
    for (int i = 0; i < vpl_nobj; i++){
        uint32_t o = vpl_objs[i], cont, f, l, p; long n; int ch, tagged;
        if (!o || !mem_is_committed(o + 0x47u)) continue;
        cont = o + 0x38u;
        f = MR32(cont + 4u); l = MR32(cont + 8u); p = MR32(cont + 0xcu);
        n = ((long)(int32_t)l - (long)(int32_t)f) / 4;
        ch = (f != vpl_pf[i] || l != vpl_pl[i] || p != vpl_pc[i] || n != vpl_pn[i]);
        tagged = vpl_at((long)present);
        /* VPM=1: arma mprot ONE-SHOT em cont+8 no PRIMEIRO present em que a
         * lista esta' cheia, e desarma (mprot_stop) no present seguinte.  A
         * janela de 1 frame e' onde o card mediu o ZERAMENTO (769 -> 770);
         * protegido so' nessa janela, o storm de faults da pagina quente nao
         * afeta a rodada.  Com MPROT_HARD=1 o re-arme tenta de novo ate' o
         * escritor do alvo ser pego (mem.c imprime
         * "mprot: WRITE TO TARGET guest 0x... guest function=sub_XXXX"). */
        if (env_on("VPM")){
            static uint32_t vpm_at[8]; static int vpm_armed[8];
            if (n > 0 && !vpm_armed[i]){
                extern void mprot_arm(uint32_t);
                vpm_armed[i] = 1; vpm_at[i] = present;
                fprintf(stderr, "[vpl] VPM arm cont+8 = %08x (present %u, n=%ld)\n", cont + 8u, present, n);
                mprot_arm(cont + 8u);
            } else if (vpm_armed[i] == 1 && present != vpm_at[i]){
                extern void mprot_stop(void);
                vpm_armed[i] = 2; mprot_stop();
                fprintf(stderr, "[vpl] VPM stop (present %u): janela fechada\n", present);
            }
        }
        /* VPW=1: watchpoint de GUEST (cpu.h WCHK) no campo do vetor, armado no
         * PRIMEIRO present com n>0 -- o mesmo instante do VPM.  Diferente do
         * mprot, nao depende da protecao da pagina: a leitura vai pelo mapa do
         * proprio runtime e o ip da instrucao que escreveu sai no hook. */
        if (env_on("VPW")){
            static int vpw_armed[8];
            if (n > 0 && !vpw_armed[i]){
                uint32_t off = (uint32_t)env_l("VPW_OFF", 8);
                vpw_armed[i] = 1;
                vpw_cont = cont;
                vpw_addr = cont + off;
                vpw_cap = env_l("VPW_CAP", 6);
                watch_arm(vpw_addr);
                fprintf(stderr, "[vpw] arm cont+%u = %08x (present %u, n=%ld, valor inicial=%08x)\n",
                        off, vpw_addr, present, n, MR32(vpw_addr));
                if (env_on("VPW_GDB")){
                    vpw_gdb_arm(vpw_addr);   /* o gdb arma o watch de hardware aqui */
                    fprintf(stderr, "[vpw] VPW_GDB: ponto de arm passado ao gdb (%08x)\n", vpw_addr);
                }
            }
        }
        if (ch || tagged || (every > 0 && ((long)present % every) == 0)){
            int zerou = (vpl_pn[i] > 0 && n == 0);
            fprintf(stderr, "[vpl] present=%u vp#%d obj=%08x cont=%08x first=%08x last=%08x cap=%08x n=%ld%s\n",
                    present, i, o, cont, f, l, p, n, zerou ? "   <== ZEROU AQUI (truncou)" : "");
            if ((tagged && env_on("VPBUF")) || zerou || (vpl_pn[i] <= 0 && n == 0 && ch))
                entry_scan("vpl", f, p, env_l("VPBUF_N", 6));
            vpl_pf[i] = f; vpl_pl[i] = l; vpl_pc[i] = p; vpl_pn[i] = n;
        }
    }
}

/* card t_533e3a12 — VP: hook do CTOR do viewport/camera-target do RendDX9
 * (sub_70192b63, shard_0003).  Ele zera o vetor de draw entries em +0x3c/+0x40/
 * +0x44 (o `cont` = [[scene+0x34c]]+0x38 que o tick percorre).  Chamado de
 * sub_70121e06 (shard_0008, init de cena) em 0x70122795 -> shards diferentes,
 * logo o rename pega.
 *
 * Depois do ctor, arma mprot_arm(obj+0x40) = campo `last` do vetor.  Com
 * MPROT_HARD=1 cada escrita na pagina re-arma e o SIGSEGV imprime
 * "guest function=sub_XXXX" = QUEM empurra a entrada.  E' o instrumento que
 * separa "o passe de coleta nao roda" de "roda e nao empurra nada".
 *   VP=1  VP_CAP=<n> (default 2 viewports armados) */
extern void sub_70192b63_lifted(CPU *c);
static int vp_n;
void sub_70192b63(CPU *c){
    uint32_t obj = c->ecx;
    sub_70192b63_lifted(c);
    if (obj && vpl_nobj < 8){
        int dup = 0;
        for (int i = 0; i < vpl_nobj; i++) if (vpl_objs[i] == obj) dup = 1;
        if (!dup){
            vpl_objs[vpl_nobj] = obj;
            vpl_pn[vpl_nobj] = 0;
            vpl_pf[vpl_nobj] = MR32(obj + 0x3cu); vpl_pl[vpl_nobj] = MR32(obj + 0x40u);
            vpl_pc[vpl_nobj] = MR32(obj + 0x44u);
            fprintf(stderr, "[vpl] ctor viewport #%d = %08x (cont=%08x) first=%08x last=%08x cap=%08x (present %lu)\n",
                    vpl_nobj, obj, obj + 0x38u, vpl_pf[vpl_nobj], vpl_pl[vpl_nobj], vpl_pc[vpl_nobj],
                    com_present_total());
            vpl_nobj++;
        }
    }
    if (env_on("VPW_CTOR") && obj){
        /* card t_486d1f26 — armar o watch de HARDWARE ja' no CTOR do viewport:
         * a lista e' construida por push_back depois disto, e o gdb precisa do
         * ponto de arm antes do primeiro push (armar em n>0 perde a construcao).
         */
        vpw_cont = obj + 0x38u;
        vpw_addr = vpw_cont + 8u;
        vpw_cap  = env_l("VPW_CAP", 12);
        watch_arm(vpw_addr);
        fprintf(stderr, "[vpw] ctor arm cont+8 = %08x (viewport %08x)\n", vpw_addr, obj);
        if (env_on("VPW_GDB")){
            vpw_gdb_arm(vpw_addr);
            fprintf(stderr, "[vpw] VPW_GDB(ctor): ponto de arm passado ao gdb (%08x)\n", vpw_addr);
        }
    }
    if (env_on("VP") && (long)vp_n < env_l("VP_CAP", 2)){
        extern void mprot_arm(uint32_t);
        vp_n++;
        fprintf(stderr, "[vp] ctor viewport=%08x (#%d) -> arm mprot 0x%08x (cont+last)\n",
                obj, vp_n, obj + 0x40u);
        mprot_arm(obj + 0x40u);
    }
}

void pool_camwrite_probe_init(void){
    cw_cfg();
    if (!g_on){ fprintf(stderr, "[cw] CW off (wrappers inertes)\n"); return; }
    fprintf(stderr, "[cw] camwrite probe on (cap=%ld every=%ld min=%ld max=%ld bt=%d chain=%d)\n",
            g_cap, g_every, g_min, g_max, g_bt, cw_chain_on());
}

/* ===== card t_486d1f26 — VPR: rename + wrapper nos dois elos medidos =======
 * O watchpoint de hardware (G1) parou em sub_701961e8 com a cadeia host
 *    sub_701961e8 <- sub_70196825 <- sub_70195573 <- sub_701202e9 <- ... <- sub_70006fb4
 * Segunda medida INDEPENDENTE (nao a mesma do gdb): renomear a DEFINICAO no
 * shard e ocupar o simbolo aqui, imprimindo argumentos e o n da lista antes e
 * depois de cada chamada.  Se o wrapper mostrar `n -> 0` em todo frame, a
 * escrita que o gdb pegou e' o reset de frame (assign(0,0)) e nao um cull
 * pos-build.
 *   VPR=1        liga (sem isso as duas funcoes so' repassam)
 *   VPR_CAP=<n>  linhas por funcao (default 400)
 */
static long vpr_cap = -1, vpr_n73, vpr_n25;
static void vpr_cfg(void){ if (vpr_cap < 0) vpr_cap = env_l("VPR_CAP", 400); }
static uint32_t vpr_cont_of(uint32_t self){
    return (self && mem_is_committed(self + 0x43u)) ? self + 0x38u : 0u;
}
static long vpr_n_of(uint32_t cont){
    if (!cont || !mem_is_committed(cont + 0xfu)) return -1;
    return ((long)(int32_t)MR32(cont + 8u) - (long)(int32_t)MR32(cont + 4u)) / 4;
}
extern void sub_70195573_lifted(CPU *c);
void sub_70195573(CPU *c){                  /* ecx = viewport ([scene+0x34c]) */
    uint32_t self = c->ecx, cont = 0; long n0 = -1, n1 = -1;
    int on = env_on("VPR");
    if (on){ vpr_cfg(); cont = vpr_cont_of(self); n0 = vpr_n_of(cont); }
    sub_70195573_lifted(c);
    if (on){
        n1 = vpr_n_of(cont);
        if (vpr_n73 < vpr_cap)
            fprintf(stderr, "[vpr] sub_70195573(present=%lu) vp=%08x cont=%08x n %ld -> %ld\n",
                    (unsigned long)com_present_total(), self, cont, n0, n1);
        vpr_n73++;
    }
}
extern void sub_70196825_lifted(CPU *c);
void sub_70196825(CPU *c){                  /* ecx = &vetor (cont); args na pilha */
    uint32_t cont = c->ecx, a1 = 0, a2 = 0, a3 = 0;
    long n0 = -1, n1 = -1;
    int on = env_on("VPR");
    if (on){
        vpr_cfg();
        if (mem_is_committed(c->esp + 0x10u)){
            a1 = MR32(c->esp + 8u); a2 = MR32(c->esp + 0xcu); a3 = MR32(c->esp + 0x10u);
        }
        n0 = vpr_n_of(cont);
    }
    sub_70196825_lifted(c);
    if (on){
        n1 = vpr_n_of(cont);
        if (vpr_n25 < vpr_cap)
            fprintf(stderr, "[vpr] sub_70196825(present=%lu) cont=%08x args=(%08x %08x %08x) n %ld -> %ld\n",
                    (unsigned long)com_present_total(), cont, a1, a2, a3, n0, n1);
        vpr_n25++;
    }
}

/* ===== card t_486d1f26 — VPV: o TESTE que decide o descarte ================
 * O bt do push_back (G3) da' a cadeia real:
 *    sub_7019662a (cresce/escreve _Mylast) <- sub_70196863 (push_back)
 *    <- sub_701968ff <- sub_70194109 (recursivo) <- sub_70195238
 *    <- sub_70195573 (coleta do viewport) <- sub_701202e9
 * e sub_70195238 chama sub_7020fab2(ecx = frustum, arg1 = PONTO, arg2 = float R),
 * que e' o teste: para CADA um dos 6 planos em frustum+{0,0x10,0x20,0x30,0x40,0x50}
 *    d = dot(plano.xyz, ponto) + plano.w      (sub_700c1aa3)
 *    fcompare(d, R) -> pf=1 (maior OU unordered) continua; pf=0 (menor) -> return 0
 * ou seja:   d < R  =>  DESCARTADO.  Com a view NaN d=NaN -> unordered -> passa
 * nos 6 -> visivel=1.  Com a view finita d e' real e o mundo cai no primeiro.
 *
 * A medida que falta sao os OPERANDOS: os 6 planos, o ponto e o R do no' que cai.
 *   VPV=1          liga o wrapper
 *   VPVAT=<p>      so' nesse present (default 0 = qualquer)
 *   VPV_CAP=<n>    chamadas despejadas (default 8)
 */
extern void sub_7020fab2_lifted(CPU *c);
static long vpv_n, vpv_cap = -1, vpv_at = -2, vpv_from = 0, vpv_force_at = -1;
static unsigned long vpv_lastp = 0xFFFFFFFFul; static long vpv_calls;
static int vpv_forced_once = 0;
static void vpv_cfg(void){
    if (vpv_cap >= 0) return;
    vpv_cap = env_l("VPV_CAP", 8);
    vpv_at  = env_l("VPVAT", 0);
    vpv_from = env_l("VPV_FROM", 0);
    vpv_force_at = env_l("VPV_FORCE", 0);
}
void sub_7020fab2(CPU *c){
    uint32_t F = c->ecx, P = 0, Praw = 0;
    float R = 0.f, Rraw = 0.f;
    int show = 0;
    { static int cfg_done = 0; if (!cfg_done){ cfg_done = 1; vpv_cfg(); } }
    if (env_on("VPV")){
        /* cdecl: [esp] = retorno, [esp+4] = arg1 (PONTEIRO do ponto),
         * [esp+8] = arg2 (float R que entra no fcompare). */
        if (mem_is_committed(c->esp + 0xbu)){
            Praw = MR32(c->esp + 4u); Rraw = MRF32(c->esp + 8u);
            if (Praw && mem_is_committed(Praw + 0xbu)){ P = Praw; R = Rraw; }
        }
        {   /* VPV_1PP=1: uma linha por PRESENT (censo de chamadas por frame) */
            int one = env_on("VPV_1PP");
            long pres = (long)com_present_total();
            vpv_calls++;
            if (one)
                show = pres >= vpv_from && vpv_lastp != (unsigned long)pres && vpv_n < vpv_cap;
            else
                show = pres >= vpv_from && (vpv_at <= 0 || pres == vpv_at) && vpv_n < vpv_cap;
            if (show) vpv_lastp = (unsigned long)pres;
        }
        if (show){
            static const uint32_t offs[6] = { 0u, 0x10u, 0x20u, 0x30u, 0x40u, 0x50u };
            fprintf(stderr, "[vpv] present=%lu #%ld chamadas=%ld F=%08x arg1=%08x arg2=%.6g\n",
                    (unsigned long)com_present_total(), vpv_n + 1, vpv_calls, F, Praw, (double)Rraw);
            if (P && mem_is_committed(P + 0xbu))
                fprintf(stderr, "[vpv]   ponto=(%.6g %.6g %.6g)\n",
                        (double)MRF32(P), (double)MRF32(P + 4u), (double)MRF32(P + 8u));
            if (F && mem_is_committed(F + 0x5fu)){
                for (int i = 0; i < 6; i++){
                    uint32_t pl = F + offs[i];
                    float a = MRF32(pl), b = MRF32(pl + 4u), cc = MRF32(pl + 8u), dd = MRF32(pl + 0xcu);
                    double db = 0.0;
                    if (P && mem_is_committed(P + 0xbu))
                        db = (double)a * MRF32(P) + (double)b * MRF32(P + 4u) +
                             (double)cc * MRF32(P + 8u) + (double)dd;
                    fprintf(stderr, "[vpv]   plano+%02x n=(%.6g %.6g %.6g) d=%.6g  dot+d=%.6g %s\n",
                            offs[i], (double)a, (double)b, (double)cc, (double)dd, db,
                            (db < (double)R) ? "<== DESCARTADO (d < R)" : "(passa)");
                }
            }
        }
    }
    sub_7020fab2_lifted(c);           /* o corpo roda sempre: os efeitos colaterais
                                       * ([node+0xf4], [node+0x100]) ficam intactos */
    if (vpv_force_at > 0 && (long)com_present_total() >= vpv_force_at){
        c->eax = (c->eax & 0xffffff00u) | 1u;   /* diagnostico: veredito "visivel" */
        if (!vpv_forced_once){
            vpv_forced_once = 1;
            fprintf(stderr, "[vpv] VPV_FORCE=%ld: veredito forcado para 1 a partir do present %lu\n",
                    vpv_force_at, (unsigned long)com_present_total());
        }
    }
    if (show){
        vpv_n++;
        fprintf(stderr, "[vpv]   -> visivel=%u\n", (unsigned)(c->eax & 0xffu));
    }
}

/* ===== card t_8837ef94 — FR: onde/quando o frustum de culling e' montado e
 * qual e' o objeto que carrega fov/zn/zf antes do build ====================
 *
 * Medido antes: o culling de sub_70195238 usa [vp+0x58] = renderer->vt[0x74]()
 * = 0x105ad8cc = RenderView 0x105ad690 + 0x23c, e os 6 planos la' estao
 * DEGENERADOS (passam pelo olho; laterais w=+/-0; frente/tras a 18 = zf do RV).
 * Este hook responde duas perguntas do card no MESMO run da view finita:
 *   (a) qual objeto carrega fov/zn/zf no instante do setup de frame
 *       (sub_70120a39 recebe o SCENE; [scene+0x34c] e' o mesmo objeto que o
 *       sub_70195573 chama de viewport) e se ele e' o RV 0x105ad690;
 *   (b) se o frustum do RV muda (e quando) entre a entrada e a saida do setup.
 *   FR=1 FR_FROM=<present> FR_CAP=<n>   RVTGT=<hex> (default 0x105ad690)
 */
extern void sub_70120a39_lifted(CPU *c);
static long fr_from = -2, fr_cap = -2, fr_n;
static unsigned long fr_lastp = 0xFFFFFFFFul;
static int fr_named;
static uint32_t fr_rv(void){
    static uint32_t v; static int ini;
    if (!ini){ ini = 1; { const char *e = getenv("RVTGT");
        v = (e && *e) ? (uint32_t)strtoul(e, 0, 0) : 0x105ad690u; } }
    return v;
}
static void fr_planes(const char *tag, uint32_t f){
    if (!f || !mem_is_committed(f + 0x5fu)){
        fprintf(stderr, "[fr]   %s frustum=%08x (nao commitado)\n", tag, f); return; }
    for (int i = 0; i < 6; i++){
        uint32_t p = f + 0x10u * (uint32_t)i;
        fprintf(stderr, "[fr]   %s plano+%02x n=(%.6g %.6g %.6g) w=%.6g\n", tag, 0x10 * i,
                (double)MRF32(p), (double)MRF32(p + 4u), (double)MRF32(p + 8u),
                (double)MRF32(p + 0xcu));
    }
}
static void fr_view_dump(const char *tag, uint32_t v){
    if (!v || !mem_is_committed(v + 0x47u)){ fprintf(stderr, "[fr]   %s view=%08x n/c\n", tag, v); return; }
    fprintf(stderr, "[fr]   %s view=%08x vt=%08x fov[+24]=%.6g zn=%.6g zf[+2c]=%.6g asp=%.6g"
                    " F[+58]=%08x P[+5c]=%08x flag[+75]=%u type[+70]=%u\n",
            tag, v, (mem_is_committed(v) ? MR32(v) : 0u),
            (double)MRF32(v + 0x24u), (double)MRF32(v + 0x28u), (double)MRF32(v + 0x2cu),
            (double)MRF32(v + 0x30u), MR32(v + 0x58u), MR32(v + 0x5cu),
            MR8(v + 0x75u), MR32(v + 0x70u));
}
static void fr_rv_dump(const char *tag){
    uint32_t rv = fr_rv();
    if (!rv || !mem_is_committed(rv + 0x22fu)) return;
    { uint32_t vt = MR32(rv);
      fprintf(stderr, "[fr]   %s RV=%08x vt=%08x mode[+18]=%u fov[+24]=%.6g zn=%.6g zf[+2c]=%.6g"
                      " asp=%.6g w=%.4g h=%.4g dirty=%08x/%08x/%u/%u\n",
              tag, rv, vt, MR32(rv + 0x18u), (double)MRF32(rv + 0x24u), (double)MRF32(rv + 0x28u),
              (double)MRF32(rv + 0x2cu), (double)MRF32(rv + 0x30u),
              (double)MRF32(rv + 0x34u), (double)MRF32(rv + 0x38u),
              MR32(rv + 0x420u), MR32(rv + 0x424u), MR8(rv + 0x428u), MR8(rv + 0x429u));
      fr_planes("rv", rv + 0x23cu);
      if (!fr_named && vt && mem_is_committed(vt + 0x7bu)){
          static const uint32_t slots[] = {0x28u,0x54u,0x5cu,0x60u,0x64u,0x68u,0x6cu,0x70u,0x74u,0x78u};
          fr_named = 1;
          for (int i = 0; i < 10; i++){
              uint32_t f = MR32(vt + slots[i]);
              fprintf(stderr, "[fr]   RV.vt[%02x] = %08x\n", slots[i], f);
              if (f) vpw_name("          ", f);
          }
      } }
}
static void fr_dump(CPU *c, const char *tag){
    uint32_t sc = c->ecx, v = 0;
    fprintf(stderr, "[fr] %s present=%lu scene=%08x\n", tag, com_present_total(), sc);
    if (sc && mem_is_committed(sc + 0x34fu)){
        v = MR32(sc + 0x34cu);
        fr_view_dump(tag, v);
        if (v && mem_is_committed(v + 0x5fu)) fr_planes("view", MR32(v + 0x58u));
    }
    fr_rv_dump(tag);
    if (sc && mem_is_committed(sc + 0x3c7u)){
        fprintf(stderr, "[fr]   %s scene proj[+3b8]:", tag);
        for (int i = 0; i < 16; i++) fprintf(stderr, " %.5g", (double)MRF32(sc + 0x3b8u + 4u*(uint32_t)i));
        fprintf(stderr, "\n");
    }
    fflush(stderr);
}
/* ===== card t_8837ef94 — ARMW: watchpoint de HARDWARE nos campos do RenderView
 * (fov +0x24, zf +0x2c) e no 1o float do frustum (+0x23c), armado no PRIMEIRO
 * frame em que o RV ja' esta' mapeado.  Responde: quem grava fov/zf (e quando)
 * e se o frustum e' reescrito a cada frame ou uma vez so'.
 *   ARMW=1   (o arm acontece na 1a chamada de sub_70120a39)
 * O gdb (src/watch_rv.gdb) le g_armw[]/g_armw_n no ponto de parada. */
volatile uint32_t g_armw[4];
volatile int g_armw_n;
__attribute__((noinline)) void vpw_gdb_armw(void){ __asm__ volatile("" ::: "memory"); }
static int armw_armed;
static void armw_try(void){
    if (!env_on("ARMW") || armw_armed) return;
    { uint32_t rv = fr_rv();
      if (!rv || !mem_is_committed(rv + 0x24fu)) return;   /* RV ainda nao mapeado */
      armw_armed = 1;
      g_armw[0] = rv + 0x24u;    /* fov  */
      g_armw[1] = rv + 0x2cu;    /* zf   */
      g_armw[2] = rv + 0x23cu;   /* frustum plano 0 (n.x) */
      g_armw[3] = rv;            /* vptr (deteccao de re-init) */
      g_armw_n = 4;
      fprintf(stderr, "[armw] present=%lu armando 4 enderecos do RV %08x: fov=%08x zf=%08x frustum=%08x vt=%08x"
                      " | estado agora: fov=%.6g zf=%.6g plano0=(%.6g %.6g %.6g %.6g) dirty429=%u\n",
              com_present_total(), rv, g_armw[0], g_armw[1], g_armw[2], g_armw[3],
              (double)MRF32(rv+0x24u), (double)MRF32(rv+0x2cu),
              (double)MRF32(rv+0x23cu), (double)MRF32(rv+0x240u), (double)MRF32(rv+0x244u),
              (double)MRF32(rv+0x248u), MR8(rv+0x429u));
      fflush(stderr);
      vpw_gdb_armw(); }
}
/* ===== card t_8837ef94 — FOVFIX: conserta a PROJECAO na origem do frustum ====
 * Medido com watchpoint de hardware: o RenderView do passe (0x105ad690) recebe
 * fov +0x24 TODOS os frames do cenario do exe (sub_00472c98 -> 0x472dff/0x700c0fe3)
 * copiado da camera (cam->vt[0xb0]()) e esse valor e' o bit-pattern 1 = 1.4e-45.
 * O zf (+0x2c) e' escrito 18.0 em 0x472e72; o galho mode==0 do construtor do
 * frustum (vt+0x74 = sub_700c126f -> sub_7020ff2d) usa fov(+0x24), aspecto
 * (+0x30), zn(+0x28) e zf+zn(+0x2c) -> com fov~0 os 6 planos nascem degenerados
 * (passam pelo olho) e o gate 1 (sub_7020fab2) rejeita TODAS as celulas.
 * Aqui: no ponto EXATO em que o culling busca o frustum (vt+0x74), se o fov do
 * RV e' degenerado, escreve fov/zn/zf plausiveis (default = os do proprio jogo:
 * 1.2 rad e zf 400; override por CAMFOV/CAMZFAR) e marca +0x429=1 para o
 * construtor do JOGO (sub_700c126f) refazer os 6 planos.  NAO toca na view.
 *   FOVFIX=1  CAMFOV=<graus>  CAMZFAR=<f>  CAMZN=<f>  FOVFIX_CAP=<n>
 */
extern void sub_700c126f_lifted(CPU *c);
static long fovfix_n, fovfix_cap = -1;
void sub_700c126f(CPU *c){
    uint32_t rv = c->ecx;
    if (env_on("FOVFIX") && rv && mem_is_committed(rv + 0x22fu)){
        float fov = MRF32(rv + 0x24u);
        if (!(fov > 0.05f && fov < 3.2f)){
            float nf = 1.2f, nz = 4000.f, nn = 0.25f;
            { const char *e = getenv("CAMFOV");    if (e && *e){ float v = (float)atof(e);
                  if (v > 1.f && v < 179.f) nf = v * 3.14159265f / 180.f; } }
            { const char *e = getenv("CAMZFAR");   if (e && *e){ float v = (float)atof(e); if (v > 0.f) nz = v; } }
            { const char *e = getenv("CAMZN");     if (e && *e){ float v = (float)atof(e); if (v > 0.f) nn = v; } }
            if (fovfix_cap < 0) fovfix_cap = env_l("FOVFIX_CAP", 12);
            if (fovfix_n < fovfix_cap){
                fovfix_n++;
                fprintf(stderr, "[fovfix] present=%lu rv=%08x fov era %.9g (bits %08x) zf era %.6g -> fov=%.5f rad zf=%.1f zn=%.3f; +429=1\n",
                        com_present_total(), rv, (double)fov, MR32(rv + 0x24u),
                        (double)MRF32(rv + 0x2cu), (double)nf, (double)nz, (double)nn);
                fflush(stderr);
            }
            MRF32(rv + 0x24u) = nf;
            MRF32(rv + 0x28u) = nn;
            MRF32(rv + 0x2cu) = nz;
            MR8(rv + 0x429u) = 1;
        }
    }
    sub_700c126f_lifted(c);
}

void sub_70120a39(CPU *c){
    int show = 0;
    armw_try();                       /* card t_8837ef94: ARMW (self-gated) */
    if (fr_from == -2){ fr_from = env_l("FR_FROM", 0); fr_cap = env_l("FR_CAP", 8); }
    if (env_on("FR")){
        long pres = (long)com_present_total();
        show = (pres >= fr_from) && (fr_lastp != (unsigned long)pres) && (fr_n < fr_cap);
        if (show){ fr_lastp = (unsigned long)pres; fr_n++; }
        if (show) fr_dump(c, "in");
    }
    sub_70120a39_lifted(c);
    if (show) fr_dump(c, "out");
}
