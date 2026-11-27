# R64 — `Game::loadLevel` passa do muro (0x4e9339) e chega no `GameServer::start` com `gpm_tdm`

Binário FINAL: `/tmp/bfh-f3d` == `/tmp/bfh-crt` (md5 `8e4e022f88190153b2079de733ed52a2`, 594 454 112 B).

Baseline do binário final (**sem nenhum knob, com o `BFH_CMDLINE` da rodada**, `/tmp/R64_base_fin.log`):
`exit 0`, **0 SIGSEGV**, **0 `[missing]`**, **35 `SettingsManager.`**, **367 `vsprintf_s`**,
5 `UNRESOLVED`, 1 `bad string`, `guest exit(0)` (`ret=0x008ae335`), 1547 linhas, 21 748 853 import
calls (o R63 tinha 21 856 645 — a diferença é só a contagem de frames da mesma execução, todos os
outros invariantes são idênticos). `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7`.

Rodada do gate (`/tmp/R64_gate_final.log`, o comando do card **sem nenhuma sonda extra**):
`startLevel -> al=1`, **`Game::loadLevel -> al=1`**, **`GameServer::start -> al=1`**,
`0x408d3b start -> al=1`, `maplist.count=1` com `mode="gpm_tdm"`; **nenhum SIGSEGV** (o processo
fica vivo e o `timeout 110` devolve 124). **18567 continua ausente** — §5.

---

## 1. Resposta curta

O muro do card caiu: o `Game::loadLevel` (0x4e8f5f) **não morre mais** em 0x4e9339 e devolve **1**;
o caminho segue até o **`GameServer::start` (0x4e54c0) devolvendo 1** com a maplist carregada
(`seaside_skirmish` / `gpm_tdm`) e a porta **18567** já gravada no network server (`net+0x458`).

A causa raiz **não** era o print de console nem o `sub_004e1a9e`: era mais um **`nargs` errado na
tabela de imports do Win32**, da mesma classe do R63, agora em
**`KERNEL32.dll!SetProcessWorkingSetSize`** (stdcall, **3** argumentos, tabela dizia **0**). Ele é
chamado **uma vez** de dentro do `LevelManager::startLevel` (0x514bdd) e deixa **12 bytes** da moldura
do `startLevel` no lugar errado; o epílogo /GS+SEH em 0x515615 (`pop ecx; pop edi; pop esi; pop ebx`)
passa a ler os slots deslocados e devolve ao `loadLevel` **esi=0xffffffff, ebx=0x19358983,
edi=0xffffffff**. O `loadLevel` então faz `cmp BYTE PTR [esi+0x9c],bl` (0x4e9339) em `0xFFFFFFFF`,
o acesso de 4 bytes cruza o fim do `g_mem` — e, como o byte lido é lixo ≠ 0, ele cai no bloco de
aborto `L_004e9263` → `call 0x4e1a9e` → `mov eax,[esi]` (a instrução que **de fato** falha).

Conserto (1 linha de tabela, sem knob): `{"SetProcessWorkingSetSize", 3}` no `fix[]` de `win32.c`.

**O que ainda falta**: o listener. `GameServer::start` devolve 1 mas **o próprio binário não abre
socket nenhum na 18567**: o método do network server que faria isso (`vt+0x10` = **0x826ee5**) é um
stub de 6 bytes `push 9; pop eax; ret 0xc`, e o exe **não tem nenhum `call [listen]`** (o slot
`0x12b9cc8` só é usado por um `jmp` em 0x8af268). Ver §5 — inclusive por que `ss -tlnp` é a sonda
errada para essa porta.

---

## 2. Como o muro foi localizado (medido, não inferido)

### 2.1 O `eip=0x4e9339` do relatório era *stale*

O relatório do R63 dizia "morre em `cmp BYTE PTR [esi+0x9c],bl` (0x4e9339)". O `eip` **não** era o
da instrução que faltou: o lift empurra o endereço de retorno antes de cada call
(`PUSH32(0x4e9339u); DISPATCH_CALL(...)` no bloco `L_004e92b4`), e um `eip` que fica para trás
numa chamada de função C que falha é exatamente esse valor. A falha real está no **backtrace de
host**: `sub_004e1a9e + 0x65` (o `mov eax,[esi]` de `sub_004e1a9e`, com `esi=0xffffffff`),
chamado do bloco de aborto `L_004e9263` (`PUSH32(0x4e926au); sub_004e1a9e(c)`) — e a pilha do guest
confirma: `[0] +0x0004 return 0x004e926a`.

