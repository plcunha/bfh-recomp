# 17 — BottleShip: rodar o `bfheroes.exe` ORIGINAL no navegador (HLE Win32/D3D sobre WebGPU)

**Data:** 2026-11-16 (sessão 1, worker de engenharia)
**Objetivo:** rodar o `bfheroes.exe` original no navegador com desempenho jogável usando **BottleShip** (`github.com/jenissimo/bottleship`, Apache-2.0) — HLE de Win32/COM/DirectDraw/Direct3D 3–9 sobre WebGPU, CPU x86 via fork do v86 em WASM, **sem Wine** — e medir tempo até o menu e fps.
**Regras cumpridas:** nenhuma alteração em produção; disco do escopo ≈ **1,9 GB** (teto 5 GB, §9); **um Chromium por vez** (o `google-chrome` desta sessão, porta CDP 9333; o Chromium gerenciado do Hermes na porta 34735 não foi tocado); o `.exe` só rodou **dentro** do runtime WASM (nunca nativo no host, nunca com Wine).

**Veredito:** `BS-BLOQUEADA` — o carregamento do PE e a execução do guest **funcionam** (o jogo inicializa CRT, áudio, EasyWeb e carrega seus próprios assets), mas o cliente para numa checagem de versão do DirectX feita via **COM (DXDiag)** antes de qualquer chamada D3D9. Causa raiz exata em §7.

---

## 1. Sumário executivo

| # | Estágio | Resultado |
|---|---|---|
| 1 | Clone/build/serve do BottleShip | ✓ `bun install` + Vite dev em `:5174` com COOP/COEP; **1 bloqueio de build descoberto** (submódulo `vendor/v86` ausente — §3) |
| 2 | WebGPU headless em container sem GPU | ✓ **resolvido** — receita de flags em §4 (`webgpu: unavailable_software` era o estado inicial; adapter SwiftShader/Vulkan obtido) |
| 3 | Bundle `.wgb` do jogo (661 MB, 332 arquivos) | ✓ montado de `/root/bfh-work/poc/bfheroes-game3.zip` (reuso do POC Boxedwine) |
| 4 | Carregar `bfheroes.exe` + 20 DLLs | ✓ **PE load OK**, `dllLoadFailures: []`, threads rodando |
| 5 | APIs faltantes (import/HLE) | 4 rodadas de iteração — §5; **2 módulos implementados no fork** (`winhttp`, `secur32`) + CRT VC9 nativo |
| 6 | Chegar ao menu | ✗ **bloqueado** no probe de versão DX do `RendDX9.dll` (§7) |
| 7 | Medição | tempo até o bloqueio **35,3 s**; CPU/RSS medidos; **0 frames** (nenhum trabalho D3D9 chegou a existir) |

O que o guest **de fato executou** (evidência em §6): startup do `msvcr90` + `msvcp90` nativos (CRT VC9 real rodando x86 sob v86), `bfheroes.exe` main (`SetWindowRgn`, `CreateStreamOnHGlobal`), carregamento dos zips de dados do próprio jogo (`COMMON_SERVER.ZIP`, `MENU_SERVER.ZIP`, `COMMON_CLIENT.ZIP`, `FONTS_CLIENT.ZIP`, `STRINGS.CSV`), `BFAudio`/`SoundEngine` com **OpenAL emitindo buffers** (`alBufferData` via `BF2OpenAL.dll`), **DirectSound** (lock/unlock/getformat ativos) e `EasyWeb.dll` inicializando seu próprio cliente HTTP (log do guest em §6.3).

Comparação de ordem de grandeza com o POC anterior (Boxedwine): lá a janela Win32 aparecia em **25,5 s** e o frontend vivo em **~206 s** (menu em ~440 s, mapa em ~11 min a 1,0–1,3 fps). Aqui o cliente chega ao **próprio init do motor em 35 s**, com CPU/RSS uma ordem de grandeza menor (1,0 GB vs 7,7 GB) — mas para antes do primeiro frame, então **fps não é mensurável** nesta sessão.

---

## 2. Ambiente exato

| Item | Valor |
|---|---|
| BottleShip | `0.8.0`, commit clonado `--depth 1` (raiz `/root/bfh-work/bottleship`), Apache-2.0 |
| v86 fork | `github.com/jenissimo/v86` branch `bottleship`, pinado em `3b5d79459fdadabb8fcba7f64a8a04fc6d9310ca` (já traz `build/libv86.mjs` + `build/v86.wasm` pré-compilados; `public/v86.wasm` idêntico ao do fork, `sha256:da9af953…e4995`) |
| Runtime | Bun 1.4.4; Node 22.22.0; Vite 8.1.4 (`bun run dev --port 5174 --strictPort`) |
| Navegador | Google Chrome **151.0.7922.137** (não-snap), **headed** sob `Xvfb :99` (1400×1050×24) — ver §4 |
| WebGPU | adapter `google / swiftshader` (Vulkan 1.3, SwiftShader `Subzero`), `maxTex 8192`, `maxBufferSize 256 MB`, device ok |
| Disco | `df` do host: 22 GB livres; escopo desta tarefa ≈ 1,9 GB |
| Jogo | `bfheroes.exe` 14.020.096 B + 20 DLLs (661 MB extraídos) |

---

## 3. Passo 1 — clone, build, servir (e o bloqueio de build que apareceu primeiro)

```
git clone --depth 1 https://github.com/jenissimo/bottleship      # 83 MB
bun install                                                       # 386 pacotes, 1,7 s
BS_WGB_ROOTS=/root/bfh-work/bottleship-games bun run dev --port 5174 --strictPort
```

**Bloqueio inicial (e por que ele parecia "emulador que não responde"):** o `git clone --depth 1` **não traz submódulos**, e `package.json` declara `"v86": "file:vendor/v86"`. Com `vendor/v86` vazio, o Vite falha ao resolver o import do worker:

```
[vite] Internal server error: Failed to resolve import "v86" from
  "src/worker/emulator.worker.ts?worker_file&type=module". Does the file exist?
```

O sintoma observado **antes** desse diagnóstico era enganoso e vale registrar: a página dev abria normalmente (`BottleShip`, `crossOriginIsolated=true`, `SAB=true`, `navigator.gpu=true`) e ficava em `ENGINE | FETCH | BOOT | PREPARING` indefinidamente, com `harness rpc 'report' timed out` — sem nenhum erro visível no console da página. O erro real só aparece no log do servidor Vite. Correção:

```
git clone -b bottleship https://github.com/jenissimo/v86.git vendor/v86
cd vendor/v86 && git checkout 3b5d79459fdadabb8fcba7f64a8a04fc6d9310ca
cd ../.. && bun install          # relinka node_modules/v86
# reiniciar o Vite (grafo de módulos com a resolução falha em cacheé)
```

Não foi necessário `bun run build:v86` (Rust/wasm32): o fork já versiona `build/`.

### 3.1 Servir com COOP/COEP
O `vite.config.ts` já emite `Cross-Origin-Opener-Policy: same-origin` e `Cross-Origin-Embedder-Policy: require-corp` em todas as rotas (dev, preview e `__wgb`), então `SharedArrayBuffer` funciona sem TLS em `localhost`. O bundle é servido **do disco por byte-range** pela rota `/__wgb/?path=<abs>`, confinada a `BS_WGB_ROOTS` — foi o que usei (não copiei 660 MB para `public/`).

---

## 4. WebGPU em container sem GPU — a receita (achado reutilizável)

Estado inicial: `navigator.gpu` existe, `requestAdapter()` retorna **null**. O `chrome://gpu` (via `SystemInfo.getInfo`) explicava:

```
vulkan: disabled_off        hardwareSupportsVulkan: false
webgpu: unavailable_software
glImplementationParts: (gl=egl-angle, angle=swiftshader)   ← WebGL já vinha por SwiftShader
```

`--enable-unsafe-swiftshader` sozinho (o que "todo mundo" receita) **não** habilita WebGPU — ele só cobre o fallback de WebGL. Combinado com o que faltava:

```
/usr/bin/google-chrome --headless=new ... \
  --enable-unsafe-webgpu \
  --enable-features=Vulkan \
  --use-angle=vulkan \
  --disable-vulkan-surface
```

Resultado medido: `webgpu: unavailable_software` (o rótulo **não** muda) mas `requestAdapter()` passa a devolver o adapter SwiftShader e `requestDevice()` funciona. O rótulo engana: `unavailable_software` aqui significa "só existe adapter de software", não "WebGPU indisponível".

**Headless vs Xvfb:** rodei **headed sob Xvfb**, não `--headless=new`. Motivo documentado pelo próprio ecossistema: o compositor headless do Chrome **não apresenta canvas WebGPU**, então todo screenshot do canvas sairia preto. Com Xvfb o compositor real existe e os screenshots do harness são válidos. Comando completo em `/root/bfh-work/poc/launch_bs.sh`; o harness **atacha** no Chrome já aberto (`BS_CDP_PORT=9333`) porque o auto-launch dele é caminho PowerShell/macOS e não funciona no Linux.

---

## 5. Passo 2 — carregar o PE, listar as APIs faltantes, implementar

O harness tem um registrador de diagnóstico próprio; a cada rodada eu pedia `report` e lia `crash`, `dllLoadFailures`, `unknownArgCounts`, `stubs`, `getProcMisses`, `moduleHandleMisses`, `pendingModals`. A tabela abaixo é a **sequência real** (cada linha é um boot; o bloqueio anterior foi removido antes do seguinte):

| # | Falha reportada | Módulo/DLL | O que era de fato | Ação |
|---|---|---|---|---|
| 1 | `Stub requires argCount … msvcp90:?substr@…QBE?AV12@II@Z` | `MemoryDll.dll` (importa MSVCP90) | C++ mangled **template com retorno por valor**: a derivação por *mangling* do BottleShip baila de propósito (`msvcp90` não tinha descriptor nem tabela de referência; o jogo importa **183** símbolos msvcp90 — só o `bfheroes.exe` — e `RendDX9` mais 121) | **CRT nativo** (§5.1) |
| 2 | `msvcp90` R6034 "attempt to load the C runtime library incorrectly" (MessageBoxA do próprio CRT) | `msvcr90/msvcp90` | ver §5.2 (manifesto app-local ausente) | `Microsoft.VC90.CRT.manifest` no bundle |
| 3 | `Stub requires argCount … winhttp:WinHttpReadData` (11 funções) | `bfheroes.exe` + `EasyWeb.dll` | **não existia módulo `winhttp`** no BottleShip (só `wininet`, e `wininet` aqui é um stub "sem internet") | **implementado no fork** (§5.3) |
| 4 | `Stub requires argCount … secur32:DecryptMessage` (9 funções) | `EasyWeb.dll` | **não existia módulo `secur32`** (SSPI/SChannel) | **implementado no fork** (§5.4) |
| 5 | *(nenhuma)* — `crash: null`, `dllLoadFailures: []`, guest executando | — | — | — |
| 6 | MessageBoxA do jogo: *"DirectX version 9.0c or higher is required to run BF2"* | `RendDX9.dll` | COM: `CoCreateInstance(CLSID_DxDiagProvider)` | **não resolvido** (§7) |

### 5.1 Por que o CRT VC9 nativo, e não HLE de 183+ símbolos C++
`MSVCP90.dll`/`MSVCR90.dll` **não** estão em `HLE_ONLY_DLLS` do BottleShip, e o jogo **não** os traz no diretório (traz 70/71/80, não 90 — típico de um jogo de 2010 que esperava o VC++ 2008 Redist instalado). O motor decide o CRT **uma vez por processo** (`crt-binding.ts`): se o bundle **traz** o DLL e o HLE não cobre todos os imports, ele carrega o **DLL real**. Como o HLE `msvcp90` cobre ~11 símbolos de `basic_string`/`allocator` contra **183 importados**, o caminho nativo é o único honesto — e evita reimplementar `iostream`, `ofstream`, `complex<>`, `stringstream`, `allocator<wchar_t>` etc. em HLE.

Fix aplicado: **VC++ 2008 SP1 Redistributable (x86) oficial da Microsoft** (`vcredist_x86.exe` 9.0.30729.5677, `sha256:8742bcbf24ef328a72d2a27b693cc7071e38d3bb4b9b44dec42aa3d2c8d61d92`, conferido contra o hash publicado pelo Chocolatey), extraído com `7z` → `nosxs_msvcp90.dll` / `nosxs_msvcr90.dll` (as variantes não-side-by-side, que é exatamente o que vai ao lado do `.exe`). Depois trocados pelo **RTM 9.0.21022.8** (§5.2).

Resultado: `crtBinding.choices = { msvcr90: native, msvcp90: native, msvcr71: native, msvcrt: hle }`, `importers` inclui `bfheroes.exe, memorydll, dice_py, avcodec-52, avformat-52, avutil-50, msvcp90`. Nenhum código do BottleShip precisou mudar para isso — é o mecanismo documentado (`docs/bundles.md`, `crt-binding.ts`).

### 5.2 A causa do R6034 (e a hipótese que testei e refutei)
O `bfheroes.exe` traz manifesto SxS pedindo **`Microsoft.VC90.CRT` versão 9.0.21022.8** (VC9 **RTM**). Comecei fornecendo o CRT SP1 (9.0.30729.6161) e o dialogo foi `R6034`.

**Hipótese 1 (mismatch de versão)** — testada: baixei o redist RTM, instalei DLLs **9.0.21022.8** (`VS_FIXEDFILEINFO` lido do PE: `9.0.21022.8` nos dois arquivos) e o **R6034 persistiu**. Hipótese **refutada** — e o registro dela importa, porque "é só uma questão de versão do CRT" é o palpite que qualquer um faria.

**Evidência que resolveu:** o `report` expõe `thunkTrace` com os argumentos, e `readBytes` lê o guest. A cadeia imediatamente antes do `MessageBoxA`:

```
kernel32:FindActCtxSectionStringW(arg0=0x0) -> 0x1          ← actctx SxS OK
kernel32:GetSystemWindowsDirectoryW         -> 0xa
kernel32:FindFirstFileW(arg0=0x4104be0)     -> 0xffffffff   ← ARQUIVO NÃO ENCONTRADO
   readBytes 0x4104be0 = "C:\Microsoft.VC90.CRT.manifest"  (UTF-16LE)
kernel32:LoadLibraryA(arg0=0x24092e98) -> 0x2a040000        ← "USER32.DLL"
kernel32:GetProcAddress ×5
user32:GetProcessWindowStation -> 0x0
user32:MessageBoxA  ← R6034
```

Ou seja: o CRT VC9 está fazendo exatamente o que faz em Windows real **quando o CRT é implantado *app-local* (privado) sem o manifesto ao lado do executável** — ele procura `C:\Microsoft.VC90.CRT.manifest` (o diretório do próprio exe) e, não achando, levanta R6034. **Não é bug do BottleShip; é requisito de deploy do VC9.** Correção: copiar o `manifest.21022.08.Microsoft_VC90_CRT_x86.RTM` do CAB do redist para o bundle como **`Microsoft.VC90.CRT.manifest`**. O R6034 desapareceu.

### 5.3 `winhttp` — implementado no fork
BFH usa WinHTTP para seus serviços HTTP (Magma: loja/carteira, e o patcher), de `bfheroes.exe` (12 imports) e `EasyWeb.dll` (6). Sem argCount para cada stdcall, o ThunkGenerator recusa o stub e o **PE load inteiro falha**. Arquivos novos:

- `src/worker/api/winhttp.api.ts` — descriptor com a superfície WinHttp* completa e `argCount` correto (stdcall ⇒ `argCount×4` = RET N).
- `src/worker/modules/winhttp.ts` — HLE com handles sintéticos (não-zero, nunca reusados), `WinHttpSendRequest`/`ReceiveResponse`/`ReadData` **falhando com `ERROR_WINHTTP_CANNOT_CONNECT`** e `last-error` setado pelo scheduler real. É deliberado: não existe HTTP de saída ainda e uma resposta fabricada faria o chamador tratar 0 bytes como corpo válido. Espelha a postura já existente do módulo `wininet` ("no internet").
- Registro em `src/worker/core/api-registry.ts` e `src/worker/emulator.worker.ts` (import, `new`, `initialize`, `registerModule` ×2 — `process` e `dispatcher`).

