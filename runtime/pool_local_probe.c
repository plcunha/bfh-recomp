/* pool_local_probe.c — card t_bfc645f2: achar a mensagem rede→entidades 
 * que deveria chamar setLocalPlayer.
 *
 * Intercepta:
 *   1. 0x8e66b8 — dispatch de GM (system packet), loga TYPE e handler
 *   2. 0x8eb6d0 — handler do TID 9 (join complete)
 *   3. 0x4f528c — getLocalPlayer, loga o primeiro consumidor que RECEBE 0
 *      e usa o retorno para tomar decisão (if(!p) return bail)
 *   4. netop_vt9 (0x8b10ad) — o op do EABackend (NETOPIMPL)
 *   5. 0x8f94b0 — handler do port (onde a mensagem TID chega)
 */
#include "cpu.h"
#include "module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void dispatch_patch(uint32_t addr, void (*fn)(CPU*));
extern void *guest_fn_at_addr(uint32_t addr);
extern uint32_t bfh_gcall(CPU *c, uint32_t fn, uint32_t this_, const uint32_t *args, int nargs);
extern void bfh_str_build(uint32_t, const char *, uint32_t);

/* ---------- globais ---------- */
static uint32_t g_glp_n;        /* getLocalPlayer counter */
static uint32_t g_glp_first_consumer; /* first consumer's return addr */
/* FORCEPLAYER (card t_aba8c69d): bloco real do game-logic via guest_call */
static int  g_fp_armed = 0;       /* knob FORCEPLAYER ligado */
static int  g_fp_done  = 0;       /* ja disparou */
static long g_fp_at    = 1600;    /* dispara quando getLocalPlayer #N >= FPAT */
void lp_force_player(CPU *c);     /* pre-decl (definida abaixo) */
static void lp_chain_probe(CPU *c);   /* card t_96f4a766: cadeia pos-setLocalPlayer */
static void lp_cam_probe(CPU *c);     /* card t_96f4a766: criador real da camera */
void lp_cmap_probe(CPU *c);           /* card t_969da078: mapas do CameraManager */
static void lp_ctor_probe(CPU *c);    /* card t_96f4a766: fabrica real da Camera */
static void lp_game_probe(CPU *c);    /* card t_82f704b9: Game + clientGameLogic */
static void lp_backend_probe(CPU *c);  /* card t_0454ff4b: Backend / ClientInterface */
static void lp_proc_probe(CPU *c);    /* card t_82f704b9: CreatePlayerEvent::process */
static void lp_pco_scan(CPU *c, const char *when);  /* card t_8925741e: HEAPSCAN do PCO */
static int g_pcodbg; static long g_pcodbg_at; static int g_pcodbg_scan_done;
static int g_fgame_armed, g_fgame_done;
static long g_fgame_at;
static int g_fcam_armed;
static int g_fppost_armed;            /* FPPOST: os steps REAIS depois de setLocalPlayer */
static int g_fpctor_armed;            /* FPCTOR: fabrica REAL da Camera (CameraTemplate::vt[0x50]) */
static int g_fpc_armed;               /* tentativa; definida com init=0 abaixo */
static int g_fpp_armed;

/* ---------- helpers ---------- */
static uint32_t nc_dw(uint32_t b, uint32_t o) {
    return (b && mem_is_committed(b + o)) ? MR32(b + o) : 0;
}

/* ---------- TID=9 handler (0x8eb6d0) — "join complete" ---------- */
static void (*orig_tid9)(CPU*) = 0;
static void lp_tid9(CPU *c) {
    uint32_t sp = c->esp;
    static int n = 0;
    n++;
    if (n <= 8) {
        fprintf(stderr, "[lp] TID9(0x8eb6d0) #%d this=0x%08x a1=0x%08x a2=0x%08x a3=0x%08x"
                        " ret=0x%08x | estado[this+0x14]=%u +0xc4=0x%08x +0xcc=0x%08x\n",
                n, c->ecx, MR32(sp+4), MR32(sp+8), MR32(sp+0xc), MR32(sp),
                nc_dw(c->ecx, 0x14u), nc_dw(c->ecx, 0xc4u), nc_dw(c->ecx, 0xccu));
        /* ler o texto do join: a2 = ponteiro do texto */
        uint32_t txt = MR32(sp + 8);
        if (txt && mem_is_committed(txt)) {
            char buf[128]; uint32_t i;
            for (i = 0; i < 120 && mem_is_committed(txt + i) && MR8(txt + i) >= 32; i++)
                buf[i] = (char)MR8(txt + i);
            buf[i] = 0;
            fprintf(stderr, "[lp] TID9 texto: \"%s\"\n", buf);
        }
    }
    if (orig_tid9) orig_tid9(c);
    if (n <= 8)
        fprintf(stderr, "[lp] TID9 SAIDA eax=0x%08x estado=%u\n",
                c->eax, nc_dw(c->ecx, 0x14u));
}

/* ---------- Port handler (0x8f94b0) — onde as mensagens Chegam ---------- */
static void (*orig_port_h)(CPU*) = 0;
static void lp_port_handler(CPU *c) {
    uint32_t sp = c->esp, rec = MR32(sp+4);
    static int n = 0;
    n++;
    if (n <= 8 && rec && mem_is_committed(rec)) {
        uint32_t tag = MR32(rec);
        uint32_t flags = MR32(rec+4);
        uint32_t txt_ptr = nc_dw(rec, 8);
        fprintf(stderr, "[lp] port_handler(0x8f94b0) #%d this=0x%08x rec=0x%08x"
                        " tag=0x%08x(%c%c%c%c) flags=0x%08x txt=0x%08x\n",
                n, c->ecx, rec, tag,
                (char)(tag&0xff), (char)((tag>>8)&0xff), (char)((tag>>16)&0xff), (char)((tag>>24)&0xff),
                flags, txt_ptr);
        if (txt_ptr && mem_is_committed(txt_ptr)) {
            char buf[128]; uint32_t i;
            for (i = 0; i < 120 && mem_is_committed(txt_ptr + i) && MR8(txt_ptr + i) >= 32; i++)
                buf[i] = (char)MR8(txt_ptr + i);
            buf[i] = 0;
            fprintf(stderr, "[lp] port_handler texto: \"%s\"\n", buf);
        }
    }
    if (orig_port_h) orig_port_h(c);
    if (n <= 8)
        fprintf(stderr, "[lp] port_handler SAIDA eax=0x%08x\n", c->eax);
}

/* ---------- GM dispatch (0x8e66b8) — system packet dispatch ---------- */
static void (*orig_gm_dispatch)(CPU*) = 0;
static void lp_gm_dispatch(CPU *c) {
    uint32_t sp = c->esp;
    uint32_t type = MR32(sp+4);
    uint32_t msg = MR32(sp+8);
    uint32_t reader = MR32(sp+0xc);
    static int n_gm = 0;
    n_gm++;
    if (n_gm <= 20) {
        fprintf(stderr, "[lp] GM_DISPATCH(0x8e66b8) #%d type=%u msg=0x%08x reader=0x%08x"
                        " ret=0x%08x entry=0x%08x [0]=0x%08x [8]=0x%08x\n",
                n_gm, type, msg, reader, MR32(sp),
                c->ecx, nc_dw(c->ecx, 0), nc_dw(c->ecx, 8));
        /* logar o byte lido pelo reader (o primeiro byte da mensagem) */
        if (reader && mem_is_committed(reader)) {
            uint32_t data = nc_dw(reader, 4);
            uint32_t bitpos = nc_dw(reader, 0x410);
            fprintf(stderr, "[lp]   reader data word=0x%08x bitpos=%u\n", data, bitpos);
        }
    }
    if (orig_gm_dispatch) orig_gm_dispatch(c);
}

/* ---------- getLocalPlayer (0x4f528c) — logar consumidor que usa 0 ----------
 * O chamador que RECEBE 0 e toma decisao.  Logamos os primeiros retornos
 * diferentes (o endereco de retorno) e o estado no instante.
 */
static void (*orig_getlocal)(CPU*) = 0;
static void lp_getlocal(CPU *c) {
    if (orig_getlocal) orig_getlocal(c);
    g_glp_n++;
    uint32_t ret = MR32(c->esp);
    /* Logar a primeira vez que cada chamador unico aparece com eax=0 */
    if (g_glp_n <= 20 || (g_glp_n % 1000) == 0) {
        uint32_t pm = nc_dw(0x11fd0b4u, 0);
        uint32_t loc = pm ? nc_dw(pm, 0x6cu) : 0;
        fprintf(stderr, "[lp] getLocalPlayer #%ld this=0x%08x ret=0x%08x -> eax=0x%08x"
                        " | pm[0x11fd0b4]=0x%08x [pm+0x6c]=0x%08x\n",
                (long)g_glp_n, c->ecx, ret, c->eax, pm, loc);
    }
    if ((g_glp_n % 2000) == 0)
        fprintf(stderr, "[lp] singletons #%ld: Game[0x116e390]=0x%08x CameraMgr[0x116f62c]=0x%08x"
                        " PCO-vt?\n", (long)g_glp_n, nc_dw(0x116e390u, 0), nc_dw(0x116f62cu, 0));
    /* FORCEPLAYER: dispara uma vez, depois do join, se o local ainda e' NULL */
    if (g_fp_armed && !g_fp_done && (long)g_glp_n >= g_fp_at && c->eax == 0) {
        extern void lp_force_player(CPU *);
        lp_force_player(c);
    }
    /* FPGAME (card t_82f704b9): medir/criar o Game */
    if (g_fgame_armed && !g_fgame_done && (long)g_glp_n >= g_fgame_at) {
        g_fgame_done = 1;
        lp_game_probe(c);
    }
    /* PCODBG (card t_8925741e): HEAPSCAN periodico do caminho do PCO */
    if (g_pcodbg && (long)g_glp_n >= g_pcodbg_at) {
        if (!g_pcodbg_scan_done) { g_pcodbg_scan_done = 1; lp_pco_scan(c, "pco-armed"); }
        else if ((g_glp_n % 1000) == 0) lp_pco_scan(c, "pco-periodic");
    }
}

/* ---------- EABackend op handler (0x8b10ad, vt[9] do singleton) ---------- */
static void (*orig_netop)(CPU*) = 0;
static void lp_netop(CPU *c) {
    uint32_t sp = c->esp;
    uint32_t a1 = MR32(sp+4), a2 = MR32(sp+8);
    static int n = 0;
    n++;
    if (n <= 8) {
        uint32_t tag = nc_dw(a1, 0x18);
        fprintf(stderr, "[lp] EABackend_op #%d a1=0x%08x a2=0x%08x ret=0x%08x"
                        " | tag=0x%08x flags=0x%08x\n",
                n, a1, a2, MR32(sp), tag, nc_dw(a1, 0x1c));
        /* texto do stream */
        uint32_t p = nc_dw(a1, 0xc), len = nc_dw(a1, 0x14);
        if (p && len && len < 256) {
            char buf[256]; uint32_t i;
            for (i = 0; i < len && i < 250; i++)
                buf[i] = (mem_is_committed(p+i) && MR8(p+i) >= 32) ? (char)MR8(p+i) : '.';
            buf[len<250?len:250] = 0;
            fprintf(stderr, "[lp]   stream text=%u: \"%s\"\n", len, buf);
        }
    }
    if (orig_netop) orig_netop(c);
    if (n <= 8)
        fprintf(stderr, "[lp] EABackend_op SAIDA eax=0x%08x\n", c->eax);
}

/* ---------- HOST HELLO handler (0x8ec298) — tip 2, quem dimensiona o pool ----------
 * Mede os campos que o handler usa para o pool: [conn+0x1ac] (capacidade que o
 * NETMAXP knob escreve) e o resultado de pool_init (0x8ea462).  Se MAPA/MAPB
 * (0x1f0/0x1f4) nao somarem > 0, o pool fica capacidade 0. */
static void (*orig_hello)(CPU*) = 0;
static void lp_hello(CPU *c) {
    uint32_t self = c->ecx;
    static int n = 0;
    n++;
    if (n <= 4) {
        fprintf(stderr, "[lp] HOSTHELLO(0x8ec298) #%d this=0x%08x | +0x1ac=%u +0x1f0=%u +0x1f4=%u"
                        " +0x178=0x%08x +0x14=%u\n",
                n, self,
                mem_is_committed(self+0x1acu)?nc_dw(self,0x1acu):0,
                mem_is_committed(self+0x1f0u)?nc_dw(self,0x1f0u):0,
                mem_is_committed(self+0x1f4u)?nc_dw(self,0x1f4u):0,
                mem_is_committed(self+0x178u)?nc_dw(self,0x178u):0,
                mem_is_committed(self+0x14u)?nc_dw(self,0x14u):0);
    }
    if (orig_hello) orig_hello(c);
    if (n <= 4) {
        fprintf(stderr, "[lp] HOSTHELLO SAIDA eax=0x%08x | +0x1ac=%u +0x178=0x%08x | pool cap depois\n",
                c->eax,
                mem_is_committed(self+0x1acu)?nc_dw(self,0x1acu):0,
                mem_is_committed(self+0x178u)?nc_dw(self,0x178u):0);
    }
}

/* ---------- pool_init (0x8ea462) — dimensiona o pool de players ---------- */
static void (*orig_poolinit)(CPU*) = 0;
static void lp_poolinit(CPU *c) {
    uint32_t sp = c->esp;
    static int n = 0;
    n++;
    if (n <= 6) {
        fprintf(stderr, "[lp] pool_init(0x8ea462) #%d pool=0x%08x count=%u a3=0x%08x a4=0x%08x ret=0x%08x\n",
                n, MR32(sp+4), MR32(sp+8), MR32(sp+0xc), MR32(sp+0x10), MR32(sp));
    }
    if (orig_poolinit) orig_poolinit(c);
}

/* ---------- TYPE 3 roster element handler (0x8ebcac) ----------
 * O handler do "roster element" GM (tipo 3).  E' o candidato que deveria criar
 * o Player e (para o jogador local) chamar setLocalPlayer.  Mede:
 *   - o estado do conn (this) antes/depois
 *   - quantos players o pool tem ([conn+0x1ac] / [conn+0x178])
 *   - se createPlayer (0x4f52e1) e' chamado, e por quem
 *   - se setLocalPlayer (0x4f5290) e' chamado */
static void (*orig_type3)(CPU*) = 0;
static void lp_type3(CPU *c) {
    uint32_t sp = c->esp, self = c->ecx;
    static int n = 0;
    n++;
    if (n <= 8) {
        uint32_t a1 = MR32(sp+4), a2 = MR32(sp+8), a3 = MR32(sp+0xc);
        fprintf(stderr, "[lp] TYPE3_roster(0x8ebcac) #%d this=0x%08x a1=0x%08x a2=0x%08x a3=0x%08x ret=0x%08x"
                        " | estado[this+0x14]=%u [this+0x1ac]=%u [+0x178]=0x%08x [0x214]=%u [0x218]=%u\n",
                n, self, a1, a2, a3, MR32(sp),
                mem_is_committed(self+0x14u)?nc_dw(self,0x14u):0,
                mem_is_committed(self+0x1acu)?nc_dw(self,0x1acu):0,
                mem_is_committed(self+0x178u)?nc_dw(self,0x178u):0,
                mem_is_committed(self+0x214u)?nc_dw(self,0x214u):0,
                mem_is_committed(self+0x218u)?nc_dw(self,0x218u):0);
    }
    if (orig_type3) orig_type3(c);
    if (n <= 8) {
        /* eax = o player do NETCODE criado/atualizado (0x90a6b2).  Log a vtable:
         * hfe::Player = 0xdf363c; se for OUTRA classe, NAO e' o world::Player. */
        uint32_t p = c->eax;
        uint32_t pvt = (p && mem_is_committed(p)) ? nc_dw(p,0) : 0;
        uint32_t pm = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0;
        fprintf(stderr, "[lp] TYPE3 SAIDA eax(player)=0x%08x vt=0x%08x (%s) | [this+0x214]=%u/%u"
                        " | [pm+0x6c]=0x%08x\n",
                p, pvt, pvt==0xdf363cu?"hfe::Player!":"netcode/other",
                mem_is_committed(self+0x214u)?nc_dw(self,0x214u):0,
                mem_is_committed(self+0x218u)?nc_dw(self,0x218u):0,
                pm?nc_dw(pm,0x6cu):0);
    }
}

/* ---------- TYPE 5 handler (0x8eb82a) ---------- */
static void (*orig_type5)(CPU*) = 0;
static void lp_type5(CPU *c) {
    uint32_t sp = c->esp, self = c->ecx;
    static int n = 0;
    n++;
    if (n <= 8) {
        fprintf(stderr, "[lp] TYPE5(0x8eb82a) #%d this=0x%08x a1=0x%08x a2=0x%08x ret=0x%08x"
                        " | estado[this+0x14]=%u\n",
                n, self, MR32(sp+4), MR32(sp+8), MR32(sp),
                mem_is_committed(self+0x14u)?nc_dw(self,0x14u):0);
    }
    if (orig_type5) orig_type5(c);
}

/* ---------- createPlayer (0x4f52e1) ---------- */
static void (*orig_createplayer)(CPU*) = 0;
static void lp_createplayer(CPU *c) {
    static long n = 0; n++;
    fprintf(stderr, "[lp] createPlayer(0x4f52e1) #%ld CALLED this=0x%08x ret=0x%08x\n",
            n, c->ecx, MR32(c->esp));
    if (orig_createplayer) orig_createplayer(c);
    fprintf(stderr, "[lp] createPlayer -> eax=0x%08x\n", c->eax);
}

/* ---------- setLocalPlayer (0x4f5290) ----------
 * card t_60081e67: o chamador e' o walker de container world::ObjectManager
 * vt[0xac] (0x9252af), no call site 0x9252de `call [obj->vt+0x38]` — que NAO
 * empurra argumento.  Para provar isso a entrada loga, alem de this/arg/ret,
 * a vtable do objeto (qual classe foi chamada pelo slot 0x38) e as 4 palavras
 * de pilha, e diz se o "arg" e' endereco de codigo (o sintoma medido:
 * arg=0x009252e1/0x00925348 = endereco de retorno do proprio walker). */
static void (*orig_setlocal)(CPU*) = 0;
static void lp_setlocal(CPU *c) {
    static long n = 0; n++;
    {
        uint32_t vt = (c->ecx && mem_is_committed(c->ecx)) ? nc_dw(c->ecx, 0) : 0;
        uint32_t arg = MR32(c->esp+4);
        int code = (arg >= 0x401000u && arg < 0xD21000u);
        fprintf(stderr, "[lp] **setLocalPlayer(0x4f5290) CALLED** #%ld this=0x%08x vt=0x%08x(%s) arg=0x%08x%s ret=0x%08x"
                        " | pilha: %08x %08x %08x %08x | esp=0x%08x\n",
                n, c->ecx, vt,
                vt == 0xd707acu ? "world::PlayerManager" : "?",
                arg, code ? " (ENDERECO DE CODIGO!)" : "", MR32(c->esp),
                MR32(c->esp), MR32(c->esp+4), MR32(c->esp+8), MR32(c->esp+12), c->esp);
    }
    if (orig_setlocal) orig_setlocal(c);
    fprintf(stderr, "[lp]   -> eax=0x%08x [pm+0x6c] agora=0x%08x\n",
            c->eax, (c->ecx && mem_is_committed(c->ecx+0x6cu))?nc_dw(c->ecx,0x6cu):0);
}

/* ---------- FORCEPLAYER: executar o bloco REAL do game-logic ----------
 * Card t_aba8c69d.  A premissa do card (a ponte = ServerGameLogic 0x4ff568->
 * 0x4feb87) e' FALSA: medido no lift, 0x4ff568 = hfe::dice::ServerGameLogic
 * (RTTI .?AVServerGameLogic@hfe@dice@@) e NAO referencia CreatePlayerEvent.
 * O chamador REAL de setLocalPlayer (0x4f5290) e' hfe::dice::CreatePlayerEvent
 * ::process (0x591a50, RTTI .?AVCreatePlayerEvent@hfe@dice@@), cujo corpo
 * (0x591aad->0x591ad8) faz, literalmente:
 *     player = PlayerManager[0x11fd0b4]->vt[0x78](world[0xe995a8], &name, team)
 *              (= createPlayer 0x4f5493 -> ctor hfe::Player 0x6bfa5d, vt 0xdf363c)
 *     if (event[+0xe]==0) PlayerManager->vt[0x38](player)  (= setLocalPlayer)
 * Esse e' o MENOR bloco de game-logic que chama setLocalPlayer.  Este knob
 * (FORCEPLAYER=1, OFF por padrao) o executa via bfh_gcall bem posicionado
 * (apos o join, quando PERMANENTEMENTE getLocalPlayer ainda devolve 0).  NAO
 * fabrica o player com HLE: chama a MESMA createPlayer+setLocalPlayer do jogo.
 * Atalho (rotulado): posicionamos a chamada; o cliente nao faz o dispatch. */

static int lp_heapscan_vt(uint32_t target, uint32_t *first) {
    int n = 0; *first = 0;
    for (uint32_t p = 0x10000000u; p < 0x20000000u; p += 0x1000u) {
        if (!mem_is_committed(p)) continue;
        for (uint32_t o = 0; o < 0x1000u; o += 4u) {
            uint32_t a = p + o;
            if (!mem_is_committed(a)) continue;
            if (MR32(a) == target) { if (!*first) *first = a; n++; }
        }
    }
    return n;
}

static void lp_force_player_impl(CPU *c) {
    if (g_fp_done) return;
    g_fp_done = 1;
    uint32_t pm = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0;
    uint32_t pmvt = (pm && mem_is_committed(pm)) ? MR32(pm) : 0;
    if (!pm || !pmvt) {
        fprintf(stderr, "[fp] PM invalido pm=0x%08x vt=0x%08x\n", pm, pmvt);
        return;
    }
    uint32_t world = mem_is_committed(0xe995a8u) ? MR32(0xe995a8u) : 0;
    uint32_t firstp = 0, firstc = 0;
    int npl_before = lp_heapscan_vt(0xdf363cu, &firstp);
    int ncam_before = lp_heapscan_vt(0xe1eb3cu, &firstc);
    /* std::string do nome num scratch na pilha do guest */
    extern void bfh_str_build(uint32_t, const char *, uint32_t);
    uint32_t scratch = (c->esp - 0x800u) & ~0x0fu;
    const char *nm = getenv("FPNAME");
    if (!nm || !*nm) nm = "POCHero";
    bfh_str_build(scratch, nm, (uint32_t)strlen(nm));
    /* createPlayer (PM vt[0x78] = 0x4f5493): this=PM, args={world, &name, team} */
    /* (card t_969da078) FPTEAM=<n> troca o team do createPlayer para provar de
     * onde vem [Player+0x140] (o ctor 0x6bfa5d grava [esi+0x140]=arg1=team). */
    uint32_t team = 0;
    { const char *v = getenv("FPTEAM"); if (v && *v) team = (uint32_t)strtoul(v, 0, 0); }
    uint32_t a[3]; a[0] = world; a[1] = scratch; a[2] = team;
    uint32_t player = bfh_gcall(c, 0x004f5493u, pm, a, 3);
    uint32_t pvt = (player && mem_is_committed(player)) ? MR32(player) : 0;
    fprintf(stderr, "[fp] createPlayer(0x4f5493, world=0x%08x, name=\"%s\", team=%u)"
                    " -> player=0x%08x vt=0x%08x %s | HEAPSCAN hfe::Player before=%d cam before=%d\n",
            world, nm, team, player, pvt,
            pvt == 0xdf363cu ? "(hfe::Player!)" :
            (pvt ? "(outro)" : "(null)"), npl_before, ncam_before);
    if (player && pvt == 0xdf363cu) {
        /* (card t_969da078) os DOIS campos do muro, medidos pelos GETTERS
         * reais da vtable (slot 0x60 = 0x6c491a, slot 0x108 = 0x6c49ff). */
        uint32_t g140 = bfh_gcall(c, 0x006c491au, player, a, 0);
        uint32_t g164 = bfh_gcall(c, 0x006c49ffu, player, a, 0);
        fprintf(stderr, "[wf] Player 0x%08x getter 0x6c491a([+0x140])=0x%08x"
                        " | getter 0x6c49ff([+0x164])=0x%08x   (team pedida=%u)\n",
                player, g140, g164, team);
    }
    fflush(stderr);
    if (player && pvt == 0xdf363cu) {
        uint32_t s = player;
        uint32_t r = bfh_gcall(c, 0x004f5290u, pm, &s, 1);   /* setLocalPlayer */
        uint32_t loc = mem_is_committed(pm + 0x6cu) ? MR32(pm + 0x6cu) : 0;
        fprintf(stderr, "[fp] setLocalPlayer(0x4f5290, 0x%08x) -> eax=0x%08x"
                        " | [pm+0x6c]=0x%08x %s\n",
                player, r, loc, loc == player ? "(== player, OK!)" : "");
        fflush(stderr);
    } else {
        fprintf(stderr, "[fp] createPlayer NAO devolveu hfe::Player (vt!=0xdf363c);"
                        " setLocalPlayer NAO chamado (honesto)\n");
        fflush(stderr);
    }
    /* FPPOST: os steps que process() executa DEPOIS de setLocalPlayer
     * (0x591adb vt[0x1a8](0), 0x591ae7 vt[0x64](0), depois — branch local —
     *  0x591b1b vt[0x104]([ev+0xc])), aqui com os args do evento local (=0). */
    if (g_fppost_armed && player && pvt == 0xdf363cu) {
        static const struct { const char *nm; uint32_t off; } steps[3] = {
            {"vt[0x1a8](0)  (0x6b8ddc)", 0x1a8u},
            {"vt[0x64](0)   (0x6c4c16)", 0x064u},
            {"vt[0x104](0)  (0x6b7179)", 0x104u},
        };
        uint32_t pvt2 = MR32(player);
        fprintf(stderr, "[ps] player=0x%08x vt=0x%08x ANTES: +0x140=0x%08x +0x164=0x%08x"
                        " | mgr[0x1175788]=0x%08x disp[0x11df164]=0x%08x\n",
                player, pvt2, nc_dw(player, 0x140u), nc_dw(player, 0x164u),
                nc_dw(0x1175788u, 0), nc_dw(0x11df164u, 0));
        for (int i = 0; i < 3; i++) {
            uint32_t f = (pvt2 && mem_is_committed(pvt2 + steps[i].off)) ? MR32(pvt2 + steps[i].off) : 0;
            uint32_t a1[1]; uint32_t r;
            if (!f) { fprintf(stderr, "[ps] %s: slot vazio\n", steps[i].nm); continue; }
            a1[0] = 0;
            r = bfh_gcall(c, f, player, a1, 1);
            fprintf(stderr, "[ps] %s -> fn=0x%08x eax=0x%08x | +0x140=0x%08x +0x164=0x%08x\n",
                    steps[i].nm, f, r, nc_dw(player, 0x140u), nc_dw(player, 0x164u));
            fflush(stderr);
        }
    }
    int npl_after = lp_heapscan_vt(0xdf363cu, &firstp);
    int ncam_after = lp_heapscan_vt(0xe1eb3cu, &firstc);
    fprintf(stderr, "[fp] HEAPSCAN after: hfe::Player vt=0xdf363c = %d (first=0x%08x) |"
                    " Camera vt=0xe1eb3c = %d (first=0x%08x)\n",
            npl_after, firstp, ncam_after, firstc);
    fflush(stderr);
    /* card t_96f4a766: o passo DEPOIS de setLocalPlayer */
    if (g_fpc_armed) lp_chain_probe(c);
}

/* public wrapper: lp_getlocal chama por `extern void lp_force_player(CPU*)` */
void lp_force_player(CPU *c) { lp_force_player_impl(c); }

/* ---------- FPCHAIN (card t_96f4a766) ----------
 * Mede a cadeia que vem DEPOIS de setLocalPlayer no corpo real de
 * hfe::dice::CreatePlayerEvent::process (0x591a50):
 *   0x591adb player->vt[0x1a8](0)
 *   0x591ae7 player->vt[0x64](0)
 *   0x591af0 ebx->vt[0x18](player)      <- possess/atribuicao ao "ebx"
 *   0x591af8 PlayerManager->vt[0x38](player) de novo
 *   0x591b1b player->vt[0x104]([ev+0xc]) ... 0x591b6d player->vt[0xc](...)
 * onde ebx = Game[0x116e390]->vt[0xc](id 0x1d4c2)->vt[0x20]().
 * Mede o que existe no cliente (Game, evento, PCO, CameraTemplate, Camera).
 * Nenhuma chamada nova e' feita neste modo: so' leitura (FPCHAIN=1).
 * FPPROC=1 ale' do acima chama process() REAL no objeto de evento que existir
 * (ou num evento montado em scratch, rotulado) e mede quais steps rodam. */

typedef struct { uint32_t vt; const char *name; int count; uint32_t first; } lp_scan_t;
static int g_fpc_armed = 0;   /* FPCHAIN */
static int g_fpp_armed = 0;   /* FPPROC  */

/* card t_b6bef311: o heap do MUNDO (entidades criadas por Object.create) vive
 * em 0x2a...... , FORA da janela 0x10000000..0x20000000 herdada dos cards
 * anteriores -- por isso o HEAPSCAN dava 0 mesmo com os PCO existindo.
 * PCOWIDE=1 acrescenta a segunda janela 0x20000000..0x30000000. */
static uint32_t lp_pcowide_lo = 0x20000000u, lp_pcowide_hi = 0x30000000u;
static int lp_pcowide(void) {
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("PCOWIDE"); on = (v && *v && *v != '0');
        v = getenv("PCOWIDE_LO"); if (v && *v) lp_pcowide_lo = (uint32_t)strtoul(v, 0, 0);
        v = getenv("PCOWIDE_HI"); if (v && *v) lp_pcowide_hi = (uint32_t)strtoul(v, 0, 0);
    }
    return on;
}
static void lp_scan_range(lp_scan_t *t, int n, uint32_t lo, uint32_t hi) {
    int i;
    for (uint32_t p = lo; p < hi; p += 0x1000u) {
        if (!mem_is_committed(p)) continue;
        for (uint32_t o = 0; o < 0x1000u; o += 4u) {
            uint32_t a = p + o, v;
            if (!mem_is_committed(a)) continue;
            v = MR32(a);
            for (i = 0; i < n; i++)
                if (v == t[i].vt) { if (!t[i].first) t[i].first = a; t[i].count++; }
        }
    }
}
static void lp_scan_multi(lp_scan_t *t, int n) {
    int i;
    for (i = 0; i < n; i++) { t[i].count = 0; t[i].first = 0; }
    lp_scan_range(t, n, 0x10000000u, 0x20000000u);
    if (lp_pcowide()) lp_scan_range(t, n, lp_pcowide_lo, lp_pcowide_hi);
}

static void lp_scan_dump(const char *when, lp_scan_t *t, int n) {
    int i;
    for (i = 0; i < n; i++)
        fprintf(stderr, "[ch] scan %-14s vt=0x%08x = %d (first=0x%08x) [%s]\n",
                t[i].name, t[i].vt, t[i].count, t[i].first, when);
    /* card t_b6bef311 PCODUMP=1: despeja os primeiros 0x60 bytes do primeiro
     * PCO e da primeira Camera -- floats crus (posicao/matrizes) para provar
     * que o objeto tem transform, sem depender do pipeline de render. */
    { static int pd = -1; if (pd < 0) { const char *v = getenv("PCODUMP"); pd = (v && *v && *v != '0'); }
      if (pd) {
          for (i = 0; i < n; i++) {
              if ((!strcmp(t[i].name, "PCO") || !strcmp(t[i].name, "Camera")) && t[i].first) {
                  uint32_t a = t[i].first;
                  fprintf(stderr, "[ch] dump %s @0x%08x:", t[i].name, a);
                  for (uint32_t o = 0; o < 0x60u; o += 4u)
                      fprintf(stderr, " %08x", mem_is_committed(a + o) ? MR32(a + o) : 0);
                  fprintf(stderr, "\n[ch] dump %s floats:", t[i].name);
                  for (uint32_t o = 0; o < 0x60u; o += 4u) {
                      union { uint32_t u; float f; } cv;
                      cv.u = mem_is_committed(a + o) ? MR32(a + o) : 0;
                      fprintf(stderr, " %.4g", cv.f);
                  }
                  fprintf(stderr, "\n");
              }
          }
      } }
    fflush(stderr);
}

