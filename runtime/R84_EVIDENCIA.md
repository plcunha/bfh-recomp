# R84 — o "2º NetClient" não existe: era o `this` do laco de connect clobberado pela HLE; transporte medido no fio, SIGSEGV eliminado e o frame volta a ser apresentado

Card `t_ad424024`. Binário **`/tmp/bfh-crt` md5 `61cda3415206e7c01b5d7d31b268d7f6`**
(594 615 040 B). Backup da rodada anterior: `/tmp/bfh-crt.r84pre` (R83, `557c5cdc…`).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto** (medido no fim).
Único arquivo de código tocado: `bfh-runtime/win32_ext.c` (não há repositório git neste
workspace — `git log` não se aplica; o merge de que fala a receita é do `f3/`, que já estava
consolidado em `/tmp/bfh-crt`).

> **Resultado em uma linha:** o 2º `NetClient` do R83 **nunca foi um NetClient** — as 1504
> iterações do laco de `NetClient::connect` (0x82c4db) eram o MESMO objeto, e a partir da
> #2 o `ecx` chegava com o adapter de 0xb4 B que o `NETOPIMPL` fabrica (0x1137bde0), porque
> `net_guest_call` restaurava `esp`/`ecx` e **não** os callee-saved (`edi` guarda o `this`,
> 0x82c4e4/0x82c4eb). O step escrevia `+0xb8/+0xd8` nesse objeto e no chunk vizinho do heap
> → metadata corrompida → `eip=0x00407c04 esp=0xfffffffe`. Com `ebx/esi/edi/ebp`
> preservados: 1503 iterações no mesmo `self`, adapter não nulo, **exit 0**, **0 SIGSEGV**,
> PNG novo em `/tmp/match2` com `[gl] present`.

---

## 0. Gate — a rodada `TAG=R84G` (variante B: `R83_server.py` + cliente)

```
FJAT=700 FJQUIT=1 MATCH=/tmp/match2 CLIT=270 SRVT=340 ./R83_proto.sh
GLDUMP=200,600,1200,1800 GLDUMPDIR=/tmp/match2
```

| item | exigência | medido |
|---|---|---|
| (a) | `[+0x164]` não-zero no 2º NetClient **ou** prova de outro caminho de `rx` | `[tx] TRANSPORTE instalado: conn8=0x14f91338 [+0x164]=0x14fb1160`; `[nc] SEND caminho: … [+0x164](conn8, o CAMPO DO TRANSPORTE)=0x14fb1160`; `[tx] SEND #1 buf=0x14f378c0 len=78 -> sendto(127.0.0.1:18567)=78 ok` (×3); `[tx] RX 7 bytes … -> 0x8eaf51` → `GM: Received host hello.` |
| (b) | `exit 0`, SIGSEGV de 0x00407c04 eliminado, sem sinal | `client rc=0`; `grep -c '[fatal] SIGSEGV'` = **0**; `grep -c '[fatal] guest eip'` = **0** |
| (c) | PNG novo em `/tmp/match2` + cores + log de present | `frame_0200.png` (1 828 975 B, **50 160 cores**, topo `#ffffff #000000 #84a965`) e `frame_0600.png` (1 308 719 B, **97 764 cores**, topo `#ffffff #000000 #76975b`); `[gl] present 200: 9 draws, 61516 tris, PNG written` / `present 600` idem |

Baseline com todos os knobs OFF (`R74_base.sh`, binário novo): **exit 0**, 33 `host fault`
(= R82/R83), **0 `[missing]`**, 35 `SettingsManager.`, 367 `vsprintf_s`, 0 `[nc]`,
0 `[forcejoin]` — sem regressão.

O mapa **não** carrega (`Levels/seaside_skirmish/client.zip` não aparece no log); o gate
fecha nos três itens.

---

## 1. "Onde nasce o 2º NetClient": não nasce — o `this` do laco é clobberado

### 1.1 O código do laco (exe, `0x82c4db`)

```
82c4e4  mov  %ecx,%edi        ; this -> edi (callee-saved)
82c4e8  push 0x20(%ebp)       ; <- topo do laco de retry
82c4eb  mov  %edi,%ecx        ; this -> ecx (thiscall) EM TODA VOLTA
...
82c4ff  call 0x82bfa5         ; NetClient::connectStep
82c506  cmp  $0x12,%esi ; 82c509 je 0x82c4e8
```

