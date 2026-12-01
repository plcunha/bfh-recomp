/* Indirect call dispatch: guest address -> lifted native function.
 * O(1) direct table the size of .text: the function itself (or the run-time
 * patch that replaces it), so a hit is one load and one call.          */
#include "cpu.h"
#include <execinfo.h>
uint64_t g_icall_hits = 0;
#include <stdio.h>
#include <stdlib.h>
#include "module.h"

typedef void (*guest_fn)(CPU*);
extern const uint32_t g_fn_addr[];
extern const guest_fn g_fn_ptr[];
extern const uint32_t g_fn_count;

#define TEXT_BASE DISPATCH_TEXT_BASE
#define TEXT_SIZE DISPATCH_TEXT_SIZE

guest_fn_t g_dtab[DISPATCH_TEXT_SIZE];   /* cpu.h */
static int g_dtab_ready;
static uint32_t g_icall_want;         /* ICALL=<address> (diagnostics), 0 = off */
static void icall_note(CPU *c, uint32_t addr);
/* ICALL and EFXSTAT watch indirect calls to some functions: those stay out of
 * the table, so the lifted code's inline fast path (cpu.h) passes them to
 * dispatch_indirect, which finds them here. */
static int g_diag;
static int diag_watched(uint32_t a){
    extern int g_efx_stat;
    return (g_icall_want && a == g_icall_want) || (g_efx_stat && a - 0x650000u < 0x40000u);
}
static guest_fn diag_fn(uint32_t a){
    uint32_t lo = 0, hi = g_fn_count;
    while (lo < hi){ uint32_t m = (lo + hi) / 2; if (g_fn_addr[m] < a) lo = m + 1; else hi = m; }
    return lo < g_fn_count && g_fn_addr[lo] == a ? g_fn_ptr[lo] : 0;
}

/* statistics */
uint64_t g_stat_indirect_ok = 0, g_stat_indirect_miss = 0, g_stat_unsupported = 0;
#define MISS_MAX 64
static uint32_t g_miss[MISS_MAX], g_miss_from[MISS_MAX]; static int g_miss_n = 0;
extern uint32_t g_watch_prev_ip;
static uint32_t g_unsup[MISS_MAX]; static int g_unsup_n = 0;

extern void (*g_backtrace_fn)(struct CPU*,int);
void guest_backtrace(CPU*,int);

/* CSALL=1 (card t_7a97ac19): ebx/esi/edi/ebp sao callee-saved por ABI.  Um
 * callee liftado que devolve um deles trocado (o par SEH com pop deslocado, a
 * mesma classe medida em sub_701c00bd / CSREG) destroi o chamador sem aparecer
 * em lugar nenhum: a quebra so' e' vista no ACESSO seguinte, como SIGSEGV com
 * esp/ebp sem sentido.  Aqui a fronteira da chamada INDIRETA (vtable/ptr) mede
 * os quatro e, com CSALL_FIX=1, restaura -- e o log NOMEIA o alvo culpado.
 * CSALL_MAX=<n> limita as linhas (default 40). */
static void dsp_call(CPU *c, guest_fn f, uint32_t addr){
    static int on = -1, fix = 0; static long shown = 0, maxsh = 40;
    if (on < 0){ const char *e = getenv("CSALL"); on = (e && *e && *e != '0');
                 e = getenv("CSALL_FIX"); fix = (e && *e && *e != '0');
                 e = getenv("CSALL_MAX"); if (e) maxsh = atol(e); }
    if (!on){ f(c); return; }
    { uint32_t b = c->ebx, s = c->esi, d = c->edi, p = c->ebp, e = c->esp;
      f(c);
      /* card t_4dbe79ac: o esp e' o que importa neste card.  Medido: o laco do
       * frame tem esp=0x05feeda4 e o crash pos-join acontece com esp na base do
       * heap (0x10000004 / 0x1f7cdc70).  A faixa de pilha do guest e'
       * 0x03xxxxxx..0x08xxxxxx (principal ~0x05f00000) e 0x58xxxxxx..0x7fxxxxxx
       * (threads).  Aqui se marca o CALLEE que devolve o esp fora dessas faixas
       * -- ou seja, QUEM troca o esp, com o endereco do alvo. */
      { int e_ok = (e >= 0x03000000u && e < 0x09000000u) || (e >= 0x58000000u && e < 0x80000000u);
        int n_ok = (c->esp >= 0x03000000u && c->esp < 0x09000000u) ||
                   (c->esp >= 0x58000000u && c->esp < 0x80000000u);
        if (e_ok && !n_ok && shown++ < maxsh)
            fprintf(stderr, "[csall] ALVO=0x%08x devolve ESP FORA DA PILHA: esp %08x->%08x "
                            "(ebp=%08x esi=%08x edi=%08x ret=%08x)\\n",
                    addr, e, c->esp, c->ebp, c->esi, c->edi,
                    (e >= 0x02000000u) ? MR32(e) : 0u); }
      /* O sinal que importa e' `ebp` virando um INTEIRO PEQUENO (ou saindo das
       * pilhas): e' exatamente o que a rodada TER7/TER8/TER9 mediu no crash
       * (ebp=1).  Mudanca "legitima" de ebp existe: __SEH_prolog 0x8adf27 e
       * __SEH_epilog 0x8adfff movem ebp em +-0x38 por projeto (e sao chamados
       * indiretamente em alguns pontos), entao comparar ebp cegamente enche o
       * log de ruido e gasta o orcamento -- medido no TER10 (60/60 linhas nos
       * dois primeiros alvos, sem chegar no culpado). */
      int insane = (c->ebp < 0x10000u) ||
                   !((c->ebp >= 0x03000000u && c->ebp < 0x09000000u) ||
                     (c->ebp >= 0x58000000u && c->ebp < 0x80000000u));
      int was_ok = !((p < 0x10000u) ||
                     !((p >= 0x03000000u && p < 0x09000000u) ||
                       (p >= 0x58000000u && p < 0x80000000u)));
      /* So' o que o CALLEE fez: ebp saiu de uma pilha e virou inteiro pequeno.
       * ebp ja' pequeno ANTES da chamada e' codigo otimizado (/Oy: ebp como
       * indice, medido: 0x700082ab devolve 7,8,9,0x13... em sequencia) e nao
       * interessa -- foi o que gastou os 40 slots do TER11 sem chegar no
       * culpado. */
      if (was_ok && insane){
          if (shown++ < maxsh)
              fprintf(stderr, "[csall] ALVO=0x%08x devolve ebp insano: ebp %08x->%08x "
                              "(ebx %08x->%08x esi %08x->%08x edi %08x->%08x esp=%08x fix=%d)\n",
                      addr, p, c->ebp, b, c->ebx, s, c->esi, d, c->edi, c->esp, fix);
          if (fix) c->ebp = p;
      } else if ((c->ebx != b || c->esi != s || c->edi != d) &&
                 addr != 0x008adf27u && addr != 0x008adfffu){
          if (shown++ < maxsh)
              fprintf(stderr, "[csall] alvo=0x%08x destroi callee-saved: ebx %08x->%08x "
                              "esi %08x->%08x edi %08x->%08x (esp=%08x fix=%d)\n",
                      addr, b, c->ebx, s, c->esi, d, c->edi, c->esp, fix);
          if (fix){ c->ebx = b; c->esi = s; c->edi = d; } } }
}

