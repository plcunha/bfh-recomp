/* pool_fparwatch.c — card t_4dbe79ac.
 *
 * MEDIDO (primeira rodada com FPARLOG): a janela 0x410082..0x41008b esta' SADIA.
 *   [fpar] A-410058 presents=401 esp_pre=05feed98 esp_post=05feeda4 delta=-12
 *   [fpar] L-41008b presents=401 esp=05feeda4 top=88dff3aa
 * em 395..401, inclusive o 401 (join).  Ninguem troca o esp do frame ali.
 *
 * MEDIDO (FPARWATCH=1): o estrago entra por uma SEGUNDA chamada a 0x4886b5 no
 * mesmo present 401, com um CPU zerado:
 *   [fparw] exe-4886b5 #4 present=401 esp=05feeda0 ... ret=00410093   <- laco do frame, sadio
 *   [fparw] rdx-f5f4f  #1 present=401 esp=05fedcc8 ret=701f7551
 *   [fparw] exe-4886b5 #5 present=401 esp=00000010 ecx=00000000 ebp=00000000 ret=deadbeef
 * Ou seja: o call site do crash NAO e' 0x41008e; e' uma chamada fora do laco do
 * frame, feita com um CPU cujo esp e' lixo.  Este wrapper loga essa chamada com
 * o backtrace do HOST (nomes de funcao do proprio binario) para nomear quem a
 * faz, e o ponteiro do CPU para separar os CPUs.
 *
 * FPARWATCH=1 liga (a partir do present 398).  Os simbolos originais sao
 * renomeados por objcopy no build (build_f3d.sh) para *_lifted. */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <execinfo.h>

void sub_701f5f4f_lifted(CPU *c);
void sub_004886b5_lifted(CPU *c);
extern unsigned long com_present_total(void);

static int fw_on(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("FPARWATCH"); v = (e && *e) ? atoi(e) : 0; }
    return v;
}

/* pilha de guest plausivel: imagem 0x00400000..0x012c3000, heap 0x10000000+,
 * pilhas de thread 0x60000000+ (win32_ext.c g_tstack_next). */
static int esp_bogus(uint32_t esp){
    if (!mem_is_committed(esp)) return 1;
    if (esp < 0x00100000u) return 2;
    if (esp > 0x012c3000u && esp < 0x10000000u) return 3;
    return 0;
}

static void fw_bt(int depth){
    void *bt[24];
    int n = backtrace(bt, 24);
    char **s = backtrace_symbols(bt, n);
    for (int i = 0; s && i < n && i < depth; i++)
        fprintf(stderr, "    [fparw-bt] %s\n", s[i]);
    free(s);
    fflush(stderr);
}

static void fw_log(const char *tag, CPU *c, unsigned long *n){
    static unsigned long cap = 0;
    if (!cap){ const char *e = getenv("FPARWATCH_CAP"); cap = (e && *e) ? strtoul(e, 0, 0) : 20000ul; }
    if (*n >= cap) return;
    (*n)++;
    fprintf(stderr, "[fparw] %-10s #%lu present=%lu cpu=%p eip=%08x esp=%08x ecx=%08x ebp=%08x ret=%08x%s\n",
            tag, *n, com_present_total(), (void*)c, c->eip, c->esp, c->ecx, c->ebp,
            mem_is_committed(c->esp) ? MR32(c->esp) : 0xdeadbeefu,
            esp_bogus(c->esp) ? "   <<< esp BOGUS" : "");
    if (esp_bogus(c->esp)){ fprintf(stderr, "    [fparw] host backtrace do call site:\n"); fw_bt(20); }
    else if ((*n & 31ul) == 0) fflush(stderr);
}

void sub_701f5f4f(CPU *c){
    static unsigned long n = 0;
    if (fw_on() && com_present_total() >= 398ul) fw_log("rdx-f5f4f", c, &n);
    sub_701f5f4f_lifted(c);
}

void sub_004886b5(CPU *c){
    static unsigned long n = 0;
    if (fw_on() && com_present_total() >= 398ul) fw_log("exe-4886b5", c, &n);
    sub_004886b5_lifted(c);
}

/* ------------------------------------------------------------------------
 * (card t_7bded549) Guard de esp no fast path do RendDX9 liftado.
 *
 * O shard do RendDX9 e' pre-compilado (/tmp/rdxobj); mudar cpu.h nao chega
 * la'.  Recompilado com -DNFSU2_ESPCHK, POP32/PUSH32/leave chamam estas duas
 * funcoes com (site=__func__:__LINE__, esp_pre, esp_post, ebp).  RDXESP=1
 * liga; sem ele sao duas chamadas vazias por instrucao de pilha.
 *
 * A transicao medida pelo card pai e' entre a ultima chamada sadia
 * (0x70053a51, esp=0x05feeaec) e 0x70053a88 (esp=0x1f7b475c, ebp=0), ou seja
 * dentro de sub_70006fb4/sub_7000a353 (HUD de score pos-join).  O `leave`
 * (esp = ebp) e' o escritor invisivel: sao 3484 sitios so' no shard_0015.
 * ---------------------------------------------------------------------- */
