# t_017c1fc6 — backdrop do guest (decl 0x30001b80): depth por vértice, olho dentro, e por que a tinta não sobe

Binário: `/tmp/bfh-t926` (t925 + knobs novos, **todos default OFF**). Build:
`OUT=/tmp/bfh-t926 ./build_f3d.sh`. Fonte: `com.c` (passe `scn`) e `bfh_gl.c` (`metal_bind_rt`).

Todas as medidas de tinta usam a MESMA métrica do `ab400.py`/`inkmap.py`
(`tinta = max(canal) > 8`; borda = preto alcançável da moldura por flood fill;
interno = preto cercado). Frames lidos do BACK BUFFER composto (`frame_0400`,
`frame_0403` = fim do present 402), não do rt tileado.

---

## 1. Medido por draw: o backdrop é o único objeto que contém todos os outros — e é o ÚLTIMO

`SCNWHO=<present>` (novo) imprime, por draw e no fim do present (onde a união é fato,
não prefixo), quantas bboxes dos OUTROS objetos a bbox deste contém, quantos outros
draws 3D o present tem, e qual slot foi desenhado por último.

```
# present 400 (nível) — 65 draws de cena, 2 declarações
[scnwho] present=400 END scn_draws=65 slots=2 last_slot=1
  slot=0 decl=0x3000f340 n=1 mn=(0 113.93 0) mx=(128 217.04 128) contains=0/1 last=0
  slot=1 decl=0x30001b80 n=1 mn=(-780.59 -960.28 -779) mx=(774.33 795.66 779) contains=1/1 last=1

# present 402 (placar) — 2 draws de cena, 2 declarações
[scnwho] present=402 END scn_draws=2 slots=2 last_slot=1
  slot=0 decl=0x30001b80 n=1 mn=(-780.59 -960.28 -779) mx=(774.33 795.66 779) contains=1/1 last=0
  slot=1 decl=0x30001bc0 n=1 mn=(-23.267 -23.267 0) mx=(23.267 23.267 0) contains=0/1 last=1
```

**Os dois casos satisfazem "contém todos os outros"** — exatamente como o card previu.
O discriminador honesto que sobrou é a ORDEM: no nível o objeto que contém tudo é o
**último** draw 3D (submetido como fundo, depois do terreno); no placar o mesmo decl é o
**primeiro** draw (é o assunto do frame) e o último é o quad de 46 unidades.

O card também pedia o teste "fit próprio da esfera (per-decl)" vs "união do frame":
com `SCNUNION=0/1` o resultado é idêntico porque a bbox do backdrop **contém** a do
terreno — a união de um frame é a bbox do backdrop nos dois casos. Ou seja: (3a) não
tem como mudar nada; já estava medido pelo card anterior e aqui se confirma pela
estrutura (2 slots, um contendo o outro).

---

## 2. Cause 1 (z = −1 fixo) confirmada e corrigida: depth por vértice

### 2a. O que foi implementado

| knob | efeito |
|---|---|
| `SCNDEPTH=1` | emite `out->z = 2*o4[2] − 1` (a profundidade D3D do próprio vértice, `o4[2]` da câmera do passe) em vez do `-1` fixo, e limpa o depth do alvo para **1,0 (far)** uma vez por `(present, alvo)` antes do primeiro draw da cena. Teste continua LEQUAL com escrita (é o que o guest pede: `zfunc=4 zwrite=1`). |
| `GLRTDEPTH=1` | **depth por render target** (ver 2b). |

### 2b. Defeito que o depth expôs: um único depth renderbuffer para todos os alvos

O passe do nível não desenha tudo num alvo: `#1..#32` vão para **rt26** e `#33..#65`
para **rt27** (mesma cena, mesma câmera). O `metal_bind_rt` reusava **um** renderbuffer
de depth para todos os alvos (e o clear do guest em rt26 é só de cor, `flags=0x1`).
Com depth real isso é mensurável:

```
TER73B (SCNDEPTH=1, depth compartilhado)  present 400
  rt26@400: 41.8% de pixels nao-uniformes  (igual ao controle)
  rt27@400: 36.2% -> 11.5%                 (metade do mapa morre no LEQUAL contra o depth da outra metade)
  frame:     36.21% -> 11.55% de tinta
```
`GLRTDEPTH=1` dá a cada alvo seu próprio depth (D3D: cada surface tem seu
depth-stencil), criado limpo em 1,0. Com isso rt26@400 vai a 37,9% e **rt27 volta de
11,5% para 36,2%** de pixels não-uniformes (TER74C) — o depth passa a ordenar só
dentro do alvo, que é o que o guest fazia.

