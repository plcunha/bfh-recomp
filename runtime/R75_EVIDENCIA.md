# R75 — quem cria a conexão primária do serviço `B[2]` (GameManager), medido

Card `t_33933a91`. Binário de trabalho **`/tmp/bfh-crt` md5 `2d39b5ff376a61f299f2e641e5856c88`**
= o R74 (`906b1e81…`) + os hooks/knob `NETCONN` de `win32_ext.c` e os contadores de socket de
`bfh_winsock.c` (§6). Backup do anterior: `/tmp/bfh-crt.r75pre` (md5 `906b1e819e623654d270d914d7fc959d`).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto** (medido no baseline, §5).
Knob novo **OFF por padrão**; baseline idêntico ao R72/R73/R74 (§5).

> **Resultado em uma linha:** a pergunta "qual código grava `[B[2]+0x1e8]`" está **respondida e
> materializada** — é `0x8ba16d` (vt[0x34] do GameManager) → `0x8b9ae9` (cria `new 0xa08` +
> ctor `0x8ee84b`) → `0x8ec8ce` (init), e com o knob `NETCONN` o slot **deixa de ser zero**
> (`[B[2]+0x1ec] = objeto`, `[B[2]+0x1e8] = objeto+8`). **Mas o critério de pronto NÃO foi
> atingido**: o init cai no ramo de *host* (endereço vazio) e morre com `0xfffffd99`, então
> `0x8b988c` (o gate do send) continua devolvendo 0, **nenhum `socket()` do guest** aparece e o
> pump não recebe nada pelo caminho próprio.

---

## 1. O caminho do send, de novo (para ancorar)

```
0x787765  hub = 0x8b0ef5([0x11fcce0]); gm = hub->vt[0x34]() = [hub+0xb8] = B[2]
          jmp gm->vt[0x24] = 0x8b988c
0x8b988c  eax = [gm+0x1e8]; if (!eax) return 0
          if ([eax+0x208] != 0) return 0            ; <<< medido = 5 nos ramos de erro
          if ([eax+0x14] == 5) return eax           ; estado "conectado"
          if (!eax->vt[0x4c]()) return 0
          return [gm+0x1e8]
```

`B[2]` é o **GameManager** (`vtable 0xe8c6d0`, 24 slots; as strings `GM: …` ficam em
`0xe91dxx`: "GM: Game Start Request Received", "GM: Warning: No activty detected from host",
"MakeConnId created connident"). O objeto guardado em `[B[2]+0x1e8]` é **`objeto+8`** de uma
alocação de **0xa08** bytes (classe com vtable `0xe92838` e a interface secundária `0xe92768`).

## 2. Quem grava `[B[2]+0x1e8]` — o desmonte

```
0x8ba16d   (vtable do GameManager, slot 0x34 -- `gam vt[0x34]()`)
    if ([gm+0x1ec] != 0) goto 0x8ba1b5            ; já existe / erro -618 (0xfffffd96)
    obj = 0x8b9ae9(&gm+0xc, 0, 0, arg)            ; <<< o CRIADOR
    [gm+0x1ec] = obj
    [gm+0x1e8] = obj ? obj+8 : 0                  ; <<< o slot que o send lê
    0x8b84a6(&gm+0x4c, 0x8b82f9)                  ; notifica listeners
    return [gm+0x1e8]

0x8b9ae9   (GameManager::createConnection, `ret $0x10` = 4 args)
    obj = 0x8cbd8e(0xa08)                         ; operator new
    0x8ee84b(obj)                                 ; ctor: vt 0xe92010/0xe92838/0xe92768/…
    0x8b87b6/0x8b9551/0x8b84db(&gm+0x21c, …)      ; insere obj na lista do GameManager
    0x8ec8ce(obj, arg1..arg5)                     ; <<< init; retorna obj
    return obj

0x8ec8ce   (init da conexão, `ecx = obj`, args: (this_arg, params, a2, a3, a4))
    [obj+0x14] = gm            ; arg que 0x8b9ae9 recebe de 0x8ba16d (o `this` do GM)
    [obj+0x18] = a4
    0x8b83f2(obj+0x560, params) ; COPY-ASSIGN: params -> obj+0x560 (0x8b76bc)
    if (byte at 0x8b5714(params) == byte at 0xd2b3d1)   ; 0xd2b3d1 = "" (string VAZIA)
         -> ramo HOST:  [obj+0x20]=1, [obj+0x218]=0, [obj+0x210]=5, [obj+0x214]=-615; jmp fim
    else -> ramo CLIENTE (0x8ec92d):
         [obj+0x8a8] = 0x8b5700(obj+0x560)
         [obj+0x9f4] = 0x8b59b1(params)
         [obj+0xac]  = a3 (16 bits)          ; <<< por onde o port entra
         n = driver->vt[0x24]()->vt[0x4c](); if (0x8b576e(params) > n) erro -612
         if (0x8b5782(params,0) == 0)         erro -611
         [obj+0x1c] = 6                       ; <<< ESTADO 6 = "conectando"
         [obj+0x20] = 1; e segue o preenchimento (0x8ecaa6…0x8eccf2)
```

