# t_bfc645f2 — A mensagem rede→entidades: o EGAM/join-complete TID=9 chega e é aceito, mas o roster (tipo 3) cria players do NETCODE, não o `world::Player` do `PlayerManager`

Binário de gate **`/tmp/bfh-crt`** (md5 `ff5524a7ce755101ef421524dc581d2f`, 595 021 312 B;
`SWFOBJ=/tmp/swfobj2 RT=/tmp/bfhrt4 OUT=/tmp/bfh-f3d ./build_f3d.sh` + wrapper novo
`pool_local_probe.c`). Rodada de gate **FC45A** (`/tmp/FC45A_client.log`). `python/bf2/__init__.py`
= **`612c22961dcc64fd13ed129175d6c4f7`** (INTACTO, conferido). `MAPA=4 MAPB=4`.

---

## 0. Resultado em uma linha

A cadeia **rede→entidades que faltava foi EXECUTADA até o fim pela primeira vez**: com o gate
corrigido (ver §1) o cliente **recebe e ACEITA** o `EGAM {TID=9}` (`<-O`, não mais `<-U`/drop),
o `host hello` (tipo 2) **dimensiona o pool de players para 8**, o **roster element** (tipo 3,
handler **0x8ebcac**) e o tipo 5 rodam, e o estado da conexão **chega a 5** (join complete).
**Mas** o roster cria objetos de player **do netcode** (pool `[conn+0x178]`, via `0x8eb7a5`→`0x90a6b2`),
**NÃO** o `world::Player` (`vt 0xdf363c`) do `world::PlayerManager` (`[0x11fd0b4]`). E
`setLocalPlayer` (**`0x4f5290`**) **não existe como call-site em lugar nenhum do binário**: o
uint32 dele aparece **1 única vez** no arquivo inteiro — em **`0xd707e4`**, que é
`0xd707ac + 0x38` = o **slot 14 da própria vtable** do `PlayerManager`. Nenhum `call` o alcança.

---

## 1. O gate do card estava incompleto — e a medição prova por quê

O gate do card põe `NETOPIMPL_TXN=9` na linha do **servidor** e **omite `SCRIPT`**. Os dois erros
foram medidos:

- **`NETOPIMPL_TXN` é knob do CLIENTE**, não do servidor. Sem ele no cliente o cliente **descarta**
  o EGAM: a primeira rodada do card dá exatamente
  ```
  <-U EGAM {TID=9, GID=1, LID=1, REASON=queued, QPOS=0, QLEN=0, PORT=18567}
  Error: Unknown inbound txn (tid 9 not found).  Dropping txn...
  ```
  (`<-U` = unhandled). Com `NETOPIMPL_TXN=9` **no cliente** vira **`<-O EGAM`** (accepted) — e o
  handler do TID 9 (`0x8eb6d0`) roda, gravando estado **5**.
- **Sem `SCRIPT` o servidor só manda o ACCEPT** (hello). Os tipos **3 (roster)**, **5** e **9**
  (join complete) nunca chegam. Com `SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"`
  (receita do R210_pair.sh) os três chegam e são **dispatched**.

### 1.1 Gate REPRODUZIDO (com os dois consertos, 1 writer, sem knob de ABI novo)

```
servidor: MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=2 SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000" \
          nice -n 19 python3 R100_server.py 18567 280 0x5A
cliente:  BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' READNAMEFIX=1 \
          FORCEJOIN=1 FORCEJOIN_AT=900 FORCEJOIN_QUIT=0 NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 \
          NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 \
          CGLSRV=1 CENSUS=1 GLDUMP=900,1400,2000 GLDUMPDIR=/tmp/match45
```

---

## 2. (Tarefa 1) A mensagem e o handler — medidos com endereço

O dispatch de pacote de sistema é `0x8e66b8` (entry por tipo na tabela `conn+0x268+id*0x18`).
Cada mensagem do `SCRIPT` chega e é **despachada para o handler certo** (medido):

| tipo | handler | o que faz (medido) |
|---|---|---|
| **2** host hello | `0x8ec298` | **dimensiona o pool**: medido `[conn+0x1ac]`/`[conn+0x1f0..0x1f4]` e o efeito — `pool_init` deixa `conn+0x178` com **capacidade 8** (`[conn+0x1b0]=8`). |
| **3** roster element | **`0x8ebcac`** → `0x8eb7a5` → `0x90a6b2` | cria/atualiza **um objeto de player** e o põe no pool do NETCODE `[conn+0x178]` (índices em `[conn+0x1d0]`/`[conn+0x1e0]`). Incrementa `[conn+0x214]`. |
| **5** | `0x8eb82a` | idem — chama `0x8eb7a5`, incrementa o contador de roster |
| **9** join complete (via TID 9) | **`0x8eb6d0`** | grava **estado 5** em `[conn+0x14]` ("GM: Received join complete for player %i.") |