Como o bloco de aborto é alcançado **depois** de o `startLevel` devolver 1? Pelo `jne 0x4e9263` em
0x4e933f: `[esi+0x9c]` com `esi=0xffffffff` é `[0x9b]` (lixo ≠ 0) → volta para o aborto.
Ou seja: o `0x4e9339` **já estava com `esi` corrompido**.

### 2.2 O registrador já estava perdido na *primeira* impressão do caminho bom

`GTRACE=0x8689bd` (o print de console que o `loadLevel` chama por `vt+0x14`) + `GTRACE_REGS=1`
(sonda nova, §6): na entrada da **primeira** impressão do caminho bom (`ret=0x004e92c8`) o `esi` já é
`0xffffffff`:

```
[gt]> 008689bd ret=004e92c8 ... a1=ffffffff a2=ffffffff a3=83e1060c
[gt]< 008689bd eax=00000000  ebx 83e1060c->83e1060c esi ffffffff->ffffffff
```

Logo a perda acontece **dentro da chamada `startLevel`** (`mov ecx,[0x116f628]; call [eax+0x14]` em
0x4e924d/0x4e9259), e não nos prints. `GTRACE=0x51415e` fecha o caso:

```
[gt]> 0051415e ret=004e925c ecx=122a8110 esp=05feea2c a1=05feeab0("Levels/seaside_skirmish/")
[gt]< 0051415e eax=1294e201  ebx 00000000->19358983  esi 10db85e0->ffffffff  edi 00000005->ffffffff
```

`startLevel` **entra** com `esi=0x10db85e0` (o `Game`), `edi=5`, `ebx=0` e **sai** com lixo nos três.

### 2.3 O `esp` sai 0xc abaixo do nível do `__EH_prolog3` → o epílogo restaura lixo

Sonda nova `REGRANGE=51415e,515600` (sonda nova, §6) imprime, em cada call de import feito de dentro
do range, `site / esp / ebp / esp-ebp / ebx / esi / edi`. O `d = esp-ebp` canônico do frame do
`startLevel` é **`0xfffffe44`** (é o nível em que `__EH_prolog3` 0x8adf27 deixa `esp`:
`ebp = E-0x78`, `esp = E-0x234`). Ele fica exatamente nesse valor até o site 0x514bb4 e **muda para
sempre** logo depois:

```
[rr] ??1?$basic_string@D... site=00514bb4 esp=05fee7f8 ebp=05fee9b4 d=fffffe44   <- canônico
[rr] GetCurrentProcess      site=00514bdc esp=05fee7f0 ebp=05fee9b4 d=fffffe3c
[rr] SetProcessWorkingSetSize site=00514be3 esp=05fee7ec ebp=05fee9b4 d=fffffe38
[rr] ??0?$basic_string@D... site=00514bf4 esp=05fee7e8 ebp=05fee9b4 d=fffffe34   <- -0x10 = -0xc + 1 arg
                       ... (todos os sites daqui até o fim do startLevel ficam deslocados de 0xc)
```

O mesmo construtor de `std::string` aparecia antes com `d=0xfffffe40` (base-4, 1 argumento empilhado)
e passa a aparecer com `d=0xfffffe34` — **12 bytes de deriva**, permanente. Um callee que empurrou os
próprios argumentos e não os popou.

### 2.4 O call site e a prova de que o `ret` é `0xc`

```
514bcb: push 0xffffffff            ; dwMin = -1
514bcd: push 0xffffffff            ; dwMax = -1
514bd6: call ds:0x12b9300          ; GetCurrentProcess()
514bdc: push eax                   ; hProcess
514bdd: call ds:0x12b9330          ; SetProcessWorkingSetSize(hProcess,-1,-1)  <- 3 args, stdcall
514be3: (segue)
```

e a tabela gerada (`nfsu2-web-src/gen/all2/impargs.c:117`, idem `gen/all/`):

```
{0x012b9330u,"KERNEL32.dll","SetProcessWorkingSetSize",0},     <- nargs = 0
```

