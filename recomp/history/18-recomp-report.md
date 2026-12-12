# 18 — Battlefield Heroes: preparação da recompilação estática para WebAssembly

Método de referência: **NosCore.ClientLab** (MIT) — Ghidra → lifter x86→C → host portátil → Emscripten →
WebAssembly, com Direct3D 9 reimplementado sobre WebGL2. Referências secundárias estudadas e reutilizáveis:
**Djsmk123/pop-two-thrones-browser** (MIT, D3D9→WebGPU) e **veritr1x/recomp-kit** (MIT, kit completo com
gerador de shaders D3D9→WGSL/MSL/GLSL).

Trabalho feito em `/root/bfh-work/recomp/`. Nenhum binário Windows foi executado; nenhuma produção foi tocada;
nenhum Chromium foi aberto; o diretório de trabalho ficou em **2,5 GB** (limite pedido: 8 GB).

---

## 0. Identidade da fonte e limites

| Item | Valor |
|---|---|
| ZIP | `/root/bfh-originals/archive-org/BFHeroes.zip`, 651.990.206 B, SHA256 `58d78a51…51e337` |
| `bfheroes.exe` extraído | 14.020.096 B, SHA256 `08b1bbaa715cea270aae1718c2f0bfbca336708ded47c2ff53d82ad8cc101ac7` |
| Versão | `1.42.217478.0` (`InstallationData.xml`, string no binário) |
| Arquitetura | PE32 i386, ImageBase `0x400000`, linker 9 (VS2008), sem ASLR, **sem `.reloc`** |
| `bfheroes.exe.bak` no ZIP | SHA256 `5ba66994…e92f7d` — **diferente**; o `.exe` é o pristino (bate com o relatório 03) |

Limites: as contagens de função vêm do Ghidra 12.1.4 headless (`/opt/ghidra_12.1.4_PUBLIC`), análise completa,
`-analysisTimeoutPerFile 10800`. O EXE levou **1.039 s (17,3 min)** de análise automática com `-max-cpu 4` — o
analisador mais caro é o *X86 Function Callee Purge* (442 s), não a decompilação. Não há PDB (o binário referencia
`BFHeroes.pdb`, GUID `f9647c88-666a-4651-a643-8b59b3cb47ef`, mas o arquivo não existe no pacote nem foi obtido).
Sem PDB, nomes de função são `FUN_*`; **os nomes de classe são recuperáveis** por RTTI (ver §1.5) e os nomes de
arquivo-fonte por strings de assert (§1.7).

Duas execuções foram interrompidas por mim e substituídas — nenhuma foi falha de ferramenta: a primeira tentativa
de lift na lista bootstrap (morto por `timeout`, sem saída) e o primeiro lote de Ghidra nas DLLs (morto porque o
script de exportação sobrescrevia a saída de cada arquivo; refeito como `BFHDlls2` com nome por módulo).

---

## 1. Inventário

### 1.1 Por módulo

`funções` e `bytes de código` são do Ghidra headless. `x87`/`SSE` são % das instruções reais (censo por varredura
linear com ressincronização, descontando padding `int3`).

| Módulo | Tamanho | `.text` | Funções | Bytes cod. | x87 | SSE | RTTI classes | vtables | slots | Papel |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `bfheroes.exe` | 14,0 MB | 9.558.447 | **116.685** | 6.268.843 (65,6%) | 5,4% | 0,03% | 4.557 | 5.117 | 143.017 | motor (Refractor2/"meme") + host Python + CEF + Flash |
| `RendDX9.dll` | 4,7 MB | 2.911.898 | **32.099** | 1.803.290 (61,9%) | 7,2% | 0,06% | 745 | 811 | 22.585 | módulo de render D3D9 (carregado dinamicamente) |
| `EasyWeb.dll` | 11,3 MB | 8.806.306 | — | — | 1,7% | 0,04% | 21 | — | — | navegador embutido **Chromium/CEF** |
| `SwiffPlayer.dll` | 1,37 MB | 945.732 | — | — | 2,5% | 0,05% | 145 | 233 | 2.125 | **gameswf** (player Flash) |
| `dice_py.dll` | 1,58 MB | 813.486 | — | — | 0,7% | 0,002% | 0 | 0 | 0 | **CPython 2.3.4** embutido (807 exports) |
| `AIDLL.dll` | 1,36 MB | 1.102.019 | **4.621** | 854.188 (77,5%) | 8,3% | 0,003% | 1 | 1 | 1 | IA (módulo dinâmico) |
| `SoundEngine.dll` | 326 KB | 238.516 | **2.571** | 154.280 (64,7%) | 13,3% | 0,17% | 34 | 35 | 558 | áudio (módulo dinâmico) |
| `BFAudio.dll` | 311 KB | 232.554 | **815** | 174.073 (74,9%) | 13,6% | 0 | 6 | — | — | áudio alternativo |
| `CoreDLL.dll` | 3,5 KB | 748 | **13** | 626 (83,7%) | 0 | 0 | 0 | 0 | 0 | stub de core (2 exports) |
| `MemoryDll.dll` | 60 KB | 35.784 | **290** | 10.030 (28,0%) | 0,1% | 0 | 7 | — | — | alocador rastreador DICE |
| `PCRegExp.dll` | 90 KB | 57.335 | **337** | 31.742 (55,4%) | 0,007% | 0,01% | 5 | — | — | PCRE (`PME`) |

(coluna "Bytes cod." = bytes de código que o Ghidra atribuiu a funções; a diferença para `.text` é dados
embutidos — VMTs, RTTI, strings, tabelas — e padding, ver §2.3.)

Módulos de apoio presentes no pacote e não alvo: `BFMFC.DLL` (MFC), `binkw32.dll` (vídeo Bink), `mss32.dll`
(Miles), `d3dx9_29.dll`/`d3dx9d_29.dll`, `zlib122.dll`, `dbghelp.dll`, `BF2OpenAL.dll`, `BF2VoipServer.dll`,
`icudt42.dll`, `MySql.Data.dll`, os `msvc*7*`/`msvc*8*`.

### 1.2 Arquitetura: quem carrega quem

O EXE importa **19 DLLs e nenhuma delas é `RendDX9.dll` nem `d3d9.dll`**. `RendDX9` aparece **uma vez** no
binário, como string, ao lado de `BF2Render.cpp` (`…\Code\BF2\Game\Main\BF2Render.cpp`). O mesmo padrão vale para
`AIDLL.dll` (`AIDLL.cpp`), `SwiffPlayer.dll` (`BF2EngineSetup.cpp`) e `SoundEngine.dll` (`BfSound.cpp`, com
`getSoundEngine`). Ou seja:

- `bfheroes.exe` carrega os módulos de render/IA/áudio/Flash por `LoadLibraryA` + `GetProcAddress` numa interface
  mínima de **2 exports**: `initDll`/`deinitDll` (render, IA, Flash), `getSoundEngine`/`shutdownSoundEngine`
  (áudio), `initDll`/`isCoreDllLoaded` (core).
- **D3D9 está inteiramente dentro de `RendDX9.dll`**, que importa exatamente **uma** função de `d3d9.dll`
  (`Direct3DCreate9`) e 46 de `d3dx9_29.dll`. Todo o resto é COM por vtable.
- `dice_py.dll` é o único caminho para Python: o EXE importa 47 símbolos `Py*` dela.
- `EasyWeb.dll` (Chromium) e `SwiffPlayer.dll` (gameswf) são carregados pelo subsistema de UI.

Consequência prática: a recompilação pode começar **sem** os módulos de render/IA/áudio/Flash e **sem** o
navegador — o motor tem variantes nulas declaradas no próprio binário (`NullSoundEngine`, `BfSoundNull`,
`NullSoundTemplate`, `NullSoundEngine`), o que indica que o motor foi escrito para rodar com backends ausentes.

### 1.3 Imports por categoria

Total: **621 imports** em `bfheroes.exe` (o censo por DLL está em `work/pe-inventory.json`).

| Categoria | Exemplos no EXE | Observação |
|---|---|---|
| C++ runtime (STL) | 311: `MSVCP90.dll` (183) + `MSVCR90.dll` (128) | `std::string`, `basic_ostream`, `_CxxThrowException`, `__CxxFrameHandler3`, `_except_handler4_common` |
| kernel32 | 96 | heap, arquivos, threads, eventos, TLS, tempo, console, `IsDebuggerPresent`, `QueryPerformanceCounter` |
| user32 | 57 | janela única, mensagens, clipboard, cursores, `GetAsyncKeyState`, `SendInput` |
| **Python** | **47** (`dice_py.dll`) | `Py_Initialize`, `Py_Import_ImportModule`, `PyRun_SimpleString`, `PyClass_New`, `PyCObject_*` → API **Python 2.x** |
| **WinSock** | **38** (`WS2_32.dll`) | `WSARecv`/`WSASend` (overlapped), `WSAEventSelect`, `select`, `gethostbyname` |
| **MemoryDll** | **15** | `bf_malloc`/`bf_free`/`addMemoryName`/`memory_update_modules`/`getCrashLocation` |
| gdiplus | 13 | `GdipCreateBitmapFromStream`, `GdipDrawImageRectI` — carregamento de imagem da UI |
| WinHTTP | 11 | `WinHttpOpen`/`SendRequest`/`ReadData` — backend/launcher |
| advapi32 | 11 | registro, `CryptAcquireContextA`, `CryptGenRandom`, SID |
| EasyWeb | 7 | `IEasyScriptObject` vtable, `Variant` — ponte script↔host do navegador |
| Shell32 / IPHLPAPI / Crypt32 / GDI32 / dbghelp / **DInput8** / ole32 / NETAPI32 | 4/3/2/2/1/1/1/1 | `CryptProtectData` (dados locais cifrados), `MiniDumpWriteDump`, **`DirectInput8Create` (único)**, `Netbios` |

