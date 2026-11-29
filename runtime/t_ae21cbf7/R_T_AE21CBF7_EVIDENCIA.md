# t_ae21cbf7 — o frame 402+ mostra o MAPA? Câmera, materiais e entidades

Medições feitas neste card sobre o caminho XL7 (join antes da carga, `LOADCLK=1`,
`FORCEJOIN_SRV2=0`), com o binário `/tmp/bfh-cam9` (base XL4 + sondas novas).

## Veredito curto

- **Gate NÃO fechado pelos critérios do card** (cores 4.066 < 10.000 e os 66 draws
  são 32 chunks de UMA malha, não 30 objetos distintos).
- **Mas o "objeto low-poly" foi explicado e substituído**: o passe do mundo agora
  usa uma câmera perspectiva com o **fov/planos do próprio jogo** e é iluminado
  pela **normal empacotada que o jogo envia no stream**. O PNG mudou de
  `b3293d9b…` (303 cores, 0 % de estrutura) para um frame novo com ~4.000 cores
  e 14,6 % de tinta de terreno.
- O elo que faltava foi **nomeado com endereço**: o passe do mundo do BFH recebe
  `mWorld`/`mView`/`mProj` **uma vez por frame** em `0x7004477d`, e `mView` é a
  **identidade** — o passe não tem câmera. E os 32 chunks do terreno são
  desenhados **todos na mesma bbox local (0..128)**; o offset por chunk não chega
  ao device.

## 1. O que os 66 draws do nível realmente são (medido)

`[census] present 1400: draws=66 shader=0 ff=66 ui=0 rt=65 tris=66037`

- Todos os draws de cena vão para **rt26/rt27**, `eip=0x7001e3e9`
  (`DrawIndexedPrimitive` submetido pelo RendDX9 liftado), `tex=0`,
  `vs` vinculado mas `nel=0` (o programa é o stub vazio → caminho inerte).
- Declaração `0x30016a70` (era `0x30014480` no presente 700), **stride 24**,
  elemento POSITION0 empacotado.
- Stream cru (dump `VBFILE`, /tmp/vb_400_1.bin, 4095 vértices × 24 B):
  - byte0 = fração de x (sempre 0 nos dados), byte1 = **int x 0..128**
  - byte2 = **int z 0..128**, byte3 = fração de z
  - float @+4 = **altura × 256** (113,9 … 194,9 no mapa)
  - @+8..+20 = zero
  - dword @+20 = **normal empacotada D3DCOLOR** (56 valores distintos;
    identidade = `0xff7ffe7f` = (0,498, 0,996, 0,498))
- **Os 32 draws do mundo têm a MESMA bbox local** `mn=(0 113.9 0) mx=(128 … 128)`
  (`[scnbb]` present 1500, um por draw). Ou seja: os chunks estão **empilhados na
  origem**; só a altura máxima cresce (138 → 162 → 189 → 194,9). O *offset de
  cada chunk* não viaja no stream nem em nenhuma matriz por draw.

## 2. As matrizes do JOGO para esse passe (é o que o card pede no item 1)

Sonda nova `FXMATALL=<presents>` (com.c, caso `SetMatrix` do `fx_dispatch`).
No presente do nível, **exatamente 3 SetMatrix por frame**, site `0x7004477d`
(dentro de `sub_70003521`, o dispatcher de parâmetros do RendDX9 liftado — o
mesmo `call` que o walk de renderables faz em `0x101262a4` com `push [R+0x4c]`):

```
present=1400 "mWorld" site=0x7004477d: 1 0 0 0  0 -1 -8.74e-08 0  0 8.74e-08 -1 0  0 0 0.02 1
present=1400 "mView"  site=0x7004477d: 1 0 0 0  0 1 0 0  0 0 1 0  0 0 0 1
present=1400 "mProj"  site=0x7004477d: 0.0025 0 0 0  0 0.0033333 0 0  0 0 0.005 0  0 0 -5e-05 1
```

Interpretação medida (não inferida): `mView` = **identidade**, `mProj` = **ortográfica
de ±400 × ±300 × ±200**, `mWorld` = espelho/conversão de sistema (Y e Z negados).
**O passe do mundo do BFH não tem câmera** — é um passe ortográfico de overview
(tela de carga/prévia), não a câmera do jogador. Usar essas matrizes é o "frame
do jogo" deste passo: knob `CAMFX=1` (default OFF).

## 3. Inventário dos RenderView (item 1: "quem popula a view/projeção")

