# R74 — o transporte do cliente (0x11fcce0): quem deveria preenchê-lo, por que não é preenchido, e até onde ele chega quando é

Card `t_d00d60ba`. Binário de trabalho **`/tmp/bfh-crt` md5 `906b1e819e623654d270d914d7fc959d`**
(594 508 552 B) = o do R73 (`09a788a6…`) + os hooks de `win32_ext.c` e os `objcopy` de
`build_f3d.sh` descritos no §3. Backups: `/tmp/bfh-crt.r74` (o `09a788a6…` do R73).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto** (medido nas duas
rodadas de baseline, §5). Knobs novos **OFF por padrão**.

> **Resultado em uma linha:** `[0x11fcce0]` deixou de ser nulo — é criado pelo **`Net::init` do
> próprio jogo** e o ServiceHub recebe os **16 serviços** (incluindo `B[2] = +0xb8`, o slot que o
> `send` do cliente lê). **O critério de pronto NÃO foi atingido**: falta a *conexão primária*
> (`[B[2]+0x1e8]`, medida = 0) e o socket do cliente (nenhum `socket()` em nenhuma rodada), então
> o pump continua sem caminho próprio de I/O.

---

## 1. Quem deveria preencher `[0x11fcce0]` — a cadeia, do desmonte

Varredura de todo o `.text` (`0x401000..0xd1e9af`) por referências a `0x11fcce0`:
**225 leituras e exatamente 2 escritas**:

| endereço | instrução | onde |
|---|---|---|
| `0x8c9edd` | `mov ds:0x11fcce0,eax` | **criação** — dentro de `0x8c9eba` |
| `0x8c8a45` | `and ds:0x11fcce0,0` | **destruição** — dentro de `0x8c8a35` |

```
0x8c9eba  getOrCreateTransport():
    eax = [0x11fcce0]; if (eax) return;          ; já existe
    eax = new(0x754); if (!eax) { [0x11fcce0]=0; return; }
    ctor 0x8c9d46(eax);                          ; [eax] = vtable 0xe8eaa8
    [0x11fcce0] = eax;

0x8c8a35  shutdownTransport():  if ([0x11fcce0]) [0x11fcce0]->vt[0](1); [0x11fcce0]=0;
```

Quem chega em `0x8c9eba`: **um único `call` em todo o binário**, `0x8b0fdd`.

```
0x8b0f9c  Net::init(driver)         (arg na pilha; __cdecl de 1 argumento)
    if (!driver)                 return 0xffffff8e (-114)
    if (driver != [0x11fc834])   return 0xffffff8e (-114)   ; <<< o gate
    if (![0x11fc830]) { 0x8b2a9a(0,0); byte[0x11fc820]=1; }
    if (!0x8ca2fd())  { 0x8ca5ac(); byte[0x11fc821]=1; }
    0x8c9eba()                                  ; <<< cria o TRANSPORTE (0xe8eaa8)
    obj = driver->vt[0x10]();  port = obj->vt[4]();
    0x8b2208(transporte, port)                  ; <<< cria o CANAL  -> [0x11fc824]
    if (retorno) { 0x8b0f01(); return 0xffffff8d (-115) }
    return 0                                    ; S_OK
```

Quem chama `0x8b0f9c`: **um único `call`**, `0x4b5441`, dentro de `sub_004b4e46`
(**EABackend::init** — o callback do front end Flash, `0x1004a106 call *0x10(%eax)`, a função
que imprime "Initializing EABackend"). Na mesma função, antes:

```
0x4b4fd7  call 0x8b47e7(nome, porta?, host, [cfg+0x54], [cfg+0x58])   ; 5 args
0x8b47e7: if (![0x11fc834]) 0x8b473f();                                 ; cria o DRIVER
          0x8b478e(driver, a1..a5)   ; configura sub-objetos +4, +0x88(porta), +0x1a4, ...
          return [0x11fc834]
0x8b473f  getOrCreateDriver(): new(0x250); ctor 0x8b458b (vtables 0xe8bc88/0xe8b998/0xe8b9f0);
                               [0x11fc834] = eax
```

