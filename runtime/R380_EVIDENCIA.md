# R373–R380 — card t_33e73ec6: os 1488 `path=".dds"` NAO sao basename perdido; e' o `TextureManager::getTexture` chamado com nome VAZIO porque o sufixo de textura do nivel e' `""`

Binario final do gate: **`/tmp/bfh-t33final`** (594 983 800 B, md5 `50864a60b9b8c47e4effb34f71980b32`),
construido de `/tmp/bfhrt4` + `/tmp/bfhobj4` (os MESMOS diretorios de objeto de todos os workers) e
`/tmp/rdxobj` **sem renomear simbolo nenhum** — o wrapper de diagnostico do `getTexture` ficou atras
de `#ifdef BFH_GETTEXTURE_PROBE` justamente para nao quebrar o link dos outros cards.
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (intacto, conferido no fim).

Rodadas: R373A (gate 200 s com a receita do card), R374A (cadeia EBP), R375A (TEXDBG no
`operator+`), R376A (wrapper do `getTexture`), R377A, R378A (TEXDBG no `str_assign`), R379A
(`[this+0x110]`), R380A (gate final).

---

## 0. Resultado em uma linha

**Premissa do card REFUTADA por medicao.** O nome do asset **nao se perde em lugar nenhum**: ele
chega ao `TextureManager::getTexture` (RendDX9 `0x10005f83`) **completo** (54 chars,
`Objects/Effects/Decals/Textures/Atlas/DecalAtlas0.dds,`). Quem descarta o nome e' o **proprio
engine**: no caminho "nao esta no mapa de texturas" ele so' monta `<nome> + "_" + <sufixo> + ".dds"`
quando o sufixo (`std::string` em `this+0xfc`, `_Mysize` em `this+0x110`) **nao** e' vazio; com
sufixo vazio ele chama o resolvedor `0x1000289c` com a **string vazia**, e esse resolvedor tenta
`exists("")`, `"" + ".dds"` e `"" + ".tga"` — que e' exatamente o `path=".dds"` do log.

E o sufixo e' vazio **por configuracao do nivel**: `Levels/<nivel>/InitLogic.con` traz
`texturemanager.customTextureSuffix ""`. (A string `customTextureSuffix` existe no `RendDX9.dll`;
o par `LevelSettings.CustomTextureSuffix ""` / `texturemanager.customTextureSuffix ""` esta em 16
`InitLogic.con` dentro dos `server.zip`.)

O `.dds` vazio **nao e' carga de textura** (o card ja' suspeitava) **nem defeito de caminho**: e' uma
sonda morta que o engine faz uma vez por linha de `.tai`. O que **e'** carga de textura abre com
caminho completo e `size/read > 0` na mesma rodada (§3).

---

## 1. Cadeia medida (do log ao codigo)

### 1.1 Quem chama, com que nome

