/* pool_mapwrap.c -- card t_7dd7c259
 *
 * Alvo: sub_70004f93 (RendDX9.dll, VA 0x10004f93 -> jmp 0x10041c99) = a
 * descida de std::map<std::string, ...>::find/lower_bound do MSVCP90:
 *
 *   10041c99  eax = [ecx+4]      ; ecx = o std::map, [ecx+4] = _Myhead
 *             esi = [eax+4]      ; _Myhead->_Parent = raiz
 *             edi = eax          ; edi = _Myhead (iterator "end")
 *   10041ca5  operator<(key, [esi+0xc])        ; import MSVCP90 0x1046bca0
 *             se key < no: esi = [esi+8]        ; _Right
 *             senao:       edi = esi; esi=[esi] ; _Left
 *   10041cc2  cmp BYTE [esi+0x39],0 ; je loop  ; +0x39 = _Isnil
 *   10041cc8  eax = edi ; ret 4
 *
 * Medido no card pai (t_d624f20f): com RDXFIXREG=1 o walk do RendDX9 fecha,
 * presents=351 e o processo congela AQUI sem fault nenhum -- o ponteiro vai e
 * volta em memoria commitada.
 *
 * Este wrapper:
 *   1. no PRIMEIRO conjunto de chamadas (MAPDBG=n), despeja o estado do mapa:
 *      ecx, [ecx+4], [ecx+8] (size), [_Myhead]/[+4]/[+8], os bytes +0x38/+0x39
 *      do header e da raiz, a chave ([esp+4]) e o std::string de cada no.
 *   2. SIMULA a descida em C (mesma comparacao de std::string do MSVCP90, com
 *      deteccao de ciclo e teto de passos) ANTES de rodar o corpo liftado.
 *      Se a descida nao termina (no invalido / ciclo / > MAPSTEPS passos) ele
 *      NAO roda o corpo: devolve o `edi` seguro da simulacao (o mesmo `ret 4`
 *      do original) e loga o ciclo.  Assim a rodada continua em vez de
 *      congelar, e a medicao diz exatamente onde o mapa esta quebrado.
 *      MAPEMU=1 forca a emulacao sempre; MAPEMU=0 nunca emula (so diagnostica,
 *      e nesse caso um mapa quebrado congela a rodada -- nao usar).
 *
 * Knobs: MAPDBG=<n> (default 4), MAPWALK=<n> (nos dumpados, default 24),
 *        MAPSTEPS=<n> (default 4096), MAPEMU=0|1|2, MAPBT=1 (backtrace guest)
 * Tudo OFF por padrao (pass-through puro para o corpo liftado).
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void sub_70004f93_lifted(CPU *c);
extern int  mem_is_committed(uint32_t a);
void guest_backtrace(CPU *c, int n);
/* bfh_easyweb.c: a ultima linha de .con passada por Console::execLine
 * (atualizada SEMPRE, mesmo com LINEDBG=0).  E' o que nomeia o script que
 * estava rodando quando a descida do mapa se perdeu. */
extern char g_bfh_lastline[200];

static int  m_cfg = -1, m_dbg = 4, m_walk = 24, m_emu = 0, m_bt = 1;
static long m_steps_cap = 4096;
static long m_calls = 0, m_bad = 0, m_forced = 0;
static int  m_summary = 0;

/* por mapa: quando foi a ultima chamada SAUDAVEL e quando comecou a falhar.
 * E' o que diz se o mapa estava bom antes (corrompeu no meio da rodada) ou se
 * ja nasceu quebrado (nunca teve uma chamada boa). */
#define MAPREC_MAX 256
static struct { uint32_t map; long first, last_ok, bad_n, calls; } mrec[MAPREC_MAX];
static int mrec_n = 0;

static void rec_note(uint32_t map, long n, int bad)
{
    int i;
    for (i = 0; i < mrec_n; i++) if (mrec[i].map == map) break;
    if (i == mrec_n) {
        if (mrec_n >= MAPREC_MAX) return;
        mrec[mrec_n].map = map; mrec[mrec_n].first = n;
        mrec[mrec_n].last_ok = -1; mrec[mrec_n].bad_n = 0; mrec[mrec_n].calls = 0;
        mrec_n++;
    }
    mrec[i].calls++;
    if (!bad) mrec[i].last_ok = n;
    else {
        if (mrec[i].bad_n == 0)
            fprintf(stderr, "[map] TRANSICAO mapa=0x%08x: saudavel ate call #%ld,"
                            " primeira descida quebrada em #%ld\n",
                    map, mrec[i].last_ok, n);
        mrec[i].bad_n++;
    }
}
static void rec_summary(long n)
{
    fprintf(stderr, "[map] summary calls=%ld bad=%ld forced=%ld mapas=%d\n",
            n, m_bad, m_forced, mrec_n);
    int lim = mrec_n < 16 ? mrec_n : 16;
    for (int i = 0; i < lim; i++)
        fprintf(stderr, "[map]   mapa=0x%08x calls=%ld first=#%ld last_ok=#%ld bad=%ld\n",
                mrec[i].map, mrec[i].calls, mrec[i].first, mrec[i].last_ok, mrec[i].bad_n);
}

static int rd_ok(uint32_t a)
{
    return a >= 0x10000u && a <= 0xFFFFFFC0u && mem_is_committed(a);
}
static uint32_t RD(uint32_t a, int *ok)
{
    if (!rd_ok(a)) { if (ok) *ok = 0; return 0xDEADBEEFu; }
    if (ok) *ok = 1;
    return MR32(a);
}
static uint8_t RB(uint32_t a) { return rd_ok(a) ? MR8(a) : 0xEE; }

static void cfg(void)
{
    const char *e;
    if (m_cfg >= 0) return;
    e = getenv("MAPDBG");   if (e && *e) m_dbg = atoi(e);
    e = getenv("MAPWALK");  if (e && *e) m_walk = atoi(e);
    e = getenv("MAPSTEPS"); if (e && *e) m_steps_cap = atol(e);
    e = getenv("MAPEMU");   if (e && *e) m_emu = atoi(e);
    e = getenv("MAPBT");    if (e && *e && *e != '0') m_bt = 1;
    e = getenv("MAPSUMMARY"); if (e && *e && *e != '0') m_summary = 1;
    m_cfg = 1;
    fprintf(stderr, "[map] cfg: MAPDBG=%d MAPWALK=%d MAPSTEPS=%ld MAPEMU=%d MAPBT=%d MAPSUMMARY=%d\n",
            m_dbg, m_walk, m_steps_cap, m_emu, m_bt, m_summary);
}

/* std::string do guest: este exe usa o layout de ITERADOR DEBUG (mencionado em
 * msvcp_str.c:695): _Myproxy @+0, _Bx (16 B) @+4, _Mysize @+0x14, _Myres @+0x18
 * -> 28 bytes.  Confirmado nos nos do mapa: node 0x3c = key@0xc (0x1c) +
 * valor (0x10) + _Color@0x38 + _Isnil@0x39. */
#define STR_SIZE(s) MR32((s) + 0x14u)
#define STR_RES(s)  MR32((s) + 0x18u)
#define STR_DATA(s) ((STR_RES(s) <= 0xfu) ? ((s) + 4u) : MR32((s) + 4u))

/* Copia ate `cap-1` bytes imprimiveis para out.  Devolve o tamanho. */
static uint32_t str_at(uint32_t s, char *out, int cap)
{
    uint32_t sz, p;
    int n = 0;
    out[0] = 0;
    if (!rd_ok(s + 0x1cu)) { snprintf(out, cap, "<sem-mem>"); return 0; }
    sz = STR_SIZE(s);
    p  = STR_DATA(s);
    if (sz > (1u << 20)) { snprintf(out, cap, "<size=0x%x>", sz); return sz; }
    if (!rd_ok(p) || !rd_ok(p + sz)) { snprintf(out, cap, "<ptr=0x%08x sz=%u>", p, sz); return sz; }
    for (uint32_t i = 0; i < sz && n < cap - 1; i++) {
        uint8_t ch = MR8(p + i);
        out[n++] = (ch >= 0x20 && ch < 0x7f) ? (char)ch : '.';
    }
    out[n] = 0;
    return sz;
}

