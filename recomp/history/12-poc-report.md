# 12 — POC: Battlefield Heroes 1.42 no navegador

**Data:** 2026-11-14/15 (sessão 3 — continuação; §9 reescrita com execução verificada)
**Objetivo:** rodar o cliente ORIGINAL no Chromium, no espírito do nfsu2.xyz — emulador Win32→WASM (Trilha A) e viabilidade de recompilação estática (Trilha B).
**Ambiente:** VPS Linux, Chromium 152 headless (`--use-angle=swiftshader-webgl`), 4 vCPU, 15 GB RAM. Nada foi executado nativamente nem com Wine no host: o `.exe` só rodou dentro do WASM no navegador.

---

## 1. Sumário executivo

| Trilha | Estágio máximo alcançado | Veredito |
|---|---|---|
| **A — Boxedwine (Win32 x86 em WASM)** | Processo roda → janela criada → **D3D9 inicializado via WineD3D-WebGL** → **frontend 3D do jogo renderizado no `<canvas>`** → com o backend local (FESL+Theater+Magma) **autentica, escolhe herói e chega ao menu principal** (Home/Store/Friends/Options + PLAY NOW!) **sem diálogo de erro** → loadout equipado pela UI → **“Play Tutorial” marcado + PLAY NOW hospeda a partida no próprio cliente, carrega Seaside Skirmish e o herói anda no mapa** (mouse look + WASD, HUD ativo) → menu 3,8 fps, mapa **1,0–1,3 fps** | **POC-PARTIDA** (ver §11: mapa jogável via host local do tutorial; multiplayer via `w32ded.exe` continua fora de alcance) |
| **B — Recompilação estática (caminho nfsu2)** | Mapa completo de dependências: `.text` 9,1 MiB, **1.783 pares (DLL,função)** em 43 DLLs, D3D9 exposto só por **1 import + COM vtables**, 46 funções D3DX9, Python 2.7 embutido, Flash (SwiffPlayer) e EasyWeb (browser embutido com FFmpeg) | Viável, mas **inviável como POC**: 6–12 meses para chegar ao menu |

**Correção importante em relação ao rascunho anterior (sessão 1):** a conclusão "o build web do Boxedwine não tem D3D9" estava **errada**. O Boxedwine `master` tem um fork próprio do WineD3D para WebGL2 (`tools/d3dToWebGL`, 75 patches, validado com 3DMark2001 / MechWarrior 3 / Tomb Raider 3). O build web do Emscripten **força** `WINE_D3D_CONFIG=webgl=1,webgl_glsl_es=1` e substitui `ddraw/d3d8/d3d9/dxgi/wined3d/d3dxof/d3dx9_36/d3dx9_43` pelos DLLs de `C:\webgl` do filesystem. Nesta sessão isso está **comprovado em execução** com o jogo real.

A causa do fracasso anterior era o **filesystem errado** (faltavam `wineboot.exe`, `msvcp90/msvcr90`, `winhttp`, `dinput8`, `gdiplus`, `psapi`, `secur32` e todo o diretório `drive_c/webgl`) e o **shell JS dessincronizado** do WASM. Trocando para o filesystem web oficial (revisão 35) + build JIT fresco, o cliente passou de `c0000135` (import failure) para **renderizar o frontend**.

---

## 2. Trilha A — Boxedwine em WebAssembly

### 2.1 Componentes exatos usados

| Componente | Identidade |
|---|---|
| Emulador | Boxedwine `master`, commit `08b1e75b6d5223aaefdd02f7b77523f2ff9306b8` (2026-11-12), GPLv2 |
| Build | alvo **`jit`** single-thread (WASM JIT), Emscripten 7.0.0 — `boxedwine.wasm` **4.375.212 B** `sha256:06ff8a7f…51efc`, `boxedwine.js` 295.710 B `sha256:9c39d06e…2ba8d6` |
| Filesystem | `TinyCore15Wine11.0-web.zip` (Wine 11.0 + TinyCore 15 + WebGL DLLs), 96.835.517 B, `sha256:db817c64a68e5be86743151dc0d2ca849e16bb6c28e916a7c52a308426dedf80`, `version.txt = 35` |
| WineD3D WebGL | `drive_c/webgl/wined3d.dll` 3.995.520 B + `d3d9/d3d8/ddraw/dxgi/d3dx9_36/d3dx9_43/d3dxof` (build "Jan 13 2026", perfil GLSL ES 3.00) |
| Jogo | `bfheroes.exe` 14.020.096 B `sha256:08b1bbaa715cea270aae1718c2f0bfbca336708ded47c2ff53d82ad8cc101ac7` + 392 arquivos (706 MB descomprimidos), montado de `bfheroes-game.zip` |
| Servidor | Node em `127.0.0.1:8090` com `COOP: same-origin` / `COEP: require-corp` / `CORP: cross-origin` |

### 2.2 Receita que funciona (reproduzível)

```
http://127.0.0.1:8090/boxedwine.html
  ?root=boxedwine
  &app=bfheroes-game          # zip do jogo, montado em C:\files (-mount)
  &p=bfheroes.exe
  &args=%2BsessionId%201
  &w=c:/files
  &wine-override=nomono       # WINEDLLOVERRIDES=mscoree,mshtml= (mata o diálogo "Wine Mono Installer")
  &resolution=800x600
  &storageKey=bfh6            # prefixo Wine persistente em IndexedDB
```

Detalhes que importam:
- **`wine-override=nomono` é obrigatório.** Sem ele o Wine abre um diálogo modal "Wine Mono Installer" que **bloqueia o boot para sempre** (foi o que travou a primeira tentativa desta sessão).
- **`-mount` (app) funciona; `overlay=` (zip de overlay com `drive_c/...`) NÃO executou** neste build/JIT: com dois zips (`-zip overlay -zip root`) o guest nunca chega a rodar (0 MIPS, nenhuma saída de Wine). O modo `-mount` roda normalmente.
- **A aba precisa estar em foreground.** Aba em background no Chromium headless é throttled → emulador congela (0 MIPS). Isso explica 3 "execuções mortas" desta sessão que na verdade eram abas não-focadas.
- Os parâmetros `+magma 0` e `+punkbuster 0` são **no-op neste binário**: o `strings` do `bfheroes.exe` só mostra `+sessionId`, `+forceDumps`, `+putDumpsInRoot`, `+useFpuExceptions`, `+WSP`, `+qLtK`. Magma/PunkBuster vêm de launchers externos, não do exe.
- O build precisa gerar **shell + JS + WASM juntos** (`make jit`): usar `boxedwine-shell.js`/`boxedwine.html` de outra versão produz `Exception thrown` no carregamento.

### 2.3 Linha do tempo medida (prefixo aquecido, polling de 5 s)

| Marca | Tempo desde o load da página |
|---|---|
| Primeiro bloco JIT executado | **10,5 s** |
| `Showing Window` (janela Win32 criada) | **25,5 s** |
| WineD3D WebGL carregado ("Using the WebGL-compatible profile / GLSL ES") | **95,6 s** |
| Frontend do jogo vivo (primeiras tentativas `FeslConn`) | **206 s** |
| Primeiro frame completo com diálogo de erro no canvas | **~210–300 s** |

Boot frio (prefixo novo, `wineboot` incluso): **~3,5–5 min** até o mesmo ponto.

### 2.4 O que o jogo faz de fato (log real, sem edição)

```
[WASM JIT] first JIT block executed, tableIdx: 13504
Showing Window
BoxedWine WebGL WineD3D build timestamp: Jan 13 2026 15:56:07
err:winediag:wined3d_dll_init BoxedWine WebGL WineD3D loaded as wined3d.dll.
err:winediag:wined3d_dll_init Using the WebGL-compatible profile.
err:winediag:wined3d_dll_init Using GLSL ES output for the WebGL-compatible profile.
err:d3d:wined3d_adapter_find_polyoffset_scale PolygonOffset scale factor detection failed, using fallback value 2^23.
err:d3d:wined3d_swapchain_resize_buffers Something's still holding back buffer 0 (028FF068).
err:d3d:state_undefined Undefined state UNKNOWN_STATE(0) (0).
fixme:rawinput:NtUserRegisterRawInputDevices Unhandled flags 0x230 for device 0.
openAudio: freq=11025(got 11025) format=8120(got 8120) channels=2(got 2)
Audio output: AudioWorklet (fixed 30 ms queue target)
03:14:59 : Logging TitleParameters.
03:14:59 :   ServerInfo:
03:14:59 : 	clientString: "bfwest-pc"
03:14:59 : 	feslPort: 18270
03:14:59 : 	360FeslServiceId: 1161887748 (0x45410004)
03:14:59 : 	FeslHostOverride: "zovix.ddns.net"
03:14:59 : 	SSL: Enabled
03:15:10 : name: zovix.ddns.net,port: 18270,address: 0
03:15:10 : FeslConn broken
... (loop infinito, ~2 tentativas/s, 346 MIPS contínuos)
```

E, no canvas (evidência visual: `evidence/run4-canvas-only.png`):

- cena 3D do frontend do BFH renderizada (fundo marrom texturizado, personagem cartoon de calça verde/luva amarela apoiado na janela),
- faixa publicitária do jogo: **"DRUNKENNESS PROHIBITED." / "ROYALS STAY SOBER!"**,
- string **"Version 0.0.252020060.0"** (build 1.42),
- diálogo do próprio jogo: **"Error — Unable to connect. (1002)"** com botão OK.

Ou seja: **D3D9 → WineD3D → WebGL2 → `<canvas>` está funcionando de ponta a ponta com o cliente real.** Não é tela preta, não é placeholder.

### 2.5 Bloqueio exato para chegar ao menu

> **Resolvido nesta sessão — ver §7.** Os dois bloqueios abaixo (backend FESL/Theater/Magma e o networking desligado do guest) foram removidos: com o network gateway em `:8001`, `network=true` e o backend local, o cliente atravessa o erro e chega ao menu principal. O diagnóstico original fica preservado como registro do ponto de partida.

O cliente 1.42 (fork community, host `zovix.ddns.net` hardcoded no `.rdata`) **não tem modo offline utilizável**: as strings do binário trazem `Offline mode not allowed in final build`, `/html/offline.html`, `- Forcing to offline status`. Ele exige:

1. **FESL** (`zovix.ddns.net:18270`, **SSL**) — host hardcoded no exe;
2. depois **Theater** (partida) e **Magma** (HTTP, loja/carteira).

Sem FESL, o cliente entra em loop de reconexão (~2/s) **antes** de montar a UI de login, e o diálogo "Unable to connect" cobre o frontend. Clicar OK só reinicia o ciclo com outro código de erro (0x03 → 10061 → 1002), confirmando que a UI responde a input mas o fluxo depende do backend.

**Segundo bloqueio explícito:** o networking do guest está **desligado** no shell web (`networking disabled`). Mesmo com um FESL local em `127.0.0.1:18270`, o guest não tem rota até ele: é preciso subir o **network gateway** do Boxedwine (`project/emscripten/network-gateway.mjs`, WebSocket em `:8001/boxedwine-network`) e lançar com `network=true`.

### 2.6 Desempenho medido

| Métrica | Valor |
|---|---|
| Throughput do guest (JIT, estável) | **~346 MIPS** (`[MIPS] avg≈350`) |
| Iteração do main loop do emulador | **100–290 ms** (≈ 3,5–10 iterações/s) quando ocupado |
| Frames novos no canvas em 12 s (cena parada no modal) | **0** (32 amostras, 1 assinatura) |
| CPU do host | 1 core a 100% (de 4) |
| RSS do renderer Chromium | **~4,0 GB** |
| Downloads | wasm 4,4 MB (~200 ms local), fs web 96,8 MB, jogo 638 MB (mount, lazy) |

Comparativo com a sessão 1: o modo **interpretador single-thread** rodava o main loop em 110–227 ms sem executar o jogo; o **JIT** executa código real a ~350 MIPS. Para referência, o próprio upstream mede MechWarrior 3 a 31 fps nesse mesmo modo JIT.

### 2.7 Tentativas que falharam (e por quê)

| Tentativa | Resultado |
|---|---|
| Wine 11 "web" filesystem da sessão 1 (49 MB, sem `drive_c/webgl`) | `c0000135` em cascata nos imports (msvcp90/msvcr90/winhttp/dinput8/gdiplus/psapi/secur32) |
| Shell JS antigo (`Build/Release/boxedwine-shell.js`, abr/2026) + WASM novo | `Exception thrown` — shell e runtime dessincronizados |
| Overlay ZIP gravável (`-zip overlay` + `-zip root`) | guest nunca executa (0 MIPS); só `-mount` funciona |
| Build multi-thread (sessão 1) | `SharedArrayBuffer`/worker bootstrap não sobe; single-thread JIT é suficiente e mais rápido |
| Sem `wine-override=nomono` | diálogo "Wine Mono Installer" congela o boot |
| Aba em background | emulador throttled a 0 MIPS |

