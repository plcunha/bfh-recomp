/* pool_camera_probe.c — investigar criação da Camera.
 *
 * Descobertas-chave (medidas):
 *   1. sub_0046667d (creator que lê [116f62c] e chama vt+0x108) NUNCA chamada
 *   2. sub_0074e45f (Camera factory) NUNCA chamada
 *   3. [116f62c] = 0x16538a00 (VÁLIDO!) após loadLevel — flag NÃO é o problema
 *   4. Dados do .rodata mostram vtable PCO (0xe06444) cheia de 0x700aXXXX (RendDX9)
 *      — mas ISSO pode ser artefato do layout de linking, não o conteúdo em runtime
 *
 * OBJETIVO: medir no runtime uma vtable de PCO real.
 * O HEAPSCAN encontra PCOs com vt=0xe06254 (sub-vtable). O PCO tem main-vtable
 * em [obj+0] = 0xe06444. Vou ler ela viva e ver vt+0x108 real.
 *
 * Separatamente, interceptar a chamada RendDX9 que produz o dispatcher
 * indireto (sub_702970a0) para ver que alvo ela resolve.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void dispatch_patch(uint32_t addr, void (*fn)(CPU*));
extern void *guest_fn_at_addr(uint32_t addr);

/* ---- state tracking ---- */
static int g_ll_done = 0;      /* loadLevel já rodou? */
static uint32_t g_flag_116f62c = 0;
static uint32_t g_pco_sample = 0;   /* endereço de um PCO encontrado */

/* ---- sub_004e8f5f (Game::loadLevel) ---- */
static void cam_chain_dump(const char *when);   /* fwd: defined below */
static void cam_pm_dump(const char *when);      /* fwd: defined below */
static void cam_try_spawn(CPU *c);              /* fwd: defined below */
static uint32_t cam_heapscan_vt(uint32_t target, int *out_n); /* fwd */
static void (*orig_ll)(CPU*) = 0;
static void cam_loadlevel(CPU *c){
    static int n = 0;
    n++;
    g_ll_done = 0;
    orig_ll(c);
    g_flag_116f62c = mem_is_committed(0x116f62cu) ? MR32(0x116f62cu) : 0;
    g_ll_done = 1;
    fprintf(stderr, "[cam] loadLevel #%d done: [116f62c]=0x%08x\n",
            n, g_flag_116f62c);
    fflush(stderr);
    if (getenv("CAMCHAIN")) cam_chain_dump("after-loadLevel");
}

/* ---- Camera factory + ctor wrappers (remain from earlier) ---- */
static void (*orig_factory)(CPU*) = 0;
static void cam_factory(CPU *c){
    static long calls = 0;
    calls++;
    uint32_t t = c->ecx;
    orig_factory(c);
    fprintf(stderr, "[cam] factory #%ld this=0x%08x ret=0x%08x\n",
            calls, t, c->eax);
    fflush(stderr);
}
static void (*orig_ctor)(CPU*) = 0;
static void cam_ctor(CPU *c){
    static long calls = 0;
    calls++;
    uint32_t t = c->ecx;
    orig_ctor(c);
    uint32_t vt = mem_is_committed(t) ? MR32(t) : 0;
    fprintf(stderr, "[cam] ctor #%ld this=0x%08x vt=0x%08x %s\n",
            calls, t, vt,
            vt == 0xe1eb3c ? "(Camera!)" : "");
    fflush(stderr);
}
static void (*orig_creator)(CPU*) = 0;
static void cam_creator(CPU *c){
    static long calls = 0;
    calls++;
    fprintf(stderr, "[cam] CREATOR(0x46667d) #%ld this=0x%08x esp=0x%08x\n",
            calls, c->ecx, c->esp);
    orig_creator(c);
    fflush(stderr);
}

/* ---- CAMCHAIN: dump the live Game object and its vtable slots ----
 * Card t_a4ec92b7.  The Camera factory (0x74e45f) sits at slot +0x108 of the
 * "scene manager" vtable; the creator (0x46667d) that calls it is slot +0xc4 of
 * the Game vtable (the same vtable whose slot +0x2c is Game::loadLevel 0x4e8f5f).
 * Many call sites do `game->vt[0xc4]()`, yet the creator has 0 calls — so either
 * the LIVE game object's slot 0xc4 is a different function/stub, or the call
 * never executes.  This dump reads it directly.
 */
