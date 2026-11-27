# t_21e7315f — QUEM CHAMA `EABackend::vt[0x28]` (`0x4b3b1a`, enter): MEDIDO, e o caminho roda por código do jogo

Binário desta série: `/tmp/bfh-gate57` (`OUT=/tmp/bfh-gate57 ./build_f3d.sh`).
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (**INTACTO**).
1 writer (`pool_local_probe.c`, `build_f3d.sh`, `R_21E7315F_pair.sh`), `flock /tmp/bfh_run.lock`.
Rodadas: GT20 (LOGINDBG sem autoLogin), GT21/GT22 (thunk errado — inválidas por método, §3),
GT23 (probe de Settings derrubou o guest), GT24/GT26/GT27 (**+autoLogin 1**, FORCEJOIN=0),
GT25 (FORCEJOIN=1), **GT28 = artefato final**. Logs em `/tmp/GT2?_client.log`.

---

## 0. Resultado em uma linha

`EABackend::vt[0x28]` é chamado **no fluxo real** por `Backend::connect` (`0x401f58`), no
call site **`0x4022f6`** (`call *0x28(%eax)` com `eax=[esi]`), com **`ret=0x004022f9`** — e o
único gate que faltava era a setting **`AutoLogin`**, que o launcher oficial escreve pela
linha de comando (`+autoLogin 1`). Com ela, a cadeia inteira fecha **sem nenhum atalho**:
`enter` → SM `0x4b43b6` roda (b17c=1, f168=0x1) → `refreshClients 0x66fc9f` (ret `0x4b48de`)
→ callback `LocalSoldierLookup 0x670c47` → `addClient 0x66ff61` (ret `0x670c58` ⇒ call em
`0x670c53`) → **`vec 0→1`**, estado **4**, `f168=0x35`.

---

## 1. Estático: a cadeia de chamada (fechada)

```
CRT 0x8ae31b  call 0x4010a5        (thunk: jmp 0x402744)
  0x402744    WinMain            (aloca 0x30, ctor 0x8591ad, [0x11df2c0]=obj)
              call 0x401041       (thunk: jmp 0x402626)
  0x402626    GameStartup(cmdline)  strstr(cmdline,"+sessionId") -> senão diálogo+ret 0x29a
              call 0x401091       (thunk: jmp 0x402359)
  0x402359    login + pump        (lookup "PersistentStorage"; 0x401c9d = "já logado?")
              call 0x40108c       (thunk: jmp 0x401f58)
  0x401f58    Backend::connect    lê Settings e chama…
  0x4022f6    call *0x28(%eax)  == 0x4b3b1a (enter)   <-- O CHAMADOR
```

Prova estática de unicidade: em todo o `.text` existe **um só** call site com a forma de
`enter` (3 `push` de endereço de `std::string` antes de `call *0x28(%e??)`): `0x4022f6`
(varredura das 815 ocorrências de `call/jmp *0x28(` — só ela casa com a assinatura). O ctor
do EABackend (`0x4b4a8a`) tem **um** chamador: a fábrica `0x416f70` (registrada em
`0x44c24f..0x44d26d` sob `dice.hfe.Backend`).

Assinatura de `enter` (`0x4b3b1a`): `this` em `ecx` + 3 `std::string*` na pilha
(`0x8/0xc/0x10(%ebp)`), gravados em `eb+0x188/0x1a4/0x1c0`; `[eb+0x17c]=1`, `[eb+0x180]=1`,
`ret $0xc`. No call site os três vêm de `Settings`: `0x10(%ebp)=eaAccountName`,
`0x2c(%ebp)=eaAccountPassword`, `0x48(%ebp)=soldierName` (ou `logIntoSoldier`).

## 2. O gate que faltava: a setting `AutoLogin` (medido por A/B)

Em `0x401f58`, depois de `offlineLogin` e `GSDedicated`:

```
0x40201c  "AutoLogin"            -> vt[0x50](settings, &key, &out)
0x40204a  [ebp+0xf] = 1
0x40204e  cmp  %bl,(%eax)        ; bl = valor de GSDedicated
0x402050  je   0x402056          ; se AutoLogin == GSDedicated -> mantém 1
0x402052  [ebp+0xf] = 0          ; se diferem -> 0
0x40206d  cmpb $0,0xf(%ebp)
0x402071  jne  0x401fbc          ; [0xf]!=0 -> xor eax,eax ; RETORNA 0  (sem enter!)
```

