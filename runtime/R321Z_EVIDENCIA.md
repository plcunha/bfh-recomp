# R321Z — card t_6237ddee: o mount do nível está **certo** (prefixo medido); quem não anda é a
# **cadeia de script**, e ela morre com endereço (0x514819)

> `R321_EVIDENCIA.md` (mesmo diretório) é do card irmão **t_49baaf1c** e está sendo escrito por
> outro worker — este arquivo é só do **t_6237ddee**.

Binário de trabalho **`/tmp/bfh-view`** — e aí está o primeiro fato operacional: **outro worker
estava reconstruindo o MESMO `/tmp/bfh-view` e rodando o MESMO `R290_pair.sh` em paralelo**
durante esta rodada. Medido: `strings` com `VFSPROBE`/`OPENBT`, mtime 23:41 → 00:05 → 00:43,
md5 `0aae7e79…` → `36cad1d9…` → `7a9b0c56…`; processo `timeout 200 /tmp/bfh-view ./bfheroes.exe`
com `TAG=R321N` vivo 23:53-00:00. Rodadas minhas `R321B/D/E/X` morreram por `pkill` externo
(0 presents, 89-137 host faults) e `R321R`/`R321U` foram **sobrescritos** por tags iguais. Por
isso as medições citadas foram refeitas em tags únicas (`R321Z1`, `R321Z2`) e copiadas na hora
para **`R321_evid_logs/`**. `python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`**
(intacto, conferido no início e no fim).

## Resumo de uma linha

A premissa do card está **errada e agora está medida**: o prefixo `Levels/seaside_skirmish` é o
**correto** — é o mesmo que o `CompiledRoads.con` do nível usa e o mesmo que o próprio
`startLevel` passa ao `mountArchive`; pedir sem prefixo é que dá MISS. Os
`ClientArchives.con`/`ServerArchives.con` do nível **não** são o caminho do mount (o engine
monta os dois zips sozinho) e criá-los **não muda nada** (A/B com 4 configurações). O nível
**lê** o `Init.con` do ZipArchive e o entrega ao executor de script — o que não anda é o
encadeamento dos `run`: nenhum `run` do nível chega a resolver arquivo. O passo que morre tem
endereço: **`0x514819`**, `startLevel` chama `FileManager vt+0x1c` com um caminho montado em
`0x5147de..0x5147f1` que sai como **número puro** (`"16"`,`"32"`,`"48"`,`"64"`,`"128"`).

---

## 1. Item 1 do card — qual é o prefixo correto? **MEDIDO, não deduzido**

Knob `VFSPROBE` (chama o `FileManager::open` **real** do engine, `0x804dc2`, com `flag=0`,
depois do `loadLevel`, e imprime `al` + a string resolvida). Rodada **R321Z2**, dispatch 1250,
`mountsSize=1` (o ZipArchive do nível):

```
[vfs] dispatch 1250 VFSPROBE: FileManager[0x11d99d0]=0x100649b0 mountsSize=1 paths=6
[vfs]   Levels\seaside_skirmish\Lightmaps\tx00x00.dds          -> al=160 eax=0x05fe6da0 out(45)="Levels\seaside_skirmish\Lightmaps\tx00x00.dds"
[vfs]   Lightmaps\tx00x00.dds                                  -> al=160 eax=0x05fe6da0 out(0)=""
[vfs]   Levels\seaside_skirmish\Hud\Minimap\ingameMap.dds      -> al=160 eax=0x05fe6da0 out(49)="Levels\seaside_skirmish\Hud\Minimap\ingameMap.dds"
[vfs]   Hud\Minimap\ingameMap.dds                              -> al=160 eax=0x05fe6da0 out(0)=""
[vfs]   Levels\seaside_skirmish\EnvMaps\EnvironmentMapInfo.emi -> al=160 eax=0x05fe6da0 out(54)="Levels\seaside_skirmish\EnvMaps\EnvironmentMapInfo.emi"
[vfs]   Levels\seaside_skirmish\CompiledRoads.con              -> al=160 eax=0x05fe6da0 out(41)="Levels\seaside_skirmish\CompiledRoads.con"
```

