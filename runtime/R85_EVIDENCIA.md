# R85 — o framing do handshake GM decodificado (byte-aligned, **big-endian**, viés de sinal), o **estado 5 conduzido pelo tipo 9 real na rede** e o **pump que passa a rodar dentro do laço do connect** (`NETTICKRECV`)

Card `t_b30e778d`. Binário **`/tmp/bfh-crt` md5 `ee103d7a3e59780f5d3972cb8ece989d`**
(= R84 `61cda341…` + **uma** mudança em `win32_ext.c`, knob novo OFF por padrão; backup em
`/tmp/bfh-crt.r84pre2`). `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7`
**intacto**. Baseline com tudo OFF (`bash R74_base.sh`): **exit 0**, **32** `host fault`,
**0** `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 0 `[nc]`, 0 `[forcejoin]` —
idêntico ao R82/R83/R84; `linkholes` **99** símbolos, idêntico.

> **Resultado em uma linha:** o corpo das mensagens de sistema **não é bit-packed** — é
> byte-aligned, **big-endian**, com os inteiros com o **bit de sinal invertido** (u8+0x80,
> u16+0x8000, u32+0x80000000) e strings/blob com prefixo `i32` de tamanho. Com esse framing
> o cliente **despacha tipos 2, 6, 7, 8, 9, 11, 12 e 13**, **responde** com um tipo 7 e o
> handler do tipo 9 **grava ESTADO 5 na rede** (`estado=4 → 5`, guard do player id satisfeito).
> O mapa não é pedido porque o muro seguinte é outro: a thread do guest fica presa no
> `NetClient::connect` (`0x82bfa5`, `eax=18` timeout, 1003+ iterações) e **o pump do
> transporte deixa de entregar** — os tipos 3 e 5 que mandamos depois disso **nunca foram
> despachados** (ficaram no socket).

---

## 1. O framing — medido, não inventado

`0x8c23ca` é o leitor do bitstream. O `dec eax; cmp eax,7` mostra que o argumento é
**1..8 BYTES** (não bits), e os casos do switch montam o valor com o **1º byte nos bits
ALTOS**:

```
L_008c2442 (n=4): movzx eax,[eax+edi] ; shld edx,eax,0x18 ; shl eax,0x18 ; or [ecx],eax
                  ^ byte0 -> bits 24..31   (big-endian)