/* std::operator<(const string&, const string&) como o MSVCP90 faz:
 * compare() lexicografico por char_traits<char> (unsigned), sem truncar. */
static int str_lt(uint32_t a, uint32_t b)
{
    uint32_t la, lb, pa, pb, n;
    if (!rd_ok(a + 0x1cu) || !rd_ok(b + 0x1cu)) return 0;
    la = STR_SIZE(a); lb = STR_SIZE(b);
    if (la > (1u << 20) || lb > (1u << 20)) return 0;
    pa = STR_DATA(a); pb = STR_DATA(b);
    if (!rd_ok(pa) || !rd_ok(pb) || !rd_ok(pa + la) || !rd_ok(pb + lb)) return 0;
    n = la < lb ? la : lb;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t x = MR8(pa + i), y = MR8(pb + i);
        if (x != y) return x < y;
    }
    return la < lb;
}

void sub_70004f93(CPU *c)
{
    cfg();
    long n = m_calls++;

    uint32_t map = c->ecx;
    int ok = 0;
    uint32_t hdr  = RD(map + 4u, &ok);
    uint32_t size = RD(map + 8u, 0);
    uint32_t root = ok ? RD(hdr + 4u, 0) : 0xDEADBEEFu;
    uint32_t key  = RD(c->esp + 4u, &ok);

    if (!ok) {
        /* pilha fora do esperado: repassa sem tocar em nada */
        sub_70004f93_lifted(c);
        return;
    }

    /* ---------- simulacao da descida (mesma logica do corpo) ---------- */
    uint32_t esi = root, edi = hdr;
    long sim = 0;
    int  bad = 0;
    const char *badwhy = 0;
    uint32_t cyc_at = 0;
    /* detectar ciclo: registro dos ultimos nos (bounded) */
    uint32_t seen[512];
    int nseen = 0;

    if (!rd_ok(hdr)) { bad = 1; badwhy = "map+4 (_Myhead) fora de memoria"; }
    else if (!rd_ok(root)) { bad = 1; badwhy = "_Myhead+4 (raiz) fora de memoria"; }

    while (!bad && sim < m_steps_cap) {
        if (!rd_ok(esi)) { bad = 1; badwhy = "no fora de memoria commitada"; break; }
        if (RB(esi + 0x39u) != 0) break;               /* _Isnil: achou */
        /* ciclo exato (mesmo no duas vezes) */
        int dup = 0;
        for (int i = 0; i < nseen; i++) if (seen[i] == esi) { dup = 1; break; }
        if (dup) { bad = 1; badwhy = "CICLO: no repetido"; cyc_at = esi; break; }
        if (nseen < (int)(sizeof seen / sizeof seen[0])) seen[nseen++] = esi;
        if (str_lt(key, esi + 0xcu)) esi = RD(esi + 8u, 0);
        else { edi = esi; esi = RD(esi, 0); }
        sim++;
    }
    if (!bad && sim >= m_steps_cap) { bad = 1; badwhy = "MAPSTEPS esgotado"; }
    if (sim > 0 && sim < m_steps_cap && !bad && !rd_ok(esi)) { bad = 1; badwhy = "no final invalido"; }

    int dump_it = (m_dbg > 0 && n < m_dbg) || (bad && m_bad < 20);
    if (dump_it) {
        char ks[96];
        str_at(key, ks, sizeof ks);
        fprintf(stderr,
            "[map] call #%ld map=0x%08x hdr=0x%08x size=%u root=0x%08x"
            " hdr[0]=0x%08x hdr[4]=0x%08x hdr[8]=0x%08x"
            " hdr+38=%02x hdr+39=%02x root+38=%02x root+39=%02x"
            " key=0x%08x \"%s\" sim=%ld %s%s\n",
            n, map, hdr, size, root,
            RD(hdr, 0), RD(hdr + 4u, 0), RD(hdr + 8u, 0),
            RB(hdr + 0x38u), RB(hdr + 0x39u), RB(root + 0x38u), RB(root + 0x39u),
            key, ks, sim, bad ? "BAD=" : "ok", bad ? badwhy : "");
        /* primeiros nos do caminho */
        int lim = m_walk < nseen ? m_walk : nseen;
        for (int i = 0; i < lim; i++) {
            uint32_t nd = seen[i];
            char ns[96]; str_at(nd + 0xcu, ns, sizeof ns);
            fprintf(stderr, "[map]   [%d] no=0x%08x L=0x%08x P=0x%08x R=0x%08x"
                            " +38=%02x +39=%02x keysz=%u keyres=%u data=0x%08x \"%s\"\n",
                    i, nd, RD(nd, 0), RD(nd + 4u, 0), RD(nd + 8u, 0),
                    RB(nd + 0x38u), RB(nd + 0x39u),
                    rd_ok(nd + 0x1cu) ? STR_SIZE(nd + 0xcu) : 0,
                    rd_ok(nd + 0x1cu) ? STR_RES(nd + 0xcu) : 0,
                    rd_ok(nd + 0x1cu) ? STR_DATA(nd + 0xcu) : 0, ns);
        }
        if (bad) {
            fprintf(stderr, "[map]   parada: esi=0x%08x edi=0x%08x sim=%ld why=%s\n",
                    esi, edi, sim, badwhy ? badwhy : "?");
            fprintf(stderr, "[map]   ultima linha .con: \"%s\"\n", g_bfh_lastline);
            if (m_bt) { fprintf(stderr, "[map]   backtrace guest:\n"); guest_backtrace(c, 12); }
        }
    }
    if (bad) m_bad++;
    rec_note(map, n, bad);
    if (m_summary && (n % 2000) == 0) rec_summary(n);

    if (bad || m_emu == 1) {
        /* toma conta: devolve `edi` como o corpo faria, com o `ret 4` dele.
         * Nao mexe em esi/edi/ebx do chamador (o corpo os preserva). */
        m_forced++;
        c->eax = edi;
        { uint32_t ra; POP32(ra); c->eip = ra; }
        c->esp += 4u;
        return;
    }

    sub_70004f93_lifted(c);
}

/* =====================================================================
 * (card t_7dd7c259) Quem entrega o mapa errado: rastreio do `this`.
 *
 * Medido: a descida quebra com map=0x6562209c ("\x9c be" de texto) e a chave
 * valida "Shared_SurroundingTerrain".  O mapa e' `[F.this+0x28]`, e F
 * (sub_70005c81 = corpo em 0x10040bb3) recebeu `ecx = [esi+0x1b0]` de
 * sub_70126a0b.  estes dois wrappers (THISDBG=1) dizem se o membro +0x1b0 ja'
 * chega podre ou se algo entre a entrada e a chamada o destroi (callee-saved
 * perdido no lift, que foi a causa raiz do card pai t_d624f20f).
 * ===================================================================== */
extern void sub_70126a0b_lifted(CPU *c);
extern void sub_70005c81_lifted(CPU *c);
static int  m_this = -1;
static long m_this_n = 0, m_f_n = 0;

static int this_on(void)
{
    if (m_this < 0) {
        const char *e = getenv("THISDBG");
        m_this = (e && *e && *e != '0') ? 1 : 0;
        if (m_this) fprintf(stderr, "[this] THISDBG on\n");
    }
    return m_this;
}

void sub_70126a0b(CPU *c)
{
    if (this_on() && m_this_n < 24) {
        uint32_t o = c->esi;
        uint32_t p = rd_ok(o + 0x1b0u) ? MR32(o + 0x1b0u) : 0xDEAD0001u;
        fprintf(stderr, "[this] sub_70126a0b #%ld this=0x%08x [this]=0x%08x"
                        " [this+0x1b0]=0x%08x (%s) [this+0x25c]=0x%08x\n",
                m_this_n, o, rd_ok(o) ? MR32(o) : 0xDEAD0002u, p,
                rd_ok(p) ? "committed" : "NAO COMMITADO",
                rd_ok(o + 0x25cu) ? MR32(o + 0x25cu) : 0xDEAD0003u);
        m_this_n++;
    }
    sub_70126a0b_lifted(c);
}