Varredura de heap por vt `0x7035c304` (5 instâncias) — sonda `CAMDUMP`:

| objeto | mode +18 | fov +24 | zn +28 | zf +2c | basis +3c | olho +6c |
|---|---|---|---|---|---|---|
| `0x105ad690` | 0 | 0.0 | 0.25 | 18 | **NaN** | (0,0,0) |
| `0x105adeb0` | 0 | 1.0472 | 0.01 | 1000 | identidade | (0,0,0) |
| `0x10904650` | 0 | 0.82 | 0.16 | 14.84 | **NaN** | (0,0,0) |
| `0x10a3c650` | **1** | 1.0472 (60°) | 0.01 | 200 | (1,0,0)(0,-1,0)(0,0,-1) | (0,0,0.02) |
| `0x112d5680` | 0 | 1.0 | 0.01 | 10 | identidade | (0,0,0) |

Quem chama o quê (RPROBE, contagens do log CAM1A):

- O **passe do mundo lê** `this=0x105ad690` — o RenderView de **pose NaN**
  (`vt+0x6c view` e `vt+0x84 view*proj`, centenas de chamadas).
- Quem **escreve** um RenderView é o código do exe: `0x9cecc2` (mode=1),
  `0x9ced01` (+0x34 = 800), `0x9ced16` (+0x38 = 600), `0x9cf02e` (+0x3c basis,
  argumento = ponteiro de pilha `0x5feea3c`) — todos com `this=0x10a3c650`
  (**viewport 800×600**), ~500 chamadas cada. O jogo configura a câmera nesse
  objeto, e o passe do mundo lê **outro**.
- `Renderer 0x1059dd40` (vt `0x702ea0ec`) recebe `0x1bb97840` via `vt+0x50/0x58`
  (fov 1.2, zn 0.01, zf 20).
- `[[0x1043d060]]` (o caminho do MATPROBE antigo) **não é** um renderer no
  presente do nível: contém `0x710df1c0`, cujo "vt" é `0x74736577` ("west" em
  ASCII). MATPROBE só vale nos frames de boot — corrigir isso era premissa de
  cards anteriores.

**Tentativa direta (CAM9)**: `CAMREAL=1 CAMRV=0x10a3c650` -> o passe passou a usar
o produto do RenderView que o exe configura. Medido no dump: `vt+0x6c` devolve
`1.299/1.732/1.00001` (uma PROJEÇÃO: cot(60°/2) e /aspecto), `vt+0x68` devolve a
IDENTIDADE e o produto tem a 4ª coluna quebrada (w=1 em tudo). Resultado do frame:
`md5 b2153937…`, **2 cores**, branco chapado — a matriz do RenderView não é uma
view e não projeta o mundo. Registrado como resultado negativo com endereço.

**Conclusão do item 1:** a câmera existe como objeto (`0x10a3c650`, configurada
pelo exe), mas **nenhum código escreve uma pose nela** neste caminho e o passe
lê um RenderView cuja pose é NaN. O próximo elo é a cadeia que deveria chamar
`RV vt+0x60 set +0x3c` com uma matriz de view real (hoje recebe um ponteiro de
pilha com a identidade) — depois do spawn/possess do jogador local.

## 4. Materiais (item 2): por que `mat=0` / `tex=0`

- `tex=0` em **todos** os 66 draws (`[drawlog]` presente 1400): `SetTexture`
  congela no presente 360; o passe do mundo não reenvia textura.
- `nel=0`: o programa do efeito é o stub `vs_3_0+END` (não há compilador HLSL no
  runtime), então nada mapeia elementos → o caminho é o inerte do host.
- O stream **não tem TEXCOORD**: `t_off=16, t_type=1` são o palpite do fallback
  (`t_missing`), e os bytes 8..19 são zero. Não há uv nem cor de vértice.
- O que **existe** de material no stream é a **normal empacotada** (@+20), e é ela
  que o knob `CAMSHADE=2` passa a usar como iluminação — dado do jogo, não
  invenção. `CAMSHADE=1` é o ramp de elevação (fallback explícito).
- `SetValue`/`SetRawValue` (o único canal que ainda poderia carregar um offset por
  chunk ou uma textura) é **descartado** pelo HLE: sonda nova `FXVALS=<presents>`
  loga nome + primeiros dwords em `fx_dispatch` casos 20 e 78.

## 5. Entidades do mapa (item 3)

