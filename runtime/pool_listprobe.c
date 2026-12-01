/* pool_listprobe.c -- card t_060d786d
 *
 * O muro: no teardown de tela (repost de (10,3)) o RendDX9 destroi a tela
 * anterior e faz erase(key) numa _List global (0x10017f5a -> find 0x10017bc8
 * -> caminhada 0x1001777a).  A cadeia tem ~70 nos e o `next` do ULTIMO no'
 * nao chega no sentinela: vale 0xffa49987 (nao commitado) -> o pager de
 * demanda zera -> laco infinito.
 *
 * Este probe responde "QUEM ESCREVE esse next":
 *   1. envolve o _Buynode da _List (0x10008229 -> corpo 0x1001764b), que e'
 *      o UNICO ponto em que `node->next` e `node->prev` sao inicializados:
 *        node->next = _Next (arg0)   node->prev = _Prev (arg1)
 *      Se o defeito for um arg ruim, o log mostra na hora (com o valor, o
 *      container e se o valor e' um ponteiro guest plausivel).
 *   2. guarda um anel das ultimas LIST_RING operacoes (Buynode e push_back
 *      0x10009962) e o dumpa quando a caminhada quebra (chamado pelo
 *      pool_scanprobe.c) -> da' a janela exata da corrupcao.
 *   3. arma o watch dinamico (main.c: bfh_watch_dyn) na pagina do no' novo:
 *      o primeiro WRITE na pagina imprime o rip do host, que e' a funcao
 *      liftada que escreveu.
 *
 * Knobs: LISTP=1 arma (default OFF); LISTDBG=<n> imprime as n primeiras ops;
 *        LISTWATCH=0 nao arma o watch; LISTRING=<n> tamanho do anel (max 512).
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void sub_70008229_lifted(CPU *c);
extern void sub_70009962_lifted(CPU *c);
extern int  bfh_watch_dyn(uint32_t a);
extern int  mem_is_committed(uint32_t a);

static int  s_cfg = -1, s_on = 0, s_dbg = 0, s_watch = 1;
static long s_bn = 0, s_pb = 0, s_bad = 0;

#define RING_MAX 512
struct lent { char tag; uint32_t a, b, c, d; };
static struct lent s_ring[RING_MAX];
static int s_ring_n = 0, s_ring_i = 0;

static void ring_push(char tag, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    s_ring[s_ring_i].tag = tag; s_ring[s_ring_i].a = a;
    s_ring[s_ring_i].b = b;     s_ring[s_ring_i].c = c; s_ring[s_ring_i].d = d;
    s_ring_i = (s_ring_i + 1) % (s_ring_n ? s_ring_n : RING_MAX);
    if (s_ring_n < RING_MAX) s_ring_n++;
}

static int rd_ok(uint32_t a)
{
    return a >= 0x10000u && a <= 0xFFFFFFC0u && (a & 3u) == 0u && mem_is_committed(a);
}

static void cfg(void)
{
    const char *e;
    if (s_cfg >= 0) return;
    s_cfg = 1;
    e = getenv("LISTP");  s_on = (e && *e && *e != '0');
    e = getenv("LISTDBG"); if (e && *e) s_dbg = atoi(e);
    e = getenv("LISTWATCH"); if (e && *e) s_watch = (*e != '0');
    if (s_on)
        fprintf(stderr, "[list] on: LISTDBG=%d LISTWATCH=%d\n", s_dbg, s_watch);
}

/* dump do anel, chamado pelo pool_scanprobe.c quando uma caminhada nao termina */
void pool_list_ring_dump(const char *why)
{
    int n = s_ring_n < RING_MAX ? s_ring_n : RING_MAX;
    int start = (s_ring_n < RING_MAX) ? 0 : s_ring_i;
    fprintf(stderr, "[list] ring dump (%s): %d op(s), buynode=%ld pushback=%ld suspeitas=%ld\n",
            why ? why : "?", n, s_bn, s_pb, s_bad);
    for (int k = 0; k < n; k++) {
        struct lent *p = &s_ring[(start + k) % n];
        if (p->tag == 'B')
            fprintf(stderr, "[list]   B node=%08x next=%08x prev=%08x val=%08x\n",
                    p->a, p->b, p->c, p->d);
        else if (p->tag == 'P')
            fprintf(stderr, "[list]   P head=%08x val=%08x node=%08x (ecx=%08x)\n",
                    p->a, p->b, p->c, p->d);
        else
            fprintf(stderr, "[list]   %c %08x %08x %08x %08x\n", p->tag, p->a, p->b, p->c, p->d);
    }
    fflush(stderr);
}

/* _Buynode(_Next=arg0, _Prev=arg1, _Val=arg2) -> eax = no' novo */
void sub_70008229(CPU *c)
{
    cfg();
    if (!s_on) { sub_70008229_lifted(c); return; }

    uint32_t next = MR32(c->esp + 4u);
    uint32_t prev = MR32(c->esp + 8u);
    uint32_t val  = MR32(c->esp + 12u);
    long n = s_bn++;

    sub_70008229_lifted(c);
    uint32_t node = c->eax;

    int okn = rd_ok(next), okp = rd_ok(prev);
    int sus = (!okn || !okp);
    if (sus) s_bad++;
    ring_push('B', node, next, prev, val);

    if (sus || (s_dbg > 0 && n < s_dbg))
        fprintf(stderr, "[list] buynode#%ld node=%08x next=%08x(%s) prev=%08x(%s) val=%08x"
                        " -> node->next=%08x node->prev=%08x%s\n",
                n, node, next, okn ? "ok" : "RUIM", prev, okp ? "ok" : "RUIM", val,
                rd_ok(node) ? MR32(node) : 0xDEADBEEFu,
                rd_ok(node) ? MR32(node + 4u) : 0xDEADBEEFu,
                sus ? "   <<< ARG SUSPEITO" : "");

    if (s_watch && rd_ok(node)) bfh_watch_dyn(node);
}

/* push_back(ecx = lista, arg0 = _Myhead, arg1 = valor): o no' novo entra no fim */
void sub_70009962(CPU *c)
{
    cfg();
    if (!s_on) { sub_70009962_lifted(c); return; }

    uint32_t head = MR32(c->esp + 4u);
    uint32_t val  = MR32(c->esp + 8u);
    uint32_t lst  = c->ecx;
    long n = s_pb++;

    sub_70009962_lifted(c);

    /* o no' novo e' o que ficou ligado ao head: head->prev */
    uint32_t node = rd_ok(head) ? MR32(head + 4u) : 0;
    ring_push('P', head, val, node, lst);

    if (s_dbg > 0 && n < s_dbg)
        fprintf(stderr, "[list] pushback#%ld list=%08x head=%08x val=%08x -> node=%08x"
                        " node->next=%08x node->prev=%08x\n",
                n, lst, head, val, node,
                rd_ok(node) ? MR32(node) : 0xDEADBEEFu,
                rd_ok(node) ? MR32(node + 4u) : 0xDEADBEEFu);
}
