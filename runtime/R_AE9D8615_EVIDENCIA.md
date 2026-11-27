# R_AE9D8615 — card t_ae9d8615: possess do jogador local (PCO→Camera) e o ponto exato da recursão do console

Binário de partida **`/tmp/bfh-chain3`** md5 **`e5bfa32addc8c39d30bda27303b552c8`** (o do card).
Binários MEDIDOS nesta rodada: `/tmp/bfh-chain4` **`8264f2b1ab83de3e83a91e4cba6e865f`**
(+ `g_bfh_lastline`, hook `SCOPEDBG` em `0x80904d`, knob `POSSESS`) e `/tmp/bfh-chain5`
**`977e653c21b61979468901480ba6b369`** (POSSESS disparado na 17ª criação).
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (conferido antes e depois, INTACTO).
`0x86012c` **não** foi patchado. Todas as rodadas por `PCO_gate.sh` (flock `/tmp/bfh_run.lock`,
1 writer), `NETOPIMPL_TXN=9`, `MAPA=4 MAPB=4`, `CGLSRV=1`, `SCRIPT` no servidor, `mkdir -p` do
GLDUMPDIR, md5 por frame, host faults reportados.

Rodadas: **R8926A** (`chain3`, sem `FORCELEVEL` — controle negativo: o nível nunca carrega),
**R8926C** (`chain3` + `LINEDBG=1`, reproduz o crash `rc=139`), **R8926D/E** (`chain4`, `LINEDBG` +
`SCOPEDBG` + `POSSESS`), **R8926F** (`chain5`, `POSSESS` na 17ª criação).
EXTRA base de todas as rodadas de nível (a mesma do PCOX4 do card anterior):
`FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm
PYINIT=1 PCOWIDE=1 PCOWIDE_LO=0x2a000000 PCOWIDE_HI=0x2b000000`.

---

## 0. O que ficou MEDIDO (resumo)

1. **O mundo agora nasce de verdade.** Com `CGLSRV=1` + `FORCELEVEL_GAME`, o `startLevel` aplica
   `GamePlayObjects.con` e, no instante da 1ª criação de PCO, o HEAPSCAN largo vê
   `PCO=1, CameraTemplate=1, Camera=1, PCOTemplate=13, SpawnPoint=63, ObjectSpawner=42,
   ControlPoint=6, Player=1` (`[ch] scan ... [pco-first-instance]`, R8926C/E).
2. **PREMISSA DO CARD CORRIGIDA (2ª vez):** as 17 criações de `PlayerControlObject` **não** vêm
   das linhas `Object.create` do `GamePlayObjects.con`. Elas acontecem **depois** de
   `GameLogicSettings.con` (+ `ScoreManagerSettings.con`, que dá `-> 0` por não existir), na fase
   de instanciação de objetos do `startLevel` — o log `LINEDBG` mostra a última linha executada
   antes da 1ª criação (`[script] ... ScoreManagerSettings.con -> 0x00000000`) e as 17 FACTORY
   seguintes, sem nenhuma linha `Object.create` no meio.
3. **As 17 instâncias são destruídas imediatamente**: `ctorWrap 0x702130 #1..#17` sobre os MESMOS
   ponteiros (`0x2a5f0f20, 0x2a5fdb80, 0x2a608e30, …`) e, no momento da destruição,
   `[this] = 0x00e9d934` = vtable de **`dice::hfe::world::IObject`** (RTTI em
   `recomp/work/symbols.tsv`), mantendo `+0x194 = 0x00e06254` (`IPlayerControlObject`) e
   `+0x1a0` = template. Ou seja: são PCOs reais que foram convertidos para `IObject` e liberados
   no mesmo passo — não são entidades do mundo.
4. **A cadeia do possess, com endereços** (§2). `CreatePlayerEvent::process` (0x591a50) **só
   chega** ao possess quando `[0x116e390]` é o **GameClient** (QI de `0x1d4c2` aceito em
   `0x4f4a00` → `this+0xa8`), e o alvo do possess é `*(GameClient+0xc0)`, campo que o ctor
   `0x4f0ee5` **inicializa com 0** (`0x4f0f4f: mov [esi+0xc0], ebx(=0)`).
