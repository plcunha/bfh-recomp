# t_0f2b6f29 — pipeline de vértice do mundo: implementado e medido; o raster para RT tem 1 bloqueio novo, nomeado

Binário das rodadas: **`/tmp/bfh-t907`** (fontes tocadas: `com.c`, `bfh_gl.c`; backups
`com.c.t905fd3d8_probe`, `bfh_gl.c.t905fd3d8_probe`). Scripts `R_TER32.sh`..`R_TER43.sh`.
1 writer (`flock /tmp/bfh_run.lock`); rodada curta `CLIT=300` chega ao present 402.

## 0. Veredito do aceite

| item | estado |
|---|---|
| `[census]` draws de cena > 10 **e** `nel>0` — ou `[drawlog]` com posições transformadas variando por vértice | **CUMPRIDO (via a 2ª forma)**: `scene=3276 draws / 9.848.832 verts` no present 400 e `[scene]` mostra v0/v1/v2 com clip **distinto por vértice** |
| PNG de present 360–401 com o nível visível (rt26/rt27 > 1 cor + back buffer composto) | **NÃO CUMPRIDO** — e agora com causa medida e isolada (item 4) |
| 0 SIGSEGV, < 5000 host faults | **CUMPRIDO**: rc=124 (timeout normal), 393–405 host faults, 0 SIGSEGV em todas as rodadas |

Dois **bugs reais da camada metal/GL** foram achados, corrigidos e medidos no caminho — um deles
já muda o que aparece na tela (item 2).

## 1. O que foi implementado (rota 1 do card, em `com.c`)

Bloco novo antes de `draw_up()` (`SCN_*`, `scn_decode`, `scn_bbox_add`, `scn_matrix`,
`scn_decl_ok`, `scn_mul`, `scn_xform`), aplicado **só** a draws inerts (`nel==0`) que escrevem em
**render target** (`g_cur_rt != 0`), com declaração de cena (`>=3` elementos e POSITION0 não-FLOAT4):

1. **Decode do decl do mundo** (`0x3000f340`, stride 24): POSITION0 é um elemento type=4
   (D3DCOLOR) que na verdade carrega **2×u16** (x, z) e é seguido por POSITION1 FLOAT1 (altura) e
   POSITION2 FLOAT3 — confirmado nos bytes crus (`VBFILE=/tmp/vb460_3000f340.bin`: v0 = u16
   (4096,12), y = 29184.0, NORMAL0 ubyte4 = (127,253,127,255)). O shader só descomprime isso com
   `input.Pos.xyz * PosUnpack` (StaticMesh.fx), e `PosUnpack` **nunca chega** (vsc=0, fx vec=0).
   `scn_decode()` implementa esse decode (2×u16 + FLOAT1) e o FLOAT3/FLOAT4 para os outros decls.
2. **Câmera por vertex declaration** (`scn_matrix`): bbox acumulada do decl → `lookAt` 3/4 →
   `ortho` com aspecto do back buffer. Cada decl (mundo `0x3000f340`, mesh `0x30001b80`) ganha a
   sua, então chunks diferentes caem no mesmo espaço e no mesmo frame.
3. **Shader de verdade não existe** (sem compilador HLSL, `CompileEffect` devolve vs_3_0+END), então
   a cor do passe é um sombreado por profundidade (`sh = 1.20 - 0.85*z`), explicitamente rotulado
   como substituto do material que nunca é submetido (SetTexture congela em ok=8896 no present 360).
4. **Composite** (draw #66: triângulo de tela cheia para o back buffer, `decl 0x30002340`,
   `tex=0`): passa a ligar o último alvo de cena como textura (`tex=27` no drawlog) e a usar cor de
   vértice identidade — antes ele pintava o passe com um sampler vazio.

Evidência de execução (TER42, present 400):

```
[scene] draw#1 rt=26 pt=4 nv=4095 tidy: zwrite=1 zfunc=4 zmask=1 blend=0 cw=0xf atest=0 tex=0
[scene] decl=0x3000f340 nv=4095 stride=24 p_off=0 p_type=4
[scene]   M[3] =   -0.3264   -1.7880    0.3270    1.0000
[scene]   v0 obj=(4096 2.918e+04 12) clip=(-0.2447 -0.4053 0.1897 1.0000)
[scene]   v1 obj=(3072 2.919e+04 16) clip=(-0.2653 -0.4271 0.1832 1.0000)
[scene]   v2 obj=(4096 2.919e+04 16) clip=(-0.2448 -0.4050 0.1896 1.0000)
[census] present 400: draws=66 ... | scene=3276/9848832 comp=49
```
(A matriz imprime 0.0000 nas linhas 0–2 só porque `1/hw ≈ 3e-5` e o formato é `%9.4f`; os clip
coordenadas provam que ela está aplicada.)

## 2. Bug 1 (CORRIGIDO, com efeito visível): `Clear` sempre ia para o back buffer

`bfh_gl.c:clear_now()` fazia `glBindFramebuffer(GL_FRAMEBUFFER, g_fbo)` **hard-coded**. Consequência
medida: os `Clear` que o guest faz em rt26/rt27 (todo frame, `flags=0x7`/`0x1`) limpavam o **back
buffer** e deixavam o alvo de cena com o lixo da rodada anterior. Depois do fix (limpa o RT ligado):

* `BACKBUF@400` deixou de ser 1 cor preta → **4096 cores, mean (176,162,148), 100% não uniforme**
  (`frame_0400.png` = 382 KB, a tela de carregamento/menu aparece);
  antes: 1 cor, 16 KB de PNG.
* `rt27@400` passou a ter 125 cores (ainda só 0,2% de pixels, canto inferior esquerdo).

Ou seja: **parte do "back buffer preto" do card pai era este Clear indo para o alvo errado**, não só
a falta de shader.

