# RECEITA DE INTEGRAÇÃO — servidor + cliente do BFH no `/tmp/bfh-crt`

Binário: `/tmp/bfh-crt` md5 **`557c5cdc17dab973fd00db191b7bf07d`** (R83 = R82 + o lift
`sub_008c23ca` com JTSWITCH=1; backup do R82 em `/tmp/bfh-crt.r82`; build: `OUT=/tmp/bfh-r83
./build_f3d.sh`).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` — **não pode mudar**.
Diretório de jogo: `/root/bfh-work/poc/game` (é onde `bfheroes.exe`, `RendDX9.dll`,
`SwiffPlayer.dll`, `dice_py.dll` e `mods/bfheroes/` moram).
Pré-requisito: o PoC FESL escutando **18270/TCP** e **18275/TCP** (`ss -tlnp | grep -E '1827[05]'`).

> Esta receita tem **três variantes** do "servidor". A (literal) é o caminho de HOST do
> próprio jogo. B é o servidor de protocolo que fala o dialeto do `NetClient` (o par do
> cliente que estamos liftando). **C é a que vale hoje**: `R100_server.py` com
> `MAPA=4 MAPB=4` e o handshake **por socket** (§ Variante C no fim do arquivo).
> **O servidor certo é o `R100_server.py` — o `R83_server.py` está OBSOLETO**: ele manda um
> ACCEPT de 7 B só para o primeiro socket, não tem `MAPA/MAPB` (o pool de players nasce
> com capacidade 0) e não faz o NPP por socket.

---

## 0. Limpeza (antes de qualquer coisa)

```bash
pkill -9 -x exe; pkill -9 tcpdump; sleep 1
ss -uanp | grep 18567 || echo "porta livre"
```
`exe` é o nome do processo do guest (o runtime re-executa como `exe`); **sempre** mate com
`pkill -9 -x exe` entre rodadas — com `SO_REUSEADDR` dois binds em `0.0.0.0:18567` fazem o
kernel entregar o datagrama a **uma** instância só (R66 §7), e você mede a rodada errada.

---

## Variante A — servidor = caminho de HOST do próprio jogo

### A.1 Suba o SERVIDOR primeiro (terminal 1)

```bash
cd /root/bfh-work/poc/game && \
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero' \
LVLSTACK=1 READNAMEFIX=1 STRGUARD=1 SRVDBG=1 SRVFORCE=ded \
MAPADD='seaside_skirmish,gpm_tdm' \
NETLISTEN=2 NETPUMP=1 NETPROTO=1 NETPROTO_LOG=128 NETPUMP_LOG=128 \
nice -n 19 timeout 200 /tmp/bfh-crt ./bfheroes.exe > /tmp/R83_A_server.log 2>&1 &
```

Espere o listener (leva ~20–40 s; `GameServer::start` é quem faz o bind):

```bash
for i in $(seq 1 120); do ss -uanp | grep -q ':18567 ' && break; sleep 1; done
ss -uanp | grep ':18567 '     # tem de mostrar "exe" em 0.0.0.0:18567
grep -E '\[netlisten\]|\[maplist\]' /tmp/R83_A_server.log | tail -5
```
Esperado no log do servidor:
```
[netlisten] vt+0x10 (...) port=18567 (cfg 18567) dedicated=1 -> udp 0.0.0.0:18567
[maplist] ... -> "seaside_skirmish" ... mode="gpm_tdm"
[netpump] NETPUMP=1: pump no gameserver vt+0xc (0x4f0345) ... NETPROTO=1
```

### A.2 Suba o CLIENTE (terminal 2, com o servidor de pé)

```bash
cd /root/bfh-work/poc/game && \
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=400 NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
GLDUMP=200,600,1200,1800 GLDUMPDIR=/tmp/match \
nice -n 19 timeout 120 /tmp/bfh-crt ./bfheroes.exe > /tmp/R83_A_client.log 2>&1
```

Terceiro terminal (captura, opcional mas é a evidência):

```bash
tcpdump -i lo -n -s0 -U 'udp port 18567' -w /tmp/R83_A.pcap
# (^C no fim do teste; -U faz o flush por pacote — sem ele um kill -9 perde o pcap)
```

### A.3 O que medir

```bash
tcpdump -nr /tmp/R83_A.pcap                       # sequência no fio
grep -E '\[netpump\]|\[netproto\]' /tmp/R83_A_server.log   # o que o servidor fez
grep -E '\[nc\] SEND|\[nc\] rx|\[tx\]' /tmp/R83_A_client.log  # o que o cliente fez
ls -la /tmp/match/                                # PNGs do gate
```

### A.4 Limpeza

```bash
pkill -9 -x exe; pkill -9 tcpdump; sleep 1
```

---

## Variante B — servidor de protocolo (`R83_server.py`) = dialeto do `NetClient`

O servidor do jogo (variante A) fala **NPP/1** (`HELLO/CHALLENGE/RESPONSE/DATA/ACK`,
`bfh_winsock.c` §NETPROTO). O `NetClient` liftado fala o dialeto **bit-packed** do BF2
(tipo 0..15, `R73_EVIDENCIA.md`). Para medir o handshake do `NetClient` de ponta a ponta o
par tem de ser o `R83_server.py`, que:

* manda o **accept tipo 2 com hdr=8** → 1º byte **`0x82`** no fio. O dispatch de pacote de
  sistema (`0x8e9365`) faz `0x8c2c8f` (lê o byte e subtrai `0x80`) e compara com `0x1c`
  unsigned (`0x8e93e1`); o accept do `R73_server.py` (`0x12`) vira `0x92` → *"Dropped
  packet because of invalid packet type"*. `0x82` → TYPE 2;
* decodifica e loga o nibble de tipo de **todo** datagrama recebido.

### B.1 Servidor (terminal 1)

```bash
pkill -9 -x exe; sleep 1
TAG=B nice -n 19 python3 /root/bfh-work/bfh-runtime/R83_server.py 18567 160 0x5A \
  > /tmp/R83_B_server.log 2>&1 &
