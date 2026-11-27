# R_4F2E7683 — quem ESCREVE a view/projeção do Renderer (e o que falta para existir Terrain/Camera)

Card **t_4f2e7683** (origem: t_e006e96e). Binário desta rodada: **`/tmp/bfh-4f2e7683`**
md5 **`48e51d18a06545db54179b56ef20e9ec`** (`build_f3d.sh`, `OUT=/tmp/bfh-4f2e7683`,
`pool_render_probe.c` reescrito). Jogo: `/root/bfh-work/poc/game`.
Lift: `recomp/lift/gen-RendDX9-C` (RendDX9.dll, ImageBase `0x10000000`) e `gen-exe-F`.
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (conferido depois da rodada, INTACTO).
1 writer (`flock /tmp/bfh_run.lock`), `NETOPIMPL_TXN=9`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`,
`mkdir -p` no GLDUMPDIR, md5 por frame, host faults contados.
Rodadas: **4F2E_Q** (CLIT=80, validação dos watches), **4F2E** (gate, CLIT=260),
**4F2E_HOST** (`FORCEHOST=1`, tarefa 2), **4F2E_F** (gate final com o watch da factory do Terrain).

---

## 0. Resultado em uma linha

**A view e a projeção não são ESCRITAS em lugar nenhum: são derivadas sob demanda dos campos da
`hfe::dx9rend::RenderView`.** O que o jogo escreve são os *parâmetros* (eixos, olho, fovy/aspect/
near/far) — medido: **setters ≥10 000 / ≥5 000 chamadas por rodada**, e os **getters que montam as
matrizes = 0 chamadas**, porque não existe consumidor (`Terrain` = 0 no heap, factory do Terrain
= **0 chamadas**). A cadeia do render do mundo para **antes do primeiro elo**: a instanciação do
mundo. Com isso o gate fecha (a) e falha honestamente (b)/(c).

---

## 1. Tarefa 1 — o PRODUTOR da matriz (FECHADA por medição)

### 1.1 O objeto: `[Renderer+0xf8]` é uma `hfe::dx9rend::RenderView`

`[0x1043d060]` = Renderer (`hfe::dx9rend::BF2Render`, vt `0x102ea0ec`, RTTI
`.?AVBF2Render@dx9rend@hfe@dice@@`, confirmado no PE). O getter `vt+0x5c` (`0x100011a4` →
`0x1001e174`: `mov eax,[ecx+0xf8]; ret`) devolve o objeto cujas matrizes o Terrain usa — e ele é a
**`RenderView`** (vt `0x1035c304`, 39 slots, RTTI `.?AVRenderView@dx9rend@hfe@dice@@`), a mesma
classe dos 6 objetos de render-target do front end (`0x105ad620`, `0x1bb0b9d0`, …).

### 1.2 Mapa de campos da `RenderView` (vtable 0x1035c304) — derivado do disasm + medido

```
+0x18  int    modo           (1 = ramo "ortho"/outro; 0 = perspectiva manual)   setter vt+0x48
+0x24  float  fovy (rad)     1.047 (=60°)            setter vt+0x1c 0x100c0fe3
+0x28  float  zn (near)      0.010                    setter vt+0x30 0x100c10d2
+0x2c  float  zf (far)       1000 / 765 / 14.84       setter vt+0x38 0x100c10f8
+0x30  float  aspect        0.75 (4:3) / 0.5625 (16:9) setter vt+0x40 0x100c111e
+0x34  float  fovy alt       1.0                       setter vt+0x50 0x100c116f  (0 chamadas)
+0x38  float  aspect alt     1.0                       setter vt+0x58 0x100c11a5  (0 chamadas)
+0x3c  Vec3   eixo X da view  (1,0,0)                  setter vt+0x60 0x100c1406  <-- POR FRAME
+0x4c  Vec3   eixo Y          (0,1,0)
+0x5c  Vec3   eixo Z          (0,0,1)
+0x6c  Vec3   OLHO/câmera     (0,100,0)  (medido; vira o parâmetro CAMERAPOS)
+0x7c  Mat4   VIEW            (0x1020e9dc: colunas = eixos, 4ª linha = -dot(eixo, olho))
+0x13c Mat4   PROJEÇÃO        (0x100c12f0: de fovy/aspect/zn/zf; modo==1 → 0x10216fa0)
+0xfc  Mat4   PROJEÇÃO*VIEW   (0x100c123b: chama vt+0x6c e vt+0x68 e multiplica em 0x1020e3d5)
+0x420 u32    dirty (bit0 view, bit1 projeção)   +0x424 u32 dirty (0xf = todas)
+0x428/0x429  bytes "recalcular" (setados por TODOS os setters)
```

Valores medidos em runtime (`[rp] this=... fov=... basis ...`), ex.: `0x105ad620`
(modo 0, fov 1.200, zn 0.010, zf 400, +30=0.562, eixos (1,0,0)/(0,1,0)/(0,0,1), olho (0,100,0)).

### 1.3 Os SETTERS (slots que gravam os campos) — resposta do item 1

Todos marcam `[+0x424]=0xf` e `[+0x428]=[+0x429]=1` (sujeira), exceto o de +0x3c que marca
`[+0x420]=3` (as duas matrizes):

| slot | corpo | campo | endereço no `.text` |
|---|---|---|---|
| +0x1c | `0x100c0fe3` | `+0x24` fovy | 0x100c0fe3 |
| +0x30 | `0x100c10d2` | `+0x28` zn   | 0x100c10d2 |
| +0x38 | `0x100c10f8` | `+0x2c` zf   | 0x100c10f8 |
| +0x40 | `0x100c111e` | `+0x30` aspect | 0x100c111e |
| +0x48 | `0x100c1144` | `+0x18` modo | 0x100c1144 |
| +0x50 | `0x100c116f` | `+0x34` | 0x100c116f |
| +0x58 | `0x100c11a5` | `+0x38` | 0x100c11a5 |
| **+0x60** | **`0x100c1406`** | **`+0x3c` Vec3 (eixo da view)** | **0x100c1406** |

(`+0x60` copia 12 B por `0x10006546` — literal: `push [esp+8]; lea ecx,[esi+0x3c]; call 0x10006546;
mov [esi+0x420],3`.)

### 1.4 Os GETTERS — as matrizes (correção da premissa do card)

O card supunha `+0x6c` = view e `+0x68` = projeção. **Medido o contrário:**

```
vt+0x68 = 0x100c11df  ->  calcula em +0x7c e devolve &+0x7c   = VIEW
                          (0x1020e9dc: colunas 0..2 = +0x3c/+0x4c/+0x5c;
                           4ª linha = -dot(eixo, vec3 em +0x6c) por 0x100c1aa3 → translação)
