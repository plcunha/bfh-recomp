## 18. Sessão 4 — "PLAY NOW" **funciona**: o bloqueio do §17.6 era a escala de coordenadas, e o novo bloqueio é o *maplist* do servidor in-process

**Data:** 2026-11-16 (sessão 4). **Este bloco corrige o §17.6 e o veredito `BS-MENU` do fim do §17.** O clique no "PLAY NOW!" nunca esteve quebrado: a sessão anterior injetava o ponteiro nas coordenadas da *superfície* (o backbuffer 800×600), enquanto a janela Win32 que recebe o mouse está em **(14,52)** — todo clique caía 52 px acima e 14 px à esquerda do elemento pretendido, e a faixa superior pertence à janela-popup `BFHeroes.Frame`, cujo WndProc só implementa *arrastar a janela*. Com a origem da janela somada, o clique entra no jogo, o "Play Tutorial" marca, o `PLAY NOW` dispara — e o cliente **hospeda a partida dentro de si mesmo**: ele descarrega o `swiffplayer`, sobe o servidor in-process, carrega o Python do jogo… e para em **"No maps in maplist"**, saindo com `ExitProcess(0)`.

### 18.1 Correção de fato: o clique chega, e o consumidor é o UI nativo (não o CEF)

O §17.6 concluiu "hover chega, botão não" e apontou o Chromium embutido (EasyWeb/CEF). A execução desta sessão mostra outra coisa:

| Verificação | Resultado medido |
|---|---|
| Thread do EasyWeb (`easyweb.dll+0x3ab04`) durante 6 cliques na HUD | **0 instruções retiradas** (`report.threads`) — o CEF não processa nada |
| Thread 1 (principal) na mesma janela de tempo | EIP **dentro de `swiffplayer.dll`** — a UI do menu é Flash, desenhada pelo motor |
| Quem recebe os `WM_*` | `hwnd 65538` ("BFHeroes (v1.42…)"), sempre — `wmTrace` mostra `WM_SETCURSOR` → `WM_MOUSEMOVE` → `WM_LBUTTONDOWN` → `WM_LBUTTONUP` em sequência, com `lParam` de cliente correto |
| Quem consome | o WndProc `bfheroes.exe 0x661402` caminha uma **lista de observadores** (`[0x11c8384]+8`) e chama o listener `bfheroes.exe 0x401721` |
| O listener | despacha por mensagem para o objeto de UI `[0x115cdc8]`: `WM_MOUSEMOVE` → `vtable+0x4c(x,y)`, `WM_LBUTTONDOWN` → `+0x54()`, `WM_LBUTTONUP` → `+0x58()` (via `0x401a09`/`0x401c1c`/`0x401bb1`) |
| Guarda de entrada | cada handler testa a cvar `GSDedicated` e o objeto `[0x115cdc8]`; com o objeto nulo (acontece na tela de herói em alguns instantes) a entrada é descartada |

Ou seja: **não há nada de CEF, foco ou `WM_ACTIVATE` a consertar aqui.** O caminho de mensagens está completo e fiel. O que faltava era a coordenada.

### 18.2 A árvore de janelas e a conversão que faltava

Três janelas, todas criadas por `bfheroes.exe` (nenhuma do EasyWeb):

| hwnd | classe | criação | geometria reportada |
|---|---|---|---|
| `65537` | `BFHeroes.Frame` ("Battlefield - Heroes") | `CreateWindowExA` em `0x662744`, `WS_POPUP\|WS_VISIBLE`, exStyle 0, x=y=0, `SetWindowRgn(CreateRoundRectRgn(...))`; WndProc `0x662583` → método `0x662484` | (0,0) 800×600 |
| `65538` | `BFHeroes (v1.42.217478.0 , pid: 1234)` | `CreateWindowExA` em `0x661836`, `WS_EX_TOPMOST`, `WS_POPUP\|WS_VISIBLE`, x=y=0, filho/owner do 65537; WndProc `0x661402` | **(14,52) 800×600** |
| `65539` | `Chrome_MessagePumpWindow` | CEF, `HWND_MESSAGE` (`parent = 0xFFFFFFFD`), invisível | — |

A superfície D3D de 800×600 é a **área cliente de `65538`**, e a origem dessa janela no espaço de tela do HLE é `(14,52)`. Logo:

```
clique_tela = elemento_superfície + (14, 52)
```

A sessão anterior usava `move 709 40` para o PLAY NOW, que o HLE converte para cliente `(695,-12)` — **fora da superfície**, na faixa do popup 65537. E foi exatamente na faixa do 65537 que apareceu o efeito colateral que confundiu o diagnóstico: `WM_LBUTTONDOWN` ali faz `SetCapture`, e os `WM_MOUSEMOVE` seguintes executam `GetWindowRect` + `MoveWindow` — **arrastam a janela do jogo pela tela**, o que muda a origem e faz as medições seguintes não fecharem.

