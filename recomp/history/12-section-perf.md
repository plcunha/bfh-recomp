## 13. Desempenho — sessão 6 (perfil, ganhos baratos e o que o gargalo realmente é)

**Ambiente:** VPS 4 vCPU (AMD EPYC 9354P), 15 GB, **sem GPU** (`/dev/dri` ausente). Chromium 151 headless → WebGL via **SwiftShader** (rasterização por software no processo GPU). Nada rodou fora do emulador; nenhuma alteração em produção.

### 13.1 Instrumentação usada (mesmo roteiro para todos os números)

| Ferramenta | O que mede |
|---|---|
| `poc/instrument.js` | contadores WebGL por método (drawElements, bindTexture, uniform4fv, clear, flush…) injetados antes do load |
| `poc/fps.mjs` | **frames realmente compostos** (`Page.startScreencast`) → fps e intervalo mediano |
| `poc/p2.mjs` | driver CDP: shot/click/drag/key/eval/logs/fps/procs/perf/v8prof/trace |
| `poc/prof.mjs` | agrega `.cpuprofile` do renderer em core-wasm / guest-wasm / JS / (program) |
| `poc/boot.mjs` | marcas de boot (`Showing Window`, WineD3D, FESL, GetStats, mapa) |
| `procs` (em `p2.mjs`) | CPU por processo (jiffies) → renderer × GPU (SwiftShader) × áudio |

### 13.2 Perfil do baseline (zip original, 800×600, preset High, som ligado, JIT single-thread)

| Métrica | Valor |
|---|---|
| Menu principal | **4,19 fps** (63 frames / 15,02 s, mediana 243 ms) |
| **Mapa (Seaside Skirmish, herói no spawn)** | **1,50 fps** (30 frames / 20,05 s, mediana 908 ms) |
| CPU do processo GPU (SwiftShader) | **165 %** |
| CPU do renderer | **60 %** |
| CPU do processo de áudio | ~1 % |
| **Total** | **~2,3 de 4 cores** |
| RSS do renderer | 7,0 GB |
| Chamadas GL por frame | ~305 `drawElements`, ~406 `bindTexture`, ~494 `uniform4fv` |
| JIT acumulado | 110.000 blocos, **62.124 módulos wasm**, 3,4 GB de wasm gerado |
| Churn do JIT em jogo | **+3.000 blocos/min, +2.700 módulos/min, +575 MB de wasm/min** |
| Perfil V8 do renderer (12 s) | **(program) 64,5 %** · guest-wasm 22,5 % · core-wasm 10,1 % · JS 1,2 % |

**Onde o tempo vai, em números.** Um frame no mapa dura ~666 ms. Desse total, o renderer responde por ~400 ms — e 64,5 % desse tempo está em *(program)*, ou seja **compilação/instanciação de módulos wasm**, não em executar código. O processo GPU queima ~1,1 core-segundo por frame rasterizando ~300 draws a 480 k px. Os dois se somam quase serialmente porque o *present* do WineD3D sincroniza renderer ↔ GPU: **com 2,3 de 4 cores ocupados, o limitador não é throughput, é a cadeia de dependência por frame.** É por isso que otimizar só um dos lados rende menos que o esperado.

A causa da avalanche de compilação: o JIT do Boxedwine trata como **bloco novo** todo trecho de código que aparece em memória escrita (blocos "anônimos"), e neste build o cliente gera ~45 módulos wasm novos por segundo em jogo. No baseline, **29.222 dos 75.000 blocos eram anônimos** (39 %) e o wasm gerado chegou a 1,14 GB em 25 min.

### 13.3 Ganhos baratos — medidos, um por vez

