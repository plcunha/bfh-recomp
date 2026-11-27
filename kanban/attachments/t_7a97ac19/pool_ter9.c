/* pool_ter9.c -- card t_7a97ac19.
 *
 * O que este instrumento responde: QUEM quebra o `esp` do guest.  Na rodada
 * TER7 (binario /tmp/bfh-ter6) a cadeia do crash medida foi
 *
 *   sub_00472c98 -> sub_70006fb4 (RendDX9) -> sub_7000a353 -> [vtable+0x1c]
 *     -> sub_00945dbf -> [vtable+0x48] -> sub_009cd7a7  (crash)
 *
 * com `esp` ja' invalido dentro de sub_009cd7a7, e o relatorio do SIGSEGV
 * imprimindo `esp=0xfffffffd` -- que NAO e' resultado de push/pop/add/ret
 * (nao e' alinhado a 4): alguem ATRIBUIU esse valor.  Como sub_00945dbf so'
 * faz push/pop equilibrados e sub_7000a353 nao toca em esp, o valor tem de vir
 * de antes.  Os dois alvos abaixo sao alcancados por `jmp [vtbl+N]`
 * (DISPATCH_TAIL -> dispatch_indirect), portanto o dispatch_patch os pega; o
 * `this` de cada um e' impresso, e um anel com os ultimos 128 hits mostra a
 * passagem de bastao quando o esp quebra.
 *
 * Knobs (todos OFF por default; o wrapper e' pass-through puro):
 *   TER9=1     arma os dois hooks + o anel
 *   TER9V=1    loga TODA entrada (cuidado: milhares de linhas)
 *   TER9ESP=<lo>-<hi>  janela valida de esp (default 0x03000000..0x09000000)
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <execinfo.h>
#include <pthread.h>
#include <time.h>

typedef void (*t9_fn)(CPU*);
void dispatch_patch(uint32_t a, t9_fn f);
t9_fn guest_fn_at_addr(uint32_t a);

static int t9_on(void){ static int v = -1;
    if (v < 0){ const char *e = getenv("TER9"); v = (e && *e && *e != '0'); } return v; }
static int t9_verbose(void){ static int v = -1;
    if (v < 0){ const char *e = getenv("TER9V"); v = (e && *e && *e != '0'); } return v; }
static uint32_t t9_lo(void){ static uint32_t v; static int set;
    if (!set){ set = 1; v = 0x03000000u; const char *e = getenv("TER9ESP");
               if (e && *e) v = (uint32_t)strtoul(e, 0, 16); } return v; }
static uint32_t t9_hi(void){ static uint32_t v; static int set;
    if (!set){ set = 1; v = 0x09000000u; const char *e = getenv("TER9ESP");
               if (e && strchr(e, '-')) v = (uint32_t)strtoul(strchr(e, '-') + 1, 0, 16); } return v; }

/* ---- anel de passagem de bastao ------------------------------------- */
#define T9_RING 128
typedef struct { uint32_t fn, esp, ebp, ths; } t9_ent;
static t9_ent t9_ring[T9_RING];
static unsigned long t9_rn;
static int t9_bad_shown;

