# R68 — o cliente REAL chega ao join do jogo na 18567 (e para em `NetClient::connect` = 4); 3 bloqueios nomeados e consertados (card t_1bbb0b32)

Binário FINAL: `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `264a8a6e78d9c0ac7fda2064783ab781`**, **594 481 464 B**
(R67 era `feb74d52…`, 594 468 200 B). `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7` (intacto; `/root/bfh-work/poc/game/python/bf2/__init__.py`).
Arquivos tocados no `bfh-runtime`: `win32_ext.c`, `main.c`, `sub_00401078_full.c`, `missing_targets.txt`
(e `sub_missing.c` **regenerado** pelo lifter).

Baseline canônico (`R68_base_bare.log`, só `BFH_CMDLINE` com `+dedicated 1`): **exit 0, 0 SIGSEGV,
0 `[missing]`, 35 `SettingsManager.`, 367 `vsprintf_s`, 0 `[forcejoin]`, 0 `[netlisten]`** — idêntico ao R67.

---

## 0. Resposta curta e honesta

**O gate do card NÃO foi cumprido: não há um único datagrama do cliente na 18567 (`/tmp/cap*.pcap` = 0 B).**
O que a rodada entrega é o que faltava para o card existir de verdade: **o cliente agora executa o
caminho de join do PRÓPRIO JOGO**, com o endereço e a porta certos, até a função de conexão do
netcode (`NetClient`), e **para com o código 4** antes de tocar em qualquer socket. Três bloqueios
concretos foram encontrados, com endereço, e consertados:

| # | bloqueio | evidência | conserto |
|---|---|---|---|
| 1 | `dice.bf.gameClient`/**`gameServer` não estavam no lift** — a factory que o registry de módulos chama (`0x44ea9a` / `0x44ea40`) não tinha corpo: o `call` indireto era **engolido** e o destino do `Key` ficava com lixo | `GTRACE`: `0x44ea9a: corpo indisponivel (nem exe nem modulo), call engolido`; `[0x116e390]=0x05feea01` | `missing_targets.txt` + `tools/lift_missing.py` → `sub_missing.c` (30 funções) |
| 2 | o `0x408d3b` escolhe o ramo por `GSIsServer` e o `hostServer` liga esse setting → **o ramo de CLIENTE nunca rodava** | `[srv] 0x408d3b start … al=0 … game=[0x116e390]=0` nas rodadas do R67/R68 | `FORCEJOIN=1`: getter de bool do SettingsRepository (`vt+0x50` = `0x8570dc`) passa a responder 0 para "GSIsServer" |
| 3 | o getter de string (`vt+0x40` = `0x8570cc`) devolvia a entrada **vazia** do settings e o caller **destrói o temporário** logo depois do get | `vsprintf ":18567"`; raw do objeto no join: `00 00 00 00 30 2e 30 2e 31` ("127." zerado) | o hook monta um `std::string` nosso (`bfh_str_build`) e devolve esse ponteiro |

Com os três, **o cliente monta `127.0.0.1:18567`, cria o `NetClient` e chama `NetClient::connect`
com os argumentos certos** — e é aí que ele para (§4).

---

## 1. Como o join do cliente é feito (estático, com endereço)

`0x00408d3b` é o "start game" (chamado por `hostServer 0x40a615`, `0x40a2ed`, `0x401f4d`, …).
Ele lê **`GSIsServer`** (bool, default 0, `0x408e9a`) e escolhe:

* **ramo servidor** (`GSIsServer != 0`, `0x408ee1`): `Key "Game" {id1=0x1d4c0, id2=0x1d8aa
  dice.bf.gameServer, dest=0x116e390}` → factory `0x44ea40` (new 0x208 + ctor `0x4e97e4`)
  → `GameServer::init 0x4e9503` → `vt+0xc(0x1d4c1)` → `GameServer::start 0x4e54c0`.
* **ramo cliente** (`GSIsServer == 0`, `0x409093`): `Key "Game" {id1=0x1d4c0, id2=0x1d8ab
  dice.bf.gameClient, dest=0x116e390}` → factory **`0x44ea9a`** (new 0x178 + ctor **`0x4f0ee5`**,
  vtable `0xd6fb64`) → `vt+0x14` (`0x4f0564`, `mov al,1; ret`) → `[0x116f628]` (LevelManager,
  id `0x1d8ae`) `vt+0x10` → lê `GSJoinAddress`/`GSPassword`/`GSPort`/`PunkBuster` →
  `vt+0xc(0x1d4c2)` = **`0x4f4a00`**, que devolve `this+0xa8` (subobjeto de cliente, vtable
  **`0xd6fca4`**) → **`vt+0x1c` = `0x4f2678` = GameClient::join**.

`0x4f2678` (join): se `[this+0x1c]` já existe → devolve 0; senão pega o manager `[0x11d99ec]`,
`vt+0xa0()`, `new 0x150` + ctor **`0x82b60b`** (NetClient, vtable `0xe6c434`), guarda em `[this+0x1c]`,
chama `vt+0x10(1)` (**`0x82bc5f`** = NetClient::init), e então **`vt+0x14` = `0x82c4db`** =
NetClient::connect(address, port, 1, password, 5000, punkbuster, …).

## 2. O que foi medido no cliente (rodada `R68_probe_join.log`, `FORCEJOIN=1`)

```
[forcejoin] join self=0x10b16a48 conn=0x00000000 … addr="127.0.0.1" port=18567 pass=""
[forcejoin] NetClient::connect ret=0x004f2773 self=0x10b1b380 vt=0x00e6c434
            addr="127.0.0.1" port=18567 a3=1 a4=0x… a5=0x00001388
