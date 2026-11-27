# R30 — pós-Crypt/WinHttp: os 6 alvos fora do lift, o winsock que faltava e o que o front end faz agora

Card: `t_1842e036`. Binário do gate: `/tmp/bfh-crt` **md5 `e3fe5e3843d7c3fe62c328914fd9e37f`**
(anterior, r29b: `0b140f954af55ce582d0b1e21d1fe4fa`). Gate padrão:

```
cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 300 /tmp/bfh-crt ./bfheroes.exe
```

Evidência desta rodada: `/tmp/R30_final2_gate.log` (gate de 300 s do binário promovido),
`/tmp/miss_r30_final2.txt` (MISSFILE), `/tmp/R30_long.log` (run de ~15 min), e as rodadas
intermediárias que nomearam cada bug: `/tmp/R30c_gate.log`, `/tmp/R30f_gate.log`,
`/tmp/R30g_gate.log`, `/tmp/R30h_gate.log`, `/tmp/R30i_gate.log`, `/tmp/R30k_gate.log`.
Selftest do winsock: `WS2SELFTEST=1` (**PASS, 0 falhas**; 16 `nargs` de tabela + 11 deltas de
`esp`), e os três selftests rodam juntos no binário promovido (`CRYPTSELFTEST`/`HTTPSELFTEST`/
`WS2SELFTEST` = PASS). Nada em `/root/bfh-recovery` nem em `/root/pool/projects/bfh-browser`;
`gen/` intocado; **1 writer** (card C `t_8021cd65` está `blocked`).

---

## 1. Resultado em uma tabela

| | r29b (Crypt+WinHttp) | **r30 (este card)** |
|---|---|---|
| `[setctor]` (objeto do frame) | 1 | **1** |
| `_CxxThrowException` | 0 | **0** |
| `[missing]` (alvos fora do lift) | 9 (6 novos) | **3 = só o baseline** |
| UNIMPLEMENTED (nomes únicos) | 40 | **36** |
| `WS2_32!*` UNIMPLEMENTED | 3 | **0** |
| `NETAPI32!Netbios` UNIMPLEMENTED | 1 | **0** |
| SIGSEGV / `[fatal]` | 0 | **0** |
| linhas do log (300 s) | 2 074 (240 s) | **2 227** |
| `SetTexture` / `[draw]` / `[font]` | 0 / 0 / 0 | **0 / 0 / 0** |
| `WS2SELFTEST=1` | — | **PASS (0 falhas)** |
| protocolo Magma | não chegava | **Hello + MemCheck a cada 8 s, 300 s sem parar** |

Os três `[missing]` que restam são **exatamente** o baseline declarado do gate
(`0x00949b5c`, `0x00b00001`, `0x0040100a`) — nenhum alvo novo. O `MISSFILE` da rodada final
tem três linhas e só elas.

---

## 2. Os 6 alvos: dois thunks servidos pelo dispatcher, quatro liftados

### 2.1 Os dois THUNKS (`jmp *0x12b9314`, KERNEL32!GetTickCount)

`0x008ab8af` e `0x008fa816` são o corpo `ff 25 14 93 2b 01` = `jmp dword [0x12b9314]`.
Medido: o slot `0x12b9314` é `KERNEL32.dll!GetTickCount` (`impargs.c`, `nargs=0`), e o
`win32_init` liga **todo** IAT a `IMP_MAGIC + índice` (`0xF0000000+0x69` aqui — o log mostra
`-> 0xf0000069`). Ou seja: o alvo do `jmp` é o próprio gancho do HLE.

Decisão (a) do card — **ensinar o caminho `[missing]`**, e não (b) liftar: um corpo liftado
para essa instrução seria `dispatch_indirect(c, MR32(slot)); return;`, isto é, *re-despachar no
valor do slot*. É exatamente o que o dispatcher agora faz, sem duplicar uma linha de
`win32_call` (`dispatch.c`):

```c
if (addr - TEXT_BASE < TEXT_SIZE && MR8(addr) == 0xff && MR8(addr + 1) == 0x25){
    uint32_t slot = MR32(addr + 2), v = MR32(slot);
    if (v != addr && (v >= 0xF0000000u || v - TEXT_BASE < TEXT_SIZE)){
        g_stat_indirect_ok++;
        dispatch_indirect(c, v);
        return;
    }
}
```

Custo: 10 linhas, nenhum corpo novo, nenhum símbolo novo. O log imprime uma vez por alvo:
`[thunk] 0x008ab8af: jmp *0x012b9314 -> 0xf0000069 (IAT thunk outside the lift, re-dispatched)`.
Na rodada final aparecem **8** linhas de `[thunk]` (os dois alvos, várias chamadas do thread).

