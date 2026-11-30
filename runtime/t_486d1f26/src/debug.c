/* Debugging: guest watchpoint + instruction hooks */
#include "cpu.h"
#include "featurelist.h"
#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/* resolve the nearest function with the function address table */
extern const uint32_t g_fn_addr[]; extern const uint32_t g_fn_count;
static uint32_t near_fn(uint32_t a){
    uint32_t lo=0, hi=g_fn_count, best=0;
    while(lo<hi){ uint32_t m=(lo+hi)/2;
        if(g_fn_addr[m]<=a){ best=g_fn_addr[m]; lo=m+1; } else hi=m; }
    return best;
}

void itrace_dump(int n){
    if (!g_itrace_n){ fprintf(stderr,"  (instruction trace empty - not recorded without WATCH=1)\n"); return; }
    uint64_t start = g_itrace_n > (uint64_t)n ? g_itrace_n - n : 0;
    fprintf(stderr,"\n=== LAST %llu GUEST INSTRUCTIONS (executed in total: %llu) ===\n",
            (unsigned long long)(g_itrace_n-start), (unsigned long long)g_itrace_n);
    uint32_t last_fn = 0;
    for (uint64_t k=start; k<g_itrace_n; k++){
        uint32_t ip = g_itrace[(uint32_t)k & ITRACE_MASK];
        uint32_t f  = near_fn(ip);
        if (f != last_fn){ fprintf(stderr,"  --- sub_%08x ---\n", f); last_fn = f; }
        fprintf(stderr,"    %llu  0x%08x  (+0x%x)\n",
                (unsigned long long)k, ip, ip - f);
    }
}
void guest_backtrace(CPU*,int);

#define WRING 128
typedef struct { uint32_t ip, oldv, newv; uint64_t seq; } WEnt;
static WEnt g_ring[WRING];
static uint64_t g_wcount = 0;

extern void (*g_itrace_dump_fn)(int);
/* (card t_486d1f26) the probes get the change with the culprit guest ip: the
 * guest watchpoint (cpu.h WCHK, one load per instruction) reports the ip of the
 * instruction that wrote, which names the function without gdb.  Weak, so a
 * build without the probe keeps this file self-contained. */
extern void bfh_watch_hook(uint32_t ip, uint32_t oldv, uint32_t newv) __attribute__((weak));
void watch_report_change(uint32_t culprit_ip, uint32_t oldv, uint32_t newv){
    g_ring[g_wcount % WRING] = (WEnt){culprit_ip, oldv, newv, g_wcount};
    g_wcount++;
    if (bfh_watch_hook) bfh_watch_hook(culprit_ip, oldv, newv);
    if (getenv("WATCHLOG"))
        fprintf(stderr, "[watch] #%llu at ip=0x%08x  0x%08x -> 0x%08x\n",
                (unsigned long long)g_wcount, culprit_ip, oldv, newv);
    /* On the first change dump the instruction trace: it shows exactly
     * which call chain led to the write. */
    if (g_wcount == 1 && getenv("WATCH_ITRACE")){
        fprintf(stderr,"\n*** watchpoint first change: 0x%08x  %08x -> %08x\n",
                culprit_ip, oldv, newv);
        itrace_dump(getenv("WATCH_ITRACE_N") ? atoi(getenv("WATCH_ITRACE_N")) : 120);
    }
}

static void __attribute__((constructor)) _dbg_init(void){ g_itrace_dump_fn = itrace_dump; }
void mem_commit(uint32_t,uint32_t);
void watch_arm(uint32_t addr){
    if (addr) mem_commit(addr & ~0x3FFFu, 0x4000u);   /* make sure the watched page exists */
    g_watch_addr = addr;
    g_watch_val  = addr ? MR32(addr) : 0;
    g_wcount = 0;
    fprintf(stderr,"watchpoint: guest 0x%08x armed (initial value 0x%08x)\n", addr, g_watch_val);
}

