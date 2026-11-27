# R38 — card t_cd63d679: por que o Theater 18275 não abre, e o que a UI realmente faz

Binário: **`/tmp/bfh-crt`** (md5 `e140e287c9df9d2b39cc9d095d58fb64`, construído às 15:47 nesta rodada).
PoC/servidores: `fesl_poc.py` (18270 + 18275 TCP/UDP), `magma_https.py` (443) — supervisor
`/root/bfh-poc/start-backend.sh` intacto, nada reiniciado por este card.

Comando de todos os runs:

```
cd /root/bfh-work/poc/game && DSET=1 [knobs] nice -n 19 timeout <s> /tmp/bfh-crt ./bfheroes.exe > /tmp/<log> 2>&1
```

## 0. Veredito curto

**Gate NÃO cumprido**: em 11 runs (≈19 min de cliente rodando, 3 000+ frames cada nos longos) **não houve
nenhuma conexão em 18275** — nem TCP, nem UDP gamespy. Também não houve `pnow/Start`, nem `NuLoginPersona`,
nem instanciação do `PlasmaSocketManager`. O motivo medido não é "o servidor responde errado": é que **o front
end do cliente não tem caminho de entrada vivo** — nenhum dos três mecanismos possíveis chega ao UI:

| mecanismo | o que medimos |
|---|---|
| mensagens de janela (WM_MOUSEMOVE/WM_LBUTTONDOWN) | entregues e roteadas para a janela certa (`[wm] dispatch`), a proc da janela as **trata** — e o handler é o de *arrastar a janela*, não o UI |
| DirectInput mouse (kind 2) | o engine **nunca** chama `GetDeviceState`/`GetDeviceData` no mouse (só `GetCapabilities`, `SetDataFormat`, `SetProperty`, `SetCooperativeLevel`) |
| poll de cursor/teclas pelo player Flash (`SwiffPlayer.dll` importa `GetCursorPos`, `GetAsyncKeyState`, `GetKeyState`, `SetCursorPos`) | **zero** chamadas em 90 s (`INPLOG=1` registrou 1 única chamada, `GetKeyState(0x14)` de um campo de texto) |

Isso muda o diagnóstico do card: o front end **não está "parado esperando um clique"** que o runtime deixaria
de entregar — ele está **sem nenhum sumidouro de input**, e o clique que o card supunha como gatilho não existe
como caminho ligado nesta build.

## 1. O que foi consertado (e é progresso real, medido)

### 1.1 A janela do front end nunca recebeu `WM_NCCREATE` → `GWLP_USERDATA` era 0

A classe `"BFHeroes.Frame"` (proc `0x00662583`) é o **wrapper de criação** padrão do engine: em `WM_NCCREATE`
(`0x81`) ele pega `CREATESTRUCT::lpCreateParams` como *objeto da janela*, grava em `GWLP_USERDATA` e grava o
hwnd em `obj+4`; daí em diante **todo** mensagem vai para `obj->WndProc(...)` (0x00662484). O HLE nunca
mandava `WM_NCCREATE`, então `GWLP_USERDATA` ficava 0 e **todas** as mensagens caíam em `DefWindowProcA`
(que era um stub que devolvia 0). Resultado: `WM_CREATE`, `WM_PAINT`, `WM_SIZE`, `WM_ACTIVATE` e o mouse
morriam em silêncio — exatamente o sintoma "front end parado".

Desmontagem que sustenta isso (`objdump -d --start-address=0x662583`):

```
0x662586  cmp [ebp+0xc], 0x81        ; WM_NCCREATE
0x662598  mov esi,[ebx]              ; CREATESTRUCT->lpCreateParams = o objeto
0x66259d  call [SetWindowLongA]      ; SetWindowLongA(hwnd, GWLP_USERDATA(-21), esi)
0x6625a4  mov [esi+4], edi           ; obj->hwnd = hwnd
0x6625c1  call 0x662484              ; obj->WndProc(hwnd,msg,wp,lp)
```

e `0x662484` tem os `cmp edi,0x201` (WM_LBUTTONDOWN), `0x6624c2` (WM_MOUSEMOVE), `0x6624db` (WM_PAINT).

