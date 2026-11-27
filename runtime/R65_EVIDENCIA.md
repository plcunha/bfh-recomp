# R65 — o listener no 18567 existe: o stub `push 9; ret 0xc` virou bind UDP real (e o resto do netcode não existe neste executável)

Binário FINAL: `/tmp/bfh-f3d` == `/tmp/bfh-crt` (md5 `bccbfc4a7574da3a24cb6846449b3343`, 594 458 536 B).
R64 era `8e4e022f88190153b2079de733ed52a2`, 594 454 112 B → **+4 432 B**, exatamente o HLE novo
(§2). `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7` (intacto).

Baseline **sem nenhum knob** no binário novo (`/tmp/R65_base_noknob.log`, só o `BFH_CMDLINE`):
`exit 0`, **0 SIGSEGV**, **0 `[missing]`**, **35 `SettingsManager.`**, **367 `vsprintf_s`**,
5 UNRESOLVED, 1 `bad string`, `guest exit(0) ret=0x008ae335` — **idêntico ao R64** (`/tmp/R64_base_fin.log`),
e com **zero** linhas `[netlisten]` (o patch não é registrado sem a variável).

---

## 1. Resposta curta

O alvo do card está atingido e medido: **`ss -ulnp | grep 18567` mostra o listener**, com o
processo do jogo como dono, e **pacotes UDP enviados de fora entram na fila do socket do jogo**
(Recv-Q 0 → 2880). O caminho escolhido foi o **(a) do card**: `dispatch_patch` no stub
`0x00826ee5`, substituído por um HLE que cria `socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)`,
liga em `0.0.0.0:<porta>` (a porta que o `GameServer::start` passa em `[esp+8]` = `0x4887`) e
adota o fd na **mesma tabela de sockets do HLE do WS2_32** — o guest recebe o handle
`0x5a0c0014` e `sendto`/`recvfrom`/`select` dele endereçam esse socket.

No modo 2 o HLE também **constrói o objeto de transporte do próprio engine** (0x64 B,
vtable `0x00e6e060`, ctor `0x00831423`, socket em `+0x14`, endereço local em `+0x38`, porta em
`+0x60`) com o `operator new` do jogo (`0x0040329c`) e o instala em **`netserver+0x45c`** — o campo
que todo o resto do netcode do exe consulta (`0x8273d8`, `0x827402`, `0x827870`, `0x8278e9`, …).

E a medida que fecha o diagnóstico arquitetural: **nada neste executável chama esse transporte.**
`GTRACE` em `send` (0x831671), `recv` (0x831734), `setAddress` (0x831655), `setConnected` (0x8317b4)
e nos dois criadores (0x8317d8, 0x83186d) imprimiu **só as 6 linhas `[gt] tracing`** e **zero**
eventos em 110 s (`/tmp/R65_net2_gt.log`). Nenhuma dessas quatro funções tem **um único call site
direto** no `.text`: elas existem só como slot de vtable (§4).

---

## 2. O que foi implementado (2 arquivos, 1 knob)

`bfh_winsock.c` (seção nova no fim: `NETLISTEN=<1|2>`) + uma linha em `main.c` ao lado do
`gtrace_install()`.

| peça | o que faz |
|---|---|
| `netlisten_install()` | se `NETLISTEN` existe, `dispatch_patch(0x00826ee5, nl_stub)`. Sem a variável: **nada** (um `getenv` e o retorno). |
| `nl_stub(CPU*)` | a assinatura do stub: `__thiscall` (ecx = network server), **3 argumentos**, `ret 0xc`. Faz `POP32(eip); esp += 12` como o original fazia, lê `port = [esp+8]` e `dedicated = [esp+0xc]`, liga o socket e devolve **0** (o stub devolvia 9). |
| `nl_bind_udp()` | `socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP)` + `SO_REUSEADDR` + `bind`; registra no `g_s[]` do HLE (`ws_sock_adopt`) para o guest receber um handle válido. |
| `nl_make_transport()` | objeto de 0x64 B com o `operator new` do jogo, campos iguais aos que o ctor `0x00831423` e o bind `0x008317d8` deixam (vtable `0x00e6e060`, `+0x14` socket, `+0x38` sockaddr local, `+0x28`/`+0x48` = 0x10, `+0x58` float do ctor, `+0x60` porta), e `netserver+0x45c = objeto`. |