static void t9_push(uint32_t fn, CPU *c){
    t9_ent *e = &t9_ring[t9_rn % T9_RING];
    e->fn = fn; e->esp = c->esp; e->ebp = c->ebp; e->ths = c->ecx;
    t9_rn++;
}
static void t9_ring_dump(const char *why){
    unsigned long n = t9_rn < T9_RING ? t9_rn : T9_RING;
    fprintf(stderr, "[ter9] anel (%s): %lu hits, ultimos %lu em ordem:\n", why, t9_rn, n < 24 ? n : 24ul);
    for (unsigned long i = (n < 24 ? 0 : n - 24); i < n; i++){
        t9_ent *e = &t9_ring[i % T9_RING];
        fprintf(stderr, "[ter9]   #%lu fn=0x%08x esp=0x%08x ebp=0x%08x this=0x%08x\n",
                t9_rn - n + i, e->fn, e->esp, e->ebp, e->ths);
    }
}
static void t9_bad(const char *who, CPU *c){
    if (t9_bad_shown >= 6) return;
    t9_bad_shown++;
    fprintf(stderr, "\n[ter9] BADESP %s esp=0x%08x (janela 0x%08x..0x%08x) ebp=0x%08x "
                    "eip=0x%08x this(ecx)=0x%08x\n",
            who, c->esp, t9_lo(), t9_hi(), c->ebp, c->eip, c->ecx);
    t9_ring_dump(who);
    { void *bt[48]; int nb = backtrace(bt, 48);
      fprintf(stderr, "[ter9] HOST backtrace:\n"); backtrace_symbols_fd(bt, nb, 2); }
    fflush(stderr);
}
static void t9_chk(const char *who, CPU *c){
    uint32_t s = c->esp;
    /* Duas janelas legitimas: a pilha da thread principal (~0x05fe_xxxx) e as
     * pilhas das threads do guest (win32_ext.c: GTHREAD_STACK, alocadas a partir
     * de g_tstack_next em 0x60xx_xxxx -- vistas em 0x601feff8).  O ESPCHK do
     * dispatch.c usa so' [0x04000000,0x07000000) e por isso dispara 3 vezes na
     * thread de rede no boot e gasta o orcamento antes do crash. */
    if ((s >= 0x03000000u && s < 0x09000000u) || (s >= 0x58000000u && s < 0x80000000u)) return;
    t9_bad(who, c);
}

/* ---- hooks ---------------------------------------------------------- */
static t9_fn o_9cd, o_945;
static long n_9cd, n_945;

/* Watchdog de 1 s: registra o ultimo hook visto e o esp/ebp do CPU principal. */
static void *t9_hb(void *p){
    CPU *(*fp)(void) = (CPU *(*)(void))p;
    struct timespec nx;
    for (;;){
        clock_gettime(CLOCK_MONOTONIC, &nx); nx.tv_sec += 1;
        while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &nx, 0) != 0) { }
        if (n_9cd == 0) continue;
        { CPU *c = fp(); unsigned long k = (t9_rn ? (t9_rn - 1) % T9_RING : 0);
          fprintf(stderr, "[ter9] hb n9cd=%ld ultimo={fn=0x%08x esp=0x%08x ebp=0x%08x this=0x%08x}"
                          " agora esp=0x%08x ebp=0x%08x eip=0x%08x\n",
                  n_9cd, t9_ring[k].fn, t9_ring[k].esp, t9_ring[k].ebp, t9_ring[k].ths,
                  c ? c->esp : 0u, c ? c->ebp : 0u, c ? c->eip : 0u);
          fflush(stderr); }
    }
    return 0;
}

/* ---- hook automatico do PRIMEIRO callee virtual de sub_009cd7a7 --------
 * O corpo de 0x9cd7a7 (= 0xa02bdc) faz, logo na entrada:
 *      esi = this(ecx); eax = [esi]; call [eax+0xa8]
 * e e' DEPOIS dessa chamada que o `ebp` do chamador aparece como 1 (o crash
 * medido: MRF32(ebp-0xc) com ebp=1).  Esse call sai pelo fast path de
 * DISPATCH_CALL (g_dtab), que NAO passa por dispatch_indirect -- por isso o
 * CSALL do dispatch.c nunca o viu.  Aqui o alvo e' lido da vtable VIVA na
 * primeira entrada e o wrapper e' instalado com dispatch_patch, que o fast path
 * respeita.  T9FIX=1 restaura ebx/esi/edi/ebp (teste da correcao). */
static uint32_t t9_tgt, t9_vt, t9_ths;
static t9_fn t9_orig;
static int t9_installed, t9_fix = -1, t9_cshow;

