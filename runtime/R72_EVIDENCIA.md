# R72 — a thread do NetClient (0x82c2b9) liftada: o pump do cliente roda, recebe, despacha e responde

Card `t_f2ad6cc9`. Binário `/tmp/bfh-crt` **md5 `a2af27b849d6f687e9c1aa27f54c05a1`** (594 503 896 B),
construído por `build_f3d.sh` sobre o R71 (`72fd91d2…`, backup em `/tmp/bfh-crt.r71`).
`python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` **intacto**.
Knobs novos OFF por padrão; baseline medido duas vezes (tabela no §7).

---

## 1. O lift: 0x0082c2b9 é função de verdade, com SEH e laço — 52 insns, 7 blocos

Nenhum `call`/`jmp` referencia `0x82c2b9`: o endereço só existe como **imediato empilhado** antes do
`CreateThread` de `0x82c48b`, então o CFG do lift nunca o alcançava e o dispatcher engolia o start
(a thread morria em `eax=0` na 1ª instrução). Medido no desmonte do guest:

```
82c2b9: 6a 10                 push 0x10                     ; /GS cookie
82c2bb: b8 3d c3 c5 00        mov eax,0xc5c33d
82c2c0: e8 62 1c 08 00        call 0x8adf27                 ; __SEH_prolog4
82c2c5: ff 15 2c 92 2b 01     call [0x12b922c]              ; GetCurrentThread
82c2ce: ff 15 28 92 2b 01     call [0x12b9228]              ; SetThreadPriority(h,1)
82c2df: 8b 75 08              mov esi,[ebp+8]               ; arg = NetClient
82c2ef: e8 7d 0f 00 00        call 0x82d271                 ; lock/critical-section (nc+0xd8)
82c2f4: eb 44                 jmp 0x82c33a
82c2f6: (corpo) ... call [eax+0x24] (0x66d7a3 = Wait) ...
82c317: call [0x12b9340]                                       ; WaitForSingleObject(nc+0x108, INFINITE)
82c321: call [eax+0x38]                                        ; NetClient::step = 0x82c55c
82c324: cmp eax,8 / 0xe                                        ; sai do laço interno
82c334: call [0x12b92d4]                                       ; ReleaseMutex(nc+0x108)
82c33a: cmp byte [esi+0x110],bl ; je 0x82c2f6                  ; laço externo (flag de shutdown)
82c351: ret 4
```

Liftado com `JTSWITCH=1` via o caminho já documentado do board — entrada nova em
`missing_targets.txt`, `lift_missing.py` gera `sub_missing.c` e `missing_install()` registra o corpo
em `g_dtab` (`dispatch_patch(0x0082c2b9, sub_0082c2b9)`). Diff do `sub_missing.c` é **aditivo**
(125 linhas, 0 removidas). Os quatro callees diretos já estavam no lift
(`0x82cdc9`, `0x82d271`, `0x8adf27`, `0x8adfff`) — nada de símbolo novo indefinido.

Prova de que o registro pegou (`nm /tmp/bfh-crt`): `T sub_0082c2b9`.

`guest_fn_at_addr(0x0082c2b9)` devolve o corpo: essa função só consultava o **fntab** do exe, e um alvo
que existe apenas como corpo avulso (`missing_targets.txt` → `sub_missing.c` → `dispatch_patch`) não
está nele — devolvia 0. Agora, se o fntab não tem o endereço, ela cai no `patch_at` (o fntab continua
tendo prioridade, que é o que o `gtrace` precisa para achar o corpo ORIGINAL debaixo de um wrapper).
Medido por gdb no processo vivo: `guest_fn_at_addr(0x82c2b9)` = host `0x5ccbf768bdb7`,
`(0x82c55c)` = `0x5ccbe8625e04` (fntab), `(0x4b8dfc)` = `0x5ccbf767a5b1` (só patch — antes 0),
`(0x99999999)` = 0.

---

## 2. A thread não morre mais: ela roda o laço do pump (medido, não hipótese)

`R72_pump_client.log` (FORCEJOIN + NCSEND=3, servidor que aceita):

```
[nc] #1 SAIDA   0x82bfa5 eax=0 | adapter+0xa0=2 +0xd8=0x10b856b0
[thread] start tid=101 entry=0x0082c2b9 arg=0x10b1b380 teb=0x00c20000 stack=0x60000000 from 0x0082c48b (1 running)
```