Prova da conversão (medida, não deduzida):
- `move 674 117` + captura → `client (660,65)` cai na caixa do "Play Tutorial" e ela **acende** (diff de pixels na caixa, 95 px);
- `clickHere 700` ali → a caixa passa a mostrar o tique (330 px alterados na caixa) e o tooltip do próprio jogo aparece: *"Check this box to launch the tutorial — Now when pressing Play …"*;
- linha do herói: `move 590 232` + `clickHere 700` → `client (576,180)` → `NuLoginPersona` aceito **na primeira tentativa**, em três boots consecutivos (contra 30 tentativas e 2 acertos na sessão anterior);
- `move 724 114` + `clickHere 700` → `client (710,62)` → **`pnow/Start` no FESL**.

### 18.3 `PLAY NOW` sem tutorial → matchmaking real (FESL → Theater → game server)

Com o loadout já servido pelo POC (`c_eqp = 3012;0;…` em `GetStats`), o clique produz a cadeia completa, com timestamps do servidor:

```
23:31:04 RX pnow/Start {sessionType=listServers, partition=/eagames/bfwest,
                        players.0.ownerId=1, props.{filter-version}="1.42.217478.0 ", …44 props}
23:31:04   -> TX pnow Start {id.id=2, id.partition=/eagames/bfwest}
23:31:04   TX push pnow Status   (sessionState=COMPLETE, resultType=JOIN, games.0.gid=1 …)
23:31:05 theater RX GDAT {GID:1, LID:1} -> TX {NAME:'POC Tutorial Server', STATE:'OPEN'}
23:31:05 theater RX EGAM {GID:1, LID:1, …} -> TX {IP:'127.0.0.1', PORT:'18567', RESULT:'0'}
```

O cliente entra na tela *"searching for a suitable game that matches your … Please hold"* com botão **Cancel** (surface ≈ (477,393)). Não há ninguém escutando em `127.0.0.1:18567`, então essa rota morre no servidor de partida que não existe — como já documentado no relatório 12 (§9.4/§10.5). `Cancel` funciona e devolve ao menu (verificado por diff + OCR).

### 18.4 `PLAY NOW` + "Play Tutorial" → o cliente hospeda a partida; e morre no `maplist`

Com a caixa marcada, o mesmo clique segue o caminho do host in-process. Trilha real, do ring de log do worker (`out/22-exit-log.json`, capturado no instante da saída):

```
151563  WinHttpCrackUrl("https://zovix.ddns.net/relationships/roster/nucleus:1") + CreateThread
152246  CreateFileW("mods\bfheroes\mugshot.png") -> overlay (o cliente salva o retrato)
154179  [GUEST STDOUT] ->N req rank {TXN=UpdateStats, c_ltp=13680}
154884  IDirectInputDeviceA_Acquire: mouse
155745  FreeLibrary(".\swiffplayer")        ← a UI do menu é descarregada
155758  ServerSettings.con  (751 B)          ← começa o servidor in-process
155772  reservedSlots.con, ProfanityFilters\Filter01.txt
156026  maplist.con (48 B) + CreateThread
156091  Python host: pylib-2.3.4.zip, scripts, python\bf2\__init__.py, Timer.py, PlayerManager.py
157082  [GUEST STDERR] ImportError: No module named default
157083  ClientArchives.con (1014 B) · 157090 ServerArchives.con (908 B)
157229  [GUEST STDOUT] No maps in maplist. Please add atleast one map, or use +loadLevel command.
157260  UpdateStats c_ltm/c_slm   · 157322 res
148305  [EXIT-TRACE] ExitProcess(code=0)
          #0 msvcr90+0x221cc   #1 msvcr90+0x22411   #2 bfheroes.exe+0xeb7974
          #3 msvcr90+0x6cbde  #4 msvcr90+0x22466   #5 bfheroes.exe+0x4ae335
          #6 bfheroes.exe+0x1817d8                  #7 bfheroes.exe+0x4ae169
```

Duas coisas ficam provadas por essa trilha:

1. **O host in-process existe e começa a subir** neste build: o motor sai do menu (descarrega o Flash), lê `ServerSettings.con`/`reservedSlots.con`/`maplist.con`, inicializa o **Python do jogo** (`C:\python\bf2`, `mods/bfheroes/python`) e só então falha.
2. **A falha é o `maplist` vazio**, e é *tratada*: o motor imprime a mensagem e chama `exit(0)` — nada de crash, nada de exceção do HLE (`crash: null`, `gpuErrors.total = 0`).

Cadeia estática confirmada em `bfheroes.exe`:

```
0x4e5787  mov ecx,[0x117656c]     ; Maplist
0x4e578d  call 0x48d101           ; count()
0x4e5792  test eax,eax
0x4e5794  jne 0x4e583a            ; != 0  →  segue para carregar o mapa
0x4e579a  push 0xd68c58           ; "No maps in maplist. Please add atleast one map, or use +loadLevel command."
0x4e57f0  push 0xd68ca4           ; "No maps in maplist, exiting."
```

E o caminho alternativo que a própria mensagem sugere (`+loadLevel`) **não vale para o cliente**, por construção:

```
0x4e563d  cmp byte [ebp+0x46],0   ; já resolvido?
0x4e56a4  push "GSMenu"           ; cvar
0x4e56b5  call [stage]->vtable+0x50("GSMenu", &flag)
0x4e56d6  flag47 = (GSLoadLevel != "") && (GSMenu == 0)
0x4e56f4  cmp byte [ebp+0x47],0
0x4e56f7  je  0x4e5787            ; sem GSMenu==0, nem tenta o append do cvar
```

Isto é: o `+loadLevel` só alimenta o maplist quando o processo **não** está no menu (`GSMenu == 0`), que é o caso do servidor dedicado — no cliente, a lista tem de vir do `maplist.con`. Testado: mesmo passando `+loadLevel seaside_skirmish +gameMode gpm_tut` no `executableArgs` (via `window.loadApp(path,{args})`, sem tocar no bundle), o resultado é idêntico — `No maps in maplist`, `exit(0)`.

### 18.5 O que falta, com precisão

O `maplist.append` está sendo chamado (o `maplist.con` é lido do rom, 48 B, e o parser não reclama), mas **não acrescenta**. A validação está em `Maplist::append`:

```
0x48e15d  Maplist::append(level, mode, maxPlayers, flag)
0x48e172  maxPlayers clampado a 0..64
0x48e188  call 0x48d150(level, mode)   ; validação — se FALSE, append descartado (0x48e226: return)
```

e `0x48d150`:
```
cvar "GSDedicated"  == 0 ?  pula a checagem de modo
                         :  aceita apenas mode == "gpm_tut"  (strncmp 7)
registro [0x11df160]->vtable+0x48("ModInfo")   ; o objeto de mod; se nulo, append falha
```

Candidatos, em ordem de custo:

1. **`sv.adminScript "default"` não existe no bundle.** O `ServerSettings.con` (linha 18) aponta para um script de admin que não está em lugar nenhum: `ImportError: No module named default` no meio do boot do Python, 150 ms antes do "No maps". Um `default.py` mínimo em `C:\admin\` (ou `mods/bfheroes/python/`) é uma escrita de overlay e elimina essa variável.
2. **`ModInfo` ausente no registro da UI** — o append descarta silenciosamente quando o registry `[0x11df160]` não tem o objeto. Como o mesmo bundle sobe o servidor no Boxedwine, isto aponta para uma diferença de HLE (registro/`GetProcAddress`/COM), não para dado faltando.
3. **Ordem de execução do `maplist.con`**: se o `maplist.append` for executado antes do `Maplist`/`ModInfo` existirem, as linhas são descartadas sem erro. O teste que separa (2) de (3) é um `maplist.append` com um mapa que ignora a validação, ou um breakpoint em `0x48d150`.

Teste de campo feito nesta sessão para separar as hipóteses: `maplist.con` foi reescrito por overlay com quatro linhas — duas sintaxes de `maplist.append`, um segundo mapa (`heat`, `gpm_cq`) e uma linha de sonda inválida (`zzz_probe_unknown_command 1`) — para que (a) qualquer sintaxe aceita enchesse a lista e (b) uma mensagem de "comando desconhecido" provasse que o con é executado. Resultado: mesma saída (`No maps in maplist`, `exit(0)`), o que empurra a causa para a validação/ordem e não para a sintaxe.

### 18.6 Instrumentos novos (reutilizáveis)

| Arquivo | Para que serve |
|---|---|
| `poc/h.py` | roda um comando do harness e devolve o JSON já parseado (tira o banner `[harness] journal`) — evita reescrever isso em cada sonda |
| `poc/bs20.mjs` | boot cronometrado até o menu com o clique do herói na coordenada certa (`surface + (14,52)`) |
| `poc/bs21.mjs` | boot + captura do console da página por CDP (`Runtime.consoleAPICalled`) durante o PLAY NOW |
| `poc/bs22.mjs` | o mesmo drive, mas lê o ring inteiro de log **no instante em que o guest termina** — é o único jeito de pegar o `[EXIT-TRACE]` antes do spam de heartbeat |
| `poc/bs23.mjs` | idem com `args` de linha de comando injetados por `window.loadApp(path,{args})` (sem reescrever o `.wgb`) |

### 18.7 Artefatos

| Arquivo | Conteúdo |
|---|---|
| `logs/debug/menu20b.png` | menu principal, 800×600, a tela em que todos os cliques desta sessão foram medidos |
| `logs/debug/tut2.png` | a caixa "Play Tutorial" **marcada**, com o tooltip do jogo |
| `logs/debug/mm1.png`, `logs/debug/mm2.png` | tela de matchmaking ("searching for a suitable game…") e o botão Cancel |
| `out/22-exit-log.json` | ring de log (1 MB) em volta da saída: `FreeLibrary(swiffplayer)`, `ServerSettings.con`, Python host, `No maps in maplist`, `ExitProcess(0)` |
| `out/24-exit-log.txt` | ring completo capturado no instante do `ExitProcess` (com `[EXIT-TRACE]` e a pilha) |
