# t_ce534133 (rodada 2) — o frame de 401+ não é a tela de scoreboard: é um laço de render ZUMBI

Binário: **`/tmp/bfh-t918`** (o mesmo do card pai, md5 conferido pelo próprio gate).
Receitas desta rodada: `R_CE7.sh` … `R_CE12.sh` (`CLIT=300`, ~6 min cada). Logs: `/tmp/CE7..CE12_client.log`.
Sonda nova: **`tools/exe_vtmap.py`** (endereço guest → classe RTTI + slot de vtable).

A rodada 1 (mesma pasta, seções 1–8) falsificou a premissa do card e mostrou *o que não acontece*
(sem `SetTexture`, sem `SetTransform`, sem produtor de UI, funil 2D vivo e vazio).
Esta rodada fecha **por quê**: mede **quem deveria estar rodando por frame e não roda**.

---

## 1. O regime 401+ é reproduzível e absolutamente estático

| medida | valor | fonte |
|---|---|---|
| presents com `draws=4 rt=2 tris=505 ui=0` | **401 → 7480** (CE9), 401 → 5720 (CE10) | `[census]` |
| draws por frame | **exatamente 4** (`draws` cresce 240 a cada 60 presents, até o fim) | `[stats]` CE10 |
| `SetTexture` | **congelado em `ok=8896` do present 360 até 5700** — 5 340 frames sem UM bind | `[stats]` CE10 |
| PNG do frame 402 vs. frame 4100 | **md5 idêntico `4d40b8e2a7decabf2830eae21ef4813c`** (e idêntico ao `frame_0402_union_camera_esfera.png` do card pai) | GLDUMP |
| conteúdo do PNG | 1280×720, **10,5 % de tinta**, 132 cores, esfera pálida (230,241,255) sobre preto | PIL |

Ou seja: não é "a UI desenha errado" nem "a UI é descartada" — **o quadro é literalmente o mesmo
byte a byte por 3 700+ presents**. Um renderizador que repete o mesmo quadro sem tocar em textura,
matriz ou transformação não está desenhando uma cena viva.

## 2. O que o guest FAZ nesses frames: nada de lógica

`R_CE10.sh` — `GTRACE` nas duas atualizações de lógica de tela (endereços tirados das vtables
RTTI com `tools/exe_vtmap.py`):

```
0x4c570c = MainMenuLogic::update       (vtable 0x95a164, slot 10/+0x28)
0x4c5b6c = BetweenRoundsLogic::update  (vtable 0x95ac4c, slot 10/+0x28)
```

Resultado em **5 720 presents** (`/tmp/CE10_client.log`):

| função | chamadas | última vez |
|---|---|---|
| `MainMenuLogic::update` | **349** | present **340** |
| `BetweenRoundsLogic::update` | **2** | present **340** |

De **341 a 5720 (5 380 frames)**: **zero** chamadas a qualquer das duas. E o card pai já tinha
medido `movie::advance` = 351 chamadas, a última antes do nível — o mesmo ponto de corte.

**Conclusão medida: depois do present ~340 não existe mais tick de lógica de tela.** O que
continua rodando é só o laço de render, reapresentando um alvo que ninguém atualiza. Isto explica
de uma vez: (a) `ui=0` em todo o ingame; (b) `SetTexture` congelado; (c) PNG idêntico;
(d) o filme Flash do front end parar em 351 advances; (e) o HUD não desenhar *nada* — nem vida,
nem munição, nem scoreboard.

## 3. O scoreboard existe e é reavaliado todo frame — e continua sem submeter

- `Menu/HUD/HudSetup/HudElementsScoreboard.con` é **carregado 1×** na rodada (`CE2`, `CE10`).
- Em **5 360 frames** pós-nível o guest resolve **21 284** caminhos `scoreBoard_Flag00.tga`
  (10 642 na variante `National/`, 10 642 na variante vazia) → **3,97 resoluções por frame**,
  sem nenhum draw correspondente. São os dois nós de bandeira
  (`setPictureNodeVariableTexture FriendlyFlagScoreBoardIconString` / `Enemy...`) reavaliando a
  textura variável, invisíveis.
- Gates do próprio `.con` (verificado no arquivo, linhas 3–16):
  `setNodeLogicShowVariable OR UpdateAllEnabled 1` no `ScoreboardContainer` e
  `setNodeShowVariable ScoreboardShow` no `Scoreboard`.

Portanto o caminho de submissão do scoreboard é o conhecido: `hudBuilder.createPictureNode/`
`createTextNode` → batch 2D → `DrawPrimitive` (`site 0x7001e428`, VA `0x1001e3fc`) /
`DrawIndexedPrimitive` (`site 0x7001e3e9`, VA `0x1001e3b4`). O batch está vivo (recebe o
triângulo de composite todo frame). O que **nunca** acontece é alguém setar
`ScoreboardShow`/`UpdateAllEnabled` — porque **nenhuma lógica roda** (item 2).