static void lp_scan_make(lp_scan_t *t) {
    /* ordem fixa; os nomes saem do RTTI resolvido offline (tools/vtclass.py) */
    t[0].vt = 0xdf363cu; t[0].name = "Player";
    t[1].vt = 0xe06254u; t[1].name = "PlayerControlObject";
    t[2].vt = 0xe1e91cu; t[2].name = "CameraTemplate";
    t[3].vt = 0xe1eb3cu; t[3].name = "Camera";
    t[4].vt = 0xd4224cu; t[4].name = "CreatePlayerEvent";
}

/* loga o objeto de evento: campos que process() consome */
static void lp_ev_dump(const char *tag, uint32_t ev) {
    if (!ev || !mem_is_committed(ev)) { fprintf(stderr, "[ch] %s ev=0x%08x (invalido)\n", tag, ev); return; }
    char nm[40]; int i;
    for (i = 0; i < 32 && mem_is_committed(ev + 0x10u + i) && MR8(ev + 0x10u + i) >= 32; i++)
        nm[i] = (char)MR8(ev + 0x10u + i);
    nm[i] = 0;
    fprintf(stderr, "[ch] %s ev=0x%08x vt=0x%08x nome=\"%s\" +c=%u +d=%u +e(local)=%u +f=%u"
                    " team(+30)=%u +32=%u +36=%u +38=0x%08x +3c=0x%08x +40=0x%08x +44=0x%08x\n",
            tag, ev, nc_dw(ev, 0), nm, MR8(ev + 0xcu), MR8(ev + 0xdu), MR8(ev + 0xeu), MR8(ev + 0xfu),
            MR8(ev + 0x30u), MR16(ev + 0x32u), MR8(ev + 0x36u),
            nc_dw(ev, 0x38u), nc_dw(ev, 0x3cu), nc_dw(ev, 0x40u), nc_dw(ev, 0x44u));
    fflush(stderr);
}

/* contadores dos steps virtuais do hfe::Player que process() dispara */
#define LP_STEP(sym, addr, off)                                                        \
    static void (*orig_step_##sym)(CPU*) = 0;                                          \
    static void wrap_step_##sym(CPU *c) {                                              \
        static long n_ = 0;                                                            \
        n_++;                                                                          \
        if (n_ <= 6)                                                                   \
            fprintf(stderr, "[ch] Player.vt[0x%03x]=" #addr " #%ld this=0x%08x"        \
                            " a1=0x%08x ret=0x%08x\n",                                 \
                    (unsigned)(off), n_, c->ecx, MR32(c->esp + 4), MR32(c->esp));      \
        if (orig_step_##sym) orig_step_##sym(c);                                       \
        if (n_ <= 6) { fprintf(stderr, "[ch]   -> eax=0x%08x\n", c->eax); fflush(stderr); } \
    }                                                                                  \
    static void pat_step_##sym(void) {                                                 \
        orig_step_##sym = (void (*)(CPU*))guest_fn_at_addr(addr);                      \
        if (orig_step_##sym) dispatch_patch(addr, wrap_step_##sym);                    \
        else fprintf(stderr, "[ch] step 0x%08x NAO no fntab\n", (uint32_t)(addr));     \
    }

LP_STEP(p0c,    0x006b38d1u, 0x00c)
LP_STEP(p64,    0x006c4c16u, 0x064)
LP_STEP(p104,   0x006b7179u, 0x104)
LP_STEP(p1a8,   0x006b8ddcu, 0x1a8)
LP_STEP(p1cc,   0x006c4a2eu, 0x1cc)
LP_STEP(p340,   0x006c4de0u, 0x340)
LP_STEP(p404,   0x006c4f03u, 0x404)
LP_STEP(p5b8,   0x006b5113u, 0x5b8)

/* card t_ae9d8615: a CADEIA DO POSSESS, agora com GameClient vivo em
 * [0x116e390].  Lido no lift/disasm:
 *   0x591a6c  Game->vt[0x0c](*[0xd3a708]=0x1d4c2)  = QueryInterface 0x4f4a00
 *             (GameClient aceita 1 / *[0xd3a700]=0x1d4c0 / *[0xd3a708]=0x1d4c2
 *              e devolve this+0xa8; o GameServer 0x4f0345 aceita 0x1d4c1 e NAO
 *              aceita 0x1d4c2 -- por isso o `Game` base nunca serve)
 *   0x591a7e  o1->vt[0x20]()  = 0x4f075c = `mov eax,[ecx+0x18]`, e o1 = this+0xa8,
 *             logo ebx = *(GameClient+0xc0)
 *   0x591af0  ebx->vt[0x18](player) = POSSESS
 * POSSESS=1 (OFF por padrao) executa a cadeia por posicao DEPOIS do process()
 * real e mede: QI, ebx, o slot vt[0x18] do manager e o efeito (HEAPSCAN).  Se
 * *(GameClient+0xc0)==0 o possess nao tem alvo -- esse e' o elo medido. */
static int g_possess_armed;
static void lp_possess_probe(CPU *c) {
    uint32_t g = nc_dw(0x116e390u, 0), gvt, id = 0x1d4c2u;
    uint32_t qf = 0, o1 = 0, o1vt = 0, mf = 0, m = 0, mvt = 0, pf = 0;
    uint32_t pm = nc_dw(0x11fd0b4u, 0), loc = pm ? nc_dw(pm, 0x6cu) : 0;
    gvt = (g && mem_is_committed(g)) ? MR32(g) : 0;
    fprintf(stderr, "[ps] == POSSESS probe == Game[0x116e390]=0x%08x vt=0x%08x"
                    " localPlayer=0x%08x  field[GameClient+0xc0]=0x%08x\n",
            g, gvt, loc, (g && mem_is_committed(g + 0xc0u)) ? MR32(g + 0xc0u) : 0);
    if (!g || !gvt || !mem_is_committed(gvt + 0xcu)) { fprintf(stderr, "[ps] sem Game\n"); fflush(stderr); return; }
    qf = MR32(gvt + 0xcu);
    if (qf && qf != 0x008ae58au) o1 = bfh_gcall(c, qf, g, &id, 1);
    o1vt = (o1 && mem_is_committed(o1)) ? MR32(o1) : 0;
    mf = (o1vt && mem_is_committed(o1vt + 0x20u)) ? MR32(o1vt + 0x20u) : 0;
    if (mf && mf != 0x008ae58au) m = bfh_gcall(c, mf, o1, 0, 0);
    mvt = (m && mem_is_committed(m)) ? MR32(m) : 0;
    pf = (mvt && mem_is_committed(mvt + 0x18u)) ? MR32(mvt + 0x18u) : 0;
    fprintf(stderr, "[ps]   QI(0x1d4c2) via 0x%08x -> 0x%08x vt=0x%08x\n", qf, o1, o1vt);
    fprintf(stderr, "[ps]   o1->vt[0x20]() via 0x%08x -> ebx=0x%08x vt=0x%08x | possess vt[0x18]=0x%08x\n",
            mf, m, mvt, pf);
    if (pf && loc) {
        uint32_t a[1], r; a[0] = loc;
        r = bfh_gcall(c, pf, m, a, 1);
        fprintf(stderr, "[ps]   possess(0x%08x)(this=0x%08x, player=0x%08x) -> eax=0x%08x\n",
                pf, m, loc, r);
        { lp_scan_t sc[5]; lp_scan_make(sc); lp_scan_multi(sc, 5); lp_scan_dump("pos-possess", sc, 5); }
    } else {
        fprintf(stderr, "[ps]   possess NAO chamavel: %s\n",
                !pf ? "ebx nulo / vt[0x18]=0 (*(GameClient+0xc0)==0)" : "sem localPlayer");
    }
    fflush(stderr);
}

/* card t_ae9d8615: 0x80904d = busca de identificador no scope-stack do console
 * ([ecx+0x8b8] entradas de 0x94 B a partir de ecx+0x2f0; cada uma comparada por
 * 0x80f2bb = vt[0x14](&dst,4)).  O estouro de pilha medido tem eip=0x0080907b,
 * dentro desse loop.  SCOPEDBG=1 conta a profundidade e, ao chegar em
 * SCOPEDBG_MAX (default 40), imprime UMA vez os args, a ultima linha do console
 * (g_bfh_lastline) e a cadeia de EBP; depois sempre chama o corpo real. */
static void (*orig_scoped)(CPU*) = 0;
static int g_scope_depth;
static long g_scope_calls;
extern char g_bfh_lastline[200];
static void lp_scoped(CPU *c) {
    static int on = -1, maxd = 40, printed = 0;
    if (on < 0) {
        on = getenv("SCOPEDBG") ? atoi(getenv("SCOPEDBG")) : 0;
        { const char *v = getenv("SCOPEDBG_MAX"); if (v && *v) maxd = atoi(v); }
    }
    if (!on) { if (orig_scoped) orig_scoped(c); return; }
    g_scope_calls++;
    g_scope_depth++;
    if (!printed && g_scope_depth >= maxd) {
        char s0[120], s1[120]; s0[0] = s1[0] = 0;
        uint32_t a0 = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
        uint32_t a1 = (c->esp && mem_is_committed(c->esp + 8u)) ? MR32(c->esp + 8u) : 0;
        printed = 1;
        if (a0 && mem_is_committed(a0)) bfh_dump_str(a0, s0, sizeof s0);
        if (a1 && mem_is_committed(a1)) bfh_dump_str(a1, s1, sizeof s1);
        fprintf(stderr, "[scope] RECURSAO depth=%d calls=%ld this=0x%08x ret=0x%08x"
                        " arg0=0x%08x(\"%s\") arg1=0x%08x(\"%s\")\n",
                g_scope_depth, g_scope_calls, c->ecx, MR32(c->esp), a0, s0, a1, s1);
        fprintf(stderr, "[scope]   ultima linha do console: \"%s\"\n",
                g_bfh_lastline[0] ? g_bfh_lastline : "(nenhuma)");
        { uint32_t ebp = c->ebp;
          fprintf(stderr, "[scope]   EBP chain:");
          for (int i = 0; i < 12; i++) {
              if (!ebp || !mem_is_committed(ebp + 8u)) break;
              fprintf(stderr, " <- f%d:0x%08x", i, MR32(ebp + 4u));
              { uint32_t nxt = MR32(ebp); if (nxt <= ebp) break; ebp = nxt; }
          }
          fprintf(stderr, "\n"); }
        fflush(stderr);
    }
    if (orig_scoped) orig_scoped(c);
    g_scope_depth--;
}

static void lp_chain_probe(CPU *c) {
    lp_scan_t sc[5];
    uint32_t g, gvt, o1 = 0, o1vt = 0, e2 = 0, e2vt = 0;

    lp_scan_make(sc);
    lp_scan_multi(sc, 5);
    lp_scan_dump("pos-player", sc, 5);

    g   = nc_dw(0x116e390u, 0);
    gvt = (g && mem_is_committed(g)) ? MR32(g) : 0;
    fprintf(stderr, "[ch] Game[0x116e390]=0x%08x vt=0x%08x | reg[0x11df160]=0x%08x"
                    " | [0x11dc64c]=0x%08x | PM[0x11fd0b4]=0x%08x [pm+0x6c]=0x%08x\n",
            g, gvt, nc_dw(0x11df160u, 0), nc_dw(0x11dc64cu, 0),
            nc_dw(0x11fd0b4u, 0), nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu));
    if (gvt && mem_is_committed(gvt + 0x20u))
        fprintf(stderr, "[ch] Game vt[0xc]=0x%08x (stub=0x008ae58a?) vt[0x18]=0x%08x vt[0x20]=0x%08x\n",
                nc_dw(gvt, 0xcu), nc_dw(gvt, 0x18u), nc_dw(gvt, 0x20u));
    fflush(stderr);

    /* expressao exata de process(): Game->vt[0xc](0x1d4c2)->vt[0x20]() = ebx */
    if (g && gvt && mem_is_committed(gvt + 0xcu)) {
        uint32_t f = MR32(gvt + 0xcu);
        if (f && f != 0x008ae58au) {
            uint32_t a[1]; a[0] = 0x1d4c2u;
            o1 = bfh_gcall(c, f, g, a, 1);
            o1vt = (o1 && mem_is_committed(o1)) ? MR32(o1) : 0;
            fprintf(stderr, "[ch] Game.vt[0xc](0x1d4c2) -> 0x%08x vt=0x%08x\n", o1,
                    o1vt);
            if (o1vt && mem_is_committed(o1vt + 0x20u)) {
                uint32_t f2 = MR32(o1vt + 0x20u);
                fprintf(stderr, "[ch]   ->vt[0x20]=0x%08x\n", f2);
                if (f2 && f2 != 0x008ae58au) {
                    e2 = bfh_gcall(c, f2, o1, 0, 0);
                    e2vt = (e2 && mem_is_committed(e2)) ? MR32(e2) : 0;
                    fprintf(stderr, "[ch]   ->vt[0x20]() -> ebx=0x%08x vt=0x%08x"
                                    " (possess vt[0x18]=0x%08x)\n", e2, e2vt,
                            (e2vt && mem_is_committed(e2vt + 0x18u)) ? MR32(e2vt + 0x18u) : 0);
                }
            }
        } else {
            fprintf(stderr, "[ch] Game.vt[0xc] e' o stub puro-virtual 0x008ae58a"
                            " -> a expressao de process() nao pode produzir ebx\n");
        }
    }
    fflush(stderr);

    if (g_fpp_armed) {
        uint32_t ev = sc[4].first;   /* evento REAL que o cliente construiu, se houver */
        pat_step_p0c(); pat_step_p64(); pat_step_p104(); pat_step_p1a8();
        pat_step_p1cc(); pat_step_p340(); pat_step_p404(); pat_step_p5b8();
        if (ev) {
            lp_ev_dump("evento REAL do heap", ev);
        } else {
            /* nenhum CreatePlayerEvent vivo: monta um com o layout exato do ctor
             * 0x59195c (rotulado: input sintetico, funcao e dispatch REAIS). */
            uint32_t scratch = (c->esp - 0x1000u) & ~0x0fu;
            uint32_t i;
            const char *nm = getenv("FPNAME"); if (!nm || !*nm) nm = "POCHero";
            for (i = 0; i < 0x80u; i += 4u) MR32(scratch + i) = 0;
            MR32(scratch)      = 0xd4224cu;              /* vt CreatePlayerEvent */
            MR8(scratch + 0xeu) = 0;                     /* isLocal */
            for (i = 0; nm[i] && i < 31; i++) MR8(scratch + 0x10u + i) = (uint8_t)nm[i];
            MR8(scratch + 0x10u + i) = 0;
            ev = scratch;
            fprintf(stderr, "[ch] SEM CreatePlayerEvent vivo no heap -> evento sintetico"
                            " em 0x%08x (rotulado)\n", ev);
            lp_ev_dump("evento SINTETICO", ev);
        }
        { uint32_t r = bfh_gcall(c, 0x00591a50u, ev, 0, 0);
          fprintf(stderr, "[ch] process(0x591a50) -> eax=0x%08x (al=%u)\n", r, r & 0xffu);
          fflush(stderr);
          fprintf(stderr, "[ch] getLocalPlayer depois: [pm+0x6c]=0x%08x\n",
                  nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu));
          fflush(stderr); }
        lp_scan_multi(sc, 5);
        lp_scan_dump("pos-process", sc, 5);
        { uint32_t loc = nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu);
          if (loc && mem_is_committed(loc))
              fprintf(stderr, "[ch] localPlayer 0x%08x vt=0x%08x\n", loc, MR32(loc)); }
        fflush(stderr);
    }
    if (g_possess_armed) lp_possess_probe(c);
    if (g_fcam_armed) lp_cam_probe(c);   /* criador Game::vt[0xb8] (0x46667d)  */
    if (g_fpctor_armed) lp_ctor_probe(c); /* fabrica real da Camera (0x74e45f) */
}

/* public: chamado do fim de lp_force_player_impl sob FPCHAIN */
void lp_chain_entry(CPU *c) { lp_chain_probe(c); }

/* card t_96f4a766: o CRIADOR real da camera e' Game::vt[0xb8] = 0x46667d.
 * O corpo (lift f_0046667d) e':
 *     esi = PlayerManager[0x11fd0b4]->vt[0x30]()   ; getLocalPlayer (0x4f528c)
 *     if (!esi) bail                               ; <- era o muro ANTES do jogador
 *     if (!CameraManager[0x116f62c]) bail
 *     x  = esi->vt[0x60](0)
 *     cam= esi->vt[0x108](x, arg1)                 ; a camera
 *     CameraManager->vt[0x38](cam)                 ; registra
 * Este knob (FPCAM=1, OFF por padrao) chama a FUNCAO REAL 0x46667d com
 * this=0 (o corpo nao usa ecx; so' le globais) e arg1=0.  Rotulado: e' o
 * slot virtual do Game chamado por posicao, porque o objeto Game nao existe
 * no cliente ([0x116e390]==0, medido). */
static int g_fcam_armed;
static void (*orig_pv60)(CPU*) = 0;
static void wrap_pv60(CPU *c) {
    static long n = 0; n++;
    if (n <= 6) fprintf(stderr, "[cm] Player.vt[0x60](0x6c491a) #%ld this=0x%08x a1=0x%08x ret=0x%08x\n",
                        n, c->ecx, MR32(c->esp + 4), MR32(c->esp));
    if (orig_pv60) orig_pv60(c);
    if (n <= 6) { fprintf(stderr, "[cm]   -> eax=0x%08x\n", c->eax); fflush(stderr); }
}
static void (*orig_pv108)(CPU*) = 0;
static void wrap_pv108(CPU *c) {
    static long n = 0; n++;
    if (n <= 6) fprintf(stderr, "[cm] Player.vt[0x108](0x6c49ff) #%ld this=0x%08x a1=0x%08x a2=0x%08x ret=0x%08x\n",
                        n, c->ecx, MR32(c->esp + 4), MR32(c->esp + 8), MR32(c->esp));
    if (orig_pv108) orig_pv108(c);
    if (n <= 6) { fprintf(stderr, "[cm]   -> eax=0x%08x\n", c->eax); fflush(stderr); }
}


/* guest call com edx (os creators Ref2 usam edx como flag: `test edx,edx; jne return 0`) */
static uint32_t lp_gcall_edx(CPU *c, uint32_t fn, uint32_t this_, uint32_t edx,
                             const uint32_t *args, int nargs) {
    CPU save = *c;
    uint32_t r;
    c->esp -= 0x40u;
    for (int i = nargs - 1; i >= 0; i--) PUSH32(args[i]);
    PUSH32(0x004947c0u);
    c->ecx = this_; c->edx = edx;
    DISPATCH_CALL(c, fn);
    r = c->eax;
    *c = save;
    return r;
}

static void lp_cam_probe(CPU *c) {
    uint32_t cm, cmvt, a[1];
    lp_scan_t sc[5];
    cm   = nc_dw(0x116f62cu, 0);
    cmvt = (cm && mem_is_committed(cm)) ? MR32(cm) : 0;
    fprintf(stderr, "[cm] CameraManager[0x116f62c]=0x%08x vt=0x%08x vt[0x38]=0x%08x"
                    " | localPlayer=0x%08x\n",
            cm, cmvt, (cmvt && mem_is_committed(cmvt + 0x38u)) ? MR32(cmvt + 0x38u) : 0,
            nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu));
    fflush(stderr);
    orig_pv60  = (void (*)(CPU*))guest_fn_at_addr(0x006c491au);
    orig_pv108 = (void (*)(CPU*))guest_fn_at_addr(0x006c49ffu);
    if (orig_pv60)  dispatch_patch(0x006c491au, wrap_pv60);
    if (orig_pv108) dispatch_patch(0x006c49ffu, wrap_pv108);
    /* o game cria o CameraManager assim (getter preguiçoso em f_004f1b54 /
     * f_004e901f): registry[0x11df160]->vt[0x30](0xc48a, 0xc48c, 0) -> [0x116f62c].
     * Reproduzimos ESSA chamada de engine (rotulada) so' quando ele esta' NULL. */
    if (!cm) {
        uint32_t reg = nc_dw(0x11df160u, 0), regvt = (reg && mem_is_committed(reg)) ? MR32(reg) : 0;
        uint32_t f30 = (regvt && mem_is_committed(regvt + 0x30u)) ? MR32(regvt + 0x30u) : 0;
        uint32_t a3[3];
        fprintf(stderr, "[cm] registry[0x11df160]=0x%08x vt=0x%08x vt[0x30]=0x%08x\n",
                reg, regvt, f30);
        if (reg && f30) {
            a3[0] = 0xc48au; a3[1] = 0xc48cu; a3[2] = 0u;
            { uint32_t obj = bfh_gcall(c, f30, reg, a3, 3);
              fprintf(stderr, "[cm] registry.vt[0x30](0xc48a,0xc48c,0) -> 0x%08x", obj);
              if (obj && mem_is_committed(obj))
                  fprintf(stderr, " vt=0x%08x", MR32(obj));
              fprintf(stderr, "  -> [0x116f62c]\n");
              if (obj && mem_is_committed(obj)) MR32(0x116f62cu) = obj;
              fflush(stderr); }
        }
        cm   = nc_dw(0x116f62cu, 0);
        cmvt = (cm && mem_is_committed(cm)) ? MR32(cm) : 0;
        fprintf(stderr, "[cm] CameraManager depois = 0x%08x vt=0x%08x\n", cm, cmvt);
        fflush(stderr);
    }
    /* fallback: o registro de classe nao existe no cliente (vt[0x30] -> 0).
     * Chamamos o CREATOR REAL da classe que o getter do jogo instancia
     * (0xc48c = dice.bf.ClientSquadManager, creator 0x4528fd: `new(size)+ctor`,
     * edx==0 obrigatorio) e gravamos em [0x116f62c], igual ao getter 0x4f1b77. */
    if (!cm) {
        uint32_t creator = 0x004528fdu;   /* dice.bf.ClientSquadManager */
        uint32_t obj = lp_gcall_edx(c, creator, 0x00c48au, 0, 0, 0);
        fprintf(stderr, "[cm] creator 0x4528fd(ClientSquadManager, edx=0) -> 0x%08x", obj);
        if (obj && mem_is_committed(obj)) fprintf(stderr, " vt=0x%08x", MR32(obj));
        fprintf(stderr, "\n");
        if (obj && mem_is_committed(obj)) MR32(0x116f62cu) = obj;
        cm   = nc_dw(0x116f62cu, 0);
        cmvt = (cm && mem_is_committed(cm)) ? MR32(cm) : 0;
        fprintf(stderr, "[cm] [0x116f62c] depois = 0x%08x vt=0x%08x vt[0x38]=0x%08x\n",
                cm, cmvt, (cmvt && mem_is_committed(cmvt + 0x38u)) ? MR32(cmvt + 0x38u) : 0);
        fflush(stderr);
    }
    a[0] = 0;
    { uint32_t cam = bfh_gcall(c, 0x0046667du, 0, a, 1);
      fprintf(stderr, "[cm] creator 0x46667d(this=0, arg1=0) -> eax=0x%08x\n", cam);
      if (cam && mem_is_committed(cam))
          fprintf(stderr, "[cm]   camera? vt=0x%08x (esperado 0xe1eb3c)\n", MR32(cam));
      fflush(stderr); }
    lp_cmap_probe(c);
    lp_scan_make(sc);
    lp_scan_multi(sc, 5);
    lp_scan_dump("pos-creator", sc, 5);
}

/* card t_96f4a766: FPCTOR — a fabrica REAL da Camera e' CameraTemplate::vt[0x50]
 * = 0x74e45f (corpo, lift f_0074e45f: `new(0x470)` + ctor 0x74d4e0, SEM
 * pre-condicao).  O cliente nunca instancia CameraTemplate (HEAPSCAN 0), entao
 * o slot nunca e' despachado; aqui a fabrica e' chamada por posicao (rotulado).
 * Se a fabrica nao devolver o ponteiro, repetimos o par real
 * operator new (0x40329c) + ctor (0x74d4e0). */
static void lp_ctor_probe(CPU *c) {
    lp_scan_t sc[5];
    uint32_t a1[1], cam, camvt;
    lp_scan_make(sc);
    a1[0] = 0;
    cam = bfh_gcall(c, 0x0074e45fu, 0, a1, 1);
    camvt = (cam && mem_is_committed(cam)) ? MR32(cam) : 0;
    fprintf(stderr, "[ct] factory 0x74e45f(this=0, arg=0) -> 0x%08x vt=0x%08x\n", cam, camvt);
    if (camvt != 0xe1eb3cu) {
        uint32_t na[1], p2, ca[1], r;
        na[0] = 0x470u;
        p2 = bfh_gcall(c, 0x0040329cu, 0, na, 1);          /* operator new(0x470) */
        fprintf(stderr, "[ct] operator new(0x470) -> 0x%08x\n", p2);
        if (p2 && mem_is_committed(p2)) {
            ca[0] = 0;
            r = bfh_gcall(c, 0x0074d4e0u, p2, ca, 1);      /* ctor Camera */
            fprintf(stderr, "[ct] ctor 0x74d4e0(this=0x%08x) -> eax=0x%08x vt agora=0x%08x\n",
                    p2, r, MR32(p2));
        }
    }
    fflush(stderr);
    lp_scan_multi(sc, 5);
    lp_scan_dump("pos-ctor", sc, 5);
}

/* ---------- FPGAME (card t_82f704b9): quem deveria criar o Game ----------
 * Medido no lift (recomp/lift/gen-exe-C):
 *   f_00408d3b  "startServer": o passo de load-level do CLIENTE.
 *      0x408ee1  std::string("Game")   ([0x12b9514] = std::string::ctor)
 *      0x408ef1  f_004065fc(desc, &str, &0x116e390, [0x1d4c0], [0x1d8aa], 2)
 *      0x408f22  ClassManager[0x11df160]->vt[0x40](desc)   <-- CRIA o Game
 *      0x408f32  [0x116e390]->vt[0xc]([0xd3a6d8]) ...
 *      0x408fc3  f_00452f30([0xd3a6d4]=0x1d8af serverGameLogic)
 *      0x409103  f_00452f30([0xd3a6d0]=0x1d8ae clientGameLogic) <- [0x116f628]
 *   quem chama 0x408d3b: 0x40a2d6 (f_0040a2d6, "estado start": if([this+0xb6]) skip),
 *      0x410604 (dispatch de estado f_0040f81b), 0x401f4d (condicoes "playNow").
 *   f_00452f30(id) = getter REAL por id: destroi [0x116f628] e o repopula com
 *      ClassManager->vt[0x30](id, [0xd3a6cc], 0).
 *   f_00463ca6(cm) = a rotina de registro das 4 classes dice.bf.* (ZERO chamadores
 *      no lift -> o cliente nunca as registra).
 * Este knob so' MEDE (FPGAME=1) e, em level>=2, chama a rotina de registro do
 * proprio jogo; level>=3 tenta a criacao do Game pelo bloco/descriptor real.
 */
static int  g_fgame_level = 1;
static long g_fgame_at = 900;
static uint32_t g_fgame_this;    /* this do primeiro 0x408d3b visto */

static void (*orig_ssrv)(CPU*) = 0;      /* 0x408d3b startServer   */
/* (card t_0454ff4b) MEDIDO no disasm: dentro de 0x408d3b,
 *   0x408eac  ecx = [0x11df15c] (SettingsRepostitory, vt 0xe76394)
 *   0x408ec3  call vt[0x50]("GSIsServer", &out)      -> al
 *   0x408ed7  cmp [ebp+0x4f],0 / je 0x409093         <- CLIENTE
 *   0x408f22  cm->vt[0x40](desc{name="Game", id1=0x1d4c0, id2=0x1d8aa})  <- SERVIDOR
 *   0x4090d4  cm->vt[0x40](desc{name="Game", id1=0x1d4c0, id2=0x1d8ab})  <- CLIENTE
 * Ou seja: 0x408f22 nao e' setter orfao, e' um STATE GATE na setting
 * "GSIsServer".  GSSERVER=1 escreve a setting pelo setter do proprio jogo
 * (SettingsRepostitory vt[0x54] = 0x857561 -> 0x85736b(name, &byte)) antes do
 * startServer, para medir o 0x408f22 rodando. */
static void lp_gs_server(CPU *c, int on)
{
    uint32_t repo = nc_dw(0x11df15cu, 0);
    uint32_t rvt  = (repo && mem_is_committed(repo)) ? MR32(repo) : 0;
    uint32_t fget = (rvt && mem_is_committed(rvt + 0x50u)) ? MR32(rvt + 0x50u) : 0;
    uint32_t fset = (rvt && mem_is_committed(rvt + 0x54u)) ? MR32(rvt + 0x54u) : 0;
    uint32_t s = (c->esp - 0x800u) & ~0x0fu, buf = s + 0x40u, a[2], before = 0xee, after = 0xee;
    if (!repo || !rvt) { fprintf(stderr, "[gs] SettingsRepostitory ausente\n"); return; }
    bfh_str_build(s, "GSIsServer", 10);
    if (fget) { a[0] = s; a[1] = buf; bfh_gcall(c, fget, repo, a, 2); before = MR8(buf); }
    fprintf(stderr, "[gs] GSIsServer antes=%u (repo=0x%08x vt=0x%08x vt[0x50]=0x%08x vt[0x54]=0x%08x)\n",
            before, repo, rvt, fget, fset);
    if (on && fset) {
        MR8(buf) = 1;
        a[0] = s; a[1] = buf;
        bfh_gcall(c, fset, repo, a, 2);
        if (fget) { MR8(buf) = 0xee; bfh_gcall(c, fget, repo, a, 2); after = MR8(buf); }
        fprintf(stderr, "[gs] GSIsServer depois=%u -> 0x408f22 (variante SERVIDOR) deve rodar\n", after);
    }
    fflush(stderr);
}
static void wrap_ssrv(CPU *c) {
    static long n = 0; n++;
    uint32_t sp = c->esp, g = nc_dw(0x116e390u, 0);
    { static int on = -1;
      if (on < 0) { const char *v = getenv("GSSERVER"); on = (v && *v) ? atoi(v) : 0; }
      if (n == 1) lp_gs_server(c, on); }
    if (n <= 10)
        fprintf(stderr, "[gm] startServer(0x408d3b) #%ld this=0x%08x a1=0x%08x a2=0x%08x ret=0x%08x"
                        " | Game=0x%08x ClassMgr=0x%08x | [0x116f628]=0x%08x [0x116f62c]=0x%08x\n",
                n, c->ecx, MR32(sp + 4), MR32(sp + 8), MR32(sp), g,
                nc_dw(0x11df160u, 0), nc_dw(0x116f628u, 0), nc_dw(0x116f62cu, 0));
    if (!g_fgame_this) g_fgame_this = c->ecx;
    fflush(stderr);
    if (orig_ssrv) orig_ssrv(c);
    { static int bk = -1; if (bk < 0) { const char *v = getenv("BACKEND"); bk = (v && *v) ? 1 : 0; }
      if (bk) lp_backend_probe(c); }
    if (g_fgame_level >= 5 && n == 1) lp_proc_probe(c);
    g = nc_dw(0x116e390u, 0);
    if (n <= 10) {
        fprintf(stderr, "[gm] startServer -> eax=0x%08x (al=%u) | Game depois=0x%08x vt=0x%08x"
                        " | [0x116f628]=0x%08x [0x116f62c]=0x%08x\n",
                c->eax, c->eax & 0xffu, g, (g && mem_is_committed(g)) ? MR32(g) : 0,
                nc_dw(0x116f628u, 0), nc_dw(0x116f62cu, 0));
        fflush(stderr);
    }
}

