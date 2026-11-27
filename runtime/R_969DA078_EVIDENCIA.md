# R_969DA078 — card t_969da078: quem escreve `[Player+0x140]` e `[Player+0x164]` (e por que a "falha do registro" nunca acontece)

Binários desta rodada: **`/tmp/bfh-chain12` `99f3606cc5636124bf15986bc44a4460`** (WF48A),
**`/tmp/bfh-chain13` `c691f9ae6d03455f483d88f4dabfe32b`** (WF48B) e **`/tmp/bfh-chain14`
`a6de7eb17fbbed8f72228592c0425fe5`** (WF48C, com `SPAWNTRY`). Partida: `chain11`
`eefc914c…` (do card anterior). `python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`**
(conferido DEPOIS das rodadas, INTACTO). `0x86012c` não foi patchado. 1 writer (`flock
/tmp/bfh_run.lock`), `NETOPIMPL_TXN=9`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, `mkdir -p` no GLDUMPDIR,
md5 por frame, host faults contados.

---

## 0. Resultado em uma linha

**As três perguntas do card foram fechadas por medição, e a premissa central caiu:**
`[Player+0x140]` **não é** ponteiro de PCO — é o **time** do jogador (escrito só pelo ctor, provado
trocando o team no `createPlayer`: team=1 ⇒ getter devolve 1). E `0x508e36` **não é** registro de
câmera: o objeto em `[0x116f62c]` (vt `0xd73b3c`) é **`hfe::dice::SquadManager`** (RTTI do próprio PE),
e o primeiro argumento de `0x508e36` é `[Player+0x164]` = **id de squad** com sentinela `-1`, não um
"campo não inicializado". Devolver 0 é o **comportamento correto** de um jogador sem squad.
Os dois writers existem, estão identificados, e **nenhum dos dois roda** na rodada do gate (medido: 0
chamadas). O gate (a)/(c) segue NÃO fechado, e a razão deixou de ser "campo faltando".

---

## 1. Quem escreve os dois campos (tarefa 1) — lift, por deslocamento

Busca por deslocamento em todo o lift (`/root/bfh-work/recomp/lift/gen-exe-F/fn_*.c`, comentários com
o endereço original), primeiro `0x164`, depois `0x140`, e depois o dono de cada write:

```
+0x164 (dword) no binario inteiro: 58 writes.  No raio do hfe::Player:
  006bfbcd  mov [esi+0x164], edi        (edi = -1)     <- CTOR
  006b71bb  mov [esi+0x164], edi        (arg)          <- SETTER 0x6b7179
  006b71cf  mov [esi+0x164], edi        (arg)          <- SETTER 0x6b7179 (outro ramo)
+0x140 (dword) no binario inteiro: 38 writes.  No raio do hfe::Player:
  006bfb70  mov [esi+0x140], eax        (eax = [ebp+8]) <- CTOR, UNICO writer
```

* **ctor `0x6bfa5d`** = `hfe::Player::Player(team)` — `[esi]=0xdf363c` em `0x6bfa9a` (vt do Player,
  conferido por RTTI). `[ebp+8]` é o **time**: o único argumento empilhado em `0x4f5501` é
  `push dword ptr [ebp+0x10]` do `createPlayer 0x4f5493`, e esse `[ebp+0x10]` é validado em
  `0x4f54a1..0x4f54c7` contra `PlayerManager->vt[0x20](team)` (se `team<0` ele varre 0,1,2… até um
  time válido). Ou seja **`[Player+0x140] = team`**.
* **setter `0x6b7179`** = slot **vt[0x104]** do Player (medido na vtable `0xdf363c` → `0x6b7179`):
  compara `[esi+0x164]` com o argumento (`0x6b7185`), publica um evento
  `[0x11df164]->vt[0x14](8, [esi+0x140], arg, 0.0f, 0)` (`0x6b7196..0x6b71b8`), grava
  `[esi+0x164]=arg` (`0x6b71bb`) e notifica `[0x1175788]->vt[0x38](player)` (`0x6b71ca`).
  **Não existe `call 0x6b7179` no binário inteiro** — só é alcançável por vtable.
* **quem chama esse setter pelo caminho de jogo**: `Player::applySpawnData 0x6b4751` (= vt[0x520] do
  Player, referência única em `0xdf3b5c`), que em `0x6b4769` faz `push dword ptr [edi+0x34]` (o id vem
  do struct de spawn) e em `0x6b4770` chama `vt[0x104]`. `applySpawnData` só é chamado em
  **`0x4e3f56`**, dentro de `0x4e3d86` = **`hfe::dice::GameServer` vt[0x20]** (vtable `0xd6c084`,
  RTTI conferido): o deserializador do evento de spawn (`0x4e3d90` SEH, `0x4e36fd` acha o Player,
  `0x4e3d9a mov esi,0xff`, struct `0x48` bytes em `0x4e3dec`, e no fim `vt[0x520](&spawnInfo)`).