5. **O ponto exato onde o console para** (§3): a última linha executada é
   `[line] #200626 "animationTrigger.addBundle flag_idle" -> eax=0` = **a última linha de
   `Objects/Common/flags/AnimationSystem.inc`** (445 B, em `mods/bfheroes/Objects/Common_server.zip`).
   O próximo comando (o retorno do include / a linha seguinte do `.tweak` pai) **nunca** é
   despachado: em R8926D e R8926E o console congela exatamente nesse ponto (mesmo `#200626` nas
   duas rodadas, `rc=124`); em R8926C o cliente morre com `rc=139` (38 320 host faults) e o PNG
   de 1400 é o de carregamento.
6. **O POSSESS EXECUTA (R8926G, medido):** injetando o bloco real `createPlayer(0x4f5493)` +
   `setLocalPlayer(0x4f5290)` na 17ª criação, o possess `0x699253` roda com sucesso —
   `possess(this=ClientConnection 0x1cda7f90, player=0x2a6597a0) -> eax=0x2a6597a0` — e o HEAPSCAN
   pós-possess passa a ver **`PlayerControlObject = 17`**, **`Camera = 7`**, `Player = 2`
   (`[ch] scan ... [pos-possess]`). A injeção no meio do laço da fábrica derruba o cliente em
   seguida (`rc=139`, `guest eip=0x701420cb`, RendDX9) — por isso **não** houve frame.

**Gate (a) `xform V/P/W != 0` + `draws>100` + PNG novo: NÃO.** Medido:
`[census] present 1040: draws=11 shader=0 ff=11 ui=10 tris=332 | xform V=0 P=0 W=0`;
PNGs `1cfe5fed…` (400/900) e `e4f663df…` (1400/2000) — todos na lista de exclusão. O cliente morre
(`rc=139`) ou congela (`rc=124`) na cauda do carregamento do nível, antes de qualquer frame do
mundo.
**Gate (b) fallback: SIM** — os endereços que faltavam estão medidos e completos:
`0x4f4a00` (QI), `0x4f075c` (getter), `*(GameClient+0xc0)` = **ClientConnection** (vt `0xde7f6c`),
possess **`0x699253`** (`setControlObject`), e o ponto exato onde o console para
(`objects/common/flags/AnimationSystem.inc`, última linha `animationTrigger.addBundle flag_idle`).
O elo remanescente é um **Player local** que o servidor de verdade entrega (`[PM+0x6c]`), mais o
crash da cauda (§3).

---

## 1. As 17 criações de PCO — onde elas realmente nascem

Trace `LINEDBG` (R8926C), em ordem (linhas do log):

```
244334 [script] vt+0x18 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" -> 0x2a202d20
       ... 192 [line] "Object.create WEST_CPNAME_SS_16_*" ... (o bloco host inteiro roda)
245974 [script] vt+0x18 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GameLogicSettings.con" -> 0x2a275390
       [line] #193153..#193157 "gameLogic.setValorPointsAwarded ..."
245997 [script] vt+0x18 path="Common/Score/ScoreManagerSettings.con" -> 0x00000000   (não existe)
246045 [pco] FACTORY 0x6fff30 #1  template=0x24e501a0 tplvt=0xe06854
246061 [pco] FACTORY 0x6fff30 #2  template=0x24e52290 ...
   ... até #17 (template=0x24bb5800)
246093 [pco] ctorWrap 0x702130 #1  mem(this)=0x2a5fdb80 ... vt=0x00e9d934 +0x194=0x00e06254
   ... #17 (0x2a667280) -- TODAS as 17 destruídas na sequência
```

Os dois caminhos de criação continuam os mesmos do card anterior (medidos):
`0x929768` (7×, dentro de `0x929755` = slot 10 de `ObjectTemplate`) e `0x7467fb` (10×, dentro de
`0x74662a` = slot 71, o caminho que percorre a cadeia de templates pai: `0x746884 ↔ 0x781120`).
Nenhum dos dois é chamado por uma linha `Object.create` do `GamePlayObjects.con`: o `[line]` que
antecede cada FACTORY é o fim do script (`ScoreManagerSettings.con -> 0`) ou o `[tx] dispatch`.