static void (*orig_ststart)(CPU*) = 0;   /* 0x40a2d6 estado:start */
static void wrap_ststart(CPU *c) {
    static long n = 0; n++;
    if (n <= 10)
        fprintf(stderr, "[gm] stateStart(0x40a2d6) #%ld this=0x%08x [this+0xb6]=%u"
                        " [this+0x118]=0x%08x | Game=0x%08x\n",
                n, c->ecx, nc_dw(c->ecx, 0xb6u), nc_dw(c->ecx, 0x118u), nc_dw(0x116e390u, 0));
    fflush(stderr);
    if (orig_ststart) orig_ststart(c);
    if (n <= 10) {
        fprintf(stderr, "[gm]   -> eax=0x%08x (al=%u) | Game=0x%08x\n",
                c->eax, c->eax & 0xffu, nc_dw(0x116e390u, 0));
        fflush(stderr);
    }
}

static void (*orig_plnow)(CPU*) = 0;     /* 0x401d54 condicoes do "playNow" */
static void wrap_plnow(CPU *c) {
    static long n = 0; n++;
    if (n <= 6) fprintf(stderr, "[gm] playNow-cond(0x401d54) #%ld | Game=0x%08x\n",
                        n, nc_dw(0x116e390u, 0));
    if (orig_plnow) orig_plnow(c);
    if (n <= 6) { fprintf(stderr, "[gm]   -> Game=0x%08x\n", nc_dw(0x116e390u, 0)); fflush(stderr); }
}

static void (*orig_cglog)(CPU*) = 0;     /* 0x45284c creator clientGameLogic */
static void wrap_cglog(CPU *c) {
    static long n = 0; n++;
    if (orig_cglog) orig_cglog(c);
    fprintf(stderr, "[gm] creator 0x45284c(clientGameLogic) #%ld this=0x%08x edx=0x%08x -> 0x%08x vt=0x%08x\n",
            n, c->ecx, c->edx, c->eax,
            (c->eax && mem_is_committed(c->eax)) ? MR32(c->eax) : 0);
    fflush(stderr);
}

static void (*orig_regcls)(CPU*) = 0;    /* 0x463ca6 registro das classes dice.bf.* */
static void wrap_regcls(CPU *c) {
    static long n = 0; n++;
    if (n <= 4)
        fprintf(stderr, "[gm] registerClasses(0x463ca6) #%ld ecx=0x%08x arg=0x%08x\n",
                n, c->ecx, MR32(c->esp + 4));
    if (orig_regcls) orig_regcls(c);
    if (n <= 4) { fprintf(stderr, "[gm]   -> eax=0x%08x\n", c->eax); fflush(stderr); }
}

static void (*orig_cmlookup)(CPU*) = 0;  /* 0x86012c ClassManager key->creator */
static void wrap_cmlookup(CPU *c) {
    static long n = 0; n++;
    uint32_t sp = c->esp, key = MR32(sp + 4), outp = MR32(sp + 8);
    if (orig_cmlookup) orig_cmlookup(c);
    if (n <= 40) {
        uint32_t o = (outp && mem_is_committed(outp)) ? MR32(outp) : 0;
        fprintf(stderr, "[gm] ClassMgr.lookup(0x86012c) #%ld key=0x%x -> al=%u creator=0x%08x\n",
                n, key, c->eax & 0xffu, o);
        fflush(stderr);
    }
}

/* chamada guest com FRAME proprio (ebp valido): necessario para funcoes que o
 * lift pegou sem prologo (ex.: 0x463ca6 usa [ebp+8] e [ebp-0x28] mas nao faz
 * push ebp/mov ebp,esp).  Monta arg1..argN + retorno sentinela numa area nova da
 * pilha do guest e aponta ebp para o frame, como o epilogo do chamador faria. */
static uint32_t lp_gcall_frame(CPU *c, uint32_t fn, uint32_t this_, uint32_t edx,
                               const uint32_t *args, int nargs) {
    CPU save = *c;
    uint32_t sp = (c->esp - 0x1000u) & ~0x0fu;
    uint32_t r;
    c->esp = sp;
    for (int i = nargs - 1; i >= 0; i--) PUSH32(args[i]);
    PUSH32(0x004947c0u);          /* retorno de mentira */
    c->ebp = c->esp - 4u;         /* [ebp+4]=ret, [ebp+8]=arg1, [ebp-0xXX]=locals */
    c->ecx = this_; c->edx = edx;
    DISPATCH_CALL(c, fn);
    r = c->eax;
    *c = save;
    return r;
}

/* getter REAL por id (0x452f30): destroi/repopula [0x116f628] */
static uint32_t lp_game_logic(CPU *c, uint32_t id) {
    uint32_t r = bfh_gcall(c, 0x00452f30u, id, 0, 0);
    uint32_t o = nc_dw(0x116f628u, 0);
    fprintf(stderr, "[gm] getter 0x452f30(id=0x%x) -> eax=0x%08x | [0x116f628]=0x%08x vt=0x%08x\n",
            id, r, o, (o && mem_is_committed(o)) ? MR32(o) : 0);
    fflush(stderr);
    return o;
}

/* lookup pelo ClassManager: cm->vt[0x30](key, arg2, edx) */
static uint32_t lp_cm_make(CPU *c, uint32_t key, uint32_t arg2, uint32_t edx) {
    uint32_t cm = nc_dw(0x11df160u, 0);
    uint32_t cmvt = (cm && mem_is_committed(cm)) ? MR32(cm) : 0;
    uint32_t f30 = (cmvt && mem_is_committed(cmvt + 0x30u)) ? MR32(cmvt + 0x30u) : 0;
    uint32_t a[3], o;
    if (!cm || !f30) { fprintf(stderr, "[gm] cm/vt[0x30] invalido\n"); return 0; }
    a[0] = key; a[1] = arg2; a[2] = edx;
    o = bfh_gcall(c, f30, cm, a, 3);
    fprintf(stderr, "[gm] ClassMgr.vt[0x30](0x%x, 0x%x, 0x%x) -> 0x%08x vt=0x%08x\n",
            key, arg2, edx, o, (o && mem_is_committed(o)) ? MR32(o) : 0);
    fflush(stderr);
    return o;
}

static int g_proc_done;
static void lp_proc_probe(CPU *c) {
    static lp_scan_t sc[6];
    if (g_proc_done) return; g_proc_done = 1;
    sc[0].vt = 0xd438ccu; sc[0].name = "UIGame";
    sc[1].vt = 0xd43fbcu; sc[1].name = "Game";
    sc[2].vt = 0xd7278cu; sc[2].name = "ClientGameLogic";
    sc[3].vt = 0xe1e91cu; sc[3].name = "CameraTemplate";
    sc[4].vt = 0xe1eb3cu; sc[4].name = "Camera";
    sc[5].vt = 0xe06254u; sc[5].name = "PCO";
        /* quem 'process' usa como ebx: Game->vt[0xc](0x1d4c2)->vt[0x20]() */
        { uint32_t g = nc_dw(0x116e390u, 0);
          if (g && mem_is_committed(g)) {
              uint32_t gvt = MR32(g);
              uint32_t fc = (gvt && mem_is_committed(gvt + 0xcu)) ? MR32(gvt + 0xcu) : 0;
              fprintf(stderr, "[gm] proc-probe: Game=0x%08x vt=0x%08x vt[0xc]=0x%08x\n", g, gvt, fc);
              if (fc && fc != 0x008ae58au) {
                  uint32_t a2[1], o1, o1vt, f20, ebx;
                  a2[0] = 0x1d4c2u;
                  o1 = bfh_gcall(c, fc, g, a2, 1);
                  o1vt = (o1 && mem_is_committed(o1)) ? MR32(o1) : 0;
                  f20 = (o1vt && mem_is_committed(o1vt + 0x20u)) ? MR32(o1vt + 0x20u) : 0;
                  fprintf(stderr, "[gm]   vt[0xc] -> 0x%08x vt=0x%08x vt[0x20]=0x%08x\n", o1, o1vt, f20);
                  if (f20 && f20 != 0x008ae58au) {
                      ebx = bfh_gcall(c, f20, o1, 0, 0);
                      fprintf(stderr, "[gm]   ebx(conn?) = 0x%08x vt=0x%08x | +0x8=0x%08x"
                                      " +0x24=0x%08x(->vt=0x%08x) +0x2c=0x%08x(->vt=0x%08x)\n",
                              ebx, (ebx && mem_is_committed(ebx)) ? MR32(ebx) : 0,
                              nc_dw(ebx, 0x8u), nc_dw(ebx, 0x24u),
                              (nc_dw(ebx, 0x24u) && mem_is_committed(nc_dw(ebx, 0x24u)))
                                  ? MR32(nc_dw(ebx, 0x24u)) : 0,
                              nc_dw(ebx, 0x2cu),
                              (nc_dw(ebx, 0x2cu) && mem_is_committed(nc_dw(ebx, 0x2cu)))
                                  ? MR32(nc_dw(ebx, 0x2cu)) : 0);
                  }
              }
          }
          fflush(stderr); }
        /* CreatePlayerEvent::process (0x591a50) REAL: medir a cadeia
         * possess -> PCO -> CameraTemplate -> Camera (task 3 do card). */
        uint32_t ev = 0, pm = nc_dw(0x11fd0b4u, 0);
        lp_scan_t e1[1];
        e1[0].vt = 0xd4224cu; e1[0].name = "CreatePlayerEvent";
        lp_scan_multi(e1, 1);
        ev = e1[0].first;
        pat_step_p0c(); pat_step_p64(); pat_step_p104(); pat_step_p1a8();
        pat_step_p1cc(); pat_step_p340(); pat_step_p404(); pat_step_p5b8();
        if (!ev) {
            uint32_t scratch = (c->esp - 0x1800u) & ~0x0fu, i;
            const char *nm = getenv("FPNAME"); if (!nm || !*nm) nm = "POCHero";
            for (i = 0; i < 0x80u; i += 4u) MR32(scratch + i) = 0;
            MR32(scratch) = 0xd4224cu; MR8(scratch + 0xeu) = 0;
            for (i = 0; nm[i] && i < 31; i++) MR8(scratch + 0x10u + i) = (uint8_t)nm[i];
            MR8(scratch + 0x10u + i) = 0;
            ev = scratch;
        }
        fprintf(stderr, "[gm] process(0x591a50) ev=0x%08x Game=0x%08x pm=0x%08x\n",
                ev, nc_dw(0x116e390u, 0), pm);
        { uint32_t r = bfh_gcall(c, 0x00591a50u, ev, 0, 0);
          fprintf(stderr, "[gm] process -> eax=0x%08x (al=%u) | [pm+0x6c]=0x%08x\n",
                  r, r & 0xffu, nc_dw(pm, 0x6cu));
          fflush(stderr); }
        lp_scan_multi(sc, 6); lp_scan_dump("pos-process", sc, 6);
}

static void lp_game_probe(CPU *c) {
    static lp_scan_t sc[6];
    uint32_t cm, cmvt, gs, gsvt, g;
    sc[0].vt = 0xd438ccu; sc[0].name = "UIGame";
    sc[1].vt = 0xd43fbcu; sc[1].name = "Game";
    sc[2].vt = 0xd7278cu; sc[2].name = "ClientGameLogic";
    sc[3].vt = 0xe1e91cu; sc[3].name = "CameraTemplate";
    sc[4].vt = 0xe1eb3cu; sc[4].name = "Camera";
    sc[5].vt = 0xe06254u; sc[5].name = "PCO";

    cm = nc_dw(0x11df160u, 0); cmvt = (cm && mem_is_committed(cm)) ? MR32(cm) : 0;
    gs = nc_dw(0x11df15cu, 0); gsvt = (gs && mem_is_committed(gs)) ? MR32(gs) : 0;
    g  = nc_dw(0x116e390u, 0);
    fprintf(stderr, "[gm] == FPGAME level=%d ==\n", g_fgame_level);
    fprintf(stderr, "[gm] Game[0x116e390]=0x%08x vt=0x%08x | ClassMgr[0x11df160]=0x%08x vt=0x%08x"
                    " | [0x11df15c]=0x%08x vt=0x%08x | [0x11df164]=0x%08x\n",
            g, (g && mem_is_committed(g)) ? MR32(g) : 0, cm, cmvt, gs, gsvt, nc_dw(0x11df164u, 0));
    fprintf(stderr, "[gm] [0x116f628]=0x%08x [0x116f62c]=0x%08x | [0x1174d94]=0x%08x vt=0x%08x"
                    " | PM=0x%08x local=0x%08x\n",
            nc_dw(0x116f628u, 0), nc_dw(0x116f62cu, 0), nc_dw(0x1174d94u, 0),
            (nc_dw(0x1174d94u, 0) && mem_is_committed(nc_dw(0x1174d94u, 0))) ? MR32(nc_dw(0x1174d94u, 0)) : 0,
            nc_dw(0x11fd0b4u, 0), nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu));
    fflush(stderr);
    lp_scan_multi(sc, 6); lp_scan_dump("pos-game", sc, 6);

    /* 1) as classes dice.bf.* estao no ClassManager? (depois da criacao, no fim) */
    if (g_fgame_level >= 2) {
        /* 2) criar o dice.bf.clientGameLogic pelo CREATOR REAL do jogo (0x45284c:
         *    new(0x474)+ctor 0x505519 -> vt 0xd7278c) e instala'-lo no slot que o
         *    getter do engine (0x452f30) usa: [0x116f628] (mesma semantica:
         *    destroi o antigo por vt[8] e grava o novo). */
        uint32_t old = nc_dw(0x116f628u, 0), cgl;
        if (old && mem_is_committed(old)) {
            uint32_t ovt = MR32(old);
            uint32_t dfn = (ovt && mem_is_committed(ovt + 8u)) ? MR32(ovt + 8u) : 0;
            fprintf(stderr, "[gm] destruindo gameLogic antigo 0x%08x vt=0x%08x (vt[8]=0x%08x)\n",
                    old, ovt, dfn);
            if (dfn && dfn != 0x008ae58au) bfh_gcall(c, dfn, old, 0, 0);
        }
        cgl = lp_gcall_edx(c, 0x0045284cu, 0x1d8aeu, 0, 0, 0);
        fprintf(stderr, "[gm] creator 0x45284c(clientGameLogic, edx=0) -> 0x%08x vt=0x%08x (esperado 0xd7278c)\n",
                cgl, (cgl && mem_is_committed(cgl)) ? MR32(cgl) : 0);
        if (cgl && mem_is_committed(cgl)) {
            MR32(0x116f628u) = cgl;
            fprintf(stderr, "[gm] [0x116f628] = 0x%08x (vt=0x%08x)\n", cgl, MR32(cgl));
        }
        fflush(stderr);
    }

    if (g_fgame_level >= 3) {
        /* 4) criar o Game pelo descriptor + ClassManager->vt[0x40], exatamente
         * como 0x408ee1..0x408f22 (nenhum argumento fabricado: os mesmos ids). */
        uint32_t scratch = (c->esp - 0x2000u) & ~0x0fu;
        uint32_t strbuf = scratch, desc = scratch + 0x40u;
        uint32_t ctor_str = MR32(0x12b9514u), a5[2], d5[5], o;
        uint32_t f40 = (cmvt && mem_is_committed(cmvt + 0x40u)) ? MR32(cmvt + 0x40u) : 0;
        uint32_t i;
        for (i = 0; i < 0x60u; i += 4u) MR32(strbuf + i) = 0;
        a5[0] = 0xd60998u;                       /* literal "Game" */
        if (ctor_str) bfh_gcall(c, ctor_str, strbuf, a5, 1);
        d5[0] = strbuf; d5[1] = 0x116e390u; d5[2] = 0x1d4c0u; d5[3] = 0x1d8abu; d5[4] = 2u;
        fprintf(stderr, "[gm] descriptor CLIENTE (0x409093..0x4090d7): ids 0x%x,0x%x (0x1d8ab = variante"
                        " cliente; 0x1d8aa = GameServer)\n", d5[2], d5[3]);
        bfh_gcall(c, 0x004065fcu, desc, d5, 5);  /* ctor do descriptor */
        fprintf(stderr, "[gm] descriptor: [0x1c]=0x%08x [0x20]=0x%08x [0x24]=0x%08x [0x28]=0x%08x\n",
                nc_dw(desc, 0x1cu), nc_dw(desc, 0x20u), nc_dw(desc, 0x24u), nc_dw(desc, 0x28u));
        if (!f40) { fprintf(stderr, "[gm] ClassMgr.vt[0x40] NULL\n"); }
        else {
            uint32_t a1[1]; a1[0] = desc;
            o = bfh_gcall(c, f40, cm, a1, 1);
            g = nc_dw(0x116e390u, 0);
            fprintf(stderr, "[gm] ClassMgr.vt[0x40](desc) -> eax=0x%08x | Game[0x116e390]=0x%08x vt=0x%08x\n",
                    o, g, (g && mem_is_committed(g)) ? MR32(g) : 0);
            fflush(stderr);
            /* a expressao EXATA que process() faz: Game->vt[0xc](0x1d4c2)->vt[0x20]() */
            if (g && mem_is_committed(g)) {
                uint32_t gvt = MR32(g);
                uint32_t fc = (gvt && mem_is_committed(gvt + 0xcu)) ? MR32(gvt + 0xcu) : 0;
                if (fc && fc != 0x008ae58au) {
                    uint32_t a2[1]; a2[0] = 0x1d4c2u;
                    uint32_t o1 = bfh_gcall(c, fc, g, a2, 1);
                    uint32_t o1vt = (o1 && mem_is_committed(o1)) ? MR32(o1) : 0;
                    fprintf(stderr, "[gm] Game.vt[0xc](0x1d4c2) -> 0x%08x vt=0x%08x\n", o1, o1vt);
                    if (o1vt && mem_is_committed(o1vt + 0x20u)) {
                        uint32_t f20 = MR32(o1vt + 0x20u);
                        if (f20 && f20 != 0x008ae58au) {
                            uint32_t e2 = bfh_gcall(c, f20, o1, 0, 0);
                            uint32_t e2vt = (e2 && mem_is_committed(e2)) ? MR32(e2) : 0;
                            fprintf(stderr, "[gm]   ->vt[0x20]() -> ebx=0x%08x vt=0x%08x possess[0x18]=0x%08x\n",
                                    e2, e2vt, (e2vt && mem_is_committed(e2vt + 0x18u)) ? MR32(e2vt + 0x18u) : 0);
                        } else fprintf(stderr, "[gm]   vt[0x20]=0x%08x (stub?)\n", f20);
                    }
                    fflush(stderr);
                } else fprintf(stderr, "[gm] Game.vt[0xc]=0x%08x (stub 0x8ae58a?)\n", fc);
            }
        }
    }
    /* 5) FPGAME>=4: REGISTRAR as classes dice.bf.* no ClassManager REAL do
     * cliente chamando a rotina do proprio engine (0x463ca6) com um frame
     * proprio (a funcao nao tem prologo no lift: usa [ebp+8]/[ebp-0x28]). */
    if (g_fgame_level >= 4) {
        uint32_t a1[1];
        a1[0] = cm;
        fprintf(stderr, "[gm] registerClasses(0x463ca6, cm=0x%08x) com frame proprio\n", cm);
        { uint32_t r = lp_gcall_frame(c, 0x00463ca6u, 0, 0, a1, 1);
          fprintf(stderr, "[gm] registerClasses -> eax=0x%08x\n", r); fflush(stderr); }
        lp_cm_make(c, 0xc48bu, 0x1d4c5u, 0);
        lp_cm_make(c, 0x1d8aeu, 0x1d4c5u, 0);
        /* game logic do cliente pelo getter REAL por id */
        lp_game_logic(c, 0x1d8aeu);
        /* CameraManager: o getter do engine e' cm->vt[0x30](0xc48a, 0xc48c, 0)
         * (f_004f1b54); gravamos o resultado no singleton [0x116f62c]. */
        { uint32_t cmsq = lp_cm_make(c, 0xc48au, 0x1d4c5u, 0);
          if (cmsq && mem_is_committed(cmsq)) {
              MR32(0x116f62cu) = cmsq;
              fprintf(stderr, "[gm] [0x116f62c] = 0x%08x vt=0x%08x\n", cmsq, MR32(cmsq));
              fflush(stderr);
          } }
        lp_scan_multi(sc, 6); lp_scan_dump("pos-reg", sc, 6);
    }

    if (g_fgame_level >= 5) lp_proc_probe(c);

    lp_scan_multi(sc, 6); lp_scan_dump("pos-fpgame", sc, 6);
    /* 5) depois de tudo: o ClassManager passou a conhecer as classes? */
    lp_cm_make(c, 0xc48au, 0x1d4c5u, 0);
    lp_cm_make(c, 0xc48bu, 0x1d4c5u, 0);
    lp_cm_make(c, 0x1d8aeu, 0x1d4c5u, 0);
}

/* ---------- init ---------- */
/* ---------- PCODBG (card t_8925741e): QUEM cria o PlayerControlObject ----------
 * Estatico medido (rtti_symbols.py sobre recomp/bin/bfheroes.exe + bfh_dis.py):
 *   0xe06444 = vtable PRIMARIA de dice::hfe::world::PlayerControlObject
 *              slot 5 (+0x14) = 0x702130
 *   0x702130 = `push esi; mov esi,ecx; call 0x6ff2c6; if(flag&1) delete(this); ret this`
 *              => construtor POR POSICAO (a memoria chega pronta em ecx)
 *   0x6ff2c6 = CTOR do PCO: [esi]=0xe06444, [esi+0xa8]=0xe06428,
 *              [esi+0x194]=0xe06254 (IPlayerControlObject), [esi+0x198]=0xe06224
 *   0x51fe44 = creator registrado para "dice.hfe.world.ObjectTemplate.PlayerControlObject"
 *              (id [0xe99820]=0xc4c2) no registro em 0x58aeef..0x58af16:
 *              new(0x51c) -> 0x6ffb9f = ctor do PlayerControlObjectTemplate (vt 0xe06854)
 *   0x6ff2aa = NAO e' o criador: e' metodo de this+0x474, unico chamador 0x57a120
 *   0x6b2ee5 / 0x69f0e1 = os dois setters de ClientConnection::vt[0x18] (0x699253)
 * Este knob so' MEDE (nao cria nada): conta chamadas, loga this/args/caller(ret) e a
 * cadeia de EBP, e correlaciona o ponteiro do PCO com o `operator new` (tamanho real). */
static long pc_n_ctor, pc_n_wrap, pc_n_tpl, pc_n_tplctor, pc_n_pa, pc_n_gm, pc_n_new;
static long pc_n_factory, pc_n_ctor2;
#define PC_RING 64
static uint32_t pc_new_ptr[PC_RING], pc_new_sz[PC_RING];
static int pc_new_pos;

static void lp_pco_bt(const char *tag, CPU *c, int depth) {
    uint32_t ebp = c->ebp;
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    fprintf(stderr, "[pco]   %s caller(ret)=0x%08x", tag, ret);
    for (int i = 0; i < depth; i++) {
        uint32_t r, nxt;
        if (!ebp || !mem_is_committed(ebp + 8)) break;
        r = MR32(ebp + 4); nxt = MR32(ebp);
        fprintf(stderr, " <- f%d:0x%08x", i, r);
        if (nxt <= ebp) break;
        ebp = nxt;
    }
    fprintf(stderr, "\n");
}

static uint32_t lp_pco_newsize(uint32_t ptr, uint32_t *sz) {
    for (int i = 0; i < PC_RING; i++)
        if (pc_new_ptr[i] == ptr) { *sz = pc_new_sz[i]; return 1; }
    *sz = 0; return 0;
}

static void lp_pco_scan(CPU *c, const char *when) {
    lp_scan_t sc[12];
    sc[0].vt = 0xdf363cu; sc[0].name = "Player";
    sc[1].vt = 0xe06254u; sc[1].name = "PCO";
    sc[2].vt = 0xe1e91cu; sc[2].name = "CameraTemplate";
    sc[3].vt = 0xe1eb3cu; sc[3].name = "Camera";
    sc[4].vt = 0xe06854u; sc[4].name = "PCOTemplate";
    sc[5].vt = 0xdfa5b4u; sc[5].name = "SpawnPoint";
    sc[6].vt = 0xdf90a4u; sc[6].name = "ObjectSpawner";
    sc[7].vt = 0xdfb1f4u; sc[7].name = "ControlPoint";
    /* card t_e006e96e: objetos do render (RendDX9 liftado em 0x70000000; os
     * vtables do DLL somam +0x60000000).  Terrain = a malha do mundo; RenderView
     * = a view do renderer; BF2Render = o renderer; LoadingScreen = o UNICO
     * chamador de SetTransform(WORLD/VIEW/PROJECTION) do produto. */
    sc[8].vt = 0x703738c4u; sc[8].name = "Terrain";
    sc[9].vt = 0x7035c304u; sc[9].name = "RenderView";
    sc[10].vt = 0x702ea0ecu; sc[10].name = "BF2Render";
    sc[11].vt = 0x703a2c14u; sc[11].name = "LoadingScreen";
    lp_scan_multi(sc, 12);
    fprintf(stderr, "[pco] == HEAPSCAN %s (getLocalPlayer #%u) ==\n", when, g_glp_n);
    lp_scan_dump(when, sc, 12);
    fprintf(stderr, "[pco] calls: new=%ld tplCreator(0x51fe44)=%ld tplCtor(0x6ffb9f)=%ld"
                    " ctorWrap(0x702130)=%ld ctor(0x6ff2c6)=%ld PAsetter(0x6b2ee5)=%ld"
                    " GMsetter(0x69f0e1)=%ld factory(0x6fff30)=%ld realctor(0x6ff4e9)=%ld\n",
            pc_n_new, pc_n_tpl, pc_n_tplctor, pc_n_wrap, pc_n_ctor, pc_n_pa, pc_n_gm,
            pc_n_factory, pc_n_ctor2);
    fflush(stderr);
}

static void (*orig_pc_new)(CPU*) = 0;
static void lp_pc_new(CPU *c) {
    uint32_t sz = MR32(c->esp + 4);
    if (orig_pc_new) orig_pc_new(c);
    pc_n_new++;
    pc_new_ptr[pc_new_pos] = c->eax;
    pc_new_sz[pc_new_pos] = sz;
    pc_new_pos = (pc_new_pos + 1) % PC_RING;
}

static void (*orig_pc_ctor)(CPU*) = 0;      /* 0x6ff2c6 */
static void lp_pc_ctor(CPU *c) {
    uint32_t sz = 0, found;
    pc_n_ctor++;
    found = lp_pco_newsize(c->ecx, &sz);
    if (pc_n_ctor <= 20) {
        fprintf(stderr, "[pco] **PCO CTOR 0x6ff2c6** #%ld this=0x%08x newSize=%s0x%x",
                pc_n_ctor, c->ecx, found ? "" : "(nao achou)", sz);
        lp_pco_bt("ctor", c, 8);
        fflush(stderr);
    }
    if (orig_pc_ctor) orig_pc_ctor(c);
    if (pc_n_ctor <= 20) {
        fprintf(stderr, "[pco]   ctor -> vt=0x%08x +0xa8=0x%08x +0x194=0x%08x | [pm+0x6c]=0x%08x\n",
                nc_dw(c->ecx, 0), nc_dw(c->ecx, 0xa8u), nc_dw(c->ecx, 0x194u),
                nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu));
        fflush(stderr);
    }
}

static void (*orig_pc_wrap)(CPU*) = 0;      /* 0x702130 = scalar deleting dtor */
static void lp_pc_wrap(CPU *c) {
    uint32_t self = c->ecx;
    pc_n_wrap++;
    if (pc_n_wrap <= 20) {
        fprintf(stderr, "[pco] ctorWrap 0x702130 #%ld mem(this)=0x%08x flag=[esp+8]=0x%x",
                pc_n_wrap, c->ecx, (c->esp && mem_is_committed(c->esp + 8)) ? MR32(c->esp + 8) : 0);
        lp_pco_bt("wrap", c, 8);
    }
    if (orig_pc_wrap) orig_pc_wrap(c);
    /* card t_b6bef311: 0x702130 NAO e' ctor -- e' o scalar deleting destructor
     * (chama o dtor 0x6ff2c6 e, com flag&1, operator delete).  Aqui provamos que
     * o objeto destruido era mesmo um PlayerControlObject, lendo os campos
     * ANTES do dtor zerar: [this]=0xe06444 e [this+0x194]=0xe06254. */
    if (pc_n_wrap <= 20) {
        fprintf(stderr, "[pco]   wrap-antigo obj=0x%08x vt=0x%08x +0x194=0x%08x +0x1a0(tpl)=0x%08x\n",
                self, nc_dw(self, 0), nc_dw(self, 0x194u), nc_dw(self, 0x1a0u));
        fflush(stderr);
    }
}

/* card t_b6bef311: a FABRICA de instancia e' o slot +0x50 da vtable do
 * TEMPLATE -- exatamente a mesma convencao que o card 3 usa para
 * CameraTemplate (0xe1e91c+0x50 = 0x74e45f -> Camera).  Para o PCO:
 *   vt do PlayerControlObjectTemplate 0xe06854, +0x50 = 0xe068a4 = 0x6fff30
 *   0x6fff30: push 0x470; call 0x40329c (operator new) ; push esi(template) ;
 *             call 0x6ff4e9 (CTOR real da instancia)
 * Ou seja: quem "cria ObjectTemplate instance" e' vt[0x50] do template, e o
 * call site desse slot e' o handler do `Object.create` do interpretador. */
static void (*orig_pc_factory)(CPU*) = 0;  /* 0x6fff30 */
static void (*orig_pc_ctor2)(CPU*) = 0;    /* 0x6ff4e9, ctor real */

static void lp_pc_factory(CPU *c) {
    uint32_t tpl = c->ecx;
    pc_n_factory++;
    if (pc_n_factory <= 20) {
        fprintf(stderr, "[pco] FACTORY 0x6fff30 #%ld template=0x%08x tplvt=0x%08x arg1=0x%08x",
                pc_n_factory, tpl, nc_dw(tpl, 0),
                (c->esp && mem_is_committed(c->esp + 4)) ? MR32(c->esp + 4) : 0);
        lp_pco_bt("factory", c, 8);
    }
    if (orig_pc_factory) orig_pc_factory(c);
    if (pc_n_factory <= 20) {
        uint32_t o = c->eax;
        fprintf(stderr, "[pco]   factory -> obj=0x%08x vt=0x%08x +0xa8=0x%08x"
                        " +0x194=0x%08x +0x198=0x%08x refc+0x19c=%u tpl+0x1a0=0x%08x\n",
                o, nc_dw(o, 0), nc_dw(o, 0xa8u), nc_dw(o, 0x194u), nc_dw(o, 0x198u),
                nc_dw(o, 0x19cu), nc_dw(o, 0x1a0u));
        fflush(stderr);
        if (pc_n_factory == 1) lp_pco_scan(c, "pco-first-instance");
        /* card t_ae9d8615: o possess depende de *(GameClient+0xc0) (medido =
         * ClientConnection, vt 0xde7f6c) e de um Player local.  Medimos na 17ª
         * criacao, quando o MUNDO ja existe (SpawnPoint=63/ObjectSpawner=42) e o
         * GameClient ja esta em [0x116e390] (pos-join).  FORCEPLAYER aqui usa o
         * mesmo bloco real createPlayer+setLocalPlayer do jogo (rotulado). */
        if (pc_n_factory == 17) {
            if (g_fp_armed && !g_fp_done) lp_force_player_impl(c);
            if (g_possess_armed) lp_possess_probe(c);
        }
    }
}

