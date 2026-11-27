# R255 (card t_05fd9e83) — o diálogo do "OK" é o popup do front end, e o texto dele é **vazio** (medido); o que mata o `GameClient` é o `popup_ok` que o PRÓPRIO filme dispara em present 820 — e ele só aparece quando o join é forçado ANTES dele

Binário de medida **`/tmp/bfh-r217`** (594 698 824 bytes, `build_f3d.sh` incremental a partir de
`/tmp/bfh-r205`; `python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7`, intocado; nenhum shard
instrumentado). Rodadas: **R250A** (baseline, `MATCH=/tmp/match24`), **R251A/R252A** (sonda nova
`TXTT=1`, `/tmp/match25`), **R253A** (`+logIntoSoldier`, `/tmp/match26`), **R254A**
(`FORCEJOIN_AT=900`, `/tmp/match27`).

## 1. Resumo — o que era o "diálogo" e por que ele aparecia

O painel com o "OK" **não é uma caixa de erro com mensagem**: é o popup do `PopupHandler` do próprio
filme Flash (`mainMenu_west.dfm`). O filme escreve o texto dele em **duas chamadas** e o texto que
chega é a **string vazia**:

```
present 820   Use of DEPRECATED method: _root.showPopup. Use PopupHandler.showPopup instead.
present 820   PopupHandler:setCallbackFunction - m_object = _root.
present 820   PopupHandler::setupOkPopupLinkButton.
present 820   <<<<<<<<<<<<                       <- (titulo/texto que o AS repassa)
present 820   text = ''                          <- o CAMPO DE TEXTO do popup, vazio
present 820   -------------- popup_ok ---------------   <- o OK dispara SOZINHO
present 820   okPopupLinkButton.visible = false.
```

(Não é o `mbstowcs`: em present 820 o único texto que o filme *desenha* é `"LinkButton"`; o texto do
popup nunca vira glyph porque é vazio.)

Esse `popup_ok` cai no handler do host — `sub_004f29fb` (retorno `0x4f2ac9` → `sub_004f2565`
`GameClient::shutdown`) — e é ELE que derruba o cliente de jogo. O clique do card anterior chegava
depois: o estrago já tinha acontecido em present 820, sem clique nenhum.

**A condição, medida por A/B no MESMO binário (só `FORCEJOIN_AT` muda):**

| `FORCEJOIN_AT` | present 820–840 | `GameClient::shutdown` | md5 por frame |
|---|---|---|---|
| **400** (gate) | `_root.showPopup` → `popup_ok` → `okPopupLinkButton.visible=false` | **sim** | `f3a177d8`(400) · `b787881f`(900/1400) — o ciclo |
| **900** | `Number of soldiers: 1` → `Adding soldier name: POCHero` → `Soldier( mcSoldierEntry1 ) is selected` | **não** (nenhum `4f2565` no log) | **`dc8d37e7…`** em 900/1000/1100/1200/1300/1400/1600/2000 |

Ou seja: **o popup é a reação do front end ao `GameClient` criado embaixo dele**. Com o join em 400 o
cliente de jogo nasce antes do popup, o `popup_ok` (que no jogo real é inofensivo: no menu não existe
`GameClient`) encontra um `GameClient` vivo e o desliga. Forçando o join **depois** do popup (900), o
`popup_ok` não aparece, o `GameClient` sobrevive, e o front end **sai do ciclo de imagens**.

## 2. Como isso foi medido (instrumento novo: `TXTT=1`)

O filme fala: o `SwiffPlayer` manda todo `trace()` do ActionScript para o `_vsnprintf` do host
(call site **0x7058754a**) e desenha todo texto por `mbstowcs` (call site **0x70583364**). O knob novo
`TXTT=1` (em `win32_ext.c`, `txt_dbg()`) dumpa **os dois** com o endereço de retorno:

```
[txt] _vsnprintf site=0x7058754a len=26 "SOLDIERLOGINSTATUS: false."
[txt] mbstowcs   site=0x70583364 len=11 "Choose hero"
```

