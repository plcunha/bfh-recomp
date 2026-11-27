# R86/R87 — o registro de player (vt[8] do serializador) DECODIFICADO e ACEITO; e o classificador do NPP do connect (classe 2 = CHALLENGE, classe 3 = ACCEPT)

Card `t_ae6813ae`. Binário de trabalho **`/tmp/bfh-crt` md5 `3422e3bd5073817e855f154ec8ea8b29`**
(R85 `ee103d7a…` + `0x8fec81` e os 9 slots da vtable do player liftados + 2 knobs de
diagnóstico OFF por padrão + o wrapper de `0x8492e9`). `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` **intacto**. `/root/bfh-recovery` e
`/root/pool/projects/bfh-browser` intocados.

> **Resultado em uma linha:** o muro 1 **caiu** — o corpo do tipo 3/5 é `i32 id` +
> **40 bytes** de registro, o cliente **processa o roster ("1 of 1")** e **responde com o
> tipo 4** ("Sent roster ack to host"); a causa raiz do desalinhamento do R85D **não era o
> formato do registro**, era o **pool de players sem capacidade** (o handler do host hello só
> inicializa o pool quando a **soma do bloco de mapa** do hello é `> 0`). No muro 2, o
> classificador do NPP está decodificado e medido: o cliente só trata **classe 2**
> (CHALLENGE) e **classe 3** (ACCEPT) — o `11 …` (classe 1) que o servidor do próprio jogo
> manda é consumido como "nada a fazer" (12 bits) e o connect fica no timeout.

---

## 1. O objeto "player" (medido com gdb na memória guest, não inferido)

O tipo 3 (`0x8ebcac`) lê `i32` id, procura em `0x8e732b` e, se não achar, aloca em
`0x8ea5a2(pool = conn8+0x178, -1, 0)`. O que sai dali **não é o nó do pool, é o PAYLOAD**:

```
nó (0x48 B, pool)              payload = player (0x40 B)
+0x00 vtable 0xe92420          +0x00 vtable primária   0xe961e0
+0x04 próximo livre            +0x04 vtable secundária 0xe961d4   <-- a interface do serializador
+0x08 ... payload ...          +0x08 conn      (escrito por 0x90a6b2)
                               +0x10 id        (escrito por 0x90a6b2)
```

`0x8ea5a2` devolve `edi` depois de `call [eax+4]` = slot 1 do nó = `0x8e8be7`
(`lea eax,[ecx+8]`), isto é **`nó+8`**. Medido no R89A (`BFHSITE=0x90a6d2`):

```
[site] 0090a6d2: this=1500f550 vtbl=00e961d4 target=0090aa1d a0=05fee6b0 a1=1500f54c a2=008e99d8
```

`this = player+4`, `player = 0x1500f54c`, e o nó alocado é `0x1500f544` (o gdb confirmou
`[0x1500f544]=0xe92420`, `[0x1500f54c]=0xe961e0`, `[0x1500f550]=0xe961d4`).

`0x90a6b2` faz `ecx = player+4; eax = [player+4]; call [eax+8]`: com `[player+4] = 0xe961d4`
(vtable **secundária**, cujos slots 0..2 são thunks `sub ecx,4`), o slot 2 é
**`0x90aa1d` = o desserializador do registro**.

### 1.1 A lista de campos do `vt[8]` (`0x90aa1d`, `ecx = player+4`, `arg = reader`)

| # | leitor | bytes | destino |
|---|---|---|---|
| 1 | `0x8c2836` i32 | 4 | `player+0x14` |
| 2 | `0x8c2836` i32 | 4 | `player+0x18` |
| 3 | `0x8c2c94` str (máx `0x80`) | 4+len | nome → `0x8cdbc0` (resolve no "profile manager") |
| 4 | `0x8c2866` u64 | 8 | `[ebp+0x68]`/`[ebp+0x6c]` → 2º/3º args de `0x8cdbc0` |
| 5 | `0x8c2c8f` i8 | 1 | `player+0x2c` (**estado**; `6` faz `0x8eb7a5` chamar `0x8eaffe`) |
| 6 | `0x8c289f` u64 | 8 | `[ebp+0x60]` → `0x8fe6cf([player+0x1c], &x)` |
| 7 | `0x8c2788` i8 | 1 | `player+0x34` |
| 8 | `0x90a210` (sub-leitor) | 1 (+bloco) | seletor: `2`→`0x8c075a`, `0`→`0x8c0aa6`, outro→**0 bytes** |
| 9 | `0x8c2c6e` bool | 1 | `player+0x3b` |
| 10 | `0x8c2866` u64 | 8 | `player+0x20` |

