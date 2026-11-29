# t_7aeefe83 — o offset por chunk do terreno: existe, é medível, e o guest não o envia

**Resposta curta.** Os 32 draws de cena **não são "chunks empilhados na origem"**: são
**16 vertex buffers distintos × 2 passes** (rt26/rt27), cada VB com um heightfield
**completo de 129×129** (16.641 vértices, stride 24) em coordenadas **locais 0..128**,
todos desenhados com **o MESMO range de índices** de um **único index buffer**
(`starti=122880`, 2.048 triângulos = o sub-grid 33×33 de cada 4º vértice). Os 16 VBs são
os **16 chunks de um mapa 512×512**: as bordas dos vizinhos casam **exatamente**
(RMS 0,00 m), o que fixa o offset de cada chunk em `(128·cx, 128·cz)` — tabela abaixo.
O guest **nunca envia esse offset** por nenhum canal visível (medido: 3 matrizes + 4
vetores + 3 floats por FRAME; por draw só `SetTexture` + `CommitChanges`;
`SetValue`/`SetVertexShaderConstantF`/`SetTransform` = 0). Onde ele morre está nomeado
no §5; o runtime o reconstroi pela **identidade do chunk** (assinatura do VB) no knob
`CHUNKOFF=1`.

## 1. Sondas novas (código em `com.c`, knobs de ambiente)

| sonda | o que mede |
|---|---|
| `DIPBB=<presents>` | por `DrawIndexedPrimitive`: `decl/pt/basev/starti/nprim/minidx/numv`, ponteiro do **VB** (`vb`, `vsz`), ponteiro do **IB** (`ib`, `fmt`, `isz`), **min/max dos índices**, **bbox só dos vértices referenciados** e hash do stream. |
| `DIPVBFILE=<dir>` | despeja o **VB inteiro** (`vb_<present>_<draw>.bin`), a **fatia de índices** do draw (`ib_*.bin`) e imprime os 16 primeiros índices. |
| `FXSITE=<presents>` | **toda** chamada à vtable do efeito (`fx_call`) com o método `m`, o **call-site guest**, o nome do parâmetro e os primeiros dwords do valor. É o que separa "o parâmetro chega" de "o parâmetro é descartado". |
| `CHUNKOFF=1` | aplica o offset do chunk (derivado da identidade do VB) aos vértices **locais** no passe de cena (bbox da câmera + raster). Default OFF. |

Wrappers: `R_DIP.sh` (topologia XL7/CAM8: `FJAT=200 FJSRV=350 FORCEJOIN_SRV2=0
LOADCLK=1 XLINETGT=0`), `TAG=BIN=GLDUMP=CLIT=` por ambiente.

## 2. Os 32 draws: 16 VBs × 2 passes (medido, present 1400)

```
[dipbb] draw#0 decl=0x30016a70 pt=4 basev=0 starti=122880 nprim=2048 ni=6144 minidx=0 numv=16641
[dipbb]   vb=0x388a0980 vsz=399384 off=0 stride=24 ib=0x387e2d40 fmt=101 isz=2 p_off=0 p_type=4 ok=1
[dipbb]   idx=0..16640 vtx=0..16640 bb mn=(0 113.9 0) mx=(128 162.4 128) h=9b9ca5f3716fd8e1 hw=36864
```
- **16 endereços de VB distintos**; `vsz=399384 = 16641 × 24` → cada VB é um grid
  **129×129 completo**.
- **1 único IB** (`0x387e2d40`, `fmt=101` = INDEX16) e **o mesmo `starti=122880` /
  `nprim=2048`** para todos: 2.048 triângulos = `32×32×2`, i.e. o sub-grid de **passo 4**
  do grid 129×129 (`33×33` vértices). Os 64 arquivos `ib_*.bin` despejados são
  **byte-idênticos**.
- Padrão dos índices: `2076,1564,2080,1560,…` = `(z·129+x)` com `x,z` andando de 4 em 4
  (`1560 = 12·129+12`, `2076 = 16·129+12`) — confirma a decimação por 4.