static void patch_apply(void);
void dispatch_init(void){
    if (g_dtab_ready) return;
    g_dtab_ready = 1;
    g_backtrace_fn = (void(*)(struct CPU*,int))guest_backtrace;
    { extern int g_efx_stat; const char *e = getenv("ICALL");
      g_icall_want = e ? (uint32_t)strtoul(e,0,0) : 0;
      g_diag = g_icall_want || g_efx_stat; }
    uint32_t dup = 0, oob = 0;
    for (uint32_t i = 0; i < g_fn_count; i++){
        uint32_t a = g_fn_addr[i];
        if (a - TEXT_BASE >= TEXT_SIZE){ oob++; continue; }
        if (g_dtab[a - TEXT_BASE]) dup++;
        g_dtab[a - TEXT_BASE] = g_fn_ptr[i];
    }
    patch_apply();
    fprintf(stderr, "dispatch: %u functions registered (%u duplicates, %u out of range), table %.1f MB\n",
            g_fn_count, dup, oob, TEXT_SIZE*(double)sizeof(guest_fn)/1048576.0);
}

int  win32_call(CPU*, uint32_t);
int  run_generated(CPU*, uint32_t);
void genexec_report(void);
int  com_call(CPU*, uint32_t);
int  g_guest_exited = 0;

/* --- run-time patches: replace indirect call targets ---
 * Without regenerating (only functions that are called indirectly).  A
 * patch inside .text goes into the dispatch table itself (at dispatch_init,
 * or at once when that has run); one elsewhere (a lifted DLL) is looked up
 * in this list before the DLL's own functions.
 *
 * (card t_51ab1fc5) 64 era o teto antigo e ficou CHEIO: na R98A a HLE imprimiu
 * `dispatch_patch: no room for 007877d1/00787a22/00787a10 (PATCH_MAX 64),
 * ignored` -- a ponte do NetClient (SEND/RECV/RECVPUMP) nao era instalada, o
 * datagrama de resposta ia para o socket do TRANSPORTE e o step nunca recebia o
 * CHALLENGE.  Cada card novo liftado acrescenta patches (player vtable, netinit,
 * netconn...), entao o teto tem de ser folgado. */
#define PATCH_MAX 256
static struct { uint32_t addr; guest_fn fn; } g_patch[PATCH_MAX];
static int g_patch_n = 0;
static void patch_apply(void){
    for (int i = 0; i < g_patch_n; i++)
        if (g_patch[i].addr - TEXT_BASE < TEXT_SIZE) g_dtab[g_patch[i].addr - TEXT_BASE] = g_patch[i].fn;
    if (g_diag)
        for (uint32_t i = 0; i < g_fn_count; i++)
            if (g_fn_addr[i] - TEXT_BASE < TEXT_SIZE && diag_watched(g_fn_addr[i])) g_dtab[g_fn_addr[i] - TEXT_BASE] = 0;
}
void dispatch_patch(uint32_t a, guest_fn f){
    if (a >= 0xE0000000u){        /* the order in dispatch_indirect relies on this */
        fprintf(stderr,"dispatch_patch: address %08x outside the text range, ignored\n", a);
        return; }
    if (g_patch_n < PATCH_MAX){ g_patch[g_patch_n].addr=a; g_patch[g_patch_n].fn=f; g_patch_n++; }
    else fprintf(stderr,"dispatch_patch: no room for %08x (PATCH_MAX %d), ignored\n", a, PATCH_MAX);
    if (g_dtab_ready) patch_apply();
}
static guest_fn patch_at(uint32_t addr){
    for (int i = 0; i < g_patch_n; i++) if (g_patch[i].addr == addr) return g_patch[i].fn;
    return 0;
}
/* raw lifted body for a guest address (ignores run-time patches): the
 * instrument in gtrace.c needs the original while a wrapper is installed.
 * (card t_f2ad6cc9) Um alvo que existe SO' como corpo liftado avulso -- os de
 * missing_targets.txt/sub_missing.c, registrados por dispatch_patch e ausentes
 * do fntab do exe (ex.: o entry da thread do NetClient, 0x0082c2b9) -- nao
 * estava no fntab e esta funcao devolvia 0, o que fazia qualquer hook futuro
 * naquele endereco achar que o corpo "esta fora da tabela".  O fntab continua
 * tendo prioridade (semantica do gtrace intacta); so' o buraco e' preenchido. */
guest_fn guest_fn_at_addr(uint32_t a){
    guest_fn f = diag_fn(a);
    return f ? f : patch_at(a);
}
/* (card t_fd9afc1b) O corpo LIFTADO de um endereco, ignorando os patches de
 * run-time.  Existe porque `guest_fn_at_addr` cai em patch_at() quando o
 * endereco NAO esta no fntab, e um wrapper de trace que chamasse
 * guest_fn_at_addr() no proprio endereco que ele intercepta entrava em
 * recursao (medido: GTRACE=0x8b10ad -> 30k ENTERs com o mesmo esp e o call
 * engolido).  Estes enderecos (getters/estubs minusculos alcancados so' por
 * vtable) nao tem corpo liftado -- quem os executa e' o interpretador
 * (run_generated), que o chamador deve usar como fallback. */
guest_fn guest_fn_raw(uint32_t a){
    guest_fn f = diag_fn(a);
    if (f) return f;
    return module_fn_at(a);
}

/* a .text function the table leaves out for ICALL/EFXSTAT (patch_apply) */
static guest_fn diag_lookup(uint32_t a){
    if (!diag_watched(a)) return 0;
    guest_fn f = patch_at(a);
    return f ? f : diag_fn(a);
}

/* A tail jump (DISPATCH_TAIL in cpu.h): target in c->eip.  Lifted targets
 * and patches are tail-called so the jumping function's frame is gone; COM,
 * Win32 and generated code return here and end the chain like a call would. */
void dispatch_tail(CPU *c){
    uint32_t addr = c->eip, off = addr - TEXT_BASE;
    if (off < TEXT_SIZE){
        guest_fn f = g_dtab[off];
        if (!f && g_diag) f = diag_lookup(addr);
        if (f){ g_stat_indirect_ok++;
#ifdef __wasm__
            __attribute__((musttail))
#endif
            return f(c); }
    }
    /* a lifted DLL (server.dll, module.c): its loops jump through tables
     * too, so its targets are tail calls as well */
    else if (addr < 0xE0000000u){
        guest_fn f = patch_at(addr);
        if (!f) f = module_fn_at(addr);
        if (f){ g_stat_indirect_ok++;
#ifdef __wasm__
            __attribute__((musttail))
#endif
            return f(c); }
    }
    dispatch_indirect(c, addr);
}

/* ICALL=<address>: count the INDIRECT calls to that function and dump the
 * call chain for the first few.  Needed because virtual calls do not show up
 * in the static graph. */
static void icall_note(CPU *c, uint32_t addr){
    g_icall_hits++;
    { static uint32_t seen[256]; static int ns=0;
      uint32_t h2 = MR32(c->esp+8);
      int f3=0; for(int q=0;q<ns;q++) if(seen[q]==h2) f3=1;
      if(!f3 && ns<256){ seen[ns++]=h2;
        fprintf(stderr,"  [bind] hash=0x%08X %s\n", h2,
                h2==0x3EE7363Fu ? "  <<< WORLDVIEWPROJECTION" :
               (h2==0x04191C37u ? "  <<< TEXTUREOFFSET" : "")); } }
    static int shown = 0;
    if (shown < 12){ shown++;
        fprintf(stderr,"  [icall] 0x%08x called (arg1=%08x arg2=%08x arg3=%08x)\n",
                addr, MR32(c->esp+4), MR32(c->esp+8), MR32(c->esp+12));
        fprintf(stderr,"          this=%08x vtbl=%08x\n", c->ecx, c->ecx ? MR32(c->ecx) : 0);
        if (addr == 0x004af573u && c->ecx && c->ecx >= 0x10000000u){
            uint32_t v = c->ecx + 8u;
            fprintf(stderr,"          vec@this+8=%08x first=%08x last=%08x cap=%08x\n",
                    v, MR32(v), MR32(v+4u), MR32(v+8u)); }
        guest_backtrace(c, 10);
    }
}