void watch_dump(const char *why, int maxn){
    fprintf(stderr,"\n=== WATCHPOINT DUMP (%s) ===\n", why);
    fprintf(stderr,"  watched address: 0x%08x   changes in total: %llu\n",
            g_watch_addr, (unsigned long long)g_wcount);
    uint64_t start = g_wcount > (uint64_t)maxn ? g_wcount - maxn : 0;
    for (uint64_t k = start; k < g_wcount; k++){
        WEnt *e = &g_ring[k % WRING];
        fprintf(stderr,"  #%-6llu insn 0x%08x   0x%08x -> 0x%08x\n",
                (unsigned long long)e->seq, e->ip, e->oldv, e->newv);
    }
}

/* --- instruction hooks --- */
uint64_t g_hook_hits = 0, g_gs_fail = 0;
static int g_gs_reported = 0;

static const struct { uint32_t ip; const char *what; } g_hook_names[] = {
    {0x0076115eu,"__security_check_cookie entry"},
    {0x00761167u,"jne -> __report_gsfailure"},
    {0x0076112du,"__report_gsfailure body"},
    {0x00761141u,"call reporter(1,0)"},
    {0x0076c25cu,"reporter function entry"},
    {0x0076c2b9u,"took the 'Buffer overrun' branch"},
    {0x0076c2a0u,"reporter: error type switch"},
};
/* --- recursion hunter: sub_0065ae25 --- */
typedef struct { uint32_t a1,a3,esp,cnt,esi,cntw,idx0,s4,eax,e48,edi,edival,inner; } RecEnt;
#define RECR 32
static RecEnt g_rec[RECR];
static uint32_t g_rec_n = 0, g_rec_esp0 = 0;
void guest_hook(CPU *c, uint32_t ip){
    g_hook_hits++;
    if (features_hook(c, ip)) return;          /* the features' hooks (features.c) */
    if (ip == 0x0065ae25u){
        uint32_t a1=MR32(c->esp+4u), a2=MR32(c->esp+8u), a3=MR32(c->esp+12u);
        if (!g_rec_esp0) g_rec_esp0 = c->esp;
        uint32_t esi_ = MR32(c->ecx+0x2cu) + a1*0x64u;
        uint32_t cnt_ = mem_is_committed(esi_+0x34) ? MR16(esi_+0x34) : 0xFFFFu;
        uint32_t ebx_ = (mem_is_committed(esi_+0x14)&&mem_is_committed(esi_))
                        ? (MR32(esi_+0x14) + MR32(esi_)) : 0;
        uint32_t idx0 = (ebx_ && mem_is_committed(ebx_)) ? MR16(ebx_) : 0xFFFFu;
        uint32_t s4   = mem_is_committed(esi_+4) ? MR32(esi_+4) : 0;
        uint32_t sbase= mem_is_committed(esi_)   ? MR32(esi_)   : 0;
        uint32_t eaxv = idx0*0x64u + s4;
        uint32_t e48  = mem_is_committed(eaxv+0x48) ? MR32(eaxv+0x48) : 0;
        uint32_t edi_ = e48 + sbase;
        uint32_t ediw = mem_is_committed(edi_) ? MR16(edi_) : 0xFFFFu;
        uint32_t pc   = mem_is_committed(eaxv+0xc) ? MR32(eaxv+0xc) : 0;
        uint32_t inner= (pc && mem_is_committed(pc+0x10)) ? MR32(pc+0x10) : 0;
        (void)a2;
        g_rec[g_rec_n % RECR] = (RecEnt){a1,a3 & 0xffffu,c->esp,g_rec_n,esi_,cnt_,idx0,s4,eaxv,e48,edi_,ediw,inner};
        g_rec_n++;
        uint32_t depth = (g_rec_esp0 > c->esp) ? (g_rec_esp0 - c->esp) : 0;
        if (depth > 0x400000u){       /* 4 MB of stack used = runaway recursion */
            fprintf(stderr,"\n*** RUNAWAY RECURSION: %u calls, %u KB of stack used\n",
                    g_rec_n, depth/1024u);
            fprintf(stderr,"    last %d calls (arg1, arg2, arg3, esp):\n", RECR);
            uint32_t start = g_rec_n > RECR ? g_rec_n - RECR : 0;
            for (uint32_t k=start;k<g_rec_n;k++){
                RecEnt *e=&g_rec[k % RECR];
                fprintf(stderr,"      #%-7u a1=%-4u outerCnt=%-3u idx0=%-4u [esi+4]=0x%08x"
                               " eax=0x%08x [eax+0x48]=0x%08x edi=0x%08x [edi]=%-5u innerCnt=%u\n",
                        e->cnt, e->a1, e->cntw, e->idx0, e->s4, e->eax, e->e48,
                        e->edi, e->edival, e->inner);
            }
            itrace_dump(12);
            if (g_watch_addr) watch_dump("at the recursion", 20);
            _exit(5);
        }
        return;
    }
    if (ip == 0x0066887eu){
        /* movzx esi, word [edi+4] : type/class key */
        static int n=0;
        if (n<40){
            uint32_t e = c->edi;
            uint32_t cls = mem_is_committed(e+4) ? MR16(e+4) : 0xFFFFu;
            uint32_t t   = mem_is_committed(e)   ? MR16(e)   : 0xFFFFu;
            uint32_t el  = mem_is_committed(e+6) ? MR16(e+6) : 0xFFFFu;
            fprintf(stderr,"  [type %2d] edi=0x%08x  [edi]=%-5u [edi+4]=%-5u [edi+6]=%-5u\n",
                    n, e, t, cls, el);
            n++;
        }
        return;
    }
    if (ip == 0x0076115eu){                       /* __security_check_cookie entry */
        uint32_t expect = MR32(0x0081a1d0u);
        if (c->ecx != expect){
            g_gs_fail++;
            if (g_gs_reported < 3){
                g_gs_reported++;
                uint32_t cookie_slot = c->ebp - 4u;
                fprintf(stderr,"\n*** /GS COOKIE FAILURE ***\n");
                fprintf(stderr,"  ecx (stack^ret)   = 0x%08x\n", c->ecx);
                fprintf(stderr,"  expected (global) = 0x%08x\n", expect);
                fprintf(stderr,"  ebp               = 0x%08x\n", c->ebp);
                fprintf(stderr,"  COOKIE SLOT       = 0x%08x  (value 0x%08x)\n",
                        cookie_slot, MR32(cookie_slot));
                fprintf(stderr,"  return address [ebp+4] = 0x%08x\n", MR32(c->ebp + 4u));
                fprintf(stderr,"  slot ^ return          = 0x%08x\n",
                        MR32(cookie_slot) ^ MR32(c->ebp + 4u));
                guest_backtrace(c, 8);
                if (g_watch_addr) watch_dump("cookie check failed", 24);
            }
        }
    }
}