vt+0x6c = 0x100c1431  ->  0x100c12f0 grava +0x13c e devolve &+0x13c = PROJEÇÃO
                          (modo==1 → 0x10216fa0(+0x13c, +0x34, +0x38, +0x28, +0x28+0x2c) =
                           D3DXMatrixPerspectiveFovLH; senão cálculo manual com 0x10004de5)
vt+0x84 = 0x100c123b  ->  +0xfc = (projeção) * (view)  via 0x1020e3d5
vt+0x64 = 0x100c11db  ->  devolve &+0x3c (o primeiro eixo)
```

Prova da ordem: `0x100c123b` empilha primeiro o resultado de `vt+0x6c` e depois o de `vt+0x68`;
`0x1020e3d5` lê `edx=[esp+4]` (1º arg = o último empilhado) e `esi=[esp+0xc]`, e calcula
`out[i][j] = Σk edx[i][k]*esi[k][j]` ⇒ **out = (+0x13c) × (+0x7c) = PROJEÇÃO × VIEW**.
O `hfe::geom::Terrain` (`0x10120a39`) faz exatamente esse par (`call [edi+0x6c]`, `call [edi+0x68]`,
`0x1020e3d5`, `0x10003521` = `SetMatrix("matVIEWPROJ")`) e, em `0x10120a91..0x10120aab`, monta
**`CAMERAPOS` = Vec4(&+0x6c, w=1.0)** por `0x100074fa` + `0x10002644` em `[Terrain+0x398]`.
Ou seja: **a posição da câmera viaja como parâmetro de vetor separado; a matriz "view" carrega só
a rotação + a translação derivada dela.**

### 1.5 MEDIDO: quem chama os setters (por frame) — 260 s, `RPROBE=1`

```
[rp] RV vt+0x60 set +0x3c     #5000   ret=0x7007c41d   (12 amostras)  <- POR FRAME
[rp] Renderer vt+0x50 set     #10000  ret=0x7007c69b / 0x7007c373
[rp] Renderer vt+0x58 set     #10000  ret=0x7007c6a5 / 0x7007c37d
[rp] RV vt+0x1c set +0x24     #4      ret=0x7004e903 0x7004ea57 0x7007be49
[rp] RV vt+0x30 set +0x28     #4      ret=0x70052961 0x70052979 0x70052994 0x7007be1c
[rp] RV vt+0x38 set +0x2c     #4      ret=0x7004e91b 0x7004ea42 0x7007be2b 0x00472e80
[rp] RV vt+0x40 set +0x30     #4      ret=0x7004e8c8 0x7002aeca 0x7002af0a 0x700246f6
[rp] RV vt+0x48 set +0x18     #2      ret=0x7007be0d
[rp] RV vt+0x50 set +0x34     #0
[rp] RV vt+0x58 set +0x38     #0
[rp] RV vt+0x68 proj          #0      <- a matriz de projeção NUNCA é montada
[rp] RV vt+0x6c view          #0      <- a matriz de view NUNCA é montada
[rp] RV vt+0x84 view*proj     #0
```

Traduzindo os `ret` (VA = ret − `0x60000000`, casado com `recomp/work/bfheroes.functions.txt`
e com as vtables do PE):

| chamador | quem é | o que escreve |
|---|---|---|
| `0x7007c41d` | **`FUN_1007c1f3` = `hfe::dx9rend::TextureRenderer::render`** (vt `0x102f22dc` slot +0x14, thunk `0x10003bc5`) | `+0x3c` (eixo da view) a cada frame, com o Vec3 vindo do objeto de transform `[ebp+0x7c]` (vt+0x1c/vt+0x20) |
| `0x7007c373/0x7007c37d` e `0x7007c69b/0x7007c6a5` | mesmo `TextureRenderer::render` | instala `[Renderer+0xf8]` (as duas views: `0x1bb0b9d0` e `0x105ad620`) 2× por frame |
| `0x7004e8xx…0x7004eaxx` | **`FUN_1004e824` = `BF2Render::vt+0x1c`** | setup da RenderView criada (fov/zn/zf/eixos) |
| `0x700529xx` | **`FUN_100528f9` = `BF2Render::vt+0x28`** | `+0x28`/`+0x2c` e copia `+0x3c` de outra RenderView (`a1=0x105ad65c`) |
| `0x700246f6` / `0x7002aexx` | **`FUN_1002468c` (BF2Render vt+0x10)** / `FUN_1002abfd` | `+0x30` (aspect) |
| `0x7007bexx` | `FUN_1007bda3` | modo/zn/zf/fovy — é ele que cria a RenderView por `[0x10467948]->vt[0x30]` (ClassManager) |
| **`0x00472e80`** | **o EXE, `FUN_00472c98`** (`call [edx+0x38]` em `0x472e7d`) | **`+0x2c` (far) = `0x443f4000` = 765.0** — a ÚNICA escrita de matriz/parâmetro vinda do exe, medida 1× |

Leitura: **não existe matriz chegando de fora.** O renderer instala uma `RenderView` por frame, e o
que ele atualiza por frame é o *eixo* dela (`+0x3c`) a partir de um transform do lado do exe; a
projeção é configurada uma vez no setup. A matriz só é materializada quando alguém pede — e nesta
configuração **ninguém pede** (§2).

---

## 2. Tarefa 2 — o que falta para o mundo existir (medido: falta a INSTANCIAÇÃO)

### 2.1 O caminho de criação do `Terrain` (estático, com endereços)

```
string "dice.hfe.geom.Terrain"        = 0x1036c7d0   ("dice.hfe.geom.TerrainEditable" = 0x1036c7b0)
registro (classe GeomModule, vt 0x102f44e8 slot +0x10)
                                      0x10100d3a  -> [0x10373a70] (ClassManager do modulo)
