# t_533e3a12 — quem POPULA a lista de draw entries do viewport do RendDX9

Continuação de `t_3d412960`. Ferramenta nova: `/tmp/bfh-tk1`, `/tmp/bfh-tk2`,
`/tmp/bfh-vp1` (build `DPOBJ=/tmp/dpobj_dpjt RDXOBJ=/tmp/rdxobj_t533`,
cópia de `/tmp/rdxobj_t3d41` = `/tmp/rdxobj` + `sub_70120737` renomeado para o
TRH + `sub_70125f2e` e `sub_70192b63` renomeados neste card).
Receitas: `R_TK1.sh` (view finita), `R_TK2.sh` (view NaN), `R_TK3.sh`
(NaN + hook do ctor do viewport + mprot no campo `last` do vetor).

## 1. Instrumento TK — o tick de render lido na ENTRADA

`sub_70125f2e` (RendDX9, shard_0014) é o tick que **percorre** a lista de draw
entries. O único caller é `0x701269ec`, dentro de `sub_701269c0` (shard_0000) —
`call` direto intra-DLL, invisível para `module_watch`. Renomeei a definição no
shard_0014 (`objcopy --redefine-sym sub_70125f2e=sub_70125f2e_lifted`) e
`pool_camwrite_probe.c` ocupa o símbolo (knob `TK`).

O dump é feito **antes de qualquer iteração** e só lê os campos que o próprio
tick lê 5 instruções depois (`[scene+0x34c]`, e `cont=+0x38` com
`first/last/cap` em `+4/+8/+0xc`) — não toca em `R` de lixo nem em `cont_ok()`,
que foi o que quebrou as rodadas com `RDXAT` no card pai.

```
sub_701269c0 (scene render)          <- 0x701269ec
  sub_70120a39 (setup de viewport/frustum do frame)
  sub_70125f2e (TICK: culling por renderable + submit)   <- TK
```

## 2. Medida: a lista está VAZIA com a view finita e CHEIA com a NaN

| rodada | view | present | `scene` | `[scene+0x34c]` (viewport) | `cont` | first / last / cap | **n** |
|---|---|---|---|---|---|---|---|
| TK1 | finita (`PLMTX=20`, `CAMREAL=1 CAMRV=0x105ad690`, `CAMZFAR=4000 CAMFOV=55`) | 780 | `2d6227c0` | `2d6419a0` | `2d6419d8` | `59439710` / `59439710` / `59439c00` | **0** |
| TK1 | idem | 900 | `2d6227c0` | `2d6419a0` | `2d6419d8` | idem | **0** |
| TK2 | NaN (`PLMTX=99`, resto igual) | 780 | `2d64d400` | `2d666c50` | `2d666c88` | `5942a8e0` / `5942ace0` / `5942add0` | **256** |
| TK2 | idem | 900 | `2d64d400` | `2d666c50` | `2d666c88` | idem | **256** |

Censo no mesmo present 900:

```
TK1  draws=9   rt=6  tris=5635   scene=6304/17737248
TK2  draws=69  rt=66 tris=66051  scene=46804/137270692
```

As entradas (TK2, 16 primeiras de 256 impressas; as 256 são idênticas em
estrutura):

```
E[i] = 2da89fd8 + i*0x114   -> E[0] = R = 2d689840   (vt 7038e66c)
R+0x74..0x80 (bbox) = NaN NaN NaN NaN      R+4 = 2d64d400 (= o `scene`)
E[+0xf8] = 2
```

⇒ **a diferença entre 8/9 draws e 66/69 draws está na POPULAÇÃO dessa lista, não
no laço de células nem no walker**: com a view finita o vetor do viewport tem
**zero** entradas na entrada do tick; com a NaN tem **256**. O `cap` é o mesmo
(316 entradas) nos dois casos: o buffer foi reservado, mas só na NaN alguém
empurrou elementos.

## 3. A lista NÃO é reconstruída por frame

* `first/last` são **idênticos** na entrada do tick em present 780 e em 900, nos
  dois estados.
* `TKW` armou `mprot_arm` em `cont+8` (campo `last`) no present 800 (TK1) e 860
  (TK2): **nenhuma escrita** foi reportada até o fim das rodadas.

⇒ a lista é montada **uma vez, no build da cena** (não por frame). Isso também
explica por que o `RDXAT` do card pai podia medir `n=16` em uns frames e nada em
outros: o número é o do build, não do frame.

## 4. Correção do card pai: `0x7c0ead` na cadeia do DBT é lixo de pilha

A cadeia `DIP <- walker <- 0x7019451d <- 0x007c0ead (EXE) <- tick` tem um
retorno **stale**. Desmontado do `bfheroes.exe`:

```
007c0ea8  e8 8c f4 ff ff      call 0x7c0339     <-- 0x7c0ead é o retorno disto
007c0ead  8b 04 86            mov  eax,[esi+eax*4]
```

e `sub_007c0339` é **leaf** (`ret 8`, 14 instruções) — o índice linear
`((x + w/2) * w) + (y + w/2)` de uma grade. Quem o chama é `sub_007c0d96`
(bilinear sobre a grade, campos `+0x14` = dim, `+0x18` = array, `+0x1c` =
passo), que por sua vez é chamado pelo wrapper `sub_007ddcd3` = **consulta de
altura em (x,z)**. Ou seja: `0x7c0ead` é o retorno de uma consulta de altura
feita antes no frame, que ficou na pilha — o `DBT` só valida "os bytes anteriores
são `call`", e um retorno antigo satisfaz isso. Não é o passe de coleta.

## 5. Estrutura do container (lida no lift)

* `[scene+0x34c]` = **objeto de viewport**, criado no init de cena
  (`sub_70121e06`, shard_0008 → `sub_701e74b1` + `sub_70192b63`) e guardado em
  `scene+0x34c`.
* `sub_70192b63` (ctor do viewport) zera o vetor em `+0x3c/+0x40/+0x44` (=
  `cont+4/+8/+0xc`), grava `+0x4=0x32`, `+0x1c=0x64`, e as bordas em
  `+0x24/+0x28/+0x2c/+0x30` (é o retângulo/fov do viewport).
* `cont = viewport+0x38` é então um `std::vector<draw-entry*>`: `first/last/cap`
  em `+4/+8/+0xc`. Os elementos são ponteiros para objetos de **0x114 bytes**
  (stride medido `2da89fd8, 2da8a0ec, ...`), com `E[0]=R` (renderable),
  `E[+0xf8]=índice`.
* O tick, no frame, só **percorre** `cont`: pré-passe por renderable
  (`sub_701be3b2`, teste de bounds de tela) e depois o walker
  `sub_701bf22d` por entrada.

## 6. Próximo passo (o que este card ataca com VP/mprot)

`VP=1` (hook do ctor `sub_70192b63` por rename) arma `mprot_arm(viewport+0x40)`
assim que o viewport nasce, antes do build do nível; com `MPROT_HARD=1` cada
escrita nessa página re-arma e o handler imprime
`mprot: WRITE TO TARGET guest 0x... guest function=sub_XXXX` — o **nome da
função liftada que empurra a entrada**. Rodada: `R_TK3.sh` (view NaN =
256 entradas). Resultado na seção 7.

## 7. Resultado da rodada com mprot (parcial) e o que fica medido

Duas rodadas do instrumento `VP` caíram na instabilidade de carga já documentada
(congela em `0x70041cb3` entre present 720 e 740, **antes** do build do mundo):

| rodada | view | VP | MPROT_HARD | resultado |
|---|---|---|---|---|
| TK3 | NaN | 1 | 1 | viewport `2d632110` criado (present ~660), `mprot` armado em `2d632150`; **554.000 host faults** na página (o viewport é reescrito todo frame) e a rodada morreu no load |
| TK4 | finita | 1 | 0 | viewport `2d757940` criado (present ~720), `mprot` armado em `2d757980`; a rodada **congelou no load** (último censo 720) |

⇒ `MPROT_HARD=1` **não serve** aqui: a página do viewport é quente (matrizes/bordas
reescritas por frame), então cada frame gera faults e a rodada não chega ao mundo.
Forma correta para a próxima rodada: `mprot_arm` **one-shot** em `viewport+0x40`
(exatamente o campo `last`), armado no ctor, **sem** `MPROT_HARD`, e **repetir a
rodada até o mundo subir** (a carga falha ~3/7).

## 8. O que fica estabelecido (para o card seguinte)

1. **A lista de draw entries que decide os draws do mundo é
   `cont = [[scene+0x34c]] + 0x38`** (viewport do RendDX9), e ela está
   **vazia (n=0) com a view finita** (`PLMTX=20`, `CAMREAL=1 CAMRV=0x105ad690`)
   e **cheia (n=256) com a view NaN** (`PLMTX=99`) — medido na entrada do tick
   (`sub_70125f2e`), antes de qualquer iteração, nos presents 780 **e** 900.
   Censo no mesmo present: `draws=9 rt=6 tris=5635` (finita) x
   `draws=69 rt=66 tris=66051` (NaN).
2. **A lista não é reconstruída por frame**: `first/last` são idênticos em 780 e
   900 nos dois estados, e `mprot` em `cont+8` no present 800/860 não viu
   **nenhuma** escrita. A população (ou a poda) acontece **no build da cena**.
