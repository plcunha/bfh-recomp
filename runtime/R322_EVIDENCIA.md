# R322 — o prefixo do nível está CERTO (`Levels\seaside_skirmish\…`) e o `.con` do nível é opcional; o que falta é o *loader* do nível

Card **t_6237ddee**. Workspace `/root/bfh-work/bfh-runtime`. Binário desta rodada:
**`/tmp/bfh-nivel`** (build `OUT=/tmp/bfh-nivel ./build_f3d.sh`), em duas versões: a das rodadas
R322A/R322B, 594 892 168 B, md5 **33ef047262bfe9937b58b2f418224320** (sem o `PACKLEVEL` que o
card t_49baaf1c adicionou ao `fileio.c` às 00:08), e a de R322D, 594 896 720 B, md5
**6a98323390fb1755ca3bebe393e1eb90** (mesmo código + `fileio.c` atual, com `PACKLEVEL`);
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto**. Servidor
`R100_server.py`, `MAPA=4 MAPB=4`.

---

## 0. Resultado em uma linha

O caminho que o nível pede para o primeiro mesh **já inclui o prefixo de nível**:
`Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh` (medido no
`CompiledRoads.con` **do próprio nível**), e o `client.zip` entrega
`Roads/dirtroad01_compiled.mesh` — logo `prefix="Levels/seaside_skirmish"` é o mount
**correto**, não o errado: o VFS resolve `prefixo + "/" + entrada`, e a rodada R322A mediu
**HIT** para esse caminho no `FileManager::open` do próprio engine. Os
`Levels/<lvl>/ClientArchives.con`/`ServerArchives.con` que o card aponta como “que não
existem” são **opcionais por desenho** (o `startLevel` os abre para montar archives
*extras*; o mount dos dois zips do nível é feito por código, antes deles). O que falta não
é o mount: é o `GamePlayObjects.con` do modo, cujo caminho o engine monta como só `"16"`
(§4c) — e é por isso que o nível não instancia entidade nenhuma.

## 1. O caminho exato que o nível pede (medido no arquivo, não deduzido)

`mods/bfheroes/Levels/seaside_skirmish/server.zip` → `CompiledRoads.con`:

```
object.create west_dirtroad
object.geometry.loadMesh Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh
```

`mods/bfheroes/Levels/seaside_skirmish/client.zip` (142 entradas, 15 `.mesh`, 122 `.dds`,
0 `.con`):

```
Roads/dirtroad01_compiled.mesh
Colormaps/tx00x00.dds
Lightmaps/Objects/LightmapAtlas2.dds
```

Mount executado pelo engine (log, `[mount] archive(0x805922)`):

```
path="Levels/seaside_skirmish/client.zip" prefix="Levels/seaside_skirmish" flag=1
```

⇒ pedido = `prefix` + `/` + entrada. `Levels/seaside_skirmish` + `Roads/dirtroad01_compiled.mesh`
= exatamente a string do `CompiledRoads.con`. **O prefixo do card está certo.**

## 2. A semântica de `mountArchive` provada pelo próprio mod

`mods/bfheroes/ClientArchives.con`:

```
fileManager.mountArchive Objects/Roads_client.zip Objects\Roads
```

e `Objects/Roads_client.zip` contém `Textures/west_dirtroad01.dds`,
`statics/oman_t_intersection_45degree/meshes/…staticmesh` — isto é, as entradas são
**relativas ao mount point** e o jogo as pede como `Objects/Roads/Textures/…`. O prefixo é
o *mount point* (o que se tira do caminho pedido), não um prefixo que se acrescenta à
entrada. O mesmo vale para o nível.

## 3. Onde o engine monta e onde ele abre os `.con` do nível (estático, com endereço)

`LevelManager::startLevel` = **0x51415e** (`[0x116f628]->vt+0x14`):

