# R83 — integração: servidor + cliente juntos, os dois dialetos medidos no fio, e onde o handshake para

Card `t_74543221`. Binário desta rodada **`/tmp/bfh-crt` md5 `557c5cdc17dab973fd00db191b7bf07d`**
(594 615 040 B) = R82 (`435375ea…`) + **um lift** (§5): `sub_008c23ca` com `JTSWITCH=1`.
Backup do binário anterior: `/tmp/bfh-crt.r82`. `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` **intacto** (medido no baseline).
Baseline com todos os knobs OFF (`/tmp/R83_base.log`, `R74_base.sh`): **exit 0**, **32** `host fault`,
**0** `[missing]`, **35** `SettingsManager.`, **367** `vsprintf_s`, 0 `[nc]` — idêntico ao R82.

> **Resultado em uma linha:** o par sobe, os dois lados conversam no fio e **os dois dialetos foram
> medidos**: o servidor do jogo fala **NPP/1** e responde ao cliente com **CHALLENGE (classe 1, 9 B)**;
> o servidor de protocolo responde o **accept tipo 2 = "host hello"**, que o cliente **recebe,
> despacha e executa** (`GM: Received host hello.`, handler `0x8ec298`). O handshake **para no
> cliente**, em dois pontos medidos: (A) `NetClient::recv` é chamado com **buf = 0** e o CHALLENGE é
> copiado para o endereço guest 0 (perdido); (B) depois do host hello o 1º `NetClient` estoura o
> timeout e o jogo cria um **2º `NetClient` com `adapter = 0`**, que manda `HELLO` (tipo 0) sem nunca
> receber — e o cliente morre em `guest eip=0x00407c04`. **Nenhum PNG** (0 `[gl] present` nesta rodada).

---

## 1. A receita (entregável)

`RECEITA_INTEGRACAO.md` na raiz do workspace: os dois comandos (servidor primeiro, cliente depois),
variáveis, ordem, espera do listener, captura com `tcpdump -U`, limpeza com `pkill -9 -x exe`, e as
**duas variantes** de servidor (A = caminho de HOST do próprio jogo; B = `R83_server.py`, o par do
dialeto do `NetClient`). Scripts prontos: `R83_pair.sh` (A) e `R83_proto.sh` (B).

## 2. Variante A — servidor do JOGO (`SRVFORCE=ded` + `NETLISTEN/NETPUMP/NETPROTO`) + cliente

Rodada `TAG=A2` (`/tmp/R83_A2_*.log`, pcap `R83_A.pcap`). Servidor: listener UDP `0.0.0.0:18567`
(~20 s), `maplist [seaside_skirmish]`, pump + NPP/1. Cliente: `FORCEJOIN` + `NETINIT/NETCONN=8/
NETOPIMPL=9/NETTRANSPORT=1`.

O que o cliente pôs no fio (pcap, 8 datagramas em 8,4 s):

| # | de → para | bytes | 1º byte | tipo (nibble) | quem mandou |
|---|---|---|---|---|---|
| 1 | cliente:55177 → 18567 | 78 | `11` | **1** | transporte HLE (`[tx] SEND #1`) |
| 2 | cliente:39040 → 18567 | 78 | `11` | **1** | `NetClient` do jogo (2º socket) |
| 3 | cliente:39040 → 18567 | 78 | `00` | **0** = HELLO | `NetClient` (step, 3 s) |
| 4 | **18567 → cliente:39040** | **9** | `11` | **NPP classe 1 = CHALLENGE** | servidor do jogo |
| 5 | cliente:39040 → 18567 | 78 | `00` | **0** = HELLO | retry do `NetClient` |
| 6 | **18567 → cliente:39040** | **9** | `11` | **NPP CHALLENGE** (seq=1) | servidor do jogo |
| 7 | cliente:39040 → 18567 | 78 | `00` | **0** = HELLO | retry |
| 8 | **18567 → cliente:39040** | **9** | `11` | **NPP CHALLENGE** (seq=2) | servidor do jogo |

Lado do servidor (`/tmp/R83_A2_server.log`):

```
[netpump] rx #1 78 B de 127.0.0.1:55177 | hex 1120000100006018a5110000e91040dd...
[netproto] rx CHALLENGE (classe 1 flags 0x1 seq 8192) 78 B ... estado=0
[netproto] classe 1 desconhecida ... invalid=2      <-- o 78 B do NetClient nao e' NPP: e' dropado
[netpump] rx #3 78 B de 127.0.0.1:39040 | hex 002000010000000000100000e91040dd...
[netproto] rx HELLO (classe 0 flags 0x0 seq 8192) 78 B ... estado=0
[netproto] tx CHALLENGE 9 B seq=0 -> 127.0.0.1:39040 sess=26934 challenge=0x9e51be94
```

