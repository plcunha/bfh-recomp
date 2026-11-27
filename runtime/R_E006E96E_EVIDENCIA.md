# R_E006E96E — card t_e006e96e: quem chama `SetTransform(WORLD/VIEW/PROJECTION)` no produto (e onde a cadeia do render para)

Binário desta rodada: **`/tmp/bfh-e006e96e`** `1f9b889fe55afaf562a8d0e4ea0f9eeb`
(`build_f3d.sh` + `pool_render_probe.c` novo + `module_watch()`). Jogo: `/root/bfh-work/poc/game`.
Lift usado: `/root/bfh-work/recomp/lift/gen-RendDX9-C` (RendDX9.dll, ImageBase `0x10000000`) e
`gen-exe-F` (bfheroes.exe, `0x400000`). `python/bf2/__init__.py` =
**`612c22961dcc64fd13ed129175d6c4f7`** (conferido depois da rodada, INTACTO).
1 writer (`flock /tmp/bfh_run.lock`), `NETOPIMPL_TXN=9`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`,
`mkdir -p` no GLDUMPDIR, md5 por frame, host faults contados.

---

## 0. Resultado em uma linha

**`SetTransform(WORLD/VIEW/PROJECTION)` tem UM único chamador em todo o produto, e ele não é o
render do mundo: é `hfe::geom::LoadingScreen` (slot `+0x18` da vtable `0x103a2c14`, função
`0x1020a501`).** O mundo do BFH **não passa por `SetTransform`**: passa por parâmetros de efeito
D3DX (`matVIEWPROJ`/`CAMERAPOS`, classe `hfe::geom::Terrain`). Medido na rodada do gate:
`LoadingScreen` instanciado **0×**, `Terrain` **0×**, `Camera` **0×**, `PCO` **0×** no heap —
o cliente fica no front end e o único que desenha é o caminho de **UI** do RendDX9
(site de chamada `0x7001e428`, 10 draws/frame). **O gate (b)/(c) segue NÃO fechado**, e a
premissa do card ("o mundo existe, a câmera existe") está **refutada por medição nesta rodada**.

---

## 1. Tarefa 1 — quem chama `IDirect3DDevice9::SetTransform` (fechada)

### 1.1 O exe não fala com o D3D9 — quem fala é o RendDX9.dll

```
bfheroes.exe: nenhuma ocorrência de "d3d9.dll" / "Direct3DCreate9" / "CreateDevice" nos bytes do PE
RendDX9.dll:  exporta SÓ initDll (0x1020b3e7), deinitDll (0x1020b7f1) e um helper de locks
SwiffPlayer.dll / EasyWeb.dll / dice_py.dll: nenhuma string "d3d9"
```
Ou seja: **todo `SetTransform` do produto sai do `RendDX9.dll`** (liftado em `0x70000000` no
runtime, então `VA_lift + 0x60000000`).

### 1.2 Varredura de TODOS os `call [reg+0xb0]` (slot 44 = `SetTransform`)

`0xb0 = 44*4` é o índice do `IDirect3DDevice9::SetTransform` na vtable do device.
O lift comenta cada instrução original; a varredura foi por comentário
(`call dword ptr [reg + 0xb0]`), em `gen-exe-F` **131** sites e em `gen-RendDX9-C` **26** sites.
O device do RendDX9 é `[[0x1043d060]+0xc]` (pRenderer → campo `+0xc`), e a chamada é
`mov eax,[pRenderer+0xc]; mov ecx,[eax]; push matriz; push tipo; push eax; call [ecx+0xb0]`.

Filtrando por esse device (`0x1043d060` + `[+0xc]` nos 10 comentários anteriores), sobram
**exatamente 3 chamadas, todas na mesma função**:

```
1020a55b  push 3        (D3DTS_PROJECTION)   <- [census] xform P
1020a575  push 0x100    (D3DTS_WORLD)        <- [census] xform W
1020a58c  push 2        (D3DTS_VIEW)         <- [census] xform V
```
bytes medidos no PE em `0x1020a54a..0x1020a58c`:
```
a1 60 d0 43 10          mov eax,[0x1043d060]
8b 40 0c                mov eax,[eax+0xc]
8b 08                   mov ecx,[eax]
8d 55 b0 / 52 / 6a 03 / 50 / ff 91 b0 00 00 00     call [ecx+0xb0]  (3)
```

### 1.3 A função é `hfe::geom::LoadingScreen` (RTTI do próprio PE)

`0x1020a501` é o slot **`+0x18`** da vtable `0x103a2c14`; o RTTI dessa vtable
(CompleteObjectLocator → TypeDescriptor) é **`.?AVLoadingScreen@geom@hfe@dice@@`**
(confirmado também pelo par `0x103a2c04` / `.?AUILoadingScreen@geom@hfe@dice@@`).
A matriz vem de `[ebp-0x50]`, montada por `0x100018c5` + `0x10004de5`, e depois o mesmo bloco
entrega a matriz a `0x10003521` (`ID3DXEffect`-style `SetMatrix`) — é **a tela de carregamento**,
não a câmera do jogador.

### 1.4 Medido: esse chamador nem é instanciado

Novo probe `pool_render_probe.c` (`RPROBE=1`) arma watches de ENTRADA nos corpos liftados via
`module_watch()` (novo em `module.c`: troca o corpo por um wrapper no `module_fn_at`, casando pelo
PONTEIRO do corpo, então pega também entradas interiores). Na rodada de 260 s:

```
[rp] armed LoadingScreen::render  guest=0x7020a501
[rp] armed Terrain vt+0x00        guest=0x70128ee1
[rp] armed Terrain::init vt+0x14  guest=0x70121e06
[rp] armed Terrain vt+0xdc        guest=0x70122f41
[rp] armed Terrain vt+0xec        guest=0x70122c00
[rp] armed RenderView vt+0x00     guest=0x700c1760
[rp] armed BF2Render vt+0x00      guest=0x70009afc
```
**Nenhuma linha `[rp] <fn> #n ...` foi emitida** — os sete corpos tiveram **0 chamadas** em 260 s
(o wrapper imprime as 6 primeiras chamadas e depois 1 a cada 500). E o `[census]` de cada frame
fecha a conta por baixo: `xform V=0 P=0 W=0`.

