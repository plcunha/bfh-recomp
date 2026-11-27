# R33 — Card t_f082059f (D): backend de render D3D9→GL offscreen (llvmpipe) e PNG do frame

**PASS do gate.** O frame sai do rasterizador: `/tmp/glgate/frame_0002.png` é a tela de
carregamento do BFH (personagem cel-shaded + o texto **"Initializing..."**) desenhada com a
geometria e as texturas do **próprio renderer** (`RendDX9` + `SwiffPlayer`), não com um
triângulo injetado. `/tmp/glgate/frame_1500.png` é o diálogo **"Error"/"OK"** da mesma árvore.

Binário do gate: **`/tmp/bfh-gla`** (564 019 784 B, md5 `16593e9140f383e3098d7e8483e28d54`).
Comando:
```
cd /root/bfh-work/poc/game && LP_NUM_THREADS=2 \
  GLDUMP="2,60,1500" GLDUMPDIR=/tmp/glgate nice -n 19 timeout 150 /tmp/bfh-gla ./bfheroes.exe
```

---

## 1. Passo 1 (pipeline mínima de prova) — antes de qualquer tradução de D3D9

`bfh_gl.c` compilado sozinho (`-DBFH_GL_SELFTEST`) prova o caminho "contexto GL offscreen →
clear → triângulo → `glReadPixels` → PNG":

```
[gl] backend up: Mesa | llvmpipe (LLVM 20.1.2, 256 bits) | OpenGL ES 3.2 Mesa 25.2.8-...
     | 640x360 offscreen FBO (EGL surfaceless)
[gl] frame selftest: 640x360 sampled=14400 distinct=2557 nonuniform_px=2556/14400 (17.8%)
SELFTEST PASS -> /tmp/glselftest.png (640x360)
```
Conferido fora do runtime: `PIL: PNG (640,360) RGBA, 36834 cores, canto = (32,64,128)` =
exatamente a cor do `glClear(0xff204080)`.

**Backend escolhido: EGL *surfaceless* (`EGL_PLATFORM_SURFACELESS_MESA`) + FBO, OpenGL ES 2/3.2
do Mesa em llvmpipe.** Nada de Xvfb/GLX foi necessário (o `egl_try(0)` com pbuffer fica só como
fallback). Sem `/dev/dri`, sem `DISPLAY` — software puro, `LP_NUM_THREADS=2`.

## 2. Onde o backend entra: a costura `metal_*` que já existia

`com.c` (HLE D3D9) não desenha: ele chama uma camada `metal_*` (era `bfh_metal_stubs.c`,
inerte, `metal_available()==0`). Esta card **substitui essa camada** por `bfh_gl.c` (≈900
linhas) e passa `metal_available()` a 1. Consequência imediata e medida: todo o caminho de
textura do `com.c`/`d3dx_hle.c` que estava sob `if (metal_available())` passou a valer —
`[d3dx] png decode ... [GPU]` em vez de `(no back end)`.

`bfh_metal_stubs.o` é removido do link pelo `build_f3d.sh` (senão os símbolos `metal_*`/`ws_*`
duplicam).

## 3. Mapeamento D3D9 → GL (o que está implementado)

