/* card t_0704cbc0 — quem devolve `ebp` fora da pilha no laco de recarga do
 * nivel pos-join.
 *
 * Medido (gdb no congelamento, presents=402 parado):
 *   CPU  eax=0 ecx=0xfffffffe edx=0 ebx=0 esp=0x05feec0c ebp=0x00000002
 *        esi=0x5651a890 edi=0x5651a894 eip=0x5672bd90(=3o script +0x780)
 *   host frame #0 sub_004ec35f  (std::_Tree iterator increment: anda em
 *        [ecx] / [eax+8] / [eax] comparando o byte _Isnil em +0x15)
 *   #1 sub_004e50c6  laco "para cada no' do mapa": chama sub_004e42e0(no') e
 *        depois sub_004ec35f(&it) com ecx = ebp-4
 *   #2 sub_004e5f71(Game,-1)   #3 sub_004e8f5f (Game::loadLevel)
 *
 * ecx = ebp-4 = 0xfffffffe: o endereco do iterador saiu do `ebp` do laco.  Com
 * o mapa vazio (MR32(0xfffffffe)==0 pelo pager) a descida vira
 * L_004ec375 <-> L_004ec373 para sempre (eax=edx=0) — e' o congelamento.
 *
 * Aqui se mede QUEM troca esse ebp: o wrapper em volta de sub_004e42e0 (o call
 * por elemento, DIRETO -> so' um rename da definicao + wrapper pega) e em
 * volta de sub_004e50c6.  EBPSITE=1 liga; custo zero desligado.
 */
#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"

void sub_004e42e0_lifted(CPU *);
void sub_004e50c6_lifted(CPU *);

int  mem_is_committed(uint32_t a);

static int ebpsite_on(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("EBPSITE"); v = (e && *e && *e != '0'); }
    return v;
}
static int ebpsite_max(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("EBPSITE_MAX"); v = e ? atoi(e) : 40; }
    return v;
}
static int in_stack(uint32_t v){
    return (v >= 0x03000000u && v < 0x09000000u) ||
           (v >= 0x58000000u && v < 0x80000000u);
}
static uint32_t g32(uint32_t a){ return mem_is_committed(a) ? MR32(a) : 0u; }

/* O mapa que o laco percorre: [esi+0xe8] e' o _Myhead do std::map (Game+0xe8).
 * Despeja a arvore (no', _Left/_Parent/_Right, os dois bytes de controle e o
 * _Myval em +0x10) para dizer o que existe ali depois do join. */
static void dump_tree(CPU *c, uint32_t base){
    uint32_t head = g32(base + 0xe8u);
    fprintf(stderr, "[ebpsite]   mapa [esi+0xe8]=[%08x+0xe8]=%08x  head=%08x  root=[head]=%08x\n",
            base, head, head, g32(head));
    uint32_t n = g32(head);
    for (int k = 0; k < 20 && n && mem_is_committed(n + 0x18u); k++){
        fprintf(stderr, "[ebpsite]     no #%d @%08x  L[+0]=%08x P[+4]=%08x R[+8]=%08x "
                        "b0c=%02x nil[+d]=%02x  val[+10]=%08x  +14=%08x +15=%02x +18=%08x\n",
                k, n, g32(n), g32(n + 4u), g32(n + 8u),
                (unsigned)MR8(n + 0xcu), (unsigned)MR8(n + 0xdu),
                g32(n + 0x10u), g32(n + 0x14u), (unsigned)MR8(n + 0x15u), g32(n + 0x18u));
        uint32_t nx = g32(n);
        if (nx == n || nx == head) break;
        n = nx;
    }
}

static void dump6(CPU *c, const char *what, uint32_t b0, uint32_t e0){
    fprintf(stderr, "[ebpsite] %s ebp %08x->%08x esp %08x->%08x (%+d) eax=%08x ecx=%08x edx=%08x"
                    " | ret=%08x arg0=%08x a1=%08x a2=%08x a3=%08x a4=%08x%s\n",
            what, b0, c->ebp, e0, c->esp, (int)c->esp - (int)e0,
            c->eax, c->ecx, c->edx,
            g32(e0), g32(e0 + 4u), g32(e0 + 8u), g32(e0 + 12u), g32(e0 + 16u), g32(e0 + 20u),
            in_stack(c->ebp) ? "" : "   <<< EBP FORA DA PILHA");
    fflush(stderr);
}

void sub_004e42e0(CPU *c){
    if (!ebpsite_on()){ sub_004e42e0_lifted(c); return; }
    { uint32_t b0 = c->ebp, e0 = c->esp;
      static int n = 0;
      sub_004e42e0_lifted(c);
      if (c->ebp != b0 && n++ < ebpsite_max()){
          dump6(c, "sub_004e42e0", b0, e0);
          { uint32_t base = c->esi;
            if (mem_is_committed(base + 0xe8u)) dump_tree(c, base); }
          fprintf(stderr, "[ebpsite]   pilha no retorno: ");
          for (int k = 0; k < 8; k++) fprintf(stderr, "+%02x=%08x ", 4 * k, g32(c->esp + 4u * (uint32_t)k));
          fprintf(stderr, "\n[ebpsite]   pilha da entrada: ");
          for (int k = 0; k < 8; k++) fprintf(stderr, "+%02x=%08x ", 4 * k, g32(e0 + 4u * (uint32_t)k));
          fprintf(stderr, "\n"); fflush(stderr); } }
}

void sub_004e50c6(CPU *c){
    if (!ebpsite_on()){ sub_004e50c6_lifted(c); return; }
    { uint32_t b0 = c->ebp, e0 = c->esp;
      static int n = 0, n50 = 0;
      /* A/B: toda entrada no laco de mapas, com o container e o head.  O
       * caminho que FUNCIONA (loadLevel pre-join, this=ServerGameLogic) e o que
       * trava (GameClient pos-join) aparecem lado a lado nesta tabela. */
      if (n50++ < 40){
          uint32_t th = c->ecx, head = g32(th + 0xe8u);
          fprintf(stderr, "[ebpsite] sub_004e50c6#%d this=%08x [this]=%08x vt=%08x [this+0xe8]=%08x head[%08x]=%08x ret=%08x\n",
                  n50, th, g32(th), g32(g32(th)), head, head, g32(head), g32(e0));
          fprintf(stderr, "[ebpsite]   containers do ctor sub_004f0ee5: [+0xd0]=%08x [+0x104]=%08x "
                          "[+0x144]=%08x  [+0x160]=%08x\n",
                  g32(th + 0xd0u), g32(th + 0x104u), g32(th + 0x144u), g32(th + 0x160u));
          fflush(stderr); }
      sub_004e50c6_lifted(c);
      if (c->ebp != b0 && n++ < ebpsite_max()) dump6(c, "sub_004e50c6", b0, e0); }
}
