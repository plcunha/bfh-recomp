# t_52fcc0f8 — a 2ª conexão ProtoSSL: MEDIDO. O aborto não é TCP/TLS, é falta de *pump*

Binário desta série: `/tmp/bfh-gate56` (`OUT=/tmp/bfh-gate56 ./build_f3d.sh`).
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (**INTACTO**).
1 writer (`pool_local_probe.c`, `bfh_winsock.c`, `win32_ext.c`, `build_f3d.sh`, `fesl_poc.py`,
`start_fesl_ts.sh`), `flock /tmp/bfh_run.lock`.
Rodadas: GT10 (baseline), GT13 (NCWAIT/WAITLOG), GT14 (FORCE2 — inválida), GT15/16 (FORCE +
CIPOST), GT17 (FORCE nome vazio + CIPOST). Logs em `/tmp/GT1x_client.log`.

---

## 0. Resultado em uma linha

O handshake da 2ª conexão **completa** — 687 B de ServerHello/Certificate lidos, 137 B de
ClientKeyExchange/Finished escritos, FESL `Hello` de 227 B enviado, sessão viva — **sempre que a
máquina de estados do EABackend (`0x4b43b6`) roda**. Ela é o *pump* dessa conexão e o tick
`0x4b492f` a **pula** enquanto `[eb+0x17c]==0`. `[eb+0x17c]` tem **um único escritor** em todo o
`.text` para este objeto: `0x4b3b34`, dentro de `enter` (`0x4b3b1a`, vt+0x28). Logo o muro não é
o socket: é o mesmo `enter` do card anterior — só que agora com a **dependência causal medida e
na ordem correta**: `enter` vem **antes** de (5,20), não depois dos códigos 1000..1004.

---

## 1. Cronologia medida (relógio de parede, cliente e servidor no mesmo host)

### GT10 — baseline (CIPOST, sem `enter`): o aborto

```
cliente                                          servidor (fesl_poc, FESL_TS=1)
19:22:20.917 ioctlsocket(FIONBIO=1) fd=40
19:22:20.917 connect(127.0.0.1:18270) -> EINPROGRESS/WSAEWOULDBLOCK
19:22:20.917 select n=2 tmo=0 -> 1 [fd40=OUT]
19:22:20.917 send fd40 52 B  (ClientHello)   -> 19:22:20.918 accepted, RECV 52 B
19:22:20.917 recv fd40 len=5 -> WSAEWOULDBLOCK   (×3, no MESMO milissegundo)
                                                19:22:20.919 SENDALL 687 B (ServerHello+Cert+HelloDone)
        ... 0,881 s sem NENHUMA operação de socket ...
19:22:21.798 closesocket fd40                  -> 19:22:21.798 RECV 0 B / CLOSE
19:22:21.798 [0x168] 0x5 -> 0x3 ; ZERO [backenderr]
```

O ServerHello saiu **2 ms** depois do ClientHello — antes de o cliente poder vê-lo. O cliente não
faz nem `select` nem `recv` nesses 881 ms: **não é timeout de servidor, não é TLS**.

Pilha do `closesocket` (varredura de candidatos na pilha do guest):

```
008ac380 009fe70b 009ff839 009fb60d 008f97db 008c8df3 008fd34f 008cac3b 008b2091
008b0f06 004b4d9f 00bc8f06 004b7be9
```
`004b4d9f` = dentro do teardown do EABackend (série de `call [vt+..]` de 0x4b4c80..), i.e. quem
fecha é o **dono do objeto**, não o handler de (5,20).

### GT17 — com `enter` (nome vazio, forma do wrapper 0x4b37ac) + CIPOST: a cadeia inteira

```
19:47:57.124 send 52 B (ClientHello)
19:47:57.124 recv len=5 -> WOULDBLOCK ×3          (mesma coisa do GT10)
19:47:57.1xx Sleep(50 ms) eip=0x008ab873          <-- o retry do transporte, só com o pump vivo
19:47:57.172 recv 5 / 42 / 5 / 626 B              <-- ServerHello, Certificate, HelloDone
19:47:57.334 send 137 B (ClientKeyExchange+CCS+Finished) -> server: "TLS handshake OK (3,0)"
19:47:57.334 send 6 B, 65 B
19:47:57.387 recv 5 / 1 / 5 / 60 B ; send 227 B   <-- fsys/Hello (clientType=client-noreg)
19:48:09    NuLoginPersona name='POCHero' -> POC-PLKEY-0001-1 ; THEATER USER lkey=match
```

