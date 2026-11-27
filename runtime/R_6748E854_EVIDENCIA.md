# t_6748e854 — `NuLoginPersona` / Theater `USER`: quem dispara (medido) e onde o fluxo natural para

Binários desta série: `/tmp/bfh-gate57` (base, sem instrumento novo), `/tmp/bfh-gate58..63`
(`OUT=... RT=/tmp/bfhrt4 ./build_f3d.sh`, incremental). `python/bf2/__init__.py` =
`612c22961dcc64fd13ed129175d6c4f7` (**INTACTO**). 1 writer (`pool_local_probe.c`), `flock /tmp/bfh_run.lock`.
Rodadas: **GT30** (gate do card + `TXTT=1`), GT31 (`+logIntoSoldier 1` + duas formas de
`+soldierName`), GT32/GT33/GT34/GT35 (FILMDBG, flow do filme), GT36 (`module_watch`), **GT37**
(`FORCEFLOW=1`, atalho rotulado). Logs em `/tmp/GT3?_client.log`; servidor em
`/root/bfh-work/poc/evidence/fesl-server.log` (FESL_TS=1).

---

## 0. Resultado em uma linha

O gate do card **NÃO foi cumprido**: o login natural continua completo até `addClient` (`vec=1`),
mas `acct/NuLoginPersona` **não é enviado em nenhuma rodada** — e a causa medida não é o
`enter`, nem a resposta do servidor, e sim o **login-flow do front end Flash (SwiffPlayer)**, que
nunca sai de `flowstate 2` ("Connecting")/`state=2` neste harness: o predicado que ele consulta
(`host->vt[0x54]`) só é chamado pelo filme **depois** de o estado ser forçado a 100.

---

## 1. Gate, item por item (GT30 = comando exato do card)

`TAG=GT30 BIN=/tmp/bfh-gate57 MATCH=/tmp/match58 CLIT=220 FORCEJOIN=0 EXTRA="CIGATE=1 CICLI=1
LOGINDBG=1 NETTS=1 TXTT=1" ./R_21E7315F_pair.sh` (`TXTT=1` é só o dump de texto do filme; não
altera o fluxo).

| item | resultado |
|---|---|
| `[login] CONNECT-> eax=1` | **SIM** (`[login] CONNECT-> eax=1 (0x00000001)`) |
| `[gt] ENTER … ret=0x4022f9` | **SIM** (`a1="" a2="" a3=""`, ret `0x004022f9`) |
| `vec=1` | **SIM** (`addClient 0x66ff61 ret=0x670c58`, `vec 0→1`) |
| `RX acct/NuLoginPersona` | **NÃO** — ausente no `fesl.log` em GT30..GT37 |
| Theater `USER` | **NÃO** — nenhuma conexão Theater é aberta |
| host faults | 976 em GT30 (faixa 109–519 já documentada + tempestade RendDX9); `rc=124` |
| `[census] mat≠0` / PNG novo | **NÃO** — `mat=0`, `1cfe5fed…` (cadeia de render, outro card) |

Nenhum atalho participou: `CIGATE_FORCE`=0, `FORCEJOIN=1`=0, `CIPOST`=0 (grep no log inteiro).

## 2. Tarefa 2 do card — o servidor NÃO é o bloqueio

A resposta do `fesl_poc` já entrega o que o card pedia completar:

```
RX acct/NuGetPersonas no=3 {'namespace': ''}
-> TX acct NuGetPersonas keys=3            # personas.[]=1, personas.0=POCHero
RX acct/NuLookupUserInfo no=6 {'userInfo.[]': '1', 'userInfo.0.userName': 'POCHero'}
-> TX acct NuLookupUserInfo keys=8         # userId, userName, namespace=bfheroes_web,
                                           # xuid, masterUserId, cid (todos = "1")
```
(`evidence/fesl-server.log:156101..156115`, sessão de 20:38:30 = GT26/27/28; idem GT30 em diante.)
Ou seja: `masterUserId`/`namespace`/`xuid` já estão na resposta e o `addClient` acontece — o
cliente **não** fica sem persona. Campo faltando não é a causa.

## 3. Tarefa 1 do card — quem dispara `NuLoginPersona`: medido

O disparo **não** é do módulo FESL da conta (aquele que manda NuLogin/NuGetPersonas/…) — ele não
tem caminho para persona. Ele vem do **front end Flash**, que é um app ActionScript dentro do
`SwiffPlayer.dll` (`[module] swiffplayer.dll mapped at 0x70500000`, `.con` de flashmenu carregados).