### 2.2 Os quatro alvos com prólogo próprio — todos são funções reais

Verificado nos bytes (não é palpite): `0x004067a3` começa **depois de um thunk `ff 25`**,
`0x008cb547`, `0x008f8b6c` e `0x008fe511` começam **depois de um `ret`** — os quatro são entradas
de função, não caudas:

| alvo | prólogo | corpo liftado | epílogo |
|---|---|---|---|
| `0x004067a3` | `push ebx; push esi; mov ebx,edx; cmp ebx,3` | 13 blocos | `ret` |
| `0x008cb547` | `mov eax,ecx; dec dword [eax]` | 5 blocos | `ret 4` |
| `0x008f8b6c` | `push ebp; lea ebp,[esp-0x74]; sub esp,0xa4` | 19 blocos | `ret 4` |
| `0x008fe511` | `push ebx; push esi; xor ebx,ebx` | 3 blocos | `ret 4` |

`missing_targets.txt` + `tools/lift_missing.py` (rodado pelo `build_f3d.sh`) geram
`sub_missing.c`. **O `ret N` de cada um é o que conserta o drift**: com o call engolido, os
`N*4` bytes de argumento ficavam na pilha do chamador.

### 2.3 O cluster `0x8cb4xx` (oito accessors) — símbolo indefinido virava `call 0`

O primeiro gate com os quatro liftados morreu em **SIGSEGV `addr=(nil)`** com a pilha em
`sub_008cb50d` chamado de `0x008f8cb1` (dentro do corpo de `0x008f8b6c`). Causa: o corpo liftado
de `0x8f8b6c` chama `0x8cb4d2/0x8cb50d/0x8cb50e/0x8cb511/0x8cb526/0x8cb52a/0x8cb52e/0x8cb543`,
que **não existem no lift** (são funções minúsculas encostadas umas nas outras). O link usa
`--unresolved-symbols=ignore-all`, então cada chamada virava um slot `.plt.sec` ZERADO →
`call 0`. Os oito foram para a lista (todos com `ret`/`ret 4` próprios) e o SIGSEGV sumiu.
`linkholes.sh` já denunciava isso (`$BIN.holes.module`) — a lição é ler a lista inteira, não só
as 25 primeiras linhas (foi assim que `guest_yield_begin`, §3.2, passou batido na primeira vez).

---

## 3. Winsock: `bfh_winsock.c` (o stub de `bfh_stubs.c` era o muro)

### 3.1 O que estava lá e o que passou a estar

`bfh_stubs.c` tinha `int winsock_call(...){ return 0; }` — **todo** nome `ws2_32`/`netapi32` caía
em UNIMPLEMENTED e voltava 0. Para `WSAWaitForMultipleEvents` "0" significa *"o índice 0 está
sinalizado"*, então o thread de espera processava o primeiro evento em laço (giro), e o
`WSAResetEvent`/`WSAWaitForMultipleEvents` com `nargs=0` na tabela ainda vazavam a pilha.

`bfh_winsock.c` (novo, 1 writer) implementa, com semântica de Windows:

* `WSAStartup` (WSADATA de 400 bytes preenchido, refcount), `WSACleanup`, `WSAGetLastError`/
  `WSASetLastError` no TEB+0x34 (o mesmo slot de `GetLastError`).
* Eventos: `WSACreateEvent`/`WSASetEvent`/`WSAResetEvent`/`WSACloseEvent`/
  `WSAWaitForMultipleEvents`. **Não há lógica de espera duplicada**: os handles são objetos
  `OB_EVENT` da tabela única de `win32_ext.c` e a espera é `win32_obj_wait_multi()`, o *mesmo*
  laço que `WaitForMultipleObjects` usa (extraído dos dois handlers, sem mudar semântica).
  Um evento criado por `CreateEventA` e esperado por `WSAWaitForMultipleEvents` funciona — como
  no Windows.
* Sockets: BSD real, `O_NONBLOCK`+`FD_CLOEXEC`; `socket/bind/listen/connect/accept/send/sendto/
  recv/recvfrom/shutdown/setsockopt/getsockopt/getsockname/getpeername/ioctlsocket/select`.
  Nada bloqueia com o lock do guest na mão (`guest_wait_begin/end`).
  `bind()` só aceita `127.0.0.1`/`0.0.0.0` e diz isso no log quando recusa.