```
(`ACCEPTHDR=8` é o default; `PROBES`/args extras são `delay:hex` para injetar tipos 5/7/15.)

### B.2 Cliente (terminal 2) — idêntico ao A.2

> **`FORCEJOIN_AT` é o frame em que o start-game (`0x408d3b`) é injetado.** Antes dele o
> front end desenha normalmente (é o que produz os PNGs). Com `FORCEJOIN_AT < ~600` a
> injeção chega antes do menu inicializar o hub de rede e o `NETCONN=8` cria a conexão
> nova (é o ramo que mede o TRANSPORTE); com `>= ~800` o jogo já tem o hub e o `0x408d3b`
> toma o caminho de "host". Para o gate use **`700`** (frames 200 e 600 saem antes do join).

```bash
cd /root/bfh-work/poc/game && \
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=700 FORCEJOIN_QUIT=1 FORCEJOIN_EXIT_SECS=8 \
NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
GLDUMP=200,600,1200,1800 GLDUMPDIR=/tmp/match2 \
nice -n 19 timeout 270 /tmp/bfh-crt ./bfheroes.exe > /tmp/R84_client.log 2>&1
```
Esperado (medido no R84): `[gl] present 200/600` + PNGs; `[tx] TRANSPORTE instalado` com
`[+0x164]` não-zero; `[nc] #N ENTRADA` sempre com o **mesmo** `self` e adapter não nulo;
`GM: Received host hello.`; no fim `[forcejoin] quit: …` e `client rc=0` (o watchdog
`FORCEJOIN_EXIT_SECS` só dispara se o teardown do front end destruído não completar).

O script pronto faz tudo (tcpdump + snapshot da tabela de dispatch):

