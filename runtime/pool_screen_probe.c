/* pool_screen_probe.c -- card t_49b00e8a
 *
 * Objetivo: dar TELA VIVA ao front end depois do join.
 *
 * Medido em t_e45b2718: o laco de frame (sub_00401078) para de chamar o frame
 * que apresenta (sub_00406eca) porque 0x4068b2() (== [0x115cdc8] != 0) passa a
 * devolver 0 quando o join zera a tela corrente.  Restaurar o ponteiro velho
 * (SCREENRESTORE=1) reabre o gate, mas a tela ja' foi liberada (draws=0).
 *
 * Este probe:
 *   SCRTRACE=1 -- instrumenta os DOIS caminhos que criam a tela:
 *        sub_004074b4 (setScreen; cria em 0x40775a via [0x11df160]->vt+0x30)
 *        sub_004195e0 (handler de evento: (0xa,3) e (0xa,9) tambem criam, em
 *                      0x419824 e 0x4196fb)
 *     loga this/args/magic [0xd3a740..748] e [0x115cdc8] antes e depois.
 *   SCREENNEW=N -- A/B: quando [0x115cdc8] volta a zero depois de ter tido uma
 *     tela viva, executa o caminho de criacao de verdade (bfh_gcall):
 *       1 = sub_004195e0(0xa, 9, 0, 0)   (bloco de 0x4196fb)
 *       2 = sub_004195e0(0xa, 3, 0, 0)   (bloco de 0x419824)
 *       3 = sub_004074b4(this, arg)      (setScreen com o arg que criou a tela
 *                                         viva antes do join)
 *     No maximo SCRNEW_MAX (8) tentativas, uma por vez que a tela aparece zero.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern uint32_t bfh_gcall(CPU *c, uint32_t fn, uint32_t this_, const uint32_t *args, int nargs);
extern unsigned long com_present_total(void);
extern void sub_004074b4_lifted(CPU *c);
extern void sub_004195e0_lifted(CPU *c);

static int g_tr = -1, g_mode = -1, g_max = -1, g_wait = -1;
static unsigned long g_set_n, g_ev_n, g_create_n, g_fail_n;
static uint32_t g_ok_this, g_ok_arg;      /* setScreen que DEIXOU tela viva */
static int g_ok_have;
static uint32_t g_last_this, g_last_arg;

static int tr_on(void){
    if (g_tr < 0){ const char *v = getenv("SCRTRACE"); g_tr = (v && *v && *v != '0'); }
    return g_tr;
}
static int mode(void){
    if (g_mode < 0){ const char *v = getenv("SCREENNEW"); g_mode = v ? atoi(v) : 0; }
    return g_mode;
}
static int max_tries(void){
    if (g_max < 0){ const char *v = getenv("SCRNEW_MAX"); g_max = v ? atoi(v) : 8; }
    return g_max;
}
static uint32_t dw(uint32_t a){ return mem_is_committed(a) ? MR32(a) : 0u; }

/* ---- setScreen (sub_004074b4): chamado DIRETO de varios shards ---- */
void sub_004074b4(CPU *c){
    uint32_t this_ = c->ecx, arg0 = MR32(c->esp + 4u);
    uint32_t before = dw(0x115cdc8u);
    g_set_n++; g_last_this = this_; g_last_arg = arg0;
    if (tr_on() && (g_set_n <= 40 || (g_set_n % 200) == 0))
        fprintf(stderr, "[scr] setScreen #%lu this=%08x arg=%08x dcdc8(before)=%08x"
                        " magic[740]=%08x [744]=%08x [748]=%08x\n",
                g_set_n, this_, arg0, before,
                dw(0xd3a740u), dw(0xd3a744u), dw(0xd3a748u));
    sub_004074b4_lifted(c);
    { uint32_t after = dw(0x115cdc8u);
      if (after && !before){ g_ok_this = this_; g_ok_arg = arg0; g_ok_have = 1; }
      if (tr_on() && (g_set_n <= 40 || (g_set_n % 200) == 0))
          fprintf(stderr, "[scr] setScreen #%lu SAIDA eax=%08x dcdc8=%08x%s\n",
                  g_set_n, c->eax, after, (after && !before) ? "  <== TELA CRIADA" : "");
    }
}

