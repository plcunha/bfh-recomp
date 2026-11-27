# R81 — o `0x787765` **roda** (o GTRACE só não o vê) e o send para em **`[conn+0x164] == 0`**; o `TID=9` é dropado pela **tabela de TXN**, não pelo layout do texto

Card `t_0c179675`. Binário **`/tmp/bfh-crt` md5 `0efc8c265862af4397c4333423be4d31`**
(= R80 `5ae3e66b…` + 3 instrumentações novas, **todas OFF por padrão**).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto nos 5 caminhos**
(game, game-full, analysis, recomp/bin, bottleship-games/bfh).
Baseline com knobs OFF (`/tmp/R81_base3.log`, `/tmp/R81_base4.log`): **exit 0**, **32**
`host fault`, 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, **0 `[nc]`** — e
**0** linhas de `[send]`/`[txndbg]`/`[netop]`. (Uma rodada deu 33 `host fault`:
esse contador varia com timing; 3 de 4 rodadas em 32, exit 0 e 0 `[missing]` em todas.)
`linkholes`: **99 símbolos, conjunto idêntico ao R78** (`diff` de `.holes` e
`.holes.module` vazio) — o hook novo de símbolo não abriu buraco.

> **Resultado em uma linha:** `NetClient::send` **não** estava sem rodar — `0x787765` é o
> *accessor do gate* e roda 4× por rodada (o lift chama `sub_00787765` **direto** de
> `0x7877d8`, então `dispatch_patch`/GTRACE nunca o viam). O send de verdade (`0x7877d1`,
> adapter vt+8) roda e o gate devolve a conexão; mas com `[conn+0x18] == 0` ele vai por
> `conn->vt[0x34]` → `conn->vt[0xac]` = `0x8e5aae`, que exige **`[conn+0x164]`** (o
> transporte criado por `0x8edcc7`, "GM: Making host connection.") e devolve **0 sem I/O**
> quando ele é nulo. E o `TID=9` não chega em `0x8eb6d0` porque o texto é lido **certo**
> (`<-U EGAM {TID=9,…}`) mas a **tabela de TXN** do runner só tem o id 1 (o primeiro
> request do cliente): "Unknown inbound txn (tid 9 not found). Dropping txn…". O handler
> id 9 → `0x8eb6d0` existe e foi medido na **tabela de handlers do conn8**, que só é
> consultada pelo **dispatch de pacote de sistema** — alimentado pelo recv do transporte.

---

## 1. Item 1a — `0x787765` **é chamado** (o "0×" do R80 era cegueira do GTRACE)

Prova estática: o shard que contém o corpo tem o call-site liftado como **chamada C
direta**, não como dispatch:

```
gen/all2/shard_0001.c:40952:   PUSH32(0x7877ddu); sub_00787765(c);
```

`dispatch_patch(0x787765, …)` troca o ponteiro em `g_dtab`, mas esse call-site não passa
por lá. O R80 portanto **não podia** ver `0x787765` com GTRACE.

Prova dinâmica: `build_f3d.sh` agora faz `objcopy --redefine-sym
sub_00787765=sub_00787765_lifted` em `shard_0063.o` e `win32_ext.c` ocupa o nome com um
wrapper que só conta (`NETCHAIN=1` imprime; sem ele é passagem pura). Rodada
`/tmp/R76_r81a_client.log` (`NETOPIMPL=9 NETPUMP=4 NCDBG=1 NETCHAIN=1`):

```
[send] 0x787765 ENTRADA #1 ret=0x007877dd | hub=0x10b96820 [hub+0xb8]=0x10bb4ce0 (B[2]/GM)
       | B2 vt=0x00e8c6d0 vt[0x34]=0x008ba16d | [B2+0x1e8]=0x10bb5a58
[send] 0x787765 SAIDA   #1 eax=0x10bb5a58 (o gate 0x8b988c)
… #2, #3, #4 idem (4 chamadas, todas devolvendo a conexão ABERTA)
```

