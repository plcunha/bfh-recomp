# R76 — onde o `params` se perdia (resposta), ramo CLIENTE do `B[2]` aberto, e o que falta para o send

Card `t_f1923052`. Binário de trabalho **`/tmp/bfh-crt` md5 `bb7d2f8c7a4907d4433ed17e55d2c2c8`**
= o R75 (`2d39b5ff…`) + os instrumentos deste card (§6). Backup do anterior: `/tmp/bfh-crt.r76pre`
(md5 `2d39b5ff376a61f299f2e641e5856c88`). `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` **intacto**. Baseline com todos os knobs OFF idêntico
(exit 0, 32 `host fault`, 0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 0 `[nc]`).

> **Resultado em uma linha:** o `params` **não se perdia no lift**. `0x8ec8ce` recebe
> `params = [ebp+0xc]`, que vem de `0x8b9ae9 [ebp+8]`, que é **o argumento único de
> `0x8ba16d`** — e o R75 passava ali a *porta* (`18567`), não o ponteiro. Com
> `NETCONN=6` (arg = `&gm+0xc`) o init cai no **ramo CLIENTE**: `[obj+0x1c]=6`,
> `[obj+0x210]=0`, `[obj+0x9f4]=18567`, params copiado e **`sockets=1`**. O critério de
> pronto (§3) **não** foi fechado: a conexão é criada e posta em "conectando", mas quem
> a *começa* é `0x8e9f2f` (via `0x8b9a88`), e o op assíncrono enfileirado no
> **ServiceHub `0x11fcce0`** não chega a abrir socket nem a mandar datagrama.

---

## 1. Onde o `params` se perdia — medido, e a correção do diagnóstico do R75

Hooks de entrada (wrapper de símbolo, `NETCHAIN=1`; `build_f3d.sh` renomeia os corpos
liftados para `*_lifted`) imprimindo os argumentos de pilha no ponto exato em que o jogo
os lê. Rodada `NETINIT=3 NETCONN=6 NETCHAIN=1` (`/tmp/R76_r76i_client.log`):

```
[chain] 0x8b9ae9 ENTRADA this/ecx=0x10bb4ce0 a0[ebp+8]=0x10bb4cec a1[ebp+0xc]=0
                             a2[ebp+0x10]=0 a3[ebp+0x14]=0x10bb4cec
[chain] 0x8ec8ce ENTRADA this/ecx=0x10bb5a50 a0[ebp+8]=0x10bb4ce0
                             a1[ebp+0xc](params)=0x10bb4cec  <<< &gm+0xc, CORRETO
                             a2=0 a3=0 a4=0x10bb4cec
```

`0x10bb4cec` = `gm+0xc` = o `params` (é o ponteiro em que o setter `0x8b571b` gravou
`"127.0.0.1"` e em que `0x8b5799` gravou os contadores). **O valor chega inteiro nos dois
níveis** — o lift empilha certo.

Por que o R75 viu "params zerado": o desmonte mostra que o argumento se propaga como

```
0x8ba16d:  push &gm+0xc | push 0 | push 0 | push [ebp+8]=ARG   ; cdecl, ultimo push = arg0
0x8b9ae9:  [ebp+8]=ARG  [ebp+0xc]=0  [ebp+0x10]=0  [ebp+0x14]=&gm+0xc
           push [ebp+0x14] | push [ebp+0x10] | push [ebp+0xc] | push [ebp+0x8] | push edi(gm)
0x8ec8ce:  a0=gm  a1=ARG(=params)  a2=0  a3=0  a4=&gm+0xc        ; ret 0x14 = 5 args
```

e `0x8ec8ce` usa **`[ebp+0xc]` (a1)** como params: `0x8ec8db push [ebp+0xc]` antes de
`0x8b83f2` (copy-assign para `obj+0x560`) e `0x8ec8f2 mov ecx,[ebp+0xc]` antes de
`0x8b5714`. Ou seja `params == ARG`, o argumento de `0x8ba16d`.

O R75 chamava `0x8ba16d(gm, arg=18567)`: o init então lia `params = 0x4887` (não
comprometido) → cópia zerada → `MR8(0x8b5714(0x4887)) == MR8(0xd2b3d1) == 0` → ramo HOST
(`-615`). **A causa nunca foi o lift; era o argumento.**

Confirmação independente pela medida que já existia: `0x8ec8ce` grava `ax = [ebp+0x14]`
em `[ebx+0xac]` (`0x8ec962`) e o R75 mediu `obj+0xac = 0x00010000` (palavra baixa **0**)
— só é possível com `a3 = 0`, que é exactamente o que a cadeia acima produz.

## 2. Ramo CLIENTE aberto (`NETCONN=6`) — medido

`NETCONN=6` = `NETCONN=2` (endereço em `params+0x8d`, contadores `+0x2e8=1/+0x2ec=0`) **+**
porta em `params+0x88` e byte `params+0x2f0=1` (o par que o front end grava em
`0x4dd0cd..0x4dd0de` com `0x8b59b8`/`0x8b59cc`) **+** `0x8ba16d(gm, &gm+0xc)`.

