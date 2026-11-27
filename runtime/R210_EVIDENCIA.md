# R210 — o txn 9 do EABackend é NOSSO (HLE), e o cliente só o aceita se ELE MESMO tiver alocado o id 9 (`NETOPIMPL_TXN=9`); o clique no "OK" sobrevive (`DTORGUARD`) e o laço vai a 3300 presents, mas o frame seguinte continua sendo o front end

Card **t_77212523**. Rodadas **R210A–R218A**: R210A–R215A com `/tmp/bfh-r205`
(md5 `1b4eb7900a177d5535b29e756f6be892`, o mesmo do R205A) e R216A/R217A/R218A com o build de sonda
**`/tmp/bfh-r216`** (md5 `03fdd864a6b4d350ba873f3ccbd2feed`), que só acrescenta o dump do pool de txns.
Nenhum shard/chunk instrumentado, nenhum patch na imagem do guest: só knobs já existentes
(`t47_probe.c`, `win32_ext.c`, `com.c`) + o script novo **`R210_pair.sh`**.
`/tmp/bfh-crt` (`aef767ff4f507665567ddd2e9dd87597`) e `python/bf2/__init__.py`
(`612c22961dcc64fd13ed129175d6c4f7`) intocados.

---

## 0. Resultado em cinco linhas

1. **Quem manda o `TID=9` é o NOSSO HLE, não o servidor.** `R100_server.py` só manda ACCEPT (37 B),
   o NPP CHALLENGE (7 B) e o `SCRIPT` GM; o `EGAM {TID=9, GID=1, LID=1, REASON=queued, PORT=18567}`
   é sintetizado por `netop_postjoin()` (`win32_ext.c`, `NETOPIMPL>=8`, texto default
   `NETOPIMPL_REPLY_TEXT`) e entregue em processo a `0x8f94b0` — medido na linha
   `[netop] POS-JOIN entrega: 0x8f94b0(...) texto(TID=9)`.
2. **O que o EABackend faz com ele** (levantado do lift): `0x8f94b0` monta a mensagem, o
   *txn manager* (`[port+0x24]`) extrai o `TID` do texto (`vt[8]`) e **`0x8f80e6` procura o id
   no pool de txns** (`[runner+0x2c .. runner+0x30]`, registros de `0x5c` B, id em `+0`,
   capacidade **128** = o `MaxDefaultSimultaneousTxnCount: 128` do dump do próprio EABackend).
   Não achou → `0x8f95a3` imprime a string `0xe951c0`
   (`"Error: Unknown inbound txn (tid %d not found).  Dropping txn..."`) e descarta.
3. **Por que nunca achava**: os ids vêm de `++[runner+0xc]` e **só** o alocador `0x8f8e75`
   (alcançado por `0x8f8f02`, o "submit" do cliente) escreve `[rec]=id`. Medido: no fluxo canado
   `[runner+0xc] = 0` — o cliente **nunca alocou txn nenhuma**, então nenhuma resposta podia casar.
   **A/B fechado**: `NETOPIMPL_TXN=9` (chama o alocador REAL do jogo 9×) → `<-O EGAM` e
   `0x8f94b0 -> 0x00000000` (aceito); sem o knob → `<-U EGAM` + a linha de erro + `0x8f94b0 -> 0x1`.
4. **A transição sobrevive.** Com `DTORGUARD=1` o clique no "OK" (`0x705d1c29` do swiffplayer →
   `0x8b98e9/0x8b9957` → `GameClient::shutdown 0x4f2565` → deleting dtor → destrutor de container
   com `this=0x006991e5`) deixa de matar o laço: o frame do clique (920) **não** é o último
   (940, 1000, … **3120** em R212A, **3300** em R215A — 2/2).
5. **Mas o frame seguinte ainda é o front end**: `md5` em 1000 = `d9ec33d3…` (fundo de menu vazio),
   em 1400 = `f3a177d8…` (título), 2000/2600 = `b787881f…` (o MESMO aviso com "OK" reaparecendo).
   `[census]` do frame 1000: `9 draws / 298 tris`, e **`shader=0`, `xform V=P=W=0` em todos os
   frames até 3140** ⇒ nenhuma geometria de mundo continua sendo submetida.