Cadeia do lado do cliente, na mesma rodada (CICLI):

```
[ci] refreshClients 0x66fc9f #1 ci=0x1bd300b0 fonte=0x1bd25890 count=1 vec_antes=0 ret=0x004b48de
[ci] cb LocalSoldierLookup 0x670c47 #1 ci=0x1bd300b0 client=0x1bd8bc60 nome="POCHero" vec=0 ret=0x00672595
[ci] addClient 0x66ff61 #1 ci=0x1bd300b0 client=0x1bd8bc60 nome="POCHero" vec_antes=0 ret=0x00670c58
[ci]   addClient -> eax=0x00000070 | vec=1
```
`ret=0x00670c58` ⇒ o `call` que entrou em `addClient` está em **0x670c53** — exatamente o call
site que o gate do card pede (`0x670c53`). `vec: 0 -> 1`.

Estado do EABackend na mesma rodada: `state180`: 1 -> 2 -> **4**; `[0x168]`: 0x5 -> 0xd -> 0x2d ->
**0x35**; `vec=1`.

Contadores que fecham o diagnóstico: `ENTER vt+0x28` = **1** (o nosso `CIGATE_FORCE` rotulado),
`wrapper vt+0x2c` = **0**, `CODE 0x4b398b` = **0**.

---

## 2. Discriminação da causa (item 2 do card) — as três hipóteses caem

| hipótese | veredito | medida |
|---|---|---|
| (a) lifetime do objeto criado em `0x4b4077` (`call *0x8(%eax)` no fim) | **REFUTADA como causa imediata** | o socket vive 0,88 s depois do handler e o teardown começa no EABackend (`0x4b4d9f`); com o pump vivo, o MESMO objeto sobrevive e faz TLS+login completos |
| (b) dois handshakes TLS concorrentes no mesmo processo | **REFUTADA** | em GT17 a 2ª conexão completa às 19:47:57 **enquanto** a sessão fsys está aberta; o `fesl_poc` é um thread por conexão e o ProtoSSL do cliente tem estado por objeto |
| (c) HLE de winsock devolvendo WouldBlock antes do ServerHello | **REFUTADA como defeito do runtime** | o guest põe o socket em `FIONBIO=1` (chamada dele, `ioctlsocket(FIONBIO=1) fd=40`); `WSAEWOULDBLOCK` é a resposta **correta**; o ServerHello chega 2 ms depois e **é lido** assim que o pump volta |
| **(d) MEDIDA: a conexão não tem pump próprio** | **É A CAUSA** | ela só é servida pela máquina de estados `0x4b43b6`; o tick `0x4b492f` pula a SM com `[eb+0x17c]==0`; `[eb+0x17c]` só é escrito por `0x4b3b34` dentro de `enter` (`0x4b3b1a`) |

Prova estática do escritor único: `objdump -d | grep '+0x17c\]'` no `bfheroes.exe` dá, para
objetos do EABackend, apenas `0x4b3b34` (`lea edi,[esi+0x17c]` em `enter`) e `0x4b4b6d` (o `lea`
do ctor). Os demais (`0x464xxx`, `0x499918`, `0x49b9e0`) são outros objetos.

O laço de retry do transporte, medido: `Sleep(50) eip=0x008ab873` (entre tentativas) e as leituras
saem de `0x8ac675` (recv de 5 B = cabeçalho de record; chamada em `0x8ac6e9`, retorno `0x8ac6ee`).
O caminho de leitura tem dois modos — `arg5 != 0` usa `WSARecv` (`0x8af208`), `arg5 == 0` usa
`recv` (`0x8af202`) — e o cliente usa `arg5 == 0` (nenhum `WSARecv`/`WSAGetOverlappedResult`
aparece na janela: **não é I/O overlapped, não é WSAEventSelect**; o exe nem importa
`WSAEventSelect` por nome).

---

## 3. Gate, item por item