Evidência no guest: `C:\debug.log` passou a registrar `WinHttpGetProxyForUrl failed: 12167` do `proxy_resolver_winhttp.cc` do EasyWeb — o **stub foi exercitado de verdade** (§6.3).

### 5.4 `secur32` — implementado no fork
`secur32` (SSPI/SChannel) é importado **só** por `EasyWeb.dll` — o TLS do próprio jogo **não** passa por SSPI (o que descarta uma suspeita inicial). 9 funções. Arquivos novos: `src/worker/api/secur32.api.ts` (superfície SSPI, `argCount` correto) e `src/worker/modules/secur32.ts`. O módulo responde a **forma** da API com fidelidade — `QuerySecurityPackageInfoW` devolve um `SecPkgInfoW` de "Schannel" com `cbMaxToken=0x4000`, credenciais e contextos ganham handles reais, `FreeContextBuffer` libera o buffer do guest — mas **toda** operação que estabelece contexto (e portanto cifra) reporta `SEC_E_UNSUPPORTED_FUNCTION` / `SEC_E_NO_CREDENTIALS`. Não há stack TLS atrás. Documentado no header do módulo: um chamador que tratasse um sucesso fabricado como contexto vivo mandaria **texto claro** onde esperava mensagem selada.

### 5.5 Cobertura das famílias pedidas (o que falta hoje)

| Família | Estado no BottleShip | Observação |
|---|---|---|
| **Win32** (kernel32/user32/gdi32/advapi32/ole32/shell32/shlwapi/version/psapi/dbghelp/rpcrt4) | módulos presentes | stubs pontuais exercitados: `user32:GetProcessWindowStation`, `user32:GetUserObjectInformationA`, `user32:SetWindowRgn`, `ole32:CreateStreamOnHGlobal`, `shlwapi:SHGetValueA` (todos retornam 0/neutro e não bloquearam) |
| **D3D9** | módulo HLE presente (`modules/d3d9`, backend WebGPU) | **nenhuma** chamada chegou a ocorrer (`d3d9.api` todo zero) — bloqueio anterior a isso |
| **D3DX9** | `d3dx9_29.dll` presente no jogo → aliasado ao HLE `d3dx9` (por design) | 46 símbolos D3DX* importados por `RendDX9.dll`, resolvidos pelo HLE |
| **DInput** | módulo `dinput`/`dinput8` presente | não exercitado (menu não alcançado) |
| **WinHTTP** | **faltava** → implementado (§5.3) | 13 símbolos |
| **GDI+** | módulo `gdiplus` presente | `bfheroes.exe` importa `gdiplus.dll` |
| **secur32/SSPI** | **faltava** → implementado (§5.4) | 9 símbolos, só EasyWeb |
| **CRT VC9** | HLE parcial (11 símbolos msvcp90) | resolvido por **CRT nativo app-local** (§5.1) |
| **EasyWeb.dll** (navegador embutido) | **carregou nativamente** (11 MB) | importa `OPENGL32/WINHTTP/Secur32/avcodec-52/…`; **não foi preciso stubbar** para o menu — mas seu TLS não funciona (§5.4). O menu do BFH é D3D9/render do motor, não HTML do EasyWeb |
| **dice_py.dll** (Python 2.7 embutido) | carregou | importa só `WSOCK32/zlib122/MSVCR71/KERNEL32`; não exercitado |

---

## 6. Passo 3 — medições

### 6.1 Timeline (reprodutível, `bstime.mjs`, polling de 1,5 s do DOM)
| t desde a navegação | Marco |
|---|---|
| 3,2 s | página dev pronta |
| 4,7 s | `BOOTING EMULATOR` |
| 12,3 s | `PREPARING` |
| 15,4 s | `PRELOADING ASSETS · 8 / 39 FILES` |
| 16,9 s | `PRELOADING ASSETS · 39 / 39 FILES` |
| 18,4 s | `STARTING BATTLEFIELD HEROES` |
| 24,7 → 32,3 s | `… · COMMON_SERVER.ZIP` → `STATICOBJECTS_SERVER.ZIP` → `MENU_SERVER.ZIP` → `COMMON_CLIENT.ZIP` → `FONTS_CLIENT.ZIP` → `STRINGS.CSV` |
| **35,3 s** | **`DirectX version 9.0c or higher is required to run BF2`** (MessageBoxA, guest bloqueado) |

**Tempo até o menu: não alcançado.** (No POC Boxedwine o mesmo marco de "motor iniciando" acontecia entre 185 s e 440 s, com prefixo aquecido.)

### 6.2 CPU / memória / trabalho do guest
Estado bloqueado no MessageBoxA, amostrado por `ps` (4 vCPU, sem `/dev/dri`):

| Processo | RSS | CPU |
|---|---|---|
| renderer do emulador (workers: v86 + dispatcher + WebGPU) | **~1,03–1,08 GB** | ~15 % de 1 core |
| GPU process (SwiftShader, ANGLE/Vulkan) | ~183 MB | ~10,8 % |
| browser | ~232 MB | ~1,8 % |

- **`stoppedPct: 99,7 %`** (`eipProfile`, 601 amostras): o guest está praticamente **parado**, esperando a resposta do modal — não há busy-spin. O `topEips` cai em `bf2openal.dll+0x2f000 [aldistancemodel]` e `0x21040000` (imagem HLE).
- **`perfStats` → `armed but no frames recorded — the title may not be presenting`**: **zero frames apresentados**.
- **Separação CPU × render: render = 0.** Não houve uma única chamada D3D9 (`d3d9.api` e `d3d9.backend` todos zero), nenhum pipeline, nenhum draw. Todo o custo desta sessão é **CPU de load/execução do guest** (PE map + relocations + CRT + init do motor + áudio). Não existe base para estimar fps no mapa neste runtime a partir desta sessão.
- Comparação de memória que importa para o ceticismo em relação ao Boxedwine: **~1,0 GB vs 7,7 GB** de renderer — dentro do cgroup desta sessão (`memory.max=max`), o que explica não ter sofrido o OOM que o POC anterior documentou.

### 6.3 Log do próprio guest (evidência de que o stub winhttp foi exercitado)
`C:\debug.log` lido do VFS via `harness fsRead` (decodificado, salvo em `out/17-guest-debug.log`): 50 linhas, todas do `proxy_resolver_winhttp.cc` do EasyWeb (Chromium embutido), com `WinHttpGetProxyForUrl failed: 0` / `12167` ao longo de timestamps do guest. É o EasyWeb inicializando seu cliente HTTP — e é a prova de runtime de que o módulo `winhttp` que escrevi é chamado.

---

## 7. Bloqueio final — causa raiz exata

**Mensagem (do próprio jogo, `RendDX9.dll`):** *"DirectX version 9.0c or higher is required to run BF2. Please install DX9c and try again."* (caption `Error!`), via `MessageBoxA`, com o guest parado esperando.

### 7.1 Cadeia de código (estática, `objdump -d` do `RendDX9.dll`, VA+0x10000000)
```
0x10024884  call 0x10007207            ; thunk incremental → 0x1001f501
0x10024889  test al,al
0x1002488b  je   0x10024b61            ; ← FALHA: cai no MessageBoxA
0x10024891  push 9 / pop edi
0x10024894  cmp  [ebp-0x10], edi       ; major >= 9 ?
0x10024897  jb   0x10024b61            ; ← FALHA
0x1002489d  jne  0x100248a9            ; (major > 9 → OK)
0x1002489f  cmp  byte [ebp+0xb], 0x63   ; 0x63 = 'c' → 9.0c ?
0x100248a3  jl   0x10024b61            ; ← FALHA
0x10024b61  MessageBoxA(hwnd, "DirectX version 9.0c or higher…", "Error!", 0)
```
O probe em `0x1001f501` faz `CoInitialize(0)` e em seguida `CoCreateInstance(rclsid=[ebp+0x24], pUnkOuter=NULL, CLSCTX_INPROC_SERVER, riid=[ebp+0x34], ppv=[ebp+0x10])`, com os 16 bytes das GUIDs **imediatamente** antes no código (`0xa65b8071 3bfe 4213 9a 5b 49 1d a4 46 1c a7` / `0x9c6b4cb0 23f8 49cc a3 ed 45 a5 50 0a6 d2`).

### 7.2 Confirmação em runtime (instrumentação temporária, já revertida)
`ole32:CoCreateInstance` foi instrumentado por uma linha (`console.warn`) e o console do worker capturado via CDP. Exatamente duas chamadas, nesta ordem:

```
CoCreateInstance CLSID={47d4d946-62e8-11cf-93bc-444553540000} IID={279afa83-4981-11ce-a521-0020af0be560}
CoCreateInstance CLSID={a65b8071-3bfe-4213-9a5b-491da4461ca7} IID={9c6b4cb0-23f8-49cc-a3ed-45a55000a6d2}
```

Ambas resolvidas por GUID em fontes independentes:

| GUID | Identidade | Onde é registrada no Windows |
|---|---|---|
| `{47d4d946-…}` / `{279afa83-…}` | **CLSID_DirectSound** / **IID_IDirectSound** | `C:\Windows\System32\dsound.dll`, `InprocServer32`, `ThreadingModel=Both` |
| `{a65b8071-…}` / `{9c6b4cb0-…}` | **CLSID_DxDiagProvider** / **IDxDiagProvider** | `C:\Windows\System32\dxdiagn.dll`, `ThreadingModel=Apartment` (ProgID `DxDiag.DxDiagProvider.1`) |

**A causa raiz é a segunda:** o `RendDX9.dll` pergunta a versão do DirectX **pelas APIs COM do DXDiag** (`IDxDiagProvider::Initialize` → `IDxDiagContainer("DxDiag_SystemInfo")` → `dwDirectXVersionMajor` / `dwDirectXVersionMinor` / `szDirectXVersionLetter`). O BottleShip implementa `ddraw`/`dsound`/`d3d9` como **DLLs HLE (thunked)**, mas **não expõe classes COM dessas bibliotecas** — então `ole32` responde `REGDB_E_CLASSNOTREG` (`0x80040154`) para as duas, o probe retorna `false` e o jogo mostra o erro **antes de tocar em `Direct3DCreate9`** (coerente com `d3d9.api` todo zero).

Nota de escopo: `CLSID_DirectSound` também não tem classe COM no BottleShip, mas o DirectSound **funciona por outro caminho** (o jogo usa a DLL via `DirectSoundCreate8`; vimos `idirectsoundbuffer8_lock/unlock/getformat` ativos) — logo essa chamada falhar é tolerada pelo motor. Não é o bloqueio.

### 7.3 Caminho de correção (o que falta, com precisão)
Implementar um `IDxDiagProvider`/`IDxDiagContainer` mínimo na camada COM do BottleShip (dois objetos, `IUnknown` + 2 e 6 métodos, respectivamente) devolvendo o que uma máquina DX9.0c reporta:

- `IDxDiagProvider::Initialize(DXDIAG_INIT_PARAMS{dwSize, dwDxDiagHeaderVersion=111, bAllowWHQLChecks, pReserved})` → `S_OK`
- `GetRootContainer()` → container raiz
- `IDxDiagContainer::GetChildContainer("DxDiag_SystemInfo")` → container de sistema
- `GetProp("dwDirectXVersionMajor")` → **VT_I4 9**; `("szDirectXVersionLetter")` → **VT_BSTR "c"** (a checagem compara com `0x63`), mais `dwDirectXVersionMinor`, `bDebug` etc.

Depois disso o `RendDX9` deve seguir para `Direct3DCreate9` — onde o backend WebGPU do BottleShip passa a ser o dono do problema (e aí sim fps/`d3d9.api` viram mensuráveis). Estimativa honesta: é trabalho **contido** (uma classe COM + árvore de containers) comparado ao que já rodou nesta sessão, mas **não é um stub de 5 linhas** e não foi implementado por falta de orçamento de tempo, não por impedimento técnico.

Bônus para o autor do BottleShip (genérico, serve outros títulos DICE/EA do período): registrar também `CLSID_DirectSound` na camada COM, e — se ele for seguir o caminho do CRT app-local — documentar o requisito do `Microsoft.VC90.CRT.manifest` no `docs/bundles.md`, porque o `make-wgb` não o gera a partir do CAB do redist.

---

## 8. Alterações no fork local (BottleShip)

```
 M src/worker/core/api-registry.ts     (+4)   importa e registra winhttp/secur32 no APIRegistry
 M src/worker/emulator.worker.ts       (+10)  importa, instancia, inicializa e registra os dois módulos
?? src/worker/api/winhttp.api.ts       novo   descriptor com argCounts (26 funções WinHttp*)
?? src/worker/modules/winhttp.ts       novo   HLE WinHTTP (handles sintéticos; HTTP falha honestamente)
?? src/worker/api/secur32.api.ts       novo   descriptor com argCounts (35 funções SSPI)
?? src/worker/modules/secur32.ts       novo   HLE SSPI (forma fiel; sem stack TLS)
```

Nenhum arquivo de produção foi tocado; nada foi publicado. A instrumentação temporária de diagnóstico em `ole32.ts` foi **revertida** (o fork está limpo exceto pelos 6 arquivos acima).

## 9. Disco e artefatos

| Caminho | Tamanho | Conteúdo |
|---|---|---|
| `/root/bfh-work/bottleship` | 504 MB | repo + `node_modules` + `vendor/v86` |
| `/root/bfh-work/bottleship-games` | 1,3 GB | `bfh/` extraído (662 MB, com CRT VC9 + manifesto) + `bfh.wgb` (661 MB) |
| `/root/bfh-work/poc/vc9` | 22 MB | `vcredist_x86.exe` (RTM) + CAB extraído (`nosxs_msvcp90/msvcr90`, manifestos) |
| **Total do escopo** | **≈ 1,9 GB** | teto 5 GB ✓ |

Evidências: `out/17-report-{1,2,3,4,5,6,7}.json` (reports brutos), `out/17-load{2..7}.log` (console page+worker), `out/17-guest-debug.log` (log do próprio jogo), `out/17-dx-blocker.png` (screenshot do modal), `out/17-msvcp-imports.json` (inventário de imports MSVCP90/MSVCR90 por imagem), `poc/launch_bs.sh` (Xvfb+Chrome), `poc/bstime.mjs` / `bsload.mjs` / `bsmeasure.mjs` (instrumentos).

### Reprodutibilidade
```
bash /root/bfh-work/poc/launch_bs.sh                      # Xvfb :99 + Chrome 151 (WebGPU/SwiftShader) em :9333
cd /root/bfh-work/bottleship
BS_WGB_ROOTS=/root/bfh-work/bottleship-games bun run dev --port 5174 --strictPort
DISPLAY=:99 BS_WGB_ROOTS=/root/bfh-work/bottleship-games bun tools/harness.ts up
bun /root/bfh-work/poc/bstime.mjs                         # timeline; carrega o .wgb e imprime os marcos
bun tools/harness.ts report | ...                         # crash / dllLoadFailures / unknownArgCounts
bun tools/harness.ts fsRead 'C:\debug.log'                 # log do guest
```

---

## 10. Conclusões

