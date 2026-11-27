# BFH — runtime nfsu2 (recompilação estática x86→C nativa)

Última atualização: sessão **F2 — GATE FECHADO**. `RendDX9.dll` liftado (38.647 funções) e
carregado como **segundo módulo** em `0x70000000`; o renderer (código liftado) cria o device na
HLE e chama `Present` (slot `0x44`) 5 frames seguidos sem crash. Ver "F2 — GATE FECHADO" no fim.

## Modelo

Recompilador estático x86→C com **pilha C nativa** (não dispatcher emulado), derivado do
`th0mk/nfsu2-web` (`/root/bfh-work/nfsu2-web-src`). O lifter (`tools/lift.py`) emite para
`call` → `PUSH32(ret); sub_X(c);` e para `ret` → return nativo.

O repo antigo `/root/bfh-work/recomp` (dispatcher `rt_call`/`pend`) ficou como histórico: ele
reimplementava call/ret/tail-call à mão e travava no run loop (`pend_target=0x68693b`).

## Diretórios

- `/root/bfh-work/bfh-runtime/` — runtime + `main.c` do boot BFH.
- `/root/bfh-work/nfsu2-web-src/gen/all/` — **saída do lift do BFH** (70 arquivos:
  `shard_0000..0066.c`, `decls.h`, `fntab.c`, `impargs.c`). 116.699 funções, ~152 MB C.
- `/root/bfh-work/recomp/work/bfheroes.functions.txt` — lista de funções (116.685) usada no lift.
- Exe: `/root/bfh-work/poc/game/bfheroes.exe`.
- Binário atual: `/tmp/bfh-boot` (contém os fixes 9 e 10 abaixo).

## Build

```bash
cd /root/bfh-work/bfh-runtime
GEN=/root/bfh-work/nfsu2-web-src/gen/all
# shards (paralelo, ~1m45s)
ls $GEN/shard_*.c | xargs -P 8 -I{} sh -c 'b=$(basename {} .c); nice -n 19 gcc -O0 -w -I. -I'\"$GEN\"' -c {} -o /tmp/bfhobj2/$b.o'
# runtime
for f in main mem dispatch fileio win32 win32_ext overrides com d3dx_hle bfh_srvimp bfh_stubs modheap debug autotest shard_extra shard_crt shard_crt2; do
  nice -n 19 gcc -O0 -w -I. -I$GEN -c $f.c -o /tmp/bfhrt/$f.o; done
nice -n 19 gcc -O0 -w -I. -I$GEN -c $GEN/fntab.c -o /tmp/bfhrt/fntab.o
nice -n 19 gcc -O0 -w -I. -I$GEN -c $GEN/impargs.c -o /tmp/bfhrt/impargs.o
gcc -O0 /tmp/bfhobj2/*.o /tmp/bfhrt/*.o -o /tmp/bfh-boot -lm -lpthread -Wl,--unresolved-symbols=ignore-all
```

Só o runtime mudou nesta fase → rebuild de `win32.c`/`win32_ext.c` + link (~40 s), sem refazer shards.

## Estado verificado (boot, /tmp/bfh-boot)

```
image 0x00400000 .. 0x012c3000   resource directory 0x012c1000
dispatch: 116699 functions registered (0 duplicates, 0 out of range), table 73.0 MB
win32: 621 imports bound to the IAT
=== BFH boot: entry sub_008ae4ff  TEB=0x00c00000 esp=0x05fef000 ===
  strstr(lpCmdLine="+sessionId=0 +gameMode=1", "+sessionId")  -> FOUND
  USER32!SystemParametersInfoA (0x00402697)          <- branch "sessionId encontrado"
  ... MSVCP90 basic_string / _time64 / 0x9bxxxx ...
  *** guest TerminateProcess(3221226505) ***         <- /GS failure (0xC0000409)
```

`grep -c "not started properly"` no log = **0**. O check passa na **primeira** chamada, pela
via correta (`_acmdln` → `lpCmdLine`), sem hack.

## Check de lançamento — como ele realmente funciona

O que parecia "caminho dinâmico sem referência" é **ILT (incremental link table)**: a região
`0x401028..0x4010a5` são thunks `jmp rel32`

```
0x401041: jmp 0x402626     <- thunk do check
0x4010a5: jmp 0x402744     <- thunk de WinMain
```

O lift **inlinou** o alvo em cada thunk, então o MESMO corpo aparece em dois shards
(`shard_0005.c:sub_00401041` == `shard_0035.c:sub_00402626`). Consequência prática: o caminho
real passa pelo thunk, então instrumentar/breakar `sub_00402626` **não dispara** — use
`sub_00401041` (ou `0x401041`).

Cadeia real: `__tmainCRTStartup (0x8ae4ff/0x8ae1e0)` → `call 0x4010a5 (WinMain)` →
`WinMain` chama `check(lpCmdLine, esi)` em `0x40276d` → thunk `0x401041` → `0x402626`:
`strstr(lpCmdLine, "+sessionId")` (IAT `0x12b9920`), e em caso de falha
`MessageBoxA` + `ShellExecuteA` + `exit` (por isso o loop de MessageBox).

`lpCmdLine` vem de `__tmainCRTStartup`:
`mov eax,[IAT __p__acmdln] ; mov esi,[eax] ; ... skip spaces/nome do exe ; push esi`.

## Causas-raiz corrigidas (fase anterior)

1. **`cpu.h: DISPATCH_TEXT_SIZE` era `0x381af1`** (o `.text` do NFSU2, 3,6 MB). O `.text` do BFH
   é `0x91d9af` (9,5 MB). Resultado: 70.858 funções "out of range" → corrigido para `0x920000`.
2. 3 inicializadores do CRT fora da lista do IDA (`0x8ae41e`, `0x8af176`, `0x8aede2`) → `shard_extra.c`.
3. `winsock_call`/`module_*`/`heap_*` ausentes → stubados em `bfh_stubs.c`.
4. Imports de **DADOS** ligados ao `IMP_MAGIC` → agora a IAT aponta para slots de dados.
5. `_initterm`/MSVCR90 plumbing → `win32_ext.c`.
6. Fechamento de funções do CRT que faltavam → `shard_crt.c`/`shard_crt2.c`.
7. `bf_malloc`, `strstr`, `_ismbblead` → `win32_ext.c`.
8. Demand paging: handler de SIGSEGV que faz commit da página guest faltante e retoma.

## Causas-raiz corrigidas NESTA fase (F1)

9. **`bf_malloc` (MemoryDll, `__cdecl`) tinha `nargs=2` em `impargs.c`** e `win32_call` faz
   `c->esp += 4*nargs` sempre. Como o call site liftado já faz `pop ecx; pop ecx` (cdecl), cada
   `bf_malloc` **vazava 8 bytes de pilha**. O primeiro `operator new(0x30)` dentro de WinMain
   (`0x40329c → bf_malloc`) desalinhou o frame: `WinMain` recebeu os args certos, mas ao chamar o
   check `[esp+0x10]` já apontava 8 bytes acima → o check recebia `arg1 = 0` → MessageBox em loop.
   **Fix:** `win32_init()` zera o cleanup dos imports `__cdecl` (mangling MSVC `@@YA`;
   `__stdcall` é `@@YG` e continua limpando).
10. **`_acmdln` tinha indireção dupla**: a IAT apontava para `0x0F030010`, que continha
   `0x0F020020`, e o valor em `0x0F020020` (a própria variável) nunca era inicializado. O CRT faz
   `mov eax,[iat]; mov esi,[eax]` e recebia **o endereço da variável** como `lpCmdLine`.
   **Fix:** IAT → `0x0F020020` e `MR32(0x0F020020) = g_cmdline`
   (`"bfheroes.exe +sessionId=0 +gameMode=1"`).
11. **Removido o force-pass** `if (needle=="+sessionId") r = p;` do HLE de `strstr` — ele mascarava
    o bug real e impedia detectar regressões. Agora há log de diagnóstico quando não encontra.

## Próximos bloqueios (na ordem em que aparecem)

1. **`std::string` do MSVCP90** (o muro atual, ~1.4k chamadas/20 s):
   `??0basic_string(PBD)`, `??0basic_string()`, `??0basic_string(const&)`,
   `??1basic_string()`, `??4basic_string=`, `??$?M` (operator<), `??$?H` (operator+),
   `?find@basic_string`. Todos UNIMPLEMENTED → retornam 0 → a *_ACRT/layout* de string fica
   inválida e o guest cai em `/GS` failure (`TerminateProcess(0xC0000409)`) em loop.
   Implementar o layout do `basic_string` do MSVC9 (union `_Bx` de 16 bytes + size + capacity),
   com alocação via `operator new` do guest.
2. `memmove_s`, `_time64`, `SystemParametersInfoA` (já retorna 0, ok), `register_err_callback`.
3. `RendDX9.dll` (D3D9) — fase F2.
4. I/O de assets (`fileio.c`), input DINPUT8.

## Dicas de depuração (aprendidas nesta sessão)

- **gdb**: `handle SIGSEGV nostop noprint pass` e `handle SIGBUS nostop noprint pass` são
  obrigatórios — sem isso o gdb intercepta o SIGSEGV do demand paging e o guest "morre".
- **Ler registradores guest no gdb**: o estado vive em `CPU`; com `$rdi` = `c` no entry de uma
  função liftada: `esp = *(unsigned int*)($rdi+16)`, `ebp = *(unsigned int*)($rdi+20)`.
  Memória guest = `g_mem + addr` (`nm /tmp/bfh-boot | grep ' g_mem$'`).
- **Pilha guest**: `x/24xw g_mem+$ebp` mostra args/ret; `[ebp+4]` = retorno, `[ebp+8]` = arg1.
- **Instrumentar shard sem sujar `gen/all`**: copie o shard para `/tmp/dbg`, adicione
  `if (getenv("CHKDBG")) fprintf(stderr, ...)` (precisa `#include <stdio.h> <stdlib.h>`) e linke
  com todos os objetos de `/tmp/bfhobj2` exceto aquele.
- `W32LOG=1` → loga cada import (cuidado: 3 GB em 90 s no loop de MessageBox).
- `STRDBG=1` → dump de `strstr(p,q)` + pilha (no máximo 12 chamadas).
- `CHKLOG=1` em `sub_00402626` **nunca dispara** (caminho passa pelo thunk `sub_00401041`).

## F2 — RendDX9.dll como segundo módulo

### O que está feito e verificado

| passo | comando / artefato | resultado |
|---|---|---|
| preparar módulo | `tools/prepare_module.py /root/bfh-work/poc/game/RendDX9.dll 0x70000000 out/rdx gen/rdx rdx_` | 4.745.216 B, sha256 `633765b5…`, pref 0x10000000 → base **0x70000000**, SizeOfImage 0x4b8000, .text 0x70001000-0x702c7e9a, **124.510 fixups**, exports `initDll@0x7020b3e7`, `deinitDll@0x7020b7f1` |
| lift | `GENOUT=gen/rdx RELOCS=out/rdx/relocs.txt SEEDS=out/rdx/seeds.txt SYMPFX=rdx_ genall.py out/rdx/image.dll 16` | **38.640 funções**, 16 shards, 182 MB C, 149 s |
| imports | `argcount.py` (sem STRICT) | **332 imports** em `gen/rdx/impargs.c` (`g_rdx_imp`) |
| runtime | `module.c`, `win32.c` | 2º módulo real: tabela `g_mods[2]`, espaço de índice de import combinado (`g_imp` → `g_srv_imp` → `g_rdx_imp`), `module_fn_at` busca nos 2 módulos |
| HLE extra | `msvcp_str.c`, `com.c` | `std::string` do MSVC9 (layout 16+4+4, inline/ptr) e o *service locator* do renderer (`IF_SVC`/`IF_STUB`) |

### Por que 0x70000000

`0x01000000-0x0F000000` são os heaps de módulo (`modheap.c`), `0x10000000-0x60000000` o heap
guest, `0x60000000+` as pilhas de thread, `0x30000000`/`0x38000000` os objetos COM/buffers.
`0x70000000` está livre e é 2 MB-aligned.

### Evidência (saída real, `/tmp/f2_gate2.log`)

```
dispatch: 116699 functions registered (0 duplicates, 0 out of range), table 73.0 MB
win32: 621 imports bound to the IAT
[module] renddx9.dll mapped at 0x70000000-0x704b8000 from /root/bfh-work/poc/game/RendDX9.dll
         (sha256 ok, 124510 fixups, 332 imports bound)
[f2] renddx9.dll mapped at 0x70000000
[f2] service locator 0x30000060
[f2] ---- initDll(0x30000060) ----
[svc] GetService("MainConsoleObjects") -> 0x300001c0
[f2] initDll -> 1
com: IDirect3D9 object 0x30000650          <- HLE D3D9 criado a pedido do renderer
```

Build: `/tmp/bfh-d3d` (harness `rdx_main.c`; objetos em `/tmp/rdxobj`, `/tmp/rdxrt`).

### Como o renderer é dirigido (mapa descoberto)

```
initDll(0x7020b3e7)  ->  locator->[+0x48](nome) para ~23 singletons
CRenderer::Create/Init (SEH, começa em 0x70248 4c)
   0x7002484c  lê settings (call 0x70007207 -> thunk -> 0x7001f501)
   0x70024dae  Direct3DCreate9(0x20)      <- único call site do módulo
   0x70024e67  Renderer::Init (0x700032b5)  <- onde CreateDevice deveria nascer
   IDirect3D9 fica em [renderer+8]
```
`0x401028..` do exe e `0x700ba158..` do DLL são **tabelas ILT** (`jmp [iat]`): procurar o
call site direto do IAT não acha nada — procure `call 0x700ba158` (Direct3DCreate9).

### Bloqueio atual (o que falta para o gate)

O renderer, antes de criar device, **sonda a versão do DirectX por COM**:
`CoInitialize` + `CoCreateInstance` em `0x7001f5db` e então métodos na interface devolvida.
Com a HLE devolvendo stub (`0x300006b0`) o guest não crasha mais, mas a sonda conclui
"no DX" e o próprio renderer abre
`MessageBox("DirectX version 9.0c or higher is required to run BF2")` e aborta antes do
`CreateDevice`. Falta devolver, por essa interface, uma versão >= 9.0c (ou descobrir qual
método o probe lê) para o fluxo seguir 0x70024e67 → `IDirect3D9::CreateDevice` (já implementado
em `com.c`, slot 4) → Present (slot 17).

Sem o bypass (`F2FORCE`), o caminho nem chega a `Direct3DCreate9`: `0x70024889` responde
`false` porque `SettingsRepostitory` (singleton **do exe**, camada BfGlobal) não existe aqui.
O patch de bring-up `F2FORCE=1` (shard_0000 copiado em `/tmp/dbg2`, 9 entradas / modo 'c')
é só diagnóstico — NÃO faz parte do build.

### Receita de build do harness

```bash
GEN=/root/bfh-work/nfsu2-web-src/gen/all; RDX=/root/bfh-work/nfsu2-web-src/gen/rdx
ls $RDX/shard_*.c | xargs -P 8 -I{} sh -c 'b=$(basename {} .c); nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c {} -o /tmp/rdxobj/$b.o'
for f in mem dispatch fileio win32 win32_ext overrides com d3dx_hle bfh_srvimp bfh_stubs modheap debug autotest shard_extra shard_crt shard_crt2 msvcp_str module rdx_main; do
  nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $f.c -o /tmp/rdxrt/$f.o; done
for f in fntab impargs modinfo; do nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $RDX/$f.c -o /tmp/rdxrt/rdx_$f.o; done
gcc -O0 /tmp/bfhobj2/*.o /tmp/bfhrt/fntab.o /tmp/bfhrt/impargs.o /tmp/rdxobj/*.o /tmp/rdxrt/*.o \
    -o /tmp/bfh-d3d -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all
```

Armadilhas aprendidas nesta fase:
- `module.c` usava `<CommonCrypto/CommonDigest.h>`: no Linux agora cai em OpenSSL (`SHA256`).
- `bfh_stubs.c` stubbava `module_by_name`/`module_known_name` e a API de `heap.c` usada por
  `com.c`; com módulos reais e COM ativos, os stubs viram conflito/NULL → ajustados
  (`gheap_bump()=1` = arenas próprias do com.c).
- `g_srv_modinfo` e `g_srv_imp` têm de existir sempre (mesmo vazios): `by_name` lê
  `info->name[0]`.
- `com_new*` fora de `com_call` precisa de `com_set_cpu(c)` (g_com_cpu).

## F2 (continuação) — device criado, frame do renderer rodando, Present ainda não

### O que mudou nesta rodada (tudo verificado rodando `/tmp/bfh-d3d`)

| # | causa-raiz | arquivo | fix |
|---|---|---|---|
| 12 | O objeto RendDX9 do harness era um bloco zerado: `[obj]` (vptr) = 0, então `[g+0x7043d060]->vtable[0x48]` (chamada virtual do próprio renderer em `0x7002b98c`) ia para 0 | `rdx_main.c` | vptr = `0x702d5cd4` (`RendDX9::\`vftable'`, achado via RTTI `.?AVRendDX9@dx9rend@hfe@dice@@`) |
| 13 | `0x7043d060` (singleton do módulo, escrito em `0x70024da8`) ficava 0 porque o init aborta no settings | `rdx_main.c` | harness publica `MR32(0x7043d060)=this` antes de `Renderer::Init` |
| 14 | **`EnumDisplaySettingsA` com `nargs=0`** em `gen/rdx/impargs.c`: os 12 bytes de stdcall ficavam na pilha do guest e o epílogo de `sub_70003ed1` (0x1001fb40) fazia `pop edi/esi/ebx` pegando os args → `ebx` virava `0x05feed78` e a chamada virtual seguinte ia para 0 | `gen/rdx/impargs.c` + `win32.c` (tabela `fix[]`) + `win32_ext.c` | nargs=3 + implementação real (DEVMODEA 156 B, lista 1920x1080…800x600) |
| 15 | `vsprintf_s` estava ausente (e é __cdecl: nargs tem de ser 0) | `win32_ext.c`/`win32.c` | implementado via `guest_vformat` + log da string formatada |
| 16 | `std::string::swap` e `operator+` (PBD+string, string+PBD) do MSVCP90 ausentes | `msvcp_str.c` | implementados |

### Evidência (uma execução, `/tmp/f2_b38.log` com `COMTRACE=1 F2_STOP_DEV=1 F2FRAME=1`)

```
com: IDirect3D9 object 0x30000650
com: CreateDevice request 0x0 (windowed)
com: IDirect3DDevice9 created 0x30000a30 (1280x720)      <- renderer (código liftado) pediu
[f2] stopped right after the renderer created its device  <- hook F2_STOP_DEV (longjmp)
[f2] ---- frame/present 0x700043cc (this=0x38000000 dev=0x30000a30) ----
  [COM] IDirect3DDevice9::CreateVertexShader           (3 arg) -> 0
  [COM] IDirect3DDevice9::CreatePixelShader            (3 arg) -> 0
  [COM] IDirect3DDevice9::CreateVertexDeclaration      (3 arg) -> 0
  [COM] IDirect3DDevice9::BeginScene                   (1 arg) -> 0
  [COM] IDirect3DDevice9::GetDeviceCaps                (2 arg) -> 0
  [COM] IDirect3DDevice9::GetDeviceCaps                (2 arg) -> 0
  [COM] IDirect3DDevice9::CreateAdditionalSwapChain    (3 arg) -> 0
  <SIGSEGV do host, addr=nil, dentro de com_call>
```

