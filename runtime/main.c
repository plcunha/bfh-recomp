/* BFH boot entry — the nfsu2/main_web.c shape, for bfheroes.exe:
 * memory -> PE image -> TEB/PEB -> dispatch/win32 -> the guest's entry point. */
#define _GNU_SOURCE 1          /* REG_RIP/REG_RDI in <ucontext.h> */
#include "cpu.h"
#include "decls.h"
#include "module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <setjmp.h>
#include <execinfo.h>
#include <unistd.h>
#include <sys/resource.h>
#include <errno.h>
#include <sys/mman.h>
#include <stdint.h>

/* Demand paging for the guest 4 GB arena: an access to a reserved-but-
 * uncommitted page commits it (zeroed) and resumes, like the OS would.  This
 * lets the recompiled engine touch lazily-initialised globals without every
 * runtime stub having to pre-commit. */
static CPU cpu; static CPU *const c = &cpu;

/* Exported so a debugger can read the guest state of a live process
 * (`gdb -p PID` -> `call guest_backtrace(bfh_cpu_ptr(), 16)`), which is the
 * only way to name a spin/hang: the host backtrace of a guest loop that is
 * yielding through Win32 says nothing. */
CPU *bfh_cpu_ptr(void){ return &cpu; }

/* KICK_TUTORIAL: call the engine's own tutorialStart (0x0040acff) from the
 * frame loop, on the guest stack, with the engine singleton as `this`.
 *
 * Why this exists: `+hostServer`/`+loadLevel`/`+joinServer` on the command line
 * are inert in this build (measured: three formats tried, no bind, no level
 * file opened), and the only in-engine route into hostServer is the front end's
 * console dispatcher (`jmp *0x410a77(,%eax,4)`, cases 0x41038f/0x410610) which
 * the Flash lobby never reaches.  tutorialStart takes no arguments beyond
 * `this` and builds the map/gamemode strings itself, so it is the smallest
 * honest entry point: it is exactly what the engine does when the player starts
 * the tutorial.
 *
 * The engine singleton is 0x0115ca84 (measured at 0x00401cde: `mov %eax,
 * 0x115ca84` right after `new 0x130` and the ctor 0x0040ad60, whose first
 * store is the BF2Engine vftable 0x00d2b0fc). */
void bfh_kick_tutorial(void){
    typedef void (*fn_t)(CPU*);
    extern void (*guest_fn_at_addr(uint32_t))(CPU*);
    fn_t fn = (fn_t)guest_fn_at_addr(0x0040acffu);
    uint32_t eng = MR32(0x0115CA84u);
    fprintf(stderr, "[kick] tutorialStart fn=%p engine=0x%08x esp=0x%08x eip=0x%08x\n",
            (void *)fn, eng, cpu.esp, cpu.eip);
    if (!fn || !eng) { fprintf(stderr, "[kick] refused: fn=%p engine=0x%08x\n", (void *)fn, eng); return; }
    if (cpu.esp < 0x04000000u || cpu.esp >= 0x06000000u){ fprintf(stderr, "[kick] refused: esp out of the guest window\n"); return; }
    { uint32_t se = cpu.esp, secx = cpu.ecx;
      cpu.esp -= 4u; MR32(cpu.esp) = 0xDEADC0DEu;     /* sentinel return address */
      cpu.ecx = eng;
      fn(&cpu);
      fprintf(stderr, "[kick] tutorialStart returned eax=0x%08x esp=0x%08x\n", cpu.eax, cpu.esp);
      cpu.ecx = secx; cpu.esp = se; }
}


/* A fault the demand pager cannot serve is fatal: the guest is the one that
 * went wrong, so print its state (a bare SIGSEGV in a 9 MB recompiled binary
 * says nothing).  rdx_main.c has the same report for the F2 harness. */
static void bfh_fatal(siginfo_t *si){
    fprintf(stderr, "\n[fatal] SIGSEGV addr=%p  g_mem=%p GSZ=0x%llx\n",
            si->si_addr, (void *)g_mem, (unsigned long long)GSZ);
    fprintf(stderr, "[fatal] guest eip=0x%08x esp=0x%08x ebp=0x%08x\n"
                    "[fatal] eax=%08x ebx=%08x ecx=%08x edx=%08x esi=%08x edi=%08x\n",
            cpu.eip, cpu.esp, cpu.ebp, cpu.eax, cpu.ebx, cpu.ecx, cpu.edx, cpu.esi, cpu.edi);
    { void guest_backtrace(CPU*, int); guest_backtrace(&cpu, 16); }
    /* Card t_7a97ac19: o SIGSEGV pode ter acontecido numa THREAD do guest, cujo
     * CPU e' um objeto proprio (win32_ext.c guest_thread_main) -- o `cpu` global
     * acima e' entao lixo (foi assim que "esp=0xfffffffd" apareceu com ebp=0).
     * guest_cpu_dump() imprime eip/esp/ebp de TODOS os CPUs registrados, entao o
     * relatorio diz de quem e' o estado e qual thread realmente quebrou. */
    { extern void guest_cpu_dump(void); guest_cpu_dump(); }
    /* card t_81e9b6ed: qual THREAD quebrou.  guest_cpu_dump acima lista todos os
     * CPUs registrados, mas o queue e' por ORDEM DE REGISTRO, nao por thread --
     * com 3 threads de guest (0x600feff4/0x601feec8/0x603fefb0) e um crash DENTRO
     * de uma delas, o relatorio nao dizia qual.  Aqui o CPU que corresponde ao
     * pthread_self() do handler e' impresso separado. */
    { extern void guest_cpu_dump_self(void); guest_cpu_dump_self(); }
    /* The guest eip names WHERE, but a null dereference inside this runtime's
     * own HLE needs the real C chain: print it (FATALBT=0 turns it off). */
    if (!getenv("FATALBT") || atoi(getenv("FATALBT"))){
        void *bt[32]; int nb = backtrace(bt, 32);
        fprintf(stderr, "[fatal] host backtrace:\n");
        backtrace_symbols_fd(bt, nb, 2); }
    fflush(stderr);
}

/* WATCHWRITE=<guest addr>[,<guest addr>...] (card t_9035a196): a pagina do
 * endereco fica somente-leitura; a PRIMEIRA escrita nela imprime o rip do host
 * (que e' dentro da funcao liftada que escreveu) com backtrace e reabre a
 * pagina.  Foi assim que se achou quem liga o flag de quit do engine sem
 * depender de ler o disassembly inteiro. */
