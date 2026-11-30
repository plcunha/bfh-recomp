# t_3d412960 — o caminho VIVO do submit do terreno (evidência, em andamento)

Continuação de `t_a6db9058`. Ferramenta: `bfh-pc77`/`bfh-pc79`/`bfh-pc81`
(`DPOBJ=/tmp/dpobj_dpjt`, `RDXOBJ=/tmp/rdxobj_t3d41` — cópia privada do `/tmp/rdxobj`
com `sub_70120737` renomeado). Receitas `R_PC75..PC82.sh`.

## 0. O que foi refutado (medido, não inferido)

### 0.1 O laço de células `FUN_10120737` NÃO é o caminho vivo do submit do terreno

O card anterior armou `module_watch` em `0x10120737` e nunca disparou. A causa foi
medida: o **único caller** é `0x1005165f`, dentro de `FUN_10051465`, um `call` DIRETO
rel32. O lift transforma call direto em chamada C, então `module_fn_at`/`module_watch`
**não** o interceptam (mesmo mecanismo já documentado em `build_f3d.sh` para
`sub_0082bfa5`, `sub_0040a615`, etc.).

Instrumento novo **TRH** (rename de símbolo + wrapper, o único caminho que pega call
direto): o build faz
`objcopy --redefine-sym sub_70120737=sub_70120737_lifted` no shard que o define
(`shard_0000.o` de `/tmp/rdxobj`), e `pool_camwrite_probe.c` fornece `sub_70120737`.
Como o caller está em **outro** shard (`shard_0001.o`), a referência `U sub_70120737`
passa a resolver para o wrapper — chamada direta e fntab.

Medido (`R_PC77` = view finita; `R_PC78` = view NaN, 69 draws/66k tris):

| | PC77 (view finita, 8 draws) | PC78 (view NaN, 69 draws) |
|---|---|---|
| laço chamado | sim (todo frame) | sim (todo frame) |
| terreno `this` | `2adfabd0` | `2d6a5700` |
| grade `+0x40` / `+0x38` | 4 colunas / 128 | 4 / 128 |
| **células submetidas `+0x3a8`** | **0** | **0** |
| células `+0x34`/`+0x38` vs now/t0 | 959+45 < 30721 (passa) | 1004..1124+? (passa) |
| 8 cantos do `arg` | degenerados: (700,500,700)×4 + (673,018 479,642 673,018)×4 | **NaN** |

⇒ **o laço roda nos dois modos e submete ZERO células nos dois**. Ele não pode ser a
origem dos 64 draws do terreno, e o `+0x3a8` (único sítio que o escreve:
`andl $0` em `0x101209cb`, `incl` em `0x10120a1a`) é a prova direta.

O `arg` (8 cantos em `arg+0x60`) vem de `[0x1046798c]->vt[0x64](out)`; com a câmera
sintética ele sai **com fov 0** (4 cantos no olho e 4 a 42,8 unidades), isto é, um
frustum de abertura zero. O `FUN_10120737` converte os cantos em faixa de células
(x/z), faz clamp em `[-cols/2,+cols/2]` e itera `for (i = min; i < max; i++)` —
faixa degenerada ⇒ zero iterações. Coerente com `+0x3a8 = 0`.

## 1. O caminho vivo (medido com cadeia VALIDADA)

`DBT` (novo, em `com.c`): no draw COM, percorre a cadeia EBP e a pilha, mas só aceita
um candidato a endereço de retorno se os bytes imediatamente anteriores forem um
`call` (`E8 rel32`, `FF15`, `FF50..FF57`, `FF90`, `FFD0..FFD7`). O `GUESTBT` antigo
aceitava qualquer palavra em faixa de código — foi por isso que a cadeia do card
anterior (0x7bffd6 = consulta de altura) saiu errada.

Cadeia dos draws de terreno (`stride=24`, `decl=0x30014480`, nv 4095/2049), presente
em `R_PC79` (view NaN, present 720):

```
DIP            0x7001e3e9
 <- 0x701bf7a1   (sub_701bf22d, o walker de renderáveis)
 <- 0x701bf2e5   (sub_701bf22d)
 <- 0x7019451d   (sub_70194109)
 <- 0x007c0ead   (EXE, chama 0x7c0339)
 <- 0x701262bb   (sub_70125f2e, tick de render por frame)
 <- 0x701269ec   (sub_701269c0, wrapper de cena -> chama 0x10120a39 e 0x10125f2e)
```