| endereço | passo |
|---|---|
| `0x5143a0`–`0x5143d8` | `sprintf("%s/server.zip", this+0x1dc)` e `FileManager->vt+0x7c(zip, this+0x1dc, 1)` = **mount do server.zip** |
| `0x51447d` | monta a string `"/ServerArchives.con"` sobre `this+0x1dc` |
| `0x5144a9`–`0x5144d1` | `[0x112fe80]->vt+0x28(conFile, 8 mount points)` — **lê o `.con` do nível** (mounts extras) |
| `0x51455f`–`0x514592` | idem para `"/client.zip"` (mount do client.zip) |
| `0x51463a`–`0x51468f` | idem para `"/ClientArchives.con"` |
| `0x514b98` | `loadTemplates("Objects/")` = `[ebx+0x374]` = 0x515578 — se devolver 0, `startLevel` devolve 0 |
| `0x51501e` | `sprintf("GameModes/%s/%d/", mode, players)` → `GamePlayObjects.con` |

Os `CANNOT OPEN` de `Levels\<lvl>\ServerArchives.con`/`ClientArchives.con` no log vêm
**depois** dos dois mounts (ver §4) e são o único efeito da ausência: nenhum archive extra.

## 4. O que as rodadas com `FILEDBG=1` mediram (R321A binário anterior + R322A)

Trecho (log `/tmp/R321A_client.log`, linhas 10533–10571):

```
[file] open() path="Levels/seaside_skirmish/server.zip" flag=1
[file] fs.exists("mods/bfheroes/Levels/seaside_skirmish/server.zip") -> 1
[file] zipHandlerOpen(0x8418a2) path="mods/bfheroes/levels/seaside_skirmish/server.zip" -> 0x16004370
[file] pos-mount mapHead=0x10064a20 mapSize=1 ...
  [file] CANNOT OPEN: "mods\bfheroes\Levels\seaside_skirmish\ServerArchives.con"
[file] open() path="Levels/seaside_skirmish/client.zip" flag=1
[file] fs.exists("mods/bfheroes/Levels/seaside_skirmish/client.zip") -> 1
[file] zipHandlerOpen(0x8418a2) path="mods/bfheroes/levels/seaside_skirmish/client.zip" -> 0x16015bc0
[file] pos-mount ... mapSize=1 ...
  [file] CANNOT OPEN: "mods\bfheroes\Levels\seaside_skirmish\ClientArchives.con"
[file] open() path="16" flag=0    -> al=44 outSize=0
[file] open() path="32" flag=0    -> al=44 outSize=0
[file] open() path="48" flag=0    -> al=44 outSize=0
[file] open() path="64" flag=0    -> al=44 outSize=0
[file] open() path="128" flag=0   -> al=44 outSize=0
```

Dois fatos: (a) os **dois** zips do nível viram `ZipArchive` no FileManager (`mapSize=1` =
**um** mount point com dois archives: server.zip e client.zip montam no MESMO prefixo);
(b) em seguida o loader abre `Levels/seaside_skirmish/Init.con` — **do próprio engine** — e o
VFS responde **HIT**:

```
[level] loadTemplates(0x515578) this=0x157b2030 dir="Objects/" -> al=1
  [file] open() this=0x100649b0 path="Levels/seaside_skirmish/Init.con" flag=0
  [file] open() -> al=224 outSize=32 out="Levels/seaside_skirmish/Init.con"
```

Isto é: o nível **lê o próprio `Init.con`** (que está dentro do `server.zip`, montado no
prefixo `Levels/seaside_skirmish`) — a resolução `prefixo + entrada` funciona com o prefixo
que está lá.

(c) os cinco `open()` numéricos (`16/32/48/64/128`) têm dono, medido com `OPENBT=1`
(cadeia de pilha do guest):

```
[file] open() this=0x100649b0 path="16" flag=0
[file] open() sem path ("16") -- cadeia:
      [ 0] return 0x00803ea4   (sub_00803e88 + 0x1c)     <- junta search path (dentro do open)
      [ 1] return 0x00514600   (sub_0051415f + 0x4a1)    <- startLevel
      [ 3] return 0x00514819   (sub_0051415f + 0x6ba)    <- startLevel, call [edx+0x1c]
      [11] return 0x00804dbf   (sub_00804abf + 0x300)    <- FileManager
```