## 4. Instrumentos que NÃO funcionam aqui (medido, para não repetir)

| instrumento | resultado | por quê |
|---|---|---|
| `GTRACE=0x94cdfb` (slot do `BF2HudManager`) | **quebra a rodada**: `[gt] 0094cdfb: interpretador parou; call engolido` repetido, cliente trava em **present 351** | o endereço não tem corpo liftado (`CE7`) |
| `PRESENTBT=<p>` | **nunca dispara** | o bloco está no `Present` do DEVICE; o BFH apresenta pelo **swap chain** (`CE9`) |
| `FLOWLOG=1` | **tempestade de faults fatais** (`addr=0xbcd2b8…`) e cliente morre antes de 401 | o global 0x86549c/0x864f88 não é `char*` de string nesta build (`CE8`) |
| `COVREPORT` + `FORCEJOIN_QUIT_AT=1200` | cobertura **não sai** | o teardown do quit **não chega ao `guest exit(0)`** com a demolição pendente (390 058 faults, watchdog sai com exit 0) — `cov_report` está no cleanup (`CE12`) |

## 5. Mapa de vtables (novo, reutilizável)

`tools/exe_vtmap.py` resolve `endereço → Classe[slot]` a partir de TODO o RTTI do exe.

| classe | vtable | slot 10 (+0x28) |
|---|---|---|
| `MainMenuLogic@hfe@dice` | 0x95a164 | **0x4c570c** |
| `BetweenRoundsLogic@hfe@dice` | 0x95ac4c | **0x4c5b6c** |
| `ClientGameLogic@hfe@dice` | 0x972784 / 0x97278c | 0x504a7b / 0x504a7e |
| `GameLogic@hfe@dice` | 0x9784ec / 0x9784f4 | 0x513bcc |
| `BF2HudManager@hud@hfe@dice` | 0xaaa280 / 0xaaa28c | 0x945dae / 0x945dbc |
| `BF2HudBuilder@hud@hfe@dice` | 0xabf32c | 0xa049a5 |

`0x94cdfb` = `BF2HudManager` slot 5/+0x14 (vtable primária) e slot 2/+0x08 (secundária) — bate com
o `vt+0x08` medido no R320.

## 6. Veredito sobre as hipóteses do card

| hipótese | medida |
|---|---|
| o passe `ID3DXEffect` do scoreboard não é `BeginPass`ado | **FALSA** — não existe passe: o frame tem 4 draws, todos de cena, e nenhum draw de UI foi emitido. Um passe não `BeginPass`ado não apagaria draw calls |
| o AVM1 do filme do scoreboard não avança | **irrelevante para o scoreboard** (HUD nativo) e **consequência**, não causa: o advance para em 351 porque a lógica que o toca (`MainMenuLogic::update`) para de ser chamada em 340 |
| a geometria é montada e descartada no funil | **FALSA** — o funil roda e só recebe o composite; nada de UI é produzido |
| 401+ é a tela de scoreboard não submetida | **FALSA** — 401+ é um laço de render sem tick de lógica; o scoreboard é overlay de HUD gateado por `ScoreboardShow`, e a variável nunca é escrita porque **não há lógica rodando** |

## 7. Causa nomeada (com medida)

> Em 401+ o cliente **não executa tick de lógica de tela**: `MainMenuLogic::update` (0x4c570c)
> roda 349× e para no present 340; `BetweenRoundsLogic::update` (0x4c5b6c) roda 2× e para no
> mesmo present; de 341 a 5720 nenhuma das duas é chamada. Sem lógica não há variável de HUD
> (`ScoreboardShow`/`UpdateAllEnabled`) e sem variável o `hudBuilder` não torna nenhum nó visível:
> o scoreboard continua **construído e reavaliado** (3,97 resoluções de `scoreBoard_Flag00.tga`
> por frame, 5 340 frames) mas **nunca submetido**. O quadro resultante é byte-idêntico entre o
> present 402 e o 4100.

## 8. Próximo passo (card filho)

Achar **quem deveria chamar o update da lógica ativa** depois da transição (o dispatcher de
`GameLogic` — `0x516bd4`/`0x513bcc` na cadeia do join, e `ClientGameLogic` vt 0x972784) e por que
o registro/lista de lógica fica vazio: sem isso, nenhum trabalho de HUD tem como aparecer.
Instrumento sugerido: `GTRACE` só em endereços com corpo liftado (verificar com
`guest_fn_at_addr` antes), ou contador próprio por present em vez de `GTRACE`/`COVREPORT`.