### 2c. Resultado medido — frame 400 e 402, antes e depois

| rodada | binário / knobs | 400 tinta | 400 cores | 400 mean | 402 tinta | 402 cores | 402 mean |
|---|---|---|---|---|---|---|---|
| A | t925 (controle) | 36,21% | 162 | 77,5/81,3/88,5 | 13,30% | 134 | 29,8/31,2/33,4 |
| B | t926 **default** | **md5 idêntico a A nos 5 dumps** | | | | | |
| C | `SCNDEPTH=1 GLRTDEPTH=1` | 36,21% | 172 | 79,6/83,4/90,0 | 13,30% | 129 | 30,0/31,5/33,7 |
| D | C + `SCNEYE=1` | 36,21% | 436 | 71,5/74,8/80,7 | 13,30% | 361 | 28,6/30,0/32,3 |
| E | C + `SCNOFF=0x30001b80` (sem backdrop) | 36,21% | 172 | 79,0/82,9/89,7 | 0,01% | 8 | 0/0/0 |
| F | `SCNOFF=0x30001b80` (sem backdrop, controle) | 36,21% | 167 | 76,9/80,6/88,3 | 0,01% | 8 | 0/0/0 |

`SCNOFF=<hex>` é medição pura: o objeto **continua** entrando na bbox/câmera (ao
contrário de `SKIPDECL`, que pula antes de acumular e troca a câmera) e só não rasteriza.

### 2d. Quanto o backdrop realmente pinta (câmera e resto do frame idênticos)

Pixels cuja cor muda ao remover o backdrop (`SCNOFF`), no mesmo present:

| modo | frame 400 | frame 402 |
|---|---|---|
| controle (B−F) | **121.049 px = 13,13%** bbox (434,125)-(844,552) | 122.485 px = 13,29% |
| depth (C−E) | **55.051 px = 5,97%** bbox (469,125)-(820,433) | 11.508 px mudados vs controle |
| depth+olho dentro (D−E) | **331.366 px = 35,96%** bbox (295,10)-(982,712) | — |

Leitura: com `z=-1` o backdrop repintava **13,13%** do frame; com depth real ele só
pinta onde é **de fato mais perto** (5,97%) — o resto (≈66 mil px de overpaint) era
ordem de submissão, exatamente a Cause 1 do card. O depth funciona.

**Mas nenhum pixel disso vira TINTA**: em todos os modos a tinta do frame 400 é
36,21%, e os pixels de tinta ganhos pelo backdrop são **0** (medido: `inkB & ~inkF = 0`).
Ele repinta dentro da silhueta do terreno (tom claro 211→225 sobre terreno 211), nunca
fora dela.

### 2e. O que o depth custa no 402 (o placar)

402, C vs B: **11.508 px (1,25%) mudam, todos mais claros** (mean 192,8→215,6 no
conjunto mudado), tinta idêntica 13,30%, cores 134→129. Duas causas, ambas de
ordenação: (i) a esfera agora mostra o **hemisfério da frente** em vez do último
triângulo submetido; (ii) o quad de 46 unidades (66 px no centro) fica **atrás** do
hemisfério da frente e desaparece. É fisicamente correto, mas é mudança de um frame
que o card define como correto → **não pode virar default sem decisão**.

---

## 3. Cause 2 ("olho fora da esfera"): medido, e o teto geométrico explica o resto

`SCNEYE=1` põe o olho no **centro** da bbox (em vez de 3r à frente) e abre o range de
depth para [−1,1r .. 1,1r], para ver o interior da esfera. Efeito medido (D−E): a
cobertura do backdrop no frame 400 salta de 13,13% (controle) para **35,96%** — o disco
cresce 2,7×. E a tinta continua **36,21%**: os 35,96% caem dentro da silhueta do terreno.

Por que não cobre o frame: a câmera do passe é **ortográfica** e o fit usa pixels
quadrados (`hw = hh*asp`, asp=16:9). Vista de dentro, uma esfera de raio r projeta um
**círculo** de diâmetro ≤ altura do frame. Um círculo inscrito em 1280×720 cobre no
máximo `π*360²/(1280*720) = 44,18%` — e o terreno já ocupa 36,21% no MESMO lugar
central (bbox de tinta x 295..982 = 53% da largura). Os 63,79% de preto são as faixas
laterais 16:9, fora de qualquer silhueta esférica.