**Resposta da tarefa 1**: slot **`+0xb0`** (índice 44) da vtable do device
(`[[0x1043d060]+0xc]`), disparado por **`0x1020a501` = `hfe::geom::LoadingScreen` vt
`0x103a2c14` slot `+0x18`**, nas três chamadas medidas `0x1020a55b` / `0x1020a575` / `0x1020a58c`.
Nenhum outro caminho no produto chama `SetTransform`.

---

## 2. Tarefa 2 — o container real de views (fechada, com o mapa trocado)

O card apostava em `[0x116f62c]` (já refutado: é `SquadManager`). O container real do render:

| classe | RTTI (PE) | vtable | tamanho | medido no heap |
|---|---|---|---|---|
| `hfe::dx9rend::BF2Render` (renderer do DLL) | `.?AVBF2Render@dx9rend@hfe@dice@@` | `0x102ea0ec` | 58 slots | **1** (`0x1059dcd0`) |
| `hfe::dx9rend::RenderView` (a view) | `.?AVRenderView@dx9rend@hfe@dice@@` | `0x1035c304` | 39 slots | **6** (primeira `0x105ad620`) |
| `hfe::geom::Terrain` (a malha do mundo) | `.?AVTerrain@geom@hfe@dice@@` | `0x103738c4` | 60 slots | **0** |
| `hfe::geom::LoadingScreen` | `.?AVLoadingScreen@geom@hfe@dice@@` | `0x103a2c14` | 8 slots | **0** |
| `hfe::BF2Render` (lado do exe) | `.?AVBF2Render@hfe@dice@@` | `0xd45718` | 14 slots | — |

