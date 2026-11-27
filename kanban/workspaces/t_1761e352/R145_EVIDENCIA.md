# R145 — o buffer de 148,8 MB era o `Elements` do `D3DXPARAMETER_DESC`: o HLE escrevia o desc no **handle** (args trocados); `Game::loadLevel` agora RETORNA e o nível fica ATIVO (`[game+0x110]=2`)

Card **t_1761e352**. Rodadas deste card: **R145A** (D3DXFXLG, pré-fix), **R146A** (pós-fix),
**R147A/R148A** (GTRACE, inútil: chamadas diretas não passam pelo dispatch), **R149A** (GTRACE export
dice_py), **R150A/R151A** (sonda PYTS), **R152A** (A/B pré-fix), **R153A** (A/B pós-fix, D3DXFXLG),
**R154A/R155A** (PYINIT), **R156A/R157A** (gate), **R159A** (baseline de regressão).
Binário de gate: **`/tmp/bfh-crt` md5 `aef767ff4f507665567ddd2e9dd87597`** (build `OUT=/tmp/bfh-r155
./build_f3d.sh`, 594 665 984 B); pré-fix medido: `/tmp/bfh-r145` md5 `7335e78b…` (o
`bb2143dc…` do card já não existia quando este card começou: às 06:30 outro build o substituiu).

---

## 0. Resultado em uma linha

O `[heap] BIG alloc 19,6 → 29,4 → 44,1 → 66,1 → 148,8 MB` **não é** um `d3dx_hle.c` nem um shader: é um
`std::vector<std::string>` (`sizeof(std::string)=0x1c`) que o **próprio RendDX9** enche num laço
`push_back` limitado por `D3DXPARAMETER_DESC.Elements` — e esse campo **nunca era escrito** porque o
HLE de `ID3DXEffect`/`ID3DXEffectCompiler` (`com.c`, `fx_call`) tratava o **primeiro** argumento de
`Get*Desc` como descritor e o **segundo** como handle. Corrigida a ordem (4 `Get*Desc` + `GetString`),
o `Elements` fica 0, o laço não roda, **não existe mais `BIG alloc` nem `arena exhausted`** (A/B
medido) e o `Game::loadLevel` **retorna `al=1`**, monta os dois `Levels/seaside_skirmish/*.zip` e
escreve o marcador de mundo ativo **`[game+0x110]=2`**. Faltam, para o PNG do gate, dois muros
**nomeados** (nenhum deles é o buffer): o **cliente não chama `Py_Initialize`** (knob `PYINIT`) e o
nome de nível passado a `loadLevel` **não leva o prefixo `Levels/`** (knob `FORCELEVEL_GAMENAME`).

---

## 1. A cadeia do `operator new`, do guest até o `size`

O `[heap] BIG alloc` imprime `ret=0x7002d787` / `0x7002c7e7` / `0x7002dabd` / `0x70067229`. Lidos os
objetos de `/tmp/rdxobj/shard_0013.o` (lift do `RendDX9.dll`, base guest `0x70000000`) e o
`.dll` rebaseado (`/root/bfh-work/recomp/work/rebased/RendDX9.dll`), a cadeia é **exata**:

| RVA | papel |
|---|---|
| `0x202d717` | `std::vector<T,0x1c>::_Insert_n(pos, n, value)` (SEH, `ecx=this`, `[ebp+8]=pos`, `[ebp+0xc]=n`, `[ebp+0x10]=value`) |
| `0x202d768..0x202d77a` | crescimento **`cap + cap/2`** (`shr edx,1` → `add ebx,edx`) = a série 1,5× do log |
| `0x202d780..0x202d782` | `mov ecx,ebx; call 0x200377e` → **`ret=0x202d787`** |
| `0x202c7d2` | `_Buy(cap_elementos)`: `imul ecx,ecx,0x1c` e `call 0x21e74b1` (operator new) → **`ret=0x202c7e7`** |
| `0x202dd49` | `vector<std::string>::push_back` → `0x202da84` (insert de 1) |
| `0x202d30f` | destrutor do vetor: laço `add esi,0x1c` chamando o dtor de cada elemento (confirma `T=std::string`) |