Modos: `NETLISTEN=1` = só o listener (conservador); `NETLISTEN=2` = listener + objeto de transporte
ligado no netserver. `NETLISTEN_ADDR=<ip>` troca o endereço de bind (default `0.0.0.0`, como o
servidor dedicado do engine).

---

## 3. Prova do listener (rodada do card + `ss -ulnp`)

Comando exato do card, **mais** o knob (`/tmp/R65_net2.log`, timeout 110 → exit **124**, servidor no
laço de frame):

```
[netlisten] NETLISTEN=2: 0x826ee5 (vt+0x10 do network server, stub push9/ret0xc) substituido pelo bind UDP real
[netlisten] vt+0x10 (0x826ee5) self=0x122a99b0 portPtr=0x01174b4c port=18567 (cfg 18567) dedicated=1
            -> udp 0.0.0.0:18567 (host fd 8, guest handle 0x5a0c0014)
[netlisten] transporte do engine: vtable=0x00e6e060 socket=0x5a0c0014 local=+0x38 porta(ntohs)=18567
            objeto=0x122aa070 em netserver+0x45c
```

Enquanto rodava (`/tmp/R65_ss_net2.log`, `/tmp/R65_ss_net1.log`, e a rodada canônica em
`bfh-runtime/R65_ss_gate.log`):

```
== probe A: ss -tlnp | grep :18567  -> count = 0   (a sonda do card: porta UDP, nunca casa)
== probe B: ss -ulnp | grep :18567  -> count = 1
UNCONN 0   0   0.0.0.0:18567   0.0.0.0:*   users:(("exe",pid=3531786,fd=8))
/proc/net/udp:  9946: 00000000:4887 00000000:0000 07 00000000:00000000 ... ino 57190025
3 datagramas para 127.0.0.1:18567
UNCONN 2880 0  0.0.0.0:18567   0.0.0.0:*   users:(("exe",pid=3531786,fd=8))   <- Recv-Q 0 -> 2880
/proc/net/udp:  ... 00000000:00000B40 ...   (tx_queue 0x0B40 = 2880, o mesmo valor)
```

Os dois datagramas do modo 1 deixaram `Recv-Q 1920` (2 × 960 B de truesize). Ou seja: **o socket é
real, é do processo do jogo e recebe**. O handle `0x5a0c0014` é o slot 5 da tabela do HLE
(`0x5A0C0000 + 4*i`), o mesmo espaço que o `bind(0.0.0.0:0)` do front end usava — nada de tabela
paralela.

---

## 4. Por que este executável nunca teria o listener: a anatomia do netcode que falta

Tudo abaixo é medida estática no `bfheroes.exe` original (14 020 096 B), não inferência.

1. **O slot do "begin listening" é um stub de 6 bytes.** vtable do network server
   `0x00e6a594`, `+0x10 = 0x00826ee5` → `6a 09 58 c2 0c 00` = `push 9; pop eax; ret 0xc`.
   Chamado **uma vez**, de `0x4e5615` dentro de `GameServer::start` (`push 1; push edi; push
   [ebp+0x40]; call [eax+0x10]`), e o retorno é **descartado** (a instrução seguinte é `0x4e5618
   lea ecx,[esi+0x3c]`). O `GameServer::start` devolve 1 porque nunca olha esse código.
2. **A fábrica da classe de transporte nunca é instanciada.** A vtable `0x00e6e8d0` tem
   `0x008358f1` ("criar com endereço", +0x10) e `0x00835888` ("criar efêmero", +0x14); os dois
   endereços **não aparecem em nenhum `call`/`push` direto** — só nos slots `0xe6e8e0` / `0xe6e8e4`
   dessa vtable. Pior: o valor `0x00e6e8d0` é escrito na memória do objeto em **exatamente dois
   lugares do image**, ambos dentro de `0x00835a36` (o destrutor da própria classe: `mov [esi],
   0xe6e8d0; call WSACleanup; mov [esi],0xdd1edc`). Em outras palavras: **nesta build a classe não
   tem construtor** — o objeto que ela fabricaria nunca nasce.
