# R77 — a entrada de join do jogo roda, o op do ServiceHub é ACEITO e enfileirado, e o post inline faz o netcode montar o datagrama GAME

Card `t_2614471c`. Binário de trabalho **`/tmp/bfh-crt` md5 `29dc0144d06ad312a02a2ae04bb6a2f4`**
(= R76 `bb7d2f8c…` + os instrumentos deste card). Backup do anterior: `/tmp/bfh-crt.r77pre`
(md5 `bb7d2f8c7a4907d4433ed17e55d2c2c8`). `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` **intacto** (poc/game e poc/game-full). Build idempotente
(2ª execução = mesmo md5, 0 `objcopy`).

> **Resultado em uma linha:** `NETCONN=8` exercita a **entrada de join do próprio jogo**
> (`0x8ba30f`) e a cadeia inteira roda medida com hooks: `0x8ba30f → 0x8b9f6c → 0x8b9a88 →
> 0x8e9f2f`, criando **e começando** a conexão (`[gm+0x1e8]=obj+8`, estado **1**, params
> copiados). O `0x8e9f2f` **posta** o op no ServiceHub e o hub **aceita** (retorno = iterador
> da fila `0x10bb4601`), mas **não drena**: não existe worker (só 2 threads no run, os do
> resolvedor LAN) e o "pump" é o tick do frame (`[hub+0xe0]->vt[2]` = `0x8f9826`), que o laço
> de mensagens não chama. Medido o porquê do enfileiramento: o post compara `[params+0x28]`
> (dono = **3**) com o id da thread atual (`[[runner+0x33c0]+4]` = **0**). Forçando o
> alinhamento (`NETPOSTFIX=2`) o post executa **inline** e o netcode do jogo **monta e loga o
> datagrama de join** `->N EGAM 0x40000000 {PORT=18567, R-INT-PORT=18567, R-INT-IP=192.168.0.1,
> PTYPE=P, TYPE=G, TID=1}` — mas ainda **sem `send()` do guest** (pcap vazio).

---

## 1. `NETCONN=8` — a entrada de join do próprio jogo (knob novo, OFF por padrão)

`NETCONN=8` faz o que o card pediu: **não** chama `0x8ba16d` (que só cria e ainda por cima
poria `[gm+0x1e8] != 0`, fazendo o guard `cmp [gm+0x1e8],0 / jne` de todas as quatro entradas
abortar) e chama **uma** das quatro entradas públicas do GameManager, com o `params` já
preparado (`+0x8d="127.0.0.1"`, `+0x88=porta`, `+0x2f0=1`, `+0x2e8=1`). Args configuráveis:
`NETCONN_ENTRY` (default `0x8ba30f`), `NETCONN_A1/A2/A3`.

Desmonte/lift que fixou a escolha dos args: as quatro entradas têm a mesma forma —
`if ([gm+0x1e8]) return; if (0x8b9a15(a4)) return;` → `0x8b7ce3(gm,&l1,&l2)` (lista de
endereços locais do driver) → criador interno com `(a1,a2,l1,l2,0,&gm+0xc,a4)`. A entrada
`0x8ba30f` (3 args, `ret 0xc`) é a mais barata; **`0x8b835f(gm, 0, a4)` devolve `true` sempre
que o 1º arg é 0** (o `0x8ba30f` empilha `0` fixo), então `a4` não bloqueia. Com
`a1=a2=a4=0` a cadeia inteira roda.

Medido (`/tmp/R77_join_n8.log`, rodada `NETINIT=3 NETCONN=8 NETCHAIN=1`):

