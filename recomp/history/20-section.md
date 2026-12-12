## 20. Sessão 4 — tentativa de reprodução e o bloqueio que sobrou (continuação do DeepSeek)

**Data:** 2026-11-16, sessão 4 (continuação). **Objetivo do turno:** sair do menu (sessão 3) e chegar ao **mapa** para medir fps.
**Resultado:** não reproduziu. O guest sobe, autentica e chega ao *hero screen*, mas o frontend **não sai de um quadro preto e não aceita input**. Toda a cadeia está instrumentada e medida abaixo; o que falhou e o que **não** falhou estão separados explicitamente.

### 20.1 Ferramentas novas deste turno (fora do fork)

| Arquivo | Para que serve |
|---|---|
| `poc/bsdrv.mjs` | driver genérico do harness por CDP: `rpc <cmd> [args]`, `seq <json>`, `shot <nome>` (salva o PNG composto em `out/`), JSON completo em `/tmp/bsdrv.out.json` |
| `poc/bscast.mjs` | captura por `Page.startScreencast` — o frame **realmente composto** pelo Chromium, independente do espelho do presenter |
| `poc/bscdm.mjs` | clique de **host** (`Input.dispatchMouseEvent` no canvas, passa pelo handler da página → SAB), em oposição à escrita direta no SAB |
| `poc/bsflow23.mjs`, `bsrun2{0,1,2,4}.mjs` | boots cronometrados com sonda de quadro (cor dominante / nº de cores) + marcos FESL |

Nada no fork foi alterado neste turno (o `winhttp.ts` reescrito na sessão 3 segue sendo a última mudança).

### 20.2 Stack reiniciado e backends

Chrome com estado acumulado foi **encerrado e relançado** (`launch_bs.sh`, Xvfb `:99`, WebGPU/SwiftShader, `:9333`) — um Chromium por vez. Vite `:5174` (COOP/COEP), FESL `18270/18275`, Magma `443` + ponte `8080`, relay LAN `9001`: todos de pé e **reaproveitados sem alteração de contrato**.

### 20.3 Três boots limpos — o que o guest fez de fato

| Run | 1º frame (`d3d9.present>0`) | FESL Hello | `acct/NuLogin` (hero screen) | Quadro no hero screen |
|---|---|---|---|---|
| 20 (nav simples) | ~180 s | 342,5 s | 348,6 s | — |
| 22 (`args` override `+fullscreen 1`) | **nunca** (150 s) | 06:44:57 | 06:45:04 | — (sem present) |
| 23 (nav simples) | 192,8 s | 06:51:31 | 313,5 s | **preto uniforme 966×725** |
| 24 (viewport 800×600 **antes** do boot) | 225,3 s | 06:58 | 355,1 s | **preto uniforme 800×600** |

Sequência FESL idêntica à da sessão 3: `fsys/Hello` → `acct/NuLogin` (token `POC-TOKEN-0001` via Magma) → `acct/NuGetPersonas`. Ou seja: **login e lista de heróis continuam funcionando**. `fsIoReport` mostra o guest lendo `menu_client.zip` (5.091 leituras, 8,9 MB), `sound_client.zip`, `effects_client.zip` — o frontend está **carregando seus próprios assets**, não está travado por arquivo ausente.

### 20.4 Input: quatro camadas testadas, nenhuma entra

| Camada | Como | Resultado |
|---|---|---|
| SAB direto (receita da sessão 3: `move 600 193` + `clickHere 600`) | 35 tentativas, 5 s de intervalo, 90 s de assentamento antes | **0** `NuLoginPersona` |
| Cursor relativo "pin no canto + passo" (`moveRelative ±4000` + passo + `clickHere`) | 5 variantes × 2 | 0 |
| Teclado (`keyHold` RETURN/SPACE/DOWN/TAB, 400 ms) | 4 | 0 |
| **Host real** (`Input.dispatchMouseEvent` no canvas, 3 cliques) | página → handler → SAB | 0 |

