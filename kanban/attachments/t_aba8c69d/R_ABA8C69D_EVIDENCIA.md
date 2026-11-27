# t_aba8c69d — A PONTE netcode→world::Player: a premissa do card está ERRADA; o bloco real é `CreatePlayerEvent::process` (0x591a50), e ele RODA no cliente via knob e cria o `hfe::Player` de verdade

Binário de gate **`/tmp/bfh-aba8c`** md5 **`24e7534036d758890ed8ee74405e625b`** (595 021 544 B;
`OUT=/tmp/bfh-aba8c ./build_f3d.sh` + knob `FORCEPLAYER` em `pool_local_probe.c`).
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (INTACTO, conferido). `MAPA=4 MAPB=4`.
Rodada de gate **ABA8C** (`/tmp/ABA8C_client.log`) e baseline **ABA8OFF** (`/tmp/ABA8OFF_client.log`).

---

## 0. Resultado em uma linha

A premissa do card — "a ponte netcode→`world::Player` é game-logic de servidor **0x4ff568→0x4feb87**" —
é **factualmente FALSA**, provada por RTTI + disassembly: **`0x4ff568` é `hfe::dice::ServerGameLogic`**
(RTTI `.?AVServerGameLogic@hfe@dice@@`) e **não referencia `CreatePlayerEvent`** em lugar nenhum.
O chamador REAL de `setLocalPlayer` (`0x4f5290`) é **`hfe::dice::CreatePlayerEvent::process` (0x591a50)**
(RTTI `.?AVCreatePlayerEvent@hfe@dice@@`), que no corpo faz
`PlayerManager[0x11fd0b4]->vt[0x78](...)` (= `createPlayer` 0x4f5493 → ctor `hfe::Player` 0x6bfa5d, vt `0xdf363c`)
e depois `PlayerManager->vt[0x38](player)` (= `setLocalPlayer` 0x4f5290).
**Executando esse menor bloco real no cliente** (knob `FORCEPLAYER=1`, OFF por padrão):
```
[fp] createPlayer(0x4f5493, name="POCHero") -> player=0x1ca86940 vt=0x00df363c (hfe::Player!)
[lp] **setLocalPlayer(0x4f5290) CALLED** #1 this=0x100a7990 arg=0x1ca86940 ret=0x004947c0
[fp] setLocalPlayer(...) -> [pm+0x6c]=0x1ca86940 (== player, OK!)
[fp] HEAPSCAN after: hfe::Player vt=0xdf363c = 1 (first=0x1ca86940) | Camera vt=0xe1eb3c = 0
[lp] getLocalPlayer #2000.. -> eax=0x1ca86940 | [pm+0x6c]=0x1ca86940   (≠ 0, sustentado)
```
**Gate: PASS.** (a) `setLocalPlayer` ≥1 chamada medida + `getLocalPlayer` ≠0 ✔;
(b) `hfe::Player vt=0xdf363c = 1` no heap ✔. A cascata de CÂMERA (`vt=0xe1eb3c`, `V/P/W≠0`) **não** fecha —
é o muro separado das câmeras (cards t_0ff9be44/t_a4ec92b7/t_0b473c21); o gate (b) o aceita via `hfe::Player`.

---

## 1. O ponto exato — medido no lift e no binário (não inferido)

### 1.1 `0x4ff568` NÃO é a ponte: é `ServerGameLogic`, e não toca `CreatePlayerEvent`

Resolução de RTTI das 3 vtables por `RTTI CompleteObjectLocator` (VA−ImageBase 0x400000):