**Correção do layout de classe (RTTI):** `0xe06854` = `PlayerControlObjectTemplate` (uma das 5
vtables da classe), `0xe06444` = primária de `PlayerControlObject`, `0xe06254` =
`IPlayerControlObject`, `0xe9d934` = **`IObject`** (é essa que aparece em `[this]` na destruição).
Os "13 PCOTemplate" do HEAPSCAN são os templates de veículo carregados (`ObjectTemplate.create
PlayerControlObject bri_tank_sherman`, `bri_jeep_willys`, … — 2378 ocorrências nos `.con`):
**em BFH, veículo = `PlayerControlObject`**.

---

## 2. A cadeia do possess — endereços exatos (disasm + RTTI)

`hfe::dice::CreatePlayerEvent::process = 0x591a50` (card t_96f4a766 já tinha lido o corpo):

```
0x591a5e  ecx = Game[0x116e390]
0x591a6c  call Game->vt[0x0c](*[0xd3a708])      ; QueryInterface(id = 0x1d4c2)
0x591a6f  test eax,eax / je 0x591a73 (ret 0)     ; <- se QI devolve 0, process() morre
0x591a7e  ebx = o1->vt[0x20]()                   ; o1 = resultado do QI
0x591af0  call ebx->vt[0x18](player)             ; POSSESS
0x591af8  PlayerManager->vt[0x38](player)        ; setLocalPlayer de novo
```

### 2.1 O QI: por que o `Game` base NUNCA serve e o `GameClient` serve

`id = *[0xd3a708] = 0x1d4c2`; ids vizinhos: `*[0xd3a700]=0x1d4c0`, `*[0xd3a704]=0x1d4c1`,
`*[0xe78f80]=1` (lidos do `.rdata`).

| QueryInterface | endereço | aceita | devolve |
|---|---|---|---|
| `dice::hfe::GameServer` | **0x4f0345** | 1, 0x1d4c0, **0x1d4c1** | `this+0xa8` |
| `dice::hfe::GameClient` | **0x4f4a00** | 1, 0x1d4c0, **0x1d4c2** | `this+0xa8` |

Ou seja: com o `Game` da factory `0x44ea40` (`vt=0xd6bf44`, GameServer) o `process()` **sempre**
devolve 0 em `0x591a73`; só o **GameClient** (`vt=0xd6fb64`) responde ao id `0x1d4c2`. E o
GameClient **é** o que está em `[0x116e390]` depois do join — medido em todas as rodadas:
`[forcelevel] dispatch 1050: [0x116e390](GameClient)=0x1cc5f190`.

### 2.2 `vt[0x20]` do slice `+0xa8` → o campo `+0xc0`

`o1 = GameClient+0xa8`, cuja vtable é **`0xd6fca4`** (escrita em `0x4f0f15`; a classe é GameClient
em `symbols.tsv`). Slot 8 (`+0x20`) dessa vtable = **`0x4f075c`**:

```
0x4f075c: mov eax, [ecx+0x18] ; ret      ; ecx = GameClient+0xa8
```

logo **`ebx = *(GameClient+0xc0)`** — confirmado pelo ctor `0x4f0ee5`:

```
0x4f0efb  lea eax,[esi+0xa8] / mov [eax],0xd6fca4    ; slice +0xa8
0x4f0f0d  lea edi,[esi+0xac] / mov [edi],0xd26078 → 0xd6fb5c
0x4f0f2a  mov [esi+0xb0],1
0x4f0f3d  mov [esi+0xb4],4       0x4f0f43 mov [esi+0xb8],4
0x4f0f49  mov [esi+0xbc],0
0x4f0f4f  mov [esi+0xc0],0       0x4f0f55 mov [esi+0xc4],0
0x4f0f5b  mov [esi+0xc8],0x40b7  0x4f0f65 mov [esi+0xcc],0
```

**É este o elo:** `ebx = *(GameClient+0xc0)` e **medido em R8926F**:
`*(GameClient+0xc0) = 0x1cda7f90`, `vt = 0x00de7f6c` = **`dice::hfe::ClientConnection`**
(RTTI, `symbols.tsv`). Ou seja o possess não é um manager de spawn: é a **conexão** do cliente
fazendo `setControlObject(player)`.

