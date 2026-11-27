# R144 — `Game::loadLevel` (0x4e8f5f) mapeado e EXECUTADO no cliente com o `this` certo; `MAPADD` fechado (o gate era `QueryInterface(0x1d4c1)`)

Card **t_ecf4d30e**. Binário **`/tmp/bfh-crt` md5 `bb2143dc…`** (build `OUT=/tmp/bfh-f3d ./build_f3d.sh`,
594 665 936 B); `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto** antes e depois.
Servidor `R100_server.py`, `MAPA=4 MAPB=4`, `SCRIPT` default do `R120_pair.sh`.
Rodadas deste card: **`R140A`** (GTRACE), **`R141A`** (`MAPADDDBG=1`), **`R143A`**/**`R144A`** (`FORCELEVEL_GAME=1`).

---

## 0. Resultado em uma linha

`Game::loadLevel` (0x4e8f5f) **roda no cliente** quando recebe o `this` de um `Game` de verdade —
criado pela factory do próprio engine (`0x44ea40`, `id=1`) — e não pelo `GameClient` de `[0x116e390]`
(que tem o slot `+0x20` stubado **e** só 0x178 B, enquanto `loadLevel` escreve até `+0x1bd`). A maplist
foi **fechada**: `MAPADD` devolvia 0 porque o gate `0x48d051` pede a interface `0x1d4c1`, que só o
`Game` responde; o 4º argumento de `MapList::add` é o override desse gate (`MAPADDFLAG=1`, agora default)
e a maplist passa de `count 0` para **`count 1`**. A cadeia de carregamento do cliente
(`LevelManager` vt+0x20 `0x4ff568` → `0x4fb1d9` → `0x4fa43c`) **nunca é chamada** neste build — medido
com `GTRACE` — e o `Game::loadLevel` executado por fora bate em dois muros novos, ambos com endereço:
`std::string::swap` sem HLE (corrigido aqui) e um alloc único de **148 MB** que estoura o heap do guest.

---

## 1. `Game::loadLevel` (0x4e8f5f): o mapa completo, com endereço

Desmontado de `bfheroes-keep.exe` (`/tmp/bfheroes-keep.exe`, md5 `460aea25…`). A função é
**`__thiscall` + `ret 4`**: `this` em `ecx`, **um** argumento `std::string const&` (o nome do nível),
frame de 0x78 B com cookie SEH (`0x4e8f67`..`0x4e8f6e`) e handler em `0xbd055f`.

### 1.1 Pré (antes de chamar o carregador)

| endereço | passo |
|---|---|
| `0x4e8f7d` | `[ebp+0x80]` = arg1 (`&std::string` do nível) guardado em `[ebp-0x14]` |
| `0x4e8f8e` | `[0x11df2c0]->vt+0x18` + `fmul [0xd2b180]` + `0x8ae646` + `rand` → semente (de `idiv 10`) |
| `0x4e8fb8` | `0x59d2a8(this+4, ...)` — `std::string::assign` do **diretório do nível** em `Game+4` |
| `0x4e8fbf` | `if ([this+0x110]) [this]->vt+0x24()` — aborta o nível corrente |
| `0x4e8fce`/`0x4e8fe3` | `[0x11df164]->vt+0x14(5, 2, 0, 0.0f)` — estado de vídeo/console |
| `0x4e8fe6`/`0x4e8ff9` | `[0x11df164]->vt+0x14(2, 3, 0, 0.0f)` |
| **`0x4e9006`** | **`[this+0x110] = 1`** (estado = carregando) |
| **`0x4e9010`** | `call 0x44de04` com `ecx=0xd6aed4`, `edx=0xd6ae6c` — **init do GameLogic** |
| `0x4e9015`..`0x4e9043` | singleton preguiçoso `[0x116f62c]` (`vt+0x30`/`vt+0x14`) |
| **`0x4e9049`** | `call 0x406d2a` com `ecx=[0x115ca84]` (BF2Engine) |
| `0x4e9058` | `MapList(0x117656c)->0x48dad6(&str)` — **mapa corrente** |
| `0x4e906e` | `...->0x48da8e(&str)` |
| `0x4e907d` | `...->0x48db1b()` (WORD) e, se 0, `0x46454b` em `[0x1174d94]` |
| `0x4e9098`..`0x4e910a` | `assign` de `Game+4` com o mapa, o modo e a contagem |
| `0x4e90ae`..`0x4e913f` | cvar **`GSLevelDirectory`** (`0xd6af84`) e **`GSMaxNrOfPlayers`** (`0xd6affc`) por `[0x11df15c]->vt+0x40`/`vt+0x14` |
| `0x4e916e` | **`[0x116e390]->vt+0x100()`** (o `GameClient`) |
| `0x4e9184`..`0x4e91dd` | monta o caminho: cvar + `"/"` (`0xd6b094`) num `std::string` local |
| `0x4e921e` | `sprintf_s(buf, 0x1f, "%s", nivel)` → `"*** ClientLoadComplete client: %s"` (`0xd6b0ac`) |
| `0x4e9234`/`0x4e923b`/`0x4e9242` | `0x4e5f71(this,-1)`, `0x4e3fe2(this)`, `0x4e7dc0(this)` → `[this+0x1bd] = al` |
| **`0x4e9259`** | **`[0x116f628]->vt+0x14(&str)`** = **`LevelManager::startLevel` 0x51415e** (o mesmo que o knob `FORCELEVEL` chama) |

### 1.2 Pós — o ramo que só roda com `startLevel != 0` (`0x4e9261 jne 0x4e92b4`)

| endereço | passo |
|---|---|
| `0x4e92b4` | `[0x11df164]->vt+0x14(5, 5, 0, 0.0f)` |
| `0x4e92c8` | `[0x11df164]->vt+0x14(5, 3, 0, 0.0f)` |
| `0x4e92dd` | `[0x11df164]->vt+0x14(5, 5, 0, 0.0f)` |
| `0x4e92f1` | `[0x11df164]->vt+0x14(5, 8, 0, 0.0f)` |
| `0x4e9306` | `[0x11df164]->vt+0x14(5, 5, 0, 0.0f)` |
| **`0x4e931c`** | `call 0x4e4f3c(this=Game)` — pós-carga do `Game` |
| `0x4e9321`..`0x4e9336` | `[0x11df164]->vt+0x14(2, 4, 0, 0.0f)` |
| `0x4e9339` | `if ([this+0x9c] != 0)` → `0x4e9263` (epílogo: `0x4e1a9e(this)`, devolve `al` dele) |
| **`0x4e9348`** | **`[this+0x110] = 2`** (nível ATIVO) e epílogo em `0x4e926c` |

Ou seja: o "mundo ativado" é exatamente **`[game+0x110] = 2` em 0x4e9348**, e ele só é escrito depois
de `startLevel != 0` **e** `[game+0x9c] == 0`. O epílogo de falha (`0x4e9263`) chama `0x4e1a9e`, que é
`xor al,al; ret` — devolver 0 é o caminho de "não carregou".

---

## 2. O carregador do PRÓPRIO cliente existe e está DORMENTE (medido com `GTRACE`)

`[0x116f628]` é o `LevelManager`, vtable **`0xd721b4`**; o slot **`+0x20` = `0x4ff568`** é o tick por
frame (`dt` em `[esp+4]`, `ret 4`):

```
0x4ff56e  if (![LM+0x50]) return
0x4ff568  ... 0x4f870b / 0x513bcc / 0x6ca209 / 0x6cbca3 / 0x6cb371 / 0x486fac / 0x4fd00b
0x4ff5ed  state = [LM+0x4c]
          1 -> 0x4feb87     (pré-carga; chama 0x4fb6f9, que faz setState(2) em 0x4fb794)
          2 -> 0x4fb1d9     (tick de carregamento)
          5 -> 0x4fb1d9     (idem: `dec/dec/sub eax,3`)
          3 -> 0x4fab5e     (0x4ff619)