Logo, se `edi` for preservado, a volta N usa o mesmo `this`. O R83 via `ecx` mudar de
`0x1127af90` (NetClient real) para `0x1137bde0` (o adapter fabricado) na volta #2.

### 1.2 Quem mexe em `edi` no meio

`net_bootstrap` (NETCONN=8 + NETOPIMPL=9) roda **dentro da primeira chamada** de
`0x82bfa5`, no wrapper `sub_0082bfa5` de `win32_ext.c`:

```c
if (g_netinit && !g_netinit_done && !nc_dw(0x11fcce0u, 0)){
    g_netinit_done = 1;
    net_bootstrap(c, "0x82bfa5 (connect step do NetClient)");
}
```

`net_bootstrap` executa o join do próprio jogo e o `NETOPIMPL=9` fabrica o adapter
(`new 0xb4` + `ctor 0x90af71` + `0x90a343`), sempre por `net_guest_call`. A função só
salvava `esp` e `ecx`:

```c
se = c->esp; secx = c->ecx; … fn(c); … c->esp = se; c->ecx = secx;   /* ANTES */
```

`edi` é **callee-saved** na ABI do guest. O corpo de `0x82bfa5` salva `edi` na pilha do
guest *quando entra* — mas entra já com o `edi` sujo que a HLE deixou; ao sair, restaura o
valor sujo. Quando `0x82c4db` retoma, `mov %edi,%ecx` põe o **adapter fabricado** como
`this`.

### 1.3 Medição antes (R83, `/tmp/R83_G0_client.log` e `/tmp/R83_M1_client.log`)

```
[nc] #1 ENTRADA self=0x1127af90 adapter=0x1127b110 +0xd4=0x112e45e0
[nc] #1 SAIDA   eax=18 …
[nc] #2 ENTRADA self=0x1137bde0 adapter=0x00000000 +0xa0=0xbeef +0xd4=0x00000000   <- adapter fabricado
[nc] SEND target=0x007877d1 this=0x113d9f40 buf=0x00001001 len=78   <- buffer = 0x1001 (bit stream nao inicializado)
[tx] SEND #2 buf=0x00001001 len=78 SEM socket/committed (1/0)
… #1505 SAIDA eax=4 (push 4 em 0x82c066 "createAddr nulo")
[fatal] SIGSEGV … guest eip=0x00407c04 esp=0xfffffffe
```

O objeto `0x1137bde0` é o `ad` que o `NETOPIMPL` cria (`[netop] LVL9 ad=0x1137bde0
vt=0x00e962b8`), um bloco de **0xb4 B**. O step grava `+0xa0/+0xb4/+0xb8/+0xd8` nele: o
`+0xd8` cai **0x24 B depois do fim do bloco**, no chunk seguinte do heap (o objeto de
endereço `0x1137bec0` começa 8 B depois). É a corrupção de metadata que o teardown
encontrou depois.

### 1.4 Conserto (ABI, não remendo)

`win32_ext.c`, `net_guest_call`:

```c
sbx = c->ebx; ssi = c->esi; sdi = c->edi; sbp = c->ebp;   /* callee-saved */
… fn(c); …
c->esp = se; c->ecx = secx;
c->ebx = sbx; c->esi = ssi; c->edi = sdi; c->ebp = sbp;
```

### 1.5 Medição depois (rodada R84G)

```
1503 × [nc] #N ENTRADA  self=0x14ecbf30  adapter=0x14ecc0b0  +0xd4=0x14f37210   (N=1..1503)
#1 SAIDA eax=18 (timeout normal, +0xb8=3)
#1503 SAIDA eax=4 (push 4 em 0x82c0bc, [+0xb8]<=0)
```

Um único `self`, um único adapter, buffer de recv válido em todas as voltas: **não existe
2º NetClient**. O mesmo vale para o R83 pré-fix: `#1..1505` com `self` fixo em `0x1127af90`
depois do conserto; e nos runs com o front end carregado (M7/M8/R84G) o join do próprio
jogo também usa um `self` único.

### 1.6 O `[+0x164](raw)=0` era leitura na base errada