Conserto em `win32_ext.c`: `CreateWindowExA` monta o `CREATESTRUCT` em `0x0F020100` e entrega
`WM_NCCREATE` + `WM_CREATE` de forma síncrona; `DefWindowProcA` passou a devolver **TRUE para WM_NCCREATE**
(sem isso o `CreateWindow` abortaria no Windows real):

```
[window] class BFHeroes.Frame               registered, wndproc=0x00662583
[window] CreateWindowExA 00b00010 class=BFHeroes.Frame -> wndproc=0x00662583
[window] SetWindowLongA(hwnd=0x00b00010, idx=-21, 0x100e5c60) -> old 0x00000000
[window] DefWindowProcA(msg=0x081) -> 1
[window] WM_NCCREATE -> 1, WM_CREATE -> 0, userdata=0x100e5c60
```

### 1.2 Duas janelas, um único handle e um único wndproc

O cliente cria **duas** janelas: a `BFHeroes.Frame` (proc `0x662583` → objeto → `0x662484`) e uma de classe
**átomo 0x4**, cuja proc (`0x00661402`) é justamente quem guarda `WM_SIZE` (`[global+0x34/+0x38] = w,h`) e
`WM_ACTIVATE`/`WM_SETFOCUS` (`[global+0x3d/+0x40]` = flags de foco/ativo) — o estado que o sistema de input
do engine lê. O HLE dava **o mesmo handle** para as duas e `DispatchMessage` chamava sempre uma proc global.
Conserto: handle por janela (`0x00b00010`, `0x00b00020`, …), tabela handle→proc, `DispatchMessage` roteia
pelo `MSG.hwnd`, e **cada** janela recebe seu `WM_SHOWWINDOW / WM_ACTIVATEAPP / WM_ACTIVATE / WM_SETFOCUS /
WM_SIZE / WM_PAINT`:

```
[window] CreateWindowExA 00b00020 class atom=0x4 -> wndproc stays 0x00662583
[window] DefWindowProcA(msg=0x018) ... (0x1c, 0x06, 0x07)      <- chegaram na proc certa
```

### 1.3 DirectInput: auto-acquire (o que o Windows faz e o HLE não fazia)

`DITRACE=1`/`MTRACE=1` mostraram que o engine **não chama `Acquire`** em nenhum dos dois devices (confia na
aquisição automática do DirectInput para `DISCL_FOREGROUND` com a janela ativa). Sem isso, `GetDeviceData`
responderia `DIERR_NOTACQUIRED` para sempre. `com.c` agora adquire o device de teclado no primeiro
`GetDeviceData`/`GetDeviceState` (idempotente).

### 1.4 Injetor de mouse (novo, `BFH_MOUSE`) + cursor + estado DInput

`bfh_input.c`: `BFH_MOUSE="<frame>:move:x,y;<frame>:click:x,y;<frame>:down:x,y;<frame>:up"`, posta
`WM_MOUSEMOVE/WM_LBUTTONDOWN/WM_LBUTTONUP` no limite do frame (mesmo lugar das teclas), atualiza
`metal_set_cursor` (o `GetCursorPos` do HLE devolvia o centro fixo) e alimenta `DIMOUSESTATE2` em
`metal_fill_mouse`. `GetAsyncKeyState`/`GetKeyState` do HLE passaram a reportar `VK_LBUTTON` e as teclas do
teclado (antes o slot `GetAsyncKeyState` **sombreava** o handler do grupo C e devolvia 0 para tudo).

## 2. As medidas que fecham o diagnóstico do input

### 2.1 Mensagens chegam, são tratadas — e o handler é o de arrastar a janela

```
[mouse] frame 900: DOWN at (805,224) btn=1
  [wm] dispatch msg=0x200 wp=0x00000001 lp=0x00e00325 -> client (805,224) #2
  [wm] dispatch msg=0x201 wp=0x00000001 lp=0x00e00325 -> client (805,224) #3
```