Ou seja: **o frame do renderer roda** e conduz o device da HLE (BeginScene → Clear → EndScene num run anterior sem o global do device). Falta o **Present** (slot 0x44) que fica depois do `CreateAdditionalSwapChain` — é aí que o host quebra hoje.

### Como reproduzir

```bash
cd /root/bfh-work/bfh-runtime
COMTRACE=1 F2_STOP_DEV=1 F2FRAME=1 timeout 60 /tmp/bfh-d3d
```
- `F2_STOP_DEV=1`: hook em `com.c` (handler de `CreateDevice`) que faz `longjmp` de volta ao harness logo depois do device nascer — é o que permite chegar no frame sem passar pelo build de shaders do init.
- `F2FRAME=1`: chama `RendDX9` frame `0x700043cc` (bloco real em `0x70023e6d`) com `[this+0xc]` e `[0x7043d074]` = device.

### Próximo bloqueio (ordem exata)

1. **SIGSEGV nativo (addr=nil) dentro de `com_call`** depois de `CreateAdditionalSwapChain` (handler em `com.c:4078`) — investigar: provável ponteiro de função NULL no caminho do swapchain.
2. **`D3DXAssembleShader` não implementado** (`d3dx9_29.dll`, chamado de `0x70023ea3`): o init compila shaders; sem isso `IDirect3DDevice9::CreateVertexShader` recebe bytecode inválido (hoje devolve 0 e o renderer segue com ponteiro nulo).
3. Depois disso, `Present` (device slot 17 / `0x44`) fecha o gate.
4. Rota (C) continua sendo a arquitetural: interceptar `LoadLibraryA("RendDX9.dll")`/`GetProcAddress("initDll")` no HLE e deixar o exe montar SettingsRepostitory/BfGlobal — aí o init inteiro roda no fluxo real e o harness some.

### Armadilhas novas
- `gen/rdx/impargs.c` tem outros nargs suspeitos (ex.: `_BinkCopyToBuffer@28` com 4) — o mangled `@N` dá o número certo (N/4).
- O lift funde blocos entre funções (`sub_70002950` "contém" o corpo do ctor+init); o entry real do frame é `0x700043cc` (bloco `0x70023e6d`), não o thunk `0x70023951`.

### Últimos achados (antes de fechar a rodada)

- O global **`0x7043d074` é o *device* D3D cacheado** pelo módulo (slots batem com `IDirect3DDevice9`:
  `0x1c`=GetDeviceCaps, `0x34`=CreateAdditionalSwapChain, `0x44`=Present, `0x5c`=CreateTexture).
  No fluxo real ele é escrito em `0x7002495e`; o harness agora o aponta para o device da HLE.
- Com isso o frame do renderer passou de `BeginScene/Clear/EndScene` para:
  `BeginScene → GetDeviceCaps ×2 → CreateAdditionalSwapChain → Present (0x10023fb9)`.
- O **SIGSEGV nativo com `addr=nil`** acontece exatamente ali (chamada de função NULL dentro do
  runtime, PLT), imediatamente antes de o `Present` ser logado. `F2_BARE=1` (pula
  autotest/watchdog/discord/texrep no handler) **não** evitou.
- Hook novo em `com.c`: `F2_STOP_DEV=1` faz `longjmp` para o harness logo após o `CreateDevice`
  (é o que permite chegar no frame sem passar pelo build de shaders do init).
- Diagnóstico auxiliar: `com_last_name()/com_last_method()` (último método COM chamado) e
  `com_device_obj()`.

## F2 — GATE FECHADO (2026-11-20 23:5x): device + Present pelo código liftado do RendDX9

**PASS**: o renderer (código liftado do `RendDX9.dll`) cria o device na HLE e chama `Present`
(slot `0x44`) frame após frame, sem crash. Saída real (`/tmp/f2_gate_present.log`,
`F2_PRESENTLOG=1 F2_STOP_DEV=1 F2FRAME=1 F2FRAMES=5`, exit **0**):

```
com: CreateDevice flags 0x0: x87 control word 027f -> 007f
com: CreateDevice request 0x0 (windowed)
com: IDirect3DDevice9 created 0x30000a30 (1280x720)
COM: IDirect3DDevice9::CreateVertexShader / CreatePixelShader / CreateVertexDeclaration -> S_OK
  [COM] IDirect3DDevice9::BeginScene -> 0x00000000
  [COM] IDirect3DDevice9::GetDeviceCaps x2 -> 0x00000000
  [COM] IDirect3DDevice9::CreateAdditionalSwapChain (3 arg) -> 0x00000000
com: IDirect3DDevice9::Present #1 (slot 0x44) -> S_OK
[f2] frame 1 returned
... idem frames 2..5, Present #2..#5 ...
```

### Causas-raiz desta rodada

| # | causa-raiz | arquivo | fix |
|---|---|---|---|
| 17 | **`D3DXAssembleShader` devolvia S_OK sem escrever `*ppShader`**. O código liftado faz `mov eax,[ppShader]; mov ecx,[eax]; call [ecx+0xc]` (slot `0xc` = `ID3DXBuffer::GetBufferPointer`); com `ppShader == NULL` isso vira **called object NULL** → SIGSEGV `addr=nil` exatamente antes do `CreateAdditionalSwapChain`/`Present`. Era ESSE o NULL do `call *0x44`, não o swapchain. | `win32.c` | handler `D3DXAssembleShader` (7 args, `@0x70023ea3` e `@0x70023ef1`) que devolve um `ID3DXBuffer` real + zera `*ppErrorMsgs` |
| 18 | **`D3DXAssembleShader` com `nargs=0`** em `gen/rdx/impargs.c`: é stdcall de **7** args e o call site liftado **não** desempilha (`PUSH` de 7 + retorno direto para locals de `ebp`) → 28 bytes de lixo por shader montado | `win32.c` (`fix[]`) | `nargs=7` (+ `D3DXCreateBuffer`=2) |
| 19 | **Símbolos do runtime NFSU2 ausentes do link** viram "chamada para o padding depois da PLT anterior": `vs_compile` (chamado por `CreateVertexShader`/`CreatePixelShader`) e `watchdog_on_present`/`hfr_fast`/`texrep_frame` (chamados no handler de `Present`) → SIGSEGV `addr=nil`/`addr=0x22` em endereço de padding (`0x3a4c20`, `0x3a6140`) | link F2 + `bfh_f2_stubs.c` (novo) | `vsemu.c` de `nfsu2-web-src/runtime` compilado no link (compilador de shader token real) + stubs inertes dos subsistemas NFSU2 (watchdog/discord/texrep/perflog/hfr) |

### HLE nova: `ID3DXBuffer` (`d3d9_tables.h` + `com.c`)
- interface `IF_D3DXBUF` com `{QueryInterface, AddRef, Release, GetBufferPointer@0xc, GetBufferSize@0x10}`
  e `com_d3dxbuf_new(src,len)` (payload em memória guest; header COM normal).
- `D3DXAssembleShader` monta um programa **estruturalmente válido e vazio** para o perfil declarado
  no início do fonte (`ps_`/`vs_` → token de versão + `END`, 8 bytes), que é exatamente o que
  `Create*Shader` deste runtime consome. **Limite honesto**: o runtime não tem compilador de
  HLSL/asm de shader — o *conteúdo* dos shaders do BFH ainda não é compilado (card de D3DX);
  o que a F2 prova é o caminho device→swapchain→Present.

### Como reproduzir (receita de build ATUALIZADA)

```bash
cd /root/bfh-work/bfh-runtime
GEN=/root/bfh-work/nfsu2-web-src/gen/all; RDX=/root/bfh-work/nfsu2-web-src/gen/rdx
# runtime do jogo + harness (só os alterados precisam recompilar)
for f in mem dispatch fileio win32 win32_ext overrides com d3dx_hle bfh_srvimp bfh_stubs \
         modheap debug autotest shard_extra shard_crt shard_crt2 msvcp_str module rdx_main bfh_f2_stubs; do
  nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $f.c -o /tmp/rdxrt/$f.o; done
# vsemu.c: o compilador de shader token (vem do runtime NFSU2 completo)
nice -n 19 gcc -O0 -w -I. -I/root/bfh-work/nfsu2-web-src/runtime -c \
  /root/bfh-work/nfsu2-web-src/runtime/vsemu.c -o /tmp/rdxrt/vsemu.o
for f in fntab impargs modinfo; do nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $RDX/$f.c -o /tmp/rdxrt/rdx_$f.o; done
gcc -O0 /tmp/bfhobj2/*.o /tmp/bfhrt/fntab.o /tmp/bfhrt/impargs.o /tmp/rdxobj/*.o /tmp/rdxrt/*.o \
    -o /tmp/bfh-d3d -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all
# gate
F2_PRESENTLOG=1 F2_STOP_DEV=1 F2FRAME=1 F2FRAMES=5 nice -n 19 timeout 120 /tmp/bfh-d3d
```

### Próximo muro (F3) — init completo, sem o harness pular o meio
Rodando **sem** `F2_STOP_DEV` (`COMTRACE=1 F2FRAME=1 /tmp/bfh-d3d`, log `/tmp/f2_b50_fullinit.log`)
o init continua: `vsprintf_s` monta os `#define A2MEnable/A2MDisable`, o renderer pede serviços
(`IRdxServiceStub::s14`) e então:

```
[UNRESOLVED INDIRECT CALL] target=0x00000000  return=0x7005a260
    ecx=380003e8 eax=380003e8 arg1=00000007
[fatal] SIGSEGV ... guest eip=0x70072e88 last COM=s14 m14
```

`0x380003e8` é um objeto do harness com **vptr = 0** (o stub de serviço que a HLE devolve) — é o
mesmo muro de sempre: **os singletons de settings/BfGlobal do exe**. Rotas: **(C)** interceptar
`LoadLibraryA("RendDX9.dll")`+`GetProcAddress("initDll")` no HLE e deixar o exe montar os
singletons (preferida, o exe já está 100% liftado) ou **(A)** implementar os singletons no runtime.
Nada disso bloqueia a F2: o gate (device + Present pelo código do renderer) está fechado.

## F3 — I/O de arquivos: dois bugs de LIFT/LINK encontrados; gate NÃO fechado

**Resultado honesto: o gate da F3 (N arquivos do jogo abertos) NÃO foi atingido — 0 aberturas.**
Mas o boot saiu do loop de `/GS` e passou por TODO o init estático do CRT; o muro seguinte é
arquitetural (objeto de serviço com slot de vtable 0), o mesmo documentado na F2.

Binário desta rodada: `/tmp/bfh-f3` (shards do exe + runtime + `genexec.o`).
Evidência: `/tmp/F3_EVIDENCE.txt`, logs `/tmp/f3_boot3.log` (antes), `/tmp/f3_boot6.log` (depois),
`/tmp/f3_w32b.log` (W32LOG).

### Causa-raiz #20 — `repz ret` mal liftado em `__security_check_cookie` (`shard_0026.c`)

`0x8adf18` = `cmp [0x1135bd0], ecx; jne 0x8adf22; 0x8adf20: f3 c3 (repz ret)`.
O lifter NÃO decodifica o `ret` com prefixo `rep` e emitiu:

```c
L_008adf20: unsupported_insn(c, 0x8adf20u, "repz ret"); goto L_008aec76;  /* WRONG */
```

Como `L_008aec76` é o corpo de `__report_gsfailure`, **toda verificação de cookie que PASSAVA**
caía no caminho de falha → `_crt_debugger_hook` → `TerminateProcess(0xC0000409)` em loop
(era ISSO, e não as strings, o `/GS failure` da F1).
Único sítio no lift inteiro (`grep -c unsupported_insn gen/all/*.c` = 1).
**Fix:** o bloco passou a ser `return;` (semântica de `f3 c3`). Arquivo: `gen/all/shard_0026.c`.

### Causa-raiz #21 — `run_generated` (interpretador de código NÃO liftado) faltava no link

4484 inicializadores estáticos do exe (`.CRT$XCU` em `.rdata` `0xd1f208..0xd23818`) apontam para
funções em `0xcf6xxx..0xd0xxxx` que **não estão na lista de funções liftadas** (`nm` = 0 símbolos
`sub_00cf*`). Elas rodam pelo `dispatch_indirect` → `g_dtab` = 0 → `run_generated`.
Sem `genexec.o` no link, `run_generated` era símbolo não resolvido → a chamada caía no padding da
PLT e **os inicializadores não faziam efeito**.
Consequência visível: `[0x11dc61c]` (singleton de settings, escrito só em `0xcf6697`:
`mov [0x11dc61c], eax`) ficava 0; o exe então fazia `ecx = MR32(0x11dc61c)` = 0 e inseria as
configurações padrão num `std::map` em `0x90` (objeto inexistente) → loop de milhões de
`operator<` (visto em W32LOG).

**Fix:** `genexec.o` no link + `bfh-runtime/genexec.c` (cópia própria) com opcodes que faltavam:
x87 (`D8..DF`: fld/fst/fstp m32/m64, fild/fistp, fadd/fmul/fsub/fdiv(+r), fld st(i), fxch, fld1,
fldz, fchs, fabs, fldcw/fnstcw/fnstsw), `0x84/0x86/0x87`, `xchg eax,r`, `0x80`, `0xF6`, `0xFE`,
shifts 8-bit (`0xC0/0xD0/0xD2`), `cwde/cdq/sahf/lahf/leave/lock/fwait`, prefixo `fs:/gs:`
(`A1/A3`), `rep movs/stos` e `rep ret`, `movs/stos` simples.
`GENTRACE=1` passou a logar (uma vez por opcode) o que o interpretador não executa.

### Receita de build ATUALIZADA

```bash
cd /root/bfh-work/bfh-runtime
GEN=/root/bfh-work/nfsu2-web-src/gen/all; RDX=/root/bfh-work/nfsu2-web-src/gen/rdx
# (shards do exe já compilados em /tmp/bfhobj2; shard_0026.c tem o fix do cookie)
nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $GEN/shard_0026.c -o /tmp/bfhobj2/shard_0026.o
for f in main mem dispatch fileio win32 win32_ext overrides com d3dx_hle bfh_srvimp bfh_stubs \
         modheap debug autotest shard_extra shard_crt shard_crt2 msvcp_str module bfh_f2_stubs genexec; do
  nice -n 19 gcc -O0 -w -I. -I$GEN -I$RDX -c $f.c -o /tmp/bfhrt3/$f.o; done
cp /tmp/bfhrt/fntab.o /tmp/bfhrt/impargs.o /tmp/bfhrt3/
# rdx_fntab/rdx_impargs/rdx_modinfo: win32.c referencia g_rdx_imp[]/g_rdx_imp_count
nice -n 19 gcc -O0 /tmp/bfhobj2/*.o /tmp/bfhrt3/*.o /tmp/rdxrt/rdx_fntab.o /tmp/rdxrt/rdx_impargs.o \
     /tmp/rdxrt/rdx_modinfo.o -o /tmp/bfh-f3 -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all
GENTRACE=1 FILELIST=1 timeout 60 nice -n 19 /tmp/bfh-f3
```

### Muralha atual (ordem exata) — bloqueia a F3

`sub_0048be6c` → `sub_00470b38` → **chamada virtual com slot 0** (`target=0x00000000`,
`return=0x00470b59`, `ecx` = objeto no heap `0x102bbfdc`): objeto de serviço cujo vtable o runtime
não monta (mesma família do muro C/A da F2 — singletons `BfGlobal`/`SettingsRepostitory`).
Em volta dele o guest gira em `basic_string::swap`/ctor de cópia (4,8M/25 s) e **nenhum**
`CreateFileA`/`FindFirstFileA` é chamado ainda → `fileio_call` não é alcançado.
Rotas: **(C)** interceptar `LoadLibraryA("RendDX9.dll")`+`GetProcAddress("initDll")` no HLE e
deixar o exe montar os singletons; **(B)** liftar as funções de `0xca0000..0xcf0000` (as 4484
inicializadoras + vizinhas) em vez de interpretá-las.

### Estado do I/O de arquivos (`fileio.c`) — nada a corrigir ainda

`fileio_set_root("/root/bfh-work/poc/game/bfheroes.exe")` → root correto
(`file: game root folder = /root/bfh-work/poc/game`, logado no boot). `resolve_in` já resolve
`NFSU2\...`/relativo com case-insensitive. `fileio_call` já cobre `CreateFileA`,
`FindFirstFileA/FindNextFileA`, `GetFileSize`, `SetFilePointer`, `ReadFile/WriteFile`,
`GetFileAttributesA`, `GetFullPathNameA`, `CreateDirectoryA`, overlapped. **O que falta é o boot
chegar lá**, não a camada de I/O.

## F3 (rodada 2) — lift de 34% do .text que faltava; gate de I/O provado na camada, boot ainda antes do I/O

Binários: `/tmp/bfh-f3v3` (atual), `/tmp/bfh-f3` (rodada 1). Evidência de I/O:
`/tmp/F3_IO_EVIDENCE.txt`. Levantamento: `/tmp/genall3.log`.

### Causa-raiz #22 — 34% do `.text` nunca foi liftado (a "cauda" era só a ponta)

A lista de funções (`out/seeds.txt`, 116.685 entradas do IDA) **não cobre o binário**: 3,07 MB de
`.text` (34%) ficam em 487 buracos, sem nenhuma entrada. Não é só `0xca0000..0xd1e9af`: há um buraco
de **1,6 MB** em `0xa19807..0xba0119` e outro de 500 KB em `0xc955a4..0xd0fd8d`. São métodos
virtuais/callbacks/templates que só são alcançados por ponteiro — o closure do IDA nunca os viu.
O boot cai neles por tabela de inicializadores e o `genexec` os interpreta: ao sair da função ele
entra em dados (`[gen] cannot execute op=... at 0x012b95c8`) e destrói o estado do guest.

Sementes (`tools/gap_seeds.py`, novo): por buraco, varredura linear com `capstone` e entradas em
(a) início do buraco, (b) logo após `ret`/`retn` + padding, (c) após corrida de `int3`, (d) alvos de
`call`/`jmp rel32` dentro do buraco, (e) prólogos `55 8b ec | 55 8d 6c 24 | 55 83 ec/81 ec | 8b ff`.
Mais os 4.484 alvos da tabela `.CRT$XCU` (`0xd1f208..0xd23814`) e os endereços que o `GENLOG` viu o
interpretador executar. **128.785 sementes** → **129.051 funções** (eram 116.699), 277 MB de C.
`MISSING: 3`, traps 66 (todos de semente falsa em dados; nenhum em código executado).

### Causa-raiz #23 — o "objeto de serviço com slot 0" da F3-1 era um **IAT slot zerado por nós**

