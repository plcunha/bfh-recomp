/* t47_probe.c -- card t_47cfc895: os dois instrumentos de medida do card.
 *
 * (A) TIDPROBE=1  envolve sub_008e1e69 (o handler FESL de 0x8e1e69, chamado
 *     pelo slot 42 da vtable 0x00e913d0 quando o pacote tem tipo 'ECHO'):
 *     imprime, ANTES e DEPOIS do corpo, `this`, `[this+0x114]` (o TID
 *     esperado), o TID que a MENSAGEM traz (lido de novo por 0x8bb572 com a
 *     chave "TID" = 0x00e91a54), `[this+0x120]` (o flag de shutdown) e o
 *     objeto de `[0x116e390]`.  Serve para responder se o casamento e' 0 == 0.
 *
 * (B) EPIRING=1   envolve sub_008adfff (o epilogo SEH compartilhado,
 *     16144 call-sites): valida o frame na ENTRADA (o endereco de retomada
 *     tem de estar em .text, o `esp` tem de estar abaixo de `ebp` por um
 *     valor plausivel e o registro SEH anterior tem de apontar para a pilha)
 *     e mantem um anel com as ultimas 128 entradas -- `esp`, `ebp`, retomada,
 *     os tres callee-saved que ele vai POPAR e os registradores vivos.  O anel
 *     e' despejado quando o destrutor de container 0x69a970 e' entrado com um
 *     `this` que nao e' o esperado (o sintoma medido no R160).
 *
 * (B2) CSGUARD=1  guarda de ABI nos callees DIRETOS de sub_006999f6: se um
 *     deles muda `esi`/`ebx`/`edi` do chamador, imprime o nome e os valores.
 *     E' a medicao direta de "quem destroi callee-saved".
 *
 * Todos os knobs sao OFF por default e o wrapper e' sempre pass-through puro:
 * build_f3d.sh renomeia os corpos (sub_X -> sub_X_lifted) e esta unidade ocupa
 * o nome original, entao TODOS os call-sites (diretos e a fntab) passam aqui.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define T47_TEXT_LO 0x00401000u
#define T47_TEXT_HI 0x00d1ea00u
#define T47_HEAP_LO 0x10000000u
#define T47_HEAP_HI 0x30000000u

void mem_commit(uint32_t addr, uint32_t size);

/* ------------------------------------------------------------------ knobs */
static int t47_env_on(const char *n){
    const char *e = getenv(n);
    return e && *e && *e != '0';
}
static int t47_tid_on(void){ static int v = -1; if (v < 0) v = t47_env_on("TIDPROBE"); return v; }
/* EPIRING=1 grava o anel SO' com o destrutor 0x6999f6 na pilha (o suspeito do
 * card); EPIRING=all grava sempre.  Sem esse recorte o anel e' caro: 16 144
 * call-sites do epilogo e o gate cai de 9 fps para 1,7 fps (medido no R180A). */
static int t47_epi_mode = -1;
static int t47_epi_on(void){
    if (t47_epi_mode >= 0) return t47_epi_mode;
    { const char *e = getenv("EPIRING");
      t47_epi_mode = !e ? 0 : (!*e || *e == '0') ? 0 : (strcmp(e, "all") == 0) ? 2 : 1; }
    return t47_epi_mode;
}
static int t47_csg_on(void){ static int v = -1; if (v < 0) v = t47_env_on("CSGUARD");  return v; }

static uint32_t t47_rd(uint32_t a, uint32_t dflt){
    return mem_is_committed(a) ? MR32(a) : dflt;
}
static uint8_t t47_rd8(uint32_t a, uint8_t dflt){
    return mem_is_committed(a) ? MR8(a) : dflt;
}

/* ===================================================================== (B) */
static int g_dtor_depth;                 /* >0 quando o destrutor 0x6999f6 roda */
/* Anel das ULTIMAS entradas SUSPEITAS do epilogo SEH compartilhado.  Ele so'
 * grava quando o frame ou os valores que vai POPAR nao parecem legitimos: um
 * anel de todas as entradas (16 144 call-sites) custava 6x de fps e nunca
 * alcancava o ponto da corrupcao, que acontece muito antes do spin. */
#define T47_RING 32
typedef struct {
    uint32_t seq, esp, ebp, resume, seh_prev;
    uint32_t saved_edi, saved_esi, saved_ebx;   /* o que os pops vao carregar */
    uint32_t cur_esi, cur_ebx, cur_edi;
    void    *host_ra;                            /* quem chamou o epilogo     */
} t47_epi_t;
static t47_epi_t g_epi[T47_RING];
static unsigned  g_epi_seq, g_epi_n, g_epi_bad;