`al=160` é o byte baixo do ponteiro do objeto de saída, **não** é status; o status é
`out(size) != 0`, exatamente o teste do `FileManager::open` em `0x803eac`.

Leitura: **com** o prefixo → HIT em `.dds` de lightmap, `.dds` de Hud, `.emi` de envmap e no
`.con` do nível; **sem** o prefixo → MISS nos dois pares de controle. O mount casa
`prefixo + entrada-do-zip` e **retira** o prefixo do nome pedido — o zip ter entradas na raiz
(`Roads/…`, `Colormaps/…`, `Hud/…`) é irrelevante. `EnvMaps` casando com a entrada `Envmaps/`
prova que a busca é case-insensitive.

Fonte da verdade do lado do dado — `CompiledRoads.con`, **dentro** do `server.zip` do nível:

```
object.create west_dirtroad
object.geometry.loadMesh Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh
object.absoluteposition 56.564/128.121/-212.008
```

⇒ o jogo pede o mesh **com** o prefixo de nível. `prefix="Levels/seaside_skirmish"` está **certo**.

Prova por dentro do archive (GTRACE no slot `vt+0x1c` do ZipArchive do nível, `0x840f5d`, R321C):

```
[gt]> 00840f5d ret=00804eaf ecx=16006550 a1=05fedc80("Levels/seaside_skirmish/Init.con")
[gt]< 00840f5d eax=16017501        ← handle != 0 = o zip TEM a entrada
```

## 2. Item 2 do card — criar `ClientArchives.con`/`ServerArchives.con` do nível? **NÃO é o conserto**

Os dois mounts não vêm de `.con` nenhum: é o próprio `startLevel` (`0x5143cc` para
`server.zip`, `0x514592` para `client.zip`) chamando `[0x11d99d0]->vt+0x7c` (`0x805922`) com o
prefixo em `this+0x1dc`. Medido (R321A, `FILEDBG=1`):

```
[file] open() this=0x100649b0 path="Levels/seaside_skirmish/server.zip" flag=1
[file] handlerTry ... zipHandlerOpen(0x8418a2) -> 0x16004370
[file] pos-mount ... mapSize=1
[file] open() this=0x100649b0 path="Levels/seaside_skirmish/client.zip" flag=1
[file] handlerTry ... zipHandlerOpen(0x8418a2) -> 0x16015bc0
```

As tentativas de abrir os `.con` do nível vêm **depois** dos dois mounts e não mudam nada:

```
[file] CANNOT OPEN: "mods\bfheroes\Levels\seaside_skirmish\ServerArchives.con"
[file] CANNOT OPEN: "Levels\seaside_skirmish\ServerArchives.con"
[file] CANNOT OPEN: "mods\bfheroes\Levels\seaside_skirmish\ClientArchives.con"
[file] CANNOT OPEN: "Levels\seaside_skirmish\ClientArchives.con"
```

A/B desta rodada (o dir do nível tem só `Info/<map>.desc`, `archive.md5`, `client.zip`,
`server.zip`; os `.con` moram **dentro** do `server.zip`, e o `ClientArchives.con` do nível não
existe no jogo original):

| rodada | o que mudei | resoluções de arquivo do nível | `grep .mesh` |
|---|---|---|---|
| R321C | nada | 1 (`Init.con`) | 0 |
| R321F | `server.zip` **extraído inteiro** no dir do nível | 1 | 0 |
| R321T | + stubs `Weather.con`/`Sounds.con`/`tmp.con`/`Overgrowth/OvergrowthCollision.con` | 1 | 0 |
| R321Y | os `.con` do nível na **raiz do mod** (`run` relativo resolveria) | 1 | 0 |

## 3. Item 3 do card — prova de leitura / **fallback honesto**

**O que É lido do nível** (GTRACE `0x803e88` = resolvedor de caminho; `0x80d9e1` = executor de
linha de console/script):