---

## 1. Item 1 do card — o `tid 9`: quem manda, o que o backend faria

### 1.1 Quem manda (medido, não inferido)

`/tmp/R210A_server.log` (servidor `MAPA=4 MAPB=4 SCRIPT="0.5:3:<44B>,1.0:5:<44B>,1.5:9:80000000"`):

```
ACCEPT 82 80 00 … (37 B)                 <- tipo 2 "host hello"
NPP CHALLENGE classe 2 7 B 42 70 56 34 12 00 00   <- 2º socket (ponte do NetClient)
GM type=3 45 B / type=5 45 B / type=9 5 B         <- o SCRIPT
```

Nada de `EGAM`/`TID=9` no fio. O EGAM só existe no cliente, na linha do nosso próprio hook:

```
[netop] NETOPIMPL=9: vt[9] 0x8b10ad -> HLE | singleton[0x1135c08]=0x011fc828 …
[netop] POS-JOIN entrega: 0x8f94b0(this=0x139d14a4, rec=0x148124f0) tag=0x4547414d
        flags=0x00000000 texto(TID=9) len=57: "TID=9\nGID=1\nLID=1\nREASON=queued\nQPOS=0\nQLEN=0\nPORT=18567\n"
```

`tag=0x4547414d` (os bytes `4d 41 47 45` = `"MAGE"`; o handler imprime `EGAM`). O importante:
**a origem é a nossa função, `netop_postjoin()`**
(`win32_ext.c`, `if (lvl < 8) return;` + `NETOPIMPL_REPLY_TEXT`).

### 1.2 O caminho no backend (lift de `0x8f94b0`, `fn_008f8000.c`)

```
0x8f94b0(port_logic, rec)                       ; this = port+4 (cb), rec = o descritor fabricado
  msg = BasicMessage(0x8bb13b);  [msg] = [rec+8] …
  vt = [[port+0x24]]                            ; o TXN MANAGER (runner = cb-4)
  key = vt[8](&msg)                             ; extrai o "TID=" do TEXTO (é propriedade do texto)
  al  = vt[0x20](&msg)
  if (al) { 0x8f8f02(cb-4, &msg, key) ? return : 0x8f8afb(cb-4, rec); }
  else if (key) {
      if (vt[0x1c](&msg)) return;               ; caminho de erro do próprio jogo
      t = 0x8f80e6(runner, key);                ; <<<<<< A PROCURA
      if (!t) { 0x8f8861(rec, 0xe95204); 0x8f7cc1(cb-4, &msg);
                print(0xe951c0, key); return; } ; "Unknown inbound txn (tid %d not found). Dropping txn..."
      … 0x8f95bb: [t+0x38] … (+0x18/+0x1c) … [t+4] = 2   ; o txn é CONSUMIDO (status 2)
  }
```

`0x8f80e6` (`fn_008f8000.c` L1140) é literalmente um `find_txn(id)`:

```
count = ([ecx+0x30] - [ecx+0x2c]) / 0x5c
for (i = 0; i < count; i++) if ([rec_i + 0] == id) return rec_i;   ; id em +0, registros de 0x5c
return 0;
```

E `0x8f8e75` (o alocador, L5480) é o único lugar que faz `++[ebx+0xc]` e grava `[rec] = id`
(`0x8f8ef0: inc [ebx+0xc]; mov ebx,[ebx+0xc]; and [esi+4],0; mov [esi],ebx`), com `[esi+4]` = 0
("sem resultado ainda") e o ponteiro do registro devolvido em `eax`. Ele só é chamado por
`0x8f8f02` (o `submit` do cliente, L5655: `if (![this+0x10]) 0x8f8e75()`, e `[this+0x10] = [rec]`).