1. **O BottleShip é real e funciona**: HLE de PE + v86 em WASM rodou o `bfheroes.exe` original de 14 MB com CRT VC9 **nativo** (C++ real do MSVC 2008 executando sob v86), DirectSound ativo, OpenAL emitindo buffers e o próprio carregador de assets do jogo — **35 s** do load até o init do motor, 1,0 GB de RSS, dentro de um container sem `/dev/dri`.
2. **A arquitetura é a certa para o objetivo**: onde o Boxedwine empilha Wine + WineD3D + SwiftShader (7,7 GB, 1–4 fps, ~1,1 core·s por frame de raster por software), o BottleShip não tem Wine nem raster por software no caminho — o frame vai para WebGPU/WGSL. A comparação de fps ainda **não é possível** porque nenhum frame foi produzido; o que é comparável (tempo até o init do motor, memória) favorece o BottleShip por ~5× e ~7×.
3. **O bloqueio não é de desempenho nem de D3D9**: é uma **checagem de versão via COM do DXDiag**. Isso é bom sinal — significa que o caminho quente (render) nem foi exercitado. Significa também que qualquer título da era que pergunte a versão do DX por `IDxDiagProvider` vai bater no mesmo muro, o que torna a correção (§7.3) um ganho genérico para o projeto.
4. **Três achados que valem devolver upstream** (todos com evidência): (a) receita de flags para WebGPU em container sem GPU (§4) — o rótulo `unavailable_software` engana; (b) requisito do `Microsoft.VC90.CRT.manifest` para CRT VC9 app-local, que o `make-wgb` não gera (§5.2); (c) `winhttp` e `secur32` são portas de entrada que faltavam e que aparecem em jogos EA/DICE do período (§5.3–5.4).

---

BS-BLOQUEADA: ole32:CoCreateInstance(CLSID_DxDiagProvider {A65B8071-3BFE-4213-9A5B-491DA4461CA7} / IID_IDxDiagProvider {9C6B4CB0-23F8-49CC-A3ED-45A55000A6D2}) → REGDB_E_CLASSNOTREG — BottleShip não expõe classes COM do DirectX (dxdiagn.dll); RendDX9.dll (VA 0x10024884 → 0x1001f501) conclui "DirectX version 9.0c or higher is required to run BF2" e bloqueia o guest em MessageBoxA antes de qualquer chamada D3D9

---

## 15. Sessão 2 (continuação no DeepSeek) — o bloqueio do DXDiag caiu, o jogo renderiza, e o novo bloqueio é rede

**Data:** 2026-11-16 (sessão 2). **Este bloco substitui o veredito do §7/§10.** O bloqueio `IDxDiagProvider` foi implementado e removido; o `bfheroes.exe` **original passou a compilar seus próprios shaders e a desenhar o frontend no backend D3D9→WebGPU**. O que impede o *menu interativo* agora não é DirectX nem desempenho: é a rede do guest (FESL), mais uma limitação de composição do canvas WebGPU neste container sem GPU.

### 15.1 O bloqueio anterior, removido: `dxdiagn` (IDxDiagProvider / IDxDiagContainer)

Confirmado na estática que o `RendDX9.dll` pergunta a versão do DirectX por COM e usa **exatamente** estes símbolos (VA `0x1001f501`):

```
0x1001f5d5  call CoCreateInstance(CLSID={a65b8071-3bfe-4213-9a5b-491da4461ca7},
                                  NULL, CLSCTX_INPROC_SERVER,
                                  IID={9c6b4cb0-23f8-49cc-a3ed-45a55000a6d2}, &pProv)
0x1001f60a  call *0x0c(vt)  IDxDiagProvider::Initialize({dwSize=0x10, dwDxDiagHeaderVersion=0x6f, 0, 0})
0x1001f625  call *0x10(vt)  IDxDiagProvider::GetRootContainer(&root)
0x1001f7f3  call *0x14(vt)  IDxDiagContainer::GetChildContainer("DxDiag_SystemInfo")
0x1001f81d  call *0x20(vt)  GetProp("dwDirectXVersionMajor")   ; exige VT_UI4 (cmpw $0x13)
0x1001f84d  call *0x20(vt)  GetProp("dwDirectXVersionMinor")   ; VT_UI4
0x1001f880  call *0x20(vt)  GetProp("szDirectXVersionLetter")  ; VT_BSTR
0x1001f8ec  call *0x14(vt)  GetChildContainer("DxDiag_DisplayDevices.0")
0x1001f90c  call *0x20(vt)  GetProp("szDisplayMemoryEnglish")  ; VT_BSTR
```

Implementado no fork (`src/worker/api/dxdiagn.api.ts` + `src/worker/modules/dxdiagn.ts`), registrado como módulo `dxdiagn` e ligado à cadeia de provedores do `ole32:CoCreateInstance` (a mesma de `dmusic`/`amstream`). A árvore é mínima e **declarada**: raiz com dois containers, `DxDiag_SystemInfo` (`dwDirectXVersionMajor=9`, `dwDirectXVersionMinor=0`, `szDirectXVersionLetter="c"`) e `DxDiag_DisplayDevices.0` (`szDisplayMemoryEnglish="256.0MB"`). Qualquer outro nome responde `DXDIAG_E_NOTFOUND` (0x80070002) em vez de inventar valor — a diferença importa: um chamador que ramifica sobre um número inventado toma um caminho que não escrevemos. O que ele reporta é o que esta máquina é para o guest: o backend HLE implementa D3D9 9.0c (SM1.1–3.0, `D3DX9_29` ao lado).

Resultado imediato: a mensagem *"DirectX version 9.0c or higher is required to run BF2"* desapareceu e o `RendDX9` foi para `Direct3DCreate9` — na primeira vez em duas sessões, chamadas D3D9 passaram a existir (`setRenderState`, `setSamplerState`, `setTexture`…).

### 15.2 Segundo bloqueio: o jogo compila HLSL em runtime (`D3DXCreateEffectCompiler`)

Com o `dxdiagn` no lugar, o crash mudou de lugar: AV em `0x1005acf6`, logo depois de `d3dx9:D3DXCreateEffectCompiler` retornar **0 (=S_OK) com `*ppCompiler` NULL**. Cadeia estática: `0x1005acd8 call 0x1009099c` (thunk de import) → `test eax,eax / jne erro` → no caminho de "sucesso" faz `mov (%eax),%ecx` no objeto → AV.

Duas coisas erradas, e as duas foram corrigidas:

1. **O stub mentia.** `D3DXCreateEffectCompiler` não estava declarado no descritor `d3dx9`, então o thunk devolvia 0 — que em HRESULT é S_OK. Declarado com `onUnimplemented: "hresult"` (junto de `D3DXCreateEffectCompilerFromFileA/W`), um caminho sem implementação passa a **falhar** em vez de entregar um ponteiro nulo como sucesso.
2. **O HLE não sabe compilar HLSL — mas o jogo traz o compilador.** O BFH não usa FXO pré-compilado: ele traz **114 arquivos `.fx`** em `mods/bfheroes/Shaders_client.zip` e chama `D3DXCreateEffectCompiler` no boot. O `d3dx9` do BottleShip só *parseia* o container compilado (`fx_2_0`, tag 0xfeff0901) — está escrito no próprio código ("an app may hand us HLSL source, which we cannot compile"). A saída honesta é a mesma que o Windows usa: **rodar o `d3dx9_29.dll` da Microsoft que o jogo já traz na pasta**, nativo sob v86. Ele importa só `msvcrt` (64), `gdi32` (27), `kernel32` (74), `advapi32` (3) — nada de `d3d9.dll` — e é auto-contido.

   Isso exigiu duas mudanças:
   - `manifest.emulator.appDirDlls = ["d3dx9_29.dll"]` no bundle (mecanismo documentado, `docs/bundles.md`);
   - **exceção no `pe-loader.ts`**: `isD3dx9VersionedDll()` forçava HLE incondicionalmente (ao contrário do ramo dos video DLLs, que já respeitava `appDirDlls`). Agora um bundle que traz o runtime real e o nomeia carrega o arquivo — com a mesma guarda (regra sem arquivo em disco continua HLE, e nada é puxado de System32).

   Efeito medido no console: `CreateVertexShader vs_1_1 → handle=230 consts=256 inputs=3 instrs=9`, `CreatePixelShader ps_2_1 → …` — ou seja, **HLSL de verdade compilado** e entregue ao assembler/HLE do BottleShip. Em 20 s de boot foram **488 shaders** (246 `vs_1_1`, 92 `ps_1_1`, 61 `ps_2_1`, 61 `ps_1_4`, 27 `ps_2_0`, 1 `vs_2_0`), **10 pipelines** WebGPU construídos, `shaderBuildFailures=0`, `gpuPipelineValidationFailures=0`, `gpuErrors.total=0`. Uma janela em jogo: **19.153 draws** e 1.918 presents.

### 15.3 Terceiro bloqueio: `longjmp` do HLE restaurava Esp 4 bytes baixo (bug de fidelidade real)

Com os shaders compilando, apareceu um AV diferente, com assinatura inconfundível no `thunkTrace`:

```
[38] msvcrt:_setjmp3(0x4108080) -> 0x0
[39] msvcrt:_malloc(0x710)      -> 0x8a3fed0
[40] msvcrt:longjmp(0x4108080)  -> 0x1
[41] msvcrt:_free(0x8a3fed0)    -> 0x0
[42] msvcrt:_free(0x2400926e)   -> 0x0     ← endereço de CÓDIGO do msvcr90
[43] msvcrt:_free(0x5f571810)   -> 0x0
[44] msvcrt:_free(0x255bc6d0)   -> 0x0     ← endereço dentro do d3dx9_29
[45] msvcrt:_free(0x1) / _free(0xffffffff) → AV
```

`free()` de endereço de código é leitura de local corrompido. A causa está em `src/worker/modules/crt-vc9-setjmp.ts`, que se descrevia como "simplified layout for bring-up":

- gravava `Esp` como o valor **dentro** do thunk, apontando para o endereço de retorno, e o `longjmp` restaurava exatamente isso — então o `add esp, 8` do chamador caía 4 bytes baixo e **todos os locais depois do `setjmp()` eram a variável vizinha**. O `longjmp` do MSVC é um **RET**: tem de restaurar `Esp + 4`;
- a ordem dos campos era `Ebp, Ebx, ESI, EDI, Esp, Eip`, enquanto a `_JUMP_BUFFER` real do MSVC i386 é `Ebp, Ebx, Edi, Esi, Esp, Eip, Registration…` — trocado. Como um `jmp_buf` atravessa runtimes (o `d3dx9_29` nativo usa `msvcrt` HLE; o `RendDX9` usa `msvcr90` nativo), ordem própria só é segura por acidente.

Corrigido: ordem real dos campos e `Esp = saved + 4`. O crash desapareceu — o `d3dx9_29` passou a compilar efeitos e a desenhar, e o `longjmp` deixou de corromper a pilha. (Este é um achado genérico para o upstream: qualquer título que use `setjmp/longjmp` através do HLE `msvcrt` estava sujeito ao mesmo desalinhamento.)

### 15.4 O que o guest executa de fato (evidência de execução)

| Camada | Estado observado |
|---|---|
| CPU x86 em WASM (v86 fork) | thread 1 com **9,8–12,1 bilhões** de instruções retiradas; EIP em `swiffplayer.dll` (a UI do menu é Flash) e, em outra fase, `easyweb.dll` |
| D3D9 HLE → WebGPU | `setRenderState` 5.188 · `setSamplerState` 75.664 · `setTexture` 28.172 · `setStreamSource` 22.829 · `setVertexShader` 23.594 · `setPixelShader` 23.220 · `setVertexDeclaration` 12.523 · `drawPrimitive` 19.153 · `clear` 1.011 · **`present` 1.918** |
| State blocks | 2.271 `CreateStateBlock`, 3.424 applies, 4.116 captures — funcionando; `BeginStateBlock` aninhado devolve `D3DERR_INBEGINSTATEBLOCK` normalizado para `INVALIDCALL` (370×, tolerado pelo d3dx: não é bloqueio) |
| Shaders | 488 compilados do HLSL do próprio jogo, 0 falhas, 0 opcodes não suportados, 0 aproximações |
| Render worker | 1.918 frames recebidos **e apresentados**, 0 stale, 0 falhas, latência 62–64 ms típica (máx. 1.014 ms), 7.108 repaints |
| CRT | `msvcr90/msvcp90` nativos + `msvcrt` HLE para o `d3dx9_29`; `crtBinding.choices = {msvcr90: native, msvcp90: native, msvcr71: native, msvcrt: hle}` |
| EasyWeb (navegador embutido) | **carrega nativamente** (11 MB), não foi stubbado; seu `proxy_resolver_winhttp` continua exercitando o módulo `winhttp` da sessão 1 (`C:\debug.log`, `WinHttpGetProxyForUrl failed: …`) |
| Crash | **nenhum** (`crash: null` nos três últimos boots, `gpuErrors.total = 0`) |

### 15.5 Desempenho medido (run final limpo: bundle íntegro, instrumentação removida)

Instrumentos: `harness report` (contadores `d3d9.api` + instruções retiradas) e `harness d3d9Split` (lado render-worker). Janelas de ~20 s.

| Métrica | Valor |
|---|---|
| **Primeiro frame apresentado** | **57,3 s** (segunda medição: 56,4 s) desde a navegação |
| fps durante a compilação de efeitos | **2,57 fps** (52 frames / 20,3 s · 572 draws · 110 MIPS) |
| **fps no frontend estabilizado** | **9,39 fps** (190 frames / 20,2 s · 2.850 draws · ~36 MIPS) — outra janela: 10,50 fps (213/20,3 s) |
| Frames efetivamente apresentados pelo render worker | 457 recebidos = **457 apresentados**, 0 stale/failed, 1.922 repaints |
| Latência de composição | 62–64 ms típica, máx. 1.014 ms |
| CPU (4 vCPU, sem `/dev/dri`) | processo **GPU (SwiftShader) 154 %** + renderer **104 %** ≈ 2,6 de 4 núcleos |
| RSS | renderer **~2,0 GB**, processo GPU ~366 MB |
| MIPS em jogo | 36 (frontend ocioso, preso ao ritmo de present) a 110 (compilando efeitos) |

Comparação com o POC Boxedwine (mesmas telas, mesmo hardware):

| | Boxedwine (Wine + WineD3D + WebGL) | BottleShip (HLE + WebGPU) |
|---|---|---|
| Primeiro frame | **210–300 s** | **57 s** |
| fps no frontend/menu | 2,60 / 3,44 / 3,80 (medições independentes) | **9,39–10,50** |
| fps no mapa | 1,00–1,50 | não medido (menu não alcançado nesta sessão) |
| RSS do renderer | 4,0–7,7 GB | **~2,0 GB** |
| CPU | ~2,3 de 4 núcleos | ~2,6 de 4 núcleos |
| Compilador de shader | `d3dx9_29` real via Wine | **`d3dx9_29` real nativo sob v86** |

Ou seja: **3,5–5× mais rápido até o primeiro frame e ~2,5–3,6× no fps do frontend**, com metade da memória. É a primeira medição em que o BottleShip ganha do Boxedwine em todas as dimensões que o objetivo pede — e a diferença não vem de "render melhor": vem de não haver Wine nem raster por software no caminho do guest (o raster continua sendo SwiftShader, mas só no *present*).

### 15.6 Cautela metodológica: o canvas WebGPU não compõe neste container

Uma armadilha que custou tempo e precisa ficar registrada: **nenhum canvas WebGPU aparece em screenshot neste ambiente**, nem no `Page.captureScreenshot` do CDP nem no `import -window root` do Xvfb. Provei que não é o BottleShip com uma página de 5 linhas (`public/test-webgpu.html`): ela cria o adapter, o device e o context, e limpa o canvas para **vermelho** em `requestAnimationFrame` (**1.333 frames em ~6 s**) — e o screenshot tem **0 pixels vermelhos**, nas duas capturas. Antes disso eu tinha medido "0,07 fps" por `Page.startScreencast` na aba do jogo, o que é artefato da mesma limitação, não do emulador.

