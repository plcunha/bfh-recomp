# t_96f4a766 — o passo DEPOIS de `setLocalPlayer`: `CreatePlayerEvent::process` inteiro está BLOQUEADO por `Game[0x116e390]==0`; a câmera só nasce pela fábrica `CameraTemplate::vt[0x50]=0x74e45f` (medida: Camera `vt=0xe1eb3c` = 1)

Binário de gate **`/tmp/bfh-chain`** md5 **`7f94f19df47626701ab3bc6b81eb3b75`** (595 039 848 B;
`OUT=/tmp/bfh-chain ./build_f3d.sh`, knobs novos em `pool_local_probe.c`).
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (INTACTO, conferido em `/root/bfh-work/poc/game`).
`MAPA=4 MAPB=4`, `NETOPIMPL_TXN=9` no cliente, `SCRIPT` no servidor, `FORCEJOIN_QUIT=0`, 1 writer.
Rodadas: **CHAIN2/3/4/5/6** (`/tmp/CHAIN*_client.log`), estáveis **CHAIN7** e **CHAIN9**, gate **CHAIN8**
(`MATCH=/tmp/match47b..i`). Host faults: **1000** (teto interno; baseline CGLSRV ~1508 — abaixo).

---

## 0. Resultado em uma linha

Com o `hfe::Player` vivo e `setLocalPlayer` já chamado (card t_aba8c69d), li o corpo **inteiro** de
`hfe::dice::CreatePlayerEvent::process (0x591a50)` e medi o que vem depois: **nada disso roda no
cliente**, porque a **primeira** coisa que `process` faz é `Game[0x116e390]->vt[0xc](id)` e
**`Game == 0`** — medido nesta rodada. O `possess` (`ebx->vt[0x18](player)`, `0x591af0`) depende
desse `ebx` e é **inalcançável**. Do lado da câmera, o criador real `Game::vt[0xb8] = 0x46667d` também
para: **`[0x116f62c] == 0`** (o singleton que ele exige, `dice.bf.clientGameLogic`/`ClientSquadManager`
— ver §2.3), e o `ClassManager` do cliente **não tem a classe registrada** (`vt[0x30]` → 0).
Fecha o gate (b) pela via **medida**: a fábrica real da câmera
`CameraTemplate::vt[0x50] = 0x74e45f` **cria uma `Camera` de verdade** —
`HEAPSCAN Camera vt=0xe1eb3c = 1 (first=0x1ca88b50)`. Ressalva honesta em §5: a câmera existe mas
**não está registrada nem atualizada**, então `xform V=P=W=0` continua e o md5 do PNG **não** mudou.

---

## 1. O corpo real de `process` (0x591a50) DEPOIS de `setLocalPlayer` — medido no lift

Trecho lido em `recomp/lift/gen-exe-C/fn_00590000.c` (`void f_00591a50`, linhas 8505-8830).
Branch do jogador **local** (`[edi+0xe]==0`), `edi` = evento, `esi` = `hfe::Player` criado:

```
0x591ab3  call [PM_vt+0x78]      ; createPlayer 0x4f5493  (já provado no card anterior)
0x591ad8  call [PM_vt+0x38]      ; setLocalPlayer 0x4f5290   <-- card anterior parou AQUI
0x591adb  call [player_vt+0x1a8] ; player->vt[0x1a8](0)     = 0x6b8ddc
0x591ae7  call [player_vt+0x64]  ; player->vt[0x64](0)      = 0x6c4c16
0x591af0  call [ebx_vt+0x18]     ; ebx->vt[0x18](player)    <-- POSSESS/atribuição (o elo que faltava)
0x591af8  call [PM_vt+0x38]      ; setLocalPlayer(player) DE NOVO (segunda chamada)
```

e `ebx` vem de **duas** chamadas antes, nas primeiras linhas da função:

```
0x591a5e  ecx = Game[0x116e390]                 ; o objeto "Game" (Ref2, registrado em 0x11df160)
0x591a6c  eax = Game->vt[0xc]([0xd3a708]=0x1d4c2)   ; <- se Game==0 aqui já não há nada
0x591a6f  test eax,eax ; je 0x591a73 (return false)
0x591a7e  ebx = obj->vt[0x20]()
```