```
[gt]> 00803e88 ret=005100d7 ecx=100649b0 a1=05fede38("Levels/seaside_skirmish/Init.con")
[gt]< 00803e88 eax=05fedc01                       ← al=1: HIT
[gt]> 0080d9e1 ret=0080c9fa ecx=011dbd10 …        ← o script foi entregue ao executor
```

`loadTemplates("Objects/")` também passa (R321C):

```
[gt]> 00515578 ret=00514b9e a1=05fee058("Objects/")
[gt]< 00515578 eax=00000001
```

**O primeiro mesh que o jogo pediria** (se a cadeia andasse) é
`Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh`, e o VFS responde **HIT** (§1; e de
novo em R321Z1: `out(54)="Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh"`).

**Por que ele nunca é pedido.** Em todas as rodadas válidas, requisições a `*.mesh` feitas pelo
jogo = **0** (`grep .mesh` só acha as linhas do próprio probe) e resoluções de arquivo do nível
= **1** (`Init.con`): nada de `Heightdata.con`, `Terrain.con`, `CompiledRoads.con`,
`InitLogic.con`, `GameModes/.../GamePlayObjects.con` — mesmo com os `.con` na raiz do mod
(R321Y), ou seja o `run` relativo nem chega ao resolvedor.

**O passo que morre, com endereço** (GTRACE `0x803e88`, R321U; igual em R321T/Z1):

```
[gt]> 00803e88 ret=00514819 ecx=100649b0 a1=05fedfa4("16")  a3=00000005 a4=15d36b80
[gt]> 00803e88 ret=00514819 … ("32") … ("48") … ("64") … ("128")
```

`0x514819` = `call [edx+0x1c]` com `ecx=[0x11d99d0]` (FileManager) — um **terceiro** entry point
do FileManager (≠ `open` `vt+0x50`), que resolve e executa um arquivo. O argumento é o caminho
montado em `0x5147de..0x5147f1` (`MR16(0x10feee4)` + `0xd75984` + `[ebp+8]` + `0x12b95e0`/
`0x12b93fc`/`0x004010d2`) e sai como **número puro** — os tamanhos de time 16/32/48/64/128, os
mesmos do `<maptype players="16">` do `.desc`. Resolve `"16"` → MISS → `[ebp+0x1b]=0` → o ramo
seguinte é pulado; é esse desvio que descarta o resto do carregamento (incluindo
`CompiledRoads.con` → `loadMesh`).

`LVLSTACK=1` (conserto do `?sputn@ ret 8`, ESTADO R139) **não muda** esse ponto: R321U rodou com
`LVLSTACK=1`, 548 host faults / 32 presents / 0 mesh, e os cinco números continuam lá.

## 4. Sanidade das rodadas

| TAG | o que testou | host faults | presents | `.mesh` | observação |
|---|---|---|---|---|---|
| R321A | `FILEDBG=1` (trace do FileManager) | 529 | 32 | 0 | mounts `flag=1` + `.con` ausentes |
| R321C | `GTRACE=0x840f5d,0x515578` | 535 | 30 | 0 | archive HIT no `Init.con`; `loadTemplates("Objects/")=1` |
| R321F | `server.zip` extraído no dir do nível | 534 | 31 | 0 | idêntico ao R321C |
| R321T | stubs dos `.con` que faltam | 539 | 32 | 0 | idêntico |
| R321U | `LVLSTACK=1` | 548 | 32 | 0 | idêntico |
| R321Y | `.con` do nível na **raiz do mod** | 534 | 31 | 0 | `run` relativo não resolve nada |
| R321Z2 | `VFSPROBE` (tabela do §1) | 461 | 21 | 0 | HIT/MISS limpos, imune a poluição |
| R321B/D/E/X | — | 128/39/137/89 | 0 | 0 | **mortos por `pkill` do outro worker** |

`[census]` da rodada limpa (R321Z2, present 1280):

```
[census] present 1280: draws=82 shader=0 ff=82 ui=81 lines=1 rt=0 tris=1620 | vsc=0 mat=0 | fx mat=0 vec=0 | xform V=0 P=0 W=0
```

PNGs em `/tmp/match39` — **inalterados, e os dois já estão na lista proibida do gate**:

```
dc8d37e7958ed426bc3abdc4f47669ad  frame_0900.png   1648 cores
e4f663df9122903e8215596b3693e8da  frame_1400.png  31946 cores
```

`loadLevel` continua devolvendo 1 (`[+110]=2 [+9c]=0 [+1bd]=0`) e o caminho do modo continua
correto (`[vsprintf_s] "GameModes/gpm_tdm/16/"`).

⇒ **Critério (a) do gate NÃO fecha** (jogo nunca pede `*_compiled.mesh`/`.dds` do nível) e
**critério (b) NÃO fecha** (`mat=0`, `V=P=W=0`; md5 dos PNGs são os proibidos). Entrego o
**fallback honesto** do card: caminho exato do primeiro mesh + resposta do VFS (HIT) + por que
ele não é pedido (endereço acima).

## 5. Correções ao enunciado do card

1. *"o mount usa prefix="Levels/seaside_skirmish" com zip de caminhos na raiz"* ⇒ o prefixo
   **está certo**; o dado do nível pede `Levels\seaside_skirmish\Roads\…`. Quem responde errado
   é a variante **sem** prefixo (§1).
2. *"criar os ClientArchives.con/ServerArchives.con que faltam"* ⇒ **não é** o conserto e não
   muda nada (§2). Eles não são o caminho do mount, e o BFHeroes shipa os `.con` do nível
   **dentro** do `server.zip`.
3. *"loadLevel devolve 1 mas nada do nível é lido"* ⇒ parcialmente falso: o `Init.con` **é**
   lido do ZipArchive (handle ≠ 0) e entregue ao executor (`0x80d9e1`); o que não anda é a
   cadeia de `run` dentro dele.
4. O mount não é nosso: é `LevelManager::startLevel` (`0x5143cc` / `0x514592`).

## 6. Próximo passo, com endereço

* **`0x514819` + `0x5147de..0x5147f1`**: achar qual overload de `std::string` (`0x12b95e0` /
  `0x12b93fc` / `0x004010d2`, com `MR16(0x10feee4)` e `0xd75984`) devia montar
  `GameModes/<modo>/<n>/<arquivo>` e devolve só o número; conferir `[ebp+8]`/`[ebp+0xc]` em
  cada iteração do laço `L_005147aa` e comparar com o mesmo trecho no caminho do servidor
  dedicado (onde o modo carrega).
* **`0x80d9e1`**: recebe o `Init.con` do nível e os `run` não geram resolução nenhuma —
  instrumentar o handler de `run` do interpretador, ou provar que ele exige um "current script
  dir" que nunca é setado no caminho do cliente.
* Quando (a) andar, a prova de mesh já está pronta: o VFS entrega
  `Levels\seaside_skirmish\Roads\dirtroad01_compiled.mesh` (HIT) e o `CompiledRoads.con` já
  pede exatamente esse nome.

## 7. Estado do workspace (o que eu toquei e restaurei)

* `mods/bfheroes/Init.con` — **restaurado** do pristine
  `/root/bfh-work/poc/game-full/mods/bfheroes/Init.con`:
  md5 **`6cbc10955d256ae077cdd4d3c347e022`** (1240 B). *(No A/B eu o sobrescrevi por engano com o
  `Init.con` do nível; o restore foi conferido por md5 e as rodadas seguintes (R321Y/Z1/Z2)
  rodaram normal — 534/527/461 host faults.)*
* Dir do nível `mods/bfheroes/Levels/seaside_skirmish/` — **idêntico ao pristine** (só `Info/`,
  `archive.md5`, `client.zip`, `server.zip`; `diff` contra `game-full` = vazio).
* Raiz do mod — os `.con`/`GameModes/`/`Overgrowth/` do A/B foram removidos; voltou à lista
  original de 11 `.con`.
* **Não é meu** (outro worker, 00:12): `/root/bfh-work/poc/game/Roads/` e `GameModes/` na raiz do
  jogo — foi por isso que o probe de R321Z1 passou a resolver `Roads\dirtroad01_compiled.mesh`
  sem prefixo (via search path do disco, **não** via mount). O par de controle limpo é o de
  **R321Z2** (`Lightmaps/…`, `Hud/…`), imune a essa poluição.
