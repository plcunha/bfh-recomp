# t_2bdeff39 — Cobertura do passe de cena, 2º blit do guest e camadas do frame

Medido com 4 rodadas (`TER55` .. `TER58`, binários `/tmp/bfh-t910` .. `/tmp/bfh-t913`,
`R_TER55.sh` .. `R_TER58.sh` em `/root/bfh-work/bfh-runtime`). Nada aqui é inferido:
cada número sai de uma linha de log transcrita no fim deste arquivo.

## Resumo

| medida | antes (t_958b2604 / TER55) | depois (TER58) |
|---|---|---|
| `BACKBUF@400` tinta | 19,2 % (11088/57600 px amostrados) | **64,0 %** (36857/57600) |
| `BACKBUF@400` cores distintas | 303 | **4096** |
| `BACKBUF@400` bbox | `[0,24..848,716]` (faixa diagonal) | **`[0,0..1276,716]`** (frame inteiro) |
| `BACKBUF@400` cor média | (39,5 41,4 45,6) | **(117,7 114,0 110,4)** |
| `rt26@400` | 178 cores / 19,0 % | **162 cores / 28,5 %** (bbox `[336,48..944,668]`) |
| `rt27@400` | 302 cores / 19,2 % | **286 cores / 28,7 %** (bbox `[0,48..944,716]`) |
| PNG de present 400 | 19,2 % tinta, 2158 cores | **63,7 % tinta, 28065 cores** |

Duas causas independentes, cada uma medida e corrigida. A hipótese do card
("a expansão de índice do `draw_up` está gerando triângulos degenerados") foi
**medida e rejeitada**: ver §1.3.

---

## 1. Cobertura do passe de cena (32768 triângulos → 19 % dos pixels)

### 1.1 Causa A — o decode do POSITION0 empacotado estava errado (256:1)

Sonda nova `TRIDBG=<present>` (com.c) dumpa o VBO do 1o draw de cena e classifica
cada triângulo pela área em NDC. O buffer real do nível (present 400, draw #1,
4095 vértices, stride 24) foi gravado em `/tmp/vb_400_1.bin` e analisado por
`analyze_vb.py`. Layout **medido** (histograma por byte, 4095 vértices):

```
byte 0:   1 valor   (0)                        -> fração de x
byte 1:  33 valores (0..128)                   -> PARTE INTEIRA de x
byte 2:  33 valores (0..128)                   -> PARTE INTEIRA de z
byte 3:   1 valor   (0)                        -> fração de z
byte 4..7: float y, 55 valores 29166..35435    -> altura * 256 (8.8 fixo)
byte 8..19: zero
byte 20..23: atributo de 3 bytes (normal/cor)
```
Deltas consecutivos dominantes: `dx = ±4`, `dz = ±4` → grelha de terreno de
passo 4 sobre 0..128 (33×33).

O decode antigo lia o dword inteiro como `2x u16` (`x = lo`, `z = hi`):
`x = 32770`, `z = 128`, `y = 6269` → **patch 256:1** = exatamente a "faixa
diagonal" do card. Com o decode correto: `x 0..128`, `z 0..128`, `y 113,9..138,4`
→ patch 128×128 com 24,5 de relevo.

Correção em `com.c:scn_decode()` (`SCNPACK=0` volta ao antigo):
```c
o[0] = (float)b1 + (float)b0 / 256.f;   /* x */
o[2] = (float)b2 + (float)b3 / 256.f;   /* z */
o[1] = y * (1.f / 256.f);               /* altura em 8.8 */
```

### 1.2 Causa B — a câmera enquadrava `r = maior meia-extensão`, não a projeção

`scn_matrix()` fitava `hh = r*1.15`, `hw = hh*asp` com `r = max meia-extensão do
bbox do mundo`. Como a view é obliqua (`dir = 0,62/−0,55/0,56`), o eixo dominante
do bbox (x) projeta-se a ~0,67 na horizontal e o `*asp` (1,78) infla `hw` de novo:
o mundo inteiro usava **33 % da largura** (`ndc x −0,329..0,329`, medido draw a
draw) e 94 % da altura → faixa.

Correção (`com.c:scn_matrix()`, `SCNFITR=1` volta ao antigo): projetar os 8
cantos do bbox nos eixos da view e enquadrar as extensões **projetadas**:
```c
hh = iy1 * 1.15f; hw = ix1 * 1.15f;
if (hw > hh * asp) hh = hw / asp; else hw = hh * asp;
```
Efeito isolado (TER57, só esta correção): `BACKBUF@400` 19,2 % → **58,0 %**,
distinct 303 → 4096, PNG 57,7 %.