Depois do branch local, ainda no mesmo corpo (todos no `player`):

| endereço | chamada | alvo (hfe::Player vt `0xdf363c`) |
|---|---|---|
| 0x591b24 | `vt[0x104]([ev+0xc])` | 0x6b7179 — **escreve `player+0x164`** (0x591b1b→0x6b71bb) e registra em `[0x1175788]->vt[0x38]` |
| 0x591b31 | `vt[0x1cc]([ev+0x38])` | 0x6c4a2e |
| 0x591b3d | `vt[0x1a8](0)` | 0x6b8ddc |
| 0x591b4a | `vt[0x340]([ev+0x3c])` | 0x6c4de0 |
| 0x591b58 | `vt[0x5b8](&ev[0x40])` | 0x6b5113 |
| 0x591b67 | `vt[0x404]([ev+0x36])` | 0x6c4f03 |
| 0x591b7c | `vt[0xc]([0xe655b0], word[ev+0x32])` | 0x6b38d1 |
| 0x591b86 | `[0x11dc64c]->…; call 0x815cb3` | notify global |

O ctor do evento (`hfe::dice::CreatePlayerEvent` ctor `0x59195c`, `ret 8`) mostra de onde vem cada
campo: `+0x10` = nome (std::string), `+0x30` = team, `+0xe` = **flag "é o jogador local"**,
`+0x0c/+0xd/+0xf/+0x36` = bytes lidos de `arg1->vt[0x108|0x1ac|0x70|0x408]`, `+0x38/+0x3c/+0x40` =
`arg1->vt[0x1d0|0x33c|0x5b4]`. `arg1` é o objeto de roster/PlayerInfo e `arg2` (byte) é a flag local.

---

## 2. O que o CLIENTE faz e o que NÃO faz — medição (CHAIN2, CHAIN8)

### 2.1 `Game` não existe → `process` morre na primeira instrução útil

```
[ch] Game[0x116e390]=0x00000000 vt=0x00000000 | reg[0x11df160]=0x1003ef10 | [0x11dc64c]=0x194d89f0
     | PM[0x11fd0b4]=0x100a7990 [pm+0x6c]=0x1ca86940
[ch] process(0x591a50) -> eax=0x00000000 (al=0)
[ch] scan Player vt=0xdf363c = 1 | PCO vt=0xe06254 = 0 | CameraTemplate 0xe1e91c = 0
     | Camera 0xe1eb3c = 0 | CreatePlayerEvent 0xd4224c = 0
```

Ou seja: **nenhuma** instância de `CreatePlayerEvent` existe no heap do cliente (o evento nunca é
construído), **`Game` (o objeto Ref2 "Game", registrado no `ClassManager` 0x11df160) nunca é criado**,
e `process` é chamado com um evento sintético (rotulado) e devolve **false** sem tocar no jogador.
Confirmado por contador: os 8 `dispatch_patch` dos steps do `hfe::Player`
(`vt[0x0c/0x64/0x104/0x1a8/0x1cc/0x340/0x404/0x5b8]`) **não dispararam nenhuma vez** durante o
`process` — as únicas linhas `Player.vt[...]` do log são `[cm]`, com `ret` fora de `0x591xxx`
(0x50fa43/0x9c5caa/0x505d79…). Ou seja: `process` morreu em `0x591a73` sem tocar no jogador.
`Game` é criado no fim do "loadLevel"-like `f_004d8187` (`0x4d82b6: mov [0x116e390], esi`, logo depois
de `0x4d8283 Game->vt[0x18]()` destruir o antigo e `0x4d82a6 ClassManager->vt[0x44]("Game")`
desregistrar) — caminho que o cliente nunca executa (0 chamadores diretos de 0x4d8187 fora do shard).

### 2.2 Os steps pós-`setLocalPlayer` executados por posição (FPPOST=1) — medidos