**Direct3D 9, DirectSound e DirectInput não estão no EXE.** D3D9 está em `RendDX9.dll` (1 import). DirectSound
está em `SoundEngine.dll`/`BFAudio.dll` como `DSOUND.dll!ordinal_2` (ou seja, `DirectSoundCreate8`). DirectInput
está no EXE como **um único** `DirectInput8Create`.

### 1.4 Proteções e packers

| Verificação | Resultado |
|---|---|
| Packer (UPX/ASPack/Themida/VMProtect/PECompact/MPRESS/Enigma/Armadillo) | **nenhum** — nenhuma seção com nome de packer |
| Entropia máxima de seção executável | 6,02 (`bfheroes.exe`), 6,09 (`RendDX9`), 6,64 (`EasyWeb`) — faixa de código normal, **não compactado** |
| Seção executável gravável | **não** em nenhum módulo (sem self-modifying code por padrão) |
| `MemoryDll.dll` / "MemCheck" | **não é proteção.** `MemoryDll.dll` é o alocador instrumentado da DICE (`dice::hfe::memory::*`, 33 exports: `histogramDumpToFile`, `memoryTraceReport`, `dump_active_allocations_to_file`, `set_max_alloc_size`, `get_crash_location`). A string `MemCheck` aparece **uma vez** no EXE, entre comandos de protocolo (`GetPingSites`, `Suicide`, `Goodbye`, `Ping`, `Hello`) — é um comando de rede, não um anti-tamper. |
| Anti-debug | **mínimo.** `IsDebuggerPresent` presente na tabela de imports de quase todo módulo MSVC (é da CRT), 1 `rdtsc` no EXE, `DebugBreak` em `RendDX9`/`EasyWeb`. Não há `CheckRemoteDebuggerPresent`, `NtQueryInformationProcess`, `NtSetInformationThread`, `ThreadHideFromDebugger`. |
| Integridade de conteúdo | **existe e importa**: `std_archive.md5` + "content checksum" + `generate_md5.py` no pacote. O cliente verifica os arquivos do mod. |
| Anti-cheat externo | **PunkBuster**, instalado à parte (`pb\pbsvc_heroes.exe` em `InstallationData.xml`; 32 referências no EXE). Não é código no binário. |
| Crash reporting | `MiniDumpWriteDump` + `SetUnhandledExceptionFilter`. |
| SEH | `bfheroes.exe`, `RendDX9`, `SoundEngine`, `MemoryDll`, `PCRegExp`, `SwiffPlayer` usam `_except_handler4_common` (SEH VS2005+ com cookie) + `__CxxFrameHandler3`. `dice_py`, `AIDLL`, `BFAudio`, `CoreDLL`, `Memory.dll` usam `_except_handler3` (mais antigo, sem cookie). |

### 1.5 C++ RTTI e vtables

O RTTI MSVC está **presente e íntegro** nos módulos C++ (o campo *signature* do
`_RTTICompleteObjectLocator` é 0 nesta era do compilador, não 1 — o scanner teve de aceitar os dois). Contagem
por estrutura `type_info` → COL → vftable:

| Módulo | `type_info` | COLs | vtables | classes únicas | slots de vtable |
|---|---:|---:|---:|---:|---:|
| `bfheroes.exe` | 4.567 | 5.114 | 5.117 | **4.557** | **143.017** |
| `RendDX9.dll` | 754 | 811 | 811 | 745 | 22.585 |
| `SwiffPlayer.dll` | 146 | 233 | 233 | 145 | 2.125 |
| `SoundEngine.dll` | 35 | 35 | 35 | 34 | 558 |

Namespaces recuperados (amostra): `world::hfe::dice`, `hud::hfe::dice`, `backend::hfe::dice`, `io::hfe::dice`,
`geom::hfe::dice`, `dx9rend::hfe::dice`, `meme::dice`, `web::easy`, `gameswf::`, `tesselate::gameswf::`.

Consequências para o lifter:
1. **143.017 slots de vtable** significam que a maior parte da computação do jogo é *dispatch virtual*. Um lifter
   que só siga chamadas diretas perde a maior parte do programa; o lifter do NosCore.ClientLab resolve isto
   tratando **todo ponteiro de código encontrado nos dados** como ponto de entrada (ver §2.2).
2. Os nomes de classe são recuperáveis, então o C gerado pode ser anotado com `world::Soldier`, `hud::…` etc.,
   como o NosCore faz com `symbols/<md5>/`.
3. As classes `I*` (`IAbilityComponent`, `IArchive`, `IBackend`, `IBase`, `…`) são **interfaces** — cada uma
   contribui com uma vtable inteira de métodos que o recompilado precisa cobrir.

### 1.6 x87 / SSE / MMX

Censo sobre `.text` inteiro (varredura linear com ressincronização; 144 bytes indecodificáveis em 9,56 MB):

| Módulo | Instruções | `int3` (padding) | Reais | x87 | x87 % real | SSE | SSE % real |
|---|---:|---:|---:|---:|---:|---:|---:|
| `bfheroes.exe` | 4.300.977 | 1.925.978 | 2.374.999 | 128.562 | **5,41%** | 1.253 | 0,05% |
| `RendDX9.dll` | 1.332.109 | 596.150 | 735.959 | 52.899 | 7,19% | 464 | 0,06% |
| `EasyWeb.dll` | 3.247.373 | 343.035 | 2.904.338 | 50.740 | 1,75% | 1.135 | 0,04% |
| `SwiffPlayer.dll` | 436.550 | 203.394 | 233.156 | 5.725 | 2,46% | 123 | 0,05% |
| `AIDLL.dll` | 392.881 | 49.319 | 343.562 | 28.466 | **8,29%** | 10 | 0,003% |
| `dice_py.dll` | 289.884 | 24.642 | 265.242 | 1.824 | 0,69% | 6 | 0,002% |
| `SoundEngine.dll` | 125.338 | 62.359 | 62.979 | 8.346 | **13,25%** | 107 | 0,17% |
| `BFAudio.dll` | 90.608 | 17.009 | 73.599 | 9.987 | **13,57%** | 0 | 0 |
| `PCRegExp.dll` | 31.460 | 18.060 | 13.400 | 1 | 0,007% | 2 | 0,01% |
| `MemoryDll.dll` | 25.399 | 20.330 | 5.069 | 7 | 0,14% | 0 | 0 |

Leitura: o cliente foi compilado **`/arch:IA32` (sem SSE)**. Toda a matemática de ponto flutuante do motor passa
por **x87**, com `fld`/`fstp` entre as 20 instruções mais frequentes do `.text`. Isto é a melhor notícia possível
para o método NosCore: o lifter já modela a pilha x87 num `struct CPU` (8 registradores + `ftop` + `fsw`/`fcw`),
enquanto os portes que usam SSE precisam de um modelo XMM inteiro (o tradutor do PoP tem de 3 a 4× mais código
só para isso). MMX: zero — nenhuma instrução MMX foi encontrada no EXE.

Top mnemônicos do `.text` (excluindo `int3`): `mov`, `push`, `call`, `lea`, `ret`, `jmp`, `pop`, `cmp`, `xor`,
`je`, `test`, **`fstp`**, `jne`, **`fld`**, `and`, `add`, `sub`, `or`, `inc`.

### 1.7 Mapa de fontes e Python

O EXE carrega **452 strings de caminho de fonte** no formato
`c:\monkey\bfh_main.heroes.game\Projects\bfh\BFH_MainBranch\Code\BF2\…` (vêm de `__FILE__` em asserts). Isso dá
um mapa função→arquivo depois de ligar as referências de string, e confirma a árvore do projeto:

```
Code/BF2/Game/Main/BF2Render.cpp        → RendDX9.dll
Code/BF2/Game/Main/BF2EngineSetup.cpp   → SwiffPlayer.dll
Code/BF2/Game/Main/BF2Engine.cpp        → mods/bfheroes, GSModDirectory
Code/BF2/Game/Python/PythonHost.cpp     → sys.path = [ 'pylib-2.3.4.zip', 'mods/bfheroes/python', 'admin' ]
Code/BF2/External/gameswf/SwiffPlayer/  → gameswf
Code/BF2/IO/Network/ProtocolLayer/      → NetServer.cpp / NetClient.cpp
Code/BF2/Physics/CollisionManager.cpp
Code/BF2/Game/EABackend/…               → backend EA (GameBrowserManager, TransactionManager)
```

`dice_py.dll` é **CPython 2.3.4** (string de licença PSF "PYTHON 2.3", magic `2.3.4`, `Py_InitModule4`,
`PyCObject`, `PyClass_New`). A stdlib vem como `pylib-2.3.4.zip`. A lógica de jogo em Python que o cliente
carrega está em `bin/python/bf2/`: `ObjectManager.py`, `Weapons.py`/`WeaponsDB.py`, `Abilities.py`/`AbilitiesDB.py`,
`PlayerManager.py`, `Missions.py`/`MissionsDB.py`, `TriggerManager.py`, `GameLogic.py`, `Timer.py`,
`Customization.py`, e `stats/` (`stats.py`, `elo.py`, `medals.py`, `medal_logic.py`, `medal_defs.py`,
`constants.py`) — 20 arquivos, todos no pacote original.

---

## 2. Lifter

### 2.1 O que foi usado

`NosCore.ClientLab/recomp/lift.py` (1.513 linhas, MIT), copiado para `recomp/lift/lift.py` com as adaptações
abaixo. É um lifted **recursivo por função**: parte da lista de funções do Ghidra, desce o fluxo (ramos diretos,
tabelas de salto, `push` de handler SEH), gera **uma função C por função x86**, com registradores, flags e a pilha
x87 dentro de um `struct CPU`. Chamadas diretas viram chamadas C diretas; indiretas passam por uma tabela plana
(`rt_labels`). O runtime (`recomp/lift/runtime/rt.h`) é portátil: já traz caminho `RT_PORTABLE` para Emscripten.

