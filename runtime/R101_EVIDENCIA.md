# R101 — o `sysf/Goodbye` é o NOSSO quit; o `connect=0` precisa do CHALLENGE no 2º socket

Card **t_66db0ab8**. Binário `/tmp/bfh-crt` — antes das rodadas R101A/B `md5 435f727b450c33d2eaa188a679abcbc1`;
depois do conserto da janela de `esp` (R102+) `md5 9f28841466187db3b4dedd6206d13737`;
**binário final `c6a9b1cbdb200c4f7a195d4189add8b4`** — 594 657 360 B,
build `OUT=/tmp/bfh-crt ./build_f3d.sh`; backup em `/tmp/bfh-crt.r101`.
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto** (medido antes de cada build).
Servidor: `R100_server.py` (o certo — **não** o `R83_server.py`), `MAPA=4 MAPB=4`.
Script da rodada: `R101_pair.sh` (gate do card + `FORCEJOIN_QUIT` controlável + `GTRACE`).

---

## 0. Resumo em uma linha

O `73 79 73 66 … TXN=Goodbye … reason=GOODBYE_CLIENT_NORMAL` **não é** o cliente desistindo do
handshake: é o aviso de saída normal que o **nosso próprio `FORCEJOIN_QUIT`** provoca quando
`0x408d3b` retorna. E o `connect` só repetia o tipo 1 porque o **CHALLENGE de classe 2 não chegava
no socket #2** (a ponte do NetClient) — o ACCEPT de 37 B só alimenta o dispatch GM do socket #1.

| pergunta | resposta medida |
|---|---|
| por que o tipo 1 (78 B) se repete sem resposta? | **é reenvio por silêncio no socket #2**, não rejeição do ACCEPT: `0x82bfa5` faz o recv na PONTE e devolve `eax=0x12` ("enviou e o recv estourou o tempo") em 1503 de 1504 chamadas, decrementando `[NetClient+0xb8]` até 0 → `push 4` |
| o que dispara o `sysf/Goodbye`? | `[BF2Engine+0x48]=1` (o `FORCEJOIN_QUIT`, **default LIGADO** em `win32_ext.c:3897`) → teardown do engine → o NetOp emite `TXN=Goodbye`, **código de razão 5** = `GOODBYE_CLIENT_NORMAL` (`0x8cea56`, literal `0xe8f6cc`) |

---

## 1. Pergunta 1 — por que o tipo 1 (78 B) se repete e "não recebe resposta"

### 1.1 O cliente abre DOIS sockets e manda o MESMO connect nos dois

`R101A` (servidor corrigido), `R101B` idem, log do servidor:

```
RX #1 from 127.0.0.1:36615 len=78 low-nibble=1   -> socket#1 (transporte/GM)
RX #2 from 127.0.0.1:38927 len=78 low-nibble=1   -> socket#2 (ponte/NetClient)
```

O datagrama é **idêntico** nos dois (78 B, `11 20 00 01 00 00 60 18 …`). O cliente o emite por dois
caminhos: `[tx] SEND #1 … sendto(127.0.0.1:18567)=78 ok` (transporte, `[conn8+0x164]`) e
`[nc] BRIDGE sendto(127.0.0.1:18567, 78 bytes)` (ponte `g_nc_fd`, `fd=15`).

### 1.2 O que cada socket consome

| socket | quem lê | o que ele aceita | medido |
|---|---|---|---|
| #1 transporte | dispatch GM `0x8e9365` | **tipo 2** (1º byte `0x82`, corpo = hello) | `DISPATCH 0x8e66b8 … [8]=0x008ec298 type=2` → `GM: Received host hello.` |
| #2 ponte | step do connect `0x82bfa5` → `0x82c126` → parser `0x8492e9` | **classe 2** (nibble baixo do 1º byte = 2, flags = 4) | `0x8492e9 … class=2 flags=0x04 ret=1` → `0x82bec6` (CHALLENGE) → respondedor `0x82b363` manda `74 26` (2 B) → `0x82bfa5` devolve `eax=0` |