O walker (`sub_701bf22d`, já documentado em `pool_rdxwrap.c`) percorre a **lista de
draw entries** do renderable: `container = [ [R+4] + 0x34c ] + 0x38`, com
`first/last/cap` em `+4/+8/+0xc` e `n = (last-first)/4` entradas. O terreno aparece
como 16 entradas (16 VBs/heightfields, medido no `t_7aeefe83`).

⇒ **quem "para de chamar o submit" é a população dessa lista**: se a lista do
renderable do terreno vier vazia/menor, o walker não submete. A decisão está no
passe que COLETA os renderáveis (EXE), não no laço de células nem no walker.

## 2. Instrumentos novos neste card

| knob | onde | o que mede |
|---|---|---|
| `TRH=1 TRHAT=<presents>` | `pool_camwrite_probe.c` (rename de `sub_70120737`) | `this`, `arg` (8 cantos), `+0x3a8` antes/depois, campos das células, clock |
| `SCT=1 SCTAT=` / `SCT_FRUST=1` | idem (readback em `tickCamera`) | `[0x10444c20]`, `[0x1043ebe0]+0x724`, `rv->vt[0x74]()` (8 cantos do frustum do RV) |
| `DBT=<presents> DBT_N= DBT_STRIDE=` | `com.c` | cadeia de retorno VALIDADA no draw |
| `RDXAT=<presents> RDXAT_N=` | `pool_rdxwrap.c` | por call do walker: `R`, `vt`, `iter`, `cont`, `n` (tamanho da lista) |

## 3. Medições de apoio

* `SCT` no RV (`0x105ad690`): `fov[+24] ≈ 0`, `zn 0.25`, `zf 18`, `asp 0.5625`,
  `+420=2`, `+424=0xf`. Os 8 cantos de `rv->vt[0x74]()` (= `rv+0x23c`, frustum
  construído por `0x102101e7` a partir de fov/aspect/zn/zf) são **NaN** com a view
  NaN e finitos com a view finita — é o único objeto do caminho que herda o NaN.
* `[0x10444c20]` **não** é o terreno nesta topologia (aponta para um objeto com
  bytes ASCII em `+0x2e8`); o terreno real é o `this` do `TRH` (`2adfabd0`/`2d6a5700`).
* `clock = [0x1043ebe0] = 0x1043eac0`, `agora[+0x724] = 45`, `t0 = vt[0x60]() =
  0x00007801` (30721) — nenhum dos dois muda com a view.

## 4. Fontes

* `src/pool_camwrite_probe.c` (TRH + SCT), `src/com.c.patch` (DBT),
  `src/pool_rdxwrap.c.patch` (RDXAT), `src/CHANGES.txt`.
* Binários: `/tmp/bfh-pc77` (TRH), `/tmp/bfh-pc79` (+DBT), `/tmp/bfh-pc81` (+RDXAT).

## 5. Tentativa de medir a lista de renderáveis (RDXAT) — resultado parcial

`RDXAT=740,760,780,900` no `R_PC81` (view finita) **não imprimiu nenhuma linha**, e
o censo daquele run explica por quê:

```
[census] present 780: draws=54 ui=53 rt=0 tris=1234 | scene=0/0
```

Isto é: **o passe do mundo não aconteceu nesse run** (só UI; nenhum render target
3D). Não é o walker com lista vazia — é o cenário inteiro ausente. O `NILFIX=1`
(que foi ligado justamente para não congelar em `0x70041cb3`; sem ele as rodadas
PC79/PC81 travaram em ~present 700–740) parece ter desviado o caminho de carga:
compare com `R_PC75` (mesma view finita, sem NILFIX):

```
[census] present 780: draws=8 ui=0 rt=6 tris=5625 | scene=...
```

⇒ as rodadas com `NILFIX=1` **não servem** para medir o caminho do mundo; e as sem
`NILFIX` são instáveis (congelam em `0x70041cb3` — descida de `std::map` do
RendDX9, ver `pool_nilfix.c`; `NILFIX` troca o nó NULL por um nó "nil", o que muda
o resultado da consulta).

O que fica medido, apesar disso:

* o walker (`sub_701bf22d`) **é** o caminho de submit dos 64 draws de terreno
  (cadeia validada, §1) — logo a decisão está na população da lista
  `[[R+4]+0x34c]+0x38` (passe de coleta no EXE), não no laço de células nem no
  walker;
* o laço de células do RendDX9 (`FUN_10120737`) roda todo frame e submete 0
  células nos dois estados (§0.1) — o card pai pode ser fechado nesse ponto.