**Conclusão medida**: o `TID` de uma resposta **tem de ser um id que o próprio cliente alocou** ao
enviar um pedido. Não é um campo do registro, não é livre, e o nosso EGAM não tem como casar
enquanto o cliente não alocar.

### 1.3 O A/B que fecha o item (2 rodadas + 1 controle)

| rodada | `NETOPIMPL_TXN` | o que o backend faz | `0x8f94b0` | `Unknown inbound txn` |
|---|---|---|---|---|
| **R210A** (controle) | — | `[printf] <-U EGAM {TID=9, …}` e descarta | `-> 0x00000001` | **1 ocorrência** |
| **R211A** | `9` | `[txndbg] allocate: +0xc=9 (want 9) guard=9` → `[printf] <-O EGAM {TID=9, …}` | `-> 0x00000000` | **0** |
| R212A/R213A/R214A/R215A | `9` | idem (`<-O EGAM`) | `-> 0x00000000` | **0** |

`<-U` = "unknown/dropped", `<-O` = o caminho aceito do próprio backend. Os 128 registros
iniciais (`[txndbg] txns=128`, todos `tid=0`) são a **capacidade** do pool, não a contagem:
`(0x139d42e0 - 0x139d14e0)/0x5c = 128`, igual ao `MaxDefaultSimultaneousTxnCount: 128`
que o próprio EABackend imprime no dump de configuração (`[printf] 14:40:12 …`).

### 1.4 O pool depois da entrega — o id 9 é CRIADO e CONSUMIDO (A/B com o MESMO binário)

Build de sonda **`/tmp/bfh-r216` md5 `03fdd864a6b4d350ba873f3ccbd2feed`** (`OUT=/tmp/bfh-r216
./build_f3d.sh`), que só ACRESCENTA um dump: depois do `0x8f94b0`, os 12 primeiros registros do
pool (`id` em `+0`, status em `+4`).

```
R217A (NETOPIMPL_TXN=9)   [txndbg] allocate: +0xc=9 (want 9) guard=9
                          [printf] <-O EGAM {TID=9, GID=1, LID=1, REASON=queued, QPOS=0, QLEN=0, PORT=18567}
                          [txndbg] pos-delivery #0: id=1 …  #6: id=7  #7: id=8  #8: id=0  #9..#11: id=0
                          [netop] POS-JOIN 0x8f94b0 -> 0x00000000
R218A (controle, mesmo binário, sem o knob)
                          [printf] <-U EGAM {TID=9, …}
                          [printf] Error: Unknown inbound txn (tid 9 not found).  Dropping txn...
                          [txndbg] pos-delivery #0..#11: id=0   (pool VAZIO)
                          [netop] POS-JOIN 0x8f94b0 -> 0x00000001
```

Leitura: as 9 alocações deixam ids **1..8** no pool e o **nono registro (id 9) desaparece** —
ele existia e foi **consumido/liberado** pelo caminho aceito (`0x8f8116`, que devolve o slot: o
`id` volta a 0). Ou seja: o `TID=9` não só "deixa de dar erro" — ele é **despachado e fechado**
pelo próprio EABackend. É a resposta medida para "o que o backend faria se conhecesse o tid 9".

---

## 2. Item 2 do card — a transição depois do clique, por imagem

### 2.1 A cadeia do clique, medida em R215A (o mesmo `this` do R180/R204A)

```
[t47] container 0x69a970 entered with this=006991e5, expected 00000038 … eip=00699aad
      [ 0] 0x00699ab7  sub_006999f6 + 0xc1      (o formatador/ostringstream)
      [ 1] 0x00c38186  sub_00c3817b + 0xb
      [ 2] 0x0069b120  sub_0069b118 + 0x8       (deleting destructor)
      [ 3] 0x004f260b  sub_004f2565 + 0xa6      (GameClient::shutdown)
      [ 4] 0x004f2ac9  sub_004f29fb + 0xce
      [ 5] 0x705d1c29  swiffplayer.dll          <- a AÇÃO DO FLASH (o clique no "OK")
      [ 6] 0x008b990e  sub_008b98e9 + 0x25
      [ 7] 0x008b9971  sub_008b9957 + 0x1a
      [ 8] 0x0066efb6 / [ 9] 0x0066efd5  sub_0066ef58
      [10] 0x00bc8c3a  sub_00bc8c31 + 0x9   [11] 0x00bd4218  sub_00bd420f + 0x9
      [12] 0x00958f57  sub_00958f52 + 0x5   [13] 0x0078dda3  sub_0078dd6a + 0x39
```