`0x8b5714(params)` = `lea 0x8d(%ecx),%eax` → **o endereço do servidor é o `char[0x80]` em
`params+0x8d`**; o setter do próprio jogo é `0x8b571b(params, str)` → `0x8b1105(params+0x8d,
0x80, str)`; os contadores de jogador que estouram o limite são `params+0x2e8`/`+0x2ec`
(setter `0x8b5799(params, idx, val)`).

Correções ao que o R74 supôs:
* existem **escritas estáticas de `+0x1e8`** na faixa da classe (`0x8ba1a8`, `0x8ba2ec`,
  `0x8ba36a`, `0x8ba3eb`, `0x8ba469`) — o R74 varreu por `mov [reg+0x1e8]` e não as viu
  porque a varredura olhava só `.text` na faixa `0x8b7xxx-0x8baxxx` com outro padrão;
* o estado que `0x8b988c` compara (`[eax+0x14]`, com `eax = objeto+8`) é **`obj+0x1c`**, e a
  primeira checagem (`[eax+0x208]`) é **`obj+0x210`** — o mesmo campo que os ramos de erro
  põem em 5.

## 3. O knob `NETCONN` (OFF por padrão) e o que ele mediu

`win32_ext.c`, dentro de `net_bootstrap()` (o disparo é o mesmo `NETINIT`, no primeiro
`0x82bfa5`). Tudo por `net_guest_call` (chamada síncrona no contexto da thread guest, com a
pilha do guest e endereço de retorno sentinela) — nada de escrever ponteiro na mão:

| valor | o que faz |
|---|---|
| `1` | `0x8ba16d(gm, 0)` — o criador do jogo, com os params que o GM já tem |
| `2` | + endereço: `0x8b571b(gm+0xc, "127.0.0.1")` (setter do jogo) e `0x8b5799(gm+0xc, 0/1, 1/0)`; depois `0x8ba16d(gm, port)` |
| `3`/`4` | `0x8b9ae9` chamado direto com um objeto de params construído pelo jogo (`0x8b7ea9` ctor + `0x8b571b`/`0x8b5799`/`0x8b56f3`), port em `a3`/`a4` |
| `5` | mede se o ramo de cliente depende só do byte em `0x8d` (endereço do ponteiro nulo) |

Endereço/porta vêm de `NETCONN_ADDR` (default `127.0.0.1`) e `NETCONN_PORT` (default `18567`).

### Medido — `NETINIT=3 NETCONN=1` (`/tmp/R74_nc1_client.log`)