`SetProcessWorkingSetSize(HANDLE, SIZE_T, SIZE_T)` é `__stdcall` → o callee popa **12** bytes
(`ret 0xc`). Como `win32_call` popa `4*nargs = 0`, os 12 bytes ficam. O epílogo do `startLevel`
(0x515615, o mesmo formato do 0x51490c: `xor al,al` / `mov ecx,[ebp-0xc]; mov fs:0,ecx; pop ecx;
pop edi; pop esi; pop ebx; ... add ebp,0x74; leave; ret 4`) lê `pop ecx/edi/esi/ebx` de
`esp = E-0x240` em vez de `E-0x234`: `esi` sai `0xffffffff`, `edi` `0xffffffff`, `ebx` `0x19358983`.

Por que `BFHREG`/`BFHSITE` não viram: as duas sondas só amostram em **chamada indireta**
(`dispatch_indirect`). Todo o caminho do `startLevel` aqui é **fast path** (`DISPATCH_CALL` resolve
pelo `g_dtab`, sem passar pelo dispatcher) mais imports — nenhuma chamada indireta entre o último
ponto bom e o epílogo. Daí a necessidade das sondas novas de §6.

---

## 3. O conserto e a prova A/B

`win32.c`, na tabela `fix[]` (a que já corrige `CoCreateInstance`, `CreateFileW`, `Crypt*`,
`WinHttp*`, …), entra:

```c
{"SetProcessWorkingSetSize",3},
```

Prova A/B no mesmo binário, mesma rodada do gate, só trocando a tabela:

| | antes (`/tmp/R64_lvl.log`) | depois (`/tmp/R64_fix1.log`) |
|---|---|---|
| `startLevel` saída | `esi 10db85e0->ffffffff  ebx 0->19358983  edi 5->ffffffff` | `esi 10db85e0->10db85e0  ebx 0->0  edi 5->5` |
| `Game::loadLevel` | SIGSEGV em `g_mem+0x100000000` | `[load] Game::loadLevel ... -> al=1` |
| `GameServer::start` | nunca alcançado | `-> al=1 eax=0x00000001` |
| processo | morre em ~40 s | vivo até o `timeout` (124) |

---

## 4. O alvo do card, medido no binário final

`/tmp/R64_gate_final.log` (comando do card, sem sondas extras):

```
[level] startLevel(0x51415e) this=0x122a8110 level="Levels/seaside_skirmish/" ... -> al=1
[load]  Game::loadLevel(0x4e8f5f) this=0x10db85e0 level="seaside_skirmish" -> al=1  (maplist idx=0)
[srv]   GameServer::start(0x4e54c0) this=0x10db8688 portPtr=0x01174b4c portVal=0
        arg2=0x00004887 arg3=0x00000000 maplist.count=1 -> al=1 eax=0x00000001
[srv]   this+0x2c(netserver)=0x122a99b0 this+0x6c=0x122aa000
        vt=0x00e6a594 vt+0xc=0x00829a77 vt+0x10=0x00826ee5 port+0x458=18567
[srv]   0x408d3b start this=0x1003ec00 -> al=1 (eax=0x00000001) game=[0x116e390]=0x10db85e0
[maplist] current(...) ... mode="gpm_tdm" max=0
```

`maplist.count=1`, `seaside_skirmish` + `gpm_tdm` carregados, `0x408d3b` (host/start do servidor)
devolvendo 1, e depois disso o processo **entra no laço de frame do servidor** (repete
`gameserver vt+0xc`, `maplist->current`, `" %f MB"` do histograma de memória) até o timeout.

---

## 5. O muro seguinte — o listener: este binário não abre socket nenhum na 18567

Determinístico em 5 rodadas: **nenhum** `bind` com porta ≠ 0 e **nenhum** `listen`:

```
[net] bind(0.0.0.0:0) -> bound      (4x, todas as ocorrências)
```

Medido com `GTRACE` (o mesmo mecanismo do §2) nos 8 métodos da vtable do network server
(`vt=0x00e6a594`) e nos fabricantes de transporte:

1. **`vt+0x10` = 0x826ee5 é um stub de 6 bytes.** Bytes do exe original em 0x826ee5:
   `6a 09 58 c2 0c 00` = `push 9; pop eax; ret 0xc` (o lift o tem como "(3 insns, 1 blocks)"):

   ```
   [gt]> 00826ee5 ret=004e5618 ecx=122a99b0 a1=01174b4c a2=00004887 a3=00000001 a4=44c10a42
   [gt]< 00826ee5 eax=00000009   ebx 0->0  esi 10db8688->10db8688  edi 00004887->00004887
   ```

   É o "start/beginListening" (chamado de 0x4e5615 com a porta **0x4887 = 18567** e o flag
   dedicated=1). Ele **devolve o código 9 sem criar socket nenhum**.