/* ---- handler de evento (sub_004195e0): (arg0=tipo, arg1=sub) ---- */
void sub_004195e0(CPU *c){
    uint32_t a0 = MR32(c->esp + 4u), a1 = MR32(c->esp + 8u);
    uint32_t before = dw(0x115cdc8u);
    g_ev_n++;
    if (tr_on() && (g_ev_n <= 60 || (g_ev_n % 200) == 0))
        fprintf(stderr, "[scr] event #%lu this=%08x tipo=%08x sub=%08x arg2=%08x dcdc8(before)=%08x\n",
                g_ev_n, c->ecx, a0, a1, MR32(c->esp + 0x10u), before);
    sub_004195e0_lifted(c);
    { uint32_t after = dw(0x115cdc8u);
      if (tr_on() && (g_ev_n <= 60 || (g_ev_n % 200) == 0))
          fprintf(stderr, "[scr] event #%lu SAIDA eax=%08x dcdc8=%08x%s\n",
                  g_ev_n, c->eax, after,
                  (after != before) ? "  <== TELA MUDOU" : "");
    }
}

/* ---- renddx9 EndFrame (0x70003738): quem chama o Present do swap chain ----
 * Medido: o Present sai SEMPRE de 0x7001e2fe (dentro do EndFrame do renddx9),
 * entao o eip nao distingue o "pump" do join do frame do front end.  O que
 * distingue e' o CHAMADOR do EndFrame: aqui logamos o endereco de retorno que
 * esta' na pilha do guest na entrada (o chamador imediato). */
extern void sub_70003738_lifted(CPU *c);
extern void sub_70006fb4_lifted(CPU *c);
static unsigned long g_rdx_n, g_rdx2_n;
static uint32_t g_rdx2_last;
void sub_70003738(CPU *c){
    uint32_t caller = MR32(c->esp);
    g_rdx_n++;
    if (tr_on() && g_rdx_n <= 400)
        fprintf(stderr, "[rdx] EndFrame #%lu this=%08x caller=0x%08x presents=%lu\n",
                g_rdx_n, c->ecx, caller, com_present_total());
    sub_70003738_lifted(c);
}
/* sub_70006fb4 = o corpo do RendDX9 que percorre a cena e chama o EndFrame;
 * o retorno na pilha e' o CHAMADOR de BFH (frame do front end x pump). */
void sub_70006fb4(CPU *c){
    uint32_t caller = MR32(c->esp);
    g_rdx2_n++;
    if (tr_on() && (g_rdx2_n <= 60 || caller != g_rdx2_last || (g_rdx2_n % 500) == 0)){
        g_rdx2_last = caller;
        fprintf(stderr, "[rdx2] scene-render #%lu this=%08x caller=0x%08x presents=%lu\n",
                g_rdx2_n, c->ecx, caller, com_present_total());
    }
    sub_70006fb4_lifted(c);
}

/* sub_00472c98 = a ENTRADA de render de cena que o PUMP do join chama (medido:
 * presents 351..400, 1 chamada por present, sempre -> sub_70006fb4).  Depois do
 * join o laco de frame do front end NAO a chama mais: e' por isso que os
 * presents pos-402 saem com 9 draws (UI) e nao 66 (mundo).  SCRRENDER=1 replay
 * a chamada (this+3 args capturados no pump) a cada N voltas do laco. */
