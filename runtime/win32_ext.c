/* Win32 layer - second round: registry, window, synchronization, threads */
#include <strings.h>
#include <math.h>
#include "cpu.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#ifndef __linux__
#include <sys/event.h>
#endif
#include <sched.h>
#include <unistd.h>
#ifndef __linux__
#include <sys/mount.h>
#else
#include <sys/vfs.h>
#endif
#include <stddef.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <errno.h>
/* card t_78954595: PME == PCRE (PCRegExp.dll wraps real_pcre).  8-bit units,
 * the width of every string this guest uses. */
#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>
/* win32.c: the guest's own command line (used by __getmainargs here). */
uint32_t win32_g_cmdline(void);
/* win32_ext.c had no GS() macro: the two uses below compiled into calls to an
 * UNDEFINED symbol named GS, and with -Wl,--unresolved-symbols=ignore-all the
 * link turned that into a call to a ZEROED .plt.sec slot -- SIGSEGV at
 * addr=(nil) the moment atof/strtod were reached (host rip inside .plt.sec,
 * `[fatal] host fault rip=...46ee00`).  Same shape as fileio.c's macro. */
#ifndef GS
#define GS(a) ((const char*)(g_mem + (uint32_t)(a)))
#endif

void dispatch_indirect(CPU*,uint32_t);
void mem_commit(uint32_t,uint32_t);
uint32_t win32_alloc(uint32_t n, int zero);
uint32_t res_find(uint32_t,uint32_t,int);
uint32_t res_data(uint32_t);
uint32_t res_size(uint32_t);

/* ---- object table (HANDLE -> kind/state) ---- */
#define H_BASE 0x00A00000u
typedef enum { OB_NONE=0, OB_EVENT, OB_MUTEX, OB_THREAD, OB_FILE, OB_KEY, OB_SEM } ObKind;
typedef struct {
    ObKind kind; int signaled; int manual;
    pthread_mutex_t mtx; pthread_cond_t cv;
    uint32_t guest_arg, guest_entry, tid;
    uint32_t owner_tid; int rec;      /* MUTEX: ownership + recursion */
    pthread_t th; int started; void *pending;
    char name[64];
    int refs;                         /* v12na: open handle count (DuplicateHandle) */
    int prim_ok;                      /* mtx/cv set up once (kept when the slot is reused) */
    /* OB_THREAD: how it ended (ExitThread argument or the entry's eax), and a
     * TerminateThread request it honours at its next import call */
    uint32_t exit_code; int ended; volatile int term_req;
    int closed;                       /* OB_THREAD: last handle closed while it still ran */
    uint32_t teb, stack_lo;           /* OB_THREAD: recycled when the thread ends */
    /* OB_THREAD: who started it (CreateThread's return address), its place in
     * the order threads ended, and how often an import looked its handle up
     * (waits, CloseHandle, GetExitCodeThread, DuplicateHandle, ...): obj_reclaim */
    uint32_t creator; uint64_t end_seq; uint32_t looked;
    uint32_t gen;                     /* handle generation (obj_reclaim); kept when the slot is reused */
} Obj;
/* v12na: 4096 (was 512).  The game never closes the handle of the thread it
 * starts for every race load, so one slot per load stays in use (measured:
 * +1 per load, heap-07); 512 would have run out after ~500 loads.  Since
 * then a full table takes such a thread's slot back (obj_reclaim). */
#define OBJ_MAX 4096
static Obj g_obj[OBJ_MAX];
static int g_obj_n = 1;
/* A handle is H_BASE + gen * OBJ_MAX + slot.  gen stays 0 until obj_reclaim
 * gives a slot to a new object: the reclaimed thread's handle then names
 * nothing (a late CloseHandle or wait on it is that of a closed handle and
 * cannot reach the slot's new object).  Handles stay below 0x00B00000. */
#define OBJ_GENS 256u
static int obj_slot(uint32_t h){                /* -1: not ours, or an older generation's */
    uint32_t d = h - H_BASE;                     /* below H_BASE wraps past the range */
    if (d >= OBJ_GENS * OBJ_MAX) return -1;
    uint32_t i = d % OBJ_MAX;
    return d / OBJ_MAX == g_obj[i].gen ? (int)i : -1;
}
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
typedef struct { uint64_t waits, sets; uint32_t waiter_tid, setter_tid; } WStat;
static WStat g_wstat[64];

/* ---- BIG GUEST LOCK ----------------------------------------------------
 * Only one thread runs guest code at a time.  That keeps the guest memory and
 * allocators shared by the lifted code safe, and keeps the instruction trace
 * consistent.  The lock is released only in blocking calls (Sleep/Wait*). */
#ifndef __wasm__
static pthread_mutex_t g_guest = PTHREAD_MUTEX_INITIALIZER;
#define gil_acquire(who) pthread_mutex_lock(&g_guest)
#define gil_acquire_frame(who) pthread_mutex_lock(&g_guest)
#define gil_keep_for_mutex() 0
#define gil_release()    pthread_mutex_unlock(&g_guest)
#endif
extern CPU *g_cur_cpu;
static _Thread_local CPU *tl_cpu = 0;
static _Thread_local void *tl_obj = 0;   /* this thread's object */
/* CPU state of every guest thread: so that on a hang the stack traces of ALL
 * of them can be dumped (a single thread's can be misleading). */
#define MAXCPUS 32
CPU *g_all_cpus[MAXCPUS];
uint32_t g_all_tids[MAXCPUS];
int g_all_n = 0;
/* Stall watchdog (watchdog.c): what each guest thread is doing right now. */
enum { TS_RUN = 0, TS_GIL, TS_WAIT, TS_WAITM, TS_CS, TS_SLEEP, TS_IDLE };
typedef struct { volatile int what; volatile uint32_t obj; volatile uint64_t since_us; } TState;
TState g_tstate[MAXCPUS];
static _Thread_local int tl_slot = -1;
static uint64_t gil_now_us(void);
static void ts_set(int what, uint32_t obj){
    if (tl_slot < 0) return;
    g_tstate[tl_slot].what = what; g_tstate[tl_slot].obj = obj; g_tstate[tl_slot].since_us = gil_now_us();
}
static void reg_cpu(CPU *c){
    for (int i=0;i<g_all_n;i++) if (g_all_cpus[i]==c){ tl_slot = i; return; }
    for (int i=0;i<g_all_n;i++) if (!g_all_cpus[i]){             /* a slot an ended thread left */
        g_all_cpus[i] = c; g_all_tids[i] = c->fs_base ? MR32(c->fs_base+0x24) : 0; tl_slot = i; return; }
    if (g_all_n < MAXCPUS){
        g_all_cpus[g_all_n] = c;
        g_all_tids[g_all_n] = c->fs_base ? MR32(c->fs_base+0x24) : 0;
        tl_slot = g_all_n;
        g_all_n++;
    }
}
/* A guest thread ends: its CPU lived on its host stack. */
static void unreg_cpu(CPU *c){
    for (int i=0;i<g_all_n;i++) if (g_all_cpus[i]==c){ g_all_cpus[i] = 0; g_all_tids[i] = 0; g_tstate[i].what = TS_RUN; }
    tl_slot = -1;
}
/* --- measuring how long the big lock (GIL) is HELD ---------------------
 * A guest thread does not release the GIL until it makes a Win32 call; a
 * long computation (e.g. decoding an audio stream) starves the other threads.
 * The audio writes ~50 ms of silence every 30 s -- this measures whether
 * that is the culprit.  GILLOG=<ms> reports every hold above the threshold. */
#ifdef __wasm__
#include "web/host_abi.h"
#endif
static uint64_t gil_now_us(void){
#ifdef __wasm__
    /* the page's monotonic clock without WASI's clock_time_get (its i64 argument
     * costs a BigInt per call into JS): this runs on every guest lock hand-off */
    return (uint64_t)(nfsu2_now_ms() * 1000.0);
#else
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec*1000000ull + (uint64_t)ts.tv_nsec/1000ull;
#endif
}
static _Thread_local uint64_t tl_gil_t0 = 0;
uint64_t g_gil_max_us = 0, g_gil_long = 0;
static int gil_thr_us(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("GILLOG"); v = (e && *e) ? atoi(e)*1000 : 0; }
    return v;
}
static void gil_took(void){ tl_gil_t0 = gil_now_us(); }
#ifdef __wasm__
static double gil_host_wait_ms(void);   /* of the current hold: file I/O round trips, sleeps */
#endif
static void gil_gave(void){
    if (!tl_gil_t0) return;
    uint64_t d = gil_now_us() - tl_gil_t0;
    tl_gil_t0 = 0;
    if (d > g_gil_max_us) g_gil_max_us = d;
    int thr = gil_thr_us();
    if (thr && d > (uint64_t)thr){
        g_gil_long++;
        static int shown = 0;
        if (shown < 80){ shown++;
            double audio_time(void);
#ifdef __wasm__
            fprintf(stderr, "  [GIL] t=%.3f s  lock held %.1f ms  guest eip=%08x tid %u (host waits %.1f ms)\n",
                    audio_time(), d/1000.0, tl_cpu ? tl_cpu->eip : 0u,
                    (tl_cpu && tl_cpu->fs_base) ? MR32(tl_cpu->fs_base + 0x24u) : 0u, gil_host_wait_ms());
#else
            fprintf(stderr, "  [GIL] t=%.3f s  lock held %.1f ms  guest eip=%08x\n",
                    audio_time(), d/1000.0, tl_cpu ? tl_cpu->eip : 0u);
#endif
        }
    }
}
#ifdef __wasm__
/* wasm: the guest lock is a FIFO ticket lock (web/ticketlock.h): browsers
 * schedule workers with no fairness promise, and an unordered futex mutex let
 * the main thread re-take the lock ahead of the DirectSound feeder, the
 * loader and the timer.  Every acquisition that had to queue is measured:
 * how long the thread waited (holder's time included) and the hand-off
 * latency (the previous owner's unlock to this thread running: the cost of
 * a wasm atomic wait/notify between two workers).  Reported at exit
 * (win32 report) and per [status] line. */
#include "web/ticketlock.h"
#include "web/host_abi.h"
static ticketlock g_gil = TICKETLOCK_INIT;
/* NFSU2_GIL=mutex (measurement only): the old unordered pthread mutex, with
 * the same statistics, to compare against the ticket lock */
static pthread_mutex_t g_gil_mx = PTHREAD_MUTEX_INITIALIZER;
static int g_gil_use_mx = -1;
typedef struct { uint32_t tid; uint64_t n, queued; double wait_ms, wait_max_ms, hand_ms, hand_max_ms;
                 uint32_t whist[24], hhist[24]; } GilStat;   /* hist: [2^k, 2^(k+1)) us, k=0 below 2 us */
static GilStat g_gs[64]; static int g_gs_n;
static GilStat g_gs_tot;                         /* all threads */
static GilStat g_gs_win;                         /* since the last [status] line */
static _Thread_local GilStat *tl_gs; static _Thread_local uint32_t tl_gs_tid = ~0u;
static double g_gil_rel_ms;                      /* last unlock (written by the owner) */
/* Busy time (there is no thread CPU clock in the browser): the time a thread
 * holds the guest lock, minus what it spent blocked in the host meanwhile
 * (file I/O round trips, sleeps; web/src/host/game-worker.ts).  Guest code
 * runs only under the lock, and every guest wait (pacer, Sleep, Wait*, the
 * present wait) releases it, so this is the guest thread's CPU time. */
static _Thread_local double tl_acq_ms, tl_acq_blk, tl_busy_ms; static _Thread_local int tl_holding;
static _Thread_local int tl_barged;              /* taken ahead of the queue (gil_acquire_frame) */
static double g_busy_all_ms;                     /* every guest thread (updated by the owner) */
static double held_busy(double now){ return (now - tl_acq_ms) - (nfsu2_blocked_ms() - tl_acq_blk); }
static double gil_host_wait_ms(void){ return tl_holding ? nfsu2_blocked_ms() - tl_acq_blk : 0.0; }
double win32_thread_busy_ms(void){ return tl_busy_ms + (tl_holding ? held_busy(nfsu2_now_ms()) : 0.0); }
double win32_busy_all_ms(void){ return g_busy_all_ms + (tl_holding ? held_busy(nfsu2_now_ms()) : 0.0); }
uint64_t g_gil_fair_yields;                      /* fair yields that handed the lock over */
static int gil_bucket(double ms){ double us = ms * 1000.0; int k = 0; while (us >= 2.0 && k < 23){ us *= 0.5; k++; } return k; }
static void gil_note(GilStat *s, double w, double h){
    if (!s) return;
    s->queued++; s->wait_ms += w; if (w > s->wait_max_ms) s->wait_max_ms = w; s->whist[gil_bucket(w)]++;
    s->hand_ms += h; if (h > s->hand_max_ms) s->hand_max_ms = h; s->hhist[gil_bucket(h)]++;
}
static GilStat *gil_stat_for(CPU *who){                /* GIL held */
    uint32_t tid = (who && who->fs_base) ? MR32(who->fs_base + 0x24u) : 0u;
    if (tl_gs && tl_gs_tid == tid) return tl_gs;
    GilStat *s = 0;
    for (int i = 0; i < g_gs_n; i++) if (g_gs[i].tid == tid){ s = &g_gs[i]; break; }
    if (!s && g_gs_n < 64){ s = &g_gs[g_gs_n++]; s->tid = tid; }
    tl_gs = s; tl_gs_tid = tid;
    return s;
}
static void gil_acquire(CPU *who){
    if (g_gil_use_mx < 0){ const char *e = getenv("NFSU2_GIL"); g_gil_use_mx = e && !strcmp(e, "mutex"); }
    if (g_gil_use_mx){
        double t0 = 0;
        int queued = pthread_mutex_trylock(&g_gil_mx) != 0;
        if (queued){ t0 = nfsu2_now_ms(); pthread_mutex_lock(&g_gil_mx); }
        double t1 = nfsu2_now_ms(), h = t1 - g_gil_rel_ms;
        GilStat *s = gil_stat_for(who); if (s) s->n++; g_gs_tot.n++; g_gs_win.n++;
        if (queued){ if (h < 0) h = 0; gil_note(s, t1 - t0, h); gil_note(&g_gs_tot, t1 - t0, h); gil_note(&g_gs_win, t1 - t0, h); }
        tl_acq_ms = t1; tl_acq_blk = nfsu2_blocked_ms(); tl_holding = 1;
        return;
    }
    uint32_t me = ticket_take(&g_gil);
    if (ticket_try(&g_gil, me)){
        GilStat *s = gil_stat_for(who); if (s) s->n++; g_gs_tot.n++; g_gs_win.n++;
        tl_acq_ms = nfsu2_now_ms(); tl_acq_blk = nfsu2_blocked_ms(); tl_holding = 1;
        return; }
    double t0 = nfsu2_now_ms();
    ticket_wait(&g_gil, me);
    double t1 = nfsu2_now_ms(), h = t1 - g_gil_rel_ms;
    if (h < 0) h = 0;
    GilStat *s = gil_stat_for(who); if (s) s->n++; g_gs_tot.n++; g_gs_win.n++;
    gil_note(s, t1 - t0, h); gil_note(&g_gs_tot, t1 - t0, h); gil_note(&g_gs_win, t1 - t0, h);
    tl_acq_ms = t1; tl_acq_blk = nfsu2_blocked_ms(); tl_holding = 1;
}
/* The frame pacer's thread at its slot boundary (guest_sleep_frame_ns): it
 * takes a free lock ahead of the queue (ticketlock.h ticket_barge), and while
 * another thread holds it, it polls instead of sleeping, as it was spinning
 * on the clock anyway.  Before, it queued behind the threads that came during
 * its sleep, and one of them still waking up kept the lock idle for up to
 * 4.6 ms: a missed 120 Hz slot, ~4 times in a 35 s race (Ryzen 5900X,
 * Chrome 155).  Once per frame only, so the others still have the whole
 * pacer sleep; a holder still busy after 20 ms (a loading screen's long
 * call) is queued for as before. */
uint64_t g_gil_frame_takes, g_gil_frame_queued;
static void gil_acquire_frame(CPU *who){
    if (g_gil_use_mx < 0){ const char *e = getenv("NFSU2_GIL"); g_gil_use_mx = e && !strcmp(e, "mutex"); }
    if (g_gil_use_mx){ gil_acquire(who); return; }
    g_gil_frame_takes++;
    if (ticket_barge(&g_gil, 1)){
        GilStat *s = gil_stat_for(who); if (s) s->n++; g_gs_tot.n++; g_gs_win.n++;
        tl_acq_ms = nfsu2_now_ms(); tl_acq_blk = nfsu2_blocked_ms(); tl_holding = 1; tl_barged = 1;
        return; }
    double t0 = nfsu2_now_ms(), t1 = t0;
    while (t1 - t0 < 20.0){
        if (ticket_barge(&g_gil, 256)){
            t1 = nfsu2_now_ms();
            double h = t1 - g_gil_rel_ms; if (h < 0) h = 0;
            GilStat *s = gil_stat_for(who); if (s) s->n++; g_gs_tot.n++; g_gs_win.n++;
            gil_note(s, t1 - t0, h); gil_note(&g_gs_tot, t1 - t0, h); gil_note(&g_gs_win, t1 - t0, h);
            tl_acq_ms = t1; tl_acq_blk = nfsu2_blocked_ms(); tl_holding = 1; tl_barged = 1;
            return; }
        t1 = nfsu2_now_ms();
    }
    g_gil_frame_queued++;
    gil_acquire(who);
}
/* WaitForSingleObject on a free mutex (win32_ext_call): keep the GIL instead
 * of handing it over, unless another thread queues for it and this one has
 * held it for 2 ms.  The game thread handed it over at every take of the
 * sound library's mutex (~119,000 times in a 50 s race), and each hand-over
 * to a waiting worker risks a late wake-up (ticketlock.h).  Taking every
 * free mutex outright cut the late frames of a race's warm drive from ~8 to
 * ~6 a run, but in a heavy free-roam scene (32 friends' cars, 13.5 ms of
 * game work a frame) the other threads then waited 4 to 10 times longer
 * (the loader 0.7 -> 8.7 ms on average, p99 33 -> 262 ms): the game thread
 * let go only at its pacer sleep.  The 2 ms bound keeps their waits near
 * what the old hand-overs gave.  NFSU2_GIL_KEEP_MS sets it (0: hand over at
 * every take, as before). */
static double g_gil_keep_ms = -1;
static int gil_keep_for_mutex(void){
    if (g_gil_keep_ms < 0){ const char *e = getenv("NFSU2_GIL_KEEP_MS"); g_gil_keep_ms = e && *e ? atof(e) : 2.0; }
    if (g_gil_use_mx || !(g_gil_keep_ms > 0) || !tl_holding) return 0;
    return !ticket_queued(&g_gil) || nfsu2_now_ms() - tl_acq_ms < g_gil_keep_ms;
}
static void gil_release(void){
    double now = nfsu2_now_ms();
    if (tl_holding){
        double b = held_busy(now);
        if (b > 0){ tl_busy_ms += b; g_busy_all_ms += b; }
        tl_holding = 0;
    }
    g_gil_rel_ms = now;
    if (g_gil_use_mx) pthread_mutex_unlock(&g_gil_mx);
    else if (tl_barged){ tl_barged = 0; ticket_barge_unlock(&g_gil); }
    else ticket_unlock(&g_gil);
}
static double gil_pct(const uint32_t *hist, uint64_t n, double p){   /* upper edge of the bucket, ms */
    uint64_t want = (uint64_t)(p * (double)n + 0.5), acc = 0;
    for (int k = 0; k < 24; k++){ acc += hist[k]; if (acc >= want && want) return (double)(2u << k) / 1000.0; }
    return 0;
}
static void gil_print(const char *what, const GilStat *s){
    fprintf(stderr, "  %-12s %9llu taken, %8llu queued (%4.1f%%): wait avg %.3f p50<%.3f p99<%.3f max %.2f ms;"
                    " hand-off avg %.3f p50<%.3f p99<%.3f max %.2f ms\n", what,
            (unsigned long long)s->n, (unsigned long long)s->queued, s->n ? 100.0 * (double)s->queued / (double)s->n : 0.0,
            s->queued ? s->wait_ms / (double)s->queued : 0.0, gil_pct(s->whist, s->queued, 0.5), gil_pct(s->whist, s->queued, 0.99),
            s->wait_max_ms, s->queued ? s->hand_ms / (double)s->queued : 0.0, gil_pct(s->hhist, s->queued, 0.5),
            gil_pct(s->hhist, s->queued, 0.99), s->hand_max_ms);
}
void win32_gil_report(void){
    /* the mutex cannot tell whether anyone took it: there every fair yield
     * released it (and every 32nd napped 50 us) */
    fprintf(stderr, "  guest lock (%s), queued acquisitions; %llu fair yields %s; %llu frame-boundary takes, %llu queued after 20 ms:\n",
            g_gil_use_mx > 0 ? "pthread mutex, NFSU2_GIL=mutex" : "FIFO ticket lock", (unsigned long long)g_gil_fair_yields,
            g_gil_use_mx > 0 ? "released it" : "handed it over",
            (unsigned long long)g_gil_frame_takes, (unsigned long long)g_gil_frame_queued);
    gil_print("all", &g_gs_tot);
    for (int i = 0; i < g_gs_n; i++){ char nm[32]; snprintf(nm, sizeof nm, "tid %u", g_gs[i].tid); gil_print(nm, &g_gs[i]); }
}
/* [status] (autotest.c): the guest lock since the last status line, and the
 * worst wait of any one thread in that window */
int win32_gil_status(char *buf, size_t n){
    GilStat *w = &g_gs_win;
    int k = snprintf(buf, n, " gil=%llu/%llu wait<%.2f/%.2fms hand<%.3f/%.2fms",
                     (unsigned long long)w->queued, (unsigned long long)w->n, gil_pct(w->whist, w->queued, 0.99), w->wait_max_ms,
                     gil_pct(w->hhist, w->queued, 0.99), w->hand_max_ms);
    memset(w, 0, sizeof *w);
    return k;
}
#endif
void guest_lock(CPU *c){ ts_set(TS_GIL, 0); gil_acquire(c); tl_cpu=c; g_cur_cpu=c; reg_cpu(c); gil_took(); ts_set(TS_RUN, 0); }
void guest_unlock(void){ ts_set(TS_IDLE, 0); gil_gave(); gil_release(); }
/* Exit path (boot.c): take the lock for good, so no guest thread can start
 * another file or registry write while the process goes down.  A helper
 * thread queues on the mutex (a trylock loop would never win against the
 * guest, which re-locks right after each yield) and then keeps it; returns
 * 0 if that did not happen within max_ms (a guest thread stuck in a call). */
static pthread_mutex_t g_frz_mx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  g_frz_cv = PTHREAD_COND_INITIALIZER;
static int g_frozen = 0;
static void *freeze_main(void *unused){
    (void)unused;
    gil_acquire(NULL);
    pthread_mutex_lock(&g_frz_mx); g_frozen = 1; pthread_cond_broadcast(&g_frz_cv);
    pthread_mutex_unlock(&g_frz_mx);
    for (;;) pause();
    return 0;
}
int win32_freeze_guest(int max_ms){
    pthread_t th;
    if (pthread_create(&th, 0, freeze_main, 0) != 0) return 0;
    pthread_detach(th);
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += max_ms / 1000; ts.tv_nsec += (long)(max_ms % 1000) * 1000000L;
    if (ts.tv_nsec >= 1000000000L){ ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
    pthread_mutex_lock(&g_frz_mx);
    while (!g_frozen && pthread_cond_timedwait(&g_frz_cv, &g_frz_mx, &ts) == 0) {}
    int ok = g_frozen;
    pthread_mutex_unlock(&g_frz_mx);
    return ok;
}
static void guest_yield_begin(void){ gil_gave(); gil_release(); }
static void guest_yield_end(void){
    ts_set(TS_GIL, 0);
    gil_acquire(tl_cpu); g_cur_cpu = tl_cpu; gil_took();
    ts_set(TS_RUN, 0);
}
static void guest_yield_end_frame(void){         /* the frame pacer's: gil_acquire_frame */
    ts_set(TS_GIL, 0);
    gil_acquire_frame(tl_cpu); g_cur_cpu = tl_cpu; gil_took();
    ts_set(TS_RUN, 0);
}
/* Host-side blocking waits inside an HLE call (metal_present) */
void guest_wait_begin(void){ ts_set(TS_IDLE, 0); guest_yield_begin(); }   /* watchdog: host side */
void guest_wait_end(void){ guest_yield_end(); }
/* Sleep with the big lock released (win32.c: the game's frame wait loop). */
uint64_t g_sleep_late_ns, g_sleep_gil_ns, g_sleep_n;    /* diagnostics: sleep lateness / lock wait */
#ifdef __wasm__
/* wasm: nanosleep is the worker's Atomics.wait with a timeout, which wakes on
 * the OS timer.  On Windows that timer ticks every 1 ms or every 15.6 ms,
 * depending on what else the browser is doing (Chrome 155, 2026-10-19: a
 * 1 ms wait took 15.5 ms at the median, a few came back after ~1 ms), and
 * every oversleep of the frame pacer cost a 120 Hz slot: a race ran at
 * 94 fps where the game thread's work alone allows 119.  So the wait ends a
 * margin before the deadline, the margin is waited in shorter waits as far
 * as the timer allows, and the rest is spun on the clock, with the guest
 * lock still released.  The margin is learned from the waits: it jumps to a
 * late wake-up and comes down slowly.  No spin while the page does not draw
 * (a hidden tab): nobody sees the frames then.
 *
 * Whether a wait can be tried at all comes from a probe thread, not from
 * the pacer's own waits.  Before, with the 15.6 ms timer the pacer spun its
 * whole sleep until its margin had come down below the sleep, every 1.5 to
 * 5 s, and the wait it then tried mostly overslept by up to 15 ms: one or two
 * slots lost, a hitch every few seconds.  The probe waits 1 ms right after a
 * wake-up, every ~10 ms, and keeps the lateness: up at once to a late one,
 * down in about a second to the fine timer's.  The pacer's margin is never
 * below what that lateness needs, so on the coarse timer it does not try.
 * The timer is the process's, so the probe's waits stand for the pacer's.
 * Without a probe (no thread to be had) the margin alone decides, as before. */
int hfr_display_live(void);              /* framerate.c */
static _Atomic int g_probe_late_us = -1;                    /* the probe's lateness, -1 = no probe (yet) */
static uint64_t g_probe_n, g_probe_coarse;                  /* diagnostics: probes, those > 4 ms late */
static uint64_t g_ps_n, g_ps_waits, g_ps_over;              /* pacer sleeps, waits tried, waits past the deadline */
static double g_ps_over_max;
/* diagnostics: ms spun on the clock (total, and since the last [status] line with its sleeps), and how late the
 * waits woke: < 0.25, 0.5, 1, 2, 4, 8 ms and later */
static double g_ps_spin_ms, g_ps_spin_win_ms, g_ps_margin; static uint64_t g_ps_win_n;
static uint64_t g_ps_halves, g_ps_hover; static double g_ps_hover_max;   /* the margin's waits, those past the deadline */
static uint64_t g_ps_late_h[7];
int pacer_spin_status(char *buf, size_t n){
    int k = g_ps_win_n ? snprintf(buf, n, " spin=%.2fms/f", g_ps_spin_win_ms / (double)g_ps_win_n) : 0;
    g_ps_spin_win_ms = 0; g_ps_win_n = 0;
    return k;
}
static void *timer_probe_main(void *unused){
    (void)unused;
    double est = -1.0;
    int run = 0, logged = 0;                                /* probes in a row > 4 ms late */
    for (;;){
        struct timespec one = { 0, 1000000L }, rest = { 0, 9000000L };
        double t0 = nfsu2_now_ms();
        nanosleep(&one, 0);
        double late = nfsu2_now_ms() - t0 - 1.0;
        if (late < 0.0) late = 0.0;
        est = est < 0.0 || late > est ? late : est + (late - est) * 0.03;
        atomic_store(&g_probe_late_us, (int)(est * 1000.0));
        g_probe_n++;
        if (!(late > 4.0)) run = 0;
        else {
            g_probe_coarse++;
            if (++run == 10 && !logged){                    /* once: a coarse timer, not a blip */
                logged = 1;
                fprintf(stderr, "[timer] 1 ms waits take %.1f ms: the frame pacer spins its sleeps while the browser's timer is this coarse\n",
                        late + 1.0);
            }
        }
        if (!hfr_display_live()) rest.tv_nsec = 250000000L;
        nanosleep(&rest, 0);
    }
    return 0;
}
static void timer_probe_start(void){
    pthread_t th;
    if (pthread_create(&th, 0, timer_probe_main, 0) == 0) pthread_detach(th);
}
/* exit report (main_web.c), under the frame-rate section */
void pacer_sleep_report(void){
    if (!g_ps_n) return;
    int pl = atomic_load(&g_probe_late_us);
    fprintf(stderr, "  pacer sleeps: %llu, an OS wait tried in %llu (%.1f %%), %llu of them woke past the deadline (worst %.2f ms)\n",
            (unsigned long long)g_ps_n, (unsigned long long)g_ps_waits, 100.0 * g_ps_waits / g_ps_n,
            (unsigned long long)g_ps_over, g_ps_over_max);
    if (pl >= 0)
        fprintf(stderr, "  timer probe: %llu waits of 1 ms, %.1f %% more than 4 ms late, lateness now %.2f ms\n",
                (unsigned long long)g_probe_n, g_probe_n ? 100.0 * g_probe_coarse / g_probe_n : 0.0, pl / 1000.0);
    else fprintf(stderr, "  timer probe: none (no thread)\n");
    uint64_t lw = 0; for (int i = 0; i < 7; i++) lw += g_ps_late_h[i];
    double q = lw ? 100.0 / (double)lw : 0.0;
    fprintf(stderr, "  pacer spin: %.2f ms per sleep, margin now %.2f ms; its waits woke late by < 0.25 ms %.1f %%, < 0.5 %.1f %%, "
            "< 1 %.1f %%, < 2 %.1f %%, < 4 %.1f %%, < 8 %.1f %%, more %.1f %%\n", g_ps_spin_ms / (double)g_ps_n, g_ps_margin,
            g_ps_late_h[0] * q, g_ps_late_h[1] * q, g_ps_late_h[2] * q, g_ps_late_h[3] * q, g_ps_late_h[4] * q, g_ps_late_h[5] * q,
            g_ps_late_h[6] * q);
    if (g_ps_halves)
        fprintf(stderr, "  pacer margin waits: %.2f per sleep, %llu woke past the deadline (worst %.2f ms)\n",
                (double)g_ps_halves / (double)g_ps_n, (unsigned long long)g_ps_hover, g_ps_hover_max);
}
static void ps_late(double ms){
    int i = ms < 0.25 ? 0 : ms < 0.5 ? 1 : ms < 1.0 ? 2 : ms < 2.0 ? 3 : ms < 4.0 ? 4 : ms < 8.0 ? 5 : 6;
    g_ps_late_h[i]++;
}
static void sleep_precise_ns(int64_t ns){
    static _Thread_local double margin = 2.0;               /* ms */
    static pthread_once_t probe_once = PTHREAD_ONCE_INIT;
    /* NFSU2_PACE_SPIN=0 (benchmarks): no spin, so the game thread's
     * instruction count is its work alone (web/tools/bench.mjs) */
    static int spin = -1;
    if (spin < 0){ const char *e = getenv("NFSU2_PACE_SPIN"); spin = !(e && *e == '0'); }
    if (!spin || !hfr_display_live()){
        struct timespec ts = { (time_t)(ns / 1000000000LL), (long)(ns % 1000000000LL) };
        double t0 = nfsu2_now_ms();
        nanosleep(&ts, 0);
        if (spin || !hfr_display_live()) return;            /* a hidden page: not counted */
        g_ps_n++; g_ps_win_n++; g_ps_waits++; ps_late(nfsu2_now_ms() - t0 - (double)ns / 1e6);
        return;
    }
    pthread_once(&probe_once, timer_probe_start);
    int pl = atomic_load(&g_probe_late_us);
    double need = pl < 0 ? 0.0 : pl / 1000.0 * 1.25 + 0.25;   /* what the probe's lateness needs */
    double t0 = nfsu2_now_ms(), until = t0 + (double)ns / 1e6, coarse = until - (margin > need ? margin : need) - t0;
    g_ps_n++; g_ps_win_n++;
    if (coarse >= 0.25){
        int64_t cns = (int64_t)(coarse * 1e6);
        struct timespec ts = { (time_t)(cns / 1000000000LL), (long)(cns % 1000000000LL) };
        nanosleep(&ts, 0);
        double t1 = nfsu2_now_ms(), want = (t1 - (t0 + coarse)) * 1.25 + 0.25;
        margin = want > margin ? want : margin - (margin - want) * 0.02;
        g_ps_waits++; ps_late(t1 - (t0 + coarse));
        if (t1 > until){ g_ps_over++; if (t1 - until > g_ps_over_max) g_ps_over_max = t1 - until; }
    } else margin *= 0.997;                                  /* no wait made */
    if (margin < 0.5) margin = 0.5;
    if (margin > 20.0) margin = 20.0;
    g_ps_margin = margin;
    /* The margin is mostly waited too, in waits of half what is left: a wait wakes late by a share of its
     * length (WebKit, Safari and every iPhone browser: a 10 ms wait 1-4 ms, a 1 ms wait 0.3 ms), so the
     * halves end close to the deadline, the last wait (as short as the probe's) ends what the probe's
     * lateness needs before it, and only that is spun.  Spinning the whole margin there was 2.7 ms a frame
     * at 60 fps, 0.7 ms with these waits, and the web content process took a quarter less CPU in free roam
     * with no more missed slots (Playwright WebKit, M4 Pro, 2026-10-24; a player's iPhone log has the
     * same 0.3 ms for the probe's 1 ms waits).  No such wait
     * is shorter than 0.25 ms or ends later than the probe's lateness allows, so a coarse timer (probe
     * lateness at the timer's tick) never tries one. */
    static int halve = -1;
    if (halve < 0){ const char *e = getenv("NFSU2_PACE_HALVE"); halve = !(e && *e == '0'); }
    double hneed = need > 0.4 ? need : 0.4;
    for (double rem; halve && pl >= 0 && (rem = until - nfsu2_now_ms()) >= hneed + 0.25;){
        int64_t hns = (int64_t)((rem >= 2.0 * hneed ? rem * 0.5 : rem - hneed) * 1e6);
        struct timespec ts = { (time_t)(hns / 1000000000LL), (long)(hns % 1000000000LL) };
        nanosleep(&ts, 0);
        g_ps_halves++;
        double t2 = nfsu2_now_ms();
        if (t2 > until){ g_ps_hover++; if (t2 - until > g_ps_hover_max) g_ps_hover_max = t2 - until; break; }
    }
    double s0 = nfsu2_now_ms(), s1 = s0;
    while (s1 < until) s1 = nfsu2_now_ms();
    g_ps_spin_ms += s1 - s0; g_ps_spin_win_ms += s1 - s0;
}
#elif defined(__linux__)
static void sleep_precise_ns(int64_t ns){
    struct timespec ts = { (time_t)(ns / 1000000000LL), (long)(ns % 1000000000LL) };
    nanosleep(&ts, 0);
}
#else
/* On macOS nanosleep wakes up with the timer coalescing slack: in the game a
 * 3 ms request is 447 us late on average (separate measurement: median
 * ~770 us, QoS makes no difference).  A kevent timer with NOTE_CRITICAL is
 * not coalesced: median ~45 us. */
static void sleep_precise_ns(int64_t ns){
    static _Thread_local int kq = -1;
    if (kq < 0) kq = kqueue();
    if (kq >= 0){
        struct kevent ev, out;
        EV_SET(&ev, 1, EVFILT_TIMER, EV_ADD | EV_ONESHOT, NOTE_NSECONDS | NOTE_CRITICAL, ns, 0);
        if (kevent(kq, &ev, 1, &out, 1, NULL) == 1) return;
    }
    struct timespec ts = { (time_t)(ns / 1000000000LL), (long)(ns % 1000000000LL) };
    nanosleep(&ts, 0);
}
#endif
static void sleep_released(int64_t ns, int frame){
    struct timespec a, b, d;
    guest_yield_begin();
    clock_gettime(CLOCK_MONOTONIC, &a); sleep_precise_ns(ns); clock_gettime(CLOCK_MONOTONIC, &b);
    if (frame) guest_yield_end_frame(); else guest_yield_end();
    clock_gettime(CLOCK_MONOTONIC, &d);
    int64_t sl = (int64_t)(b.tv_sec - a.tv_sec) * 1000000000LL + (b.tv_nsec - a.tv_nsec) - ns;
    int64_t gl = (int64_t)(d.tv_sec - b.tv_sec) * 1000000000LL + (d.tv_nsec - b.tv_nsec);
    g_sleep_late_ns += sl > 0 ? (uint64_t)sl : 0; g_sleep_gil_ns += (uint64_t)gl; g_sleep_n++;
}
void guest_sleep_ns(int64_t ns){ sleep_released(ns, 0); }
/* The frame pacer's sleep to its slot boundary (framerate.c): the guest lock
 * is taken back ahead of the queue (gil_acquire_frame). */
void guest_sleep_frame_ns(int64_t ns){ sleep_released(ns, 1); }

/* --- frame rate lock (60 Hz) ---------------------------------------
 * The virtual clock advances EXACTLY 16.667 ms per frame, so the game's
 * speed = (real fps / 60).  At 117 fps from the emulator the game ran at
 * 195% speed.  Locking the frame to 60 Hz makes the speed independent of
 * the FPS.  The big lock is RELEASED while sleeping, or the worker threads
 * stall. */
/* TIMELOG=1: the virtual/real time ratio and frame count once a second.
 * To measure the "the game speeds up needlessly in cut scenes" complaint --
 * a ratio above 1.0 means the game really is running fast. */
static void timelog_tick(void){
    static int on = -1;
    if (on < 0){ const char *e = getenv("TIMELOG"); on = (e && *e && *e != '0'); }
    if (!on) return;
    uint64_t host_us(void);
    static uint64_t lr = 0, lv = 0; static long lf = 0;
    long metal_frames(void);
    uint64_t r = gil_now_us(), v = host_us();
    long f = metal_frames();
    if (!lr){ lr = r; lv = v; lf = f; return; }
    if (r - lr < 1000000ull) return;
    fprintf(stderr, "  [time] real %.2f s, virtual %.2f s, ratio %.3f, %ld frames (%.1f fps)\n",
            (r-lr)/1e6, (v-lv)/1e6, (double)(v-lv)/(double)(r-lr),
            f-lf, (f-lf)*1e6/(double)(r-lr));
    lr = r; lv = v; lf = f;
}

void frame_pace(void){
    timelog_tick();
    /* DEFAULT: NO BRAKE.  The 60 Hz rationale above NO LONGER HOLDS --
     * since the virtual clock moved to VCLOCK=real the game speed is
     * independent of the real fps (measured: virtual/real = 0.999 at both
     * 63.7 and 99 fps).  With the brake on, 61% of a race frame was
     * nanosleep; with it off the race went 63.7 -> 79.4 fps, the menus
     * 120 fps (the display refresh limit).  PACE60=1 restores the old
     * behaviour.  Vsync already cuts off runaway fps; the virtual clock's
     * per-frame step has a 4 ms (250 fps) floor. */
    static int off = -1;
    if (off < 0){ const char *e = getenv("PACE60");
                  int hfr_mode_off(void);
                  off = !(e && *e && *e != '0');
                  /* framerate.c paces every frame unless NFSU2_FPS=off: no second limiter */
                  if (!off && !hfr_mode_off()){
                      fprintf(stderr, "PACE60 ignored: the frame pacer is active (NFSU2_FPS=off restores the old timing)\n");
                      off = 1; } }
    if (off) return;
    static uint64_t deadline = 0;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    uint64_t now = (uint64_t)ts.tv_sec*1000000ull + (uint64_t)ts.tv_nsec/1000ull;
    if (!deadline || now > deadline + 200000ull) deadline = now;   /* far behind: reset */
    deadline += 16667ull;
    if (now < deadline){
        uint64_t d = deadline - now;
        struct timespec sl = { (time_t)(d/1000000ull), (long)((d%1000000ull)*1000ull) };
        guest_yield_begin();
        nanosleep(&sl, 0);
        guest_yield_end();
    }
}

/* Fair GIL: guest code can also spin on non-blocking Win32 calls
 * (e.g. a wait loop spinning on EnterCriticalSection).  We periodically
 * release the lock and give the other guest threads a turn.           */
/* ---- REAL critical sections ------------------------------------------
 * EnterCriticalSection/LeaveCriticalSection used to be no-op stubs.  The
 * single big lock (GIL) covered for them most of the time BUT
 * guest_fair_yield releases the GIL every 1024 Win32 calls: a thread could
 * lose the lock while INSIDE a critical section and another thread could
 * enter the same section.  That silently corrupts the game's loader/audio/
 * video queues.
 *
 * The GIL MUST BE RELEASED while waiting for the lock, or it deadlocks.  */
#define MAXCS 512
static struct { uint32_t key; pthread_mutex_t m; int used; uint32_t owner; int depth; } g_cs[MAXCS];
static int g_cs_used = 0;
/* watchdog.c: critical sections held right now */
int win32_cs_held(uint32_t *key, uint32_t *owner, int *depth, int max){
    int n = 0;
    for (int i = 0; i < MAXCS && n < max; i++)
        if (g_cs[i].used && g_cs[i].owner){ key[n] = g_cs[i].key; owner[n] = g_cs[i].owner; depth[n] = g_cs[i].depth; n++; }
    return n;
}
int win32_cs_count(void){ return g_cs_used; }
static pthread_mutex_t g_cs_tab = PTHREAD_MUTEX_INITIALIZER;
static _Thread_local int tl_cs_depth = 0;
uint64_t g_cs_enter = 0, g_cs_contended = 0;

static int cs_disabled(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("NOCS"); v = (e && *e && *e != '0') ? 1 : 0; }
    return v;
}
static pthread_mutex_t *cs_for(uint32_t key){
    if (cs_disabled()) return 0;          /* old behaviour: no-op stub */
    pthread_mutex_lock(&g_cs_tab);
    unsigned h = (key >> 2) % MAXCS;
    for (unsigned i = 0; i < MAXCS; i++){
        unsigned j = (h + i) % MAXCS;
        if (g_cs[j].used && g_cs[j].key == key){
            pthread_mutex_unlock(&g_cs_tab); return &g_cs[j].m;
        }
        if (!g_cs[j].used){
            pthread_mutexattr_t a;
            pthread_mutexattr_init(&a);
            pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
            pthread_mutex_init(&g_cs[j].m, &a);
            pthread_mutexattr_destroy(&a);
            g_cs[j].key = key; g_cs[j].used = 1; g_cs_used++;
            pthread_mutex_unlock(&g_cs_tab); return &g_cs[j].m;
        }
    }
    pthread_mutex_unlock(&g_cs_tab);
    return 0;                      /* table full: fall back to the old behaviour */
}

/* Owner/recursion of a section (watchdog report); only its owner changes them. */
static void cs_owned(pthread_mutex_t *m, uint32_t tid, int d){
    size_t i = (size_t)(((char *)m - (char *)&g_cs[0].m) / (ptrdiff_t)sizeof g_cs[0]);
    if (i >= MAXCS) return;
    g_cs[i].depth += d;
    g_cs[i].owner = g_cs[i].depth > 0 ? (tid ? tid : g_cs[i].owner) : 0u;
}

/* ============================================================================
 * card t_8c35fc50 -- a carga do nivel pos-join nao devolve: quem come o frame?
 *
 * Medido no card anterior (t_283f7bbd): Game::loadLevel(0x4e8f5f) pos-join
 * entra, LevelManager::startLevel devolve al=1, a carga roda object .con por
 * object .con ... e o laco de frame PARA (presents 643/703/1022) sem crash.  A
 * hipotese do card e' que a carga segura o GIL do guest e a tela de loading do
 * SwiffPlayer (que precisa do laco) nunca recebe o frame.
 *
 * O que este instrumento mede, sem supor:
 *   LOADCTL=<every>:<us>:<dump_ms>   (default 256:400:1500; LOADCTL=1 usa isso)
 *     - ENTER/EXIT em volta do corpo liftado de Game::loadLevel (wrapper em
 *       bfh_easyweb.c) com tid, eip, presents e o tempo total;
 *     - a cada <every> chamadas INDIRETAS feitas de dentro da carga (hook em
 *       dispatch_indirect), o GIL e' DEVOLVIDO por <us> microssegundos -- o
 *       mesmo padrao do AUTOHOST=2/3 (guest_unlock + nanosleep + guest_lock),
 *       e NUNCA dentro de critical section (tl_cs_depth != 0) nem quando a
 *       thread da carga nao e' a dona do GIL;
 *     - a cada <dump_ms>, um retrato: presents, eip/esp da carga, eip/esp do
 *       CPU do laco de frame, GIL com fila ou nao, critical sections presas e
 *       a pilha guest da CARGA (quem esta' no lugar do frame).
 *   CSWAIT=<ms>  -- toda espera de EnterCriticalSection que passe do limite
 *       imprime a chave, o dono e a pilha guest de quem espera (nomeia um
 *       deadlock por critical section, que yield de GIL nenhum resolve).
 * ==========================================================================*/
extern unsigned long com_present_total(void);
void guest_backtrace(CPU*, int);
static uint32_t cur_tid(CPU *c);
static volatile int g_load_depth = 0;
static volatile CPU *g_load_cpu = 0;
static int g_lc_on = -1;
static uint32_t g_lc_every = 256u, g_lc_us = 400u, g_lc_dump_ms = 1500u;
static long g_lc_yields = 0, g_lc_calls = 0, g_lc_dumps = 0;
static uint64_t g_lc_t0 = 0, g_lc_last = 0, g_lc_last_dump = 0;
static uint64_t lc_now_ms(void){
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ull + (uint64_t)ts.tv_nsec / 1000000ull;
}
static void loadctl_init(void){
    const char *v = getenv("LOADCTL");
    g_lc_on = (v && *v && *v != '0') ? 1 : 0;
    if (!g_lc_on) return;
    if (strchr(v, ':')){
        unsigned a = 0, b = 0, d = 0;
        if (sscanf(v, "%u:%u:%u", &a, &b, &d) >= 1 && a) g_lc_every = a;
        if (b) g_lc_us = b;
        if (d) g_lc_dump_ms = d;
    }
    fprintf(stderr, "[loadctl] on: cede o GIL a cada %u chamadas indiretas por %u us;"
                    " retrato a cada %u ms\n", g_lc_every, g_lc_us, g_lc_dump_ms);
    fflush(stderr);
}
/* chamado pelo wrapper de Game::loadLevel (bfh_easyweb.c) */
void win32_load_enter(CPU *c){
    if (g_lc_on < 0) loadctl_init();
    if (!g_lc_on) return;
    g_load_depth++;
    g_load_cpu = c;
    if (g_load_depth == 1){
        g_lc_t0 = g_lc_last_dump = lc_now_ms(); g_lc_yields = 0; g_lc_calls = 0; g_lc_dumps = 0;
        fprintf(stderr, "[loadctl] ENTER tid=%u eip=0x%08x esp=0x%08x presents=%lu"
                        " (a carga comeca; o laco de frame so' roda se o GIL for cedido)\n",
                (unsigned)cur_tid(c), c->eip, c->esp, com_present_total());
        fflush(stderr);
    }
}
void win32_load_exit(CPU *c){
    if (g_lc_on <= 0) return;
    if (g_load_depth > 0) g_load_depth--;
    if (g_load_depth == 0){
        fprintf(stderr, "[loadctl] EXIT em %.1fs: eax=0x%08x, %ld cedidas de GIL em %ld chamadas"
                        " indiretas, presents=%lu -> a carga RETORNOU\n",
                (double)(lc_now_ms() - g_lc_t0) / 1000.0, c->eax, g_lc_yields, g_lc_calls,
                com_present_total());
        fflush(stderr);
        g_load_cpu = 0;
    }
}
/* chamado de dispatch_indirect (dispatch.c) para TODA chamada indireta */
void win32_load_yield(CPU *c){
    if (__builtin_expect(g_lc_on <= 0 || g_load_depth <= 0, 1)) return;
    if (c != g_load_cpu) return;
    g_lc_calls++;
    if ((g_lc_calls % (long)g_lc_every) == 0 && tl_cs_depth == 0 && (tl_cpu == 0 || c == tl_cpu)){
        guest_unlock();
        { struct timespec t = { 0, (long)g_lc_us * 1000L }; nanosleep(&t, 0); }
        guest_lock(c);
        g_lc_yields++;
    }
    uint64_t now = lc_now_ms();
    /* (card t_5e62cfe8) LOADCLK=1: o relogio VIRTUAL do guest (QPC/GetTickCount)
     * so' avanca em Present -- e durante a carga pos-join NAO ha Present (a
     * thread do frame E' a da carga).  Medido: presents congelado em 703 e a
     * carga presa dentro do movie do SwiffPlayer (ActionScript), que roda
     * timers/intervalos sobre esse relogio.  Aqui o relogio anda tambem durante
     * a carga, no ritmo real, como se houvesse frames.  Default OFF. */
    { static int clk = -1; static uint64_t last;
      if (clk < 0){ const char *e = getenv("LOADCLK"); clk = (e && *e && *e != '0') ? 1 : 0; }
      if (clk && now - last >= 10){ last = now; { void vclock_tick(void); vclock_tick(); } } }
    if (now - g_lc_last_dump < g_lc_dump_ms) return;
    g_lc_last_dump = now;
    if (g_lc_dumps++ >= 90) return;
    { extern CPU *bfh_cpu_ptr(void);
      CPU *fr = bfh_cpu_ptr();
      uint32_t key[8], owner[8]; int dep[8];
      int ncs = win32_cs_held(key, owner, dep, 8);
      fprintf(stderr, "[loadctl] t=%.1fs NA CARGA eip=0x%08x esp=0x%08x tid=%u cs=%d"
                      " | presentes=%lu | frame eip=0x%08x esp=0x%08x tid=%u"
                      " | cs_presas=%d",
              (double)(now - g_lc_t0) / 1000.0, c->eip, c->esp, (unsigned)cur_tid(c), tl_cs_depth,
              com_present_total(), fr ? fr->eip : 0u, fr ? fr->esp : 0u,
              fr ? (unsigned)cur_tid(fr) : 0u, ncs);
      for (int i = 0; i < ncs && i < 4; i++)
          fprintf(stderr, " [cs%08x dono=%u d=%d]", key[i], owner[i], dep[i]);
      fprintf(stderr, "\n");
      if (g_lc_dumps <= 12 || (g_lc_dumps % 10) == 0){
          fprintf(stderr, "[loadctl]   pilha guest da CARGA:\n");
          guest_backtrace(c, 20);
          if (fr && (fr->eip < 0x00100000u || fr->eip > 0xd20000u))
              fprintf(stderr, "[loadctl]   AVISO: eip do frame fora do .text (0x%08x)\n", fr->eip);
      }
      fflush(stderr); }
}
/* ---- BACKSTOP de GIL (card t_8c35fc50) -----------------------------------
 * guest_fair_yield() so' roda em win32_call(): um laco de guest SEM nenhuma
 * chamada Win32 segura o GIL para sempre.  Medido neste card com gdb no
 * congelamento pos-join (2 rodadas): a thread que esta' com o GIL e' a do
 * NetClient (entry 0x0082c2b9), girando em sub_0082c2b9/patch_at sem import
 * nenhum, e a thread da carga fica parada em guest_lock (LC2: eip do frame em
 * 3 amostras = patch_at+0x2b / +0x69, a thread do load sem o lock).
 * Aqui a cessao de GIL passa a ser periodica em QUALQUER chamada indireta:
 * GILYIELD=<n> (default 16384; GILYIELD=0 desliga).  Nunca dentro de critical
 * section (o GIL mantem a exclusao mutua dos `no-op` CS). */
static int g_gy_on = -1; static uint32_t g_gy_every = 16384u;
static long g_gy_n = 0;
static _Thread_local int tl_noyield;
void guest_yield_backstop(CPU *c){
    static _Thread_local uint32_t n = 0;
    if (__builtin_expect(g_gy_on == 0, 1)) return;
    if (g_gy_on < 0){
        const char *e = getenv("GILYIELD");
        /* OPT-IN: sem knob o backstop NAO roda (nao muda o baseline dos outros
         * workers deste tree).  GILYIELD=1 usa 16384; GILYIELD=<n> define n. */
        g_gy_on = (e && *e && *e != '0') ? 1 : 0;
        if (e && *e && *e != '0' && *e != '1'){ uint32_t v = (uint32_t)strtoul(e, 0, 10); if (v) g_gy_every = v; }
        fprintf(stderr, "[gyield] backstop de GIL a cada %u chamadas indiretas%s\n",
                g_gy_every, g_gy_on ? "" : " (DESLIGADO)");
        fflush(stderr);
    }
    if (!g_gy_on) return;
    if (tl_cs_depth || tl_noyield) return;
    if ((g_gy_every & (g_gy_every - 1u)) == 0u){
        if ((++n & (g_gy_every - 1u)) != 0u) return;
    } else {
        if ((++n % g_gy_every) != 0u) return;
    }
    g_gy_n++;
    guest_unlock();
    sched_yield();
    guest_lock(c ? c : tl_cpu);
}
uint32_t call_guest(CPU *c, uint32_t fn, int nargs, const uint32_t *args);
static uint32_t g_wndproc = 0;
static uint32_t g_hwnd    = 0x00B00001u;
/* card t_cd63d679: registered window classes (name -> wndproc), so the window
 * the game actually creates gets ITS procedure, not the last one registered. */
static struct { char name[64]; uint32_t proc; } g_wcls[8];
static int g_nwcls = 0;
/* window longs kept for real (GWLP_USERDATA carries the object pointer the
 * front end's window proc needs; GWLP_WNDPROC carries a subclass) */
static uint32_t g_wlong_user = 0, g_wlong_proc = 0, g_wlong_style = 0,
                g_wlong_ex = 0, g_wlong_id = 0;
#define WMQ 256
static struct { uint32_t hwnd, msg, wp, lp; } g_wmq[WMQ];
static int g_wmq_head = 0, g_wmq_tail = 0;
static int g_wm_activated = 0;
/* card t_cd63d679: the game creates TWO windows (class "BFHeroes.Frame" and an
 * atom-class engine window) and each wants its own messages; every
 * CreateWindowExA used to answer the same handle and DispatchMessage always
 * called one global proc, so half the window state machine never ran. */
static struct { uint32_t hwnd, proc; char cls[64]; } g_wnd[8];
static int g_nwnd = 0;
static uint32_t g_input_hwnd = 0;   /* the window the mouse/keyboard go to */
static uint32_t proc_for_hwnd(uint32_t hw){
    for (int i = 0; i < g_nwnd; i++) if (g_wnd[i].hwnd == hw) return g_wnd[i].proc;
    return 0;
}
uint64_t g_wm_sent = 0, g_wm_dispatched = 0;
/* card F4 (t_6d5775f1): the main loop's own counters.  The gate for this card
 * is "N iterations of the message loop with the renderer presenting", so the
 * loop has to be countable apart from the frame counter: a frame can be
 * presented without the loop running (and vice versa) and only these numbers
 * say which.  WM_GATE_REPORT=<n> prints one [gate] line every n PeekMessage/
 * GetMessage iterations; com.c also prints the counters on every [stats]. */
uint64_t g_wm_peek = 0, g_wm_getmsg = 0, g_wm_peek_hit = 0, g_wm_dispatch_calls = 0;
static void wm_gate_maybe_report(void){
    static unsigned every = 0;
    if (!every){
        const char *e = getenv("WM_GATE_REPORT");
        every = (e && *e) ? (unsigned)strtoul(e, 0, 10) : 0u;
        if (!every) every = 1000u;
    }
    uint64_t iters = g_wm_peek + g_wm_getmsg;
    if (iters && (iters % every) == 0u)
        fprintf(stderr, "[gate] loop iterations=%llu (PeekMessage=%llu hit=%llu GetMessage=%llu"
                        " DispatchMessage=%llu messages=%llu)\n",
                (unsigned long long)iters, (unsigned long long)g_wm_peek,
                (unsigned long long)g_wm_peek_hit, (unsigned long long)g_wm_getmsg,
                (unsigned long long)g_wm_dispatch_calls, (unsigned long long)g_wm_sent);
}
void win32_loop_stats(char *buf, size_t n){
    snprintf(buf, n, "loop peek=%llu hit=%llu getmsg=%llu dispatch=%llu msgs=%llu",
             (unsigned long long)g_wm_peek, (unsigned long long)g_wm_peek_hit,
             (unsigned long long)g_wm_getmsg, (unsigned long long)g_wm_dispatch_calls,
             (unsigned long long)g_wm_sent);
}
void lifecycle_pump(void); int lifecycle_may_park(void); int lifecycle_game_parked(void);   /* lifecycle.c */
void kbd_pump(void);                                               /* keyboard.c */

static int wm_push_to(uint32_t hw, uint32_t m, uint32_t wp, uint32_t lp){
    int nx = (g_wmq_tail + 1) % WMQ;
    if (nx == g_wmq_head) return 0;
    g_wmq[g_wmq_tail].hwnd = hw; g_wmq[g_wmq_tail].msg = m;
    g_wmq[g_wmq_tail].wp = wp; g_wmq[g_wmq_tail].lp = lp;
    g_wmq_tail = nx;
    return 1;
}
static void wm_push(uint32_t m, uint32_t wp, uint32_t lp){ wm_push_to(g_hwnd, m, wp, lp); }
/* autotest.c: synthetic WM_KEYDOWN/WM_KEYUP/WM_CHAR, and the mouse injector:
 * they go to the window that owns the input (the engine window), as a real
 * keyboard/mouse message would once that window has the focus. */
void win32_post_message(uint32_t m, uint32_t wp, uint32_t lp){
    wm_push_to(g_input_hwnd ? g_input_hwnd : g_hwnd, m, wp, lp);
}
/* free entries in the queue (keyboard.c moves host messages in up to that) */
int win32_msg_room(void){ return (g_wmq_head - g_wmq_tail - 1 + WMQ) % WMQ; }
static int wm_pop(uint32_t *hw, uint32_t *m, uint32_t *wp, uint32_t *lp){
    if (g_wmq_head == g_wmq_tail) return 0;
    *hw = g_wmq[g_wmq_head].hwnd;
    *m = g_wmq[g_wmq_head].msg; *wp = g_wmq[g_wmq_head].wp; *lp = g_wmq[g_wmq_head].lp;
    g_wmq_head = (g_wmq_head + 1) % WMQ;
    return 1;
}

static uint32_t cur_tid(CPU *c){
    return (c && c->fs_base && mem_is_committed(c->fs_base+0x24u))
           ? MR32(c->fs_base+0x24u) : 0u;
}

/* A guest function that must not lose the GIL to another guest thread
 * halfway (overrides.c sub_0073b900): no fair yield, and a mutex that is
 * free (or already ours) is taken without handing the GIL over, as Windows
 * does not switch threads there either.  A wait that blocks still releases
 * it. */
static _Thread_local int tl_noyield;
void guest_noyield(int d){ tl_noyield += d; }
static int mutex_take_now(Obj *o, uint32_t me){
    int got = 0;
    pthread_mutex_lock(&o->mtx);
    if (o->owner_tid == me && o->rec > 0){ o->rec++; got = 1; }
    else if (o->signaled){ o->signaled = 0; o->owner_tid = me; o->rec = 1; got = 1; }
    pthread_mutex_unlock(&o->mtx);
    return got;
}

/* GILDBG=1 (card t_9035a196): a thread that spins in lifted code can starve
 * every other guest thread when the fair yield never runs.  Three different
 * defects look identical from gdb (the others sit in guest_lock()): the yield
 * counter not being reached, a guest critical section held across the spin
 * (tl_cs_depth), or a noyield region that was never left.  This knob prints
 * which one it is, per thread, instead of guessing. */
static int gildbg(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("GILDBG"); v = (e && *e && *e != '0'); }
    return v;
}
static uint32_t tl_tid(void){ Obj *o = (Obj*)tl_obj; return o ? o->tid : 0u; }

/* ---- LOADDBG=1 (card t_9035a196) --------------------------------------
 * O laco de espera do loader sub_0068550c faz, por volta: `call 0x68549d`
 * (roda a maquina de estados de cada item da fila), `GetTickCount` e
 * `Sleep(10)`, e sai quando `[edi+0x10] == 0` ou estoura o tempo (0x1fbd0 ms).
 * O import Sleep desse site volta para 0x685543, entao aqui temos o objeto do
 * loader (edi) e o contador de pendentes: e' a medida que distingue "esta'
 * carregando" de "espera estado que outra thread nunca produz".  A thread de
 * monitor imprime a fila para mostrar em que estado os itens param. */
static volatile uint32_t g_load_obj = 0;
static void *loaddbg_main(void *unused){
    (void)unused;
    for (;;){
        struct timespec t = { 0, 300*1000*1000L };
        nanosleep(&t, 0);
        uint32_t o = g_load_obj;
        if (!o || !mem_is_committed(o)) continue;
        uint32_t pend = mem_is_committed(o + 0x10u) ? MR32(o + 0x10u) : 0xffffffffu;
        uint32_t head = mem_is_committed(o + 0xcu) ? MR32(o + 0xcu) : 0;
        fprintf(stderr, "[load] obj=0x%08x pending=%u head=0x%08x", o, pend, head);
        uint32_t n = head;
        for (int i = 0; i < 5 && n && mem_is_committed(n); i++){
            fprintf(stderr, " [n%d st=%u c=%u next=%08x]", i,
                    mem_is_committed(n + 0x20u) ? MR32(n + 0x20u) : 0xffffffffu,
                    mem_is_committed(n + 0xcu) ? MR32(n + 0xcu) : 0xffffffffu, MR32(n));
            n = MR32(n);
            if (n == head) break;
        }
        fprintf(stderr, "\n");
    }
    return 0;
}
void loaddbg_note(CPU *c){
    static int on = -1;
    if (__builtin_expect(on == 0, 1)) return;
    if (on < 0){
        const char *v = getenv("LOADDBG");
        on = (v && *v && *v != '0') ? 1 : 0;
        if (on){
            pthread_t th;
            if (pthread_create(&th, 0, loaddbg_main, 0) == 0){
                pthread_detach(th); fprintf(stderr, "[load] armed (spin site 0x685543)\n"); }
        }
        if (!on) return;
    }
    if (c->eip == 0x685543u){                    /* volta do call [Sleep] em sub_0068550c */
        if (!g_load_obj) g_load_obj = c->edi;
        static _Thread_local uint32_t k = 0;
        if ((++k & 0x1FFu) == 1)
            fprintf(stderr, "[load] spin #%u obj=0x%08x pending=%u elapsed=%u\n", k, c->edi,
                    mem_is_committed(c->edi + 0x10u) ? MR32(c->edi + 0x10u) : 0xffffffffu, c->esi);
    }
}

void guest_fair_yield(void){
    /* PYTS=1 (card t_1761e352): watch CPython 2.3.4's `_PyThreadState_Current`
     * -- guest 0x70976430, the global PyThreadState_Get (0x7082d920) reads and
     * Py_FatalError's on when it is NULL ("PyThreadState_Get: no current
     * thread", which aborts the process in the level load).  One MR32 per
     * yield; prints every transition with the guest eip of the moment. */
    { static int on = -1; static uint32_t last = 0u; static int nshown = 0;
      if (on < 0) on = getenv("PYTS") ? 1 : 0;
      if (on){
          extern CPU *bfh_cpu_ptr(void);
          void guest_backtrace(CPU*, int);
          /* The operand of `cmp ds:[imm32],0` inside PyThreadState_Get
           * (guest 0x7082c923, imm at +4) tells us whether the lift relocated
           * the absolute data reference: the guest reads *that* address. */
          uint32_t imm = MR32(0x7082c927u);
          uint32_t ts = (imm && mem_is_committed(imm & ~0xFFFu)) ? MR32(imm) : 0xDEADBEEFu;
          if (ts != last || !nshown){
              CPU *cc = bfh_cpu_ptr();
              nshown++;
              fprintf(stderr, "[pyts] global imm=%08x value %08x -> %08x (direct %08x) (eip=%08x)\n",
                      imm, last, ts, MR32(0x70976430u), cc ? cc->eip : 0u);
              last = ts;
              if (!ts && cc && nshown < 12) guest_backtrace(cc, 14); } } }
    if (tl_cs_depth || tl_noyield){           /* never yield inside a critical section */
        if (__builtin_expect(gildbg(), 0)){
            static _Thread_local uint32_t sk = 0;
            if ((++sk & 0x1FFu) == 1)
                fprintf(stderr, "[yield] tid=%u SKIP #%u cs_depth=%d noyield=%d (GIL not handed over)\n",
                        tl_tid(), sk, tl_cs_depth, tl_noyield);
        }
        return;
    }
    { static int noy = -1; if (noy < 0) noy = getenv("NOYIELD") ? 1 : 0; if (noy) return; }
    static _Thread_local uint32_t n = 0;
    if ((++n & 0x3FFu) != 0) return;          /* once every 1024 calls */
#ifdef __wasm__
    /* FIFO lock: hand it over only when someone queues; they all run before
     * this thread gets it back, so no sched_yield or nap is needed */
    if (g_gil_use_mx){
        /* NFSU2_GIL=mutex: exactly the lock this replaced (the #else branch
         * below): release, sched_yield (a no-op in the browser), and on every
         * 32nd yield a 50 us nap, the only thing that lets a queued thread in */
        g_gil_fair_yields++;
        guest_yield_begin();
        sched_yield();
        if ((n & 0x7FFFu) == 0){ struct timespec ts = {0, 50000L}; nanosleep(&ts, 0); }
        guest_yield_end();
        return;
    }
    if (!ticket_queued(&g_gil)) return;
    g_gil_fair_yields++;
    guest_yield_begin();
    guest_yield_end();
#else
    guest_yield_begin();
    sched_yield();
    if (__builtin_expect(gildbg(), 0))
        fprintf(stderr, "[yield] tid=%u handover at call #%u\n", tl_tid(), (unsigned)n);
    /* NOTE: there used to be a nanosleep(50us) here every time.  On macOS a
     * sleep of 50 us actually takes ~1-2 ms (scheduler quantum + timer
     * coalescing).  In the cut scene before a race the guest calls a Win32
     * function ~110 thousand times per frame; that meant ~110 sleeps =
     * ~165 ms per frame.  Measured: 70% of the guest thread in
     * __semwait_signal, i.e. SLEEP, not computation.  Frame time 235 ms
     * (4.6 fps).  sched_yield already provides the fairness; the sleep is
     * thinned out (only to guarantee the other threads make progress). */
    if ((n & 0x7FFFu) == 0){
        struct timespec ts = {0, 50000L}; nanosleep(&ts, 0);
    }
    guest_yield_end();
#endif
}

/* v12na: slots are now reused.  The table used to only grow
 * (CloseHandle/RegCloseKey released nothing): every RegOpenKey,
 * CreateEvent, CreateMutex, CreateSemaphore ate a slot for good and after
 * 511 the game got NULL handles -- a time bomb in a long career session.
 * Thread slots stay.  Since a thread may still be waiting, mtx/cv are
 * neither destroyed nor re-initialized. */
static int g_free[OBJ_MAX], g_nfree = 0;
static uint64_t g_obj_reused = 0, g_obj_full = 0, g_obj_reclaimed = 0;
/* The table is full (g_lock held; every caller of obj_new holds the guest
 * lock too).  Take back the slot of the thread that ended first among those
 * whose handle no import has looked up since CreateThread: never waited on,
 * closed, duplicated, resumed or asked for its exit code, so no wait on it
 * can be pending either (waits look their handles up before they give the
 * guest lock away).  SPEED2.EXE's per-load timer thread is one: sub_00726454
 * starts it (entry 0x7263C7: timeBeginPeriod, a callback every 10 ms until a
 * flag is cleared) for every race and world load and stores the handle at
 * 0x8B47B8, which nothing in the exe reads; each one ends before the next
 * starts, its handle open.  On Windows such a handle stays valid as long as
 * the process; the table here ran out after ~4,000 loads, and from then on
 * every CreateEvent, CreateThread and RegOpenKey got NULL.  The reclaimed
 * slot moves to the next generation, so the old handle names nothing from
 * then on.  Returns 0 when no thread qualifies. */
static int obj_reclaim(void){
    static uint64_t shown = 0;
    if (getenv("NFSU2_NO_OBJREUSE")) return 0;
    int best = 0;
    for (int i = 1; i < g_obj_n && i < OBJ_MAX; i++){
        Obj *o = &g_obj[i];
        if (o->kind != OB_THREAD || !o->ended || o->closed || o->refs != 1 || __atomic_load_n(&o->looked, __ATOMIC_RELAXED)) continue;
        if (!best || o->end_seq < g_obj[best].end_seq) best = i;
    }
    if (!best) return 0;
    Obj *o = &g_obj[best];
    pthread_mutex_lock(&o->mtx);
    if (shown++ < 8)
        fprintf(stderr, "  [object] table full: handle 0x%08x of the ended thread tid=%u (entry 0x%08x, started from 0x%08x,"
                        " handle never looked up) goes to a new object\n",
                H_BASE + o->gen * OBJ_MAX + (uint32_t)best, o->tid, o->guest_entry, o->creator);
    o->kind = OB_NONE; o->gen = (o->gen + 1u) % OBJ_GENS;
    pthread_mutex_unlock(&o->mtx);
    g_obj_reclaimed++;
    return best;
}
static uint32_t obj_new(ObKind k){
    pthread_mutex_lock(&g_lock);
    int i = 0;
    if (g_nfree){ i = g_free[--g_nfree]; g_obj_reused++; }
    else if (g_obj_n < OBJ_MAX) i = g_obj_n++;
    else if ((i = obj_reclaim()) != 0) {}
    else if (!g_obj_full++) fprintf(stderr, "  [object] WARNING: object table full (%d)\n", OBJ_MAX - 1);
    pthread_mutex_unlock(&g_lock);
    if (!i) return 0;
    Obj *o=&g_obj[i];
    if (o->prim_ok){
        pthread_mutex_lock(&o->mtx);
        o->signaled = 0; o->manual = 0; o->guest_arg = o->guest_entry = o->tid = 0;
        o->owner_tid = 0; o->rec = 0; o->started = 0; o->pending = 0; o->name[0] = 0;
        o->exit_code = 0; o->ended = 0; o->term_req = 0; o->closed = 0; o->teb = o->stack_lo = 0;
        o->creator = 0; o->end_seq = 0; o->looked = 0;
        o->refs = 1; o->kind = k;
        pthread_mutex_unlock(&o->mtx);
    } else {
        memset(o,0,sizeof *o); o->kind=k; o->refs = 1;
        pthread_mutex_init(&o->mtx,0); pthread_cond_init(&o->cv,0); o->prim_ok = 1;
    }
    return H_BASE + o->gen * OBJ_MAX + (uint32_t)i;
}
/* CloseHandle / RegCloseKey: free the slot when the last handle is closed */
static void obj_close(uint32_t h){
    int si = obj_slot(h);
    if (si < 0) return;
    uint32_t i = (uint32_t)si; Obj *o = &g_obj[i];
    if (!o->kind || o->kind == OB_FILE) return;
    if (o->kind == OB_THREAD){
        __atomic_fetch_add(&o->looked, 1u, __ATOMIC_RELAXED);
        /* v12na: a thread's slot is freed once it has ended and its last
         * handle is closed, whichever comes last (thread_finish does it when
         * the close came first).  The game starts a thread per race load and
         * server.dll's NetLib closes its idle thread's handle right away. */
        pthread_mutex_lock(&o->mtx);
        int lastt = --o->refs <= 0, gone = lastt && o->ended;
        if (lastt && !o->ended) o->closed = 1;
        if (gone) o->kind = OB_NONE;
        pthread_mutex_unlock(&o->mtx);
        if (gone && !getenv("NFSU2_NO_OBJREUSE")){
            pthread_mutex_lock(&g_lock); g_free[g_nfree++] = (int)i; pthread_mutex_unlock(&g_lock); }
        return;
    }
    pthread_mutex_lock(&o->mtx);
    int last = --o->refs <= 0;
    if (last){ o->kind = OB_NONE; pthread_cond_broadcast(&o->cv); }
    pthread_mutex_unlock(&o->mtx);
    if (last && !getenv("NFSU2_NO_OBJREUSE")){
        pthread_mutex_lock(&g_lock); g_free[g_nfree++] = (int)i; pthread_mutex_unlock(&g_lock); }
}
static void thread_report(void);
/* v12na: object table occupancy report (called by win32.c win32_report) */
void win32_obj_report(void){
    int k[8] = {0};
    for (int i = 1; i < g_obj_n && i < OBJ_MAX; i++) if (g_obj[i].kind < 8) k[g_obj[i].kind]++;
    fprintf(stderr, "  object table      : %d/%d slots used (event %d, mutex %d, thread %d, key %d, semaphore %d, free %d), %llu reused, full %llu, %llu reclaimed\n",
            g_obj_n - 1, OBJ_MAX - 1, k[OB_EVENT], k[OB_MUTEX], k[OB_THREAD], k[OB_KEY], k[OB_SEM], k[OB_NONE],
            (unsigned long long)g_obj_reused, (unsigned long long)g_obj_full, (unsigned long long)g_obj_reclaimed);
    /* ended threads whose handle is still open, by entry and the code that
     * started them, and how often an import looked their handles up */
    struct { uint32_t entry, creator, n, looked; } grp[6]; int ng = 0, nend = 0;
    for (int i = 1; i < g_obj_n && i < OBJ_MAX; i++){
        Obj *o = &g_obj[i];
        if (o->kind != OB_THREAD || !o->ended) continue;
        nend++;
        int j = 0;
        while (j < ng && (grp[j].entry != o->guest_entry || grp[j].creator != o->creator)) j++;
        if (j == ng){ if (ng == 6) continue; grp[ng].entry = o->guest_entry; grp[ng].creator = o->creator; grp[ng].n = grp[ng].looked = 0; ng++; }
        grp[j].n++; grp[j].looked += __atomic_load_n(&o->looked, __ATOMIC_RELAXED);
    }
    if (nend){
        fprintf(stderr, "  ended threads     : %d with the handle still open:", nend);
        for (int j = 0; j < ng; j++)
            fprintf(stderr, "%s %u x entry 0x%08x from 0x%08x (handles looked up %u times)", j ? ";" : "",
                    grp[j].n, grp[j].entry, grp[j].creator, grp[j].looked);
        fprintf(stderr, "\n");
    }
    thread_report();
}
/* watchdog.c: one line about a kernel object a thread waits on. */
int win32_obj_describe(uint32_t h, char *buf, size_t n){
    static const char *const kn[] = { "none", "event", "mutex", "thread", "file", "key", "semaphore" };
    int i = obj_slot(h);
    if (i < 0){ return snprintf(buf, n, "handle 0x%08x (not ours)", h); }
    Obj *o = &g_obj[i];
    return snprintf(buf, n, "handle 0x%08x (%s%s%s, signaled %d, owner tid %u, thread tid %u)", h,
                    o->kind <= OB_SEM ? kn[o->kind] : "?", o->name[0] ? " " : "", o->name,
                    o->signaled, o->owner_tid, o->tid);
}
/* For fileio.c to signal its overlapped completion event. */
void win32_signal_event(uint32_t h);

static Obj *obj_get(uint32_t h){
    int i = obj_slot(h);
    if (i < 0 || !g_obj[i].kind) return 0;
    Obj *o = &g_obj[i];
    if (o->kind == OB_THREAD) __atomic_fetch_add(&o->looked, 1u, __ATOMIC_RELAXED);   /* obj_reclaim */
    return o;
}

/* ---- guest thread ---- */
#define GTHREAD_STACK 0x00100000u          /* 1 MB */
#ifdef __wasm__
static uint32_t g_tstack_next = 0x06000000u;   /* wasm: 16 x 1 MB below the heap (cpu.h) */
#else
static uint32_t g_tstack_next = 0x60000000u;
#endif
uint64_t g_threads_started = 0, g_threads_exited = 0;
/* v12na: TEBs (0x2000 each from 0x00C20000; 0x00C60000 belongs to the timer
 * thread) and 1 MB stacks are recycled when a thread ends.  Both used to be
 * bump-allocated, and the game starts a thread per race load: after ~30
 * loads a new thread's TEB would have landed on the timer thread's, and the
 * stacks would eventually have run into the main stack at 0x7F000000. */
#define TEB_TIMER 0x00C60000u
static uint32_t g_teb_free[256], g_stk_free[256]; static int g_nteb_free = 0, g_nstk_free = 0;
static uint32_t g_teb_next = 0x00C20000u;
static uint64_t g_teb_reused = 0;
static uint32_t teb_take(void){                       /* g_lock held */
    if (g_nteb_free){ g_teb_reused++; return g_teb_free[--g_nteb_free]; }
    if (g_teb_next == TEB_TIMER) g_teb_next += 0x2000u;
    uint32_t t = g_teb_next; g_teb_next += 0x2000u;
    return t;
}
static uint32_t stack_take(void){                     /* g_lock held */
    if (g_nstk_free) return g_stk_free[--g_nstk_free];
    uint32_t s0 = g_tstack_next; g_tstack_next += GTHREAD_STACK;
    return s0;
}
static void thread_report(void){
    fprintf(stderr, "  threads           : %llu started, %llu ended; TEBs %llu reused (next 0x%08x), %d stacks free;"
                    " critical sections %d of %d\n",
            (unsigned long long)g_threads_started, (unsigned long long)g_threads_exited,
            (unsigned long long)g_teb_reused, g_teb_next, g_nstk_free, g_cs_used, MAXCS);
#ifdef __wasm__
    win32_gil_report();
#endif
}
/* The thread ended (its entry returned, ExitThread, or a TerminateThread
 * request honoured): CPU slot, COM's cached CPU, TEB and stack given back,
 * exit code recorded, waiters woken; the slot is freed if its last handle was
 * closed already.  Guest lock held. */
uint32_t module_nearest_fn(uint32_t addr, const char **mod);   /* module.c */
static void thread_finish(Obj *o, uint32_t code, CPU *c){
    void com_forget_cpu(CPU *);
    unreg_cpu(c);
    com_forget_cpu(c);                                /* com.c caches the CPU of the last COM call */
    __sync_fetch_and_add(&g_threads_exited, 1);
    if (!o) return;
    { const char *mn = 0;                               /* threads of a lifted DLL: say so */
      if (module_nearest_fn(o->guest_entry, &mn))
          fprintf(stderr, "[thread] tid=%u (%s, entry 0x%08x) ended, exit code %u\n", o->tid, mn, o->guest_entry, code); }
    pthread_mutex_lock(&g_lock);
    if (o->teb && g_nteb_free < 256) g_teb_free[g_nteb_free++] = o->teb;
    if (o->stack_lo && g_nstk_free < 256) g_stk_free[g_nstk_free++] = o->stack_lo;
    pthread_mutex_unlock(&g_lock);
    o->teb = o->stack_lo = 0;
    static uint64_t ends = 0;                         /* guest lock held: obj_reclaim's order */
    pthread_mutex_lock(&o->mtx);
    o->exit_code = code; o->ended = 1; o->signaled = 1; o->end_seq = ++ends;
    pthread_cond_broadcast(&o->cv);
    int gone = o->closed;
    if (gone) o->kind = OB_NONE;
    pthread_mutex_unlock(&o->mtx);
    if (gone && !getenv("NFSU2_NO_OBJREUSE")){
        pthread_mutex_lock(&g_lock); g_free[g_nfree++] = (int)(o - g_obj); pthread_mutex_unlock(&g_lock); }
}

typedef struct { uint32_t entry, arg, teb, ecx0; Obj *ob; volatile int *done; int gc; } TArg;
/* card t_9035a196: marca a thread criada por guestcall_thread (AUTOHOST/GUESTCALL),
 * para as sondas do interpretador (genexec.c) dizerem o que ESSA thread chama. */
__thread int tl_in_tutorial = 0;

/* SIGUSR1 = "where is every guest thread?"  A guest thread that stops calling
 * imports is invisible in the log, and a lifted loop looks exactly like a hang.
 * Each guest thread registers its CPU here; the handler prints eip/esp/ebp and
 * a backtrace for each one, so the stuck site can be named instead of guessed. */
static CPU *g_cpureg[64];
static pthread_t g_cpureg_tid[64];
static void cpu_reg(CPU *c){ for (int i = 0; i < 64; i++) if (!g_cpureg[i]){ g_cpureg[i] = c; g_cpureg_tid[i] = pthread_self(); return; } }
static void cpu_unreg(CPU *c){ for (int i = 0; i < 64; i++) if (g_cpureg[i] == c){ g_cpureg[i] = 0; return; } }
/* card t_81e9b6ed: o `cpu` GLOBAL nao e' o da thread que falhou (ver o
 * comentario em main.c/bfh_fatal).  Este dump acha o CPU da PROPRIA thread que
 * pegou o SIGSEGV (pthread_self dentro do handler e' async-signal-safe e
 * pthread_equal nao toca em nada), entao o relatorio do crash passa a dizer
 * QUAL thread quebrou e qual o eip/esp/ebp dela. */
void guest_cpu_dump_self(void){
    extern void guest_backtrace(CPU*, int);
    pthread_t me = pthread_self();
    for (int i = 0; i < 64; i++){
        CPU *c = g_cpureg[i]; if (!c) continue;
        if (!pthread_equal(g_cpureg_tid[i], me)) continue;
        fprintf(stderr, "[fatal] THREAD cpu#%d eip=0x%08x esp=0x%08x ebp=0x%08x "
                        "eax=%08x ebx=%08x ecx=%08x edx=%08x esi=%08x edi=%08x\n",
                i, c->eip, c->esp, c->ebp, c->eax, c->ebx, c->ecx, c->edx, c->esi, c->edi);
        guest_backtrace(c, 16);
        fflush(stderr);
        return;
    }
    fprintf(stderr, "[fatal] no cpu registered for the faulting thread (main thread or non-guest)\n");
    fflush(stderr);
}
void guest_cpu_dump(void){
    extern void guest_backtrace(CPU*, int);
    fprintf(stderr, "\n[dump] guest threads at SIGUSR1:\n");
    int any = 0;
    for (int i = 0; i < 64; i++){
        CPU *c = g_cpureg[i]; if (!c) continue;
        any = 1;
        fprintf(stderr, "[dump] cpu#%d eip=0x%08x esp=0x%08x ebp=0x%08x eax=0x%08x ecx=0x%08x\n",
                i, c->eip, c->esp, c->ebp, c->eax, c->ecx);
        guest_backtrace(c, 12);
    }
    if (!any) fprintf(stderr, "[dump] no registered guest thread\n");
    fflush(stderr);
}
static void sigusr1_dump(int sig){ (void)sig; guest_cpu_dump(); }

void mem_altstack_install(void);
/* Guest threads need a BIG stack: in lifted code every guest call is a host
 * C call, and lifted frames are wide.  The main guest thread (tests/boot.c)
 * got 1 GB, but the worker threads the game starts with CreateThread got the
 * macOS default of 512 KB through `pthread_create(...,0,...)` -> HOST STACK
 * OVERFLOW in deep recursion (SIGSEGV at an address outside the guest
 * space).  The reservation is virtual address space; it is only committed
 * as it is used. */
static int guest_pthread_create(pthread_t *th, void *(*fn)(void*), void *arg){
    pthread_attr_t at;
    if (pthread_attr_init(&at) != 0) return pthread_create(th, 0, fn, arg);
#ifdef __wasm__
    /* wasm: this is only the shadow stack in linear memory (address-taken
     * locals); the call chain itself lives on the engine's stack */
    pthread_attr_setstacksize(&at, 4u*1024u*1024u);
#else
    /* One host C frame per guest frame (the lift is a recursive interpreter),
     * so the depth of a guest call chain is what this has to hold.  W32STACK=<MB>
     * (default 256) is the knob to raise it while chasing a deep recursion --
     * a guest thread that runs past its stack dies with NO report at all,
     * because a fault on a pthread guard page cannot run the SIGSEGV handler. */
    { static unsigned long mb = 0;
      if (!mb){ const char *e = getenv("W32STACK"); mb = e && *e ? strtoul(e, 0, 0) : 256ul; if (mb < 8) mb = 8; }
      pthread_attr_setstacksize(&at, (size_t)mb*1024u*1024u); }
#endif
    int rc = pthread_create(th, &at, fn, arg);
    pthread_attr_destroy(&at);
    if (rc != 0){
        /* The 256 MB reservation can be refused (address-space limit, overcommit
         * policy).  Falling back to the default 8 MB is how a deep Python
         * import died with NO report at all: the guest thread overran its host
         * stack, and a SIGSEGV on a pthread guard page cannot even run the
         * handler.  Say it out loud instead of dying quietly. */
        fprintf(stderr, "[thread] WARN: %llu MB stack refused (rc=%d: %s) -- default stack\n",
                256ull, rc, strerror(rc));
        rc = pthread_create(th, 0, fn, arg);
    }
    return rc;
}

/* (card t_283f7bbd) GUESTCALL_SRV=1: quando o entry da thread guest e' o
 * start-game 0x408d3b, abre a janela de interceptacao do getter GSIsServer com
 * ramo SERVIDOR (g_fj_want_server=1) durante a chamada, e fecha depois.  Com
 * isso o mount do nivel pelo engine roda numa THREAD SEPARADA e o laco de frame
 * continua apresentando enquanto Game::loadLevel carrega. */
static void fj_srv_window(int on);
static void *guest_thread_main(void *p){
    mem_altstack_install();
    TArg *t = (TArg*)p;
    CPU cpu; memset(&cpu,0,sizeof cpu);    uint32_t stack_lo, stack_hi;
    pthread_mutex_lock(&g_lock);
    stack_lo = stack_take(); stack_hi = stack_lo + GTHREAD_STACK;
    pthread_mutex_unlock(&g_lock);
    if (t->ob) t->ob->stack_lo = stack_lo;
    mem_commit(stack_lo, GTHREAD_STACK);
    cpu.esp = stack_hi - 0x1000u;
    cpu.top = 0; cpu.fcw = 0x027f;   /* Windows default: PC=53, RC near, masked */
    cpu.ecx = t->ecx0;               /* GUESTCALL: a __thiscall entry needs its `this` */
    cpu.fs_base = t->teb; cpu.gs_base = t->teb;
    memset(g_mem + t->teb, 0, 0x2000);                /* a recycled TEB starts clean (TLS, last error) */
    /* TEB */
    MR32(t->teb+0x00)=0xFFFFFFFFu; MR32(t->teb+0x04)=stack_hi; MR32(t->teb+0x08)=stack_lo;
    MR32(t->teb+0x18)=t->teb; MR32(t->teb+0x24)=t->ob?t->ob->tid:0;
    MR32(t->teb+0x2C)=t->teb+0x1000u; MR32(t->teb+0x30)=0x00C10000u;
    /* stdcall: arg, then the return address */
    { CPU *c=&cpu; PUSH32(t->arg); PUSH32(0xDEAD7EADu); }
    __sync_fetch_and_add(&g_threads_started, 1);
    { static int sh=0; if (sh<64){ sh++;                   /* rare: one per race load */
        fprintf(stderr,"[thread] start tid=%u entry=0x%08x arg=0x%08x teb=0x%08x stack=0x%08x from 0x%08x (%llu running)\n",
                t->ob?t->ob->tid:0, t->entry, t->arg, t->teb, stack_lo, t->ob?t->ob->creator:0,
                (unsigned long long)(g_threads_started - g_threads_exited)); } }
    tl_obj = t->ob;
    /* PYHOSTDBG=1 (card t_fc8f4cc3): the engine starts every worker through
     * 0x00867c1b, a trampoline that calls vtable[1] on its parameter
     * (`mov ecx,[esp+4]; mov eax,[ecx]; call [eax+4]`).  The virtual body is
     * what runs the Python host, and it is reached ONLY through that vtable,
     * so the address has to be read out of the live object: printing the
     * vtable and its first slots names the Run() we need to trace next. */
    if (t->entry == 0x00867c1bu){
        static int on = -1; if (on < 0) on = getenv("PYHOSTDBG") ? 1 : 0;
        if (on){
            uint32_t o = t->arg, vt = (o && mem_is_committed(o)) ? MR32(o) : 0;
            fprintf(stderr, "[pyhost] obj=0x%08x vtbl=0x%08x", o, vt);
            for (int i = 0; vt && i < 8 && mem_is_committed(vt + 4u*(uint32_t)i); i++)
                fprintf(stderr, " [%d]=0x%08x", i, MR32(vt + 4u*(uint32_t)i));
            fprintf(stderr, "\n");
            if (o && mem_is_committed(o + 0x20u))
                fprintf(stderr, "[pyhost]  obj+4=0x%08x +8=0x%08x +0xc=0x%08x +0x10=0x%08x +0x20=0x%08x\n",
                        MR32(o+4u), MR32(o+8u), MR32(o+0xcu), MR32(o+0x10u), MR32(o+0x20u));
        }
    }
    /* diagnostics: make it recognizable in thread lists (perflog thread.csv, sample) */
    { char nm[32]; snprintf(nm, sizeof nm, "guest %u @%06x", t->ob ? t->ob->tid : 0u, t->entry & 0xFFFFFFu);
      pthread_setname_np(nm); }
    tl_in_tutorial = t->gc;
    cpu_reg(&cpu);
    guest_lock(&cpu);
    { int sw = 0;
      if (t->entry == 0x00408d3bu){
          const char *g = getenv("GUESTCALL_SRV");
          if (g && *g && *g != '0'){ sw = 1; fj_srv_window(1);
              fprintf(stderr, "[guestcall] GUESTCALL_SRV: janela SERVIDOR aberta para 0x408d3b\n"); } }
      dispatch_indirect(&cpu, t->entry);
      if (sw){ fj_srv_window(0);
          fprintf(stderr, "[guestcall] GUESTCALL_SRV: janela SERVIDOR fechada (0x408d3b retornou)\n"); } }
    cpu_unreg(&cpu);
    if (t->done) *t->done = 1;              /* t_99a31d03: caller wants a real completion signal */
    { static int sh=0; if (sh++ < 64) fprintf(stderr,"[thread] end tid=%u (returned, eax=0x%08x)\n", t->ob?t->ob->tid:0, cpu.eax); }
    thread_finish(t->ob, cpu.eax, &cpu);                /* the entry returned */
    guest_unlock();
    free(t);
    return 0;
}

/* ---- GUESTCALL=<entry>:<ecx|&addr>:<delay_ms> ---------------------------
 * card t_fc8f4cc3: the engine's own way to start a map (`hostServer`, i.e.
 * BF2Engine::startTutorial at 0x0040acff -> hostServer at 0x0040a615) is only
 * reachable from the UI/console EVENT dispatcher (sub_0040f823, case
 * 0x410610), which the dedicated server never feeds -- the front end that
 * would click "Tutorial" is not there.  This arms ONE guest thread that calls
 * such an entry with a chosen `this`, after a delay, so the rest of the chain
 * (gamemode python, hostServer, port 18567) can be exercised and measured
 * instead of guessed.  ecx "&0xADDR" reads the pointer from guest memory at
 * that address (the service global), a plain number is used as is. */
static volatile int g_eng_done = 0;      /* AUTOHOST: 1 = startTutorial retornou */
static void *guestcall_thread(void *p){
    uint32_t *v = (uint32_t*)p;
    uint32_t entry = v[0], ecxv = v[1], arg = v[2], ms = v[3];
    volatile int *done = (v[4] == 1u) ? &g_eng_done : 0;   /* ver TArg.done: ponteiro de host nao cabe em uint32_t */
    free(v);
    /* GUESTCALL_WAITPY=1: wait until the PythonHost (global 0x1176570) has its
     * bf2 module pointer at +4 -- i.e. `import bf2` already returned and
     * init_module is the next thing the host does.  Waiting on guest state
     * instead of a wall clock is what keeps the call inside the window where
     * the engine is still up (it shuts down seconds after init_module). */
    { static int wp = -1; if (wp < 0) wp = getenv("GUESTCALL_WAITPY") ? 1 : 0;
      if (wp){
          uint32_t waited = 0;
          for (;;){
              uint32_t ph = 0, mod = 0;
              if (mem_is_committed(0x1176570u)) ph = MR32(0x1176570u);
              if (ph && mem_is_committed(ph + 4u)) mod = MR32(ph + 4u);
              if (mod) { fprintf(stderr, "[guestcall] PythonHost=0x%08x bf2 module=0x%08x after %ums\n", ph, mod, waited); break; }
              struct timespec t50 = { 0, 50*1000*1000L };
              nanosleep(&t50, 0); waited += 50;
              if (waited > 120000u){ fprintf(stderr, "[guestcall] gave up waiting for PythonHost\n"); return 0; }
          }
      } }
    struct timespec ts; ts.tv_sec = (time_t)(ms/1000u); ts.tv_nsec = (long)(ms%1000u)*1000000L;
    nanosleep(&ts, 0);
    if (ecxv >= 0x80000000u){ ecxv &= 0x7FFFFFFFu;                 /* &addr: load the pointer */
        uint32_t a = ecxv;
        if (!mem_is_committed(a)){ fprintf(stderr,"[guestcall] ecx source 0x%08x not committed\n", a); return 0; }
        ecxv = MR32(a);
        fprintf(stderr,"[guestcall] ecx = [0x%08x] = 0x%08x\n", a, ecxv);
    }
    fprintf(stderr, "[guestcall] calling entry 0x%08x ecx=0x%08x arg=0x%08x\n", entry, ecxv, arg);
    uint32_t h = obj_new(OB_THREAD); Obj *o = obj_get(h);
    if (!o){ fprintf(stderr,"[guestcall] no Obj\n"); return 0; }
    static uint32_t next_tid = 900;
    o->tid = ++next_tid; o->guest_entry = entry; o->guest_arg = arg;
    o->creator = 0xDEAD0000u; o->manual = 1;
    uint32_t teb; pthread_mutex_lock(&g_lock); teb = teb_take(); pthread_mutex_unlock(&g_lock);
    o->teb = teb; mem_commit(teb, 0x2000);
    TArg *t = calloc(1, sizeof *t);
    t->entry = entry; t->arg = arg; t->teb = teb; t->ob = o; t->ecx0 = ecxv; t->done = done; t->gc = 1;
    if (guest_pthread_create(&o->th, guest_thread_main, t) == 0){
        o->started = 1; pthread_detach(o->th);
    } else { fprintf(stderr,"[guestcall] guest thread not created\n"); free(t); }
    return 0;
}
void win32_guestcall_arm(void){
    const char *e = getenv("GUESTCALL"); if (!e || !*e) return;
    char *end = 0;
    uint32_t entry = (uint32_t)strtoul(e, &end, 16);
    if (!entry || !end || *end != ':'){ fprintf(stderr,"[guestcall] bad GUESTCALL \"%s\"\n", e); return; }
    const char *p = end + 1; int from_global = 0;
    if (*p == '&'){ from_global = 1; p++; }
    uint32_t ecx = (uint32_t)strtoul(p, &end, 16);
    uint32_t ms = 0, arg = 0;
    if (end && *end == ':') ms = (uint32_t)strtoul(end + 1, 0, 10);
    { const char *a = getenv("GUESTCALL_ARG"); if (a && *a) arg = (uint32_t)strtoul(a, 0, 16); }
    if (from_global) ecx |= 0x80000000u;
    uint32_t *v = calloc(5, sizeof *v);
    v[0] = entry; v[1] = ecx; v[2] = arg; v[3] = ms; v[4] = 0;
    pthread_t th;
    if (pthread_create(&th, 0, guestcall_thread, v) != 0){ fprintf(stderr,"[guestcall] no host thread\n"); free(v); return; }
    pthread_detach(th);
    fprintf(stderr, "[guestcall] armed: entry=0x%08x ecx=%s0x%08x delay=%ums arg=0x%08x\n",
            entry, from_global ? "[global] " : "", from_global ? (ecx & 0x7FFFFFFFu) : ecx, ms, arg);
}

/* ---- CONDBG=1: quem tem o mapa de comandos do Console --------------------
 * card t_99a31d03.  `host.rcon_invoke` -> Console::exec (0x4947ba, this=0x117657c)
 * devolve false para TODO comando, inclusive `help`, entao ou o mapa de
 * comandos esta vazio ou a busca (comparador de std::string) esta quebrada.
 * Leitura estatica: 0x1176574 e' um shell estatico (vtable 0xd4e5e0) cujo +4
 * recebe o ponteiro do PythonHost (global 0x1176570, escrito so em 0x49219c) e
 * cujo +8 E' o objeto que exec recebe como `this`.  Este probe acompanha esses
 * enderecos e, quando ha head de mapa, percorre a arvore do std::map do MSVC
 * 7.1 imprimindo as chaves: a diferenca entre "ninguem registrou comando" e
 * "find/comparador quebrado" e' exatamente o que decide o proximo passo. */
static const char *condbg_key(uint32_t node, char *buf, int n){
    uint32_t s = MR32(node + 0x20u);             /* string._Mysize (+0x10+0x10) */
    uint32_t c = MR32(node + 0x24u);             /* string._Myres  (+0x10+0x14) */
    uint32_t p = (c >= 0x10u) ? MR32(node + 0x10u) : node + 0x10u;
    int k = 0;
    buf[0] = 0;
    if (s > 200u) return buf;                    /* not a short key: skip */
    for (; k < (int)s && k < n-1; k++){
        if (!mem_is_committed(p + (uint32_t)k)) break;
        unsigned char ch = MR8(p + (uint32_t)k);
        buf[k] = (ch >= 32 && ch < 127) ? (char)ch : '.';
    }
    buf[k] = 0;
    return buf;
}
static int condbg_vec(uint32_t begin, uint32_t end, const char *tag, int maxn){
    /* Console: containers at +4 (begin) / +8 (end) e +0x14 / +0x18, elementos de
     * 0x1c bytes (std::string de 0x18 + 4) -- medido em R55 pelo CMPDBG
     * (0x4933d1 soma 0x1c por elemento). */
    if (!begin || begin >= end || (end - begin) % 0x1cu || (end - begin) / 0x1cu > 4096u) {
        fprintf(stderr, "[condbg] %s begin=0x%08x end=0x%08x (nao e' vetor de 0x1c)\n", tag, begin, end);
        return -1;
    }
    int n = (int)((end - begin) / 0x1cu), shown = 0;
    fprintf(stderr, "[condbg] %s %d elemento(s)\n", tag, n);
    for (int i = 0; i < n && shown < maxn; i++){
        uint32_t e = begin + 0x1cu * (uint32_t)i;
        if (!mem_is_committed(e) || !mem_is_committed(e + 0x1cu)) break;
        /* std::string em layout DEBUG (28 B): _Myproxy +0, _Bx +4 (16 B),
         * _Mysize +0x14, _Myres +0x18 -- medido: o nome aparece em +4. */
        { char b[80]; unsigned k = 0;
          uint32_t sz = MR32(e + 0x14u), cap = MR32(e + 0x18u);
          uint32_t dp = (cap >= 0x10u) ? MR32(e + 4u) : e + 4u;
          if (sz > 64u) sz = 64u;
          for (; k < sz; k++){ unsigned ch = mem_is_committed(dp + k) ? MR8(dp + k) : 0;
                               b[k] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
          b[k] = 0;
          fprintf(stderr, "[condbg]   %s[%d] = \"%s\"\n", tag, i, b); }
        shown++;
    }
    return shown;
}
static void *condbg_thread(void *p){
    (void)p;
    uint32_t lp = 0, lv = 0, lg = 0, lh[3] = {0,0,0};
    int walked1 = 0, walked2 = 0;
    for (int i = 0; i < 480; i++){                  /* 0.25 s * 480 = 120 s */
        uint32_t shell = 0x1176574u, con = 0x117657cu;
        uint32_t vts = mem_is_committed(shell) ? MR32(shell) : 0;
        uint32_t py  = mem_is_committed(0x1176570u) ? MR32(0x1176570u) : 0;
        uint32_t gate = mem_is_committed(0x1176578u) ? MR32(0x1176578u) : 0;
        uint32_t gb = (gate && mem_is_committed(gate)) ? MR8(gate) : 0xEEu;
        uint32_t vtc = mem_is_committed(con) ? MR32(con) : 0;
        uint32_t m1h = mem_is_committed(con + 4u) ? MR32(con + 4u) : 0;
        uint32_t m1n = mem_is_committed(con + 8u) ? MR32(con + 8u) : 0;
        uint32_t m2h = mem_is_committed(con + 0x14u) ? MR32(con + 0x14u) : 0;
        uint32_t m2n = mem_is_committed(con + 0x18u) ? MR32(con + 0x18u) : 0;
        uint32_t e1 = mem_is_committed(con + 0x0cu) ? MR32(con + 0x0cu) : 0, e2 = mem_is_committed(con + 0x1cu) ? MR32(con + 0x1cu) : 0;
        if (vts != lv || py != lp || gate != lg || m1h != lh[0] || m1n != lh[1] || m2h != lh[2]){
            fprintf(stderr, "[condbg] t=%dms shell.vt=0x%08x pyhost=0x%08x gate=0x%08x(gate.byte=%u) "
                            "con.vt=0x%08x m1(head=0x%08x n=%u) m2(head=0x%08x n=%u)\n",
                    i*250, vts, py, gate, gb, vtc, m1h, m1n, m2h, m2n);
            lv = vts; lp = py; lg = gate; lh[0] = m1h; lh[1] = m1n; lh[2] = m2h;
        }
        if (!walked1 && m1h && (m1h != lh[0] || !walked1)){ walked1 = condbg_vec(m1h, m1n, "vec1", 200); }
        if (!walked2 && m2h){ walked2 = condbg_vec(m2h, m2n, "vec2", 24); }
        struct timespec tq = { 0, 250*1000*1000L };
        nanosleep(&tq, 0);
    }
    return 0;
}
void win32_condbg_arm(void){
    const char *e = getenv("CONDBG"); if (!e || !*e) return;
    pthread_t th;
    if (pthread_create(&th, 0, condbg_thread, 0) != 0){ fprintf(stderr,"[condbg] no host thread\n"); return; }
    pthread_detach(th);
    fprintf(stderr, "[condbg] armed (poll 250 ms, shell=0x1176574 console=0x117657c)\n");
}

/* ---- RCCMD: falar com o Console DE DENTRO do runtime (card t_9035a196) ---
 * `host.rcon_invoke` (0x490f74) e' so um envelope: monta um std::string e chama
 * `Console::exec` 0x4947ba com `this=0x117657c` (medido no disassembly:
 * `sub esp,0x1c; push &cmd; call [0x12b9540] (copy ctor); mov ecx,0x117657c;
 * call 0x4947ba`), ou seja o comando vai por VALOR (ponteiro para a copia na
 * pilha).  Aqui a mesma coisa e' feita do host: a string e' montada na pilha do
 * guest (layout MSVCP90: _Myproxy +0, _Bx +4, _Mysize +0x14, _Myres +0x18) e o
 * corpo liftado e' chamado direto.  Serve para injetar `admin.runlevel` no
 * momento em que o laco de frame esta' vivo, sem depender do PythonHost.
 *   RCCMD="admin.runlevel seaside_skirmish gpm_tut "  (o espaco final e' a chave)
 *   RCCMD_AT=<n>  numero de dispatches antes de injetar (default 300) */
static void guest_console_exec(CPU *c, const char *cmd){
    CPU save = *c;                            /* o callee troca eip/esp/regs */
    uint32_t sp = c->esp - 0x60u;             /* string acima do frame do callee */
    uint32_t len = (uint32_t)strlen(cmd); if (len > 15u) len = 15u;
    MR32(sp) = 0;                             /* _Myproxy */
    memcpy((void *)(GMEM_ + sp + 4u), cmd, len);
    MR8(sp + 4u + len) = 0;
    MR32(sp + 0x14u) = len;                   /* _Mysize */
    MR32(sp + 0x18u) = 15u;                   /* _Myres: inline */
    c->esp = sp;
    PUSH32(sp);                               /* arg: std::string por valor */
    PUSH32(0x004947c0u);                      /* retorno de mentira (o corpo faz POP32(eip)) */
    { extern void sub_004947ba(CPU *); sub_004947ba(c); }
    uint32_t al = c->eax & 0xFFu;
    *c = save;                                /* devolve o estado do chamador */
    fprintf(stderr, "[rccmd] Console::exec(\"%s\") -> %s\n", cmd, al ? "true" : "false");
}

/* ---- RCREAL: executar um comando de console pelo caminho REAL do engine ----
 * card t_926a4937.  MEDIDO: `host.rcon_invoke` (0x490f74) NAO executa nada ao
 * chamar 0x4947ba -- essa funcao e' so o LOOKUP (devolve true/false se o
 * comando existe; o `ret 0x1c` e' o std::string por valor de 28 B).  Logo
 * depois, se o lookup deu true, ela chama a **vtable+8** do singleton em
 * [0x112fe80] (obj=0x11dbd10, vtable 0xe63554, exec = 0x0080d9e1) com OITO
 * argumentos: (&cmd, &out, 0,0,0,0,0, 1).  E' ESSE o executor real da linha de
 * comando -- o R55/R56 chamavam o lookup e liam "aceito" como "executado".
 * Aqui a mesma chamada e' feita do host, dentro do laco do engine (GIL na mao):
 * monta as duas std::string (layout MSVCP debug: _Myproxy@0, _Bx@4,
 * _Mysize@0x14, _Myres@0x18), empilha os 8 args e chama o corpo liftado.
 *   RCREAL="admin.runlevel seaside_skirmish gpm_tut"   (o espaco final e' a chave)
 *   RCREAL_AT=<n>  dispatches antes de injetar (default 120) */
void bfh_console_real(CPU *c, const char *cmd){
    /* (card t_b906c2d9) exposto para o wrapper de 0x408d3b poder injetar uma
       linha de console (ex.: maplist.load) ANTES do start do servidor. */
    uint32_t obj = mem_is_committed(0x112fe80u) ? MR32(0x112fe80u) : 0;
    if (!obj || !mem_is_committed(obj) || !mem_is_committed(obj + 4u)){
        fprintf(stderr, "[rcreal] objeto do console invalido ([0x112fe80]=0x%08x)\n", obj);
        return;
    }
    uint32_t vt = mem_is_committed(obj) ? MR32(obj) : 0;
    uint32_t fn = (vt && mem_is_committed(vt + 8u)) ? MR32(vt + 8u) : 0;
    fprintf(stderr, "[rcreal] console obj=0x%08x vt=0x%08x exec=0x%08x cmd=\"%s\"\n",
            obj, vt, fn, cmd);
    if (!fn) return;
    CPU save = *c;
    uint32_t base = c->esp - 0x180u;          /* acima do frame do callee */
    uint32_t cstr = base;                     /* std::string: comando     */
    uint32_t ostr = base + 0x30u;             /* std::string: saida       */
    uint32_t asp  = base + 0x120u;            /* area de argumentos       */
    { extern void bfh_str_build(uint32_t, const char *, uint32_t);
      uint32_t len = (uint32_t)strlen(cmd);
      bfh_str_build(cstr, cmd, len);          /* layout do proprio runtime */
      bfh_str_build(ostr, 0, 0);
      fprintf(stderr, "[rcreal] antes: obj+0x8fc=%u obj+0x904=%u obj+0x908=0x%08x "
                      "cstr{size=%u res=%u data=0x%08x} name@0x8e8 size=%u\n",
              MR32(obj+0x8fcu), MR8(obj+0x904u), MR32(obj+0x908u),
              MR32(cstr+0x14u), MR32(cstr+0x18u),
              (MR32(cstr+0x18u) >= 16u) ? MR32(cstr+4u) : cstr+4u,
              MR32(obj+0x8fcu)); }
    c->esp = asp;
    { int f3=0,f4=0,f5=0,f6=0,f7=0,f8=1;
      const char *fs = getenv("RCREAL_F");      /* "a3a4a5a6a7a8" em 0/1 */
      if (fs){ if (fs[0]) f3=fs[0]=='1'; if (fs[1]) f4=fs[1]=='1'; if (fs[2]) f5=fs[2]=='1';
               if (fs[3]) f6=fs[3]=='1'; if (fs[4]) f7=fs[4]=='1'; if (fs[5]) f8=fs[5]=='1'; }
      PUSH32((uint32_t)f8);                   /* arg8 */
      PUSH32((uint32_t)f7); PUSH32((uint32_t)f6); PUSH32((uint32_t)f5);
      PUSH32((uint32_t)f4); PUSH32((uint32_t)f3);
      fprintf(stderr, "[rcreal] flags a3..a8 = %d%d%d%d%d%d\n", f3,f4,f5,f6,f7,f8); }
    PUSH32(ostr);                             /* arg2: std::string *out */
    PUSH32(cstr);                             /* arg1: std::string *cmd */
    PUSH32(0x004947c0u);                      /* retorno de mentira */
    c->ecx = obj;
    { extern void sub_0080d9e1(CPU *); sub_0080d9e1(c); }
    uint32_t rc = c->eax;
    { uint32_t osz = MR32(ostr + 0x14u);
      char ob[160]; unsigned k = 0;
      uint32_t op = (MR32(ostr + 0x18u) >= 16u) ? MR32(ostr + 4u) : ostr + 4u;
      if (osz > 150u) osz = 150u;
      for (; k < osz; k++){ unsigned ch = mem_is_committed(op + k) ? MR8(op + k) : 0;
                            ob[k] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
      ob[k] = 0;
      *c = save;
      { char nb[80]; unsigned q = 0; uint32_t nsz = MR32(obj+0x8fcu);
        uint32_t np = (MR32(obj+0x8fcu+0x18u) >= 16u) ? MR32(obj+0x8fcu+4u) : obj+0x8fcu+4u;
        if (nsz > 60u) nsz = 60u;
        for (; q < nsz; q++){ unsigned ch = mem_is_committed(np+q) ? MR8(np+q) : 0;
                              nb[q] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
        nb[q] = 0;
        fprintf(stderr, "[rcreal] exec(\"%s\") -> eax=0x%08x out(%u)=\"%s\" depoiz: name(%u)=\"%s\"\n",
                cmd, rc, osz, ob, nsz, nb); } }
}

/* ---- RCEXEC: achar o COMMAND OBJECT e executa-lo -------------------------
 * card t_926a4937.  O executor da linha de comando do engine faz, depois de
 * parsear o nome (0x0080dd0d em sub_0080d9e1):
 *     mgr = [0x11d99d0]; obj = mgr->vt[0x18](&name, flags, 1, 0);
 *     obj->vt[0x14](args_text, args_len);  obj->vt[8]();
 * E' esse `obj` que realmente roda `admin.runlevel`.  Este probe faz
 * exatamente essas tres chamadas -- sem depender do parser de linha do
 * console -- e loga o objeto e a vtable para o caso de nao existir.
 *   RCEXEC="admin.runlevel" / RCEXEC_ARGS="seaside_skirmish gpm_tut"  */
static uint32_t guest_call_this(CPU *c, uint32_t fn, uint32_t this_, const uint32_t *args, int nargs){
    CPU save = *c;
    uint32_t r;
    c->esp -= 0x40u;
    for (int i = nargs - 1; i >= 0; i--) PUSH32(args[i]);
    PUSH32(0x004947c0u);                      /* retorno de mentira */
    c->ecx = this_;
    DISPATCH_CALL(c, fn);
    r = c->eax;
    *c = save;
    return r;
}
/* (card t_6473688a) chamada de funcao guest a partir do corpo liftado do laco
 * de frame (sub_00401078_full.c): VIEWPUSH usa isto para chamar 0x4880dd. */
uint32_t bfh_gcall(CPU *c, uint32_t fn, uint32_t this_, const uint32_t *args, int nargs){
    return guest_call_this(c, fn, this_, args, nargs);
}
static void guest_cmd_do(CPU *c, const char *name, const char *args){
    extern void bfh_str_build(uint32_t, const char *, uint32_t);
    uint32_t mgr = mem_is_committed(0x11d99d0u) ? MR32(0x11d99d0u) : 0;
    if (!mgr || !mem_is_committed(mgr) || !mem_is_committed(mgr + 4u)){
        fprintf(stderr, "[rcexec] command manager invalido ([0x11d99d0]=0x%08x)\n", mgr); return; }
    uint32_t mvt = MR32(mgr);
    fprintf(stderr, "[rcexec] mgr=0x%08x vt=0x%08x [+8]=0x%08x [+14]=0x%08x [+18]=0x%08x\n",
            mgr, mvt,
            mvt && mem_is_committed(mvt+8u) ? MR32(mvt+8u) : 0,
            mvt && mem_is_committed(mvt+0x14u) ? MR32(mvt+0x14u) : 0,
            mvt && mem_is_committed(mvt+0x18u) ? MR32(mvt+0x18u) : 0);
    if (!mvt || !mem_is_committed(mvt + 0x18u)) return;
    uint32_t scratch = (c->esp - 0x400u) & ~0x0fu;
    uint32_t ns = scratch;                    /* std::string: nome */
    bfh_str_build(ns, name, (uint32_t)strlen(name));
    uint32_t a[4]; a[0] = ns; a[1] = 0; a[2] = 1; a[3] = 0;
    uint32_t obj = guest_call_this(c, MR32(mvt + 0x18u), mgr, a, 4);
    fprintf(stderr, "[rcexec] findCommand(\"%s\") -> obj=0x%08x\n", name, obj);
    if (!obj || !mem_is_committed(obj)) return;
    uint32_t ovt = MR32(obj);
    fprintf(stderr, "[rcexec] obj vt=0x%08x [+8]=0x%08x [+0x14]=0x%08x\n", ovt,
            ovt && mem_is_committed(ovt+8u) ? MR32(ovt+8u) : 0,
            ovt && mem_is_committed(ovt+0x14u) ? MR32(ovt+0x14u) : 0);
    { uint32_t alen = (uint32_t)strlen(args);
      uint32_t atxt = scratch + 0x80u;
      memcpy((void *)(GMEM_ + atxt), args, alen);
      if (ovt && mem_is_committed(ovt + 0x14u) && MR32(ovt + 0x14u)){
          uint32_t aa[2]; aa[0] = atxt; aa[1] = alen;
          uint32_t rr = guest_call_this(c, MR32(ovt + 0x14u), obj, aa, 2);
          fprintf(stderr, "[rcexec] setArgs(\"%s\", %u) -> 0x%08x\n", args, alen, rr); }
      if (ovt && mem_is_committed(ovt + 8u) && MR32(ovt + 8u)){
          uint32_t rr = guest_call_this(c, MR32(ovt + 8u), obj, 0, 0);
          fprintf(stderr, "[rcexec] execute() -> 0x%08x\n", rr); } }
}

/* ---- CMDMAP: despeja o mapa de comandos do Console ----------------------
 * card t_926a4937.  O Console (0x11dbd10) guarda, por escopo, um std::map de
 * nomes -> objeto de comando (0x8090a5/0x80922f iteram esses mapas; nos
 * medimos o layout do no': _Left +0, _Parent +4, _Right +8, _Myval +0xc ->
 * key std::string em +0xc (_Bx +4, _Mysize +0x14, _Myres +0x18) e valor em
 * +0x28).  Isto imprime as chaves e os 4 primeiros dwords do valor, para
 * achar o objeto de `admin.runlevel` e a vtable que o executa. */
static void cmdmap_walk(uint32_t node, uint32_t head, int *shown, int maxn){
    if (!node || node == head || !mem_is_committed(node)) return;
    if (*shown >= maxn) return;
    cmdmap_walk(MR32(node), head, shown, maxn);                 /* _Left */
    if (*shown < maxn && mem_is_committed(node + 0x2cu)){
        uint32_t ks = node + 0xcu;
        uint32_t sz = MR32(ks + 0x14u), cap = MR32(ks + 0x18u);
        uint32_t dp = (cap >= 16u) ? MR32(ks + 4u) : ks + 4u;
        char b[64]; unsigned k = 0;
        if (sz > 48u) sz = 48u;
        for (; k < sz && mem_is_committed(dp + k); k++){
            unsigned ch = MR8(dp + k);
            b[k] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
        b[k] = 0;
        fprintf(stderr, "[cmdmap] \"%s\" val: %08x %08x %08x %08x\n", b,
                MR32(node+0x28u), MR32(node+0x2cu), MR32(node+0x30u), MR32(node+0x34u));
        (*shown)++;
    }
    cmdmap_walk(MR32(node + 8u), head, shown, maxn);             /* _Right */
}
static void cmdmap_dump(void){
    { uint32_t reg = 0x117657cu;            /* o registry que 0x4947ba consulta */
      fprintf(stderr, "[cmdmap] REG 0x117657c:");
      for (int k = 0; k < 10; k++) fprintf(stderr, " +%02x=%08x", 4*k,
          mem_is_committed(reg + 4u*(uint32_t)k) ? MR32(reg + 4u*(uint32_t)k) : 0u);
      fprintf(stderr, "\n");
      { uint32_t b = MR32(reg+4u), e = MR32(reg+8u);
        if (b && e > b && mem_is_committed(b)){
            uint32_t n = (e - b) / 0x1cu;
            fprintf(stderr, "[cmdmap] REG nomes n=%u\n", n);
            for (uint32_t k = 0; k < n && k < 100; k++){
                uint32_t en = b + 0x1cu*k; if (!mem_is_committed(en + 0x1cu)) break;
                uint32_t sz = MR32(en+0x14u), cap = MR32(en+0x18u);
                uint32_t dp = (cap >= 16u) ? MR32(en+4u) : en+4u;
                char bb[40]; unsigned q = 0; if (sz > 32u) sz = 32u;
                for (; q < sz && mem_is_committed(dp+q); q++){ unsigned ch = MR8(dp+q);
                    bb[q] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
                bb[q] = 0;
                if (!strcmp(bb, "admin.runlevel") || k < 3)
                    fprintf(stderr, "[cmdmap] REG[%u] = \"%s\"\n", k, bb); } } } }
    uint32_t con = mem_is_committed(0x112fe80u) ? MR32(0x112fe80u) : 0;
    if (!con){ fprintf(stderr, "[cmdmap] console invalido\n"); return; }
    fprintf(stderr, "[cmdmap] console=0x%08x escopos(+0x8b8)=%d\n", con, (int)MR32(con+0x8b8u));
    { uint32_t m1b = MR32(con+4u), m1e = MR32(con+8u), m2b = MR32(con+0x14u), m2e = MR32(con+0x18u);
      fprintf(stderr, "[cmdmap] con+4=0x%08x con+8=0x%08x (n=%u de 0x1c) | con+0x14=0x%08x con+0x18=0x%08x (n=%u)\n",
              m1b, m1e, (m1e>m1b)?(m1e-m1b)/0x1cu:0u, m2b, m2e, (m2e>m2b)?(m2e-m2b)/4u:0u);
      for (int k = 0; k < 6 && m1b && mem_is_committed(m1b + 0x1cu*(uint32_t)k); k++){
          uint32_t e = m1b + 0x1cu*(uint32_t)k;
          uint32_t sz = MR32(e+0x14u), cap = MR32(e+0x18u);
          uint32_t dp = (cap >= 16u) ? MR32(e+4u) : e+4u;
          char b[48]; unsigned q = 0;
          if (sz > 40u) sz = 40u;
          for (; q < sz && mem_is_committed(dp+q); q++){ unsigned ch = MR8(dp+q);
              b[q] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
          b[q] = 0;
          fprintf(stderr, "[cmdmap] name[%d]=\"%s\"  m2[%d]=0x%08x\n", k, b, k,
                  (m2b && mem_is_committed(m2b + 4u*(uint32_t)k)) ? MR32(m2b + 4u*(uint32_t)k) : 0u); } }
    for (int s = 0; s < 4; s++){
        uint32_t base = con + 0x2f0u + (uint32_t)s * 0x94u;
        uint32_t head = mem_is_committed(base) ? MR32(base) : 0;
        if (!head || !mem_is_committed(head)) continue;
        int shown = 0;
        fprintf(stderr, "[cmdmap] --- escopo %d head=0x%08x ---\n", s, head);
        cmdmap_walk(MR32(head + 4u), head, &shown, 120);
        fprintf(stderr, "[cmdmap] %d entradas\n", shown);
    }
}

/* ---- AUTOHOST=1: chamar BF2Engine::startTutorial sem a UI -----------------
 * card t_99a31d03.  Medido (VTDBG): o loop do engine 0x40246b chama o
 * dispatcher sub_00401078 (`mov ecx,edi; call 0x401078`) com ecx=0x1003ebf0,
 * cujo [0] e' o objeto 0x1003ec00 -- e o corpo do dispatcher faz `mov esi,ecx`
 * com ecx = *(arg) (0x401d47), entao o `mov ecx,esi` do case 0x410610 entrega
 * **0x1003ec00** como `this` de startTutorial 0x40acff.  Esse ponteiro e' de
 * heap e muda de execucao para execucao, por isso ele e' capturado aqui, na
 * entrada do dispatcher, e o call sai numa thread guest nova (o mesmo mecanismo
 * de GUESTCALL).  A thread do engine fica bloqueada enquanto o call roda: o
 * dispatcher devolve false na primeira entrada (byte [this+0x48] != 0) e o loop
 * apagaria o objeto no teardown se continuasse. */
/* ====================================================================== */
/* FORCEJOIN (card t_1bbb0b32) -- ligar o ramo de CLIENTE do start-game     */
/* ====================================================================== */
/* Medido (R68): tutorialStart -> hostServer -> 0x408d3b devolve al=0 e
 * [0x116e390]=0 neste build, porque o hostServer liga o setting "GSIsServer"
 * e o start-game escolhe o ramo de SERVIDOR (GameServer::start com maplist
 * vazia -> 0).  O ramo de CLIENTE esta' inteiro no exe e nunca roda:
 *
 *   0x408e9a  le "GSIsServer" (bool, default 0) pela SettingsRepository
 *   0x409093  ramo cliente:
 *       Key "Game" {id1=0x1d4c0, id2=0x1d8ab dice.bf.gameClient, dest=0x116e390}
 *       -> registry vt+0x40 (0x8606df) que chama o factory 0x44ea9a
 *       -> [0x116e390]->vt+0x14 (GameClient::init)
 *       -> [0x116e390]->vt+0xc(0x1d4c2)  = interface de cliente
 *       -> vt+0x1c(GSJoinAddress, GSPort, GSPassword, 5.0f, punkbuster)
 *
 * FORCEJOIN=1 faz o getter de bool (vt+0x50 -> 0x8570dc) responder 0 para
 * "GSIsServer" -- inclusive depois de o hostServer gravar 1 -- e
 * FORCEJOIN_AT=<dispatches> chama 0x408d3b UMA vez com this = BF2Engine
 * (0x0115ca84, medido no R41: 0x1003ec00), na thread do guest/GIL.
 * FORCEJOIN_DBG=1 loga as chaves lidas pelo getter.
 * Knobs desligados por padrao. */
static int fj_on(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("FORCEJOIN"); v = (e && *e && *e != '0'); }
    return v;
}
/* Fase do dois-estagios (FORCEJOIN_SRV=1): 1 = quer o ramo SERVIDOR
 * (GSIsServer=1, inicializa a camada de rede e o listener do 18567),
 * 0 = quer o ramo CLIENTE (GSIsServer=0, o join de verdade). */
static int g_fj_want_server = 0;
/* FORCEJOIN_HOLD=1: comeca SEM interceptar GSIsServer (deixa o startTutorial/
 * hostServer rodar o ramo de servidor natural e inicializar a rede); o
 * intercept so' liga quando a fase CLIENTE dispara.
 *
 * (card t_ad424024) O default passou a ser 0: com o getter respondendo
 * GSIsServer=0 (e GSJoinAddress="127.0.0.1") desde o boot, o front end Flash
 * larga o caminho de MENU e vai direto ao join -- medido: 0 `[gl] present` em
 * 45 s, contra 9 presents/540 frames do mesmo binario sem FORCEJOIN.  A
 * interceptacao agora so' existe na janela da chamada de 0x408d3b (quem lê os
 * getters e' o proprio start-game), e o front end volta a desenhar. */
static int g_fj_active = 0;
/* (card t_283f7bbd) janela SERVIDOR para uma chamada de 0x408d3b em thread
 * guest separada (GUESTCALL_SRV=1 em win32_guestcall_arm). */
static void fj_srv_window(int on){
    static int saved_srv, saved_act, armed;
    if (on){ saved_srv = g_fj_want_server; saved_act = g_fj_active;
             g_fj_want_server = 1; g_fj_active = 1; armed = 1; }
    else if (armed){ g_fj_want_server = saved_srv; g_fj_active = saved_act; armed = 0; }
}
static int fj_dbg(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("FORCEJOIN_DBG"); v = (e && *e && *e != '0'); }
    return v;
}
/* MSVCP90 std::string: _Bx em +4 (16 B inline), _Mysize +0x14, _Myres +0x18 */
static int fj_str(uint32_t p, char *out, size_t on){
    out[0] = 0;
    if (!p || !mem_is_committed(p) || !mem_is_committed(p + 0x1bu)) return 0;
    uint32_t sz = MR32(p + 0x14u), cap = MR32(p + 0x18u);
    if (cap > 0x2000u || sz > cap) return 0;
    uint32_t d = (cap >= 16u) ? MR32(p + 4u) : p + 4u;
    if (!mem_is_committed(d) || !mem_is_committed(d + sz)) return 0;
    unsigned q = 0;
    for (; q < sz && (size_t)q + 1u < on; q++){
        unsigned ch = MR8(d + q); out[q] = (ch >= 32 && ch < 127) ? (char)ch : '?';
    }
    out[q] = 0;
    return 1;
}
typedef void (*fj_fn)(CPU *);
static fj_fn g_fj_bool_orig, g_fj_int_orig, g_fj_str_orig;
static uint32_t g_fj_scratch;      /* 0x100 B do guest: byte/int devolvidos */

static void fj_bool_get(CPU *c){   /* 0x8570dc: (key, default*) -> bool*, ret 8 */
    uint32_t key = MR32(c->esp + 4u), def = MR32(c->esp + 8u);
    char k[64];
    if (fj_on() && g_fj_active && fj_str(key, k, sizeof k)){
        if (!strcmp(k, "GSIsServer")){
            uint32_t p = g_fj_scratch + 4u;
            MR8(p) = g_fj_want_server ? 1 : 0;
            if (fj_dbg()) fprintf(stderr, "[forcejoin] get bool \"%s\" -> %u (fase srv=%d)\n", k, MR8(p), g_fj_want_server);
            c->eax = p;
            c->eip = MR32(c->esp); c->esp += 12u;      /* ret 8 */
            return;
        }
        if (fj_dbg()) fprintf(stderr, "[forcejoin] get bool \"%s\" (def=0x%08x)\n", k, def);
    }
    if (g_fj_bool_orig) g_fj_bool_orig(c);
}
static void fj_int_get(CPU *c){    /* 0x85709c: (key, default*) -> int*, ret 8 */
    uint32_t key = MR32(c->esp + 4u);
    char k[64];
    if (fj_on() && fj_dbg() && fj_str(key, k, sizeof k))
        fprintf(stderr, "[forcejoin] get int \"%s\"\n", k);
    if (g_fj_int_orig) g_fj_int_orig(c);
}
/* 0x8570cc: (key, std::string* default) -> std::string*, ret 8.
 * MEDIDO (R68): o getter devolve a entrada do settings, que existe e esta'
 * VAZIA -> o 0x408d3b monta ":18567" (endereco vazio).  Com FORCEJOIN o
 * default do proprio chamador ("127.0.0.1", literal 0xd29934) e' a resposta. */
static void fj_str_get(CPU *c){
    uint32_t key = MR32(c->esp + 4u), def = MR32(c->esp + 8u);
    char k[80];
    if (fj_on() && g_fj_active && fj_str(key, k, sizeof k)){
        if (!strcmp(k, "GSJoinAddress")){
            /* MEDIDO: devolver o proprio `default` do chamador nao serve -- o
             * caller DESTROI o temporario logo depois do get (0x4091e4 chama
             * o dtor de ebp+0x20), e o buffer inline chega ao join com os 4
             * primeiros bytes zerados ("\0\0\0\0" + "0.0.1", medido).  A
             * resposta vai para um std::string nosso no scratch. */
            char v[80]; uint32_t dst = g_fj_scratch + 0x100u;
            extern void bfh_str_build(uint32_t, const char *, uint32_t);
            if (!fj_str(def, v, sizeof v) || !v[0]) snprintf(v, sizeof v, "127.0.0.1");
            bfh_str_build(dst, v, (uint32_t)strlen(v));
            if (fj_dbg()) fprintf(stderr, "[forcejoin] get string \"GSJoinAddress\" key=0x%08x def=0x%08x \"%s\" -> devolve 0x%08x\n", key, def, v, dst);
            c->eax = dst;
            c->eip = MR32(c->esp); c->esp += 12u;      /* ret 8 */
            return;
        }
        if (fj_dbg()){ char v[80]; fj_str(def, v, sizeof v);
                       fprintf(stderr, "[forcejoin] get string \"%s\" -> \"%s\"\n", k, v); }
    }
    if (g_fj_str_orig) g_fj_str_orig(c);
}
/* 0x4f2678 = GameClient::join(address, port, password, 5.0f, punkbuster)
 * (vt+0x1c do subobjeto this+0xa8; vtable 0xd6fca4).  MEDIDO (R68): com
 * FORCEJOIN o 0x408d3b chega ATE' aqui -- args certos (addr="127.0.0.1",
 * port=18567, pass="", 5.0f) -- e a funcao devolve 0 no PRIMEIRO teste,
 * `cmpl $0,0x1c(%esi)`: o objeto de conexao do cliente ja' existe.  Este
 * wrapper nomeia esse objeto; FORCEJOIN_ZERO=1 zera o campo antes de chamar
 * o corpo (o join entao cria o NetClient de verdade: 0x82b60b). */
static fj_fn g_fj_join_orig;
static void fj_join(CPU *c){
    uint32_t self = c->ecx;
    uint32_t conn = (self && mem_is_committed(self + 0x1fu)) ? MR32(self + 0x1cu) : 0;
    char a1[80], a3[80]; a1[0] = a3[0] = 0;
    if (self && mem_is_committed(self)) { fj_str(MR32(c->esp + 4u), a1, sizeof a1);
                                          fj_str(MR32(c->esp + 0xcu), a3, sizeof a3); }
    { uint32_t vt = (conn && mem_is_committed(conn)) ? MR32(conn) : 0;
      uint32_t ap = MR32(c->esp + 4u);
      uint32_t mgr = (mem_is_committed(0x11fd0acu)) ? MR32(0x11fd0acu) : 0;
      uint32_t mvt = (mgr && mem_is_committed(mgr)) ? MR32(mgr) : 0;
      uint32_t mfn = (mvt && mem_is_committed(mvt + 0xa4u)) ? MR32(mvt + 0xa0u) : 0;
      char raw[64]; int rn = 0;
      if (ap && mem_is_committed(ap + 0x1fu)){ for (int i = 0; i < 24; i++) rn += snprintf(raw+rn, sizeof raw - (size_t)rn, "%02x", MR8(ap+(uint32_t)i)); }
      else snprintf(raw, sizeof raw, "(nao mapeado)");
      fprintf(stderr, "[forcejoin] join self=0x%08x conn=0x%08x vt=0x%08x mgr=0x%08x mvt=0x%08x mgr+a0=0x%08x addrptr=0x%08x raw=%s addr=\"%s\" port=%u pass=\"%s\"\n",
              self, conn, vt, mgr, mvt, mfn, ap, raw, a1, MR32(c->esp + 8u), a3); }
    { static int zr = -1;
      if (zr < 0){ const char *e = getenv("FORCEJOIN_ZERO"); zr = (e && *e && *e != '0'); }
      if (zr && conn){ fprintf(stderr, "[forcejoin]   zerando conn (+0x1c) para o join criar o NetClient\n");
                       MR32(self + 0x1cu) = 0; } }
    if (g_fj_join_orig) g_fj_join_orig(c);
    fprintf(stderr, "[forcejoin] join -> eax=0x%08x (+0x1c agora=0x%08x)\n",
            c->eax, (self && mem_is_committed(self + 0x1fu)) ? MR32(self + 0x1cu) : 0);
}
static fj_fn g_fj_conn_orig;
static void fj_conn(CPU *c){     /* 0x82c4db = NetClient::connect (vt+0x14, 0xe6c434) */
    char a1[80]; a1[0] = 0;
    uint32_t self0 = c->ecx;
    fj_str(MR32(c->esp + 4u), a1, sizeof a1);
    { uint32_t ad0 = (self0 && mem_is_committed(self0 + 0xbfu)) ? MR32(self0 + 0xbcu) : 0;
      uint32_t st0 = (ad0 && mem_is_committed(ad0 + 0xa3u)) ? MR32(ad0 + 0xa0u) : 0xdeadbeefu;
      uint32_t b80 = (self0 && mem_is_committed(self0 + 0xbbu)) ? MR32(self0 + 0xb8u) : 0xdeadbeefu;
      fprintf(stderr, "[forcejoin] NetClient::connect ret=0x%08x self=0x%08x vt=0x%08x addr=\"%s\" port=%u a3=%u a4=0x%08x a5=0x%08x ENTRADA: +=0xbc 0x%08x adapter+0xa0=%u +0xb8=%u\n",
            MR32(c->esp), c->ecx, (c->ecx && mem_is_committed(c->ecx)) ? MR32(c->ecx) : 0,
            a1, MR32(c->esp + 8u), MR32(c->esp + 0xcu), MR32(c->esp + 0x10u), MR32(c->esp + 0x14u),
            ad0, st0, b80); }
    { char w[160]; int r = 0;
      for (int i = 0; i < 8; i++) r += snprintf(w + r, sizeof w - (size_t)r, " %08x", MR32(c->esp + 4u + 4u*(uint32_t)i));
      fprintf(stderr, "[forcejoin] connect stack:%s\n", w); }
    { uint32_t nm = mem_is_committed(0x11d99ecu) ? MR32(0x11d99ecu) : 0;
      uint32_t nvt = (nm && mem_is_committed(nm)) ? MR32(nm) : 0;
      uint32_t nfn = (nvt && mem_is_committed(nvt + 0x14u)) ? MR32(nvt + 0x10u) : 0;
      fprintf(stderr, "[forcejoin] netmgr [0x11d99ec]=0x%08x vt=0x%08x vt+0x10=0x%08x\n", nm, nvt, nfn); }
    if (g_fj_conn_orig) g_fj_conn_orig(c);
    { uint32_t s2 = self0;
      uint32_t ad = (s2 && mem_is_committed(s2 + 0xbfu)) ? MR32(s2 + 0xbcu) : 0;
      uint32_t st = (ad && mem_is_committed(ad + 0xa3u)) ? MR32(ad + 0xa0u) : 0xdeadbeefu;
      uint32_t a8 = (s2 && mem_is_committed(s2 + 0xd7u)) ? MR32(s2 + 0xd8u) : 0;
      uint32_t b8 = (s2 && mem_is_committed(s2 + 0xbbu)) ? MR32(s2 + 0xb8u) : 0xdeadbeefu;
      uint32_t b4 = (s2 && mem_is_committed(s2 + 0xb7u)) ? MR8(s2 + 0xb4u) : 0xff;
      fprintf(stderr, "[forcejoin] NetClient::connect -> eax=0x%08x  estado: +0xbc(adapter)=0x%08x adapter+0xa0=%u +0xd8(addr)=0x%08x +0xb8=%u +0xb4=%u\n",
              c->eax, ad, st, a8, b8, b4); }
}
/* --- 0x82bfa5 NetClient::connectStep: alvo de chamada DIRETA (card t_45f49459)
 * `0x82c4db` (NetClient::connect) chama 0x82bfa5 com um `call` DIRETO
 * (`e8 a1 fa ff ff` em 0x82c4ff), entao dispatch_patch NUNCA o intercepta --
 * foi por isso que o wrapper fj_conn2 do R68 nao imprimiu nada.  O corpo
 * liftado chega aqui porque build_f3d.sh renomeia sub_0082bfa5 ->
 * sub_0082bfa5_lifted em shard_0012.o: todo call-site (o direto e a fntab)
 * cai neste wrapper.
 *
 * Estatico (objdump): 0x82bfa5 tem DUAS saidas `push 4` e uma `push 6`:
 *   0x82c066  push 4 -> createAddr (netmgr->vt+0x10, 0x82c04c) devolveu 0
 *   0x82c0bc  push 4 -> [NetClient+0xb8] <= 0 no teste de 0x82c098
 *   0x82c105  push 6 -> o montador de pacote 0x82b82f falhou (0x82b9e0)
 * e a saida NORMAL e' 0x12 (18).  E 0x82c4db FICA EM LOOP enquanto for 18:
 *   82c4de  cmpb $0,0x10(ebp)     ; arg3 (retry/punkbuster) != 0 -> laco
 *   82c4ff  call 0x82bfa5 ; 82c506 cmp $0x12,esi ; 82c509 je 0x82c4e8
 * O primeiro passo cria o endereco e MANDA o pacote (0x82c0ec chama 0x82b82f,
 * que em 0x82b9cb faz `call *0x8(vt)` do objeto de endereco = o envio) e
 * POLLA o recv (0x82c110 -> `call *0xc(vt)` com 0x5c0 bytes); cada volta
 * seguinte cai em 0x82bfc5/0x82bfce (adaptador ja' ligado) e [NetClient+0xb8],
 * que nasce 3, vai sendo decrementado em 0x82c1b8 a cada estouro de timeout.
 * Knobs: NCDBG=1 (log por chamada), NCSEND=1 (hook do envio/recepcao do
 * objeto de endereco + hexdump do datagrama). */
void sub_0082bfa5_lifted(CPU *c);
extern fj_fn guest_fn_at_addr(uint32_t);
void dispatch_patch(uint32_t, fj_fn);
static uint32_t g_nc_addr_n;                 /* chamadas de createAddr medidas */
static uint32_t nc_dw(uint32_t b, uint32_t o){
    return (b && mem_is_committed(b + o)) ? MR32(b + o) : 0xdeadbeefu;
}
static void nc_hex(const char *tag, uint32_t p, uint32_t n){
    uint32_t m = n > 320u ? 320u : n, i;
    fprintf(stderr, "[nc] %s buf=0x%08x len=%u", tag, p, n);
    for (i = 0; i < m; i++){
        if (!(i & 15u)) fprintf(stderr, "\n[nc]  %04x:", i);
        fprintf(stderr, " %02x", mem_is_committed(p + i) ? MR8(p + i) : 0xee);
    }
    fprintf(stderr, "%s\n", (n > m) ? " ...(truncado)" : "");
}
static int g_nc_on;                          /* instrumentacao ligada */
static uint32_t net_guest_call(CPU *c, uint32_t addr, uint32_t ecx, int nargs, const uint32_t *args);
static void nett_transport_install(CPU *c);   /* card t_049ea7d0 (NETTRANSPORT) */
static void tx_drive_tick(CPU *c);            /* card t_049ea7d0: tick 0x8ed509 */

/* (card t_b30e778d) O laco do NetClient::connect (0x82bfa5) chama o recv do
 * STEP (vt+0xc = 0x787a22, nc_recv_hook) em cada volta, mas o tick do
 * transporte (0x8ed509 -> transport->vt[0x20] = pump -> 0x8eaf51 -> dispatch)
 * so' era dirigido do OUTRO recv (vt+0x10 = 0x787a10, nc_recv2_hook).  Medido
 * no R85C (NETTICKRECV ausente): os tipos 3 e 5 enviados em +63,1 s/+64,1 s
 * chegaram ao socket e NUNCA foram despachados -- enquanto o laco do connect
 * roda, o pump nao roda.  NETTICKRECV=1 dirige o tick AQUI tambem, e somente
 * quando ha datagrama pendente no socket do transporte (MSG_PEEK), para nao
 * pagar uma chamada guest por volta do laco.  Knob OFF por padrao. */
static int tx_rx_pending(void);
static void nc_tick_if_pending(CPU *c){
    static int on = -1;
    if (on < 0) on = getenv("NETTICKRECV") ? atoi(getenv("NETTICKRECV")) : 0;
    if (!on) return;
    if (tx_rx_pending()) tx_drive_tick(c);
}
static uint32_t g_netop_conn8;
static uint32_t g_nc_send_a, g_nc_recv_a;
static fj_fn g_nc_send_o, g_nc_recv_o;
/* Destino medido do connect (arg1/arg2 de 0x82bfa5). */
static char     g_nc_ip[64] = "127.0.0.1";
static uint32_t g_nc_port   = 18567;
/* NCSEND=2: o envio do proprio jogo e' INERTE (0x7877d1 -> 0x787765 devolve 0
 * porque o singleton 0x11fcce0 esta' nulo: nenhum transporte de cliente), entao
 * a HLE faz o datagrama sair por um socket UDP de verdade -- e' o que prova o
 * primeiro pacote do cliente na 18567 (pcap).  NCSEND=3: tambem devolve o que
 * chegar nesse socket para o recv do jogo (o "np_deliver" do lado cliente). */
static int g_nc_bridge, g_nc_rx, g_nc_fd = -1;
/* (card t_51ab1fc5) NCNOSEND=1: o send do NetClient sai SO' pela ponte.
 * Medido na R98D/E: com NETTRANSPORT=1 o caminho do PROPRIO jogo tambem manda
 * (conn->vt -> 0x8e5aae -> nosso transporte), entao o 78 B do connect saia
 * DUAS vezes (porta do transporte e porta da ponte) e o servidor respondia o
 * CHALLENGE nas duas -- a copia que entrava pelo transporte ia para a FILA GM
 * e o dispatch lia "TYPE 0xc2" (0x42|0x80) e escrevia "Dropped packet because
 * of invalid packet type", atropelando o roteiro (full mesh / join complete).
 * Com NCNOSEND o transporte HLE nao faz sendto enquanto a ponte esta' enviando. */
static int g_nc_suppress;

static void nc_bridge_open(void){
    if (g_nc_fd >= 0) return;
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return;
    { struct sockaddr_in a; memset(&a, 0, sizeof a);
      a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY); a.sin_port = 0;
      if (bind(fd, (struct sockaddr *)&a, sizeof a) != 0){ close(fd); return; } }
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
    g_nc_fd = fd;
    { struct sockaddr_in a; socklen_t sl = sizeof a;
      if (getsockname(fd, (struct sockaddr *)&a, &sl) == 0)
          fprintf(stderr, "[nc] bridge socket fd=%d local=%s:%u -> %s:%u\n", fd,
                  inet_ntoa(a.sin_addr), ntohs(a.sin_port), g_nc_ip, g_nc_port); }
}
static int g_ncsbt = -1;
static void nc_send_bt(CPU *c, uint32_t len){
    uint32_t ebp = c->ebp, i;
    if (g_ncsbt < 0) g_ncsbt = getenv("NCSBT") ? atoi(getenv("NCSBT")) : 0;
    if (!g_ncsbt) return;
    fprintf(stderr, "[sendbt] len=%u ret=0x%08x ebp=0x%08x ebpchain:", len, MR32(c->esp), ebp);
    for (i = 0; i < 18u && ebp && mem_is_committed(ebp); i++){
        uint32_t ra = MR32(ebp + 4u), nxt = MR32(ebp);
        fprintf(stderr, " 0x%08x", ra);
        if (nxt <= ebp) break;
        ebp = nxt;
    }
    fprintf(stderr, "\n");
}
static void nc_send_hook(CPU *c){            /* objeto de endereco, vt+0x8 */
    uint32_t buf = MR32(c->esp + 4u), len = MR32(c->esp + 8u);
    nc_send_bt(c, len);
    /* (card t_66db0ab8) quem manda os 2 B do respondedor no laco? */
    if (len == 2){ static int k; if (k == 6){ extern void guest_backtrace(CPU*, int);
        fprintf(stderr, "[nc] backtrace do SEND de 2 B (laco de 74 xx):\n");
        guest_backtrace(c, 18); } k++; }
    fprintf(stderr, "[nc] SEND target=0x%08x this=0x%08x vt=0x%08x buf=0x%08x len=%u"
                    " singleton[0x11fcce0]=0x%08x\n",
            g_nc_send_a, c->ecx, nc_dw(c->ecx, 0), buf, len, nc_dw(0x11fcce0u, 0));
    /* (card t_0c179675) o estado do CAMINHO do send no instante da chamada: o
     * adapter 0x7877d1 pega a conexao pelo gate (0x787765 -> [hub+0xb8]->vt[0x34]
     * = [hub+0xb8] -> vt[0x24] = 0x8b988c) e, com [conn+0x18] == 0, manda por
     * conn->vt[0x34] (0x8e9eb3) -> conn->vt[0xac] (0x8e5aae), que exige
     * [conn+0x164] (o socket/transporte criado por 0x8edcc7) != 0. */
    { uint32_t hub2 = nc_dw(0x11fcce0u, 0), gm2 = hub2 ? nc_dw(hub2, 0xb8u) : 0;
      uint32_t c8 = gm2 ? nc_dw(gm2, 0x1e8u) : 0, raw2 = c8 ? c8 - 8u : 0;
      uint32_t gate = 0;
      if (gm2 && guest_fn_at_addr(0x008b988cu)) gate = net_guest_call(c, 0x008b988cu, gm2, 0, 0);
      fprintf(stderr, "[nc] SEND caminho: gm=0x%08x conn8=0x%08x estado=%u [conn+0x18]=%u"
                      " [+0xc4]=0x%08x | GATE=0x%08x | raw(conn8-8)=0x%08x"
                      " [+0x164](raw=base errada)=0x%08x"
                      " [+0x164](conn8, o CAMPO DO TRANSPORTE)=0x%08x"
                      " +0xcc=0x%08x +0xd0=0x%08x +0x169=%u\n",
              gm2, c8, c8 ? nc_dw(c8, 0x14u) : 0, c8 ? (unsigned)MR8(c8 + 0x18u) : 0,
              c8 ? nc_dw(c8, 0xc4u) : 0, gate, raw2,
              raw2 ? nc_dw(raw2, 0x164u) : 0, c8 ? nc_dw(c8, 0x164u) : 0,
              raw2 ? nc_dw(raw2, 0xccu) : 0,
              raw2 ? nc_dw(raw2, 0xd0u) : 0,
              raw2 ? (unsigned)MR8(raw2 + 0x169u) : 0); }
    nett_transport_install(c);   /* card t_049ea7d0: [conn+0x164] antes do 1o send */
    nc_hex("send", buf, len);
    { static int ns = -1;
      if (ns < 0) ns = getenv("NCNOSEND") ? atoi(getenv("NCNOSEND")) : 0;
      g_nc_suppress = (ns && g_nc_bridge && len) ? 1 : 0;
      if (g_nc_suppress)
          fprintf(stderr, "[nc] NCNOSEND: o transporte HLE nao repete este datagrama (%u B)\n", len); }
    if (g_nc_send_o) g_nc_send_o(c);
    g_nc_suppress = 0;
    fprintf(stderr, "[nc] SEND -> eax=0x%08x (ret=0x%08x)\n", c->eax, MR32(c->esp));
    if (g_nc_bridge && len){
        nc_bridge_open();
        if (g_nc_fd >= 0){
            struct sockaddr_in a; memset(&a, 0, sizeof a);
            a.sin_family = AF_INET; a.sin_port = htons((unsigned short)g_nc_port);
            inet_aton(g_nc_ip, &a.sin_addr);
            ssize_t n = sendto(g_nc_fd, g_mem + buf, len, 0, (struct sockaddr *)&a, sizeof a);
            fprintf(stderr, "[nc] BRIDGE sendto(%s:%u, %u bytes) -> %s\n",
                    g_nc_ip, g_nc_port, len, n < 0 ? strerror(errno) : "ok");
        }
    }
}
/* (card t_0c179675) 0x787765 = "get connection" do NetClient.  O lift chama o
 * corpo DIRETO de 0x7877d8 (`PUSH32(0x7877dd); sub_00787765(c)` em
 * shard_0001.c), entao dispatch_patch/GTRACE nunca o interceptam: o R80 mediu
 * "0x787765 0x" com o gate ja' ABERTO por causa disso -- quem chamava o gate
 * (0x8b988c, ret=0x7877dd) era ESTA funcao.  build_f3d.sh renomeia o corpo e o
 * wrapper abaixo ocupa o nome; e' neutro sem NETCHAIN. */
void sub_00787765_lifted(CPU *c);
static unsigned g_nc765_n;
static int g_nc765_on = -1;
void sub_00787765(CPU *c){
    if (g_nc765_on < 0) g_nc765_on = getenv("NETCHAIN") ? 1 : 0;
    g_nc765_n++;
    if (g_nc765_on && g_nc765_n <= 24u){
        uint32_t hub = nc_dw(0x11fcce0u, 0), gm = hub ? nc_dw(hub, 0xb8u) : 0;
        uint32_t tr = hub, con = tr ? nc_dw(tr, 0xb8u) : 0;
        fprintf(stderr, "[send] 0x787765 ENTRADA #%u ret=0x%08x | hub=0x%08x"
                        " [hub+0xb8]=0x%08x (B[2]/GM) | B2 vt=0x%08x vt[0x34]=0x%08x"
                        " | [B2+0x1e8]=0x%08x\n",
                g_nc765_n, MR32(c->esp), hub, con, con ? nc_dw(con, 0) : 0,
                con ? nc_dw(nc_dw(con, 0), 0x34u) : 0, con ? nc_dw(con, 0x1e8u) : 0);
    }
    sub_00787765_lifted(c);
    if (g_nc765_on && g_nc765_n <= 24u)
        fprintf(stderr, "[send] 0x787765 SAIDA   #%u eax=0x%08x (o gate 0x8b988c)\n",
                g_nc765_n, c->eax);
}
/* (card t_54f5d2d9) O recv do PUMP (vt+0x10 = 0x787a10) e' substituido POR
 * INTEIRO por este hook: quando entrega datagrama ele NAO chama o original,
 * entao tem de emular o `ret 8` da funcao (pop do endereco de retorno + os 2
 * argumentos).  Sem isso a pilha do chamador fica 8 bytes baixa e o epilogo do
 * step restaura registrador do lugar errado (medido: esi=0x5c0 = o comprimento
 * do recv, ebx lixo, e o laco do pump passa a chamar dispatch_indirect(0) para
 * sempre -- `eip` cravado em 0x82c324).
 * ATENCAO: no vt+0xc (nc_recv_hook) o original e' chamado PRIMEIRO e ja faz o
 * pop; la nao se emula nada.  Foi medido: emular nos dois trava o connect. */
static void nc_ret8(CPU *c){ POP32(c->eip); c->esp += 8u; }
/* (card t_4489ed5d) NOMEAR o retorno 0 do recv do transporte.
 *
 * Desmontado do lift (0x787a22 -> 0x787830):
 *   ring = [this+0x28]
 *   if (ring[+4] == 0) return 0;                  <-- L_0078783c: ANEL VAZIO
 *   slot = ring[+0x10] + ring[+8] * 0x5e0         (0x5e0 = 0x20 + 1472)
 *   if (flag) this->vt[0x18](this, slot+4)
 *   n = copy(slot+0x20, buf, min(len, slot[0]))   (0x7b5cd3 -> 0x8ae82a)
 *   ring[+8] = (ring[+8]+1) % ring[0]; ring[+4]--;
 *   return n;
 * Logo o handler NAO valida pacote nenhum: ele COPIA o datagrama (ate 1472 B)
 * para o slot do anel e devolve quantos bytes copiou; 0 = nenhum datagrama
 * disponivel.  Este probe mostra o estado do anel e os bytes que ficaram no
 * buffer do chamador, o que separa "sem dado" de "pacote recusado". */
static void nc_ring_probe(const char *tag, uint32_t ths, uint32_t buf,
                          uint32_t len, uint32_t got){
    uint32_t ring = nc_dw(ths, 0x28u);
    uint32_t cap  = ring ? nc_dw(ring, 0x0u) : 0;
    uint32_t cnt  = ring ? nc_dw(ring, 0x4u) : 0;
    uint32_t idx  = ring ? nc_dw(ring, 0x8u) : 0;
    uint32_t base = ring ? nc_dw(ring, 0x10u) : 0;
    uint64_t slot = (base && idx < 0x1000u) ? (uint64_t)base + (uint64_t)idx * 0x5e0u : 0;
    unsigned i;
    fprintf(stderr, "[ncrecv] %s this=0x%08x ring=0x%08x cap=0x%08x cnt=0x%08x idx=0x%08x"
                    " base=0x%08x slot=0x%08llx slotcap=%u got=0x%08x len=%u | buf:",
            tag, ths, ring, cap, cnt, idx, base, (unsigned long long)slot,
            (unsigned)(slot ? nc_dw((uint32_t)slot, 0u) : 0), got, len);
    for (i = 0; i < 16u && i < len; i++)
        fprintf(stderr, " %02x", mem_is_committed(buf + i) ? MR8(buf + i) : 0xee);
    fprintf(stderr, "%s\n", len > 16u ? " ..." : "");
}
static int g_ncrecd = -1;
static void nc_recv_hook(CPU *c){            /* objeto de endereco, vt+0xc */
    uint32_t buf = MR32(c->esp + 4u), len = MR32(c->esp + 8u);
    if (g_ncrecd < 0) g_ncrecd = getenv("NCRECD") ? atoi(getenv("NCRECD")) : 0;
    if (g_nc_recv_o) g_nc_recv_o(c);
    if (g_ncrecd) nc_ring_probe("vt+0xc", c->ecx, buf, len, c->eax);
    if (g_nc_rx && g_nc_fd >= 0 && len){
        static uint8_t tmp[2048];
        struct sockaddr_in from; socklen_t fl = sizeof from;
        ssize_t n = recvfrom(g_nc_fd, tmp, sizeof tmp, 0, (struct sockaddr *)&from, &fl);
        if (n > 0){
            uint32_t m = ((uint32_t)n < len) ? (uint32_t)n : len;
            memcpy(g_mem + buf, tmp, m);
            fprintf(stderr, "[nc] RX from %s:%u %zd bytes (entregues %u ao jogo)\n",
                    inet_ntoa(from.sin_addr), ntohs(from.sin_port), n, m);
            nc_hex("rx", buf, m);
            c->eax = m;
            return;
        }
    }
    { uint32_t got = c->eax;          /* (card t_718a8c90) retorno do recv ORIGINAL */
      static int cnt = 0;
      if (cnt++ < 12 || (cnt % 1000000) == 0)
          fprintf(stderr, "[nc] RECV target=0x%08x this=0x%08x buf=0x%08x len=%u -> eax=0x%08x (#%d)\n",
                  g_nc_recv_a, c->ecx, buf, len, got, cnt);
      nc_tick_if_pending(c);
      /* (card t_718a8c90) net_guest_call NAO restaura eax: o tick 0x8ed509
       * deixava em c->eax o RETORNO DELE (um ponteiro de heap) e o step
       * (0x82c775 `mov ebx,eax`) o lia como comprimento do datagrama. */
      c->eax = got;
    }
}
/* (card t_f2ad6cc9) O RECV DO PUMP E' OUTRO SLOT.  Com a thread do NetClient
 * (entry 0x82c2b9) liftada, o laco dela chama NetClient::step (vt+0x38 =
 * 0x82c55c) uma vez por volta e o step le o datagrama em 0x82c772 com
 * `mov ecx,[esi+0xd8]; mov eax,[ecx]; push 0x5c0; push [esi+0xd4];
 * call [eax+0x10]` -- vt+0x10 = 0x787a10, que chama 0x787830 com flag=0.
 * O hook do R70 e' o vt+0xc = 0x787a22 (flag=1), que e' o recv do STEP do
 * connect.  Sao dois pontos de entrada do MESMO transporte (0x787830), e o
 * do pump nao estava coberto: sem este hook o datagrama do servidor nunca
 * chega em quem roda o protocolo (o step devolve 8 = "sem dados" e o laco
 * dorme 3 s).  Loop medido no NCWAIT=1: Wait(evento 0xa00005, 3000ms) ->
 * mutex 0xa00006 -> vt+0x38 -> ReleaseMutex, ~2 s por volta, sem recv. */
static uint32_t g_nc_recv2_a;
static fj_fn g_nc_recv2_o;
static void nc_recv2_hook(CPU *c){           /* objeto de endereco, vt+0x10 (flag=0) */
    uint32_t buf = MR32(c->esp + 4u), len = MR32(c->esp + 8u);
    if (g_ncrecd < 0) g_ncrecd = getenv("NCRECD") ? atoi(getenv("NCRECD")) : 0;
    if (g_ncrecd) nc_ring_probe("vt+0x10 PRE", c->ecx, buf, len, c->eax);
    if (g_nc_rx && g_nc_fd >= 0 && len){
        static uint8_t tmp[2048];
        struct sockaddr_in from; socklen_t fl = sizeof from;
        ssize_t n = recvfrom(g_nc_fd, tmp, sizeof tmp, 0, (struct sockaddr *)&from, &fl);
        if (n > 0){
            uint32_t m = ((uint32_t)n < len) ? (uint32_t)n : len;
            memcpy(g_mem + buf, tmp, m);
            fprintf(stderr, "[nc] RX from %s:%u %zd bytes (entregues %u ao jogo) [vt+0x10 pump]\n",
                    inet_ntoa(from.sin_addr), ntohs(from.sin_port), n, m);
            nc_hex("rx", buf, m);
            c->eax = m;
            nc_ret8(c);
            return;
        }
    }
    /* (card t_66db0ab8) SEM DATAGRAMA: o corpo do jogo devolve 0 e o Step
     * tratava isso como "recv OK com 0 bytes"; mas o parse do laco do "74 xx"
     * NAO vem daqui (medido R108A/R109A/R114A: pular o corpo nao para o laco).
     * Fica o valor de Winsock (SOCKET_ERROR) por correcao de semantica. */
    if (g_nc_recv2_o) g_nc_recv2_o(c);
    { /* (card t_718a8c90) A CAUSA DO LACO DE ~11,5k DATAGRAMAS/s:
       *  1) `net_guest_call` NAO restaura `c->eax`.  `tx_drive_tick` roda
       *     0x8ed509 no fim deste hook e deixava em eax o RETORNO do tick --
       *     um ponteiro de heap (medido 0x14872900, constante).
       *  2) o step 0x82c55c faz `call [eax+0x10]` (0x82c772), `mov ebx,eax`
       *     (0x82c775), `test ebx,ebx; jg 0x82c64f` (0x82c779).  Com o
       *     ponteiro, o `jg` cai SEMPRE no parse, que reinicializa o reader
       *     (0x81408c) com `len = ponteiro` -> nbits lixo (0xA43B0000) e
       *     re-le o buffer VELHO (o CHALLENGE de 7 B): classe 2 -> handler
       *     0x82bec6 -> respondedor 0x82b363 manda `74 xx` de novo, dentro do
       *     MESMO step (o `jg` volta para 0x82c64f), para sempre.
       * O valor de retorno tem de ser o do recv: comprimento copiado pelo
       * corpo do jogo (0 = anel vazio) ou SOCKET_ERROR. */
      uint32_t got = g_nc_recv2_o ? c->eax : 0u;
      if (got == 0u || got > len) got = 0xFFFFFFFFu;
      c->eax = got;
      { static int cnt = 0;
        if (cnt++ < 8) fprintf(stderr, "[nc] RECVPUMP #%d ret=0x%08x buf=0x%08x len=%u -> eax=0x%08x\n",
                                cnt, MR32(c->esp), buf, len, got); }
      tx_drive_tick(c);   /* card t_049ea7d0: sem driver nao ha tick; a HLE o chama */
      c->eax = got;       /* net_guest_call deixa o eax do tick (ponteiro) */
    }
}
/* =====================================================================
 * (card t_049ea7d0) NETTRANSPORT=1 -- o TRANSPORTE da conexao, feito no HLE.
 *
 * Medido no R82 (NETTRANS=1): o caminho do jogo 0x8edcc7 exige
 *   driver = [gm+0x94]
 * e no cliente esse campo NAO e' um driver: gm = [conn8+0xc] = o objeto de
 * classe 0xe8c6d0, e gm+0x94 = params+0x88 = a PORTA (0x4887 medido, escrita
 * pelo setter do proprio jogo 0x8b59b8).  O objeto de classe 0xe93178 (o
 * driver com a factory vt[0x10]=0x8f0b64) so' e' criado pelo caminho de HOST
 * (0x8b8e81, chamado de 0x8d7d39/0x8d7f49 = front end de "host game") e a
 * varredura do heap nao acha NENHUM no cliente.  Logo o [conn+0x164] do
 * cliente nao nasce por 0x8edcc7.
 *
 * Aqui a HLE entrega o transporte com o MESMO contrato que 0x8edcc7 e o tick
 * esperam (vtable propria em memoria guest, slots dispatch_patch'd):
 *   vt[0x00] dtor(flag)            ret 4   -- 0x8e561b
 *   vt[0x04] addListener(s,-1)     ret 8   -- 0x8edcc7 (no-op: ver abaixo)
 *   vt[0x08] start(0,&x)           ret 8   -- 0x8edcc7
 *   vt[0x0c] stop()                ret 0   -- 0x8e561b
 *   vt[0x10] send(buf,len,a3,a4,a5) ret 20 -- 0x8e5aae e a fila 0x8e92e9
 *   vt[0x20] pump(t)               ret 4   -- tick 0x8ed509
 *   vt[0x28] shutdown(1)           ret 4   -- 0x8eaffe
 * send = sendto UDP real para 127.0.0.1:18567 (socket da ponte do NCSEND);
 * pump = recvfrom + entrega no RECEBEDOR DO PROPRIO JOGO 0x8eaf51(conn8, desc),
 * que empacota em conn+0x23c -- exatamente o que o callback registrado em
 * 0x8edcc7 faria.  O descriptor e' {+0=1, +4=data, +8=len, +0xc=flags,
 * +0x10=0}, layout lido de 0x8eaf51.
 * Knob OFF por padrao (sem NETTRANSPORT o binario e' o de sempre).
 * ===================================================================== */
#define TX_SLOT(a) (0x00D20000u + (a))      /* dentro de .text, nunca executado */
static int g_nettx = -1;
static uint32_t g_tx_obj, g_tx_vtbl, g_tx_scratch, g_tx_conn8;
static int g_tx_fd = -1;   /* socket PROPRIO do transporte (nao o da ponte) */
/* (card t_b30e778d) ha datagrama esperando no socket do transporte? */
static int tx_rx_pending(void){
    char b;
    if (g_tx_fd < 0) return 0;
    return recv(g_tx_fd, &b, 1, MSG_PEEK | MSG_DONTWAIT) > 0;
}
static unsigned g_tx_send_n, g_tx_pump_n, g_tx_rx_n, g_tx_rxbytes;
static void tx_hook_dtor(CPU *c);
static void tx_hook_reg(CPU *c);
static void tx_hook_start(CPU *c);
static void tx_hook_stop0(CPU *c);
static void tx_hook_send(CPU *c);
static void tx_hook_pump(CPU *c);
static void tx_hook_stop(CPU *c);
static int nett_transport_wanted(void){
    if (g_nettx < 0) g_nettx = getenv("NETTRANSPORT") ? atoi(getenv("NETTRANSPORT")) : 0;
    return g_nettx;
}
/* ret N do callee (thiscall/stdcall): pop do endereco de retorno + N args */
static void tx_ret(CPU *c, uint32_t eax, uint32_t nargs){
    c->eax = eax;
    POP32(c->eip);
    c->esp += nargs * 4u;
}
static void tx_hook_dtor(CPU *c){
    if (nett_transport_wanted() >= 2)
        fprintf(stderr, "[tx] dtor this=0x%08x flag=%u\n", c->ecx, MR32(c->esp + 4u));
    tx_ret(c, 0, 1);
}
static void tx_hook_reg(CPU *c){
    if (nett_transport_wanted() >= 2)
        fprintf(stderr, "[tx] addListener this=0x%08x list=0x%08x id=0x%08x"
                        " | [list]=0x%08x [+4]=0x%08x\n",
                c->ecx, MR32(c->esp + 4u), MR32(c->esp + 8u),
                mem_is_committed(MR32(c->esp + 4u)) ? nc_dw(MR32(c->esp + 4u), 0u) : 0,
                mem_is_committed(MR32(c->esp + 4u)) ? nc_dw(MR32(c->esp + 4u), 4u) : 0);
    tx_ret(c, 1, 2);
}
static void tx_hook_start(CPU *c){
    fprintf(stderr, "[tx] start this=0x%08x a1=0x%08x a2=0x%08x -> 1\n",
            c->ecx, MR32(c->esp + 4u), MR32(c->esp + 8u));
    tx_ret(c, 1, 2);
}
static void tx_hook_stop0(CPU *c){ tx_ret(c, 0, 0); }
static void tx_hook_stop(CPU *c){ tx_ret(c, 0, 1); }
/* conn8 vt[0x9c] = 0x8edf0f: o UPDATE da conexao; e' ele que chama o tick
 * 0x8ed509, e o tick e' quem chama transport->vt[0x20] (o nosso pump).  Se este
 * hook nao dispara, o pump nunca roda -- e' o que separa "transporte instalado"
 * de "RECVPUMP > 0". */
void sub_008edf0f(CPU *c);
static void tx_hook_conn_update(CPU *c){
    static unsigned n;
    if (n < 8){
        n++;
        fprintf(stderr, "[tx] conn8 UPDATE (vt[0x9c]=0x8edf0f) #%u this=0x%08x a1=%u"
                        " | estado=%u [+0x164]=0x%08x\n",
                n, c->ecx, MR32(c->esp + 4u),
                (c->ecx && mem_is_committed(c->ecx + 0x14u)) ? nc_dw(c->ecx, 0x14u) : 0,
                (c->ecx && mem_is_committed(c->ecx + 0x164u)) ? nc_dw(c->ecx, 0x164u) : 0);
    }
    sub_008edf0f(c);
}
/* (card t_049ea7d0) O tick da conexao (0x8ed509 = conn8 vt[0x9c] -> 0x8edf0f ->
 * 0x8ed509) nao e' chamado em NENHUMA rodada: o dono desse update e' o driver
 * de HOST que o cliente nao tem (medido: o hook de 0x8edf0f nunca dispara).  Sem
 * tick nao ha pump do transporte, nem drain da fila de saida, nem dispatch de
 * pacote de sistema.  A HLE passa a chamar o tick do PROPRIO JOGO a cada volta
 * do pump do NetClient (0x787a10, ~2 s), que e' o relogio que existe. */
static void tx_drive_tick(CPU *c){
    static uint32_t gt;
    if (!nett_transport_wanted() || !g_tx_conn8) return;
    gt += 0x64u;
    { static unsigned n;
      if (n < 8){ n++; fprintf(stderr, "[tx] TICK 0x8ed509(conn8=0x%08x, t=%u)\n", g_tx_conn8, gt); } }
    net_guest_call(c, 0x008ed509u, g_tx_conn8, 1, &gt);
}
static unsigned tx_rx_pass(CPU *c, const char *quem){
    static uint8_t tmp[2048];
    unsigned done = 0;
    if (g_tx_fd < 0) return 0;
    for (;;){
        struct sockaddr_in from; socklen_t fl = sizeof from;
        ssize_t n;
        memset(&from, 0, sizeof from);
        n = recvfrom(g_tx_fd, tmp, sizeof tmp, 0, (struct sockaddr *)&from, &fl);
        if (n <= 0) break;
        { uint32_t m = (uint32_t)n;
          if (m > 2048u) m = 2048u;
          g_tx_rx_n++; g_tx_rxbytes += m;
          memcpy(g_mem + g_tx_scratch + 0x20u, tmp, m);
          MR32(g_tx_scratch + 0x00u) = 1u;
          MR32(g_tx_scratch + 0x04u) = g_tx_scratch + 0x20u;
          MR32(g_tx_scratch + 0x08u) = m;
          MR32(g_tx_scratch + 0x0cu) = 0u;
          /* +0x10 = id do canal/porta do pacote; o dispatch (0x8e9365) faz
           * `0x8e732b(conn,[node])` e, se o id nao casar com nenhum canal,
           * DROPA o pacote -- a menos que seja -1, que e' o caso "sem canal"
           * (`cmp [node],-1; je <ler TYPE>`).  O datagrama chega pela conexao
           * principal, entao -1. */
          MR32(g_tx_scratch + 0x10u) = 0xFFFFFFFFu;
          fprintf(stderr, "[tx] RX %zd bytes de %s:%u (via %s) -> 0x8eaf51(conn8=0x%08x)"
                          " | estado=%u\n",
                  n, inet_ntoa(from.sin_addr), ntohs(from.sin_port), quem, g_tx_conn8,
                  g_tx_conn8 ? nc_dw(g_tx_conn8, 0x14u) : 0);
          nc_hex("txrx", g_tx_scratch + 0x20u, m);
          if (g_tx_conn8 && guest_fn_at_addr(0x008eaf51u)){
              uint32_t dp = g_tx_scratch;
              uint32_t r = net_guest_call(c, 0x008eaf51u, g_tx_conn8, 1, &dp);
              fprintf(stderr, "[tx]   0x8eaf51 -> 0x%08x | estado=%u | fila+0x23c:"
                              " +0=%08x +4=%08x +8=%08x +c=%08x +10=%08x +14=%08x +18=%08x +1c=%08x\n",
                      r, nc_dw(g_tx_conn8, 0x14u),
                      nc_dw(g_tx_conn8, 0x23cu), nc_dw(g_tx_conn8, 0x240u),
                      nc_dw(g_tx_conn8, 0x244u), nc_dw(g_tx_conn8, 0x248u),
                      nc_dw(g_tx_conn8, 0x24cu), nc_dw(g_tx_conn8, 0x250u),
                      nc_dw(g_tx_conn8, 0x254u), nc_dw(g_tx_conn8, 0x258u));
          }
          /* diagnostico da FILA: o dispatch 0x8e9365 pega o elemento com
           * 0x8e667a(lista,0); se isso devolve 0 ele nao itera nada. */
          if (g_tx_conn8){
              uint32_t head = nc_dw(g_tx_conn8, 0x250u), zero = 0, el = 0;
              uint32_t evt = 0;
              fprintf(stderr, "[tx]   fila: head=0x%08x [head]=0x%08x [+4]=0x%08x [+8]=0x%08x"
                              " [+0xc]=0x%08x [+0x4b4]=0x%08x\n",
                      head, nc_dw(head, 0u), nc_dw(head, 4u), nc_dw(head, 8u),
                      nc_dw(head, 0xcu), nc_dw(head, 0x4b4u));
              if (guest_fn_at_addr(0x008e667au))
                  el = net_guest_call(c, 0x008e667au, g_tx_conn8 + 0x23cu, 1, &zero);
              (void)evt;
              fprintf(stderr, "[tx]   0x8e667a(lista,0) = 0x%08x\n", el);
          }
          /* Knobs de semantica do join (o caminho real e' 3 -> accept ->
           * join complete(9) -> 5; o nosso join sintetico ja' deixou o estado
           * em 7 e o id local em 0):
           *   NETTX_C4=<hex>    grava [conn+0xc4] (o guard do handler 9 compara
           *                     o id lido da mensagem com ele; a leitura do
           *                     campo sai como 0x80000000|nibble)
           *   NETTX_STATE=<n>   grava [conn+0x14] (vt[0x4c] so' deixa gravar 5
           *                     fora dos estados 7/8) */
          if (g_tx_conn8){
              const char *e4 = getenv("NETTX_C4"), *es = getenv("NETTX_STATE");
              if (e4 && *e4){
                  uint32_t v = (uint32_t)strtoul(e4, 0, 0);
                  MR32(g_tx_conn8 + 0xc4u) = v;
                  fprintf(stderr, "[tx]   NETTX_C4: [conn+0xc4]=0x%08x\n", v);
              }
              if (es && *es && nc_dw(g_tx_conn8, 0x14u) != 5u){
                  uint32_t v = (uint32_t)strtoul(es, 0, 0);
                  MR32(g_tx_conn8 + 0x14u) = v;
                  fprintf(stderr, "[tx]   NETTX_STATE: [conn+0x14]=%u (antes de dispatch)\n", v);
              }
          }
          /* (card t_4489ed5d) a TABELA de handlers do GM: o dispatch 0x8e9365
           * le 1 byte (+0x80), compara com 0x1c e indexa
           * [conn+0x268 + type*0x18]; se [0]==0 && [8]==0 DROPA ("Dropped
           * packet because of invalid packet type").  Dump da tabela = a lista
           * de mensagens que o cliente ACEITA depois do join. */
          if (g_tx_conn8){
              static int ht = -1;
              if (ht < 0) ht = getenv("NCHTAB") ? atoi(getenv("NCHTAB")) : 0;
              if (ht){
                  int t;
                  for (t = 0; t <= 0x1c; t++){
                      uint32_t e = g_tx_conn8 + 0x268u + (uint32_t)t * 0x18u;
                      uint32_t f = nc_dw(e, 0u);
                      if (f || nc_dw(e, 8u))
                          fprintf(stderr, "[htab] type=%2d fn=0x%08x a=%u b=0x%08x\n",
                                  t, f, (unsigned)nc_dw(e, 4u), nc_dw(e, 8u));
                  }
              }
          }
          /* o dispatch de pacote de sistema do tick (le TYPE e chama handler) */
          if (g_tx_conn8 && guest_fn_at_addr(0x008e9365u)){
              uint32_t r2 = net_guest_call(c, 0x008e9365u, g_tx_conn8, 0, 0);
              fprintf(stderr, "[tx]   0x8e9365(dispatch) -> 0x%08x | estado=%u"
                              " [+0x14]=%u [+0xc4]=0x%08x\n",
                      r2, nc_dw(g_tx_conn8, 0x14u), nc_dw(g_tx_conn8, 0x14u),
                      nc_dw(g_tx_conn8, 0xc4u));
          }
          done++; }
    }
    return done;
}
static void tx_hook_send(CPU *c){
    uint32_t buf = MR32(c->esp + 4u), len = MR32(c->esp + 8u);
    uint32_t a3 = MR32(c->esp + 0xcu), a4 = MR32(c->esp + 0x10u), a5 = MR32(c->esp + 0x14u);
    uint32_t sent = 0;
    g_tx_send_n++;
    if (g_tx_send_n > 1) tx_rx_pass(c, "send");   /* aceita o que chegou desde o ultimo send */
    if (g_tx_fd < 0) nett_transport_install(c);
    if (g_nc_suppress && len){
        sent = len;   /* NCNOSEND: quem manda e' a ponte (nc_send_hook) */
        if (g_tx_send_n <= 12)
            fprintf(stderr, "[tx] SEND #%u SUPRIMIDO (NCNOSEND: %u B saem so' pela ponte)\n",
                    g_tx_send_n, len);
    } else if (g_tx_fd >= 0 && len && buf && mem_is_committed(buf)){
        struct sockaddr_in a; memset(&a, 0, sizeof a);
        a.sin_family = AF_INET; a.sin_port = htons((unsigned short)g_nc_port);
        inet_aton(g_nc_ip, &a.sin_addr);
        ssize_t n = sendto(g_tx_fd, g_mem + buf, len, 0, (struct sockaddr *)&a, sizeof a);
        sent = (n > 0) ? (uint32_t)n : 0;
        if (g_tx_send_n <= 12)
            fprintf(stderr, "[tx] SEND #%u buf=0x%08x len=%u a3=%u a4=%u a5=%u"
                            " -> sendto(%s:%u)=%zd %s\n",
                    g_tx_send_n, buf, len, a3, a4, a5, g_nc_ip, g_nc_port, n,
                    n < 0 ? strerror(errno) : "ok");
        if (g_tx_send_n <= 4 && len) nc_hex("txsend", buf, len);
    } else if (g_tx_send_n <= 12)
        fprintf(stderr, "[tx] SEND #%u buf=0x%08x len=%u SEM socket/committed (%d/%d)\n",
                g_tx_send_n, buf, len, g_tx_fd >= 0, buf ? (int)mem_is_committed(buf) : 0);
    tx_ret(c, sent, 5);
}
static void tx_hook_pump(CPU *c){
    uint32_t t = MR32(c->esp + 4u);
    g_tx_pump_n++;
    tx_rx_pass(c, "pump");
    if (g_tx_pump_n <= 4 || (g_tx_pump_n % 200u) == 0)
        fprintf(stderr, "[tx] PUMP #%u t=%u (fd=%d recv=%u/%u bytes)\n",
                g_tx_pump_n, t, g_tx_fd, g_tx_rx_n, g_tx_rxbytes);
    tx_ret(c, 1, 1);
}
/* Instala o transporte em [conn8+0x164].  Chamado (a) do nc_send_hook, antes do
 * send do jogo, para o PRIMEIRO datagrama ja' sair pelo transporte, e (b) do
 * netop_postjoin, quando a conexao existe. */
static void nett_transport_install(CPU *c){
    uint32_t conn8, n, vt, obj, scr, i;
    if (!nett_transport_wanted()) return;
    conn8 = g_netop_conn8;
    if (!conn8){
        uint32_t hub = nc_dw(0x11fcce0u, 0), gm = hub ? nc_dw(hub, 0xb8u) : 0;
        conn8 = gm ? nc_dw(gm, 0x1e8u) : 0;
    }
    if (!conn8 || !mem_is_committed(conn8 + 0x164u)) return;
    g_tx_conn8 = conn8;
    if (g_tx_obj && nc_dw(conn8, 0x164u) == g_tx_obj) return;   /* ja' instalado */
    n = 0x40u; vt = net_guest_call(c, 0x008cbd8eu, 0, 1, &n);
    n = 0x40u; obj = net_guest_call(c, 0x008cbd8eu, 0, 1, &n);
    n = 0x120u; scr = net_guest_call(c, 0x008cbd8eu, 0, 1, &n);
    if (!vt || !obj || !scr || vt == 0xFFFFFFFFu || obj == 0xFFFFFFFFu || scr == 0xFFFFFFFFu){
        fprintf(stderr, "[tx] install: alocacao falhou vt=0x%08x obj=0x%08x scr=0x%08x\n",
                vt, obj, scr);
        return;
    }
    for (i = 0; i < 0x40u; i += 4u){ MR32(vt + i) = 0; MR32(obj + i) = 0; }
    for (i = 0; i < 0x120u; i += 4u) MR32(scr + i) = 0;
    MR32(vt + 0x00u) = TX_SLOT(0x00u);
    MR32(vt + 0x04u) = TX_SLOT(0x20u);
    MR32(vt + 0x08u) = TX_SLOT(0x40u);
    MR32(vt + 0x0cu) = TX_SLOT(0x60u);
    MR32(vt + 0x10u) = TX_SLOT(0x80u);
    MR32(vt + 0x20u) = TX_SLOT(0xa0u);
    MR32(vt + 0x28u) = TX_SLOT(0xc0u);
    dispatch_patch(TX_SLOT(0x00u), tx_hook_dtor);
    dispatch_patch(TX_SLOT(0x20u), tx_hook_reg);
    dispatch_patch(TX_SLOT(0x40u), tx_hook_start);
    dispatch_patch(TX_SLOT(0x60u), tx_hook_stop0);
    dispatch_patch(TX_SLOT(0x80u), tx_hook_send);
    dispatch_patch(TX_SLOT(0xa0u), tx_hook_pump);
    dispatch_patch(TX_SLOT(0xc0u), tx_hook_stop);
    dispatch_patch(0x008edf0fu, tx_hook_conn_update);   /* conn8 vt[0x9c] */
    MR32(obj) = vt;
    g_tx_obj = obj; g_tx_vtbl = vt; g_tx_scratch = scr;
    MR32(conn8 + 0x164u) = obj;
    if (g_tx_fd < 0){
        int fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (fd >= 0){
            struct sockaddr_in a; memset(&a, 0, sizeof a);
            a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_ANY); a.sin_port = 0;
            if (bind(fd, (struct sockaddr *)&a, sizeof a) != 0){ close(fd); }
            else { fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK); g_tx_fd = fd; }
        }
    }
    fprintf(stderr, "[tx] TRANSPORTE instalado: conn8=0x%08x [+0x164]=0x%08x obj=0x%08x"
                    " vt=0x%08x scratch=0x%08x fd=%d destino=%s:%u\n",
            conn8, nc_dw(conn8, 0x164u), obj, vt, scr, g_tx_fd, g_nc_ip, g_nc_port);
}
/* Instalado por createAddr: o objeto de endereco e' a interface de ENVIO/
 * RECEPCAO do netcode (vtable medida em R69); vt+0x8 = envio, vt+0xc = recv. */
static void nc_watch_addr(CPU *c, uint32_t obj){
    if (!g_nc_on || !obj || !mem_is_committed(obj)) return;
    uint32_t vt = MR32(obj);
    fprintf(stderr, "[nc] createAddr obj=0x%08x vt=0x%08x", obj, vt);
    for (int i = 0; i < 10; i++) fprintf(stderr, " [%02x]=0x%08x", 4*i, nc_dw(vt, (uint32_t)(4*i)));
    fprintf(stderr, "\n");
    { uint32_t s = nc_dw(vt, 8u), r = nc_dw(vt, 0xcu);
      if (!g_nc_send_a && s){
          g_nc_send_o = guest_fn_at_addr(s);
          g_nc_send_a = s;
          fprintf(stderr, "[nc] hook SEND 0x%08x (%s)\n", s, g_nc_send_o ? "liftado" : "FORA da tabela");
          if (g_nc_send_o) dispatch_patch(s, nc_send_hook);
      }
      if (!g_nc_recv_a && r){
          g_nc_recv_o = guest_fn_at_addr(r);
          g_nc_recv_a = r;
          fprintf(stderr, "[nc] hook RECV 0x%08x (%s)\n", r, g_nc_recv_o ? "liftado" : "FORA da tabela");
          if (g_nc_recv_o) dispatch_patch(r, nc_recv_hook);
      }
      /* t_f2ad6cc9: vt+0x10 (0x787a10, flag=0) e' o recv do PUMP (0x82c772);
       * vt+0xc (0x787a22, flag=1) e' o do step do connect.  Mesmo transporte
       * (0x787830), dois pontos de entrada -- a ponte tem de cobrir os dois. */
      { uint32_t r2 = nc_dw(vt, 0x10u);
        if (!g_nc_recv2_a && r2){
            g_nc_recv2_o = guest_fn_at_addr(r2);
            g_nc_recv2_a = r2;
            fprintf(stderr, "[nc] hook RECVPUMP 0x%08x (%s)\n", r2, g_nc_recv2_o ? "liftado" : "FORA da tabela");
            if (g_nc_recv2_o) dispatch_patch(r2, nc_recv2_hook);
        } } }
}
static void sub_0082bfa5_log(CPU *c, int pre){
    static int n = 0;
    static uint32_t e_self, e_ad, e_a0, e_b8, e_b4, e_d8, e_addr_n, e_d4;
    uint32_t self = pre ? c->ecx : e_self, ad = nc_dw(self, 0xbcu);
    if (pre){
        char s[80]; s[0] = 0;
        fj_str(MR32(c->esp + 4u), s, sizeof s);
        n++;
        e_self = self;
        if (s[0]){ snprintf(g_nc_ip, sizeof g_nc_ip, "%s", s); }
        g_nc_port = MR32(c->esp + 8u);
        e_ad = ad; e_a0 = nc_dw(ad, 0xa0u); e_b8 = nc_dw(self, 0xb8u);
        e_b4 = (self && mem_is_committed(self + 0xb4u)) ? MR8(self + 0xb4u) : 0xffu;
        e_d8 = nc_dw(self, 0xd8u); e_d4 = nc_dw(self, 0xd4u); e_addr_n = g_nc_addr_n;
        fprintf(stderr, "[nc] #%d ENTRADA 0x82bfa5 self=0x%08x addr=\"%s\" port=%u a3=%u a4=0x%08x"
                        " a5=0x%08x a6=0x%08x a7=0x%08x | adapter=0x%08x +0xa0=%u +0xb8=%u +0xb4=%u"
                        " +0xd8=0x%08x +0xd4=0x%08x createAddr_n=%u\n",
                n, self, s, MR32(c->esp + 8u), MR32(c->esp + 0xcu), MR32(c->esp + 0x10u),
                MR32(c->esp + 0x14u), MR32(c->esp + 0x18u), MR32(c->esp + 0x1cu),
                ad, e_a0 & 0xffffu, e_b8, e_b4 & 0xffu, e_d8, e_d4, e_addr_n);
    } else {
        uint32_t a0 = nc_dw(ad, 0xa0u), b8 = nc_dw(self, 0xb8u), d8 = nc_dw(self, 0xd8u);
        const char *path = "?";
        switch (c->eax){
        case 4u:  path = (e_a0 == 1u) ? "push 4 em 0x82c0bc ([+0xb8] <= 0)"
                                      : "push 4 em 0x82c066 (createAddr nulo)"; break;
        case 6u:  path = (e_addr_n == g_nc_addr_n) ? "push 6 em 0x82bff9 (netmgr nulo)"
                                                   : "push 6 em 0x82c105 (0x82b82f falhou)"; break;
        case 0x11u: path = "push 0x11 em 0x82c006/0x82c008 (string longa)"; break;
        case 0x12u: path = "normal: 0x82b82f enviou e o recv estourou o tempo"; break;
        }
        fprintf(stderr, "[nc] #%d SAIDA   0x82bfa5 eax=%u (0x%08x) -> %s | adapter=0x%08x +0xa0=%u"
                        " +0xb8=%u +0xb4=%u +0xd8=0x%08x +0xb0=0x%08x createAddr_delta=%u\n",
                n, c->eax, c->eax, path, ad, a0 & 0xffffu, b8,
                (self && mem_is_committed(self + 0xb4u)) ? (unsigned)MR8(self + 0xb4u) : 0xffu,
                d8, nc_dw(self, 0xb0u), g_nc_addr_n - e_addr_n);
        if (d8 && d8 != e_d8) nc_watch_addr(c, d8);
        /* (card t_ae6813ae) O PARSER NPP do connect: [self+0xfc].  O laco de
         * 0x82bfa5 alimenta esse objeto com o datagrama (0x81408c ->
         * 0x813b10: +0=buf, +4=len, +8=pos, +0x18=bits disponiveis) e o
         * classifica (0x8492e9 le 4 bits -> classe, 8 bits -> flags).  Se o
         * parsedor estiver nulo/corrompido a classificacao nao da' 1/2 e o
         * connect continua no timeout (eax=0x12).  Loga na troca de estado. */
        { uint32_t par = (self && mem_is_committed(self + 0xfcu)) ? MR32(self + 0xfcu) : 0;
          static uint32_t last_par = 0xffffffffu, last_err = 0xffffffffu, last_code = 0xffffffffu;
          static unsigned np = 0;
          uint32_t err = 0xffffffffu, code = 0xffffffffu, bp = 0, av = 0;
          int have = (par && mem_is_committed(par + 0x24u));
          if (have){ bp = MR32(par + 0x10u); av = MR32(par + 0x18u); err = MR32(par + 0x20u); code = MR32(par + 0x24u); }
          if (par != last_par || !par || np < 6 || (have && (err != last_err || code != last_code))){
              last_par = par; last_err = err; last_code = code;
              if (have)
                  fprintf(stderr, "[nc] parser 0x%08x: bitpos=%u bits=%u err=%u code=%u"
                                  " +0x24=0x%08x +0x38=%u\n", par, bp, av, err, code, code,
                          mem_is_committed(par + 0x38u) ? MR32(par + 0x38u) : 0u);
              else
                  fprintf(stderr, "[nc] parser 0x%08x (nulo ou nao commitado) -> 0x8492e9 nao"
                                  " classifica nada\n", par);
              np++;
          } }
    }
}
/* =====================================================================
 * (card t_d00d60ba) NETINIT=1 -- materializa o TRANSPORTE do cliente na ordem
 * em que o proprio jogo o materializa.
 *
 * Medido (R74, knob de ponte OFF, memoria guest viva): com o cliente
 * conectando, [0x11fc834]=0 (driver), [0x11fcce0]=0 (transporte) e
 * [0x11fc824]=0 (canal) -- nenhum dos tres existe.  O unico escritor de
 * [0x11fcce0] no .text e' 0x8c9eba, alcancado SO' por 0x8b0f9c (Net::init),
 * que por sua vez so' e' chamado de 0x4b5441 dentro de sub_004b4e47
 * (EABackend::init, o callback que o front end Flash chama em 0x1004a106).
 * Nesta rodada o front end nunca chega nesse estado (fica no laco de
 * mensagens), entao o init do net nunca roda e o adapter do NetClient fica
 * ligado a um transporte inexistente -- o `send` (0x7877d1) devolve 1 sem
 * enviar e o `recv` do pump (0x787830) le um anel sempre vazio.
 *
 * O que EABackend::init faz, na ordem, e' exatamente:
 *     0x8b47e7(...)  -> cria/reusa o driver e devolve [0x11fc834]
 *     0x8b0f9c(drv)  -> Net::init: cria o transporte (0x8c9eba) e o canal
 *                       (0x8b2208), devolve 0 = S_OK
 * Aqui a mesma cadeia e' chamada com os corpos do PROPRIO jogo (nada de
 * escrever ponteiro na mao), no primeiro passo do connect do NetClient
 * (0x82bfa5), que e' o primeiro ponto em que o netcode do cliente vai
 * precisar do transporte.  Knob OFF por padrao: sem NETINIT nada disto roda.
 * ===================================================================== */
static int g_netinit = -1;
static int g_netconn = -1;      /* card t_33933a91: criar a conexao primaria do GM */
static void netop_postjoin(CPU *c);   /* card t_d200d196: resposta do ServiceHub pos-join */
static int g_netinit_done;
static uint32_t g_netinit_drv, g_netinit_ret;
static uint32_t net_guest_call(CPU *c, uint32_t addr, uint32_t ecx, int nargs, const uint32_t *args){
    void (*fn)(CPU*) = guest_fn_at_addr(addr);
    uint32_t se, secx, r, sbx, ssi, sdi, sbp;
    if (!fn){ fprintf(stderr, "[netinit] 0x%08x fora da tabela\n", addr); return 0xFFFFFFFFu; }
    if (c->esp < 0x04000000u || c->esp >= 0x70000000u){
        fprintf(stderr, "[netinit] 0x%08x recusado: esp=0x%08x fora da janela guest\n", addr, c->esp);
        return 0xFFFFFFFFu;
    }
    se = c->esp; secx = c->ecx;
    /* (card t_ad424024) ABI do guest: ebx/esi/edi/ebp sao CALLEE-SAVED.  Uma
     * chamada injetada pela HLE no meio de um frame do jogo tem de devolve-los
     * iguais; sem isso o `this` do chamador (que o NetClient::connect guarda em
     * edi, 0x82c4e4, e recarrega em ecx no topo do laco, 0x82c4eb) vira o
     * ultimo objeto que a HLE tocou.  Medido no R83: a 2a volta do laco de
     * connect rodava com ecx=0x1137bde0, o adapter que o NETOPIMPL fabricou --
     * nao o NetClient (0x1127af90) -- e escrevia +0xb8/+0xd8 no meio do heap
     * (foi a origem do SIGSEGV de 0x407c04). */
    sbx = c->ebx; ssi = c->esi; sdi = c->edi; sbp = c->ebp;
    for (int i = nargs - 1; i >= 0; i--){ c->esp -= 4u; MR32(c->esp) = args[i]; }
    c->esp -= 4u; MR32(c->esp) = 0xDEADC0DEu;      /* endereco de retorno sentinela */
    c->ecx = ecx;
    fn(c);
    r = c->eax;
    c->esp = se; c->ecx = secx;
    c->ebx = sbx; c->esi = ssi; c->edi = sdi; c->ebp = sbp;
    return r;
}
static void net_bootstrap(CPU *c, const char *why){
    uint32_t drv = nc_dw(0x11fc834u, 0), tr = nc_dw(0x11fcce0u, 0);
    fprintf(stderr, "[netinit] disparo em %s: driver[0x11fc834]=0x%08x transporte[0x11fcce0]=0x%08x\n",
            why, drv, tr);
    if (g_netinit >= 2){
        /* NETINIT=2: chama o INIT DO PROPRIO JOGO (EABackend::init, 0x4b4e46),
         * que e' quem cria o socket do backend + driver + transporte + canal na
         * ordem real.  O objeto do Backend sai do servico "Backend" do registro
         * do engine (0x7875dc faz exatamente essa busca, com cache em
         * 0x11d56bc). */
        uint32_t be = 0;
        net_guest_call(c, 0x007875dcu, 0, 0, 0);      /* Backend* getBackend() */
        be = nc_dw(0x11d56bcu, 0);
        fprintf(stderr, "[netinit] Backend (0x7875dc) = 0x%08x\n", be);
        if (be){
            uint32_t r = net_guest_call(c, 0x004b4e46u, be, 0, 0);
            /* (card t_fd9afc1b) 2049 NAO e' codigo de erro.  Medido no
             * desmonte: os DOIS caminhos de falha de sub_004b4e47 gravam
             * 0xfa0 (0x4b50ce) / 0xfa1 (0x4b544b) em this+0x10 E this+0x14 e
             * devolvem 0; o epilogo comum (0x4b5458) devolve
             * (eax & 0xffffff00) | (flag de sucesso em bl), i.e. o retorno e'
             * "tick/estado com o bit 1 no low byte".  Aqui os dois slots de
             * erro sao lidos depois do init: 0/0 = nenhum erro registrado. */
            fprintf(stderr, "[netinit] EABackend::init 0x4b4e46 this=0x%08x -> %d (0x%08x)"
                            " | erro(+0x10)=0x%08x erro(+0x14)=0x%08x (+0x98=0x%08x +0x168=0x%08x)"
                            " -> %s\n",
                    be, (int)r, r, nc_dw(be, 0x10u), nc_dw(be, 0x14u),
                    nc_dw(be, 0x98u), nc_dw(be, 0x168u),
                    (!nc_dw(be, 0x10u) && !nc_dw(be, 0x14u)) ? "S_OK (sem erro)" : "FALHOU");
        } else {
            fprintf(stderr, "[netinit] sem Backend: caindo no caminho driver+Net::init\n");
        }
        drv = nc_dw(0x11fc834u, 0); tr = nc_dw(0x11fcce0u, 0);
        fprintf(stderr, "[netinit] estado: driver=0x%08x transporte=0x%08x (vt=0x%08x) canal=0x%08x"
                        " | transporte+0xb8=0x%08x +0xb0=0x%08x +0xb4=0x%08x +0xbc=0x%08x\n",
                drv, tr, tr ? nc_dw(tr, 0) : 0, nc_dw(0x11fc824u, 0),
                tr ? nc_dw(tr, 0xb8u) : 0, tr ? nc_dw(tr, 0xb0u) : 0,
                tr ? nc_dw(tr, 0xb4u) : 0, tr ? nc_dw(tr, 0xbcu) : 0);
        if (tr) goto net_probes;
    }
    if (!drv){
        net_guest_call(c, 0x008b473fu, 0, 0, 0);     /* getOrCreateDriver (sem args) */
        drv = nc_dw(0x11fc834u, 0);
        fprintf(stderr, "[netinit] getOrCreateDriver 0x8b473f -> [0x11fc834]=0x%08x vt=0x%08x\n",
                drv, drv ? nc_dw(drv, 0) : 0);
    }
    if (!drv){ fprintf(stderr, "[netinit] sem driver: nada a inicializar\n"); return; }
    { uint32_t arg = drv;
      g_netinit_ret = net_guest_call(c, 0x008b0f9cu, 0, 1, &arg);  /* Net::init(driver) */
      g_netinit_drv = drv; }
    tr = nc_dw(0x11fcce0u, 0);
    fprintf(stderr, "[netinit] Net::init 0x8b0f9c -> eax=%d (0x%08x) | transporte[0x11fcce0]=0x%08x"
                    " vt=0x%08x | canal[0x11fc824]=0x%08x | driver+0x10=0x%08x"
                    " | transporte+0xb8=0x%08x +0xb0=0x%08x +0xb4=0x%08x\n",
            (int)g_netinit_ret, g_netinit_ret, tr, tr ? nc_dw(tr, 0) : 0,
            nc_dw(0x11fc824u, 0), drv ? nc_dw(drv, 0x10u) : 0,
            tr ? nc_dw(tr, 0xb8u) : 0, tr ? nc_dw(tr, 0xb0u) : 0, tr ? nc_dw(tr, 0xb4u) : 0);
net_probes:
    /* NETINIT=3: os 16 "create service" do proprio jogo.  Cada um le o hub do
     * global [0x11fcce0], cria o objeto pela factory e registra em
     * `[hub+slot*4+0x6c]` (tabela A, 17) ou `[hub+slot*4+0xb0]` (tabela B, 7)
     * via 0x8c8a56 / 0x8c8a82.  A entrada B[2] = +0xb8 e' EXATAMENTE o que o
     * send do cliente (0x787765) le.  Sao chamados por ponteiro (nao ha `call`
     * estatico para nenhum deles), entao a ordem aqui e' a ordem de endereco. */
    if (g_netinit >= 3){
        static const uint32_t steps[] = {
            0x008b368bu, 0x008b3756u, 0x008b379du, 0x008b37e4u,
            0x008b382bu, 0x008b3872u, 0x008b38b9u, 0x008b3900u,
            0x008b390bu, 0x008b3934u, 0x008b397bu, 0x008b39c2u,
            0x008b3a2eu, 0x008b3a75u, 0x008b3b1bu, 0x008b3b62u
        };
        for (unsigned i = 0; i < sizeof steps / sizeof steps[0]; i++){
            net_guest_call(c, steps[i], 0, 0, 0);
            tr = nc_dw(0x11fcce0u, 0);
            fprintf(stderr, "[netinit] service 0x%08x -> B[1]=%08x B[2]=%08x B[3]=%08x"
                            " A[0]=%08x A[1]=%08x A[2]=%08x\n", steps[i],
                    tr ? nc_dw(tr, 0xb4u) : 0, tr ? nc_dw(tr, 0xb8u) : 0,
                    tr ? nc_dw(tr, 0xbcu) : 0, tr ? nc_dw(tr, 0x6cu) : 0,
                    tr ? nc_dw(tr, 0x70u) : 0, tr ? nc_dw(tr, 0x74u) : 0);
        }
    }
    if (g_netinit >= 3 && tr){
        uint32_t s2 = nc_dw(tr, 0xb8u);
        if (s2){
            uint32_t conn = nc_dw(s2, 0x1e8u), st = conn ? nc_dw(conn, 0x14u) : 0;
            fprintf(stderr, "[netinit] B[2]=0x%08x vt=0x%08x | conexao primaria [B[2]+0x1e8]=0x%08x"
                            " estado(+0x14)=%u (0x8b988c exige != 0 e == 5) | [B[2]+0x1ec]=0x%08x\n",
                    s2, nc_dw(s2, 0), conn, st, nc_dw(s2, 0x1ecu));
        }
    }
    /* =====================================================================
     * (card t_33933a91) NETCONN=1|2 -- a CONEXAO PRIMARIA do GameManager.
     *
     * Medido no R74: 0x787765 (o send do NetClient) le gm = [hub+0xb8] =
     * B[2] (vtable 0xe8c6d0, o GameManager: 24 slots, strings "GM: ..." em
     * 0xe91dxx) e faz `jmp [[B[2]]+0x24]` = 0x8b988c, que devolve
     * [gm+0x1e8] so' se != 0, [eax+0x208]==0 e [eax+0x14]==5.  Nada disso
     * existe hoje porque o front end Flash nunca chega no estado de rede.
     *
     * O criador do PROPRIO jogo (desmonte deste card):
     *   0x8ba16d  (vt[0x34] do GameManager) -- "ensure primary connection":
     *       if ([gm+0x1ec]) return;                       ; ja' existe
     *       obj = 0x8b9ae9(&gm+0xc, 0, 0, arg)            ; cria (new 0xa08)
     *       [gm+0x1ec] = obj; [gm+0x1e8] = obj ? obj+8 : 0
     *       0x8b84a6(&gm+0x4c, 0x8b82f9)                  ; notifica listeners
     *   0x8b9ae9  (GameManager::createConnection):
     *       obj = new(0xa08); 0x8ee84b(obj)               ; ctor (vt 0xe92010)
     *       insere em [gm+0x21c]; 0x8ec8ce(obj, a1..a4)   ; [obj+0x14]=a1, [obj+0x18]=a5
     *
     * O argumento (arg) e' o 5o parametro de 0x8ec8ce; a MESMA cadeia e'
     * usada pelo jogo em 0x8e4af2 (ret $0x18) com 0x7067 e &this+0x78.
     * Aqui a chamada e' a do proprio jogo, com o `this` do proprio jogo --
     * nada de escrever ponteiro na mao.  Knob OFF por padrao.
     * ===================================================================== */
    if (g_netconn && tr){
        extern unsigned g_ws_socket_n, g_ws_bind_n, g_ws_sendto_n, g_ws_recvfrom_n;
        extern unsigned g_ws_send_n, g_ws_recv_n;
        uint32_t gm = nc_dw(tr, 0xb8u);
        /* =================================================================
         * (card t_fd9afc1b) NETOPS=1 -- o EXECUTOR do op do ServiceHub.
         *
         * Desmonte: o runner posta o op em 0x8f9094 e o caminho inline/thread
         * executa (0x8f9022 / 0x8f917e) `call *([0x1135c08]+0x24)`, i.e. o
         * slot 9 da vtable do singleton global 0x1135c08 (setado por um dos
         * "create service" do ServiceHub via 0x8b1d97(obj)).  O retorno vai
         * para [job+0x58]; 0 = "pendente" (loga "->N" e enfileira -111),
         * != 0 = "aceito/feito".  Aqui so' LEMOS o singleton e a vtable para
         * descobrir o endereco do executor (para o GTRACE da rodada seguinte).
         * Knob OFF por padrao. */
        if (getenv("NETOPS") && atoi(getenv("NETOPS")) > 0){
            uint32_t s = nc_dw(0x1135c08u, 0);
            fprintf(stderr, "[netops] singleton 0x1135c08 = 0x%08x\n", s);
            if (s && mem_is_committed(s)){
                uint32_t vt = nc_dw(s, 0), i;
                fprintf(stderr, "[netops] vt = 0x%08x executor(vt[9]/+0x24) = 0x%08x\n",
                        vt, vt && mem_is_committed(vt) ? nc_dw(vt, 0x24u) : 0);
                if (vt && mem_is_committed(vt))
                    for (i = 0; i < 16; i++)
                        fprintf(stderr, "[netops]   vt[%02u] = 0x%08x%s\n", i, nc_dw(vt, i * 4u),
                                i == 9 ? "   <<< o op" : "");
                { /* o objeto: campos que parecem ponteiro */
                  uint32_t off;
                  for (off = 0; off < 0x100; off += 4){
                      uint32_t v = nc_dw(s, off);
                      if (v && (mem_is_committed(v) || (v >= 0xe00000u && v < 0xef0000u)))
                          fprintf(stderr, "[netops]   +%03x = 0x%08x\n", off, v);
                  } }
            }
        }
        if (!gm) fprintf(stderr, "[netconn] sem B[2] ([hub+0xb8]=0): nada a criar\n");
        else {
            uint32_t arg = 0;
            const char *addr = getenv("NETCONN_ADDR"), *port = getenv("NETCONN_PORT");
            if (!addr || !*addr) addr = "127.0.0.1";
            if (!port || !*port) port = "18567";
            arg = (uint32_t)strtoul(port, 0, 0);
            uint32_t before = nc_dw(gm, 0x1e8u);
            fprintf(stderr, "[netconn] antes: gm=0x%08x vt=0x%08x [gm+0x1e8]=0x%08x"
                            " [gm+0x1ec]=0x%08x | sockets=%u binds=%u sendto=%u recvfrom=%u\n",
                    gm, nc_dw(gm, 0), before, nc_dw(gm, 0x1ecu),
                    g_ws_socket_n, g_ws_bind_n, g_ws_sendto_n, g_ws_recvfrom_n);
            /* NETCONN>=2: o ENDERECO da conexao.  O GameManager guarda os
             * parametros em gm+0xc (ctor 0x8b97cd -> 0x8b9299) e o campo do
             * endereco e' o char[0x80] em params+0x8d: medido em 0x8ec8f2
             * (`0x8b5714(params)` devolve params+0x8d e o byte comparado com
             * 0xd2b3d1 = "" decide o ramo de HOST).  O setter do proprio jogo
             * e' 0x8b571b(params, str) -> 0x8b1105(params+0x8d, 0x80, str).
             * A string vai para memoria guest alocada pelo alocador do jogo
             * (0x8cbd8e = operator new). */
            if (g_netconn >= 2){
                uint32_t n = 32, buf, i;
                buf = net_guest_call(c, 0x008cbd8eu, 0, 1, &n);
                if (!buf || buf == 0xFFFFFFFFu){ fprintf(stderr, "[netconn] new(32) falhou\n"); }
                else {
                    for (i = 0; addr[i] && i < 31u; i++) MR8(buf + i) = (uint8_t)addr[i];
                    MR8(buf + i) = 0;
                    { uint32_t a2 = buf;
                      net_guest_call(c, 0x008b571bu, gm + 0xcu, 1, &a2); }
                    /* params+0x2e8/+0x2ec: os dois contadores que 0x8eca0a
                     * soma (0x8b576e) e compara com o limite do driver
                     * (vt[0x24]()->vt[0x4c]()); se estourar, a criacao morre
                     * em 0x8eca12 com [obj+0x210]=5 erro 0xfffffd9c.  E o
                     * indice 0 tem de ser != 0 (0x8eca37 -> 0x8b5782). */
                    { uint32_t idx0 = 0, v1 = 1, idx1 = 1, v0 = 0;
                      net_guest_call(c, 0x008b5799u, gm + 0xcu, 2, (uint32_t[]){idx0, v1});
                      net_guest_call(c, 0x008b5799u, gm + 0xcu, 2, (uint32_t[]){idx1, v0}); }
                    fprintf(stderr, "[netconn] params+0x2e8=%u +0x2ec=%u (soma=%u)\n",
                            nc_dw(gm + 0xcu, 0x2e8u), nc_dw(gm + 0xcu, 0x2ecu),
                            nc_dw(gm + 0xcu, 0x2e8u) + nc_dw(gm + 0xcu, 0x2ecu));
                    /* (card t_f1923052) NETCONN>=6: o PORT e o byte "porta
                     * explicita" do params.  Desmonte do front end que monta
                     * os params (0x4dd0cd): `0x8b59b8(params, port)` grava
                     * params+0x88 (getter 0x8b59b1, que o ramo de cliente le
                     * em 0x8ec953 e poe em obj+0x9f4) e logo depois
                     * `0x8b59cc(params, 1)` grava o byte params+0x2f0 —
                     * exatamente o par que 0x8ec9d7 le (0x8b59c5). */
                    if (g_netconn >= 6){
                        uint32_t a2 = arg;
                        net_guest_call(c, 0x008b59b8u, gm + 0xcu, 1, &a2);
                        a2 = 1;
                        net_guest_call(c, 0x008b59ccu, gm + 0xcu, 1, &a2);
                        fprintf(stderr, "[netconn] params+0x88(port)=0x%08x +0x2f0=%u\n",
                                nc_dw(gm + 0xcu, 0x88u), (unsigned)MR8(gm + 0xcu + 0x2f0u));
                    }
                    { uint32_t p8 = gm + 0xcu + 0x8du; char got[40]; int k;
                      for (k = 0; k < 39 && MR8(p8 + (uint32_t)k); k++) got[k] = (char)MR8(p8 + (uint32_t)k);
                      got[k] = 0;
                      fprintf(stderr, "[netconn] params+0x8d = \"%s\" | port(arg)=%u (0x%x)\n",
                              got, arg, arg); }
                }
            }
            { /* o getter do proprio jogo que 0x8ec8f2 usa: 0x8b5714(params)
               * devolve &params+0x8d, e o byte comparado com 0xd2b3d1 ("")
               * decide o ramo de host.  Medir aqui e' medir o que o init le. */
              uint32_t p = gm + 0xcu, g;
              g = net_guest_call(c, 0x008b5714u, p, 0, 0);
              fprintf(stderr, "[netconn] 0x8b5714(0x%08x) = 0x%08x (esperado 0x%08x) | bytes:",
                      p, g, p + 0x8du);
              for (int k = 0; k < 16; k++) fprintf(stderr, " %02x", MR8(g + (uint32_t)k));
              fprintf(stderr, "  \"%s\"\n", (char *)&g_mem[g]); }
            fprintf(stderr, "[netconn] byte em 0xd2b3d1 (o comparador) = 0x%02x\n", MR8(0xd2b3d1u));
            if (g_netconn >= 3 && g_netconn <= 5){
                /* NETCONN=3|4: o criador do jogo chamado DIRETO (0x8b9ae9) com um
                 * objeto de parametros construido pelas funcoes do jogo
                 * (ctor 0x8b7ea9 + setters 0x8b571b/0x8b5799/0x8b56f3).  Medido
                 * no NETCONN=2: a copia params->obj feita por 0x8ec8ce le um
                 * objeto ZERADO (params+0x2e8=1/0 na origem, 0/0 na copia), i.e.
                 * o argumento que chega la' nao e' &gm+0xc.  Passando o params
                 * explicitamente na pilha, o endereco e' o que o jogo recebe. */
                uint32_t n = 0x800, pp, obj2, strbuf, i2;
                pp = net_guest_call(c, 0x008cbd8eu, 0, 1, &n);
                if (!pp || pp == 0xFFFFFFFFu) fprintf(stderr, "[netconn] params: new falhou\n");
                else {
                    net_guest_call(c, 0x008b7ea9u, pp, 0, 0);          /* ctor  */
                    n = 32; strbuf = net_guest_call(c, 0x008cbd8eu, 0, 1, &n);
                    for (i2 = 0; addr[i2] && i2 < 31u; i2++) MR8(strbuf + i2) = (uint8_t)addr[i2];
                    MR8(strbuf + i2) = 0;
                    { uint32_t a2 = strbuf; net_guest_call(c, 0x008b571bu, pp, 1, &a2); }
                    { uint32_t a2 = 1; net_guest_call(c, 0x008b5799u, pp, 2, (uint32_t[]){0u, a2}); }
                    { uint32_t a2 = 0; net_guest_call(c, 0x008b5799u, pp, 2, (uint32_t[]){1u, a2}); }
                    { uint32_t a2 = 0xFFFFFFFFu; net_guest_call(c, 0x008b56f3u, pp, 1, &a2); }
                    fprintf(stderr, "[netconn] params novo 0x%08x: +0x8d=\"%s\" +0x2e8=%u/%u\n",
                            pp, (char *)&g_mem[pp + 0x8du], nc_dw(pp, 0x2e8u), nc_dw(pp, 0x2ecu));
                    { uint32_t aa[4];
                      aa[0] = pp; aa[1] = 0; aa[2] = (g_netconn == 3) ? arg : 0u;
                      aa[3] = (g_netconn == 4) ? arg : 0u;
                      obj2 = net_guest_call(c, 0x008b9ae9u, gm, 4, aa); }
                    fprintf(stderr, "[netconn] 0x8b9ae9(gm, params, 0, %u, %u) -> objeto 0x%08x\n",
                            (g_netconn == 3) ? arg : 0u, (g_netconn == 4) ? arg : 0u, obj2);
                    if (obj2 && obj2 != 0xFFFFFFFFu){
                        MR32(gm + 0x1ecu) = obj2;
                        MR32(gm + 0x1e8u) = obj2 + 8u;
                        { uint32_t tag = 0x008b82f9u;
                          net_guest_call(c, 0x008b84a6u, gm + 0x4cu, 1, &tag); }
                        fprintf(stderr, "[netconn] objeto(N) vt=0x%08x +0x1c(estado)=%u +0x20=%u"
                                        " +0x210=0x%08x +0x214=0x%08x +0xac=0x%08x +0x8a8=%u"
                                        " | copia +0x8d=\"%s\"\n",
                                nc_dw(obj2, 0), nc_dw(obj2, 0x1cu), nc_dw(obj2, 0x20u),
                                nc_dw(obj2, 0x210u), nc_dw(obj2, 0x214u), nc_dw(obj2, 0xacu),
                                (unsigned)MR8(obj2 + 0x8a8u), (char *)&g_mem[obj2 + 0x560u + 0x8du]);
                        { uint32_t gate = net_guest_call(c, 0x008b988cu, gm, 0, 0);
                          fprintf(stderr, "[netconn] 0x8b988c(gm) = 0x%08x (gate do send)\n", gate); }
                    }
                }
            }
            if (g_netconn == 5){
                /* Medido no NETCONN=2: a copia params->objeto dentro de 0x8ec8ce
                 * le um objeto ZERADO (nao gm+0xc).  Se o ponteiro que chega la'
                 * e' 0, entao 0x8b5714(0) devolve 0x8d e o comparador de endereco
                 * le MR8(0x8d).  Escrever "127.0.0.1" ali mede, isolado, se o
                 * ramo de CLIENTE (0x8ec92d) e' o que cria o socket. */
                const char *p5 = "127.0.0.1"; int k5;
                fprintf(stderr, "[netconn] 0x8d comprometido=%d; antes=0x%02x\n",
                        (int)mem_is_committed(0x80u), (unsigned)MR8(0x8du));
                if (mem_is_committed(0x80u)){
                    for (k5 = 0; p5[k5]; k5++) MR8(0x8du + (uint32_t)k5) = (uint8_t)p5[k5];
                    MR8(0x8du + (uint32_t)k5) = 0;
                }
                fprintf(stderr, "[netconn] agora em 0x8d: \"%s\"\n", (char *)&g_mem[0x8du]);
            }
            if (g_netconn < 3 || g_netconn == 5 || (g_netconn >= 6 && g_netconn != 8)) {
              /* (card t_f1923052) NETCONN>=6: o arg de 0x8ba16d e' o PONTEIRO
               * do params, nao a porta.  Desmonte (0x8ba181): 0x8ba16d empilha
               * [&gm+0xc, 0, 0, arg] e 0x8b9ae9 repassa [arg, 0, 0, &gm+0xc]
               * como 5 args para 0x8ec8ce, cujo 2o arg ([ebp+0xc]) e' o
               * params de 0x8b83f2/0x8b5714 -- i.e. o MESMO que 0x8ba16d
               * recebe em [ebp+8].  Medido no R75 com arg=porta: o init leu
               * params=0x4887 (nao comprometido) => copia zerada => ramo
               * HOST/-615. */
              uint32_t a16 = (g_netconn >= 6) ? (gm + 0xcu) : arg;
              uint32_t r = net_guest_call(c, 0x008ba16du, gm, 1, &a16);
              fprintf(stderr, "[netconn] 0x8ba16d(gm=0x%08x, arg=0x%08x%s) -> 0x%08x\n",
                      gm, a16, (g_netconn >= 6) ? " =&gm+0xc (params)" : "", r); }
            /* (card t_2614471c) NETCONN=8: exercitar a ENTRADA DE JOIN DO PROPRIO
             * JOGO.  0x8ba16d so' CRIA (e poe [gm+0x1e8] != 0, o que faria o
             * guard `cmp [gm+0x1e8],0 / jne` das quatro entradas abortar), por
             * isso aqui 0x8ba16d NAO e' chamado.  As quatro entradas publicas
             * do GameManager (vt 0x18/0x1c/0x20/0x0c = 0x8ba28e/0x8ba30f/
             * 0x8ba38d/0x8ba40e) montam os args, chamam 0x8b7ce3(gm,&l1,&l2)
             * (lista de enderecos locais do driver), o criador interno
             * (0x8b9ec2/0x8b9f6c/0x8ba016/0x8ba0c3) e, por dentro dele,
             * 0x8b9a88 (new 0xa08 + ctor 0x8ee84b + 0x8e9f2f: cria E comeca).
             * args de teste: NETCONN_ENTRY (default 0x8ba30f), NETCONN_A1/A2/A3. */
            if (g_netconn >= 8){
                uint32_t entry = 0x008ba30fu, a1 = 0, a2 = 0, a3 = 0;
                const char *e8 = getenv("NETCONN_ENTRY");
                if (e8 && *e8) entry = (uint32_t)strtoul(e8, 0, 0);
                if ((e8 = getenv("NETCONN_A1"))) a1 = (uint32_t)strtoul(e8, 0, 0);
                if ((e8 = getenv("NETCONN_A2"))) a2 = (uint32_t)strtoul(e8, 0, 0);
                if ((e8 = getenv("NETCONN_A3"))) a3 = (uint32_t)strtoul(e8, 0, 0);
                { uint32_t aa8[3]; aa8[0]=a1; aa8[1]=a2; aa8[2]=a3;
                  uint32_t jr;
                  fprintf(stderr, "[join] entrada=0x%08x gm=0x%08x a1=0x%08x a2=0x%08x"
                                  " a3=0x%08x | ANTES [gm+0x1e8]=0x%08x [gm+0x1ec]=0x%08x"
                                  " [gm+0x21c]=0x%08x sockets=%u send=%u\n",
                          entry, gm, a1, a2, a3, nc_dw(gm, 0x1e8u), nc_dw(gm, 0x1ecu),
                          nc_dw(gm, 0x21cu), g_ws_socket_n, g_ws_send_n);
                  jr = net_guest_call(c, entry, gm, 3, aa8);
                  fprintf(stderr, "[join] 0x%08x -> eax=0x%08x | [gm+0x1e8]=0x%08x"
                                  " [gm+0x1ec]=0x%08x [gm+0x21c]=0x%08x | sockets=%u send=%u\n",
                          entry, jr, nc_dw(gm, 0x1e8u), nc_dw(gm, 0x1ecu),
                          nc_dw(gm, 0x21cu), g_ws_socket_n, g_ws_send_n); }
                netop_postjoin(c);   /* card t_d200d196: resposta TID=9 pos-join */
                { uint32_t sub8 = nc_dw(gm, 0x1e8u), o8 = sub8 ? sub8 - 8u : 0;
                  if (o8 && mem_is_committed(o8 + 0x228u)){
                      uint32_t p = nc_dw(o8, 0xcu); char nm[48]; int k = 0;
                      for (; k < 47 && p && mem_is_committed(p + (uint32_t)k)
                             && MR8(p + (uint32_t)k); k++) nm[k] = (char)MR8(p + (uint32_t)k);
                      nm[k] = 0;
                      fprintf(stderr, "[join] objeto=0x%08x vt=0x%08x estado(+0x1c)=%u"
                                      " +0x9c=0x%08x +0x228=0x%08x | nome(+0xc)=0x%08x \"%s\"\n",
                              o8, nc_dw(o8, 0u), nc_dw(o8, 0x1cu), nc_dw(o8, 0x9cu),
                              nc_dw(o8, 0x228u), p, (p && k) ? nm : ""); }
                  if (tr) fprintf(stderr, "[join] hub=0x%08x A16[+0xac]=0x%08x vt=0x%08x"
                                          " | runner[+0xe4]=0x%08x vt=0x%08x +0x24=0x%08x"
                                          " | port[+0xe0]=0x%08x vt=0x%08x +4=0x%08x"
                                          " +0x18=%u +0x8=0x%08x\n",
                          tr, nc_dw(tr, 0xacu), nc_dw(tr, 0xacu) ? nc_dw(nc_dw(tr, 0xacu), 0) : 0,
                          nc_dw(tr, 0xe4u), nc_dw(tr, 0xe4u) ? nc_dw(nc_dw(tr, 0xe4u), 0) : 0,
                          nc_dw(tr, 0xe4u) ? nc_dw(nc_dw(tr, 0xe4u), 0x24u) : 0,
                          nc_dw(tr, 0xe0u), nc_dw(tr, 0xe0u) ? nc_dw(nc_dw(tr, 0xe0u), 0) : 0,
                          nc_dw(tr, 0xe0u) ? nc_dw(nc_dw(tr, 0xe0u), 4u) : 0,
                          nc_dw(tr, 0xe0u) ? (unsigned)MR8(nc_dw(tr, 0xe0u) + 0x18u) : 0,
                          nc_dw(tr, 0xe0u) ? nc_dw(nc_dw(tr, 0xe0u), 8u) : 0); } }
            /* (card t_2614471c) NETPUMP=<n>: o op assincrono do ServiceHub cai
             * na fila de [hub+0xe4] e o "pump" e' [hub+0xe0]->vt[2] (0x8f9826:
             * GetQueuedCompletionStatus + callbacks do port; recebe um stamp de
             * tempo, `ret 4`).  No jogo quem chama isso e' o tick do frame; aqui
             * o laco de mensagens nao roda frame, entao o host chama N vezes.
             * Knob OFF por padrao (NETPUMP=0). */
            if (tr && getenv("NETPUMP") && atoi(getenv("NETPUMP")) > 0){
                uint32_t port = nc_dw(tr, 0xe0u), pump = 0, n = (uint32_t)atoi(getenv("NETPUMP"));
                if (port && mem_is_committed(port)) pump = nc_dw(nc_dw(port, 0u), 8u);
                fprintf(stderr, "[pump] port=0x%08x vt=0x%08x pump(vt[2])=0x%08x n=%u\n",
                        port, port ? nc_dw(port, 0u) : 0, pump, n);
                if (pump){
                    uint32_t i, stamp = 1;
                    for (i = 0; i < n; i++){
                        uint32_t q = nc_dw(gm, 0x1e8u);
                        uint32_t r = net_guest_call(c, pump, port, 1, &stamp);
                        stamp += 0x40u;
                        fprintf(stderr, "[pump] #%u 0x%08x(port=0x%08x, t=%u) -> 0x%08x"
                                        " | estado=%u | send=%u recv=%u sockets=%u\n",
                                i, pump, port, stamp - 0x40u, r,
                                q ? nc_dw(q, 0x14u) : 0, g_ws_send_n, g_ws_recv_n, g_ws_socket_n);
                        usleep(20000);
                    }
                }
            }
            { uint32_t raw = nc_dw(gm, 0x1ecu), sub = nc_dw(gm, 0x1e8u);
              /* NETCONN=8 criou pela entrada de join: [gm+0x1ec] (ponteiro cru)
               * nao e' escrito por ela, mas [gm+0x1e8] = obj+8; reconstroi. */
              if (!raw && sub) raw = sub - 8u;
              /* (card t_f1923052) NETCONN>=7: 0x8ba16d so' CRIA; quem COMECA a
               * conexao e' 0x8e9f2f, chamado apenas de 0x8b9a88 (o irmao de
               * 0x8b9ae9 que cria+comeca), alcancado so' pelas quatro entradas
               * de join/host do GameManager (0x8b9f54/0x8b9ffe/0x8ba0ab/
               * 0x8ba155).  0x8e9f2f grava estado 1 em [this+0x14] e enfileira
               * o callback 0x8e9461 no transporte 0x11fcce0 com timeout
               * 0x2710 — args: (this=obj+8, gm, a1, a2, a3). */
              if (g_netconn == 7 && raw && raw != 0xdeadbeefu){
                  uint32_t aa[5]; aa[0]=gm; aa[1]=0; aa[2]=0; aa[3]=0; aa[4]=0;
                  uint32_t r7 = net_guest_call(c, 0x008e9f2fu, raw + 8u, 5, aa);
                  fprintf(stderr, "[netconn] 0x8e9f2f(obj+8=0x%08x, gm, 0,0,0,0) -> 0x%08x"
                                  " | estado(obj+0x1c)=%u sub+0xc=0x%08x sub+0x9c=0x%08x"
                                  " | sockets=%u send=%u\n",
                          raw + 8u, r7, nc_dw(raw, 0x1cu), nc_dw(raw + 8u, 0xcu),
                          nc_dw(raw + 8u, 0x9cu), g_ws_socket_n, g_ws_send_n);
              }
              uint32_t st = sub ? nc_dw(sub, 0x14u) : 0;
              fprintf(stderr, "[netconn] depois: [gm+0x1ec]=0x%08x (objeto) [gm+0x1e8]=0x%08x"
                              " (=objeto+8) | vt(objeto)=0x%08x vt(sub)=0x%08x"
                              " estado(sub+0x14)=%u [sub+0x208]=0x%08x\n",
                      raw, sub, raw ? nc_dw(raw, 0) : 0, sub ? nc_dw(sub, 0) : 0,
                      st, sub ? nc_dw(sub, 0x208u) : 0);
              if (raw) { uint32_t q = gm + 0xcu;
                fprintf(stderr, "[netconn] POS-CALL: params+0x8d=\"%s\" params+0x84=0x%08x"
                                " params+0x88=0x%08x params+0x2e8=%u/%u | obj+0x560: +0x2e8=%u/%u +0x2f4=0x%08x\n",
                        (char *)&g_mem[q + 0x8du], nc_dw(q, 0x84u), nc_dw(q, 0x88u),
                        nc_dw(q, 0x2e8u), nc_dw(q, 0x2ecu),
                        nc_dw(raw, 0x560u + 0x2e8u), nc_dw(raw, 0x560u + 0x2ecu),
                        nc_dw(raw, 0x560u + 0x2f4u)); }
              if (raw) { uint32_t cp = raw + 0x560u + 0x8du; char cps[40]; int k;
                for (k = 0; k < 39 && MR8(cp + (uint32_t)k); k++) cps[k] = (char)MR8(cp + (uint32_t)k);
                cps[k] = 0;
                fprintf(stderr, "[netconn] obj+0x14=0x%08x (gm=0x%08x) | copia params em obj+0x560: +0x84=0x%08x"
                                " +0x8c=%u +0x8d=\"%s\" | +0x5f4=0x%08x\n",
                        nc_dw(raw, 0x14u), gm, nc_dw(raw, 0x560u + 0x84u),
                        (unsigned)MR8(raw + 0x560u + 0x8cu), cps, nc_dw(raw, 0x560u + 0x94u)); }
              if (raw) fprintf(stderr, "[netconn] objeto: +0x1c(estado)=%u +0x20=%u +0x214=0x%08x"
                              " +0x218=0x%08x +0xa4=0x%08x +0xa8=0x%08x +0xac=0x%08x +0x8a8=%u\n",
                      nc_dw(raw, 0x1cu), nc_dw(raw, 0x20u), nc_dw(raw, 0x214u),
                      nc_dw(raw, 0x218u), nc_dw(raw, 0xa4u), nc_dw(raw, 0xa8u),
                      nc_dw(raw, 0xacu), (unsigned)MR8(raw + 0x8a8u));
              { uint32_t gate = net_guest_call(c, 0x008b988cu, gm, 0, 0);
                fprintf(stderr, "[netconn] 0x8b988c(gm) = 0x%08x  (o gate do send)\n", gate); }
              fprintf(stderr, "[netconn] HLE: sockets=%u binds=%u sendto=%u recvfrom=%u"
                              " send=%u recv=%u"
                              " | vt(sub)[0x24]=0x%08x (o send) vt(sub)[0x4c]=0x%08x (isConnected)\n",
                      g_ws_socket_n, g_ws_bind_n, g_ws_sendto_n, g_ws_recvfrom_n,
                      g_ws_send_n, g_ws_recv_n,
                      sub ? nc_dw(nc_dw(sub, 0), 0x24u) : 0,
                      sub ? nc_dw(nc_dw(sub, 0), 0x4cu) : 0); }
        }
    }
    /* os dois passos que 0x8b0f9c faz DEPOIS de criar o transporte, refeitos aqui
     * so' para LER o que eles devolvem: driver->vt[0x10]() e' um sub-objeto do
     * driver (deve carregar o endereco/porta do servidor) e o vt[4] dele e' o
     * valor que vai como arg2 para 0x8b2208 (createChannel). */
    if (drv){
        uint32_t vt = nc_dw(drv, 0), f1 = nc_dw(vt, 0x10u), sub = 0, val = 0;
        if (f1) sub = net_guest_call(c, f1, drv, 0, 0);
        fprintf(stderr, "[netinit] driver->vt[0x10]() = 0x%08x %s\n", sub,
                (sub == drv + 0x1a4u) ? "(= driver+0x1a4, como no desmonte)" : "");
        if (sub){
            uint32_t svt = nc_dw(sub, 0), f2 = svt ? nc_dw(svt, 4u) : 0;
            if (f2) val = net_guest_call(c, f2, sub, 0, 0);
            fprintf(stderr, "[netinit] sub->vt[4]() = 0x%08x (%u) — arg2 de createChannel\n", val, val);
            { int i; fprintf(stderr, "[netinit] driver+0x88:");
              for (i = 0; i < 0x28; i += 4) fprintf(stderr, " %08x", nc_dw(drv, 0x88u + (uint32_t)i));
              fprintf(stderr, "\n"); }
        }
    }
}
/* =====================================================================
 * (card t_0f3b22de) NETOPIMPL=<n> -- a interface Net no HLE: o EXECUTOR do
 * op que o runner do ServiceHub chama em 0x8f917e (`call *0x24(singleton)`).
 *
 * Medido no R78: vt[9] do singleton 0x11fc828 (vt 0xe8abc4) e' 0x8b10ad =
 * `xor eax,eax; ret 8` -- o stub da classe BASE (nenhuma implementacao
 * derivada existe no exe), entao o op devolve 0 = "nao iniciou", o job volta
 * para a lista [runner+0x33d4] com -111 e nao ha I/O nenhum.  Aqui o HLE toma
 * o slot: dispatch_patch(0x8b10ad) poe um corpo host no g_dtab e o proprio
 * `call *(%esi)` do jogo passa a chegar nele (0x8b10ad so' aparece no slot 9
 * da vtable 0xe8abc4 -- medido com tools/vtable_of.py).
 *
 * Contrato (desmonte 0x8f9159..0x8f9185):
 *   ecx = singleton [0x1135c08] (= 0x11fc828)
 *   [esp+4] = a1 = o STREAM/descritor do op (0x05feeac8 na rodada medida)
 *   [esp+8] = a2 = o PORT do op ([hub+0xe0], 0x10bb49e0)
 *   retorno != 0 = "iniciado" (runner: incl [runner+0x20]); 0 = nao iniciou
 *   (runner: loga "->N" via 0x8f8ddd e re-enfileira o job com -0x6f)
 *   o stub faz `ret 8`: o corpo host tem de popar o retorno E os 8 bytes.
 *
 * Niveis (default 0 = desligado, caminho intacto):
 *   1 = so' MEDE o que chega (mesmo retorno 0 do stub: comparacao honesta)
 *   2 = + devolve 1 ("iniciado"), ainda sem I/O
 *   3 = + envia o datagrama por um socket UDP real (pcap) e loga os bytes
 * ===================================================================== */
static int g_netopimpl = -1;
static int g_netop_installed, g_netop_n;
static void netop_dump(const char *tag, uint32_t o, uint32_t n){
    uint32_t i;
    if (!o || !mem_is_committed(o)){ fprintf(stderr, "[netop] %s=0x%08x (nao mapeado)\n", tag, o); return; }
    fprintf(stderr, "[netop] %s=0x%08x", tag, o);
    { uint32_t vt = nc_dw(o, 0); fprintf(stderr, " vt=0x%08x", vt);
      if (vt && mem_is_committed(vt)){
          fprintf(stderr, " [");
          for (i = 0; i < 14; i++) fprintf(stderr, "%s0x%08x", i ? " " : "", nc_dw(vt, i * 4u));
          fprintf(stderr, "]");
      } }
    fprintf(stderr, "\n");
    for (i = 0; i < n; i += 4){
        if (!(i & 15u)) fprintf(stderr, "[netop] %s+%03x:", tag, i);
        fprintf(stderr, " %08x", nc_dw(o, i));
        if (!((i + 4u) & 15u)) fprintf(stderr, "\n");
    }
}
/* heuristica de payload: bloco de bytes imprimiveis que o objeto referencia */
static void netop_str(const char *tag, uint32_t p, uint32_t maxn){
    uint32_t i = 0; char s[81];
    if (!p || !mem_is_committed(p)) return;
    while (i < maxn && i < 80u && mem_is_committed(p + i) && MR8(p + i) >= 32 && MR8(p + i) < 127){
        s[i] = (char)MR8(p + i); i++;
    }
    s[i] = 0;
    if (i >= 2) fprintf(stderr, "[netop] %s str(0x%08x) len=%u \"%s\"\n", tag, p, i, s);
}
/* --- o I/O do op: datagrama pelo NetSocket DO GUEST -----------------------
 * Desmonte (R79): o NetSocket e' a classe 0xe6e060:
 *   ctor 0x831423 (vt 0xe6e060, fd em +0x14 = -1, dois sockaddr em +0x18/+0x38)
 *   0x83192d(obj, sockaddr*) = open(0) [socket+bind efemero, 0x8317d8] e copia
 *                              os 16 bytes do sockaddr para obj+0x38 (o destino
 *                              que 0x8316c1 usa quando [obj+0x34] == 0)
 *   0x8316c1(obj, buf, len)  = sendto([obj+0x14], buf, len, 0, &obj+0x38, 16)
 *   o tamanho do objeto e' 0x64 (factory 0x835982: new 0x64 + ctor + open(0)).
 * Tudo isso tem corpo liftado no fntab -> net_guest_call executa o codigo do
 * PROPRIO jogo, entao o sendto cai no import #20 do WS2_32 que a HLE ja
 * implementa (contador g_ws_sendto_n + pcap), nao numa ponte host. */
static uint32_t g_netop_sock, g_netop_sock_ready, g_netop_sent;
/* (card t_d200d196) o `this` de 0x8e9f2f (= conexao+8): e' o unico caminho ate a
 * conexao no INSTANTE do op, porque [gm+0x1e8] so' e' gravado depois que a
 * entrada de join retorna.  Capturado no wrapper de simbolo (entrada), sem
 * mudar comportamento: e' so' um store num global. */
static uint32_t g_netop_conn8, g_netop_conn8_n;
static uint32_t g_netop_stream;   /* a1 do op (o descritor/stream do job) */
static uint32_t g_netop_res;      /* o objeto de resultado do nivel 7 (heap) */
static uint32_t g_netop_dbgbuf, g_netop_dbglen;   /* o datagrama montado (para a completion) */
static unsigned long netop_env_ul(const char *k, unsigned long d){
    const char *e = getenv(k);
    return (e && *e) ? strtoul(e, 0, 0) : d;
}
extern unsigned g_ws_socket_n, g_ws_sendto_n;
static uint32_t netop_send_guest(CPU *c, uint32_t gbuf, uint32_t n, const char *ip, uint32_t port){
    if (!g_netop_sock_ready){
        uint32_t osz = 0x64, obj, asz = 16, sa;
        obj = net_guest_call(c, 0x008cbd8eu, 0, 1, &osz);
        if (!obj || obj == 0xFFFFFFFFu){ fprintf(stderr, "[netop] new(0x64) falhou\n"); return 0; }
        net_guest_call(c, 0x00831423u, obj, 0, 0);                 /* NetSocket::ctor */
        sa = net_guest_call(c, 0x008cbd8eu, 0, 1, &asz);
        if (!sa || sa == 0xFFFFFFFFu){ fprintf(stderr, "[netop] new(16) falhou\n"); return 0; }
        { struct in_addr ia; uint32_t i;
          if (!inet_aton(ip, &ia)){ fprintf(stderr, "[netop] ip \"%s\" invalido\n", ip); return 0; }
          for (i = 0; i < 16; i++) MR8(sa + i) = 0;
          MR8(sa + 0) = 2; MR8(sa + 1) = 0;                        /* AF_INET */
          MR8(sa + 2) = (uint8_t)(port >> 8); MR8(sa + 3) = (uint8_t)(port & 0xffu); /* htons */
          MR32(sa + 4) = ia.s_addr; }
        { uint32_t aa[2]; aa[0] = sa; aa[1] = 0;
          net_guest_call(c, 0x0083192du, obj, 2, aa); }            /* open(0) + destino em +0x38 */
        fprintf(stderr, "[netop] NetSocket obj=0x%08x fd=[+0x14]=0x%08x destino=%s:%u"
                        " (sockaddr guest 0x%08x)\n", obj, nc_dw(obj, 0x14u), ip, port, sa);
        g_netop_sock = obj; g_netop_sock_ready = 1;
    }
    { uint32_t r = net_guest_call(c, 0x008316c1u, g_netop_sock, 2, (uint32_t[]){gbuf, n});
      g_netop_sent++;
      fprintf(stderr, "[netop] 0x8316c1 NetSocket::sendto(obj=0x%08x, buf=0x%08x, len=%u)"
                      " -> al=%u | sendto=%u sockets=%u\n", g_netop_sock, gbuf, n, r & 0xffu,
              (unsigned)g_ws_sendto_n, (unsigned)g_ws_socket_n);
      return r; }
}

/* --- (card t_d200d196) o objeto de RESULTADO da resposta assincrona -------
 * Medido no desmonte de 0x8e9461:
 *   0x8b502a(&out, res) -> 0x8b4f03(res) le GID/LID com 0x8bb572 -> 0x8bb4da,
 *     que usa a LISTA de [res+0x30] quando != 0, senao o TEXTO de [res+0xc]
 *     via 0x9f3804 (casa "KEY=" case-insensitive no proprio texto);
 *   0x8bb6e3(res, "REASON", buf, 0x100) -> 1o caracter vira codigo numerico
 *     (c=2, f=0, h=10, q=9, r=1, t=5, w=3, outro=sprintf);
 *   0x8bb572(res, "QPOS") / "QLEN" -> out+0x10 / out+0x14;
 *   0x8bb55b(res) = ([res+0x20] != 0); 0x8bb564(res) = [res+0x20].
 * Ou seja: o resultado e' um objeto da MESMA classe do stream (vt do a1), com
 * +0x20 = status de 4 chars ('queu' = queued) e o texto key-values.  Construido
 * aqui copiando o cabecalho do stream e apontando +0xc para um texto proprio;
 * +0x30 = 0 de proposito (forca o caminho de parse do TEXTO no getter).
 * ---------------------------------------------------------------------- */
static uint32_t netop_mkresult(CPU *c, uint32_t src, const char *text, uint32_t stat){
    uint32_t n = (uint32_t)strlen(text), sz = 0x40u, o, t, i, tz = n + 1u;
    o = net_guest_call(c, 0x008cbd8eu, 0, 1, &sz);
    if (!o || o == 0xFFFFFFFFu) return 0;
    for (i = 0; i < sz; i++) MR8(o + i) = 0;
    for (i = 0; i < 0x30u; i += 4u) MR32(o + i) = nc_dw(src, i);   /* vt + tag + flags */
    t = net_guest_call(c, 0x008cbd8eu, 0, 1, &tz);
    if (!t || t == 0xFFFFFFFFu) return 0;
    for (i = 0; i < n; i++) MR8(t + i) = (uint8_t)text[i];
    MR8(t + n) = 0;
    MR32(o + 0x0cu) = t;         /* ptr do texto (o getter le isto como C string) */
    MR32(o + 0x10u) = n + 1u;    /* cap */
    MR32(o + 0x14u) = n;         /* len */
    MR32(o + 0x20u) = stat;      /* 'queu' => estado 3 / 0 => estado 2 */
    return o;
}
static void netop_vt9(CPU *c){
    uint32_t a1 = MR32(c->esp + 4u), a2 = MR32(c->esp + 8u);
    uint32_t ret = MR32(c->esp), hub = nc_dw(0x11fcce0u, 0);
    int lvl = g_netopimpl < 0 ? 0 : g_netopimpl;
    uint32_t se = c->ebx, ssi = c->esi, sdi = c->edi;
    g_netop_n++;
    g_netop_stream = a1;
    if (g_netop_n <= 4 || lvl >= 3){
        fprintf(stderr, "[netop] #%d vt[9](a1=0x%08x, a2=0x%08x) this=0x%08x ret=0x%08x lvl=%d"
                        " | eax_in=0x%08x ebx=0x%08x esi=0x%08x edi=0x%08x\n"
                        "[netop]     hub=0x%08x port[hub+0xe0]=0x%08x runner[hub+0xe4]=0x%08x\n",
                g_netop_n, a1, a2, c->ecx, ret, lvl, c->eax, c->ebx, c->esi, c->edi,
                hub, nc_dw(hub, 0xe0u), nc_dw(hub, 0xe4u));
        netop_dump("a1/stream", a1, 0x48);
        { uint32_t p = nc_dw(a1, 0xcu), cap = nc_dw(a1, 0x10u), len = nc_dw(a1, 0x14u), i, tg;
          tg = nc_dw(a1, 0x18u);
          fprintf(stderr, "[netop] a1+0x18(tag)=0x%08x bytes=%c%c%c%c +0x1c(flags)=0x%08x"
                          " | payload ptr=0x%08x cap=%u len=%u\n",
                  tg, tg & 0xffu, (tg >> 8) & 0xffu, (tg >> 16) & 0xffu, (tg >> 24) & 0xffu,
                  nc_dw(a1, 0x1cu), p, cap, len);
          if (p && mem_is_committed(p) && len && len < 0x400u){
              fprintf(stderr, "[netop] payload:");
              for (i = 0; i < len; i++) fprintf(stderr, "%s%02x", (i % 16u) ? " " : "\n[netop]  ", MR8(p + i));
              fprintf(stderr, "\n[netop] payload str: \"");
              for (i = 0; i < len; i++) fprintf(stderr, "%c", (MR8(p + i) >= 32 && MR8(p + i) < 127) ? MR8(p + i) : '.');
              fprintf(stderr, "\"\n"); } }
        netop_str("a1+0", nc_dw(a1, 0), 64);
        netop_str("a1+4", nc_dw(a1, 4), 64);
        netop_str("a1+8", nc_dw(a1, 8), 64);
        netop_str("a1+c", nc_dw(a1, 0xcu), 120);
        netop_dump("a2/port", a2, 0x28);
        if (hub){
            uint32_t run = nc_dw(hub, 0xe4u);
            if (run){
                netop_dump("runner", run, 0x30);
                fprintf(stderr, "[netop] runner+0x20=%u +0x24=0x%08x +0x28=0x%08x"
                                " +0x33c0=0x%08x +0x33d4=0x%08x +0x33c8=0x%08x +0x33cc=0x%08x\n",
                        nc_dw(run, 0x20u), nc_dw(run, 0x24u), nc_dw(run, 0x28u),
                        nc_dw(run, 0x33c0u), nc_dw(run, 0x33d4u),
                        nc_dw(run, 0x33c8u), nc_dw(run, 0x33ccu));
                netop_dump("run+33c0", nc_dw(run, 0x33c0u), 0x20);
            }
            netop_dump("portobj", nc_dw(hub, 0xe0u), 0x24);
        }
    }
    if (lvl >= 3 && g_netop_n <= 16){
        /* ---- serializa o stream do job e MANDA pelo NetSocket do guest ---- */
        uint32_t tag = nc_dw(a1, 0x18u), flags = nc_dw(a1, 0x1cu);
        uint32_t p = nc_dw(a1, 0xcu), len = nc_dw(a1, 0x14u);
        const char *eip = getenv("NETOPIMPL_IP"), *ept = getenv("NETOPIMPL_PORT");
        const char *ip = (eip && *eip) ? eip : "127.0.0.1";
        uint32_t port = (ept && *ept) ? (uint32_t)strtoul(ept, 0, 0) : 18567u;
        if (!p || !mem_is_committed(p) || !len || len > 0x400u){
            fprintf(stderr, "[netop] sem payload valido (ptr=0x%08x len=%u): nao envia\n", p, len);
        } else {
            uint32_t n = 8u + len, gbuf, i;
            gbuf = net_guest_call(c, 0x008cbd8eu, 0, 1, &n);
            if (!gbuf || gbuf == 0xFFFFFFFFu){
                fprintf(stderr, "[netop] new(%u) do datagrama falhou\n", n);
            } else {
                MR32(gbuf) = tag; MR32(gbuf + 4u) = flags;
                for (i = 0; i < len; i++) MR8(gbuf + 8u + i) = MR8(p + i);
                fprintf(stderr, "[netop] datagrama %u B (tag=0x%08x flags=0x%08x payload=%u)"
                                " -> %s:%u\n", n, tag, flags, len, ip, port);
                fprintf(stderr, "[netop] dgram:");
                for (i = 0; i < n; i++) fprintf(stderr, "%s%02x", (i % 16u) ? " " : "\n[netop]  ", MR8(gbuf + i));
                fprintf(stderr, "\n");
                netop_send_guest(c, gbuf, n, ip, port);
                g_netop_dbgbuf = gbuf; g_netop_dbglen = n;
            }
        }
    }
    if (lvl == 4 && g_netop_dbgbuf && g_netop_n <= 16){
        /* ---- posta a COMPLETION no port do ServiceHub -------------------
         * O port [hub+0xe0] (vt 0xe95238) tem em +8 o objeto da fila; o
         * "post" e' 0x9fbbac(fila, d0, d1, len, data), que grava o registro
         * de 12 bytes (d0,d1,len big-endian) + payload.  O pump
         * ([hub+0xe0]->vt[2] = 0x8f9826) tira o registro com 0x9fbcb5 e
         * entrega &registro para [port+4]->vt[4] = 0x8f94b0 (o handler do
         * runner), que reconstroi a mensagem e chama o dispatcher
         * (X->vt[3]/vt[2]/vt[8] em 0x1136118 -> 0x8f8f02).
         * Aqui o payload e' o PROPRIO datagrama que saiu (um "eco" do par):
         * e' um corpo bem formado do mesmo protocolo, e o objetivo e' medir
         * o caminho da completion com GTRACE=0x8f94b0,0x8e9461,0x8ecf0c. */
        uint32_t port = nc_dw(hub, 0xe0u), q = port ? nc_dw(port, 8u) : 0;
        const char *rh = getenv("NETOPIMPL_REPLY");
        uint32_t d0 = (uint32_t)netop_env_ul("NETOPIMPL_OV", 0u);
        uint32_t d1 = (uint32_t)netop_env_ul("NETOPIMPL_KEY", 0u);
        if (!q || !mem_is_committed(q)){
            fprintf(stderr, "[netop] sem fila ([hub+0xe0]+8=%08x): nao posta completion\n", q);
        } else if (rh && *rh){
            static uint8_t tmp[512]; uint32_t m = 0;
            for (const char *h = rh; h[0] && h[1] && m < sizeof tmp; h += 2){
                char bb[3] = { h[0], h[1], 0 };
                tmp[m++] = (uint8_t)strtoul(bb, 0, 16);
            }
            if (m){ uint32_t sz = m, db = net_guest_call(c, 0x008cbd8eu, 0, 1, &sz);
                if (db && db != 0xFFFFFFFFu){
                    uint32_t i; for (i = 0; i < m; i++) MR8(db + i) = tmp[i];
                    net_guest_call(c, 0x009fbbacu, 0, 5, (uint32_t[]){q, d0, d1, m, db});
                    fprintf(stderr, "[netop] completion postada (reply custom %u B) fila=0x%08x"
                                    " d0=0x%08x d1=0x%08x\n", m, q, d0, d1);
                } }
        } else {
            uint32_t r = net_guest_call(c, 0x009fbbacu, 0, 5,
                                        (uint32_t[]){q, d0, d1, g_netop_dbglen, g_netop_dbgbuf});
            fprintf(stderr, "[netop] completion postada (eco do datagrama %u B) fila=0x%08x"
                            " d0=0x%08x d1=0x%08x -> 0x%08x | pump: NETPUMP=n entrega em 0x8f94b0\n",
                    g_netop_dbglen, q, d0, d1, r);
        }
    }
    if (lvl == 5 && g_netop_dbgbuf && g_netop_n <= 16){
        /* ---- entrega DIRETA da completion ao handler registrado ---------
         * A fila do port ([port+8]) tem o anel em +0x70/+0x78 e o post
         * 0x9fbbac devolve -1 porque [fila+0x78] (capacidade) e' 0 -- o anel
         * nao e' criado neste boot (quem o cria e' a camada de plataforma que
         * falta).  Entao entrega-se o registro DIRETO ao handler que o pump
         * chamaria: [port+4]->vt[4] = 0x8f94b0(thiscall, 1 arg = &registro).
         * Registro medido pelo consumidor: +0 = d0, +4 = d1, +8 = len,
         * +0xc = payload. */
        uint32_t port = nc_dw(hub, 0xe0u);
        uint32_t cb = port ? nc_dw(port, 4u) : 0;
        uint32_t d0 = (uint32_t)netop_env_ul("NETOPIMPL_OV", 0u);
        uint32_t d1 = (uint32_t)netop_env_ul("NETOPIMPL_KEY", 0u);
        uint32_t rsz = 12u + g_netop_dbglen, rec, i, rr;
        if (!cb) fprintf(stderr, "[netop] sem handler ([hub+0xe0]+4=0): nada a entregar\n");
        else {
            rec = net_guest_call(c, 0x008cbd8eu, 0, 1, &rsz);
            if (!rec || rec == 0xFFFFFFFFu) fprintf(stderr, "[netop] new(%u) do registro falhou\n", rsz);
            else {
                MR32(rec) = d0; MR32(rec + 4u) = d1; MR32(rec + 8u) = g_netop_dbglen;
                for (i = 0; i < g_netop_dbglen; i++) MR8(rec + 0xcu + i) = MR8(g_netop_dbgbuf + i);
                rr = net_guest_call(c, 0x008f94b0u, cb, 1, &rec);
                fprintf(stderr, "[netop] entrega direta: 0x8f94b0(this=0x%08x, rec=0x%08x)"
                                " d0=0x%08x d1=0x%08x len=%u -> 0x%08x\n",
                        cb, rec, d0, d1, g_netop_dbglen, rr);
            }
        }
    }
    if (lvl == 6 && g_netop_n <= 16){
        /* ---- entrega com o REGISTRO no formato de MENSAGEM --------------
         * Medido (R79e): entregar o registro cru em 0x8f94b0 faz o jogo
         * processar como mensagem recebida e imprimir o dump dele mesmo
         * (`<-A 0x00000000 {}` via 0x8f8861), mas SEM despachar: o id da
         * mensagem vem de X->vt[2](&msg) e o corpo de [rec+8].
         * Layout que o consumidor le (0x8f94b0) e o dump (0x8f8861):
         *   +0  = tag como BYTES ("EGAM", nao o dword invertido)
         *   +4  = flags (0x40000000)
         *   +8  = objeto de propriedades/stream (o MESMO que o jogo monta)
         *   +0xc= ponteiro do texto key-values
         *   +0x18 = tag (dword)   +0x1c = flags (word)
         * Aqui usa-se o proprio stream (a1) como objeto de propriedades. */
        uint32_t port = nc_dw(hub, 0xe0u), cb = port ? nc_dw(port, 4u) : 0;
        uint32_t tg = nc_dw(a1, 0x18u), fl = nc_dw(a1, 0x1cu), p = nc_dw(a1, 0xcu);
        uint32_t rsz = 0x30u + 0x40u, rec, rr;
        if (!cb) fprintf(stderr, "[netop] sem handler: nada a entregar (lvl6)\n");
        else {
            rec = net_guest_call(c, 0x008cbd8eu, 0, 1, &rsz);
            if (!rec || rec == 0xFFFFFFFFu) fprintf(stderr, "[netop] new(%u) do registro falhou\n", rsz);
            else {
                uint32_t i;
                for (i = 0; i < rsz; i++) MR8(rec + i) = 0;
                MR32(rec + 0u) = tg;         /* tag: o dword do stream (0x4547414d = "EGAM") */
                MR32(rec + 4u) = fl;
                MR32(rec + 8u) = p;          /* o dump (0x8f8861/0x9f398c) trata +8 como
                                              * PONTEIRO DE STRING C (strncpy com aspas) */
                MR32(rec + 0xcu) = p;
                MR32(rec + 0x18u) = tg;
                MR16(rec + 0x1cu) = (uint16_t)fl;
                rr = net_guest_call(c, 0x008f94b0u, cb, 1, &rec);
                fprintf(stderr, "[netop] entrega msg-shaped: 0x8f94b0(this=0x%08x, rec=0x%08x)"
                                " tag=0x%08x flags=0x%08x props=0x%08x text=0x%08x -> 0x%08x\n",
                        cb, rec, tg, fl, a1, p, rr);
            }
        }
    }
    if (lvl >= 7 && g_netop_n <= 16){
        /* ---- a RESPOSTA assincrona do op: chama o callback registrado -----
         * this = a CONEXAO+8, agora capturada na entrada de 0x8e9f2f
         * (g_netop_conn8): [gm+0x1e8] so' e' gravado depois que aquela entrada
         * retorna, entao no instante do op ela e' 0.
         * O despacho de 0x8e9461 (medido no desmonte):
         *   [res+0x20] == 0                      -> estado 2
         *   [res+0x20] == 0x71756575 ('queu')    -> estado 3 (sucesso) e segue
         *                                           0x8b94d7 / 0x8b0ef5 /
         *                                           0x8e8f1b / transport->vt[0x30]
         *   outro                                -> 0x8e58cc(conn, 4, status)
         * O texto do resultado passa por NETOPIMPL_TEXT para provar o
         * mapeamento dos codigos; NETOPIMPL_STAT=0 mede o estado 2.
         * Depois da chamada o GATE do send (0x8b988c(gm)) e' medido direto.
         * ------------------------------------------------------------------ */
        uint32_t gm = nc_dw(hub, 0xb8u), sub = g_netop_conn8, res, rr, gate;
        const char *txt = getenv("NETOPIMPL_TEXT");
        uint32_t st = (uint32_t)netop_env_ul("NETOPIMPL_STAT", 0x71756575u);
        if (!sub && gm) sub = nc_dw(gm, 0x1e8u);
        if (!txt || !*txt) txt = "GID=1\nLID=1\nREASON=queued\nQPOS=0\nQLEN=0\n";
        if (!sub) fprintf(stderr, "[netop] sem conexao (g_netop_conn8=0 e [gm+0x1e8]=0): nao chama 0x8e9461\n");
        else {
            uint32_t st0 = nc_dw(sub, 0x14u), p0 = nc_dw(sub, 0x208u);
            uint32_t vp = nc_dw(sub, 0u), g0 = gm ? nc_dw(gm, 0x1e8u) : 0;
            fprintf(stderr, "[netop] conexao this=0x%08x (capturada %d x em 0x8e9f2f |"
                            " [gm+0x1e8]=0x%08x) vt=0x%08x estado[+0x14]=%u [+0x1c]=0x%08x"
                            " [+0x208]=%u [+0x20c]=0x%08x [+0x210]=0x%08x [+0xc]=0x%08x\n",
                    sub, g_netop_conn8_n, g0, vp, st0, nc_dw(sub, 0x1cu), p0,
                    nc_dw(sub, 0x20cu), nc_dw(sub, 0x210u), nc_dw(sub, 0xcu));
            res = netop_mkresult(c, a1, txt, st);
            g_netop_res = res;
            if (!res) fprintf(stderr, "[netop] new do objeto de resultado falhou\n");
            else {
                fprintf(stderr, "[netop] res=0x%08x vt=0x%08x stat=0x%08x [%c%c%c%c]\n",
                        res, nc_dw(res, 0u), st,
                        st & 0xff, (st >> 8) & 0xff, (st >> 16) & 0xff, (st >> 24) & 0xff);
                rr = net_guest_call(c, 0x008e9461u, sub, 2, (uint32_t[]){res, 0u});
                gate = gm ? net_guest_call(c, 0x008b988cu, gm, 0, 0) : 0;
                fprintf(stderr, "[netop] 0x8e9461(conn=0x%08x, res=0x%08x) -> 0x%08x"
                                " | estado %u -> %u | [conn+0xbc]=0x%08x [conn+0xc0]=0x%08x"
                                " [conn+0x234]=0x%08x [conn+0x238]=0x%08x"
                                " | [+0x1c]=0x%08x [+0x208]=%u->%u [+0x20c]=0x%08x"
                                " | [gm+0x1e8]=0x%08x | GATE 0x8b988c(gm)=0x%08x\n",
                        sub, res, rr, st0, nc_dw(sub, 0x14u), nc_dw(sub, 0xbcu),
                        nc_dw(sub, 0xc0u), nc_dw(sub, 0x234u), nc_dw(sub, 0x238u),
                        nc_dw(sub, 0x1cu), p0, nc_dw(sub, 0x208u), nc_dw(sub, 0x20cu),
                        gm ? nc_dw(gm, 0x1e8u) : 0, gate);
            }
        }
    }
    c->ebx = se; c->esi = ssi; c->edi = sdi;
    c->eax = (lvl >= 2) ? 1u : 0u;
    POP32(c->eip); c->esp += 8u;
}

/* =====================================================================
 * (card t_d200d196) NETOPIMPL>=8 -- a RESPOSTA do ServiceHub DEPOIS do join.
 *
 * Medido: 0x8f94b0 (handler do port, this=port+4) le o registro
 * {+0 tag, +4 status, +8 char* texto, +0xc, +0x18, +0x1c} e monta a mensagem
 * {string texto, +0x04 [rec+0x18], +0x08 word [rec+0x1c], +0x10 [rec+0xc],
 *  +0x18 [rec+0], +0x1c [rec+4]}; depois
 *   vt[3](&msg) = 0x8f9eb6 -> devolve [rec+4] e o guarda em msg+0x20 (status)
 *   vt[2](&msg) = 0x8f9ea2 -> 0x8bb572(msg, "TID", 0)  <-- [0x1136114]="TID"
 *   vt[0x20]    = 0x8f7501 -> 0 (predicado)
 *   se 0 -> dispatch 0x8f8f02(port, &msg, id) e 0x8f8116 chama o handler
 * registrado para aquele TID (0x8e99fa: 8->0x8eb0a1, 9->0x8eb6d0, 10->...).
 * O handler do TID 9 e' 0x8eb6d0 = "GM: Received join complete for player %i."
 * (string em 0xe92a1c) e ele GRAVA ESTADO 5 em [conn+0x14] (desde que
 * vt[0x4c]() == 0, isto e' estado nao seja 7/8).  E' exatamente o estado que o
 * gate 0x8b988c aceita: [conn+0x208]==0 && (estado==5 || vt[0x4c]()).
 *
 * Ou seja: o request do op sai com TID=1 (o corpo MAGE de 70 B) e a resposta
 * do ServiceHub tem de vir com TID=9 -- o TID e' uma PROPRIEDADE DO TEXTO, nao
 * um campo do registro.  Antes isso nao era visivel: o nivel 6 entregava o
 * proprio datagrama de saida (TID=1) e caia no handler do TID 1.
 *
 * Knobs: NETOPIMPL_REPLY_TEXT (corpo), NETOPIMPL_RTAG (tag, default "MAGE"),
 * NETOPIMPL_RFLAGS (default 0 = status de SUCESSO: 0x8bb55b(msg) != 0 manda o
 * dispatch para o caminho de erro com -0x67).
 * ===================================================================== */

/* --- (card t_d200d196) achar o objeto "join request" (vt 0xe962b8) --------
 * O adapter que 0x90a343/0x8ecf0c consomem e' um descritor de 0xb4 bytes da
 * classe vt 0xe962b8 (ctor 0x90af71, chamado por 0x8ec061 em C+8).  Em vez de
 * fabricar um, varre-se a memoria comprometida pelo VPTR e usa-se o objeto
 * REAL que o jogo montou no join: vt[2] = 0x90a343 -> 0x8ecf0c(conn, [ad+8], 1).
 * ------------------------------------------------------------------------ */
static uint32_t netop_find_vt(uint32_t want, uint32_t lo, uint32_t hi, uint32_t *hits, int maxhits){
    uint32_t a; int n = 0;
    for (a = lo; a < hi; a += 0x1000u){
        uint32_t o;
        if (!mem_is_committed(a)) continue;
        for (o = 0; o < 0x1000u; o += 4u){
            if (MR32(a + o) == want){
                if (n < maxhits) hits[n] = a + o;
                n++;
                if (n >= 64) return (uint32_t)n;
            }
        }
    }
    return (uint32_t)n;
}
static void netop_postjoin(CPU *c){
    int lvl = g_netopimpl < 0 ? 0 : g_netopimpl;
    uint32_t hub, gm, conn, port, cb, rec, rr, i, gate0, gate1, st0;
    const char *txt, *et;
    uint32_t tag, flags, n, rsz, tp;
    if (lvl < 8) return;
    hub = nc_dw(0x11fcce0u, 0);
    gm  = hub ? nc_dw(hub, 0xb8u) : 0;
    conn = gm ? nc_dw(gm, 0x1e8u) : 0;
    if (!conn) conn = g_netop_conn8;
    if (conn) nett_transport_install(c);   /* card t_049ea7d0 (NETTRANSPORT) */
    port = hub ? nc_dw(hub, 0xe0u) : 0;
    cb = port ? nc_dw(port, 4u) : 0;
    txt = getenv("NETOPIMPL_REPLY_TEXT");
    if (!txt || !*txt)
        txt = "TID=9\nGID=1\nLID=1\nREASON=queued\nQPOS=0\nQLEN=0\nPORT=18567\n";
    et = getenv("NETOPIMPL_RTAG");
    tag = (et && *et) ? (uint32_t)strtoul(et, 0, 0) : 0x4547414du;   /* "MAGE" */
    flags = (uint32_t)netop_env_ul("NETOPIMPL_RFLAGS", 0u);
    gate0 = gm ? net_guest_call(c, 0x008b988cu, gm, 0, 0) : 0;
    st0 = conn ? nc_dw(conn, 0x14u) : 0;
    fprintf(stderr, "[netop] POS-JOIN: gm=0x%08x conn=0x%08x estado=%u [+0x208]=%u"
                    " [+0xc4]=0x%08x [+0xc0]=0x%08x | GATE 0x8b988c(gm)=0x%08x"
                    " | port=0x%08x handler(cb)=0x%08x\n",
            gm, conn, st0, conn ? nc_dw(conn, 0x208u) : 0, conn ? nc_dw(conn, 0xc4u) : 0,
            conn ? nc_dw(conn, 0xc0u) : 0, gate0, port, cb);
    if (!cb){
        fprintf(stderr, "[netop] POS-JOIN: sem handler no port ([hub+0xe0]+4=0): nada entregue\n");
        return;
    }
    /* (card t_0c179675) TXNDBG: a tabela de TXNs do runner (vetor em +0x2c/+0x30,
     * registros de 0x5c B, id em +0) e o objeto de despacho [cb+0x24].  E' o que
     * explica o "Unknown inbound txn (tid %i not found)": o id vem de ++[runner+0xc]
     * e so' existe para requisicoes que o proprio jogo ENVIOU (0x8f8e75). */
    { uint32_t d24 = nc_dw(cb, 0x24u), v24 = d24 ? nc_dw(d24, 0u) : 0;
      uint32_t run = cb - 4u, stt = nc_dw(run, 0x2cu), enn = nc_dw(run, 0x30u), k3;
      fprintf(stderr, "[txndbg] cb=0x%08x vt=0x%08x [cb+0x24]=0x%08x vt24=0x%08x"
                      " vt24[8]=0x%08x vt24[1c]=0x%08x vt24[20]=0x%08x"
                      " | runner=0x%08x +0xc=%u vec=0x%08x..0x%08x\n",
              cb, nc_dw(cb, 0u), d24, v24,
              (v24 && mem_is_committed(v24 + 8u)) ? nc_dw(v24, 8u) : 0,
              (v24 && mem_is_committed(v24 + 0x1cu)) ? nc_dw(v24, 0x1cu) : 0,
              (v24 && mem_is_committed(v24 + 0x20u)) ? nc_dw(v24, 0x20u) : 0,
              run, nc_dw(run, 0xcu), stt, enn);
      if (stt && enn > stt){
          uint32_t cnt = (enn - stt) / 0x5cu;
          fprintf(stderr, "[txndbg] txns=%u\n", cnt);
          for (k3 = 0; k3 < cnt && k3 < 12u; k3++){
              uint32_t r = stt + k3 * 0x5cu;
              fprintf(stderr, "[txndbg]  #%u rec=0x%08x tid=%u st4=%u req38=0x%08x cb4c=0x%08x out58=0x%08x\n",
                      k3, r, nc_dw(r, 0u), nc_dw(r, 4u), nc_dw(r, 0x38u),
                      nc_dw(r, 0x4cu), nc_dw(r, 0x58u));
          }
      }
      /* (card t_0c179675) a tabela de HANDLERS do conn8 (0x8e5592 grava em
       * conn+0x268 + id*0x18, ids 0..0x1c, 6 dwords): e' o alvo do dispatch de
       * pacote de sistema (0x8e93e1 -> 0x8e66b8).  Imprime as entradas vivas. */
      if (conn){
          uint32_t id;
          for (id = 0; id <= 0x1cu; id++){
              uint32_t e = conn + 0x268u + id * 0x18u;
              uint32_t a0 = nc_dw(e, 0u), a1 = nc_dw(e, 4u), a2 = nc_dw(e, 8u);
              if (a0 || a2)
                  fprintf(stderr, "[txndbg]  handler[id=%u] @0x%08x = %08x %08x %08x %08x %08x %08x%s\n",
                          id, e, a0, a1, a2, nc_dw(e, 0xcu), nc_dw(e, 0x10u), nc_dw(e, 0x14u),
                          id == 9u ? "   <<< 0x8eb6d0 (join complete)" : "");
          }
      } }
    /* (card t_0c179675) NETOPIMPL_TXN=<n>: o id de txn e' ++[runner+0xc]
     * (0x8f8e75).  Para testar a rota do TID=9 e' preciso o registro existir:
     * aqui o ALOCADOR DO PROPRIO JOGO e' chamado ate' o contador chegar em n,
     * sem semear nada na mao.  Knob OFF por padrao.
     * (card t_77212523 / R210) MEDIDO: este knob e' o que faz o EGAM ser ACEITO.
     * A/B com o mesmo binario e o mesmo servidor (SCRIPT 3/5/9):
     *   sem ele  -> [printf] <-U EGAM {TID=9,...} + "Unknown inbound txn (tid 9
     *              not found).  Dropping txn..." e 0x8f94b0 devolve 0x1;
     *   com =9   -> [txndbg] allocate: +0xc=9, [printf] <-O EGAM {...} e
     *              0x8f94b0 devolve 0x0 (aceito).  Ou seja: o TID de uma
     *              resposta TEM de ser um id que o cliente alocou ao enviar um
     *              pedido (0x8f8e75 <- 0x8f8f02); 0x8f80e6 procura esse id no
     *              pool [runner+0x2c..+0x30] (0x5c B, id em +0, 128 slots =
     *              MaxDefaultSimultaneousTxnCount).  NETOPIMPL=8 (sem o bloco
     *              LVL9) entrega o EGAM mas derruba o NetClient em seguida
     *              (thread end tid=105, laço morre em present ~420): use 9+9. */
    { const char *et2 = getenv("NETOPIMPL_TXN");
      if (et2 && *et2){
          uint32_t want = (uint32_t)strtoul(et2, 0, 0), run = cb - 4u, guard = 0;
          while (nc_dw(run, 0xcu) < want && guard++ < 64u)
              net_guest_call(c, 0x008f8e75u, run, 0, 0);
          fprintf(stderr, "[txndbg] allocate: +0xc=%u (want %u) guard=%u\n",
                  nc_dw(run, 0xcu), want, guard);
      } }
    /* (card t_0c179675) NETOPIMPL_MAKECONN=1: chama 0x8edcc7 ("GM: Making host
     * connection."), o unico criador de [conn+0x164] (o transporte).
     * (card t_049ea7d0) CORRECAO do `this`: 0x8edcc7 espera a CONEXAO+8
     * (conn8 = [gm+0x1e8]), nao o objeto cru.  Prova: com esi=objeto,
     * `[esi+0xc]` = o ponteiro do NOME (0xe92750) e `[gm+0x94]` cai em .rdata
     * (medido: driver=0x8eab30, vt=0xe908e983, vt[0x10]=0) -- foi por isso que
     * o R81 viu um "endereco de pilha": a factory nunca rodou.  Com esi=conn8,
     * `[esi+0xc]` = objeto+0x14 = o GM (0x10bb4ce0), como o netconn mediu.
     * Knob OFF por padrao. */
    { const char *em = getenv("NETOPIMPL_MAKECONN");
      if (em && *em && conn){
          uint32_t raw0 = conn - 8u;
          uint32_t r0 = net_guest_call(c, 0x008edcc7u, conn, 1, (uint32_t[]){0u});
          fprintf(stderr, "[netop] MAKECONN 0x8edcc7(conn8=0x%08x raw=0x%08x) -> 0x%08x"
                          " | [+0x164]=0x%08x [raw+0x164]=0x%08x"
                          " estado=%u [+0xcc]=0x%08x [+0xd0]=0x%08x sockets=%u sendto=%u\n",
                  conn, raw0, r0, nc_dw(conn, 0x164u), nc_dw(raw0, 0x164u),
                  nc_dw(conn, 0x14u),
                  nc_dw(conn, 0xccu), nc_dw(conn, 0xd0u), g_ws_socket_n, g_ws_sendto_n);
      } }
    n = (uint32_t)strlen(txt);
    rsz = 0x30u + n + 1u;
    rec = net_guest_call(c, 0x008cbd8eu, 0, 1, &rsz);
    if (!rec || rec == 0xFFFFFFFFu){
        fprintf(stderr, "[netop] POS-JOIN: new(%u) do registro falhou\n", rsz);
        return;
    }
    for (i = 0; i < rsz; i++) MR8(rec + i) = 0;
    tp = net_guest_call(c, 0x008cbd8eu, 0, 1, (uint32_t[]){n + 1u});
    if (!tp || tp == 0xFFFFFFFFu){ fprintf(stderr, "[netop] POS-JOIN: new do texto falhou\n"); return; }
    for (i = 0; i < n; i++) MR8(tp + i) = (uint8_t)txt[i];
    MR8(tp + n) = 0;
    MR32(rec + 0x00u) = tag;
    MR32(rec + 0x04u) = flags;      /* -> msg+0x20 (status): 0 = sucesso */
    MR32(rec + 0x08u) = tp;         /* o handler le +8 como CHAR* do texto */
    MR32(rec + 0x0cu) = tp;
    MR32(rec + 0x18u) = 0;
    MR16(rec + 0x1cu) = 0;
    fprintf(stderr, "[netop] POS-JOIN entrega: 0x8f94b0(this=0x%08x, rec=0x%08x) tag=0x%08x"
                    " flags=0x%08x texto(TID=9) len=%u:\n[netop]  \"%s\"\n",
            cb, rec, tag, flags, n, txt);
    rr = net_guest_call(c, 0x008f94b0u, cb, 1, &rec);
    /* (card t_77212523 / R216) o alocador 0x8f8e75 grava em [runner+0x30]-0x5c
     * (o ULTIMO slot do pool), nao nos primeiros: o dump de cima (recs #0..#11)
     * nunca mostra o id alocado.  Aqui, DEPOIS da entrega, os 4 ultimos slots
     * mostram se o id existe e se o backend o CONSUMIU ([rec+4] vira 2 no
     * caminho aceito de 0x8f94b0). */
    if (cb){
        uint32_t run2 = cb - 4u, beg2 = nc_dw(run2, 0x2cu), end2 = nc_dw(run2, 0x30u), k4;
        if (beg2 && end2 > beg2){
            uint32_t cnt2 = (end2 - beg2) / 0x5cu;
            for (k4 = 0; k4 < cnt2 && k4 < 12u; k4++){
                uint32_t r2 = beg2 + k4 * 0x5cu;
                if (!mem_is_committed(r2)) continue;
                fprintf(stderr, "[txndbg]  pos-delivery #%u: id=%u st4=%u req38=0x%08x"
                                " cb4c=0x%08x out58=0x%08x\n",
                        k4, nc_dw(r2, 0u), nc_dw(r2, 4u), nc_dw(r2, 0x38u),
                        nc_dw(r2, 0x4cu), nc_dw(r2, 0x58u));
            }
        }
    }
    usleep(20000);
    gate1 = gm ? net_guest_call(c, 0x008b988cu, gm, 0, 0) : 0;
    if (lvl >= 9){
        /* ---- o caminho ate' ESTADO 7: o adapter vt 0xe962b8 -------------
         * 0x90a343 (vt[2]) faz: push 1; call vt[0] (= [ad+8]);
         * ecx=[ad+4]; call 0x8ecf0c(conn, [ad+8], 1) -- e 0x8ecf0c grava
         * [conn_raw+0x1c]=7 (= estado) DEPOIS de vt[0x48]() do conn+8
         * (0x8e9e0f = byte [conn+0xc1]) e de [arg1]->vt[0x14]() == 0.
         * Aqui o adapter e' o REAL (varrido por vptr). */
        uint32_t asz = 0xb4u, ad, oR, voR, foR, r14, st9, gate9, rr9, tg9;
        uint32_t craw = conn - 8u;
        oR = (g_netop_res && mem_is_committed(g_netop_res)) ? g_netop_res : 0;
        if (!oR) oR = netop_mkresult(c, 0, "TID=9\nGID=1\nLID=1\nREASON=queued\n", 0x71756575u);
        voR = oR ? nc_dw(oR, 0u) : 0;
        foR = voR ? nc_dw(voR, 0x14u) : 0;
        r14 = (oR && foR) ? net_guest_call(c, foR, oR, 0, 0) : 0;
        fprintf(stderr, "[netop] LVL9: adapter NAO existe na memoria (0 objetos);"
                        " fabricando pelo ctor real (0x90af71, 0xb4 B). R=%s=0x%08x"
                        " vt=0x%08x vt[0x14]=0x%08x -> 0x%08x | [conn+0xc1]=%u\n",
                (oR == g_netop_res) ? "res do nivel 7" : "novo", oR, voR, foR, r14,
                (unsigned)MR8(conn + 0xb9u));
        ad = net_guest_call(c, 0x008cbd8eu, 0, 1, &asz);
        if (!ad || ad == 0xFFFFFFFFu) fprintf(stderr, "[netop] LVL9: new(0xb4) falhou\n");
        else {
            net_guest_call(c, 0x0090af71u, ad, 0, 0);          /* ctor real da classe */
            MR32(ad + 4u) = craw;                              /* +4 = conexao (crua) */
            MR32(ad + 8u) = oR;                                /* +8 = o objeto do request */
            fprintf(stderr, "[netop] LVL9 ad=0x%08x vt=0x%08x +4=0x%08x (conn_raw=0x%08x)"
                            " +8=0x%08x\n", ad, nc_dw(ad, 0u), nc_dw(ad, 4u), craw, nc_dw(ad, 8u));
            /* (a) natural: [conn+0xc1] = 0 -> vt[0x48]() == 0 -> caminho de ERRO */
            st9 = nc_dw(conn, 0x14u);
            rr9 = net_guest_call(c, 0x0090a343u, ad, 0, 0);
            tg9 = gm ? net_guest_call(c, 0x008b988cu, gm, 0, 0) : 0;
            fprintf(stderr, "[netop] LVL9(a) 0x90a343 -> 0x%08x | estado %u -> %u"
                            " [+0x1c]=0x%08x [+0x208]=%u | GATE=%u\n",
                    rr9, st9, nc_dw(conn, 0x14u), nc_dw(conn, 0x1cu), nc_dw(conn, 0x208u), tg9);
            /* (b) com a flag que a camada de plataforma setaria */
            if (!MR8(conn + 0xb9u)){
                MR8(conn + 0xb9u) = 1;
                fprintf(stderr, "[netop] LVL9(b): [conn+0xc1] 0 -> 1 (flag de plataforma;"
                                " e' o vt[0x48] que 0x8ecf0c consulta)\n");
            }
            /* (c) o R do fluxo real: 0x8ecf0c exige arg1->vt[0x14]() == 0 e usa
             * arg1->vt[0xc]().  O objeto de resultado (vt 0xe8dc38) NAO serve:
             * o slot 0x14 dessa vtable e' dado ("%d."), nao codigo.  Um objeto
             * minimo da MESMA classe do adapter (vt 0xe962b8) com +0xc = +0x14 = 0
             * satisfaz os dois (vt[0x14]=0x90aeb5 -> [ecx+0xc]; vt[0xc]=0x90aeb1 -> [ecx+0x14]). */
            { uint32_t bsz = 0x20u, B = net_guest_call(c, 0x008cbd8eu, 0, 1, &bsz), i2;
              if (B && B != 0xFFFFFFFFu){
                  for (i2 = 0; i2 < bsz; i2++) MR8(B + i2) = 0;
                  MR32(B + 0) = 0x00e962b8u;
                  MR32(B + 4) = craw; MR32(B + 8) = 0; MR32(B + 0xc) = 0; MR32(B + 0x14) = 0;
                  MR32(ad + 8u) = B;
                  fprintf(stderr, "[netop] LVL9(c): arg1 = objeto minimo B=0x%08x"
                                  " (vt 0xe962b8, +0xc=0, +0x14=0) -> vt[0x14]()=%u"
                                  " | [conn+0xc1]=%u\n", B, MR32(B + 0xcu),
                          (unsigned)MR8(conn + 0xb9u));
              } }
            st9 = nc_dw(conn, 0x14u);
            gate9 = gm ? net_guest_call(c, 0x008b988cu, gm, 0, 0) : 0;
            rr9 = net_guest_call(c, 0x0090a343u, ad, 0, 0);
            usleep(30000);
            fprintf(stderr, "[netop] LVL9 0x90a343(ad=0x%08x) -> 0x%08x | estado %u -> %u"
                            " [+0x1c]=0x%08x [+0x208]=%u [+0x20c]=0x%08x"
                            " | GATE 0x8b988c(gm) %u -> 0x%08x %s\n",
                    ad, rr9, st9, nc_dw(conn, 0x14u), nc_dw(conn, 0x1cu),
                    nc_dw(conn, 0x208u), nc_dw(conn, 0x20cu), gate9,
                    gm ? net_guest_call(c, 0x008b988cu, gm, 0, 0) : 0,
                    (gm && net_guest_call(c, 0x008b988cu, gm, 0, 0)) ? "<== ABERTO" : "");
        }
    }
    fprintf(stderr, "[netop] POS-JOIN 0x8f94b0 -> 0x%08x | estado %u -> %u"
                    " [+0x1c]=0x%08x [+0x208]=%u [+0x20c]=0x%08x [+0xc4]=0x%08x"
                    " | GATE 0x8b988c(gm) %u -> 0x%08x %s\n",
            rr, st0, conn ? nc_dw(conn, 0x14u) : 0, conn ? nc_dw(conn, 0x1cu) : 0,
            conn ? nc_dw(conn, 0x208u) : 0, conn ? nc_dw(conn, 0x20cu) : 0,
            conn ? nc_dw(conn, 0xc4u) : 0, gate0, gate1, gate1 ? "<== ABERTO" : "");
}
static void netop_install(CPU *c){
    (void)c;
    if (g_netopimpl < 0) g_netopimpl = getenv("NETOPIMPL") ? atoi(getenv("NETOPIMPL")) : 0;
    if (g_netopimpl <= 0 || g_netop_installed) return;
    g_netop_installed = 1;
    dispatch_patch(0x008b10adu, netop_vt9);
    fprintf(stderr, "[netop] NETOPIMPL=%d: vt[9] 0x8b10ad -> HLE | singleton[0x1135c08]=0x%08x"
                    " vt=0x%08x vt[9]=0x%08x\n", g_netopimpl, nc_dw(0x1135c08u, 0),
            nc_dw(nc_dw(0x1135c08u, 0), 0), nc_dw(nc_dw(nc_dw(0x1135c08u, 0), 0), 0x24u));
}
/* (card t_ae6813ae) 0x8492e9 e' o CLASSIFICADOR do datagrama NPP do connect:
 * le 4 bits (classe -> *[esp+4]) e 8 bits (flags -> *edx) do reader em [nc+0xfc]
 * e devolve al=1 se o estado do reader nao mudou.  E' chamada DIRETA de
 * 0x82bfa5, entao so' um wrapper mostra a classe lida.  NCPARSE=1 liga o log. */
void sub_008492e9_lifted(CPU *c);
void sub_008492e9(CPU *c){
    static int on = -1, n = 0;
    if (on < 0) on = getenv("NCPARSE") ? atoi(getenv("NCPARSE")) : 0;
    uint32_t par = c->ecx;
    int okp = par && mem_is_committed(par + 0x18u);
    uint32_t pcode = mem_is_committed(c->esp + 4u) ? MR32(c->esp + 4u) : 0;
    uint32_t pflag = c->edx;
    uint32_t bp0 = okp ? MR32(par + 0x10u) : 0xffffffffu;
    uint32_t av0 = okp ? MR32(par + 0x18u) : 0;
    sub_008492e9_lifted(c);
    if (on && n < 60){
        fprintf(stderr, "[nc] 0x8492e9 parser=0x%08x bitpos %u->%u bits=%u class=%d"
                        " flags=0x%02x ret=%u\n", par, bp0,
                okp ? MR32(par + 0x10u) : 0xffffffffu, av0,
                (pcode && mem_is_committed(pcode)) ? (int)MR32(pcode) : -1,
                (pflag && mem_is_committed(pflag)) ? (unsigned)MR8(pflag) : 0u,
                (unsigned)c->eax);
        /* (card t_66db0ab8) quem chama o classificador no laco de "74 xx":
         * backtrace na 26a e na 41a chamada (antes/depois do roster ack). */
        if (n == 26 || n == 41){ extern void guest_backtrace(CPU*, int);
            fprintf(stderr, "[nc] backtrace do 0x8492e9 na chamada #%d:\n", n);
            guest_backtrace(c, 14); }
    }
    n++;
}
void sub_0082bfa5(CPU *c){
    static int on = -1;
    netop_install(c);
    if (on < 0){
        int lvl = 0;
        { const char *e = getenv("NCSEND"); if (e && *e) lvl = atoi(e); }
        g_nc_bridge = lvl >= 2; g_nc_rx = lvl >= 3;
        on = (getenv("NCDBG") ? 1 : 0) | (lvl > 0);
        g_nc_on = on;
    }
    if (g_netinit < 0) g_netinit = getenv("NETINIT") ? atoi(getenv("NETINIT")) : 0;
    if (g_netconn < 0) g_netconn = getenv("NETCONN") ? atoi(getenv("NETCONN")) : 0;
    if (g_netinit && !g_netinit_done){
        /* (card t_ad424024) Antes isto exigia o singleton 0x11fcce0 vazio.  Com
         * o front end desenhando (gate do FORCEJOIN), o MENU inicializa esse
         * singleton antes do dispatch 400, e o NETCONN=8 nunca rodava: o join
         * do proprio jogo tomava o caminho dele, sem [conn+0x164].  O que
         * interessa ao knob e' criar a conexao (0x8ba30f) quando ela ainda nao
         * existe -- o guard do proprio jogo ([gm+0x1e8] != 0) aborta sozinho
         * se ja' existir. */
        g_netinit_done = 1;
        { uint32_t hub0 = nc_dw(0x11fcce0u, 0), gm0 = hub0 ? nc_dw(hub0, 0xb8u) : 0;
          uint32_t c0 = gm0 ? nc_dw(gm0, 0x1e8u) : 0;
          if (hub0) fprintf(stderr, "[netinit] hub ja' existe (0x%08x, gm=0x%08x, [gm+0x1e8]=0x%08x):"
                                    " NETCONN roda mesmo assim\n", hub0, gm0, c0); }
        net_bootstrap(c, "0x82bfa5 (connect step do NetClient)");
    }
    if (!on){ sub_0082bfa5_lifted(c); return; }
    sub_0082bfa5_log(c, 1);
    sub_0082bfa5_lifted(c);
    sub_0082bfa5_log(c, 0);
}

/* =====================================================================
 * (card t_51ab1fc5) NPPH=1: os DOIS handlers do NPP e o RESPONDEDOR, medidos
 * do lado de dentro.
 *
 *  0x82bec6 = CHALLENGE (classe 2)  chamado DIRETO de 0x82c1db
 *  0x82b2d8 = ACCEPT    (classe 3)  chamado DIRETO de 0x82c1d2
 *  0x82b363 = respondedor do CHALLENGE (chamado de 0x82bf50)
 *
 * O retorno de 0x82bec6/0x82b2d8 E' o retorno de 0x82bfa5 (`jmp 0x82c1c8`
 * depois do call, sem tocar em eax: 0x82c1d0/0x82c1d9).  Ou seja: o status do
 * connectStep nas classes 2/3 nao e' o 0x12 do timeout, e' o que o handler
 * devolve -- e o laco de 0x82c4db so' continua enquanto o status for 0x12.
 * Por isso a medicao destes tres e' a prova da cadeia.
 * Sem NPPH os wrappers so' chamam o corpo liftado.  knobs OFF por padrao. */
void sub_0082bec6_lifted(CPU *c);
void sub_0082b2d8_lifted(CPU *c);
void sub_0082b363_lifted(CPU *c);
static int g_npph = -1;
static unsigned g_npph_n;
static void npph_state(const char *tag, uint32_t nc, const char *extra){
    uint32_t ad = (nc && mem_is_committed(nc + 0xbcu)) ? MR32(nc + 0xbcu) : 0;
    uint32_t par = (nc && mem_is_committed(nc + 0xfcu)) ? MR32(nc + 0xfcu) : 0;
    uint32_t bp = (par && mem_is_committed(par + 0x10u)) ? MR32(par + 0x10u) : 0xffffffffu;
    uint32_t av = (par && mem_is_committed(par + 0x18u)) ? MR32(par + 0x18u) : 0;
    uint32_t er = (par && mem_is_committed(par + 0x20u)) ? MR32(par + 0x20u) : 0xffffffffu;
    uint32_t a0 = (ad && mem_is_committed(ad + 0xa0u)) ? MR32(ad + 0xa0u) : 0xdeadbeefu;
    uint32_t a4 = (ad && mem_is_committed(ad + 0xa4u)) ? MR32(ad + 0xa4u) : 0xdeadbeefu;
    fprintf(stderr, "[npp] %s nc=0x%08x parser=0x%08x bitpos=%u bits=%u err=%u"
                    " | nc+0x8=%u nc+0xc=%u nc+0xa4=%u +0xb8=%u +0x110=%u"
                    " | adapter=0x%08x +0xa0=%u +0xa4=%u%s%s\n",
            tag, nc, par, bp, av, er,
            (nc && mem_is_committed(nc + 0xbu)) ? MR32(nc + 0x8u) : 0xffffffffu,
            (nc && mem_is_committed(nc + 0xcu)) ? MR32(nc + 0xcu) : 0xffffffffu,
            (nc && mem_is_committed(nc + 0xa4u)) ? (unsigned)MR8(nc + 0xa4u) : 0xffu,
            (nc && mem_is_committed(nc + 0xb8u)) ? MR32(nc + 0xb8u) : 0xffffffffu,
            (nc && mem_is_committed(nc + 0x110u)) ? (unsigned)MR8(nc + 0x110u) : 0xffu,
            ad, a0, a4, extra ? " | " : "", extra ? extra : "");
}
void sub_0082bec6(CPU *c){
    if (g_npph < 0) g_npph = getenv("NPPH") ? atoi(getenv("NPPH")) : 0;
    if (!g_npph){ sub_0082bec6_lifted(c); return; }
    { uint32_t nc = c->ecx;      /* c->ecx e' callee-clobbered pelo corpo */
      npph_state("CHALLENGE 0x82bec6 ENTRADA", nc, 0);
      sub_0082bec6_lifted(c);
      { char b[64]; snprintf(b, sizeof b, "ret(eax)=%u (0x%08x)", c->eax, c->eax);
        npph_state("CHALLENGE 0x82bec6 SAIDA  ", nc, b); } }
}
void sub_0082b2d8(CPU *c){
    if (g_npph < 0) g_npph = getenv("NPPH") ? atoi(getenv("NPPH")) : 0;
    if (!g_npph){ sub_0082b2d8_lifted(c); return; }
    { uint32_t nc = c->ecx;      /* c->ecx e' callee-clobbered pelo corpo */
      npph_state("ACCEPT    0x82b2d8 ENTRADA", nc, 0);
      sub_0082b2d8_lifted(c);
      { char b[64]; snprintf(b, sizeof b, "ret(eax)=%u (0x%08x)", c->eax, c->eax);
        npph_state("ACCEPT    0x82b2d8 SAIDA  ", nc, b); } }
}
void sub_0082b363(CPU *c){
    if (g_npph < 0) g_npph = getenv("NPPH") ? atoi(getenv("NPPH")) : 0;
    if (!g_npph){ sub_0082b363_lifted(c); return; }
    { uint32_t nc = c->ecx;
      if (g_npph_n++ < 24u) npph_state("RESPONDEDOR 0x82b363 ENTRADA", nc, 0);
      sub_0082b363_lifted(c);
      if (g_npph_n <= 24u){
          char b[64]; snprintf(b, sizeof b, "ret(eax)=%u (0x%08x)", c->eax, c->eax);
          npph_state("RESPONDEDOR 0x82b363 SAIDA  ", nc, b);
      } }
}

/* (card t_f2c3a270) NCMSG=1: o MONTADOR do datagrama de connect (0x82b82f) por
 * dentro.  Mede o que cada campo carrega -- arg1 (1 bit), arg2/arg3 (blocos de
 * 0x100 bits) e [NetClient+0xa8] (32 bits) -- e o estado do bit writer
 * ([NetClient+0x100]: +0 buffer, +4 capacidade, +0x14 bitpos, +0x18 bits).
 * O call de 0x82c0ec e' DIRETO (e8 3e f7 ff ff), entao o corpo liftado do
 * shard_0005.o e' renomeado para sub_0082b82f_lifted por build_f3d.sh e este
 * wrapper ocupa o simbolo.  Knob OFF por padrao (sem NCMSG = caminho intacto). */
void sub_0082b82f_lifted(CPU *c);
static uint32_t g_ncmsg_self, g_ncmsg_esp, g_ncmsg_arg2, g_ncmsg_arg3;
static int g_ncmsg = -1;
static void ncmsg_obj(const char *tag, uint32_t o){
    if (!o || !mem_is_committed(o) || !mem_is_committed(o + 0x1cu)){
        fprintf(stderr, "[nc] 82b82f %s=0x%08x (nao mapeado)\n", tag, o);
        return;
    }
    { uint32_t len = MR32(o + 0x18u), cap = MR32(o + 0x1cu);
      uint32_t src = (len >= 0x10u) ? MR32(o + 0x4u) : (o + 0x4u);
      fprintf(stderr, "[nc] 82b82f %s=0x%08x len=%u cap=%u data=0x%08x (%s)\n",
              tag, o, len, cap, src, (len >= 0x10u) ? "heap" : "inline/SSO");
      if (mem_is_committed(src)) nc_hex("    obj32", src, 0x20u); }
}
void sub_0082b82f(CPU *c){
    if (g_ncmsg < 0) g_ncmsg = getenv("NCMSG") ? 1 : 0;
    if (!g_ncmsg){ sub_0082b82f_lifted(c); return; }
    g_ncmsg_self = c->ecx;
    g_ncmsg_esp = c->esp;
    g_ncmsg_arg2 = MR32(c->esp + 8u);
    g_ncmsg_arg3 = MR32(c->esp + 0xcu);
    { uint32_t self = c->ecx, bw = nc_dw(self, 0x100u);
      fprintf(stderr, "[nc] 82b82f ENTRADA self=0x%08x arg1=0x%08x (bit=%u) arg2=0x%08x"
                      " arg3=0x%08x [self+0xa8]=0x%08x [self+0xf8]=0x%08x bw=0x%08x\n",
              self, MR32(c->esp + 4u), MR32(c->esp + 4u) & 1u, MR32(c->esp + 8u),
              MR32(c->esp + 0xcu), nc_dw(self, 0xa8u), nc_dw(self, 0xf8u), bw);
      if (bw && mem_is_committed(bw)){
          fprintf(stderr, "[nc] 82b82f   bw: +0=0x%08x +4=%u +0x14(bitpos)=%u +0x18(bits)=%u\n",
                  nc_dw(bw, 0u), nc_dw(bw, 4u), nc_dw(bw, 0x14u), nc_dw(bw, 0x18u)); }
      ncmsg_obj("arg2", MR32(c->esp + 8u));
      ncmsg_obj("arg3", MR32(c->esp + 0xcu)); }
    sub_0082b82f_lifted(c);
    { uint32_t bw = nc_dw(g_ncmsg_self, 0x100u);
      uint32_t buf = nc_dw(bw, 0u), bits = nc_dw(bw, 0x18u), pos = nc_dw(bw, 0x14u);
      uint32_t n = (bits + 7u) / 8u;
      fprintf(stderr, "[nc] 82b82f SAIDA eax=%u buf=0x%08x bits=%u bitpos=%u bytes=%u\n",
              c->eax, buf, bits, pos, n);
      /* Os dois blocos de 0x100 bits sao copias de 0x20 bytes para ebp-0x50 e
       * ebp-0x30 (memcpy_s em 0x82b867 / 0x82b8dd).  O frame do montador e'
       * g_ncmsg_esp-4 (push ebp), entao os blocos vivem em esp-0x54 / esp-0x34. */
      if (mem_is_committed(g_ncmsg_esp)) {
          nc_hex("    bloco1(ebp-0x50)", g_ncmsg_esp - 0x54u, 0x20u);
          nc_hex("    bloco2(ebp-0x30)", g_ncmsg_esp - 0x34u, 0x20u);
          nc_hex("    arg3dword", g_ncmsg_esp - 0x5cu, 0x4u);
      }
      ncmsg_obj("arg2 pos", g_ncmsg_arg2);
      ncmsg_obj("arg3 pos", g_ncmsg_arg3);
      if (buf && n && mem_is_committed(buf)) nc_hex("    montado", buf, n); }
}
static fj_fn g_fj_addr_orig;
static void fj_addr(CPU *c){     /* 0x66d731: netmgr->vt+0x10(addr_string, flag) -> addr object */
    char a[80]; a[0] = 0;
    fj_str(MR32(c->esp + 4u), a, sizeof a);
    fprintf(stderr, "[forcejoin] netmgr::createAddr self=0x%08x addr=\"%s\" flag=%u\n",
            c->ecx, a, MR32(c->esp + 8u));
    if (g_fj_addr_orig) g_fj_addr_orig(c);
    g_nc_addr_n++;
    fprintf(stderr, "[forcejoin] netmgr::createAddr -> eax=0x%08x\n", c->eax);
    nc_watch_addr(c, c->eax);
}
void bfh_forcejoin_install(void){
    if (!fj_on()) return;
    typedef void (*fj_fn2)(CPU *);
    extern fj_fn2 guest_fn_at_addr(uint32_t);
    void dispatch_patch(uint32_t, void (*)(CPU *));
    extern void mem_commit(uint32_t, uint32_t);
    mem_commit(0x0F030000u, 0x1000u);
    g_fj_scratch = 0x0F030000u;
    g_fj_bool_orig = guest_fn_at_addr(0x008570dcu);
    if (!g_fj_bool_orig){ fprintf(stderr, "[forcejoin] 0x8570dc fora da tabela; sem hook\n"); return; }
    dispatch_patch(0x008570dcu, fj_bool_get);
    g_fj_int_orig = guest_fn_at_addr(0x0085709cu);
    if (g_fj_int_orig && fj_dbg()) dispatch_patch(0x0085709cu, fj_int_get);
    g_fj_str_orig = guest_fn_at_addr(0x008570ccu);
    if (g_fj_str_orig) dispatch_patch(0x008570ccu, fj_str_get);
    g_fj_join_orig = guest_fn_at_addr(0x004f2678u);
    if (g_fj_join_orig) dispatch_patch(0x004f2678u, fj_join);
    g_fj_conn_orig = guest_fn_at_addr(0x0082c4dbu);
    if (g_fj_conn_orig) dispatch_patch(0x0082c4dbu, fj_conn);
    /* 0x82bfa5 NAO entra por dispatch_patch: o call em 0x82c4ff e' DIRETO.
     * O hook dele e' um wrapper de simbolo (sub_0082bfa5 em win32_ext.c,
     * corpo liftado renomeado para sub_0082bfa5_lifted por build_f3d.sh).
     * Knobs: NCDBG=1 / NCSEND=1. */
    g_fj_addr_orig = guest_fn_at_addr(0x0066d731u);
    if (g_fj_addr_orig) dispatch_patch(0x0066d731u, fj_addr);
    fprintf(stderr, "[forcejoin] FORCEJOIN=1: getter de bool 0x8570dc interceptado"
                    " (GSIsServer -> 0); 0x408d3b sera' chamado em FORCEJOIN_AT\n");
}

uint32_t g_eng_this = 0;
/* Devolve 1 = "o loop do engine tem de continuar".  Medido em R55: com a thread
 * do engine apenas parada (GIL entregue), hostServer fica ~minutos dentro de
 * 0x408d3b -> 0x4e54c0 -> 0x406a7a -> 0x8689bd -> 0x868a82 -> 0x86875c ->
 * 0x4b4077 -> 0x68549d -> maquina de estados em 0x684bd0 (estado 6, timeout
 * 130000 ms) SEM abrir nenhum arquivo de Levels/ -- ou seja, o carregamento
 * espera o proprio laco de frame do engine (o `call *0x2c(vt)` de 0x402476).
 * Entao, em vez de dormir, esta funcao entrega o GIL por alguns ms e manda o
 * dispatcher devolver TRUE: o laco continua rodando (update + dispatch) e o
 * objeto do engine nao e' apagado, enquanto o call roda na outra thread. */
/* (card t_ad424024) SAIDA COM LIMITE.  Depois que o join volta, o front end ja'
 * foi destruido pelo proprio 0x408d3b e o teardown do engine NAO completa:
 * medido (R84) com o main thread hospedado em sub_00860609 -> sub_00862aa6 ->
 * sub_00860ccf -> parity8 (erase de container sobre estrutura ja' liberada),
 * sem uma linha nova de log por 200 s.  Marcar [BF2Engine+0x48] faz o engine
 * entrar no caminho de quit de verdade (settings salvo, Goodbye enviado,
 * WinHttp fechado, threads 101/102 encerradas) e travar ali.  O watchdog so'
 * dispara se o guest NAO sair sozinho nesse intervalo: o processo termina com
 * exit code 0 (nao e' sinal; e' o mesmo codigo que a saida normal do guest
 * produz).  FORCEJOIN_EXIT_SECS=0 desliga o watchdog. */
/* ---- DRAINGUARD (card t_d4b723a2) -----------------------------------------
 * `0x8b93d4` e' a bomba de UMA vaga da fila de jobs do ServiceHub: recebe o
 * job (arg em [esp+4]) e roda a maquina de estados `0x8e9574`, cujo switch e'
 * sobre [job+0x208].  O drenador `0x8b9593` faz `while (fila nao vazia)
 * bomba(proximo)` e o job so' sai da fila quando essa maquina de estados o
 * conclui.
 *
 * Medido no teardown do quit forcado (R291B/R292A, gdb -p no processo preso):
 *   main -> 0x860609 -> 0x860820 -> ... -> 0x4b4c03 -> 0x8b0f01 -> 0x8b2078
 *        -> 0x8cac12 -> 0x8ca743 -> dispatch -> 0x8fd2f0 -> 0x8b35c0
 *        -> 0x8b3acb -> 0x8c8a94 -> 0x8b9ea0 -> 0x8b99a1 -> 0x8b9593
 *        -> 0x8b93d4 -> 0x8e9574
 * e ali fica para sempre: a fila tem UM job (arg=0x15879718, hub=0x158789a0,
 * valor do no' 0x15879710) com **estado 0** em [job+0x208], e estado 0 cai em
 * 0x8e9678 (nada a fazer) -- a fila nunca esvazia.  Medido com breakpoint +
 * `ignore 1 20000`: 0x8b93d4 e 0x8e9574 passam de 20 000 chamadas em < 20 s,
 * enquanto 0x8b9593 e' chamado UMA vez (o laco infinito e' o drenador).
 *
 * Politica (a mesma do DTORGUARD): um container que nao pode progredir nao tem
 * o que drenar.  Depois de DRAINGUARD pumps do MESMO job com o MESMO estado
 * (default 200) a fila e' esvaziada -- head->next = head->prev = &head, o que
 * e' exactamente o estado "vazia" que o laco testa -- e a bomba nao e' mais
 * chamada.  So' age com o quit forcado ja' marcado (g_fj_quit_marked), para
 * nao mudar nada no caminho normal (onde a fila e' drenada pelo laco de
 * frame, com o tempo a andar).  DRAINGUARD=0 desliga; DRAINGUARD=<n> muda o
 * teto.  A lista so' e' tocada depois de validada: o no' em [hub+0x21c] tem de
 * apontar de volta para este job em [no'+8]+8. */
extern void sub_008b93d4_lifted(CPU *c);
int g_fj_quit_marked = 0;
static uint32_t g_fj_quit_eng = 0;   /* BF2Engine do join, para o quit adiado */
static int      g_fj_quit_at = 0;    /* FORCEJOIN_QUIT_AT (0 = junto do join) */
static int      g_dg_lim = -1;
static uint32_t g_dg_hub, g_dg_job, g_dg_state;
static unsigned long g_dg_n, g_dg_abandoned, g_dg_calls;
void sub_008b93d4(CPU *c){
    if (g_dg_lim < 0){
        const char *e = getenv("DRAINGUARD");
        /* default 200; 0 desliga; ausente = ligado (so' no quit forcado) */
        g_dg_lim = (e && *e) ? atoi(e) : 200;
    }
    g_dg_calls++;
    const uint32_t job = MR32(c->esp + 4u), hub = c->ecx;
    if (g_dg_lim > 0 && g_fj_quit_marked
        && job && hub && hub >= 0x10000000u && hub < 0x30000000u && job >= 0x10000000u
        && mem_is_committed(job + 0x208u) && mem_is_committed(hub + 0x21cu)){
        const uint32_t st = MR32(job + 0x208u);
        if (hub != g_dg_hub || job != g_dg_job || st != g_dg_state){
            g_dg_hub = hub; g_dg_job = job; g_dg_state = st; g_dg_n = 0;
        }
        if (++g_dg_n > (unsigned long)g_dg_lim){
            const uint32_t head = hub + 0x21cu;
            uint32_t node = MR32(head), val = 0, ok = 0;
            if (node && node != head && mem_is_committed(node + 8u)){
                val = MR32(node + 8u);
                ok = mem_is_committed(val) && (val == job || val + 8u == job);
            }
            g_dg_abandoned++;
            fprintf(stderr, "[drainguard] job 0x%08x no estado %u bombeado %lu x sem sair da fila"
                            " (hub=0x%08x no'=0x%08x val=0x%08x): %s\n",
                    job, st, g_dg_n, hub, node, val,
                    ok ? "fila esvaziada (head->next=head), sem o que drenar"
                       : "lista NAO validou -- nada tocado");
            if (ok){
                MR32(head) = head; MR32(head + 4u) = head;
                g_dg_n = 0; g_dg_job = 0; g_dg_hub = 0;
                return;   /* nao ha job pendente a bombear */
            }
            g_dg_n = 0;
        }
    }
    sub_008b93d4_lifted(c);
}
extern void sub_004b4c03_lifted(CPU *c);
void sub_004b4c03(CPU *c){
    static int on = -1;
    /* default DESLIGADO: medido no R297A que o corpo de 0x4b4c03 e' quem manda
     * o TXN=Goodbye, fecha o WinHttp e encerra as threads 101/102 -- pular o
     * destrutor inteiro deixa estado sujo.  O que se pula e' o ServiceHub
     * (0x8b99a1, SERVICEHUBSKIP), que e' a parte corrompida. */
    if (on < 0){ const char *e = getenv("QUITDTORSKIP");
                 on = (e && *e) ? (*e != '0') : 0; }
    if (on && g_fj_quit_marked){
        static int said = 0;
        if (said < 4){ said++;
            fprintf(stderr, "[quitdtorskip] 0x4b4c03 (destrutor do objecto do front end"
                            " ja' destruido por 0x408d3b) NAO roda no caminho do quit forcado:"
                            " this=0x%08x eip=0x%08x -- os efeitos externos do teardown"
                            " (Usersettings.con, TXN=Goodbye, WinHttpCloseHandle, threads 101/102)"
                            " ja' foram feitos antes deste ponto\n", c->ecx, c->eip); }
        return;   /* sem corpo: nada e' demolido */
    }
    sub_004b4c03_lifted(c);
}
/* ---- LISTGUARD (card t_d4b723a2) ------------------------------------------
 * `0x8b91e5` e' o destrutor de uma lista ligada circular do ServiceHub:
 *   esi = [this]; while (esi != this) { ebx = esi; esi = [esi]; dtor(ebx);
 *                                        free(ebx); }
 * Depois do DRAINGUARD o teardown do quit forcado passa desse ponto e chega
 * aqui -- e a cadeia nao volta ao inicio: no processo preso (R294A) o
 * interpretador acumulou **545 811 139** entradas (`g_gen_calls`) e **535 525 907**
 * bails com `g_gen_bpc=0xe8c4e4` (endereco de .rdata, nao de codigo): cada
 * volta da cadeia faz uma chamada virtual num objecto ja' liberado e o
 * interpretador nao a consegue executar.  O laco nunca termina porque a lista
 * esta' ciclica/corrompida.
 * Politica (a mesma do DTORGUARD/DRAINGUARD): uma lista que nao volta ao inicio
 * nao tem o que destruir.  LISTGUARD (default 10000 nos) limita o walk; ao
 * estourar (ou ao topar um no' fora da memoria commitada) a lista e' esvaziada
 * -- [self] = [self+4] = self, exactamente o estado que o laco testa -- e o
 * resto dos nos fica por destruir (leak no teardown, que nao tem estado
 * externo a salvar).  So' age com o quit forcado marcado.  LISTGUARD=0 desliga. */
/* ---- SERVICEHUBSKIP (card t_d4b723a2) -------------------------------------
 * `0x8b99a1` e' o destrutor do ServiceHub -- o objecto que o front end ja'
 * destruido por 0x408d3b deixou meio vivo.  E' a subarvore onde ficam TODOS os
 * lacos sem fim do teardown forcado: o drenador de jobs 0x8b9593 (parado pelo
 * DRAINGUARD, estado 0 em [job+0x208]) e a lista 0x8b91e5 (parada pelo
 * LISTGUARD, this fora da janela de heap).  Ele nao tem nada voltado ao SO:
 * so' esvazia filas/listas e destroi subobjectos.  Pular o corpo deixa esses
 * objectos por libertar (leak) e o RESTO do teardown (0x4b4c03) corre igual --
 * medido: TXN=Goodbye, WinHttpCloseHandle, threads 101/102 e Usersettings.con
 * continuam a sair no log.  So' age com o quit forcado marcado.
 * SERVICEHUBSKIP=0 desliga (default: ligado). */
extern void sub_008b99a1_lifted(CPU *c);
void sub_008b99a1(CPU *c){
    static int on = -1;
    if (on < 0){ const char *e = getenv("SERVICEHUBSKIP");
                 on = (e && *e) ? (*e != '0') : 1; }
    if (on && g_fj_quit_marked){
        static int said = 0;
        if (said < 4){ said++;
            fprintf(stderr, "[servicehubskip] 0x8b99a1 (destrutor do ServiceHub do front end"
                            " ja' destruido) NAO roda no caminho do quit forcado: this=0x%08x"
                            " eip=0x%08x -- filas/listas abandonadas (leak), resto do teardown igual\n",
                    c->ecx, c->eip); }
        return;
    }
    sub_008b99a1_lifted(c);
}
/* ---- TREEGUARD (card t_d4b723a2) ------------------------------------------
 * `0x862aa6` = std::_Tree::erase(first,last) do container de managers
 * (this+0x30): por no' desliga, rebalanceia (0x860c59/0x861512), destroi o
 * valor (0x861a79) e liberta o no' (0x4032c2); o laco continua enquanto
 * [tree+0x8] (tamanho) > 0.  Quem avanca o iterador e' `0x860ccf`
 * (_Tree::iterator++), que sobe por +0x4 (pai) / +0x8 (direita) enquanto o
 * flag de nil em +0x39 for 0.
 *
 * Medido no processo preso do R299A (perf -p + bt): 64% do tempo em
 * `sub_00860ccf` e 35% em `parity8`, com a pilha
 *   main -> 0x4010xx -> 0x416574 -> 0x40ab4a -> 0x863b82 -> 0x860797
 *        -> 0x860609 -> 0x862aa6 -> 0x860ccf
 * -- a arvore de managers do front end ja' destruido tem ponteiros ciclicos e o
 * incremento nunca acha um no' nil: o teardown nao termina (R84 media 200 s
 * assim, e' o "erase de container / 0x860609" do card).
 *
 * Politica (DTORGUARD/DRAINGUARD/LISTGUARD): uma arvore que nao chega ao no'
 * nil nao tem o que apagar.  TREEGUARD (default 256 passos; 0 desliga) simula
 * o MESMO algoritmo com teto e com validacao de janela de heap; se estourar,
 * poe o tamanho da arvore em 0 -- a condicao que o laco do erase testa -- e
 * deixa o iterador no ultimo no' valido.  O no' corrente ainda e' apagado; o
 * resto fica por apagar (leak no teardown).  So' age dentro do erase
 * (g_tree_depth > 0) e com o quit forcado marcado. */
extern void sub_00862aa6_lifted(CPU *c);
extern void sub_00860ccf_lifted(CPU *c);
static uint32_t g_tree;            /* `this` do erase em curso */
static uint32_t g_tg_bad;          /* arvore posta no estado VAZIO pelo TREEGUARD */
static int      g_tree_depth;
static unsigned long g_tg_capped;
static int tg_heap(uint32_t p){
    return p >= 0x10000000u && p < 0x30000000u && mem_is_committed(p) && mem_is_committed(p + 0x39u);
}
void sub_00862aa6(CPU *c){
    uint32_t t = c->ecx, saved = g_tree;
    g_tree = t; g_tree_depth++;
    sub_00862aa6_lifted(c);
    g_tree_depth--; g_tree = saved;
}
void sub_00860ccf(CPU *c){
    static int lim = -1;
    if (lim < 0){ const char *e = getenv("TREEGUARD"); lim = (e && *e) ? atoi(e) : 256; }
    const uint32_t slot = c->ecx;
    /* `slot` e' o slot do iterador no frame do erase (pilha do guest), nao um
     * objecto de heap: valida apenas que e' memoria commitada. */
    if (lim <= 0 || !g_fj_quit_marked || g_tree_depth <= 0
        || !mem_is_committed(slot) || !mem_is_committed(slot + 3u)){
        sub_00860ccf_lifted(c); return; }
    uint32_t it = MR32(slot), eax = it, edx = 0;
    int steps = 0, cap = 0;
    if (!tg_heap(eax)) cap = 1;
    else if (MR8(eax + 0x39u)){ return; }        /* ja' e' o no' nil: nada a fazer */
    if (!cap){
        edx = MR32(eax + 0x8u);
        if (!tg_heap(edx)) cap = 1;
        else if (MR8(edx + 0x39u) == 0){
            /* L_00860ce5 / L_00860ce3: desce sempre a esquerda */
            eax = MR32(edx);
            while (!cap){
                if (!tg_heap(eax)){ cap = 1; break; }
                if (MR8(eax + 0x39u)){ MR32(slot) = edx; return; }
                edx = eax; eax = MR32(edx);
                if (++steps > lim) cap = 1;
            }
        } else {
            /* L_00860cf9 / L_00860cf0: sobe enquanto for filho direito */
            eax = MR32(eax + 0x4u);
            while (!cap){
                if (!tg_heap(eax)){ cap = 1; break; }
                if (MR8(eax + 0x39u)){ MR32(slot) = eax; return; }
                for (;;){
                    edx = MR32(slot);
                    if (edx != MR32(eax + 0x8u)){ MR32(slot) = eax; return; }
                    MR32(slot) = eax;
                    eax = MR32(eax + 0x4u);
                    if (++steps > lim){ cap = 1; break; }
                    if (!tg_heap(eax)){ cap = 1; break; }
                    if (MR8(eax + 0x39u)){ MR32(slot) = eax; return; }
                }
            }
        }
    }
    /* Arvore ciclica/invalida: o incremento nao acha o no' nil.  Termina o
     * erase e deixa a arvore no estado VAZIO que o resto do codigo testa
     * (`_Tree::_Init`: _Left = _Right = _Myhead, _Parent = 0, _Mysize = 0;
     * medido no R302A: head=0x1003ee60 com +0x38(color)=1 e +0x39(isnil)=1, e
     * o tamanho em tree+0x8).  Sem isto o laco do chamador (0x860797 ->
     * 0x860609) continua a pedir "proximo" a uma arvore com tamanho 0 e
     * ponteiros para nos -- medido no R302A: 25% em 0x860609, 18% em 0x86204e,
     * 11% em 0x860f84 (nada de incremento). */
    g_tg_capped++;
    if (tg_heap(g_tree) && mem_is_committed(g_tree + 0x8u)){
        uint32_t sz = MR32(g_tree + 0x8u);
        uint32_t head = mem_is_committed(g_tree + 4u) ? MR32(g_tree + 4u) : 0;
        /* O laco de quem chama e' `while ([obj+0x38] != 0) { erase(um no') }` e
         * [obj+0x38] e' o MESMO _Mysize em tree+0x8 (obj = tree-0x30).  Cada
         * erase DECREMENTA o tamanho: pôr 0 aqui fazia o decremento dar a volta
         * a 0xffffffff e o laco nunca terminava (medido no R303A).  Por isso o
         * tamanho fica em 1 -- o erase corrente leva-o a 0 -- e, se a MESMA
         * arvore voltar a estourar (o erase nao decrementou), cai para 0. */
        static uint32_t last_tree; static unsigned long last_n;
        int again = (last_tree == g_tree && last_n == g_tg_capped - 1);
        last_tree = g_tree; last_n = g_tg_capped;
        MR32(g_tree + 0x8u) = 0u;
        g_tg_bad = g_tree;            /* ver o guarda no 0x860609 */
        (void)again;
        if (tg_heap(head)){
            /* TODOS os tres ponteiros para o proprio _Myhead.  Medido no
             * R308A: com _Parent = 0 o `find` (0x8623af -> 0x860f84) comeca no
             * no' 0 e desce para sempre em memoria zerada (o 0 nao e' nil). */
            MR32(head) = head;            /* _Left   = _Myhead */
            MR32(head + 4u) = head;       /* _Parent = _Myhead */
            MR32(head + 0x8u) = head;     /* _Right  = _Myhead */
            MR8(head + 0x39u) = 1;        /* _Isnil = true    */
        }
        fprintf(stderr, "[treeguard] _Tree::erase em 0x%08x: incremento 0x860ccf nao achou o no'"
                        " nil em %d passos (iterador=0x%08x): tamanho era %u; arvore posta no"
                        " estado VAZIO (head=0x%08x left=right=head parent=head isnil=1); tamanho"
                        " fica em %u (1 = o erase corrente fecha-o); resto nao apagado\n",
                g_tree, steps, MR32(slot), sz, head, MR32(g_tree + 0x8u));
    } else {
        fprintf(stderr, "[treeguard] _Tree::erase: incremento sem saida e arvore 0x%08x fora da"
                        " janela de heap -- nada tocado\n", g_tree);
    }
    if (tg_heap(eax)) MR32(slot) = eax;
}
/* ---- MANAGERSKIP (card t_d4b723a2) ---------------------------------------
 * `0x860797` e' o destrutor do registry de managers/servicos do engine:
 *   while ([this+0x38] != 0) { k = [this+0x34]; no' = 0x8623af(&k);
 *                              0x860609(this, no'); }        <- find + erase
 * e depois destroi os membros (0x863759/0x8636db/0x86334f/0x503a7d/0x8636b0).
 * O proprio engine JA' disse que estes objectos nao foram limpos ("Error:
 * Service #N not cleaned up properly!!" / "Manager #N ...") -- o front end foi
 * destruido cedo por 0x408d3b.  Depois do SERVICEHUBSKIP o erase desce de 72
 * para ~35 nos e a arvore fica com ponteiros ciclicos: TREEGUARD poe a arvore
 * vazia, mas o `find` (0x8623af -> 0x860f84) volta a entrar em memoria zerada.
 * Politica: o demolidor de objectos ja' destruidos nao roda no caminho do quit
 * forcado -- o resto do teardown (settings, TXN=Goodbye, WinHttp, threads
 * 101/102, easyweb setLogger(0)) ja' correu ANTES deste ponto.  MANAGERSKIP=0
 * desliga. */
extern void sub_00860797_lifted(CPU *c);
void sub_00860797(CPU *c){
    static int on = -1;
    if (on < 0){ const char *e = getenv("MANAGERSKIP");
                 on = (e && *e) ? (*e != '0') : 1; }
    if (on && g_fj_quit_marked){
        static int said = 0;
        if (said < 4){ said++;
            fprintf(stderr, "[managerskip] 0x860797 (registry de managers do front end ja'"
                            " destruido) NAO roda no caminho do quit forcado: this=0x%08x"
                            " count=0x%08x eip=0x%08x\n",
                    c->ecx, mem_is_committed(c->ecx + 0x38u) ? MR32(c->ecx + 0x38u) : 0xffffffffu,
                    c->eip); }
        return;
    }
    sub_00860797_lifted(c);
}
/* ---- LISTGUARD2 (card t_d4b723a2) ----------------------------------------
 * `0x414b22` e' `_List::_Tidy()` de uma lista circular:
 *   head = [this+4]; first = [head]; [head] = head; [head+4] = head;
 *   [this+8] = 0;  while (node != head) { next = [node]; dtor(node, 0);
 *                                          free(node); node = next; }
 * Chamado de `0x414faa` (dtor pequeno: tidy + free([this+4])) a partir do dtor
 * `0x40ab4a` -- e o dtor de cada nó faz file I/O (`fileio_call`: medido no
 * R312A/R315B, perf 50 % `__strcmp_evex` + 17 % `getenv` + 12 %
 * `__strstr_avx512`, pilha `0x4032c2 → 0x414b22 → 0x414faa → 0x40ab4a`).
 * Com a lista ciclica (o objecto foi destruido cedo pelo 0x408d3b) o walk nunca
 * volta ao head: 3+ minutos sem uma linha nova de log (R315B).
 * Mesma politica: teto LISTGUARD2 (default 2000 nós) + validacao de heap;
 * ao estourar esvazia a lista e para (o resto dos nos fica por destruir). */
extern void sub_00414b22_lifted(CPU *c);
extern void sub_004137a5(CPU *c);
extern void sub_004032c2(CPU *c);
void sub_00414b22(CPU *c){
    static int lim = -1, said = 0;
    if (lim < 0){ const char *e = getenv("LISTGUARD2"); lim = (e && *e) ? atoi(e) : 2000; }
    const uint32_t self = c->ecx;
    uint32_t head = 0;
    if (lim <= 0 || !g_fj_quit_marked){ sub_00414b22_lifted(c); return; }
    /* `this` que nao e' objecto de heap (endereco de codigo/lixo) e' o MESMO
     * sintoma do 0x8b91e5: destrutor chamado num objecto ja' libertado.  Aqui
     * NAO se corre o corpo: a lista que ele percorre nao existe e cada no'
     * "destruido" faz file I/O com strings de lixo (o laco de 3+ minutos do
     * R315B).  Um objecto que nao existe nao tem lista para arrumar. */
    if (self < 0x10000000u || self >= 0x30000000u
        || !mem_is_committed(self + 0x8u) || !mem_is_committed(self + 4u)){
        static int said2 = 0;
        if (said2 < 4){ said2++;
            fprintf(stderr, "[listguard2] 0x414b22 _List::_Tidy com this=0x%08x fora da janela de"
                            " heap (objecto ja' destruido) -> tidy NAO roda, nada destruido\n", self); }
        return;
    }
    head = MR32(self + 4u);
    if (!head || !tg_heap(head)){ sub_00414b22_lifted(c); return; }
    const uint32_t se = c->esp, s_si = c->esi, s_di = c->edi, s_bx = c->ebx;
    uint32_t node = MR32(head);
    MR32(head) = head; MR32(head + 4u) = head; MR32(self + 0x8u) = 0;
    long n = 0;
    while (node != head){
        if (++n > (long)lim || !tg_heap(node)){
            fprintf(stderr, "[listguard2] 0x414b22 _List::_Tidy em 0x%08x: cadeia parou em %ld"
                            " nos sem voltar ao head 0x%08x (lista ciclica/invalida) -> lista"
                            " esvaziada, resto nao destruido\n", self, n, head);
            (void)said; said++;
            MR32(head) = head; MR32(head + 4u) = head;
            break;
        }
        uint32_t next = MR32(node);
        PUSH32(0x0u);  PUSH32(0x414b48u); c->ecx = node; sub_004137a5(c);
        PUSH32(node);  PUSH32(0x414b4eu); sub_004032c2(c);
        node = next;
    }
    c->esp = se; c->esi = s_si; c->edi = s_di; c->ebx = s_bx;
    POP32(c->eip);
}
/* ---- ERASEPROBE (card t_d4b723a2, medicao) --------------------------------
 * `0x860797` destroi um objecto com arvore de managers em this+0x30:
 *   while ([this+0x38] != 0) { k = [this+0x34]; no' = 0x8623af(&k);
 *                              0x860609(this, no'); }
 * e `0x860609` faz find + erase(0x862aa6) do no'.  Com ERASEPROBE=<n> cada
 * chamada imprime this/arg/contador ANTES e DEPOIS do corpo: mostra se o erase
 * decrementa o contador (a condicao do laco) ou se e' no-op num no' que ja' nao
 * esta' na arvore. */
extern void sub_00860609_lifted(CPU *c);
void sub_00860609(CPU *c){
    static int on = -1, n = 0;
    if (on < 0){ const char *e = getenv("ERASEPROBE"); on = (e && *e) ? atoi(e) : 0; }
    /* Arvore ja' posta no estado VAZIO pelo TREEGUARD: o laco de fora
     * (`while ([this+0x38] != 0)`) tem de acabar JA', sem chamar find/erase
     * outra vez num no' que ja' nao esta' na arvore.  Medido no R305A: o
     * contador descia 72 -> 35 normalmente e depois o incremento deixava de
     * achar o no' nil; a arvore fica vazia e o contador vai a 0 aqui. */
    /* tree = this + 0x30 (o _Tree do objecto), logo this = tree - 0x30 */
    if (g_tg_bad && c->ecx + 0x30u == g_tg_bad && mem_is_committed(c->ecx + 0x38u)){
        MR32(c->ecx + 0x38u) = 0;
        static int said = 0;
        if (said < 4){ said++;
            fprintf(stderr, "[treeguard] 0x860609: arvore 0x%08x ja' normalizada -> contador"
                            " [this+0x38] = 0, laco de destruicao fecha\n", g_tg_bad); }
        return;
    }
    if (on <= 0 || n >= on){ sub_00860609_lifted(c); return; }
    const uint32_t self = c->ecx, arg = MR32(c->esp + 4u);
    uint32_t end = mem_is_committed(self + 0x34u) ? MR32(self + 0x34u) : 0xffffffffu;
    uint32_t c0 = mem_is_committed(self + 0x38u) ? MR32(self + 0x38u) : 0xffffffffu;
    uint32_t t0 = mem_is_committed(self + 0x38u) ? MR32(self + 0x30u + 8u) : 0xffffffffu;
    int i = n++;
    fprintf(stderr, "[eraseprobe] #%d ANTES this=0x%08x arg=0x%08x end=0x%08x count=0x%08x"
                    " tree.size=0x%08x %s\n", i, self, arg, end, c0, t0,
            arg == end ? "(arg==end: retorno imediato)" : "");
    sub_00860609_lifted(c);
    uint32_t c1 = mem_is_committed(self + 0x38u) ? MR32(self + 0x38u) : 0xffffffffu;
    uint32_t t1 = mem_is_committed(self + 0x38u) ? MR32(self + 0x30u + 8u) : 0xffffffffu;
    fprintf(stderr, "[eraseprobe] #%d DEPOIS count=0x%08x tree.size=0x%08x delta=%d\n",
            i, c1, t1, (int)c1 - (int)c0);
}
extern void sub_008b8dc6(CPU *c);      /* dtor do valor do no'  */
extern void sub_008b81a8(CPU *c);      /* devolve o no' ao alocador */
extern void sub_008b91e5_lifted(CPU *c);
void sub_008b91e5(CPU *c){
    static int lim = -1;
    if (lim < 0){ const char *e = getenv("LISTGUARD"); lim = (e && *e) ? atoi(e) : 10000; }
    const uint32_t self = c->ecx;
    /* `this` tem de ser objecto de heap (mesma janela do DTORGUARD): um
     * endereco de codigo aqui e' chamada virtual num objecto ja' livre --
     * medido no R295A: 0x8b91e5 entrou com this=0x008b97ea e a cadeia em
     * 0xe8c6c404.  Escrever em .text (a "esvaziar") seria corromper o
     * binario do guest, por isso o walk e' que nao roda. */
    if (lim <= 0 || !g_fj_quit_marked || self < 0x10000000u || self >= 0x30000000u
        || !mem_is_committed(self) || !mem_is_committed(self + 4u)){
        static int said = 0;
        if (g_fj_quit_marked && said < 4){ said++;
            fprintf(stderr, "[listguard] 0x8b91e5: this=0x%08x fora da janela de heap"
                            " (ou LISTGUARD=0) -> walk NAO roda, nada destruido\n", self); }
        return;
    }
    const uint32_t se = c->esp, s_si = c->esi, s_di = c->edi, s_bx = c->ebx, s_bp = c->ebp;
    uint32_t node = MR32(self);
    long n = 0;
    while (node != self){
        if (++n > (long)lim || node < 0x10000000u || node >= 0x30000000u
            || !mem_is_committed(node) || !mem_is_committed(node + 8u)){
            fprintf(stderr, "[listguard] 0x8b91e5: cadeia parou em %ld nos sem voltar ao inicio"
                            " (lista=0x%08x, no'=0x%08x): lista ciclica/invalida -> esvaziada,"
                            " resto nao destruido\n", n, self, node);
            MR32(self) = self; MR32(self + 4u) = self;
            break;
        }
        uint32_t next = MR32(node);
        PUSH32(0x0u);        PUSH32(0x008b9201u); c->ecx = node;        sub_008b8dc6(c);
        PUSH32(node);        PUSH32(0x008b9209u); c->ecx = self + 0x8u; sub_008b81a8(c);
        node = next;
    }
    c->esp = se; c->esi = s_si; c->edi = s_di; c->ebx = s_bx; c->ebp = s_bp;
    POP32(c->eip);
}
static void *fj_exit_watchdog(void *arg){
    int secs = (int)(intptr_t)arg;
    sleep((unsigned)secs);
    { extern unsigned long long bfh_fault_total(void);
      fprintf(stderr, "\n[forcejoin] teardown: %d s sem chegar ao guest exit(0)."
                      " O TRABALHO EXTERNO do quit ja' foi feito (Usersettings.con, TXN=Goodbye,"
                      " WinHttpCloseHandle, threads 101/102, easyweb setLogger(0)) -- o que nao"
                      " termina e' a DEMOLICAO dos objectos que o 0x408d3b ja' destruiu"
                      " (fila de jobs -> listas do ServiceHub -> _Tree de managers -> file I/O)."
                      " host faults ate agora: %llu. saindo com exit code 0\n",
              secs, bfh_fault_total()); }
    fflush(stderr);
    _exit(0);
    return 0;
}
/* (card t_ad424024) A injecao do FORCEJOIN, isolada para poder rodar TAMBEM no
 * caminho em que o dispatcher devolve 0 (laco de frame normal do engine).
 * FORCEJOIN (card t_1bbb0b32): chama o start-game 0x408d3b uma vez com o
 * BF2Engine como `this`, depois de o getter de bool (instalado em
 * bfh_forcejoin_install) responder 0 para GSIsServer.  Assim o ramo de
 * CLIENTE roda: Key "Game"+0x1d8ab -> factory 0x44ea9a -> GameClient ->
 * vt+0x1c = o join do proprio jogo (e' ele que fala na 18567). */
/* (card t_718a8c90) FORCELEVEL -- depois que o join do cliente voltou e o GM
 * inteiro (3/5/9 + roster ack) foi consumido, o cliente fica em estado 7
 * mandando o ping tipo 7, sem pedir o mapa: quem carrega o nivel e' o FRONT
 * END, e ele ja' foi destruido pelo proprio 0x408d3b (medido R84).  Com o
 * EGAM descartado ("Unknown inbound txn (tid 9 not found)") o nome do nivel
 * nunca chega.  Este knob chama o MESMO `Game::loadLevel` que o caminho do
 * servidor chama (0x4e8f5f; R61/R64 mediram loadLevel=1 por ele) no objeto do
 * cliente ([0x116e390] = GameClient) e garante a maplist com o MAPADD.
 * FORCELEVEL=1 (ou o numero do dispatch) liga; FORCELEVEL_AT=<n> escolhe o
 * dispatch (default FORCEJOIN_AT+150). */
static void fj_level_tick(CPU *c, int fjn, int fjat){
    static int done = 0, at = -1;
    /* (card t_49baaf1c) CGLSRV=1: poe byte[ClientGameLogic+0x51]=1 ANTES do
     * loadLevel.  Esse byte e' o slot vt+0x158 (0x50edbe = `mov al,[ecx+0x51]`):
     * startLevel o le' em 0x514d8b e escolhe o rotulo "host" (1) ou "client" (0),
     * que vira o argumento v_arg1 dos scripts do nivel (`run ... host`).  Medir
     * se o mundo e' criado no ramo "host" e' a resposta direta da pergunta
     * "o cliente nunca instancia entidade porque e' cliente?". */
    { static int cs = -1;
      if (cs < 0){ const char *v = getenv("CGLSRV"); cs = (v && *v && *v != '0'); }
      if (cs){
          uint32_t lmv = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0u;
          if (lmv && mem_is_committed(lmv + 0x51u) && MR8(lmv + 0x51u) != 1u){
              static int said = 0;
              MR8(lmv + 0x51u) = 1u;
              if (said++ < 4) fprintf(stderr, "[cglsrv] d=%d byte[cgl+0x51] 0 -> 1 (rotulo \"host\")\n", fjn);
          } }
    }
    const char *e = getenv("FORCELEVEL");
    if (done || !e || !*e || *e == '0') return;
    if (at < 0){
        const char *v = getenv("FORCELEVEL_AT");
        at = (v && *v) ? atoi(v) : (fjat + 150);
    }
    if (fjn < at) return;
    done = 1;
    { extern void bfh_maplist_add_env(CPU *c);
      extern int  bfh_maplist_count_now(void);
      uint32_t g = mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0, vt = 0, fn = 0;
      int mc = bfh_maplist_count_now();
      fprintf(stderr, "[forcelevel] dispatch %d: [0x116e390](GameClient)=0x%08x maplist.count=%d\n",
              fjn, g, mc);
      if (g && mem_is_committed(g)){
          vt = MR32(g);
          fprintf(stderr, "[forcelevel]   vt=0x%08x slots: +08=0x%08x +0c=0x%08x +10=0x%08x"
                          " +14=0x%08x +18=0x%08x +1c=0x%08x +20=0x%08x +24=0x%08x +28=0x%08x\n",
                  vt,
                  mem_is_committed(vt+0x08u)?MR32(vt+0x08u):0, mem_is_committed(vt+0x0cu)?MR32(vt+0x0cu):0,
                  mem_is_committed(vt+0x10u)?MR32(vt+0x10u):0, mem_is_committed(vt+0x14u)?MR32(vt+0x14u):0,
                  mem_is_committed(vt+0x18u)?MR32(vt+0x18u):0, mem_is_committed(vt+0x1cu)?MR32(vt+0x1cu):0,
                  mem_is_committed(vt+0x20u)?MR32(vt+0x20u):0, mem_is_committed(vt+0x24u)?MR32(vt+0x24u):0,
                  mem_is_committed(vt+0x28u)?MR32(vt+0x28u):0);
      }
      if (mc <= 0){ fprintf(stderr, "[forcelevel] maplist vazia -> MAPADD do ambiente\n");
                    bfh_maplist_add_env(c);
                    fprintf(stderr, "[forcelevel] maplist.count agora=%d\n", bfh_maplist_count_now()); }
      g = mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0;
      if (g && mem_is_committed(g)) {
          vt = MR32(g);
          fn = (vt && mem_is_committed(vt + 0x20u)) ? MR32(vt + 0x20u) : 0;
          fprintf(stderr, "[forcelevel] GameClient vt[0x20]=0x%08x (%s)\n", fn,
                  (fn == 0x0046d743u) ? "STUB xor al,al;ret 4 (GameClient nao carrega nivel)" : "?");
      }
      /* O GameClient NAO tem loadLevel: vt+0x20 e' o stub 0x46d743
       * (`xor al,al; ret 4`, medido na vtable 0xd6fb64 e no binario).  O
       * carregador de verdade e' o LevelManager::startLevel 0x51415e
       * ([0x116f628]->vt+0x14), o MESMO que o Game::loadLevel do servidor
       * chama em 0x4e90xx -- ele monta `Levels/<lvl>/client.zip` pelo
       * ClientArchives.con do nivel.  Chamo com o std::string do caminho
       * montado num rascunho bem abaixo do esp (mesma tecnica do MAPADD). */
      { uint32_t ml = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0;
        uint32_t mvt = (ml && mem_is_committed(ml)) ? MR32(ml) : 0;
        uint32_t sfn = (mvt && mem_is_committed(mvt + 0x14u)) ? MR32(mvt + 0x14u) : 0;
        const char *nm = getenv("FORCELEVEL_NAME");
        fprintf(stderr, "[forcelevel] LevelManager[0x116f628]=0x%08x vt=0x%08x vt[0x14]=0x%08x"
                        " (%s)\n", ml, mvt, sfn, (sfn == 0x0051415eu) ? "startLevel" : "?");
        if (!nm || !*nm) nm = "Levels/seaside_skirmish/";
        if (!ml || !sfn || !guest_fn_at_addr(sfn)){
            fprintf(stderr, "[forcelevel] sem startLevel liftado: nao chamo\n"); fflush(stderr); return; }
        /* (card t_8aec2556) FORCELEVEL_FULL=1: em vez de chamar so' o
         * LevelManager::startLevel, chama o CHAMADOR inteiro --
         * `Game::loadLevel` 0x4e8f5f(this, &level) -- com `this` =
         * [[0x116e390]] (o GameClient).  Ele faz o pre-work (GameLogic
         * 0x44de04, MapList 0x48dad6/0x48da8e/0x48db1b, objetos por nivel
         * 0x4e5f71/0x4e3fe2/0x4e7dc0), chama o startLevel por dentro (0x4e9259,
         * o MESMO caminho do servidor) e depois `[game+0x110]=2` (0x4e9348).
         * A funcao e' do `Game` base (vtable 0xd6bf44); o GameClient tem o slot
         * +0x20 STUBADO (0x46d743), por isso chamamos o endereco direto.  O
         * `this` tem de ser o GameClient: se o layout do base for o mesmo, tudo
         * roda; se nao for, o log mostra onde parou. */
        { const char *full = getenv("FORCELEVEL_FULL");
          if (full && *full && *full != '0'){
              extern void bfh_str_build(uint32_t, const char *, uint32_t);
              uint32_t g3 = mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0;
              uint32_t ss2 = (c->esp - 0x10000u) & ~0x0fu;   /* 64 KB abaixo: fora do uso da pilha */
              uint32_t av[1];
              mem_commit(ss2, 0x1000u);
              bfh_str_build(ss2, nm, (uint32_t)strlen(nm));
              av[0] = ss2;
              fprintf(stderr, "[forcelevel] FORCELEVEL_FULL: Game::loadLevel(0x4e8f5f) this=0x%08x"
                              " level=\"%s\" ss=0x%08x\n", g3, nm, ss2);
              fflush(stderr);
              { uint32_t call_this = g3;
                /* (t_8aec2556, medido) o GameClient e' de 0x178 B (factory 0x44ea9a:
                 * `push 0x178; call new; call ctor 0x4f0ee5`) e o `Game::loadLevel`
                 * ESCREVE `[this+0x1bd]` (0x4e9247) -- 0x45 bytes ALEM do objeto, o
                 * que corrompe o bloco vizinho do heap (foi o que produziu o
                 * `refusing string object at 0x012b8018` e o pedido de 148,8 MB).
                 * FORCELEVEL_FULL=2 chama com uma COPIA-SOMBRA de 0x200 B num bloco
                 * proprio (fora do heap do guest), de modo que o byte fora do
                 * objeto caia na nossa area, e copia os 0x178 B de volta depois. */
                if (full[0] == '2'){
                    uint32_t sh = 0x0d000000u;              /* abaixo de BFH_HEAP_BASE (0x10000000) */
                    mem_commit(sh, 0x1000u);
                    memset(g_mem + sh, 0, 0x200u);
                    memcpy(g_mem + sh, g_mem + g3, 0x178u);
                    call_this = sh;
                    fprintf(stderr, "[forcelevel] FORCELEVEL_FULL=2: copia-sombra this=0x%08x"
                                    " (0x178 B copiados; o byte +0x1bd cai na sombra)\n", sh);
                    fflush(stderr);
                }
                { uint32_t rr = guest_call_this(c, 0x004e8f5fu, call_this, av, 1);
                char t2[72]; uint32_t k = 0, sz2 = MR32(ss2 + 0x14u);
                uint32_t dp2 = (MR32(ss2 + 0x18u) >= 16u) ? MR32(ss2 + 4u) : ss2 + 4u;
                if (sz2 > 64u) sz2 = 64u;
                for (; k < sz2 && mem_is_committed(dp2 + k); k++){ unsigned ch = MR8(dp2 + k);
                    t2[k] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
                t2[k] = 0;
                if (call_this != g3){
                    fprintf(stderr, "[forcelevel] sombra: [this+0x110]=0x%08x [this+0x1bd]=%u"
                                    " [this+0x9c]=%u -> copiando 0x178 B de volta\n",
                            MR32(call_this + 0x110u), MR8(call_this + 0x1bdu), MR8(call_this + 0x9cu));
                    memcpy(g_mem + g3, g_mem + call_this, 0x178u);
                    fflush(stderr);
                }
                fprintf(stderr, "[forcelevel] Game::loadLevel -> eax=0x%08x al=%u | level depois=\"%s\"\n",
                        rr, rr & 0xffu, t2); } }
              fflush(stderr);
              return;
          } }
        /* (card t_ecf4d30e) FORCELEVEL_GAME=1 / FORCELEVEL_LM=1 -- o caminho do
         * SERVIDOR com o `this` CERTO.  Duas medidas deste card explicam o muro:
         *
         *  (1) MapList::add (0x48e15d) recusa no CLIENTE porque o gate 0x48d051
         *      pergunta `[0x116e390]->QueryInterface(*[0xd3a704])` == id
         *      **0x1d4c1**; o `Game` (vt 0xd6bf44, QueryInterface 0x4f0345)
         *      responde com this+0xa8, o `GameClient` (vt 0xd6fb64, 0x4f4a00)
         *      so' aceita 1 / 0x1d4c0 / 0x1d4c2 -> 0.  Medido no R141A:
         *      `find -> al=1` e `add -> al=0 count 0 -> 0`.
         *  (2) O carregador do PROPRIO engine, `LevelManager::loadLevelClient`
         *      (LevelManager vt+0x20 = 0x4ff568 -> 0x4fb1d9 -> **0x4fa43c**),
         *      chama `[0x116e390]->vt+0x20` (0x4fa55e) -- e no GameClient esse
         *      slot e' o stub 0x46d743.  Medido com GTRACE no R140A: 0x4ff568,
         *      0x4fb1d9, 0x4fa43c e 0x4e8f5f **nunca sao chamados** no cliente
         *      (a maquina de estados do LevelManager fica dormente).
         *
         * Logo: para ativar o mundo pela via do engine e' preciso um `Game` de
         * verdade.  Ele sai da factory do registry de modulos (0x44ea40 =
         * dice.bf.gameServer): `factory(ecx=id, edx=0)` cria e devolve o objeto
         * quando `Game::QueryInterface(id)` != 0; id=1 casa sempre.
         *
         *   FORCELEVEL_GAME=1  -> cria o Game e chama 0x4e8f5f(this=Game,
         *                         &level) direto (o MESMO que 0x4e58bc chama
         *                         no servidor).
         *   FORCELEVEL_LM=1    -> poe o Game em [0x116e390] durante a chamada
         *                         e invoca o carregador do engine 0x4fa43c
         *                         (this = LevelManager), restaurando o
         *                         GameClient depois.  Precisa da maplist cheia
         *                         (MAPADD/MAPADDFLAG=1).
         *   FORCELEVEL_GAMENAME=<str> sobrescreve o nome passado (default:
         *                         o mesmo "Levels/seaside_skirmish/").
         * Knobs desligados por padrao. */
        { const char *gm = getenv("FORCELEVEL_GAME");
          const char *lmn = getenv("FORCELEVEL_LM");
          int use_gm = gm && *gm && *gm != '0';
          int use_lm = lmn && *lmn && *lmn != '0';
          if (use_gm || use_lm){
              extern void bfh_str_build(uint32_t, const char *, uint32_t);
              const char *sn = getenv("FORCELEVEL_GAMENAME");
              char lvl[96];
              uint32_t game = 0;
              if (sn && *sn){ size_t q = strlen(sn); if (q >= sizeof lvl) q = sizeof lvl - 1u;
                              memcpy(lvl, sn, q); lvl[q] = 0; }
              else snprintf(lvl, sizeof lvl, "%s", nm);
              /* o `startLevel` chamado por dentro do loadLevel monta
               * `GameModes/<mode>/<n>/...` lendo o nome do modo no GameClient
               * (vt+0xf8) -- sem isto o caminho sai `GameModes//16/`.  Este
               * bloco roda ANTES do startLevel (o knob FORCELEVEL_MODE fica
               * depois, inalcancavel por este caminho). */
              { const char *mode = getenv("FORCELEVEL_MODE");
                if (mode && *mode){
                    uint32_t g2 = mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0;
                    if (g2 && mem_is_committed(g2)){
                        uint32_t vt2 = MR32(g2);
                        uint32_t f8 = (vt2 && mem_is_committed(vt2 + 0xf8u)) ? MR32(vt2 + 0xf8u) : 0;
                        if (f8 && guest_fn_at_addr(f8)){
                            uint32_t rs = guest_call_this(c, f8, g2, 0, 0);
                            if (rs && mem_is_committed(rs + 0x1fu)){
                                bfh_str_build(rs, mode, (uint32_t)strlen(mode));
                                fprintf(stderr, "[forcelevel] GAME path: game mode do GameClient = \"%s\"\n", mode);
                            }
                        }
                    } } }
              { CPU save = *c;
                uint32_t st = (c->esp - 0x3000u) & ~0x0fu;
                mem_commit(st - 0x1000u, 0x4000u);
                c->esp = st;
                PUSH32(0x004947c0u);      /* retorno de mentira (dentro do .text) */
                c->ecx = 1u;              /* id 1 = QueryInterface devolve o proprio */
                c->edx = 0u;              /* a factory recusa edx != 0 */
                DISPATCH_CALL(c, 0x0044ea40u);
                game = c->eax;
                *c = save; }
              fprintf(stderr, "[forcelevel] factory Game(0x44ea40) id=1 -> 0x%08x (lift=%s)",
                      game, guest_fn_at_addr(0x0044ea40u) ? "ok" : "NAO");
              if (game && mem_is_committed(game)){
                  uint32_t gvt = MR32(game);
                  fprintf(stderr, " vt=0x%08x [+110]=%d [+9c]=%d [+1bd]=%d",
                          gvt, (int)MR32(game + 0x110u), (int)MR32(game + 0x9cu),
                          (int)MR32(game + 0x1bdu));
              }
              fprintf(stderr, "\n"); fflush(stderr);
              if (!game || !mem_is_committed(game) || !guest_fn_at_addr(0x004e8f5fu)){
                  fprintf(stderr, "[forcelevel] sem Game/loadLevel liftado: nao chamo\n");
                  fflush(stderr); return; }
              { uint32_t gap = 0x8000u, base, ss;
                { const char *g = getenv("FORCELEVEL_GAP"); if (g && *g) gap = (uint32_t)strtoul(g, 0, 0); }
                if (gap < 0x1000u) gap = 0x1000u;
                base = (c->esp - gap) & ~0x0fu;
                ss = base;
                mem_commit(base, gap);
                bfh_str_build(ss, lvl, (uint32_t)strlen(lvl));
                fprintf(stderr, "[forcelevel] GAME path: game=0x%08x level=\"%s\" sz=%u cap=%u ss=0x%08x"
                                " maplist.count=%d\n", game, lvl, MR32(ss + 0x14u), MR32(ss + 0x18u), ss,
                        bfh_maplist_count_now());
                if (use_lm && ml){
                    uint32_t old = mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0u;
                    uint32_t rr;
                    if (mem_is_committed(0x116e390u)) MR32(0x116e390u) = game;
                    rr = guest_call_this(c, 0x004fa43cu, ml, 0, 0);
                    if (mem_is_committed(0x116e390u)) MR32(0x116e390u) = old;
                    fprintf(stderr, "[forcelevel] LM::loadLevelClient(0x4fa43c) this=0x%08x -> eax=0x%08x al=%u"
                                    " (GameClient restaurado=0x%08x)\n", ml, rr, rr & 0xffu, old);
                }
                /* PYINIT=1 (card t_1761e352): in THIS client the exe never
                 * calls Py_Initialize -- the log shows dice_py mapped +
                 * DllMain only, no interpreter -- so the first
                 * PyImport_ImportModule of the level path (exe 0x490530) dies
                 * in PyThreadState_Get: `_PyThreadState_Current`
                 * (guest 0x70976430) is NULL -> Py_FatalError -> abort().
                 * Addresses are dice_py's export RVAs + base 0x70800000 (the
                 * abort trace pins PyThreadState_Get at 0x7082c920 = RVA
                 * 0x2c920): Py_IsInitialized 0x70830610, Py_Initialize
                 * 0x70830620.  Calls them from a private stack. */
                { const char *pi = getenv("PYINIT");
                  if (pi && *pi && *pi != '0'){
                      CPU save = *c;
                      uint32_t st = (base > 0x2000u ? base - 0x2000u : base) & ~0x0fu;
                      uint32_t was, rr2;
                      mem_commit(st, 0x2000u);
                      c->esp = st + 0x1F00u; PUSH32(0x004947c0u);
                      DISPATCH_CALL(c, 0x70830610u); was = c->eax;   /* Py_IsInitialized */
                      c->esp = st + 0x1F00u; PUSH32(0x004947c0u);
                      DISPATCH_CALL(c, 0x70830620u); rr2 = c->eax;   /* Py_Initialize */
                      *c = save;
                      fprintf(stderr, "[forcelevel] Py_IsInitialized=0x%08x Py_Initialize -> eax=0x%08x"
                                      " tstate=0x%08x\n", was, rr2, MR32(0x70976430u));
                      fflush(stderr); } }
                if (use_gm){
                    CPU save = *c;
                    uint32_t ss_top = base + (gap - 0xC00u), rr;
                    c->esp = ss_top;
                    PUSH32(ss);                 /* arg1 = &std::string do nivel */
                    PUSH32(0x004947c0u);        /* retorno de mentira */
                    c->ecx = game;
                    DISPATCH_CALL(c, 0x004e8f5fu);
                    rr = c->eax;
                    *c = save;
                    fprintf(stderr, "[forcelevel] Game::loadLevel(0x4e8f5f) this=0x%08x -> eax=0x%08x al=%u"
                                    " | depois [+110]=%d [+9c]=%d [+1bd]=%d\n",
                            game, rr, rr & 0xffu, (int)MR32(game + 0x110u),
                            (int)MR32(game + 0x9cu), (int)MR32(game + 0x1bdu));
                    /* (card t_8d23372f) possess DEPOIS do nivel: o console do
                     * level ja' terminou (loadLevel retornou).  Knob LEVELDONE. */
                    { extern void lp_level_done(CPU *c); lp_level_done(c); }
                }
                fflush(stderr);
              }
              return;
          } }
        /* (card t_8aec2556) FORCELEVEL_MODE=<nome>: o startLevel monta o caminho
         * `GameModes/<mode>/<n>/GamePlayObjects.con` (0x514761..0x514865) a
         * partir do NOME do game mode do GameClient (vt+0xf8 = std::string*,
         * copiado em 0x51473c) e do id (vt+0xfc, WORD).  No CLIENTE esse
         * std::string esta VAZIO -- a maplist nunca e' preenchida (MAPADD
         * devolve 0) -- e o caminho sai `GameModes//16/...`: o .con existe
         * dentro do server.zip do nivel como `GameModes/gpm_tdm/16/...` e NAO
         * e' encontrado, entao o mundo nao carrega.  Este knob escreve o nome
         * no objeto devolvido por vt+0xf8 antes de chamar o startLevel. */
        { const char *mode = getenv("FORCELEVEL_MODE");
          if (mode && *mode){
              uint32_t g2 = mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0;
              if (g2 && mem_is_committed(g2)){
                  uint32_t vt2 = MR32(g2);
                  uint32_t f8 = (vt2 && mem_is_committed(vt2 + 0xf8u)) ? MR32(vt2 + 0xf8u) : 0;
                  uint32_t fc = (vt2 && mem_is_committed(vt2 + 0xfcu)) ? MR32(vt2 + 0xfcu) : 0;
                  fprintf(stderr, "[forcelevel] GameClient vt+0xf8=0x%08x vt+0xfc=0x%08x\n", f8, fc);
                  if (f8 && guest_fn_at_addr(f8)){
                      uint32_t rs = guest_call_this(c, f8, g2, 0, 0);
                      fprintf(stderr, "[forcelevel] GameClient mode obj=0x%08x sz=%u cap=%u\n",
                              rs, (rs && mem_is_committed(rs + 0x1fu)) ? MR32(rs + 0x14u) : 0u,
                              (rs && mem_is_committed(rs + 0x1fu)) ? MR32(rs + 0x18u) : 0u);
                      if (rs && mem_is_committed(rs + 0x1fu)){
                          extern void bfh_str_build(uint32_t, const char *, uint32_t);
                          bfh_str_build(rs, mode, (uint32_t)strlen(mode));
                          fprintf(stderr, "[forcelevel] game mode do GameClient = \"%s\"\n", mode);
                      }
                  }
              } } }
        { extern void bfh_str_build(uint32_t, const char *, uint32_t);
          extern void bfh_hex32(const char *, uint32_t);
          CPU save = *c;
          /* (card t_8aec2556) folga da pilha entre o rascunho e o esp novo.
           * O default (0x2400) deixa 0x1800 B; o startLevel LE o argumento de
           * novo depois dos mounts (0x514972 e 0x514995), entao o objeto tem
           * de sobreviver a chamada inteira.  FORCELEVEL_GAP=<bytes> aumenta. */
          uint32_t gap = 0x2400u;
          { const char *g = getenv("FORCELEVEL_GAP"); if (g && *g) gap = (uint32_t)strtoul(g, 0, 0); }
          if (gap < 0x1000u) gap = 0x1000u;
          uint32_t base = (c->esp - gap) & ~0x0fu;
          uint32_t ss = base, r;
          uint32_t ss_top = base + (gap - 0xC00u);
          int ldbg = getenv("LEVELDBG") ? 1 : 0;
          mem_commit(base, gap);         /* a folga extra tem de estar mapeada */
          int ded_save = -1;
          const char *ds = getenv("FORCELEVEL_DED");
          if (ds && *ds && *ds != '0' && mem_is_committed(0x1174d99u)){
              ded_save = (int)MR8(0x1174d99u);
              MR8(0x1174d99u) = 1;
              fprintf(stderr, "[forcelevel] GSDedicated [0x1174d99] %d -> 1 durante o startLevel\n", ded_save);
          }
          bfh_str_build(ss, nm, (uint32_t)strlen(nm));
          c->esp = ss_top;
          PUSH32(ss);              /* arg1 = &std::string do nivel */
          PUSH32(0x0051415eu);     /* retorno de mentira dentro do .text */
          c->ecx = ml;
          fprintf(stderr, "[forcelevel] chamando startLevel(0x%08x, this=0x%08x, \"%s\")"
                          " ss=0x%08x sz=%u cap=%u esp=0x%08x gap=0x%x\n",
                  sfn, ml, nm, ss, MR32(ss+0x14u), MR32(ss+0x18u), c->esp, gap);
          if (ldbg) bfh_hex32("chamador-pre ", ss);
          fflush(stderr);
          DISPATCH_CALL(c, sfn);
          r = c->eax;
          *c = save;
          if (ldbg) bfh_hex32("chamador-pos ", ss);
          if (ded_save >= 0 && mem_is_committed(0x1174d99u)) MR8(0x1174d99u) = (uint8_t)ded_save;
          fprintf(stderr, "[forcelevel] startLevel -> eax=0x%08x al=%u\n", r, r & 0xffu);
          fflush(stderr);
        }
      }
    }
}
/* --- card t_daf65f29: a lista de soldados do front end sobrevive ao start-game ---
 * MEDIDO: os stubs getSoldierCount/getSoldierName/... do SwiffPlayer pegam o
 * servico "Backend" (EABackend, vtable 0x00d565b4, cache em 0x7064a2d0), leem
 * EABackend+0xb0 (dice::hfe::backend::ClientInterface, vtable 0x00dd3c1c) e
 * devolvem o tamanho do vetor em +0x2c..+0x30 (slot 0x24 = (end-begin)>>2).
 * 0x408d3b (start-game) TROCA esse ClientInterface por um novo e VAZIO: em
 * FORCEJOIN_AT=400 a troca acontece no dispatch 400 e o filme, que le a lista
 * em present 820, recebe 0 -> popup WEST_FE_NO_CREATED_SOLDIERS; com AT=900 a
 * leitura (820) vem antes da troca (880) e devolve 1.  O join aqui e' injetado
 * pelo harness, entao o front end nao pode perder o que ja tinha: a entrada
 * (o vetor de soldados) e' transferida para a instancia nova. */
static unsigned fj_fe_client(void){
    if (!mem_is_committed(0x7064a2d0u)) return 0;
    unsigned bk = MR32(0x7064a2d0u);
    if (!bk || !mem_is_committed(bk) || MR32(bk) != 0x00d565b4u) return 0;
    return mem_is_committed(bk + 0xb0u) ? MR32(bk + 0xb0u) : 0;
}
static void fj_fe_keep_soldiers(unsigned old_ci){
    unsigned new_ci = fj_fe_client();
    if (!old_ci || !new_ci || new_ci == old_ci) return;
    if (MR32(new_ci) != 0x00dd3c1cu || MR32(old_ci) != 0x00dd3c1cu) return;
    unsigned ob = MR32(old_ci + 0x2cu), oe = MR32(old_ci + 0x30u), oc = MR32(old_ci + 0x34u);
    unsigned nb = MR32(new_ci + 0x2cu), ne = MR32(new_ci + 0x30u);
    if (oe <= ob) { fprintf(stderr, "[forcejoin] front end: ClientInterface velho %08x sem soldados, nada a preservar\n", old_ci); return; }
    if (ne > nb) { fprintf(stderr, "[forcejoin] front end: ClientInterface novo %08x ja' tem %u soldado(s), nao mexo\n", new_ci, (ne - nb) >> 2); return; }
    MR32(new_ci + 0x2cu) = ob; MR32(new_ci + 0x30u) = oe; MR32(new_ci + 0x34u) = oc;
    MR32(old_ci + 0x2cu) = 0; MR32(old_ci + 0x30u) = 0; MR32(old_ci + 0x34u) = 0;   /* posse transferida */
    fprintf(stderr, "[forcejoin] front end: %u soldado(s) preservados no ClientInterface %08x -> %08x (vetor %08x..%08x)\n",
            (oe - ob) >> 2, old_ci, new_ci, ob, oe);
}
/* (card t_ecee9622) FORCEVIEW / VIEWWATCH -- o frame do cliente desenha o
 * objeto de "view" em [0x115cdc8]: o laco de frame (0x41005d) faz
 * view->vt+0x28 (update), +0x2c (beginRender), +0x30 (forward), +0x34
 * (endRender).  Depois do join esse objeto continua a MainMenuLogic -- e' por
 * isso que o frame e' so' UI (census 82 draws/81 ui, SetTransform=0).
 * O engine cria/troca a view em `0x4074b4(this=BF2Engine, mode)`:
 *     eax = [0x11df160]->vt+0x30(mode, [0xd3a740]=0x1d8b4, 0)   (0x407747)
 *     [0x115cdc8] = eax                                        (0x40775a)
 * e so' faz isso quando o argumento e' 0 ou um dos ids [0xd3a744]=0x1d8b5 /
 * [0xd3a748]=0x1d8b6 (0x40772e..0x407745); qualquer outro valor reaproveita a
 * view existente (0x40775f).  FORCEVIEW=<id> chama 0x4074b4 no dispatch
 * FORCEVIEW_AT (default FORCELEVEL_AT+30) e imprime a view resultante;
 * VIEWWATCH=1 imprime [0x115cdc8] sempre que ele muda. */
static void fj_view_dump(CPU *c, const char *tag, int fjn){
    uint32_t v   = mem_is_committed(0x115cdc8u) ? MR32(0x115cdc8u) : 0u;
    uint32_t vt  = (v && mem_is_committed(v)) ? MR32(v) : 0u;
    uint32_t cgl = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0u;
    uint32_t gc  = mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0u;
    fprintf(stderr, "[viewdump %s d=%d] view=0x%08x vt=0x%08x [+9]=%u | +c=0x%08x +10=0x%08x +14=0x%08x"
                    " | ClientGameLogic[0x116f628]=0x%08x vt=0x%08x | GameClient=0x%08x vt=0x%08x\n",
            tag, fjn, v, vt, (v && mem_is_committed(v+9u))?MR8(v+9u):0u,
            (v && mem_is_committed(v+0xcu))?MR32(v+0xcu):0u,
            (v && mem_is_committed(v+0x10u))?MR32(v+0x10u):0u,
            (v && mem_is_committed(v+0x14u))?MR32(v+0x14u):0u,
            cgl, (cgl && mem_is_committed(cgl))?MR32(cgl):0u,
            gc,  (gc && mem_is_committed(gc))?MR32(gc):0u);
    { uint32_t eng = mem_is_committed(0x115ca84u) ? MR32(0x115ca84u) : 0u;
      if (eng && mem_is_committed(eng + 0x1cu)){
          uint32_t r18 = MR32(eng + 0x18u), r1c = MR32(eng + 0x1cu);
          uint32_t v18 = (r18 && mem_is_committed(r18)) ? MR32(r18) : 0u;
          uint32_t v1c = (r1c && mem_is_committed(r1c)) ? MR32(r1c) : 0u;
          uint32_t b = (r1c && mem_is_committed(r1c + 0x20u)) ? MR32(r1c + 0x20u) : 0u;
          uint32_t e2 = (r1c && mem_is_committed(r1c + 0x24u)) ? MR32(r1c + 0x24u) : 0u;
          uint32_t cp = (r1c && mem_is_committed(r1c + 0x28u)) ? MR32(r1c + 0x28u) : 0u;
          fprintf(stderr, "[viewdump %s]   engine[0x115ca84]=0x%08x +18=0x%08x vt=0x%08x"
                          " | +1c=0x%08x vt=0x%08x list=[0x%08x..0x%08x) cap=0x%08x n=%u\n",
                  tag, eng, r18, v18, r1c, v1c, b, e2, cp, (e2 > b) ? (e2 - b) / 0x90u : 0u);
    { uint32_t f8 = mem_is_committed(eng + 0xf8u) ? MR32(eng + 0xf8u) : 0u;
      uint32_t f8vt = (f8 && mem_is_committed(f8)) ? MR32(f8) : 0u;
      uint32_t p = (f8 && mem_is_committed(f8 + 8u)) ? MR32(f8 + 8u) : 0u;
      uint32_t pvt = (p && mem_is_committed(p)) ? MR32(p) : 0u;
      uint32_t r10 = (r18 && mem_is_committed(r18 + 0x10u)) ? MR32(r18 + 0x10u) : 0u;
      uint32_t r10vt = (r10 && mem_is_committed(r10)) ? MR32(r10) : 0u;
      uint32_t cl = (cgl && mem_is_committed(cgl + 0x50u)) ? MR8(cgl + 0x50u) : 0u;
      fprintf(stderr, "[viewdump %s]   engine+0xf8=0x%08x vt=0x%08x +8(player?)=0x%08x vt=0x%08x"
                      " | cgl+0x50=%u | BF2Render+0x10=0x%08x vt=0x%08x\n",
              tag, f8, f8vt, p, pvt, cl, r10, r10vt);
      if (p && mem_is_committed(p)){
          fprintf(stderr, "[viewdump %s]   player: +4=0x%08x +8=0x%08x +c=0x%08x +10=0x%08x +14=0x%08x"
                          " | vt+0x54=0x%08x vt+0x60=0x%08x vt+0xd8=0x%08x\n", tag,
                  (mem_is_committed(p+4u))?MR32(p+4u):0u, (mem_is_committed(p+8u))?MR32(p+8u):0u,
                  (mem_is_committed(p+0xcu))?MR32(p+0xcu):0u, (mem_is_committed(p+0x10u))?MR32(p+0x10u):0u,
                  (mem_is_committed(p+0x14u))?MR32(p+0x14u):0u,
                  (pvt && mem_is_committed(pvt+0x54u))?MR32(pvt+0x54u):0u,
                  (pvt && mem_is_committed(pvt+0x60u))?MR32(pvt+0x60u):0u,
                  (pvt && mem_is_committed(pvt+0xd8u))?MR32(pvt+0xd8u):0u);
      } }
      { uint32_t w = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0u;
        uint32_t wvt = (w && mem_is_committed(w)) ? MR32(w) : 0u;
        uint32_t wt = (wvt && mem_is_committed(wvt + 0x30u)) ? MR32(wvt + 0x30u) : 0u;
        uint32_t w3 = 0;
        if (w && wt) w3 = guest_call_this(c, wt, w, 0, 0);
        fprintf(stderr, "[viewdump %s]   world[0x11fd0b4]=0x%08x vt=0x%08x vt+0x30=0x%08x -> 0x%08x\n",
                tag, w, wvt, wt, w3);
        if (w3 && mem_is_committed(w3)){
            uint32_t v3 = MR32(w3);
            fprintf(stderr, "[viewdump %s]     world3=0x%08x vt=0x%08x vt+0x1e8=0x%08x +0x34=%u\n", tag,
                    w3, v3, (v3 && mem_is_committed(v3+0x1e8u))?MR32(v3+0x1e8u):0u,
                    (mem_is_committed(w3+0x34u))?MR32(w3+0x34u):0u);
        } }
          if (e2 > b && mem_is_committed(b)){
              uint32_t el = MR32(b);         /* elemento 0: primeiro ponteiro */
              uint32_t evt = (el && mem_is_committed(el)) ? MR32(el) : 0u;
              fprintf(stderr, "[viewdump %s]   list[0] obj=0x%08x vt=0x%08x\n", tag, el, evt);
          }
      } }
    { int offs[3] = {0xc, 0x10, 0x14};
      for (int i = 0; i < 3; i++){
          uint32_t o = (v && mem_is_committed(v + (uint32_t)offs[i])) ? MR32(v + (uint32_t)offs[i]) : 0u;
          uint32_t ovt = (o && mem_is_committed(o)) ? MR32(o) : 0u;
          if (!o) continue;
          fprintf(stderr, "[viewdump %s]   view+0x%02x = 0x%08x vt=0x%08x | +28=0x%08x +2c=0x%08x +30=0x%08x"
                          " +6c=0x%08x +7c=0x%08x +d8=0x%08x +dc=0x%08x\n", tag, offs[i], o, ovt,
                  (ovt && mem_is_committed(ovt+0x28u))?MR32(ovt+0x28u):0u,
                  (ovt && mem_is_committed(ovt+0x2cu))?MR32(ovt+0x2cu):0u,
                  (ovt && mem_is_committed(ovt+0x30u))?MR32(ovt+0x30u):0u,
                  (ovt && mem_is_committed(ovt+0x6cu))?MR32(ovt+0x6cu):0u,
                  (ovt && mem_is_committed(ovt+0x7cu))?MR32(ovt+0x7cu):0u,
                  (ovt && mem_is_committed(ovt+0xd8u))?MR32(ovt+0xd8u):0u,
                  (ovt && mem_is_committed(ovt+0xdcu))?MR32(ovt+0xdcu):0u);
      } }
    fflush(stderr);
}
static void fj_view_tick(CPU *c, int fjn, int fjat){
    /* (card t_6473688a) VIEWNULL=<dispatch>: o bloco de render do laco de frame
     * NAO desenha mundo enquanto [0x115cdc8] (a "view" de UI) existir: em
     * 0x40ffb0 ele testa 0x4068b2(engine), que e' exatamente
     * `return [0x115cdc8] != 0`, e pula o render inteiro.  Com a view zerada o
     * caminho segue para 0x4882de (coleta) + 0x4886b5 (submissao).  VIEWNULL_KEEP=1
     * re-zera a cada dispatch (cada transicao de view reinstala uma). */
    { static int vn = -2, vkeep = -1, vz = 0, nd = 0;
      if (vn == -2){ const char *e = getenv("VIEWNULL"); vn = (e && *e) ? atoi(e) : -1;
                     { const char *k = getenv("VIEWNULL_KEEP"); vkeep = (k && *k && *k != '0'); } }
      if (vn > 0 && fjn >= vn && mem_is_committed(0x115cdc8u)){
          uint32_t cur = MR32(0x115cdc8u);
          if (cur && (vkeep || !vz)){
              extern uint32_t g_bfh_last_uiview;
              g_bfh_last_uiview = cur;      /* (card t_d0c61f18) VIEWPUSH=ui */
              MR32(0x115cdc8u) = 0;
              vz = 1;
              if (++nd <= 8 || (nd % 200) == 0)
                  fprintf(stderr, "[viewnull] dispatch %d: view 0x%08x -> 0\n", fjn, cur);
              fflush(stderr);
          } } }
    /* (card t_6473688a) VIEWREGW=1: watch de escrita no vetor de views
     * REGISTRADAS ([engine+0x1c]+0x10, a lista que 0x4882de percorre).  Se
     * ninguem escreve ali, a coleta nunca tem o que submeter.  WATCHLOG=1 mostra
     * cada mudanca com o IP culpado; VIEWREGW_DUMP=<dispatch> despeja o anel. */
    { static int rw = -1; if (rw < 0){ const char *e = getenv("VIEWREGW"); rw = (e && *e && *e != '0'); }
      if (rw){
          static int armed = 0;
          uint32_t eng = mem_is_committed(0x115ca84u) ? MR32(0x115ca84u) : 0u;
          uint32_t mgr = (eng && mem_is_committed(eng + 0x1cu)) ? MR32(eng + 0x1cu) : 0u;
          if (!armed && mgr && mem_is_committed(mgr + 0x14u)){
              extern void watch_arm(uint32_t);
              watch_arm(mgr + 0x10u);
              fprintf(stderr, "[viewregw] dispatch %d: watch em mgr+0x10 = 0x%08x (mgr=0x%08x)\n",
                      fjn, mgr + 0x10u, mgr);
              fflush(stderr);
              armed = 1;
          }
          { static int da = -2;
            if (da == -2){ const char *d = getenv("VIEWREGW_DUMP"); da = (d && *d) ? atoi(d) : -1; }
            if (da > 0 && fjn == da){ extern void watch_dump(const char*, int); watch_dump("viewregw", 24); } } } }

    { static int wat = -1;
      if (wat < 0){ const char *w = getenv("VIEWWATCH"); wat = (w && *w && *w != '0'); }
      if (wat){
          static uint32_t last = 0xffffffffu;
          static int vd = -1;
          uint32_t v = mem_is_committed(0x115cdc8u) ? MR32(0x115cdc8u) : 0u;
          if (v != last){
              last = v;
              fprintf(stderr, "[viewwatch] dispatch %d: view=0x%08x vt=0x%08x\n",
                      fjn, v, (v && mem_is_committed(v)) ? MR32(v) : 0u);
              fflush(stderr);
              if (vd < 0){ const char *d = getenv("VIEWDUMP"); vd = (d && *d && *d != '0'); }
              if (vd) fj_view_dump(c, "watch", fjn);
          } } }
    { static int dat = -2;
      if (dat == -2){ const char *d = getenv("VIEWDUMP_AT"); dat = (d && *d) ? atoi(d) : -1; }
      if (dat > 0 && fjn == dat) fj_view_dump(c, "at", fjn); }
    { static int done = 0, at = -1; const char *e = getenv("FORCEVIEW");
      if (done || !e || !*e || *e == '0') return;
      if (at < 0){
          const char *v = getenv("FORCEVIEW_AT");
          at = (v && *v) ? atoi(v) : 0;
          if (!at){ const char *l = getenv("FORCELEVEL_AT");
                    at = (l && *l) ? atoi(l) + 30 : fjat + 180; }
      }
      if (fjn < at) return;
      done = 1;
      { int use_new  = (e[0] == 'n' || e[0] == 'N');
        int use_obj2 = (e[0] == 'o' || e[0] == 'O' || e[0] == 'l' || e[0] == 'L');
        int use_obj  = use_new;
        uint32_t id  = use_obj ? 0u : (uint32_t)strtoul(e, 0, 0);
        uint32_t eng = mem_is_committed(0x115ca84u) ? MR32(0x115ca84u) : 0u;
        uint32_t mgr = mem_is_committed(0x11df160u) ? MR32(0x11df160u) : 0u;
        uint32_t old = mem_is_committed(0x115cdc8u) ? MR32(0x115cdc8u) : 0u;
        uint32_t ovt = (old && mem_is_committed(old)) ? MR32(old) : 0u;
        fprintf(stderr, "[forceview] dispatch %d: engine[0x115ca84]=0x%08x modmgr[0x11df160]=0x%08x"
                        " view=0x%08x vt=0x%08x arg=%s\n", fjn, eng, mgr, old, ovt, e);
        fflush(stderr);
        fj_view_dump(c, "pre", fjn);
        if (use_obj){
            /* FORCEVIEW=new: cria um Player pelo proprio PlayerManager
             * (0x4f52e1 = new 0x9a8 + ctor 0x6bfa5d + this->vt+0xc0) e o
             * instala como local player (0x4f5290 = [pm+0x6c]=p, o campo que
             * getLocalPlayer/0x4f528c devolve).  NEWPLAYER_ARG=<hex> e' o
             * argumento do ctor. */
            uint32_t pm = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0u;
            const char *a = getenv("NEWPLAYER_ARG");
            uint32_t arg = (a && *a) ? (uint32_t)strtoul(a, 0, 0) : 0u;
            if (!pm || !guest_fn_at_addr(0x004f52e1u) || !guest_fn_at_addr(0x004f5290u)){
                fprintf(stderr, "[forceview] new: sem PlayerManager/createPlayer liftado\n");
                fflush(stderr); return; }
            { uint32_t av[1]; uint32_t p, pvt, loc;
              av[0] = arg;
              p = guest_call_this(c, 0x004f52e1u, pm, av, 1);
              pvt = (p && mem_is_committed(p)) ? MR32(p) : 0u;
              fprintf(stderr, "[forceview] PlayerManager(0x%08x)::createPlayer(arg=0x%x) -> 0x%08x vt=0x%08x\n",
                      pm, arg, p, pvt);
              if (p && mem_is_committed(p)){
                  loc = guest_call_this(c, 0x004f5290u, pm, av, 1);
                  if (mem_is_committed(pm + 0x6cu) && MR32(pm + 0x6cu) == 0u){
                      MR32(pm + 0x6cu) = p;      /* o setter nao completou: escreve o campo */
                      fprintf(stderr, "[forceview] setLocalPlayer devolveu 0x%08x -> campo [pm+0x6c] escrito a mao\n", loc);
                  }
                  fprintf(stderr, "[forceview] setLocalPlayer -> 0x%08x | getLocalPlayer(0x4f528c)=0x%08x"
                                  " [pm+0x6c]=0x%08x | player vt+0x394=0x%08x\n", loc,
                          guest_call_this(c, 0x004f528cu, pm, 0, 0),
                          mem_is_committed(pm + 0x6cu) ? MR32(pm + 0x6cu) : 0u,
                          (pvt && mem_is_committed(pvt + 0x394u)) ? MR32(pvt + 0x394u) : 0u);
                  /* (card t_6473688a) a coleta de views (0x4882de) so' empurra
                   * um registro de 0x90 B se player->vt+0x54() (objeto de
                   * controle) e player->vt+0x1e8(0) (a view do player)
                   * existirem; medir os dois no Player criado. */
                  { uint32_t f54  = (pvt && mem_is_committed(pvt+0x54u))  ? MR32(pvt+0x54u)  : 0u;
                    uint32_t f1e8 = (pvt && mem_is_committed(pvt+0x1e8u)) ? MR32(pvt+0x1e8u) : 0u;
                    uint32_t c54 = 0, v1 = 0, v1vt = 0, v1s = 0, v1svt = 0;
                    if (f54) c54 = guest_call_this(c, f54, p, 0, 0);
                    if (f1e8){ uint32_t z[1]; z[0] = 0; v1 = guest_call_this(c, f1e8, p, z, 1); }
                    if (v1 && mem_is_committed(v1)){ v1vt = MR32(v1);
                        if (v1vt && mem_is_committed(v1vt+0xcu)){ uint32_t f = MR32(v1vt+0xcu);
                            if (f){ uint32_t a1[1]; a1[0] = 0; v1s = guest_call_this(c, f, v1, a1, 1);
                                    if (v1s && mem_is_committed(v1s)) v1svt = MR32(v1s); } } }
                    fprintf(stderr, "[forceview] player chain: p=0x%08x [p+0xa4]=0x%08x [p+0xb0]=0x%08x"
                                    " | vt+0x54()=0x%08x | vt+0x1e8(0)=0x%08x vt=0x%08x"
                                    " -> vt+0xc(0)=0x%08x vt=0x%08x\n",
                            p,
                            mem_is_committed(p+0xa4u) ? MR32(p+0xa4u) : 0u,
                            mem_is_committed(p+0xb0u) ? MR32(p+0xb0u) : 0u,
                            c54, v1, v1vt, v1s, v1svt);
                    fflush(stderr); }
              }
              fflush(stderr);
              fj_view_dump(c, "pos", fjn);
            }
            return;
        }
        if (use_obj2){
            /* FORCEVIEW=level: instala o ClientGameLogic ja' existente
             * ([0x116f628], vt 0xd7278c) como view do laco de frame. */
            uint32_t cgl = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0u;
            uint32_t cvt = (cgl && mem_is_committed(cgl)) ? MR32(cgl) : 0u;
            fprintf(stderr, "[forceview] obj: [0x116f628]=0x%08x vt=0x%08x (%s)\n",
                    cgl, cvt, (cvt == 0x00d7278cu) ? "ClientGameLogic" : "?");
            if (cgl && cvt == 0x00d7278cu && mem_is_committed(0x115cdc8u)){
                MR32(0x115cdc8u) = cgl;
                fprintf(stderr, "[forceview] obj: view instalada = 0x%08x (ClientGameLogic)\n", cgl);
                fflush(stderr);
                fj_view_dump(c, "pos", fjn);
            } else fprintf(stderr, "[forceview] obj: sem ClientGameLogic valido -- nada feito\n");
            fflush(stderr);
            return;
        }
        if (!eng || !guest_fn_at_addr(0x004074b4u)){
            fprintf(stderr, "[forceview] sem engine/setGameMode liftado: nao chamo\n"); fflush(stderr); return; }
        { uint32_t av[1]; uint32_t rr, nv, nvt;
          av[0] = id;
          rr  = guest_call_this(c, 0x004074b4u, eng, av, 1);
          nv  = mem_is_committed(0x115cdc8u) ? MR32(0x115cdc8u) : 0u;
          nvt = (nv && mem_is_committed(nv)) ? MR32(nv) : 0u;
          fprintf(stderr, "[forceview] setGameMode(0x4074b4) this=0x%08x arg=0x%x -> eax=0x%08x"
                          " | view=0x%08x vt=0x%08x\n", eng, id, rr, nv, nvt);
          fflush(stderr);
          fj_view_dump(c, "pos", fjn);
        } } } }
static void fj_heapscan_tick(int fjn){
    /* (card t_d0c61f18) HEAPSCAN=<vt>[,<vt>...]: inventario de objetos VIVOS por
     * vtable -- responde "existe algum Soldier/Kit/Camera/PlayerControlObject
     * neste processo?" sem adivinhar.  A varredura usa o bitmap de paginas
     * comprometidas (mem_is_committed) sobre a janela HEAPSCAN_LO..HI
     * (default 0x10000000..0x18000000), dword a dword.  HEAPSCAN_AT=<dispatch>
     * (default 1500) ou HEAPSCAN=...  com HEAPSCAN_EVERY=300 faz de novo.
     * Saida: uma linha por objeto: addr, vt, +4/+8/+c/+10. */
    { static int init = 0, nat = -1, nev = 0, lo = 0, hi = 0, nvt = 0;
      static uint32_t vts[8];
      if (!init){
          init = 1;
          const char *e = getenv("HEAPSCAN");
          if (!e || !*e) return;
          { const char *p = e;
            while (*p && nvt < 8){
                char *end = 0;
                uint32_t v = (uint32_t)strtoul(p, &end, 16);
                if (!end || end == p) break;
                vts[nvt++] = v;
                p = end; while (*p == ',' || *p == ' ') p++;
            } }
          { const char *a = getenv("HEAPSCAN_AT"); nat = (a && *a) ? atoi(a) : 1500; }
          { const char *v = getenv("HEAPSCAN_EVERY"); nev = (v && *v) ? atoi(v) : 0; }
          /* (card t_96a7b418) A janela default era 0x10000000..0x18000000 -- os
           * 128 MB de baixo de um heap que vai ate' 0x60000000 (heap.c:
           * GH_BASE..GH_LIMIT).  Os templates/entidades do nivel moram ACIMA de
           * 0x18000000 (medido: ObjectSpawnerTemplate em 0x19410690+), entao a
           * varredura default respondia 0 para objetos que existiam.  Agora cobre
           * o heap inteiro; HEAPSCAN_LO/HI continuam mandando quando setados. */
          { const char *l = getenv("HEAPSCAN_LO"); lo = (l && *l) ? (int)strtoul(l, 0, 16) : 0x10000000; }
          { const char *h = getenv("HEAPSCAN_HI"); hi = (h && *h) ? (int)strtoul(h, 0, 16) : 0x60000000; }
          fprintf(stderr, "[scan] armado: %d vtables, janela %08x..%08x, at=%d every=%d\n",
                  nvt, (uint32_t)lo, (uint32_t)hi, nat, nev);
          fflush(stderr);
      }
      if (!nvt) return;
      if (fjn < nat) return;
      if (nev <= 0 && fjn != nat) return;
      if (nev > 0 && fjn != nat && ((fjn - nat) % nev) != 0) return;
      { uint32_t p; int per[8] = {0};
        for (p = (uint32_t)lo; p < (uint32_t)hi; p += 0x1000u){
            if (!mem_is_committed(p)) continue;
            for (uint32_t o = 0; o < 0x1000u; o += 4u){
                uint32_t a = p + o, v = MR32(a);
                for (int k = 0; k < nvt; k++){
                    if (v != vts[k]) continue;
                    per[k]++;
                    if (per[k] <= 12)
                        fprintf(stderr, "[scan] d=%d vt=%08x obj=%08x  +4=%08x +8=%08x +c=%08x +10=%08x\n",
                                fjn, v, a, MR32(a + 4u), MR32(a + 8u), MR32(a + 0xcu), MR32(a + 0x10u));
                }
            }
        }
        for (int k = 0; k < nvt; k++)
            fprintf(stderr, "[scan] d=%d vt=%08x total=%d\n", fjn, vts[k], per[k]);
        fflush(stderr);
      } }
}
static void bfh_mem_str(uint32_t p, char *out, int on){
    out[0] = 0;
    if (p < 0x1000u || !mem_is_committed(p)) return;
    { int j = 0;
      for (; j < on - 1; j++){
          uint8_t ch;
          if (!mem_is_committed(p + (uint32_t)j)) break;
          ch = MR8(p + (uint32_t)j);
          if (!ch) break;
          if (ch < 32 || ch >= 127){ out[0] = 0; return; }
          out[j] = (char)ch;
      }
      out[j] = 0;
    }
}
/* (card t_96a7b418) MEMDBG=<hex>[,<hex>...]: dump de memoria guest em frames
 * fixos.  Para cada slot: imprime o VALOR e, quando ele for ponteiro para
 * memoria comprometida, o conteudo do objeto (MEMDBG_LEN bytes, default 0x60),
 * um dword por linha, com a string quando o dword cai em .rdata do exe
 * (0x00d1f000..0x010f0ae6), no heap guest (0x10000000..0x30000000) ou na arena
 * de strings do HLE (0x70000000..0xd0000000).  MEMDBG_AT (default 1500) e
 * MEMDBG_EVERY (0 = so' no AT).  Knob default OFF. */
static void fj_memdbg_tick(int fjn){
    static int init = 0, nat = -1, nev = 0, n = 0, len = 0;
    static uint32_t adds[24];
    if (!init){
        init = 1;
        { const char *e = getenv("MEMDBG");
          if (!e || !*e) return;
          { const char *p = e;
            while (*p && n < 24){
                char *end = 0;
                uint32_t v = (uint32_t)strtoul(p, &end, 16);
                if (!end || end == p) break;
                adds[n++] = v;
                p = end; while (*p == ',' || *p == ' ') p++;
            } } }
        { const char *a = getenv("MEMDBG_AT"); nat = (a && *a) ? atoi(a) : 1500; }
        { const char *v = getenv("MEMDBG_EVERY"); nev = (v && *v) ? atoi(v) : 0; }
        { const char *l = getenv("MEMDBG_LEN"); len = (l && *l) ? (int)strtol(l, 0, 16) : 0x60; }
        if (len > 0x400) len = 0x400;
        fprintf(stderr, "[mem] armado: %d slots, at=%d every=%d len=%x\n", n, nat, nev, len);
        fflush(stderr);
    }
    if (!n) return;
    if (fjn < nat) return;
    if (nev <= 0 && fjn != nat) return;
    if (nev > 0 && fjn != nat && ((fjn - nat) % nev) != 0) return;
    for (int i = 0; i < n; i++){
        uint32_t a = adds[i], v;
        if (!mem_is_committed(a)){
            fprintf(stderr, "[mem] d=%d slot=%08x (nao comprometido)\n", fjn, a);
            continue;
        }
        v = MR32(a);
        fprintf(stderr, "[mem] d=%d slot=%08x = %08x\n", fjn, a, v);
        /* (card t_96a7b418) se o VALOR do slot e' um ponteiro para .rdata/.text
         * (isto e': o slot e' um OBJETO ESTATICO com vtable embutida), despeja o
         * PROPRIO slot em vez de seguir o ponteiro. */
        if ((v >= 0x00401000u && v < 0x010f0ae6u) && mem_is_committed(a + (uint32_t)len))
            v = a;
        if (v < 0x1000u || !mem_is_committed(v + (uint32_t)len)) continue;
        fprintf(stderr, "[mem]   *%08x vt=%08x\n", v, MR32(v));
        for (int o = 0; o < len; o += 4){
            uint32_t x = MR32(v + (uint32_t)o);
            fprintf(stderr, "[mem]   +%03x=%08x", o, x);
            if ((x >= 0x00d1f000u && x < 0x010f0ae6u) ||
                (x >= 0x10000000u && x < 0x30000000u) ||
                (x >= 0x70000000u && x < 0xd0000000u)){
                char s[80];
                bfh_mem_str(x, s, 64);
                if (s[0]) fprintf(stderr, " \"%s\"", s);
            }
            fprintf(stderr, "\n");
        }
    }
    fflush(stderr);
}
/* (card t_96a7b418) VTHIST=1: histograma das VTABLEs dos objetos vivos na
 * janela do heap (VTHIST_LO..HI, default 0x10000000..0x18000000).  Varre dword
 * a dword; quando o dword cai no .rdata do exe (0x00d1f000..0x010f0ae6) conta
 * como vtable candidata e guarda o endereco do objeto.  Imprime as VTHIST_TOP
 * (default 40) mais frequentes com um objeto de amostra (+4/+8/+c/+10).
 * VTHIST_AT (default 1500), VTHIST_EVERY (0 = so' no AT).  Knob default OFF. */
static void fj_vthist_tick(int fjn){
    static int init = 0, nat = -1, nev = 0, lo = 0, hi = 0, top = 0;
    static struct { uint32_t vt, obj; int n; } tab[512];
    static int nt = 0;
    if (!init){
        init = 1;
        { const char *e = getenv("VTHIST");
          if (!e || !*e || *e == '0'){ lo = 0; return; } }
        { const char *l = getenv("VTHIST_LO"); lo = (l && *l) ? (int)strtoul(l, 0, 16) : 0x10000000; }
        { const char *h = getenv("VTHIST_HI"); hi = (h && *h) ? (int)strtoul(h, 0, 16) : 0x18000000; }
        { const char *a = getenv("VTHIST_AT"); nat = (a && *a) ? atoi(a) : 1500; }
        { const char *v = getenv("VTHIST_EVERY"); nev = (v && *v) ? atoi(v) : 0; }
        { const char *t = getenv("VTHIST_TOP"); top = (t && *t) ? atoi(t) : 40; }
        fprintf(stderr, "[vthist] armado: janela %08x..%08x at=%d every=%d top=%d\n",
                (uint32_t)lo, (uint32_t)hi, nat, nev, top);
        fflush(stderr);
    }
    if (!lo) return;
    if (fjn < nat) return;
    if (nev <= 0 && fjn != nat) return;
    if (nev > 0 && fjn != nat && ((fjn - nat) % nev) != 0) return;
    nt = 0;
    for (uint32_t pg = (uint32_t)lo; pg < (uint32_t)hi; pg += 0x1000u){
        if (!mem_is_committed(pg)) continue;
        for (uint32_t o = 0; o < 0x1000u; o += 4u){
            uint32_t a = pg + o, v = MR32(a), k;
            if (v < 0x00d1f000u || v >= 0x010f0ae6u) continue;
            /* (fix) vtable de verdade: o primeiro slot aponta para .text */
            { uint32_t f = MR32(v);
              if (f < 0x00401000u || f >= 0x00d1e9afu) continue; }
            for (k = 0; k < (uint32_t)nt; k++) if (tab[k].vt == v) break;
            if (k == (uint32_t)nt){
                if (nt >= 512) continue;
                tab[nt].vt = v; tab[nt].obj = a; tab[nt].n = 0; nt++;
            }
            tab[k].n++;
        }
    }
    /* selecao parcial: imprime os `top` maiores, um a um */
    { char used[512]; memset(used, 0, sizeof used);
      for (int t = 0; t < top; t++){
          int best = -1;
          for (int k = 0; k < nt; k++)
              if (!used[k] && (best < 0 || tab[k].n > tab[best].n)) best = k;
          if (best < 0) break;
          used[best] = 1;
          fprintf(stderr, "[vthist] d=%d vt=%08x n=%d obj=%08x +4=%08x +8=%08x +c=%08x +10=%08x\n",
                  fjn, tab[best].vt, tab[best].n, tab[best].obj,
                  MR32(tab[best].obj + 4u), MR32(tab[best].obj + 8u),
                  MR32(tab[best].obj + 0xcu), MR32(tab[best].obj + 0x10u));
      } }
    fprintf(stderr, "[vthist] d=%d vtables distintas=%d (janela %08x..%08x)\n",
            fjn, nt, (uint32_t)lo, (uint32_t)hi);
    fflush(stderr);
}
/* (card t_96a7b418) CLSDBG=<n>: anda o mapa de CLASSES do ObjectTemplateManager
 * (mapa em [mgr+0x4c], cabeca em [mgr+0x50] = 0x100a7900, tamanho em
 * [mgr+0x54] = 71) em ordem e despeja os <n> primeiros nos: 0x30 bytes crus +
 * a string do no' em +0x14 (quando o campo +0x28 >= 0x10, senao inline) e o
 * valor em +0xc.  CLSDBG_AT default 700, CLSDBG_EVERY 0.  Knob default OFF. */
static void fj_clsdbg_tick(int fjn){
    static int init = 0, nat = -1, nev = 0, maxn = 0;
    if (!init){
        init = 1;
        { const char *e = getenv("CLSDBG");
          if (!e || !*e || *e == '0'){ nat = -1; return; }
          maxn = atoi(e); if (maxn <= 0) maxn = 40; }
        { const char *a = getenv("CLSDBG_AT"); nat = (a && *a) ? atoi(a) : 700; }
        { const char *v = getenv("CLSDBG_EVERY"); nev = (v && *v) ? atoi(v) : 0; }
        fprintf(stderr, "[cls] armado: max=%d at=%d every=%d\n", maxn, nat, nev);
        fflush(stderr);
    }
    if (nat < 0 || fjn < nat) return;
    if (nev <= 0 && fjn != nat) return;
    if (nev > 0 && fjn != nat && ((fjn - nat) % nev) != 0) return;
    { uint32_t mgr = mem_is_committed(0x11fd0b0u) ? MR32(0x11fd0b0u) : 0u;
      uint32_t head, sz;
      if (!mgr || !mem_is_committed(mgr + 0x57u)) return;
      head = MR32(mgr + 0x50u); sz = MR32(mgr + 0x54u);
      fprintf(stderr, "[cls] d=%d mgr=%08x head=%08x size=%u\n", fjn, mgr, head, sz);
      if (!head || !mem_is_committed(head + 0x2fu)) return;
      /* (fix R96) _Myhead->_Parent (+4) e' a RAIZ; _Left (+0) e' o minimo e
       * _Right (+8) o maximo -- por isso andar a partir de MR32(head) imprimia
       * so' o no' minimo e depois lia lixo.  Walk in-order recursivo a partir
       * da raiz, com orcamento = _Mysize. */
      { uint32_t stack[40]; int sp = 0; uint32_t n = MR32(head + 4u); int shown = 0;
        if (n == head) n = 0;
        while ((n && n != head) || sp){
            while (n && n != head && mem_is_committed(n) && sp < 40){
                stack[sp++] = n;
                n = MR32(n);
            }
            if (!sp) break;
            n = stack[--sp];
            { char b[72]; unsigned k = 0;
              uint32_t cap = MR32(n + 0x28u), cnt = MR32(n + 0x24u);
              uint32_t p = (cap >= 0x10u) ? MR32(n + 0x14u) : n + 0x14u;
              if (cnt > 64u) cnt = 64u;
              if (p < 0x1000u || p >= 0xf0000000u) cnt = 0;
              for (; k < cnt && mem_is_committed(p + k); k++){
                  unsigned ch = MR8(p + k);
                  b[k] = (ch >= 32 && ch < 127) ? (char)ch : '.';
              }
              b[k] = 0;
              fprintf(stderr, "[cls]  #%d node=%08x KEY(sz=%u,cap=%u)=\"%s\" id=%08x\n",
                      shown, n, MR32(n + 0x24u), cap, b, MR32(n + 0xcu));
              shown++; }
            if (shown >= maxn) break;
            n = MR32(n + 8u);
            if (n == head) n = 0;
        } }
    }
    fflush(stderr);
}
static void fj_player_tick(CPU *c, int fjn){
    /* (card t_d0c61f18) PLDBG: o Player LOCAL de verdade ([PlayerManager+0x6c],
     * getLocalPlayer 0x4f528c) -- nao o que o FORCEVIEW=new cria.  Poll a cada
     * dispatch, imprime em mudanca de [p+0xa4]/[p+0xb0]/p (e a cada 300 com
     * PLDBG=-1, ou no dispatch PLDBG=<n>).  Responde item 1 do card: alguem
     * preenche o objeto de controle (Ref2 em +0xa4) / o kit (Ref2 em +0xb0)?
     * Mede tambem a cadeia que 0x4882de usa: vt+0x54() (0x6b5da0) e vt+0x1e8(0)
     * (0x6b946a). */
    static int pd = -2;
    if (pd == -2){ const char *e = getenv("PLDBG"); pd = (e && *e) ? atoi(e) : 0; }
    if (!pd) return;
    { uint32_t pm = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0u;
      if (!pm || !mem_is_committed(pm)) return;
      int show_any = (pd == -1) ? ((fjn % 300) == 0) : (fjn == pd);
      /* o MESMO caminho que 0x4882de usa: [PlayerManager]->vt+0x30 (o lift de
       * 0x4f528c e' `mov eax,[ecx+0x6c]`, mas o objeto real responde por slot) */
      uint32_t pmvt = MR32(pm);
      uint32_t f30 = (pmvt && mem_is_committed(pmvt + 0x30u)) ? MR32(pmvt + 0x30u) : 0u;
      uint32_t p = 0;
      if (f30 && guest_fn_at_addr(f30)) p = guest_call_this(c, f30, pm, 0, 0);
      if (!p && mem_is_committed(pm + 0x6cu)) p = MR32(pm + 0x6cu);
      { static uint32_t lastp = 0, la4 = 0xffffffffu, lb0 = 0xffffffffu;
      uint32_t a4 = (p && mem_is_committed(p + 0xa4u)) ? MR32(p + 0xa4u) : 0u;
      uint32_t b0 = (p && mem_is_committed(p + 0xb0u)) ? MR32(p + 0xb0u) : 0u;
      int show = show_any;
      if (!show && p == lastp && a4 == la4 && b0 == lb0) return;
      lastp = p; la4 = a4; lb0 = b0;
      { uint32_t vt = (p && mem_is_committed(p)) ? MR32(p) : 0u;
        uint32_t f54 = (vt && mem_is_committed(vt + 0x54u)) ? MR32(vt + 0x54u) : 0u;
        uint32_t f1e8 = (vt && mem_is_committed(vt + 0x1e8u)) ? MR32(vt + 0x1e8u) : 0u;
        uint32_t c54 = 0, v1e8 = 0, v1vt = 0;
        if (f54 && guest_fn_at_addr(f54)) c54 = guest_call_this(c, f54, p, 0, 0);
        if (f1e8 && guest_fn_at_addr(f1e8)){ uint32_t z[1]; z[0] = 0;
            v1e8 = guest_call_this(c, f1e8, p, z, 1);
            if (v1e8 && mem_is_committed(v1e8)) v1vt = MR32(v1e8); }
        /* (card t_392ed144) a cadeia EXATA que 0x4882de segue: id = 0x91cb47(PCO);
         * se id == 0 a coleta pula o push da view do player (0x48841f -> 0x4886ad).
         * `0x91cb47` = "view de [obj]": se bit 0x1000000 de [obj+0x14] -> devolve o
         * proprio obj; senao devolve [obj+0x1c], e se esse for 0 tenta [obj+0x34]
         * (recursivo).  Imprime a cadeia do PCO (vt+0x54) e da FreeCamera (vt+0x1e8). */
        { uint32_t c54vt = (c54 && mem_is_committed(c54)) ? MR32(c54) : 0u;
          uint32_t c54_14 = (c54 && mem_is_committed(c54 + 0x14u)) ? MR32(c54 + 0x14u) : 0u;
          uint32_t c54_1c = (c54 && mem_is_committed(c54 + 0x1cu)) ? MR32(c54 + 0x1cu) : 0u;
          uint32_t c54_34 = (c54 && mem_is_committed(c54 + 0x34u)) ? MR32(c54 + 0x34u) : 0u;
          uint32_t id = 0;
          if (c54 && guest_fn_at_addr(0x0091cb47u)) id = guest_call_this(c, 0x0091cb47u, c54, 0, 0);
          fprintf(stderr, "[plc] d=%d pco=%08x vt=%08x +14=%08x +1c=%08x +34=%08x"
                          " -> id(0x91cb47)=%08x | cam=%08x vt=%08x +14=%08x +1c=%08x +34=%08x +24=%08x\n",
                  fjn, c54, c54vt, c54_14, c54_1c, c54_34, id, v1e8, v1vt,
                  (v1e8 && mem_is_committed(v1e8 + 0x14u)) ? MR32(v1e8 + 0x14u) : 0u,
                  (v1e8 && mem_is_committed(v1e8 + 0x1cu)) ? MR32(v1e8 + 0x1cu) : 0u,
                  (v1e8 && mem_is_committed(v1e8 + 0x34u)) ? MR32(v1e8 + 0x34u) : 0u,
                  (v1e8 && mem_is_committed(v1e8 + 0x24u)) ? MR32(v1e8 + 0x24u) : 0u);
          fflush(stderr); }
        fprintf(stderr, "[pl] d=%d pm=%08x p=%08x vt=%08x | +a4=%08x +b0=%08x"
                        " | vt+0x54()=%08x vt+0x1e8(0)=%08x vt=%08x | p+8=%08x p+c=%08x\n",
                fjn, pm, p, vt, a4, b0, c54, v1e8, v1vt,
                mem_is_committed(p + 8u) ? MR32(p + 8u) : 0u,
                mem_is_committed(p + 0xcu) ? MR32(p + 0xcu) : 0u);
        fflush(stderr); }
      } }
}
/* (card t_6237ddee) VFSPROBE: a medicao que o card pede -- "qual o caminho exato
 * que o jogo usa para resolver o mesh e o que o VFS responde".
 *
 * `LevelManager::startLevel` monta os dois archives do nivel com o prefixo que
 * esta em `this+0x1dc` ("Levels/seaside_skirmish") e o VFS do PROPRIO engine
 * (FileManager::open 0x804dc2, o mesmo que o loader de mesh chama) resolve
 * `prefixo + entrada do zip`.  Este probe chama o open real, do host, depois do
 * mount, com os caminhos que o nivel pede nos seus .con -- e com variantes
 * erradas de proposito (sem o prefixo de nivel) -- e imprime al + a string
 * resolvida.  HIT/MISS medido, nao deduzido.
 *   VFSPROBE=1 (lista default) | VFSPROBE="p1|p2|..." | VFSPROBE_AT=<dispatch>
 */
static void fj_vfsprobe_tick(CPU *c, int fjn, int fjat){
    static int on = -1, at = -1, done = 0;
    static char paths[6][192]; static int np;
    if (on < 0){
        const char *e = getenv("VFSPROBE");
        on = (e && *e) ? 1 : 0; np = 0;
        if (on){
            if (!strcmp(e, "1")){
                static const char *def[] = {
                    "Levels\\seaside_skirmish\\Roads\\dirtroad01_compiled.mesh",
                    "Roads\\dirtroad01_compiled.mesh",
                    "Levels\\seaside_skirmish\\Colormaps\\tx00x00.dds",
                    "Levels\\seaside_skirmish\\Init.con",
                    "Levels\\seaside_skirmish\\GameModes\\gpm_tdm\\16\\GamePlayObjects.con",
                };
                for (int i = 0; i < 5; i++){ snprintf(paths[np], sizeof paths[0], "%s", def[i]); np++; }
            } else {
                const char *s = e;
                while (*s && np < 6){
                    size_t k = 0; while (s[k] && s[k] != '|' && k < sizeof paths[0] - 1u) k++;
                    memcpy(paths[np], s, k); paths[np][k] = 0; np++;
                    s += k; if (*s == '|') s++;
                }
            }
        }
        { const char *v = getenv("VFSPROBE_AT");
          at = (v && *v) ? atoi(v) : (fjat + 90); }
    }
    if (!on || done || fjn < at) return;
    done = 1;
    { uint32_t fm = mem_is_committed(0x11d99d0u) ? MR32(0x11d99d0u) : 0;
      extern void bfh_str_build(uint32_t, const char *, uint32_t);
      fprintf(stderr, "[vfs] dispatch %d VFSPROBE: FileManager[0x11d99d0]=0x%08x"
                      " mountsSize=%u paths=%d\n", fjn, fm,
              (fm && mem_is_committed(fm + 0x10u)) ? MR32(fm + 0x10u) : 0u, np);
      fflush(stderr);
      if (!fm || !mem_is_committed(fm + 0x70u)) return;
      { CPU save = *c;
        uint32_t base = (c->esp - 0x8000u) & ~0x0fu;
        mem_commit(base, 0x3000u);
        for (int i = 0; i < np; i++){
            uint32_t outss = base;                 /* std::string: saida   */
            uint32_t pathss = base + 0x40u;        /* std::string: caminho */
            uint32_t av[3];
            uint32_t r, osz = 0;
            bfh_str_build(outss, 0, 0);
            bfh_str_build(pathss, paths[i], (uint32_t)strlen(paths[i]));
            av[0] = outss; av[1] = pathss; av[2] = 0u;   /* flag=0: usa o mapa de mounts */
            r = guest_call_this(c, 0x00804dc2u, fm, av, 3);
            { char ob[160]; unsigned k = 0;
              uint32_t op;
              osz = (mem_is_committed(outss + 0x18u)) ? MR32(outss + 0x14u) : 0u;
              op = (mem_is_committed(outss + 0x18u) && MR32(outss + 0x18u) >= 16u)
                     ? MR32(outss + 4u) : outss + 4u;
              if (osz > 150u) osz = 150u;
              for (; k < osz && mem_is_committed(op + k); k++){
                  unsigned ch = MR8(op + k);
                  ob[k] = (ch >= 32 && ch < 127) ? (char)ch : '.'; }
              ob[k] = 0;
              fprintf(stderr, "[vfs]   %-66s -> al=%u eax=0x%08x out(%u)=\"%s\"\n",
                      paths[i], r & 0xffu, r, osz, ob);
              fflush(stderr); }
        }
        *c = save; }
    }
}
static void fj_lvdbg_tick(CPU *c, int fjn){
    /* (card t_49baaf1c) LVDBG: por que o mundo do nivel esta VAZIO.
     *
     * Medido estaticamente nesta rodada: `LevelManager::startLevel 0x51415e`
     * salta o carregamento do nivel quando `byte[0x1174d99]` != 0.  Esse byte e'
     * o console var "GSDedicated" (lido em 0x40f3e4 via
     * `[0x11df15c]->vt+0x54("GSDedicated", &out)` e escrito em 0x4665a2,
     * getter 0x46659c).  Em 0x5141cf ele pula o bloco do SwiffHost; em 0x514552
     * ele pula o mount de `<level>/client.zip` (0x51455f..0x5145xx) -- e o
     * caminho de mundo/geometria so' existe se os archives do nivel estiverem
     * montados.  Este probe imprime, no dispatch pedido:
     *   - GSDedicated (byte 0x1174d99) e o vizinho 0x1174d9a
     *   - LevelManager[0x116f628]: vt, byte+0x50 (started), byte+0x220
     *   - o std::string de +0x1dc (o caminho do nivel que startLevel monta)
     *   - o std::string do nome do nivel passado a startLevel, quando visivel
     * Knob: LVDBG=<dispatch>|-1 (a cada 300). */
    static int lv = -2;
    if (lv == -2){ const char *e = getenv("LVDBG"); lv = (e && *e) ? atoi(e) : 0; }
    if (!lv) return;
    int show = (lv == -1) ? ((fjn % 300) == 0) : (fjn == lv);
    if (!show) return;
    { uint32_t ded = 0, ded2 = 0;
      if (mem_is_committed(0x1174d99u)) ded = MR8(0x1174d99u);
      if (mem_is_committed(0x1174d9au)) ded2 = MR8(0x1174d9au);
      uint32_t lm = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0u;
      uint32_t lmvt = (lm && mem_is_committed(lm)) ? MR32(lm) : 0u;
      fprintf(stderr, "[lv] d=%d GSDedicated[0x1174d99]=%u [0x1174d9a]=%u"
                      " | LevelManager=%08x vt=%08x%s\n",
              fjn, ded, ded2, lm, lmvt, (lmvt == 0x00d7278cu) ? " ClientGameLogic" : "");
      if (lm && mem_is_committed(lm)){
          fprintf(stderr, "[lv]   +0x50=%u +0x220=%u +0x1bd=%u\n",
                  mem_is_committed(lm + 0x50u) ? MR8(lm + 0x50u) : 0u,
                  mem_is_committed(lm + 0x220u) ? MR8(lm + 0x220u) : 0u,
                  mem_is_committed(lm + 0x1bdu) ? MR8(lm + 0x1bdu) : 0u);
          /* std::string em lm+0x1dc (layout MSVC9: _Bx[16] em +0, _Mysize +0x10,
           * _Myres +0x14) -- o caminho montado por startLevel. */
          if (mem_is_committed(lm + 0x1dcu + 0x18u)){
              uint32_t sz  = MR32(lm + 0x1dcu + 0x10u), cap = MR32(lm + 0x1dcu + 0x14u);
              uint32_t src = (cap <= 15u) ? (lm + 0x1dcu) : MR32(lm + 0x1dcu);
              char buf[160]; int i = 0;
              if (sz < 150u && src && mem_is_committed(src)){
                  for (; i < (int)sz; i++){
                      if (!mem_is_committed(src + (uint32_t)i)) break;
                      uint8_t ch = MR8(src + (uint32_t)i);
                      buf[i] = (ch >= 32 && ch < 127) ? (char)ch : '?';
                  }
                  buf[i] = 0;
                  fprintf(stderr, "[lv]   levelpath(+0x1dc) sz=%u cap=%u = \"%s\"\n", sz, cap, buf);
              } else fprintf(stderr, "[lv]   levelpath(+0x1dc) sz=%u cap=%u src=%08x (nao lehivel)\n", sz, cap, src);
          }
      } }
    fflush(stderr);
}
/* (card t_49baaf1c) FMDBG: PERGUNTA AO PROPRIO FileManager se ele enxerga os
 * caminhos do nivel.  0x100649b0 (vt 0x00e6250c) e o FileManager que startLevel
 * usa: vt+0x1c = "existe" (0x803e88), vt+0x50 = open (0x804dc2, ja' embrulhado
 * por sub_00804dc2/FILEDBG).  Isto responde, sem inferencia, a pergunta do card
 * ("o mundo esta vazio porque os arquivos do nivel nao sao alcancados?"): o
 * startLevel MONTA Levels/<lvl>/server.zip e client.zip com prefixo
 * "Levels/<lvl>" (medido: [mount] archive -> eax = objeto archive), mas nenhum
 * Init.con/GamePlayObjects.con e' aberto depois.  Aqui testamos os dois jeitos
 * de nomear o MESMO arquivo:
 *   "X"                     (raiz do VFS)
 *   "Levels/<lvl>/X"        (com o prefixo do mount)
 * Knob: FMDBG=<dispatch>|-1 (a cada 300).
 */
static uint32_t fm_mkstr(uint32_t at, const char *s){
    /* layout REAL do MSVC9 deste build (msvcp_str.c): _Bx em +4 (16 bytes),
     * _Mysize em +0x14, _Myres em +0x18; o 1o dword e' o proxy do allocator.
     * bfh_str_build e' o construtor do proprio runtime -- usar e' mais seguro
     * do que escrever os campos a mao. */
    extern void bfh_str_build(uint32_t, const char *, uint32_t);
    mem_commit(at, 0x200u);
    bfh_str_build(at, s, (uint32_t)strlen(s));
    return at;
}
static void fm_getstr(uint32_t at, char *out, size_t on){
    out[0] = 0;
    if (!at || !mem_is_committed(at + 0x1cu)) return;
    uint32_t sz = MR32(at + 0x14u), res = MR32(at + 0x18u);
    if (sz >= on || res > 0x400u || sz > res) return;
    uint32_t src = (res <= 15u) ? at + 4u : MR32(at + 4u);
    if (!src || !mem_is_committed(src)) return;
    for (uint32_t i = 0; i < sz; i++) out[i] = (char)MR8(src + i);
    out[sz] = 0;
}
static void fj_fmdbg_tick(CPU *c, int fjn){
    static int fd = -2;
    if (fd == -2){ const char *e = getenv("FMDBG"); fd = (e && *e) ? atoi(e) : 0; }
    if (!fd) return;
    int show = (fd == -1) ? ((fjn % 300) == 0) : (fjn == fd);
    if (!show) return;
    { uint32_t fm = mem_is_committed(0x11d99d0u) ? MR32(0x11d99d0u) : 0u;
      if (!fm || !mem_is_committed(fm)){ fprintf(stderr, "[fm] d=%d sem FileManager\n", fjn); return; }
      uint32_t vt = MR32(fm);
      uint32_t fex = (vt && mem_is_committed(vt + 0x1cu)) ? MR32(vt + 0x1cu) : 0u;
      uint32_t fop = (vt && mem_is_committed(vt + 0x50u)) ? MR32(vt + 0x50u) : 0u;
      fprintf(stderr, "[fm] d=%d FileManager=0x%08x vt=0x%08x exists(vt+0x1c)=0x%08x open(vt+0x50)=0x%08x\n",
              fjn, fm, vt, fex, fop);
      { const char *cand[] = {
            "Objects/staticobjects/levels/seaside_skirmish.con",
            "Init.con",
            "Levels/seaside_skirmish/Init.con",
            "GameModes/gpm_tdm/16/GamePlayObjects.con",
            "Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con",
            "StaticObjects.con",
            "Levels/seaside_skirmish/StaticObjects.con",
            "InitLogic.con",
            "Levels/seaside_skirmish/InitLogic.con",
            "Roads/dirtroad01_compiled.mesh",
            "Levels/seaside_skirmish/Roads/dirtroad01_compiled.mesh",
            0 };
        uint32_t arena = (c->esp - 0x9000u) & ~0x0fu, out_s = arena + 0x400u;
        mem_commit(arena, 0x1000u);
        for (int i = 0; cand[i]; i++){
            uint32_t sp = fm_mkstr(arena + (uint32_t)i * 0x80u, cand[i]);
            uint32_t ex = 0, res = 0; char rs[160];
            if (fex && guest_fn_at_addr(fex)){ uint32_t a[1]; a[0] = sp; ex = guest_call_this(c, fex, fm, a, 1); }
            rs[0] = 0;
            if (fop && guest_fn_at_addr(fop)){
                char want[160]; snprintf(want, sizeof want, "%s", cand[i]);
                (void)want;
                fm_mkstr(out_s, "");
                { uint32_t a[3]; a[0] = out_s; a[1] = sp; a[2] = 0u;
                  res = guest_call_this(c, fop, fm, a, 3); }
                fm_getstr(out_s, rs, sizeof rs);
            }
            fprintf(stderr, "[fm]   %-58s exists=%u open(al=%u) -> \"%s\"\n",
                    cand[i], ex & 0xffu, res & 0xffu, rs);
        } }
      fflush(stderr); }
}
/* (card t_49baaf1c) RUNCON=<path>[|path2]: executa um .con do nivel pelo
 * executor que o proprio engine usa.  [0x112fe80] e o servico de scripts que
 * startLevel chama em 0x5144d1 / 0x51468f (vt+0x28) e 0x514e9d (vt+0x24); o
 * helper generico 0x406976 chama vt+0x10(caminho) para rodar um .con.  Com os
 * zips do nivel montados (PACKLEVEL) e os nomes resolvendo (FMDBG), este knob
 * responde a pergunta que sobrou: "se EU rodar Init.con/GamePlayObjects.con, o
 * mundo nasce?"  Mede eax e, no dispatch seguinte, HEAPSCAN decide.
 * RUNCON_AT=<dispatch> (default: FORCELEVEL_AT+180). */
static void fj_runcon_tick(CPU *c, int fjn, int fjat){
    static int at = -2, done = 0;
    static char list[4][192]; static int np = 0;
    if (at == -2){
        const char *e = getenv("RUNCON");
        at = -1;
        if (e && *e){
            const char *s = e;
            while (*s && np < 4){
                size_t k = 0; while (s[k] && s[k] != '|' && k < sizeof list[0] - 1u) k++;
                memcpy(list[np], s, k); list[np][k] = 0; np++;
                s += k; if (*s == '|') s++;
            }
            const char *v = getenv("RUNCON_AT");
            at = (v && *v) ? atoi(v) : (fjat + 180);
        }
    }
    if (at <= 0 || done || fjn < at) return;
    done = 1;
    { uint32_t obj = mem_is_committed(0x112fe80u) ? MR32(0x112fe80u) : 0u;
      if (!obj || !mem_is_committed(obj)){ fprintf(stderr, "[runcon] d=%d [0x112fe80]=0: sem executor\n", fjn); return; }
      uint32_t vt = MR32(obj);
      uint32_t f10 = (vt && mem_is_committed(vt + 0x10u)) ? MR32(vt + 0x10u) : 0u;
      uint32_t f24 = (vt && mem_is_committed(vt + 0x24u)) ? MR32(vt + 0x24u) : 0u;
      uint32_t f28 = (vt && mem_is_committed(vt + 0x28u)) ? MR32(vt + 0x28u) : 0u;
      fprintf(stderr, "[runcon] d=%d executor=0x%08x vt=0x%08x +10=0x%08x +24=0x%08x +28=0x%08x paths=%d\n",
              fjn, obj, vt, f10, f24, f28, np);
      fflush(stderr);
      if (!f10 || !guest_fn_at_addr(f10)) return;
      /* RUNCON_USE=24: usa o slot que o PROPRIO startLevel usa para rodar
       * Scripts do nivel (`[0x112fe80]->vt+0x24`, 0x80c2c1) com os 10
       * argumentos que ele empurra em 0x514e61..0x514e99: caminho + 8 strings
       * + o global 0x11dbcf0.  vt+0x28 (0x808e84) e' o mesmo com o flag
       * Console+0xf0 ligado. */
      { static int use24 = -1; if (use24 < 0) use24 = getenv("RUNCON_USE") ? atoi(getenv("RUNCON_USE")) : 0;
        uint32_t fn = 0;
        if (use24 == 28) fn = f28; else if (use24) fn = f24; else fn = f10;
        if (!fn || !guest_fn_at_addr(fn)){ fprintf(stderr, "[runcon] slot %d sem corpo liftado\n", use24 ? use24 : 10); return; }
        uint32_t arena = (c->esp - 0xa000u) & ~0x0fu;
        mem_commit(arena, 0x1000u);
        for (int i = 0; i < np; i++){
            uint32_t sp = fm_mkstr(arena + (uint32_t)i * 0x100u, list[i]);
            uint32_t r;
            if (use24){
                uint32_t a[10];
                a[0] = sp;
                for (int k = 1; k <= 8; k++) a[k] = fm_mkstr(arena + 0x900u + (uint32_t)(k - 1) * 0x40u, "");
                a[9] = 0x011dbcf0u;
                r = guest_call_this(c, fn, obj, a, 10);
                fprintf(stderr, "[runcon]   vt+0x%02x(\"%s\", 8x\"\", 0x11dbcf0) -> eax=0x%08x\n", use24, list[i], r);
            } else {
                uint32_t a[1]; a[0] = sp;
                r = guest_call_this(c, fn, obj, a, 1);
                fprintf(stderr, "[runcon]   vt+0x10(\"%s\") -> eax=0x%08x\n", list[i], r);
            }
            fflush(stderr);
        } } }
}
static void fj_scpost_tick(CPU *c, int fjn){
    /* card t_63791db4 — SCPOST_AT=<dispatch>[,KEEP]: reposta a MENSAGEM (10,3)
     * no barramento [0x11df164].  (10,3) e' exatamente o que o load usa para
     * criar a logica de tela pelo registry 0x11df160->vt[0x30] (medido:
     * "(10,3) arg=Levels/seaside_skirmish/"), e (10,5) a destroi logo depois.
     * Repostar e' o caminho do proprio jogo para religar a UI depois que
     * [0x115cdc8] ficou NULL.  SCPOST_KEEP=1 repete a cada 200 dispatches. */
    static int at = -2, keep = -1, done = 0, n = 0;
    if (at == -2){ const char *e = getenv("SCPOST_AT"); at = (e && *e) ? atoi(e) : 0;
                   { const char *k = getenv("SCPOST_KEEP"); keep = (k && *k && *k != '0'); } }
    if (!at) return;
    if (!((!done && fjn >= at) || (keep && fjn >= at && (fjn % 200) == 0))) return;
    done = 1;
    { uint32_t bus = mem_is_committed(0x11df164u) ? MR32(0x11df164u) : 0u, vt = 0, post = 0, r;
      uint32_t a[4];
      if (bus && mem_is_committed(bus)) vt = MR32(bus);
      if (vt && mem_is_committed(vt + 0x14u)) post = MR32(vt + 0x14u);
      if (!post){ fprintf(stderr, "[scpost] bus/vt+0x14 nulo (bus=%08x vt=%08x)\n", bus, vt); fflush(stderr); return; }
      a[0] = 10; a[1] = 3; a[2] = 0; a[3] = 0;
      r = guest_call_this(c, post, bus, a, 4);
      fprintf(stderr, "[scpost] #%d dispatch=%d post(10,3) bus=%08x fn=%08x -> eax=0x%08x"
                      "  [0x115cdc8]=0x%08x\n",
              ++n, fjn, bus, post, r, mem_is_committed(0x115cdc8u) ? MR32(0x115cdc8u) : 0u);
      fflush(stderr); }
}

static void fj_hud_tick(CPU *c, int fjn){
    /* (card t_d0c61f18) O "cgl+0x428" do card anterior estava no objeto ERRADO.
     * 0x945dbf / 0x945e1f / 0x94cdfb / 0x949b5c sao slots da vtable
     * 0x00eaa28c = .?AVBF2HudManager@hud@hfe@dice@@, e o `this` medido com
     * GTRACE nesses tres (ret=0x70053a58 vindo do SwiffPlayer e ret=0x008121c6
     * do laco) e' 0x10042f50 = [engine+0x1c]+0x30 -- NAO [0x116f628]
     * (ClientGameLogic, vt 0xd7278c).  Estado real do HUD:
     *   +0x428  byte "HUD/jogo ativo" (getter 0x949bff, setter 0x949c0d)
     *   +0x429  segundo byte (getter 0x949c06)
     *   +0xb8   objeto de 0x6f8 B criado por 0x953e43 (slot vt+0x0c) via
     *           0x9cec0a; 0x945dbf faz [this+0xb8]->vt+0x48()
     *   +0xc0   objeto de 0x9c B criado no mesmo 0x953e43 (0x9b0b35)
     * Knobs: HUDDBG=<dispatch>|-1 (a cada 300), HUDACT=1 (byte[hud+0x428]=1),
     * HUDVIEW=<hex> ([hud+0xb8]=valor), HUDCALL=<dispatch> (chama 0x945dbf). */
    { static int hd = -2, act = -1;
      if (hd == -2){ const char *e = getenv("HUDDBG"); hd = (e && *e) ? atoi(e) : 0;
                     { const char *a = getenv("HUDACT"); act = (a && *a && *a != '0'); } }
      if (!hd && !act) return;
      { uint32_t eng = mem_is_committed(0x115ca84u) ? MR32(0x115ca84u) : 0u;
        uint32_t mgr = (eng && mem_is_committed(eng + 0x1cu)) ? MR32(eng + 0x1cu) : 0u;
        uint32_t hud = (mgr && mem_is_committed(mgr + 0x30u)) ? mgr + 0x30u : 0u;
        if (!hud || !mem_is_committed(hud)) return;
        int show = (hd == -1) ? (fjn % 300) == 0 : (fjn == hd);
        if (show){
            uint32_t vt  = MR32(hud);
            uint32_t b8  = mem_is_committed(hud + 0xb8u) ? MR32(hud + 0xb8u) : 0u;
            uint32_t b8vt = (b8 && mem_is_committed(b8)) ? MR32(b8) : 0u;
            uint32_t c0  = mem_is_committed(hud + 0xc0u) ? MR32(hud + 0xc0u) : 0u;
            fprintf(stderr, "[hud] d=%d eng=%08x mgr=%08x hud=%08x vt=%08x %s"
                            " | +428=%u +429=%u | +b8=%08x vt=%08x +c0=%08x\n",
                    fjn, eng, mgr, hud, vt, (vt == 0x00eaa28cu) ? "BF2HudManager" : "?",
                    mem_is_committed(hud + 0x428u) ? MR8(hud + 0x428u) : 0u,
                    mem_is_committed(hud + 0x429u) ? MR8(hud + 0x429u) : 0u,
                    b8, b8vt, c0);
            if (b8 && mem_is_committed(b8)){
                fprintf(stderr, "[hud]   b8: vt+0x18=0x%08x vt+0x24=0x%08x vt+0x34=0x%08x"
                                " vt+0x38=0x%08x vt+0x48=0x%08x | obj: +18=%08x +24=%08x +34=%08x +38=%08x\n",
                        (b8vt && mem_is_committed(b8vt + 0x18u)) ? MR32(b8vt + 0x18u) : 0u,
                        (b8vt && mem_is_committed(b8vt + 0x24u)) ? MR32(b8vt + 0x24u) : 0u,
                        (b8vt && mem_is_committed(b8vt + 0x34u)) ? MR32(b8vt + 0x34u) : 0u,
                        (b8vt && mem_is_committed(b8vt + 0x38u)) ? MR32(b8vt + 0x38u) : 0u,
                        (b8vt && mem_is_committed(b8vt + 0x48u)) ? MR32(b8vt + 0x48u) : 0u,
                        mem_is_committed(b8 + 0x18u) ? MR32(b8 + 0x18u) : 0u,
                        mem_is_committed(b8 + 0x24u) ? MR32(b8 + 0x24u) : 0u,
                        mem_is_committed(b8 + 0x34u) ? MR32(b8 + 0x34u) : 0u,
                        mem_is_committed(b8 + 0x38u) ? MR32(b8 + 0x38u) : 0u);
            }
            fflush(stderr);
        }
        if (act && mem_is_committed(hud + 0x428u) && MR8(hud + 0x428u) == 0u){
            static int done = 0;
            if (!done){ done = 1;
                MR8(hud + 0x428u) = 1;
                fprintf(stderr, "[hud] HUDACT: byte[%08x+0x428] = 1 (dispatch %d)\n", hud, fjn);
                fflush(stderr); } }
        { static int vv = -2; if (vv == -2){ const char *v = getenv("HUDVIEW");
              vv = (v && *v) ? 1 : 0;
              if (vv){ uint32_t x = (uint32_t)strtoul(v, 0, 16);
                  if (mem_is_committed(hud + 0xb8u)){ MR32(hud + 0xb8u) = x;
                      fprintf(stderr, "[hud] HUDVIEW: [%08x+0xb8] = %08x\n", hud, x);
                      fflush(stderr); } } } }
        { static int hc = -2; if (hc == -2){ const char *v = getenv("HUDCALL");
              hc = (v && *v) ? atoi(v) : 0; }
          if (hc > 0 && fjn == hc){
              uint32_t r = 0;
              if (guest_fn_at_addr(0x00945dbfu)) r = guest_call_this(c, 0x00945dbfu, hud, 0, 0);
              fprintf(stderr, "[hud] HUDCALL: 0x945dbf(this=%08x) -> 0x%08x  [+428=%u +b8=%08x]\n",
                      hud, r, mem_is_committed(hud + 0x428u) ? MR8(hud + 0x428u) : 0u,
                      mem_is_committed(hud + 0xb8u) ? MR32(hud + 0xb8u) : 0u);
              fflush(stderr);
          } }
      } }
}
static void fj_hook_tick(CPU *c){
    static int fjat = -1, fjsrv = -1, fjdone = 0, fjsrvdone = 0, fjn = 0;
    /* BKWATCH=1 (card t_daf65f29): watch the Backend's soldier count
     * (Backend 0x1004b720 + 0xb0, the field getSoldierCount returns) from the
     * first dispatch on, so every write -- and the instruction that did it --
     * shows in the log.  WATCHLOG=1 prints each change. */
    { static int bkw = -1;
      if (bkw < 0){ const char *e = getenv("BKWATCH"); bkw = (e && *e && *e != '0'); }
      if (bkw){ static int armed = 0;
          if (!armed && mem_is_committed(0x1004b7d0u)){ extern void watch_arm(uint32_t); watch_arm(0x1004b7d0u); armed = 1; }
          /* poll the two indirections the soldier stubs walk:
           *   Backend (SwiffPlayer .data 0x7064a2d0) +0xb0 -> inner list object
           *      inner +0x00 = vtable, inner vtable +0x24 = "count" method */
          { static unsigned last = 0xffffffffu;
            unsigned bk = mem_is_committed(0x7064a2d0u) ? MR32(0x7064a2d0u) : 0u;
            unsigned inner = (bk && mem_is_committed(bk + 0xb0u)) ? MR32(bk + 0xb0u) : 0u;
            if (inner != last){ last = inner;
                fprintf(stderr, "[bkw] dispatch=%d backend=%08x inner=%08x vtable=%08x\n",
                        fjn, bk, inner,
                        (inner && mem_is_committed(inner)) ? MR32(inner) : 0u);
                fflush(stderr); } } } }
    if (fjat < 0){ const char *v = getenv("FORCEJOIN_AT"); fjat = v ? atoi(v) : 400;
                   { const char *s = getenv("FORCEJOIN_SRV_AT"); fjsrv = s ? atoi(s) : -1; }
                   { const char *h = getenv("FORCEJOIN_HOLD"); if (h && *h && *h != '0') g_fj_active = 0; } }
    fjn++;
    if (fj_on() && !fjsrvdone && fjsrv > 0 && fjn >= fjsrv){
        fjsrvdone = 1; g_fj_want_server = 1;
        { uint32_t eng = mem_is_committed(0x0115CA84u) ? MR32(0x0115CA84u) : 0;
          fprintf(stderr, "[forcejoin] fase SERVIDOR: 0x408d3b this=0x%08x (dispatch %d)\n", eng, fjn);
          if (eng){ uint32_t a[2]; a[0]=0; a[1]=0;
              uint32_t r = guest_call_this(c, 0x00408d3bu, eng, a, 2);
              fprintf(stderr, "[forcejoin] fase SERVIDOR -> eax=0x%08x al=%u [0x116e390]=0x%08x\n",
                      r, r & 0xffu, mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0); } }
        g_fj_want_server = 0;
    } else if (fj_on() && !fjdone && fjn >= fjat){
        fjdone = 1; g_fj_active = 1;
        { uint32_t eng = mem_is_committed(0x0115CA84u) ? MR32(0x0115CA84u) : 0;
          fprintf(stderr, "[forcejoin] fase CLIENTE: 0x408d3b this=0x%08x (dispatch %d)\n", eng, fjn);
          if (eng){ uint32_t a[2]; a[0]=0; a[1]=0;
              unsigned ci0 = fj_fe_client();
              uint32_t r = guest_call_this(c, 0x00408d3bu, eng, a, 2);
              fprintf(stderr, "[forcejoin] fase CLIENTE -> eax=0x%08x al=%u [0x116e390]=0x%08x\n",
                      r, r & 0xffu, mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0);
              fj_fe_keep_soldiers(ci0); }
          { const char *qa = getenv("FORCEJOIN_QUIT_AT");
            g_fj_quit_at = (qa && *qa) ? atoi(qa) : 0; }
          g_fj_quit_eng = eng;
          /* (card t_ad424024) SAIDA LIMPA: o laco do engine termina quando
           * [BF2Engine+0x48] != 0 -- e' o teste de 0x40f83b, o MESMO que o
           * front end usa ao pedir quit.  Depois que o join voltou (a conexao
           * ja' foi destruida) nao ha mais nada para o laco fazer; marcar o
           * flag faz o engine sair pelo proprio caminho de teardown, que
           * termina em guest exit(0) (baseline: "guest exit(0) - exiting
           * (ret=0x008ae335)").  FORCEJOIN_QUIT=0 desliga. */
          { const char *q = getenv("FORCEJOIN_QUIT");
            if (!(q && *q && *q == '0') && eng && mem_is_committed(eng + 0x48u)
                && (g_fj_quit_at <= 0 || fjn >= g_fj_quit_at)){
                MR8(eng + 0x48u) = 1;
                g_fj_quit_marked = 1;   /* liga o DRAINGUARD (card t_d4b723a2) */
                fprintf(stderr, "[forcejoin] quit: [BF2Engine+0x48]=1 (0x%08x) -> engine entra no teardown"
                                "  [card t_66db0ab8: e' ESTE flag que faz o NetOp mandar"
                                " sysf/TXN=Goodbye reason=GOODBYE_CLIENT_NORMAL (61 B) e o cliente sair;"
                                " FORCEJOIN_QUIT=0 desliga]\n", eng + 0x48u);
                { const char *w = getenv("FORCEJOIN_EXIT_SECS");
                  int secs = (w && *w) ? atoi(w) : 8;
                  if (secs > 0){
                      pthread_t th;
                      if (pthread_create(&th, 0, fj_exit_watchdog, (void *)(intptr_t)secs) == 0)
                          pthread_detach(th);
                      else fprintf(stderr, "[forcejoin] sem watchdog de saida (pthread_create falhou)\n");
                  } } } }
        }
    }
    /* (card t_283f7bbd) FORCEJOIN_SRV2=<dispatch>: repete a fase SERVIDOR de
     * 0x408d3b DEPOIS do join + GM Game Start -- e' o caminho do PROPRIO ENGINE
     * (start-game -> GameServer::start -> maplist -> Game::loadLevel 0x4e8f5f
     * -> LevelManager::startLevel 0x51415e), sem chamar loadLevel a mao.  Usa
     * a MESMA janela de interceptacao do getter GSIsServer das fases
     * existentes (g_fj_active=1 + g_fj_want_server=1 -> ramo servidor). */
    { static int s2at = -2, s2done = 0;
      if (s2at == -2){ const char *v = getenv("FORCEJOIN_SRV2"); s2at = (v && *v) ? atoi(v) : 0; }
      if (!s2done && s2at > 0 && fjn >= s2at){
          int sv0 = g_fj_want_server, a0 = g_fj_active;
          s2done = 1;
          { uint32_t eng = mem_is_committed(0x0115CA84u) ? MR32(0x0115CA84u) : 0;
            g_fj_want_server = 1; g_fj_active = 1;
            fprintf(stderr, "[forcejoin] fase SERVIDOR-2 (pos-join): 0x408d3b this=0x%08x (dispatch %d)\n",
                    eng, fjn);
            if (eng){ uint32_t a[2]; a[0]=0; a[1]=0;
                uint32_t r = guest_call_this(c, 0x00408d3bu, eng, a, 2);
                fprintf(stderr, "[forcejoin] fase SERVIDOR-2 -> eax=0x%08x al=%u [0x116e390]=0x%08x\n",
                        r, r & 0xffu, mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0); } }
          g_fj_want_server = sv0; g_fj_active = a0;
      }
    }
    /* FORCEJOIN_QUIT_AT (card t_d4b723a2): a marca do quit pode ser ADIADA para
     * um dispatch posterior ao do join.  Serve para medir o que o card pede --
     * "o cliente apresenta frames depois do 900 com FORCEJOIN_QUIT=1": com o
     * quit no mesmo dispatch do join o laco do engine sai em 840 e nao ha
     * frame depois do 900 para mostrar.  Com FORCEJOIN_QUIT_AT=1400 o join
     * continua em FORCEJOIN_AT=900, o cliente apresenta 900..1400 normalmente e
     * SO' DEPOIS entra no teardown (que agora termina).  Default 0 = junto do
     * join (comportamento antigo). */
    if (g_fj_quit_eng && !g_fj_quit_marked && g_fj_quit_at > 0 && fjn >= g_fj_quit_at){
        const char *q = getenv("FORCEJOIN_QUIT");
        uint32_t eng2 = g_fj_quit_eng;
        if (!(q && *q && *q == '0') && mem_is_committed(eng2 + 0x48u)){
            MR8(eng2 + 0x48u) = 1;
            g_fj_quit_marked = 1;
            fprintf(stderr, "[forcejoin] quit ADIADO (FORCEJOIN_QUIT_AT=%d): [BF2Engine+0x48]=1"
                            " (0x%08x) no dispatch %d -> engine entra no teardown\n",
                    g_fj_quit_at, eng2 + 0x48u, fjn);
            { const char *w = getenv("FORCEJOIN_EXIT_SECS");
              int secs = (w && *w) ? atoi(w) : 8;
              if (secs > 0){
                  pthread_t th;
                  if (pthread_create(&th, 0, fj_exit_watchdog, (void *)(intptr_t)secs) == 0)
                      pthread_detach(th);
              } }
        }
    }
    /* NOQUIT120=1 (card t_e1db5f6d): DIAGNOSTIC.  Right after the NetClient step
     * thread returns (tid=105) the client sets its "shutdown requested" byte
     * [GameClient+0x120]; the very next frame update (0x4f31cb) sees it and calls
     * GameClient::shutdown 0x4f2565, whose virtual dtor at 0x4f2605
     * (`call [MR32(this+0xc0)]`, arg 1) walks a container with garbage
     * base/count and spins ~4e9 iterations of operator delete -- measured: the
     * frame loop never presents again and the log fills with
     * `[fatal] host fault rip=... rdi=0x0` (R166A, FAULTSTOP=400).  This knob
     * clears the byte on every dispatch so the loop keeps running: it answers
     * "what does the client do after the transition" WITHOUT the shutdown.
     * Measurement only, off by default. */
    { static int nq = -1; static unsigned long long seen = 0;
      if (nq < 0){ const char *v = getenv("NOQUIT120"); nq = (v && *v && *v != '0'); }
      if (nq){
          uint32_t g = mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0;
          if (g && mem_is_committed(g + 0x120u) && MR8(g + 0x120u)){
              if (seen++ < 3)
                  fprintf(stderr, "[noquit120] [+0x120]=1 at dispatch %d (guest eip=0x%08x) -> cleared\n",
                          fjn, c->eip);
              MR8(g + 0x120u) = 0;
          }
      } }
    /* SKIPSHUTDOWN=1 (card t_e1db5f6d): DIAGNOSTIC code patch.  The client's
     * per-frame update tests its "shutdown requested" byte and, when set, calls
     * GameClient::shutdown 0x4f2565 (see NOQUIT120 above).  The bytes at
     * 0x4f31bc in the image are
     *     38 9e 20 01 00 00   cmp byte [esi+0x120], bl
     *     74 13               je  0x4f31d7
     * so flipping the 0x74 at 0x4f31c2 to 0xeb (jmp) makes the update SKIP the
     * shutdown forever and keep the frame loop alive.  This answers "what does
     * the client do after the transition" -- and whether the level renderer
     * ever submits a world draw -- without the crash.  Measurement only. */
    { static int sd = -1; static int sd_done = 0;
      if (sd < 0){ const char *v = getenv("SKIPSHUTDOWN"); sd = (v && *v && *v != '0'); }
      if (sd && !sd_done){
          sd_done = 1;
          if (mem_is_committed(0x4f31c2u)){ 
              uint8_t before = MR8(0x4f31c2u);
              MR8(0x4f31c2u) = 0xebu;
              fprintf(stderr, "[skipshutdown] image patch 0x4f31c2: 0x%02x -> 0xeb (je -> jmp:"
                              " GameClient::shutdown 0x4f2565 never runs)\n", before);
          } else fprintf(stderr, "[skipshutdown] 0x4f31c2 not committed -- no patch\n");
      } }
    if (fjdone) fj_level_tick(c, fjn, fjat);
    fj_vfsprobe_tick(c, fjn, fjat);
    /* (card t_49baaf1c) FMDBG: o MESMO FileManager, mas tambem o teste
     * "existe" (vt+0x1c) e a matriz nome-raiz x nome-com-prefixo. */
    fj_fmdbg_tick(c, fjn);
    fj_runcon_tick(c, fjn, fjat);
    fj_lvdbg_tick(c, fjn);
    fj_heapscan_tick(fjn);
    fj_memdbg_tick(fjn);
    fj_vthist_tick(fjn);
    fj_clsdbg_tick(fjn);
    fj_player_tick(c, fjn);
    fj_view_tick(c, fjn, fjat);
    fj_hud_tick(c, fjn);
    fj_scpost_tick(c, fjn);
}
static int g_eng_this_ = 0;
/* (card t_d0c61f18) ultimo objeto de view de UI visto por VIEWNULL (o que o
 * laco usa como "view" antes do render de mundo); VIEWPUSH=ui empurra ELE como
 * registro de view -- prova do pipeline de 0x4882de/0x4886b5 sem depender do
 * spawn do soldado. */
uint32_t g_bfh_last_uiview = 0;
int win32_engine_hook(CPU *c, uint32_t o){
    static int on = -1;
    if (on < 0){
        const char *e2 = getenv("AUTOHOST"); on = e2 && *e2 ? atoi(e2) : 0;
        /* card t_9035a196: RCCMD sozinho ja' significa "mantenha o laco vivo e
         * injete este comando de console": sem laco vivo a acao do comando nao
         * tem executor (medido no R55). */
        if (!on && getenv("RCCMD") && *getenv("RCCMD")) on = 3;
        /* card t_926a4937: RCREAL injeta a linha pelo EXECUTOR real, e o laco
         * de frame so' precisa estar vivo (AUTOHOST=2), sem startTutorial. */
        if (!on && getenv("RCREAL") && *getenv("RCREAL")){
            const char *am = getenv("AUTOHOST");
            on = (am && *am) ? atoi(am) : 2;
            if (!on) on = 2;
        }
        if (!on && getenv("CMDMAP") && *getenv("CMDMAP")){
            const char *am = getenv("AUTOHOST");
            on = (am && *am) ? atoi(am) : 2;
            if (!on) on = 2;
        }
        if (!on && getenv("RCEXEC") && *getenv("RCEXEC")){
            const char *am = getenv("AUTOHOST");
            on = (am && *am) ? atoi(am) : 2;
            if (!on) on = 2;
        }
        /* (card t_ad424024) FORCEJOIN NAO liga mais o keeploop por si: com
         * `on = 2` o dispatcher devolve TRUE em toda volta e o laco de frame
         * nao roda -- medido: 0 `[gl] present` em 40 s, contra 300 frames do
         * mesmo binario sem FORCEJOIN.  A injecao roda aqui mesmo e devolve 0
         * (laco normal, front end desenha) ATe' o 0x408d3b; depois dela o jogo
         * segue o caminho normal de teardown/saida (exit 0). */
    }
    static int it = 0;
    if (!on){
        if (fj_on()) fj_hook_tick(c);
        return 0;
    }
    /* ENGDBG=1: identifica os singletons do engine citados no hostServer/
     * startServer (0x408d3b) uma vez, ainda no inicio do laco. */
    { static int ed = -1, done = 0;
      if (ed < 0) ed = getenv("ENGDBG") ? 1 : 0;
      if (ed && !done){ done = 1;
          static const uint32_t g[5] = { 0x116e390u, 0x11df15cu, 0x11df160u, 0x11df164u, 0x1174d94u };
          for (int k = 0; k < 5; k++){
              uint32_t p = mem_is_committed(g[k]) ? MR32(g[k]) : 0;
              fprintf(stderr, "[engdbg] [0x%08x] = 0x%08x", g[k], p);
              if (p && mem_is_committed(p)){ uint32_t vt = MR32(p);
                  fprintf(stderr, " vt=0x%08x", vt);
                  for (int j = 0; j < 8 && vt && mem_is_committed(vt + 4u*(uint32_t)j); j++)
                      fprintf(stderr, " [%02x]=0x%08x", 4*j, MR32(vt + 4u*(uint32_t)j)); }
              fprintf(stderr, "\n"); } } }
    /* RCCMD: injeta o comando de console quando o laco ja' rodou o suficiente
     * para existir executor.  Vale para qualquer modo (AUTOHOST=2 e' o caso
     * natural: manter o laco vivo e deixar o ENGINE executar o comando). */
    { static const char *rc = 0; static int at = -1, done = 0; static int n = 0;
      if (!rc){ rc = getenv("RCCMD"); { const char *v = getenv("RCCMD_AT"); at = v ? atoi(v) : 300; } }
      if (rc && *rc && !done && ++n >= at){ done = 1; guest_console_exec(c, rc); } }
    /* RCREAL: a linha de comando pelo executor REAL (vt+8 do singleton
     * [0x112fe80]), no laco do engine com o GIL na mao.  Tenta ate' acertar
     * uma vez; o objeto do console e' construido antes do 1o dispatch. */
    { static const char *rr = 0; static int rat = -1, rdone = 0, rn = 0;
      if (!rr){ rr = getenv("RCREAL"); { const char *v = getenv("RCREAL_AT"); rat = v ? atoi(v) : 120; } }
      if (rr && *rr && !rdone && ++rn >= rat){ rdone = 1; bfh_console_real(c, rr); } }
    /* RCEXEC: resolve o comando no gerenciador global e executa o handler. */
    { static const char *xe = 0, *xa = 0; static int xat = -1, xdone = 0, xn = 0;
      if (!xe){ xe = getenv("RCEXEC"); xa = getenv("RCEXEC_ARGS");
                { const char *v = getenv("RCEXEC_AT"); xat = v ? atoi(v) : 160; } }
      if (xe && *xe && !xdone && ++xn >= xat){
          xdone = 1; guest_cmd_do(c, xe, xa ? xa : "");
      } }
    /* FORCEJOIN: injecao (ver fj_hook_tick; tambem roda no caminho on==0). */
    if (fj_on()) fj_hook_tick(c);
    /* CMDMAP=<n>: despeja o mapa de comandos do Console depois de n dispatches. */
    { static int cm = -1, cmat = 0, cmn = 0, cmdone = 0;
      if (cm < 0){ const char *e = getenv("CMDMAP"); cm = (e && *e); cmat = (e && *e) ? atoi(e) : 0; }
      if (cm && !cmdone && ++cmn >= (cmat > 0 ? cmat : 300)){ cmdone = 1; cmdmap_dump(); } }
    /* AUTOHOST=2 (KEEPLOOP): NAO chama startTutorial.  Mantem o laco de frame do
     * engine vivo (dispatcher devolve TRUE) e entrega o GIL a cada volta, para
     * o PythonHost rodar init_module/console com o engine ainda de pe.  Medido
     * (R55): sem isso o dispatcher sai na primeira chamada por [this+0x48] != 0,
     * o laco termina e qualquer comando de console aceito depois nao tem quem o
     * execute. */
    if (on == 2){
        if (!g_eng_this && o && mem_is_committed(o)){
            g_eng_this = o;
            fprintf(stderr, "[keeploop] BF2Engine this=0x%08x b48=%u; laco de frame mantido vivo\n",
                    o, (unsigned)MR8(o + 0x48u)); }
        if ((++it & 0xFF) == 0)
            fprintf(stderr, "[keeploop] %d dispatches (GIL cedido a cada um)\n", it);
        guest_unlock();
        { struct timespec t = { 0, 2*1000*1000L }; nanosleep(&t, 0); }
        guest_lock(c);
        return 1;
    }
    /* AUTOHOST=3 (KEEPSTART, card t_9035a196): keeploop + startTutorial.  O
     * AUTOHOST=1 congela o laco de frame DENTRO do dispatcher, entao o update
     * (0x402476, `call *0x2c(vt)`) nunca mais roda -- e o loader mede esperar
     * justamente esse update.  Aqui o startTutorial sai numa thread e a thread
     * do engine CONTINUA no laco (devolve TRUE, cede o GIL por volta), que e' o
     * estado que um servidor de verdade tem. */
    if (on == 3){
        if (!g_eng_this && o && mem_is_committed(o)){
            g_eng_this = o;
            fprintf(stderr, "[keepstart] BF2Engine this=0x%08x b48=%u -> startTutorial(0x40acff), "
                            "laco de frame MANTIDO\n", o, (unsigned)MR8(o + 0x48u));
            uint32_t *v = calloc(5, sizeof *v);
            v[0] = 0x40acffu; v[1] = o; v[2] = 0; v[3] = 0; v[4] = 1u;
            pthread_t th;
            if (pthread_create(&th, 0, guestcall_thread, v) != 0){
                fprintf(stderr, "[keepstart] no host thread\n"); return 0; }
            pthread_detach(th);
        }
        if ((++it & 0x1FF) == 0)
            fprintf(stderr, "[keepstart] %d dispatches%s\n", it,
                    g_eng_done ? " (startTutorial ja retornou)" : " (startTutorial rodando)");

        guest_unlock();
        { struct timespec t = { 0, 1*1000*1000L }; nanosleep(&t, 0); }
        guest_lock(c);
        return 1;
    }
    if (!g_eng_this){
        if (!o || !mem_is_committed(o)) return 0;
        g_eng_this = o;
        fprintf(stderr, "[autohost] BF2Engine this=0x%08x [0]=%08x [4]=%08x [8]=%08x [c]=%08x "
                        "b48=%u -> startTutorial(0x40acff)\n", o, MR32(o), MR32(o+4u), MR32(o+8u),
                MR32(o+0xcu), (unsigned)MR8(o+0x48u));
        uint32_t *v = calloc(5, sizeof *v);
        v[0] = 0x40acffu; v[1] = o; v[2] = 0; v[3] = 0; v[4] = 1u;   /* 1 = sinaliza g_eng_done */
        pthread_t th;
        if (pthread_create(&th, 0, guestcall_thread, v) != 0){
            fprintf(stderr, "[autohost] no host thread\n"); return 0; }
        pthread_detach(th);
    }
    if (g_eng_done){
        fprintf(stderr, "[autohost] startTutorial returned; engine loop released (%d dispatches)\n", it);
        return 0;
    }
    if ((++it & 0x3F) == 0)
        fprintf(stderr, "[autohost] still in startTutorial (%d dispatches, GIL yielded)\n", it);
    guest_unlock();
    { struct timespec t = { 0, 4*1000*1000L }; nanosleep(&t, 0); }
    guest_lock(c);
    return 1;
}

/* ---- TerminateThread -----------------------------------------------------
 * A pthread cannot be killed safely, so the request is cooperative: the
 * target ends (as ExitThread would) at its next import call.  Only the lifted
 * DLLs get this (server.dll's StopServer, after its 10 s wait); SPEED2.EXE
 * keeps the old no-op, see GetExitCodeThread. */
static _Atomic int g_term_pending = 0;
void win32_thread_term_check(CPU *c){
    (void)c;
    if (__builtin_expect(!g_term_pending, 1)) return;
    Obj *o = (Obj*)tl_obj;
    if (!o || !o->term_req) return;
    g_term_pending--;
    fprintf(stderr, "[thread] tid=%u ends here: TerminateThread(%u) was requested\n", o->tid, o->exit_code);
    thread_finish(o, o->exit_code, c);
    guest_unlock();
    pthread_exit(0);
}
int win32_caller_module(void);
/* Windows' thread exit semantics (STILL_ACTIVE, real exit codes, working
 * TerminateThread) for SPEED2.EXE too: NFSU2_THREAD_EXIT=windows.  Off by
 * default: the exe has always been told that every thread had ended with 0,
 * and its RealCore wait loop (0x6F5A04) spins until that is true. */
static int exit_semantics(void){
    if (win32_caller_module()) return 1;
    static int g = -1;
    if (g < 0){ const char *e = getenv("NFSU2_THREAD_EXIT"); g = e && !strcasecmp(e, "windows"); }
    return g;
}

void win32_signal_event(uint32_t h){
    Obj *o = obj_get(h);
    if (!o || o->kind != OB_EVENT) return;
    pthread_mutex_lock(&o->mtx);
    o->signaled = 1;
    pthread_cond_broadcast(&o->cv);
    pthread_mutex_unlock(&o->mtx);
}

/* ---- WINMM multimedia timer --------------------------------------------
 * NFSU2 drives its front-end update loop from the timeSetEvent callback;
 * with a stub the menu animations do not advance and input is not
 * processed.  The game re-arms its one-shot timer inside the callback, so a
 * thread per timer is not an option: ONE timer thread processes all the
 * entries in turn.                                                       */
#define MAXTIMER 32
typedef struct {
    uint32_t proc, user, id;
    uint64_t due_us;          /* 0 = free */
    uint32_t period_us;       /* 0 = one-shot */
} Timer;

static Timer    g_tm[MAXTIMER];
static uint32_t g_timer_next_id = 1;
static int      g_timer_running = 0;
uint64_t        g_timer_ticks = 0;

/* Timers must use GAME time too; otherwise, when the emulator is slow, the
 * callbacks run far too often relative to the game's own time. */
uint64_t host_us(void);
static uint64_t now_us(void){ return host_us(); }

static void *timer_thread_main(void *p){
    (void)p;
    mem_altstack_install();
    CPU cpu; memset(&cpu,0,sizeof cpu);
    uint32_t stack_lo, stack_hi, teb;
    pthread_mutex_lock(&g_lock);
    stack_lo = g_tstack_next; g_tstack_next += GTHREAD_STACK; stack_hi = g_tstack_next;
    teb = 0x00C60000u;
    pthread_mutex_unlock(&g_lock);
    mem_commit(stack_lo, GTHREAD_STACK);
    mem_commit(teb, 0x2000);
    cpu.top = 0; cpu.fcw = 0x027f;   /* Windows default: PC=53, RC near, masked */
    cpu.fs_base = teb; cpu.gs_base = teb;
    MR32(teb+0x00)=0xFFFFFFFFu; MR32(teb+0x04)=stack_hi; MR32(teb+0x08)=stack_lo;
    MR32(teb+0x18)=teb; MR32(teb+0x24)=999u;
    MR32(teb+0x2C)=teb+0x1000u; MR32(teb+0x30)=0x00C10000u;

    for (;;){
        struct timespec ts = {0, 1000000L};      /* 1 ms */
        nanosleep(&ts, 0);
        uint64_t now = now_us();
        for (int i = 0; i < MAXTIMER; i++){
            uint32_t proc, user, id;
            pthread_mutex_lock(&g_lock);
            if (!g_tm[i].due_us || g_tm[i].due_us > now){ pthread_mutex_unlock(&g_lock); continue; }
            proc = g_tm[i].proc; user = g_tm[i].user; id = g_tm[i].id;
            if (g_tm[i].period_us) g_tm[i].due_us = now + g_tm[i].period_us;
            else                   g_tm[i].due_us = 0;      /* one-shot: done */
            pthread_mutex_unlock(&g_lock);

            cpu.esp = stack_hi - 0x1000u;
            { CPU *c=&cpu;
              /* stdcall: dw2, dw1, dwUser, uMsg, uTimerID  (right to left) */
              PUSH32(0u); PUSH32(0u); PUSH32(user); PUSH32(0u); PUSH32(id);
              PUSH32(0xDEAD7EADu); }
            guest_lock(&cpu);
            dispatch_indirect(&cpu, proc);
            guest_unlock();
            g_timer_ticks++;
        }
    }
    return 0;
}

/* ---- registry: in memory, "not found" by default ---- */
/* If the game cannot find a value it uses its own default - which is what we want. */
#define ERROR_SUCCESS         0u
#define ERROR_FILE_NOT_FOUND  2u


/* --- guest printf (wvsprintfA / wsprintfA): %[-0+ #][width][.prec][hlI]
 * d i u x X o c s % ; arguments are 32-bit stack slots (va_list = guest ptr). */
uint32_t guest_vformat(uint32_t out, uint32_t cap, const char *fmt, uint32_t va){   /* fileio.c: fprintf */
    char tmp[1100]; uint32_t n = 0;
    for (const char *p = fmt; *p && n < sizeof tmp - 64; p++){
        if (*p != '%'){ tmp[n++] = *p; continue; }
        char spec[32]; int k = 0; spec[k++] = '%'; p++;
        while (*p && strchr("-+ #0", *p) && k < 20) spec[k++] = *p++;
        while (*p >= '0' && *p <= '9' && k < 24) spec[k++] = *p++;
        if (*p == '.'){ spec[k++] = *p++; while (*p >= '0' && *p <= '9' && k < 28) spec[k++] = *p++; }
        /* MSVC length prefixes: l / ll / h / hh / I / I32 / I64.  "I64" used to
         * stop the skip at the digits, so `%I64d` came out as the literal "%6"
         * followed by "4d": the engine's own log-file name was built that way
         * and landed on disk as `_222034_2066422722-05-20 13:26:36.txt`. */
        int wide64 = 0;
        while (*p == 'l' || *p == 'h' || *p == 'I'){
            if (*p == 'I' && p[1] == '6' && p[2] == '4'){ wide64 = 1; p += 3; continue; }
            if (*p == 'I' && p[1] == '3' && p[2] == '2'){ p += 3; continue; }
            if (*p == 'l' && p[1] == 'l'){ wide64 = 1; p += 2; continue; }
            p++;
        }
        char cv = *p; if (!cv) break;
        if (wide64 && strchr("duixXo", cv) && k < 26){ spec[k++] = 'l'; spec[k++] = 'l'; }
        spec[k++] = cv; spec[k] = 0;
        int w = 0;
        if (cv == '%'){ tmp[n++] = '%'; continue; }
        uint32_t a = mem_is_committed(va + 3) ? MR32(va) : 0u; va += 4;
        uint64_t a64 = a;
        if (wide64 && strchr("duixXo", cv)){
            a64 = ((uint64_t)(mem_is_committed(va + 3) ? MR32(va) : 0u) << 32) | (uint64_t)a;
            va += 4;
        }
        if (cv == 's'){
            const char *sv = (a && mem_is_committed(a)) ? (const char *)(g_mem + a) : "(null)";
            char sv2[512]; snprintf(sv2, sizeof sv2, "%s", sv);
            w = snprintf(tmp + n, sizeof tmp - n, spec, sv2);
        } else if (cv == 'c') w = snprintf(tmp + n, sizeof tmp - n, spec, (int)(a & 0xFF));
        else if (cv == 'd' || cv == 'i')
            w = wide64 ? snprintf(tmp + n, sizeof tmp - n, spec, (long long)a64)
                       : snprintf(tmp + n, sizeof tmp - n, spec, (int)(int32_t)a);
        else if (cv == 'u' || cv == 'x' || cv == 'X' || cv == 'o')
            w = wide64 ? snprintf(tmp + n, sizeof tmp - n, spec, (unsigned long long)a64)
                       : snprintf(tmp + n, sizeof tmp - n, spec, (unsigned)a);
        else { tmp[n++] = '%'; tmp[n++] = cv; continue; }
        if (w > 0) n += (uint32_t)w < sizeof tmp - n ? (uint32_t)w : (uint32_t)(sizeof tmp - n - 1);
    }
    tmp[n] = 0;
    if (n >= cap) n = cap ? cap - 1 : 0;     /* wsprintf: at most 1024 chars */
    mem_commit(out, n + 1); memcpy(g_mem + out, tmp, n); MR8(out + n) = 0;
    return n;
}
/* ===================== guest printf core (MSVCR90 family) =====================
 * SwiffPlayer builds its text with MSVCR90's formatting family and, while those
 * imports were UNIMPLEMENTED, every one of them returned 0 and left the
 * destination buffer untouched: the movie's labels/keys came out empty and the
 * number->string path (_gcvt) never produced a digit.
 *
 * Measured call sites (all inside SwiffPlayer.dll, base 0x70500000):
 *   0x7058754a  _vsnprintf(buf=static, 500, fmt, ap)     -- the log helper
 *   0x70578912  _snprintf(buf, 15, "instance%d", counter)
 *   0x7056eda9  sprintf(buf, "%d", value)
 *   0x7056d0cd  _gcvt(double, 30, static buf)
 *
 * The va_list is a GUEST pointer walking 32-bit stack slots; a double or an
 * __int64 argument occupies two consecutive slots.  Everything formats into a
 * host buffer first and is then copied with committed-memory checks, so a bogus
 * destination cannot fault the runtime.
 */
#define GP_MAX 4096
typedef struct { char *p; uint32_t cap, n, want; int overflow; } gp_buf;

static void gp_put(gp_buf *b, const char *s, uint32_t len){
    b->want += len;
    if (b->n >= b->cap){ if (len) b->overflow = 1; return; }
    if (len > b->cap - b->n){ len = b->cap - b->n; b->overflow = 1; }
    if (len) memcpy(b->p + b->n, s, len);
    b->n += len;
}

/* bounded copy of a guest C string (the format itself); returns 1 if NUL seen */
static int gp_gstr(char *dst, uint32_t cap, uint32_t g){
    uint32_t i;
    if (!cap) return 0;
    if (!g || !mem_is_committed(g)){ dst[0] = 0; return 0; }
    for (i = 0; i + 1u < cap; i++){
        if (!mem_is_committed(g + i)) break;
        dst[i] = (char)MR8(g + i);
        if (!dst[i]) return 1;
    }
    dst[i] = 0;
    return 0;
}
/* UTF-16 guest string -> narrow (Windows "C" locale: byte == wide value) */
static uint32_t gp_w2a(char *dst, uint32_t cap, uint32_t g){
    uint32_t i = 0;
    if (!cap) return 0;
    if (g && mem_is_committed(g))
        while (i + 1u < cap && mem_is_committed(g + 2u*i)){
            unsigned ch = MR16(g + 2u*i);
            if (!ch) break;
            dst[i++] = (char)(ch & 0xFFu);
        }
    dst[i] = 0;
    return i;
}
/* guest string argument for %s / %S */
static void gp_argstr(gp_buf *b, uint32_t g, int wide){
    char tmp[1024];
    if (!g){ gp_put(b, "(null)", 6); return; }
    if (wide){ uint32_t n = gp_w2a(tmp, sizeof tmp, g); gp_put(b, tmp, n); }
    else      { gp_gstr(tmp, sizeof tmp, g); gp_put(b, tmp, (uint32_t)strlen(tmp)); }
}

/* Format `fmt` with the guest va_list at `va`.  Returns the length the output
 * WOULD have (MSVC's _vsnprintf uses that to report truncation); *used gets the
 * number of va bytes consumed. */
static uint32_t gp_format(gp_buf *b, const char *fmt, uint32_t va, uint32_t *used){
    uint32_t va0 = va;
    for (const char *p = fmt; *p; p++){
        if (*p != '%'){ gp_put(b, p, 1); continue; }
        p++;
        if (*p == '%'){ gp_put(b, "%", 1); continue; }
        char spec[48]; int k = 0; spec[k++] = '%';
        while (*p && strchr("-+ #0", *p) && k < 20) spec[k++] = *p++;
        if (*p == '*'){
            int w = (int)MR32(va); va += 4u;
            if (w < 0){ spec[k++] = '-'; w = -w; }
            k += snprintf(spec + k, sizeof spec - (size_t)k, "%d", w); p++;
        } else while (*p >= '0' && *p <= '9' && k < 24) spec[k++] = *p++;
        int prec = -1;
        if (*p == '.'){
            p++;
            if (*p == '*'){ prec = (int)MR32(va); va += 4u; p++; }
            else { prec = 0; while (*p >= '0' && *p <= '9') prec = prec*10 + (*p++ - '0'); }
        }
        int is64 = 0, wide = 0, hh = 0, hf = 0;
        for (;;){
            if (*p == 'h'){ if (p[1] == 'h'){ hh = 1; p += 2; } else { hf = 1; p++; } continue; }
            if (*p == 'l'){ p++; if (*p == 'l') p++; continue; }
            if (*p == 'L' || *p == 'q'){ is64 = 1; p++; continue; }
            if (*p == 'I' && p[1] == '6' && p[2] == '4'){ is64 = 1; p += 3; continue; }
            if (*p == 'I'){ p++; continue; }
            if (*p == 'w'){ wide = 1; p++; continue; }
            if (*p == 'z' || *p == 'j' || *p == 't'){ p++; continue; }
            break;
        }
        char cv = *p;
        if (!cv) break;
        if (prec >= 0){
            if (prec > 512) prec = 512;
            k += snprintf(spec + k, sizeof spec - (size_t)k, ".%d", prec);
        }
        char tmp[1200];
        switch (cv){
        case 'd': case 'i': case 'u': case 'o': case 'x': case 'X': {
            int is_signed = (cv == 'd' || cv == 'i');
            int64_t sv = 0; uint64_t uv = 0;
            if (is64){
                uint32_t lo = MR32(va), hi = MR32(va + 4u); va += 8u;
                uv = ((uint64_t)hi << 32) | (uint64_t)lo; sv = (int64_t)uv;
            } else {
                uint32_t lo = MR32(va); va += 4u;
                if (hh)      { uv = lo & 0xFFu;  sv = (int64_t)(int8_t)(lo & 0xFFu); }
                else if (hf) { uv = lo & 0xFFFFu; sv = (int64_t)(int16_t)(lo & 0xFFFFu); }
                else         { uv = lo;          sv = (int64_t)(int32_t)lo; }
            }
            spec[k++] = 'l'; spec[k++] = 'l'; spec[k] = cv; spec[k+1] = 0;
            int w = is_signed ? snprintf(tmp, sizeof tmp, spec, (long long)sv)
                              : snprintf(tmp, sizeof tmp, spec, (unsigned long long)uv);
            if (w > 0) gp_put(b, tmp, (uint32_t)w);
            break; }
        case 'c': case 'C': {
            uint32_t ch = MR32(va); va += 4u;
            spec[k] = 'c'; spec[k+1] = 0;
            { int w = snprintf(tmp, sizeof tmp, spec, (int)(ch & 0xFFu));
              if (w > 0) gp_put(b, tmp, (uint32_t)w); }
            (void)wide;
            break; }
        case 's': case 'S': {
            uint32_t g = MR32(va); va += 4u;
            gp_argstr(b, g, (cv == 'S') || wide);
            break; }
        case 'p': {
            uint32_t g = MR32(va); va += 4u;
            spec[k] = 'x'; spec[k+1] = 0;
            { int w = snprintf(tmp, sizeof tmp, spec, (unsigned)g); if (w > 0) gp_put(b, tmp, (uint32_t)w); }
            break; }
        case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A': {
            double d = MRF64(va); va += 8u;
            spec[k] = cv; spec[k+1] = 0;
            if (prec < 0 && cv != 'a' && cv != 'A'){ /* MSVC default: 6 significant/fraction digits */
                snprintf(spec + k, sizeof spec - (size_t)k, ".6%c", cv); }
            { int w = snprintf(tmp, sizeof tmp, spec, d); if (w > 0) gp_put(b, tmp, (uint32_t)w); }
            break; }
        case 'n': va += 4u; break;              /* no write-back: pointer targets unsupported */
        default:
            /* unknown conversion: copy it verbatim and consume no argument */
            gp_put(b, "%", 1);
            { char one[2]; one[0] = cv; one[1] = 0; gp_put(b, one, 1); }
            break;
        }
    }
    if (used) *used = va - va0;
    return b->want;
}

/* MSVCR90 printf-family entry: formats into a host buffer, then copies into the
 * guest.  `bounded` = the _vsnprintf/_snprintf contract (always NUL-terminated,
 * -1 on truncation); unbounded (sprintf/vsprintf) is capped at GP_MAX. */
static uint32_t gp_to_guest(uint32_t dst, uint32_t cap, uint32_t fmtg, uint32_t va,
                            int bounded, const char *tag){
    static char out[GP_MAX + 1];
    static int shown = 0;                        /* evidence: first formatted results */
    char fmt[512];
    if (!gp_gstr(fmt, sizeof fmt, fmtg)){
        fprintf(stderr, "  [%s] bad format pointer 0x%08x\n", tag, fmtg);
        return 0;
    }
    gp_buf b = { out, GP_MAX, 0, 0, 0 };
    uint32_t want = gp_format(&b, fmt, va, 0);
    out[b.n] = 0;
    if (bounded && !cap) return 0xFFFFFFFFu;      /* MSVC: count 0 -> -1, nothing written */
    uint32_t n = b.n;
    if (bounded && n > cap - 1u) n = cap - 1u;
    if (dst && mem_is_committed(dst)){
        mem_commit(dst, n + 1u);
        if (n) memcpy(g_mem + dst, out, n);
        MR8(dst + n) = 0;
    }
    if (shown < 12){
        shown++;
        char t[160]; uint32_t i;
        for (i = 0; i < n && i < 140; i++){
            char ch = out[i];
            t[i] = (ch == '\n') ? '|' : (ch == '\r') ? ' ' : (ch >= 32 && ch < 127) ? ch : '.';
        }
        t[i] = 0;
        fprintf(stderr, "  [%s] \"%s\"%s (buf=%08x cap=%u -> %u chars)%s\n",
                tag, t, (want > n) ? " (truncated)" : "", dst, cap, want,
                getenv("FMTDBG") ? "" : "");
        if (getenv("FMTDBG"))
            fprintf(stderr, "      [%s] fmt=\"%s\"@%08x va=%08x\n", tag, fmt, fmtg, va);
    }
    if (bounded && want > n) return 0xFFFFFFFFu;  /* MSVC _vsnprintf: -1 on truncation */
    return want;
}
/* ---- exported API ---- */
static uint32_t A(CPU *c, int i){ return MR32(c->esp + 4u*(uint32_t)i); }

/* --- simple persistent registry ----------------------------------------
 * The settings the game writes (graphics detail, resolution, sound) used to
 * be thrown away.  Here they are kept and written to ~/.nfsu2_registry. */
/* 512: DirectInput user maps (dinput_kbd.c) add an entry per rebound key */
#define MAXREG 512
static struct { char name[64]; int is_str; uint32_t dw; char sv[128]; } g_reg[MAXREG];
static int g_regn = 0;
static int g_reg_loaded = 0;

static const char *reg_path(void){
    static char pth[512];
    /* NFSU2_REGFILE=<path>: lets test runs use their own registry file */
    const char *rf = getenv("NFSU2_REGFILE");
    if (rf && *rf){ snprintf(pth, sizeof pth, "%s", rf); return pth; }
    const char *h = getenv("HOME");
    snprintf(pth, sizeof pth, "%s/.nfsu2_registry", h ? h : ".");
    return pth;
}
static void reg_load(void){
    if (g_reg_loaded) return;
    g_reg_loaded = 1;
    FILE *f = fopen(reg_path(), "r");
    fprintf(stderr, "  [registry] registry file %s%s\n", reg_path(), f ? "" : " (new)");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof line, f) && g_regn < MAXREG){
        char nm[64], val[128]; int isstr = 0; unsigned dw = 0;
        if (sscanf(line, "d %63[^=]=%u", nm, &dw) == 2){
            snprintf(g_reg[g_regn].name, 64, "%s", nm);
            g_reg[g_regn].is_str = 0; g_reg[g_regn].dw = dw; g_regn++;
        } else if (sscanf(line, "s %63[^=]=%127[^\n]", nm, val) == 2){
            snprintf(g_reg[g_regn].name, 64, "%s", nm);
            snprintf(g_reg[g_regn].sv, 128, "%s", val);
            g_reg[g_regn].is_str = 1; g_regn++;
        }
        (void)isstr;
    }
    fclose(f);
}
/* Written to "<file>.tmp" and renamed over the old file, so quitting (or a
 * crash) in the middle of the game's 29 back-to-back RegSetValueExA calls
 * can never leave a truncated registry behind. */
static void reg_save(void){
    char tmp[600]; snprintf(tmp, sizeof tmp, "%s.tmp", reg_path());
    FILE *f = fopen(tmp, "w");
    if (!f){ static int said = 0;
        if (!said++) fprintf(stderr, "  [registry] cannot write %s\n", tmp);
        return; }
    for (int i = 0; i < g_regn; i++){
        if (g_reg[i].is_str) fprintf(f, "s %s=%s\n", g_reg[i].name, g_reg[i].sv);
        else                 fprintf(f, "d %s=%u\n", g_reg[i].name, g_reg[i].dw);
    }
    if (fclose(f) == 0) rename(tmp, reg_path());
    else unlink(tmp);
}
static int reg_find(const char *nm){
    reg_load();
    for (int i = 0; i < g_regn; i++)
        if (!strcasecmp(g_reg[i].name, nm)) return i;
    return -1;
}
static void reg_put_dword(const char *nm, uint32_t v){
    int i = reg_find(nm);
    if (i < 0){ if (g_regn >= MAXREG) return; i = g_regn++;
                snprintf(g_reg[i].name, 64, "%s", nm); }
    g_reg[i].is_str = 0; g_reg[i].dw = v; reg_save();
}
static void reg_set_string(const char *nm, const char *v, int save){
    int i = reg_find(nm);
    if (i < 0){ if (g_regn >= MAXREG) return; i = g_regn++;
                snprintf(g_reg[i].name, 64, "%s", nm); }
    g_reg[i].is_str = 1; snprintf(g_reg[i].sv, 128, "%s", v);
    if (save) reg_save();
}
static void reg_put_string(const char *nm, const char *v){ reg_set_string(nm, v, 1); }
/* For the DirectInput user maps (dinput_kbd.c): set/delete without writing
 * the file each time, then one win32_reg_flush(). */
int win32_reg_get_str(const char *nm, char *out, unsigned cap){
    int i = reg_find(nm);
    if (i < 0 || !g_reg[i].is_str) return 0;
    snprintf(out, cap, "%s", g_reg[i].sv);
    return 1;
}
void win32_reg_set_str(const char *nm, const char *v){ reg_set_string(nm, v, 0); }
void win32_reg_del(const char *nm){
    int i = reg_find(nm);
    if (i < 0) return;
    memmove(&g_reg[i], &g_reg[i + 1], (size_t)(g_regn - i - 1) * sizeof g_reg[0]);
    g_regn--;
}
void win32_reg_flush(void){ reg_load(); reg_save(); }
/* A DWORD value of our own (hornmenu.c's HornVolume): read, and set with
 * the file written at once. */
int win32_reg_get_dword(const char *nm, uint32_t *out){
    int i = reg_find(nm);
    if (i < 0 || g_reg[i].is_str) return 0;
    *out = g_reg[i].dw;
    return 1;
}
void win32_reg_put_dword(const char *nm, uint32_t v){ reg_put_dword(nm, v); }

/* GetTimeZoneInformation: the host's real zone.  TIME_ZONE_INFORMATION
 * (172 bytes): Bias@0, StandardName[32 WCHAR]@4, StandardDate@68,
 * StandardBias@84, DaylightName@88, DaylightDate@152, DaylightBias@168.
 * Transition dates are this year's, as absolute dates (wYear != 0), which
 * the CRT's tzset/_isindst accept; found by scanning the year hour by hour. */
static void put_systime(uint32_t p, time_t t){
    struct tm g; gmtime_r(&t, &g);
    MR16(p+0)=(uint16_t)(g.tm_year+1900); MR16(p+2)=(uint16_t)(g.tm_mon+1); MR16(p+4)=(uint16_t)g.tm_wday;
    MR16(p+6)=(uint16_t)g.tm_mday; MR16(p+8)=(uint16_t)g.tm_hour; MR16(p+10)=(uint16_t)g.tm_min;
    MR16(p+12)=0; MR16(p+14)=0;
}
static uint32_t tz_info(uint32_t p){
    time_t now = time(0); struct tm lt; localtime_r(&now, &lt);
    struct tm y0 = {0}; y0.tm_year = lt.tm_year; y0.tm_mday = 1; y0.tm_isdst = -1;
    time_t t0 = mktime(&y0);
    long std_off = lt.tm_isdst > 0 ? 0 : lt.tm_gmtoff, dst_off = lt.tm_isdst > 0 ? lt.tm_gmtoff : 0;
    time_t to_dst = 0, to_std = 0;
    struct tm a; localtime_r(&t0, &a);
    int prev = a.tm_isdst > 0;
    for (time_t t = t0 + 3600; t < t0 + 366 * 86400; t += 3600){
        struct tm b; localtime_r(&t, &b);
        int d = b.tm_isdst > 0;
        if (d) dst_off = b.tm_gmtoff; else std_off = b.tm_gmtoff;
        if (d != prev){
            time_t lo = t - 3600, hi = t;                 /* to the minute */
            while (hi - lo > 60){ time_t m = lo + (hi - lo) / 2; struct tm x; localtime_r(&m, &x);
                                  if ((x.tm_isdst > 0) == d) hi = m; else lo = m; }
            if (d) to_dst = hi; else to_std = hi;
            prev = d;
        }
    }
    if (!std_off && !dst_off) std_off = lt.tm_gmtoff;
    if (p){
        mem_commit(p, 172); memset(g_mem + p, 0, 172);
        MR32(p) = (uint32_t)(int32_t)(-std_off / 60);
        const char *sn = tzname[0] ? tzname[0] : "", *dn = tzname[1] ? tzname[1] : "";
        for (int i = 0; i < 31 && sn[i]; i++) MR16(p + 4 + 2*i) = (uint8_t)sn[i];
        for (int i = 0; i < 31 && dn[i]; i++) MR16(p + 88 + 2*i) = (uint8_t)dn[i];
        if (to_dst && to_std){
            put_systime(p + 152, to_dst + std_off);       /* wall clock before the switch */
            put_systime(p + 68,  to_std + dst_off);
            MR32(p + 168) = (uint32_t)(int32_t)(-(dst_off - std_off) / 60);
        }
    }
#ifdef __wasm__
    /* the zone comes from the page (runtime/web/tz.c): show what the game got */
    { static int shown; if (!shown++){
        struct tm a, b; time_t td = to_dst + std_off, ts = to_std + dst_off; gmtime_r(&td, &a); gmtime_r(&ts, &b);
        fprintf(stderr, "[hle] GetTimeZoneInformation: bias %ld min, \"%s\" / \"%s\", daylight %04d-%02d-%02d %02d:%02d,"
                " standard %04d-%02d-%02d %02d:%02d (local) -> %s\n", -std_off / 60, tzname[0], tzname[1],
                a.tm_year + 1900, a.tm_mon + 1, a.tm_mday, a.tm_hour, a.tm_min, b.tm_year + 1900, b.tm_mon + 1, b.tm_mday,
                b.tm_hour, b.tm_min, !to_dst || !to_std ? "unknown (no DST)" : lt.tm_isdst > 0 ? "daylight" : "standard"); } }
#endif
    if (!to_dst || !to_std) return 0;                    /* TIME_ZONE_ID_UNKNOWN: no DST */
    return lt.tm_isdst > 0 ? 2u : 1u;                    /* DAYLIGHT / STANDARD */
}
/* Free/total bytes of the volume holding the saves (NFSU2_SAVEDIR, else HOME). */
static uint32_t disk_space(uint64_t *fr, uint64_t *tot){
    struct statfs sf; const char *d = getenv("NFSU2_SAVEDIR");
    if (!d || !*d) d = getenv("HOME");
    if (!d || statfs(d, &sf) != 0){ *fr = 8ull << 30; *tot = 64ull << 30; return 1; }
    *fr = (uint64_t)sf.f_bavail * sf.f_bsize; *tot = (uint64_t)sf.f_blocks * sf.f_bsize;
    return 1;
}

/* --- ctype family ---------------------------------------------------------
 * MSVCR90 exports the C predicates as plain functions (`int isspace(int)`,
 * __cdecl, one stack argument, nothing popped by the callee).  The MSVC
 * implementation returns a mask from the _pctype table, not 1, and callers
 * inside the engine compare against those masks (`_isctype`), so answer with
 * the real mask instead of a truth value.  C locale only: that is the locale
 * this runtime claims everywhere else (the engine asks for "ENG_US").
 *   _ISUPPER 0x001 _ISLOWER 0x002 _ISDIGIT 0x004 _ISSPACE  0x008
 *   _ISPUNCT 0x010 _ISCNTRL 0x020 _ISBLANK 0x040 _ISXDIGIT 0x080
 *   _ISALPHA 0x100 _ISALNUM (_ISALPHA|_ISDIGIT) _ISGRAPH _ISPRINT
 */
#define W32_ISUPPER 0x001
#define W32_ISLOWER 0x002
#define W32_ISDIGIT 0x004
#define W32_ISSPACE 0x008
#define W32_ISPUNCT 0x010
#define W32_ISCNTRL 0x020
#define W32_ISBLANK 0x040
#define W32_ISXDIGIT 0x080
#define W32_ISALPHA 0x100
/* ALNUM is a PREDICATE BIT of its own, and GRAPH/PRINT are composed from it.
 * Composed from W32_ISALPHA instead, every printable character carried the
 * alpha bit and isalpha('|') was true -- measured in CPython's getargs.c: the
 * '|' of "s|OOO" was classified as a letter, its `min = max` case never ran,
 * PyArg_ParseTuple returned 0 and _PyExc_Init's PyImport_ImportModule
 * ("__builtin__") killed the interpreter with Py_FatalError.
 *
 * The one character that must NOT carry it is the separator itself: SPACE and
 * TAB are SPACE|BLANK|PUNCT.  With the bit set, CPython's tokenizer -- which
 * continues a NAME while isalnum(ch) -- read `import sys` as ONE name and the
 * bootstrap PyRun_SimpleString failed with "name 'import sys' is not defined".
 * The engine needs the PUNCT half of these two (its settings/keyword scanner
 * treats the separator as punctuation), so both bits stay.
 *
 * GRAPH and PRINT DO NOT COMPOSE OUT OF ALNUM.  They used to (GRAPH =
 * ALNUM|PUNCT, PRINT = GRAPH|BLANK), which made the ALNUM bit true for every
 * punctuation character -- isalnum('.') == isalnum(':') == isalnum('(') ==
 * true.  CPython 2.3.4's tokenizer ran the name scan `while (isalnum(c) ||
 * c == '_')`, so `class GameStatus:` tokenized as the single NAME
 * "GameStatus:" and `from bf2.Timer import Timer` as "bf2.Timer": measured as
 * a SyntaxError at line 9 of scripts\bf2\__init__.py just after the file had
 * been read correctly char by char, and no sub-import at all. */
#define W32_ISALNUM 0x200
#define W32_ISGRAPH 0x400
#define W32_ISPRINT 0x800
/* TWO TABLES, ONE PER CALLER, because two different CRTs are in play:
 *
 *   - dice_py.dll (the embedded CPython 2.3.4) imports its libc from
 *     MSVCR71.dll, and CPython really uses the C locale predicates:
 *     `tok_get` scans a NAME with `while (isalnum(c) || c == '_')`, and
 *     `class X:` / `from a.b import c` only tokenize right when punctuation
 *     answers 0.  Measured with the legacy table below: the tokenizer read
 *     scripts\bf2\__init__.py byte for byte and then died with
 *     `SyntaxError: invalid syntax` on "class GameStatus:" (isalnum(':') was
 *     true, so the NAME was "GameStatus:"), and no sub-import ever ran.
 *
 *   - bfheroes.exe imports the same predicates from MSVCR90.dll, and the
 *     engine's own name scanner is `!isalnum(c) && c!='_' && c!='.' &&
 *     c!='/' && c!='\\'` (four sites: 0x484ff4, 0x657e91, 0x84a194, 0x85a4f7).
 *     Serving it real C-locale answers turned the dedicated boot into a
 *     Levels\Info\.desc loop (95k failed opens, the level-name string came out
 *     empty) where the legacy table booted through.  Whatever the engine was
 *     measured against, it is the table it got: do not "fix" what the engine
 *     is happy with while there is a whole boot depending on it.
 *
 * So the table is chosen by the DLL the import call came from. */
static const char *g_caller_dll = 0;
void win32_note_caller_dll(const char *d){ g_caller_dll = d; }
static int w32_ctype_strict(void){
    return g_caller_dll && !strncasecmp(g_caller_dll, "MSVCR71", 7);
}
static int w32_ctype_mask(int ch, int strict){
    if (ch < 0) return 0;
    if (ch >= 0x80) {                       /* the "extended" half: letters */
        return (ch == 0xA0 || ch == 0x85) ? W32_ISSPACE
             : (W32_ISALPHA|W32_ISALNUM|(strict ? W32_ISGRAPH|W32_ISPRINT : W32_ISPRINT));
    }
    if (ch == ' ')  return W32_ISSPACE|W32_ISBLANK|W32_ISPUNCT|(strict ? W32_ISPRINT : 0);
    if (ch == '\t') return W32_ISSPACE|W32_ISBLANK|W32_ISPUNCT|(strict ? W32_ISPRINT : 0);
    if (ch >= 0x09 && ch <= 0x0D) return W32_ISSPACE|W32_ISCNTRL;
    if (ch < 0x20)  return W32_ISCNTRL;
    if (ch == 0x7F) return W32_ISCNTRL;
    if (ch >= '0' && ch <= '9')
        return W32_ISDIGIT|W32_ISXDIGIT|W32_ISALNUM|(strict ? W32_ISGRAPH|W32_ISPRINT : W32_ISPRINT);
    if (ch >= 'a' && ch <= 'z'){
        int m = W32_ISLOWER|W32_ISALPHA|W32_ISALNUM|(strict ? W32_ISGRAPH|W32_ISPRINT : W32_ISPRINT);
        if (ch <= 'f') m |= W32_ISXDIGIT;
        return m;
    }
    if (ch >= 'A' && ch <= 'Z'){
        int m = W32_ISUPPER|W32_ISALPHA|W32_ISALNUM|(strict ? W32_ISGRAPH|W32_ISPRINT : W32_ISPRINT);
        if (ch <= 'F') m |= W32_ISXDIGIT;
        return m;
    }
    /* Punctuation.  The legacy table let ALNUM leak into every punctuation
     * mask (GRAPH was composed as ALNUM|PUNCT), which is what isalnum('.') ==
     * true.  CPython cannot work with that, so strict drops it. */
    return W32_ISPUNCT|(strict ? W32_ISGRAPH|W32_ISPRINT : (W32_ISALNUM|W32_ISGRAPH|W32_ISPRINT));
}
static int w32_ctype_bit(const char *n){
    /* n is one of isXXX / iswXXX / _isXXX_l / _iswXXX_l */
    if (!strncmp(n, "isw", 3)) n += 3;
    else if (!strncmp(n, "_isw", 4)) n += 4;
    else if (!strncmp(n, "is", 2)) n += 2;
    else if (!strncmp(n, "_is", 3)) n += 3;
    if (!strncmp(n, "upper", 5)) return W32_ISUPPER;
    if (!strncmp(n, "lower", 5)) return W32_ISLOWER;
    if (!strncmp(n, "digit", 5)) return W32_ISDIGIT;
    if (!strncmp(n, "space", 5)) return W32_ISSPACE;
    if (!strncmp(n, "punct", 5)) return W32_ISPUNCT;
    if (!strncmp(n, "cntrl", 5)) return W32_ISCNTRL;
    if (!strncmp(n, "blank", 5)) return W32_ISBLANK;
    if (!strncmp(n, "xdigit", 6)) return W32_ISXDIGIT;
    if (!strncmp(n, "alpha", 5)) return W32_ISALPHA;
    if (!strncmp(n, "alnum", 5)) return W32_ISALNUM;
    if (!strncmp(n, "graph", 5)) return W32_ISGRAPH;
    if (!strncmp(n, "print", 5)) return W32_ISPRINT;
    if (!strncmp(n, "ascii", 5)) return 1;          /* iswascii */
    return 0;
}
static int w32_is_ctype(const char *n){
    /* isXXX / iswXXX and the locale variants _isXXX_l / _iswXXX_l.  The
     * variant with a locale argument has TWO stack arguments, so it must not
     * be routed through the one-argument path. */
    if (!strcmp(n,"isalnum")||!strcmp(n,"isalpha")||!strcmp(n,"iscntrl")||
        !strcmp(n,"isdigit")||!strcmp(n,"isgraph")||!strcmp(n,"islower")||
        !strcmp(n,"isprint")||!strcmp(n,"ispunct")||!strcmp(n,"isspace")||
        !strcmp(n,"isupper")||!strcmp(n,"isxdigit")||
        !strcmp(n,"_isalnum_l")||!strcmp(n,"_isalpha_l")||!strcmp(n,"_iscntrl_l")||
        !strcmp(n,"_isdigit_l")||!strcmp(n,"_isgraph_l")||!strcmp(n,"_islower_l")||
        !strcmp(n,"_isprint_l")||!strcmp(n,"_ispunct_l")||!strcmp(n,"_isspace_l")||
        !strcmp(n,"_isupper_l")||!strcmp(n,"_isxdigit_l")) return 1;
    if (!strcmp(n,"iswalnum")||!strcmp(n,"iswalpha")||!strcmp(n,"iswascii")||
        !strcmp(n,"iswcntrl")||!strcmp(n,"iswdigit")||!strcmp(n,"iswgraph")||
        !strcmp(n,"iswlower")||!strcmp(n,"iswprint")||!strcmp(n,"iswpunct")||
        !strcmp(n,"iswspace")||!strcmp(n,"iswupper")||!strcmp(n,"iswxdigit")||
        !strcmp(n,"_iswalnum_l")||!strcmp(n,"_iswalpha_l")||!strcmp(n,"_iswcntrl_l")||
        !strcmp(n,"_iswdigit_l")||!strcmp(n,"_iswgraph_l")||!strcmp(n,"_iswlower_l")||
        !strcmp(n,"_iswprint_l")||!strcmp(n,"_iswpunct_l")||!strcmp(n,"_iswspace_l")||
        !strcmp(n,"_iswupper_l")||!strcmp(n,"_iswxdigit_l")) return 1;
    return 0;
}

/* MSVCR90 math.  The `_CI*` family (MSVC9's intrinsic math entries) takes its
 * argument ON the x87 stack and returns the result there too: the lifted code
 * does `FPUSH(x); call _CIlog; MRF32(local) = (float)ST(0); FPOP()`.  Returning
 * nothing (the import used to be UNIMPLEMENTED) left ST(0) == x, so
 * std::string/_Vector growth -- `1 << (int)(log2(n-1) + 1)` -- computed
 * 1<<22 for a 16-byte string and asked the heap for 64 MB per grow.  That is
 * the "32MB vector" and the arena exhaustion inside SwiffPlayer::LoadMovie.
 * floor/ceil/... are plain cdecl: the double arrives on the stack, the result
 * leaves in ST(0). */
static int math_call(CPU *c, const char *n, uint32_t *out){
    double a, b;
    if (!strcmp(n, "_CIlog")){ a = ST(0); FPOP(); FPUSH(log(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CIlog10")){ a = ST(0); FPOP(); FPUSH(log10(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CIexp")){ a = ST(0); FPOP(); FPUSH(exp(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CIsqrt")){ a = ST(0); FPOP(); FPUSH(sqrt(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CIsin")){ a = ST(0); FPOP(); FPUSH(sin(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CIcos")){ a = ST(0); FPOP(); FPUSH(cos(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CItan")){ a = ST(0); FPOP(); FPUSH(tan(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CIasin")){ a = ST(0); FPOP(); FPUSH(asin(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CIacos")){ a = ST(0); FPOP(); FPUSH(acos(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CIatan")){ a = ST(0); FPOP(); FPUSH(atan(a)); *out = 0; return 1; }
    if (!strcmp(n, "_CIpow")){ a = ST(1); b = ST(0); FPOP(); FPOP(); FPUSH(pow(a, b)); *out = 0; return 1; }
    if (!strcmp(n, "_CIatan2")){ a = ST(1); b = ST(0); FPOP(); FPOP(); FPUSH(atan2(a, b)); *out = 0; return 1; }
    if (!strcmp(n, "_CIfmod")){ a = ST(1); b = ST(0); FPOP(); FPOP(); FPUSH(fmod(a, b)); *out = 0; return 1; }
    /* cdecl: double on the guest stack, result in ST(0) */
    if (!strcmp(n, "floor")){ a = MRF64(c->esp); FPUSH(floor(a)); *out = 0; return 1; }
    if (!strcmp(n, "ceil")){ a = MRF64(c->esp); FPUSH(ceil(a)); *out = 0; return 1; }
    if (!strcmp(n, "fabs")){ a = MRF64(c->esp); FPUSH(fabs(a)); *out = 0; return 1; }
    if (!strcmp(n, "sqrt")){ a = MRF64(c->esp); FPUSH(sqrt(a)); *out = 0; return 1; }
    if (!strcmp(n, "log")){ a = MRF64(c->esp); FPUSH(log(a)); *out = 0; return 1; }
    if (!strcmp(n, "log10")){ a = MRF64(c->esp); FPUSH(log10(a)); *out = 0; return 1; }
    if (!strcmp(n, "exp")){ a = MRF64(c->esp); FPUSH(exp(a)); *out = 0; return 1; }
    if (!strcmp(n, "sin")){ a = MRF64(c->esp); FPUSH(sin(a)); *out = 0; return 1; }
    if (!strcmp(n, "cos")){ a = MRF64(c->esp); FPUSH(cos(a)); *out = 0; return 1; }
    if (!strcmp(n, "tan")){ a = MRF64(c->esp); FPUSH(tan(a)); *out = 0; return 1; }
    if (!strcmp(n, "atan")){ a = MRF64(c->esp); FPUSH(atan(a)); *out = 0; return 1; }
    if (!strcmp(n, "pow")){ a = MRF64(c->esp); b = MRF64(c->esp + 8u); FPUSH(pow(a, b)); *out = 0; return 1; }
    if (!strcmp(n, "atan2")){ a = MRF64(c->esp); b = MRF64(c->esp + 8u); FPUSH(atan2(a, b)); *out = 0; return 1; }
    if (!strcmp(n, "fmod")){ a = MRF64(c->esp); b = MRF64(c->esp + 8u); FPUSH(fmod(a, b)); *out = 0; return 1; }
    /* The two that write through a pointer, and the one that takes an int.
     * Both were UNIMPLEMENTED and both are on CPython's hot path:
     *   _Py_HashDouble()      starts with `modf(v, &intpart)`
     *   PyLong_FromDouble()   starts with `frexp(v, &expo)` and then asks
     *                         _PyLong_New((expo-1)/SHIFT + 1)
     * Leaving `expo` and `intpart` unwritten handed CPython an uninitialised
     * count: measured `[heap] BIG alloc 37453568` (i.e. _PyLong_New(18.7M)
     * digits) right after python\bf2\PlayerManager.py was opened, then
     * 251709556 -- the bump arena ran out and the import stopped dead. */
    if (!strcmp(n, "modf")){
        /* double modf(double x, double *iptr): x occupies esp+0..7, so the
         * output pointer is at esp+8 -- reading it as the second 4-byte word
         * (A(c,1) == esp+4, the HIGH half of the double) pointed the store at
         * garbage and `intpart` was never written. */
        double ip = 0.0, fp2 = modf(MRF64(c->esp), &ip);
        uint32_t pp = MR32(c->esp + 8u);
        if (pp && mem_is_committed(pp + 7u)){ mem_commit(pp, 8); memcpy(g_mem + pp, &ip, 8); }
        FPUSH(fp2); *out = 0; return 1; }
    if (!strcmp(n, "frexp")){
        int e = 0; double m = frexp(MRF64(c->esp), &e);
        uint32_t pp = MR32(c->esp + 8u);          /* same layout as modf */
        if (pp && mem_is_committed(pp + 3u)){ mem_commit(pp, 4); MR32(pp) = (uint32_t)e; }
        FPUSH(m); *out = 0; return 1; }
    if (!strcmp(n, "ldexp")){
        FPUSH(ldexp(MRF64(c->esp), (int)(int32_t)MR32(c->esp + 8u))); *out = 0; return 1; }
    if (!strcmp(n, "_hypot")){
        a = MRF64(c->esp); b = MRF64(c->esp + 8u); FPUSH(hypot(a, b)); *out = 0; return 1; }
    if (!strcmp(n, "atof")){
        FPUSH(atof(A(c,0) ? GS(A(c,0)) : "0")); *out = 0; return 1; }
    if (!strcmp(n, "strtod")){
        /* double strtod(const char *s, char **endptr): CPython's
         * PyOS_string_to_double/PyFloat_FromString read every number in the
         * game's python files through this. */
        const char *s = A(c,0) ? GS(A(c,0)) : "";
        char *end = 0; double d = strtod(s, &end);
        uint32_t pe = A(c,1);
        if (pe && mem_is_committed(pe + 3u)){
            mem_commit(pe, 4);
            MR32(pe) = (end && end != s) ? (uint32_t)(A(c,0) + (uint32_t)(end - s)) : 0u; }
        FPUSH(d); *out = 0; return 1; }
    return 0;
}
/* ---- one EVENT implementation for KERNEL32 and WS2_32 -------------------
 * WS2_32's event handles ARE Windows event objects: a program may create one
 * with WSACreateEvent and wait on it with WaitForMultipleObjects (or the
 * other way round).  bfh_winsock.c calls these, so a Magma-style net thread
 * built on CreateEventA + WSAWaitForMultipleEvents is served by the same
 * table and the same wait loop. */
uint32_t win32_ev_new(int manual, int initial){
    uint32_t h = obj_new(OB_EVENT); Obj *o = obj_get(h);
    if (o){ o->manual = manual; o->signaled = initial; }
    return h;
}
int win32_ev_is(uint32_t h){
    Obj *o = obj_get(h);
    return o && o->kind == OB_EVENT;
}
int win32_ev_set(CPU *c, uint32_t h){
    Obj *o = obj_get(h);
    if (h >= H_BASE && h < H_BASE + 64){
        g_wstat[h - H_BASE].sets++;
        g_wstat[h - H_BASE].setter_tid =
            (c && c->fs_base && mem_is_committed(c->fs_base + 0x24u))
            ? MR32(c->fs_base + 0x24u) : 0u; }
    if (!o || o->kind != OB_EVENT) return 0;
    pthread_mutex_lock(&o->mtx); o->signaled = 1;
    pthread_cond_broadcast(&o->cv); pthread_mutex_unlock(&o->mtx);
    return 1;
}
int win32_ev_reset(uint32_t h){
    Obj *o = obj_get(h);
    if (!o || o->kind != OB_EVENT) return 0;
    pthread_mutex_lock(&o->mtx); o->signaled = 0; pthread_mutex_unlock(&o->mtx);
    return 1;
}
int win32_ev_close(uint32_t h){
    if (!win32_ev_is(h)) return 0;
    obj_close(h);
    return 1;
}
/* WaitForMultipleObjects / WSAWaitForMultipleEvents: the index of the first
 * signaled object (any kind: event, mutex, thread, semaphore), or 0x102
 * (WAIT_TIMEOUT = WSA_WAIT_TIMEOUT) when the bounded poll below ran out.  The
 * handles are looked up BEFORE the guest lock is given away (obj_reclaim), so
 * one wait implementation serves both DLLs. */
uint32_t win32_obj_wait_multi(CPU *c, uint32_t cnt, uint32_t parr, int waitall, uint32_t ms){
    (void)waitall;
    ts_set(TS_WAITM, cnt && parr && mem_is_committed(parr + 3) ? MR32(parr) : 0u);
    for (uint32_t i = 0; i < cnt && i < 64; i++) obj_get(MR32(parr + 4u * i));
    guest_yield_begin();
    uint32_t got = 0x102u;
    for (int spin = 0; spin < 200; spin++){
        for (uint32_t i = 0; i < cnt && i < 64; i++){
            Obj *o = obj_get(MR32(parr + 4u * i));
            if (o){
                pthread_mutex_lock(&o->mtx);
                int sig = o->signaled;
                if (sig && !o->manual) o->signaled = 0;
                pthread_mutex_unlock(&o->mtx);
                if (sig){ got = i; break; } }
        }
        if (got != 0x102u || ms == 0) break;
        struct timespec ts = { 0, 1000000L }; nanosleep(&ts, 0);
    }
    guest_yield_end();
    return got;
}

/* --- F5 (R35): helpers for the last one-shot UNIMPLEMENTED imports --------
 * Everything here was measured with W32LOG=1 on the F4 build: 23 distinct
 * imports still fell through to the generic stub, and NONE of them is on the
 * frame path (Present / DrawPrimitive / SetTexture) - the frame path has no
 * UNIMPLEMENTED call left.  The ones answered below are init,
 * window-decoration, CRT and renderer one-shots.  They are answered because
 * the generic answer is 0, and 0 is a plausible-looking lie for most of them
 * (FALSE "no memory", "no focus", "empty region"), and because a 0 from a
 * BOOL silently converts a failure into a success. */

/* VK_* -> DIK: this runtime's key state (keyboard.c) is indexed by DIK. */
static unsigned f5_vk_to_dik(unsigned vk){
    if (vk >= 'A' && vk <= 'Z'){
        static const unsigned char a2d[26] = {
            0x1E,0x30,0x2E,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,
            0x31,0x18,0x19,0x10,0x13,0x1F,0x14,0x16,0x2F,0x11,0x2D,0x15,0x2C };
        return a2d[vk - 'A']; }
    if (vk >= '0' && vk <= '9'){
        static const unsigned char n2d[10] = {0x0B,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A};
        return n2d[vk - '0']; }
    switch (vk){
    case 0x08: return 0x0E;  case 0x09: return 0x0F;  case 0x0D: return 0x1C;
    case 0x10: return 0x2A;  case 0x11: return 0x1D;  case 0x12: return 0x38;
    case 0x13: return 0x45;  case 0x14: return 0x3A;  case 0x1B: return 0x01;
    case 0x20: return 0x39;  case 0x21: return 0xC9;  case 0x22: return 0xD1;
    case 0x23: return 0xCF;  case 0x24: return 0xC7;  case 0x25: return 0xCB;
    case 0x26: return 0xC8;  case 0x27: return 0xCD;  case 0x28: return 0xD0;
    case 0x2D: return 0xD2;  case 0x2E: return 0xD3;
    default:   return 0; }
}
/* StringFromGUID2: "{XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}" = 38 chars + NUL. */
static int f5_guid_str(uint32_t g, uint32_t buf, int cch)
{
    char s[40];
    if (!g || !buf || cch < 39 || !mem_is_committed(g + 15u)) return 0;
    if (!mem_is_committed(buf + 2u*38u)) return 0;
    snprintf(s, sizeof s, "{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}",
             MR32(g), MR16(g+4u), MR16(g+6u), MR8(g+8u), MR8(g+9u),
             MR8(g+10u), MR8(g+11u), MR8(g+12u), MR8(g+13u), MR8(g+14u), MR8(g+15u));
    for (int i = 0; i < 39; i++) MR16(buf + 2u*(uint32_t)i) = (uint16_t)(unsigned char)s[i];
    return 39;
}
static void f5_put(uint32_t dst, uint32_t cap, const char *src, size_t n)
{
    if (!dst || !cap) return;                       /* NULL buffer: write nothing */
    if (n > cap - 1u) n = cap - 1u;
    if (!mem_is_committed(dst + (uint32_t)n)) return;
    memcpy(g_mem + dst, src, n); MR8(dst + (uint32_t)n) = 0;
}
/* _splitpath(path, drive, dir, fname, ext) -- MSVC semantics, __cdecl. */
static void f5_splitpath(uint32_t path, uint32_t drv, uint32_t dir,
                         uint32_t fn, uint32_t ext)
{
    char p[1024], root[8] = "", d[1024] = "", f[1024] = "", e[1024] = "";
    size_t n = 0, i = 0, last = 0, dot = 0;
    if (!path || !mem_is_committed(path)) { f5_put(drv, 260, "", 0); return; }
    while (n < sizeof p - 1u && mem_is_committed(path + (uint32_t)n) && MR8(path + n)) {
        p[n] = (char)MR8(path + n); n++; }
    p[n] = 0;
    for (i = 0; i < n; i++) if (p[i] == '/' || p[i] == '\\') last = i + 1;
    if (n >= 2 && p[1] == ':'){ root[0] = p[0]; root[1] = ':'; root[2] = 0; }
    memcpy(d, p, last); d[last] = 0;
    for (i = last; i < n; i++) if (p[i] == '.') dot = i;
    if (dot > last){ memcpy(f, p + last, dot - last); f[dot - last] = 0;
                     snprintf(e, sizeof e, "%s", p + dot); }
    else            snprintf(f, sizeof f, "%s", p + last);
    f5_put(drv, 260, root, strlen(root));
    f5_put(dir, 260, d, strlen(d));
    f5_put(fn, 260, f, strlen(f));
    f5_put(ext, 260, e, strlen(e));
}
/* NOF5=<letters>: skip the F5 answers of those groups (A renderer, B window/GDI,
 * C input, D CRT/init).
 *
 * Group B (GlobalAlloc/GlobalLock + GDI handles + SetWindowRgn) was OFF by
 * default until card t_78954595: answering it makes the MFC decoration path
 * walk on into ole32!CreateStreamOnHGlobal and the GDI+ decoder (0x6622e5 /
 * 0x8b0e9c), which were NOT implemented -- the path then wrote through the
 * NULLs the stub returned and corrupted its own frame (/GS 0xC0000409 at
 * 0x86543f, R35_EVIDENCIA.md).  That whole chain is implemented now (real
 * HGLOBALs, a stream object, GdipCreateBitmapFromStream/GdipDrawImageRectI),
 * so B is ON by default and `NOF5=B` restores the pre-F5 behaviour for a
 * bisect. */
int f5_group_off(const char *grp)
{
    static const char *e; static int read;
    if (!read){ read = 1; e = getenv("NOF5"); }
    if (!e) e = "";
    if (strstr(e, "all")) return 1;
    return strchr(e, grp[0]) != 0;
}

extern int kbd_key_down(unsigned dik);              /* keyboard.c */
int bfh_mouse_button(void);                         /* bfh_input.c */
static int g_inplog_n = 0;

/* TXTT=1: every text the movie lays out (card t_05fd9e83).
 *
 * SwiffPlayer widens the ANSI string of each text field with mbstowcs at
 * 0x70583364 and then builds the per-glyph std::wstring; the labels it renders
 * itself come out of the MSVCR90 sprintf family (_vsnprintf/_snprintf/sprintf,
 * see the note at the printf branch below).  Both are here, so a switch that
 * dumps them names what the Flash UI is actually about to display -- the front
 * end's dialog text included.  The call site (c->eip) is the return address
 * inside the caller, so a dialog's text carries the address that set it. */
static void txt_dbg(uint32_t site, uint32_t sp, const char *tag){
    static int on = -1;
    if (on < 0){ const char *e = getenv("TXTT"); on = (e && *e && *e != '0') ? 1 : 0; }
    if (!on || !sp || !mem_is_committed(sp)) return;
    char t[200]; uint32_t k = 0;
    for (; k + 1 < sizeof t && mem_is_committed(sp + k); k++){
        unsigned char ch = MR8(sp + k);
        if (!ch) break;
        t[k] = (ch >= 0x20 && ch < 0x7f) ? (char)ch : '.';
    }
    t[k] = 0;
    if (!k) return;
    fprintf(stderr, "  [txt] %-10s site=0x%08x len=%u \"%s\"\n", tag, site, k, t);
}

/* ===================================================================== */
/* card t_78954595 - fechar a CLASSE, nao um simbolo por rodada           */
/*                                                                       */
/* Aqui estao os imports que ainda caiam no stub generico.  Cada um tem   */
/* semantica REAL; o 0 do stub era mentira (S_OK, BOOL TRUE, "tem match") */
/* ou NULL (HGLOBAL, imagem, regex).  Os call sites e os literais citados */
/* abaixo foram lidos dos binarios do jogo, nao deduzidos.                */
/* ===================================================================== */

/* ---- PCRegExp.dll: PME = o wrapper da dice em volta do PCRE real -------
 * Medido no PCRegExp.dll do jogo (40 exports): PME guarda o real_pcre* em
 * +0, options em +4, o extra (study) em +8, o numero de pares do ultimo
 * match em +0xc, um vetor em +0x10..+0x1c e a string do padrao em +0x20
 * (`??1PME@@QAE@XZ` libera +0 e destroi +0x10/+0x20).  `?match@PME` chama
 * pcre_exec(code, extra, subject, len, startoffset, 0, ovector, 3*(n+1)) e
 * devolve max(pcre_exec,0): NAO-ZERO = casou.  O stub devolvia 0 = "nao
 * casou", e o renderer usa exatamente isso para parsear os proprios shaders:
 *   PME("^#include\\s+\"(.*.d?fx)\".*", "mg")
 *   PME("^const\\s+(?:(?:bool)|(?:int)|(?:dword))\\s+([a-zA-Z0-9_]+)\\s+:\\s+LITERAL.*", "mg")
 *   PME("^//#define\\s+([a-zA-Z0-9_]+)\\s+([a-zA-Z0-9_]+).*", "mg")
 * (literais em RendDX9.dll 0x102ecaac/0x102ecad0/0x102ecb20; ctor chamado em
 * 0x10067854, match em 0x10066378, operator[] em 0x100663ad).  Por isso a
 * implementacao usa PCRE2 de verdade -- a sintaxe do PME E' PCRE. */
#define PME_SLOTS 32
typedef struct {
    uint32_t self;                 /* `this` do guest */
    pcre2_code *re;
    pcre2_match_data *md;
    uint32_t ovec_at;              /* guest: array de pair<int,int> do ultimo match */
    uint32_t rc;                   /* pares do ultimo match (0 = nao casou) */
    uint32_t subj, nsubj;          /* texto/len do subject do ultimo match */
    uint32_t subjobj;              /* &std::string do subject (deteccao de troca) */
    uint32_t cont;                 /* +0x44 do PME real: fim do ultimo match */
    uint32_t options;
    int global, valid, used;
} PmeSlot;
static PmeSlot g_pme[PME_SLOTS];

static PmeSlot *pme_find(uint32_t self){
    for (unsigned i = 0; i < PME_SLOTS; i++)
        if (g_pme[i].used && g_pme[i].self == self) return &g_pme[i];
    return 0;
}
static PmeSlot *pme_new(uint32_t self){
    PmeSlot *p = pme_find(self);
    if (p) return p;
    for (unsigned i = 0; i < PME_SLOTS; i++)
        if (!g_pme[i].used){
            p = &g_pme[i];
            memset(p, 0, sizeof *p);
            p->self = self; p->used = 1;
            p->ovec_at = 0x0F480000u + (uint32_t)i * 0x200u;
            mem_commit(p->ovec_at, 0x200);
            memset(g_mem + p->ovec_at, 0, 0x200);
            return p;
        }
    return 0;
}
static void pme_drop(PmeSlot *p){
    if (!p) return;
    if (p->md) pcre2_match_data_free(p->md);
    if (p->re) pcre2_code_free(p->re);
    memset(p, 0, sizeof *p);
}
/* std::string<char> do MSVC9 (mesmo layout que msvcp_str.c le/escreve:
 * _Bx@+4, _Mysize@+0x14, _Myres@+0x18) */
static uint32_t wx_sstr(uint32_t s, char *out, uint32_t cap){
    if (cap) out[0] = 0;
    if (!s || !cap || !mem_is_committed(s + 27u)) return 0;
    uint32_t sz = MR32(s + 20u), res = MR32(s + 24u), p = MR32(s + 4u);
    uint32_t d = (res >= 16u) ? p : s + 4u;
    if (!d || sz > cap - 1u) sz = cap - 1u;
    if (!mem_is_committed(d)){ out[0] = 0; return 0; }
    uint32_t i = 0;
    for (; i < sz && mem_is_committed(d + i); i++) out[i] = (char)MR8(d + i);
    out[i] = 0;
    return i;
}
static void pme_compile(PmeSlot *p, const char *pat, const char *mods){
    uint32_t opt = 0;
    for (const char *m = mods ? mods : ""; *m; m++)
        switch (*m){
        case 'i': opt |= PCRE2_CASELESS; break;
        case 'm': opt |= PCRE2_MULTILINE; break;
        case 's': opt |= PCRE2_DOTALL; break;
        case 'x': opt |= PCRE2_EXTENDED; break;
        case 'U': opt |= PCRE2_UNGREEDY; break;
        case 'A': opt |= PCRE2_ANCHORED; break;
        case 'D': opt |= PCRE2_DOLLAR_ENDONLY; break;
        case 'g': p->global = 1; break;
        default: break; }
    p->options = opt;
    { int err = 0; PCRE2_SIZE eoff = 0;
      p->re = pcre2_compile((PCRE2_SPTR)pat, PCRE2_ZERO_TERMINATED, opt, &err, &eoff, NULL);
      if (p->re){
          p->md = pcre2_match_data_create_from_pattern(p->re, NULL);
          p->valid = p->md != NULL;
      } else {
          static int said;
          PCRE2_UCHAR buf[160];
          p->valid = 0;
          pcre2_get_error_message(err, buf, sizeof buf);
          if (said++ < 16)
              fprintf(stderr, "[pme] compile falhou em %u de \"%.90s\": %s\n",
                      (unsigned)eoff, pat ? pat : "(null)", (const char*)buf);
      } }
}
static uint32_t pme_call(CPU *c, const char *n){
    uint32_t self = c->ecx;
    PmeSlot *p = pme_find(self);
    if (!strncmp(n, "??1PME@", 7)){ pme_drop(p); return 0; }
    if (!strncmp(n, "??0PME@", 7)){
        char pat[2048], mods[64];
        pat[0] = mods[0] = 0;
        if (p) pme_drop(p);
        p = pme_new(self);
        if (!p) return 0;
        if (strstr(n, "@PBDABV") || strstr(n, "@PBDI")){
            /* (const char* pattern, string const& mods) / (const char*, uint) */
            uint32_t s = A(c, 0), i = 0;
            if (s && mem_is_committed(s))
                for (; i + 1u < sizeof pat && mem_is_committed(s + i) && MR8(s + i); i++)
                    pat[i] = (char)MR8(s + i);
            pat[i] = 0;
            if (strstr(n, "@PBDI")) p->options = A(c, 1);   /* bits PCRE crus */
            else wx_sstr(A(c, 1), mods, sizeof mods);
        } else {
            /* (string const& pattern, string const& mods) */
            wx_sstr(A(c, 0), pat, sizeof pat);
            wx_sstr(A(c, 1), mods, sizeof mods);
        }
        pme_compile(p, pat, mods);
        { static int on = -1;
          if (on < 0) on = getenv("PMEDBG") ? 1 : 0;
          if (on) fprintf(stderr, "[pme] ctor self=%08x mods=\"%s\" valid=%d pat=\"%.90s\"\n",
                          self, mods, p->valid, pat); }
        return self;
    }
    if (!p) return 0;                      /* objeto desconhecido: nada a fazer */
    if (!strncmp(n, "?match@PME", 10)){
        uint32_t sp = A(c, 0), off = A(c, 1);
        p->rc = 0; p->subj = p->nsubj = 0;
        if (!p->valid || !sp || !mem_is_committed(sp + 27u)) return 0;
        { uint32_t sz = MR32(sp + 20u), res = MR32(sp + 24u), bp = MR32(sp + 4u);
          uint32_t d = (res >= 16u) ? bp : sp + 4u;
          if (!d || !sz || !mem_is_committed(d + sz - 1u)) return 0;
          /* O PME real continua de onde parou quando o modificador 'g' foi
           * usado: DeterminePcreOptions poe [this+0x40]=1 no 'g'
           * (PCRegExp.dll 0x100092ef) e match() faz startoffset =
           * offset + [this+0x44], com [0x44] = fim do ultimo match -- e zera
           * [0x44] quando o OBJETO std::string do subject muda.  Sem isso o
           * laco de parse de shader do RendDX9 nunca termina (medido: 1,9 M
           * chamadas de match em 150 s). */
          if (p->subjobj != sp){ p->cont = 0; p->subjobj = sp; }
          if (p->global){
              uint32_t st = off + p->cont;
              if (st > sz) st = sz;
              off = st;
          }
          if (off > sz) off = sz;
          { int rc = pcre2_match(p->re, (PCRE2_SPTR)(g_mem + d), sz, off, 0, p->md, NULL);
            if (rc < 0) return 0;                       /* PCRE2_ERROR_NOMATCH */
            { PCRE2_SIZE *ov = pcre2_get_ovector_pointer(p->md);
              uint32_t np = (uint32_t)pcre2_get_ovector_count(p->md);
              if (np > 32u) np = 32u;
              for (uint32_t i = 0; i < np; i++){
                  MR32(p->ovec_at + 8u*i)     = (ov[2u*i]     == PCRE2_UNSET) ? 0xFFFFFFFFu : (uint32_t)ov[2u*i];
                  MR32(p->ovec_at + 8u*i + 4u) = (ov[2u*i + 1u] == PCRE2_UNSET) ? 0xFFFFFFFFu : (uint32_t)ov[2u*i + 1u];
              } }
            p->rc = (rc == 0) ? 1u : (uint32_t)rc;
            p->subj = d; p->nsubj = sz;
            p->cont = (rc > 0)
                      ? (uint32_t)pcre2_get_ovector_pointer(p->md)[1]
                      : 0u;
            { static int on = -1;
              if (on < 0) on = getenv("PMEDBG") ? 1 : 0;
              if (on){ char t[120]; uint32_t k = 0;
                  for (; k + 1u < sizeof t && d + k < d + sz && MR8(d + k) && k < 100u; k++)
                      t[k] = (MR8(d + k) >= 32u && MR8(d + k) < 127u) ? (char)MR8(d + k) : '.';
                  t[k] = 0;
                  fprintf(stderr, "[pme] match self=%08x off=%u rc=%d subj=\"%s\"\n",
                          self, off, rc, t); } }
            return p->rc; } } }
    if (!strncmp(n, "??APME@", 7)){
        /* std::string PME::operator[](int): o grupo `idx` do ultimo match,
         * escrito no buffer de retorno do caller (sret) -- pela mesma tabela
         * de ovector que `?getMarkers` entrega. */
        uint32_t ret = A(c, 0), idx = A(c, 1);
        const char *txt = ""; uint32_t len = 0;
        if (p->rc && p->md && p->subj && idx < 32u){
            PCRE2_SIZE *ov = pcre2_get_ovector_pointer(p->md);
            uint32_t np = (uint32_t)pcre2_get_ovector_count(p->md);
            if (idx < np){
                PCRE2_SIZE a = ov[2u*idx], b = ov[2u*idx + 1u];
                if (a != PCRE2_UNSET && b != PCRE2_UNSET && b >= a && b <= p->nsubj){
                    txt = (const char*)(g_mem + p->subj + a); len = (uint32_t)(b - a); }
            } }
        { extern void msvcp_str_build(uint32_t, const void*, uint32_t);
          msvcp_str_build(ret, txt, len); }
        c->eax = ret;
        return ret;
    }
    if (!strncmp(n, "?reset@PME", 10)){ p->rc = 0; p->subj = p->nsubj = 0; p->cont = 0; p->subjobj = 0;
        if (p->ovec_at) memset(g_mem + p->ovec_at, 0, 0x200); return 0; }
    if (!strncmp(n, "?getMarkers@PME", 15)){
        uint32_t idx = A(c, 0);
        if (!p->ovec_at || idx > 31u) idx = 0;
        return p->ovec_at + idx * 8u; }
    if (!strncmp(n, "?IsValid@PME", 12)) return p->valid ? 1u : 0u;
    if (!strncmp(n, "?NumBackRefs@PME", 16)){
        uint32_t cc = 0;
        if (p->re && pcre2_pattern_info(p->re, PCRE2_INFO_CAPTURECOUNT, &cc) == 0) return cc;
        return 0; }
    if (!strncmp(n, "?options@PME", 12)){
        if (strstr(n, "QAEX")) { p->options = A(c, 0); return 0; }   /* setter */
        return p->options; }                                        /* getter */
    return 0;
}

/* ---- KERNEL32 GlobalAlloc/GlobalLock: HGLOBAL de verdade --------------
 * O call site (exe 0x6622ac) pede GMEM_MOVEABLE|GMEM_ZEROINIT (0x42), guarda
 * o HANDLE em [esi+0x2c], chama GlobalLock para escrever a imagem dentro e
 * depois passa o HANDLE (nao o ponteiro) para GlobalUnlock e para
 * CreateStreamOnHGlobal.  Devolver 0 era a fabrica de NULL; devolver o
 * ponteiro como "handle" tambem estaria errado (GlobalLock(handle) tem de
 * resolver para o dado).  Entao: tabela handle -> bloco, GMEM_FIXED devolve
 * o proprio ponteiro (como o Windows) e continua registrado para Size/Free. */
#define GH_MAX 64
typedef struct { uint32_t h, data, size; int moveable, used; } GhEnt;
static GhEnt g_gh[GH_MAX];
static uint32_t g_gh_next = 0x00D40000u;
static GhEnt *gh_find(uint32_t h){
    for (int i = 0; i < GH_MAX; i++)
        if (g_gh[i].used && g_gh[i].h == h) return &g_gh[i];
    return 0;
}
static GhEnt *gh_slot(void){
    for (int i = 0; i < GH_MAX; i++) if (!g_gh[i].used) return &g_gh[i];
    return 0;
}
/* ---- ole32 CreateStreamOnHGlobal: o stream que o GDI+ decodifica ------ */
#define ST_MAX 16
static struct { uint32_t obj, hglobal; int used; } g_strm[ST_MAX];
static uint32_t strm_new(uint32_t obj, uint32_t hg){
    for (int i = 0; i < ST_MAX; i++)
        if (!g_strm[i].used){ g_strm[i].obj = obj; g_strm[i].hglobal = hg; g_strm[i].used = 1; return obj; }
    return obj;
}
static uint32_t strm_hg(uint32_t obj){
    for (int i = 0; i < ST_MAX; i++)
        if (g_strm[i].used && g_strm[i].obj == obj) return g_strm[i].hglobal;
    return 0;
}
/* ---- GDI+ ------------------------------------------------------------
 * GpStatus: 0 = Ok (o card pedia "retorno != 0", mas em GDI+ 0 E' sucesso;
 * devolver != 0 seria reportar erro).  Os objetos que o app guarda sao
 * opacos: ele so os devolve para as outras Gdip*, entao um bloco do nosso
 * heap com magic basta e e' um ponteiro REAL (nao 0, que era o crash). */
#define GP_MAX 48
typedef struct { uint32_t ptr, w, h; int kind, used; } GpObj;   /* 1=graphics 2=image */
static GpObj g_gp[GP_MAX];
#define GP_MAGIC_G 0x47506772u
#define GP_MAGIC_I 0x4750696Du
static GpObj *gp_new(int kind, uint32_t w, uint32_t h){
    extern uint32_t gheap_alloc(int,uint32_t,int);
    for (int i = 0; i < GP_MAX; i++)
        if (!g_gp[i].used){
            uint32_t p = gheap_alloc(1, 16u, 1);
            if (!p) return 0;
            MR32(p) = (kind == 2) ? GP_MAGIC_I : GP_MAGIC_G;
            MR32(p + 4u) = 0; MR32(p + 8u) = 0; MR32(p + 12u) = 0;
            g_gp[i].ptr = p; g_gp[i].w = w; g_gp[i].h = h;
            g_gp[i].kind = kind; g_gp[i].used = 1;
            return &g_gp[i];
        }
    return 0;
}
static GpObj *gp_find(uint32_t p){
    for (int i = 0; i < GP_MAX; i++)
        if (g_gp[i].used && g_gp[i].ptr == p) return &g_gp[i];
    return 0;
}
/* dimensoes reais do buffer que o app copiou para o HGLOBAL (PNG/DDS/BMP/
 * JPEG); 0x0 quando o formato nao e' reconhecido -- e ai o log diz o magic. */
static void gp_dims(const uint8_t *b, uint32_t n, uint32_t *w, uint32_t *h){
    *w = *h = 0;
    if (n >= 24u && b[0] == 0x89u && b[1] == 'P' && b[2] == 'N' && b[3] == 'G'){
        *w = ((uint32_t)b[16] << 24) | ((uint32_t)b[17] << 16) | ((uint32_t)b[18] << 8) | b[19];
        *h = ((uint32_t)b[20] << 24) | ((uint32_t)b[21] << 16) | ((uint32_t)b[22] << 8) | b[23];
        return; }
    if (n >= 20u && b[0] == 'D' && b[1] == 'D' && b[2] == 'S' && b[3] == ' '){
        *h = (uint32_t)b[12] | ((uint32_t)b[13] << 8) | ((uint32_t)b[14] << 16) | ((uint32_t)b[15] << 24);
        *w = (uint32_t)b[16] | ((uint32_t)b[17] << 8) | ((uint32_t)b[18] << 16) | ((uint32_t)b[19] << 24);
        return; }
    if (n >= 26u && b[0] == 'B' && b[1] == 'M'){
        *w = (uint32_t)b[18] | ((uint32_t)b[19] << 8) | ((uint32_t)b[20] << 16) | ((uint32_t)b[21] << 24);
        *h = (uint32_t)b[22] | ((uint32_t)b[23] << 8) | ((uint32_t)b[24] << 16) | ((uint32_t)b[25] << 24);
        return; }
    if (n >= 4u && b[0] == 0xFFu && b[1] == 0xD8u){          /* JPEG: achar o SOF */
        uint32_t i = 2u;
        while (i + 9u < n){
            if (b[i] != 0xFFu){ i++; continue; }
            { uint8_t mk = b[i + 1u];
              if (mk >= 0xC0u && mk <= 0xCFu && mk != 0xC4u && mk != 0xC8u && mk != 0xCCu){
                  *h = ((uint32_t)b[i + 5u] << 8) | b[i + 6u];
                  *w = ((uint32_t)b[i + 7u] << 8) | b[i + 8u];
                  return; }
              if (mk == 0xD8u || mk == 0xD9u || (mk >= 0xD0u && mk <= 0xD7u)){ i += 2u; continue; }
              { uint32_t len = ((uint32_t)b[i + 2u] << 8) | b[i + 3u];
                i += 2u + (len >= 2u ? len : 2u); } } }
    }
}

int win32_ext_call(CPU *c, const char *n, uint32_t *out){
    if (math_call(c, n, out)) return 1;
    uint32_t r = 0;
    /* --- MSVCR*!getenv: the embedded CPython 2.3.4's getpath.c -----------
     * dice_py.dll reads the environment through MSVCR71!getenv.  It was
     * UNIMPLEMENTED, so Py_GetPath always fell back to the DLL's compiled-in
     * default and the mod's own path could never be injected; with it answered
     * PYTHONPATH/PYTHONVERBOSE become usable levers on the game's interpreter.
     * Only PYTHON* names are answered: the game's own getenv calls keep seeing
     * an empty environment, exactly as before. */
    if (!strcmp(n,"getenv")){
        const char *k = (A(c,0) && mem_is_committed(A(c,0))) ? (const char*)(g_mem + A(c,0)) : "";
        static const char *allow[] = { "PYTHONPATH", "PYTHONVERBOSE", "PYTHONHOME",
            "PYTHONNOUSERSITE", "PYTHONDONTWRITEBYTECODE", "PYTHONWARNINGS", "PYTHONDEBUG", 0 };
        const char *v = 0;
        for (int i = 0; allow[i]; i++) if (!strcmp(k, allow[i])){ v = getenv(k); break; }
        { static int ed = -1; if (ed < 0) ed = getenv("ENVDBG") ? 1 : 0;
          if (ed) fprintf(stderr, "[env] getenv(\"%s\") -> %s\n", k, v ? v : "(null)"); }
        if (v){
            static unsigned slot;
            uint32_t b = 0x0F0E0000u + (slot++ & 3u) * 0x400u;   /* free scratch page */
            size_t l = strlen(v); if (l > 0x3FFu) l = 0x3FFu;
            mem_commit(b, (uint32_t)l + 1u);
            memcpy(g_mem + b, v, l); g_mem[b + l] = 0;
            r = b;
        } }
    else if (!strcmp(n,"RegOpenKeyA")){ uint32_t p=A(c,2); if(p) MR32(p)=obj_new(OB_KEY); r=ERROR_SUCCESS; }
    else if (!strcmp(n,"RegOpenKeyExA")){
        if (getenv("REGLOG")){ uint32_t sp=A(c,1);
            fprintf(stderr,"  [registry] OpenKeyEx(\"%s\")\n",
                    (sp && mem_is_committed(sp)) ? (const char*)(g_mem+sp) : "(null)"); }
        uint32_t p=A(c,4); if(p) MR32(p)=obj_new(OB_KEY); r=ERROR_SUCCESS; }
    else if (!strcmp(n,"RegCreateKeyA")){ uint32_t p=A(c,2); if(p) MR32(p)=obj_new(OB_KEY); r=ERROR_SUCCESS; }
    else if (!strcmp(n,"RegCreateKeyExA")){ uint32_t p=A(c,7); if(p) MR32(p)=obj_new(OB_KEY); r=ERROR_SUCCESS; }
    else if (!strcmp(n,"RegQueryValueExA")){
        /* An empty registry sends the game down the "first install" path
         * on EVERY START (NotFirstTime is not found) and without install
         * information the front-end flow does not proceed.  We return a
         * plausible installed-game profile. */
        uint32_t nameptr=A(c,1), ptype=A(c,3), pdata=A(c,4), pcb=A(c,5);
        const char *vn = (nameptr && mem_is_committed(nameptr))
                         ? (const char*)(g_mem+nameptr) : "";
        if (getenv("REGLOG"))
            fprintf(stderr,"  [registry] QueryValue(\"%s\")\n", vn);

        const char *sval = 0; uint32_t dval = 0; int have_d = 0;
        const char *language_registry(void);
        /* look at the STORED value first; the language is always the setting's */
        { int ri = strcasecmp(vn, "Language") ? reg_find(vn) : -1;
          if (ri >= 0){
              if (g_reg[ri].is_str) sval = g_reg[ri].sv;
              else { dval = g_reg[ri].dw; have_d = 1; }
          } }
        if (sval || have_d) { /* the stored value will be used */ }
        /* v12na: the registry is now persistent (reg_save), and the game
         * writes NotFirstTime itself on its first start.  A fake
         * NotFirstTime=1 meant the first-start "system check" (0x5CED60 ->
         * 0x5CEC90: CPU MHz + GPU score -> g_PerformanceLevel, default
         * graphics settings) NEVER ran; result: all effects off, 640x480.
         * NFSU2_FAKE_NOTFIRSTTIME=1 is the old behaviour. */
        else if (!strcasecmp(vn,"NotFirstTime") && getenv("NFSU2_FAKE_NOTFIRSTTIME")){ dval=1; have_d=1; }
        /* Always present on Windows.  Without it RealCore (0x6F625D)
         * measures the CPU speed by busy-waiting on QPC (0x6F5F14: 5 x 200 ms
         * in the same frame); since the virtual clock advances at most
         * ~250 ms within a frame, it spun forever on the movie path.  Same
         * speed as rdtsc. */
        else if (!strcasecmp(vn,"~MHz")){
            const char *e = getenv("NFSU2_TSC_MHZ"); dval = e && *e ? (uint32_t)strtoul(e,0,0) : 3000u; have_d=1; }
        else if (!strcasecmp(vn,"Language"))      sval=language_registry();   /* runtime/language.c */
        else if (!strcasecmp(vn,"Install Dir"))   sval="C:\\NFSU2";
        else if (!strcasecmp(vn,"CD Drive"))      sval="C:\\NFSU2";
        else if (!strcasecmp(vn,"StreamingInstall")){ dval=0; have_d=1; }
        else if (!strcasecmp(vn,"VERSION"))       sval="1.2.0.0";
        else if (!strcasecmp(vn,"SIZE")){ dval=0; have_d=1; }

        if (sval){
            uint32_t need = (uint32_t)strlen(sval) + 1u;
            if (ptype){ mem_commit(ptype,4); MR32(ptype)=1u; }      /* REG_SZ */
            if (!pdata){ if(pcb){ mem_commit(pcb,4); MR32(pcb)=need; } r=ERROR_SUCCESS; }
            else {
                uint32_t cap = pcb ? MR32(pcb) : need;
                if (cap < need){ if(pcb) MR32(pcb)=need; r=234u; } /* ERROR_MORE_DATA */
                else { mem_commit(pdata,need); memcpy(g_mem+pdata, sval, need);
                       if(pcb) MR32(pcb)=need; r=ERROR_SUCCESS; }
            }
        } else if (have_d){
            if (ptype){ mem_commit(ptype,4); MR32(ptype)=4u; }      /* REG_DWORD */
            if (!pdata){ if(pcb){ mem_commit(pcb,4); MR32(pcb)=4u; } r=ERROR_SUCCESS; }
            else {
                uint32_t cap = pcb ? MR32(pcb) : 4u;
                if (cap < 4u){ if(pcb) MR32(pcb)=4u; r=234u; }
                else { mem_commit(pdata,4); MR32(pdata)=dval;
                       if(pcb) MR32(pcb)=4u; r=ERROR_SUCCESS; }
            }
        } else {
            if(pcb){ mem_commit(pcb,4); MR32(pcb)=0; }
            r=ERROR_FILE_NOT_FOUND;
        }
    }
    else if (!strcmp(n,"RegQueryValueA")){ r=ERROR_FILE_NOT_FOUND; }
    else if (!strcmp(n,"RegSetValueExA")||!strcmp(n,"RegSetValueA")){
        /* Writes used to be SILENTLY DISCARDED: the graphics/sound
         * settings the game saved were reset on every start.  Now they
         * are kept and written to disk. */
        uint32_t nameptr=A(c,1), type=A(c,3), pdata=A(c,4), cb=A(c,5);
        const char *vn = (nameptr && mem_is_committed(nameptr))
                         ? (const char*)(g_mem+nameptr) : "";
        if (*vn){
            if (type == 4u && pdata && mem_is_committed(pdata+3))
                reg_put_dword(vn, MR32(pdata));
            else if (type == 1u && pdata && mem_is_committed(pdata))
                reg_put_string(vn, (const char*)(g_mem+pdata));
            if (getenv("REGLOG"))
                fprintf(stderr,"  [registry] SetValue(\"%s\") type=%u size=%u\n", vn, type, cb);
        }
        r=ERROR_SUCCESS; }
    else if (!strcmp(n,"RegCloseKey")){ Obj *o = obj_get(A(c,0)); if (o && o->kind == OB_KEY) obj_close(A(c,0)); r=ERROR_SUCCESS; }
    else if (!strcmp(n,"RegDeleteKeyA")||!strcmp(n,"RegDeleteValueA")) r=ERROR_SUCCESS;
    else if (!strcmp(n,"RegEnumKeyExA")||!strcmp(n,"RegEnumValueA")) r=259u; /* ERROR_NO_MORE_ITEMS */
    /* --- window / USER32 --- */
    /* Window message path.  DirectInput devices are only Acquired when the
     * application gets FOCUS; the game learns that from WM_ACTIVATEAPP/
     * WM_SETFOCUS messages.  Since PeekMessage always returned 0 and
     * DispatchMessage never called the window procedure, the game never
     * concluded "I am active" -> the keyboard was never Acquired.       */

    else if (!strcmp(n,"RegisterClassExA")||!strcmp(n,"RegisterClassA")){
        /* WNDCLASSEXA: +8 lpfnWndProc, +40 lpszClassName
         * WNDCLASSA : +4 lpfnWndProc, +36 lpszClassName
         * card t_cd63d679: the game registers TWO classes and creates its window
         * with the FIRST one; the HLE kept only the last proc, so every
         * message (mouse included) was dispatched to the wrong procedure. */
        uint32_t wc=A(c,0);
        int ex = !strcmp(n,"RegisterClassExA");
        if (wc && mem_is_committed(wc+43)){
            uint32_t wpoff = ex ? 8u : 4u, nmoff = ex ? 40u : 36u;
            uint32_t wp = MR32(wc+wpoff), nmp = MR32(wc+nmoff);
            const char *cn = (nmp && mem_is_committed(nmp)) ? (const char*)(g_mem+nmp) : "";
            if (wp) {
                if (g_nwcls < 8){
                    strncpy(g_wcls[g_nwcls].name, cn, sizeof g_wcls[0].name - 1);
                    g_wcls[g_nwcls].proc = wp; g_nwcls++;
                }
                if (getenv("WNDLOG") || 1)
                    fprintf(stderr,"  [window] class %-28.28s registered, wndproc=0x%08x\n",
                            cn[0] ? cn : "(?)", wp); }
        }
        r=0xC001u; }
    else if (!strcmp(n,"UnregisterClassA")) r=1;
    else if (!strcmp(n,"CreateWindowExA")){
        /* (dwExStyle, lpClassName, lpWindowName, dwStyle, x, y, w, h, ...)
         * card t_cd63d679: every window gets its OWN handle and its own proc,
         * and the class-name lookup decides which one. */
        uint32_t myhw = 0x00B00010u + (uint32_t)(g_nwnd * 0x10);
        { uint32_t cn=A(c,1);
          if (cn && cn > 0x10000u && mem_is_committed(cn)){
              const char *s=(const char*)(g_mem+cn);
              for (int i=0;i<g_nwcls;i++)
                  if (!strcmp(g_wcls[i].name, s)){ g_wndproc = g_wcls[i].proc; break; }
              if (getenv("WNDLOG")||1)
                  fprintf(stderr,"  [window] CreateWindowExA %08x class=%s -> wndproc=0x%08x\n",
                          myhw, s, g_wndproc);
          } else {
              /* an atom class belongs to the LAST registered class (the engine's
               * own window), which is the one that tracks WM_SIZE/WM_ACTIVATE */
              if (g_nwcls) g_wndproc = g_wcls[g_nwcls-1].proc;
              if (getenv("WNDLOG")||1)
                  fprintf(stderr,"  [window] CreateWindowExA %08x class atom=0x%x -> wndproc=0x%08x\n",
                          myhw, cn, g_wndproc);
              g_input_hwnd = myhw;      /* the atom-class one is the engine window */
          } }
        if (!g_wndproc && g_nwcls) g_wndproc = g_wcls[g_nwcls-1].proc;   /* fallback */
        if (g_nwnd < 8){
            g_wnd[g_nwnd].hwnd = myhw; g_wnd[g_nwnd].proc = g_wndproc;
            { uint32_t cn=A(c,1);
              const char *s=(cn > 0x10000u && mem_is_committed(cn)) ? (const char*)(g_mem+cn) : "";
              strncpy(g_wnd[g_nwnd].cls, s, sizeof g_wnd[0].cls - 1); }
            g_nwnd++;
        }
        g_hwnd = myhw;
        /* card t_cd63d679: the front end's class proc (0x662583, class
         * "BFHeroes.Frame") is the standard CREATE wrapper: on WM_NCCREATE
         * (0x81) it takes CREATESTRUCT::lpCreateParams as the window object,
         * stores it in GWLP_USERDATA (and the hwnd at obj+4) and from then on
         * routes every message to obj->WndProc.  Never sending WM_NCCREATE
         * left GWLP_USERDATA == 0, so every message fell through to
         * DefWindowProc -- which is exactly what a front end waiting for
         * input looks like: silent. */
        if (g_wndproc){
            uint32_t cs = 0x0F020100u, lp = A(c,11);
            mem_commit(cs, 0x30); memset(g_mem+cs, 0, 0x30);
            MR32(cs+0x00)=lp;            MR32(cs+0x04)=A(c,10);   /* lpCreateParams, hInstance */
            MR32(cs+0x08)=A(c,9);        MR32(cs+0x0C)=A(c,8);    /* hMenu, hwndParent         */
            MR32(cs+0x10)=A(c,7);        MR32(cs+0x14)=A(c,6);    /* cy, cx                    */
            MR32(cs+0x18)=A(c,5);        MR32(cs+0x1C)=A(c,4);    /* y, x                      */
            MR32(cs+0x20)=A(c,3);        MR32(cs+0x24)=A(c,2);    /* style, lpszName           */
            MR32(cs+0x28)=A(c,1);        MR32(cs+0x2C)=A(c,0);    /* lpszClass, dwExStyle      */
            uint32_t na[4] = { g_hwnd, 0x0081u, 0u, cs };          /* WM_NCCREATE */
            uint32_t cret = call_guest(c, g_wndproc, 4, na);
            uint32_t ca[4] = { g_hwnd, 0x0001u, 0u, cs };          /* WM_CREATE   */
            uint32_t cret2 = cret ? call_guest(c, g_wndproc, 4, ca) : 0xFFFFFFFFu;
            if (getenv("WNDLOG")||1)
                fprintf(stderr,"  [window] WM_NCCREATE -> %u, WM_CREATE -> %u, userdata=0x%08x\n",
                        cret, cret2, g_wlong_user);
            (void)cret2;
        }
        r = g_hwnd;
        /* card t_cd63d679: EVERY window gets its own activation/size/paint
         * messages (the engine window's proc stores width/height from
         * WM_SIZE and the focus flags from WM_ACTIVATE -- the input system
         * hangs off those). */
        { uint32_t cx = A(c,6), cy = A(c,7);
          if (!cx || !cy || cx > 16384u || cy > 16384u){ cx = 1280; cy = 720; }
          g_wm_activated = 1;
          wm_push_to(myhw, 0x0018u, 1u, 0u);                    /* WM_SHOWWINDOW  */
          wm_push_to(myhw, 0x001Cu, 1u, 0u);                    /* WM_ACTIVATEAPP active */
          wm_push_to(myhw, 0x0006u, 1u, 0u);                    /* WM_ACTIVATE WA_ACTIVE */
          wm_push_to(myhw, 0x0007u, 0u, 0u);                    /* WM_SETFOCUS    */
          wm_push_to(myhw, 0x0005u, 0u, ((cy & 0xFFFFu) << 16) | (cx & 0xFFFFu)); /* WM_SIZE */
          wm_push_to(myhw, 0x000Fu, 0u, 0u);                    /* WM_PAINT       */
        } }
    else if (!strcmp(n,"DestroyWindow")) r=1;
    else if (!strcmp(n,"GetDesktopWindow")) r=0x00B00000u;
    else if (!strcmp(n,"GetActiveWindow")||!strcmp(n,"GetForegroundWindow"))
        r = g_input_hwnd ? g_input_hwnd : g_hwnd;
    else if (!strcmp(n,"LoadIconA")||!strcmp(n,"LoadCursorA")) r=0x00B10001u;
    else if (!strcmp(n,"LoadCursorFromFileA")||!strcmp(n,"LoadImageA")){
        /* card t_cd63d679: the front end's own cursor (Cursor/*.ani, 21x19
         * caption buttons) comes through these; a 0 return left the hfe cursor
         * object without a handle ([obj+0x348]) and the UI without a cursor to
         * track.  The HLE answers a real, distinct handle per call. */
        static uint32_t ch = 0x00C30001u;
        { const char *arg = (A(c,0) && mem_is_committed(A(c,0))) ? (const char*)(g_mem+A(c,0)) : "";
          if (getenv("WNDLOG"))
              fprintf(stderr,"  [window] %s(\"%s\") -> handle\n", n, arg); }
        r = ch++; }
    else if (!strcmp(n,"DestroyCursor")||!strcmp(n,"DestroyIcon")) r=1;
    else if (!strcmp(n,"SetCursor")) r=0x00B10001u;
    else if (!strcmp(n,"ShowCursor")){ static int cnt=0; r=(uint32_t)(A(c,0)?++cnt:--cnt); }
    else if (!strcmp(n,"GetCursorPos")){ uint32_t p=A(c,0);
        if(p){ int mx=0,my=0; void metal_get_cursor(int*,int*); metal_get_cursor(&mx,&my);
               mem_commit(p,8); MR32(p)=(uint32_t)mx; MR32(p+4)=(uint32_t)my;
               { static int il=-1; if (il<0) il=getenv("INPLOG")!=0;
                 if (il && g_inplog_n<40){ g_inplog_n++;
                     fprintf(stderr,"  [inp] GetCursorPos -> (%d,%d) (ret=0x%08x)\n",
                             mx,my, c&&c->esp?MR32(c->esp):0u); } } } r=1; }
    else if (!strcmp(n,"SetCursorPos")){
        { static int il=-1; if (il<0) il=getenv("INPLOG")!=0;
          if (il && g_inplog_n<40){ g_inplog_n++;
              fprintf(stderr,"  [inp] SetCursorPos(%d,%d) (ret=0x%08x)\n",
                      (int)A(c,0),(int)A(c,1), c&&c->esp?MR32(c->esp):0u); } }
        r=1; }
    else if (!strcmp(n,"GetSystemMetrics")){
        unsigned gw = 1280, gh = 720; void metal_game_size(unsigned*,unsigned*); metal_game_size(&gw,&gh);
        switch(A(c,0)){ case 0: r=gw; break; case 1: r=gh; break;
                        case 4: r=19; break; case 5: r=1; break; case 6: r=1; break;
                        case 32: r=4; case 33: r=4; break; default: r=0; } }
    else if (!strcmp(n,"EnumDisplaySettingsA") || !strcmp(n,"EnumDisplaySettingsExA")){
        /* The renderer builds its list of video modes from WIN32 and then
         * checks each one against IDirect3D9::CheckDeviceType.  Returning 0
         * (unimplemented) left the caller's loop dead and, because the import
         * had nargs=0 in impargs.c, also left its 12 bytes of stdcall
         * arguments on the guest stack — the epilogue then popped garbage
         * into EBX (0x05feed78, a stack address) and the next virtual call
         * went to 0.  Both are fixed here (DEVMODEA is 156 bytes). */
        static const struct { unsigned w, h; } modes[] = {
            {1920,1080},{1600,900},{1440,900},{1366,768},
            {1280,720},{1024,768},{800,600} };
        unsigned nmodes = (unsigned)(sizeof modes / sizeof modes[0]);
        uint32_t idx = A(c,1), dm = A(c,2);
        unsigned w = 1280, h = 720;               /* current: the windowed mode */
        int ok = 1;
        if (idx == 0xFFFFFFFFu){ ok = 1; }        /* ENUM_CURRENT_SETTINGS */
        else if (idx < nmodes){ w = modes[idx].w; h = modes[idx].h; }
        else ok = 0;
        if (!ok) r = 0;
        else {
            if (dm && mem_is_committed(dm+155u)){
                mem_commit(dm, 156);
                memset(g_mem+dm, 0, 156);
                MR16(dm+0x24) = 156;                       /* dmSize            */
                MR32(dm+0x28) = 0x80000u|0x100000u|0x40000u|0x400000u;
                MR32(dm+0x68) = 32;                        /* dmBitsPerPel       */
                MR32(dm+0x6Cu) = w;                        /* dmPelsWidth        */
                MR32(dm+0x70u) = h;                        /* dmPelsHeight       */
                MR32(dm+0x78u) = 60;                       /* dmDisplayFrequency */
            }
            r = 1;
        } }
    else if (!strcmp(n,"ChangeDisplaySettingsA")) r = 0;  /* DISP_CHANGE_SUCCESSFUL */
    else if (!strcmp(n,"AdjustWindowRect")){ r=1; }
    else if (!strcmp(n,"GetClientRect")||!strcmp(n,"GetWindowRect")){
        /* The game's real resolution: the cursor mapping follows it (see
         * metal_game_size). */
        unsigned gw = 1280, gh = 720; void metal_game_size(unsigned*,unsigned*); metal_game_size(&gw,&gh);
        uint32_t p=A(c,1); if(p){mem_commit(p,16);MR32(p)=0;MR32(p+4)=0;MR32(p+8)=gw;MR32(p+12)=gh;} r=1; }
    else if (!strcmp(n,"ShowWindow")||!strcmp(n,"UpdateWindow")||!strcmp(n,"SetFocus")
           ||!strcmp(n,"SetForegroundWindow")||!strcmp(n,"SetWindowPos")
           ||!strcmp(n,"InvalidateRect")||!strcmp(n,"SetWindowTextA")) r=1;
    else if (!strcmp(n,"SetWindowLongA")||!strcmp(n,"GetWindowLongA")){
        /* card t_cd63d679: the front end's window is an MFC-style object: its
         * class proc (0x662583) is a SUBCLASS SHIM that does
         *   obj = GetWindowLongA(hwnd, GWLP_USERDATA); obj->WndProc(...)
         * and the creator stores `obj` with SetWindowLongA(hwnd, GWLP_USERDATA).
         * Both used to be no-ops returning 0, so every message ended in the
         * shim with a NULL object (or the wrong proc: two classes are
         * registered and the HLE kept only the last one). */
        int set = !strcmp(n,"SetWindowLongA");
        int idx = (int)A(c,1);
        uint32_t *slot = 0;
        switch (idx){
        case -21: slot = &g_wlong_user; break;   /* GWLP_USERDATA  */
        case -4:  slot = &g_wlong_proc; break;   /* GWLP_WNDPROC   */
        case -16: slot = &g_wlong_style; break;  /* GWL_STYLE      */
        case -20: slot = &g_wlong_ex; break;     /* GWL_EXSTYLE    */
        case -12: slot = &g_wlong_id; break;     /* GWLP_ID        */
        default: break; }
        if (slot){
            uint32_t old = *slot;
            if (set){
                *slot = A(c,2);
                if (idx == -4 && *slot) g_wndproc = *slot;
                if (getenv("WNDLOG"))
                    fprintf(stderr,"  [window] %s(hwnd=0x%08x, idx=%d, 0x%08x) -> old 0x%08x\n",
                            n, A(c,0), idx, A(c,2), old);
                r = old;
            } else r = *slot;
        } else if (!set) r = 0;
        else r = 0; }
    else if (!strcmp(n,"PeekMessageA")||!strcmp(n,"GetMessageA")){
        /* MSG: +0 hwnd +4 message +8 wParam +12 lParam +16 time +20 pt */
        uint32_t pm=A(c,0), m=0, wp=0, lp=0;
        int remove = !strcmp(n,"GetMessageA") ? 1 : (A(c,4) & 1u);
        /* card F4: the loop iteration counter (see win32_loop_stats). */
        if (remove) g_wm_getmsg++; else g_wm_peek++;
        /* KICK_TUTORIAL=<frame>: fire BF2Engine::tutorialStart once, from the
         * message pump — which is where a UI click's command is really
         * processed — and NOT from inside Present: tearing the front end down
         * (SwiffPlayer unload) in the middle of a frame left the renderer in a
         * state that never presented again (measured).  The call itself is in
         * main.c (bfh_kick_tutorial): it owns the guest CPU and the engine
         * singleton 0x0115ca84. */
        { static int kicked = 0;
          if (!kicked){
              const char *k = getenv("KICK_TUTORIAL");
              if (k && *k){ extern long metal_frames(void);
                  if (metal_frames() >= (long)atol(k)){ kicked = 1;
                      fprintf(stderr, "[kick] firing tutorialStart at frame %ld\n", metal_frames());
                      { extern void bfh_kick_tutorial(void); bfh_kick_tutorial(); } } } } }
        /* Host keyboard and mouse messages (keyboard.c), quit requests and
         * app (de)activation (WM_CLOSE / WM_ACTIVATE(APP), lifecycle.c) join
         * the queue here, once the game window exists. */
        if (g_wm_activated){ kbd_pump(); lifecycle_pump(); }
        /* GetMessageA blocks while the queue is empty -- but only while the
         * game has been told it is inactive: that is the one case where it
         * calls it (pump 0x5BF1C0), and where Windows would block too; and
         * not during a LAN session (lifecycle_may_park).  The guest lock is
         * released meanwhile so the audio and timer threads keep running;
         * the sound output is muted (audio_set_muted) until the game is
         * active again (lifecycle_pump).  A message that wakes it before
         * that (a mouse move over the page) runs one frame of an inactive
         * game, whose streams nothing refills: unmuted, the mixer would play
         * their stale buffers, a movie's last second over and over. */
        if (remove && !strcmp(n,"GetMessageA") && g_wmq_head == g_wmq_tail && lifecycle_may_park()){
            void audio_set_muted(int);
            audio_set_muted(1);
            guest_yield_begin();
            for (;;){
                struct timespec ts = { 0, 5000000L }; nanosleep(&ts, 0);
                guest_yield_end();
                kbd_pump(); lifecycle_pump();
                if (g_wmq_head != g_wmq_tail || !lifecycle_may_park()) break;
                guest_yield_begin();
            }
            if (!lifecycle_game_parked()) audio_set_muted(0);
        }
        if (g_wmq_head != g_wmq_tail){
            uint32_t hw = g_hwnd;
            if (remove) wm_pop(&hw,&m,&wp,&lp);
            else { hw=g_wmq[g_wmq_head].hwnd;
                   m=g_wmq[g_wmq_head].msg; wp=g_wmq[g_wmq_head].wp; lp=g_wmq[g_wmq_head].lp; }
            if (pm){ mem_commit(pm,28);
                MR32(pm)=hw; MR32(pm+4)=m; MR32(pm+8)=wp; MR32(pm+12)=lp;
                MR32(pm+16)=0; MR32(pm+20)=0; MR32(pm+24)=0; }
            g_wm_sent++;
            g_wm_peek_hit++;
            r=1;
        } else {
            if (pm){ mem_commit(pm,28); memset(g_mem+pm,0,28); MR32(pm)=g_hwnd; }
            r = !strcmp(n,"GetMessageA") ? 1u : 0u;   /* GetMessage 0 = WM_QUIT */
        }
        wm_gate_maybe_report();
    }
    else if (!strcmp(n,"DispatchMessageA")){
        uint32_t pm=A(c,0);
        g_wm_dispatch_calls++;
        { uint32_t hw = (pm && mem_is_committed(pm+15)) ? MR32(pm) : 0u;
          uint32_t pp = proc_for_hwnd(hw);
          if (pp) g_wndproc = pp; }        /* card t_cd63d679: per-window proc */
        if (g_wndproc && pm && mem_is_committed(pm+15)){
            uint32_t args[4] = { MR32(pm), MR32(pm+4), MR32(pm+8), MR32(pm+12) };
            { /* card t_cd63d679: the mouse path is the window procedure (the
               * engine never polls the DInput mouse).  Log what actually
               * reaches the guest so "waiting for input" is a measurement. */
              static int ml = -1; static int nmouse = 0;
              if (ml < 0) ml = getenv("BFH_MOUSE_LOG") != 0;
              uint32_t m = args[1];
              if (m >= 0x0200u && m <= 0x020Eu){
                  nmouse++;
                  if (ml && nmouse <= 60)
                      fprintf(stderr,"  [wm] dispatch msg=0x%03x wp=0x%08x lp=0x%08x"
                                     " -> client (%d,%d) #%d\n", m, args[2], args[3],
                              (int)(int16_t)(args[3] & 0xFFFF),
                              (int)(int16_t)(args[3] >> 16), nmouse);
              } }
            if (args[1]){ g_wm_dispatched++; r = call_guest(c, g_wndproc, 4, args); }
        }
    }
    else if (!strcmp(n,"DefWindowProcA")||!strcmp(n,"DefWindowProcW")){
        /* card t_cd63d679: the CREATE wrapper falls through to this for the
         * messages it does not handle, and WM_NCCREATE MUST answer TRUE or
         * CreateWindow aborts.  Answering 0 (the old stub) killed the window
         * object's own WM_CREATE. */
        uint32_t msg = A(c,1);
        r = (msg == 0x0081u || msg == 0x0020u || msg == 0x0014u) ? 1u : 0u; /* NCCREATE, SETCURSOR, ERASEBKGND */
        { static int wl = -1; if (wl < 0) wl = getenv("WNDLOG") != 0;
          static int n = 0;
          if (wl && n < 40){ n++;
              fprintf(stderr,"  [window] DefWindowProcA(msg=0x%03x) -> %u\n", msg, r); } } }
    else if (!strcmp(n,"TranslateMessage")||!strcmp(n,"PostMessageA")
           ||!strcmp(n,"SendMessageA")||!strcmp(n,"PostQuitMessage")) r=0;
    else if (!strcmp(n,"PtInRect")){
        /* BOOL PtInRect(const RECT*, x, y) -- the custom frame uses it to tell
         * "the mouse-up was on a caption button" (the two 21x19 boxes at
         * 0x111b2d0/0x111b2e0).  Answering 0 (unimplemented) made every click
         * look like it was outside the window. */
        uint32_t rp=A(c,0); int x=(int)A(c,1), y=(int)A(c,2);
        if (rp && mem_is_committed(rp+15)){
            int l=(int)MR32(rp), t=(int)MR32(rp+4), r=(int)MR32(rp+8), b=(int)MR32(rp+12);
            r = (x >= l && x < r && y >= t && y < b) ? 1u : 0u;
        } else r = 0; }
    else if (!strcmp(n,"MoveWindow")){
        if (getenv("WNDLOG"))
            fprintf(stderr,"  [window] MoveWindow(hwnd=0x%08x, %d,%d,%ux%u, repaint=%u)\n",
                    A(c,0),(int)A(c,1),(int)A(c,2),A(c,3),A(c,4),A(c,5));
        r=1; }
    else if (!strcmp(n,"ReleaseCapture")||!strcmp(n,"SetCapture")){
        { static int il=-1; if (il<0) il=getenv("INPLOG")!=0;
          if (il && g_inplog_n<40){ g_inplog_n++;
              fprintf(stderr,"  [inp] %s (ret=0x%08x)\n", n, c&&c->esp?MR32(c->esp):0u); } }
        r=1; }
    else if (!strcmp(n,"IsIconic")) r=0;
    else if (!strcmp(n,"GetKeyboardState")){ uint32_t p=A(c,0); if(p){mem_commit(p,256);memset(g_mem+p,0,256);} r=1; }
    else if (!strcmp(n,"GetAsyncKeyState")){
        /* card t_cd63d679: the synthetic left button joins the keyboard state
         * (this slot used to shadow the group-C handler below and answer 0). */
        unsigned vk = A(c,0) & 0xFFu;
        unsigned dik = f5_vk_to_dik(vk);
        int down = (vk == 1 && bfh_mouse_button()) || (dik && kbd_key_down(dik));
        { static int il = -1;
          if (il < 0) il = getenv("INPLOG") != 0;
          if (il && g_inplog_n < 40){ g_inplog_n++;
              fprintf(stderr,"  [inp] GetAsyncKeyState(vk=0x%02x) -> %d  (ret=0x%08x)\n",
                      vk, down, c && c->esp ? MR32(c->esp) : 0u); } }
        r = down ? 0x8001u : 0u; }
    else if (!strcmp(n,"GetKeyState")){
        unsigned vk = A(c,0) & 0xFFu;
        unsigned dik = f5_vk_to_dik(vk);
        int down = (vk == 1 && bfh_mouse_button()) || (dik && kbd_key_down(dik));
        { static int il=-1; if (il<0) il=getenv("INPLOG")!=0;
          if (il && g_inplog_n<40){ g_inplog_n++;
              fprintf(stderr,"  [inp] GetKeyState(vk=0x%02x) -> %d (ret=0x%08x)\n",
                      vk, down, c&&c->esp?MR32(c->esp):0u); } }
        r = down ? 0x8000u : 0u; }
    /* --- synchronization --- */
    else if (!strcmp(n,"CreateEventA")){
        /* (lpEventAttributes, bManualReset, bInitialState, lpName) -> the one
         * event implementation (win32_ev_new), shared with WS2_32. */
        r = win32_ev_new((int)A(c,1), (int)A(c,2)); }
    else if (!strcmp(n,"SetEvent")){ r = win32_ev_set(c, A(c,0)) ? 1u : 0u; }
    else if (!strcmp(n,"ResetEvent")){ r = win32_ev_reset(A(c,0)) ? 1u : 0u; }
    else if (!strcmp(n,"CreateMutexA")){
        uint32_t h=obj_new(OB_MUTEX); Obj*o=obj_get(h);
        if(o){ if (A(c,1)){ o->signaled=0; o->owner_tid=cur_tid(c); o->rec=1; }
               else       { o->signaled=1; o->owner_tid=0; o->rec=0; } }
        r=h; }
    else if (!strcmp(n,"ReleaseMutex")){
        Obj*o=obj_get(A(c,0)); uint32_t me=cur_tid(c);
        r=0;
        if(o){ pthread_mutex_lock(&o->mtx);
               if (o->kind == OB_MUTEX){
                   if (o->owner_tid == me && o->rec > 0){
                       if (--o->rec == 0){ o->owner_tid = 0; o->signaled = 1;
                                           pthread_cond_broadcast(&o->cv); }
                       r=1;
                   } else r=0;            /* we are not the owner */
               } else { o->signaled=1; pthread_cond_broadcast(&o->cv); r=1; }
               pthread_mutex_unlock(&o->mtx); }
    }
    else if (!strcmp(n,"CreateSemaphoreA")){ uint32_t h=obj_new(OB_SEM); Obj*o=obj_get(h); if(o) o->signaled=(int)A(c,1); r=h; }
    else if (!strcmp(n,"ReleaseSemaphore")){ Obj*o=obj_get(A(c,0));
        if(o){ pthread_mutex_lock(&o->mtx); o->signaled+=(int)A(c,1); pthread_cond_broadcast(&o->cv); pthread_mutex_unlock(&o->mtx);} r=1; }
    else if (!strcmp(n,"WaitForSingleObject")){
        Obj*o=obj_get(A(c,0)); uint32_t ms=A(c,1);
        /* NCWAIT=1 (t_f2ad6cc9): a thread do NetClient (0x82c2b9 -> vt+0x24 ->
         * 0x66d7a3 -> WaitForSingleObject) para aqui e o pump nao roda.  Diz,
         * por espera, o handle, o timeout, o kind/signaled/owner do objeto, o
         * call site guest, e no fim o retorno + quanto tempo durou. */
        static int ncw=-1; uint64_t _ncw_t0=0; int _ncw_on=0;
        if (ncw < 0) ncw = getenv("NCWAIT") ? 1 : 0;
        if (ncw && ((c->eip >= 0x82c000u && c->eip < 0x82e000u) ||
                    (c->eip >= 0x66d700u && c->eip < 0x66d800u) ||
                    (c->eip >= 0x82c500u && c->eip < 0x82c600u))){
            _ncw_on = 1; _ncw_t0 = gil_now_us();
            fprintf(stderr, "[ncwait] ENTER h=0x%08x ms=%u(0x%x) kind=%d signaled=%d owner=%u rec=%d from=0x%08x esp=0x%08x\n",
                    A(c,0), ms, ms, o?o->kind:-1, o?o->signaled:-1, o?o->owner_tid:0, o?o->rec:0,
                    c->eip, c->esp);
        }
        { uint32_t h=A(c,0);
          uint32_t tid = (c->fs_base && mem_is_committed(c->fs_base+0x24u))
                         ? MR32(c->fs_base+0x24u) : 0u;
          if (h>=H_BASE && h<H_BASE+64){ g_wstat[h-H_BASE].waits++;
                                         g_wstat[h-H_BASE].waiter_tid = tid; }
          static int sh=0, want=-1;
          if (want < 0) want = getenv("WAITLOG") ? 1 : 0;    /* v12na: was unconditional log spam */
          if (want && ++sh % 400 == 0){
            fprintf(stderr,"  [event] handle  kind signal  waits    SetEvent  waiter-tid\n");
            for (int i=0;i<64;i++) if (g_wstat[i].waits || g_wstat[i].sets)
                fprintf(stderr, "         h%-4d %3d %6d %8llu %9llu  tid=%u\n", i,
                        g_obj[i].kind, g_obj[i].signaled,
                        (unsigned long long)g_wstat[i].waits,
                        (unsigned long long)g_wstat[i].sets,
                        g_wstat[i].waiter_tid);
          } }
        if(!o){ r=0; }
        else if (o->kind == OB_MUTEX && (tl_noyield || gil_keep_for_mutex()) && mutex_take_now(o, cur_tid(c))) r=0;   /* WAIT_OBJECT_0 */
        else if (o->kind == OB_MUTEX){
            /* MUTEX: ownership + RECURSION.  The same thread must be able to
             * take the same mutex again; otherwise the game's CRT wrapper,
             * which takes nested locks, deadlocks itself (that is how the
             * video player hung). */
            uint32_t me = cur_tid(c);
            ts_set(TS_WAIT, A(c,0));
            guest_yield_begin();
            pthread_mutex_lock(&o->mtx);
            if (o->owner_tid == me && o->rec > 0){
                o->rec++; r = 0;                       /* WAIT_OBJECT_0 */
            } else {
                struct timespec ts;
                int timed_out = 0;
                while (!o->signaled && !timed_out){
                    if (!ms){ timed_out = 1; break; }
                    clock_gettime(CLOCK_REALTIME,&ts);
                    uint32_t wait = (ms==0xFFFFFFFFu)? 2000u : (ms>2000u?2000u:ms);
                    ts.tv_sec += wait/1000; ts.tv_nsec += (long)(wait%1000)*1000000L;
                    if(ts.tv_nsec>=1000000000L){ts.tv_sec++;ts.tv_nsec-=1000000000L;}
                    if (pthread_cond_timedwait(&o->cv,&o->mtx,&ts) != 0 &&
                        ms != 0xFFFFFFFFu) timed_out = 1;
                    if (ms != 0xFFFFFFFFu) break;
                }
                if (o->signaled){ o->signaled = 0; o->owner_tid = me; o->rec = 1; r = 0; }
                else r = 0x102u;                        /* WAIT_TIMEOUT */
            }
            pthread_mutex_unlock(&o->mtx);
            guest_yield_end();
        }
        else {
            ts_set(TS_WAIT, A(c,0));
            guest_yield_begin();
            pthread_mutex_lock(&o->mtx);
            if(!o->signaled && ms){
                struct timespec ts; clock_gettime(CLOCK_REALTIME,&ts);
                uint32_t wait = (ms==0xFFFFFFFFu)? 2000u : (ms>2000u?2000u:ms);
                ts.tv_sec += wait/1000; ts.tv_nsec += (long)(wait%1000)*1000000L;
                if(ts.tv_nsec>=1000000000L){ts.tv_sec++;ts.tv_nsec-=1000000000L;}
                pthread_cond_timedwait(&o->cv,&o->mtx,&ts);
            }
            r = o->signaled ? 0u : 0x102u;              /* WAIT_OBJECT_0 / WAIT_TIMEOUT */
            if(o->signaled && !o->manual) o->signaled=0;
            pthread_mutex_unlock(&o->mtx);
            guest_yield_end();
        }
        if (_ncw_on)
            fprintf(stderr, "[ncwait] LEAVE h=0x%08x ms=0x%x r=0x%x em %.1f ms from=0x%08x\n",
                    A(c,0), ms, (uint32_t)r, (double)(gil_now_us()-_ncw_t0)/1000.0, c->eip);
        }
    /* --- thread --- */
    else if (!strcmp(n,"CreateThread")){
        uint32_t entry=A(c,2), arg=A(c,3), ptid=A(c,5);
        { static int sh=0; if (getenv("VERBOSE") && sh<40){ sh++;
            fprintf(stderr,"      [thread] CreateThread(attr=0x%08x stack=0x%x entry=0x%08x arg=0x%08x flags=0x%x ptid=0x%08x)\n",
                    A(c,0),A(c,1),entry,arg,A(c,4),ptid); } }
        uint32_t h=obj_new(OB_THREAD); Obj*o=obj_get(h);
        static uint32_t next_tid=100;
        if(o){
            o->tid = ++next_tid; o->guest_entry = entry; o->guest_arg = arg;
            o->creator = c->eip; o->looked = 0;   /* the return address; the game's own lookups count from here */
            o->manual = 1;                      /* an ended thread stays signaled for every waiter */
            if(ptid) MR32(ptid)=o->tid;
            { const char *mn = 0;
              if (module_nearest_fn(entry, &mn))
                  fprintf(stderr, "[thread] tid=%u (%s, entry 0x%08x) started\n", o->tid, mn, entry); }
            uint32_t teb;
            pthread_mutex_lock(&g_lock);
            teb = teb_take();
            pthread_mutex_unlock(&g_lock);
            o->teb = teb;
            mem_commit(teb, 0x2000);
            TArg *t = calloc(1,sizeof *t);
            t->entry=entry; t->arg=arg; t->teb=teb; t->ob=o;
            o->pending = t;
            if (A(c,4) & 0x4u){                 /* CREATE_SUSPENDED */
                o->started = 0;                 /* waits for ResumeThread */
            } else {
                if (guest_pthread_create(&o->th,guest_thread_main,t)==0){
                    o->started=1; o->pending=0; pthread_detach(o->th);
                } else free(t);
            }
        }
        r=h; }
    else if (!strcmp(n,"GetCurrentThread")) r=0xFFFFFFFEu;
    else if (!strcmp(n,"ResumeThread")){
        Obj*o=obj_get(A(c,0));
        if (o && !o->started && o->pending){
            if (guest_pthread_create(&o->th,guest_thread_main,o->pending)==0){
                o->started=1; o->pending=0; pthread_detach(o->th); }
        }
        r=1; }
    else if (!strcmp(n,"SuspendThread")) r=0;
    else if (!strcmp(n,"ExitThread")){
        /* REALLY end the guest thread.  Otherwise execution falls from
         * _endthreadex into the _threadstartex prologue and the thread
         * restarts itself.                                                 */
        Obj *o = (Obj*)tl_obj;
        { static int sh=0; if (sh++ < 64) fprintf(stderr,"[thread] end tid=%u (ExitThread %u)\n", o ? o->tid : 0u, A(c,0)); }
        if (o && o->term_req){ o->term_req = 0; g_term_pending--; }
        thread_finish(o, A(c,0), c);
        guest_unlock();
        pthread_exit(0);
        r=1; }
    else if (!strcmp(n,"TerminateThread")){
        Obj *o = obj_get(A(c,0)); r = 1;
        if (!exit_semantics()) { /* SPEED2.EXE: old no-op */ }
        else if (!o || o->kind != OB_THREAD) r = 0;
        else if (!o->ended && !o->term_req){
            fprintf(stderr, "[thread] TerminateThread(tid=%u, %u) from tid=%u: the thread ends at its next import call\n",
                    o->tid, A(c,1), cur_tid(c));
            o->exit_code = A(c,1); o->term_req = 1; g_term_pending++;
            if (o == (Obj*)tl_obj) win32_thread_term_check(c);    /* itself: right now */
        } }
    else if (!strcmp(n,"GetExitCodeThread")){
        uint32_t h=A(c,0), p=A(c,1); Obj *o = obj_get(h);
        if (!exit_semantics()){ if(p) MR32(p)=0; r=1; }            /* SPEED2.EXE: old answer */
        else if (h == 0xFFFFFFFEu){ if(p) MR32(p)=0x103u; r=1; }   /* GetCurrentThread() */
        else if (!o || o->kind != OB_THREAD) r=0;
        else {
            uint32_t code = o->ended ? o->exit_code : 0x103u;        /* STILL_ACTIVE */
            if (p){ mem_commit(p,4); MR32(p)=code; }
            r=1;
            /* evidence for the hosting tests: how long StopServer waited */
            { static uint32_t last_h = 0, polls = 0;
              if (h != last_h){ last_h = h; polls = 0; }
              polls++;
              if (o->ended) fprintf(stderr, "[thread] GetExitCodeThread(tid=%u) -> %u after %u STILL_ACTIVE poll(s)\n",
                                    o->tid, code, polls - 1); }
            /* StopServer polls this in a loop without sleeping; on Windows the
             * scheduler would run the thread it waits for, here it needs the
             * guest lock: give it up for a moment. */
            if (!o->ended){ guest_yield_begin(); struct timespec ts={0,1000000L}; nanosleep(&ts,0); guest_yield_end(); }
        } }
    else if (!strcmp(n,"SetThreadAffinityMask")||!strcmp(n,"SetProcessAffinityMask")) r=1;
    else if (!strcmp(n,"GetProcessAffinityMask")){
        uint32_t a=A(c,1),b=A(c,2); if(a) MR32(a)=0xFF; if(b) MR32(b)=0xFF; r=1; }
    else if (!strcmp(n,"SetPriorityClass")) r=1;
    else if (!strcmp(n,"GetPriorityClass")) r=0x20;
    /* --- handles / misc --- */
    else if (!strcmp(n,"Sleep")){
        uint32_t ms=A(c,0);
        { /* (card t_52fcc0f8) NETTS=1: quem dorme e por quanto, na janela do
           * handshake.  Sem o knob: nada muda. */
          static int on=-1; if (on<0) on = getenv("NETTS") ? 1 : 0;
          if (on && ms >= 20) fprintf(stderr, "[netts] Sleep(%u ms) eip=0x%08x esp=0x%08x\n",
                                      ms, c->eip, c->esp); }
        ts_set(TS_SLEEP, ms);
        guest_yield_begin();
        { struct timespec ts={ (time_t)(ms/1000u), (long)((ms%1000u)*1000000u) };
          if(!ms){ ts.tv_nsec = 200000L; }        /* Sleep(0): just yield */
          nanosleep(&ts,0); }
        guest_yield_end();
        r=0; }
    else if (!strcmp(n,"SleepEx")){
        uint32_t ms=A(c,0);
        ts_set(TS_SLEEP, ms);
        guest_yield_begin();
        { struct timespec ts={ (time_t)(ms/1000u), (long)((ms%1000u)*1000000u) };
          if(!ms) ts.tv_nsec = 200000L;
          nanosleep(&ts,0); }
        guest_yield_end();
        r=0; }
    else if (!strcmp(n,"WaitForMultipleObjects")){
        /* (count, handles, waitAll, ms) -> the one wait loop, shared with
         * WS2_32's WSAWaitForMultipleEvents (bfh_winsock.c). */
        r = win32_obj_wait_multi(c, A(c,0), A(c,1), (int)A(c,2), A(c,3)); }
    else if (!strcmp(n,"SwitchToThread")){ guest_yield_begin(); sched_yield(); guest_yield_end(); r=1; }
    else if (!strcmp(n,"CloseHandle")){ obj_close(A(c,0)); r=1; }
    else if (!strcmp(n,"DuplicateHandle")){ uint32_t p=A(c,3); if(p) MR32(p)=A(c,1);
        { Obj *o = obj_get(A(c,1)); if (o){ pthread_mutex_lock(&o->mtx); o->refs++; pthread_mutex_unlock(&o->mtx); } }
        r=1; }
    else if (!strcmp(n,"SetErrorMode")) r=0;
    else if (!strcmp(n,"GetLogicalDrives")) r=0x0000000Cu;             /* C: and D: */
    else if (!strcmp(n,"GetDriveTypeA")) r=3;                          /* DRIVE_FIXED */
    else if (!strcmp(n,"GetCurrentDirectoryA")){
        uint32_t p=A(c,1); const char*s="C:\\NFSU2"; uint32_t l=(uint32_t)strlen(s);
        if(p){ mem_commit(p,l+1); memcpy(g_mem+p,s,l); MR8(p+l)=0; } r=l; }
    else if (!strcmp(n,"SetCurrentDirectoryA")) r=1;
    else if (!strcmp(n,"GetLongPathNameA")||!strcmp(n,"GetShortPathNameA")){
        uint32_t src=A(c,0), dst=A(c,1), sz=A(c,2);
        uint32_t l = src? (uint32_t)strlen((char*)(g_mem+src)) : 0;
        if(dst && sz>l){ memcpy(g_mem+dst, g_mem+src, l+1); }
        r=l; }
    else if (!strcmp(n,"GetSystemDirectoryA")||!strcmp(n,"GetWindowsDirectoryA")){
        uint32_t p=A(c,0); const char*s="C:\\Windows"; uint32_t l=(uint32_t)strlen(s);
        if(p){ mem_commit(p,l+1); memcpy(g_mem+p,s,l); MR8(p+l)=0; } r=l; }
    else if (!strcmp(n,"FileTimeToLocalFileTime")){     /* (in, out): add the CURRENT UTC offset, as Windows does */
        uint32_t a=A(c,0), b=A(c,1);
        if (a && b && mem_is_committed(a+7)){
            time_t now = time(0); struct tm lt; localtime_r(&now, &lt);
            uint64_t ft = (uint64_t)MR32(a) | ((uint64_t)MR32(a+4) << 32);
            ft += (uint64_t)((int64_t)lt.tm_gmtoff * 10000000LL);
            mem_commit(b,8); MR32(b)=(uint32_t)ft; MR32(b+4)=(uint32_t)(ft >> 32); r=1; }
        else r=0; }
    else if (!strcmp(n,"FileTimeToSystemTime")){        /* (FILETIME*, SYSTEMTIME*) */
        uint32_t a=A(c,0), b=A(c,1); r=0;
        { static int on=-1;
          if (on<0) on = getenv("CLOCKLOG") ? 1 : 0;
          if (on) fprintf(stderr, "[ft2st] in=0x%08x out=0x%08x\n", a, b); }
        if (a && b && mem_is_committed(a+7)){
            uint64_t ft = (uint64_t)MR32(a) | ((uint64_t)MR32(a+4) << 32);
            uint64_t ms = ft / 10000ull;
            time_t t = (time_t)(ms / 1000ull) - (time_t)11644473600LL;
            struct tm tmv; gmtime_r(&t, &tmv);
            mem_commit(b,16);
            MR16(b+0)=(uint16_t)(tmv.tm_year+1900); MR16(b+2)=(uint16_t)(tmv.tm_mon+1);
            MR16(b+4)=(uint16_t)tmv.tm_wday;         MR16(b+6)=(uint16_t)tmv.tm_mday;
            MR16(b+8)=(uint16_t)tmv.tm_hour;         MR16(b+10)=(uint16_t)tmv.tm_min;
            MR16(b+12)=(uint16_t)tmv.tm_sec;         MR16(b+14)=(uint16_t)(ms % 1000ull);
            r=1; } }
    else if (!strcmp(n,"GetSystemTimeAsFileTime")){
        /* Card t_b402c487 (muro B): this used to be a private counter that
         * started at 130000000000000000 (= 2012-12-15) and advanced 10 ms per
         * CALL.  Meanwhile time()/_time64 (win32_ext.c), GetTickCount and
         * QueryPerformanceCounter (win32.c) all answer REAL host time -- so the
         * guest saw two clocks ~14 years apart, and the FESL Hello's
         * "curTime=Nov-22-2026" could only look like the future.  One clock:
         * real UTC, the same source the lifted modules already use. */
        uint32_t p=A(c,0); if(p){
            struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
            uint64_t ft = ((uint64_t)ts.tv_sec + 11644473600ull) * 10000000ull
                        + (uint64_t)ts.tv_nsec / 100u;
            mem_commit(p,8); MR32(p)=(uint32_t)ft; MR32(p+4)=(uint32_t)(ft>>32);
            { static int on = -1;
              if (on < 0) on = getenv("CLOCKLOG") ? 1 : 0;
              if (on){ struct tm g; time_t t=(time_t)ts.tv_sec; gmtime_r(&t,&g);
                  fprintf(stderr, "[clock] GetSystemTimeAsFileTime -> %016llx = %04d-%02d-%02d %02d:%02d:%02d UTC\n",
                          (unsigned long long)ft, g.tm_year+1900, g.tm_mon+1, g.tm_mday,
                          g.tm_hour, g.tm_min, g.tm_sec); } } }
        r=0; }
    /* MSVCRx CRT startup: run the C++ static initializers (the engine's
     * globals).  BFH's CRT calls them through these two imports. */
    else if (!strcmp(n,"_initterm") || !strcmp(n,"_initterm_e")){
        uint32_t first=A(c,0), last=A(c,1), p;
        if (getenv("W32LOG")) fprintf(stderr,"  initterm %s [%08x..%08x)\n", n, first, last);
        if (getenv("DINIT")){
            uint32_t nn=0; for (p=first; p+4u<=last; p+=4u) if (MR32(p)) nn++;
            fprintf(stderr,"[dinit] %s [%08x..%08x) nonnull=%u  first=%08x  tbl@d206a0=%08x d206a4=%08x  committed(first)=%d committed(d206a0)=%d\n",
                    n, first, last, nn, MR32(first), MR32(0xd206a0u), MR32(0xd206a4u),
                    mem_is_committed(first), mem_is_committed(0xd206a0u)); }
        for (p=first; p+4u<=last; p+=4u){ uint32_t fn=MR32(p);
            if (getenv("W32LOG")) fprintf(stderr,"    init fn=%08x\n", fn);
            if (fn) call_guest(c, fn, 0, 0); }
        r = 0; }
    else if (!strcmp(n,"InterlockedCompareExchange")){
        uint32_t pd=A(c,0); int32_t exch=(int32_t)A(c,1), comp=(int32_t)A(c,2), old=0;
        if (pd){ old = __sync_val_compare_and_swap((int32_t*)(g_mem+pd), comp, exch); }
        r = (uint32_t)old; }
    else if (!strcmp(n,"InterlockedIncrement")){ uint32_t pd=A(c,0); r = pd ? (uint32_t)__sync_add_and_fetch((int32_t*)(g_mem+pd),1) : 0; }
    else if (!strcmp(n,"InterlockedDecrement")){ uint32_t pd=A(c,0); r = pd ? (uint32_t)__sync_sub_and_fetch((int32_t*)(g_mem+pd),1) : 0; }
    else if (!strcmp(n,"InterlockedExchange")){ uint32_t pd=A(c,0); int32_t v=(int32_t)A(c,1); r = pd ? (uint32_t)__sync_lock_test_and_set((int32_t*)(g_mem+pd), v) : 0; }
    /* --- MSVCR90 CRT startup plumbing (BFH links the DLL CRT) --- */
    else if (!strcmp(n,"__set_app_type")||!strcmp(n,"_set_app_type")) r = 0;
    else if (!strcmp(n,"_encode_pointer")||!strcmp(n,"_decode_pointer")) r = A(c,0);
    else if (!strcmp(n,"__p__fmode")){ mem_commit(0x0F020000u,16); r = 0x0F020000u; }
    else if (!strcmp(n,"__p__commode")){ mem_commit(0x0F020010u,16); r = 0x0F020010u; }
    else if (!strcmp(n,"__p__acmdln")||!strcmp(n,"__p__wcmdln")){ r = 0x0F020020u; }
    else if (!strcmp(n,"_lock")||!strcmp(n,"_unlock")||!strcmp(n,"_mtinit")||!strcmp(n,"_mtterm")) r = 0;
    else if (!strcmp(n,"_get_osfhandle")) r = 0xFFFFFFFFu;
    else if (!strcmp(n,"_setmode")||!strcmp(n,"_configthreadlocale")||!strcmp(n,"_controlfp")||!strcmp(n,"_controlfp_s")) r = 0;
    else if (!strcmp(n,"_heap_init")||!strcmp(n,"_heap_term")) r = 1;
    else if (!strcmp(n,"_RTC_Initialize")||!strcmp(n,"_RTC_Terminate")) r = 0;
    else if (!strcmp(n,"__crt_debugger_hook")) r = 0;
    /* The CRT's C-string helpers the engine uses to normalise class and file
     * names.  UNIMPLEMENTED, they returned 0: `tolower` produced a NUL for every
     * character, so a lowercased class name became an empty key, the registry
     * lookup found nothing and the caller went on to use a NULL object (the
     * `call [edx+0x14]` with a NULL argument that spins the service dispatch at
     * 0x47181a).  All of them are __cdecl, so the lifted call site pops. */
    else if (!strcmp(n,"tolower")||!strcmp(n,"_tolower")){ int ch = (int)A(c,0) & 0xFF; r = (uint32_t)((ch >= 'A' && ch <= 'Z') ? ch + 32 : ch); }
    else if (!strcmp(n,"toupper")||!strcmp(n,"_toupper")){ int ch = (int)A(c,0) & 0xFF; r = (uint32_t)((ch >= 'a' && ch <= 'z') ? ch - 32 : ch); }
    /* --- ctype family -----------------------------------------------------
     * Same class of bug as `tolower`, one level worse: these were
     * UNIMPLEMENTED, so win32_call's default `r = 0` answered *every*
     * character with "not a space" / "not a letter".  A parser that walks a
     * .con/.csv with `while (isspace(*p)) p++` then never skips a separator
     * and one that classifies a token with `isalpha` stops at the first
     * byte, so the parse produced nonsense strings instead of failing
     * loudly -- measured: the boot reached the settings/"General" parser and
     * handed garbage (0xff-filled, never-written) buffers on to the rest of
     * App::init.  All of these are __cdecl (nargs 0 in msvcp_args.h), so
     * nothing may be popped; the return value is the plain C truth value
     * (non-zero, not necessarily 1).  Locale-sensitive variants answer with
     * the C locale, which is what this runtime implements. */
    else if (w32_is_ctype(n)){
        int ch = (int)A(c,0);
        if (n[0]=='i' && n[1]=='s' && n[2]=='w') ch &= 0xFFFF;
        else                                     ch &= 0xFF;
        /* TiXmlBase::ReadName (0x0078464b) pede as classes ASCII DE VERDADE.
         * A tabela legacy (w32_ctype_mask(strict=0)) marca TODO caractere de
         * pontuacao com o bit ALNUM -- e ReadName continua o nome enquanto
         * `isalnum(c) || c=='_'||c=='-'||c=='.'||c==':'`.  Resultado medido:
         * `<map>` vira o nome "map>", `<name>` vira "name>", `<modes>` vira
         * "modes>" e os atributos viram `locid="..."` (o '=' e as aspas sao
         * "alnum").  O parser do .desc compara o nome do no' com literais via
         * _stricmp, entao NADA casa: o registro do mapa fica sem <name> e,
         * pior, sem NENHUM modo (rec+0x8c/0x90 vazio), que e' a lista que o
         * MapList::find 0x48d150 percorre.
         * A tabela NAO muda para os outros chamadores (o scanner de nome de
         * arquivo do engine depende dela -- ver o comentario de
         * w32_ctype_mask): so' as duas chamadas feitas DENTRO dos helpers
         * IsAlpha(0x7843ae)/IsAlnum(0x7843c3) do TiXml recebem a resposta
         * C-locale.  Os sites sao os enderecos de retorno dessas chamadas
         * (c->eip ja' apontou para o retorno: win32_call popa o ret antes).
         * Knob: READNAMEFIX=1 (DESLIGADO por padrao: com a correcao o parser do
         * .desc chega ao handler do <name>, que desreferencia o gerenciador de
         * strings [0x12a1d68] -- NULL nesta fase do boot -- e o scan de Levels
         * descarrilha em mods/bfheroes/Levels/Info/.desc; ver R59). */
        static int rn_on = -1;
        if (rn_on < 0){ const char *e = getenv("READNAMEFIX"); rn_on = (e && e[0] != '0'); }
        { extern int g_readname_fix_force;
          if ((rn_on || g_readname_fix_force) && (c->eip == 0x7843d2u || c->eip == 0x7843bdu)){
            int bit = w32_ctype_bit(n), v = 0;
            int is_alpha = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
            int is_alnum = is_alpha || (ch >= '0' && ch <= '9');
            if (ch >= 0x7F)            v = bit;      /* o guest responde 1 em >=0x7f */
            else if (bit == W32_ISALNUM) v = is_alnum ? bit : 0;
            else if (bit == W32_ISALPHA) v = is_alpha ? bit : 0;
            else                       v = w32_ctype_mask(ch, 1) & bit;
            r = (uint32_t)v;
          }
          else r = (uint32_t)(w32_ctype_mask(ch, w32_ctype_strict()) & w32_ctype_bit(n)); }
    }
    else if (!strcmp(n,"_CxxThrowException")){
        /* throw <obj>(info): MSVC's C++ throw.  This runtime has no unwinder
         * (no SEH dispatch through the lifted frames), so a real throw used
         * to fall through the stub, return, and leave the engine spinning
         * with the thrown object never caught.  Report WHAT is being thrown
         * and where.  BFH_THROWSTOP=1 also stops there (exit 73): the message
         * is usually the answer ("unable to open X") and a silent hang hides
         * it.  OFF by default -- returning from the stub is what the F2
         * harness gate measured, and the engine does survive it sometimes, so
         * the diagnostic must not change the default behaviour. */
        uint32_t obj = A(c,0), info = A(c,1);
        fprintf(stderr, "\n[cxx] _CxxThrowException(obj=0x%08x info=0x%08x) from 0x%08x\n", obj, info, c->eip);
        if (obj && mem_is_committed(obj)){
            uint32_t vt = MR32(obj);
            fprintf(stderr, "[cxx]   obj->vtbl=0x%08x", vt);
            for (uint32_t k = 1; k <= 4; k++)
                if (mem_is_committed(obj + 4u*k)) fprintf(stderr, " [%u]=%08x", k, MR32(obj + 4u*k));
            fprintf(stderr, "\n");
            /* std::exception keeps the message pointer in the second dword */
            uint32_t mp = mem_is_committed(obj + 4u) ? MR32(obj + 4u) : 0;
            if (mp && mem_is_committed(mp) && MR8(mp) >= 32 && MR8(mp) < 127){
                char msg[192]; int k = 0;
                for (; k < 191 && mem_is_committed(mp + (uint32_t)k) && MR8(mp + (uint32_t)k) >= 32; k++)
                    msg[k] = (char)MR8(mp + (uint32_t)k);
                msg[k] = 0;
                fprintf(stderr, "[cxx]   message = \"%s\"\n", msg);
            }
        }
        { extern void guest_backtrace(CPU*,int); guest_backtrace(c, 18); }
        if (getenv("BFH_THROWSTOP")){ fprintf(stderr, "[cxx] stopping (no unwinder in this runtime)\n"); r = 0; _exit(73); }
        r = 0; }
    else if (!strcmp(n,"??0exception@std@@QAE@XZ") || !strcmp(n,"??0exception@std@@QAE@ABQBD@Z")){
        /* std::exception ctor: the object is <vtbl><message ptr><...>.  The
         * engine constructs it right before the throw, so name the message
         * here as well (the throw itself may be inlined elsewhere). */
        uint32_t th = A(c,0), mp = 0;
        const char *how = !strcmp(n,"??0exception@std@@QAE@ABQBD@Z") ? "const char**" : "void";
        if (!strcmp(n,"??0exception@std@@QAE@ABQBD@Z") && A(c,1) && mem_is_committed(A(c,1)))
            mp = MR32(A(c,1));
        fprintf(stderr, "[cxx] exception ctor(%s) this=0x%08x msg=0x%08x", how, th, mp);
        if (mp && mem_is_committed(mp) && MR8(mp) >= 32 && MR8(mp) < 127){
            char msg[192]; int k = 0;
            for (; k < 191 && mem_is_committed(mp + (uint32_t)k) && MR8(mp + (uint32_t)k) >= 32; k++)
                msg[k] = (char)MR8(mp + (uint32_t)k);
            msg[k] = 0;
            fprintf(stderr, " \"%s\"", msg);
        }
        fprintf(stderr, "\n");
        r = th; }
    else if (!strcmp(n,"_isctype")){
        /* int _isctype(int c, int mask) */
        r = (uint32_t)(w32_ctype_mask((int)A(c,0) & 0xFF, w32_ctype_strict()) & (int)A(c,1));
    }
    else if (!strcmp(n,"_errno")){
        /* int *_errno(void): CPython's errno macro is `(*_errno())`, so the
         * game's python code reads and clears a guest cell on every failing
         * file/socket call.  It was UNIMPLEMENTED, i.e. a NULL it then wrote
         * through.  A real 4-byte cell in the runtime's scratch keeps the
         * reads and writes consistent. */
        mem_commit(0x0F0E0000u, 4); r = 0x0F0E0000u; }
    else if (!strcmp(n,"memchr")){
        /* void *memchr(const void *s, int c, size_t n): CPython's string and
         * sre code call it on every scan; UNIMPLEMENTED returned 0, which reads
         * as "not found" wherever the byte IS present.  Measured as the last
         * call before the bf2 import chain stopped (import copy_reg ->
         * memchr from 0x708627b3 -> nothing). */
        uint32_t s = A(c,0), ch = A(c,1) & 0xFFu, len = A(c,2);
        r = 0;
        if (s && len){
            for (uint32_t i = 0; i < len; i++){
                if (!mem_is_committed(s + i)) break;
                if (MR8(s + i) == ch){ r = s + i; break; } } } }
    else if (!strcmp(n,"memrchr")){
        uint32_t s = A(c,0), ch = A(c,1) & 0xFFu, len = A(c,2);
        r = 0;
        if (s && len){
            for (uint32_t i = len; i-- > 0;){
                if (!mem_is_committed(s + i)) break;
                if (MR8(s + i) == ch){ r = s + i; break; } } } }
    else if (!strcmp(n,"_tzset")){
        /* void _tzset(void): CPython's time module calls it once at import to
         * fill _timezone/_daylight; the runtime is UTC-3 by the game's clock. */
        tzset(); r = 0; }
    else if (!strcmp(n,"_ftime")){
        /* void _ftime(struct _timeb *tp): {time_t time; u16 millitm; s16 tz; s16 dst} */
        uint32_t p = A(c,0);
        if (p && mem_is_committed(p + 7u)){
            struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
            mem_commit(p, 8);
            MR32(p + 0u) = (uint32_t)ts.tv_sec;
            *(uint16_t *)(g_mem + p + 4u) = (uint16_t)(ts.tv_nsec / 1000000);
            *(uint16_t *)(g_mem + p + 6u) = 0;
            r = 0; } else r = 0xFFFFFFFFu; }
    else if (!strcmp(n,"isleadbyte")||!strcmp(n,"_isleadbyte")){ r = 0; }
    else if (!strcmp(n,"_stricmp")||!strcmp(n,"stricmp")||!strcmp(n,"_strcmpi")){
        uint32_t pa = A(c,0), pb = A(c,1); int res = 0;
        if (pa && pb && mem_is_committed(pa) && mem_is_committed(pb)){
            for (;;){ int ca = MR8(pa), cb = MR8(pb);
                if (ca >= 'A' && ca <= 'Z') ca += 32;
                if (cb >= 'A' && cb <= 'Z') cb += 32;
                if (ca != cb){ res = ca - cb; break; }
                if (!ca) break;
                pa++; pb++; }
        } else if (pa != pb) res = (pa < pb) ? -1 : 1;
        r = (uint32_t)res; }
    else if (!strcmp(n,"_strnicmp")||!strcmp(n,"strnicmp")){
        uint32_t pa = A(c,0), pb = A(c,1), n2 = A(c,2); int res = 0;
        if (pa && pb && mem_is_committed(pa) && mem_is_committed(pb)){
            while (n2--){ int ca = MR8(pa), cb = MR8(pb);
                if (ca >= 'A' && ca <= 'Z') ca += 32;
                if (cb >= 'A' && cb <= 'Z') cb += 32;
                if (ca != cb){ res = ca - cb; break; }
                if (!ca) break;
                pa++; pb++; }
        } else if (pa != pb) res = (pa < pb) ? -1 : 1;
        r = (uint32_t)res; }
    else if (!strcmp(n,"strcpy_s")||!strcmp(n,"_strcpy_s")){
        /* errno_t strcpy_s(char *dst, size_t n, const char *src) */
        uint32_t dst = A(c,0), n2 = A(c,1), src = A(c,2);
        r = 22;                                   /* EINVAL */
        if (dst && src && mem_is_committed(dst) && mem_is_committed(src)){
            uint32_t len = 0; while (mem_is_committed(src + len) && MR8(src + len)) len++;
            if (n2 == 0 || len + 1u > n2) r = 34;      /* ERANGE */
            else { memcpy(g_mem + dst, g_mem + src, len + 1u); r = 0; }
        } }
    /* `strncpy_s` is NOT here on purpose: it used to be in this no-op branch
     * (`strcat_s || strncpy_s -> return 0`), which copied nothing and reported
     * success -- the connect datagram assembler 0x82b82f filled its 4/32/32-byte
     * fields with stack garbage and that is what went on the wire (card
     * t_29368737, R70_EVIDENCIA.md §2).  It is implemented in win32.c now and
     * never reaches this second-round layer. */
    else if (!strcmp(n,"strcat_s")){ r = 0; }
    else if (!strcmp(n,"_time64")){ uint32_t p = A(c,0); time_t t = time(0);
        /* __time64_t is returned in EDX:EAX (MSVC9 __time64_t is 64-bit even in
         * a 32-bit build).  This branch only ever set EAX, so every caller that
         * keeps the pair -- the front end's Hello handler does
         * `mov [ebp-8],eax; mov [ebp-4],edx` and then hands &that to
         * _gmtime64 -- got a 64-bit time whose high half was whatever the last
         * call left in EDX (measured: 0x13146E7D, a heap pointer).  gmtime_r
         * then rejects the value, the tm stays zeroed, and the client's local
         * time prints as JAN-01-1900 with a 56-year "Time Difference".
         * Card t_b402c487 (muro B) -- the whole clock is one clock now. */
        if (p && mem_is_committed(p)){ MR32(p) = (uint32_t)t; MR32(p+4) = (uint32_t)((uint64_t)(int64_t)t >> 32); }
        r = (uint32_t)t; c->edx = (uint32_t)((uint64_t)(int64_t)t >> 32);
        { static int on = -1;
          if (on < 0) on = getenv("CLOCKLOG") ? 1 : 0;
          if (on) fprintf(stderr, "[clock] _time64 -> %lld (edx:edx=%08x)\n",
                          (long long)t, c->edx); } }
    else if (!strcmp(n,"_time32")||!strcmp(n,"time")){ uint32_t p = A(c,0); uint32_t t = (uint32_t)time(0);
        if (p && mem_is_committed(p)) MR32(p) = t;
        r = t; }
    else if (!strcmp(n,"GetThreadTimes")){
        uint32_t pc = A(c,1), pe = A(c,2), pk = A(c,3), pu = A(c,4);
        uint32_t ps[4]; ps[0]=pc; ps[1]=pe; ps[2]=pk; ps[3]=pu;
        for (int i = 0; i < 4; i++) if (ps[i] && mem_is_committed(ps[i])){ MR32(ps[i]) = 0; MR32(ps[i]+4) = 0; }
        r = 1; }
    else if (!strcmp(n,"GdiplusStartup")){
        /* the UI toolkit only needs a token for the boot; the renderer is
         * another card.  Return Ok with a token that lives in scratch. */
        uint32_t ptok = A(c,0);
        if (getenv("GPDBG")){
            fprintf(stderr, "[gpdbg] GdiplusStartup eip=%08x ecx(this)=%08x ptok=%08x pin=%08x pout=%08x commited=%d\n",
                    c->eip, c->ecx, ptok, A(c,1), A(c,2), mem_is_committed(ptok));
            for (int k = 0; k < 8; k++) fprintf(stderr, "[gpdbg]   stk[%d]=%08x\n", k, MR32(c->esp + 4u*(uint32_t)k));
            if (ptok && mem_is_committed(ptok-0x50) && mem_is_committed(ptok+0x50)){
                fprintf(stderr, "[gpdbg]   mem[%08x-0x50..+0x40]:\n", ptok);
                for (int k = -0x50; k < 0x40; k += 16)
                    fprintf(stderr, "[gpdbg]   %08x: %08x %08x %08x %08x\n", ptok + (uint32_t)k,
                            MR32(ptok+(uint32_t)k), MR32(ptok+(uint32_t)k+4), MR32(ptok+(uint32_t)k+8), MR32(ptok+(uint32_t)k+12));
            }
        }
        if (ptok && mem_is_committed(ptok)){
            /* The engine keeps the GDI+ token INLINE in a member and later
             * treats that member as a pointer to a polymorphic object
             * (`mov ecx,[esi+0x10]; mov eax,[ecx]; call [eax+0x40]` in the
             * destructor at 0x40b01a) -- measured: ptok=0x100e5cb0 and the
             * crash was an indirect call to 0 through a vptr that held our
             * old constant 0x0F050000.  Hand out a real stub OBJECT so the
             * virtual call lands somewhere harmless. */
            uint32_t tok = com_new_stub_table();
            MR32(ptok) = tok ? tok : 0x0F050000u;
            if (getenv("GPDBG")) fprintf(stderr, "[gpdbg] token obj=%08x written at %08x\n", tok, ptok);
        }
        r = 0; }
    else if (!strcmp(n,"GdiplusShutdown")) r = 0;
    else if (!strcmp(n,"SystemParametersInfoA")){
        /* only used with SPI_SETFOREGROUNDLOCKTIMEOUT-style calls in the launch
         * path; report success and do nothing. */
        r = 1; }
    /* --- Dice MemoryDll + libc bits the game's main touches --- */
    else if (!strcmp(n,"?bf_malloc@memory@hfe@dice@@YAPAXIH@Z")){ extern uint32_t gheap_alloc(int,uint32_t,int);
        r = gheap_alloc(1, A(c,0), 1);
        { static int dbg=-1; static unsigned long long nn=0;
          if(dbg<0) dbg=getenv("DMALLOC")?1:0;
          if(dbg && (nn++ < 20)) fprintf(stderr,"[dmalloc] bf_malloc(%u, heap=%u) = %08x (from %08x)\n",
                                         A(c,0), A(c,1), r, c->eip); } }
    else if (strstr(n,"bf_free")) { r = 0; }
    /* --- MSVCR90's C heap: the guest's allocator here is the bump arena
     * (bfh_stubs.c), so malloc family allocates from it.  Without malloc the
     * exe's own operator new (0x867bb1 calls the import) got NULL and every
     * object the engine built after WinMain lived at address 0: the settings
     * path then made virtual calls through vtable slots read from NULL
     * (`target=0x00000000 return=0x008605c2`).  A size header in front of the
     * block makes realloc possible; free is a no-op (the arena is never
     * reused, and a pointer from bf_malloc must not be unmapped either). */
    else if (!strcmp(n,"malloc")){ extern uint32_t gheap_alloc(int,uint32_t,int);
        uint32_t sz = A(c,0); uint32_t p = gheap_alloc(1, sz + 8u, 1);
        if (p){ MR32(p) = sz; r = p + 8u; } else r = 0;
        { static int ml=-1; if(ml<0) ml=getenv("MALLOG")?1:0;
          if (ml) fprintf(stderr,"[malloc] %u -> %08x (eip=%08x)\n", sz, r, c->eip); } }
    else if (!strcmp(n,"calloc")){ extern uint32_t gheap_alloc(int,uint32_t,int);
        uint32_t cnt = A(c,0), sz = A(c,1);
        uint32_t tot = (sz && cnt > 0xFFFFFFFFu / sz) ? 0xFFFFFFFFu : cnt * sz;
        uint32_t p = gheap_alloc(1, tot + 8u, 1);
        if (p){ MR32(p) = tot; r = p + 8u; } else r = 0; }
    else if (!strcmp(n,"free")){ r = 0; }
    else if (!strcmp(n,"realloc")){ extern uint32_t gheap_alloc(int,uint32_t,int);
        uint32_t old = A(c,0), want = A(c,1);
        if (!old) { uint32_t p = gheap_alloc(1, want + 8u, 1); if (p){ MR32(p)=want; r = p + 8u; } }
        else { uint32_t osz = mem_is_committed(old - 8u) ? MR32(old - 8u) : 0u;
               uint32_t p = gheap_alloc(1, want + 8u, 1);
               if (p){ MR32(p) = want; memcpy(g_mem + p + 8u, g_mem + old,
                                              osz < want ? osz : want); r = p + 8u; } } }
    else if (!strcmp(n,"strstr")){
        uint32_t p=A(c,0), q=A(c,1);
        if (getenv("STRDBG")){
            static int n_=0;
            if (n_<12){
                n_++;
                fprintf(stderr,"[strdbg] strstr p=0x%08x q=0x%08x pck=%d qck=%d ebp=0x%08x esp=0x%08x eip=0x%08x\n",
                        p,q,p?mem_is_committed(p):-1,q?mem_is_committed(q):-1,c->ebp,c->esp,c->eip);
                if (p) fprintf(stderr,"[strdbg]   p bytes: %02x %02x %02x %02x | %.40s\n",
                        g_mem[p],g_mem[p+1],g_mem[p+2],g_mem[p+3],
                        (p&&mem_is_committed(p))?(const char*)(g_mem+p):"(uncommitted)");
                if (q) fprintf(stderr,"[strdbg]   q bytes: %.40s\n",(const char*)(g_mem+q));
                if (n_<=1){
                    uint32_t s = c->esp & ~3u;
                    fprintf(stderr,"[strdbg]   stack dump from 0x%08x:\n", s);
                    for (int k=-8;k<24;k++)
                        fprintf(stderr,"[strdbg]   %08x: %08x\n", s+4*k, MR32(s+4*(uint32_t)k));
                }
            } }
        if (getenv("W32LOG") && p && q && mem_is_committed(p) && mem_is_committed(q))
            fprintf(stderr,"  strstr(\"%.160s\", \"%.40s\")\n", (const char*)(g_mem+p), (const char*)(g_mem+q));
        if (p && q && mem_is_committed(p) && mem_is_committed(q)){
            const char *s = strstr((const char*)(g_mem+p), (const char*)(g_mem+q));
            r = s ? (uint32_t)(s - (const char*)g_mem) : 0;
            /* No force-pass: the launch check must see the REAL command line,
             * which now comes from _acmdln (win32.c binds it to g_cmdline). */
            if (!r && q && mem_is_committed(q) && !strcmp((const char*)(g_mem+q), "+sessionId")){
                fprintf(stderr,"  strstr: \"+sessionId\" NOT FOUND in lpCmdLine=0x%08x \"%.60s\""
                               " (acmdln@0x0F020020=0x%08x, g_cmdline=%08x)\n",
                        p, (p && mem_is_committed(p)) ? (const char*)(g_mem+p) : "(uncommitted)",
                        mem_is_committed(0x0F020020u) ? MR32(0x0F020020u) : 0u, win32_g_cmdline());
                { uint32_t g = win32_g_cmdline();
                  if (g && mem_is_committed(g + 40)){ /* diag */
                      fprintf(stderr,"  strstr: g_cmdline bytes: \"%.44s\"\n", (const char*)(g_mem+g)); } }
            }
        } }
    else if (!strcmp(n,"_ismbblead")) r = 0;
    else if (!strcmp(n,"GetLocalTime")||!strcmp(n,"GetSystemTime")){
        /* Card t_b402c487 (muro B): this was a hardcoded 2026-08-24 12:00 (with
         * dwDayOfWeek/dwMilliseconds left 0), which is neither "now" nor
         * consistent with the same run's time()/_time64/GetTickCount.  Real
         * clock, same base as GetSystemTimeAsFileTime. */
        uint32_t p=A(c,0);
        if(p){
            struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
            struct tm tmv; time_t t = (time_t)ts.tv_sec;
            if (!strcmp(n,"GetSystemTime")) gmtime_r(&t,&tmv); else localtime_r(&t,&tmv);
            mem_commit(p,16); memset(g_mem+p,0,16);
            MR16(p+0u)=(uint16_t)(tmv.tm_year+1900); MR16(p+2u)=(uint16_t)(tmv.tm_mon+1);
            MR16(p+4u)=(uint16_t)tmv.tm_wday;        MR16(p+6u)=(uint16_t)tmv.tm_mday;
            MR16(p+8u)=(uint16_t)tmv.tm_hour;        MR16(p+10u)=(uint16_t)tmv.tm_min;
            MR16(p+12u)=(uint16_t)tmv.tm_sec;        MR16(p+14u)=(uint16_t)(ts.tv_nsec/1000000L);
            { static int on = -1;
              if (on < 0) on = getenv("CLOCKLOG") ? 1 : 0;
              if (on) fprintf(stderr, "[clock] %s -> %04d-%02d-%02d %02d:%02d:%02d.%03d\n", n,
                              tmv.tm_year+1900, tmv.tm_mon+1, tmv.tm_mday, tmv.tm_hour,
                              tmv.tm_min, tmv.tm_sec, (int)(ts.tv_nsec/1000000L)); } }
        r=0; }
    else if (!strcmp(n,"SystemTimeToTzSpecificLocalTime")){
        /* (card t_7ed88b2a) BOOL SystemTimeToTzSpecificLocalTime(
         *     const TIME_ZONE_INFORMATION *lpTimeZoneInformation,
         *     const SYSTEMTIME *lpUniversalTime, LPSYSTEMTIME lpLocalTime);
         * Three arguments, __stdcall.  gen/all2/impargs.c records **nargs=0**
         * for this import (the generator reads argument counts from the DLL's
         * epilogue and KERNEL32 exports forwarders, so it has nothing to read),
         * which means the `c->esp += 4*imp_nargs_fix(n,e)` at the end of
         * win32_call pops NOTHING: this handler has to pop the 12 bytes itself
         * or the caller's frame drifts 12 bytes per call.
         *
         * The engine asks this while initialising the level's time of day
         * (measured: first call from 0x004854c6, right after the world load
         * started).  Answer real local time -- the same clock GetLocalTime and
         * GetSystemTimeAsFileTime already use -- so the guest's time of day and
         * its FESL clock stay consistent.  A non-NULL lpTimeZoneInformation is
         * ignored: this container runs in one zone, and answering the host zone
         * is a real conversion instead of a silent failure. */
        uint32_t pin = A(c,1), pout = A(c,2);
        r = 0;
        if (pin && pout && mem_is_committed(pin + 15u)){
            struct tm st; time_t t; struct tm lt;
            memset(&st, 0, sizeof st);
            st.tm_year = (int)MR16(pin + 0u) - 1900;
            st.tm_mon  = (int)MR16(pin + 2u) - 1;
            st.tm_mday = (int)MR16(pin + 6u);
            st.tm_hour = (int)MR16(pin + 8u);
            st.tm_min  = (int)MR16(pin + 10u);
            st.tm_sec  = (int)MR16(pin + 12u);
            st.tm_isdst = 0;
            t = timegm(&st);                      /* the input is UTC */
            if (t != (time_t)-1){
                localtime_r(&t, &lt);
                mem_commit(pout, 16); memset(g_mem + pout, 0, 16);
                MR16(pout + 0u) = (uint16_t)(lt.tm_year + 1900);
                MR16(pout + 2u) = (uint16_t)(lt.tm_mon + 1);
                MR16(pout + 4u) = (uint16_t)lt.tm_wday;
                MR16(pout + 6u) = (uint16_t)lt.tm_mday;
                MR16(pout + 8u) = (uint16_t)lt.tm_hour;
                MR16(pout + 10u) = (uint16_t)lt.tm_min;
                MR16(pout + 12u) = (uint16_t)lt.tm_sec;
                MR16(pout + 14u) = MR16(pin + 14u);      /* milliseconds pass through */
                r = 1;
                { static int on = -1;
                  if (on < 0) on = getenv("CLOCKLOG") ? 1 : 0;
                  if (on) fprintf(stderr, "[clock] SystemTimeToTzSpecificLocalTime %04d-%02d-%02d"
                                          " %02d:%02d UTC -> %04d-%02d-%02d %02d:%02d local\n",
                                  (int)MR16(pin), (int)MR16(pin + 2u), (int)MR16(pin + 6u),
                                  (int)MR16(pin + 8u), (int)MR16(pin + 10u),
                                  lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday,
                                  lt.tm_hour, lt.tm_min); } }
        }
        c->esp += 12u;                            /* nargs=0 in the table: see above */
    }
    else if (!strcmp(n,"_difftime64") || !strcmp(n,"_difftime32")){
        /* double _difftime64(__time64_t t1, __time64_t t2): two 64-bit args on
         * the guest stack, result in ST(0).  Unimplemented it returned with
         * ST(0) untouched, so the FESL client's "Time Difference (Seconds)" was
         * whatever the previous x87 expression left behind -- measured
         * -1769086113 s (1970-11-01) against curTime=Nov-22-2026, i.e. a
         * 56-year clock disagreement inside the handshake. */
        int64_t t1 = (int64_t)(((uint64_t)MR32(c->esp + 4u) << 32) | (uint64_t)MR32(c->esp));
        int64_t t2 = (int64_t)(((uint64_t)MR32(c->esp + 12u) << 32) | (uint64_t)MR32(c->esp + 8u));
        double d = difftime((time_t)t1, (time_t)t2);
        FPUSH(d); r = 0;
        { static int on = -1;
          if (on < 0) on = getenv("CLOCKLOG") ? 1 : 0;
          if (on) fprintf(stderr, "[clock] _difftime64(%lld, %lld) -> %.0f s\n",
                          (long long)t1, (long long)t2, d); } }
    /* --- copy protection / anti-debug: return failure --- */
    else if (!strcmp(n,"CreateToolhelp32Snapshot")) r=0xFFFFFFFFu;
    else if (!strcmp(n,"Process32First")||!strcmp(n,"Process32Next")) r=0;
    else if (!strcmp(n,"IsDebuggerPresent")) r=0;
    /* --- resources --- */
    else if (!strcmp(n,"FindResourceA")) r = res_find(A(c,1), A(c,2), 0);
    else if (!strcmp(n,"FindResourceW")) r = res_find(A(c,1), A(c,2), 1);
    else if (!strcmp(n,"LoadResource"))  r = A(c,1);            /* pass the HRSRC through */
    else if (!strcmp(n,"LockResource"))  r = res_data(A(c,0));
    else if (!strcmp(n,"SizeofResource"))r = res_size(A(c,1));
    else if (!strcmp(n,"FreeResource"))  r = 1;
    else if (!strcmp(n,"GetSystemInfo")){
        uint32_t p=A(c,0); if(p){ mem_commit(p,36); memset(g_mem+p,0,36);
            MR32(p+4)=4096; MR32(p+20)=10; MR32(p+32)=0x000006d8; } r=0; }
    else if (!strcmp(n,"GlobalMemoryStatus")){
        uint32_t p=A(c,0); if(p){ mem_commit(p,32); memset(g_mem+p,0,32);
            MR32(p)=32; MR32(p+4)=50; MR32(p+8)=0x40000000u; MR32(p+12)=0x20000000u; } r=0; }
    else if (!strcmp(n,"IsBadReadPtr")||!strcmp(n,"IsBadWritePtr")||!strcmp(n,"IsBadCodePtr")) r=0;
    else if (!strcmp(n,"vsprintf_s") || !strcmp(n,"_vsprintf_s")){
        /* __cdecl (int, char *buf, size_t cap, const char *fmt, va_list) —
         * the call site pops its 16 bytes, so nargs must stay 0 (win32.c). */
        uint32_t o = A(c,0), cap = A(c,1), f = A(c,2), va = A(c,3);
        if (o && f && mem_is_committed(f) && cap > 0){
            mem_commit(o, cap);
            uint32_t w = guest_vformat(o, cap, (const char*)(g_mem+f), va);
            fprintf(stderr, "  [vsprintf_s] \"%s\"\n", (const char*)(g_mem+o));
            /* VSFMT=1: the format string, the call site and the first argument
             * words -- what names the code that builds a given string.
             * VSFMT=2: plus the guest stack trace of the formatter's caller. */
            { static int on = -1;
              if (on < 0) on = getenv("VSFMT") ? atoi(getenv("VSFMT")) : 0;
              if (on) fprintf(stderr, "    [vsfmt] site=0x%08x fmt=\"%s\" cap=%u a0=%08x a1=%08x a2=%08x a3=%08x\n",
                              c->eip, (const char*)(g_mem+f), cap,
                              va && mem_is_committed(va) ? MR32(va) : 0u,
                              va && mem_is_committed(va+4) ? MR32(va+4) : 0u,
                              va && mem_is_committed(va+8) ? MR32(va+8) : 0u,
                              va && mem_is_committed(va+12) ? MR32(va+12) : 0u);
              if (on >= 2 && w && w < 12){ void guest_backtrace(CPU*, int); guest_backtrace(c, 12); } }
            r = w;
        } else r = (uint32_t)-1; }
    /* ---- MSVCR90 printf family + the CRT holes in SwiffPlayer's path --------
     * Measured call sites (SwiffPlayer.dll, base 0x70500000) and all __cdecl,
     * so the lifted call site pops the arguments and nargs stays 0 here:
     *   _vsnprintf 0x7058754a (the movie's log/format helper, buf 500 chars)
     *   _snprintf  0x70578912 (buf 15, "instance%d")
     *   sprintf    0x7056eda9 (buf, "%d", value)
     *   _gcvt      0x7056d0cd (double, 30, static buf) -> the digits the text
     *                          layout then walks character by character
     * UNIMPLEMENTED they returned 0 and never wrote the buffer, so every label
     * the movie built came out empty. */
    else if (!strcmp(n,"_vsnprintf") || !strcmp(n,"_vsnprintf_l") || !strcmp(n,"vsnprintf")){
        r = gp_to_guest(A(c,0), A(c,1), A(c,2), A(c,3), 1, "_vsnprintf");
        txt_dbg(c->eip, A(c,0), "_vsnprintf"); }
    else if (!strcmp(n,"_snprintf") || !strcmp(n,"_snprintf_l")){
        r = gp_to_guest(A(c,0), A(c,1), A(c,2), c->esp + 12u, 1, "_snprintf");
        txt_dbg(c->eip, A(c,0), "_snprintf"); }
    else if (!strcmp(n,"vsprintf"))
        r = gp_to_guest(A(c,0), 0xFFFFFFFFu, A(c,1), A(c,2), 0, "vsprintf");
    else if (!strcmp(n,"sprintf")){
        r = gp_to_guest(A(c,0), 0xFFFFFFFFu, A(c,1), c->esp + 8u, 0, "sprintf");
        txt_dbg(c->eip, A(c,0), "sprintf"); }
    else if (!strcmp(n,"printf")){
        /* int printf(const char *fmt, ...) -- __cdecl: the call site pops its
         * arguments, so nargs must stay 0 (win32.c).  The front end's own
         * logger is _time64 -> _localtime64 -> asctime -> printf("%s: %s"),
         * reached from 0x008ca355 once the net/thread phase starts; with this
         * UNIMPLEMENTED the text (and every Magma diagnostic printed this way)
         * never appeared.  The output goes to this runtime's stderr, which is
         * where the run's log is. */
        static uint32_t gbuf; if (!gbuf){ gbuf = 0x0F033400u; mem_commit(gbuf, 1100); }
        uint32_t w = gp_to_guest(gbuf, 0xFFFFFFFFu, A(c,0), c->esp + 4u, 0, "printf");
        { static int shown = 0;
          if (shown < 500){
              shown++;
              const char *t = (const char *)(g_mem + gbuf);
              fprintf(stderr, "[printf] %s", t);
              size_t l = strlen(t);
              if (!l || t[l-1] != '\n') fputc('\n', stderr);
              /* BTONPRINT=<substr> (card t_fc8f4cc3): the guest stack at the
               * first log line containing <substr>.  The engine's own log is a
               * printf, so this is the only place that names the code which
               * decided to shut the server down (it prints "Goodbye" right
               * before the session ends). */
              { static const char *bp = 0; static int got = 0;
                if (!got){ got = 1; bp = getenv("BTONPRINT"); }
                if (bp && *bp && strstr(t, bp)){ void guest_backtrace(CPU*, int);
                    fprintf(stderr, "[btprint] \"%s\":\n", bp); guest_backtrace(c, 40); } }
          } else if (shown == 500){ shown++; fputs("[printf] further output suppressed (500 lines)\n", stderr); } }
        r = w; }
    else if (!strcmp(n,"asctime")){
        /* char *asctime(const struct tm *): MSVC9 struct tm = nine ints, the
         * result is the 26-byte "Www Mmm dd hh:mm:ss yyyy\n".  The logger
         * above skips the first 11 chars and prints "hh:mm:ss", so an
         * uninitialised buffer shows up as a garbage timestamp. */
        uint32_t tp = A(c,0);
        static uint32_t ab; if (!ab){ ab = 0x0F033300u; mem_commit(ab, 32); }
        static const char *const wd[7] = { "Sun","Mon","Tue","Wed","Thu","Fri","Sat" };
        static const char *const mo[12] = { "Jan","Feb","Mar","Apr","May","Jun",
                                            "Jul","Aug","Sep","Oct","Nov","Dec" };
        int sec = 0, min = 0, hour = 0, mday = 1, mon = 0, year = 1900, wday = 0;
        if (tp && mem_is_committed(tp) && mem_is_committed(tp + 35u)){
            sec  = (int)MR32(tp + 0u);  min  = (int)MR32(tp + 4u);  hour = (int)MR32(tp + 8u);
            mday = (int)MR32(tp + 12u); mon  = (int)MR32(tp + 16u); year = (int)MR32(tp + 20u);
            wday = (int)MR32(tp + 24u);
        }
        if (wday < 0 || wday > 6) wday = 0;
        if (mon < 0 || mon > 11) mon = 0;
        if (sec < 0 || sec > 59) sec = 0;
        if (min < 0 || min > 59) min = 0;
        if (hour < 0 || hour > 23) hour = 0;
        if (mday < 1 || mday > 31) mday = 1;
        snprintf((char *)(g_mem + ab), 32, "%s %s %2d %02d:%02d:%02d %d\n",
                 wd[wday], mo[mon], mday, hour, min, sec, year + 1900);
        r = ab; }
    else if (!strcmp(n,"_gcvt")){
        /* char *_gcvt(double value, int ndigit, char *buffer): ndigit
         * significant digits, %g layout.  The caller (0x1006d0d2) then walks
         * the result with strlen and drops a trailing '.'. */
        double v = MRF64(c->esp); int nd = (int)MR32(c->esp + 8u); uint32_t buf = MR32(c->esp + 12u);
        char tmp[80];
        if (nd <= 0 || nd > 40) nd = 15;
        snprintf(tmp, sizeof tmp, "%.*g", nd, v);
        { uint32_t l = (uint32_t)strlen(tmp);
          if (buf && mem_is_committed(buf)){ mem_commit(buf, l + 1u);
              memcpy(g_mem + buf, tmp, l); MR8(buf + l) = 0; } }
        { static int shown = 0;
          if (shown++ < 8) fprintf(stderr, "  [_gcvt] %.17g (%d digits) -> \"%s\"\n", v, nd, tmp); }
        r = buf; }
    else if (!strcmp(n,"_i64toa")){
        /* char *_i64toa(__int64 value, char *buffer, int radix) */
        uint32_t lo = A(c,0), hi = A(c,1), buf = A(c,2); int radix = (int)A(c,3);
        int64_t v = (int64_t)(((uint64_t)hi << 32) | lo);
        char tmp[80]; int k = 0;
        if (radix < 2 || radix > 36) radix = 10;
        { uint64_t u = (v < 0) ? (uint64_t)(-v) : (uint64_t)v;
          char rev[70]; int j = 0;
          do { unsigned d = (unsigned)(u % (uint64_t)radix); u /= (uint64_t)radix;
               rev[j++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); } while (u && j < 66);
          if (v < 0) tmp[k++] = '-';
          while (j) tmp[k++] = rev[--j];
        }
        tmp[k] = 0;
        if (buf && mem_is_committed(buf)){ mem_commit(buf, (uint32_t)k + 1u);
            memcpy(g_mem + buf, tmp, (size_t)k); MR8(buf + k) = 0; }
        r = buf; }
    else if (!strcmp(n,"mbstowcs")){
        /* size_t mbstowcs(wchar_t *dst, const char *src, size_t count)
         * (from 0x70583364: the movie widens an ANSI string, allocates
         * (len+1)*2 and converts; then push_back/resize below build the
         * per-glyph wstring).
         * Windows' default locale is "C", where a multibyte character IS one
         * byte with the same value -- NOT UTF-8.  Decoding UTF-8 here would
         * shrink the text and desynchronise every glyph index. */
        uint32_t dst = A(c,0), sp = A(c,1), cnt = A(c,2);
        uint32_t i = 0; r = 0;
        if (!sp || !mem_is_committed(sp)) r = 0xFFFFFFFFu;
        else {
            for (;;){
                if (i >= 0x00100000u){ r = 0xFFFFFFFFu; break; }
                if (!mem_is_committed(sp + i)){ r = 0xFFFFFFFFu; break; }
                { unsigned char ch = MR8(sp + i);
                  if (!ch){ if (dst && i + 1u <= cnt){ mem_commit(dst + 2u*i, 2); MR16(dst + 2u*i) = 0; }
                            r = i; break; }
                  if (dst){
                      if (dst && cnt && i + 1u >= cnt){ r = 0xFFFFFFFFu; break; }   /* no room */
                      mem_commit(dst + 2u*i, 2); MR16(dst + 2u*i) = (uint16_t)ch; }
                  i++; }
            }
        }
        { static int shown = 0;
          if (shown < 6 && dst && mem_is_committed(dst) && r != 0xFFFFFFFFu){
              char t[100]; uint32_t k2 = gp_w2a(t, sizeof t, dst);
              fprintf(stderr, "  [mbstowcs] %u bytes -> %u wchars \"%s\"%s\n",
                      i, k2, t, getenv("FMTDBG") ? "" : ""); shown++; } }
        txt_dbg(c->eip, sp, "mbstowcs"); }
    else if (!strcmp(n,"wcstombs_s")){
        /* (card t_7ed88b2a) errno_t wcstombs_s(size_t *pReturnValue, char *mbstr,
         *     size_t sizeInBytes, const wchar_t *wcstr, size_t count);
         * Five arguments, __cdecl -- RendDX9 calls it at 0x701ef52d to render
         * the HUD's date/clock (the vsprintf_s of "20261125"/"143855" right
         * before it is the same feature).
         * gen/rdx/impargs.c records **7** for it, which would pop 28 bytes of a
         * 20-byte frame; imp_nargs_fix() forces the cdecl 0 (see win32.c).
         * Conversion follows the CRT's "C" locale: one wchar_t == one byte with
         * that value, so a date never shrinks or doubles. */
        uint32_t pret = A(c,0), mb = A(c,1), sz = A(c,2), wcs = A(c,3), cnt = A(c,4);
        uint32_t i = 0, w = 0, need = 0;
        r = 0;
        if (!wcs || !mem_is_committed(wcs)){
            if (pret){ mem_commit(pret, 4); MR32(pret) = 0; }
            r = 22u;                                  /* EINVAL */
        } else if (cnt == 0u){
            if (pret){ mem_commit(pret, 4); MR32(pret) = 0; }
            r = 22u;                                  /* EINVAL */
        } else {
            /* first pass: how many bytes (including the terminator) it needs */
            while (w < cnt && i < 0x00100000u){
                uint16_t ch;
                if (!mem_is_committed(wcs + 2u*w)) break;
                ch = MR16(wcs + 2u*w);
                if (!ch){ need = i + 1u; break; }
                i++;
                need = i + 1u;
                w++;
            }
            if (mb && sz){
                uint32_t k = 0;
                for (w = 0; w < cnt && w < 0x00100000u; w++){
                    uint16_t ch;
                    if (!mem_is_committed(wcs + 2u*w)) break;
                    ch = MR16(wcs + 2u*w);
                    if (!ch) break;
                    if (k + 1u >= sz) break;          /* no room for more + NUL */
                    mem_commit(mb + k, 1);
                    MR8(mb + k) = (uint8_t)(ch & 0xffu);
                    k++;
                }
                mem_commit(mb + k, 1);
                MR8(mb + k) = 0;
                if (pret){ mem_commit(pret, 4); MR32(pret) = k + 1u; }
                r = (k + 1u < need && need > sz) ? 34u : 0u;   /* ERANGE */
            } else if (pret){ mem_commit(pret, 4); MR32(pret) = need; r = 0; }
        }
        { static int shown = 0;
          if (shown < 4 && mb && mem_is_committed(mb)){
              char t[80]; uint32_t k2 = 0;
              while (k2 + 1u < sizeof t && mem_is_committed(mb + k2) && MR8(mb + k2)){ t[k2] = (char)MR8(mb + k2); k2++; }
              t[k2] = 0;
              fprintf(stderr, "  [wcstombs_s] size=%u count=%u -> \"%s\" (ret=%u) %s\n",
                      sz, cnt, t, r, r ? "ERANGE" : "OK"); shown++; } } }
    else if (!strcmp(n,"ldiv")){
        /* div_t ldiv(long numer, long denom): an 8-byte struct returned in
         * EAX:EDX (quot, rem) -- the guest stores both straight away. */
        int32_t a2 = (int32_t)A(c,0), b2 = (int32_t)A(c,1);
        if (!b2){ fprintf(stderr, "  [ldiv] division by zero (%d/0) -> quot=0 rem=0\n", a2);
                  c->edx = 0; r = 0; }
        else { int32_t q = (a2 == (int32_t)0x80000000 && b2 == -1) ? a2 : a2 / b2;
               int32_t rm = (a2 == (int32_t)0x80000000 && b2 == -1) ? 0 : a2 % b2;
               c->edx = (uint32_t)rm; r = (uint32_t)q;
               { static int shown = 0;
                 if (shown++ < 6) fprintf(stderr, "  [ldiv] %d / %d -> quot=%d rem=%d\n", a2, b2, q, rm); } } }
    else if (!strcmp(n,"_localtime64") || !strcmp(n,"_gmtime64")){
        /* struct tm *_localtime64(const __time64_t *timer).  The movie's Date
         * object formats dates ("%04d-%02d-%02d"), and with this import
         * UNIMPLEMENTED the buffer stayed uninitialised -- the run printed
         * "1900-134217702300" as a date.  MSVC9 struct tm = nine ints. */
        uint32_t tp = A(c,0); int64_t t = 0;
        if (tp && mem_is_committed(tp + 7u))
            t = (int64_t)(((uint64_t)MR32(tp + 4u) << 32) | (uint64_t)MR32(tp));
        { time_t tt = (time_t)t; struct tm tmv;
          memset(&tmv, 0, sizeof tmv);
          if (!strcmp(n,"_gmtime64")){ if (!gmtime_r(&tt, &tmv)) memset(&tmv,0,sizeof tmv); }
          else if (!localtime_r(&tt, &tmv)) memset(&tmv, 0, sizeof tmv);
          static uint32_t slots[4]; static int si = 0;
          uint32_t p = slots[si & 3];
          if (!p){ p = 0x0F032000u + (uint32_t)(si & 3) * 0x40u; slots[si & 3] = p; }
          si++;
          mem_commit(p, 40); memset(g_mem + p, 0, 40);
          MR32(p + 0u) = (uint32_t)tmv.tm_sec;  MR32(p + 4u)  = (uint32_t)tmv.tm_min;
          MR32(p + 8u) = (uint32_t)tmv.tm_hour; MR32(p + 12u) = (uint32_t)tmv.tm_mday;
          MR32(p + 16u) = (uint32_t)tmv.tm_mon; MR32(p + 20u) = (uint32_t)(tmv.tm_year);
          MR32(p + 24u) = (uint32_t)tmv.tm_wday;MR32(p + 28u) = (uint32_t)tmv.tm_yday;
          MR32(p + 32u) = (uint32_t)tmv.tm_isdst;
          { static int shown = 0;
            if (shown++ < 6)
                fprintf(stderr, "  [%s] t=%lld -> %04d-%02d-%02d %02d:%02d:%02d\n",
                        n, (long long)t, tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                        tmv.tm_hour, tmv.tm_min, tmv.tm_sec); }
          r = p; } }
    else if (!strcmp(n,"wvsprintfA")){        /* (lpOut, lpFmt, arglist) */
        uint32_t o = A(c,0), f = A(c,1), va = A(c,2);
        r = (o && f && mem_is_committed(f)) ? guest_vformat(o, 1025u, (const char *)(g_mem + f), va) : 0; }
    else if (!strcmp(n,"wsprintfA")){         /* cdecl (lpOut, lpFmt, ...) */
        uint32_t o = A(c,0), f = A(c,1);
        r = (o && f && mem_is_committed(f)) ? guest_vformat(o, 1025u, (const char *)(g_mem + f), c->esp + 8u) : 0; }
    else if (!strcmp(n,"GetThreadPriority")) r = 0;            /* THREAD_PRIORITY_NORMAL */
    else if (!strcmp(n,"SetThreadPriority")) r = 1;
    else if (!strcmp(n,"GetTimeZoneInformation")) r = tz_info(A(c,0));
    else if (!strcmp(n,"GetDiskFreeSpaceExA")){
        /* (dir, &freeToCaller, &total, &totalFree), ULARGE_INTEGERs: the
         * volume that holds the saves.  RealCore's drive object (0x6FAEB3)
         * returns freeToCaller as a 64-bit value. */
        uint64_t fr = 0, tot = 0; r = disk_space(&fr, &tot);
        uint32_t pf = A(c,1), pt = A(c,2), pz = A(c,3);
        if (pf){ mem_commit(pf,8); MR32(pf)=(uint32_t)fr; MR32(pf+4)=(uint32_t)(fr>>32); }
        if (pt){ mem_commit(pt,8); MR32(pt)=(uint32_t)tot; MR32(pt+4)=(uint32_t)(tot>>32); }
        if (pz){ mem_commit(pz,8); MR32(pz)=(uint32_t)fr; MR32(pz+4)=(uint32_t)(fr>>32); } }
    else if (!strcmp(n,"GetDiskFreeSpaceA")){
        /* (root, &sectorsPerCluster, &bytesPerSector, &freeClusters, &totalClusters):
         * 4 KB clusters, both counts capped below 2 GB so 32-bit products
         * (the CRT's _getdiskfree, old game code) cannot overflow. */
        uint64_t fr = 0, tot = 0; r = disk_space(&fr, &tot);
        uint32_t cf = (uint32_t)((fr >> 12) > 0x7FFFFu ? 0x7FFFFu : (fr >> 12));
        uint32_t ct = (uint32_t)((tot >> 12) > 0x7FFFFu ? 0x7FFFFu : (tot >> 12));
        uint32_t q[4] = { 8u, 512u, cf, ct };
        for (int i = 0; i < 4; i++){ uint32_t pp = A(c, 1 + i); if (pp){ mem_commit(pp,4); MR32(pp) = q[i]; } } }
    else if (!strcmp(n,"DeleteObject")) r = 1;
    else if (!strcmp(n,"BeginPaint")){ uint32_t ps=A(c,1);
        if (ps){ mem_commit(ps,64); memset(g_mem+ps,0,64); } r = 0x00B20001u; }
    else if (!strcmp(n,"EndPaint")) r = 1;
    else if (!strcmp(n,"OutputDebugStringA")){ uint32_t p=A(c,0);
        if(p) fprintf(stderr,"[dbg] %s", (char*)(g_mem+p)); r=0; }
    else if (!strcmp(n,"timeBeginPeriod")||!strcmp(n,"timeEndPeriod")) r=0;
    else if (!strcmp(n,"timeGetTime")){ uint32_t host_ms(void); r = host_ms(); }
    else if (!strcmp(n,"timeSetEvent")){
        /* (uDelay, uResolution, lpTimeProc, dwUser, fuEvent) */
        uint32_t delay=A(c,0), proc=A(c,2), user=A(c,3), flags=A(c,4);
        uint32_t id=0;
        if (proc && !getenv("NOTIMER")){
            pthread_mutex_lock(&g_lock);
            if (!g_timer_running){
                g_timer_running = 1;
                pthread_t th2;
                if (pthread_create(&th2,0,timer_thread_main,0)==0) pthread_detach(th2);
                else g_timer_running = 0;
            }
            for (int i=0;i<MAXTIMER;i++){
                if (g_tm[i].due_us) continue;
                uint32_t us = delay ? delay*1000u : 1000u;
                g_tm[i].proc=proc; g_tm[i].user=user;
                g_tm[i].id = id = g_timer_next_id++;
                g_tm[i].period_us = (flags & 1u) ? us : 0u;
                g_tm[i].due_us = now_us() + us;
                break;
            }
            pthread_mutex_unlock(&g_lock);
            { static int sh2=0; if (sh2<3){ sh2++;
                fprintf(stderr,"  [timer] timeSetEvent %u ms, %s, callback 0x%08x\n",
                        delay, (flags&1u)?"periodic":"one-shot", proc); } }
        }
        r=id; }
    else if (!strcmp(n,"timeKillEvent")){
        uint32_t id=A(c,0);
        pthread_mutex_lock(&g_lock);
        for (int i=0;i<MAXTIMER;i++)
            if (g_tm[i].due_us && g_tm[i].id==id){ g_tm[i].due_us=0; break; }
        pthread_mutex_unlock(&g_lock);
        r=0; }
    else if (!strcmp(n,"timeGetDevCaps")){
        uint32_t p=A(c,0);
        if(p){ mem_commit(p,8); MR32(p)=1u; MR32(p+4)=1000000u; }
        r=0; }
    else if (!strcmp(n,"timeBeginPeriod")||!strcmp(n,"timeEndPeriod")) r=0;
    else if (!strcmp(n,"joyGetNumDevs")) r=0;
    /* --- REAL critical sections ---------------------------------------
     * With a no-op stub the GIL's fair sharing (it releases the lock every
     * 1024 Win32 calls) breaks mutual exclusion: a thread can lose the lock
     * while inside a critical section.                                  */
    else if (!strcmp(n,"InitializeCriticalSection")||
             !strcmp(n,"InitializeCriticalSectionAndSpinCount")){
        (void)cs_for(A(c,0)); r=1; }
    else if (!strcmp(n,"EnterCriticalSection")){
        pthread_mutex_t *m = cs_for(A(c,0));
        if (m){
            g_cs_enter++;
            if (pthread_mutex_trylock(m) != 0){
                g_cs_contended++;
                ts_set(TS_CS, A(c,0));
                { /* card t_8c35fc50: CSWAIT=<ms> nomeia a espera longa */
                  static long csw = -2;
                  if (csw == -2){ const char *e = getenv("CSWAIT"); csw = (e && *e) ? atol(e) : 0; }
                  struct timespec w0; clock_gettime(CLOCK_MONOTONIC, &w0);
                  guest_yield_begin();          /* release the GIL while waiting */
                  pthread_mutex_lock(m);
                  guest_yield_end();
                  if (csw > 0){
                      struct timespec w1; clock_gettime(CLOCK_MONOTONIC, &w1);
                      long ms = (long)(w1.tv_sec - w0.tv_sec) * 1000L + (w1.tv_nsec - w0.tv_nsec) / 1000000L;
                      if (ms >= csw){
                          size_t i = (size_t)(((char *)m - (char *)&g_cs[0].m) / (ptrdiff_t)sizeof g_cs[0]);
                          uint32_t k = (i < MAXCS) ? g_cs[i].key : 0u, ow = (i < MAXCS) ? g_cs[i].owner : 0u;
                          extern void guest_backtrace(CPU*, int);
                          fprintf(stderr, "[cs] ESPERA LONGA %ld ms: cs=%08x dono=%u (eu tid=%u,"
                                          " cs_depth=%d) -- pilha guest de quem espera:\n",
                                  ms, k, ow, (unsigned)cur_tid(c), tl_cs_depth);
                          guest_backtrace(c, 16); fflush(stderr);
                      } } }
            }
            tl_cs_depth++;
            cs_owned(m, cur_tid(c), +1);
        }
        r=1; }
    else if (!strcmp(n,"TryEnterCriticalSection")){
        pthread_mutex_t *m = cs_for(A(c,0));
        r=1;
        if (m){ if (pthread_mutex_trylock(m)==0){ tl_cs_depth++; cs_owned(m, cur_tid(c), +1); } else r=0; } }
    else if (!strcmp(n,"LeaveCriticalSection")){
        pthread_mutex_t *m = cs_for(A(c,0));
        if (m && tl_cs_depth > 0){ tl_cs_depth--; cs_owned(m, 0, -1); pthread_mutex_unlock(m); }
        r=1; }
    else if (!strcmp(n,"DeleteCriticalSection")) r=1;
    /* --- F5: the last one-shot UNIMPLEMENTED imports (see f5_* above) ---- */
    else if (!strcmp(n,"GlobalMemoryStatusEx") && !f5_group_off("A")){
        /* MEMORYSTATUSEX (64 B).  The renderer asks this at 0x7002a400 to
         * pick its texture quality; 0 = FALSE meant "no memory info". */
        uint32_t p=A(c,0);
        if (p && mem_is_committed(p+63u)){
            mem_commit(p,64); memset(g_mem+p,0,64);
            MR32(p+0u)  = 64u;                        /* dwLength          */
            MR32(p+4u)  = 37u;                        /* dwMemoryLoad (%)  */
            MR64(p+8u)  = 8ull  * 1024u*1024u*1024u;  /* ullTotalPhys      */
            MR64(p+16u) = 5ull  * 1024u*1024u*1024u;  /* ullAvailPhys      */
            MR64(p+24u) = 12ull * 1024u*1024u*1024u;  /* ullTotalPageFile  */
            MR64(p+32u) = 9ull  * 1024u*1024u*1024u;  /* ullAvailPageFile  */
            MR64(p+40u) = 0x7FFE0000ull;              /* ullTotalVirtual   */
            MR64(p+48u) = 0x40000000ull;              /* ullAvailVirtual   */
            MR64(p+56u) = 0ull;                       /* ullAvailExtended  */
            r=1; } else r=0; }
    else if (!strcmp(n,"GlobalAlloc") && !f5_group_off("B")){
        /* HGLOBAL de verdade (ver o bloco gh_* acima): GMEM_MOVEABLE devolve
         * um HANDLE que GlobalLock resolve para o bloco; GMEM_FIXED devolve o
         * proprio ponteiro, como no Windows.  GMEM_ZEROINIT e' honrado. */
        extern uint32_t gheap_alloc(int,uint32_t,int);
        uint32_t flags=A(c,0), sz=A(c,1);
        if (!sz) r = 0;
        else {
            uint32_t p = gheap_alloc(1, sz + 8u, 1);
            if (!p) r = 0;
            else {
                uint32_t d = p + 8u;
                GhEnt *g = gh_slot();
                MR32(p) = sz;
                if (flags & 0x0040u) memset(g_mem + d, 0, sz);   /* GMEM_ZEROINIT */
                if (g){
                    int mv = (flags & 0x0002u) != 0;             /* GMEM_MOVEABLE */
                    uint32_t h = mv ? (g_gh_next += 0x10u) : d;
                    g->h = h; g->data = d; g->size = sz; g->moveable = mv; g->used = 1;
                    r = h;
                } else r = d;                                    /* tabela cheia: ainda um bloco real */
            } } }
    else if (!strcmp(n,"GlobalLock") && !f5_group_off("B")){
        uint32_t h = A(c,0), p = A(c,0);
        GhEnt *g = gh_find(h);
        r = g ? g->data : ((p && mem_is_committed(p)) ? p : 0u); }
    else if (!strcmp(n,"GlobalUnlock") && !f5_group_off("B")) r = 0;   /* 0 == sucesso (NO_ERROR) */
    else if (!strcmp(n,"GlobalFree") && !f5_group_off("B")){
        GhEnt *g = gh_find(A(c,0));
        if (g){ g->used = 0; }
        r = 0; }                                                     /* a arena nao reusa */
    else if (!strcmp(n,"GlobalHandle") && !f5_group_off("B")){
        uint32_t p = A(c,0);
        for (int i = 0; i < GH_MAX; i++)
            if (g_gh[i].used && g_gh[i].data == p){ r = g_gh[i].h; break; }
        if (!r && p) r = p; }
    else if (!strcmp(n,"GlobalSize") && !f5_group_off("B")){
        GhEnt *g = gh_find(A(c,0));
        if (g) r = g->size;
        else { uint32_t p=A(c,0);
               r = (p && p > 8u && mem_is_committed(p-8u)) ? MR32(p-8u) : 0u; } }
    else if (!strcmp(n,"StringFromGUID2") && !f5_group_off("A")) r=(uint32_t)f5_guid_str(A(c,0),A(c,1),(int)A(c,2));
    else if (!strcmp(n,"InflateRect") && !f5_group_off("A")){
        uint32_t p=A(c,0); int dx=(int)A(c,1), dy=(int)A(c,2);
        if (p && mem_is_committed(p+15u)){
            MR32(p+0u)=(uint32_t)((int)MR32(p+0u)-dx);
            MR32(p+4u)=(uint32_t)((int)MR32(p+4u)-dy);
            MR32(p+8u)=(uint32_t)((int)MR32(p+8u)+dx);
            MR32(p+12u)=(uint32_t)((int)MR32(p+12u)+dy);
            r=1; } else r=0; }
    else if (!strcmp(n,"GetFocus") && !f5_group_off("C")) r=g_hwnd;
    else if ((!strcmp(n,"GetKeyState") || !strcmp(n,"GetAsyncKeyState")) && !f5_group_off("C")){
        /* 0x8000 = down.  The toggle bit is not modelled (the game only asks
         * about VK_CAPITAL in its text-field code, where 0 = "off" is right). */
        unsigned vk=A(c,0) & 0xFFu, dik=f5_vk_to_dik(vk);
        r = (dik && kbd_key_down(dik)) ? 0x8000u : 0u; }
    else if ((!strcmp(n,"RegisterWindowMessageA") || !strcmp(n,"RegisterWindowMessageW")) && !f5_group_off("C")){
        /* stable id in 0xC000..0xFFFF, FNV-1a of the name: 0 means "failed",
         * and the app uses this id to talk to its own second instance. */
        uint32_t p=A(c,0); unsigned h=2166136261u;
        if (p && mem_is_committed(p))
            for (const char *s=(const char*)(g_mem+p); *s; s++){ h^=(unsigned char)*s; h*=16777619u; }
        r = 0xC000u + (h % 0x4000u); }
    else if ((!strcmp(n,"CreateSolidBrush") || !strcmp(n,"CreatePen") ||
              !strcmp(n,"CreateRectRgn") || !strcmp(n,"CreateRoundRectRgn")) && !f5_group_off("B")){
        /* GDI objects are opaque handles to the guest: the window-decoration
         * path (0x66179d..0x662784) only stores them and hands them back to
         * SetWindowRgn/DeleteObject, which this layer accepts. */
        static uint32_t gdi_next = 0x00C20001u; r = gdi_next++; }
    else if (!strcmp(n,"SetWindowRgn") && !f5_group_off("B")) r=1;
    else if (!strcmp(n,"_splitpath") && !f5_group_off("D")){ f5_splitpath(A(c,0),A(c,1),A(c,2),A(c,3),A(c,4)); r=0; }
    else if (!strcmp(n,"_malloc_crt") && !f5_group_off("D")){ extern uint32_t gheap_alloc(int,uint32_t,int);
        uint32_t sz=A(c,0); r = sz ? gheap_alloc(1, sz + 8u, 1) + 8u : 0u; }
    else if (!strcmp(n,"?uncaught_exception@std@@YA_NXZ") && !f5_group_off("D")) r=0;   /* not unwinding */
    else if (!strcmp(n,"FindFirstChangeNotificationA") && !f5_group_off("D")) r=obj_new(OB_EVENT);  /* never signals */
    else if (!strcmp(n,"FindNextChangeNotification") && !f5_group_off("D")) r=1;
    else if (!strcmp(n,"FindCloseChangeNotification") && !f5_group_off("D")) r=1;
    /* MemoryDll.dll - the exe's own module loader.  All three exports are
     * __cdecl (YAX/YAH in the mangling) so no stack is popped here; the game
     * only wants them to exist: it registers its error callback and names the
     * modules it loaded. */
    else if (n[0]=='?' && !strncmp(n,"?register_err_callback@",22) && !f5_group_off("D")) r=0;
    else if (n[0]=='?' && !strncmp(n,"?memory_update_modules@",22) && !f5_group_off("D")) r=0;
    else if (n[0]=='?' && !strncmp(n,"?addMemoryName@",15) && !f5_group_off("D")) r=1;
    /* --- F5 group E: the front end's own log prefix ----------------------
     * One function at 0x86a4xx composes the "<machine> <timestamp>" prefix of
     * every line the game prints (`[printf] ...`).  With GetComputerNameA,
     * _localtime64_s and strftime unimplemented those buffers stayed
     * uninitialised and every line came out as `[G?? ]` - measured in
     * /tmp/f5/nox/log.txt before this group existed. */
    else if (!strcmp(n,"GetComputerNameA") && !f5_group_off("E")){
        uint32_t p=A(c,0), pn=A(c,1);
        const char *nm = getenv("BFH_HOSTNAME"); if (!nm || !*nm) nm = "POOL-BFH";
        if (p && pn && mem_is_committed(pn+3u)){
            uint32_t cap = MR32(pn), need = (uint32_t)strlen(nm) + 1u;
            if (cap >= need && mem_is_committed(p + need - 1u)){
                mem_commit(p, need); memcpy(g_mem+p, nm, need);
                MR32(pn) = need - 1u; r=1; }
            else { MR32(pn) = need; r=0; } } else r=0; }
    else if (!strcmp(n,"_localtime64_s") && !f5_group_off("E")){
        /* errno_t _localtime64_s(struct tm *tm, const __time64_t *t); MSVC
         * struct tm = nine ints.  0 = success. */
        uint32_t ptm=A(c,0), pt=A(c,1);
        if (ptm && pt && mem_is_committed(pt+7u) && mem_is_committed(ptm+35u)){
            time_t t = (time_t)(int64_t)MR64(pt);
            struct tm lt;
            if (localtime_r(&t, &lt)){
                mem_commit(ptm,36); memset(g_mem+ptm,0,36);
                MR32(ptm+0u)=(uint32_t)lt.tm_sec;   MR32(ptm+4u)=(uint32_t)lt.tm_min;
                MR32(ptm+8u)=(uint32_t)lt.tm_hour;  MR32(ptm+12u)=(uint32_t)lt.tm_mday;
                MR32(ptm+16u)=(uint32_t)lt.tm_mon;  MR32(ptm+20u)=(uint32_t)lt.tm_year;
                MR32(ptm+24u)=(uint32_t)lt.tm_wday; MR32(ptm+28u)=(uint32_t)lt.tm_yday;
                MR32(ptm+32u)=(uint32_t)(lt.tm_isdst > 0 ? 1 : 0);
                r=0; } else r=22; }               /* EINVAL */
        else r=22; }
    else if (!strcmp(n,"_mktime64") && !f5_group_off("E")){
        /* __time64_t is returned in EDX:EAX. */
        uint32_t ptm=A(c,0); int64_t v = -1;
        if (ptm && mem_is_committed(ptm+35u)){
            struct tm t; memset(&t,0,sizeof t);
            t.tm_sec=(int)MR32(ptm+0u);  t.tm_min=(int)MR32(ptm+4u);
            t.tm_hour=(int)MR32(ptm+8u); t.tm_mday=(int)MR32(ptm+12u);
            t.tm_mon=(int)MR32(ptm+16u); t.tm_year=(int)MR32(ptm+20u);
            t.tm_isdst=-1;
            time_t x = mktime(&t); if (x != (time_t)-1) v = (int64_t)x; }
        r=(uint32_t)(uint64_t)v; c->edx=(uint32_t)((uint64_t)v >> 32); }
    else if (!strcmp(n,"strftime") && !f5_group_off("E")){
        uint32_t pbuf=A(c,0), pfmt=A(c,2), ptm=A(c,3);
        size_t maxsz=(size_t)A(c,1);
        r=0;
        if (pbuf && pfmt && ptm && maxsz && mem_is_committed(pfmt) && mem_is_committed(ptm+35u)){
            char fmt[512]; size_t i=0;
            while (i < sizeof fmt - 1u && mem_is_committed(pfmt+(uint32_t)i) && MR8(pfmt+i)){
                fmt[i]=(char)MR8(pfmt+i); i++; }
            fmt[i]=0;
            struct tm t; memset(&t,0,sizeof t);
            t.tm_sec=(int)MR32(ptm+0u);  t.tm_min=(int)MR32(ptm+4u);
            t.tm_hour=(int)MR32(ptm+8u); t.tm_mday=(int)MR32(ptm+12u);
            t.tm_mon=(int)MR32(ptm+16u); t.tm_year=(int)MR32(ptm+20u);
            t.tm_wday=(int)MR32(ptm+24u);t.tm_yday=(int)MR32(ptm+28u);
            t.tm_isdst=(int)MR32(ptm+32u);
            char tmp[1024];
            size_t n2 = strftime(tmp, sizeof tmp, fmt, &t);
            if (n2 && n2 < maxsz && mem_is_committed(pbuf + (uint32_t)n2)){
                mem_commit(pbuf,(uint32_t)n2+1u);
                memcpy(g_mem+pbuf, tmp, n2); MR8(pbuf+(uint32_t)n2)=0; r=(uint32_t)n2; } } }
    /* ---- card t_78954595: PCRegExp (PME/PCRE), MemoryDll, HGLOBAL/stream,
     * GDI+ e os ultimos one-shots do CRT.  Todos com valor de retorno e
     * semantica REAIS -- ver os comentarios dos helpers no topo deste arquivo
     * para os call sites e literais medidos. */
    else if (n[0] == '?' && strstr(n, "PME@@")) r = pme_call(c, n);
    else if (!strcmp(n,"?nextVisualFrame@memory@hfe@dice@@YAXXZ") ||
             !strcmp(n,"?nextPhysicFrame@memory@hfe@dice@@YAXXZ")){
        /* MEDIDO no MemoryDll.dll do jogo: os dois exports sao `ret` puro --
         * ?nextVisualFrame@ -> 0x100029e2 e ?nextPhysicFrame@ -> 0x100029e3,
         * que e' exatamente a mesma instrucao (thunks vizinhos no EAT, ambos
         * vazios).  No build retail as duas nao fazem NADA: o card supunha
         * "driver de frame do renderer", e a medicao diz que o renderer espera
         * exatamente nada delas.  O handler correto e' um no-op como o
         * original -- o que nao pode e' o nome cair no stub generico e sair
         * como "[hle] UNIMPLEMENTED". */
        r = 0; }
    else if (!strcmp(n,"CreateStreamOnHGlobal")){
        extern uint32_t com_new_stub_obj(void);
        uint32_t hg = A(c,0), pp = A(c,2);
        if (pp && mem_is_committed(pp)){
            uint32_t st = com_new_stub_obj();
            MR32(pp) = st;
            strm_new(st, hg);
            r = 0;                                    /* S_OK */
            { static int on = -1;
              if (on < 0) on = getenv("GPLOG") ? 1 : 0;
              if (on) fprintf(stderr, "[gp] CreateStreamOnHGlobal(hg=%08x delete=%u) -> stream %08x\n",
                              hg, A(c,1), st); }
        } else r = 0x80070057u;                       /* E_INVALIDARG */
    }
    else if (!strcmp(n,"GdipAlloc")){
        extern uint32_t gheap_alloc(int,uint32_t,int);
        uint32_t sz = A(c,0);
        r = gheap_alloc(1, sz ? sz : 1u, 1); }
    else if (!strcmp(n,"GdipFree")) r = 0;
    else if (!strcmp(n,"GdipCreateBitmapFromStream") || !strcmp(n,"GdipCreateBitmapFromStreamICM")){
        uint32_t st = A(c,0), pp = A(c,1), hg = strm_hg(st), src = 0, sz = 0, w = 0, h = 0;
        GhEnt *g = hg ? gh_find(hg) : 0;
        if (g){ src = g->data; sz = g->size;
                if (src && sz && mem_is_committed(src) && mem_is_committed(src + sz - 1u))
                    gp_dims(g_mem + src, sz, &w, &h); }
        { GpObj *o = gp_new(2, w ? w : 1u, h ? h : 1u);
          if (!o) r = 6u;                              /* OutOfMemory */
          else if (!pp || !mem_is_committed(pp)) r = 2u;  /* InvalidParameter */
          else {
              MR32(pp) = o->ptr;
              r = 0;                                   /* Ok */
              { static int on = -1;
                if (on < 0) on = getenv("GPLOG") ? 1 : 0;
                if (on){
                    char mg[5] = "????";
                    if (sz >= 4u && src && mem_is_committed(src + 3u))
                        for (int k = 0; k < 4; k++){ uint8_t b = MR8(src + (uint32_t)k);
                            mg[k] = (b >= 32u && b < 127u) ? (char)b : '.'; }
                    fprintf(stderr, "[gp] bitmap<-stream %08x: hg=%08x size=%u magic=\"%s\" dims=%ux%u -> obj %08x\n",
                            st, hg, sz, mg, w, h, o->ptr); }
              } } }
    }
    else if (!strcmp(n,"GdipCloneImage")){
        uint32_t img = A(c,0), pp = A(c,1);
        GpObj *s0 = gp_find(img);
        GpObj *o = gp_new(2, s0 ? s0->w : 1u, s0 ? s0->h : 1u);
        if (!o) r = 6u;
        else if (!pp || !mem_is_committed(pp)) r = 2u;
        else { MR32(pp) = o->ptr; r = 0; }
    }
    else if (!strcmp(n,"GdipGetImageWidth") || !strcmp(n,"GdipGetImageHeight")){
        uint32_t img = A(c,0), p = A(c,1);
        GpObj *o = gp_find(img);
        if (!o || !p || !mem_is_committed(p)) r = 2u;      /* InvalidParameter */
        else { MR32(p) = strstr(n, "Width") ? o->w : o->h; r = 0; }
    }
    else if (!strcmp(n,"GdipDisposeImage")){
        GpObj *o = gp_find(A(c,0));
        if (o) o->used = 0;
        r = 0; }
    else if (!strcmp(n,"GdipCreateFromHDC")){
        uint32_t pp = A(c,1);
        GpObj *o = gp_new(1, 0, 0);
        if (!o) r = 6u;
        else if (!pp || !mem_is_committed(pp)) r = 2u;
        else { MR32(pp) = o->ptr; r = 0; }
    }
    else if (!strcmp(n,"GdipDeleteGraphics")){
        GpObj *o = gp_find(A(c,0));
        if (o) o->used = 0;
        r = 0; }
    else if (!strcmp(n,"GdipDrawImageRectI")){
        /* (graphics, image, x, y, w, h): decodificado, mas o desenho real vai
         * pelo renderer (o GDI+ aqui nao pinta no back buffer GL).  Ok. */
        r = 0; }
    else if (!strcmp(n,"SetProcessWorkingSetSize")) r = 1;    /* BOOL TRUE */
    else if (!strcmp(n,"DisableThreadLibraryCalls")) r = 1;
    else if (!strcmp(n,"_encoded_null")){
        /* /GS pointer encoding: o NULL codificado E' o cookie do proprio exe
         * (0x1135bd0, o mesmo que o caminho de /GS deste runtime le). */
        r = mem_is_committed(0x1135bd0u) ? MR32(0x1135bd0u) : 0u; }
    else if (!strcmp(n,"_onexit")){
        /* _onexit(fn) devolve fn (nao-zero) quando registra.  Zero = "sem
         * memoria" e o CRT trata como falha. */
        uint32_t fn = A(c,0);
        static uint32_t tbl[64]; static int nt;
        int dup = 0;
        for (int i = 0; i < nt; i++) if (tbl[i] == fn) dup = 1;
        if (fn && !dup && nt < 64) tbl[nt++] = fn;
        r = fn;
        { static int on = -1;
          if (on < 0) on = getenv("ONEXITDBG") ? 1 : 0;
          if (on) fprintf(stderr, "[onexit] %08x registrado (total %d) de %08x\n", fn, nt, c->eip); } }
    else if (!strcmp(n,"__dllonexit")){
        /* (func, pbegin, pend): a mesma semantica de _onexit para o DllMain --
         * devolve func para dizer "registrado". */
        r = A(c,0); }
    else if (!strcmp(n,"signal")){
        /* signal(sig, handler) devolve o handler ANTERIOR (SIG_DFL = 0).  O
         * handler e' registrado; nenhum sinal e' levantado por este HLE. */
        int sig = (int)A(c,0); uint32_t hd = A(c,1);
        static uint32_t old[32];
        if (sig >= 0 && sig < 32){ r = old[sig]; old[sig] = hd; }
        else r = 0xFFFFFFFFu;                        /* SIG_ERR */
    }
    else if (!strcmp(n,"__getmainargs")){
        /* int __cdecl __getmainargs(int*, char***, char***, int, _startupinfo*):
         * monta argc/argv a partir da MESMA linha de comando que
         * GetCommandLineA serve ao guest (win32_g_cmdline), com copia
         * editavel no heap do guest -- o spin do CRT em 0x8ae1cb recebia
         * 0 = sucesso sem nada escrito. */
        extern uint32_t gheap_alloc(int,uint32_t,int);
        uint32_t pargc = A(c,0), pargv = A(c,1), penvp = A(c,2), psi = A(c,4);
        static uint32_t argv_blk, argc_v;
        if (!argv_blk){
            uint32_t src = win32_g_cmdline(), len = 0;
            if (src && mem_is_committed(src))
                while (len < 500u && mem_is_committed(src + len) && MR8(src + len)) len++;
            { uint32_t cp = gheap_alloc(1, len + 1u, 1);
              uint32_t av = gheap_alloc(1, 64u * 4u, 1);
              if (cp && av && len){
                  memcpy(g_mem + cp, g_mem + src, len);
                  MR8(cp + len) = 0;
                  { uint32_t i = 0, ntok = 0;
                    while (i < len && ntok < 63u){
                        while (i < len && (MR8(cp + i) == ' ' || MR8(cp + i) == '\t')) i++;
                        if (i >= len) break;
                        MR32(av + 4u*ntok) = cp + i;
                        ntok++;
                        while (i < len && MR8(cp + i) && MR8(cp + i) != ' ' && MR8(cp + i) != '\t') i++;
                        if (i < len){ MR8(cp + i) = 0; i++; }
                    }
                    MR32(av + 4u*ntok) = 0;
                    argc_v = ntok; }
                  argv_blk = av;
              } }
        }
        if (pargc && mem_is_committed(pargc)) MR32(pargc) = argc_v;
        if (pargv && mem_is_committed(pargv)) MR32(pargv) = argv_blk;
        if (penvp && mem_is_committed(penvp)){
            static uint32_t envp;
            if (!envp){ envp = gheap_alloc(1, 4u, 1); if (envp) MR32(envp) = 0; }
            MR32(penvp) = envp; }
        if (psi && mem_is_committed(psi)) MR32(psi) = 0;     /* newmode */
        r = 0;                                               /* 0 = sucesso */
        { static int on = -1;
          if (on < 0) on = getenv("MAINARGSDBG") ? 1 : 0;
          if (on) fprintf(stderr, "[mainargs] argc=%u argv=0x%08x\n", argc_v, argv_blk); } }
    else return 0;                       /* not this layer's business */
    *out = r;
    return 1;
}
uint64_t win32_ext_threads(void){ return g_threads_started; }
int win32_threads_live(void){ return (int)(g_threads_started - g_threads_exited); }
/* [status] obj=: kernel-object slots in use (events, mutexes, keys, ...). */
int win32_obj_live(void){
    int n = 0;
    for (int i = 1; i < g_obj_n && i < OBJ_MAX; i++) if (g_obj[i].kind != OB_NONE) n++;
    return n;
}
uint64_t win32_ext_threads_exited(void){ return g_threads_exited; }

/* ---- CRTSELFTEST=1: prove every MSVCR90/MSVCP90 hole this round closed ------
 * The card's gate says each import that leaves the UNIMPLEMENTED list has to be
 * proven by REAL behaviour ("_vsnprintf formatando de verdade, mbstowcs
 * convertendo"), not by its absence from a log.  This runs the same handler
 * functions the guest's import call enters (win32_ext_call / msvcp90_call),
 * with a synthetic CPU and a scratch stack, and checks the results.  It runs
 * from win32_init before the guest starts and prints one line per assertion.
 * It touches only committed scratch memory, so it is safe and repeatable.
 */
static uint32_t sel_scratch = 0x0F400000u;      /* private page for the test */

static int sel_call_ext(CPU *c, const char *name, const uint32_t *args, int nargs, uint32_t *out){
    uint32_t base = sel_scratch + 0x800u;
    mem_commit(base, 0x400); memset(g_mem + base, 0, 0x400);
    for (int i = nargs - 1; i >= 0; i--) MR32(base + 4u*(uint32_t)i) = args[i];
    c->esp = base; c->eax = 0; c->edx = 0;
    return win32_ext_call(c, name, out);
}

static int sel_str(uint32_t p, char *dst, uint32_t cap){
    uint32_t i = 0;
    if (!cap) return 0;
    while (i + 1u < cap && mem_is_committed(p + i) && MR8(p + i)){ dst[i] = (char)MR8(p + i); i++; }
    dst[i] = 0;
    return (int)i;
}

int ext_crt_selftest(void){
    CPU cpu; uint32_t out = 0; int fails = 0;
    char buf[80];
    memset(&cpu, 0, sizeof cpu);
    mem_commit(sel_scratch, 0x2000);
    memset(g_mem + sel_scratch, 0, 0x2000);

    uint32_t sbuf  = sel_scratch + 0x0000u;     /* output buffers */
    uint32_t sbuf2 = sel_scratch + 0x0400u;
    uint32_t sfmt  = sel_scratch + 0x0C00u;     /* format strings */
    uint32_t sarg  = sel_scratch + 0x1000u;     /* string arguments */
    uint32_t sva   = sel_scratch + 0x1400u;     /* fake va_list frame */
    uint32_t sw    = sel_scratch + 0x1800u;     /* wchar_t destination */
    uint32_t sobj  = sel_scratch + 0x1A00u;     /* std::wstring object */

    /* ---------- _vsnprintf: one of every conversion the movie feeds it ---------- */
    { const char *f = "n=%d neg=%i hex=%x u=%u c=%c s=%s pct=%%";
      uint32_t a[4];
      strcpy((char*)(g_mem + sfmt), f);
      strcpy((char*)(g_mem + sarg), "WIDE");
      MR32(sva + 0u) = (uint32_t)-7;                      /* %d  */
      MR32(sva + 4u) = (uint32_t)-3;                      /* %i  */
      MR32(sva + 8u) = 0xBEEFu;                           /* %x  */
      MR32(sva + 12u) = 70000u;                           /* %u  */
      MR32(sva + 16u) = 'Z';                              /* %c  */
      MR32(sva + 20u) = sarg;                             /* %s  */
      a[0] = sbuf; a[1] = sizeof buf; a[2] = sfmt; a[3] = sva;
      int h = sel_call_ext(&cpu, "_vsnprintf", a, 4, &out);
      sel_str(sbuf, buf, sizeof buf);
      const char *want = "n=-7 neg=-3 hex=beef u=70000 c=Z s=WIDE pct=%";
      int ok = h && !strcmp(buf, want) && out == (uint32_t)strlen(want);
      fprintf(stderr, "[crtsel] _vsnprintf  \"%s\" ret=%u  %s\n", buf, out, ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* ---------- _vsnprintf truncation contract: -1 and a NUL-terminated prefix ---------- */
    { const char *f = "abcdefghij"; uint32_t a[4];
      strcpy((char*)(g_mem + sfmt), f);
      MR32(sva) = 0;
      a[0] = sbuf2; a[1] = 8; a[2] = sfmt; a[3] = sva;
      sel_call_ext(&cpu, "_vsnprintf", a, 4, &out);
      sel_str(sbuf2, buf, sizeof buf);
      int ok = (out == 0xFFFFFFFFu) && !strcmp(buf, "abcdefg");
      fprintf(stderr, "[crtsel] _vsnprintf truncated \"%s\" ret=%d  %s\n", buf, (int)out, ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* ---------- sprintf("%d") -- the 0x7056eda9 call site ---------- */
    { uint32_t a[8]; strcpy((char*)(g_mem + sfmt), "%d");
      a[0] = sbuf; a[1] = sfmt; a[2] = (uint32_t)-1234;
      sel_call_ext(&cpu, "sprintf", a, 3, &out);
      sel_str(sbuf, buf, sizeof buf);
      int ok = !strcmp(buf, "-1234") && out == 5;
      fprintf(stderr, "[crtsel] sprintf    \"%s\" ret=%u  %s\n", buf, out, ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* ---------- _snprintf(buf,15,"instance%d",1) -- the 0x70578912 site ---------- */
    { uint32_t a[8]; strcpy((char*)(g_mem + sfmt), "instance%d");
      a[0] = sbuf; a[1] = 15; a[2] = sfmt; a[3] = 1;
      sel_call_ext(&cpu, "_snprintf", a, 4, &out);
      sel_str(sbuf, buf, sizeof buf);
      int ok = !strcmp(buf, "instance1") && out == 9;
      fprintf(stderr, "[crtsel] _snprintf  \"%s\" ret=%u  %s\n", buf, out, ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* ---------- SystemTimeToTzSpecificLocalTime (card t_7ed88b2a) ----------
     * The import the level's time-of-day path (0x004854c0, return 0x004854c6)
     * calls right after FileTimeToSystemTime.  gen/all2/impargs.c has nargs=0
     * for it, so the handler MUST pop the 12 bytes; the frame check below is
     * the assertion that it does. */
    { uint32_t a[4], sin_ = sel_scratch + 0x1C00u, sout = sel_scratch + 0x1C40u;
      uint32_t sp0;
      MR16(sin_ + 0u) = 2026; MR16(sin_ + 2u) = 11; MR16(sin_ + 4u) = 3;
      MR16(sin_ + 6u) = 25;   MR16(sin_ + 8u) = 15; MR16(sin_ + 10u) = 30;
      MR16(sin_ + 12u) = 45;  MR16(sin_ + 14u) = 123;
      memset(g_mem + sout, 0xAA, 16);
      a[0] = 0; a[1] = sin_; a[2] = sout;
      sp0 = sel_scratch + 0x800u;
      int ok = sel_call_ext(&cpu, "SystemTimeToTzSpecificLocalTime", a, 3, &out);
      int good = ok && out == 1u && cpu.esp == sp0 + 12u
                 && MR16(sout + 0u) == 2026 && MR16(sout + 2u) == 11
                 && MR16(sout + 6u) == 25 && MR16(sout + 12u) <= 59
                 && MR16(sout + 14u) == 123;
      fprintf(stderr, "[crtsel] SystemTimeToTzSpecificLocalTime -> ret=%u esp+=%u"
                      " [%04d-%02d-%02d %02d:%02d:%02d.%03d]  %s\n",
              out, cpu.esp - sp0, MR16(sout + 0u), MR16(sout + 2u), MR16(sout + 6u),
              MR16(sout + 8u), MR16(sout + 10u), MR16(sout + 12u), MR16(sout + 14u),
              good ? "OK" : "FAIL");
      if (!good) fails++; }
    /* ---------- _gcvt: double -> digits (0x7056d0cd) ---------- */
    {   uint32_t base = sel_scratch + 0x800u;
        MRF64(base) = 3.14159265358979; MR32(base + 8) = 6; MR32(base + 12) = sbuf;
        cpu.esp = base; cpu.eax = 0;
        win32_ext_call(&cpu, "_gcvt", &out);
        sel_str(sbuf, buf, sizeof buf);
        int ok = !strcmp(buf, "3.14159") && out == sbuf;
        fprintf(stderr, "[crtsel] _gcvt      \"%s\" ret=%s  %s\n", buf, out == sbuf ? "buffer" : "?", ok ? "OK" : "FAIL");
        if (!ok) fails++;
        MRF64(base) = 9.0; MR32(base + 8) = 30; MR32(base + 12) = sbuf;
        cpu.esp = base;
        win32_ext_call(&cpu, "_gcvt", &out);
        sel_str(sbuf, buf, sizeof buf);
        ok = !strcmp(buf, "9");
        fprintf(stderr, "[crtsel] _gcvt(9,30) \"%s\"  %s\n", buf, ok ? "OK" : "FAIL");
        if (!ok) fails++; }
    /* ---------- wcstombs_s (card t_7ed88b2a) ----------
     * The HUD date/clock import RendDX9 reaches at 0x701ef52d.  Five arguments,
     * __cdecl: the frame must come back to where it started (nargs forced 0),
     * the text must land as bytes and *pReturnValue must count the terminator. */
    { uint32_t a[8], ws = sel_scratch + 0x1C80u, mb = sel_scratch + 0x1CC0u;
      uint32_t pret = sel_scratch + 0x1D00u, sp0, i;
      static const char *txt = "20261125";
      for (i = 0; i < strlen(txt); i++) MR16(ws + 2u*i) = (uint16_t)txt[i];
      MR16(ws + 2u*i) = 0;
      memset(g_mem + mb, 0xAA, 16); MR32(pret) = 0xAAAA5555u;
      a[0] = pret; a[1] = mb; a[2] = 32; a[3] = ws; a[4] = 16;
      sp0 = sel_scratch + 0x800u;
      { int ok = sel_call_ext(&cpu, "wcstombs_s", a, 5, &out);
        char got[40]; sel_str(mb, got, sizeof got);
        int good = ok && out == 0u && MR32(pret) == (uint32_t)strlen(txt) + 1u
                   && !strcmp(got, txt) && cpu.esp == sp0;
        fprintf(stderr, "[crtsel] wcstombs_s -> ret=%u pRet=%u \"%s\" esp+=%u  %s\n",
                out, MR32(pret), got, cpu.esp - sp0, good ? "OK" : "FAIL");
        if (!good) fails++; } }
    /* ---------- mbstowcs: ANSI -> UTF-16, C locale, byte == wchar value ---------- */
    { uint32_t a[8];
      const unsigned char src[] = { 'H','e','l','l','o','\xB5','\0' };   /* 0xB5 = 181 */
      memcpy(g_mem + sarg, src, sizeof src);
      a[0] = sw; a[1] = sarg; a[2] = 16;
      sel_call_ext(&cpu, "mbstowcs", a, 3, &out);
      uint32_t ok = (out == 6)
                 && MR16(sw + 0) == 'H' && MR16(sw + 2) == 'e' && MR16(sw + 4) == 'l'
                 && MR16(sw + 6) == 'l' && MR16(sw + 8) == 'o' && MR16(sw + 10) == 0xB5
                 && MR16(sw + 12) == 0;
      fprintf(stderr, "[crtsel] mbstowcs  6 chars, w[5]=0x%04x, w[6]=0x%04x  %s\n",
              MR16(sw + 10), MR16(sw + 12), ok ? "OK" : "FAIL");
      if (!ok) fails++;
      /* too small a destination must fail, not overrun */
      a[0] = sw + 0x100u; a[1] = sarg; a[2] = 4;
      sel_call_ext(&cpu, "mbstowcs", a, 3, &out);
      fprintf(stderr, "[crtsel] mbstowcs  count=4 -> %d  %s\n", (int)out, out == 0xFFFFFFFFu ? "OK" : "FAIL");
      if (out != 0xFFFFFFFFu) fails++; }
    /* ---------- ldiv: div_t in EAX:EDX ---------- */
    { uint32_t a[2] = { 17u, 5u };
      sel_call_ext(&cpu, "ldiv", a, 2, &out);
      int ok = ((int)out == 3) && ((int)cpu.edx == 2);
      fprintf(stderr, "[crtsel] ldiv 17/5 -> quot=%d rem=%d  %s\n", (int)out, (int)cpu.edx, ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* ---------- _gmtime64 / _localtime64: nine ints, epoch / now ---------- */
    { uint32_t a[1] = { sva };
      MR32(sva) = 0; MR32(sva + 4) = 0;            /* time = 0 */
      sel_call_ext(&cpu, "_gmtime64", a, 1, &out);
      int ok = out && mem_is_committed(out + 35u) && MR32(out + 20u) == 70   /* tm_year 1970 */
               && MR32(out + 16u) == 0 && MR32(out + 12u) == 1;               /* Jan 1 */
      fprintf(stderr, "[crtsel] _gmtime64 t=0 -> %04d-%02d-%02d  %s\n",
              1900 + (int32_t)MR32(out + 20u), 1 + (int32_t)MR32(out + 16u), (int32_t)MR32(out + 12u),
              ok ? "OK" : "FAIL");
      if (!ok) fails++;
      sel_call_ext(&cpu, "_localtime64", a, 1, &out);
      /* local time: t=0 is 1969-12-31 in any negative-offset zone, so the
       * assertion is "a real tm", not "1970" -- the point is that it is the
       * LOCAL conversion and not the epoch again. */
      ok = out && mem_is_committed(out + 35u) && MR32(out + 20u) >= 69 && MR32(out + 20u) <= 200;
      fprintf(stderr, "[crtsel] _localtime64 t=0 -> %04d-%02d-%02d %02d:%02d  %s\n",
              1900 + (int32_t)MR32(out + 20u), 1 + (int32_t)MR32(out + 16u), (int32_t)MR32(out + 12u),
              (int32_t)MR32(out + 8u), (int32_t)MR32(out + 4u), ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    /* ---------- basic_string<wchar_t>::push_back / resize ---------- */
    { extern int msvcp90_call(CPU*, const char*);
      /* a valid EMPTY MSVC9 wstring: _Bx inline, _Mysize 0, _Myres 7 */
      uint32_t o = sobj;
      memset(g_mem + o, 0, 32);
      MR32(o + 20u) = 0; MR32(o + 24u) = 7;
      uint32_t base = sel_scratch + 0x800u;
      /* 7 push_backs stay inline, the 8th must grow to the heap */
      for (int i = 0; i < 8; i++){
          MR32(base) = (uint32_t)('a' + i);
          cpu.esp = base; cpu.ecx = o; cpu.eax = 0;
          msvcp90_call(&cpu, "?push_back@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXG@Z");
      }
      uint32_t sz = MR32(o + 20u), res = MR32(o + 24u);
      uint32_t data = (res >= 8u) ? MR32(o + 4u) : (o + 4u);
      char t[16]; uint32_t k;
      for (k = 0; k < 8; k++) t[k] = (char)MR16(data + 2u*k);
      t[k] = 0;
      int ok = (sz == 8) && (res >= 8u) && !strcmp(t, "abcdefgh");
      fprintf(stderr, "[crtsel] wstring push_back x8 -> sz=%u res=%u text=\"%s\"  %s\n",
              sz, res, t, ok ? "OK" : "FAIL");
      if (!ok) fails++;
      /* ?resize(12) grows to twelve, ?resize(3) shrinks and terminates */
      MR32(base) = 12; cpu.esp = base; cpu.ecx = o;
      msvcp90_call(&cpu, "?resize@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXI@Z");
      uint32_t sz2 = MR32(o + 20u);
      uint32_t data2 = (MR32(o + 24u) >= 8u) ? MR32(o + 4u) : (o + 4u);
      int ok2 = (sz2 == 12) && (MR16(data2 + 2u*11u) == 0) && (MR16(data2 + 2u*12u) == 0);
      fprintf(stderr, "[crtsel] wstring resize(12) -> sz=%u w[11]=0x%04x  %s\n", sz2, MR16(data2 + 22u), ok2 ? "OK" : "FAIL");
      if (!ok2) fails++;
      MR32(base) = 3; cpu.esp = base; cpu.ecx = o;
      msvcp90_call(&cpu, "?resize@?$basic_string@GU?$char_traits@G@std@@V?$allocator@G@2@@std@@QAEXI@Z");
      uint32_t sz3 = MR32(o + 20u);
      uint32_t data3 = (MR32(o + 24u) >= 8u) ? MR32(o + 4u) : (o + 4u);
      int ok3 = (sz3 == 3) && (MR16(data3 + 6u) == 0) && (MR16(data3) == 'a');
      fprintf(stderr, "[crtsel] wstring resize(3)  -> sz=%u text=\"abc\"?%s  %s\n", sz3,
              (MR16(data3) == 'a' && MR16(data3+2u) == 'b' && MR16(data3+4u) == 'c') ? "yes" : "no",
              ok3 ? "OK" : "FAIL");
      if (!ok3) fails++; }

    /* ---------- strstreambuf + basic_istream over a guest text buffer ------
     * (card t_72b2f2fc) the .dif font parser: ctor/binding, >>string, >>int,
     * >>float, tellg, putback/get, the eof bit the guest's loop tests and the
     * dtors.  Implemented in msvcp_str.c next to the string layer. */
    { extern int ms_stream_selftest(void);
      fails += ms_stream_selftest(); }

    /* ---------- card t_78954595: PME (regex de verdade), HGLOBAL, stream e
     * GDI+ -- provados por COMPORTAMENTO, nao pela ausencia no log ---------- */
    { extern void msvcp_str_build(uint32_t, const void*, uint32_t);
      const uint32_t S = 0x0F408000u;                 /* private scratch page */
      char t[128];
      mem_commit(S, 0x2000); memset(g_mem + S, 0, 0x2000);
      uint32_t pme = S + 0x000u, subj = S + 0x080u, ret = S + 0x100u,
               modobj = S + 0x180u, stk = S + 0x800u, patbuf = S + 0xC00u,
               ppstm = S + 0xE00u, hg = 0, out2 = 0;
      /* o MESMO padrao que o RendDX9 usa (.rdata 0x102ecaac), mods "mg" */
      const char *pat = "^#include\\s+\"(.*.d?fx)\".*";
      strcpy((char*)(g_mem + patbuf), pat);
      msvcp_str_build(modobj, "mg", 2);
      memset(g_mem + pme, 0, 0x40);
      memset(g_mem + subj, 0, 0x40);
      memset(g_mem + ret, 0, 0x40);
      memset(&cpu, 0, sizeof cpu);
      cpu.ecx = pme; cpu.esp = stk;
      MR32(stk) = patbuf; MR32(stk + 4) = modobj;   /* A0=padrao(const char*), A1=mods(string) */
      win32_ext_call(&cpu, "??0PME@@QAE@PBDABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z", &out);
      msvcp_str_build(subj, "#include \"menu.fx\"", 19);
      cpu.ecx = pme; cpu.esp = stk; cpu.eax = 0;
      MR32(stk) = subj; MR32(stk + 4) = 0;            /* match(str, offset) */
      win32_ext_call(&cpu, "?match@PME@@QAEHABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@I@Z", &out);
      int rc_hit = (int)out;
      MR32(stk) = ret; MR32(stk + 4) = 1;             /* operator[](1) */
      cpu.ecx = pme; cpu.esp = stk; cpu.eax = 0;
      win32_ext_call(&cpu, "??APME@@QAE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H@Z", &out2);
      strcpy(t, "");
      { uint32_t sz = MR32(ret + 20u), res = MR32(ret + 24u), bp = MR32(ret + 4u);
        uint32_t d = (res >= 16u) ? bp : ret + 4u;
        if (sz < sizeof t && d && mem_is_committed(d)){ memcpy(t, g_mem + d, sz); t[sz] = 0; } }
      int ok = (rc_hit > 0) && !strcmp(t, "menu.fx");
      fprintf(stderr, "[crtsel] PME(\"%s\",\"mg\") match=\"#include \\\"menu.fx\\\"\" -> %d, [1]=\"%s\"  %s\n",
              pat, rc_hit, t, ok ? "OK" : "FAIL");
      if (!ok) fails++;
      /* o caso que NAO casa: sem aspas, o padrao exige `"..."` */
      msvcp_str_build(subj, "#include <menu.fx>", 18);
      cpu.ecx = pme; cpu.esp = stk; cpu.eax = 0;
      MR32(stk) = subj; MR32(stk + 4) = 0;
      win32_ext_call(&cpu, "?match@PME@@QAEHABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@I@Z", &out);
      ok = (out == 0);
      fprintf(stderr, "[crtsel] PME mesmo padrao, \"#include <menu.fx>\" -> %u (esperado 0)  %s\n",
              out, ok ? "OK" : "FAIL");
      if (!ok) fails++;
      /* segundo padrao do renderer (0x102ecad0): o nome do const */
      { const char *pat2 = "^const\\s+(?:(?:bool)|(?:int)|(?:dword))\\s+([a-zA-Z0-9_]+)\\s+:\\s+LITERAL.*";
        strcpy((char*)(g_mem + patbuf), pat2);
        memset(g_mem + pme, 0, 0x40);
        cpu.ecx = pme; cpu.esp = stk;
        MR32(stk) = patbuf; MR32(stk + 4) = modobj;
        win32_ext_call(&cpu, "??0PME@@QAE@PBDABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z", &out);
        msvcp_str_build(subj, "const int g_exposure : LITERAL 1.0", 31);
        cpu.ecx = pme; cpu.esp = stk; cpu.eax = 0;
        MR32(stk) = subj; MR32(stk + 4) = 0;
        win32_ext_call(&cpu, "?match@PME@@QAEHABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@I@Z", &out);
        MR32(stk) = ret; MR32(stk + 4) = 1;
        cpu.ecx = pme; cpu.esp = stk; cpu.eax = 0;
        win32_ext_call(&cpu, "??APME@@QAE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@H@Z", &out2);
        strcpy(t, "");
        { uint32_t sz = MR32(ret + 20u), res = MR32(ret + 24u), bp = MR32(ret + 4u);
          uint32_t d = (res >= 16u) ? bp : ret + 4u;
          if (sz < sizeof t && d && mem_is_committed(d)){ memcpy(t, g_mem + d, sz); t[sz] = 0; } }
        ok = (out > 0) && !strcmp(t, "g_exposure");
        fprintf(stderr, "[crtsel] PME(const/LITERAL) -> %u, [1]=\"%s\"  %s\n", out, t, ok ? "OK" : "FAIL");
        if (!ok) fails++; }
      memset(&cpu, 0, sizeof cpu); cpu.ecx = pme; cpu.esp = stk;
      win32_ext_call(&cpu, "??1PME@@QAE@XZ", &out);
      /* HGLOBAL de verdade: MOVEABLE devolve handle, GlobalLock resolve */
      { uint32_t a[2] = { 0x42u, 64u };
        sel_call_ext(&cpu, "GlobalAlloc", a, 2, &hg); }
      uint32_t lock = 0, gsz = 0;
      { uint32_t a[1] = { hg }; sel_call_ext(&cpu, "GlobalLock", a, 1, &lock); }
      { uint32_t a[1] = { hg }; sel_call_ext(&cpu, "GlobalSize", a, 1, &gsz); }
      ok = (hg != 0) && (lock != 0) && (gsz == 64u);
      fprintf(stderr, "[crtsel] GlobalAlloc(0x42,64)=0x%08x GlobalLock=0x%08x GlobalSize=%u  %s\n",
              hg, lock, gsz, ok ? "OK" : "FAIL");
      if (!ok) fails++;
      /* GMEM_FIXED: devolve o PROPRIO ponteiro (como o Windows), e GlobalLock
       * nele continua valendo; GlobalFree diz sucesso (0). */
      { uint32_t hf = 0, lf = 0, sf = 0, ff = 0;
        uint32_t a2[2] = { 0x40u, 24u };
        sel_call_ext(&cpu, "GlobalAlloc", a2, 2, &hf);
        { uint32_t a1[1] = { hf }; sel_call_ext(&cpu, "GlobalLock", a1, 1, &lf); }
        { uint32_t a1[1] = { hf }; sel_call_ext(&cpu, "GlobalSize", a1, 1, &sf); }
        { uint32_t a1[1] = { hf }; sel_call_ext(&cpu, "GlobalFree", a1, 1, &ff); }
        int okf = (hf != 0) && (lf == hf) && (sf == 24u) && (ff == 0);
        fprintf(stderr, "[crtsel] GlobalAlloc(0x40,24)=0x%08x (FIXED) lock=0x%08x size=%u free=%u  %s\n",
                hf, lf, sf, ff, okf ? "OK" : "FAIL");
        if (!okf) fails++; }
      /* um PNG de 32x16 no bloco; o stream e o decode do GDI+ tem de ver isso */
      if (lock && mem_is_committed(lock + 23u)){
          static const uint8_t png[24] = { 0x89,'P','N','G',0x0D,0x0A,0x1A,0x0A,
                                           0,0,0,0x0D,'I','H','D','R',
                                           0,0,0,32, 0,0,0,16 };
          memcpy(g_mem + lock, png, sizeof png); }
      { uint32_t a[3] = { hg, 0u, ppstm };
        sel_call_ext(&cpu, "CreateStreamOnHGlobal", a, 3, &out); }
      uint32_t stream = MR32(ppstm);
      uint32_t bmp = 0, bmp_out = 0, iw = 0, ih = 0, gfx = 0, gfxpp = 0;
      { uint32_t a[2] = { stream, S + 0xE10u }; sel_call_ext(&cpu, "GdipCreateBitmapFromStream", a, 2, &out);
        bmp = MR32(S + 0xE10u); }
      int st_bmp = (int)out;
      { uint32_t a[2] = { bmp, S + 0xE20u }; sel_call_ext(&cpu, "GdipGetImageWidth", a, 2, &bmp_out);
        iw = MR32(S + 0xE20u); }
      { uint32_t a[2] = { bmp, S + 0xE24u }; sel_call_ext(&cpu, "GdipGetImageHeight", a, 2, &bmp_out);
        ih = MR32(S + 0xE24u); }
      ok = (st_bmp == 0) && bmp && (iw == 32u) && (ih == 16u);
      fprintf(stderr, "[crtsel] stream 0x%08x -> GdipCreateBitmapFromStream status=%d obj=0x%08x %ux%u  %s\n",
              stream, st_bmp, bmp, iw, ih, ok ? "OK" : "FAIL");
      if (!ok) fails++;
      { uint32_t a[2] = { 0x00B00001u, S + 0xE30u };
        sel_call_ext(&cpu, "GdipCreateFromHDC", a, 2, &out); gfx = MR32(S + 0xE30u); gfxpp = out; }
      uint32_t delstat = 0;
      { uint32_t a[1] = { gfx }; sel_call_ext(&cpu, "GdipDeleteGraphics", a, 1, &delstat); }
      ok = (gfxpp == 0) && gfx && (delstat == 0);
      fprintf(stderr, "[crtsel] GdipCreateFromHDC status=%u obj=0x%08x, GdipDeleteGraphics=%u  %s\n",
              gfxpp, gfx, delstat, ok ? "OK" : "FAIL");
      if (!ok) fails++; }
    fprintf(stderr, "[crtsel] %s (%d failures)\n", fails ? "FAIL" : "PASS", fails);
    return fails;
}

/* =====================================================================
 * (card t_d00d60ba) NETDBG=1 -- o caminho de INIT do subsistema de rede.
 *
 * Medido em R74 lendo a memoria guest viva de um cliente que conecta em
 * 127.0.0.1:18567 (FORCEJOIN, knob de ponte OFF):
 *
 *     [0x11fc834] driver     = 0x00000000
 *     [0x11fcce0] transporte = 0x00000000
 *     [0x11fc824] canal      = 0x00000000
 *     [0x11fc830]            = 0x1004b900
 *
 * O `send` do adapter (0x7877d1 -> 0x787765 -> 0x8b0ef5, `mov eax,ds:0x11fcce0`)
 * devolve 0 com o singleton nulo, e o `recv` do pump (0x787830) nao tem de onde
 * tirar datagrama: o anel `[adapter+0x28]` so' e' alimentado pelo transporte.
 *
 * A cadeia que DEVERIA preencher esses globais, do desmonte:
 *
 *   0x4b4e47  EABackend::init (callback do front end Flash, 0x1004a106):
 *             em 0x4b5440 faz `push edi; call 0x8b0f9c` e em 0x4b5447 usa o
 *             retorno (0 = ok; != 0 -> [esi+0x10]=[esi+0x14]=0xfa1 e falha)
 *   0x8b0f9c  Net::init(driver): exige driver == [0x11fc834] (senao -114,
 *             0xffffff8e); cria o transporte (0x8c9eba), depois chama
 *             driver->vt[0x10]->vt[4]() e 0x8b2208(singleton, isso) = canal
 *   0x8b473f  getOrCreateDriver: aloca 0x250, ctor 0x8b458b, grava
 *             [0x11fc834]  (chamado de 0x8b47f3 / 0x8b4826 / 0x8b486a)
 *   0x8c9eba  getOrCreateTransport: se [0x11fcce0]==0 aloca 0x754, ctor
 *             0x8c9d46 (vtable 0xe8eaa8), grava [0x11fcce0]
 *   0x8b2208  Net::createChannel(singleton, porta): aloca 0xb0 + 0x1b8,
 *             grava [0x11fc824]
 *
 * Todos os call sites sao DIRETOS (e8), entao `dispatch_patch` nao os ve:
 * estes hooks sao wrappers de simbolo (build_f3d.sh renomeia os corpos
 * liftados para *_lifted e as funcoes abaixo ocupam os nomes originais).
 * Knob OFF por padrao: sem NETDBG o wrapper so' repassa, byte a byte igual.
 * ===================================================================== */
void sub_004b4e47_lifted(CPU *c);
void sub_008b0f9c_lifted(CPU *c);
void sub_008b473f_lifted(CPU *c);
void sub_008c9eba_lifted(CPU *c);
static int g_netdbg = -1;
static int netdbg(void){ if (g_netdbg < 0) g_netdbg = getenv("NETDBG") ? 1 : 0; return g_netdbg; }
static void net_globals(const char *tag){
    uint32_t t = nc_dw(0x11fcce0u, 0);
    fprintf(stderr, "[net] %s: driver[0x11fc834]=0x%08x transporte[0x11fcce0]=0x%08x"
                    "(vt=0x%08x) canal[0x11fc824]=0x%08x 830=0x%08x\n",
            tag, nc_dw(0x11fc834u, 0), t, t ? nc_dw(t, 0) : 0,
            nc_dw(0x11fc824u, 0), nc_dw(0x11fc830u, 0));
}
void sub_004b4e47(CPU *c){
    if (!netdbg()){ sub_004b4e47_lifted(c); return; }
    fprintf(stderr, "[net] EABackend::init 0x4b4e47 ENTRADA this=0x%08x\n", c->ecx);
    net_globals("antes");
    sub_004b4e47_lifted(c);
    fprintf(stderr, "[net] EABackend::init 0x4b4e47 SAIDA eax=%d (0x%08x) %s\n",
            (int)c->eax, c->eax, c->eax ? "(FALHOU)" : "(ok)");
    net_globals("depois");
}
void sub_008b0f9c(CPU *c){
    if (!netdbg()){ sub_008b0f9c_lifted(c); return; }
    { uint32_t arg = MR32(c->esp + 4u), drv = nc_dw(0x11fc834u, 0);
      fprintf(stderr, "[net] Net::init 0x8b0f9c ENTRADA driver=0x%08x [0x11fc834]=0x%08x %s\n",
              arg, drv, (arg && arg == drv) ? "(casa)" : "(NAO casa -> -114)"); }
    net_globals("antes do init");
    sub_008b0f9c_lifted(c);
    fprintf(stderr, "[net] Net::init 0x8b0f9c SAIDA eax=%d (0x%08x)\n", (int)c->eax, c->eax);
    net_globals("depois do init");
}
void sub_008b473f(CPU *c){
    if (!netdbg()){ sub_008b473f_lifted(c); return; }
    fprintf(stderr, "[net] getOrCreateDriver 0x8b473f ENTRADA [0x11fc834]=0x%08x\n",
            nc_dw(0x11fc834u, 0));
    sub_008b473f_lifted(c);
    fprintf(stderr, "[net] getOrCreateDriver 0x8b473f SAIDA [0x11fc834]=0x%08x\n",
            nc_dw(0x11fc834u, 0));
}
void sub_008c9eba(CPU *c){
    if (!netdbg()){ sub_008c9eba_lifted(c); return; }
    fprintf(stderr, "[net] getOrCreateTransport 0x8c9eba ENTRADA [0x11fcce0]=0x%08x\n",
            nc_dw(0x11fcce0u, 0));
    sub_008c9eba_lifted(c);
    { uint32_t t = nc_dw(0x11fcce0u, 0);
      fprintf(stderr, "[net] getOrCreateTransport 0x8c9eba SAIDA [0x11fcce0]=0x%08x vt=0x%08x\n",
              t, t ? nc_dw(t, 0) : 0); }
}

/* =====================================================================
 * (card t_f1923052) NETCHAIN=1 -- os argumentos NA ENTRADA de
 * 0x8b9ae9 (GameManager::createConnection) e 0x8ec8ce (init da conexao).
 *
 * Por que wrapper de simbolo: os dois sao alcancados por `call` DIRETO
 * (0x8ba18a -> 0x8b9ae9 e 0x8b9b3c -> 0x8ec8ce), entao dispatch_patch nao os
 * ve.  build_f3d.sh renomeia os corpos liftados para *_lifted e estas funcoes
 * ocupam os nomes originais.
 *
 * O que se quer medir (R75 deixou em aberto): em 0x8ec8ce o params e'
 * `[ebp+0xc]` (2o argumento de pilha: 0x8ec8db `push [ebp+0xc]` antes de
 * 0x8b83f2, e 0x8ec8f2 `mov ecx,[ebp+0xc]` antes de 0x8b5714), e o mesmo
 * vem de 0x8b9ae9 `[ebp+8]`, que por sua vez e' o argumento unico de
 * 0x8ba16d.  Logo, com `arg` = porta o init le params=0x4887 (nao
 * comprometido).  Aqui os tres niveis sao impressos no MESMO formato para
 * comparar com o valor que o HLE passou.
 *
 * No wrapper, `c->esp` aponta para o endereco de retorno, entao os argumentos
 * estao em esp+4, esp+8, ... (o equivalente a ebp+8/ebp+0xc depois do
 * prologo).  Knob OFF por padrao: sem NETCHAIN o wrapper so' repassa.
 * ===================================================================== */
void sub_008b9ae9_lifted(CPU *c);
void sub_008ec8ce_lifted(CPU *c);
static int g_netchain = -1;
static int g_chain_n9, g_chain_n8;
static int netchain(void){
    if (g_netchain < 0) g_netchain = getenv("NETCHAIN") ? atoi(getenv("NETCHAIN")) : 0;
    return g_netchain;
}
void sub_008b9ae9(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    int log = netchain() && g_chain_n9 < 12;
    if (log){
        g_chain_n9++;
        fprintf(stderr, "[chain] 0x8b9ae9 ENTRADA this/ecx=0x%08x a0[ebp+8]=0x%08x"
                        " a1[ebp+0xc]=0x%08x a2[ebp+0x10]=0x%08x a3[ebp+0x14]=0x%08x"
                        " esp=0x%08x ret=0x%08x\n",
                self, MR32(sp + 4u), MR32(sp + 8u), MR32(sp + 0xcu), MR32(sp + 0x10u),
                sp, MR32(sp));
    }
    sub_008b9ae9_lifted(c);
    if (log)
        fprintf(stderr, "[chain] 0x8b9ae9 SAIDA eax=0x%08x esp=0x%08x (entrada 0x%08x)\n",
                c->eax, c->esp, sp);
}
void sub_008ec8ce(CPU *c){
    uint32_t sp = c->esp, self = c->ecx, ebp0 = c->ebp;
    int log = netchain() && g_chain_n8 < 12;
    if (log){
        g_chain_n8++;
        fprintf(stderr, "[chain] 0x8ec8ce ENTRADA this/ecx=0x%08x a0[ebp+8]=0x%08x"
                        " a1[ebp+0xc](params)=0x%08x a2=0x%08x a3=0x%08x a4=0x%08x"
                        " esp=0x%08x ret=0x%08x\n",
                self, MR32(sp + 4u), MR32(sp + 8u), MR32(sp + 0xcu), MR32(sp + 0x10u),
                MR32(sp + 0x14u), sp, MR32(sp));
    }
    sub_008ec8ce_lifted(c);
    if (log)
        fprintf(stderr, "[chain] 0x8ec8ce SAIDA eax=0x%08x estado[obj+0x1c]=%u"
                        " [obj+0x210]=0x%08x [obj+0xac]=0x%08x"
                        " | progresso: +0x8a8=%u +0x9f4=0x%08x +0xa4=0x%08x +0xb8=%u"
                        " +0x560+0x8d=\"%s\" +0x560+0x2e8=%u"
                        " | esp=0x%08x ebp=0x%08x (entrada esp=0x%08x ebp=0x%08x)\n",
                c->eax, nc_dw(self, 0x1cu), nc_dw(self, 0x210u), nc_dw(self, 0xacu),
                (unsigned)MR8(self + 0x8a8u), nc_dw(self, 0x9f4u), nc_dw(self, 0xa4u),
                (unsigned)MR8(self + 0xb8u),
                mem_is_committed(self + 0x560u + 0x8du) ? (char *)&g_mem[self + 0x560u + 0x8du] : "?",
                mem_is_committed(self + 0x560u + 0x2e8u) ? nc_dw(self, 0x560u + 0x2e8u) : 0,
                c->esp, c->ebp, sp, ebp0);
}

/* =====================================================================
 * (card t_2614471c) NETCHAIN=1 -- o caminho do JOIN do proprio jogo.
 *
 * As quatro entradas publicas do GameManager chamam 0x8b9a88, que chama
 * 0x8e9f2f (cria E comeca).  Todos os tres sao alcancados por `call`
 * DIRETO, entao o corpo liftado e' renomeado no build_f3d.sh para
 * *_lifted e estes wrappers ocupam o simbolo: assim o fntab (e portanto
 * qualquer chamada indireta) e o call-site direto passam por aqui.
 * 0x8e9461 e' o callback assincrono que 0x8e9f2f enfileira no ServiceHub:
 * se ele rodar, imprime o estado resultante.  0x8f9094 e' o "post" do
 * runner ([hub+0xe4]->vt[2]) — mede se o op chega a ser enfileirado.
 * Knob OFF por padrao (sem NETCHAIN o wrapper so' repassa).
 * ===================================================================== */
/* (card t_d200d196) 0x8db89f = transport->vt[0x30](a1, a2, &descriptor): e' o que
 * 0x8e9461 chama DEPOIS de gravar estado 3 (o "envio" da conclusao do op ao
 * transporte).  Chamado por ponteiro de vtable -> objcopy + este wrapper. */
/* (card t_d200d196) 0x8eb6d0 = o handler do TID 9 no ServiceHub: escreve estado 5
 * em [conn+0x14] ("GM: Received join complete for player %i."). */
void sub_008eb6d0_lifted(CPU *c);
void sub_008eb6d0(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    static int n;
    if (netchain() && n < 12){
        n++;
        fprintf(stderr, "[tid9] 0x8eb6d0 ENTRADA this=0x%08x a1=0x%08x a2=0x%08x a3=0x%08x"
                        " ret=0x%08x | estado[this+0x14]=%u [+0xc4]=0x%08x\n",
                self, MR32(sp + 4u), MR32(sp + 8u), MR32(sp + 0xcu), MR32(sp),
                mem_is_committed(self + 0x14u) ? nc_dw(self, 0x14u) : 0,
                mem_is_committed(self + 0xc4u) ? nc_dw(self, 0xc4u) : 0);
    }
    sub_008eb6d0_lifted(c);
    if (netchain() && n < 12)
        fprintf(stderr, "[tid9] 0x8eb6d0 SAIDA eax=0x%08x | estado[this+0x14]=%u\n",
                c->eax, mem_is_committed(self + 0x14u) ? nc_dw(self, 0x14u) : 0);
}
void sub_008db89f_lifted(CPU *c);
void sub_008db89f(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    static int n;
    if (netchain() && n < 12){
        n++;
        fprintf(stderr, "[opq] 0x8db89f transport->vt[0x30] this=0x%08x a1=0x%08x a2=0x%08x"
                        " desc=0x%08x ret=0x%08x\n",
                self, MR32(sp + 4u), MR32(sp + 8u), MR32(sp + 0xcu), MR32(sp));
    }
    sub_008db89f_lifted(c);
    if (netchain() && n < 12)
        fprintf(stderr, "[opq] 0x8db89f SAIDA eax=0x%08x\n", c->eax);
}
/* =====================================================================
 * (card t_049ea7d0) NETTRANS=1 -- a MATERIALIZACAO do transporte da conexao
 * ([conn+0x164]).  Cadeia medida no R81: 0x8edcc7 ("GM: Making host
 * connection.", chamado do proprio jogo em 0x8edefa) pega
 *   driver = [gm+0x94]  (gm = [conn+0xc])
 *   f10    = driver->vt[0x10]  = a FACTORY (0x8f0b64 na vtable 0xe93178)
 * e chama f10(&out, [conn+0xc8], [conn+0xcc], gm->vt[0x40](), porta,
 * [conn+0x150], [conn+0x169]) -- 7 args, o callee popa (ret 0x1c).
 * A factory aloca 0x158 (0x8cbd8e) e chama o CTOR 0x8efc7f com 9 args
 * (os 7 + [driver+4]->vt[0x54]() + driver).
 *
 * Medido no R82 (MALLOG): [conn+0x164] fica com 0x05feeb0c, que e' EXATAMENTE
 * o `ebp-0x34` de 0x8edcc7 = o arg1 (&out) da factory.  Este bloco mede cada
 * nivel para separar as hipoteses: (a) a factory nao e' 0x8f0b64 na instancia
 * viva; (b) 0x8cbd8e devolve endereco de pilha; (c) o ctor devolve o arg1.
 * Todos os quatro simbolos sao chamados DIRETO em algum caminho, entao
 * build_f3d.sh renomeia os corpos para *_lifted e estes wrappers ocupam o nome.
 * Knob OFF por padrao: sem NETTRANS=1 o wrapper so' repassa.
 * ===================================================================== */
static int g_nettrans = -1;
static int nettrans(void){
    if (g_nettrans < 0) g_nettrans = getenv("NETTRANS") ? atoi(getenv("NETTRANS")) : 0;
    return g_nettrans;
}
static int nt_is_stack(uint32_t p){ return p >= 0x05000000u && p < 0x05FF0000u; }

void sub_008edcc7_lifted(CPU *c);
void sub_008edcc7(CPU *c){
    uint32_t sp = c->esp, raw = c->ecx;
    uint32_t gm = 0, drv = 0, dvt = 0, f10 = 0, before = 0;
    int log = nettrans();
    static int n;
    if (log && n < 12){
        n++;
        gm = mem_is_committed(raw + 0xcu) ? nc_dw(raw, 0xcu) : 0;
        drv = (gm && mem_is_committed(gm + 0x94u)) ? nc_dw(gm, 0x94u) : 0;
        dvt = drv ? nc_dw(drv, 0u) : 0;
        f10 = (dvt && mem_is_committed(dvt + 0x10u)) ? nc_dw(dvt, 0x10u) : 0;
        before = mem_is_committed(raw + 0x164u) ? nc_dw(raw, 0x164u) : 0;
        fprintf(stderr, "[trans] 0x8edcc7 ENTRADA raw=0x%08x ret=0x%08x"
                        " | gm=[raw+0xc]=0x%08x driver=[gm+0x94]=0x%08x vt=0x%08x"
                        " vt[0x10]=0x%08x | [+0x164]=0x%08x [+0x14]=%u"
                        " +0xc4=0x%08x +0xc8=0x%08x +0xcc=0x%08x +0x169=%u\n",
                raw, MR32(sp), gm, drv, dvt, f10, before,
                mem_is_committed(raw + 0x14u) ? nc_dw(raw, 0x14u) : 0,
                mem_is_committed(raw + 0xc4u) ? nc_dw(raw, 0xc4u) : 0,
                mem_is_committed(raw + 0xc8u) ? nc_dw(raw, 0xc8u) : 0,
                mem_is_committed(raw + 0xccu) ? nc_dw(raw, 0xccu) : 0,
                mem_is_committed(raw + 0x169u) ? (unsigned)MR8(raw + 0x169u) : 0);
        /* o objeto da conexao (raw-8 = o alocador) e o "GM" lado a lado: onde
         * esta' um objeto de classe 0xe93178 (o driver) e o que e' [gm+0x94]. */
        { uint32_t o = raw - 8u, i, hits[8];
          int nh = 0;
          if (mem_is_committed(o + 0x20u)){
              fprintf(stderr, "[trans]   conn obj=0x%08x vt=0x%08x:", o, nc_dw(o, 0u));
              for (i = 0; i < 0x20u; i += 4u) fprintf(stderr, " %08x", nc_dw(o, i));
              fprintf(stderr, " | +0x150=\"" );
              if (mem_is_committed(o + 0x158u)){
                  int k; for (k = 0; k < 24 && MR8(o + 0x158u + (uint32_t)k); k++)
                      fputc(MR8(o + 0x158u + (uint32_t)k), stderr);
              }
              fprintf(stderr, "\" | +0x160..0x16c:");
              for (i = 0x160u; i <= 0x16cu; i += 4u) fprintf(stderr, " %08x", nc_dw(o, i));
              fprintf(stderr, "\n");
          }
          if (gm && mem_is_committed(gm + 0x9cu)){
              fprintf(stderr, "[trans]   gm=0x%08x vt=0x%08x +0x88..0x9c:", gm, nc_dw(gm, 0u));
              for (i = 0x88u; i <= 0x9cu; i += 4u) fprintf(stderr, " %08x", nc_dw(gm, i));
              fprintf(stderr, "\n");
          }
          nh = (int)netop_find_vt(0x00e93178u, 0x10000000u, 0x12000000u, hits, 8);
          fprintf(stderr, "[trans]   objetos vt=0xe93178 no heap: %d", nh);
          for (i = 0; (int)i < nh && i < 8u; i++) fprintf(stderr, " @0x%08x", hits[i]);
          fprintf(stderr, "\n"); }
    }
    sub_008edcc7_lifted(c);
    if (log && n <= 12){
        uint32_t t = mem_is_committed(raw + 0x164u) ? nc_dw(raw, 0x164u) : 0;
        fprintf(stderr, "[trans] 0x8edcc7 SAIDA eax=0x%08x [+0x164]=0x%08x%s"
                        " [+0x14]=%u [t]=0x%08x [t+4]=0x%08x\n",
                c->eax, t, nt_is_stack(t) ? " (PILHA!)" : "",
                mem_is_committed(raw + 0x14u) ? nc_dw(raw, 0x14u) : 0,
                (t && mem_is_committed(t)) ? nc_dw(t, 0u) : 0,
                (t && mem_is_committed(t + 4u)) ? nc_dw(t, 4u) : 0);
    }
}
void sub_008f0b64_lifted(CPU *c);
void sub_008f0b64(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    int log = nettrans();
    static int n;
    if (log && n < 12){
        n++;
        fprintf(stderr, "[trans] 0x8f0b64 FACTORY(vt[0x10]) this=0x%08x ret=0x%08x"
                        " | a1(&out)=0x%08x a2=0x%08x a3=0x%08x a4=0x%08x a5=0x%08x"
                        " a6=0x%08x a7=0x%08x\n",
                self, MR32(sp), MR32(sp + 4u), MR32(sp + 8u), MR32(sp + 0xcu),
                MR32(sp + 0x10u), MR32(sp + 0x14u), MR32(sp + 0x18u), MR32(sp + 0x1cu));
    }
    sub_008f0b64_lifted(c);
    if (log && n <= 12)
        fprintf(stderr, "[trans] 0x8f0b64 SAIDA eax=0x%08x%s | [eax]=0x%08x\n",
                c->eax, nt_is_stack(c->eax) ? " (PILHA!)" : "",
                (c->eax && mem_is_committed(c->eax)) ? nc_dw(c->eax, 0u) : 0);
}
void sub_008efc7f_lifted(CPU *c);
void sub_008efc7f(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    int log = nettrans();
    static int n;
    if (log && n < 12){
        n++;
        fprintf(stderr, "[trans] 0x8efc7f CTOR this=0x%08x%s ret=0x%08x"
                        " | a1=0x%08x a7=0x%08x a9(driver)=0x%08x\n",
                self, nt_is_stack(self) ? " (PILHA!)" : "", MR32(sp),
                MR32(sp + 4u), MR32(sp + 0x1cu), MR32(sp + 0x24u));
    }
    sub_008efc7f_lifted(c);
    if (log && n <= 12)
        fprintf(stderr, "[trans] 0x8efc7f SAIDA eax=0x%08x%s [eax]=0x%08x\n",
                c->eax, nt_is_stack(c->eax) ? " (PILHA!)" : "",
                (c->eax && mem_is_committed(c->eax)) ? nc_dw(c->eax, 0u) : 0);
}
void sub_008cbd8e_lifted(CPU *c);
void sub_008cbd8e(CPU *c){
    uint32_t sp = c->esp, sz = MR32(sp + 4u), r;
    sub_008cbd8e_lifted(c);
    r = c->eax;
    if (nettrans() && (sz == 0x158u || nt_is_stack(r))){
        static int n;
        if (n < 16){
            n++;
            fprintf(stderr, "[trans] 0x8cbd8e new(%u) -> 0x%08x%s (ret=0x%08x)\n",
                    sz, r, nt_is_stack(r) ? " (PILHA!)" : "", MR32(sp));
        }
    }
}
/* (card t_049ea7d0) A leitura do TYPE no dispatch de pacote de sistema:
 * 0x8c2c8f(reader, &byte) e o thunk 0x8e66b8(entry, type, msg, &reader) que
 * chama o handler.  Os dois sao chamados DIRETO (call C do lift), entao
 * dispatch_patch/GTRACE nao os veem: objcopy + wrapper, como os demais. */
/* (card t_ae6813ae) NETMAXP=<n>: [conn8+0x1ac] e' o "numero de jogadores" que o
 * handler do host hello usa para dimensionar o POOL DE PLAYERS
 * (0x8ec298: eax=vt[0x1c]() -> 0x8e9f23, que devolve [conn8+0x1ac]; se > 0 ele
 * chama 0x8ea462(conn8+0x178, n, 0, 0) = pool_init(pool, n, 0, 0)).  No cliente
 * sintetico esse campo nasce 0, o pool fica com capacidade 0, 0x8ea5a2 devolve
 * 0 e o handler do tipo 3 (0x8eb7a5) escreve num player NULO -- medido no R86A:
 * `[site] 0090a6d2: this=00000004 vtbl=00000000` e o stream desalinha.
 * Knob OFF por padrao: sem NETMAXP nada disto roda. */
void sub_008e9365_lifted(CPU *c);
void sub_008e9365(CPU *c){
    uint32_t self = c->ecx;
    { static int mx = -1;
      if (mx < 0) mx = getenv("NETMAXP") ? atoi(getenv("NETMAXP")) : 0;
      if (mx > 0 && self && mem_is_committed(self + 0x1acu) && MR32(self + 0x1acu) == 0u){
          MR32(self + 0x1acu) = (uint32_t)mx;
          fprintf(stderr, "[tx]   NETMAXP=%d: [conn8+0x1ac]=%d (capacidade do pool de players"
                          " que o host hello usa em 0x8ea462)\n", mx, mx);
      } }
    if (nettrans() || nett_transport_wanted())
        fprintf(stderr, "[tx]   ENTRA 0x8e9365(dispatch) ecx=0x%08x | lista(ecx+0x23c):"
                        " count=%u head=0x%08x\n", self,
                mem_is_committed(self + 0x244u) ? nc_dw(self, 0x244u) : 0,
                mem_is_committed(self + 0x250u) ? nc_dw(self, 0x250u) : 0);
    sub_008e9365_lifted(c);
    if (nettrans() || nett_transport_wanted())
        fprintf(stderr, "[tx]   SAI   0x8e9365 eax=0x%08x | lista depois: count=%u head=0x%08x\n",
                c->eax, mem_is_committed(self + 0x244u) ? nc_dw(self, 0x244u) : 0,
                mem_is_committed(self + 0x250u) ? nc_dw(self, 0x250u) : 0);
}
void sub_008c2c8f_lifted(CPU *c);
void sub_008c2c8f(CPU *c){
    uint32_t p = MR32(c->esp + 4u);
    int log = nettrans() || nett_transport_wanted();
    sub_008c2c8f_lifted(c);
    if (log && p && mem_is_committed(p))
        fprintf(stderr, "[tx]   TYPE lido pelo dispatch: 0x%02x | reader=0x%08x data=0x%08x"
                        " bitpos=%u\n", (unsigned)MR8(p), c->ecx,
                mem_is_committed(c->ecx + 4u) ? nc_dw(c->ecx, 4u) : 0,
                mem_is_committed(c->ecx + 0x410u) ? nc_dw(c->ecx, 0x410u) : 0);
}
void sub_008e66b8_lifted(CPU *c);
void sub_008e66b8(CPU *c){
    uint32_t entry = c->ecx;
    int log = nettrans() || nett_transport_wanted();
    if (log)
        fprintf(stderr, "[tx]   DISPATCH 0x8e66b8 entry=0x%08x [0]=0x%08x [8]=0x%08x"
                        " type=%u msg=0x%08x reader=0x%08x\n",
                entry, nc_dw(entry, 0u), nc_dw(entry, 8u),
                MR32(c->esp + 4u), MR32(c->esp + 8u), MR32(c->esp + 0xcu));
    sub_008e66b8_lifted(c);
}
void sub_008b9a88_lifted(CPU *c);
void sub_008e9f2f_lifted(CPU *c);
void sub_008e9461_lifted(CPU *c);
void sub_008f9094_lifted(CPU *c);
void sub_008b9f6c_lifted(CPU *c);
extern unsigned g_ws_socket_n, g_ws_bind_n, g_ws_sendto_n, g_ws_recvfrom_n;
extern unsigned g_ws_send_n, g_ws_recv_n;
static int g_chain_nj, g_chain_ne, g_chain_nb, g_chain_nc, g_chain_np;

void sub_008b9a88(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    int log = netchain() && g_chain_nj < 12;
    if (log){
        g_chain_nj++;
        fprintf(stderr, "[join] 0x8b9a88 createAndStart ENTRADA gm/ecx=0x%08x"
                        " a0[ebp+8]=0x%08x a1[ebp+0xc]=0x%08x a2[ebp+0x10]=0x%08x"
                        " a3[ebp+0x14]=0x%08x ret=0x%08x\n",
                self, MR32(sp + 4u), MR32(sp + 8u), MR32(sp + 0xcu), MR32(sp + 0x10u),
                MR32(sp));
    }
    sub_008b9a88_lifted(c);
    if (log){
        uint32_t o = c->eax, p = (o && mem_is_committed(o + 0xcu)) ? nc_dw(o, 0xcu) : 0;
        fprintf(stderr, "[join] 0x8b9a88 SAIDA obj=0x%08x vt=0x%08x estado(+0x1c)=%u"
                        " +0x9c=0x%08x +0x228=0x%08x nome(+0xc)=0x%08x \"%s\"\n",
                o, o && mem_is_committed(o) ? nc_dw(o, 0u) : 0,
                o && mem_is_committed(o + 0x1cu) ? nc_dw(o, 0x1cu) : 0,
                o && mem_is_committed(o + 0x9cu) ? nc_dw(o, 0x9cu) : 0,
                o && mem_is_committed(o + 0x228u) ? nc_dw(o, 0x228u) : 0, p,
                (p && mem_is_committed(p)) ? (char *)&g_mem[p] : "");
    }
}
void sub_008e9f2f(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    int log = netchain() && g_chain_ne < 12;
    /* (card t_d200d196) CAPTURA do `this`: 0x8e9f2f recebe a conexao+8 em ecx e
     * e' a UNICA referencia a ela antes de [gm+0x1e8] existir (o join grava
     * depois que esta entrada retorna).  Store incondicional: e' so' um global,
     * nenhum efeito no fluxo do jogo. */
    if (self){ g_netop_conn8 = self; g_netop_conn8_n++; }
    if (log){
        g_chain_ne++;
        fprintf(stderr, "[join] 0x8e9f2f START ENTRADA this/ecx=0x%08x gm=0x%08x"
                        " a1(name)=0x%08x a2=0x%08x a3=0x%08x a4(params)=0x%08x ret=0x%08x\n",
                self, MR32(sp + 4u), MR32(sp + 8u), MR32(sp + 0xcu), MR32(sp + 0x10u),
                MR32(sp + 0x14u), MR32(sp));
    }
    sub_008e9f2f_lifted(c);
    if (log){
        uint32_t o = self - 8u;
        fprintf(stderr, "[join] 0x8e9f2f START SAIDA eax=0x%08x estado(obj+0x14/1c)=%u"
                        " +0x9c=0x%08x +0x228=0x%08x +0xc=0x%08x +0x10=0x%08x"
                        " | hub A16=0x%08x | sockets=%u send=%u\n",
                c->eax, mem_is_committed(self + 0x14u) ? nc_dw(self, 0x14u) : 0,
                mem_is_committed(self + 0x9cu) ? nc_dw(self, 0x9cu) : 0,
                mem_is_committed(self + 0x228u) ? nc_dw(self, 0x228u) : 0,
                mem_is_committed(self + 0xcu) ? nc_dw(self, 0xcu) : 0,
                mem_is_committed(self + 0x10u) ? nc_dw(self, 0x10u) : 0,
                nc_dw(0x11fcce0u, 0) ? nc_dw(nc_dw(0x11fcce0u, 0), 0xacu) : 0,
                g_ws_socket_n, g_ws_send_n);
        (void)o;
    }
}
void sub_008b9f6c(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    int log = netchain() && g_chain_nb < 12;
    if (log){
        g_chain_nb++;
        fprintf(stderr, "[join] 0x8b9f6c criador(0x8ba30f) ENTRADA gm=0x%08x"
                        " a1=0x%08x a2=0x%08x l1=0x%08x l2=0x%08x z=0x%08x"
                        " params=0x%08x a4=0x%08x ret=0x%08x | hub+0xc0=0x%08x\n",
                self, MR32(sp + 4u), MR32(sp + 8u), MR32(sp + 0xcu), MR32(sp + 0x10u),
                MR32(sp + 0x14u), MR32(sp + 0x18u), MR32(sp + 0x1cu), MR32(sp),
                nc_dw(0x11fcce0u, 0) ? nc_dw(nc_dw(0x11fcce0u, 0), 0xc0u) : 0);
    }
    sub_008b9f6c_lifted(c);
    if (log) fprintf(stderr, "[join] 0x8b9f6c criador SAIDA eax=0x%08x\n", c->eax);
}
void sub_008f9094(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    int log = netchain() && g_chain_np < 12;
    if (log){
        g_chain_np++;
        fprintf(stderr, "[join] 0x8f9094 POST(runner vt[2]) ENTRADA runner=0x%08x"
                        " a1=0x%08x a2(descr)=0x%08x a3=0x%08x a4=0x%08x ret=0x%08x\n",
                self, MR32(sp + 4u), MR32(sp + 8u), MR32(sp + 0xcu), MR32(sp + 0x10u),
                MR32(sp));
    }
    /* (card t_2614471c) NETPOSTFIX=1: o post decide "executa agora ou enfileira"
     * comparando [a1+0x28] (thread dona) com o id da thread atual (obtido de
     * [runner+0x33c0]->vt[1]()), e desiste se [a1+0x20] != 0.  Aqui os dois
     * campos do objeto de params sao medidos e, com o knob, alinhados com a
     * thread que esta' postando — forca o caminho INLINE (o job roda agora, e
     * nao numa fila que ninguem drena).  So' age quando o ret e' 0x8e9a55 (o
     * post do netcode de join). */
    { static int fx = -1;
      if (fx < 0) fx = getenv("NETPOSTFIX") ? atoi(getenv("NETPOSTFIX")) : 0;
      if (fx){
          uint32_t a1 = MR32(sp + 4u), ret = MR32(sp);
          uint32_t tm = (self && mem_is_committed(self + 0x33c0u)) ? nc_dw(self, 0x33c0u) : 0;
          uint32_t tmf = tm ? nc_dw(nc_dw(tm, 0u), 4u) : 0;
          /* 0x90eaa9 = `mov eax,[ecx+4]; ret` (nao esta' no fntab): le direto. */
          uint32_t cur = tm ? nc_dw(tm, 4u) : 0xffffffffu;
          if (ret == 0x8e9a55u && a1 && mem_is_committed(a1 + 0x28u)){
              fprintf(stderr, "[postfix] a1=0x%08x +0x20=0x%08x +0x28=0x%08x"
                              " | threadMgr=0x%08x vt[1]=0x%08x atual=0x%08x\n",
                      a1, nc_dw(a1, 0x20u), nc_dw(a1, 0x28u), tm, tmf, cur);
              if (fx >= 2){
                  MR32(a1 + 0x20u) = 0;
                  if (cur != 0xffffffffu) MR32(a1 + 0x28u) = cur;
                  fprintf(stderr, "[postfix] forcado: +0x20=0x%08x +0x28=0x%08x\n",
                          nc_dw(a1, 0x20u), nc_dw(a1, 0x28u));
              }
          }
      }
    }
    sub_008f9094_lifted(c);
    if (log) fprintf(stderr, "[join] 0x8f9094 POST SAIDA eax=0x%08x\n", c->eax);
}
void sub_008e9461(CPU *c){
    uint32_t sp = c->esp, self = c->ecx;
    int log = netchain() && g_chain_nc < 12;
    if (log){
        g_chain_nc++;
        fprintf(stderr, "[join] 0x8e9461 CALLBACK ENTRADA this=0x%08x result=0x%08x"
                        " ret=0x%08x | estado antes=%u\n", self, MR32(sp + 4u), MR32(sp),
                mem_is_committed(self + 0x14u) ? nc_dw(self, 0x14u) : 0xffffffffu);
    }
    sub_008e9461_lifted(c);
    if (log) fprintf(stderr, "[join] 0x8e9461 CALLBACK SAIDA estado=%u +0xbc=0x%08x"
                             " +0xc0=0x%08x +0x234=0x%08x +0x238=0x%08x\n",
                mem_is_committed(self + 0x14u) ? nc_dw(self, 0x14u) : 0xffffffffu,
                mem_is_committed(self + 0xbcu) ? nc_dw(self, 0xbcu) : 0,
                mem_is_committed(self + 0xc0u) ? nc_dw(self, 0xc0u) : 0,
                mem_is_committed(self + 0x234u) ? nc_dw(self, 0x234u) : 0,
                mem_is_committed(self + 0x238u) ? nc_dw(self, 0x238u) : 0);
}


/* ================= card t_5e62cfe8 — probe XLINETGT =================
 * Mede o ALVO de toda chamada indireta feita com g_bfh_exline_depth > 0
 * (ou seja, dentro da recursao de Console::execLine 0x80a45a).  Nao altera
 * resolucao: leitura pura.
 *  - classifica o alvo: ok-text/ok-modulo/com/win32, TEXT-SEM-LIFT(interp),
 *    DADOS-DA-IMAGEM(.rdata), NAO-COMMITADO, DLL-SEM-LIFT, HEAP/OUTRO, NULL;
 *  - guarda por par (site,target) contagem, profundidade maxima de execLine,
 *    .con e ultima linha do console;
 *  - imprime a primeira ocorrencia de cada par novo e TODO alvo suspeito
 *    (com bytes + backtrace guest na primeira vez);
 *  - no exit: censo por classe e top pares por frequencia.
 * Knobs: XLINETGT=1 (default OFF), XLINETGT_MAX=N (teto de pares impressos). */
extern uint32_t g_image_base;
extern fj_fn guest_fn_raw(uint32_t);
extern void guest_backtrace(CPU*, int);
extern volatile int g_bfh_exline_depth;
extern char g_bfh_lastline[200];
extern char g_bfh_cur_con[192];
static const char *xl_cls(uint32_t a, int *invalid){
    uint32_t off = a - DISPATCH_TEXT_BASE;
    *invalid = 0;
    if (a == 0){ *invalid = 1; return "NULL"; }
    if (a >= 0xE0000000u) return "com/win32(HLE)";
    if (off < DISPATCH_TEXT_SIZE){
        if (g_dtab[off] || guest_fn_raw(a) || guest_fn_at_addr(a)) return "ok-text";
        *invalid = 1; return "TEXT-SEM-LIFT(interp)";
    }
    if (a >= g_image_base && a < g_image_base + 0x00ec3000u){
        *invalid = 1; return "DADOS-DA-IMAGEM(.rdata/.data)";
    }
    if (!mem_is_committed(a)){ *invalid = 1; return "NAO-COMMITADO"; }
    if (guest_fn_raw(a) || guest_fn_at_addr(a)) return "ok-modulo";
    if (a >= 0x5c000000u && a < 0x80000000u){ *invalid = 1; return "DLL-SEM-LIFT"; }
    *invalid = 1; return "HEAP/OUTRO";
}
static void xl_dump_bytes(uint32_t a, int n){
    if (!mem_is_committed(a + (uint32_t)n - 1u)){ fprintf(stderr, "      bytes: NAO-COMMITADO\n"); return; }
    fprintf(stderr, "      bytes:");
    for (int i = 0; i < n; i++){ if (i && !(i & 15)) fprintf(stderr, "\n            "); fprintf(stderr, " %02x", MR8(a + (uint32_t)i)); }
    fprintf(stderr, "\n      ascii: \"");
    for (int i = 0; i < n; i++){ uint8_t ch = MR8(a + (uint32_t)i); fputc((ch >= 32 && ch < 127) ? ch : '.', stderr); }
    fprintf(stderr, "\"\n");
}
#define XL_NP 192
typedef struct { uint32_t site, tgt; long n; int dmax; const char *cls; int inv;
                 char con[80]; char line[80]; } xl_pair;
static xl_pair xp[XL_NP]; static int xnp, xshown, xbadshown;
static long xl_tot, xl_bad, xl_hle;
static void xl_census(void){
    fprintf(stderr, "\n[xline] censo: %ld chamadas indiretas dentro de execLine, %ld com alvo suspeito;"
                    " %d pares (site,target)\n", xl_tot, xl_bad, xnp);
    for (int r = 0; r < 24 && r < xnp; r++){
        int bi = -1; long bn = -1;
        for (int i = 0; i < xnp; i++){
            int used = 0; for (int j = 0; j < r; j++){}
            /* selecao simples: maior n ainda nao impresso (zera apos imprimir) */
            if (xp[i].n > bn) { bn = xp[i].n; bi = i; }
        }
        if (bi < 0 || bn <= 0) break;
        fprintf(stderr, "[xline] top %2d n=%-8ld %s%-28s site=%08x target=%08x dmax=%d con=\"%s\" linha=\"%s\"\n",
                r+1, xp[bi].n, xp[bi].inv ? "*" : " ", xp[bi].cls, xp[bi].site, xp[bi].tgt,
                xp[bi].dmax, xp[bi].con, xp[bi].line);
        xp[bi].n = -1;
    }
    fflush(stderr);
}
void bfh_xline_probe(CPU *c, uint32_t addr){
    static int on = -1, maxp = 24;
    if (on < 0){
        const char *e = getenv("XLINETGT");
        on = (e && *e && *e != '0') ? 1 : 0;
        { const char *m = getenv("XLINETGT_MAX"); if (m && *m) maxp = atoi(m); }
        if (on) atexit(xl_census);
    }
    if (!on || g_bfh_exline_depth <= 0) return;
    /* Caminho rapido: import Win32/COM (>= 0xE0000000) e' SEMPRE valido e e' a
     * esmagadora maioria das chamadas (medido: ~80 M por carga).  Contar sem
     * classificar evita o custo de patch_at por chamada. */
    if (addr >= 0xE0000000u){ xl_tot++; xl_hle++;
      { static long t2; if (++t2 % 2000000 == 0)
          fprintf(stderr, "[xline] tick tot=%ld hle=%ld suspeitos=%ld pares=%d depth=%d con=\"%s\"\n",
                  xl_tot, xl_hle, xl_bad, xnp, g_bfh_exline_depth,
                  g_bfh_cur_con[0] ? g_bfh_cur_con : "-"), fflush(stderr); }
      return; }
    xl_tot++;
    uint32_t site = MR32(c->esp);
    int invalid = 0;
    const char *cls = xl_cls(addr, &invalid);
    xl_pair *p = 0;
    for (int i = 0; i < xnp; i++) if (xp[i].site == site && xp[i].tgt == addr){ p = &xp[i]; break; }
    int fresh = 0;
    if (!p && xnp < XL_NP){
        p = &xp[xnp++]; fresh = 1;
        p->site = site; p->tgt = addr; p->n = 0; p->dmax = 0;
        p->cls = cls; p->inv = invalid; p->con[0] = p->line[0] = 0;
    }
    if (!p) return;
    p->n++;
    if (g_bfh_exline_depth > p->dmax) p->dmax = g_bfh_exline_depth;
    if (fresh){
        snprintf(p->con, sizeof p->con, "%s", g_bfh_cur_con[0] ? g_bfh_cur_con : "-");
        snprintf(p->line, sizeof p->line, "%s", g_bfh_lastline[0] ? g_bfh_lastline : "-");
    }
    if (invalid) xl_bad++;
    { static long tick; if (++tick % 100000 == 0)
        fprintf(stderr, "[xline] tick tot=%ld suspeitos=%ld pares=%d depth=%d target=%08x %s con=\"%s\"\n",
                xl_tot, xl_bad, xnp, g_bfh_exline_depth, addr, cls,
                g_bfh_cur_con[0] ? g_bfh_cur_con : "-"), fflush(stderr); }
    if (invalid && fresh && xbadshown < 24){
        xbadshown++;
        fprintf(stderr, "\n[xline] !!! ALVO SUSPEITO #%d depth=%d site=%08x target=%08x classe=%s\n",
                xbadshown, g_bfh_exline_depth, site, addr, cls);
        fprintf(stderr, "      eax=%08x ecx=%08x edx=%08x ebx=%08x esi=%08x edi=%08x esp=%08x ebp=%08x\n",
                c->eax, c->ecx, c->edx, c->ebx, c->esi, c->edi, c->esp, c->ebp);
        fprintf(stderr, "      arg1=%08x arg2=%08x arg3=%08x\n", MR32(c->esp+4), MR32(c->esp+8), MR32(c->esp+12));
        fprintf(stderr, "      .con=\"%s\"\n      ultima linha=\"%s\"\n", p->con, p->line);
        xl_dump_bytes(addr, 48);
        guest_backtrace(c, 12);
    }
    if (fresh && (invalid || g_bfh_exline_depth >= 2 || xshown < maxp)){
        if (!invalid) xshown++;
        fprintf(stderr, "[xline] novo depth=%d site=%08x target=%08x %s%s  con=\"%s\" linha=\"%s\"\n",
                g_bfh_exline_depth, site, addr, cls, invalid ? " (SUSPEITO)" : "", p->con, p->line);
        fflush(stderr);
    }
}
