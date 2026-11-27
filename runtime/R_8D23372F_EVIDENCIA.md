# R_8D23372F — card t_8d23372f: a "recursão" da cauda REFUTADA, arena de heap estourada, possess movido para depois do nível

Binário de partida **`/tmp/bfh-chain6` md5 `2fbaf13ec9b2a6362cf2dc64e253368f`** (o do card).
Binários MEDIDOS nesta rodada: `chain7` **`335f72c950ba4ae59d8db7df655be471`** (wrappers de símbolo
`scope`), `chain8` **`488ed43bc43cbf4b89d8d5b611d0a7f1`** (+`SKIPINC`, +`LEVELDONE`), `chain9`
**`64337a856a1c5e6b8c0f24fdd82b73c1`** (+hook do assert `0x485053`), `chain10`
**`e76f4153dfd81e860d1232c78ad11ec3`** (+segunda arena de heap `0x40000000..0x6D000000`), `chain11`
**`eefc914cc9b3ba54079072011592b30e`** (+camera probe no LEVELDONE).
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (conferido DEPOIS das rodadas,
INTACTO). `0x86012c` **não** foi patchado. Todas as rodadas por `PCO_gate.sh` (1 writer,
`flock /tmp/bfh_run.lock`, `NETOPIMPL_TXN=9`, `MAPA=4 MAPB=4`, `CGLSRV=1`, `CENSUS=1`,
`mkdir -p` do GLDUMPDIR, md5 por frame, host faults contados).

Rodadas: **R8927A/B** (`chain7`), **R8927C** (`chain8`), **R8927D** (`chain9`), **R8927E**
(`chain10`, morta pelo timeout do shell às 420 s — sem epílogo), **R8927F** (`chain11`, completa).
EXTRA base de todas: `FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish
FORCELEVEL_MODE=gpm_tdm PYINIT=1 PCOWIDE=1` (+`SKIPINC=AnimationSystem` a partir de R8927C,
`LEVELDONE=1 POSSESS=1` a partir de R8927C, `NOASSERT=1` a partir de R8927D,
`PCOWIDE_LO=0x40000000 PCOWIDE_HI=0x6D000000` a partir de R8927E).

---

## 0. Resultado em uma linha

**Gate (a) NÃO** (`xform V=P=W=0`, `draws=11`, PNG `1cfe5fed…`), mas as três tarefas do card foram
fechadas — duas por MEDIÇÃO que REFUTA a premissa:

1. **A "recursão" da cauda NÃO existe.** `0x839d22` foi medido pelo símbolo renomeado (o
   `dispatch_patch` não intercepta chamada direta): profundidade fica em **1–2**, `spdelta` CONSTANTE
   em `0x2a90` do começo ao fim da rodada, `ecx=0` na maioria das chamadas. `0x80904d` é chamado
   ~3 700× em `depth=1..5`, também sem crescimento. O que estoura não é pilha: é (a) um
   **comprimento de linha corrompido** no leitor de `loadScript` e (b) o **heap bump arena
   esgotado em 495 MB**.
2. **O possess foi movido para DEPOIS do nível e EXECUTOU** (`LEVELDONE` no retorno de
   `Game::loadLevel 0x4e8f5f`): `createPlayer 0x4f5493 → 0x40aaccf0 (hfe::Player)`,
   `setLocalPlayer OK`, possess `0x699253` → `eax=player`.
3. **O argumento `world` do `createPlayer` é IGNORADO** — refutação por disasm: em `0x4f5493`,
   `[ebp+8]` nunca é lido (só `[ebp+0xc]`=nome e `[ebp+0x10]`=team). O valor lixo `0x0000c3ea` não
   tem efeito nenhum.

**Próximo endereço exato** (o muro agora): `0x46667d` (Game::vt[0xc4], criador da câmera do jogador)
chama `CameraManager->vt[0x38] = 0x508e36( [Player+0x140], [Player+0x164] )` e falha porque
**`[Player+0x140]=0` e `[Player+0x164]=0xffffffff`** (getters `0x6c491a` e `0x6c49ff`) — o jogador não
tem objeto de controle/PCO (spawn do servidor). A `CameraManager` **existe** agora:
`[0x116f62c]=0x1cc14a50 vt=0xd73b3c`.

---

## 1. Medir a "recursão" de verdade (tarefa 1) — REFUTADA

