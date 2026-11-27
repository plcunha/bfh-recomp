# R318 — card t_ecee9622: por que o cliente carrega o nível e ainda NÃO desenha o mundo

Binário de gate **`/tmp/bfh-view`**, 594 729 976 B, md5 `c0f0670a1dbfdeb480fc61eba0e1e587`
(`SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-view ./build_f3d.sh`; só `win32_ext.c` mudou).
`python/bf2/__init__.py` continua `612c22961dcc64fd13ed129175d6c4f7`.
Rodadas: R317A (receita do gate sem `FORCELEVEL`), R317B–R317H (medidas),
**R318A/R318B** (gate com `FORCEVIEW`). Logs em `/tmp/R31*_client.log`.

## 1. O que ficou PROVADO (medido)

### 1.1 `Game::loadLevel` roda no cliente e "ativa" o mundo
Receita R316A (`TAG=… BIN=… FORCEJOIN_QUIT_AT=1400 CLIT=260 ./R290_pair.sh`) **+**
`FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1`:

```
[forcelevel] GameClient vt[0x20]=0x0046d743 (STUB xor al,al;ret 4)
[forcelevel] LevelManager[0x116f628]=0x157b1d10 vt=0x00d7278c vt[0x14]=0x0051415e (startLevel)
[forcelevel] GAME path: game mode do GameClient = "gpm_tdm"
[forcelevel] factory Game(0x44ea40) id=1 -> 0x15d34e60 vt=0x00d6bf44
[forcelevel] Py_IsInitialized=0x0 Py_Initialize -> eax=… tstate=…
[forcelevel] Game::loadLevel(0x4e8f5f) this=0x15d34e60 -> eax=0x00000001 al=1 | depois [+110]=2
```
Ou seja: `startLevel` completa (`al=1`), o `Game` fica em estado "mundo ativo"
(`[game+0x110]=2`) e **`ClientGameLogic::startLevel` escreve o byte de render**
(`0x515567: mov byte [ebx+0x50], 1`).

### 1.2 A "view" do laço de frame troca para `BetweenRoundsLogic`
Instrumento novo (win32_ext.c): `VIEWWATCH=1` / `VIEWDUMP=1` imprimem `[0x115cdc8]`
(o objeto que o laço de frame dirige: `view->vt+0x28` update, `+0x2c` beginRender,
`+0x30` forward, `+0x34` endRender, medido em `0x406eca`).

```
[viewwatch] dispatch 2    : view=0x11279a70 vt=0x00d5a164   (MainMenuLogic)
[viewwatch] dispatch 1050 : view=0x16032c90 vt=0x00d5ac4c   (BetweenRoundsLogic)
```
A troca acontece **no dispatch em que o `loadLevel` roda** (1050). Vtables
resolvidas por RTTI (script `peprobe.py`/`vtbyclass.py` no scratch):
`0xd5a164 = .?AVMainMenuLogic@hfe@dice@@`, `0xd5ac4c = .?AVBetweenRoundsLogic@hfe@dice@@`,
`0xd7278c = .?AVClientGameLogic@hfe@dice@@` (3 vtables), `0xd6fb64 = GameClient`,
`0xd6bf44 = GameServer`, `0xd45718 = BF2Render`, `0xd707ac = world::PlayerManager`,
`0xd4452c = Demo`, `0xd593c4 = SwiffHost`, `0x70387094 = renderer RendDX9`.

Layout da view (menu e between-rounds, idêntico):
`+0x0c = SwiffPlayer (0x705eb6c4)`, `+0x10 = SwiffHost (0xd593c4)`,
`+0x14 = renderer RendDX9 (0x70387094, +0xd8=BeginFrame 0x7018bf35, +0xdc=Present 0x7018a523)`.
**Nenhuma outra classe do exe tem esse layout + BeginFrame no `+0x2c`** — varredura
de todas as 5537 vtables com RTTI (`vtscan.py`): só `MainMenuLogic` e
`BetweenRoundsLogic` casam. Não existe uma "view de jogo" separada.

### 1.3 O render de mundo do frame é uma LISTA VAZIA
`0x41005d` (bloco de render do laço de frame, `sub_00401078_full.c`):
```
[esi+0x18] = BF2Render -> vt+0x20 (0x472bf9)
            -> vt+0x1c (0x472c98, renderFrame)
cmp dword [0x116e390], 0            ; GameClient existe?
je  0x410093
mov ecx, [esi+0x1c]                 ; <-- GERENCIADOR DE VIEWS
call 0x4886b5                       ; renderiza cada elemento de [ecx+0x20..+0x24)
```
`0x4886b5` percorre um vetor de elementos de **0x90 B** (`imul …,0x90`) em
`[gerenciador+0x20 .. +0x24)`; para cada: `obj=[elem]`, se `obj->[0x34]!=0` (caminho
3D) chama `obj->vt+0xe8`, `obj->vt+0xd8`, `0x4128d2(obj+0x1f4, elem+0x40)`,
`0x6592e3(obj)`, senão `obj->vt+0x80`; fecha com `obj->vt+0x54(0,0x80000000)` e
`0x48955d(&mgr+0x1c, 0)`.

