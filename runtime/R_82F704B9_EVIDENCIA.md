# t_82f704b9 — `Game` e `clientGameLogic`: a premissa do card está CORRIGIDA e os dois foram medidos vivos; o muro seguinte é a `CameraTemplate` (0) / `Camera` (0)

Binário de gate **`/tmp/bfh-chain`** md5 **`67f0d745d2e47a4f0e43b0f07dc40e36`** (595 044 848 B;
`OUT=/tmp/bfh-chain ./build_f3d.sh`, knob novo `FPGAME` em `pool_local_probe.c`).
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (INTACTO).
`MAPA=4 MAPB=4`, `NETOPIMPL_TXN=9` no cliente, `SCRIPT` no servidor, `FORCEJOIN_QUIT=0`, `mkdir -p` no GLDUMPDIR.
Rodadas: **GAME1..GAME8** (`/tmp/GAME*_client.log`); estável e sem crash: **GAME6** e **GAME8**
(`MATCH=/tmp/match48`, rc=124 normal). Host faults GAME6 = **1000** (baseline CGLSRV ~1508 — abaixo).

---

## 0. Resultado em uma linha

**A premissa do card está errada em dois pontos, e isso é o resultado principal:**

1. `0x4d82b6` (`mov [0x116e390], esi`) **NÃO cria** o `Game` — `esi` é 0 naquele ponto (0x4d81b9
   `xor esi,esi`): esse é o caminho de **destruição** do `HostMigrationManager::vt[0x10]` (limpa o
   Game antigo, desregistra `"Game"` do ClassManager e ZERA o slot).
2. O `Game` **existe** em toda rodada de gate, inclusive na CHAIN7 do card anterior: quem o cria é
   `f_00408d3b` (load-level/“startServer” do engine, bloco `0x409093…0x4090d7`), e o **FORCEJOIN do
   runtime já chama essa função** na fase CLIENTE (dispatch 900) → `al=1` e
   `[0x116e390] = GameClient`. A medição `Game==0` do card anterior foi feita **antes** dessa chamada
   (CHAIN7: `[ch] Game=0` na linha 30569, `fase CLIENTE` na 30616).

Medido nesta rodada, com a variante **cliente**:

```
[gm] ClassMgr.vt[0x40](desc{name="Game",&0x116e390,0x1d4c0,0x1d8ab,2})
       -> Game[0x116e390]=0x1c8c86e0  vt=0x00d6fb64        (= hfe::dice::GameClient)
[gm] getter 0x452f30(id=0x1d8ae) -> [0x116f628]=0x1c8ceef0 vt=0x00d7278c  (= hfe::dice::ClientGameLogic)
[ch] scan ClientGameLogic vt=0x00d7278c = 2 (first=0x1c8cd410) [pos-reg]
```
e no `Game` criado pelo ENGINE (`0x1cc70610`, GAME6), a expressão exata de `process()` já resolve:
```
[ch] Game.vt[0xc](0x1d4c2)      -> 0x1cc706b8 vt=0x00d6fca4
[ch]   ->vt[0x20]()             -> ebx=0x1cdb6840 vt=0x00de7f6c (hfe::dice::ClientConnection)
[ch]                              possess vt[0x18]=0x00699253
```

**Gate: (a) PASSA, (b) NÃO (CameraTemplate=0, Camera=0), (c) NÃO (V=P=W=0, md5 já conhecidos).**
O ponto exato onde a cadeia para agora está em §4.

---

## 1. Correção factual: onde o `Game` nasce (e onde ele morre)

Lift `recomp/lift/gen-exe-C`:

| local | o que é | medido |
|---|---|---|
| `f_004d8187` (HostMigration `vt[0x10]`, vt `0xd60e00`) | `0x4d8279` se `[0x116e390]!=0` → `vt[0x18]()` (destrói) + `ClassManager->vt[0x44]("Game")` (desregistra) + **`0x4d82b6: mov [0x116e390], esi` com `esi=0`** | é DESTRUIÇÃO, não criação |
| `f_00408d3b` (load-level / “startServer”) | `0x408ee1` string `"Game"`; `0x408ef1` `f_004065fc(desc,…)`; `0x408f22` `ClassManager[0x11df160]->vt[0x40](desc)` | **criação (variante SERVIDOR)** |
| mesmo `f_00408d3b`, 2º bloco | `0x4090a3` `push [0xd3a724]` = **0x1d8ab** (em vez de `[0xd3a720]`=0x1d8aa) + `0x4090d4` `cm->vt[0x40](desc)` | **criação (variante CLIENTE)** |
| `f_00452f30(id)` | getter real por id: destrói `[0x116f628]` (`vt[8]`) e o repopula com `cm->vt[0x30](id, [0xd3a6cc]=0x1d4c5, 0)` | cria **clientGameLogic** |
| `f_00463ca6(cm)` | rotina de registro das 4 classes `dice.bf.*` (ids 0xc48b, 0xc48c, 0x1d8ae, 0x1d8af) | **zero chamadores** no lift |

Prova de que `0x4d82b6` é o caminho de destruição (lift, `fn_004d8000.c`):
```
0x4d81b9  xor esi, esi              <-- esi = 0
0x4d8279  mov ecx,[0x116e390]; cmp ecx,esi; je 0x4d82bc   (se já é 0, pula)
0x4d8283  call [Game_vt+0x18]       (destrói)
0x4d82a6  ClassManager->vt[0x44]("Game")  (desregistra)
0x4d82b6  mov [0x116e390], esi      (ZERA)
0x4d82ca  … descritor + cm->vt[0x40]  (aqui sim, o 2º bloco de f_00408d3b cria)
```

## 2. Quem deveria chamar `0x408d3b` (e o que roda de verdade)

Chamadores no lift: `0x40a2d6` (`f_0040a2d6`, “estado start”, gate `[this+0xb6]`), `0x410604`
(dispatch de estado `f_0040f81b`), `0x401f4d` (avaliador de condições do `playNow`: `GSJoinAddress`
estado==4, `playNow`/`offlineLogin`, `Backend`==1).

Instrumentação (`FPGAME=1`, patches com contagem) em 8 rodadas: **`0x40a2d6`, `0x401d54` e
`0x410604`-via-estado NUNCA foram chamados** no cliente (0 hits). O que **é** chamado é o
FORCEJOIN do runtime:

```
[forcejoin] fase CLIENTE: 0x408d3b this=0x1003ed50 (dispatch 900)
[gm] startServer(0x408d3b) #1 this=0x1003ed50 | Game=0x1c8c86e0 …
[forcejoin] fase CLIENTE -> eax=0x1004ad01 al=1 [0x116e390]=0x1cc71b90
```
→ nos logs antigos isso também acontecia (CHAIN7, linha 33867: `[0x116e390]=0x1cc613a0`).

O console do cliente também foi medido: `CMDMAP=200` → **0 escopos / 0 entradas** no Console
(`con+0x8b8=0`), então `playNow` não é acionável por console; o engine só *executa*
`Settings/EABackend/PlayNow.con` (medido: `[script] vt+0x18 path="…/PlayNow.con"`).

## 3. `dice.bf.*` no ClassManager: a rotina existe, mas registra em outro objeto

* Lookup medido **antes** de qualquer intervenção: `cm->vt[0x30](0xc48a|0xc48b|0x1d8ae, …) -> 0` nas
  três classes → o ClassManager do cliente **não** as tem.
* A rotina `f_00463ca6` é chamada **uma vez** no startup pelo engine, mas com **outro argumento**:
  `[gm] registerClasses(0x463ca6) #1 ecx=0x10043b40 arg=0x05feec3c -> 0x05feeb70` (objeto/arg
  diferentes de `[0x11df160]=0x1003ef10`) → registro vai para um ClassManager transitório.