void sub_70005c81(CPU *c)
{
    if (this_on() && m_f_n < 24) {
        uint32_t t = c->ecx;
        fprintf(stderr, "[this] sub_70005c81 #%ld this=0x%08x map=0x%08x"
                        " [map]=0x%08x [map+4]=0x%08x [map+8]=0x%08x\n",
                m_f_n, t, t + 0x28u,
                rd_ok(t + 0x28u) ? MR32(t + 0x28u) : 0xDEAD0004u,
                rd_ok(t + 0x2cu) ? MR32(t + 0x2cu) : 0xDEAD0005u,
                rd_ok(t + 0x30u) ? MR32(t + 0x30u) : 0xDEAD0006u);
        m_f_n++;
    }
    sub_70005c81_lifted(c);
}

/* (card t_7dd7c259) sub_70126b50 = o chamador direto de sub_70126a0b (metodo do
 * MESMO this: `c->ecx = c->esi; call sub_70126a0b`).  Medido: o this que chega
 * aqui e' 0x7036eaa8, um endereco de .rdata (a vtable da classe!), e dali sai
 * [this+0x1b0] = texto.  Este wrapper diz QUAL call site entregou o vtable como
 * this: imprime o endereco de retorno ([esp] na entrada) e o ecx.
 * Knob: THIS2DBG=1. */
extern void sub_70126b50_lifted(CPU *c);
static int terr_on(void);
static int  m_this2 = -1;
static long m_this2_n = 0;

void sub_70126b50(CPU *c)
{
    if (m_this2 < 0) {
        const char *e = getenv("THIS2DBG");
        m_this2 = (e && *e && *e != '0') ? 1 : 0;
        if (m_this2) fprintf(stderr, "[this2] THIS2DBG on\n");
    }
    if (m_this2 && m_this2_n < 32) {
        uint32_t ra = rd_ok(c->esp) ? MR32(c->esp) : 0xDEAD0007u;
        uint32_t t = c->ecx;
        int sect = (t >= 0x702c8000u && t < 0x70429000u) ? 1 :
                   (t >= 0x70001000u && t < 0x702c8000u) ? 2 :
                   (t >= 0x70429000u && t < 0x7046b000u) ? 3 :
                   (t >= 0x10000000u && t < 0x40000000u) ? 4 : 0;
        fprintf(stderr, "[this2] sub_70126b50 #%ld ret=0x%08x this=0x%08x %s"
                        " [this]=0x%08x esp=0x%08x ebp=0x%08x\n",
                m_this2_n, ra, t,
                sect == 1 ? "RDATA" : sect == 2 ? "TEXT" : sect == 3 ? "DATA" :
                sect == 4 ? "HEAP/STACK" : "?",
                rd_ok(t) ? MR32(t) : 0xDEAD0008u, c->esp, c->ebp);
        m_this2_n++;
    }
    /* (card t_1dd10ece) a entrada do METODO: o objeto chega ja' com
     * [this+0x1b0]==0?  Se sim, ninguem zerou no meio do corpo -- o Terrain
     * com que este caminho roda nunca foi inicializado (ou ja' foi destruido). */
    if (terr_on()) {
        static long tn = 0, shown = 0;
        uint32_t t = c->ecx;
        uint32_t vt = rd_ok(t) ? MR32(t) : 0xDEADF00Du;
        uint32_t f  = rd_ok(t + 0x1b0u) ? MR32(t + 0x1b0u) : 0xDEADF00Du;
        if (f == 0 || vt != 0x703738c4u || shown < 12) {
            if (shown < 60) {
                shown++;
                uint32_t ra = rd_ok(c->esp) ? MR32(c->esp) : 0;
                fprintf(stderr, "[terr] sub_70126b50 #%ld ret=0x%08x this=0x%08x [this]=0x%08x%s"
                                " [this+0x1b0]=0x%08x%s\n",
                        tn, ra, t, vt, vt == 0x703738c4u ? " (Terrain)" : " (<-NAO Terrain)",
                        f, f == 0 ? "  <<< JA' CHEGA 0" : "");
            }
        }
        tn++;
    }
    sub_70126b50_lifted(c);
}

/* (card t_7dd7c259) sub_701238c9 = o unico caminho que le [this+0x1b0] ANTES do
 * sub_70126a0b na mesma invocacao de sub_70126b50.  Medido: sub_70126b50 entra
 * com this=0x2a554b90 (heap, vtable 0x703738c4) e, na chamada seguinte,
 * sub_70126a0b recebe esi=0x7036eaa8 (blob de .rdata com as strings
 * "Vtx_TBase"/"Vtx_Normal"/"Vtx_Position").  Este wrapper mede se o esi/edi/ebx
 * voltao iguais do corpo liftado (callee-saved) e, com MAPFIXREG=1, restaura.
 * Knob: REGDBG=1 (log), MAPFIXREG=1 (restaura esi/edi/ebx). */
extern void sub_701238c9_lifted(CPU *c);
static int  m_reg = -1, m_fixreg = -1;
static long m_reg_n = 0, m_reg_bad = 0;

/* (card t_1dd10ece) TERRDBG=1: o campo [Terrain+0x1b0] (o objeto de registro
 * procurado por nome em 0x10121e06) chega 0 na ULTIMA leitura de
 * sub_701238c9 (0x101239da) e o `call [ecx+0x10c]` de sub_7000aa4c vira
 * `call 0`.  Este log separa as duas causas possiveis:
 *   (a) o CAMPO e' 0 nesse objeto (nunca setado / zerado), ou
 *   (b) `esi` esta' corrompido e MR32(esi+0x1b0) le' outra memoria.
 * Por isso imprime, na MESMA invocacao, this, a vtable ([this]) e o campo na
 * entrada e na saida, mais `esi` na saida. */
static int  m_terr = -1;
static long m_terr_n = 0, m_terr_printed = 0, m_terr_zero = 0;

static int terr_on(void)
{
    if (m_terr < 0) {
        const char *e = getenv("TERRDBG");
        m_terr = (e && *e && *e != '0') ? 1 : 0;
        if (m_terr) fprintf(stderr, "[terr] TERRDBG on\n");
    }
    return m_terr;
}

void sub_701238c9(CPU *c)
{
    if (m_reg < 0) {
        const char *e = getenv("REGDBG");    m_reg    = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("MAPFIXREG");             m_fixreg = (e && *e && *e != '0') ? 1 : 0;
        fprintf(stderr, "[reg] REGDBG=%d MAPFIXREG=%d\n", m_reg, m_fixreg);
    }
    uint32_t s0 = c->esi, d0 = c->edi, b0 = c->ebx, t0 = c->ecx, e0 = c->esp;
    uint32_t tf0 = 0xDEADF00Du, tv0 = 0xDEADF00Du;
    int terr = terr_on();
    if (terr) {
        tv0 = rd_ok(t0) ? MR32(t0) : 0xDEADF00Du;
        tf0 = rd_ok(t0 + 0x1b0u) ? MR32(t0 + 0x1b0u) : 0xDEADF00Du;
    }
    if (m_reg && m_reg_n < 4)
        fprintf(stderr, "[reg] sub_701238c9 #%ld ENTRY this=0x%08x esp=0x%08x esi=0x%08x edi=0x%08x ebx=0x%08x\n",
                m_reg_n, t0, e0, s0, d0, b0);
    sub_701238c9_lifted(c);
    if (terr) {
        uint32_t tf1 = rd_ok(t0 + 0x1b0u) ? MR32(t0 + 0x1b0u) : 0xDEADF00Du;
        int interesting = (m_terr_printed < 40) || (tf0 == 0 && m_terr_zero < 40) ||
                          (tf0 != tf1) || (tv0 != 0x703738c4u);
        if (interesting) {
            if (tf0 == 0) m_terr_zero++;
            m_terr_printed++;
            fprintf(stderr, "[terr] sub_701238c9 #%ld this=0x%08x [this]=0x%08x%s"
                            " [this+0x1b0] in=0x%08x out=0x%08x  esi %08x->%08x%s\n",
                    m_terr_n, t0, tv0,
                    tv0 == 0x703738c4u ? " (Terrain)" : " (<-NAO e' a vtable do Terrain)",
                    tf0, tf1, s0, c->esi,
                    (tf0 == 0 || tf0 == 0xDEADF00Du) ? "  <<< CAMPO INVALIDO NA ENTRADA" : "");
        }
    }
    m_terr_n++;
    int chg = (c->esi != s0) | ((c->edi != d0) << 1) | ((c->ebx != b0) << 2);
    if (chg) m_reg_bad++;
    if ((m_reg && m_reg_n < 32) || chg) {
        if (m_reg_n < 32 || m_reg_bad < 8)
            fprintf(stderr, "[reg] sub_701238c9 #%ld this=0x%08x esi %08x->%08x"
                            " edi %08x->%08x ebx %08x->%08x%s\n",
                    m_reg_n, t0, s0, c->esi, d0, c->edi, b0, c->ebx,
                    chg ? "  <<< CALLEE-SAVED PERDIDO" : "");
    }
    m_reg_n++;
    if (m_fixreg) { c->esi = s0; c->edi = d0; c->ebx = b0; }
}