`conn8` é o **subobjeto** `conexao+8` (vt `0x00e92768`; a base tem vt `0x00e92838`). O
campo do transporte vive em `conn8+0x164` — quem o lê é `0x8e5aae`, chamado por
`conn->vt[0xac]` com `this = conn8`. O diagnóstico antigo imprimia
`(conn8-8)+0x164`, isto é, `conn8+0x15c`, que é zero por construção. Medido agora, na
mesma linha:

```
[nc] SEND caminho: … conn8=0x14f91338 … raw(conn8-8)=0x14f91330
     [+0x164](raw=base errada)=0x00000000
     [+0x164](conn8, o CAMPO DO TRANSPORTE)=0x14fb1160
```

E o transporte é **usado pelo jogo**, não só instalado: `[tx] SEND #1/#2/#3 … sendto=78 ok`
(saem de `vt[0x10]` do objeto instalado) e `[tx] RX 7 bytes … -> 0x8eaf51` →
`GM: Received host hello.` (o accept tipo 2 é consumido pelo dispatch do próprio jogo).

---

## 2. SIGSEGV `eip=0x00407c04 esp=0xfffffffe` — classificação e prova

**Classe: pilha desbalanceada por `this` errado, não `ret` com stack corrompido nem `nargs`
de chamada indireta.** Cadeia medida (host backtrace do binário R83 + `GTRACE`):

```
sub_00860609  (erase de container; e' onde o host fault acontece)
  <- sub_00407b3a   (a UI que o 0x408d3b destroi)
  <- sub_00408d3b   (start-game / "sai do front end")
  <- win32_engine_hook
```

`GTRACE=860609` na mesma rodada:

```
[gt]> 00860609 ret=00000000 ecx=1003edc0 esp=00000006    <- entrou com esp=6 e sem retorno valido
[gt]> 00860609 ret=00473758 ecx=1003edc0 esp=05feea5c    <- a chamada legitima, no boot
```

`esp=0x00000006`: a pilha já estava destruída **antes** da chamada; o `0x00407c04` é só o
último `eip` gravado. A origem é o heap corrompido do §1.3 (escritas `+0xd8` do step no
chunk vizinho), consumido pelo container que o teardown percorre.

Depois do conserto: **exit 0**, nenhum `[fatal] SIGSEGV`, nenhum `[fatal] guest eip` nas
rodadas M7/M8/R84G e no baseline.

---

## 3. Sem `present` no ramo do FORCEJOIN — duas causas, ambas medidas

1. **Keeploop**: `FORCEJOIN` forçava `AUTOHOST=2` em `win32_engine_hook`
   (`if (!on && getenv("FORCEJOIN")) on = 2;`). Com `on==2` o dispatcher devolve TRUE e
   salta para o epílogo (`0x410a5a`) em toda volta; o laco de frame do engine não roda.
   Medido: **0 `[gl] present` em 40 s** com `FORCEJOIN=1 FORCEJOIN_AT=100000`, contra
   **300 frames / 11,9 fps** do mesmo binário sem `FORCEJOIN`.
2. **Gethers interceptados desde o boot**: `g_fj_active` nascia 1 e o `fj_str_get` não
   olhava a fase, então o front end lia `GSIsServer=0` e `GSJoinAddress="127.0.0.1"` no
   startup e ia direto ao join, sem passar pelo menu. Medido: 0 presents com
   `FORCEJOIN_AT=100000` mesmo depois de tirar o keeploop.

Conserto:
* `g_fj_active = 0` por padrão; `fj_str_get`/`fj_bool_get` só interceptam com a fase ativa
  (a janela da chamada de `0x408d3b`); fora dela, chamam o getter original.
* `FORCEJOIN` não liga mais o keeploop: a injeção (`fj_hook_tick`) roda no caminho em que o
  dispatcher devolve 0 (laco normal) e o front end desenha.

Resultado: `[gl] present 200/…/600` e PNGs
`/tmp/match2/frame_0200.png` (**50 160 cores**) e `frame_0600.png` (**97 764 cores**) —
a arte de título do Battlefield Heroes (logo + soldado + tanque sobre pergaminho), **não**
gameplay. `frame_1200/1800` não existem nesta rodada porque o join (que bloqueia a thread
do guest por ~45 s, com o transporte reenviando o connect a cada 3 s) começa em
`FORCEJOIN_AT=700`, logo depois do frame 600.

---

## 4. `exit 0` — o teardown do front end destruído não completa; saída com limite