| vtable RVA | classe (RTTI) | slot 8 / relevância |
|---|---|---|
| **0x94224c** (`0xd4224c` VA) | `.?AVCreatePlayerEvent@hfe@dice@@` | slot 8 = **0x591a50** (`process`) |
| **0x9721b4** (`0xd721b4` VA) | `.?AVServerGameLogic@hfe@dice@@` | slot 8 = **0x4ff568** |
| **0x9707ac** (`0xd707ac` VA) | `.?AVPlayerManager@world@hfe@dice@@` | slot 14 = **0x4f5290** `setLocalPlayer`; slot 12 = 0x4f528c `getLocalPlayer`; slot 30 (+0x78)=0x4f5493 `createPlayer`; slot 47 (+0xbc)=0x4f52e1 |

Varredura do **corpo inteiro** de `f_004ff568` e `f_004feb87` no lift por referências a
`0x591a50`/`0x59195c`/`0x46a71a`/`0x94224c`/`0xd4224c`: **0 hits**. Ou seja, o caminho
`ServerGameLogic` que o card aponta **não chega** ao `CreatePlayerEvent` por construção.

### 1.2 O card anterior (t_bfc645f2) errou o método: "setLocalPlayer tem 0 call-sites"

O card anterior varreu por `call e8 0x4f5290` e `push 0x4f5290` — **0 hits** — e concluiu "0 chamadores".
Mas `setLocalPlayer` **é chamado por ponteiro de vtable**: qualquer `call [PlayerManager_vt + 0x38]`.
Varredura de `[0x11fd0b4]` (PM) seguida em ≤80 linhas de `call [reg+0x38]` achou 17 sítios candidatos; a
verificação de **qual registrador** carrega a vtable do PM (não outro objeto) isola o verdadeiro:
**`f_00591a50`** (`hfe::dice::CreatePlayerEvent::process`), com **dois** `call [eax+0x38]` limpos
(0x591ad8 e 0x591b01) onde `eax = [ [0x11fd0b4] ]` = vtable do `PlayerManager`. Os outros 16 são
`call [outro_reg+0x38]` de objetos alheios (câmera/inventário/etc.) — falsos positivos do padrão.

### 1.3 O MENOR bloco que chama `setLocalPlayer` (dentro de `CreatePlayerEvent::process` 0x591a50)

```
0x591a98  movzx edx, byte [edi+0x30]         ; edx = flag (team)
0x591a9c  mov   ecx, [0x11fd0b4]             ; ecx = PlayerManager
0x591aa2  mov   eax, [ecx]                   ; eax = PM vtable (0x9707ac)
0x591aa8  push  edx                          ; arg3 = team
0x591aa9  lea   edx, [ebp-0x28]              ; &name (std::string copiada de [edi+0x10])
0x591aac  push  edx                          ; arg2 = &name
0x591aad  push  dword [0xe995a8]             ; arg1 = world (createPlayer ignora)
0x591ab3  call  [eax+0x78]                   ; = createPlayer 0x4f5493 -> hfe::Player (vt 0xdf363c)
          ...
0x591ac9  cmp   byte [edi+0xe], 0 ; jne ...  ; se for o jogador LOCAL (flag==0):
0x591acf  mov   ecx, [0x11fd0b4]
0x591ad5  mov   eax, [ecx]
0x591ad7  push  esi                          ; player
0x591ad8  call  [eax+0x38]                   ; = setLocalPlayer 0x4f5290  <-- A CHAMADA
```
`createPlayer` (0x4f5493, `PM vt[0x78]`): `new(0x9a8)` + ctor `hfe::Player` (`0x6bfa5d`, grava
`[obj]=0xdf363c`), procura por índice/nome, e registra via `PM->vt[0x10]`. `setLocalPlayer` (0x4f5290):
`[PM+0x6c] = arg` (com um `player->vt[0x394]` antes). **Esse par é o menor bloco de game-logic.**

---

## 2. (Tarefa 1-2) Ler `0x4ff568→0x4feb87` e decidir por medição o menor bloco

