# t_97aa2d2d — BFH nível, present 400: onde estão os 36% de preto

Binário base do A/B: `/tmp/bfh-t923` (o de referência do card, t918, carrega o defeito de
composite descrito em §0). Verificação do fix: `/tmp/bfh-t925` (t924 + `SCNMARG` default).
Receitas: `R_TER70.sh`, `R_TER71.sh`, `R_TER72.sh` em `/root/bfh-work/bfh-runtime`.
Sondas: `inkmap.py` (mapa 2D + classificação do preto), `ab400.py` (tabela A/B).

## §0 Correção da premissa: os 63,8% de tinta do card eram um artefato de composite

O card parte de "63,8% de tinta / 4096 cores / bbox [4,0..1276,716]". Esse número NÃO é a
cobertura do frame do nível: é o alvo `rt27` **tileado 2×2** pelo composite.

Prova medida (`/tmp/matchTER64/frame_0400.png` = build t920, antes do fix do COMPFIT):

| medida | valor |
|---|---|
| quadrante (0,0) do frame antigo vs frame atual reduzido a 640×360 | absdiff médio **0,5** |
| cores únicas do frame antigo / atual | 27.318 / 163 |

Ou seja: o quadrante do frame antigo É o frame atual (o UV 0..2 do composite com `GL_REPEAT`
repetia o alvo). Isso já tinha sido documentado pelo card pai no present 401; o frame 400
tinha o mesmo defeito. **A cobertura honesta do frame do nível é 28,5%, não 63,8%.**

## §1 Onde está o preto: 100% de borda, 0% de buraco interno

`inkmap.py` no frame 400 (t923, default antigo `SCNMARG=1.15`):

```
tinta=28.48% (262472/921600) bbox=[334,50..1279,719] mean=(61.0,63.9,69.6)
preto=71.52%  borda(aberto)=71.52%  interno(cercado)=0.00%
```

A silhueta é um losango (o mapa 128×128 visto pela câmera ortográfica oblíqua sintética):

```
     0000000000111111111122222222223333333333
     0123456789012345678901234567890123456789
  0                                              0.0%
  2                   .+@#+                      6.8%
  5               +@@@@@@@@@@#+:                29.2%
 10            +@@@@@@@@@@@@@@@@@@+             47.0%
 15            :@@@@@@@@@@@@@@@@@@:             46.1%
 20                  :#@@@@@+.                  16.0%
 23                                              0.0%
```

**Não existe buraco de geometria**: qualquer pixel preto alcança a moldura sem cruzar tinta
(71,52% = preto aberto). Portanto a hipótese "faixa interna preta (culling/ordem/depth)" está
falsificada para este frame — ver `TRIDBG=400`: `zero=0`, `behindv=0`, `gt1px` em todos os
draws do terreno.

## §2 A/B da margem do fit (`SCNMARG`) e do modo de câmera (`SCNUNION`)

Mesmo binário (t923), mesmo present 400, tinta medida no frame inteiro 1280×720:

| corrida | knobs | tinta | cores | bbox |
|---|---|---|---|---|
| TER70A | margem 1.15, união | **28,48%** | 163 | [334,50..1279,719] |
| TER70B | margem **1.0**, união | **37,67%** | 163 | [288,4..1279,719] |
| TER70C | margem 1.15, `SCNUNION=0` | 28,48% | 163 | idêntico a A (md5 `a00c0902…`) |
| TER70D | margem 1.0, `SCNUNION=0` | 37,67% | 163 | idêntico a B (md5 `430c915a…`) |

- **Margem = +9,19 pontos de frame** e zero perda de cor (163 cores nos dois). É perda pura.
- **`SCNUNION` não muda nada neste frame**, e o motivo é geométrico: o bbox do backdrop
  (`mn=(-780,-960,-779) mx=(774,796,779)`) **contém** o do terreno (`0..128` × `113,9..217,0`),
  então "união" e "por declaração" dão a MESMA caixa para todo draw do present.
- Cores iguais a 163 (não 4096) confirmam que o número antigo vinha do downscale do tiling.

## §3 Existe passe de céu no guest? SIM — e não é a causa do preto

`DRAWLOG=400` do present do nível (11 draws 3D + composite):

```
#56..#64 rt=27 decl=0x3000f340 nv=4095/2049 (terreno, 10 draws, 1365+683 tris)
#65      rt=27 decl=0x30001b80 nv=1500  tris=500   <-- BACKDROP (esfera r≈960)
#66      rt=0  tex=27  decl=0x30002340 (composite full-screen)
```