```
[netconn] antes: gm=0x10bb4ce0 vt=0x00e8c6d0 [gm+0x1e8]=0 [gm+0x1ec]=0 | sockets=0 binds=0
[netconn] 0x8ba16d(gm=0x10bb4ce0, arg=0) -> 0x10bb5a38
[netconn] depois: [gm+0x1ec]=0x10bb5a30 (objeto) [gm+0x1e8]=0x10bb5a38 (=objeto+8)
          vt(objeto)=0x00e92838 vt(sub)=0x00e92768 estado(sub+0x14)=0 [sub+0x208]=5
[netconn] HLE: sockets=0 binds=0 sendto=0 recvfrom=0
```

**O slot deixou de ser nulo, pelo código do jogo.** Mas `[sub+0x208] = 5` = ramo host.

### Medido — `NETINIT=3 NETCONN=2` (`/tmp/R74_nc6_client.log`)

```
[netconn] params+0x2e8=1 +0x2ec=0 (soma=1)
[netconn] params+0x8d = "127.0.0.1" | port(arg)=18567 (0x4887)
[netconn] 0x8b5714(0x10bb4cec) = 0x10bb4d79 (esperado 0x10bb4d79) | bytes: 31 32 37 2e 30 2e 30 2e 31 …
[netconn] byte em 0xd2b3d1 (o comparador) = 0x00
[netconn] 0x8ba16d(gm=0x10bb4ce0, arg=18567) -> 0x10bb5a58
[netconn] objeto: +0x1c(estado)=0 +0x20=1 +0x214=0xfffffd99 +0xac=0x00010000
[netconn] POS-CALL: params+0x8d="127.0.0.1" … params+0x2e8=1/0 | obj+0x560: +0x2e8=0/0
[netconn] copia params em obj+0x560: +0x8d=""
[netconn] 0x8b988c(gm) = 0x00000000  (o gate do send)
[netconn] HLE: sockets=0 binds=0 sendto=0 recvfrom=0
```

Leitura: o **setter do jogo funciona** (o endereço fica em `params+0x8d` e o getter do jogo
devolve exatamente esse ponteiro), mas o init **copiou um params ZERADO** para `obj+0x560`
(`+0x2e8 = 0/0` na cópia, `1/0` na origem; `+0x8d = ""`). Ou seja: **o ponteiro de params que
chega em `0x8ec8ce` não é `&gm+0xc`** — a cadeia liftada perde esse argumento. Com o params
vazio, o comparador casa com `""` e o init morre no ramo host com `0xfffffd99`.

### Medido — `NETCONN=3` (chamada direta de `0x8b9ae9` com params explícito)

```
[netconn] params novo 0x10bb5a50: +0x8d="127.0.0.1" +0x2e8=1/0
[netconn] 0x8b9ae9(gm, params, 0, 0, 0) -> objeto 0x05fee250     <<< endereço de PILHA
[netconn] objeto(N) vt=0x00e8de84 +0x1c=9330859 +0x210=1 …      <<< lixo
```
A chamada direta devolve um ponteiro de pilha e o objeto não é o `0xa08` esperado: essa
entrada **não é estável** por `net_guest_call` (a cadeia interna mexe em `esp`), então o
caminho reprodutível hoje é o `NETCONN=2` (via `0x8ba16d`).

### Medido — `NETCONN=5` (o teste do byte em `0x8d`)

```
[netconn] 0x8d comprometido=0; antes=0x00
[netconn] agora em 0x8d: ""            ; endereço 0x8d NÃO está mapeado no guest
[netconn] 0x8ba16d(gm=…) -> 0xfffffd96 ; e [gm+0x1ec] já estava sujo da chamada anterior
```
Hipótese descartada por medição: **não** dá para provar o ramo de cliente escrevendo em `0x8d`
(a página 0 não está comprometida) e a segunda chamada no mesmo processo esbarra em
`[gm+0x1ec] != 0` (erro `-618`).

## 4. O que continua faltando (e onde exatamente)