`build_f3d.sh` ganhou o par de `objcopy --redefine-sym` que o card mandou usar:

```
shard_0060.o: sub_0080904d -> sub_0080904d_lifted
shard_0059.o: sub_00839d22 -> sub_00839d22_lifted
```

e `pool_local_probe.c` passou a definir `sub_0080904d` / `sub_00839d22` (knob **`SCOPEWRAP=1|2`**,
default **OFF**), logando `spdelta` (distância do SP mais raso já visto — recursão real cresce
monotonicamente), `this`, retorno, args, `[console+0x8b8]`/`[console+0x2f0]` e `g_bfh_lastline`.

Medido em R8927A (linhas completas em `/tmp/R8927A_client.log`):

```
[scope] 0x80904d spdelta=0x0     calls=1/0  this=0x011dbd10 ret=0x0080ca30 depth=1 arr=0x10013bc0 | ultima: "inGameEventManager.setSound AUTO_RULES_headshot"
[scope] 0x80904d spdelta=0x26390 calls=1565/0 ...  depth=1 ...                                   | ultima: "backend.setAutoLoginTimeout .45000"
[scope] 0x80904d spdelta=0x11980 calls=3688/0 ...  depth=5 ...                                   | ultima: "GeometryTemplate.compressVertexData 0"
[scope] 0x839d22 spdelta=0x2a90 calls=3763/1 this=0x00000000 ret=0x0080c6ff                     | ultima: "animationSystem.createTrigger Trigger completeTree"
[scope] 0x839d22 spdelta=0x2a90 calls=3763/2 this=0x00000000 ret=0x0080ca69                     | ultima: idem
```

`0x839d22` alterna `ret=0x0080c6ff` / `0x0080ca69` (os dois call sites dentro de `0x80c2c1 =
Console::loadScript`) e **nunca passa de 2 níveis**; `spdelta` **não** cresce (0x2a90 fixo).
Conclusão medida: **não há recursão nem estouro de pilha nesta cauda**. A hipótese do card
(`0x839d22` em laço) está refutada.

## 2. O que estoura de verdade (medido, dois muros distintos)

### 2.1 `loadScript`: comprimento de linha corrompido → alocação de 270 MB

R8927B (`chain7`, `LINEDBG=1 LINEDBG_MAX=400000 SCRIPTDBG=1 SCOPEWRAP=2`), última linha do console
`#200626 "animationTrigger.addBundle flag_idle"` (fim de `Objects/Common/flags/AnimationSystem.inc`),
depois dela o **include RETORNA** (`[script] EXIT ... Flags\AnimationSystem.inc`) e o console segue
mais 6 includes; a morte vem depois, em `british_male_soldier\Animations\Knife_Mod\AnimationSystem3p.inc`:

```
[heap] BIG alloc 270959218 (0x10268272) requested (ebp chain):
    guest stack trace (esp=0x05fedd08):
      [ 0] return 0x0080c561   (sub_0080c4fd + 0x64)   <- logo APOS `call 0x4032af` (operator new)
      [ 1] return 0x004f3f5a   [ 2] return 0x0080ff9b   [ 3] return 0x004f3aaa ...
```

Disasm do local: `0x80c549 call 0x81f01d` devolve `edi`; `0x80c558 lea eax,[edi+2]; 0x80c55c
call 0x4032af` = **operator new(edi+2)**. `edi = 0x10268270` (270 MB) = comprimento do TOKEN lido
pelo stream do console, corrompido. Não há checagem de sanidade nesse caminho.

`SCRIPTDBG` mostrou ainda que os includes **não aninham** (`depth=0` sempre) — o que reforça: é um
comprimento lido de um estado já corrompido, não profundidade de include.

### 2.2 Heap bump arena esgotada (R8927D)

```
[heap] arena exhausted at 0x2eff18b0 (+65544): returning NULL
```

O `gheap_alloc` de `bfh_stubs.c` (que serve `malloc/calloc/realloc/_malloc_crt/bf_malloc`) é bump
**sem free**, arena `0x10000000..0x2F000000` (495 MB). O carregamento do nível consome a arena
INTEIRA e o cliente passa a receber NULL (bad_alloc / crash `rc=139`).