### Tabela dos endereços (todos medidos no PE/RTTI, não por nome)

| endereço | o que é | evidência |
|---|---|---|
| `0xdf363c` | `hfe::dice::Player` (vtable) | RTTI `.?AVPlayer@hfe@dice@@` |
| `0xd73b3c` | **`hfe::dice::SquadManager`** (vtable do global `[0x116f62c]`) | RTTI `.?AVSquadManager@hfe@dice@@` |
| `0xd6c084` | `hfe::dice::GameServer` (vtable) | RTTI `.?AVGameServer@hfe@dice@@` |
| `0xe1eb3c` | `hfe::world::Camera` | RTTI `.?AVCamera@world@hfe@dice@@` |
| `0xde7f6c` | `hfe::dice::ClientConnection` | RTTI `.?AVClientConnection@hfe@dice@@` |
| `0x6c491a` | Player vt[0x60] → `mov eax,[ecx+0x140]` | getter do time |
| `0x6c49ff` | Player vt[0x108] → `mov eax,[ecx+0x164]` | getter do id de squad |
| `0x6b7179` | Player vt[0x104] → setter de `[+0x164]` | acima |
| `0x6b4751` | Player vt[0x520] `applySpawnData(info)` | acima |
| `0x4e3d86` | GameServer vt[0x20] (deserializador do spawn) | vtable `0xd6c084`, slot 8 |
| `0x508e36` | **SquadManager** vt[0x38] | vtable `0xd73b3c`, slot 14 |

## 2. Medições em roda (tarefas 1/2 do card)
Knobs novos (default OFF; sem env o binário se comporta como o `chain11`):
`WRFIELD=1` (patch em `0x6b7179`, `0x4e3d86`, `0x6b4751`), `CMREG=1` (patch em `0x508e36`),
`CMAP=1` (enumera o mapa interno do SquadManager pelas próprias funções do jogo, **rotulado como
diagnóstico**), `FPTEAM=<n>` (team do `createPlayer`).

### 2.1 `[+0x140]` é o TIME — premissa do card REFUTADA

```
WF48A (team=0, canonico):
[fp] createPlayer(0x4f5493, world=0x0000c3ea, name="POCHero", team=0) -> player=0x40aa8f00 vt=0x00df363c (hfe::Player!)
[wf] Player 0x40aa8f00 getter 0x6c491a([+0x140])=0x00000000 | getter 0x6c49ff([+0x164])=0xffffffff   (team pedida=0)

WF48B (FPTEAM=1):
[fp] createPlayer(0x4f5493, world=0x0000c3ea, name="POCHero", team=1) -> player=0x40aa8f00 vt=0x00df363c (hfe::Player!)
[wf] Player 0x40aa8f00 getter 0x6c491a([+0x140])=0x00000001 | getter 0x6c49ff([+0x164])=0xffffffff   (team pedida=1)
```

O valor de `[+0x140]` **acompanha o team** (0→0, 1→1). Não é "ponteiro do PCO": o campo nunca recebe
ponteiro nenhum, e 0 é um time válido.

### 2.2 A ordem dos argumentos do tal "registro" estava invertida (medido)

Wrapper do próprio `0x508e36` na chamada de `0x46667d` (WF48B, `CMREG=1`):

```
[cmreg] 0x508e36 #1 this(CM)=0x1cc147d0 arg1=0xffffffff arg2=0x00000000 arg3=0x00000001 ret=0x004666bd
[cmreg]   -> eax=0x00000000 (al=0)
```

`arg1 = 0xffffffff` = `[Player+0x164]` · `arg2 = 0` (variável do chamador) · `arg3 = 1` =
`[Player+0x140]` = time. O card (e o card anterior) diziam `vt[0x38]([+0x140], [+0x164])`; a pilha
mostra o contrário: **a chave é `[+0x164]` e o time é o terceiro argumento**.

### 2.3 Os dois writers NUNCA rodam na rodada do gate

```
grep -c "\[wf\] setControlObjectId|\[wf\] applySpawnData|\[wf\] spawn-deserializer"  -> 0   (WF48A e WF48B)
```

Zero chamadas de `0x6b7179`, `0x6b4751` e `0x4e3d86` em ~300 s de cliente. **Ponto exato onde não
rodam**: o deserializador do spawn, `GameServer::vt[0x20]` = `0x4e3d86` — o servidor (`R100_server.py`
com o `SCRIPT` do gate) nunca manda o evento de spawn/time-setup que o dispara. Consequência direta:
`[+0x164]` fica `-1` (valor do ctor) e `applySpawnData` nunca chega a `0x6b4770`.