Nenhum `DefWindowProcA(msg=0x200/0x201)` foi impresso: o objeto tratou. Mas `0x66241e` (o handler de
`WM_MOUSEMOVE`) é `GetWindowRect` + `MoveWindow` + `UpdateWindow` (IATs 0x12b9b18 / 0x12b9b6c / 0x12b9bb0) e
`0x661f2e` (o de `WM_LBUTTONDOWN`) grava a posição, seta `byte[obj+0x15]=1` (flag "arrastando") e chama
`SetCapture` — **é o arrasto da janela sem moldura**, não o UI.

### 2.2 Varredura de 24 cliques em grade: nada muda

Um run com 24 `click` (x ∈ {100,300,500,700,900,1100} × y ∈ {100,250,400,550}, frames 800..944):

```
frame_0780 2d4d5f56…   (antes)
frame_0790 2d4d5f56…
frame_0960 52f4dfa0…   (depois — o mesmo frame estático do R37)
frame_1000 52f4dfa0…
```

Nenhuma mudança visual, nenhum pacote FESL, nenhum `NuLoginPersona`. O frame estático `52f4dfa0…` é
byte-idêntico ao do R37.

### 2.3 Nada do runtime é consultado pelo UI

`INPLOG=1` num run de 90 s: **uma** linha, `GetKeyState(vk=0x14)` (VK_CAPITAL, de um campo de texto).
`MTRACE=1`: o device de mouse recebe **só** `GetCapabilities`, `SetDataFormat` (`df=0x00e8a9ac`),
`SetProperty`, `SetCooperativeLevel(hwnd=0x00b00020, 5)` — e mais nada, nem `Acquire` nem poll.
`SwiffPlayer.dll` (o player Flash, 209 imports bindados no HLE) importa `GetCursorPos`, `GetAsyncKeyState`,
`GetKeyState`, `SetCursorPos`, `SetCursor` — e não chama nenhum deles.

### 2.4 O que o front end desenha

Frame estático (`52f4dfa0…`), geometria medida na imagem: logo BATTLE em `(0,0)-(632,219)` (cortado na
esquerda), painel bege `(10,219)-(632,470)`, barra com contorno magenta `(589,210)-(1207,233)` com o texto
`POCHero` e o número `0`, e uma barra vertical escura em `(1187,232)-(1206,319)`. O `[ui-space]` do render
mostra que os draws do UI vivem num espaço de **20480×15360** (16×1280 × 16×960, 4:3) — espaço de UI do
engine, não erro de escala demonstrado. Os PNGs em `Menu/External/FlashMenu/images/staticAds/` (banners de
anúncio) **existem no `bfheroes-game3.zip` e faltam na instalação** do PoC: o painel bege é o slot de
anúncio sem imagem. Isso é cosmético e **não** explica a ausência de input.

## 3. Os gatilhos do Theater que o card pedia para nomear

* O Theater é servido pelo **Plasma GameBrowser** (`PlasmaSocketManager`, `PlasmaSearchManager`,
  `GameBrowserManager`, `PlayNowManager` — RTTI no exe). Em **todos** os logs desta rodada:
  `grep -icE 'plasma|GameBrowser|PlayNow'` = **0**. O subsistema nunca é instanciado.
* O caminho esperado seria: escolher herói/persona no front end → `acct/NuLoginPersona` (comando que o
  cliente **tem** registrado: tabela em `0x8bc57a`, handler em `0x11fcbb8`) → o serviço `GameManager`
  (registrado em "Connect-time" no boot) abre o socket do Theater → `pnow`/`GetServerList`.
  O cliente **não envia** `NuLoginPersona` em nenhum run: ele para depois de `NuGetPersonas` /
  `NuGetAccount` / `GetStats` / `NuLookupUserInfo`.
* Também existe o comando de script `setSearchTypeToJoinServer(std::string, int)` (cctor em `0x42e9af`,
  args registrados `std::string`+`int`, retorno `void`). **Mas** as mensagens que ele produziria
  (`"GameBrowserManager: Setting search type to joinServer ip: %s port: %i"`, `"... did not specify
  +plasmaServerIP ..."`) **não têm nenhuma referência de código no exe** (`refs=0` para os 4 bytes do ponteiro
  em todo o arquivo) — são strings mortas nesta build.