```

Os leitores por cima dele (todos com `ret 4`, um `out` só):

| helper | bytes | valor devolvido | wire |
|---|---|---|---|
| `0x8c2761` | 1 | raw | `u8` |
| `0x8c2788` (=`0x8c2c8f`) | 1 | `raw + 0x80` | **`wire = v + 0x80`** (type byte!) |
| `0x8c27b5` | 2 | raw | `u16` BE |
| `0x8c27de` | 2 | `raw - 0x8000` | `wire = v + 0x8000` BE |
| `0x8c2836` | 4 | `raw + 0x80000000` | **`wire = v - 0x80000000` BE** |
| `0x8c289f` | 8 | raw | `u64` BE |
| `0x8c2866` | 8 | `raw + 0x80000000` | idem, 64-bit |
| `0x8c2c6e` | 1 | `raw == 1` | bool |
| `0x8c2c94` | — | `i32` len + len bytes (máx. argumento) | string |
| `0x8c2ceb` | — | `i32` len + len bytes (máx. argumento) | blob |

**Prova do big-endian (R85A, `/tmp/R85A_client.log:10614`):** mandamos o tipo 8 com corpo
`00 00 00 80` esperando `i32 0`; o cliente imprimiu

```
GM: Received full mesh for player -2147483520.
```

`-2147483520 = 0x80000080 = BE(00 00 00 80) + 0x80000000`. Little-endian daria `0`.

Corrigido (BE, `00 00 00 00` = valor `0x80000000`), R85B/C:

```
GM: Received full mesh for player -2147483648.      (= 0x80000000)
GM: Received join complete for player -2147483648.
0x8e9365(dispatch) -> 0x00000000 | estado=5 [+0x14]=5 [+0xc4]=0x80000000
```

> **Armadilha que custou uma rodada:** os relatórios anteriores falavam em "4 bits" para o
> TYPE. São **8 bits** (`0x8c2c8f` = 1 byte + 0x80). O `hdr=8` do R83 funcionava por
> coincidência: `0x82` é o byte de tipo.

---

## 2. A tabela dos 14 handlers de sistema (`conn8+0x268`, stride 0x18)

O dispatch é `0x8e9365`: lê o TYPE (`0x8c2c8f`), exige `<= 0x1c`, indexa a tabela e chama
`0x8e66b8(type, msg, &reader)`. O handler recebe `(this=conn8, a1=type, a2=objeto da
conexão que mandou, a3=&reader)` — **o corpo é lido de `a3`**, `a2` é o par do pacote.

| tipo | handler | log medido (string do handler) | corpo (bytes) | efeito no estado | resposta que ele emite |
|---|---|---|---|---|---|
| 0 | `0x8ee4db` | `GM: Received hello for player %i.` | `i16` versão de protocolo (cmp `0x14`=20) + string (nome) | valida versão; ticket/nome errado → *"Player %i dropped"*; ok → `0x8eccf9` (aceita) | — |
| 1 | `0x8eda3c` | `GM: Goodbye received for player %i.` | **0** (usa `a2`) | remove a conexão | — |
| 2 | `0x8ec298` | `GM: Received host hello.` | **36 B** (layout abaixo) | preenche `conn+0x19/0xa0/0x220/0xa8/0xac/0xb8/b0/b1/b2/b4/b9/0x218`, guids, bloco de mapa (`0x8e5690`: 2× `u16`+bool) | — |
| 3 | `0x8ebcac` | `GM: Received roster element.` / `GM: Sent roster ack to host.` | **um registro de player** = `i32` id + serializador (`0x8eb7a5` → `0x90a6b2` → `vt[8]` do serializer) | `conn+0x214]++`; se `0x214==0x218` e **não é host** → estado do roster completo | **tipo 4** (roster ack) via `vt[0xb0]` |
| 4 | `0x8eb97c` | `GM: Received roster ack from player %i.` / `GM: Sent join announcement for player %i.` | **0** | player → estado 5 (`+0x2c`) | **tipo 5** (join announcement) via `vt[0xa4]` (host) |
| 5 | `0x8eb82a` | `GM: Received join for player %i.` | **um registro de player** | adiciona o player ao roster | — |
| 6 | `0x8e75b8` | (sem log) | **8 B** (`0x8c2866`) | `0x8e5795(conn, lo, hi)` → bool | **tipo 7** com o MESMO valor de 8 B + bool — **MEDIDO: o cliente mandou `87 00×8 00` (10 B)** |
| 7 | `0x8e8244` | `OnPlayerJoinQueryResultReceived …` (só se não achar) | **8 B** + **1 B** bool | acha o objeto por chave; bool → `vt[0x30]/vt[0x28]/vt[0x34]` (remoção/estado) | — |
| 8 | `0x8eb0a1` | `GM: Received full mesh for player %i.` | **4 B** (`i32` id) | se `estado==5` → `0x8e6b9e(0x8e70e1)` (avisa o jogo: malha completa) | — |
| **9** | **`0x8eb6d0`** | **`GM: Received join complete for player %i.`** | **4 B** (`i32` id) | guard: `id == [conn+0xc4]` **e** `vt[0x4c]()==0` (esse accessor devolve 1 em estado 7/8) → **`[conn+0x14]=5`** | — |
| 10 | `0x8ec5ea` | `GM: Received leave announcement for player %i.` | **4 B** id + **1 B** (`i8`) | remove o player; se era o host → estado 4 | — (o `0x8eccf9` manda tipo 10 quando o próprio jogo desiste) |
| 11 | `0x8ebaf4` | `GM: Connection established for %i to %i.` / `…but the query already timed out` | **4 B** (`i32` id) + `0x8e5647` (só checa erro de leitura) | `0x90b367` (11) / `0x90b38f` (12) no player | — |
| 12 | `0x8ebaf4` | idem (mesmo handler) | **4 B** | idem | — |
| 13 | `0x8e8716` | — | **4 B** id + **blob** (`i32` len + len bytes, máx. `0x4b0`=1200) | reenvia para os outros | **tipo 14** (`0x8efb3d(buf,14,id)`) via `vt[0x5c]` |

Layout do **tipo 2** (na ordem exata dos leitores de `0x8ec298`; `R85_server.py:hello_body`):

```
i16 v            (ignorado pelo handler; [ebp-0x10])
string nome      (i32 len + bytes -> conn+0x19, máx 0x80)
i16 v            (ignorado; [ebp-0x14])
i8  a            -> conn+0xa0
i8  b            -> conn+0x220
i8  c            -> conn+0xa8
u16 d            -> conn+0xac
4 × bool         -> conn+0xb8, +0xb0, +0xb1, +0xb2
i8  e            -> conn+0xb4
bool f           -> conn+0xb9
2 × (u16 + bool) -> bloco de mapa (0x8e5690, conn+0x1f0../0x200..)
u64 guid         -> [ebp-0x24]
u16 roster_n     -> conn+0x218   (nº de roster elements que o cliente espera)
bool tem_registro (só se vt[0x1c]()>0) ; se 1 -> registro de player -> conn+0x16c
```

Emissores (para referência do lado host): os construtores são `0x8efb19(buf,type)` e
`0x8efb3d(buf,type,arg)`; o `push <type>` antes do call dá a tabela de tipos **15..28**
(`0xf,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1a,0x1c`), e os handlers é que
emitem **4, 5, 7, 10, 14** (tipo vindo de argumento — por isso não aparecem com constante).

---

## 3. O gate — três rodadas medidas

Receita idêntica à do R84 (`FORCEJOIN_AT=700`, `NETTRANSPORT=1`, `NETCONN=8`,
`NETOPIMPL=9`), com `mkdir -p /tmp/match3` e `GLDUMP=200,600,1000,1500
GLDUMPDIR=/tmp/match3`. Servidor: `R85_server.py` (novo).

| rodada | script GM | resultado |
|---|---|---|
| R85A | accept antigo de 7 B + tipos 8/9 | framing LE → `player -2147483520` (descobriu o BE); dispatch OK |
| **R85B** | accept **hello 37 B** + `8`, `9`, `9`, `10` | **`estado=4 → 5`** pelo tipo 9; 2/8/9/10 despachados; `exit 0`; 0 SIGSEGV |
| **R85C** | hello + `8`, `9`, `6`, `7`, `11`, `12`, `13`, `3`, `5` | 2/6/7/8/9/11/12/13 despachados, **cliente EMITE tipo 7**, estado 5 mantido, `exit 0`, 0 SIGSEGV |
| **R85D** | hello + `8`, `9`, **`3`**, `5` (cedo, antes do laço do NetClient) | tipo **3 despachado**: `GM: Received roster element.` + `GM: Processed roster notice for player id …`; o **registro de player** com corpo zerado **desalinha o stream** → enxurrada de *"Dropped packet because of invalid packet type"* e o cliente **trava girando** (rc=124 por `timeout`, sem SIGSEGV) |
| **R85E** | binário novo + `NETTICKRECV=1`, script `8`,`9` cedo e `8`,`6`,`9` em +8/+9/+10 s | **o pump passa a rodar dentro do laço**: os três datagramas tardios foram despachados (`TICK 0x8ed509` → `TYPE lido 0x08/0x06/0x09` → `GM: Received full mesh` / `join complete` às 00:34:12 e 00:34:14) e o cliente **respondeu tipo 7** (`RX #7 len=10 low-nibble=7`). `exit 0`, 0 SIGSEGV |
| **R85F** | `NETTICKRECV=1` + `NPPSEND=1 NPPCHAL=1100009e51be946936` (o CHALLENGE de 9 B do servidor do próprio jogo, copiado do `R83_A.pcap`) | o CHALLENGE chega ao socket do **NetClient** (`[nc] RX from … 9 bytes` ×5) e **não muda nada**: `0x82bfa5` segue devolvendo `eax=18` (1502 de 1503 voltas) — o step do connect não aceita esse datagrama |

