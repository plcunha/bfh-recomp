# R316 (card t_d4b723a2) — o teardown do quit **termina**: 5 laços medidos, 5 guardas, `guest exit(0)` com
# `FORCEJOIN_QUIT=1`, presents 60→1380, 525 host faults

Binário de medida **`/tmp/bfh-quit3`** (594 721 512 B, `SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-quit3 ./build_f3d.sh`).
`python/bf2/__init__.py` intocado — md5 `612c22961dcc64fd13ed129175d6c4f7`.
Saída crua do gate em **`R316_GATE.txt`**; logs `/tmp/R316A_client.log` (quit adiado) e
`/tmp/R316B_client.log` (quit no dispatch do join), servidores `R316A/B_server.log`.
Rodadas desta card: R290A/B, R291A/B, R292A, R293A/B, R294A, R295A, R296A, R297A, R298A, R299A, R300A,
R301A, R302A, R303A, R304A, R305A, R306A, R307A, R308A, R309A, R310A, R311A, R312A, R313A/B, R314A,
R315A/B, **R316A/B**.

---

## 0. Resposta curta

1. **O teardown agora termina.** Os dois caminhos fecham com o exit do **próprio guest**, não com o
   watchdog:

   ```
   *** guest exit(0) - exiting (ret=0x008ae335)
   *** guest terminated the process: exit code 0x00000000 (38 961 780 import calls)
   ```

   (R316A, quit adiado) e `(29 740 871 import calls)` no R316B (quit no dispatch do join).

2. **O `0x860609` não era o único obstáculo — era o terceiro de cinco.** Medi o processo preso com
   `gdb -p` (todas as threads) e `perf record -p` (perfil por símbolo) em 8 rodadas. O caminho do quit
   forçado tem **cinco** laços sem fim em série, todos sobre estruturas que o `0x408d3b` já destruiu:

   | # | onde | como foi medido | guarda que fecha |
   |---|---|---|---|
   | 1 | `0x8b93d4` (bomba de job) no drenador `0x8b9593` ← `0x8b99a1` (dtor do ServiceHub) | 20 000 chamadas em <20 s (`ignore 1 20000`); o único job da fila tem **estado 0** em `[job+0x208]` e o switch de `0x8e9574` cai em `0x8e9678` (nada a fazer) → a fila nunca esvazia | **DRAINGUARD** |
   | 2 | `0x8b91e5` (dtor de lista do hub) | entrou com `this=0x008b97ea` (**endereço de código**); `g_gen_calls=545 811 139`, `g_gen_bail=535 525 907` em `g_gen_bpc=0xe8c4e4` (`.rdata`): chamada virtual em objecto liberado | **LISTGUARD** + **SERVICEHUBSKIP** |
   | 3 | `0x860ccf` (`_Tree::iterator++`) em `0x862aa6` (`_Tree::erase`) ← `0x860609` ← `0x860797` | `perf`: **64 %** `0x860ccf` + 35 % `parity8`; `ERASEPROBE`: contador desce 72 → 35 com `delta=-1` e **para em 35** (árvore com ponteiros cíclicos) | **TREEGUARD** + guarda no 0x860609 + **MANAGERSKIP** |
   | 4 | `0x414b22` (`_List::_Tidy`) ← `0x414faa` ← `0x40ab4a` (file I/O por nó) | `perf`: 50 % `__strcmp_evex` + 17 % `getenv` + 12 % `__strstr_avx512`; **3+ minutos** sem uma linha nova (R315B) | **LISTGUARD2** |
   | 5 | `0x4032c2` (interpretado) por nó, com `this` de lixo | a lista do `_Tidy` só existe se o objecto existir: no R315B `self=0x00863c92` (código) — o `tidy` corria sobre lixo e cada nó fazia file I/O | **LISTGUARD2** (janela de heap) |