| D3D9 (HLE com.c) | GL (bfh_gl.c) |
|---|---|
| `IDirect3DDevice9::CreateDevice` / `Reset` → `metal_set_game_size`/`metal_resize` | FBO RGBA8 + depth16 do tamanho do backbuffer (1280x720), recriado no Reset |
| `Clear(color, flags, z)` → `metal_clear_target_ex` | `glClearColor` + `glClear(COLOR/DEPTH/STENCIL)` conforme os flags |
| `BeginScene` → `metal_begin_frame` | rebinda o FBO do backbuffer |
| `SetRenderState` → `rs_apply()` → `metal_set_blend/cull/depth/fog/blendcolor` | `ALPHABLENDENABLE`+`SRCBLEND`/`DESTBLEND`/`BLENDOP`+`COLORWRITEENABLE` (bits documentados em `rs_apply`) → `glEnable(GL_BLEND)`/`glBlendFuncSeparate`/`glBlendEquation`/`glColorMask`; `ZENABLE/ZWRITE/ZFUNC` → `glDepthFunc`/`glDepthMask`; `CULLMODE` → `glCullFace` (`GLCULL=1`, ver §6) |
| `SetSamplerState` → `metal_set_samplers` | `ADDRESSU/V` → `GL_REPEAT`/`GL_MIRRORED_REPEAT`/`GL_CLAMP_TO_EDGE`; `MIN/MAGFILTER` → `GL_LINEAR`/`GL_NEAREST` |
| `SetTextureStageState` (TEXCOORDINDEX/PROJECTED) → `metal_set_texproj` | `u_tp` no VS: amostra `xy/w` ou `xy/z` em vez de `xy` |
| `SetTexture` → `dev_bind_texture` → `metal_draw_tv(..., tex)` | `glBindTexture` + `u_hastex` |
| `CreateTexture`/`D3DXCreateTexture*` → `metal_create_texture_ex` | `glGenTextures` + `glTexImage2D(RGBA8)` já alocado |
| `LockRect`/`D3DXLoadSurfaceFromMemory`/PNG → `metal_upload_texture[_face]` | conversão D3DCOLOR (`B,G,R,A`) → RGBA, **linhas invertidas**, `glTexImage2D`/`glTexSubImage2D` |
| `SetRenderTarget` → `metal_set_render_target` | FBO por render target (textura) + depth compartilhado |
| `Present` (**`IDirect3DSwapChain9::Present`**) → `metal_present` | `glFinish` → (`glReadPixels` nos frames de dump) → **PNG** `/tmp/frame_NNNN.png` + `[gl] present N: X draws, Y tris` |
| `SetStreamSource`/`DrawPrimitive` (stream 0) | **novo** em `com.c`: submete o VB ao caminho CPU (`draw_up`) — antes **não existia submissão nenhuma** para `DrawPrimitive` de stream (§4) |
| `DrawPrimitiveUP`/`DrawIndexedPrimitive` | já existia (caminho CPU) — agora chega em `metal_draw_tv` |
| shaders (`CreateVertexShader`/`D3DXAssembleShader`) | **não executados**: ver §5 |

Vertex format: `gfx.h` `TVert` (clip space + diffuse + 4 conjuntos de UV) → VBO streaming de
112 B/vert → VS `#version 100` pass-through de clip space, FS `vec4 c = v_col; if (hastex)
c *= texture2D(...)` com alpha-test em `discard` (`ALPHATESTENABLE`/`ALPHAREF`/`ALPHAFUNC`
já decodificados pelo `rs_apply`).

## 4. O que estava faltando e não era só "falta GPU": `DrawPrimitive` não desenhava

O renderer do BFH desenha com `SetStreamSource` + **`DrawPrimitive`** (medido: 14-15 por frame,
`pt=4` e `pt=5`). O `com.c` só tratava `DrawIndexedPrimitive` e `DrawPrimitiveUP`: os draws de
stream caíam no ramo genérico `!strncmp(nm,"Draw",4)`, que **só imprimia**. Nesta card:
`MID_DrawPrimitive` (enum + tabela de nomes, `nargs=4` já correto em `d3d9_tables.h`) e a
submissão `vp = MR32(vb+8) + off + start*stride` → `draw_up(pt, nv, vp, stride)`.
Medido depois: **15 draws/frame** chegam ao rasterizador (era 0).

## 5. Shaders: opção (b) — fallback fixo, com o contrato lido da fonte do efeito

`D3DXAssembleShader` devolve `vs_3_0+END` de 8 bytes (card anterior), então o bytecode é vazio e
o `vsemu` não produz saída: `vs_input_reg()` não mapeia nenhum elemento, `nel==0` e o `com.c` cai
no caminho **fixed-function** (lê posição/cor/UV da *vertex declaration*). Isto é, a opção (b) do
card — *ignorar shaders e desenhar com um VS/PS padrão* — **já era o caminho natural**, e o que
faltava era o *conteúdo* do contrato. Ele foi lido da fonte que o renderer compila
(`FXSRC=<dir>` despeja os 20 programas; o do menu é `fx18_5338_30006db0.hlsl` = `SwiffMenu.fx`):