```bash
TAG=R84G FJAT=700 MATCH=/tmp/match2 CLIT=270 SRVT=340 ./R83_proto.sh
```

### B.3 Snapshot da tabela de dispatch (com o cliente vivo)

A tabela de handlers de pacote de sistema fica em `conn8 + 0x268`, **stride `0x18`**
(`0x8e93ed: imul ecx,ecx,0x18; lea ecx,[ecx+edi+0x268]`), indexada pelo TYPE (0..0x1c):

```bash
CONN8=$(grep -o 'TRANSPORTE instalado: conn8=0x[0-9a-f]*' /tmp/R83_B_client.log | tail -1 | cut -d= -f2)
BASE=$(printf '0x%x' $(( CONN8 + 0x268 )))
nice -n 19 python3 /root/bfh-work/bfh-runtime/R72_guest.py <pid-do-exe> "$BASE" 84
```
Cada entrada = `{thunk, this, handler, 0, 0, 0}`.

---

## Resumo dos knobs

| knob | lado | efeito |
|---|---|---|
| `BFH_CMDLINE` | ambos | `bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero` (+ `+dedicated 1` no servidor) |
| `READNAMEFIX=1` | ambos | leitura de nome do soldier (R58) |
| `SRVFORCE=ded` + `MAPADD` | servidor | força o caminho dedicado e injeta a maplist |
| `NETLISTEN=2` | servidor | substitui o stub `0x826ee5` pelo bind UDP real em 18567 |
| `NETPUMP=1` | servidor | pump no `vt+0xc` do GameServer + drain no poll do WS2_32 |
| `NETPROTO=1` | servidor | camada NPP/1 (HELLO/CHALLENGE/...) em vez de eco |
| `NETINIT=3` | cliente | os 16 `create service` do jogo no hub |
| `NETCONN=8` | cliente | exercita a entrada de join do próprio jogo (`0x8ba16d`) |
| `NETOPIMPL=9` | cliente | `[0x11fc828]->vt[9]` = o op do ServiceHub, com a resposta (>=8) |
| `NETTRANSPORT=1` | cliente | instala o transporte em `[conn8+0x164]`: send=`sendto`, pump=`recvfrom` |
| `FORCEJOIN=1` `FORCEJOIN_AT=400` | cliente | `GSIsServer`→0 e chama `0x408d3b` (ramo CLIENTE) no dispatch 400 |
| `NCDBG=1` `NCSEND=3` | cliente | instrumentação do NetClient e da ponte |
| `GLDUMP=200,600,1200,1800` `GLDUMPDIR` | cliente | PNGs dos frames 200/600/1200/1800 |

Todos OFF por padrão: sem knobs o binário sai **exit 0**, 0 SIGSEGV, 0 `[missing]`
(baseline medido no R83: 32 `host fault`, 35 `SettingsManager.`, 367 `vsprintf_s`) —
`R74_base.sh` é o script do baseline.

---

## Resultado medido (R83 — o que você deve ver)