3. **Gate (R316A, quit ADIADO para 1400 com `FORCEJOIN_QUIT_AT`)** — apresenta **depois do 900 com
   `FORCEJOIN_QUIT=1`** e o teardown fecha sozinho:

   | critério | medido | veredito |
   |---|---|---|
   | `grep -c "host fault"` < 1000 | **525** | **PASSA** |
   | presents depois do 900 com quit=1 | 60 120 … 840 **900** 960 1020 1080 1140 1200 1260 1320 **1380** | **PASSA** |
   | `NO_CREATED_SOLDIERS` = 0 | 0 | **PASSA** |
   | teardown termina | `*** guest exit(0) … exit code 0x00000000` | **PASSA** |
   | trabalho externo do quit | `Usersettings.con` (CREATE_ALWAYS + dump do SettingsManager), `TXN=Goodbye` 61 B **recebido pelo servidor** (`RX #29 len=61`), `conn broken`, threads 101/102, `easyweb setLogger(0)` | **PASSA** |

4. **Porque o quit tem de ser adiado para medir "frames depois do 900".** `[BF2Engine+0x48]=1` é o
   teste de `0x40f83b`: o laço do engine **sai** no dispatch em que a marca é posta. Com o quit no
   mesmo dispatch do join (receita original do card, R316B) o run termina em **840 presents** — e o
   teardown **também termina** (`guest exit(0)`, 387 faults). O knob `FORCEJOIN_QUIT_AT=<n>` adia só a
   marca; o join continua em `FORCEJOIN_AT=900`. Não é remendo no teardown: é o que permite observar
   frames 900…1380 *e* o quit na mesma rodada.

---

## 1. Os cinco laços, com a medição que os identifica

### 1.1 Laço 1 — fila de jobs do ServiceHub

`R291B`/`R292A` com o processo preso (`FORCEJOIN_EXIT_SECS=0`) e `gdb -p`:

```
#0  sub_008e9574   #5  sub_008c8a94   #10 sub_008ca743   #15 sub_004b7a4e
#1  sub_008b93d4   #6  sub_008b3acb   #11 sub_008cac12   #16 sub_004b7a61
#2  sub_008b9593   #7  sub_008b35c0   #12 sub_008b2078   #17 sub_00860609
#3  sub_008b99a1   #8  sub_008fd2f0   #13 sub_008b0f01   #18 sub_00860820
#4  sub_008b9ea0   #9  dispatch       #14 sub_004b4c03   #19 main (laço)
```

Contagem por breakpoint + `ignore 1 20000` separa o nível que repete do que é chamado uma vez:

```
sub_008e9574  HIT 20 000   (bomba de job, uma por nó)
sub_008b93d4  HIT 20 000
sub_008b9593  NÃO em 20 s  (o drenador: UMA chamada; o laço é dentro dele)
sub_008b99a1  NÃO em 20 s  (dtor do hub: uma chamada)
```

Estado que explica a fila que não esvazia (R292A): hub `0x158789a0`, nó `0x15878bd8` → valor
`0x15879710`, job `0x15879718`, **`[job+0x208] = 0`**; em `0x8e9574` o switch sobre `[job+0x208]` com 0
não casa com nenhum caso e cai em `0x8e9678` (nada a fazer).

### 1.2 Laço 2 — lista do hub dtor, chamada virtual em objecto liberado

`R294A`: `g_gen_calls=545 811 139`, `g_gen_insns=624 417 784`, `g_gen_bail=535 525 907`,
`g_gen_bpc=0xe8c4e4` — **98 % das entradas no interpretador são bails num endereço de `.rdata`**.
`R295A`: `0x8b91e5` entrou com **`this=0x008b97ea`** (código).

* `LISTGUARD` exige `this` e cada nó na janela de heap `[0x10000000,0x30000000)` (mesma política do
  `DTORGUARD` do `t47_probe.c`) e limita o walk a 10 000 nós. **A primeira versão escrevia sem validar
  e escreveu em `.text`** (R295A) — corrigido: walk não roda.
* `SERVICEHUBSKIP` (0x8b99a1) é a opção 2 do card na subárvore certa: o dtor do ServiceHub só esvazia
  filas/listas e destrói subobjectos, **nada nele é voltado ao SO**. Pular deixa esses objectos por
  libertar (leak) e o resto do teardown corre igual (Goodbye, WinHttp, threads, settings).

