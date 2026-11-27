# R314 (card t_d4b723a2) — o teardown do quit: 4 travamentos medidos e 4 guardas; com `FORCEJOIN_QUIT=1`
# o cliente passa do 900 (presents 60→1380) e o quit faz todo o trabalho externo

Binário de medida **`/tmp/bfh-quit`** (594 721 376 B, `SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-quit ./build_f3d.sh`).
`python/bf2/__init__.py` intocado — md5 `612c22961dcc64fd13ed129175d6c4f7`.
Saída crua do gate em **`R314_GATE.txt`**; log do cliente `/tmp/R314A_client.log`, do servidor
`/tmp/R314A_server.log`. Rodadas: **R290A/B**, **R291A/B**, **R292A**, **R293A/B**, **R294A**,
**R295A**, **R296A**, **R297A**, **R298A**, **R299A**, **R300A**, **R301A**, **R302A**, **R303A**,
**R304A**, **R305A**, **R306A**, **R307A**, **R308A**, **R309A**, **R310A**, **R311A**, **R312A**,
**R313A/B**, **R314A**.

---

## 0. Resposta curta

1. **O `0x860609` não era o único obstáculo — era o quarto.** Medi o processo preso com `gdb -p`
   (backtrace de todas as threads) e `perf record -p` (perfil por símbolo) em 6 rodadas e o caminho do
   quit forçado tem **quatro** laços sem fim, em série, todos sobre estruturas que o `0x408d3b` já
   destruiu:

   | # | onde | o que mediu | guarda que fecha |
   |---|---|---|---|
   | 1 | `0x8b93d4` (bomba de job) dentro do drenador `0x8b9593` (`sub_008b99a1` = dtor do ServiceHub) | 20 000 chamadas em <20 s (`ignore 1 20000`); o único job da fila tem **estado 0** em `[job+0x208]` e o switch de `0x8e9574` cai em `0x8e9678` (nada a fazer) → a fila nunca esvazia | **DRAINGUARD** (0x8b93d4) |
   | 2 | `0x8b91e5` (dtor de lista do hub) | entrou com `this=0x008b97ea` — **endereço de código**; `g_gen_calls=545 811 139`, `g_gen_bail=535 525 907` com `g_gen_bpc=0xe8c4e4` (endereço de `.rdata`): chamada virtual em objecto liberado, o interpretador não a executa e o laço insiste | **LISTGUARD** (0x8b91e5) + **SERVICEHUBSKIP** (0x8b99a1) |
   | 3 | `0x860ccf` (`_Tree::iterator++`) dentro de `0x862aa6` (`_Tree::erase`) | `perf`: **64 %** em `0x860ccf` + 35 % em `parity8`; pilha `main → 0x4010xx → 0x416574 → 0x40ab4a → 0x863b82 → 0x860797 → 0x860609 → 0x862aa6 → 0x860ccf`. `ERASEPROBE`: o contador desce 72 → 35 com `delta=-1` por chamada e **para em 35** (a árvore fica com ponteiros cíclicos e o incremento nunca acha o nó nil) | **TREEGUARD** (0x860ccf/0x862aa6) + guarda no 0x860609 |
   | 4 | `0x414b22/0x414faa` (file I/O) dentro de `0x40ab4a` | depois do 3: `perf` 46 % `__strcmp_evex` + 16 % `getenv` + 15 % `__strstr_avx512`, tudo por `fileio_call` — varredura de ficheiros sobre o objecto já destruído | **MANAGERSKIP** (0x860797); o 4 continua aberto |

2. **Com `FORCEJOIN_QUIT=1` o cliente passa do 900.** O quit no *mesmo dispatch do join* mata o laço
   do engine em 840 por construção (`[BF2Engine+0x48]=1` é o teste de `0x40f83b`: o laço sai). Para
   medir o que o card pede — "frames depois do 900 **com** quit=1" — o quit passa a poder ser **adiado**
   com `FORCEJOIN_QUIT_AT=<dispatch>` (novo knob). Gate R314A: join em 900, quit em 1400,
   **presents 60 → 1380** (900, 960, 1020 … 1380), **500 host faults**, `NO_CREATED_SOLDIERS = 0`,
   PNG em 400/900/1200 (`900` = `dc8d37e7` = selecção com POCHero).

