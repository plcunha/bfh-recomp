/* pool_treewrap.c -- card t_4bd294c1.
 *
 * O congelamento em presents=401 e' sub_006d7951: a recursao de
 * std::_Tree::_Erase (MSVC: no = {left +0x00, parent +0x04, right +0x08,
 * value ..., color +0x20, _Isnil +0x21}) chamada de sub_006d7f3b (clear) com a
 * arvore CICLICA: o laco recursivo desce [node+8] e o [node+0] sem nunca ver
 * _Isnil, consumindo a pilha do guest ate esp=0xfdee7ffc e transformando cada
 * PUSH num host fault servido pelo pager (539k faults, 11 rips).
 *
 * Medicao (TREE1=1):
 *   [tree] ENTRADA this=... arg=... isnil=... e os primeiros nos do caminho
 *   [tree] #d ...                  um nivel por linha (primeiros 40)
 *   [tree] CICLO ...               Floyd tortoise/hare no caminho [node+8]
 *   [tree] CAP depth=...           o nivel em que o teto foi atingido
 *
 * TREE_CAP=<n> (default 4096) corta a recursao: o wrapper emula o epilogo do
 * corpo (`ret 4` -> pop eip + esp += 4) e devolve o controle ao chamador sem
 * estourar a pilha.  Os nos abaixo do corte vazam, mas o frame fecha -- e' o
 * teste que separa "arvore ciclica" de "render quebrado".
 *
 * O corpo liftado continua em shard_0054.o, renomeado para
 * sub_006d7951_lifted (build_f3d.sh).  A chamada recursiva DENTRO do corpo e'
 * um call C direto para sub_006d7951, portanto passa por este wrapper.
 */
#include "cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <execinfo.h>

void sub_006d7951_lifted(CPU *restrict c);

static int tw_on(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("TREE1"); v = (e && *e && *e != '0'); }
    return v;
}
static int tw_cap(void){
    static int v = -1;
    if (v < 0){ const char *e = getenv("TREE_CAP"); v = e && *e ? atoi(e) : 4096; if (v <= 0) v = 4096; }
    return v;
}
static __thread int tw_depth;
static int tw_shown;
static long tw_entries, tw_cuts, tw_zero;

/* Le [node+off] so' se o endereco estiver comprometido (o pager do harness
 * serviria o fault, mas aqui nao queremos gerar fault nenhum). */
static uint32_t rd(uint32_t node, uint32_t off){
    if (!node || !mem_is_committed(node + off)) return 0xffffffffu;
    return MR32(node + off);
}
static unsigned rb(uint32_t node, uint32_t off){
    if (!node || !mem_is_committed(node + off)) return 0xffu;
    return MR8(node + off);
}

static void dump_node(const char *tag, int d, uint32_t n){
    fprintf(stderr, "[tree] %s #%d node=0x%08x isnil=%02x left=0x%08x parent=0x%08x right=0x%08x\n",
            tag, d, n, rb(n, 0x21), rd(n, 0x00), rd(n, 0x04), rd(n, 0x08));
}

/* Floyd no caminho [node+8]; devolve o comprimento do ciclo (0 = sem ciclo). */
static int cycle_len(uint32_t start, uint32_t *meet){
    uint32_t slow = start, fast = start;
    for (long i = 0; i < 4000000l; i++){
        slow = rd(slow, 0x08);
        fast = rd(fast, 0x08); fast = rd(fast, 0x08);
        if (slow == 0xffffffffu || fast == 0xffffffffu) return 0;
        if (slow == fast){
            long n = 1; uint32_t p = rd(slow, 0x08);
            while (p != slow && n < 4000000l){ p = rd(p, 0x08); n++; }
            if (meet) *meet = slow;
            return (int)n;
        }
    }
    return -1;   /* nao converge dentro do teto: caminho muito longo ou sem no */
}