Ou seja: **o "OK" do diálogo é uma ação Flash que chama `GameClient::shutdown`** — o card está
certo nisso, e o funil final é o destrutor de container corrompido do R180
(`this=0x006991e5 = 0x6991ad + 0x38`, `esi=0x6991ad`), com `DTORGUARD=1` dizendo
`skipping container dtor … (not a heap object)`.

### 2.2 O laço sobrevive (2/2 com clique em 920)

| rodada | clique | `DTORGUARD` | último `present` | frames |
|---|---|---|---|---|
| R210A | — | 2 skips | 1380 | 400/900/1400 |
| R211A | — | 2 skips | 1380 | 400/900/1400 |
| **R212A** | 920 | 1 skip | **3120** (census até 3140) | 400, 900, **1000, 1400, 2000, 2600** |
| **R215A** | 920 | 1 skip | **3300** | idem, md5 idênticos |
| R213A | 920 (+`FORCELEVEL`) | 1 skip | 3180 | idem |

O frame do clique **não** é o último: `[census] present 920` → 940 (`11 draws / 332 tris`) →
960 (`9 draws / 298 tris`) → … → `[census] present 3140`.

### 2.3 O que aparece nos PNGs (visão, 1280×720)

| frame | md5 | conteúdo |
|---|---|---|
| 400 | `f3a177d8…` | front end: logo "BATTLEFIELD heroes" + painel de pergaminho VAZIO |
| 900 | `b787881f…` | fundo preto + painel vermelho com **dois cogumelos** + a palavra **"OK"** em ≈(815,485) — o aviso |
| **1000** | `d9ec33d3…` | pergaminho vazio (só o logo cortado à esquerda) = o menu **sem** o aviso |
| 1400 | `f3a177d8…` | título de novo |
| 2000 / 2600 | `b787881f…` | **o aviso volta** (ciclo) |

Nenhum dos quatro md5 é novo em relação à lista do card (`f3a177d8`/`b787881f`/`d9ec33d3`/`e4f663df`).
O texto do aviso não é desenhado (o SwiffPlayer não rasteriza fonte nesta build) — o que se vê é o
"OK" e a arte.

### 2.4 O censo não muda em frame nenhum

```
[census] present 920 : draws=15 shader=0 ff=15 ui=13 lines=0 rt=0 tris=596 | vsc=0 mat=0 | fx mat=0 vec=0 | xform V=0 P=0 W=0
[census] present 1000: draws=9  shader=0 ff=9  ui=9  lines=0 rt=0 tris=298 | … xform V=0 P=0 W=0
[census] present 3140: draws=15 shader=0 ff=15 ui=13 lines=0 rt=0 tris=596 | … xform V=0 P=0 W=0
```

`SetTransform(PROJECTION)` continua **0** em 3140 frames. O mundo não é submetido em nenhum momento;
o caminho de shader continua inalcançável (`prog=yes`, `nel=0`, `D3DXCompileShader` = `vs_3_0+END`).

---

## 3. O join: ele COMPLETA (e some no clique)

Medido em R210A/R212A/R213A (servidor com `SCRIPT`):

```
GM: Received host hello.
GM: Received roster element.  (2×)
GM: Received join for player -2147483648.
GM: Received join complete for player 0.        <- o handler do tipo 9 (0x8eb6d0)
GM: Sent roster ack to host.
[netop] conexao … estado[+0x14]=5 …             <- R213A: o estado do gate 0x8b988c, medido
```