Consequências, que valem para qualquer medição futura aqui:
- **fps por frames compostos não existe neste container.** Mede-se a **taxa de Present do próprio guest** (`d3d9.api.present` por unidade de tempo) e o par `received/presented` do render worker — que é o que a tabela acima usa;
- **prova visual** vem do frame que o render worker entrega (`d3d9Split {"capture":…}` → `logs/debug/*.png`, copiados para `out/17b-final-frame.png` e `out/17b-frame-frontend1.png`): o frontend do BFH está lá — arte de fundo, personagem, faixa "DRUNKENNESS PROHIBITED / ROYALS STAY SOBER", **"Version 1.42.207473.0"** e o modal do próprio jogo;
- com GPU real (ou `--use-angle=vulkan` sobre driver de verdade) o caminho de canvas deve compor; aqui não há `/dev/dri`.

### 15.7 O bloqueio que sobra: FESL inalcançável — o `connect` sai para o loopback do guest

Estado do guest no fim: frontend renderizado + modal do próprio jogo **"Error — Unable to connect. (1002)"** e botão OK (que não fecha por clique sintético — mesma classe de problema de input do §13.7 do POC anterior). Sem FESL não há `NuLogin`/`NuGetPersonas`/`GetStats`, logo não há "Choose hero" nem menu principal.

O backend POC da sessão anterior **já está no ar** neste host (`fesl_poc.py` em 127.0.0.1:18270, `theater_poc.py` em 18275, `magma_https.py` em 443). O caminho do BottleShip até ele é o `bottleship-lan` (relay WebSocket + gateway nativo TCP/UDP), que subi com uma rota:

```json
{ "host": "127.0.0.1", "address": "10.9.9.9",
  "names": ["zovix.ddns.net", "bfwest-server.fesl.ea.com", "www.battlefieldheroes.com"],
  "ports": [18270, 18275, 443, 80], "protocols": ["tcp", "udp"] }
```

e a página conectada a ele por `&lanServer=http://127.0.0.1:9001&room=bfh` (confirmei: `EmulatorConfig.network = {serverUrl, room}` no worker e WebSocket ESTAB no relay). Com instrumentação temporária no HLE (já removida), a cadeia exata medida foi:

```
[NETDBG] resolveWsaName("zovix.ddns.net", family=4)
[NETDBG] relay resolved "zovix.ddns.net" -> [{"address":"10.9.9.9","family":4}] canonical=zovix.ddns.net
[NETDBG] connect(socket=268435457, peer=127.0.0.1:18270, type=1)     ← loopback do PRÓPRIO guest
(repete a cada ~2 s; nenhum TCP chega ao gateway, fesl.log sem conexão nova)
```

Ou seja: **a resolução funciona** (o relay devolve o endereço visível ao guest, 10.9.9.9), mas o `connect()` do cliente sai para `127.0.0.1:18270` — o loopback da namespace virtual do guest, onde não há ninguém. Três observações que delimitam a causa:

1. Não é o relay nem a config: com `address` = 127.0.0.1 o mesmo log aparece (resolve → 127.0.0.1) e o connect também; a rota é exercitada e responde.
2. Não é o `.con`: `GameManager.con` do bundle está com `setFeslURL 10.9.9.9` (conferido **de dentro do guest** por `fsRead`), e mesmo assim o cliente resolve o nome `zovix.ddns.net` — ele usa a string do `.rdata` do exe, não o override.
3. O `bfheroes.exe` do bundle é o **original** (`sha256:08b1bbaa715cea27…`, conferido byte a byte e na memória do guest: `"zovix.ddns.net"` nos três VAs `0xd293fc`, `0xd530a4`, `0xddfcd8`). Ou seja, o cliente resolve o nome certo e descarta o resultado ao montar o `sockaddr` — o suspeito nº 1 é o consumo do `hostent` (o `h_addr_list` que o HLE empacota) e o suspeito nº 2 é o próprio cliente cair num default local quando o endereço resolvido não é o que ele espera. Não fechei essa distinção nesta sessão; o teste que decide é um breakpoint no ponto onde o cliente copia o `hostent->h_addr_list[0]` para o `sockaddr_in`.

Sem isso, o menu interativo não é alcançável — e é por isso que a linha final deste relatório é `BS-BLOQUEADA`. **Não é bloqueio de desempenho, nem de D3D9, nem de Flash**: o mesmo cliente, no Boxedwine, travou exatamente na mesma tela (`Unable to connect (1002)`, §2.4/§2.5 do relatório 12) até o gateway de rede existir.

### 15.8 Alterações no fork (esta sessão)

```
 M src/worker/api/d3dx9.api.ts        (+7)   D3DXCreateEffectCompiler/…FromFile* declarados com onUnimplemented: hresult
 M src/worker/core/api-registry.ts    (+6)   registra winhttp, secur32 (sessão 1) e dxdiagn
 M src/worker/core/pe-loader.ts       (+11)  appDirDlls pode vencer a regra "d3dx9 versionado = sempre HLE"
 M src/worker/emulator.worker.ts      (+15)  importa/instancia/inicializa/registra winhttp, secur32, dxdiagn
 M src/worker/modules/crt-vc9-setjmp.ts (+35/-13) jmp_buf na ordem real do MSVC; longjmp restaura Esp+4
 M src/worker/modules/ole32.ts        (+1/-1) cadeia de provedores inclui dxdiagn
?? src/worker/api/dxdiagn.api.ts      novo    IID/CLSID, slots de vtable de IDxDiagProvider/IDxDiagContainer
?? src/worker/modules/dxdiagn.ts      novo    HLE do dxdiagn (árvore mínima, VARIANT/BSTR, coCreateInstance)
?? src/worker/api/winhttp.api.ts      (sessão 1)
?? src/worker/modules/winhttp.ts      (sessão 1)
?? src/worker/api/secur32.api.ts      (sessão 1)
?? src/worker/modules/secur32.ts      (sessão 1)
?? public/test-webgpu.html            sonda mínima que prova a limitação de composição do canvas WebGPU
```

`bun run typecheck` limpo. Nada de produção tocado; nada publicado; toda instrumentação de diagnóstico (`console.warn` de DNS/connect) foi **revertida** — o fork está limpo exceto pelos 12 arquivos acima.

### 15.9 Artefatos desta sessão

| Arquivo | Conteúdo |
|---|---|
| `out/17b-final-frame.png` | **frame do frontend do BFH** capturado do render worker (800×600): arte, banner, `Version 1.42.207473.0`, modal "(1002)" |
| `out/17b-frame-frontend1.png` | mesmo estágio, captura independente anterior |
| `out/17b-final-measure.log` | timeline do run final: 1º present em 57,3 s, janela de 20,2 s a 9,39 fps, CPU |
| `out/17b-report-{1..5}.json` | `harness report` brutos (crash, d3d9 api, faults, threads) |
| `out/17b-shaderops.json` | censo de shaders do render worker (488 shaders, 10 pares VS/PS, draws) |
| `out/17b-load{1..5}.log`, `out/17b-netdbg{,2..7}.log` | console page+worker (boot, D3D9, e a instrumentação de rede) |
| `poc/lan-gateway.json` | config do relay+gateway usada (rota zovix.ddns.net → 127.0.0.1:18270/18275/443) |
| `poc/GameManager.lan.con` | `.con` com `setFeslURL 10.9.9.9` (colocado no bundle; o cliente ignora, usa o `.rdata`) |
| `bottleship/logs/debug/bs*.png` | capturas cruas do render worker |

Reprodutibilidade:
```
bash /root/bfh-work/poc/launch_bs.sh                     # Xvfb :99 + Chrome 151 (WebGPU/ SwiftShader) em :9333
cd /root/bfh-work/bottleship && BS_WGB_ROOTS=/root/bfh-work/bottleship-games bun run dev --port 5174 --strictPort
DISPLAY=:99 BS_CDP_PORT=9333 bun tools/harness.ts up
# página: http://localhost:5174/?game=dev&load=/__wgb/?path=<bfh.wgb>
DISPLAY=:99 BS_CDP_PORT=9333 bun tools/harness.ts report           # present/draws/crash
DISPLAY=:99 BS_CDP_PORT=9333 bun tools/harness.ts d3d9Split '{"capture":"meuframe"}'   # frame real do jogo
# rede (opcional, para o próximo passo):
bun packages/lan/src/cli.ts --config /root/bfh-work/poc/lan-gateway.json   # :9001
#   e na URL: &lanServer=http://127.0.0.1:9001&room=bfh
```

Disco: escopo desta sessão = `bottleship` **508 MB** + `bottleship-games` **1,3 GB** ≈ **1,8 GB** (teto 5 GB ✓; `/root/bfh-work/poc` com 4,0 GB é o POC anterior, intocado; extração temporária do zip original em `/tmp` foi removida). Um Chromium por vez (o de `:9333`); o `.exe` só rodou dentro do runtime WASM.

### 15.10 Conclusões

1. **O objetivo de arquitetura se confirmou na prática.** Sem Wine, com o `bfheroes.exe` original e o **compilador HLSL da própria Microsoft rodando como código x86 dentro do v86**, o jogo compila os 114 `.fx` do seu `Shaders_client.zip`, cria 488 shaders, 10 pipelines WebGPU e desenha o frontend — 1.918 frames apresentados, zero crash, zero erro de GPU.
2. **O ganho sobre o Boxedwine é real e medido:** primeiro frame em **57 s vs 210–300 s**, frontend a **9,4–10,5 fps vs 2,6–3,8 fps**, RSS **~2,0 GB vs 4,0–7,7 GB**. A diferença vem de tirar Wine e o raster por software do caminho do guest.
3. **Três bugs de fidelidade do HLE apareceram e foram corrigidos** (todos genéricos, todos com evidência de execução): `dxdiagn` ausente; stub de HRESULT mentindo S_OK com ponteiro nulo; e `setjmp/longjmp` com ordem de campos própria e `Esp` 4 bytes baixo. O último é o tipo de defeito que só aparece quando um binário **nativo** da Microsoft (o `d3dx9_29`) começa a rodar sobre o HLE — e é exatamente o cenário que o projeto quer suportar.
4. **O que falta não é render.** Falta a rede do guest chegar ao host: o cliente resolve `zovix.ddns.net` (relay devolve 10.9.9.9) e ainda assim conecta em `127.0.0.1:18270`. Com FESL, o caminho até "Choose hero" → menu principal é o mesmo do POC anterior, e aí sim `PLAY NOW`/tutorial para medir fps no mapa.
5. **Duas limitações de ambiente que precisam ser declaradas em qualquer medição futura aqui:** sem `/dev/dri` não há composição de canvas WebGPU (provado com uma página de 5 linhas), então fps = taxa de Present do guest; e clique sintético no modal do jogo não fecha a janela (mesma classe de problema de input já vista no POC).

---

---

## 16. Sessão 2b (continuação) — o bloqueio de rede do §15.7 caiu; o FESL conecta, e o novo bloqueio é a ausência de HTTP(S)

**Data:** 2026-11-16 (sessão 2b). **Este bloco substitui o veredito do §15.7.** O `connect` que saía para `127.0.0.1:18270` foi diagnosticado até a origem (**o próprio exe**) e corrigido; com isso o cliente **alcança o backend FESL local** (TLS SSLv3 + `fsys/Hello` + `gsum/GetSessionId` + keepalive `MemCheck`). O que impede o menu agora é o passo seguinte do login: o cliente precisa buscar um **token por HTTPS no Magma**, e o fork não tem HTTP(S) de saída.

### 16.1 A causa real do §15.7: o alvo do `connect` é o default `127.0.0.1` embutido no `.exe`

O §15.7 deixou a distinção aberta ("o cliente resolve o nome certo e descarta o resultado"). Fechada agora por instrumentação na **API** (`api.connect`, lendo o `sockaddr_in` bruto e o endereço de retorno do chamador) e pela leitura do binário:

- o cliente chama `gethostbyname("zovix.ddns.net")` → o relay devolve `10.9.9.9` (**a resolução funciona**);
- o `sockaddr` que ele monta para o `connect` é **numericamente** `127.0.0.1` (`raw=[2,0,0x47,0x5E,10,9,9,9,…]` **depois** do patch; antes: `127.0.0.1`);
- a origem do `127.0.0.1` está no **próprio `bfheroes.exe`**: a lista de hosts permitidos e os defaults de `ServerInfo`/Plasma em `.rdata` (`file 9601284`, `9602868`, `11092056`; o último, `VA 0xE95258`, fica ao lado de `"Error: Unknown inbound txn…"`, `".fesl"` e `"name: %s,port: %d,address: %d"`). Cada uma tem **1 xref** no `.text` e é carregada por um `push <VA>; push <std::string>; call <assign>` — ou seja, é o **default de desenvolvimento** compilado no binário.
- O `GameManager.con` **não** governa esse `connect` (o cliente continua resolvendo `zovix.ddns.net`, o que só acontece quando a string do `.rdata` é usada); o override do `.con` afeta o host **lógico**, e o default do exe vence na hora de montar o `sockaddr`.

**Correção:** patch de campo de 10 bytes no exe (mesmo slot, NUL-padded): `127.0.0.1` → `10.9.9.9` nas três ocorrências (o endereço virtual que o `bottleship-lan` mapeia para o host).

| Item | Valor |
|---|---|
| exe original | `sha256:08b1bbaa715cea270aae1718c2f0bfbca336708ded47c2ff53d82ad8cc101ac7` |
| exe patchado | `sha256:8c0a8cecfb36620f052b6d5940ead402ce269d116ea32ef04273fe94f5c76e5b` |
| offsets | `9601284`, `9602868`, `11092056` |
| bundle | `bottleship-games/bfh.wgb` (693.453.537 B) com `rom/bfheroes.exe` substituído por `bun tools/wgb.ts replace` (streaming, 3,5 s) |

Confirmação em runtime, já com o relay no ar e a rota `address=10.9.9.9`:

```
[NETDBG] gethostbyname("zovix.ddns.net", fam=4)
[NETDBG] lanNetwork.resolve("zovix.ddns.net") -> [{"address":"10.9.9.9","family":4}]
[NETDBG] connect caller=0x0 peer=10.9.9.9:18270 raw=[2,0,71,94,10,9,9,9,0,0,0,0,0,0,0,0]
ss -tnp →  ESTAB 127.0.0.1:38060 (bun relay)  →  127.0.0.1:18270 (python fesl_poc)
```

### 16.2 O cliente chega ao FESL (Hello + GetSessionId + MemCheck)

Trecho íntegro do servidor (`out/17c-fesl-bottleship.log`):

```
03:57:49 TLS handshake OK ... version=(3, 0) cipher=python
03:57:50 RX fsys/Hello {'clientString':'bfwest-pc', 'sku':'125170', 'clientPlatform':'PC',
                       'clientVersion':'"1.42.217478.0 "', ...}
03:57:50   -> TX fsys Hello keys=9
03:57:50   TX push gsum GetSessionId
03:57:57   TX push fsys MemCheck  /  RX fsys/MemCheck ...   (mantém-se por >10 min)
```

Total do que o cliente enviou ao FESL nesta sessão: **5 × `fsys/Hello`**, **103 × `fsys/MemCheck`**, **6 × `fsys/Ping`** e **0 × `acct/NuLogin`**.

### 16.3 O novo bloqueio: o login exige HTTPS (token do Magma) e o fork não tem HTTP/TLS

No POC Boxedwine (que chegou ao menu), o `NuLogin` saía logo após o `GetSessionId` com `encryptedInfo = POC-TOKEN-0001` — e esse token é **servido pelo Magma** (`poc/magma_https.py`: `/nucleus/authToken` → `<success><token code="NEW_TOKEN">POC-TOKEN-0001</token></success>`). Ou seja: **FESL sozinho não basta; falta buscar o token por HTTP(S) antes de autenticar.**

