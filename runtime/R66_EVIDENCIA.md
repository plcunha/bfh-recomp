# R66 — o pump existe: o transporte do 18567 drena e responde pelo próprio código do engine (card t_399ca3dd)

Binário FINAL: `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `78c5bbb71bb00e05f3d87e01a70bf804`**,
**594 463 608 B** (R65 era `bccbfc4a7574da3a24cb6846449b3343`, 594 458 536 B → **+5 072 B** = o HLE
novo). `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` (intacto).

Baseline **sem nenhum knob** (`/tmp/R66_base_noknob.log`): **exit 0, 0 SIGSEGV, 0 `[missing]`,
35 `SettingsManager.`, 367 `vsprintf_s`**, 5 UNRESOLVED, 1 `bad string`, `guest exit(0)
ret=0x008ae335`, **zero** linhas `[netpump]`/`[netlisten]` — idêntico ao R65.

---

## 1. Resposta curta

O muro do card caiu e está medido: **o transporte do 18567 deixou de ser inerte**. Com
`NETLISTEN=2 NETPUMP=1`, cinco datagramas enviados de fora são **drenados** (Recv-Q do kernel volta
a **0**), **cada um vira um evento do pump** com o endereço de origem lido do próprio objeto do
engine, e **cada um é respondido pelo `sendto` do jogo** (`vt+0x08` = `0x831671`), com o contador de
pacotes do objeto subindo de 0 a 5. O cliente recebe **5/5** ecos.

A/B no mesmo binário, mesma rodada, só o knob de diferença:

| rodada | knob | Recv-Q depois de 5 datagramas | respostas | veredito |
|---|---|---|---|---|
| `/tmp/R66_nopump.log` | `NETLISTEN=2` | **4800 B, parado 10 s** | **0/5** | transporte inerte (o muro do R65) |
| `/tmp/R66_gate.log` | `NETLISTEN=2 NETPUMP=1` | **0 B** (drenado) | **5/5** | **pump OK** |

E mais: 3 clientes distintos → **3 peers, 3/3 ecos para o cliente certo** (`R66_mc.txt`); rajada de
**200 datagramas** → fila (191 KB) zerada em **2,3 s**, **200/200 ecos distintos**, contador 0→200
(`R66_flood.txt`); latência de dreno por `/proc/net/udp` **17–287 ms** em 6/6 envios (`R66_lat.txt`).

---

## 2. O que foi implementado (1 arquivo, 5 pontos, 1 knob)

`bfh-runtime/bfh_winsock.c` (1095 → 1309 linhas; nada mais foi tocado — `main.c` já chamava
`netlisten_install()` desde o R65, e é de lá que o pump se instala):

| ponto | o que faz |
|---|---|
| seção nova `NETPUMP` no fim do arquivo | `np_pump` (drena), `np_deliver` (registra o peer e responde), `np_tick` (gancho do `gameserver vt+0xc`), `np_maybe_pump` (gancho do poll do WS2_32), `np_install` |
| `nl_stub` → `nl_record(self, h, obj)` | guarda os três valores que o pump precisa (netserver, handle do guest, objeto de transporte) |
| `winsock_call` (topo) | para `recv`/`recvfrom`/`select`/`WSARecv`/`WSARecvFrom` do ws2_32 chama `np_maybe_pump(c)` — **é o que dá latência de ms** |
| `netlisten_install` | `np_install()` no fim; e, se `NETLISTEN` não existe, ainda chama `np_install()` para o caso `NETPUMP` sozinho **avisar e não instalar** |
| `dispatch_patch(0x004f0345, np_tick)` | gancho no `gameserver vt+0xc` (o laço do servidor), que roda o pump antes do corpo original (`sub_004f0345` → corpo liftado) |

O recv e o send são os **do engine**, chamados com `call_guest` na thread do guest com o GIL na mão
(o mesmo mecanismo que o `qsort` comparador e o `mapadd` já usam; `call_guest` salva e restaura a
CPU inteira):

```
recv: call_guest(this = objeto de transporte, args = {buf_guest, 1024})  em 0x00831734 (vt+0x0c)
      → recvfrom(socket+0x14, buf, len, 0, &this->0x38, &len16)
        ou seja: grava o endereço de ORIGEM em +0x38 -- exatamente para onde o send manda
        quando +0x34 == 0 (o ctor deixa +0x34 = 0).