static void t9_cw(CPU *c){
    uint32_t b = c->ebx, s = c->esi, d = c->edi, p = c->ebp, e = c->esp;
    if (t9_fix < 0){ const char *v = getenv("T9FIX"); t9_fix = (v && *v && *v != '0'); }
    t9_orig(c);
    if (c->ebx != b || c->esi != s || c->edi != d || c->ebp != p){
        if (t9_cshow++ < 24)
            fprintf(stderr, "[ter9] CALLEE 0x%08x (vt 0x%08x +0xa8) destroi: ebx %08x->%08x "
                            "esi %08x->%08x edi %08x->%08x ebp %08x->%08x esp %08x->%08x fix=%d\n",
                    t9_tgt, t9_vt, b, c->ebx, s, c->esi, d, c->edi, p, c->ebp, e, c->esp, t9_fix);
        if (t9_fix){ c->ebx = b; c->esi = s; c->edi = d; c->ebp = p; }
    }
}
/* Um wrapper por candidato: o wrapper precisa saber QUAL alvo ele envolve. */
static t9_fn t9_in_orig[6];
static uint32_t t9_in_addr[6];
static int t9_ishow;
static void t9_iw_body(CPU *c, int k){
    uint32_t b = c->ebx, s = c->esi, d = c->edi, p = c->ebp, e = c->esp;
    t9_in_orig[k](c);
    if (c->ebx != b || c->esi != s || c->edi != d || c->ebp != p){
        if (t9_ishow++ < 60)
            fprintf(stderr, "[ter9] T9IN alvo[%d]=0x%08x: ebx %08x->%08x esi %08x->%08x "
                            "edi %08x->%08x ebp %08x->%08x esp %08x->%08x\n",
                    k, t9_in_addr[k], b, c->ebx, s, c->esi, d, c->edi, p, c->ebp, e, c->esp);
        fflush(stderr);
    }
}
static void t9_iw0(CPU *c){ t9_iw_body(c, 0); }
static void t9_iw1(CPU *c){ t9_iw_body(c, 1); }
static void t9_iw2(CPU *c){ t9_iw_body(c, 2); }
static void t9_iw3(CPU *c){ t9_iw_body(c, 3); }
static void t9_iw4(CPU *c){ t9_iw_body(c, 4); }
static void t9_iw5(CPU *c){ t9_iw_body(c, 5); }
static t9_fn t9_iwt[6] = { t9_iw0, t9_iw1, t9_iw2, t9_iw3, t9_iw4, t9_iw5 };

static void t9_arm_callee(CPU *c){
    extern void *module_fn_at(uint32_t);
    if (t9_installed) return;
    t9_installed = 1;
    t9_ths = c->ecx;
    t9_vt = (t9_ths && mem_is_committed(t9_ths)) ? MR32(t9_ths) : 0;
    t9_tgt = (t9_vt && mem_is_committed(t9_vt + 0xa8u)) ? MR32(t9_vt + 0xa8u) : 0;
    t9_orig = t9_tgt ? guest_fn_at_addr(t9_tgt) : 0;
    if (!t9_orig && t9_tgt) t9_orig = (t9_fn)module_fn_at(t9_tgt);
    fprintf(stderr, "[ter9] 1a entrada de 9cd7a7: this=0x%08x vt=0x%08x alvo[0xa8]=0x%08x orig=%s\n",
            t9_ths, t9_vt, t9_tgt, t9_orig ? "ok" : "AUSENTE");
    if (t9_orig) dispatch_patch(t9_tgt, t9_cw);
    /* T9IN=1: um nivel abaixo -- os callees de sub_009ce773 (o alvo acima), para
     * saber QUAL deles devolve ebp=1.  Dois sao diretos (0x9cecb2, 0x9cefde) e
     * dois sao slots de vtable lidos da cabeca do objeto VIVO (esi = ecx):
     *   [esi+0x6e8] -> +0x50      [0x11df160] -> +0x48
     *   [esi]       -> +0x14      [esi]       -> +0x18
     * (os dois de [0x12b9514]/[0x12b9510] sao imports: aparecem em ESPTRACE). */
    { const char *e = getenv("T9IN");
      if (e && *e && *e != '0'){
          uint32_t cand[6]; int n = 0;
          cand[n++] = 0x009cecb2u; cand[n++] = 0x009cefdeu;
          { uint32_t o = (t9_ths && mem_is_committed(t9_ths + 0x6e8u)) ? MR32(t9_ths + 0x6e8u) : 0;
            uint32_t vt = (o && mem_is_committed(o)) ? MR32(o) : 0;
            if (vt && mem_is_committed(vt + 0x50u)) cand[n++] = MR32(vt + 0x50u); }
          { uint32_t o = MR32(0x11df160u);
            uint32_t vt = (o && mem_is_committed(o)) ? MR32(o) : 0;
            if (vt && mem_is_committed(vt + 0x48u)) cand[n++] = MR32(vt + 0x48u); }
          if (t9_vt && mem_is_committed(t9_vt + 0x18u)){
              cand[n++] = MR32(t9_vt + 0x14u); cand[n++] = MR32(t9_vt + 0x18u); }
          for (int i = 0; i < n; i++){
              t9_fn o = cand[i] ? guest_fn_at_addr(cand[i]) : 0;
              if (!o && cand[i]) o = (t9_fn)module_fn_at(cand[i]);
              fprintf(stderr, "[ter9] T9IN candidato[%d]=0x%08x orig=%s\n",
                      i, cand[i], o ? "ok" : "AUSENTE");
              if (o){ t9_in_orig[i] = o; t9_in_addr[i] = cand[i];
                      dispatch_patch(cand[i], t9_iwt[i]); }
          }
      } }
    fflush(stderr);
}