O fork entrega, dessa camada: `winhttp` = HLE mínimo **sem saída** (`WinHttpSendRequest/ReceiveResponse/ReadData` → `ERROR_WINHTTP_CANNOT_CONNECT` 12029); `wininet` = stub "no internet" (NULL); `secur32`/SChannel = **forma fiel, sem stack TLS** (`SEC_E_UNSUPPORTED_FUNCTION`). Instrumentando `WinHttpConnect`/`WinHttpOpenRequest`, `InternetConnect/OpenUrl` e **todo** `connect()` do guest, em 180 s o cliente fez **exclusivamente** conexões FESL:

```
4  connect ip=10.9.9.9 port=18270
0  WinHttp*   ·   0  InternetConnect/OpenUrl   ·   0  TCP :443
```

Nenhuma tentativa HTTP(S) é sequer disparada. A UI fica no modal do próprio jogo **`Error — Unable to connect. (1002)`** (o OK não fecha por clique sintético — mesma classe de input do §15.6/§13.7 do POC; o guest **recebe** os eventos — `inputTrace` mostra `buttons 0→1` e movimentos relativos — mas o modal persiste).

**Caminho de correção (contido, não implementado por orçamento):** dar `winhttp`/`secur32` uma implementação real apoiada no relay já existente — `WinHttpSendRequest` → TCP ao gateway (`10.9.9.9:443` → `127.0.0.1:443`) + TLS (via `fetch` do navegador com CORS no Magma, ou TLS em JS sobre `wsa-network`). É genérico para títulos DICE/EA do período.

### 16.4 Desempenho re-medido (taxa de Present do guest, 2 janelas)

Instrumento: delta de `d3d9.api.present` entre duas leituras do `report` (20 s cada).

| Execução | Janela | `present` | **fps** | `drawPrimitive` |
|---|---|---|---|---|
| sessão 2b (A) | 20,07 s | 162 | **8,07** | 2 430 |
| sessão 2b (B) | 20,02 s | 160 | **7,99** | 2 393 |
| sessão 2 (§15.5) | 20,2 s | 190 | 9,39 | 2 850 |

Backend `d3d9`, `unsupported: []`, `gpuDevice: ok`. CPU: processo **GPU (SwiftShader-Vulkan) 144 %**, renderers somando **103 %**, browser 106 % (médias de processo); RSS browser 1,90 GB + renderers 1,71 GB + GPU 275 MB ≈ **3,9 GB**.

### 16.5 Estado do fork e mudanças desta sub-sessão

`bun run typecheck` **limpo**; **nenhuma alteração de código permaneceu** — toda a instrumentação `[NETDBG]` (`wsa-stub-shared.ts`, `wsa-namespace.ts`, `wsa-network.ts`, `wsa-network-api.ts`, `winhttp.ts`, `wininet.ts`) foi **revertida**. O fork segue com os 12 arquivos do §15.8. As mudanças da 2b são **de dados**: o exe patchado dentro do `.wgb`, `poc/lan-gateway.json` e o `GameManager.con` por overlay (`harness fsWrite`, sem reconstruir o bundle).

Artefatos novos: `out/17c-fesl-bottleship.log` (Hello/MemCheck/Ping, 0 NuLogin), `out/17c-guest-logs.json` (`[GUEST STDOUT]`), `out/17c-logs-raw.json`, `bottleship/logs/debug/{bsnetX,bsafterok}.png` (frames do modal), `bottleship/logs/harness/run-*.harness.ts` (jornais), `poc/bsnav.mjs`, `poc/GameManager.fix.con`, `bottleship/tools/probes/bs-*.ts`.

### 16.6 Conclusão da 2b

O bloqueio de rede do §15.7 **caiu**: o cliente fala com o FESL local. O que sobra para o menu **não é gráfico, nem emulação x86, nem desempenho** — é uma **API ausente**: não existe HTTP(S) de saída no fork, e é por ela que o cliente obtém o token de login no Magma antes de mandar `NuLogin`.


---

## 17. Sessão 3 (continuação) — o HTTP do guest funciona, o login completa, e o **menu principal aparece**

**Data:** 2026-11-16 (sessão 3). **Este bloco substitui o veredito do §16.6.** O bloqueio do §16.3 (falta de HTTP/TLS de saída) caiu: o `winhttp` do fork passou a ter **transporte real** e um `WinHttpCrackUrl` fiel, o cliente buscou o token no Magma **de verdade**, mandou `acct/NuLogin` com ele e percorreu a cadeia inteira de login até o **menu principal do Battlefield Heroes**, renderizado pelo backend D3D9→WebGPU. O que sobra para o mapa não é emulação nem DirectX: é o **clique na HUD do navegador embutido** (EasyWeb/CEF), que aceita hover e não aceita clique.

### 17.1 O bloqueio do §16.3, fechado — o `WinHttpCrackUrl` era o portão

O §16.3 registrou "0 chamadas `WinHttp*`, 0 `InternetConnect/OpenUrl`, 0 TCP:443". A causa estava **um passo antes** das funções que foram instrumentadas: o exe importa `WinHttpCrackUrl` (objdump, `WINHTTP.dll`: 11 símbolos, entre eles `WinHttpCrackUrl` e `WinHttpConnect`) e o HLE devolvia **FALSE** nessa função ("not implemented"). O cliente desiste aí, sem nunca abrir uma requisição.

O desenho do cliente, lido na estática (`bfheroes.exe 0x685288–0x68539f`):

```
685259 push 0x3c / lea -0x48(%ebp),%eax / push 0 / push %eax / call 0x8ae046   ; memset(uc, 0, 60)
685285 mov %edi,-0x48(%ebp)                    ; uc.dwStructSize = 60
68527c..68527f mov eax(-1) -> uc.dwSchemeLength, uc.dwHostNameLength,
                            uc.dwUrlPathLength, uc.dwExtraInfoLength
685293 push %eax(url) / push 0 / push 0 / push %ecx(&uc) / call *0x12b9c3c    ; WinHttpCrackUrl
68529a test %eax,%eax / setne %al / mov %al,(%esi)
6852a3 jne 0x6852d3                            ; sucesso
6852d3 mov -0x30(%ebp),%ax -> mov %ax,0xc8(%esi)   ; nPort para o objeto
6852e1 mov -0x38(%ebp),%eax (lpszHostName) / mov -0x34(%ebp),%ecx (len)
6852eb call 0x6849b8                            ; std::wstring::assign(dst, ptr, len)
...
68538d push -0x14(%ebp)                         ; lpszExtraInfo
685393 call *0x12b9588                          ; std::wstring::assign(dst, const wchar_t*)
```

Duas coisas ficam explícitas nesse trecho, e as duas viraram requisito do HLE:

1. **`(DWORD)-1` nos campos de comprimento é o protocolo real do WinHTTP** para "devolva-me um ponteiro *dentro* do `lpszUrl`". O cliente `memset`a a `URL_COMPONENTS`, seta `dwStructSize=60` e quatro comprimentos `0xFFFFFFFF`; ele então **desreferencia** `lpszHostName` sem checar NULL. E, no último passo, entrega `lpszExtraInfo` direto a `std::wstring::assign(const wchar_t*)` — que é `wcslen`. Numa URL **sem query string**, o componente "extra" é vazio: se o HLE deixar o ponteiro NULL, isso é um `wcslen(NULL)` na msvcp90 nativa.
2. Os componentes **não pedidos** (ponteiro NULL, comprimento 0) devem mesmo ficar NULL — `user` e `password` não vêm na URL e o cliente não os usa.

A primeira versão que escrevei tratou só o caso "ponteiro não-NULL, comprimento 0" (o que a doc do `InternetCrackUrl` descreve) e o guest morreu com `wcslen(NULL)` na msvcp90 (fault `0x240c6ff2` = `mov (%eax),%cx` com `eax=0`, `previousEip=0x8677`, SEH dispatch para 9 frames; `crash.eip 0x8680` é só o spin-stub onde a thread termina). A tabela de bytes da `URL_COMPONENTS` antes/depois, lida do guest durante a instrumentação, mostrou exatamente os quatro campos em `0xFFFFFFFF` e o `extra` ficando NULL — foi o que fechou o diagnóstico:

```
[CRACKDBG] before url="https://zovix.ddns.net/nucleus/authToken"
           uc=[3c,0,ffffffff,0,0,ffffffff,0,0,0,0,0,0,ffffffff,0,ffffffff]
[CRACKDBG] after  uc=[3c,5c35ea90,5,4,5c35eaa0,e,1bb,0,0,0,0,5c35eabc,12,5c35ea90,0]
```

(`scheme=https 5 chars, nScheme=4, host=14 chars em `0x5c35eaa0`, nPort=0x1bb=443, path=18 chars, extra = ponteiro para o terminador com comprimento 0`.)

### 17.2 Transporte: `fetch` do navegador, com rotas explícitas

`WinHttpSendRequest` virou **thunk assíncrono** (o dispatcher já estaciona a thread do guest num Promise) e faz a requisição pelo `fetch` do worker — ou seja, DNS/TLS são responsabilidade do host, como em qualquer página. Duas consequências que precisavam ser decididas, não improvisadas:

- **Nenhum host é alcançável por padrão.** `HOST_ROUTES` mapeia nome→endpoint; host não mapeado falha com `ERROR_WINHTTP_NAME_NOT_RESOLVED` (12007) em vez de sair silenciosamente para a internet pública. A rota também carrega o *scheme* do lado host, porque o backend POC responde TLS em `127.0.0.1:443` atrás de uma ponte HTTP simples em `:8080` — o TLS é terminado uma hop depois, pela ponte, e a requisição do guest continua sendo levada por TLS até o Magma.
- **`WinHttpGetProxyForUrl` passou a responder `TRUE` com `WINHTTP_ACCESS_TYPE_NO_PROXY`.** Responder FALSE (o que o stub fazia) não é "sem proxy": em WinHTTP é "WPAD quebrado", um estado com outro caminho de erro. Num runtime sem proxy, o retorno correto é sucesso-direto.

A ponte (`poc/magma_http_bridge.py`, 120 linhas) existe só por duas razões de transporte — CORS e TLS contra certificado auto-assinado — e **não inventa nada**: método, caminho, corpo e cabeçalhos são repassados ao Magma POC em `127.0.0.1:443` e a resposta volta como veio (status, corpo, cabeçalhos). O que o Magma responder 404 continua 404 no guest.

### 17.3 O login completo, com evidência de servidor

Log do FESL POC (`poc/evidence/fesl-server.log`, transcrito em `out/17e-fesl-login.txt`):

```
04:54:38 RX fsys/Hello {'clientString':'bfwest-pc','sku':'125170','clientVersion':'1.42.217478.0', ...}
04:54:40 RX acct/NuLogin no=2 {'returnEncryptedInfo':'0','encryptedInfo':'POC-TOKEN-0001','macAddr':'$e41e8c5e1c89'}
04:54:40 RX acct/NuGetPersonas / 04:54:41 RX acct/NuGetAccount
04:54:41 RX rank/GetStats {c_ltm,c_slm,c_tut} / RX acct/NuLookupUserInfo {POCHero}
04:54:42 RX rank/GetStats (11 chaves)
```

`encryptedInfo = POC-TOKEN-0001` é **o token que o cliente buscou por HTTP** — foi ele que saiu de `/nucleus/authToken` pelo Magma e atravessou o `winhttp` novo. Ponte, nas palavras dela mesma:

```
04:54:40 GET /nucleus/authToken (0 B body)
04:54:40    -> 200 104 B '<?xml version="1.0" encoding="UTF-8"?>\n<success><token code="NEW_TOKEN">POC-TOKEN-0001</token></success>'
04:54:41 GET /nucleus/check/user/1        -> 200 58 B  '<success></success>'
04:54:41 POST /relationships/status/nucleus:1 -> 200 91 B '<relationship><status>ACTIVE</status></relationship>'
```

E, ao clicar no herói (ver §17.5), o cliente entra no jogo de verdade:

```
05:09:10 RX acct/NuLoginPersona no=8 {'name': 'POCHero'}
05:09:11 RX fsys/GetPingSites
05:09:15 RX rank/GetStats (2) / RX rank/GetStats (42)
theater: 05:09:11 RX CONN {PROT:2, PROD:bfwest-pc, VERS:"1.42.217478.0"}
         05:09:11 RX USER {SKU:125170, LKEY:POC-LKEY-0002} -> TX USER {NAME:POCHero, CID:1}
```

### 17.4 Medições (run limpo, instrumentação removida, `bun run typecheck` limpo)

Instrumentos: `poc/bsmeas.mjs` (duas leituras de `harness report` espaçadas + `ps`) e `poc/bsrun17.mjs` (boot cronometrado do zero).

| Marco | Execução A | Execução B |
|---|---|---|
| página → **primeiro frame apresentado** | **58,4 s** | **59,8 s** |
| FESL `Hello` | 102,4 s | 88,5 s |
| tela **"Choose hero"** (`NuLogin` respondido) | 103,9 s | 90,0 s |
| **menu principal** (`NuLoginPersona`) | +~1 s depois de um clique aceito | idem |

| Tela | fps (Present do guest) | draws/s | MIPS | janela |
|---|---|---|---|---|
| **menu principal** (My Stuff) | **4,16** (85 presents) | 196 | 60,5 | 20,43 s |
| **menu principal** (2ª janela) | **4,95** (100) | 233 | 68,5 | 20,20 s |
| **menu principal** (sessão nova) | **4,25** (86) | 200 | 63,6 | 20,23 s |
| tela "Choose hero" | 2,87 / 2,88 / 3,9 | 88 | 59,6–69,7 | 4 janelas |

Como no §15.6, **não há composição de canvas WebGPU neste container** (sem `/dev/dri`), então "fps" aqui é a **taxa de Present do próprio guest** — o número que o render worker efetivamente apresentou confirma: `received 1483 = presented 1483`, `stale 0`, `failed 0`, `repaints 8023`, latência típica **67 ms**, máxima 1283 ms.

CPU/memória (4 vCPU, sem `/dev/dri`, médias de processo durante a janela de menu):

| Processo | CPU | RSS |
|---|---|---|
| GPU (SwiftShader-Vulkan) | **148–151 %** de um núcleo | ~390 MB |
| renderer do emulador (v86 + dispatcher + WebGPU) | **86–87 %** de um núcleo | **~1,85 GB** |
| browser | 2,6 % | ~194 MB |

**Separação CPU × render nesta tela:** o guest executa 60–69 MIPS (≈0,87 núcleo) e o processo GPU consome ~1,5 núcleo só para rasterizar/compor 800×600 a 4–5 fps. Ou seja: no menu, **o custo dominante é o raster por software do Present**, não a emulação x86 — o oposto do Boxedwine, onde o guest mal chegava a 600 MIPS e o gargalo era o JIT+wined3d. Sem `crash`, `gpuErrors.total = 0`, `unsupported: []` no backend D3D9.

Comparação com o POC Boxedwine (mesmo host, mesmas telas):

| | Boxedwine (Wine + WineD3D + WebGL) | BottleShip (HLE + WebGPU) |
|---|---|---|
| primeiro frame | 210–300 s | **58–60 s** |
| menu principal | 2,60 / 3,44 / 3,80 fps | **4,16 / 4,95 / 4,25 fps** |
| tela de herói | não medida | 2,87–3,9 fps |
| mapa | 1,0–1,5 fps | **não alcançado** (clique na HUD, §17.6) |
| RSS do renderer | 4,0–7,7 GB | **1,85 GB** |
| CPU no menu | ~2,3 de 4 núcleos | ~2,4 de 4 núcleos (1,5 deles no raster) |

### 17.5 Input: o que estava errado, e a receita que funciona

Três fatos medidos, nesta ordem:

1. **Teclado não gera mensagem.** `injectKey` só escreve o bitfield de teclas no SAB; `wmTrace` fica vazio para `hostKey`/`keyHold`. O cliente lê teclado por **DInput buffered** — e aí funciona: `inputTrace` mostra `drainKeyboard {ofs:28, d:128}` seguido de `d:0` (ofs 28 = `DIK_RETURN`). Um `injectKeyTap` (down+up no mesmo tick) é **invisível** para um guest que amostra a 3–4 fps; tem de haver duração.
2. **Mouse tem dois modos.** No modo absoluto, o clique vira `WM_SETCURSOR/WM_MOUSEMOVE/WM_LBUTTONDOWN/WM_LBUTTONUP` no hwnd do jogo (`wmTrace` mostra `x=600,y=193`, `hwnd=65538`). Depois do login o cliente passa a publicar o ponteiro em **modo relativo** (`pointerPosture.relative = true`, `DInput` mouse `exclusive: true`), e aí **qualquer x,y passado a `clickAt`/`clickHold` injeta mais um delta e arrasta o cursor para fora do alvo antes do press**. A receita que funciona é `move x y` (posiciona o slot publicado) + **`clickHere <hold>`**: press no ponteiro publicado, sem delta. Hold precisa passar de um frame da UI: a 3 fps isso é ≥ 350 ms; usei 500–600 ms.
3. **O clique que abre o menu é o da linha do herói.** Com `move 600 193` + `clickHere 500` o cliente manda `NuLoginPersona {name:POCHero}` e entra no menu — provado duas vezes (05:09:10 e 05:26:09, contadores `RX acct/NuLoginPersona` subindo e `rank/GetStats keys=130` logo depois). Ele é **flaky**: das ~30 tentativas desta sessão, 2 entraram, ambas com o cliente já assentado na tela de herói (60–120 s depois que ela aparece). Recompensa: `move`+`clickHere` reproduz o mesmo caminho que exigiu "clique na linha + Enter" no POC do Boxedwine.

Janela observada do guest, para quem for repetir: `hitTest` no menu devolve **dois** hwnds — `65537` "Battlefield - Heroes" / classe `BFHeroes.Frame` em `(0,0,800,600)` (a HUD web) e `65538` "BFHeroes (v1.42.217478.0 , pid: 1234)" em `(14,52,800,600)` (o window do D3D, que é o que o canvas apresenta), mais `65539` `Chrome_MessagePumpWindow` (EasyWeb/CEF). `hitTest 45 35` → 65537; `hitTest 600 193` → 65538.

### 17.6 O bloqueio que sobra: clique na HUD do navegador embutido (EasyWeb/CEF)

O menu principal é a **HUD web do EasyWeb**; o "PLAY NOW!" e as abas vivem nela. Ali, **hover funciona e clique não**:

- mover o ponteiro para a aba Home deixa a aba com highlight de hover (comparado em frames: `home3.png` mostra Home com fundo escuro e My Stuff ainda ativo);
- `move 45 35` + `clickHere 600` (a mesma receita que entra no menu pela linha do herói) **não troca de aba**, e `move 709 40` + `clickHere 500` no **PLAY NOW!** não gera **nenhum** tráfego FESL/Theater (log do servidor fica só em `MemCheck`/`Ping`), nem tela de loading: o frame seguinte é idêntico ao menu (`out/17f-playnow-click.png`);
- `WM_LBUTTONDOWN` postado à mão em `65537` (HUD) e em `65538` (D3D) com o lParam certo também não produz efeito; `dialogs` não lista filho algum sob a HUD (`control: null`).

Traduzindo: o **guest** recebe o clique (a mesma injeção abre o menu pela linha do herói, que é UI do próprio motor), mas o caminho que leva o evento até o Chromium embutido não entrega o **botão** — o hover chega, o down/up não. É a mesma classe de defeito que o POC do Boxedwine registrou com o modal de erro ("o clique sintético não fecha") e que aqui aparece agora na HUD web, não em DirectX nem em emulação.

Sem `PLAY NOW`, não há partida — e sem partida não existe fps de mapa para medir. Com o cliente em mãos, o caminho para fechar isso é bem delimitado: (a) achar quem consome `WM_LBUTTONDOWN` da HUD no `EasyWeb.dll`/`BFHeroes.Frame`WndProc e verificar se ele consulta `GetForegroundWindow()/GetFocus()` (a janela 65537 nunca recebeu `WM_ACTIVATE`/`WM_SETFOCUS` nesta sessão — `wmTrace` não registra nenhum); ou (b) alimentar o CEF pela via que ele lê de fato, que no OSR do Chromium é o host (`SendMouseClickEvent`), não a fila de mensagens.

### 17.7 Mudanças no fork (esta sessão)

```
 M src/worker/modules/winhttp.ts   reescrito
     · WinHttpCrackUrl fiel: URL_COMPONENTS completo, contrato (DWORD)-1 → ponteiro para dentro
       do lpszUrl (inclusive componente vazio apontando para o terminador), componentes não
       pedidos ficam NULL, copia para buffer do chamador quando há buffer, nScheme/nPort.
     · transporte real: SendRequest async sobre fetch(), handles por sessão/conexão/request,
       status/RAW_HEADERS/content-type em QueryHeaders, QueryDataAvailable/ReadData sobre o
       corpo bufferizado, WINHTTP_OPTION_URL.
     · rotas explícitas host→endpoint (host não mapeado = 12007), scheme por rota.
     · WinHttpGetProxyForUrl → TRUE + NO_PROXY (era FALSE, que significa "WPAD quebrado").
     · QueryAuthSchemes/SetCredentials seguem falhando de propósito (não há stack de auth).
```

`bun run typecheck` limpo. Nada de produção tocado; nada publicado. O fork segue com os 12 arquivos das sessões 1–2 mais o `winhttp.ts` reescrito; toda a instrumentação de diagnóstico (`[CRACKDBG]`) foi **removida** antes da medição final. Fora do fork, só ferramentas de POC novas:

```
poc/magma_http_bridge.py   ponte HTTP/CORS → Magma HTTPS (transporte, não lógica)
poc/bsnar.mjs              nav + console cru com timestamp
poc/bsmeas.mjs             duas leituras de report espaçadas → fps/MIPS + ps
poc/bsrun17.mjs            boot cronometrado: nav → 1º frame → herói → menu → janela de fps
```

### 17.8 Artefatos

| Arquivo | Conteúdo |
|---|---|
| `out/17e-menu.png` | **frame do menu principal do BFH** (Home/My Stuff/Store/Friends/Options, PLAY NOW, POC Hero) |
| `out/17f-menu-fresh.png`, `out/17f-playnow-click.png` | mesmo menu na sessão nova; o segundo é o frame **depois** do clique em PLAY NOW (inalterado) |
| `out/17e-hero-screen.png`, `out/17e-final.png` | tela "Choose hero" com a linha POC hero |
| `out/17e-fesl-login.txt` | NuLogin → GetStats → NuLoginPersona → GetStats (42) |
| `out/17e-magma-bridge.log`, `out/17d-bridge.log` | cada requisição HTTP do guest e a resposta do Magma |
| `out/17d-raw2.log` | console cru com os dumps `[CRACKDBG]` da `URL_COMPONENTS` (evidência do contrato) |
| `out/17d-timed-run.json`, `out/17f-timed-run.json`, `out/17d-meas-menu{1,2}.json`, `out/17f-meas-menu.json` | marcos e janelas de fps |
| `out/17d-report-{1,2}.json` | reports com `crash`/`faults`/`d3d9.api` |

Reprodutibilidade (estado final):

```
bash /root/bfh-work/poc/launch_bs.sh                  # Xvfb :99 + Chrome 151 (WebGPU/SwiftShader) :9333
cd /root/bfh-work/bottleship && BS_WGB_ROOTS=/root/bfh-work/bottleship-games bun run dev --port 5174 --strictPort
bun packages/lan/src/cli.ts --config /root/bfh-work/poc/lan-gateway.json      # relay :9001
./venv/bin/python poc/magma_http_bridge.py 8080                              # ponte HTTP/CORS → Magma :443
bun poc/bsrun17.mjs 20                                                      # boot cronometrado + fps
# entrada no menu (receita do §17.5): move 600 193 ; clickHere 500
```

Disco: `bottleship` **525 MB** + `bottleship-games` **1,3 GB** + `poc/vc9` 22 MB ≈ **1,85 GB** (teto 5 GB ✓). Um Chromium por vez nesta tarefa (o de `:9333`); o `.exe` só rodou **dentro** do runtime WASM. Os POCs de backend (`fesl_poc`, `theater_poc`, `magma_https`) e o relay são os mesmos do POC anterior, reaproveitados sem alteração de contrato.

### 17.9 Conclusões da sessão 3

1. **O objetivo do turno foi cumprido:** o `bfheroes.exe` original roda no navegador, faz login de verdade contra o backend local e chega ao **menu principal**, com fps medido. A distância até o menu caiu de "35 s até um MessageBox" (sessão 1) para **58–60 s até o primeiro frame, 90–104 s até a tela de herói e ~1 s de clique até o menu**.
2. **O ganho sobre o Boxedwine agora inclui o menu:** primeiro frame **58–60 s vs 210–300 s**; menu **4,2–5,0 fps vs 2,6–3,8**; RSS **1,85 GB vs 4,0–7,7 GB**. E a atribuição de custo é clara pela primeira vez: no menu o guest é só 0,87 núcleo (60–69 MIPS) e o raster SwiftShader do Present consome 1,5 núcleo — ou seja, **numa máquina com GPU real o teto deste port não é a emulação**.
3. **Dois bugs de fidelidade do HLE apareceram, e os dois são genéricos:** o `WinHttpCrackUrl` com o contrato `(DWORD)-1` (qualquer app WinHTTP do período usa esse idioma, e um HLE que só trata "ponteiro+comprimento" mata o guest com `wcslen(NULL)`), e `WinHttpGetProxyForUrl` devolvendo FALSE onde o correto é `NO_PROXY`.
4. **O que falta não é render, nem emulação, nem DirectX:** falta o **clique** atravessar até o Chromium embutido (EasyWeb). Hover chega, botão não. É o único item entre esta sessão e uma partida — e, por consequência, entre o projeto e um número de fps de mapa.

---

BS-MENU: `bfheroes.exe` original rodando no BottleShip (HLE Win32/D3D9 + v86 em WASM, sem Wine) completa Hello → **NuLogin com token real do Magma obtido por HTTP pelo HLE `winhttp`** → NuGetPersonas/NuGetAccount/GetStats → **NuLoginPersona → menu principal renderizado por D3D9→WebGPU** (1º frame 58–60 s, tela de herói 90–104 s, menu ~1 s após o clique aceito) a **4,16 / 4,95 / 4,25 fps**, 60–69 MIPS, RSS 1,85 GB, 0 crash e 0 erro de GPU — 1,2–1,7× o fps do Boxedwine no mesmo menu (médias 4,45 vs 3,28; pior caso nosso 4,16 vs melhor caso dele 3,80); mapa não medido porque o "PLAY NOW!" vive na HUD do navegador embutido (EasyWeb/CEF), que aceita hover e não entrega o clique ao Chromium (mesma receita `move`+`clickHere` que abre o menu pela linha do herói é inerte na HUD; `wmTrace` sem `WM_ACTIVATE/WM_SETFOCUS` em `hwnd 65537`, `dialogs` sem filho sob a HUD, 0 tráfego FESL/Theater após o clique)

---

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


### 18.8 Medições desta sessão

| Tela | present | janela | fps |
|---|---|---|---|
| menu principal (parado, notícias animando) | 334 | 75,1 s | **4,45** |
| menu → clique → matchmaking (mesma sessão) | 21 | 6 s | 3,5 |
| durante o "Play Tutorial" (o motor sai do menu) | 8 | 5 s | 1,6 (antes de congelar) |

CPU/RSS no menu, como nas sessões anteriores: processo GPU (SwiftShader) ~150 % de um núcleo, renderer ~1,7–2,0 GB, `unsupported: []`, `gpuErrors.total = 0`, `crash: null` em todos os runs.

### 18.9 Estado final e o que muda no fork

- **Nenhuma alteração de código foi necessária** para o clique funcionar: o defeito era de *medição* (coordenada), não de emulação. O fork está **limpo**, com exatamente os 12 arquivos do §15.8 (winhttp, secur32, dxdiagn, `pe-loader`, `d3dx9.api`, `crt-vc9-setjmp`, `ole32`, `api-registry`, `emulator.worker`) — `bun run typecheck` limpo. As instrumentações `[INPDBG]` que estavam pendentes no `user32` (de uma tentativa anterior) foram **revertidas**, e dois arquivos-lixo criados por um harness mal usado (`{"save":"s20-now"}`) foram removidos.
- A única mudança de **dados** desta sessão é um overlay de `mods\bfheroes\Settings\maplist.con` (4 linhas, com dois `maplist.append` em sintaxes diferentes, um segundo mapa e uma linha de sonda) — gravado por `harness fsWrite`, sem tocar no `.wgb`.
- O emulador ficou **sem processo** ao fim (o host in-process aborta com `exit(0)` por desenho do próprio motor). Para repetir: `bun poc/bs20.mjs` (boot → menu) e então `move`/`clickHere` com a conversão `surface + (14,52)`.

### 18.10 Conclusões

1. **O §17.6 estava errado em dois pontos, e os dois importam para quem for continuar.** (a) O clique não "morre na HUD do navegador embutido": ele **sempre chegou** ao WndProc do jogo, com `lParam` correto; (b) o consumidor da UI do menu é o **SwiffPlayer (Flash)** dentro do processo do jogo, não o CEF — a thread do EasyWeb executa **zero** instruções durante cliques, hovers e mudanças de tela.
2. **A causa era uma conversão de coordenadas de 52 px.** A superfície D3D 800×600 é a área cliente de uma janela cuja origem é `(14,52)`; injetar `(x,y)` "da tela" sem somar essa origem coloca o ponteiro na faixa do popup `BFHeroes.Frame` (que só arrasta a janela). Com a soma, *todos* os alvos do menu respondem: linha do herói (1 tentativa), caixa "Play Tutorial" (com tooltip do jogo), "PLAY NOW" (matchmaking) e "Cancel".
3. **O "PLAY NOW" agora é rastreável de ponta a ponta.** Sem tutorial: `pnow/Start` → push `Status` → Theater `GDAT`/`EGAM` → servidor de partida `127.0.0.1:18567` (que não existe) → tela "searching for a suitable game". Com tutorial: o cliente **descarrega o `swiffplayer`, sobe o servidor in-process, inicializa o Python do jogo** e morre em "No maps in maplist", `exit(0)`.
4. **O bloqueio que sobrou é um só, e é pequeno e localizado:** o `maplist` do servidor in-process está vazio, e o caminho alternativo que o motor sugere (`+loadLevel`) é gated por `GSMenu == 0` — só vale para o servidor dedicado, não para o cliente. A validação do `maplist.append` (`0x48d150`: `GSDedicated`, `gpm_tut`, `ModInfo` no registro `[0x11df160]`) é o próximo ponto a instrumentar.
5. **O fps de mapa continua não medido**, mas por uma razão completamente diferente da do §17: não é input, não é CEF, não é DirectX — é a lista de mapas do servidor que o cliente hospeda.

---


BS-MENU: o clique no menu **não estava quebrado** — a sessão anterior injetava o ponteiro em coordenadas de superfície e a janela que recebe o mouse (`hwnd 65538`, área cliente da superfície 800×600) está em **(14,52)**, então todo clique caía 52 px acima, na faixa do popup `BFHeroes.Frame` que só arrasta a janela; com `clique = superfície + (14,52)` a linha do herói entra (1 tentativa), a caixa "Play Tutorial" marca (tooltip do próprio jogo) e o PLAY NOW dispara — sem tutorial ele faz matchmaking real (`pnow/Start` → push `Status` → Theater `GDAT`/`EGAM` → servidor `127.0.0.1:18567`, que não existe → tela "searching for a suitable game" com Cancel funcional); com o tutorial marcado o cliente **descarrega o `swiffplayer`, sobe o servidor in-process e inicializa o Python do jogo**, e aborta em `No maps in maplist. Please add atleast one map, or use +loadLevel command.` → `ExitProcess(0)` (`bfheroes.exe 0x4e5787`: `Maplist::count()==0`; o `+loadLevel` que o motor sugere é gated por `GSMenu==0`, ou seja só vale no dedicado, e testá-lo no cliente dá o mesmo resultado), com a validação do `maplist.append` em `0x48d150` (`GSDedicated`/`gpm_tut`/`ModInfo` no registro `[0x11df160]`) como próximo ponto a instrumentar — mapa não alcançado, fps de mapa não medido (menu medido nesta sessão: 4,45 fps em 75,1 s)