void t47_ring_dump(const char *why){
    unsigned total = g_epi_n < T47_RING ? g_epi_n : T47_RING;
    fprintf(stderr, "[t47] epilogue ring dump (%s): %u suspicious entries (of %u calls), %u total suspicious\n",
            why ? why : "?", total, g_epi_seq, g_epi_bad);
    for (unsigned i = 0; i < total; i++){
        unsigned k = (g_epi_n - total + i) % T47_RING;
        t47_epi_t *e = &g_epi[k];
        fprintf(stderr, "[t47]  #%u esp=%08x ebp=%08x d=%08x resume=%08x seh=%08x"
                        " pops[edi=%08x esi=%08x ebx=%08x] live[esi=%08x ebx=%08x edi=%08x] ra=%p\n",
                e->seq, e->esp, e->ebp, e->ebp - e->esp, e->resume,
                e->seh_prev, e->saved_edi, e->saved_esi, e->saved_ebx,
                e->cur_esi, e->cur_ebx, e->cur_edi, e->host_ra);
    }
    fflush(stderr);
}

static int t47_in_text(uint32_t v){ return v >= T47_TEXT_LO && v < T47_TEXT_HI; }

static void t47_epi_note(CPU *c){
    uint32_t d = c->ebp - c->esp;
    uint32_t resume = t47_rd(c->esp, 0), seh = t47_rd(c->ebp - 0x0c, 0);
    uint32_t s_edi = t47_rd(c->esp + 0x08, 0), s_esi = t47_rd(c->esp + 0x0c, 0),
             s_ebx = t47_rd(c->esp + 0x10, 0);
    int bad_resume = !t47_in_text(resume);
    int bad_d      = (c->esp > c->ebp) || d > 0x4000u;
    /* o registro SEH anterior tem de viver na MESMA pilha (as threads tem
     * pilhas em faixas diferentes: 0x05fe.... no main, 0x602f.... no NetClient,
     * por isso a janela e' em torno de esp e nao uma faixa fixa). */
    int bad_seh    = !(seh == 0xffffffffu
                       || (seh > c->esp ? seh - c->esp < 0x00100000u
                                        : c->esp - seh < 0x00100000u));
    /* o sintoma exato do card: o epilogo vai carregar um ENDERECO DE CODIGO
     * num callee-saved.  Nenhuma convencao x86 faz isso de proposito; quando
     * acontece, esse `pop` leu a pilha do CHAMADOR. */
    int code_into_reg = t47_in_text(s_esi) || t47_in_text(s_ebx) || t47_in_text(s_edi);
    if (!(bad_resume || bad_d || bad_seh || code_into_reg)) { g_epi_seq++; return; }
    {
        t47_epi_t *e = &g_epi[g_epi_n % T47_RING];
        g_epi_n++; g_epi_bad++;
        e->seq = ++g_epi_seq; e->esp = c->esp; e->ebp = c->ebp; e->resume = resume;
        e->seh_prev = seh; e->saved_edi = s_edi; e->saved_esi = s_esi; e->saved_ebx = s_ebx;
        e->cur_esi = c->esi; e->cur_ebx = c->ebx; e->cur_edi = c->edi;
        e->host_ra = __builtin_return_address(0);
        /* os 12 primeiros sao o que interessa; o resto so' conta */
        if (g_epi_bad <= 12)
            fprintf(stderr, "[t47] BAD epilogue #%u esp=%08x ebp=%08x d=%08x resume=%08x%s"
                            " seh=%08x%s pops[edi=%08x esi=%08x ebx=%08x]%s live[esi=%08x ebx=%08x edi=%08x] ra=%p\n",
                    e->seq, e->esp, e->ebp, d, resume, bad_resume ? "!" : "",
                    seh, bad_seh ? "!" : "", s_edi, s_esi, s_ebx, code_into_reg ? " CODE!" : "",
                    c->esi, c->ebx, c->edi, e->host_ra);
    }
}