2. **O transporte que faria o bind nunca é instanciado.** A fábrica da classe de transporte
   (vtable em 0x00e6e8d0) tem o método "criar com endereço" em **0x8358f1** e o "criar efêmero" em
   **0x835888**; `GTRACE=0x8358f1,0x835888,0x835832,0x8359d7,0x835b59,0x835a27,0x835982,0x835a2a`
   imprimiu as 8 linhas `[gt] tracing ...` e **zero** eventos de entrada/saída em 100 s
   (`/tmp/R64_sock.log`). `dispatch_indirect` honra os patches (`patch_at`, dispatch.c:448), então a
   medida vale para os dois caminhos (fast path e interpretador).

3. **O exe não tem nenhum `call [listen]`.** O slot `WS2_32!listen` (IAT 0x12b9cc8) é referenciado
   **uma única vez** em todo o `.text`: o thunk `jmp DWORD PTR ds:0x12b9cc8` em 0x8af268, que não é
   chamado por ninguém. Os únicos dois `socket()` do exe (0x831817 e 0x831894, dentro de
   `sub_008317d8` / `sub_0083186d`) pedem **`AF_INET, SOCK_DGRAM, IPPROTO_UDP`**; e os dois `bind`
   (0x831836, 0x8318f4) ligam um `sockaddr` **porta 0** — os sockets de saída do cliente.
   Consequência prática: **`ss -tlnp | grep 18567` não pode achar nada por construção** — a porta do
   jogo neste engine é **UDP**. A sonda correta para esse alvo é `ss -ulnp | grep 18567`.

4. O descritor de 0x68 B do `GameServer::start` (0x4e55e9: `push 0x68; new; ...; push 0; push 0;
   call 0x813eb0`) é criado com **dois argumentos nulos** — ou seja, a própria função do jogo não
   passa endereço nem porta para o subsistema de rede.

**Conclusão medida**: o listener não depende mais de HLE nem de lift — ele não existe neste
executável. `GameServer::start` devolve 1 sem rede porque o método do network server que ligaria a
porta é o stub `push 9; pop eax; ret 0xc`. O próximo card precisa decidir entre (a) hospedar o jogo
por fora (o front end já fala FESL em 127.0.0.1:18275 e o `[net]` mostra a sessão montada) ou
(b) injetar a implementação do transporte por cima do stub (o `g_dtab` aceita patch de
`0x826ee5`/`0x835888` — `dispatch_patch`, o mesmo mecanismo do `GTRACE`).

---

## 6. Sondas novas (todas env-gated, desligadas por padrão)

| sonda | onde | o que faz |
|---|---|---|
| `GTRACE_REGS=1` | `gtrace.c` | com o `GTRACE=<addr>` já existente: fotografa `ebx/esi/edi` na entrada de cada função envolta e compara na saída. **É a sonda que nomeou a causa raiz** (funciona em chamada *fast path*, onde `BFHREG`/`CSCCHK` não veem nada). |
| `REGRANGE=<lo>,<hi>` | `win32.c` | em cada call de **import** feito de dentro do range: `nome site esp ebp esp-ebp ebx esi edi`. O `esp-ebp` mostra a deriva de um `nargs` errado (foi como os 12 bytes apareceram). |
| `CSCCHK=<lo>,<hi>` (+`CSCCHK_MAX`) | `dispatch.c` | "quem perdeu o callee-saved": grava `(site,ebx,esi,edi)` em cada chamada indireta cujo site está no range e compara na chamada seguinte — pega também as chamadas **diretas** (o lift as vira chamada C), porque a perda reaparece no próximo site empurrado. Não acusou nada neste caminho (é 100 % fast path) mas fica como ferramenta genérica. |

Custo quando desligadas: um `getenv` cacheado por processo e um compare por chamada.

---

## 7. Regras respeitadas

`nice -n 19` em tudo; 1 writer; `/root/bfh-recovery` e `/root/bfh-pool/projects/bfh-browser` não
tocados; `python/bf2/__init__.py` intacto (md5 `612c22961dcc64fd13ed129175d6c4f7`); sondas novas
env-gated e desligadas por padrão; baseline sem knob medido no binário final (§ topo: exit 0,
0 SIGSEGV, 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 5 UNRESOLVED, 1 bad string,
`ret=0x008ae335`). 18270/18275 de pé; **18567 ausente** (e, por construção, sempre estará em TCP —
§5.3).