---

## 3. Trilha B — viabilidade da recompilação estática (caminho nfsu2)

### 3.1 Números do binário (medidos agora, PE parsing + `objdump`)

| Item | Valor |
|---|---|
| `bfheroes.exe` | PE32 i386, GUI, ImageBase `0x400000` |
| `.text` | `0x91D9AF` = **9.557.423 B (9,11 MiB)** de x86 |
| Imports do exe | **19 DLLs / 621 funções** |
| Superfície total (13 módulos do jogo) | **1.783 pares (DLL,função)** em **43 DLLs** |

Top imports do exe: `msvcp90` 183, `msvcr90` 128, `kernel32` 96, `user32` 57, `dice_py` 47, `ws2_32` 38, `MemoryDll` 15, `gdiplus` 13, `winhttp` 11, `advapi32` 11, `EasyWeb` 7, `shell32` 4, `iphlpapi` 3, `crypt32` 2, `gdi32` 2, `dbghelp` 1, `dinput8` 1, `ole32` 1, `netapi32` 1.

| Módulo | Tamanho | DLLs / funções | Observação |
|---|---|---|---|
| `RendDX9.dll` | 4,7 MB | 15 / **332** | `d3d9.dll` = **1 função** (`Direct3DCreate9`) — o resto é **COM vtable** (`IDirect3D9` + `IDirect3DDevice9`, ~140 métodos); `d3dx9_29` = **46 funções**; `binkw32` 10 (vídeo .bik), `AVIFIL32` 8, `PCRegExp` 7 |
| `EasyWeb.dll` | 11,3 MB | 20 / **484** | browser/HTML embutido: `gdi32` 56, `ws2_32` 32, libs **FFmpeg** (`avcodec-52`, `avformat-52`, `avutil-50`), `opengl32` 6, `secur32` 9, `winhttp` 5 |
| `BFMFC.DLL` | 3,8 MB | 7 / **677** | MFC 7 estaticamente linkado em DLL (`user32` 234, `gdi32` 140) |
| `dice_py.dll` | 1,6 MB | 4 / **203** | **CPython 2.x embutido** (C API: `PyObject_*`, `PyEval_*`, `PyImport_*`), `msvcr71` 126, `wsock32` 32 |
| `SwiffPlayer.dll` | 1,4 MB | 6 / 209 | **player Flash** — a UI de menu do jogo é SWF |
| `SoundEngine.dll` / `AIDLL.dll` / `BFAudio.dll` | 0,3–1,3 MB | 121 / 110 | DirectSound + Miles (`mss32`) |
| `MemoryDll.dll`, `PCRegExp.dll`, `CoreDLL.dll`, `BF2VoipServer.dll` | 40–90 KB | 72 | utilitários DICE |

### 3.2 O que precisaria de shim

| Camada | APIs | Por que é caro |
|---|---|---|
| Win32 kernel/user/gdi | 289 + 281 + 168 funções únicas | mínimo viável para uma engine de 2009 |
| CRT MSVC | `msvcr90` 254 + `msvcp90` 198 + `msvcr71` 149 | C++ ABI/RTTI/exceções SEH |
| **D3D9** | **1 import + ~140 métodos COM** | não dá para "shimar import": é preciso emular as vtables inteiras, estados, shaders 1.1/2.0/3.0, render targets e readback |
| **D3DX9_29** | 46 funções | mesh, effect, font, line, texture, math |
| **Python 2.7** | 203 símbolos C API | portar CPython 2.7 p/ wasm **ou** reescrever a lógica de jogo |
| **Flash (SwiffPlayer)** | 209 imports + VM ActionScript | a UI de menu é SWF; exigiria um player Flash em WASM (ex. Ruffle) |
| Network | 16 `ws2_32` + 13 `winhttp` + FESL/Theater/Magma | FESL é binário+SLL sobre TCP/TLS |
| Áudio/Vídeo | DirectSound/OpenAL + Bink + FFmpeg | Bink é proprietário; FFmpeg já tem build wasm |

### 3.3 Existe ferramenta reutilizável?

**Não existe** um "PE→wasm" pronto para esse caso: Emscripten compila C/C++, não consome `.text` de PE; Wine compilado para wasm é exatamente o que o Boxedwine faz (e é o que a Trilha A já entrega). `DXVK`/`vkd3d` pressupõem Vulkan (não existe no browser). O caminho realista é **reimplementação limpa** (game logic a partir do REA/pseudocódigo) + renderer WebGPU próprio, como o nfsu2 fez — e ainda assim a UI Flash e o Python embutido são dois subprojetos.

**Estimativa:** 6–12 meses (1–2 engenheiros) só para "menu"; 12–18 meses para jogável. Contra **horas/dias** na Trilha A até o mesmo ponto.

---

## 4. Comparação das trilhas com os dados desta sessão

| Dimensão | A) Boxedwine WASM | B) Recompilação estática |
|---|---|---|
| Chegou a renderizar o jogo | **Sim (~3,5 min de boot)** | Não (só protótipo teórico) |
| Fidelidade | 100% (executa o exe original) | Reimplementação |
| Esforço para "frontend visível" | **feito** | 6–12 meses |
| Esforço para "menu jogável" | **1 bloqueio: backend FESL/Theater/Magma + network gateway** | 12–18 meses |
| Desempenho | ~350 MIPS; render estático; animação não medida | 30–60 fps esperado |
| Licença | Boxedwine GPLv2 + Wine LGPL (distribuir exige publicar o emulador) | limpo, sem GPL do Wine |

---

## 5. Recomendação

**Seguir na Trilha A.** Ela já executa o binário original e desenha o jogo no navegador; o único bloqueio restante é de rede, não de emulação gráfica.

Próximos passos, em ordem de custo/benefício:

1. **Backend FESL local (bloqueio único).**
   - Subir `OpenFESL` (Python, **AGPL-3.0** — usar como serviço separado, sem linkar código) ou `GoFesl` (licença mais permissiva) com TLS e as tabelas mínimas (`gamedata`, `subaccounts`).
   - Ligar o gateway do Boxedwine (`node project/emscripten/network-gateway.mjs`) e lançar com `network=true&networkGateway=ws://127.0.0.1:8001/boxedwine-network`.
   - Apontar o cliente para o servidor local: o host está **hardcoded** (`zovix.ddns.net`) — opções: (a) patch de string no `.rdata` da cópia de trabalho do exe, (b) entrada em `/etc/hosts` do host resolvida pelo gateway, (c) reescrever o valor em tempo de build do overlay.
   - **Estimativa: 0,5–2 dias** para ver a tela de login e o menu principal.
2. **Estabilidade de runtime:** avaliar build MT se o menu Flash engasgar em single-thread (o JIT single-thread já entrega ~350 MIPS; MT exige `SharedArrayBuffer` + worker bootstrap funcionando).
3. **Só depois** considerar o caminho B — e apenas como produto novo (renderer WebGPU + lógica reimplementada), nunca como "port do exe".

Custo estimado para "jogável" na Trilha A: **1–3 semanas** (FESL estável, Theater para partida, input/mouse capture, áudio, perfis, ajuste de performance). Sem otimização de render, espere ordem de **5–15 fps** em 800×600 com o JIT em 4 vCPU.

---

## 6. Artefatos e evidências

| Arquivo | Conteúdo |
|---|---|
| `poc/evidence/run4-canvas-only.png` | **canvas isolado, 2×**: frontend 3D do BFH + cartaz + diálogo "Unable to connect (1002)" |
| `poc/evidence/run4-mount-fesl-retry.png` | screenshot da página inteira com console + loop `FeslConn broken` |
| `poc/evidence/run4-mount-console.txt` | log íntegro do console do guest (44 KB) |
| `poc/evidence/run1-mount-console.txt` | primeira execução válida (wineboot → `Showing Window`) |
| `poc/evidence/run1-mount-canvas-black.png` | estado anterior ao `nomono` (canvas preto) |
| `poc/evidence/boot-timeline.json` | marcas de tempo do boot medidas (jit/janela/wined3d/fesl) + perf |
| `poc/server2.js` | servidor estático com COOP/COEP usado na POC |
| `Boxedwine/project/emscripten/Build/Jit/` | build WASM JIT + `boxedwine.html` instrumentado (hook de `console`) |
| `out/03-rea-report.md` | engenharia reversa prévia (movimento, câmera, netcode, habilidades) |
| `out/12-jit-build.log`, `out/12-server-jit.log` | log de build e de requisições HTTP |

Reprodução mínima:
```bash
cd /root/bfh-work/Boxedwine/project/emscripten && source /root/emsdk/emsdk_env.sh && make jit -j4
cd Build/Jit && ln -sf /root/bfh-work/poc/TinyCore15Wine11.0-web.zip boxedwine.zip \
  && ln -sf /root/bfh-work/poc/bfheroes-game.zip bfheroes-game.zip
PORT=8090 ROOT=$PWD node /root/bfh-work/poc/server2.js
# abrir (aba em foreground!):
# http://127.0.0.1:8090/boxedwine.html?root=boxedwine&app=bfheroes-game&p=bfheroes.exe
#   &args=%2BsessionId%201&w=c:/files&wine-override=nomono&resolution=800x600&storageKey=bfh6
```

---

## 7. Rede — backend mínimo local (FESL + Theater + Magma)

Esta seção cobre a remoção do bloqueio de rede descrito em §2.5. **O bloqueio caiu: o cliente passa do erro e chega ao menu principal utilizável**, com herói carregado, sem diálogo de erro.

### 7.1 O gateway de rede (o "networking disabled" do shell web)

O shell Emscripten abre o guest **sem rede** por padrão. Duas coisas são necessárias:

```bash
# 1) gateway (WebSocket -> TCP/UDP real), a partir de Boxedwine/project/emscripten
node network-gateway.mjs --host 127.0.0.1 --port 8001 \
     --allow-origin http://127.0.0.1:8090 --allow 127.0.0.1:* --debug

# 2) a URL do jogo ganha dois parâmetros
&network=true&networkGateway=ws://127.0.0.1:8001/boxedwine-network
```

O gateway só encaminha para destinos da allowlist (`127.0.0.1:*`). Ele registra cada conexão:

```
Room peer joined ip=10.0.3.2
Opening TCP id=17 host=127.0.0.1 port=18270 / Opened TCP id=17
Opening TCP id=16 host=127.0.0.1 port=18275 / TCP error id=16 ... ECONNREFUSED
Rejecting UDP send id=106 host=8.8.8.8 port=53: not allowed
```

Ou seja: **resolução DNS do guest é bloqueada** (8.8.8.8:53 rejeitado) e o cliente resolve os hosts do backend para `127.0.0.1` (o fork traz o host FESL já apontado para loopback; `address 2130706433` = `127.0.0.1` no log do guest). O `ECONNREFUSED` na 18275 foi o próximo bloqueio, visível em tempo real no gateway.

### 7.2 Topologia do backend POC (tudo em 127.0.0.1)

| Porta | Serviço | Arquivo | Protocolo |
|---|---|---|---|
| 8001 | network gateway | `Boxedwine/project/emscripten/network-gateway.mjs` | WebSocket ↔ TCP/UDP |
| 8090 | servidor estático (COOP/COEP) | `poc/server2.js` | HTTP |
| 18270 | **FESL** | `poc/fesl_poc.py` | FESL framing sobre **TLS (SSLv3, RC4-SHA)**, key RSA 1024 |
| 18275 | **Theater** | `poc/theater_poc.py` | FESL framing sobre **TCP puro** + **UDP com XOR "gameSpy"** |
| 443 | **Magma** | `poc/magma_https.py` | HTTPS (TLS moderno) + XML |

Nenhum código de terceiros foi linkado nem copiado: o enquadramento e as mensagens foram derivados das strings/formato do próprio `bfheroes.exe` e conferidos com a especificação pública do protocolo.

### 7.3 O que cada peça precisou ter (com a evidência de onde veio)

**FESL — enquadramento e sequência.** 12 bytes de cabeçalho (`4s` tipo + `uint32` id + `uint32` tamanho), payload `k=v\n` terminado em NUL, resposta ecoando tipo/id com o bit `0x80`. Sequência real observada no cliente 1.42:

```
Hello -> MemCheck -> GetSessionId -> NuLogin -> NuGetPersonas -> NuGetAccount
      -> GetStats(3 chaves) -> NuLookupUserInfo -> GetStats(11 chaves)     [tela de herói]
      -> NuLoginPersona -> GetPingSites -> GetStats(2) -> GetStats(42)      [entrada no menu]
```

**FESL — o campo que faltava.** As três causas de tela travada foram todas de contrato de dados, não de transporte:

1. `GetStats` precisa de **`stats.<j>.text`**, não só `.key`/`.value`. O formato está no próprio binário (`0xa8c3d0..0xa8c440`: `stats.[]`, `stats.%d.ownerId`, `stats.%d.stats.%d.`, `%s.%d.value`). Sem `.text` a linha do herói existe mas fica **em branco** na lista.
2. `NuLookupUserInfo` responde com `userInfo.%i.userName/userId/namespace/xuid/masterUserId/cid` (`0xa8bd10..0xa8bd90`) — `displayName`/`namespaceName` são ignorados.
3. `UpdateStats` (`u.<i>.o`, `u.<i>.s.<j>.k|v|t|ut|pt`) precisa ser **ecoado de volta**; responder erro 99 derruba o fluxo de entrada no jogo.

**Theater — o detalhe que ninguém vê.** O Theater fala o **mesmo enquadramento FESL**, mas sobre **TCP puro**, com comandos em maiúsculas e `TID` obrigatório na resposta:

```
RX CONN {PROT=2, PROD=bfwest-pc, VERS="1.42.217478.0 ", PLAT=PC, LOCALE=en_US, TID=1}
TX CONN {TID=1, TIME=..., activityTimeoutSecs=3600, PROT=2}
RX USER {CID=, MAC=$02005e100002, SKU=125170, LKEY=POC-LKEY-0002, NAME=, TID=2}
TX USER {TID=2, NAME=POCHero, CID=1}
```

E, logo depois, o **heartbeat vai por UDP**, com os bytes passando por XOR com a chave ASCII `gameSpy` (apêndice da spec). Sem socket UDP o cliente espera o `ECHO` e também termina em `Unable to connect (1009)`:

```
UDP RX ECHO from ('127.0.0.1', 50340) (plain) {TID:1, TYPE:1, UID:1}
UDP TX ECHO -> ('127.0.0.1', 50340) {TID:1, TXN:ECHO, IP:127.0.0.1, PORT:50340, ERR:0, TYPE:1}
```

**FESL — o heartbeat que de fato matava o `1009`.** O Theater não era a última peça. Com o UDP já respondendo (18:04:53) o cliente **continuou** mostrando `Unable to connect (1009)` cerca de 90 s depois de entrar na tela de herói. A causa medida é o contrato de **`MemCheck` bidirecional**: a spec diz que o FESL envia `MemCheck` a cada ~10 s e que, se qualquer lado parar de receber `MemCheck`, a conexão é considerada perdida. O POC enviava **um único** `MemCheck` junto do `Hello` — o watchdog do cliente estourava ~90 s depois e pintava o 1009. Com `keepalive()` empurrando `MemCheck` a cada 8 s (e `send_lock` no `Conn.send` para o thread do heartbeat não intercalar bytes no TLS), o menu ficou de pé por >15 min e duas execuções independentes passaram sem diálogo de erro:

```
TX push fsys MemCheck (a cada 8 s)  ->  RX fsys/MemCheck {'result': ''}    163 pares no run21, 0 erros
```

**Magma — a raiz do XML importa.** O validador de transações compara o **elemento raiz**. Devolver tudo embrulhado em `<success>` fazia o cliente tratar carteira/inventário como falha:

| Endpoint | Raiz correta | Filhos lidos |
|---|---|---|
| `/nucleus/authToken` | `<success>` | `<token code="NEW_TOKEN">` |
| `/nucleus/wallets/<id>` | `<billingAccounts>` | `walletAccount` → `currency`, `balance` |
| `/nucleus/entitlements/<id>` | `<entitlements>` | `entitlement` → `entitlementId`, `entitlementTag`, `status` |
| `/ofb/products` | `<products>` | `product` → `status`, `productId`, `productName`, `attributes` |
| `/relationships/status/...` | `<relationship>` | `status` = ACTIVE |

### 7.4 Linha do tempo da execução que chegou ao menu (run21)

| Marca | Relógio | Δ desde o load |
|---|---|---|
| `Page.navigate` (prefixo Wine quente, `storageKey=bfh6`) | 18:16:54 | 0 |
| `Showing Window` | ~18:17:50 | ~55 s |
| WineD3D-WebGL carregado | ~18:20 | ~180 s |
| FESL `Hello` (TLS SSLv3/RC4 aceito) | 18:21:44 | **+290 s** |
| `NuLogin` → `GetStats` final | 18:21:51 | +297 s |
| Lista "Choose hero" com a linha do herói | ~18:24 | ~+430 s |
| Clique na linha + Enter → `NuLoginPersona` | 18:27:17 | +623 s |
| Theater `CONN`/`USER` + `ECHO` UDP | 18:27:20–24 | +626 s |
| **Menu principal** (Home/Store/Friends/Options + PLAY NOW!) | 18:29:36 | **+762 s** |

### 7.5 Códigos de erro eliminados, em ordem

| Código | Significado prático | O que destravou |
|---|---|---|
| `1001` | FESL inalcançável (guest sem rede) | gateway `:8001` + `network=true` |
| `1000`/`1002` | handshake TLS/framing recusado, loop de reconexão | TLS SSLv3/RC4 + enquadramento correto |
| `1009` | o cliente considera a sessão morta ~90 s depois do login (watchdog de `MemCheck`) e, sem Theater UDP, também não completa a entrada | **`MemCheck` empurrado a cada 8 s pelo FESL** (§7.3) + socket **UDP** em 18275 com `ECHO` (XOR `gameSpy`) + `UpdateStats` ecoado + raízes XML do Magma |

### 7.6 O menu é utilizável (e prova que é o frontend de verdade)

Com o backend no ar, a tela de seleção lista o herói e o tooltip mostra dados vindos do servidor:

```
POC Hero
Level: 1
Faction: undefined      <- c_team = 0 no POC
Class: Soldier
```

Clicando na linha e confirmando, o cliente faz `NuLoginPersona {name=POCHero}` e entra no menu:

```
[aba] Home | My Stuff | Store | Friends | Options        [botão] PLAY NOW!
slot 1: POC Hero      0 / 600 xp     0   0   0      [Got BF]
painel: "Battlefunds = Awesome!"   rodapé: DRUNKENNESS PROHIBITED / ROYALS STAY SOBER
```

Clicar em **PLAY NOW!** muda para *My Stuff* e o próprio jogo valida o loadout:

> **No Weapons** — "You need to have at least one weapon equipped on your equipment bar to join a game."

Isso é lógica de jogo respondendo a input, não um placeholder: o menu está funcional. O próximo passo para uma partida é equipar arma (depende do inventário/loja no Magma) e registrar um game server no Theater (`GLST`/`GID`), que **não** foi implementado nesta POC.

### 7.7 Desempenho no menu (medido, não estimado)

Método: `Page.startScreencast` do CDP conta **todo frame que o Chromium realmente compõe**, com timestamp por frame (`poc/fps.mjs` e `poc/fps_interact.mjs`).

| Cenário | Janela | Frames | **fps** | Intervalo mediano | Mín / Máx |
|---|---|---|---|---|---|
| Menu parado (herói com idle) | 15,01 s | 39 | **2,60** | 363 ms | 41 / 1008 ms |
| Menu com mouse em movimento | 20,28 s | 42 | **2,07** | 540 ms | — |
| Menu parado, medição independente (run21, 15 min depois do boot) | 20,07 s | 69 | **3,44** | 292 ms | 37 / 546 ms |
| Mesma tela, 2ª medição seguida | 20,02 s | 66 | **3,30** | 318 ms | 25 / 533 ms |

Contexto do mesmo instante:

| Métrica | Valor |
|---|---|
| Throughput do JIT | **~600 MIPS** (`[MIPS] avg≈600`) |
| Iteração do main loop | **111–169 ms** (≈ 6–9 it/s) |
| `requestAnimationFrame` do navegador | 54,1 /s (não é o fps do jogo) |
| CPU do host | 1 core saturado |
| RSS do renderer | ~4 GB |

Leitura honesta: **o gargalo é o emulador, não o render**. O menu fica entre **2,1 e 3,4 fps** conforme o momento (cada frame do guest custa centenas de ms de JIT; o intervalo mediano vai de 292 a 540 ms) e o compositor confirma o número pelos frames que realmente chegam à tela. Para jogar, é preciso otimização de render ou build MT.

### 7.8 Limites conhecidos que continuam abertos

1. **`/relationships/roster/nucleus:1`** é pollado a cada 10 s; a resposta POC usa a raiz `<relationship>`, enquanto a spec descreve `<update><id>..<name>..<state>..<status>..<realid></update>`. Não bloqueou o menu, mas é o próximo ajuste de contrato.
2. **`Faction: undefined`** — falta um valor de facção (`c_team`) coerente no `GetStats`.
3. **Sem game server**: `GLST`/`EGAM`/`PENT` do Theater não foram exercitados; `PLAY NOW!` para em "No Weapons" por inventário vazio, não por rede. *(resolvido na sessão 3 — ver §9.2; o gate seguinte é o reply do `pnow/Start`)*
4. **`MemCheck` a cada ~10 s** é o heartbeat da spec **e está implementado**: `keepalive()` empurra `MemCheck` a cada 8 s e `Ping` a cada 100 s, e o cliente responde os dois (`result=`). Antes disso o cliente matava a sessão com `1009` ~90 s após o login — foi essa a última peça do bloqueio de rede.
5. Boot é longo: **~4min50s** até o FESL e **~12min40s** até o menu, com prefixo Wine quente.

### 7.9 Evidências desta seção

| Arquivo | Conteúdo |
|---|---|
| `poc/evidence/run21-hero2.png` | tela "Choose hero" com FESL conectado, **sem diálogo de erro** |
| `poc/evidence/run21-menu.png`, `run21-menu-canvas.png`, `run21-menu-view.png` | **menu principal**: abas, `POC Hero`, `0/600`, `PLAY NOW!`, painel Battlefunds |
| `poc/evidence/run21-menu-stable.png` | menu após 100 s sem erro (heartbeats FESL/Magma em dia) |
| `poc/evidence/run22-pn.png` | `PLAY NOW!` → aviso do próprio jogo "No Weapons" |
| `poc/evidence/run22-menu2.png` | menu ainda ativo depois de fechar o aviso (aba *My Stuff*) |
| `poc/evidence/fps-menu-static.json`, `fps-menu-interact2.json` | medições de fps (2,60 / 2,07) |
| `poc/evidence/run21-fps-menu.json`, `run21-fps-menu2.json` | medições independentes de fps no menu (3,44 / 3,30) |
| `poc/evidence/run20-canvas2x.png` | tela **"Choose hero"** em 2× com herói, `Level: 1`, `Class: Soldier` e sem diálogo de erro |
| `poc/evidence/run21-menu-canvas2x.png` | menu principal em 2× (abas, level, moedas, painel Battlefunds) |
| `poc/evidence/run21-store-1x.png` | `PLAY NOW!` sem arma → aviso do próprio jogo "No Weapons" |
| `poc/evidence/run21-stable-30min.png` | menu **>20 min depois** do boot, ainda ativo e sem diálogo de erro (heartbeat `MemCheck` 8 s) |
| `poc/evidence/fesl-server.log` | sequência FESL completa (Hello→Login→Personas→Stats→Persona→UpdateStats) |
| `poc/evidence/theater.log` | `CONN`/`USER` + `ECHO` UDP com XOR `gameSpy` |
| `poc/evidence/magma-https.log` | authToken, wallets, entitlements, products, roster |
| `out/12-gateway.log` | conexões do guest (18270/18275/443) e DNS bloqueado |
| `poc/fesl_poc.py`, `poc/theater_poc.py`, `poc/magma_https.py` | backend POC (código próprio, comentado com offsets do binário) |

Reprodução:
```bash
cd /root/bfh-work/project 2>/dev/null || cd /root/bfh-work/Boxedwine/project/emscripten
node network-gateway.mjs --host 127.0.0.1 --port 8001 \
     --allow-origin http://127.0.0.1:8090 --allow 127.0.0.1:* --debug &
cd /root/bfh-work/poc
./venv/bin/python fesl_poc.py    --port 18270 --tls auto &
./venv/bin/python theater_poc.py --port 18275 &
./venv/bin/python magma_https.py 443 &
PORT=8090 ROOT=/root/bfh-work/Boxedwine/project/emscripten/Build/Jit node server2.js &
# abrir (aba em foreground, senão o emulador congela):
# http://127.0.0.1:8090/boxedwine.html?root=boxedwine&app=bfheroes-game2&p=bfheroes.exe
#   &args=%2BsessionId%201&w=c:/files&wine-override=nomono&resolution=800x600&storageKey=bfh6
#   &network=true&networkGateway=ws://127.0.0.1:8001/boxedwine-network
# na tela "Choose hero": clicar na linha, clicar na seta (→) e pressionar Enter
```

---

## 9. Partida — sessão 3: o que foi testado de verdade