### 1.3 Laço 3 — `_Tree::erase` / `_Tree::iterator++` (o "erase de container" do card)

`R299A`, `perf -F 199 -p` + `gdb bt`:

```
64.22 %  sub_00860ccf   (_Tree::iterator++)
34.77 %  parity8        (as leituras MR8 passam aqui)
bt: main → 0x4010a5 → 0x401041 → 0x401091 → 0x4010c3 → 0x416574 → 0x40ab4a
        → 0x863b82 → 0x860797 → 0x860609 → 0x862aa6 → 0x860ccf
```

`0x860797` é o dtor do registry de managers; o laço de fora é
`while ([this+0x38] != 0) { k = [this+0x34]; no' = 0x8623af(&k); 0x860609(this, no'); }` e
`[this+0x38]` é o **mesmo `_Mysize`** de `tree+0x8` (`tree = this+0x30`).

`ERASEPROBE` (R305A) mostra o erase a funcionar e a morrer no meio:

```
#25 ANTES this=0x1003edc0 count=0x00000048   #25 DEPOIS count=0x00000047 delta=-1
...
#39 ANTES count=0x0000003a                   #39 DEPOIS count=0x00000039 delta=-1
[treeguard] incremento 0x860ccf nao achou o no' nil ... tamanho era 35
```

72 → 35 nós apagados e depois a árvore fica com ponteiros cíclicos. Duas medições usadas no conserto:

* com o `_Myhead` normalizado mas `_Parent = 0`, o `find` (`0x8623af → 0x860f84`) começa no nó 0 e
  desce para sempre em memória zerada (R308A) → **os três ponteiros do `_Myhead` para o próprio
  `_Myhead`**;
* pôr `_Mysize = 0` no meio do erase não fecha o laço: o erase **decrementa** e 0 dá a volta a
  `0xffffffff` (R303A) → o `TREEGUARD` põe a árvore vazia **e** o guarda do `0x860609` zera
  `[this+0x38]` na chamada seguinte;
* `MANAGERSKIP` (0x860797) fecha o resto: o próprio engine já disse que estes objectos não foram
  limpos (`Error: Service #N / Manager #N not cleaned up properly!!`).

### 1.4 Laços 4 e 5 — `_List::_Tidy` do dtor `0x40ab4a` (file I/O) e o `this` de lixo

`R312A`/`R315B` com o processo preso:

```
49.67 %  __strcmp_evex      bt: __strcmp_evex ← fileio_call ← win32_call ← dispatch
17.25 %  getenv                 ← 0x4032c2 ← 0x414b22_lifted ← 0x414b22 ← 0x414faa
12.15 %  __strstr_avx512        ← 0x40ab4a (dtor, vtables 0xd2b0fc/0xd2b0f4) ← 0x416574 ← 0x4010xx
```

`0x414b22` é `_List::_Tidy()`:

```
head = [this+4]; first = [head]; [head] = head; [head+4] = head; [this+8] = 0;
while (node != head) { next = [node]; dtor(node,0); free(node); node = next; }
```

e o dtor de cada nó faz file I/O — daí `strcmp`/`strstr` sobre caminhos de lixo. Duas guardas:
teto de nós (`LISTGUARD2`, 2000) e **`this` fora da janela de heap → o tidy não roda** (medido no
R315B: `self=0x00863c92`, código). Foi esta segunda que fechou: no R316A/R316B a linha
`[listguard2] … tidy NAO roda` é imediatamente seguida de `*** guest exit(0)`.

---

## 2. A/B que fixa a fronteira do que se pula

`QUITDTORSKIP` (pular o dtor `0x4b4c03`) existe como knob, **desligado por default**, por causa desta
medição:

| rodada | `QUITDTORSKIP` | `TXN=Goodbye` no log | `Usersettings.con` | `WinHttpCloseHandle(conn)` |
|---|---|---|---|---|
| R297A | **1** | **não** | não | não |
| R298A | 0 (default) | sim | sim | sim (`ret=0068562d`) |

O corpo do `0x4b4c03` **é** quem faz o trabalho externo do quit. Por isso o que se pula é o **dtor do
ServiceHub** (0x8b99a1) e o **registry de managers** (0x860797), nunca o `0x4b4c03`.

