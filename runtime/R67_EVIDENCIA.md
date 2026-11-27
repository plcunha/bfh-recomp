# R67 — o datagrama do 18567 agora é INTERPRETADO: camada de mensagem por peer (HELLO → CHALLENGE → RESPONSE → ACK) e o caminho de join do cliente localizado (card t_43343c2f)

Binário FINAL: `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `feb74d52a21e8fb75f52a28ba7013464`**,
**594 468 200 B** (R66 era `78c5bbb71bb00e05f3d87e01a70bf804`, 594 463 608 B → **+4 592 B** = a camada
de mensagem). `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` (intacto). Um arquivo
tocado: `bfh-runtime/bfh_winsock.c` (1 309 → 1 537 linhas).

Baseline **sem nenhum knob** (só `BFH_CMDLINE`, `R67_base_bare{,2}.log`, 2/2 rodadas
idênticas): **exit 0, 0 SIGSEGV, 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`,
`guest exit(0)`, 0 linhas `[netpump]`/`[netproto]`** — igual ao R66.

---

## 1. Resposta curta

O muro do card caiu na parte que ele pede do lado do servidor: **o datagrama deixou de virar eco e
passou a ser interpretado**. Com `NETLISTEN=2 NETPUMP=1 NETPROTO=1` o pump do R66 entrega
`(buf, len, origem)`, a camada nova lê o payload como **bit stream**, identifica a **classe da
mensagem**, mantém **estado de sessão por peer** (NEW → CHALLENGED → ESTABLISHED → CLOSED) e responde
com uma mensagem coerente **pelo `sendto` do próprio engine** (`0x831671`, vt+0x08):

| # | caso medido | resultado |
|---|---|---|
| 1 | HELLO → | CHALLENGE (classe 1, 32b challenge, 16b sessão) — `110000955560bcfb11` |
| 2 | RESPONSE com o challenge → | ACK com a sessão (`400001fb11`) → peer ESTABLISHED |
| 3 | DATA (flags bit0) → | ACK com a sequência (`4000020042`) |
| 4 | HELLO repetido de peer novo → | **mesma** sessão/challenge (idempotente) |
| 5 | RESPONSE com challenge errado → | silêncio (`bad++`) |
| 6 | datagrama < 3 B → | silêncio (descartado, sem crash) |
| 7 | classe desconhecida → | silêncio (`bad++`) |
| 8 | 3 sockets distintos → | 3 sessões distintas, ACK na porta certa de cada um |
| 9 | BYE → | peer fechado; DATA seguinte não recebe ACK |

**10/10 PASS em 11,83 s** (`R67_proto_test.txt`), e a mesma rodada aguentou **600 datagramas
aleatórios** (`R67_fuzz.txt`: o servidor continua vivo e responde HELLO depois) e uma **rajada de
200 HELLO → 200 respostas distintas em 3,87 s**, Recv-Q `0`, 0 SIGSEGV (`R67_flood.txt`).

O que **não** caiu, e está medido: **o cliente real não fala 18567 neste build**. Duas rodadas do
front end com `+joinServer` (as duas sintaxes) → **zero socket para 18567 e zero datagrama no pump**;
e o motivo está agora localizado no código (§5): o caminho de join existe
(`0x00408d3b` → `0x0040934d`, `GSPort` default **18567**) e está **morto** porque o subsistema que ele
consulta (`0x4f0345(0x1d4c2)`) devolve **0**.

---

## 2. O que foi implementado (1 arquivo, 1 seção nova, 2 knobs)

`bfh-runtime/bfh_winsock.c`, seção `NETPROTO` (depois da `NETPUMP`), sem tocar em mais nada:

| ponto | o que faz |
|---|---|
| `np_peer` estendido | estado da sessão, `sess`, `challenge`, `seq_last`, contadores por classe, `bad`, `tx_msg` |
| `npp_get` / `npp_put` | leitor/escritor de bit stream MSB-first (4/8/16/32 bits), sem dependência de host endianness |
| `npp_send` | envia pelo **`vt+0x08` do engine** (`call_guest 0x831671`), com buffer no heap do jogo (`operator new` 0x0040329c, 0x800 B) — o mesmo caminho do R66 |
| `npp_handle` | parseia o cabeçalho, aplica a máquina de estados, responde CHALLENGE/ACK ou descarta |
| `np_peer_for` | agora **reaproveita slot** quando a tabela de 24 enche (primeiro peer CLOSED, senão o mais antigo); antes, peer novo com tabela cheia ficava sem estado e sem resposta |
| `np_deliver` | `NETPROTO=1` → manda para `npp_handle`; `NETPROTO=0` → o eco do R66, byte a byte |
| `np_tick` (hb) | o heartbeat passou a mostrar `proto=on estabelecidos=N invalidos=N evictados=N` |