O que **funciona** e foi medido, camada por camada:

- **A mensagem chega.** `wmTrace` armado registra a sequência completa em `hwnd 65538`: `WM_SETCURSOR` → `WM_MOUSEMOVE(x=600,y=193)` → `WM_LBUTTONDOWN(wParam=0x1, lParam=(141<<16)|586)` — cliente correto para a janela em (14,52).
- **O foco está lá.** `user32:GetFocus() -> 0x10002` (= 65538).
- **A janela está ativa.** `state(['windows'])`: `65537 "Battlefield - Heroes"` (classe `BFHeroes.Frame`, 800×600, `active/focused/foreground: true`) e o filho `65538` (`772×534` em (14,52), `activationDelivered: false`, `createSyncActivationDelivered: false`). Em um dos boots o filho veio `800×600`.
- **DInput não participa.** `dinputState`: mouse `isDI8`, `dataFormat: mouse`, `exclusive: true`, **`acquired: false`**; `bufferSize 128, produced 18, pending 18`. E `dinputTraffic.rows = {}` — **zero** leituras de DInput a sessão inteira. Consequência importante para quem for repetir: o `relativeMouse.relative: true` que o harness carimba vem só de `bufferSize > 0` (`input-manager.ts:1542`), ou seja, é um device **configurado** bufferizado, **não** um modo relativo em uso. A receita de "pin + passo" não tem consumidor.
- **`pointerPolicy`** confirma do outro lado: `exclusiveMouse: false`, `captured: false`, `pointerShown: true` (nada de captura relativa tomada pelo guest).

### 20.5 O quadro: dois readbacks independentes concordam que é preto

| Caminho | Resultado |
|---|---|
| `shot()` (composite do presenter → espelho do harness) | `966×725` (run 23) e `800×600` (run 24) **1 cor só: (0,0,0)**; em alguns instantes a captura **falha** ("screen capture failed") |
| `Page.startScreencast` (compositor do Chromium) | canvas preto, só a barra de ferramentas da página tem cor |
| `rtGallery` + `dumpSurface(...,{from:'gpu'})` no RT 800×600 | `nonZeroPct 36,75`, `mean 0,37` — e o dump volta **preto**. O `nonZeroPct` do `rtGallery` conta **bytes RGBA**, não pixels: uma superfície com `alpha=0` e RGB=0 já marca 75 % (é o caso do 1066×800, sempre `75 %` em todos os boots). Ou seja, **não havia conteúdo escondido**: o frame é preto mesmo. |
| Antes do D3D9 iniciar | o espelho mostra o desktop `(0,128,128)` e depois o fundo de janela `(192,192,192)` — o caminho de captura **funciona**; ele para de mostrar conteúdo quando o presenter assume. |

### 20.6 Números desta sessão (hero screen, quadro preto)

| Métrica | Valor | Sessão 3 (menu, mesmo runtime) |
|---|---|---|
| Present do guest | **0,52–0,85 fps** | 4,16–4,95 fps |
| Draws/s | 28 | 196–233 |
| **MIPS** | **6,7** | 59–69 |
| Threads | 5, `crash: null`, `gpuErrors.total: 0`, `quality.unsupported: []` | idem |
| Thread 1 (principal, `bfheroes+0x41f921`) | READY, 16,1 G insns, 658 s de CPU | — |
| Thread 3 | **WAITING/MESSAGE em `easyweb.dll+0x3ab04`** — o pump do navegador embutido está vivo e esperando mensagem | — |
| Chrome (4 vCPU) | renderer 96 % de 1 núcleo, RSS 540 MB; GPU/SwiftShader 75 %, 207 MB | renderer 86 %, GPU 148 % |

O guest está **ocioso**, não ocupado: 6,7 MIPS é ~1/10 do que a sessão 3 media no menu, e o quadro é preto. Host no momento: `load average 9,26` em 4 vCPU, disco **95 % cheio (11 GB livres)** — a sessão 3 rodou com 22 GB livres.