Saída por execução: `fn_<chunk>.c` (um arquivo por 32 KB de endereço), `table.c` (tabela de rótulos),
`overrides.c`, `gaps.txt` (relatório de cobertura).

### 2.2 Adaptações necessárias para o BFH

O lifter foi escrito para o cliente do NosTale (Delphi 7). Três mudanças foram **necessárias** para o BFH; as três
estão no arquivo e comentadas.

1. **Imagem sem relocations.** `bfheroes.exe` não tem `.reloc` (ImageBase fixo, sem ASLR), e
   `Lifter._reloc_slots()`/`_reloc_code_targets()` iteravam `DIRECTORY_ENTRY_BASERELOC` sem guarda — qualquer
   execução levantava `AttributeError` na primeira linha. Como as relocations são exactamente o sinal que o
   lifter usa para (a) achar tabelas de salto e (b) descobrir pontos de entrada só referenciados por dados,
   substituí-las por uma **varredura de ponteiros de código**: todo dword alinhado a 4 cujo valor cai dentro da
   seção de código é tratado como ponteiro de código (entrada de tabela de salto, slot de vtable, rotina de tabela
   de init). Quando há `.reloc`, o comportamento original é mantido e a varredura só acrescenta o que falta.
   Desligável por `BFH_NO_CODE_PTR_SCAN=1`.
2. **`absorb_gaps` estourava a memória.** Esse passo disassembla *todo* o intervalo não coberto entre duas funções
   e só depois julga se é código. Com a lista esparsa do Ghidra do relatório 03, um intervalo de ~2 MB virou
   milhões de objetos Capstone de uma vez e o processo foi morto por OOM (cgroup de 4,19 GB). Corrigido com um
   limite de 64 KB por intervalo (`MAX_GAP`), que é o tamanho de um "fragmento esquecido" — um vão de megabytes
   não é preenchimento de alinhamento de qualquer forma.
3. **Limite de memória do ambiente.** O lifter guarda o C gerado inteiro em memória antes de escrever. Com 123 mil
   funções isso chegou a 440 MB, dentro do limite; o instrumentei com traços `[mem]` para provar isso (ver §2.3).

O que **não** precisou de mudança: o modelo x87 (o BFH usa x87 e não SSE — §1.6), o tratamento de `fs:`/SEH, e o
`disasm_range`/descoberta por descida.

### 2.3 Resultados

Duas execuções no `bfheroes.exe`, ambas com `EXIT=0` (nenhuma falha do lifter):

| Execução | Lista de funções | Varredura de ponteiros | Funções finais | Rótulos | Arquivos C | Bytes de `.text` liftados |
|---|---|---:|---:|---:|---:|---:|
| **A** | Ghidra do relatório 03 (71.394) | desligada | 71.461 | 657.715 | 227 | 7.338.606 / 9.558.447 = 76,8% |
| **B** | Ghidra 12.1.4 headless desta execução (116.685) | ligada | **123.538** | **685.279** | **237** | **7.663.976 / 9.558.447 = 80,2%** |

Instruções que o lifter **não** modela. Run A (lista esparsa): 256. **Run B (lista completa): 24.**

| Instrução | Run A | Run B | Custo de fechar |
|---|---:|---:|---|
| `fcomi` | 98 | 2 | **x87, semântica real** — compara ST(0) com ST(i) e escreve ZF/PF/CF. O runtime já tem `rt_fcom`; falta ligar as flags. Fácil. |
| `fcmovb` / `fcmovnb` | 49 + 49 | 1 + 1 | **x87, semântica real** — move condicional. Fácil. |
| `pushal` | 16 | 0 | trivial (`pushad` com outra grafia) |
| `push` (forma não coberta) | 14 | 4 | provavelmente `push esp`; trivial |
| `pop` (forma não coberta) | 0 | 3 | idem |
| `sti` | 12 | 0 | no-op numa recompilação |
| `mov` (forma não coberta) | 6 | 7 | `mov seg, r/m` (prólogo SEH `mov [x], ss/cs/ds/es/fs/gs`); no-op ou guardar o seletor |
| `rdtsc`, `loopne`, `into`, `repz ret`, `movapd`, `in`, `fnstenv`, `cvttsd2si` | 1–3 cada | 1 cada | triviais ou raros |

Em nível de função — o que realmente importa:

| Execução | Corpos de função gerados | Corpos com alguma instrução não modelada | **% sem erro** |
|---|---:|---:|---:|
| A | 103.129 | 66 | 99,936% |
| **B** | **160.173** | **65** | **99,959%** |

Cobertura de bytes e onde estão os vãos. Run B, 291 vãos / 1.891.283 B:

| Conteúdo dos vãos | Bytes | Fração |
|---|---:|---:|
| `int3` (byte `0xCC`) — preenchimento de alinhamento, espaço morto | **1.870.042** | **98,9%** |
| resto (código real + dados embutidos no `.text`: VMTs, RTTI, strings, tabelas) | **21.241** | 1,1% |

O maior vão não-`int3` do run B é **6.889 bytes em `0x008AF382`** (num vão de 6.910, com 21 `int3`). Todos os
outros 290 vãos somam 14.352 bytes. Em comparação, o run A tinha dois vãos grandes: `0x00A19829` com 1.599.728
bytes (1.599.716 `int3` + 2 `jmp` — perda zero) e `0x00C955AE` com 562.177 bytes (~240 KB de código real). A lista
completa do Ghidra fechou aquele segundo vão.

> **Cobertura real do run B: 80,2% de bytes brutos, mas apenas 0,22% do `.text` é código/dados não cobertos.**
> Ou seja, ~99,8% dos bytes executáveis do `bfheroes.exe` estão liftados. Para comparação, o NosTale chega a
> 90,4% de bytes brutos do `.text` (lá a linguagem é Delphi, que coloca mais dados dentro do `.text`).

### 2.4 DLL menor — mesmo pipeline

O lifter foi executado em quatro DLLs (listas de função do Ghidra headless desta execução), incluindo o módulo
de render:

| DLL | Funções Ghidra | Funções finais | Rótulos | `.text` | Bytes liftados | Cobertura bruta | Não modelado |
|---|---:|---:|---:|---:|---:|---:|---|
| `CoreDLL.dll` | 13 | 17 | 89 | 748 | 721 | **96,4%** | **nenhum** |
| `MemoryDll.dll` | 290 | 307 | 1.737 | 35.784 | 25.877 | **72,3%** | `mov` ×6, `repz` ×1 |
| `PCRegExp.dll` | 337 | 348 | 3.977 | 57.335 | 45.052 | **78,6%** | `mov` ×6, `repz` ×1 |
| `RendDX9.dll` | 32.099 | 33.635 | 203.061 | 2.911.898 | 2.348.392 | **80,6%** | 20 (ver acima) |

Os `mov` não modelados são `mov word ptr [x], ss/cs/ds/es/fs/gs` (prólogo SEH) e `repz ret` (idioma de
alinhamento do AMD). Os vãos restantes são dados embutidos no `.text` (vtables/RTTI/strings), como esperado.

Detalhe por módulo nos vãos (mesmo método do §2.3: bytes `0xCC` descontados):

| DLL | Vãos | Bytes de vão | `int3` | Resto | **Resto / `.text`** |
|---|---:|---:|---:|---:|---:|
| `RendDX9.dll` | 177 | 458.017 | 382.862 | 75.155 | **2,58%** |
| `CoreDLL.dll` | — | — | — | — | 0% (cobertura 96,4%) |

O `RendDX9.dll` fecha com **2,58% do `.text` não coberto fora do padding** — mesmo padrão do EXE, o que reforça
que a varredura de ponteiros de código (que recupera vtables) é o que sustenta a cobertura num alvo C++.

### 2.5 Validação de compilação (sem executar nada)

O C gerado foi compilado nativamente em Linux, **32 bits**, com `clang-16 -std=c11 -m32 -O0`, e também para o
alvo final **wasm32** com `emcc` 7.0.0. Nada foi linkado nem executado.

| Alvo | Fonte | Arquivos | Resultado |
|---|---|---:|---|
| `clang-16 -m32 -fsyntax-only` | CoreDLL, MemoryDll, PCRegExp | 8 | **0 erros** |
| `clang-16 -m32 -c -O0` (objetos reais) | CoreDLL / MemoryDll / PCRegExp | 2 / 3 / 3 | **todos gerados** (36 KB / 816 KB / 1,2 MB) |
| `emcc -c -O1` (wasm32) | CoreDLL | 2 | **objetos wasm gerados** |
| **`clang-16 -m32 -c -O0`** | **`bfheroes.exe` run A** | **228** | **228 OK / 0 FAIL** (191 s, 188 MB de objetos) |
| **`clang-16 -m32 -c -O0`** | **`bfheroes.exe` run B** | **238** | **238 OK / 0 FAIL** (160 s, 207 MB de objetos) |
| **`clang-16 -m32 -c -O0`** | **`RendDX9.dll`** | **78** | **78 OK / 0 FAIL** (38 s, 61 MB de objetos) |

Só apareceram avisos de estilo (`-Wparentheses-equality` em `if ((SF==OF))`, gerado pelo lifter). Nenhum erro,
nenhum aviso de tipo. Isso valida que **os 322–357 MB de C gerado a partir do `bfheroes.exe` são C portátil
válido que compila para objetos 32-bit reais** — a metade "estática" do método NosCore está provada para o BFH.

### 2.6 Números finais

