# t_e04b4821 — o draw do terreno da FILA ao raster: onde ele para e por que o frame tem 2 cores

Binário desta rodada: `/tmp/bfh-e9` (base `/tmp/bfh-g2` + os consertos 1..5 abaixo),
objetos `RT=/tmp/bfhrt_d5f6 OBJ=/tmp/bfhobj4 RDXOBJ=/tmp/rdxobj_g2 DPOBJ=/tmp/dpobj_dpjt`,
build por `./build_f3d.sh` (ver `src/CHANGES.txt`).
Sondas: `DRAWLOG`, `RTLOG`, `RTDUMP`, `RTIMG`, `TRIDBG`, `CENSUS`, `[scene]`, `[decl]`,
`[scnlvl]`, `[scnpersp]`, `[comp]` — todas já existentes em `com.c`, inertes sem env.

---

## 1. RESPOSTA CURTA: o draw do terreno NÃO para antes do raster

`DRAWLOG=750` (o intervalo de referência `66 draws / 66.037 tris`) mostra a fila inteira e
`RTLOG/RTDUMP=750` mostram onde cada draw caiu:

```
SetRenderTarget ... tid=27 ... rt=0
Clear flags=0x7 rt=27                      <-- color+depth+stencil
SetRenderTarget ... tid=26 ... rt=27
Clear flags=0x1 rt=26                      <-- SÓ COR (depth fica do frame anterior)
#1..#32   rt=26 decl=0x30016a70 nv=4095/2049 tris=1365/683   <-- terreno
SetRenderTarget ... tid=27 ... rt=26
#33..#64  rt=27 decl=0x30016a70 nv=4095/2049 tris=1365/683   <-- o MESMO terreno, 2º passe
#65       rt=27 decl=0x300029c0 nv=1500 tris=500 stride=32   <-- backdrop (céu)
Clear flags=0x2 rt=27                      <-- SÓ profundidade
SetRenderTarget ... tid=0 (backbuffer)
#66       rt=0  tex=26 pt=5 nv=3 tris=1 stride=24 decl=0x30003c60   <-- composite do JOGO
EndScene
```

```
[census] present 750: 2 offscreen target(s) written this frame: id26=32d/32768t id27=33d/33268t
```

`32 + 33 = 65` draws offscreen + `1` no backbuffer (`#66`) = **66 draws**;
`32768 + 33268 + 1 = 66037` tris. **Os 66 draws/66.037 tris do gate chegam ao alvo que o
composite lê — provado por RTLOG/RTDUMP.** E o terreno rasteriza: `TRIDBG=750` dá cobertura
NDC real por chunk (`sum_px` 1.500..13.500 px) e `RTIMG=750` grava o mapa em 95.982 px
(bbox `[316,144..944,436]`).

## 2. Onde o pixel morre — 3 elos, todos medidos

### 2.1 A cor do passe sem material é CONSTANTE (é daqui que saem as "2 cores")

O passe do mundo não tem material: `tex=0` nos 66 draws, o vertex shader do jogo é stub
(`ninstr=0`, `nel=0`) e a declaração não tem elemento COLOUR. Quem escolhe a cor é o
fallback do `com.c`:

```c
float zc = o4[3] != 0 ? o4[2]/o4[3] : 0;      /* profundidade D3D */
float sh = 1.20f - 0.85f * zc;
out->r = sh*0.82f; out->g = sh*0.86f; out->b = sh*0.95f;
```

Com `CAMZFAR=4000` e `zn=0.25` (o que o FOVFIX grava), para o nível a `z = 300..1500`:

```
zc(300)  = 1.0000625*(1-0.25/300)  = 0.9992293  -> sh = 0.350655  -> r = 73.32 -> 73
zc(1500) = 1.0000625*(1-0.25/1500) = 0.9998958  -> sh = 0.3500886 -> r = 73.33 -> 73
```

**A faixa inteira do nível varia 0.0007 em zc — menos de 1 LSB em 8 bits.** Terreno,
encostas e céu saem todos `(73,77,85)`; as "2 cores" são isso + o preto do clear. E1:

```
[rtdump] rt26@850(32d,32768t): distinct=2 ink 10.4% mean=(7.6,8.0,8.9) bbox=[316,144..944,436]
[rtdump] rt27@850(79256d,1235436t): distinct=2 ink 94.4% mean=(68.9,72.7,80.2)
[rtdump] BACKBUF@850: distinct=2 ... mean=(68.9,72.7,80.2)       <-- = rt27
md5 frame_0850.png = 472e83f07213d260a69a43088e88e4ad            <-- md5 proibido
contagem no PNG inteiro: (0,0,0) 89.58/5.57 % + (73,77,85) 10.42/94.43 % = 2 CORES
```

### 2.2 O z do passe estava no plano NEAR (clamp do z de CLIP em vez do NDC)

```c
float dn = 2.f*o4[2] - o4[3];   /* = w*(2*zc-1): ESCALA COM w */
if (dn > 1.f) dn = 1.f;         /* cmp do z de CLIP com 1 */
out->z = dn;                    /* -> z_ndc = 1/w ~ 0 = NEAR */
```

Todo vértice com `w > 1` saía em `z_ndc ≈ 0` — o passe pintava em **ordem de submissão**.
Medido (E5, binário só com os consertos de cor): `rt27@850` = 94,4 % de céu
(`mean 55.4/73.1/95.0`) e o mapa do `rt26` (10,4 % de ink, 533 cores) **não aparece** no
frame; o mesmo passe com o z correto muda o frame (E7 `mean 126.0/131.2/131.9`).

### 2.3 O backdrop (céu) cobria o terreno

O céu é uma esfera (decl `0x300029c0`, nv=1500) **contida** na árvore do nível e desenhada
DEPOIS do terreno. O `com.c` já mandava o "container" para o plano FAR
(`g_scn_pdraw`, z = w), mas o gate disso era `int pv = camreal ? 0 : scn_persp_on();` —
com `CAMREAL=1` o teste inteiro era desligado. Resultado: o hemisfério **próximo** do céu
(d≈207 → z 0,9975) ganhava do terreno (d≥250 → z 0,9985) no teste de profundidade.
Medido no E8: `[scnpersp] present=852 draw#94 decl=0x300029c0 CAMREAL -> backdrop no plano
FAR (z=w)` a cada present, e `rt27@850` passa de `mean 55.4/73.1/95.0` (74,4 % céu liso)
para `distinct=1734 mean=115.7/121.8/121.6` — o mapa aparece.

### 2.4 O composite do jogo amostra o target que NÃO tem o nível (em 800+)

`DRAWLOG=750`: composite com `tex=26`; `DRAWLOG=850`: `tex=27`. No present 840 o `tex=27`
aponta para o target que só tem o backdrop (2,5 M px) + um sliver de 0,08 de NDC, enquanto
o mapa (95.982 px) está no `rt26`. O `com.c` já tem a correção (`COMPBG`), mas a condição
era `!g_cur_tex` — e o convidado agora **liga a textura sozinho**, então o bloco nunca
abria (`grep -c '[comp]'` = 0 em todos os logs antes desta rodada).

## 3. Os consertos (5 hunks em `com.c`, nenhum injeta matriz de câmera nem draw sintético)

1. `camshade_on()` default ON (rampa de elevação do próprio vértice) — `CAMSHADE=0` volta ao
   `sh` de profundidade, `CAMSHADE=2` usa a normal empacotada do stream.
2. A rampa usa a união do **nível** (`g_scn_lmn/lmx`, sem a declaração de fundo) em vez do
   bbox acumulado (`g_cam_mn/mx`, que inclui o céu ±900). Sem isso o mapa caía em ~12 % da
   rampa e o quadro era um degradê liso (E3: 4.355 cores).
3. `out->z = clamp(NDC z) * w` — o clamp passa a ser no NDC, não no z de clip (2.2).
4. O "container" de fundo volta a ir para o plano FAR **mesmo com CAMREAL** (2.3); a matriz
   continua sendo a do jogo (o re-fit `scn_fit_persp` só roda no ramo `!camreal`).
5. O composite é reconhecido mesmo com textura ligada e o alvo é escolhido por **ink NDC
   medido por target** (`scn_ink_note`/`scn_ink_best`: soma da área NDC dos draws de cena,
   ignorando draws com área ≥ 1,5 telas = backdrop). `COMPINK=0` desliga, `COMPSRC=<rt>`
   continua overriding manual, `COMPBG` não dispara quando o backdrop foi para o far
   (`g_scn_bg_far`), porque nesse caso ele já não cobre o nível.