```
[netconn] params+0x88(port)=0x00004887 +0x2f0=1 ; params+0x8d = "127.0.0.1"
[join] entrada=0x008ba30f gm=0x10bb4ce0 a1=0 a2=0 a3=0 | ANTES [gm+0x1e8]=0 [gm+0x1ec]=0
[join] 0x8b9f6c criador(0x8ba30f) ENTRADA ... ret=0x008ba35f | hub+0xc0=0x10bb4fc0
[join] 0x8b9a88 createAndStart ENTRADA gm=0x10bb4ce0 a0=0x05feeac8 a1=0 a2=0 a3=0x10bb4cec ret=0x008ba003
[join] 0x8e9f2f START ENTRADA this=0x10bb5a58 gm=0x10bb4ce0 a1(name)=0x05feeac8 a2=0 a3=0 a4(params)=0x10bb4cec
[join] 0x8f9094 POST(runner vt[2]) ENTRADA runner=0x10bb12c0 a1=0x05feeac8 a2(descr)=0x05fee830 a4=0x2710
[join] 0x8f9094 POST SAIDA eax=0x10bb4601                  <<< o hub ACEITA (iterador da fila)
[join] 0x8e9f2f START SAIDA eax=0x10bb4601 estado(obj+0x1c)=1 +0xc=gm +0x10=params
[join] 0x008ba30f -> eax=0x05feeb34 | [gm+0x1e8]=0x10bb5a58 [gm+0x21c]=0x10bb4f18 | send=0
[netconn] objeto: +0x1c(estado)=1 ... vt(objeto)=0x00e92838 vt(sub)=0x00e92768
```

Pontos medidos:

* **A entrada de join do jogo cria E começa**: `0x8b9a88` = `new(0xa08)` + ctor `0x8ee84b`
  + `0x8e9f2f`; o objeto sai com `vt 0xe92838`, `estado(+0x1c) = 1`, `[gm+0x1e8] = obj+8`,
  inserido em `[gm+0x21c]`.
* **A conexão deixou o estado 6 do R76**: aqui não há `0x8ec8ce` (init) nenhum — quem cria
  usa o *start* direto, e o estado é 1. O `obj+0x560` (cópia do params) fica **vazio**, como
  esperado: a cópia é feita pelo init (`0x8ec8ce`), que só `0x8ba16d` chama.
* **`params` chega certo**: `a4 = &gm+0xc` em `0x8b9a88` → `[obj+0x10]`.
* O único socket do run continua sendo o do **resolvedor LAN** (`socket → connect
  192.168.1.1:79`, dentro de `0x8ad0xx`), disparado por `0x8b7ce3`
  (`0x8e30f1` → lista de endereços). Não é o socket da conexão.

## 2. O op assíncrono do ServiceHub: aceito, enfileirado, e **não drenado**

Cadeia do post (lift + desmonte, tudo medido):

```
0x8e9f2f: estado[this+0x14]=1
          hub = [0x11fcce0]; A16 = [hub+0xac] (0x8b717c(hub), vt 0xe8bfd8)
          A16->vt[0] (0x8b68a0) = thunk: ecx+=4 -> [ecx]->vt[3] -> devolve [hub+0xe4] = runner
          runner->vt[2] = 0x8f9094 (o "post"): recebe (a1 = stream de params,
                                                a2 = functor)
          o functor é montado por 0x8e900a(&functor, connObj, cb=0x8e9461, 0, 0, 10000)
          (vt 0x8e6efc) e o runner decide executar agora ou enfileirar
```

`0x8f9094` decide **executar agora ou enfileirar**:

```
if (0x8bb55b(a1))            -> fila + status -0x67   ; 0x8bb55b(x) = ([x+0x20] != 0)
if ([a1+0x28] != curThread)  -> fila + status -0x69   ; curThread = [[runner+0x33c0]+4]
else                         -> executa inline (0x8f9104..: roda o functor)
```

Medido com `NETPOSTFIX=1` (`/tmp/R76_join_d_client.log`):

```
[postfix] a1=0x05feeac8 +0x20=0x00000000 +0x28=0x00000003
          | threadMgr=0x10bb4990 vt[1]=0x0090eaa9 atual=0x00000000
```

`0x90eaa9` é `mov eax,[ecx+4]; ret` (não está no fntab — chamada via `net_guest_call` falha,
por isso a medida é feita lendo `[threadMgr+4]` direto). Ou seja: **o objeto de params
pertence à "thread" 3 e a thread que está postando é a 0** → o hub **enfileira**. O retorno
`0x10bb4601` é o iterador do `insert` em `[runner+0x33d4]`, não um handle de job.

### Por que a fila não é drenada — medido, não inferido