### 20.7 O que foi descartado como causa (e por quê)

| Hipótese | Teste | Veredito |
|---|---|---|
| Canvas do host com tamanho errado quebra o composite | viewport `800×845` aplicado **antes** do boot → canvas `800×600` exato (run 24) | **refutada**: continua preto |
| Presenter sem "camada" para ler | `shot({source:'layer'})` | recusado pelo `D3D9Device` (não tem layer separado) — não é a causa, é limite do backend |
| Modo janela (client `772×534` dentro do frame 800×600) | `renderSpace`: `windowed:true`; forçar `+fullscreen 1` via `openWgb(path,{args})` | **inconclusivo**: o override de args produziu um guest que **não apresentou nenhum frame em 150 s** e `windowed` não mudou. O arg existe no binário (`+fullscreen 0` na tabela de strings, comando de console `VideoSettings.setStartInFullscreen`), mas não é o que decide este estado |
| Config de vídeo do jogo | `regEnum HKLM\Software`: só existe `microsoft`; o jogo escreve em `SOFTWARE\Electronic Arts\EA Games\Battlefield Heroes` e **nunca escreveu** | o cliente roda em defaults; não há setting para corrigir |
| Falta de API / stub silencioso | `quality.unsupported: []`, `gpuErrors.total: 0`, `crash: null`; stubs só `FindFirstChangeNotificationA`, `GdipCreateFromHDC`, `GetCharacterPlacementW`, `SetWindowRgn`, `CreateStreamOnHGlobal`, `SHGetValueA` (todos neutros) | **não é gap de HLE**: nada falta, nada falha |
| Arquivo/asset faltando | `fsIoReport`: `menu_client.zip` 5.091 leituras / 8,9 MB + `sound_client` + `effects_client` | refutada: assets são lidos |
| Cursor relativo mal endereçado | `dinputTraffic` vazio, `pointerPolicy.captured:false` | refutada: não há leitura de DInput para "endereçar" |

### 20.8 O que sobrou (causa mais provável, e o que ela exige)

Estabelecido por medição: PE load, CRT nativo, dispositivo D3D9 (17 k draws, 1.7 k clears, 637 presents acumulados), FESL (Hello → NuLogin → NuGetPersonas com token real do Magma), entrega de `WM_LBUTTONDOWN` com coordenadas de cliente corretas, foco em 65538 e pump do EasyWeb vivo. **Cada camada funciona sozinha.** O que não acontece é o frontend **virar interativo**: ele fica em ~0,7 fps com quadro preto e 6,7 MIPS ociosos, e ignora input de quatro camadas diferentes, sem stub, sem falha de API e sem erro de GPU.

Isso é consistente com **um estado de transição do frontend que nunca avança** (o cliente bloqueia input durante transições de tela — e a tela nunca "acende"), e o candidato natural é o abismo de desempenho desta sessão: **~10× menos MIPS e ~7× menos presents que a sessão 3 no mesmo código e mesmo backend**, num host com `load 9,26`, 4 vCPU e disco 95 % cheio. A sessão 3 provou que o **mesmo** runtime renderiza menu e aceita clique; hoje o mesmo fluxo não reproduz isso.

Próximo passo delimitado (para quem continuar):
1. Rodar o run da sessão 3 (`bun poc/bsrun17.mjs 20`) num host **ocioso e com disco livre** e comparar MIPS no hero screen (referência: 59–69 MIPS ⇒ interativo; 6,7 MIPS ⇒ este estado).
2. Se repetir no host ocioso, instrumentar o *state machine* do frontend: breakpoint em `bfheroes.exe+0x41f921` (thread principal, onde ela fica READY) e no `IDirect3DSwapChain9_Present` para ver se a transição espera um frame/timer que não chega, e despejar `state(['screen'])`/`overlay()` no instante do bloqueio.
3. Só depois disso vale reintentar o `PLAY NOW!` da HUD — o clique em si já está provado possível (sessão 3, 2/30) e o caminho até o mapa é o tutorial local (`+Play Tutorial` + PLAY NOW), como no POC Boxedwine.