**A ordem que o próprio jogo usa é, portanto: `driver` (0x8b47e7→0x8b473f) → `Net::init`
(0x8b0f9c) → transporte (0x8c9eba) + canal (0x8b2208).**

## 2. Por que não é preenchido no cliente (medido, não hipótese)

Leitura da memória guest viva (`R74_probe.py` → `R73_guest.py`) de um cliente que conecta em
`127.0.0.1:18567` com **todos os knobs de ponte OFF** (`R74_g1_state.txt`):

```
t=+10 s  [0x11fc834]=0  [0x11fcce0]=0  [0x11fc824]=0  [0x11fc830]=0x1004b900
t=+20 s  [0x11fc834]=0  [0x11fcce0]=0  [0x11fc824]=0  [0x11fc830]=0x1004b900
```

e os quatro hooks de `NETDBG=1` (`0x4b4e47` EABackend::init, `0x8b0f9c` Net::init, `0x8b473f`
getOrCreateDriver, `0x8c9eba` getOrCreateTransport) **não dispararam nenhuma vez** num run de
26 s (`R74_net1_client.log`: 0 linhas `[net]`). Ou seja: **nada da cadeia roda** neste boot de
cliente.

Motivo medido: quem a chama é o front end Flash, e nesta rodada ele **nunca chega a esse estado**
— o log termina no laço de mensagens (`[gate] loop iterations=4000 …`, `[keeploop] 4352
dispatches`) e não existe nenhuma linha "Initializing EABackend". (Nos runs de *baseline* o front
end chega a chamar o callback — é o que o R29 mediu com `GTRACE=0x4b4e46` — mas o passo do
connect do NetClient, que é quem precisa do transporte, roda **antes/depois** disso com o
singleton ainda nulo.)

Consequência medida (R69/R70/R72, reproduzida aqui): `send` do adapter (`0x7877d1` →
`0x787765` → `0x8b0ef5` = `mov eax,ds:0x11fcce0`) devolve 1 **sem enviar** e o `recv` do pump
(`0x787830`) lê um anel sempre vazio.

## 3. A materialização "na ordem certa" (knob `NETINIT`, OFF por padrão)

Os quatro degraus são chamados por `call` **direto** (`e8`), então `dispatch_patch` não os vê:
o hook é wrapper de símbolo. `build_f3d.sh` renomeia os corpos liftados para `*_lifted`
(`shard_0053.o` → `sub_004b4e47_lifted`, `shard_0025.o` → `sub_008b0f9c_lifted`,
`shard_0006.o` → `sub_008b473f_lifted`, `shard_0022.o` → `sub_008c9eba_lifted`) e `win32_ext.c`
ocupa os símbolos originais. Sem `NETINIT` o wrapper só repassa ao corpo liftado.

O disparo é o primeiro passo do connect do NetClient (`0x82bfa5`), que é o primeiro ponto em que o
netcode do cliente vai precisar do transporte — e a cadeia executada é a do §1, com os corpos do
próprio jogo (nada de escrever ponteiro na mão):

* `NETINIT=1`: `drv = 0x8b473f()`; `0x8b0f9c(drv)`.
* `NETINIT=2`: o **init do próprio jogo**, `0x4b4e46(EABackend*)`, com o objeto do Backend obtido
  pela busca do próprio jogo (`0x7875dc`, cache em `0x11d56bc`).
* `NETINIT=3`: o mesmo que 2 e, depois, os **16 "create service" do ServiceHub**
  (`0x8b368b..0x8b3b62`) na ordem de endereço, cada um lido do global `[0x11fcce0]`.

Chamada síncrona no contexto da thread guest (`net_guest_call`): empilha os argumentos, empilha o
endereço de retorno sentinela `0xDEADC0DE` (mesma técnica de `bfh_kick_tutorial` em `main.c`),
troca `ecx`, chama o corpo liftado e restaura `esp/ecx`.

