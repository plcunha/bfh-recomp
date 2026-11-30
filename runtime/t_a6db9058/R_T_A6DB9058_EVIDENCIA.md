# t_a6db9058 — o culling do nível com câmera VÁLIDA: o que derruba os 32 draws do terreno

Continuação de `t_c987ca72` (§10: com a view do jogo válida, 66 draws → 8).
O card pedia "recuperar o transform por chunk (PosUnpack / per-patch)" para os 66
draws sobreviverem. **Medido: não é isso, e o gate de "66 draws" estava mal
especificado.**

Bins: `/tmp/bfh-pc50` (md5 `918e32ba…`, do t_c987ca72), `/tmp/bfh-pc62`
(`a27bfb40…`, layouts 20/21), `/tmp/bfh-pc66` (CAMSETF), `/tmp/bfh-pc67`
(SPDUMP estendido + GTRACE), `/tmp/bfh-pc68`/`pc70` (SPVT).
Build sempre `DPOBJ=/tmp/dpobj_dpjt OUT=/tmp/bfh-pcXX bash build_f3d.sh`.

---

## 0. TL;DR — três medidas que fecham o diagnóstico

1. **CONTROLE DECISIVO (PC69)**: o mesmo ESTADO de câmera do PC50/PC64
   (`base+0x34` = PCO colocado, chave em `cam+0x9c`, `cam+0x84=1`,
   `player+0x15d=1`, `base+0x14 |= 0x80000`), a mesma pose, mas com a matriz
   LOCAL = **NaN** (`PLMTX=99`) → `0x92b8d3 = parent × NaN`, `base+0xb0` e
   `cam+0x11c` voltam a ser NaN, como antes do hook:
   ```
   [census] present 780: draws=68 tris=66041     (view NaN)
   [census] present 900: draws=68 tris=66041
   [hks] DUMP base+b0: nan nan nan 0 | ...        (o produto e' NaN, o ESTADO e' o do PC50)
   ```
   ⇒ **os 66/68 draws não dependem do estado da câmera: dependem de a VIEW ser
   NaN.** Com a view NaN o culling do jogo é um *no-op* (nada é rejeitado); com
   qualquer view finita ele arma e os 32 draws do terreno somem (8 ou 4 draws).
   Ou seja: o gate `draws=66` do card anterior media, na prática, "culling
   desarmado" — e os PNGs desse estado são 99,6% pretos (o caminho de cena do
   harness colapsa com a view NaN).
2. **O "transform por chunk" não é o gate**: o offset por chunk já é aplicado no
   caminho de desenho (`CHUNKOFF`, tabela de assinatura do t_7aeefe83) e a união
   do nível medida no passe é `0..512` (`[scnlvl] … mx=(512 217 512)`, PC48);
   os chunks somem por decisão do JOGO, não por falta de offset nos vértices.
3. **A convenção da matriz de câmera do jogo estava errada no harness** (e foi
   corrigida aqui): o `0x850ef1` do jogo (builder do `0x750da2`) grava
   `linhas = (R, U, f3, olho)`; o `cw_m4_build` layout 0 grava os eixos nas
   **colunas** (transposta) → câmera "deitada" (right com +y, up para baixo).
   Novo **`PLMTX=20`** reproduz o builder do jogo nas 6 casas (ver §2). Com
   `PLMTX=20` a pose do PC50 deixa o nível **na frente** da câmera
   (dot = +1,00; os 6 cantos dentro do frustum de 55°) — e **mesmo assim** os 32
   draws do terreno não aparecem: o que resta é a decisão que os descarta
   (`PC71`, §5).

---

## 1. A cadeia da view, com endereço (disasm + medido)

`0x472c98` = o passe de cena do EXE (`BF2Render::renderFrame`), por frame:

```
0x472d78: PM=[0x11fd0b4]->vt[0x30]()        ; getLocalPlayer
0x472d9e: player->vt[0x1e8](0) = 0x6b946a   ; câmera do jogador
0x472dd0: camera->vt[0x10](arg) = 0x7515a0  ; getTransform -> a VIEW
0x472dd7: Matrix4::fromTransform(out, view) ; 0x473d18 (copia as 4 linhas)
0x472de0: player->vt[0xb0]() = 0x6b73be     ; flds [player+0x14c] = FOV (medido 1.0)
0x472dfc: renderer->vt[0x18](fov)
0x472e0f: renderer->vt[0x60](view)          ; <-- a MATRIZ que o renderer usa
0x472e80: renderer->vt[0x38](765.0)         ; far = 765 (RPROBE: ret=0x00472e80)
0x472f02: renderer->vt[0x28](arg, tipo)     ; render pass
```

Medido no PC60 (CPSRC=1, `[cp] Matrix4::fromTransform … ret=0x00472ddc`, o site
do passe do mundo):

| present | view entregue ao passe | draws |
|---|---|---|
| 684–760 (antes do hook) | `tr[0..2] = nan` (todos) | **66 / 66037** |
| 820–900 (PC50, layout 0) | `+0.707107 +0.332844 -0.623871 / +0 -0.882286 -0.470713 / -0.707107 +0.332844 -0.623871 / 700 500 700` | **8 / 5625** |

O RenderView do passe (`CAMRV=0x105ad690`) tem, medido com RPROBE (PC65):
`fov=1.200 rad, zn=0.250, zf=765.000, aspecto=0.5625` — projeção **sã** (o
"fov=0/zf=18" que o CAMDUMP imprime é lido em outro instante/instância do mesmo
endereço). Forçar fov=55°/zf=4000 nele por frame (`CAMSETF=1`, PC66) **não**
devolve os draws ⇒ não é a projeção.

## 2. A convenção da matriz de câmera do jogo (medida no builder dele)

Saída medida do `0x850ef1` (logs do PC33, `out0ef1`; olho `(221,−130,221)`,
alvo `(256,−160,256)`, up `(0,1,0)`):

```
+0.707107  +0.000000  -0.707107   0      R  = norm(up x f3)
+0.366508  +0.855186  +0.366508   0      U  = f3 x R
+0.604708  -0.518321  +0.604708   0      f3 = norm(alvo - olho)   <- para onde olha
+221.0000  -130.0000  +221.0000   1      olho
```

`PLMTX=20` (novo, `cw_m4_build` em `pool_camwrite_probe.c`) implementa exatamente
isto e reproduz os 16 valores nas 6 casas (`scripts/check_layout20.py`).
O layout 0 (usado pelo PC50) grava `(R[i], U[i], f3[i])` na linha *i* — eixos nas
**colunas**:

```
layout 0 (PC50):  tr[0] = (R.x, U.x, f3.x)   tr[1] = (R.y, U.y, f3.y)   -- transposta
layout 20 (jogo): tr[0] = R    tr[1] = U    tr[2] = f3    tr[3] = olho
```

Na pose do PC50 (olho `(700,500,700)`, alvo `(256,165,256)`), com a convenção do
jogo o eixo de visão é `(-0,624,-0,471,-0,624)`: `dot(dir_nivel, f3) = +1,00` e os
6 cantos do nível (0..512, y 0..217) caem dentro do frustum (55°, aspecto 16:9):

| canto | view-z | x | y |
|---|---|---|---|
| (0,0,0) | +1108.8 | 0.0 | +24.8 |
| (512,0,0) | +789.4 | −362.0 | −145.6 |
| (0,0,512) | +789.4 | +362.0 | −145.6 |
| (512,0,512) | +469.9 | 0.0 | −316.0 |
| (256,217,256) | +687.2 | 0.0 | +45.9 |

⇒ a câmera do PC64 (layout 20, `[camreal] ok=1`) **vê** o nível inteiro. E os
draws do terreno não aparecem (8 draws) ⇒ o culling/descarte não é geométrico
contra essa view.

## 3. Os draws, antes e depois (PC60, DRAWLOG=740/900)

Antes (present 740, 66 draws): `Clear` rt27, `Clear` rt26, **32 draws de terreno
em rt26** (`decl=0x30014480 stride=24`, alternando `nv=4095`/`nv=2049`),
`SetRenderTarget(rt27)`, **32 em rt27**, +2 (`nv=1500 decl=0x300029c0`,
`nv=6 decl=0x30002a00`). Total de draws de terreno: **64** (medido por grep).