* Consequência prática testada: passar `+setSearchTypeToJoinServer 127.0.0.1 18275` e `+joinServer
  127.0.0.1:18275` na linha de comando (`BFH_CMDLINE`, buffer do runtime ampliado de 64 → 512 bytes) **não
  produz nenhuma linha de log e nenhuma conexão** — os dois caminhos de linha de comando não existem aqui.
* EasyWeb (o browser embutido do front end): continua como no R37 — 832 chamadas no slot `+0x04` (poll) e
  **nenhuma** no `+0x08` (o *load* de página). Nenhuma URL é pedida, então não há página para clicar.

## 4. Estado do cliente com este binário (sem regressão)

Run de 140 s (`/tmp/H13_INPUT.log`, o binário final):

```
SIGSEGV / [fatal] 0 · [missing] 2 (era 3) · 19,4 fps · present=2520 · draws 70 995 (28,2/frame)
FESL: NuLogin … encryptedInfo=POC-TOKEN-0001 · NuGetPersonas · NuGetAccount · GetStats ×2 · NuLookupUserInfo
[stats] loop peek=0 hit=24 getmsg=2544 dispatch=24 msgs=24     <- 24 = 5 de criação + 19 do injetor
```

`[missing]` caiu de 3 → 2 porque o caminho de mensagens agora executa código real do guest em vez de cair num
alvo fora do lift. Nada de servidor foi alterado nesta rodada (FESL/Magma iguais ao R37).

## 5. Knobs novos/úteis

```
BFH_MOUSE="800:move:640,360;900:click:805,224;1000:up"   injetor de mouse (frame:evento:x,y)
BFH_MOUSE_LOG=1        imprime cada mensagem de mouse despachada para o guest
INPLOG=1               GetCursorPos / SetCursorPos / GetAsyncKeyState / GetKeyState / SetCapture
MTRACE=1               toda chamada no device de mouse do DirectInput
WNDLOG=1               classes registradas, CreateWindowExA, WM_NCCREATE/WM_CREATE, SetWindowLongA
BFH_CMDLINE="…"        linha de comando do guest (agora até 512 bytes)
```

## 6. O que fica aberto (e é o próximo muro, maior que este card)

O Theater só é aberto pelo `GameBrowserManager`, que só roda depois do `NuLoginPersona`, que só sai quando o
front end considera um herói selecionado — e o front end **não tem input vivo** nesta build. As três saídas
possíveis, em ordem de custo:

1. **Achar o sumidouro de input do hfe** (não do Win32): a função que o loop chama para "rodar o UI" e o
   ponto onde ela lê o cursor (o `SwiffPlayer` pode receber o mouse por uma API própria, não por
   `GetCursorPos`). Instrumentar `hfe`/`SwiffHost` com o método objcopy+wrapper (renomear símbolo do shard e
   envolver com log) para ver se existe e se é chamada; se nunca é chamada, o loop do front end não está
   rodando.
2. **Completar os assets do front end** (`Menu/External/FlashMenu/Cursor/*.ani`, `images/staticAds/*.png`,
   `images/blank.png`, os `.con`/`.gsc` de `FlashMenu`) a partir de `bfheroes-game3.zip` e ver se o UI passa
   a desenhar/registrar o cursor e os botões.
3. **Implementar o browser embutido (EasyWeb) + servir o portal** — é o caminho pelo qual o BFH original
   levava o jogador ao "Play Now" (o `EasyWeb.dll` é um WebKit embutido; hoje o HLE responde a *forma* da
   vtable e nunca carrega página). É um card de outra natureza (browser HLE) e precisa de decisão do dono.

Enquanto nenhuma dessas três acontecer, o gate do card (conexão TCP em 18275 com dados do cliente) **não é
alcançável por input sintético** — o mouse e o teclado chegam ao guest, mas não existe caminho deles até o
front end nesta build.

## 7. Rodada final (binário `1adf308f7640353b64c1f026dbc2cbf8`) — o que ainda foi consertado

