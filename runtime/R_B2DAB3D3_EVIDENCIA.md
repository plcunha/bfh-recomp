# t_b2dab3d3 — ORDEM do login: o evento que acorda o filme, o `enter` com `soldierName`, e a cascata medida

Binário desta série: **`/tmp/bfh-gate65`** (`OUT=/tmp/bfh-gate65 RT=/tmp/bfhrt4 ./build_f3d.sh`),
incremental a partir dos shards de `/tmp/bfhobj4`. `python/bf2/__init__.py` =
`612c22961dcc64fd13ed129175d6c4f7` (**INTACTO**). 1 writer, `flock /tmp/bfh_run.lock`.
Logs: `/tmp/GATE3_client.log` (gate), `/tmp/GATE4_client.log` (dump do frame 800),
`/tmp/FB_client.log` (medida do Settings antes da correção), `/tmp/FE3_client.log`.
Anexos: `B2DAB3D3_EXCERTOS.txt`, `B2DAB3D3_frame0800.png`, `B2DAB3D3_GATE3_server.log`.

---

## 0. Resultado em uma linha

**Item (a) do gate CUMPRIDO**: o flow do filme sai de `state=2` e vai **2 → 3 → 4 → 5 → 6 → 100**,
`NuLoginPersona {name=POCHero}` é enviado e respondido, e o Theater devolve
`<-N USER {NAME=POCHero, CID=1, TID=2}` — **mas** o avanço do flow e o `loginSoldier` foram feitos
por dois shims rotulados, porque a medida mostra que **o ActionScript do filme nunca chama os
próprios nativos nesta build** (0 chamadas de `updateAccountLoginFlow`/`getAccountLoginFlowState`/
`getLoginState` em toda a rodada). **Item (b) NÃO cumprido**: `[census] mat=0` e o PNG do frame 800
é `e4f663df…` (lista de excluídos) — a cadeia de render é outro card.

---

## 1. Gate, item por item (rodada GATE3)

| item | resultado |
|---|---|
| `flowstate` sai de 2 | **SIM** — `[flowdrive] #9 state 2 -> 3`, `#15 3 -> 4`, `#18 4 -> 5`, `#20 5 -> 6`, `#22 6 -> 100` |
| `NuLoginPersona` com `POCHero` | **SIM** — `->N req acct 0xc000000d {TXN=NuLoginPersona, name=POCHero}` e a resposta `<-N res acct 0x8000000d {TXN=NuLoginPersona, lkey=POC-PLKEY-0001-1, userId=1, profileId=1, personaId=1, name=POCHero}` |
| Theater `USER` sobe | **SIM** — `<-N USER {NAME=POCHero, CID=1, TID=2}` (conexão Theater em `127.0.0.1:18275`, `GetPingSites` respondido) |
| `[census] mat≠0` | **NÃO** — `mat=0` em todos os frames (`shader=0`, caminho fixed-function) |
| PNG com md5 novo | **NÃO** — frame 800 = `e4f663df9122903e8215596b3693e8da` (excluído); frames 700..799 = `1cfe5fed…` (excluído). `tris` varia entre rodadas (1024/1084/1122/1128/1164/1240) mas os **pixels são idênticos** |
| host faults | **432** (GATE3), 278 (GATE4) — abaixo do baseline (~1508); >5000 invalida |

O servidor do gate respondeu o script inteiro (`ACCEPT`, `+0.5s type=3`, `+1.0s type=5`,
`+1.5s type=9`) — `B2DAB3D3_GATE3_server.log`.

---

## 2. Tarefa 1 — o evento que acorda o filme: medido

### 2.1 O filme NÃO chama os próprios nativos (medido, não inferido)

`FLOWEV=1` instala `module_watch` em três nativos expostos pelo SwiffPlayer
(`updateAccountLoginFlow` 0x70502798, `getAccountLoginFlowState` 0x7050157d, `getLoginState`
0x705045b6) **na primeira chamada de vt[0x54]**, antes de qualquer carga do filme:

```
[flowev] watches instalados: upd=… flow=… st8=… lst=… (try=1)
```