```
[netconn] params+0x88(port)=0x00004887 +0x2f0=1
[netconn] params+0x8d = "127.0.0.1" | port(arg)=18567 (0x4887)
[chain]   0x8ec8ce SAIDA estado[obj+0x1c]=6  [obj+0x210]=0x00000000  [obj+0xac]=0x00010000
          | progresso: +0x8a8=104 +0x9f4=0x00004887 +0x560+0x8d="127.0.0.1" +0x560+0x2e8=1
          | esp=0x05feeb00 ebp=0x05feeb14 (entrada esp=0x05feeae8 ebp=0x05feeb14)
[netconn] 0x8ba16d(gm=0x10bb4ce0, arg=0x10bb4cec =&gm+0xc (params)) -> 0x10bb5a58
[netconn] depois: [gm+0x1ec]=0x10bb5a50 [gm+0x1e8]=0x10bb5a58 | vt=0x00e92838
          vt(sub)=0x00e92768 estado(sub+0x14)=6 [sub+0x208]=0x00000000
[netconn] HLE: sockets=1 binds=0 sendto=0 recvfrom=0 send=0 recv=0
```

* **`[obj+0x1c] = 6`** (estado "conectando") — o ramo CLIENTE (`0x8ec92d`) rodou.
* **`[obj+0x210] = 0`** — nenhum ramo de erro (`5` / `-615` / `-612` / `-611`).
* **cópia do params em `obj+0x560` correta** (`+0x8d="127.0.0.1"`, `+0x2e8=1`).
* **`[obj+0x9f4] = 0x4887` = 18567** — a porta chegou pelo `params+0x88` (getter `0x8b59b1`).
* **`sockets=1`** — o guest criou socket de verdade (era `0` em todas as rodadas até o R75).
  **Ressalva medida:** esse socket é o do resolvedor LAN interno (`[net] socket(…) [ret=0x008ad166]`
  → `connect(192.168.1.1:79)`, dentro de `0x8ad0xx`), não um socket da conexão B[2] — ver §3.3.
  Ou seja `g_ws_socket_n` saiu de 0 e o caminho de socket do guest existe, mas ainda não é o
  socket que vai falar com o `R73_server.py`.

Correção ao critério do card: `[obj+0xac]` **não** é a porta. `0x8ec962` grava ali
`ax = [ebp+0x14]` = **a3**, e `0x8ba16d` empilha `0` fixo nesse slot (`0x8ba186 push edi`,
`edi=0`); a porta (que o jogo recebe em `a4`) vai para `obj+0x18`. A porta que o ramo de
cliente usa é `params+0x88` → `obj+0x9f4` (word). Medido nas duas rodadas.

## 3. O que falta para o critério de pronto (send de 78 B + `RECVPUMP > 0`)

`0x8b988c(gm)` continua `0` porque exige `[eax+0x14] == 5` (com `eax = obj+8`, ou seja
`obj+0x1c`) **ou** `obj+8->vt[0x4c]() != 0`, e `0x8e9e16` (isConnected) devolve 1 só para
estado **7 ou 8**. A conexão está em **6** e nada a leva a 7.

O que falta, medido nesta rodada:

1. **`0x8ba16d` só CRIA.** Quem *começa* a conexão é `0x8e9f2f` (grava estado 1 em
   `[this+0x14]` e enfileira o callback `0x8e9461` no transporte `0x11fcce0`, timeout
   `0x2710`), e o único chamador é `0x8b9a88` — o irmão de `0x8b9ae9` que **cria e começa**
   (`0x8b9a88`: `new(0xa08)` + ctor `0x8ee84b` + insere em `[gm+0x21c]` + `push &gm+0xc`
   vindo do chamador + `0x8e9f2f(obj+8, gm, a1, a2, a3)`, `ret 0x10`).
   `0x8b9a88` só é alcançado pelas quatro entradas públicas de join/host do GameManager:

   | slot `0xe8c6d0` | entrada | criador interno | call de `0x8b9a88` |
   |---|---|---|---|
   | vt[0x18] | `0x8ba28e` (`ret 0x10`, 4 args) | `0x8b9ec2` | `0x8b9f54` |
   | vt[0x1c] | `0x8ba30f` (`ret 0xc`, 3 args) | `0x8b9f6c` | `0x8b9ffe` |
   | vt[0x20] | `0x8ba38d` (`ret 0x10`, 4 args) | `0x8ba016` | `0x8ba0ab` |
   | vt[0x0c] | `0x8ba40e` (`ret 0x10`, 4 args) | `0x8ba0c3` | `0x8ba155` |

   As quatro passam **`&gm+0xc`** como o `params` (o mesmo que o `NETCONN=6` teve de passar
   à mão em `0x8ba16d`) e gravam `[gm+0x1e8] = obj+8` elas mesmas. É o caminho que falta
   exercitar com o `params+0x8d` preenchido.
2. **Chamar `0x8e9f2f` na mão funciona, e não basta** (`NETCONN=7`):

