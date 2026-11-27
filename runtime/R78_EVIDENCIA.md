# R78 — o op do ServiceHub NÃO tem implementação (vtable base 0xe8abc4) e o 0x801 do EABackend é S_OK; o socket do cliente não nasce no exe

Card `t_fd9afc1b`. Binário de trabalho **`/tmp/bfh-crt` md5 `a8923a3d592a159c324ae791b03da95d`**
(= R77 `29dc0144…` + `NETOPS` + o fix de recursão do `GTRACE` + o log dos slots de erro do
`EABackend::init`; todos OFF por padrão). `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` **intacto**. Baseline com todos os knobs OFF igual ao R74/R77
(`/tmp/R78_base.log`: exit 0, **32** `host fault`, 0 `[missing]`, 35 `SettingsManager.`, 367
`vsprintf_s`, 0 `[nc]`).

> **Resultado em uma linha:** os dois bloqueios do card foram **respondidos por medição**, e o
> critério (78 B no pcap + `RECVPUMP>0`) **não fecha** por um motivo novo, com endereço:
> `[0x11fc828]->vt[9]` — o "executor do op" que o runner chama em `0x8f917e` — é **`0x8b10ad` =
> `xor eax,eax; ret 8`**, o *stub da classe base* da interface `Net` (vtable `0xe8abc4`, todos os
> 14 slots são `ret`/`xor al,al`). Ele devolve **0 = "pendente"** sem fazer I/O nenhum, então
> **nenhuma completion chega ao port**, `0x8e9461` (callback 1→2→3) e `0x8ecf0c` (grava 7) rodam
> **zero vezes** e o estado fica 1 — com tick, sem tick, inline ou enfileirado. E o `2049 (0x801)`
> do `EABackend::init` **não é erro**: é o epílogo de sucesso (bit 1 no low byte + o valor de
> `this+0x98` nos bytes altos); os dois slots de erro (`+0x10`,`+0x14`) ficam **0/0**.

---

## 1. Instrumento novo — `NETOPS=1` (OFF por padrão) e o fix do `GTRACE`

`NETOPS=1` (dentro do bloco `NETCONN`, `win32_ext.c`) lê o singleton `[0x1135c08]`, a vtable dele
e os campos do objeto. Rodada `/tmp/R76_ops1_client.log`:

```
[netops] singleton 0x1135c08 = 0x011fc828          <<< o bloco global do Net (0x11fc820..)
[netops] vt = 0x00e8abc4 executor(vt[9]/+0x24) = 0x008b10ad
[netops]   vt[00] = 0x008b10bc   << dtor
[netops]   vt[01] = 0x008b1097   << xor al,al; ret 0xc   (bool falso)
[netops]   vt[02] = 0x008b109c   << ret 4
...
[netops]   vt[09] = 0x008b10ad   <<< o op  = xor eax,eax; ret 8
[netops]   vt[10] = 0x008b10b2   << xor eax,eax; ret
[netops]   vt[13] = 0x008b10bb   << ret
[netops]   +008 = 0x1004b900     << Backend (o mesmo [0x11fc830])
[netops]   +00c = 0x10b85920     << driver  (o mesmo [0x11fc834])
```

Os corpos dos 14 slots foram desmontados: `0x8b1097`…`0x8b10bb` são todos `ret N` / `xor eax,eax`
— é a **implementação base (no-op)** da interface `Net`; `0x8b1087`/`0x8b1090` são os ctors que
instalam `0xe8abc4` e `0x8b10bc` o dtor. O único escritor de `[0x1135c08]` em todo o `.text` é o
próprio setter `0x8b1dca` dentro de `0x8b1d97`, e **todos os 15 call-sites** de `0x8b1d97` passam
**0** (getter) — medido byte a byte (o argumento é sempre `6a 00`/registrador zerado). O valor
inicial vem do inicializador estático `0xd18be4` (`mov dword [0x11fc828],0xe8abc4`) e o bloco
`0x11fc820..0x11fc834` é o *mesmo* bloco global do Net (flags, `+0x10`=Backend, `+0x14`=driver).