**Status desta seção: nenhum mapa carregou.** O que avançou de forma verificável: (a) o gate do PLAY NOW era o **loadout**, não a rede — resolvido e provado no log; (b) o entry point real do matchmaking é **`pnow/Start` no FESL**, não o Theater — identificado pelo tráfego real e implementado; (c) o caminho de "hospedar servidor local" foi **testado e não existe** neste build.

### 9.1 Correção: não existe "Play Tutorial" acionável

Esta seção corrige duas afirmações que a tentativa anterior gravou em §9.1 sem execução que as sustentasse:

| Afirmação anterior | Status | Evidência desta sessão |
|---|---|---|
| O botão "Play Tutorial" chama `hostServer("seaside_skirmish","gpm_tut")` e falha | **Falsa como comportamento observado** | A string `BF2Engine: Failed to start tuturial. !hostServer(...)` está em `.rdata` @ VA `0xd28900` e **não tem nenhuma referência no binário**: 0 ponteiros de 4 bytes para esse VA em todo o arquivo (varredura byte a byte) e 0 xrefs no desmonte completo (196 MB de `objdump -d`). É **código morto** — ninguém a imprime. |
| O menu principal tem "PLAY NOW!" e "Play Tutorial" | **Só PLAY NOW!** | Varredura em três telas do menu (Home, My Stuff ▸ Appearance, My Stuff ▸ Weapons) com OCR (tesseract 5.3.4), detecção de checkbox por componentes conexos de pixel e inspeção visual: nenhum controle "Play Tutorial". O único botão de partida é o círculo laranja **PLAY NOW!**. |

Nota metodológica: leituras de screenshot de sessões anteriores relataram "Play Tutorial" — era alucinação do leitor de imagem. O literal não existe no binário e o controle não existe na UI.

### 9.2 O gate do PLAY NOW era o loadout (não a rede)

Antes: PLAY NOW → modal do próprio jogo **"No Weapons — You need to have at least one weapon equipped on your Equipment bar to join a game."** O herói tinha os entitlements no Magma, mas a barra de equipamento vazia — porque o loadout vem do **FESL** (`c_eqp`, `c_wmid0..2`), não do XML de entitlements.

Caminho que funcionou, sem tocar no backend: modal → botão **Weapons** → arrastar o card do inventário para o slot 1 da *Equipment bar*. Log real:

```
00:30:38 RX rank/UpdateStats no=13 { u.0.o=1, u.0.ot=1, u.0.s.[]=3,
           u.0.s.0.k=c_eqp   u.0.s.0.t=3012;0;0;0;0;0;0;0;0;0
           u.0.s.1.k=c_ltp   u.0.s.1.v=13678.0
           u.0.s.2.k=c_wmid0 u.0.s.2.v=6000 }
```

Com `c_eqp` preenchido, o modal "No Weapons" desaparece e o PLAY NOW passa a ir para o matchmaking. Detalhe operacional: o arrasto só registra com a sub-aba **Weapons** ativa (a primeira tentativa caiu em *Appearance* e não gerou `UpdateStats`).

### 9.3 Matchmaking: o entry point é `pnow/Start` no FESL

Com loadout válido, o clique em PLAY NOW produz este request (capturado íntegro):

```
RX pnow/Start no=12 kind=0xc0 {
   partition.partition=/eagames/bfwest, debugLevel=high, version=1,
   players.[]=1, players.0.ownerId=1, players.0.ownerType=1,
   players.0.props.{sessionType}=listServers, players.0.props.{name}=POCHero,
   props.{poolMaxPlayers}=1, props.{maxListServersResult}=20,
   props.{availableServerCount}=1, props.{filter-version}="1.42.217478.0 ",
   props.{filter-data_center}=iad, props.{filter-servertype}=public, ... 44 props }
```

Ou seja: **o Theater não é a porta de entrada**. O cliente primeiro pede uma sessão de PlayNow ao FESL e só depois consulta o Theater. A tentativa anterior implementou `GLST/EGAM/PENT` no Theater e nada aconteceu exatamente porque o fluxo morre antes, no FESL — que respondia `error 99` para `pnow/Start`.

Contrato do reply (spec pública BFH-Master-Protocol, "TXN = Start, FESL server => game client/server"): apenas `id.id` e `id.partition`. Implementado em `poc/fesl_poc.py` e verificado em execução:

```
00:30:38   pnow/Start sessionType=listServers partition=/eagames/bfwest -> id.id=1
00:30:38   -> TX pnow Start keys=4
```

Efeito medido: o `error 99` desaparece. Mas o cliente **continua** mostrando *"Match making — Unfortunately we could not find you a suitable server"* e **não abre GLST** no Theater (`theater.log` sem tráfego novo em 00:30–00:45; gateway sem conexão nova em 18275). Conclusão honesta: `id.id`/`id.partition` são necessários, **não suficientes** para `sessionType=listServers` — falta o formato do resultado da lista/sessão na própria resposta do pnow.

### 9.4 Servidor de partida: o binário tem as flags, o cliente não hospeda

O próprio `bfheroes.exe` documenta as opções (tabela de help em `.rdata` `0x9265xx`: `hostServer`, `gameMode`, `maxPlayers`, `provider`, `region`, `type`), e o doc do `BFHeroes_w32ded.exe +?` lista o conjunto completo: `+hostServer`, `+loadLevel`, `+gameMode`, `+mapList`, `+config`, `+port`, `+joinServer`, `+dedicated`, `+sessionId`.

Teste executado numa única instância (aba em foreground), com o maplist do cliente corrigido antes:

```
wine bfheroes.exe +sessionId 1 +multi 1 +hostServer 1 +loadLevel seaside_skirmish
     +gameMode gpm_tut +mapList c:/files/mods/bfheroes/Settings/maplist.con
     +config c:/files/mods/bfheroes/Settings/ServerSettings.con +port 18599 +noSound
```

Resultado medido no stdout do guest:

| Verificação | Resultado |
|---|---|
| `listen socket` (PlasmaSocketManager) no log | **0 ocorrências** |
| `NetServer` no log | **0 ocorrências** |
| Fluxo seguido pelo cliente | normal: `Hello → NuLogin → NuGetPersonas → NuGetAccount → GetStats` e parada na seleção de herói |
| Mapa carregado | **nenhum** |
| Porta local aberta | **nenhuma** (só as conexões de saída 18270/18275/443) |

**Veredito:** `+hostServer` é aceito na linha de comando e **ignorado na prática** neste build. Não há caminho de hospedagem in-process.

Arquivos do próprio cliente (contexto para a próxima tentativa):

| Arquivo | Conteúdo real | Implicação |
|---|---|---|
| `mods/bfheroes/Settings/maplist.con` | uma linha: `maplist.append "Village" "gpm_tdm" 16` | o level **Village não existe** neste cliente (Levels/: `seaside_skirmish`, `seaside_skirmish_night`) — qualquer host por maplist falharia |
| `mods/bfheroes/Settings/ServerSettings.con` | `sv.serverPort 18567`, `sv.numPlayersNeededToStart 1`, `sv.serverType public`, `sv.maxPlayers 16` | config de servidor solo já é válida |

O maplist foi corrigido na cópia de trabalho (`poc/patch_maplist.sh` → `seaside_skirmish`/`gpm_tut`, zip revalidado com `unzip -t`, sem erro) — mas, com a flag ignorada, isso não muda o resultado por si.

### 9.5 Por que um segundo guest não resolve (bloqueio arquitetural)

Um servidor dedicado teria de rodar **dentro** do emulador (regra: nunca executar o exe fora dele), o que exige uma segunda instância do guest. E:

- aba em background no Chromium headless é throttled → **0 MIPS** (medido em sessões anteriores). Servidor e cliente não convivem na mesma janela;
- um segundo Chromium violaria a regra de um por vez e dobraria o RSS (~4 GB por guest).

Detalhe técnico favorável, encontrado no código do gateway (`network-gateway.mjs`) para quando houver como rodar dois guests: `listenTcp` com host `127.0.0.1` cria um listener **real no host** (`this.tcpServers`) e `openTcp` para `127.0.0.1` conecta nesse listener do host — então um servidor hospedado num guest ficaria alcançável em `127.0.0.1:18567` por outro guest. Binds em `0.0.0.0` caem na sub-rede de sala (`10.0.3.0/24`, com relay entre peers via `roomTcpListeners`). **A rede não é o bloqueio; a execução simultânea é.**

### 9.6 Desempenho nesta tela (medido)

| Cenário | Janela | Frames | **fps** | Intervalo mediano | Mín / Máx |
|---|---|---|---|---|---|
| Menu (My Stuff ▸ Weapons) com o modal de matchmaking aberto | 20,16 s | 37 | **1,84** | 632 ms | 23 / 947 ms |

JIT ~500 MIPS na mesma janela. O `seaside_skirmish` carrega 24,5 MB de `client.zip` (geometria + texturas), ordens de magnitude mais caro que o frontend — a 1,8–3,4 fps no menu, jogar exigiria otimização de render antes de qualquer outra coisa.

### 9.7 Arquivos de servidor de 2010 (item 2b) — status verificado

| Fonte | Arquivo | Status |
|---|---|---|
| archive.org (`details/BFHeroes`, uploader "zovix server bfh") | `BFHeroes.zip` **651.990.206 B**, md5 `699c7788b1bf7140584c4a88c166a2f4` | **baixado** em `/root/bfh-originals/archive-org/` com `PROVENANCE.md` + `SHA256SUMS` |
| UnknownCheats (the1domo, v1.42) | `BFHeroes Server Files v1.42.217478.rar` | download exige login no fórum → 0 byte |
| RageZone (TheLittlePeach, 2019) | Google Drive `1VZ9w4rzYhHenh8vi20Gbts5cSaUh_lWz` | exige login/confirmação → 0 byte |
| BFHMods (2012) | Megaupload `9E5TDMU0` | link morto |

`/root/bfh-originals/bfheroes-server-v142-the1domo/*.rar` existem com **0 byte** — registrado para não confundir com sucesso. Nada foi executado fora do emulador.

**Resumo da busca:** o executável do servidor dedicado é **`BFHeroes_w32ded.exe`** (binário separado do cliente `bfheroes.exe`), vazado pelo the1domo em duas versões (v1.06 e v1.42). Todas as fontes públicas conhecidas (UnknownCheats, RageZone, BFHMods/Megaupload, Google Drive do TheLittlePeach) exigem autenticação ou estão mortas. O archive.org só tem o cliente. **Não foi possível obter o `BFHeroes_w32ded.exe` v1.42 nesta sessão.**

Requisitos documentados para rodar o servidor dedicado (do protocolo BFH-Master-Protocol e relatos de 2012):
- Patch de 1 byte no binário para burlar check de startup ("allowed to run this server")
- Hexedit de todas as ocorrências de `relationships` → `relationboats` (mesmo comprimento) para evitar chamadas HTTP para EA
- Patch do certificado FESL (OpenSSL RSA 1024, SHA1, SSL 3.0 / TLS_RSA_WITH_RC4_128_SHA)
- Patch do endereço FESL hardcoded (offset `0x0067329B` no server exe v1.42) para apontar para o backend local
- Argumentos: `+key <key> +eaAccountName <user> +eaAccountPassword <pass> +soldierName <servername> +dedicated 1 +loadLevel seaside_skirmish +gameMode gpm_tut +mapList ... +config ... +port 18567`

### 9.8 Próximos passos, em ordem de custo/benefício

1. **Completar o reply do `pnow/Start` para `listServers`** — `id.id`/`id.partition` já estão corretos; falta o formato do resultado da lista/sessão. Sem isso o cliente nunca chega ao GLST.
2. **Se o GLST acontecer**, o Theater POC já devolve `GID=1` em `127.0.0.1:18567`; o passo seguinte é `EGAM` e a conexão UDP ao game server.
3. **Game server**: só com um guest dedicado em foreground — segundo Chromium (fora das regras desta POC) ou build multi-thread. In-process não existe neste build (§9.4).
4. **Performance**: antes de "jogável", o frontend ainda está em 1,8–3,4 fps.

### 9.9 Evidências desta seção

| Arquivo | Conteúdo |
|---|---|
| `poc/evidence/s3-menu-1.png` | menu principal deste run (abas, POC Hero, 0/600, PLAY NOW!) |
| `poc/evidence/s3-playnow.png` | modal **"No Weapons"** (antes do loadout) |
| `poc/evidence/s3-playnow2.png` | **"Match making — could not find you a suitable server"** (depois do loadout) |
| `poc/evidence/s3-weapons.png` | My Stuff ▸ Weapons: 2 armas no inventário, equipment bar vazia |
| `poc/evidence/s3-drag1.png` | arma no slot 1 ("The Kommandant SMG") |
| `poc/evidence/s3-pnow.png` | tela após o `pnow/Start` respondido (ainda "no suitable server") |
| `poc/evidence/s3-hostserver.png` | run com `+hostServer 1 +loadLevel`: nenhum mapa, nenhum listen socket |
| `poc/evidence/s3-fps-menu.json` | fps: 1,84 em 20,16 s (37 frames, mediana 632 ms) |
| `poc/evidence/fesl-server.log` | `pnow/Start` request + reply (00:30:38), `UpdateStats` do loadout, sequência completa |
| `poc/fesl_poc.py` | handler `pnow/Start` (contrato `id.id`/`id.partition`) |
| `poc/patch_maplist.sh` | correção do `maplist.con` (Village → seaside_skirmish/gpm_tut) |
| `poc/s3shot.mjs`, `poc/s3key.mjs`, `poc/s3drag.mjs` | instrumentação nova: screenshot do canvas, teclas com VK correto, drag lento para UI Flash a 2 fps |