extern void sub_00472c98_lifted(CPU *c);
static void scr_pred(CPU *c);   /* card t_220eb6a4 */
static uint32_t g_r_this, g_r_arg[3];
static int g_r_have, g_r_on = -1;
static unsigned long g_r_n, g_r_replay;
void sub_00472c98(CPU *c){
    uint32_t a0 = MR32(c->esp + 4u), a1 = MR32(c->esp + 8u), a2 = MR32(c->esp + 0xcu);
    uint32_t caller = MR32(c->esp);
    /* card t_81e9b6ed: o crash pos-join e' um STORE de pilha dentro deste corpo
     * (`mov [ebp-0x10],eax` em 0x472eae) com ebp LIXO (medido: 0x01000010, fora
     * de toda janela de pilha).  Aqui se imprime, na ENTRADA de cada chamada com
     * present >= RENDERLOG_AT, o chamador e o par esp/ebp, para separar "o guest
     * chamou com uma pilha quebrada" de "o corpo estragou a pilha no meio". */
    { static int rat = -1; static unsigned long rn = 0;
      if (rat < 0){ const char *v = getenv("RENDERLOG_AT"); rat = v ? atoi(v) : 396; }
      if ((int)com_present_total() >= rat && rn < 400){
          rn++;
          fprintf(stderr, "[rndin] #%lu caller=0x%08x this=%08x esp=%08x ebp=%08x a0=%08x a1=%08x a2=%08x presents=%lu\n",
                  rn, caller, c->ecx, c->esp, c->ebp, a0, a1, a2, com_present_total());
          fflush(stderr); } }
    { static uint32_t last_caller = 1, last_mgr = 1, last1c = 1; static unsigned long nn = 0;
      uint32_t mgr = dw(0x116f628u), v1c = dw(c->ecx + 0x1cu);
      nn++;
      if (tr_on() && (nn <= 60 || caller != last_caller || mgr != last_mgr || v1c != last1c)){
          last_caller = caller; last_mgr = mgr; last1c = v1c;
          fprintf(stderr, "[rnd] render #%lu caller=0x%08x this=%08x [+0]=%08x [+0xc]=%08x [+1c]=%08x mgr=%08x a0=%08x a1=%08x a2=%08x presents=%lu\n",
                  nn, caller, c->ecx, dw(c->ecx), dw(c->ecx + 0xcu), v1c,
                  mgr, a0, a1, a2, com_present_total());
          fflush(stderr); } }
    if (com_present_total() >= 350ul && !g_r_have){
        g_r_this = c->ecx; g_r_arg[0] = a0; g_r_arg[1] = a1; g_r_arg[2] = a2; g_r_have = 1;
        fprintf(stderr, "[rnd] capturado no pump: this=%08x a0=%08x a1=%08x a2=%08x presents=%lu\n",
                g_r_this, a0, a1, a2, com_present_total());
        fflush(stderr);
    }
    g_r_n++;
    if (tr_on() && g_r_n <= 8)
        fprintf(stderr, "[rnd] render #%lu this=%08x a0=%08x a1=%08x a2=%08x presents=%lu\n",
                g_r_n, c->ecx, a0, a1, a2, com_present_total());
    scr_pred(c);            /* card t_220eb6a4: estado [+0x50] do Game / SCRFORCE */
    { /* card t_81e9b6ed: BALANCO DE PILHA.  O crash pos-join e' um STORE de
         * pilha dentro de sub_004886b5 (chamado pelo laco do frame em 0x41008e,
         * logo depois do renderFrame) com esp=0x10000004 -- ou seja, o esp do
         * frame ja estava quebrado QUANDO ele chamou 0x4886b5.  Aqui se mede,
         * por chamada, se o corpo liftado do renderFrame devolve o esp que
         * recebeu: um DISPATCH_CALL cujo callee nao popa os proprios argumentos
         * aparece como delta != 0 (stdcall, 3 args -> tem que voltar igual). */
      uint32_t esp0 = c->esp, ebp0 = c->ebp;
      static unsigned long bad = 0;
      sub_00472c98_lifted(c);
      /* A convencao medida: o wrapper entra DEPOIS do push do retorno e o corpo
       * termina com `POP32(eip); esp += 12` -> na saida esp = esp0 + 16
       * (retorno + 3 args).  Medido em DIAG5: 05feed94 -> 05feeda4 = +16, ou
       * seja, renderFrame e' BALANCEADO; o desequilibrio NAO esta aqui. */
      if (c->esp != esp0 + 16u){
          bad++;
          if (bad <= 20)
              fprintf(stderr, "[espbal] renderFrame DEVOLVEU esp diferente: %08x -> %08x (delta %+d, esperado +16) "
                              "ebp %08x -> %08x caller=0x%08x presents=%lu\n",
                      esp0, c->esp, (int)(c->esp - esp0), ebp0, c->ebp, caller, com_present_total());
          /* ESPBALFIX=1: devolve o esp esperado (A/B: o frame seguinte volta a
           * ter pilha).  Sem o knob e' so' medicao. */
          { static int fx = -1;
            if (fx < 0){ const char *v = getenv("ESPBALFIX"); fx = (v && *v && *v != '0'); }
            if (fx){ c->esp = esp0 + 16u;
                     fprintf(stderr, "[espbal] ESPBALFIX: esp forcado de volta a %08x\n", esp0 + 16u); } }
          fflush(stderr);
      } }
}
/* ===== card t_220eb6a4: o predicado [0x116f628]->vt+0x23c ==================
 *
 * [0x116f628] e' o objeto "Game" (vt ESTATICA 0xd721b4, na .rdata da imagem),
 * o MESMO cujo vt+0x14 (0x51415e) e' o startLevel de Game::loadLevel.  O slot
 * +0x23c dessa vtable vale 0x50412e, que na imagem e'
 *
 *     0050412e: 8a 41 50   mov al,[ecx+0x50]
 *     00504131: c3         ret
 *
 * Ou seja: o "shouldRender" NAO e' um metodo gordo -- e' o GETTER do byte de
 * estado do Game em [+0x50].  O gate em sub_00472c98 (0x472ce3) so' renderiza
 * quando (al & 0x0d) != 0; medido em presents=401 esse byte vira 0 e o bloco
 * 3D inteiro e' pulado (latch [+0x1c]=1 e ret sem present).
 *
 * SCRFORCE=1 -- A/B pelo CAMPO: escreve 1 em [scr+0x50] antes do corpo liftado
 *               (o caminho do "estado in-game"), so' quando [0x115cdc8]==0.
 * SCRFORCE=2 -- A/B pelo METODO: troca o slot da vtable por uma cave e registra
 *               dispatch_patch(cave, stub que devolve 1) -- mesma tecnica do
 *               HOSTMODE (bfh_host_ret1, 0x51415e vt+0x158).
 * SCRF5TRACE=1 -- loga o valor do byte em toda mudanca (com presents/frames).
 */