int g_rdxesp_on = 0;
__attribute__((constructor)) static void rx_init(void){
    const char *e = getenv("RDXESP");
    g_rdxesp_on = (e && *e) ? atoi(e) : 0;
}
static int rx_on(void){
    return g_rdxesp_on;
}
/* pilha de guest plausivel: top byte 0x03..0x09 ou 0x58..0x7f (imagem, heap
 * baixo, pilhas de thread), e committed.  Heap do host (0x1f.., 0x7f..) cai
 * fora. */
int rdx_esp_ok(uint32_t e){
    unsigned hi = e >> 24;
    if (!((hi >= 0x03u && hi <= 0x09u) || (hi >= 0x58u && hi <= 0x7fu))) return 0;
    return mem_is_committed(e);
}
static uint32_t rx_word(uint32_t a, int *ok){
    if (!mem_is_committed(a)){ *ok = 0; return 0; }
    *ok = 1; return MR32(a);
}
static int rx_text(uint32_t v){ return v >= 0x00401000u && v < 0x00783af1u; }

/* as tres funcoes do caminho HUD score -> RendDX9 medidas pelo card pai.
 * (card t_eb093bc6) RDXHOT=0 desliga esse log "de sequencia": com o guard em
 * TODOS os shards do EXE e do RendDX9 ele enchia o RDXESP_CAP antes do join e
 * os sitios com esp ruim nunca apareciam. */
static int rx_hot(const char *fn){
    static int on = -1;
    if (on < 0){ const char *e = getenv("RDXHOT"); on = !(e && *e && *e == '0'); }
    if (!on) return 0;
    return !strncmp(fn, "sub_70006fb4", 12) || !strncmp(fn, "sub_7000a353", 12) ||
           !strncmp(fn, "sub_70001442", 12);
}
static unsigned long rx_pres(void);
static void rx_line(const char *tag, unsigned long n, const char *what, const char *fn, int line, CPU *c,
                    uint32_t pre, uint32_t post, uint32_t val){
    int ok1 = 0, ok2 = 0, ok3 = 0, ok4 = 0;
    uint32_t bp = c ? c->ebp : 0;
    uint32_t w_sp = rx_word(pre, &ok1);
    uint32_t w_bp = rx_word(bp, &ok2);
    uint32_t w_b4 = rx_word(bp + 4u, &ok3);
    uint32_t w_b8 = rx_word(bp + 8u, &ok4);
    fprintf(stderr, "[%s] #%lu present=%lu %-5s %s:%d esp_pre=%08x%s esp_post=%08x%s"
                    " ebp=%08x esi=%08x edi=%08x eax=%08x ecx=%08x val=%08x%s"
                    " [esp_pre]=%08x%s [ebp]=%08x%s [ebp+4]=%08x%s [ebp+8]=%08x%s\n",
            tag, n, rx_pres(), what, fn, line,
            pre, rdx_esp_ok(pre) ? "" : "!",
            post, rdx_esp_ok(post) ? "" : "!",
            bp, c ? c->esi : 0, c ? c->edi : 0, c ? c->eax : 0, c ? c->ecx : 0,
            val, rx_text(val) ? "(TEXT)" : "",
            w_sp, ok1 ? "" : "?",
            w_bp, ok2 ? "" : "?",
            w_b4, ok3 ? "" : "?",
            w_b8, ok4 ? "" : "?");
    fflush(stderr);
}
static unsigned long rx_pres(void){
    extern unsigned long com_present_total(void);
    return com_present_total();
}

void rdx_espchk(const char *what, const char *fn, int line, struct CPU *c,
                uint32_t esp_pre, uint32_t esp_post, uint32_t val){
    static unsigned long n = 0, cap = 0;
    if (!rx_on()) return;
    if (!cap){ const char *e = getenv("RDXESP_CAP"); cap = (e && *e) ? strtoul(e, 0, 0) : 3000ul; }
    if (n >= cap) return;
    int bad = !rdx_esp_ok(esp_pre) || !rdx_esp_ok(esp_post);
    /* dentro do present do join, loga a sequencia inteira das 3 funcoes do
     * caminho (nao so' a anomalia): e' o que nomeia o sitio e o campo. */
    if (!bad && !(rx_hot(fn) && rx_pres() >= 393ul)) return;
    n++;
    rx_line("rdxesp", n, what, fn, line, c, esp_pre, esp_post, val);
    /* (card t_eb093bc6) a cadeia C que chegou no sitio: cada funcao liftada e'
     * um simbolo sub_XXXXXXXX, entao o backtrace do host NOMEIA quem chamou
     * quem ate' a instrucao que estragou o esp/ebp. */
    if (!rdx_esp_ok(esp_post) || !rdx_esp_ok(esp_pre)){
        static int bt_n = 0;
        if (bt_n < 4){
            bt_n++;
            void *bt[32]; int nb = backtrace(bt, 32);
            fprintf(stderr, "[rdxesp-bt] #%d cadeia HOST:\n", bt_n);
            backtrace_symbols_fd(bt, nb, 2);
            fflush(stderr);
        } }
}