**Prova aritmética** — as capacidades do log, em elementos de 28 B:

```
699913  (0x0AEE09) * 28 = 19 597 564    <- BIG alloc #1
1049869 (699913+349956) * 28 = 29 396 332
1574803 (*1.5) * 28 = 44 094 484
2362204 (*1.5) * 28 = 66 141 712
3543306 (*1.5) * 28 = 148 818 852        <- `arena exhausted`
```

Isto é `cap + cap/2` **exato** com elemento de 0x1c: nenhum outro caminho do lift produz essa série.

### Quem chama o `push_back` (a função, com endereço)

`RVA 0x2067181` chama `0x202dd49` em `0x2067224` (retorno `0x2067229` — a entrada `[2]` da cadeia de
ebp do `[heap]`). Desmontada, a função é:

```
0x206719e  name = *arg2 + *arg3                (operator+(string,const char*))
0x20671c2  h   = iface->vt[0x24](0, name)      -> slot  9 = GetParameterByName
0x20671e4  iface->vt[0x10](h, &desc)           -> slot  4 = GetParameterDesc   (desc = [ebp+0x38])
0x20671eb  cmp [ebp+0x50], 0 ; jbe skip        -> [ebp+0x50] = desc + 0x18 = **Elements**
0x20671fd  loop i = 0..Elements-1:
             iface->vt[0x2c](h, i)             -> slot 11 = GetParameterElement
             iface->vt[0xcc](elem, &str)       -> slot 51 = GetString
             vector<std::string>@arg2+0x1c.push_back(std::string(str))
```

`desc = [ebp+0x38]` e `[ebp+0x50] = desc+0x18`; e o `[heap]` já imprimia **`[3] ebp=05fedafc`** — com
`desc=0x05fedb34` (medido no `[fx]` do R145A) isso dá `[ebp+0x50] = 0x05fedb4c`. Fecha: o limite do
laço é `Elements`.

`D3DXPARAMETER_DESC` = `{Name +0, Semantic +4, Class +8, Type +0xc, Rows +0x10, Columns +0x14,
Elements +0x18, Annotations +0x1c, StructMembers +0x20, Flags +0x24}` — 0x28 B, conferido contra a
tabela de 61/79 slots em `d3d9_tables.h` (`FX_BASE_HEAD`: slot 4 = `GetParameterDesc`, 9 =
`GetParameterByName`, 11 = `GetParameterElement`, 51 = `GetString`).

---

## 2. O bug do HLE: (handle, desc) trocados em `com.c`

`fx_call()` recebia `a1 = A(c,1)` e `a2 = A(c,2)` e escrevia o **descritor** em `a1`. Medido
(`R145A`, `D3DXFXLG=1`, logo depois de `D3DXCreateEffectCompiler(2871 bytes)`):

```
[fx] ID3DXEffectCompiler::GetParameterByName  self=3000ac90 a1=00000000 a2=05fedabc from=700671c5
[fx] ID3DXEffectCompiler::GetParameterDesc    self=3000ac90 a1=3000ad00 a2=05fedb34 from=700671e7
[fx] ID3DXEffectCompiler::GetParameterElement self=3000ac90 a1=3000ad00 a2=00000000 from=70067200
[fx] ID3DXEffectCompiler::GetString           self=3000ac90 a1=3000ad20 a2=05fedb70 from=7006720e
[fx] ID3DXEffectCompiler::GetParameterElement self=3000ac90 a1=3000ad00 a2=00000001 from=70067200
[fx] ID3DXEffectCompiler::GetString           self=3000ac90 a1=00000000 a2=05fedb70 from=7006720e
... i = 2, 3, 4, ... ate' o arena acabar
```

* `a1 = 0x3000ad00` é o **handle** (objeto COM do HLE, área `0x30000000`), `a2 = 0x05fedb34` é o
  **descritor na pilha do guest**. O HLE zerava 10 dwords no *handle* e nunca tocava no descritor →
  `Elements` ficava com lixo da pilha (ponteiro, ~10⁹) → o laço acima rodava até o heap acabar.