Cliente normal: `GSDedicated=0`. `AutoLogin` **não** está em nenhum `.con` do jogo
(`grep -r offlineLogin/AutoLogin` em `mods/**` → só `BackendSettings.con`, que é do servidor),
portanto sem a linha de comando ele é `0` ⇒ **0 == 0 ⇒ retorno 0 sem `enter`**.

| rodada | linha de comando | CONNECT `0x401f58` | `ENTER vt+0x28` |
|---|---|---|---|
| GT20 | `+sessionId=0 +gameMode=1 +soldierName POCHero` | `eax=0` (nenhum) | **0** |
| GT22/GT23 | idem | `eax=0` | **0** |
| GT24/GT26/GT27 | `+sessionId=0 **+autoLogin 1** +gameMode=1 +soldierName POCHero` | `eax=1` | **1** (`ret=0x4022f9`) |

`+autoLogin 1` **não é truque de runtime**: é exatamente o argumento que o launcher oficial
do BFH passa (é o mesmo URL do POC do Boxedwine: `+sessionId 1 +autoLogin 1 +soldierName …`).
O único código do runtime envolvido é o `BFH_CMDLINE` que o `win32.c` já expõe para montar o
PEB; a leitura do `+key value` é do próprio jogo.

## 3. Método: por que as rodadas GT21/GT22 não mediram nada (lição registrada)

`0x40108c`, `0x401091`, `0x401041` e `0x4010a5` são **thunks** (`jmp <corpo>`). O lifter
**INLINEIA o `jmp` como label** dentro do thunk:

```c
/* gen/all/shard_0014.c — sub_004010a5 */
void sub_004010a5(CPU *c) { goto L_004010a5;
L_004010a5:; goto L_00402744;          /* <-- label, NÃO chamada a sub_00402744 */
L_00402744:; PUSH32(0x30u); … }
```

Logo **renomear o corpo** (`sub_00401f58`, `sub_00402359`, `sub_00402626`, `sub_00402744`)
não intercepta nada — foi o que aconteceu em GT21 (0 linhas). O ponto de interceptação é o
**thunk**, que é chamado por símbolo (`PUSH32(ret); sub_0040108c(c)`). Corrigido, GT22 já
mostrou `WINMAIN → GAMESTARTUP → LOGIN → CONNECT`. Vale para qualquer wrapper futuro:
*`objcopy --redefine-sym` só funciona em quem é chamado por nome, e o corpo de um thunk
inlina o alvo.*

## 4. Medido em roda — GT28 (o artefato final)

`TAG=GT28 BIN=/tmp/bfh-gate57 MATCH=/tmp/match58 CLIT=200 FORCEJOIN=0 \
 EXTRA="CIGATE=1 CICLI=1 LOGINDBG=1 NETTS=1" ./R_21E7315F_pair.sh`

```
[gt] CIGATE armed (force=0): enter=1 wrap=1 code=1 sm=1 tick=1 v1=1 v2=1
[login] WINMAIN 0x402744 #1 hInst=0x00400000 ret=0x008ae320
[login] GAMESTARTUP 0x402626 #1 cmdline="+sessionId=0 +autoLogin 1 +gameMode=1 +soldierName POCHero"
[login] LOGIN 0x402359 #1 this=0x00d2566c ret=0x00402720
[login] CONNECT 0x401f58 #1 this=0x1003ed50 ret=0x004023f9
[gt] ENTER vt+0x28 0x4b3b1a #1 eb=0x1004b8e0 a1="" a2="" a3="" ret=0x004022f9   <== CÓDIGO DO JOGO
[gt] ENTER-> eb=0x1004b8e0 state180=1 n184=0 f168=0x00000001 b17c=1 …  vec=0
[ci] refreshClients 0x66fc9f #1 ci=0x195d6410 fonte=0x195cbbf0 count=1 vec_antes=0 ret=0x004b48de
[ci] cb LocalSoldierLookup 0x670c47 #1 ci=0x195d6410 client=0x195f7e10 nome="POCHero" ret=0x00672595
[ci] addClient 0x66ff61 #1 ci=0x195d6410 client=0x195f7e10 nome="POCHero" vec_antes=0 ret=0x00670c58
[ci]   addClient -> eax=0x00000070 | vec=1 [+0x38]=0xffffffff
[login] CONNECT-> eax=1 (0x00000001)
… TICK 0x4b492f eb=0x1004b8e0 state180=4 n184=0 f168=0x00000035 b17c=1 | ci=0x195d6410 vec=1
```

Contadores que fecham o diagnóstico: `CIGATE_FORCE`=**0 ocorrências**, `FORCEJOIN=1`=**0**,
`CIPOST`=**0** (grep no log inteiro). Nenhum atalho participou.