As 6 `RenderView` de pé são as views de render-target do front end (cada `TextureRenderer`/ícone
cria a sua), não a view do jogador: nenhuma delas é desenhada por frame (watch do slot `+0x00`
= 0 chamadas) e não existe `Terrain` nem `Camera` para elas desenharem.

### 2.1 A matriz da câmera NÃO viaja por `SetTransform` — viaja por parâmetro de efeito

`hfe::geom::Terrain` vt `0x103738c4`:

```
slot +0x14 = 0x10121e06  -> resolve no constant table do efeito:
      push "matVIEWPROJ" (0x10371754) -> handle em [esi+0x1d0]
      push "CAMERAPOS"   (0x103717fc) -> handle em [esi+0x1d4]
slot +0xc8 = 0x101269c0  -> chama 0x10120a39
0x10120a39 / 0x10122913  -> monta a matriz do mundo:
      mov ecx,[0x1043d060] ; call [ecx->vt[0x5c]]   -> objeto em [Renderer+0xf8]
      call [obj->vt[+0x6c]]  (devolve a matriz A)     <- thunk 0x10007176
      call [obj->vt[+0x68]]  (devolve a matriz B)     <- thunk 0x1000771b
      call 0x1020e3d5        (multiplicação 4x4 — conferida no lift: m1*m2)
      call 0x10003521        (SetMatrix(handle, matriz) do efeito)
```
Isto é: **a view/projeção corrente não fica no Renderer "raiz": fica no objeto que o Renderer
devolve em `vt[0x5c]` = `[0x1043d060]+0xf8`** (corpo `0x1001e174`: `mov eax,[ecx+0xf8]; ret`).
Os slots `+0x68`/`+0x6c` usados são os **desse objeto** (a mesma tupla aparece nas vtables
`0x102e3fd4` `.?AVRendDX9@dx9rend@hfe@dice@@` e `0x102ea0ec` `.?AVBF2Render@dx9rend@hfe@dice@@`).
**Quem instala esse objeto**: os slots **`+0x50` (thunk `0x1000342c`)** e **`+0x58`
(`0x1000b7c1`)** da MESMA classe; os dois corpos (`0x1001e156` e `0x1001e165`) são literais:

```
1001e156: mov eax,[esp+4] ; mov [ecx+0xf8],eax ; mov al,1 ; ret 4
1001e165: mov eax,[esp+4] ; mov [ecx+0xf8],eax ; mov al,1 ; ret 4
```
e `+0x5c` (`0x100011a4` -> `0x1001e174`) é o getter `mov eax,[ecx+0xf8]; ret`.
Falta medir **quem no exe chama `vt[0x50]`/`vt[0x58]` por frame e de onde vem a matriz** — é o
escopo do card filho `t_4f2e7683`.
O que já está provado: **nada nesse caminho chama `SetTransform`** — a matriz vai por parâmetro de
efeito, e o HLE conta esse caminho em `fx mat=` / `fx vec=` (medido `fx mat=0 vec=0`).

---

### 2.2 MEDIDO: quem instala a view corrente por frame (o "produtor" do lado do renderer)

2ª rodada (`CLIT=100`, mesmo gate, `RPROBE=1` com watch nos THUNKS `0x7000342c`/`0x7000b7c1`
das slots `+0x50`/`+0x58`):