static uint32_t g_chain_last_game = 0;
static void cam_chain_dump(const char *when){
    uint32_t game = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0;
    uint32_t gvt = (game && mem_is_committed(game)) ? MR32(game) : 0;
    uint32_t d164 = mem_is_committed(0x11df164u) ? MR32(0x11df164u) : 0;
    uint32_t d164vt = (d164 && mem_is_committed(d164)) ? MR32(d164) : 0;
    fprintf(stderr, "[chain] %s game[0x11fd0b4]=0x%08x gvt=0x%08x", when, game, gvt);
    if (gvt && mem_is_committed(gvt + 0x2cu) && mem_is_committed(gvt + 0x10cu)){
        uint32_t s2c  = MR32(gvt + 0x2cu);   /* expect loadLevel 0x4e8f5f if Game vtable */
        uint32_t s30  = MR32(gvt + 0x30u);   /* scene-mgr getter */
        uint32_t s60  = MR32(gvt + 0x60u);
        uint32_t sc4  = MR32(gvt + 0xc4u);   /* expect creator 0x46667d */
        uint32_t s108 = mem_is_committed(gvt + 0x108u) ? MR32(gvt + 0x108u) : 0;
        fprintf(stderr, " | vt[0x2c]=0x%08x%s vt[0x30]=0x%08x vt[0x60]=0x%08x vt[0xc4]=0x%08x%s vt[0x108]=0x%08x",
                s2c,  s2c  == 0x4e8f5f ? "(loadLevel!)" : "",
                s30, s60,
                sc4,  sc4  == 0x46667d ? "(CREATOR!)"  : (sc4==0x8ae58a ? "(stub)" : ""),
                s108);
    }
    fprintf(stderr, " | d164[0x11df164]=0x%08x d164vt=0x%08x", d164, d164vt);
    if (d164vt && mem_is_committed(d164vt + 0x18u))
        fprintf(stderr, " d164vt[0x14]=0x%08x", MR32(d164vt + 0x14u));
    fprintf(stderr, "\n");
    fflush(stderr);
    g_chain_last_game = game;
}

/* ---- Médium: a cada 100 frames, inspecionar estado ---- */
/* O census roda uma vez por frame, mas o wrapper não estava pegando.
 * Vou usar uma função que eu sei que roda: sub_004882de (collectViews,
 * do slot 0x348 da engine, uma vez por frame). Mas ela não é chamada
 * quando não há view...
 *
 * Alternativa: sub_004884fd — o código que monta as linhas [census].
 * O card pai confirma que CENSUS=1 imprime cada frame, então a função
 * que gera "present N:" roda sempre.
 */
static void (*orig_census_print)(CPU*) = 0;
static void cam_census_print(CPU *c){
    static long frame = 0;
    frame++;
    
    /* Execute the original */
    orig_census_print(c);

    if (getenv("CAMCHAIN") && g_ll_done && (frame <= 3 || (frame % 100) == 0)){
        char wb[32]; snprintf(wb, sizeof wb, "frame=%ld", frame);
        cam_chain_dump(wb);
    }

    /* card t_0b473c21: PM/global identity every sampled frame after loadLevel */
    if (g_ll_done && (frame <= 3 || (frame % 100) == 0)){
        char wb[32]; snprintf(wb, sizeof wb, "frame=%ld", frame);
        cam_pm_dump(wb);
    }
    /* CAMSPAWN=1: (opt-in) build one real Camera to test the render path */
    if (getenv("CAMSPAWN") && g_ll_done){
        cam_try_spawn(c);   /* self-guards (runs once) */
    }
    
    /* Nos primeiros quadros + amostras */
    if (frame <= 3 || (frame % 100) == 0){
        uint32_t view = mem_is_committed(0x115cdc8u) ? MR32(0x115cdc8u) : 0;
        uint32_t f116 = mem_is_committed(0x116f62cu) ? MR32(0x116f62cu) : 0;
        uint32_t engine = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0;
        
        fprintf(stderr, "[cam] frame=%d engine=0x%08x view=0x%08x [116f62c]=0x%08x",
                frame, engine, view, f116);
        
        /* Se achamos PCO, ler vtable real */
        if (g_ll_done && f116 && engine){
            /* [0x11fd0b4] = engine object */
            uint32_t e = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0;
            if (e && mem_is_committed(e)){
                uint32_t evt = MR32(e);
                fprintf(stderr, " engine=0x%08x vt=0x%08x", e, evt);
                /* engine->[0x30] = renderer */
                if (evt && mem_is_committed(evt + 0x30u)){
                    uint32_t renderer = MR32(evt + 0x30u);
                    fprintf(stderr, " renderer=0x%08x", renderer);
                    if (renderer && renderer >= 0x10000000u && mem_is_committed(renderer)){
                        uint32_t rvt = MR32(renderer);
                        fprintf(stderr, " rvt=0x%08x", rvt);
                    }
                }
            }
            
            /* VARRER 19 PCOs */
            int found = 0;
            for (uint32_t p = 0x10000000u; p < 0x30000000u && found < 3; p += 0x1000u){
                if (!mem_is_committed(p)) continue;
                for (uint32_t o = 0; o < 0x1000u && found < 3; o += 4u){
                    uint32_t a = p + o, v = MR32(a);
                    if (v == 0xe06254u){
                        /* É um PCO (sub-vtable) */
                        found++;
                        uint32_t main_vt = mem_is_committed(a) ? MR32(a) : 0;
                        uint32_t vt_addr = a;
                        fprintf(stderr, " | PCO[%d]=0x%08x", found-1, a);
                        
                        /* Ler main vtable 0xe06444 */
                        uint32_t mv = 0, s108 = 0;
                        if (mem_is_committed(a)){
                            mv = MR32(a);
                            if (mv >= 0x00401000u && mem_is_committed(mv + 0x108u))
                                s108 = MR32(mv + 0x108u);
                            fprintf(stderr, " mv=0x%08x vt+108=0x%08x", mv, s108);
                        }
                    }
                }
            }
        }
        fprintf(stderr, "\n");
        fflush(stderr);
    }
}

