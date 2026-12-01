/* pool_oyhelpers.c -- card t_ea9ec990
 *
 * Alvo: os dois helpers que sub_701f6c0b (/Oy) chama e que devolviam esp
 * 0x6c abaixo do contrato:
 *
 *   sub_7000b6d6  (0x1000b6d6) = thunk `jmp 0x1004469b`
 *   sub_7000ab8c  (0x1000ab8c) = thunk `jmp 0x10044681`
 *
 * Medido com o trace de delta de esp (prep_oyd_trace.py + oy_chk, knob
 * OYDELTA=1) nas rodadas OYD1/OYD2: TODA chamada a esses dois volta com
 * esp_out = esp_in - 8 quando o contrato (`ret 4`) exige esp_in + 4 -- 12
 * bytes por chamada, 9 chamadas na primeira invocacao do /Oy = -108 = -0x6c,
 * os pops do epilogo do proprio /Oy leem os slots deslocados, o wrapper OYABI
 * ve "RUIM" e o cliente morre (esp=1 no __EH_epilog).
 *
 * Por que 12 bytes: o corpo real (bytes 0x1004469b / 0x10044681)
 *
 *   1004469b  push [esp+4]
 *             mov eax,[ecx+8] ; mov eax,[eax+8] ; mov edx,[eax]
 *             push [ecx+0xc] ; push eax
 *             call [edx+0x68]        ; 3 argumentos
 *             ret 4
 *
 * empilha TRES argumentos e nao os limpa: quem limpa e' o callee virtual
 * (`ret 12`).  No caminho pos-join o alvo resolvido pelo dispatch nao limpa
 * nada, os 12 bytes ficam na pilha e o `ret 4` do helper le o endereco de
 * retorno errado.  No codigo real o esp depois da chamada virtual e' uma
 * INVARIANTE: topo_dos_3_argumentos + 12.  Este lift proprio (sem o bloco
 * compartilhado 0x100446xx duplicado de outro shard) restaura a invariante --
 * e' no-op quando o callee limpa os 12 bytes, como no guest real.
 *
 * Mecanica de build: build_f3d_exe.sh renomeia as DEFINICOES sub_7000b6d6 /
 * sub_7000ab8c nos shards que as definem (0015, 0007) para *_lifted; os
 * call-sites estao em shard_0011.c (outro TU) e resolvem para ca'.
 * Knobs: OYHELP=0 roda o corpo liftado original (A/B); OYHDBG=1 nomeia vtable,
 * alvo e o desvio observado.
 *
 * NOTA medida: na primeira invocacao do /Oy o membro [[ecx+8]+8] e' 0, logo o
 * alvo virtual resolvido tambem e' 0 e o dispatch nao e' no-op nenhum (nao ha
 * corpo): os 3 argumentos empilhados NAO sao consumidos por ninguem.  E' por
 * isso que o helper precisa da invariante: no guest real o alvo existe e faz
 * `ret 12`.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>

extern void sub_7000b6d6_lifted(CPU *c);
extern void sub_7000ab8c_lifted(CPU *c);

static int m_oyhelp = -1;
static int m_oyhdbg = -1;
static long m_oyh_n = 0, m_oyh_cap = 40;
extern unsigned long com_present_total(void);

/* OYHDBG=1: (fn, ret, esp_in, esp_out, delta) no ponto exato do vazamento --
 * inclui a vtable e o alvo resolvido da chamada virtual.  esp_in e' o esp que
 * o callee ve (pre+4, o endereco de retorno ja empilhado). */
static void oyh_log(const char *fn, uint32_t ret, uint32_t vt, uint32_t tgt,
                    uint32_t pre, uint32_t esp)
{
    if (m_oyhdbg < 0) {
        const char *e = getenv("OYHDBG");
        m_oyhdbg = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("OYHCAP");
        if (e && *e) m_oyh_cap = strtol(e, NULL, 0);
    }
    if (!m_oyhdbg || m_oyh_n >= m_oyh_cap) return;
    m_oyh_n++;
    fprintf(stderr, "[oyh] #%ld pres=%lu %s ret=0x%08x vtable=0x%08x tgt=0x%08x"
                    " esp_in=0x%08x esp_out=0x%08x delta=%+ld (correto %+d)\n",
            m_oyh_n, com_present_total(), fn, ret, vt, tgt, pre + 4u, esp,
            (long)(int)(esp - (pre + 4u)), strstr(fn, "ab8c") ? 4 : 8);
}

static int oyhelp_on(void)
{
    if (m_oyhelp < 0) {
        const char *e = getenv("OYHELP");
        m_oyhelp = (e && *e == '0') ? 0 : 1;
        fprintf(stderr, "[oyhelp] OYHELP=%d\n", m_oyhelp);
    }
    return m_oyhelp;
}

void sub_7000b6d6(CPU *c)
{
    uint32_t a0, eax, edx, pre, tgt;
    if (!oyhelp_on()) { sub_7000b6d6_lifted(c); return; }
    a0  = MR32(c->esp + 4u);                  /* argumento do chamador */
    eax = MR32(c->ecx + 8u);
    eax = MR32(eax + 8u);
    edx = MR32(eax);
    PUSH32(a0);
    PUSH32(MR32(c->ecx + 0xcu));
    c->eax = eax;
    PUSH32(eax);
    pre = c->esp;                             /* topo depois dos 3 argumentos */
    tgt = MR32(edx + 0x68u);
    PUSH32(0x700446aeu);                      /* retorno do `call [edx+0x68]` */
    DISPATCH_CALL(c, tgt);
    oyh_log("sub_7000b6d6", 0x700446aeu, edx, tgt, pre, c->esp);
    c->esp = pre + 12u;                       /* invariante: 3 args consumidos */
    POP32(c->eip);
    c->esp += 4u;                             /* ret 4 */
}

void sub_7000ab8c(CPU *c)
{
    uint32_t eax, edx, pre, t, tgt;
    if (!oyhelp_on()) { sub_7000ab8c_lifted(c); return; }
    eax = MR32(c->ecx + 8u);
    eax = MR32(eax + 8u);
    edx = MR32(eax);
    PUSH32(c->esi);                           /* push esi */
    c->esi = MR8(c->esp + 8u);                /* movzx esi, byte [esp+8] */
    PUSH32(c->esi);
    PUSH32(MR32(c->ecx + 0xcu));
    pre = c->esp;                             /* topo depois dos 3 argumentos */
    PUSH32(eax);
    tgt = MR32(edx + 0x58u);
    PUSH32(0x70044697u);                      /* retorno do `call [edx+0x58]` */
    DISPATCH_CALL(c, tgt);
    oyh_log("sub_7000ab8c", 0x70044697u, edx, tgt, pre, c->esp);
    c->esp = pre + 8u;    /* ab8c empilha `push esi` (save) + 3 args: callee -> pre+8 */
    POP32(t);
    c->esi = t;                               /* pop esi */
    POP32(c->eip);
    c->esp += 4u;                             /* ret 4 */
}