Ou seja: **o ACCEPT de 37 B não é o que fecha o connect**. Ele chega no socket do GM (e é por isso que
`GM: Received host hello.` aparece mesmo quando o connect nunca completa). O step do connect só sai de
`eax=0x12` quando o **CHALLENGE de classe 2 (7 B)** chega no socket #2.

### 1.3 Prova de que é reenvio por silêncio (não rejeição)

| rodada | servidor responde | chamadas a `0x82bfa5` | `eax` | datagramas tipo 1 |
|---|---|---|---|---|
| `POOL_F` (orquestrador, ACCEPT só no socket #1) | 1 ACCEPT | **1504** | `0x12` ×1503, `4` ×1 | **6** (3 tentativas × 2 sockets, ~3 s entre elas) |
| `R101B` (ACCEPT no #1 **+** CHALLENGE no #2) | ACCEPT + CHALLENGE | **1** | `0` | **2** (1 por socket) |

No `POOL_F`, a última volta: `SAIDA 0x82bfa5 eax=4 (0x00000004) -> push 4 em 0x82c0bc ([+0xb8] <= 0)`
— o `[NetClient+0xb8]` (retry, decrescido em `0x82c1b8`) chegou a 0 e `0x82c0c4` destruiu o endereço.
No `R101B`: `[forcejoin] NetClient::connect -> eax=0x00000000  estado: +0xbc(adapter)=0x1472d890
adapter+0xa0=2 +0xd8(addr)=0x14812ca0 +0xb8=3` — **uma** chamada, `eax=0`, `+0xb8` intacto em 3.

Conclusão: o cliente **reenvia porque o recv do step estoura o tempo** (a5 = `0x1388` = 5000 ms);
ele nunca "rejeitou" o ACCEPT — o ACCEPT nem passa pelo step.

### 1.4 Conserto (lado servidor, nenhum código do host)

`R100_server.py` passou a fazer o handshake **por socket** (o antigo mandava tudo para `peer`, o 1º
endereço):

```
1º socket que manda len>=70 classe 1  -> ACCEPT (tipo 2, 37 B) + SCRIPT
2º socket em diante                   -> NPP CHALLENGE classe 2 (7 B, LSB-first)
```

Log medido (`R101B_server.log`):

```
-> socket#1 (transporte/GM) 127.0.0.1:36615: ACCEPT 37 B agendado (t=+0.0s)
-> socket#2 (ponte/NetClient) 127.0.0.1:38927: CHALLENGE classe 2 7 B 42 70 56 34 12 00 00
RX #3 ... len=2 low-nibble=4 | 74 26      <- resposta do cliente ao CHALLENGE
```

---

## 2. Pergunta 2 — o que dispara o `sysf/Goodbye`

### 2.1 O corpo não é "TX N=", é "TXN=" (protocolo de txn de texto do `fsys`)

61 B medidos (`POOL_F` RX #7, `t=+54.7s`; as mesmas 61 B aparecem no log do cliente como
`[netop] payload str: "TXN=Goodbye.reason=GOODBYE_CLIENT_NORMAL.message=n/a."` — `POOL_F_client.log`
linha 12697):

```
73 79 73 66   tag 0x73797366 = "sysf" (4cc invertido; o literal no .exe é "fsys")
08 00 00 c0   flags
54 58 4e 3d 47 6f 6f 64 62 79 65 0a   "TXN=Goodbye\n"
72 65 61 73 6f 6e 3d 47 4f 4f 44 42 59 45 5f 43 4c 49 45 4e 54 5f 4e 4f 52 4d 41 4c 0a  "reason=GOODBYE_CLIENT_NORMAL\n"
6d 65 73 73 61 67 65 3d 6e 2f 61 0a   "message=n/a\n"
```

O mesmo canal manda `TXN=MemCheck\nresult=\n` (29 B) a cada 8 s — o `fsys` é o serviço de "file
system"/txn de texto do jogo, e o log do engine confirma o formato:
`<-A fsys {TXN=MemCheck, …}` / `->R res fsys 0x80000000 {TXN=MemCheck, result=}`.

### 2.2 Endereços (estáticos, medidos no `bfheroes.exe`)

| endereço | o que é |
|---|---|
| `0x8ce4d7` | monta o txn: `mov dword [esi+0x18], 0x66737973` (tag `sysf`) em `0x8ce4ee`, e `call 0x8bc061` com `push 0xe8d2fc` = **`"TXN"`** (fmt `TXN=%s`) em `0x8ce4e9/f5` |
| `0x8ce98e` | monta o `MemCheck` (campos `clientString/sku/locale/clientPlatform/clientVersion/SDKVersion/protocolVersion/fragmentSize`, `[esi+0x28]=3`) |
| **`0x8cea56`** | **o emissor do Goodbye**: `0x8cea5f/62` chama `0x8ce4d7`; `0x8cea67 cmp [ebp+0xc],5`; `0x8cea72 mov eax,0xe8f6cc` = **`"GOODBYE_CLIENT_NORMAL"`**; `0x8cea7b push 0xe8f564` = **`"reason"`** → `reason=%s`; depois `0xe844f8` = `"message"` com `n/a` |
| `0x8f75e7` | despacho por tag (compara `0x66737973` com `tcca/ossa/blob/knch/kbdf/tfil/alpf`) |
| `0x8f786b` | notifica "conn broken" (o texto `0xe94e7c`) — vem **depois** do Goodbye |
| `0xe8f6cc` | literal `GOODBYE_CLIENT_NORMAL` (único `mov` que o referencia: `0x8cea72`) |

### 2.3 A condição que dispara — medida, e com A/B

Ordem exata no log do cliente (`POOL_F_client.log`, a rodada do orquestrador):

```
12544 [forcejoin] NetClient::connect -> eax=0x00000004        (orçamento de retry esgotado)
12545 [forcejoin] join -> eax=0x00000000                      (0x408d3b retorna)
12587 [forcejoin] quit: [BF2Engine+0x48]=1 (0x1003ec48) -> engine entra no teardown
12710 [netop] datagrama 61 B (tag=0x66737973 flags=0xc0000008 payload=53) -> 127.0.0.1:18567
      [netop]  73 79 73 66 08 00 00 c0 54 58 4e 3d 47 6f 6f 64 62 79 65 …
12729 [printf] conn broken
```

`[BF2Engine+0x48]=1` é escrito **pelo runtime** (`win32_ext.c`, `fj_hook_tick`): o knob
`FORCEJOIN_QUIT` está **ligado por default** (`if (!(q && *q && *q=='0')) MR8(eng+0x48)=1;`) e dispara
logo que `0x408d3b` retorna — ou seja, depois que o join falhou (`eax=4`).

**A/B (mesma receita, 1 knob):**

| rodada | `FORCEJOIN_QUIT` | `sysf/Goodbye` no fio | cliente |
|---|---|---|---|
| `POOL_F` / `R101A` | default (ligado) | **sim**, 61 B, +54.7 s / logo após o quit | teardown trava, `exit 0` pelo watchdog |
| **`R101B`** | **0** | **nenhum** | fica vivo: `estado=5`, tipo 7 a cada ~2 s, 1380+ frames, PNGs |

Portanto: **não existe ramo de timeout de handshake emitindo Goodbye**; o código de razão 5 diz
literalmente "saída normal do cliente". Quem decide sair é o nosso próprio quit forçado.

---

## 3. Rodadas medidas (o que cada uma provou)

| rodada | servidor | knobs cliente | resultado medido |
|---|---|---|---|
| `R101A` | R100 + handshake por socket | gate (+ `FORCEJOIN_QUIT` default) | `connect eax=0`, `join eax=1`, **quit flag → teardown**; tráfego: 2×t1(78 B), 2×t4(`74 26`), 12×t5(`75 d6 00 00 00 00`); PNG nenhum (morre antes do frame 400) |
| **`R101B`** | idem | `FORCEJOIN_QUIT=0` | **PASS**: `connect eax=0` na 1ª chamada; servidor: 2×t1(78), 2×t4(2 B), 2×t15(13 B), t7(12 B) a cada ~2 s, 6× sysf `MemCheck`(29 B); cliente até `present=1380`; PNGs novos (§4) |
| `R102A` | + `SCRIPT` 3/5/9 e `ACCEPTNAME=seaside_skirmish` | idem | GM 3/5/9 **enviados e não despachados**: `[netinit] 0x008ed509 recusado: esp=0x602fef78 fora da janela guest` → causa raiz: `net_guest_call` recusava a pilha de thread do guest |
| `R103A` | idem | idem, binário com a janela `0x70000000` | **GM inteiro consumido**: `Received host hello` → `Received roster element` (`1 of 1`), `join`, `join complete`, **`Sent roster ack to host`**; depois MURO NOVO (§5) |
| `R104A` | idem | idem + `recv` sem datagrama → `SOCKET_ERROR` | muro novo persiste (1 552 863 datagramas em 181 s) |

### 3.1 Contagem nova de tipos (R105A — a rodada do gate com o binário final)

`R105A` = servidor default do `R100_server.py` (`MAPA=4 MAPB=4`, 37 B de ACCEPT, sem `SCRIPT`),
cliente = comando do gate + `FORCEJOIN_QUIT=0`, 200 s. Contagem **medida no log do servidor**:

```
2×  tipo 1   (78 B, classe 1)      — 1 por socket, sem reenvio
2×  tipo 4   (2 B, "74 26")        — resposta ao CHALLENGE
2×  tipo 15  (13 B, "7f 16 00 00 00 00 00 04 00 06 00 03 00")
23× tipo 7   (12 B, "77 16 00 00 00 00 00 <seq> 04 00 00 00") — a cada ~2 s
6×  tipo 5   (6 B, "75 d6 00 00 00 00")
7×  tipo 3   (29 B, sysf "TXN=MemCheck") — a cada 8 s, socket terceiro
total 42 datagramas, último em t=+104,5 s; cliente vivo os 200 s (present=1380)
cliente: NetClient::connect -> eax=0x00000000 (1 chamada), join -> eax=1,
         0 linhas "forcejoin quit", 0 "conn broken", 0 sysf/Goodbye
```

`R119A` = **a rodada canônica do gate com o binário final** (`c6a9b1cb…`, 130 s, servidor default sem
`SCRIPT`): `connect -> eax=0x00000000` (1 chamada), `GM: Received host hello.`, 0 quit, 0 "conn broken",
0 Goodbye; tráfego **42 datagramas** = 2×t1(78 B) 2×t4(2 B) 2×t15(13 B) 24×t7(12 B) 6×t5(6 B)
6×t3 sysf MemCheck(29 B), último em t=+96,4 s; PNGs `frame_0400` **f3a177d8…** (`present 400: 12 draws,
129856 tris`), `frame_0900/1400` **b787881f…** (`15 draws, 316900 / 614900 tris`). Sem laço.
(`R116A`, binário `e320b42b…`, deu o mesmo com 38 datagramas.)

Antes (o orquestrador, 170 s): `6×tipo 1 + 1×tipo 3 (Goodbye)` e o cliente **saía em ~51 s**.

## 4. Gate (b) — PNG com md5 diferente

`/tmp/match6` (binário R101, `FORCEJOIN_QUIT=0`):

| frame | md5 | linha do log |
|---|---|---|
| `frame_0400.png` | **`f3a177d8cddae706bdef22ede7c9df42`** | `[gl] present 400: 12 draws, 129988 tris, PNG written (1280x720)` |
| `frame_0900.png` | **`b787881f5900e17fe7f7ae8518ff1d82`** | `[gl] present 900: 15 draws, 317692 tris, PNG written (1280x720)` |
| `frame_1400.png` | **`b787881f5900e17fe7f7ae8518ff1d82`** | `[gl] present 1400: 15 draws, 615692 tris, PNG written (1280x720)` |

Todos diferem de `d9ec33d3186593f07857ed7bf8924e5e` (o frame de carregamento do orquestrador).
O nº de tris **cresce** (129 988 → 317 692 → 615 692): há cena 3D sendo montada, não a tela de load.
O frame 400 é a moldura vazia do front end; o 900/1400 é um diálogo modal com uma ilustração e um
botão "OK" (o front end foi destruído pelo join falso — pendência separada).

## 5. Muro NOVO (para o próximo card), com endereço

Depois do `GM: Sent roster ack to host.` o cliente entra em laço apertado:

```
GM: Sent roster ack to host.                    (tipo 4, 1 B no fio: "84")
[nc] 0x8492e9 parser=0x147973a0 bitpos 0->12 bits=2755160064 class=2 flags=0x04 ret=1
[nc] SEND … len=2 → "74 16"  (respondedor 0x82b363)
… 11 500×/s
```

O **step do connect `0x82bfa5` volta a ser chamado** (o wrapper `0x82c4db` o chama em `0x82c4ff`/`0x82c521`)
e ele **re-parseia o reader velho** (`[nc+0xfc]`, ainda com o CHALLENGE de 7 B), então o respondedor
`0x82b363` reenvia `74 xx` para sempre. Medições: `R103A` 750 380 datagramas em 171 s; `R104A`
1 552 863 em 181 s — sem frames (o engine é faminto). Consertos já tentados: (a) `recv` do pump sem
datagrama devolvendo `SOCKET_ERROR` (`nc_recv2_hook`) **não** para o laço — o parse não vem do retorno
do recv, vem do próprio `0x82bfa5`. O laço **não** é o connect step (medido: `ENTRADA 0x82bfa5` = 1) — é o próprio
`NetClient::step 0x82c55c`; ver §5.1/§5.2 para os experimentos e o próximo endereço a medir.


### 5.1 O que já foi DESCARTADO no laço (medido, R107A…R112A) e a causa que sobra

| rodada | mudança | resultado |
|---|---|---|
| `R107A` | backtrace no classificador (chamadas #26 e #41) | o `0x8492e9` é chamado a partir da thread `0x82c2b9` (frame `0x82c324`, logo depois de `call [esi+0x38]` em `0x82c321`), via thunk `0x66d7bf`; o laco da thread repete enquanto `step` não devolve 8 nem 14 (`0x82c324: cmp eax,8 / cmp eax,0xe / jne 0x82c31d`) |
| `R108A` | `recv` do pump devolve `-1` **sem chamar o corpo do jogo** | laço continua (727 900 datagramas) → **não** é o retorno do recv que dispara o parse |
| `R109A` | `NCPUMPSILENT` (o pump não entrega nada na ponte) | laço continua (971 448) → **não** é a entrega da ponte |
| `R110A`/`R111A` | servidor passou a mandar **ACCEPT3 classe 3** (`83 67 45 23 01`) depois do `74 xx` | ACCEPT3 entregue nos dois sockets; laço continua (787 932) |
| `R112A` | `SCRIPT` **só** com `1.5:9:80000000` (5 B) | apareceram DOIS "roster element" além do "join complete". **CORRIGIDO depois:** eram os pacotes **ACCEPT3 classe 3** que eu tinha acabado de habilitar no servidor (`83 67 45 23 01`, 1º byte `0x83` = TIPO GM 3). Ou seja: **não havia desalinhamento de stream** — o `TYPE lido 0x00` do hello é o handler lendo os seus campos `i8` (todos 0), não lixo. O knob `ACCEPT3` ficou **OFF por default** |
| `R113A` | backtrace no `SEND` de 2 B | **decisivo**: `0x82b363` (respondedor) ← `0x82bec6` (handler do CHALLENGE) ← `0x82c55c` (**NetClient::step**) em `0x82c74e`, logo depois do classificar `0x8492e9` em `0x82c6f3`; e esse ramo do step só roda com `recv > 0` (`0x82c779 jg 0x82c64f`) |
| `R114A` | `vt+0xc` também responde sozinho (`NCRECORIG` OFF) | laço continua (586 248) → nenhum dos DOIS slots de recv que a HLE cobre é a origem do `recv > 0` |

### 5.2 O estado exato do muro (para o card filho)

O laço está **dentro do `NetClient::step` `0x82c55c`**: em `0x82c6f3` ele classifica o datagrama
(`0x8492e9`), em `0x82c71a` testa a classe, e com **classe 2** cai em `0x82c74e` → `call 0x82bec6`
(handler do CHALLENGE) → `0x82b363` reenvia `74 xx`. Esse ramo **só** é alcançado quando o recv
anterior devolveu **> 0** (`0x82c779: jg 0x82c64f`), e o recv é `[esi+0xd8]->vt[0x10]` (`0x82c772`).

O que já foi descartado, medido: (a) devolver `-1` no `vt+0x10` sem chamar o corpo do jogo (R108A);
(b) o `vt+0x10` não entregar nada (`NCPUMPSILENT`, R109A); (c) o `vt+0xc` também responder sozinho
(R114A); (d) ACCEPT3 classe 3 (R110A/R111A). **Nenhum parou o laço** e `connect` continua `eax=0` em
todos — ou seja, o `recv > 0` vem de um **terceiro** caminho do transporte, não dos dois slots que a
HLE intercepta (`0x787a22` = vt+0xc e `0x787a10` = vt+0x10).

**Medido no laço (R117A/R118A)** — estado constante em todas as voltas:

```
[nc] LACO: esi(nc)=0x1472f3a0  ebx(comprimento passado ao classificador)=0x14872900   <- e' um PONTEIRO
           [nc+0xd8]=0x14814930 vt=0x00e36c7c vt[c]=0x00787a22 vt[10]=0x00787a10 vt[14]=0x00787a06 vt[18]=0x00787719
           [nc+0xd4](buffer)=0x147989f0 [nc+0xfc](reader)=0x14799030 [nc+0x104]=01 [nc+0xc0]=0
[nc] RECVPUMP #N ret=0xe57ae36a buf=0x147989f0 len=1472 -> eax=-1
```

Duas leituras importantes: (1) o "comprimento" que chega ao classificador **não é um comprimento**
(`0x14872900` = ponteiro), então o leitor nasce com tamanho lixo (`bits=0xA43B0000`); (2) o topo da
pilha na entrada do hook do pump é `0xe57ae36a`, um **endereço de host**, e não os `0x82c7xx` do step —
ou seja, esse recv é alcançado por uma chamada que a HLE injeta, não pelo `call [eax+0x10]` do step.

Próximo passo (com endereço): descobrir quem chama `0x787a10` nesse contexto de host (o `ret` na pilha
é de host, então é uma chamada injetada — provável `net_guest_call` de um dos caminhos: `tx_drive_tick`
→ `0x8ed509`, `netop_*`, ou `netop_postjoin`) e/ou corrigir o comprimento antes de `0x81408c`
(`0x82c6cd` recebe `ebx` = lixo). Somente com o laço parado o cliente sai do meio-estado e pode pedir
`Levels/seaside_skirmish/client.zip`.

## 6. Arquivos

```
R101_pair.sh                 rodada do gate (TAG, CLIT, SRVT, FJAT, FJQUIT, GTRACE, SCRIPT)
R100_server.py               handshake POR SOCKET + ACCEPTNAME; teto de 200 dumps *_dgram_N.bin
win32_ext.c                  (1) janela de esp do net_guest_call 0x04000000..0x70000000
                             (2) nc_recv2_hook: sem datagrama -> eax=-1 (SOCKET_ERROR)
/tmp/R101A_server.log /tmp/R101A_client.log
/tmp/R101B_server.log /tmp/R101B_client.log     <- rodada PASS
/tmp/R103A_* /tmp/R104A_*                       <- GM completo + muro novo
/tmp/match6/frame_{0400,0600,0900,1200,1400}.png
```