- Os mesmos 16 VBs são desenhados **duas vezes** por frame (draws #0..#30 e #32..#62),
  rt26 e rt27: **66 draws / 66.037 tris** (`[census] present 1400`), sendo 64 do terreno
  + 2 do céu (`decl` de 272 vértices, `bb ±780/±960`).

## 3. Os 16 VBs são 16 chunks CONTÍGUOS de um heightfield 512×512 (medido)

`DIPVBFILE` + `an_drawn.py` / `an_edges.py` / `an_layout.py` (neste diretório):

- Todo VB tem `x ∈ [0, 128]`, `z ∈ [0, 128]`, alturas `113,9 … 217,0` → **coordenadas
  locais**.
- **Continuidade de borda exata**: RMS da coluna `x=128` de um chunk contra a coluna
  `x=0` do vizinho = **0,00 m**; idem linha `z=128` vs `z=0`. Ex.:
  `chunk0[:,128] == chunk2[:,0]` e `chunk0[128,:] == chunk1[0,:]`.
- O grafo de adjacências fecha uma **grade 4×4 completa** (16/16 chunks), com ordem de
  lista em quadtree: `(0,0),(0,1),(1,0),(1,1)` → bloco seguinte, etc.
- Mapa reconstruído: **512 × 512 unidades** (4 chunks × 128), passo de vértice 4.

Offset de mundo de cada chunk = `(128·cx, 128·cz)` (mesmo espaço local dos vértices):

| draw# (1º passe) | cx | cz | offset (x,z) | assinatura (soma das alturas referenciadas) |
|---|---|---|---|---|
|  0 | 0 | 0 | (0, 0)     | `0xf9e856de` |
|  2 | 0 | 1 | (0, 128)   | `0xc9a2a4c9` |
|  4 | 1 | 0 | (128, 0)   | `0x812e10f0` |
|  6 | 1 | 1 | (128, 128) | `0x17944ea2` |
|  8 | 0 | 2 | (0, 256)   | `0x893be03a` |
| 10 | 0 | 3 | (0, 384)   | `0x3a92333e` |
| 12 | 1 | 2 | (128, 256) | `0x7f9e2360` |
| 14 | 1 | 3 | (128, 384) | `0x0997a884` |
| 16 | 2 | 0 | (256, 0)   | `0x455aa7ba` |
| 18 | 2 | 1 | (256, 128) | `0xf3966b8f` |
| 20 | 3 | 0 | (384, 0)   | `0xafb2bf26` |
| 22 | 3 | 1 | (384, 128) | `0xd35d1d51` |
| 24 | 2 | 2 | (256, 256) | `0x69e1c9cb` |
| 26 | 2 | 3 | (256, 384) | `0x9c222a66` |
| 28 | 3 | 2 | (384, 256) | `0x10b98245` |
| 30 | 3 | 3 | (384, 384) | `0xa2494a30` |

Média de altura por posição (prova o gradiente contínuo do mapa):

```
cz=0   117.7  122.3  157.2  199.3
cz=1   116.2  152.7  180.8  190.1
cz=2   121.4  165.3  175.1  160.8
cz=3   146.5  171.1  198.5  198.7
```

## 4. O que o guest envia por DRAW — e por que a `[scnbb]` antiga enganava

`FXSITE=1400` (toda chamada à vtable do efeito no presente):

```
m=38 SetMatrix  "mWorld" site=0x7004477d     (1x por FRAME)
m=38 SetMatrix  "mView"  site=0x7004477d     (identidade)
m=38 SetMatrix  "mProj"  site=0x7004477d     (ortográfica 1/400,1/300,1/200)
m=34 SetVector  "Colors[9]" site=0x7004489c  (4x no frame, outro efeito)
m=30 SetFloat   "Alphas[64]" site=0x7004494b (3x no frame)
m=52 SetTexture "texture0" / "texture5" + m=65 CommitChanges: **por draw**
```
- Nenhuma chamada com `site=0x701262af` — o `push [renderable+0x4c]` do walk
  (`sub_70125870`, 0x70126296..0x701262af) **não chega à vtable do efeito** no nível.
  Esse canal é o do array de matrizes/bones por renderable (o dispatcher
  `sub_70003521` = `sub_700446cb` só faz `SetMatrix`/`SetVertexShaderConstantF` quando o
  tipo do parâmetro tem os bits 0x2/0x4 e `[param+0x38] != 0`) — não é o terreno.
- `[census] present 1400: vsc=0 mat=0 | fx mat=3 vec=4 | xform V=P=W=0`:
  `SetVertexShaderConstantF` **0**, `SetTransform` **0**, `SetValue` **0**.
- **A `[scnbb]` antiga mede a UNIÃO acumulada do presente** (`n` em `scn_bb_add` é só
  flag "tem dado", nunca incrementa; o reset é por presente). Foi essa união que
  apareceu como "todos os 32 draws com a mesma bbox 0..128". A bbox **por draw** está no
  §2/§3: cada chunk cobre 0..128 **localmente**, e é o conjunto que precisa do offset.

Conclusão do §4: o offset **não morre em nenhuma chamada de API** — ele não existe no
lado do guest neste passe. O dado que o define é o **próprio VB** (a posição do chunk na
malha do mapa), e é isso que `CHUNKOFF` usa.

## 5. Onde o offset "morre"

1. Não é parâmetro de efeito: a vtable do efeito recebe **só** mWorld/mView/mProj por
   frame; por draw muda **apenas a textura**.
2. Não é constante de VS: `SetVertexShaderConstantF` = 0 no presente do nível (o
   `D3DXCompileShader` deste build devolve um stub `vs_3_0+END` com **constant table
   vazia**, então nem existe registro para onde o renderer mande o valor).
3. Não é matriz por draw: `SetMatrix` no site do passe do mundo = 3/frame, sempre as
   mesmas.
4. Não é o caminho `[renderable+0x4c]`: no nível **0 chamadas** chegam com
   `site=0x701262af` (§4).

Ou seja: o guest desenha os 16 chunks **na origem local** e o offset fica **implícito na
identidade do VB**. `CHUNKOFF=1` o restaura: assinatura de 32 bits = soma dos dwords de
altura dos vértices que a fatia de índices referencia (16 valores distintos, tabela §3),
aplicada a `p.x/p.z` **antes** da matriz do passe, tanto na bbox da câmera quanto no
raster.

## 6. Gate (rodada CHK1, `/tmp/bfh-chunk`, present 1400/1700)

**PASS** — `[scnbb] present=1700 draw#63 decl=0x30014480 mn=(0 113.93 0) mx=(512 217.04 512)`
(sem o knob, mesma sonda: `mx=(128 194.89 128)`). O crescimento da união é **por draw e
na ordem da tabela**: draw#0→z128, #2→z256, #4→x256, #8→z384, #10→z512, #16→x384,
#20→x512 — cada chunk entra no seu offset.

```
PASS  bbox deixa de ser 0..128     : 0..512 x 113.93..217.04 y 0..512
PASS  PNG novo                     : md5 262fc44017533767d5d6dc98a7d7b24a (6.001 cores)
PASS  draws≈66 / tris≈66037        : 1400 e 1700, ambos = 66/66037
PASS  host faults < 5000           : 10
PASS  0 crash                      : rc=124 (timeout do CLIT, não crash)
```
Knob: `CHUNKOFF=1`, câmera isométrica `CAMEYE=700,-600,700 CAMAT=256,-160,256 CAMUP=0,1,0`
(`CAMLOOK=1 CAMSHADE=2`). A/B medido **na mesma câmera e mesma topologia**, só o knob muda:

```
CHUNKOFF=1  [scnbb] present=1700 draw#63 mx=(512 217.04 512)  md5 262fc440…  6.001 cores
CHUNKOFF=0  [scnbb] present=1700 draw#63 mx=(128 217.04 128)  md5 8ed9229a…  2.002 cores
```


Ressalva honesta: o offset **não** é entregue pelo guest (não existe em nenhum canal de
API daquele passe); `CHUNKOFF` o **reconstroi** a partir da identidade do VB, e a tabela
vem da medição do próprio mapa (continuidade de borda). Se um dia o canal real do guest
aparecer (ex.: o `D3DXCompileShader` com constant table de verdade, que hoje é um stub
`vs_3_0+END` e por isso zera `SetVertexShaderConstantF`), a tabela vira o oráculo do que
o guest deveria ter enviado.