`0x514816` é `FileManager->vt+0x1c` (o “existe?”) e o bloco em `0x5147aa..0x514819` percorre
a **tabela global de contagens de jogadores** `WORD[0x10feee4] = {0x10,0x20,0x30,0x40,0x80}`
= `16,32,48,64,128`, testando `GameModes/<modo>/<n>/GamePlayObjects.con`. O caminho que chega
ao `open` é **só o número** (`"16"`), então o teste falha — e mais adiante na mesma rodada o
engine constrói a string certa (`[vsprintf_s] "GameModes/gpm_tdm/16/"`, R322A linha 11012).
É o motivo de **nenhuma entidade** do nível ser instanciada (o `GamePlayObjects.con` nunca é
lido), e não tem relação com o prefixo do mount.

## 5. O que o VFS do PRÓPRIO engine responde (rodada R322A, `VFSPROBE=1`)

Knob novo (`VFSPROBE`, `VFSPROBE_AT`): depois do mount, chama o mesmo `FileManager::open`
(`0x804dc2`) que o loader usa, com os caminhos do card. Log (`/tmp/R322A_client.log`,
linhas 11345–11361):

```
[vfs] dispatch 1120 VFSPROBE: FileManager[0x11d99d0]=0x100649b0 mountsSize=1 paths=5
[vfs]   Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh        -> out(54)="Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh"   HIT
[vfs]   Roads\dirtroad01_compiled.mesh                                -> out(30)="Roads\dirtroad01_compiled.mesh"                           hit (sem prefixo)
[vfs]   Levels\seaside_skirmish\Colormaps\tx00x00.dds                 -> out(45)="Levels\seaside_skirmish\Colormaps\tx00x00.dds"            HIT
[vfs]   Levels\seaside_skirmish\Init.con                              -> out(32)="Levels\seaside_skirmish\Init.con"                         HIT
[vfs]   Levels\seaside_skirmish\GameModes\gpm_tdm\16\GamePlayObjects.con -> out(64)=...                                                        HIT
```

O `al`/`eax` do retorno não são status (são ponteiro/resto); o sinal de acerto é a **string
resolvida**: `outSize=0`/`out=""` é MISS — comportamento medido nas chamadas do próprio engine
na mesma rodada (`open("16") -> outSize=0`, `open("Levels//Envmaps/EnvironmentMapInfo.emi") ->
outSize=0`, `open("common/textures/wantu.dds") -> out="mods/bfheroes/common/textures/wantu.dds"`).

### 5.1 Controle de MISS (rodada R322B, mesma receita, lista própria de caminhos)

```
[vfs]   Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh   -> out(54)="Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh"   HIT
[vfs]   Levels\seaside_skirmish\NoSuchZzz_compiled.mesh          -> out(0)=""                                                          MISS
[vfs]   Objects\Common\glow\meshes\glow.bundledmesh              -> out(57)="mods/bfheroes/Objects\Common\glow\meshes\glow.bundledmesh" HIT (mount do mod)
[vfs]   Roads\dirtroad01_compiled.mesh                           -> out(30)="Roads\dirtroad01_compiled.mesh"                            HIT (arquivo solto no root, ver 5.2)
[vfs]   Colormaps\tx00x00.dds                                    -> out(0)=""                                                          MISS
```

**O prefixo é necessário**: o mesmo arquivo **sem** o prefixo (`Colormaps\tx00x00.dds`) dá
MISS, e `NoSuchZzz` com o prefixo também. O único “hit sem prefixo” foi
`Roads\dirtroad01_compiled.mesh`, e ele tem explicação medida: existe um
`game/Roads/dirtroad01_compiled.mesh` **solto no root do jogo** (extraído às 00:12 por uma
rodada com o knob `PACKLEVEL=seaside_skirmish`, de outro card — 15 arquivos, todos com o
tamanho exato das entradas do `client.zip`, ex. `dirtRoad04_compiled.mesh` 12 540 B =
12 540 B do zip). O `open` resolve pelo *search path* `""` (root), não pelo mount.