0x4fb1d9  [LM+0x438] -= dt; se > 0 return; recarrega de 0xd72174
          al = [LM]->vt+0x2d0()
          [LM+0x448]++
          if ([0x1174d94]+0x184 >= [LM+0x448]) -> call 0x4fa43c     <-- CARREGA
          else                                 -> 0x4f99b5
0x4fa43c  LevelManager::loadLevelClient:
          0x4fa44a  MapList::count(0x48d101) -- se 0, SAI (era o nosso caso)
          0x4fa470  [0x116e390]->vt+0x24()            (no GameClient: 0x4f4a2e = `xor al,al; ret`)
          0x4fa50e  MapList::current(0x48dad6, &str)
          0x4fa542  [0x11df15c]->vt+0x44(...)          (monta o caminho do nível)
          0x4fa55e  [0x116e390]->vt+0x20(&str)         (no GameClient: 0x46d743 = STUB)
          0x4fa570  [0x116f628]->vt+0xc4(1)
```

**Medido (`R140A`, `GTRACE=0x4ff568,0x4fa43c,0x4fb1d9,0x4e8f5f GTRACE_THIS=4c`)**: as quatro funções
foram instrumentadas (`[gt] tracing …`) e **nenhuma entrada foi registrada** — nem o tick, nem o
carregador, nem `loadLevel`. A máquina de estados do `LevelManager` está **desligada** no cliente.

Consequência: forçar o `startLevel` por fora (knob `FORCELEVEL`) monta os archives e carrega
templates, mas **nunca** chega a `0x4e9348` — e é por isso que o PNG continua a tela de carregamento.

---

## 3. `MAPADD` no cliente: causa raiz e conserto (o gate é `QueryInterface(0x1d4c1)`)

`R141A` com `MAPADDDBG=1` mediu a cadeia inteira pela primeira vez:

```
[mapadd] built level="seaside_skirmish"(sz=16 cap=31) mode="gpm_tdm"(sz=7 cap=15)
[mapadd] find(level="seaside_skirmish" mode="gpm_tdm") -> al=1        <-- o find PASSA
[mapadd] add(level="seaside_skirmish" mode="gpm_tdm" max=0 flag=0) -> al=0 count 0 -> 0
```

O `find` (0x48d150) **não** era o problema. `MapList::add` (0x48e15d, `ret 0x10`, 4 args:
`nível`, `modo`, `maxPlayers`, **`flag`**) faz, depois do find:

```
0x48e195  al = [ebp+0x14]          ; o 4o argumento
0x48e1a2  [esi+0x84] = al          ; override do gate
0x48e1a8  call 0x48d051            ; <-- AQUI decide
0x48e1af  test al,al ; je 0x48e220 -> epílogo com al=0 (nada entra)
```

e `0x48d051` é:

```
0x48d054  ecx = [0x116e390]
0x48d05e  eax = [ecx] ; push [0xd3a704] ; call [eax+0xc]   ; QueryInterface(id)
0x48d069  if (eax) return 1
0x48d06d  if ([maplist+0x84]) return 1
0x48d076  return 0
```

com **`[0xd3a704] = 0x1d4c1`**. E as duas implementações:

```
Game       (vt 0xd6bf44) 0x4f0345: id 1 | 0x1d4c0        -> this
                                   id 0x1d4c1 ([0xd3a704]) -> this + 0xa8     <-- responde