### 3.1 (a) o estado avança e o `rx` consome tipo > 2 — **MEDIDO** (R85B)

```
[t]RX 37 bytes ... -> 0x8eaf51(conn8=0x14f91338) | estado=7
[t]  TYPE lido pelo dispatch: 0x02 | DISPATCH ... type=2
[printf] GM: Received host hello.
[t]  NETTX_C4: [conn+0xc4]=0x80000000
[t]  NETTX_STATE: [conn+0x14]=4 (antes de dispatch)
[t]  TYPE lido pelo dispatch: 0x08 | DISPATCH ... type=8
[printf] GM: Received full mesh for player -2147483648.
[t]  TYPE lido pelo dispatch: 0x09 | DISPATCH entry=0x14f91678 [8]=0x008eb6d0 type=9
[printf] GM: Received join complete for player -2147483648.
[t]  0x8e9365(dispatch) -> 0x00000000 | estado=5 [+0x14]=5 [+0xc4]=0x80000000   <-- ESTADO 5
```

e no fio (`/tmp/R85B.pcap`): `18567 → cliente 37 B (0x82)`, `5 B (0x88)`, `5 B (0x89)`,
`5 B (0x89)`, `6 B (0x8a)`.

`NETTX_C4=0x80000000` / `NETTX_STATE=4` são os knobs de **simulação do que o servidor
atribui** (R82 §4): `[conn+0xc4]` é o id local que o remetente põe no corpo do tipo 9, e 4 é
o estado que o próprio `0x8ee75f` grava antes de criar o transporte. Sem os knobs o guard
não casa (`[conn+0xc4]=0`) **e** `vt[0x4c]` devolve 1 em estado 7 (join sintético) — é
exatamente o que travava R82/R83/R84.