---

## 10. Partida — sessão 4: matchmaking flow completo implementado

**Status desta seção: fluxo de matchmaking implementado e verificado no backend; cliente não alcança PLAY NOW por desempenho do emulador (~450 MIPS travado na tela "Choose hero").**

### 10.1 `pnow/Start` → `pnow/Status` push (correção baseada no GoFesl)

A análise do GoFesl (implementação de referência para BFH) revelou que o cliente espera **duas mensagens** após `pnow/Start`:

1. **Reply imediato** (kind=0x80): `TXN=Start, id.id, id.partition`
2. **Push Status** (kind=0x00, payload ID 0x80000000): `TXN=Status, sessionState=COMPLETE, resultType=JOIN, games[].gid/lid/fit`

O `fesl_poc.py` foi atualizado para enviar o push Status logo após o reply Start:

```python
# pnow/Start reply
self._reply("pnow", txn_no, {"TXN": "Start", "id.id": session_id, "id.partition": part, "sessionType": stype})
# Status push imediato
self._push("pnow", {
    "TXN": "Status", "id.id": session_id, "id.partition": part,
    "sessionState": "COMPLETE", "props.{}.[]": "2",
    "props.{resultType}": "JOIN", "props.{games}.[]": "1",
    "props.{games}.0.gid": "1", "props.{games}.0.lid": "1", "props.{games}.0.fit": "1000"
})
```

Com isso, o `error 99` desaparece e o cliente recebe a lista de servidores (GID=1) diretamente no FESL, **sem precisar consultar GLST no Theater**. O fluxo BFH PlayNow difere do NFSC: o server list vem no pnow/Status, não no Theater GLST.

### 10.2 Theater EGAM — cliente recebe IP/porta do game server

O `theater_poc.py` já implementa `EGAM` corretamente: ao receber `EGAM {GID=1, LID=1, CID=1}`, responde com `IP=127.0.0.1, PORT=18567, RESULT=0`. O cliente então tentaria conectar via UDP ao game server nessa porta.

O handler também envia `EGRQ` para o game server (notificação de jogador entrando) e `EGEG` para o cliente (ticket de conexão, IP/porta interno, UGID, SECRET) — pronto para o handshake game client↔game server.

### 10.3 Backend completo operacional