```
[netconn] 0x8e9f2f(obj+8=0x10bb5a58, gm, 0,0,0,0) -> 0x00000000
          | estado(obj+0x1c)=1  sub+0xc=0x10bb4ce0  sub+0x9c=0 | sockets=1 send=0
```

   ou seja o "start" devolve **S_OK** e põe o estado em 1 — mas **nenhum socket novo, nenhum
   byte no fio** (`send=0`), e o pcap de `udp port 18567` sai **vazio**. O op assíncrono é
   aceito pelo ServiceHub e não é executado.
3. O único socket da rodada (`sockets=1`) é o do **resolvedor LAN** interno, não o da
   conexão: `[net] socket(af=2,type=2,proto=0) [ret=0x008ad166]` →
   `[net] connect(192.168.1.1:79) -> connected [ret=0x008ad212]` (dentro de `0x8ad0xx`,
   o `resolve(nome, sockaddr*)`). Ele é **invariante** ao `NETCONN_ADDR`/`NETCONN_PORT`
   (medido com `10.11.12.13:19999`: continua `192.168.1.1:79`), logo não vem do `params`.

Próximo card tem dois caminhos curtos, ambos já com endereço:

* **A (recomendado):** usar a entrada de join do próprio jogo
  (`vt[0x18|0x1c|0x20]` → `0x8ba30f`/`0x8ba38d`/`0x8ba28e` → `0x8b9a88`), que cria **e**
  começa a conexão com o `params` explícito em `&gm+0xc` — em vez de `0x8ba16d` + `0x8e9f2f`
  separados.
* **B:** fazer o op enfileirado no **ServiceHub `0x11fcce0`** rodar (é o mesmo subsystema do
  card `t_d00d60ba`: o transporte/hub do cliente) — sem ele o callback `0x8e9461` nunca
  avança o estado 1→2→3→7 e o `send` da conexão (`vt(sub)[0x24]` = `0x8e9f18`, thunk para
  `0x8e6559`) não é chamado.

## 4. Instrumentos deste card

| arquivo | o que faz |
|---|---|
| `win32_ext.c` — `NETCHAIN=1` | wrappers de símbolo em `0x8b9ae9` e `0x8ec8ce`: imprimem `ecx`/`a0..a4` na ENTRADA e estado+progresso na SAÍDA; pass-through byte-a-byte com o knob OFF (máx. 12 linhas cada) |
| `win32_ext.c` — `NETCONN=6\|7` | 6 = `0x8ba16d(gm, &gm+0xc)` + porta em `params+0x88` + `+0x2f0=1`; 7 = 6 + `0x8e9f2f(obj+8, gm, 0,0,0,0)` |
| `bfh_winsock.c` | contadores `g_ws_send_n`/`g_ws_recv_n` (o cliente usa `connect()`+`send()`, não `sendto`: antes parecia "nada saiu") e `[ret=0x…]` (endereço de retorno do guest) nas linhas de `socket`/`connect`/`send`/`recv` |
| `build_f3d.sh` | renomeia `sub_008b9ae9`/`sub_008ec8ce` → `*_lifted` (shards 0005/0033), idempotente |
| `missing_targets.txt` + `sub_missing.c` | +2 alvos vtable (`0x8b7bdc` = driver `vt[0x24]()->vt[0x44]`, `0x8e9ee9` = `obj+8 vt[0x6c]`) e +8 cases da jump table de `0x8c2306` (`0x8c2339…0x8c239a`) |
| `R76_probe.py` | cópia do `R74_probe.py` sem forçar `NCDBG=0` no ambiente (a presença da variável ligava o log `[nc]` inteiro: 1,2 M linhas / 279 MB por rodada) |

### Armadilhas medidas / decisões

* **Re-liftar a função inteira de `0x8c2306` com `JTSWITCH=1` quebra o baseline** (medido:
  exit **139**, SIGSEGV no teardown com `guest eip=0x004024c0 esp=0x10`, `host fault` 33).
  Revertido. A solução que preserva o baseline é registrar **só os 8 cases da tabela
  `0x8c23aa`** em `missing_targets.txt`: o epílogo de cada case (`pop edi/esi/ebx/ebp;
  ret 0x14`) casa com os pushes que `0x8c2306` já fez antes do `jmp`, então um corpo
  liftado a partir do case é correto.
* Os dois alvos vtable acima eram os únicos que faltavam **dentro** do init; com eles
  liftados o init completa o ramo de cliente com `esp` restaurado
  (`0x05feeb00 = entrada+0x18`, o `ret 0x14` + `ret addr`).
* `0x8ec8ce` **não** é instável por si: depois do lift do case, entrada/saída fecham
  `esp`/`ebp` corretos. A instabilidade que o R75 viu era o `DISPATCH_TAIL` da jump table.
* `0x8b988c` lê `[eax+0x208]` com `eax = obj+8` → campo `obj+0x210`; estado = `obj+0x1c`
  (confirmado de novo: `[sub+0x208]=0` com `[obj+0x210]=0`).
* `isConnected` (`0x8e9e16`) = `estado ∈ {7,8}`; `0x8ecac0` põe **6**.