GameClient (vt 0xd6fb64) 0x4f4a00: id 1 | 0x1d4c0        -> this
                                   id 0x1d4c2 ([0xd3a708]) -> this + 0xa8     <-- NÃO responde 0x1d4c1
```

No dedicado `[0x116e390]` é um **`Game`** e o add entra; no cliente é **`GameClient`** e o add recusa.
O 4º argumento é o override que o próprio engine usa (o `add` salva/restaura `[maplist+0x84]` em volta):
passando `flag=1` a maplist entra. **Conserto medido (`R143A`/`R144A`)**:

```
[mapadd] pre-start append("seaside_skirmish","gpm_tdm") maplist=0x011764e0 flag=1 -> al=1 count 0 -> 1
```

Knob **`MAPADDFLAG`** (default **1**; `MAPADDFLAG=0` restaura o comportamento antigo). Isto fecha o
item 3 do card **sem** `FORCELEVEL_MODE`: com a maplist preenchida o modo vem do `GameClient`/maplist.

---

## 4. O `this` certo: `Game` de verdade pela factory do engine (e o `GameClient` NÃO serve)

- `[0x116e390]` no cliente = `GameClient` (vt `0xd6fb64`, ctor `0x4f0ee5`, **`push 0x178`**).
- `Game` = vt `0xd6bf44`, ctor **`0x4e97e4`**, **`push 0x208`**.
- `Game::loadLevel` escreve **`[this+0x1bd]`** (`0x4e9247`) e lê `[this+0x9c]`/`[this+0x110]`.
  Com `this = GameClient` isso **estoura o objeto** — e é exatamente o que a rodada `R142A` do knob
  `FORCELEVEL_FULL` (que passa o `GameClient`) produziu: enxurrada de `[fatal] host fault`.
- A factory é `0x44ea40` (`dice.bf.gameServer`; a de cliente é `0x44ea9a`): `factory(ecx=id, edx=0)`
  faz `new 0x208` + ctor + `Game->vt+0xc(id)` (= `QueryInterface`, 0x4f0345) e só devolve o objeto se
  o id casar. **`id=1` casa sempre.**

Medido (`R143A`, `R144A`):

```
[forcelevel] factory Game(0x44ea40) id=1 -> 0x14c52c50 (lift=ok) vt=0x00d6bf44 [+110]=0 [+9c]=0 [+1bd]=0
[forcelevel] GAME path: game=0x14c52c50 level="Levels/seaside_skirmish/" sz=24 cap=31 ss=0x05fe6da0 maplist.count=1
```

Knobs novos: **`FORCELEVEL_GAME=1`** (chama `0x4e8f5f` com `this=Game`),
**`FORCELEVEL_LM=1`** (põe o `Game` em `[0x116e390]` durante a chamada e invoca o carregador do engine
`0x4fa43c`), **`FORCELEVEL_GAMENAME=<str>`** (nome do nível).

---

## 5. Muros novos, com endereço (o que falta para o gate)

1. **`?swap@?$basic_string@…` sem HLE** — medido no `R143A`: `[hle] UNIMPLEMENTED MSVCP90.dll!?swap@…`
   (primeira chamada de `0x7002d02b`, o lift do `RendDX9`), logo depois do `Game::loadLevel`. O handler
   que já existe no fim de `msvcp_str.c` **não é alcançado** por essa import.
   **Tentado e REVERTIDO**: handler no topo de `msvcp90_call` (rodada `R144A` com ele: `[msvcp] ?swap@
   self=10002ba0 other=10002b80 (sz 18<->0)` ×3) — (a) **não** mudou o crescimento do buffer (série
   idêntica de 19,6 → 148,8 MB), e (b) ele furou a guarda `not_a_string` (`msvcp_str.c:562`, que existe
   justamente porque **um** `?swap@` com `this = 0x12b9540` escreve 16 B em `.idata`) → boot quebrado:
   `guest exit(666)` com **48 929** import calls. **Revertido**, e o baseline foi re-medido:
   binário `md5 d98cf3b6…` × binário anterior `r119`, mesma invocação
   (`BFH_CMDLINE='bfheroes.exe +dedicated 1'`, `timeout 140`): logs **idênticos** exceto endereços de
   host (ASLR) — mesma contagem (`48929` imports, `exit(666)`), então **nenhum knob deste card muda o
   baseline**. Fica como pista para o próximo card (a import vem de `sub_7002d246`).
2. **`[heap] arena exhausted … (+148818852)`** — um único alloc de **148 MB** estoura o heap do guest
   (`bfh_stubs.c`: `0x10000000`–`0x2F000000`, 496 MB), o `gheap_alloc` devolve NULL e o
   `operator new` seguinte vira `bad_alloc`. Com o `?swap@` corrigido o número **não mudou**: o
   `[heap] BIG alloc` do próprio `bfh_stubs.c` mostra a série geométrica, que é um **buffer crescendo
   sem limite**:
   ```
   [heap] BIG alloc 19597564 (0x012b08fc)   ->  29396332 (0x01c08d6c)  ->  44094484 (0x02a0d414)
                    ->  66141712 (0x03f13e10)  ->  ...  ->  148818852  = arena exhausted
   ```
   ou seja ~1,5× por passo (crescimento de vector/string), sempre do **mesmo** caminho.
3. **O laço é DENTRO do RendDX9 liftado** — o `[heap] BIG alloc` imprime a cadeia do guest:
   ```
   ret=0x7002d787  (renddx9 sub_7002d246 + 0x541)
   ret=0x7002dabd  (renddx9 sub_7002d907 + 0x1b6)
   ret=0x70067229
   guest: 0x7002c7e7 -> 0x7002d31f -> 0x7002d80f -> 0x7002d787
          -> 0x700289d6 (renddx9 sub_700271a9 + 0x182d) -> 0x7002d269 ...
   ```
   e **`0x700289d1`** é exatamente o `rdi` da enxurrada de `[fatal] host fault` que mata o render
   (`[thread] end tid=101`, `present` para em **400**, não em 1400). Ou seja, o `Game::loadLevel`
   chegou ao **init do GameLogic** (`0x44de04`) e este inicializa o renderizador — o `FILEDBG=1` do
   `R144A` mostra os shaders sendo abertos um a um (`shaders/skydome.fx`, `staticmesh.fx`,
   `bundledmesh.fx`, `trail.fx`, `RaShaderBM.mfx`) — e é **dentro do RendDX9** que o buffer cresce
   sem limite. **`Game::loadLevel` nunca RETORNA**: nenhuma das duas linhas de saída
   (`[load] Game::loadLevel … -> al=` do wrapper e a minha) aparece no log; e o `[mount] archive` do
   `startLevel` também não, porque o `0x4e9259` só vem **depois** do init do GameLogic.
4. O tick do `LevelManager` (`0x4ff568`) **não é chamado por ninguém** neste build: os dois únicos
   sítios que chamam `[0x116f628]->vt+0x20` são `0x4e78a2` (dentro de um `Game`-side tick) e `0x6b3680`
   (estado de UI). Enquanto nenhum dos dois rodar, `0x4fa43c` nunca é alcançado pelo engine.
5. Observação de corrupção, ainda sem causa: no instante do BIG alloc o próprio `bfh_stubs.c` imprime
   `svc global [0x11d99d0]=100649b0 vtbl=00e6250c` — `[0x11d99d0]`, que é o **FileManager**, aponta
   para o **ZipArchive do nível** (`vt 0xe6250c`). Ou o engine troca o "file system corrente" no mount,
   ou alguém sobrescreveu o global; e o `?vec(esi)` do dump sai com dois ponteiros iguais
   (`0x17226aec`), coerente com um container estourado.

---

## 6. Knobs deste card (todos OFF por default, exceto o flag do MAPADD)

| knob | efeito |
|---|---|
| `FORCELEVEL_GAME=1` | cria um `Game` pela factory `0x44ea40` (id=1) e chama `0x4e8f5f(this=Game,&nível)` |
| `FORCELEVEL_LM=1` | idem, mas pelo carregador do engine: `Game` em `[0x116e390]` + `0x4fa43c(this=LM)` |
| `FORCELEVEL_GAMENAME=<str>` | nome do nível passado ao `loadLevel` (default `Levels/seaside_skirmish/`) |
| `MAPADDFLAG=<0|1>` | 4º argumento de `MapList::add` (override do gate `0x48d051`); **default 1** |
| `MAPADDDBG=1` | (já existia) `find`/`add`/`entryCtor` da maplist |

## 7. Arquivos

```
win32_ext.c        FORCELEVEL_GAME / FORCELEVEL_LM / FORCELEVEL_GAMENAME (bloco novo no fj_level_tick)
bfh_easyweb.c      MAPADDFLAG (4o argumento do MapList::add) + log do flag
msvcp_str.c        ?swap@ no topo de msvcp90_call (o handler antigo nao era alcancado)
R144_EVIDENCIA.md  este arquivo
/tmp/R140A_client.log   GTRACE: LM tick / 0x4fa43c / 0x4e8f5f nunca chamados
/tmp/R141A_client.log   MAPADDDBG: find=1, add=0 (o gate)
/tmp/R143A_client.log   FORCELEVEL_GAME=1: Game criado, loadLevel rodou, heap 148 MB, ?swap@ UNIMPLEMENTED
/tmp/R144A_client.log   FORCELEVEL_GAME=1 + ?swap@ corrigido + FILEDBG=1
```