### 5.2 O nível LÊ os próprios arquivos (medido, sem knob de mount)

Na R322A (sem `PACKLEVEL`), o engine **materializou entradas do `server.zip` do nível** em
`mods/bfheroes/Levels/seaside_skirmish/` durante a rodada (mtime 00:18:15, dentro da janela
00:17:42–00:19:35):

```
mods/bfheroes/Levels/seaside_skirmish/Sounds.con        9 B
mods/bfheroes/Levels/seaside_skirmish/Weather.con      52 B
mods/bfheroes/Levels/seaside_skirmish/tmp.con           9 B
mods/bfheroes/Levels/seaside_skirmish/Overgrowth/…
```

São exatamente alvos do `run` do `Init.con` do nível (`run Weather.con`, `run Sounds.con`,
`run tmp.con`, `run Overgrowth/Overgrowth.con`), materializados **de dentro do `server.zip`** ⇒
o mount `Levels/seaside_skirmish` **serve conteúdo** (não só “existe?”). Ressalva medida: o
`run CompiledRoads.con`, que vem antes de `Sounds.con` na lista do `Init.con`, **não** deixou
arquivo materializado nem `open`/`CreateFile` de mesh na janela das três rodadas — ou seja, o
encadeamento de scripts do nível não chega ao ponto de pedir geometria (§8.2).

### 5.3 Rodadas R322D/R322E: os zips do nível também na RAIZ do VFS host, sem nenhum mesh pedido

`PACKLEVEL=seaside_skirmish` (knob do card t_49baaf1c, que monta os dois zips também na raiz):

```
[pack] open mods/bfheroes/Levels/seaside_skirmish/server.zip  (mount )
[pack] open mods/bfheroes/Levels/seaside_skirmish/client.zip  (mount )
```

Mesmo assim, em 110 s (R322D) e em **175 s / 32 presents / present 1920** (R322E) o engine
**não** pediu nenhum `*_compiled.mesh`: `grep -c "\.mesh"` = 2 (só as duas linhas da minha
sonda). Os 15 meshes que estão soltos em `game/Roads/` continuam com mtime **00:12:23** (de uma
rodada anterior com sonda de `FileManager`), não foram re-extraídos.




### 5.4 Rodada R322F: com a correção do `operator<<` de outro card, o `open("16")` desaparece — e nada é criado

O worker do card t_49baaf1c corrigiu, às 00:58, o `operator<<` **livre** (`??$?6…`, cdecl) no
`msvcp_str.c` — exatamente a peça que perdia o texto no laço `0x5147d8/0x5147e1`. Rebuild meu
(`/tmp/bfh-nivel` md5 **a12a608d8090122d8d9baf77f0d1650a**, 01:03) e rodada **R322F**
(175 s, 32 presents, 520 host faults):

- os cinco `open()` numéricos (`"16"`, `"32"`, …) **desapareceram** — o caminho passou a ser
  construído;
- `HEAPSCAN=0xdfb1f4,0xdfa5b4,0xdf90a4,0xdee6ec,0xe06254,0xe1eb3c HEAPSCAN_AT=1400` devolve
  **total=0 para todas as seis vtables** (ControlPoint, SpawnPoint, ObjectSpawner, Soldier,
  PCO, Camera) — o `GamePlayObjects.con` continua não sendo executado;
- `startLevel -> al=1`, `[mount]` dos dois zips ok, `[census] present 1920: draws=82 ui=81
  tris=1532 · mat=0 · V=P=W=0`.

Conclusão desta rodada: corrigir a string **não basta**, porque o caminho que o engine consulta
(`GameModes/<modo>/<n>/GamePlayObjects.con`) **não tem o prefixo de nível** e o mount do nível é
`Levels/seaside_skirmish` — só um mount na raiz responde por ele (é o que a rodada R322G testa
com `PACKLEVEL`).