**Fix medido (`chain10`)**: quando a 1ª arena acaba, o ponteiro continua em
`BFH_HEAP2_BASE 0x40000000 .. BFH_HEAP2_END 0x6D000000` (livre nesta config: `COM_BASE=0x30000000`,
`GBUF_BASE=0x38000000`, arena de strings `0x6E000000`, módulos `0x70000000+`), uma vez, com log:

```
[heap] arena 0x10000000..0x2F000000 esgotada em ...; continuando em 0x40000000..0x6d000000
```

Com isso o nível **termina de carregar** e `Game::loadLevel` RETORNA (R8927E/F) — antes era
impossível passar desse ponto.

### 2.3 (bônus) `SKIPINC` e o assert de Physics

Knob **`SKIPINC=<substr>`** (default OFF) faz `loadScript 0x80c2c1` devolver como "arquivo
inexistente" (`eax=0`, epílogo real `ret 0x28` em `0x80c4e1`) sem executar o script. Em R8927C
pulou **86** `*.inc` de animação — e o cliente foi de "já morreu dentro do leitor de linha" para
**"Debug assertion failed! Module: Physics / CollisionMeshTemplate.cpp Line: 345"** (build DEBUG:
MessageBox + `exit(42)`). O handler foi medido e ganhou hook:
**`0x485053` = handler do assert** (renomeado em `shard_0001.o`, knob **`NOASSERT=1`**, default OFF,
que loga `[assert] ret=... texto="..."` e emula `ret 4` sem messagebox/exit).
Observação honesta: o assert **não reapareceu** nas rodadas seguintes (é dependente de caminho).

## 3. Possess DEPOIS do nível (tarefa 2) — EXECUTADO

Novo ponto de disparo: `win32_ext.c`, caminho `FORCELEVEL_GAME`, no instante em que
`DISPATCH_CALL(c, 0x004e8f5f)` (Game::loadLevel) retorna → `lp_level_done(c)` (knob
**`LEVELDONE=1`**, default OFF). Ordem: `createPlayer → setLocalPlayer → possess real
(QI 0x1d4c2 → vt[0x20] → 0x699253)`.

Medido (R8927F, `/tmp/R8927F_client.log`):

```
[fp] LEVELDONE: loadLevel retornou. Game[0x116e390]=0x1c38d030 PM[0x11fd0b4]=0x100a7990
     LevelMgr[0x116f628]=0x1c38f470 [pm+0x6c]=0x00000000 world[0xe995a8]=0x0000c3ea
[fp] createPlayer(0x4f5493, world=0x0000c3ea, name="POCHero", team=0) -> player=0x40aaccf0
     vt=0x00df363c (hfe::Player!) | HEAPSCAN hfe::Player before=1 cam before=0
[fp] setLocalPlayer(0x4f5290, 0x40aaccf0) -> eax=0x40aaccf0 | [pm+0x6c]=0x40aaccf0 (== player, OK!)
[ps]   possess(0x00699253)(this=0x1c4d5e30, player=0x40aaccf0) -> eax=0x40aaccf0
```

Sem `rc=139` imediato (R8927F termina em `rc=124`, cliente VIVO até o timeout). O possess,
portanto, deixou de ser intrusivo como era na 17ª criação da fábrica.

## 4. O `world` do `createPlayer` (tarefa 3) — refutado por disasm

`0x4f5493` (disasm completo lido):

```
0x4f54a1  cmp [ebp+0x10],0 ; jl ...        ; arg2 = team
0x4f54c9  push [ebp+0xc] ; lea ecx,[esi+0x3c] ; call 0x4f7219   ; arg1 = nome (std::string*)
0x4f54e6  push 0x9a8 ; call 0x40329c (operator new)
0x4f5501  push [ebp+0x10] ; call 0x6bfa5d                        ; ctor(team)
0x4f5517  push [ebp+0xc] ; player->vt[0x1c](nome)
0x4f5523  player ; PM->vt[0x10](player)
```

`[ebp+8]` (o `world`) **é lido em NENHUM ponto**. O `world=0x0000c3ea` não é o problema e o card
não precisa do "world correto": o parâmetro é ignorado por esta função.

## 5. Por que ainda não há frame — o próximo endereço exato

Com nível carregado + jogador possuído, `chain11` (R8927F) mediu os dois caminhos de câmera:

```
[cm] CameraManager[0x116f62c]=0x1cc14a50 vt=0x00d73b3c vt[0x38]=0x00508e36 | localPlayer=0x40aaccf0
[cm] Player.vt[0x60](0x6c491a)  #1 this=0x40aaccf0 a1=0 ret=0x004666a4  -> eax=0x00000000     <- +0x140 = 0
[cm] Player.vt[0x108](0x6c49ff) #1 this=0x40aaccf0 a1=0 a2=0 ret=0x004666b3 -> eax=0xffffffff <- +0x164 = -1
[cm] creator 0x46667d(this=0, arg1=0) -> eax=0x00000000
[ct] factory 0x74e45f(this=0, arg=0) -> 0x40aaf7c0 vt=0x00e1eb3c      <- Camera REAL criada do template
[cm] Player.vt[0x108](0x6c49ff) #2..#6 ... ret=0x004995c5 -> eax=0xffffffff   (por frame)
```

Corpo de `0x46667d` (lido):

```
ecx = PlayerManager[0x11fd0b4]; esi = PM->vt[0x30]()         ; jogador local
if (!esi) return;                                             ; ok (existe)
eax = [0x116f62c]; if (!eax) return;                          ; ok (CameraManager existe)
edi = [CameraManager]                                          ; vtable
eax = player->vt[0x60](0)      ; 0x6c491a = getter [player+0x140]  -> 0
push eax; push [esp+0x14]
eax = player->vt[0x108](...)   ; 0x6c49ff = getter [player+0x164]  -> 0xffffffff
CameraManager->vt[0x38](eax, arg1)   ; 0x508e36 -> chave invalida -> al=0
```

`0x508e36` faz `0x507bbc(arg1)` + `0x507908(arg2)` antes de qualquer coisa e devolve `al=0` com
`arg2=0xffffffff` — ou seja, **o id do objeto de controle do jogador (`Player+0x164`) não existe**
porque o spawn do jogador/PCO é do SERVIDOR e o `R100_server.py` não envia spawn.

**Próximo card, endereços:**
1. `Player+0x164` (getter `0x6c49ff`, setter a localizar) precisa de um id válido — é o spawn do
   jogador/PCO vindo do netcode (`CreatePlayerEvent` + spawn no ControlPoint), ou o PCO real
   criando-se com `PlayerControlObject` e escrevendo esse id.
2. `CameraManager->vt[0x38] = 0x508e36` com `(arg1, id)` válidos é quem registra a câmera;
   `0x46667d` (Game::vt[0xc4]) é o chamador de engine que faz isso.
3. `CameraTemplate::vt[0x50] = 0x74e45f` **cria uma Camera de verdade** (`0x40aaf7c0`,
   `vt=0xe1eb3c`) — falta só o registro/ativação; hoje ela nasce órfã.

## 6. Gate

```
[census] present 1040: draws=11 shader=0 ff=11 ui=10 lines=0 rt=0 tris=332 | xform V=0 P=0 W=0
PNG: 1cfe5fedfdc973ec464a528e0207898d  (frame_0900.png)  -> lista de exclusão
rc: 124 (cliente vivo até o timeout) na rodada canônica; 139 no R8927D (antes do fix de heap)
```

**Gate (a) NÃO fechado.** Gate alternativo do card ("ou o próximo endereço exato") **SIM**, com os
endereços da §5.

## 7. Ressalvas honestas

1. `SCOPEWRAP`, `SKIPINC`, `NOASSERT`, `LEVELDONE`, `FPCAM`, `FPCTOR` são todos knobs de env,
   **default OFF**; sem env o binário se comporta como o `chain6`.
2. A segunda arena (`0x40000000..0x6D000000`) é um paliativo MEDIDO: o bump allocator continua sem
   `free`, então duas cargas de nível na mesma sessão ainda estouram (2× 495 MB + 720 MB). O fix
   definitivo é ligar `heap.c` (TLSF real) ao caminho de `malloc` do guest — fora do escopo deste card.
3. `R8927E` não tem epílogo (o shell do worker matou o `PCO_gate.sh` aos 420 s); os números
   canônicos desta evidência são de `R8927F`, que rodou com o mesmo binário+knobs e terminou.
4. O assert de `CollisionMeshTemplate.cpp:345` apareceu em UMA rodada (R8927C) e não reapareceu;
   `NOASSERT` está pronto mas não foi exercitado em produção nesta série.