Em toda a rodada (200 s) **não há uma única linha** `[flowev] updateAccountLoginFlow` /
`getAccountLoginFlowState` / `getLoginState`. Ou seja: o estado do flow fica congelado em 2 porque
**ninguém o avança**, e o "flowstate: N" que o filme mostra vem do próprio conteúdo do SWF, não de um
poll. Consequência direta para a leitura do card anterior: a frase "o filme espera host->vt[0x54]()"
é verdadeira *no código do filme* (bloco `L_7054a0cf`), mas **esse bloco só roda quando
`updateAccountLoginFlow` é chamado** — e ele não é.

### 2.2 Quem chama `vt[0x54]` (histograma por endereço de retorno)

```
[flowev] hist vt54=2000 chamadores(ret:n):
   004b4961:1983   7054a0d6:9   004b3dbc:2   004b441c:2   004b3e10:2   0066f0ec:1   0078dfd3:1
```

* `004b4961` = tick do EABackend (0x4b492f) — 99% das chamadas.
* `7054a0d6` = **estado 2 do flow do filme** — 9 chamadas, todas vindas do shim `FLOWDRIVE=1`.
* `004b441c` = máquina de estados 0x4b43b6 (2 chamadas, depois do flow ir a 3).
* **Nenhuma** chamada espontânea do filme.

### 2.3 `vt[0x58]` (0x4b3dfd) — o braço de notificação — e o "sai cedo com f168=0x14"

Código (fn_004b0000.c, `f_004b3dfd`, EABackend[22] vftable 0xd565b4):

```
4b3e0d: call [eax+0x54]           ; conta logada? senao ret
4b3e14: eax = [esi+0x168]
4b3e1c: (f168 & 0x14) == 0x14 ?    ; SIM -> ret SEM postar
4b3e26: f168 |= 8
4b3e35: obj = new(0xc); obj->vt = 0xd56454; obj->[8] = this   ; listener
4b3e4b: conn = vt[0xa0]()
4b3e56: conn->vt[0x5c](obj)       ; registra; se falhar -> codigo 1002 (0x3ea)
```

Medido com `NOTIFY=1` (wrappers de símbolo, §5):

```
[notify] vt[0x58] #1 eb=0x1004b870 f168=0x00000005 vt54=1 early=0
[notify]   -> f168=0x0000000d        (bit 3 = 8 ligado => chegou ao fim, registrou)
[notify] vt[0x58] #2 eb=0x1004b870 f168=0x00000025 vt54=1 early=0
[notify]   -> f168=0x0000002d
```

Respostas:

1. **Que evento `(5,x)`?** Nenhum. `vt[0x58]` **não posta evento no barramento**: ele cria um
   objeto listener (vtable 0xd56454) e o registra na conexão (`conn->vt[0x5c]`). O evento que o
   filme recebe é o *callback desse listener*, não um `(5,0)`. Quem posta no barramento
   `[0x11df164]->vt[0x14]` são outros braços: `0x4b480c` (conta logada) posta **(12,4)**;
   `0x4b3da1` posta **(5,2)** ("não logado"). O `(5,0)` do card anterior não existe no exe:
   `0x8b1e21` é o **construtor** do objeto de evento e só é chamado com id=2 em dois sítios
   (0x4b3dde e 0x8facd8).
2. **Por que "sai cedo com f168=0x14"?** Nesta linha de comando o `0x14` **não acontece**: o anel
   medido é `0x1 → 0x3 → 0x5 → 0x2d → 0x35` (§3). O guarda `(f168&0x14)==0x14` é a condição
   "conta **e** soldado já logados — não há o que notificar", e ele é *correto*, não o bug. Na
   rodada antiga (com `+autoLogin 1`) o `enter` logava a conta antes de o filme existir, então
   `f168` já tinha 0x14 quando o braço rodava: a notificação era suprimida porque **o front end
   ainda não estava vivo** — é ordem, não evento faltando. Aqui, sem `+autoLogin`, `vt[0x58]` roda
   (`early=0`) e registra o listener, mas isso por si só não move o flow: quem move é o
   `updateAccountLoginFlow` do filme (§2.1).

### 2.4 O shim que fecha a lacuna (`FLOWDRIVE=1`, ROTULADO)

`FLOWDRIVE=1` chama o **corpo do estado do flow** (0x70504f7a com `[0x7064a2cc]`, exatamente o que
`updateAccountLoginFlow` chama) uma vez por tick do EABackend, enquanto `2 ≤ state < 100`:

```
[flowdrive] #1..#8  state 2 -> 2   (f168 sem bit2)
[flowdrive] #9      state 2 -> 3   (f168=0x5: conta logada)
[flowdrive] #10     state 3 -> 3
[flowdrive] #15     state 3 -> 4
[flowdrive] #18     state 4 -> 5
[flowdrive] #20     state 5 -> 6
[flowdrive] #22     state 6 -> 100          <== "Done!"
```

É um shim: o caminho natural é o timer/EnterFrame do filme, que não roda nesta build
(§2.1). O que ele **prova** é que o resto da cadeia (máquina de estados do EABackend, `vt[0x58]`,
login do soldado, FESL persona, Theater) está inteiro e funcional quando a ordem é obedecida.

---

## 3. Tarefa 2 — `soldierName` no `enter`: medido, com o caminho real

### 3.1 O caminho da conta (`Backend::connect 0x401f58`) está vazio por construção

`0x401f58` lê três strings do `SettingsRepostitory` (`[0x11df15c]->vt[0x40]` → `jmp 0x856cb8`):

```
push 0xd24dd7 ("" — secao)  push 0xd250e8 "eaAccountName"
push 0xd24ded ("" — secao)  push 0xd250f8 "eaAccountPassword"
push 0xd24dee ("" — secao)  push 0xd2511c "soldierName"
```

Medido na rodada FB (`OPTDBG=2`, no instante do CONNECT) — o store de ids (`[0x115ca84]`) está
**inteiro zerado** e o repositório devolve vazio:

```
[opt] CONNECT(pre) settings=1003ed50 repo=1003f230
[opt]   setbits=00000000|00000000
[opt]   id48 set=0 f=0.000        (id 0x48 = "soldierName" no registro de opções, 0x40ccdb)
[opt]   repo.get("soldierName") -> 10042db8 ""
```

`+soldierName POCHero` na linha de comando **não** cai nesse store antes do connect (o parser de
opções roda depois), e `SettingsManager.stringSet` do `.con` escreve noutra rota (confirmado nas
rodadas GT39/GT40/GT41 do card anterior). Ou seja: `a1=a2=a3=""` em 0x401f58 é o que o dado diz —
o cmdline não é o caminho do nome.

### 3.2 O caminho do FILME: `loginSoldier` → `vt[0x2c]` → `enter(…, …, nome)`

O filme expõe o nativo `loginSoldier(name)` (string `0x705f5f10`). O host que ele chama é
**EABackend vt[0x2c] = 0x4b37ac** (lido inteiro): monta **duas strings vazias** (0xd5340a/0xd5340b,
conferidas no PE) e chama `vt[0x28]` (`enter 0x4b3b1a`) com o **terceiro** argumento igual ao nome
recebido — `enter` grava esse argumento em `[eb+0x1c0]`.

`SLOGIN=<nome>` faz exatamente essa chamada (uma vez, quando o flow chega a 100):

```
[slogin] flow=100: chamando EABackend vt[0x2c] 0x4b37ac(eb=0x1004b870, "POCHero") = loginSoldier do filme
[slogin]  -> eax=0x1004ba01 | state180=1 17c=1 f168=0x00000035 | s188="" s1a4="" s1c0="POCHero"
```

`s1c0="POCHero"` é o `a3` do `enter` — o nome que faltava. `state180=1`, `17c=1` = o `enter` de
soldado rodou; em cascata veio `f168=0x35` (bits 0x4 conta + 0x10 soldado) e o
`NuLoginPersona {name=POCHero}`.

**Conclusão da tarefa 2:** o nome não se perde "antes do enter" — ele **não tem por onde chegar**
no caminho da conta; o caminho previsto é o `loginSoldier` do filme, `vt[0x2c]`. O `enter` foi
medido recebendo `POCHero` por esse caminho. O override `SOLDIERNAME=` (wrapper no símbolo
`sub_00856cb8`) fica disponível como knob, mas não foi necessário e não é o caminho natural.

---

## 4. A cascata, na ordem medida (GATE3)

```
f168 0x00000001 -> 0x00000003   (bit1: "não logado", posto por 0x4b3da1)
f168 0x00000003 -> 0x00000005   (bit2 = 0x4: conta logada) | flow state=2
f168 0x00000005 -> 0x0000002d   (bit3 = 0x8: vt[0x58] registrou o listener) | flow state=3
f168 0x0000002d -> 0x00000035   (bit4 = 0x10: soldado logado) | flow state=3
   ... flow 2 -> 3 -> 4 -> 5 -> 6 -> 100
->N req acct 0xc000000d {TXN=NuLoginPersona, name=POCHero}
<-N res acct 0x8000000d {TXN=NuLoginPersona, lkey=POC-PLKEY-0001-1, personaId=1, name=POCHero}
<-N USER {NAME=POCHero, CID=1, TID=2}
```