`FILEDBG=1` (ja' existente) mostra o `open()`; o filtro antigo do `OPENBT` exigia "sem '.'", entao
esses pedidos **nunca** geravam cadeia. Estendi o `OPENBT` para "so' extensao"
(`t[0]=='.' && !strchr(t,'/')`) e imprimi a cadeia por **EBP** (`bfh_bt_fp`, nova): o
`guest_backtrace()` de `dispatch.c` varre a pilha linearmente e pegava lixo (dava
`0x7020c2bd`, que e' o retorno de um `rfind` dentro da mesma funcao).

R374A, primeiro `.dds`:

```
[file] open() SO EXTENSAO (".dds") obj=05fedf28 size=4 cap=15 data=7364642e
    cadeia EBP (ebp=0x05fede7c esp=0x05fede30):
      [ 0] ret 0x00803ea4   (FileManager::exists 0x803e88 + 0x1c -> vt+0x50 open)
      [ 1] ret 0x700372d8   (resolvedor de textura      0x7000289c, bloco 0x700372d5)
      [ 2] ret 0x700384f7   (TextureManager::getTexture 0x70005f83 / bloco 0x700384f2)
```

`size=4 cap=15 data=7364642e` = `'.' 'd' 'd' 's'` na propria `_Bx` (SSO): e' uma `std::string`
**construida** como `"" + ".dds"`, nao um campo zerado nem uma string corrompida.

### 1.2 O operando esquerdo do `operator+` e' vazio (nao e' o HLE que perde)

Probe `TEXDBG=1` dentro do handler de `??$?H` (`msvcp_str.c`) — imprime os DOIS operandos quando
algum carrega `.dds`/`.tga`. R375A:

```
[tex] op+(str,chr) L=05fedec0(sz=0)"" + R=702dcf80(sz=4)".dds" sret=05fede98 ret@700372b0
[tex] op+(str,str) L=05fedce0(sz=14)"mods/bfheroes/" + R=05fedd54(sz=4)".dds" sret=05fedcfc ret@0080408e
[tex] op+(str,str) L=05fedce0(sz=0)""             + R=05fedd54(sz=4)".dds" sret=05fedcfc ret@0080408e
```

* `ret@700372b0` = o laco do resolvedor: `temp + ".dds"` com **`temp` VAZIO**.
* `ret@0080408e` = o join de *search path* do FileManager (`0x803ee4`): `"mods/bfheroes/" + nome`
  (e depois `"" + nome`, o search path raiz). Isso e' consequencia, nao causa.

### 1.3 O nome CHEGA completo — medido no `str_assign`

Probe `TEXDBG=1` dentro de `str_assign()` (o funil de TODA copia de texto do HLE). R378A, uma
iteracao do parser de `.tai`:

```
[tex] assign(dst=05fee20c n=125) "objects/effects/decals/textures/Decal_glass01_c.dds..Objects/Effects/Decals/Textures/Atlas/DecalAtl" ret@70034d63   <- LINHA do .tai
[tex] assign(dst=71034300 n=124) "objects/effects/decals/textures/Decal_glass01_c.dds..Objects/..."                                   ret@70034db4   <- istringstream
[tex] assign(dst=05fee1f0 n=54)  "Objects/Effects/Decals/Textures/Atlas/DecalAtlas0.dds,"                                             ret@70034e29   <- token2
[tex] assign(dst=05fedfd8 n=54)  "Objects/Effects/Decals/Textures/Atlas/DecalAtlas0.dds,"                                             ret@70034eff   <- copia POR VALOR do argumento
[tex] getTexture(...)                                                                                                                 ret@70034f0a
[tex] assign(dst=05fedebc n=54)  "Objects/Effects/Decals/Textures/Atlas/DecalAtlas0.dds,"                                             ret@7020c6ec   <- copia dentro do getTexture
[tex] op+(str,chr) L=05fedec0(sz=0)"" + R=".dds" ret@700372b0                                                                                        <- e o nome vira VAZIO aqui
[file] open() path=".dds" ... -> outSize=0
```

`n=54` nas duas pontas: **o token e a copia por valor estao inteiros**. O `printf` do meu proprio
wrapper (que lia `[esp+4]` como argumento) imprimia 38 chars porque lia o **2o** argumento
(`dir`, `"Objects/Effects/Decals/Textures/Atlas/"`) — armadilha de instrumento, registrada aqui para
nao ser repetida.

### 1.4 O estado que decide: `[this+0x110] == 0` (433 de 433 chamadas)

R379A, wrapper do `getTexture` (`-DBFH_GETTEXTURE_PROBE` + `objcopy --redefine-sym`):

```
[tex] getTexture(...) ret@70034f0a
[tex]   this=103520b0 [this+0x110]=0 [+0xfc] sz=0 cap=15 ""
... 433 de 433 chamadas com [this+0x110]=0
```

`this+0xfc` e' um `std::string` (`_Bx` em +0, `_Mysize` em +0x10, `_Myres` em +0x14 do objeto;
`0xfc+0x14 = 0x110`), ou seja **`[this+0x110]` e' o `_Mysize` do sufixo** — e o sufixo e' vazio.

---

## 2. O codigo do engine (RendDX9.dll, `0x10038380`, `ret 0x1c`)

`TextureManager::getTexture(std::string name /*por valor*/, ..., u, v, w, h)`:

```
100383a5  push 0xc; push 0; push 0x102dd084   ; find("@@ABSOLUTE@@", 0, 12)
100383cb  erase(0, pos+12)                    ; tira o prefixo, se existir
100383d4  [ebp+0x38] = copia(nome)            ; chave
100383f2  map::find(this+0x1c, chave)         ; this+0x1c = std::map<string, ...>
100383fd  je 0x10038445                       ; NAO achou -> cria
   ...achou -> devolve a textura existente...
10038452  [ebp+0x1c] = std::string()          ; nome a resolver = VAZIO
10038463  cmp [esi+0x110], 0 ; je 0x100384e6  ; <-- SUFIXO VAZIO: pula a construcao
1003846b  [ebp-0x34] = copia(nome)
1003847e  [ebp+0x1c] = [ebp-0x34]             ; so' aqui o nome entra
10038491  [ebp-0x50] = "_" + [esi+0xfc]       ; "_" + SUFIXO
100384a7  [ebp-0x34] = [ebp-0x50] + ".dds"
100384be  [ebp+0x1c] += [ebp-0x34]            ; nome = nome + "_" + sufixo + ".dds"
100384f2  call 0x1000289c(out=[ebp-0x50], nome=[ebp+0x1c])
```

E o resolvedor `0x1000289c` (blocos `0x700372xx`):

```
exists(nome)                  ; se existir, out = nome, fim
temp = copia(nome)
for (i = 0; i < 2; i++) {     ; tabela em 0x1042bc00 = { ".dds", ".tga" }  (lida do .rdata)
    out = temp + ext[i]
    if (exists(out)) break
    log("Couldn't open ...")
}
```

Com `sufixo = ""`, `[ebp+0x1c]` fica a string recem-construida vazia e o laco roda com
`temp = ""` → `".dds"`, `".tga"`. **Nenhuma string foi truncada em lugar nenhum.**

### 2.1 De onde vem o sufixo vazio

`strings RendDX9.dll | grep -i suffix` → **`customTextureSuffix`**. E, dentro dos `.zip` do jogo,
**16 `InitLogic.con`** (um por nivel) trazem:

```
if v_arg1 == BF2Editor
LevelSettings.CustomTextureSuffix ""
else
texturemanager.customTextureSuffix ""
endIf
```

(`Levels/seaside_skirmish/server.zip:InitLogic.con`, linhas 22 e 24.) Ou seja: o nivel **manda** o
sufixo ser vazio. O caminho `.dds vazio` e' o comportamento do engine original com essa
configuracao — nao um defeito do port.

Nota: `texturemanager.customTextureSuffix ""` e' uma **linha com argumento entre aspas**, a familia
do card t_a1092b67 (4583 linhas com `-1`). Que ela seja rejeitada no port **nao muda nada aqui**,
porque o valor pretendido ja' e' vazio (o default do membro); mas e' mais um caso concreto daquela
parede.

---

## 3. Carga de textura de verdade na MESMA rodada (`size/read > 0`)

O resolvedor e' usado por outros chamadores com nome completo, e esses **abrem** (R376A/R378A):

```
[file] open() path="objects/effects/decals/textures/atlas/decalatlas0.dds"
[file] open() -> al=112 outSize=67 out="mods/bfheroes/objects/effects/decals/textures/atlas/decalatlas0.dds"
[file] open() path="menu/atlas/memeatlas_010.dds"  -> outSize=28
[file] open() path="common/textures/conicalatt.dds" -> outSize=30
[file] open() path="common/textures/depthcomplex2.dds" -> outSize=33
[file] open() path="fonts/bf1942.dds" -> outSize=16
[file] open() path="menu/console/white.dds" -> outSize=22
```

`[tex] op+(str,chr) L=05fee7e0(sz=49)"objects/effects/decals/textures/atlas/decalatlas0" + ".dds"`
= o nome ja' com basename, vindo do MESMO `.tai` (o parser produz o nome do atlas por outro
caminho). Isto e' carga de textura, com `size > 0` na resolucao e o arquivo aberto.