```hlsl
VS_SHAPE VSShape(float3 Position:POSITION, float4 VtxColor:COLOR0){
    Out.Position = float4(Position.xy, 0, 1);   // PASSTHROUGH (clip space)
    Out.Diffuse  = VtxColor; }
VS_SHAPETEXTURE VSShapeTexture(float3 Position:POSITION){
    Out.Position = mul(float4(Position.xy,0,1), WorldView);   // <-- matriz do efeito
    Out.TexCoord.x = mul(texPos, TexGenS); Out.TexCoord.y = mul(texPos, TexGenT); }
```
Duas famílias de draws convivem no mesmo frame, e os números dizem qual é qual:
draws em **clip space** (glifos: `-0.174 0.284`, UV válida na declaration) e draws em
**espaço de 1/16 px** (`x=-0.5..20479.5`, sem TEXCOORD na declaration). Prova da grade:

```
[ui-space] present 2400: 28748 draws in ui space, raw x=[-1.0 20479.5] y=[-3.0 15359.5]
           -> |x|max/1280=16.000 |y|max/720=21.333
```
`20479.5/1279.97 = 16.000` exato: a *stage* é o backbuffer em subpixels de 1/16 (20480x11520
unidades = 1280x720). O `SetViewport` do renderer é `x=0 y=0 w=1280 h=720` (medido com
`XFORM=1`), ou seja não há letterbox a desfazer.

Logo o fallback fixo desta card é, por draw e só quando os vértices estão fora do volume de
clip (`|x|,|y| > 1.5`):

```
x_ndc = x / (16*W) * 2 - 1        y_ndc = 1 - y / (16*H) * 2
uv    = (x, y) / (16*W, 16*H)     (quando a declaration não tem TEXCOORD)
diffuse = branco                  (quando o stream traz 0x01010101, i.e. "sem cor")
```
Desligável: `GLUIORTHO=0`, `GLUIUNIT=<n>`, `GLUIDIFFUSE=0`. Os draws que chegam em clip space
(`VSShape`, glifos) **não** são tocados — é por isso que o texto "Initializing..."/"Error"/"OK"
sai legível e é a prova de que as duas famílias foram separadas corretamente.

**Limite honesto do §5:** `WorldView`, `TexGenS/T` e `DiffuseColor` são parâmetros de *efeito*
que este renderer **nunca escreve** — medido: `0` chamadas de `SetVector`/`SetMatrix`/`SetValue`
em qualquer `ID3DXEffect` (só `SetTexture`, 7218 em 45 s), e `0` `SetVertexShaderConstantF` no
device. Não há, portanto, o que *encaminhar*: a matriz/UV/cor do passe não existe no runtime, e o
fallback acima é derivado dos próprios vértices. O caminho definitivo continua sendo
HLSL→bytecode D3D9 (a VM `vsemu` e o tradutor MSL já existem noutra árvore).

## 6. Medições do gate (llvmpipe, `LP_NUM_THREADS=2`, 8 cores, sem GPU)

```
[gl] backend up: Mesa | llvmpipe (LLVM 20.1.2, 256 bits) | OpenGL ES 3.2 Mesa 25.2.8
     | 1280x720 offscreen FBO (EGL surfaceless)                      (linha 869 do log)
[gl] present 2:    11 draws,   266 tris, PNG written (1280x720)
[gl] present 60:   15 draws, 24578 tris, PNG written (1280x720)
[gl] present 1500: 15 draws, 684098 tris, PNG written (1280x720)
[stats] present=2400 draws=35924 ... vs=1 ps=1                  (contadores do HLE intactos)
[ui-space] present 2400: 28748 draws ... |x|max/1280=16.000
[gl] present=2460 draws_avg frame_ms_avg=56.71 (17.6 fps) readback_ms=17.73
SIGSEGV / [fatal] ... 0            [missing] ... 3 (baseline)
```
* **Frames apresentados:** 2 460 em 150 s (o `timeout` mata o processo, como no gate anterior).
* **Tempo por frame (medido, não estimado):** `frame_ms_avg = 56.7 ms` → **17.6 fps** em regime
  (o laço do jogo não tem `PACE60`), com `glFinish`+leitura dentro de `metal_present` custando
  **13.5–18.6 ms**; o resto é o raster do llvmpipe no próprio `glFinish`/`glDrawArrays`.
