/* pool_render_probe.c — card t_4f2e7683: quem ESCREVE a view/projecao que o
 * renderer entrega ao mundo.
 *
 * Fechado no card t_e006e96e: o mundo NAO usa IDirect3DDevice9::SetTransform
 * (o unico chamador e' hfe::geom::LoadingScreen, 0 instancias no heap). O mundo
 * usa parametro de efeito: hfe::geom::Terrain le [Renderer+0xf8]->vt[+0x6c]
 * (view) e ->vt[+0x68] (projecao), multiplica (0x1020e3d5) e entrega por
 * SetMatrix (0x10003521).
 *
 * ESTE card: o objeto instalado em [Renderer+0xf8] e' uma hfe::dx9rend::RenderView
 * (vt 0x1035c304). As matrizes NAO sao buffers escritos: sao derivadas sob
 * demanda dos campos do RenderView, com flags "sujo" em +0x420/+0x424:
 *
 *   vt+0x68 = 0x100c11df  gera +0x7c  (matriz A; corpo 0x1020e9dc, a partir de
 *                                     +0x3c/+0x4c/+0x5c/+0x6c)
 *   vt+0x6c = 0x100c1431  0x100c12f0 gera +0x13c (matriz B, a partir de +0x18
 *                                     modo, +0x24..+0x38) e devolve &+0x13c
 *   vt+0x84 = 0x100c123b  multiplica as duas em +0xfc (o MESMO 0x1020e3d5 que o
 *                                     Terrain usa) — prova a semantica view*proj
 *
 * Os SETTERS (gravam os campos e marcam +0x424=0xf, +0x428/+0x429=1):
 *   vt+0x1c = 0x100c0fe3 -> +0x24     vt+0x30 = 0x100c10d2 -> +0x28
 *   vt+0x38 = 0x100c10f8 -> +0x2c     vt+0x40 = 0x100c111e -> +0x30
 *   vt+0x48 = 0x100c1144 -> +0x18     vt+0x50 = 0x100c116f -> +0x34
 *   vt+0x58 = 0x100c11a5 -> +0x38     vt+0x60 = 0x100c1406 -> +0x3c (vetor de
 *     base/eixo; copia 12 B por 0x10006546 e marca +0x420=3 = as duas matrizes)
 *
 * Este probe arma watches de ENTRADA nesses corpos (module_watch, module.c) e
 * conta, por funcao, quantas vezes o JOGO as chama por rodada; nos getters
 * despeja as 16 floats da matriz devolvida em eax e os campos do this; nos
 * setters despeja os campos do this. RPROBE=1 arma. Sem a env nada muda.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "module.h"

#define RDX 0x60000000u          /* RendDX9 liftado em 0x70000000; VA+RDX */

static int g_rp_on = -1;
static void rp_cfg(void){ if (g_rp_on < 0){ const char *v = getenv("RPROBE"); g_rp_on = (v && *v && *v != '0'); } }

typedef struct { const char *name; uint32_t va; mod_fn orig; long n; uint32_t last_ret;
                 uint32_t last_this;
                 int dump;       /* 1 = campos do this, 2 = 16 floats de eax */
                 int dumps; } rp_watch;
static rp_watch g_w[16];
static int g_wn;

static float f32at(uint32_t a){
    uint32_t u = MR32(a); float f; memcpy(&f, &u, 4); return f;
}

static void rp_dump_this(uint32_t t){
    if (!t || !mem_is_committed(t + 0x74u)) return;
    fprintf(stderr, "[rp]   this=0x%08x vt=0x%08x mode[+18]=%08x fov[+24]=%.3f zn[+28]=%.3f zf[+2c]=%.3f"
                    " +30=%.3f +34=%.3f +38=%.3f\n",
            t, MR32(t), MR32(t+0x18u), f32at(t+0x24u), f32at(t+0x28u), f32at(t+0x2cu),
            f32at(t+0x30u), f32at(t+0x34u), f32at(t+0x38u));
    fprintf(stderr, "[rp]   basis +3c=(%.3f %.3f %.3f) +4c=(%.3f %.3f %.3f) +5c=(%.3f %.3f %.3f)"
                    " +6c=(%.3f %.3f %.3f) flags[+420]=%08x [+424]=%08x\n",
            f32at(t+0x3cu), f32at(t+0x40u), f32at(t+0x44u),
            f32at(t+0x4cu), f32at(t+0x50u), f32at(t+0x54u),
            f32at(t+0x5cu), f32at(t+0x60u), f32at(t+0x64u),
            f32at(t+0x6cu), f32at(t+0x70u), f32at(t+0x74u),
            MR32(t+0x420u), MR32(t+0x424u));
}

static void rp_dump_mat(const char *tag, uint32_t m){
    if (!m || !mem_is_committed(m + 0x3cu)) return;
    fprintf(stderr, "[rp]   %s *%08x:", tag, m);
    for (int i = 0; i < 16; i++) fprintf(stderr, " %+.4f", f32at(m + (uint32_t)i * 4u));
    fprintf(stderr, "\n");
}