* **Não existe worker thread.** No run inteiro só há 2 `[thread] start`
  (`0x8ab85a`/`0x8ac090`, o resolvedor LAN). O exe tem exatamente **5** call-sites de
  `CreateThread` (`0x82c485`, `0x867c79`, `0x8aba1c`, `0x8ac32b`, `0x8ad0d2`) e **1** de
  `_beginthreadex` (`0x865be6`) — **nenhum** pertence ao subsistema de jobs.
* **O "pump" é o tick do frame.** `[hub+0xe0]` (vt `0xe95238`, criado em `0x8c8c54` via
  `0x8f99c3(0x1fa0)`/ctor `0x8f9717`) é um **I/O completion port** (`[+8]` = handle/stack
  pool, `vt[2]` = `0x8f9826` que faz `0x9fbcb5(handle,&ov,&key,&bytes)` = GetQueuedCompletion
  Status e despacha os callbacks), e `[hub+0xe4]` (vt `0xe94fe8`, ctor `0x8f8cfb`, 0x36d0 B,
  32 slots de 0x2c) é o runner. Nenhum dos dois é criado/acionado por thread própria: o jogo
  chama o pump **por frame**, e neste runtime o laço de mensagens não roda frame.
* **Chamar o pump na mão não executa o job** (`NETPUMP=6`, `/tmp/R77_join_pump.log`):
  `[pump] #0..#5 0x8f9826(port=0x10bacf60) -> 0 | estado=1 | send=0` — o job do netcode está
  na lista pendente de `[runner+0x33d4]`, não no port; o pump não a toca.

### Forçando o post inline: o netcode do jogo monta o datagrama de join

`NETPOSTFIX=2` alinha `[a1+0x20]=0` e `[a1+0x28]=curThread` **só** quando o retorno é o post
do netcode (`0x8e9a55`). Com isso o `0x8f9094` toma o caminho inline e executa o functor
(`/tmp/R77_join_postfix.log`):

```
[postfix] forcado: +0x20=0x00000000 +0x28=0x00000000
[printf] ... ->N EGAM 0x40000000 {PORT=18567, R-INT-PORT=18567, R-INT-IP=192.168.0.1,
                                  PTYPE=P, TYPE=G, TID=1}
[join] 0x8f9094 POST SAIDA eax=0x00000000        <<< inline: sem fila
```

É o **log do próprio netcode** com os campos que nós montamos (`PORT=18567` veio de
`params+0x88`, `R-INT-IP=192.168.0.1` da lista de adaptadores do driver) — ou seja, o op
executado produz o datagrama de join (`0x40000000 {TYPE=G...}`, o GAME/connect). O callback
`0x8e9461` continua **não** rodando (0 ocorrências) e `send=0`: o functor executado é o lado
de *envio* da mensagem; o callback é o lado de *resultado*, que o port continua sem entregar.

## 3. Critério de pronto: **não** fechado

* Sem `send()`/`sendto()` do guest: `[net] HLE: sockets=1 binds=0 sendto=0 recvfrom=0 send=0
  recv=0`; pcap de `udp port 18567` **vazio**; `R73_server.py` com `probes=0`.
* `0x8b988c(gm) = 0` (gate do send) — exige `estado == 5` ou `isConnected` (7|8); o estado é 1.
* O estado não sai de 1 porque só o callback `0x8e9461` (1→2→3→7 via `0x8ecf0c`, que grava 7)
  o move, e ele depende do resultado do op no port.

O que falta, com endereço:

1. **Dar dono/frame ao ServiceHub**: o post inline funciona quando `[params+0x28]` casa com
   `[[runner+0x33c0]+4]`. No jogo, quem mantém esse id é a thread do "ServiceHub" (id 3). Ou se
   cria/aciona essa thread, ou se chama o pump `[hub+0xe0]->vt[2]` a cada frame (o tick do
   engine) — e o resultado do op chega ao callback `0x8e9461`.
2. **Dar socket ao transplante do driver**: `EABackend::init` (`0x4b4e46`) devolve **2049
   (0x801)** já no R76/R77; o transporte/canal existem (`[0x11fcce0]`, `[0x11fc824]`) mas o
   backend não abre o socket de envio — daí `send=0` mesmo com o datagrama montado. É o
   caminho para o `send` de 78 B do critério.
