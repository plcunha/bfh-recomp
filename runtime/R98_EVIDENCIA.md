# R98 — o `eax=0x12` do NetClient::connect DECODIFICADO: o connect passa a devolver **0**

Card `t_51ab1fc5`. Binário de trabalho **`/tmp/bfh-crt` md5 `435f727b450c33d2eaa188a679abcbc1`**
(594 657 336 B). `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto**.
`/root/bfh-recovery` e `/root/pool/projects/bfh-browser` intocados.

> **Resultado em uma linha:** `0x12` (18) **não é erro** — é o status *"sem progresso, chame de novo"*
> do `NetClient::connectStep` (`0x82bfa5`), e o laço de `NetClient::connect` (`0x82c4db`) repete
> **enquanto** o status for `0x12` (`0x82c506 cmp $0x12,%esi` / `0x82c509 je`). O que faltava não era
> o tamanho do CHALLENGE, era a **ORDEM DOS BITS**: o leitor `0x8139bb` é **LSB-first**, então a
> classe de 4 bits é o **nibble BAIXO** do 1º byte (`0x2X` → classe **0**, não 2). Com o CHALLENGE
> certo (`42 70 56 34 12 00 00`, 7 B) o handler `0x82bec6` roda, consome 8+32+1 bits, responde e
> devolve **0** → o step devolve 0 → **`NetClient::connect -> eax=0x00000000`** (medido).

A cadeia inteira, medida de dentro dos três corpos (wrappers `NPPH=1`):

```
[nc] 0x8492e9 parser=0x14f35bc0 bitpos 0->12 bits=56 class=2 flags=0x04 ret=1
[npp] CHALLENGE 0x82bec6 ENTRADA nc=0x14ecbf30 parser=0x14f35bc0 bitpos=12 bits=56 err=0 | adapter+0xa0=1
[npp] RESPONDEDOR 0x82b363 ENTRADA nc=0x14ecbf30 ... bitpos=53 ... nc+0xa4=103
[npp] RESPONDEDOR 0x82b363 SAIDA   ... bitpos=53 ... ret(eax)=0 (0x00000000)
[npp] CHALLENGE 0x82bec6 SAIDA   ... bitpos=53 ... nc+0x8=5 nc+0xc=200 adapter+0xa0=2 ret(eax)=0
[nc] #1 SAIDA   0x82bfa5 eax=0 (0x00000000) -> ? | adapter+0xa0=2 +0xd8(addr)=0x14fb14c0
[thread] start tid=106 entry=0x0082c2b9 arg=0x14ecbf30   <- a thread do NetClient nasce
[forcejoin] NetClient::connect -> eax=0x00000000  estado: adapter+0xa0=2 +0xd8(addr)=0x14fb14c0
[forcejoin] join -> eax=0x00000001 (+0x1c agora=0x14ecbf30)
[forcejoin] fase CLIENTE -> eax=0x1004ac01 al=1
```

---

## 1. O que o `0x12` é (estático + medido)

`0x82bfa5` = `NetClient::connectStep` (`push 0x2c` + `__SEH_prolog`, `ret 0x1c` = 7 args;
`ecx` = o NetClient). As saídas (`push imm; pop eax; call 0x8ae013; ret 0x1c`):

| endereço | valor | significado medido |
|---|---|---|
| `0x82c066` | 4 | `netmgr->vt[0x10]` (createAddr) devolveu 0 |
| `0x82c0bc` | 4 | `[NetClient+0xb8] <= 0` — **orçamento de timeout esgotado** (nasce 3, `decl` em `0x82c1b8`) |
| `0x82c105` | 6 | o montador `0x82b82f` falhou |
| `0x82bff9` | 6 | `[0x11d99ec]` (net manager) nulo |
| `0x82c006` | 0x11 | string de endereço longa |
| `0x82c1c5` | **0x12** | **NORMAL: sem datagrama / classe sem handler / timeout ainda não estourou** |
| handler | 0..6 | nas classes 2 e 3 o status do step **é o retorno do handler** (`0x82c1d0`/`0x82c1d9` fazem `jmp 0x82c1c8`, que **não toca em eax**) |

Laço do `NetClient::connect` (`0x82c4db`, chamado por ponteiro `vt+0x14`):

```
82c4de  cmpb $0,0x10(%ebp)   ; arg3 (retry) != 0 -> laço
82c4ff  call 0x82bfa5
82c504  mov %eax,%esi
82c506  cmp $0x12,%esi
82c509  je  0x82c4e8         ; repete ENQUANTO for 0x12
82c528  test %esi,%esi ; jne 0x82c554
82c52c  cmpb $0,0x105(%edi) ; se != 0 -> 0x82c459 (cria a THREAD do NetClient)
82c554  mov %esi,%eax ; ret 0x1c   ; devolve o status
```

**Consumidor do retorno** (o que o card pedia): o único `call *0x14(%ebx)` de NetClient está em
**`0x4f2770`** (gerente de conexão, função em `0x4f2678`, chamada por ponteiro/vtable):

```
4f2770  call *0x14(%ebx)      ; NetClient::connect(...)
4f2773  mov  %eax,%edi
4f2777  setne 0x1b(%ebp)      ; "falhou" = (status != 0)
4f278d  je   0x4f2825         ; status == 0 -> CAMINHO DE SUCESSO
4f2793  cmp  $0x24,%edi ; 4f27cc cmp $0x11 ; 4f27d9 cmp $0x1e ; 4f27e2 cmp $0x18
4f27eb  cmp  $0x17 ; 4f27f4 cmp $0x02 ; 4f27fd cmp $0x1f ; 4f2806 cmp $0x24
4f280f  cmp  $0x16 ; 4f2818 cmp $0x25 ; 0x4f281b -> 0x4f268c
4f268c  xor %eax,%eax ; jmp 0x4f2931   ; "PENDENTE": devolve 0 e o chamador tenta de novo
4f2825  ; SUCESSO: aloca 0x68 B (0x813eb0) + 0x190 B (0x699cb3), grava +0x8c/+0x18/+0x90/+0x20,
        ; +0x4c = -1, copia a string do endereço para +0x5c