O que **nao** aparece: nenhum `*_compiled.dds` do nivel (as estradas). Os **14**
`Levels\seaside_skirmish\Roads\dirtroadNN_compiled.mesh` sao pedidos ao FileManager, mas as texturas
desses materiais nunca sao pedidas — parede diferente (resolucao material→textura do `.mesh`), e
nao tem relacao com este card. Ver §6.

---

## 4. Comparacao com o `.mesh` (que funciona) — criterio 2 do card

Os dois caminhos nao sao a mesma API:

| | `.mesh` (funciona) | `.dds` vazio |
|---|---|---|
| chamador | RendDX9 `0x70191b52` (loader de geometria) | RendDX9 `.tai` parser `0x10034f05` (`TextureAtlas.cpp`) |
| API | `FileManager::vt+0x18` (`0x804abf`) com caminho **completo** | `TextureManager::getTexture` → resolvedor `0x1000289c` |
| nome no log | `Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh` | `"" + ".dds"` |
| de onde vem o nome | listagem do nivel/`GeometryTemplate` | `<nome do atlas>` **descartado** por `sufixo == ""` |

O `.mesh` nao prova nada sobre o `.dds`: sao produtores de nome diferentes. O que os une e' apenas o
`FileManager` como destino final.

---

## 5. Gate (R380A, receita do card, 200 s) + controle A/B (R380B)