static int scrforce(void){
    static int m = -1;
    if (m < 0){ const char *v = getenv("SCRFORCE"); m = v ? atoi(v) : 0; }
    return m;
}
/* SCRLEVEL=1: CAMINHO REAL.  O byte [+0x50] e' setado por
 * `ClientGameLogic::startLevel` = vt+0x14 do MESMO objeto ([0x116f628]) em
 * 0x515567 (`mov byte [ebx+0x50],1`, logo antes de `mov al,1` / ret).  Medido:
 * no join o objeto e' TROCADO (1e077d20 vt 0xd721b4 -> 56519cf0 vt 0xd7278c) e
 * o novo nasce com [+0x50]=0 porque nenhum startLevel rodou nele.  Aqui se
 * chama `vt+0x14(nome_do_nivel)` -- a mesma chamada que Game::loadLevel faz no
 * objeto antigo ([pp] LOAD entry) -- uma vez por objeto. */
static uint32_t g_lev_obj;
static void scr_call_startlevel(CPU *c, uint32_t scr, uint32_t vt){
    static uint32_t strp;
    extern uint32_t bfh_gcall(CPU*, uint32_t, uint32_t, const uint32_t*, int);
    const char *nm = getenv("SCRLEVEL_NAME");
    if (!nm || !*nm) nm = "Levels/seaside_skirmish/";
    if (!strp){
        uint32_t page = 0x0E004000u;
        size_t n = strlen(nm);
        if (n > 0x200) n = 0x200;
        mem_commit(page, 0x1000u);
        memcpy((void *)(GMEM_ + page), nm, n + 1);
        strp = page;
    }
    { uint32_t slot = (vt && mem_is_committed(vt + 0x14u)) ? MR32(vt + 0x14u) : 0u;
      uint32_t a[2]; a[0] = strp; a[1] = 0;
      uint32_t pre50 = mem_is_committed(scr + 0x50u) ? (unsigned)MR8(scr + 0x50u) : 0u;
      uint32_t pre220 = mem_is_committed(scr + 0x220u) ? (unsigned)MR8(scr + 0x220u) : 0u;
      uint32_t r = slot ? bfh_gcall(c, slot, scr, a, 1) : 0xFFFFFFFFu;
      fprintf(stderr, "[f5] STARTLEVEL vt+14=%08x this=%08x nivel=\"%s\" f50 %02x->%02x f220 %02x->%02x"
                      " -> eax=%08x presents=%lu\n",
              slot, scr, nm, pre50,
              mem_is_committed(scr + 0x50u) ? (unsigned)MR8(scr + 0x50u) : 0u,
              pre220, mem_is_committed(scr + 0x220u) ? (unsigned)MR8(scr + 0x220u) : 0u,
              r, com_present_total());
      fflush(stderr);
      g_lev_obj = scr;
    }
}
/* SCRRESTORE=1: no join o objeto de [0x116f628] e' TROCADO
 * (LevelManager/Game vt 0xd721b4, [+50]=1 -> ClientGameLogic vt 0xd7278c,
 * [+50]=0) e o renderFrame passa a dizer "nao renderizar".  Este knob guarda o
 * PRIMEIRO objeto (o que tem estado in-game) e devolve o ponteiro global para
 * ele quando o objeto muda -- A/B que isola "o objeto novo" de "o estado
 * pos-join" como causa do muro. */