factory                               0x100ca6a0  -> new(0x778) + ctor 0x10123f4d
```
O registro **roda**: medido 1 chamada, `[rp] GeomModule::reg 10100d3a #1 ret=0x008609d5`
(o chamador é o **exe**, `0x8609d5`). A **factory tem 0 chamadas** (`[rp] TerrainFactory 100ca6a0`
nunca emitiu hit em 260 s) ⇒ a classe *existe*, mas nada a instancia.

### 2.2 Heap e frame (5 varreduras, 260 s, gate canônico)

```
[ch] scan Terrain       vt=0x703738c4 = 0  (first=0x00000000)  5/5
[ch] scan Camera        vt=0x00e1eb3c = 0  (first=0x00000000)  5/5
[ch] scan PCO           vt=0x00e06254 = 0                      5/5
[ch] scan RenderView    vt=0x7035c304 = 6  (first=0x105ad620)  5/5
[ch] scan BF2Render     vt=0x702ea0ec = 1  (first=0x1059dcd0)  5/5
[ch] scan LoadingScreen vt=0x703a2c14 = 0                      5/5
```

### 2.3 O experimento da tarefa 2: `FORCEHOST=1` + `CGLSRV=1` (rodada 4F2E_HOST, CLIT=160)

`FORCEHOST=1` reescreve o `v_arg1` dos `.con` de `GameModes/` para `"host"` (libera os 62
`Object.create` de `GamePlayObjects.con`), `CGLSRV=1` força `byte[cgl+0x51]=1`, mais
`DTORGUARD=1 OPSAVEREG=1 NOASSERT=1`. Resultado medido: **`Terrain=0`, `Camera=0`, `PCO=0`**,
`draws=11 ui=10 tris=332`, `fx mat=0`, PNGs `1cfe5fed…`/`d8b49a88…` — **idêntico ao gate.**
O rótulo "host" sozinho **não** dispara o level load.