* `gethostbyname/gethostname/inet_addr/inet_ntoa` e byte-order.
* `NETAPI32!Netbios`: NCBENUM/NCBRESET/NCBASTAT com o MAC do adaptador; o resto `NRC_ILLCMD`.

### 3.2 O bug que eu mesmo introduzi (e como apareceu)

A primeira versão chamava `guest_yield_begin()` — que é **`static`** em `win32_ext.c`. O símbolo
ficou indefinido, o link transformou a chamada num slot zerado e o gate morreu em
`SIGSEGV addr=(nil)` **exatamente** naquela chamada (o log mostrava `select: about to poll` e
nunca `yielding done`). Conserto: usar o par exportado **`guest_wait_begin/guest_wait_end`**.
Prova: `nm /tmp/bfh-crt | grep guest_yield` hoje só acha os `t` locais, e o `.holes.module` do
build não tem nenhum símbolo de `guest_*`.

### 3.3 O `select` com os argumentos deslocados em um

Achado na segunda rodada (`/tmp/R30c_gate.log`): eu lia
`pset[3] = { A(c,0), A(c,1), A(c,2) }` — mas `A(c,0)` é **`nfds`**, não `readfds`. O guest chama
`select(1, NULL, &writefds, &exceptfds, &timeout)` (`0x008ac94a..0x008ac973`) e o handler tratava
`&writefds` como `exceptfds` e `&exceptfds` como `timeval` (`tmo=1511735 ms`, um lixo). Conserto
`pset = {A(c,1), A(c,2), A(c,3)}, pt = A(c,4)` + teto de 60 s no timeout. Medição depois:

```
[net] select(rd=0x00000000[0] wr=0x05feea08[1] ex=0x05feeb0c[1] tmo=0 ms) -> 2 fds
[net] select -> 1 ready (now 0/1/0)
```

### 3.4 `nargs` exatos na `fix[]` (a classe de bug das rodadas anteriores)

Todas as funções `ws2_32`/`netapi32` são `__stdcall` e **nenhum call site pops**. Estavam em 0
na `impargs.c`: `WSASetLastError`, `WSAResetEvent`, `WSAWaitForMultipleEvents` (o que girava o
thread), `WSASetEvent`, `WSACloseEvent`, `WSAGetOverlappedResult`, `WSARecv`, `WSARecvFrom`.
Foram para a `fix[]` de `win32_init`: 1/1/5/1/1/5/7/9. `WSAStartup` (2), `Netbios` (1),
`WSACreateEvent` (0) já estavam certos. Contagem conferida nos call sites:
`0x008ac2ce` empurra 2, `0x008ac1b2` empurra 5, `0x008ac203` empurra 1, `0x009f32b9` empurra 1.

### 3.5 `WS2SELFTEST=1` — PASS, 0 falhas

Mesmo padrão dos `CRYPTSELFTEST`/`HTTPSELFTEST` das rodadas anteriores: chama os handlers de
verdade com a pilha montada na memória guest e lê o **`nargs` da tabela de imports** (não de uma
constante), então uma entrada de `fix[]` ausente aparece como FAIL. Mede também o `esp+=` que o
`win32_call` faria:

```
[ws2sel] table WSAStartup               nargs=2 (want 2)  OK      ... 16 nomes ...
[ws2sel] WSAStartup -> 0 wVersion=0x0002 wHigh=0x0202 esp+=8  OK
[ws2sel] WSACreateEvent -> 0x00a00001 esp+=0  OK
[ws2sel] WSAWaitForMultipleEvents(none signaled) -> 0x102 (WSA_WAIT_TIMEOUT) esp+=20  OK
[ws2sel] WSASetEvent -> 1 esp+=4  OK
[ws2sel] WSAWaitForMultipleEvents(signaled) -> 0x0 (index 0) esp+=20  OK
[ws2sel] WSAResetEvent -> 1 esp+=4  OK ; [ws2sel] WSACloseEvent -> 1 esp+=4  OK
[ws2sel] WSAWaitForMultipleEvents(bogus handle) -> 0xffffffff last_error=6 (WSA_INVALID_HANDLE)  OK
[ws2sel] Set/GetLastError -> 1234 esp+=4/0  OK
[ws2sel] Netbios(NCBENUM) -> 0 num_lana=1 esp+=4  OK
[ws2sel] WSACleanup -> 0 esp+=0  OK
[ws2sel] PASS (0 failures)
```

