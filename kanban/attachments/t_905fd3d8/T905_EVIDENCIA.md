# t_905fd3d8 — o quadro preto: NÃO é alvo errado nem composite faltando. Nada rasteriza.

Medido com três sondas novas (pixels, não contagem de draws): `RTDUMP` (conteúdo do
back buffer **e de cada alvo** que o frame escreve), `DRAWLOG` (cada draw e cada op
de alvo/clear em ordem, com o alvo ligado e o `eip` do guest) e `GUESTBT` (cadeia de
retorno do guest por draw, resolvida contra os 184 k `sub_XXXX` liftados).

## Veredito do card, item por item

**(a) captura do alvo errado — REFUTADO.** O PNG vem do FBO do default framebuffer
(`metal_fbo_stats` lê `g_fbo`, a mesma superfície que `metal_present` lê). No present
400: `BACKBUF@400 = 1 cor` e, no MESMO ponto, `rt26@400(32d,32768t) = 1 cor` e
`rt27@400(33d,33268t) = 1 cor`. Os alvos de cena estão tão vazios quanto o back buffer.

**(b) composite final faltando — REFUTADO como causa do preto.** O composite existe:
no front end (present 340) é `#4 rt=0 tex=119 pt=5 nv=4` — um quad que amostra o alvo
853x480 e aparece no PNG (4096 cores, média 174.8). No jogo (402) ele também existe,
`#3 rt=0 tex=0 pt=5 nv=3 decl=0x30002340` (posição FLOAT4 + UV: triângulo de tela
cheia), só que com **`tex=0`**: o alvo de cena nunca é ligado como textura
(`SetTexture` congela em `ok=8896` no present 360 e não é chamado nunca mais — confirmado
em `present=19980`, 20 mil presents depois). Mesmo com o composite correto não haveria
o que compor.

**(c) nível desmontado logo após montar — CONFIRMADO, e é a explicação do 402+.**
Present 360/380/400: 66 draws / 66.037 tris (32 draws → id26, 33 → id27).
Present 402 em diante, estável até 27.775 presents: 4 draws / 505 tris (500 + 2 + 1 + 2),
`rt=2`, sempre o mesmo md5. O nível sai de cena ENTRE 401 e 402, dentro da fase CLIENTE
do FORCEJOIN (`[forcejoin] fase CLIENTE: 0x408d3b`, disparada no present 400 pelo
`fj_hook_tick`); o retorno dela (`fase CLIENTE -> eax=…`) é imediatamente seguido do
primeiro frame de 4 draws. O clear que aparece logo após o 401 é o clear de fundo do
frame seguinte (tela de espera), não um teardown do renderer.

## A causa raiz medida do preto (nem (a), nem (b), nem (c))

Todo draw do nível chega com **`elements=0`** e um programa de vértice com
**`ninstr=0`**:

```
[decl] 0x3000f340 stride=24 vs=1 prog=yes ninstr=0 nel=0 p_off=0 p_type=4 t_off=16 t_type=1
[decl]   stream=0 off= 0 type=4 usage=0/0  -> v-1     (POSITION, D3DCOLOR)
[decl]   stream=0 off= 4 type=0 usage=0/1  -> v-1
[decl]   stream=0 off= 8 type=2 usage=0/2  -> v-1
[decl]   stream=0 off=20 type=4 usage=3/0  -> v-1     (NORMAL)
```