/* ---- function coverage buffer ------------------------------------------ */
#define COV_SIZE 3676913u
uint32_t *g_cov = 0;
uint32_t g_last_fn = 0;
int      g_prof_on = 0;
static void __attribute__((constructor)) _cov_init(void){
    if (getenv("COVREPORT")){ g_cov = calloc(COV_SIZE, sizeof *g_cov); g_prof_on = 1; }
}
void cov_reset(void){
    if (g_cov) memset(g_cov, 0, (size_t)COV_SIZE * sizeof *g_cov);
}
/* Plain dump (no top-30 list, counts kept): autotest "covdump". */
void cov_dump(const char *path){
    if (!g_cov) return;
    FILE *f = fopen(path, "w");
    if (!f) return;
    unsigned long n = 0;
    for (uint32_t i = 0; i < COV_SIZE; i++)
        if (g_cov[i]){ fprintf(f, "%08x %u\n", 0x00401000u + i, g_cov[i]); n++; }
    fclose(f);
    fprintf(stderr, "  coverage: %lu functions -> %s\n", n, path);
}
void cov_report(const char *path){
    if (!g_cov) return;
    FILE *f = fopen(path, "w");
    if (!f) return;
    unsigned long n = 0;
    for (uint32_t i = 0; i < COV_SIZE; i++)
        if (g_cov[i]){ fprintf(f, "%08x %u\n", 0x00401000u + i, g_cov[i]); n++; }
    fclose(f);
    fprintf(stderr, "  coverage: %lu functions ran -> %s\n", n, path);
    /* MOST CALLED: a direct measurement of "what is the game doing?".
     * COVTOP=<n> lists n of them (30; tools/inline_pick.py reads ~1000). */
    { unsigned long long tot = 0; for (uint32_t i = 0; i < COV_SIZE; i++) tot += g_cov[i];
      fprintf(stderr, "  coverage: %llu calls in all\n", tot); }
    const char *ct = getenv("COVTOP");
    int top = ct && *ct ? atoi(ct) : 30;
    fprintf(stderr, "  --- MOST CALLED GUEST FUNCTIONS ---\n");
    for (int k = 0; k < top; k++){
        uint32_t bi = 0, best = 0;
        for (uint32_t i = 0; i < COV_SIZE; i++)
            if (g_cov[i] > best){ best = g_cov[i]; bi = i; }
        if (!best) break;
        fprintf(stderr, "    %10u  sub_%08x\n", best, 0x00401000u + bi);
        g_cov[bi] = 0;
    }
}