Nota honesta: a primeira execução deu **5 FAIL** — todos do próprio selftest, que punha o handle
do evento (e o ponteiro do NCB) no slot errado da pilha (`sp+4` em vez de `sp`, que é onde o
argumento 0 fica depois de o `win32_call` consumir o endereço de retorno). Os handlers estavam
certos; corrigi o teste.

---

## 4. `MSVCR90!asctime` + `!printf` (o log do próprio jogo)

O caminho novo passou a chamar o logger do front end:

```
0x8ca31f  _time64(&t)
0x8ca329  _localtime64(&t)
0x8ca330  asctime(tm)      -> "Www Mmm dd hh:mm:ss yyyy\n"; o código pula 11 chars e corta
0x8ca355  printf("%s: %s", "hh:mm:ss", mensagem)
```

`asctime` (struct `tm` de nove ints) e `printf` (`__cdecl` variádico: o call site faz
`add esp,0xc`, então o `nargs` fica 0) entraram em `win32_ext.c`. Efeito no gate: **154 linhas
`[printf]`** com o texto **do jogo** (70 transações `MemCheck`) — é por elas que se lê o
protocolo da §5.

## 5. O que o front end faz agora (medido, 300 s)

```
[net] WSAStartup(2.0) -> 2.0  (startup #1)
[net] socket(af=2, type=2, proto=0) -> 0x5a0c0004 (fd 6)      # UDP
[net] bind(0.0.0.0:0) -> bound
[net] sendto(h=0x5a0c0004 len=132 to 239.255.255.250:1900) -> 132 bytes   # SSDP/UPnP
[net] socket(af=2, type=1, proto=0) -> 0x5a0c0008 (fd 7)      # TCP
[net] bind(0.0.0.0:0) -> bound
[net] connect(h=0x5a0c0008, addr=0x131568f0, len=16) sock=ok
[net] select(...) -> 2 fds ; select -> 1 ready (now 0/1/0)     # o guest espera a conexão
[net] send(h=0x5a0c0008 ... len=52) -> 52 bytes
[printf] ... conn made
[printf] ->N req fsys 0xc0000001 {TXN=Hello, clientString=bfwest-pc, sku=125170, locale=en_US,
                  clientPlatform=PC, clientVersion="1.42.217478.0 ", SDKVersion=5.0.0.0.0,
                  protocolVersion=2.0, fragmentSize=8096, clientType=client-noreg}
[printf] <-N res fsys 0x80000001 {TXN=Hello, domainPartition.domain=eagames,
                  domainPartition.subDomain=bfwest, curTime=Nov-22-2026}
[printf] ... <-A fsys {TXN=MemCheck, memcheck.[]=0, salt=...}
[printf] ... ->R res fsys 0x80000000 {TXN=MemCheck, result=}      # a cada 8 s, até o timeout
```

Quem responde é o mock que o POC já traz — `poc/venv/bin/python fesl_poc.py --port 18270 --tls
auto` (mais `theater_poc.py` em 18275, `magma_https.py` em 443). Ou seja: **o cliente Magma do
front end completou o handshake FESL e sustentou o keepalive por 5 minutos** — sem parar, sem
giro, sem crash. O `connect` devolve `EINPROGRESS` e o guest recebe `WSAEWOULDBLOCK` (é o que o
Windows responde a um connect não-bloqueante); o `select` de escrita logo depois é o próprio
jogo confirmando a conexão.

As duas threads do R29 (`entry=0x008ac090`, `0x008ab85a`) continuam nascendo e agora têm trabalho
real: recv/send no socket e `select` no caminho do `stat`. `WSAWaitForMultipleEvents` não aparece
mais como UNIMPLEMENTED — o thread de espera para de girar porque a espera é a mesma de
`WaitForMultipleEvents` (200 fatias de 1 ms → `WAIT_TIMEOUT` honesto) em vez de "índice 0
sinalizado".

---

## 6. O que **não** aconteceu (honestidade)

`[SetTexture]`, `[draw]` e `[font]` continuam **0** em todos os runs desta rodada. O front end
está vivo e falando com o backend, mas a **submissão de geometria não é alcançada** — o gate
global continua sendo o card C (`t_8021cd65`). Não declarei o jogo rodando em nenhum momento.

## 7. Próximo muro (nomeado, medido, não consertado)