void rdx_ebpchk(const char *what, const char *fn, int line, struct CPU *c,
                uint32_t ebp_pre, uint32_t ebp_now){
    static unsigned long n = 0, cap = 0;
    if (!rx_on()) return;
    if (!cap){ const char *e = getenv("RDXESP_CAP"); cap = (e && *e) ? strtoul(e, 0, 0) : 3000ul; }
    if (n >= cap) return;
    extern unsigned long com_present_total(void);
    { const char *e = getenv("RDXEBP_AT"); long at = (e && *e) ? atol(e) : 0;
      if (at > 0 && (long)com_present_total() < at) return; }
    /* so' o sinal: ebp de PILHA virou valor fora das pilhas */
    if (!rdx_esp_ok(ebp_pre) || rdx_esp_ok(ebp_now)) return;
    n++;
    fprintf(stderr, "[rdxebp] #%lu present=%lu %-6s %s:%d ebp %08x -> %08x  esp=%08x%s esi=%08x edi=%08x eax=%08x ecx=%08x edx=%08x\n",
            n, com_present_total(), what, fn, line, ebp_pre, ebp_now, c->esp,
            rdx_esp_ok(c->esp) ? "" : "  <<< esp TAMBEM FORA",
            c->esi, c->edi, c->eax, c->ecx, c->edx);
    fflush(stderr);
}

void rdx_enter(const char *fn, int line, struct CPU *c){
    static unsigned long n = 0, cap = 0;
    if (!rx_on()) return;
    if (!cap){ const char *e = getenv("RDXESP_CAP"); cap = (e && *e) ? strtoul(e, 0, 0) : 3000ul; }
    if (n >= cap) return;
    int bad = !rdx_esp_ok(c->esp);
    if (!bad && !(rx_hot(fn) && rx_pres() >= 393ul)) return;
    n++;
    rx_line("rdxent", n, "enter", fn, line, c, c->esp, c->esp, 0);
}

void rdx_dcall(const char *fn, int line, uint32_t tgt, struct CPU *c,
               uint32_t esp_pre, uint32_t esp_post){
    static unsigned long n = 0, cap = 0;
    if (!rx_on()) return;
    if (!cap){ const char *e = getenv("RDXESP_CAP"); cap = (e && *e) ? strtoul(e, 0, 0) : 3000ul; }
    if (n >= cap) return;
    int bad = !rdx_esp_ok(esp_pre) || !rdx_esp_ok(esp_post);
    int inrange = (tgt >= 0x70053000u && tgt < 0x70054000u);
    if (!bad && !inrange && !(rx_hot(fn) && rx_pres() >= 393ul)) return;
    n++;
    int ok1 = 0, ok2 = 0;
    uint32_t w0 = rx_word(esp_pre, &ok1), w1 = rx_word(esp_post, &ok2);
    fprintf(stderr, "[rdxdc] #%lu present=%lu %s:%d tgt=%08x esp_pre=%08x esp_post=%08x%s"
                    " ebp=%08x esi=%08x edi=%08x eax=%08x ecx=%08x edx=%08x"
                    " [esp_pre]=%08x%s [esp_post]=%08x%s\n",
            n, rx_pres(), fn, line, tgt, esp_pre, esp_post,
            bad ? "  <<< esp FORA DA PILHA" : "",
            c ? c->ebp : 0, c ? c->esi : 0, c ? c->edi : 0,
            c ? c->eax : 0, c ? c->ecx : 0, c ? c->edx : 0,
            w0, ok1 ? "" : "?", w1, ok2 ? "" : "?");
    fflush(stderr);
}

/* sub_7000a353 (0x7000a353): o `jmp [edx+0x1c]` da HUD de score.  Le
 * [ecx+0x5e8] -> objeto, [obj] -> vtable, [vt+0x1c] -> alvo do tail call.
 * Loga a cadeia inteira uma vez por present do join. */
void rdx_probe(const char *tag, struct CPU *c){
    static unsigned long n = 0;
    if (!rx_on()) return;
    if (n >= 12) return;
    n++;
    uint32_t obj = c->ecx, f = 0, vt = 0, tgt = 0;
    int of = 0, ov = 0, ot = 0;
    if (mem_is_committed(obj + 0x5e8u)){ f = MR32(obj + 0x5e8u); of = 1; }
    if (of && mem_is_committed(f)){ vt = MR32(f); ov = 1; }
    if (ov && mem_is_committed(vt + 0x1cu)){ tgt = MR32(vt + 0x1cu); ot = 1; }
    fprintf(stderr, "[rdxobj] #%lu present=%lu %s obj(ecx)=%08x [obj+5e8]=%08x%s"
                    " [[obj+5e8]]=vt=%08x%s [vt+1c]=%08x%s%s esp=%08x ebp=%08x esi=%08x\n",
            n, rx_pres(), tag, obj, f, of ? "" : "?",
            vt, ov ? "" : "?", tgt, ot ? "" : "?",
            rx_text(tgt) ? "(TEXT)" : "  <<< NAO E' .text",
            c->esp, c->ebp, c->esi);
    fflush(stderr);
}