### 3.2 (b) o mapa — **NÃO**. O PNG novo também não é o mapa

```
frame_0200.png  1 828 975 B  md5 d9ec33d3186593f07857ed7bf8924e5e  50 160 cores
                = BYTE-IDÊNTICO ao frame_0200 de 22/11 (render determinístico)
frame_0600.png  1 308 719 B  md5 f3a177d8cddae706bdef22ede7c9df42  97 764 cores
                present 600: 12 draws, 205 320 tris
```

O frame 600 muda de assinatura e de contagem de triângulos porque é o **mesmo carregamento
em outro instante** (a arte de título tem animação — R84 já media 97 764 cores nele), **não**
o mapa. Nenhuma linha `Levels/seaside_skirmish/client.zip` no log; os únicos `client.zip`
seguem sendo `Objects/Effects_client.zip` e `Menu_client.zip`. **Não declaro PASS em (b).**

### 3.3 O ponto exato onde para — medido em R85C/R85E/R85F

O cliente consome tudo até `estado=5` e **responde** (tipo 6 → o cliente emite tipo 7):

```
[t]  TYPE lido pelo dispatch: 0x06 | DISPATCH [8]=0x008e75b8 type=6
[server] RX #3 len=10 low-nibble=7 | 87 00 00 00 00 00 00 00 00   <-- o cliente RESPONDEU
```

**A causa raiz do "mensagem que chega e não é despachada" foi consertada** (§3.4): com
`NETTICKRECV=1` o tick do transporte roda também no recv do STEP, então datagramas que
chegam **durante** o laço do `NetClient::connect` são drenados (R85E: tipos 8/6/9 enviados em
+8/+9/+10 s despachados, com o `TICK 0x8ed509` na frente de cada um).

O muro que resta é o outro lado do mesmo laço: `NetClient::connect` (`0x82bfa5`) devolve
`eax=18` (0x12) **em 1502 de 1503 voltas** — ele não aceita o que chega:

```
[nc] #1003 .. #1023 SAIDA 0x82bfa5 eax=18 (0x12) -> "enviou e o recv estourou o tempo"
[nc] RX from 127.0.0.1:18567 9 bytes (entregues 9 ao jogo)     <-- o CHALLENGE do NPP entrou
[nc] #1002 SAIDA 0x82bfa5 eax=18                               <-- e o step continuou no timeout
```

Ou seja: **(1)** o handshake GM está conduzido até o estado 5 e o pump já roda no laço;
**(2)** o que falta para o mapa é o **connect do NetClient completar** — e o CHALLENGE de 9 B
que o servidor do próprio jogo manda (R83_A2) **não é aceito** pelo step do cliente quando
entregue pelo `recv` do objeto de endereço (ele espera outra classe/sequência, ou o step não é
quem consome o CHALLENGE). O pedido do mapa (`Levels/seaside_skirmish/client.zip`) não sai
enquanto esse passo não fechar.