### 2.4 O ponto exato onde a cadeia para

```
Camera/PlayerCamera (0 criações)  ->  RenderView da view do mundo (só as 6 de render-target existem)
   ->  setters de view/projeção   (rodam, mas numa view de UI/ícone, não do mundo)
   ->  getters vt+0x68/vt+0x6c    (0 chamadas: nenhum consumidor pede a matriz)
   ->  matVIEWPROJ / CAMERAPOS    (0 uploads: fx mat=0, fx vec=0)
   ->  Terrain                    (0 instâncias; factory 0x100ca6a0 = 0 chamadas)
```
O elo que falta é **a instanciação do mundo pelo level load** — o mesmo muro já medido nos cards
anteriores (`GameServer::vt[0x20]=0x4e3d86` desiste; `classe Backend sem instância 0x66f1f5`).
A diferença para este card: agora está medido do lado do render — **a pipeline de matriz está
inteira e funciona; falta o objeto de mundo que a consuma.**

---

## 3. Gate

```
(a) setters da view/projeção identificados com endereço, campo e chamador por frame medido:
    FECHADO. vt+0x60 (0x100c1406) grava +0x3c, chamado 5000x por 0x1007c41d
    (TextureRenderer::render); vt+0x50/+0x58 do BF2Render instalam [Renderer+0xf8]
    10000x cada (0x1007c69b/0x7007c373 e 0x7007c6a5/0x7007c37d); projeção montada
    por 0x100c12f0 a partir de +0x18/+0x24/+0x28/+0x2c/+0x30/+0x34/+0x38
    (setters +0x1c/+0x30/+0x38/+0x40/+0x48 = 4 chamadas de setup; exe escreve far=765.0
    em 0x00472e80). Getters vt+0x68/vt+0x6c = 0 chamadas.
(b) [census] com fx mat != 0: NAO
    draws=11 shader=0 ff=11 ui=10 lines=0 rt=0 tris=332 | vsc=0 mat=0 | fx mat=0 vec=0 |
    xform V=0 P=0 W=0   (todos os frames amostrados, incl. 5040)
(c) PNG com md5 novo: NAO
    frame_0900 = 1cfe5fedfdc973ec464a528e0207898d  (lista de exclusão)
    frame_1400 = d8b49a883e20600b8945e574142ccaae  (lista de exclusão)
    frame_2000 = d8b49a883e20600b8945e574142ccaae  (lista de exclusão)
rc=124 (cliente vivo até o timeout) · faulttotal 1000 (4 rips; 1 recorrente x997, benigno)
```