Isto prova a incompatibilidade de dialeto: o 1º datagrama do cliente (`11 20 …`, nibble **1**) cai no
`case` de NPP como **CHALLENGE**, que o servidor do jogo **não trata** (`default: bad++`); quem ele
trata é o **HELLO (nibble 0)** que o `NetClient` manda depois. O servidor responde corretamente em
NPP — e o cliente não tem parser de NPP.

Onde para (A): o `[nc]` do cliente mostra o CHALLENGE de 9 B chegando e o **destino do recv = 0**:

```
[nc] rx buf=0x00000000 len=9          <-- nc_hex: buf=0, o datagrama vai para o endereco guest 0
[nc] RECV target=0x00787a22 this=0x113d9f40 buf=0x00000000 len=1472 -> eax=0x00000000 (#2000000)
```

O `this` do recv é **o 2º** `NetClient` (`0x113d9f40`), cujo `adapter=0x00000000` e `+0xd4 = 0`
(`[nc] #2 ENTRADA … adapter=0x00000000 … +0xd4=0x00000000`). O 1º `NetClient` (o que tem buffer
válido `+0xd4=0x10b849d0`) estourou o timeout (`0x82b82f enviou e o recv estourou o tempo`) e o jogo
criou um substituto sem adapter. **Última mensagem: NPP CHALLENGE, classe 1, 9 B, servidor→cliente.**

## 3. Variante B — servidor de protocolo (`R83_server.py`) + cliente

O `R73_server.py` mandava o accept com o 1º byte `0x12`; o dispatch de pacote de sistema faz
`0x8c2c8f` (lê o byte e soma `0x80`) e compara com `0x1c` (`0x8e93e1`) → `0x92` = inválido. O
`R83_server.py` manda **hdr=8**, então o 1º byte é **`0x82`** → `0x82+0x80 = 0x02` → **TYPE 2**.

O dispatch **não é indexado por posição**: é a tabela em `conn8+0x268`, stride `0x18`
(`0x8e93ed: imul ecx,ecx,0x18; lea ecx,[ecx+edi+0x268]`). Lida ao vivo com `R72_guest.py`
(`/tmp/R83_B2_dispatch.txt`), 14 entradas:

| type | thunk | handler | significado medido |
|---|---|---|---|
| 0 | `8e6f12` | `8ee4db` | — |
| 1 | `8e6f12` | `8eda3c` | — |
| **2** | `8e6ee2` | **`8ec298`** | **host hello / accept** ("GM: Received host hello.") |
| 3 | `8e6ee2` | `8ebcac` | — |
| 4 | `8e6f12` | `8eb97c` | — |
| 5 | `8e6ee2` | `8eb82a` | — |
| 6 | `8e6ee2` | `8e75b8` | — |
| 7 | `8e6f12` | `8e8244` | — |
| 8 | `8e6ee2` | `8eb0a1` | — |
| 9 | `8e6ee2` | `8eb6d0` | **join complete → ESTADO 5** (R82) |
| 10 | `8e6ee2` | `8ec5ea` | — |
| 11/12 | `8e6f12` | `8ebaf4` | — |
| 13 | `8e6f12` | `8e8716` | — |

Rodada `TAG=B2` (accept de 7 B) e `TAG=B3` (accept de 120 B, `ACCEPTLEN=120`, corpo `0x80…` que os
leitores decodificam como 0): **as duas deram o mesmo resultado**:

```
[tx] RX 7/120 bytes de 127.0.0.1:18567 -> 0x8eaf51(conn8=...) | estado=7
[tx]   TYPE lido pelo dispatch: 0x02
[tx]   DISPATCH 0x8e66b8 entry=0x1135bfd0 [0]=0x008e6ee2 [8]=0x008ec298 type=2
[printf] GM: Received host hello.
[tx]   0x8e9365(dispatch) -> 0x00000000 | estado=7 [+0x14]=7
```

→ **o accept é recebido, despachado e o handler do jogo roda** (o parser do host hello lê int16,
16 bytes de GUID em `conn+0x19`, bytes em `conn+0xa0/0x220/0xa8/0xac/0xb8/b0/b1/b2/b4`, bools,
`conn+0x218`, e chama `0x8e5690`/`vt[0x1c]`/`0x8e5c27`).

Depois disso, **o cliente não manda mais nenhuma mensagem de protocolo**: o 1º `NetClient` estoura o
timeout e o jogo cria o `NetClient` #2 **com adapter 0**, que reenvia `HELLO` (tipo 0) pelo socket da
ponte 3× e recebe em buffer nulo:

```
[tx] SEND #1 buf=0x112e4c90 len=78 -> sendto(127.0.0.1:18567)=78 ok      (transporte)
[nc] #1 SAIDA 0x82bfa5 eax=18 -> recv estourou o tempo
[nc] #2 ENTRADA ... adapter=0x00000000 ... +0xd4=0x00000000 createAddr_n=1   <-- 2o NetClient
[nc] rx buf=0x00000000 len=9                                             (CHALLENGE de A)
[fatal] guest eip=0x00407c04 esp=0xfffffffe                              (fim)
```

Pcap `R83_B3.pcap`: `78 B (tipo 1)` ×2 → **`120 B (tipo 2/host hello)`** → `78 B (tipo 0 HELLO)` ×3,
**sem resposta a partir daí**. **Última mensagem trocada: tipo 0 (HELLO), 78 B, cliente→servidor.**
O ponto exato em que o handshake para: **`NetClient::step` #1 dá timeout e a fábrica do 2º
`NetClient` devolve `adapter = 0` — o `recv` desse objeto é chamado com `buf = 0`.**

## 4. O gate GLDUMP — medido, sem PNG

`GLDUMP=200,600,1200,1800 GLDUMPDIR=/tmp/match_*` nos 3 runs do cliente. Resultado: **0 PNGs**, e
**1** única linha `[gl]` (`backend up: Mesa | llvmpipe … 1280x720 offscreen FBO`) — **nenhum
`[gl] present`**. No ramo do `FORCEJOIN` (que chama `0x408d3b` e mata o front end) o jogo **não
apresenta frame nenhum**; sem present não há `glReadPixels` nem PNG. O gate (b) fecha pela outra
alternativa: pcap + ponto de parada + tipo da última mensagem (§2/§3). Não há geometria de mundo a
capturar antes do level load.

## 5. O lift que foi preciso fazer (`sub_008c23ca`)

No R83-B **antes** do lift, o host hello morria dentro do parser:

```
[printf] GM: Received host hello.
[missing] tail dispatch a 0x008c246c (dentro do .text, FORA do lift): sem retorno na pilha
[fatal] host fault ...
```

Causa medida: `0x8ec2bd → 0x8c27de (read int16) → 0x8c24b6 → 0x8c23ca`; `0x8c23ca` tem o switch em
`0x8c23fa` (`jmp dword [eax*4+0x8c2496]`) e o shard `shard_0000` foi liftado **sem** `JTSWITCH=1`,
então o case `0x8c246c` virava `DISPATCH_TAIL` para fora do lift.

Conserto (o mesmo padrão de `sub_008ba509`/R30): `JTSWITCH=1 tools/lift.py bfheroes.exe 0x8c23ca` →
`sub_008c23ca_full.c`; `build_f3d.sh` ganhou o arquivo no `SRCS` e o `objcopy --redefine-sym
sub_008c23ca=sub_008c23ca_partial` no `shard_0000.o`. Depois do lift o mesmo accept **não** cai mais
no `[missing]`: o dispatch sai com `eax=0`, `estado=7` e o cliente segue vivo até o timeout do
`NetClient` (#3). Baseline re-medido com o binário novo: **idêntico** (§topo).

## 6. Arquivos

| arquivo | o que é |
|---|---|
| `RECEITA_INTEGRACAO.md` | a receita (2 comandos, ordem, knobs, limpeza, variantes A/B) |
| `R83_pair.sh` / `R83_proto.sh` | as rodadas A e B em script |
| `R83_server.py` | servidor do dialeto do `NetClient` (accept `0x82`, `ACCEPTLEN`, PROBES) |
| `R83_A.pcap` | variante A (servidor do jogo) |
| `R83_B2.pcap`, `R83_B3.pcap` | variante B (accept 7 B e 120 B) |
| `R83_hexdumps.txt` | `tcpdump -X` dos três pcaps, por mensagem |
| `sub_008c23ca_full.c` | o lift com JTSWITCH=1 |
| `build_f3d.sh` | + `sub_008c23ca_full` no SRCS e o objcopy do shard_0000 |

## 7. Próximos bloqueios, com endereço

1. **2º `NetClient` com `adapter = 0`** (o `netmgr::createAddr` devolve 0 na 2ª chamada; `[nc] #2
   ENTRADA … adapter=0x00000000 … +0xd4=0x00000000`) → `NetClient::recv` (`0x787a22`, vt+0xc) copia
   o datagrama para o guest `0` e o perde. É o bloqueio nº 1 do handshake hoje.
2. **Timeout do 1º `NetClient`** (`0x82b827/0x82b82f`): o step do cliente não vê a resposta porque
   ela chega no socket do **transporte HLE**, não no socket do `NetClient` (dois consumidores).
3. Depois de (1)+(2): o próximo tipo a medir é o **4** (emissor `0x82b363`, `type(4)+sid(8)`), que é
   a resposta natural do cliente ao host hello — o handler do tipo 2 não o emite neste estado
   (`estado=7` desde o join sintético `0x90a343`).