static void lp_pc_ctor2(CPU *c) {
    pc_n_ctor2++;
    if (pc_n_ctor2 <= 5) {
        fprintf(stderr, "[pco] CTOR 0x6ff4e9 #%ld this=0x%08x arg=0x%08x",
                pc_n_ctor2, c->ecx, (c->esp && mem_is_committed(c->esp + 4)) ? MR32(c->esp + 4) : 0);
        lp_pco_bt("ctor2", c, 6);
        fflush(stderr);
    }
    if (orig_pc_ctor2) orig_pc_ctor2(c);
}

static void (*orig_pc_tpl)(CPU*) = 0;       /* 0x51fe44 creator do template */
static void lp_pc_tpl(CPU *c) {
    pc_n_tpl++;
    if (pc_n_tpl <= 20) {
        fprintf(stderr, "[pco] TPL creator 0x51fe44 #%ld ecx=0x%08x edx=0x%08x",
                pc_n_tpl, c->ecx, c->edx);
        lp_pco_bt("tpl", c, 8);
        fflush(stderr);
    }
    if (orig_pc_tpl) orig_pc_tpl(c);
    if (pc_n_tpl <= 20) {
        fprintf(stderr, "[pco]   tpl -> eax=0x%08x vt=0x%08x (esperado 0xe06854)\n",
                c->eax, nc_dw(c->eax, 0));
        fflush(stderr);
    }
}

static void (*orig_pc_tplctor)(CPU*) = 0;   /* 0x6ffb9f */
static void lp_pc_tplctor(CPU *c) {
    uint32_t sz = 0, found;
    pc_n_tplctor++;
    found = lp_pco_newsize(c->ecx, &sz);
    if (pc_n_tplctor <= 20) {
        fprintf(stderr, "[pco] TPL ctor 0x6ffb9f #%ld this=0x%08x newSize=%s0x%x",
                pc_n_tplctor, c->ecx, found ? "" : "(nao achou)", sz);
        lp_pco_bt("tplctor", c, 8);
        fflush(stderr);
    }
    if (orig_pc_tplctor) orig_pc_tplctor(c);
}

static void (*orig_pc_pa)(CPU*) = 0;        /* 0x6b2ee5 PlayerActionManager */
static void lp_pc_pa(CPU *c) {
    pc_n_pa++;
    if (pc_n_pa <= 10) {
        fprintf(stderr, "[pco] PAsetter 0x6b2ee5 #%ld this=0x%08x arg=0x%08x",
                pc_n_pa, c->ecx, (c->esp && mem_is_committed(c->esp + 4)) ? MR32(c->esp + 4) : 0);
        lp_pco_bt("pa", c, 6);
        fflush(stderr);
    }
    if (orig_pc_pa) orig_pc_pa(c);
}

static void (*orig_pc_gm)(CPU*) = 0;        /* 0x69f0e1 GhostManager */
static void lp_pc_gm(CPU *c) {
    pc_n_gm++;
    if (pc_n_gm <= 10) {
        fprintf(stderr, "[pco] GMsetter 0x69f0e1 #%ld this=0x%08x arg=0x%08x",
                pc_n_gm, c->ecx, (c->esp && mem_is_committed(c->esp + 4)) ? MR32(c->esp + 4) : 0);
        lp_pco_bt("gm", c, 6);
        fflush(stderr);
    }
    if (orig_pc_gm) orig_pc_gm(c);
}

/* ============================================================================
 * card t_969da078 -- QUEM ESCREVE [Player+0x140] e [Player+0x164]?
 *
 * Medido no lift (gen-exe-F):
 *   +0x140: unico writer do hfe::Player e' o CTOR 0x6bfa5d, 0x6bfb70
 *           (`mov [esi+0x140],eax` com eax=[ebp+8] = o time passado por
 *           createPlayer 0x4f5493 -> `push [ebp+0x10]`).  Nenhum setter.
 *   +0x164: CTOR grava -1 (0x6bfbcd, edi=-1) e o SETTER e' o slot vt[0x104] =
 *           0x6b7179 (`[esi+0x164]=arg`, 0x6b71bb/0x6b71cf).  O setter nao tem
 *           call direto no binario: so' e' alcancado por vtable, e o UNICO
 *           chamador de engine que o dispara no caminho de spawn e'
 *           0x6b4751 = Player::applySpawnData(spawnInfo) `vt[0x520]`, chamado
 *           por 0x4e3f56 dentro de 0x4e3d86 (deserializador do evento de spawn).
 *
 * Knob WRFIELD=1 (default OFF): dispatch_patch nos tres enderecos para MEDIR se
 * algum deles executa na rodada do gate.  Zero chamadas = a prova de que o
 * campo nunca e' escrito pelo jogo nesse caminho.
 * ========================================================================== */
static void (*orig_wf_setctlid)(CPU*) = 0;   /* 0x6b7179 setControlObjectId */
static void (*orig_wf_spawn)(CPU*)    = 0;   /* 0x4e3d86 deserializador de spawn */
static void (*orig_wf_apply)(CPU*)    = 0;   /* 0x6b4751 applySpawnData */
static long wf_n_setctlid, wf_n_spawn, wf_n_apply;
static void lp_dump_stdstr(uint32_t s, char *out, size_t n);   /* definida abaixo */

static void lp_wf_setctlid(CPU *c) {
    uint32_t sp = c->esp, this_ = c->ecx;
    uint32_t arg = (sp && mem_is_committed(sp + 4u)) ? MR32(sp + 4u) : 0u;
    uint32_t loc = nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu);
    wf_n_setctlid++;
    if (wf_n_setctlid <= 20) {
        fprintf(stderr, "[wf] setControlObjectId 0x6b7179 #%ld this=0x%08x arg=0x%08x"
                        " (+0x140=0x%08x +0x164=0x%08x) ret=0x%08x%s\n",
                wf_n_setctlid, this_, arg, nc_dw(this_, 0x140u), nc_dw(this_, 0x164u),
                (sp && mem_is_committed(sp)) ? MR32(sp) : 0u,
                (this_ && this_ == loc) ? "   <== E' O LOCAL PLAYER" : "");
        fflush(stderr);
    }
    if (orig_wf_setctlid) orig_wf_setctlid(c);
}
static void lp_ci_force(CPU *c);   /* card t_66480621: CIFORCE knob */
static int  ci_on(void);
static void lp_wf_spawn(CPU *c) {
    uint32_t sp = c->esp;
    wf_n_spawn++;
    if (wf_n_spawn <= 10) {
        uint32_t a1 = (sp && mem_is_committed(sp + 4u)) ? MR32(sp + 4u) : 0u;
        char nm[64];
        lp_dump_stdstr(a1, nm, sizeof nm);   /* card t_814d3912: nome lido */
        fprintf(stderr, "[wf] spawn-deserializer 0x4e3d86 #%ld this=0x%08x a1=0x%08x"
                        "(\"%s\") a2=0x%08x ret=0x%08x\n",
                wf_n_spawn, c->ecx, a1, nm,
                (sp && mem_is_committed(sp + 8u)) ? MR32(sp + 8u) : 0u,
                (sp && mem_is_committed(sp)) ? MR32(sp) : 0u);
        fflush(stderr);
    }
    if (wf_n_spawn == 1 && ci_on()) lp_ci_force(c);
    if (orig_wf_spawn) orig_wf_spawn(c);
    if (wf_n_spawn <= 10)
        fprintf(stderr, "[wf] spawn-deserializer 0x4e3d86 #%ld -> eax=0x%08x (%d)"
                        " | applySpawnData #%ld | [+0x164]=0x%08x\n",
                wf_n_spawn, c->eax, (int32_t)c->eax, wf_n_apply,
                nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu) ? nc_dw(nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu), 0x164u) : 0);
}
static void lp_wf_apply(CPU *c) {
    uint32_t sp = c->esp;
    wf_n_apply++;
    if (wf_n_apply <= 10) {
        fprintf(stderr, "[wf] applySpawnData 0x6b4751 #%ld this=0x%08x info=0x%08x"
                        " (+0x34(ctlId)=0x%08x +0x38=0x%08x)\n",
                wf_n_apply, c->ecx,
                (sp && mem_is_committed(sp + 4u)) ? MR32(sp + 4u) : 0u,
                (sp && mem_is_committed(sp + 4u)) ? nc_dw(MR32(sp + 4u), 0x34u) : 0u,
                (sp && mem_is_committed(sp + 4u)) ? nc_dw(MR32(sp + 4u), 0x38u) : 0u);
        fflush(stderr);
    }
    if (orig_wf_apply) orig_wf_apply(c);
}

/* CMAP=1 (diagnostico rotulado): enumera as duas tabelas que 0x508e36 consulta
 * ANTES de falhar -- mapa A (chave dword, this+8, usado por 0x507bbc) e mapa B
 * (chave byte, usado por 0x507908).  Mostra quais chaves o CameraManager
 * realmente tem, i.e. o que [Player+0x140]/[Player+0x164] deveriam valer. */
static int lp_cmap_on(void) { static int on = -1;
    if (on < 0) { const char *v = getenv("CMAP"); on = (v && *v && *v != '0'); } return on; }

void lp_cmap_probe(CPU *c) {
    uint32_t cm = nc_dw(0x116f62cu, 0);
    uint32_t keyaddr, a1[1], k;
    int found = 0;
    if (!lp_cmap_on() || !cm || !mem_is_committed(cm)) return;
    keyaddr = (c->esp - 0x200u) & ~0x0fu;
    if (!mem_is_committed(keyaddr)) return;
    fprintf(stderr, "[cmap] CameraManager=0x%08x -- chaves do mapa A (dword) 0..0x40:\n", cm);
    for (k = 0; k <= 0x40u; k++) {
        uint32_t obj;
        MR32(keyaddr) = k;
        a1[0] = keyaddr;
        obj = bfh_gcall(c, 0x00507bbcu, cm, a1, 1);
        if (obj) {
            uint32_t b; int nb = 0;
            fprintf(stderr, "[cmap]   CHAVE %u (0x%x) -> obj=0x%08x", k, k, obj);
            for (b = 0; b <= 0xffu; b++) {
                uint32_t a2[1], v; a2[0] = b;
                v = bfh_gcall(c, 0x00507908u, obj, a2, 1);
                if (v) {
                    if (nb < 8) fprintf(stderr, "  B[%u]=0x%08x", b, v);
                    nb++; found++;
                }
            }
            fprintf(stderr, "  (chaves byte com valor: %d)\n", nb);
            fflush(stderr);
        }
    }
    fprintf(stderr, "[cmap] total de pares (A,byte) nao-nulos = %d\n", found);
    fflush(stderr);
}

/* CMREG=1: mede os ARGUMENTOS REAIS de CameraManager->vt[0x38] (0x508e36) na
 * chamada de 0x46667d -- a ordem na pilha decide qual campo do Player e' a
 * chave (0x507bbc) e qual e' o byte (0x507908).  Rotulado: so' leitura. */
static void (*orig_cmreg)(CPU*) = 0;
static long cmreg_n;
static void lp_cmreg(CPU *c) {
    uint32_t sp = c->esp;
    uint32_t a1 = (sp && mem_is_committed(sp + 4u)) ? MR32(sp + 4u) : 0u;
    uint32_t a2 = (sp && mem_is_committed(sp + 8u)) ? MR32(sp + 8u) : 0u;
    uint32_t a3 = (sp && mem_is_committed(sp + 0xcu)) ? MR32(sp + 0xcu) : 0u;
    uint32_t rt = (sp && mem_is_committed(sp)) ? MR32(sp) : 0u;
    cmreg_n++;
    fprintf(stderr, "[cmreg] 0x508e36 #%ld this(CM)=0x%08x arg1=0x%08x arg2=0x%08x"
                    " arg3=0x%08x ret=0x%08x\n", cmreg_n, c->ecx, a1, a2, a3, rt);
    fflush(stderr);
    if (orig_cmreg) orig_cmreg(c);
    if (cmreg_n <= 20) {
        fprintf(stderr, "[cmreg]   -> eax=0x%08x (al=%u)\n", c->eax, c->eax & 0xffu);
        fflush(stderr);
    }
}

/* ============================================================================
 * card t_66480621 — quem popula `ClientInterface+0x2c` (o muro de 0x4e3eab).
 *
 * Estatico medido (fntab + objdump, binario do jogo):
 *   unico push no vetor: 0x66ffb9 `call 0x670bdc` dentro de 0x66ff61
 *     (ClientInterface::addClient(Client*), nao-virtual, 1 chamador).
 *   0x66ff61 <- 0x670c53 em 0x670c47 = slot +0x0c da vtable 0xdd3bdc
 *     (dice::hfe::backend::LocalSoldierLookupCallback, +8 = ClientInterface).
 *   esse callback e alocado em 0x66fc5c/0x66fd10 dentro de 0x66fc9f
 *     (ClientInterface::refreshClients(collection)) e registrado em
 *     [ClientInterface+8]->vt[0x78]()->vt[0x08](nome, cb).
 *   0x66fc9f tem 1 chamador direto: 0x4b48d9 = EABackend vt-0xd5653c slot 23.
 *   o setter de [+0x38] (0x66f2b9) tem 2 chamadores:
 *     0x66fc28 dentro de 0x66fba4 (selectClient: le o nome das settings,
 *       acha o cliente pelo nome e grava o indice) <- 0x4b38d4 =
 *       EABackend vt slot 2 (0x4b38bb);
 *     0x67002a dentro de 0x66ff61 (addClient: grava o indice quando o nome
 *       do cliente empurrado e' o procurado).
 *
 * Knob CICLI=1: arma wrappers em todos esses pontos e mede a rodada real.
 * ========================================================================= */
extern void lp_dump_stdstr(uint32_t s, char *out, size_t n);
static void (*orig_ci_cb)(CPU*) = 0;        /* 0x670c47 callback slot +0x0c   */
static void (*orig_eb_s23)(CPU*) = 0;       /* 0x4b4863 EABackend slot 23     */
static void (*orig_eb_s2)(CPU*) = 0;        /* 0x4b38bb EABackend slot 2      */
/* corpo liftado renomeado pelo build_f3d.sh (call DIRETO nao passa por g_dtab) */
void sub_0066fe36_lifted(CPU *c);   /* ctor                       */
void sub_0066ff61_lifted(CPU *c);   /* addClient                  */
void sub_0066fc9f_lifted(CPU *c);   /* refreshClients             */
void sub_0066fba4_lifted(CPU *c);   /* selectClient               */
void sub_00670bdc_lifted(CPU *c);   /* push_back do vetor         */
static int ci_on(void){ static int on = -1;
  if (on < 0) { const char *v = getenv("CICLI"); on = (v && *v && *v != '0') ? 1 : 0; }
  return on; }

static uint32_t ci_count(uint32_t ci) {
    uint32_t b, e;
    if (!ci || !mem_is_committed(ci + 0x38u)) return 0xffffffffu;
    b = MR32(ci + 0x2cu); e = MR32(ci + 0x30u);
    if (e < b) return 0xdeadbeefu;
    return (e - b) >> 2;
}
/* nome de um objeto cliente: vt[0x14]() devolve std::string* (layout MSVC8:
 * _Mysize +0x14, _Myres +0x18, buffer +4 / inline +4) */
static void ci_client_name(CPU *c, uint32_t obj, char *out, size_t n) {
    uint32_t vt, fn, s;
    out[0] = 0;
    if (!obj || !mem_is_committed(obj)) return;
    vt = MR32(obj);
    if (!vt || !mem_is_committed(vt + 0x14u)) return;
    fn = MR32(vt + 0x14u);
    if (!fn) return;
    s = bfh_gcall(c, fn, obj, 0, 0);
    if (!s || !mem_is_committed(s)) return;
    lp_dump_stdstr(s, out, n);
}
/* EABackend "handler" virtual 0x4b4077 (vt 0xd56534 slot 0): e' o dono da
 * maquina de estados que chama o slot 23 (ClientInterface::refreshClients).
 * Esta funcao NAO faz `mov %esp,%ebp`; os argumentos (tipo/id do evento) vivem
 * no frame do CHAMADOR, em [ebp+0x70]/[ebp+0x74] -- medidos no disassembly. */
static void (*orig_eb_think)(CPU*) = 0;
/* card t_55f6fb55: os args REAIS estao na pilha na entrada (cdecl/thiscall):
 * [esp]=ret, [esp+4]=arg1 (tipo), [esp+8]=arg2 (id).  A leitura antiga por
 * [ebp+0x70] pegava lixo do frame do chamador. */
static void lp_eb_think(CPU *c) {
    static long n = 0, n_match = 0, hist_done = 0;
    static struct { uint32_t a, b; long n; } h[24]; static int hn;
    n++;
    uint32_t eb = c->ecx ? c->ecx - 8u : 0;   /* sub-objeto em EABackend+8 */
    uint32_t a1 = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    uint32_t a2 = (c->esp && mem_is_committed(c->esp + 8u)) ? MR32(c->esp + 8u) : 0;
    int hit = (a1 == 5u && a2 == 0x14u);
    if (hit) n_match++;
    { int i, slot = -1;
      for (i = 0; i < hn; i++) if (h[i].a == a1 && h[i].b == a2) { slot = i; break; }
      if (slot < 0 && hn < 24) { slot = hn++; h[slot].a = a1; h[slot].b = a2; h[slot].n = 0; }
      if (slot >= 0) h[slot].n++; }
    if (n <= 30 || hit || (n % 2000) == 0) {
        fprintf(stderr, "[ci] EABackend-evt 0x4b4077 #%ld eb=0x%08x tipo=%u id=%u%s"
                        " | 0x180=%u 0x184=%u 0x168=0x%08x 0x17c=%u | ci.vec=%d\n",
                n, eb, a1, a2, hit ? "  <== (5,20) O ALVO" : "",
                nc_dw(eb, 0x180u), nc_dw(eb, 0x184u), nc_dw(eb, 0x168u),
                (unsigned)MR8(eb + 0x17cu), (int)ci_count(nc_dw(eb, 0xb0u)));
        fflush(stderr);
    }
    if (!hist_done && n % 4000 == 0) {
        int i; hist_done = 1;
        fprintf(stderr, "[ci] EABackend-evt HISTOGRAMA (tipo,id) apos %ld chamadas:", n);
        for (i = 0; i < hn; i++) fprintf(stderr, " (%u,%u)x%ld", h[i].a, h[i].b, h[i].n);
        fprintf(stderr, " | (5,20)=%ld\n", n_match);
        fflush(stderr);
    }
    if (orig_eb_think) orig_eb_think(c);
}
static void lp_ci_force(CPU *c) {
    const char *v = getenv("CIFORCE");
    int force = (v && *v && *v != '0');
    uint32_t eb, ci;
    eb = nc_dw(0x115cdc0u, 0);
    if (!eb || !mem_is_committed(eb + 0xb0u)) {
        fprintf(stderr, "[ci] force: EABackend nulo em [0x115cdc0]\n"); fflush(stderr); return; }
    ci = MR32(eb + 0xb0u);
    fprintf(stderr, "[ci] force: EABackend=0x%08x ci=0x%08x vec=%u [+0x38]=0x%08x"
                    " | eb.state+0x180=0x%08x +0x184=%u +0x19c=0x%08x +0x1b8=0x%08x +0x1d4=0x%08x\n",
            eb, ci, ci_count(ci), nc_dw(ci, 0x38u),
            nc_dw(eb, 0x180u), nc_dw(eb, 0x184u), nc_dw(eb, 0x19cu),
            nc_dw(eb, 0x1b8u), nc_dw(eb, 0x1d4u));
    fflush(stderr);
    if (!force) return;
    for (int k = 0; k < 2; k++) {
        uint32_t off = k ? 0x1a4u : 0x188u;
        uint32_t coll = eb + off, vt, cnt;
        if (!mem_is_committed(coll) || !mem_is_committed(coll + 4u)) continue;
        vt = MR32(coll);
        if (!vt || !mem_is_committed(vt) || vt < 0xd10000u || vt >= 0x01100000u) {
            fprintf(stderr, "[ci] force: fonte eb+0x%x sem vtable valida (vt=0x%08x)\n", off, vt);
            fflush(stderr); continue; }
        cnt = bfh_gcall(c, MR32(vt), coll, 0, 0);
        fprintf(stderr, "[ci] force: fonte eb+0x%x coll=0x%08x vt=0x%08x count=%u\n",
                off, coll, vt, cnt);
        fflush(stderr);
        if (cnt > 0u && cnt < 4096u) {
            uint32_t arg = coll;
            bfh_gcall(c, 0x0066fc9fu, ci, &arg, 1);
            fprintf(stderr, "[ci] force: refreshClients -> vec=%u\n", ci_count(ci));
            bfh_gcall(c, 0x0066fba4u, ci, 0, 0);
            fprintf(stderr, "[ci] force: selectClient -> [+0x38]=0x%08x\n", nc_dw(ci, 0x38u));
            fflush(stderr);
            break;
        }
    }
    fprintf(stderr, "[ci] force: final vec=%u [+0x38]=0x%08x\n",
            ci_count(ci), nc_dw(ci, 0x38u));
    fflush(stderr);
}
static void lp_ci_ctor(CPU *c) {
    static long n = 0; n++;
    uint32_t parent = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    uint32_t ret    = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    uint32_t obj;
    sub_0066fe36_lifted(c);
    obj = c->eax;
    fprintf(stderr, "[ci] ctor 0x66fe36 #%ld parent=0x%08x -> obj=0x%08x vt=0x%08x"
                    " vec=%u [+0x38]=0x%08x ret=0x%08x\n",
            n, parent, obj,
            (obj && mem_is_committed(obj)) ? MR32(obj) : 0,
            ci_count(obj),
            (obj && mem_is_committed(obj + 0x38u)) ? MR32(obj + 0x38u) : 0,
            ret);
    fflush(stderr);
}
static void lp_ci_add(CPU *c) {
    static long n = 0; n++;
    uint32_t ci = c->ecx;
    uint32_t arg = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    uint32_t before = ci_count(ci);
    char nm[96];
    ci_client_name(c, arg, nm, sizeof nm);
    fprintf(stderr, "[ci] addClient 0x66ff61 #%ld ci=0x%08x client=0x%08x nome=\"%s\""
                    " vec_antes=%u ret=0x%08x\n", n, ci, arg, nm, before, ret);
    fflush(stderr);
    sub_0066ff61_lifted(c);
    fprintf(stderr, "[ci]   addClient -> eax=0x%08x | vec=%u [+0x38]=0x%08x\n",
            c->eax, ci_count(ci),
            (ci && mem_is_committed(ci + 0x38u)) ? MR32(ci + 0x38u) : 0);
    fflush(stderr);
}
static void lp_ci_refresh(CPU *c) {
    static long n = 0; n++;
    uint32_t ci = c->ecx;
    uint32_t arg = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    uint32_t avt = (arg && mem_is_committed(arg)) ? MR32(arg) : 0;
    uint32_t cnt = 0;
    if (avt && mem_is_committed(avt) && MR32(avt))
        cnt = bfh_gcall(c, MR32(avt), arg, 0, 0);   /* collection->vt[0]() = count */
    fprintf(stderr, "[ci] refreshClients 0x66fc9f #%ld ci=0x%08x fonte=0x%08x vt=0x%08x"
                    " count=%u vec_antes=%u ret=0x%08x\n",
            n, ci, arg, avt, cnt, ci_count(ci), ret);
    fflush(stderr);
    sub_0066fc9f_lifted(c);
    fprintf(stderr, "[ci]   refresh -> vec=%u [+0x38]=0x%08x\n", ci_count(ci),
            (ci && mem_is_committed(ci + 0x38u)) ? MR32(ci + 0x38u) : 0);
    fflush(stderr);
}
static void lp_ci_select(CPU *c) {
    static long n = 0; n++;
    uint32_t ci = c->ecx;
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    uint32_t i0 = (ci && mem_is_committed(ci + 0x38u)) ? MR32(ci + 0x38u) : 0;
    fprintf(stderr, "[ci] selectClient 0x66fba4 #%ld ci=0x%08x vec=%u [+0x38]:0x%08x ret=0x%08x\n",
            n, ci, ci_count(ci), i0, ret);
    fflush(stderr);
    sub_0066fba4_lifted(c);
    fprintf(stderr, "[ci]   select -> [+0x38]=0x%08x\n",
            (ci && mem_is_committed(ci + 0x38u)) ? MR32(ci + 0x38u) : 0);
    fflush(stderr);
}
static void lp_ci_cb(CPU *c) {
    static long n = 0; n++;
    uint32_t cb = c->ecx;
    uint32_t arg = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    uint32_t ci = (cb && mem_is_committed(cb + 8u)) ? MR32(cb + 8u) : 0;
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    char nm[96];
    ci_client_name(c, arg, nm, sizeof nm);
    fprintf(stderr, "[ci] cb LocalSoldierLookup 0x670c47 #%ld cb=0x%08x ci=0x%08x"
                    " client=0x%08x nome=\"%s\" vec=%u ret=0x%08x\n",
            n, cb, ci, arg, nm, ci_count(ci), ret);
    fflush(stderr);
    if (orig_ci_cb) orig_ci_cb(c);
    fprintf(stderr, "[ci]   cb -> vec=%u [+0x38]=0x%08x\n", ci_count(ci),
            (ci && mem_is_committed(ci + 0x38u)) ? MR32(ci + 0x38u) : 0);
    fflush(stderr);
}
static void lp_ci_push(CPU *c) {
    static long n = 0; n++;
    uint32_t v = c->ecx;                       /* &ClientInterface+0x28 */
    uint32_t val = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    uint32_t base = v ? v - 0x28u : 0;
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    fprintf(stderr, "[ci] PUSH 0x670bdc #%ld ci=0x%08x valor=0x%08x vec_antes=%u ret=0x%08x\n",
            n, base, val, ci_count(base), ret);
    fflush(stderr);
    sub_00670bdc_lifted(c);
    fprintf(stderr, "[ci]   PUSH -> vec=%u [+0x38]=0x%08x\n", ci_count(base),
            (base && mem_is_committed(base + 0x38u)) ? MR32(base + 0x38u) : 0);
    fflush(stderr);
}
void sub_0066fe36(CPU *c) { if (ci_on()) lp_ci_ctor(c);    else sub_0066fe36_lifted(c); }
void sub_0066ff61(CPU *c) { if (ci_on()) lp_ci_add(c);     else sub_0066ff61_lifted(c); }
void sub_0066fc9f(CPU *c) { if (ci_on()) lp_ci_refresh(c); else sub_0066fc9f_lifted(c); }
void sub_0066fba4(CPU *c) { if (ci_on()) lp_ci_select(c);  else sub_0066fba4_lifted(c); }
void sub_00670bdc(CPU *c) { if (ci_on()) lp_ci_push(c);    else sub_00670bdc_lifted(c); }
static void lp_eb_s23(CPU *c) {
    static long n = 0; n++;
    uint32_t eb = c->ecx ? c->ecx - 4u : 0;    /* slot de sub-objeto (+4) */
    uint32_t arg = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0;
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    uint32_t ci = (eb && mem_is_committed(eb + 0xb0u)) ? MR32(eb + 0xb0u) : 0;
    fprintf(stderr, "[ci] EABackend slot23 0x4b4863 #%ld eb=0x%08x ci=0x%08x fonte=0x%08x"
                    " vec=%u ret=0x%08x\n", n, eb, ci, arg, ci_count(ci), ret);
    fflush(stderr);
    if (orig_eb_s23) orig_eb_s23(c);
    fprintf(stderr, "[ci]   slot23 -> vec=%u [+0x38]=0x%08x\n", ci_count(ci),
            (ci && mem_is_committed(ci + 0x38u)) ? MR32(ci + 0x38u) : 0);
    fflush(stderr);
}
static void lp_eb_s2(CPU *c) {
    static long n = 0; n++;
    uint32_t eb = c->ecx ? c->ecx - 4u : 0;
    uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0;
    uint32_t ci = (eb && mem_is_committed(eb + 0xb0u)) ? MR32(eb + 0xb0u) : 0;
    fprintf(stderr, "[ci] EABackend slot2 0x4b38bb #%ld eb=0x%08x ci=0x%08x vec=%u"
                    " [+0x38]=0x%08x ret=0x%08x\n", n, eb, ci, ci_count(ci),
            (ci && mem_is_committed(ci + 0x38u)) ? MR32(ci + 0x38u) : 0, ret);
    fflush(stderr);
    if (orig_eb_s2) orig_eb_s2(c);
    fprintf(stderr, "[ci]   slot2 -> [+0x38]=0x%08x\n",
            (ci && mem_is_committed(ci + 0x38u)) ? MR32(ci + 0x38u) : 0);
    fflush(stderr);
}

/* card t_63791db4 -- BUSQ: quem recebe os eventos (tipo,id) do barramento.
 * 0x86875c = EventRouter::dispatch(event): [event+8]=canal, [event+0x28]=id,
 * [event+0x2c]=arg.  Percorre a lista [bus+0x20+canal*4] e chama listener->vt[0]
 * (o Module 0x10043b94 expoe 0x4195e0 no slot 18).  O hook roda ANTES do corpo
 * e imprime, para cada par distinto, os vtables dos assinantes; o nome de cada
 * vtable sai de tools/vtclass.py fora da rodada. */
static void (*orig_busq)(CPU*) = 0;
static void lp_busq(CPU *c) {
    /* 0x4195e0 = Module@hfe@dice vt[18] (onMessage).  E' chamado pelo
     * EventRouter 0x86875c via listener->vt[0] => dispatch_patch funciona.
     * Args na pilha: [esp]=ret, [esp+4]=canal, [esp+8]=id, [esp+0xc]=arg. */
    static int armed = 0; static long n = 0, nd = 0;
    static struct { uint32_t t, i, arg; long n; } seen[24]; static int ns = 0;
    uint32_t t = 0, i = 0, arg = 0;
    if (!armed) { const char *e = getenv("BUSQ"); armed = (e && *e && *e != '0') ? 1 : 2; }
    if (armed == 1 && c->esp && mem_is_committed(c->esp + 0xcu)) {
        int k, slot = -1;
        t = MR32(c->esp + 4u); i = MR32(c->esp + 8u); arg = MR32(c->esp + 0xcu);
        n++;
        for (k = 0; k < ns; k++) if (seen[k].t == t && seen[k].i == i) { slot = k; break; }
        if (slot < 0 && ns < 24) { slot = ns++; seen[slot].t = t; seen[slot].i = i;
                                   seen[slot].arg = arg; seen[slot].n = 0;
            fprintf(stderr, "[busq] PRIMEIRO tipo=%u id=%u arg=0x%08x (ret=0x%08x)\n",
                    t, i, arg, MR32(c->esp)); }
        if (slot >= 0) seen[slot].n++;
        /* a lista de assinantes do canal t vive em [bus + 0x20 + t*4] */
        if (nd < 8 && t < 16u) {
            uint32_t bus = mem_is_committed(0x11df164u) ? MR32(0x11df164u) : 0u;
            if (bus && mem_is_committed(bus + 0x20u + t * 4u)) {
                uint32_t head = MR32(bus + 0x20u + t * 4u); int guard = 0;
                fprintf(stderr, "[busq] CANAL %u id=%u bus=0x%08x assinantes:", t, i, bus);
                while (head && guard < 16 && mem_is_committed(head)) {
                    uint32_t obj = MR32(head);
                    uint32_t vt = (obj && mem_is_committed(obj)) ? MR32(obj) : 0u;
                    fprintf(stderr, " 0x%08x(vt=0x%08x)", obj, vt);
                    head = mem_is_committed(head + 4u) ? MR32(head + 4u) : 0u; guard++;
                }
                fprintf(stderr, " fim=0x%08x\n", head); nd++; fflush(stderr);
            }
        }
        if ((n % 500) == 0) { fprintf(stderr, "[busq] #%ld:", n);
            for (k = 0; k < ns; k++) fprintf(stderr, " (%u,%u)x%ld", seen[k].t, seen[k].i, seen[k].n);
            fprintf(stderr, "\n"); fflush(stderr); }
    }
    if (orig_busq) orig_busq(c);
}