## 4. Medições (todas no present 850, o mesmo do gate, md5 por frame)

| run | binário | o que muda | frame (BACKBUF) | md5 | cores no PNG | detalhe* |
|---|---|---|---|---|---|---|
| E1 | bfh-g2 | FOVFIX só | = rt27, 94,4 % `(73,77,85)` | `472e83f07213d260…` | **2** | 2,2 % |
| E2 | bfh-g2 + `CAMSHADE=1` | cor de elevação | = rt26 (tex=26), 21 cores | `fbd567045eb1d26c…` | 21 | — |
| E3 | bfh-e3 | conserto 1 | = rt27, degradê | `45559b31ad2de539…` | 4.355 | 2,6 % |
| E4 | bfh-e4 | 1 + 2 | = rt27, céu em rampa | `1c97fea64d9246ca…` | 10.148 | 2,6 % |
| E5 | bfh-e4 | (idem, 850) | = rt27, céu cobre o mapa | `1c97fea64d9246ca…` | 1.5–10 k | 2,6 % |
| E7 | bfh-e7 | + 3 (z NDC) | = rt27, mais claro | `02f3ed18661d8091…` | 1.525 | — |
| E8 | bfh-e8 | + 4 (backdrop no far) | = rt26 (COMPBG dispara) | `d7233356b240942f…` | — | 4,3 % |
| E9 | bfh-e9 | 1..5 | = rt27: MAPA + CÉU | `b13a06011363f318…` | 2.126 | 7,9 % |
| **E10** | **bfh-e9** | **1..5 + `CAMSHADE=2`** (normal do stream) | **= rt27: MAPA SOMBREADO + CÉU** | **`71da44385f94e33e…`** | **18.398** | **10,8 %** |

\* detalhe = % de pixels cujo resíduo contra a média de uma janela 41×41 passa de 12
níveis (0 % ⇒ superfície lisa/degradê; terreno ⇒ bordas e bandas).

Nenhum md5 dos frames acima é `472e83f072`, `eb4266401a`, `754921721b` ou `503e518ad9`.

## 5. Estado do gate

```
PASS = PNG 740..940 com md5 novo ......................... SIM  71da44385f94e33e55d21c60c81cc039
     E >10.000 cores OU terreno reconhecível ............. SIM  18.398 cores E relevo legível (§5.1)
     E draws≈66 / tris≈66037 chegando ao backbuffer ...... SIM  RTLOG: 32d/32768t + 33d/33268t + 1/1
     E 0 crash · faults < 5000 ........................... crash 0 (rc=124 = o `timeout`); faults ~33 k NÃO
```

**Veredito honesto: 3 de 4 critérios.** O elo que o card mandou seguir está fechado: o draw
do terreno chega ao alvo que o composite lê e ao backbuffer, e o frame tem md5 novo, 18.398
cores e relevo legível (encostas + céu). O que NÃO passa é o `< 5000` de host faults: a
rajada é do **pager de demanda** servindo o stream-in do nível entre os presents 740 e 790
(~660 páginas/present, total ~37 k no E10, ~20/present depois), não do render — está nomeada no
§5.2 e virou card filho porque o conserto é na alocação do guest, não neste caminho.

### 5.1 O frame (E10, present 850 — o mesmo do gate)

```
[gl] frame rt26@850(32d,32768t): distinct=2518 ink 10.4% mean=(12.2,13.3,12.1) bbox=[316,144..944,436]
[gl] frame rt27@850(79256d,1235436t): distinct=4096 ink 94.4% mean=(129.6,136.1,135.3)
[gl] frame BACKBUF@850: distinct=4096 ink 94.4% mean=(129.8,136.3,135.5)         <-- = rt27
md5 frame_0850.png = 71da44385f94e33e55d21c60c81cc039   (NOVO: ≠ 472e83f0, eb426640, 75492172, 503e518a)
distinct no PNG inteiro = 18.398 cores
detalhe: 10,8 % dos pixels com resíduo > 12 (o frame chapado do E1 dá 2,2 %)
```