| Mudança | Cena | fps | Δ | Veredito |
|---|---|---|---|---|
| Baseline: original, 800×600, High, som, JIT ST | mapa | **1,50** | — | referência |
| **Preset Low** (`setShadows 0`, `setEnvironmentMapping 0`, `setLightmaps 0`, `setDetailTexture 1`, `setEffectsQuality 1`, `setMenuViewdistance 50`, `setGameDisplayMode 640 480 16`) | mapa | **4,24** | **+2,8×** | **melhor ganho por esforço** — é só conteúdo de `Settings/Profiles/Custom/Video.con` |
| `disableWasmJitForWrittenCode=true` (+ sem som) | menu | **1,20** | **−71 %** | **descartado** |
| `sound=false` | — | neutro | ~0 | áudio já era ~1 % do CPU |

Sobre o flag do JIT, o efeito na métrica que ele ataca foi exatamente o previsto: com `disableWasmJitForWrittenCode=true` o JIT parou em **37.000 blocos / 3.408 módulos / 353 anônimos / 359 MB de wasm** (contra 75.000 / 31.392 / 29.222 / 1,14 GB no baseline). A compilação realmente caiu uma ordem de grandeza — **mas os blocos anônimos são quentes**: interpretá-los custa mais do que compilá-los. A causalidade aparece no throughput do guest no mesmo menu: **530–532 MIPS** com o preset Low sem o flag, **106–114 MIPS** com Low + `disableWasmJitForWrittenCode` e ~400 MIPS no baseline High. O guest executa ~5× menos instruções por segundo quando esses blocos caem no interpretador, e o fps acompanha (4,19 → 1,20). O flag é uma armadilha: resolve o sintoma do perfil (menos *(program)*) e piora o resultado.

**Nenhuma flag testada encurtou o boot.** As marcas com o prefixo Wine quente ficaram dentro da variância (janela 25,2 → 28,1 s; WineD3D 92,4 → 94,4 s; FESL 192,2 → 218,4 s). O custo do boot está em `wineboot`/carregamento de DLLs, na primeira compilação JIT e na UI Flash — não no disco nem no prefixo.

### 13.4 Boot: onde estão os minutos

| Marca | Baseline (run2) | Hoje (run4/run5) |
|---|---|---|
| `Showing Window` | 25,2 s | 27,8–28,1 s |
| WineD3D WebGL carregado | 92,4 s | 94,4–94,6 s |
| FESL `Hello` | 192,2 s | 218,4–221,6 s |
| `NuLogin` → `GetStats` | 198,2 s | 224,4–227,7 s |
| Menu principal | ~18 min | idem (UI Flash a 3–4 fps) |
| Mapa carregado | ~50 min (com stall de 8 min por memória) | load do nível = 7–13 min |

O gargalo do boot é o mesmo do resto: cada segundo de trabalho do guest custa ~3× mais por causa do raster e da compilação. Um detalhe operacional que já custou dois runs: **o guest precisa de >5 GB livres**; com o host em 11/15 GB o carregamento do nível travou por 8 minutos até liberar memória.

### 13.5 Render: vale caminho WebGL2 "mais direto" ou WebGPU?

Não, na forma em que a pergunta foi feita:

1. **Já é WebGL2.** O perfil WineD3D do Boxedwine compila para **GLSL ES 3.00** — não há um degrau WebGL1→WebGL2 para subir.
2. **WebGPU não resolve.** O custo não é de API, é de **raster por software**: sem `/dev/dri`, Dawn/SwiftShader Vulkan faria o mesmo trabalho de fragmento, com overhead de fila maior. WebGPU só atacaria o custo de submissão, que aqui não é o dominante (305 draws/frame).
3. **O que realmente pesa** é (a) o raster de ~480 k px × ~300 draws no SwiftShader e (b) o custo por chamada GL atravessando x86 → wasm → JS → WebGL. A alavanca real seria **reduzir pixels e draws** (resolução no mapa, LOD, batching no `wined3d`) ou **ter GPU de verdade** — nenhuma das duas está ao alcance desta VPS.

Conta honesta para ≥20 fps: 666 ms → 50 ms por frame, **13×**. Baixar a resolução para 640×480 corta 36 % dos pixels; preset Low corta o passe de sombra (que é ~1 draw extra por objeto). O teto realista neste hardware, somando tudo que foi medido, fica na **ordem de 4–8 fps** — o que confirma a estimativa de §5 e continua longe de "jogável".