void pool_local_probe_init(void) {
    static int done = 0;
    if (done) return;
    done = 1;

    /* TID=9 handler (0x8eb6d0) */
    orig_tid9 = (void (*)(CPU*))guest_fn_at_addr(0x008eb6d0u);
    if (orig_tid9) {
        dispatch_patch(0x008eb6d0u, lp_tid9);
        fprintf(stderr, "[lp] TID9(0x8eb6d0) patched\n");
    } else {
        fprintf(stderr, "[lp] TID9(0x8eb6d0) NOT in fntab\n");
    }

    /* Port handler (0x8f94b0) */
    orig_port_h = (void (*)(CPU*))guest_fn_at_addr(0x008f94b0u);
    if (orig_port_h) {
        dispatch_patch(0x008f94b0u, lp_port_handler);
        fprintf(stderr, "[lp] port_handler(0x8f94b0) patched\n");
    } else {
        fprintf(stderr, "[lp] port_handler(0x8f94b0) NOT in fntab\n");
    }

    /* GM dispatch (0x8e66b8) */
    orig_gm_dispatch = (void (*)(CPU*))guest_fn_at_addr(0x008e66b8u);
    if (orig_gm_dispatch) {
        dispatch_patch(0x008e66b8u, lp_gm_dispatch);
        fprintf(stderr, "[lp] GM_dispatch(0x8e66b8) patched\n");
    } else {
        fprintf(stderr, "[lp] GM_dispatch(0x8e66b8) NOT in fntab\n");
    }

    /* getLocalPlayer (0x4f528c) */
    orig_getlocal = (void (*)(CPU*))guest_fn_at_addr(0x004f528cu);
    if (orig_getlocal) {
        dispatch_patch(0x004f528cu, lp_getlocal);
        fprintf(stderr, "[lp] getLocalPlayer(0x4f528c) patched\n");
    } else {
        fprintf(stderr, "[lp] getLocalPlayer(0x4f528c) NOT in fntab\n");
    }

    /* NOT hooking 0x8b10ad here — NETOPIMPL already handles it.
     * It is a critical path we don't want to conflict with. */

    /* TYPE 3 roster element handler (0x8ebcac) */
    orig_type3 = (void (*)(CPU*))guest_fn_at_addr(0x008ebcacu);
    if (orig_type3) {
        dispatch_patch(0x008ebcacu, lp_type3);
        fprintf(stderr, "[lp] TYPE3_roster(0x8ebcac) patched\n");
    } else {
        fprintf(stderr, "[lp] TYPE3_roster(0x8ebcac) NOT in fntab\n");
    }

    /* HOST HELLO handler (0x8ec298) */
    orig_hello = (void (*)(CPU*))guest_fn_at_addr(0x008ec298u);
    if (orig_hello) {
        dispatch_patch(0x008ec298u, lp_hello);
        fprintf(stderr, "[lp] HOSTHELLO(0x8ec298) patched\n");
    } else {
        fprintf(stderr, "[lp] HOSTHELLO(0x8ec298) NOT in fntab\n");
    }

    /* pool_init (0x8ea462) */
    orig_poolinit = (void (*)(CPU*))guest_fn_at_addr(0x008ea462u);
    if (orig_poolinit) {
        dispatch_patch(0x008ea462u, lp_poolinit);
        fprintf(stderr, "[lp] pool_init(0x8ea462) patched\n");
    } else {
        fprintf(stderr, "[lp] pool_init(0x8ea462) NOT in fntab\n");
    }

    /* TYPE 5 handler (0x8eb82a) */
    orig_type5 = (void (*)(CPU*))guest_fn_at_addr(0x008eb82au);
    if (orig_type5) {
        dispatch_patch(0x008eb82au, lp_type5);
        fprintf(stderr, "[lp] TYPE5(0x8eb82a) patched\n");
    } else {
        fprintf(stderr, "[lp] TYPE5(0x8eb82a) NOT in fntab\n");
    }

    /* createPlayer (0x4f52e1) — o criador de Player */
    orig_createplayer = (void (*)(CPU*))guest_fn_at_addr(0x004f52e1u);
    if (orig_createplayer) {
        dispatch_patch(0x004f52e1u, lp_createplayer);
        fprintf(stderr, "[lp] createPlayer(0x4f52e1) patched\n");
    } else {
        fprintf(stderr, "[lp] createPlayer(0x4f52e1) NOT in fntab\n");
    }

    /* setLocalPlayer (0x4f5290) — o SETTER */
    orig_setlocal = (void (*)(CPU*))guest_fn_at_addr(0x004f5290u);
    if (orig_setlocal) {
        dispatch_patch(0x004f5290u, lp_setlocal);
        fprintf(stderr, "[lp] setLocalPlayer(0x4f5290) patched\n");
    } else {
        fprintf(stderr, "[lp] setLocalPlayer(0x4f5290) NOT in fntab\n");
    }

    { const char *v = getenv("BUSQ");
      if (v && *v && *v != '0') {
          orig_busq = (void (*)(CPU*))guest_fn_at_addr(0x004195e0u);
          if (orig_busq) { dispatch_patch(0x004195e0u, lp_busq);
              fprintf(stderr, "[busq] armed: 0x4195e0 (Module@hfe vt[18] onMessage) patched\n"); }
          else fprintf(stderr, "[busq] 0x4195e0 NOT in fntab\n");
          fflush(stderr);
      } }
    fprintf(stderr, "[lp] pool_local_probe_init CONCLUIDO\n");

    /* FPGAME (card t_82f704b9): patch dos pontos do caminho de criacao do Game */
    { const char *v = getenv("FPGAME");
      if (v && *v && *v != '0') {
          g_fgame_armed = 1; g_fgame_level = atoi(v);
          { const char *at = getenv("FPGAME_AT"); if (at && *at) g_fgame_at = atol(at); }
          orig_ssrv   = (void (*)(CPU*))guest_fn_at_addr(0x00408d3bu);
          orig_ststart= (void (*)(CPU*))guest_fn_at_addr(0x0040a2d6u);
          orig_plnow  = (void (*)(CPU*))guest_fn_at_addr(0x00401d54u);
          /* NAO patchamos 0x86012c (lookup do ClassManager, caminho quente) nem
           * 0x45284c/0x463ca6: medido na rodada GAME1 que o patch em 0x86012c
           * aborta o cliente com o assert kit.cpp:102 (customization default). */
          if (orig_ssrv)   dispatch_patch(0x00408d3bu, wrap_ssrv);
          if (orig_ststart)dispatch_patch(0x0040a2d6u, wrap_ststart);
          if (orig_plnow)  dispatch_patch(0x00401d54u, wrap_plnow);
          (void)wrap_cglog; (void)wrap_regcls; (void)wrap_cmlookup;
          fprintf(stderr, "[lp] FPGAME armed level=%d at=%ld: patches startServer=%d stateStart=%d"
                          " playNowCond=%d\n",
                  g_fgame_level, g_fgame_at, !!orig_ssrv, !!orig_ststart, !!orig_plnow);
      } }
    /* PCODBG (card t_8925741e): instrumenta o caminho de criacao do PCO */
    { const char *v = getenv("PCODBG");
      if (v && *v && *v != '0') {
          g_pcodbg = 1;
          { const char *at = getenv("PCODBG_AT"); if (at && *at) g_pcodbg_at = atol(at); }
          orig_pc_new     = (void (*)(CPU*))guest_fn_at_addr(0x0040329cu);
          orig_pc_ctor    = (void (*)(CPU*))guest_fn_at_addr(0x006ff2c6u);
          orig_pc_wrap    = (void (*)(CPU*))guest_fn_at_addr(0x00702130u);
          orig_pc_tpl     = (void (*)(CPU*))guest_fn_at_addr(0x0051fe44u);
          orig_pc_tplctor = (void (*)(CPU*))guest_fn_at_addr(0x006ffb9fu);
          orig_pc_pa      = (void (*)(CPU*))guest_fn_at_addr(0x006b2ee5u);
          orig_pc_gm      = (void (*)(CPU*))guest_fn_at_addr(0x0069f0e1u);
          orig_pc_factory = (void (*)(CPU*))guest_fn_at_addr(0x006fff30u);
          orig_pc_ctor2   = (void (*)(CPU*))guest_fn_at_addr(0x006ff4e9u);
          if (orig_pc_new)     dispatch_patch(0x0040329cu, lp_pc_new);
          if (orig_pc_ctor)    dispatch_patch(0x006ff2c6u, lp_pc_ctor);
          if (orig_pc_wrap)    dispatch_patch(0x00702130u, lp_pc_wrap);
          if (orig_pc_tpl)     dispatch_patch(0x0051fe44u, lp_pc_tpl);
          if (orig_pc_tplctor) dispatch_patch(0x006ffb9fu, lp_pc_tplctor);
          if (orig_pc_pa)      dispatch_patch(0x006b2ee5u, lp_pc_pa);
          if (orig_pc_gm)      dispatch_patch(0x0069f0e1u, lp_pc_gm);
          if (orig_pc_factory) dispatch_patch(0x006fff30u, lp_pc_factory);
          if (orig_pc_ctor2)   dispatch_patch(0x006ff4e9u, lp_pc_ctor2);
          fprintf(stderr, "[pco] PCODBG armed at=%ld: new=%d ctor=%d wrap=%d tpl=%d"
                          " tplctor=%d pa=%d gm=%d\n",
                  g_pcodbg_at, !!orig_pc_new, !!orig_pc_ctor, !!orig_pc_wrap,
                  !!orig_pc_tpl, !!orig_pc_tplctor, !!orig_pc_pa, !!orig_pc_gm);
          fflush(stderr);
      } }
    /* FORCEPLAYER=1: arma o bloco real do game-logic (createPlayer+setLocalPlayer) */
    { const char *fp = getenv("FORCEPLAYER");
      if (fp && *fp && *fp != '0') {
          g_fp_armed = 1;
          { const char *at = getenv("FPAT"); if (at && *at) g_fp_at = atol(at); }
          fprintf(stderr, "[lp] FORCEPLAYER armed (FPAT=%ld), bloco real createPlayer+setLocalPlayer\n", g_fp_at);
      }
      { const char *v = getenv("FPCHAIN");
        if (v && *v && *v != '0') { g_fpc_armed = 1;
            fprintf(stderr, "[lp] FPCHAIN armed: medir a cadeia DEPOIS de setLocalPlayer\n"); }
        v = getenv("FPPROC");
        if (v && *v && *v != '0') { g_fpp_armed = 1;
            fprintf(stderr, "[lp] FPPROC armed: chamar CreatePlayerEvent::process (0x591a50)\n"); }
        v = getenv("FPPOST");
        if (v && *v && *v != '0') { g_fppost_armed = 1;
            fprintf(stderr, "[lp] FPPOST armed: executar os steps reais pos-setLocalPlayer\n"); }
        v = getenv("FPCTOR");
        if (v && *v && *v != '0') { g_fpctor_armed = 1;
            fprintf(stderr, "[lp] FPCTOR armed: chamar a fabrica REAL da Camera 0x74e45f\n"); }
        v = getenv("FPCAM");
        if (v && *v && *v != '0') { g_fcam_armed = 1;
            fprintf(stderr, "[lp] FPCAM armed: chamar o criador REAL da camera 0x46667d\n"); }
        /* card t_969da078: quem escreve [Player+0x140]/[+0x164] na rodada */
        v = getenv("WRFIELD");
        if (v && *v && *v != '0') {
            orig_wf_setctlid = (void (*)(CPU*))guest_fn_at_addr(0x006b7179u);
            orig_wf_spawn    = (void (*)(CPU*))guest_fn_at_addr(0x004e3d86u);
            orig_wf_apply    = (void (*)(CPU*))guest_fn_at_addr(0x006b4751u);
            fprintf(stderr, "[wf] WRFIELD armed: 0x6b7179=%p 0x4e3d86=%p 0x6b4751=%p\n",
                    (void*)orig_wf_setctlid, (void*)orig_wf_spawn, (void*)orig_wf_apply);
            if (orig_wf_setctlid) dispatch_patch(0x006b7179u, lp_wf_setctlid);
            if (orig_wf_spawn)    dispatch_patch(0x004e3d86u, lp_wf_spawn);
            if (orig_wf_apply)    dispatch_patch(0x006b4751u, lp_wf_apply);
            fflush(stderr);
        }
        v = getenv("CMREG");
        if (v && *v && *v != '0') {
            orig_cmreg = (void (*)(CPU*))guest_fn_at_addr(0x00508e36u);
            fprintf(stderr, "[cmreg] CMREG armed: 0x508e36=%p\n", (void*)orig_cmreg);
            if (orig_cmreg) dispatch_patch(0x00508e36u, lp_cmreg);
            fflush(stderr);
        } } }
    /* card t_ae9d8615: SCOPEDBG (0x80904d) e POSSESS (cadeia QI->vt[0x20]->vt[0x18]) */
    { const char *v = getenv("SCOPEDBG");
      if (v && *v && *v != '0') {
          orig_scoped = (void (*)(CPU*))guest_fn_at_addr(0x0080904du);
          if (orig_scoped) { dispatch_patch(0x0080904du, lp_scoped);
              fprintf(stderr, "[lp] SCOPEDBG armed: 0x80904d patched\n"); }
          else fprintf(stderr, "[lp] SCOPEDBG: 0x80904d NOT in fntab\n");
      } }
    { const char *v = getenv("POSSESS");
      if (v && *v && *v != '0') { g_possess_armed = 1;
          fprintf(stderr, "[lp] POSSESS armed: QI(0x1d4c2)->vt[0x20]->vt[0x18](player)\n"); } }
    { extern void lp_cigate_init(void); lp_cigate_init(); }
    { extern void lp_flowev_init(void); lp_flowev_init(); }
    { extern void lp_swfnat_init(void); lp_swfnat_init(); }
    { extern void lp_notify_init(void); lp_notify_init(); }
    { extern void lp_netprb_init(void); lp_netprb_init(); }
    { extern void lp_cigate2_init(void); lp_cigate2_init(); }
    { extern void lp_logindbg_init(void); lp_logindbg_init(); }
    { const char *v = getenv("CICLI");
      if (v && *v && *v != '0') {
          orig_ci_cb      = (void (*)(CPU*))guest_fn_at_addr(0x00670c47u);
          orig_eb_s23     = (void (*)(CPU*))guest_fn_at_addr(0x004b4863u);
          orig_eb_s2      = (void (*)(CPU*))guest_fn_at_addr(0x004b38bbu);
          fprintf(stderr, "[ci] CICLI armed: simbolos diretos 0x66fe36/0x66ff61/0x66fc9f/"
                          "0x66fba4/0x670bdc ocupados | cb=%d s23=%d s2=%d\n",
                  !!orig_ci_cb, !!orig_eb_s23, !!orig_eb_s2);
          if (orig_ci_cb)  dispatch_patch(0x00670c47u, lp_ci_cb);
          if (orig_eb_s23) dispatch_patch(0x004b4863u, lp_eb_s23);
          if (orig_eb_s2)  dispatch_patch(0x004b38bbu, lp_eb_s2);
          orig_eb_think = (void (*)(CPU*))guest_fn_at_addr(0x004b4077u);
          if (orig_eb_think) dispatch_patch(0x004b4077u, lp_eb_think);
          fflush(stderr);
      } }
    fflush(stderr);
}
/* ============================================================================
 * card t_8d23372f -- medir a RECURSAO da cauda (flags/AnimationSystem.inc).
 *
 * 0x80904d (busca no scope-stack do console) e 0x839d22 (push/pop do escopo de
 * script) sao chamados DIRETO pelo lift (`call sub_0080904d`), entao
 * dispatch_patch/fntab NAO intercepta -- a armadilha ja documentada do
 * 0x80a45a.  build_f3d.sh renomeia os dois simbolos no shard e estes wrappers
 * ocupam os nomes: tanto o call direto quanto a entrada da fntab passam aqui.
 *
 * Knob SCOPEWRAP=1|2:
 *   1 = so' a funcao 0x80904d; 2 = 0x80904d + 0x839d22.
 * SCOPEWRAP_MAX   numero maximo de linhas impressas por assinatura (default 400)
 * SCOPEWRAP_EVERY heartbeat a cada N chamadas (default 20000; 0 = off)
 *
 * A medida de recursao NAO depende do guest: o lift executa cada chamada
 * guest como chamada C, entao a pilha HOST cresce.  Guardamos o SP mais raso
 * ja' visto (base) e reportamos base-sp; crescimento monotono = recursao real.
 * ========================================================================= */
void sub_0080904d_lifted(CPU *c);
void sub_00839d22_lifted(CPU *c);

static long g_sw_d3d_calls, g_sw_scope_calls;
static uintptr_t g_sw_top_sp;         /* SP mais raso observado (base da pilha) */
static long g_sw_max_delta, g_sw_max_delta_scope;
static long g_sw_printed, g_sw_printed_scope;
extern char g_bfh_lastline[200];

static void sw_dump_scope(CPU *c, const char *fn, uintptr_t sp, uint32_t ret)
{
    uint32_t ecx = c->ecx;
    uint32_t nent = 0, arr = 0;
    if (ecx && mem_is_committed(ecx + 0x8bcu)) {
        nent = MR32(ecx + 0x8b8u);
        arr  = MR32(ecx + 0x2f0u);
    }
    fprintf(stderr, "[scope] %s spdelta=0x%lx calls=%ld/%ld this=0x%08x ret=0x%08x"
                    " arg0=0x%08x arg1=0x%08x arg2=0x%08x depth=0x%08x arr=0x%08x"
                    " | ultima linha: \"%s\"\n",
            fn, (long)(g_sw_top_sp - sp), g_sw_d3d_calls, g_sw_scope_calls,
            ecx, ret,
            (sp && mem_is_committed(sp + 4u)) ? MR32(sp + 4u) : 0u,
            (sp && mem_is_committed(sp + 8u)) ? MR32(sp + 8u) : 0u,
            (sp && mem_is_committed(sp + 0xcu)) ? MR32(sp + 0xcu) : 0u,
            nent, arr,
            g_bfh_lastline[0] ? g_bfh_lastline : "(nenhuma)");
    fflush(stderr);
}

void sub_0080904d(CPU *c)
{
    static int on = -1, maxn = 400;
    static long every = 20000;
    uintptr_t sp = (uintptr_t)&sp;
    if (on < 0) {
        on = getenv("SCOPEWRAP") ? atoi(getenv("SCOPEWRAP")) : 0;
        { const char *v = getenv("SCOPEWRAP_MAX");   if (v && *v) maxn  = atoi(v); }
        { const char *v = getenv("SCOPEWRAP_EVERY"); if (v && *v) every = atol(v); }
    }
    if (!on) { sub_0080904d_lifted(c); return; }
    g_sw_d3d_calls++;
    if (!g_sw_top_sp || sp > g_sw_top_sp) g_sw_top_sp = sp;
    {
        long d = (long)(g_sw_top_sp - sp);
        uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0u;
        if (d > g_sw_max_delta + 0x8000 || g_sw_d3d_calls <= 5
            || (g_sw_printed < maxn && d > 0x10000)) {
            g_sw_max_delta = d;
            g_sw_printed++;
            sw_dump_scope(c, "0x80904d", sp, ret);
        } else if (every > 0 && (g_sw_d3d_calls % every) == 0) {
            if (d > g_sw_max_delta) g_sw_max_delta = d;
            sw_dump_scope(c, "0x80904d(heartbeat)", sp, ret);
        }
    }
    sub_0080904d_lifted(c);
}

