/* pool_qdraw.c -- card t_f9212d9d
 *
 * O QuadDrawer de UI (hfe::geom::QuadDrawer, vt 0x1039d828/0x1039d818/0x1039d810)
 * ja tem os 14 handles de FX (t_08405ee6). Este card pergunta ONDE a lista de
 * UI/quads se perde no caminho de join de cliente (FJAT=400), medindo os dois
 * lados do caminho em vez de supor:
 *
 *   (1) 0x101f71a1  = SUBMISSOR de quad (recebe ecx=QuadDrawer global
 *                    [0x10465940], [esp+4]=contexto/textura, [esp+8]=struct do
 *                    quad: +0x40/+0x44/+0x60/+0x64/+0x80/+0x84/+0xa0/+0xa4
 *                    sao os quatro cantos, +0x1c o "shader/page", +0x2c o id).
 *                    Ele e' chamado por 0x101f4e77 e 0x101f4edd, ambos em
 *                    sub_701f4b67 (helpers de widget 2D: x,y,w,h -> AddQuad
 *                    com o transform de tela [+0x6c..+0x78]).
 *                    Ele empilha 6 vertices de 0x2c bytes em [this+0x64] e
 *                    soma [this+0x60] += 6 (capacidade 0x6000 vertices).
 *
 *   (2) 0x101f7b5d  = QuadDrawer::Draw (slot +0x10 da vt 0x1039d828 =
 *                    +0x28 da vt 0x1039d810). Sai por [this+0x11] != 0 ou
 *                    [this+0x5c] == 0, e sem desenhar nada quando
 *                    [this+0x60] == 0. Com count > 0 chama o /Oy
 *                    (sub_701f6c0b) em 0x101f7c79 e depois o draw do device
 *                    (thunk 0x10007a13, DrawIndexedPrimitive).
 *
 * Medido por frame, sem knob ligado nada muda:
 *   QDRAW=1 -> [qdr] por quadro: entradas no Draw, quantas com count>0,
 *              vertices desenhados, e a linha de evento de cada Draw.
 *   QDADD=1 -> [qda] por quadro: chamadas do submessor, quantas com quad
 *              nao-nulo, primeiro ra (quem alimenta a lista) e os cantos.
 *
 * Nada aqui altera estado do guest: os dois wrappers so' leem a CPU antes de
 * chamar o corpo liftado.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>

extern void sub_701f7b5d_lifted(CPU *c);
extern void sub_701f71a1_lifted(CPU *c);
extern unsigned long com_present_total(void);

#define QD_GLOBAL 0x70465940u   /* [0x10465940] = QuadDrawer global do RendDX9 */

static int m_qdr = -1, m_qda = -1;
static long m_qdr_cap = 600, m_qda_cap = 600;
static long m_qdr_n = 0, m_qda_n = 0;

/* per-frame tally */
static uint32_t m_f_pres = 0xFFFFFFFFu;
static long m_f_draw_call = 0, m_f_draw_ok = 0, m_f_draw_verts = 0;
static long m_f_add_call = 0, m_f_add_ok = 0;

static int qd_frame_wanted(uint32_t p)
{
    return (p <= 5u) || ((p % 20u) == 0u);
}

static void qd_frame_close(void)
{
    if (m_f_pres == 0xFFFFFFFFu) return;
    if (m_f_draw_call || m_f_add_call) {
        if (qd_frame_wanted(m_f_pres))
            fprintf(stderr, "[qdf] present %u: draw_entries=%ld draw_with_count=%ld"
                            " verts_drawn=%ld | add_calls=%ld add_accepted=%ld"
                            " qg=0x%08x\n",
                    m_f_pres, m_f_draw_call, m_f_draw_ok, m_f_draw_verts,
                    m_f_add_call, m_f_add_ok,
                    (mem_is_committed(QD_GLOBAL) && MR32(QD_GLOBAL)) ? MR32(QD_GLOBAL) : 0u);
    }
    m_f_draw_call = m_f_draw_ok = m_f_draw_verts = 0;
    m_f_add_call = m_f_add_ok = 0;
}

static void qd_tick(void)
{
    uint32_t p = (uint32_t)com_present_total();
    if (p != m_f_pres) { qd_frame_close(); m_f_pres = p; }
}

/* primeira sequencia de enderecos de codigo na pilha: nomeia quem chama */
static void qd_chain(CPU *c)
{
    uint32_t sp = c->esp;
    int shown = 0;
    fprintf(stderr, "[qdc]    chain:");
    for (unsigned off = 0; off <= 0x180u && shown < 10; off += 4) {
        if (!mem_is_committed(sp + off)) break;
        uint32_t v = MR32(sp + off);
        if ((v >= 0x00400000u && v < 0x00a00000u) ||
            (v >= 0x70000000u && v < 0x70600000u) ||
            (v >= 0x10040000u && v < 0x100a0000u)) {
            fprintf(stderr, " +%x:0x%08x", off, v);
            shown++;
        }
    }
    fprintf(stderr, "\n");
}