`ret=0x007877dd` é exatamente o valor que o GTRACE já mostrava para o gate: é o endereço
de retorno de `0x7877d1` (o `call 0x787765` de `0x7877d8`) no topo da pilha guest.

Semântica de `0x787765` (desmonte + medição): **não é o send** — é "pegar a conexão
pronta":

```
0x787765  call 0x7875dc                 ; getBackend (singleton 0x11d56bc)
0x78776a  call 0x8b0ef5                 ; eax = [0x11fcce0] (hub/transporte)
0x78776f  mov edx,[eax]; call [edx+0x34] ; vt[0x34] = 0x8c9be6 = [hub+0xb8] = B[2] = GM
0x787776  test eax,eax; je ret
0x78777b  jmp [[eax]]+0x24               ; vt[0x24] do B[2] = 0x8b988c = O GATE
```

Ou seja: o gate que o R80 viu abrir (`ret=0x7877dd`) era chamado **por esta função**.

## 2. Item 1b — o bloqueio seguinte: **`[conn+0x164] == 0`** (o transporte do jogo)

O **send de verdade** é `0x7877d1` (adapter vt+8, alvo de `0x82b9cb` no montador de
pacote). Ele roda 8–12× por rodada (`[nc] SEND target=0x007877d1`). Caminho medido
(`GTRACE=0x8e9e3b,0x8e9eb3,0x8e5aae,0x8e736f,0x8e9f2a`, `/tmp/R76_r80b_client.log`):

```
[nc] SEND target=0x007877d1 … buf=0x10b85080 len=78        ; 1o send: buffer VÁLIDO
[nc] SEND caminho: gm=0x10bb4ce0 conn8=0x10bb5a58 estado=7 [conn+0x18]=0
     [+0xc4]=0 | GATE=0x10bb5a58 | raw=0x10bb5a50 [+0x164](transporte)=0x00000000
[gt]> 008e9e3b ret=007877f3 …   [gt]< 008e9e3b eax=00e92700   ; al=0 -> [conn+0x18]==0
[gt]> 008e9eb3 ret=00787828 a1=10b85080 a2=0000004e …          ; conn vt[0x34]
[gt] > 008e5aae ret=008e9ecf …                                  ; conn vt[0xac]
[gt]    > 008e9e3b (de novo, dentro de 0x8e5aae)
[gt]  < 008e5aae eax=00000000        ; [conn+0x164]==0 -> devolve 0, sem I/O
[gt] < 008e9eb3 eax=00000000
[nc] SEND -> eax=0x00000001          ; o 1 é CONSTANTE de 0x7877d1, não sucesso
```

Desmonte que explica cada passo:

```
0x7877f0  call [conn.vt+0x44] = 0x8e9e3b = mov al,[ecx+0x18]; ret
0x787804  je 0x787828               ; al==0 -> NÃO usa canal
0x787814  call [conn.vt+0x34] = 0x8e9eb3(conn,buf,len,0,1)
0x8e9eb3  call [conn.vt+0xac] = 0x8e5aae(6 args)
0x8e5aae  call [conn.vt+0x44]  ; de novo
0x8e5acb  cmp [conn+0x164],0   ; o TRANSPORTE
0x8e5acd  je 0x8e5b12          ; == 0 -> return 0 (nada sai)
0x8e5adf  call [[conn+0x164]].vt[0x10](buf,len,0,0,1)  ; o envio real
```

Quem **cria** `[conn+0x164]`: **`0x8edcc7`** — a função que imprime
"GM: Making host connection." (string `0xe92e28`). Ela pega `[conn+0xc]` (GM),
`[gm+0x94]` (driver), `driver->vt[0x10]` (a factory), a porta de `0x8e5452`
(`0x1771`/`0x1772` conforme `[conn+0x9c]`) e grava o objeto em `[conn+0x164]`;
depois registra os callbacks `0x8eaf51/0x8e5807/0x8ed6fa/0x8e9534`. Só é chamada de
**`0x8edefa`** e **`0x8ee81c`**.