**Corpo do tipo 3/5 = `i32` id + os 10 campos = 40 bytes** (nome vazio, seletor ∉ {0,2}).
O `i32` id é lido **antes**, por `0x8eb7a5` (`0x8c2836`), e vai para `player+0x10` via
`0x90a6b2` — não é um campo do serializador.

Registro canônico usado nas rodadas (44 bytes, id `0x80000000`, nome vazio, seletor 1):

```
00 00 00 00               id                          (i32 0x8c2836: wire = v-0x80000000)
00 00 00 00               campo 1  -> player+0x14
00 00 00 00               campo 2  -> player+0x18
00 00 00 00               nome: len 0 (str)
00 00 00 00 00 00 00 00   campo 4  (u64)
80                        campo 5  -> player+0x2c (estado)
00 00 00 00 00 00 00 00   campo 6  (u64)
80                        campo 7  -> player+0x34
81                        seletor = 1 (nenhum sub-bloco)
00                        campo 9  (bool)
00 00 00 00 00 00 00 00   campo 10 -> player+0x20
```

## 2. A causa raiz do desalinhamento do R85D: o POOL sem capacidade

`0x8ec298` (host hello), na ordem:

```
[conn8+0x218] = u16 roster_n
eax = 0x8e5c27(conn8)                  ; 2 × vt[0x40](0)
if (eax > 0) 0x8ec086(conn8+0x1e0, eax)
if ([ebp-0x18] > 0) {                  ; [ebp-0x18] = 0x8e5753() = [conn+0x1f0]+[conn+0x1f4]
    0x8ea462(conn8+0x178, n, 0, 0)     ; POOL DE PLAYERS   (n = a soma do bloco de mapa)
    0x8ea462(conn8+0x1a4, n, 1, 0)     ; 2º pool
    0x8ec086(conn8+0x1d0, n, 0)
    bool = read_bool(reader)           ; registro de player EMBUTIDO no hello (opcional)
    if (bool) { player = 0x8eb7a5(conn8, reader); conn8+0x16c = player; ... }
}
```

`0x8e5753` soma os **dois `u16` do bloco de mapa** (`0x8e5690`: `2 × (u16 + bool)`). Com o
hello antigo (mapa 0+0) a soma é 0 → **o pool nunca é inicializado** → `0x8ea5a2` cai em
`[pool+0x10] <= 0` e devolve **0** → `0x90a6b2(player=0)` → `[player+4] = MR32(4)` (memória
do guest no endereço 4) → `call [lixo+8]` → os `[fatal] host fault` do R85D e o
`TYPE lido 0x80` em cascata. **Não era o formato do registro.**

Correção (só no servidor, nenhum código do runtime): bloco de mapa **não nulo**,
`MAPA=4 MAPB=4` → `n = 8` slots. Medido (R89A, R90B, R91A, R92A, R93A):

```
GM: Received roster element.
[site] 0090a6d2: this=1500f550 vtbl=00e961d4 target=0090aa1d ...
GM: Processed roster notice for player id -2147483648 (1 of 1).     <-- contador SANE (era 9354562 de -2123)
GM: Sent roster ack to host.                                        <-- tipo 4 (84) no fio
```

e o **tipo 5** com o registro de id `0x80000002` / nome `JoinPOC`:

```
GM: Received join for player -2147483646.       <-- id = 0x80000002 (o que mandamos)
```

Um único datagrama processa **um** elemento (o handler lê um registro por pacote), então a
sonda multimodal é por datagrama, não por corpo concatenado.

## 3. Armadilha nova (custou duas rodadas): `NETMAXP` TRAVA o cliente

`[conn8+0x1ac]` **é o contador de usados do 2º pool** (`conn8+0x1a4`): o acessor `vt[0x1c]` do
objeto externo (`0x8eaab9` → `+8` → `[eax+0x20]` = `0x8e9f23`) devolve `[conn8+0x1ac]`, e
`0x8ea462` chama **`0x8e691c` (limpar a lista)** ANTES de dimensionar. Com `[pool2+8] = 8` e a
lista vazia (`[pool2+0x14] == 0`), `0x8e653a` gira em `while ([pool+8] > 0) { ... 0x8e64bb }`
**para sempre** — `0x8e64bb` sai sem decrementar quando a cabeça é nula. Medido (R88A/R90A):
cliente a **121 %** de CPU, sem log, backtrace
`sub_008e64bb ← sub_008e653a ← sub_008e691c ← sub_008ea462 ← sub_008ec298`.
**Não use `NETMAXP`**; o gate correto é o bloco de mapa do hello. O knob ficou no binário,
OFF por padrão, só para reproduzir o travamento.