void sub_701f7b5d(CPU *c)
{
    uint32_t t = c->ecx, cnt = 0, f11 = 0, f5c = 0, ra = 0, start = 0, vt = 0;
    int show = 0;

    if (m_qdr < 0) {
        const char *e = getenv("QDRAW");
        m_qdr = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("QDRAW_CAP"); if (e && *e) m_qdr_cap = strtol(e, NULL, 0);
        fprintf(stderr, "[qdr] QDRAW=%d cap=%ld\n", m_qdr, m_qdr_cap);
    }
    qd_tick();
    if (t && mem_is_committed(t + 0x60u)) {
        cnt   = MR32(t + 0x60u);
        start = MR32(t + 0x58u);
        f11   = MR8(t + 0x11u);
        f5c   = MR8(t + 0x5cu);
    }
    vt = (t && mem_is_committed(t)) ? MR32(t) : 0;
    ra = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;

    if (m_qdr) {
        m_f_draw_call++;
        if (cnt) { m_f_draw_ok++; m_f_draw_verts += (long)cnt; }
        /* loga a entrada: sempre nas primeiras vezes de cada assinatura de
         * estado, e amostra por quadro */
        if (m_qdr_n < m_qdr_cap &&
            (cnt || qd_frame_wanted(m_f_pres))) {
            static uint32_t last_sig; static int have;
            uint32_t sig = (t ^ (cnt * 2654435761u) ^ (f11 << 8) ^ (f5c << 16));
            show = (!have || sig != last_sig || qd_frame_wanted(m_f_pres));
            if (show) {
                fprintf(stderr, "[qdr] #%ld pres=%u this=0x%08x vt=0x%08x count=%u start=%u"
                                " f[+0x11]=%u f[+0x5c]=%u ra=0x%08x%s\n",
                        m_qdr_n, m_f_pres, t, vt, cnt, start, f11, f5c, ra,
                        cnt ? "" : "   <<< LISTA VAZIA (nada a desenhar)");
                if (cnt && m_qdr_n < 24) qd_chain(c);
                m_qdr_n++;
                last_sig = sig; have = 1;
            }
        }
    }

    sub_701f7b5d_lifted(c);

    if (m_qdr && cnt) {
        uint32_t cnt2 = (t && mem_is_committed(t + 0x60u)) ? MR32(t + 0x60u) : 0xDEADF00Du;
        if (m_qdr_n < m_qdr_cap && qd_frame_wanted(m_f_pres))
            fprintf(stderr, "[qdr]    pos: count[+0x60]=0x%08x start[+0x58]=%u\n",
                    cnt2, (t && mem_is_committed(t + 0x58u)) ? MR32(t + 0x58u) : 0u);
    }
}

static float qf(uint32_t a)
{
    if (!a || !mem_is_committed(a)) return -1e30f;
    return MRF32(a);
}

void sub_701f71a1(CPU *c)
{
    uint32_t t = c->ecx, sp = c->esp, a1 = 0, a2 = 0, ra = 0, cnt0 = 0;

    if (m_qda < 0) {
        const char *e = getenv("QDADD");
        m_qda = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("QDADD_CAP"); if (e && *e) m_qda_cap = strtol(e, NULL, 0);
        fprintf(stderr, "[qda] QDADD=%d cap=%ld\n", m_qda, m_qda_cap);
    }
    qd_tick();
    if (sp && mem_is_committed(sp + 8u)) { a1 = MR32(sp + 4u); a2 = MR32(sp + 8u); }
    ra = (sp && mem_is_committed(sp)) ? MR32(sp) : 0;
    if (t && mem_is_committed(t + 0x60u)) cnt0 = MR32(t + 0x60u);

    if (m_qda) {
        m_f_add_call++;
        if (a2) m_f_add_ok++;
        if (m_qda_n < m_qda_cap &&
            (m_f_add_call <= 2 || qd_frame_wanted(m_f_pres))) {
            fprintf(stderr, "[qda] #%ld pres=%u this=0x%08x ctx=0x%08x quad=0x%08x cnt0=%u ra=0x%08x\n",
                    m_qda_n, m_f_pres, t, a1, a2, cnt0, ra);
            if (a2 && mem_is_committed(a2 + 0xa8u))
                fprintf(stderr, "[qda]    xy=(%.2f,%.2f)->(%.2f,%.2f) "
                                "xy2=(%.2f,%.2f)->(%.2f,%.2f) page[+0x1c]=0x%08x id[+0x2c]=0x%08x\n",
                        (double)qf(a2 + 0x84u), (double)qf(a2 + 0x80u),
                        (double)qf(a2 + 0x44u), (double)qf(a2 + 0x40u),
                        (double)qf(a2 + 0xa4u), (double)qf(a2 + 0xa0u),
                        (double)qf(a2 + 0x64u), (double)qf(a2 + 0x60u),
                        mem_is_committed(a2 + 0x1cu) ? MR32(a2 + 0x1cu) : 0u,
                        mem_is_committed(a2 + 0x2cu) ? MR32(a2 + 0x2cu) : 0u);
            if (m_qda_n < 8) qd_chain(c);
            m_qda_n++;
        }
    }

    sub_701f71a1_lifted(c);
}