send: call_guest(this = objeto, args = {buf_guest, len}) em 0x00831671 (vt+0x08)
      → sendto(socket+0x14, buf, len, 0, +0x18 se +0x34 != 0 senão +0x38, 16)
      → incrementa o contador de pacotes do objeto (+0x5c)
```

Buf do datagrama: `operator new` **do jogo** (`0x0040329c`, 0x800 B, alocado no primeiro pump e
nunca liberado) — mesma regra do objeto de transporte do R65: heap do engine, dono é o engine.

Por que não trava o frame: o socket do listener já é `O_NONBLOCK` (`sock_setup`, no topo do
arquivo), então recv sem datagrama devolve `-1/WSAEWOULDBLOCK`; `0x831734` chama `0x830fd6`
(`WSAGetLastError` + `WSASetLastError(0)`) e devolve **0** — o pump interpreta 0 como "nada na fila"
e sai. Medido nas duas rodadas: **0 SIGSEGV**, nenhuma linha de fault nova, jogo estável até o
`timeout`.

### A/B de cadência (por que o gancho no laço do servidor, sozinho, não bastava)

O laço do servidor **não é** um tick de frame estável: no `R66_iso.txt` havia só **200–400**
chamadas ao `vt+0xc` em toda a rodada (e ele quiesce depois do load), o que dava drenos de ~2,8 s de
atraso e datagramas parados na fila. A drenagem que resolve vem do **caminho de poll do WS2_32**: o
front end passa a vida em `recvfrom`/`select` nos próprios sockets (o strace de uma rodada mostrou
~240 mil chamadas `recvfrom` em ~20 s). Cada uma dessas chamadas é um ponto de drenagem, com
rate-limit de 1 por 2 ms dentro de `np_maybe_pump`. O gancho do `vt+0xc` ficou como drenagem extra.

---

## 3. Prova medida (rodada canônica, comando do card)

`/tmp/R66_gate.log` = comando do card + `NETLISTEN=2 NETPUMP=1`, `timeout 110` → exit **124**
(servidor no laço). Enquanto rodava (`R66_probe_pump.txt`):

```
[gate] listener no 18567 em ~29200 ms
[probe] ss -uanp antes: ['UNCONN 0 0 0.0.0.0:18567 ... users:(("exe",pid=3645856,fd=8))'] Recv-Q=0
[probe] t=1795442464422 enviado 5 B b'R66-0'      (idem R66-1..R66-4, 500 ms de intervalo)
[probe] t=1795442466986 Recv-Q logo apos os envios: 0
[probe] t=1795442466986 RESPOSTA de 127.0.0.1:18567 b'R66-0'
[probe] ... b'R66-1' ... b'R66-2' ... b'R66-3' ... b'R66-4'
[probe] t=1795442467050 ss -uanp depois (10.0s): Recv-Q=0
[probe] respostas: 5/5
[probe] VEREDITO: PUMP OK -- drenou a fila (Recv-Q 0) e respondeu por todos
```

(o `latencia=` que o `probe18567.py` imprime é medida do envio até o cliente COMEÇAR a ler — é o
tamanho da janela de espera do próprio script, não a latência do dreno; a latência real está em §4,
medida pelo `/proc/net/udp`.)

E o lado do jogo, no mesmo log (linhas 5415–5712; carimbos `t=` em ms de relógio de parede, baixos
32 bits — comparados com os do cliente dão **100–500 ms** de atraso por datagrama):

```
[netpump] buffer de datagrama no heap do engine: 0x122aa420 (0x800 B)
[netpump] t=146134927ms rx #1 5 B de 127.0.0.1:38444 (peer novo) hex 5236362d30
[netpump] tx echo 5 B -> 127.0.0.1:38444 send=1 contador+0x5c 0->1
[netpump] t=146135439ms rx #2 5 B de 127.0.0.1:38444 hex 5236362d31
[netpump] tx echo 5 B -> 127.0.0.1:38444 send=1 contador+0x5c 1->2
... (até rx #5 / contador 4->5, t=146136751ms)
[netpump] hb t=146189256ms chamadas=1600 busy=0 datagramas=5 respostas=5 peers=1 fila=0
```

Contraprova no MESMO binário sem o knob (`R66_probe_nopump.txt`): `Recv-Q 4800` logo depois dos
envios, **4800 depois de 10 s**, `0/5` respostas — o transporte inerte do R65, reproduzido.

### Metria independente de relógio (`R66_lat.txt`, `/proc/net/udp`)

`LAT-0..5` enviados um por vez; a linha `:4887` do `/proc/net/udp` volta a `00000000:00000000` em
**252,3 / 218,0 / 168,9 / 286,7 / 17,2 / 244,3 ms** e **cada envio tem o eco de volta**.

### Vários peers (`R66_mc.txt`)

3 sockets distintos (`60176`, `51249`, `42976`) mandam 1 datagrama cada: `rx #1/#2/#3 (peer novo)`
no mesmo tick, `tx echo` para **cada porta de origem** e `3/3 OK` no cliente (cada um recebe o seu
próprio payload, não o de outro).

### Rajada (`R66_flood.txt`)

200 datagramas de 16 B enviados em 2 ms → `/proc/net/udp` `0002EE00` (191 KB) → **zerado em
2 275 ms**, `contador+0x5c` 0→200, **200/200 ecos distintos**. Throughput de dreno ≈ **90
datagramas/s** com `NETPUMP_BURST=16` — o limite é a cadência do poll do front end, não a fila.

---

## 4. Três premissas do card que a medida estática corrigiu (com endereço)

1. **`0x831948` NÃO é "o registro de peers que recebe datagrama".** É um **resolvedor de endereço**:
   `this` = `netserver+0x54c` **que é uma `std::string`** (buffer em `+4`, tamanho em `+0x14`,
   capacidade em `+0x18` — é assim que `0x8314ab` a lê), no formato `"host:porta"`. `0x831948`
   separa no `:` com `substr` (`0x12b9638`), converte a porta (`0x12b98c0`) e o host
   (`inet_addr 0x12b9c88`, senão `gethostbyname 0x12b9c94`) e **registra cada endereço resolvido**
   com `0x832052` (insert na lista do registry). Devolve **0** = resolveu/registrou, **1** = nada a
   resolver (caminho `0x8319e9…0x831a00`); os dois call sites (`0x827402` dentro de `0x827374` e
   `0x827867` dentro de `0x82782f`) passam `ecx = netserver+0x54c`, `edx = &sockaddr de saída` e
   `a1 = 0`. Ou seja: **não há sink de datagrama no exe** — nenhuma função recebe (buf, len, origem).
2. **`0x826d44` não é um timer de frame**: é "ms desde o start" (`QueryPerformanceCounter` via
   `0x12b9224`, divide por `[obj+8]`, multiplica por `0xde7fa0`, chama `0x8ae646`). O gancho
   sugerido no card não teria cadência nenhuma.
3. **A vtable do transporte está completa e mapeada** (`0x00e6e060`): `+00` `0x831ebc` (dtor),
   `+04` `0x8311e3`, `+08` **`0x831671` send**, `+0c` **`0x831734` recv (com origem em `+0x38`)**,
   `+10` `0x8316f9` (recv sem origem), `+14` `0x8312ac` (`connect(porta)`: põe `+0x34 = porta != 0`,
   `SO_REUSEADDR`, sockaddr remoto em `+0x18`), `+18` `0x831655` (`setAddress`: copia para `+0x38`,
   zera `+0x34`), `+1c` `0x8313a5` (devolve `+0x38`), `+20` `0x83139b` (porta de um sockaddr),
   `+24` `0x831eac`, `+28` `0x8313a9` (parâmetros), `+2c` `0x831341` (`+0x54` = conectado),
   `+30` `0x8317b4` (`setConnected`), `+34` `0x831d86` (`+0x10` = tamanho da lista de peers do
   transporte). O caminho de envio **do servidor** existe e é `NetServer::sendTo` (`0x8272d2`,
   `ret 0x10` = `(ip_string, porta, buf, len)`), que faz `vt+0x18` (setAddress) e depois `vt+0x08`
   (send) — **o mesmo `vt+0x08` que o pump usa**. Quando existirem peers no engine, é essa função
   que vai falar pelo transporte.

Consequência honesta: o pump **usa o transporte que existe** (recv do engine → peer → send do
engine), mas **não existe, neste build, quem interprete o datagrama** como mensagem de jogo. O que o
pump entrega hoje é: drenagem real, tabela de peers por `ip:porta` no HLE, e resposta pelo `sendto`
do jogo (eco). O próximo muro é o **protocolo** (§8).

---

## 5. Efeito colateral medido (documentado)

`0x831734` grava o endereço de **origem** em `this+0x38` — que é também o campo que o engine usa
como **endereço local** (`vt+0x1c` = `0x8313a5` devolve `this+0x38`, e `vt+0x18` = `0x831655`
escreve nele). Depois do primeiro datagrama, `getLocalAddress` do transporte passa a devolver o
último peer. Isso **não é bug do pump**: é como o transporte do cliente do próprio exe funciona (ele
manda para `+0x38` justamente porque o recv escreve a origem ali), e é o que faz o eco ir para o
remetente certo. Ficou registrado aqui porque qualquer netcode futuro que consulte o endereço local
desse objeto vai ver o último peer.

---

## 6. Rodadas e invariantes

| log | knobs | exit | SIGSEGV | `[missing]` | SettingsManager. | vsprintf_s | `vt+0xc` | listener | dreno |
|---|---|---|---|---|---|---|---|---|---|
| `R66_base_noknob.log` | **nenhum** | **0** | 0 | 0 | 35 | 367 | 0 | não | — |
| `R66_pumponly.log` | `NETPUMP=1` (sem `NETLISTEN`) | **0** | 0 | 0 | 35 | 367 | 0 | não | recusa (1 linha) |
| `R66_nopump.log` | card, `NETLISTEN=2` (70 s) | 124 | 0 | 1 | 0 | 4 362 | 608 | sim | **não** (Recv-Q 4800 parado) |
| `R66_gate.log` | card + **`NETLISTEN=2 NETPUMP=1`** (110 s) | 124 | 0 | 1 | 0 | 4 716 | 1 671 | **sim + objeto** | **sim (0 B, 5/5)** |
| `R66_lat.log` | idem (120 s, morto à mão) | — | 0 | 0 | 0 | 4 241 | 251 | sim | **sim (6/6, 17–287 ms)** |
| `R66_mc.log` | idem (100 s) | — | 0 | 0 | 0 | — | — | sim | **sim (3 peers, 3/3)** |
| `R66_flood.log` | idem (100 s) | — | 0 | 0 | 0 | — | — | sim | **sim (200/200 em 2,2 s)** |

`[fatal] host fault` = demand paging do runtime (o handler comita a página e retorna): 32 no
baseline (32 também com `NETPUMP` sozinho), 49 no gate — mesma ordem do R65 (48), nenhum fault novo
no caminho do pump. `SettingsManager.` = 35 só no caminho sem knob (é o comportamento do R64/R65).
`pumponly` = baseline + **1** linha de aviso e nada mais.

---

## 7. Knobs (todos desligados por padrão)

| knob | efeito |
|---|---|
| `NETPUMP=1` | liga o pump (**exige `NETLISTEN=2`**; sozinho, avisa e não instala) |
| `NETPUMP_REPLY=0` | não responde: só drena e registra (para medir o dreno puro) |
| `NETPUMP_BURST=<n>` | datagramas drenados por chamada (default 16) |
| `NETPUMP_LOG=<n>` | loga os n primeiros datagramas/respostas (default 32; depois, 1 a cada 100) |
| `NETPUMP_DIAG=<n>` | diagnóstico das n primeiras chamadas: handle, slot, host fd, `FIONREAD`, resultado do recv |
| `NETLISTEN=1\|2`, `NETLISTEN_ADDR=<ip>` | do R65 (sem mudança) |

Reprodução:

```
cd /root/bfh-work/poc/game && \
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero' \
LVLSTACK=1 READNAMEFIX=1 STRGUARD=1 SRVDBG=1 SRVFORCE=ded MAPADD='seaside_skirmish,gpm_tdm' \
NETLISTEN=2 NETPUMP=1 nice -n 19 timeout 110 /tmp/bfh-crt ./bfheroes.exe > /tmp/R66_gate.log 2>&1 &
# esperar ~28 s (o listener nasce no GameServer::start), então:
ss -uanp | grep 18567                                    # UDP! `-t` nunca mostra esta porta
python3 -c "import socket;s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);s.settimeout(2);\
s.sendto(b'R66',('127.0.0.1',18567));print(s.recvfrom(64))"   # Recv-Q 0 e o eco de volta
```

Cuidado ao rodar duas instâncias: com `SO_REUSEADDR` as duas conseguem `bind` no mesmo
`0.0.0.0:18567` e o kernel entrega o datagrama a **uma** delas; mate a anterior
(`pkill -9 -x exe`) antes de cada rodada — foi a causa de duas medidas confusas no meio do R66.

---

## 8. O muro seguinte, com endereço

**Ninguém neste build interpreta o datagrama.** O pump já entrega (buf, len, origem) para o HLE,
mas do lado do engine não existe função que consuma isso: (a) `0x831948` é resolvedor de endereço
(§4.1), não sink; (b) a lista de peers do network server fica em `netserver+0x14` (a lista que
`0x8276f1` percorre e `0x82790f`/`0x8278b8` operam) e **só é alimentada** pelo caminho do
resolvedor (`0x832052`); (c) o objeto **peer** (família `0x848xxx`: `0x848716` liga o transporte ao
peer, `0x8488eb` envia por peer, `0x829860` busca peer por chave) não tem criador alcançável sem a
fábrica do transporte (`vtable 0x00e6e8d0`), que o R65 provou não existir aqui; (d) `vt+0x0c`
(recv) continua com **zero call sites** no `.text`.

Dois caminhos, agora com custo menor do que no R65:

* **Servir de verdade pelo HLE**: implementar o protocolo do 18567 (o que o cliente do BFH manda e
  espera) dentro de `np_deliver` — é onde o pump já está; o estado do jogo (entidades, times,
  tickets) teria de vir do engine por chamadas `call_guest` (o `GameServer`/`LevelManager` existem,
  `0x4e54c0`/`0x51415e` devolvem 1).
* **Servidor por fora**: falar o protocolo num processo host (como o `fesl_server.py` em
  18270/18275) e usar o listener do jogo só como prova de vida — mas aí nada do netcode do exe é
  exercitado.

O que **não** é mais muro: o listener, o socket, o handle do guest, o objeto de transporte, o recv,
o send, a drenagem da fila, a resposta ao remetente, múltiplos peers e a rajada.

---

## 9. Regras respeitadas

`nice -n 19` em tudo; **1 writer** no `bfh-runtime` (só eu nesta rodada); `/root/bfh-recovery` e
`/root/bfh-pool/projects/bfh-browser` **não tocados**; `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7`; knobs env-gated e **desligados por padrão** (baseline sem knob
idêntico ao R65, §6); build incremental (`./build_f3d.sh` + `cp /tmp/bfh-f3d /tmp/bfh-crt`);
18270/18275 de pé; 18567 só existe com `NETLISTEN` ligado; `NETPUMP` sem `NETLISTEN` é no-op que
avisa.