```

Ou seja: **`0x12` nem está na tabela de status do consumidor** — cai em `0x4f268c` ("pendente"),
junto com 4, 5, 7, 8... Só **0** leva ao caminho de sucesso. O `0x12` do step e o `0x4` de
"orçamento esgotado" mantinham o cliente girando para sempre; nenhum dos dois chega ao mapa.

## 2. A causa raiz do muro 2: o leitor do NPP é **LSB-first** (o R86 errou a ordem dos bits)

`0x8492e9` (classificador, chamado de `0x82c150`) lê **4 bits** (classe) e **8 bits** (flags) com
`0x58ece1(n)` → `0x8139bb(parser, &val, n)`. O corpo de `0x8139bb` (desmonte em `/tmp/bfh_text_dis.txt`):

```
8139d9  eax = [parser+0x10]   ; bitpos
8139f8  esi = (bitpos>>3) + [parser]   ; byte
8139ff  off = bitpos & 7 ; edi = 8-off
...
813a52  al = *byte
813a54  shl  al, (8-off)          ; (byte_seguinte << (8-off))
813a5b  shr  dl, off              ; (byte >> off)
813a60  or   al, dl
813a64  dl = 1<<n ; dec dl ; and al, dl     ; máscara (1<<n)-1
```

Com `off = 0` e `n = 4`: `(b1<<8 | b0) & 0xF = b0 & 0xF`. **A classe é o nibble BAIXO do 1º byte.**
O R86 deduziu MSB-first (`0x2X` → classe 2) e mandou `20 00 01 23 45 67 80`; o cliente leu
**classe 0** e o `dec/dec/je` de `0x82c162` não casou → nenhum handler, `bitpos` ficava em 12 e o
step devolvia `0x12` (é exatamente o "1502 de 1503" do card anterior).

**Prova por medição** (R98C/R98D, `NCPARSE=1`):
```
[nc] 0x8492e9 parser=0x14f37850 bitpos 0->12 bits=48 class=2 flags=0x04 ret=1   <- 42 70 56 34 12 00
```

Segunda armadilha do mesmo muro: **tamanho mínimo**. O classificador já consome 4+8 bits; o handler
`0x82bec6` lê 8 (versão → `nc+0xa4`) + 32 (timing) + 1 (reset) = **53 bits no total (7 B)**. Com um
CHALLENGE de 6 B (48 bits) a última leitura falha, o handler zera `parser+0x20` e devolve **6**:

```
R98C: bits=48, class=2, handler 0x82bec6 ENTRADA -> SAIDA ret(eax)=6 ; connect -> eax=0x00000006
```

CHALLENGE correto (LSB-first): `4+8+32+1` bits → **`42 70 56 34 12 00 00`** (classe 2 no nibble
baixo, versão 4 nos 4 bits seguintes, timing `0x01234567`, reset 0, 56 bits).
A resposta do cliente é escrita por `0x84924a(parser, valor)` = 4 bits de classe + 8 bits do mesmo
valor → `74 26` (classe 4 = o `nc+0xa4` que ele leu), medido no fio e no servidor.

## 3. Os dois bugs de INFRA que escondiam o muro (e que precisavam cair junto)

**(a) `dispatch_patch` cheio (`PATCH_MAX 64`).** Nas rodadas R98A/R98B o log trouxe
`dispatch_patch: no room for 007877d1/00787a22/00787a10 (PATCH_MAX 64), ignored`: a ponte do
NetClient (SEND `0x7877d1` / RECV `0x787a22` / RECVPUMP `0x787a10`) **não era instalada**, o
datagrama saía pelo socket do transporte e a resposta nunca chegava ao `recv` do step (0 linhas
`[nc] RX`). Cada card liftado acrescenta patches (netinit/netconn/player vtable...). → `dispatch.c`:
`PATCH_MAX 256`.

**(b) Dois alvos do laço de frame engolidos.** `MISSFILE` (R98D) mediu, 1× por volta logo depois do
join: `0x4f0dfa <- 0x412b58` (predicado `[0x115ca84]+0xf8` / `+0x10`) e `0x4f3073 <- 0x40fe28`
(`push 0x78` + SEH, update do GameClient, grava `+0xfd`). Ambos "dentro do .text, FORA do lift" →
o call era engolido e os argumentos ficavam na pilha. → `missing_targets.txt` ganhou os dois;
`lift_missing.py` subiu de 51 para **53 funções** e a rodada seguinte (R98E) voltou ao baseline de
`[missing]` (só `0x949b5c` e `0xb00020`).

Baseline com knobs OFF depois de tudo (`R98_baseline.log`): **exit 0, 32 `host fault`, 0
`[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 0 `[nc]`, 0 `[forcejoin]`** — idêntico ao
canônico R82..R85 (o lift novo e o `PATCH_MAX` não regridem o boot).

## 4. O que NÃO caiu: o mapa (`Levels/seaside_skirmish/client.zip`)

Cinco rodadas com o connect devolvendo 0 (R98D, R98E, R98F, R99A) e **nenhuma** linha
`[pack] open mods/bfheroes/Levels/seaside_skirmish/client.zip`. Os PNGs de `/tmp/match4` são todos
o **mesmo** quadro de carregamento, md5 **`d9ec33d3186593f07857ed7bf8924e5e`** (`[gl] present 90:
9 draws, 28736 tris` → `present 220: 9 draws, 67476 tris` = o "spinner" do load; 0 geometria de
mundo). O connect devolve 0 mas o cliente **não chega ao pedido do mapa**. Os muros seguintes,
todos medidos:

1. **A thread do NetClient morre logo depois de nascer.** `[thread] start tid=106 entry=0x0082c2b9`
   → minutos depois `[thread] end tid=106 (returned, eax=0)`. O laço dela (`0x82c33a
   cmp %bl,0x110(%esi); je 0x82c2f6`) sai quando `[NetClient+0x110] != 0`; o único escritor de 1 é
   `0x82b525` (dentro de `0x82b508`, o shutdown, gateado por `[nc+0x10c]` && `[nc+0x108]`).
   Falta achar quem chama `0x82b508`/quem representa o "fim de sessão" do lado do jogo.
2. **O handshake GM não fecha.** Só passa `GM: Received host hello.` e o datagrama seguinte é lido
   num reader inválido: `[tx] TYPE lido pelo dispatch: 0xc2 | reader=0x05feeadb data=0xadc0de05`
   (`0xc2 = 0x42|0x80` = **o nosso CHALLENGE** entrando na fila GM) → `GM: Dropped packet because of
   invalid packet type` e o roteiro `full mesh`/`join complete`/`roster` se perde. Causa: no runtime
   o **NPP e o GM compartilham socket** (o `send` do NetClient desce por `conn8->vt[0x34]` →
   `0x8e9eb3` → `0x8e5aae` → o transporte do **conn8**), coisa que no jogo real não acontece (são
   duas conexões, dois sockets).

   A R100A **resolveu essa parte**: o cliente manda o 78 B do connect por **dois** sockets, e a ordem
   é determinística (medido) — **1º = transporte do conn8** (`44386`, é por ele que o DISPATCH GM lê),
   **2º = ponte do NetClient** (`55666`, é por ela que o `recv` do STEP lê). `R100_server.py` manda
   ACCEPT+SCRIPT para o 1º e o CHALLENGE **só** para o 2º, e o `GM: Dropped packet because of invalid
   packet type` **desapareceu**; o `GM: Received host hello.` vem com `type=2 [8]=0x008ec298`. O que
   sobra ali é o **iterador da fila GM**: depois do hello o dispatch lê o próximo TYPE em cima da
   PILHA (`reader=0x05fee667 … data=0x8e6efb05`), 4 leituras de 0x00, e os tipos 8/9/3 nunca são
   despachados. É o `0x8e9365` + o descritor que o pump entrega a `0x8eaf51` (`{+0=1,+4=data,+8=len,
   +0xc=flags}`): o ponteiro do buffer do 2º elemento aponta para o frame da HLE, não para a cópia na
   fila. Knob `NCNOSEND=1` (R98F) suprime a cópia do transporte HLE e o NPP sai só pela ponte, mas
   aí o canal GM muda de porta e o hello deixa de ser processado (0 linhas `GM:` em R98F/R99A).
3. **O cliente se acha na fila do login.** O stub do ServiceHub entrega
   `TID=9 GID=1 LID=1 REASON=queued QPOS=0 QLEN=0 PORT=18567` (`win32_ext.c:3394`/`3513`), e o log
   do netop mostra `0x8e9461 ... estado 5 -> 3` — a conexão GM vai para o estado 3 com REASON=queued.
   Nenhum código do jogo pede mapa enquanto o login disser "queued".
4. Nada no .text chama o carregador de nível: a função que monta `<dir>/client.zip`
   (`0x51455f: push 0x"/client.zip"` = `0xd75954`, `GameLogic.cpp`) entra por vtable
   (`0x51415e` está em 3 vtables: `0xd721c8`, `0xd727a0`, `0xd78508`) — não há `call` direto.

## 5. Arquivos e receita

| arquivo | o que é |
|---|---|
| `win32_ext.c` | wrappers `NPPH=1` de `0x82bec6`/`0x82b2d8`/`0x82b363` (entrada/saída + estado do parser e do adapter) e knob `NCNOSEND` |
| `dispatch.c` | `PATCH_MAX` 64 → **256** (a ponte do NetClient voltou a ser instalada) |
| `missing_targets.txt` | `+0x4f0dfa` e `+0x4f3073` (callbacks do laço de frame) → `sub_missing.c` com 53 funções |
| `build_f3d.sh` | rename `sub_0082bec6/0082b2d8/0082b363` → `*_lifted` nos shards 0011/0058/0059 |
| `R98_server.py` | packer **LSB-first** (`_packbits_lsb`, `npp_challenge_lsb` com mínimo de 53 bits), `NPPCHALC/NPPCHALVER/NPPCHALT`, `NPPNOACC`, NPPAUTO respondendo **qualquer** porta que mande connect (antes exigia `addr != peer` e por isso nunca respondia ao socket certo) |
| `R99_server.py` | separa os dois canais (NPP na porta da ponte, GM/ACCEPT na porta do `sysf`) |
| `R98_pair.sh` / `R99_pair.sh` | par cliente+servidor+tcpdump+GLDUMP (`mkdir -p`, `pkill`, `nice 19`), `NPPH`/`NCNOSEND`/`FJQUIT` |

Receita que prova o connect = 0 (5 min):

```bash
mkdir -p /tmp/match4
pkill -9 -x exe
TAG=R98D NPPH=1 FJQUIT=0 GLDUMP=90,140,190,220 CLIT=230 SRVT=270 bash R98_pair.sh
grep -E "NetClient::connect -> eax|class=|\[npp\] CHALLENGE 0x82bec6 SAIDA" /tmp/R98D_client.log
```

## 6. Rodadas desta investigação

| rodada | binário | o que mediu |
|---|---|---|
| R98A | 3422e3bd (pré) | `[nppauto]` só respondia a `addr != peer` → o 78 B saía do socket `peer` e o CHALLENGE ia para a porta errada; `dispatch_patch: no room` (ponte do NetClient não instalada) |
| R98B | 3422e3bd | `MAPA=4 MAPB=4` + CHALLENGE de 6 B: nada de `[nc] RX` (idem patch cheio) |
| R98C | 8a0914b4 (`PATCH_MAX 256` + wrappers) | **classe 2 lida** (`bitpos 0->12`), handler entra, `bits=48` → **ret 6**; connect = **6** |
| **R98D** | 16fbe8ac | CHALLENGE de 7 B: `bitpos 53`, respondedor 0, handler 0, `nc+0x8=5 nc+0xc=200`, adapter `+0xa0=2` → **`connect -> eax=0x00000000`**, thread `0x82c2b9` nasce, `join -> eax=1` |
| R98E | 035e57dd (+2 lifts) | idem R98D e `[missing]` de volta ao baseline (2) |
| R98F | 435f727b (`NCNOSEND`) | cópia do transporte suprimida, connect = 0, mas o ACCEPT na porta da ponte **não é processado** (0 linhas `GM:`) |
| R99A | 435f727b | dois canais separados no servidor; connect = 0; o hello ainda não fecha |
| R100A | 435f727b | ACCEPT na 1ª porta de connect / CHALLENGE só na 2ª: `GM: Received host hello.` **sem** o "invalid packet type"; connect = 0; o próximo elo é o iterador da fila GM (§4.2) |
| baseline R98 | 435f727b | exit 0, 32 `host fault`, 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 0 `[nc]`, 0 `[forcejoin]` |

**Gate: (a) CUMPRIDO** — o retorno do connect **não é 0x12** e está medido
(`[forcejoin] NetClient::connect -> eax=0x00000000`, `[nc] #1 SAIDA 0x82bfa5 eax=0`).
**(b) NÃO cumprido** — nenhum `Levels/seaside_skirmish/client.zip`, e os PNGs são todos o quadro de
carregamento (`d9ec33d3…`). A cadeia de consumo do retorno (quem lê, o que compara, o que faz) está
em §1, com endereços e medição — é o que o card pedia como fallback e o que o próximo card usa.