`0x8ee81c` está no handler **`0x8ee75f`** (mensagem de conexão recebida): grava
`[conn+0xc8]`/`[conn+0xcc]`, `[conn+0xc4]` = **player id**, o texto em `[conn+0x150]`,
e faz a transição **estado 3 → 4** (`0x8ee815 mov [esi+0x14],4`) antes de chamar
`0x8edcc7`. Nenhum log de nenhuma rodada (R79r…R81a) tem "Making host connection":
o handler **nunca roda**, logo `[conn+0x164]` fica 0 e todo send morre em `0x8e5aae`.

`[conn+0x164]` é também o que o **tick** do conn8 (`0x8ed509` = vt[0x9c]) usa para
drenar a fila de saída (`0x8e92e9`) e para chamar `recv`/`recvfrom` — é o único
transporte da conexão.

Experimento `NETOPIMPL_MAKECONN=1` (chama `0x8edcc7` do próprio jogo depois do join):
`[+0x164]` passa de 0 para **`0x05feeb0c`** — um endereço de **STACK** (a factory
devolveu um temporário) — e **não** aparece `sendto` novo. Criar o transporte por esse
caminho, sem os campos que `0x8ee75f` grava, não basta: a factory do driver
(`[gm+0x94]->vt[0x10]`) é a próxima incógnita.

Observação lateral: o 1º send carrega um datagrama VÁLIDO (`buf=0x10b85080`, 78 B,
1º byte `0x11` = tipo 1 do protocolo bit-packed do NetClient); os sends #2..#4 da mesma
rodada passam `buf=0x00001001` (ponteiro não comprometido) — artefato do laço de
retry do connect depois do estado 7 fabricado, não do adapter.

## 3. Item 2 — `TID=9`: o layout do texto está CERTO; o drop é a **tabela de TXN**

O engine imprime a mensagem já parseada:

```
[printf] <-U EGAM {TID=9, GID=1, LID=1, REASON=queued, QPOS=0, QLEN=0, PORT=18567}
[printf] Error: Unknown inbound txn (tid 9 not found).  Dropping txn...
```

O drop é `0x8f95a3` (string `0xe951c0`), depois do lookup `0x8f80e6(runner, tid)`.
**Não é o layout**: `0x8bb572(msg,"TID",0)` devolveu 9 — o que faltava era o registro.

A "tabela de TXN" é um **vetor de 128 slots de 0x5c bytes** no runner
(`[runner+0x2c]..[runner+0x30]`), e o id é **`++[runner+0xc]`**, alocado por
**`0x8f8e75`** — chamado por `0x8f8f5b/0x8f9094/0x8f9106/0x8f9209/0x8f933c` quando o
**jogo envia** uma requisição. Medido (`[txndbg]`, `/tmp/R76_r80h_client.log`):

```
[txndbg] cb=0x10bb12c4 vt=0x00e94fd4 [cb+0x24]=0x01136118 vt24=0x00e952f4
         vt24[8]=0x008f9ea2 (TID getter) vt24[1c]=0x008f9edd (=0) vt24[20]=0x008f7501 (=0)
[txndbg] runner=0x10bb12c0 +0xc=1 vec=0x10bb1300..0x10bb4100
[txndbg] txns=128
[txndbg]  #0 rec=0x10bb1300 tid=1 st4=1 req38=0 cb4c=0 out58=1
[txndbg]  #1..#127 tid=0 (livres)
```

Como `vt24[0x1c]` e `vt24[0x20]` são **constantes falsas** (`xor al,al; ret`), `0x8f94b0`
**nunca** entra no ramo de "resposta" (`0x8f9529`): ele sempre cai no lookup de TXN
(`0x8f954d`). E como o cliente só enviou **uma** requisição (a `TID=1` do connect, 78 B,
tag `MAGE`, capturada no pcap), o id 9 **não existe** → drop.

