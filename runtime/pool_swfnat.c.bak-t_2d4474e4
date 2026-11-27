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
static long g_nat4[4]; static mod_fn g_nat4_orig[4];
static void sn_nat4a(CPU *c); static void sn_nat4b(CPU *c);
static void sn_nat4c(CPU *c); static void sn_nat4d(CPU *c);
static void sn_spr(CPU *c);
static uint32_t g_player, g_player_vt, g_adv_addr;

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
    if (sn_on(&g_spr_on, "SWFSPR")) {
        orig_spr = module_fn_at(0x7057b45du);
        if (orig_spr) { module_watch(0x7057b45du, sn_spr);
            fprintf(stderr, "[swfspr] watch sprite_instance::advance 0x7057b45d (body=%p)\n", (void*)(uintptr_t)orig_spr); }
        else fprintf(stderr, "[swfspr] 0x7057b45d SEM corpo liftado\n");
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
    if ((g_mml_n % 2000) == 0) {
        fprintf(stderr, "[swftick] update=%ld advance=%ld\n", g_mml_n, g_adv_n);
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

void lp_swfnat_init(void) {
    int want_tick = 0, want_nat = 0;
    want_tick = sn_on(&g_tick_on, "SWFTICK");
    want_nat  = sn_on(&g_sn_on, "SWFNAT");
    if (!want_tick && !want_nat) return;
    /* os knobs novos precisam do tick (instalam no mesmo ponto tardio) */
    if (sn_on(&g_frm_on, "SWFFRM")) want_tick = 1;
    if (sn_on(&g_iv_on, "SWFIV") || sn_on(&g_int_on, "SWFINT")) want_tick = 1;
    if (sn_on(&g_spr_on, "SWFSPR")) want_tick = 1;
    if (sn_on(&g_nat4_on, "SWFNAT4")) want_tick = 1;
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
          fprintf(stderr, "[swfiv] call #%ld gate[0x7064ac01]=%u vec=0x%08x cnt=%u "
                        "cap=0x%08x tick=%u | [0x7064b770]=0x%08x vt=0x%08x vt[0x14]=0x%08x\n",
                g_iv_n, (unsigned)MR8(0x7064ac01u), vec, cnt,
                sn_dw(0x7064b550u, 0), sn_dw(0x7064ac04u, 0), g770, gvt,
                gvt ? sn_dw(gvt, 0x14u) : 0); }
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

/* 4 nativos do bloco de login, contagem por assinatura (card t_8cfebf32) */
static void sn_nat4_hit(int i, CPU *c) {
    g_nat4[i]++;
    if (g_nat4[i] <= 3)
        fprintf(stderr, "[swfnat4] HIT %d #%ld adv=%ld\n", i, g_nat4[i], g_adv_n);
    if (g_nat4_orig[i]) g_nat4_orig[i](c);
}
static void sn_nat4a(CPU *c){ sn_nat4_hit(0,c); }
static void sn_nat4b(CPU *c){ sn_nat4_hit(1,c); }
static void sn_nat4c(CPU *c){ sn_nat4_hit(2,c); }
static void sn_nat4d(CPU *c){ sn_nat4_hit(3,c); }