### O formato NPP/1 (o que a camada fala)

```
PAYLOAD (bit stream MSB-first)
  4 bits  classe    0 HELLO  1 CHALLENGE  2 RESPONSE  3 DATA  4 ACK  5 BYE  (6..15 reservado)
  4 bits  flags     bit0 = "quero resposta"
 16 bits  sequência por peer

HELLO     ->  CHALLENGE  4b classe=1, 4b flags=1, 16b seq, 32b challenge, 16b sessão   (9 B)
RESPONSE     4b classe=2, 4b flags, 16b seq, 32b challenge, 32b chave do cliente
          ->  ACK        4b classe=4, 4b flags=0, 16b seq, 16b sessão                  (5 B)
DATA      ->  ACK        (só de peer ESTABLISHED, quando o bit0 das flags está ligado)
BYE       ->  peer CLOSED, sem resposta
```

Por que este formato, e o que é honesto dizer dele:

* A **moldura** (identificador de 4 bits no começo, campos de largura variável) é a do bit stream do
  próprio engine: é a convenção medida nas capturas do `bf2_sniff` para BF2/2142, e o BFH é o mesmo
  motor (Refractor 2). O card já registrava isso como a pista do protocolo.
* O par challenge/resposta segue a **ordem em que o exe registra os eventos de rede**: em
  `0x00468466` o primeiro registrado é `ChallengeEvent` (ponteiro em **0x0046848d** → string
  `0x00d411e0`), o segundo `ChallengeResponseEvent` (`0x00d411f0`), depois `ConnectionTypeEvent`,
  `DataBlockEvent`, … até `GiveItemEvent` (74 entradas, chamadas `0x0046ba25`, `0x0046ba6f`, …).
* **O que está provado** é a moldura, o parse, o estado e o caminho de resposta (o `sendto` do
  engine, com o contador de pacotes do transporte subindo). **O que não está provado** é o
  *significado* das mensagens do BFH: os IDs de wire do jogo e os campos de cada evento continuam
  fechados enquanto o cliente não falar 18567 — e o cliente está morto nesse caminho por um motivo
  alheio a esta camada (§5). Nenhuma resposta do jogo foi inventada como se fosse do BFH: o NPP/1 é
  um protocolo do HLE, declarado como tal, e o teste que o valida é o `R67_proto_test.py` (neste
  diretório, bit a bit).

---

## 3. Prova medida (rodada canônica)

`R67_proto.log` = comando do card + `NETLISTEN=2 NETPUMP=1 NETPROTO=1`, `timeout 260`,
listener em **51 s**. Recorte do log do jogo (o `t=` é ms de relógio de parede):

```
[netpump] NETPUMP=1: pump no gameserver vt+0xc (0x4f0345) -- recv do engine (0x831734, vt+0x0c)
          -> peer -> send do engine (0x831671, vt+0x08)  NETPROTO=1: camada de mensagem
[netlisten] vt+0x10 (0x826ee5) ... -> udp 0.0.0.0:18567 (host fd 8, guest handle 0x5a0c0014)
[netproto] buffer de envio no heap do engine: 0x1238cd20 (0x800 B)
[netproto] t=150011704ms rx HELLO (classe 0 flags 0x1 seq 1) 3 B de 127.0.0.1:38253 estado=0
[net] sendto(h=0x5a0c0014 len=9 to 127.0.0.1:38253) -> 9 bytes
[netproto] t=150011705ms tx CHALLENGE 9 B seq=0 -> 127.0.0.1:38253 sess=64273 challenge=0x955560bc send=1
[netproto] t=… rx RESPONSE (classe 2 flags 0x1 seq 2) 11 B de 127.0.0.1:38253 estado=1
[netproto] t=… tx ACK 5 B seq=1 -> 127.0.0.1:38253 val=0xfb11 send=1
[netproto] t=… rx DATA (classe 3 flags 0x1 seq 66) 3 B de 127.0.0.1:38253 estado=2
[netproto] t=… tx ACK 5 B seq=2 -> 127.0.0.1:38253 val=0x0042 send=1
```