| item | resultado |
|---|---|
| (a) `[backenderr]` com 1000..1004 + `enter 0x4b3b1a` chamado por código do jogo | **NÃO**. `enter` continua sem chamador natural (`ENTER`=1 só no atalho, `wrapper`=0); `CODE 0x4b398b`=0 (sem códigos). A ordem real é `enter` → SM/pump → handshake → login; códigos 1000..1004 são o canal de *erro* do login, não o gatilho do `enter` |
| (b) `vec>0` + `addClient` com ret medido | **SIM** — `vec 0->1`, `addClient 0x66ff61 ret=0x00670c58` ⇒ call em **0x670c53**; `0x670c47` (callback) chamado; `refreshClients 0x66fc9f` chamado (ret=0x4b48de) |
| (c) `[census] mat≠0` ou PNG novo | **NÃO** — `mat=0`; PNGs `1cfe5fed…`/`e4f663df…` (antigos). Efeito visível: `present 800` subiu de draws=11/tris=290 para **draws=46/tris=1110** (UI mudou: o login abriu tela), mas o mundo não |
| host faults | GT10 111, GT17 240 (dentro da faixa 109–519 = rodada válida) |

---

## 4. Instrumentos novos (todos OFF por padrão)

| knob | onde | o que mede |
|---|---|---|
| `NETTS=1` | `bfh_winsock.c` | `[netts HH:MM:SS.mmm]` para `send`/`recv`/`select`/`connect`/`FIONBIO`/`closesocket`/`getsockopt(SO_ERROR)`/`WSARecv`/`WSAGetOverlappedResult`, com fd, len, resultado e **varredura de candidatos a return address** na pilha do guest (`ws_ts_stack`) |
| `NETTS=1` | `win32_ext.c` | `[netts] Sleep(N ms) eip=…` para `N>=20` — mostra o `Sleep(50)` do retry e o `Sleep(1000)` de boot |
| `NETPRB=1` | `pool_local_probe.c` | ocupa `0x8ac675` (xread) e `0x8ab3e0` (frame). **Não pega nada**: essas chamadas são `call rel32` que o lift compila como chamada C direta — `dispatch_patch` não as vê (mesma armadilha do `0x4b43b6`). Fica registrado para não repetir |
| `CIGATE_NAME=<s>` | `pool_local_probe.c` | agora vale também para `CIGATE_FORCE` (antes só o `FORCE2`); vazio = forma do wrapper real |
| `FESL_TS=1` | `fesl_poc.py` | carimba em ms cada record escrito/lido no servidor (`TSSock` + `ts_log`), no mesmo arquivo de log do FESL |
| drop-in systemd | `/etc/systemd/system/bfh-poc-backend.service.d/ts.conf` | `Environment=FESL_TS=1` (o `fesl_poc` roda como serviço; sem isso o env não chega). **Remover ao fim da série** |

Lição de método: quando o instrumento tem de ficar no **limite HLE** (não no guest), a pilha do
guest no momento da chamada (`c->esp` + varredura de dwords na faixa `0x401000..0xd1d9af`) dá a
cadeia de chamadores de graça e foi o que identificou `0x8ac675`/`0x9fb8f8`/`0x8c…`.

---

## 5. Próximo passo (o que ficou aberto) — e é UM só

Falta **quem chama `EABackend::vt[0x28]` (`0x4b3b1a`) no fluxo real**. Com ele, tudo o resto já
está medido: SM roda → pump → TLS completo → fsys/Hello → `refreshClients` → callback
`0x670c47` → `addClient` → `vec=1` → estado 4.

Pistas já levantadas:
- `(5,20)` é postado por `0x406a7a` e o chamador é guardado por `Settings::isOn(0x1b)`
  (`0x407a9b push 1b; call 0x413665; je` → `call 0x406a7a` em 0x407aa8). `isOn(i)` = `this[i] > 1.0f`
  (`0x413665`, compara com o float em `0xd2b088`).
- `0x4b4077` (handler de (5,20)) **não** chama vt[0x28]/vt[0x2c]: a varredura de calls de
  `0x4b4077..0x4b43b6` não tem nenhum `call [e?+0x28]`/`+0x2c`.
- `0x4b398b` (handler de código) **não** chama `enter`: ele faz switch em 1000..1005 e depois
  `call vt[0x34]`, ajustando `[eb+0x180]`.
- candidatos a chamadores de vt[0x28] fora do módulo de gameplay: `0x4022f6`, `0x4024bd`,
  `0x406eef`, `0x4080d8`, `0x40b296`, `0x40b2cc`, `0x410eca`, … (módulo de front-end/login);
  nenhum roda sob `FORCEJOIN`.
