# R32 — Card t_65d3172d: quem liga textura no RendDX9, e por que não ligava

Binário do gate: **`/tmp/bfh-r32f`** (o ponto de partida era `/tmp/bfh-crt` md5
`3ab252ca109f725ac8246cc480ca6458`).
Gate: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-r32f ./bfheroes.exe`

## 1. O endereço do card (`0x7004b867`) não é um call site — é um `ret 8`

`0x7004b867` é a instrução **depois** do `call [ecx+0x104]` que existe em
`0x7004b84e`:

```
1004b84e: push [esp+8]                 ; tex
1004b852: mov  eax, ds:0x1043d060      ; singleton do renderer
1004b857: mov  eax, [eax+0xc]          ; o device
1004b85a: push [esp+8]                 ; stage
1004b85e: mov  ecx, [eax]              ; vtable do device
1004b860: push eax                     ; this
1004b861: call [ecx+0x104]             ; IDirect3DDevice9::SetTexture (slot 65)
1004b867: ret  8
```

As 8 chamadas com `tex=NULL` são um **unbind único de init** (estágios 0..7) e o
`from 0x7004b867` que o gate antigo mostrava era só o `ret` do wrapper. O wrapper
`dx9::setTexture(stage, tex)` só é alcançado por um array de thunks (o único xref,
`0x1000b915`, é um `jmp` de jump-table de imports): **nenhum código do renderer
chama essa função por frame**. Instrumentar "call site do device" nunca ia achar a
textura — o renderer não fala com o device para estado de material.

## 2. Quem liga textura: `ID3DXEffect`, 19 549 vezes em 90 s

Medido com `D3DXFXLG=1` (90 s, contagem por método do objeto de efeito):

```
19549  ID3DXEffect::SetTexture        <- a textura ENTRA aqui
18394  ID3DXEffect::CommitChanges
17239  ID3DXEffect::BeginPass / EndPass / Begin / End
   76  ID3DXEffect::GetTechnique
   42  ID3DXEffect::GetParameterDesc
   20  ID3DXEffect::SetStateManager   <- o estado do passe vai para cá
```

No **device**, um `FXTRACE` de frame inteira (frames 200 e 201) mostra apenas
`BeginScene, Clear, Get/SetViewport, SetStreamSource, SetVertexDeclaration,
DrawPrimitive, SetRenderTarget, SetDepthStencilSurface, EndScene` — **zero**
`SetTexture`, `SetRenderState`, `SetVertexShader`, `SetPixelShader`, `SetFVF`,
`SetTransform`. Eram ~15 draws por frame (medido: 20 584 draws em 1440 presents).

Ou seja: **todo o estado de material passa pelo `ID3DXEffect` do HLE**, que era um
stub (SetTexture só imprimia, BeginPass/CommitChanges devolviam S_OK sem aplicar,
SetStateManager era ignorado). Nesse desenho nenhuma textura podia chegar a um
draw — independente de a textura ter pixels.

## 3. O caminho arquitetural: o `ID3DXEffectStateManager` do próprio renderer

O D3DX real **não escreve no device**: ele entrega o estado do passe ao
`ID3DXEffectStateManager` instalado por `SetStateManager`. O renderer instala o
dele (20 chamadas) e a vtable foi lida em runtime:

```
mgr=0x1021b050  vtbl=0x702e68f4  (26 slots não-nulos)
 0:7000473c 1:700058b7 2:7000aeac 3:700084b3 4:70003193 5:7000a3b7 6:700016e5
 7:7000407f 8:7000b51e 9:7000b032 10:7000af97 11:700074aa 12:70006a37 13:7000349a
 14:700052d6 15:70007c11 16:7000ad53 17:70002c57 18:700073ec 19:7000b0eb
 20:7000738d 21:70001910 22:70009c1e 23:70007b08 24:700082fb 25:70004a02
 26:0 27:0 28:0 29:0