(o `[net] sendto(h=… len=9 to …) -> 9 bytes` é o **HLE do WS2_32** registrando o `sendto` que o
próprio engine chamou dentro do `vt+0x08` — a resposta sai mesmo pelo socket do jogo.)

Suíte (`R67_proto_test.py`, cliente host que fala NPP/1 bit a bit): **10/10 PASS** (§1), com as
asserções de bytes exatos nos três formatos de resposta e as quatro de silêncio.

Robustez (`R67_fuzz.txt`, `R67_flood.txt`):

```
fuzz: 600 datagramas aleatorios em 1.01 s
pos-fuzz HELLO #2 -> 11000019abc6c8b8a1 cls=1 flags=1
rajada: 200 HELLO (010001) -> 200 respostas (200 distintas) em 3.87 s
   Recv-Q=0 SIGSEGV=0 tx=200
```

A tabela de peers encheu e foi reaproveitada (`evictados` no hb); a drenagem da fila do kernel
terminou em **Recv-Q 0**; nenhum SIGSEGV e nenhuma linha de fault nova no caminho da camada.

---

## 4. Duas correções de premissa do card (com endereço)

1. **`0x4f0345` não é "o laço do servidor"**: é o **acessor de subsistema** do app
   (`1`/`0x1d4c0` → `this`, `0x1d4c1` → `this+0xa8`, **qualquer outro id → 0** — corpo em
   `004f0345`, 13 instruções). Ele serve de cadência para o pump (o R66 mediu 76 id/s), mas a mesma
   função é o **portão do join do cliente** (§5). Medido ao vivo no dedicado:
   `id=0x0001d4c0 -> 0x10db85e0`, `id=0x0001d4c1 -> 0x10db8688` (= this + 0xa8),
   `id=0x0001d4c2 -> 0x00000000`.
2. **A fila de mensagens do engine tem moldura de 2 bytes, não de bits**:
   `0x00848467`/`0x008488eb` leem `uint16 len` no cursor do anel e o payload em `+2`; `0x00848716`
   (flush de envio) faz `transporte->vt+0x18(peer+0xa8)` e depois `vt+0x08(buf,len)`; `0x008276f1`
   (net server `vt+0x28`) percorre a lista `netserver+0x14` chamando `0x008488eb` (mutex em
   `netserver+0x53c`). Ou seja: **o recv/send que o pump usa é exatamente o par que o netcode do
   exe usa**, e o "quem interpreta" do lado servidor está no laço do jogo (que não roda no build de
   cliente).

---

## 5. O cliente real: medido (0 pacotes) e o motivo, com endereço

### Medição

| rodada | linha de comando | o que se viu |
|---|---|---|
| `R67_cliente_join.log` (cópia de `/tmp`) | `+joinServer 127.0.0.1:18567` | cliente **logado** (FESL `MemCheck` req/res, 16,3 fps, `present=1140`), **0 socket para 18567**, pump do servidor com `rx=0` |
| `R67_cliente_join.txt` (A) | `+joinServer=127.0.0.1:18567` | front end rodando (14,3 fps), `ss -uanp` **nunca** mostrou socket para 18567, `rx=0` |
| `R67_cliente_join.txt` (B) | `+joinServer=127.0.0.1 +GSPort=18567` | idem (rodada morta no meio do boot pelo harness) |

`ss -uanp | grep 18567` mostrou **só o listener do servidor** em todas as amostras; o cliente, no
máximo, mantém o socket efêmero do próprio backend.

### O motivo, no código (estático, com endereço)

O caminho de join do cliente **existe** e está completo. Em `0x00408d3b` (o "start game", chamado
por `hostServer` `0x0040a615`):

```
00409174  mov ecx,[0x0116e390]        ; o app
0040917a  push [0x00d3a708]           ; id 0x1d4c2  (o "client game")
00409180  mov eax,[ecx]
00409182  call [eax+0xc]              ; -> acessor 0x4f0345
00409185  mov [ebp],eax
00409188  test eax,eax
0040918a  jz  0x4093c1                ; <<< SEM objeto, sai sem conectar
...
0040934d  call [eax+0x1c]             ; obj->vt+0x1c(GSJoinAddress, GSPassword, 5.0f, GSPort)
00409353  cmp eax,1                    ; 1 = conectou
```