---

## 3. Gate e contraprova

Receita (R290_pair.sh; servidor `MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=1 NPPAUTO=0
SCRIPT="0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"`):

```
# R316A — quit ADIADO: é esta a rodada que mostra frames depois do 900 com quit=1
TAG=R316A BIN=/tmp/bfh-quit3 FORCEJOIN_QUIT_AT=1400 CLIT=260 MATCH=/tmp/match36 \
GLDUMP=400,900,1200,1400 ./R290_pair.sh
cliente: READNAMEFIX=1 FORCEJOIN=1 FORCEJOIN_AT=900 FORCEJOIN_QUIT=1 NCDBG=1 NCSEND=3 NETINIT=3 \
         NETCONN=8 NETOPIMPL=9 NETOPIMPL_TXN=9 NETTRANSPORT=1 MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 \
         CENSUS=1 FXVEC=1 COMWHO=1 BTAT=1400 DRAWSEQ=1400

# R316B — receita original do card (quit no dispatch do join)
TAG=R316B BIN=/tmp/bfh-quit3 FORCEJOIN_QUIT_AT=0 CLIT=200 MATCH=/tmp/match37 GLDUMP=400 ./R290_pair.sh
```

| | R316A (quit adiado p/ 1400) | R316B (quit no join, 900) |
|---|---|---|
| presents | 60 120 180 240 300 360 420 480 540 600 660 720 780 840 **900 960 1020 1080 1140 1200 1260 1320 1380** | 60 … **840** |
| host faults (`grep -c`) | **525** | **387** |
| `NO_CREATED_SOLDIERS` | 0 | 0 |
| teardown | `*** guest exit(0) - exiting (ret=0x008ae335)` / `exit code 0x00000000` | idem |
| `TXN=Goodbye` no servidor | `RX #29 len=61` | `RX #29 len=61` |
| `Usersettings.con` | linha 10605 (CREATE_ALWAYS) | linha 9997 |
| threads 101/102 | 10848/10849 encerradas | encerradas |
| `WinHttpCloseHandle(conn)` | `conn broken` (handle já fechado antes) | `ret=0068562d` na linha 10306 |
| PNGs | 400 `f3a177d8`, 900 `dc8d37e7`, 1200 `dc8d37e7` | 400 `f3a177d8` |

`dc8d37e7` é a **mesma tela de selecção com POCHero** do R289 — agora em dois frames depois do 900.

Leitura honesta do par: com o quit no dispatch do join o laço do engine sai em 840 (é o teste de
`0x40f83b`), portanto "presents depois do 900" não é observável nessa receita — o que **é** observável
(e agora passa) é que o teardown **termina** com `guest exit(0)` e 387 faults. Com a marca adiada, as
duas coisas aparecem na mesma rodada.

---

## 4. O que mudou no código