**Variante A** (servidor do jogo): o cliente põe no fio, em ~8 s,
`78 B (tipo 1)` do transporte + `78 B (tipo 1)` do NetClient → `78 B (tipo 0 HELLO)` ×3; o servidor
responde **NPP CHALLENGE (classe 1, 9 B)** ×3 e o cliente **não consome**: `[nc] rx buf=0x00000000
len=9` (o `NetClient` #2 tem `adapter=0` e `+0xd4=0`). **Última mensagem: NPP CHALLENGE 9 B.**

**Variante B** (protocolo): `78 B tipo 1` ×2 → **accept tipo 2 (`0x82`)** → o cliente despacha
`type=2 entry=… [8]=0x008ec298` e imprime **`GM: Received host hello.`**; depois o 1º `NetClient`
estoura o timeout, o 2º nasce com `adapter=0` e manda `HELLO tipo 0` ×3 sem receber.
**Última mensagem: tipo 0 HELLO, 78 B, cliente→servidor.** Fim: `guest eip=0x00407c04`.

**GLDUMP:** 0 PNGs nos dois casos — no ramo do `FORCEJOIN` o cliente **não apresenta frame**
(0 `[gl] present`); sem present não há readback. Detalhe em `R83_EVIDENCIA.md` §4.

Para uma rodada mais completa do accept: `ACCEPTLEN=120` (corpo preenchido com `0x80`, que os
leitores `0x8c2c8f` decodificam como 0). Medido: mesmo resultado do accept de 7 B.

Tabela de handlers de pacote de sistema (viva, `conn8+0x268`, stride `0x18`):

```
type 0:0x8ee4db 1:0x8eda3c 2:0x8ec298(host hello) 3:0x8ebcac 4:0x8eb97c
type 5:0x8eb82a 6:0x8e75b8 7:0x8e8244 8:0x8eb0a1 9:0x8eb6d0(join complete→estado 5)
type 10:0x8ec5ea 11:0x8ebaf4 12:0x8ebaf4 13:0x8e8716
```

---

## Variante C — `R100_server.py` (**o servidor certo hoje**) + handshake por socket

O `R83_server.py` está **obsoleto** (ACCEPT de 7 B só no 1º socket, sem `MAPA/MAPB`). O par que
mede o handshake completo é o `R100_server.py`, e ele **exige `MAPA=4 MAPB=4`**:

* o bloco de mapa do tipo 2 (`hello`) é `2 × (u16 + bool)`; o handler `0x8ec298` soma os dois
  `u16` (`0x8e5753`) e só com essa soma **> 0** chama o `pool_init 0x8ea462(conn+0x178, n, 0, 0)`;
* com `MAPA=0 MAPB=0` a soma é 0 → **o pool de players nasce com capacidade 0** → o tipo 3/5
  escreve num player NULO (é a origem dos `[fatal] host fault` em cascata do R85D);
* `MAPA=4 MAPB=4` → 8 slots (medido desde o R89A: `MAPA/MAPB` são contagem de jogadores, **não**
  nome de mapa).

### C.1 Servidor (terminal 1)

```bash
pkill -9 -x exe; sleep 1
mkdir -p /tmp/match6
cd /root/bfh-work/bfh-runtime && { \
MAPA=4 MAPB=4 nice -n 19 python3 R100_server.py 18567 220 0x5A \
  > /tmp/R101_server.log 2>&1 & }
```

Env que importa (defaults do arquivo já são os certos):

| env | default | para que serve |
|---|---|---|
| `MAPA` / `MAPB` | `0` / `0` | **use `4` e `4`** — nº de jogadores do bloco de mapa → tamanho do pool de players |
| `ACCEPT` | `hello` | corpo do tipo 2 (`hello`, 37 B); `old` = ACCEPT de 7 B do R83 |
| `ACCEPTROSTER` | `1` | `conn+0x218` = quantos roster elements o cliente espera (1 = ele + o host) |
| `ACCEPTNAME` | `` (vazio) | string do tipo 2 (vai para `conn+0x19`) |
| `SCRIPT` | `` | `delay:tipo:hex,...` — GM extra **depois** do ACCEPT (ex.: `0.5:3:<registro 44 B>`) |
| `NPPAUTO` | `0` | deixa o servidor falar NPP sozinho (o handshake por socket já é o default) |

O `R100_server.py` faz o **handshake por socket** (medido no R101A/B):

* **1º** socket que manda o datagrama de 78 B classe 1 → **ACCEPT tipo 2 (37 B)** + `SCRIPT`;
  é o socket do **transporte** e quem lê é o dispatch GM (`0x8e9365` → `0x8ec298` →
  `GM: Received host hello.`);
* **2º** socket em diante → **NPP CHALLENGE classe 2 (7 B)**; é a **ponte** do `NetClient` e quem
  lê é o step do connect (`0x82bfa5` → `0x82c126` → parser `0x8492e9` → `0x82bec6` → respondedor
  `0x82b363`, que manda `74 xx` de 2 B) → o connect devolve **0**.

Mandar o ACCEPT só para o 1º socket (comportamento antigo) deixa a ponte muda: `0x82bfa5` devolve
`0x12` ("enviou e o recv estourou o tempo") ~1500× e termina em `eax=4` (orçamento `[NetClient+0xb8]`),
e o cliente **reenvia o 78 B 3× por socket** (~3 s de intervalo).

### C.2 Cliente (terminal 2) — o comando do gate

```bash
cd /root/bfh-work/poc/game && \
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=400 FORCEJOIN_QUIT=0 \
NCDBG=1 NCSEND=3 \
NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
GLDUMP=400,900,1400,2000 GLDUMPDIR=/tmp/match6 \
nice -n 19 timeout 200 /tmp/bfh-crt ./bfheroes.exe > /tmp/R101_client.log 2>&1
```

`FORCEJOIN_QUIT=0` é **obrigatório para ver o cliente viver**: o default do runtime é **ligado** e,
assim que `0x408d3b` (o join) retorna, ele escreve `[BF2Engine+0x48]=1`, o engine entra no teardown
e o NetOp manda `sysf/TXN=Goodbye reason=GOODBYE_CLIENT_NORMAL` (61 B) — foi esse o "Goodbye em
+51 s" do card t_66db0ab8, não um timeout do cliente (prova A/B em `R101_EVIDENCIA.md` §2).

O script pronto: `TAG=R101B CLIT=200 SRVT=225 FJQUIT=0 ./R101_pair.sh`.
Binário de referência desta variante: `/tmp/bfh-crt` md5 **`c6a9b1cbdb200c4f7a195d4189add8b4`**
(594 657 360 B; build `OUT=/tmp/bfh-crt ./build_f3d.sh`). Ele traz dois consertos medidos no card
t_66db0ab8: a janela de `esp` do `net_guest_call` passou a incluir as pilhas de thread do guest
(`0x60000000+`, sem isso o tick `0x8ed509` é recusado no pump e **nenhum** GM é despachado) e o `recv`
sem datagrama devolve `SOCKET_ERROR`.

### C.3 O que se mede (R101B — PASS)

```
[forcejoin] NetClient::connect -> eax=0x00000000        (1 chamada, +0xb8=3 intacto)
GM: Received host hello.
servidor: 2×t1(78 B) 2×t4(2 B "74 26") 2×t15(13 B) 6×t3 sysf MemCheck(29 B) ~40×t7(12 B, ~2 s)
cliente vivo os 200 s (present=1380); /tmp/match6/frame_0400.png md5 f3a177d8…
```

**CORREÇÃO DE GATE (t_bfc645f2):** `NETOPIMPL_TXN=9` é knob do **CLIENTE**, não do servidor — colocado
no servidor, o cliente descarta o EGAM (`Unknown inbound txn (tid 9 not found)`) e roster/join nunca
chegam. E `SCRIPT` é **obrigatório** no servidor:
```
servidor: MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=2 SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"
cliente:  ... NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1
```
Com isso o cliente aceita `<-O EGAM`, o host hello dimensiona o pool para 8 e o estado chega a **5**.

Com `SCRIPT="0.5:3:<registro>,1.0:5:<registro>,1.5:9:80000000"` o GM completo é consumido
(`GM: Received roster element` → `join` → `join complete` → `GM: Sent roster ack to host`), desde que
o binário tenha a janela de `esp` do `net_guest_call` corrigida para incluir as pilhas de thread do
guest (`0x60000000+`) — sem isso o tick `0x8ed509` é recusado no pump (`esp=0x602fef78`) e os tipos
3/5/9 nunca são despachados. Depois do roster ack há um muro novo (laço do `0x82bfa5` re-parseando o
reader do CHALLENGE) documentado em `R101_EVIDENCIA.md` §5.

### C.4 Knobs que NÃO se usam

* **`NETMAXP` — nunca** (foi um pool de players de mentira; o certo é `MAPA/MAPB` no servidor).
* `NETTICKRECV` não é necessário no gate atual (o tick é dirigido pelo pump do `NetClient`).

---

## Variante D — o laço do `74 xx` consertado e o nível a partir do CLIENTE (R120, card t_718a8c90)

Binário `/tmp/bfh-crt` **md5 `2634e2b35c6d650d0d0dd09ba3e741e9`** (594 661 648 B;
`OUT=/tmp/bfh-f3d ./build_f3d.sh` + `cp -f /tmp/bfh-f3d /tmp/bfh-crt`).

Dois consertos no runtime, os dois medidos (`R120_EVIDENCIA.md` §1/§2):

1. **`nc_recv_hook` / `nc_recv2_hook` preservam `c->eax`** em volta de `nc_tick_if_pending` /
   `tx_drive_tick` (`net_guest_call` não restaura `eax`, e o tick deixava ali um ponteiro de heap que o
   `NetClient::step` lia como comprimento do datagrama — era **esse** o laço de ~11,5k datagramas/s).
   Com isso o `SCRIPT` completo roda com **~40 datagramas/200 s** e um único parse do CHALLENGE.
2. **`FORCELEVEL`**: o `GameClient` não tem `loadLevel` (slot +0x20 = stub `0x46d743`), então o nível é
   carregado chamando `LevelManager::startLevel` (`0x51415e`) com `Levels/<lvl>/`:
   `startLevel` **monta** `Levels/<lvl>/server.zip` e `Levels/<lvl>/client.zip` (`0x805922` devolve o
   ZipArchive) e entra na tela de carregamento. Os `.con` do nível **não** são necessários.

Comando do par (script pronto `R120_pair.sh`):

```bash
cd /root/bfh-work/bfh-runtime && TAG=R128A MATCH=/tmp/match15 CLIT=205 SRVT=225 FJAT=400 \
  FORCELEVEL_AT=760 SRVDBG=1 bash ./R120_pair.sh
```

Ele exporta `MAPADD=seaside_skirmish,gpm_tdm`, `FORCELEVEL=1` e o `SCRIPT` canônico
(`0.5:3:<44 B>,1.0:5:<44 B>,1.5:9:80000000`), com um watchdog que mata o guest se o log passar de 350 MB.
Knobs: `FORCELEVEL`, `FORCELEVEL_AT`, `FORCELEVEL_NAME` (default `Levels/seaside_skirmish/`),
`FORCELEVEL_DED` (pior: perde a tela de carregamento), `SRVDBG=1` (probes `[level]`/`[mount]`).

Medido nessa variante: `present 900: 46 draws, 417 420 tris`, PNG
`frame_0900.png` md5 **`e4f663df9122903e8215596b3693e8da`** (31 946 cores) — a tela de carregamento do
nível. O muro seguinte é `loadTemplates("Objects/")` = `0x515578` devolvendo 0 (§3 do `R120_EVIDENCIA.md`).

---

## Variante D (2026-11-24, card t_8aec2556 / R139) — cliente que chega ao `startLevel` com `al=1`

`R120_pair.sh` + estes knobs (é a rodada canônica **R137A**, binário `/tmp/bfh-crt` md5
`6bbb9f7fb2bcf21c498d8cf587bce01e`):

```bash
TAG=R137A MATCH=/tmp/match16 CLIT=240 SRVT=265 \
  LVLSTACK=1 FORCELEVEL_GAP=0x8000 FORCELEVEL_MODE=gpm_tdm \
  LEVELDBG=1 LTDBG=1 SRVDBG=1 \
  GLDUMP=400,900,1400,2000,2600,3200 \
  nice -n 19 ./R120_pair.sh
```

Por que cada um (todos OFF por default, nenhum muda o baseline sem env):

| knob | por quê |
|---|---|
| `LVLSTACK=1` | `c->esp += 8` no `?sputn@` (forwarder com `ret 8`). Sem ele o `__SEH_epilog4` do `operator<<` restaura `ebx` errado, o `startLevel` perde `this` e `[LevelManager+0x374]` (loadTemplates) é lido como 0 → `startLevel` devolve 0 |
| `FORCELEVEL_GAP=0x8000` | folga entre o rascunho do `std::string` do nível e o `esp` novo. Com o default (`0x2400`, 6 KB) a pilha do guest sobrescreve o objeto e os leitores tardios (`0x514972`, `0x514995`, `0x514d5b`) recebem lixo |
| `FORCELEVEL_MODE=gpm_tdm` | escreve o game mode no objeto de `GameClient vt+0xf8` (no cliente está **vazio** → caminho `GameModes//16/...`, o `.con` não é achado) |
| `LEVELDBG=1` | dump de 32 B do `std::string` na entrada **e** na saída do `startLevel` (`bfh_hex32`) |
| `LTDBG=1` | entrada do `loadTemplates` (0x515578) fora do `SRVDBG` |

Resultado esperado (medido): `[level] loadTemplates(...) -> al=1`,
`[level] startLevel(0x51415e) level="Levels/seaside_skirmish/" ... -> al=1`,
`[vsprintf_s] "GameModes/gpm_tdm/16/"` e o cliente carregando HUD ingame
(`Ingame/Scoreboard/Optionbar/option_active0.tga`). **Ainda NÃO há mundo 3D**: o `present` para em
1400 (em TODAS as rodadas, R120A inclusive) e o PNG continua a UI — o muro é a ativação do mundo
(chamador `Game::loadLevel` 0x4e8f5f / EGAM do front end), ver `R139_EVIDENCIA.md` §5.

---

## Gate atual (R199) — parity de CRTs e os knobs de ABI

Estado medido em 2026-11-24 (cards t_c539c993 / t_47cfc895): o cliente **passa de `present 480`** e chega a
`present 1440` com `MANIPARG=1 OPSAVEREG=1`; o frame visível continua sendo a UI (15 draws) — o muro agora é
a ativação do mundo, não mais a corrupção de registrador. Evidência: `R199_EVIDENCIA.md`.

```bash
mkdir -p /tmp/match20
# servidor
TAG=R199A MAPA=4 MAPB=4 nice -n 19 python3 R100_server.py 18567 220 0x5A &
# cliente
cd /root/bfh-work/poc/game && \
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=400 FORCEJOIN_QUIT=0 \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 \
MANIPARG=1 OPSAVEREG=1 \
DRAWSEQ=1400 GLDUMP=600,1200,1800 GLDUMPDIR=/tmp/match20 \
nice -n 19 timeout 200 /tmp/bfh-r199 ./bfheroes.exe > /tmp/R199A_client.log 2>&1
```

| knob | valor | por quê |
|---|---|---|
| `MAPA=4 MAPB=4` | servidor | capacidade do pool de players no `ACCEPT` (sem isso o `MapList` nasce com 0) |
| `FORCEJOIN=1 FORCEJOIN_AT=400` | cliente | liga o ramo de CLIENTE do start-game (0x408d3b) no frame 400 |
| `FORCEJOIN_QUIT=0` | cliente | **o Goodbye é nosso**: o quit forçado do harness mascarava o passo seguinte |
| `MANIPARG=1` | cliente | `operator<</>>(ostream&, ios_base&(*)(ios_base&))` do MSVCP90 é `__thiscall` com 1 argumento (`ret 4`); a tabela `msvcp_args.h` traz 0 e o `esp` do chamador derrapa 4 B por chamada (causa raiz do R180). O `mang_nargs` do `win32.c` deriva **4** desse nome, então o knob força **1** |
| `OPSAVEREG=1` | cliente | restaura `esi/ebx/edi` na fronteira de `sub_004010d2` (thunk `jmp 0x402f3a` = `operator<<(ostream&,const char*)` do exe), que o lift devolve trocados. Sem ele o `esi` de `sub_0078dda8` vira ponteiro de `.rdata`, o escapador `sub_0085984e` recebe uma `std::string` inexistente e o laço **varre páginas** (`+0x8e4`, uma página por fault). Com ele o `src` é a string real (`"BFHeroes Server"`, 15 B) e o laço termina |
| `NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1` | cliente | instrumentação de rede do NetClient (handshake por socket do `R100_server.py`) |
| `DRAWSEQ=<frame>` + `GLDUMP=<frames>` | cliente | `DRAWSEQ` **zera** os contadores por frame antes de dumpa (`g_tris` acumulava: 1,56 M era falso) |
| `STRDUMP=1` | diagnóstico | imprime `ecx`/`edx` e os dwords crus do objeto na entrada de `sub_0085984e` (+ `guest_backtrace` no 1º) |
| `R3GUARD=1` | diagnóstico | guarda de ABI com **endereço de retorno** nos frames `0x78e3b8 → 0x78dda8 → 0x85984e` e nos callees (inclui `__EH_prolog3`/`_GS`) |
| `REGRANGE=<lo>,<hi>` | diagnóstico | `esp`/`ebp`/`esi`/`ebx`/`edi` a cada import chamado de dentro da faixa — é o instrumento que mede `nargs` **no fluxo real** |
| `FAULTMARK=<n>` | diagnóstico | mesmo contador do `FAULTSTOP`, mas **não mata**: imprime estado do guest, `[ebp-0x30..ebp]` e os bytes em `ecx` quando o mesmo host rip falha n vezes seguidas (o `FAULTSTOP` mata no n-ésimo e por isso não serve para medir spin de paginação) |
| `IATWHO=a,b,c` | diagnóstico | resolve slots da IAT (`0x12b9xxx`) para `dll!símbolo` + `nargs` em uso |

**Nunca** `NETMAXP`. `pkill -9 -x exe` entre rodadas. `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` imutável. Gate de referência `/tmp/bfh-crt` md5
`aef767ff4f507665567ddd2e9dd87597` — os builds de medida vão para `/tmp/bfh-rNNN`.

---

## Gate atual (R200) — censo por frame, e a transição como muro

Estado medido em 2026-11-24 (card t_a7f21738, `R200_EVIDENCIA.md`): o `[ui-space]` **acumulava** (era o run,
não o frame). O frame do gate tem **15 draws / 596 tris**, 13 no fallback 1/16 px, e o jogo **não envia
transform nenhum** (`SetTransform` V/P/W = 0, `SetVertexShaderConstantF` = 0, efeito `SetMatrix` = 0).
A entrada no jogo (`.con` + HUD ingame) **mata o laço de frame** no frame em que começa.

```bash
cd /root/bfh-work/bfh-runtime && \
TAG=R203A MATCH=/tmp/match21 \
BIN=/tmp/bfh-r201 BTAT=900 BFH_MOUSE="1204:click:813,491" nice -n 19 ./R201_pair.sh
```

| knob | o que faz |
|---|---|
| `CENSUS=1` (default) | uma linha `[census] present N` por frame: `draws shader ff ui lines rt tris | vsc mat | fx mat vec | xform V P W` + as matrizes quando existem; `CENSUS=0` desliga |
| `BTAT=<present>` | `guest_backtrace` no primeiro draw de fallback daquele frame (nomeia o produtor da geometria) |
| `BFH_MOUSE="<f>:click:<x>,<y>"` | clique por mensagem de janela (client px). **Clique no "OK" (813,491) para os presents no frame do clique** — é a transição, não um erro |
| `BFH_KEYS="<f>:down:<dik>,..."` | teclado (DIK 0x1C = Enter). Não adianta a transição |

`[gl] present N: X draws, Y tris` agora imprime os tris **do frame** (`metal_tris_frame`), não o acumulado.