### 3.1 O filme fala (`TXTT=1`)

GT30/31/32 mostram a UI de login do filme:

```
[txt] "flowstate: 1."  "### TEXT IS Initializing... count is 0."
[txt] "flowstate: 2."  "### TEXT IS Connecting... count is 1."
[txt] "flowstate: 3."  "### TEXT IS Logging in account... count is 2."   <-- e para aqui
```

### 3.2 O objeto do login-flow do filme (`FILMDBG=1`, instrumento novo)

`[0x7064a2cc]` = objeto POD de 0x54 B criado pelo `SwiffPlayer` (`0x70504ba1`); campos
`+0=state`, `+4=err`, `+8=flag`. É o que `isAccountLoginFlowComplete` lê
(`0x70503616`: `[p+4]==0 && [p+0]==0x64`) e o que `updateAccountLoginFlow` (`0x70502798` →
`0x70504f7a`) avança. Medido em GT32/33/34/35:

```
[film] flow=0x1a040f60 state=2 err=0x0 f8=0     # do tick 1800 ao fim de cada rodada
```

`state=2` = `0x7054a0cf`: espera `host->vt[0x54]() != 0`. O host é o **EABackend** (confirmado:
depois do FORCEFLOW o filme chamou `vt[0x54]` com `ret=0x7054a174`, dentro do SwiffPlayer, e o
nosso wrapper no EABackend pegou a chamada). `EABackend::vt[0x54] = 0x4b7a8c` = `(f168 & 4) == 4`:

```
[film] vt[0x54] #1..#600  f168=0x1 / 0x3 -> 0     (conta ainda não logada)
[film] vt[0x54] #6000     f168=0x35      -> 1     (depois de NuLogin/NuLookupUserInfo)
```
retornos de chamadas de fora do filme (`ret=0x4b4961` = tick `0x4b492f`, `ret=0x4b3dbc` =
`0x4b3da1`), nunca do filme — **o filme não chama `vt[0x54]` enquanto está em `state=2`**.

### 3.3 `FORCEFLOW=1` (atalho rotulado, só diagnóstico)

Forçar `state=100 err=0` no objeto do flow fez o filme imprimir:

```
[film] FORCEFLOW ** atalho **: state=100 err=0 (era 2/0x0)
[film] vt[0x54] 0x4b7a8c #3902 this=0x1004b8e0 f168=0x00000035 ret=0x7054a174   <-- chamada DO FILME
[txt] "flowstate: 100."  "### TEXT IS Done! count is 2."
```

Ou seja: `isAccountLoginFlowComplete` é lido do objeto, o filme **acorda** e passa a chamar o
EABackend — mas **ainda não chama** `getSoldierCount`/`downloadLoginData` (a cache do serviço
Backend do filme, `[0x7064a2d0]`, permanece **0** nas 8 rodadas) e **não manda** `NuLoginPersona`.
O estado 97 (0x7054a16d) consulta `vt[0x54]` (=1) e `vt[0x64]` (`0x4b387b`, `(f168&0x14)==0x14`
→ devolve `&this[0xf0]` ≠ 0 com `f168=0x35`) e fica em 97.

### 3.4 O lado do EABackend: por que o front end não é avisado

`EABackend::vt[0x58] = 0x4b3dfd` é o braço que notifica o front end (posta o evento (5,0) via
`0x8b1e21`) — e ele **retorna cedo** quando `(f168 & 0x14) == 0x14`:

```
4b3e0d: call [eax+0x54]        # conta logada?
4b3e14: eax = [esi+0x168]      # f168
4b3e1c: edx = eax & 0x14 ; cmp dl,0x14 ; je 0x4b3e8f   <-- SAI sem postar
```
No nosso fluxo, quando a SM chega nesse braço (TICK com `0x19c=0 0x1b8=0 0x1d4=0` → `0x4b4472`
→ `vt[0x58]`), `f168` **já** tem `0x14` (login da conta concluído por `enter`), então o evento
não é postado — e o filme, que só existe depois disso, fica em "Connecting".

## 4. Tarefa 1 do card — a outra porta (`+soldierName` na linha de comando)