* **Sem o backend** (card C, mesmo binário lógico, stubs inertes): **33.1 fps / 30 ms**. O custo
  do rasterizador real é ≈ **+27 ms por frame** a 1280x720 em software.
* **Draws:** 15 por frame (14–15 no baseline) → a geometria que já existia agora chega ao raster.
* **PNG:** `frame_0002.png` 11 185 cores distintas (PIL) / 4096 na amostragem do runtime,
  99.4 % dos pixels fora da cor do primeiro pixel, bbox cobrindo `[0,4..1276,716]`;
  `frame_1500.png` 5 540 cores distintas.

## 7. Limitações nomeadas (o que ainda não é pixel correto)

1. **JPG não decodificado**: 2 texturas do menu (`500x350`, `728x90`) chegam como
   `[jpg] (pixels not decoded: no decoder)` — as áreas que dependem delas saem pretas. É um
   decodificador a acrescentar (o PNG já está em `d3dxpng.c`).
2. **UV de sub-retângulo aproximada**: o fallback usa `pos/(16*W,16*H)`; para o quad de stage
   inteiro isso é exato, para sub-retângulos é afim (o `TexGen` real nunca chega — §5).
3. **Cor de vértice**: para draws texturizados em espaço ui o stream traz `0x01010101`
   (índice, não diffuse) e o `DiffuseColor` do efeito não existe neste build → branco.
   Objetos que o menu pinta com cor de vértice continuam com a cor do stream.
4. **Estados não entregues ao backend**: `SetTransform`/`SetMaterial`/`SetLight` nunca são
   chamados pelo renderer (medido: 0), então não há matriz fixa a aplicar; `stencil` e
   `scissor` também não (0 chamadas). `CULLMODE` só é aplicado com `GLCULL=1` porque a
   orientação de winding em espaço ui (y para baixo) não foi validada — default: sem culling.
5. **Animações do filme Flash continuam paradas** (frame 60..1500 tem o mesmo md5): é o mesmo
   muro do tick do front end já documentado (`FETICK`/`FIXFRAMETIME`), não do render.
6. `Present` do **device** também chama `metal_present()` (para o caminho NFSU2), mas o BFH usa
   só o do swapchain: não há double-present no BFH (medido: 2460 presents = 2460 frames).

## 8. Arquivos tocados

| arquivo | o que |
|---|---|
| `bfh_gl.c` (**novo**, ≈900 linhas) | backend GL: EGL surfaceless + FBO, texturas, estado, `metal_draw_tv`, PNG writer (zlib), selftest `-DBFH_GL_SELFTEST` |
| `com.c` | `MID_DrawPrimitive` (enum+nome) e a submissão de stream; `metal_present()` no `IDirect3DSwapChain9::Present`; fallback fixo de espaço ui (`uiunit`, ortho, UV, diffuse) + `[ui-space]` por present; `VBDUMP`; `FXVEC` |
| `build_f3d.sh` | troca `bfh_metal_stubs` → `bfh_gl`, remove o `.o` obsoleto do stub, link `-lEGL -lGLESv2` |
| `bfh_metal_stubs.c` | **não é mais compilado** (fica no repo como registro do que era o seam) |

Build/verificação:
```
OUT=/tmp/bfh-gla ./build_f3d.sh
gcc -O1 -w -DBFH_GL_SELFTEST -o /tmp/gltest bfh_gl.c -lEGL -lGLESv2 -lz -lm && /tmp/gltest /tmp/glselftest.png
```
