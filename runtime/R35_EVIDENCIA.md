# R35 — card t_f616b15c (F5): estabilidade, prova visual (janela X11) e fechamento do estado

Binário do gate: **`/tmp/bfh-f5`** — 564 082 776 B, md5 **`35ad2b8ae5530f58eb2c55e892a9358b`**
(ponto de partida: `/tmp/bfh-f4d`, md5 `3fd762cb1cbedb5da6351810163b6fb0`).

Comandos do gate (a partir de `/root/bfh-work/poc/game`):

```bash
# janela X11 + screenshots + amostragem de RSS (/tmp/f5/gate.sh)
Xvfb :99 -screen 0 1280x720x24 -nolisten tcp &
DISPLAY=:99 BFH_X11WIN=1 BFH_X11EVERY=1 WM_GATE_REPORT=300 \
  GLDUMP=2,60,300,600,900,1200,1500,1800,2100 GLDUMPDIR=/tmp/f5/gate/frames \
  nice -n 19 timeout 260 /tmp/bfh-f5 ./bfheroes.exe
import -window 0x00200001 shot.png        # e/ou: xwd -id 0x00200001 > shot.xwd

# passo 1 do card: W32LOG (rodado no binário F4 de partida, 40 s)
W32LOG=1 BFH_REPORT=1 nice -n 19 timeout 40 /tmp/bfh-f4d ./bfheroes.exe
```

Artefatos no diretório do runtime: `f5_window_loading.png` (janela X11, t=21 s),
`f5_window_error.png` (janela X11, t=90 s), `f5_window_xwd.png` (o mesmo frame via `xwd`),
`f5_frame_0002.png` / `f5_frame_0060.png` (PNG do próprio renderer), `gate_f5.log`,
`f5_w32log_unimpl.log`, `f5_rss_gate.txt`, `f5_rss_early.txt`.

---

## 1. Passo 1 — W32LOG: quantas APIs ainda caem no stub

Rodada de 40 s com `W32LOG=1` no build de partida (F4): **23 nomes distintos** caíram no stub
genérico. A tabela traz o call site medido e quantas vezes o nome apareceu no log de 714 MB.

| API | call site | chamadas em 40 s | onde está |
|---|---|---|---|
| `MSVCR90!_onexit` / `__getmainargs` / `__dllonexit` | 0x8ae07e / 0x8ae1cb / 0x702162e1 | 1 / 1 / 1 | CRT / DllMain |
| `KERNEL32!GlobalAlloc` / `GlobalLock` | 0x6622b2 / 0x6622bc | 1 / 1 | decoração de janela MFC |
| `GDI32!CreateRoundRectRgn` / `CreateSolidBrush`, `USER32!SetWindowRgn` | 0x662778 / 0x66179d / 0x662784 | 1 / 1 / 1 | idem |
| `KERNEL32!GlobalMemoryStatusEx` | **0x7002a400** | 5 | **RendDX9 (init do renderer)** |
| `ole32!StringFromGUID2` | **0x7005b673** | 1 | **RendDX9** |
| `USER32!InflateRect` | **0x7011a752** | 2 | **RendDX9** |
| `MSVCP90!?uncaught_exception` | 0x402f0f | 1 | app |
| `MSVCR90!_splitpath` / `_malloc_crt` | 0x9ce97d / 0x7021665f | 1 / 2 | CRT / DllMain do renderer |
| `USER32!RegisterWindowMessageA` / `GetKeyState` / `GetFocus` | 0x401720 / 0x4019b2 / 0x84e65e | 1 / 1 / 3 | app (campo de texto / janela) |
| `KERNEL32!FindFirstChangeNotificationA` | 0x837825 | 6 | monitor de arquivos |
| `MemoryDll!register_err_callback` / `addMemoryName` / `memory_update_modules` | 0x485160 / 0x701e74aa / 0x864e4d | 1 cada | MemoryDll |
| `EasyWeb!setLogger` / `createEasyWebCore` | 0x700baaba / 0x700baac1 | 1 cada | EasyWeb.dll (não liftado) |

**Nenhuma delas está no caminho do frame.** Medido, não deduzido:

* os call sites são de init/UI (`0x40xxxx` do app, `0x66xxxx` da decoração MFC, `0x70xxxx`
  do init do RendDX9, `0x86xxxx`/`0x9cxxxx` do CRT/DllLoad) — o laço de frame do BFH é
  `GetMessageA → app → IDirect3DSwapChain9::Present` e só toca imports servidos em `com.c`;
* o gate de 260 s produziu **4 620 presents e as 16 linhas `UNIMPLEMENTED` restantes são todas
  `frame 0`, com a última delas na linha 2 182 de um log de 2 585 linhas, antes do primeiro
  `present`** — nenhuma apareceu durante o laço.

Conclusão do passo 1: **o caminho do frame não tem API UNIMPLEMENTED**; o que existe é init,
decoração de janela, CRT e dois pontos do *init* do renderer.

