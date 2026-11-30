# t_558d87cd — câmera do passe de cena: UMA view por present, derivada do JOGO

Estado: **gate de draws/tris fechado** (66 draws / 66037 tris sustentados) e a
cena passa a ser desenhada com UMA câmera só (fim do fit por chunk → bandas).
O que restou medido abaixo.

## 1. Correção da premissa do card anterior (t_f6fa51c0)

O card anterior atribuiu os "66 draws" ao caminho `PLACE+PCOBASE` e o "2 draws"
ao modo 6. **Medido: as rodadas `PLACE+PCOBASE` (PC19/PC28/PC29) NUNCA
instalaram câmera nenhuma.** O bloco `PCOBASE` aceitava como "base" um objeto
que não compõe (`vt=0x00e9d934`, `vt[0x78]=0x008ae58a`) pelo heurístico frouxo
`0xcf0000..0xf00000`; em seguida o guard `vt != 0xe06254 && vt != 0xe06444`
recusava o install:

```
[lr]   PCOBASE: base do PCO 2b90a2c0 vt=00e9d934 vt[0x78]=008ae58a
[lr]   PCOBASE: alvo = base 2b90a2c0 (vt 0xe06444/derivada)
[lr]   SEM PCO REAL -> NAO instala alvo          <-- PC29 (rodada dita "gate")
```

Ou seja: os 66 draws da PC29 são o render **default** do jogo, sem câmera
tocada; e o passe inerte usava o fit por bbox (16 chunks × 16 câmeras = bandas).
Fix: `PCOBASE` agora só troca para a base quando `vt[0x78]==0x92b8d3` (a que
compõe); senão fica a INTERFACE, que É PCO real (`vt 0xe06254`).

## 2. O modo 6 derruba o nível, e não é o frustum

Com o install de verdade (`PCOWORLD`, base `vt[0x78]=0x92b8d3`), o nível cai
para 2–4 draws **independente da pose**:

| rodada | pose do modo 6 | `cam+0x9c` | draws em 740/760 |
|---|---|---|---|
| PC33 | órbita colapsada (up=0,1,0 ∥ forward) | −1 | 2 |
| PC34 | olho (35, 323, 35) → alvo (256,165,256), up=0,1,0 | −1 | 2 |
| PC35 | olho (28, 302, 28) → alvo, up=0,1,0 | −1 | 2–4 |
| PC36 | idem PC35 | **0 (PLNOCACHE)** | 2–4 |

⇒ o que derruba o nível é o **install do FreeCamera em modo 6** (setMode /
cam+0x34=B / cam+0x19c), não o enquadramento nem o far. `cam+0x9c` não é o
diferencial (PC36).

## 3. Semântica do controlador (lida no corpo liftado de 0x750da2)

`0x750da2(ctrl, t)` monta `camera+0x11c` (uma view). É uma **órbita**:
`olho = alvo(ctrl+0x310) + dist·norm(−ctrl+0x2f0)`, com `up` **fixo (0,1,0)**
dentro do corpo (ignora `ctrl`), e `dist` = `ctrl+0x2fc` suavizado para
`ctrl+0x31c`; o destino vem de `[alvo]->vt[0x8c]()` = **3,0** (câmera de hero)
e o ramo `t>0` assenta em ~5,5 (constante interna 0xd2b088), **vencendo
`ctrl+0x31c`**. Consequências medidas:
* olhar reto para baixo é **singular** (up ∥ forward) → matriz degenerada
  (PC33: `cam+11c = 1 0 0 0 / 0 1 0 0 / 0 -1 0 0 / 0 0 0 1`);
* `PLDIST` via setMode/`t>0` não pega (PC39: `cam+11c` row3 ≈ alvo, dist ≈5,5).

## 4. Caminho novo: CAMSNAP + CAMGAME (uma câmera por present)

Sem chamar `setMode` e sem tocar `cam+0x34/+0x9c` — o caminho de render/culling
do jogo fica intacto e o nível segue com 66 draws.