3. **O transporte tem código de socket completo, mas ninguém o chama.**
   vtable `0x00e6e060`: `+0x00` 0x831ebc (destrutor), `+0x08` **0x831671 = send**
   (`sendto` no slot IAT `0x12b9cac`), `+0x0c` **0x831734 = recv** (`recvfrom` em `0x12b9cb4`),
   `+0x18` 0x831655 (`setAddress`), `+0x30` 0x8317b4 (`setConnected`), e os criadores
   `0x8317d8` (`socket` `0x12b9d00` + `bind` `0x12b9cb8`, **porta 0**) e `0x83186d`. Scan de xrefs no
   `.text` inteiro: `0x831671`, `0x831734`, `0x831655`, `0x8317b4` → **0 call sites diretos**, só os
   slots `0xe6e068`, `0xe6e06c`, `0xe6e078`, `0xe6e090`. E os criadores só são chamados de dentro
   dos métodos da fábrica (`0x8359b6` em `0x835888`, `0x831933` em `0x83192d`, `0x8358ce` em
   `0x8358f1`) — a família que nunca é instanciada.
4. **O exe não tem `call [listen]`.** O slot `WS2_32!listen` (`0x12b9cc8`, ordinal 13) aparece só no
   thunk `jmp dword ptr [0x12b9cc8]` de `0x8af268`, que ninguém chama. O import de `listen` está na
   tabela apenas porque a DLL o exporta para o linker. Os únicos `socket()` do exe
   (`0x831817`, `0x831894`) pedem `AF_INET, SOCK_DGRAM, IPPROTO_UDP`, e os dois `bind`
   (`0x831836`, `0x8318f4`) ligam `sockaddr` com **porta 0**: são os sockets **de saída** do cliente.
5. Só existe **um** executável na instalação (`bfheroes.exe`); não há binário de servidor dedicado
   para onde delegar. O front end fala FESL em `127.0.0.1:18270/18275` (TCP) e `18275` (UDP) —
   nada fala 18567.

Conclusão: o listener não estava faltando por bug de HLE nem de lift. **O netcode de servidor foi
compilado fora deste build** — o que sobrou é a estrutura de dados (network server, registro de
peers em `+0x54c`, transporte em `+0x45c`) e o **transporte UDP funcional**, sem o dono que o
instancia e sem quem o bombeie.

---

## 5. O que o engine faz com o transporte que agora existe: nada (medido)

`/tmp/R65_net2_gt.log` = a mesma rodada do card + `NETLISTEN=2` +
`GTRACE=0x831671,0x831734,0x831655,0x8317b4,0x8317d8,0x83186d` + `GTRACE_REGS=1`:

```
[gt] tracing 00831671      <- send
[gt] tracing 00831734      <- recv
[gt] tracing 00831655      <- setAddress
[gt] tracing 008317b4      <- setConnected
[gt] tracing 008317d8      <- criador efêmero
[gt] tracing 0083186d      <- criador com endereço
```

**seis linhas de instalação e mais nada** em 110 s (o log tem 8 170 linhas, 1 703 frames de
servidor). O `dispatch_indirect` honra patches (`patch_at`, dispatch.c:448), então a medida cobre
fast path e interpretador. O objeto está lá (`0x122aa070` em `netserver+0x45c`) e **ninguém o toca**:
não há pump, não há `recv`, não há envio de estado. O laço de frame do servidor só entrega as
mensagens `0x1d4c1`/`0x1d4c2` ao `gameserver vt+0xc` e chama o timer `0x826d44`.

---

## 6. Rodadas e invariantes

| log | knobs | exit | SIGSEGV | `[missing]` | SettingsManager. | vsprintf_s | frames | `[fatal]` | listener |
|---|---|---|---|---|---|---|---|---|---|
| `R65_base_noknob.log` | **nenhum** (só CMDLINE) | **0** | 0 | 0 | 35 | 367 | 0 | 32 | não |
| `R64_base_fin.log` (referência) | nenhum | 0 | 0 | 0 | 35 | 367 | 0 | 32 | não |
| `R65_base.log` | card, **sem** NETLISTEN | 124 | 0 | 1 | 0 | 4 707 | 1 643 | 48 | não |
| `R65_net1.log` | card + **NETLISTEN=1** | 124 | 0 | 1 | 0 | 4 730 | 1 712 | 47 | **sim** |
| `R65_net2.log` | card + **NETLISTEN=2** | 124 | 0 | 1 | 0 | 4 711 | 1 655 | 48 | **sim + objeto** |
| `R65_net2_gt.log` | card + NETLISTEN=2 + GTRACE×6 | 124 | 0 | 1 | 0 | 4 727 | 1 703 | 48 | **sim** |
| `R65_gate.log` (**canônico**, comando do card) | card + **NETLISTEN=2** | 124 | 0 | 1 | 0 | 4 741 | 1 745 | 48 | **sim + objeto** |