[forcejoin] connect stack: 0f030100 00004887 00000001 05feec8c 00001388 05feeba8 00000001 …
[forcejoin] netmgr [0x11d99ec]=0x1008e2a0 vt=0x00dd2004 vt+0x10=0x0066d731
[forcejoin] netmgr::createAddr self=0x1008e2a0 addr="127.0.0.1:18567" flag=1
[forcejoin] netmgr::createAddr -> eax=0x10b856b0          (objeto valido)
[forcejoin] NetClient::connect -> eax=0x00000004          <<< PARA AQUI
[forcejoin] join -> eax=0x00000000 (+0x1c agora=0x00000000)
```

Ou seja: **o caminho inteiro do jogo roda, com o dialeto do jogo, e o endereço/porta estão certos.**
Nada de `socket()`/`sendto()` é chamado (0 linhas `[net]` na rodada).

## 3. Onde o `4` nasce (estático)

`NetClient::connect 0x82c4db` → `0x82bfa5`: exige `[0x11d99ec]` (`push 6` se nulo), monta
`"ip:port"`, cria o objeto de endereço por `netmgr->vt+0x10` (medido: **devolve objeto válido**),
guarda em `[NetClient+0xd8]`, marca `[+0xb8]=3`, `[+0xb4]=1`, e então:

* `[esi+0xb8] <= 0` → destrói o endereço e **`push 4`** (retorno 4) — `0x82c0a0..0x82c0c4`;
* senão chama `0x82b82f` (preparar o envio) e segue.

O `NetClient::init` (`0x82bc5f`) é quem liga o adaptador de rede em `[NetClient+0xbc]`
(`call 0x848b18`), e devolve 0/6/7. Medido: devolve 0 e o `connect` seguinte **não produz socket**.

**Conclusão medida do muro**: o netcode de cliente deste build **cria o NetClient e o endereço**,
mas o caminho que abre o socket não é atingido (o `connect` retorna 4 e o join desfaz o objeto).
Isto é o próximo degrau, com endereço: `0x82bfa5` (retorno 4 em `0x82c0c4`) e o adaptador
`0x848b18` / `NetClient+0xbc`.

## 4. Combinação testada (para não repetir)

`AUTOHOST=3` (o `startTutorial` roda numa thread guest e o laço de frame fica vivo; foi ele que
levantou o listener do 18567 neste processo: `R68_two_phase.log:3180 [netlisten] … port=18567`),
depois `FORCEJOIN` no ramo cliente (`R68_autohost.log:3092 fase CLIENTE … :3117 NetClient::connect
addr="127.0.0.1" port=18567`) — **mesmo resultado: `connect` = 4, 0 datagrama**. Não é falta de
WSAStartup: a camada de rede do processo estava de pé (o servidor local subiu).

## 5. Knobs (todos desligados por padrão)

| knob | efeito |
|---|---|
| `FORCEJOIN=1` | liga os hooks do SettingsRepository (`0x8570dc` bool, `0x8570cc` string) e chama `0x408d3b` |
| `FORCEJOIN_AT=<n>` | dispatch em que a fase CLIENTE dispara (default 400) |
| `FORCEJOIN_SRV_AT=<n>` | dispara antes uma fase SERVIDOR (`GSIsServer=1`) — medido: **bloqueia** dentro de `GameServer::start` |
| `FORCEJOIN_HOLD=1` | começa sem interceptar `GSIsServer` (deixa `startTutorial/hostServer` naturais) |
| `FORCEJOIN_DBG=1` | loga todas as chaves lidas pelos getters |
| `NETLISTEN=2 NETPUMP=1` | do R65/R66, sem mudança |

Reprodução da medição principal:

```
pkill -9 -x exe; sleep 1
cd /root/bfh-work/poc/game && \
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=400 nice -n 19 timeout 80 /tmp/bfh-crt ./bfheroes.exe > /tmp/X.log 2>&1
grep -n '\[forcejoin\]' /tmp/X.log
```

## 6. Correção de premissa do card

O card pedia "fazer o cliente discar": o `EGAM` já entrega `IP/PORT` corretos e **o cliente não
precisa de UI** para o caminho de join existir — o que faltava era o **módulo de jogo de cliente
estar no lift** (bloqueio 1) e o **ramo ser o de cliente** (bloqueio 2). A hipótese (a) do card
(`EGAM` com campos a mais) não se confirmou: o join é chamado com `127.0.0.1:18567` sem Theater.

## 7. Arquivos desta rodada

`R68_probe_join.log` (join completo, args certos, retorno 4), `R68_two_phase.log` (fase servidor:
listener 18567 no processo do cliente), `R68_autohost.log` (AUTOHOST=3 + fase cliente),
`R68_base_bare.log` (baseline), `R68_gate.sh`, `R68_probe_join.sh`, `R68_combo.sh`, `R68_auto.sh`.