```

Cada slot é um thunk (`jmp alvo`). Lendo os corpos:

| slot | alvo | o que o corpo mostra | método |
|---|---|---|---|
| 0/1/2 | `0x10049690`/`…ebd`/`…eca` | `*ppv=0`, `inc [eax+8]`, `dec [esi+8]` | QI / AddRef / Release |
| 7 | `0x1004a028` | indexa `base + stage*16` (base `+0x12xx`), 3 args | `SetSamplerState` |
| **8** | `0x1004a09a` | indexa `base + stage*16` (base `+0x1204`), compara o **ponteiro de textura**, marca dirty | **`SetTexture(stage, pTex)`** |
| 9 | `0x10049ef1` | `cmp [ebp+0x10],0x18` (0x18 = `D3DTSS_TEXTURETRANSFORMFLAGS`) e repassa para o slot **0x10c** do device (`SetTextureStageState`) | `SetTextureStageState` |
| 10 | `0x1004a10f` | cache `[obj+0x132c] + type*0x12c` | `SetTransform` |
| 13 | `0x10049719` | compara/escreve `[obj+0x1e80]` + flag `+0x1e84` | `SetPixelShader` |
| 25..28 | — | `ret 0x8` / zerados | os `Get*` finais |

**Confirmado por causa e efeito em runtime** (`FXMGR=8`): chamar o slot 8 com
`(stage=0, tex)` faz o device receber `SetTexture` **vindo do código do próprio
renderer**:

```
[fxmgr] slot 8 SetTexture(stage=0 tex=0x30007680) -> 0x00000000
[SetTexture] NON-ZERO #4 stage=0 tex=0x30007680 metal=0 from 0x7004b867 fx=0x00000000
```

(`from 0x7004b867` = o wrapper do renderer; `fx=0` = não foi o nosso bind direto.)

## 4. O que foi implementado

**(a) Um único caminho de bind** (`com.c`): `dev_bind_texture(stage, tex, site,
from_fx, param)` reúne o que o handler do device já fazia (`g_raw_tex`,
`g_bind_tex`, `g_tex_stage`, `g_cur_tex`, contadores) e é usado pelo device **e**
pelo efeito.

**(b) O efeito guarda e aplica o parâmetro** (`fx_record_texture` /
`fx_apply_textures`): `SetTexture(hParam, pTex)` grava (efeito, parâmetro,
textura); `BeginPass`/`CommitChanges` aplicam — no device **e** no state manager
do renderer (slot 8, ligado por padrão; `FXMGR=0` desliga, `FXMGR=<n>` sonda
outro slot). O **estágio** sai do próprio `.fx`: o D3D9 numera os samplers na ordem
de declaração, então `fx_stage_from_source()` procura
`sampler … sampler_state { Texture = <Nome>; }` no fonte do efeito e devolve o
índice; sem nome (este build resolve o parâmetro no renderer e passa handle NULL)
cai em ordem de primeira aparição.

**(c) Os fontes dos efeitos existem e foram lidos** (`FXSRC=<dir>`): o renderer
compila **20** programas HLSL obfuscados (`/*#OBF#*/`). O do menu é
**`SwiffMenu.fx`** (5 338 B):

```hlsl
float4x4 WorldView :TRANSFORM;  float4 DiffuseColor :DIFFUSE;
float4 TexGenS :TEXGENS;        float4 TexGenT :TEXGENT;
texture  TexMap :TEXTURE;       float  Time :TIME;
sampler  TexMapSampler = sampler_state{ Texture=<TexMap>; AddressU=Wrap; MinFilter=Linear; ... };
technique ShapeTextureWrap { pass P0 { VertexShader = compile vs_1_1 VSShapeTexture();
                                      PixelShader  = compile ps_1_1 PSRegularWrap(); } }
```

**(d) PNG decodificado** (`d3dxpng.c`, novo arquivo): as texturas que o menu liga
são PNG (1024x768, 470x354, 728x90 …) e o caminho
`D3DXCreateTextureFromFileInMemory` criava o objeto **sem pixels**
("pixels not decoded"). Decodificador para o subconjunto que o jogo usa (8/16 bits,
tipos 0/2/3/4/6, filtros 0–4, vários IDAT; entrelaçado é **recusado pelo nome**).
Agora as pixels vão para o buffer de nível 0 que o `LockRect` entrega (`t+32`) e
sobem para o back end quando existe. **Verificação**: `png_decode_bgra32` compilado
fora do runtime e comparado byte a byte com o PIL sobre **2049 PNGs** do
`mods/bfheroes` → **2049 idênticos, 0 divergentes, 0 falhas**.

**(e) Observabilidade**: o gate mata o processo por timeout, então o relatório de
saída (`com_report`) nunca rodava e todo contador era ilegível. Novas linhas:
`[stats]` a cada 60 presents (frames, draws, binds, textura em stage 0, vs/ps) e
`[draw]` para os primeiros draws com textura no estágio 0.

## 5. Gate (binário `/tmp/bfh-r32f`, 240 s, `DSET=1`)

```
SetTexture] NON-ZERO ..................... 8 (era 0 no ponto de partida)
  #1 stage=0 tex=0x30007680 from 0x7018c2d5 fx=0x30006db0  (ID3DXEffect::SetTexture)
  #4 stage=0 tex=0x30007680 from 0x7004b867 fx=0x00000000  (state manager -> device)