O `[UNRESOLVED INDIRECT CALL] target=0x00000000 return=0x00470b59` **não** era vtable de serviço:
`return=0x470b59` é o retorno de `call dword ptr [0x12b9540]` em `0x470b53`, e esse slot é o import
`MSVCP90!??0basic_string(ABV01)` (copy ctor). O slot estava **correto** no init (`0xf00000d6`) e
virava **0** durante o boot: o handler `?swap@` do `msvcp_str.c` foi chamado com um `this`/`other`
que apontava para dentro de `.idata` e escreveu 16 bytes por cima do slot (watchpoint de hardware no
`g_mem+0x12b9540`, gatilho em `msvcp90_call`). A partir daí **toda** chamada àquele import ia para 0
e o `dispatch_indirect` engolia a chamada deixando os argumentos na pilha → cascata de esp errado.
**Fix:** `not_a_string()` recusa objetos em `.idata/.rsrc` (com log de uma linha) e `str_valid()`
recusa um `basic_string` com tamanho/capacidade impossíveis (`size=100592312 res=4767396`) — antes
disso o `memset` do `str_assign` pedia ~4 GB e o demand pager matava o processo em `g_mem+4G`.

### Causa-raiz #24 — `?swap@` com `nargs=0`: 4 bytes de pilha vazados por chamada

`argcount.py` não lê a contagem de um import de DLL e deixa 0. `?swap@basic_string` é `__thiscall`
(`QAE`/`QAEXAAV12@@Z` = **1** argumento) e o call site **não** desempilha. Dentro do loop de
`std::vector<string>` (0x48be6c, `_Ufill`) isso deslocava o frame SEH em 4 bytes por elemento: com
~4 elementos o `__SEH_epilog4` (0x8ae022) restaurava `ebx/esi/edi` dos slots errados (`esi` virava
`0x05feeab5`) e o "end iterator" do vetor ficava `0x900048c0` → **loop infinito**. Provado com
prints no shard: `esi=0117657c` antes, `05feeab5` depois; com o fix a mesma sequência segue
`ebx=1,2,3,...,0x8d` (141 strings) sem corromper nada.
**Fix:** `nargs=1` para `?swap@?$basic_string...QAEXAAV12@@Z` em `win32.c` (`fix[]`).

### Causa-raiz #25 — imports W (`CreateFileW` & cia.) sem handler e sem nargs

`bfheroes.exe` importa **`CreateFileW`, `FindFirstFileW`, `FindNextFileW`, `DeleteFileW`, `MoveFileW`,
`CopyFileW`, `CreateDirectoryW`, `GetCurrentDirectoryW`, `SHFileOperationW`** — não as formas `A`
(que o runtime já tinha). Sem handler, o engine não abre **nenhum** arquivo.
**Feito** em `fileio.c`: conversores `w2a`/`a2w`, um *scratch* de paths (0x0F060000) para reaproveitar
os corpos `A` via `goto` (CreateFile/CreateDirectory/DeleteFile/MoveFile/CopyFile/GetFileAttributes/
FindFirst/FindNext), `WIN32_FIND_DATAW` real (`cFileName` WCHAR[260] em +44, 592 B) e
`SHFileOperationW` (FO_DELETE/MOVE/COPY/RENAME sobre `pFrom`, lista dupla-NUL).
**nargs corretos** em `win32.c fix[]` (7/2/1/2/3/2/2/2/1).

### `msvcp90_call`: predicados `__cdecl` recusados pelo `if (!self)`

`??$?M` (operator< de string, `YA_NABV...`) é função livre `__cdecl`: `ecx` não significa nada. O
handler exigia `ecx != 0` e devolvia "não é meu" → `UNIMPLEMENTED`, e `std::map<string,...>` precisa
dele. **Fix:** a checagem de `self` vale só para os métodos `__thiscall`; `??$?H`/`?M`/`?8`/`?9`/`?O`
seguem direto para o corpo que lê tudo da pilha.

### Evidência de I/O (gate da camada): `/tmp/F3_IO_EVIDENCE.txt`

`FILETEST=1 /tmp/bfh-f3v3` (drive direto da camada, já que o boot ainda não chega nela):

```
file: game root folder = /root/bfh-work/poc/game
  [file] CreateFileW("InstallationData.xml") -> ".../game/InstallationData.xml"  OPEN
[filetest] CreateFileW(InstallationData.xml) handled=1 handle=0x00900001
[filetest] GetFileSize -> handled=1 size=385
[filetest] ReadFile -> handled=1 ok=1 first bytes: <?xml version="1.0" ?>

  [file] FindFirstFileW("*.dll") -> found
[filetest]   find[0]: "zlib122.dll" attr=0x80
[filetest]   find[1]: "d3dx9d_29.dll" attr=0x80
[filetest]   find[2]: "msvci70.dll" attr=0x80
[filetest]   find[3]: "PCRegExp.dll" attr=0x80
  [file] CreateFileW("DATA\SETTINGS\NOPE.INI") -> ".../NOPE.INI"  FAILED
[filetest] CreateFileW(missing) handled=1 handle=0xffffffff (INVALID_HANDLE esperado)
[filetest] done: 1 opens, 1 failed
```

Ou seja: **path W→root resolvido, arquivo real aberto, tamanho, leitura (conteúdo real), scan de
diretório com nomes UTF-16 e falha limpa** para o que não existe. O que falta é **o boot chegar
nessa camada** — o engine ainda não chamou `CreateFileW` (`grep -c '\[file\]'` no boot = 0).

### Muralha atual (F3 não fechada)

O boot agora passa CRT, `_initterm` (4.488 inicializadores, com efeito real), settings, `WinMain` e
entra no init do engine: `sub_008ae4ff` → … → `sub_00ce7ff1` (inicializador) → `sub_0083248b` →
`sub_00832b3b`, onde gira (amostrado com SIGINT: `win32_call`/`getenv` dentro de
`sub_00832b3b`, depois do `??$?M` passar). É uma travessa de `std::map<string,…>` no init — o
próximo passo é saber se é loop por comparador errado ou volume.
Não há mais crash: **exit=124 (timeout), sem SIGSEGV**, e o vetor de 141 strings é montado.

### Receita de build (atualizada)

```bash
cd /root/bfh-work/nfsu2-web-src
# sementes: lista do IDA + buracos + alvos da .CRT$XCU + o que o GENLOG viu
.venv/bin/python /root/bfh-work/bfh-runtime/tools/gap_seeds.py \
    /root/bfh-work/poc/game/bfheroes.exe out/seeds.txt /tmp/seeds_gaps.txt
cat /tmp/seeds_gaps.txt /tmp/genentries*.txt | sort -u > /tmp/seeds_v3.txt
SEEDS=/tmp/seeds_v3.txt GENOUT=gen/all2 nice -n 19 .venv/bin/python tools/genall.py \
    /root/bfh-work/poc/game/bfheroes.exe 64
cp gen/all/impargs.c gen/all2/impargs.c
ls gen/all2/shard_*.c | xargs -P 6 -I{} sh -c 'b=$(basename {} .c); nice -n 19 gcc -O0 -w \
    -I/root/bfh-work/bfh-runtime -I/root/bfh-work/nfsu2-web-src/gen/all2 -c {} -o /tmp/bfhobj4/$b.o'
cd /root/bfh-work/bfh-runtime   # runtime com GEN=gen/all2
nice -n 19 gcc -O0 /tmp/bfhobj4/*.o /tmp/bfhrt4/*.o /tmp/rdxrt/rdx_{fntab,impargs,modinfo}.o \
    -o /tmp/bfh-f3v3 -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all
```

Ferramentas novas no runtime: `tools/gap_seeds.py`, `GENLOG=<file>` (genexec registra cada endereço
onde o interpretador é entrado — é a lista de sementes que falta), `NOFUNC=0xaddr,...` (tira
endereços do `g_dtab` para rodar no interpretador e comparar com o lift), relatório `[fatal]` no
`main.c`, e `FILETEST=1` (drive da camada de I/O).

Aviso de higiene: `gen/all2/shard_0000/0049/0054/0057/0061/0063.c` têm `fprintf` de diagnóstico
gated por `D48C314`/`D48BE6C`/`D48BF69`/`D48BFDF`/`DSEH` (custo zero sem a variável); remover antes
de um build "limpo".

## F3b (rodada 3) — o muro `sub_00832b3b` era ABI, não lift: 5 causas-raiz a menos, boot no init dos serviços

Binário: `/tmp/bfh-f3v4` (129.051 funções de `gen/all2`). Evidência completa:
**`/tmp/F3B_EVIDENCE.txt`**. Base anterior preservada em `/tmp/bfh-f3v3.base`.

### Causa-raiz #26 — `_onexit` (import __cdecl) era limpo DUAS vezes; o `esi` do `?find` virava 0

O muro amostrado (`sub_00832b3b`, dentro de `sub_0083248b` ← `sub_00ce7ff1`) **não era laço de
comparador nem volume**: o `this` do `std::map` era **NULL**. `_Tree::insert` descia em `node 0`
(`[0+0x2d] == 0`, `[0] == [0+8] == 0`) para sempre. A origem:

```
[d8244b] entry ecx=05feeee4 guard=00000000
[d8244b] after map ctor: esi=011ddac0
[d8244b] after atexit: esi=00000000 eax=ffffffff   ← esi perdido no _atexit
[d8248b] sub_0083244b -> eax=00000000
```
`_atexit` (`sub_008ae0f7`) chama `_onexit` — import **__cdecl** com 1 argumento, e o call site
liftado faz `pop ecx`. `win32_call` ainda somava `esp += 4*nargs` (nargs=1 da tabela): **over-pop de
4 bytes**, o frame do `__SEH_prolog4` derivava e o `__SEH_epilog4` restaurava `esi` do slot errado
(0). `mov eax,esi` entregava 0 ao insert.

**Fix (win32.c, `win32_init`)**: todo import de **MSVCR90.dll é __cdecl** → `nargs = 0` (o call site
liftado já limpa). `_onexit`(1), `_stricmp`(2), `_getcwd`(2), `atoi`(1), `atof`(1), `exit`(1),
`fclose`(1), `_time64`(1)… vazavam/estouravam 4·n bytes por chamada. Depois do fix o registro de
classes do engine é montado (`ScoreManager`, `Player`, `SoldierNetworkable`, `SimpleObjectNetworkable`,
`RotationalBundleNetworkable`, `FreeCameraNetworkable`, `OverheadCameraNetworkable`,
`ItemObjectNetworkable`, …) e o boot **passa de `sub_00832b3b`**.

`NOFUNC=0x832b3b` **não classifica** esta função: a chamada em `sub_0083248b` é **estática**
(`PUSH32(0x832b4fc); sub_00832b3b(c);`), fora do `g_dtab` — zerar a tabela não muda nada
(confirmado: com NOFUNC o stack continua em `sub_00832b3b` nativo). Idem `sub_008ae1e0` vs
`sub_008ae4ff`: existem duas cópias liftadas da inicialização do CRT e quem roda é a de `shard_0010`.

### Causa-raiz #27 — a arena do heap do BFH comia o scratch do CRT (`0x0F02xxxx`)

`bfh_stubs.c` fazia bump a partir de `0x0F000000`, **sem limite**. O scratch do runtime mora em
`0x0F020020` (`_acmdln`), `0x0F0300xx` (`_fmode`/`__argv`) e `0x0F06..0x0F0B` (`fileio.c`). Em
segundos o bump cruzou `0x0F020020` e o `memset` do `gheap_alloc` zerou `_acmdln` →
`__tmainCRTStartup` entregou `lpCmdLine = NULL` ao `WinMain` → o check de lançamento
(`strstr(lpCmdLine, "+sessionId")` em 0x402626) caiu em `MessageBoxA` + `ShellExecuteA` + `exit()`
**1.211.492 vezes em 20 s** (o `exit` é stub e retorna).
**Fix**: arena em `0x10000000..0x2F000000` (o range que `heap.c` dá ao heap do guest e que o guard do
`overrides.c` já varre), com limite e log de exaustão.

### Causa-raiz #28 — SSO de `basic_string<wchar_t>` (limiar 8/7, não 16/15)

O HLE usava `15/16` para todo `basic_string`. No MSVC9, `basic_string<wchar_t>` tem `_BUF_SIZE = 8`,
`_Myres` inline = **7** e o limiar de heap é **8**. Com `_Myres = 15` num wstring vazio, o código do
guest (`cmp [_Myres],8; jae usa _Ptr`) lia `_Bx._Ptr = 0` → `c_str()` NULL. Agora
`str_inline_res()` / `str_min_heap()` / `DATA_EL()` são element-aware (init, assign, append, reserve,
valid, cmp, find, c_str, substr).

### Causa-raiz #29 — `malloc/calloc/realloc/free` de MSVCR90 não existiam

Eram UNIMPLEMENTED (retornavam 0). O `operator new` do exe (0x867bb1) chama o import: **todo objeto
do engine depois do `WinMain` nascia no endereço 0** e os vtables vinham de NULL
(`call [edx+0x14]` com `edi = 0`). Agora alocam na arena com header de 8 bytes (para `realloc`);
`free` é no-op (arena não reusa, e ponteiro de `bf_malloc` não pode ser desmapeado).

### Causa-raiz #30 — `?substr@`, `?compare@(pos,n,str,off,n2)`, `tolower`, `_stricmp`, `_strnicmp`, `strcpy_s`, `_time64`, `SystemParametersInfoA`

Todos UNIMPLEMENTED devolvendo 0. `tolower` zerava cada caractere: um nome de classe normalizado
virava string vazia (lookup não acha nada). `?substr@` e o `?compare@` de 5 argumentos são usados na
inicialização. Implementados (`msvcp_str.c` com `str_cmp_rng`/`str_substr`; `win32_ext.c` para os C
strings — todos __cdecl, o call site limpa).

### Gate da F3 — AINDA NÃO FECHADO

`FILELIST=1 timeout 120 /tmp/bfh-f3v4` → exit 124, `grep -c '\[file\]'` = **0**, `MESSAGEBOX` = 0.
O boot passa CRT, `_initterm`, settings, `WinMain`, o check de lançamento e o registro de classes;
entra no init dos serviços e **ainda não chega ao primeiro `CreateFileW`**. UNIMPLEMENTED restantes:
`_onexit`, `__getmainargs`, `register_err_callback` (MemoryDll).

### Novo muro (medido) — o vetor de serviços entrega NULL e o `esi` do chamador volta lixo

Loop em `0x47183f` (dentro de `sub_00471367`, `shard_0018`):
`push [ [_Myfirst] + esi*4 ] ; call [[singleton 0x11df160]+0x14]` (= `sub_008609a0`).
```
[d47183f] #1 eax(begin)=10043e60 end=10043edc esi=0 elem=00000000
[d47183f] #2 eax(begin)=10043e60 end=10043edc esi=2835184333 elem=0000dead
[d860a0] ENTER from ret=0047184d arg=[esp+4]=00000000 ecx=1003ef50
[d860a0] call#3600000 after virtual: begin=00000000 end=00000000 stride=0x24
```
O vetor de serviços está em `0x117541c` (`_Myfirst` +4, `_Mylast` +8). O `push_back` (0x472b42)
recebe valores válidos, mas **depois do primeiro crescimento o buffer novo perde o elemento 0**:
```
#1 value=10043b00 begin=00000000 count=0
#2 value=10043b20 begin=10043b10 e[0]=10043b00
#3 value=10043b40 begin=10043b30 e[0]=00000000 e[1]=10043b20   ← realocou e perdeu o 0
```
Com `vec[0] = NULL` o método virtual é chamado com NULL, dentro dele `eax = [0] = 0` e `call [eax]`
cai em 0 (`dispatch_indirect` engole); o `esi` do chamador volta **0xA9000BCD** → 3,6 milhões de
iterações em 18 s, sem fim. Próximos alvos: (a) a cópia do grow do `std::vector`
(`0x471996`/`0x471aff`, `_Alval.allocate/construct` + allocator virtual) que perde o primeiro
elemento; (b) o desbalanceamento de pilha dentro de `sub_00860544`/`sub_008609a0` que corrompe `esi`
(mesma classe do `_onexit`, agora num import __stdcall/thiscall).

### Receita de build (F3b)

```bash
cd /root/bfh-work/bfh-runtime
# shard alterado (diagnóstico gateado por env):
nice -n 19 gcc -O0 -w -I. -I/root/bfh-work/nfsu2-web-src/gen/all2 -c \
    /root/bfh-work/nfsu2-web-src/gen/all2/shard_00XX.c -o /tmp/bfhobj4/shard_00XX.o
nice -n 19 gcc -O0 /tmp/bfhobj4/*.o /tmp/bfhrt4/*.o \
    /tmp/rdxrt/rdx_{fntab,impargs,modinfo}.o -o /tmp/bfh-f3v4 \
    -lm -lpthread -lcrypto -Wl,--unresolved-symbols=ignore-all      # ~3 s de link
FILELIST=1 timeout 120 nice -n 19 /tmp/bfh-f3v4
```

Diagnósticos novos (todos por env, custo zero sem a variável): `D832B3B`, `D860544`, `D47183F`,
`D472B42`, `DMALLOC`, `MSVCPDBG` (e o `STRDBG` que já existia). Shards tocados:
`0021` (insert), `0062`/`0063` (chamador do insert), `0009`/`0010` (CRT/tabela de argv),
`0057` (`sub_008609a0`), `0050`/`0018` (loop de serviços).

### Rodada 3b — `memmove_s`, `?rfind@`, exit do guest; muro final no `basic_stringstream`