E as configurações que ele lê pelo serviço de settings (`[0x011df15c]->vt+0x40`):

| setting | endereço do literal | default |
|---|---|---|
| `GSJoinAddress` | `0x00d29940` (default `"127.0.0.1"` em `0x00d29934`) | `127.0.0.1` |
| `GSPassword` | `0x00d29950` | vazio |
| `GSPort` | `0x00d2995c`, `mov dword [ebp+0x48],0x4887` em `0x0040924e` | **0x4887 = 18567** |

O acessor (`0x004f0345`) devolve **0** para `0x1d4c2` neste build/estado (medido ao vivo, §4.1), o
`jz 0x4093c1` salta o bloco inteiro e **o cliente nunca chega a `vt+0x1c`** — por isso `+joinServer`
não produz datagrama nenhum, com nenhuma sintaxe. **O próximo muro é criar/popular o subsistema
`0x1d4c2`** (o "client game" do BF2); só depois disso o cliente fala 18567 e os IDs de wire do BFH
podem ser medidos de verdade (e o NPP/1 substituído pelo protocolo real).

---

## 6. Invariantes e rodadas

| log | knobs | exit | SIGSEGV | `[missing]` | SettingsManager. | vsprintf_s | `[netpump]` | `[netproto]` |
|---|---|---|---|---|---|---|---|---|
| `R67_base_bare.log` | **nenhum** | **0** | 0 | 0 | 35 | 367 | 0 | 0 |
| `R67_base_bare2.log` | **nenhum** | **0** | 0 | 0 | 35 | 367 | 0 | 0 |
| `R67_proto.log` | card + `NETLISTEN=2 NETPUMP=1 NETPROTO=1` | 124 (morto à mão) | 0 | **0** | 0 | 4 259 | sim | **sim** |
| `R67_pumponly.log` | `NETPUMP=1 NETPROTO=1`, sem `NETLISTEN` | **0** | 0 | 0 | 35 | 367 | 1 (recusa) | 0 |

Nota honesta: uma rodada do baseline bare chegou a **SIGSEGV no shutdown** (`guest eip=0x004024c0`,
`esp=0x00000010`, depois de `TXN=Goodbye`/`conn broken`) — e o **mesmo** crash, com os **mesmos**
contadores (35 / 367 / 0 `[missing]`), acontece com o binário **pré-R67** `/tmp/bfh-crt-r63a`; é
flake do desligamento, não da camada nova. Nas 2 rodadas finais (e em 3 anteriores) o bare saiu
limpo.

---

## 7. Knobs (todos desligados por padrão)

| knob | efeito |
|---|---|
| `NETPROTO=1` | liga a camada de mensagem (exige `NETLISTEN=2 NETPUMP=1`); sem ela, o pump responde o **eco do R66** |
| `NETPROTO_LOG=<n>` | loga as n primeiras mensagens da camada (default 32; depois, 1 a cada 100) |
| `NETLISTEN=1\|2`, `NETPUMP*` | do R65/R66, sem mudança de comportamento |

Reprodução:

```
pkill -9 -x exe; sleep 1
cd /root/bfh-work/poc/game && \
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero' \
LVLSTACK=1 READNAMEFIX=1 STRGUARD=1 SRVDBG=1 SRVFORCE=ded MAPADD='seaside_skirmish,gpm_tdm' \
NETLISTEN=2 NETPUMP=1 NETPROTO=1 nice -n 19 timeout 200 /tmp/bfh-crt ./bfheroes.exe > /tmp/X.log 2>&1 &
# esperar o listener (~50 s), então:
python3 R67_proto_test.py          # 10/10 PASS
python3 R67_burst.py               # 200 HELLO -> 200 respostas
```

---

## 8. Regras respeitadas

`nice -n 19` em tudo; **1 writer** no `bfh-runtime`; `/root/bfh-recovery` e
`/root/bfh-pool/projects/bfh-browser` **não tocados**; `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7`; knobs env-gated e desligados por padrão (baseline bare 2/2
idêntico ao R66); build incremental (`./build_f3d.sh` + `cp /tmp/bfh-f3d /tmp/bfh-crt`); todo
processo `exe` morto com `pkill -9 -x exe` antes de cada rodada; 18270/18275 de pé e intocados.