static void w_9cd(CPU *c){
    n_9cd++;
    t9_push(0x009cd7a7u, c);
    t9_chk("sub_009cd7a7", c);
    if (n_9cd <= 2) t9_arm_callee(c);
    if (t9_verbose())
        fprintf(stderr, "[ter9] 9cd7a7 #%ld esp=0x%08x ebp=0x%08x this=0x%08x\n",
                n_9cd, c->esp, c->ebp, c->ecx);
    o_9cd(c);
    if (t9_verbose())
        fprintf(stderr, "[ter9] 9cd7a7 #%ld SAIU esp=0x%08x eax=0x%08x\n", n_9cd, c->esp, c->eax);
}
static void w_945(CPU *c){
    n_945++;
    t9_push(0x00945dbfu, c);
    t9_chk("sub_00945dbf", c);
    if (t9_verbose())
        fprintf(stderr, "[ter9] 945dbf #%ld esp=0x%08x ebp=0x%08x this=0x%08x\n",
                n_945, c->esp, c->ebp, c->ecx);
    o_945(c);
    if (t9_verbose())
        fprintf(stderr, "[ter9] 945dbf #%ld SAIU esp=0x%08x eax=0x%08x\n", n_945, c->esp, c->eax);
}


/* ---- T9FIX: reparo de ABI na fronteira de UMA funcao medida ------------
 * 0x701f6d61 (RendDX9) DEVOLVE esp 0x68 abaixo e ebp=1 (medido no TER16 com
 * ter9_p no corpo de sub_009ce773: pos_vt18 esp=05feea18 ebp=00000001).  Ele e'
 * thiscall sem argumentos chamado por `call *0x18(%eax)`, entao o contrato e'
 * devolver esp/ebx/esi/edi/ebp intactos; restaurar os cinco e' o ABI do guest.
 * Knobs: T9REPAIR=<addr,addr...> (default: 0x701f6d61), T9FIX=1 (restaura). */