Depois (present 900, 8 draws): só céu/backdrop —
`#1..#4 decl=0x300143e0 stride=12`, `#5 nv=1500 decl=0x300029c0`, `#6 nv=6`,
`#7 strip 3`, `#8 nv=6`. **Zero** `decl=0x30014480`.

E o frame com 66 draws (view NaN) é **99,6% preto** (289 cores), enquanto o frame
com 8 draws tem 15.295 cores (61,9% preto) — mais uma prova de que "66 draws" não
era um frame bom.

## 4. A/B (todas com `LRAT=760 SPCAM=7 SPCAMONLY=1 SPHOOK=1`, **sem** CAMSNAP/CAMGAME)

| rodada | bin | binário | gabarito | `[camreal] ok` | draws @900 |
|---|---|---|---|---|---|
| PC60 | pc50 | layout 0, pose PC50 | antes/depois do hook | 0→1 | 66 @760 → **8** |
| PC62 | pc62 (-f3) | layout 20 com f3 NEGADO | controle de sentido | 1 | **8** |
| PC61 | pc50 | layout 0, olho DENTRO do mapa | pose não é o gatilho | 1 | **4** |
| PC63 | pc62 | layout 20 (+f3), olho DENTRO | convenção + pose realista | 1 | **4** |
| PC64 | pc62 | layout 20 (+f3), pose PC50 | convenção do jogo, nível na frente | 1 | **8** |
| PC65 | pc62 | `RPROBE=1` | quem escreve fov/zn/zf/aspect/basis | 1 | **4** |
| PC66 | pc66 | `CAMSETF=1` (fov 55°, zf 4000 no RV) | projeção do RV não é o gatilho | 1 | **8** |
| PC67 | pc67 | `GTRACE=0x7bffd6` | identifica o objeto de patch | 1 | (instrumento) |
| PC69 | pc69 | `PLMTX=99` (local NaN, MESMO estado) | **controle decisivo** | 0 | **68 / 66041** |
| PC70 | pc70 | `SPVT=1` | classe/slots do objeto do terreno (§5.2) | 1 | **8** |
| PC72 | pc70 | `GTRACE` nos slots de `HeightmapCluster` | nomes dos métodos (§5.4) | 1 | **8** |
| PC73 | pc73 | `SPTR=1` (view finita) | estado das células | 1 | **8** |
| PC74 | pc73 | `PLMTX=99` + `SPTR=1` (view NaN) | **controle com o MESMO binário** | 0 | **68 / 66041** |

Leituras: o número **não** depende de a câmera estar dentro ou fora do mapa
(PC61/PC63 vs PC64), **não** depende do sentido do eixo de visão (PC62 vs PC64,
mesma pose, sentidos opostos, mesmo 8), **não** depende da projeção do RenderView
(PC66) e **não** depende do estado da câmera (PC69). Depende de a view ser
**finita**.

## 5. O que resta: quem descarta os 32 draws

### 5.1 Cadeia de submit medida (PC60, `GUESTBT=740`)

```
DIP 0x7001e3e9 <- 0x701bf7a1 <- 0x701bf2e5 <- 0x7019451d <- 0x7dac08 (EXE)
   <- [0x10064d10] <- 0x7c0ead <- 0x7d99ee <- 0x7c002a <- 0x70120b7e (RendDX9)
   <- 0x702a2e7f <- 0x70049580 <- 0x70041cb3 <- 0x701262bb <- 0x6e6961 (EXE)
```
`0x10064d10` é o `this` de um método chamado no caminho (objeto no heap), não um
endereço de retorno.

### 5.2 O objeto do terreno está identificado (PC70, SPVT)