/* ===================================================================== (E) */
/* SEHFIX3=1 (card t_7a97ac19): o par SEH do PROPRIO EXE -- __EH_prolog3
 * 0x8adf27 / 0x8adf5a e __SEH_epilog 0x8adfff (16144 call-sites) -- e' o unico
 * lugar onde ebx/esi/edi/ebp sao salvos e restaurados, e o epilogo DERIVA o esp
 * do ebp (`mov esp,ebp; pop ebp; push ecx; ret`).  Se qualquer chamada entre os
 * dois deixar ebp trocado, o epilogo calcula esp a partir do lixo: medido no
 * TER13, sub_009ce773 (HUD/scoreboard, chamado de [vt+0xa8] de sub_009cd7a7)
 * ENTRA no epilogo com ebp=1 -> `mov ecx,[ebp-0xc]` = 0xfffffff5 (fault),
 * `mov esp,ebp` = 1, `pop ebp` = 0 e a funcao RETORNA com ebp=0 esp=9 -> o
 * chamador morre no acesso seguinte (SIGSEGV esp=0xfffffffd, eip=0).
 *
 * Correcao: no par prolog/epilog, LIFO (1:1 por construcao de funcao):
 *   - prolog: guarda esi/edi/ebx da ENTRADA (valor do chamador) e ebp da SAIDA
 *     (base da moldura P, que o epilogo precisa para `mov esp,ebp`);
 *   - epilog: restaura ebp=P ANTES do corpo (conserta esp e o `[ebp-0xc]`) e
 *     devolve esi/edi/ebx do chamador DEPOIS (o `pop` do epilogo pode ler slots
 *     deslocados; o contrato callee-saved e' do guest, nao do lift).
 * Sanidade: o esp do epilogo tem de estar a menos de 0x4000 do esp do prolog e
 * o par so' e' aplicado com a pilha LIFO casada; sem isso e' pass-through.
 * Knobs: SEHFIX3=1 (corrige), SEH3DBG=1 (log de cada caso corrigido). */
#define T47_SEH3_N 512
static struct { uint32_t esp_in, esi, edi, ebx, ebp_frame; } t47_seh3[T47_SEH3_N];
static int t47_seh3_n;
static long t47_seh3_fix, t47_seh3_skip;
static int t47_seh3_on(void){ static int v = -1; if (v < 0) v = t47_env_on("SEHFIX3"); return v; }
static int t47_seh3_dbg(void){ static int v = -1; if (v < 0) v = t47_env_on("SEH3DBG"); return v; }

void sub_008adf27_lifted(CPU *c);
void sub_008adf5a_lifted(CPU *c);
static int  t47_r3_on(void);
static void t47_r3_report(CPU *c, const char *who, uint32_t esi, uint32_t ebx, uint32_t edi);
static void t47_seh3_prolog(CPU *c, void (*body)(CPU*), const char *who){
    int on = t47_seh3_on();
    int idx = -1;
    uint32_t s = 0, b = 0, d = 0, ei = 0;
    if (on && t47_seh3_n < T47_SEH3_N){
        idx = t47_seh3_n++;
        s = c->esi; b = c->ebx; d = c->edi; ei = c->esp;
        t47_seh3[idx].esi = s; t47_seh3[idx].edi = d; t47_seh3[idx].ebx = b;
        t47_seh3[idx].esp_in = ei; t47_seh3[idx].ebp_frame = 0;
    }
    { int onr = t47_r3_on(); uint32_t s2 = c->esi, b2 = c->ebx, d2 = c->edi;
      body(c);
      if (onr) t47_r3_report(c, who, s2, b2, d2); }
    if (idx >= 0) t47_seh3[idx].ebp_frame = c->ebp;   /* P: base da moldura */
}
void sub_008adf27(CPU *c){ t47_seh3_prolog(c, sub_008adf27_lifted, "sub_008adf27"); }
void sub_008adf5a(CPU *c){ t47_seh3_prolog(c, sub_008adf5a_lifted, "sub_008adf5a"); }