static void scr_restore(CPU *c, uint32_t scr){
    static int r = -1; static uint32_t keep; static int done;
    if (r < 0){ const char *v = getenv("SCRRESTORE"); r = (v && *v && *v != '0'); }
    if (!r) return;
    if (!keep && MR8(scr + 0x50u)) keep = scr;
    if (keep && scr != keep && !done){
        MR32(0x116f628u) = keep;
        done = 1;
        fprintf(stderr, "[f5] SCRRESTORE: [0x116f628] %08x (vt %08x f50=%02x) -> %08x (vt %08x f50=%02x)"
                        " presents=%lu\n", scr, (mem_is_committed(scr)?dw(scr):0u), (unsigned)MR8(scr+0x50u),
                keep, (mem_is_committed(keep)?dw(keep):0u), (unsigned)MR8(keep+0x50u), com_present_total());
        fflush(stderr);
    }
}
static void scr_ret1(CPU *c){ uint32_t t; POP32(t); c->eip = t; c->eax = 1u; }
/* ===== card t_81e9b6ed: VIEWFIX = dar ao ClientGameLogic do join a
 * view/camera que o objeto velho tinha ==================================
 *
 * Medido (t_220eb6a4): no join [0x116f628] e' trocado por um ClientGameLogic
 * novo cujo sub-objeto de render [cgl+0xb8] nasce VAZIO:
 *
 *   pos-join  cgl=56519cf0 +b8=5651a350 | +e4=00000000 +e8=00000040 +ec=00000000
 *   pre-join  cgl=1e077c20 +b8=1e078470 | +e4=1e078580 +e8=10044e40 +ec=00000001
 *
 * Este knob fotografa o sub-objeto ANTES do join (os 0x200 primeiros bytes, que
 * cobrem o cabecalho, +e4/+e8/+ec e a cadeia +24/+40) e, no primeiro renderFrame
 * que ve o objeto NOVO, reescreve essa foto nele -- antes do corpo liftado, para
 * o A/B ser do MESMO frame.  VIEWFIX=1 copia so' os dwords de estado
 * (+e4/+e8/+ec, que sao os que o dump mostra diferentes); VIEWFIX=2 copia a foto
 * inteira 0x00..0x200 (inclui os ponteiros +24/+40, que apontam para objetos
 * filhos que NAO existem no cgl novo -- por isso e' o modo 2, o arriscado). */