Então **o cliente recebeu o "game start"** (estado 5 na conexão GM) e o EGAM foi aceito
(`<-O`) — e mesmo assim o aviso continua reaparecendo e o front end continua sendo quem desenha.
Depois, `0x8e9461(conn, res)` rebaixa o estado (`5 -> 3`) na resposta do `MemCheck`.

Um dado negativo medido de propósito: com **`NETOPIMPL=8`** (entrega o EGAM **sem** o bloco
`LVL9` que força o estado 7) o `thread end tid=105` (NetClient) acontece **logo depois** da
entrega e o laço morre em `present 420` (R214A) — ou seja, o estado 7 forçado pelo `NETOPIMPL=9`
é o que mantém o laço vivo nesse trecho. Fica registrado: **`NETOPIMPL=9` + `NETOPIMPL_TXN=9`** é
a combinação que entrega e aceita o EGAM sem derrubar o NetClient.

Também medido: o cliente **não** abre nenhuma conexão nova para o "servidor de jogo" depois do
EGAM (o `/tmp/R2*_server.log` só vê 3 sockets: transporte/GM, ponte do NetClient e o ServiceHub) e
não há uma linha de FESL (`18270`) em nenhum log — a cadeia que levaria do lobby ao *match* não
existe nesta build.

`FORCELEVEL` (R213A): `MAPADD` funciona (`count 0 -> 1`), mas
`startLevel(0x0051415e, "seaside_skirmish") -> eax=0x1004ad00 al=0` — sem `Levels/…` montado
(`[mount]` não aparece; não há `Levels/` em `/root/bfh-work/poc/game`). O nível **não** carrega por
este caminho nesta rodada.

---

## 4. Gate — o que passa e o que não passa

Critério do orquestrador:

| critério | resultado |
|---|---|
| (a) o laço segue depois do frame do clique (presents antes/depois) | **PASSA** — 920 → 940 → … → **3120** (R212A) e **3300** (R215A), 2/2 |
| (a') o cliente NÃO chama `GameClient::shutdown` no clique | **NÃO** — ele chama (cadeia do §2.1); quem salva o laço é `DTORGUARD=1` |
| (b1) `SetTransform(PROJECTION) != 0` no `[census]` | **NÃO** — `xform V=P=W=0` em 3140 frames |
| (b2) o `Unknown inbound txn (tid 9)` deixa de aparecer + dizer qual txn o cliente passou a aceitar | **PASSA** — `TID=9` com o id alocado pelo próprio cliente (`NETOPIMPL_TXN=9`), `<-O EGAM`, `0x8f94b0 -> 0` |
| PNG diferente dos 4 md5 do card | **NÃO** (1000 = `d9ec33d3…`, que já era conhecido) |

**Veredito honesto: PASS pela via (b2) + (a), FAIL pela via do mundo.** O que o card pede de
imagem/`shader>0` continua fora de alcance, e agora se sabe por quê, com medição: o client fica
no front end e o mundo não é submetido (nada de `SetTransform`, `nel=0` por construção).

---

## 5. O que ficou implementado / como reproduzir

* **`R210_pair.sh`** (novo): servidor `MAPA=4 MAPB=4` + `SCRIPT` GM completo
  (`0.5:3:<44B>,1.0:5:<44B>,1.5:9:80000000`), cliente com `MANIPARG=1 OPSAVEREG=1 DTORGUARD=1
  CENSUS=1 FXVEC=1 COMWHO=1 DRAWSEQ=1400`, `BIN=`/`TAG=`/`BTAT=`/`GLDUMP=`/`GLDUMPDIR=`/
  `BFH_MOUSE=`/`BFH_KEYS=`/`NETOPIMPL=`/`SCRIPT=` por ambiente. `NETOPIMPL` agora é
  sobrescrevível (era fixo em 9).
* Nenhuma mudança de código do runtime nesta rodada: o `NETOPIMPL_TXN` e o `DTORGUARD` já existiam;
  o que faltava era **medir** o efeito do `NETOPIMPL_TXN` (agora medido: é ele que faz o EGAM ser
  aceito) e o do clique com `DTORGUARD` (o laço vai a 3300).
* Rodada canônica de hoje:

```bash
mkdir -p /tmp/match23
cd /root/bfh-work/bfh-runtime
NETOPIMPL_TXN=9 TAG=R2xxA BTAT=900 GLDUMP=400,900,1000,1400,2000,2600 \
  BFH_MOUSE="920:click:813,491" nice -n 19 ./R210_pair.sh
grep -n "<-O EGAM\|Unknown inbound\|POS-JOIN 0x8f94b0\|census\] present" /tmp/R2xxA_client.log
md5sum /tmp/match23/*.png
```

Invariantes mantidos em todas as rodadas: `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`,
`MANIPARG=1 OPSAVEREG=1`, sem `NETMAXP`, `pkill -9 -x exe` entre rodadas, `nice -n 19`,
1 writer, `/tmp/bfh-crt` e `python/bf2/__init__.py` intactos.

| log | o que tem |
|---|---|
| `/tmp/R210A_client.log` | controle: `<-U EGAM` + `Unknown inbound txn (tid 9)` + `0x8f94b0 -> 0x1` |
| `/tmp/R211A_client.log` | `NETOPIMPL_TXN=9`: `allocate +0xc=9` + `<-O EGAM` + `0x8f94b0 -> 0` |
| `/tmp/R212A_client.log` | + clique em 920: laço até 3140; PNGs 1000/1400/2000/2600 |
| `/tmp/R215A_client.log` | repetição de R212A: laço até 3300, mesmos md5 (2/2) |
| `/tmp/R213A_client.log` | + `FORCELEVEL`: `estado[+0x14]=5`, `startLevel -> al=0` |
| `/tmp/R214A_client.log` | `NETOPIMPL=8` (sem LVL9): EGAM aceito e NetClient morre → present 420 |
| `/tmp/R217A_client.log` | build de sonda + `NETOPIMPL_TXN=9`: pool com ids 1..8 e o id 9 consumido (`<-O`) |
| `/tmp/R218A_client.log` | build de sonda SEM o knob: pool vazio + `Unknown inbound txn (tid 9)` |

---

## 6. Próximo card (o que a medição aponta, em ordem)

1. **O aviso que reaparece.** Ele volta a cada ~1000 frames depois de fechado e é a única coisa
   que o cliente está fazendo no front end. Caminho curto: instrumentar o SwiffPlayer/`0x8f94b0`
   quando `0x8f94b0` **aceita** um EGAM (`[rec+4]=2`) e ver qual handler do port roda depois —
   é o único ponto do fluxo que hoje muda de comportamento com `NETOPIMPL_TXN=9` e ainda não foi
   seguido até o fim. Alternativa: achar o texto do aviso (o SwiffPlayer não rasteriza fonte; dá
   para pescar a string no `SetVariable`/`SetText` do flash ou no `.swf` do bundle do menu).
2. **Do lobby ao match**: nenhuma conexão nova para o "servidor de jogo" e nenhuma linha de FESL
   (`18270`) aparece. O que falta é o passo que o cliente daria ao receber o EGAM
   (`PORT=18567`) — no jogo original é o `NetClient` do *match*; aqui ele nunca é criado.
   Medir `[conn+0x20c]`/`[conn+0x210]` logo depois do `<-O EGAM` (no R212A `[+0x20c]=0xffffff97`
   apareceu na conexão do ServiceHub) e ver qual handler do port consome o `EGAM` aceito.
3. **`nel=0` estrutural** (o muro do R200 §2) continua: enquanto `D3DXCompileShader` devolver
   `vs_3_0+END`, todo draw é função fixa, e a função fixa não tem matriz nenhuma (`xform V=P=W=0`
   em 3140 frames). Mesmo com o mundo submetido não haveria imagem sem (a) compilar de verdade ou
   (b) uma matriz de mundo injetada no caminho de função fixa.
