# R82 — o transporte da conexão **existe e faz I/O**: sendto de 78 B, accept de volta, `conn+0x23c` alimentado e **estado 5 pelo handler id 9** (`0x8eb6d0`)

Card `t_049ea7d0`. Binário `/tmp/bfh-crt` md5 **`435375ea791f9ceb7d5b50f4fa1e86f7`**
(= R81 `0efc8c26…` + instrumentação do transporte, **tudo OFF por padrão**).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto nos 5 caminhos**.
Baseline com knobs OFF (`/tmp/R82_base1.log`): **exit 0**, **32** `host fault`, 0 `[missing]`,
35 `SettingsManager.`, 367 `vsprintf_s`, **0 `[nc]`**. `linkholes`: **99 símbolos**, idêntico.

> **Resultado em uma linha:** a rota (b) do card — *dar ao driver a factory que
> `0x8edcc7` espera* — não era possível como escrita: o "driver" **não existe no
> cliente** (classe `0xe93178`, criada só pelo caminho de HOST `0x8b8e81`, 0 objetos
> no heap) e `[gm+0x94]` **não é** o driver, é `params+0x88` = **a porta** que o
> próprio jogo grava. A HLE então materializa o transporte com o contrato medido do
> jogo (vtable própria em memória guest, slots `dispatch_patch`'d): **send =
> `sendto` real**, **pump = `recvfrom` → receptor do próprio jogo `0x8eaf51` →
> `conn+0x23c`**, e o dispatch de pacote de sistema `0x8e9365` lê o TYPE e chama o
> **handler id 9 = `0x8eb6d0`, que grava ESTADO 5**. Medido: `[conn+0x164] =
> 0x10bd79c0`, `sendto(127.0.0.1:18567)=78`, accept de 7 B de volta, `0x8eaf51 → 1`,
> `TYPE=0x09`, `[tid9] estado 4 → 5` e `GM: Received join complete for player -2147483648.`

---

## 1. Correção do R81: `NETOPIMPL_MAKECONN` passava o `this` ERRADO

O R81 concluiu que "a factory devolveu um endereço de stack" (`[conn+0x164] =
0x05feeb0c`). **Não era a factory**: o knob chamava `0x8edcc7` com `ecx = conn-8`
(o objeto cru), e a função espera **conexão+8** (`conn8 = [gm+0x1e8]`). Prova
medida com o wrapper novo `NETTRANS=1` (`/tmp/R76_r82d_client.log`):

```
[trans] 0x8edcc7 ENTRADA raw=0x10bb5a50 | gm=[raw+0xc]=0x00e92750   <-- VTABLE, não o GM
        driver=[gm+0x94]=0x008eab30 vt=0xe908e983 vt[0x10]=0         <-- .rdata, factory NULA
```

Com o `this` certo (`conn8 = 0x10bb5a58`, `/tmp/R76_r82f_client.log`):

```
[trans] 0x8edcc7 ENTRADA raw=0x10bb5a58 | gm=[raw+0xc]=0x10bb4ce0 driver=[gm+0x94]=0x00004887 vt=0xdeadbeef vt[0x10]=0
[trans]   conn obj=0x10bb5a50 vt=0x00e92838: 00e92838 00000000 00e92768 00e92750 00e9273c 10bb4ce0 ...
[trans]   gm=0x10bb4ce0 vt=0x00e8c6d0 +0x88..0x9c: 00000000 00000000 00000000 00004887 37323168 302e302e
[trans]   objetos vt=0xe93178 no heap: 0
```

* `0x4887` = **18567** = a porta; `37323168`/`302e302e` = `"h127"`/`".0.0"` = o começo
  de `params+0x8d` = `"127.0.0.1"`. Ou seja `gm+0x94` = `params+0x88` (o `params` mora
  em `gm+0xc` e o setter do próprio jogo `0x8b59b8` grava a porta em `params+0x88`).
  O mesmo endereço que `0x8edcc7` lê como "driver" (`mov 0x94(%edx),%ebx`, objdump
  `0x8edd06`). **Não há driver no cliente.**
* Quem cria o objeto de classe `0xe93178` (vtable com a factory `vt[0x10] = 0x8f0b64`)
  é **`0x8b8e81`** (`[esi+0x94] = new(0x20); 0x8f0ae6(…)`, "GM: Game Manager listening
  on port"), chamado de `0x8d7d39`/`0x8d7f49` = front end de **HOST GAME**.
* A varredura do heap por `vt == 0xe93178` na hora do join dá **0 objetos**.

## 2. Item 1 — o transporte materializado e o `sendto` real

Knob novo **`NETTRANSPORT=1`** (OFF por padrão). Ele instala em `[conn8+0x164]` um
objeto guest com vtable própria (`vt[0]` dtor, `[4]` addListener, `[8]` start,
`[0xc]` stop, `[0x10]` **send**, `[0x20]` **pump**, `[0x28]` shutdown), cada slot num
endereço dentro de `.text` (`0xD20000+`) posto em `g_dtab` por `dispatch_patch` — é o
**mesmo contrato** que `0x8edcc7`/`0x8e5aae`/`0x8ed509`/`0x8eaffe` chamam.

`send` = `sendto` UDP real no destino do connect (127.0.0.1:18567) por um socket
**próprio** do transporte. Rodada canônica `/tmp/R76_r82u_client.log`:

```
[tx] TRANSPORTE instalado: conn8=0x10bb5a58 [+0x164]=0x10bd79c0 obj=0x10bd79c0 vt=0x10bd7980 fd=10
[tx] SEND #1 buf=0x10b85080 len=78 a3=0 a4=0 a5=1 -> sendto(127.0.0.1:18567)=78 ok
```

e o mesmo no fio (`/tmp/R76_r82u.pcap`, `tcpdump -r`):

```
22:23:47.293150 127.0.0.1.33797 > 127.0.0.1.18567: UDP, length 78   <-- o datagrama do NetClient
22:23:47.293746 127.0.0.1.18567 > 127.0.0.1.33797: UDP, length 7    <-- accept (tipo 2) do R73
22:23:47.897043 127.0.0.1.18567 > 127.0.0.1.33797: UDP, length 2    <-- probe tipo 9
```

O servidor R73 dá o accept bit-packed porque `bits(data,0,4)==1` é satisfeito pelo
primeiro byte **0x11** do datagrama — a condição que o R73 nunca via por falta de
transporte). O 1º datagrama de 78 B do cliente é o do NetClient (`buf=0x10b85080`,
`0x11 0x20 0x00 0x01 …`).

## 3. Item 2 — o `recv` do transporte alimenta `conn+0x23c`

O `pump` (`vt[0x20]`, chamado pelo tick `0x8ed509`) faz `recvfrom` no socket do
transporte e entrega o datagrama ao **receptor do próprio jogo**, `0x8eaf51(conn8, desc)`
com o descritor `{+0=1, +4=data, +8=len, +0xc=flags, +0x10=id do canal}` (layout lido
de `0x8eaf51`; `+0x10 = -1` = "sem canal", que é o caso da conexão principal — com
qualquer outro valor o dispatch **descarta** via `0x8e732b`).

```
[tx] RX 7 bytes de 127.0.0.1:18567 (via send) -> 0x8eaf51 | estado=7
[tx]   0x8eaf51 -> 0x00000001 | fila+0x23c: +8=1 +c=1 +14=10bb6464 (head) +18=10bb6464 (tail)
[tx]   0x8e667a(lista,0) = 0x10bb646c        <-- o dispatch pega o elemento
[tx]   ENTRA 0x8e9365(dispatch) ecx=0x10bb5a58 | count=1 head=0x10bb6464
[tx]   TYPE lido pelo dispatch: 0x92 | SAI 0x8e9365 eax=0 count=0   <-- drenou
```

Detalhe de protocolo descoberto: **o campo TYPE do pacote de sistema vai no fio com o
bit alto ligado**. `0x8c2c8f` grava `valor + 0x80` e `0x8e93e1` compara com `0x1c`
(unsigned). O accept do R73 começa com `0x12` → lê `0x92` → *"GM: Dropped packet because
of invalid packet type"*. Para o tipo 9 o byte tem de ser **`0x89`** → lê `0x09`.

Com o probe `8900` (`/tmp/R76_r82r_client.log`):

```
[tid9] 0x8eb6d0 ENTRADA this=0x10bb5a58 a1=0x9 a2=0 a3=0x05fee5ac | estado=7 [+0xc4]=0
```

## 4. Item 3 — **estado 5** pelo dispatch id 9

O guard do handler é `cmp eax,[conn+0xc4]` (id lido da mensagem × id local) e, depois,
`vt[0x4c]()`; `vt[0x4c] = 0x8e9e16` devolve **1 quando o estado é 7 ou 8** — nesse
estado o handler **não grava 5** (é o "já conectado"). O join sintético dos cards
anteriores (`0x90a343`) deixa a conexão em **7**, então estado 5 é inalcançável dali.

Dois knobs de semântica (só com `NETTRANSPORT=1`):
`NETTX_C4=<hex>` grava `[conn+0xc4]` (o campo que o guard compara; a leitura de 4 bits
sai como `0x80000000|nibble`, medido) e `NETTX_STATE=<n>` grava `[conn+0x14]` **só
enquanto o estado não é 5** (o `0x8ee75f` do próprio jogo faz 3→4 antes de criar o
transporte; 4 é o estado de "join em andamento").

Rodada canônica `/tmp/R76_r82u_client.log` (`NETOPIMPL=9 NETCONN=8 NETTRANSPORT=1
NETTX_C4=0x80000000 NETTX_STATE=4`, probe `0.5:8900`):

```
[tx] RX 2 bytes de 127.0.0.1:18567 -> 0x8eaf51 | estado=4
[tx]   TYPE lido pelo dispatch: 0x09
[tx]   DISPATCH 0x8e66b8 entry=0x10bb5d98 [0]=0x008e6ee2 [8]=0x008eb6d0 type=9
[tid9] 0x8eb6d0 ENTRADA this=0x10bb5a58 a1=0x00000009 a3=0x05fee5ac | estado=4 [+0xc4]=0x80000000
[printf] GM: Received join complete for player -2147483648.
[tid9] 0x8eb6d0 SAIDA eax=0x00000000 | estado[this+0x14]=5
[tx]   0x8e9365(dispatch) -> estado=5 [+0x14]=5
```

**ESTADO 5 gravado pelo handler id 9, com o guard do player id satisfeito**, a partir
de um datagrama que veio pela rede pelo transporte materializado.

## 5. O que ainda não fecha (com endereço)

O estado 5 foi obtido com `NETTX_STATE=4` **antes** do dispatch, porque o join
sintético (`0x90a343` → `0x8ecf0c`) já deixou o `conn` em 7. A sequência real é
`3 → accept → tipo 9 → 5 → (gate abre) → send do NetClient`; no nosso runtime o
send do NetClient é o que **abre** o caminho (gate em 7). Para fechar sem knob:

1. manter a conexão em **3/4** depois do join (não chamar o atalho `0x90a343`);
2. com o transporte instalado, enviar o **join request** pelo transporte (o texto
   `PORT=…/TYPE=G/TID=1` que hoje sai pela ponte da HLE, porta 35330 no pcap);
3. receber o tipo 9 → handler 9 → **5** → gate `0x8b988c` abre por `estado==5`;
4. só então o NetClient manda os 78 B (tipo 1) e o loop de recv do NetClient
   (`0x787a10`, `[nc] RECVPUMP`) passa a ser o consumidor.

Forçar `NETTX_STATE=3` (em vez de 4) **derruba o cliente** (`SIGSEGV guest eip=0x00407c04
esp=0xfffffffe` no callback `0x8e9461`) — o estado 3 é consumido por um caminho de
timer/tick que a HLE não dirige; 4 não.

## 6. Instrumentos novos (todos OFF por padrão)

| knob | o que faz |
|---|---|
| `NETTRANS=1` | wrappers de símbolo em `0x8edcc7`, `0x8f0b64` (factory), `0x8efc7f` (ctor), `0x8cbd8e` (new): imprime driver/vt/factory/args e se o ponteiro caiu na pilha |
| `NETTRANSPORT=1` | instala o transporte HLE em `[conn+8+0x164]`; send=`sendto`, pump=`recvfrom`+`0x8eaf51`+dispatch |
| `NETTX_C4=<hex>` | grava `[conn+0xc4]` antes do dispatch (guard do handler 9) |
| `NETTX_STATE=<n>` | grava `[conn+0x14]` antes do dispatch, só se ainda não for 5 |

Hooks de símbolo acrescentados: `0x8e9365` (dispatch de pacote de sistema), `0x8c2c8f`
(leitura do TYPE), `0x8e66b8` (thunk que chama o handler), `0x8edcc7`, `0x8f0b64`,
`0x8efc7f`, `0x8cbd8e`.

## 7. Rodadas

| log | env | resultado |
|---|---|---|
| `/tmp/R76_r82b_client.log` | `MALLOG=1 MAKECONN=1` (this errado) | "Making host connection" + `[+0x164]=0x05feeb0c` (pilha) — artefato do `this` |
| `/tmp/R76_r82d/f` | + `NETTRANS=1` | `gm=[raw+0xc]` era a vtable; com `conn8`, `[gm+0x94]=0x4887` (porta) |
| `/tmp/R76_r82g/i` | `NETTRANSPORT=1` (fd compartilhado) | 1º `sendto` de 78 B pelo transporte; accept de 7 B recebido |
| `/tmp/R76_r82j..r82q` | `NETTRANSPORT=1` + probe do R73 | accept dropado como tipo inválido (`0x92`); com `0x89` o TYPE lê 9 e o handler 9 é chamado (estado 7, guard 0×`0x80000000`) |
| **`/tmp/R76_r82u_client.log`** | + `NETTX_C4=0x80000000 NETTX_STATE=4`, probe `0.5:8900` | **`tipo 9 → 0x8eb6d0 → estado 5`**, com `sendto`/accept no pcap |
| `/tmp/R82_base1.log` | knobs OFF | exit 0, 32 host fault, 0 `[missing]`, 0 `[nc]` |

## 8. Armadilhas novas

* **`[gm+0x94]` não é o driver do cliente**: é `params+0x88` = a porta (o `params`
  mora em `gm+0xc`). O driver de classe `0xe93178` só nasce no caminho de HOST.
* **`NETOPIMPL_MAKECONN` com `ecx = conn-8`** lia a vtable do nome como "GM" e a
  factory como 0; o endereço de pilha que o R81 viu era `&out` (`ebp-0x34`).
* **TYPE do pacote de sistema = `0x80|tipo` no fio** (`0x8c2c8f` soma `0x80`; o
  dispatch compara com `0x1c` sem máscara).
* **`vt[0x4c] = 0x8e9e16`** devolve 1 para estado 7/8 → o handler do join complete
  **não** grava 5 nesses estados.
* **`[conn+0x164]` é `conn8+0x164` (obj+0x16c)**: ler em `obj+0x164` (o que os logs
  antigos faziam) dá 0 sempre.
* **Forçar estado 3 derruba o cliente**; 4 é seguro e é o estado que o próprio
  `0x8ee75f` usa antes de criar o transporte.
* **O socket do transporte tem de ser próprio**: compartilhar o fd da ponte faz o
  pump do NetClient (`0x787a10`) e o do transporte competirem pelo mesmo datagrama.

## 9. Arquivos tocados

`win32_ext.c` (bloco `NETTRANS` com 4 wrappers de medição, bloco `NETTRANSPORT` com o
transporte HLE e os knobs `NETTX_*`, wrappers de `0x8e9365`/`0x8c2c8f`/`0x8e66b8`,
chamada do install no `nc_send_hook` e no `netop_postjoin`, tick dirigido a partir do
`nc_recv2_hook`), `build_f3d.sh` (renomes `objcopy`: `0x8edcc7`, `0x8f0b64`,
`0x8efc7f`, `0x8cbd8e`, `0x8e9365`, `0x8c2c8f`, `0x8e66b8`), `R82_EVIDENCIA.md`.
Binário `/tmp/bfh-crt` md5 `435375ea791f9ceb7d5b50f4fa1e86f7`; baseline intacto;
`linkholes` 99 idêntico; `python/bf2/__init__.py` intacto nos 5 caminhos.