### 7.1 A janela de átomo recebia a proc errada

O `CreateWindowExA` da classe **átomo 0x4** existia mas herdava a proc da janela anterior; agora ele usa a
**última classe registrada** (a do engine, `0x00661402`), que é quem guarda `WM_SIZE` (w/h em
`[0x11c8384+0x34/+0x38]`) e `WM_ACTIVATE`/`WM_SETFOCUS` (flags em `+0x3d/+0x40`):

```
[window] CreateWindowExA 00b00020 class atom=0x4 -> wndproc=0x00661402
```

### 7.2 `PtInRect` e `MoveWindow` (as duas que faltavam no caminho do clique)

`0x661f4c` (o handler de `WM_LBUTTONUP` da moldura customizada) faz `PtInRect(&rect, x, y)` sobre as duas
caixinhas de 21×19 em `0x111b2d0`/`0x111b2e0` — despejadas do `.data`: `(1018,13,1039,32)`, `(794,13,815,32)`
(os botões de **fechar/minimizar** da moldura, do tamanho exato do PNG 21×19 que o UI carrega). Com
`PtInRect` devolvendo 0 (UNIMPLEMENTED), **todo clique parecia estar fora da janela**; dentro delas o cliente
faz `PostQuitMessage(0)`. `0x66241e` (`WM_MOUSEMOVE`) faz `GetWindowRect` + `MoveWindow` + `UpdateWindow`
(arrasto da janela sem moldura) e `MoveWindow` também era UNIMPLEMENTED. Ambos implementados nesta rodada.

Isso fecha a pergunta do card de forma definitiva: **o caminho `WM_MOUSEMOVE`/`WM_LBUTTONDOWN/UP` da janela é
o arrasto + os botões da moldura, não o UI** — não existe clique de UI por mensagens de janela.

### 7.3 O engine tem uma cadeia de *listeners* de mensagem — e ela é alcançada

`0x661402` (proc da janela do engine) percorre uma lista ligada em `[0x11c8384]+8` e chama
`listener->[+8](hwnd, msg, wp, lp)` para cada listener. As mensagens de mouse passam por ela. O log mostra
`[missing] tail dispatch a 0x00b00020`: **um** listener tem como callback o próprio handle da janela (o mesmo
defeito já existia com o handle antigo, `0x00b00001`) — é bookkeeping do guest, não um bloqueio novo.

Estado do cliente no run final de 150 s (`/tmp/H14_FINAL.log`): 0 SIGSEGV, `[missing]` 3 (a mesma família de
antes: 2 no lift + 1 listener), 2 700 presents, 77 577 draws, `[inp]` 1 chamada, **zero** poll de device,
frames 880/1050/1150/1300 byte-idênticos (`52f4dfa0…`) e **nenhuma** conexão em 18275.

## 8. Tentativa final: assets do cursor + `LoadCursorFromFileA`

Binário `541d7417b96508161ee88396b38503a8`. O `Menu/External/FlashMenu` da instalação do PoC estava
incompleto (faltavam `Cursor/*.ani` e `images/staticAds/*.png`); extraí esses dois subdiretórios de
`bfheroes-game3.zip` para `game/Menu/External/FlashMenu/` **sem sobrescrever** nenhum `.dfm`, e implementei
`LoadCursorFromFileA`/`LoadImageA` devolvendo handles distintos:

```
[window] LoadCursorFromFileA("menu/external/flashmenu/cursor/cursor_arrow.ani") -> handle
[window] LoadCursorFromFileA("menu/external/flashmenu/cursor/cursor_busy.ani") -> handle
[window] LoadImageA("") -> handle
```

Run de 150 s com 3 cliques e 2 movimentos: frames 780/950/1100/1250/1400 → **52f4dfa0… em todos** (o mesmo
frame do R37), 0 SIGSEGV, `[missing]` 3, `[inp]` 1 chamada, **0 conexões em 18275**. Ou seja: nem o cursor
nem os assets mudam o estado — o front end não lê mouse por nenhum caminho que o runtime possa alimentar.