## 4. Muro 2 — o classificador do NPP (`0x8492e9`) e a classe certa

O laço de `0x82bfa5` entrega o datagrama ao parser `[nc+0xfc]` (`0x81408c` → `0x813b10`:
`+0 buf`, `+4 len`, `+8 pos`, `+0x18 bits`) e classifica com **`0x8492e9`**:

```
sub_0058ece1(parser, 4) -> *arg    (CLASSE)
sub_0058ece1(parser, 8) -> *edx    (FLAGS)
al = 1 se [parser+0x20]==0 (sem erro)
```

e `0x82bfa5` decide (asm em `0x82c162`: `dec eax; dec eax; je` = **2**, `dec; je` = **3**):

| classe | handler | o que ele lê |
|---|---|---|
| **2** | `0x82bec6` (CHALLENGE) | 8 bits → `[nc+0xa4]`, 32 bits → timing, 1 bit (se 1, reset); **responde** |
| **3** | `0x82b2d8` (ACCEPT) | 32 bits + 1 bit (se 1, `0x100` bits de chave em `[nc+0x134]`); **fecha o connect** |

O leitor é **MSB-first** (`0x813a52`: `(byte_seguinte << (8-off)) | (byte >> off)`, máscara
`(1<<n)-1`): `11` → classe **1**, `21` → classe **2**, `31` → classe **3**.

**MEDIDO (R89A/`[nc] parser`):** o CHALLENGE de 9 B do servidor do próprio jogo
(`11 00 00 9e 51 be 94 69 36`, classe **1**) chega ao socket do NetClient
(`[nc] RX from 127.0.0.1:18567 9 bytes`) e o parser fica `bits=72 err=0` consumindo
**exatamente 12 bits** (4 de classe + 8 de flags) — classe 1 não tem handler, então o connect
segue devolvendo `eax=0x12` (timeout). **É por isso que o cliente nunca respondeu ao servidor
do próprio jogo.**

**Tamanho mínimo (armadilha):** o classificador já consome **4+8 bits**, e o handler lê a
partir do bit 12. Então o datagrama do CHALLENGE precisa de **4+8+8+32+1 = 53 bits (7 B)** e o
do ACCEPT de **4+8+32+1 = 45 bits (6 B)** — um CHALLENGE de 6 B (48 bits) faz o handler falhar
na última leitura e o connect continua em timeout.

```
CHALLENGE classe 2 (7 B):  20 00 01 23 45 67 80
ACCEPT    classe 3 (6 B):  30 01 23 45 67 80
```

O lado runtime do muro 2 **já está pronto** (R85): o recv do step (`0x787a22`) recebe o
datagrama e `NETTICKRECV=1` faz o pump rodar dentro do laço do `0x82bfa5` (R85E). O que falta
é **fechar o estado do handler** — ver §4.2.

### 4.2 O que a rodada com o CHALLENGE certo mediu (R95A/R97A) — e o que falta

Com o binário do R85 (`/tmp/bfh-crt.r89pre`) e o CHALLENGE de **7 B classe 2**:

```
servidor: [nppauto] CHALLENGE classe 2 7 B 20 00 01 23 45 67 80
cliente : [nc] RX from 127.0.0.1:18567 7 bytes (entregues 7 ao jogo)     ×4-5
servidor: [nppauto] ACCEPT classe 3 6 B 30 01 23 45 67 80   ← o cliente MANDOU de novo
cliente : [nc] RX from 127.0.0.1:18567 6 bytes (entregues 6 ao jogo)     ← o ACCEPT chegou
```

Ou seja: **classe 2 é aceita e o handler responde** (aparece datagrama novo no servidor), e o
ACCEPT de classe 3 também chega ao recv do step. **Mesmo assim `0x82bfa5` continua devolvendo
`eax=0x12` em 1502 de 1503 voltas** — o estado que falta não é o framing do NPP: ou o
`0x82bec6` sai por um caminho de erro depois de responder (`0x82b363` → `push 6`), ou o
`[nc+0xbc]`/adapter (`+0xa0` continua 1, nunca vira 2) não permite a transição. O próximo
card deve medir `eax` de `0x82bec6` e `0x82b363` (dois `call` diretos — precisam de wrapper,
como o `0x8492e9` ganhou aqui) e o `[nc+0xbc+0xa0]`.

Um detalhe de infraestrutura que ficou claro: o socket do NetClient **só existe em algumas
rodadas** (nas R91A/R93A/R94A/R96A só o socket do transporte mandou datagrama); quando ele
aparece, o CHALLENGE chega. Para o teste do muro 2 é preciso rodada com `[nc] RX` presente.