Labels que o filme realmente desenha nesta rodada (`mbstowcs`, ordem de carga): `Choose hero`,
`Your heroes`, `VIP INVITATION`, `You have been invited to the following server(s). Mark the ones
you.are interested in joining.`, `PROCESSING`, `Tooltip ...`, `1.42.217478.0 `, `LinkButton`,
`Soldier name`, `POCHero`.

## 3. A cadeia do filme, em ordem de present (R251A/R252A, `FORCEJOIN_AT=400`)

| present | trace (texto literal do ActionScript) |
|---|---|
| 1 | `LOGIN.` → `PopupHandler.showPopup.` → `PopupHandler:setCallbackFunction - m_object = undefined.` |
| 1 | `flowstate: 1` … `6` → `### TEXT IS Initializing/Connecting/Logging in account/Retrieving soldiers list/Downloading soldiers data/Waiting for soldiers data` (count 0..5) |
| 20 | `flowstate: 100` → `### TEXT IS Done! count is 6` → `>>>>>>>>>>>>  showNoPopup!` → `AfterLogin.` |
| 20 | **`SOLDIERLOGINSTATUS: false.`** → `PopupHandler::popup_default.` → `SPLASH SCREEN.` |
| 700 | `checkAutoLogin.` → `soldier should go to character selection.` → ` * * * * CuStomization done * * * ` → `autoLoginSoldier continues to flashmenu.` |
| **820** | **`_root.showPopup` (DEPRECATED) → `text = ''` → `popup_ok` → `okPopupLinkButton.visible = false`** |
| 840 | census vira 15 draws (o popup na tela): `f3a177d8`(400 logo) → `b787881f`(900) |

## 4. Correções na origem (nossos erros, não do cliente)

**(a) Magma `POST /relationships/status/nucleus:1` — A/B do corpo.** O cliente negava
`UpdateUserStatusTransaction request denied with error: 6003 - N/A` a cada sessão com o corpo
`<relationship><status>ACTIVE</status></relationship>`. Varrendo as formas que os parsers dele aceitam,
uma por requisição (`magma_https.py::_REL_BODIES`, com o variante logado):

| variante | corpo | resultado no cliente |
|---|---|---|
| 0 | `<success></success>` | **nenhuma linha de "denied" — ACEITO** |
| 1 | `<update><status>ACTIVE</status></update>` | `denied with error: 6003 - N/A` |
| 2 | `<relationship><status>ACTIVE</status></relationship>` (o antigo) | `denied with error: 6003 - N/A` |

A variante 0 entrou como a resposta de `/relationships/` no `magma_https.py`. Isto **não** era a causa
do popup: em R252A a variante 0 já estava no ar e o popup apareceu igual em present 820 (medido).

**(b) `+logIntoSoldier 1 +eaAccountName POCHero +eaAccountPassword poc` (R253A): NEGATIVO.** O
`SOLDIERLOGINSTATUS` continua `false` e o `PopupHandler::popup_default` continua em present 20. As
chaves existem (BF2.cpp, 0xd250f8..0xd2511c, lidas em 0x40219f via `[0x11df15c]->vt[0x50]`), mas não
mudam o estado que o filme lê.

**(c) join depois do popup (R254A): a correção que faz o cliente sair do ciclo** — §1.

## 5. Prova por imagem e census

```
R252A (FORCEJOIN_AT=400, o gate):        R254A (FORCEJOIN_AT=900)
  frame_0400  f3a177d8  (logo BATTLE)     frame_0900  dc8d37e7
  frame_0900  b787881f  (popup)           frame_1000  dc8d37e7
  frame_1400  b787881f  (idem)            frame_1100..1600  dc8d37e7 (8 PNGs, todas iguais)
  [census] 15 draws · ui=13 · lines=0 · tris=596   [census] 37 draws · ui=28 · **lines=4** · tris=656
  mat=0 V=0 P=0 W=0  (constante)                    mat=0 V=0 P=0 W=0  (constante)
```