/* ---- temporary: trace of the engine init (0x410ad7) at each call ----
 * D410A=1 prints edi/esi/esp after every call of the lifted init: the
 * engine's `this` (edi) was arriving at 0x410d8c as 0, which made every
 * member store land in low memory ([0x10] = the new 0x48 object) and turned
 * the cleanup path into a NULL virtual call.  Env-gated: no cost when off. */
void dbgmark(int id, CPU *c){
    static int on = -1;
    if (on < 0) on = getenv("D410A") ? 1 : 0;
    if (!on) return;
    fprintf(stderr, "[d410a] #%d edi=%08x esi=%08x esp=%08x eax=%08x\n",
            id, c->edi, c->esi, c->esp, c->eax);
    if (id == 1998){
        fprintf(stderr, "[d410a]   stack:");
        for (int k = 0; k < 8; k++) fprintf(stderr, " %08x", *(uint32_t*)(g_mem + c->esp + 4u*(uint32_t)k));
        fprintf(stderr, "\n");
    }
}

/* BLKTRACE=<n>: the first n block entries of the instrumented front-end frame
 * function sub_00401078, in execution order.  The lift is straight-line C, so
 * the only way to see which branch the guest took inside a 210-block function
 * is to mark the labels. */
void bfh_blk(unsigned a){
    static int on = -1, uniq = 0; static long max = 0, n = 0;
    static unsigned seen[4096]; static int ns = 0;
    if (on < 0){ const char *e = getenv("BLKTRACE"); on = (e && *e) ? 1 : 0;
                 max = on ? atol(e) : 0;
                 { const char *u = getenv("BLKUNIQ"); uniq = (u && *u) ? 1 : 0; } }
    if (!on) return;
    if (a == 0x0040facdu) return;    /* the frame pacer: would flood the log */
    if (uniq){
        for (int i = 0; i < ns; i++) if (seen[i] == a) return;
        if (ns >= 4096) return;
        seen[ns++] = a;
    } else if (n >= max) return;
    n++;
    fprintf(stderr, "[blk] %08x\n", a);
}