void sub_008adfff_lifted(CPU *c);
void sub_008adfff(CPU *c){
    if (t47_epi_on()) t47_epi_note(c);
    /* SEHFIX3 (card t_7a97ac19): ver o bloco (E) abaixo.  O epilogo DERIVA o esp
     * do ebp, entao a base da moldura tem de estar certa ANTES do corpo; esi/edi/
     * ebx sao devolvidos DEPOIS (o `pop` dele pode ler slots deslocados). */
    { static int on = -2;
      if (on == -2){ const char *e = getenv("SEHFIX3"); on = (e && *e && *e != '0'); }
      /* SEH3DBG=1 sem SEHFIX3: so' OBSERVA.  Mede quantos epilogos entram com ebp
       * fora da pilha (o crash do card: esp=0xfffffffd deriva de `mov esp,ebp`
       * no epilogo) e imprime o host backtrace de cada um. */
      if (on < 0) on = 0;
      if (!on && t47_seh3_dbg() && t47_seh3_fix < 12 &&
          !((c->ebp >= 0x03000000u && c->ebp < 0x09000000u) ||
            (c->ebp >= 0x58000000u && c->ebp < 0x80000000u))){
          t47_seh3_fix++;
          fprintf(stderr, "\n[seh3] EPILOGO com ebp=0x%08x esp=0x%08x eip=0x%08x ESI=%08x EDI=%08x\n",
                  c->ebp, c->esp, c->eip, c->esi, c->edi);
          { void *bt[32]; int nb = backtrace(bt, 32);
            fprintf(stderr, "[seh3] host bt:\n"); backtrace_symbols_fd(bt, nb, 2); }
          fflush(stderr);
      }
      if (on && t47_seh3_n > 0){
          int i = --t47_seh3_n;
          uint32_t P = t47_seh3[i].ebp_frame, ei = t47_seh3[i].esp_in;
          if (P && (c->esp >= ei ? c->esp - ei < 0x4000u : ei - c->esp < 0x4000u)){
              if (c->ebp != P){
                  t47_seh3_fix++;
                  if (t47_seh3_dbg() && t47_seh3_fix <= 40)
                      fprintf(stderr, "[seh3] epilog: ebp %08x -> %08x (%s) esp=%08x\n",
                              c->ebp, P, (c->ebp < 0x10000u) ? "INTEIRO PEQUENO" : "trocado", c->esp);
              }
              c->ebp = P;
              sub_008adfff_lifted(c);
              c->esi = t47_seh3[i].esi; c->edi = t47_seh3[i].edi; c->ebx = t47_seh3[i].ebx;
              return;
          }
          t47_seh3_skip++;
      } }
    sub_008adfff_lifted(c);
}

/* ===================================================================== (A) */
void sub_008e1e69_lifted(CPU *c);
void sub_008bb572(CPU *c);            /* getInt(pkt, key): eax = valor        */

static uint32_t t47_peek_tid(CPU *c, uint32_t pkt){
    CPU save = *c;
    uint32_t v;
    c->esp -= 0x100u;                 /* area livre abaixo do frame do handler */
    PUSH32(0x00e91a54u);              /* "TID"                                 */
    PUSH32(0x008e1e81u);              /* retorno de mentira                   */
    c->ecx = pkt;
    sub_008bb572(c);
    v = c->eax;
    *c = save;
    return v;
}

void sub_008e1e69(CPU *c){
    if (!t47_tid_on()){ sub_008e1e69_lifted(c); return; }
    {
        static int n;
        uint32_t self = c->ecx;
        uint32_t pkt  = t47_rd(c->esp + 4u, 0);
        uint32_t exp  = t47_rd(self + 0x114u, 0xaaaaaaaa);
        uint32_t p124 = t47_rd(self + 0x124u, 0xaaaaaaaa);
        uint8_t  f120 = t47_rd8(self + 0x120u, 0xee);
        uint32_t tid  = t47_peek_tid(c, pkt);
        uint32_t gc   = t47_rd(0x0116e390u, 0);
        int show = n < 20;
        if (show)
        fprintf(stderr, "[t47] ECHO handler #%d this=%08x pkt=%08x tid_msg=%08x"
                        " [this+114](expected)=%08x match=%s  [this+124]=%08x"
                        " [this+120]=%02x GameClient[0x116e390]=%08x%s\n",
                n, self, pkt, tid, exp, (tid == exp) ? "YES" : "no", p124, f120, gc,
                (self == gc) ? " (this IS the GameClient)" : "");
        if (n == 0){ void guest_backtrace(CPU*, int); guest_backtrace(c, 12); }
        n++;
        sub_008e1e69_lifted(c);
        if (show)
        fprintf(stderr, "[t47]  -> after: [this+114]=%08x [this+120]=%02x"
                        " (120 set by THIS handler: %s)\n",
                t47_rd(self + 0x114u, 0xaaaaaaaa), t47_rd8(self + 0x120u, 0xee),
                (t47_rd8(self + 0x120u, 0) && !f120) ? "YES" : "no");
        fflush(stderr);
    }
}