3. **O buffer do vetor já existe nas duas rodadas** — `cap - first = 0x4F0`
   = 1264 bytes = **316 ponteiros** (TK1 e TK2). Ou seja, na rodada finita o
   vetor foi dimensionado (reserve/crescimento) e está **vazio**: ou nunca
   recebeu push, ou recebeu e foi truncado (`last = first`) no build. Separar as
   duas exige o one-shot no `last` no momento do ctor (seção 7).
4. **Estrutura do container**: `[scene+0x34c]` = objeto de viewport, criado por
   `sub_70121e06` (init de cena) → `sub_701e74b1` + `sub_70192b63` (ctor, que
   zera `+0x3c/+0x40/+0x44` = `first/last/cap` do vetor). Entradas são objetos de
   **0x114 bytes**, com `E[0] = R` (renderable), `E[+4] = scene`,
   `E[+0xf8] = índice`; no caso NaN, as 256 entradas apontam para **um único** R
   (`2d689840`, `vt=7038e66c`) com bbox `[R+0x74..0x80]` = **NaN**.
5. **Correção do card pai**: o frame `0x007c0ead` da cadeia do `DBT` é um retorno
   **stale** — `call 0x7c0339` em `0x7c0ea8`, e `sub_007c0339` é leaf (índice
   linear de grade); quem o chama é `sub_007c0d96` (bilinear sobre a grade), por
   sua vez chamado por `sub_007ddcd3` = **consulta de altura em (x,z)**. Não é o
   passe de coleta. A cadeia realmente válida dentro da DLL segue sendo
   `DIP <- walker sub_701bf22d <- sub_70194109 <- ... <- tick sub_70125f2e
   <- sub_701269c0`.
6. **Gate do card NÃO foi atingido** (`[camreal] ok=1` + `draws=66` no mesmo
   present). O caminho para o gate passa por fazer o build da cena empurrar as
   entradas com a view do jogo válida — ou seja, pela população da lista.

## 9. Instrumentos entregues

* `TK` — `pool_camwrite_probe.c` (wrapper de `sub_70125f2e` por rename;
  `TKAT`, `TK_CAP`, `TKN`, `TKW`/`TKW2` para armar `mprot` em `cont+8/+4`).
* `VP` — wrapper de `sub_70192b63` (ctor do viewport) que arma
  `mprot_arm(viewport+0x40)`; `VP_CAP`.
* Renames no `build_f3d.sh`: `sub_70125f2e` (shard_0014) e `sub_70192b63`
  (shard_0003), ambos chamados de outro shard.
* Binários: `/tmp/bfh-tk1`/`/tmp/bfh-tk2` (TK), `/tmp/bfh-vp1` (TK+VP).

## 10. Varredura de presents com a view finita (TK6)

`R_TK6.sh` (mesma receita do TK1, `TKAT=740,760,780,800,820,860,900`, `TKN=2`):
o tick **não é chamado** em 740/760 (o wrapper só aparece a partir do mundo de
pé) e, de 780 a 900, a lista está **vazia em TODOS os presents**:

```
[tk] in present=780  scene=2d69c2a0  [+34c]=2d6b5af0  cont=2d6b5b28
     first==last=594c6600  cap=594c6af0   n=0
[tk] in present=800/820/860/900  ... idem (first==last, n=0)
censo 1480/1500: draws=9 rt=6 tris=5635
```

`cap - first = 0x4F0 = 1264 bytes = 316 ponteiros` — o MESMO valor das outras
três rodadas (TK1 `0x59439c00-0x59439710`, TK2 `0x5942add0-0x5942a8e0`, TK6
`0x594c6af0-0x594c6600`). Ou seja: o vetor foi dimensionado do mesmo jeito nos
dois estados (o caminho de build roda nos dois); com a view finita ele termina
**vazio**. Isso deixa duas possibilidades, e a próxima rodada tem de separá-las:

* (a) o build **nunca empurra** (o passe de coleta sai antes, com a view
  inválida); ou
* (b) o build **empurra e trunca** (`last = first`) — 316 é exatamente a
  capacidade que o crescimento do `std::vector` do MSVC atinge depois de 212
  pushes (1,2,3,4,6,9,13,19,28,42,63,94,141,211,316), o que sugere que houve
  pushes nesta mesma rodada.

`mprot` na página do viewport **não serve** para separar (a): (i) com
`MPROT_HARD=1` a página é quente e a rodada morre no load (554k faults, TK3);
(ii) one-shot armado no ctor (TK4/TK5) a rodada **congela no load** em ~680–720
nas duas tentativas — o instrumento em si atrapalha a carga. Alternativa para o
próximo card: hook por rename de um candidato (ex.: o push do vetor visível
`sub_701290b3`/pre-passe `sub_701be3b2`) ou dump do CONTEÚDO do buffer
`first..cap` no tick (se as 316 posições ainda tiverem ponteiros de R, houve
push+truncamento).