- O gate sem knob (`R65_base.log`) tem os mesmos invariantes do `R64_gate_final.log`
  (0 SIGSEGV, 1 `[missing]`, 5 UNRESOLVED, 1 `bad string`) — a diferença de contagem de frames
  (`1 643` vs `1 763`) é o `timeout` cortando em ponto diferente.
- `[fatal] host fault` é o **demand paging** do runtime (o handler comita a página e retorna); o
  número é o mesmo do baseline com knob (48), ou seja, o HLE novo **não acrescenta nenhum fault**.
- `SettingsManager.` = 35 só no caminho sem knob; com `SRVFORCE=ded`/`MAPADD` o jogo vai para o
  caminho de servidor e não imprime essa tabela (é o mesmo comportamento do R64).

---

## 7. Knobs e sondas (todas desligadas por padrão)

| knob | efeito |
|---|---|
| `NETLISTEN=1` | `0x826ee5` → cria o UDP em `0.0.0.0:<porta>`, adota na tabela do WS2_32, devolve 0. |
| `NETLISTEN=2` | o acima + objeto de transporte do engine em `netserver+0x45c`. |
| `NETLISTEN_ADDR=<ip>` | endereço de bind (default `0.0.0.0`). |
| `GTRACE=<addr,…>` + `GTRACE_REGS=1` | já existia; foi o que provou que o transporte é inerte (§5). |

Reprodução:

```
cd /root/bfh-work/poc/game && \
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero' \
LVLSTACK=1 READNAMEFIX=1 STRGUARD=1 SRVDBG=1 SRVFORCE=ded MAPADD='seaside_skirmish,gpm_tdm' \
NETLISTEN=2 nice -n 19 timeout 110 /tmp/bfh-crt ./bfheroes.exe > /tmp/R65_gate.log 2>&1 &
# enquanto roda (a porta do engine é UDP):
ss -ulnp | grep 18567
```

---

## 8. O muro seguinte, com endereço

**Ninguém bombeia o transporte.** Para o servidor *servir*, falta o laço que (a) chama
`vt+0x0c` = **`0x831734`** (recv/recvfrom) no socket em `+0x14`, (b) entrega o datagrama ao
`0x831948` (registro de peer, `this+0x54c`) e (c) responde por `vt+0x08` = **`0x831671`**
(send/sendto, destino em `+0x18` quando `+0x34 != 0`, senão `+0x38`). Nada disso tem call site no
exe (§4.3) — é o que o build dedicado tinha e este não.

Dois caminhos, agora com o custo medido:

* **Pump HLE**: um dos métodos por-frame do network server (ou o próprio `vt+0x10` transformado em
  "start + thread") passa a chamar `0x831734` com o guest lock, drenando o socket para o
  `0x831948`. É o único caminho que usa o netcode que existe; exige thread + `guest_yield_*`
  (o HLE do WS2_32 já faz isso em `select`).
* **Servidor por fora**: implementar o protocolo do 18567 num processo host (como o `fesl_server.py`
  faz em 18270/18275) e deixar o listener do jogo só como prova de vida. Mais simples de operar,
  mas é reescrever o protocolo de jogo.

O que **não** é mais muro: a porta, o socket, o objeto de transporte, o handle do guest e a sonda
certa (`ss -ulnp`, nunca `-tlnp`).

---

## 9. Regras respeitadas

`nice -n 19` em tudo; **1 writer**; `/root/bfh-recovery` e `/root/bfh-pool/projects/bfh-browser` não
tocados; `python/bf2/__init__.py` md5 `612c22961dcc64fd13ed129175d6c4f7`; sondas/knobs env-gated e
desligados por padrão (baseline sem knob idêntico ao R64, §6); 18270/18275 de pé; **18567 agora de
pé quando `NETLISTEN` está ligado**, ausente quando não está (o default continua o do R64).