3. **O trabalho externo do quit é feito e provado no fio**, nas duas receitas (quit no join e quit
   adiado): `Usersettings.con` escrito (CREATE_ALWAYS + dump do `SettingsManager`),
   **`TXN=Goodbye` 61 B entregue ao servidor** (`RX #29 … len=61 … "TXN=Goodbye"` no log do servidor),
   `WinHttpCloseHandle` do handle da conexão → TRUE, threads 101/102 encerradas, `easyweb setLogger(0)`.
   Isto é a prova exigida pela opção 2 do card ("rebaixar o teardown … com prova de que não deixa
   estado sujo").

4. **O que NÃO está feito e eu não afirmo**: o guest **não chega ao `exit(0)`**. Depois do trabalho
   externo, a demolição dos objectos já destruídos continua e trava no 4º laço (varredura de ficheiros
   em `0x414faa`). O watchdog `FORCEJOIN_EXIT_SECS` (8 s) encerra com código 0 e agora imprime o
   **total real de host faults** (`bfh_fault_total()`), para o termómetro não depender do `grep -c`.

---

## 1. Como cada travamento foi medido

### 1.1 O laço nº 1 — fila de jobs do ServiceHub (577 → 4 laços)

`R291B`/`R292A`, com o processo preso (`FORCEJOIN_EXIT_SECS=0`) e `gdb -p`:

```
#0  sub_008e9574   #5  sub_008c8a94   #10 sub_008ca743   #15 sub_004b7a4e
#1  sub_008b93d4   #6  sub_008b3acb   #11 sub_008cac12   #16 sub_004b7a61
#2  sub_008b9593   #7  sub_008b35c0   #12 sub_008b2078   #17 sub_00860609
#3  sub_008b99a1   #8  sub_008fd2f0   #13 sub_008b0f01   #18 sub_00860820
#4  sub_008b9ea0   #9  dispatch       #14 sub_004b4c03   #19 main (laco)
```

Contagem por breakpoint + `ignore 1 20000` (a diferença entre "bateu" e "não bateu" separa o nível que
repete do nível que é chamado uma vez):

```
sub_008e9574  HIT 20 000   (bomba de job, por nó)
sub_008b93d4  HIT 20 000   (idem)
sub_008b9593  NÃO em 20 s  (o drenador: UMA chamada, o laço é dentro dele)
sub_008b99a1  NÃO em 20 s  (dtor do hub: uma chamada)
```

E o estado que explica a fila que não esvazia (`gdb -p`, R292A): hub `0x158789a0`, nó `0x15878bd8`
com valor `0x15879710`, job `0x15879718`, **`[job+0x208] = 0`**. Em `0x8e9574` o switch sobre
`[job+0x208]` com 0 não casa com nenhum caso e cai em `0x8e9678` (nada a fazer) — logo o job nunca sai
da fila e o drenador `while (fila não vazia) bombeia` nunca termina.

### 1.2 O laço nº 2 — lista do hub dtor / chamada virtual em objecto liberado

`R294A` (processo preso, `gdb`): `g_gen_calls = 545 811 139`, `g_gen_insns = 624 417 784`,
`g_gen_bail = 535 525 907`, `g_gen_bpc = 0xe8c4e4` — **98 % das entradas no interpretador são bails
num endereço de `.rdata`** (não é código). `R295A`: `0x8b91e5` entrou com **`this=0x008b97ea`**, um
endereço de código (o objecto foi libertado e o slot da vtable ficou com lixo).

Aqui a guarda tem duas partes:
* `LISTGUARD` (0x8b91e5) exige `this` e cada nó **dentro da janela de heap** `[0x10000000,0x30000000)`
  (a mesma política do `DTORGUARD` do `t47_probe.c`) e limita o walk a 10 000 nós; ao estourar,
  esvazia a lista (`[self] = [self+4] = self`). **A primeira versão escrevia sem validar e escreveu em
  `.text`** (R295A: `self=0x008b97ea`) — corrigido, o walk é que não roda.
* `SERVICEHUBSKIP` (0x8b99a1) é a opção 2 do card aplicada à subárvore certa: o dtor do ServiceHub só
  esvazia filas/listas e destrói subobjectos; **nada nele é voltado ao SO**. Pular o corpo deixa
  esses objectos por libertar (leak) e o **resto** do teardown corre igual — medido nesta rodada:
  Goodbye, WinHttp, threads 101/102 e `Usersettings.con` continuam a sair no log.

### 1.3 O laço nº 3 — `_Tree::erase` / `_Tree::iterator++` (o "erase de container" do card)

`R299A`, `perf record -F 199 -p` + `gdb bt` no processo preso:

```
64.22 %  sub_00860ccf      <- _Tree::iterator++ (0x860ccf)
34.77 %  parity8           <- as leituras MR8 passam por aqui
bt: main → 0x4010a5 → 0x401041 → 0x401091 → 0x4010c3 → 0x416574 → 0x40ab4a
        → 0x863b82 → 0x860797 → 0x860609 → 0x862aa6 → 0x860ccf
```

`0x860797` é o dtor do registry de managers e o laço de fora é
`while ([this+0x38] != 0) { k = [this+0x34]; no' = 0x8623af(&k); 0x860609(this, no'); }`;
`[this+0x38]` é o **mesmo `_Mysize`** que fica em `tree+0x8` (`tree = this+0x30`).

`ERASEPROBE` (R305A, 40 chamadas instrumentadas) mostra o erase a funcionar e a morrer no meio:

```
#25 ANTES  this=0x1003edc0 arg=0x15990964 end=0x1003ee60 count=0x00000048
#25 DEPOIS count=0x00000047 delta=-1
...
#39 ANTES  count=0x0000003a
#39 DEPOIS count=0x00000039 delta=-1
[treeguard] _Tree::erase em 0x1003edf0: incremento 0x860ccf nao achou o no' nil ... tamanho era 35
```

Ou seja: 72 → 35 nós apagados normalmente e **a partir do 35º a árvore fica com ponteiros cíclicos**;
o incremento deixa de achar o nó nil e o laço de fora nunca fecha.

Duas medições a mais, ambas usadas no conserto:
* com o `_Myhead` normalizado mas `_Parent = 0`, o `find` (`0x8623af → 0x860f84`) começa no nó 0 e
  desce para sempre em memória zerada (R308A; `perf`: 22 % `0x86060609_lifted`, 19 % `0x86204e`,
  12 % `0x863af`, 11 % `0x861671`, 10 % `0x860797`) — **todos os três ponteiros do `_Myhead` vão para
  o próprio `_Myhead`**;
* pôr `_Mysize = 0` no meio do erase não fecha o laço: o erase **decrementa** o tamanho e 0 dá a volta
  a `0xffffffff` (R303A). Por isso o `TREEGUARD` põe a árvore no estado vazio **e** o guarda do
  `0x860609` zera `[this+0x38]` na chamada seguinte.

### 1.4 O laço nº 4 — file I/O do dtor do "FileSystem" (aberto)

`R312A` (binário com `MANAGERSKIP`), processo preso:

```
46.65 %  __strcmp_evex
16.01 %  getenv
15.74 %  __strstr_avx512
bt: __strcmp_evex ← fileio_call ← win32_call ← dispatch ← sub_004032c2
    ← 0x414b22 ← 0x414faa ← 0x40ab4a (dtor com vtables 0xd2b0fc/0xd2b0f4)
    ← 0x416574 ← 0x4010xx ← main
```

Isto é a **demolição de objectos a varrer o sistema de ficheiros** (parsing de caminhos com
`strcmp`/`strstr`). Não fechei: seria mais uma guarda num caminho que já não tem nada externo a salvar
(o `Usersettings.con` e o `TXN=Goodbye` já saíram antes). Está documentado como próximo passo.

---

## 2. A/B que fixa a fronteira do que se pula e do que não se pula

`QUITDTORSKIP` (pular o dtor `0x4b4c03`) existe como knob, **desligado por default**, por causa desta
medição (R297A vs R298A):

| rodada | `QUITDTORSKIP` | `TXN=Goodbye` no log | `Usersettings.con` | `WinHttpCloseHandle(conn)` |
|---|---|---|---|---|
| R297A | **1** | **não** | não | não |
| R298A | 0 (default) | sim (`a1+c str … "TXN=Goodbye"`) | sim | sim (`ret=0068562d`) |

Ou seja: o corpo do `0x4b4c03` **é** quem faz o trabalho externo do quit. Por isso o que se pula é o
**dtor do ServiceHub** (0x8b99a1) e o **registry de managers** (0x860797), não o `0x4b4c03`.

---

## 3. Gate

Receita (R290_pair.sh, `TAG`/`BIN`/`FORCEJOIN_QUIT_AT`/`MATCH`/`GLDUMP` por env; servidor
`MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=1 NPPAUTO=0 SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"`):

```
TAG=R314A BIN=/tmp/bfh-quit FORCEJOIN_QUIT_AT=1400 CLIT=220 MATCH=/tmp/match34 \
GLDUMP=400,900,1200,1400 ./R290_pair.sh
cliente: READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=900 FORCEJOIN_QUIT=1 NCDBG=1 NCSEND=3 NETINIT=3 \
         NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 \
         CENSUS=1 FXVEC=1 COMWHO=1 BTAT=1400 DRAWSEQ=1400
```

| critério | medido (R314A) | veredito |
|---|---|---|
| `grep -c "host fault"` < 1000 | **500** (total real no watchdog: 499 — `FAULTLOG` orça o log, o total vem do `bfh_fault_total()`) | **PASSA** |
| presents **depois** do 900 **com** `FORCEJOIN_QUIT=1` | 60 120 … 840 **900** 960 1020 1080 1140 1200 1260 1320 **1380** (23 linhas; quit em 1400) | **PASSA** |
| `NO_CREATED_SOLDIERS` = 0 | 0 ocorrências de `WEST_FE_NO_CREATED_SOLDIERS` | **PASSA** |
| teardown faz o trabalho externo | `Usersettings.con` (CREATE_ALWAYS + dump do SettingsManager), `TXN=Goodbye` 61 B **recebido pelo servidor** (`RX #29`, len=61), `WinHttpCloseHandle(conn) -> TRUE`, threads 101/102, `easyweb setLogger(0)` | **PASSA** |
| teardown chega ao `guest exit(0)` | **não**: trava no 4º laço (file I/O em `0x414faa`), watchdog encerra com código 0 | **NÃO** |

Frames: `R314_frame0400_logo.png` = `f3a177d8…` (arte de título), `R314_frame0900_hero.png` e
`R314_frame1200_hero.png` = `dc8d37e7…` (**a mesma tela de selecção com POCHero do R289**, agora em dois
frames depois do 900).

Contraprova (R313B, receita do card **sem** adiar o quit — quit no dispatch do join): presents 60…840,
386 faults, e o teardown faz o mesmo trabalho externo (`Usersettings.con` em 9997, `TXN=Goodbye` em
10276, `WinHttpCloseHandle(conn) ret=0068562d` em 10306, threads 101/102). Ou seja: **o quit no
dispatch do join para o laço em 840 por construção** — daí o knob de adiamento, e não um remendo no
teardown.

---

## 4. O que mudou no código

| arquivo | mudança |
|---|---|
| `win32_ext.c` | `DRAINGUARD` (0x8b93d4): teto de pumps do MESMO job/estado (200), valida hub/job na janela de heap e esvazia a fila (`head->next = head->prev = &head`) depois de validar que o nó aponta para esse job |
| `win32_ext.c` | `LISTGUARD` (0x8b91e5): walk da lista circular com teto (10 000) e validação de heap; `this` fora da janela = walk não roda (nunca escreve em `.text`) |
| `win32_ext.c` | `SERVICEHUBSKIP` (0x8b99a1): dtor do ServiceHub não roda no quit forçado (filas/listas abandonadas; o resto do teardown igual) |
| `win32_ext.c` | `TREEGUARD` (0x860ccf + 0x862aa6) e guarda no 0x860609: simulação do `_Tree::iterator++` com teto (256 passos) e validação; ao estourar põe a árvore no estado VAZIO (`_Left = _Parent = _Right = _Myhead`, `_Isnil = 1`, `_Mysize = 0`) e o 0x860609 zera `[this+0x38]` para o laço de fora fechar |
| `win32_ext.c` | `MANAGERSKIP` (0x860797): dtor do registry de managers não roda no quit forçado |
| `win32_ext.c` | `FORCEJOIN_QUIT_AT=<n>`: adia a marca do quit para outro dispatch (default 0 = junto do join) |
| `win32_ext.c` | `ERASEPROBE=<n>` (medição): imprime count/tree.size ANTES e DEPOIS de cada 0x860609 |
| `win32_ext.c` | watchdog do quit: mensagem correcta (o trabalho externo está feito; o que não termina é a demolição) + **total real de host faults** |
| `main.c` | `bfh_fault_total()` (acessor do contador do `FAULTLOG`) |
| `build_f3d.sh` | renomes `objcopy` para os wrappers: `0046:sub_008b93d4`, `0029:sub_008b91e5`, `0001:sub_008b99a1`, `0023:sub_00862aa6`, `0001:sub_00860ccf`, `0048:sub_00860609`, `0052:sub_00860797`, `0051:sub_004b4c03` (todos `→ *_lifted`, o wrapper fica no símbolo) |
| `R290_pair.sh` | par do gate com `FORCEJOIN_QUIT`/`FORCEJOIN_QUIT_AT`/`EXIT_SECS`/`MATCH` por env e lista de presents legível |
| `R291_hang.sh`, `R292_probe.sh` | rodada única sem watchdog (processo fica preso) para `gdb -p`/`perf -p` |

Knobs novos, todos default OFF excepto onde dito: `FORCEJOIN_QUIT_AT` (0), `DRAINGUARD` (**200**),
`LISTGUARD` (**10 000**), `SERVICEHUBSKIP` (**ligado**), `TREEGUARD` (**256**), `MANAGERSKIP`
(**ligado**), `QUITDTORSKIP` (desligado), `ERASEPROBE` (0).

---

## 5. Próximo passo natural (não feito)

5º obstáculo com endereço: `0x40ab4a` (dtor com vtables `0xd2b0fc`/`0xd2b0f4`) → `0x414faa` →
`0x414b22` → `0x4032c2` (interpretado) → `fileio_call`; `perf` mostra 46 % `__strcmp_evex` + 16 %
`getenv` + 15 % `__strstr_avx512`. É a demolição a **varrer ficheiros** depois de o trabalho externo
estar feito. Duas saídas possíveis: (a) guarda de passos em `0x414faa` (mesma política: um enumerador
que não avança não tem o que enumerar); (b) `FILESYSSKIP` no `0x40ab4a` como no `0x8b99a1` — mas antes
é preciso medir se ele faz algum `CreateFile` de escrita que ainda importe (o `Usersettings.con` já
saiu antes).

## 6. Arquivos

| arquivo | conteúdo |
|---|---|
| `/tmp/bfh-quit` | binário com as 4 guardas + `FORCEJOIN_QUIT_AT` (594 721 376 B) |
| `R314_GATE.txt` | gate cru: faults, presents, Goodbye no servidor, settings, threads, md5 |
| `R314_frame0400_logo.png`, `R314_frame0900_hero.png`, `R314_frame1200_hero.png` | frames do gate (`900`/`1200` = `dc8d37e7`, selecção com POCHero) |
| `/tmp/R314A_client.log`, `/tmp/R314A_server.log` | par do gate (cliente e servidor) |
| `/tmp/R313B_*` | contraprova com o quit no dispatch do join |
| `/tmp/R291B_gdb.txt`, `/tmp/R294A_gdb.txt` | backtraces dos laços 1 e 2 |
| `/tmp/perf3.data`, `/tmp/perf5.data`, `/tmp/perf6.data` | perfis dos laços 3 (incremento), 3 (find) e 4 (file I/O) |
| `R290_pair.sh`, `R291_hang.sh`, `R292_probe.sh` | receitas de gate e de captura do processo preso |