/* BLKTRACE helper: print a tag and one value (call-site target probes). */
void bfh_p2(unsigned a, unsigned b){
    static int on = -1;
    static unsigned tags[32]; static int cnt[32], nt = 0;
    if (on < 0) on = getenv("BLKTRACE") ? 1 : 0;
    if (!on) return;
    int i; for (i = 0; i < nt; i++) if (tags[i] == a) break;
    if (i == nt){ if (nt >= 32) return; tags[nt] = a; cnt[nt] = 0; nt++; }
    if (cnt[i] >= 4) return;
    cnt[i]++;
    fprintf(stderr, "[p2] %08x %08x\n", a, b);
}

/* BFHCNT=1: counting probe.  Unlike bfh_p2 (max 4 hits) this keeps a counter
 * per tag, prints the first 3 hits with their value and then a census every
 * 1000 hits, so a path that runs at frame rate (100 Hz) gives a rate without
 * flooding the log.  Tag-space 64, no allocation. */
void bfh_cnt(unsigned a, unsigned b){
    static int on = -1;
    static unsigned tags[512]; static unsigned long cnt[512]; static int nt = 0;
    if (on < 0) on = getenv("BFHCNT") ? 1 : 0;
    if (!on) return;
    int i; for (i = 0; i < nt; i++) if (tags[i] == a) break;
    if (i == nt){ if (nt >= 512) return; tags[nt] = a; cnt[nt] = 0; nt++; }
    cnt[i]++;
    if (cnt[i] <= 3 || (cnt[i] % 1000) == 0)
        fprintf(stderr, "[cnt] %08x #%lu val=%08x\n", a, cnt[i], b);
}

/* BFHSEQ=1: ordered single-value probe.  Prints "<n> <value>" with a global
 * counter, so a straight-line lifted function can be traced by inserting
 * bfh_seq(c->esp) before every call and reading the sequence back. */
void bfh_seq(unsigned v){
    static int on = -1; static unsigned long n = 0;
    if (on < 0) on = getenv("BFHSEQ") ? 1 : 0;
    if (!on) return;
    if (n > 200000) return;
    fprintf(stderr, "[seq] %lu %08x\n", ++n, v);
}

/* ---- card t_7093e0b0: SwiffPlayer host-API call log -----------------------
 * The Flash movie reaches the game through ~243 named stubs inside
 * SwiffPlayer.dll (the lift at 0x70500000).  Each stub is one host call
 * ("getMappedString", "getLastErrorString", "cancel", ...).  SWFAPI=1 prints
 * stub + ecx + first two stack args, in order, interleaved with the engine's
 * own stderr, so a trace line can be matched to the host call that produced
 * it. */
static int swfapi_on(void){
    static int on = -1;
    if (on < 0){ const char *e = getenv("SWFAPI"); on = (e && *e && *e != '0') ? 1 : 0; }
    return on;
}
static void swf_putbytes(uint32_t a, int n){
    for (int i = 0; i < n; i++){
        unsigned char ch = mem_is_committed(a + (unsigned)i) ? MR8(a + (unsigned)i) : 0;
        fputc((ch >= 32 && ch < 127) ? ch : '.', stderr);
    }
}
void swf_ev2(unsigned stub, unsigned ecxv, unsigned a1, unsigned a2){
    if (!swfapi_on()) return;
    fprintf(stderr, "[swfapi] %08x ecx=%08x a1=%08x a2=%08x\n", stub, ecxv, a1, a2);
    fflush(stderr);
}
/* MSVC9 std::string: _Bx at +4, _Mysize at +0x14, _Myres at +0x18 (inline text
 * when _Myres < 16). */