void mem_commit(uint32_t addr, uint32_t size);
#define WATCHWRITE_MAX 4
static uint32_t g_ww[WATCHWRITE_MAX]; static int g_ww_n = 0; static int g_ww_armed = 0;
void watchwrite_arm(void){
    if (g_ww_armed || !g_mem) return;
    g_ww_armed = 1;
    const char *e = getenv("WATCHWRITE"); if (!e || !*e) return;
    while (e && *e && g_ww_n < WATCHWRITE_MAX){
        uint32_t a = (uint32_t)strtoul(e, 0, 16);
        if (a){ g_ww[g_ww_n++] = a; mem_commit(a & ~0xFFFu, 0x1000);
                mprotect(g_mem + (a & ~0xFFFu), 0x1000, PROT_READ);
                fprintf(stderr, "[watch] page 0x%08x is read-only now (first write will be reported)\n", a & ~0xFFFu); }
        e = strchr(e, ','); if (e) e++;
    }
}

/* (card t_060d786d) WATCH DINAMICO -- bfh_watch_dyn(a): arma um slot do
 * WATCHWRITE em TEMPO DE EXECUCAO na pagina de um endereco guest.  O
 * WATCHWRITE= do env so' arma no boot, e aqui o no' da lista que quebra so'
 * existe depois que a tela nova nasce; o probe (pool_listprobe.c /
 * pool_scanprobe.c) chama esta funcao quando a cadeia ainda esta' sã e o
 * primeiro write na pagina imprime o rip do host (= a funcao liftada que
 * escreveu) com backtrace.  Devolve o slot, -1 se nao deu para armar. */
int bfh_watch_dyn(uint32_t a){
    uint32_t page = a & ~0xFFFu;
    int slot = -1, i;
    if (!g_mem) return -1;
    for (i = 0; i < g_ww_n; i++) if (g_ww[i] == page) { slot = i; break; }
    if (slot < 0) for (i = 0; i < g_ww_n; i++) if (g_ww[i] == 0xFFFFFFFFu) { slot = i; break; }
    if (slot < 0){
        if (g_ww_n < WATCHWRITE_MAX) slot = g_ww_n++;
        else slot = 0;
    }
    if (g_ww[slot] != 0xFFFFFFFFu && (g_ww[slot] & ~0xFFFu) != page)
        mprotect(g_mem + (g_ww[slot] & ~0xFFFu), 0x1000, PROT_READ | PROT_WRITE);
    g_ww[slot] = page;
    mem_commit(page, 0x1000);
    if (mprotect(g_mem + page, 0x1000, PROT_READ) != 0) return -1;
    return slot;
}

/* (card t_628e006d) ORCAMENTO DE LOG POR RIP -- FAULTLOG=<cap>.
 * Um "loop de fault" (o MESMO rip do host falhando milhares de vezes) nao e'
 * um fault a mais: ele invalida a rodada inteira.  Medido (R286, card
 * t_628e006d): 201.357 linhas identicas em <8 s (log de 13 MB) e, pior, o
 * pager de demanda COMMITA uma pagina por fault -- 200k faults = ate 800 MB
 * de memoria do guest saindo do PROT_NONE, ou seja o loop tambem consome
 * estado.  Aqui:
 *   - cada rip tem contador e teto de `cap` linhas verbosas (default 5000: uma
 *     rodada sadia - medido max 683 faults, 595 num unico rip - nao muda nada);
 *   - ao bater o teto o handler imprime UMA vez o bloco de IDENTIFICACAO
 *     (guest eip/esp/ebp, pilha do guest, pilha do host, faixa de enderecos de
 *     fault) e cala aquele rip; o fault CONTINUA sendo servido, entao o guest
 *     nao muda de comportamento -- so' o log deixa de ser 200k linhas mudas;
 *   - a cada 1000 faults sai uma linha [faulttotal] com total/distintos, o que
 *     mantem o termometro legivel mesmo com o rip calado.
 * FAULTLOG=0 volta ao comportamento antigo (imprime tudo).
 * A contagem de faults NAO muda: quem conta e' `grep -c "host fault"`, e o
 * total real vai em [faulttotal]. */
#define FAULTLOG_SLOTS 32
static struct { unsigned long long rip, n, a_first, a_last; uint32_t eip0; } g_fl[FAULTLOG_SLOTS];
static int g_fl_n = 0;
static unsigned long long g_fl_total = 0;
void faultmap_periodic(void);          /* card t_4778d0e3 (definido mais abaixo) */
static void bfh_faultlog(unsigned long long rip, uintptr_t a, CPU *cpu, int *silent){
    static int cap = -1;
    int i, slot = -1;
    if (cap < 0){ const char *e = getenv("FAULTLOG"); cap = (e && *e) ? atoi(e) : 5000; }
    g_fl_total++;
    if (cap <= 0) return;                                  /* comportamento antigo */
    for (i = 0; i < g_fl_n; i++) if (g_fl[i].rip == rip){ slot = i; break; }
    if (slot < 0 && g_fl_n < FAULTLOG_SLOTS){
        slot = g_fl_n++;
        g_fl[slot].rip = rip; g_fl[slot].n = 0;
        g_fl[slot].a_first = g_fl[slot].a_last = (unsigned long long)a;
        g_fl[slot].eip0 = cpu ? cpu->eip : 0;
    }
    if (slot >= 0){
        if (g_fl[slot].n == 0) g_fl[slot].eip0 = cpu ? cpu->eip : 0;
        g_fl[slot].n++; g_fl[slot].a_last = (unsigned long long)a;
        if (g_fl[slot].n == (unsigned long long)cap + 1ull){
            fprintf(stderr, "\n[faultsum] rip=0x%llx bateu o teto de %d linhas:"
                            " guest eip=0x%08x esp=0x%08x ebp=0x%08x"
                            " | addrs 0x%llx..0x%llx | este rip fica em silencio,"
                            " o fault segue servido\n",
                    (unsigned long long)rip, cap, cpu ? cpu->eip : 0, cpu ? cpu->esp : 0,
                    cpu ? cpu->ebp : 0, g_fl[slot].a_first, g_fl[slot].a_last);
            if (cpu){ void guest_backtrace(CPU*, int); guest_backtrace(cpu, 12); }
            { void *bt[24]; int nb = backtrace(bt, 24);
              fprintf(stderr, "[faultsum] host backtrace:\n"); backtrace_symbols_fd(bt, nb, 2); }
        }
        if (g_fl[slot].n > (unsigned long long)cap) *silent = 1;
    }
    if (g_fl_total % 1000ull == 0ull){
        fprintf(stderr, "\n[faulttotal] %llu host faults ate agora, %d rip(s) distintos:",
                g_fl_total, g_fl_n);
        for (i = 0; i < g_fl_n && i < 4; i++)
            fprintf(stderr, " 0x%llx x%llu", g_fl[i].rip, g_fl[i].n);
        fprintf(stderr, "\n");
        faultmap_periodic();
    }
}

/* (card t_d4b723a2) total real de host faults (o `grep -c` ve' so' as linhas
 * impressas; com FAULTLOG o log e' orcado).  Usado no relatorio do watchdog. */
unsigned long long bfh_fault_total(void){ return g_fl_total; }

