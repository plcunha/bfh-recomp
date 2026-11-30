# t_f6fa51c0 — BFH: o terreno (rt=26/27) não chega ao back buffer — mapa do composite e o elo que falta

Rodadas PC25…PC32, presents 402…780. Binários: `/tmp/bfh-pc25` (build limpo,
mesmo objeto de `/tmp/bfh-pc18`), `/tmp/bfh-pc26b`, `/tmp/bfh-pc28b`,
`/tmp/bfh-pc31` (fixes no default).

## 0. TL;DR — o composite está CERTO; o elo que falta são TRÊS, medidos um a um

```
[elo 1] TARGET do composite  -> o runtime amostrava o alvo que o CÉU acabou de cobrir
[elo 2] RASTER do heightfield -> com z constante o alvo do nível fica 96,3% PRETO
[elo 3] FRAMING do passe      -> 16 chunks com 16 câmeras (prefix-fit) / 1 câmera = blocos soltos
```

* O **composite funciona**: o back buffer é um blit 1:1 do alvo amostrado —
  medido pixel a pixel (5.276 px diferentes em 921.600 = **0,57%**, PC28) e por
  estatística idêntica (mean 7,2/7,5/8,3 e 3,7% de tinta nos dois).
  Os vértices são **clip space** (`pt=5`, 3 vértices, `(-1,1)(3,1)(-1,-3)`,
  `uv=(pos+1)/2`), sem matriz; `sum_px` = 1.843.200 = **2 telas exatas**.
* **Elo 1 (textura/alvo), provado por A/B:** por default o composite pega
  `g_last_scn_rt` = **rt27**, e o rt27 é o passe onde a **esfera de céu**
  (`decl 0x300029c0`, nv=1500) é desenhada **por último** cobrindo
  **11.299.666 px ≈ 12,3 telas**. O nível está no **rt26** (primeiro alvo do
  present), que o background nunca toca. Fix `COMPBG` (default) + log
  `composite source: rt26 (last_scn_rt=rt27 is the background target)`.
* **Elo 2 (raster):** com `z` constante (`g_scn_zdepth=0`) o rt26 sai com
  **100 cores, 3,7% de tinta, mean 7,2/7,5/8,3** — preto — enquanto o `[tri]`
  do mesmo present calcula **1.116.589 px** de cobertura potencial para os
  mesmos 32 draws. O `far clear` por `(present,target)` + profundidade real
  (`SCNDEPTH`, que só ligava com `CAMREAL=1`) sobem a tinta para **20,4%**.
  Fix: `SCNDEPTH` default **ON**.
* **Elo 3 (framing) — NÃO fechado:** os 32 draws do heightfield compartilham
  UMA declaração e a câmera é refeita a cada draw com a união *prefixo*, então
  cada chunk ganha uma câmera (fit) diferente: o rt26 sai em **bandas
  diagonais** (20,4%). Com UMA câmera para o present (`SCNUNION=3` = união do
  nível da passada anterior, background excluído: `mn=(0 113,9 0)
  mx=(512 217 512)`) o resultado é **pior** (7,5%), porque aí o que falta é o
  fragmento por chunk (`SCNOFF`/winding/rejeição ainda por nomear).
  **Controle (PC23, câmera injetada):** com `CAMLOOK` (eye 700,-600,700 →
  at 256,-160,256, a MESMA pose que a entidade carrega) o frame dá **6.001
  cores, 0% preto** — o pipeline desenha o nível inteiro quando a câmera é uma
  perspectiva coerente.

⇒ **Gate deste card (PNG 402+ com terreno reconhecível, 66 draws, sem matriz
injetada) NÃO foi fechado.** O que está fechado é o mapa do composite e a
prova de qual elo falta (são dois consertados + um nomeado com controle).
O que resta é o **framing/câmera do passe de cena** — que depende da pose de
spawn (card t_072ad0e7) e não de injetar matriz.

## 1. Mapa do composite — quem, com que textura, com que matriz, com que viewport

Medido no present 760 do frame de 66 draws (`/tmp/PC28_client.log`):