/* --- EBPGUARD=1: who broke the frame pointer? -----------------------------
 * ebp is callee-saved in every MSVC x86 function, so it may only hold a
 * stack address while guest code runs.  When it turns into 1 (measured: the
 * App::init frame at 0x410e4a, which then built a std::string at [ebp+0x4c]
 * and asked the settings service for it), the corruption happened inside a
 * callee that restored the wrong slot -- the signature of a stack imbalance
 * (a callee that pops more, or fewer, bytes than its caller pushed).
 *
 * This is the cheap detector: one comparison at every indirect call and every
 * import call, and on the FIRST violation it prints the site/target and the
 * guest backtrace.  The call that reports is the first one made *after* the
 * bad restore, so the log line just before it names the responsible callee.
 * Off unless EBPGUARD is set -- the check itself is a single range test. */
static int g_ebpguard = -1;
/* --- BFHWP=<guest addr>: watch one guest dword ---------------------------
 * No debugger needed: the value is sampled at every import and every indirect
 * call, so the FIRST call made after a write reports the write.  Used to find
 * who clobbers a frame's saved ebp (the value that comes back as 1). */
static int g_wp_on = -1;
static uint32_t g_wp_addr, g_wp_last;
static void bfh_wp_check(CPU *c, const char *where){
    if (g_wp_on < 0){
        const char *e = getenv("BFHWP");
        g_wp_on = (e && *e) ? 1 : 0;
        if (g_wp_on){ g_wp_addr = (uint32_t)strtoul(e, 0, 16); g_wp_last = MR32(g_wp_addr);
                      fprintf(stderr, "[wp] watching %08x (now %08x)\n", g_wp_addr, g_wp_last); }
    }
    if (!g_wp_on) return;
    uint32_t v = MR32(g_wp_addr);
    if (v == g_wp_last) return;
    uint32_t ret = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
    fprintf(stderr, "\n  [wp] %08x: %08x -> %08x  at %s (eip=%08x ret=%08x ebp=%08x esp=%08x)\n",
            g_wp_addr, g_wp_last, v, where, c->eip, ret, c->ebp, c->esp);
    g_wp_last = v;
    guest_backtrace(c, 10);
}
int bfh_ebp_guard(CPU *c, const char *where){
    bfh_wp_check(c, where);
    /* ESPTRACE=<lo>,<hi>: eip/esp/ebp at EVERY import and indirect call made
     * from inside the range.  A callee that pops more or fewer bytes than its
     * caller pushed shows as esp drifting between two calls of one frame. */
    { static int on = -1; static uint32_t lo = 0, hi = 0;
      if (on < 0){ const char *e = getenv("ESPTRACE"); on = (e && *e) ? 1 : 0;
          if (on){ lo = (uint32_t)strtoul(e, 0, 16);
                   const char *q = strchr(e, ','); if (q) hi = (uint32_t)strtoul(q + 1, 0, 16); else hi = lo + 0x1000u; } }
      if (on){
          /* the site is either c->eip (win32_call pops the ret first) or the
           * return address still on the stack (dispatch_indirect) */
          uint32_t top = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0u;
          if ((c->eip >= lo && c->eip < hi) || (top >= lo && top < hi))
              fprintf(stderr, "[espt] %-30.30s eip=%08x ret=%08x esp=%08x ebp=%08x\n",
                      where, c->eip, top, c->esp, c->ebp); } }
    /* BFHEBP=1: the frame pointer at every call made from inside the
     * settings/App::init body 0x407cf3-0x408910, one line per change.  That
     * range is a single function opened by __EH_prolog (0x8adf27), which
     * installs ebp as the frame base; its epilogue is `add ebp,0x60; leave`,
     * so the value carried through the body IS the address the restore reads.
     * A change here names the callee that fails to preserve ebp. */
    { static int t_on = -1; static uint32_t last = 0;
      static uint32_t t_lo = 0x407cf3u, t_hi = 0x408910u;
      if (t_on < 0){
          const char *e = getenv("EBPTRACE");
          if (e && *e){ t_on = 1;
              t_lo = (uint32_t)strtoul(e, 0, 16);
              { const char *q = strchr(e, ','); if (q) t_hi = (uint32_t)strtoul(q + 1, 0, 16); } }
          else t_on = getenv("BFHEBP") ? 1 : 0;
      }
      if (t_on && c->eip >= t_lo && c->eip < t_hi && c->ebp != last){
          fprintf(stderr, "[ebpt] eip=%08x esp=%08x ebp=%08x (ret=%08x)\n",
                  c->eip, c->esp, c->ebp, MR32(c->esp));
          last = c->ebp; } }
    if (g_ebpguard < 0) g_ebpguard = getenv("EBPGUARD") ? atoi(getenv("EBPGUARD")) : 0;
    if (!g_ebpguard) return 0;
    /* (card t_eb093bc6) EBPGUARD_AT=<present>: so' a partir desse present.  O
     * guard sem janela enchia o EBPGUARD_MAX no boot (ebp=0..9 e' normal no
     * startup do CRT) e nunca chegava no join.  Medido: o estrago e' em 401. */
    { static long at = -1;
      if (at < 0){ const char *e = getenv("EBPGUARD_AT"); at = (e && *e) ? atol(e) : 0; }
      if (at > 0){ extern unsigned long com_present_total(void);
                   if ((long)com_present_total() < at) return 0; } }
    uint32_t b = c->ebp;
    /* A zero/small ebp is normal in the CRT's own startup (it has no frame
     * pointer while it runs the initialisers), so only a value that appears
     * AFTER a real frame has been seen counts as corruption, and only the
     * signature we are chasing: a valid ebp replaced by a tiny integer.
     * EBPGUARD=2 widens it to a HEAP address: ebp holding an object pointer is
     * the same signature (a `pop ebp` that read a pushed `this`), and the
     * frame whose cookie then fails is a heap block instead of a tiny int. */
    static int seen_good = 0;
    if (b >= 0x04000000u && b < 0x07000000u){ seen_good = 1; return 0; }
    if (!seen_good) return 0;
    if (g_ebpguard == 2){ if (!(b >= 0x10000000u && b < 0xE0000000u)) return 0; }
    else if (b >= 0x10000u) return 0;
    static uint32_t last_bad = 0xFFFFFFFFu;
    if (b == last_bad) return 1;                  /* same corruption, already named */
    last_bad = b;
    static int shown = 0, shown_max = -1;
    if (shown_max < 0){ const char *e = getenv("EBPGUARD_MAX"); shown_max = e ? atoi(e) : 6; }
    if (shown < shown_max){ shown++;
        uint32_t ret = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
        fprintf(stderr, "\n  [ebpguard] bad ebp=0x%08x at %s (eip=0x%08x esp=0x%08x ret=0x%08x)\n",
                b, where, c->eip, c->esp, ret);
        guest_backtrace(c, 12);
    }
    return 1;
}

/* card t_4dbe79ac: envolve o dispatcher para medir o esp em TODO call indireto
 * (o corpo original vira di_inner).  Medido: o crash pos-join roda com esp na
 * base do heap; aqui o ALVO que devolve o esp fora da pilha e' nomeado. */