/* ==================================================================== (B2) */
/* Guarda de ABI.  O destrutor 0x6999f6 guarda `this` em esi e faz 8 chamadas
 * sem recarregar; um callee que devolva esi/ebx/edi diferentes e' o culpado. */
static uint32_t g_dtor_this;

static void t47_cs_report(CPU *c, const char *who, uint32_t esi, uint32_t ebx, uint32_t edi){
    if (c->esi == esi && c->ebx == ebx && c->edi == edi) return;
    fprintf(stderr, "[t47] ABI %s changed callee-saved at dtor this=%08x:"
                    " esi %08x->%08x ebx %08x->%08x edi %08x->%08x (esp=%08x ebp=%08x)\n",
            who, g_dtor_this, esi, c->esi, ebx, c->ebx, edi, c->edi, c->esp, c->ebp);
    t47_ring_dump(who);
}

/* Sem recorte de "estou dentro do destrutor 0x6999f6": o objcopy renomeia a
 * DEFINICAO e as REFERENCIAS dentro do mesmo .o, entao o call do deleting
 * destructor 0x69b118 (que esta no shard_0021.o, o mesmo do corpo) vai direto
 * em sub_006999f6_lifted e o wrapper nunca ve a entrada (medido no R184A:
 * depth=0 no alarme).  A guarda tem de ser incondicional. */