Lado servidor (`/root/bfh-work/poc/fesl.log`, a sessão de 20:30:01 do GT26/GT27/GT28):

```
== connection from ('127.0.0.1', 33589)
TLS handshake OK with ('127.0.0.1', 33589) version=(3, 0) cipher=python
RX fsys/Hello no=1 clientType=client-noreg
RX acct/NuLogin … RX acct/NuGetPersonas … RX rank/GetStats … RX acct/NuGetAccount
RX acct/NuLookupUserInfo userInfo.0.userName=POCHero
-> TX acct NuLookupUserInfo          <== é ESTA resposta que dispara o callback → addClient
```

## 5. Correção de premissa do card anterior (importante)

O card assumia que `enter` vinha **antes** de `(5,20)` e que o pump serviria a **2ª conexão
pós-(5,20)**. Medido agora: `enter` abre e mantém **uma** conexão ProtoSSL (é a SM `0x4b43b6`
que a serve — `b17c=1` vem de `enter`), e o login inteiro (`Hello`/`NuLogin`/personas/
`GetStats`/`NuLookupUserInfo`) acontece **nela**. A 2ª conexão de `0x4b4077` só aparece quando
alguém posta `(5,20)` **antes** do `enter` (era o `CIPOST` das rodadas antigas) — no fluxo
natural `(5,20)` não é postado antes do login; `0x4b4077` recebeu só `(5,1)/(5,4)/(5,5)`.
Ou seja: `(5,20)` **não** é pré-requisito de `enter`; os dois são caminhos distintos e o que
importa é `enter` → SM → pump.

## 6. Gate, item por item

| item | resultado |
|---|---|
| `[gt] ENTER vt+0x28 0x4b3b1a` com `ret` de código do jogo, **sem** `CIGATE_FORCE` | **SIM** — `ret=0x004022f9` (call site `0x4022f6`), força=0 |
| `vec>0` + `addClient` com `ret` medido | **SIM** — `addClient 0x66ff61 ret=0x670c58` ⇒ call `0x670c53`; `vec 0→1`; estado 4 |
| handshake no `fesl.log` (`TLS handshake OK` + `RX fsys/Hello`) | **SIM** — na conexão que o `enter` abre (§4) |
| `[census] mat≠0` ou PNG novo | **NÃO** — `mat=0`, `xform V=P=W=0`; PNGs `1cfe5fed…` (inalterados). É a cadeia de render (`t_4f2e7683`), fora deste card |
| host faults | 1111, **todas** de uma assinatura só (`rip=…8756410 rdi=0x70568c85`, 1057/1111) = a tempestade RendDX9 já documentada (GT1: 228 000). Cresce com o tempo de rodada (GT20/140 s = 283; GT28/200 s = 1111). Sem SIGSEGV, `rc=124` (timeout) |

## 7. Instrumentos novos (todos OFF por padrão)

| knob | onde | o que mede |
|---|---|---|
| `LOGINDBG=1` | `pool_local_probe.c` | entrada/saída de `WinMain 0x402744`, `GameStartup 0x402626` (+ cmdline), `login 0x402359` e `Backend::connect 0x401f58` (+ `eax` e o significado de cada retorno: 0=offlineLogin/gate AutoLogin, −3=sem módulo "Backend", −4=objeto não pronto) |
| `LOGINDBG=2` | idem | também faz o lookup `"Backend"` em `[0x11df160]->vt[0x48]` e sonda `vt[0x4c]/vt[0x10]` do objeto achado |
| renames em `build_f3d.sh` | `shard_0014/0013/0005/0012` | `sub_004010a5`(WinMain), `sub_00401091`(login), `sub_00401041`(GameStartup), `sub_0040108c`(connect) → `*_lifted`, com wrapper no probe. **São os THUNKS, não os corpos** (§3) |
| `lp_gt_enter` corrigido | idem | `ENTER->` agora usa o `eb` guardado (o corpo clobbera `ecx`); antes imprimia lixo |

## 8. O que ficou aberto

1. `NuLoginPersona` nunca é enviado e o Theater não sobe (`USER`): depois de
   `NuLookupUserInfo` o cliente fica em `MemCheck` para sempre. O próximo elo é a escolha de
   persona/soldado (no fluxo do POC ela é acionada pela UI/`FORCEJOIN`).
2. `mat=0` / PNG `1cfe5fed` — cadeia de render, outro card.
3. `(5,20)` → `0x4b4077` (2ª conexão) segue sem caminho natural medido; só o `CIPOST` a abriu.
   Pode ser resíduo do desenho antigo: no fluxo real o login usa a conexão do `enter`.