---

## 19. Sessão 5 — "PLAY NOW" até o **mapa**: a causa era o prefixo `\\?\` do VFS, e o herói anda em Seaside Skirmish

**Data:** 2026-11-17 (sessão 5). **Este bloco substitui o veredito `BS-MENU` do §18.** O clique no "PLAY NOW!" já funcionava desde o §18; o que faltava era o **mapa**, e a causa era uma listagem de diretório que voltava vazia por causa do prefixo Win32 de *long path*. Corrigido isso, o `PLAY NOW` + "Play Tutorial" hospeda a partida, carrega **Seaside Skirmish / `gpm_tut`**, entrega o herói controlável (**W: 70,0% dos pixels mudam**; mouse look: 80,8%) e o fps de mapa foi **medido: 1,02–1,59 fps (média 1,24)**.

### 19.1 Premissa corrigida antes de qualquer trabalho

O enunciado desta sessão repetia o diagnóstico do §17.6 ("o clique morre na HUD do EasyWeb/CEF; faltam `WM_ACTIVATE`/`WM_SETFOCUS` em `hwnd 65537`"). **Isso já estava refutado no §18** e não foi refeito: os `WM_*` chegam a `hwnd 65538` com `lParam` de cliente correto, quem consome é o UI nativo (`SwiffPlayer`/Flash na thread 1, listener `bfheroes.exe 0x401721` → `[0x115cdc8]->vtable+0x4c/0x54/0x58`) e o defeito era de **coordenada** (`clique = superfície + (14,52)`). Também não foi necessário o caminho alternativo do enunciado (callback JS/Flash da HUD → função do exe): o botão dispara pelo caminho normal de mensagens do motor.

Logo, nada foi mexido em foco, captura, `WM_MOUSEACTIVATE`/`WM_ACTIVATE`/`SetFocus`. O item pendente de verdade era o do §18.5: **`No maps in maplist`**.

### 19.2 Causa raiz: `\\?\C:\mods` listava **vazio**

O motor enumera o banco de níveis pela forma *long path* do Win32. No VFS do BottleShip, `resolvePath()` só normalizava `/` → `\`, então `\\?\C:\mods` virava **`C:\?C:\mods`** — um caminho que nenhum índice casa. Medição (`out/35-listings.json`, instrumentação de `listDirectory`):

| Caminho pedido pelo guest | Entradas devolvidas (antes) |
|---|---|
| `\\?\C:\mods` | **0** |
| `\\?\C:\mods\bfheroes\mods` | **0** |
| `\\?\C:\My Documents\Battlefield Heroes` | 3 |
| `.` (raiz `C:\`) | 48, incluindo um diretório literal **`?`** |

A linha do `?` é a prova material do defeito: o resolver **criou** `C:\?` no namespace do guest. Com `\\?\C:\mods` vazio, `ModInfo`/level-DB fica sem nível algum; e é esse mesmo banco que a validação consulta:

```
0x48e15d  Maplist::append(level, mode, maxPlayers, flag)
0x48e188    call 0x48d150(level, mode)   ; valida: GSDedicated/gpm_tut + lookup do nível no ModInfo
                                        ; nível inexistente no DB -> append descartado (return)
0x4e5787  Maplist::count() == 0 -> "No maps in maplist…" -> ExitProcess(0)
```

Ou seja: as três hipóteses do §18.5 (admin script ausente, `ModInfo` nulo, ordem de execução) eram **todas a jusante**. O `maplist.con` nunca esteve errado — o do bundle já era `maplist.append "seaside_skirmish" "gpm_tut" 16` (48 B), e o `ImportError: No module named default` é ruído, como o próprio relatório 12 já dizia.

### 19.3 A correção (2 arquivos, nenhum de produção)

```
 M src/worker/runtime/filesystem/vfs.ts   resolvePath(): descarta o prefixo de device/long-path
                                          (\\?\ e \\.\), remontando UNC quando for \\?\UNC\...,
                                          antes do tratamento de letra de unidade — é o que o
                                          próprio Windows faz antes de tocar no volume.
 M src/worker/harness/cmds/fs.ts          wrapper listDirectory no fsTrace (diagnóstico; foi o que
                                          tornou o bug visível — sem ele a ausência de FindFirstFile*
                                          no log parecia "nada enumerado", não "enumerado vazio").
```

Prova antes/depois, no runtime: `out/35-listings.json` (`\\?\C:\mods` → 0) × `out/39-run.log` linha 3: **`fsList \\?\C:\mods -> 1`**. `bun run typecheck` limpo.

### 19.4 A cadeia até o mapa (run limpo, `poc/bs39.mjs`)

| Marco | t desde a navegação | Evidência |
|---|---|---|
| página → **1º frame apresentado** | **59,6 s** | `report.d3d9.api.present > 0` |
| FESL `NuLogin` (tela "Choose hero") | 80,8 s | `poc/fesl.log` |
| **menu principal** (`NuLoginPersona`) | 131,3 s | `fesl.log` |
| caixa "Play Tutorial" clicada | 143,2 s | `out/39-tutorial-box.png` |
| **`PLAY NOW!`** | **147,6 s** | clique em `move 724 114` + `clickHere 700` (client 710,62) |
| tela de loading | t+16 s … t+433 s | OCR: `Next Up` / `Seaside Skirmish` / `Server hosted by … PRETZELS` (`out/39-loading-seaside.png`) |
| **mapa** | **t+459 s** (≈ 10 min após o clique; ~10,1 min desde a página) | texto de loading ausente + frame 99,66% diferente (`out/39-map-entry.png`) |

Discriminador do caminho, o mesmo do §18: **`pnow/Start` NÃO aparece no FESL depois do clique** (`pnowAfterClick: false`) — logo o cliente tomou o caminho do **host in-process do tutorial**, não o matchmaking. É o mesmo desfecho do relatório 12 §11: `hostServer("seaside_skirmish","gpm_tut")`, partida hospedada dentro do próprio cliente, nenhum servidor dedicado.

### 19.5 fps no mapa e controle por métrica de pixels

`fps` = taxa de **Present do próprio guest** (o canvas WebGPU não compõe neste container sem `/dev/dri` — §15.6). Quatro janelas de ~20 s, todas no mapa:

| Janela | duração | presents | **fps** | draws |
|---|---|---|---|---|
| map-1 | 20,27 s | 23 | **1,13** | 103 |
| map-2 | 20,56 s | 21 | **1,02** | 249 |
| map-3 | 20,80 s | 33 | **1,59** | 297 |
| map-4 | 20,50 s | 25 | **1,22** | (não contabilizado) |
| **média** | | | **1,24** | |

Controle, medido por diferença de pixels entre capturas do render worker (`d3d9Split`, limiar 30 na soma RGB):

| Par | Input | Pixels alterados |
|---|---|---|
| idleA → idleB (10 s) | **nenhum** | **3,73%** (animação de idle) |
| walkA → walkB (W por 9 s) | `keyHold 87 9000` | **70,00%** |
| lookA → lookB | `move 400 300` → `move 620 300` | **80,83%** |

Contraste que valida o método: na **tela de loading** o mesmo tipo de par dá **0,11–0,44%** (arte estática + barra de progresso) e o OCR acha `Next Up`; no mapa o par dá 3,73% ocioso e o OCR não acha texto de loading. E o `inputTrace` confirma que o guest drena o teclado: `drainKeyboard {ofs:17, d:128}` (DIK_W) no down e `d:0` no up.

### 19.6 Atribuição de custo no mapa (a parte que explica o número)

| Componente | CPU (% de 1 núcleo) | RSS |
|---|---|---|
| processo **GPU** (SwiftShader/Vulkan — o raster do Present) | **297,7%** (≈ 3 núcleos) | 867 MB |
| renderer do emulador (v86 + dispatcher + HLE D3D9) | 40,9% | **2,99 GB** |
| browser | 2,4% | 224 MB |
| **total** | **342%** (3,4 de 4 vCPU) | 4,14 GB |

Guest no mesmo intervalo: **16 MIPS** e **100% de um núcleo** contabilizado (`retiredInsns` + `cpuMs`), `crash: null`, `gpuErrors.total = 0`, `shaderBuildFailures = 0`, `gpuPipelineValidationFailures = 0`.

Leitura: no mapa o **gargalo não é a emulação x86 nem o HLE** — é o raster por software do Present, que sozinho come 3 núcleos para entregar ~1,2 fps de 800×600. É ~5,6× mais caro por frame que no menu (lá eram ~0,34 core·s/frame a 4,2–5 fps; aqui ~2,5 core·s/frame). O `eip` da thread que consome mais fica em `bf2openal.dll+0x2fdf0`/`bfheroes.exe+0x4ac6f6`, e o guest passa a maior parte do tempo em chamadas HLE de D3D9 (que não contam como instrução x86 retirada), o que explica 16 MIPS com um núcleo cheio.

Comparação honesta com o Boxedwine (mesmo mapa, mesmo host):

| | Boxedwine (Wine + WineD3D + WebGL) | BottleShip (HLE + WebGPU) |
|---|---|---|
| menu | 2,60 / 3,44 / 3,80 fps | **4,16 / 4,95 / 4,25** |
| **mapa** | **1,00 / 1,30** fps | **1,02–1,59** (média 1,24) |
| RSS do renderer | 4,0–7,7 GB | **2,99 GB** |
| 1º frame | 210–300 s | **59,6 s** |

No mapa os dois **empatam** (1,0–1,6 vs 1,0–1,3), e agora se sabe por quê: na tela do mapa as duas pilhas terminam no **mesmo raster por software** (SwiftShader/llvmpipe). A vantagem do BottleShip aparece onde o custo é CPU-de-guest/HLE (menu e, sobretudo, boot), não onde o custo é raster — exatamente o que se previa no §18.10. Com GPU real, o teto do mapa deixa de ser o raster.

### 19.7 Limites que continuam abertos

1. **Mouse look é intermitente.** No instante da entrada no mapa funcionou (80,8% dos pixels), mas em janelas posteriores deu **1,22%** (inerte) — coerente com estado de captura do ponteiro: o passo do tutorial ("mova o mouse") consome o movimento, e depois o cliente passa a exigir o ponteiro capturado. **WASD é estável** (70,0% em duas sessões independentes: 88,9% no bs38live, 70,0% no bs39).
2. **Loading de ~7–8 min a ~1,7 fps** entre o `PLAY NOW` e o mapa (t+16 s → t+459 s). Não é espera de rede: `fsTrace` mostra o motor lendo texturas do nível (`D3D9 CreateTexture 1024×1024`, `1024×128`, …) e scripts de gameplay (`Menu\External\FlashMenu\endOfRound_west.dfm.gsc`).
3. **`[STUCK] Async thunk kernel32:GetQueuedCompletionStatus running for 91771ms`** aparece no ring de log durante o carregamento — uma thread parada num IOCP que nunca completa. Não impediu o mapa, mas é um ponto de fidelidade do HLE a investigar (provável causa de alguma latência de boot).
4. **ESC não abre menu legível**: produz 11,5% de mudança de frame e nenhum texto reconhecível por OCR. Não investigado — não bloqueia nada do objetivo.
5. O fps de mapa **não melhorou** sobre o Boxedwine (empate). Quem quiser ordem de grandeza a mais no mapa precisa de render: GPU real ou backend nativo, não ajuste de emulação.

### 19.8 Artefatos desta sessão

| Arquivo | Conteúdo |
|---|---|
| `out/39-map.json` | run completo: marcos, 2 janelas de fps, amostras de detecção, inputTrace, crash/GPU |
| `out/39-summary.json` | consolidação numérica (causa raiz, fps, CPU, pixels) |
| `out/39-run.log` | log do driver com `fsList \\?\C:\mods -> 1`, marcos, amostras de loading→mapa, fps |
| `out/39-loading-seaside.png` | loading screen com **"Next Up — Seaside Skirmish"** (OCR legível) |
| `out/39-map-entry.png` | **primeiro frame de mapa** (3D ao ar livre, verde; texto de loading ausente) |
| `out/39-map-idle.png`, `out/39-map-after-W.png`, `out/39-map-after-look.png` | pares de controle: idle / W 9 s / mouse look |
| `out/39-menu.png`, `out/39-tutorial-box.png` | menu principal e o frame do clique na caixa do tutorial |
| `out/38-live-measure.json` | medição independente feita no guest já em jogo (1,83 / 1,02 fps) antes do run limpo |
| `out/35-listings.json`, `out/34-modinfo.json`, `out/32-scan.json` | investigação que isolou o bug (listagens vazias, ModInfo, breakpoints) |
| `poc/bs39.mjs`, `poc/bs38live.mjs`, `poc/bs25..bs37.mjs` | drivers (boot→mapa com detecção por OCR; medição em jogo; sondas) |

Reprodutibilidade:
```
bash /root/bfh-work/poc/launch_bs.sh
cd /root/bfh-work/bottleship && BS_WGB_ROOTS=/root/bfh-work/bottleship-games bun run dev --port 5174 --strictPort
bun packages/lan/src/cli.ts --config /root/bfh-work/poc/lan-gateway.json
cd /root/bfh-work/poc && ./venv/bin/python fesl_poc.py --port 18270 --tls auto &
  theater_poc.py --port 18275 & magma_https.py 443 & magma_http_bridge.py 8080 &