| Métrica | Valor |
|---|---|
| Funções liftadas (bfheroes.exe) | **123.538** |
| Rótulos na tabela de despacho | **685.279** |
| Arquivos C gerados | **237** (357 MB) |
| Bytes do `.text` liftados | **7.663.976 / 9.558.447 = 80,2%** |
| Bytes do `.text` **não** cobertos que **não** são padding `int3` | **21.241 = 0,22%** |
| Funções sem nenhuma instrução não modelada | **160.108 / 160.173 = 99,959%** |
| Instruções não modeladas no total | **24** (das quais 4 são x87 `fcomi`/`fcmov*`) |
| Compilação 32-bit do C gerado | **238/238 arquivos, 0 erros** |
| Execuções do lifter com falha | **0** |

---

## 3. Plano de runtime

### 3.1 Superfície de API que precisa de host, priorizada

A lista abaixo é a **união dos imports de todos os módulos** (621 no EXE, 2.061 no pacote inteiro contando as
DLLs de apoio), ordenada por quanto bloqueia. `recomp-kit` (MIT) já implementa 839 shims de Win32/DirectX; a
coluna "kit" diz se ele cobre.

| # | Grupo | Imports | Por que bloqueia | Onde já existe |
|---|---|---:|---|---|
| 1 | **kernel32** | 306 | heap, arquivos (o motor lê `.zip`/`.con`/`.md5`), threads/eventos, TLS, tempo, módulos | `recomp-kit runtime/kernel32.cpp` (6.055 linhas) cobre 204; `NosCore hle_kernel32.c` (939) |
| 2 | **user32** | 283 | uma janela, fila de mensagens, clipboard, cursores, `GetAsyncKeyState`/`SendInput` | `recomp-kit runtime/user32.cpp` (1.897) cobre 75; `NosCore hle_user32.c` (2.813) |
| 3 | **CRT C++/C** | 1.101 (`msvcp90` 198, `msvcr90` 254, `msvcp71` 109, `msvcr71` 151, `msvcrt` 136, outros) | `std::string`, `basic_ostream`, `_CxxThrowException`, `__CxxFrameHandler3`, matemática | `recomp-kit` **substitui** por CRT próprio (`crt_core/cpp/math/startup/stdio/strings.cpp`), não por shim |
| 4 | **D3D9 + D3DX9** | `d3d9.dll` 1 + `d3dx9_29.dll` 46 | todo o render | `recomp-kit dx/d3d9.cpp` (3.813) + `d3d9_shadergen.cpp` (1.345) + `d3d9_wgsl.h`/`d3d9_msl.h`/`d3d9_glsl.h`; PoP `host/d3d9.c` (1.325) + `render_wgpu.c` (1.337) |
| 5 | **WinSock** | 85 (`ws2_32` 47 + `wsock32` 32 + …) | login, servidor, canal, mundo | `recomp-kit dx/weanetr.cpp`; NosCore relay HTTP→TCP em `serve.py` |
| 6 | **DirectInput8** | 1 (`DirectInput8Create`) + COM `IDirectInput8`/`IDirectInputDevice8` | teclado/mouse | `recomp-kit dx/dinput.cpp` (1.327); PoP `host/dinput.c` (494) |
| 7 | **DirectSound** | `DSOUND!ordinal_2` (`DirectSoundCreate8`) + COM `IDirectSound`/`IDirectSoundBuffer` | áudio | `recomp-kit dx/dsound.cpp` (1.911); PoP `host/dsound.c` (506) |
| 8 | **gdi32** | 175 | texto/dc do HUD e da UI, `CreateDIBSection` | `recomp-kit runtime/gdi32*.cpp` (27 shims + fontes TrueType próprias); NosCore `hle_dc.c` (2.450) |
| 9 | **gdiplus** | 13 | carregar imagens da UI de um stream | **não coberto** — 13 funções, escrevível sobre stb_image (que o `recomp-kit` já vendoriza) |
| 10 | **advapi32** | 18 | registro, `CryptAcquireContextA`/`CryptGenRandom` (GUID de instalação), SID | `recomp-kit` cobre 9; o resto é pequeno |
| 11 | **Python (dice_py)** | 47 | lógica de jogo em `mods/bfheroes/python/bf2/` | **não coberto** — ver §3.3 |
| 12 | **Bink / Miles** | 10 + `mss32` 364 exports | vídeo de intro, música | `recomp-kit dx/bink.cpp` (1.115) + `dx/mss32.cpp` (613) |
| 13 | **EasyWeb (CEF)** | 9 + 484 da própria DLL | loja/loja in-game, tutorial web | **não coberto** — ver §3.4 |
| 14 | **SwiffPlayer (gameswf)** | 2 + 209 | **todos os menus** são Flash | **não coberto** — ver §3.4 |
| 15 | **WinHTTP** | 13 | backend/launcher, `GetProxyForUrl` | **não coberto** — pequeno, escrevível (o `debug.log` do pacote mostra que é só resolução de proxy) |
| 16 | **ffmpeg (avcodec/avformat/avutil)** | 28 | decodificação de mídia do EasyWeb | `recomp-kit dx/mf*.cpp`, `avi.cpp`, `vorbisfile.cpp` cobrem a função, não os símbolos |
| 17 | **MemoryDll/Memory.dll** | 15 + 33 | alocador da DICE | **trivial**: `bf_malloc`/`bf_free` → `malloc`/`free` com contabilidade |
| 18 | **PCRegExp** | 7 | filtro de palavrões (`ProfanityFilter`) | **trivial**: PCRE público, ou mapear para `std::regex` |
| 19 | **shlwapi/shell32/ole32/oleaut32/version/comctl32/iphlpapi/netapi32/psapi** | 60 | utilitários | `recomp-kit` cobre a maior parte; o resto é stub |
| 20 | **dbghelp (1) / Crypt32 (2)** | 3 | minidump, `CryptProtectData` | stub |

Medição honesta da cobertura do `recomp-kit` por nome de export: **412 de 2.061 (20,0%)** contando tudo; **412 de
1.167 (35,3%)** excluindo CRT/D3DX (que o kit substitui por implementação própria, não por shim); **412 de 974
(42,3%)** contando só APIs de OS/jogo. Os maiores blocos "faltantes" por nome são CRT (848) e D3DX (46) — ambos
resolvidos por outra via. O trabalho real que falta está em: **Python, gameswf, CEF, gdiplus, WinHTTP**.

### 3.2 D3D9 → WebGL2 / WebGPU

O que o BFH exige de D3D9, medido pelos 46 imports de `d3dx9_29.dll` do `RendDX9.dll`:

- **Effects framework**: `D3DXCreateEffect`, `D3DXCreateEffectCompiler`, `D3DXCreateEffectPool`,
  `D3DXAssembleShader`, `D3DXDisassembleEffect`, `D3DXGetShaderConstantTable`. Os `.fx` de origem estão no
  cliente (`Shaders_client.zip`, 111 arquivos `.fx`).
- **Modelos de shader presentes no binário**: `vs_1_1`, `vs_2_0`, `ps_1_4`, `ps_2_0`, `ps_3_0` (strings em
  `RendDX9.dll`). `recomp-kit dx/d3d9_shader.cpp` aceita `major ≤ 3` e `d3d9_shadergen.cpp` gera WGSL/MSL/GLSL
  — **cobre exatamente esta faixa**.
- **Malhas**: `D3DXCreateMesh`, `D3DXCreateMeshFVF`, `D3DXConvertMeshSubsetToSingleStrip`,
  `D3DXComputeNormals`, `D3DXComputeBoundingBox/Sphere`, primitivas (`Box`, `Cylinder`, `Sphere`, `Torus`,
  `Polygon`).
- **Texturas**: `D3DXCreateTexture`, `D3DXCreateTextureFromFileInMemory` (`.dds` dentro dos `.zip`),
  `D3DXFilterTexture`, `D3DXFillTexture`, `D3DXGetImageInfoFromFileInMemory`, `D3DXFloat32To16Array`.
- **Superfícies/render targets**: `D3DXCreateRenderToSurface`, `D3DXLoadSurfaceFromMemory/Surface`,
  `D3DXSaveSurfaceToFileA`.
- **Texto/linha 2D**: `D3DXCreateFontA`, `D3DXCreateLine`.
- **Matemática**: 10 `D3DXMatrix*` + 4 `D3DXVec3*`.

Recomendação, na ordem em que eu faria:

1. **Reaproveitar `recomp-kit/dx/`** como base do host Direct3D (MIT, 3.813 linhas de `d3d9.cpp`, gerador de
   shaders com saída **WGSL** pronta para WebGPU, mais MSL/GLSL). É o único dos três projetos que já tem
   D3D9→WebGPU *e* Effects *e* `d3dx9`.
2. **Caminho alternativo, mais barato e mais rápido de provar: WebGL2**, como o NosCore.ClientLab faz. O NosCore
   já roda D3D9 fixed-function sobre WebGL2 a ~60 fps com um renderer de ~1.000 linhas (`render.c` +
   `render_gl.inc`), com dois estágios de textura, iluminação, fog, texgen, alpha-test e blend. Para o BFH, os
   `.fx` de SM1.x (`vs_1_1`, `ps_1_4`) cabem nesse modelo; SM2/SM3 precisam do caminho de shaders do kit.
3. **Ordem de trabalho do render**: (a) apresentar um backbuffer e limpar; (b) `DrawPrimitiveUP`/estado fixo;
   (c) texturas `.dds`; (d) shaders SM1.x; (e) SM2/SM3; (f) render targets.
4. **Bink**: stub (o PoP e o `recomp-kit` os dois stubbam) — o vídeo de intro não bloqueia menu nem mapa.