```
[rp] Renderer vt+0x50 set   #1 ret=0x7007c373 this=0x1059dcd0 a1=0x1bb0b9d0
[rp] Renderer vt+0x58 set   #1 ret=0x7007c37d this=0x1059dcd0 a1=0x1bb0b9d0
[rp] Renderer vt+0x50 set   #2 ret=0x7007c69b this=0x1059dcd0 a1=0x105ad620
[rp] Renderer vt+0x58 set   #2 ret=0x7007c6a5 this=0x1059dcd0 a1=0x105ad620
... #500 / #1000 / #1500 / #2000 / #2500 (2 pares por frame, alternando)
```
Leitura: o renderer (`this=0x1059dcd0` = o `BF2Render` do heap scan) **troca a view corrente a cada
frame**, alternando dois objetos: `0x1bb0b9d0` e **`0x105ad620` — que é a primeira `RenderView` do
HEAPSCAN** (`[ch] scan RenderView ... first=0x105ad620`). Os dois call sites medidos são
`0x7007c373`/`0x7007c37d` (par A) e `0x7007c69b`/`0x7007c6a5` (par B), ambos dentro do RenderDX9
(corpo liftado `f_1007c1f3`, alcançado pelo thunk `0x10003bc5`). No lift:

```
1007c355: call [edi+0x54]            ; get (contexto atual)
1007c363: call [edi+0x5c]            ; get [Renderer+0xf8]
1007c366: push [ebx+0xc]             ; o objeto vem de [ebx+0xc]
1007c370: call [edi+0x50]            ; SET  [Renderer+0xf8] = [ebx+0xc]
1007c37a: call [edi+0x58]            ; SET  idem (2a via)
```
Ou seja: **a view que o Terrain lê (`matVIEWPROJ`) é instalada pelo próprio renderer por frame a
partir de `[ebx+0xc]` do contexto de render**, e um dos objetos instalados é uma `RenderView`
(`0x105ad620`). O passo que resta — qual campo desses objetos é a view/projeção e quem no EXE chama
o contexto de render — está no card filho `t_4f2e7683`.

### 2.3 MEDIDO: as matrizes da view NÃO são buffers escritos — são derivadas em RenderView

Os dois objetos instalados (`0x1bb0b9d0` e `0x105ad620`) são **`RenderView`** (`vt=0x7035c304`).
Dump dos campos medido no próprio setter:

```
obj 0x1bb0b9d0 vt=0x7035c304 :: +0x0c=0x44555555(853.3) +0x10=0x43f00000(480.0) +0x18=1.0 +0x1c=1.0
                                +0x20=1.2 +0x24=0.01 +0x28=20.0 +0x2c=0.5625 +0x30..0x38=1.0
obj 0x105ad620 vt=0x7035c304 :: +0x0c=0x44a00000(1280.0) +0x10=0x44340000(720.0) (resto idem)
```
Ou seja: `+0xc/+0x10` = largura/altura da view; `+0x3c..+0x38` = parâmetros de projeção.
E os "getters" que o Terrain chama não devolvem buffer estático — **recalculam e devolvem
ponteiro para membros derivados**:

```
RenderView vt[+0x64] = 0x100c11db: lea eax,[ecx+0x3c]; ret          ; &fov/aspect
RenderView vt[+0x68] = 0x100c11df: if (!(flag+0x420 & 1)) 0x1020e9dc(&+0x7c, &+0x4c,&+0x5c,&+0x6c,&+0x3c);
                                    flag &= ~1; return &+0x7c        ; matriz de PROJEÇÃO
RenderView vt[+0x6c] = 0x100c1431: if (!(flag+0x420 & 2)) 0x1020eb47((vt[+0x68]()), &+0xbc);
                                    flag &= ~2; return &+0xbc        ; VIEW*PROJECTION
setter de +0x3c      = 0x100c2171: [ecx+0x3c] = arg; ret 4
```
Isto é a resposta técnica do card: **a matriz da câmera não é escrita por ninguém — é gerada
sob demanda a partir dos parâmetros da `RenderView`** (largura/altura + fov/aspect/near/far em
`+0x3c..+0x6c`), por `0x1020e9dc` (projeção) e `0x1020eb47` (view*proj). Quem ajusta esses
parâmetros é o setter `0x100c2171` e irmãos, chamados pelo renderer/engine — não há buffer de
matriz de câmera para "chegar" ao device.

## 3. Tarefa 3 — medição por frame (o que realmente desenha)