**Veredito: (a) FECHADO por medição; (b) e (c) NÃO, e o motivo é único e medido — `Terrain`
nunca é instanciado (factory 0 chamadas), então não há mundo para submeter.** Não usei nenhum
atalho (nada de `SetTransform` sintético, nada de `LoadingScreen` forçada).

---

## 4. Knobs e arquivos

* `RPROBE=1` (`pool_render_probe.c` reescrito): 16 watches de ENTRADA via `module_watch()` —
  3 getters (`0x100c11df`/`0x100c1431`/`0x100c123b`, despejam as 16 floats da matriz devolvida em
  `eax`), 8 setters da RenderView (`0x100c1406`/`0x100c0fe3`/`0x100c10d2`/`0x100c10f8`/
  `0x100c111e`/`0x100c1144`/`0x100c116f`/`0x100c11a5`, despejam os campos do `this`),
  2 instaladores do renderer (`0x1000342c`/`0x1000b7c1`), `LoadingScreen::render`
  (`0x1020a501`, controle) e o caminho de criação do Terrain (`0x100ca6a0` factory,
  `0x10100d3a` registro). Imprime as 4 primeiras chamadas e depois 1 a cada 500.
* Scripts novos: `run_gate_4f2e.sh` (gate, `BIN`/`MATCH`/`TAG` default para esta rodada) e
  `run_host_4f2e.sh` (o experimento `FORCEHOST=1` da tarefa 2).
* Arquivos tocados: `pool_render_probe.c` (backup `.bak-t_4f2e7683`). **Nenhum outro arquivo**
  (`win32_ext.c`/`com.c`/`msvcp_str.c`/`fileio.c`/`module.c` intactos; `module_watch` já existia).
* Binário: `/tmp/bfh-4f2e7683` md5 `48e51d18a06545db54179b56ef20e9ec`.

## 5. Próximo endereço

1. O elo a atacar é **a instanciação do mundo**, não o render: a factory `0x100ca6a0` tem 0
   chamadas e o registro da classe (`0x10100d3a`) roda 1× chamado pelo exe em `0x8609d5`.
   Medir o ClassManager `[0x10467948]->vt[0x30]/vt[0x48]` (create by id/name) e descobrir qual id
   corresponde a `dice.hfe.geom.Terrain` — com isso, o primeiro create de mundo é observável.
2. Quando existir `Terrain`, o sinal de sucesso é `fx mat != 0` no `[census]` (parâmetro
   `matVIEWPROJ`) **e** `[rp] RV vt+0x68 proj` / `vt+0x6c view` com contagem > 0 — os dois watches
   já estão armados neste binário.
3. `CAMERAPOS` sai de `RenderView+0x6c` (medido em `0x10120a91..0x10120aab`): quem escrever o olho
   da câmera do jogador escreve ali. Não há setter de vtable para `+0x6c` na faixa `+0x1c..+0x60`.