**Fix de instrumentação (necessário, e um bug de verdade):** `GTRACE` chamava
`guest_fn_at_addr()`, que devolve o *patch* quando o endereço **não está no fntab** — e as funções
minúsculas alcançadas só por vtable (0x8b10ad, 0x8b45fa, …) não estão. Resultado medido:
`GTRACE=0x8b10ad` entrou em **recursão** (30 853 linhas, o mesmo `esp`) e o call foi engolido.
`dispatch.c` ganhou `guest_fn_raw()` (corpo liftado/módulo **sem** patch) e `gtrace.c` usa o
**interpretador** (`run_generated`) como corpo quando não há lift — que é exatamente como o
dispatcher já executa esses endereços (`GENEXEC=1`). Com o fix, `0x8b10ad` é traçado **1 vez** e
devolve `eax=0` (§2).

## 2. Item 1 — tick/dono do ServiceHub: as duas rotas medidas

Cadeia (desmonte de `0x8f9094` = runner `vt[2]`, caminho inline `0x8f9104`):

```
0x8f9159  call 0x8b1d97(0)        ; singleton do Net
0x8f915e  esi = [eax]             ;   vt
0x8f9167  ecx = [runner+0x28]     ; o objeto X (porta/handlers)
0x8f9176  call *0x14(X)           ; X->vt[5](hub, job) = o "port" do op
0x8f9173  esi += 0x24             ; slot 9 = o EXECUTOR do op
0x8f917e  call *(%esi)            ; Net->vt[9](job, port)
0x8f9180  [job+0x58] = eax        ; 0 = pendente -> loga "->N" (0x8f918a) e enfileira -111
```

Medições (`NETINIT=3 NETCONN=8 NETPOSTFIX=2`, `GTRACE` nos pontos):

| rota | o que roda | resultado medido |
|---|---|---|
| **(b) inline** (`NETPOSTFIX=2`, `[params+0x28]` casado) | o functor executa, o netcode monta/loga o datagrama, o op é submetido | `0x8b10ad` **1×**, `eax=0` → job volta para `[runner+0x33d4]` com **-111** (`0xffffff91`) |
| **(a) pump** (`NETPUMP=6`) | `[hub+0xe0]->vt[2]` = `0x8f9826` roda 6× | `-> 0x00000000` nas 6, `estado=1`, `send=0 recv=0 sockets=1` — o job está na **lista** `[runner+0x33d4]`, não no port |
| completion | `0x8e9461` (callback 1→2→3) e `0x8ecf0c` (grava 7) | **0 chamadas** em todas as rodadas (`GTRACE` e `NETCHAIN`) |

Ou seja: **a rota (b) é a que executa o functor** (o R77 já havia mostrado isso com o log
`->N EGAM 0x40000000 {PORT=18567, R-INT-PORT=18567, R-INT-IP=192.168.0.1, PTYPE=P, TYPE=G,
TID=1}`), e a rota (a) é **irrelevante**: o op devolve 0 sem emitir I/O, então não existe
completion a entregar. `[params+0x28]` = 3 vs `[[runner+0x33c0]+4]` = 0 é real
(`[postfix] +0x28=0x00000003 … atual=0x00000000`), mas **não é o bloqueio do estado**: mesmo
forçando o casamento o estado fica **1**.

O estado só sai de 1 por `0x8ecf0c` (grava 7), chamado **apenas** de `0x90a350`, que só roda no
caminho do callback `0x8e9461` — que depende do resultado do op no port. **Círculo fechado no
stub.**

## 3. Item 2 — o `2049 (0x801)`: não é erro, é o epílogo de sucesso

Desmonte de `sub_004b4e47` (`EABackend::init`):

```
0x4b50ce  (ramo 1 de falha) eax = 0xfa0 ; [this+0x10] = eax ; [this+0x14] = eax ; ret 0
0x4b544b  (ramo 2 de falha) eax = 0xfa1 ; [this+0x10] = eax ; [this+0x14] = eax ; ret 0
0x4b5710  (sucesso, depois de 0x8b0f9c) [this+0x98] = tick+delta ; [this+0x168] |= 1 ; goto 0x4b5458
0x4b5458  eax = (eax & 0xffffff00) | (bl & 0xff)      ; <- o low byte e' o FLAG, o resto e' o +0x98
```

Medido com o log novo (`/tmp/R76_tr2_client.log`):

```
[netinit] EABackend::init 0x4b4e46 this=0x1004b6d0 -> 2049 (0x00000801)
          | erro(+0x10)=0x00000000 erro(+0x14)=0x00000000 (+0x98=0x00000802 +0x168=0x00000001)
          -> S_OK (sem erro)
```