```
[tri] present=760 draw#66 rt=0 scn=0 pt=5 nv=3 stride=24 nt=1
      sum_px=1843200.1  ndc=[-1.001..2.999]x[-2.999..1.001]
[rtdump] present 760: 2 offscreen target(s) written
[gl] frame rt26@760(32d,32768t): distinct=100  nonuniform=2113/57600 (3,7%)  mean=(7,2,7,5,8,3)
[gl] frame rt27@760(33d,33268t): distinct=312  nonuniform=57599/57600 (100%)  mean=(151,8,159,2,175,4)
[gl] frame BACKBUF@760:          distinct=102  nonuniform=2112/57600 (3,7%)  mean=(7,2,7,5,8,3)
```

| pergunta do card | resposta medida |
|---|---|
| **quem** desenha o full-screen | a última draw do present (`draw#66`): `DrawPrimitive(TRIANGLELIST, 3 vértices)` direto no **back buffer** (`rt=0`), decl `0x30002340` = `FLOAT4` pos + `TEXCOORD0` |
| **com que matriz** | **nenhuma**. Vértices já em `clip space` (`p_type=3`, `w=1`); o runtime detecta isso (`COMPFIT` não toca em `p_type==3`, card t_97aa2d2d) e usa `uv=(pos+1)/2`. Prova: `sum_px = 1.843.200` = 2 telas exatas, `ndc x[-1..3] y[-3..1]` |
| **com que textura** | o color attachment do FBO do alvo escolhido (`g_cur_tex`), amostrado com o sampler do guest. O guest **não diz qual**: `SetTexture` congelou no present 360 → heurística do runtime |
| **viewport** | o do alvo (1280×720), 1:1 — provado comparando os PNGs: `rt26_0760.png` vs `frame_0760.png` = **5.276/921.600 = 0,57%** de pixels diferentes |
| **depth** | o composite roda com `depth=0x11` no back buffer (estado do guest), não interfere na seleção do alvo |

## 2. Elo 1 — alvo errado (A/B COMPSRC, PC27)

`PC19` (default) × `PC27` (única diferença: `COMPSRC=26`):

```
PC19  frame_0760.png: 317 cores, backdrop radial (122,128,141) nos cantos
PC27  frame_0760.png: 113 cores, 96,3% PRETO puro + mancha (190,199,220)
[tri] present=760 draw#65 rt=27 nv=1500 (esfera de céu, decl 0x300029c0)
      sum_px=11.299.666 (12,3 telas) behindv=2864
```

O background é o **último** escritor do rt27 (cobre a tela toda ⇒ rt27 mean
151,8/159,2/175,4 = o gradiente do céu, 100% não-uniforme); o rt26 é o passe do
nível sem o background (mas vazio, ver §3).

**Fix 1 — `com.c`, `COMPBG` (default ON).** Se o último alvo que recebeu
geometria é o mesmo onde o objeto de background foi desenhado (`g_scn_pdraw`,
o fit perspectivo "eye-inside"), o composite amostra o **primeiro** alvo de
cena do present. `COMPSRC` continua sobrepondo; `COMPBG=0` volta ao antigo.

```
[comp] present=657 composite source: rt26 (last_scn_rt=rt27 is the background target) COMPBG
[comp] present=657 idx=66 nv=3 pt=5 stride=24 tex=26 ...
```

## 3. Elo 2 — o heightfield não escreve no alvo (RTDUMP/RTIMG, PC28 × PC29)

`PC28` = Fix 1 sozinho (depth constante). Lido **de dentro do alvo**:

```
rt26@760 (32 draws, 32768 tris): distinct=100 nonuniform=2113/57600 (3,7%) mean=(7,2,7,5,8,3)
rt27@760 (33 draws, 33268 tris): distinct=312 nonuniform=57599/57600 (100%) mean=(151,8,159,2,175,4)
```

`PC29` = Fix 1 + `SCNDEPTH` default ON:

```
rt26@760: distinct=171 nonuniform=11754/57600 (20,4%) mean=(41,6,43,7,48,0) bbox=[104,8..1168,704]
frame_0760.png: 185 cores, 79,6% preto
```

⇒ a profundidade real + far clear **quintuplica** a tinta no alvo do nível
(3,7% → 20,4%) — é um ganho real e medido, mas não fecha o quadro.