/* ===================================================================
 * (card t_1dd10ece) RAIZ MEDIDA de "esi/edi/ebx destruidos":
 *
 * O par do runtime MSVC __SEH_prolog (0x702160f1) / __SEH_epilog
 * (0x702161c9) e' o unico lugar onde esi/edi/ebx sao salvos/restaurados (o
 * prolog faz `push ebx; push esi; push edi`; o epilog faz
 * `pop edi; pop edi; pop esi; pop ebx`).  Medido no TER2 (sondas terr_p no
 * corpo liftado de sub_701238c9): TODAS as chamadas devolvem esi intacto,
 * menos sub_701c00bd, que devolve esi=0x3fff0000 (1.99999988f, constante da
 * moldura).  Com esi=0x3fff0000, `mov ecx,[esi+0x1b0]` em 0x101239da le
 * memoria nao commitada -> ecx=0 -> sub_7000aa4c: [0+8]=0 -> [0+0x10c]=0 ->
 * `call 0` (guest eip=0, esp=0xfffffffd).  Ou seja: [Terrain+0x1b0] NAO e'
 * nulo no objeto (medido 0x2a56f710 na entrada e na saida); quem chega nulo
 * e' o `esi` do chamador.
 *
 * Correcao independente da aritmetica de slots do lift: copia de
 * esi/edi/ebx na ENTRADA do __SEH_prolog (o instante exato em que o guest os
 * empilha) devolvida na saida do __SEH_epilog, LIFO.  E' o contrato
 * callee-saved do guest, nao um shim por funcao.
 * Knobs: SEHFIX=1 (corrige), SEHFIXDBG=1 (log dos casos corrigidos).
 * =================================================================== */
#define SEHSTK 8192
static struct { uint32_t esi, edi, ebx, esp_in, eip, ebp_frame; } g_seh[SEHSTK];
static int g_sehn = 0;
static long g_seh_fixed = 0, g_seh_bad = 0, g_seh_miss = 0;
static int m_sehfix = -1, m_sehdbg = -1;
extern void sub_702160f1_lifted(CPU *c);

static int sehfix_on(void)
{
    if (m_sehfix < 0) {
        const char *e = getenv("SEHFIX");    m_sehfix = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("SEHFIXDBG");             m_sehdbg = (e && *e && *e != '0') ? 1 : 0;
        fprintf(stderr, "[seh] SEHFIX=%d SEHFIXDBG=%d\n", m_sehfix, m_sehdbg);
    }
    return m_sehfix;
}

/* (card t_1dd10ece) SEHFIX2=1: conserto SEM ESTADO do epilogo SEH.
 *
 * O __SEH_epilog (0x702161c9) faz `pop ecx; pop edi; pop edi; pop esi; pop
 * ebx` sobre a pilha -- se QUALQUER chamada entre o prolog e o epilog deixar
 * a pilha deslocada (ou escrever na area reservada), cada `pop` le' o slot
 * errado e o guest volta com esi/edi/ebx trocados (medido: esi=0x3fff0000,
 * 1.99999988f, dentro de sub_701c00bd).
 *
 * O prolog empilha como SEGUNDO item o cookie: `push ([0x1043a3d8] ^ ebp)`,
 * onde ebp e' a base da moldura -- e o epilog tem esse mesmo ebp.  Logo o
 * cookie e' uma chave EXATA e sem estado: se ele esta' em [esp+4] os pops
 * estao alinhados e os salvos sao [esp+8]=edi, [esp+12]=esi, [esp+16]=ebx;
 * se nao esta', procura-se o deslocamento k em -8..+8 (o "um dword a mais"
 * que o card pai mediu) e restaura-se de [esp+8+k]/[12+k]/[16+k].
 * Sem achar o cookie, nao se toca em nada (seguro).
 * Knobs: SEHFIX2=1 (corrige), SEH2DBG=1 (histograma de deslocamentos). */
static int m_seh2 = -1, m_seh2dbg = -1;
static long m_seh2_fix = 0, m_seh2_shift[9] = {0}, m_seh2_nf = 0;
static int seh2_on(void)
{
    if (m_seh2 < 0) {
        const char *e = getenv("SEHFIX2");   m_seh2 = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("SEH2DBG");               m_seh2dbg = (e && *e && *e != '0') ? 1 : 0;
        fprintf(stderr, "[seh2] SEHFIX2=%d SEH2DBG=%d\n", m_seh2, m_seh2dbg);
    }
    return m_seh2;
}

void sub_702160f1(CPU *c)
{
    int idx = -1;
    if (sehfix_on() && g_sehn < SEHSTK) {
        idx = g_sehn++;
        g_seh[idx].esi = c->esi; g_seh[idx].edi = c->edi; g_seh[idx].ebx = c->ebx;
        g_seh[idx].esp_in = c->esp; g_seh[idx].eip = c->eip; g_seh[idx].ebp_frame = 0;
    }
    sub_702160f1_lifted(c);
    /* o prolog deixa ebp = base da moldura: e' a chave exata que o epilog
     * correspondente vai encontrar em esp=ebp (par prolog/epilog 1:1) */
    if (idx >= 0) g_seh[idx].ebp_frame = c->ebp;
}

/* (card t_7dd7c259) Localizacao do desvio de esp: o epilogo SEH restaura
 * edi/esi/ebx de slots deslocados por UM dword (medido: esi/ebx saem com os
 * valores um slot abaixo e edi com o cookie).  Aqui:
 *  - esp em call-sites conhecidos de sub_701238c9 (ret 0x70123944 = find da
 *    chave, ret 0x7012395c = sub_70004052) -> mede o desvio ANTES/DEPOIS;
 *  - o layout da pilha no instante do __SEH_epilog (ret 0x701239ea), com os
 *    valores que o epilogo vai usar.
 * Knob: ESPDBG=1. */
extern void sub_70004052_lifted(CPU *c);
extern void sub_702161c9_lifted(CPU *c);
static int m_espdbg = -1;
static long m_e1 = 0, m_e2 = 0;

static int esp_on(void)
{
    if (m_espdbg < 0) { const char *e = getenv("ESPDBG"); m_espdbg = (e && *e && *e != '0') ? 1 : 0;
                        if (m_espdbg) fprintf(stderr, "[esp] ESPDBG on\n"); }
    return m_espdbg;
}

void sub_70004052(CPU *c)
{
    if (esp_on()) {
        uint32_t ra = rd_ok(c->esp) ? MR32(c->esp) : 0;
        if ((ra == 0x7012395cu || ra == 0x70123944u) && m_e2 < 6) {
            fprintf(stderr, "[esp] sub_70004052 entrou ret=0x%08x esp=0x%08x\n", ra, c->esp);
            m_e2++;
        }
    }
    sub_70004052_lifted(c);
}