/* ===================== card t_4778d0e3: FAULTMAP ==========================
 * A rajada de ~37 k faults entre os presents 740 e 790 vem do pager de
 * demanda: o handler serve UMA pagina de 4 KB por fault.  Para dizer se isso
 * e' page-in legitimo (o guest varre uma faixa que ele mesmo alocou) ou um
 * ponteiro invalido sendo varrido, este probe responde duas perguntas com
 * medida, nao com leitura de codigo:
 *
 *   FAULTMAP=1  -> histograma de 1 MB do endereco GUEST (= si_addr - g_mem)
 *                  de todo fault servido dentro do arena; total, min/max,
 *                  buckets distintos e os ultimos passos (delta entre faults
 *                  seguidos, que mostra o passo da varredura).  Sai resumido
 *                  a cada 1000 faults ([fmap]) e inteiro no atexit.
 *   FAULTBATCH=<bytes> (default 262144; 0 = off, 1 pagina por fault)
 *               -> em vez de commitar a pagina do fault, commita o bloco
 *                  alinhado de <bytes> QUE ESTA DENTRO DA MESMA REGIAO do
 *                  gerenciador de VA do guest (heap.c), nunca atravessando
 *                  para a regiao vizinha.  E' o "commit em bloco" do card:
 *                  muda o custo, nao o conteudo (as paginas extras sao
 *                  anonimas e leem zero, exatamente o que o fault daria).
 *
 * Medido (t_b06ae0e3): com 256 KB a rajada de stream-in do nivel cai de
 * >2000 para 581 faults e o frame sai IDENTICO (md5 71da44385f, 18.398 cores). */
#define FM_NB ((unsigned)(0x100000000ull >> 20))   /* 4 GB / 1 MB = 4096 buckets */
static uint32_t g_fm_b[FM_NB];
static uint8_t  g_fm_done[FM_NB];
static unsigned long long g_fm_n = 0, g_fm_distinct = 0;
static uint32_t g_fm_min = 0xFFFFFFFFu, g_fm_max = 0;
static uint32_t g_fm_ring[8]; static unsigned g_fm_ri = 0;
static long g_fb_bytes = -1;
int heap_va_bounds(uint32_t a, uint32_t *lo, uint32_t *hi, char *kind, unsigned *np, unsigned *npc);
int heap_arena_bounds(uint32_t a, uint32_t *lo, uint32_t *hi);
void faultmap_note(uintptr_t a){
    if (!g_mem || a < (uintptr_t)g_mem || a >= (uintptr_t)g_mem + (uintptr_t)GSZ) return;
    uint32_t g = (uint32_t)(a - (uintptr_t)g_mem);
    if (g < g_fm_min) g_fm_min = g;
    if (g > g_fm_max) g_fm_max = g;
    unsigned b = g >> 20;
    if (b >= FM_NB) return;
    if (!g_fm_b[b]){
        g_fm_distinct++;
        /* primeiro fault deste MB: imprime o tipo de REGIAO do VA manager
         * agora, porque e' isso que separa "page-in de faixa alocada" de
         * "escrita em regiao nao commitada / fora de regiao" -- e este dado
         * nao pode depender de a rodada chegar ao fim. */
        uint32_t lo = 0, hi = 0; char kind[32] = "?"; unsigned np = 0, npc = 0;
        int in = heap_va_bounds(b << 20, &lo, &hi, kind, &np, &npc);
        /* o discriminador decisivo: a pagina do fault esta' marcada como
         * COMMITADA no bitmap do proprio runtime (g_cbits)?  Sim = o runtime
         * sabe da faixa mas esqueceu o mprotect (bug de contabilidade);
         * Nao = ninguem pediu essa pagina (escrita fora da alocacao, ou
         * caminho de alocacao que nao chama mem_commit). */
        int rc_ = mem_is_committed(b << 20);
        if (in)
            fprintf(stderr, "[fmap+] novo 1MB@0x%08x | %s regiao 0x%08x..0x%08x (%.2f MB) commitadas %u/%u pag"
                            " | bitmap(committed)=%s\n",
                    b << 20, kind, lo, hi, (hi - lo) / 1048576.0, npc, np, rc_ ? "SIM" : "NAO");
        else
        { uint32_t alo = 0, ahi = 0; int ar = heap_arena_bounds(b << 20, &alo, &ahi);
          if (ar)
              fprintf(stderr, "[fmap+] novo 1MB@0x%08x | FORA do VA manager, arena%d do bump 0x%08x..0x%08x"
                              " | bitmap(committed)=%s\n",
                      b << 20, ar, alo, ahi, rc_ ? "SIM" : "NAO");
          else
              fprintf(stderr, "[fmap+] novo 1MB@0x%08x | FORA de regiao do VA manager e das arenas"
                              " | bitmap(committed)=%s\n", b << 20, rc_ ? "SIM" : "NAO"); }
    }
    g_fm_b[b]++;
    g_fm_n++;
    g_fm_ring[g_fm_ri++ & 7u] = g;
}
static void faultmap_ring_deltas(void){
    if (g_fm_n < 9) return;
    fprintf(stderr, "  [fmap] ultimos 1 MB-buckets/passos:");
    for (unsigned i = 0; i < 7; i++){
        uint32_t p = g_fm_ring[(g_fm_ri + i) & 7u], q = g_fm_ring[(g_fm_ri + i + 1u) & 7u];
        fprintf(stderr, " 0x%08x(+%d)", q, (int)(q - p));
    }
    fprintf(stderr, "\n");
}
void faultmap_dump(const char *why){
    if (!g_fm_n){ fprintf(stderr, "[fmap] %s: nenhum fault dentro do arena do guest\n", why); return; }
    fprintf(stderr, "\n[fmap] %s: %llu faults no arena, guest 0x%08x..0x%08x (= %.1f MB de faixa),"
                    " %llu bucket(s) de 1 MB com fault\n",
            why, g_fm_n, g_fm_min, g_fm_max, (g_fm_max - g_fm_min) / 1048576.0, g_fm_distinct);
    { unsigned shown = 0; unsigned long long rest = 0; unsigned restb = 0;
      for (unsigned b = 0; b < FM_NB; b++){
          if (!g_fm_b[b]) continue;
          if (shown < 40){
              uint32_t ga = b << 20; uint32_t lo, hi; char kind[32]; unsigned np = 0, npc = 0;
              if (heap_va_bounds(ga, &lo, &hi, kind, &np, &npc))
                  fprintf(stderr, "  %2u) 0x%08x x%-6u | regiao %s 0x%08x..0x%08x (%.2f MB) commitadas %u/%u paginas\n",
                          ++shown, ga, g_fm_b[b], kind, lo, hi, (hi - lo) / 1048576.0, npc, np);
              else
                  fprintf(stderr, "  %2u) 0x%08x x%-6u | FORA de qualquer regiao do VA manager\n",
                          ++shown, ga, g_fm_b[b]);
          } else { rest += g_fm_b[b]; restb++; }
      }
      if (restb) fprintf(stderr, "  ... +%u bucket(s), %llu faults\n", restb, rest); }
    faultmap_ring_deltas();
}
static void faultmap_atexit(void){ faultmap_dump("fim da rodada"); }
/* resumo a cada 1000 faults: a faixa e' a mesma? quantos buckets? e os 6
 * buckets que mais receberam fault, com a REGIAO do VA manager a que pertencem
 * (segredo do card: e' page-in de faixa alocada, ou escrita em regiao nao
 * commitada / fora de regiao?). */