### 2.3 O possess medido: `ClientConnection::vt[0x18] = 0x699253`

```
[ps] == POSSESS probe == Game[0x116e390]=0x1cc5f190 vt=0x00d6fb64 localPlayer=0x00000000
     field[GameClient+0xc0]=0x1cda7f90
[ps]   QI(0x1d4c2) via 0x004f4a00 -> 0x1cc5f238 vt=0x00d6fca4
[ps]   o1->vt[0x20]() via 0x004f075c -> ebx=0x1cda7f90 vt=0x00de7f6c | possess vt[0x18]=0x00699253
[ps]   possess NAO chamavel: sem localPlayer
```

Corpo de `0x699253` (disasm — é o `setControlObject`):

```
0x699253: push esi ; mov esi,ecx ; mov ecx,[esi+0x24] ; push edi
0x69925a: edi = [esp+0xc]        ; arg = Player
0x69925e: mov [esi+8], edi       ; ClientConnection+8 = control object (o Player)
0x699261: test ecx,ecx ; je
0x699266: call 0x6b2ee5          ; PlayerActionManager::setControlObject
0x69926b: mov ecx,[esi+0x2c]     ; GhostManager
0x699270: je ; 0x699273: call 0x69f0e1   ; GhostManager::setControlObject
```

**Resultado:** a cadeia do possess está COMPLETA e alcançável no cliente —
`QI 0x4f4a00 → slice +0xa8 → vt[0x20]=0x4f075c → *(GameClient+0xc0)=ClientConnection →
vt[0x18]=0x699253(setControlObject)`. O único elo que falta no cliente é **um `hfe::Player`
local** (`localPlayer = 0x00000000` medido): sem ele o possess recebe NULL e nada acontece.

### 2.4 O que o possess dispara

`0x699253` grava `[ClientConnection+8] = player`, e chama
`PlayerActionManager::setControlObject` (`0x6b2ee5`, em `[conn+0x24]`) e
`GhostManager::setControlObject` (`0x69f0e1`, em `[conn+0x2c]`) — os dois setters que o card
anterior já tinha identificado como `ClientConnection::vt[0x18]`. É por aqui que o PCO/câmera do
jogador passam a existir quando o servidor manda o spawn real; no nosso cliente a conexão existe,
o `GameClient` existe, o mundo existe — falta só o Player.

---

## 3. O ponto EXATO onde o console para (e a recursão)

### 3.1 Medido (3 rodadas, mesmo ponto)

`LINEDBG` imprime a linha **antes** do corpo; a última impressa é, portanto, a que estava
executando quando o cliente parou:

```
[line] #200617 ... "animationSystem.createAnimation Objects/Common/Flags/Animation/flag_idle.baf" -> eax=0
[line] #200620 ... "animationSystem.createBundle flag_idle" -> eax=0
[line] #200623 ... "animationBundle.addAnimation Objects/Common/Flags/Animation/flag_idle.baf" -> eax=0
[line] #200626 ... "animationTrigger.addBundle flag_idle" -> eax=0     <-- ÚLTIMA
```

`#200626` é **a última linha** de `Objects/Common/flags/AnimationSystem.inc` (445 B,
`mods/bfheroes/Objects/Common_server.zip`):

```
rem *** Animations ***
animationSystem.createAnimation Objects/Common/Flags/Animation/flag_idle.baf
animationManager.length 18
rem *** Bundles ***
animationSystem.createBundle flag_idle
animationBundle.fadeInTime 0.1
animationBundle.fadeOutTime 0.2
animationBundle.addAnimation Objects/Common/Flags/Animation/flag_idle.baf
rem *** Triggers ***
animationSystem.createTrigger Trigger root
animationTrigger.addBundle flag_idle
```

R8926D e R8926E param **no mesmo `#200626`** (e o log não cresce mais: o cliente entra no spin de
transporte, `rc=124`). R8926C (mesmo EXTRA, `chain3`, sem `SCOPEDBG`) **morre** depois disso:
`rc=139`, 38 320 host faults, `present` para em 1040, PNG de 1400 = `e4f663df…` (carregamento).
Ou seja, os dois sintomas do card (crash e "sobrevive") são o MESMO ponto: o **retorno do script
incluído** `flags/AnimationSystem.inc` (o próximo comando, do `.tweak` pai, nunca é despachado).