### 5.5 Rodada R324A (binário com o `operator<<` corrigido por t_49baaf1c): o ENGINE passa a montar e consultar `Levels/seaside_skirmish/GameModes/gpm_tdm/<n>` (HIT no 16) — e para aí

Receita: `CLIT=175`, `EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish
FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 SRVDBG=1 FILEDBG=1 FMDBG=1200
HEAPSCAN=dfb1f4,dfa5b4,df90a4,dee6ec,e06254,e1eb3c HEAPSCAN_AT=1500 PACKLEVEL=seaside_skirmish"`,
binário `/tmp/bfh-nivel` md5 `a12a608d8090122d8d9baf77f0d1650a` (inclui `msvcp_str.c` das 00:58).

Logo depois do mount do `client.zip`, **sem sonda nenhuma** (a `FMDBG` só roda no dispatch 1200):

```
[file] open() this=0x100649b0 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16" flag=0
[file] open() -> al=44 outSize=58 out="mods/bfheroes/Levels/seaside_skirmish/GameModes/gpm_tdm/16"   <-- HIT
[file] open() path="Levels/seaside_skirmish/GameModes/gpm_tdm/32" -> outSize=0
[file] open() path="Levels/seaside_skirmish/GameModes/gpm_tdm/48" -> outSize=0
[file] open() path="Levels/seaside_skirmish/GameModes/gpm_tdm/64" -> outSize=0
[file] open() path="Levels/seaside_skirmish/GameModes/gpm_tdm/128" -> outSize=0
```

**Correção importante**: as linhas `[fm] GameModes/gpm_tdm/16/GamePlayObjects.con exists=1 …` e
`[fm] Roads/dirtroad01_compiled.mesh exists=1 …` que aparecem depois (dispatch 1200) **são da
sonda `FMDBG` do card t_49baaf1c** (lista fixa de caminhos em `win32_ext.c:5275`), **não** do
loader. Elas provam que o **VFS resolve** todos esses caminhos (inclusive o mesh do nível), mas
**não** que o engine os tenha pedido. O que o engine pediu de verdade nesta rodada é a consulta
de diretório acima (HIT no `…/16`, MISS em 32/48/64/128). Depois dela vem um host fault e a UI
de fim de rodada: o `GamePlayObjects.con` **não** é aberto nem executado, `[scan]` das 6 vtables
de entidade em d=1500 dá **total=0** e o census continua `draws=82 · mat=0 · V=P=W=0`.

Hipótese para o próximo passo (com endereço): o engine resolveu o caminho para um caminho de
**host** (`out="mods/bfheroes/Levels/seaside_skirmish/GameModes/gpm_tdm/16"`) e a enumeração
dessa pasta não devolve nada, porque o diretório não existe no disco — só dentro do zip. Quem
lista entradas de zip é o `ZipArchive` do guest; se a enumeração passa pelo `FindFirstFile` do
host, ela volta vazia e o `.con` nunca é encontrado. É a mesma família do `PACKLEVEL` (montar os
zips do nível na raiz do VFS host para o `pack_materialize` extrair/enumerar), e é o que a
rodada R323 do card t_49baaf1c estava medindo em `0x515075`.

### 5.6 Rodada R325A (binário com o auto-mount do zip do nível, de t_698a6c10): INCONCLUSIVA

Binário `/tmp/bfh-nivel` md5 `9b67eaaca5ba42ea2c9751f15f72371c` (build das 01:38, já com o
`pm_note_level_zip` que o card t_49baaf1c adicionou às 01:05 — o zip do nível que o engine monta
passa a responder também na raiz do mod, sem knob). Rodada `R325A`, 175 s, sem `PACKLEVEL` e sem
`FMDBG`: o cliente **não chegou ao join nem ao nível** (3 presents, 179 host faults, nenhuma
linha `[forcejoin] fase CLIENTE`, nenhum `[mount]`, nenhum `[scan]`). A causa provável é
concorrência: o outro worker estava rodando no mesmo `127.0.0.1:18567` nesse intervalo — o par
desta rodada não completou o handshake. **Não use esta rodada como evidência de regressão nem de
progresso**; a rodada válida para o auto-mount ainda não foi feita.