* `GetString` tinha o mesmo erro: escrevia o NULL no **handle** (`MR32(a1)=0`) e deixava `*ppString`
  com lixo — é a origem do `[msvcp90] refusing string object at 0x012b8018 (import area)` do R144A
  (`0x012b8018` = `.idata` do exe; `not_a_string()` em `msvcp_str.c` recusa `this` nessa faixa).
* `GetTechniqueDesc` / `GetPassDesc` / `GetFunctionDesc` tinham o mesmo erro (e o `Passes=1` era
  escrito no handle); confirmado no mesmo log: `GetTechniqueDesc self=… a1=300014e0 a2=05fee5a8`.

**Conserto** (`com.c`, `fx_call`): `case 4/5/6/7` usam `a2` como descritor e `a1` como handle;
`case 51` escreve em `a2`. `Elements` fica **0** (o próprio chamador trata `<= 0` como "sem
elementos", `0x100671eb`), e o nome (único campo que o engine lê) continua sendo o do handle.
`GetPassDesc` passou a zerar **2** dwords (o `D3DXPASS_DESC` tem 8 B; zerar 4 estourava o struct do
chamador — antes escrevia no handle, então o estouro não aparecia).

---

## 3. A/B medido (mesmos knobs, só o `com.c` muda)

Knobs: `FORCELEVEL=1 FORCELEVEL_GAME=1 MAPADD=seaside_skirmish,gpm_tdm FORCELEVEL_MODE=gpm_tdm
LVLSTACK=1 FORCELEVEL_GAP=0x8000 SRVDBG=1 CLIT=120`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`.

| | pré-fix (`R152A`, `/tmp/bfh-r145` 7335e78b) | pós-fix (`R146A`, d4f65ac3) |
|---|---|---|
| `[heap] BIG alloc` | **4** (19 597 564 / 29 396 332 / 44 094 484 / 66 141 712) | **0** |
| `arena exhausted` | `at 0x268a0d40 (+148818852)` | **não existe** |
| `D3DXCreateEffectCompiler` | 1 (2871 B) e morre | **3** (2871, 2015, 2595 B) |
| `[pack] Effects_server.zip` | não chega | monta (`ParticleAtlas.tai` 9811 B lido) |
| `[maplist] current` | não chega | `-> "seaside_skirmish"` |
| `Game::loadLevel` | nunca retorna | **retorna `al=1`** |

E o efeito no API, medido com `D3DXFXLG=1` (`R153A`, pós-fix):

```
[d3dx] D3DXCreateEffectCompiler(2871 bytes) -> ID3DXEffectCompiler 0x30009e50
[fx] ...GetParameterDesc   a1=30009ec0 a2=05fedb34   <- handle, desc (certo)
[fx] ...GetParameterByName (proximo nome)
[fx] ...GetParameterDesc   a1=30009ee0 a2=05fedb34
[fx] ...GetParameterByName from=70067389             <- 2a fase: GetAnnotationByName
[d3dx] D3DXCreateEffectCompiler(2015 bytes)          <- o fluxo SEGUE para o proximo shader
```

Sem `GetParameterElement`, sem `GetString`, sem laço.

---

## 4. Dois muros novos, ambos nomeados e fechados para a medida

### 4.1 O CLIENTE nunca chama `Py_Initialize` → `PyThreadState_Get: no current thread`

Depois do conserto o `loadLevel` atravessa o init do GameLogic, compila os efeitos, monta os archives
e lê a maplist — e então:

```
Fatal Python error: PyThreadState_Get: no current thread
*** guest abort()  (ret=0x70832ca5)   -> exit 3
```

Causa, medida: no **cliente** o `dice_py.dll` só é mapeado + `DllMain` (`[module] dice_py.dll
preloaded … DllMain ok`); `Py_IsInitialized()` = **0**. O caminho do nível chama
`PyImport_ImportModule` (exe `0x490530`, import `dice_py+0x…`) e ele morre em
`PyThreadState_Get` — `RVA 0x2c920` do `dice_py` = guest **`0x7082c920`** (pinado pelo próprio
backtrace `0x7082c936`), que lê o global **`0x70976430`** (= `0x10176430` + delta `+0x60800000` da
carga em `0x70800000`; confirmado no lift: `gen/dpjt/shard_0005.c` sub_7082c920 faz
`FLAGS_SUB_M(MR32(0x70976430u),…)` e `shard_0006.c` sub_7082c940 é `PyThreadState_Swap`, que escreve
o mesmo endereço).

**Knob `PYINIT=1`** (novo, em `win32_ext.c`): chama `Py_IsInitialized` (`0x70830610`) e
`Py_Initialize` (`0x70830620`, RVA `0x30620`) numa pilha privada, antes do `loadLevel`:

```
[forcelevel] Py_IsInitialized=0x00000000  Py_Initialize -> eax=0x14d1c190  tstate=0x14c56258
```

Com isso o Python **funciona**: o import do caminho do nível devolve erro macio
(`ImportErrorNo module named host` — o módulo `host` é do servidor), sem `abort`.

### 4.2 O nome de nível passado a `loadLevel` NÃO leva `Levels/`

`Game::loadLevel` monta o caminho como **`cvar GSLevelDirectory (0xd6af84) + "/" + (arg)`**
(`0x4e90ae..0x4e91dd`), e no cliente a cvar já vale `Levels/`. Passando o default
`"Levels/seaside_skirmish/"` sai:

```
[level] startLevel(0x51415e) level="Levels/Levels/seaside_skirmish//" ... -> al=0
[load] Game::loadLevel … -> al=0   (nenhum mount)
```

`FORCELEVEL_GAMENAME=seaside_skirmish` (**sem** prefixo, **sem** barra final) fecha:

```
[mount] archive(0x805922) this=0x100649b0 vt=0x00e6250c path="Levels/seaside_skirmish/server.zip" prefix="Levels/seaside_skirmish" flag=1 -> al=96 (eax=0x14faa860)
[mount] archive(0x805922) path="Levels/seaside_skirmish/client.zip" … -> al=176 (eax=0x14fbc0b0)
[level] startLevel(0x51415e) this=0x1472e110 level="Levels/seaside_skirmish/" … -> al=1
[load] Game::loadLevel(0x4e8f5f) this=0x14c55bf0 level="seaside_skirmish" -> al=1  (maplist idx=0)
[forcelevel] Game::loadLevel(0x4e8f5f) … al=1 | depois [+110]=2 [+9c]=0 [+1bd]=1
```

`[game+0x110]=2` é o marcador de **mundo ativo** do próprio engine (`0x4e9348`, ver R144 §1.2).

---

## 5. Gate (honesto, item por item)

| # | critério | estado |
|---|---|---|
| 1 | `Game::loadLevel` RETORNA (`[load] Game::loadLevel(0x4e8f5f) … -> al=`) | **OK** — `al=1`, `[game+0x110]=2` (`R156A`) |
| 2 | `[mount] archive` do `startLevel` aparece | **OK** — `server.zip` al=96, `client.zip` al=176 |
| 3 | `present` > 1400 | **OK** — `[gl] present 1400: 82 draws, 1 564 186 tris, PNG written` (R156A); `1400` também no R157A |
| 4 | PNG com céu/horizonte/chão (md5 ≠ `f3a177d8`/`e4f663df`/`d9ec33d3`) | **NÃO** — md5 `e4f663df…` |

Sobre o item 4, o que está medido: a geometria do mundo **entra** (82 draws / 1 564 186 tris no frame
1400, contra 50 draws / 1 176 484 do baseline sem `FORCELEVEL_GAME` — `R159A`), mas o **frame visível
continua o do front end** (`R159A`, baseline, dá o *mesmo* md5 `e4f663df…` no frame 1400: fundo de
menu com 1,17 M tris, arte “BATTLE” em papel). Ou seja: o mundo é submetido mas fica atrás/fora do
frame do front end — é estado de UI/transição, não render de nível. Logo depois da transição o log
mostra a UI de jogo aparecendo (`[vsprintf_s] "Ingame/Scoreboard/Optionbar/option_active0.tga"`) e o
render **para** em ~1400 com uma enxurrada de `[fatal] host fault rip=… rdi=0x0` (NULL no liftado);
o game logic continua vivo (responde `Txn=MemCheck` ao servidor). Muro nomeado para o próximo card:
**fechar o front end / trocar o estado de UI** e o NULL em ~frame 1400.

---

## 6. §5.5 do R144 fechada: `[0x11d99d0]` **não** está corrompido

`[0x11d99d0] = 0x100649b0` com `vt=0x00e6250c` é o **FileSystem corrente**, e `vt+0x18 = 0x804abf` é o
`open` dele — já documentado em R57/R61/R62 (`[file] pre-mount this=0x1005dcb0 vt=0x00e6250c`). Prova
de que está *funcionando*: **todo** `[file] open() this=0x100649b0` do log retorna `al=40` com o caminho
resolvido (`mods/bfheroes/shaders/*.fx`, `Levels/seaside_skirmish/*.zip`); um global estourado não
abriria 30 archives e 20 shaders. E o `[heap] vec(esi)` que parecia “dois ponteiros iguais” é
`{_Myfirst, _Mylast, _Myend}` de um vetor **cheio** (`last == end` é o estado normal depois do
`reserve`): no passo 2 do R144A, `0x184d73ec-0x17226af0 = 0x12b08fc = 19 597 564`, exatamente o
tamanho pedido no `BIG alloc` seguinte.

---

## 7. Knobs e arquivos deste card

| knob | efeito |
|---|---|
| `PYINIT=1` | chama `Py_IsInitialized`/`Py_Initialize` (`0x70830610`/`0x70830620`) antes do `loadLevel` (o cliente não inicializa Python) |
| `PYTS=1` | imprime toda transição de `_PyThreadState_Current` (guest `0x70976430`) — sonda de diagnóstico |
| `FORCELEVEL_GAMENAME=seaside_skirmish` | **nome** do nível, sem `Levels/` e sem barra final (o `loadLevel` prefixa a cvar) |

```
com.c        fx_call: GetParameterDesc/TechniqueDesc/PassDesc/FunctionDesc usam a2 (desc) e a1 (handle); GetString escreve em a2
win32_ext.c  knobs PYINIT e PYTS; nada mais mudou no caminho do FORCELEVEL
win32.c      abort(): guest_backtrace de 20 -> 40 frames (o corte escondia a cadeia)
R145_EVIDENCIA.md  este arquivo
/tmp/R145A_client.log  pre-fix com D3DXFXLG: handle/desc trocados + laco infinito
/tmp/R152A_client.log  A/B pre-fix: 4 BIG alloc + arena exhausted
/tmp/R146A_client.log  A/B pos-fix: 0 BIG alloc, loadLevel avanca ate' o Python
/tmp/R153A_client.log  pos-fix, D3DXFXLG: 3 compiladores, fluxo segue
/tmp/R155A_client.log  Py_IsInitialized=0 -> Py_Initialize -> tstate; loadLevel al=0 (nome com prefixo)
/tmp/R156A_client.log  GATE: mounts, startLevel al=1, loadLevel al=1, [0x110]=2, present 1400
/tmp/R159A_client.log  baseline (sem FORCELEVEL_GAME): mesmo PNG/md5 no frame 1400
```

Invariantes do card respeitados: `MAPA=4 MAPB=4`, sem `NETMAXP`, `FORCEJOIN_QUIT=0`,
`pkill -9 -x exe` entre rodadas (dentro do `R101_pair.sh`), `nice -n 19`,
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto**,
`/tmp/bfhobj4/shard_0047.o` = `.pristine2` `ba691565c857860649ae9a42c2ee0126` (shard **não** foi
instrumentado; a única instrumentação foi por env no runtime).