void sub_702161c9(CPU *c)
{
    uint32_t esp0 = c->esp, ra0 = rd_ok(esp0) ? MR32(esp0) : 0;
    if (esp_on()) {
        if (ra0 == 0x701239eau && m_e1 < 6) {
            fprintf(stderr, "[esp] __SEH_epilog ret=0x%08x esp=0x%08x slots:", ra0, c->esp);
            for (int i = 0; i < 8; i++)
                fprintf(stderr, " %08x", rd_ok(c->esp + 4u*(uint32_t)i) ? MR32(c->esp + 4u*(uint32_t)i) : 0xDEADBEEFu);
            fprintf(stderr, "  (ebx=0x%08x esi=0x%08x edi=0x%08x ebp=0x%08x)\n",
                    c->ebx, c->esi, c->edi, c->ebp);
            m_e1++;
        }
    }
    uint32_t ebp0 = c->ebp;
    /* (card t_58b3e962) o epilogo que o card pai mediu (ret=0x701f7d8b, dentro de
     * sub_701f7b5d) chega com ebp=1.  Aqui se mede o estado EXATO da moldura e o
     * que o prolog irmao (g_seh, quando SEHFIX=1) registrou, para saber se o
     * epilogo esta' com frame errado ou se a pilha inteira ja' veio deslocada. */
    static int m_ehlog = -1;
    if (m_ehlog < 0) { const char *e = getenv("EHLOG"); m_ehlog = (e && *e && *e != '0') ? 1 : 0;
                       if (m_ehlog) fprintf(stderr, "[ehlog] on\n"); }
    if (m_ehlog && ra0 == 0x701f7d8bu) {
        static long n = 0;
        if (n++ < 12) {
            fprintf(stderr, "[ehlog] #%ld ret=0x%08x esp0=0x%08x ebp0=0x%08x ebx=0x%08x esi=0x%08x edi=0x%08x slots:",
                    n, ra0, esp0, ebp0, c->ebx, c->esi, c->edi);
            for (int i = 0; i < 8; i++)
                fprintf(stderr, " %08x", rd_ok(esp0 + 4u*(uint32_t)i) ? MR32(esp0 + 4u*(uint32_t)i) : 0xDEADBEEFu);
            fprintf(stderr, "  seh_n=%d", g_sehn);
            for (int i = g_sehn - 1; i >= 0 && i >= g_sehn - 3; i--)
                fprintf(stderr, " [%d frame=0x%08x esp_in=0x%08x eip=0x%08x]", i,
                        g_seh[i].ebp_frame, g_seh[i].esp_in, g_seh[i].eip);
            fprintf(stderr, "\n");
        }
    }
    sub_702161c9_lifted(c);
    if (seh2_on()) {
        uint32_t cookie = MR32(0x7043a3d8u) ^ ebp0;
        int k, found = -99;
        for (k = -8; k <= 8; k += 4)
            if (rd_ok(esp0 + 4u + (uint32_t)k) && MR32(esp0 + 4u + (uint32_t)k) == cookie) { found = k; break; }
        if (found != -99) {
            /* ordem no prolog: `push ebx; push esi; push edi` -> em memoria
             * crescente: [esp+8]=edi salvo, [esp+12]=esi salvo, [esp+16]=ebx */
            uint32_t di = rd_ok(esp0 + 8u + (uint32_t)found)  ? MR32(esp0 + 8u + (uint32_t)found)  : c->edi;
            uint32_t se = rd_ok(esp0 + 12u + (uint32_t)found) ? MR32(esp0 + 12u + (uint32_t)found) : c->esi;
            uint32_t bx = rd_ok(esp0 + 16u + (uint32_t)found) ? MR32(esp0 + 16u + (uint32_t)found) : c->ebx;
            if (found != 0 || se != c->esi || di != c->edi || bx != c->ebx) {
                m_seh2_fix++;
                if (found >= -8 && found <= 8) m_seh2_shift[(found + 8) / 4]++;
                if (m_seh2dbg && m_seh2_fix <= 30)
                    fprintf(stderr, "[seh2] ret=0x%08x ebp=%08x k=%+d esi %08x->%08x edi %08x->%08x ebx %08x->%08x\n",
                            ra0, ebp0, found, c->esi, se, c->edi, di, c->ebx, bx);
            }
            c->esi = se; c->edi = di; c->ebx = bx;
        } else m_seh2_nf++;
    }
    if (sehfix_on()) {
        /* casa pelo ebp da moldura; se o topo nao casar (prolog sem epilog,
         * caminho de excecao), descarta as entradas orfas ate achar a certa */
        int i = -1;
        while (g_sehn > 0) {
            if (g_seh[g_sehn-1].ebp_frame && g_seh[g_sehn-1].ebp_frame == ebp0) { i = --g_sehn; break; }
            g_sehn--; g_seh_bad++;
        }
        if (i < 0) { g_seh_miss++; return; }
        if (esp0 < g_seh[i].esp_in) {     /* moldura do epilogo abaixo do prolog */
            if (c->esi != g_seh[i].esi || c->edi != g_seh[i].edi || c->ebx != g_seh[i].ebx) {
                g_seh_fixed++;
                if (m_sehdbg && g_seh_fixed <= 40)
                    fprintf(stderr, "[seh] epilog ret=0x%08x corrige esi %08x->%08x edi %08x->%08x ebx %08x->%08x (prolog eip=0x%08x)\n",
                            ra0, c->esi, g_seh[i].esi, c->edi, g_seh[i].edi, c->ebx, g_seh[i].ebx, g_seh[i].eip);
            }
            c->esi = g_seh[i].esi; c->edi = g_seh[i].edi; c->ebx = g_seh[i].ebx;
        } else {
            g_seh_bad++;
            if (m_sehdbg && g_seh_bad <= 10)
                fprintf(stderr, "[seh] epilog ret=0x%08x esp=0x%08x NAO casa com prolog esp_in=0x%08x (ignorado)\n",
                        ra0, esp0, g_seh[i].esp_in);
        }
    }
}

/* (card t_7dd7c259) RAIZ do desvio de 4 bytes: sub_7000aa4c (corpo em
 * 0x70040884, `push esi ... pop esi; ret`) tem TRES chamadas com 1 argumento:
 * duas virtuais ([ecx+0x108] e [ecx+0x10c] em [esi+8]) e sub_70004f34 (ret 4,
 * conferido).  Medido: no __SEH_epilog de sub_701238c9 a pilha tem UM dword a
 * mais (o endereco de retorno de 0x7000aa4c, 0x701239e5, ficou la'), o que
 * desloca a restauracao de edi/esi/ebx (o epilogo le o cookie no lugar do edi
 * salvo e entrega esi=0x7036eaa8, um blob de .rdata -> o mapa do Terrain vira
 * lixo).  Este wrapper mede o desvio (esp_in/esp_out) e, com MAPBAL=1, o
 * corrige; imprime o objeto e os dois alvos virtuais para nomear o metodo.
 * Knob: BALDBG=1 (log), MAPBAL=1 (corrige). */
extern void sub_7000aa4c_lifted(CPU *c);
static int m_bal = -1, m_baldbg = -1;
static long m_bal_n = 0, m_bal_bad = 0;