static uint32_t t9_rep_addr[8];
static t9_fn    t9_rep_orig[8];
static int      t9_rep_n;
static long     t9_rep_show;
static int t9_fixon(void){ static int v = -1; if (v < 0){ const char *e = getenv("T9FIX"); v = (e && *e && *e != '0'); } return v; }
static void t9_rw_body(CPU *c, int k){
    uint32_t e = c->esp, b = c->ebx, s = c->esi, d = c->edi, p = c->ebp;
    t9_rep_orig[k](c);
    if (c->esp != e || c->ebp != p || c->esi != s || c->edi != d || c->ebx != b){
        if (t9_rep_show++ < 20)
            fprintf(stderr, "[ter9] REPARO 0x%08x: esp %08x->%08x ebp %08x->%08x esi %08x->%08x "
                            "edi %08x->%08x ebx %08x->%08x fix=%d\n", t9_rep_addr[k],
                    e, c->esp, p, c->ebp, s, c->esi, d, c->edi, b, c->ebx, t9_fixon());
        if (t9_fixon()){ c->esp = e; c->ebx = b; c->esi = s; c->edi = d; c->ebp = p; }
    }
}
static void t9_rw0(CPU *c){ t9_rw_body(c, 0); }
static void t9_rw1(CPU *c){ t9_rw_body(c, 1); }
static void t9_rw2(CPU *c){ t9_rw_body(c, 2); }
static void t9_rw3(CPU *c){ t9_rw_body(c, 3); }
static t9_fn t9_rwt[4] = { t9_rw0, t9_rw1, t9_rw2, t9_rw3 };
static void t9_arm_repair(void){
    extern void *module_fn_at(uint32_t);
    const char *e = getenv("T9REPAIR");
    if (t9_rep_n) return;
    if (!e || !*e) e = "701f6d61";
    while (e && *e && t9_rep_n < 4){
        uint32_t a = (uint32_t)strtoul(e, 0, 16);
        if (a){
            t9_fn o = guest_fn_at_addr(a);
            if (!o) o = (t9_fn)module_fn_at(a);
            fprintf(stderr, "[ter9] REPARO alvo=0x%08x orig=%s\n", a, o ? "ok" : "AUSENTE");
            if (o){ t9_rep_addr[t9_rep_n] = a; t9_rep_orig[t9_rep_n] = o;
                    dispatch_patch(a, t9_rwt[t9_rep_n]); t9_rep_n++; }
        }
        e = strchr(e, ','); if (e) e++;
    }
}

void pool_ter9_init(void){
    if (!t9_on()) return;
    o_9cd = guest_fn_at_addr(0x009cd7a7u);
    if (o_9cd) dispatch_patch(0x009cd7a7u, w_9cd);
    o_945 = guest_fn_at_addr(0x00945dbfu);
    if (o_945) dispatch_patch(0x00945dbfu, w_945);
    fprintf(stderr, "[ter9] TER9 on: 9cd7a7=%s 945dbf=%s janela esp 0x%08x..0x%08x v=%d\n",
            o_9cd ? "hook" : "AUSENTE", o_945 ? "hook" : "AUSENTE", t9_lo(), t9_hi(), t9_verbose());
    fflush(stderr);
    /* Watchdog: o crash mata o processo antes de qualquer ring ser impresso, e
     * sampling por thread e' a unica testemunha do `esp` do CPU principal entre
     * dois beats de 1 s.  So' imprime depois que o primeiro hook foi visto. */
    t9_arm_repair();
    { extern CPU *bfh_cpu_ptr(void);
      pthread_t th;
      if (pthread_create(&th, 0, t9_hb, (void *)bfh_cpu_ptr) == 0) pthread_detach(th); }
}

/* ---- sondas dentro do corpo liftado (gen/all2/shard_0034.c) ---------- */
void ter9_p(CPU *c, const char *where){
    static long n;
    if (!getenv("T9P")) return;
    if (n++ > 400) return;
    fprintf(stderr, "[t9p] %-12s esp=%08x ebp=%08x esi=%08x edi=%08x ebx=%08x eax=%08x ecx=%08x\n",
            where, c->esp, c->ebp, c->esi, c->edi, c->ebx, c->eax, c->ecx);
    fflush(stderr);
}
void ter9_p2(CPU *c, const char *where, uint32_t alvo){
    static long n;
    if (!getenv("T9P")) return;
    if (n++ > 200) return;
    fprintf(stderr, "[t9p] %-12s ALVO=0x%08x  esp=%08x ebp=%08x esi=%08x\n",
            where, alvo, c->esp, c->ebp, c->esi);
    fflush(stderr);
}