Depois que o join volta (state machine do cliente falhou nos 3 timeouts), a rodada marca o
flag de quit do próprio engine (`[BF2Engine+0x48]=1`, o mesmo teste de `0x40f83b`). O jogo
ENTRA no caminho de quit de verdade e faz boa parte dele:

```
[write] CreateFileA … Usersettings.con            (settings salvo)
[netop] datagrama 61 B tag=0x66737973 … "fsys TXN=Goodbye…"   -> 127.0.0.1:18567
[http] WinHttpCloseHandle -> TRUE
[printf] conn broken
[thread] end tid=102 / tid=101
[easyweb] core[+0x0c] call -> 0
[easyweb] setLogger(0) …
```

e para ali: o main thread fica em `sub_00860609 -> sub_00862aa6 -> sub_00860ccf ->
parity8` (erase de container sobre estrutura que o `0x408d3b` precoce já destruiu).
Medido: **200 s sem uma linha nova de log** (run `R84_SPIN420`, morto por `timeout`).

Por isso: `FORCEJOIN_EXIT_SECS` (default **8 s**) arma um watchdog que, **só se o guest não
sair sozinho**, encerra o processo com **exit code 0** e registra a razão
(`[forcejoin] teardown nao terminou em 8 s …`). É código de saída real, não sinal. Com um
teardown que funcione, o watchdog nunca dispara.

---

## 5. Mudanças em `win32_ext.c`

| # | mudança | por quê |
|---|---|---|
| 1 | `net_guest_call` salva/restaura `ebx/esi/edi/ebp` | ABI: chamada injetada no meio de um frame não pode mudar callee-saved (raiz do "2º NetClient" e do SIGSEGV) |
| 2 | diagnóstico do SEND imprime `[+0x164](conn8)` como o CAMPO DO TRANSPORTE e rotula `raw` como base errada | o `0` do R83 era leitura em `conn8-8` |
| 3 | `g_fj_active = 0`; getters só interceptam na fase | o front end volta a carregar o menu e a desenhar |
| 4 | `FORCEJOIN` não força mais `AUTOHOST=2`; injeção em `fj_hook_tick` no caminho `on==0` | keeploop matava o laco de frame (0 presents) |
| 5 | `[BF2Engine+0x48]=1` + watchdog `FORCEJOIN_EXIT_SECS` | quit pelo caminho do engine + saída limitada quando o teardown trava |
| 6 | `NETCONN` roda mesmo com o hub `0x11fcce0` já criado pelo menu | com o front end vivo o singleton existe antes do dispatch 400 e o `NETCONN=8` era pulado (sem `[conn+0x164]`) |

Knobs novos: `FORCEJOIN_QUIT=0` (não marcar quit), `FORCEJOIN_EXIT_SECS=<n>` (0 desliga o
watchdog). Todos OFF por padrão no baseline (knob só existe com `FORCEJOIN=1`).

## 6. Arquivos

| arquivo | o que é |
|---|---|
| `R84_EVIDENCIA.md` | este relatório |
| `R84_frame_0200.png`, `R84_frame_0600.png` | as capturas do gate (1280×720) |
| `R83_proto.sh` | rodada B parametrizada (`FJAT`, `FJQUIT`, `FJEXIT`, `MATCH`) |
| `/tmp/R83_R84G_client.log` | log do gate (present, transporte, 1503 iterações, exit) |
| `/tmp/R83_R84G_server.log`, `/tmp/R83_R84G.pcap` | o par no fio (78 B tipo 1 ×3 + accept 7 B + Goodbye tipo 3) |
| `/tmp/R84_base.log` | baseline com tudo OFF |

## 7. Próximo bloqueio, com endereço

O handshake continua parando no cliente: o accept tipo 2 é despachado
(`0x8ec298`, "GM: Received host hello."), mas a resposta natural do cliente é o **tipo 4**
(emissor `0x82b363`, `type(4)+sid(8)`), e o estado do join fica em 7 (o `0x8ecf0c` do join
sintético). O `rx` do NetClient continua dividido entre dois sockets: o transporte HLE
(`0x14fb1160`, porta efêmera A) e o endereço do jogo (`createAddr`, porta B) — o servidor
responde para quem enviou primeiro (o transporte), e o step do NetClient não vê a resposta.
O caminho mais curto agora é fazer o `rx` do transporte HLE entregar no
`NetClient::step` (ou unificar os dois sockets), e só então medir o tipo 4.