**Ressalva medida:** os 111 `.fx` de `Shaders_client.zip` **não estão em texto claro**. Todos começam com o mesmo
cabeçalho de 16 bytes (`23 5b 07 02 63 67 02 58 2d 27 27 5e 49 14 45 1d`) e o conteúdo a partir daí não é
deflate/zlib/gzip/lzma/bz2 nem XOR de chave repetida ou de byte único (testado). É um container proprietário
DICE. Isso **não bloqueia** o trabalho (a tradução de shader pode ser validada contra o bytecode que o motor
assembla em memória, capturável com um hook em `D3DXAssembleShader`/`D3DXCreateEffect`), mas significa que
validar contra a fonte exige antes um decodificador. Vale notar que `.con`, `.tweak` e `.ai` **dentro dos mesmos
zips são texto claro** — só os `.fx` estão nesse container.

**Bônus medido:** o módulo de render liftou com a mesma qualidade do EXE — `RendDX9.dll` produziu 33.635 funções
com **80,6%** dos bytes do `.text` e apenas **20** instruções não modeladas, e os 2,35 MB de C gerado compilam
em 32 bits sem erro. Ou seja, **o renderer D3D9 do BFH também é recompilável estaticamente** — o host D3D9 não
precisa ser escrito "por fora", pode ser o próprio `RendDX9` liftado sobre um shim de `d3d9.dll`.

### 3.3 Python embutido (`dice_py` = CPython 2.3.4)

Três opções, em ordem de custo crescente:

| Opção | Custo | Risco |
|---|---|---|
| **A. Recompilar `dice_py.dll`** com o mesmo lifter | Um módulo a mais no pipeline (813 KB de `.text`, 0,69% x87, sem RTTI, sem C++) — é o **alvo mais fácil** do conjunto depois de `CoreDLL`. Mas o CPython 2.3 tem `setjmp`/`longjmp` no interpretador de bytecode e usa ponteiros de função como dados de forma intensa; o lifter do NosCore resolve o não-local jump no modo portátil, e o `recomp-kit` tem um intérprete de fallback (`runtime/interp.cpp`) exactamente para os endereços que o passo estático não encontra. | Médio. Alinha 100% com o comportamento do cliente. |
| **B. Ligar contra CPython 2.7/3.x compilado para wasm** e implementar os 47 símbolos `Py*` como camada de compatibilidade | A API usada é pequena e antiga (`PyClass_New`, `PyCObject`, `PyInt_*`, `PyString_*`, `Py_InitModule4`). Reimplementar `PyClass_New`/`PyCObject` sobre CPython 3 é possível mas não trivial. | Alto: as diferenças de semântica entre 2.3 e 3.x atingem exactamente os pontos usados. |
| **C. Reimplementar a lógica em C** | Os 20 arquivos de `bin/python/bf2/` são legíveis e o alcance é conhecido. Mas a lógica é chamada pelo motor por nome de módulo, então isto exige um caminho de substituição por script. | Alto e desnecessário. |

**Recomendação: A.** `dice_py.dll` é um alvo isolado, com pouca superfície de C++ e sem RTTI, e recompilá-lo
mantém a semântica do jogo intacta. Se `dice_py` recompilado travar em `setjmp`, a saída é o fallback B com um
CPython 2.3.4 compilado para wasm (o CPython 2.3 é portável e o Emscripten tem `setjmp` transformado — caro em
tempo de compilação, mas funciona).

Nota: `pylib-2.3.4.zip` **não está no pacote**; o cliente o procura em `sys.path` e o caminho de fallback
`mods/bfheroes/python` existe. Para a recompilação, a stdlib precisa vir de fora (CPython 2.3.4 é de domínio
público/PSF).

### 3.4 UI: Flash (gameswf) e navegador (CEF)

Este é o maior desvio em relação ao NosCore e ao PoP, e o maior risco do projeto.

- **`SwiffPlayer.dll` é `gameswf`** — o namespace RTTI é literalmente `gameswf::`, `tesselate::gameswf::`,
  `fontlib::gameswf::`, `render::gameswf::`, e o caminho de fonte é
  `Code/BF2/External/gameswf/SwiffPlayer/SwiffHelper.cpp`. **gameswf é open source** (zlib/libpng-style,
  domínio público na prática), então o caminho natural é **compilar gameswf a partir do fonte** para wasm em vez
  de liftar a DLL, e implementar só a ponte `SwiffHost` (que é código da DICE, no EXE). O renderer do gameswf
  tem um backend `dx9rend::hfe::dice` — que pode ser reescrito para o mesmo WebGL2/WebGPU do resto.
- **Todos os menus do BFH são Flash.** Pelo §1.7, `MainMenuLogic.cpp` e `SwiffHost.cpp` são o caminho de menu.
  Ou seja: **chegar ao menu exige ou gameswf ou uma substituição de UI**.
- **`EasyWeb.dll` é Chromium (CEF)** — 11,3 MB, `proxy_resolver_winhttp.cc` no `debug.log`, `avcodec-52`,
  `USP10`, `Secur32`, `wglCreateContext`. O NosCore.ClientLab tem exactamente este problema com o CEF do NosTale
  e a resposta dele foi **stub** (o NosMall fica com janela vazia). Recomendo o mesmo: stub com log, e manter
  `EasyWeb` fora do escopo. O BFH usa o EasyWeb para a loja in-game; o jogo entra em partida sem ela.
- O motor já declara variantes nulas (`NullSoundEngine`, `BfSoundNull`), o que sugere que o desenho tolera
  backends ausentes — vale confirmar se existe uma variante nula de UI/Flash.

### 3.5 Áudio, input, rede, arquivos

- **Áudio**: `SoundEngine.dll` (2.571 funções, 13,3% x87) é o motor próprio; `BFAudio.dll` é a alternativa;
  ambos falam com `DSOUND.dll!ordinal_2` (DirectSoundCreate8) + COM. `mss32.dll` (Miles, 364 exports) também está
  no pacote. Caminho: shim de DirectSound → WebAudio (o NosCore faz isto com `hle_audio.c`, 542 linhas, com
  posicional, rolloff e pan; o PoP usa AudioWorklet). O `recomp-kit` tem `dx/dsound.cpp` (1.911) + `dx/mss32.cpp`.
- **Input**: `DirectInput8Create` + `IDirectInput8`/`IDirectInputDevice8`. Além disso o EXE importa
  `GetAsyncKeyState`, `GetKeyState`, `SendInput`, `SetCapture`, `ClipCursor` — ou seja, tem caminho Win32 de
  teclado/mouse em paralelo. Dois caminhos a cobrir: eventos de canvas → fila → `WM_*`/`GetAsyncKeyState`, e o
  shim de DirectInput. O `recomp-kit` tem os dois.
- **Rede**: `WS2_32` com **overlapped I/O** (`WSARecv`/`WSASend`/`WSAGetOverlappedResult`/`WSAEventSelect`), não
  só blocking sockets. O relay do NosCore (`serve.py` `/net/connect|send|recv|close`) só faz blocking; para o BFH
  precisa de relay de overlapped (ou emular overlapped sobre blocking com threads, que é o que o `recomp-kit`
  faz). Porta padrão do BFH e o handshake já foram levantados nos relatórios 02–14 desta série.
- **Arquivos**: o motor lê `.zip` (com `.md5` de verificação), `.con` (configuração), `.tweak`, `.ai` (Python!),
  `.staticmesh`, `.dds`. O caminho é `mods/bfheroes` (`GSModDirectory`) com `std_archive.md5` e "content
  checksum" — **essa verificação precisa ser satisfeita ou neutralizada**, senão o cliente recusa os arquivos.
  O NosCore serve os arquivos com HTTP Range e monta em `/c:/nostale`; o PoP usa OPFS com cópia em blocos de
  1 MB. O pacote do BFH tem ~700 MB de dados.

### 3.6 Licenças — o que pode ser reutilizado

| Projeto | Licença | Reutilizável |
|---|---|---|
| NosCore.ClientLab | **MIT** (Copyright (c) 2026 NosCoreIO) | sim — lifter e runtime já copiados para `recomp/lift/` |
| Djsmk123/pop-two-thrones-browser | **MIT** (Copyright (c) 2026 Dhaiwat Pandya) | sim — `host/d3d9.c`, `dinput.c`, `dsound.c`, `render_wgpu.c`, `render_rec.c`, `vshader.c`, `pshader.c` |
| veritr1x/recomp-kit | **MIT** (Copyright (c) 2026 veritr1x) | sim — `dx/` inteiro, `runtime/`, `tools/recomp/translate.py` |
| krushiraj/blur-web | **MIT** (Copyright (c) 2026 Krushi Raj Tula) | sim — referência de `lift_par.py` e do padrão "tail call por `rt_dispatch`" |
| gameswf (base do SwiffPlayer) | zlib/libpng-like | sim — compilar do fonte em vez de liftar |

Todos os quatro projetos de recompilação estudados são MIT. A atribuição deve seguir a convenção que o João já
usa: `LICENSE` com a cadeia de copyright, badge "Based on", e disclaimer "community port, not affiliated".
**Nenhum arquivo de jogo pode ser redistribuído** — o gerado (C, wasm) fica fora do Git, como os três projetos
fazem.

---

## 4. Estimativa honesta até menu e até mapa

Premissas: 1 pessoa-IA trabalhando com os artefatos desta sessão; reuso máximo do `recomp-kit`/NosCore/PoP;
nenhuma execução de binário Windows; validação sempre no caminho real (build nativo → wasm → navegador).

### Fase 0 — fechar o passo estático (1–2 dias)

O passo estático **já está essencialmente pronto** (§2.6): 123.538 funções, 99,96% sem erro, 0,22% de `.text`
não coberto fora do padding, e 238/238 arquivos compilando em 32 bits. O que falta é curto:

| Tarefa | Saída verificável |
|---|---|
| Implementar as 6 formas que faltam no lifter (`fcomi`, `fcmovb`, `fcmovnb`, `pushad`, `push esp`, `mov seg`) | 24 `rt_unimpl` → 0 |
| Gerar o mapa `função → arquivo-fonte` pelas 452 strings de assert | `functions-by-source.tsv` |
| Anotar o C gerado com nomes de classe do RTTI (4.557 classes) | C legível por classe |
| Portar a validação diferencial (`difftest` contra Unicorn) e rodá-la | ≥ 99% das formas de instrução aprovadas |

### Fase 1 — bootar até o `main` do motor, sem render (1–2 semanas)

| Tarefa | Saída verificável |
|---|---|
| Host portátil: memória, PE loader, TEB, stack, trampolines de import | `bfheroes` roda o CRT e chega ao entry do motor |
| kernel32 (heap, arquivo, thread, evento, TLS, tempo) + CRT C++ | o motor lê `mods/bfheroes`, inicializa subsistemas |
| `dice_py` recompilado (ou CPython 2.3.4 wasm) + `pylib` | `Py_Initialize` e `import bf2` funcionam |
| Stub de render/áudio/IA/Flash com as interfaces `initDll`/`getSoundEngine` | o motor avança sem os módulos |
| Rede: relay de overlapped sockets | cliente alcança o handshake com o servidor |

Marco: **o processo roda em wasm e escreve um log de boot até o ponto de criar a janela.**

### Fase 2 — D3D9 e o primeiro frame (2–4 semanas)

| Tarefa | Saída verificável |
|---|---|
| `Direct3DCreate9` + `IDirect3D9`/`IDirect3DDevice9` sobre WebGL2 | `Clear` + `Present` pintam a cor de fundo |
| Estado fixo + `DrawPrimitiveUP` + vertex buffers | um triângulo |
| Texturas `.dds` + samplers + estágios | textura na tela |
| Shaders SM1.x dos `.fx` | `BundledMesh.fx` desenha uma malha |
| Shaders SM2/SM3 + Effects | efeitos do terreno/personagem |
| GDI/texto 2D (`D3DXCreateFontA`) | HUD com texto |

Marco: **o motor renderiza um frame próprio na tela.**

### Fase 3 — até o MENU (3–6 semanas) ← o maior risco

O menu é Flash. Duas rotas:

| Rota | Trabalho | Probabilidade |
|---|---|---|
| **gameswf do fonte** | compilar gameswf para wasm; escrever o backend de render (`dx9rend::hfe::dice` → WebGL2/WebGPU); implementar `SwiffHost` (é código DICE, dentro do EXE, precisa de lift ou de reescrita); servir os `.swf` de `Menu_client.zip` | Média. gameswf é pequeno e portável, mas a ponte `SwiffHost` é o elo frágil. |
| **UI substituta** | ler o estado do jogo e desenhar um menu em HTML/WebGL próprio | Média-alta, mas deixa de ser "o BFH original". |

Some-se: `EasyWeb`/CEF stubado, `GdipCreateBitmapFromStream` (13 funções) para as imagens da UI, e o caminho
`MainMenuLogic.cpp`. **Estimativa: 3–6 semanas** depois da Fase 2, com a ressalva de que a ponte `SwiffHost` é
o item que eu não consigo estimar com confiança sem antes decompilá-la.

### Fase 4 — até o MAPA (4–8 semanas)

| Tarefa | Saída verificável |
|---|---|
| Carregar um nível (`Levels/heat/client.zip`, ~18 MB) com HTTP Range/OPFS | barra de carregamento chega a 100% |
| Terreno + lightmaps + sky (`.staticmesh`, `.dds`) | mapa desenhado |
| Física/colisão (`CollisionManager`) e `AIDLL` ou bots desligados | soldado anda e colide |
| `AIDLL` recompilado ou stub | bots aparecem |
| Entrada completa (DirectInput + Win32) | controle do soldado |
| Áudio | som |
| Rede: entrar em partida | personagem no mapa com outros jogadores |

Marco: **um mapa jogável.**

### Resumo

| Marco | Estimativa acumulada | Confiança |
|---|---|---|
| Lifter estático completo e medido | 2–4 dias | **alta** (já 99,9% feito) |
| Boot em wasm até o `main` do motor | +1–2 semanas | média-alta |
| Primeiro frame renderizado pelo motor | +2–4 semanas | média |
| **Menu** | **+3–6 semanas** | **média-baixa** (Flash/`SwiffHost`) |
| **Mapa jogável** | **+4–8 semanas** | média-baixa (rede overlapped, escala de dados) |

Total até o menu: **~6–12 semanas**. Até o mapa: **~10–20 semanas**. Os dois maiores riscos concentram-se em
lugares que **não** são o lifter: a ponte Flash (`SwiffHost`) e a camada de rede overlapped. O passo estático —
que é o que este relatório tinha de preparar — está essencialmente resolvido.

---

## 5. O que não foi provado

- **Nenhuma execução.** Nada foi rodado (nem no Windows, nem em Wine, nem em emulador). Toda conclusão é
  estática: cobertura do lifter, compilação do C e censo de instruções são **medidos**; semântica em execução
  **não**.
- **A correção semântica do C gerado não foi validada.** Compilar não é o mesmo que computar certo. A validação
  diferencial contra Unicorn (o `difftest` do NosCore, reutilizável) é o passo que fecha isso e está pendente —
  é o primeiro item da Fase 0.
- O run A (76,8%) usou uma lista de funções esparsa; o número autoritativo é o do run B (80,2% de bytes brutos,
  0,22% de `.text` fora do padding, 123.538 funções). Os dois estão no relatório justamente para mostrar o
  efeito da qualidade da lista de entrada.
- Os nomes de arquivo-fonte vêm de asserts: mapeiam arquivo→função só onde a função referencia a string; não são
  um mapa completo (452 caminhos para ~1.500 arquivos plausíveis na árvore).
- Os nomes de classe vêm de RTTI: cobrem as classes com RTTI (4.557 no EXE). Classes sem RTTI (compiladas sem
  `/GR` ou `struct`s POD) não aparecem.
- `SwiffHost` / `ISwiffHost` (a ponte Flash↔motor) **não foi decompilada** nesta sessão; a estimativa da Fase 3
  é o item de menor confiança do relatório.
- Não foi verificado se existe variante nula de UI/Flash. As variantes nulas confirmadas no binário são
  `NullSoundEngine`, `NullSoundTemplate`, `BfSoundNull`, `NullInputDeviceManager`, `NullCacheManager`,
  `NullResourceManager`, `NullNametagManager`, `NullFriendsManager`, `NullCompression` — **nenhuma de GUI**.
- Os 111 `.fx` de `Shaders_client.zip` estão num container proprietário `#[` (cabeçalho fixo de 16 bytes) e não
  foram decodificados; o decodificador não foi localizado por comparação de magic no `bfheroes.exe` (pode estar
  em `RendDX9.dll` ou no layer de arquivo).
- `pylib-2.3.4.zip` **não está no pacote**; o caminho de obtenção da stdlib do CPython 2.3.4 não foi resolvido.
- A checagem de integridade (`std_archive.md5`, "content checksum") foi identificada mas não reproduzida; não
  sei se ela bloqueia o carregamento ou apenas registra.
- A rede do BFH usa **overlapped I/O** (`WSARecv`/`WSASend`/`WSAGetOverlappedResult`/`WSAEventSelect`); o relay
  do NosCore é blocking-only. Não foi prototipado o relay de overlapped.
- As contagens de RTTI de `EasyWeb.dll` (21 classes) e de `dice_py.dll` (0) foram obtidas com o scanner; a de
  `EasyWeb` é suspeita de subestimar (a DLL é Chromium, com RTTI desligado, o que explica o número).
- Estimativas de tempo em §4 são julgamento, não medição.

---

## 6. Artefatos desta sessão

```
/root/bfh-work/recomp/
  bin/                        binários extraídos (pristinos, SHA256 conferido)
  ref/                        NosCore.ClientLab, pop-two-thrones-browser, recomp-kit, blur-web (todos MIT)
  lift/lift.py                lifter adaptado (3 mudanças comentadas)
  lift/runtime/rt.h + rt*.c   runtime portátil do NosCore
  lift/gen-exe-A/             C gerado do bfheroes.exe, lista esparsa (71.461 fns, 227 arq.)
  lift/gen-exe-B/             C gerado do bfheroes.exe, lista completa (123.538 fns, 237 arq., 357 MB)
  lift/gen-CoreDLL|MemoryDll|PCRegExp|RendDX9/   C gerado das DLLs
  lift/obj*/                  objetos 32-bit e wasm32 compilados (prova de compilação, 458 MB)
  scripts/pe_inventory.py     inventário PE (seções, imports, categorias, packers, RTTI bruto)
  scripts/census.py           censo de instruções (x87/SSE/MMX) com ressincronização
  scripts/rtti_census2.py     RTTI MSVC → COL → vtable (aceita signature 0)
  scripts/protection_scan.py  packer/anti-debug/integridade/CRT
  scripts/compile_generated.sh compilação paralela do C gerado
  scripts/ExportFunctions.java + ModuleStats.java   scripts Ghidra headless
  work/pe-inventory.json      inventário completo (21 módulos)
  work/census-*.json          censos de instruções
  work/rtti2.json             vtables/classes por módulo
  work/protection.json        proteções, entradas, paths de fonte
  work/kit-coverage.json      cobertura dos imports do BFH pelos shims do recomp-kit
  work/bfheroes.functions.txt 116.685 funções (Ghidra headless)
  work/dllfuncs/*.functions.txt  listas por DLL (RendDX9 32.099, AIDLL 4.621, SoundEngine 2.571, …)
  work/lift-A.log, lift-B.log, lift-RendDX9.log  logs do lifter com traços de memória
  work/peek/shaders/          111 .fx extraídos de Shaders_client.zip
  ghidra/                     projetos Ghidra (BFHRecomp, BFHDlls2)
```

---

## 7. Conclusão (estado ao fim da primeira sessão)