**Não existe mais** `[missing] tail dispatch a 0x0082c2b9` e **não existe** `[thread] end` imediato.
Sem injecção nenhuma (`R72_noprobe_client.log`, 60 s), a thread vive o run inteiro — **0** `[thread] end`
e **9** chamadas `RECVPUMP`: o amostrador não intrusivo
(`R72_sample.py`, lê `g_cpureg` por `/proc/pid/mem`) pegou **153 de 249 amostras em `eip=0x0066d7bf`** (todas as amostras em que a thread já existia; nenhum outro `eip` apareceu);
o gdb (`R72_gdb_bt1.txt`) mostra a pilha host
`guest_thread_main → dispatch_indirect → sub_0082c2b9 → dispatch_indirect → sub_0066d7a3 → win32_call
→ win32_ext_call → pthread_cond_timedwait`.

O que o laço faz, com o knob **`NCWAIT=1`** (novo, OFF por padrão — imprime handle/timeout/estado/
call site e o tempo de cada espera vinda de 0x82c/0x82d/0x66d7):

```
[ncwait] ENTER h=0x00a00005 ms=3000(0xbb8) kind=1 signaled=0 owner=0 from=0x0066d7bf
[ncwait] LEAVE h=0x00a00005 ms=0xbb8 r=0x102 em 2000.1 ms        ; WAIT_TIMEOUT (a HLE fatia em 2000)
[ncwait] ENTER h=0x00a00006 ms=INFINITE kind=2 signaled=1 from=0x0082c31d
[ncwait] LEAVE h=0x00a00006 ms=0xffffffff r=0x0 em 0.0 ms        ; mutex do NetClient: pego na hora
```

Ou seja, uma volta = `Wait(evento 0xa00005, 3 s)` → mutex `0xa00006` → `NetClient::step` →
`ReleaseMutex`, ~2 s por volta (69 linhas de `[ncwait]` em 45 s). O mutex é **`[NetClient+0x108]`**
(`0x00a00006` lido no objeto vivo) e o adapter é `[NetClient+0xd8]` — os dois campos que o lift agora
usa de verdade.

---

## 3. O step chama recv — mas num slot DIFERENTE do que a ponte do R70 cobria

`vt+0x38` do NetClient é `0x0082c55c` (lido do objeto vivo: vtable `0x00e6c434`, slot `+0x38`;
confirmado com `ICALL=0x82c55c` — uma chamada indireta por volta do laço). O early-exit do step é

```
82c582: cmp byte [esi+0x104],0 ; je 0x82c7c2 -> push 8 / pop eax -> ret   ; "sem sessão"
82c58f: cmp dword [esi+0xd8],0 ; je 0x82c7c2 -> push 8
82c75f: mov ecx,[esi+0xd8] ; mov eax,[ecx]
82c767: push 0x5c0                          ; 1472
82c76c: push dword [esi+0xd4]               ; buffer de recepção
82c772: call dword [eax+0x10]               ; <<< recv do PUMP = vt+0x10
82c775: test ebx,ebx ; jg 0x82c64f          ; >0 bytes -> switch por tipo
82c77f: push 8                              ; 0 bytes -> status 8 e o laço dorme
```

Estado do objeto vivo durante o laço (`R72_guest_mem.out`): `[nc+0x104]=1` (byte), `[nc+0xd8]=
0x10b856b0` (o adapter), `[nc+0xd4]=0x10b849d0` (o buffer de 1472 B), `[nc+0x108]=0x00a00006` (mutex),
`[nc+0x110]=0` (sem shutdown). Passa por todos os early-exits → **chega no recv**.

O detalhe que faltava: `0x787a10` (vt+0x10, flag=0) e `0x787a22` (vt+0xc, flag=1) são **dois pontos de
entrada do mesmo transporte** `0x787830`:

```
787a10: push 0 ; push [esp+0xc] ; push [esp+0xc] ; call 0x787830 ; ret 8   <- vt+0x10 (pump)
787a22: push 1 ; push [esp+0xc] ; push [esp+0xc] ; call 0x787830 ; ret 8   <- vt+0xc  (step do connect)
```

A ponte do R70 (`NCSEND=3`) estava instalada só no `vt+0xc`. O pump usa o `vt+0x10` → o datagrama do
servidor nunca chegava em quem roda o protocolo. Conserto (gated por `NCDBG`/`NCSEND`, OFF por
padrão): o `nc_watch_addr` passa a instalar também um hook no `vt+0x10` (`nc_recv2_hook`), que entrega
o que a ponte recebeu e loga `[nc] RX … [vt+0x10 pump]`.

---

## 4. Critério do card: recv/send DO PUMP depois do accept — medido, com par no pcap

`R72_pump_client_excerpt.log` (servidor aceita e, 6 s depois, manda de novo os 7 B do tipo 2 —
`R72_server.py`, injecção declarada, não semântica inventada):

