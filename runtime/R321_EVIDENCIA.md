# R321 — card t_49baaf1c: por que o mundo do nível está vazio, com endereço

Binário de trabalho **`/tmp/bfh-view`** (md5 **`7a9b0c56f3663de930cc7a64815443d7`**, 594 900 784 B; o mesmo
binário rodou o gate R321H). `python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (intacto).
Rodadas: R321A (contaminada por concorrência), R321M, R321N, R321P, R321S, R321V, R321X, R321R,
R321U, R321G/R321H (gate).

**Resumo de uma linha**: o nível **monta** os dois zips (`Levels/seaside_skirmish/server.zip`
e `client.zip`) e o conteúdo deles **é alcançável** — mas com o prefixo que o `startLevel`
usa (`Levels/<lvl>`) os nomes que o resto do engine pede (raiz: `GameModes/...`, `Roads/...`)
**não resolvem**; corrigido isso, o mundo **continua vazio** porque o estágio que executa os
scripts do nível (`Init.con` → `GamePlayObjects.con`, 62 `Object.create`) **nunca chega a
carregar o arquivo**: o laço de enumeração entrega ao `open` só o **número** do contador
(`path="16"`, medido pelo card irmão com `OPENBT`, §3.1) e, mesmo com o nome completo, ele é
raiz-relativo contra um mount com prefixo (§3). Sem esse estágio não existe ControlPoint/SpawnPoint/
ObjectSpawner/Kit/Soldado — e, sem entidade, não existe PlayerControlObject, nem câmera, nem
view para `0x4882de` empurrar.

---

## 0. Colisão de workers (registrada, não é teoria)

Havia **dois workers** no mesmo binário/diretório/log ao mesmo tempo (este card e
`t_6237ddee`, prio 135). Cada `R290_pair.sh` faz `pkill -9 -x exe` e `rm -f /tmp/${TAG}_client.log`;
medido em R321A: log de 36 KB, parado no carregamento do menu, e
`grep: /tmp/R321A_client.log: No such file or directory` **depois** do `wait` do cliente,
porque o outro processo apagou o arquivo por baixo.

**Conserto aplicado (vale para os dois)**: `R290_pair.sh` agora pega
`flock -w 900 /tmp/bfh_run.lock` antes de qualquer coisa — as rodadas **enfileiram** em vez
de se matarem. Primeira linha do log da rodada: `== lock /tmp/bfh_run.lock adquirido (TAG=…)`.
Todas as rodadas válidas abaixo rodaram com o lock.

## 1. O que o `startLevel` FAZ (medido, não inferido)

Estático: `0x51415e` (`LevelManager::startLevel`, vtable `0xd7278c`+0x14) —
`0x514184` sai se `byte[cgl+0x50]`; `0x5141cf`/`0x514552` testam
`byte[0x1174d99]` (**`GSDedicated`**, getter `0x46659c`, setter `0x4665a2`, leitura em
`0x40f3fa` do config); monta `<lvl>/server.zip` (`0x805922` = `FileManager::mountArchive`),
executa `<lvl>/ServerArchives.con`, monta `<lvl>/client.zip`, executa `<lvl>/ClientArchives.con`;
`0x5147a3..0x51485f` enumera `GameModes/<modo>/<N>/GamePlayObjects.con` (array de WORDs
`0x10feee4..0x10feeee`, testando `[0x11d99d0]->vt+0x1c` = “existe”, `0x803e88`) e empurra
os N válidos num vetor; `0x514d8b` lê `byte[cgl+0x51]` (slot `vt+0x158` = `0x50edbe`)
e escolhe o rótulo `"host"`/`"client"`, que vira `v_arg1` dos scripts.

`FileManager` = `0x100649b0`, vt `0x00e6250c`; `vt+0x1c` = `0x803e88` (existe),
`vt+0x50` = `0x804dc2` (open), `vt+0x7c` = `0x805922` (mountArchive).

**Knob novo `LVDBG`** (estado real, por dispatch):

```
[lv] d=900  GSDedicated[0x1174d99]=0 [0x1174d9a]=0 | LevelManager=157b2030 vt=00d7278c ClientGameLogic
[lv]   +0x50=0 +0x220=0 +0x1bd=0
[lv] d=1200 GSDedicated=0 [0x1174d9a]=0 | +0x50=1 +0x220=0 +0x1bd=0     <- startLevel rodou
```

⇒ **nenhum flag bloqueia**: `GSDedicated=0`, `+0x220=0`, e `+0x50` vira 1 (o caminho normal,
com os dois mounts).

## 2. Os dois zips SÃO montados (medido com `SRVDBG=1`)

```
[mount] archive(0x805922) this=0x100649b0 vt=0x00e6250c
        path="Levels/seaside_skirmish/server.zip" prefix="Levels/seaside_skirmish" flag=1 -> eax=0x16004250