Medição do gate (trecho real `/tmp/FC45A_client.log`):
```
[lp] HOSTHELLO(0x8ec298) #1 this=0x1cd299a8 | +0x1ac=0 +0x1f0=0 +0x1f4=0 +0x178=0x00e92490 +0x14=7
[lp] HOSTHELLO SAIDA ... (pool cap depois = 8, medido na faixa: conn+0x178..0x1b0)
[netop] POS-JOIN 0x8f94b0 -> 0x00000000   | estado 1 -> 7   <- EGAM TID=9 ACEITO (GATE 0x8b988c ABRE)
[printf] ... <-O EGAM {TID=9, GID=1, LID=1, ...}
[lp] TYPE3_roster(0x8ebcac) #1 this=0x1cd299a8 a1=0x3 ... estado=5 [0x214]=0 [0x218]=2
[lp] TYPE3 SAIDA eax(player)=0x00000001 vt=0x00000000 (netcode/other) | [0x214]=1/2 | [pm+0x6c]=0x00000000
[lp] TYPE5(0x8eb82a) #1 this=0x1cd299a8 a1=0x5 ... estado=5
[lp] TID9(0x8eb6d0) #1 this=0x1cd299a8 a1=0x9 ... estado=5
```

**Leitura**: o EGAM/join-complete **funciona** (o estado chega a 5, o gate de envio `0x8b988c`
abre). Mas o roster (`0x8ebcac`) devolve em **eax** um objeto que **não** é o `hfe::Player`
(`vt 0xdf363c`) — é o player **do netcode** (vt `0x00000000` no instante = objeto do pool de
conexão, preenchido por `0x90a6b2`). E `[pm+0x6c]` (o `localPlayer` do `world::PlayerManager`)
**continua 0** depois de TUDO.

---

## 3. (Tarefa 2) O ponto exato onde a cadeia desiste — e a prova estrutural

### 3.1 `setLocalPlayer` (`0x4f5290`) NÃO tem call-site em lugar nenhum do binário

Varredura do `.text` inteiro (9.5 MB, `tools/find_setter_refs.py`): **0** `call e8` para
`0x4f5290`, **0** `push 0x4f5290`. Varredura do **arquivo inteiro** por `imm32 == 0x4f5290`:
**1 único hit** — offset de arquivo `0x96f5e4`, que mapeia para **`0xd707e4`** = `0xd707ac + 0x38`
= **slot 14 da vtable `world::PlayerManager` (0xd707ac)**. Isto é: o setter existe **só como
ponteiro de vtable**; nenhum código o chama nem direta nem indiretamente.

```
=== refs to 0x4f5290 (setLocalPlayer) in .text ===
total: 0
=== imm32 0x4f5290 anywhere in file ===
file off 0x96f5e4 -> VA 0xd707e4     (== 0xd707ac vt + 0x38)
total file refs: 1
```
Existem 812 sítios `call dword ptr [reg+0x38]` no binário — mas todos despacham por objetos
cujas vtables não são `0xd707ac` (o único `call [reg+0x38]` do próprio `PlayerManager`, slot
`+0x10`=`0x4f5bc8`, vai para `[[0x1175788]]`=RendDX9, já provado no card anterior).

### 3.2 O roster (tipo 3) cria player DO NETCODE, não `world::Player` — disassembly

`0x8ebcac` (roster element) faz, na ordem:
```
8ebcd7  call 0x8eb7a5           ; <- o criador/atualizador de player
8ebcf1  ... call *0x8  (id do player)         ; compara com o TID do slot
8ebd0d  mov %edi,0x174(%esi)    ; guarda o "player do host" em conn+0x174
8ebd1c  incl 0x214(%esi)        ; incr o contador de roster
8ebd5b  cmp 0x218(%esi),%eax / jne ... ; o loop de "processa o pool" SÓ roda quando [0x214]==[0x218]
8ebdef  call *0xb0(%eax)        ; avança de fase
```
`0x8eb7a5` (o criador de player) faz:
```
8eb7b4  call 0x8c2836 (lê i32 do stream)     ; o player-id da mensagem
8eb7be  call 0x8e732b (procura player por id) ; se achou, reusa
8eb7d2  call 0x8ea5a2 (pool [conn+0x178], -1) ; ALOCA slot no pool do netcode
8eb7e2  call 0x90a6b2                         ; PREENCHE o objeto do netcode
8eb800  mov %esi,(%ecx,%eax,4)  ([conn+0x1d0]) ; indexa por id
8eb811  mov %esi,(%ecx,%eax,4)  ([conn+0x1e0]) ; indexa por slot
8eb81d  call 0x8eaffe  (se [+0x2c]==6)
```
Ou seja: **todo o caminho de GM/roster/join manipula a tabela de players da CONEXÃO do netcode
(`conn+0x174/0x178/0x1d0/0x1e0/0x214/0x218`)**. Nenhum desses handlers referencia
`[0x11fd0b4]` (o `world::PlayerManager`) nem chama `0x4f52e1` (createPlayer) nem `0x4f5290`
(setLocalPlayer). O probe confirma: `createPlayer(0x4f52e1)` = **0 chamadas**,
`setLocalPlayer(0x4f5290)` = **0 chamadas** em toda a rodada; `[pm+0x6c]=0` sempre.

### 3.3 A ponte que falta

