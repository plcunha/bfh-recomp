# t_ce534133 — a UI do "scoreboard" não é submetida porque ela nunca é RENDERIZADA

Binário: `/tmp/bfh-t918` (o mesmo do card pai). Receitas novas: `R_CE1.sh` … `R_CE4.sh`
(`CLIT=300`, ~6 min cada). Logs: `/tmp/CE1..CE4_client.log`;
excertos nesta pasta (`fxtrace_402_403.txt`, `census_ingame.txt`, `swf_tick_CE4.txt`,
`frame_0402.png`).

**Resumo de uma linha**: a premissa do card ("401+ é a tela de scoreboard e a UI dela não é
submetida") está **falsificada por medida**. O scoreboard é um *overlay do HUD nativo*
gateado por `ScoreboardShow` — o guest resolve os `.tga` dele todo frame porque o
*HUD builder reavalia a textura variável das duas figuras de bandeira*, escondidas, não
porque esteja desenhando. O funil de 2D está vivo e vazio (recebe só o triângulo de
composite), e o filme Flash do front end para de ser avançado antes do nível começar.

---

## 1. O frame de 401+ inteiro (FXTRACE=402,403 — todas as chamadas ao device)

`/tmp/CE2_client.log`, 20 chamadas por frame, **idênticas** em 402 e 403
(`fxtrace_402_403.txt`):

```
BeginScene
SetRenderTarget 0 30007ac0            (superfície de textura -> rt=27)
Clear 0 0 7 0 3f800000 0
SetRenderState 22 ff000000
SetStreamSource 0 300132e0 0 20
SetIndices 30013460
SetVertexDeclaration 30001b80
DrawIndexedPrimitive 4 0 0 110 0 1f4      -> #1 esfera de fundo (500 tris)
SetStreamSource 0 30013500 0 20
SetIndices 300135c0
SetVertexDeclaration 30001bc0
DrawIndexedPrimitive 4 0 0 4 0 2          -> #2 quad (2 tris)
Clear 0 0 2 0 3f800000 0                  (só depth)
SetRenderTarget 0 30002470                (back buffer)
SetStreamSource 0 30002380 0 18
SetVertexDeclaration 30002340
DrawPrimitive 5 0 1                       -> #3 triângulo full-screen (composite)
[3]Release 30004310
StretchRect 30002470 0 30007ac0 0 0
SetStreamSource 0 30013500 0 20
SetVertexDeclaration 30001bc0
DrawIndexedPrimitive 4 0 0 4 0 2          -> #4 blit do guest
EndScene
```

O que **não** existe nesse frame (e que as hipóteses do card supunham):

* `ID3DXEffect::Begin/BeginPass/CommitChanges`: **não medido diretamente** — o `FXTRACE`
  imprime só chamadas de *device* (a interface de efeito é filtrada em `fxtr_dev`), e as
  duas rodadas com `D3DXFXLG=1` desenhadas para delimitar a janela do frame (`CE5`,
  `CE5B`) morreram na virada 400→401 (`rc=137`, timeout, o spin conhecido `eip=0x006d5f09`)
  sem chegar a 402. O que a medida mostra é mais forte que isso: (a) o frame tem
  **exatamente 4 draws** e todos são a cena; um passe não-`BeginPass`ado não *apaga* draw
  calls que o guest teria emitido — ele os deixaria lá; e (b) no runtime o próprio HLE do
  efeito responde **S_OK sempre** (`com.c`, `case 63/64/65: Begin/BeginPass/CommitChanges ->
  0`), então o estado "passe não começado" não existe nesta build. Os contadores por frame
  também dão `fx mat=0 vec=0` em 360–400.
* `SetTexture` — **zero** (o `TEXLOG=400,401,402` não imprimiu uma linha).
* `SetTransform` / `SetVertexShaderConstantF` / `SetPixelShaderConstantF` — zero
  (`vsc=0 mat=0` no `[census]`).
* `DrawPrimitiveUP` — zero.

Ou seja: o funil só vê 4 draws de geometria de cena e nenhuma chamada de UI. Não há
geometria de UI "montada e descartada": **nada é produzido**.

## 2. O coletor de 2D que desenha a UI está VIVO — e vazio

O triângulo de composite (#3, `pt=5`) sai pelo mesmo ponto por onde saem os draws de UI do
menu: `site=0x7001e428` (retorno da chamada `call *0x144` do wrapper de
`DrawPrimitive` do RendDX9, VA `0x1001e428`). No menu esse mesmo site faz 9–12 draws de UI
por frame (`[census] present 40: draws=9 ... ui=9`, `raw x=[-0.5 20479.5]` = grade de
1/16 px).

```
present  40: draws=9   ui=9   rt=0   tris=298      <- menu (UI desenha)
present 360: draws=66  ui=0   rt=65  tris=66037    <- nível, ZERO UI
present 400: draws=66  ui=0   rt=65  tris=66037
present 420..2820: draws=4 ui=0 rt=2 tris=505      <- 401+ (4 draws, ZERO UI)
```

Portanto o problema não é o *sink* (o batch de 2D é esvaziado a cada frame), nem o device,
nem o efeito: **nenhum produtor de UI entrega geometria a ele**. E isso vale para TODO o
ingame (360→4040), não só para 401+.

## 3. O "scoreboard" é um overlay do HUD nativo, escondido — não é a tela

O jogo descreve o scoreboard em `Menu/HUD/HudSetup/HudElementsScoreboard.con`:

```
hudBuilder.createSplitNode          IngameHud ScoreboardContainer
hudBuilder.setNodeLogicShowVariable OR UpdateAllEnabled 1     <- container só aparece com UpdateAllEnabled
hudBuilder.createPictureNode        ScoreboardContainer BgBlack 0 0 800 600
hudBuilder.setNodeShowVariable      ScoreboardShow            <- overlay (Tab/GSIShowScoreboard)
...
hudBuilder.createPictureNode        Scoreboard FriendlyScoreFlag 20 85 34 34
hudBuilder.setPictureNodeVariableTexture  FriendlyFlagScoreBoardIconString
hudBuilder.createPictureNode        Scoreboard EnemyScoreFlag  405 72 34 34
hudBuilder.setPictureNodeVariableTexture  EnemyFlagScoreBoardIconString
```

As duas figuras de bandeira usam **textura variável** (`FriendlyFlagScoreBoardIconString` /
`EnemyFlagScoreBoardIconString`). É exatamente isso que aparece como
`Ingame/Flags/Icons/Hud/Score/%s/scoreBoard_Flag.tga` (string do exe) em todo frame —
medido em `/tmp/CE2_client.log` depois de present 360:

```
10982  "Ingame/Flags/Icons/Hud/Score/National/scoreBoard_Flag00.tga"
10982  "Ingame/Flags/Icons/Hud/Score//scoreBoard_Flag00.tga"
```

2460 frames ⇒ **4,46 resoluções de cada variante por frame** (amiga/inimiga), enquanto o
subárvore inteira está invisível (`ScoreboardShow` falso: nenhum dos picture/text nodes
aparece entre os draws). Antes do nível existem só 12 resoluções — o *precache*
(`.../National/scoreBoard_Flag.tga` + `.../British/...`, sem o `00`).

Conclusão do item: o card leu "o guest nomeia os .tga do scoreboard em todo frame" como
"o scoreboard está sendo desenhado". É o contrário: são os nós **escondidos** reavaliando
a textura variável. A tela de 401+ não é o scoreboard.

## 4. O caminho Flash (SwiffPlayer) está morto no ingame — medido

O card sugere começar pelo filme Flash. Medido (`CE3`, `GTRACE=0x705871b8,0x70598ae0`;
`CE4`, `DTTRACE=1 SWFIV=1`):

```
[gt] tracing 705871b8                       <- SwiffRender do SwiffPlayer: 0 entradas
[gt]> 70598ae0 ... [gt]< 70598ae0           351 entradas / 351 saídas (movie::advance)
                                             última ANTES de present 360, 0 depois disso
[swftick] MainMenuLogic::update #1 this=0x19630430 player=0x19630770 vt=0x705eb6c4
          vt[0x24](advance)=0x70502ba3
[dttrace] #1 ret=0x00406ef2 this=0x19630430 vt=0x00d5a164 dt=1.000000
          player=0x19630770 pvt=0x705eb6c4 pvt[0x24]=0x70502ba3
```

* quem toca o filme é `MainMenuLogic::update` (exe `0x4c570c`, chamado de `0x406ef2`), via
  `player->vt[0x24] = 0x70502ba3` → `movie::advance 0x70598ae0` → serviço de intervalos
  `0x7059887a` (o `[ivsvc]` conta 351 chamadas, exatamente o mesmo número);
* **351 chamadas no total, uma por frame do front end, e zero a partir do nível**. O
  ingame não avança nem renderiza nenhum filme do SwiffPlayer;
* o objeto criado na virada (`0x1e719500`, vt `0x7060985c`) é o **EasyWeb/AdsViewer**
  (`[aslog] "AdsViewer::EnableView - View = 2"`, `"UM: Register callback ... loadPoller"`),
  e ele também nunca é avançado depois.

Ou seja: a hipótese "o AVM1 do filme do scoreboard não avança" é **verdadeira para o filme
do front end / do AdsViewer**, mas **não explica o scoreboard**, que não é Flash — é HUD
nativo (item 3).

## 5. Onde o scoreboard DEVERIA submeter geometria

`HudElementsScoreboard.con` → `hudBuilder.createPictureNode / createTextNode`
(`Ingame/Scoreboard/westScoreboardBg.tga`, `.../westBannerLarge.tga`, bandeiras, textos com
`Fonts/ingameChatFont*Outlne*.dif`) → o batch 2D do renderer → `DrawPrimitive`
(`site 0x7001e428`, VA `0x1001e3fc`) ou `DrawIndexedPrimitive` (`site 0x7001e3e9`, VA
`0x1001e3b4`), conforme o nó seja texto/figura ou malha.

Esse caminho existe e roda (é o mesmo do composite). Ele não recebe nada do scoreboard
porque **os nós do scoreboard nunca passam do gate de visibilidade**:

* `ScoreboardShow` (overlay desligado — é o Tab), e
* `UpdateAllEnabled` no container (`setNodeLogicShowVariable OR UpdateAllEnabled 1`).

E, acima disso, **nenhum elemento do HUD desenha no ingame** (0 draws de UI em todos os
frames de partida), o que é consistente com a medida do card `t_d0c61f18` (R320): a coleta
de views do `BF2HudManager` (`0x4882de`) devolve **0 views** (não há *local player*
registrado) — sem views, o HUD não tem o que compor.

## 6. Veredito sobre as hipóteses do card

| hipótese | medida |
|---|---|
| `ID3DXEffect`/passe do scoreboard não é `BeginPass`ado | **FALSA (por construção + por ausência de draw)**: o HLE do efeito devolve S_OK em Begin/BeginPass/CommitChanges, e um passe não começado não apagaria draw calls — o frame tem exatamente 4 e todos são cena. `D3DXFXLG` em 402 não foi obtido (CE5/CE5B morreram na virada 400→401) |
| o AVM1 do filme do scoreboard não avança | **VERDADEIRA para o filme do front end/AdsViewer** (351 advances, 0 no ingame), **irrelevante para o scoreboard** (nativo, item 3) |
| a geometria é montada e descartada no funil | **FALSA**: o funil (batch 2D, `site 0x7001e428`) roda a cada frame e recebe só o composite; nenhum produtor de UI emite geometria |
| 401+ é a tela de scoreboard | **FALSA**: o scoreboard é overlay gateado por `ScoreboardShow`; as strings por frame são a reavaliação da textura variável das bandeiras escondidas |

## 7. Knobs e ferramentas usados/novos

* `FXTRACE=402,403` + `TEXLOG=400,401,402` + `DRAWLOG=401,404` (receita `R_CE1/R_CE2`).
* `GTRACE=0x705871b8,0x70598ae0` (receita `R_CE3`) — provou 351 advances e 0 renders.
* `DTTRACE=1 SWFIV=1` (receita `R_CE4`) — nomeou `player/vt[0x24]=0x70502ba3` e o chamador
  `0x406ef2` (`MainMenuLogic::update`).
* `tools/rdx_rtti.py` (RTTI→vtable para `RendDX9.dll`, base `0x10000000`),
  `tools/rdx_calls.py` (call/jmp diretos), `tools/exe_rtti.py` (idem para o exe).

## 8. Lição

Uma string de asset por frame não é um draw e não é uma tela: `setPictureNodeVariableTexture`
resolve o caminho da textura **todo frame**, mesmo com o nó invisível. O "silêncio" da UI
tem que ser medido no produtor (nós visíveis do HUD builder), não no consumidor (device).