Tentado e medido: GT31 com `BFH_CMDLINE="… +logIntoSoldier 1 +soldierName=POCHero +soldierName POCHero"`.
Resultado: `[gt] ENTER … a1="" a2="" a3=""` — as três `std::string` que `Backend::connect` lê de
`Settings` (`eaAccountName`/`eaAccountPassword`/`soldierName`, 0x4020d0..0x402255) continuam
**vazias**. O `autoLogin` chega pela mesma linha de comando (A/B do card anterior), então o parser
de cmdline funciona — mas `soldierName`/`logIntoSoldier` (lidos por nome em `0x4036c3..0x403727`,
default "N/A") não são populados por ele. A `SM` guarda as três strings em `eb+0x188/0x1a4/0x1c0`
e o ramo `0x4b443c` (`vt[+4]` com `&eb+0x1c0`) **não é alcançado** (`[gt] CI vt+0x4 0x66f0e1` =
0 ocorrências), porque `[eb+0x1d4]==0` manda para `0x4b4472` (`vt[0x58]`, ver §3.4).

## 5. Instrumentos novos (todos OFF por padrão)

| knob | onde | o que mede |
|---|---|---|
| `FILMDBG=1` | `pool_local_probe.c` (`lp_filmdbg`, chamado do tick `0x4b492f`) | state/err/flag do objeto `[0x7064a2cc]`, a cache do serviço Backend do filme `[0x7064a2d0]`, e (1×) tenta `module_watch` em `0x70502798` |
| `FILMDBG=1` + CIGATE | idem (`lp_gt_vt54`) | wrapper em `EABackend::vt[0x54]` (`0x4b7a8c`): `this`, `f168`, retorno; imprime **toda** chamada com `ret >= 0x70000000` (chamada vinda de DLL) |
| `FORCEFLOW=1` | idem | **atalho rotulado**: força `state=100 err=0` uma vez (diagnóstico do resto da cadeia) |
| `/tmp/bfh-gate63` | build | binário com os três acima |

Nota de método: `module_fn_at(0x70502798)` devolve 0 no `lp_cigate_init` porque o `SwiffPlayer.dll`
ainda **não** foi mapeado nesse instante ("no lifted body"). O hook do `vt[0x54]` do EABackend
funciona e foi o que provou que o EABackend é o `host` do filme.

## 7. Rodadas extras (tentativas de fechar o gate) — todas medidas

| rodada | variação | resultado |
|---|---|---|
| GT38 | `+autoLogin 0` (`+logIntoSoldier 1 +soldierName POCHero`) | `CONNECT eax=0`, `ENTER`=0; o filme chega a `flowstate 3` mas **não** chama `EABackend::vt[0x2c]` (`0x4b37ac`, que faria `enter("", "", arg)`) nem `vt[0x28]`: o filme é só display, não inicia conexão |
| GT39/GT40 | `SettingsManager.stringSet soldierName "POCHero"` + `SettingsManager.boolSet logIntoSoldier 1` em `mods/bfheroes/Settings/Usersettings.con` (CRLF) | as linhas **executam** (`[line] #338 … [find] "SettingsManager" + "stringSet" -> 011daec0`), mas `enter` continua com `a3=""` — não é o mesmo store/rota que `Backend::connect` lê |
| GT41 | `+SettingsManager.stringSet soldierName POCHero` na linha de comando | `enter` `a3=""` de novo |

`Usersettings.con` foi **restaurado** ao original (md5 `017b7064cc849ae614d95f2dc540ba34`, igual ao
backup `/tmp/Usersettings.con.bak6748`) — nenhuma mudança de config ficou no jogo.

## 8. O que ficou aberto (nomeado)

1. **Ordem de inicialização**: o `enter` loga a conta **antes** de o filme existir. O braço de
   notificação do EABackend (`vt[0x58]=0x4b3dfd`) só posta o evento (5,0) se `f168` ainda **não**
   tiver `0x14`; como já tem, o front end nunca recebe o "conectado" e o login-flow do filme fica em
   `state=2`/flowstate 2. O próximo card deve reproduzir a ordem do launcher real (front end vivo
   quando o `enter`/login acontece) **ou** achar o evento que o filme espera em "Connecting".
2. Com o flow forçado a 100 (§3.3) o filme acorda mas **não** pede a lista de soldados
   (`getSoldierCount`) — falta o passo entre "Done" e "checkAutoLogin/autoLoginSoldier" que a
   R255 via com o `GameClient`/FORCEJOIN. Sem isso, `loginSoldier` → `NuLoginPersona` não é
   chamado.
3. `mat=0`/PNG `1cfe5fed…` segue sendo a cadeia de render (outro card).

## 7. Arquivos

`pool_local_probe.c` (FILMDBG/FORCEFLOW/vt54), `build_f3d.sh` (sem mudança nesta série),
`R_6748E854_EVIDENCIA.md`, `ESTADO.md`. Nada em `gen/`, `/tmp/bfhobj4` ou `/root/pool` foi tocado.