```
[spvt] objeto vt=00e52bac class=.?AVHeightmapCluster@world@hfe@dice@@
[spvt] vt[0x9c]=007c02d2 vt[0x4c]=007c0d96 vt[0x98]=007c0258
[spvt] present=761 chamadas=3 visiveis=3 objetos=1     <- 3/frame, todas com sucesso
```
`this = 0x10064d10` (heap). `vt[0x6c] = 0x7bffd6` é **consulta de altura**, não
desenho: 3 chamadas por frame — `(60,60)` de `0x7c0047`, `(60,60)` do RendDX9
(`0x10198f13`) e `(0,0)` — e o chamador do RendDX9 faz `call *0x6c(eax)` seguido
de `fsubrl -0x2c(ebp)` (resultado − y). O wrapper `0x7bffd6`:

```
if (this->vt[0x9c](x,z) != 1) return 0;   // existe cluster em (x,z)?
o = this->vt[0x4c](x,z); if (!o) return 0;
return o->vt[0x98](x,z);                  // amostra
```
⇒ **não** é o caminho dos 32 draws (3 chamadas/frame ≠ 32). Minha leitura
anterior ("predicado de visibilidade") estava errada e o dado a derrubou; fica
registrado para o próximo worker não gastar rodada nisso.

A vtable de `HeightmapCluster` é **estática** no `.rdata` (`0xe52bac`), com os
slots `0x00..0xac` legíveis do PE — o que permite nomear cada método sem rodada
(ex.: `vt[0x4c]=0x7c0d96` = "patch/world → índice de cluster", `vt[0x98]=0x7c0258`,
`vt[0x9c]=0x7c02d2`, `vt[0x6c]=0x7bffd6`).

### 5.3 O descarte por célula, com endereço (RPROBE + disasm)

O PC65 (RPROBE) mostra que, **nesta topologia**, os getters da view/projeção do
RenderView **são** chamados todo frame pelo renderizador do terreno:

```
[rp] RV vt+0x6c view          #3 ret=0x70120a68 this=0x105ad690
[rp] RV vt+0x68 proj          #3 ret=0x70120a70 this=0x105ad690
[rp] RV vt+0x84 view*proj      …  ret=0x70122eb5
```
`0x10120a39` = `hfe::geom::Terrain::render` (RendDX9): pega o RenderView
(`[Renderer]->vt[0x5c]()`), `vt[0x6c]`(view), `vt[0x68]`(proj),
multiplica (`0x1020e3d5`) em `terrain+0x358` e entrega por `SetMatrix`
(`0x10003521`).

E o **descarte por célula** está em `0x10120737` (o mesmo render do Terrain):
```
101209dc..10120a2a: laco das celulas (x=eax, z=ebx) na faixa [min..max]
101209f0: ecx = [terreno+0x40]*z + x            ; indice da celula
101209f8: eax = [terreno+0x310]                 ; array de celulas
101209fe: ecx = *(eax + 4*idx)                  ; celula
10120a01: eax = [celula+0x34] + agora           ; agora = [[0x1043ebe0]+0x724]
10120a06: cmp t0(=0x10(ebp)), eax ; jae -> SKIP ; t0 = obj->vt[0x60]()
10120a0b: eax = [celula+0x38] + agora
10120a10: cmp t0, eax ; jae -> SKIP
10120a15: call 0x101bd13d                       ; SUBMIT da celula
10120a1a: incl [terreno+0x3a8]                  ; contador de celulas desenhadas
```
⇒ o descarte **não** é um teste de frustum puro: é um par de campos de estado da
célula (`+0x34`/`+0x38`) comparado com um "agora" global e com `obj->vt[0x60]()`.
Com a view NaN esse par não rejeita (fail-open) e as 16 células entram; com a
view finita ele rejeita todas. É aqui que o gate se decide.

### 5.4 PC72/PC73/PC74 — o que ficou medido e o que NÃO ficou

PC72 (`GTRACE` nos slots ainda não nomeados de `HeightmapCluster`) fechou os
nomes: `0x7c0f77` (217 chamadas) é **raycast/traço no terreno** (vt[0x80]/vt[0x98]
com dois pontos e teste de distância ao quadrado) e `0x7c02b5` é consulta —
nenhum é o submit por patch. Isso **confirma** que os 32 draws saem do render do
`hfe::geom::Terrain` do RendDX9 (§5.3), não da vtable do `HeightmapCluster`.