### 20.9 Artefatos desta sessão

| Arquivo | Conteúdo |
|---|---|
| `out/23-flow.json`, `out/23-flow.log` | timeline do run 23: marcos, 35 tentativas de clique no herói com resultado, capturas |
| `out/21-probe.json`, `out/24-probe.json` | sondas de boot: `present`, `windowed`, tamanho de canvas e **cor dominante do quadro** a cada 9–10 s |
| `out/22-run.log` | boot com `args` override (`+fullscreen 1`): 0 presents em 150 s |
| `out/t23hero.png`, `out/s20-a.png`, `out/24-*.png` (via `logs/debug/`) | quadros pretos uniformes (800×600 e 966×725) — a evidência negativa |
| `out/17e-menu.png`, `out/17e-hero-screen.png` (sessão 3) | o contraste: o **mesmo** runtime renderizando menu e hero screen |

Reprodutibilidade (esta sessão):

```
bash /root/bfh-work/poc/launch_bs.sh                                    # Xvfb :99 + Chrome (WebGPU/SwiftShader) :9333
cd /root/bfh-work/bottleship && BS_WGB_ROOTS=/root/bfh-work/bottleship-games bun run dev --port 5174 --strictPort
bun packages/lan/src/cli.ts --config /root/bfh-work/poc/lan-gateway.json
./venv/bin/python poc/magma_http_bridge.py 8080
cd /root/bfh-work/poc && bun bsflow23.mjs 90        # boot → hero → 35 cliques → (menu) → tutorial/PLAY NOW → mapa
bun bsdrv.mjs shot <nome>                            # quadro composto
bun bsdrv.mjs rpc wmTrace '["start"]'                # depois move/clickHere e '["read"]'
bun bsdrv.mjs rpc dinputState '[]' ; bun bsdrv.mjs rpc dinputTraffic '[]'
```

Disco desta sessão: inalterado em relação à sessão 3 (nenhum bundle novo; só PNGs de sonda, ~2 MB). Um Chromium por vez; o `.exe` só rodou dentro do runtime WASM.

---

BS-BLOQUEADA: o `bfheroes.exe` original continua carregando e autenticando no BottleShip (PE load ok, D3D9 com 637 presents/17 k draws, `fsys/Hello` → `acct/NuLogin` com token real do Magma → `acct/NuGetPersonas`, `menu_client.zip` sendo lido), mas o frontend **não vira interativo**: quadro preto uniforme em dois readbacks independentes (`shot()` do presenter e `Page.startScreencast`), 0,52–0,85 fps, **6,7 MIPS** ociosos com `crash:null`/`gpuErrors:0`/`unsupported:[]`, e **35 cliques no SAB + 5 variantes de cursor relativo + 4 holds de teclado + 3 cliques de host (CDP) sem nenhum `NuLoginPersona`** — apesar de `wmTrace` provar `WM_LBUTTONDOWN(hwnd 65538, x=600, y=193)` com coordenadas de cliente corretas, `GetFocus()=65538`, e o device DInput do mouse existir como `exclusive:true` porém **`acquired:false` com `dinputTraffic` zerado** (nenhuma leitura de DInput na sessão inteira); causa provável é um estado de transição do frontend que não avança sob o host ~10× mais lento que o da sessão 3 (`load 9,26`/4 vCPU/disco 95 %), restando como próximo passo reproduzir `poc/bsrun17.mjs` em host ocioso e, se persistir, breakpoint em `bfheroes.exe+0x41f921` + `IDirect3DSwapChain9_Present` para achar o que a transição espera — o menu da sessão 3 (4,16–4,95 fps) segue sendo o melhor estado verificado deste runtime