### 1.3 A expansão de índice NÃO gera triângulos degenerados (medido)

`[tri] SUMMARY present=400` (TER58, 66 draws): **66037 triângulos, 20 com área
zero (0,03 %), 176 com área < 1 px, 65841 com área ≥ 1 px, Σ = 4 734 289 px =
5,1 telas** de área somada. Por draw, com o decode corrigido:

```
draw#1  rt=26 nv=4095 nt=1365 zero=0 sub1px=0  gt1px=1365 sum_px=72253  ndc=[-0.477..0.461]x[-0.870..-0.173]
draw#2  rt=26 nv=2049 nt=683  zero=0 sub1px=3  gt1px=680  sum_px=59578  ndc=[-0.250..0.477]x[-0.441..0.227]
draw#5  rt=26 nv=4095 nt=1365 zero=0 sub1px=4  gt1px=1361 sum_px=119245
draw#7  rt=26 nv=4095 nt=1365 zero=0 sub1px=4  gt1px=1361 sum_px=155021
```
(antes do decode, o mesmo draw #1 era `sub1px=922 / gt1px=443`, média 5,5 px por
triângulo). A expansão de índice entrega a mesma malha; o que "achatava" era o
espaço de coordenadas.

O teste A/B/C/D/E de layout, impresso pela própria sonda no 1o draw, está no
excerto (§5) — é ele que mostra `A` com `x 0..3,277e+04, z 0..128` e `B/E` com
`0..128 × 0..128`.

---

## 2. Segundo blit do guest pinta preto — causa nomeada

Present 401 tem 4 draws (o frame inteiro):

```
#1 rt=27 nv=1500 decl=0x30001b80 path=uiunit+   raw x=-756,06 y=1,5e-05 z=-194,11  -> clip (-1.07 1.00)
#2 rt=27 nv=6    decl=0x30001bc0 path=uiunit+   raw ±23,2674                       -> clip (∓0.998/1.004)
#3 rt=0  nv=3    decl=0x30002340 path=comp+     clip (-1,1)(3,1)(-1,-3) uv (0,0)(2,0)(0,2) -> composite
#4 rt=0  nv=6    decl=0x30001bc0 path=comp+     raw ±23,2674 uv (0,0)(1,1)(1,0)(0,1)      -> blit do guest
```

O que foi medido, item a item do card:

* **UV fora de [0,1]?** Não. `BLITDBG` lê os 6 vértices crus: uv = `(0,0)(1,1)
  (1,0)(0,1)` — textura cheia, `t_off=24 t_type=1`. O mapeamento clip↔uv é
  rodado 180° (`v0` em clip `(1,1)` tem uv `(0,0)`), coerente com o `u_vflip` do
  caminho de blit, não com UV errado.
* **`p_type=2` (FLOAT3) lendo posição errada?** Não. As posições são
  `±23,2674` — legítimas, mas em **unidades próprias (espaço HUD/orto), não em
  clip space**: é o vertex shader que aplicaria a matriz, e ele não roda
  (`ninstr=0`, `nel=0`) — o caminho CPU usa o valor cru como NDC. Por isso o quad
  de 46 unidades cobria a tela amostrando só os **4,3 % centrais** de rt27.
* **Wrap do sampler?** Não é o wrap. `BLITDBG` lê a textura 27 de volta e amostra
  o texel de cada UV: **`uv=(0,0)` → (0,719)=(128,0,0,165); todos os outros
  (0,0,0,0)`** → rt27 está praticamente VAZIO naquele instante. O preto não vem
  de amostragem errada: vem de o alvo estar vazio. E está vazio porque o frame
  401 só desenha os draws #1/#2, e ambos são esmagados pela heurística `uiunit`
  (o quad ±23,2674 vira 3 px no canto; a malha de 1500 vértices em coordenadas
  de mundo vira um blob de 45×45 px em NDC `x −1,07..−0,92`).

Correção (`com.c:draw_up`, `COMPFIT=0` desliga): quad de blit cuja extensão crua
passa de 2× o clip box tem o **próprio bbox ajustado a [−1,1]**, então amostra o
alvo inteiro em vez do miolo:
```
[comp] present=401 idx=3 blit quad fit: raw x[-23.2674..23.2674] y[-23.2674..23.2674]
       -> [-1,1] (sx=0.0429786 sy=0.0429786)
