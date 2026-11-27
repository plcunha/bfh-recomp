/* pool_meshwrap.c — probe para o mesh parser e o resolvedor de materiais do RendDX9.
 *
 * Knobs (todos OFF por padrao):
 *   MESHDBG=1  trace sub_70191b2d (mesh load): capture path+regs BEFORE call
 *   MATLDBG=1  trace sub_70212731 (renderable list iterate): entries, f64 results
 *   DDSDBG=1   trace getTexture calls: which filenames and whether they resolve
 *
 * build_f3d.sh renomeia os simbolos com objcopy.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* sub_70191b2d — mesh file loader (shard_0005, 374 insns, 28 blocks) */
/* ------------------------------------------------------------------ */
extern void sub_70191b2d_lifted(CPU *c);

void sub_70191b2d(CPU *c){
    static int on = -1;
    static long calls = 0;
    if (on < 0){ const char *e = getenv("MESHDBG"); on = (e && *e) ? atoi(e) : 0; }

    calls++;

    /* Capture state BEFORE calling lifted body */
    if (on > 0 && calls <= (long)on){
        uint32_t ecx = c->ecx;
        uint32_t esi = c->esi;
        uint32_t eip = c->eip;

        fprintf(stderr, "[mesh] calls=%ld ecx=0x%08x esi=0x%08x entry_eip=0x%08x\n",
                calls, ecx, esi, eip);
        fflush(stderr);
    }

    sub_70191b2d_lifted(c);
}

/* ------------------------------------------------------------------ */
/* sub_70191f41 — material/texture installer (shard_0006)             */
/* Called from sub_70191b2d in a loop for each sub-geoset.            */
/* ------------------------------------------------------------------ */
extern void sub_70191f41_lifted(CPU *c);

void sub_70191f41(CPU *c){
    static int on = -1;
    if (on < 0){ const char *e = getenv("DDSDBG"); on = (e && *e) ? 1 : 0; }

    uint32_t esi = c->esi;
    uint32_t ecx = c->ecx;

    sub_70191f41_lifted(c);

    if (on){
        static long fcalls = 0;
        if (fcalls++ < 20){
            fprintf(stderr, "[dds] sub_70191f41 calls=%ld esi=0x%08x ecx=0%08x ret=0x%08x\n",
                    fcalls-1, esi, ecx, c->eax);
            fflush(stderr);
        }
    }
}

/* ------------------------------------------------------------------ */
/* sub_70212731 — iterador da lista de renderaveis (shard_0002)       */
/* ------------------------------------------------------------------ */
extern void sub_70212731_lifted(CPU *c);

void sub_70212731(CPU *c){
    static int on = -1;
    if (on < 0){ const char *e = getenv("MATLDBG"); on = (e && *e) ? atoi(e) : 0; }

    uint32_t manager = c->ecx;
    uint32_t n_entries = 0;
    if (manager && mem_is_committed(manager + 0x20u))
        n_entries = MR32(manager + 0x20u);

    if (on > 0){
        uint32_t esp = c->esp;
        uint32_t a3 = (esp+4 <= 0x06000000u && mem_is_committed(esp+4u)) ? MR32(esp+4u) : 0;
        uint32_t a2 = (esp+8 <= 0x06000000u && mem_is_committed(esp+8u)) ? MR32(esp+8u) : 0;
        uint32_t cnt = (esp+12 <= 0x06000000u && mem_is_committed(esp+12u)) ? MR32(esp+12u) : 0;

        fprintf(stderr, "[matl] mgr=0x%08x n=%u a3=0x%08x a2=0x%08x cnt=0x%08x\n",
                manager, n_entries, a3, a2, cnt);
        fflush(stderr);
    }

    sub_70212731_lifted(c);
}

/* ------------------------------------------------------------------ */
/* sub_70005f83 — TextureManager::getTexture (shard_0008, the real one)*/
/* Teksto de R380: este e' o funil que o TEXDBG ja' cobre.           */
/* Mas vou embrulha-lo via objcopy para capturar TODOS os pedidos     */
/* com nome nao-vazio (os que sao carga de textura de verdade).       */
/* O wrapper de R380 esta atras de #ifdef BFH_GETTEXTURE_PROBE e nao  */
/* esta no link.                                                      */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/* sub_700d5da9 — Renderable/create/render-proxy ctor (shard_0010)     */
/* Called from sub_700d5e2f's caller. This creates a renderable        */
/* object that will later get material assignments.                    */
/* We instrument it to see if material/texture names are passed.       */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/* sub_700cc51f — lookup helper (shard_0002), called by sub_700cc8e4
 * which is called by sub_700d5e2f.  It finds renderable geometry
 * by RTTI/class id.  If the lookup returns NULL, no mesh loads.
 */