### 2.4 O "registro que falha" é uma consulta ao SquadManager, e 0 é a resposta CERTA

`CMAP=1` enumera o mapa interno (chave dword em `this+8`, via `0x507bbc`) logo depois da chamada:

```
[cmap] CameraManager=0x1cc147d0 -- chaves do mapa A (dword) 0..0x40:
[cmap] total de pares (A,byte) nao-nulos = 0
```

O mapa está vazio porque o jogador local **não tem squad** (id `-1` é a sentinela, e nenhuma entrada
foi criada). `0x46667d` é um método de engine que consulta o SquadManager
`(squadId, byte, team)`; para um jogador sem squad ele retorna 0 e segue. **Não é o muro da câmera.**

### 2.5 Duas etiquetas do card anterior corrigidas (medido)

* `[0x116f62c]` **não** é `CameraManager`: vt `0xd73b3c` = RTTI **`hfe::dice::SquadManager`**
  (bate com o comentário antigo do `lp_cam_probe`, "dice.bf.ClientSquadManager", id `0xc48a`).
* `0x46667d` **não** é `Game::vt[0xc4]`: ele está no slot **vt[0xb8]** de três vtables
  (`0xd43fbc`, `0xd6bf44`, `0xd6fb64`; esta última é a do objeto em `[0x116e390]`).
  O slot `0xc4` dessa mesma vtable (`0xd6fb64+0xc4`) é **`0x466f30`**.
* Na rodada natural ele **não é chamado pelo jogo**: `[cmreg]` contou **1** única chamada a
  `0x508e36`, e ela vem do nosso próprio `FPCAM` (`ret=0x004666bd`, dentro de `0x46667d`). As
  chamadas de frame ao getter `0x6c49ff` têm `ret=0x004995c5`, outra função.

## 2.6 Cruzamento com o NETPROTO/EGAM/roster (tarefa 2 do card)

O cliente registra a tabela de handlers GM em **`f_008ed2aa`**, por `0x8e99fa(type, fn, this)` — lida
no lift, registro por registro:

```
type 3   (0x03) -> 0x8ebcac     type 9   (0x09) -> 0x8eb6d0   (TID 9 = "Received host hello"/join)
type 5   (0x05) -> 0x8eb82a     type 0xa (0x0a) -> 0x8ec5ea
type 6   (0x06) -> 0x8e75b8     type 0xe (0x0e) -> 0x8eb1c3
type 8   (0x08) -> 0x8eb0a1     type 0xf (0x0f) -> 0x8ec0c1
```

O `SCRIPT` do gate manda **exatamente 3, 5 e 9** (`0.5:3:REC, 1.0:5:REC, 1.5:9:80000000` + o
`ACCEPT` tipo 2 e o roster `ACCEPTROSTER=2` → `conn+0x218 = 2`). Ou seja: **todo tipo que o servidor
mandou tem handler registrado no cliente** — não houve mensagem descartada por "tipo desconhecido",
e o roster foi anunciado (2 elementos). O que o cliente **não** recebeu foi o **spawn** que transforma
uma entrada de roster em `hfe::Player` + objeto controlado: esse caminho não é um handler GM, é
`GameServer::vt[0x20] = 0x4e3d86` (fila de eventos do jogo), alimentado pelo lado servidor do
engine — e ele teve **0 chamadas** medidas (`WRFIELD`). Conclusão: o id que falta não é um pacote
recebido e descartado pelo cliente; é o evento de spawn que o servidor do `R100_server.py` nunca
emite (não há tipo de spawn no `SCRIPT`).

## 2.7 `SPAWNTRY`: o campo é preenchido pelo CÓDIGO DO JOGO (rodada WF48C)

Knob novo `SPAWNTRY=<id>`: chama o **aplicador de spawn do próprio jogo**
(`Player::applySpawnData 0x6b4751`) com um `SpawnInfo` de 0x60 bytes zerado e `[+0x34]=id`.
A invocação é sintética (**rotulada**), mas quem escreve o campo é o setter do jogo.

```
[wf] Player 0x40aaa3b0 getter 0x6c491a([+0x140])=0x00000000 | getter 0x6c49ff([+0x164])=0xffffffff
[spawntry] localPlayer=0x40aaa3b0 [+0x164] antes=0xffffffff | applySpawnData(0x6b4751) com info=0x05fee9a0 id=0
[wf] applySpawnData 0x6b4751 #1 this=0x40aaa3b0 info=0x05fee9a0 (+0x34(ctlId)=0x00000000 +0x38=0x00000000)
[wf] setControlObjectId 0x6b7179 #1 this=0x40aaa3b0 arg=0x00000000 (+0x140=0x00000000 +0x164=0xffffffff) ret=0x006b4776   <== E' O LOCAL PLAYER
[spawntry] ret=0x00000001 | [+0x164] depois=0x00000000  [+0x140]=0x00000000
```