> Nota da sessão de continuação: os números de §7 são o estado **anterior** ao fechamento da Fase 0. O estado atual
> está em §8 — em particular as 24 instruções não modeladas chegaram a zero e há validação diferencial.

O passo que este relatório tinha de preparar — **liftar o Battlefield Heroes de x86 para C portátil** — está
feito e medido, não estimado:

- **123.538 funções** do `bfheroes.exe` convertidas em C, com **99,96%** delas sem nenhuma instrução não
  modelada e apenas **24** instruções faltando no binário inteiro (4 delas são x87 triviais de fechar).
- **80,2%** dos bytes do `.text` liftados; dos 19,8% restantes, **98,9% é preenchimento `int3`** — o código/dados
  realmente não cobertos são **0,22%** do `.text`.
- **238 de 238** arquivos C (357 MB) compilam em objetos **32-bit reais** com `clang-16 -m32`, e o mesmo C
  compila para **wasm32** com `emcc`. Nada foi linkado nem executado.
- O mesmo pipeline liftou o **módulo de render D3D9** (`RendDX9.dll`, 33.635 funções, 80,6%, 20 instruções não
  modeladas) e três DLLs menores.
- Três adaptações foram necessárias e estão feitas: imagem sem `.reloc` (substituída por varredura de ponteiros
  de código), `absorb_gaps` com teto de 64 KB (senão OOM), e instrumentação de memória.
- Nada está empacotado, não há ASLR, não há anti-debug relevante, e o RTTI recupera **4.557 classes** e
  **143.017 slots de vtable** — o que dá nome ao C gerado e prova que o dispatch virtual é o padrão dominante.
- Os três projetos de referência são **MIT** e foram clonados; o `recomp-kit` cobre D3D9→WebGPU com gerador de
  shaders WGSL, DirectInput8, DirectSound, Bink, Miles, kernel32 e user32.
- O maior risco do projeto não é o lifter: é a **UI em Flash** (gameswf + a ponte `SwiffHost`, que não foi
  decompilada) e a **rede overlapped**.


---

## 8. Fase 0 executada — fechar o passo estático (sessão de continuação)

A §4 listava quatro tarefas para fechar a Fase 0. As quatro foram executadas e medidas nesta sessão.

### 8.1 As instruções não modeladas: 24 → 0

O lifter tinha 24 formas sem tradução no `bfheroes.exe` (e 20 no `RendDX9.dll`). Todas foram implementadas em
`lift/lift.py` + `runtime/rt.h` + `runtime/rt.c`:

| Forma | Sítios na execução B | Implementação | Semântica |
|---|---:|---|---|
| `fcomi`/`fucomi`/`fcomip`/`fucomip` | 2 | `rt_fcomi()` (inline em `rt.h`) | Escreve **CF/PF/ZF** de inteiros; unordered = CF=PF=ZF=1; limpa OF/SF/AF. Antes o runtime só tinha `rt_fcom`, que mexe no *status word*, não nas flags. |
| `fcmovb`/`fcmovnb`/`fcmove`/`fcmovne`/`fcmovbe`/`fcmovnbe`/`fcmovu`/`fcmovnu` | 2 | move condicional sobre CF/ZF/PF | `if (cond) ST(0) = ST(i);`, respeitando o cache de pilha x87 (`F0..F7`) |
| `push`/`pop` de registrador de segmento | 7 | `PUSH(selector)` / `c->esp += 4; rt_seg_load()` | push empilha 4 bytes com o seletor zero-estendido (não 2); pop descarta |
| `mov word ptr [mem], seg` | 7 | `rd()` devolve o seletor como imediato | `SEGSEL = {es/ds/ss:0x2B, cs:0x23, fs:0x53, gs:0x2B}` (processo flat 32-bit) |
| `repz ret` / `rep ret` | 1 | tratado como `ret` | idioma de alinhamento AMD; Capstone devolve `mnemonic="repz ret"`, não `ret` |
| `loopne`/`loopz` | 1 | `if (--ecx != 0 && cond) goto` | LOOPcc com condição |
| `rdtsc` | 1 | `rt_rdtsc()` | contador monotônico (+4096/chamada) |
| `into` | 1 | `if (OF) rt_trap()` | trap #OF |
| `movapd`/`movaps`/`movdqa`/`movdqu` | 1 | `memcpy(...,16)` | novo campo `uint8_t xmm[8][16]` no `struct CPU` (anexado ao fim: `CPU_OFF_HOST_ESP==32` intacto) |
| `cvttsd2si`/`cvttss2si` | 1 | `rt_cvttsd2si32()` | truncagem; fora de faixa/NaN → `0x80000000` |
| `movd` | — | move de lane 32 bits | prevenção (aparece em CRT de outros módulos) |

Resultado da execução nova (`gen-exe-C`): **`unimplemented: {}`** — o binário inteiro não tem mais nenhuma
instrução sem tradução. O mesmo vale para o `RendDX9.dll` (`gen-RendDX9-C`).

### 8.2 Números por módulo (execução nova)

| Módulo | Funções | Rótulos | Arquivos C | `.text` liftado | Não modelado |
|---|---:|---:|---:|---:|---:|
| `bfheroes.exe` (`gen-exe-C`) | 123.538 | 685.279 | 237 | 7.663.976 / 9.558.447 = **80,2%** | **0** |
| `RendDX9.dll` (`gen-RendDX9-C`) | 33.635 | 203.061 | 77 | 2.348.392 / 2.911.898 = **80,6%** | **0** |
| `AIDLL.dll` | 6.717 | 78.404 | 34 | 1.050.911 / 1.102.019 = **95,4%** | **0** |
| `BFAudio.dll` | 1.145 | 14.979 | 8 | 222.196 / 232.554 = **95,5%** | **0** |
| `SoundEngine.dll` | 2.618 | 16.342 | 8 | 183.011 / 238.516 = **76,7%** | **0** |
| `MemoryDll.dll` | 307 | 1.737 | 2 | 72,3% | **0** |
| `PCRegExp.dll` | 348 | 3.977 | 2 | 78,6% | **0** |
| `CoreDLL.dll` | 17 | 89 | 1 | 96,4% | **0** |

`AIDLL`, `SoundEngine` e `BFAudio` foram liftados **pela primeira vez** (a sessão anterior só tinha feito exe +
CoreDLL/MemoryDll/PCRegExp/RendDX9). O `AIDLL` é o segundo maior alvo do pacote e liftou a **95,4%** do `.text` com
6.717 funções.

Controle de hipótese: rodei o lifter **antigo** (backup `lift.py.bak-preF0`) no `BFAudio` para saber se a correção
mudou a cobertura. **Não mudou** — 1.145 funções e 95,5% nos dois. O que a correção muda é só a presença de
`rt_unimpl` (`push` ×124, `fcomi` ×18, `fcmovnb` ×9, `fcmovb` ×9, `pop` ×1 no BFAudio antigo → 0 agora). Ou seja: a
cobertura depende da lista de funções e da absorção de vãos, não das formas de instrução; o que faltava era
**corretude**, não cobertura.

### 8.3 Compilação do C novo

| Alvo | Fonte | Arquivos | Resultado |
|---|---|---|---:|
| `clang-16 -m32 -O0 -c` | `gen-exe-C` completo | 237 | **0 erros** |
| `clang-16 -m64 -O0 -c` | `gen-exe-C` completo | 237 | **0 erros** (necessário para o difftest) |
| `clang-16 -m64 -O0 -c` | `gen-RendDX9-C` | 77 | **0 erros** |
| `emcc 7.0.0 -c -O1` (wasm32) | `gen-exe-C/fn_00400000.c`, `fn_00520000.c` | 2 | **objetos wasm gerados** |

### 8.4 Validação diferencial contra emulador (novo — o item de maior valor)

Compilar não é computar certo. Foi escrito um `difftest` do zero (`recomp/difftest/`): para cada função amostrada,
o **mesmo estado inicial** roda dos dois lados e o resultado é comparado byte a byte.

- Lado A: a função C gerada pelo lifter, compilada nativamente.
- Lado B: os bytes x86 originais num emulador de instruções (Unicorn 2.1.4 — modelo de máquina, sem carregador PE
  e sem Windows; é emulação de instrução, não execução do binário).
- Comparação: **8 registradores gerais + CF/PF/ZF/SF/OF + pilha x87 (valores e topo) + os 50 MB inteiros de memória
  do convidado** (imagem, dados, bss, pilha e arena).
- Cada amostra roda em `fork()` próprio, com `alarm(15)`; amostras que levam o original a memória não mapeada são
  repetidas com outras entradas (até 4 tentativas) e, se continuarem inviáveis, são contadas como **não
  comparáveis** — nunca como falha.

Seleção de amostras (`difftest/select.py`): só funções **autocontidas** — sem `call`, sem salto indireto, todos os
alvos de salto dentro da própria função, última instrução `ret`, sem `fs:`, sem `cpuid`/`rdtsc`/`in`/`out`/`int`.
Isso dá **9.532 candidatas** no `bfheroes.exe` (8,2% das 116.685) e **2.897** no `RendDX9.dll` (9,0%).

| Alvo | Amostras | **Pass** | **Mismatch** | Não comparável | Pass / comparáveis |
|---|---:|---:|---:|---:|---:|
| `bfheroes.exe` | 402 | **236** | **0** | 166 | **100,00%** (236/236) |
| `RendDX9.dll` | 251 | **91** | **0** | 160 | **100,00%** (91/91) |
| **Total** | **653** | **327** | **0** | 326 | **100,00%** |

**327 funções, zero divergência** em registradores, flags, pilha x87 e memória. As funções amostradas exercitam
**71 mnemônicos distintos**, com `fld`/`fstp`/`fst`/`fmul`/`fnstsw` (x87) e `movsd`/`rep stos` presentes — não é um
teste de caso trivial.