void sub_7000aa4c(CPU *c)
{
    if (m_bal < 0) {
        const char *e = getenv("MAPBAL");   m_bal = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("BALDBG");               m_baldbg = (e && *e && *e != '0') ? 1 : 0;
        fprintf(stderr, "[bal] MAPBAL=%d BALDBG=%d\n", m_bal, m_baldbg);
        /* (card t_1dd10ece) MEDIDO: o corpo liftado de sub_7000aa4c termina em
         * `pop esi; ret` -> `POP32(c->eip); return;`, i.e. ele CONSOME o
         * endereco de retorno: o delta natural de esp e' 0, nao +4.  O +4 do
         * MAPBAL empurrava o esp do chamador para cima em cada uma das ~3837
         * chamadas.  Fica neutralizado. */
        if (m_bal) fprintf(stderr, "[bal] MAPBAL neutralizado: o delta natural de sub_7000aa4c e' 0 (callee faz `ret`)\n");
    }
    static int m_null = -1;
    if (m_null < 0) { const char *e = getenv("MAPNULL"); m_null = (e && *e && *e != '0') ? 1 : 0;
                      if (m_null) fprintf(stderr, "[bal] MAPNULL=1 (call em this nulo vira no-op)\n"); }
    uint32_t e0 = c->esp, s0 = c->esi, t0 = c->ecx;
    uint32_t ra0 = rd_ok(e0) ? MR32(e0) : 0;
    uint32_t sfield0 = rd_ok(s0 + 0x1b0u) ? MR32(s0 + 0x1b0u) : 0xDEADF00Du;
    uint32_t svt0    = rd_ok(s0) ? MR32(s0) : 0xDEADF00Du;
    if (terr_on() && (!rd_ok(t0) || sfield0 == 0 || svt0 != 0x703738c4u) && m_bal_n < 100000) {
        static long shown = 0;
        if (shown < 12) {
            shown++;
            fprintf(stderr, "[terr] sub_7000aa4c #%ld ret=0x%08x ecx(this)=0x%08x (this %s)"
                            " esi=0x%08x [esi]=0x%08x%s [esi+0x1b0]=0x%08x esp=0x%08x\n",
                    m_bal_n, ra0, t0, rd_ok(t0) ? "committed" : "NAO COMMITADO",
                    s0, svt0, svt0 == 0x703738c4u ? " (Terrain)" : " (<-NAO Terrain)",
                    sfield0, e0);
            if (!rd_ok(t0)) { fprintf(stderr, "[terr]   backtrace guest:\n"); guest_backtrace(c, 10); }
        }
    }
    static int m_aa4null = -1;
    if (m_aa4null < 0) {
        const char *e = getenv("AA4NULL"); m_aa4null = (e && *e && *e != '0') ? 1 : 0;
        if (m_aa4null) fprintf(stderr, "[bal] AA4NULL=1 (sub_7000aa4c com this invalido vira no-op com log)\n");
    }
    if (m_aa4null && !rd_ok(t0)) {
        static long nn = 0;
        if (nn < 20) {
            nn++;
            fprintf(stderr, "[bal] AA4NULL #%ld ret=0x%08x this=0x%08x esi=0x%08x -> no-op (esp=0x%08x)\n",
                    nn, ra0, t0, s0, e0);
        }
        { uint32_t ra; POP32(ra); c->eip = ra; }
        m_bal_n++;
        return;
    }
    if (m_null && !rd_ok(t0)) {           /* this 0/nao commitado: nao ha vtable */
        if (m_baldbg && m_bal_n < 8)
            fprintf(stderr, "[bal] sub_7000aa4c #%ld ret=0x%08x this=0x%08x NULO -> no-op (ret)\n",
                    m_bal_n, ra0, t0);
        m_bal_n++; m_bal_bad++;
        { uint32_t ra; POP32(ra); c->eip = ra; }
        return;
    }
    sub_7000aa4c_lifted(c);
    long d = (long)c->esp - (long)e0;
    if (d != 0) {                    /* natural: o callee consome o ret addr */
        m_bal_bad++;
        if (m_baldbg && m_bal_bad <= 8) {
            uint32_t obj = rd_ok(s0 + 8u) ? MR32(s0 + 8u) : 0;
            uint32_t vt  = (obj && rd_ok(obj)) ? MR32(obj) : 0;
            fprintf(stderr, "[bal] sub_7000aa4c #%ld ret=0x%08x ecx(this)=0x%08x esp 0x%08x->0x%08x (delta %+ld, esperado +4)"
                            " obj(esi+8)=0x%08x vt=0x%08x m108=0x%08x m10c=0x%08x\n",
                    m_bal_n, ra0, t0, e0, c->esp, d, obj, vt,
                    (vt && rd_ok(vt + 0x108u)) ? MR32(vt + 0x108u) : 0,
                    (vt && rd_ok(vt + 0x10cu)) ? MR32(vt + 0x10cu) : 0);
        }
        if (m_bal) c->esp = e0;      /* no-op: delta natural = 0 */
    }
    m_bal_n++;
}

/* (card t_1dd10ece) sonda cirurgica DENTRO do corpo liftado de
 * sub_701238c9_lifted (shard_0002.c): imprime `esi` e o campo depois de CADA
 * chamada do corpo.  Medido no TER1: o campo [Terrain+0x1b0] e' 0x2a56db00 na
 * entrada E na saida da funcao, `esi` volta intacto no epilogo, mas no
 * `mov ecx,[esi+0x1b0]` de 0x101239da o wrapper de sub_7000aa4c ve' ecx=0 ->
 * logo `esi` foi DESTRUIDO no meio do corpo (callee-saved perdido por um dos
 * chamados) e o __SEH_epilog o restaurou da pilha, mascarando a perda. */
void terr_p(CPU *c, const char *tag, uint32_t exp)
{
    if (!terr_on()) return;
    static long n = 0;
    if (n > 400) return;
    n++;
    uint32_t t = c->esi;
    uint32_t vt = rd_ok(t) ? MR32(t) : 0xDEADF00Du;
    uint32_t f  = rd_ok(t + 0x1b0u) ? MR32(t + 0x1b0u) : 0xDEADF00Du;
    fprintf(stderr, "[terr2] %-12s esi=0x%08x [esi]=0x%08x [esi+0x1b0]=0x%08x esp=0x%08x%s\n",
            tag, t, vt, f, c->esp,
            (t != exp) ? "  <<< ESI MUDOU" : "");
}



/* (card t_1dd10ece) MEDIDO no TER2 (sondas terr_p dentro do corpo liftado de
 * sub_701238c9): o unico chamado do laco que NAO devolve `esi` intacto e'
 * sub_701c00bd (0x101c00bd): entra com esi=Terrain e volta com
 * esi=0x3fff0000 (1.99999988f, constante da moldura).  Toda a familia
 * seguinte de leituras `mov ecx,[esi+0x1b0]` passa a ler memoria nao
 * commitada -> ecx=0 -> `call [0+0x10c]` = `call 0` (guest eip=0,
 * esp=0xfffffffd).  O guest exige esi/edi/ebx preservados: aqui se mede o
 * delta de esp e, com CSREG=1, devolve-se esi/edi/ebx da entrada. */
extern void sub_701c00bd_lifted(CPU *c);
static int m_csreg = -1;
static long m_cs_n = 0, m_cs_bad = 0;

void sub_701c00bd(CPU *c)
{
    if (m_csreg < 0) {
        const char *e = getenv("CSREG");
        m_csreg = (e && *e && *e != '0') ? 1 : 0;
        fprintf(stderr, "[cs] CSREG=%d\n", m_csreg);
    }
    uint32_t s0 = c->esi, d0 = c->edi, b0 = c->ebx, e0 = c->esp;
    uint32_t ra0 = rd_ok(e0) ? MR32(e0) : 0;
    sub_701c00bd_lifted(c);
    long d = (long)c->esp - (long)e0;
    if (c->esi != s0 || c->edi != d0 || c->ebx != b0) {
        m_cs_bad++;
        if (m_cs_bad <= 24)
            fprintf(stderr, "[cs] sub_701c00bd #%ld ret=0x%08x esp 0x%08x->0x%08x (delta %+ld, esperado +8)"
                            " esi %08x->%08x edi %08x->%08x ebx %08x->%08x\n",
                    m_cs_n, ra0, e0, c->esp, d, s0, c->esi, d0, c->edi, b0, c->ebx);
        if (m_csreg) { c->esi = s0; c->edi = d0; c->ebx = b0; }
    }
    m_cs_n++;
}

/* ===================================================================
 * card t_58b3e962 — FRONTEIRA DE ABI em sub_701f7b5d (RendDX9)
 *
 * Medido no card pai: o caminho EXE -> ... -> sub_701f7b5d (0x701f7b5d)
 * chama 0x701f6c0b (o helper compilado com /Oy, `ebp` como registrador) em
 * 0x701f7c79 e logo depois chama o __EH_epilog (0x702161c9) em 0x701f7d86,
 * que faz `mov esp,ebp` com ebp=1 -> esp=1 e o cliente morre (rc=139).
 *
 * O /Oy e' callee regular: `push ebx; push ebp; push esi; ... push edi;
 * ...; pop edi; pop esi; pop ebp; pop ebx; ret`.  Pela ABI da invocacao,
 * ao voltar de 0x701f6c0b: ebp/ebx/esi/edi DEVEM ter o valor da entrada e
 * esp = esp_in + 4 (o `ret` consome o endereco empilhado pelo chamador).
 * Qualquer desvio disso e' bug do lift (bloco compartilhado / `esp` interno
 * desalinhado), nao comportamento do guest.
 *
 * Este wrapper MEDE (OYDBG=1) e CORRIGE (OYABI=1) a fronteira: devolve
 * ebp/ebx/esi/edi e, se esp veio deslocado, esp.  Roda no lugar do corpo
 * (build_rdx_espchk4.sh faz objcopy sub_701f6c0b -> sub_701f6c0b_lifted no
 * shard_0011.o; os call-sites ficam em shard_0001.c e resolvem para ca').
 * =================================================================== */