### Medido — `NETINIT=1` (`R74_ni1_client.log`, `R74_ni2_state.txt`, `R74_ni3_state.txt`)

```
[netinit] getOrCreateDriver 0x8b473f -> [0x11fc834]=0x10b856b0 vt=0x00e8bc88
[net] WSAStartup(2.0) -> 2.0
[net] getOrCreateTransport 0x8c9eba SAIDA [0x11fcce0]=0x10b85d40 vt=0x00e8eaa8
[net] Net::init 0x8b0f9c SAIDA eax=0 (0x00000000)
[netinit] Net::init -> transporte=0x10b85d40 canal[0x11fc824]=0x10b864a0
[thread] start tid=101 entry=0x008ab85a …   <<< 2 threads novas do net
[thread] start tid=102 entry=0x008ac090 …
[net] WSAWaitForMultipleEvents(1, all=0, INFINITE) -> WSA_WAIT_TIMEOUT   (laço)
```

### Medido — `NETINIT=2` (`R74_ni4_client.log`, `R74_ni5_client.log`)

```
[netinit] Backend (0x7875dc) = 0x1004b6d0
[netinit] estado: driver=0x10b85920 transporte=0x10b96820 (vt=0x00e8eaa8) canal=0x10b96f80
[net] WSAStartup(2.0) -> 2.0
[netinit] EABackend::init 0x4b4e46 this=0x1004b6d0 -> 2049
[net] WSAWaitForMultipleEvents … (laço)
canal+000: 00e8f248 10b97030 00e8ac18 10b96fa0 10b96fa4 10b96fc0 00000000 10b96fa0 1004b6d4 …
                                                            ^ canal+0x20 = o objeto do Backend
```

Os três globais ficam preenchidos e o canal nasce **ligado ao Backend**. O `2049` é o retorno de
`EABackend::init` chamado fora do contexto do front end (o `push 0x801` de `0x684d9c` é
`new(0x801)`, não um código de erro — não confundir).

### Medido — `NETINIT=3`: o registro de serviços do ServiceHub (`R74_ni6..ni8_*`)

O objeto de `0x11fcce0` é o **ServiceHub** (`vtable 0xe8eaa8`, e logo depois dela as strings
`ServiceHubImpl::AddFunctorToCallbackMap`): ele guarda dois arrays de serviços,
`[hub + slot*4 + 0x6c]` (**17** slots) e `[hub + slot*4 + 0xb0]` (**7** slots), preenchidos por
`0x8c8a56(slot,obj)` / `0x8c8a82(slot,obj)` e liberados por `0x8c8a65` / `0x8c8a94`.
**`B[2] = [hub+0xb8]` é exatamente o slot que `0x787765` lê** (getter `0x8c9be6` = `vt+0x34`).

Os 16 "create service" do jogo estão em `0x8b368b..0x8b3b62`: cada um lê o hub do global, cria o
objeto pela factory e chama `0x8c8a56`/`0x8c8a82`. **Nenhum deles tem `call` estático** (são
chamados por ponteiro, a partir de tabela), por isso não apareciam em nenhuma varredura de
chamadores. `NETINIT=3` chama os 16 na ordem de endereço; medido (`R74_ni7_state.txt`):

```
A[0..16] = 10ba3f20 10bacb20 10bac730 10ba3f10 10ba3ef0 10bac740 10bac750 10bac760
           10bac770 10bac780 00000000 10bb49f0 10bb5070 10bacaf0 10bacb00 10bacb10 10bb49e0
B[0..6]  = 10bacb30 10bb4b30 10bb4ce0 10ba3f30 10bb4fc0 10bacf50 10bb5080
B[2] = 0x10bb4ce0  vt = 0x00e8c6d0
```

(A[10] fica 0 nas duas rodadas — não há serviço registrado nesse slot.) O log passo a passo
(`R74_ni6_client.log`) mostra cada chunk: `0x8b3a75` é o que cria `B[1] = 0x8db881(transport)`,
**`B[2] = 0x8b9e87(transport)`** (factory que faz `new(0x2d8)` + ctor `0x8b97cd`) e
`A[0xb] = 0x8dcab9`.

