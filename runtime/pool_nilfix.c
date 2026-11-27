/* pool_nilfix.c -- (card t_60081e67) NILFIX=1: byte "nil" para filho NULL.
 *
 * MEDIDO (rodada RDE, /tmp/bfh-walk8, FORCEJOIN=1 FJAT=400 FJSRV=350):
 * depois do fix do walk de render objects o load congela em 0x70041cb3,
 * dentro de sub_70004f93 (gen/rdx/shard_0013.c: L_70041c99..L_70041cc2),
 * que e' uma descida de std::map<std::string,...>:
 *
 *   70041c99  eax=[ecx+4] ; esi=[eax+4] ; edi=eax
 *   70041ca5  push [esp+0xc] ; push esi+0xc ; call [0x7046bca0]  (??$?M DU)
 *   70041cb3  pop ecx ; pop ecx ; test al,al
 *             al -> esi=[esi+8] ; senao { edi=esi ; esi=[esi] }
 *   70041cc2  cmp BYTE [esi+0x39],0 ; je 0x70041ca5
 *
 * A prova de que `esi` chega a ZERO e' do proprio HLE do MSVCP no log da
 * rodada:
 *
 *   [msvcp] ??$?M left operand 0x0000000c is not a string (size=0 res=0)
 *   [msvcp] ??$?M bad-left call site: ret=0x70041cb3 b=0x05feeab4
 *
 * `a` e' o arg empurrado por ULTIMO (`esi+0xc`), logo a=0x0c => esi=0.
 * (mais adiante na mesma rodada: a=0x00073077 => esi=0x0007306b, o mesmo
 * elemento lixo que o walk do RendDX9 viu.)
 *
 * Com esi=0 o teste le o endereco 0x39: o pager de demanda commita a pagina
 * zero (1 host fault) e o byte e' 0 -> "nao e' nil" -> `esi=[esi]` = 0 ->
 * laco infinito SILENCIOSO (nenhum fault depois do primeiro).  E' o
 * "nunca acha o no-sentinela" do card t_7dd7c259.
 *
 * NILFIX=1 escreve 1 no byte 0x39 da pagina zero, de modo que um filho NULL
 * seja tratado como o sentinela que o codigo do jogo espera (MSVC _Isnil).
 * E' SHIM DE MEDICAO: faz o laco sair e mostra se o load RETOMA; nao
 * responde por que o filho e' NULL (arvore construida com links zerados ou
 * mapa errado no chamador).
 *
 * Knobs:
 *   NILFIX=1     byte 0x39 da pagina zero = 1 (OFF por padrao)
 *   NILDBG=1     imprime o valor antigo do byte
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "cpu.h"

void pool_nilfix_init(void){
    const char *e = getenv("NILFIX");
    if (!e || !*e || e[0] == '0') return;
    mem_commit(0u, 0x1000u);          /* a pagina zero (NULL) precisa existir */
    int dbg = (getenv("NILDBG") && getenv("NILDBG")[0] != '0');
    uint8_t old = g_mem[0x39];
    g_mem[0x39] = 1;
    fprintf(stderr, "[nilfix] BYTE [0x39] = 1 (era 0x%02x): filho NULL conta como _Isnil\n", old);
    if (dbg){
        uint32_t root = 0;
        (void)root;
        fprintf(stderr, "[nilfix] dbg: pagina 0 committed, [0]=%08x [4]=%08x [0x39]=%02x\n",
                *(uint32_t *)(g_mem + 0), *(uint32_t *)(g_mem + 4), g_mem[0x39]);
    }
    fflush(stderr);
}