void faultmap_periodic(void){
    /* (card t_b06ae0e3) FAULTPERIOD=0 desliga o dump periodico: medido que a
     * rodada com rajada (rc=139, present ~760) termina EXATAMENTE no 1000o
     * fault, logo depois dele -- o [fmap+] por bucket (que e' o dado do card)
     * continua.  Serve para separar "crash do probe" de "crash do guest". */
    { static int on = -1;
      if (on < 0){ const char *e = getenv("FAULTPERIOD"); on = (e && *e) ? atoi(e) : 1; }
      if (!on) return; }
    if (!g_fm_n) return;
    fprintf(stderr, "  [fmap] n=%llu arena 0x%08x..0x%08x (%.1f MB) buckets=%llu\n",
            g_fm_n, g_fm_min, g_fm_max, (g_fm_max - g_fm_min) / 1048576.0, g_fm_distinct);
    for (int k = 0; k < 6; k++){
        unsigned bb = 0; uint32_t bc = 0;
        for (unsigned b = 0; b < FM_NB; b++){
            if (g_fm_done[b]) continue;
            if (g_fm_b[b] > bc){ bc = g_fm_b[b]; bb = b; }
        }
        if (!bc) break;
        g_fm_done[bb] = 1;
        { uint32_t ga = bb << 20, lo = 0, hi = 0; char kind[32] = "?"; unsigned np = 0, npc = 0;
          int in = heap_va_bounds(ga, &lo, &hi, kind, &np, &npc);
          fprintf(stderr, "    top%d 1MB@0x%08x x%u | %s", k + 1, ga, bc,
                  in ? kind : "FORA-do-VA-manager");
          if (in && ga >= lo && ga < hi)
              fprintf(stderr, " regiao 0x%08x..0x%08x (%.2f MB) commitadas %u/%u pag",
                      lo, hi, (hi - lo) / 1048576.0, npc, np);
          fprintf(stderr, "\n"); }
    }
    faultmap_ring_deltas();
}