```
[thread] start tid=101 entry=0x0082c2b9 …
[nc] RECVPUMP target=0x00787a10 buf=0x10b849d0 len=1472 -> eax=0x00000000 (#1)
[nc] RECVPUMP target=0x00787a10 buf=0x10b849d0 len=1472 -> eax=0x00000000 (#2)
[nc] RECVPUMP target=0x00787a10 buf=0x10b849d0 len=1472 -> eax=0x00000000 (#3)
[nc] RX from 127.0.0.1:18567 7 bytes (entregues 7 ao jogo) [vt+0x10 pump]
[nc] rx buf=0x10b849d0 len=7
[nc]  0000: 12 a0 05 00 00 00 00
[nc] SEND target=0x007877d1 this=0x10b856b0 vt=0x00e36c7c buf=0x10b85080 len=2
[nc] send buf=0x10b85080 len=2
[nc]  0000: a4 25
[nc] SEND -> eax=0x00000001 (ret=0x10b1b380)
[nc] BRIDGE sendto(127.0.0.1:18567, 2 bytes) -> ok
[nc] RECVPUMP target=0x00787a10 buf=0x10b849d0 len=1472 -> eax=0x00000000 (#4)
```

`connect` continua `0`, `join` = 1. Par no pcap (`R72_pump.pcap`):

```
16:11:44.911099  cliente -> servidor  UDP 78   (tipo 1, request do connect)
16:11:44.911517  servidor -> cliente  UDP  7   (tipo 2 = accept)
16:11:44.911658  cliente -> servidor  UDP  2   (tipo 4, sid 0x5A = a4 25)
16:11:50.943946  servidor -> cliente  UDP  7   <<< POST do probe
16:11:52.913310  cliente -> servidor  UDP  2   (tipo 4 de novo, a4 25)  <<< quem recebeu foi o PUMP
```

O tipo 4 sai **do handler de accept 0x82bec6 rodando dentro da thread 0x82c2b9** (o `ret=0x10b1b380`
do SEND é o call site dentro do NetClient), não do step do connect — que já tinha terminado.

### Dialeto (só o que foi medido)

| bits (LSB-first) | campo | valor observado |
|---|---|---|
| tipo 2 (accept, servidor→cliente) | 4 tipo + 8 hdr + 8 sid + 32 ts + 1 flag = 53 bits / 7 B | `12 a0 05 00 00 00 00` |
| resposta do cliente ao tipo 2 | 4 tipo + 8 sid = 2 B | `a4 25` com sid 0x5A |

Nenhum tipo 5/6/… foi observado saindo do cliente — com um **tipo 5 de corpo zerado** injetado
(`R72_type5_client.log`, `a5 05 00 00 00 00 00 00`) o pump **consome** o datagrama
(`[vt+0x10 pump] entregues 8`) e **não envia nada**; a validação do corpo não passou. Não há ID a
registrar sem medir o layout — fica para o card do protocolo.

### Efeito colateral honesto: o segundo accept faz o cliente destruir o NetClient

No run com o POST de tipo 2, logo depois de mandar o tipo 4 a thread termina limpa
(`[thread] end tid=101 (returned, eax=0x00000000)`). A causa foi medida por eliminação: o laço externo
sai quando `[NetClient+0x110] != 0`, e uma varredura de **todo o `.text`** (`R72_scan0110.py`) mostra
que a única instrução do binário que grava **1** nesse byte é `0x0082b525`:

```
.text 0x00401000..0x00d1ea00 (9558528 bytes): 3 x mov byte [reg+0x110],imm8
  0x004cf9a3  [esi+0x110] = 0
  0x0082b525  [esi+0x110] = 1     <- 0x82b508 (close do NetClient), chamado de 0x82b6de (0x82b6cf)
  0x0082bfe9  [esi+0x110] = 0     <- step do connect, limpa
```

`0x82b6cf` só é chamado de `0x82bc35`, dentro de `0x82bc17` (`mov [esi],0xe6c434` + close + free do
buffer: o **destrutor** do NetClient). Com a ponte ligada e **sem** injecção, a thread não termina em
60 s; com o tipo 2 duplicado, o cliente responde e o objeto é destruído. Ou seja: o fim da thread no
experimento é consequência do **destrutor**, não do lift. (Quem pede a destruição é lógica do jogo
acima do netcode — não foi instrumentado neste card.)

---

## 5. A segunda parede: 0x004b8b07 não é função, é um thunk com `this` ajustado

```
4093a4: c7 45 fc 1e 00 00 00   mov dword [ebp-4],0x1e
4093ab: ff 90 6c 01 00 00      call dword [eax+0x16c]     ; slot de vtable -> 0x4b8b07
...
4b8b07: 81 c1 00 03 00 00      add ecx,0x300
4b8b0d: ff 25 20 95 2b 01      jmp dword [0x12b9520]
```