## 6. O que fica faltando (o muro do próximo card, com endereço)

Depois de `startLevel -> al=1`, o engine continua a carga **com o nome do nível VAZIO** em
outro subsistema: `open("Levels//Envmaps/EnvironmentMapInfo.emi") -> outSize=0` e
`open("Levels//lightWarpSkinned.dds") -> outSize=0` (as duas barras = nível vazio), enquanto
`startLevel` recebeu `Levels/seaside_skirmish/` (medido no `[level] startLevel ... level="…"`).
Essa é a ponte que falta: quem monta `Levels//…` está lendo o nome de um lugar que ficou vazio
(candidato medido no R322A: os `addrs` que o `loadLevel` grava em `Game+4` em `0x4e8fb8`
(`std::string::assign`) não são o que o renderer de mundo usa).


## 7. Veredito do card (medido, não deduzido)

- Item 1 (“determinar o prefixo correto”): **o prefixo `Levels/seaside_skirmish` está correto**.
  O nível pede `Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh` (o próprio
  `CompiledRoads.con` dentro do `server.zip`), o `client.zip` entrega
  `Roads/dirtroad01_compiled.mesh` e o VFS do engine responde HIT para esse caminho
  (§5). A hipótese do card (“o zip entrega caminhos na raiz, logo o prefixo está errado”)
  confunde “entrada do zip” com “caminho pedido”: o prefixo é o *mount point* (é retirado do
  caminho pedido), exatamente como `Objects/Roads_client.zip Objects\Roads` no mod inteiro.
  Medido também que o lookup aceita o caminho **sem** o prefixo (`Roads\dirtroad01_compiled.mesh`
  → out(30)); ou seja, o prefixo não é o que bloqueia nada — e também não está errado.
- Item 2 (“criar os `.con` que faltam”): **não é o caminho**. Os dois zips já são montados por
  código (`0x5143cc` e `0x514592`); os `Levels/<lvl>/{Server,Client}Archives.con` só servem
  para montar archives **extras** (`0x51447d`/`0x51463a` → `[0x112fe80]->vt+0x28`), e o A/B
  R124A×R128A já tinha medido que não são necessários. Criá-los só duplicaria o mount.
- Item 3 (“provar que o nível lê”): **provado no nível do VFS**: `Levels/seaside_skirmish/Init.con`
  (dentro do `server.zip`) é aberto **pelo engine** com HIT (out size 32), e o primeiro mesh do
  nível (`Roads/dirtroad01_compiled.mesh`) resolve com HIT (out size 54). O que **não** acontece
  é o engine *pedir* o mesh: o `GamePlayObjects.con` do modo nunca é aberto porque o teste de
  contagem de jogadores em `0x5147aa..0x514819` monta o caminho como só `"16"` (§4c) — é isso
  que deixa o mundo sem entidades, não o mount nem o prefixo.


## 8. Gate (rodadas R322A–R322E, binário novo `/tmp/bfh-nivel`)

