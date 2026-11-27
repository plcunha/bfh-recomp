/* card t_92e20f50 -- BFH front end: por que o ActionScript do SwiffPlayer nao
 * chama os nativos do login (updateAccountLoginFlow / getAccountLoginFlowState
 * / getLoginState), e quem dispara o frame do SWF.
 *
 * DOIS instrumentos, ambos OFF por padrao e puramente de medicao:
 *
 *  SWFTICK=1 -> ocupa o simbolo da funcao de frame do front end (exe
 *      MainMenuLogic::update 0x4c570c, chamada por vtable uma vez por frame do
 *      app).  Na PRIMEIRA chamada ela le this+0xc (o objeto SwiffPlayer), a
 *      vtable desse objeto e o alvo do slot vt[0x24] -- que e' a funcao que o
 *      host chama por frame com (float dt) para avancar o filme.  O alvo e'
 *      entao vigiado (module_watch) e conta quantas vezes roda de verdade.
 *
 *  SWFNAT=1  -> vigia TODOS os nativos do bloco de login do objeto global do
 *      ActionScript (tabela de registro em 0x1004dd62: nome -> thunk), com um
 *      contador por nativo e um histograma impresso a cada 2000 frames do app.
 *      Responde de uma vez: "o script roda e nao entra no ramo" (0 chamadas em
 *      todos) / "quais nativos ele chama e com que frequencia".
 *
 *  Os dois knobs compartilham o mesmo ponto de instalacao tardia (o modulo
 *  SwiffPlayer so' esta mapeado depois do LoadMovie; module_fn_at devolve 0
 *  antes disso).  Sem SWFTICK/SWFNAT nada e' tocado.
 */

#include "cpu.h"
#include "module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern void dispatch_patch(uint32_t addr, void (*fn)(CPU*));
extern void *guest_fn_at_addr(uint32_t addr);

static uint32_t sn_dw(uint32_t b, uint32_t o) { return (b && mem_is_committed(b + o)) ? MR32(b + o) : 0; }

static int sn_on(int *v, const char *name) {
    if (*v < 0) { const char *e = getenv(name); *v = (e && *e && *e != '0') ? 1 : 0; }
    return *v;
}

/* ------------------------------------------------------------------ */
/* tabela nome -> thunk do bloco de login (0x1004dd62, reconhecido no  */
/* disassembly do registro: mov [ebp-0x44], <thunk> + push <string>)   */
/* ------------------------------------------------------------------ */
typedef struct { uint32_t addr; const char *name; } sn_ent;
static const sn_ent g_sn_tab[] = {
    { 0x70502798u, "updateAccountLoginFlow" },
    { 0x7050157du, "getAccountLoginFlowState" },
    { 0x705045b6u, "getLoginState" },
    { 0x7050346du, "getAccountLoginFlowError" },
    { 0x70503616u, "isAccountLoginFlowComplete" },
    { 0x7050123au, "isConnected" },
    { 0x705043f4u, "isLoggedInAccount" },
    { 0x70501a78u, "isLoggedInSoldier" },
    { 0x70503d46u, "isSoldierListReady" },
    { 0x70501a46u, "downloadLoginData" },
    { 0x7050310cu, "isLoginDataReady" },
    { 0x70504b1fu, "getSoldierCount" },
    { 0x70503805u, "getSoldierName" },
    { 0x7050519bu, "getSoldierLevel" },
    { 0x70501979u, "loginSoldier" },
    { 0x70502cbbu, "getNewSoldierStatus" },
    { 0x70505a88u, "createNewSoldier" },
    { 0x70503710u, "isFirstTimePlaying" },
    { 0x705038c8u, "getTutorialStatus" },
    { 0x70505a1au, "logout" },
    { 0x70502252u, "commitChanges" },
    { 0x7050197eu, "getSoldierClassId" },
    { 0x705028f1u, "getSoldierTeamId" },
    { 0x70505ad3u, "getLastError" },
    { 0x705032b0u, "getLastErrorString" },
    { 0x7050132fu, "active" },
    { 0x705016a9u, "PlayNow" },
    { 0x70503864u, "readyToPlay" },
    { 0x705034d6u, "getFrameLabel" },
    { 0x705046b5u, "getStorageString" },
};
#define SN_N ((int)(sizeof g_sn_tab / sizeof g_sn_tab[0]))

static long     g_sn_hit[SN_N];
static mod_fn   g_sn_orig[SN_N];
static int      g_sn_ready, g_sn_tries, g_sn_on = -1, g_tick_on = -1;

static void sn_print_one(int i) {
    fprintf(stderr, "[swfnat] %-28s %7ld  addr=0x%08x\n",
            g_sn_tab[i].name, g_sn_hit[i], g_sn_tab[i].addr);
}
static void sn_dump(const char *tag) {
    int i, any = 0;
    for (i = 0; i < SN_N; i++) if (g_sn_hit[i]) any++;
    fprintf(stderr, "[swfnat] %s: %d/%d nativos chamados\n", tag, any, SN_N);
    for (i = 0; i < SN_N; i++) if (g_sn_hit[i]) sn_print_one(i);
    fflush(stderr);
}
static void sn_hit(int i) {
    g_sn_hit[i]++;
    if (g_sn_hit[i] <= 5)
        fprintf(stderr, "[swfnat] HIT %-26s #%ld\n", g_sn_tab[i].name, g_sn_hit[i]);
    if (g_sn_hit[i] == 1) {
        uint32_t p = sn_dw(0x7064a2ccu, 0);
        fprintf(stderr, "[swfnat]   flow[0x7064a2cc]=0x%08x state=%u err=%u\n",
                p, p ? sn_dw(p, 0) : 0, p ? sn_dw(p, 4) : 0);
        fflush(stderr);
    }
}

#define SN_WRAP(i) static void sn_w##i(CPU *c) { sn_hit(i); if (g_sn_orig[i]) g_sn_orig[i](c); }
SN_WRAP(0)  SN_WRAP(1)  SN_WRAP(2)  SN_WRAP(3)  SN_WRAP(4)  SN_WRAP(5)
SN_WRAP(6)  SN_WRAP(7)  SN_WRAP(8)  SN_WRAP(9)  SN_WRAP(10) SN_WRAP(11)
SN_WRAP(12) SN_WRAP(13) SN_WRAP(14) SN_WRAP(15) SN_WRAP(16) SN_WRAP(17)
SN_WRAP(18) SN_WRAP(19) SN_WRAP(20) SN_WRAP(21) SN_WRAP(22) SN_WRAP(23)
SN_WRAP(24) SN_WRAP(25) SN_WRAP(26) SN_WRAP(27) SN_WRAP(28) SN_WRAP(29)
static mod_fn const g_sn_fn[SN_N] = {
    sn_w0,  sn_w1,  sn_w2,  sn_w3,  sn_w4,  sn_w5,  sn_w6,  sn_w7,
    sn_w8,  sn_w9,  sn_w10, sn_w11, sn_w12, sn_w13, sn_w14, sn_w15,
    sn_w16, sn_w17, sn_w18, sn_w19, sn_w20, sn_w21, sn_w22, sn_w23,
    sn_w24, sn_w25, sn_w26, sn_w27, sn_w28, sn_w29,
};