`R290_pair.sh`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, `flock`, `nice -n 19`, `DCON=0`,
`HEAPSCAN=df9354,dfb694,e9d6ec AT=1400 EVERY=200`, `python/bf2/__init__.py`
`612c22961dcc64fd13ed129175d6c4f7` (conferido no fim).

* **R380A** = `/tmp/bfh-t33final` (este card, `md5 50864a60b9b8c47e4effb34f71980b32`).
* **R380B** = **controle**: `/tmp/bfh-l16` (`2c5a35db…`, o binario do card pai/R367), **mesma
  receita**, para separar "meu instrumento" de "o knob `SCRDBG`".

| metrica | R366A (pai) | R380A (este card) | R380B (controle, binario do pai) |
|---|---|---|---|
| `.mesh` completos | 14 | **14** | **14** |
| PNG frame_0900 | `1cfe5fed` | `1cfe5fed` | `1cfe5fed` |
| PNG frame_1200 | `dc8d37e7` | `dc8d37e7` | `dc8d37e7` |
| PNG frame_1400/2000 | `e4f663df` | `e4f663df` | `e4f663df` |
| `[census] present 1040` | n/a (`present 3480`) | `draws=11 ff=11 ui=10 tris=332` | **identico** (`draws=11 … tris=332`) |
| `mat` / `V=P=W` | `0` / `0` | `0` / `0` | `0` / `0` |
| host faults | 805 | 2856 | **2601** |
| `[hle] UNIMPLEMENTED` | 6 | 1 (`SystemTimeToTzSpecificLocalTime`) | idem |
| `.dds` sem nome | 1488 | **192** | n/a (sem sonda) |
| `.tga` sem nome | — | **192** | n/a |
| `open()` com `size > 0` (textura de verdade) | — | **338** | — |
| `[filetest]` | `1 opens, 1 failed` | **`1 opens, 1 failed`** | — |

Leitura honesta:

* **Sem regressao.** O controle R380B (binario do card pai, receita identica) da' o MESMO `[census]`,
  os MESMOS PNGs, os MESMOS 14 `.mesh` e a MESMA faixa de host faults (2601 vs 2856, +10% dentro do
  ruido das rodadas). Logo os numeros de R380A nao sao efeito do meu instrumento.
* A diferenca contra a tabela do card pai (3480 presents / `draws=46` / 805 faults) **e' do knob
  set**: a rodada de referencia do R366A nao tinha `SCRDBG`, e `SCRDBG=1` imprime uma cadeia de 10
  frames para CADA `.con` aberto (>5000 por rodada) — isso derruba a taxa de present para ~17 e
  encurta o quanto de `.tai` chega a ser processado (por isso 192 e nao 1488 linhas com `.dds`).