#define VIEWFIX_SNAP 0x200u
static uint8_t g_view_snap[VIEWFIX_SNAP];
static uint32_t g_view_src_b8, g_view_dst_b8;
static int g_view_have;
static void scr_viewfix(CPU *c, uint32_t scr){
    static int m = -1;
    if (m < 0){ const char *v = getenv("VIEWFIX"); m = v ? atoi(v) : 0; }
    if (m <= 0) return;
    if (!mem_is_committed(scr + 0xb8u)) return;
    { uint32_t b8 = dw(scr + 0xb8u);
      if (!b8 || !mem_is_committed(b8)) return;
      if (MR8(scr + 0x50u) && !g_view_have){
          /* objeto velho (in-game): tira a foto */
          for (uint32_t i = 0; i < VIEWFIX_SNAP; i++)
              g_view_snap[i] = mem_is_committed(b8 + i) ? MR8(b8 + i) : 0u;
          g_view_src_b8 = b8; g_view_have = 1;
          fprintf(stderr, "[vf] foto da view PRE-JOIN b8=%08x +34=%08x +e4=%08x +e8=%08x +ec=%08x presents=%lu\n",
                  b8, dw(b8 + 0x34u), dw(b8 + 0xe4u), dw(b8 + 0xe8u), dw(b8 + 0xecu), com_present_total());
          fflush(stderr);
          return; }
      if (g_view_have && b8 != g_view_src_b8 && !g_view_dst_b8){
          g_view_dst_b8 = b8;
          fprintf(stderr, "[vf] VIEWFIX=%d aplicando na view NOVA b8=%08x "
                          "(antes: +34=%08x +e4=%08x +e8=%08x +ec=%08x) presents=%lu\n",
                  m, b8, dw(b8 + 0x34u), dw(b8 + 0xe4u), dw(b8 + 0xe8u), dw(b8 + 0xecu),
                  com_present_total());
          if (m >= 2){
              for (uint32_t i = 0; i < VIEWFIX_SNAP; i++)
                  if (mem_is_committed(b8 + i)) MR8(b8 + i) = g_view_snap[i];
          } else {
              MR32(b8 + 0xe4u) = (uint32_t)g_view_snap[0xe4] | ((uint32_t)g_view_snap[0xe5] << 8)
                               | ((uint32_t)g_view_snap[0xe6] << 16) | ((uint32_t)g_view_snap[0xe7] << 24);
              MR32(b8 + 0xe8u) = (uint32_t)g_view_snap[0xe8] | ((uint32_t)g_view_snap[0xe9] << 8)
                               | ((uint32_t)g_view_snap[0xea] << 16) | ((uint32_t)g_view_snap[0xeb] << 24);
              MR32(b8 + 0xecu) = (uint32_t)g_view_snap[0xec] | ((uint32_t)g_view_snap[0xed] << 8)
                               | ((uint32_t)g_view_snap[0xee] << 16) | ((uint32_t)g_view_snap[0xef] << 24);
          }
          fprintf(stderr, "[vf]   depois: +34=%08x +e4=%08x +e8=%08x +ec=%08x\n",
                  dw(b8 + 0x34u), dw(b8 + 0xe4u), dw(b8 + 0xe8u), dw(b8 + 0xecu));
          fflush(stderr); } }
}
/* ===== card t_504589ee: SCRLOADGAME=<present> — recarregar o NIVEL pelo
 * caminho REAL depois do join =============================================
 * O unico `Game::loadLevel(0x4e8f5f)` da rodada roda ANTES do join
 * (`this=0x1cb88150 level="seaside_skirmish"`, al=1).  O join troca o objeto de
 * logica e o frame cai de 66 draws para 16: se o caminho de carga do mapa for o
 * que reconstroi o mundo, chama-lo de novo no objeto do Game pos-join devolve o
 * nivel SEM tocar em desenho nenhum (nada de replay sintetico).
 *   SCRLOADGAME=<present>  dispara uma vez quando presents >= N (default off)
 *   SCRLOADGAME_NAME=...   nome do nivel (default "seaside_skirmish")
 */