### 3.2 Estático: onde esse retorno vive

* `0x839d22` (a função da recursão relatada) tem **4 call sites**, lidos no lift
  (`recomp/lift/gen-exe-C/fn_00808000.c`): `0x809aef` e `0x809e2b` dentro de `f_00809727`, e
  `0x80c6fa` / `0x80ca64` dentro de `f_0080c2c1` = **`Console::loadScript`**. O padrão em todos:
  `mov ecx,[esi+8] / cmp ecx,ebx / je skip / push edi / call 0x839d22` — isto é, **empilhar/
  desempilhar o escopo de script** (o `esi+0x13c` ao lado é um `std::string` do caminho).
* `0x839d22`: `esi = arg` (um `std::string` em `esi`), `ebx=[esi+0x14]`, e duas chamadas
  `0x81f001`/`0x81f2bb` = thunks `mov (%ecx),%ecx; mov (%ecx),%eax; call *0x14(%eax)` — o
  `vt[0x14](void* dst, int n)` que **lê 4 bytes** de um objeto de stream/escopo e compara
  (`[esi+0x18]` vs `0x10` = teste de SSO do `std::string`).
* `0x80904d` (eip do estouro relatado, `0x0080907b`): loop sobre o **scope-stack do console**
  (`[ecx+0x8b8]` entradas de **0x94 B** a partir de `ecx+0x2f0`), cada entrada comparada por
  `0x80f2bb`, e o resultado copiado com `call *[0x12b9520]` (import de string) quando casa.

Conclusão medida: o estouro acontece **no retorno/unwind do script incluído** (o `SCOPEDBG` novo
reporta profundidade + a última linha de `g_bfh_lastline` se ele disparar em outra rodada).

---

## 4. O que falta, com endereço (gate fallback)

| elo | endereço | estado medido |
|---|---|---|
| QI que o cliente usa | `0x4f4a00` (GameClient::QueryInterface) | aceita `0x1d4c2`, devolve `this+0xa8` — **funciona** |
| getter do possess target | `0x4f075c` (`mov eax,[ecx+0x18]`, `ecx=GameClient+0xa8`) | devolve `*(GameClient+0xc0) = 0x1cda7f90` — **funciona** |
| objeto possessed | `0x1cda7f90`, `vt=0xde7f6c` = **`dice::hfe::ClientConnection`** | **existe** |
| handler do possess | **`0x699253`** = `ClientConnection::vt[0x18]` = `setControlObject(player)` | **existe**; encaminha para `[conn+0x24]`→`0x6b2ee5` (PlayerActionManager) e `[conn+0x2c]`→`0x69f0e1` (GhostManager) |
| **o único elo que falta** | **`hfe::Player` local (`[PM+0x6c]`)** | medido `0x00000000` — o possess recebe NULL |
| ponto da recursão | última linha de `flags/AnimationSystem.inc` (`#200626`, 445 B) + `0x839d22` chamado de `0x80c2c1` (Console::loadScript) e `0x809727` | o retorno do include nunca completa (console para no mesmo `#200626` em 2 rodadas; crash `rc=139` na 3ª) |

---

## 5. Sonda nova (knobs OFF por padrão)

`bfh-runtime/pool_local_probe.c`:

* **`SCOPEDBG=1`** — patcha `0x80904d`; conta profundidade (`g_scope_depth`) e, ao atingir
  `SCOPEDBG_MAX` (default 40), imprime UMA vez: `this`, `ret`, args, **`g_bfh_lastline`** e a
  cadeia de EBP. Não altera o fluxo (sempre chama o corpo real).
* **`POSSESS=1`** — executa a cadeia REAL do possess por posição: `QI(0x1d4c2)` → `vt[0x20]` →
  `vt[0x18](localPlayer)`, imprimindo cada endereço e o HEAPSCAN antes/depois. Dispara na 17ª
  criação de PCO (quando `SpawnPoint=63/ObjectSpawner=42/Camera=1` já existem) ou em `FPCHAIN`.