3. O teardown do run com knobs de rede ligados sai com `host fault` **43** vs 33 do baseline
   (10 a mais, nas rotas de erro do netcode); com knobs OFF o baseline fica igual ao binário
   anterior nas mesmas condições (`/tmp/R77_base.log`: 33 faults, 0 `[missing]`, 0 `[nc]`,
   0 `[join]/[pump]/[postfix]`).

## 4. Instrumentos deste card (todos OFF por padrão)

| onde | o que faz |
|---|---|
| `win32_ext.c` — `NETCONN=8` | chama a entrada de join (`NETCONN_ENTRY`, default `0x8ba30f`) com args `NETCONN_A1/A2/A3`; loga `[join]` antes/depois, objeto, estado e o par port/runner |
| `win32_ext.c` — wrappers `NETCHAIN=1` de `0x8b9a88`, `0x8b9f6c`, `0x8e9f2f`, `0x8f9094`, `0x8e9461` | argumentos na entrada e estado/saída na saída; o corpo liftado é renomeado para `*_lifted` |
| `win32_ext.c` — `NETPUMP=<n>` | chama `[hub+0xe0]->vt[2]` (o pump do IOCP) N vezes e loga estado/send/recv |
| `win32_ext.c` — `NETPOSTFIX=1\|2` | mede `[params+0x20/+0x28]` vs `[[runner+0x33c0]+4]`; `2` força o caminho inline só no post do netcode (`ret 0x8e9a55`) |
| `build_f3d.sh` | renomeia `sub_008b9a88/008b9f6c/008e9f2f/008e9461/008f9094` → `*_lifted` (shards 0004/0015/0031/0008/0061), idempotente |

## 5. Rodadas

| log | env | resultado |
|---|---|---|
| `/tmp/R77_join_n8.log` | `NETINIT=3 NETCONN=8 NETCHAIN=1` | cadeia de join completa, estado 1, POST aceito (`0x10bb4601`), send=0 |
| `/tmp/R77_join_pump.log` | + `NETPUMP=6` | pump roda 6×, estado fica 1, send=0 |
| `/tmp/R77_join_postfix.log` | + `NETPOSTFIX=2` | post **inline**, netcode loga `0x40000000 {PORT=18567,R-INT-IP=192.168.0.1,...}`, send=0 |
| `/tmp/R77_base.log` | knobs OFF (com `+dedicated 1`) | igual ao binário anterior nas mesmas condições: 33 `host fault`, 0 `[missing]`, 0 `[nc]`, exit 0 |

## 6. Armadilhas novas / confirmações

* **`NETINIT=3` só age se o transporte ainda for nulo**: com `+dedicated 1` o próprio jogo
  inicializa o net (`EABackend::init`) e o `net_bootstrap` **não roda** — nenhum `[netinit]`
  aparece e `NETCONN` não faz nada. As rodadas de rede têm de ser **sem** `+dedicated 1`
  (cmdline padrão do `R76_probe.py`), como no R76.
* **`0x8ba16d` + entrada de join no mesmo processo é inválido**: `0x8ba16d` grava
  `[gm+0x1e8]` e as quatro entradas fazem `jne` de saída. `NETCONN=8` não chama `0x8ba16d`.
* **O nome/params do join é um *stream* de key-values**, não uma string: `0x8b9f6c` monta um
  objeto de 0x240 B (`0x8bb174`) e `A16->vt[0x50] = 0x8b6e4c` grava `USER`, `R-USER`,
  `R-INT-PORT`, `R-INT-IP`… (`0x8bc061(buf, chave, valor)`); o `[obj+0xc]` que o R76 chamava
  de "nome" é o `gm` — o stream vai em `[obj+0x10]`.
* **`0x8ba30f` não escreve `[gm+0x1ec]`** (só `[gm+0x1e8] = obj+8`); o ponteiro cru tem de ser
  reconstruído como `[gm+0x1e8] - 8` (`NETCONN=8` faz isso no log).
* `0x90eaa9` (`mov eax,[ecx+4]; ret`) **não está no fntab**: ler `[threadMgr+4]` direto.