`0x12b9520` = **MSVCP90!std::string::operator=** (import conferido no PE). O corpo é um thunk de
6 bytes: ajusta o `this` para o membro `+0x300` e salta no import. O dispatcher já re-despachava
thunks `ff 25` e `e9`, mas exigia o `ff 25` **no primeiro byte** — este começa com `81 c1`. Regra nova
em `dispatch.c`: `81 <modrm reg=000 direto> imm32 ; ff 25 <slot>` → aplica o `add` no registrador do
ModRM (nunca `esp`/`ebp`) e re-despacha no valor do slot.

Medido (`R72_pump_client.log`):

```
[thunk] 0x004b8b07: add r1,0x300; jmp *0x012b9520 -> 0xf00000ce (thunk com this ajustado, re-despachado)
```

e o `[missing] chamada indireta a 0x004b8b07 … feita de 0x004093b1` **sumiu**: no run de cliente
sobram só as duas linhas de baseline (`0x00949b5c` e `0x00b00020`).

---

## 6. Instrumentos novos (todos OFF por padrão)

| knob / ferramenta | o que mede |
|---|---|
| `NCWAIT=1` (`win32_ext.c`) | cada `WaitForSingleObject` vinda de `0x82c***`/`0x66d7**`: handle, timeout, kind/signaled/owner do objeto, call site, retorno e ms decorridos |
| hook `vt+0x10` (`nc_recv2_hook`, gated por `NCDBG`/`NCSEND`) | o recv do **pump** (0x787a10) + entrega da ponte nesse ponto (`[nc] RX … [vt+0x10 pump]`) |
| `R72_sample.py` | amostrador **não intrusivo** do `eip` de cada thread guest (lê `g_cpureg` e o `CPU` por `/proc/pid/mem`, base da PIE achada em `/proc/pid/maps`) |
| `R72_guest.py` | leitura de memória guest do processo vivo (`g_mem` + addr) — foi assim que a vtable do NetClient, `+0x104/+0xd4/+0xd8/+0x108/+0x110` e o `IP:porta` do adapter saíram do objeto real |
| `R72_gdump.sh` / `R72_stack.sh` | `call guest_cpu_dump()` por gdb (backtrace do walker do próprio runtime) e `thread apply all bt` do host |
| `R72_server.py` / `R72_reply.sh` | servidor do R70 + injecção declarada de um datagrama posterior ao accept (`POSTHEX`/`POSTDELAY`/`POSTN`) |
| `R72_scan0110.py` | varredura de todo o `.text` por escritas em `[reg+0x110]` (prova por eliminação do flag de shutdown) |

Armadilha medida: `SIGUSR1` **mata** o processo neste binário (o handler de `win32_init` não está
efetivo) — para ver thread presa, usar `R72_sample.py` ou `gdb -ex "call guest_cpu_dump()"`.

---

## 7. Baseline (knobs OFF, binário final) e regras do board

`BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero'`, sem knob:

| log | exit | `host fault` | `[missing]` | `SettingsManager.` | `vsprintf_s` | `[forcejoin]` | `[nc]` | `[ncwait]` |
|---|---|---|---|---|---|---|---|---|
| `R72_base1.log` | 0 | 32 | 0 | 35 | 367 | 0 | 0 | 0 |
| `R72_base2.log` | 0 | 32 | 0 | 35 | 367 | 0 | 0 | 0 |

(as duas rodadas são do binário FINAL `a2af27b8…`, depois da regra do thunk e do `guest_fn_at_addr`)

Perfil idêntico ao R71. (`[thunk] 0x0040100a` aparece 8× — é a regra antiga, já existia.)

- `nice -n 19` em toda rodada; `pkill -9 -x exe` antes de cada uma (o filho do `timeout` **sobrevive**
  ao kill do wrapper — foi medido e virou `pkill` no fim de cada script).
- Arquivos tocados: `missing_targets.txt`, `sub_missing.c` (regenerado), `win32_ext.c`, `dispatch.c`,
  `build_f3d.sh` **não** mudou. PoC/scripts em `/root/bfh-work/bfh-runtime` (regra do board).
- `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` — inalterado.

---

## 8. O que continua aberto

1. **O recv do pump é o transporte inerte**: `0x787830` chama `0x7b5cd3` e o singleton do transporte
   (`0x11fcce0`) continua nulo — sem a ponte, o recv do pump devolve 0 e o step devolve 8 (o laço
   dorme 3 s). A ponte agora cobre os dois slots, então o dado chega; materializar o transporte
   (`0x11fcce0`) é o conserto "na origem".
2. **Quem destrói o NetClient** depois de um accept duplicado (caminho `0x82bc17` → `0x82b6cf` →
   `0x82b508`) — instrumentar o slot de vtable `+0x16c`/o chamador do destrutor.
3. **Dialeto além do tipo 2/4**: o handler do tipo 5 (`0x82c1e2`) consome o datagrama zerado sem
   responder; falta medir o corpo para saber o que ele valida (e o que responderia).
