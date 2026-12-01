/* pool_presstop.c -- card t_f0fe5666
 *
 * Pergunta do card: "por que Present/com_census_frame para de ser chamado
 * depois de um certo frame, e quem para de chamar?"
 *
 * Instrumentos (todos com knob PRESSTOP=1, default OFF):
 *
 *   [pp] frame #N ...        entrada do FRAME do front end (0x406eca, chamado
 *                            DIRETO em 0x410113/0x410275 -> corpo renomeado
 *                            para sub_00406eca_lifted pelo build_f3d.sh).
 *                            Mostra presents/frame: se o frame continua sendo
 *                            chamado e o present nao, o laco roda e quem
 *                            desiste e' o caminho beginRender/endRender.
 *   [pp] present FROZEN ...  dispara quando 60 frames do front end passam sem
 *                            nenhum Present novo, e imprime a pilha guest do
 *                            ponto em que o frame esta' (nomes as funcoes).
 *   [pp] beginRender ...     contador + retorno de 0x4c5728 (MainMenuLogic
 *                            vt[0x2c]); ret=0 = o render do frame nao abre.
 *   [pp] endRender ...       contador de 0x4c5775 (o que chama EndFrame+Present
 *                            no renderer).  Se begin sobe e end nao, o corte
 *                            esta' entre os dois.
 *   [pp] HB t=..s ...        heartbeat de 2 s numa thread host: presents totais,
 *                            presents por thread (swap-chain x device), frames,
 *                            begin/end/load e o EIP do guest.  Depois que os
 *                            presents congelam, imprime 12 amostras de pilha
 *                            guest -> nomeia a funcao em que o laco ficou.
 */
#include "cpu.h"
#include "module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>

extern void dispatch_patch(uint32_t addr, void (*fn)(CPU*));
extern void *guest_fn_at_addr(uint32_t addr);
extern void guest_backtrace(CPU*, int);
extern CPU *bfh_cpu_ptr(void);
extern unsigned long com_present_total(void);   /* com.c: g_present_no (swap+device) */
extern unsigned long com_present_swap(void);    /* com.c: g_present   (swap-chain)   */
extern void com_present_threads(char *out, size_t n);

/* corpo do frame do front end, renomeado pelo build (chamada DIRETA) */
void sub_00406eca_lifted(CPU *c);

static int g_frames; static long l_frames;
static long g_begin, g_begin_ok, g_begin_z, g_end;

static int pp_on(void){
    static int on = -1;
    if (on < 0){ const char *v = getenv("PRESSTOP"); on = (v && *v && *v != '0') ? 1 : 0; }
    return on;
}
static uint64_t ms_now(void){
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)ts.tv_nsec / 1000000ull;
}
static void pp_line(const char *tag, const char *extra, CPU *c){
    char th[192]; com_present_threads(th, sizeof th);
    fprintf(stderr, "[pp] %s presents=%lu swap=%lu frames=%ld begin=%ld(ok=%ld ret0=%ld) end=%ld%s%s\n",
            tag, com_present_total(), com_present_swap(), l_frames,
            g_begin, g_begin_ok, g_begin_z, g_end, extra ? " " : "", extra ? extra : "");
    if (th[0]) fprintf(stderr, "[pp]    threads: %s\n", th);
    (void)c;
    fflush(stderr);
}

/* ---- 0x406eca: o frame do front end (wrapper de SIMBOLO: chamada direta) ---- */
void sub_00406eca(CPU *c){
    if (pp_on()){
        g_frames++; l_frames = g_frames;
        if (g_frames <= 3 || (g_frames % 300) == 0){
            char ex[96]; snprintf(ex, sizeof ex, "(eip=0x%08x)", c->eip);
            pp_line("frame", ex, c);
        }
        { static unsigned long last_p = 0; static int last_frame_at_p = 0, reported = 0;
          unsigned long ps = com_present_total();
          if (ps != last_p){ last_p = ps; last_frame_at_p = g_frames; reported = 0; }
          else if (!reported && (g_frames - last_frame_at_p) == 60){
              reported = 1;
              fprintf(stderr, "[pp] PRESENT FROZEN at presents=%lu: 60 frames do front end "
                              "passaram sem Present. Pilha guest deste frame (quem esta' no lugar "
                              "do present):\n", ps);
              guest_backtrace(c, 18);
              fflush(stderr); } }
    }
    sub_00406eca_lifted(c);
}

/* ---- 0x4c5728 = MainMenuLogic vt[0x2c] beginRender (ret = player+0x14 != 0) ---- */
static void (*orig_begin)(CPU*) = 0;
static void pp_begin(CPU *c){
    g_begin++;
    if (orig_begin) orig_begin(c);
    if (c->eax & 0xffu) g_begin_ok++; else g_begin_z++;
    if (pp_on() && (g_begin <= 2 || (g_begin % 100) == 0 || (!(c->eax & 0xffu) && g_begin_z <= 3))){
        char ex[64]; snprintf(ex, sizeof ex, "(begin #%ld ret=0x%08x)", g_begin, c->eax);
        pp_line("beginRender", ex, c);
    }
}