## 3. Bug 2 (CORRIGIDO): FBO do render target com attachment obsoleto

`metal_set_render_target()` só re-anexava quando o **id** mudava. Medido com
`glGetFramebufferAttachmentParameteriv`: `attached=1` enquanto `g_tex[26].gl=6` — o FBO apontava
para uma textura antiga (o device sofre Reset/OnLostDevice), então o passe renderizava numa textura
que ninguém lia e o RT "real" ficava intocado. Fix: `metal_bind_rt()` (uma função só) re-anexa
quando o **nome GL** muda, e **todo draw** para RT re-liga o FBO antes de desenhar (`attached=6 ==
gtex.gl=6` depois do fix).

## 4. Bloqueio restante, medido e isolado (é o que falta para o PNG do nível)

Com FBO completo, attachment certo, `viewport=0,0 1280x720`, `scissor=0`, blend off, `cw=0xf`,
`zwrite=1 zfunc=4(LESSEQUAL)`, `err=0x0` e caixa NDC `[-0.329..0.329]x[-0.495..0.216]`, a leitura
**do alvo inteiro imediatamente depois do draw** (`GLRTDBG`, mesma `frame_stats` do RTDUMP) dá:

```
[glrt] postdraw#1 rt26 err=0x0  distinct=1 mean=(0,0,0) bbox=[0,0..0,0]
[glrt] postdraw#2 rt26 err=0x0  distinct=1 mean=(0,0,0) bbox=[0,0..0,0]
```

…ou seja: `glDrawArrays` roda (o próprio metal conta 32.768 triângulos em rt26), o `glClear` na
mesma FBO escreve (foi assim que a magenta do probe apareceu), e **nenhum fragmento do draw chega**.
Descartado nesta rodada: `z` (tentei NDC 0 e NDC -1 = depth 0, o mais próximo possível),
**attachment de profundidade** (`GLRTNODEPTH=1` sem depth: idêntico), scissor, blend/colormask,
alpha test, viewport, formato do RT (`GL_RGBA/UNSIGNED_BYTE`, renderable em GLES2).

Próximo passo mais curto para quem pegar: reproduzir fora do emulador (~30 linhas EGL/GLES +
`VS_TV`/`FS_TV` de `bfh_gl.c`) um draw num FBO com uma textura criada por `glTexImage2D` + depth
renderbuffer **compartilhado entre alvos**; se falhar, é o seam do backend, não o guest. Se passar,
o suspeito passa a ser o estado que o `clear_now`/`metal_bind_rt` deixa atrás (ex.: `glDrawBuffer`
ou o `g_vbo` reutilizado entre um draw e outro) — vale logar `glGetIntegerv(GL_DRAW_BUFFER)` e o
`glGetVertexAttribiv(GL_VERTEX_ATTRIB_ARRAY_ENABLED)` para `g_u_tv.pos` (= -1 explicaria fragmento
nenhum; o `err=0x501` que aparece no 1º draw é compatível com `glEnableVertexAttribArray(-1)`).

## 5. Rodadas

| tag | binfix | resultado |
|---|---|---|
| TER32/33 | pipeline + decode | `scene=3276/9.8M`, `[scene]` OK; RTs 1 cor |
| TER34–TER37 | + `GLRTDBG` | FBO completo, viewport ok, `attached=1` vs `gtex.gl=6` (bug 2) |
| TER38/39 | + `metal_bind_rt` por draw | `attached=6`, RTs ainda 1 cor |
| TER40 | + `clear_now` no RT ligado | **BACKBUF 4096 cores**, rt27 125 cores, `frame_0400.png` novo |
| TER41–TER43 | z=-1, sem depth | inalterado → bloqueio isola no seam do backend |

## 4.1 TER44/TER45 — o estado do draw está correto e o "strip" não muda nada

`GLRTDBG=1` (TER44) mede, no mesmo draw, **tudo** o que poderia recusar um fragmento:

```
[glrt] draw#1 rt=26 n=4095 prim=4 fbo=0x8cd5 viewport=0,0 1280x720 scissor=0 err=0x501
       ndc=[-0.329..0.329]x[-0.495..0.216] beh=0 nan=0 attached=6 gtex.gl=6 used=1 isrt=1
       1280x720 drawbuf=0x8ce0 posloc=0 posenabled=1 vbo=458640 first=(-0.2447 -0.4053 -1.0000 1.0000)
[glrt]   postdraw#1 rt26 err=0x0 distinct=1 mean=(0,0,0) bbox=[0,0..0,0]
```
`0x8ce0` = `GL_COLOR_ATTACHMENT0` (draw buffer certo), `posloc=0` (**não** é -1: a hipótese do
`glEnableVertexAttribArray(-1)` está descartada), atributo habilitado, VBO com 4095×112 = 458640
bytes. E com `GLRTFORCE=1` (TER45) — `glDisable(GL_DEPTH_TEST)`, `glDisable(GL_BLEND)`,
`glDisable(GL_CULL_FACE)`, `glColorMask(1,1,1,1)` imediatamente antes do `glDrawArrays` — o alvo
**continua** com 1 cor. Ou seja: **não é estado do pipeline**, é o draw em si que não produz
fragmento nesse FBO, embora `glClear` no mesmo FBO escreva. Isso torna o repro mínimo fora do
emulador (EGL/GLES + `VS_TV`/`FS_TV` + FBO com `glTexImage2D(..., NULL)`) o caminho mais curto:
se o repro desenhar, o delta está no que o backend faz entre o clear e o draw; se não desenhar, o
problema é do par (textura, FBO) criado por `metal_create_texture_ex`/`metal_bind_rt` neste stack
(llvmpipe/EGL surfaceless, GLES 3.2 Mesa 25.2.8).