static void di_inner(CPU *c, uint32_t addr);
void dispatch_indirect(CPU *c, uint32_t addr){
    static int on = -1; static long shown = 0, maxsh = 80;
    { /* card t_8c35fc50: dentro de Game::loadLevel pos-join, cede o GIL por um
         instante (knob LOADCTL em win32_ext.c) para o laco de frame tickar a
         tela de loading do SwiffPlayer.  Fora da carga e' um load+compare. */
      extern void win32_load_yield(CPU *);
      win32_load_yield(c); }
    /* card t_504589ee: DSPTGT=<lo>,<hi> — chamada INDIRETA cujo ALVO cai na
     * faixa (ex.: o heap do guest, 0x56000000..0x57000000).  E' a medicao que
     * nomeia o call que leva o eip para dentro de um objeto de script no
     * caminho de carga pos-join (Game::loadLevel no GameClient): imprime o
     * site (retorno empilhado), this (ecx), esp/ebp e os dwords da pilha. */
    { static int don = -1; static uint32_t lo = 0, hi = 0; static long nsh = 0, max = 60;
      static uint32_t seen_site[32], seen_tgt[32]; static int nseen = 0;
      if (don < 0){ const char *e = getenv("DSPTGT");
          don = (e && *e) ? 1 : 0;
          if (don){ lo = (uint32_t)strtoul(e, 0, 16); const char *q = strchr(e, ',');
                    hi = q ? (uint32_t)strtoul(q+1, 0, 16) : 0xFFFFFFFFu; }
          { const char *m = getenv("DSPTGT_MAX"); if (m) max = atol(m); } }
      if (don && addr >= lo && addr < hi){
          uint32_t site = (c->esp >= 0x03000000u && c->esp < 0x09000000u) ? MR32(c->esp) : 0u;
          int known = 0;
          for (int i = 0; i < nseen; i++) if (seen_site[i] == site && seen_tgt[i] == addr) known = 1;
          if (!known && nseen < 32){ seen_site[nseen] = site; seen_tgt[nseen] = addr; nseen++; }
          if (!known && nsh++ < max){
              fprintf(stderr, "[dsptgt] #%ld ALVO NO HEAP target=%08x site=%08x esp=%08x ebp=%08x"
                              " ecx(this)=%08x edx=%08x esi=%08x edi=%08x\n",
                      nsh, addr, site, c->esp, c->ebp, c->ecx, c->edx, c->esi, c->edi);
              for (int k = 0; k < 8; k++)
                  if (c->esp + 4u*(uint32_t)k < 0x09000000u)
                      fprintf(stderr, "[dsptgt]    stk[+%02x]=%08x", 4*k, MR32(c->esp + 4u*(uint32_t)k));
              fprintf(stderr, "\n");
              { void *bt[24]; int nb = backtrace(bt, 24); backtrace_symbols_fd(bt, nb, 2); }
              fflush(stderr); } } }
    if (on < 0){ const char *e = getenv("CSALL"); on = (e && *e && *e != '0');
                 e = getenv("CSALL_MAX"); if (e) maxsh = atol(e); }
    if (!on){ di_inner(c, addr); return; }
    { uint32_t e0 = c->esp;
      di_inner(c, addr);
      { int ok0 = (e0 >= 0x03000000u && e0 < 0x09000000u) || (e0 >= 0x58000000u && e0 < 0x80000000u);
        int ok1 = (c->esp >= 0x03000000u && c->esp < 0x09000000u) || (c->esp >= 0x58000000u && c->esp < 0x80000000u);
        if (ok0 && !ok1 && shown++ < maxsh)
            fprintf(stderr, "[csall] INDIRETO 0x%08x devolve ESP FORA DA PILHA: esp %08x->%08x "
                            "(ebp=%08x esi=%08x edi=%08x ret=%08x)\n",
                    addr, e0, c->esp, c->ebp, c->esi, c->edi,
                    (e0 >= 0x02000000u) ? MR32(e0) : 0u); } }
}