### 3.4 A mudança no runtime (`win32_ext.c`, knob `NETTICKRECV`, OFF por padrão)

O tick do transporte (`0x8ed509` → `transport->vt[0x20]` = pump → `0x8eaf51` → dispatch) era
dirigido **só** do recv do PUMP (`vt+0x10` = `0x787a10`, `nc_recv2_hook`). O laço do
`NetClient::connect` chama o recv do **STEP** (`vt+0xc` = `0x787a22`, `nc_recv_hook`) e nunca
volta ao outro. `NETTICKRECV=1` dirige o tick também ali, e **só quando há datagrama pendente**
no socket do transporte (`tx_rx_pending()`, `MSG_PEEK|MSG_DONTWAIT`) — sem custo por volta.
Knob OFF por padrão: baseline re-medido idêntico (§topo).

---

## 4. Arquivos

| arquivo | o que é |
|---|---|
| `R85_server.py` | servidor GM com o framing medido (BE + viés), `ACCEPT=hello\|old`, `SCRIPT="d:type:hex,..."`, `NPPSEND/NPPCHAL` |
| `R85_pair.sh` | a rodada (par + tcpdump + GLDUMP, `mkdir -p` no diretório) |
| `R85_EVIDENCIA.md` | este relatório |
| `win32_ext.c` | **única** mudança de código: `nc_tick_if_pending`/`tx_rx_pending` + `NETTICKRECV` (OFF por padrão) |
| `/tmp/R85B_client.log`, `/tmp/R85B.pcap` | **estado 4→5** pelo tipo 9 na rede |
| `/tmp/R85C_client.log`, `/tmp/R85C.pcap` | sweep 3..13 + o cliente **emitindo** tipo 7 + o laço `0x82bfa5` |
| `/tmp/R85E_client.log`, `/tmp/R85F_client.log` | `NETTICKRECV=1`: pump rodando no laço; NPP CHALLENGE entregue e recusado |
| `/tmp/R85_base.log` | baseline com tudo OFF (exit 0, 32 host fault, 0 missing) |
| `/tmp/match3/frame_0200.png`, `frame_0600.png` | as capturas do gate (não é o mapa) |

Baseline: `exit 0`, `0 SIGSEGV`, `0 [fatal] guest eip` nas três rodadas; nenhum `.c` do
runtime tocado; `/root/bfh-recovery` e `/root/pool/projects/bfh-browser` intocados.

## 5. Armadilhas novas

1. **Corpo é byte-aligned e BIG-ENDIAN** — o relatório anterior falava "4 bits" para o TYPE
   e ninguém tinha medido a ordem dos bytes. LE produz valores plausíveis e errados
   (`0x80000080` em vez de `0`), e o guard do tipo 9 nunca casa.
2. **O viés de sinal** (`+0x80/+0x8000/+0x80000000`) é o que faz `00 00 00 00` valer
   `0x80000000` — para "id 0" no fio é `00 00 00 00`, não `80 00 00 00`.
3. **`vt[0x4c]()==0` é metade do guard do tipo 9**: em estado 7/8 o handler devolve sem
   gravar 5 (R82 §8 já dizia; agora está claro que 4 é o estado certo).
4. **Depois do estado 5 o pump do transporte para**: mensagem que chega durante o laço
   `0x82bfa5` fica no socket e nunca é despachada — não é "framing errado".
5. **GLDUMP falha em silêncio** se o diretório não existir: `mkdir -p` sempre (bug do R84G).
6. **O registro de player (tipos 3 e 5) tem tamanho variável**: `i32` id + serializador
   (`0x90a6b2` → `vt[8]`), e um corpo chutado **desalinha o stream** — o cliente passa a ler
   lixo como TYPE e inunda o log com *"Dropped packet because of invalid packet type"*
   (R85D). Ele não morre; trava girando. O próximo card precisa do `vt[8]` do serializer
   (a lista de campos do registro), não de mais tentativa e erro.
7. **`Processed roster notice for player id %i (%d of %d)`** dá o contador do roster:
   é `conn+0x214` / `conn+0x218`, exatamente o par que o tipo 3 mexe — serve de sonda para
   saber se o registro foi aceito sem desalinhar.