/* ------------------------------------------------------------------ */
/* frame do SWF                                                        */
/* ------------------------------------------------------------------ */
static mod_fn orig_mml;              /* exe 0x4c570c (MainMenuLogic::update) */
static long   g_mml_n;
static double g_mml_dt_sum;
static mod_fn orig_swfadv;           /* alvo de player->vt[0x24]             */
static long   g_adv_n;
/* t_8cfebf32 */
static void sn_frm(CPU *c);
static void sn_iv(CPU *c);
static void sn_setint(CPU *c);
static void sn_clrint(CPU *c);
static int g_frm_on = -1, g_iv_on = -1, g_int_on = -1;
static mod_fn orig_iv, orig_setint, orig_clrint, orig_spr;
static long   g_iv_n, g_setint_n, g_clrint_n, g_spr_n;
static uint32_t g_int_obj;
static int g_spr_on = -1, g_nat4_on = -1;
static int g_adv2_on = -1;
static mod_fn orig_adv2;
static long   g_adv2_n;
static uint32_t g_adv2_snap[0x200/4];
static int g_adv2_lines;
static long g_nat4[4]; static mod_fn g_nat4_orig[4];
static void sn_nat4a(CPU *c); static void sn_nat4b(CPU *c);
static void sn_nat4c(CPU *c); static void sn_nat4d(CPU *c);
static void sn_spr(CPU *c);
static void sn_adv2(CPU *c);
static void sn_clk_try(void);
static void sn_gate(CPU *c);
static int g_gate_on = -1; static long g_gate_n; static mod_fn orig_gate;
static int      g_clk_on = -1, g_clk_tries;
static int      g_vclk_on = -1;
static uint32_t g_player, g_player_vt, g_adv_addr;

/* ==================================================================== */
/* card t_2d4474e4 -- de onde vem o dt entregue a 0x4c570c               */
/*                                                                       */
/*  DTTRACE=1 -> em cada chamada de 0x4c570c imprime o endereco de        */
/*      retorno (QUEM chama, que e' o que a analise estatica nao acha: o  */
/*      0x4c570c nao aparece como dword em nenhuma imagem), `this`, a     */
/*      vtable do `this` e o double de [esp+4]; guarda histograma dos     */
/*      retornos distintos.                                              */
/*  DTFIX=<seg> -> SUBSTITUI o double dt por esse valor (experimento     */
/*      causal: se o relogio do filme e' a causa do setInterval do login  */
/*      vencer 4x, com dt real o poll volta ao ritmo do m_freq).          */
/* ==================================================================== */
static int g_dt_on = -1, g_dtfix_on = -1;
static double g_dtfix_val;
static long   g_dt_n;
static double g_dt_sum, g_dt_min, g_dt_max;
static struct { uint32_t ret; long n; uint32_t this0, vt0; } g_dt_h[8];
static int g_dt_nh;