* Rodadas `R321A…R321Z2`; logs preservados em `R321_evid_logs/`.


## 8. Addendum (01:05→01:40) — o primeiro elo consertado e o que sobrou

Um card irmão (**t_698a6c10**) implementou, enquanto eu rodava, o handler de
`operator<<` de `std::string`/`const char*` e depois o de `?sputn@` em `msvcp_str.c`
(o `oss << …` do laço `0x5147aa..0x514819` de `startLevel`). Efeito medido com o
binário construído por mim a partir daquele arquivo (**`/tmp/bfh-lvl`, md5
`df8171b22e64468aabfc84af39e341a0`**, `SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-lvl ./build_f3d.sh`, 13 s):

| rodada | binário | o que o `0x514819` recebe | resultado |
|---|---|---|---|
| R321U (01:25) | `/tmp/bfh-view` (sem o fix) | `"16"`, `"32"`, `"48"`, `"64"`, `"128"` | MISS (número puro) |
| **R322A** (01:10) | `/tmp/bfh-lvl` (com o fix) | **`"Levels/seaside_skirmish/GameModes/gpm_tdm/16"`** … `…/128` | MISS (falta o sufixo) |
| R322B (01:15) | idem, com o `server.zip` **extraído** no dir do nível | idem | MISS |
| R322F (01:35) | `/tmp/bfh-lvl2` (build do `msvcp_str.c` de 01:12, com `?sputn@`) | idem (sem `/GamePlayObjects.con`) | MISS |

⇒ o fix do irmão **funciona**: o caminho deixou de ser número e passou a ser o caminho
real do nível. O que ainda falta é o **sufixo** (`/GamePlayObjects.con`): o laço testa a
existência do **diretório** do modo e, sem entrada de diretório no zip (nenhum zip do jogo
tem: `Common_client.zip` 64 entradas / 0 dirs, `Menu_client.zip` 2367/0, `server.zip` 30/0,
`client.zip` 142/0), a sonda dá MISS e o ramo que carregaria os scripts do modo é pulado.

Medição que separa sonda × caminho (knob `VFSPROBE`, rodada R322D/R322E, `/tmp/bfh-lvl`):

```
[vfs] dispatch 1250 VFSPROBE: FileManager[0x11d99d0]=0x100649b0 mountsSize=1 paths=3
[vfs]   Levels\seaside_skirmish\GameModes\gpm_tdm\16   -> out(58)="mods/bfheroes/Levels\seaside_skirmish\GameModes\gpm_tdm\16"   HIT (disco)
[vfs]   Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con -> out(64)=…  HIT (zip)
[vfs]   Levels/seaside_skirmish/GameModes/gpm_tdm/16 (só o diretório)    -> HIT com o server.zip extraído
```

Ou seja: **depois** do `loadLevel` o mesmo caminho resolve (inclusive o diretório, desde que
exista no disco); **durante** o laço em `0x514819` ele não resolve. A diferença fica entre
`0x5147de` e `0x514819` (estado do `FileManager`/lista de search paths nesse instante) — é
onde o próximo card deve olhar, junto com o sufixo faltante.

Estado final das rodadas desta continuação: R322A 522 faults/32 presents, R322B 534/32,
R322C 529/31, R322D 512/31, R322E 508/30, R322F 519/32 — `grep .mesh` = 0 em todas,
`[census]` continua `mat=0 | xform V=0 P=0 W=0`.

### 8.1 Última medição (R322G, 01:50)

`MSVDBG=0x402fe2` (call site de `?sputn@` no `operator<<(char const*)` inline do exe) em
`/tmp/bfh-lvl2`: **0** linhas `[msvdbg]` na rodada inteira ⇒ `?sputn@` **não** é chamado
daquele endereço, então o literal `/GamePlayObjects.con` não é escrito por ali (o comentário
que atribuía o sufixo perdido ao `sputn` não se confirma neste build). Rodada R322G: 519
host faults, 32 presents, `grep .mesh` = 0.