Os 110 objetos vivos (42 spawners, 6 control points, 62 spawn points) e as 14
malhas de estrada **não aparecem** nos 66 draws: todos os draws de cena são a
mesma declaração (terreno), 32 chunks por target, empilhados na origem. Nenhuma
matriz por objeto chega ao device (`xform V=P=W=0`, `vsc=0`, `fx mat=3` por frame
= só `mWorld`/`mView`/`mProj`).

## 6. Knobs novos (todos default OFF, sem mudança de ABI)

| knob | efeito |
|---|---|
| `CAMDUMP=<presents>` | dump dos RenderView (campos + view/proj/produto) |
| `CAMRV=<hex>` | fixa o RenderView (pula a varredura de heap) |
| `CAMREAL=1` | usa o produto view*proj do RenderView no passe inerte |
| `CAMPOSE=<n>` | relê as matrizes a cada n presents |
| `FXMATALL=<presents>` | loga todo `SetMatrix` de efeito (nome + 16 floats) |
| `CAMFX=1` | usa `mProj*mView(*mWorld)` do jogo (a matriz real do passe) |
| `CAMFXORD=1` | inverte a ordem de multiplicação (convenção coluna-vetor) |
| `CAMLOOK=1` | **câmera perspectiva com o fov/zn/zf do RenderView** e olho derivado da geometria do mapa |
| `CAMEYE/CAMAT/CAMUP/CAMBACK/CAMFOV` | pose explícita |
| `CAMSHADE=1\|2` | ramp de elevação / **iluminação pela normal empacotada do stream** |
| `CAMNOFF=<off>` | offset do elemento de normal (default 20) |
| `FXVALS=<presents>` | loga `SetValue`/`SetRawValue` (nome + dwords) |
| `CAMBBR=<n>` | ignora vértices além de n da origem no bbox da câmera (tira o céu de r=960) |
| `CAMBBSMALL=1` | escolhe o bbox da declaração de menor diagonal (medido: não pegou) |
| `VBFILE` | dump agora chaveado por (decl, primeiro vértice) → vários chunks |

## 7. Frames (todos com draws=66 / tris=66037 e host faults=10)

| run | knobs | md5 | cores | tinta |
|---|---|---|---|---|
| baseline | — | `b3293d9b5825…` | 303 | 100 % (gradiente radial do céu) |
| CAM4 | `CAMLOOK=1 CAMSHADE=1` | `db6ad9a1c221…` | 4.066 | 14,6 % |
| **CAM6** | `CAMLOOK=1 CAMSHADE=2` (normal do jogo) | `806cb8a2c9aa…` | **12.646** | 14,6 % |
| CAM7 | + `CAMBBR=400` (só o terreno) | `1a6625ac6d79…` | 3.014 | 100 % (câmera dentro do tile) |
| **CAM8** | + `CAMUP=0,1,0 CAMEYE=64,-60,64 CAMAT=64,160,64` | **`8c7ef4e56791…`** | **26.584** | 100 % (relevo em 3D) |

`census` do CAM6 no presente 1400/1500: `draws=66 ff=66 ui=0 rt=65 tris=66037`,
`host faults=10`, saída `rc=124` (timeout do `CLIT`, **não** é crash).

Duas notas honestas:
- o frame com **12.646 cores** (CAM6) ainda enquadra o **objeto do céu** (bbox união
  ±960); ele passa o critério numérico de cores do gate, mas não "mostra o mapa".
- o frame que enquadra **só o terreno** (CAM7/CAM8) tem menos cores porque o tile
  tem 32 chunks empilhados — a imagem mostra o relevo de UM tile, não o mapa
  montado (item 3 acima).

## 8. Próximo elo (para o próximo card)

1. **Offset por chunk do terreno**: 32 draws com a mesma bbox 0..128. Onde ele
   morre: no device só chegam 3 matrizes/frame; o candidato seguinte é
   `SetValue`/`SetRawValue` (sonda `FXVALS` já entregue) e, se nada aparecer, o
   *vertex shader* ausente (`PosUnpack`/`StaticMesh.fx`), que empacota e desloca.
2. **Pose da câmera**: `RV 0x10a3c650` (viewport 800×600, fov 60°, zn 0.01,
   zf 200) recebe basis de `0x9cf02e` com um ponteiro de pilha identidade —
   instrumentar essa função e o chamador dela (quem deveria calcular a view a
   partir do PCO) é o caminho para a câmera do jogador.