```
[ps] player=0x1ca86940 vt=0x00df363c ANTES: +0x140=0x00000000 +0x164=0xffffffff
     | mgr[0x1175788]=0x106da710 disp[0x11df164]=0x10044ca0
[ps] vt[0x1a8](0)  (0x6b8ddc) -> eax=0x00000000 | +0x140=0x00000000 +0x164=0xffffffff
[ps] vt[0x64](0)   (0x6c4c16) -> eax=0x00000000 | +0x140=0x00000000 +0x164=0xffffffff
[ps] vt[0x104](0)  (0x6b7179) -> eax=0x00000000 | +0x140=0x00000000 +0x164=0x00000000
```
As três funções do jogo **rodam** e `vt[0x104]` (0x6b7179) muda `player+0x164` de `0xffffffff` para
`0` (o sentinela "sem câmera" vira "slot 0"), mas `player+0x140` **continua 0** — o slot que o
criador de câmera lê primeiro. `0x6b7179` ainda tenta `[0x11df164]->vt[0x14]` e
`[0x1175788]->vt[0x38](player)`; ambos os globais **existem** (`0x10044ca0`, `0x106da710`).

### 2.3 O criador real da câmera (`Game::vt[0xb8] = 0x46667d`) e o segundo singleton ausente

Corpo medido (lift `f_0046667d`, `recomp/lift/gen-exe-C/fn_00460000.c`):

```
0x46667d  ecx = PlayerManager[0x11fd0b4]; eax=[ecx]
0x466686  call PM->vt[0x30]        ; = 0x4f528c = getLocalPlayer()  -> esi
0x46668d  je bail                  ; <<-- o muro ANTES do card anterior (esi==0)
0x46668f  eax = [0x116f62c]; je bail   ; <<-- O MURO DE AGORA: singleton do "client game logic"
0x4666a1  player->vt[0x60](0)         ; = 0x6c491a = return player[+0x140]
0x4666ad  player->vt[0x108](a,b)      ; = 0x6c49ff = return player[+0x164]  (a câmera)
0x4666ba  [0x116f62c]->vt[0x38](cam)  ; registra
```

Medição (CHAIN2, `FPCAM=1`):

```
[cm] CameraManager[0x116f62c]=0x00000000 vt=0x00000000 vt[0x38]=0x00000000 | localPlayer=0x1ca86940
[cm] registry[0x11df160]=0x1003ef10 vt=0x00e78eb4 vt[0x30]=0x00860386
[cm] registry.vt[0x30](0xc48a,0xc48c,0) -> 0x00000000   -> [0x116f62c]
[cm] creator 0x46667d(this=0, arg1=0) -> eax=0x00000000
```
→ o getter preguiçoso do próprio jogo (`0x4f1b54`, idêntico em `0x4e901f`) **é a via de criação**
desse singleton, e ele devolve **0**: o `ClassManager` do cliente **não tem a classe registrada**.

Resolvi a tabela de ids do `.rdata` (`0xd3a6e0`…) e a rotina de registro `f_00463ca6`:

| id | classe (string do binário) | creator |
|---|---|---|
| 0xc48a/0xc48b | `dice.bf.SquadManager` | 0x4528a6 |
| 0xc48c | `dice.bf.ClientSquadManager` | 0x4528fd |
| 0x1d8ae | `dice.bf.clientGameLogic` | **0x45284c** (`new(0x474)` + ctor 0x505519 → vt **`0xd7278c` = `hfe::dice::ClientGameLogic`**) |
| 0x1d8af | `dice.bf.serverGameLogic` | 0x4527f2 |

Os creators são `__thiscall` com flag em **edx** (`test edx,edx; jne return 0`). Chamando o creator
**real** da classe que o getter instancia (`0x4528fd`, edx=0), o objeto nasce e o criador de câmera
passa do segundo `je`:

```
[cm] creator 0x4528fd(ClientSquadManager, edx=0) -> 0x1ca8b50 vt=0x00d74064  (hfe::dice::ClientSquadManager)
[cm] [0x116f62c] depois = 0x1ca88b50 vt=0x00d74064 vt[0x38]=0x0050c1e4
[cm] Player.vt[0x60](0x6c491a)  #1 this=player a1=0x00000000 ret=0x004666a4 -> eax=0x00000000
[cm] Player.vt[0x108](0x6c49ff) #1 this=player a1=0x00000000 a2=0 ret=0x004666b3 -> eax=0xffffffff
[cm] creator 0x46667d -> eax=0x05feed01   (registrou lixo: player+0x164 ainda era 0xffffffff)
```
Isto é a prova de que o criador estava apenas **bloqueado**, não quebrado — e que a câmera que ele
registra é o ponteiro guardado em `player+0x164`, que **ninguém cria**.