`ninstr=0` é o tell: **este runtime não tem compilador de HLSL**. O próprio `com.c`
documenta isso no HLE do efeito ("There is no HLSL compiler in this runtime, so the
object is a valid, inert effect"), e `CompileShader`/`CompileEffect` devolvem token
streams vazios (`{0xFFFE0300, 0x0000FFFF}` = `vs_3_0`+`END`). Com um programa de 0
instruções nenhum elemento do decl mapeia para input ⇒ `nel=0` ⇒ o draw cai no
**fallback fixed-function da CPU**, que para o mundo não tem matriz nenhuma para usar:

* `xform V=0 P=0 W=0`, `vsc=0`, `fx mat=0` em **todos** os frames da rodada ⇒ o jogo
  nunca manda view/projeção/world por `SetTransform`, `SetVertexShaderConstantF` nem
  `SetMatrix` do efeito.
* O fallback aplica a ortográfica de UI (grade de 1/16 px, feita para o Flash) e o
  resultado é **o mesmo canto do clip space para todos os vértices**:

```
     -> pos=(-0.999995 0.999989 0.5 1) colour=(0 0 0 0) uv=(2.29779e-06 5.44662e-06)
     -> pos=(-0.999994 0.999992 0.5 1) colour=(0 0 0 0) uv=(3.06373e-06 4.08497e-06)
     -> pos=(-0.999998 0.999918 0.5 1) colour=(0 0 0 0) uv=(7.65931e-07 4.08497e-05)
```

66.037 triângulos de área zero ⇒ zero fragmentos ⇒ back buffer e alvos pretos. E o
vertex data do mundo é empacotado (`p_type=4`, POSITION em 4 bytes, com
BLENDWEIGHT/BLENDINDICES ao lado): ele **só** existe descomprimido/tranformado dentro do
vertex shader, então nem uma matriz injetada à mão o salvaria sem o shader.

## Consequência para o aceite

O aceite pedido ("PNG de present > 420 com o nível visível e draws de cena > 10") não é
alcançável nesta linha: depois do 401 o nível não existe mais (o próprio FORCEJOIN o
desmonta) e, antes dele (360–401), o nível é desenhado por um pipeline sem shader e sem
matriz. O alvo correto de um PNG com nível é **present 360–401**, e ele exige o
pipeline de vértice do mundo (card filho criado).

## Instrumentos deixados na árvore (todos default OFF)

* `com.c` — `RTLOG` / `RTDUMP=<f[,g…]>` (alvos escritos pelo frame + conteúdo em pixels),
  `DRAWLOG=<f[,g…]>` (draw a draw + SetRenderTarget/Clear/BeginScene/EndScene com alvo e
  `eip`), `GUESTBT=<f[,g…]>` (cadeia de retorno do guest), dump de `[decl]` no primeiro
  draw do frame, `TEXLOG=<f…>` (SetTexture com tid), `D3DXFAIL=1` (CompileShader falha em
  vez de devolver stub vazio — na rodada TER28 **não disparou**: o caminho usado é
  `CompileEffect`, m=59).
* `bfh_gl.c` — `metal_fbo_stats()` / `metal_tex_stats()`.
* `R_TER25.sh` … `R_TER28.sh`. Binário desta rodada: `/tmp/bfh-t905`
  (`/tmp/bfh-t905b`/`c` = variantes de sonda).
* Overhead no caminho default: nulo (todo probe é gated por env; `rtw_note` só com
  `RTLOG`/`RTDUMP`).

## Rodadas (todas rc=124, timeout limpo, 0 SIGSEGV, 399 host faults)

| rodada | knobs de render | resultado |
|---|---|---|
| TER25 | DRAWLOG=340,360,400,402 RTLOG=1 RTDUMP=340,400,402 | reproduz TER24 bit a bit (frame_0400 `14b1f2c7…`, frame_0402 `c599bb3c…`); rt26/rt27/back buffer = 1 cor |
| TER26 | + GUESTBT=360,400 DRAWDUMP=400 TEXLOG=400,402 | 60 draws do 400 com `pos=(-0.9999 0.9999)`; SetTexture nunca chamado no 400 |
| TER27 | decl dump + raw verts, CLIT=300 | `ninstr=0`, `nel=0`, 4 elementos → v-1; raw v0 empacotado |
| TER28 | D3DXFAIL=1 | nenhum "CompileShader" atingido (o compile é `CompileEffect`); comportamento idêntico |