`[census]` do último frame apresentado: `present 800: draws=46 shader=0 ff=46 ui=45 lines=1 rt=0
tris=1240 | vsc=0 mat=0 | fx mat=0 vec=0 | xform V=0 P=0 W=0`.

---

## 5. Instrumentos novos (todos OFF por padrão)

| knob | onde | o que mede |
|---|---|---|
| `FLOWEV=1` | `pool_local_probe.c` (`lp_gt_vt54`) | histograma dos chamadores de `vt[0x54]` por endereço de retorno; transições de `f168` com o estado do flow no mesmo instante; `module_watch` (instalado na 1ª chamada de vt[0x54]) em `updateAccountLoginFlow`/`getLoginFlowState`/`getLoginState` |
| `NOTIFY=1` | wrappers de símbolo `sub_004b3dfd` / `sub_004b480c` / `sub_004b4863` | `vt[0x58]` (f168 antes/depois, early-exit), `vt[0x3c]` (conta logada), `vt[0x5c]` (soldado logado) |
| `OPTDBG=1\|2` | `sub_0040108c` (thunk de `Backend::connect`) | dump do store de ids (`[0x115ca84]`, bitmask 0x138/0x13c, floats) e, em `=2`, `repo.get()` das 5 chaves via `0x856cb8` |
| `SOLDIERNAME=<nome>` | wrapper no símbolo `sub_00856cb8` | responde o read-point do repositório com `<nome>` quando a chave está vazia (não usado no gate) |
| `FLOWDRIVE=1` | `lp_flow_drive` (dentro do tick, via vt[0x54]) | **shim rotulado**: chama 0x70504f7a(flow) enquanto `2 ≤ state < 100` |
| `SLOGIN=<nome>` | `lp_slogin` | **shim rotulado**: faz a chamada do filme `vt[0x2c]` (0x4b37ac) com `<nome>` quando o flow chega a 100 |

`build_f3d.sh`: quatro símbolos passaram a ser renomeados com `objcopy` (`sub_004b3dfd`,
`sub_004b480c`, `sub_004b4863` no shard 0x4b; `sub_00856cb8` no shard_0004) porque são chamados
DIRETO (call/jmp rel32 → chamada C depois do lift) e `dispatch_patch` não os vê.

`R_21E7315F_pair.sh`: `GLDUMP=${GLDUMP:-900,1400,2000}` (antes era fixo, ignorava o ambiente).

---

## 6. O que ficou aberto (nomeado)

1. **O ActionScript do filme não executa os nativos nesta build.** `updateAccountLoginFlow`,
   `getAccountLoginFlowState` e `getLoginState` têm 0 chamadas em 200 s de rodada, embora o
   `module_watch` esteja instalado desde a primeira chamada de vt[0x54]. Sem isso, o login só anda
   com `FLOWDRIVE`/`SLOGIN`. O próximo card deve achar por que o timer/EnterFrame do SWF não
   dispara (ou quem deveria chamar o nativo) — é o último elo "natural" que falta.
2. **A apresentação para no frame 800** nas rodadas longas (último `[census] present 800`, nenhum
   frame depois; `GLDUMP=900/1400/2000` nunca dispara). Depois do login de persona o cliente para de
   apresentar — não investigado aqui.
3. **`mat=0` / PNG `e4f663df…`** segue a cadeia de render (outro card); os frames 700..799 são
   `1cfe5fed…` e o 800 é `e4f663df…`, ambos na lista de excluídos, com `tris` variando mas pixels
   idênticos.
4. Rodadas FE1/FE2/FA/FB/FC (antes dos shims de flowdrive) tiveram tempestade de faults
   (24k..97k, rip RendDX9 0x701bf22d / 428 por relatório) e uma delas crashou em
   `renddx9.dll sub_701bf22d+0xb8` (`rc=139`). As rodadas com o flow avançando ficaram em
   278..467 faults e sem crash — não foi investigado se é causa ou coincidência.