void sub_006d7951(CPU *restrict c){
    if (!tw_on()){ sub_006d7951_lifted(c); return; }

    uint32_t arg = MR32(c->esp + 0x4u);   /* [esp]=ret, [esp+4]=argumento */
    uint32_t ths = c->ecx;

    /* (card t_4bd294c1) MEDIDO no TER19: a recursao que estoura a pilha desce
     * com node=0x00000000 -- `_Tree::_Erase(_Myhead._Parent)` de um mapa cujo
     * _Myhead foi ZERADO (ctor nunca rodou nesse objeto).  `MR8(0x21)` via
     * pager devolve 0 -> "nao e' o sentinela" -> desce [0+8]=0 para sempre.
     * No Windows esse acesso a pagina 0 seria um access violation imediato;
     * no harness o pager de demanda FABRICA a pagina 0 e transforma o AV em
     * laco infinito (esp descendo ate dar a volta, 539k faults).
     * Semantica correta de arvore vazia: node==0 -> nada a apagar. */
    if (arg == 0u){
        static long z;
        tw_zero++;
        (void)z;
        if (tw_zero <= 6){
            fprintf(stderr, "[tree] NODE0 this=0x%08x ret=0x%08x depth=%d esp=0x%08x -- "
                            "_Myhead._Parent NULL (mapa zerado): tratado como vazio, sem recursao\n",
                    ths, MR32(c->esp), tw_depth, c->esp);
            { void *bt[24]; int nb = backtrace(bt, 24);
              backtrace_symbols_fd(bt, nb, 2); }
            fflush(stderr);
        }
        { uint32_t t; POP32(t); c->esp += 4u; return; }   /* epilogo: ret 4 */
    }

    if (tw_depth == 0){
        tw_entries++;
        if (tw_entries <= 32){
            fprintf(stderr, "[tree] ENTRADA #%ld this=0x%08x arg=0x%08x ret=0x%08x "
                            "isnil=%02x left=0x%08x parent=0x%08x right=0x%08x\n",
                    tw_entries, ths, arg, MR32(c->esp), rb(arg,0x21),
                    rd(arg,0x00), rd(arg,0x04), rd(arg,0x08));
            { uint32_t m = 0; int n = cycle_len(arg, &m);
              fprintf(stderr, "[tree] caminho [node+8] a partir de 0x%08x: ciclo=%d meet=0x%08x\n",
                      arg, n, m); }
            dump_node("hop", 0, arg);
            { uint32_t n = arg;
              for (int i = 1; i <= 20 && n != 0xffffffffu; i++){
                  n = rd(n, 0x08);
                  if (n == 0xffffffffu) break;
                  dump_node("hop", i, n);
              } }
            { void *bt[32]; int nb = backtrace(bt, 32);
              fprintf(stderr, "[tree] host backtrace da entrada:\n");
              backtrace_symbols_fd(bt, nb, 2); }
            fflush(stderr);
        }
    } else if (tw_depth < 40 && tw_shown < 80){
        tw_shown++;
        dump_node("niv", tw_depth, arg);
        fflush(stderr);
    }

    if (tw_depth >= tw_cap()){
        tw_cuts++;
        if (tw_cuts <= 8){
            fprintf(stderr, "[tree] CAP depth=%d this=0x%08x arg=0x%08x cuts=%ld "
                            "esp=0x%08x -- corta a recursao (arvore ciclica)\n",
                    tw_depth, ths, arg, tw_cuts, c->esp);
            dump_node("cap", tw_depth, arg);
            fflush(stderr);
        }
        { uint32_t t; POP32(t); c->esp += 4u; return; }   /* epilogo: ret 4 */
    }

    tw_depth++;
    sub_006d7951_lifted(c);
    tw_depth--;
}