## 4. A parede seguinte — a CONEXÃO (e o socket), medida

Com o serviço `B[2]` no lugar, o `send` do cliente ainda devolve 1 sem enviar. O caminho é:

```
0x787765   eax = [0x11fcce0]              ; hub
           eax = hub->vt[0x34]()          ; 0x8c9be6 = [hub+0xb8] = B[2]
           if (!eax) return 0
           jmp [[B[2]]+0x24]              ; 0x8b988c
0x8b988c   eax = [B[2]+0x1e8]             ; <<< a CONEXÃO PRIMÁRIA
           if (!eax) return 0
           if ([eax+0x208]) return 0
           if ([eax+0x14] == 5) return eax         ; estado "conectado"
           if (!eax->vt[0x4c]()) return 0
           return [B[2]+0x1e8]
```

Medido depois do `NETINIT=3` (`R74_ni8_client.log`):

```
[netinit] B[2]=0x10bb4ce0 vt=0x00e8c6d0 | conexao primaria [B[2]+0x1e8]=0x00000000
          estado(+0x14)=0 (0x8b988c exige != 0 e == 5) | [B[2]+0x1ec]=0x00000000
[nc] SEND -> eax=0x00000001          ; e o pcap continua VAZIO
```

Ou seja: **não existe conexão primária** — nada criou/conectou a conexão do cliente no serviço.
O dump do objeto `B[2]` (`R74_ni7_state.txt`, 0x80 B) mostra a lista de conexões
(`+0x14`/`+0x18` = self-referential, `+0x1c` = um objeto, `+0x20` = 0) e `vt[0x24]` fechando em
`0x8b988c`; a vtable `0xe8c6d0` tem 24 slots (`0x8b9ea0 … 0x8b7ddb`).

E, antes dela, o socket: **nenhum `socket()` foi chamado em nenhuma rodada**. A varredura estática
mostra que o único código que cria socket é `0x8317d8` (`socket()` em `0x831817`, `bind()` em
`0x831836`; `sendto` em `0x8315da`, `recvfrom` em `0x831734`, `closesocket` em `0x830feb`,
`select` em `0x835b0b`), e os chamadores dele são o caminho de **servidor/host** (`0x4e684b` =
região do GameServer) e a camada "NetSocket" `0x826fce`/`0x82782f`. Nenhuma linha
`[net] socket(af=…)` aparece em log nenhum (o `ws_socket` do HLE loga as 8 primeiras) e os pcaps
de `R74_ni4..ni8` estão vazios com as pontes OFF.

Conclusão medida: o hub, o driver, o transporte, o canal e **os 16 serviços** agora existem; o que
falta é o **objeto de conexão** (`[B[2]+0x1e8]`) e o **socket** que ele usaria. Sem isso não há
caminho próprio de I/O: o `recv` do pump (`0x787830`) lê um anel vazio mesmo com a ponte
desligada.

**O critério de pronto do card NÃO foi atingido.** O que foi atingido é a metade "origem": o
singleton `0x11fcce0` deixou de ser nulo, criado pelo `Net::init`/ServiceHub do próprio jogo, e o
slot que o cliente consulta (`+0xb8`) deixou de ser 0 — os dois por código do guest, sem escrever
ponteiro na mão.

## 5. Baseline (knobs OFF, binário final)

`BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero'`, sem knob:

| log | exit | `host fault` | `[missing]` | `SettingsManager.` | `vsprintf_s` | `[nc]`/`[ncwait]` | `[forcejoin]` |
|---|---|---|---|---|---|---|---|
| `R74_base1.log` | 0 | 32 | 0 | 35 | 367 | 0 / 0 | 0 |
| `R74_base2.log` | 0 | 32 | 0 | 35 | 367 | 0 / 0 | 0 |

As duas rodadas são do binário FINAL `906b1e81…`. Idêntico ao R72/R73. `nice -n 19` em toda
rodada; `pkill -9 -x exe` antes e depois. Nenhum `socket()`/`WSAStartup` no baseline (os knobs não
tocam o caminho).