O PNG de `frame_1200` (R254A) mostra a **lista de heróis do front end com o nosso soldado** — "BATTLE"
no canto e a entrada `POC Hero` com o "1" — e o `mbstowcs` confirma o texto que o filme desenhou:
`Soldier name` + `POCHero`. **Não** há geometria de mundo (mat/V/P/W seguem 0): o cliente saiu do ciclo
de imagens e parou na seleção de herói, um estado novo e não repetido.

Ressalva medida: em present **1920** (fim da rodada, `timeout 300`) aparece um `sub_004f2565 + 0xa6` no
backtrace de um dtor de container (`[t47] DTORGUARD`), junto de uma rajada de `host fault` com `rip`
novo — é o **teardown do processo** no timeout, não o `popup_ok` de present 820: de 900 a 1900 o
`GameClient` ficou vivo e o census não mudou.

## 5b. O front end agora é dirigível (R256A) — e onde o `shutdown` volta a aparecer

Rodada `R256A` (`FORCEJOIN_AT=900`, `CLIT=600`, `GLDUMP=900,1200,1600,2000,2400,2800,3200`,
`BFH_MOUSE="1400:click:900,228"`): o clique em **(900,228)** — a linha `mcSoldierEntry1` da lista de
heróis — **acerta** o filme:

```
present 1400  ##### Clickonce is false so set to true.
present 1400  deselect items.
present 1400  _root.CharacterSelection.mcList.mcSoldierEntry1  is the i and itemtoexclude is
              _root.CharacterSelection.mcList.mcSoldierEntry1.
```

e o frame muda de verdade: `dc8d37e7` (900/1200) → **`6d97c2a2`** (1600), census 37 draws/656 tris →
**46 draws / ui=33 / tris=906** (aparece um painel novo vazio em 928,254–1263,327). O `mat/V/P/W`
continuam 0.

Depois disso, **por volta de present 1920**, o mesmo caminho do host roda de novo, mas por outra
entrada (sem nenhum trace de popup entre 1600 e 1920): o backtrace do `[t47]` traz
`0x4f2ac9 (sub_004f29fb+0xce)` ← `0x6d8a59` ← `0x958f57` ← `0x8b990e` ← `0x8b9971` ← `0x66efb6` ←
`0xbc8c3a` ← `0xbd4218` ← `0x699aca` — ou seja o **mesmo handler do host** (`sub_004f29fb` →
`GameClient::shutdown 0x4f2565`), agora disparado pelo caminho do engine (`0xbd420f`), e o cliente
volta ao spin conhecido do container `0x69a970` (`present` para em 1920). O próximo card precisa
saber disto: **a cadeia do card anterior é o handler genérico de saída do host, não exclusiva do
"OK"** — ela aparece uma vez pelo `popup_ok` (820, com join em 400) e outra pelo engine (~1920).

## 6. O que fica para o próximo card

- O cliente agora **está** na tela de seleção de herói (`dc8d37e7`, 37 draws). O passo seguinte é o
  botão de jogar: selecionar `mcSoldierEntry1` (`POCHero`) e confirmar. É input de UI (mouse/tecla em
  coordenada do filme), não mais rede.
- `GameClient::shutdown` só volta a rodar se o `popup_ok` do `PopupHandler` disparar; com o join em
  900 ele não aparece em 1900 presents. Se aparecer de novo, o endereço a guardar é `sub_004f29fb`
  (o handler do host) e não o `0x4f2565`.
- Knob novo deste card: **`TXTT=1`** (`win32_ext.c`) — dumpa `mbstowcs` 0x70583364 + família
  `sprintf` do SwiffPlayer com o call site. Foi o instrumento que abriu o filme; usar sempre que a
  pergunta for "o que a UI está mostrando/pensando".
- Script novo: `R253_pair.sh` (igual ao `R210_pair.sh`, mas com `CMDLINE` e `FORCEJOIN_AT` por env).