/* ---- 2a arvore: sub_006d8000 (_Tree::_Erase com _Isnil em +0x19) --------
 * Medido no TER20 (card t_4bd294c1): com o NODE0 de sub_006d7951 tratado, o
 * storm NAO some -- ele muda de funcao.  O host backtrace do fault mostra 20
 * quadros identicos de sub_006d8000+0x238: outra recursao de erase, com o
 * teste de sentinela em +0x19 (layout de no de 0x20 bytes, outra classe de
 * mapa).  A entrada medida e' a MESMA situacao: mapa zerado (o dtor
 * sub_006d5eb4 destroi membros +0x48/+0x54/+0x3c de um objeto que nunca foi
 * construido: _Myhead._Parent = 0).
 * Mesmo contrato do wrapper acima: node==0 => vazio (o pager fabricaria a
 * pagina 0 e [0+0x19] leria 0 = "nao e' sentinela" => recursao infinita);
 * ciclo => corta no TREE_CAP.  Knob: TREE1=1 (o mesmo).
 */
void sub_006d8000_lifted(CPU *restrict c);
static __thread int tw2_depth;
static int tw2_shown;
static long tw2_entries, tw2_cuts, tw2_zero;

static void dump_node2(const char *tag, int d, uint32_t n){
    fprintf(stderr, "[tree2] %s #%d node=0x%08x isnil=%02x left=0x%08x parent=0x%08x right=0x%08x\n",
            tag, d, n, rb(n, 0x19), rd(n, 0x00), rd(n, 0x04), rd(n, 0x08));
}

void sub_006d8000(CPU *restrict c){
    if (!tw_on()){ sub_006d8000_lifted(c); return; }

    uint32_t arg = MR32(c->esp + 0x4u);
    uint32_t ths = c->ecx;

    if (arg == 0u){
        tw2_zero++;
        if (tw2_zero <= 6){
            fprintf(stderr, "[tree2] NODE0 this=0x%08x ret=0x%08x depth=%d esp=0x%08x -- "
                            "_Myhead._Parent NULL (mapa zerado): tratado como vazio\n",
                    ths, MR32(c->esp), tw2_depth, c->esp);
            { void *bt[24]; int nb = backtrace(bt, 24);
              backtrace_symbols_fd(bt, nb, 2); }
            fflush(stderr);
        }
        { uint32_t t; POP32(t); c->esp += 4u; return; }   /* ret 4 */
    }

    if (tw2_depth == 0){
        tw2_entries++;
        if (tw2_entries <= 16){
            fprintf(stderr, "[tree2] ENTRADA #%ld this=0x%08x arg=0x%08x ret=0x%08x "
                            "isnil=%02x left=0x%08x parent=0x%08x right=0x%08x\n",
                    tw2_entries, ths, arg, MR32(c->esp), rb(arg,0x19),
                    rd(arg,0x00), rd(arg,0x04), rd(arg,0x08));
            { uint32_t m = 0; int n = cycle_len(arg, &m);
              fprintf(stderr, "[tree2] caminho [node+8] a partir de 0x%08x: ciclo=%d meet=0x%08x\n",
                      arg, n, m); }
            { uint32_t n = arg;
              for (int i = 0; i <= 8 && n != 0xffffffffu; i++){ dump_node2("hop", i, n); n = rd(n, 0x08); } }
            { void *bt[32]; int nb = backtrace(bt, 32);
              fprintf(stderr, "[tree2] host backtrace da entrada:\n");
              backtrace_symbols_fd(bt, nb, 2); }
            fflush(stderr);
        }
    } else if (tw2_depth < 12 && tw2_shown < 24){
        tw2_shown++;
        dump_node2("niv", tw2_depth, arg);
        fflush(stderr);
    }

    if (tw2_depth >= tw_cap()){
        tw2_cuts++;
        if (tw2_cuts <= 8){
            fprintf(stderr, "[tree2] CAP depth=%d this=0x%08x arg=0x%08x cuts=%ld esp=0x%08x"
                            " -- corta a recursao\n", tw2_depth, ths, arg, tw2_cuts, c->esp);
            dump_node2("cap", tw2_depth, arg);
            fflush(stderr);
        }
        { uint32_t t; POP32(t); c->esp += 4u; return; }
    }

    tw2_depth++;
    sub_006d8000_lifted(c);
    tw2_depth--;
}