static void di_inner(CPU *c, uint32_t addr){
    { /* card t_8c35fc50: BACKSTOP de GIL -- um laco de guest sem nenhuma chamada
         Win32 (medido: a thread do NetClient, 0x0082c2b9, girando em
         sub_0082c2b9/patch_at) segurava o GIL para sempre e a thread da carga
         nunca voltava a rodar.  Knob GILYIELD em win32_ext.c (default 16384). */
      { extern void guest_yield_backstop(CPU *);
        guest_yield_backstop(c); }
      { /* card t_5e62cfe8: alvos das chamadas indiretas dentro de execLine. */
        extern void bfh_xline_probe(CPU *, uint32_t);
        bfh_xline_probe(c, addr); } }
    /* ESPCHK=1: the FIRST indirect call made with a stack pointer outside the
     * guest stack window, with the HOST backtrace (each lifted function is a
     * named sub_XXXXXXXX, so the C chain names the frame that broke esp).  An
     * import call is already covered (ESPWRAP, win32.c); this covers the
     * virtual calls between two imports, which is where a `pop` that read a
     * heap pointer shows up as esp = <heap>+4 after the `leave`. */
    { static int on = -1, shown = 0;
      if (on < 0) on = getenv("ESPCHK") ? 1 : 0;
      if (on && shown < 3 && (c->esp < 0x04000000u || c->esp >= 0x07000000u)){
          shown++;
          fprintf(stderr, "\n[espchk] indirect target=%08x esp=%08x ebp=%08x\n", addr, c->esp, c->ebp);
          { void *bt[40]; int nb = backtrace(bt, 40);
            fprintf(stderr, "[espchk] HOST backtrace:\n"); backtrace_symbols_fd(bt, nb, 2); } } }
    /* DSPCHK=1 (card t_7a97ac19): o ESPCHK acima usa uma janela so' e gasta o
     * orcamento (3) nas threads do guest, cujas pilhas vivem em 0x60xx_xxxx
     * (win32_ext.c GTHREAD_STACK) -- medido: 3 falsos positivos no boot.  Aqui a
     * janela cobre a pilha da thread principal E as pilhas das threads, sem teto
     * de 3, e imprime o host backtrace de cada um: e' a medicao de "em que
     * chamada indireta o esp deixou de ser pilha". */
    { static int on = -1, shown = 0;
      if (on < 0) on = getenv("DSPCHK") ? 1 : 0;
      if (on && shown < 20 && !((c->esp >= 0x03000000u && c->esp < 0x09000000u) ||
                                (c->esp >= 0x58000000u && c->esp < 0x80000000u))){
          shown++;
          fprintf(stderr, "\n[dspchk] indevido #%d target=%08x esp=%08x ebp=%08x ecx=%08x eip=%08x\n",
                  shown, addr, c->esp, c->ebp, c->ecx, c->eip);
          { void *bt[40]; int nb = backtrace(bt, 40);
            fprintf(stderr, "[dspchk] HOST backtrace:\n"); backtrace_symbols_fd(bt, nb, 2); } } }
    /* IESP=<lo>,<hi>: every INDIRECT call made from a return address in that
     * range, with esp.  A stack pointer that drifts between two such calls in
     * the same function comes from a DIRECT callee (a `ret N` the lift got
     * wrong), which no other tracer sees. */
    { static int on = -1; static uint32_t lo = 0, hi = 0;
      if (on < 0){ const char *e = getenv("IESP"); on = (e && *e) ? 1 : 0;
                   if (on){ lo = (uint32_t)strtoul(e, 0, 16);
                            const char *q = strchr(e, ','); if (q) hi = (uint32_t)strtoul(q+1, 0, 16); } }
      if (on){
          uint32_t site = MR32(c->esp);      /* the pushed return address */
          if (site >= lo && site <= hi)
              fprintf(stderr, "[iesp] site=%08x target=%08x esp=%08x ebp=%08x\n",
                      site, addr, c->esp, c->ebp); } }
    { extern int bfh_ebp_guard(CPU*, const char*); bfh_ebp_guard(c, "indirect call"); }
    /* BFHREG=edi,<lo>,<hi>: log every change of a callee-saved guest register
     * while calls are made from inside the given address range.  ebx/esi/edi
     * are callee-saved in every MSVC function, so a change across a call is a
     * callee that restored the wrong slot -- and the log line names that
     * callee by its return address.  (How `edi` (= a `this`) turned into a
     * pointer into .rdata in the ModInfo scan was found this way.) */
    { static int r_on = -1; static uint32_t r_last = 0, r_lo = 0, r_hi = 0xFFFFFFFFu;
      static int r_which = 0;
      if (r_on < 0){
          const char *e = getenv("BFHREG");
          r_on = (e && *e) ? 1 : 0;
          if (r_on){
              char nm[8] = {0}; int k = 0;
              while (e[k] && e[k] != ',' && k < 7){ nm[k] = e[k]; k++; }
              r_which = !strcmp(nm, "edi") ? 2 : !strcmp(nm, "esi") ? 1 : 0;
              const char *p1 = strchr(e, ',');
              if (p1){ r_lo = (uint32_t)strtoul(p1 + 1, 0, 16);
                       const char *p2 = strchr(p1 + 1, ',');
                       if (p2) r_hi = (uint32_t)strtoul(p2 + 1, 0, 16); } } }
      if (r_on){
          uint32_t site = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
          uint32_t v = r_which == 2 ? c->edi : r_which == 1 ? c->esi : c->ebx;
          if (site >= r_lo && site < r_hi && v != r_last){
              fprintf(stderr, "[reg] %s=%08x at site=%08x (was %08x)\n",
                      r_which == 2 ? "edi" : r_which == 1 ? "esi" : "ebx", v, site, r_last);
              r_last = v; } } }
    /* CSCCHK=<lo>,<hi> (hex): "quem perdeu o callee-saved".  Em cada chamada
     * indireta cujo SITE (o return address empurrado) esta' no range, grava
     * (site, ebx, esi, edi).  Na PROXIMA chamada indireta -- em qualquer lugar --
     * compara: se mudou, o callee chamado daquele site nao restaurou o registro,
     * e o host backtrace nomeia a funcao liftada que estava rodando.  Cobre
     * tambem as chamadas DIRETAS (o lift as transforma em chamada C, sem site na
     * pilha): a perda sempre reaparece no primeiro site empurrado depois.
     * Desligado por padrao (dois strtoul uma vez, um compare por chamada). */
    { static int w_on = -1; static uint32_t w_lo = 0, w_hi = 0xFFFFFFFFu, w_site = 0;
      static uint32_t w_bx = 0, w_si = 0, w_di = 0, w_sp = 0; static int w_have = 0;
      static unsigned w_max = 0, w_n = 0;
      if (w_on < 0){
          const char *e = getenv("CSCCHK");
          w_on = (e && *e) ? 1 : 0;
          if (w_on){
              w_lo = (uint32_t)strtoul(e, 0, 16);
              { const char *q = strchr(e, ','); w_hi = q ? (uint32_t)strtoul(q + 1, 0, 16) : 0xFFFFFFFFu; }
              { const char *m = getenv("CSCCHK_MAX"); w_max = m ? (unsigned)strtoul(m, 0, 0) : 40u; }
              fprintf(stderr, "[csc] watch ebx/esi/edi para sites em 0x%08x..0x%08x (max %u)\n", w_lo, w_hi, w_max);
          }
      }
      if (w_on){
          uint32_t site = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0xFFFFFFFFu;
          if (w_have && w_n < w_max && (c->ebx != w_bx || c->esi != w_si || c->edi != w_di)){
              w_n++;
              fprintf(stderr, "\n[csc] callee-saved PERDIDO por call de site=0x%08x (visto na chamada site=0x%08x target=0x%08x)\n"
                              "[csc]   ebx %08x -> %08x   esi %08x -> %08x   edi %08x -> %08x   esp %08x -> %08x ebp=%08x\n",
                      w_site, site, addr, w_bx, c->ebx, w_si, c->esi, w_di, c->edi, w_sp, c->esp, c->ebp);
              { void *bt[32]; int nb = backtrace(bt, 32);
                fprintf(stderr, "[csc] HOST backtrace (quem estava rodando):\n");
                backtrace_symbols_fd(bt, nb, 2); }
              fflush(stderr);
              w_have = 0;
          }
          if (site >= w_lo && site < w_hi){
              w_site = site; w_bx = c->ebx; w_si = c->esi; w_di = c->edi; w_sp = c->esp; w_have = 1;
          } } }
    /* BFHSITE=<hex call site>: every indirect call made FROM that return
     * address is printed with its `this`, vtable, target and first two stack
     * arguments.  The lift turns direct calls into C calls, so this is the only
     * way to see a virtual dispatch without patching the callee: the call site
     * pushes its own address as the return address.  Off (one compare) unless
     * the variable is set. */
    { static int on = -1; static uint32_t site_want = 0; static int shown = 0;
      static long site_max = 40;
      if (on < 0){ const char *e = getenv("BFHSITE");
                   on = (e && *e) ? 1 : 0;
                   if (on) site_want = (uint32_t)strtoul(e, 0, 16);
                   e = getenv("BFHSITE_MAX"); if (e && *e) site_max = atol(e); }
      if (on){
          uint32_t site = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
          if (site == site_want && shown++ < site_max){
              uint32_t vt = c->ecx ? MR32(c->ecx) : 0;
              fprintf(stderr, "[site] %08x: this=%08x vtbl=%08x target=%08x a0=%08x a1=%08x a2=%08x\n",
                      site, c->ecx, vt, addr, MR32(c->esp + 4), MR32(c->esp + 8), MR32(c->esp + 12));
              guest_backtrace(c, 8); } } }
    /* ESPW=1: the stack pointer at every guest indirect call made from a lifted
     * DLL (renddx9.dll's 0x70000000-0x70500000).  A callee that does not pop
     * what its caller expects shows up here as esp creeping up (or down) block
     * after block -- it is how the /GS failure in the exe's frame is named. */
    { static int ew = -1;
      if (ew < 0) ew = getenv("ESPW") ? 1 : 0;
      if (ew){ uint32_t site = MR32(c->esp);
          if (site - 0x70000000u < 0x500000u)
              fprintf(stderr, "[espw] site=0x%08x target=0x%08x esp=0x%08x\n", site, addr, c->esp); } }
    /* CALLTRACE=<count>: log guest indirect calls (call site -> target) while
     * the address is inside the range given by CALLTRACE_FROM/TO (or anywhere).
     * The lift turns direct calls into C calls, so a function can only be
     * traced by making the interpreter run it (NOFUNC=<addr>) and logging the
     * calls it makes from there.  Costs nothing when the variable is unset. */
    { static int on = -1; static unsigned long n = 0; static unsigned long max = 0;
      static uint32_t lo = 0, hi = 0xFFFFFFFFu;
      if (on < 0){
          const char *e = getenv("CALLTRACE");
          on = e && *e; if (on) max = strtoul(e, 0, 0);
          const char *f = getenv("CALLTRACE_FROM"), *t = getenv("CALLTRACE_TO");
          if (f && *f) lo = (uint32_t)strtoul(f, 0, 16);
          if (t && *t) hi = (uint32_t)strtoul(t, 0, 16);
      }
      if (on && n < max){
          static uint32_t last = 0xFFFFFFFFu;
          uint32_t site = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0xFFFFFFFFu;
          if (site != last){                 /* one line per call site change */
              last = site;
              if (site >= lo && site <= hi)
                  fprintf(stderr, "[ct] %6lu site=0x%08x -> 0x%08x\n", n++, site, addr);
          }
      } }
    /* The CHEAP range test first.  COM vtable methods (0xE...) and Win32
     * import bridges (0xF...) are far above the guest text range, so they
     * NEVER collide with the patch table below -- patches are always inside
     * .text (dispatch_patch is only called with a guest function
     * address).  Every call used to scan the g_patch[] array linearly
     * first; a run has 377 million COM calls alone. */
    if (addr >= 0xE0000000u){
#ifdef __wasm__
        /* NFSU2_STACKPROBE: engine stack high-water at COM/Win32 calls (runtime/web/stackprobe.c) */
        { extern int g_stackprobe; if (g_stackprobe > 0){ void stackprobe_check(CPU *); stackprobe_check(c); } }
#endif
        if (addr < 0xF0000000u){ com_call(c, addr); return; }
        /* 0xF1000000+slot: an HLE-implemented VIRTUAL method (card t_b402c487).
         * The guest object createEasyWebCore() returns carries a vtable whose
         * slots hold these addresses, so the front end's own
         * `mov eax,[ecx]; call [eax+8]` reaches a real body -- the same bridge
         * idea as IMP_MAGIC for IAT slots, one range up. */
        if (addr - 0xF1000000u < 0x1000u){
            extern int easyweb_vcall(CPU *, uint32_t);
            if (easyweb_vcall(c, addr - 0xF1000000u)) return; }
        if (win32_call(c, addr - 0xF0000000u) < 0) g_guest_exited = 1;
        return;
    }
    /* EFXSTAT: inventory of the D3DX effect vtable calls (d3dx_hle.c) */
    { extern int g_efx_stat; extern void efx_stat_note(CPU *c, uint32_t addr);
      if (g_efx_stat && addr - 0x650000u < 0x40000u) efx_stat_note(c, addr); }
    /* with EFXSTAT the effect methods are not in the table: their calls into
     * D3DX may change an effect (d3dx_hle.c, stage 9's epoch) */
    { extern uint32_t g_fx_epoch;
      if (addr - 0x650000u < 0x40000u && addr != 0x0066acd2u && addr != 0x0066ac17u && addr != 0x0065adcbu) g_fx_epoch++; }
    uint32_t off = addr - TEXT_BASE;
    if (off < TEXT_SIZE){
        guest_fn f = g_dtab[off];
        if (!f && g_diag) f = diag_lookup(addr);
        if (f){
            if (__builtin_expect(g_icall_want != 0, 0) && addr == g_icall_want) icall_note(c, addr);
            g_stat_indirect_ok++; dsp_call(c, f, addr); return; }
    }
    /* A run-time patch outside .text, then a lifted DLL (server.dll at
     * 0x00A00000, module.c): its own index, before the interpreter would take
     * the address as generated code. */
    else {
        guest_fn f = patch_at(addr);
        if (!f) f = module_fn_at(addr);
        if (f){ g_stat_indirect_ok++;
            /* WATCH=0xADDR[,0xADDR...]: name the arguments of a call into a
             * lifted module (first 400 entries).  Diagnostic for the Python
             * bootstrap, where nothing else can print what the guest passes. */
            { static uint32_t w[8]; static int wn = -1; static int shown;
              if (wn < 0){ wn = 0; const char *e = getenv("WATCH");
                  while (e && *e && wn < 8){ w[wn++] = (uint32_t)strtoul(e, 0, 16); e = strchr(e, ','); if (e) e++; } }
              for (int i = 0; i < wn; i++) if (w[i] == addr && shown < 60){
                  uint32_t a0 = MR32(c->esp + 4u), a1 = MR32(c->esp + 8u);
                  int n = 0; if (a0 && mem_is_committed(a0)) while (n < 300 && MR8(a0 + (uint32_t)n)) n++;
                  fprintf(stderr, "[watch] call 0x%08x a0=0x%08x(len %d) a1=0x%08x str=\"%.120s\"\n",
                          addr, a0, n, a1, (a0 && mem_is_committed(a0)) ? (const char *)(g_mem + a0) : "");
                  shown++; }
            }
            dsp_call(c, f, addr); return; }
    }
    /* No lifted counterpart.  The game may have generated code at this
     * address AT RUN TIME (NFSU2's material pipeline does this heavily).
     * Try a small x86 interpreter; on an unknown instruction it returns
     * safely (restores esp) and falls through to the diagnosis below.
     * Nothing below the image base can be code: that range is the loader's,
     * never a heap the game could have written.  A virtual call whose vtable
     * slot holds a small integer (measured: 0x22, the PE header at the start
     * of image 0x400000) used to be "interpreted" as instructions there and
     * died in the middle of the header; it is a garbage pointer, so it takes
     * the diagnosed-and-swallowed path like a NULL slot. */
    { extern uint32_t g_image_base;
      static int gx = -1;
      if (gx < 0){ const char *e = getenv("GENEXEC"); gx = (e && *e=='0') ? 0 : 1; }
      /* card t_4dbe79ac: este fallback aceitava QUALQUER endereco commitado
       * acima da base da imagem -- inclusive .rdata.  Medido com o join ativo:
       * uma chamada indireta cujo alvo era 0x00945de8, uma STRING em .rdata
       * ("c:\monkey\bfh..."), foi entregue ao interpretador; os bytes da string
       * viraram instrucoes, o `esp` derivou para o heap (0x1f7b475c) e o `push`
       * seguinte escreveu em guest 0x10000000 (pagina nao commitida) --
       * SIGSEGV com `addr = g_mem+0x10000000` em todas as caras do crash.
       * Codigo tem de estar em .text: o do exe nasce em TEXT_BASE e os modulos
       * liftados ja passaram por patch_at/module_fn_at acima.  Endereco que cai
       * nos DADOS da imagem nao e' codigo gerado em tempo de execucao (esse
       * vive no heap, >= 0x10000000) -- e' ponteiro podre de slot, e o caminho
       * diagnosticado abaixo (que faz POP do retorno e segue) e' o correto. */
      { int in_exe_text = (uint32_t)(addr - TEXT_BASE) < TEXT_SIZE;
        int in_exe_image = (addr >= g_image_base && addr < g_image_base + 0x00ec3000u);
        if (gx && in_exe_image && !in_exe_text){
            static int shown = 0;
            if (shown++ < 8)
                fprintf(stderr, "[genexec] RECUSA interpretar 0x%08x (dado da imagem, nao .text) "
                                "eip=0x%08x esp=0x%08x\n", addr, c->eip, c->esp);
            gx = gx;   /* segue para o caminho diagnosticado */ }
        else if (gx && addr >= g_image_base && mem_is_committed(addr) && run_generated(c, addr)){
            g_stat_indirect_ok++; return;
        } }
    }

    /* An ILT/IAT THUNK reached by a pointer (card t_1842e036).  Its body is
     * exactly `ff 25 <imm32>` -- `jmp dword ptr [slot]` -- and the slot is an
     * IAT this runtime bound to the HLE (MR32(slot) = IMP_MAGIC + index).  The
     * lift only covers code the CFG reached, so a thunk that is only ever
     * reached through a vtable/ILT pointer has no body and used to fall into
     * the [missing] path below: the call was swallowed and its arguments were
     * left on the stack (measured: 0x008ab8af and 0x008fa816, two extra
     * KERNEL32!GetTickCount thunks, `jmp *0x12b9314`).
     * Re-dispatch on the slot's value: that is exactly the body the lift emits
     * for this instruction (dispatch_indirect of MR32(slot)), so no rule of
     * win32_call is repeated here -- and a thunk to a .text function works too. */
    /* An ILT jump thunk reached by a pointer: body is exactly `e9 <rel32>` --
     * `jmp target` (the /INCREMENTAL linker puts these at the start of .text,
     * 0x401000..0x401077).  Same failure mode as the `ff 25` thunk below, and
     * the same fix: re-dispatch on the jump's target, which IS in the lift.
     * Measured (card t_cd63d679): the engine's window-message listener list is
     * walked with `call *0x8(%esi)` and the registered callback is the ILT
     * thunk 0x0040100a -> 0x00401721, the handler for WM_SETFOCUS /
     * WM_ACTIVATEAPP / WM_KEYDOWN / WM_CHAR / WM_MOUSEMOVE / WM_*BUTTON*.
     * Because 0x40100a has no lifted body, EVERY window message died here:
     * the front end's input system (`[0x115cdc8]->vtbl[0x4c](x,y)` etc.) was
     * never called, which is why no click ever reached the UI. */
    if (addr - TEXT_BASE < TEXT_SIZE && MR8(addr) == 0xe9){
        int32_t jrel = (int32_t)MR32(addr + 1);
        uint32_t jt = addr + 5u + (uint32_t)jrel;
        if (jt != addr && jt - TEXT_BASE < TEXT_SIZE){
            { static int n; if (n++ < 8)
                fprintf(stderr, "\n  [thunk] 0x%08x: jmp 0x%08x (ILT jump thunk outside the lift, re-dispatched)\n",
                        addr, jt); }
            g_stat_indirect_ok++;
            dispatch_indirect(c, jt);
            return;
        }
    }
    /* Thunk com o `this` AJUSTADO antes do jmp indireto (card t_f2ad6cc9):
     * corpo `81 c1 imm32` (add ecx,imm32) seguido de `ff 25 <slot>`.
     * Medido: 0x004b8b07 e' o slot [eax+0x16c] do objeto de 0x00409380 --
     * `add ecx,0x300; jmp MSVCP90!?4?$basic_string...` (operator= de
     * std::string no membro +0x300).  O lift emitiria o add e a cauda; aqui
     * aplica-se o add no registrador do ModRM e re-despacha no valor do slot.
     * Sem isto o dispatcher engolia a chamada e o std::string de +0x300
     * nunca era atribuido (o log dizia "[missing] chamada indireta a
     * 0x004b8b07 ... feita de 0x004093b1"). */
    if (addr - TEXT_BASE < TEXT_SIZE && MR8(addr) == 0x81 &&
        (MR8(addr + 1) & 0xc0) == 0xc0 && ((MR8(addr + 1) >> 3) & 7) == 0 &&
        MR8(addr + 6) == 0xff && MR8(addr + 7) == 0x25){
        int r = MR8(addr + 1) & 7; uint32_t imm = MR32(addr + 2);
        if (r != 4 && r != 5){                     /* add eax/ecx/edx/ebx/esi/edi */
            uint32_t *reg[8] = { &c->eax, &c->ecx, &c->edx, &c->ebx,
                                 0, 0, &c->esi, &c->edi };
            uint32_t slot = MR32(addr + 8), v = MR32(slot);
            if (v != addr && (v >= 0xF0000000u || v - TEXT_BASE < TEXT_SIZE)){
                *reg[r] += imm;
                { static int n; if (n++ < 8)
                    fprintf(stderr, "\n  [thunk] 0x%08x: add r%d,0x%x; jmp *0x%08x -> 0x%08x"
                            " (thunk com this ajustado, re-despachado)\n", addr, r, imm, slot, v); }
                g_stat_indirect_ok++;
                dispatch_indirect(c, v);
                return;
            } } }
    if (addr - TEXT_BASE < TEXT_SIZE && MR8(addr) == 0xff && MR8(addr + 1) == 0x25){
        uint32_t slot = MR32(addr + 2), v = MR32(slot);
        if (v != addr && (v >= 0xF0000000u || v - TEXT_BASE < TEXT_SIZE)){
            { static int n; if (n++ < 8)
                fprintf(stderr, "\n  [thunk] 0x%08x: jmp *0x%08x -> 0x%08x (IAT thunk outside the lift, re-dispatched)\n",
                        addr, slot, v); }
            g_stat_indirect_ok++;
            dispatch_indirect(c, v);
            return;
        }
    }

    /* Slot de vtable NULO que tem corpo conhecido (card t_faec1773): com
     * READNAMEFIX=1 o handler do <name> do .desc (0x4af005) le' o gerenciador
     * de strings [0x12a1d68] (= 0 nesta fase, so' criado em 0x410c63, depois
     * do scan de Levels), pega o vtable dele e chama o slot +0x3c: com o
     * objeto nulo o slot lido e' o dword em 0x3c da pagina 0 = 0.  O callee
     * real (0x94dc0d) e' __thiscall(out std::string*, const char*) com ret 8
     * e TEM caminho proprio para "sem traducao" (assign do texto cru); o
     * guard emula exatamente esse caminho e popa os 8 bytes, para a pilha do
     * chamador nao sair torta.  Antes do [missing]/nullobj generico, que nao
     * consegue balancear o call. */
    { extern int bfh_null_slot_guard(CPU *, uint32_t);
      if (bfh_null_slot_guard(c, addr)) return; }
    g_stat_indirect_miss++;
    /* Alvo DENTRO do .text mas AUSENTE do lift (nem na tabela, nem em patch,
     * nem em modulo): nao existe corpo C para chamar.  O dispatcher engole o
     * call (POP32 do retorno), mas os N bytes de argumento que o callee
     * poparia (`ret N`) ficam na pilha -> o chamador volta com esp deslocado e
     * o `pop ebp`/`pop esi` do epilogo dele restaura os slots errados (foi
     * assim que o /GS de 0x410a72 apareceu: 0x4ba644, vtable +0x7c, `ret 4`,
     * deixava sub_004c5728 com esp-4).  Uma linha por endereco, no maximo 16:
     * aqui o conserto e' liftar (`tools/lift.py <exe> <addr>`) e registrar o
     * corpo em g_dtab (main.c).  Antes disto o unico sinal era um
     * [UNRESOLVED INDIRECT CALL] no meio de outros 5, e o deslocamento de
     * pilha aparecia longe, como /GS. */
    if (addr - TEXT_BASE < TEXT_SIZE){
        static uint32_t seen[16]; static int ns = 0;
        uint32_t from = MR32(c->esp);
        int f = 0; for (int i = 0; i < ns; i++) if (seen[i] == addr) f = 1;
        if (!f && ns < 16){ seen[ns++] = addr;
            if (from - TEXT_BASE < TEXT_SIZE)
                fprintf(stderr, "\n  [missing] chamada indireta a 0x%08x (dentro do .text, FORA do lift)"
                        " feita de 0x%08x: o call e' engolido e os bytes de argumento ficam na pilha\n",
                        addr, from);
            else
                /* Um DISPATCH_TAIL (jump de switch, tail call) NAO empilha
                 * retorno: MR32(esp) e' o topo do frame do chamador, nao
                 * endereco de codigo.  Foi assim que `feita de 0xa8fd75cc`
                 * apareceu na r22: era o case 0x4103b2 do switch de
                 * sub_00401078, ausente do lift porque o shard foi gerado sem
                 * JTSWITCH=1.  Nomear o alvo e a tabela e' o que conserta. */
                fprintf(stderr, "\n  [missing] tail dispatch a 0x%08x (dentro do .text, FORA do lift):"
                        " sem retorno na pilha (esp=0x%08x, topo=0x%08x);"
                        " se for case de jump table, liftar com JTSWITCH=1\n",
                        addr, c->esp, from);
            /* MISSFILE=<path>: a lista COMPLETA de alvos ausentes do lift, um
             * por linha ("<alvo> <topo da pilha>").  O log so mostra os 16
             * primeiros; uma rodada inteira dá o conjunto para liftar de uma
             * vez (este binário não tem .reloc, então out/relocs.txt é vazio e
             * nenhuma função alcançada só por vtable entra no lift). */
            { const char *mf = getenv("MISSFILE");
              if (mf && *mf){ FILE *mfh = fopen(mf, "a");
                  if (mfh){ fprintf(mfh, "%08x %08x\n", addr, from); fclose(mfh); } } }
        }
    }
    { static int d40b=-1; if(d40b<0) d40b=getenv("D40B")?1:0;
      if (d40b && addr == 0){
          fprintf(stderr,"[d40b] esi=%08x edi=%08x ecx=%08x mem[0]=%08x mem[8]=%08x mem[10]=%08x mem[40]=%08x\n",
                  c->esi, c->edi, c->ecx, MR32(0), MR32(8), MR32(0x10), MR32(0x40));
          fprintf(stderr,"[d40b] stack: ");
          for (int k = 0; k < 10; k++) fprintf(stderr, "%08x ", MR32(c->esp + 4u*(uint32_t)k));
          fprintf(stderr, "\n"); } }
    /* Caller: the return address is ALREADY ON THE STACK (before POP32).
     * g_watch_prev_ip used to be used, but that is only filled when the
     * instruction trace is on, so the report always showed 0x00000000. */
    { uint32_t ret = MR32(c->esp);
      if (g_miss_n < MISS_MAX){ g_miss_from[g_miss_n]=ret; g_miss[g_miss_n++]=addr; }
      static int shown = 0, capl = -1;
      if (capl < 0){ const char *e = getenv("MISSSHOW"); capl = e ? atoi(e) : 5; }
      if (shown < capl){ shown++;
          fprintf(stderr, "\n  [UNRESOLVED INDIRECT CALL] target=0x%08x  return=0x%08x\n"
                  "      eax=%08x ecx=%08x edx=%08x ebx=%08x esi=%08x edi=%08x\n"
                  "      arg1=%08x arg2=%08x arg3=%08x\n",
                  addr, ret, c->eax, c->ecx, c->edx, c->ebx, c->esi, c->edi,
                  MR32(c->esp+4), MR32(c->esp+8), MR32(c->esp+12));
          /* The bytes at the target: did the game generate CODE at run time
           * (a thunk), or is the pointer bad?  The quickest way to tell. */
          if (mem_is_committed(addr+15)){
              fprintf(stderr, "      96 bytes at the target:\n       ");
              for (int q = 0; q < 96; q++){
                  if (q && !(q & 15)) fprintf(stderr, "\n       ");
                  fprintf(stderr, " %02x", MR8(addr+q));
              }
              fprintf(stderr, "\n");
          } else fprintf(stderr, "      target NOT COMMITTED (not data, a garbage pointer)\n");
          /* A virtual call whose `this` is NULL, or whose vtable slot is NULL,
           * is a guest object that was never constructed.  It cannot be
           * emulated: the callee's `ret N` (its by-value arguments) is unknown,
           * so the caller's esp stays N bytes short and its epilogue restores
           * ebp/esi/edi from the wrong slots -- measured: the settings push in
           * sub_004d3548 (called from App::init) turns ebp into a pointer into
           * a std::string and everything above it dies.  Name it, so the wall
           * is this line and not a "SIGSEGV with a stack that is text". */
          if (c->ecx == 0 || (mem_is_committed(c->ecx) && MR32(c->ecx) == 0))
              fprintf(stderr, "      [nullobj] virtual call on %s object: this=%08x%s"
                      " -- the callee's argument words are unknown, so this call"
                      " CANNOT be balanced\n",
                      c->ecx ? "an object with a NULL vtable" : "a NULL", c->ecx,
                      c->ecx ? "" : " (vtable read from guest address 0)");
          guest_backtrace(c, 12);
      } }
    POP32(c->eip);            /* drop the return address, swallow the call */
}