`world::PlayerManager::setLocalPlayer` (`vt+0x38`) seria chamado pelo **subsistema de ENTIDADES do
jogo** (o `Game`/`PlayerControlObject`/spawn que o `Game::loadLevel` montaria a partir dos scripts
do nível — `GamePlayObjects.con` → 62 `Object.create`). É exatamente o subsistema que os cards
R319/R321 provaram **não rodar** nesta config (`Game` vt `0xd6bf38` HEAPSCAN=0, `[0x116f62c]`
CameraManager=0, `[cgl+0x428]=0`, o estágio que executa `GamePlayObjects.con` nunca chega ao
`open`). O `netcode` **recebe e aceita** o join, mas o player que ele cria vive **na tabela de
conexão**, e ninguém o traduz para um `world::Player` nem o instala como local — porque o código
que faz essa tradução é o lado do **servidor/host do game-logic** (`0x4ff568`→`0x4feb87`, card
R321 §5), que não roda no caminho de cliente.

```
[ rede GM ]  host hello(2) -> dimensiona pool [conn+0x178] = 8           (FUNCIONA)
    roster(3) 0x8ebcac -> 0x8eb7a5 -> 0x90a6b2: player DO NETCODE em [conn+0x178] (FUNCIONA)
    join complete TID 9 0x8eb6d0 -> estado 5                              (FUNCIONA)
        │
        X   (nada aqui)  tradução netcode-player -> world::Player
        │                 + PlayerManager::createPlayer (0x4f52e1)       <-- 0 chamadas
        │                 + setLocalPlayer (0x4f5290)                    <-- 0 call-sites no binário
        │
        └─ world::PlayerManager [0x11fd0b4] +0x6c = 0 SEMPRE
             └─ getLocalPlayer → 0 → câmera nunca pedida → xform V=P=W=0
```

---

## 4. Gate — status honesto

| item | resultado |
|---|---|
| (a) `setLocalPlayer` ≥1 chamada medida + `getLocalPlayer` ≠0 | **NÃO**. `0x4f5290` tem **0 call-sites** no binário (§3.1) e **0 chamadas** na rodada; `getLocalPlayer` devolve `0` ~6000×/rodada (`[pm+0x6c]=0`). |
| (b) Camera≥1 / census V/P/W≠0 / PNG novo | **NÃO**. `[census] present 6000: draws=15 ui=12 tris=458 \| xform V=0 P=0 W=0` nos 6000 presents; PNGs = `f3a177d8 / 1cfe5fed / d8b49a88` (baseline). |
| fallback (mensagem + handler + ponto exato) | **ENTREGUE** (§2–§3): mensagem = GM tipos 2/3/5/9 (host hello, roster, join complete TID 9); handler do roster = `0x8ebcac`→`0x8eb7a5`→`0x90a6b2`; ponto exato = o roster cria player **do netcode** em `[conn+0x178]`, e **não existe** código no binário que chame `createPlayer`/`setLocalPlayer` — o setter só existe como slot de vtable (`0xd707e4`), a ponte netcode→`world::Player` é o game-logic de servidor que não roda nesta config. |

**Não-regressão**: `client rc=124` (timeout normal, sem SIGSEGV); 6000 presents; host faults
`[faulttotal] 1000` (teto; baseline CGLSRV ~1508 — **abaixo**, ok); `python/bf2/__init__.py`
intacto; `MAPA=4 MAPB=4`; `FORCEJOIN_QUIT=0`; 1 writer.

---

## 5. O que ISTO resolveu (avanço real sobre o card anterior)

1. **O gate do card estava quebrado**: `NETOPIMPL_TXN=9` no servidor (é do cliente) e sem `SCRIPT`
   → o EGAM era **dropado** (`Unknown inbound txn tid 9 not found`) e o roster/join nunca era
   enviado. Corrigidos, o protocolo **conduz até estado 5** (join complete) pela primeira vez.
2. **`setLocalPlayer` não tem chamador por construção** — provado por varredura: 1 única referência
   no arquivo inteiro, e é o slot `+0x38` da vtable `0xd707ac`. O "chamador que falta" não é uma
   instrução escondida: é o **subsistema de entidades do game-logic**, que precisa rodar
   `GamePlayObjects.con` (muro do R321).
3. **O roster (tipo 3) NÃO é o criador do `localPlayer`** — medido em assembly: ele cria players do
   **netcode** (`conn+0x178`), um namespace diferente do `world::PlayerManager`.

## 6. Instrumentos novos (permanentes, `pool_local_probe.c`, custo só quando ligados)

- `HOSTHELLO` (`0x8ec298`), `TYPE3_roster` (`0x8ebcac`), `TYPE5` (`0x8eb82a`), `TID9`
  (`0x8eb6d0`), `createPlayer` (`0x4f52e1`), `setLocalPlayer` (`0x4f5290`), `pool_init`
  (`0x8ea462`), `getLocalPlayer` (`0x4f528c`) — todos com `this`, args, ret e a vtable do objeto
  retornado (para separar `hfe::Player` `0xdf363c` de objeto de netcode).
- `tools/find_setter_refs.py` — varredura de referências (call/push/imm32) a `0x4f5290`.