* Ela **não tem prólogo** no lift (usa `[ebp+8]` e `[ebp-0x28]` sem `push ebp/mov ebp,esp`), por isso
  precisei de `lp_gcall_frame()` (frame próprio, `ebp = esp_dos_args - 4`) para chamá-la:
  ```
  [gm] registerClasses(0x463ca6, cm=0x1003ef10) com frame proprio
  [gm] ClassMgr.vt[0x30](0x1d8ae, 0x1d4c5, 0x0) -> 0x1c8cd410 vt=0x00d7278c   <-- PASSOU a criar
  ```
  Ou seja: **a rotina funciona; o cliente só não a executa contra o ClassManager global.** (É o
  “setter órfão” do card — confirmado, com endereço e medição.)
* `0xc48a` (getter do `CameraManager`, `f_004f1b54`) continua 0 **mesmo depois** do registro: a rotina
  registra `0xc48b/0xc48c` (`SquadManager`/`ClientSquadManager`), não a chave `0xc48a`. O objeto só
  nasce chamando o **creator** `0x4528fd` (como o card anterior já fazia) →
  `[0x116f62c]=0x1ced2fa0 vt=0x00d74064 (ClientSquadManager)`.

## 4. O muro de AGORA (fallback honesto exigido pelo card)

Com o `Game` do engine vivo e o `clientGameLogic` registrado:

```
[ch] Game[0x116e390]=0x1cc70610 vt=0x00d6fb64            (GameClient, estável até #10000+)
[ch] Game.vt[0xc](0x1d4c2) -> 0x1cc706b8 vt=0x00d6fca4
[ch]   ->vt[0x20]() -> ebx=0x1cdb6840 vt=0x00de7f6c (ClientConnection) possess vt[0x18]=0x00699253
```

`possess` já tem alvo — mas o que ele possui não existe: **`HEAPSCAN PCO vt=0xe06254 = 0`,
`CameraTemplate 0xe1e91c = 0`, `Camera 0xe1eb3c = 0`** em todas as 8 rodadas. Sem `PCO` não há
`CameraTemplate`, sem `CameraTemplate` o slot `vt[0x50]` (0x74e45f) nunca é despachado, e sem isso
`player+0x164` (`Player.vt[0x108]=0x6c49ff`) devolve `0xffffffff` → o criador `Game::vt[0xb8]=0x46667d`
nunca registra câmera (`[census] xform V=0 P=0 W=0`).

`process()` executado com `Game` vivo e evento no heap (GAME8):
```
[gm] process(0x591a50) ev=0x05fed5a0 Game=0x1c8c86e0 pm=0x100a7990
[gm] process -> eax=0x00000001 (al=1) | [pm+0x6c]=0x1c71b940      (antes: al=0)
```
ele **passa** do primeiro gate (`Game->vt[0xc](0x1d4c2)`), mas nenhum dos steps `Player.vt[…]`
disparou e nada de PCO/câmera nasceu.

O `possess` foi medido por dentro (GAME10, `FPGAME=5` com `FPGAME_AT=999999`, disparado depois do
`startServer` do engine, sem `FORCEPLAYER`):

```
[gm] proc-probe: Game=0x1cc5f190 vt=0x00d6fb64 vt[0xc]=0x004f4a00
[gm]   vt[0xc] -> 0x1cc5f238 vt=0x00d6fca4 vt[0x20]=0x004f075c
[gm]   ebx(conn) = 0x1cda7f90 vt=0x00de7f6c (hfe::dice::ClientConnection)
       +0x8=0x00000000  +0x24=0x1cda85a0(vt=0x00df0834 PlayerActionManager)
       +0x2c=0x1cda88b0(vt=0x00deb7ec GhostManager)
[gm] process -> eax=0x00000201 (al=1) | [pm+0x6c]=0x1cdb3f70   (o player NASCEU)
[ch] scan PCO vt=0x00e06254 = 0   (CameraTemplate 0 · Camera 0)
```
`ClientConnection::vt[0x18]` (`0x699253`) = `[conn+8]=player; if([conn+0x24]) 0x6b2ee5(player);
if([conn+0x2c]) 0x69f0e1(player)` — os dois managers **existem**, o player é criado e atribuído —
mas **nenhum PCO nasce**. O criador do PCO é `f_006ff2aa` (única referência ao vt `0xe06254` em
`0x6ff2ed`: `new` + ctor): ninguém o invoca nesta rodada.