Medições que fecham isso:

| entrega | resultado |
|---|---|
| `TID=9`, tabela como está | `<-U … {TID=9}` → **Unknown inbound txn (tid 9 not found)** → drop |
| `TID=9` + `NETOPIMPL_TXN=9` (o **alocador do jogo** `0x8f8e75` 8× → `+0xc=9`) | **ACEITA** (`<-O EGAM {TID=9…}`), cai em `0x8f9647` (txn sem request), loga `<-O` e destrói o registro — **`0x8eb6d0` não é chamado** |
| `TID=1` (o txn existente) + `NETOPIMPL_RFLAGS=0x71756575` | `<-N EGAM 0x71756575 {TID=1…}` → completion chega em `0x8e9461` (`[gt]> 008e9461 ret=008e6f11 a1=05feeafc`), estado 3→3 |

**Onde está `0x8eb6d0` de verdade:** na **tabela de handlers do conn8**, não na de TXN.
A registration do ctor (`0x8ed3d5…0x8ed4fd`) chama `0x8e99fa(id, handler, arg)` → vt[0xb8]
= `0x8e5592`, que grava **`conn+0x268 + id*0x18`** (ids 0..0x1c, 6 dwords) — medido vivo
em `/tmp/R76_r80h_client.log`:

```
[txndbg] handler[id=9] @0x10bb5d98 = 008e6ee2 10bb5a58 008eb6d0 00000000 00000000 00000000   <<< 0x8eb6d0
```

(`0x8e6ee2` é o thunk que chama `[entry+8]` com `ecx = entry+4 + entry+0xc` = conn8.)

Quem consulta essa tabela é o **dispatch de pacote de sistema**: `0x8e9365`
("ProcessIncomingSystemPackets", chamado **só** do tick `0x8ed509` = conn8 vt[0x9c]):

```
0x8e93dc  call 0x8c2c8f            ; lê o TYPE do pacote (byte)
0x8e93e1  cmp BYTE [ebp-1],0x1c ; ja -> "invalid packet type"
0x8e93ed  imul ecx,ecx,0x18 ; lea ecx,[ecx+conn8+0x268]
0x8e940b  call 0x8e66b8(type, msg, ctx)   ; -> entry[0]/entry[8] = 0x8eb6d0
```

Os pacotes dessa fila (`conn+0x23c`, `0x8e65dc/0x8e667a`) vêm do **recv do transporte**
— o mesmo `[conn+0x164]` do item 1. Guard do handler, para o card seguinte:
`0x8eb702 cmp eax,[conn+0xc4]` (player id da mensagem **vs** o id do próprio jogador),
`0x8eb75f call vt[0x4c]` (estado ∈ {7,8} → **não** grava) e a escrita é
`0x8eb782 mov dword [esi+0x14],5`.

## 4. Conclusão — os dois itens convergem no mesmo endereço

Sem `[conn+0x164]` não há envio (item 1) **nem** recebimento; sem recebimento não entra
pacote de sistema, logo o dispatch de `conn+0x268` nunca roda e **o handler id 9 →
`0x8eb6d0` nunca chega ao estado 5** (item 2). O `TID=9` como TXN do ServiceHub é um
caminho diferente e não leva ao handler.

Próximo card, com endereço único: **materializar o transporte da conexão pelo caminho do
jogo** — ou entregar a mensagem que dispara `0x8ee75f` (grava `c4/c8/cc/150`, faz
**3→4** e chama `0x8edcc7`), ou dar ao driver (`[gm+0x94]->vt[0x10]`) a factory que
`0x8edcc7` espera (hoje ela devolve um endereço de stack). Com `[conn+0x164] != 0`, o
`0x8e5aae` passa a chamar `vt[0x10]` de verdade, o send do NetClient sai e o recv do
transporte pode alimentar `conn+0x23c` → RECVPUMP > 0 e estado 5.