void sub_00839d22(CPU *c)
{
    static int on = -1, maxn = 400;
    static long every = 20000;
    uintptr_t sp = (uintptr_t)&sp;
    if (on < 0) {
        on = getenv("SCOPEWRAP") ? atoi(getenv("SCOPEWRAP")) : 0;
        { const char *v = getenv("SCOPEWRAP_MAX");   if (v && *v) maxn  = atoi(v); }
        { const char *v = getenv("SCOPEWRAP_EVERY"); if (v && *v) every = atol(v); }
    }
    if (on < 2) { sub_00839d22_lifted(c); return; }
    g_sw_scope_calls++;
    if (!g_sw_top_sp || sp > g_sw_top_sp) g_sw_top_sp = sp;
    {
        long d = (long)(g_sw_top_sp - sp);
        uint32_t ret = (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0u;
        if (d > g_sw_max_delta_scope + 0x8000 || g_sw_scope_calls <= 5
            || (g_sw_printed_scope < maxn && d > 0x10000)) {
            g_sw_max_delta_scope = d;
            g_sw_printed_scope++;
            sw_dump_scope(c, "0x839d22", sp, ret);
        } else if (every > 0 && (g_sw_scope_calls % every) == 0) {
            if (d > g_sw_max_delta_scope) g_sw_max_delta_scope = d;
            sw_dump_scope(c, "0x839d22(heartbeat)", sp, ret);
        }
    }
    sub_00839d22_lifted(c);
}

/* ============================================================================
 * card t_8d23372f -- possess DEPOIS do nivel, nao no meio da fabrica.
 * win32_ext.c (FORCELEVEL_GAME) chama esta funcao no instante em que
 * Game::loadLevel(0x4e8f5f) retorna, ou seja com o console do nivel ja'
 * terminado.  Knob LEVELDONE=1 (default OFF) para nao mudar rodadas antigas.
 *
 * Ordem: createPlayer(0x4f5493) -> setLocalPlayer(0x4f5290) -> possess real
 * (QI 0x1d4c2 -> vt[0x20] -> ClientConnection::setControlObject 0x699253).
 * ========================================================================== */
/* (card t_814d3912) Acha o objeto GameServer do PE: ctor 0x4e97e4 grava
 * [obj]=0xd6bf44 (vtable base) e [obj+0xa8]=0xd6c084 (sub-vtable; vt[0x20] =
 * 0x4e3d86).  Varre o heap na janela normal (+ PCOWIDE) pelo valor de vtable. */
static long g_nbase; static uint32_t g_gsub;
static void lp_find_vt_obj(uint32_t vt, long *n, uint32_t *sub) {
    int i, nwin = 1;
    uint32_t wins[2][2];
    *n = 0; *sub = 0;
    wins[0][0] = 0x10000000u; wins[0][1] = 0x20000000u;
    wins[1][0] = lp_pcowide_lo; wins[1][1] = lp_pcowide_hi;
    if (lp_pcowide()) nwin = 2;
    for (i = 0; i < nwin; i++) {
        for (uint32_t p = wins[i][0]; p < wins[i][1]; p += 0x1000u) {
            if (!mem_is_committed(p)) continue;
            for (uint32_t o = 0; o < 0x1000u; o += 4u) {
                uint32_t a = p + o, s;
                if (!mem_is_committed(a)) continue;
                if (MR32(a) != vt) continue;
                s = a + 0xa8u;
                if (!mem_is_committed(s) || MR32(s) != 0xd6c084u) continue;
                (*n)++;
                if (!*sub) *sub = s;
            }
        }
    }
}

/* ============================================================================
 * card t_0454ff4b -- o "Backend" e' instanciavel? e o que o spawn exige?
 *
 * Medido no PE (esta rodada):
 *   ctor 0x66fe36 = ctor de dice::hfe::backend::ClientInterface (vt 0xdd3c1c,
 *     sub-vt 0xdd3c14 em [this+4]); grava [this+0x38] = -1 (0x66fe79).
 *     Chamado de 0x4b5533 dentro do ctor do EABackend (vt 0xd565b4), que
 *     aloca 0xe0 e grava o ponteiro em [EABackend+0xb0].
 *   ClientInterface vt[0x18] = 0x66f1f5:  if ([this+0x38] == -1) return 0;
 *                                          else return ((void**)[this+0x2c])[[this+0x38]]
 *     -> [this+0x2c] e' o VETOR de clientes; vt[0x24] = (0x30-0x2c)/4 = count.
 *   o setter de [+0x38] e' 0x66f2b9 (chamado de 0x66fc28 e 0x67002a, ambos
 *     dentro de metodos do ClientInterface, com o indice vindo de um no').
 *   0x4e3d86 (GameServer sub-vt[0x20]) exige que esse [this+0x38] resolva para
 *     um objeto com vt[0x10]/[0xc]/[0x10c]/[0x108] (o ClientConnection).
 *
 * Knob BACKEND=<n> (default OFF):
 *   1 = so' MEDE (ClasseManager: registro por nome, EABackend, ClientInterface,
 *       vetor de clientes, [+0x38]) + tenta o descritor via ClassManager.vt[0x40].
 *   2 = + se o vetor de clientes estiver vazio, prova o muro chamando
 *       0x4e3d86 com o estado real e reportando o ponto de saida.
 *   3 = + seta [+0x38] pelo SETTER DO JOGO (0x66f2b9) com o primeiro indice
 *       existente e re-chama 0x4e3d86 (rotulado: a invocacao e' nossa, quem
 *       resolve o cliente e' o codigo do jogo).
 * ========================================================================== */
static int g_backend_level = -1, g_backend_done;

static void lp_bk_str(uint32_t s, char *out, size_t n)
{
    uint32_t sz, cap, p, i;
    out[0] = 0;
    if (!s || !mem_is_committed(s + 0x1cu)) return;
    sz  = MR32(s + 0x14u);
    cap = MR32(s + 0x18u);
    p   = (cap <= 15u) ? s + 4u : MR32(s + 4u);
    if (sz >= n) sz = (uint32_t)(n - 1);
    for (i = 0; i < sz; i++) {
        if (!mem_is_committed(p + i)) break;
        out[i] = (char)MR8(p + i);
    }
    out[i] = 0;
}

static void lp_backend_probe(CPU *c)
{
    uint32_t cm, cmvt, f48, f40, cls = 0, ci = 0, cci_vt = 0;
    uint32_t arr, end, cnt, id38 = 0xffffffffu, bstr, scratch;
    char nm[64];
    int i, nfound = 0;

    if (g_backend_level < 0) {
        const char *v = getenv("BACKEND");
        g_backend_level = (v && *v) ? atoi(v) : 0;
    }
    if (!g_backend_level || g_backend_done >= 3) return;
    g_backend_done++;

    scratch = (c->esp - 0x1000u) & ~0x0fu;
    bstr    = scratch + 0x20u;
    cm      = nc_dw(0x11df160u, 0);
    cmvt    = (cm && mem_is_committed(cm)) ? MR32(cm) : 0;
    f48     = (cmvt && mem_is_committed(cmvt + 0x48u)) ? MR32(cmvt + 0x48u) : 0;
    f40     = (cmvt && mem_is_committed(cmvt + 0x40u)) ? MR32(cmvt + 0x40u) : 0;

    fprintf(stderr, "[bk] == BACKEND level=%d call=%d ==\n", g_backend_level, g_backend_done);
    fprintf(stderr, "[bk] ClassManager[0x11df160]=0x%08x vt=0x%08x vt[0x40]=0x%08x vt[0x48]=0x%08x\n",
            cm, cmvt, f40, f48);

    /* 1) o vetor de entradas do ClassManager (this+0x24/0x28, no' de 0x28) */
    if (cm && mem_is_committed(cm + 0x28u)) {
        uint32_t b = MR32(cm + 0x24u), e = MR32(cm + 0x28u);
        cnt = (e > b) ? (e - b) / 0x28u : 0u;
        fprintf(stderr, "[bk] registro this+0x24: begin=0x%08x end=0x%08x -> %u entradas\n",
                b, e, cnt);
        for (i = 0; i < (int)cnt && i < 200; i++) {
            uint32_t node = b + (uint32_t)i * 0x28u;
            if (!mem_is_committed(node + 0x27u)) break;
            lp_bk_str(node + 8u, nm, sizeof nm);
            fprintf(stderr, "[bk]   [%3d] id=0x%04x fn=0x%08x val=0x%08x nome=\"%s\"\n",
                    i, MR32(node + 4u), MR32(node), MR32(node + 0x24u), nm);
            if (!strcmp(nm, "dice.hfe.Backend") || !strcmp(nm, "Backend")) nfound = i + 1;
        }
    }
    fprintf(stderr, "[bk] entrada \"Backend\" no registro: %s\n", nfound ? "SIM" : "NAO");

    /* 2) ClassManager.vt[0x48]("Backend") -> EABackend -> [.. +0xb0] ClientInterface */
    if (f48 && mem_is_committed(bstr) && mem_is_committed(bstr + 0x28u)) {
        uint32_t a1[1];
        bfh_str_build(bstr, "Backend", 7);
        a1[0] = bstr;
        cls = bfh_gcall(c, f48, cm, a1, 1);
        fprintf(stderr, "[bk] vt[0x48](\"Backend\") -> classe=0x%08x vt=0x%08x\n",
                cls, (cls && mem_is_committed(cls)) ? MR32(cls) : 0);
    }
    if (cls && mem_is_committed(cls)) {
        uint32_t cvt = MR32(cls);
        uint32_t f20 = (cvt && mem_is_committed(cvt + 0x20u)) ? MR32(cvt + 0x20u) : 0;
        fprintf(stderr, "[bk] EABackend: +0xac=0x%08x +0xb0(ClientInterface)=0x%08x +0xb4=0x%08x"
                        " +0xb8=0x%08x\n",
                nc_dw(cls, 0xacu), nc_dw(cls, 0xb0u), nc_dw(cls, 0xb4u), nc_dw(cls, 0xb8u));
        if (f20) {
            ci = bfh_gcall(c, f20, cls, 0, 0);
            fprintf(stderr, "[bk] EABackend.vt[0x20]=0x%08x() -> ClientInterface=0x%08x\n", f20, ci);
        }
        ci = ci ? ci : nc_dw(cls, 0xb0u);
    }
    if (ci && mem_is_committed(ci)) {
        cci_vt = MR32(ci);
        arr = nc_dw(ci, 0x2cu);
        end = nc_dw(ci, 0x30u);
        cnt = (end > arr) ? (end - arr) / 4u : 0u;
        id38 = nc_dw(ci, 0x38u);
        fprintf(stderr, "[bk] ClientInterface=0x%08x vt=0x%08x | [+0x2c]=0x%08x [+0x30]=0x%08x"
                        " -> %u clientes | [+0x38](id)=0x%08x | vt[0x18]=0x%08x\n",
                ci, cci_vt, arr, end, cnt, id38,
                (cci_vt && mem_is_committed(cci_vt + 0x18u)) ? MR32(cci_vt + 0x18u) : 0);
        for (i = 0; i < (int)cnt && i < 8; i++) {
            uint32_t p = arr + (uint32_t)i * 4u;
            uint32_t o = mem_is_committed(p) ? MR32(p) : 0;
            fprintf(stderr, "[bk]   cliente[%d] = 0x%08x vt=0x%08x\n",
                    i, o, (o && mem_is_committed(o)) ? MR32(o) : 0);
        }
        /* o getter do jogo: vt[0x18]() -> o objeto do cliente (ou 0) */
        {
            uint32_t f18 = (cci_vt && mem_is_committed(cci_vt + 0x18u)) ? MR32(cci_vt + 0x18u) : 0;
            if (f18 && f18 != 0x008ae58au)
                fprintf(stderr, "[bk] ClientInterface.vt[0x18]=0x%08x() -> 0x%08x  (0 == MURO do 0x4e3eab)\n",
                        f18, bfh_gcall(c, f18, ci, 0, 0));
        }
    } else fprintf(stderr, "[bk] SEM ClientInterface\n");

    /* 3) ClassManager.vt[0x40](desc{name="Backend", &slot, id1, id2, flags})
     *    -- o MESMO caminho de 0x408f22 (que usa id1=[0xd3a700]=0x1d4c0 e
     *    id2=[0xd3a720]=0x1d8aa para "Game").  O descritor e' construido pelo
     *    ctor do proprio engine (0x4065fc: +0x1c=dest, +0x20, +0x24, +0x28). */
    if (g_backend_level >= 1 && f40 && mem_is_committed(cm)) {
        uint32_t desc = scratch + 0x80u, dst = scratch + 0x140u;
        uint32_t fdesc = 0x004065fcu, a5[5], a1[1], o;
        /* descritor MEDIDO do proprio jogo em 0x860a8c (ret 0x860a91):
         *   name="Backend" dest=0x0115cdc0 id1=0x1d901 id2=0x1d902 flags=2
         * id2 = a entrada "dice.hfe.Backend" do registro (id=0x1d902). */
        uint32_t id2 = (nfound && mem_is_committed(cm + 0x24u))
                       ? MR32(MR32(cm + 0x24u) + ((uint32_t)(nfound - 1) * 0x28u) + 4u) : 0;
        uint32_t id1 = 0x1d901u, idf = 0x2u;
        { const char *oi = getenv("BKID1"); if (oi && *oi) id1 = (uint32_t)strtoul(oi, 0, 0); }
        for (i = 0; i < 0x60; i += 4) { MR32(desc + i) = 0; MR32(dst + i) = 0; }
        bfh_str_build(bstr, "Backend", 7);
        a5[0] = bstr; a5[1] = dst; a5[2] = id1; a5[3] = id2; a5[4] = idf;
        bfh_gcall(c, fdesc, desc, a5, 5);
        fprintf(stderr, "[bk] desc{name=\"Backend\", dest=0x%08x, 0x%x, 0x%x, %u}:"
                        " [+0x1c]=0x%08x [+0x20]=0x%08x [+0x24]=0x%08x [+0x28]=0x%08x\n",
                dst, id1, id2, idf, nc_dw(desc, 0x1cu), nc_dw(desc, 0x20u),
                nc_dw(desc, 0x24u), nc_dw(desc, 0x28u));
        { a1[0] = desc;
          o = bfh_gcall(c, f40, cm, a1, 1);
          fprintf(stderr, "[bk] ClassManager.vt[0x40]=0x%08x(desc) -> eax=0x%08x |"
                          " [dest=0x%08x]=0x%08x vt=0x%08x  (o jogo usa 0x860a8c/ret 0x860a91"
                          " com dest=0x115cdc0=0x%08x)\n",
                  f40, o, dst, nc_dw(dst, 0), (nc_dw(dst, 0) && mem_is_committed(nc_dw(dst, 0)))
                  ? MR32(nc_dw(dst, 0)) : 0, nc_dw(0x115cdc0u, 0));
          fflush(stderr); }
    }

    /* 4) o MURO e o teste do setter do jogo */
    if (g_backend_level >= 2 && ci && mem_is_committed(ci)) {
        uint32_t gs = 0, gsub = 0, gsvt, slot20, ns;
        long n = 0;
        lp_find_vt_obj(0xd6bf44u, &n, &gsub);
        gs = n;
        gsvt = gsub ? nc_dw(gsub, 0) : 0;
        slot20 = gsvt ? nc_dw(gsvt, 0x20u) : 0;
        ns = scratch + 0x180u;
        bfh_str_build(ns, "POCHero", 7);
        fprintf(stderr, "[bk] GameServer objs=%ld sub=0x%08x vt=0x%08x slot20=0x%08x"
                        " | [+0x38] antes=0x%08x\n", n, gsub, gsvt, slot20, nc_dw(ci, 0x38u));
        if (gsub && slot20 && mem_is_committed(gsub)) {
            uint32_t a[2]; a[0] = ns; a[1] = 0u;
            uint32_t r = bfh_gcall(c, slot20, gsub, a, 2);
            fprintf(stderr, "[bk] 0x4e3d86(sub=0x%08x,\"POCHero\",0) -> 0x%08x (0xffffffff = parou"
                            " no 0x4e36fd)\n", gsub, r);
            fflush(stderr);
        }
        if (g_backend_level >= 3 && cnt > 0 && nc_dw(ci, 0x38u) == 0xffffffffu) {
            uint32_t a1[1]; a1[0] = 0;   /* indice 0 do vetor de clientes */
            uint32_t r = bfh_gcall(c, 0x0066f2b9u, ci, a1, 1);   /* SETTER DO JOGO */
            fprintf(stderr, "[bk] setter do jogo 0x66f2b9(ci=0x%08x, idx=0) -> eax=0x%08x"
                            " | [+0x38] depois=0x%08x\n", ci, r, nc_dw(ci, 0x38u));
            { uint32_t f18 = (cci_vt && mem_is_committed(cci_vt + 0x18u)) ? MR32(cci_vt + 0x18u) : 0;
              if (f18 && f18 != 0x008ae58au)
                  fprintf(stderr, "[bk]   vt[0x18]=0x%08x() -> 0x%08x\n", f18,
                          bfh_gcall(c, f18, ci, 0, 0)); }
            if (gsub && slot20) {
                uint32_t a[2]; a[0] = ns; a[1] = 0u;
                uint32_t r2 = bfh_gcall(c, slot20, gsub, a, 2);
                fprintf(stderr, "[bk] 0x4e3d86 (DEPOIS do setter) -> 0x%08x | [+0x164]=0x%08x\n",
                        r2, nc_dw(nc_dw(0x11fd0b4u, 0), 0x6cu) ? nc_dw(nc_dw(nc_dw(0x11fd0b4u,0),0x6cu), 0x164u) : 0);
            }
        }
        fflush(stderr);
    }
    fflush(stderr);
}

void lp_level_done(CPU *c)
{
    static int on = -1;
    if (on < 0) on = getenv("LEVELDONE") ? atoi(getenv("LEVELDONE")) : 0;
    if (!on) return;
    {
        uint32_t g = mem_is_committed(0x116e390u) ? MR32(0x116e390u) : 0;
        uint32_t pm = mem_is_committed(0x11fd0b4u) ? MR32(0x11fd0b4u) : 0;
        uint32_t lm = mem_is_committed(0x116f628u) ? MR32(0x116f628u) : 0;
        fprintf(stderr, "[fp] LEVELDONE: loadLevel retornou. Game[0x116e390]=0x%08x"
                        " PM[0x11fd0b4]=0x%08x LevelMgr[0x116f628]=0x%08x"
                        " [pm+0x6c]=0x%08x world[0xe995a8]=0x%08x\n",
                g, pm, lm, pm ? nc_dw(pm, 0x6cu) : 0,
                mem_is_committed(0xe995a8u) ? MR32(0xe995a8u) : 0);
        fflush(stderr);
    }
    g_fp_done = 0;
    lp_force_player_impl(c);
    fflush(stderr);
    { static int on = -1; if (on < 0) { const char *v = getenv("BACKEND"); on = (v && *v) ? 1 : 0; }
      if (on) lp_backend_probe(c); }
    fflush(stderr);
    if (g_possess_armed) { lp_possess_probe(c); }
    fflush(stderr);
    { lp_scan_t sc[5]; lp_scan_make(sc); lp_scan_multi(sc, 5);
      lp_scan_dump("leveldone", sc, 5); }
    /* (card t_8d23372f) agora que ha' jogador local possuido, medir o proximo
     * elo do render: CameraManager + criador Game::vt[0xc4] (0x46667d) e a
     * fabrica CameraTemplate::vt[0x50] (0x74e45f). */
    /* (card t_814d3912) SPAWNPORT=<type>: chama a PORTA DO PROPRIO JOGO que
     * alimenta GameServer::vt[0x20] = 0x4e3d86.  Cadeia medida no disasm do PE:
     *   0x480608(this=[0x1175df4], type, id)
     *     -> 0x480452(this,type) = 0x48030c + predicado 0x4802a6
     *     -> 0x4806a3: **PlayerManager**.vt[0x20] = 0x4f5aee (acha Player por
     *        nome) -- NAO e' o GameServer.  O GameServer.vt[0x20] = 0x4e3d86
     *        so' aparece no .rdata da vtable 0xd6c084+0x20 (=0xd6c0a4): nenhum
     *        call direto no binario, e' dispatch virtual -- 0 chamadas no gate.
     *   0x4e3d86 -> 0x4e36fd (cria/acha Player) -> Player.vt[0x520]=0x6b4751
     *     -> Player.vt[0x104]=0x6b7179 -> [+0x164]=id
     * Como id==0 e' o branch que faz a resolucao de spawn + applySpawnData
     * (`cmp byte [ebp+0xc],0; jne 0x4e3f79` em 0x4e3e1f), passamos id=0.
     * Rotulado: a ENTRADA em 0x480608 e' sintetica; de 0x480608 para baixo e'
     * codigo do jogo (vtable dispatch inclusive).
     * SPAWNDIRECT=1: fallback rotulado -- GameServer.vt[0x20](&std::string,0)
     * direto, exatamente o item 2 do card. */
    { const char *v = getenv("SPAWNPORT");
      const char *vd = getenv("SPAWNDIRECT");
      int direct = (vd && *vd && *vd != '0');
      if ((v && *v) || direct) {
          uint32_t gs = nc_dw(0x11fd0b4u, 0);
          uint32_t lp = gs ? nc_dw(gs, 0x6cu) : 0;
          uint32_t cgl = nc_dw(0x116f628u, 0);
          uint32_t holder = nc_dw(0x1175df4u, 0);
          uint32_t type = (v && *v) ? (uint32_t)strtoul(v, 0, 0) : 5u;
          uint32_t id = 0u, gate = 0xdeadbeefu;
          uint32_t gsub = 0, slot20 = 0, gsvt = 0;
          long nbase = 0;
          const char *nm = getenv("SPAWNPORT_NAME"); if (!nm || !*nm) nm = "POCHero";
          /* (medido) [0x11fd0b4] e' o PlayerManager, NAO o GameServer: o unico
           * GameServer do PE e' o objeto de 0x208 bytes cujo ctor 0x4e97e4 grava
           * vt base 0xd6bf44 em [obj] e a sub-vtable 0xd6c084 em [obj+0xa8]
           * (vt[0x20] = 0x4e3d86 e' metodo DESSA sub-vtable; o this chega
           * ajustado em +0xa8 -- batendo com `add ebx,-0xa8` em 0x4e3da3).
           * Ache o objeto no heap pelo valor de vtable 0xd6bf44. */
          g_nbase = 0; g_gsub = 0;
          lp_find_vt_obj(0xd6bf44u, &g_nbase, &g_gsub);
          nbase = g_nbase; gsub = g_gsub;
          if (gsub) { gsvt = nc_dw(gsub, 0); slot20 = nc_dw(gsvt, 0x20u); }
          if (cgl && mem_is_committed(cgl)) {
              uint32_t cv = MR32(cgl);
              if (cv && mem_is_committed(cv + 0x158u)) {
                  uint32_t gf = nc_dw(cv, 0x158u);
                  if (gf && gf != 0x008ae58au) gate = bfh_gcall(c, gf, cgl, 0, 0);
              }
          }
          fprintf(stderr, "[spawnport] PM[0x11fd0b4]=0x%08x localPlayer=0x%08x"
                          " holder[0x1175df4]=0x%08x cgl=0x%08x gate(cgl.vt[0x158])=0x%08x/al=%u"
                          " | GameServer(vt 0xd6bf44) objs=%ld sub=0x%08x vt=0x%08x slot20=0x%08x"
                          " | [+0x164] antes=0x%08x [+0x140]=0x%08x | type=%u id=%u\n",
                  gs, lp, holder, cgl, gate, gate & 0xffu,
                  nbase, gsub, gsvt, slot20,
                  lp ? nc_dw(lp, 0x164u) : 0u, lp ? nc_dw(lp, 0x140u) : 0u,
                  type, id);
          fflush(stderr);
          if (lp && mem_is_committed(lp)) {
              long before_sp = wf_n_spawn, before_ap = wf_n_apply;
              uint32_t r = 0;
              if (holder && mem_is_committed(holder) && !direct) {
                  uint32_t a[2]; a[0] = type; a[1] = id;
                  /* estagio0: o que a porta 0x480608 exige --
                   * 0x480452(this,type) = 0x48030c(this,type) + predicado 0x4802a6. */
                  { uint32_t t1[1], e0, p0 = 0;
                    t1[0] = type;
                    e0 = bfh_gcall(c, 0x0048030cu, holder, t1, 1);
                    if (e0 && mem_is_committed(e0))
                        p0 = bfh_gcall(c, 0x004802a6u, e0, 0, 0);
                    fprintf(stderr, "[spawnport]  estagio0 0x48030c(this=0x%08x, type=%u)"
                                    " -> entrada=0x%08x | predicado 0x4802a6 -> %u\n",
                            holder, type, e0, p0 & 0xffu);
                    fflush(stderr); }
                  r = bfh_gcall(c, 0x00480608u, holder, a, 2);
                  fprintf(stderr, "[spawnport] 0x480608(type=%u,id=%u) -> ret=0x%08x"
                                  " | spawn-deser #%ld (antes %ld) apply #%ld (antes %ld)"
                                  " | [+0x164]=0x%08x\n",
                          type, id, r, wf_n_spawn, before_sp, wf_n_apply, before_ap,
                          nc_dw(lp, 0x164u));
                  fflush(stderr);
              }
              if (direct || wf_n_spawn == before_sp) {
                  uint32_t ns = (c->esp - 0x1200u) & ~0x0fu;
                  if (gsub && slot20 && mem_is_committed(gsub) && mem_is_committed(ns) &&
                      mem_is_committed(ns + 0x40u)) {
                                    uint32_t a[2], r1, r2, r3, cm, cmvt, f48, bstr;
                      bfh_str_build(ns, nm, (uint32_t)strlen(nm));
                      a[0] = ns; a[1] = 0u;
                      /* (card t_814d3912) DIAGNOSTICO por estagio, NAO destrutivo:
                       *  estagio2  ClassManager.vt[0x48]("Backend") -> classe
                       *  estagio2b classe->vt[0x20]()                  (0x4e3e8e)
                       *  estagio2c esse->vt[0x18]()                    (0x4e3ea4)
                       *  estagio3  GameServer.vt[0x34](0xff)            (0x4e3e37)
                       * Em 0x4e3e82..0x4e3eab o 0x4e3d86 DESISTE do spawn quando
                       * qualquer um desses devolve 0 -- por isso medimos cada um. */
                      cm = nc_dw(0x11df160u, 0);
                      cmvt = (cm && mem_is_committed(cm)) ? nc_dw(cm, 0) : 0u;
                      f48 = (cmvt && mem_is_committed(cmvt + 0x48u)) ? nc_dw(cmvt, 0x48u) : 0u;
                      bstr = ((c->esp - 0x800u) & ~0x0fu);
                      if (f48 && mem_is_committed(cm) && mem_is_committed(bstr) &&
                          mem_is_committed(bstr + 0x20u)) {
                          uint32_t b1[1];
                          bfh_str_build(bstr, "Backend", 7);
                          b1[0] = bstr;
                          r2 = bfh_gcall(c, f48, cm, b1, 1);
                      } else r2 = 0xdeadbeefu;
                      fprintf(stderr, "[spawnport]  estagio2 ClassManager=0x%08x vt[0x48]=0x%08x"
                                      "(\"Backend\") -> 0x%08x\n", cm, f48, r2);
                      fflush(stderr);
                      r1 = 0; 
                      if (r2 && r2 != 0xdeadbeefu && mem_is_committed(r2)) {
                          uint32_t cvt = nc_dw(r2, 0);
                          uint32_t f20 = (cvt && mem_is_committed(cvt + 0x20u)) ? nc_dw(cvt, 0x20u) : 0u;
                          uint32_t o20 = (f20 && f20 != 0x008ae58au) ? bfh_gcall(c, f20, r2, 0, 0) : 0u;
                          uint32_t ovt = (o20 && mem_is_committed(o20)) ? nc_dw(o20, 0) : 0u;
                          uint32_t f18 = (ovt && mem_is_committed(ovt + 0x18u)) ? nc_dw(ovt, 0x18u) : 0u;
                          r1 = (f18 && f18 != 0x008ae58au) ? bfh_gcall(c, f18, o20, 0, 0) : 0u;
                          fprintf(stderr, "[spawnport]  estagio2b classe=0x%08x vt=0x%08x "
                                          "vt[0x20]=0x%08x -> 0x%08x | vt=0x%08x vt[0x18]=0x%08x "
                                          "-> 0x%08x\n", r2, cvt, f20, o20, ovt, f18, r1);
                          fflush(stderr);
                      }
                      { uint32_t gv = nc_dw(gsub, 0), f34 =
                            (gv && mem_is_committed(gv + 0x34u)) ? nc_dw(gv, 0x34u) : 0u;
                        uint32_t a3[1]; a3[0] = 0xffu;
                        r3 = (f34 && f34 != 0x008ae58au) ? bfh_gcall(c, f34, gsub, a3, 1) : 0xdeadbeefu;
                        fprintf(stderr, "[spawnport]  estagio3 GameServer.vt[0x34]=0x%08x(0xff)"
                                        " -> 0x%08x\n", f34, r3);
                        fflush(stderr); }
                      if (!r1 && !getenv("SPAWNFORCE")) {
                          /* medido: com a classe Backend SEM instancia
                           * (0x66f1f5 le [+0x38]==0xffffffff -> 0) o 0x4e3d86
                           * desiste em 0x4e3eab e NUNCA chama applySpawnData.
                           * Nao invocamos o deserializador nesse estado (a
                           * chamada deixa o cliente em fault loop); a medida do
                           * muro acima e' a evidencia. SPAWNFORCE=1 ignora. */
                          fprintf(stderr, "[spawnport] MURO: classe Backend sem instancia"
                                          " (0x66f1f5) -> 0x4e3d86 desiste em 0x4e3eab;"
                                          " spawn NAO emitido (SPAWNFORCE=1 forcaria)\n");
                          fflush(stderr);
                      } else {
                      fprintf(stderr, "[spawnport] ATALHO: GameServer.vt[0x20]=0x%08x"
                                      "(this(sub)=0x%08x, &\"%s\"=0x%08x, 0)\n",
                              slot20, gsub, nm, ns);
                      fflush(stderr);
                      r = bfh_gcall(c, slot20, gsub, a, 2);
                      fprintf(stderr, "[spawnport]   -> ret=0x%08x | spawn-deser #%ld"
                                      " apply #%ld | [+0x164]=0x%08x [+0x140]=0x%08x\n",
                              r, wf_n_spawn, wf_n_apply, nc_dw(lp, 0x164u),
                              nc_dw(lp, 0x140u));
                      fflush(stderr);
                      }
                  } else {
                      fprintf(stderr, "[spawnport] atalho impossivel: sub=0x%08x vt=0x%08x"
                                      " slot20=0x%08x scratch=0x%08x\n", gsub, gsvt, slot20, ns);
                      fflush(stderr);
                  }
              }
          } else fprintf(stderr, "[spawnport] sem localPlayer -- nada feito\n");
          fflush(stderr);
      } }
    /* (card t_969da078) SPAWNTRY=<id>: chama o aplicador de spawn DO JOGO
     * (Player::applySpawnData 0x6b4751) com um SpawnInfo zerado e [+0x34]=id.
     * Rotulado: a INVOCACAO e' sintetica, mas quem preenche [+0x164] e' o
     * setter do proprio jogo (0x6b7179), e o efeito e' medido pelos getters. */
    { const char *v = getenv("SPAWNTRY");
      if (v && *v) {
          uint32_t pm = nc_dw(0x11fd0b4u, 0);
          uint32_t lp = pm ? nc_dw(pm, 0x6cu) : 0;
          uint32_t info = (c->esp - 0x400u) & ~0x0fu;
          uint32_t id = (uint32_t)strtoul(v, 0, 0);
          uint32_t before = nc_dw(lp, 0x164u);
          fprintf(stderr, "[spawntry] localPlayer=0x%08x [+0x164] antes=0x%08x"
                          " | applySpawnData(0x6b4751) com info=0x%08x id=%u\n",
                  lp, before, info, id);
          fflush(stderr);
          if (lp && mem_is_committed(info) && mem_is_committed(info + 0x60u)) {
              for (uint32_t o = 0; o < 0x60u; o += 4u) MR32(info + o) = 0;
              MR32(info + 0x34u) = id;
              { uint32_t a1[1]; a1[0] = info;
                uint32_t r = bfh_gcall(c, 0x006b4751u, lp, a1, 1);
                fprintf(stderr, "[spawntry] ret=0x%08x | [+0x164] depois=0x%08x  [+0x140]=0x%08x\n",
                        r, nc_dw(lp, 0x164u), nc_dw(lp, 0x140u));
                fflush(stderr); }
          } else fprintf(stderr, "[spawntry] sem localPlayer/scratch -- nada feito\n");
          fflush(stderr);
      } }
    if (g_fcam_armed)   lp_cam_probe(c);
    if (g_fpctor_armed) lp_ctor_probe(c);
    fflush(stderr);
    fflush(stderr);
}

/* ============================================================================
 * card t_8d23372f -- DEBUG ASSERTIONS do guest (0x485053).
 * A cauda do nivel chega a asserts de build DEBUG que, no runtime headless,
 * chamam MessageBox (que devolve 0) e `exit(42)` -> o cliente morre com
 * "Debug assertion failed! Module: Physics File: CollisionMeshTemplate.cpp
 * Line: 345".  Um build RELEASE nao tem assert: pular o handler e' emular
 * exatamente isso.  Knob NOASSERT=1 (default OFF).  Sempre logamos o texto do
 * assert (std::string em [esp+4]) e o endereco de retorno (sitio do assert).
 * ========================================================================== */
void sub_00485053_lifted(CPU *c);
static void lp_dump_stdstr(uint32_t s, char *out, size_t n)
{
    uint32_t sz, cap, p;
    out[0] = 0;
    if (!s || !mem_is_committed(s + 0x1cu)) return;
    sz  = MR32(s + 0x14u);
    cap = MR32(s + 0x18u);
    p   = (cap <= 15u) ? s + 4u : MR32(s + 4u);
    if (!p || !mem_is_committed(p) || sz >= n) sz = (sz >= n ? (uint32_t)(n - 1) : sz);
    { size_t i;
      for (i = 0; i < sz && i + 1 < n && mem_is_committed(p + (uint32_t)i); i++)
          out[i] = (char)MR8(p + (uint32_t)i);
      out[i] = 0; }
}
void sub_00485053(CPU *c)
{
    static int on = -1;
    static long n;
    uint32_t arg;
    char t[256];
    if (on < 0) on = getenv("NOASSERT") ? atoi(getenv("NOASSERT")) : 0;
    arg = (c->esp && mem_is_committed(c->esp + 4u)) ? MR32(c->esp + 4u) : 0u;
    lp_dump_stdstr(arg, t, sizeof t);
    n++;
    fprintf(stderr, "[assert] #%ld ret=0x%08x arg=0x%08x texto=\"%s\"%s\n",
            n, (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0u, arg, t,
            on ? " -> PULADO (NOASSERT)" : " -> handler real (exit 42)");
    fflush(stderr);
    if (!on) { sub_00485053_lifted(c); return; }
    c->eax = 1;
    POP32(c->eip);
    c->esp += 4u;                 /* ret 4 */
}

/* ============================================================================
 * card t_55f6fb55 -- EABackend auto-login: QUEM arma o estado (0x180) e o
 * registro do LocalSoldierLookupCallback.
 *
 * Estatico medido neste card (binario do jogo, objdump):
 *   0x4b492f  EABackend vt(0xd565b4)+0x48 = TICK: exige [eb+0x17c]!=0 e
 *             vt[0x54]()==1 ; so' entao chama a maquina de estados 0x4b43b6.
 *   0x4b43b6  maquina de estados: primeiro gate e' vt[0x34]()==[eb+0x180].
 *             Com [eb+0x180]==0 ela sai em 0x4b44bd -> 0x4b46ff -> ret, ANTES
 *             de olhar +0x19c/+0x1b8/+0x1d4.  Logo: 0x180 (estado) e' o
 *             primeiro elo, nao as strings.
 *   0x4b3b1a  EABackend vt(0xd565b4)+0x28 = ENTER(a1,a2,a3): std::string::
 *             operator= em eb+0x188/eb+0x1a4/eb+0x1c0, [eb+0x17c]=1,
 *             [eb+0x184]=0, [eb+0x180]=1  <== UNICO escritor de 0x17c/estado 1
 *   0x4b37ac  vt+0x2c = wrapper que chama vt[0x28] com DUAS strings vazias
 *             (0xd5340a/0xd5340b) + 1 argumento.
 *   0x4b398b  handler de codigo de login (this, int code, string&): grava
 *             [eb+0x10]=code e decide o estado; chamado pelos slots
 *             0x30/0x34/0x38/0x3c do EABackend (0x4b3b99/0x4b3bd9/...).
 *   0x66f0e1  ClientInterface vt+0x4  (1 string) e
 *   0x66eec5  ClientInterface vt+0x8  (3 strings): os dois caminhos que o
 *             estado chama para sincronizar nomes; ambos exigem
 *             EABackend.vt[0x54]()==1 (bit 2 de 0x168).
 *
 * Knob CIGATE=1: ocupa esses pontos e loga estado/flags/strings/caller.
 * Knob CIGATE_FORCE=1 (atalho ROTULADO): no primeiro tick em que o
 * ClientInterface ja existe e o estado ainda e' 0, chama vt[0x28] (0x4b3b1a)
 * com tres strings de guest ("POCHero","POCHero","") e mede se a cadeia
 * addClient/push anda.  NAO e' caminho natural.
 * ========================================================================= */
static void (*orig_gt_enter)(CPU*);    /* 0x4b3b1a  vt+0x28 ENTER        */
static void (*orig_gt_ewrap)(CPU*);    /* 0x4b37ac  vt+0x2c wrapper      */
static void (*orig_gt_code)(CPU*);     /* 0x4b398b  handler de codigo    */
static void (*orig_gt_sm)(CPU*);       /* 0x4b43b6  maquina de estados   */
static void (*orig_gt_tick)(CPU*);     /* 0x4b492f  tick do EABackend    */
static void (*orig_gt_civ1)(CPU*);     /* 0x66f0e1  CI vt+0x4            */
static void (*orig_gt_civ2)(CPU*);     /* 0x66eec5  CI vt+0x8            */
static long g_gt_n_enter, g_gt_n_ewrap, g_gt_n_code, g_gt_n_sm, g_gt_n_tick,
            g_gt_n_v1, g_gt_n_v2;
static int g_gt_force, g_gt_forced;

static void gt_state(const char *tag, uint32_t eb) {
    char s1[96], s2[96], s3[96];
    uint32_t ci = eb ? nc_dw(eb, 0xb0u) : 0;
    int vec = -1;
    if (ci && mem_is_committed(ci + 0x38u)) {
        uint32_t b = MR32(ci + 0x2cu), e = MR32(ci + 0x30u);
        vec = (e >= b) ? (int)((e - b) >> 2) : -2;
    }
    lp_dump_stdstr(eb + 0x188u, s1, sizeof s1);
    lp_dump_stdstr(eb + 0x1a4u, s2, sizeof s2);
    lp_dump_stdstr(eb + 0x1c0u, s3, sizeof s3);
    fprintf(stderr, "[gt] %s eb=0x%08x state180=%u n184=%u f168=0x%08x b17c=%u"
                    " s188=\"%s\" s1a4=\"%s\" s1c0=\"%s\" | 0x19c=%u 0x1b8=%u"
                    " 0x1d4=0x%08x | ci=0x%08x vec=%d [+0x38]=0x%08x\n",
            tag, eb, nc_dw(eb, 0x180u), nc_dw(eb, 0x184u), nc_dw(eb, 0x168u),
            (unsigned)MR8(eb + 0x17cu), s1, s2, s3,
            nc_dw(eb, 0x19cu), nc_dw(eb, 0x1b8u), nc_dw(eb, 0x1d4u),
            ci, vec, ci ? nc_dw(ci, 0x38u) : 0);
    fflush(stderr);
}
static uint32_t gt_ret(CPU *c){ return (c->esp && mem_is_committed(c->esp)) ? MR32(c->esp) : 0; }
static uint32_t gt_arg(CPU *c, int i){ uint32_t a = c->esp + 4u * (uint32_t)(i + 1);
    return (a && mem_is_committed(a)) ? MR32(a) : 0; }

/* (card t_6748e854) FILMDBG=1: o objeto do "account login flow" que o filme
 * (SwiffPlayer) dirige fica em [0x7064a2cc]; campos 0,4,8 = state/erro/soldier.
 * Leitura pura de memoria do guest (nenhuma chamada ao guest) para ver em que
 * estado o filme para depois do login da conta. */
static void lp_filmdbg(void) {
    static int on = -1;
    static long n;
    if (on < 0) { const char *e = getenv("FILMDBG"); on = (e && *e && *e != '0') ? 1 : 0; }
    if (!on) return;
    n++;
    if ((n % 120) != 0) return;
    {
        uint32_t p = (mem_is_committed(0x7064a2ccu)) ? MR32(0x7064a2ccu) : 0;
        uint32_t st = (p && mem_is_committed(p)) ? MR32(p) : 0;
        uint32_t er = (p && mem_is_committed(p + 4u)) ? MR32(p + 4u) : 0;
        uint32_t s8 = (p && mem_is_committed(p + 8u)) ? MR8(p + 8u) : 0;
        uint32_t b  = (mem_is_committed(0x7064a2d0u)) ? MR32(0x7064a2d0u) : 0;
        uint32_t bvt = (b && mem_is_committed(b)) ? MR32(b) : 0;
        uint32_t b168 = (b && mem_is_committed(b + 0x168u)) ? MR32(b + 0x168u) : 0;
        fprintf(stderr, "[film] flow=0x%08x state=%u err=0x%x f8=%u | b=%08x bvt=%08x b168=0x%x\n",
                p, st, er, s8, b, bvt, b168);
        /* FILMDBG=2 (diagnostico, NAO e' o fluxo natural): se o flow ficar
         * preso em state=2 (o predicado do host vt[0x54] nunca fica verdadeiro
         * neste harness), marca 100/0 UMA vez para medir se o RESTO da cadeia
         * (getSoldierCount -> loginSoldier -> NuLoginPersona -> Theater USER)
         * funciona.  Knob separado: FORCEFLOW=1. */
        { static int ff = -1, done;
          if (ff < 0) { const char *e = getenv("FORCEFLOW"); ff = (e && *e && *e != '0') ? 1 : 0; }
          if (ff && !done && p && st == 2 && n > 2400) {
              done = 1;
              fprintf(stderr, "[film] FORCEFLOW ** atalho **: state=100 err=0 (era %u/0x%x)\n", st, er);
              MR32(p) = 100u;
              MR32(p + 4u) = 0u;
              MR8(p + 8u) = 0u;
              fflush(stderr);
          } }
        fflush(stderr);
    }
}

static void lp_gt_enter(CPU *c) {
    static int shown;
    char s1[96], s2[96], s3[96];
    uint32_t eb_self = c->ecx;      /* guardado: o corpo clobbera ecx */
    g_gt_n_enter++;
    lp_dump_stdstr(gt_arg(c, 0), s1, sizeof s1);
    lp_dump_stdstr(gt_arg(c, 1), s2, sizeof s2);
    lp_dump_stdstr(gt_arg(c, 2), s3, sizeof s3);
    if (shown < 40 || (g_gt_n_enter % 200) == 0) {
        shown++;
        fprintf(stderr, "[gt] ENTER vt+0x28 0x4b3b1a #%ld eb=0x%08x a1=\"%s\" a2=\"%s\""
                        " a3=\"%s\" ret=0x%08x\n", g_gt_n_enter, c->ecx, s1, s2, s3, gt_ret(c));
        fflush(stderr);
    }
    if (orig_gt_enter) orig_gt_enter(c);
    if (shown <= 40) gt_state("ENTER->", eb_self);
}
static void lp_gt_ewrap(CPU *c) {
    g_gt_n_ewrap++;
    if (g_gt_n_ewrap <= 20)
        fprintf(stderr, "[gt] wrapper vt+0x2c 0x4b37ac #%ld eb=0x%08x arg=0x%08x ret=0x%08x\n",
                g_gt_n_ewrap, c->ecx, gt_arg(c, 0), gt_ret(c));
    if (orig_gt_ewrap) orig_gt_ewrap(c);
}
static void lp_gt_code(CPU *c) {
    static int shown;
    char s[96];
    uint32_t code = gt_arg(c, 0);
    g_gt_n_code++;
    lp_dump_stdstr(gt_arg(c, 1), s, sizeof s);
    if (shown < 60 || (g_gt_n_code % 200) == 0) {
        shown++;
        fprintf(stderr, "[gt] CODE 0x4b398b #%ld eb=0x%08x code=%u(0x%x) txt=\"%s\""
                        " ret=0x%08x\n", g_gt_n_code, c->ecx, code, code, s, gt_ret(c));
        fflush(stderr);
    }
    if (orig_gt_code) orig_gt_code(c);
    if (shown <= 60 && (code >= 0x3e8u && code <= 0x410u)) gt_state("CODE->", c->ecx);
}
static void lp_gt_sm(CPU *c) {
    static int shown;
    g_gt_n_sm++;
    if (shown < 30 || (g_gt_n_sm % 500) == 0) {
        shown++;
        gt_state("SM 0x4b43b6", c->ecx);
    }
    if (orig_gt_sm) orig_gt_sm(c);
    if (g_gt_n_sm <= 5) gt_state("SM->", c->ecx);
}
static void lp_gt_tick(CPU *c) {
    static int shown;
    g_gt_n_tick++;
    lp_filmdbg();
    if (shown < 12 || (g_gt_n_tick % 900) == 0) {
        shown++;
        gt_state("TICK 0x4b492f", c->ecx);
    }
    if (g_gt_force && !g_gt_forced) {
        uint32_t eb = c->ecx, ci = eb ? nc_dw(eb, 0xb0u) : 0;
        if (eb && ci && nc_dw(eb, 0x180u) == 0 && nc_dw(eb, 0x184u) == 0) {
            uint32_t scratch = (c->esp - 0x600u) & ~0x0fu;
            uint32_t a[3];
            { const char *nm = getenv("CIGATE_NAME");
              const char *s1 = nm ? nm : "POCHero";
              bfh_str_build(scratch,        s1, (int)strlen(s1));
              bfh_str_build(scratch + 0x80, s1, (int)strlen(s1));
              bfh_str_build(scratch + 0x100, "", 0); }
            a[0] = scratch; a[1] = scratch + 0x80; a[2] = scratch + 0x100;
            g_gt_forced = 1;
            fprintf(stderr, "[gt] CIGATE_FORCE ** atalho rotulado **: chamando vt[0x28]"
                            " (0x4b3b1a) em eb=0x%08x\n", eb);
            fflush(stderr);
            { uint32_t r = bfh_gcall(c, 0x004b3b1au, eb, a, 3);
              fprintf(stderr, "[gt] CIGATE_FORCE -> eax=0x%08x\n", r); fflush(stderr); }
            gt_state("FORCE->", eb);
        }
    }
    { extern void lp_gt_maybe_post(CPU*, uint32_t);
      extern void lp_gt_force2(CPU*, uint32_t);
      if (c->ecx && nc_dw(c->ecx, 0xb0u)) lp_gt_maybe_post(c, c->ecx);
      if (c->ecx && nc_dw(c->ecx, 0xb0u)) lp_gt_force2(c, c->ecx); }
    if (orig_gt_tick) orig_gt_tick(c);
}
static void lp_gt_civ1(CPU *c) {
    char s[96]; g_gt_n_v1++;
    lp_dump_stdstr(gt_arg(c, 0), s, sizeof s);
    if (g_gt_n_v1 <= 40)
        fprintf(stderr, "[gt] CI vt+0x4 0x66f0e1 #%ld ci=0x%08x a1=\"%s\" ret=0x%08x\n",
                g_gt_n_v1, c->ecx, s, gt_ret(c));
    if (orig_gt_civ1) orig_gt_civ1(c);
}
static void lp_gt_civ2(CPU *c) {
    char s1[96], s2[96], s3[96]; g_gt_n_v2++;
    lp_dump_stdstr(gt_arg(c, 0), s1, sizeof s1);
    lp_dump_stdstr(gt_arg(c, 1), s2, sizeof s2);
    lp_dump_stdstr(gt_arg(c, 2), s3, sizeof s3);
    if (g_gt_n_v2 <= 40)
        fprintf(stderr, "[gt] CI vt+0x8 0x66eec5 #%ld ci=0x%08x a1=\"%s\" a2=\"%s\" a3=\"%s\""
                        " ret=0x%08x\n", g_gt_n_v2, c->ecx, s1, s2, s3, gt_ret(c));
    if (orig_gt_civ2) orig_gt_civ2(c);
}
/* ===========================================================================
 * card t_b2dab3d3 -- ORDEM do login: quem chama EABackend vt[0x54] e quando o
 * bit 4 de f168 ("conta logada") liga, + quem le/guarda soldierName.
 *
 * Knob FLOWEV=1 (so' mede):
 *   (a) histograma dos CHAMADORES de vt[0x54] (0x4b7a8c) por endereco de
 *       retorno.  Decide se o filme (ret 0x7054a0d6 no estado 2 / 0x7054a174)
 *       chama o predicado ou se so' o tick do EABackend chama;
 *   (b) cada transicao de f168 (o bit 4 = conta logada) com o estado do flow
 *       do filme (objeto [0x7064a2cc]) no MESMO instante;
 *   (c) hooks tardios (module_fn_at/module_watch, tentados a cada chamada ate
 *       o SwiffPlayer estar mapeado) em updateAccountLoginFlow 0x70502798 e no
 *       corpo do flow 0x70504f7a.
 * Knob OPTDBG=1: dump do Settings (array de ids em [0x115ca84]) e do
 *   SettingsRepostitory ([0x11df15c]) no instante de Backend::connect.
 * Knob SOLDIERNAME=<nome>: o read-point do repositorio (0x856cb8, o alvo do
 *   vt[0x40] que Backend::connect chama) responde com <nome> quando a chave
 *   soldierName/eaAccountName/eaAccountPassword esta VAZIA.  Assim o `enter`
 *   recebe o nome pelo caminho natural (as strings que 0x401f58 le).
 * ========================================================================= */
static void (*orig_gt_vt54)(CPU*);
static long g_gt_n_vt54;
static void lp_gt_vt54(CPU *c);

typedef struct { uint32_t ret; long n; } lp_fe_caller;
static lp_fe_caller g_fe_h[12];
static int      g_fe_nh;
static int      g_fe_on = -1;
static long     g_fe_nv54;
static uint32_t g_fe_prev168;
static int      g_fe_168_init;
static int      g_fe_watch_tries;
static mod_fn   g_fe_orig_upd, g_fe_orig_flow;
static long     g_fe_n_upd, g_fe_n_flow;

static int lp_fe_enabled(void) {
    if (g_fe_on < 0) { const char *e = getenv("FLOWEV"); g_fe_on = (e && *e && *e != '0') ? 1 : 0; }
    return g_fe_on;
}
static void lp_fe_hist(const char *tag) {
    int i;
    fprintf(stderr, "[flowev] %s vt54=%ld chamadores(ret:n):", tag, g_fe_nv54);
    for (i = 0; i < g_fe_nh; i++) fprintf(stderr, " %08x:%ld", g_fe_h[i].ret, g_fe_h[i].n);
    fprintf(stderr, "\n"); fflush(stderr);
}
static void lp_fe_note_caller(uint32_t ret) {
    int i;
    g_fe_nv54++;
    for (i = 0; i < g_fe_nh; i++) if (g_fe_h[i].ret == ret) { g_fe_h[i].n++; goto maybe; }
    if (g_fe_nh < 12) { g_fe_h[g_fe_nh].ret = ret; g_fe_h[g_fe_nh].n = 1; g_fe_nh++; }
maybe:
    if ((g_fe_nv54 % 2000) == 0) lp_fe_hist("hist");
}
static void lp_fe_sample168(uint32_t f168) {
    if (!g_fe_168_init) { g_fe_168_init = 1; g_fe_prev168 = f168;
        fprintf(stderr, "[flowev] f168 inicial=0x%08x (bit4=%d)\n", f168, (f168 & 4) ? 1 : 0);
        fflush(stderr); return; }
    if (f168 == g_fe_prev168) return;
    { uint32_t p = nc_dw(0x7064a2ccu, 0);
      uint32_t ci = nc_dw(0x115ca84u, 0);
      fprintf(stderr, "[flowev] f168 0x%08x -> 0x%08x  bit4:%d->%d  | flow=%08x state=%u err=%u"
                      " | settings=%08x | bus[0x11df164]=%08x\n",
              g_fe_prev168, f168, (g_fe_prev168 & 4) ? 1 : 0, (f168 & 4) ? 1 : 0,
              p, p ? MR32(p) : 0, p ? MR32(p + 4u) : 0, ci, nc_dw(0x11df164u, 0)); }
    g_fe_prev168 = f168; fflush(stderr);
}
/* --- hooks do login-flow do filme (so' depois de o modulo estar mapeado) --- */
static void lp_fe_upd(CPU *c) {
    g_fe_n_upd++;
    if (g_fe_n_upd <= 8 || (g_fe_n_upd % 500) == 0) {
        uint32_t p = nc_dw(0x7064a2ccu, 0);
        fprintf(stderr, "[flowev] updateAccountLoginFlow #%ld this=0x%08x flow=0x%08x"
                        " state=%u err=%u\n", g_fe_n_upd, c->ecx, p, p ? MR32(p) : 0,
                p ? MR32(p + 4u) : 0);
        fflush(stderr);
    }
    if (g_fe_orig_upd) g_fe_orig_upd(c);
    if (g_fe_n_upd <= 8) {
        uint32_t p = nc_dw(0x7064a2ccu, 0);
        fprintf(stderr, "[flowev]   -> state=%u err=%u ret=0x%08x\n", p ? MR32(p) : 0,
                p ? MR32(p + 4u) : 0, gt_ret(c));
        fflush(stderr);
    }
}
static void lp_fe_flow(CPU *c) {
    g_fe_n_flow++;
    if (g_fe_n_flow <= 8 || (g_fe_n_flow % 500) == 0)
        fprintf(stderr, "[flowev] flow 0x70504f7a #%ld this=0x%08x state=%u err=%u\n",
                g_fe_n_flow, c->ecx, c->ecx ? MR32(c->ecx) : 0, c->ecx ? MR32(c->ecx + 4u) : 0);
    if (g_fe_orig_flow) g_fe_orig_flow(c);
    fflush(stderr);
}
/* Os outros dois nativos que o filme expoe: getAccountLoginFlowState
 * (0x7050157d) e getLoginState (0x705045b6).  Medir a FREQUENCIA deles diz se
 * o timer/EnterFrame do filme roda (e portanto se a falta de
 * updateAccountLoginFlow e' o script do filme, nao o harness). */
static mod_fn g_fe_orig_st8, g_fe_orig_lst;
static long g_fe_n_st8, g_fe_n_lst;
static void lp_fe_st8(CPU *c) {
    g_fe_n_st8++;
    if (g_fe_n_st8 <= 6 || (g_fe_n_st8 % 1000) == 0) {
        uint32_t p = nc_dw(0x7064a2ccu, 0);
        fprintf(stderr, "[flowev] getAccountLoginFlowState #%ld -> flow=%08x state=%u\n",
                g_fe_n_st8, p, p ? MR32(p) : 0);
        fflush(stderr);
    }
    if (g_fe_orig_st8) g_fe_orig_st8(c);
}
static void lp_fe_lst(CPU *c) {
    g_fe_n_lst++;
    if (g_fe_n_lst <= 6 || (g_fe_n_lst % 1000) == 0) {
        fprintf(stderr, "[flowev] getLoginState #%ld this=%08x\n", g_fe_n_lst, c->ecx);
        fflush(stderr);
    }
    if (g_fe_orig_lst) g_fe_orig_lst(c);
}
static void lp_fe_try_watch(void) {
    mod_fn a, b, s8, ls;
    if (g_fe_orig_upd && g_fe_orig_flow && g_fe_orig_st8 && g_fe_orig_lst) return;
    if (g_fe_watch_tries >= 400) return;
    g_fe_watch_tries++;
    a = module_fn_at(0x70502798u); b = module_fn_at(0x70504f7au);
    s8 = module_fn_at(0x7050157du); ls = module_fn_at(0x705045b6u);
    if (!a || !b) {
        if (g_fe_watch_tries <= 3 || (g_fe_watch_tries % 100) == 0)
            fprintf(stderr, "[flowev] watch: sem corpo ainda (upd=%p flow=%p) try=%d\n",
                    (void *)a, (void *)b, g_fe_watch_tries);
        fflush(stderr);
        return;
    }
    g_fe_orig_upd = a; g_fe_orig_flow = b;
    module_watch(0x70502798u, lp_fe_upd);
    module_watch(0x70504f7au, lp_fe_flow);
    if (s8) { g_fe_orig_st8 = s8; module_watch(0x7050157du, lp_fe_st8); }
    if (ls) { g_fe_orig_lst = ls; module_watch(0x705045b6u, lp_fe_lst); }
    fprintf(stderr, "[flowev] watches instalados: upd=%p flow=%p st8=%p lst=%p (try=%d)\n",
            (void *)a, (void *)b, (void *)s8, (void *)ls, g_fe_watch_tries);
    fflush(stderr);
}
/* --- OPTDBG: o store que Backend::connect (0x4020d0..0x402255) le ---------- */
static const char *lp_opt_cstr(uint32_t p) {
    static char b[6][96]; static int k; char *o = b[k % 6]; unsigned i;
    k++; o[0] = 0;
    if (!p || !mem_is_committed(p)) return o;
    for (i = 0; i < 95 && mem_is_committed(p + i) && MR8(p + i); i++) o[i] = (char)MR8(p + i);
    o[i] = 0;
    return o;
}
static void lp_opt_dbg(CPU *c, const char *tag, int do_calls) {
    uint32_t s = nc_dw(0x115ca84u, 0);     /* Settings: float[] + bitmask 0x138 */
    uint32_t r = nc_dw(0x11df15cu, 0);     /* SettingsRepostitory (vt[0x40])    */
    int i;
    fprintf(stderr, "[opt] %s settings=%08x repo=%08x\n", tag, s, r);
    if (s && mem_is_committed(s)) {
        fprintf(stderr, "[opt]   setbits=%08x|%08x\n", nc_dw(s, 0x138u), nc_dw(s, 0x13cu));
        for (i = 0x43; i <= 0x4c; i++) {
            uint32_t m = (i < 32) ? nc_dw(s, 0x138u) : nc_dw(s, 0x13cu);
            int set = (i < 32) ? (int)((m >> i) & 1u) : (int)((m >> (i - 32)) & 1u);
            fprintf(stderr, "[opt]   id%02x set=%d f=%.3f w[%03x]=%08x\n", i, set,
                    (double)MRF32(s + 4u * (uint32_t)i), 4 * i, MR32(s + 4u * (uint32_t)i));
        }
        for (i = 0; i < 16; i++) {
            uint32_t w = MR32(s + 0x140u + 4u * (uint32_t)i);
            const char *str = "";
            if (w && mem_is_committed(w) && MR8(w) >= 0x20 && MR8(w) < 0x7f) str = lp_opt_cstr(w);
            fprintf(stderr, "[opt]   +%03x = %08x %s%s\n", 0x140 + 4 * i, w,
                    *str ? "\"" : "", *str ? str : "");
        }
    }
    if (do_calls && r && mem_is_committed(r + 0x38u)) {
        static const char *keys[] = { "soldierName", "eaAccountName", "eaAccountPassword",
                                      "logIntoSoldier", "autoLogin" };
        for (i = 0; i < 5; i++) {
            uint32_t sc = (c->esp - 0x400u) & ~0x0fu, a[1], got;
            bfh_str_build(sc, keys[i], (uint32_t)strlen(keys[i]));
            a[0] = sc;
            got = bfh_gcall(c, 0x00856cb8u, r + 0x38u, a, 1);
            fprintf(stderr, "[opt]   repo.get(\"%s\") -> %08x \"%s\"\n", keys[i], got,
                    lp_opt_cstr(got));
        }
    }
    fflush(stderr);
}
/* SOLDIERNAME=<nome>: resposta no read-point do repositorio (0x856cb8) ------
 * Backend::connect (0x4020d0/0x402137/0x4021ef) le as tres strings por
 *   [0x11df15c]->vt[0x40](key, section)  ->  jmp 0x856cb8(repo+0x38, key, def)
 * e 0x856cb8 e' chamada DIRETA (jmp, nao fntab), por isso build_f3d.sh
 * renomeia o simbolo e ESTE wrapper responde pelo nome.  Quando o repositorio
 * devolve vazio, servimos <nome>; assim o `enter` (0x4b3b1a) recebe o
 * soldierName pelo caminho natural (o corpo liftado nao muda). */
void sub_00856cb8_lifted(CPU *c);
static long g_opt_sget_n;
void sub_00856cb8(CPU *c) {
    uint32_t keyp = MR32(c->esp + 4u);
    char kbuf[64];
    snprintf(kbuf, sizeof kbuf, "%s", lp_opt_cstr(keyp));
    sub_00856cb8_lifted(c);
    { const char *nm = getenv("SOLDIERNAME");
      if (!(nm && *nm)) return;
      if (strcmp(kbuf, "soldierName") && strcmp(kbuf, "eaAccountName") &&
          strcmp(kbuf, "eaAccountPassword")) return;
      { uint32_t cur = c->eax;
        if (!cur || !mem_is_committed(cur) || !MR8(cur)) {
            static uint32_t buf;
            if (!buf) { buf = 0x0F040000u; mem_commit(buf, 128); }
            snprintf((char *)(g_mem + buf), 96, "%s", nm);
            c->eax = buf;
            if (g_opt_sget_n++ < 24) {
                fprintf(stderr, "[opt] SGET \"%s\" (repo devolveu vazio) -> \"%s\"\n", kbuf, nm);
                fflush(stderr);
            }
        } else if (g_opt_sget_n++ < 24) {
            fprintf(stderr, "[opt] SGET \"%s\" ja' tem \"%s\" (nao sobrescrevo)\n",
                    kbuf, lp_opt_cstr(cur));
            fflush(stderr);
        } } }
}
/* --- FLOWDRIVE=1 (SHIM ROTULADO) -----------------------------------------
 * Medido: o filme NUNCA chama os proprios nativos (updateAccountLoginFlow
 * 0x70502798 / getAccountLoginFlowState / getLoginState) nesta rodada -- o
 * estado do flow fica congelado em 2 mesmo com f168 ja' com o bit 2 (conta
 * logada).  Este knob chama o CORPO do estado do flow (0x70504f7a, o mesmo que
 * updateAccountLoginFlow chama com [0x7064a2cc]) uma vez por tick do
 * EABackend, so' enquanto state==2, para medir o resto da cascata
 * (2 -> 3 -> ... -> 100 e getSoldierCount/loginSoldier/NuLoginPersona).
 * Nao e' caminho natural: o natural e' o timer/EnterFrame do filme. */
static int g_fd_on = -1, g_fd_in;
static long g_fd_n;
void lp_flow_drive(CPU *c) {
    if (g_fd_on < 0) { const char *v = getenv("FLOWDRIVE"); g_fd_on = (v && *v && *v != '0') ? 1 : 0; }
    if (!g_fd_on || g_fd_in) return;
    { uint32_t p = nc_dw(0x7064a2ccu, 0);
      uint32_t st;
      if (!p || !mem_is_committed(p)) return;
      st = MR32(p);
      if (st < 2 || st >= 100) return;
      g_fd_in = 1; g_fd_n++;
      { uint32_t r = bfh_gcall(c, 0x0070504f7au, p, NULL, 0);
        uint32_t st2 = MR32(p);
        if (st2 != st || g_fd_n <= 10 || (g_fd_n % 200) == 0)
            fprintf(stderr, "[flowdrive] #%ld flow=0x%08x state %u -> %u err=%u ret=0x%08x\n",
                    g_fd_n, p, st, st2, MR32(p + 4u), r);
        fflush(stderr); }
      g_fd_in = 0; }
}
/* --- NOTIFY=1: o braco de notificacao do EABackend ------------------------
 * vt[0x58] 0x4b3dfd: se vt[0x54]()==0 -> return; se (f168&0x14)==0x14 -> return
 * SEM postar; senao f168|=8, cria listener (vt 0xd56454) e registra em
 * conn->vt[0x5c](listener); se o registro falha posta o codigo 1002 (0x3ea)
 * pelo handler 0x4b398b.  vt[0x3c] 0x4b480c liga o bit 2 (conta logada) e
 * posta (12,4) no bus; vt[0x5c] 0x4b4863 liga o bit 4 (soldado logado).
 * As tres sao chamadas DIRETO de dentro do shard 0x4b (call rel32 -> chamada C
 * depois do lift), entao dispatch_patch nao as ve: build_f3d.sh renomeia os
 * simbolos e ESTES wrappers ocupam o nome. */
static int g_nt_on = -1;
static int lp_nt_enabled(void) {
    if (g_nt_on < 0) { const char *v = getenv("NOTIFY"); g_nt_on = (v && *v && *v != '0') ? 1 : 0; }
    return g_nt_on;
}
void sub_004b3dfd_lifted(CPU *c);
void sub_004b480c_lifted(CPU *c);
void sub_004b4863_lifted(CPU *c);
static long g_nt_n58, g_nt_n3c, g_nt_n5c;
void sub_004b3dfd(CPU *c) {
    uint32_t eb = c->ecx, f168 = nc_dw(eb, 0x168u);
    g_nt_n58++;
    if (lp_nt_enabled() && (g_nt_n58 <= 30 || (g_nt_n58 % 200) == 0)) {
        fprintf(stderr, "[notify] vt[0x58] #%ld eb=0x%08x f168=0x%08x vt54=%d early=%d\n",
                g_nt_n58, eb, f168, (f168 & 4) ? 1 : 0, ((f168 & 0x14) == 0x14) ? 1 : 0);
        fflush(stderr);
    }
    sub_004b3dfd_lifted(c);
    if (lp_nt_enabled() && g_nt_n58 <= 30) {
        fprintf(stderr, "[notify]   -> f168=0x%08x\n", nc_dw(eb, 0x168u));
        fflush(stderr);
    }
}
void sub_004b480c(CPU *c) {
    uint32_t eb4 = c->ecx;
    g_nt_n3c++;
    if (lp_nt_enabled() && (g_nt_n3c <= 20 || (g_nt_n3c % 200) == 0)) {
        fprintf(stderr, "[notify] vt[0x3c] 0x4b480c #%ld eb+4=0x%08x f168(antes)=0x%08x\n",
                g_nt_n3c, eb4, nc_dw(eb4 - 4u, 0x168u));
        fflush(stderr);
    }
    sub_004b480c_lifted(c);
    if (lp_nt_enabled() && g_nt_n3c <= 20) {
        fprintf(stderr, "[notify]   -> f168=0x%08x\n", nc_dw(eb4 - 4u, 0x168u));
        fflush(stderr);
    }
}
void sub_004b4863(CPU *c) {
    uint32_t eb4 = c->ecx;
    g_nt_n5c++;
    if (lp_nt_enabled()) {
        fprintf(stderr, "[notify] vt[0x5c] 0x4b4863 #%ld eb+4=0x%08x f168(antes)=0x%08x\n",
                g_nt_n5c, eb4, nc_dw(eb4 - 4u, 0x168u));
        fflush(stderr);
    }
    sub_004b4863_lifted(c);
    if (lp_nt_enabled()) {
        fprintf(stderr, "[notify]   -> f168=0x%08x\n", nc_dw(eb4 - 4u, 0x168u));
        fflush(stderr);
    }
}
void lp_notify_init(void) {
    fprintf(stderr, "[notify] simbolos ocupados por wrapper: vt58=%d vt3c=%d vt5c=%d (NOTIFY=%d)\n",
            !!guest_fn_at_addr(0x004b3dfdu), !!guest_fn_at_addr(0x004b480cu),
            !!guest_fn_at_addr(0x004b4863u), lp_nt_enabled());
    fflush(stderr);
}
/* --- SLOGIN=<nome>: o login do SOLDADO pelo caminho do filme --------------
 * O filme expoe o nativo loginSoldier(name) (string 0x705f5f10); o host que
 * ele chama e' EABackend vt[0x2c] = 0x4b37ac, que monta DUAS strings vazias
 * (0xd5340a/0xd5340b) e chama vt[0x28] (enter 0x4b3b1a) com o TERCEIRO
 * argumento = o nome recebido.  Ou seja: o `a3` que faltava em 0x401f58 vem
 * do loginSoldier do filme, nao do cmdline.  Como o ActionScript do filme nao
 * roda os nativos nesta rodada (medido), este knob faz a MESMA chamada que o
 * filme faria -- uma vez, quando o flow chega a 100 -- com <nome>. */
static int g_sl_on = -1, g_sl_done;
static void lp_slogin(CPU *c, uint32_t eb) {
    if (g_sl_on < 0) { const char *v = getenv("SLOGIN"); g_sl_on = (v && *v && *v != '0') ? 1 : 0; }
    if (!g_sl_on || g_sl_done || !eb) return;
    { uint32_t p = nc_dw(0x7064a2ccu, 0);
      const char *nm = getenv("SLOGIN");
      uint32_t sc, a[1];
      if (!p || MR32(p) != 100) return;
      if (!nm || !*nm || !strcmp(nm, "1")) nm = getenv("CIGATE_NAME") ? getenv("CIGATE_NAME") : "POCHero";
      sc = (c->esp - 0x300u) & ~0x0fu;
      bfh_str_build(sc, nm, (uint32_t)strlen(nm));
      a[0] = sc;
      g_sl_done = 1;
      fprintf(stderr, "[slogin] flow=100: chamando EABackend vt[0x2c] 0x4b37ac(eb=0x%08x, "
                      "\"%s\") = loginSoldier do filme\n", eb, nm);
      fflush(stderr);
      { uint32_t r = bfh_gcall(c, 0x004b37acu, eb, a, 1);
        char s1[64], s2[64], s3[64];
        lp_dump_stdstr(eb + 0x188u, s1, sizeof s1);
        lp_dump_stdstr(eb + 0x1a4u, s2, sizeof s2);
        lp_dump_stdstr(eb + 0x1c0u, s3, sizeof s3);
        fprintf(stderr, "[slogin]  -> eax=0x%08x | state180=%u 17c=%u f168=0x%08x"
                        " | s188=\"%s\" s1a4=\"%s\" s1c0=\"%s\"\n",
                r, nc_dw(eb, 0x180u), (unsigned)MR8(eb + 0x17cu), nc_dw(eb, 0x168u),
                s1, s2, s3); }
      fflush(stderr); }
}
void lp_flowev_init(void) {
    const char *o = getenv("OPTDBG");
    const char *n = getenv("SOLDIERNAME");
    const char *fd = getenv("FLOWDRIVE");
    if (!lp_fe_enabled() && !(o && *o && *o != '0') && !(n && *n) &&
        !(fd && *fd && *fd != '0') && !getenv("SLOGIN")) return;
    if (!orig_gt_vt54) {
        orig_gt_vt54 = (void (*)(CPU*))guest_fn_at_addr(0x004b7a8cu);
        if (orig_gt_vt54) dispatch_patch(0x004b7a8cu, lp_gt_vt54);
    }
    if (n && *n)
        fprintf(stderr, "[opt] SOLDIERNAME=\"%s\": wrapper no simbolo sub_00856cb8 "
                        "(repo.get) ativo\n", n);
    fprintf(stderr, "[flowev] init: flowev=%d optdbg=%d vt54=%d sget=%d\n",
            lp_fe_enabled(), (o && *o && *o != '0') ? atoi(o) : 0,
            !!orig_gt_vt54, !!(n && *n));
    fflush(stderr);
}
static void lp_gt_vt54(CPU *c) {
    uint32_t self = c->ecx;
    g_gt_n_vt54++;
    if (lp_fe_enabled()) {
        lp_fe_note_caller(gt_ret(c));
        lp_fe_sample168(nc_dw(self, 0x168u));
        lp_fe_try_watch();
    }
    {
        uint32_t r = gt_ret(c);
        int show = (g_gt_n_vt54 <= 5) || ((g_gt_n_vt54 % 300) == 0) || (r >= 0x70000000u);
        if (show)
            fprintf(stderr, "[film] vt[0x54] 0x4b7a8c #%ld this=0x%08x f168=0x%08x ret=0x%08x\n",
                    g_gt_n_vt54, self, nc_dw(self, 0x168u), r);
        if (orig_gt_vt54) orig_gt_vt54(c);
        if (show)
            fprintf(stderr, "[film] vt[0x54]   -> %u\n", c->eax & 0xffu);
        { extern void lp_flow_drive(CPU *c); lp_flow_drive(c); }
        lp_slogin(c, self);
        return;
    }
}
/* (card t_6748e854) O driver do login-flow do filme e' 0x70502798
 * (updateAccountLoginFlow): recebe em ecx o objeto HOST do ActionScript, e
 * chama 0x70504f7a(flow=MR32(0x7064a2cc)).  module_watch troca o corpo liftado
 * (modulo swf) e imprime o host + a vtable, que e' o que o estado 2 consulta
 * (vt[0x54]) e nunca fica verdadeiro no nosso fluxo.  So' com FILMDBG=1. */
static mod_fn orig_fupdate;
static long g_n_fupdate;
static void lp_fupdate(CPU *c) {
    g_n_fupdate++;
    if (g_n_fupdate <= 8 || (g_n_fupdate % 500) == 0) {
        uint32_t this_ = c->ecx;
        uint32_t vt = (this_ && mem_is_committed(this_)) ? MR32(this_) : 0;
        fprintf(stderr, "[film] updateAccountLoginFlow #%ld this=0x%08x vt=0x%08x"
                        " s20=%08x s54=%08x s64=%08x s38=%08x s4c=%08x\n",
                g_n_fupdate, this_, vt, nc_dw(vt, 0x20u), nc_dw(vt, 0x54u),
                nc_dw(vt, 0x64u), nc_dw(vt, 0x38u), nc_dw(vt, 0x4cu));
        fflush(stderr);
    }
    if (orig_fupdate) orig_fupdate(c);
}
void lp_cigate_init(void) {
    const char *v = getenv("CIGATE");
    const char *f = getenv("CIGATE_FORCE");
    if (!(v && *v && *v != '0')) return;
    g_gt_force = (f && *f && *f != '0');
    orig_gt_enter = (void (*)(CPU*))guest_fn_at_addr(0x004b3b1au);
    orig_gt_ewrap = (void (*)(CPU*))guest_fn_at_addr(0x004b37acu);
    orig_gt_code  = (void (*)(CPU*))guest_fn_at_addr(0x004b398bu);
    orig_gt_sm    = (void (*)(CPU*))guest_fn_at_addr(0x004b43b6u);
    orig_gt_tick  = (void (*)(CPU*))guest_fn_at_addr(0x004b492fu);
    orig_gt_civ1  = (void (*)(CPU*))guest_fn_at_addr(0x0066f0e1u);
    orig_gt_civ2  = (void (*)(CPU*))guest_fn_at_addr(0x0066eec5u);
    { const char *e = getenv("FILMDBG");
      if (e && *e && *e != '0') {
          orig_fupdate = module_fn_at(0x70502798u);
          if (orig_fupdate) { module_watch(0x70502798u, lp_fupdate);
              fprintf(stderr, "[film] updateAccountLoginFlow hook installed (body=%p)\n", (void*)orig_fupdate); }
          else fprintf(stderr, "[film] updateAccountLoginFlow: no lifted body at 0x70502798\n");
      } }
    fprintf(stderr, "[gt] CIGATE armed (force=%d): enter=%d wrap=%d code=%d sm=%d tick=%d"
                    " v1=%d v2=%d\n", g_gt_force, !!orig_gt_enter, !!orig_gt_ewrap,
            !!orig_gt_code, !!orig_gt_sm, !!orig_gt_tick, !!orig_gt_civ1, !!orig_gt_civ2);
    if (orig_gt_enter) dispatch_patch(0x004b3b1au, lp_gt_enter);
    if (orig_gt_ewrap) dispatch_patch(0x004b37acu, lp_gt_ewrap);
    if (orig_gt_code)  dispatch_patch(0x004b398bu, lp_gt_code);
    if (orig_gt_sm)    dispatch_patch(0x004b43b6u, lp_gt_sm);
    if (orig_gt_tick)  dispatch_patch(0x004b492fu, lp_gt_tick);
    if (orig_gt_civ1)  dispatch_patch(0x0066f0e1u, lp_gt_civ1);
    if (orig_gt_civ2)  dispatch_patch(0x0066eec5u, lp_gt_civ2);
    orig_gt_vt54 = (void (*)(CPU*))guest_fn_at_addr(0x004b7a8cu);
    if (orig_gt_vt54) dispatch_patch(0x004b7a8cu, lp_gt_vt54);
    fprintf(stderr, "[gt] vt54 hook=%d\n", !!orig_gt_vt54);
    fflush(stderr);
}

/* --- t_55f6fb55 parte 2: o POST (5,20) e' 0x406a7a ---------------------------
 * 0x406a7a(this): if ([0x11df164]) [0x11df164]->vt[0x14](5,0x14,0,0.0f);
 *                 this->0x48 = 1
 * (args (tipo=5,id=0x14,0,float) medidos no disassembly do call-site 0x406a87).
 * Chamadores diretos: 0x40141d (dentro de 0x4012ca), 0x407aa8 (0x407823, atras
 * de Settings::isOn(0x1b)), 0x4e5830/0x4e5973 (dentro de 0x4e54d2), 0x731c4f
 * (0x731ba0) e o jmp 0x406c17.  this = [0x115ca84].
 * Este e' o evento que faz o EABackend receber (5,20); sem ele o handler
 * 0x4b4077 so' ve' (5,1)/(5,4)/(5,5) e o slot 23 nunca roda. */
static void (*orig_gt_post)(CPU*);      /* 0x406a7a */
static void (*orig_gt_c4012)(CPU*);     /* 0x4012ca */
static void (*orig_gt_c4078)(CPU*);     /* 0x407823 */
static void (*orig_gt_c4e54)(CPU*);     /* 0x4e54d2 */
static void (*orig_gt_c731b)(CPU*);     /* 0x731ba0 */
static void (*orig_gt_cfg)(CPU*);       /* 0x413665 Settings::isOn(idx) */
static long g_gt_n_post, g_gt_n_c1, g_gt_n_c2, g_gt_n_c3, g_gt_n_c4, g_gt_n_cfg;

static void lp_gt_post(CPU *c) {
    g_gt_n_post++;
    fprintf(stderr, "[gt] POST (5,20) 0x406a7a #%ld this=0x%08x [0x115ca84]=0x%08x"
                    " bus[0x11df164]=0x%08x ret=0x%08x\n",
            g_gt_n_post, c->ecx, nc_dw(0x115ca84u, 0), nc_dw(0x11df164u, 0), gt_ret(c));
    fflush(stderr);
    if (orig_gt_post) orig_gt_post(c);
}
static void lp_gt_c4012(CPU *c){ g_gt_n_c1++; if (g_gt_n_c1<=30) { fprintf(stderr,"[gt] caller 0x4012ca #%ld ret=0x%08x\n", g_gt_n_c1, gt_ret(c)); fflush(stderr);} if (orig_gt_c4012) orig_gt_c4012(c); }
static void lp_gt_c4078(CPU *c){ g_gt_n_c2++; if (g_gt_n_c2<=60) { fprintf(stderr,"[gt] caller 0x407823 #%ld arg=0x%08x ret=0x%08x\n", g_gt_n_c2, gt_arg(c,0), gt_ret(c)); fflush(stderr);} if (orig_gt_c4078) orig_gt_c4078(c); }
static void lp_gt_c4e54(CPU *c){ g_gt_n_c3++; if (g_gt_n_c3<=30) { fprintf(stderr,"[gt] caller 0x4e54d2 #%ld this=0x%08x arg=0x%08x ret=0x%08x\n", g_gt_n_c3, c->ecx, gt_arg(c,0), gt_ret(c)); fflush(stderr);} if (orig_gt_c4e54) orig_gt_c4e54(c); }
static void lp_gt_c731b(CPU *c){ g_gt_n_c4++; if (g_gt_n_c4<=30) { fprintf(stderr,"[gt] caller 0x731ba0 #%ld this=0x%08x ret=0x%08x\n", g_gt_n_c4, c->ecx, gt_ret(c)); fflush(stderr);} if (orig_gt_c731b) orig_gt_c731b(c); }
static void lp_gt_cfg(CPU *c) {
    static long shown; uint32_t idx = gt_arg(c, 0); uint32_t r;
    g_gt_n_cfg++;
    if (idx == 0x1bu || idx == 0x20u || idx == 0x1au) {
        if (orig_gt_cfg) orig_gt_cfg(c); else c->eax = 0;
        r = c->eax;
        if (shown++ < 40) { fprintf(stderr, "[gt] Settings::isOn(0x%x) -> %u (this=0x%08x ret=0x%08x) #%ld\n",
                idx, r & 0xffu, c->ecx, gt_ret(c), g_gt_n_cfg); fflush(stderr); }
        return;
    }
    if (orig_gt_cfg) orig_gt_cfg(c);
}
void lp_cigate2_init(void) {
    const char *v = getenv("CIGATE");
    if (!(v && *v && *v != '0')) return;
    orig_gt_post = (void (*)(CPU*))guest_fn_at_addr(0x00406a7au);
    orig_gt_c4012 = (void (*)(CPU*))guest_fn_at_addr(0x004012cau);
    orig_gt_c4078 = (void (*)(CPU*))guest_fn_at_addr(0x00407823u);
    orig_gt_c4e54 = (void (*)(CPU*))guest_fn_at_addr(0x004e54d2u);
    orig_gt_c731b = (void (*)(CPU*))guest_fn_at_addr(0x00731ba0u);
    orig_gt_cfg   = (void (*)(CPU*))guest_fn_at_addr(0x00413665u);
    fprintf(stderr, "[gt] CIGATE2 armed: post=%d c1=%d c2=%d c3=%d c4=%d cfg=%d\n",
            !!orig_gt_post, !!orig_gt_c4012, !!orig_gt_c4078, !!orig_gt_c4e54,
            !!orig_gt_c731b, !!orig_gt_cfg);
    if (orig_gt_post)  dispatch_patch(0x00406a7au, lp_gt_post);
    if (orig_gt_c4012) dispatch_patch(0x004012cau, lp_gt_c4012);
    if (orig_gt_c4078) dispatch_patch(0x00407823u, lp_gt_c4078);
    if (orig_gt_c4e54) dispatch_patch(0x004e54d2u, lp_gt_c4e54);
    if (orig_gt_c731b) dispatch_patch(0x00731ba0u, lp_gt_c731b);
    if (orig_gt_cfg)   dispatch_patch(0x00413665u, lp_gt_cfg);
    fflush(stderr);
}

/* --- t_55f6fb55 parte 3: CIPOST=1 (ATALHO ROTULADO) -------------------------
 * Posta no MESMO barramento o MESMO evento que o jogo posta em 0x406a7a:
 *   [0x11df164]->vt[0x14](tipo=5, id=0x14, 0, 0.0f)
 * e, se [0x115ca84] existir, usa o proprio 0x406a7a(this) do jogo.
 * Nao e' caminho natural (o chamador natural e' a UI/auto-login 0x407823,
 * que nao roda no fluxo FORCEJOIN), mas o handler do EABackend executa pelo
 * codigo do JOGO a partir daqui.  Mede ate onde a cadeia anda. */
static int g_gt_posted;
void lp_gt_maybe_post(CPU *c, uint32_t eb) {
    const char *v = getenv("CIPOST");
    uint32_t bus, bvt, pfn, args[4];
    if (g_gt_posted || !(v && *v && *v != '0')) return;
    if (!eb || nc_dw(eb, 0x180u) != 0) return;
    g_gt_posted = 1;
    bus = nc_dw(0x11df164u, 0);
    bvt = bus ? MR32(bus) : 0;
    pfn = (bvt && mem_is_committed(bvt + 0x14u)) ? MR32(bvt + 0x14u) : 0;
    fprintf(stderr, "[gt] CIPOST ** atalho **: bus=0x%08x vt=0x%08x post=0x%08x"
                    " | obj[0x115ca84]=0x%08x\n", bus, bvt, pfn, nc_dw(0x115ca84u, 0));
    fflush(stderr);
    if (nc_dw(0x115ca84u, 0)) {
        uint32_t r = bfh_gcall(c, 0x00406a7au, nc_dw(0x115ca84u, 0), NULL, 0);
        fprintf(stderr, "[gt] CIPOST via 0x406a7a -> eax=0x%08x\n", r);
    } else if (pfn && bus) {
        args[0] = 5; args[1] = 0x14u; args[2] = 0; args[3] = 0;
        { uint32_t r = bfh_gcall(c, pfn, bus, args, 4);
          fprintf(stderr, "[gt] CIPOST via bus->vt[0x14] -> eax=0x%08x\n", r); }
    } else {
        fprintf(stderr, "[gt] CIPOST: sem bus nem objeto -- evento NAO postado\n");
    }
    fflush(stderr);
    gt_state("CIPOST->", eb);
}

/* --- t_55f6fb55 parte 4: CIGATE_FORCE2=1 (ATALHO ROTULADO, segundo grau) ----
 * Depois que o estado de login esta fechado (bit2 de 0x168 = 0, 0x17c = 0),
 * executa o codigo do PROPRIO JOGO na ordem em que o login bem-sucedido o
 * faria: (1) EABackend vt(0xd5653c)+0x3c = 0x4b480c(this=eb+4) que liga o
 * bit2 de 0x168 ("conectado"); (2) EABackend vt+0x28 = 0x4b3b1a(eb,
 * "POCHero","","") que grava 0x188/0x1a4/0x1c0, poe 0x17c=1 e 0x180=1.
 * A partir dai' a maquina de estados 0x4b43b6 roda POR CODIGO DO JOGO e mede
 * se addClient/push acontecem.  E' atalho: o caminho natural depende do
 * login TCP 18270 completar. */
static int g_gt_f2;
void lp_gt_force2(CPU *c, uint32_t eb) {
    const char *v = getenv("CIGATE_FORCE2");
    uint32_t scratch, a[3];
    if (g_gt_f2 || !(v && *v && *v != '0')) return;
    if (!eb || nc_dw(eb, 0x180u) != 0) return;
    g_gt_f2 = 1;
    scratch = (c->esp - 0x700u) & ~0x0fu;
    { const char *nm = getenv("CIGATE_NAME"); size_t ln;
      if (!nm) nm = "POCHero";
      ln = strlen(nm);
      bfh_str_build(scratch, nm, (uint32_t)ln); }
    bfh_str_build(scratch + 0x80, "", 0);
    bfh_str_build(scratch + 0x100, "", 0);
    fprintf(stderr, "[gt] CIGATE_FORCE2 ** atalho **: 0x4b480c(eb+4) + vt[0x28](eb,\"POCHero\")\n");
    fflush(stderr);
    { uint32_t r = bfh_gcall(c, 0x004b480cu, eb + 4u, NULL, 0);
      fprintf(stderr, "[gt]   0x4b480c -> eax=0x%08x f168=0x%08x\n", r, nc_dw(eb, 0x168u)); }
    a[0] = scratch; a[1] = scratch + 0x80; a[2] = scratch + 0x100;
    { uint32_t r = bfh_gcall(c, 0x004b3b1au, eb, a, 3);
      fprintf(stderr, "[gt]   0x4b3b1a -> eax=0x%08x\n", r); }
    gt_state("FORCE2->", eb);
}

/* --- t_52fcc0f8 parte 1: NETPRB=1 ----------------------------------------
 * O transporte ProtoSSL desta 2a conexao le o socket por 0x8ac675 (recv de
 * 5 B = cabecalho de record TLS; com OVERLAPPED != 0 ele usa WSARecv).  Este
 * knob ocupa a funcao e loga objeto/socket/len/overlapped, o retorno e os
 * candidatos a caller na pilha, para medir QUEM faz as 3 tentativas e quem
 * fecha o socket ~0,9 s depois.  Mede; nao cria nada. */
static void (*orig_np_xread)(CPU*);    /* 0x8ac675 stream read (recv/WSARecv) */
static void (*orig_np_frame)(CPU*);    /* 0x8ab3e0 leitura de quadro 0x4f0 B */
static long g_np_n_read, g_np_n_frame;

static void np_stack(CPU *c, const char *tag) {
    char b[224]; int o = 0; b[0] = 0;
    for (int i = 0; i < 32 && o < 170; i++) {
        uint32_t a = c->esp + 4u * (uint32_t)i;
        if (!mem_is_committed(a)) break;
        uint32_t v = MR32(a);
        if (v >= 0x401000u && v < 0x00d1d9afu)
            o += snprintf(b + o, sizeof b - (size_t)o, " %08x", v);
    }
    fprintf(stderr, "[np] %s stack:%s\n", tag, b);
    fflush(stderr);
}
static void lp_np_xread(CPU *c) {
    /* args (stdcall/thiscall-por-ecx? a funcao le [ebp+8]): 0=obj 1=buf 2=len 3=? 4=OVERLAPPED 5=&n */
    uint32_t obj = gt_arg(c, 0), buf = gt_arg(c, 1), len = gt_arg(c, 2),
             ov = gt_arg(c, 4), pn = gt_arg(c, 5);
    uint32_t sock = (obj && mem_is_committed(obj + 0x18u)) ? MR32(obj + 0x18u) : 0;
    long n = ++g_np_n_read;
    if (n <= 40)
        fprintf(stderr, "[np] xread #%ld obj=0x%08x sock=0x%08x fdstate=%u len=%u ov=0x%08x pn=0x%08x ret=0x%08x\n",
                n, obj, sock, (obj && mem_is_committed(obj + 0xcu)) ? MR32(obj + 0xcu) : 0xffffffffu,
                len, ov, pn, gt_ret(c));
    if (n <= 12) np_stack(c, "xread");
    if (orig_np_xread) orig_np_xread(c);
    if (n <= 40) {
        int err = (mem_is_committed(0x11fc3a4u)) ? (int)MR32(0x11fc3a4u) : -1;
        fprintf(stderr, "[np] xread #%ld -> eax=0x%08x (err=%d)\n", n, (unsigned)c->eax, err);
        fflush(stderr);
    }
}
static void lp_np_frame(CPU *c) {
    long n = ++g_np_n_frame;
    if (n <= 20) {
        fprintf(stderr, "[np] frame #%ld obj=0x%08x buf=0x%08x len=%u ret=0x%08x\n",
                n, gt_arg(c, 0), gt_arg(c, 1), gt_arg(c, 2), gt_ret(c));
        if (n <= 6) np_stack(c, "frame");
        fflush(stderr);
    }
    if (orig_np_frame) orig_np_frame(c);
    if (n <= 20) { fprintf(stderr, "[np] frame #%ld -> eax=0x%08x\n", n, (unsigned)c->eax); fflush(stderr); }
}
void lp_netprb_init(void) {
    const char *v = getenv("NETPRB");
    if (!(v && *v && *v != '0')) return;
    orig_np_xread = (void (*)(CPU*))guest_fn_at_addr(0x008ac675u);
    orig_np_frame = (void (*)(CPU*))guest_fn_at_addr(0x008ab3e0u);
    fprintf(stderr, "[np] NETPRB armed: xread=%d frame=%d\n", !!orig_np_xread, !!orig_np_frame);
    if (orig_np_xread) dispatch_patch(0x008ac675u, lp_np_xread);
    if (orig_np_frame) dispatch_patch(0x008ab3e0u, lp_np_frame);
    fflush(stderr);
}

/* --- t_55f6fb55 parte 5: maquina de estados 0x4b43b6 via simbolo ------------
 * O tick 0x4b492f chama 0x4b43b6 por `call rel32` (0x4b49a0) -- depois do lift
 * isso e' uma chamada C direta e dispatch_patch NAO a ve.  build_f3d.sh
 * renomeia o corpo no shard e este wrapper ocupa o nome. */
void sub_004b43b6_lifted(CPU *c);
void sub_004b43b6(CPU *c) {
    static long n = 0; n++;
    { const char *v = getenv("CIGATE");
      if (v && *v && *v != '0') {
          uint32_t eb = c->ecx;
          uint32_t vt34 = (eb && mem_is_committed(eb)) ? MR32(MR32(eb) + 0x34u) : 0;
          uint32_t state = (vt34 && mem_is_committed(vt34 + 0x180u)) ? 0u : 0u;
          (void)state;
          if (n <= 40 || (n % 300) == 0)
              gt_state("SM 0x4b43b6", eb);
          fflush(stderr);
      } }
    sub_004b43b6_lifted(c);
    { const char *v = getenv("CIGATE");
      if (v && *v && *v != '0') {
          if (n <= 20) gt_state("SM->", c->ecx);
      } }
}

/* --- t_21e7315f: quem chama EABackend vt[0x28] no FLUXO REAL ------------------
 * Cadeia estatica medida no disassembly:
 *   0x4024d7 (init do front end)  -> 0x401091  = 0x402359  (login + pump)
 *   0x402359                      -> 0x40108c  = 0x401f58  (Backend::connect)
 *   0x401f58                      -> 0x4022f6  call *0x28(vt) = 0x4b3b1a (enter)
 * 0x401f58 le os Settings e chama vt[0x28] com 3 std::strings (0x10(%ebp)=conta,
 * 0x2c(%ebp)=senha, 0x48(%ebp)=soldado) e retorna:
 *   -1  offlineLogin ligado
 *   -3  modulo "Backend" nao esta no registro [0x11df160]->vt[0x48]
 *   -4  objeto achado mas vt[0x4c]()==0 && vt[0x10]()==0
 *   -2  AutoLogin sem a conta (0x6(%ebp)!=0 && 0x5c(%ebp)==0)
 * Os dois corpos sao chamados por call rel32 (o lift vira chamada C direta),
 * entao dispatch_patch nao os ve: o shard renomeia e estes wrappers medem.
 * Knob: LOGINDBG=1 (entrada/saida) | 2 (+ lookup "Backend" e vt[0x4c]/vt[0x10]).
 */
void sub_0040108c_lifted(CPU *c);   /* 0x40108c thunk -> 0x401f58 */
void sub_00401091_lifted(CPU *c);   /* 0x401091 thunk -> 0x402359 */
static long g_lg_n_conn, g_lg_n_login;
static int  g_lg_lvl = -1;

static uint32_t lg_mod_lookup(CPU *c, const char *name, uint32_t *out_fn) {
    uint32_t mgr = nc_dw(0x11df160u, 0);
    uint32_t vt  = mgr ? MR32(mgr) : 0;
    uint32_t fn  = (vt && mem_is_committed(vt + 0x48u)) ? MR32(vt + 0x48u) : 0;
    uint32_t s, r = 0;
    if (out_fn) *out_fn = fn;
    if (!mgr || !fn || !mem_is_committed(mgr)) return 0;
    s = (c->esp - 0x200u) & ~0x0fu;
    bfh_str_build(s, name, (uint32_t)strlen(name));
    { uint32_t a[1]; a[0] = s; r = bfh_gcall(c, fn, mgr, a, 1); }
    return r;
}
static void lg_dump(const char *tag, uint32_t obj) {
    char s1[80], s2[80], s3[80];
    lp_dump_stdstr(obj + 0x188u, s1, sizeof s1);
    lp_dump_stdstr(obj + 0x1a4u, s2, sizeof s2);
    lp_dump_stdstr(obj + 0x1c0u, s3, sizeof s3);
    fprintf(stderr, "[login] %s eb=0x%08x state180=%u n184=%u f168=0x%08x b17c=%u"
                    " s188=\"%s\" s1a4=\"%s\" s1c0=\"%s\"\n",
            tag, obj, nc_dw(obj, 0x180u), nc_dw(obj, 0x184u), nc_dw(obj, 0x168u),
            (unsigned)MR8(obj + 0x17cu), s1, s2, s3);
    fflush(stderr);
}
void sub_0040108c(CPU *c) {
    uint32_t self = c->ecx, eb = 0, mod = 0;
    g_lg_n_conn++;
    if (g_lg_lvl < 0) { const char *v = getenv("LOGINDBG"); g_lg_lvl = v ? atoi(v) : 0; }
    if (g_lg_lvl >= 1) {
        eb = nc_dw(0xb0u, 0) ? 0 : 0;   /* placeholder: EB vem de [0x115ca84] etc. */
        fprintf(stderr, "[login] CONNECT 0x401f58 #%ld this=0x%08x ret=0x%08x"
                        " logindbg=%d\n", g_lg_n_conn, self, gt_ret(c), g_lg_lvl);
        fflush(stderr);
    }
    /* LOGINDBG=2: notas medidas — o probe de Settings por bfh_gcall foi
     * REMOVIDO porque chamar vt[0x50] (0x8570dc, com FORCEJOIN patchado por
     * dispatch_patch) de dentro do wrapper derrubava o guest em 0x4023f2.
     * O gate foi medido por A/B de linha de comando (ver evidencia). */
    { const char *o = getenv("OPTDBG");
      if (o && *o && *o != '0') lp_opt_dbg(c, "CONNECT(pre)", atoi(o) >= 2); }
    if (g_lg_lvl >= 2) {
        uint32_t fn = 0;
        mod = lg_mod_lookup(c, "Backend", &fn);
        fprintf(stderr, "[login]   lookup(\"Backend\"): mgr=0x%08x vt48=0x%08x -> obj=0x%08x",
                nc_dw(0x11df160u, 0), fn, mod);
        if (mod && mem_is_committed(mod)) {
            uint32_t mv = MR32(mod);
            uint32_t f4c = (mv && mem_is_committed(mv + 0x4cu)) ? MR32(mv + 0x4cu) : 0;
            uint32_t f10 = (mv && mem_is_committed(mv + 0x10u)) ? MR32(mv + 0x10u) : 0;
            uint32_t a = 0, b = 0;
            if (f4c) a = bfh_gcall(c, f4c, mod, NULL, 0);
            if (f10) b = bfh_gcall(c, f10, mod, NULL, 0);
            fprintf(stderr, " vt=0x%08x vt[0x4c]=0x%08x->%u vt[0x10]=0x%08x->%u\n",
                    mv, f4c, a & 0xffu, f10, b & 0xffu);
        } else fprintf(stderr, "\n");
        fflush(stderr);
    }
    sub_0040108c_lifted(c);
    if (g_lg_lvl >= 1) {
        int32_t r = (int32_t)c->eax;
        gt_state("CONNECT->", self);
        fprintf(stderr, "[login] CONNECT-> eax=%d (0x%08x)  [%s]\n", r, c->eax,
                r == 0 ? "ok" : r == -1 ? "offlineLogin" : r == -2 ? "AutoLogin-sem-conta" :
                r == -3 ? "SEM modulo Backend" : r == -4 ? "objeto nao pronto" : "?");
        fflush(stderr);
    }
}
void sub_00401091(CPU *c) {
    g_lg_n_login++;
    if (g_lg_lvl < 0) { const char *v = getenv("LOGINDBG"); g_lg_lvl = v ? atoi(v) : 0; }
    if (g_lg_lvl >= 1 && g_lg_n_login <= 20) {
        fprintf(stderr, "[login] LOGIN 0x402359 #%ld this=0x%08x ret=0x%08x\n",
                g_lg_n_login, c->ecx, gt_ret(c));
        fflush(stderr);
    }
    sub_00401091_lifted(c);
    if (g_lg_lvl >= 1 && g_lg_n_login <= 20) {
        fprintf(stderr, "[login] LOGIN-> eax=0x%08x (%d)\n", c->eax, (int32_t)c->eax);
        fflush(stderr);
    }
}
void lp_logindbg_init(void) {
    const char *v = getenv("LOGINDBG");
    g_lg_lvl = v ? atoi(v) : 0;
    if (g_lg_lvl < 1) return;
    fprintf(stderr, "[login] LOGINDBG=%d armed: 0x401f58=%d 0x402359=%d\n", g_lg_lvl,
            guest_fn_at_addr(0x00401f58u) != NULL, guest_fn_at_addr(0x00402359u) != NULL);
    fflush(stderr);
}

/* --- t_21e7315f parte 2: WinMain (0x402744) e GameStartup (0x402626) --------
 * CRT 0x8ae31b faz `call 0x4010a5` = jmp 0x402744 = WinMain; ele aloca o
 * singleton [0x11df2c0] e chama 0x401041 = jmp 0x402626 = GameStartup(cmdline,
 * hInst, nShow, ...).  GameStartup faz strstr(cmdline,"+sessionId"); se nao
 * achar, abre o dialogo "the game client was not started properly" e RETORNA
 * 0x29a SEM chamar o login (0x402359) -> 0x401f58 -> vt[0x28].  Knob: LOGINDBG. */
void sub_004010a5_lifted(CPU *c);   /* 0x4010a5 thunk -> 0x402744 WinMain */
void sub_00401041_lifted(CPU *c);   /* 0x401041 thunk -> 0x402626 GameStartup */
static long g_lg_n_winmain, g_lg_n_startup;
static const char *lg_cstr(uint32_t p) {
    static char b[4][256]; static int k;
    char *o = b[k & 3]; k++;
    unsigned i = 0;
    o[0] = 0;
    if (!p || !mem_is_committed(p)) return o;
    for (; i < 255 && mem_is_committed(p + i) && MR8(p + i); i++)
        o[i] = (char)MR8(p + i);
    o[i] = 0;
    return o;
}
void sub_004010a5(CPU *c) {
    g_lg_n_winmain++;
    if (g_lg_lvl < 0) { const char *v = getenv("LOGINDBG"); g_lg_lvl = v ? atoi(v) : 0; }
    if (g_lg_lvl >= 1)
        { fprintf(stderr, "[login] WINMAIN 0x402744 #%ld hInst=0x%08x ret=0x%08x\n",
                  g_lg_n_winmain, MR32(c->esp + 4u), gt_ret(c)); fflush(stderr); }
    sub_004010a5_lifted(c);
    if (g_lg_lvl >= 1)
        { fprintf(stderr, "[login] WINMAIN-> eax=0x%08x (%d)\n", c->eax, (int32_t)c->eax);
          fflush(stderr); }
}
void sub_00401041(CPU *c) {
    g_lg_n_startup++;
    if (g_lg_lvl < 0) { const char *v = getenv("LOGINDBG"); g_lg_lvl = v ? atoi(v) : 0; }
    if (g_lg_lvl >= 1 && g_lg_n_startup <= 8)
        { fprintf(stderr, "[login] GAMESTARTUP 0x402626 #%ld cmdline=\"%s\" ret=0x%08x\n",
                  g_lg_n_startup, lg_cstr(MR32(c->esp + 4u)), gt_ret(c)); fflush(stderr); }
    sub_00401041_lifted(c);
    if (g_lg_lvl >= 1 && g_lg_n_startup <= 8)
        { fprintf(stderr, "[login] GAMESTARTUP-> eax=0x%08x (%d)%s\n", c->eax, (int32_t)c->eax,
                  (int32_t)c->eax == 0x29a ? "  <== DIALOGO \"not started properly\" (sem +sessionId)" : "");
          fflush(stderr); }
}

/* ============================================================================
 * card t_771745e0 -- HUDCNT: conta execucoes de um endereco SEM GTRACE.
 *
 * Por que: GTRACE travava 0x94cdfb e 0x50fdd4 (o corpo existe em sub_missing.c,
 * mas o log de entrada/saida com 45.057 chamadas/rodada congela o laco).
 * Este wrapper NAO loga por chamada: pega o ponteiro efetivo (fntab do lift ou
 * o patch de missing_install) e instala um contador que chama o original com a
 * mesma pilha/ecx -- nenhuma convencao thiscall e' reinterpretada aqui.
 *
 *   HUDCNT=0x94cdfb,0x50fdd4     ate' 8 enderecos
 *   HUDCNT_EVERY=N               heartbeat a cada N chamadas (default 2000)
 *   HUDCNT_ARGS=<hex>            this/args das 20 primeiras chamadas do endereco
 *   HUDCNT_FROM=<hex>            so' conta quando o retorno na pilha == FROM
 * ========================================================================= */
#define HC_MAX 8
static uint32_t hc_addr[HC_MAX];
static void (*hc_orig[HC_MAX])(CPU*);
static long hc_n[HC_MAX];
static int hc_cnt;
static long hc_every = 2000;
static uint32_t hc_args_addr;
static long hc_args_max = 20, hc_args_done;
static uint32_t hc_from;
extern unsigned long com_present_total(void);   /* com.c: g_present_no */

static void hc_report(const char *tag)
{
    for (int i = 0; i < hc_cnt; i++)
        fprintf(stderr, "[hudcnt] %s %08x n=%ld present=%lu\n",
                tag, hc_addr[i], hc_n[i], com_present_total());
    fflush(stderr);
}
static void hc_call(CPU *c, int k)
{
    uint32_t ret = (c->esp >= 0x04000000u && c->esp < 0x07000000u) ? MR32(c->esp) : 0;
    if (hc_from && ret != hc_from) { hc_orig[k](c); return; }
    long n = ++hc_n[k];
    if (hc_addr[k] == hc_args_addr && hc_args_done < hc_args_max) {
        hc_args_done++;
        fprintf(stderr, "[hudcnt] ENTER %08x #%ld ret=%08x ecx=0x%08x a0=%08x a1=%08x\n",
                hc_addr[k], n, ret, c->ecx, MR32(c->esp + 4u), MR32(c->esp + 8u));
        fflush(stderr);
    }
    if (n == 1 || (hc_every > 0 && (n % hc_every) == 0)) {
        fprintf(stderr, "[hudcnt] %08x n=%ld present=%lu\n", hc_addr[k], n, com_present_total());
        fflush(stderr);
    }
    hc_orig[k](c);
}
static void hc0(CPU *c){ hc_call(c, 0); }
static void hc1(CPU *c){ hc_call(c, 1); }
static void hc2(CPU *c){ hc_call(c, 2); }
static void hc3(CPU *c){ hc_call(c, 3); }
static void hc4(CPU *c){ hc_call(c, 4); }
static void hc5(CPU *c){ hc_call(c, 5); }
static void hc6(CPU *c){ hc_call(c, 6); }
static void hc7(CPU *c){ hc_call(c, 7); }
static void hc_atexit(void){ if (hc_cnt) hc_report("FIM"); }

/* Chamado de main.c DEPOIS de missing_install(): dispatch_patch aplica em
 * ordem e o ultimo vence, entao o contador fica por cima do corpo de missing. */
void pool_hudcnt_init(void)
{
    const char *e = getenv("HUDCNT");
    if (!e || !*e) return;
    while (*e && hc_cnt < HC_MAX) {
        uint32_t a = (uint32_t)strtoul(e, 0, 16);
        void (*f)(CPU*) = (void (*)(CPU*))guest_fn_at_addr(a);
        if (!a || !f)
            fprintf(stderr, "[hudcnt] %08x SEM CORPO no fntab nem nos patches\n", a);
        else {
            hc_addr[hc_cnt] = a; hc_orig[hc_cnt] = f; hc_cnt++;
            fprintf(stderr, "[hudcnt] armado %08x -> corpo %p\n", a, (void *)f);
        }
        e = strchr(e, ','); if (!e) break; e++;
    }
    { const char *v = getenv("HUDCNT_EVERY");  if (v && *v) hc_every = atol(v); }
    { const char *v = getenv("HUDCNT_ARGS");   if (v && *v) hc_args_addr = (uint32_t)strtoul(v, 0, 16); }
    { const char *v = getenv("HUDCNT_FROM");   if (v && *v) hc_from = (uint32_t)strtoul(v, 0, 16); }
    static void (*wraps[HC_MAX])(CPU*) = { hc0, hc1, hc2, hc3, hc4, hc5, hc6, hc7 };
    for (int i = 0; i < hc_cnt; i++) dispatch_patch(hc_addr[i], wraps[i]);
    atexit(hc_atexit);
    fflush(stderr);
}