**Causa nomeada:** o caminho `SCNDEPTH` (far clear por `(present,target)` +
`z = 2*z_d3d - w`) só era ligado quando `CAMREAL=1`
(`g_scn_zdepth = camreal ? 1 : scn_depth_on()`), e `SCNDEPTH` era OFF por
default. Foi por isso que o A/B de PC22 (`SCNDEPTH=1`) saiu **byte-idêntico** a
PC19: naquele A/B o composite ainda amostrava o rt27 (céu), então o que mudou
dentro do rt26 não aparecia na tela — o A/B estava cego, não errado.

**Fix 2 — `com.c`, `scn_depth_on()` default ON.** `SCNDEPTH=0` restaura o
caminho de profundidade constante.

## 4. Elo 3 — framing do passe (nomeado, NÃO fechado)

* Os 32 draws do heightfield compartilham **uma** declaração (`0x30016a70` /
  `0x30014480`, conforme a rodada) e a câmera é recalculada **por draw** com a
  união prefixo dos bboxes ⇒ cada chunk é enquadrado por uma câmera diferente.
  Medido em PC29: rt26 com 20,4% de tinta em **bandas diagonais** (as bandas são
  os chunks com câmeras diferentes).
* `SCNUNION=3` (novo, default quando existe background): uma câmera por present
  = união **do nível** da passada anterior, com o background excluído
  (`[scnlvl] level union (bg decl 0x300029c0 excluded) mn=(0 113,9 0) mx=(512 217 512)`).
  Resultado: **pior** — 7,5% de tinta (PC32), blocos soltos.
* **Controle PC23** (câmera injetada, proibida para o gate): `CAMLOOK=1
  CAMSHADE=2 CAMEYE=700,-600,700 CAMAT=256,-160,256` com a MESMA config → 66
  draws, **6.001 cores, 0% preto, terreno visível**. Prova que o pipeline
  desenha o nível quando a câmera é uma perspectiva coerente.

⇒ o que falta para o gate é a **pose/câmera do passe de cena**, não o composite.
O caminho do jogo não dá essa pose hoje nesta topologia (medido em PC26:
`PCOWORLD + PLPMODE=0` deixa o RenderView **finito e correto** — basis
`0.7071/0.3666/0.6046`, olho `254,29 -158,48 254,29`, `ok=1` — mas o nível cai
para **2 draws** porque o modo 6 aponta a câmera para a **origem** e o frustum
descarta o terreno; e o olho do PLMTX=12 fica em `y=-158`, **abaixo** do
terreno, que ocupa `y 113,9..217`).

## 5. O que NÃO é o elo (descartado por medição)

| hipótese | medição | veredicto |
|---|---|---|
| "o raster do terreno não deixa pixel" (afirmação herdada) | `[tri]` 760: `draw#1 rt=26 nt=1365 gt1px=1365 sum_px=220.058` (24% da tela), `v0` dentro do NDC | **falso**: a geometria chega e a área NDC existe; o fragmento é que cai |
| viewport/uv do composite | `sum_px=1.843.200` = 2 telas exatas; back buffer == alvo (0,57%) | **não é** |
| "backdrop por cima no back buffer" | o backdrop é desenhado **dentro do rt27** (`draw#65 rt=27`), o back buffer só recebe o composite | **não é**; é "backdrop por cima DENTRO do alvo" |
| depth como diferencial (PC22) | byte-idêntico a PC19 | **A/B cego**: só muda o rt26, que não era o alvo amostrado |
| câmera do jogo resolve sozinha | PC26: pose finita e correta, `draws=2` | **não**: o nível é descartado pelo frustum (câmera aponta para a origem, olho abaixo do terreno) |

## 6. Rodadas