Próximo card (criado como filho deste): achar quem deveria chamar `f_006ff2aa` e qual mensagem do
servidor (tipo de evento GM) dispara o spawn do `PlayerControlObject`.

## 5. Gate — status item por item

| item | resultado |
|---|---|
| (a) `Game[0x116e390] != 0` medido | **SIM** — `GameClient` vt `0xd6fb64` (0x1cc70610 no GAME6, 0x1cc71b90 no GAME8), estável até `singletons #10000+` |
| (a) `clientGameLogic` registrado (vt `0xd7278c`) medido | **SIM** — `ClassMgr.vt[0x30](0x1d8ae,0x1d4c5,0)` → obj vt `0xd7278c`; `[0x116f628]` populado pelo getter real `0x452f30`; HEAPSCAN `= 2` |
| (b) `CameraTemplate 0xe1e91c ≥ 1` e `Camera 0xe1eb3c ≥ 1` por caminho natural | **NÃO** — 0/0 em 8 rodadas (§4) |
| (c) `[census] V/P/W ≠ 0` ou PNG md5 novo | **NÃO** — `xform V=0 P=0 W=0`, md5 `1cfe5fed` / `d8b49a88` / `e4f663df` (todos já conhecidos) |
| Fallback honesto | entregue: `0x4d82b6` é destruição; a criação real é `f_00408d3b` (bloco cliente `0x409093`, id **0x1d8ab**); o registro `f_00463ca6` tem zero chamadores e o engine o executa contra outro objeto; o muro seguinte é **PCO=0** |

## 6. Instrumentos novos (permanentes, OFF por padrão, `pool_local_probe.c`)

| knob | o que faz |
|---|---|
| `FPGAME=1` | patcha e loga `0x408d3b` (startServer), `0x40a2d6` (estado start), `0x401d54` (condições playNow) e faz o dump de `Game`/`ClassMgr`/`[0x116f628]`/`[0x116f62c]` + HEAPSCAN de 6 vtables |
| `FPGAME=2` | + cria `clientGameLogic` pelo creator `0x45284c` (edx=0) e instala em `[0x116f628]` |
| `FPGAME=3` | + cria o `Game` pelo descriptor real + `ClassManager->vt[0x40]` (ids `0x1d4c0,0x1d8ab` = variante CLIENTE) |
| `FPGAME=4` | + chama a rotina de registro do engine `0x463ca6` com **frame próprio** (`lp_gcall_frame`) e os getters `0x452f30`/`vt[0x30]` |
| `FPGAME=5` | + executa `CreatePlayerEvent::process (0x591a50)` (evento real do heap, senão sintético rotulado) e mede os steps `Player.vt[…]` |
| `lp_gcall_frame()` | chamada guest com pilha/frame próprios (`ebp` válido) para funções liftadas **sem prólogo** |

## 7. Regras / não-regressão

* GAME6 e GAME8: rc=124 (timeout normal), `[census]` presente, host faults **1000** (< baseline 1508).
* **Lição medida (GAME1):** patchar `0x86012c` (lookup do `ClassManager`) **quebra** o cliente —
  assert `Game/Objects/Game/kit.cpp:102 "m_DefaultGeometry != 0"` e saída com exit(42). Não patchar
  caminho quente de `ClassManager`.
* `1 writer`: só `pool_local_probe.c`, `run_gate_82f7.sh` e `tools/vtclass.py` (usado para resolver
  `0xd6fb64=GameClient`, `0xd6fca4=GameClient`, `0xde7f6c=ClientConnection`); nenhum hotspot
  (`win32_ext.c`/`com.c`/`msvcp_str.c`/`fileio.c`) foi tocado.