| arquivo | mudança |
|---|---|
| `win32_ext.c` | `DRAINGUARD` (0x8b93d4): teto de pumps do MESMO job/estado (200), valida hub/job na janela de heap, esvazia a fila (`head->next = head->prev = &head`) depois de validar que o nó aponta para esse job |
| `win32_ext.c` | `LISTGUARD` (0x8b91e5): walk com teto (10 000) e validação de heap; `this` fora da janela = walk não roda (não escreve em `.text`) |
| `win32_ext.c` | `SERVICEHUBSKIP` (0x8b99a1): dtor do ServiceHub não roda no quit forçado |
| `win32_ext.c` | `TREEGUARD` (0x860ccf + 0x862aa6) e guarda no 0x860609: simulação do `iterator++` com teto (256) e validação; ao estourar põe a árvore no estado VAZIO (`_Left = _Parent = _Right = _Myhead`, `_Isnil = 1`, `_Mysize = 0`) e o 0x860609 zera `[this+0x38]` |
| `win32_ext.c` | `MANAGERSKIP` (0x860797): dtor do registry de managers não roda no quit forçado |
| `win32_ext.c` | `LISTGUARD2` (0x414b22): `_List::_Tidy` com teto (2000), validação de heap e **`this` fora da janela = tidy não roda** |
| `win32_ext.c` | `FORCEJOIN_QUIT_AT=<n>`: adia a marca do quit (default 0 = junto do join) |
| `win32_ext.c` | `ERASEPROBE=<n>` (medição): count/tree.size antes e depois de cada 0x860609 |
| `win32_ext.c` | watchdog do quit: mensagem correcta (trabalho externo feito; o que falha é a demolição) + **total real de host faults** |
| `main.c` | `bfh_fault_total()` — acessor do contador do `FAULTLOG` (o `grep -c` vê só as linhas impressas) |
| `build_f3d.sh` | renomes `objcopy` (`→ *_lifted`, wrapper fica no símbolo): `0046:sub_008b93d4`, `0029:sub_008b91e5`, `0001:sub_008b99a1`, `0023:sub_00862aa6`, `0001:sub_00860ccf`, `0048:sub_00860609`, `0052:sub_00860797`, `0005:sub_00414b22`, `0051:sub_004b4c03` |
| `R290_pair.sh`, `R291_hang.sh`, `R292_probe.sh`, `R315_long.sh` | gate parametrizado (`FORCEJOIN_QUIT_AT`, `MATCH`, `GLDUMP`, `EXIT_SECS`) e captura do processo preso para `gdb`/`perf` |

Knobs novos (default): `FORCEJOIN_QUIT_AT` (0), `DRAINGUARD` (**200**), `LISTGUARD` (**10 000**),
`SERVICEHUBSKIP` (**ligado**), `TREEGUARD` (**256**), `MANAGERSKIP` (**ligado**),
`LISTGUARD2` (**2 000**), `QUITDTORSKIP` (desligado), `ERASEPROBE` (0). Todos gated em
`g_fj_quit_marked` — o caminho normal (quit=0) não muda.

---

## 5. O que fica aberto / o que eu NÃO afirmo

* O teardown **demole menos** do que demoliria num quit limpo: o ServiceHub, o registry de managers e
  as listas do `_Tidy` ficam por libertar (leak de memória no fim do processo) e o nó corrente de cada
  estrutura pode ficar pendurado. Não há estado externo nesses objectos — o que havia para salvar
  (`Usersettings.con`, `PersistentStorage.dat`) e para fechar (socket/`TXN=Goodbye`, WinHttp, threads,
  easyweb) foi feito e está no log e no pcap do servidor.
* O engine **reclama** disso na saída: `Error: Service #N / Manager #N not cleaned up properly!!`
  (17 linhas). É a consequência visível de `SERVICEHUBSKIP`/`MANAGERSKIP` — está no log, não escondida.
* Não medi o mundo/`FORCELEVEL`: o run continua a terminar na selecção de herói (`dc8d37e7`), sem
  `SetTransform(PROJECTION)`. Esse é o próximo card natural, não este.

## 6. Arquivos

| arquivo | conteúdo |
|---|---|
| `/tmp/bfh-quit3` | binário com as 5 guardas + `FORCEJOIN_QUIT_AT` (594 721 512 B) |
| `R316_GATE.txt` | gate cru: faults, presents, exit do guest, Goodbye no servidor, settings, threads, md5 |
| `R316_frame0400_logo.png`, `R316_frame0900_hero.png`, `R316_frame1200_hero.png` | frames do gate (`900`/`1200` = `dc8d37e7`) |
| `/tmp/R316A_client.log`, `/tmp/R316A_server.log` | par do gate com quit adiado |
| `/tmp/R316B_client.log`, `/tmp/R316B_server.log` | par com o quit no dispatch do join |
| `/tmp/R291B_gdb.txt`, `/tmp/R294A_gdb.txt` | backtraces dos laços 1 e 2 |
| `/tmp/perf3.data`, `/tmp/perf5.data`, `/tmp/perf6.data`, `/tmp/perf8.data` | perfis dos laços 3 (incremento), 3 (find), 4 e 5 |
| `R290_pair.sh`, `R291_hang.sh`, `R292_probe.sh`, `R315_long.sh` | receitas de gate e de captura do processo preso |