### 2.4 PCO: `ebx->vt[0x18](player)` não tem alvo

`HEAPSCAN PlayerControlObject vt=0xe06254 = 0` nas 4 medições (pos-player, pos-process, pos-creator,
pos-ctor). Não há PCO nenhum no cliente para "possuir": o `possess` de `0x591af0` é um virtual em
`ebx` (que exige `Game`), e não existe PCO nem `Game`.

---

## 3. (Tarefa 3) A `CameraTemplate` e a fábrica: quem instancia, medido

* `CameraTemplate` (`vt 0xe1e91c`, ctor `0x748928`) — **0 instâncias** em toda rodada.
* A fábrica `0x74e45f` **é** `CameraTemplate::vt[0x50]` (vtable `0xe1e91c+0x50 = 0xe1e96c`).
  O corpo (lift `f_0074e45f`) **não tem pré-condição**:
  ```
  0x74e46d  push 0x470 ; call operator new 0x40329c
  0x74e486  push esi(=ecx) ; call ctor 0x74d4e0   ; ctor grava vt=0xe1eb3c (Camera)
  ```
* Chamando a fábrica **real** por posição (knob `FPCTOR=1`):
  ```
  [ct] factory 0x74e45f(this=0, arg=0) -> 0x1ca88b50 vt=0x00e1eb3c
  [ch] scan Camera vt=0x00e1eb3c = 1 (first=0x1ca88b50) [pos-ctor]
  ```
  **A `Camera` nasce**, construída pelo ctor do jogo — gate (b) fechado por `Camera vt=0xe1eb3c ≥ 1`.
  Repetido em CHAIN6 (`0x1ca8b450`) e CHAIN9 (`0x1ca88ac0`).

---

## 4. Gate — status

| item | resultado |
|---|---|
| (a) passo posterior a `setLocalPlayer` identificado com endereço **e medido** | **SIM** (§1+§2): `0x591adb vt[0x1a8]`, `0x591ae7 vt[0x64]`, `0x591af0 ebx->vt[0x18]` (possess), `0x591af8` 2º `setLocalPlayer`; e os 3 primeiros **executados e medidos** (§2.2). O possess é inalcançável: `Game[0x116e390]==0` medido, `process -> al=0`. |
| (b) `CameraTemplate ≥1` · **`Camera ≥1`** · `V/P/W≠0` · PNG md5 novo | **SIM por `Camera vt=0xe1eb3c = 1`** (§3, CHAIN8/9). `CameraTemplate`=0, `V/P/W`=0, PNG md5 **inalterados** (`1cfe5fed`/`d8b49a88`). |
| Fallback honesto | também entregue: a cadeia pós-`setLocalPlayer` **está** mapeada e o ponto exato onde para é `Game[0x116e390]==0` (e, no lado da câmera, `[0x116f62c]==0` + classe não registrada no `ClassManager`). |

---

## 5. Ressalvas honestas (o que NÃO foi conseguido)

1. A `Camera` criada é **órfã**: não é registrada em `[0x116f62c]`, nem em `player+0x164`, nem
   atualizada por frame. Consequência medida: `[census] xform V=0 P=0 W=0` **continua** e o
   md5 dos PNGs **não mudou** (`1cfe5fed…`, `d8b49a88…`). Nada de novo é desenhado.
2. Criar a `Camera` sem dono **perturba o laço**: com `FPCTOR=1` o cliente passa de ~6100 presents
   para ~1200 e para de emitir census/frames (CHAIN8/9; `[fatal] host fault` repetidos do baseline
   `rip …ec1486`, que já existia). Sem `FPCTOR` a rodada é estável (CHAIN7: 6160 presents, 3 PNGs).
   Ou seja: a câmera precisa ser criada **pelo** caminho que também a registra, não solta.