### 13.6 Herói sem roupa: não é bug do POC, e não é "1 linha"

O herói aparece de cueca porque **é o estado autêntico de uma conta sem cosméticos** no BFH. O que o POC controla:

- `c_items` (a lista de cosméticos) **não é pedida pelo cliente** no `GetStats` — conferido no log: as 42 chaves pedidas são `c_eqp`, `c_wmid0..2`, `aw####`, `level`, `xp`, `elo`, `c_team`, etc., sem `c_items`;
- a aparência vem do catálogo de produtos do Magma (`/ofb/products`) cruzado com os entitlements (`WEST_Custom_Item_*`). O POC devolve entitlements (`3011/3012/3005/3006/51/54`) mas não um catálogo com slot/arte por item — sem isso o cliente não sabe *onde* vestir cada item.

Ou seja: corrigir exigiria montar catálogo de itens com slots + entitlements coerentes, e validar pela UI de *Appearance*. É trabalho de contrato de dados, não um ajuste de uma linha — ficou fora desta sessão.

### 13.7 Regressão encontrada (bloqueia medição de mapa em aba herdada)

Uma aba de emulador herdada de uma sessão interrompida (a mesma URL, já no menu) ficou num estado em que **movimento de mouse chega ao guest e botão não**: o tooltip do herói aparecia ao passar o mouse, mas nenhum clique mudava a UI — nem por evento DOM em `#canvas`, nem por `Input.dispatchMouseEvent` do CDP, nem chamando direto `_boxedwineEmscriptenMouseButton(down,button,x,y)`, nem por `touchstart/touchend`. Em aba **nova** (boot limpo) os cliques funcionam (seleção de herói e checkbox "Play Tutorial" confirmados por contagem de pixels, não por leitura de screenshot).

Consequência prática: **sempre iniciar o guest numa aba nova**; aba herdada pode estar com o estado de foco de mouse do SDL inválido.

Arquivos de prova em pixels: `poc/perf/run5_menu.png` e `run5_cb3.png` (checkbox vazio → marcado), `r6_cb.png` e `r6_cb_off.png` (marcado → desmarcado), `t_a.png`/`t_b.png` (aba Home), `r6_hero.png` (seta do "Choose hero").

### 13.8 O bloqueio que sobrou nesta sessão: `PLAY NOW!` não responde

Em dois boots limpos (run5 com `disableWasmJitForWrittenCode`, run6 sem ele), o fluxo chegou ao menu principal com o cliente saudável — **mas o botão `PLAY NOW!` não reagiu**, embora os cliques funcionem no resto da UI:

| Elemento | Resposta ao clique sintético | Verificação |
|---|---|---|
| Seta do "Choose hero" | **funciona** (`NuLoginPersona` + Theater `CONN`/`USER`/`ECHO`) | log FESL/Theater |
| Checkbox "Play Tutorial" | **funciona** (interior do checkbox: 0 → 11 px escuros) | contagem de pixels |
| Aba "Home" | **funciona** (25.542 px alterados na área central) | diff de pixels |
| **"PLAY NOW!"** (guest 723,37) | **não reage** — 8 tentativas: clique DOM em `#canvas`, `Input.dispatchMouseEvent` do CDP, chamada direta `_boxedwineEmscriptenMouseButton`, `touchstart/touchend`, varredura de 5 pontos e duplo clique | nada no console (`ImportError`/`Seaside` ausentes) e `pnow/Start` ausente no FESL |

Descartado como causa: zip modificado (o `-low` tem os mesmos 15 `*_server.zip` e o `ServerArchives.con` do original), som, `disableWasmJitForWrittenCode` (falhou nas duas configs), resolução de viewport (1700×1100 em ambas) e memória (host com 8 GB livres). O caminho **PlayNow** também foi testado (checkbox desmarcado — confirmado por pixels): `pnow/Start` **não** aparece no FESL, então nem o host do tutorial nem o matchmaking são disparados. O widget está inerte, não é o gate de loadout aparecendo como modal.