## 2. O que foi implementado (grupos A, C, D, E)

Respostas reais, porque o 0 genérico é uma mentira plausível para quase todas (FALSE "sem
memória", "sem foco", "região vazia") e porque um BOOL que devolve 0 transforma sucesso em falha
e vice-versa. Todas com `nargs` corrigidos na `fix5[]` de `win32.c` (a classe de bug de drift de
pilha: `argcount.py` deixa 0 para stdcall e nenhum call site liftado desempilha).

* **A — renderer**: `GlobalMemoryStatusEx` (MEMORYSTATUSEX de 64 B: 8 GB/5 GB livres — o
  renderer lê isto em 0x7002a400 para escolher qualidade de textura), `StringFromGUID2`
  (`{XXXXXXXX-…}` em UTF-16, 39 WCHARs), `InflateRect` (RECT real).
* **C — input/janela**: `GetKeyState`/`GetAsyncKeyState` (0x8000 quando a tecla está down, lida
  do estado do `keyboard.c` por tabela VK→DIK — o bit de *toggle* não é modelado, e o único
  consumidor é `VK_CAPITAL` num campo de texto), `GetFocus` (o HWND virtual), 
  `RegisterWindowMessageA/W` (id estável em 0xC000..0xFFFF por FNV-1a).
* **D — CRT/init**: `_splitpath` (semântica MSVC, 5 buffers com cap 260), `_malloc_crt`,
  `?uncaught_exception` (0 = não está desenrolando), `FindFirstChangeNotificationA`
  (+`FindNext`/`FindClose`) devolvendo um evento que nunca sinaliza, e os três exports da
  MemoryDll (`register_err_callback`, `memory_update_modules`, `addMemoryName` — todos `__cdecl`)
  que antes viravam 0.
* **E — o prefixo do log do front end**: `GetComputerNameA`, `_localtime64_s` (`struct tm` de
  nove `int`), `_mktime64` (`__time64_t` em EDX:EAX) e `strftime`. Sem elas o buffer de data
  ficava sem escrever e **toda** linha que o jogo imprime saía como `[G?? ]`; agora sai
  `[01:28:44 PM]   ServerInfo:`.

Efeito colateral real: com `fprintf` implementado no `fileio.c` (via `crt_fp_get` +
`guest_vformat`), o **arquivo de log do próprio engine** passou a ser escrito
(`mods/bfheroes/Logs/Backend/*.txt`: `Magma environment set to PROD`, `Magma: https://127.0.0.1/`).
No caminho apareceu um bug de formatação: `guest_vformat` pulava **um** `I` do prefixo MSVC e
parava nos dígitos, então `%I64d` virava o literal `%6` seguido de `4d`; agora `I64`/`I32`/`ll`
são consumidos e as conversões inteiras de 64 bits leem dois dwords.

Resultado: **23 → 16** nomes UNIMPLEMENTED; os 10 que apareceram de novo (LoadImageA,
LoadCursorFromFileA, nextVisualFrame, sputc/sputn, _difftime64) só existem porque o boot agora
vai mais longe.

## 3. A regressão que apareceu — e o que ela ensinou (grupo B)

A primeira rodada com A+B+C+D implementados **morreu com /GS** (`0xC0000409`, `exit=0`) sem
apresentar um frame: `[gs] failing frame ExceptionAddress=0x008ae013`, pilha cheia de UTF-16
(`0x00660062` = `b\0f\0`), `swf: SettingsRepostitory=0` (o SwiffPlayer nem carregou).
Bisect com `NOF5=<letras>` (knob por grupo, no binário): desligar **B** volta tudo ao normal
(480 presents em 40 s); desligar A, C **ou** D mantém o crash → o culpado é B.

Causa: responder a decoração de janela da MFC (`GlobalAlloc` com ponteiro de verdade, handles
GDI, `SetWindowRgn` = 1) faz aquele caminho **continuar** e entrar em
`CreateStreamOnHGlobal` (0x6622eb) e `GdipAlloc` (0x661e75) — stream de ole32 e GDI+, nenhum
dos dois implementado aqui — e ele então corrompe o próprio frame. Com 0 na resposta o app trata
como "sem decoração" e segue (é o comportamento do F4).

Decisão: **B fica desligado por padrão** (`F5B=1` liga, para quem implementar aqueles dois), e o
resto fica ligado. Medido depois disso: `NOF5` vazio = 360 presents/35 s, e desligar A, C ou D
isoladamente também não muda nada → nenhum dos grupos ligados é fonte de instabilidade.

## 4. A janela do jogo agora existe de verdade (X11)

O HWND do guest é virtual (HLE). `bfh_gl.c` ganhou um *host* de janela X11 opcional
(`BFH_X11WIN=1`, `BFH_X11EVERY=<n>`, `BFH_X11TITLE=<s>`): no `metal_present` o back buffer é
lido e copiado 1:1 (flip de linha + RGBA→BGRX) para uma janela 1280x720 de tamanho fixo em
`$DISPLAY`, com `XPutImage` + `XFlush`. Cabe em Xvfb; não compõe, não escala, não sintetiza nada.

**Prova de que a janela mostra o frame do jogo:** a captura com `import -window` do frame 2100 é
**pixel-idêntica** ao PNG que o próprio renderer escreveu (`diff = 0 de 921 600 pixels`), e a
captura via `xwd` convertida também dá **0 pixels de diferença**. O estado de carregamento da
janela (`f5_window_loading.png`, t=21 s) tem 11 191 cores distintas contra 11 185 do
`frame_0002.png` do renderer e difere dele em 1 331 px (o texto "Initializing.../Connecting..."
animando) — mesma tela, instante diferente.

## 5. Gate (medido, um run de 260 s)

| item | valor |
|---|---|
| presents do renderer | **4 620 em 260 s** (17,8 fps; `frame_ms_avg` 53,6 ms; readback 10-13 ms) |
| frames mostrados na janela X11 | **4 600** (todo frame apresentado é copiado; ~46 linhas `[x11] … frames shown`) |
| iterações do laço principal | **4 500** (`GetMessageA`; `PeekMessageA` = 0), 5 mensagens despachadas |
| draws | **69 212** = 15 por frame; `settex ok=184 459` |
| SIGSEGV / `[fatal]` | **0 / 0** |
| `[missing]` | 3 (baseline: 0x40100a de 0x6614e9, 0x949b5c de 0x948ec7, tail 0xb00001) |
| memória (RSS) | 519 MB @20 s → 566 @26 → 569 @32 → 599 @90 → 628 @150 → 660 @210 → **675 MB @240** |
| threads | 20 |
| captura | `import` + `xwd` na janela 0x00200001, 1280x720, em 7 instantes |

Imagens: `frame_0002` = tela de carregamento (retrato + "Initializing..."/"Connecting...",
11 185 cores); `frame_0060` = diálogo "Error"/"OK" (5 540 cores) e **`frame_0300..frame_2100`
são pixel-idênticos entre si (diff = 0)** — o front end está parado nesse diálogo desde o frame
~60, o que é uma medida, não uma impressão.

## 6. Limites honestos (o que não funciona)

1. **O front end para num diálogo "Error"/"OK" a partir do frame ~60** e não sai dele. O
   diagnóstico do F4 continua valendo (o diálogo é desenhado pelo próprio Flash/SwiffPlayer,
   `PeekMessageA`=0, sem fila de mouse). Os 16 UNIMPLEMENTED restantes são justamente os
   candidatos a "por que a UI desiste": `LoadImageA`/`LoadCursorFromFileA` (0x4ba6ba/0x4ba761),
   `sputc`/`sputn` (streambuf do `basic_filebuf`, 0x45c1a8/0x402fe8), `_difftime64`,
   `?nextVisualFrame`, `GlobalAlloc`/GDI (grupo B, com causa medida na §3), `EasyWeb`
   (`EasyWeb.dll` não é liftado) e o CRT (`_onexit`/`__getmainargs`/`__dllonexit`).
2. **`GlobalAlloc`/`CreateRoundRectRgn`/`SetWindowRgn`/`CreateSolidBrush` continuam no stub**
   por decisão medida (§3), não por esquecimento.
3. **RSS cresce ~40 MB/min** (519→675 MB em 220 s). A arena do heap guest é *bump only*
   (`gheap_alloc` em `bfh_stubs.c` nunca reusa), então toda alocação é permanente até o processo
   terminar; não há vazamento de host no caminho novo (o buffer de readback é `malloc`/`free` por
   frame e o `XImage` é alocado uma vez).
4. **A janela X11 é um host, não o HWND do guest**: eventos do X não voltam para a fila do guest
   (o teclado continua sendo `BFH_KEYS`/`BFH_KEYSCRIPT` + `kbd_set_key`). Fechar a janela não
   encerra o jogo.
5. **`GetKeyState` não modela o bit de toggle** (Caps/Num), e `_difftime64` continua sem
   implementação porque devolve `double` em `st0` e o dispatcher HLE só entrega `EAX`.
6. O caminho do frame segue **sem shader do jogo** (bytecode de 8 bytes do `D3DXAssembleShader`) e
   com o fallback fixo de UI em 1/16 px — limites herdados do card D/R33, não desta fase.

## 7. Arquivos

`bfh_gl.c` (janela X11 + knob), `win32_ext.c` (grupos A/C/D/E + `f5_*` + `guest_vformat` com
`I64`/`ll` + `f5_group_off`), `win32.c` (`fix5[]` por grupo + declaração), `fileio.c` (`fprintf`
pela tabela `CRTF`), `build_f3d.sh` (`-lX11`), `ESTADO.md`, este `R35_EVIDENCIA.md`.
Nada em `gen/`, `gen/rdx`, `/root/bfh-recovery` ou `/root/pool/projects/bfh-browser`.