static void scr_loadgame(CPU *c){
    static int at = -1, done = 0;
    if (at < 0){ const char *v = getenv("SCRLOADGAME"); at = v ? atoi(v) : 0; }
    if (!at || done) return;
    if ((unsigned long)com_present_total() < (unsigned long)at) return;
    done = 1;
    { extern void bfh_str_build(uint32_t, const char *, uint32_t);
      extern uint32_t bfh_gcall(CPU*, uint32_t, uint32_t, const uint32_t*, int);
      const char *nm = getenv("SCRLOADGAME_NAME");
      uint32_t g = dw(0x116e390u), sp, a[1], r;
      if (!nm || !*nm) nm = "seaside_skirmish";
      if (!g || !mem_is_committed(g)){
          fprintf(stderr, "[lg] LOADGAME: [0x116e390]=%08x invalido (Game nao existe) presents=%lu\n",
                  g, com_present_total()); fflush(stderr); return; }
      sp = (c->esp - 0x400u) & ~0x0fu;
      bfh_str_build(sp, nm, (uint32_t)strlen(nm));
      a[0] = sp;
      fprintf(stderr, "[lg] LOADGAME present=%lu this=%08x vt=%08x level=\"%s\" str@%08x\n",
              com_present_total(), g, (mem_is_committed(g) ? dw(g) : 0u), nm, sp);
      fflush(stderr);
      r = bfh_gcall(c, 0x004e8f5fu, g, a, 1);
      fprintf(stderr, "[lg] LOADGAME saida eax=%08x al=%u dcdc8=%08x [0x116f628]=%08x presents=%lu\n",
              r, r & 0xffu, dw(0x115cdc8u), dw(0x116f628u), com_present_total());
      fflush(stderr);
    }
}
static void scr_pred(CPU *c){
    uint32_t scr = dw(0x116f628u), vt, slot;
    int f5;
    static int tr = -1; static int last_f5 = -1; static unsigned long chg = 0;
    if (!scr || !mem_is_committed(scr + 0x50u)) return;
    vt = mem_is_committed(scr) ? dw(scr) : 0u;
    slot = (vt && mem_is_committed(vt + 0x23cu)) ? dw(vt + 0x23cu) : 0u;
    if (tr < 0){ const char *v = getenv("SCRF5TRACE"); tr = (v && *v && *v != '0'); }
    f5 = (int)MR8(scr + 0x50u);
    { static unsigned long n = 0;
      n++;
      if (tr && (f5 != last_f5 || (n % 200) == 0)){
        fprintf(stderr, "[f5] #%lu n=%lu scr=%08x vt=%08x vt+23c=%08x f50=%02x latch=%02x dcdc8=%08x presents=%lu\n",
                chg, n, scr, vt, slot, f5,
                (mem_is_committed(0x100e5f60u + 0x1cu) ? (unsigned)MR8(0x100e5f60u + 0x1cu) : 0u),
                dw(0x115cdc8u), com_present_total());
        fflush(stderr);
        if (f5 != last_f5) chg++;
        last_f5 = f5;
      } }
    { int m = scrforce();
      scr_loadgame(c);               /* card t_504589ee: recarga real do nivel */
      scr_restore(c, scr);
      scr_viewfix(c, scr);            /* card t_81e9b6ed: view/camera do join */
      { static int lv = -1;
        if (lv < 0){ const char *v = getenv("SCRLEVEL"); lv = (v && *v && *v != '0'); }
        if (lv && !dw(0x115cdc8u) && MR8(scr + 0x50u) == 0 && g_lev_obj != scr)
            scr_call_startlevel(c, scr, vt); }
      if (m && !dw(0x115cdc8u)){
          if (m == 2){
              static int done = 0;
              if (!done && vt && mem_is_committed(vt + 0x23cu)){
                  uint32_t cave = 0x0E002000u;
                  void dispatch_patch(uint32_t, void (*)(CPU *));
                  mem_commit(cave, 0x1000u);
                  dispatch_patch(cave, scr_ret1);
                  MR32(vt + 0x23cu) = cave;
                  fprintf(stderr, "[f5] SCRFORCE=2: vt=%08x slot+23c: %08x -> %08x (stub ret 1) presents=%lu\n",
                          vt, slot, cave, com_present_total());
                  fflush(stderr);
                  done = 1;
              }
          } else if (MR8(scr + 0x50u) == 0){
              MR8(scr + 0x50u) = 1;
              if (tr) { fprintf(stderr, "[f5] FORCE [+50] 0->1 scr=%08x presents=%lu\n",
                                        scr, com_present_total()); fflush(stderr); }
          }
      } }
}
/* chamado do jp_screen_guard em toda volta do laco */
void scr_replay_render(CPU *c){
    static int unl = -1; static unsigned long unl_n;
    if (unl < 0){ const char *v = getenv("SCRUNLATCH"); unl = (v && *v && *v != '0'); }
    /* SCRUNLATCH=1: o latch [+0x1c] do objeto de render (this=0x100e5f60) e' setado
     * em presents=401 e nunca mais limpo -> sub_00472c98 sai antes de renderizar.
     * Limpar o latch devolve a decisao a [0x116f628]->vt+0x23c(). */
    if (unl && g_r_have && !dw(0x115cdc8u)){
        if (dw(g_r_this + 0x1cu)){
            MR32(g_r_this + 0x1cu) = 0;
            if ((unl_n++ % 20) == 0)
                fprintf(stderr, "[rnd] UNLATCH [+1c] 1->0 this=%08x presents=%lu mgr=%08x\n",
                        g_r_this, com_present_total(), dw(0x116f628u));
        }
    }
    if (g_r_on < 0){ const char *v = getenv("SCRRENDER"); g_r_on = (v && *v && *v != '0'); }
    if (!g_r_on || !g_r_have) return;
    if (!dw(0x115cdc8u)) return;
    if ((g_r_replay++ % 20) != 0) return;
    { uint32_t r = bfh_gcall(c, 0x00472c98u, g_r_this, g_r_arg, 3);
      fprintf(stderr, "[rnd] REPLAY #%lu -> eax=%08x presents=%lu dcdc8=%08x\n",
              g_r_replay, r, com_present_total(), dw(0x115cdc8u)); fflush(stderr); }
}
int scr_try_create(CPU *c){
    int m = mode();
    static int had = 0;
    uint32_t d = dw(0x115cdc8u);
    if (g_wait < 0){ const char *v = getenv("SCRWAIT"); g_wait = v ? atoi(v) : 0; }
    if (d){ had = 1; return 0; }
    if (m <= 0 || !had) return 0;
    /* SCRWAIT=N: so' age depois que presents >= N (o pump do join carrega o
     * mapa entre 352 e 401; recriar a tela no meio aborta o load). */
    if (g_wait > 0 && com_present_total() < (unsigned long)g_wait) return 0;
    if ((int)g_create_n >= max_tries()) return 0;
    g_create_n++;
    { uint32_t ok_this = g_ok_this, ok_arg = g_ok_arg;
      uint32_t a[4]; a[0] = 0xau; a[1] = (m == 2) ? 0x3u : 0x9u; a[2] = 0; a[3] = 0;
      uint32_t r = 0;
      const char *what = "?";
      { uint32_t g = dw(0x116f628u);
        fprintf(stderr, "[scr] CREATE diag: dcdc8=%08x [0x116f628]=%08x [0x11df160]=%08x"
                        " svcvt=%08x vt30=%08x exit=%u ok_this=%08x ok_arg=%08x\n",
                d, g, dw(0x11df160u),
                (g && mem_is_committed(g)) ? dw(g) : 0u,
                (dw(0x11df160u) && mem_is_committed(dw(0x11df160u)) && mem_is_committed(dw(0x11df160u)) &&
                 mem_is_committed(dw(dw(0x11df160u)) + 0x30u)) ? dw(dw(dw(0x11df160u)) + 0x30u) : 0u,
                (unsigned)(mem_is_committed(0x1174d99u) ? MR8(0x1174d99u) : 0u),
                ok_this, ok_arg); }
      if (m == 1 || m == 2){ what = (m == 1) ? "sub_004195e0(0xa,9)" : "sub_004195e0(0xa,3)";
                             r = bfh_gcall(c, 0x4195e0u, 0, a, 4); }
      else if (m == 3 && g_ok_have){ what = "sub_004074b4(setScreen)";
                                     r = bfh_gcall(c, 0x4074b4u, ok_this, &ok_arg, 1); }
      else { fprintf(stderr, "[scr] CREATE mode=%d: sem arg de setScreen capturado (have=%d ok_arg=%08x)\n",
                     m, g_ok_have, ok_arg); return 0; }
      { uint32_t after = dw(0x115cdc8u);
        fprintf(stderr, "[scr] CREATE mode=%d try=%lu %s -> eax=%08x dcdc8=%08x%s\n",
                m, g_create_n, what, r, after, after ? "  <== TELA VIVA" : "");
        if (!after) g_fail_n++;
      }
    }
    return 1;
}