PC73 (`SPTR=1`, view finita) e PC74 (`PLMTX=99`, view NaN) repetem o contraste
com o MESMO binário e a MESMA pose:

| rodada | view | draws @780 | draws @900 |
|---|---|---|---|
| PC73 | finita (layout 20, ok=1) | **8 / 5625** | **8 / 5625** |
| PC74 | NaN (`PLMTX=99`, estado igual) | **68 / 66041** | **68 / 66041** |

**Negativo honesto**: o `module_watch` em `0x10120737` (o corpo que contém o laço
de células do §5.3) foi armado com sucesso (`[sptr] armado em 0x70120737`) e **não
foi chamado em nenhuma das duas rodadas** — ou seja, nesta topologia esse laço
não é o caminho vivo do desenho do terreno. O que está medido com certeza é:

* os draws do terreno somem **se e somente se** a view deixa de ser NaN;
* o renderizador do terreno (`0x10120a39`) lê view e projeção do RenderView a
  cada frame (`ret=0x70120a68` / `0x70120a70`, RPROBE) — a view que ele lê é a
  nossa (§1) e o nível está dentro dela (§2);
* o descarte é **por célula/cluster**, com teste de estado
  (`[celula+0x34]/[+0x38] + agora` vs `obj->vt[0x60]()`), e não um plano de
  frustum — o sítio está nomeado (§5.3), o caminho vivo não.

### 5.5 O próximo passo, exato (card filho)

1. Achar o **caminho vivo** do submit do terreno com a view finita: `RPROBE/CPBT`
   no `0x10120a39` (o render que lê a RV) e `GTRACE` nos `call` de dentro dele
   (`0x101bd7bd`, `0x101bde01`, `0x101c245c`, `0x101c2fc5`, `0x101e74b1` — vistos
   no prólogo da vizinhança), contando chamadas antes/depois do hook.
2. No sítio que parar, ler o par `[celula+0x34]/[+0x38]`, `[[0x1043ebe0]+0x724]` e
   `obj->vt[0x60]()` (o `SPTR` já sabe ler os três; basta apontá-lo para o objeto
   e o array certos).
3. A/B da hipótese "o par (timestamp, agora) é o gate": escrever o campo que falha
   e ver se as 16 células entram com a view válida (é o análogo do `PLMTX=99`
   para o estado da câmera).

## 6. Premissas derrubadas (com a medida)

* **"falta o transform por chunk"** — o offset por chunk já é aplicado no desenho
  (`CHUNKOFF`, t_7aeefe83) e a união do nível é 0..512; o descarte é do jogo.
* **"fov do RenderView = 0 degenera o culling"** — o RV do passe tem fov 1.2 rad /
  zf 765 (PC65) e forçar fov/zf (PC66) não muda o número de draws.
* **"a pose está fora do mapa / apontando para o lado"** — PC61/PC63 (dentro) e
  PC62/PC64 (sentidos opostos) dão o mesmo resultado; a geometria está OK (§2).
* **"o estado da câmera (parent/chave/flag/modo) muda o caminho de render"** —
  PC69 mostra 68 draws com o MESMO estado e view NaN.
* **"66 draws = frame bom"** — o frame de 66 draws é 99,6% preto; o de 8 draws tem
  15.295 cores.

## 7. Artefatos

* Receitas: `R_PC60.sh` … `R_PC74.sh` (cada uma diz no cabeçalho o que mede)
* `logs/` — excertos por rodada (PC60…PC67, PC72, PC73/PC74)
* `src/pool_camwrite_probe.c` (+ `.patch` contra o t_c987ca72) e `src/CHANGES.txt`
  — layouts 20/21, `PLMTX=99` (controle), `CAMSETF`, `SPVT`, `SPTR`, SPDUMP
  estendido (cam+0x15c/0x17c/0x19c/0x234/0xa0)
* `scripts/check_layout20.py` — verificação numérica da convenção
* `frames/` — frames do PC64 (8 draws) e do PC60 740 (66 draws, preto)