Gate rodado exatamente como no card (`run_gate_e006.sh`, logs em `/tmp/E006_client.log`, 36 812
linhas; `/tmp/E006_gate.txt`):

```
[ch] scan Terrain        vt=0x703738c4 = 0 (first=0x00000000) [pco-periodic]
[ch] scan RenderView     vt=0x7035c304 = 6 (first=0x105ad620) [pco-periodic]
[ch] scan BF2Render      vt=0x702ea0ec = 1 (first=0x1059dcd0) [pco-periodic]
[ch] scan LoadingScreen  vt=0x703a2c14 = 0 (first=0x00000000) [pco-periodic]
[ch] scan Player         vt=0x00df363c = 1 (first=0x1cc62730) [pco-periodic]
[ch] scan PCO            vt=0x00e06254 = 0
[ch] scan CameraTemplate vt=0x00e1e91c = 0
[ch] scan Camera         vt=0x00e1eb3c = 0
```
(5 varreduras periódicas: Terrain=0, Camera=0, PCO=0, LoadingScreen=0 em **5 de 5**;
RenderView=6 e BF2Render=1 em 5 de 5; Player=0 na 1ª — antes do `createPlayer` — e 1 nas 4
seguintes.)

Census por frame (nunca acumulado):

```
present  900: draws=11 shader=0 ff=11 ui=9  lines=0 rt=0 tris=290 | vsc=0 mat=0 | fx mat=0 vec=0 | xform V=0 P=0 W=0
present 1400: draws=11 shader=0 ff=11 ui=10 lines=0 rt=0 tris=332 | vsc=0 mat=0 | fx mat=0 vec=0 | xform V=0 P=0 W=0
present 2000: draws=11 shader=0 ff=11 ui=10 lines=0 rt=0 tris=332 | vsc=0 mat=0 | fx mat=0 vec=0 | xform V=0 P=0 W=0
present 4780: (idem)
[census] first ui draw: vs=0x00000001(prog=yes) decl=0x30001e50 ps=1 site=0x7001e428
[ui-space] present 4780: 10 draws in ui space, raw x=[-0.5 20479.5] y=[-1.0 15359.5]
```
**O site de TODOS os draws do frame é `0x7001e428`, dentro do RendDX9 — o caminho de UI.**
Não há upload de matriz de shader (`vsc=0`, `mat=0`), nem parâmetro de efeito (`fx mat=0`,
`fx vec=0`), nem `SetTransform` (`V=P=W=0`). Nada de mundo é submetido.

---

## 4. Onde a cadeia para (fallback honesto)

```
Camera  = 0 instâncias   (heap, 5 varreduras de 5)
Terrain = 0 instâncias   (heap, 5/5)
PCO     = 0 instâncias   (heap, 5/5)
Player  = 1 instância    (0x1cc62730; 0 na varredura anterior ao createPlayer)
```
O cliente sobe, carrega settings/menu (`mods/bfheroes/Menu_client.zip`), registra a janela
`BFHeroes.Frame` e **fica no front end**: não há `loadLevel`, não há mapa, não há entidade de
mundo. Consequência direta e medida:

* a cadeia `Camera -> Renderer(+0x68/+0x6c) -> matVIEWPROJ -> Terrain` **para antes do primeiro
  elo**: não existe câmera nem terreno para o renderer desenhar;
* o único `SetTransform` do produto (`LoadingScreen`) **também não existe** — 0 instâncias;
* portanto a frase do card "o mundo existe, o jogador existe, a câmera existe" **não se sustenta
  nesta rodada**: existe 1 `Player` (objeto de roster/front end), e mais nada.

O ponto exato onde a cadeia para: **a criação dos objetos de mundo do lado do cliente**
(`hfe::geom::Terrain` / `hfe::world::Camera`), que só acontece no carregamento de nível — evento
que o cliente nunca recebe nesta configuração (o servidor manda 3/5/9 e o roster, mas nenhum
`loadLevel`/spawn; os cards anteriores já mediram `GameServer::vt[0x20]=0x4e3d86` com 0 chamadas e
o muro `classe Backend sem instância (0x66f1f5)`).