* `CAMSNAP=2` (harness): pose do PCO — `PLAT` (alvo), `PLEYE` (direção do olho),
  `PLDIST` (raio) — e a view é montada com a MESMA convenção do `0x850ef1` do
  jogo (medida: `r=norm(f×up)`, `u=f×r`, linhas `[r;u;f;t]`, `t=−eye·axis`).
  `CAMSNAP=1` dirige o compositor do jogo (0x750da2, t=0) — mas ele colapsa o
  olho no alvo, então o gate usa o modo 2.
* `CAMGAME=1` (com.c): o passe de cena usa ESSA única view para todos os draws
  inertes, em vez de `scn_matrix` (fit por bbox).
* `CAMZFAR=4000` / `CAMFOV`: a projeção usa o far que contém o nível — o
  RenderView do jogo carrega `zf=14,84` (close-up de hero) e cortaria tudo.

`CAMCOPY`/`CAMLOOK` seguem **OFF**.

## 5. Gate medido

**PC41** (`R_PC41.sh`, CAMSNAP=2, PLEYE=1,-0.6,1 PLAT=256,165,256 PLDIST=350):
```
[census] present 760: draws=66 shader=0 ff=66 ui=0 lines=0 rt=65 tris=66037
```
* draws=66 / tris=66037 **sustentados** em 740 e 760 (drawlog #1..#66);
* 0 crash (rc=124 = timeout do CLIT), 10 linhas `[fatal]` (host faults baixos);
* `cam+11c` (view) finita e coerente (olho 28,302,28 → alvo 256,165,256);
* rt26 com 14,2% de cobertura — mas cor chapada (o passe inerte não tem
  material); precisa de `CAMSHADE` para o relevo aparecer.

**PC42** (idem + `CAMSHADE=2`, overview a 45°: PLEYE=1,-1,1 PLDIST=450):
```
[census] present 760: draws=66 shader=0 ff=66 ui=0 lines=0 rt=65 tris=66037
frame_0760: 6916 cores, 0% preto, lum_sd=38.9, |dL/dx|=0.31, tons de relevo
            (verde 51,60,44 / ocre 72,75,62 / 47,58,41)  = TERRENO reconhecivel
rt26 (COMPBG) 6,4% de cobertura de relevo; rt27 carrega o frame composto
```
* `draws=66 / tris=66037` em 740 e 760;
* 0 crash (`rc=124` = timeout do CLIT), 10 linhas `[fatal]` no run inteiro;
* `CAMSNAP(2) view`: olho (−3,8 424,8 −3,8) → alvo (256 165 256), up (0,1,0),
  `cam+11c` finita e ortogonal (conferida: `r=(-0.7071,0,0.7071)`,
  `f=(0.5774,-0.5774,0.5774)`, `t=(0,343.7,249.7,1)`);
* artefatos nesta pasta: `PC42_frame_0760_terreno.png` (gate),
  `PC42_rt26_0760.png`, `PC42_rt27_0760.png`, e `PC41_frame_0760_sem_shade.png`
  (o A/B sem CAMSHADE, cor chapada).

Observação de honestidade: os chunks **próximos** (bbox 0..128) ainda projetam
fora do frustum (ndc y 1.0..2.4) porque a câmera olha por cima do alvo a 35°;
os chunks médios/afastados caem dentro de [−1,1] e são os que aparecem no
frame. Um enquadramento que pegue o nível inteiro precisa de mais raio/altura
(CAMFOV/PLDIST) — não afeta os draws (66) nem o raster.


## 6. Build (armadilha)

`build_f3d.sh` usa `DPOBJ=/tmp/dpobj` por default, e esse diretório tem shards
**stub** do dice_py (`sub_7088df30` = 0xdd0 bytes em vez de 0xef96). Linkar com
ele gera um binário que morre no boot em `by_name` lendo o magic ELF como
ponteiro (`addr=0x10102464c457f`). **Todo build desta árvore precisa de**
`DPOBJ=/tmp/dpobj_dpjt`.