### 4.1 Instrumentação deixada no binário

* `NCPARSE=1`: wrapper de `0x8492e9` (rename em `build_f3d.sh`) imprime
  `[nc] 0x8492e9 parser=… bitpos a->b bits=N class=K flags=0xNN ret=R` (até 40 linhas);
* o log `[nc] parser 0x…: bitpos=… bits=… err=… code=…` no `sub_0082bfa5_log`;
* `R92_server.py`: `NPPAUTO` manda CHALLENGE **classe 2** e, no datagrama seguinte do mesmo
  port, ACCEPT **classe 3**; `NPPPEER=1` também manda o CHALLENGE para o port do transporte
  (o HLE entrega SEND e RECV do jogo por sockets distintos — só o `g_nc_fd` interessa).

## 5. Arquivos e receita

| arquivo | o que é |
|---|---|
| `win32_ext.c` | **única** mudança de código: `NETMAXP` (OFF; só reproduz o travamento), `NCPARSE` e o dump do parser |
| `build_f3d.sh` | rename `sub_008492e9 -> sub_008492e9_lifted` (wrapper do classificador) |
| `missing_targets.txt` | `0x8fec81` + os 9 slots da vtable do player (`0x90a595..0x90a612`, `0x90aa1d`) |
| `R86_pair.sh`..`R92_pair.sh` | as rodadas (par + tcpdump + GLDUMP, `mkdir -p`) |
| `R87_server.py` | `R85_server.py` + `NPPAUTO` |
| `R88_server.py` | + `MAPA`/`MAPB` (os dois `u16` do bloco de mapa) |
| `R90_server.py` | + `NPPCHALS` (rotaciona variantes de CHALLENGE) |
| `R92_server.py` | + classes 2/3 do NPP (`NPPCHAL=200123456780`) |

Receita que funciona (mínima, sem knob de diagnóstico):

```bash
mkdir -p /tmp/match4
TAG=R91A NETMAXP=0 MAPA=4 MAPB=4 \
  SCRIPT="0.3:8:00000000,0.6:9:00000000,1.0:3:00000000000000000000000000000000
          8000000000000000008081000000000000000000" \
  bash R90_pair.sh
```

## 6. Rodadas desta investigação

| rodada | binário | o que mediu |
|---|---|---|
| R86A | R85 | `[site] 0090a6d2: this=00000004 vtbl=00000000` → **player NULL** (o pool não existe); `[missing] 0x8fec81` |
| R87A | +NETMAXP | `NETMAXP=8` aplicado, player ainda NULL (o gate é o mapa, não `+0x1ac`) |
| R88A/R90A | idem | `NETMAXP=8` sobrescreve o contador do pool2 → **loop infinito** em `0x8e653a` (gdb) |
| **R89A** | idem | `MAPA=4 MAPB=4` + `NETMAXP=0` → **pool inicializado**, `vt[8] = 0x90aa1d`, **"Processed roster notice (1 of 1)"** + **ack tipo 4** |
| R90B | +lifts | 2 registros num datagrama → só 1 elemento (1 por pacote); **tipo 5** com id `0x80000002` |
| R91A/R93A/R94A | +wrapper | `[missing]` só os 2 do baseline (0x949b5c, 0xb00020); roster OK; o socket do NetClient não apareceu nessas rodadas |
| R95A | r89pre | CHALLENGE **classe 2 de 6 B** chega e o cliente responde (ACCEPT3 disparado), mas 48 bits < 53 → handler falha; connect 18 |
| R96A | +wrapper | sem socket do NetClient na rodada (nada de NPP) |
| **R97A** | r89pre | CHALLENGE **classe 2 de 7 B** + ACCEPT **classe 3 de 6 B**, os dois entregues ao recv do step (`[nc] RX 7 B` ×5, `6 B` ×2) e o cliente responde; **connect ainda `eax=0x12`** (1502/1503) |
| baseline R74 | este binário | `exit 0`, **32** `host fault`, **0** `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 0 `[nc]`, 0 `[forcejoin]` — idêntico ao R82..R85 |

**Gate do card: NÃO cumprido** — `Levels/seaside_skirmish/client.zip` não aparece no log e os
PNGs continuam na tela de carregamento. O que este card entrega é o **muro 1 fechado com
prova** (registro aceito + ack) e o **muro 2 caracterizado até o bit** (classe 2/3, tamanhos
mínimos, entrega confirmada nos dois sentidos).

Baseline e regras do R85 valem: `pkill -9 -x exe` entre rodadas, `nice -n 19`, knobs OFF por
padrão, `python/bf2/__init__.py` md5 imutável, `mkdir -p` no GLDUMPDIR.