void unsupported_insn(CPU *c, uint32_t addr, const char *mn){
    (void)c; (void)mn;
    g_stat_unsupported++;
    { extern void autotest_note_trap(uint32_t, const char*); autotest_note_trap(addr, mn); }
    if (g_unsup_n < MISS_MAX) g_unsup[g_unsup_n++] = addr;
}

void cpuid_shim(CPU *c){
    /* generic Pentium III-like: SSE yes, 3DNow no */
    switch (c->eax){
    case 0: c->eax=1; c->ebx=0x756e6547; c->edx=0x49656e69; c->ecx=0x6c65746e; break;
    case 1: c->eax=0x000006d8; c->ebx=0; c->ecx=0; c->edx=0x0383fbff; break;
    default: c->eax=c->ebx=c->ecx=c->edx=0; break;
    }
}
/* rdtsc: tied to real time, a fixed 3.0 GHz (consistent with QPC).  It used
 * to return +3000 per call, so the game's CPU MHz measurement (0x5C0AD0:
 * QPC + rdtsc + Sleep) found ~0 MHz and on the first run set ALL graphics
 * settings to the lowest (g_PerformanceLevel=0, 640x480).
 * Can be changed with NFSU2_TSC_MHZ. */
#include <time.h>
uint64_t rdtsc_shim(void){
    static uint64_t mhz = 0;
    if (!mhz){ const char *e = getenv("BFH_TSC_MHZ"); mhz = e && *e ? strtoull(e, 0, 0) : 3000u; }
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    uint64_t ns = (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
    return (uint64_t)((__uint128_t)ns * mhz / 1000u);
}

void dispatch_report(void){
    fprintf(stderr,"\n=== runtime ===\n");
    fprintf(stderr,"  indirect calls resolved  : %llu\n", (unsigned long long)g_stat_indirect_ok);
    fprintf(stderr,"  indirect calls unresolved: %llu\n", (unsigned long long)g_stat_indirect_miss);
    fprintf(stderr,"  unsupported instructions : %llu\n", (unsigned long long)g_stat_unsupported);
    genexec_report();
    if (g_miss_n){ fprintf(stderr,"  unresolved indirect calls (target <- calling instruction):\n");
        int shown=0;
        for(int i=0;i<g_miss_n && shown<12;i++){
            int dup=0; for(int j=0;j<i;j++) if(g_miss_from[j]==g_miss_from[i]) dup=1;
            if(dup) continue;
            fprintf(stderr,"    0x%08x  <-  0x%08x\n", g_miss[i], g_miss_from[i]); shown++; }
    }
    if (g_unsup_n){ fprintf(stderr,"  first trap addresses     :"); for(int i=0;i<g_unsup_n && i<10;i++) fprintf(stderr," 0x%08x",g_unsup[i]); fprintf(stderr,"\n"); }
}

/* --- guest stack tracer: resolves the return addresses in the .text range --- */
static uint32_t nearest_fn(uint32_t a){
    uint32_t lo=0, hi=g_fn_count, best=0;
    while(lo<hi){ uint32_t m=(lo+hi)/2;
        if(g_fn_addr[m]<=a){ best=g_fn_addr[m]; lo=m+1; } else hi=m; }
    return best;
}
void guest_backtrace(CPU *c, int maxn){
    fprintf(stderr,"    guest stack trace (esp=0x%08x):\n", c->esp);
    int shown=0;
    for (uint32_t k=0; k<2048 && shown<maxn; k++){
        uint32_t a = c->esp + 4u*k;
        if (!mem_is_committed(a)) continue;      /* skip an unmapped page */
        uint32_t v = MR32(a);
        const char *mn = 0; uint32_t mf;
        if (v - TEXT_BASE < TEXT_SIZE){
            uint32_t f = nearest_fn(v);
            fprintf(stderr,"      [%2d] +0x%04x  return 0x%08x   (sub_%08x + 0x%x)\n",
                    shown, k*4, v, f, v-f);
            shown++;
        } else if ((mf = module_nearest_fn(v, &mn)) != 0){
            fprintf(stderr,"      [%2d] +0x%04x  return 0x%08x   (%s sub_%08x + 0x%x)\n",
                    shown, k*4, v, mn, mf, v-mf);
            shown++;
        }
    }
}

/* Resolve the generated guest function from a faulting host PC: g_fn_ptr
 * maps host addresses to guest addresses; the nearest function start below
 * the PC is looked up. */
uint32_t guest_fn_from_host(const void *pc){
    uintptr_t p = (uintptr_t)pc, best = 0; uint32_t bestg = 0;
    for (uint32_t i = 0; i < g_fn_count; i++){
        uintptr_t f = (uintptr_t)g_fn_ptr[i];
        if (f <= p && f > best){ best = f; bestg = g_fn_addr[i]; }
    }
    /* the nearest start below pc may belong to a lifted DLL instead */
    { uint32_t mg = module_fn_from_host(pc);
      if (mg){ uintptr_t mf = 0;
          mod_fn fp = module_fn_at(mg); mf = (uintptr_t)fp;
          if (mf <= p && mf > best) bestg = mg; } }
    return bestg;
}