#define T47_CSWRAP(fn)                                        \
    void fn##_lifted(CPU *c);                                 \
    void fn(CPU *c){                                          \
        uint32_t s = 0, b = 0, d = 0;                         \
        int on = t47_csg_on();                                \
        if (on){ s = c->esi; b = c->ebx; d = c->edi; }        \
        fn##_lifted(c);                                       \
        if (on) t47_cs_report(c, #fn, s, b, d);               \
    }

T47_CSWRAP(sub_006995c8)
T47_CSWRAP(sub_0081397d)
T47_CSWRAP(sub_0069ab81)
T47_CSWRAP(sub_0069a9c1)

/* o destrutor de container 0x69a970 e' chamado com (this+0x38); quando o
 * registrador ja' vem trocado, o anel mostra quem popou o que. */
void t47_ring_dump(const char *);
void t47_container_alarm(CPU *c, uint32_t got, uint32_t want);
int  t47_in_dtor(void);
uint32_t t47_dtor_this(void);
void sub_0069a970_lifted(CPU *c);
void sub_0069a970(CPU *c){
    uint32_t s = 0, b = 0, d = 0;
    int guard = t47_csg_on();
    if (guard){ s = c->esi; b = c->ebx; d = c->edi; }
    /* o `this` de um container tem de ser um objeto de heap; qualquer outra
     * coisa (endereco de codigo, NULL, lixo) e' o sintoma do R160.  O alarme
     * nao depende do destrutor 0x6999f6 estar na pilha: no R183A o spin foi
     * alcancado SEM ele, entao a condicao tem de ser o proprio argumento. */
    if (!(c->ecx >= T47_HEAP_LO && c->ecx < T47_HEAP_HI)){
        t47_container_alarm(c, c->ecx, g_dtor_this + 0x38u);
        /* (card t_a7f21738 / R200) DTORGUARD=1: um destrutor de container cujo
         * `this` nao e' objeto de heap nao tem o que destruir -- rodar o corpo
         * percorre memoria que nao e' container (foi o que consumiu o laco de
         * frame do R160/R180: ~4e9 iteracoes, uma pagina por fault, 20 000
         * faults seguidos no R204A).  Pular deixa, no pior caso, um objeto que
         * nunca existiu.  OFF por default (mesma politica dos outros knobs). */
        static int dg = -1;
        if (dg < 0){ const char *e = getenv("DTORGUARD"); dg = (e && *e && *e != '0'); }
        if (dg){
            static int said = 0;
            if (said < 8){ said++;
                fprintf(stderr, "[t47] DTORGUARD: skipping container dtor with this=%08x"
                                " (not a heap object; eip=%08x)\n", c->ecx, c->eip); }
            if (guard) t47_cs_report(c, "sub_0069a970", s, b, d);
            return;
        }
    }
    sub_0069a970_lifted(c);
    if (guard) t47_cs_report(c, "sub_0069a970", s, b, d);
}

/* o destrutor de container 0x69a970 e' chamado com (this+0x38); quando o `this`
 * esta' certo mas o registrador nao, o anel mostra quem popou o que. */
void sub_006999f6_lifted(CPU *c);
void sub_006999f6(CPU *c){
    static int on = -1;
    int probe, mismatch = 0;
    uint32_t entry_esi = c->esi;
    if (on < 0) on = t47_env_on("DDTOR");
    probe = g_dtor_depth == 0;
    if (probe){ g_dtor_this = c->ecx; }
    g_dtor_depth++;
    if (on)
        fprintf(stderr, "[t47] dtor 0x6999f6 enter this=%08x esi=%08x ebx=%08x edi=%08x esp=%08x ebp=%08x\n",
                c->ecx, c->esi, c->ebx, c->edi, c->esp, c->ebp);
    sub_006999f6_lifted(c);
    g_dtor_depth--;
    if (c->esi != entry_esi && g_dtor_depth == 0){
        mismatch = 1;
        fprintf(stderr, "[t47] dtor 0x6999f6: esi was %08x on entry, is %08x on exit\n",
                entry_esi, c->esi);
    }
    if (on || mismatch)
        fprintf(stderr, "[t47] dtor 0x6999f6 exit  this=%08x esi=%08x ebx=%08x edi=%08x\n",
                g_dtor_this, c->esi, c->ebx, c->edi);
    if (mismatch) t47_ring_dump("dtor exit");
}

/* chamado quando o destrutor de container roda com o `this` errado */
void t47_container_alarm(CPU *c, uint32_t got, uint32_t want){
    fprintf(stderr, "[t47] container 0x69a970 entered with this=%08x, expected %08x"
                    " (dtor this=%08x depth=%d) esi=%08x edi=%08x esp=%08x ebp=%08x eip=%08x\n",
            got, want, g_dtor_this, g_dtor_depth, c->esi, c->edi, c->esp, c->ebp, c->eip);
    { void guest_backtrace(CPU*, int); guest_backtrace(c, 14); }
    {   /* a pilha no ponto do alarme: e' ela que mostra o desbalanco.  O frame
         * do destrutor 0x6999f6 tem [ebp]=ebp do chamador, [ebp-4]=estado SEH,
         * [ebp-8]=handler, [ebp-0xc]=registro SEH anterior. */
        fprintf(stderr, "[t47]  frame[ebp+0]=%08x [ebp-4]=%08x [ebp-8]=%08x [ebp-0xc]=%08x"
                        " | [esp]=%08x [esp+4]=%08x [esp+8]=%08x [esp+c]=%08x [esp+10]=%08x"
                        " [esp+14]=%08x [esp+18]=%08x [esp+1c]=%08x\n",
                t47_rd(c->ebp, 0), t47_rd(c->ebp - 4, 0), t47_rd(c->ebp - 8, 0),
                t47_rd(c->ebp - 0x0c, 0), t47_rd(c->esp, 0), t47_rd(c->esp + 4, 0),
                t47_rd(c->esp + 8, 0), t47_rd(c->esp + 0x0c, 0), t47_rd(c->esp + 0x10, 0),
                t47_rd(c->esp + 0x14, 0), t47_rd(c->esp + 0x18, 0), t47_rd(c->esp + 0x1c, 0)); }
    t47_ring_dump("container bad this");
}

/* ===================================================================== (C) */
/* (card t_c539c993) STRDUMP=1: envolve sub_0085984e (o FORMATADOR chamado de
 * sub_0078dda8 em 0x78de0d / 0x78deae) para medir os dois argumentos:
 *   ecx = std::string de SAIDA (this, o objeto em [ebp-0x10])
 *   edx = std::string de ENTRADA, cujo buffer de caracteres o laco percorre
 *         BYTE A BYTE comparando com o `end()` da mesma string.
 * O cliente (com MANIPARG=1) para em `present 480` dentro desse laco, andando
 * uma pagina (0x1000) por fault: ou o objeto de entrada nao e' o que o lift
 * pensa (layout/ponteiro errado), ou o `end()` que ele devolve e' enorme.  O
 * dump dos dwords crus do objeto distingue os dois sem chutar. */
void sub_0085984e_lifted(CPU *c);
static int t47_str_on(void){ static int v = -1; if (v < 0) v = t47_env_on("STRDUMP"); return v; }

static void t47_str_text(uint32_t p, int n){
    if (!p || !mem_is_committed(p)){ fprintf(stderr, "<uncommitted>"); return; }
    fprintf(stderr, "\"");
    for (int i = 0; i < n; i++){
        uint8_t b = t47_rd8(p + (uint32_t)i, 0);
        if (!b) { fprintf(stderr, "\""); return; }
        fprintf(stderr, "%c", (b >= 0x20 && b < 0x7f) ? b : '.');
    }
    fprintf(stderr, "\"...");
}

/* mem_is_committed() so' conhece o que passou por mem_commit(): o demand pager
 * faz mprotect() direto no handler de SIGSEGV e NAO marca o bitmap.  Uma pagina
 * servida por fault le' ZEROS (anonimo) e o bitmap continua dizendo "nao", entao
 * toda leitura daqui tem de COMMITAR antes (mem_commit e' 16 KB e idempotente). */
static void t47_commit_readable(uint32_t a, uint32_t size){ mem_commit(a & ~0x3FFFu, size); }

void sub_0085984e(CPU *c){
    if (t47_str_on()){
        static int n;
        uint32_t dst = c->ecx, src = c->edx, ret = t47_rd(c->esp, 0);
        if (n < 300){
            uint32_t d[12];
            if (src >= 0x1000u && src < 0xF0000000u) t47_commit_readable(src, 0x40);
            for (int i = 0; i < 12; i++) d[i] = MR32(src + 4u * (unsigned)i);
            int heap = src >= T47_HEAP_LO && src < T47_HEAP_HI;
            fprintf(stderr, "[t47] strfmt #%d ret=%08x dst=%08x src=%08x %s dwords:",
                    n, ret, dst, src, heap ? "heap" : "NOT-HEAP");
            for (int i = 0; i < 12; i++) fprintf(stderr, " %08x", d[i]);
            fprintf(stderr, "\n[t47]        as ss[ptr,size,res]=%08x/%08x/%08x  text@ptr=",
                    d[0], d[4], d[5]);
            if (d[0] && d[0] < 0xF0000000u) t47_commit_readable(d[0], 0x80);
            t47_str_text(d[0], 40);
            fprintf(stderr, "  text@obj=");
            t47_str_text(src, 40);
            fprintf(stderr, "\n");
            if (n == 0){ void guest_backtrace(CPU*, int); guest_backtrace(c, 14); }
            fflush(stderr);
        }
        n++;
    }
    sub_0085984e_lifted(c);
}

/* ===================================================================== (D) */
/* (card t_c539c993) R3GUARD=1: a MESMA guarda de ABI do (B2), agora nos
 * callees DIRETOS de sub_0078e3b8 -- o montador da mensagem do
 * "UpdateUserStatusTransaction" (EA backend).  Medido no R192A (gtrace):
 *   [gt]> 0078e3b8 ret=0066c0ad ecx=14aeb2f0     <- `this` VALIDO (heap, alinhado)
 *   [t47] strfmt #0 src=743b5b63                 <- mas o formatter recebe esi+0x40 disto
 * => entre a entrada e o `call sub_0078dda8` algum callee devolveu `esi`
 * trocado (a familia do R180, agora no frame do montador).  Estes quatro
 * wrappers dizem QUAL. */
static int t47_r3_on(void){ static int v = -1; if (v < 0) v = t47_env_on("R3GUARD"); return v; }

static void t47_r3_report(CPU *c, const char *who, uint32_t esi, uint32_t ebx, uint32_t edi){
    if (c->esi == esi && c->ebx == ebx && c->edi == edi) return;
    fprintf(stderr, "[t47] R3 ABI %s changed callee-saved: esi %08x->%08x ebx %08x->%08x"
                    " edi %08x->%08x (esp=%08x ebp=%08x eip=%08x)\n",
            who, esi, c->esi, ebx, c->ebx, edi, c->edi, c->esp, c->ebp, c->eip);
    fflush(stderr);
}

#define T47_R3WRAP(fn)                                        \
    void fn##_lifted(CPU *c);                                 \
    void fn(CPU *c){                                          \
        int on = t47_r3_on();                                 \
        uint32_t s = c->esi, b = c->ebx, d = c->edi;          \
        fn##_lifted(c);                                       \
        if (on) t47_r3_report(c, #fn, s, b, d);               \
    }

/* (card t_c539c993) MEDIDO com R3GUARD=1 (R198A): o corpo liftado de
 * sub_004010d2 (o thunk `jmp 0x402f3a` = `operator<<(ostream&, const char*)`
 * do proprio exe, prologo /GS+EH 0x8adf5a, epilogo 0x8adfff) DEVOLVE esi/ebx/
 * edi trocados em TODA chamada:
 *   esi f00000fe->a5f605e0  ebx 05fed3dc->05fed3f8  edi 05fed3f8->00000004
 * e os valores que sobram sao ponteiros para .rdata (0xa5f6xxxx = literais do
 * jogo).  Quem paga a conta e' sub_0078dda8, que guarda o `this` da mensagem
 * em esi e o usa depois do call: `c->edx = esi+0x10` vira lixo e o formatador
 * sub_0085984e percorre um std::string que nao existe (o laco do card).
 * AAB: OPSAVEREG=1 restaura os tres registradores na fronteira, que e' o que o
 * msvcp_guarded ja' faz para todo import do MSVCP90 (mesma classe de bug). */
static int t47_opsave_on(void){ static int v = -1; if (v < 0) v = t47_env_on("OPSAVEREG"); return v; }

void sub_004010d2_lifted(CPU *c);
void sub_004010d2(CPU *c){
    uint32_t s = c->esi, b = c->ebx, d = c->edi;
    sub_004010d2_lifted(c);
    if (t47_opsave_on()){
        if (c->esi != s || c->ebx != b || c->edi != d){
            static int n; if (n < 5){ n++;
                fprintf(stderr, "[t47] opsavereg: sub_004010d2 esi %08x->%08x ebx %08x->%08x edi %08x->%08x (restored)\n",
                        s, c->esi, b, c->ebx, d, c->edi); fflush(stderr); } }
        c->esi = s; c->ebx = b; c->edi = d;
    } else if (t47_r3_on()) t47_r3_report(c, "sub_004010d2", s, b, d);
}
/* a variante antiga (so' reporta) sai da lista para nao duplicar o wrapper */

T47_R3WRAP(sub_0040329c)   /* aloca (PUSH32(0xc) antes do call)   */
T47_R3WRAP(sub_0059e69a)
T47_R3WRAP(sub_00687443)

/* Os dois frames da cadeia, com o ENDERECO DE RETORNO na entrada: e' ele que
 * diz QUEM chamou de verdade (o guest_backtrace heuristico confunde os frames
 * de __EH_epilog3 com callers). */
void sub_0078e3b8_lifted(CPU *c);
void sub_0078e3b8(CPU *c){
    int on = t47_r3_on();
    if (on) fprintf(stderr, "[t47] R3 enter sub_0078e3b8 ret=%08x ecx=%08x esi=%08x esp=%08x ebp=%08x\n",
                    t47_rd(c->esp, 0), c->ecx, c->esi, c->esp, c->ebp);
    sub_0078e3b8_lifted(c);
    if (on) fprintf(stderr, "[t47] R3 exit  sub_0078e3b8 esi=%08x edi=%08x ebx=%08x eax=%08x\n",
                    c->esi, c->edi, c->ebx, c->eax);
    if (on) fflush(stderr);
}

void sub_0078dda8_lifted(CPU *c);
void sub_0078dda8(CPU *c){
    int on = t47_r3_on();
    uint32_t s = c->esi, b = c->ebx, d = c->edi;
    if (on) fprintf(stderr, "[t47] R3 enter sub_0078dda8 ret=%08x ecx=%08x esi=%08x arg=[esp+4]=%08x\n",
                    t47_rd(c->esp, 0), c->ecx, c->esi, t47_rd(c->esp + 4u, 0));
    sub_0078dda8_lifted(c);
    if (on){ fprintf(stderr, "[t47] R3 exit  sub_0078dda8 esi=%08x edi=%08x ebx=%08x eax=%08x\n",
                        c->esi, c->edi, c->ebx, c->eax); fflush(stderr); }
    if (on) t47_r3_report(c, "sub_0078dda8", s, b, d);
}

/* selfcheck: sem esta linha nao da' para saber se os knobs chegaram ao cliente
 * (o boot DA RE-EXEC e o R183A mostrou zero linhas [t47] com tudo ligado). */
__attribute__((constructor)) static void t47_selfcheck(void){
    fprintf(stderr, "[t47] probe built in: TIDPROBE=%d EPIRING=%d CSGUARD=%d DDTOR=%d STRDUMP=%d\n",
            t47_tid_on(), t47_epi_on(), t47_csg_on(), t47_env_on("DDTOR"), t47_str_on());
}

int t47_in_dtor(void){ return g_dtor_depth > 0; }
uint32_t t47_dtor_this(void){ return g_dtor_this; }
