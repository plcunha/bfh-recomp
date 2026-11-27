# t_4bd294c1 — presents sobem a 401 e congelam: causa raiz medida e aberta

## Resultado (TER24, `/tmp/bfh-ter24`, rc=124 timeout limpo, sem SIGSEGV)

| métrica | TER17 (antes) | TER24 (agora) |
|---|---|---|
| presents | 401 congelado 190 s | **27.775** (≈90 presents/s de t=234 a t=556) |
| host faults | 539.000 (11 rips) | **399** (todos servidos pelo pager, 0 fatais) |
| SIGSEGV | 0 | 0 |
| census | só até present 400 | present 402/420/440/…/27820 |
| PNG | frame_0400 = 14b1f2c7… | + frame_0402/0404/0410/0420/0440 = c599bb3c… |

Linha do tempo dos presents: 351→384→401 (t=216-220), **parado 220–232 s**,
516 (t=234), 890 (238), 1.082 (240), 2.057 (250), 27.775 (556).

## Muro 1 — storm de faults (fechado)

`esp=0xfdee7ffc`, 539k faults: `_Tree::_Erase` recursando sobre uma árvore de
`_Myhead._Parent = 0` (mapa nunca construído). Cadeia host medida:

```
fj_hook_tick -> guest_call_this -> sub_00408d3b(_lifted) -> sub_00407b3a
 -> sub_004f29fb -> sub_00516bd4 -> sub_00504a0a -> sub_005114df
 -> sub_006584ce -> sub_006d90c5 -> sub_006d5eb4 (DTOR) -> sub_006d8a11
 -> sub_006d85f1 -> sub_006d7f3b (clear) -> sub_006d7951 (_Tree::_Erase)
```

Isto é: o dtor roda **dentro do hook do FORCEJOIN**, não no render. No Windows o
acesso a `[0+0x21]` é AV e o SEH do próprio dtor (ele tem `__SEH_prolog`) assume;
no harness o pager de demanda fabrica a página 0 e a recursão nunca termina.

Fix: `pool_treewrap.c` ganhou o wrapper de `sub_006d8000` (2ª `_Tree::_Erase`,
`_Isnil` em `+0x19`) ao lado do `sub_006d7951`; ambos tratam `node==0` como
árvore vazia e cortam ciclo em `TREE_CAP`. Definições renomeadas para
`*_lifted` em `gen/all2/shard_0054.c` e `gen/all2/shard_0010.c`.

## Muro 2 — laço de clear da RendDX9 (aberto por guarda)

Depois do erase, o guest para de corromper pilha e gira com `eip=0x70038333`,
`esp=0x05fee8bc` constantes. gdb no pid vivo (`bt 40`):

```
fj_hook_tick -> guest_call_this -> sub_00408d3b -> sub_00407b3a
 -> sub_004f29fb -> sub_00516bd4 -> sub_008689bd -> sub_0086875c
 -> sub_70007be9 -> sub_700bcb57 (L_700bc0d9) -> sub_700076ad (find)
 -> sub_70002194 (_Rb_tree_increment) -> sub_701e74d7 (tail call global)
 -> msvcp90 (strstr/strcmp de nome decorado) / fileio
```

Sonda `CLRSPIN=1` no bloco `L_700bc0d9` (gen/rdx/shard_0009.c):

```
[clrspin] it=1..12 node=0x45b44960 val28=0x7bcf7bae key16=0xffffffff end=0x105ae400
[clrspin] CAP 200001 iteracoes: node=0x45b44960 -- sai do laco de clear
```

O **mesmo nó** 200.001 vezes: o clear de cache da RendDX9 não desliga o nó (o
ponteiro de valor, `0x7bcf7bae`, não está comprometido no guest) e o iterador
nunca avança. `find` foi chamado **6.000.000×** em 200 s com `key=0`.

Cortando no `CLRCAP=200000`, o join retorna, o frame volta e presents disparam
(401 → 27.775). Knobs: `CLRSPIN=1 CLRCAP=<n>` (default: desligado).

## Orçamento de faults do render puro (critério 2 do card)

Janela 218–224 s do TER17 (351→401 presents, 50 frames): **2 host faults**;
0 entre 220–228 s; depois 25.000 faults em 2 s (o spin). Render ≈ 0,04
fault/frame — o teto "5000" herdado foi calibrado em menu (376–390) e não
descreve uma rodada com 66.037 tris.

## Instrumentos deixados na árvore

* `pool_treewrap.c` — wrappers de `sub_006d7951` e `sub_006d8000` (`TREE1`,
  `TREE_CAP`, logs `[tree]`/`[tree2]` com Floyd no caminho `[node+8]`).
* `gen/rdx/shard_0010.c` — sonda `RDXSPIN`/`RDXCAP` em `sub_700076ad`
  (entrada/sentinela/nós + contagem de chamadas a cada 65536).
* `gen/rdx/shard_0003.c` — sonda `INCSPIN`/`INCSPIN_CAP` em `sub_70002194`.
* `gen/rdx/shard_0009.c` — sonda `CLRSPIN`/`CLRCAP` no laço de clear.
* `R_TER21.sh` … `R_TER24.sh` (knobs dentro do arquivo — **nunca** passe o
  caminho do binário na linha de comando do shell: o `pkill -9 -f "$BIN"` do
  script mata o shell chamador; aconteceu 3×).
* Backups `.t4bd294c1_bak` ao lado de cada fonte tocada.