---

## 5. Gate

```
(a) chamador de SetTransform identificado com endereço e medido:
    FECHADO (estático + medido): device slot +0xb0 ([[0x1043d060]+0xc]);
    FUN_1020a501 = hfe::geom::LoadingScreen vt 0x103a2c14 slot +0x18;
    PROJECTION 0x1020a55b · WORLD 0x1020a575 · VIEW 0x1020a58c;
    matriz [ebp-0x50] por 0x100018c5+0x10004de5; 0 chamadas em 260 s (RPROBE);
    LoadingScreen no heap = 0.
(b) [census] V/P/W != 0 e mat != 0: NAO
    xform V=0 P=0 W=0 · vsc=0 mat=0 · fx mat=0 vec=0 em todos os frames reportados.
(c) PNG com md5 novo: NAO
    frame_0900 = 1cfe5fedfdc973ec464a528e0207898d   (lista de exclusão)
    frame_1400 = d8b49a883e20600b8945e574142ccaae   (lista de exclusão)
    frame_2000 = d8b49a883e20600b8945e574142ccaae
rc=124 (cliente vivo até o timeout) · host faults >= 1000 (1 rip x997, benigno)
```

**O critério (b) do card é um proxy inválido para este engine.** Ele pede
`SetTransform(WORLD/VIEW/PROJECTION) != 0` como prova de que o mundo foi submetido, mas no BFH o
mundo é submetido por **parâmetros de efeito** (`matVIEWPROJ`/`CAMERAPOS`), e o único usuário de
`SetTransform` é a tela de carregamento. Fechar (b) exigiria ou (i) ligar a `LoadingScreen` na
mão, ou (ii) um `SetTransform` sintético — os dois são exatamente o "atalho" que o card proíbe.
O sinal correto de sucesso neste engine é `fx mat != 0` (e `Terrain != 0` no heap).

---

## 6. Knobs novos (default OFF; sem env o binário se comporta como o anterior)

* `RPROBE=1` — `pool_render_probe.c`: watches de entrada em 7 corpos do RendDX9
  (`LoadingScreen::render`, `Terrain vt+0/+0x14/+0xdc/+0xec`, `RenderView vt+0`,
  `BF2Render vt+0`), contando chamadas e imprimindo `ret`/`this`/args das 6 primeiras.
  Implementado com `module_watch()` novo em `module.c` (casamento pelo ponteiro do corpo liftado;
  custo zero quando a tabela está vazia).
* `HEAPSCAN` (`PCODBG=1 PCODBG_AT=1200`) agora inclui `Terrain`, `RenderView`, `BF2Render` e
  `LoadingScreen` além dos 8 objetos antigos.

Arquivos tocados (backups `.bak-t_e006e96e` ao lado): `module.c`, `module.h`, `main.c`,
`pool_local_probe.c`, `build_f3d.sh`; novo: `pool_render_probe.c`, `run_gate_e006.sh`.

---

## 7. Próximo endereço (para o card seguinte)

1. **Ligar o carregamento de nível no cliente** é o pré-requisito real de qualquer matriz: enquanto
   `Terrain`/`Camera` forem 0 no heap, não existe o que renderizar. O caminho é o evento de
   level-load do engine (não é handler GM; ver §4 e o card t_814d3912).
2. Quando existir nível, o sinal de sucesso do render é **`fx mat != 0`** no `[census]`
   (parâmetro `matVIEWPROJ`), não `xform V/P/W`.
3. Se algum dia a `LoadingScreen` for criada pelo front end, ela é a prova mais barata de que o
   caminho `SetTransform` do produto funciona: `[ch] scan LoadingScreen != 0` seguido de
   `xform V=P=W != 0` no mesmo frame.