| rodada | binário | delta de config | draws | rt26 (tinta) | PNG 760 | veredicto |
|---|---|---|---|---|---|---|
| PC19 | bfh-pc18 | PLACE+PCOBASE (fit) | 66 / 66037 | — | 317 cores (céu) | baseline |
| PC25 | bfh-pc25 | PCOWORLD+PLPMODE=0+CAMREAL=0 | — | — | — | **não executada** (receita pronta em `R_PC25.sh`; o build novo foi validado por PC26, mesmo binário) |
| PC26 | bfh-pc25 | PCOWORLD+PLPMODE=0+CAMREAL=1 | **2** | — | 2 cores | pose válida ⇒ frustum descarta o nível |
| PC27 | bfh-pc25 | PC19 + `COMPSRC=26` | 66 / 66037 | — | 113 cores, 96,3% preto | alvo importa; rt26 vazio |
| PC28 | bfh-pc26b | Fix 1 (COMPBG) + RTDUMP/RTIMG | 66 / 66037 | 3,7% | 113 cores (= rt26) | composite 1:1 provado |
| PC29 | bfh-pc28b | Fix 1 + Fix 2 (depth) + RTDUMP | 66 / 66037 | 20,4% | 185 cores, 79,6% preto | depth é ganho real |
| PC30 | bfh-pc28b | + `SCNUNION=2` | 66 / 66037 | 0,5% | 51 cores | união com o background = pior |
| PC31 | bfh-pc31 | Fix 1+2 + `SCNUNION=3` (união do nível) | 66 / 66037 | 20,4% | 185 cores | idêntico a PC29 (uni=3 não pegou: latch) |
| PC32 | bfh-pc31 | idem, latch corrigido | 66 / 66037 | 7,5% | 148 cores, 92,5% preto | 1 câmera = pior sem resolver o fragmento |

\* PC25 não chegou ao nível na janela (o load atrasou); o que ela valida é o
link/build — hole profile idêntico ao `/tmp/bfh-pc18` (102 indefinidos / 28 de
módulo, diff vazio).

**Invariantes em todas as rodadas com 66 draws:** `draws=66 tris=66037`
sustentado em 740/760/780, `0 crash` (`rc=124` = timeout do `CLIT`),
`host faults = 10` (limite do gate: 5.000), `CAMCOPY/CAMLOOK/CAMV2` OFF.

## 7. Reprodução

```bash
# 1) objetos auxiliares (a limpeza de /tmp tinha apagado /tmp/rdxrt, swfobj, dpobj)
./rebuild_objs.sh        # all2→/tmp/bfhobj4, rdx→/tmp/rdxobj, swf→/tmp/swfobj,
                         # dpjt→/tmp/dpobj_dpjt, rdxrt (fntab/impargs/modinfo)
                         # OBS: o build também precisa de gen/all2/{fntab,impargs}.c
                         # compilados em /tmp/bfhrt4/ (g_fn_*, g_imp*) e dos renames
                         # sub_0093f3ce/sub_701f6c0b/sub_701f6d98 (objcopy).
# 2) link
RT=/tmp/bfhrt4 RDXOBJ=/tmp/rdxobj SWFOBJ=/tmp/swfobj DPOBJ=/tmp/dpobj_dpjt \
  OUT=/tmp/bfh-pc31 ./build_f3d.sh
# 3) rodadas
./R_PC27.sh   # A/B do alvo (COMPSRC=26)
./R_PC28.sh   # Fix 1 + RTDUMP/RTIMG (conteúdo de rt26/rt27)
./R_PC29.sh   # Fix 1 + Fix 2 (gate candidato)
./R_PC31.sh   # + SCNUNION=3 (união do nível)
```

Knobs: `CENSUS`, `TRIDBG`, `RTDUMP`, `RTIMG`, `COMPDBG`, `SCNLOGL`, `DRAWLOG`,
`GATE`, `CW`, `SCNUNION`, `SCNDEPTH`, `COMPSRC`, `COMPBG`, `LR/LRAT/PLACE/
PCOBASE/PCOWORLD/PLPMODE/CAMREAL`.

## 8. Artefatos

* `com.c.diff.t_f6fa51c0` — os dois fixes (+ o `SCNUNION=3`) contra o `com.c` vivo.
* PNGs: `/tmp/matchPC27|PC28|PC29|PC30|PC31|PC32/` (`frame_0760.png`,
  `rt26_0760.png`, `rt27_0760.png`).
* Logs: `/tmp/PC25_run.out` … `/tmp/PC32_run.out`, `/tmp/PC*_client.log`.