```
Depois disso o 2º blit pinta o rt27 inteiro (o frame fica com o conteúdo real do
alvo, não com o miolo). O que continua preto é o **conteúdo** do frame 401, que é
um frame quase vazio (§4, item aberto).

---

## 3. Camadas do frame — decidido por medição

`DRAWLOG=400` (66 draws do frame do nível):

* `#1..#32` → **rt26** (16 pares 4095+2049 vértices, `decl=0x3000f340`)
* `#33..#64` → **rt27** (os MESMOS 32 chunks, mesmo tamanho e mesmo resultado:
  draw#1 e draw#33 dão `sum_px=72253.4` e o mesmo `ndc=[-0.477..0.461]x[-0.870..-0.173]`)
* `#65` → rt27, `decl=0x30001b80`, 1500 vértices (500 triângulos, outro objeto)
* `#66` → back buffer: o composite (3 vértices, `tex=27`)

Conclusão medida: **um composite basta**. rt26 e rt27 carregam a mesma cena
(dois passes sobre a mesma geometria); compor rt27 apresenta o frame inteiro, e
compor rt26 também desenharia a mesma imagem duas vezes. A UI/menu **não existe**
nesse frame (não há nenhum draw de UI para o back buffer além do composite): a
"tela de carregamento" que aparecia antes era mesmo resto do back buffer, como o
card pai suspeitava. Nenhuma camada está faltando em present 400.

---

## 4. O que fica aberto (não é deste card, medido aqui)

1. **36 % do frame ainda preto.** Com 64 % de tinta o frame é o nível, mas o fit
   deixa margem (`*1.15`) e o bbox é o do nível inteiro; não há passe de céu
   nesse frame (nenhum draw sem alvo antes do composite).
2. **Os frames de present 401+ desenham 4 draws e são quase vazios.** O `uiunit`
   (que assume grade de 1/16 px para qualquer `max|x| > 1,5`) esmaga a malha de
   1500 vértices de coordenadas de mundo e o quad ±23,2674 em rt27 → a tela de
   loading/HUD não aparece. Candidato a card próprio: separar UI de geometria de
   mundo em RT por algo além da magnitude da coordenada.

---

## 5. Excertos brutos (TER58 = decode+fit; TER55/56/57 nos logs em /tmp)

```
$ grep -nE "@400" /tmp/TER58_client.log | grep -v tri
[gl] frame rt26@400(32d,32768t): 1280x720 sampled=57600 distinct=162 nonuniform_px=16406/57600 (28.5%) mean=(60.5,63.4,69.5) bbox=[336,48..944,668]
[gl] frame rt27@400(33d,33268t): 1280x720 sampled=57600 distinct=286 nonuniform_px=16530/57600 (28.7%) mean=(60.7,63.7,69.7) bbox=[0,48..944,716]
[gl] frame BACKBUF@400: 1280x720 sampled=57600 distinct=4096 nonuniform_px=36857/57600 (64.0%) mean=(117.7,114.0,110.4) bbox=[0,0..1276,716]
[gl] frame AFTERBLIT@400: 1280x720 sampled=57600 distinct=4096 nonuniform_px=36857/57600 (64.0%) mean=(117.7,114.0,110.4) bbox=[0,0..1276,716]

  [tri] SUMMARY present=400 tris=66037 zero=20 sub1px=176 gt1px=65841 behindv=0 sum_px=4734289.1

  [tri]   decode A u16pair x=e01 z=e23 +y@4: verts=4095 bbox=[0 2.917e+04 0..3.277e+04 3.544e+04 128] tris=1365 zero=0 gt1px=443 sum_px=7556
  [tri]   decode B u8int+frac x=e1+e0/255 z=e2+e3/255 +y@4: verts=4095 bbox=[0 2.917e+04 0..128 3.544e+04 128] tris=1365 zero=0 gt1px=100 sum_px=1093
  [tri]   decode E u8 only x=e1 z=e2 +y@4: verts=4095 bbox=[0 2.917e+04 0..128 3.544e+04 128] tris=1365 zero=0 gt1px=100 sum_px=1093

  [comp] present=401 idx=3 blit quad fit: raw x[-23.2674..23.2674] y[-23.2674..23.2674] -> [-1,1] (sx=0.0429786 sy=0.0429786)
  [blit]   v0 clip=(1.0000 1.0000 0.0000 1.0000) rgba=(1.000 1.000 1.000 1.000) uv=(0.00000 0.00000) tex[v]=  0,  0,  0,  0 tex[1-v]=128,  0,  0,165
  [blit]   v1 clip=(-1.0000 -1.0000 0.0000 1.0000) rgba=(1.000 1.000 1.000 1.000) uv=(1.00000 1.00000) tex[v]=  0,  0,  0,  0 tex[1-v]=  0,  0,  0,  0
```

`/tmp/vb_400_1.bin` = VBO de 4095 vértices do draw #1 (stride 24) do present 400.
`analyze_vb.py` = o analisador usado (histograma por byte, deltas, candidatos).