static void sn_dt_hit(CPU *c) {
    uint32_t ret = 0, this0 = 0, vt0 = 0;
    double dt = 0.0;
    if (mem_is_committed(c->esp))      ret   = MR32(c->esp);
    if (mem_is_committed(c->esp + 4u)) dt    = MRF64(c->esp + 4u);
    this0 = c->ecx;
    if (this0 && mem_is_committed(this0)) vt0 = MR32(this0);
    g_dt_n++;
    g_dt_sum += dt;
    if (g_dt_n == 1 || dt < g_dt_min) g_dt_min = dt;
    if (g_dt_n == 1 || dt > g_dt_max) g_dt_max = dt;
    { int i, seen = 0;
      for (i = 0; i < g_dt_nh; i++) if (g_dt_h[i].ret == ret) { g_dt_h[i].n++; seen = 1; break; }
      if (!seen && g_dt_nh < 8) { g_dt_h[g_dt_nh].ret = ret; g_dt_h[g_dt_nh].n = 1;
                                  g_dt_h[g_dt_nh].this0 = this0; g_dt_h[g_dt_nh].vt0 = vt0;
                                  g_dt_nh++; } }
    if (g_dt_n <= 6 || (g_dt_n % 500) == 0) {
        uint32_t pl = sn_dw(this0, 0xcu);
        uint32_t pvt = (pl && mem_is_committed(pl)) ? sn_dw(pl, 0) : 0;
        struct timespec ts; double real;
        uint64_t hu = host_us();
        clock_gettime(CLOCK_MONOTONIC, &ts);
        real = (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
        { extern void vclock_state(uint64_t*,uint64_t*,uint64_t*);
          uint64_t vb, vrb, vcr; vclock_state(&vb,&vrb,&vcr);
          fprintf(stderr, "[dttrace] vclock: base=%llu real_base=%llu creep=%llu\n",
                  (unsigned long long)vb,(unsigned long long)vrb,(unsigned long long)vcr); }
        fprintf(stderr, "[dttrace] #%ld ret=0x%08x this=0x%08x vt=0x%08x dt=%.9f "
                        "player=0x%08x pvt=0x%08x pvt[0x24]=0x%08x | last[0x115cda8]=%.6f "
                        "host_qpc=%.6f real=%.6f\n",
                g_dt_n, ret, this0, vt0, dt, pl, pvt, pvt ? sn_dw(pvt, 0x24u) : 0,
                (double)MRF64(0x115cda8u), (double)hu / 1e6, real);
        if (g_dt_n <= 3 && mem_is_committed(c->esp)) {
            int k;
            fprintf(stderr, "[dttrace]   stack:");
            for (k = 0; k < 12; k++) fprintf(stderr, " %08x", sn_dw(c->esp, (uint32_t)k * 4u));
            fprintf(stderr, "\n");
        }
        fflush(stderr);
    }
    if ((g_dt_n % 1000) == 0) {
        int i;
        fprintf(stderr, "[dttrace] sum: n=%ld sum=%.4f avg=%.9f min=%.9f max=%.9f\n",
                g_dt_n, g_dt_sum, g_dt_sum / (double)g_dt_n, g_dt_min, g_dt_max);
        for (i = 0; i < g_dt_nh; i++)
            fprintf(stderr, "[dttrace]   ret=0x%08x n=%ld this=0x%08x vt=0x%08x\n",
                    g_dt_h[i].ret, g_dt_h[i].n, g_dt_h[i].this0, g_dt_h[i].vt0);
        fflush(stderr);
    }
}


static void sn_adv(CPU *c) {
    g_adv_n++;
    if (g_adv_n <= 5 || (g_adv_n % 300) == 0) {
        uint32_t root = sn_dw(c->ecx, 0x14u);
        fprintf(stderr, "[swftick] advance #%ld this=0x%08x root=0x%08x accum=%.3f",
                g_adv_n, c->ecx, root,
                (double)(*(float *)(g_mem + c->ecx + 0x448u)));
        if (root && mem_is_committed(root) && (g_adv_n % 300) == 0) {
            int k;
            fprintf(stderr, " root[");
            for (k = 0; k <= 0x60; k += 4) fprintf(stderr, "%s%08x", k ? " " : "", sn_dw(root, (uint32_t)k));
            fprintf(stderr, "]");
        }
        fprintf(stderr, "\n");
        fflush(stderr);
    }
    if (g_frm_on > 0) sn_frm(c);
    if (orig_swfadv) orig_swfadv(c);
}

static void sn_try_install(void) {
    if (g_sn_ready || g_sn_tries > 400000) return;
    g_sn_tries++;
    if (!module_fn_at(0x70502798u)) return;         /* modulo ainda nao mapeado */
    if (sn_on(&g_sn_on, "SWFNAT")) {
        int i, ok = 0;
        for (i = 0; i < SN_N; i++) {
            mod_fn o = module_fn_at(g_sn_tab[i].addr);
            g_sn_orig[i] = o;
            if (o) { module_watch(g_sn_tab[i].addr, g_sn_fn[i]); ok++; }
        }
        fprintf(stderr, "[swfnat] watches instalados: %d/%d (try=%d)\n", ok, SN_N, g_sn_tries);
        fflush(stderr);
    }
    if (sn_on(&g_iv_on, "SWFIV")) {
        orig_iv = module_fn_at(0x70598ae0u);
        if (orig_iv) { module_watch(0x70598ae0u, sn_iv);
            fprintf(stderr, "[swfiv] watch em updateIntervals 0x70598ae0 (body=%p)\n", (void*)(uintptr_t)orig_iv); }
        else fprintf(stderr, "[swfiv] 0x70598ae0 SEM corpo liftado\n");
        fflush(stderr);
    }
    if (sn_on(&g_nat4_on, "SWFNAT4")) {
        struct { uint32_t a; const char *n; mod_fn repl; } t4[4] = {
            { 0x70502798u, "updateAccountLoginFlow",   sn_nat4a },
            { 0x7050157du, "getAccountLoginFlowState", sn_nat4b },
            { 0x7050346du, "getAccountLoginFlowError", sn_nat4c },
            { 0x70503616u, "isAccountLoginFlowComplete", sn_nat4d } };
        int k;
        for (k = 0; k < 4; k++) {
            mod_fn o = module_fn_at(t4[k].a);
            g_nat4_orig[k] = o;
            if (o) { module_watch(t4[k].a, t4[k].repl);
                     fprintf(stderr, "[swfnat4] watch %s 0x%08x (body=%p)\n", t4[k].n, t4[k].a, (void*)(uintptr_t)o); }
            else fprintf(stderr, "[swfnat4] %s 0x%08x SEM corpo\n", t4[k].n, t4[k].a);
        }
        fflush(stderr);
    }
    if (sn_on(&g_adv2_on, "SWFADV2")) {
        orig_adv2 = module_fn_at(0x7058f988u);
        if (orig_adv2) { module_watch(0x7058f988u, sn_adv2);
            fprintf(stderr, "[swfadv2] watch 0x7058f988 (body=%p)\n", (void*)(uintptr_t)orig_adv2); }
        else fprintf(stderr, "[swfadv2] 0x7058f988 SEM corpo liftado\n");
        fflush(stderr);
    }
    if (sn_on(&g_spr_on, "SWFSPR")) {
        orig_spr = module_fn_at(0x7057b45du);
        if (orig_spr) { module_watch(0x7057b45du, sn_spr);
            fprintf(stderr, "[swfspr] watch sprite_instance::advance 0x7057b45d (body=%p)\n", (void*)(uintptr_t)orig_spr); }
        else fprintf(stderr, "[swfspr] 0x7057b45d SEM corpo liftado\n");
        fflush(stderr);
    }
    if (sn_on(&g_gate_on, "SWFGATE")) {
        orig_gate = module_fn_at(0x70598672u);
        if (orig_gate) { module_watch(0x70598672u, sn_gate);
            fprintf(stderr, "[swfgate] watch 0x70598672 (passo de frame do movie) body=%p\n", (void*)(uintptr_t)orig_gate); }
        else fprintf(stderr, "[swfgate] 0x70598672 SEM corpo\n");
        fflush(stderr);
    }
    if (sn_on(&g_int_on, "SWFINT")) {
        orig_setint = module_fn_at(0x7058b6bdu);
        orig_clrint = module_fn_at(0x7058b803u);
        if (orig_setint) { module_watch(0x7058b6bdu, sn_setint);
            fprintf(stderr, "[swfint] watch setInterval 0x7058b6bd (body=%p)\n", (void*)(uintptr_t)orig_setint); }
        else fprintf(stderr, "[swfint] setInterval 0x7058b6bd SEM corpo\n");
        if (orig_clrint) { module_watch(0x7058b803u, sn_clrint);
            fprintf(stderr, "[swfint] watch clearInterval 0x7058b803 (body=%p)\n", (void*)(uintptr_t)orig_clrint); }
        else fprintf(stderr, "[swfint] clearInterval 0x7058b803 SEM corpo\n");
        fflush(stderr);
    }
    g_sn_ready = 1;
}

static void sn_mml(CPU *c) {
    g_mml_n++;
    if (g_dt_on < 0) { const char *e = getenv("DTTRACE"); g_dt_on = (e && *e && *e != '0') ? 1 : 0;
        if (g_dt_on) fprintf(stderr, "[dttrace] armado em 0x4c570c (ret/dt por chamada)\n"); }
    /* (o parse do DTFIX e' feito em lp_swfnat_init: sn_on() trata qualquer
     * valor que comeca com '0' como "off", e "0.04" comeca com '0') */
    /* VCLKTICK=1: o relogio VIRTUAL do emulador (QPC/GetTickCount) so' avanca
     * em com.c a cada Present.  No front end o Present e' raro (0,13/s), entao
     * o app ve dt ~1e-5 s.  Este knob avanca o relogio tambem uma vez por
     * frame do front end (0x4c570c), que e' o experimento causal do card:
     * com o relogio andando no ritmo real, o filme e os timers do AS voltam? */
    if (sn_on(&g_vclk_on, "VCLKTICK")) { extern void vclock_tick(void); vclock_tick(); }
    if (g_dt_on) sn_dt_hit(c);
    if (g_dtfix_on && g_dtfix_val > 0.0 && mem_is_committed(c->esp + 4u))
        MRF64(c->esp + 4u) = g_dtfix_val;
    if (g_mml_n == 1) {
        g_player = sn_dw(c->ecx, 0x0cu);
        g_player_vt = (g_player && mem_is_committed(g_player)) ? sn_dw(g_player, 0) : 0;
        g_adv_addr = g_player_vt ? sn_dw(g_player_vt, 0x24u) : 0;
        fprintf(stderr, "[swftick] MainMenuLogic::update #1 this=0x%08x player=0x%08x"
                        " vt=0x%08x vt[0x24](advance)=0x%08x\n",
                c->ecx, g_player, g_player_vt, g_adv_addr);
        if (g_adv_addr && !orig_swfadv) {
            orig_swfadv = module_fn_at(g_adv_addr);
            if (orig_swfadv) {
                module_watch(g_adv_addr, sn_adv);
                fprintf(stderr, "[swftick] advance watch instalado (body=%p)\n",
                        (void *)(uintptr_t)orig_swfadv);
            } else {
                fprintf(stderr, "[swftick] advance 0x%08x SEM corpo liftado\n", g_adv_addr);
            }
        }
        fflush(stderr);
    }
    if (g_mml_n <= 5) {
        uint64_t q = 0; double d;
        q = (uint64_t)sn_dw(c->esp + 8u, 0) << 32 | sn_dw(c->esp + 4u, 0);
        memcpy(&d, &q, 8);
        g_mml_dt_sum += d;
        fprintf(stderr, "[swftick] update #%ld dt=%.6f acum=%.3f\n", g_mml_n, d, g_mml_dt_sum);
        fflush(stderr);
    }
    if (sn_on(&g_sn_on, "SWFNAT") || g_iv_on > 0 || g_int_on > 0 || g_spr_on > 0 || g_nat4_on > 0) sn_try_install();
    sn_clk_try();
    if ((g_mml_n % 2000) == 0) {
        uint32_t fp = sn_dw(0x7064a2ccu, 0);
        fprintf(stderr, "[swftick] update=%ld advance=%ld | flow=0x%08x state=%u err=0x%x\n",
                g_mml_n, g_adv_n, fp, fp ? sn_dw(fp, 0) : 0, fp ? sn_dw(fp, 4u) : 0);
        sn_dump("historico");
        fprintf(stderr, "[swfnat4] contagem: upd=%ld state=%ld err=%ld complete=%ld | "
                        "setint=%ld clrint=%ld spriteadv=%ld iv=%ld\n",
                g_nat4[0], g_nat4[1], g_nat4[2], g_nat4[3],
                g_setint_n, g_clrint_n, g_spr_n, g_iv_n);
        fflush(stderr);
    }
    /* a funcao de frame do front end e' chamada por vtable: repassa ao corpo */
    if (orig_mml) orig_mml(c);
}

/* ==================================================================== */
/* card t_7b321ef6 -- quem mata o servico de timer do ActionScript       */
/* depois de adv=4 (o setInterval do login para de rodar)                */
/*                                                                       */
/* ESTATICO (SwiffPlayer.dll; runtime = RVA + 0x60500000):               */
/*  0x7059887a = O SERVICO de intervalos.  Chamado em TODO frame por     */
/*      movie::advance 0x70598ae0, nos dois call sites 0x70598d3a e      */
/*      0x70598d4b.  Itera o registro GLOBAL 0x7064b76c (= RVA           */
/*      0x1014b76c) com begin 0x705985ef / deref 0x705980bd / incr       */
/*      0x7059807d / cmp 0x705980e8, e dispara quando                    */
/*      movie_time[this+0x24] - ent[0x38] > ent[0x34]/1000.0 (ou quando  */
/*      ent[0x38]==0, o primeiro disparo).                               */
/*      O [obj+0x2810] NAO e' o registro: e' ponteiro para o objeto vivo */
/*      do filme (vt 0x70605e2c); o registro de intervalos e' global.    */
/*  0x705980bd = deref do iterador: so' e' chamado de dentro de          */
/*      0x7059887a (2 call sites) -> cada chamada = 1 entrada visitada.  */
/*  0x70569008 = "valor -> funcao AS"; o caminho de DISPARO chama com    */
/*      retorno 0x7059898b (qualquer outro retorno e' outro uso).        */
/*  0x70587526 / 0x70587559 = os dois formatadores do log do player      */
/*      (tail-call para o callback do host em [0x7064b444]).  Todo       */
/*      diagnostico/erro do AVM1 passa por aqui.                         */
/*                                                                       */
/* SWFIVX=1 liga os 5 wrappers (symbol rename no shard + corpo _lifted). */
/* ==================================================================== */
extern void sub_7059887a_lifted(CPU *c);   /* servico de intervalos     */
extern void sub_705980bd_lifted(CPU *c);   /* deref do iterador         */
extern void sub_70569008_lifted(CPU *c);   /* valor -> funcao AS        */
extern void sub_70587526_lifted(CPU *c);   /* log printf-like do player */
extern void sub_70587559_lifted(CPU *c);   /* log string do player      */

static int  g_ivx_on = -1;
static long g_ivx_svc, g_ivx_vis, g_ivx_fire, g_ivx_fire0, g_ivx_aslog;
static long g_ivx_ascall;
static long g_ivx_lines;
static uint32_t g_ivx_movie;
static int  g_ivx_det;              /* frame detalhado (setado no servico) */

static float ivx_f32(uint32_t a, uint32_t o) {
    return (a && mem_is_committed(a + o)) ? *(float *)(g_mem + a + o) : 0.0f;
}
static int ivx_want(long a) {
    if (a <= 10) return 1;
    if (a == 12 || a == 16 || a == 20 || a == 24 || a == 32 || a == 40 ||
        a == 60 || a == 80 || a == 100) return 1;
    return (a % 400) == 0;
}

/* 0x705980bd -- visitou uma entrada do registro */
void sub_705980bd(CPU *c) {
    uint32_t e;
    sub_705980bd_lifted(c);
    e = c->eax;
    g_ivx_vis++;
    if (!g_ivx_det || g_ivx_lines > 3000) return;
    {
        float mt = ivx_f32(g_ivx_movie, 0x24u);
        float iv = ivx_f32(e, 0x34u), last = ivx_f32(e, 0x38u);
        int due = (last == 0.0f) || ((mt - last) > iv / 1000.0f);
        uint32_t cb = sn_dw(e, 0x10u);
        g_ivx_lines++;
        fprintf(stderr, "[ivd] adv=%ld ent=0x%08x id=%u f4=0x%08x f8=0x%08x "
                        "tgt=0x%08x tvt=0x%08x t8vt=0x%08x t2810=0x%08x "
                        "cb=0x%08x cbvt=0x%08x argc=%d iv=%.4f "
                        "last=%.6f mt=%.6f elapsed=%.6f due=%d\n",
                g_adv_n, e, sn_dw(e, 0), sn_dw(e, 4u), sn_dw(e, 8u),
                sn_dw(e, 0xcu), sn_dw(sn_dw(e, 0xcu), 0), sn_dw(sn_dw(e, 0xcu), 8u),
                sn_dw(sn_dw(e, 0xcu), 0x2810u),
                cb, (cb && mem_is_committed(cb)) ? sn_dw(cb, 0) : 0,
                (int)sn_dw(e, 0x20u), (double)iv, (double)last, (double)mt,
                (double)(mt - last), due);
        fflush(stderr);
    }
}

/* 0x7059887a -- o servico em si */
void sub_7059887a(CPU *c) {
    long d0 = g_ivx_vis, f0 = g_ivx_fire;
    uint32_t mv = c->ecx;
    g_ivx_svc++;
    g_ivx_movie = mv;
    g_ivx_det = ivx_want(g_adv_n) && g_ivx_lines <= 3000;
    if (g_ivx_det) {
        uint32_t t = sn_dw(mv, 0x2810u);
        g_ivx_lines++;
        fprintf(stderr, "[ivsvc] #%ld adv=%ld movie=0x%08x mvt=0x%08x mt=%.6f sub2810=0x%08x "
                        "s[0]=0x%08x s[4]=0x%08x s[8]=0x%08x s[c]=0x%08x "
                        "m2800=0x%08x m2814=0x%08x m2818=0x%08x\n",
                g_ivx_svc, g_adv_n, mv, sn_dw(mv, 0), (double)ivx_f32(mv, 0x24u), t,
                sn_dw(t, 0), sn_dw(t, 4u), sn_dw(t, 8u), sn_dw(t, 0xcu),
                sn_dw(mv, 0x2800u), sn_dw(mv, 0x2814u), sn_dw(mv, 0x2818u));
        fflush(stderr);
    }
    sub_7059887a_lifted(c);
    if (g_ivx_det) {
        g_ivx_lines++;
        fprintf(stderr, "[ivsvc]   -> visitas=%ld disparos=%ld%s\n",
                g_ivx_vis - d0, g_ivx_fire - f0,
                (g_ivx_fire - f0) > 0 ? " (FOGO)" : "");
        fflush(stderr);
    }
    if ((g_adv_n % 200) == 0) {
        fprintf(stderr, "[ivsvc] resumo adv=%ld svc=%ld vis=%ld fire=%ld "
                        "fire_sem_fn=%ld ascall=%ld | setint=%ld clrint=%ld "
                        "upd=%ld state=%ld err=%ld complete=%ld aslog=%ld\n",
                g_adv_n, g_ivx_svc, g_ivx_vis, g_ivx_fire, g_ivx_fire0, g_ivx_ascall,
                g_setint_n, g_clrint_n,
                g_nat4[0], g_nat4[1], g_nat4[2], g_nat4[3], g_ivx_aslog);
        fflush(stderr);
    }
}

/* 0x70569008 -- valor -> funcao AS; ret==0x7059898b = caminho de disparo */
static mod_fn orig_ivx_call;
static uint32_t g_ivx_fn;
static void sn_ivx_call(CPU *c) {
    if (g_ivx_fn && c->ecx == g_ivx_fn) {
        g_ivx_ascall++;
        if (g_ivx_ascall <= 60 || (g_ivx_ascall % 500) == 0) {
            fprintf(stderr, "[ivd]   AS-CALL #%ld adv=%ld fn=0x%08x\n",
                    g_ivx_ascall, g_adv_n, g_ivx_fn);
            fflush(stderr);
        }
    }
    if (orig_ivx_call) orig_ivx_call(c);
}
static void ivx_watch_call(uint32_t fnobj) {
    uint32_t vt, tgt;
    if (orig_ivx_call || !fnobj || !mem_is_committed(fnobj)) return;
    vt = MR32(fnobj);
    if (!vt || !mem_is_committed(vt + 0xcu)) return;
    tgt = MR32(vt + 0xcu);
    if (!tgt) return;
    orig_ivx_call = module_fn_at(tgt);
    if (!orig_ivx_call) {
        fprintf(stderr, "[ivd]   invoke vt[0xc]=0x%08x SEM corpo liftado\n", tgt);
        return;
    }
    module_watch(tgt, sn_ivx_call);
    fprintf(stderr, "[ivd]   watch da invocacao AS: fnobj=0x%08x vt=0x%08x vt[0xc]=0x%08x\n",
            fnobj, vt, tgt);
    fflush(stderr);
}
void sub_70569008(CPU *c) {
    uint32_t ret = mem_is_committed(c->esp) ? MR32(c->esp) : 0;
    sub_70569008_lifted(c);
    if (ret == 0x7059898bu) {
        g_ivx_fire++;
        if (!c->eax) g_ivx_fire0++;
        else { g_ivx_fn = c->eax; ivx_watch_call(c->eax); }
        if (g_ivx_det && g_ivx_lines <= 3000) {
            g_ivx_lines++;
            fprintf(stderr, "[ivd]   DISPARO adv=%ld fn=0x%08x%s\n",
                    g_adv_n, c->eax, c->eax ? "" : " (SEM FUNCAO AS)");
            fflush(stderr);
        }
    }
}

/* 0x70587526 / 0x70587559 -- funil do log do player (todo erro do AVM1) */
static void ivx_aslog(CPU *c, const char *tag) {
    uint32_t f = sn_dw(c->esp, 4u);
    const char *s = (f && mem_is_committed(f)) ? (const char *)(g_mem + f) : "";
    g_ivx_aslog++;
    if (g_ivx_aslog <= 200) {
        fprintf(stderr, "[aslog] %s adv=%ld ret=0x%08x fmt=\"%s\"\n",
                tag, g_adv_n, sn_dw(c->esp, 0), s);
        fflush(stderr);
    }
}
void sub_70587526(CPU *c) { sub_70587526_lifted(c); ivx_aslog(c, "fmt"); }
void sub_70587559(CPU *c) { sub_70587559_lifted(c); ivx_aslog(c, "str"); }

void lp_swfnat_init(void) {
    int want_tick = 0, want_nat = 0;
    want_tick = sn_on(&g_tick_on, "SWFTICK");
    want_nat  = sn_on(&g_sn_on, "SWFNAT");
    if (!want_tick && !want_nat && !sn_on(&g_frm_on, "SWFFRM") && !sn_on(&g_iv_on, "SWFIV")
        && !sn_on(&g_int_on, "SWFINT") && !sn_on(&g_spr_on, "SWFSPR")
        && !sn_on(&g_nat4_on, "SWFNAT4") && !sn_on(&g_adv2_on, "SWFADV2")
        && !sn_on(&g_dt_on, "DTTRACE")
        && !sn_on(&g_ivx_on, "SWFIVX")
        && !sn_on(&g_clk_on, "DTCLOCK") && !sn_on(&g_gate_on, "SWFGATE")
        && !sn_on(&g_vclk_on, "VCLKTICK")) return;
    /* os knobs novos precisam do tick (instalam no mesmo ponto tardio) */
    if (sn_on(&g_frm_on, "SWFFRM")) want_tick = 1;
    if (sn_on(&g_iv_on, "SWFIV") || sn_on(&g_int_on, "SWFINT")) want_tick = 1;
    if (sn_on(&g_spr_on, "SWFSPR")) want_tick = 1;
    if (sn_on(&g_nat4_on, "SWFNAT4")) want_tick = 1;
    if (sn_on(&g_adv2_on, "SWFADV2")) want_tick = 1;
    if (sn_on(&g_dt_on, "DTTRACE")) want_tick = 1;
    if (sn_on(&g_ivx_on, "SWFIVX")) {
        want_tick = 1;
        fprintf(stderr, "[ivx] wrappers: servico 0x7059887a, deref 0x705980bd, "
                        "fn-as 0x70569008, log 0x70587526/0x70587559\n");
        fflush(stderr);
    }
    { const char *e = getenv("DTFIX");
      if (e && *e) { g_dtfix_on = 1; g_dtfix_val = strtod(e, 0);
          fprintf(stderr, "[dtfix] dt forcado para %.9f s em 0x4c570c\n", g_dtfix_val);
          fflush(stderr); } }
    if (sn_on(&g_clk_on, "DTCLOCK")) want_tick = 1;
    if (sn_on(&g_gate_on, "SWFGATE")) want_tick = 1;
    if (sn_on(&g_vclk_on, "VCLKTICK")) want_tick = 1;
    if (g_dtfix_on > 0) want_tick = 1;
    orig_mml = (mod_fn)guest_fn_at_addr(0x004c570cu);
    if (!orig_mml) {
        fprintf(stderr, "[swftick] 0x4c570c (MainMenuLogic::update) NAO esta no lift do exe\n");
        fflush(stderr);
        return;
    }
    dispatch_patch(0x004c570cu, (void (*)(CPU *))sn_mml);
    fprintf(stderr, "[swftick] armado: tick=0x4c570c nativos=%d\n", want_nat ? SN_N : 0);
    fflush(stderr);
}

/* ==================================================================== */
/* card t_8cfebf32 -- contador de frame da timeline + timer do player    */
/*                                                                      */
/*  SWFFRM=1 -> a cada advance, compara os dwords do sprite raiz         */
/*      ([root+0x08], root=[player+0x14]) e imprime o que MUDA (o        */
/*      contador de frame aparece sozinho).                              */
/*  SWFIV=1  -> conta chamadas de 0x70598ae0 ("updateIntervals": na      */
/*      verdade o PROFILER do player -- strings TIMERS --- e             */
/*      "%-8s %-4.4fms"; gate em [0x7064ac01]) e despeja o vetor         */
/*      [0x7064b548]/[0x7064b54c] e o tick [0x7064ac04].                */
/*  SWFINT=1 -> conta as nativas setInterval (0x7058b6bd) e              */
/*      clearInterval (0x7058b803) do player, com argc/argv -- decide    */
/*      "intervalo registrado e nunca cancelado" x "cancelado".          */
/* ==================================================================== */
static uint32_t g_frm_root, g_frm_spr;
static uint32_t g_frm_snap[24];
static int g_frm_ok, g_frm_lines;
static long g_frm_changes; static int g_frm_dump_n;

static void sn_frm(CPU *c) {
    uint32_t root = sn_dw(c->ecx, 0x14u);
    uint32_t spr = root ? sn_dw(root, 0x08u) : 0;
    int i;
    if (!root || !mem_is_committed(root)) return;
    if (!g_frm_ok) {
        g_frm_ok = 1; g_frm_root = root; g_frm_spr = spr;
        fprintf(stderr, "[swffrm] root=0x%08x rootvt=0x%08x [root+8]=0x%08x sprtvt=0x%08x\n",
                root, sn_dw(root, 0), spr, spr ? sn_dw(spr, 0) : 0);
        fflush(stderr);
    }
    if (!spr || !mem_is_committed(spr)) return;
    for (i = 0; i < 24; i++) {
        uint32_t off = (uint32_t)i * 4u, v = sn_dw(spr, off);
        if (g_frm_lines < 400 && (g_frm_changes > 0 || i >= 0) && v != g_frm_snap[i]) {
            if (g_frm_snap[i] || g_frm_changes > 0) {
                fprintf(stderr, "[swffrm] adv=%ld sprite+0x%02x 0x%08x -> 0x%08x (int=%d)\n",
                        g_adv_n, off, g_frm_snap[i], v, (int)v);
                fflush(stderr); g_frm_lines++;
            }
            g_frm_snap[i] = v;
        }
    }
    g_frm_changes++;
    if ((g_adv_n == 200 || g_adv_n == 3000) && g_int_obj) {
        uint32_t box = sn_dw(g_int_obj, 0x2810u);
        fprintf(stderr, "[swfint] adv=%ld obj=0x%08x [+0x2810]=0x%08x box8: %08x %08x %08x %08x %08x %08x %08x %08x\n",
                g_adv_n, g_int_obj, box, sn_dw(box,0),sn_dw(box,4),sn_dw(box,8),sn_dw(box,0xc),
                sn_dw(box,0x10),sn_dw(box,0x14),sn_dw(box,0x18),sn_dw(box,0x1c));
        fflush(stderr);
    }
    /* duas fotografias completas (0x00..0x1fc) para achar o contador */
    if ((g_adv_n == 200 || g_adv_n == 2000) && g_frm_dump_n < 2) {
        uint32_t base[3]; int b;
        static const char *nm3[3] = {"root","rootp8","live770"};
        base[0] = root; base[1] = spr; base[2] = sn_dw(0x7064b770u, 0);
        for (b = 0; b < 3; b++) {
            uint32_t a;
            if (!base[b] || !mem_is_committed(base[b])) continue;
            fprintf(stderr, "[swffrmdump] adv=%ld obj=%s base=0x%08x vt=0x%08x\n",
                    g_adv_n, nm3[b], base[b], sn_dw(base[b],0));
            for (a = 0; a < 0x200; a += 16) {
                fprintf(stderr, "[swffrmdump]  +%03x: %08x %08x %08x %08x\n", a,
                        sn_dw(base[b],a), sn_dw(base[b],a+4),
                        sn_dw(base[b],a+8), sn_dw(base[b],a+0xc));
            }
        }
        g_frm_dump_n++;
        fflush(stderr);
    }
}

/* updateIntervals (profiler) */
static void sn_iv(CPU *c) {
    g_iv_n++;
    if (g_iv_n <= 3 || (g_iv_n % 600) == 0) {
        uint32_t vec = sn_dw(0x7064b548u, 0), cnt = sn_dw(0x7064b54cu, 0);
        { uint32_t g770 = sn_dw(0x7064b770u, 0), gvt = g770 ? sn_dw(g770,0) : 0;
          uint32_t sub8 = g770 ? sn_dw(g770, 8u) : 0;
          uint32_t s10  = g770 ? sn_dw(g770, 0x10u) : 0;
          uint32_t s14  = sub8 ? sn_dw(sub8, 0x14u) : 0;
          uint32_t s1014 = s10 ? sn_dw(s10, 0x14u) : 0;
          fprintf(stderr, "[swfiv] call #%ld gate[0x7064ac01]=%u tick[0x7064ac04]=%u | "
                        "[0x7064b770]=0x%08x vt=0x%08x | movie_time[this+0x24]=%.6f "
                        "last_step[0x7064b6bc]=%.6f delta=%.6f | sub8=0x%08x sub8.vt[0x14]=0x%08x "
                        "s10=0x%08x s10.vt[0x14]=0x%08x | gate_hits=%ld\n",
                g_iv_n, (unsigned)MR8(0x7064ac01u), sn_dw(0x7064ac04u, 0), g770, gvt,
                c->ecx ? (double)MRF32(c->ecx + 0x24u) : 0.0,
                (double)MRF32(0x7064b6bcu),
                c->ecx ? (double)(MRF32(c->ecx + 0x24u) - MRF32(0x7064b6bcu)) : 0.0,
                sub8, s14, s10, s1014, g_gate_n); }
        if (cnt > 0 && cnt <= 8) {
            unsigned k;
            for (k = 0; k < cnt; k++) {
                uint32_t e = sn_dw(vec, k * 4u);
                fprintf(stderr, "[swfiv]   ent[%u]=0x%08x [%08x %08x %08x %08x %08x %08x]\n", k, e,
                        sn_dw(e,0),sn_dw(e,4),sn_dw(e,8),sn_dw(e,0xc),sn_dw(e,0x10),sn_dw(e,0x14));
            }
        }
        fflush(stderr);
    }
    if (orig_iv) orig_iv(c);
}

/* setInterval / clearInterval nativos */
static void sn_setint(CPU *c) {
    g_setint_n++;
    g_int_obj = sn_dw(c->esp,4);
    if (g_setint_n <= 8) {
        fprintf(stderr, "[swfint] setInterval #%ld adv=%ld esp=%08x args: [%08x] [%08x] [%08x] [%08x]"
                        " | argv[]= %08x %08x %08x %08x\n",
                g_setint_n, g_adv_n, c->esp,
                sn_dw(c->esp,4), sn_dw(c->esp,8), sn_dw(c->esp,0xc), sn_dw(c->esp,0x10),
                sn_dw(sn_dw(c->esp,0xcu),0), sn_dw(sn_dw(c->esp,0xcu),4),
                sn_dw(sn_dw(c->esp,0xcu),8), sn_dw(sn_dw(c->esp,0xcu),0xc));
        {
            uint32_t box = sn_dw(g_int_obj, 0x2810u);
            fprintf(stderr, "[swfint]   obj=0x%08x [+0x2810]=0x%08x box8: %08x %08x %08x %08x %08x %08x %08x %08x\n",
                    g_int_obj, box, sn_dw(box,0),sn_dw(box,4),sn_dw(box,8),sn_dw(box,0xc),
                    sn_dw(box,0x10),sn_dw(box,0x14),sn_dw(box,0x18),sn_dw(box,0x1c));
        }
        fflush(stderr);
    }
    if (orig_setint) orig_setint(c);
}
static void sn_clrint(CPU *c) {
    g_clrint_n++;
    if (g_clrint_n <= 8) {
        fprintf(stderr, "[swfint] clearInterval #%ld adv=%ld args: [%08x] [%08x] [%08x]\n",
                g_clrint_n, g_adv_n, sn_dw(c->esp,4), sn_dw(c->esp,8), sn_dw(c->esp,0xc));
        fflush(stderr);
    }
    if (orig_clrint) orig_clrint(c);
}

/* sprite_instance::advance 0x7057b45d -- a timeline do display root roda?  */
static void sn_spr(CPU *c) {
    g_spr_n++;
    if (g_spr_n <= 3 || (g_spr_n % 1000) == 0) {
        uint32_t t = c->ecx;
        fprintf(stderr, "[swfspr] advance #%ld this=0x%08x +18=%d +60=%08x +64=%08x "
                        "+70=%.1f +74=%.1f +78=%d +7c=%d +80=%d +84=%d +88=%d +94=%d\n",
                g_spr_n, t, (int)sn_dw(t,0x18), sn_dw(t,0x60), sn_dw(t,0x64),
                (double)*(float*)(g_mem+t+0x70), (double)*(float*)(g_mem+t+0x74),
                (int)sn_dw(t,0x78), (int)sn_dw(t,0x7c), (int)sn_dw(t,0x80),
                (int)sn_dw(t,0x84), (int)sn_dw(t,0x88), (int)sn_dw(t,0x94));
        fflush(stderr);
    }
    if (orig_spr) orig_spr(c);
}

/* 4 nativos do bloco de login, contagem por assinatura (card t_8cfebf32)
 * (card t_7b321ef6: o cap de impressao era 3 -> "o poll so chama 3x" era
 *  artefato do probe, nao medicao.  Agora imprime ate 400 e depois 1 a cada 500.) */
static void sn_nat4_hit(int i, CPU *c) {
    g_nat4[i]++;
    if (g_nat4[i] <= 400 || (g_nat4[i] % 500) == 0)
        fprintf(stderr, "[swfnat4] HIT %d #%ld adv=%ld\n", i, g_nat4[i], g_adv_n);
    if (g_nat4_orig[i]) g_nat4_orig[i](c);
}
static void sn_nat4a(CPU *c){ sn_nat4_hit(0,c); }
static void sn_nat4b(CPU *c){ sn_nat4_hit(1,c); }
static void sn_nat4c(CPU *c){ sn_nat4_hit(2,c); }
static void sn_nat4d(CPU *c){ sn_nat4_hit(3,c); }

/* ==================================================================== */
/* card t_2d4474e4 -- item 2: por que 0x7057b45d (vt[0x14] da classe      */
/* 0x7060100c) nunca e' chamado.                                         */
/*                                                                       */
/*  SWFADV2=1 -> conta 0x7058f988 (o advance do objeto vivo               */
/*      [0x7064b770]) com endereco de retorno, e despeja os campos do      */
/*      objeto vivo ALEM de 0x1fc (0x1f8..0x300) em tres momentos, para    */
/*      ver o que falta: flag de "loaded", ponteiro de display list,       */
/*      contador de frame, etc.                                           */
/* ==================================================================== */
static void sn_adv2(CPU *c) {
    uint32_t live = sn_dw(0x7064b770u, 0);
    uint32_t t = c->ecx;
    g_adv2_n++;
    if (g_adv2_n == 1) {
        fprintf(stderr, "[swfadv2] #1 ret=0x%08x this=0x%08x vt=0x%08x | live[0x7064b770]=0x%08x livevt=0x%08x "
                        "live8=[live+8]=0x%08x\n",
                (mem_is_committed(c->esp) ? MR32(c->esp) : 0), t,
                (t && mem_is_committed(t)) ? sn_dw(t, 0) : 0, live,
                (live && mem_is_committed(live)) ? sn_dw(live, 0) : 0, sn_dw(live, 8u));
    }
    if (g_adv2_n <= 3 || (g_adv2_n % 200) == 0) {
        fprintf(stderr, "[swfadv2] #%ld this=0x%08x +f4=%d +f8=%d +fc=%d +100=%.6f +104=%d +109=%d\n",
                g_adv2_n, t, (int)sn_dw(t, 0xf4), (int)sn_dw(t, 0xf8), (int)sn_dw(t, 0xfc),
                (double)MRF32(t + 0x100u), (int)sn_dw(t, 0x104), (int)sn_dw(t, 0x109));
        fflush(stderr);
    }
    /* diferenca dos dwords 0x00..0x1fc do objeto avancado (o contador de
     * frame e' [this+0xfc] em 0x1008fadf) */
    if (t && mem_is_committed(t)) {
        int k;
        for (k = 0; k <= 0x1fc; k += 4) {
            uint32_t v = sn_dw(t, (uint32_t)k);
            if (g_adv2_snap[k / 4] != v) {
                if (g_adv2_lines < 120)
                    fprintf(stderr, "[swfadv2diff] #%ld +%03x 0x%08x -> 0x%08x (int=%d)\n",
                            g_adv2_n, k, g_adv2_snap[k / 4], v, (int)v);
                g_adv2_snap[k / 4] = v; g_adv2_lines++;
            }
        }
        fflush(stderr);
    }
    if ((g_adv2_n == 1 || g_adv2_n == 300 || g_adv2_n == 1200) && t && mem_is_committed(t)) {
        uint32_t a;
        fprintf(stderr, "[swfadv2dump] #%ld this=0x%08x vt=0x%08x\n", g_adv2_n, t, sn_dw(t, 0));
        for (a = 0xe0; a < 0x140; a += 16)
            fprintf(stderr, "[swfadv2dump]  +%03x: %08x %08x %08x %08x\n", a,
                    sn_dw(t, a), sn_dw(t, a + 4), sn_dw(t, a + 8), sn_dw(t, a + 12));
        fflush(stderr);
    }
    if (orig_adv2) orig_adv2(c);
}


/* ==================================================================== */
/* card t_2d4474e4 -- DTCLOCK=1: quem e' o relogio do front end           */
/*                                                                       */
/* Estatico (exe 0x40f8ef..0x40f90c e 0x40fae8..0x40faf4):               */
/*     now = [0x11df2c0]->vt[0x18]()      ; double em segundos            */
/*     dt  = now - [0x115cda8]            ; [0x115cda8] = now             */
/* e esse double (truncado a float) chega em 0x406eca -> 0x4c570c.        */
/* Este knob ocupa o simbolo de vt[0x18] e imprime o valor devolvido      */
/* junto com host_us() (o relogio VIRTUAL do emulador, o MESMO que o HLE  */
/* do QueryPerformanceCounter entrega) e o relogio REAL do host: e' o     */
/* teste que separa "dt vem do timer do front end alimentado pelo clock   */
/* virtual" de "dt vem de um contador de frames com unidade errada".      */
/* ==================================================================== */
static long     g_clk_n;
static uint32_t g_clk_obj, g_clk_fn;
static mod_fn   orig_clk;

static void sn_clk(CPU *c) {
    double v;
    if (orig_clk) orig_clk(c);
    v = c->st[c->top];
    g_clk_n++;
    if (g_clk_n <= 6 || (g_clk_n % 500) == 0) {
        uint64_t hu = host_us();
        struct timespec ts; double real;
        uint32_t pi = sn_dw(0x11c8a98u, 0);   /* contador de frames do app? (0x115ca98) */
        clock_gettime(CLOCK_MONOTONIC, &ts);
        real = (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
        fprintf(stderr, "[dtclock] #%ld timer=%.6f host_us=%.6f real=%.6f "
                        "last[0x115cda8]=%.6f | f(0x115ca98)=%u\n",
                g_clk_n, v, (double)hu / 1e6, real,
                (double)MRF64(0x115cda8u), pi);
        fflush(stderr);
    }
}

static void sn_clk_try(void) {
    mod_fn o;
    uint32_t vt;
    if (orig_clk || !sn_on(&g_clk_on, "DTCLOCK")) return;
    if (g_clk_tries++ > 400000) return;
    g_clk_obj = sn_dw(0x11df2c0u, 0);
    if (!g_clk_obj || !mem_is_committed(g_clk_obj)) return;
    vt = sn_dw(g_clk_obj, 0);
    if (!vt || !mem_is_committed(vt)) return;
    g_clk_fn = sn_dw(vt, 0x18u);
    if (!g_clk_fn) return;
    o = (mod_fn)guest_fn_at_addr(g_clk_fn);
    fprintf(stderr, "[dtclock] timer obj=0x%08x vt=0x%08x vt[0x18]=0x%08x body=%p\n",
            g_clk_obj, vt, g_clk_fn, (void*)(uintptr_t)o);
    if (!o) { fprintf(stderr, "[dtclock] vt[0x18] SEM corpo liftado\n"); fflush(stderr); return; }
    orig_clk = o;
    dispatch_patch(g_clk_fn, sn_clk);
    fprintf(stderr, "[dtclock] watch instalado\n");
    fflush(stderr);
}


/* card t_2d4474e4 -- SWFGATE=1: conta o "passo de frame" do movie           */
/* (0x70598672), que movie::advance 0x70598ae0 so' chama quando             */
/* movie_time - last_step > 0.5 s (0x10098e72..0x10098e90).  Prova se com   */
/* o dt corrigido o passo (e portanto 0x7057b45d) volta a rodar.            */
static void sn_gate(CPU *c) {
    uint32_t root, sub8, tgt;
    g_gate_n++;
    root = sn_dw(0x7064b770u, 0);
    sub8 = root ? sn_dw(root, 8u) : 0;
    tgt  = sub8 ? sn_dw(sub8, 0x14u) : 0;
    if (g_gate_n <= 5 || (g_gate_n % 20) == 0) {
        fprintf(stderr, "[swfgate] passo #%ld ret=0x%08x root=0x%08x sub8=0x%08x sub8.vt[0x14]=0x%08x"
                        " movie_time=%.6f last=%.6f\n",
                g_gate_n, (mem_is_committed(c->esp) ? MR32(c->esp) : 0), root, sub8, tgt,
                (c->ecx && mem_is_committed(c->ecx)) ? (double)MRF32(c->ecx + 0x24u) : 0.0,
                (mem_is_committed(0x7064b6bcu) ? (double)MRF32(0x7064b6bcu) : 0.0));
        fflush(stderr);
    }
    if (orig_gate) orig_gate(c);
}