1. **O argumento `params` não chega em `0x8ec8ce`** quando a cadeia é chamada por
   `0x8ba16d` (medido: a cópia está zerada enquanto a origem tem endereço/contadores).
   Próximo passo com endereço: hook no **início de `0x8b9ae9`** imprimindo `MR32(ebp+8)`,
   `MR32(ebp+0xc)`, e no **início de `0x8ec8ce`** imprimindo `MR32(ebp+0xc)` — em 2 linhas de
   log se vê se quem perde o valor é a chamada de `0x8ba16d` ou a de `0x8b9ae9`.
2. **O socket** só nasce no ramo de cliente (`0x8ec92d` → `[obj+0x1c] = 6`); com o ramo host
   nada é aberto — `sockets=0` em todas as rodadas (contador novo do HLE, §6).
3. `0x8b9ae9` chamado por `net_guest_call` **não é estável** (`ret $0x10` + cadeia interna);
   se for para chamar direto, é preciso empilhar como o jogo empilha e conferir `esp` na volta.

## 5. Baseline (knobs OFF, binário final `2d39b5ff…`)

`BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero'`:

| log | exit | `host fault` | `[missing]` | `SettingsManager.` | `vsprintf_s` | `[nc]`/`[ncwait]` | `[forcejoin]` |
|---|---|---|---|---|---|---|---|
| `R75_base1.log` | 0 | 32 | 0 | 35 | 367 | 0 / 0 | 0 |

Idêntico ao R72/R73/R74. `nice -n 19` em toda rodada; `pkill -9 -x exe` antes/depois;
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` (intacto).

## 6. Instrumentos deste card

| arquivo | o que faz |
|---|---|
| `win32_ext.c` — knob `NETCONN=1..5` | materializa a conexão primária pelo código do jogo e imprime `[gm+0x1e8]`, `[gm+0x1ec]`, vt, estado, `[obj+0x210]`, a cópia de params em `obj+0x560`, o gate `0x8b988c(gm)` e os contadores de socket |
| `bfh_winsock.c` — `g_ws_socket_n` / `g_ws_bind_n` / `g_ws_sendto_n` / `g_ws_recvfrom_n` | contadores exatos do lado do HLE (o log só mostra as 8 primeiras chamadas) |
| `R74_probe.py` | rodada completa (tcpdump + servidor + cliente + snapshots da memória guest) |

Armadilhas medidas neste card:

* `0x8b988c` lê `[eax+0x208]` com `eax = [gm+0x1e8] = objeto+8` → o campo é **`obj+0x210`**;
  e o estado é **`obj+0x1c`**. Confundir com `+0x208`/`+0x14` do objeto cru dá diagnóstico errado.
* O comparador do ramo host é `MR8(params+0x8d) == MR8(0xd2b3d1)`, e `0xd2b3d1` é a **string
  vazia** — "endereço vazio ⇒ jogo local/host", não um erro de configuração.
* Chamar `0x8b9ae9` (ou `0x8ec8ce`) por `net_guest_call` **com args próprios** devolve ponteiro
  inválido — a cadeia interna não preserva a pilha do chamador sintético.
* `0x8ba16d` é idempotente por `[gm+0x1ec]`: uma segunda chamada devolve `-618` (`0xfffffd96`),
  então cada rodada tem de ser um processo novo.

## 7. O que continua aberto

1. Fazer o `params` chegar em `0x8ec8ce` (o hook de `ebp+8/ebp+0xc` acima) — é o único
   obstáculo medido entre "conexão criada" e "ramo de cliente".
2. Com o ramo de cliente (`[obj+0x1c] = 6`), medir `sockets` do HLE e o pcap do
   78 B — é onde o critério de pronto é decidido.
3. Se o lift for o culpado pelo params perdido, a alternativa é chamar `0x8ec8ce` com o objeto
   já alocado por `0x8cbd8e(0xa08)` + `0x8ee84b` (ctor) e fazer os dois stores que `0x8ba16d`
   faz (`[gm+0x1ec] = obj`, `[gm+0x1e8] = obj+8`) — documentado aqui como plano B.