1. **`sub_008ba509` tinha um switch sem `JTSWITCH`** — *este foi consertado aqui*: o tail dispatch
   para `0x008ba55a` era engolido (e o dispatcher ainda fazia `POP32` num frame sem retorno):
   `SIGSEGV addr=(nil)`, `eip=0`, `esp=0xffffffa2`. `JTSWITCH=1 tools/lift.py bfheroes.exe 0x8ba509`
   gerou `sub_008ba509_full.c`; o `build_f3d.sh` renomeia o símbolo no `shard_0033.o` para
   `sub_008ba509_partial`, igual ao caso do `sub_00401078`/`shard_0010`. Depois disso o gate de
   300 s nunca mais caiu.  (A rodada final, binário `e3fe5e38…`, `EXIT=124` = o timeout do
   gate: 300 s sem crash.)
2. **UNIMPLEMENTED que ainda restam (36 nomes)** e que passam pelo caminho novo:
   `MSVCR90!_localtime64_s`, `!strftime`, `!_splitpath`, `!_onexit`/`!__dllonexit`,
   `!__getmainargs`, `!_malloc_crt`, `!_crt_debugger_hook`; `USER32!GetKeyState/GetFocus/
   InflateRect/SetWindowRgn/RegisterWindowMessageA/LoadImageA/LoadCursorFromFileA`;
   `GDI32!CreateSolidBrush/CreateRoundRectRgn`; `KERNEL32!GlobalAlloc/GlobalLock/
   GlobalMemoryStatusEx/GetComputerNameA/FindFirstChangeNotificationA`;
   `MSVCP90!?sputc/?sputn/?uncaught_exception`; `d3dx9_29!D3DXCreateTexture/
   D3DXLoadSurfaceFromMemory/D3DXLoadSurfaceFromSurface`; `ole32!StringFromGUID2`;
   `EasyWeb.dll!*` e `MemoryDll.dll!*`.
3. **Geometria**: depois dos buracos de CRT/UI acima é que se pode esperar `SetTexture`/`draw`.
   O caminho mais curto medido hoje é o do menu (`D3DXCreateTexture`/`D3DXLoadSurface*` são os
   primeiros da lista que a UI chama).
4. **Depois do handshake o thread principal entra num trecho longo de script do SwiffPlayer.**
   Medido no run de ~15 min (`/tmp/R30_long.log`): os `MemCheck` continuam de 8 em 8 s até
   ~min 11 e depois o log para, com o processo a **101 % de um core** (RSS 835 MB, sem
   `[setctor]` novo). `gdb -p` mostra o thread 1 executando código **liftado do SwiffPlayer**
   (`sub_7059c065` → `sub_7059c464` → `sub_705aaec6` → `win32_call`) — a cada amostra um ponto
   diferente do mesmo trecho, ou seja, **execução e não espera** — enquanto o thread 2 dorme no
   `g_guest` e o thread 3 espera uma critical section. O run do card anterior que morreu em
   `/GS` acusou **10 058 638 chamadas de import** em ~5 min, o que é compatível com um laço de
   ActionScript pedindo imports. Não é giro de espera: é trabalho (ou um laço) do VM do Flash.
   Nomear isso é o próximo card; um `W32TRACE=<skip>:<n>` alto (ou instrumentar `win32_call` por
   nome) diz qual import domina.
5. **SSDP para 239.255.255.250:1900**: o jogo faz descoberta UPnP. Aqui o `sendto` é real e sai
   na rede local do host; se o próximo round quiser um runtime hermético, é aí que se decide
   (bloquear e devolver `WSAENETUNREACH` é honesto, mas muda o fluxo do jogo — não mudei sem
   medir).

## 8. Arquivos tocados nesta rodada

* **novo** `bfh_winsock.c` — WS2_32/NETAPI32 (§3).
* `bfh_stubs.c` — os stubs `winsock_call`/`winsock_report` saem.
* `win32_ext.c` — os sete `win32_ev_*` + `win32_obj_wait_multi` (extraídos de
  `CreateEventA/SetEvent/ResetEvent/WaitForMultipleObjects`, que passam a chamá-los);
  `printf` e `asctime`.
* `win32.c` — 8 `nargs` de `ws2_32` na `fix[]`.
* `dispatch.c` — o caminho de `[thunk]` `ff 25 <slot>` (§2.1).
* `missing_targets.txt` — 4 funções + 8 accessors + 3 de segunda medição (todas com o porquê).
* `build_f3d.sh` — `bfh_winsock` na lista de fontes, `sub_008ba509_full` e o `objcopy` do
  `shard_0033.o`.
* **novo** `sub_008ba509_full.c` (lift com `JTSWITCH=1`).
* `ESTADO.md` + este anexo.

Não toquei `com.c`, `gen/`, `/root/bfh-recovery` nem `/root/pool/projects/bfh-browser`.