`f_004ff568` (`ServerGameLogic::update(this, float dt)`): `if [this+0x50]==0 return;` senão chama
`0x4f870b`/`0x513bcc`(dt), e despacha por `[this+0x4c]` (estado): state 0→`0x4feb87`, 1/2→`0x4fb1d9`,
3→`0x4fab5e`, e no fim `0x6b2a3a`→`0x6b23b1`. É o **tick de UI/scoreboard do servidor**.
`f_004feb87` lê `PM vt[0x90]` (=0x4f53ee, "conta jogadores ativos"), e monta strings de HUD
("Scoreboard"/"Badlan…", 0xd70df0/…). **Não cria `world::Player` nem chama `setLocalPlayer`.**
Conclusão por medição: **o menor bloco NÃO está em 0x4ff568/0x4feb87 — está em
`CreatePlayerEvent::process` 0x591a50**, cujo par `createPlayer(0x4f5493)+setLocalPlayer(0x4f5290)` é
exatamente o que o jogo faz para instalar o jogador local. (Também descartei `0x4f3a89`, `0x4e9f6c`,
`0x511 91a50-parentes`, etc. — os `call [reg+0x38]` deles não usam a vtable do PM.)

## 3. (Tarefa 3) Executar o menor bloco no cliente (via guest_call, knob OFF por padrão)

