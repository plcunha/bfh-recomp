/* pool_joinprobe.c -- card t_e45b2718
 *
 * Pergunta: por que, com o join OK (NetClient::connect=0), o cliente CONGELA em
 * present=401 e o laço de frame do front end (sub_00401078) para de chamar
 * sub_00406eca (Begin/End frame + Present)?
 *
 * Instrumento (knob JPROBE=1, default OFF):
 *   [jp] enter   -- entrada do laço de frame do front end, com o estado do
 *                   objeto dele (esi): +0x48 (bail), +0x86 (sleep 100),
 *                   +0x8c (gate do tick), +0x84, +0x104, +0xf8.
 *   [jp] bail48  -- o early-out `[esi+0x48] != 0` (o mesmo que o dispatcher usa
 *                   para encerrar o laço).
 *   [jp] sleep86 -- `[esi+0x86] == 0` => Sleep(100) antes de qualquer tick.
 *   [jp] gate8c  -- a decisão `[esi+0x8c] == 1 ? tick : spin de frame rate`.
 *   [jp] spin    -- o busy-wait de frame rate (0x40facd).
 *   [jp] switch  -- o id de evento do switch de 24 casos em 0x41036c.
 *   [jp] HB      -- resumo a cada 2 s (contadores + estado + presents).
 *
 * Tudo leitura de memória do guest + contadores; nenhuma chamada ao guest.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern unsigned long com_present_total(void);

static long g_n_enter, g_n_bail48, g_n_sleep86, g_n_gate8c, g_n_spin, g_n_switch;
static long g_last_hb_n = -1;
static int  g_on = -1;
static uint64_t g_last_hb_ms;
static int g_last_key = -1;

static int jp_on(void){
    if (g_on < 0){ const char *v = getenv("JPROBE");
                   g_on = (v && *v && *v != '0') ? 1 : 0; }
    return g_on;
}
static uint64_t ms_now(void){
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)ts.tv_nsec / 1000000ull;
}
static uint32_t dw(uint32_t a){ return mem_is_committed(a) ? MR32(a) : 0u; }
static unsigned b8(uint32_t a){ return mem_is_committed(a) ? (unsigned)MR8(a) : 0u; }

/* estado observável do objeto do front end + globais do dispatch */
static int jp_key(uint32_t esi, uint32_t ebp){
    int k = 0;
    k |= (b8(esi + 0x48u) & 1) << 0;
    k |= (b8(esi + 0x86u) & 1) << 1;
    k |= (b8(esi + 0x8cu) & 1) << 2;
    k |= (b8(esi + 0x84u) & 1) << 3;
    k |= (b8(0x10f1474u) & 1) << 4;      /* "precisa redesenhar" (limpo apos frame) */
    k |= (dw(0x115cdc8u) != 0) << 5;     /* tela atual ((10,5) zera) */
    k |= (dw(0x116e390u) != 0) << 6;      /* GameClient */
    k |= ((dw(esi + 0x104u) != 0) ? 1 : 0) << 7;
    (void)ebp;
    return k;
}

static void jp_line(const char *tag, CPU *c, uint32_t esi, const char *extra){
    fprintf(stderr, "[jp] %-8s esi=%08x ebp=%08x 48=%u 86=%u 8c=%u 84=%u 104=%08x f8=%08x"
                    " | dcdc8=%08x f1474=%u gc=%08x vt=%08x g84=%u"
                    " | presents=%lu enters=%ld bail48=%ld sleep86=%ld gate8c=%ld spin=%ld sw=%ld%s%s\n",
            tag, esi, c ? c->ebp : 0u,
            b8(esi + 0x48u), b8(esi + 0x86u), b8(esi + 0x8cu), b8(esi + 0x84u),
            dw(esi + 0x104u), dw(esi + 0xf8u),
            dw(0x115cdc8u), b8(0x10f1474u), dw(0x116e390u),
            (dw(0x116e390u) && mem_is_committed(dw(0x116e390u))) ? dw(dw(0x116e390u)) : 0u,
            b8(0x116e390u + 0x84u),
            com_present_total(), g_n_enter, g_n_bail48, g_n_sleep86, g_n_gate8c, g_n_spin, g_n_switch,
            extra ? " " : "", extra ? extra : "");
    fflush(stderr);
}