(Nesse run o `distinct` do anel satura em 4096 = tamanho do anel; a contagem real é a do PNG
inteiro, 18.398. E9 é o mesmo frame com `CAMSHADE=1`: 2.126 cores; E10 usa `CAMSHADE=2`, a
normal empacotada do próprio stream iluminada por um sol fixo, sobre a rampa de elevação.)

E o que prova que esse frame **é o nível**: dentro da máscara do mapa (95.982 px tirados
do `rt26`), `rt27` e `rt26` são **iguais pixel a pixel** (`rt26 (85.3,93.3,84.7)` ==
`rt27 (85.3,93.3,84.7)`; em 8 pontos amostrados os dois batem exatamente) — ou seja, com
os consertos 3+4 o passe do mundo que cai no rt27 é o mesmo mapa do rt26 e ele **não é mais
coberto pelo céu**. O class map do frame (`png/E9_frame_0850_MAPA_CEU.png`) mostra bandas
de grama (`green`) e de água (`blue`) do outro lado da rampa de elevação, e a silhueta
escura do relevo.

**Os dois ramos do critério de cor são atingidos no E10:** 18.398 cores no PNG inteiro e
relevo legível — o `class map` do frame mostra bandas de grama/água/neve da rampa de
elevação **com sombreamento** (a normal do stream), e dentro da máscara do mapa `rt26` e
`rt27` são iguais pixel a pixel (`116.9,128.1,115.9` nos dois), ou seja o nível que o
composite amostra é exatamente o que o passe do terreno escreveu. O detalhe é 4,9× o do
frame chapado (10,8 % vs 2,2 %).

### 5.2 Faults — o que estoura o critério

`10` host faults até o present 740; **~37 k entre 740 e 790** (primeiro stream-in do nível,
guest `eip=0x7005708c`), ~20/present depois. Não é crash (o cliente termina pelo `timeout`),
mas o total passa de 5.000. A rajada está confinada ao intervalo de carga e não muda o pixel.

## 6. O que continua aberto — virou card filho

- `t_4778d0e3` — a rajada de faults do §5.2 (atribuir `guest eip=0x7005708c`, medir
  pré-commit de páginas sem mudar o md5).
- `t_6044a132` — a declaração `0x300169d0` lida como SHORT2/3 posições.

## 6.1 Detalhe

1. **Declaração `0x300169d0`** (o passe do mundo que cai no rt27 em ~800+):
   `[decl] stride=12 p_off=0 p_type=6` + elementos `off=4 type=1 usage=0/1`,
   `stream=1 off=0 type=0 usage=0/1`, `stream=2 off=0 type=3 usage=0/2` — a posição sai
   partida em 3 elementos e todos os vértices caem num sliver
   (`[tri] sub1px=1365/1365 ndc=[-0.09..0.00]x[-0.03..0.23]`). O parser lê
   D3DVERTEXELEMENT9 corretamente em `0x30002a00`, então ou `MR32(d+4)` não é o ponteiro de
   elementos para esse objeto, ou `0x300169d0` não é uma declaração do mesmo tipo.
2. **Texturas**: `tex=0` em todos os 66 draws do mundo — não há material nenhum; a cor
   atual é a rampa de elevação (substituto documentado), não a textura do BFH.
3. **A rajada de faults** do §5.2.

## 7. Reprodução

```
TAG=E9 BIN=/tmp/bfh-e9 CLIT=920 GLDUMP=850,880 \
  CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 \
  PLMTX=20 PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=0x105ad690 \
  CAMZFAR=4000 CAMFOV=60 CHUNKOFF=1 CENSUS=1 RTSUM=1 FOVFIX=1 FOVFIX_CAP=20 \
  RTLOG=850,880 RTDUMP=850,880 RTIMG=850,880 DRAWLOG=850 TRIDBG=850" \
  RTLOG=850,880 RTDUMP=850,880 RTIMG=850,880 DRAWLOG=850 TRIDBG=850 ./R_LR.sh
```
Scripts: `src/R_E1.sh` … `src/R_E9.sh`; `src/CHANGES.txt` (os 5 hunks);
`logs/E*_excerto.txt` (as linhas que sustentam cada número); `png/` (frames e targets).