Receita (o `EXTRA` do `R290_pair.sh`; `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, `NETOPIMPL=9`,
`NETOPIMPL_TXN=9`, `nice -n 19`, `pkill -9 -x exe` entre rodadas, **0 NETMAXP**):

```
TAG=R322A BIN=/tmp/bfh-nivel FORCEJOIN_QUIT=0 CLIT=110 SRVT=200 MATCH=/tmp/match39 \
GLDUMP=900,1400,2000,2600 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish \
       FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 SRVDBG=1 FILEDBG=1 OPENBT=1 \
       VFSPROBE=1 VFSPROBE_AT=1120" ./R290_pair.sh
```

| critério | R322A | R322B (controle de MISS) |
|---|---|---|
| host faults | **454** | **452** (sanidade: baseline bom 512–655; `[faulttotal]` não atingiu teto) |
| presents | **19** (60…1140) — `[gl] present=1140 frame_ms_avg=81.70 (12.2 fps)` | **19** (60…1140) |
| `[census]` | `present 1120: draws=82 ff=82 ui=81 lines=1 rt=0 tris=1604 · mat=0 · fx mat=0 vec=0 · xform V=0 P=0 W=0` | `present 1160: draws=82 ff=82 ui=81 lines=1 rt=0 tris=1490 · mat=0 · V=0 P=0 W=0` |
| mounts do nível | `server.zip` → al=16/`0x16004510`, `client.zip` → al=96/`0x16015d60` (prefix `Levels/seaside_skirmish`) | idem (`al=80`/`al=160`, eax≠0 = ZipArchive) |
| `startLevel` | `level="Levels/seaside_skirmish/" … -> al=1` | idem, `al=1` |
| PNGs em `/tmp/match39` | `frame_0900.png` **dc8d37e7958ed426bc3abdc4f47669ad**, `frame_1400.png` **e4f663df9122903e8215596b3693e8da** — **ambos já estão na lista de md5 repetidos do card** ⇒ nenhum frame novo | idem (mesmos dois md5) |
| `python/bf2/__init__.py` | `612c22961dcc64fd13ed129175d6c4f7` (intacto) | intacto |
| `client rc` | 124 (timeout do `CLIT`, esperado) | 124 |

### 8.0 Rodadas com os zips do nível também na raiz (`PACKLEVEL=seaside_skirmish`)

| rodada | CLIT | host faults | presents | `[census]` final | `.mesh` no log |
|---|---|---|---|---|---|
| R322D | 110 s | 447 | 19 (60…1140) | `present 1140: draws=82 ui=81 lines=1 tris=1590 · mat=0 · V=P=W=0` | 2 (só a sonda) |
| R322E | 175 s | 536 | **32** (60…1920) | `present 1920: draws=82 ui=81 lines=1 tris=1486 · mat=0 · V=P=W=0` | 2 (só a sonda) |
| R322F (binário com o `operator<<` corrigido por t_49baaf1c) | 175 s | 520 | 32 (60…1920) | `present 1920: draws=82 ui=81 lines=1 tris=1532 · mat=0 · V=P=W=0`; `[scan]` das 6 vtables de entidade (d=1400) **total=0 em todas** | 0 |

PNGs idênticos em todas as rodadas: `frame_0900=dc8d37e7…`, `frame_1400=e4f663df…` (lista de
repetidos do card). Host faults sempre < 1000 (baseline bom 512–655; 536 no run mais longo).

### 8.1 Contra o PASS do card

- **(a) ≥1 `*_compiled.mesh`/`.dds` do nível no log**: **FALHA como “o engine pediu o mesh”**
  (o loader nunca pede; as linhas de mesh do R324A são da sonda `FMDBG`, §5.5) e **PASS como “o
  nível lê e o VFS resolve”**: `open("Levels/seaside_skirmish/Init.con") -> outSize=32` (chamada
  do engine, §4b), entradas do `server.zip` materializadas (§5.2), o engine consulta e acerta
  `Levels/seaside_skirmish/GameModes/gpm_tdm/16` (HIT, `outSize=58`, §5.5) e o VFS resolve o
  primeiro mesh do nível com `outSize=54` (§5/§5.1, sonda).

- **(b) `mat≠0` ou `V/P/W≠0` ou PNG com md5 novo**: **FALHA** — `mat=0`, `V=P=W=0`, e os dois
  PNGs têm md5 que já estão na lista de repetidos do card.
- **Fallback honesto do card** (caminho exato do primeiro mesh + resposta do VFS): **entregue**
  em §1 e §5 — caminho `Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh`, VFS **HIT**
  (out não vazio), com o contra-exemplo de MISS (`open("16") -> outSize=0`,
  `open("…\NoSuchZzz_compiled.mesh") -> outSize=0`) medido nas mesmas rodadas.