`0x801 = (0x802 & 0xffffff00) | 1`: é o **sucesso** com o valor de `+0x98` nos bytes altos. Os dois
slots de erro ficam **0/0** (os ramos de falha gravam `0xfa0`/`0xfa1` nos *dois*). Conclusão: o
`init` do backend **está OK**; ele **não** é o motivo de não haver socket.

### Onde o exe criaria socket — mapa completo (estático + medido)

| coisa | endereços | alcançável neste boot? |
|---|---|---|
| `socket()` | **só 2**: `0x831817` (em `0x8317d8` = `NetSocket::open`, com `bind` em `0x831836`) e `0x831894` (em `0x83186d`) | a única `socket()` da rodada é a do **resolvedor LAN** (via o wrapper `0x8af214`, log `socket(af=2,type=2,proto=0) -> fd 9`, `connect 192.168.1.1:79`) |
| `sendto()` | **só 2**: `0x8316c1` e `0x831671`, ambos métodos do `NetSocket` (`sendto([esi+0x14], buf, len, 0, &sa, 16)`) | **0 chamadas** |
| `send()` | **0 call-sites no exe inteiro** (import ordinal #19 existe mas nunca é chamado) | — |
| `NetSocket` (ctor `0x831423`, open `0x8317d8`) | instanciado **só dentro do próprio módulo** (`0x8358a9`/`0x835916`/`0x8359a3`) e pela factory `0x835982` (vtable `0xe6e8d0` slot 6) | **0 chamadas** a `0x831423`, `0x8317d8`, `0x835982`, `0x8316c1`, `0x831671` |
| driver `0x8b473f` / canal `0x8b2208` / transporte `0x8c9eba` | existem (R74) | o canal é um **dispatcher de mensagens** (`0x8cbf9f` registra 12 handlers, tamanhos 0x10/0x14/0x4c0/0x4bc/0x4cc/0x20/0x64); **não** abre socket |

O `driver` é um objeto de **configuração** (sub-objetos `+4`, `+0x88`, `+0x1a4`, `+0x1d8`, `+0x1ec`,
`+0x1f8`, todos getters/`ret`), e os dois "wrappers de connect/open do driver" (`0x8b481a`,
`0x8b485e`) **não têm chamador nenhum** (nem direto nem em vtable). O caminho que deveria criar o
socket do cliente é a factory `0x835982` — e nada no exe a chama fora do próprio módulo do
`NetSocket`.

## 4. Critério: **não** fechado — e o motivo novo, com endereço

* `[net] HLE: sockets=1 binds=0 sendto=0 recvfrom=0 send=0 recv=0`; pcap de `udp port 18567`
  **vazio** nas três rodadas (arquivo de **24 B = só o header** do pcap) e **0 linhas `RX #`** no
  log do `R73_server.py`. (Cuidado: o `probes=0` que os cards anteriores citaram é o `argv` do
  servidor — o número de datagramas *injetados* por ele —, não o que ele recebeu; o indicador de
  recepção é `RX #`/o tamanho do pcap.)
* `0x8b988c(gm) = 0` (o gate do send) — chamado **4×** na rodada (`3×` de `0x7877dd`, o
  `NetClient::send` do adapter, e `1×` de `0x66ef87`), sempre 0.
* `0x8e9f18` (o send da conexão, `vt[9]` do objeto `+8`, que faz `+0x1a4` → lista de canais):
  **0 chamadas**. `0x8e9461` e `0x8ecf0c`: **0 chamadas**. Estado: **1**.

**Bloqueio novo (o que o card anterior não tinha):** a interface `Net` deste exe **não tem
implementação** — só a classe base no-op (`[0x11fc828]->vt = 0xe8abc4`, instância estática única,
nenhum escritor de `[0x1135c08]` com objeto derivado). O netcode do jogo monta o datagrama como
**stream de key-values** (`0x8f8861` faz o dump `->N EGAM 0x40000000 {PORT=…, R-INT-IP=…}`) e
delega a serialização **e** o I/O ao op — que é o stub. Sem corpo liftado esses endereços são
executados pelo interpretador, e o resultado é o mesmo do exe real: **0**.

Consequência para o projeto (recomp): o que falta **não é código do jogo** — é a **camada de
plataforma** que o próprio jogo espera encontrar pronta (`Net`/`INetServices`, `vt[9]`). O caminho
correto é HLE: o runtime fornece um objeto cuja `vt[9]` serialize o stream do job e emita o
datagrama pelo socket do `NetSocket` **atrás do dispatcher**, do mesmo jeito que o `NCSEND` já faz
no nível do adapter — mas agora no nível da interface que o runner chama, com o `sendto` vindo do
módulo do guest (`0x8316c1`), e a completion postada no port (`[hub+0xe0]`) para o `0x8e9461`
rodar. Isso fecharia 1→2→3→7 e liberaria o `0x8b988c`/`0x787765`.

## 5. Rodadas

| log | env | resultado |
|---|---|---|
| `/tmp/R76_ops1_client.log` | `NETINIT=3 NETCONN=8 NETCHAIN=1 NETPOSTFIX=2 NETOPS=1` | singleton = `0x11fc828`, vt `0xe8abc4`, executor `0x8b10ad`; join estado 1; POST inline; send=0 |
| `/tmp/R76_tr2_client.log` | `NETINIT=3 NETCONN=8 NETPOSTFIX=2 GTRACE=0x835982,0x8317d8,0x8e9f18,0x8ecf0c,0x8e9461,0x8b988c,0x82896f,0x8b10ad` | `0x8b10ad` 1× (`eax=0`), `0x8b988c` 4× (`eax=0`), **os outros 6 endereços: 0 chamadas** |
| `/tmp/R76_tr3_client.log` | idem + `NETPUMP=6`, `GTRACE=0x8f9826,0x8b10ad,0x8e9461,0x8ecf0c` | pump 6× `-> 0`, estado 1, `send=0`, callback/estado-7 **não** rodam |
| `/tmp/R78_base.log` | knobs OFF, `+dedicated 1` | exit 0, 32 `host fault`, 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 0 `[nc]` |

## 6. Armadilhas novas / confirmações

* **`GTRACE` em endereço fora do `fntab` recursava** (o corpo resolvido era o próprio wrapper).
  Corrigido com `guest_fn_raw()` + fallback `run_generated()`. Vale para qualquer alvo de vtable
  minúsculo (`0x8b10ad`, `0x8b45fa`, `0x8b4601`, `0x8b1097`…): nenhum deles tem lift e **todos**
  são executados pelo interpretador — sem isso, medir o net por `GTRACE` era impossível.
* **`0x8315da` NÃO é `sendto`**: é um *logger* de `sockaddr` (formata IP:porta via `0x831ca7` com a
  string `0xe6db14` e chama o log). Os 7 call-sites que pareciam "envio" (`0x828324`, `0x82840d`,
  `0x82842b`, `0x82881a`, `0x831eb4`, `0x8a8cf7`, `0x78767a`) são **log de endereço**.
* O `sendto` de verdade está no **import ordinal #20** (`0x12b9cac`) e o `send` no **#19**
  (`0x12b9d08`); a tabela de imports do WS2_32 é **por ordinal** (`#1`=accept… `#23`=socket), por
  isso a varredura por nome não acha nada.
* `[0x1135c08]` e o bloco `0x11fc820..0x11fc834` são **o mesmo objeto global** (`0x11fc828`): o
  `+0x10` é o Backend e o `+0x14` o driver. `0x11fc82c` é o dword de flags (bit 0 = "ctor já
  rodou"), `0x11fc820` = `0x00000100` no boot.
* `driver->vt[0x10]()` = `0x8b45fa` (`lea 0x1a4(%ecx),%eax; ret`) **não tem lift**: o
  `net_guest_call` do host falha ("fora da tabela", devolve `0xffffffff`) mas o caminho **do jogo**
  (call indireto → dispatcher → `GENEXEC`) executa certo. Medidas de `vt` por `net_guest_call`
  mentem; use `GTRACE`/dispatcher.

## 7. Ferramentas novas em `tools/` (reutilizáveis, read-only no exe)

| tool | o que faz |
|---|---|
| `find_calls.py <hex...>` | varre o `.text` inteiro e lista **call/jmp diretos** para cada alvo (com o call-site) |
| `callers_bfs.py <hex> [depth]` | BFS de chamadores diretos, imprimindo o caminho |
| `fnof.py <hex...>` | mapeia um endereço para a **função do `fntab`** que o contém (`0x8b10ad -> 0x8b1047`: fora do lift) |
| `vtable_of.py <hex...>` | acha slots de `.rdata` que apontam para a função e reconstrói a base da vtable (`0x8b988c -> 0xe8c6d0[9]`, `0x835982 -> 0xe6e8d0[6]`) |

Elas respondem em segundos perguntas que antes custavam uma rodada: "quem chama isso", "isso é
vtable?", "esse endereço tem lift?".