## 6. Instrumentos deste card

| arquivo | o que faz |
|---|---|
| `R74_probe.py` | rodada completa: tcpdump + servidor + cliente com envs (`--env K=V`), snapshots da memória guest viva (globais `0x11fc82x`/`0x11fcce0`, dwords do transporte que parecem ponteiro, canal) e o resumo `[nc]`/`[netinit]`/`[net]`/pcap |
| `R74_base.sh` | baseline com todos os knobs OFF + contagem do perfil canônico |
| hook `NETDBG=1` (`win32_ext.c`) | log de entrada/saída de `0x4b4e47`/`0x8b0f9c`/`0x8b473f`/`0x8c9eba` + os globais antes/depois |
| knob `NETINIT=1\|2\|3` (`win32_ext.c`) | materializa o transporte com os corpos do jogo, no primeiro `0x82bfa5`; `1` = driver + `Net::init`, `2` = `EABackend::init` completo, `3` = + os 16 serviços do ServiceHub |

Armadilhas medidas neste card:

* `EABackend::init` começa em **`0x4b4e46`** (`push ebp`); `0x4b4e47` é entrada de meio de
  função (o lift tem as duas) — chamar `0x4b4e47` sem o frame quebra a pilha.
* O lift não tem corpo para funções alcançadas só por vtable (`0x8b45f3`,
  `driver->vt[0x10]`): `guest_fn_at_addr` devolve 0 e a chamada de sonda falha com
  "fora da tabela" — não é falha do jogo.
* EABackend::init devolve `2049` quando chamado fora do front end; **não** é código de erro (o
  `push 0x801` de `0x684d9c` é `operator new(0x801)`).
* A varredura de escritas em `+0xb8` por *endereço fixo* engana: o ServiceHub escreve
  `[hub + slot*4 + 0xb0]` (`0x8c8a8a`, store indexado) e `+0xb8` = slot 2. Foi o que escondeu o
  registro dos serviços por várias rodadas — procurar `mov [reg+0xb8],` nunca acha.

## 7. O que continua aberto

1. **Criar/conectar a conexão primária do serviço `B[2]`** (`[B[2]+0x1e8]`, estado `+0x14 == 5`).
   É o que `0x8b988c` exige para o `send` do cliente sair. O caminho do jogo que faz isso não roda
   neste boot (o mesmo motivo do §2: o front end nunca chega no estado de rede). Próximo passo:
   achar o método de "conectar" da classe `0xe8c6d0` (24 slots, `0x8b9ea0 … 0x8b7ddb`) que grava
   `+0x1e8` — nenhuma escrita estática de `+0x1e8` aparece no `.text` na faixa `0x8b7xxx-0x8baxxx`,
   então provavelmente é `memcpy` de um sub-objeto ou um método de outra classe; instrumentar
   `0x8b9299`/`0x8b92c9` (ctors dos sub-objetos) e a lista `+0x14/+0x18`.
2. **Socket do cliente**: só `0x8317d8` cria socket, e ele é alcançado do caminho de
   servidor/host (`0x4e684b`) e da camada NetSocket (`0x826fce`/`0x82782f`). Medir a hipótese
   "listen-server popula o socket e o cliente herda": rodar `AUTOHOST`/`startTutorial` + `NETINIT=3`
   com hook em `0x8317d8` e ler `[B[2]+0x1e8]`.
3. `0x8b481a`/`0x8b485e` (wrappers de `Net::connect`/open do driver) não têm **nenhum** chamador no
   exe — se o cliente retail abre socket por eles, o chamador está num módulo que este boot não
   carrega (candidatos: `EasyWeb.dll`, `dice_py.dll`, `SwiffPlayer.dll`).
4. Sem o item 1, a ponte da HLE continua sendo a única forma de o pump receber; qualquer entrega
   "menos invasiva" (ex.: empurrar o datagrama pelo dispatch do netmgr, `0x66d871` → `0x787721`)
   ainda seria ponte e não substitui o item 1.