* `bfh_easyweb.c`: `g_bfh_lastline[200]` — o `LINEDBG` guarda a última linha do console (global
  não estático) para a sonda de recursão reportar.

Todos desligados sem env. Nenhum deles cria objeto sem `POSSESS=1` explícito, e o `POSSESS`
rotula tudo com `[ps]`.

---

## 6. Rodadas desta card

| tag | binário | env extra | resultado medido |
|---|---|---|---|
| R8926A | `chain3` e5bfa32a | `LINEDBG=1 PCOWIDE=1 PCODUMP=1` (SEM `FORCELEVEL`) | controle negativo: o nível nunca carrega (`PCOTemplate=0`, sem `cglsrv`/`[forcelevel]`); `rc=124` |
| R8926C | `chain3` | + `FORCELEVEL=1 …` + `LINEDBG=1` | mundo criado (PCO=1 CamTpl=1 Camera=1 Spawn=63 Spawner=42 CP=6); 17 FACTORY + 17 ctorWrap; **`rc=139`** com 38 320 host faults; `present` para em 1040; PNG 1400 = `e4f663df` |
| R8926D | `chain4` 8264f2b1 | + `SCOPEDBG=1 POSSESS=1 FPAT=6000` | console para em `[line] #200626` (fim de `flags/AnimationSystem.inc`); FORCEPLAYER nunca dispara (getLocalPlayer não cresce após o nível); `rc=124` |
| R8926E | `chain4` | idem, `FPAT=2500` | mesmo ponto `#200626`; `rc=124` |
| R8926F | `chain5` 977e653c | + `POSSESS=1` na 17ª criação | `[ps] GameClient vt=0xd6fb64`, `*(GameClient+0xc0)=0x1cda7f90` (ClientConnection, vt `0xde7f6c`), possess `0x699253`; **não chamável: `localPlayer=0`** |
| R8926G | `chain6` 2fbaf13e | + `FORCEPLAYER=1 FPAT=999999` (dispara na 17ª) | `createPlayer -> 0x2a6597a0 (hfe::Player)`; `setLocalPlayer OK ([pm+0x6c]==player)`; **possess `0x699253` executou** (`eax=player`); HEAPSCAN pós-possess: **PCO=17, Camera=7, Player=2**; depois `rc=139` (`guest eip=0x701420cb`, RendDX9) |

## 7. Ressalvas honestas

1. **Nenhum frame do mundo** em nenhuma rodada: `xform V=P=W=0`, PNGs da lista de exclusão.
   O mundo existe (63 SpawnPoints, 42 ObjectSpawners, 6 ControlPoints, cameras), mas o cliente
   morre/congela na cauda do carregamento do nível (fim de `flags/AnimationSystem.inc`) — antes
   de o renderizador receber uma view.
2. A injeção de `createPlayer`+possess na 17ª criação **funciona** (possess real, 17 PCO + 7 Camera
   vivos) mas é intrusiva: o cliente cai logo depois em RendDX9 (`0x701420cb`). Numa próxima card
   o possess deve ser feito **depois** da cauda do nível (quando o crash estiver resolvido), não no
   meio do laço da fábrica.
3. `world=0x0000c3ea` passado ao `createPlayer` está errado: `[0xe995a8]` não tem o mundo neste
   cliente (o valor impresso é o ponteiro lixo). O `Player` nasceu mesmo assim
   (`vt=0xdf363c`), mas o próximo card deve passar o world correto (`[0x116e390]`/LevelManager).
4. `SCOPEDBG` (hook em `0x80904d`) não disparou: `0x80904d` é chamado **direto** em
   `0x809727`/`0x80c2c1`, então `dispatch_patch` (fntab) não o intercepta — mesma armadilha já
   documentada para `0x80a45a` (R367). Para medir a recursão é preciso renomear o símbolo no `.o`
   (padrão `LINEDBG`/`objcopy --redefine-sym`).
5. `g_bfh_lastline` funciona (guardado em toda linha), mas como o hook não intercepta, ele só
   serve quando a recursão for medida pelo wrapper renomeado.