**Sem `PLAY NOW!`, o mapa não é alcançável por UI** e não houve medição nova de fps no mapa nesta sessão. Próximo passo para destravar: instrumentar o handler do widget (o `PLAY NOW!` é UI Flash servida pelo `SwiffPlayer`; o clique chega ao guest — aba e checkbox provam — mas o handler não dispara nenhuma ação). Hipóteses a testar, em ordem: (a) o widget exige um estado de refresh do painel *My Stuff* que o POC não produz; (b) o catálogo `/ofb/products` do Magma precisa trazer os itens do loadout para habilitar o botão; (c) o `hostServer("seaside_skirmish","gpm_tut")` da sessão 5 dependia de um estado de sessão que o backend atual não recria.

### 13.9 Placar final das medições (mesmo instrumento: `fps.mjs`, frames compostos)

| Config | Cena | fps | frames/janela | mediana | Arquivo |
|---|---|---|---|---|---|
| Original, 800×600, High, som | mapa | **1,50** | 30 / 20,05 s | 908 ms | `poc/perf/run2_mapA_scfps.json` |
| Original, 800×600, High, som | menu | **4,19** | 63 / 15,02 s | 243 ms | `poc/perf/run2_menu_scfps.json` |
| **Preset Low** (sombras/env/lightmaps off, tex 1, efeitos 1) | **mapa** | **4,24** | 85 / 20,05 s | 232 ms | `poc/baseline_fps_map.json` |
| Low + `disableWasmJitForWrittenCode` + sem som | menu | **1,20** | 24 / 20,01 s | 1006 ms | `poc/perf/run5_menu_fps.json` |

Boot (marcas `boot.mjs`, prefixo Wine quente), do melhor para o pior: **25,7 / 101,5 / 201,4 / 207,4 s** (run6, Low sem nwjit) ≈ baseline **25,2 / 92,4 / 192,2 / 198,2 s** (run2) < **27,8–28,1 / 94,4–94,6 / 218,4–221,6 / 224,4–227,7 s** (run4/run5 com nwjit). Ou seja: **nenhuma flag encurtou o boot**; o tempo está no `wineboot`, no carregamento de DLL e na primeira compilação JIT + UI Flash.

### 13.10 Veredito de desempenho

- O emulador **não é limitado por throughput**: 2,3 de 4 cores ocupados, com o frame preso numa cadeia renderer→GPU que se sincroniza no *present*.
- O perfil do renderer mente se lido isolado: 64,5 % em "(program)" é **compilação wasm**, e o flag que corta essa compilação (`disableWasmJitForWrittenCode`) **piora o fps em 71 %** — os blocos anônimos são quentes.
- O ganho real e barato é o **preset Low: 1,50 → 4,24 fps (+2,8×)** — só conteúdo de `.con`, zero código.
- Para ≥20 fps faltaria **13×**; neste hardware (sem GPU, SwiftShader) o teto realista é 4–8 fps, mesmo cortando resolução e draws. GPU real ou raster radicalmente menor são as únicas saídas de ordem de grandeza.
- **Próximo gargalo, em ordem:** (1) `PLAY NOW!` inerte bloqueia qualquer partida por UI — instrumentar o handler do widget (o clique chega ao guest); (2) raster SwiftShader + custo por chamada GL (~1.200 chamadas/frame) — cortar pixels e draws; (3) boot de ~12 min — só melhora com cache de prefixo/JIT em disco, que este build não expõe na URL.

Dados brutos desta seção: `poc/perf/` (`run2_*`, `run4_*`, `run5_*`, `run6_*`, `NOTES.md`), `poc/baseline_fps_map.json`, `poc/measure_map.sh`.

POC-PERF-4.2 — melhor fps sustentado medido no mapa (preset Low, 4,24 fps em 20,05 s); próximo gargalo: `PLAY NOW!` inerte (host in-process não dispara) e, atrás dele, o raster por software do SwiftShader.