bun poc/bs39.mjs        # boot → menu → tutorial → PLAY NOW → mapa → fps + pares de pixel
```

Disco: o escopo desta sessão somou **~30 MB** (capturas + JSONs); `bottleship` 525 MB + `bottleship-games` 1,3 GB + `poc/vc9` 22 MB ≈ **1,9 GB** (teto 5 GB ✓, 11 GB livres no host). Um Chromium só (o de `:9333`, reaproveitado — nenhum navegador novo foi aberto); o `.exe` rodou **apenas** dentro do runtime WASM. Nada de produção foi tocado; nada publicado. Depois de capturada toda a evidência, a aba do emulador foi **fechada** (ele consumia 3,4 de 4 vCPU mesmo ocioso no mapa); o estado em mapa é reproduzível por `bun poc/bs39.mjs` em ~10 min.

### 19.9 Conclusões da sessão 5

1. **O objetivo do turno foi cumprido:** do menu ao **mapa** com o `bfheroes.exe` original no navegador, sem Wine, com o herói controlável e **fps de mapa medido** (1,02–1,59; média 1,24). O caminho é o `PLAY NOW` + "Play Tutorial" → host in-process → Seaside Skirmish/`gpm_tut`.
2. **O bloqueio do §18 era um bug de VFS de uma linha de significado:** `\\?\C:\mods` listando vazio (o resolver produzia `C:\?C:\mods`, e chegou a materializar um diretório `C:\?`). Um prefixo não tratado derrubou o banco de níveis, que rejeitou o `maplist.append`, que abortou a partida com `ExitProcess(0)` — quatro chamadas de distância do defeito. É achado genérico para o upstream: **qualquer** título que enumere por `\\?\` (idioma comum em engines de 2005–2012) recebe listagem vazia.
3. **No mapa, o teto é raster, não emulação:** guest 16 MIPS / 1 núcleo contra **297,7% de núcleo no processo SwiftShader**. É por isso que, no mapa, BottleShip e Boxedwine empatam em ~1,2 fps enquanto no menu o BottleShip é 1,2–1,7× mais rápido e no boot é 3,5–5×.
4. **O que sobra para "jogável" é render puro.** Nada de input, FESL, maplist ou D3D9 bloqueia mais: com uma GPU de verdade (ou raster nativo) o mapa tem caminho livre, porque a emulação x86 já entrega o frame com folga dentro de um núcleo.

---

BS-MAPA-1.2

---

## 20. Sessão 6 — "PLAY NOW": reprodução independente do mapa, e o item aberto do §19.7 ("mouse look intermitente") **refutado com 8/8 medições**

**Data:** 2026-11-17 (sessão 6). **Este bloco mantém o veredito do §19 e fecha o item 1 do §19.7.** O enunciado desta sessão repetia o diagnóstico do §17.6 ("o clique no PLAY NOW morre na HUD do EasyWeb/CEF; faltam `WM_ACTIVATE`/`WM_SETFOCUS` em `hwnd 65537`; alternativa: acionar o callback JS/Flash"). **Nada disso foi refeito como se fosse verdade** — o §18 já havia medido que os `WM_*` chegam a `hwnd 65538`, que quem consome é o UI nativo (`SwiffPlayer`/Flash na thread 1, listener `bfheroes.exe 0x401721`) e que o defeito era de **coordenada** (`clique_tela = superfície + (14,52)`); o §19 já havia levado o clique até o **mapa**. Esta sessão **reproduziu a cadeia inteira do zero** (prova de reprodutibilidade, não de plausibilidade) e usou o guest já em jogo para atacar o único item de input que o §19.7 deixou aberto.

### 20.1 A cadeia completa, medida de novo (run limpo, `poc/bs40.mjs`)

| Marco | t desde a navegação | Evidência |
|---|---|---|
| página → **1º frame apresentado** | **58,0 s** | `report.d3d9.api.present > 0` |
| FESL `NuLogin` → tela "Choose hero" | 80,7 s | `poc/fesl.log` |
| **menu principal** (`NuLoginPersona`) | **137,2 s** | `fesl.log` |
| caixa **"Play Tutorial"** marcada | 165,2 s | `s40-chkB2.png` (diff **32,7 %**, contra 2,5–3,2 % das passadas que não acertaram) |
| **`PLAY NOW!`** (`move 724 114` + `clickHere 700` → client 710,62) | **169,7 s** | clique aceito |
| **`pnow/Start` no FESL?** | **não** (`pnowAfterClick: false`) | discriminador do caminho in-process, igual ao §18.3/§19.4 |
| tela de loading (`Next Up`/`Seaside Skirmish`, OCR) | t+24 s → t+401 s | presents 357 → 898 (~1,8 fps no loading) |
| **mapa** | detecção em **t+788 s** | 2 amostras seguidas sem texto de loading e com frame animado (99,66 % e 96,32 % de pixels) |

Duas ressalvas honestas sobre o tempo de loading desta execução:

1. **A detecção foi mais lenta que a do §19.4 (459 s → 788 s) por culpa do meu próprio instrumento, não do emulador.** Disparei o OCR (`tesseract`) a cada 15 s no mesmo host de 4 vCPU que o emulador já ocupa com ~3 núcleos; três desses processos ficaram pendurados e levaram o `load average` a **20,6**, o que esticou cada amostra de 15 s para 30–80 s. A leitura correta é: **o mapa é alcançável em ~8 min após o clique** (números do §19, medidos sem essa contenção); nesta sessão o cronômetro do detector está contaminado. `pkill -f tesseract` e o load voltou a 4,8.
2. **O `pnow/Start` ausente continua sendo o discriminador confiável** entre os dois caminhos do PLAY NOW — não a aparência da tela.

### 20.2 fps no mapa (taxa de Present do guest, 3 janelas de 20 s)

| Janela | duração | presents | **fps** | draws | draws/s |
|---|---|---|---|---|---|
| map-1 | 20,57 s | 21 | **1,02** | 252 | 12 |
| map-2 | 21,01 s | 27 | **1,28** | 336 | 16 |
| map-3 (≈9 min depois) | 20,21 s | 33 | **1,63** | 330 | 16 |
| **média** | | | **1,31** | | |

Confere com o §19 (1,02–1,59 · média 1,24) dentro da variância de uma cena com GPU por software. Custo no mesmo intervalo: processo **GPU (SwiftShader) 174–178 %** (~1,8 núcleo), renderer **93–95 %** (~0,93 núcleo), RSS renderer **2,99 GB**, GPU 903 MB; `crash: null`, `gpuErrors.total = 0`, eip da thread de maior consumo em `bf2openal.dll+0x2fdf0` — mesma atribuição do §19.6 (**o teto do mapa é raster, não emulação**).

### 20.3 Controle do herói por métrica de pixels — e o item 1 do §19.7 **não se reproduz**

Todos os pares abaixo são diferença de pixels entre duas capturas do render worker (`d3d9Split`), limiar 30 na soma RGB:

| # | Input | Pixels alterados | Onde |
|---|---|---|---|
| idle (10 s, sem input) | — | **2,07 %** | `bs40` |
| **W por 9 s** | `keyHold 87 9000` | **68,32 %** | `bs40` |
| **W por 6 s, ~9 min depois** | `keyHold 87 6000` | **76,63 %** | `bs42` |
| look absoluto (400,300 → 620,300) | `move` ×2 | **77,82 %** | `bs40` (logo após o W) |
| look absoluto, 1ª repetição | `move` ×2 | **81,11 %** | `bs41` |
| look absoluto, repetição imediata | `move` ×2 | **72,90 %** | `bs41` |
| look **vertical** (520,200 → 520,420) | `move` ×2 | **77,90 %** | `bs41` |
| look após **60 s ocioso** | `move` ×2 | **77,64 %** | `bs41` |
| look por **`moveRelative`** (8 × 40 px) | `moveRelative` | **78,91 %** | `bs41` |
| look por `moveRelative` (bs40) | `moveRelative` | **62,98 %** | `bs40` |
| look tardio (~9 min no mapa) | `move` ×2 | **60,87 %** | `bs42` |

**8 pares de mouse look, 8 positivos (60,9–81,1 %), em ~9 minutos de mapa**, incluindo depois do W, depois de 60 s parado e no fim da sessão. O "mouse look é intermitente (1,22 % depois da entrada)" do §19.7 **não se reproduziu** em nenhuma das duas execuções desta sessão (`bs40`: 77,82 % logo depois do W; `bs41`: 5/5 receitas). O item fica classificado como **observação não confirmada** — o que resta é que ele é *flaky por estado*, não por receita: foi medido uma vez, com o guest recém-saído do passo de tutorial, e não volta.

O que explica por que qualquer receita funciona, medido no próprio guest (`harness state '["dinput"]'`, em jogo):

```json
{ "mouse": { "bufferSize": 128, "pending": 0, "produced": 94, "overflowed": false,
             "prevAccumX": 1031, "prevAccumY": 300, "prevButtons": 0 },
  "cursor": { "x": 799, "y": 300, "buttons": 0 },
  "relativeMouse": { "relative": true, "bufferSize": 128, "produced": 94, "stateReads": 0 },
  "immediateMouse": { "reads": 0, "deltaDelivered": 0 } }
```

- O título anda por **fila bufferizada de DirectInput** (`bufferSize 128`, `stateReads 0`, `immediateMouse.reads 0`): ele chama `GetDeviceData`, não `GetDeviceState`. O trail do harness mostra os eventos que consumiu (`dev: mouse, ofs: 0, data: 40` repetido).
- **`pending: 0` e `overflowed: false`** em ~9 min de jogo: a fila é drenada a cada frame e nunca encheu — portanto a hipótese "a fila entope e o look morre" está **descartada por medição**, não por argumento.
- O cursor publicado **satura na borda** do `ClipCursor` que o jogo aplica: `cursor.x = 799` (borda de um cliente de 800 px) enquanto o acumulador relativo do SAB está em `prevAccumX = 1031`. Ou seja, **coordenada absoluta deixa de descrever onde o cursor do guest está**, mas o delta continua entregando movimento — é por isso que `move` e `moveRelative` ambos funcionam para olhar, e é a razão para **não usar receita de clique dentro do mapa**: `clickHere` ali pressiona num ponto sem significado (a mira é o centro da tela, não o cursor).

### 20.4 O item 3 do §19.7, agora com número: o IOCP que nunca completa

No ring de log desta execução, o mesmo padrão do §19.7 mas por **todo o tempo de vida do guest em mapa**:

```
[STUCK] Async thunk "kernel32:GetQueuedCompletionStatus" running for 700478ms
… 704369ms · 708360ms · 712376ms · 716629ms · 720484ms
```

Uma thread fica parada em `GetQueuedCompletionStatus` com espera infinita e **nenhuma completion packet chega nunca** — 720 s, o run inteiro. Não bloqueia nada do objetivo (mapa, fps, áudio, DInput e D3D9 seguem funcionando; `crash: null`, `gpuErrors.total = 0`), mas é **fidelidade do HLE a resolver**: um port com overlapped I/O de verdade acorda esse waiter, e um engine que dependa desse sinal fica com uma thread e uma critical section presas (o `[HEARTBEAT]` mostra `LeaveCriticalSection` em volta do spin de `bf2openal`). É o próximo item técnico da lista, e o único que ainda pode ter custo escondido de boot/loading.

### 20.5 Estado do fork e artefatos

**Nenhuma alteração de código nesta sessão** — e nenhuma era necessária: o fork segue com os 12 arquivos do §15.8 mais a correção do `resolvePath` do §19.3. `bun run typecheck` não foi tocado porque nada mudou. Nada de produção foi acessado; nada publicado; o `.exe` rodou **apenas** dentro do runtime WASM.

| Arquivo | Conteúdo |
|---|---|
| `out/40-map.json`, `out/40-run.log` | run completo desta sessão: marcos, 2 janelas de fps, amostras de loading→mapa, os 3 pares de controle do `bs40` |
| `out/40-map-entry.png`, `out/40b-map.png` | **frames do mapa** (Seaside Skirmish: campo verde, herói em 3ª pessoa, HUD 110/30, painel de tutorial "The smoke indicates a checkpoint. Follow the arrow…") |
| `out/41-look.json` | as 5 receitas de mouse look + `pointerPosture`/`inputTrace` de cada uma |
| `out/41-map-look-final.png` | frame final antes de soltar o guest |
| `out/42-late.json` | 3ª janela de fps (1,63), W tardio (76,63 %), look tardio (60,87 %), `dinput` completo |
| `poc/bs40.mjs` · `poc/bs41.mjs` · `poc/bs42.mjs` | boot→mapa com 3 receitas de look · sonda de look no guest já em jogo · janela extra + controles tardios |

Reprodutibilidade (idêntica ao §19, com os drivers desta sessão):

```
bash /root/bfh-work/poc/launch_bs.sh
cd /root/bfh-work/bottleship && BS_WGB_ROOTS=/root/bfh-work/bottleship-games bun run dev --port 5174 --strictPort
bun packages/lan/src/cli.ts --config /root/bfh-work/poc/lan-gateway.json
cd /root/bfh-work/poc && ./venv/bin/python fesl_poc.py --port 18270 --tls auto &
  theater_poc.py --port 18275 & magma_https.py 443 & magma_http_bridge.py 8080 &
bun poc/bs40.mjs     # boot → menu → tutorial → PLAY NOW → mapa → fps → 3 receitas de look
bun poc/bs41.mjs     # (com o guest em mapa) 5 receitas de look + dinput/inputTrace
bun poc/bs42.mjs     # janela extra de fps + controles tardios
```

Disco: escopo desta sessão somou **~35 MB** (capturas + JSONs); `du` de agora: `bottleship` **852 MB** (dos quais **348 MB são `logs/debug` — 417 PNGs acumulados das sessões 1–6**) + `bottleship-games` 1,3 GB + `poc/vc9` 22 MB ≈ **2,2 GB** (teto 5 GB ✓; 11 GB livres no host, 95 % usado — as capturas antigas não foram apagadas porque são evidência de sessões anteriores). Um Chromium só (o de `:9333`, reaproveitado — nenhum navegador novo); a aba do emulador foi **devolvida a `about:blank`** depois da evidência (consumia ~3,4 de 4 vCPU ociosa no mapa; o load voltou de 20,6 para 4,8).

### 20.6 Conclusões da sessão 6

1. **O caminho até o mapa é reprodutível**: 58,0 s até o 1º frame, 137,2 s até o menu, PLAY NOW em 169,7 s, mapa em ~8 min de loading, **fps 1,02 / 1,28 / 1,63 (média 1,31)** — a mesma faixa do §19, com 0 crash e 0 erro de GPU.
2. **O clique do PLAY NOW não tem nada de CEF, foco ou `WM_ACTIVATE` para consertar** — esta sessão não gastou um minuto nessa hipótese porque o §18 a havia refutado com medição, e o run de hoje a refutou outra vez por resultado (PLAY NOW → host in-process → mapa). A alternativa do enunciado (acionar callback JS/Flash da HUD) **não é necessária**: o botão dispara pelo caminho normal de mensagens do motor.
3. **O item "mouse look intermitente" do §19.7 cai por medição**: 8/8 pares positivos (60,9–81,1 %) em ~9 min de mapa, com a fila de DInput drenada (`pending 0`, `overflowed false`) e o guest dirigindo por buffer, não por estado imediato. O que existe — e agora está documentado — é que **coordenada absoluta satura na borda do `ClipCursor`** (`cursor.x 799` vs acumulador 1031), então dentro do mapa movimento se injeta por delta e **clique por coordenada não descreve nada**.
4. **Sobra um item de fidelidade do HLE, pequeno e localizado:** `GetQueuedCompletionStatus` com espera infinita que nunca recebe completion (720 s no run inteiro). Não bloqueia jogar hoje; é o candidato mais provável a custo escondido de loading e o próximo alvo técnico.
5. **Custo de instrumento é custo de medição:** rodar `tesseract` no mesmo host do emulador esticou o `load average` a 20,6 e inflou o tempo de loading detectado de ~8 min para ~13 min. Quem repetir isso deve OCRar **depois** (sobre as capturas já salvas) ou aceitar a contaminação e declará-la — que é o que este relatório faz.

---

BS-MAPA-1.3 — resumo: `bfheroes.exe` original no BottleShip **entra no mapa de novo, do zero**, pelo caminho do `PLAY NOW!` + "Play Tutorial" (host in-process, Seaside Skirmish/`gpm_tut`, `pnow/Start` ausente como discriminador) — 1º frame **58,0 s**, tela de herói **80,7 s**, menu **137,2 s**, clique em PLAY NOW **169,7 s**, mapa após ~8 min de loading a ~1,8 fps — e o mapa mede **1,02 / 1,28 / 1,63 fps em três janelas de 20 s (média 1,31)**, com herói controlável e estável: **W 68,3 % (e 76,6 % nove minutos depois)**, **mouse look 8/8 pares positivos (60,9–81,1 %)**, incluindo vertical, repetição imediata, após 60 s ocioso e no fim da sessão — o que **refuta o "mouse look intermitente" do §19.7** e mostra, pelo `dinput` do próprio guest, que ele dirige por fila bufferizada de DirectInput (`bufferSize 128`, `pending 0`, `overflowed false`, `stateReads 0`) com o cursor publicado saturando no `ClipCursor` (`x 799` vs acumulador 1031), de modo que dentro do mapa movimento se injeta por delta e clique por coordenada não descreve nada; custo do mapa: **GPU/SwiftShader 174–178 %** e renderer 93–95 % (RSS 2,99 GB), `crash: null`, `gpuErrors 0` — o teto continua sendo **raster**, não emulação — e o único item técnico aberto é o `kernel32:GetQueuedCompletionStatus` com espera infinita que nunca recebe completion (720 s, sem bloquear nada hoje).

BS-MAPA-1.3