O guest **submete** um objeto de fundo em todo present do nível: decl `0x30001b80`,
500 triângulos, esfera/cúpula com raio 780..960 centrada no mapa, sempre o último draw antes
do composite. A hipótese "não há passe de céu nesse frame" está falsificada.

Mas ele **não acrescenta cobertura nenhuma**. A/B com `SKIPDECL=0x30001b80` (t924):

| corrida | knobs | tinta | cores |
|---|---|---|---|
| TER70A | margem 1.15, com backdrop | 28,48% | 163 |
| TER71G | margem 1.15, **sem** backdrop | **28,48%** | 167 |
| TER70B | margem 1.0, com backdrop | 37,67% | 163 |
| TER71H | margem 1.0, **sem** backdrop | **37,67%** | 167 |

A tinta não muda um pixel: o backdrop só **recolore** 9,56% (margem 1.15) / 12,63% (margem 1.0)
do frame, e sempre DENTRO da silhueta do terreno, em tom claro (média 223/235/251 no frame
com ele, 218/229/249 sem). Ele é pintado por cima do terreno porque o caminho de cena força
`z = -1` (depth 0, "mais próximo possível") em todo vértice e a ordem é a de submissão.

Por que ele não enche a tela: a câmera é a **ortografia fitada no bbox**, com o olho a
`dist = 3r` do centro — isto é, o olho fica **fora** da esfera. Uma bola vista de fora, com
aspect correto em 16:9, cobre no máximo ~1/3 da largura; medido: NDC x −0,284..0,286,
y −0,476..0,580 (`TRIDBG=400`, draw #65).

## §4 Decisão

1. **Não falta passe de céu e não se inventa clear colorido.** O que o guest manda é um
   backdrop; ele é submetido, rasteriza e não amplia a área pintada.
2. **O preto que sobra é enquadramento, não buraco**: 100% aberto na borda, 0% cercado.
   O que resta depois do fix é o teto geométrico da cena como ela é submetida — um único
   retalho plano de 128×128 unidades, visto por uma câmera ortográfica oblíqua, cujo
   losango, com as diagonais encaixadas num frame 16:9, cobre no máximo 50% da tela.
3. **Fix aplicado e verificado**: `SCNMARG` default 1.15 → **1.02** (fit exato + 1 fio para
   não encostar no arredondamento da borda do viewport). Frame 400 medido em t925:

| default | tinta | cores | bbox |
|---|---|---|---|
| 1.15 (antes) | 28,48% | 163 | [334,50..1279,719] |
| **1.02 (agora)** | **36,21%** | 162 | [295,10..1279,719] |
| 1.00 (limite) | 37,67% | 163 | [288,4..1279,719] |

   `SCNMARG=1.15` continua disponível para voltar ao enquadramento antigo.
   Controle no MESMO binário novo (t925, três corridas, mesmo present 400):

| `SCNMARG` em t925 | tinta | cores | md5 do PNG |
|---|---|---|---|
| 1.15 | 28,48% | 163 | `a00c0902` (**= t923 default, byte a byte**) |
| default (1.02) | 36,21% | 162 | `33476284` |
| 1.0 | 37,67% | 163 | `430c915a` (**= t923 com 1.0, byte a byte**) |

   Isto é: a mudança de default é a ÚNICA diferença de comportamento entre t923 e t925 —
   1.15 reproduz o binário antigo e 1.0 reproduz o A/B antigo, ambos bit a bit.

## §5 O que este card NÃO resolve (e por quê)

- **Backdrop como céu de verdade** (olho dentro da esfera + desenhado atrás com depth real):
  exige depth por vértice e limpeza do depth buffer compartilhado, e o mesmo decl `0x30001b80`
  é o *assunto* dos frames de scoreboard (401+), onde ele NÃO é fundo. Um heurístico
  "bbox contém o resto" acertaria o nível e destruiria o 401+. Fica como card próprio.
- **Fonte do composite**: `SetRenderTarget idx=0 surf=0x30007ac0 tid=27 type=2 rt=26` — a
  superfície do alvo 26 carrega a **textura 27**; o alvo 27 é uma superfície `type=1 tid=0`.
  O composite do guest não chega com textura (`SetTexture` congelou no present 360) e o
  caminho atual liga `g_last_scn_rt` = 27. Se a intenção era a textura 27 (= conteúdo de
  rt26, 55 draws), o frame do nível deveria mostrar rt26, não rt27. Medir antes de trocar.