## 5. Rodadas

| log | env | resultado |
|---|---|---|
| `/tmp/R76_r80a_client.log` | `NETOPIMPL=9 NETPUMP=4 NCDBG=1` | 1º `sendto` real (78 B, `MAGE`, TID=1) via op do ServiceHub; adapter 8×; `0x787765` invisível |
| `/tmp/R76_r80b_client.log` | + `GTRACE=0x8e9e3b,0x8e9eb3,0x8e5aae…` | `[conn+0x18]=0` → `vt[0x34]` → `0x8e5aae` ret 0 (sem I/O) |
| `/tmp/R76_r80d_client.log` | `NETOPIMPL=8 RFLAGS=queu TID=1` | `[txndbg]` (128 txns, só #0 tid=1); `<-N` + `0x8e9461` |
| `/tmp/R76_r80e_client.log` | `NETOPIMPL_TXN=9`, `TID=9` | `+0xc=9`; mensagem aceita, `<-O`, **sem** `0x8eb6d0` |
| `/tmp/R76_r80g_client.log` | `NETOPIMPL_MAKECONN=1` | `[+0x164]=0x05feeb0c` (stack), ainda sem `sendto` novo |
| `/tmp/R76_r80h_client.log` | `NETOPIMPL=9 NETPUMP=4 NCDBG=1` | tabela de handlers viva: **id 9 = `0x8eb6d0`** |
| `/tmp/R76_r81a_client.log` | + `NETCHAIN=1` | **`0x787765` 4× (eax=conexão)**, `[+0x164]=0` em todos |
| `/tmp/R81_base3/4.log` | knobs OFF | exit 0, 32 `host fault`, 0 `[missing]`, 0 `[nc]` |

## 6. Armadilhas novas

* **GTRACE não vê chamada C direta do lift.** `call 0x787765` em `0x7877d8` virou
  `PUSH32(ret); sub_00787765(c)`: só wrapper de símbolo (objcopy) mede. O "0×" do R80
  era isso, não um bloqueio.
* **`eax` de retorno de `0x7877d1` é constante 1**, independentemente de ter enviado.
  Nunca usar esse valor como prova de envio; a prova é `sendto`/`[conn+0x164]`.
* **`0x787765` não é o send**: é o accessor do gate (`[hub+0xb8]->vt[0x34]` = GM →
  `vt[0x24]` = `0x8b988c`). O send é `0x7877d1`.
* **`[conn+0x18]`** (vt[0x44]) escolhe o caminho: 0 → `vt[0x34]`→`vt[0xac]`
  (transporte `[conn+0x164]`); ≠0 → canal por id (`vt[0x18]` em `conn+0x1a4`, envio
  `vt[0x28]`), que pode devolver "sucesso" sem achar canal.
* **O id de TXN do ServiceHub é dinâmico** (`++[runner+0xc]`, alocado só no ENVIO);
  o `TID` do texto de uma resposta precisa casar com um registro pendente. `TID=9`
  não é um opcode fixo.
* **A tabela fixa id→handler é outra** (`conn+0x268 + id*0x18`, ids 0..0x1c, registro
  por `0x8e5592`), consultada só pelo dispatch de pacote de sistema do tick.

## 7. Arquivos tocados

`win32_ext.c` (hook `sub_00787765`, print do caminho no `nc_send_hook`, `[txndbg]` com
tabela de TXN e tabela de handlers, knob `NETOPIMPL_TXN`, knob `NETOPIMPL_MAKECONN`),
`build_f3d.sh` (1 `objcopy --redefine-sym` novo), `R81_EVIDENCIA.md`.
`python/bf2/__init__.py` intacto nos 5 caminhos; `linkholes` idêntico (99); baseline
intacto; knobs novos OFF por padrão.