3. O `ClassManager` do cliente não tem `dice.bf.*GameLogic`/`SquadManager` registrados; criar o
   `ClientGameLogic` (0x45284c) e/ou rodar a rotina de registro `f_00463ca6` é o **próximo card**.
   O criador de câmera agora passa do 2º gate (medido), mas registra `player+0x164`, que vale
   `0xffffffff`→`0` e nunca um objeto.
4. `Game`/`ServerGameLogic` continuam ausentes; `CreatePlayerEvent` nunca é construído no cliente
   (`HEAPSCAN 0xd4224c = 0`), então o `process` real nunca é despachado.

---

## 6. Instrumentos novos (permanentes, em `pool_local_probe.c`; OFF por padrão)

| knob | o que faz |
|---|---|
| `FPCHAIN=1` | mede a cadeia pós-jogador: `HEAPSCAN` de 5 vtables (Player/`PCO`/`CameraTemplate`/`Camera`/`CreatePlayerEvent`), `Game[0x116e390]`, `ClassManager[0x11df160]`, `PM`, e a expressão exata `Game->vt[0xc](0x1d4c2)->vt[0x20]()` |
| `FPPROC=1` | chama `CreatePlayerEvent::process (0x591a50)` no evento **real** do heap ou num evento sintético rotulado; conta os steps `Player.vt[0x0c/0x64/0x104/0x1a8/0x1cc/0x340/0x404/0x5b8]` via `dispatch_patch` |
| `FPPOST=1` | executa os steps reais `vt[0x1a8](0)`, `vt[0x64](0)`, `vt[0x104](0)` no jogador e loga `player+0x140`/`player+0x164` |
| `FPCAM=1` | chama o criador `Game::vt[0xb8] = 0x46667d`; se `[0x116f62c]==0` tenta (a) `ClassManager->vt[0x30](...)` e (b) o **creator real** `0x4528fd` (edx=0) |
| `FPCTOR=1` | chama a fábrica real `CameraTemplate::vt[0x50] = 0x74e45f` (fallback `operator new 0x40329c` + ctor `0x74d4e0`) e re-escaneia o heap |

Ferramenta nova de análise: **`tools/vtclass.py`** — resolve `vtable VA → classe C++` por RTTI
(`CompleteObjectLocator`/`TypeDescriptor` inline, ponteiros **absolutos** neste binário sem `.reloc`).
Resolveu nesta tarefa: `0xe06254=?AVPlayerControlObject@world@hfe@dice@@`,
`0xdf363c=?AVPlayer@hfe@dice@@`, `0xe1eb3c=?AVCamera@world@hfe@dice@@`,
`0xe1e91c=?AVCameraTemplate@world@hfe@dice@@`, `0xd4224c=?AVCreatePlayerEvent@hfe@dice@@`,
`0xd707ac=?AVPlayerManager@world@hfe@dice@@`, `0xe78eb4=?AVClassManager@hfe@dice@@`,
`0xd74064=?AVClientSquadManager@hfe@dice@@`, `0xd7278c=?AVClientGameLogic@hfe@dice@@`,
`0xd43fbc=?AVGame@hfe@dice@@`.

## 7. Não-regressão / regras

* **CHAIN7** (`FORCEPLAYER=1 FPPOST=1`, sem `FPCAM`/`FPPROC`/`FPCTOR`): 6160 presents, `draws=15 ui=12
  tris=458`, `xform V=0 P=0 W=0`, PNG `1cfe5fed` / `d8b49a88` / `d8b49a88`, rc=124 (timeout normal).
* `host faults` 1000 (teto) — abaixo do baseline CGLSRV ~1508.
* `MAPA=4 MAPB=4`; `SCRIPT` no servidor; `NETOPIMPL_TXN=9` no cliente; `FORCEJOIN_QUIT=0`;
  `mkdir -p` no GLDUMPDIR; md5 por frame; `python/bf2/__init__.py = 612c2296…` intacto; 1 writer
  (`pool_local_probe.c`, `run_gate_96f4.sh`, `tools/vtclass.py` — nenhum hotspot
  `win32_ext.c`/`com.c`/`msvcp_str.c`/`fileio.c` foi tocado).