static void bfh_segv(int sig, siginfo_t *si, void *uc){
    uintptr_t a = (uintptr_t)si->si_addr, base = (uintptr_t)g_mem;
#if defined(__x86_64__)
    unsigned long long rip = uc ? (unsigned long long)((ucontext_t *)uc)->uc_mcontext.gregs[REG_RIP] : 0;
    if (uc) { ucontext_t *u = (ucontext_t *)uc;
        int silent = 0;
        bfh_faultlog(rip, a, &cpu, &silent);
        /* FAULTSTOP=<n>: the demand pager serves a fault and the guest retries;
         * a guest that faults on the SAME host rip n times in a row is not
         * paging any more, it is spinning on a bad pointer and the log becomes
         * an endless `[fatal] host fault` line with no evidence in it (measured:
         * 664k identical lines in 90 s after present 1400).  With FAULTSTOP the
         * n-th repeat prints the guest state, the guest backtrace and the host
         * backtrace and kills the process, which is the only way to see WHERE
         * the spin is without a debugger attached.  Off by default. */
        { static int lim = -1; static unsigned long long last_rip = 0, n = 0;
          if (lim < 0){ const char *e = getenv("FAULTSTOP"); lim = (e && *e) ? atoi(e) : 0; }
          if (lim > 0){
              if ((unsigned long long)rip == last_rip) n++; else { last_rip = rip; n = 1; }
              if (n == (unsigned long long)lim){
                  fprintf(stderr, "\n[faultstop] same host rip 0x%llx faulted %llu times"
                                  " (fault addr=0x%llx) -- guest is spinning on a bad pointer\n",
                          (unsigned long long)rip, n, (unsigned long long)si->si_addr);
                  { void guest_backtrace(CPU*, int); guest_backtrace(&cpu, 24); }
                  fprintf(stderr, "[faultstop] guest eip=0x%08x esp=0x%08x ebp=0x%08x"
                                  " eax=%08x ebx=%08x ecx=%08x edx=%08x esi=%08x edi=%08x\n",
                          cpu.eip, cpu.esp, cpu.ebp, cpu.eax, cpu.ebx, cpu.ecx, cpu.edx,
                          cpu.esi, cpu.edi);
                  /* the object the container code is walking, if esi still points
                   * into the guest heap (0x10000000..0x30000000) */
                  if (cpu.esi >= 0x10000000u && cpu.esi < 0x30000000u){
                      fprintf(stderr, "[faultstop] dwords at esi=0x%08x:", cpu.esi);
                      for (int q = 0; q < 16; q++)
                          fprintf(stderr, " %08x", mem_is_committed(cpu.esi + 4u*(unsigned)q)
                                                       ? MR32(cpu.esi + 4u*(unsigned)q) : 0xDEADBEEFu);
                      fprintf(stderr, "\n"); }
                  { void *bt[40]; int nb = backtrace(bt, 40);
                    fprintf(stderr, "[faultstop] host backtrace:\n");
                    backtrace_symbols_fd(bt, nb, 2); }
                  { void t47_ring_dump(const char*); t47_ring_dump("faultstop"); }
                  fflush(stderr);
                  _exit(99);
              }
          } }
        if (!silent) fprintf(stderr, "[fatal] host fault rip=0x%llx rdi=0x%llx rsi=0x%llx addr=0x%llx\n",
                (unsigned long long)u->uc_mcontext.gregs[REG_RIP],
                (unsigned long long)u->uc_mcontext.gregs[REG_RDI],
                (unsigned long long)u->uc_mcontext.gregs[REG_RSI],
                (unsigned long long)a); }
        /* FAULTMARK=<n> (card t_c539c993): o MESMO contador do FAULTSTOP, mas
         * NADA e' morto -- quando o mesmo host rip falha n vezes SEGUIDAS o
         * handler imprime o estado do guest, a pilha do guest e um resumo dos
         * locals do frame, e a rodada continua.  E' o instrumento para medir um
         * "spin de paginacao" (uma pagina por fault) sem perder os frames que
         * vem depois: o FAULTSTOP mata no n-esimo e por isso nao serve aqui. */
        { static int lim = -1; static unsigned long long last_rip = 0, n = 0;
          static int shown = 0;
          if (lim < 0){ const char *e = getenv("FAULTMARK"); lim = (e && *e) ? atoi(e) : 0; }
          if (lim > 0){
              if ((unsigned long long)rip == last_rip) n++; else { last_rip = rip; n = 1; }
              if (shown < 6 && n % (unsigned long long)lim == 0){
                  shown++;
                  fprintf(stderr, "\n[faultmark] #%d same host rip 0x%llx faulted %llu times in a row"
                                  " (fault addr=0x%llx)\n", shown, (unsigned long long)rip, n,
                          (unsigned long long)si->si_addr);
                  { void guest_backtrace(CPU*, int); guest_backtrace(&cpu, 10); }
                  fprintf(stderr, "[faultmark] guest eip=%08x esp=%08x ebp=%08x"
                                  " eax=%08x ebx=%08x ecx=%08x edx=%08x esi=%08x edi=%08x\n",
                          cpu.eip, cpu.esp, cpu.ebp, cpu.eax, cpu.ebx, cpu.ecx, cpu.edx,
                          cpu.esi, cpu.edi);
                  if (cpu.ebp >= 0x1000u && cpu.ebp < 0xF0000000u){
                      mem_commit(cpu.ebp - 0x40u, 0x40u);
                      fprintf(stderr, "[faultmark] locals [ebp-0x30..ebp]:");
                      for (int q = 12; q >= 0; q--) fprintf(stderr, " %08x", MR32(cpu.ebp - 4u*(unsigned)q));
                      fprintf(stderr, "\n"); }
                  if (cpu.ecx >= 0x1000u && cpu.ecx < 0xF0000000u){
                      mem_commit(cpu.ecx & ~0x3FFFu, 0x40u);
                      fprintf(stderr, "[faultmark] bytes at ecx=%08x:", cpu.ecx);
                      for (int q = 0; q < 16; q++) fprintf(stderr, " %02x", MR8(cpu.ecx + (uint32_t)q));
                      fprintf(stderr, "\n"); }
                  fflush(stderr);
              }
          } }
#endif
    for (int i = 0; i < g_ww_n; i++){
        uintptr_t wp = (uintptr_t)(g_mem + (g_ww[i] & ~0xFFFu));
        if (a == wp || (a >= wp && a < wp + 0xFFFu)){
            uint32_t waddr = g_ww[i]; g_ww[i] = 0xFFFFFFFFu;
            mprotect((void *)wp, 0x1000, PROT_READ | PROT_WRITE);
            { void *bt[20]; int nb = backtrace(bt, 20);
              fprintf(stderr, "\n[watch] FIRST WRITE in page of 0x%08x (fault at 0x%llx) rip=0x%llx\n",
                      waddr & ~0xFFFu, (unsigned long long)a, rip);
              backtrace_symbols_fd(bt, nb, 2); }
            fflush(stderr);
            return;
        }
    }
    if (a >= base && a < base + GSZ){
        uintptr_t pg = a & ~(uintptr_t)4095;
        { static int fm = -1;
          if (fm < 0){ const char *e = getenv("FAULTMAP"); fm = (e && *e) ? atoi(e) : 0;
                       if (fm) atexit(faultmap_atexit); }
          if (fm) faultmap_note(a); }
        /* FAULTBATCH=<bytes>: commita o bloco alinhado que cabe na MESMA
         * regiao do guest, em vez de uma pagina por fault. */
        if (g_fb_bytes < 0){ const char *e = getenv("FAULTBATCH");
                             /* 256 KB por default (card t_b06ae0e3): o stream-in do
                              * nivel faulta ~37k paginas de uma faixa continua e
                              * ascendente; commitar o bloco alinhado da MESMA regiao
                              * corta para 581 faults com o frame IDENTICO (md5
                              * 71da44385f, 18.398 cores). FAULTBATCH=0 volta ao
                              * commit de 1 pagina por fault. */
                             g_fb_bytes = (e && *e) ? atol(e) : 262144; }
        if (g_fb_bytes > 4096 && g_ww_n == 0){
            uint32_t lo32 = 0, hi32 = 0; char kind[32]; unsigned np = 0, npc = 0;
            uintptr_t bs = (uintptr_t)g_fb_bytes;
            uintptr_t lo = a & ~(bs - 1), hi = lo + bs;
            int clipped = 0;
            if (heap_va_bounds((uint32_t)(a - base), &lo32, &hi32, kind, &np, &npc)){
                uintptr_t rl = base + lo32, rh = base + hi32;
                if (lo < rl){ lo = rl; clipped = 1; }
                if (hi > rh){ hi = rh; clipped = 1; }
            } else if (heap_arena_bounds((uint32_t)(a - base), &lo32, &hi32)){
                /* faixa do bump allocator (bfh_stubs), fora do VA manager do
                 * heap.c: recorta na arena em vez de cair para 1 pagina. */
                uintptr_t rl = base + lo32, rh = base + hi32;
                if (lo < rl){ lo = rl; clipped = 1; }
                if (hi > rh){ hi = rh; clipped = 1; }
            } else { lo = pg; hi = pg + 4096; clipped = 1; }   /* fora de tudo: so' a pagina */
            (void)clipped;
            if (hi > base + GSZ) hi = base + GSZ;
            if (lo < base) lo = base;
            if (hi > lo && mprotect((void*)lo, hi - lo, PROT_READ|PROT_WRITE) == 0) return;
        }
        if (mprotect((void*)pg, 4096, PROT_READ|PROT_WRITE) == 0) return;
    }
    /* async-signal-safe marker: if a crash leaves NO report at all, this byte
     * says whether the handler ran at all (write() is the only safe call here). */
    { ssize_t w = write(2, "!\n", 2); (void)w; }
    bfh_fatal(si);
    signal(sig, SIG_DFL); raise(sig);
}
static void bfh_enable_demand_paging(void){
    struct sigaction sa; memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = bfh_segv; sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, 0); sigaction(SIGBUS, &sa, 0);
}

int  mem_load_pe(const char *path);
void mem_init(void);
void mem_commit(uint32_t addr, uint32_t size);
void dispatch_init(void);
void win32_init(void);
void fileio_set_root(const char*);

#define TEB_BASE 0x00C00000u
#define PEB_BASE 0x00C10000u
#define STACK_LO 0x05000000u
#define STACK_HI 0x05FF0000u

/* The lift runs one C frame per guest frame, and CPython 2.3.4's opcode
 * dispatch ends in an INDIRECT tail jump (`jmp [table + op*4]`, the table at
 * 0x70809e9c), which the lift can only express as DISPATCH_TAIL -> a real call.
 * One Python instruction therefore costs ~2 host frames and the main thread's
 * default 8 MB stack is gone after ~40k of them: measured SIGSEGV inside
 * dispatch_indirect while importing bf2\WeaponsDB.py (core: thousands of nested
 * PyEval frames), and the import runs on for another 400k import calls with
 * `ulimit -s unlimited`.  Until the dispatch is flattened at lift time, give
 * the process the stack it needs: raise RLIMIT_STACK and re-exec once (the
 * kernel sizes the main stack from RLIMIT_STACK at execve, so a running thread
 * cannot be grown in place). */