[draw] #1 DrawPrimitive pt=5 prims=62 verts=64 tex=0x30007680 vs=1 ps=1
Present ................................. 7 200 frames em 216 s = ~33 fps (ver §6)
draws ................................... 107 872, 14-15 por frame
comparação 120 s com F2_PRESENTLOG ...... antigo 3 153 presents / novo 3 183 (sem regressão)
SIGSEGV / [fatal] ....................... 0
[missing] ............................... 3 (baseline: 0x949b5c, 0xb00001, 0x40100a)
metal= .................................. 0 SEMPRE — este binário não tem back end
```

`metal != 0` **não é alcançável neste binário**: `bfh_metal_stubs.c` declara
`metal_available() == 0` (backend Metal/web fora desta árvore). O item do gate
"metal != 0 quando há back end" é vazio aqui, e o log diz isso em cada bind.

Artefato promovido: `/tmp/bfh-r32f` foi copiado para **`/tmp/bfh-crt`** (mesmos
bytes, md5 `fed7c01a387d257c316975a3f26905a4`; o binário do R31 ficou em
`/tmp/bfh-crt-r31`, md5 `3ab252ca…`) e **re-verificado pela linha de comando do
card**: 150 s, `SetTexture] NON-ZERO = 8`, 0 `[fatal]`, `[missing] 3`,
`present=3840`, `draws=57460`.

## 6. Frames por segundo (medido, não estimado)

As linhas `[stats]` saem a cada 60 presents e o log do cliente FESL carrega
relógio de parede, então a taxa sai da diferença entre a primeira e a última:

```
present=60   @ 07:31:52          (o laço começa aqui)
present=7200 @ 07:35:28     ->  (7200-60) / 216 s = 33,1 fps
```

Controle contra o binário antigo, mesma janela de 120 s e mesmo overhead
(`F2_PRESENTLOG=1`, que imprime TODO present): **3 153** presents no antigo ×
**3 183** no novo — a instrumentação nova não custa frame. (O `~21 fps` do R31 era
o próprio `F2_PRESENTLOG` por frame pesando; sem esse print o laço faz ~33 fps.)

## 7. O muro seguinte, nomeado (o que "menu em pixel" ainda precisa)

1. **Back end**: `metal_available() == 0` neste binário — nada é rasterizado. Todo
   o estado e as texturas ficam registrados; o rasterizador (Metal/WebGL) vive
   noutra árvore, que esta card não pode tocar.
2. **Estado do passe além de textura**: o manager tem `SetRenderState` (6),
   `SetSamplerState` (7), `SetTextureStageState` (9), `SetTransform` (10),
   `SetViewport` (11), `SetVertexShader` (12), `SetPixelShader` (13), `SetFVF` (14)
   e `SetVertexDeclaration` (15) na mesma vtable medida. Nada disso é entregue
   ainda — o `SwiffMenu.fx` depende de `AddressU/V`, `MinFilter` e do
   `AlphaTestEnable` que estão no `sampler_state`/`pass`.
3. **Os shaders do efeito são HLSL compilados por D3DX**
   (`compile vs_1_1 VSShapeTexture()`): este runtime não tem compilador HLSL —
   `D3DXAssembleShader` devolve `vs_3_0 + END` de 8 bytes, e é isso que está em
   `g_cur_vs=1`/`g_cur_ps_id=1`. Sem o VS do passe não existem nem as UVs
   (`TexGenS/T` → `:TEXGENS`/`:TEXGENT`) nem a projeção (`WorldView` →
   `:TRANSFORM`), e o PS é o que amostra `tex2D`. **É o ponto que muda
   arquitetura**: ou entra um compilador HLSL→bytecode D3D9 (o runtime já tem a VM
   de VS/PS e o tradutor para MSL), ou as técnicas usadas pelo menu são escritas
   como bytecode à mão (são 9 funções pequenas, todas no `SwiffMenu.fx`).