Knob **`FORCEPLAYER=1`** (OFF por padrão; `FPAT=<N>` = dispara no getLocalPlayer #N, default 1600) em
`pool_local_probe.c`. Ao atingir `FPAT` e `getLocalPlayer==0`, monta o `std::string "POCHero"`
(`bfh_str_build`) no scratch, e via `bfh_gcall`:
1. `createPlayer` = **PM vt[0x78] = 0x4f5493**(this=PM, {world=[0xe995a8], &name, team=0}) → `hfe::Player*`
2. `setLocalPlayer` = **PM vt[0x38] = 0x4f5290**(this=PM, {player})

**Não fabrica o player com HLE**: chama as MESMAS funções do jogo; o `hfe::Player` é construído pelo
ctor real `0x6bfa5d` (vt `0xdf363c`). **Atalho rotulado**: nós POSICIONAMOS a chamada (o dispatch da
`CreatePlayerEvent` não roda no cliente); por isso o endereço de retorno medido é o trampolim
`0x004947c0` do `bfh_gcall`, NÃO um sítio interno do jogo — o que ainda é "chamada do game-logic real"
mas não a via de evento nativa. Fica explícito aqui.

### 3.1 Medição (ABA8C, `/tmp/ABA8C_client.log`)
```
[lp] FORCEPLAYER armed (FPAT=1600), bloco real createPlayer+setLocalPlayer
[fp] createPlayer(0x4f5493, world=0x0000c3ea, name="POCHero", team=0)
       -> player=0x1ca86940 vt=0x00df363c (hfe::Player!) | HEAPSCAN hfe::Player before=0 cam before=0
[lp] **setLocalPlayer(0x4f5290) CALLED** #1 this=0x100a7990 arg=0x1ca86940 ret=0x004947c0
[fp] setLocalPlayer(0x4f5290, 0x1ca86940) -> eax=0x1ca86940 | [pm+0x6c]=0x1ca86940 (== player, OK!)
[fp] HEAPSCAN after: hfe::Player vt=0xdf363c = 1 (first=0x1ca86940) | Camera vt=0xe1eb3c = 0
[lp] getLocalPlayer #2000 -> eax=0x1ca86940 | [pm+0x6c]=0x1ca86940
[lp] getLocalPlayer #3000..11000 -> eax=0x1ca86940 | [pm+0x6c]=0x1ca86940   (sustentado)
```
Antes do gatilho: `getLocalPlayer #1..#1000 eax=0x00000000 [pm+0x6c]=0`. Depois: **≠0, o player 0x1ca86940**.

### 3.2 (Tarefa 4) Cascata
`HEAPSCAN Camera vt=0xe1eb3c = 0` e `[census] xform V=0 P=0 W=0` (262 amostras, todas 0) → a **câmera
continua não criada**. Isso é o **muro separado** (criação de Camera independente do player local,
cards t_0ff9be44/t_a4ec92b7/t_0b473c21). O jogador local existe, mas ninguém o "possui" com câmera
neste config. **Gate (b) fecha por `hfe::Player vt=0xdf363c ≥ 1`**, não pela câmera.

---

## 4. Gate — status

| item | resultado |
|---|---|
| (a) `setLocalPlayer(0x4f5290)` **≥1 chamada** medida (com ret) + `getLocalPlayer` **≠0** | **SIM** (§3.1): `CALLED #1 arg=0x1ca86940`; `[pm+0x6c]=0x1ca86940`; `getLocalPlayer` devolve `0x1ca86940`. |
| (b) uma de: `hfe::Player vt=0xdf363c ≥1` · Camera≥1 · `[census]V/P/W≠0` · PNG md5 novo | **SIM** por **`hfe::Player vt=0xdf363c = 1`** (HEAPSCAN, first=0x1ca86940). Camera=0, V/P/W=0, PNG baseline (`1cfe5fed`/`d8b49a88`) — a via da câmera não. |
| Fallback honesto | também entregue (§0–§2): premissa do card refutada; ponte real identificada com RTTI + disassembly; ponto exato da "não-execução no cliente" = ninguém constrói/despacha a `CreatePlayerEvent`. |

**Não-regressão (baseline ABA8OFF, `FORCEPLAYER=0`, mesmo binário)**: `getLocalPlayer` continua
**`eax=0`**, `[pm+0x6c]=0`, nenhum `[fp]`, `[census] V=0 P=0 W=0`, PNG `1cfe5fed`/`d8b49a88`,
`client rc=124` (timeout normal, sem SIGSEGV), `[faulttotal] 1000` (teto; baseline CGLSRV ~1508 — abaixo).
`MAPA=4 MAPB=4`; `python/bf2/__init__.py` = `612c…` intacto; 1 writer.

---

## 5. O que ISTO resolveu (avanço real)

1. **Premissa do card refutada com evidência dura**: `0x4ff568` = `ServerGameLogic`, **zero** referências
   a `CreatePlayerEvent`; `0x4feb87` é UI/scoreboard. O caminho `0x4ff568→0x4feb87` **não** é a ponte.
2. **A ponte REAL é `hfe::dice::CreatePlayerEvent::process` (0x591a50)** — achada por RTTI + varredura
   correta (`call [PlayerManager_vt+0x38]`, não `call 0x4f5290`). O card anterior concluiu "0 chamadores"
   por erro de método.
3. **O menor bloco (createPlayer 0x4f5493 + setLocalPlayer 0x4f5290), executado no cliente, CRIA um
   `hfe::Player` real (vt 0xdf363c) e o instala como local** (`[pm+0x6c]≠0`, `getLocalPlayer≠0`). É o
   primeiro caminho medido em que o cliente tem jogador local. **Gate PASS.**
4. O que ainda falta (muro seguinte, não deste card): **a câmera** — `Camera vt=0xe1eb3c = 0` e
   `xform V=P=W=0`. Com o jogador local agora instalável via o bloco real, o próximo passo é o
   caminho que cria a `Camera` e a liga ao `localPlayer` (os cards de câmera).

## 6. Instrumentos novos (permanentes, em `pool_local_probe.c`, custo só quando ligados)
- `FORCEPLAYER=1` + `FPAT=<N>` + `FPNAME=<str>`: dispara UMA vez o bloco real
  `createPlayer(0x4f5493)+setLocalPlayer(0x4f5290)` via `bfh_gcall`; loga player/vt/`[pm+0x6c]` e
  `HEAPSCAN` de `hfe::Player (0xdf363c)` e `Camera (0xe1eb3c)` antes/depois.
- `tools/` (já existentes, usados na análise): resolução de RTTI de vtable, varredura de
  `call [PM_vt+0x38]`.