static void rp_hit(rp_watch *w, CPU *c){
    uint32_t sp = c->esp;
    uint32_t ret = mem_is_committed(sp) ? MR32(sp) : 0u;
    uint32_t a1  = mem_is_committed(sp + 4u) ? MR32(sp + 4u) : 0u;
    w->n++; w->last_ret = ret; w->last_this = c->ecx;
    int talk = (w->n <= 4) || ((w->n % 500) == 0);
    if (talk)
        fprintf(stderr, "[rp] %-24s #%ld ret=0x%08x this=0x%08x a1=0x%08x\n",
                w->name, w->n, ret, c->ecx, a1);
    if (talk && w->dump == 1 && w->dumps < 3){ rp_dump_this(c->ecx); w->dumps++; }
}

#define RP_WRAP(idx) \
    static void rp_f##idx(CPU *c){ \
        rp_watch *_w = &g_w[idx]; rp_hit(_w, c); \
        _w->orig(c); \
        if (_w->dump == 2 && _w->dumps < 4){ \
            rp_dump_mat(_w->name, c->eax); \
            rp_dump_this(_w->last_this); \
            _w->dumps++; } }

RP_WRAP(0) RP_WRAP(1) RP_WRAP(2) RP_WRAP(3) RP_WRAP(4) RP_WRAP(5) RP_WRAP(6) RP_WRAP(7)
RP_WRAP(8) RP_WRAP(9) RP_WRAP(10) RP_WRAP(11) RP_WRAP(12) RP_WRAP(13) RP_WRAP(14) RP_WRAP(15)

static const mod_fn g_rp_fn[16] = { rp_f0, rp_f1, rp_f2, rp_f3, rp_f4, rp_f5, rp_f6, rp_f7,
                                    rp_f8, rp_f9, rp_f10, rp_f11, rp_f12, rp_f13, rp_f14, rp_f15 };

static void rp_add(const char *name, uint32_t va, int dump){
    if (g_wn >= 16) return;
    mod_fn orig = module_fn_at(va);
    if (!orig){ fprintf(stderr, "[rp] %s 0x%08x: sem corpo liftado\n", name, va); return; }
    g_w[g_wn].name = name; g_w[g_wn].va = va; g_w[g_wn].orig = orig; g_w[g_wn].n = 0;
    g_w[g_wn].dump = dump; g_w[g_wn].dumps = 0;
    module_watch(va, g_rp_fn[g_wn]);
    fprintf(stderr, "[rp] armed %-24s guest=0x%08x body=%p\n", name, va, (void *)(uintptr_t)orig);
    g_wn++;
}

void pool_render_probe_report(void){
    if (!g_wn) return;
    fprintf(stderr, "[rp] ==== contagem por rodada ====\n");
    for (int i = 0; i < g_wn; i++)
        fprintf(stderr, "[rp] %-24s calls=%ld last_ret=0x%08x last_this=0x%08x\n",
                g_w[i].name, g_w[i].n, g_w[i].last_ret, g_w[i].last_this);
    fflush(stderr);
}

void pool_render_probe_init(void){
    if (g_rp_on < 0) rp_cfg();
    if (!g_rp_on){ fprintf(stderr, "[rp] RPROBE off\n"); return; }
    atexit(pool_render_probe_report);
    fprintf(stderr, "[rp] RPROBE on: RenderView setters/getters (card t_4f2e7683)\n");
    /* --- o par que o Terrain usa (e o produto das duas) --- */
    rp_add("RV vt+0x68 proj",      RDX + 0x100c11dfu, 2);
    rp_add("RV vt+0x6c view",      RDX + 0x100c1431u, 2);
    rp_add("RV vt+0x84 view*proj", RDX + 0x100c123bu, 2);
    /* --- os SETTERS dos campos de view/projecao (vt 0x1035c304) --- */
    rp_add("RV vt+0x60 set +0x3c", RDX + 0x100c1406u, 1);   /* vetor de base   */
    rp_add("RV vt+0x1c set +0x24", RDX + 0x100c0fe3u, 1);
    rp_add("RV vt+0x30 set +0x28", RDX + 0x100c10d2u, 1);
    rp_add("RV vt+0x38 set +0x2c", RDX + 0x100c10f8u, 1);
    rp_add("RV vt+0x40 set +0x30", RDX + 0x100c111eu, 1);
    rp_add("RV vt+0x48 set +0x18", RDX + 0x100c1144u, 1);
    rp_add("RV vt+0x50 set +0x34", RDX + 0x100c116fu, 1);
    rp_add("RV vt+0x58 set +0x38", RDX + 0x100c11a5u, 1);
    /* --- o instalador no renderer (card anterior: 2x por frame) --- */
    rp_add("Renderer vt+0x50 set", RDX + 0x1000342cu, 1);
    rp_add("Renderer vt+0x58 set", RDX + 0x1000b7c1u, 1);
    /* --- controle: o unico SetTransform do produto (0 instancias) --- */
    rp_add("LoadingScreen::render", RDX + 0x1020a501u, 0);
    /* --- tarefa 2: o caminho de CRIACAO do Terrain (mede se algum elo roda) ---
     * "dice.hfe.geom.Terrain" e' registrado pelo metodo vt+0x10 do GeomModule
     * (0x10100d3a) com a factory 0x100ca6a0 (aloca 0x778 B + ctor 0x10123f4d).
     * Se a factory tiver 0 chamadas na rodada, a cadeia para ANTES do primeiro
     * elo: nada de mundo chega a ser instanciado. */
    rp_add("TerrainFactory 100ca6a0", RDX + 0x100ca6a0u, 0);
    rp_add("GeomModule::reg 10100d3a", RDX + 0x10100d3au, 0);
    fflush(stderr);
}