Prova numérica da escala: com o olho no centro, o disco do backdrop cobre
x∈[−878,878] unidades de mundo enquanto a câmera cobre ±1707 (hw = hh·1,78). Não é
falta de fit: é a projeção. Para um céu preencher 16:9 é preciso **perspectiva**
(fov), ou um fit não-uniforme só para o objeto que contém a cena — as duas coisas são
invenção de projeção, e ficam nomeadas no card seguinte, não aplicadas aqui.

---

## 4. Regressão: nada fora do passe de cena mudou

md5 dos frames fora do nível (front end) e do nível no binário novo **default**:

| dump | TER74A /tmp/bfh-t925 | TER74B /tmp/bfh-t926 default | TER74C (depth ON) | TER74D (depth+eye) |
|---|---|---|---|---|
| frame_0200 (menu) | f3a177d8… | f3a177d8… | f3a177d8… | f3a177d8… |
| frame_0340 (menu) | f3a177d8… | f3a177d8… | f3a177d8… | f3a177d8… |
| frame_0400 (nível) | 33476284… | 33476284… | 8307aaa8… | d913da46… |
| frame_0401 | 33476284… | 33476284… | — | — |
| frame_0403 (402) | 6ee79241… | 6ee79241… | f9cd1575… | 82728d98… |

Ou seja: **o default novo é byte-idêntico ao t925** nos cinco dumps (menu, nível,
placar) e o depth, quando ligado, **não toca UI/menu/blit** (md5 de 200/340 igual em
todas as rodadas). O que o depth muda está confinado ao `scn` e, dentro dele, aos
pixels onde dois objetos do mesmo alvo disputam profundidade.

---

## 5. Decisão (e por quê)

**Não aplicar como default.** O mecanismo 2 do card está implementado e medido, mas:

1. Ele **não aumenta cobertura**: o backdrop ganha 0 px de tinta em 400 em todos os
   modos; a tinta 36,21% é o terreno, e sem backdrop é a mesma 36,21%.
2. Custa 11.508 px (1,25%) no 402 (hemisfério da frente + quad de 66 px oculto),
   que o card define como o resultado correto lá.
3. A Cause 2 não é "olho fora": é a **projeção**. Mesmo com o olho dentro, o teto de um
   círculo em 16:9 é 44,18%, e o disco cai dentro do terreno.

O discriminador honesto ("objeto que contém todos os outros **e** é o último draw 3D")
existe e está medido — mas o que ele compraria (ordenar o backdrop atrás do terreno)
não produz o que o card quer (céu no frame): produz o mesmo frame com ~66k px a menos
de overpaint. Fica disponível por knob, com o número na mão, para quem for mexer na
projeção.

Card seguinte proposto: **câmera perspectiva (fov) para o objeto que contém a cena** —
é a única rota que faz o backdrop tocar as bordas 16:9; hoje o fit ortográfico
compartilhado limita a 44,18% por construção.

---

## 6. Knobs novos (todos default OFF; default byte-idêntico ao t925)

| knob | efeito |
|---|---|
| `SCNDEPTH=1` | depth por vértice (`2*o4[2]−1`) + clear de depth para 1,0 por `(present, alvo)` |
| `GLRTDEPTH=1` | um depth renderbuffer por render target (necessário para o depth ser útil: o passe escreve rt26 e rt27) |
| `SCNEYE=1` | olho no centro da bbox + range de depth [−1,1r..1,1r] (câmera dentro da esfera) |
| `SCNOFF=<hex>` | mantém o objeto na câmera e o tira do raster (medir cobertura sem mexer no fit) |
| `SCNWHO=<p[,p…]>` | por draw e no fim do present: bbox, quantos outros ela contém, quais têm, qual foi o último |
| `TRIDBG` | agora aceita LISTA de presents (era `atol`, só o primeiro) |

## 7. Ferramentas

`R_TER73.sh` (matriz inicial), `R_TER74.sh` (matriz final A–E), `R_TER75.sh`
(controle sem backdrop), `ink.py` (tinta/cores/bbox de um PNG, mesma métrica do
`ab400.py`). Logs: `/tmp/TER74<A..E>_client.log`, `/tmp/TER75A_client.log`.