[mount] archive(0x805922) ... path="Levels/seaside_skirmish/client.zip" prefix="Levels/seaside_skirmish"
        flag=1 -> eax=0x16015aa0
```

`eax` é **ponteiro de objeto archive** (não booleano) ⇒ o mount não falhou. O `byte[fm+0x6d]`
que recusa o mount (“not supported in runtime”, `0x805948`/`0xe62014`) **já está em 1** —
`MOUNTFIX` é desnecessário.

## 3. O prefixo do mount não é o nome que o engine usa (knob novo `FMDBG`)

`FMDBG` chama o **próprio** FileManager: `exists = vt+0x1c` e `open = vt+0x50`
(`sub_00804dc2`), com um `std::string` construído por `bfh_str_build` (layout real:
`_Mysize` em `+0x14`, `_Myres` em `+0x18`, `_Bx` em `+4`). R321S (sem `PACKLEVEL`):

```
[fm]   Objects/staticobjects/levels/seaside_skirmish.con            exists=1  -> "mods/bfheroes/Objects/staticobjects/levels/seaside_skirmish.con"
[fm]   Init.con                                                     exists=1  -> "mods/bfheroes/Init.con"
[fm]   Levels/seaside_skirmish/Init.con                             exists=1  -> "mods/bfheroes/Levels/seaside_skirmish/Init.con"
[fm]   GameModes/gpm_tdm/16/GamePlayObjects.con                     exists=0  -> ""        <<< o nome da ENUMERAÇÃO
[fm]   Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con exists=1 -> "…Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"
[fm]   StaticObjects.con                                            exists=0  -> ""
[fm]   Levels/seaside_skirmish/StaticObjects.con                    exists=1  -> "…"
[fm]   Roads/dirtroad01_compiled.mesh                               exists=0  -> ""        <<< as MALHAS
[fm]   Levels/seaside_skirmish/Roads/dirtroad01_compiled.mesh       exists=0  -> ""
```

Isto é o **fato novo do card**: `server.zip` (30 entradas) e `client.zip` (142 entradas) têm
todos os nomes **relativos à raiz** (`GameModes/gpm_tdm/16/GamePlayObjects.con`,
`Roads/dirtroad01_compiled.mesh`, `Init.con`, `Terrain.con`, `StaticObjects.con`), e o mount
é feito com prefixo `Levels/<lvl>` ⇒ **tudo que o engine pede na raiz dá miss**, enquanto só
`Levels/<lvl>/…` acerta. A enumeração de `GameModes/<modo>/<N>/GamePlayObjects.con`
(§1) é exatamente um pedido na raiz ⇒ vetor vazio ⇒ nenhum `GamePlayObjects.con` carregado.

**Knob novo `PACKLEVEL=<nível>`** (no `fileio.c` do runtime, não no jogo): monta
`Levels/<lvl>/server.zip` e `client.zip` **na raiz** do VFS do mod (o `pack_resolve` que já
serve os `*_Archives.con` globais), com `mount.root=1` para casar qualquer caminho.
Resultado medido (R321V):

```
[fm]   GameModes/gpm_tdm/16/GamePlayObjects.con   exists=0 -> 1      (raiz agora acerta)
[fm]   Roads/dirtroad01_compiled.mesh             exists=0 -> 1
[fm]   Levels/seaside_skirmish/Roads/…            exists=0 -> 1      (o prefixo do mount também passou a acertar)
[fm]   StaticObjects.con                          exists=0 (segue 0 mesmo com o zip na raiz: ver nota)
```

Nota medida, sem explicação fechada: com `PACKLEVEL`, `GameModes/…/GamePlayObjects.con`,
`Roads/…_compiled.mesh` e `Levels/<lvl>/Roads/…` passam a `exists=1`, mas
`StaticObjects.con` e `InitLogic.con` **na raiz** continuam 0 (`Levels/<lvl>/StaticObjects.con`
dá 1). Ou seja: o `exists` do engine (`0x803e88`) não consulta o mesmo caminho para nomes de
**um componente**; isso é uma pista separada, não o muro (o muro é o §4).

### 3.1 Dois defeitos em série (cruzamento com o card irmão `t_6237ddee`)

O card irmão, rodando no mesmo build, mediu com o knob `OPENBT` que **nem o nome completo
chega ao `open`**: o laço de enumeração (`0x5147aa..0x514819`) empurra o **número** do
`WORD[0x10feee4]` como se fosse string (`0x5147c5: push eax` depois de
`movzx eax, WORD[eax]`), e o `FileManager::open` recebe `path="16"` (`outSize=0` → MISS).
Ou seja:

1. **defeito 1** — a montagem do caminho no laço só entrega o número (medido por eles com
   `OPENBT`: cadeia `0x803ea4 ← 0x514600 ← 0x514819 ← 0x804dbf`);
2. **defeito 2** (este card) — mesmo com o caminho completo, ele seria **raiz-relativo** e o
   mount do nível usa prefixo `Levels/<lvl>` (§3): `exists("GameModes/gpm_tdm/16/
   GamePlayObjects.con")=0`.

Consertar só um dos dois não cria entidade — foi exatamente o que R321V/R321X mostraram
(`PACKLEVEL` ligado, `exists=1`, e ainda assim `HEAPSCAN` 0/0/0/0 no dispatch 1300).

## 4. …e o mundo CONTINUA vazio (o estágio de scripts nunca roda)

R321V e R321X (este último com `CGLSRV=1`, que força `byte[cgl+0x51]=1` = rótulo `"host"`),
dispatch 1300, varredura por vtable na heap comprometida (`HEAPSCAN`):

```
[scan] d=1300 vt=00dfb1f4 total=0     ControlPoint
[scan] d=1300 vt=00dfa5b4 total=0     SpawnPoint
[scan] d=1300 vt=00df90a4 total=0     ObjectSpawner
[scan] d=1300 vt=00e06254 total=0     PlayerControlObject
[census] present 1920: draws=82 ui=81 lines=1 tris=1562 | xform V=0 P=0 W=0
host faults: 537 (R321V) / 531 (R321X)
```

Nenhum `*.mesh` do nível é aberto, nenhuma entidade existe, o census é idêntico ao baseline
(82 draws, 81 de UI). Ou seja: **resolver os nomes não basta** — falta o estágio que
*executa* os scripts do nível.

## 5. Qual é o estágio que falta (o conteúdo do que não roda)

`Levels/seaside_skirmish/server.zip` (30 entradas) contém:

| arquivo | o que faz |
|---|---|
| `Init.con` | `run Heightdata.con`, `run Terrain.con`, `run Sky.con`, `run CompiledRoads.con`, `run Sounds.con`, `Undergrowth.load Levels\seaside_skirmish\`, `run Overgrowth/Overgrowth.con`, `run AmbientObjects.con`, `run Water.con`, `run InitLogic.con` |
| `GameModes/gpm_tdm/16/GamePlayObjects.con` | **1889 linhas**: `ObjectTemplate.create ObjectSpawner …` e **62 `Object.create`** + **6 `ObjectTemplate.create ControlPoint`** |
| `StaticObjects.con` | 4052 linhas de colocação de objetos estáticos |
| `GameModes/gpm_tdm/16/GameLogicSettings.con`, `InitLogic.con`, `Terrain.con`, `Heightdata.con`, `sky.con`, `Water.con`, `CompiledRoads.con` | resto do mundo |

`client.zip` (142 entradas) = as malhas (`Roads/*_compiled.mesh`).
Ou seja: **o mundo inteiro é definido por esses scripts**, e é por isso que sem eles não há
nem geometria nem entidade — e sem entidade não há PCO, sem PCO não há câmera, sem câmera
`0x4880dd` rejeita tudo e `0x4882de` empurra 0 registros.

Estático: o carregador de `InitLogic.con` é `0x4feb87` (mensagem
`0xd70e18 "InitLogic.con file not found, spawn logic will not work without this file:"`,
caminho = `<GSLevelDirectory>/InitLogic.con`, testado com `[0x11d99d0]->vt+0x1c` em `0x4fed92`).
Ele **só é alcançado** por `0x4ff568` (slot `+0x20` da vtable alternativa `0xd721b4`, gêmea de
`0xd7278c`) → `0x4ff614` → `0x4feb87`. Isto é o **ramo de servidor/host do game logic**, e
nada no caminho do cliente o chama: `Game::loadLevel 0x4e8f5f` devolve 1 logo depois de
`startLevel` e o estado do Game fica em `[+0x110]=2`, sem ninguém avançar.

## 6. Gate de não-regressão (receita do card, sem knobs novos)

**R321H** no binário final `7a9b0c56…` (`/tmp/R321H_client.log`):

```
host faults: 516        (< 1000; R320K era 526)  [faulttotal] não chegou ao teto
presents:    32          (60 … 1620)
[census] present 1660: draws=82 shader=0 ff=82 ui=81 lines=1 rt=0 tris=1682 | xform V=0 P=0 W=0
SetTransform: 0 ocorrências
python/bf2/__init__.py = 612c22961dcc64fd13ed129175d6c4f7
```

(R321G, rodada anterior com o mesmo shape de código, deu 495 faults / 1660 presents / 1624
tris.) O binário final **contém** todos os knobs novos (`LVDBG`, `FMDBG`, `PACKLEVEL`,
`CGLSRV`, `RUNCON`, `FILEGREP`), **desligados por padrão** ⇒ sem regressão.

## 7. Instrumentos desta rodada

| knob | o que faz |
|---|---|
| `LVDBG=<d>\|-1` | `GSDedicated` (`0x1174d99`), `[cgl+0x50/+0x220/+0x1bd]` e o `std::string` de `+0x1dc` |
| `FMDBG=<d>\|-1` | **pergunta ao FileManager**: `exists` (`vt+0x1c`) e `open` (`vt+0x50`) para 11 caminhos do nível, nas duas formas (raiz e com prefixo) |
| `PACKLEVEL=<lvl>` | monta `Levels/<lvl>/{server,client}.zip` **na raiz** do VFS (runtime, `fileio.c`) |
| `CGLSRV=1` | força `byte[ClientGameLogic+0x51]=1` (rótulo `"host"` de `0x514d8b`) antes do `loadLevel` |
| `FILEGREP=a,b,c` | loga **todo** `CreateFile`/`GetFileAttributes` cujo caminho contenha um dos termos (o `VERBOSE` para em 200 leituras) |
| `SRVDBG=1` (existente) | imprime cada `mountArchive` com caminho, prefixo e o eax |

## 8. Tentativa de EXECUTAR os scripts pelo console do próprio engine (`RUNCON`)

`[0x112fe80]` = `.?AVOldConsole@io@hfe@dice@@` (vt `0x00e63554`, obj `0x011dbd10`) — é o
**Console** cujos slots o `startLevel` usa: `vt+0x24 = 0x80c2c1` (10 args: caminho + 8
`std::string` + o global `0x11dbcf0`, empurrados em `0x514e61..0x514e99`) e
`vt+0x28 = 0x808e84` (o mesmo com `Console+0xf0 = 1`). Knob novo **`RUNCON=<path>|…`**
(+`RUNCON_AT`, `RUNCON_USE=10|24|28`):

| rodada | chamada | eax | efeito no mundo |
|---|---|---|---|
| R321R | `vt+0x10("Levels/seaside_skirmish/Init.con")` | `0x72847310` (lixo de host) | nenhum: HEAPSCAN 0/0/0/0, census 82 draws |
| R321U | `vt+0x24("Levels/seaside_skirmish/Init.con", 8×"", 0x11dbcf0)` | **1** | **nenhum**: HEAPSCAN d=1400 `0/0/0/0` |
| R321U | `vt+0x24("Init.con", 8×"", 0x11dbcf0)` | **1** | nenhum |

⇒ o Console **aceita** o comando (eax=1) mas **nada do nível é carregado**: nem malha, nem
entidade, nem mudança no census (550 host faults em R321U, presents até 1860). O estágio de
scripts não é um "falta chamar": o Console devolve sucesso e não executa o que o script pede
(`run Terrain.con`, `ObjectTemplate.create …`, `Object.create …`) — o próximo card tem de
medir **dentro** do Console/interpretador (o que `0x80c2c1` faz com o caminho, e onde
`run`/`Object.create` param), não tentar mais entradas por fora.

## 9. Próximo passo, com endereço

1. **Executar o estágio de scripts do nível no cliente** — é o único elo que falta, e a
   tentativa por fora já foi feita (§8): o Console aceita (`eax=1`) e não executa. Medir
   **dentro** de `0x80c2c1` (Console::run): o que ele faz com o `std::string` do caminho,
   qual sub-objeto resolve/abre o arquivo, e onde `run`/`ObjectTemplate.create`/
   `Object.create` param (o interpretador tem que existir para `Object.create` criar os 62
   objetos de `GamePlayObjects.con`).
2. Só depois disso faz sentido o item 2/3 do card (criar o PCO e registrar o local player):
   com `ControlPoint`/`ObjectSpawner` vivos, `HEAPSCAN` deixa de dar 0 e a cadeia
   `Player → PCO → câmera → view → 0x4882de` passa a ter onde existir.