/* chamado da entrada do corpo (0x40f839, esi ja' = this) */
void jp_enter(CPU *c, uint32_t esi){
    if (!jp_on()) return;
    g_n_enter++;
    { int k = jp_key(esi, c->ebp);
      if (g_last_key != k || g_n_enter <= 8 || (g_n_enter % 120) == 0){
          g_last_key = k;
          jp_line("enter", c, esi, NULL);
      } }
}
void jp_bail48(CPU *c, uint32_t esi){
    if (!jp_on()) return;
    g_n_bail48++;
    if (g_n_bail48 <= 8 || (g_n_bail48 % 2000) == 0) jp_line("bail48", c, esi, NULL);
}
void jp_sleep86(CPU *c, uint32_t esi){
    if (!jp_on()) return;
    g_n_sleep86++;
    if (g_n_sleep86 <= 8 || (g_n_sleep86 % 2000) == 0) jp_line("sleep86", c, esi, NULL);
}
void jp_gate8c(CPU *c, uint32_t esi, unsigned val){
    if (!jp_on()) return;
    g_n_gate8c++;
    { extern void jp_hb(CPU*, uint32_t);
      char ex[48]; snprintf(ex, sizeof ex, "(8c==%u)", val);
      if (g_n_gate8c <= 8 || (g_n_gate8c % 60) == 0) jp_line("gate8c", c, esi, ex);
      jp_hb(c, esi);
      { extern void jp_screen_guard(CPU*); jp_screen_guard(c); } }
}
void jp_spin(CPU *c){
    if (!jp_on()) return;
    g_n_spin++;
    if (g_n_spin <= 3 || (g_n_spin % 200000) == 0) jp_line("spin", c, c->esi, NULL);
}
void jp_switch(CPU *c, unsigned id){
    if (!jp_on()) return;
    g_n_switch++;
    { char ex[48]; snprintf(ex, sizeof ex, "(id=%u)", id);
      /* 24 casos, ids 2..25: imprime a mudanca de id e 1 em 500 */
      static long last_id = -1;
      if ((long)id != last_id || (g_n_switch % 500) == 0){
          last_id = (long)id;
          jp_line("switch", c, c->esi, ex); } }
}
/* chamado no call site do renderFrame (0x41007f): nomeia o objeto e o alvo */
void jp_render(CPU *c, uint32_t obj, uint32_t fn){
    if (!jp_on()) return;
    static uint32_t last_obj = 0, last_fn = 0; static long n = 0;
    n++;
    if (obj == last_obj && fn == last_fn && (n % 500) != 0) return;
    last_obj = obj; last_fn = fn;
    fprintf(stderr, "[jp] render   call-site 0x41007f: obj[esi+0x18]=%08x vt=%08x fn(vt+0x1c)=%08x"
                    " | esi=%08x [esi+0x1c]=%08x [esi+0xf8]=%08x presents=%lu n=%ld\n",
            obj, (obj && mem_is_committed(obj)) ? dw(obj) : 0u, fn,
            c->esi, dw(c->esi + 0x1cu), dw(c->esi + 0xf8u), com_present_total(), n);
    fflush(stderr);
}

/* card t_e45b2718 — A/B de CAUSALIDADE: [0x115cdc8] e' o gate do frame.
 * Quando o frente-end perde a tela (0x51001f zera o campo durante o
 * LevelManager::startLevel), este guarda o ultimo valor nao-nulo e, com
 * SCREENRESTORE=1, escreve ele de volta UMA vez, na primeira volta do laco
 * seguinte.  Se presents voltar a crescer, o campo e' a causa (e nao um
 * correlato); se o processo faultar, a tela ja' tinha sido liberada. */
void jp_screen_guard(CPU *c){
    if (!jp_on()) return;
    { extern void scr_replay_render(CPU*); scr_replay_render(c); }
    { extern int scr_try_create(CPU*);
      const char *nv = getenv("SCREENNEW");
      if (nv && *nv && *nv != '0'){ scr_try_create(c); return; } }
    static int on = -1;
    if (on < 0){ const char *v = getenv("SCREENRESTORE"); on = (v && *v && *v != '0') ? 1 : 0; }
    static uint32_t last = 0;
    uint32_t cur = dw(0x115cdc8u);
    if (cur){ last = cur; return; }
    if (!last || !on) return;
    on = 0;   /* uma vez so' */
    MR32(0x115cdc8u) = last;
    fprintf(stderr, "[jp] SCREENRESTORE: [0x115cdc8] 0 -> %08x (A/B: gate do frame reaberto) presents=%lu\n",
            last, com_present_total());
    fflush(stderr);
    (void)c;
}
/* resumo periodico (chamado do spin: e' o ponto mais frequente do laço) */
void jp_hb(CPU *c, uint32_t esi){
    if (!jp_on()) return;
    uint64_t t = ms_now();
    if (g_last_hb_ms && t - g_last_hb_ms < 2000) return;
    g_last_hb_ms = t;
    jp_line("HB", c, esi, NULL);
}