extern void sub_701f6c0b_lifted(CPU *c);
static int m_oyabi = -1, m_oydbg = -1;
static long m_oy_n = 0, m_oy_espdrift = 0, m_oy_ebpdrift = 0, m_oy_bad = 0;

static int oy_on(void)
{
    if (m_oyabi < 0) {
        const char *e = getenv("OYABI");   m_oyabi = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("OYDBG");               m_oydbg = (e && *e && *e != '0') ? 1 : 0;
        fprintf(stderr, "[oy] OYABI=%d OYDBG=%d\n", m_oyabi, m_oydbg);
    }
    return m_oyabi;
}

/* =================================================================== *
 * card t_08405ee6 — a cadeia do objeto do RendDX9 no /Oy.
 *
 * O card de origem (t_ea9ec990) mediu, no pos-join, vtable=0 e tgt=0 na
 * chamada virtual dos dois helpers:
 *
 *   eax = [ecx+8]; eax = [eax+8]; edx = [eax]; call [edx+0x68] / [edx+0x58]
 *   -> [oyh] vtable=0x00000000 tgt=0x00000000
 *
 * Saida: edx = vtable do objeto  [[ecx+8]+8].  Este probe imprime a cadeia
 * INTEIRA na entrada do /Oy, com o numero do present, para responder por
 * MEDICAO:
 *   (a) a cadeia e' 0 tambem ANTES do join (=> nao e' regressao do join) ou
 *   (b) ela e' valida antes e vira 0 depois (=> ha um escritor a nomear).
 *
 * Knobs: OYCHAIN=1 liga · OYCCAP=N (default 400 linhas) · OYCPER=N imprime
 * toda N-esima invocacao mesmo sem mudanca de assinatura (default 50).
 * =================================================================== */
extern unsigned long com_present_total(void);
static int m_oychain = -1;
static long m_oyc_n = 0, m_oyc_cap = 400, m_oyc_per = 50;
static uint32_t m_oyc_sig;
static int m_oyc_have;
static int m_oyc_pre, m_oyc_post;

static uint32_t oyc_mem(uint32_t a)
{
    return (a && mem_is_committed(a)) ? MR32(a) : 0xDEADF00Du;
}

static uint32_t qd_reinit(CPU *c, uint32_t t);   /* definido abaixo (QDREFIX) */
static int m_qdrefix = -1;
static long m_qdrefix_n = 0;

static void oych_entry(CPU *c)
{
    uint32_t this_, vt, p1, p1vt, p2, p2vt, sig, pres;
    uint32_t q[4], qvt[4], q8[4], q88[4];
    static const uint32_t qoff[4] = { 0x28u, 0x2cu, 0x30u, 0x34u };
    int i, show;

    if (m_oychain < 0) {
        const char *e = getenv("OYCHAIN");
        m_oychain = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("OYCCAP"); if (e && *e) m_oyc_cap = strtol(e, NULL, 0);
        e = getenv("OYCPER"); if (e && *e) m_oyc_per = strtol(e, NULL, 0);
        if (m_oychain) fprintf(stderr, "[oyc] OYCHAIN=1 cap=%ld per=%ld\n", m_oyc_cap, m_oyc_per);
    }
    if (!m_oychain) return;

    this_ = c->ecx;
    pres  = (uint32_t)com_present_total();
    vt    = oyc_mem(this_);
    p1    = oyc_mem(this_ + 8u);          /* [this+8]        */
    p1vt  = oyc_mem(p1);
    p2    = oyc_mem(p1 + 8u);             /* [[this+8]+8]    */
    p2vt  = oyc_mem(p2);                  /* -> edx (vtable) */

    sig = (this_ * 2654435761u) ^ (p1 * 2246822519u) ^ (p2 * 3266489917u) ^ p2vt;
    for (i = 0; i < 4; i++) {
        q[i]   = oyc_mem(this_ + qoff[i]);   /* os 4 sub-objetos do /Oy */
        qvt[i] = oyc_mem(q[i]);
        q8[i]  = oyc_mem(q[i] + 8u);
        q88[i] = oyc_mem(q8[i]);
        sig ^= (q[i] * 668265263u) ^ (q88[i] * 374761393u);
    }

    /* QDREFIX=1: handles nulos + manager do RendDX9 ja criado -> re-executa o
     * init do proprio jogo e continua com a vtable chamavel. */
    if (m_qdrefix < 0) {
        const char *e = getenv("QDREFIX");
        m_qdrefix = (e && *e && *e != '0') ? 1 : 0;
    }
    if (m_qdrefix && q[0] == 0u && m_qdrefix_n < 4 && mem_is_committed(0x7043d06cu) &&
        MR32(0x7043d06cu) != 0u) {
        qd_reinit(c, this_);
        sig = (this_ * 2654435761u) ^ MR32(this_ + 0x28u);
        m_oyc_have = 0;                      /* forca o dump da cadeia nova */
    }

    show = (!m_oyc_have || sig != m_oyc_sig);
    if (!show && m_oyc_per > 0 && (m_oyc_n % m_oyc_per) == 0) show = 1;
    /* garante amostra dos dois lados do join (FJAT=400) */
    if (!show && pres < 400u && m_oyc_pre < 6)  { show = 1; }
    if (!show && pres >= 402u && m_oyc_post < 6) { show = 1; }

    if (show && m_oyc_n < m_oyc_cap) {
        fprintf(stderr, "[oyc] #%ld pres=%u this=0x%08x vt=0x%08x p1[+8]=0x%08x p1vt=0x%08x"
                        " p2[+8+8]=0x%08x p2vt=0x%08x fxm=0x%08x%s\n",
                m_oyc_n, pres, this_, vt, p1, p1vt, p2, p2vt,
                mem_is_committed(0x7043d06cu) ? MR32(0x7043d06cu) : 0xDEADF00Du,
                (sig != m_oyc_sig && m_oyc_have) ? "  <<< MUDOU" : "");
        for (i = 0; i < 4; i++)
            fprintf(stderr, "[oyc]    q%d [+0x%02x]=0x%08x vt=0x%08x [+8]=0x%08x [+8+8]=0x%08x vt=0x%08x\n",
                    i, qoff[i], q[i], qvt[i], q8[i], q88[i], oyc_mem(q88[i]));
        fflush(stderr);
    }
    if (pres < 400u) { if (m_oyc_pre  < 6) m_oyc_pre++; }
    else             { if (m_oyc_post < 6) m_oyc_post++; }
    if (!m_oyc_have || sig != m_oyc_sig) { m_oyc_sig = sig; m_oyc_have = 1; }
    m_oyc_n++;
}

/* =================================================================== *
 * card t_08405ee6 — QuadDrawer::init (sub_701f6d98) MEDIDO.
 *
 * A cadeia do /Oy terminou em:
 *   this = hfe::geom::QuadDrawer (vt 0x1039d828; +0 / +4 / +8 = 3 vptrs)
 *   +0x28 = 0  -> o helper recebe ecx=0 e resolve vtable=0/tgt=0
 *
 * Quem ESCREVE +0x1c..+0x50 e' este init, chamado no fim do ctor (0x101f7a9c):
 *   +0x18  = DXEffectManager[0x6043d06c] . GetEffect("Shaders/PortedMenuShader")
 *   +0x1c  = effect.GetParameterByName("matWORLD")
 *   +0x20  matVIEW   +0x24 matPROJ  +0x28 ALPHABLEND +0x2c SRCBLEND
 *   +0x30  DESTBLEND +0x34 ALPHATEST +0x38 ALPHAFUNC +0x3c ALPHAREF
 *   +0x40  ZMODE     +0x44 ZFUNC     +0x48 ZWRITEENABLE +0x4c ?
 *   +0x50  ?
 * Este wrapper imprime o manager, o effect e os 14 handles => separa
 * "effect nao resolvido" de "parametro inexistente".
 * Knob: QDINIT=1 (QDICAP=N linhas, default 24).
 * =================================================================== */