**(#31) `memcpy_s`/`memmove_s` liam a origem do argumento errado.** A assinatura é
`errno_t memcpy_s(void *dst, size_t dstsz, const void *src, size_t n)` e o handler usava
`s = ARG(c,1)` (= `dstsz`) como origem. Medido com `DCOPY=1`:

```
[dcopy] memmove_s(dst=10043b30, src=00000004, n=4) src[0]=0000dead dst[0]=00000000 from=00471bec
```

Era o grow do `std::vector` do engine (`0x471bec`) copiando do vazio: o vetor de serviços
(`0x117541c`) perdia o elemento 0, o loop `0x47183f` chamava o método virtual com **NULL**
(`call [0]` engolido pelo `dispatch_indirect`) e o `esi` do chamador voltava **0xA9000BCD** →
3,6 M de iterações em 18 s, sem fim. **Fix**: `dst=ARG0, dstsz=ARG1, src=ARG2, n=ARG3`.

**(#32) `?rfind@basic_string` sem HLE.** UNIMPLEMENTED (0x859d98/0x859db4) devolvia lixo e o
caller dimensionava buffer de pilha com ele → o check /GS disparava. Implementado (PBD/ABV/char,
com `pos`/`n`).

**(#33) `ExitProcess`/`TerminateProcess` não terminavam nada.** O runtime só imprimia e voltava,
então o caminho de falha do check de lançamento (MessageBox + `exit` stub) girava para sempre
(36 M linhas em 120 s). **Fix (`main.c`)**: `g_exit_jmp` armado em volta de `sub_008ae4ff`; um
`TerminateProcess`/`ExitProcess` do guest faz `longjmp` e o boot termina no ponto exato onde o
jogo decidiu sair.

### Muro atual (nomeado) — `basic_stringstream` sem HLE deixa um stream com vtable NULL

```
[hle] UNIMPLEMENTED MSVCP90.dll!??0?$basic_stringstream@...QAE@H@Z  (0x0085d7f4, 0x0085e24c, 0x007f7f0c)
[hle] UNIMPLEMENTED MSVCP90.dll!??6?$basic_ostream@...QAEAAV01@M@Z  (0x007f7f23)
[UNRESOLVED INDIRECT CALL] target=0x00000000 return=0x0040b02b  (arg1=1 arg2=0 arg3=0xb)
[hle] UNIMPLEMENTED MSVCR90.dll!_crt_debugger_hook
*** guest TerminateProcess(3221226505) - exiting        (0xC0000409 = STATUS_STACK_BUFFER_OVERRUN)
```
Em `0x40b020`: `ecx = [esi+0x10]; eax = [ecx]; push 1; call [eax+0x40]` — o objeto em
`[esi+0x10]` tem **vtable NULL** porque o ctor de `basic_stringstream` (e das bases
`basic_iostream`/`basic_stringbuf`) não existe no HLE; o `call` cai em 0, o dispatch engole e o
check /GS do MSVCR90 derruba o processo.

**Feito em seguida (#34)**: HLE mínimo de `basic_stringstream` em `msvcp_str.c` — side table
`obj → string` (arena), vptr fake em `0x0E000000` com todos os slots apontando para um
`ss_stub_fn` registrado por `dispatch_patch` (assim `call [eax+0x40]` retorna em vez de ir para 0),
ctor/dtor, `operator<<` (PBD/string/int/unsigned/float/double/char/int64) e `?str@` por sret. Os
5 UNIMPLEMENTED de iostream sumiram e o log caiu de 21 M para ~875 linhas. `GetThreadTimes` e
`GdiplusStartup` também entraram (stub: token em 0x0F050000, Ok).

**Muro final (ainda)**: `TerminateProcess(0xC0000409)` a partir de `sub_0040afa6+0x85`:
em `0x40b01a` o código faz `ecx = [esi+0x10]` (o vptr de um `basic_stringstream` **embutido** no
objeto `esi`), `cmp ecx,0` e `call [ecx+0x40]`; o vptr está **0**, então o `call` vai para 0, o
dispatch engole e o /GS derruba o processo — ou seja, um objeto cujo ctor nunca escreveu o vptr
está sendo destruído (caminho de cleanup) e o vptr nulo converte uma saída limpa num crash.
`SSDBG=1` mostra os ctors de stringstream que registramos (heap e pilha); o objeto de `[esi+0x10]`
não está entre eles → falta descobrir quem constrói esse objeto (classe do engine com stream
embutido) e por que o ctor dele não roda/escreve o vptr.

**Gate da F3**: `FILELIST=1 timeout 90 /tmp/bfh-f3v4` → exit 0 (o guest termina o processo),
`grep -c '[file]'` = **0**. AINDA NÃO FECHADO.

### F3c (rodada 4) — o muro do `basic_stringstream` era UM bug de prefixo FS no interpretador

Evidência: `/tmp/F3C_EVIDENCE.txt` (medidas) e `/tmp/F3C_GATE.log` (gate). Binário:
`/tmp/bfh-f3v4` (base anterior em `/tmp/bfh-f3v4.base-f3b`). Shards inalterados.

**(#35) `?erase@basic_string` sem HLE.** Com o `this` certo (depois de #37), o boot entrou num
laço em `sub_008592ae`: `push 2 / push 0 / push "//" / call find` → `cmp eax,[npos] / jne` →
`push 1 / push eax / call erase`. `?erase@...QAEAAV12@II@Z` era UNIMPLEMENTED e não mexia na
string, então `while (find() != npos) erase()` nunca terminava: **2,7 GB de log em 180 s**, só
com essa mensagem. Implementado (`msvcp_str.c`): memmove do rabo, terminador, `_Mysize`.

**(#36) O log "first call" não deduplicava nomes mangled.** `autotest_note_unimpl` guarda 48
bytes e comparava com `strcmp`; nome maior que 47 nunca casa → uma linha por chamada. Agora
`strncmp(seen[i], name, 47)`. Sem isso qualquer laço guest vira um arquivo de gigabytes.

**(#37) A RAIZ do `call [eax+0x40]` com vtable NULL (`0x40b028`, retorno `0x40b02b`).** Não era
o stringstream: era o `this` do init do engine valendo **0**.
Medido com `D410A=1` (marca `edi/esi/esp/eax` depois de cada chamada de `sub_00410ad7`):
`edi=0x1003ed90` até a chamada #8; na #9 (retorno de `sub_0040c058`) `edi=0` e
`esi=0xF00000ED`. Causa: `sub_0040c058` tem `jmp DWORD PTR [eax*4+0x40f69b]` (tabela de
switch) e o lift emite `DISPATCH_TAIL`; os alvos da tabela são **blocos no meio da função**,
não entradas de função, então `dispatch_indirect` não acha e cai no interpretador (`genexec`).
O bloco interpretado chega ao epílogo SEH do CRT, que faz `64 89 0d 00 00 00 00`
(`mov fs:[0],ecx`). O `genexec` não conhecia o prefixo `0x64` e dava `BAIL` — que **restaura
`esp`**, desfazendo os pops de `ebx/esi/edi` do epílogo. O chamador recebia `edi=0` (o `this`)
e `esi=0xF00000ED` (valor de um slot da IAT).
Cascata (uma causa só): init escreve todos os membros por `this` NULL → `[0x10]` recebe o objeto
de 0x48 bytes (daí `[0x10]=0x100e2a50`), `[this+0xa0]` fica 0 → o virtual de `sub_00407cf4` vai
para NULL → o init "falha" → cleanup chama o dtor com `this=0` → `call [eax+0x40]` → /GS.
**Fix (`genexec.c`)**: prefixos `0x64/0x65` no decode, aplicados só ao operando absoluto do
ModRM (`mod=00 rm=101`, SIB `base=101`) — a forma que o CRT usa (`fs:[0]`); mais `0xA1/0xA3`
e `lea` (que não soma a base do segmento). Medido: `GENTRACE=1` não reporta mais nenhum opcode
desconhecido e o /GS em `0x40b02b` desapareceu.

**(#38) `std::string::npos` é import de DADOS.** Segundo laço, de novo em `sub_008592ae`:
`mov ecx,[0x12b95c8]; cmp eax,[ecx]`. `IATWHO=12b95c8` → `MSVCP90.dll!?npos@?$basic_string@DU…@2IB`.
O binder preenchia todo import com `IMP_MAGIC+i`; para uma **variável** exportada o guest lê
`[[iat]]` e recebia memória não commitida (0) → `find` devolvia `0xFFFFFFFF` e a comparação nunca
casava. **Fix (`win32.c`)**: `?npos@?$basic_string` ligado como dado (`0x0F030200 = 0xFFFFFFFF`,
slot = endereço).

**(#39) `nargs=0` em métodos MSVCP90 vaza a pilha (mesma classe do `_onexit` da F3b).** Com o
laço resolvido a camada de I/O apareceu, mas com path vazio: `[file] FindFirstFileW("") -> NONE`.
`sub_00859bb4` converte UTF-8→UTF-16 com `mov edi,[0x12b928c]` (MultiByteToWideChar) e chama
`edi` duas vezes; na segunda o alvo era `0x0000000F` — `edi` voltou **15** (o número de chars).
Dentro do caminho, `sub_006a238c` chama `?allocate@?$allocator@G@std@@` (import MSVCP90)
empurrando 1 argumento; `impargs.c` deixa `nargs=0` para imports de DLL, o HLE não popava nada e
o `pop edi/pop esi` do chamador lia o argumento vazado (`edi=0x0F`, `esi=lixo`). A conversão não
acontecia, a wstring ficava vazia e o engine pedia `FindFirstFileW("")`.
**Fix (`win32.c`, junto do bloco que já corrigia `?swap@`)**: `nargs=1` para
`?allocate@?$allocator@`, `2` para `?deallocate@?$allocator@` e `2` para `?_Tidy@?$basic_string`.
**Fix (`msvcp_str.c`)**: os três implementados (arena `str_*`; `deallocate`/`_Tidy` são no-op
porque o texto das strings vive na arena e nunca é liberado).

**Gate da F3 — parcialmente cumprido.**
`FILELIST=1 timeout 180 /tmp/bfh-f3v4` → exit 0, `grep -c '[file]'` = **3**,
**0 UNRESOLVED INDIRECT CALL** (antes: `target=0 return=0x0040b02b`). O boot **passa de
`0x40b02b`**. Mas as 3 linhas são `FindFirstFileW("") -> NONE` (path vazio) — ainda não há
`CreateFileW … OPEN`. **Muro novo**: /GS (`TerminateProcess 0xC0000409`) com pilha **válida**
(`esp=0x05fee5e4`) no caminho `sub_00804dc2 → sub_00c6113e → sub_008593bd → sub_0085a230 →
sub_00859d6a`, e o último UNIMPLEMENTED antes dele é o **ctor de cópia**
`??0?$basic_string@DU…QAE@ABV01@@Z` chamado de `0x00804f2f` com **ecx=0** — mais um `this` NULL
no caminho UTF-8 → wstring → string.

Diagnósticos novos (por env, custo zero sem a variável): `D410A`, `GPDBG`, `MALLOG`, `D40B`,
`IATWHO=hhhhhhhh`, `STRDBG2`.

## Fase C (rodada 1) — carregador HLE provado; o boot real ainda morre ANTES do renderer

Evidência completa: `/tmp/CPHASE_EVIDENCE.txt`. Builds desta rodada em `/tmp/c3/` (isolados).
Probe novo: `rdxprobe.c` (binário `/tmp/c3/bfh-probe`).

### 1. Item "LoadLibrary/GetProcAddress de RendDX9.dll" — PROVADO (não precisou de patch)
O caminho já existia em `module.c` + `win32.c` (`module_known_name` → `module_load` →
`module_proc`). O probe chama os MESMOS handlers que um `call [iat]` chama (`win32_call`
com o índice do import), sem harness e sem injetar global/vptr:

```
[probe] exe imports: LoadLibraryA=77 GetProcAddress=76 FreeLibrary=75 (of 621)
[module] renddx9.dll mapped at 0x70000000-0x704b8000 (sha256 ok, 124510 fixups, 332 imports bound)
[probe] LoadLibraryA("RendDX9.dll") -> 0x70000000
[probe] GetProcAddress(0x70000000, "initDll")   -> 0x7020b3e7
[probe] GetProcAddress(0x70000000, "deinitDll") -> 0x7020b7f1
[probe] LoadLibraryA again -> 0x70000000 (same base: yes)   / FreeLibrary só descarrega na última ref
[probe] PASS
```

### 2. Os 18 serviços que o `initDll` pede (medido no código do DLL, init em execução)
`initDll` faz 18 × `{ push "Nome"; ctor std::string; ecx=locator; push &str; call [eax+0x48] }`:

```
  #  call site   serviço                global do módulo
  1  0x7020b438  SettingsRepostitory    0x70467944
  2  0x7020b463  MainConsoleObjects     0x7046794c
  3  0x7020b48e  MainConsole            0x70467980
  4  0x7020b4b9  FileManager            0x70467978
  5  0x7020b4e4  FileChangeManager      0x7046797c
  6  0x7020b50f  BfGlobal_callback      0x70467950
  7  0x7020b53a  BfGlobal_callbackData  0x70467954
  8  0x7020b565  DebugOn                0x70467958
  9  0x7020b590  DebugModules           0x7046795c
 10  0x7020b5bb  Profiler               0x70467968
 11  0x7020b5e6  System                 0x70467974
 12  0x7020b611  LoadStat               0x7046796c
 13  0x7020b63c  EventManager           0x70467960
 14  0x7020b667  FrameEventManager      0x70467964
 15  0x7020b692  ObjectManager          0x7046798c
 16  0x7020b6bd  ObjectTemplateManager  0x70467990
 17  0x7020b6e8  PlayerManager          0x70467994
 18  0x7020b713  Game                   0x704679a0
```

**ABI (bug de HLE em `com.c`, IF_SVC):** a assinatura é `GetService(const std::string&)`,
slot **0x48**; o nome chega como `&std::string` (objeto MSVCP90), não como `char*`. O handler lê
`A(c,1)` como `char*` → nome lixo. Medido (`SVCDBG=1`, `/tmp/c3/h1.log`):
`[svcdbg] #0 from 0x7020b43b a0=0x05feefd8 ... str@0x05feefd8 size=0 res=19 _Bx=0 -> ""`.
Ou seja: (a) argumento está na posição 0; (b) o `std::string` que o **próprio DLL** constrói chega
com `size=0`/`_Bx` inválido → precisa ser depurado no caminho de string (é o mesmo terreno do F3d).

### 3. Cadeia do `last COM=s14 m14` (harness, sem F2_STOP_DEV)
`IRdxServiceStub::s15` → `UNRESOLVED target=0 ret=0x7004a2a2` (é `MSVCR90!__CxxFrameHandler3`,
UNIMPLEMENTED, exceção C++ dentro do init) → `s20` → `UNRESOLVED target=0 ret=0x7005a260`
(`eax=ecx=0x380003e8`, objeto do harness com vptr 0) → `s14` ×2 → SIGSEGV `eip=0x70072e88`
acessando `g_mem+4G`. Com `F2CTOR=1` o ctor real também cai no mesmo ponto.

### 4. Onde o boot real morre (diagnóstico novo em `win32.c`)
O ramo `TerminateProcess(0xC0000409)` agora imprime `ExceptionAddress`/`saved_ret`/`saved_ebp`
(0x11fc4f4 / 0x11fc5f8 / 0x11fc5f4 do contexto do `__report_gsfailure`) + dump do frame. Antes só
havia o dump da pilha **dentro** do reporter (inútil: aquele frame é do próprio reporter).
Resultado (`/tmp/bfh-c1`, caminho mais fundo): falha em `sub_00804dc2+0x1b6` (0x804f78), a rotina de
settings/localização; o último `LoadLibrary` visto antes disso é `SoundEngine.dll`.

**Causa-raiz do /GS (medida com gdb no `/tmp/bfh-c1`)**: a primeira chamada de
`sub_008adf18` (`__security_check_cookie`) com valor errado acontece no epílogo de
`sub_00804dc2` com `guest ebp=0x05fee970`, `esp=0x05fee918`; `guest ecx=0x04e9b768` contra
cookie `0xad039bc0` ⇒ o slot `[ebp+0x70]` foi sobrescrito (o valor guardado equivale a
`0x04e9b768 ^ 0x05fee970 = 0x01175e18`, um dword com cara de ponteiro para a imagem). Cadeia:
`sub_00804dc2 ← sub_00803e88 ← sub_00482c82 ← sub_00407cf3 ← sub_00410ad7` (init do engine).
Ou seja: **é escrita real de 4 bytes no slot do cookie**, 4 bytes depois da `std::string` em
`[ebp+0x54]` — o suspeito natural é uma escrita de string de 28+ bytes nesse endereço.

**Armadilha de gdb (custou uma medição errada)**: `$ecx` no breakpoint é o registrador **host**,
não o guest. O estado do guest vive no `CPU` (`$rdi`): `ecx = *(uint*)((char*)$rdi+4)`,
`esp = +16`, `ebp = +20`. A condição correta é
`break sub_008adf18 if (*(unsigned int*)((char*)$rdi+4)) != (*(unsigned int*)((char*)g_mem+0x1135bd0))`.

### 5. Colisão de workspace (importante para quem continuar)
`t_7da81854` (F3d) roda no MESMO diretório e recompila `/tmp/bfhrt4/*.o` e edita
`win32.c`/`msvcp_str.c`/`fileio.c` (mtime 04:17/04:30/04:32). Dois links com "os mesmos" objetos dão
caminhos de boot diferentes por causa disso. Builds desta rodada foram isolados em `/tmp/c3/`.

### F3d (rodada 5) — o path vazio era o LAYOUT de `std::string`: o engine abre um arquivo de verdade

Evidência: `/tmp/F3D_EVIDENCE.txt` (medidas) e `/tmp/F3D_GATE.log` (gate). Binário: `/tmp/bfh-f3d`
(build reprodutível: `./build_f3d.sh`, shards em cache, ~5 s). Diagnósticos novos: `WSTRDBG`,
`MWLOG`, `STRALL`, `STRAUDIT`, `OPLOG`, `MSARGS`/`NO_MSARGS`, `MSVDBG`, `MSRING`, `STACKGUARD`.

**Gate.** `FILELIST=1 timeout 120 /tmp/bfh-f3d …/bfheroes.exe` → exit 0, `grep -c '[file]'` = 9,
`grep -c OPEN` = **1**, `grep -c UNRESOLVED` = 0:

```
[file] FindFirstFileW("mods\bfheroes\mods\bfheroes\settings\ranksettings.con") -> NONE
[file] Find -> "RankSettings.con" attr=0x80
[file] FindFirstFileW("mods\bfheroes\settings\ranksettings.con") -> found
[file] CreateDirectoryA("mods") -> 1
…
[file] CreateFileW("mods\bfheroes\mods\bfheroes\settings\ranksettings.con")
       -> "/root/bfh-work/poc/game/mods/bfheroes/mods/bfheroes/settings/ranksettings.con"  OPEN
```

**(#40) O layout de `basic_string` neste exe tem 4 bytes a mais na frente — era O muro.**
Medido no código inline do guest, não deduzido: em `0x859bb4` (UTF-8 → wstring) o acesso a um
`std::string<char>` é `cmp [esi+0x18],0x10 / mov ecx,[esi+0x14] / lea eax,[esi+4] / jb / mov eax,[eax]`;
em `0x836a40` (logo antes do `FindFirstFileW`), sobre o `std::wstring` em `[ebp-0x2c]`,
`cmp [ebp-0x14],8 / mov eax,[ebp-0x28] / jae / lea eax,[ebp-0x28]`. Nos dois: `_Bx` em **+4**,
`_Mysize` em **+20**, `_Myres` em **+24** — objeto de **28 bytes**, porque a classe deriva de
`_Container_base` com `_HAS_ITERATOR_DEBUGGING` e carrega o `_Myproxy` na frente. O HLE usava
0/16/20; com isso o guest lia `_Myres` como tamanho, os 4 bytes **depois** do objeto como
capacidade e os bytes 4..8 do buffer inline como **ponteiro**: `MB2WC(cp=65001 src=00000000
sl=15 …)`, a wstring saía vazia e o engine pedia `FindFirstFileW("")`. Fix: `SIZE`/`RES`/`BUF`.
(Confirma, pelo outro lado, a nota da rodada do harness: a `std::string` em `[ebp+0x54]` de
`sub_00804dc2` termina exatamente no slot do cookie em `[ebp+0x70]` — são 28 bytes, não 24.)

**(#41) `?_Tidy@?$basic_string` era no-op.** `assign(first,last)` começa com `_Tidy(0,0)` e a
versão MSVC9 termina **sempre** com `_Myres = _BUF_SIZE-1; _Mysize = _Newsize;`, ou seja, depois
dela o objeto é uma string inline vazia válida. Sendo no-op, o temporário onde a conversão é
montada continuava com lixo (`sz=100591788`), `?reserve` acreditava que havia espaço e nenhum
caractere era escrito.

**(#42) Marcador inline/heap ambíguo.** `_Myres == 15` (char) e `== 7` (wchar) significam
"texto em `_Bx`". Um bloco de 16 bytes dá `bytes/el-1` exatamente nesses valores, então um
ponteiro de arena era lido como texto inline — sintoma literal: o engine pediu o arquivo
`0x6e08_0x90f5`. Fix: `str_heap_bytes()` cresce o bloco até o marcador ser inequívoco e
`str_append` mantém inline enquanto couber (MSVC só cresce quando não cabe).

**(#43) `?append@`/`?assign@`/`?find@` só conheciam a mangling `PBD` (char).** `wstring::append(L".ini")`
é `PBG` e não fazia nada; `?find_last_of@`/`?find_first_of@` nem existiam (a #39 já tinha
custado o mesmo). Fix: elemento pelo nome + contagem dos `I` que seguem o token + as duas
famílias implementadas.

**(#44) `?begin@`/`?end@` devolvem `_String_const_iterator` (dois ponteiros) por sret.** Sem HLE
o buffer do sret ficava com o que havia na pilha e a wstring montada de `(begin,end)` saía com
três caracteres de ponteiro. Call site `0x68696d..0x686977`: `push [eax+4]; push [eax];
push [esi+4]; push [esi]` = (begin, end) em 4 dwords. Implementados, `nargs=1`.

**(#45) `operator+` de `std::string` tinha 2 das 5 sobrecargas.** A `(string,string)` caía no ramo
`(string, const char*)`, então `strlen` rodava sobre o **objeto** (`_Myproxy = 0x0010a26c` → 3
caracteres) e o caminho saía como `l\xa2\x85`. O segundo parâmetro da `(string,string)` vem
mangled como back-reference: `ABV10@0@Z`. Fix: as cinco sobrecargas explícitas.

**(#46) `nargs` de imports C++ era 0 na maioria** — a classe de bug que já tinha custado
`?swap@`, `?allocate@`, `?_Tidy@`, `?begin@/?end@`. Fix **sistemático**:
`tools/gen_import_args.py` lê o epílogo de cada export da `msvcp90.dll`/`msvcr90.dll` real
(`ret N` → N/4; `ret` → 0 = __cdecl, onde o call site popula), com a convenção tirada do nome
mangled e a extensão da função vinda da tabela de exports; gera `msvcp_args.h` (3863 entradas),
aplicado em `win32_init` para MSVCP90. Conferido contra os valores já medidos à mão
(`?swap@`=1, `?_Tidy`=2, `?substr`=3, `?find`=2, `?allocate`=1, `?deallocate`=2,
`?begin@`/`?end@`=1, copy ctor de wstring=1).

**Ainda aberto (dois pontos, nenhum deles o gate).**
(a) *Prefixo duplicado.* O engine monta o caminho de escrita como `home + path` e o `home` do
PathResolver vale `"mods/bfheroes/"` (objeto `0x100e5e08`, criado em `0x00470b59`) enquanto o
`path` já é root-relativo. `OPLOG=1` mostra os dois lados:
`??$?H a=(0,"") b=100e5e08(14,"mods/bfheroes/") from 0080407f` e
`??$?H a=05fee878(14,"mods/bfheroes/") b=05fee8ec(39,"mods/bfheroes/settings/ranksettings.con") from 0080408e`.
A **leitura** já funciona (o engine sonda o caminho root-relativo e acha
`mods/bfheroes/Settings/RankSettings.con`, casado case-insensitive). Falta achar quem
inicializa esse `home` — o valor não vem de nenhuma HLE (`SHGetFolderPathW` e `GetModuleFileName*`
não são chamados neste caminho).
(b) `/GS (0xC0000409)` com a pilha já destruída: `ExceptionAddress=0x008ae01d
saved_ebp=0x00000000 cookie_ecx=0x80000000 global_cookie=0xad039bc0`, `esp=0xfffffcdc`.
`STACKGUARD=1` mostra que a pilha já está fora da faixa quando o **reporter** começa a rodar
(`esp=0xfffffce4 … ebp=0x0000000c` servindo `IsDebuggerPresent`), logo a corrupção acontece em
código guest entre dois imports, no frame que chamou o `CreateFileW` (0x8370b4). Próximo passo:
guard no limite de entrada das funções liftadas (não só nos imports) para nomear a função.

## Fase C (rodada 2) — o boot real passa settings/localização; dois muros estruturais mortos

Build: `OUT=/tmp/bfh-c ./build_f3d.sh` (mesmos shards em cache, ~5 s). Log do gate: `/tmp/C2_GATE.log`.
Nenhum SIGSEGV e nenhum `/GS` nesta rodada: o boot **atravessa** settings, arquivos e localização.

### Fluxo real medido (quem faz o quê)

```
sub_008ae4ff  entry (CRT)
  └ _initterm → ctors globais: InGameEventSettings.con, InGameEventPriorities.con,
                ServerArchives.con, ClientArchives.con, Localization/strings.csv
  └ 0x8ae31b  call 0x4010a5 (thunk) → WinMain (0x402744)
        WinMain[esp+0xc] = lpCmdLine
        └ 0x40276d → 0x401041 (thunk) → 0x402626 = CHECK de lançamento
              strstr(lpCmdLine, "+sessionId")  [IAT 0x12b9920]
              passa: SystemParametersInfoA ; falha: MessageBoxA + ShellExecuteA + exit(666)
```
`lpCmdLine` é calculado em `0x8ae2d9`: `mov eax,[_acmdln(@0x12b97a0)]; mov esi,[eax]` + laço
DBCS de pular o nome do exe (`_ismbblead` = IAT 0x12b97a4). **Medido no gdb** (`bfh_cpu_ptr()`):

```
[WinMain#1] esp=0x05feef6c  [esp+0x0c] = 0x0f01000d  "+sessionId=0 +gameMode=1"   <- CORRETO
[WinMain#2] esp=0x05feef68  [esp+0x0c] = 0x0f01001a  "+gameMode=1"                <- 2a chamada
```
Ou seja: **o check passa na 1ª chamada** (por isso não há linha de diagnóstico para ela) e o
MessageBox em laço é da **2ª**. A 2ª existe porque `exit()` do MSVCR90 é stub que **retorna**:
depois de `call exit` em `0x8ae32f` o CRT cai em `0x8ae335` (meio do laço de pular o nome), faz
`jmp 0x8ae2e0`, re-extrai os argumentos de uma pilha 4 bytes mais baixa e **chama WinMain de novo**.
Próximo passo nomeado: (a) fazer `exit`/`_exit`/`ExitProcess` **terminarem** em vez de retornar;
(b) entender por que o WinMain devolve depois da localização (é ele que retorna, não o check).

### Causa-raiz #47 — o HLE de `?begin@`/`?end@` escrevia 12 bytes num iterator de 8 (ERA o `/GS`)
`msvcp_str.c` gravava um terceiro dword em `sret+8` "por garantia". `_String_const_iterator` é
`{_Myptr,_Mycont}` = **8 bytes**, e o call site `0x686951` entrega o buffer do sret como `[ebp-8]`:
o dword extra caía exatamente no **slot do ebp salvo** do chamador. O `leave` de `sub_00686942`
restaurava `ebp=0`, a epílogo compartilhada `/GS`+SEH (`0x8ae013`) fazia `mov esp,ebp` → `esp=0`,
e o processo morria em `TerminateProcess(0xC0000409)` com `esp=0xfffffcdc`, ~800 linhas antes do
renderer. Medido com watchpoint no campo `ebp` do `CPU` (`gdb`, `bfh_cpu_ptr()`): escrita de 0 em
`c->ebp` na linha `c->esp=c->ebp; POP32(c->ebp)` de `sub_00686942`, com o slot `[0x05fee66c]=0`.

### Causa-raiz #48 — `basic_istringstream` não existia no HLE (o boot parava de verdade)
O engine monta `std::istringstream` em `0x80da32` e lê o `.con` com
`basic_istream<char>::getline(char*,int)` (`0x80de37`). O HLE testava o literal
`"basic_stringstream"`, que **não casa** com `basic_istringstream` (`i` + `stringstream`), então o
ctor ficava UNIMPLEMENTED. Fix: família por `"stringstream"`, seed do texto a partir de
`(const string&,int)`, `?getline@` com cursor por stream.

### Causa-raiz #49 — o bit de `eof` que o guest lê tem que ser espelhado no endereço dele
O laço do parser em `0x80de28` testa o estado assim: `mov ecx,[this]; mov ecx,[ecx+4];
test byte [ecx+this+8],1`. O objeto do stream é opaco para o HLE, então em vez de emular a vbtable
do MSVC o `ss_state_bit()` grava o bit em **exatamente** `[[this]+4] + this + 8` (por stream).
Sem isso: página zerada → `eof` nunca verdadeiro → laço infinito (medido: `eip=0x0080de3d`, 99% CPU,
`clock_nanosleep(50us)` em série). `?eof@`/`?fail@`/`?bad@`/`?good@` passaram a devolver o flag —
antes caíam na lista de no-ops e devolviam `this` (não-zero), que é um `while(!eof())` infinito.

### Causa-raiz #50 — a linha de comando morava na arena do heap do guest
`g_cmdline` era `gheap_alloc(1,64,1)` = **0x10000000**, a base da arena que o heap do próprio guest
reusa; os bytes eram zerados poucas chamadas depois. Medido: `strstr("+sessionId")` recebeu
primeiro `"+gameMode=1"` e depois `""` com `_acmdln@0x0F020020` ainda apontando para lá.
Fix: `g_cmdline` em scratch fixo **0x0F010000** (fora de todo alocador).

### Diagnóstico novo e permanente
- `CPU *bfh_cpu_ptr(void)` em `main.c`: permite `gdb -p <pid>` → ler `eip/esp/ebp` e chamar
  `guest_backtrace()` num processo vivo. **É o único jeito de nomear um spin do guest** — o
  backtrace do host num laço que só chama Win32 não diz nada.
- `win32_g_cmdline()` + o log do `strstr` agora mostram `_acmdln@0x0F020020` e o buffer inteiro.
- Armadilha: `bfh-c` é PIE grande (362 MB); `pgrep -f "bfh-c ..."` casa o `timeout` **pai** e o
  gdb passa a olhar o processo errado (foi o que produziu um `bt` em `wait4`). Use `pgrep -x bfh-c`.
- Armadilha: `build_f3d.sh` precisava de `-I/root/bfh-work/nfsu2-web-src/gen/all2` para `main.c`
  (`decls.h`); corrigido.

## Fase C (rodada 3) — o re-loop do WinMain morreu; o muro agora é o init de console/módulos

Binário do gate: `/tmp/bfh-d3d` (`OUT=/tmp/bfh-d3d ./build_f3d.sh`). Log: `/tmp/C3_GATE.log`,
evidência: `/tmp/CPHASE3_EVIDENCE.txt`.

**Gate: NÃO fechado**, mas o sintoma mudou de "crash/loop" para "o próprio app desiste com 42":

```
$ cd /root/bfh-work/poc/game && timeout 120 /tmp/bfh-d3d /root/bfh-work/poc/game/bfheroes.exe
...
  [vsprintf_s] "RANK_29"
*** guest exit(42) - exiting (ret=0x008ae335)
*** guest terminated the process: exit code 0x0000002a (1146797 import calls)
exit=0    (0 SIGSEGV, 0 [fatal], 0 "GUEST MESSAGEBOX", 844 linhas)
```

### Causa-raiz #51 — `exit()` do MSVCR90 era stub que **retornava** (o re-loop do WinMain)
`exit` não tinha handler em `win32.c`: caía em `[STUB] -> 0` e voltava para o CRT. O CRT (0x8ae330)
faz `call exit` e o código **seguinte** é o laço de pular o nome do exe (0x8ae335…0x8ae2e0), que
re-entrava em `WinMain` com a pilha 4 bytes mais baixa (`lpCmdLine` perdia o primeiro argumento) →
`strstr("+sessionId")` falhava → MessageBox + `exit(666)` em laço (1.035.625 MessageBox em 20 s).
Fix: `exit`/`_exit`/`_Exit` (com código) e `_cexit`/`_c_exit` fazem `longjmp(g_exit_jmp,1)` com
`g_exit_armed` (o mesmo caminho de `TerminateProcess`) e `_exit(code)` sem arm. Resultado medido:
1 chamada de WinMain, exit code 42, sem loop.

### Fluxo real medido (mapa completo, com os endereços do guest)

```
sub_008ae4ff entry (CRT)
 └ _initterm: ctors globais (.con de settings, archives, Localization/strings.csv)
 └ 0x8ae320  WinMain(hInst=0x400000, 0, lpCmdLine, nCmdShow)
      └ 0x4010a5 (thunk) → 0x402744   "main"  (aloca o app object: bf_malloc(0x30) → [0x11df2c0])
           └ 0x401041 (thunk) → 0x402626  CHECK de lançamento + SystemParametersInfo + strstr
                └ 0x401091 (thunk) → 0x402359  WinMain do jogo
                     ├ [ [0x11df2c0] ]->vtbl+0x2c()                 (app vtable, pré-init)
                     ├ std::string(lpCmdLine) @0x12b9514
                     └ 0x4010b9 (thunk) → 0x401c9d  fábrica do app
                          ├ bf_malloc(0x130) + 0x40ad60  (ctor: vtables 0xd2b0fc/0xd2b0f4)
                          └ 0x410ad7  App::init(const std::string&)
                               └ 0x40c058(console/módulos, cmdline)  ← AQUI retorna 0
                     (se 0x401c9d devolve 0) → WinMain devolve 42 → 0x402626 → 0x402744
                                              → 0x4010a5 → 0x8ae330 `exit(42)`
```

`0x402359` devolve **42 exatamente em `L_004023ac`** (`eax=0x2a`), que é o caminho
`if (!0x401c9d(...))`. Logo: **`0x410ad7` (App::init) devolveu false**, e dentro dele o único
caminho que devolve false é `if (!0x40c058(this, cmdline))` (L_00410b3a). Os 940 k imports da
execução acontecem *dentro* de 0x40c058 (não antes).

### Causa-raiz #52 — o prefixo `mods/bfheroes/` duplicado impedia o engine de LER os .con
O engine compõe `home + path` com `home = "mods/bfheroes/"` e `path` já root-relativo, então pedia
`mods/bfheroes/mods/bfheroes/settings/InGameEventSettings.con`. Em Linux isso não existe
(case-sensitive **e** caminho dobrado) → `CANNOT OPEN` nos dois .con de InGameEvent e o settings
repository ficava incompleto. Medido antes/depois de criar
`mods/bfheroes/mods -> <root>/mods` (symlink; workaround, não fix):

```
antes:  [file]=2   CANNOT OPEN=2   (InGameEventSettings.con, InGameEventPriorities.con)
depois: [file]=13  CANNOT OPEN=0   + RankSettings/InGameEvent*/ServerArchives/ClientArchives/
                                     Localization/strings.csv todos OPEN
```
O fix de verdade é um dos dois: (a) não duplicar o prefixo na composição de path do engine, ou
(b) resolução de path case-insensitive em `fileio.c` (Windows é case-insensitive; hoje o HLE casa
nome por nome em alguns caminhos, mas não nesse).

### A parede atual: `sub_0040c058` = init de CONSOLE + overlay de "game server settings"
Decodificado do código liftado (`/tmp/sub_0040c058.c`, 1842 insns, **um único `ret`**, devolve `bl`):

- registra comandos de console (`sub_0048ca38(list, id, &name, &desc)` com ids 0x34/0x35/0…),
  strings em `.rdata` 0xd26e8c "Displays this help", 0xd26ea0 "help", 0xd26ea8 "Same as +help";
- mexe em `AIDLL.dll` (0xd26e08) e no par **GSOverlayPath / GSModDirectory** ("mods/bfheroes"),
  com os caminhos `/Settings/serversettings.con`, `/Settings/reservedSlots.con`,
  `/Settings/maplist.con` e a mensagem "dep: using '<x>' for server settings";
- cada decisão é: `r = [0x11df15c]->vtbl[+0x40](&nome, &valor)` (settings service), e
  `bl = (r->_Mysize == 0)`. Objeto medido em runtime (gdb): `[0x11df15c] = 0x1003f050`,
  vtable `0x00e76394`, **slot +0x40 = 0x8570cc** (devolve `std::string` por sret; `_Mysize` em
  +0x14 — o layout MSVC9 do F3d). `[0x11df164]` (o "loader" que `0x473343` desreferencia) = **0**
  nesse ponto.

Último call site executado antes do `ret` (medido com `NOFUNC=0x8570cc CALLTRACE=…`):
`0x0040ee40 -> 0x008570cc` (o bloco `L_0040edfd`). Depois dele só os 4 dtors de `L_0040ef44`.
Ou seja: **não é um import faltando** — o console/app init decide "falhou" no ramo de
settings e devolve 0.

### Diagnóstico novo e permanente desta rodada
- `W32TRACE=<n>` ou `W32TRACE=<skip>:<n>`: primeiras n chamadas de import **com o call site**
  (`ret=0x…`). Sem isso não se vê nada: 1,14 M chamadas, e as do WinMain estão na posição ~31 000.
- `W32IP=<lo>:<hi>`: só as chamadas feitas a partir de um intervalo de endereços (foi como o
  WinMain foi isolado: 10 linhas, `strstr` + 5×`SystemParametersInfoA` + 3 `strstr`).
- `CALLTRACE=<n>` + `CALLTRACE_FROM/TO=<hex>`: chamadas **indiretas** (site → alvo). O lift
  transforma chamada direta em chamada C, então só o que passa por `dispatch_indirect` aparece;
  para forçar uma função pelo interpretador use `NOFUNC=<addr>` (é assim que `0x8570cc` foi visto).
- `BFH_CMDLINE="bfheroes.exe …"`: linha de comando alternativa (testado: `+gameMode` não muda nada,
  exit 42 nas três variantes).
- A linha de saída agora traz o total de imports: `*** guest terminated … (N import calls)`.
- `LoadLibraryA` de DLL **sem módulo liftado** agora devolve **0** (`ERROR_MOD_NOT_FOUND`) em vez do
  placeholder `0x20000000`, porque o teste "isLoaded" do engine é `handle != 0`: com o placeholder
  ele acreditava ter carregado SoundEngine.dll e seguia com `GetProcAddress → 0`. `NFSU2_FAKE_DLL=1`
  restaura o comportamento antigo. (Medido: o boot não muda de resultado com nenhum dos dois —
  SoundEngine não é o muro.)

### O que falta (nomeado, para o próximo run)
1. Fazer `0x410ad7` (App::init) **passar** por `0x40c058`. O caminho é guest-side (o settings
   service responde pelo mapa do próprio exe), então o instrumento certo é logar as duplas
   (nome, valor) que `0x8570cc` devolve — hoje não há HLE envolvido, é preciso um hook em
   `0x8570cc` (ex.: `NOFUNC=0x8570cc` + log em `dispatch_indirect`, ou patch temporário do shard).
2. Só depois disso o caminho chega em `0x473343` (loader do renderer, `DllLoad::load` em
   `0x864d32`: `LoadLibraryA("RendDX9.dll")` → `GetProcAddress("initDll")` → `initDll(locator)`),
   que é o que o card pede. **Nada disso foi alcançado ainda**: o único `LoadLibraryA` de todo o
   boot é o de SoundEngine.dll (1 chamada, medida).
3. `0x473343` desreferencia `[0x11df164]`; esse global estava **0** no momento do console init —
   conferir quem o preenche antes de habilitar o loader.

## IF_SVC instrumentado (BFH_SVCLOG) — serviço/slot culpado nomeados, e um bug de ABI

Diagnóstico env-gated em `com.c` (`BFH_SVCLOG=1`, zero-cost quando desligado): loga cada
`GetService` do locator (nome lido do `std::string` que o próprio DLL constrói, `_Mysize`/
`_Myres`, call-site `ret=`), registra o objeto devolvido e depois **atribui cada chamada a
stub ao serviço** (`[svclog] STUB EventManager::s14 self=0x30000480 ret=0x70024d03 a1=0xb ...`).
Registro único: o stub devolve 0 e o renderer segue.

- **Lista dos 18+1 serviços do `initDll`** (call sites 0x7020b43b…0x7020b716, stride 0x2b) e o
  último antes do fim do init: `VideoSettings` (0x70024920). Tabela completa em
  `/tmp/SVC_EVIDENCE.txt`.
- **O `last COM=s14 m14` do card é `EventManager::<slot 14>`**: `mov ecx,[0x70467960]; mov
  eax,[ecx]; push &str; push idx; push 0xb; call [eax+0x38]` (VA 0x10024ced..0x10024d00) — event
  id 11, índices 1/2/3/5, `this` em ECX (não na pilha). Também `SettingsRepostitory::s20/s4`,
  `FileManager::s14`, `VideoSettings::s15`.
- **Causa-raiz do "nome vazio/lixo":** `M_SVC` declarava `{"GetService",3}` mas a chamada empurra
  **1** argumento (`push &temp`); `com_call` desempilhava 12 em vez de 4 → +8 B de drift por
  chamada subindo no frame do chamador e sobrescrevendo o `std::string` temporário (blob do arg0
  antes/depois em `/tmp/SVC_EVIDENCE.txt`: o dword que clobbera é o `ret`/o arg empurrado, e
  sobe +4 por iteração). Corrigido para `{"GetService",1}`; 19/19 nomes resolvem e o gate F2
  continua fechado (device + 5 presents, exit 0).
- **O SIGSEGV de 0x70072e88 não reproduz mais** na árvore atual; `/tmp/bfh-d3d` (boot do EXE) não
  chega ao renderer (LoadLibraryA("RendDX9.dll") = 0 → nada de GetService), então só o harness
  F2 exercita o locator. Armadilha de build: sem `bfh_metal_stubs.o` o harness morre em
  `res_pick` (símbolo 0 por `--unresolved-symbols=ignore-all`), o que não é comportamento do HLE.


## Fase F3e — o loader do renderer agora é o do JOGO (LoadLibrary/GetProcAddress de RendDX9.dll)

Evidência: `/tmp/F3E_GATE_EVIDENCE.txt`. Binários: boot `/tmp/bfh-f3e` (`OUT=/tmp/bfh-f3e
./build_f3d.sh`), teste do loader `/tmp/bfh-rdxload` (`OUT=/tmp/bfh-rdxload ./build_probe.sh`).
Logs: `/tmp/F3E_PROBE.log` (cenário com o renderer), `/tmp/F3E_PROBE_NODLL.log` (sem),
`/tmp/F3E_BOOT.log` (boot normal), `/tmp/F3E_SVCLOG.log` (nomes dos serviços).

**O que o exe faz (medido no código liftado, `sub_00864d32` = `DllLoad::load`, chamado de
0x473343 no fluxo real):** `ecx` = nome → `strcpy_s` para um buffer local → monta
`".\\" + nome` num `std::string` → **`LoadLibraryA` (0x864dc8)** → se handle,
**`GetProcAddress(h,"initDll")` (0x864e0c)** → `initDll(*(void**)0x11df160)` (locator do exe) →
`memory_update_modules(nome)` → devolve o handle; `initDll` devolvendo 0 = `FreeLibrary` + 0.

### O HLE agora responde do registry, sem I/O (win32.c + module.c)
- `module_preload("renddx9.dll")` no boot (`main.c`): mapeia a imagem + índice de dispatch UMA
  vez e deixa o módulo no registry com `refs=0`. `DllMain` NÃO roda (o entry do DLL é o
  `_DllMainCRTStartup` do MSVC9 em 0x2169dc; a init real é o `initDll` exportado, que o exe
  chama sozinho).
- `LoadLibraryA/W` **e `LoadLibraryExA/W`** (novos): nome → `module_known_name` → `module_load`
  devolve a base e sobe a referência. Com o módulo já mapeado o caminho não toca o disco
  (`m->noio` proíbe: um `map_image` só no preload). Nomes: case-insensitive, com/sem prefixo de
  pasta, com/sem `.dll` (`RENDDX9.DLL`, `renddx9`, `C:\bfh\RendDX9.dll` → 0x70000000). Qualquer
  outro nome → **0 + last_error 126** (`ERROR_MOD_NOT_FOUND`), sem placeholder.
- `GetProcAddress` no handle liftado → tabela de exports da imagem: `initDll` → **0x7020b3e7**,
  `deinitDll` → **0x7020b7f1**; nome desconhecido → 0 + **127**. Nunca cai no loader real.
- ABI: `LoadLibraryExA(name,hFile,flags)` é __stdcall de **3** args e a tabela gerada deixa 0;
  entrou no `fix[]` (`LoadLibraryExW` 3, `LoadLibraryW` 1). Sem isso a chamada de 0x869e29
  (sonda de psapi.dll) deixava 12 bytes de pilha a cada uso.

### Duas causas-raiz medidas nesta fase
1. **O build do boot não linkava os corpos do renderer.** `build_f3d.sh` ligava
   `rdx_fntab/rdx_impargs/rdx_modinfo` mas não `out/rdx` (`/tmp/rdxobj/*.o`, os `sub_700*`):
   o linker resolvia `g_rdx_fn_ptr[]` para **0** (`--unresolved-symbols=ignore-all`), então no
   dia em que o exe chamasse `initDll` o salto seria para o endereço 0 — medido:
   `nm /tmp/bfh-d3d | grep -c ' T sub_700'` = **0**; agora **14741**. Os dois scripts receberam
   `$RDXOBJ` (`RDXOBJ=/tmp/rdxobj`).
2. **/GS no frame do exe depois do initDll** (`ExceptionAddress=0x00864dfe`, cookie slot
   sobrescrito com endereços 0x70xxxxxx). Não era o initDll: era `com.o` velho ligado com
   `M_SVC{"GetService",3}`, que já tinha sido corrigido para 1 no fonte (ver seção F2 acima).
   Com o `com.o` certo o caminho fecha com **drift +0 bytes** e o /GS desaparece. Diagnóstico
   novo e permanente para esta classe: **`ESPW=1`** (`dispatch_indirect`) imprime
   `site/target/esp` de toda chamada indireta feita de dentro de um módulo liftado
   (0x70000000-0x70500000) — é assim que um callee que não desempilha o que o chamador espera
   aparece como `esp` subindo bloco a bloco.

### Medido (o código do exe chamando, não o harness)
```
[module] renddx9.dll preloaded at 0x70000000-0x704b8000: image + dispatch index in the registry
[probe] ---- exe code: DllLoad::load(0x00864d32) ecx="RendDX9.dll", locator=0x30000060 ----
[dll] LoadLibraryA(".\RendDX9.dll") -> 0x70000000 (already in the registry, no file I/O)  [ret=0x00864dce]
[dll] GetProcAddress(0x70000000, "initDll") -> 0x7020b3e7 (lifted export)  [ret=0x00864e12]
[probe] DllLoad::load returned 0x70000000, 0 file mappings, stack drift +0 bytes
```
`initDll` **executa** por esse caminho e pede os 18 serviços com os nomes certos
(`SettingsRepostitory`, `MainConsoleObjects`, `MainConsole`, `FileManager`, `FileChangeManager`,
`BfGlobal_callback`, `BfGlobal_callbackData`, `DebugOn`, `DebugModules`, `Profiler`, `System`,
`LoadStat`, `EventManager`, `FrameEventManager`, `ObjectManager`, `ObjectTemplateManager`,
`PlayerManager`, `Game`) — todos recebem o stub `IRdxServiceStub` do HLE. Sem o renderer na
pasta o caminho falha fechado: 0 + 126, **0 leituras de arquivo**, e o boot segue.

### Onde o boot normal está
Inalterado: **exit 42 em `0x40c058` (App::init)** com o mesmo número de imports (1145247, igual
ao `/tmp/bfh-d3d`), agora com o preload do renderer no boot. Ou seja: o loader está pronto e
provado, mas o boot só chega em `0x473343`/`0x864d32` quando o muro do `App::init` cair. Próximo
card (o que já estava nomeado): fazer `0x40c058` passar e, com o locator do EXE
(`[0x11df160]`), ver o `initDll` rodar no fluxo real.

## Fase C (rodada 4) — o muro não era o 0x40c058: era o ITERADOR de string; App::init agora passa dele

Evidência: `/tmp/CPHASE4_EVIDENCE.txt`. Binários `/tmp/bfh-g` (boot) e `/tmp/bfh-h`
(boot + GHOOK). Logs `/tmp/G21..G26.log` (G25 = a virada).

### A medição que derrubou a rota anterior
`0x40c058` **devolve 1**, não 0. Ferramenta nova: **GHOOK** (`/tmp/gt/ghook.c`,
`/tmp/gt/build.sh`) — `objcopy --redefine-sym sub_XXXX=bfh_real_XXXX` no `.o` do
shard + wrapper com o nome original, para funções chamadas **diretamente** (o
GTRACE/`dispatch_patch` não as vê; foi por isso que a rodada 3 ficou no escuro).
O ponto de falha real é `0x410dc8 → 0x407cf3 → 0x408167 → 0x40715f` (idioma).

```
[gh]> 40c058 -> 1      [gh]> 471367 -> 1     [gh]> 4710d5 -> 1
[gh]> 40715f lang-mgr=1004d0a0 vtbl[+0x14]=008352ce
[gh]< 40715f -> 0      [gh]< 407cf3 -> 0     [gh]< 410ad7 -> 0
```
`LanguageManager::Load("localization/strings.csv","ENG_US")` (0x8352ce) devolvia 0.
O arquivo abre e é lido certo (`BFH_READDBG=strings.csv` → `want=524288
got=524288 first=ff fe 53 00 …`), e o `substr` wide da HLE está correto
(`BFH_WSTRLOG=1` → `pos=10 cnt=6 -> size=6` = "ENG_US").

### As três causas-raiz (corrigidas)
1. **`_stricmp`/`_strnicmp`/`_wcsicmp` não estavam ligados** (impargs.c:392 =
   `0x12b98b0 "_stricmp"`). O default do `win32_call` é `r = 0`, e **0 numa
   comparação significa "igual"**: o scan de coluna casava com o primeiro campo
   (STRINGID), via coluna 0 e desistia. Implementados (`strcasecmp`/`strncasecmp`
   + laço wide). Diagnóstico novo: **`BFH_CMPDBG=<substring>`**.
2. **`_String_const_iterator` com os campos invertidos** — a raiz. O consumidor
   do próprio exe (`sub_00686915 → sub_006866ff`, o `assign(witer,witer)` que
   estreita `wstring`→`std::string`) usa o **segundo** dword como ponteiro:
   `reserve(([ebp+0x14]-[ebp+0xc])/2)`, `MR8([ebp+0xc])`, `[ebp+0xc] += 2`.
   Com `{_Myptr,_Mycont}` os dois dwords eram `self` → begin==end → **toda
   conversão saía vazia** (`[cmp] (ci) "" vs "ENG_US"` 11×). Agora
   `{+0:_Mycont, +4:_Myptr}`: `[cmp] (ci) "ENG_US" vs "ENG_US" -> 0`,
   `40715f -> 1`, **`407cf3 -> 1`**. O lift do renderer não usa `?begin@/?end@`
   (grep em `gen/rdx` = 0), então o caminho F2 não muda.
3. **`lstrlenW`, `wsprintfW`, `FindWindowExA`** não existiam — e o `wsprintfW`
   escondia uma armadilha de ABI: o call site `0x4096e2` faz `add esp,0x20`
   (cdecl variádico), então a tabela (nargs=8) faria o `win32_call` limpar 32
   bytes **a mais**. Implementado com `nargs` forçado a 0 em `fix[]` e leitura
   dos argumentos no stack (`w32_wsprintf`: `%[flags][width][.prec][l|h]
   d/i/u/x/X/c/s`, `%%`). `FindWindow*` devolve 0 (a janela do MSN não existe:
   0 é a resposta verdadeira, não um stub).

### Onde o boot está agora (gate ainda NÃO fechado)
App::init atravessa `0x407cf3` e morre logo depois, num lugar novo:
```
[fatal] SIGSEGV addr=g_mem+0x100000000
[fatal] guest eip=0x00410e4a ebp=0x00000001   (ebp destruído!)
```
`ebp=1` na entrada do bloco `0x410e39` (string ctor de "GSFileChangeMonitor",
depois `settings->vtbl[+0x50]` em `0x410e61`) = saved-ebp do frame de App::init
sobrescrito, mesma classe da rodada 2. `g_mem+0x100000000` = `(size_t)n*el` com
`n=0x80000000`: um tamanho-lixo veio de buffer não inicializado. Imediatamente
antes apareceram **`MSVCR90!isspace`**, **`MSVCR90!isalpha`** (0x78428e,
0x7843bd) e **`SHELL32!SHGetFolderPathW`** (0x8367fe, que retorna sem escrever
o buffer UTF-16 de saída) — todos agora alcançados porque 0x407cf3 executa
muito mais longe.

### Próximo (nesta ordem)
1. família ctype do MSVCR90 (`isspace/isalpha/isdigit/isalnum/tolower/toupper`,
   __cdecl → nargs 0): devolver 0 quebra parser sem avisar;
2. `SHGetFolderPathW`: escrever uma string wide **válida** (mesmo vazia) + S_OK;
3. achar quem sobrescreve o saved-ebp antes de `0x410e4a` (watchpoint em
   `cpu.ebp` via `bfh_cpu_ptr()`, como na rodada 2) — o suspeito está no fim de
   `0x407cf3`/`0x40715f`;
4. só então o loader `0x473343`/`0x864d32` fica alcançável.

### A/B da ordem do iterador (knob `BFH_ITER`)
`BFH_ITER=ptr` restaura a ordem antiga: o boot morre antes, dentro do próprio
consumidor (`eip=0x0068695f`), sem nunca chegar em `0x407cf3`.  Com a ordem nova
o `App::init` avança até `0x410e4a`.  Ou seja: a inversão é estritamente melhor
e a corrupção de ebp **não** vem dela.

### Diagnósticos permanentes novos
`GHOOK=1` (wrapper de função direta via objcopy; `/tmp/gt/build.sh`),
`GTRACE=<0xaddr,…>` (gtrace.c: entrada/saída + args renderizados como
`std::string`/C string, com `ret=`), `BFH_CMPDBG=<substr>`, `BFH_WSTRLOG=1`,
`BFH_READDBG=<substr>`, `BFH_REPORT=1` (`win32_unimpl_report()`: **toda** import
chamada que caiu no stub, com contagem — a lista onde um 0 silencioso se
esconde). `win32_report()` completo NÃO é seguro no caminho de saída (SIGSEGV);
usar o subset.

## Fase C (rodada 5) — o SIGSEGV 0x410e4a morreu: era o INTERPRETADOR restaurando só o `esp`

Evidência crua: `/tmp/C5_BASE.log` (antes), `/tmp/C12_GATE.log` (primeiro run sem o
crash), `/tmp/C13_GATE.log` (com o diagnóstico novo de C++), `/tmp/C7..C11.log` (as
medições de ebp). Binários: `/tmp/bfh-c5`…`/tmp/bfh-c13` (`OUT=... ./build_f3d.sh`).

### O muro que fechou: `ebp=1` em 0x410e4a
Cinco medições, nesta ordem, até a causa:

1. **`[gh]< 407cf3 -> 1 ebp=00000001`** — o `App::init` chama `0x407cf3` com
   `ebp=05feede4` e recebe `ebp=1` de volta. A corrupção está **dentro** de
   `0x407cf3`, não no chamador.
2. **`BFHEBP=1`** (novo: imprime o `ebp` a cada chamada feita de dentro da faixa
   `0x407cf3-0x408910`, uma linha por mudança) mostrou `ebp=05feecb4` até o call
   site `0x408891` e `ebp=05feeb10` já em `0x4088c8`.
3. `0x5feeb10 + 0x60 = 0x5feeb70` e `[0x5feeb70] = 1` — exatamente o `add ebp,0x60;
   leave` do epílogo dessa função (que é aberta por `__EH_prolog`, 0x8adf27: `mov
   [eax],ebp; mov ebp,eax`). Logo o epílogo leu um slot errado **porque o `ebp` do
   corpo já tinha sido trocado**.
4. **`BFHWP=<addr>`** (novo: watchpoint amostrado num dword guest, checado em toda
   import e toda chamada indireta) provou que o slot do `ebp` salvo (`05feed14`)
   **nunca** recebeu 1 — não é escrita em memória, é o registrador.
5. **GHOOK nos dois callees diretos do trecho** (`0x4711a4`, `0x4752ed`): o
   wrapper de `0x4711a4` foi **entrado já com `ebp=05feeb10`**, e com `esp=05feeb14`
   — ou seja, a pilha tinha descido 0x64 e o frame base tinha sido adotado por
   **alguém entre `0x408891` e `0x4088b6`**: exatamente o call site que passa por um
   slot de vtable **interior a uma função** (`0x4c6a03 = sub_004c69fe + 5`).

**Causa raiz:** `run_generated()` (genexec.c) — o interpretador usado quando a
chamada indireta não tem corpo liftado. Ele executava o prólogo
(`push ebp; mov ebp,esp`, ou o `__EH_prolog`) e, ao dar `bail` num opcode/leitura
desconhecida, restaurava **só o `esp`**, como manda o comentário antigo ("restores
esp"). O `ebp` (e `ebx/esi/edi`, e as flags) ficava apontando para o frame
abandonado. O `bail` significa "esta chamada não aconteceu" — o
`dispatch_indirect` engole a chamada e o chamador continua. Restaurar só o `esp`
deixava o frame do chamador destruído: `App::init` seguiu com `ebp=1`, montou um
`std::string` em `0x4d` e a `std::string` do serviço de settings tentou reservar
`0x80000000` elementos → `SIGSEGV addr = g_mem + 0x100000000`.

**Fix:** `run_generated` salva os 8 registradores + as 7 flags na entrada e
restaura **tudo** no `bail` (junto do `esp`). Medido: o `SIGSEGV` em `0x410e4a`
desapareceu e o boot normal atravessa o `App::init` inteiro.

### As outras três causas-raiz medidas nesta rodada
1. **Família ctype do MSVCR90 (`isspace`/`isalpha`/`isdigit`/`isalnum`/…) não
   existia** → `win32_call` devolvia 0 (o default) e **0 em `isspace` é "não é
   espaço"**: parser que faz `while (isspace(*p)) p++` nunca pula separador, e
   `isalpha` para no primeiro byte. Implementada com a semântica real do MSVC
   (máscara `_pctype`: `_ISALPHA` 0x100, `_ISSPACE` 8, …) e não com 0/1, porque
   existe `_isctype(c, mask)` comparando máscara. `iswXXX`, `_isXXX_l` e
   `isleadbyte` incluídos; todos `__cdecl` (nargs 0, nada a desempilhar).
2. **`SHGetFolderPathW` devolvia S_OK sem escrever o buffer.** O engine chama em
   `0x8367f8` com o buffer na própria frame e monta a partir dele
   `"<perfil>\Battlefield Heroes\General.con"`: com o buffer intocado o caminho
   saía do lixo da pilha. Agora escreve `C:\NFSU2` em UTF-16 + terminador.
   Efeito medido: o caminho virou `\\?\C:\NFSU2\Battlefield Heroes\General.con`.
3. **Prefixo `\\?\` no `rel_of()` (fileio.c).** O engine prefixa o caminho com
   `\\?\` e o `?` virava componente de diretório (`<root>/?/C:/NFSU2/...`), então
   o arquivo nunca podia existir. Agora o prefixo é removido antes de normalizar;
   medido: `\\?\C:\NFSU2\mods\b\mod.desc` → `<root>/mods/b/mod.desc`.

### Onde o boot normal está agora (gate ainda NÃO fechado)
```
timeout 150 /tmp/bfh-c13 /root/bfh-work/poc/game/bfheroes.exe
→ 0 SIGSEGV, 0 [fatal], 0 MessageBox; atravessa App::init, settings, idioma,
  arquivos (mods/…, Localization/strings.csv), e para em:
[cxx] exception ctor(void) this=0xa8fd7ec0 msg=0x00000000
[cxx] _CxxThrowException(obj=0x05fee51c info=0x00fb4e50) from 0x00418e80
[cxx]   obj->vtbl=0x00d2606c [1]=00000000 [2]=00000000 [3]=004b16c3 [4]=6e309530
→ trace: 0x418e80 → sub_004b1698+0x2b → 0xbc815a → 0xba3df6 → sub_004198b6
```
Imediatamente antes, o heap guest **estoura** com um pedido de **1.650.552.696
bytes** (`[heap] arena exhausted … returning NULL`) — o tamanho foi lido dos
**bytes de uma string** (`0x62616e75` = "unab"), isto é, mais um caso de
`_Mysize` lido no offset errado em `std::string` (ver
`bad string object 0x05fee498 (size=1650552437 …)`, com `dst=0x0040435c`, um
endereço de CÓDIGO: chamador passou lixo). O `operator new` devolve NULL → o CRT
lança `bad_alloc`/`exception` → não temos unwinder → o runtime antes **retornava
do stub** e o engine girava para sempre.

**Diagnóstico novo e permanente:** `_CxxThrowException` agora imprime o objeto
lançado (vtbl + 4 dwords), a mensagem quando existe, e a `guest_backtrace`, e
`??0exception@std@@QAE@…` imprime `this`/mensagem. `BFH_THROWSTOP=1` também
**para** ali (`exit 73`) — desligado por padrão, porque voltar do stub é o
comportamento que os gates anteriores mediram e o diagnóstico não pode mudar o
default (regra do projeto: instrumento não altera semântica).

Saída real do gate final (sem nenhuma flag `F2*`):
```
timeout 100 /tmp/bfh-c14 /root/bfh-work/poc/game/bfheroes.exe
→ exit 124 (timeout), 952 linhas, 0 SIGSEGV, 0 [fatal], 0 MessageBox
→ 4x  [cxx] _CxxThrowException(...) from 0x00418e80 / 0x00418ec0 / 0x00418f28 / 0x00418f73
→ para de produzir saída logo depois (o engine gira: o throw não é pego)
```
Ou seja: o `SIGSEGV guest eip=0x70072e88 · last COM=s14 m14` do card e o
`SIGSEGV eip=0x410e4a ebp=1` das rodadas 3-4 **não acontecem mais**; o que sobrou
é um **throw de C++ sem unwinder** (`_CxxThrowException` devolve e o engine
re-tenta), depois de um `std::bad_alloc` causado por um tamanho lido de dentro de
uma string.

### Próximo (nesta ordem, tudo nomeado)
1. **O nome do mod chega truncado**: o engine pede `mods\b\mod.desc` — o
   diretório é `bfheroes`, então o nome passou por uma conversão que parou no
   primeiro caractere (`"b"` é a assinatura clássica de `wchar_t*` consumido como
   `char*`). Achar quem monta esse nome (settings `GSModDirectory`, `.desc` do
   mod) e corrigir a conversão. Isso remove o caminho de erro que leva ao throw.
2. **`_Mysize` lido em offset errado** em `bad string object 0x05fee498`
   (`size = "unab"`): mapear o objeto real desse call site (0x470b59) — o layout
   adotado em `msvcp_str.c` é o de *debug iterator* (`_Myproxy` em +0, `_Bx` em
   +4, `_Mysize` em +0x14, `_Myres` em +0x18), medido no conversor do exe; aqui
   o chamador passou um ponteiro que **não é** `std::string`, então o suspeito é
   quem produz o ponteiro, não o layout.
3. Só então: unwinder (SEH/C++), se ainda for necessário depois de 1 e 2.

### Instrumentos permanentes desta rodada
- **`EBPGUARD=1`** (dispatch.c): no primeiro `ebp` fora da faixa de pilha em
  qualquer import/chamada indireta, imprime site/alvo/`ebp`/`esp` + backtrace.
  Cuidado: `ebp` também é usado como registrador de rascunho em funções /Oy, e
  `ebp=0` é normal no startup do CRT — o filtro exige "já vimos um `ebp` bom" e
  valor < 0x10000.
- **`BFHEBP=1`**: `ebp` a cada chamada feita de dentro de `0x407cf3-0x408910`
  (uma linha por mudança) — foi o que localizou a janela de 0x25 bytes.
- **`BFHWP=<addr hex>`**: watchpoint amostrado num dword guest, checado em toda
  import/chamada indireta (imprime a primeira escrita com backtrace).
- Regra que vale para o projeto: **um `bail`/stub que "não faz nada" tem de
  deixar o estado EXATAMENTE como entrou** — `esp` sozinho não basta. Mesma
  família do `?begin@` que gravava 12 bytes num objeto de 8.

## Fase C (rodada 6) — o nome do mod: `operator+(wstring, const wchar_t*)` usava `strlen`

Evidência crua: `/tmp/C15_BASE.log` (baseline), `/tmp/C16..C44_*.log` (as medições),
`/tmp/C45_GATE.log` e `/tmp/C46_FL.log` (gate final + file list). Binários
`/tmp/bfh-c15` … `/tmp/bfh-c45` (`OUT=... ./build_f3d.sh`), e `/tmp/bfh-d3d` é o
mesmo build com o nome canônico do card.

### O muro que fechou: `mods\b\mod.desc`
O boot morria na leitura do `mod.desc` do próprio mod (`CANNOT OPEN
"\\?\C:\NFSU2\mods\b\mod.desc"`, duas vezes), e **esse** era o caminho de erro que
produzia o `std::bad_alloc` (`size = 0x62616f78`, um pedaço de texto lido como
tamanho) e o `_CxxThrowException` sem unwinder. Nome do mod truncado para **um
caractere** — a assinatura clássica de `wchar_t*` consumido como `char*`.

**Causa raiz medida (não deduzida):** a montagem do nome é
`sub_008365ae` (a fábrica da entrada de mod, chamada pelo scanner de `mods/*.*` em
`sub_00838a9x`), que faz

```
0x836617:  wstring p = <dir do mod> + fd.cFileName      ; operator+(wstring, const wchar_t*)
0x83662c:  p += '/'                                     ; 0x8596f7
0x83663a:  narrow(p)                                    ; 0x859b0a (conversor do exe)
0x836646:  entry->name = <narrow>                       ; ??4?$basic_string@DU
```

e o `operator+` do HLE (`msvcp_str.c`, tratador `??$?H`) calculava o comprimento do
segundo argumento com **`strlen()` mesmo quando `el == 2`**. Em `L"bfheroes"`
`strlen` para no primeiro byte do segundo `wchar_t` (0x00), então o concat
acrescentava **um** caractere: `…/mods/b`. Daí `mods\b\mod.desc`.

**Fix:** comprimento por elemento (`wcslen`-equivalente quando `el == 2`) nos dois
braços `const _Elem *` do `??$?H`. Medido: `[file] CreateFileW("\?\C:\NFSU2\mods\
bfheroes\mod.desc") -> "/root/bfh-work/poc/game/mods/bfheroes/Mod.desc" OPEN`
(`/tmp/C46_FL.log:863`) — o jogo passou a abrir o **próprio** `mod.desc`, e o
`bad_alloc` daquele caminho de erro não acontece mais a partir do mod.

### Como o muro foi localizado (instrumentos novos, todos off por padrão)
- **`BFH_FILETRACE=<substr>`** (`fileio.c`): para todo `CreateFileW` cujo caminho
  contenha o texto, imprime a **cadeia de EBP exata** (`[ebp]=saved ebp`,
  `[ebp+4]=ret`) — foi o que deu o funil real: `sub_008370b4` (open) ←
  `sub_008375cf` ← `sub_00804abf` (loader de mod) ← `sub_006677bd` ←
  `sub_004ae8fd` (normalizador de path).
- **`BFH_FINDTRACE=<substr>`**: idem para `FindFirstFileW` + nome devolvido, que
  provou `mods\*.* → "bfheroes"` (o diretório **é** lido certo; o defeito era depois).
- **`STRAUDIT` / `STRAUDIT2`** (`msvcp_str.c`): toda string (narrow e **wide**)
  gravada pelo HLE, com nome da chamada, objeto, tamanho e **call site**.
  `STRAUDIT2` inclui strings de 1 caractere — foi assim que `mods/b` apareceu como
  `??Y … sz=6 from 0x004af652`.
- **`BFH_CONVDBG=1`**: texto de entrada/saída do conversor `wstring→string` do
  próprio exe (`0x686942` → `begin/end` em `0x686959/0x686967`).
- **`MSVCPGAP=1`** (`win32.c`): lista as chamadas MSVCP90 que o HLE **não** trata.
  Medido: só 5 no boot inteiro (`bf_malloc`, `bf_free`,
  `register_err_callback`, `??0exception@XZ`, `??0exception@ABQBD@Z`) — nenhuma
  delas é de string, o que descartou "método de string engolido".
- **`BFH_SRCHEX=1`**: hex do objeto de origem num `operator+=`.
- Auditoria de string agora cobre **todos** os braços (`str_assign` keep-block,
  `str_append` inline e grow) — antes três deles não chamavam `str_audit`, e era
  por isso que uma string de 1 caractere era invisível.

### Bug de semântica fechado de passagem
`??0…QAE@ABV01@II@Z` (ctor `string(str,pos,len)`) e `?assign@…ABV12@II@Z` estavam
capturados pelo teste **genérico** `has(n,"QAE@ABV01@")` / `has(n,"ABV12")`, que
roda antes — ou seja, toda construção por substring virava **cópia inteira**
(string errada, não vazia, logo silenciosa). Corrigido invertendo a ordem dos testes
(específico antes do genérico). Nada no boot atual depende disso, mas era um erro
real e do mesmo tipo do que causou o `b`.

### Onde o boot está agora
```
timeout 100 /tmp/bfh-d3d /root/bfh-work/poc/game/bfheroes.exe
→ 979 linhas · 0 SIGSEGV · 0 [fatal] · 0 MessageBox · 0 UNIMPLEMENTED novo
  (/tmp/C52_FINAL.log — build final com todos os diagnósticos desta rodada)
→ abre mods/bfheroes/Mod.desc (o PRÓPRIO mod desc)
→ para em std::bad_alloc: [heap] BIG alloc 1650552696 (0x62616f78)
  com a cadeia 0x4afcf6 (vector<0x138>::_Buy) ← 0x4b2455 ← 0x50b736
  ← 0x686942 (conversor wstring→string) ← 0x81d648 (+0x1c3)
```
O `0x62616f78` ("xoab") é de novo um **comprimento lido de dentro de texto**, e a
pilha passa pelo conversor `0x686942`. Suspeito nomeado para a próxima rodada: em
`sub_0081d648` (fábrica `new(0x3c)` + `0x84093d` + virtual `[+0xc]`) o
`std::string`/`std::wstring` que alimenta o `reserve` do vetor. A família a
procurar é a mesma desta rodada: **comprimento calculado com a largura de
elemento errada** — agora com o `?substr@`, o `?find@` com `PBD/PBG` explícito e o
`??$?H` já corretos, sobram os caminhos que chamam o conversor do exe
(`0x686942`/`0x686915`) com um objeto que não é `std::wstring`.

### Gate do card: NÃO fechado
Sem `CreateDevice`/`Present`. O que existe agora é o fluxo do jogo indo **mais
longe** que em todas as rodadas anteriores (settings, idioma, `.con`, mapas,
missões, ranks, e a leitura do mod desc do próprio mod), sem SIGSEGV e sem o
`bad string object` do caminho do mod.

### Pista dura para a próxima rodada (medida, não deduzida)
O tamanho pedido no `bad_alloc` é **literalmente texto do próprio exe**:

- `1650552437 = 0x62616e75` = bytes `75 6e 61 62` = **"unab"** — os 4 primeiros
  caracteres do literal `"unable to parse xml: "` que está em `0xd52dd0`, ao lado
  de `"mod.desc"` (`0xd52dc4`) e `"mods/"` (`0xd52d20`).
- `1650552696 = 0x62616f78` = `78 6f 61 62` = "xoab" — mesma região de `.rdata`.

Ou seja: o `mod.desc` agora **abre**, o parse do XML **falha**, e o caminho de erro
constrói uma `std::string` com essa mensagem e em seguida alguém lê os **dados**
dela como se fossem o **tamanho** (`reserve`/`_Buy` de 1,65 GB). É confusão
ponteiro↔tamanho na mesma família desta rodada (largura/offset de `std::string`),
agora no caminho de erro do `ModInfo`, e não mais na montagem do nome.

Ordem sugerida: (1) `0x81d648`/`0x81d7c9` (fábrica `new(0x3c)` + `0x84093d` +
virtual `[+0xc]`) — quem chama e com que argumento; (2) o porquê de o parse do
`Mod.desc` falhar (235 bytes de XML trivial) — provavelmente o mesmo tipo de
leitura de elemento errado; (3) só então o unwinder, se ainda aparecer.

## Fase C (rodada 7) — o muro do `bad_alloc` era `nargs=0` em `operator+=(const char*)`

Evidência crua: `/tmp/CPHASE7_EVIDENCE.txt`, gates `/tmp/C77.log` (build final) e
`/tmp/C76.log`, medições `/tmp/C53..C78.log`. Binários `/tmp/bfh-c53` … `/tmp/bfh-c75`
(`OUT=... ./build_f3d.sh`); `/tmp/bfh-c7xi` são as variantes com shards instrumentados.

### O que o card pedia já estava de pé, e o crash do card não existe mais
`[module] renddx9.dll preloaded at 0x70000000` aparece no boot desde a F3e
(`LoadLibraryA` servido do registry). O `last COM=s14 m14` morreu na rodada 5.
O que faltava era o boot **atravessar** o `App::init` para chegar no `DllLoad::load`
do exe — e é exatamente ali que esta rodada avançou.

### Causa raiz medida (a mesma família que já custou 4 rodadas, agora num import)
`sub_004ae8fd` monta o caminho do mod (`0x4ae976 PUSH32(0xd52dc0) "/"` →
`call [0x12b95b0]` = `basic_string<char>::operator+=(const char*)`) e **cada uma
dessas chamadas deixava 4 bytes na pilha do guest**: a tabela de imports
(`impargs.c`) traz `nargs=0` para `??Y?$basic_string@…QAEAAV01@PBD@Z`,
`msvcp_args.h` não tem esses três símbolos (o `gen_import_args.py` os marca
"ambiguous") e nada mais os corrigia. O epílogo real no `msvcp90.dll` é `ret 4`
(medido por RVA: `0x9189` char, `0x17fbf` wchar_t, cópia `ret 4` três vezes).

Com duas chamadas = 8 bytes de deriva, o epílogo de `sub_004ae8fd`
(`POP ecx; POP edi; POP esi; POP ebx`) restaurou de slots deslocados:
**edi := 0x00d52dc0**, o literal `"/"` de `.rdata`. Dez instruções depois,
`sub_004af573` (varredura de mods) faz `ecx = edi+8` para o `push_back`, e o
"vetor" de `ModEntry` (elemento de `0x138`) passa a ser **`0x00d52dc8`**, dentro
do cluster de strings do `ModInfo.cpp`:

```
0xd52db8 "@ROOT@/"   0xd52dc0 "/"   0xd52dc4 "mod.desc"   0xd52dd0 "unable to parse xml: "
[this+8] = 0x62616e75 ("unab")  ->  n = /0x138  -> newcap 5.290.233
-> _Buy(1.650.552.696 = 1,65 GB) -> arena NULL -> std::bad_alloc -> _CxxThrowException
```

### Como foi localizado (instrumento que faltava)
O "ebp chain" do `gheap_alloc` vinha mentindo (frames de security-cookie e de
funções já retornadas). Agora `gheap_alloc` imprime **`backtrace_symbols_fd`** — a
cadeia C real — e `nm -n` resolve os offsets:

```
main -> sub_008ae4ff -> 0x4010a5 -> 0x401041 -> 0x401091 -> 0x4010b9
     -> sub_00410ad7 (App::init) -> sub_00407cf3
     -> sub_004af573 -> sub_004b281b -> sub_004b27af -> sub_004b2455
     -> sub_004afcf6 -> operator new -> gheap_alloc
```

O `this` do vetor foi provado com o shard recompilado à parte (`/tmp/obj19`,
`/tmp/obj40`) chamando `bfh_dbg_tag`/`bfh_dbg_pb`:
`after-ae3b6 edi=1004b510` → `after-ae8fd edi=00d52dc0` → `push_back ecx=00d52dc8`.

### Correção
`win32.c`, junto das outras correções de `nargs` (aplicada depois do
`msvcp_args.h`, que não cobre esses nomes):

```c
else if (nm && strstr(nm,"??Y?$basic_string@")
         && (strstr(nm,"@QAEAAV01@PBD@Z") || strstr(nm,"@QAEAAV01@PBG@Z")
             || strstr(nm,"@QAEAAV01@ABV01@@Z")))
    g_imps[i].nargs = 1;
```

Prova: `[pb] #1 edi=1004b510 ecx=1004b518 …` — vetor correto e vazio; **zero**
`bad_alloc`, **zero** `_CxxThrowException`, e o boot passa de ~1000 para **2489
linhas** atravessando a varredura de mods, o `Mod.desc`, os `.con` de `Menu` e
`Objects/Items/Weapons`.

Bônus da mesma rodada (`fileio.c`): `_getcwd`/`_wgetcwd` escrevem `C:\NFSU2` e
devolvem o buffer; `_mkdir` devolve `-1`/`EEXIST`. Eram stubs que devolviam 0
**sem escrever o buffer**, e o caminho de erro do "cannot open" formatava a partir
de um ponteiro não inicializado.

### Onde o boot está agora (muro novo, com endereço)
`exit 139` em `eip=0x008a7a45` (`strncpy`), `esp=0xfffff808`, `ebp=0x00000028`,
depois de `[hle] UNIMPLEMENTED MSVCR90.dll!fopen (from 0x008a768c)`.
Medido com o instrumento novo `ESPRANGE=8a7300,8a7b00`: **todas** as chamadas
desse trecho já rodam com `esp≈0xfffff…`, ou seja o ponteiro de pilha **já estava
estourado antes de entrar** em `sub_008a7644` — a corrupção é rio acima, no
caminho de carga de `.con`/`Menu` (`0x74747 → 0x83240f → 0x48ccd9 → 0x4d3548`),
e é a **mesma assinatura** do item anterior (epílogo restaurando de slot errado,
agora com `esp` em vez de `edi`).

### Instrumentos novos (todos off por padrão)
- `gheap_alloc`: HOST backtrace real em qualquer pedido > 16 MB.
- `BFHSITE=<ret>`: `this`/vtbl/target/args de toda chamada indireta do call site.
- `BFHREG=<reg>,<lo>,<hi>`: mudança de registrador callee-saved por call site.
- `icall_note`: agora imprime `this`/vtbl (e o vetor em `this+8` para `0x4af573`).
- `VECDBG` + shards instrumentados (`/tmp/obj19`, `/tmp/obj40`): estado dentro de
  função dobrada, via `bfh_dbg_vec` / `bfh_dbg_pb` / `bfh_dbg_tag`.
- `CSTRDBG=1`: call site que devolve ponteiro para dentro da imagem em `?c_str@`.
- `HLEGUARD=1` + `msvcp_guarded()`: restaura ebx/esi/edi depois de **todo** import
  MSVCP e nomeia quem os mudou (medido: nenhum muda — a corrupção é de `nargs`).
- `ESPRANGE=<lo>,<hi>`: `esp` + nome do import em cada chamada feita do range.

### Próximo passo nomeado
1. Bissectar o rio acima com `ESPRANGE` no caminho `0x74747 → 0x83240f → 0x48ccd9 →
   0x4d3548`: achar o call site onde `esp` sai de `0x05fe….` para `0xffff….` e
   conferir o `nargs` do import chamado ali (`MSARGS=1` mostra as correções
   aplicadas; `gen_import_args.py --log` mostra os "ambiguous").
2. Só depois: `fopen`/`_sopen`/`_access`/`_stat` de verdade sobre a camada
   `fh_new/fh_get` de `fileio.c` — o jogo passa a depender deles adiante.
3. Card D (`t_f082059f`) continua em `todo`, não promover.

#### Anexo (mesma rodada): o primeiro `esp` estourado
`ESPWRAP=1` (instrumento novo, 6 linhas em `win32.c`) mostra a **primeira**
chamada de import feita com `esp` fora da janela da pilha do guest:

```
[espwrap] ?bf_malloc@memory@hfe@dice@@YAPAXIH@Z at site=004032ac esp=53706131 ebp=53706161
```

`0x53706131` é **texto** (`"Spa1"`), não um endereço de pilha: o `esp` foi
restaurado a partir de bytes de string — a mesma família (`epílogo lendo o slot
errado`), agora com o ponteiro de pilha em vez de `edi`. O call site 0x4032ac é o
`operator new` do exe, chamado de dentro do caminho de carga de `.con`/`Menu`
(`0x74747 → 0x83240f → 0x48ccd9 → 0x4d3548`). Bissectar com `ESPRANGE` nesse
trecho é o próximo passo concreto.

## CRT file layer (rodada 8) — `fopen` de verdade + a deriva de `esp` medida e nomeada

Gate: `timeout 120 /tmp/bfh-crt /root/bfh-work/poc/game/bfheroes.exe`
→ **exit 139, 2494 linhas**, 0 regressões, `fopen` deixa de ser UNIMPLEMENTED.
O caminho `.con`/Menu **não** fecha: a deriva de `esp` foi rastreada até a causa
raiz (objeto de settings NULL) e o muro seguinte é de **outro subsistema**
(VFS de arquivo: nenhum `.zip` é aberto no boot inteiro). Detalhe abaixo.

### 1. Camada de arquivo do MSVCR90 — IMPLEMENTADA (fileio.c)

Modelo escolhido (o segundo, como o card recomendava): `FILE*` = bloco MSVC9 de
0x20 bytes em arena privada (`CRT_FP_BASE 0x0F280000`, 64 slots, `_flag`/`_file`
preenchidos) e, **atrás dele, um `FILE*` host** aberto no caminho que este mesmo
`fileio.c` já resolve para `CreateFileA/W` (`resolve()`/`resolve_w()`: layout
`mods/`, componentes case-insensitive, overlay de escrita, packs de idioma). Não
há segundo buffering: o exe nunca dereferencia o bloco (todo entry point de
stdio é import que servimos).

Implementados: `fopen`, `_fsopen`, `_wfopen`, `fclose`, `fread`, `fwrite`,
`fgets`, `fputs`, `fseek`, `ftell`, `fflush`, `feof`, `ferror`, `_fileno`,
`_read`, `_write`, `remove`/`_unlink`, `rename`, `_chmod`, `_access`,
`_stat`/`_fstat`, `_get_osfhandle`/`_sopen`/`_open` (estes três não aparecem em
nenhum caminho do jogo — medido; devolvem INVALID).

**Prova de ponta a ponta** (`CRTSTEST=1`, arquivo que o jogo empacota, `/tmp/C91.log:9-13`):

```
[crt] selftest: fopen("mods/bfheroes/Init.con","rb") = 0f280040
[crt] selftest: fread(64,1) = 64  first=rem ** gameLogic has
[crt] selftest: ftell after read=64, size=1240
[crt] selftest: missing file -> 00000000 (NULL, correct)
[crt] selftest: PASS (0 failures)
```

No boot o jogo já passa por ela e a diferença é visível:
`[hle] UNIMPLEMENTED MSVCR90.dll!fopen` **desapareceu** e virou
`  [crt] fopen("C:\NFSU2\pb\pbsvnew.dll", "rb") -> NULL` (arquivo não existe).
UNIMPLEMENTED caiu de 5 para 4 (`_onexit`, `__getmainargs`,
`register_err_callback`, `uncaught_exception` — todos fora deste card).

Nota: `fopen`/`_fsopen`/`_wfopen` são **__cdecl** e o call site liftado já
empilha os argumentos: `nargs=0` está CERTO (`fopen` real: `8bff 55 8bec 6a40 … 83c40c 5d c3`
= `ret` puro).

### 2. Deriva de `esp` — causa raiz MEDIDA (não era `nargs` de MSVCR90)

Instrumentos: `ESPWRAP` agora imprime **backtrace HOST** (cadeia C real, cada
frame é um `sub_XXXXXXXX`) e `EBPTRACE=<lo>,<hi>` (novo: `ebp` em toda chamada
feita de dentro de um range). `DSEH=1` já existia e mostra cada epílogo SEH.

Cadeia, medida em `/tmp/C84_pro.log` e `/tmp/C85_ebpt.log`:

1. `[ebpt] eip=004d357a esp=05feeaf0 ebp=05feeb1c` — `sub_004d3548` (o push de
   settings chamado de dentro de `App::init`) chama `sub_0098e262`.
2. `[ebpt] eip=004d358f esp=05feeae0 ebp=5370614d` — **`ebp` já é texto** ao
   voltar. `0x5370614d` = `"MapS"` (bytes de `"MapSettings"`, o `std::string`
   passado por valor).
3. O que houve dentro de `sub_0098e262`:
   `0x98e27e mov (%esi),%eax` com **`esi = this = 0`** → `0x98e282 call *0xc(%eax)`
   = `call [0xc]` = **target 0x00000000** → `dispatch_indirect` engole a chamada.
4. `dispatch_indirect` popa o endereço de retorno (call/ret fica balanceado) mas
   **não pode** popar o bloco de argumentos do callee: aqui é um `std::string`
   de 0x1c bytes + o slot empilhado = **`ret 0x20`**. Ficam 0x14..0x20 bytes na
   pilha, e o epílogo de `sub_0098e262` (`pop esi; pop ebp; ret 4`) restaura
   `ebp` de um slot deslocado → `ebp = "MapS"`.
5. Dali em diante o frame morre: `__SEH_epilog4` faz `mov esp,ebp` → `esp` vira
   `0x5370…` (texto) → a próxima função grande (`sub_008a79c4`, o montador de
   "cannot open <path>") faz `sub esp,0x808` a partir de `esp ≈ 0` →
   `0xfffff808` → `rep movs` escreve em `g_mem+0x100000000` → SIGSEGV.

O `this = NULL` vem de `[0x12a1d68]` (objeto real, `vtbl=0xeaa28c`) →
`vtbl[0x300] = sub_00949cab` = `return this->[0xc4]` → **`+0xc4 == 0`**.
Quem cria `+0xc4` é um `operator new(0x14)` + ctor dentro da init em
`0x4b4c03..`: medido com probe no ctor (`DSET=1` em `/tmp/C87_set.log`) — **o
ctor nunca roda** (nenhuma chamada). Ou seja: o engine chega no push de settings
sem o subsistema de settings ter sido construído.

### 3. Por que isso é outro subsistema (nomeado, não invadido)

O `.con` que falta (`mods\bfheroes\Menu\MenuSounds.con`) **existe dentro de um
pack**: `unzip -l mods/bfheroes/Menu_server.zip | grep -i menusounds` → 1 hit;
`Menu_client.zip` também é um pack. E o boot inteiro **não abre um único `.zip`**
(`grep -c "\.zip" /tmp/C92_GATE.log` = 0). O VFS de arquivos do BF2 (lista de
archives vinda de `mods/bfheroes/ClientArchives.con`, leitura por dentro do pack)
nunca sobe, então `App::init` segue com os `.con` "não encontrados", nada é
registrado e o objeto de settings fica NULL.

→ Próximo card: **VFS de packs (zip) / `ClientArchives.con`**. Não é CRT nem
pilha, e é lá que o `+0xc4` nasce.

### 4. O que É deste card e ficou fechado

- `nargs` da MSVCR90 auditado **pela epílogo real**, não por suposição. O
  gerador `tools/gen_import_args.py` foi estendido: nome C sem mangling não é
  mais "assume __cdecl", é **medido** (`plain_c_epilogue`: `ret N` do corpo,
  só em export de `.text`, com guarda de ambiguidade e de "slot > 20 = tabela").
  `--audit-c` é o relatório. Resultado aplicado: 3863 entradas, **14 mudanças**,
  e a única que o exe importa é `_CxxThrowException` **0 → 2** (o corpo real
  termina em `leave; ret 8` — `__stdcall`; confirmei no byte a byte:
  `7857dbb1: mov edi,edi / push ebp / … / 7857dbfa: ret $0x8`). Com `nargs=0`
  cada throw deixava 8 bytes na pilha do guest. `win32.c` passou a aplicar
  `msvcp_args.h` também para MSVCR90, **só para nomes sem `?`** (os mangled
  mantêm a regra histórica, que este boot exercita).
  Honestidade: `_CxxThrowException` não é chamado neste boot (0 ocorrências) —
  o fix é da classe, não do gate de hoje.
- `[nullobj]` no relatório de chamada indireta não resolvida: agora a parede
  sai nomeada (`this=0`, vtable lida do endereço 0, "CANNOT be balanced") em vez
  de virar SIGSEGV com pilha de texto três funções depois.

### 5. Instrumentos novos/estendidos (todos off por padrão)

- `ESPWRAP=1`: backtrace **HOST** da primeira chamada de import com `esp`
  fora da janela (é o que matou o "ebp chain" que mentia).
- `EBPTRACE=<lo>,<hi>`: `ebp` a cada chamada de dentro do range — nomeia o
  callee que não preservou `ebp`.
- `CRTSTEST=1`: selftest da camada de stdio (abre `mods/bfheroes/Init.con`).
- `DSEH=1` (já existia): agora imprime `ebp` em cada epílogo SEH.
- probes `DPRO`/`DSET` em shard_0057/shard_0004 (recompiláveis, 30 s cada).

### 6. Binários

`/tmp/bfh-crt` (**atual**, gate), `/tmp/bfh-c91` (idem + selftest),
`/tmp/bfh-c85` (EBPTRACE), `/tmp/bfh-c84` (DPRO/DSEH).
Shards recompilados com probe: `shard_0004.o`, `shard_0057.o`, `shard_0061.o`
(backups em `/tmp/bak_00*.o`).

## VFS de packs (rodada 9) — `.zip` do mod sobe; o muro agora é registro de classe, não arquivo

Gate: `timeout 120 /tmp/bfh-crt /root/bfh-work/poc/game/bfheroes.exe`
→ **exit 139, ~990 linhas**, `0 CANNOT OPEN`, 4 archives abertos, `[setctor]` ausente.
A camada de arquivo agora entrega TODO arquivo que o engine pede (inclusive os que
só existem dentro de `mods/bfheroes/*.zip`); o que falta é outro subsistema.

### 1. Medição que reorientou o card (o `.con` já era lido)

`BFH_READDBG=ClientArchives.con` mostra o arquivo **inteiro** chegando ao guest:

```
[read] .../mods/bfheroes/ClientArchives.con want=1014 got=1014 at=-1014 first=66 69 6c 65 4d 61 6e 61
```

e `GTRACE=0x80c2c1` (`BF2\IO\Console\Console.cpp`, `Console::execFile`) mostra o
interpretador **rodando 1524 scripts** no boot, inclusive:

```
[gt]> 0080c2c1 ... a1=...("ClientArchives.con")    [gt]< 0080c2c1 eax=00000001
```

Ou seja: o `.con` é lido e executado com sucesso (`eax=1`). O que não acontece é o
efeito dos comandos: com uma linha **injetada** no topo
(`fileManager.mountArchive ZZPROBE_client.zip ZZProbe`), o boot continua **sem abrir
nenhum `.zip`** — `mountArchive` não produz efeito (o lookup
`objeto.método` do console não chega a chamar `sub_00863cc4`, o resolvedor de
comando; probe `DCON=1` nele nunca dispara). Isso é do subsistema de comandos do
console (`Console.cpp`), não do VFS de arquivo.

### 2. O que foi implementado (fileio.c) — camada de archives do mod

`pack_load()` lê `mods/<mod>/ClientArchives.con` e `ServerArchives.con`
(`fileManager.mountArchive <archive> <mountpoint>`) e monta a tabela
`<zip> -> prefixo de guest path` (`Menu_server.zip Menu` → `mods/bfheroes/Menu`).
Em `resolve()`, um nome que o disco não tem é procurado na central directory do
zip do mount correspondente (`zip_find`/`zip_extract`, stored e deflate via
`-lz`), extraído para o caminho que o engine pediu e devolvido como caminho host
normal — então `FindFirstFile` posterior lista o arquivo como se fosse solto.
`FindFirstFile` de uma pasta que só existe no pack chama `pack_materialize()`, que
extrai a subárvore correspondente antes do `opendir`.

Log (env-gated: `PACKLOG=1` loga todas as extrações; `PACKDBG=1` dumpa os mounts):

```
[pack] 30 archive mount(s) from ClientArchives.con/ServerArchives.con
[pack] open mods/bfheroes/Objects/Items_client.zip  (mount mods/bfheroes/Objects/Items)
[pack] open mods/bfheroes/Objects/Items_server.zip  (mount mods/bfheroes/Objects/Items)
[pack] open mods/bfheroes/Menu_client.zip  (mount mods/bfheroes/Menu)
[pack] open mods/bfheroes/Menu_server.zip  (mount mods/bfheroes/Menu)
```

Prova do efeito no caminho que antes morria: `mods\bfheroes\Menu\MenuSounds.con`
(que existe **só** dentro de `Menu_server.zip`) deixa de dar `CANNOT OPEN` e é
extraído do pack. Estado limpo (nenhum arquivo de pack no disco) →
`grep -c "CANNOT OPEN" = 0` (era ~200), e o boot é idêntico ao de uma árvore em que
todas as 3056 entradas dos 30 mounts já foram extraídas: **o conteúdo de arquivo
deixou de ser o muro**.

Nota de higiene: a extração é sob demanda e escreve no próprio game folder
(~560 MB na primeira passada). Para um card futuro: mover para um cache root
(`fileio_set_write_root` + resolução no scan) e limpar a árvore.

### 3. Muro seguinte (medido, não invadido)

Com 0 `CANNOT OPEN`, o boot morre no mesmo `eip=0x8a7a45 esp=0xfffff808` e o que
sobra são **5 `[nullobj]`** — objetos de engine que a *factory de interfaces*
(`[0x11df160]` slot `+0x48` = `createByName`) devolve NULL:

```
[gt] 0x477564  ecx=MR32(0x1175464)=0 → GeometryTemplateManager não criado
      (stack: sub_0047752a ← sub_0047d0e5 ← sub_0047bbfa23 ← sub_00477648 ← sub_0040826c)
[fatal] sub_0098e262 com this=0 → [0x12a1d68]+0xc4 == 0 (settings nunca construído)
        stack: sub_0040826c+0x644 → sub_004c6101 → sub_00bcd5c1 → sub_004cf15b → sub_004d3548
```

Quem cria `+0xc4` é `sub_004b4c03` (ctor, chamado só por `sub_004b7be1`), e **nem
`sub_004b7be1` nem `sub_004b4c03` aparecem como referência de dados** no exe
(nenhum ponteiro para eles em `.rdata`/`.data`): a criação vem por chamada
calculada/factory. O próximo card é esse: **registro de classe / factory**
(`IBase`, `dice::ref2`), não arquivo.

### 4. Instrumentos novos desta rodada (todos off por padrão)

- `PACKLOG=1`: toda entrada extraída de um archive (sem ele, só as 12 primeiras).
- `PACKDBG=1`: tabela de mounts (`prefixo <- zip`) e cada `resolve()` que chega na camada.
- `DINIT=1` (win32_ext.c): conta quantos inicializadores estáticos a tabela tem
  (`_initterm_e` 3, `_initterm` 4485 — os ctors **rodam**: a tabela de C++ está em
  `0xd206a0..0xd23818`, dentro do range `0xd1f000..0xd2471c` que o CRT passa).
- `DCON=1` (shard_0015, `sub_00863cc4`): nome de objeto/método em cada lookup do console.
- `FILELIST=1` agora imprime `from=0x…` (c->eip) em cada `CreateFile` — foi o que
  localizou o loader de `.con` (`sub_008370b4`).

### 5. Binários

`/tmp/bfh-crt` (**atual**, gate, = build com a camada de packs), `/tmp/bfh-x` (idem).
Build: `OUT=/tmp/bfh-x ./build_f3d.sh` (agora linka `-lz`).
Evidência: `/tmp/C106_GATE_clean.log` (estado limpo), `/tmp/C103_GATE.log` (árvore
quente), `/tmp/C100_pack.log`, `/tmp/C101_con.log` (GTRACE do console),
`/tmp/C102_con.log` (DCON), `/tmp/C94_dinit.log` (tabelas de init).