/* ============================================================
 * card t_0b473c21 — WHO calls the setter 0x4f5290 (setLocalPlayer)?
 * Runtime caller tracing: at each wrapper entry [esp] = caller return
 * address (the instruction right after the call/jmp that dispatched here),
 * [esp+4] = first stack arg (thiscall with 1 stack arg).  guest_call_this
 * pushes 0x4947c0 as the fake return so manual probe calls are labelled.
 * ============================================================ */
extern uint32_t bfh_gcall(CPU *c, uint32_t fn, uint32_t this_, const uint32_t *args, int nargs);

static uint32_t cam_ret(CPU*c){
    return (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
}
static void (*orig_setlocal)(CPU*)=0;
static void cam_setlocal(CPU*c){
    static long n=0; n++;
    fprintf(stderr,"[sl] setLocalPlayer(0x4f5290) #%ld this=0x%08x arg=0x%08x ret=0x%08x%s\n",
            n, c->ecx, MR32(c->esp+4), cam_ret(c),
            cam_ret(c)==0x4947c0u?" (probe)":"");
    fflush(stderr);
    if (orig_setlocal) orig_setlocal(c);
}
static void (*orig_createplayer)(CPU*)=0;
static void cam_createplayer(CPU*c){
    static long n=0; n++;
    fprintf(stderr,"[sl] createPlayer(0x4f52e1) #%ld this=0x%08x arg=0x%08x ret=0x%08x%s\n",
            n, c->ecx, MR32(c->esp+4), cam_ret(c),
            cam_ret(c)==0x4947c0u?" (probe)":"");
    fflush(stderr);
    if (orig_createplayer) orig_createplayer(c);
    fprintf(stderr,"[sl]   -> createPlayer returned eax=0x%08x\n", c->eax);
    fflush(stderr);
}
static void (*orig_slot4)(CPU*)=0;
static void cam_slot4(CPU*c){
    static long n=0; n++;
    fprintf(stderr,"[sl] PM_slot4(0x4f5bc8) #%ld this=0x%08x arg=0x%08x ret=0x%08x%s\n",
            n, c->ecx, MR32(c->esp+4), cam_ret(c),
            cam_ret(c)==0x4947c0u?" (probe)":"");
    fflush(stderr);
    if (orig_slot4) orig_slot4(c);
}
static void (*orig_destroy)(CPU*)=0;
static void cam_destroy(CPU*c){
    static long n=0; n++;
    fprintf(stderr,"[sl] destroyPlayer(0x4f59f7) #%ld this=0x%08x arg=0x%08x ret=0x%08x\n",
            n, c->ecx, MR32(c->esp+4), cam_ret(c));
    fflush(stderr);
    if (orig_destroy) orig_destroy(c);
}
static void (*orig_getlocal)(CPU*)=0;
static void cam_getlocal(CPU*c){
    static long n=0; n++;
    if (orig_getlocal) orig_getlocal(c);
    if (n<=8 || (n%500)==0){
        fprintf(stderr,"[sl] getLocalPlayer(0x4f528c) #%ld this=0x%08x ret=0x%08x -> eax=0x%08x\n",
                n, c->ecx, cam_ret(c), c->eax);
        fflush(stderr);
    }
    /* trigger PM/global identity dump + optional CAMSPAWN (0x4884fd not lifted, so
     * we piggyback on this per-frame call) */
    if (n==2 || n==500 || n==2000 || n==4000){
        char wb[32]; snprintf(wb,sizeof wb,"getlocal#%ld",n);
        cam_pm_dump(wb);
    }
    if (getenv("CAMSPAWN") && (n==1000 || n==3000)){
        cam_try_spawn(c);
    }
}

/* Dump the two candidate managers and their vtables so we can SEE on a live
 * run whether [0x1175788] is the same PlayerManager class as [0x11fd0b4]. */
static void cam_pm_dump(const char *when){
    uint32_t pm  = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0;
    uint32_t pmvt= (pm && mem_is_committed(pm)) ? MR32(pm) : 0;
    uint32_t g   = mem_is_committed(0x1175788u) ? MR32(0x1175788u) : 0;
    uint32_t gvt = (g && mem_is_committed(g)) ? MR32(g) : 0;
    uint32_t loc = (pm && mem_is_committed(pm+0x6cu)) ? MR32(pm+0x6cu) : 0;
    uint32_t g38 = (gvt && mem_is_committed(gvt+0x38u)) ? MR32(gvt+0x38u) : 0;
    fprintf(stderr,"[pm] %s pm[0x11fd0b4]=0x%08x pmvt=0x%08x loc[pm+0x6c]=0x%08x"
                   " | G[0x1175788]=0x%08x Gvt=0x%08x Gvt[0x30]=0x%08x Gvt[0x38]=0x%08x%s\n",
            when, pm, pmvt, loc, g, gvt,
            (gvt&&mem_is_committed(gvt+0x30u))?MR32(gvt+0x30u):0,
            g38, g38==0x4f5290u?" (==setLocalPlayer!)":"");
    { int ncam=0; uint32_t c0=cam_heapscan_vt(0xe1eb3cu,&ncam);
      fprintf(stderr,"[pm]   Camera(0xe1eb3c) live=%d first=0x%08x\n", ncam, c0); }
    fflush(stderr);
}

/* CAMSPAWN=1: build a real Camera (vt 0xe1eb3c) via its ctor 0x74d4e0 so the
 * [census]/HEAPSCAN can see whether the render path picks up a bare Camera.
 * OFF by default; runs once, after loadLevel, at the first census frame. */
static int cam_spawned = 0;
static uint32_t cam_heapscan_vt(uint32_t target, int *out_n){
    int n=0; uint32_t first=0;
    for (uint32_t p=0x10000000u; p<0x18000000u; p+=0x1000u){
        if (!mem_is_committed(p)) continue;
        for (uint32_t o=0; o<0x1000u; o+=4u){
            uint32_t a=p+o;
            if (!mem_is_committed(a)) continue;
            if (MR32(a)==target){ if(!first)first=a; n++; }
        }
    }
    if (out_n) *out_n=n;
    return first;
}
static void cam_try_spawn(CPU*c){
    if (cam_spawned) return;
    cam_spawned=1;
    int before=0; cam_heapscan_vt(0xe1eb3cu,&before);
    /* fresh Camera object: new(0x470) via guest operator new 0x40329c */
    uint32_t sz=0x470;
    uint32_t obj = bfh_gcall(c, 0x40329cu, 0, &sz, 1);
    if (!obj || !mem_is_committed(obj)){ fprintf(stderr,"[spawn] new(0x470)=0x%08x FAILED\n",obj); fflush(stderr); return; }
    for (uint32_t i=0;i<0x470u;i+=4u) if (mem_is_committed(obj+i)) MR32(obj+i)=0;
    /* fake template arg: new(0x800), zeroed (ctor reads [+0x370],[+0x378],[+0x37c]) */
    uint32_t tsz=0x800;
    uint32_t tpl = bfh_gcall(c, 0x40329cu, 0, &tsz, 1);
    if (!tpl || !mem_is_committed(tpl)){ fprintf(stderr,"[spawn] new(0x800)=0x%08x FAILED\n",tpl); fflush(stderr); return; }
    for (uint32_t i=0;i<0x800u;i+=4u) if (mem_is_committed(tpl+i)) MR32(tpl+i)=0;
    uint32_t arg=tpl;
    uint32_t r = bfh_gcall(c, 0x74d4e0u, obj, &arg, 1);   /* ctor(obj, tpl) */
    uint32_t vt = mem_is_committed(obj) ? MR32(obj) : 0;
    int after=0; uint32_t firstobj=cam_heapscan_vt(0xe1eb3cu,&after);
    fprintf(stderr,"[spawn] ctor(0x74d4e0) obj=0x%08x ret=0x%08x vt=0x%08x (Camera=%s)"
                   " | HEAPSCAN vt=0xe1eb3c before=%d after=%d first=0x%08x\n",
            obj, r, vt, vt==0xe1eb3cu?"YES":"no", before, after, firstobj);
    fflush(stderr);
    /* register it in the CameraManager the same way the creator does
     * (creator step 0x4666ba: [CameraManager]->vt[0x38](camera)) */
    uint32_t cm = mem_is_committed(0x116f62cu) ? MR32(0x116f62cu) : 0;
    uint32_t cmvt = (cm && mem_is_committed(cm)) ? MR32(cm) : 0;
    uint32_t reg38 = (cmvt && mem_is_committed(cmvt+0x38u)) ? MR32(cmvt+0x38u) : 0;
    if (cm && reg38){
        uint32_t ca = obj;
        uint32_t rr = bfh_gcall(c, reg38, cm, &ca, 1);
        fprintf(stderr,"[spawn] register: CameraManager[0x116f62c]=0x%08x vt=0x%08x vt[0x38]=0x%08x -> ret=0x%08x\n",
                cm, cmvt, reg38, rr);
    } else {
        fprintf(stderr,"[spawn] register: CameraManager[0x116f62c]=0x%08x vt=0x%08x vt[0x38]=0x%08x (skip)\n",
                cm, cmvt, reg38);
    }
    int after2=0; uint32_t first2=cam_heapscan_vt(0xe1eb3cu,&after2);
    fprintf(stderr,"[spawn] after-register HEAPSCAN vt=0xe1eb3c total=%d first=0x%08x\n", after2, first2);
    fflush(stderr);
}

/* ---- init ---- */
void pool_camera_init(void){
    static int done = 0;
    if (done) return;
    done = 1;

    if (!getenv("CAMPROBE")) return;

    orig_ll = (void (*)(CPU*))guest_fn_at_addr(0x4e8f5f);
    if (orig_ll) dispatch_patch(0x4e8f5f, cam_loadlevel);

    /* The [census] present output happens in sub_004884fd */
    orig_census_print = (void (*)(CPU*))guest_fn_at_addr(0x4884fd);
    if (orig_census_print){
        dispatch_patch(0x4884fd, cam_census_print);
        fprintf(stderr, "[cam] census frame proxied\n");
    } else {
        fprintf(stderr, "[cam] WARNING: guest_fn_at_addr(0x4884fd)=NULL\n");
    }
    
    /* factory + ctor */
    orig_factory = (void (*)(CPU*))guest_fn_at_addr(0x74e45f);
    if (orig_factory) dispatch_patch(0x74e45f, cam_factory);
    
    orig_ctor = (void (*)(CPU*))guest_fn_at_addr(0x74d4e0);
    if (orig_ctor) dispatch_patch(0x74d4e0, cam_ctor);

    /* creator 0x46667d = Game::vt[0xc4]; confirm 0 or N calls in this run */
    orig_creator = (void (*)(CPU*))guest_fn_at_addr(0x46667d);
    if (orig_creator) dispatch_patch(0x46667d, cam_creator);

    /* card t_0b473c21: trace the setLocalPlayer chain (caller return addr) */
    orig_setlocal     = (void (*)(CPU*))guest_fn_at_addr(0x4f5290);
    if (orig_setlocal)     dispatch_patch(0x4f5290, cam_setlocal);
    orig_createplayer = (void (*)(CPU*))guest_fn_at_addr(0x4f52e1);
    if (orig_createplayer) dispatch_patch(0x4f52e1, cam_createplayer);
    orig_slot4        = (void (*)(CPU*))guest_fn_at_addr(0x4f5bc8);
    if (orig_slot4)        dispatch_patch(0x4f5bc8, cam_slot4);
    orig_destroy      = (void (*)(CPU*))guest_fn_at_addr(0x4f59f7);
    if (orig_destroy)      dispatch_patch(0x4f59f7, cam_destroy);
    orig_getlocal     = (void (*)(CPU*))guest_fn_at_addr(0x4f528c);
    if (orig_getlocal)     dispatch_patch(0x4f528c, cam_getlocal);

    fprintf(stderr, "[cam] pool_camera_init done (setLocalPlayer chain traced)\n");
}