extern void sub_701f6d98_lifted(CPU *c);
static int m_qdi = -1;
static long m_qdi_n = 0, m_qdi_cap = 24;

static void qdp_dump(const char *tag, uint32_t t)
{
    static const char *nm[14] = { "matWORLD","matVIEW","matPROJ","ALPHABLEND","SRCBLEND",
                                  "DESTBLEND","ALPHATEST","ALPHAFUNC","ALPHAREF","ZMODE",
                                  "ZFUNC","ZWRITEENABLE","?+4c","?+50" };
    uint32_t eff;
    int i;
    if (!t || !mem_is_committed(t + 0x54u)) return;
    eff = MR32(t + 0x18u);
    fprintf(stderr, "[qdi] %s this=0x%08x vt=0x%08x effect[+18]=0x%08x effvt=0x%08x%s\n", tag, t,
            MR32(t), eff, (eff && mem_is_committed(eff)) ? MR32(eff) : 0u,
            eff ? "" : "   <<< EFFECT NULO (GetEffect devolveu 0)");
    for (i = 0; i < 14; i++) {
        uint32_t h = MR32(t + 0x1cu + (uint32_t)i * 4u);
        uint32_t hvt = (h && mem_is_committed(h)) ? MR32(h) : 0u;
        fprintf(stderr, "[qdi]     +0x%02x %-13s = 0x%08x vt=0x%08x%s\n",
                0x1cu + i * 4, nm[i], h, hvt, h ? "" : "  <<< NULO");
    }
    fflush(stderr);
}

void sub_701f6d98(CPU *c)
{
    uint32_t t = c->ecx;
    if (m_qdi < 0) {
        const char *e = getenv("QDINIT");
        m_qdi = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("QDICAP"); if (e && *e) m_qdi_cap = strtol(e, NULL, 0);
    }
    if (m_qdi && m_qdi_n < m_qdi_cap && t && mem_is_committed(t + 0x54u))
        fprintf(stderr, "[qdi] #%ld pres=%lu ENTRADA this=0x%08x mgr[0x6043d06c]=0x%08x\n",
                m_qdi_n, com_present_total(), t, MR32(0x7043d06cu));
    sub_701f6d98_lifted(c);
    if (m_qdi && m_qdi_n < m_qdi_cap) qdp_dump("SAIDA", t);
    if (m_qdi) m_qdi_n++;
}


/* QDREFIX=1: re-executa o MESMO init do jogo (sub_701f6d98) no primeiro /Oy em
 * que os handles estao nulos E o DXEffectManager (0x6043d06c) ja existe.  E' o
 * init que o ctor do QuadDrawer chama — nao ha constante inventada: so' a
 * ordem (tarde em vez de cedo) muda. */
static uint32_t qd_reinit(CPU *c, uint32_t t)
{
    uint32_t eip0 = c->eip, ecx0 = c->ecx, esp0 = c->esp;
    PUSH32(0x0DEAD000u);
    c->ecx = t;
    sub_701f6d98_lifted(c);
    c->esp = esp0; c->eip = eip0; c->ecx = ecx0;
    m_qdrefix_n++;
    fprintf(stderr, "[qdrx] REINIT #%ld this=0x%08x fxm=0x%08x\n", m_qdrefix_n, t,
            MR32(0x7043d06cu));
    qdp_dump("POS-REINIT", t);
    fflush(stderr);
    return MR32(t + 0x28u);
}

void sub_701f6c0b(CPU *c)
{
    uint32_t e0 = c->esp, b0 = c->ebp, x0 = c->ebx, s0 = c->esi, d0 = c->edi;
    uint32_t ra0 = rd_ok(e0) ? MR32(e0) : 0;
    int fix = oy_on();
    oych_entry(c);          /* card t_08405ee6: OYCHAIN=1 — cadeia [this+8]/[+8]/vt */
    sub_701f6c0b_lifted(c);
    int bad_esp = (c->esp != e0 + 4u);
    int bad_ebp = (c->ebp != b0);
    int bad_reg = (c->ebx != x0 || c->esi != s0 || c->edi != d0);
    if (bad_esp) m_oy_espdrift++;
    if (bad_ebp) m_oy_ebpdrift++;
    if (bad_esp || bad_ebp || bad_reg) m_oy_bad++;
    if (m_oydbg && m_oy_bad <= 24 && (bad_esp || bad_ebp || bad_reg))
        fprintf(stderr, "[oy] #%ld/#%ld RUIM ret=0x%08x esp 0x%08x->0x%08x (exp 0x%08x) ebp %08x->%08x"
                        " ebx %08x->%08x esi %08x->%08x edi %08x->%08x\n",
                m_oy_bad, m_oy_n, ra0, e0, c->esp, e0 + 4u, b0, c->ebp,
                x0, c->ebx, s0, c->esi, d0, c->edi);
    if (fix) {
        if (bad_esp) c->esp = e0 + 4u;
        if (bad_ebp) c->ebp = b0;
        if (bad_reg) { c->ebx = x0; c->esi = s0; c->edi = d0; }
    }
    m_oy_n++;
}

/* =================================================================== *
 * card t_ea9ec990 — ONDE o esp deriva DENTRO de sub_701f6c0b (/Oy).
 *
 * prep_oyd_trace.py (rodado sobre o shard_0011.c preparado) envolve cada
 * call-site do corpo com:
 *     { _oe = esp; PUSH32(ret); FN(c); oy_chk("FN", ret, _oe, esp, 0); }
 * _oe = esp ANTES do push do endereco de retorno; a chamada fecha correta se
 * o callee consumir ret + args e o esp voltar a _oe.  So' loga quando o
 * endereco de retorno cai dentro de sub_701f6c0b ([0x701f6c0b,0x701f6d61))
 * (ou para os checkpoints sinteticos "EPI_INI", ret=0).
 * Knobs: OYDELTA=1 liga, OYDCAP=N (default 300) limita linhas.
 * =================================================================== */
static int m_oyd_on = -1;
static long m_oyd_n = 0, m_oyd_cap = 300, m_oyd_drift = 0;

void oy_chk(const char *fn, unsigned ret, unsigned esp_in, unsigned esp_out, unsigned tgt)
{
    long delta;
    if (m_oyd_on < 0) {
        const char *e = getenv("OYDELTA");
        m_oyd_on = (e && *e && *e != '0') ? 1 : 0;
        e = getenv("OYDCAP");
        if (e && *e) m_oyd_cap = strtol(e, NULL, 0);
        if (m_oyd_on) fprintf(stderr, "[oyd] ON cap=%ld\n", m_oyd_cap);
    }
    if (!m_oyd_on) return;
    /* aceita: o corpo do /Oy ([0x701f6c0b,0x701f6d61)), os checkpoints
     * sinteticos (ret==0) e os call-sites dos dois helpers (tag fixo), para o
     * trace nomear tambem o alvo virtual que nao limpa os 3 argumentos. */
    if (ret != 0 && (ret < 0x701f6c0bu || ret >= 0x701f6d61u) &&
        !strstr(fn, "7000b6d6") && !strstr(fn, "7000ab8c")) return;
    delta = (long)(int)(esp_out - esp_in);
    if (delta != 0) m_oyd_drift++;
    if (m_oyd_n >= m_oyd_cap) return;
    m_oyd_n++;
    fprintf(stderr, "[oyd] #%ld %-12s ret=0x%08x esp_in=0x%08x esp_out=0x%08x delta=%+ld (0x%08x)"
                    " tgt=0x%08x\n",
            m_oyd_n, fn, ret, esp_in, esp_out, delta, esp_out - esp_in, tgt);
}