Ou seja: **o write por `+0x164` roda, vem de `0x6b7179` com `ret=0x006b4776` (dentro de
`applySpawnData`, `0x6b4770`) e `this` = o jogador local**. O getter `0x6c49ff` passa de `0xffffffff`
para **`0x00000000`**. Cascata depois disso (mesma rodada):

```
[cm] Player.vt[0x108](0x6c49ff) #1 ... ret=0x004666b3 -> eax=0x00000000     (antes: 0xffffffff)
[cm] creator 0x46667d(this=0, arg1=0) -> eax=0x00000000                    (continua 0)
[cm] Player.vt[0x108](0x6c49ff) #2..#6 ... ret=0x004995c5 -> eax=0x00000000 (por frame)
[census] present 1040: draws=11 tris=332 | xform V=0 P=0 W=0
PNG 1cfe5fedfdc973ec464a528e0207898d
```

Leitura honesta: com `[+0x164]` **válido** (0, escrito pelo jogo) o `0x46667d` **continua devolvendo 0** —
porque o mapa do SquadManager não tem entrada para essa chave (nada a ver com câmera). E o frame
**continua sem matrizes**: o renderer nunca chama `SetTransform` de WORLD/VIEW/PROJECTION. O muro do
frame é outro (submissão do mundo), não estes dois campos.

## 3. O que NÃO foi feito (honesto)

* **Não** chamei `vt[0x38]` na mão como prova (o `CMREG` só observa a chamada que o `0x46667d` já faz;
  o `CMAP` só lê as tabelas pelas funções do jogo e está rotulado como diagnóstico).
* **Não** fechei o gate (c) — ver §4; o (a) só fecha com a invocação sintética do `SPAWNTRY`
  (`applySpawnData` chamado por nós, o **write** é do jogo).
* A identidade "id de squad" de `[+0x164]` é **inferida** de duas medidas (RTTI do dono da vtable +
  o único consumidor de engine ser o SquadManager com time como terceiro argumento); o binário não tem
  símbolo para o campo.

## 4. Gate

```
(a) [Player+0x140] != 0 e [+0x164] != 0xffffffff: PARCIAL (WF48C, SPAWNTRY=0 — invocação sintética)
     WF48A: 0x00000000 / 0xffffffff   (team=0, nada rodou)
     WF48B: 0x00000001 / 0xffffffff   (team=1 — o campo acompanha o time)
     WF48C: 0x00000000 / 0x00000000   (0xffffffff -> 0 escrito por 0x6b7179, ret=0x006b4776, this=localPlayer)
(b) 0x508e36 chamado com os args do Player: SIM nas 3 rodadas (ret=0x004666bd), al=0 — com
     [+0x164]=0 (WF48C) continua 0, porque o mapa do SquadManager nao tem a chave (nao e' camera)
(c) [census] V/P/W != 0 ou PNG novo: NAO
     [census] present 1040: draws=11 shader=0 ff=11 ui=10 lines=0 rt=0 tris=332 | xform V=0 P=0 W=0
     PNG frame_0900.png md5 1cfe5fedfdc973ec464a528e0207898d  (lista de exclusao)
     rc=124 (cliente vivo ate o timeout) nas duas rodadas
```

Host faults: **92 495** (WF48A) e **85 080** (WF48B) — mesma ordem da rodada anterior
(`/tmp/R8927F_client.log` = 179 629); o "baseline ~1508" do card está desatualizado para esta série.
Todos não-fatais neste runtime.

## 5. Próximo endereço (para o card seguinte)

1. A câmera que o render usa **não** é registrada pelo `0x46667d` — esse caminho é squad/HUD. O
   `hfe::world::Camera` criado por `CameraTemplate::vt[0x50]=0x74e45f` continua órfão; procurar quem
   liga a `Camera` ao render (`RenderView`/`RenderWorld`) e de onde o `[census]` lê `xform V/P/W`.
2. Se o objetivo for o spawn natural: `GameServer::vt[0x20]=0x4e3d86` é a porta — precisa de um
   datagrama de spawn/time-setup no `R100_server.py` (o `SCRIPT` atual não tem nenhum), e o struct de
   0x48 bytes montado em `0x4e3dec` diz o layout que o cliente espera.
3. `applySpawnData 0x6b4751` mostra o resto do layout: `[info+0x38]`→`vt[0x1cc]`, `[info+0x34]`→
   `vt[0x104]` (o id), `[info+0x10]`→`vt[0x340]`, `[info+0x54]`(byte)→`vt[0x378]`.