/* ---- 0x4c5775 = MainMenuLogic vt[0x34] endRender (chama EndFrame + Present) ---- */
static void (*orig_end)(CPU*) = 0;
static void pp_end(CPU *c){
    g_end++;
    if (pp_on() && (g_end <= 2 || (g_end % 100) == 0)){
        char ex[48]; snprintf(ex, sizeof ex, "(endRender #%ld)", g_end);
        pp_line("endRender", ex, c);
    }
    if (orig_end) orig_end(c);
}

/* ---- heartbeat host: a UNICA testemunha possivel quando o guest para ----
 * Cuidado medido: nanosleep relativo e' interrompido sem parar pelo bombardeio
 * de sinais do runtime (a primeira versao imprimiu 5,7 M linhas em 30 s e
 * travou a rodada).  Aqui o passo e' clock_nanosleep ABSTIME (imune a EINTR) e
 * existe um teto de linhas. */
static void *pp_hb(void *unused){
    (void)unused;
    uint64_t t0 = 0;
    unsigned long last = 0; int frozen = -1; int beats_print = 0, nlines = 0, started = 0;
    struct timespec next;
    for (;;){
        clock_gettime(CLOCK_MONOTONIC, &next);
        next.tv_sec += 2;
        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, 0) != 0) { }
        if (!pp_on()) continue;
        if (!t0) t0 = ms_now();
        if (nlines > 600) return 0;
        unsigned long ps = com_present_total();
        CPU *cc = bfh_cpu_ptr();
        if (l_frames > 0 || ps > 0) started = 1;
        if (started){
            char th[192]; com_present_threads(th, sizeof th);
            fprintf(stderr, "[pp] HB t=%.1fs presents=%lu swap=%lu frames=%ld begin=%ld(ok=%ld "
                            "ret0=%ld) end=%ld eip=0x%08x",
                    (double)(ms_now() - t0) / 1000.0, ps, com_present_swap(), l_frames,
                    g_begin, g_begin_ok, g_begin_z, g_end, cc ? cc->eip : 0u);
            /* card t_08405ee6: os singletons que o RendDX9::Init cria (0x10023951)
             * em 0x1043d07c / 0x1043d068 / 0x1043d06c — timeline por heartbeat. */
            fprintf(stderr, " | SG st=0x%08x fxc=0x%08x fxm=0x%08x",
                    mem_is_committed(0x7043d07cu) ? MR32(0x7043d07cu) : 0xDEADF00Du,
                    mem_is_committed(0x7043d068u) ? MR32(0x7043d068u) : 0xDEADF00Du,
                    mem_is_committed(0x7043d06cu) ? MR32(0x7043d06cu) : 0xDEADF00Du);
            if (th[0]) fprintf(stderr, " | %s", th);
            fprintf(stderr, "\n");
            nlines++;
            if (ps == last) frozen++; else { frozen = 0; beats_print = 0; }
            if (frozen > 0 && beats_print < 12){
                beats_print++;
                fprintf(stderr, "[pp] HB FROZEN %d beats (presents=%lu): amostra da pilha guest:\n",
                        frozen, ps);
                if (cc) guest_backtrace(cc, 16);
            }
            fflush(stderr);
        }
        last = ps;
    }
    return 0;
}

void pool_presstop_init(void){
    static int done = 0;
    if (done) return;
    done = 1;
    if (!pp_on()) { fprintf(stderr, "[pp] PRESSTOP off\n"); return; }

    /* 0x4c5728 / 0x4c5775 sao slots de vtable -> dispatch_patch os pega. */
    orig_begin = (void (*)(CPU*))guest_fn_at_addr(0x004c5728u);
    if (orig_begin) dispatch_patch(0x004c5728u, pp_begin);
    else fprintf(stderr, "[pp] beginRender 0x4c5728 NAO no fntab\n");
    orig_end = (void (*)(CPU*))guest_fn_at_addr(0x004c5775u);
    if (orig_end) dispatch_patch(0x004c5775u, pp_end);
    else fprintf(stderr, "[pp] endRender 0x4c5775 NAO no fntab\n");

    { pthread_t th; if (pthread_create(&th, 0, pp_hb, 0) == 0){ pthread_detach(th);
        fprintf(stderr, "[pp] heartbeat armed (2 s)\n"); } }
    fprintf(stderr, "[pp] PRESSTOP on: frame(0x406eca, simbolo) begin(0x4c5728) end(0x4c5775)\n");
    fflush(stderr);
}
