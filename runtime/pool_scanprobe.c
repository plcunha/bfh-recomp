/* pool_scanprobe.c -- card t_a54aaa59
 *
 * O muro medido: com a UI criada pelo caminho do proprio jogo ((10,3) em
 * dispatch 420), ~180 frames depois o cliente PARA de apresentar
 * (present 602, frames 529, eip=0x7018c30f em ambos os casos).
 *
 * Medicao com gdb durante a fase congelada (artifacts_t_a54aaa59/
 * GDB_FROZEN_threads.txt) — a thread principal do guest:
 *
 *   fj_scpost_tick -> guest_call_this -> sub_008689bd (post do bus, vt+0x14)
 *   -> sub_0086875c (EventRouter) -> sub_004195e0 (ModuleGame::onMessage)
 *   -> sub_004c60b2/0x4c60c8/0x4c5b1d/0x4c5927 -> sub_008689bd (post aninhado)
 *   -> sub_0086875c -> sub_700cc008 (RendDX9) -> sub_00860609 -> sub_7018e6d5
 *   -> sub_7018d0e4 -> sub_7018c2e2 -> sub_700081ac -> sub_7000119f
 *   -> sub_700017da   <-- AQUI (loop sem fim, sem chamada nenhuma)
 *
 * sub_700017da e' o thunk `jmp 0x1001777a` com o corpo INLINEADO pelo lifter:
 *
 *   esi = arg0 (first);  if (esi == arg1) goto done;
 *   edx = *edx (chave);
 *   loop: if (*(u32*)(esi+0xc) == edx) goto done;
 *         esi = *(u32*)esi;              <- proximo
 *         if (esi != arg1) goto loop;
 *   done: *(u32*)ecx = esi;  ret 8
 *
 * E' uma caminhada de lista encadeada simples (std::_Hash/_List: achar o no
 * cuja chave em +0xc e' a pedida).  Ela so' termina quando chega no sentinela
 * arg1; se a cadeia tem ciclo (ou o sentinela nao esta' nela) o cliente gira
 * para sempre — o eip congela no ultimo retorno executado (0x7018c30f, o
 * retorno do bf_free em sub_7018c2e2) porque o laco nao faz chamada nenhuma.
 *
 * Este wrapper (knob SCANP=1, default OFF) :
 *   1. SIMULA a caminhada em C com teto de passos e deteccao de ciclo/ponteiro
 *      invalido (mesma comparacao do corpo: u32 em +0xc contra *edx).
 *   2. Loga as primeiras SCAN_DBG chamadas e TODA caminhada que nao termina,
 *      com ecx/edx/arg0/arg1, os primeiros nos (addr, next, chave+0xc) e a
 *      pilha guest.
 *   3. Quando a caminhada nao termina, NAO roda o corpo: devolve o sentinela
 *      arg1 no `*ecx` (o mesmo que "nao achou" produz) com o `ret 8` dele, e a
 *      rodada continua — e' o que permite medir se os presents voltam.
 *      SCANEMU=1 forca a emulacao sempre; SCANEMU=0 nunca emula (so diagnostica
 *      e, num ciclo, congela como antes).
 *
 * Knobs: SCANP=1 arma; SCAN_DBG=<n> chamadas logadas (default 12);
 *        SCANSTEPS=<n> teto da simulacao (default 200000);
 *        SCANWALK=<n> nos dumpados por caminhada (default 16);
 *        SCANEMU=0|1|2 (2 = emula so' quando a caminhada falha, default);
 *        SCANBT=1 pilha guest nas falhas (default 1).
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void sub_700017da_lifted(CPU *c);
extern void guest_backtrace(CPU *c, int n);

static int  s_cfg = -1, s_on = 1, s_dbg = 12, s_walk = 16, s_emu = 2, s_bt = 1, s_watch = 1;
static long s_steps_cap = 200000;
static long s_calls = 0, s_bad = 0, s_forced = 0;

static int s_rd_ok(uint32_t a)
{
    return a >= 0x10000u && a <= 0xFFFFFFC0u && mem_is_committed(a);
}
static uint32_t s_rd(uint32_t a, int *ok)
{
    if (!s_rd_ok(a)) { if (ok) *ok = 0; return 0xDEADBEEFu; }
    if (ok) *ok = 1;
    return MR32(a);
}
static void s_cfg_read(void)
{
    const char *e;
    if (s_cfg >= 0) return;
    s_cfg = 1;
    e = getenv("SCANP");      s_on  = (e && *e && *e != '0');
    e = getenv("SCAN_DBG");   if (e && *e) s_dbg = atoi(e);
    e = getenv("SCANSTEPS");  if (e && *e) s_steps_cap = atol(e);
    e = getenv("SCANWALK");   if (e && *e) s_walk = atoi(e);
    e = getenv("SCANEMU");    if (e && *e) s_emu = atoi(e);
    e = getenv("SCANBT");     if (e && *e) s_bt = (*e != '0');
    e = getenv("SCANWATCH");  if (e && *e) s_watch = (*e != '0');
    if (s_on)
        fprintf(stderr, "[scan] on: SCAN_DBG=%d SCANSTEPS=%ld SCANWALK=%d SCANEMU=%d SCANBT=%d\n",
                s_dbg, s_steps_cap, s_walk, s_emu, s_bt);
}

void sub_700017da(CPU *c)
{
    s_cfg_read();
    if (!s_on) { sub_700017da_lifted(c); return; }

    long n = s_calls++;
    /* esp aponta para o retorno; args em +4 (arg0=first) e +8 (arg1=last) */
    int ok0 = 0, ok1 = 0, okk = 0;
    uint32_t ret   = s_rd(c->esp, 0);
    uint32_t first = s_rd(c->esp + 4u, &ok0);
    uint32_t last  = s_rd(c->esp + 8u, &ok1);
    uint32_t keyp  = c->edx;
    uint32_t key   = s_rd(keyp, &okk);
    uint32_t outp  = c->ecx;

    /* ---------- simulacao da caminhada (mesma comparacao do corpo) ---------- */
    uint32_t esi = first;
    long sim = 0;
    int  bad = 0, cyc = 0;
    const char *why = 0;
    uint32_t cyc_node = 0;
    uint32_t tail = 0;          /* (t_060d786d) ultimo no' antes do sentinela */
    /* deteccao de ciclo: registro limitado dos nos ja' vistos */
    enum { SEEN_MAX = 4096 };
    static uint32_t seen[SEEN_MAX];
    int nseen = 0;

    if (!ok0) { bad = 1; why = "arg0 (first) fora de memoria"; }
    else if (!ok1) { bad = 1; why = "arg1 (last/sentinela) fora de memoria"; }
    else if (!okk) { bad = 1; why = "edx (chave) fora de memoria"; }

    while (!bad && sim < s_steps_cap) {
        if (!s_rd_ok(esi)) { bad = 1; why = "no fora de memoria commitada"; break; }
        if (esi == last) break;                       /* chegou no sentinela: nao achou */
        if (s_rd(esi + 0xcu, 0) == key) break;        /* achou a chave */
        tail = esi;                                   /* (t_060d786d) */
        for (int i = 0; i < nseen; i++) if (seen[i] == esi) { cyc = 1; cyc_node = esi; break; }
        if (cyc) { bad = 1; why = "CICLO: no repetido"; break; }
        if (nseen < SEEN_MAX) seen[nseen++] = esi;
        esi = s_rd(esi, 0);
        sim++;
    }
    if (!bad && sim >= s_steps_cap) { bad = 1; why = "SCANSTEPS esgotado"; }

    /* (card t_060d786d) caminhada SAUDAVEL: `tail` e' o no' cujo next deveria
     * ser o sentinela.  Arma o watch dinamico na pagina dele (o proximo WRITE
     * ali e' ou a ligacao legitima de um no' novo, ou a corrupcao) e registra
     * a contagem/cauda para medir o crescimento entre as telas. */
    if (s_on && s_watch) {
        if (!bad && tail) {
            extern int bfh_watch_dyn(uint32_t);
            int slot = bfh_watch_dyn(tail);
            fprintf(stderr, "[scan] call #%ld OK nodes=%d tail=%08x tail->next=%08x"
                            " sent=%08x key=%08x watch_slot=%d\n",
                    n, nseen, tail, s_rd(tail, 0), last, key, slot);
        } else if (bad) {
            extern void pool_list_ring_dump(const char *);
            static int dumped = 0;
            if (!dumped) { dumped = 1; pool_list_ring_dump("caminhada quebrada"); }
        }
    }

    int dump_it = (s_dbg > 0 && n < s_dbg) || (bad && s_bad < 24);
    if (dump_it) {
        fprintf(stderr,
                "[scan] call #%ld ret=%08x out=%08x keyp=%08x key=%08x first=%08x last=%08x"
                " sim=%ld nodes=%d %s%s\n",
                n, ret, outp, keyp, key, first, last, sim, nseen,
                bad ? "BAD=" : "ok", bad ? why : "");
        if (bad) {
            int lim = nseen < s_walk ? nseen : s_walk;
            for (int i = 0; i < lim; i++) {
                uint32_t nd = seen[i];
                fprintf(stderr, "[scan]   [%d] no=0x%08x next=0x%08x chave@0xc=0x%08x"
                                " (+0x4=%08x +0x8=%08x)\n",
                        i, nd, s_rd(nd, 0), s_rd(nd + 0xcu, 0),
                        s_rd(nd + 4u, 0), s_rd(nd + 8u, 0));
            }
            fprintf(stderr, "[scan]   parada: esi=0x%08x sim=%ld ciclo=%d why=%s\n",
                    esi, sim, cyc, why ? why : "?");
            if (s_bt) { fprintf(stderr, "[scan]   backtrace guest:\n"); guest_backtrace(c, 14); }
            fflush(stderr);
        }
    }
    if (bad) s_bad++;

    if (bad || s_emu == 1) {
        /* devolve o sentinela (arg1) como "nao achou" e faz o `ret 8` do corpo */
        if (s_emu || bad) {
            s_forced++;
            if (s_rd_ok(outp)) MR32(outp) = last;
            c->eax = outp;
            { uint32_t ra; POP32(ra); c->eip = ra; }
            c->esp += 8u;
            return;
        }
    }
    sub_700017da_lifted(c);
}