void swf_ms(const char *tag, unsigned obj){
    if (!swfapi_on()) return;
    unsigned sz = 0, res = 0, ptr = 0;
    int ok = obj && mem_is_committed(obj) && mem_is_committed(obj + 0x1cu);
    if (ok){ sz = MR32(obj + 0x14); res = MR32(obj + 0x18); ptr = (res >= 16u) ? MR32(obj + 4) : (obj + 4); }
    fprintf(stderr, "[swfms] %s obj=%08x sz=%u res=%u ptr=%08x \"", tag, obj, sz, res, ptr);
    if (ok && sz < 400u && ptr && mem_is_committed(ptr))
        swf_putbytes(ptr, (int)(sz < 80u ? sz : 80u));
    fprintf(stderr, "\"\n");
    fflush(stderr);
}
void swf_ret(const char *name, unsigned v){
    if (!swfapi_on()) return;
    fprintf(stderr, "[swfret] %s -> %u (0x%08x)\n", name, v, v);
    if (name[0] == 'g' && name[3] == 'S') {   /* getSoldier* */
        unsigned bk = mem_is_committed(0x7064a2d0u) ? MR32(0x7064a2d0u) : 0u;
        unsigned inner = (bk && mem_is_committed(bk + 0xb0u)) ? MR32(bk + 0xb0u) : 0u;
        unsigned ivt = (inner && mem_is_committed(inner)) ? MR32(inner) : 0u;
        fprintf(stderr, "[swfbk] bk=%08x inner=%08x ivt=%08x slot24=%08x | [0x1004b7d0]=%u\n",
                bk, inner, ivt, ivt ? MR32(ivt + 0x24u) : 0u,
                mem_is_committed(0x1004b7d0u) ? MR32(0x1004b7d0u) : 0xdeadbeefu);
    }
    fflush(stderr);
}
void swf_sold(const char *name, unsigned ecxv, unsigned a1, unsigned a2){
    if (!swfapi_on()) return;
    fprintf(stderr, "[swfsold] %s ecx=%08x a1=%08x a2=%08x\n", name, ecxv, a1, a2);
    fflush(stderr);
    /* The soldier getters reach the exe through sub_70501154, which caches the
     * "Backend" service in 0x7064a2d0.  Dump that object and the slots the stubs
     * use (0x14 isLoggedInSoldier / 0x20,0x24 getSoldier* / 0x64 loginSoldier)
     * so the exe-side implementation can be named without guessing. */
    if ((name[0] == 'g' && name[3] == 'S') || name[0] == 'i') {
        unsigned bk = mem_is_committed(0x7064a2d0u) ? MR32(0x7064a2d0u) : 0u;
        unsigned vt = (bk && mem_is_committed(bk)) ? MR32(bk) : 0u;
        fprintf(stderr, "[swfbk] backend=%08x vt=%08x | 14=%08x 18=%08x 1c=%08x 20=%08x 24=%08x 64=%08x\n",
                bk, vt,
                vt ? MR32(vt + 0x14) : 0u, vt ? MR32(vt + 0x18) : 0u, vt ? MR32(vt + 0x1c) : 0u,
                vt ? MR32(vt + 0x20) : 0u, vt ? MR32(vt + 0x24) : 0u, vt ? MR32(vt + 0x64) : 0u);
        fflush(stderr);
    }
}
void swf_cstr(const char *tag, unsigned a){
    if (!swfapi_on()) return;
    fprintf(stderr, "[swfc] %s a=%08x \"", tag, a);
    if (a && mem_is_committed(a)) swf_putbytes(a, 80);
    fprintf(stderr, "\"\n");
    fflush(stderr);
}

/* (card t_09a57850) RDXLOOP: probe for the per-object render walk inside
 * RendDX9 sub_701bf22d (the CGLSRV=1 spin: 199k pager faults, presents stop).
 * Prints tag + up to 3 values per hit; RDXLOOP=<n> sets the line cap (default
 * 240).  Off unless RDXLOOP is set, so the gate binary can be a control. */
void bfh_rdx(unsigned tag, unsigned a, unsigned b, unsigned d){
    static int on = -1; static long n = 0, cap = 240;
    if (on < 0){ const char *e = getenv("RDXLOOP");
                 on = (e && *e) ? 1 : 0; if (e && *e) cap = atol(e); }
    if (!on || n >= cap) return;
    n++;
    fprintf(stderr, "[rdx] %03x %08x %08x %08x\n", tag, a, b, d);
    fflush(stderr);
}