Medido em **todas** as rodadas com `VIEWDUMP` (d=1050 e d=1500/1600):
```
engine[0x115ca84]=0x1003ec00 +18=0x100e5da0 vt=0x00d45718 (BF2Render)
                            +1c=0x10042f20 vt=0x00000001 list=[0x0..0x0) n=0
```
⇒ **a lista está vazia: nada de mundo é submetido**. É este o muro, com endereço.

### 1.4 As duas guardas que NÃO são o problema
* `BF2Render::renderFrame (0x472c98)` só segue se
  `[0x116f628]->vt+0x23c` (que é `mov al,[ecx+0x50]; ret` = `0x50412e`) for != 0.
  Medido: **`cgl+0x50 = 1`** depois do `loadLevel` (o `startLevel` seta em `0x515567`).
* `[engine+0xf8] = Demo (0xd4452c)`; `Demo+8` (caminho de demo/playback do
  `renderFrame`) = **0** — é o caminho normal (não-demo), não é o muro.

### 1.5 Não há local player — e criar um NÃO resolve sozinho
`[0x11fd0b4] = world::PlayerManager (vt 0xd707ac)`; `vt+0x30 = getLocalPlayer`
é literalmente `mov eax,[ecx+0x6c]; ret` (`0x4f528c`). Medido: `0`.

Knobs novos em `win32_ext.c`:
* `FORCEVIEW=new` + `NEWPLAYER_ARG=<hex>`: chama `PlayerManager::createPlayer`
  (`0x4f52e1`: `new 0x9a8` + ctor `0x6bfa5d` + `this->vt+0xc0`) e instala como local
  (`0x4f5290` = `[pm+0x6c]=p`; o setter devolve 0 no nosso caminho — o campo é
  escrito à mão e o efeito é medido pelo getter).
* `FORCEVIEW=obj|level`: instala o `ClientGameLogic` existente como view do frame.
* `FORCEVIEW=<id hex>`: chama `0x4074b4` (o `setGameMode` do engine:
  `[0x11df160]->vt+0x30(mode, 0x1d8b4, 0)` e `[0x115cdc8]=resultado`).
* `VIEWWATCH` / `VIEWDUMP` / `VIEWDUMP_AT=<dispatch>`.

Medido (R318A/R318B):
```
[forceview] PlayerManager(0x100a7840)::createPlayer(arg=0x0) -> 0x17c03ab0 vt=0x00df363c
[forceview] setLocalPlayer -> getLocalPlayer(0x4f528c)=0x17c03ab0 [pm+0x6c]=0x17c03ab0
```
`0x00df363c = .?AVPlayer@hfe@dice@@` — o Player é real. Mesmo assim:
`list n=0`, `SetTransform=0`, census 82 draws / 81 UI / 1 line / 1626 tris
(até present 1920). **Falta o passo que registra uma "view" (elemento de 0x90 B)
para o player/câmera.**

### 1.6 Instalar o `ClientGameLogic` como view = crash (negativo medido)
`FORCEVIEW=obj` (R317D): a `ClientGameLogic` **não tem** o layout de view
(`+0x0c=0`, `+0x10=0`, `+0x14` aponta para dentro de si); o laço para em
`present 1080` e o run morre com 460 host faults. Serve como prova de que a view
de UI e a game logic são objetos diferentes.

## 2. Gate (R318B, `FORCEJOIN_QUIT=0`, `CLIT=140`)
```
presents: 60 120 … 1860 1920   (32 presents)
host faults: 535   [faulttotal] não chegou ao teto
SetTransform: 0 ocorrências   xform V=0 P=0 W=0
[census] 1400: draws=82 shader=0 ff=82 ui=81 lines=1 rt=0 tris=1626
PNGs: 400 f3a177d8, 900/1200 dc8d37e7, 1400 e4f663df
```
**NÃO PASSA** no critério do card (`SetTransform(PROJECTION) > 0` e tris de mundo).
O que passa: nível carregado (`loadLevel al=1`, `[game+0x110]=2`, `cgl+0x50=1`),
render vivo até 1920, faults < 1000.

## 3. Próximo passo (card seguinte), com endereço
Achar **quem escreve** `[gerenciador+0x20..+0x24)` (o vetor de views de 0x90 B,
gerenciador = `[engine+0x1c]`, objeto em `0x10042f20`, dtor `0x4164a2` que destrói
`+0x0c` via `0x4140da` e `+0x1c` via `0x415d2b`):
1. armar um watch de escrita em `0x10042f40`/`0x10042f44` (o runtime já tem
   `watch_arm()`, usado pelo `BKWATCH`) e ver se algum caminho escreve;
2. se ninguém escreve no nosso fluxo: procurar a API "add view/viewport"
   (`imul …,0x90` só aparece em `0x4888xx–0x4895xx`, ajudantes de vetor, e em
   `0x4d4567` que é um sort de registros de 0x90) e o ponto do código do
   `ClientGameLogic` que a chama quando um player tem câmera/control object;
3. o Player criado com `NEWPLAYER_ARG=0` não tem câmera/kit (o ctor `0x6bfa5d`
   recebe 1 argumento — provável nome/`PlayerCreateInfo`); o próximo teste é
   criar com o argumento certo e ver se a view aparece.

Sem esse registro, `0x4886b5` nunca entra no laço e não existe
`SetTransform(PROJECTION)` — por construção, não por falta de shader.