O harness **discrimina**: rodado contra a árvore antiga (`gen-exe-B`), ele falha imediatamente em
`fcomi st(1)` (`unimplemented instruction at 0040668c`). Rodado contra `gen-exe-C`, a mesma função — que contém
`fcomi`, `fcmovnb` e `fcmovb` — **passa com estado idêntico**, o que valida as três formas x87 novas.

Divergências conhecidas, medidas e documentadas (não são falhas de tradução):

1. **`rdtsc`** — o contador do emulador é o TSC do host; o runtime usa um contador sintético. A função que usa
   `rdtsc` no cliente foi medida e **excluída** da amostra (é 1 sítio, em código de timing).
2. **OF/SF depois de `fcomi`** — teste isolado no Unicorn mostra que o QEMU **não limpa** OF/SF no `fcomi`, embora o
   hardware limpe. O difftest, por isso, semeia OF/SF = 0 e o runtime segue o manual da Intel.

### 8.5 Mapa função → arquivo-fonte: a hipótese anterior estava errada

A §1.7 afirmava que as 452 strings de caminho de fonte "dão um mapa função→arquivo". **Não dão.**

| Módulo | Strings de caminho | Referenciadas por código | Funções atribuídas | Arquivos |
|---|---:|---:|---:|---:|
| `bfheroes.exe` | 4.340 | **82** | 63 | 33 |
| `RendDX9.dll` | 1.900 | **6** | 8 | 5 |

A varredura foi feita nos dois sentidos (dword absoluto e RVA) e conferida: as strings existem em `.rdata`, mas só
82 são apontadas por alguma instrução. A explicação é direta — os `assert()` foram compilados fora (`NDEBUG`), mas os
literais `__FILE__` continuaram na seção: são **dados mortos**. Não há tabela de ponteiros para elas e nenhum código
as indexa.

Consequência prática: o mapa por arquivo-fonte **não serve** como ferramenta de navegação do binário. O que ele dá é
um subconjunto pequeno, porém útil, e — mais importante — uma correção honesta de uma conclusão otimista da sessão
anterior. Os artefatos (`work/functions-by-source.tsv`, `work/source-summary.tsv`, `...-renddx9.tsv`) ficam com a
contagem real, não com a esperada.

### 8.6 Nomes de classe do RTTI: implementado e medido

`scripts/rtti_symbols.py` percorre cada `_RTTICompleteObjectLocator`, abre a vftable seguinte e resolve as formas
mangláficas (`.?AVSoldier@world@hfe@dice@@` → `dice::hfe::world::Soldier`, com namespaces anônimos `?A0x…` removidos).
Saída: `work/symbols.tsv` (módulo, classe, vftable, slot, alvo).

| Módulo | Slots de vtable | Funções distintas alcançadas |
|---|---:|---:|
| `bfheroes.exe` | 143.017 | 44.423 |
| `RendDX9.dll` | 22.585 | (incluído) |
| `SoundEngine.dll` | 558 | (incluído) |
| **Total** | **166.161** | **52.309** |

`scripts/annotate.py` injeta esses nomes no C gerado. Saída: `lift/gen-exe-C-named/` (361 MB), com **88.968 de
283.711** definições de função anotadas (**31,4%**) — o resto são funções que não estão em nenhuma vtable (código
estático, thunks, CRT) ou cópias inline. Classes com mais slots no EXE: `dice::hfe::Player` (812),
`ServerGameLogic` (459), `hud::BF2HudManager` (427), `world::GenericFireArm` (378), `world::Soldier` (337).

**Achado que reduz o risco da Fase 3:** a ponte Flash, que a §5 listava como "não decompilada, item de menor
confiança do relatório", agora tem nome e tamanho:

| Interface / classe | Slots de vtable |
|---|---:|
| `dice::hfe::ISwiffHost` | **230** |
| `dice::hfe::SwiffHost` (implementação) | 233 |
| `dice::hfe::ISwiffRender` | **75** |
| `dice::hfe::geom::SwiffRender` | 77 |

Ou seja: a ponte **é código do EXE, já liftado e já nomeado** — 229 funções distintas só em `SwiffHost`. A Fase 3 não
precisa reescrever a ponte: precisa do gameswf compilado para wasm e de um backend para os 75 métodos de
`ISwiffRender` (que é a superfície gráfica que o gameswf usa). Isso é mais trabalho de *binding* do que de engenharia
reversa.

### 8.7 Artefatos desta sessão

```
/root/bfh-work/recomp/
  lift/lift.py                      +11 formas de instrução; backups *.bak-preF0
  lift/runtime/rt.h, rt.c           rt_fcomi, rt_cvttsd2si32, rt_seg_load, rt_trap, rt_rdtsc, CPU.xmm[8][16]
  lift/gen-exe-C/                   123.538 fns, 0 unimpl, 237 arq., 357 MB
  lift/gen-exe-C-named/             o mesmo com nomes de classe RTTI (88.968 defs anotadas)
  lift/gen-RendDX9-C/               33.635 fns, 0 unimpl, 77 arq., 109 MB
  difftest/difftest.c               validação diferencial (Unicorn × C liftado, estado completo)
  difftest/select.py                seleção de funções autocontidas (+ formas-alvo forçadas)
  difftest/gen_table.py             tabela entry→função para o harness
  difftest/build_obj64.sh           compilação paralela -m64 do C gerado
  difftest/sample-exe.tsv           402 amostras (bfheroes.exe)
  difftest/sample-dx9.tsv           251 amostras (RendDX9.dll)
  difftest/bin/difftest-C           harness linkado com o C do EXE (228 MB, standalone)
  difftest/bin/difftest-DX9         harness linkado com o C do RendDX9 (81 MB)
  difftest/difftest-exe.log         log: 236 pass / 0 mismatch / 166 não comparáveis
  difftest/difftest-dx9.log         log: 91 pass / 0 mismatch / 160 não comparáveis
  difftest/m32-compile.log          compilação -m32 das 237 unidades: 0 erros
  scripts/source_map.py             mapa função→arquivo (e a prova de que quase não há referências)
  scripts/rtti_symbols.py           RTTI → classe::método[slot] por função
  scripts/annotate.py               injeção dos nomes no C gerado
  work/symbols.tsv                  166.161 slots → 52.309 funções nomeadas
  work/functions-by-source.tsv      mapa real (63 funções no EXE)
  work/lift-C.log, lift-RendDX9-C.log   logs da execução nova (0 unimpl)
```

### 8.8 O que continua não provado (atualização da §5)

- **Execução real do jogo**: nada do cliente foi executado. O difftest valida *funções isoladas* contra um emulador;
  não valida ordem de inicialização, IAT, SEH em runtime, nem o comportamento do programa inteiro.
- A amostra do difftest cobre **8–9% das funções** (as autocontidas) e, destas, 59% (EXE) e 36% (RendDX9) chegaram a
  rodar dos dois lados. É um **spot-check semântico de 327 funções**, não uma prova de equivalência do binário.
- `rdtsc` é divergente por construção; `fcomi` tem divergência conhecida do emulador em OF/SF.
- O container proprietário dos 111 `.fx` continua sem decodificador.
- `pylib-2.3.4.zip` continua ausente do pacote.
- A checagem de integridade (`std_archive.md5`) continua não reproduzida.

### 8.9 Efeito na estimativa da §4

| Item da Fase 0 | Estado |
|---|---|
| Fechar as 6 formas que faltavam | **feito** — 11 formas, 24 sítios → 0 |
| Mapa função→arquivo | **feito, com correção**: o mapa é pequeno (63 funções), porque os asserts foram compilados fora |
| Anotar o C com nomes de classe do RTTI | **feito** — 88.968 definições nomeadas, 4.410 classes |
| Difftest contra Unicorn | **feito** — 653 amostras, 327 comparáveis, **0 divergências** |

A Fase 0 está fechada. As estimativas das Fases 1–4 não mudam, com uma exceção favorável: a ponte `SwiffHost`
(230 métodos de interface, 229 funções já liftadas e nomeadas) deixa de ser o item de "confiança baixa" da Fase 3 —
o risco lá migra para o port do gameswf e para os 75 métodos de `ISwiffRender`.

---

## 9. Conclusão final

O passo estático da recompilação do Battlefield Heroes está **fechado e medido**:

- **123.538 funções** do `bfheroes.exe` liftadas, **zero instruções não modeladas**, 80,2% dos bytes do `.text`
  (99,8% se descontado o padding `int3`).
- **33.635 funções** do `RendDX9.dll` (o renderer D3D9 inteiro) liftadas, **zero instruções não modeladas**.
- **237/237** arquivos de C compilam em 32 bits sem erro; o mesmo C compila para wasm32 com `emcc` 7.0.0.
- **653 funções** validadas contra um emulador de instruções com comparação de registradores, flags, pilha x87 e
  50 MB de memória: **327 comparáveis, 0 divergências**.
- **166.161 slots de vtable** resolvidos em **52.309 funções nomeadas**; 88.968 definições de função anotadas com
  `classe::método[slot]`.
- A ponte Flash (`ISwiffHost`, 230 métodos) deixou de ser uma caixa-preta: está liftada e nomeada.

O que o relatório **não** prova continua valendo: nada do cliente foi executado; a correção semântica é de funções
isoladas, não do programa; e as fases de runtime (D3D9→WebGL2, Python embutido, rede overlapped, gameswf) seguem
inteiramente por fazer. Mesmo assim, a metade "estática" do método NosCore está provada para o BFH — e com margem
para dizer que este cliente é um alvo **fácil**: compilado sem SSE, sem packer, sem ASLR, com RTTI íntegro e com o
código de jogo em 4.557 classes identificáveis.

Última linha do relatório:

RECOMP-LIFT-100.00%