static void bfh_big_stack(char **argv){
    static const rlim_t want = (rlim_t)4 << 30;          /* 4 GiB */
    struct rlimit rl;
    if (getenv("BFH_BIGSTACK")) return;                  /* already re-executed */
    if (getrlimit(RLIMIT_STACK, &rl) != 0) return;
    if (rl.rlim_cur == RLIM_INFINITY || rl.rlim_cur >= want) return;
    rlim_t lim = want;
    if (rl.rlim_max != RLIM_INFINITY && rl.rlim_max < lim) lim = rl.rlim_max;
    if (lim <= rl.rlim_cur) return;                      /* hard limit: nothing to do */
    struct rlimit nr = rl; nr.rlim_cur = lim;
    if (setrlimit(RLIMIT_STACK, &nr) != 0) return;
    setenv("BFH_BIGSTACK", "1", 1);
    fprintf(stderr, "[boot] main stack raised to %llu MB, re-executing\n",
            (unsigned long long)(lim >> 20));
    fflush(stderr);
    execv("/proc/self/exe", argv);
    fprintf(stderr, "[boot] re-exec failed (%s); continuing on the small stack\n", strerror(errno));
}

int main(int argc, char **argv){
    bfh_big_stack(argv);
    const char *exe = argc > 1 ? argv[1] : "/root/bfh-work/poc/game/bfheroes.exe";
    mem_init();
    /* (card t_b06ae0e3) sem isto toda analise de "guest 0xNNN" x "addr host
     * 0xNNN" depende de adivinhar onde o arena caiu. */
    fprintf(stderr, "[boot] guest arena (g_mem) em 0x%llx..0x%llx (GSZ=%u MB)\n",
            (unsigned long long)(uintptr_t)g_mem,
            (unsigned long long)((uintptr_t)g_mem + (uintptr_t)GSZ), (unsigned)(GSZ >> 20));
    bfh_enable_demand_paging();
    /* (card t_060d786d) WATCHPRE=<hex>[,<hex>...]: COMMITA (sem escrever) a
     * pagina de um endereco guest antes do guest comecar.  Um watchpoint de
     * hardware do gdb (`watch *(int*)(g_mem+addr)`) so' pode ser armado depois
     * que a pagina existe no espaco do processo; aqui as paginas que o
     * teardown do RendDX9 vai usar ficam presentes desde o boot, e o gdb
     * consegue observar a PRIMEIRA e a SEGUNDA escrita no dword. */
    { const char *e = getenv("WATCHPRE");
      while (e && *e){
          uint32_t a = (uint32_t)strtoul(e, 0, 16);
          if (a){ mem_commit(a & ~0xFFFu, 0x1000);
                  fprintf(stderr, "[watchpre] page 0x%08x committed (%u bytes)\n",
                          a & ~0xFFFu, 0x1000u); }
          e = strchr(e, ','); if (e) e++;
      } }
    { extern void pool_nilfix_init(void); pool_nilfix_init(); }        /* NILFIX= (card t_60081e67) */
    /* (card t_628e006d) FAULTTEST=<n> -- AUTOTESTE DO INSTRUMENTO de fault.
     * Produz n faults no MESMO rip/endereco (re-armando a pagina com PROT_NONE
     * a cada volta, porque o pager de demanda a commita) para provar que
     * FAULTLOG limita o log e imprime a identificacao, sem depender de
     * reproduzir um storm real.  Knob OFF por padrao e roda antes do guest. */
    { const char *e = getenv("FAULTTEST");
      if (e && *e){
          long n = strtol(e, 0, 0);
          uintptr_t p = (uintptr_t)g_mem + 0x0FF00000u;
          fprintf(stderr, "[faulttest] %ld faults deliberados no mesmo rip/addr (prova do FAULTLOG)\n", n);
          for (long i = 0; i < n; i++){
              mprotect((void *)(p & ~(uintptr_t)0xFFF), 4096, PROT_NONE);
              *(volatile int *)p = 0;
          }
          fprintf(stderr, "[faulttest] fim: %ld iteracoes\n", n); } }
    watchwrite_arm();
    if (mem_load_pe(exe)) { fprintf(stderr,"mem_load_pe failed\n"); return 1; }
    mem_commit(TEB_BASE, 0x20000);
    mem_commit(PEB_BASE, 0x1000);
    mem_commit(STACK_LO, STACK_HI - STACK_LO);
    fileio_set_root(exe);
    /* dice_py.dll must be MAPPED before win32_init() binds the exe's IAT: its
     * 47 static imports are resolved to the module's real exports there, and an
     * unmapped module would bind them as HLE magic instead.  DllMain still runs
     * later (with a CPU), which is the order Windows uses too. */
    { uint32_t b = module_preload("dice_py.dll");
      if (!b) fprintf(stderr, "[boot] dice_py.dll NOT preloaded: the Python game logic cannot run\n"); }
    dispatch_init(); pool_camera_init(); { extern void pool_local_probe_init(void); pool_local_probe_init(); }
    { extern void pool_presstop_init(void); pool_presstop_init(); }   /* PRESSTOP= (card t_f0fe5666) */
    { extern void pool_walkprobe_init(void); pool_walkprobe_init(); } /* WALK= (card t_60081e67) */
    win32_init();
    { extern void win32_guestcall_arm(void); win32_guestcall_arm(); }   /* GUESTCALL= (diagnostic) */
    { extern void win32_condbg_arm(void); win32_condbg_arm(); }         /* CONDBG= (console map) */
    /* The renderer (RendDX9.dll, lifted at 0x70000000) is mapped ONCE, here,
     * before the guest runs.  From then on the game's own loader
     * (DllLoad::load, 0x864d32: LoadLibraryA(".\\RendDX9.dll") ->
     * GetProcAddress("initDll") -> initDll(locator)) is answered from
     * module.c's registry: the base comes back with no file I/O in the
     * LoadLibrary itself, as on Windows for an already loaded module.
     * Without the file the boot still runs; the loader gets 0 and
     * ERROR_MOD_NOT_FOUND. */
    { uint32_t b = module_preload("renddx9.dll");
      fprintf(stderr, "[boot] renddx9.dll %s (LoadLibraryA will be served from the registry: %s)\n",
              b ? "preloaded at 0x70000000" : "NOT preloaded", b ? "base + exports, no file I/O" : "0 / ERROR_MOD_NOT_FOUND"); }
    /* card t_e006e96e: watches de entrada no render (RPROBE=1).  Depois do
     * preload, porque module_fn_at() so resolve com o indice do modulo montado. */
    { extern void pool_render_probe_init(void); pool_render_probe_init(); }
    /* card t_69ad9b7b: a camera — wrapper de sub_009cefde (CPDEF) e a cadeia
     * do player/PCO (CPGATE).  Inerte sem env. */
    { extern void pool_campose_probe_init(void); pool_campose_probe_init(); }
    /* card t_5af57d9d: Camera::vt[0x18] (0x75163f) -> 0x750da2 -> 0x850ef1,
     * os tres corpos que montam camera+0x11c.  Inerte sem CW=1. */
    { extern void pool_camwrite_probe_init(void); pool_camwrite_probe_init(); }
    /* CRT init routines absent from the lifted function list: the _initterm_e
     * table at 0xd24820 points at these three, so register them by hand. */
    { extern void sub_008ae41e(CPU*), sub_008af176(CPU*), sub_008aede2(CPU*);
      g_dtab[0x008ae41eu - DISPATCH_TEXT_BASE] = sub_008ae41e;
      g_dtab[0x008af176u - DISPATCH_TEXT_BASE] = sub_008af176;
      g_dtab[0x008aede2u - DISPATCH_TEXT_BASE] = sub_008aede2; }
    /* Funcione(s) ausente(s) da lista do lift, alcancada(s) so por vtable.
     * 0x4ba644 e o slot +0x7c do objeto [esi+0x10] em sub_004c5728 (chamado de
     * sub_00406eca, o corpo do front end que carrega o menu Flash).  Sem esta
     * entrada o call indireto nao resolve: o dispatcher engole o call e deixa
     * os 4 bytes do argumento na pilha (o callee e `ret 4`), o caller volta com
     * esp -4 e o /GS da moldura dele estoura em 0x410a72.  Corpo liftado em
     * shard_extra.c (`tools/lift.py <exe> 0x4ba644`). */
    { extern void sub_004ba644(CPU*), sub_004c6a03(CPU*);
      g_dtab[0x004ba644u - DISPATCH_TEXT_BASE] = sub_004ba644;
      g_dtab[0x004c6a03u - DISPATCH_TEXT_BASE] = sub_004c6a03; }
    /* NOFUNC=0xaddr,...: leave these addresses out of the dispatch table, so
     * the interpreter runs them instead of the lifted C.  Diagnostic tool for
     * a lift that is suspected to be wrong (the interpreter is byte-faithful). */
    { const char *e = getenv("NOFUNC");
      while (e && *e){
          uint32_t a = (uint32_t)strtoul(e, 0, 16);
          if (a >= DISPATCH_TEXT_BASE && a - DISPATCH_TEXT_BASE < DISPATCH_TEXT_SIZE)
              g_dtab[a - DISPATCH_TEXT_BASE] = 0;
          e = strchr(e, ','); if (e) e++; } }
    { extern void bfh_crt_register(void); bfh_crt_register(); }   /* CRT routines the list missed */
    { extern void bfh_crt_register2(void); bfh_crt_register2(); }
    /* Funções alcançadas só por vtable, geradas por tools/lift_missing.py a
     * partir da lista do MISSFILE (o exe não tem .reloc => out/relocs.txt vazio
     * => o genall não as descobre).  Cada uma entra em g_dtab aqui, antes do
     * primeiro frame; ver sub_missing.c. */
    { extern void missing_install(void); missing_install(); }
    /* HUDCNT=0x...,... (card t_771745e0): contador de execucao instalado DEPOIS
     * de missing_install (ultimo dispatch_patch vence), para medir 0x94cdfb e
     * 0x50fdd4 sem GTRACE -- que trava no laco de 45k chamadas/rodada. */
    { extern void pool_hudcnt_init(void); pool_hudcnt_init(); }
    /* TER9=1 (card t_7a97ac19): hooks com checagem de esp em 0x9cd7a7/0x945dbf.
     * TEM de vir DEPOIS de missing_install(): dispatch_patch aplica em ordem e o
     * ultimo vence, e missing_install ja' patcheia 0x945dbf. */
    { extern void pool_ter9_init(void); pool_ter9_init(); }
    /* GTRACE=0xaddr,...: wrap lifted guest functions with an entry/exit log.
     * The boot's failure paths run inside the exe's own lifted code, where no
     * HLE call can name them; this is the instrument that measures them. */
    { extern void gtrace_install(void); gtrace_install(); }
    /* FORCEJOIN=1: liga o ramo de CLIENTE do start-game 0x408d3b (card
     * t_1bbb0b32) interceptando o getter de GSIsServer.  Desligado por padrao. */
    { extern void bfh_forcejoin_install(void); bfh_forcejoin_install(); }
    /* NETLISTEN=<1|2>: substitui o stub 0x826ee5 (vt+0x10 do network server) pelo
     * bind UDP real do listener do servidor -- ver bfh_winsock.c, card t_e0195801. */
    { extern void netlisten_install(void); netlisten_install(); }

    /* TEB (fs:) */
    MR32(TEB_BASE+0x00) = 0xFFFFFFFFu;      /* end of the SEH chain */
    MR32(TEB_BASE+0x04) = STACK_HI;         /* StackBase  */
    MR32(TEB_BASE+0x08) = STACK_LO;         /* StackLimit */
    MR32(TEB_BASE+0x18) = TEB_BASE;         /* Self       */
    MR32(TEB_BASE+0x20) = 100;              /* ProcessId  */
    MR32(TEB_BASE+0x24) = 1;                /* ThreadId   */
    MR32(TEB_BASE+0x2C) = TEB_BASE+0x1000;  /* TLS array  */
    MR32(TEB_BASE+0x30) = PEB_BASE;         /* PEB        */
    MR32(PEB_BASE+0x08) = 0x00400000u;      /* ImageBaseAddress */
    MR32(PEB_BASE+0xA4) = 5; MR32(PEB_BASE+0xA8) = 1;

    memset(&cpu, 0, sizeof cpu);
    cpu.esp = STACK_HI - 0x1000u;
    cpu.top = 0; cpu.fcw = 0x027f;
    cpu.fs_base = TEB_BASE;
    cpu.gs_base = TEB_BASE;

    /* dice_py.dll is the embedded CPython 2.3.4: the ENTIRE game logic (map
     * start, gamemodes, scoring) is Python (mods/bfheroes/python/game/
     * gamemodes/gpm_tut.py, python/bf2/GameLogic.py).  bfheroes.exe imports it
     * STATICALLY -- 47 entries: Py_Initialize, PyRun_SimpleString,
     * Py_InitModule4, PyObject_Call, ... and the exported DATA objects
     * (_Py_NoneStruct, PyExc_*, PyInt_Type, ...) -- so on Windows the image is
     * mapped, its DllMain (CRT init) runs and only then does the exe's entry
     * point call Py_Initialize.  Same order here: map at boot (no file I/O
     * later), attach now, and win32.c writes the exports into the IAT. */
    { uint32_t b = module_by_name("dice_py.dll");
      if (b){ uint32_t err = 0; uint32_t h = module_load(&cpu, "dice_py.dll", &err);
              fprintf(stderr, "[boot] dice_py.dll (CPython 2.3.4) at 0x%08x-0x%08x, DllMain %s (err %u)\n",
                      b, b + 0x183000u, h ? "ok" : "FAILED", err); }
      else fprintf(stderr, "[boot] dice_py.dll NOT preloaded: the Python game logic cannot run\n"); }

    /* FILETEST=1: drive the guest file API directly.  The engine's boot has
     * not reached its first CreateFile yet, and the layer has to be shown
     * working on its own: a UTF-16 path in (the form bfheroes.exe imports),
     * a real file of the game folder out. */
    if (getenv("FILETEST")){
        int fileio_call(CPU *, const char *, uint32_t *);
        char r = 0;
        uint32_t out = 0;
        cpu.esp = STACK_HI - 0x800;
        cpu.ecx = cpu.edx = 0;
        #define GT_W(addr, str) do{ mem_commit((addr), 0x200); \
            for (const char *_s = (str), *_q = _s; ; _q++){ \
                MR16((addr) + 2u*(uint32_t)(_q-_s)) = (uint16_t)*_q; if (!*_q) break; } }while(0)
        GT_W(0x0F080000u, "InstallationData.xml");        /* exists in the game folder */
        GT_W(0x0F080400u, "*.dll");                        /* for the directory scan */
        GT_W(0x0F080800u, "DATA\\SETTINGS\\NOPE.INI");   /* must fail, cleanly */
        /* CreateFileW(name, access=GENERIC_READ, share, sa, disposition=OPEN_EXISTING, flags, 0) */
        PUSH32(0u); PUSH32(0x80u); PUSH32(3u); PUSH32(0u); PUSH32(1u); PUSH32(0x80000000u); PUSH32(0x0F080000u);
        int h = fileio_call(&cpu, "CreateFileW", &out); cpu.esp += 28;
        fprintf(stderr, "[filetest] CreateFileW(InstallationData.xml) handled=%d handle=0x%08x\n", h, out);
        uint32_t fh = out;
        cpu.esp = STACK_HI - 0x800;
        PUSH32(0u); PUSH32(0x0F090000u);                        /* GetFileSize(h, NULL) */
        PUSH32(fh);
        h = fileio_call(&cpu, "GetFileSize", &out); cpu.esp += 8;
        fprintf(stderr, "[filetest] GetFileSize -> handled=%d size=%u\n", h, out);
        cpu.esp = STACK_HI - 0x800;
        PUSH32(0u); PUSH32(0x40u); PUSH32(0x0F0A0000u);          /* ReadFile(h, buf, 0x40, &nread, NULL) */
        PUSH32(fh);
        h = fileio_call(&cpu, "ReadFile", &out); cpu.esp += 16;
        fprintf(stderr, "[filetest] ReadFile -> handled=%d ok=%u first bytes: %.40s\n", h, out,
                (const char *)(g_mem + 0x0F0A0000u));
        cpu.esp = STACK_HI - 0x800; PUSH32(fh); fileio_call(&cpu, "CloseHandle", &out); cpu.esp += 4;
        /* directory scan, the W form the engine uses for its folders */
        cpu.esp = STACK_HI - 0x800;
        PUSH32(0x0F0B0000u); PUSH32(0x0F080400u);
        h = fileio_call(&cpu, "FindFirstFileW", &out); cpu.esp += 8;
        fprintf(stderr, "[filetest] FindFirstFileW(*.dll) handled=%d handle=0x%08x\n", h, out);
        uint32_t find = out;
        for (int i = 0; i < 4 && find != 0xFFFFFFFFu; i++){
            char nm[260];
            for (int k = 0; k < 260; k++){ nm[k] = (char)MR16(0x0F0B0000u + 44u + 2u*k); if (!nm[k]) break; }
            fprintf(stderr, "[filetest]   find[%d]: \"%s\" attr=0x%x\n", i, nm, MR32(0x0F0B0000u));
            cpu.esp = STACK_HI - 0x800; PUSH32(0x0F0B0000u); PUSH32(find);
            fileio_call(&cpu, "FindNextFileW", &out); cpu.esp += 8;
        }
        cpu.esp = STACK_HI - 0x800; PUSH32(find); fileio_call(&cpu, "FindClose", &out); cpu.esp += 4;
        /* a W path that does not exist must come back as a clean failure */
        cpu.esp = STACK_HI - 0x800;
        PUSH32(0u); PUSH32(0x80u); PUSH32(3u); PUSH32(0u); PUSH32(1u); PUSH32(0x80000000u); PUSH32(0x0F080800u);
        h = fileio_call(&cpu, "CreateFileW", &out); cpu.esp += 28;
        fprintf(stderr, "[filetest] CreateFileW(missing) handled=%d handle=0x%08x (INVALID_HANDLE expected)\n", h, out);
        (void)r;
        { extern uint64_t g_file_open, g_file_fail;
          fprintf(stderr, "[filetest] done: %llu opens, %llu failed\n",
                  (unsigned long long)g_file_open, (unsigned long long)g_file_fail); }
        return 0;
    }

    fprintf(stderr, "=== BFH boot: entry sub_008ae4ff  TEB=0x%08x esp=0x%08x ===\n", TEB_BASE, cpu.esp);
    /* Arm the guest-exit jump: ExitProcess/TerminateProcess are how the engine
     * ends itself (a failed /GS check calls TerminateProcess(0xC0000409)).  It
     * never returns on Windows, so returning into the caller (the launch-failure
     * path then loops on MessageBox + exit, 20 million lines in 60 s) is wrong.
     * With the jump armed the boot stops at the exact place the guest decided to
     * quit, and we can name it. */
    { extern jmp_buf g_exit_jmp; extern int g_exit_armed, g_exit_code;
      g_exit_armed = 1;
      if (setjmp(g_exit_jmp) == 0){
          PUSH32(0xDEADC0DEu);
          sub_008ae4ff(&cpu);
          fprintf(stderr, "*** guest entry returned: eip=0x%08x eax=0x%08x\n", cpu.eip, cpu.eax);
      } else {
          extern uint64_t g_win32_calls;
          fprintf(stderr, "*** guest terminated the process: exit code 0x%08x (%llu import calls)\n",
                  (unsigned)g_exit_code, (unsigned long long)g_win32_calls);
          /* BFH_REPORT=1: the WIN32 layer's report, including every import
           * that was CALLED and answered by a stub.  A stub that returns 0
           * looks like "success" to a pointer test and like "equal" to a
           * comparison, so this list is where a silent semantic bug hides. */
          if (getenv("BFH_REPORT")){ extern void win32_unimpl_report(void); win32_unimpl_report(); }
          return 0;
      } }
    return 0;
}