* `[crt] selftest` **nao** apareceu nesta configuracao (`CRTSELFTEST=1` nao emite a linha neste
  caminho de init) — nao afirmo PASS aqui; o `[filetest]` foi medido: `1 opens, 1 failed`.

---

## 6. Instrumentos novos (todos default OFF)

| knob | onde | o que mede |
|---|---|---|
| `OPENBT=1` (+ extensao) | `bfh_easyweb.c`, wrapper do `FileManager::open` (`0x804dc2`) | agora tambem `path=".dds"`: `obj/size/cap/data` + cadeia (antes o filtro exigia "sem '.'") |
| `bfh_bt_fp()` | `bfh_easyweb.c` | cadeia de chamadores **por EBP** (o `guest_backtrace` linear pega lixo de pilha) |
| `TEXDBG=1` (operator+) | `msvcp_str.c`, ramo `??$?H` | `L`/`R` (tamanho+texto) de todo `operator+` que toca `.dds`/`.tga` |
| `TEXDBG=1` (assign) | `msvcp_str.c`, `str_assign` | toda copia de texto que contenha `".dds,"` — mostra onde um nome e' cortado |
| `BFH_GETTEXTURE_PROBE` (compile-time) | `bfh_easyweb.c`, wrapper de `0x70005f83` | nome/`dir` e `[this+0x110]`/`[this+0xfc]` em cada `getTexture`; exige `objcopy --redefine-sym sub_70005f83=sub_70005f83_lifted` no `shard_0008.o` do modulo — **fora do build compartilhado de proposito** |

Armadilhas para o proximo worker (custaram rodada):

1. `guest_backtrace()` (linear) **nao** da' a cadeia de chamadores: use `bfh_bt_fp` (EBP).
2. `[esp+4]` no wrapper de uma funcao com varios `std::string` **nao** e' necessariamente o 1o
   argumento: aqui imprimia o `dir` (38 chars) e escondeu por duas rodadas que o nome (54) chegava
   inteiro. Confirme com `str_assign`, que ve' o `n`.
3. `module_nearest_fn` mente em regiao "fundida": `0x700372d8` sai como `sub_70037115 + ...` e o
   corpo do `0x70037115` no gen esta DESALINHADO (o entry real e' `0x7000289c`/`0x70005f83`, cujas
   funcoes foram fundidas por `jmp`). Para nomear, use o disassembly do DLL (`0x1000xxxx`).
4. O `RendDX9.dll` em disco tem `.text` empacotado (cada entry e' `jmp <corpo>`), entao xref de
   string por `push imm32` nao existe: o caminho e' disassembly no endereco + `.rdata` lido por VA.
5. **`DCON=0` NAO desliga o `DCON`** — o knob e' `d = getenv("DCON") ? 1 : 0`
   (`nfsu2-web-src/gen/all2/shard_0015.c:60154`, corpo de `sub_008863cc4`): `getenv` devolve `"0"`
   (nao-NULL) e o instrumento LIGA. Por isso `[dcon] lookup "" . ""` aparece em toda rodada desta
   receita mesmo com `DCON=0`. Ele so' imprime (le `ebp+8` = frame do chamador, dai o `""`), nao
   muda comportamento — mas e' ruido e instrumento sabidamente quebrado: **para a proxima receita,
   nao defina `DCON`** (em vez de `DCON=0`).

---

## 7. Proximos (o que este card NAO fecha)

1. **Texturas dos materiais do nivel**: os 14 `.mesh` das estradas sao pedidos, mas nenhum `.dds`
   deles. O caminho `.mesh` → material → `MaterialManager`/célula → textura e' outra parede; nao ha'
   `path=".dds"` vazio envolvido.
2. **`texturemanager.customTextureSuffix ""`** e' mais uma linha com argumento entre aspas
   rejeitada pelo splitter (card t_a1092b67). Aqui e' inocua (o valor pretendido e' vazio), mas
   sugere que varias linhas de `InitLogic.con` nunca rodam.
3. **`.dds` vazio nao deve ser citado como progresso** (o card esta' certo nisso) **nem como bug de
   caminho** (esta' errado nisso): e' o engine original com sufixo vazio, uma sonda morta por linha
   de `.tai`.