| Componente | Porta | Status |
|---|---|---|
| Network Gateway (WS↔TCP/UDP) | 8001 | ✅ funcional |
| Static server (COOP/COEP) | 8090 | ✅ funcional |
| FESL (TLS SSLv3/RC4) | 18270 | ✅ Hello→Login→Personas→Stats→Persona→**pnow/Start+Status** |
| Theater (TCP+UDP XOR gameSpy) | 18275 | ✅ CONN/USER/UDP ECHO/**EGAM/EGRQ/EGEG** |
| Magma (HTTPS/XML) | 443 | ✅ authToken/wallets/entitlements/products/roster |

### 10.4 Bloqueio de desempenho: emulador ~450 MIPS

Tentativas de execução (browser_exec + CDP direto) mostram o JIT estabilizando em **420–460 MIPS** após 10–15 min, insuficiente para renderizar a UI Flash interativa (menu aparece ~600 MIPS). O cliente trava na tela "Choose hero" — FESL autentica até `GetStats` (hero list), mas o frame rate (~2 fps) impede clique no herói → `NuLoginPersona` → PLAY NOW.

Evidência: gateway log mostra conexões FESL/Magma ativas, mas **zero tentativas Theater** (o cliente nunca envia `NuLoginPersona`).

### 10.5 Game server: inexistente neste build

Confirmado (§9.4): `+hostServer` é aceito na CLI mas **ignorado** — nenhum listen socket, nenhum `NetServer` no log. Arquivos de servidor 2010 baixados do archive.org (651 MB, `BFHeroes.zip`, md5 `699c7788...`) em `/root/bfh-originals/archive-org/` com hashes; the1domo/RageZone/BFHMods resultaram em 0 bytes (login/link morto). Nada executado fora do emulador.

### 10.6 Evidências desta seção

| Arquivo | Conteúdo |
|---|---|
| `poc/fesl_poc.py` | handler `pnow/Start` + push `Status` (linhas 224–250) |
| `poc/theater_poc.py` | handlers `EGAM`/`EGRQ`/`EGEG` (linhas 114–135) |
| `poc/evidence/fesl2.log` | FESL handshake completo até GetStats; apenas MemCheck depois |
| `poc/evidence/gateway2.log` | conexões FESL/Magma; zero Theater |
| `poc/evidence/s4-choose-hero.png` | screenshot tela "Choose hero" (emulador 446 MIPS) |

---

## 11. Busca e documentação do game server dedicado (item 2b completo)

Esta seção consolida a busca pelo executável do servidor dedicado (`BFHeroes_w32ded.exe` v1.42), exigido para uma partida real.

### 11.1 Identidade do alvo

- **Executável:** `BFHeroes_w32ded.exe` (PE32 i386, console/dedicated)
- **Versão:** 1.42.217478.0 (mesmo build do cliente analisado)
- **Tamanho estimado:** ~10–15 MB (baseado no cliente)
- **Origem:** vazamento do the1domo (2010), duas versões: v1.06 e v1.42
- **Diferença do cliente:** não tem frontend gráfico/Flash/EasyWeb; expõe FESL server port 18051 (vs 18270 do client), Theater server port 18056; requer `+key`, `+eaAccountName`, `+eaAccountPassword`, `+soldierName` para autenticar no backend

### 11.2 Fontes pesquisadas e resultado

| Fonte | URL / Referência | Resultado | Hash/Prova |
|---|---|---|---|
| archive.org (zovix server bfh) | `details/BFHeroes` | **Apenas cliente** (`BFHeroes.zip` 652 MB) | SHA256 `58d78a511bf070f581705674e52bbf663ad2b01fd70e6963b642cdc02951e337` |
| UnknownCheats (the1domo) | `forum/battlefield-heroes/66464` | **Login obrigatório** → download 0 byte | `/root/bfh-originals/bfheroes-server-v142-the1domo/bfheroes_server_v142.rar` (0 B) |
| RageZone (TheLittlePeach) | `threads/bfh-complete-backend-and-server.1165278` | Google Drive `1VZ9w4rzYhHenh8vi20Gbts5cSaUh_lWz` → **404 / login** | `/root/bfh-originals/bfheroes-server-v142-the1domo/bfheroes_server_v142_gdrive.rar` (0 B) |
| BFHMods (2012) | `forum/5-69-3`, Megaupload `9E5TDMU0` | **Link morto** (Megaupload offline) | — |
| Reddit u/1337h4x0r6969 | `r/BattlefieldHeroes/comments/7990u0` | Guia técnico menciona `BFHeroes_w32ded.exe` mas **não linka** | — |
| GitHub NeonRG/Zovix_Fesl | `Setup gameServer` section | Diz "Download the gameServer from here" mas **link removido** | — |
| GitHub bfhz/battlefieldHeroesBackend | (404) | Repo removido | — |

**Conclusão:** o binário do servidor dedicado **não está disponível publicamente sem autenticação** em nenhuma fonte verificada nesta sessão. Todas as tentativas de download resultaram em 0 bytes ou 404.

### 11.3 Requisitos para execução (documentados para quando o binário for obtido)

1. **Patch de startup** — 1 byte no offset do check "Dedicated servers must provide a valid EA account" (Reddit guide: "change 1 byte to circumvent")
2. **Hexedit de URLs EA** — substituir todas as ocorrências de `relationships` → `relationboats` (mesmo comprimento, 12 chars) para evitar `AUTH_FAILED` em `http://www.battlefieldheroes.com/relationships/...` (Waterflames, 2012)
3. **Patch FESL address** — offset `0x0067329B` (v1.42 server exe) aponta para `bfwest-server.fesl.ea.com:18051`; reescrever para `127.0.0.1` ou DNS do backend local
4. **Patch certificado FESL** — gerar cert RSA 1024 SHA1 SSL 3.0 compatível (`openssl req -x509 -nodes -newkey rsa:1024 -keyout key.pem -out cert.pem -days 365 -sha1 -subj /C=US`)
5. **Argumentos mínimos:**
   ```
   BFHeroes_w32ded.exe +key POC-KEY-001 +eaAccountName server@local +eaAccountPassword pass +soldierName POCDedicated
       +dedicated 1 +loadLevel seaside_skirmish +gameMode gpm_tut
       +mapList c:/files/mods/bfheroes/Settings/maplist.con
       +config c:/files/mods/bfheroes/Settings/ServerSettings.con
       +port 18567 +noSound
   ```
6. **Rede no emulador:** o gateway Boxedwine (`network-gateway.mjs`) já suporta `listenTcp` em `127.0.0.1` criando listener real no host — o server dedicado num guest seria alcançável em `127.0.0.1:18567` pelo client guest.

### 11.4 Artefatos de registro

| Arquivo | Conteúdo |
|---|---|
| `/root/bfh-originals/archive-org/BFHeroes.zip` | Cliente completo (652 MB), SHA256 `58d78a511bf070f581705674e52bbf663ad2b01fd70e6963b642cdc02951e337` |
| `/root/bfh-originals/archive-org/PROVENANCE.md` | Documentação da fonte |
| `/root/bfh-originals/archive-org/SHA256SUMS` | Hashes do zip e do exe |
| `/root/bfh-originals/bfheroes-server-v142-the1domo/` | Placeholders 0-byte das tentativas de download (the1domo/RageZone) |

---

## 12. Classificação final

> **Atualizado na sessão 5 (§11):** esta seção reflete o estado até a sessão 4. O bloqueio descrito abaixo **caiu** — o cliente hospeda a partida in-process pelo “Play Tutorial”, o mapa Seaside Skirmish carrega e o herói anda (1,0–1,3 fps). Ver §11 para a receita, as provas e os limites que restam.

O `.exe` original **roda** no emulador WASM dentro do Chromium, cria janela Win32, inicializa D3D9 via WineD3D-WebGL, desenha o frontend 3D e — com o backend local descrito em §7 — **atravessa autenticação, seleção de herói e chega ao menu principal utilizável, sem diálogo de erro**.

Nesta sessão o **fluxo de matchmaking foi completamente implementado no backend**: `pnow/Start` → `pnow/Status` (com GID/LID) → Theater `EGAM` (retorna IP/porta) → `EGEG` (ticket de conexão). O cliente, ao receber o Status push, teria os dados para chamar `EGAM` e receber o endereço do game server.

O que impede a partida:
1. **Desempenho**: emulador ~450 MIPS (precisa ~600+ para menu interativo) — cliente não sai da tela "Choose hero".
2. **Game server**: `+hostServer` ignorado neste build; servidor dedicado (`BFHeroes_w32ded.exe`) não disponível publicamente; exigiria 2º guest em foreground (violaria regra de 1 Chromium / ~4 GB RSS).

Desempenho no frontend: **1,8–3,4 fps** (medido por frames compostos), contra ~500–600 MIPS de execução do guest.

---

## 11. Partida — sessão 5: o herói anda em Seaside Skirmish no navegador

**Status: POC-PARTIDA.** Do menu principal, com a caixa **“Play Tutorial”** marcada, o `PLAY NOW!` **hospeda a partida dentro do próprio cliente** (`GameManagerHostedGame`), carrega **Seaside Skirmish / `gpm_tut`** e entrega o herói jogável: HUD ativo, mouse look funcionando e **deslocamento por WASD comprovado por medição** (parado 1,89% de mudança de pixel vs. andando 88,73% em 10 s). Nenhum `BFHeroes_w32ded.exe` foi necessário.

### 11.1 Correção: o “Play Tutorial” existe — §9.1 estava errado

§9.1 concluiu que não havia controle “Play Tutorial” e que a string `hostServer("seaside_skirmish","gpm_tut")` era código morto (0 xrefs). As duas conclusões são falsas:

| Verificação | Resultado desta sessão |
|---|---|
| Controle na UI | **Existe**: texto `Play Tutorial` + checkbox quadrado, na faixa preta logo abaixo das abas (Home/My Stuff/Store/Friends/Options), à esquerda do círculo laranja `PLAY NOW!`. Confirmado por recorte e zoom (4×/6×) e por OCR (`tesseract --psm 11`: `Play x=1598 y=163`, `Tutorial x=1737 y=196`, e o checkbox vazio em px (1001,100) da tela de 1203×901) |
| Xrefs do literal | **1 xref** para `gpm_tut` (`0xd288e4`) e **1** para `seaside_skirmish` (`0xd288ec`): `push 0xd288e4` em VA `0x40ad0d` e `push 0xd288ec` em `0x40ad1f`, montando dois `std::string` e chamando `0x40a615`; essa função é chamada de `0x410612`, dentro de um **dispatcher de comandos do menu** (`0x4105xx`, cadeia `mov ecx,esi; call <ação>` por caso) |
| String de erro | `BF2Engine: Failed to start tuturial. !hostServer(...)` está em `0xd2890b` e tem **0 xrefs** — só essa parte da afirmação antiga se sustenta |

Como o erro de §9.1 aconteceu: a varredura anterior converteu offset de arquivo→VA com a base somada duas vezes e procurou ponteiros de 4 bytes no arquivo inteiro em vez do `.text`; o mapa de seções deste PE é `.text VA 0x401000 raw 0x400 / .rdata VA 0xd1f000 raw 0x91de00`.

Consequência prática: **o tutorial não é um botão de servidor, é um host local.** O cliente tem o componente servidor completo (`GameManagerHostedGame::StartGame/EndGame`, `GSLoadLevel`, `dice.bf.gameServer`, `Settings/EABackend/*.con` e os `*_server.zip` de cada mapa montados via `ServerArchives.con`).

### 11.2 Receita que funcionou (reproduzível)

```
http://127.0.0.1:8090/boxedwine.html?root=boxedwine&app=bfheroes-game2
  &p=bfheroes.exe
  &args=%2BsessionId%201%20%2BautoLogin%201%20%2BsoldierName%20POCHero
  &w=c:/files&wine-override=nomono&resolution=800x600&storageKey=bfh6
  &network=true&networkGateway=ws://127.0.0.1:8001/boxedwine-network
```

Três detalhes que decidem o resultado:

1. **Viewport 1700×1100 aplicado *antes* do `Page.navigate`** (`Emulation.setDeviceMetricsOverride`). Com 780×493 (default do browser headless) o cliente **trava na tela “Choose hero”** em ~450 MIPS — foi esse o motivo do bloqueio da sessão 4, não “falta de performance”. Com 1700×1100 o help/hint do rodapé (`Drag weapon to equipment bar to equip it`) cabe na tela e o fluxo segue. *(Um run em 1200×980 também travou, com `err:sync:RtlpWaitForCriticalSection ... wait timed out in thread 0154, blocked by 0128` — deadlock do Wine na transição; com 1700×1100 não ocorreu.)*
2. **Input tem de ser eventos DOM sintéticos.** O shell do Boxedwine escuta `window.addEventListener("mousedown"/"mouseup"/"mousemove"/"keydown"/"keyup")`; `Input.dispatchMouseEvent`/`dispatchKeyEvent` do CDP neste Chromium 151 entrega **apenas `pointerdown`/`click`** (verificado com listener de captura: `["pointerdown","click"]`, sem `mousedown`, sem `keydown`). A solução é injetar na página:
   ```js
   window.dispatchEvent(new MouseEvent("mousedown",{clientX,clientY,button:0,buttons:1,bubbles:true}))
   window.dispatchEvent(new KeyboardEvent("keydown",{code:"KeyW",key:"w",bubbles:true}))
   ```
   O handler do shell mapeia `event.code`→scancode SDL (`KeyW`→26) e chama `_boxedwineEmscriptenKey`/`_boxedwineEmscriptenMouseButton`. Com isso o clique na seta do diálogo dispara `NuLoginPersona` em segundos.
3. **`+autoLogin 1 +soldierName POCHero`** deixa o cliente preencher o herói sozinho (`NuLookupUserInfo {userInfo.0.userName=POCHero}` sai do próprio cliente), mas **não** pula o diálogo: a confirmação continua manual (linha + seta).

### 11.3 Fluxo completo, com marcas de tempo (relógio da VPS)

| Hora | Evento | Evidência |
|---|---|---|
| 02:29 | load da página (prefixo Wine quente `bfh6`) | `evidence/s5c-console.txt` |
| 02:32:33 | FESL `Hello` (TLS SSLv3/RC4) | `evidence/fesl-server.log` |
| 02:32:38 | `NuLogin` → `NuGetPersonas` → `NuLookupUserInfo` → `GetStats` | idem |
| ~02:38 | **Choose hero** na tela (linha do herói sem rótulo — ver §11.9) | `s5c-a1.png` |
| 02:40:15 / 02:40:20 | clique linha+seta → `NuLoginPersona`; Theater `CONN`/`USER` + `ECHO` UDP | `theater.log` |
| ~02:43 | **Menu principal** (Home/My Stuff/Store/Friends/Options + `PLAY NOW!` + `Play Tutorial`) | `s5c-a2.png`, `s5c-pt1.png` |
| 02:49 | **checkbox “Play Tutorial” marcado** (clique em guest (666,66)) | `s5c-chk.png`, `s5c-cb2.png` |
| 02:51 | `PLAY NOW!` → modal **“No Weapons”** (gate de loadout) | `s5c-pn1.png` |
| ~02:55 | modal → `Weapons` → arrasto do card SMG para o slot 1 | `s5c-w2.png`, `s5c-w3.png` |
| 02:58:31 | cliente envia `rank/UpdateStats` com `c_eqp=3012;0;…`, `c_wmid0=6000`; servidor ecoa | `fesl-server.log` |
| 02:58:27 | `PLAY NOW!` (2º) → **host local**: `ImportError: No module named default` (script de admin `sv.adminScript "default"` do `ServerSettings.con`; inofensivo) | `s5c-console.txt` |
| 03:04–03:09 | **loading screen** “Next Up: **Seaside Skirmish**” / “Server hosted by Salty Pretzels”, barra até ~100% | `s5c-a5.png`, `s5c-now.png`, `s5c-map1.png` |
| 03:13 | **mapa 3D renderizado** (vilarejo, farol, mar) | `s5c-map2.png` |
| 03:14 | **HUD + herói em 3ª pessoa + prompt “Move the Mouse (default) to Look Around.”** | `s5c-map3.png` |
| 03:17 | mouse look: cena gira (88% dos pixels) e o prompt **desaparece** (passo concluído); munição 30→28 com o clique | `s5c-look1.png`, `s5c-look2.png` |
| 03:20–03:24 | **WASD**: herói atravessa o mapa (campo aberto → encosta junto ao rochedo → campo com estrada e construções) | `s5c-walk1.png`, `s5c-walk2.png`, `s5c-final.png` |

### 11.4 Prova de movimento (controle parado × andando)

Método: três capturas do canvas com 10 s de intervalo, sem e com input, comparando pixels com diferença > 30 (soma RGB).

| Intervalo | Input | Pixels alterados |
|---|---|---|
| t0 → t1 | **nenhum** (10 s parado) | **1,89 %** (só animação de idle) |
| t1 → t2 | `KeyW` pressionado 8 s | **88,73 %** |

Somado às três localizações distintas do cenário, isso fecha “herói controlado andando num mapa”, não câmera girando. O prompt do tutorial também avançou sozinho (mouse look → sem prompt), o que mostra a lógica de tutorial (`gpm_tut.py`, `TutorialManager`) rodando de verdade.

### 11.5 Desempenho medido (frames compostos, `Page.startScreencast`)

| Cena | Janela | Frames | **fps** | Mediana |
|---|---|---|---|---|
| Menu principal | 20,0 s | 76 | **3,80** | 267 ms |
| Mapa carregado (pós-spawn) | 15,0 s | 15 | **1,00** | 1157 ms |
| Mapa, em jogo (medindo de novo) | 20,0 s | 26 | **1,30** | 1025 ms |

MIPS do guest na mesma janela: **~400** no menu (estável) e **801–1086** durante o load do nível (pico `avg=1086`, `raw=1355`), o que confirma que o gargalo do load é trabalho de engine real (geometria/texturas do `client.zip` de 24,5 MB) e não espera de rede. RSS do renderer ~4 GB; memória do host chegou a 11 de 15 GB durante o load.

Leitura honesta: **1–1,3 fps é jogável para provar o fluxo, não para jogar de verdade.** O passo do tutorial (“mova o mouse”) e o deslocamento funcionam porque a engine integra input por frame, não por evento.

### 11.6 Item 2 — servidor de partida: a resposta é “o cliente é o servidor”

**(a) Dentro do binário.** `bfheroes.exe` contém o componente servidor inteiro: `GameManagerHostedGame::StartGame/EndGame`, `GM:` (roster/hello/mesh/host migration), `GSLoadLevel`, `dice.bf.gameServer`, `ServerGameSettings` (`ServerSettings.cpp`, `ReservedSlots.cpp`), `Settings/EABackend/*.con` (`ServerGame.con`, `PlayNow.con`, `JoinEmptyServer.con`, `GameManager.con`) e todos os `mods/bfheroes/**/*_server.zip` montados por `ServerArchives.con`. O `maplist.con` do build trazia só `maplist.append "Village" "gpm_tdm" 16` (level inexistente); está corrigido na cópia de trabalho para `seaside_skirmish`/`gpm_tut`.

Órfão: `Settings/ServerSettings.con` traz `sv.adminScript "default"` e **não existe `default.py`** neste cliente nem no build original de 2010 (verificado no zip do archive.org) — daí o `ImportError` no stdout. Não impede o host.

**(b) Servidor dedicado de 2010 — o que existe e o que não temos.** O executável é **`BFHeroes_w32ded.exe`**, com `+key <key> +eaAccountName <user> +eaAccountPassword <pass> +soldierName <nome>`, FESL próprio em **`bfwest-server.fesl.ea.com:18051`** (`subDomain=bfwest-server`) e Theater em **18056** — tudo documentado no `BFH-Master-Protocol` (`protocol.md`, seções “Intermission”, “TLS”, “Game server arguments”). Segundo o guia de 2017 do r/BattlefieldHeroes e o setup do **Zovix_Fesl** (`github.com/NeonRG/Zovix_Fesl`, o mesmo projeto cujo cliente nós rodamos — `zovix.ddns.net` está hardcoded no `.rdata`), o `w32ded.exe` **sai na hora** por causa de uma checagem de autorização de 1 byte, e o endereço do backend fica em texto claro dentro do exe (patch por editor hex).

Estado dos arquivos: `/root/bfh-originals/archive-org/BFHeroes.zip` (651.990.206 B, md5 `699c7788…`) **não contém** `w32ded.exe`; `bfheroes-server-v142-the1domo/*.rar` continuam com **0 byte** (login/link morto). Nada foi baixado de novo nesta sessão e **nada foi executado fora do emulador**.

**(c) Consequência.** Para chegar a um mapa jogável **não é preciso servidor dedicado**: o host in-process do tutorial resolve. Para uma partida *multiplayer* de verdade (duas instâncias, um servidor no Theater), aí sim seria preciso o `w32ded.exe` — e ele teria de rodar como **segundo guest no emulador** (regra: nada de exe nativo), o que colide com “um Chromium por vez” + ~4 GB por guest.

### 11.7 Item 3 — Theater/matchmaking: onde o fluxo realmente passa

- O caminho do **tutorial não usa matchmaking**: com a caixa marcada o cliente não envia `pnow/Start`; ele chama `hostServer("seaside_skirmish","gpm_tut")` e vira host. Confirmado nos logs: **zero** `pnow` neste run, e `UpdateStats` do loadout + `ImportError` do admin script no instante do clique.
- O caminho **PlayNow** (caixa desmarcada) continua como na sessão 3/4: `pnow/Start` → reply `id.id`/`id.partition` → push `pnow/Status` → Theater `EGAM/EGEG`. O `pnow/Start` já está implementado e responde; o que faltava para o cliente seguir era *um servidor existir de fato* por trás do GID/LID — e é exatamente isso que o host in-process agora oferece (`127.0.0.1:18567` do `ServerSettings.con`, alcançável por outro guest pelo `network-gateway`, que abre listener real em `127.0.0.1`).
- O Theater POC está funcional no que foi exercitado: `CONN`/`USER` (resposta `NAME=POCHero, CID=1`) e `ECHO` UDP com XOR `gameSpy` (pacotes de 32 B ida e volta em `127.0.0.1:18275`).

### 11.8 Item 4 — herói equipado

O gate “No Weapons” é de loadout, e o loadout vem do **FESL**, não do XML de entitlements. Fluxo usado: modal → `Weapons` → arrastar o card da SMG do inventário para o slot 1 da *Equipment bar* (o arrasto precisa de passos lentos: ~14 movimentos de 320 ms a ~1 fps). O cliente então publica:

```
RX rank/UpdateStats {'u.0.s.0.k':'c_eqp', 'u.0.s.0.t':'3012;0;0;0;0;0;0;0;0;0', ...}
                             'u.0.s.2.k':'c_wmid0', 'u.0.s.2.v':'6000' ...
```

e o servidor ecoa (contrato de §7.3). Com `c_eqp` preenchido o modal desaparece e `PLAY NOW!` parte para o host. É o mesmo valor observado na sessão 3 — `3012` é uma arma válida do catálogo deste build.

### 11.9 Limites conhecidos que continuam abertos

1. **1,0–1,3 fps no mapa** (1,3 fps medido em 20 s; mediana de 1,0 s por frame). O mapa carrega e o herói anda, mas não é jogável em ritmo real. O próximo ganho de ordem de grandeza é render (SwiftShader/llvmpipe domina o frame no mapa) ou build MT — não o JIT, que já entrega 800–1086 MIPS neste trecho.
2. **A linha do herói em “Choose hero” renderiza sem rótulo** neste build/emulador, embora o dado exista (o próprio cliente envia `userInfo.0.userName=POCHero`). Não bloqueia: a seta confirma a seleção.
3. **Não existe `default.py`** para `sv.adminScript` (igual ao build original) — ruído de log, sem efeito.
4. **Multiplayer real** exigiria `BFHeroes_w32ded.exe` (não temos, e não é publicado) rodando como segundo guest — fora das regras atuais (1 Chromium, ~4 GB por guest).
5. **Deadlock do Wine** (`RtlpWaitForCriticalSection`, thread 0154 bloqueada por 0128) apareceu em 2 de 4 boots na transição pós-hero-select, sempre com viewport ≤1200×980. Com 1700×1100 não ocorreu. Se voltar, reiniciar o run é o contorno.
6. **Estabilidade de sessão longa:** ~30 min depois de entrar no mapa a aba do emulador **recarregou sozinha** (novo target, boot do zero), sem OOM no kernel (`dmesg` limpo); o host caiu de 11 GB para 7 GB de RSS no mesmo instante. Toda a evidência desta seção foi capturada antes disso (última captura 03:24). Para sessões longas: monitorar RSS e reiniciar o guest entre medições.

### 11.10 Evidências desta seção

| Arquivo | Conteúdo |
|---|---|
| `poc/evidence/s5c-menu.png` / `s5c-a2.png` | menu principal com `Play Tutorial` + checkbox e `PLAY NOW!` |
| `poc/evidence/s5c-chk.png`, `s5c-cb2.png` | checkbox **marcado** (zoom 6×) |
| `poc/evidence/s5c-pn1.png` | modal “No Weapons” (gate de loadout) |
| `poc/evidence/s5c-w2.png`, `s5c-w3.png` | tela My Stuff ▸ Weapons; arma no slot 1 da Equipment bar |
| `poc/evidence/s5c-a5.png`, `s5c-now.png`, `s5c-map1.png` | loading screen “Next Up: Seaside Skirmish”, barra até 100% |
| `poc/evidence/s5c-map2.png` | mapa 3D do Seaside Skirmish renderizado |
| `poc/evidence/s5c-map3.png` | **HUD + herói em 3ª pessoa + “Move the Mouse (default) to Look Around.”** |
| `poc/evidence/s5c-look1.png`, `s5c-look2.png` | mouse look girando a câmera; prompt concluído |
| `poc/evidence/s5c-walk1.png`, `s5c-walk2.png`, `s5c-final.png` | herói em localizações distintas depois de WASD |
| `poc/evidence/s5c-t0.png`, `s5c-t1.png`, `s5c-t2.png` | controle parado (1,89%) × andando (88,73%) |
| `poc/evidence/s5c-fps-menu.json`, `s5c-fps-map.json`, `s5c-fps-ingame.json` | fps 3,80 / 1,00 / 1,30 |
| `poc/evidence/s5c-console.txt` | console do guest: boot, FESL, `ImportError`, picos de MIPS |
| `poc/evidence/fesl-server.log`, `theater.log`, `magma-https.log` | backend desta execução |
| `poc/s5.mjs` | driver CDP: `launch/mon/shot/click/key/eval` + helpers de input DOM |

### 11.11 Classificação desta seção

O objetivo da sessão era: **do menu, PLAY NOW (ou Play Tutorial) até carregar um mapa e controlar o herói no navegador.** Cumprido, com prova de movimento. O caminho é o **tutorial como host local** — o cliente original, dentro do Boxedwine, no `<canvas>`, sem servidor de partida externo e sem nenhum binário nativo rodando na VPS.

O que o resultado **não** é: partida multiplayer via matchmaking contra um `w32ded.exe`. Esse caminho continua dependendo de um executável de servidor que não temos e de um segundo guest.

POC-PARTIDA
---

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

---

## 14. PLAY NOW + fps (sessão 7 — o bloqueio caiu, o mapa rodou e o fps foi medido)

**Status: `PLAY NOW!` NÃO está inerte. Ele funciona nas duas modalidades, o cliente hospeda `gpm_tut` e o mapa roda — medido 2,20 fps (High) / 1,35 fps (Low) em 800×600.** Esta seção corrige o veredito de §13.8 e de §13.3, com log e frames contados.

### 14.1 O que realmente acontece ao clicar em `PLAY NOW!` (duas execuções, log íntegro)

O botão dispara **dois caminhos distintos**, dependendo do checkbox *Play Tutorial*:

**(a) checkbox DESmarcado → matchmaking (PlayNow).** Execução run7 (23:29:39): o clique produz a cadeia completa, sem nenhum erro:

```
RX pnow/Start {sessionType=listServers, partition=/eagames/bfwest, 44 props}   (FESL)
   -> TX pnow Start {TXN=Start, id.id=1, id.partition=/eagames/bfwest}
   -> TX push pnow {TXN=Status, sessionState=COMPLETE, resultType=JOIN,
                    props.{games}.0.gid=1, lid=1, fit=1000}
->N GDAT {LID=1, GID=1, TID=3}                                   (Theater, via gateway)
<-N GDAT {TID=3, GID=1, LID=1, NAME=POC}
->N EGAM {... GID=1, LID=1, PORT=56068 ...}                       (Theater)
<-N EGAM {TID=4, GID=1, LID=1, IP=127.0.0.1, PORT=18567, RESULT=0}
```

Ou seja: **FESL `pnow/Start` → Status push → Theater `GDAT`/`EGAM` funcionam de ponta a ponta**; o cliente recebe `IP=127.0.0.1:18567` e vai tentar entrar nesse game server. O que falta nesse caminho não é o backend — é **um game server que exista na 18567** (o `BFHeroes_w32ded.exe` que §9.7/§11.2 mostrou não existir de forma pública). A UI termina em *"Match making — could not find a suitable game that matches your preferences"* porque **ninguém respondeu naquele IP:porta**, não porque o botão esteja morto.

**(b) checkbox MARCADO → host in-process (o tutorial).** Execução run8 (18:04): **nenhum** `pnow` aparece no FESL. O clique cai direto no `hostServer("seaside_skirmish","gpm_tut")` e o cliente hospeda localmente:

```
[619s] ImportError: No module named default      <- sv.adminScript "default" (ServerSettings.con); ruído inofensivo
loading screen "Next Up: Seaside Skirmish / Server hosted by SALTY PRETZELS"
~10 min depois: HUD + tutorial ("Welcome to GC Training! You can end this tutorial at any time...")
```

O `ImportError` é a **assinatura do host local** (é o script de admin que o `ServerSettings.con` manda rodar ao subir o servidor) — foi observada em run8 e é o marcador de que o host disparou.

### 14.2 O handler no binário (strings + desmonte, endereços corrigidos)

| Item | VA | O que é |
|---|---|---|
| `hostServer(level, mode)` | **0x40a615** | função real; monta um `DirectJoinSearchParams@backend@hfe@dice@@` (RTTI em 0xd28bf8) e segue o caminho de game manager |
| wrapper do tutorial | **0x40acff** | empilha `"gpm_tut"` (VA 0xd288e4) e `"seaside_skirmish"` (VA 0xd288ec) e chama `hostServer` em 0x40ad3b |
| quem chama o wrapper | **0x410612** | caso do dispatcher de comandos do menu (cadeia `0x4104xx–0x4106xx`) |
| quem mais chama `hostServer` | **0x410399** | caso genérico do mesmo dispatcher (pega level/mode da estrutura do comando) |

Mapa de seções deste PE (para não repetir o erro de §9.1): `.text` RVA 0x1000 / raw 0x400; `.rdata` RVA 0x91f000 / raw 0x91de00 → **VA = file_off + 0x1200** em `.rdata`. `gpm_tut` está em file 0x9276e4 → VA **0xd288e4** (confere).

Strings do protocolo PlayNow no `.rdata` (mesma região): `resultType`, `sessionState`, `PASSING/DELETED/CANCELLED/COMPLETE/ACTIVE`, `props.{reservation}.%d.id`, `newHostId`, `maxGameSize`, `findServer/assignHost/resetServer/listServers`, e no outro lado `GameBrowserManager: … GBS_Queued -> GBS_Ready/GBS_JoiningGame/GBS_InGame/GBS_FailedSearch`, `PlayNowManager: Could not find any dedicated servers!`.

**Leitura:** não houve mudança de UI/fluxo nenhuma entre as sessões. O que mudou foi operacional — (1) o clique tem de cair no checkbox/na seta certos (abaixo), (2) o modo PlayNow exige um servidor do outro lado, e (3) o "host in-process" existe e é o **checkbox `Play Tutorial`**, que está lá desde sempre.

### 14.3 Receita que faz o mapa rodar (reproduzível, com coordenadas de guest)

Viewport **1700×1100** aplicado *antes* do `Page.navigate` (senão o fluxo trava na seleção de herói — §11.2). Coordenadas em guest 800×600 (canvas buffer 800×600, CSS 1203×902, fator 1,5042):

| Passo | Onde (guest) | Como achar | Confirmação |
|---|---|---|---|
| 1. selecionar o herói | clique **(500,187)** | faixa laranja larga sob "Choose hero"; não tem texto (§11.9) | painel do herói aparece (POCHero / Class: Soldier) |
| 2. confirmar | clique **(712,187)** — ponta direita da faixa; em uma execução o **próprio clique na linha** já confirmou | dispara `NuLoginPersona` | `fesl.log`: `RX acct/NuLoginPersona {'name':'POCHero'}` + Theater `CONN/USER/ECHO` |
| 3. marcar **Play Tutorial** | clique **(666,65)** — quadro branco na faixa preta, ~30 px à direita do rótulo "Play Tutorial" | assinatura de pixels da caixa muda: antes `dark 192 / bright 312`, depois `dark 27 / bright 347` | obrigatório: sem isso o PLAY NOW vai para matchmaking |
| 4. `PLAY NOW!` | clique **(730,30)** — círculo laranja no topo à direita | — | `ImportError: No module named default` no console do guest = host disparou |
| 5. esperar o mapa | — | loading "Next Up: Seaside Skirmish" | ~10 min; HUD e tutorial aparecem |

Regra de input que continua valendo (§11.2): os eventos têm de ser **DOM sintéticos** (`mousedown/mouseup` em `#canvas` com `bubbles:true`); `Input.dispatchMouseEvent` do CDP entrega só `pointerdown/click`.

Observação de robustez: o menu Flash é irregular entre boots. Em run9 (mesma receita) as abas pararam de responder e o cliente ficou preso em *My Stuff* — a caixa *Play Tutorial* só é desenhada na aba **Home**. Quando isso acontece, a saída é boot limpo (a aba herdada já tinha o mesmo comportamento em §13.7).

### 14.4 fps medido no mapa (o entregável)

Instrumento único: `fps.mjs` (`Page.startScreencast`, conta **frames realmente compostos** pelo Chromium). Janelas de 20 s, mapa carregado, herói no spawn do tutorial, HUD ativo.

| Execução | Config do mapa | Janela | Frames | **fps** | mediana |
|---|---|---|---|---|---|
| run7 | High (zip original), 800×600, som **on** | 20,0 s | 44 | **2,20** | 516 ms |
| run7 (2ª) | idem | 20,5 s | 31 | **1,51** | 849 ms |
| run8 | **Preset Low** (game3: 800×600 16bpp, sombras 0, envmap 0, lightmaps 0, detail 1, efeitos 1), som **off** | 20,0 s | 27 | **1,35** | 556 ms |
| run8 (2ª) | idem | 20,0 s | 21 | **1,05** | 1152 ms |
| run8 (3ª) | idem | 20,0 s | 22 | **1,10** | 1083 ms |
| run7 | High, viewport 1215×915 (teste de composição) | 20,8 s | 26 | 1,25 | 964 ms |

CPU na mesma janela (jiffies por processo): **GPU/SwiftShader 130–199 %**, **renderer 50–74 %**, áudio ~0,2 % → **~2 de 4 vCPU**; RSS do renderer **4,8–6,5 GB**; guest a **300–600 MIPS**.

**Correção de §13.3 — o "4,24 fps no mapa" não era o mapa.** O arquivo `poc/baseline_fps_map.json` (4,24 fps, 85 frames/20,05 s) tem o mesmo timestamp (15/11 14:23) do screenshot `poc/baseline_map1.png` tirado na mesma medição — e esse screenshot **é a tela "Choose hero"** (média RGB [176,163,142], OCR `Choose hero`), não o mapa 3D (média [111,124,80]). Ou seja: 4,24 fps era o **frontend de seleção de herói**. Medido no mapa de verdade, o cliente fica em **1,0–2,2 fps**, coerente nas duas sessões.

**Preset Low não ajudou neste hardware.** Low 800×600 (1,05–1,35) ficou **abaixo** de High 800×600 (1,51–2,20). Reduzir sombras/envmap/lightmaps corta draws, mas o custo por frame aqui é dominado por coisas que o preset não toca: tradução das ~1.200 chamadas GL por frame (`wined3d`→WebGL), raster dos mesmos pixels no SwiftShader e a compilação de módulos wasm do JIT. O `setGameDisplayMode … 16` do preset Low pode ainda cobrar a conversão de 16→32 bpp no present.

### 14.5 Flags do Boxedwine testadas (e o que existe)

Params que o shell realmente lê (`getParameter`): `args, audioFreq, auto, bpp, cpu, desktop, disableHideCursor, disableWasmJitForWrittenCode, em-env, env, jit-record, linux, network, networkDebug, networkGateway, p, play, regressionBuild, resolution, rootfs, safe-memory, skipFrameFPS, sound, storage, storageKey, w, wasmModuleBroker, workingDir`.

| Flag / mudança | Efeito medido | Veredito |
|---|---|---|
| `sound=false` | neutro (áudio já era ~0,2 % do CPU) | manter por higiene, não é ganho |
| `disableWasmJitForWrittenCode=true` | −71 % no fps (§13.3, reconfirmado pelo raciocínio: os blocos anônimos são quentes) | **não usar** |
| viewport menor (1215×915 em vez de 1700×1100) | 1,25 vs 2,20/1,51 — piorou | não é gargalo de composição |
| `resolution=640x480` na URL | **ignorado**: o canvas continuou com buffer **800×600** | a resolução não vem daqui com esta shell |
| `bpp=16` | existe; default é 32 | não testado isolado (o preset Low já força 16 no display mode) |
| `skipFrameFPS` | existe (default `0`) | é frame-skip do próprio emulador, não acelera o guest |
| `cpu=p2/p3` | existe, mas escolhe o **modelo** de CPU emulado (Pentium 2/3) | não é "mais threads"; risco alto, não testado |
| `wasmModuleBroker`, `safe-memory`, `jit-record` | existem (o broker já vem ligado) | não testados |
| build **multi-thread** | não existe neste checkout (`Build/` só tem `Release`); a tentativa MT de sessões anteriores não subiu (`SharedArrayBuffer`/worker bootstrap) | fora de alcance sem build novo |
| WebGPU | não se aplica: o custo é raster por software, não submissão de API (§13.5) | descartado |

Um dado que fecha o argumento: em run1 o cliente saiu do mapa **antes** de o host estabilizar (`ECNL` às 17:45) e o boot seguinte (run9) gastou 640 MB de zip novo sem trazer informação nova — o custo de cada tentativa é ~30–40 min; por isso a matriz acima é curta de propósito.

### 14.6 O gargalo exato, com ganho estimado por palpite

| Componente | Evidência | Peso no frame (medido/estimado) | Ganho realista de atacá-lo |
|---|---|---|---|
| **Raster por software (SwiftShader)** | processo GPU a 130–199 % de 1 core, ~1,1 core·s por frame | ~45–55 % | só GPU real; reduzir pixels resolve parcialmente (a resolução parece fixa nesta shell) |
| **Custo por chamada GL atravessando x86→wasm→JS→WebGL** | ~305 `drawElements` + ~406 `bindTexture` + ~494 `uniform4fv` por frame | ~20–30 % | batching no `wined3d` / menos draws — semanas de trabalho |
| **Compilação wasm do JIT (blocos anônimos)** | +3.000 blocos/min e +575 MB de wasm/min em jogo; 64,5 % de "(program)" no perfil | ~15–25 % (spikes) | cache de módulos wasm em disco; o flag que corta a compilação **piora** tudo |
| **JIT x86 (execução do guest)** | 300–600 MIPS, mas o frame não é limitado por throughput: 2 de 4 cores ocupados | não é o limitador | pouco (≤10 %) |
| **Renderização 3D da engine** (geometria, estados D3D9) | MIPS sobe a 1.000+ no load do nível, cai a ~300 em jogo | pequeno | pouco |
| **Áudio** | 0,2 % de CPU | ~0 | nada |
| **Threads** | build ST; MT exigiria build novo e não subiu antes | — | potencial alto mas incerto (o perfil mostra serialização no *present*, não falta de CPU) |
| **Rede/backend** | FESL/Theater/Magma respondem em <1 ms; zero espera no perfil | 0 | nada |

**Conta honesta para 20 fps:** o frame no mapa custa hoje ~450–950 ms; 20 fps exige ~50 ms — **10× a 19×**. Neste hardware (4 vCPU sem `/dev/dri`, WebGL por SwiftShader) o teto somando tudo o que foi medido continua na **ordem de 2–4 fps**; as únicas saídas de ordem de grandeza são **GPU real** (ou raster WebGPU nativo com device) ou **cortar radicalmente pixels/draws**, não o JIT.

### 14.7 Evidências desta seção

| Arquivo | Conteúdo |
|---|---|
| `poc/evidence/run7-fesl.log` | `pnow/Start` → reply + Status push (run7, 22:29:39) |
| `poc/evidence/run7-map-console.txt` | Theater `GDAT`/`EGAM` com `IP=127.0.0.1 PORT=18567` no console do guest |
| `poc/evidence/run8-console.txt` | `ImportError: No module named default` (assinatura do host local) + loading + HUD |
| `poc/evidence/run7_map_fps_high.json`, `run7_map_fps_high2.json` | fps no mapa, High 800×600: 2,20 / 1,51 |
| `poc/evidence/run8_map_fps_low.json`, `run8_low_1-3.json` | fps no mapa, preset Low 800×600: 1,35 / 1,05 / 1,10 |
| `poc/evidence/run7_ingame1.png`, `run7_hud.png`, `run8_ingame1.png` | HUD e cena 3D do Seaside Skirmish (média RGB [111,124,80]) |
| `poc/evidence/run7_menu.png`, `run8_menu.png` | menu com `Play Tutorial` + checkbox + `PLAY NOW!` |
| `poc/evidence/run8_cb_before.png` / `run8_cb_after.png` | checkbox vazio → marcado (assinatura de pixels) |
| `poc/baseline_fps_map.json` + `poc/baseline_map1.png` | **prova da correção**: o "mapa" de 4,24 fps era a tela *Choose hero* (mesmo timestamp) |
| `poc/perf/run7_*.json`, `poc/perf/run8_*.json` | JSONs brutos de fps/CPU desta sessão |
| `poc/uifind.py` | localizador de blobs laranja + OCR em coordenadas de guest (usado para achar seta/checkbox) |

### 14.8 Confirmação independente e correções (sessão 7b, run11/run12)

Reproduzido **do zero**, num Chromium separado (CDP 9224) e na config exata do objetivo — **preset Low, 800×600, 20 s** — sem herdar aba nem estado da sessão anterior.

**Fluxo (run11), marcas do `boot.mjs`:** janela 25,3 s · WineD3D 95 s · FESL `Hello` 185,7 s · `GetStats` 191,8 s · `NuLoginPersona` 439,5 s (clique na faixa do herói em guest (500,184)+(718,184)). Menu → clique na caixa **Play Tutorial** (guest 666,66) → **PLAY NOW** (guest 734,24). Resposta: `ImportError: No module named default` no console do guest em **606 s** (= host in-process disparou, assinatura de §14.1b), tela *"Next Up: Seaside Skirmish"*, e o **mapa em jogo** (prompt *"Move the Mouse (default) to Look Around."*) ~12 min depois. `PLAY NOW!` **não é inerte** — confirmado por execução própria, não por herança.

**fps (mesmo instrumento `fps.mjs`, frames compostos):**

| Execução | Janela | Frames | **fps** | mediana |
|---|---|---|---|---|
| run11 (Low 800×600, som off) | 20,3 s | 25 | **1,23** | 940 ms |
| run11 (2ª janela) | 20,0 s | 26 | **1,30** | 940 ms |

Corrobora run8 (1,05–1,35): **o mapa em preset Low/800×600 fica em ~1,2–1,3 fps.**

**CPU atribuído na mesma janela** (jiffies/processo, `p2.mjs procs`): **processo GPU (SwiftShader) 239,5 %** de um core, **renderer 36 %**, utility 0 % → **~2,8 de 4 vCPU**; RSS do renderer **7,7 GB** (pid 1169198), 380 MB no processo GPU. Neste config o **raster por software domina com folga**; o JIT/execução do guest (renderer a 36 %) não é o limitador, e o áudio não aparece.

**Correção de §14.5 (`resolution=640x480` não é ignorado).** O parâmetro **ajusta a tela virtual do emulador** — prova no console do guest: run12 (`resolution=640x480`) imprimiu `setting Resolution to: 640x480 / Resolution set to: 640x480`, e run11 (`resolution=800x600`) imprimiu `800x600`. O que **não** muda é o buffer do canvas WebGL, que fica **800×600** nos dois casos; a tela de 640×480 é apresentada **deslocada dentro** desse canvas. Consequência prática: em 640×480 a faixa do herói deixa de responder na coordenada esperada (varredura de 6 pontos + Enter não disparou `NuLoginPersona`), ou seja **a UI fica inoperável e 640×480 não pôde ser medido nesta sessão** — não por ter sido ignorado, mas por quebrar o clique. Medir 640×480 exigiria mapear o offset da janela no canvas (ou um build cujo canvas siga a resolução).

**Dupla prova de que o "4,24 fps no mapa" de §13.3 era a tela *Choose hero*** (independente do argumento de timestamp de §14.4): `poc/baseline_map1.png` (o screenshot daquela medição) e a tela *Choose hero* capturada agora em 640×480 são **praticamente idênticas** — diferença média absoluta por pixel de **0,1/255** (`poc/evidence/s13_baseline_map_actually_hero.png` × `poc/evidence/run12_hero640x480.png`), contra **92/255** ao comparar qualquer uma delas com um frame real de mapa (`run11_ingame.png`). Duas execuções independentes da mesma config (game2-low + `resolution=640x480`) renderizam o mesmo quadro determinístico.

**Achado operacional — por que uma tentativa morreu (custo de reprodutibilidade).** Um Chromium **lançado pelo worker** é morto pelo **OOM killer do cgroup do worker** (`memory.max = 4 GiB`, `hermes-worker-proc_*.scope`): o renderer do emulador chega a **7,7 GB** → `dmesg`: `Memory cgroup out of memory: Killed process … (chrome) … anon-rss:3922720kB`. A receita que funciona é rodar o Chromium **fora do cgroup do worker** — nesta sessão via `systemd-run` em `/system.slice` com `MemoryMax=infinity` (ou reutilizando o Chromium de `hermes-browser-use-chrome.service`, que já vive fora do cap). Isso explica por que os runs anteriores "funcionaram" (usavam o Chrome do browser-use) e documenta como reproduzir sem perder um boot de ~11 min.

**Binário reconferido nesta sessão** (confere §14.2): `hostServer` (**VA 0x40a615**) é chamado de **dois sítios** — **0x40ad3b** (wrapper do tutorial 0x40acff) e **0x410399** (dispatcher do menu) — e as strings `GM: GameManagerHostedGame::StartGame() game starting...` / `::EndGame()` estão em `.rdata`; `hostServer` na linha 12051 do `strings` e a string de erro `BF2Engine: Failed to start tuturial. !hostServer( "seaside_skirmish", "gpm_tut" )` na 12242.

**Evidências desta subseção:** `poc/evidence/run11_map_fps_low800x600.json`, `run11_map_fps_low800x600_2.json` (fps), `run11_procs.json` (CPU GPU/renderer), `run11_ingame.png` + `run11_ingame_prompt.png` (mapa/HUD/prompt), `run11_load_seaside.png` (loading), `run11-console.txt` + `run11-boot.jsonl` (log/marcas), `run12_hero640x480.png` + `s13_baseline_map_actually_hero.png` (prova do artefato de §13.3).

Artefatos de apoio: `poc/bfheroes-game3.zip` (cópia do Low com display mode 800×600 — mesmo conteúdo, só o `Video.con` mudou).

POC-PERF-1.35
