# NOTAS_BOOT — fluxo de boot real (exe → RendDX9) e o que o harness injeta

Card `t_0a2e4949`. Só leitura + este documento; nenhum código foi alterado.

Fontes:
- harness/HLE: `/root/bfh-work/bfh-runtime/` (`rdx_main.c`, `com.c`, `win32.c`, `module.c`, `d3d9_tables.h`)
- lift do exe: `/root/bfh-work/nfsu2-web-src/gen/all2/` (git `9e02302`), lift do renderer: `gen/rdx/`
- strings lidas do PE `bfheroes.exe` (ImageBase 0x400000, SizeOfImage 0xec3000)

## Aviso de estado (importante para as referências)

`com.c`, `win32.c`, `module.c` e `d3d9_tables.h` estão sendo editados **por outra tarefa agora**
(mtimes 06:26–06:35, depois do início deste card; `com.c` mudou 3× durante a escrita). O sha256 do estado em que este documento foi
escrito:

| arquivo | sha256 (16) | mtime |
|---|---|---|
| com.c | `17f6dceeb8774f29` | 06:37:50 |
| d3d9_tables.h | `d8683197e69e9cd2` | 06:34:43 |
| win32.c | `deba059fa46b2dd7` | 06:28:10 |
| module.c | `6fd4966bcee9f1b7` | 06:26:21 |
| rdx_main.c | `ef7a9cf1b3025e8e` | 2026-11-20 23:59 |

As linhas do harness abaixo são do snapshot da tabela; se o sha atual for outro, **vale a âncora de texto**
(o símbolo/trecho citado ao lado da linha), não o número. Por isso **toda referência vem com âncora** (`arquivo:linha` + trecho): se o
número andar, o trecho ainda acha o lugar. Os shards do lift (`gen/**`) não mudaram.

---

## 0. Fluxo real, em uma tela

```
sub_004010b9 (0x4010b9)  new(0x130) → sub_0040ad60 = ctor do objeto global do exe
        └─ sub_0040ad60 (0x40ad60) → new(0x4c) → *(void**)0x11df160 = <locator>   [shard_0031.c:330-353]
                                      + new(0x20), new(0x14), vptrs 0xd2b0fc / 0xd2b0f4 no this

[locator] = objeto atrás do global 0x11df160 (BSS da imagem)
   vtable: 0x40 e 0x44 (1 arg std::string) ... 0x48 = GetService(const std::string&)

sub_00473343 (0x473343, "boot do renderer"; nenhum `call` direto no lift → entra por ponteiro)
   1. settings: [0x11df15c]->vtbl[0x10]("GSWindowSizeX"/"GSWindowSizeY")  [shard_0024.c:7180-7253]
      e ("GSRefresh")                                                    [shard_0024.c:7390-7461]
   2. janela: "BFHeroes (v..." / "hWndBf2TempSlt"                                    [shard_0024.c:7131-7505]
   3. [0x11df160]->vtbl[0x40](<tmp de sub_004065fc>)                                 [shard_0024.c:7499-7505]
   4. **DllLoad::load("RendDX9.dll")** → sub_00864d32                                [shard_0024.c:7512-7514]
   5. [0x11df160]->vtbl[0x48]("GeometryTemplateManager") → 0x1175464                 [shard_0024.c:7549-7559]
   6. [0x11df160]->vtbl[0x48]("Renderer")                → 0x1175468 e [dll+0x10]    [shard_0024.c:7562-7573]
   7. Renderer->vtbl[0x1c] ; [0x11df160]->vtbl[0x44]("hWndBf2TempSlt")               [shard_0024.c:7576-7587]

passo 4, dentro (sub_00864d32 = DllLoad::load, unidade DllLoad.cpp):
   strcpy_s(buf,0x80,name) ; std::string p = "." + "\\" + buf
   h  = LoadLibraryA(p.c_str())        KERNEL32!LoadLibraryA, IAT 0x12b92a4
   f  = GetProcAddress(h,"initDll")    KERNEL32!GetProcAddress, IAT 0x12b92a0, nome .rdata 0xe790b8
   ok = f(*(void**)0x11df160)          initDll(locator)
   ok ? memory_update_modules(name), return h   :   FreeLibrary(h), return 0
```

---

## 1. Quem chama `LoadLibraryA("RendDX9.dll")` e com que argumentos

**Chamador no exe:** `sub_00473343` (0x473343), no bloco que carrega o renderer.

- `gen/all2/shard_0024.c:7512-7514`
  ```
  c->ecx = (uint32_t)(0xd4552cu);          /* "RendDX9.dll" (.data) */
  PUSH32(0x4736bbu); sub_00864d32(c);      /* DllLoad::load(name em ECX) */
  MR32(c->esi+0xcu) = (c->eax);            /* handle guardado em this+0xc */
  ```
- O mesmo bloco aparece deslocado em `shard_0025.c:5905`, `shard_0026.c:5987`, `shard_0027.c:5260`
  — o lifter emite janelas sobrepostas da **mesma** função (493/494 insns).
- `sub_00473343` não tem `call` direto no lift (grep `sub_00473343(c)` = 0) → é alcançada por
  vtable/ponteiro (coerente com `ESTADO.md:1154`, "loader do renderer" em 0x473343).

**A chamada nativa e o argumento exato** — `sub_00864d32` = `DllLoad::load(const char *name)`,
nome em ECX (strings `DllLoad.cpp` 0xe7929c, `initDll` 0xe790b8, `deinitDll` 0xe792a8):

- `gen/all2/shard_0003.c:64453-64472` — prólogo + `strcpy_s(buf, 0x80, name)`
  (`impargs.c:347` = `strcpy_s`; argumentos: `&[ebp+0x1c]`, `0x80`, ECX).
- `gen/all2/shard_0003.c:64473-64497` — monta a `std::string` com `operator+` (`impargs.c:242`)
  sobre os literais **`.rdata 0xe79034 = "."`** e **`0xe79030 = "\\"`**, depois concatena `buf`.
- `gen/all2/shard_0003.c:64497-64511` — pega `c_str()` (par de blocos `_Mysize < 0x10` → `&s` /
  `[s]`, o layout MSVC9 medido na F3d) e chama `LoadLibraryA` em **dois retornos possíveis:
  0x864dc4 e 0x864dc7**. `impargs.c:82` → `{0x012b92a4u,"KERNEL32.dll","LoadLibraryA",1}`.

**Argumento = `".\\RendDX9.dll"`** (não `"RendDX9.dll"` puro), `char*` cdecl, 1 argumento.
O literal `"RendDX9.dll"` está em `.data 0xd4552c`
(`hWndBf2TempSlt\0RendDX9.dll\0GeometryTemplateManager\0Renderer`).

`DllLoad::load` é genérico: `sub_0047115f` (0x47115f) usa a mesma rotina com `ecx = 0xd44c0c` =
**"SwiffPlayer.dll"** (`shard_0009.c:4503`).

**No HLE** o import cai em `win32.c:693` (`else if (!strcmp(n,"LoadLibraryA")||...`) — um único
holder para `LoadLibraryA/W/ExA/ExW`: normaliza o nome e chama `module_known_name` →
`module_load` (`module.c:240`, `uint32_t module_load(...)`), que mapeia a imagem em **0x70000000**
e roda `DllMain(PROCESS_ATTACH)`. O comentário do próprio handler cita este call site
(`win32.c:698`: `` `LoadLibraryA(".\\RendDX9.dll")` (DllLoad::load, 0x864d32) ``).
Nome não liftado → **0** + `last_error=126` (`win32.c:733-734`), não o placeholder 0x20000000.

---

## 2. Quem chama `GetProcAddress("initDll"/"deinitDll")` e o que faz com o ponteiro

### initDll — dentro do próprio `DllLoad::load` (`sub_00864d32`)

- `gen/all2/shard_0003.c:64548-64561`
  ```
  L_00864e06:
      PUSH32(0xe790b8u);                    /* "initDll" */
      PUSH32(c->esi);                       /* h = HMODULE de LoadLibraryA */
      call [0x12b92a0]                      /* KERNEL32!GetProcAddress, nargs=2 */
      ... eax == 0 -> FreeLibrary + return 0
  L_00864e1f:
      PUSH32(MR32(0x11df160u));             /* o LOCATOR do exe, 1 argumento */
      call eax                              /* initDll(locator) */
  ```
- Sucesso (`AL != 0`) → `memory_update_modules(name)` (`impargs.c:452` =
  `?memory_update_modules@memory@hfe@dice@@YAXPBD@Z`) em `shard_0003.c:64581-64584`, e **retorna o
  HMODULE** (`eax = esi`, `:64575-64578`). Falha (`AL == 0`) → `FreeLibrary(h)`
  (`impargs.c:80`), `esi = 0`, retorna 0 (`:64566-64573`).
- Consequência prática: o que `DllLoad::load` devolve **não é** o ponteiro de `initDll` — é o
  handle do módulo; o retorno do `initDll` só decide "carregou/falhou". É o que `win32.c:745`
  documenta ("the exe asks for initDll right after the load (DllLoad::load, ret 0x864e12)").

### deinitDll — `DllLoad::unload` (`sub_00864ccb`)

- `gen/all2/shard_0002.c:68491-68508`
  ```
  PUSH32(0xe792a8u);                    /* "deinitDll" */
  PUSH32(c->esi);                       /* h */
  call [0x12b92a0]                      /* GetProcAddress */
  if (eax) call eax                     /* deinitDll() — SEM argumentos */
  PUSH32(c->esi); call [0x12b929c]      /* FreeLibrary(h) */
  retorna al = (h != 0)
  ```
- Chamadores: `sub_004732be` (0x4732be, destrutor do `DllLoad` do renderer; `ecx=[esi+0xc]`,
  `edx=0xd4525c`) em `shard_0023.c:5644` e `:5650`; e `sub_00471187` (0x471187, SwiffPlayer) em
  `shard_0010.c:5759`.

> Divergência medida: `initDll` recebe **1** argumento (o locator), `deinitDll` **0**
> (`shard_0003.c:64560` empurra o locator; `shard_0002.c:68498` chama sem empurrar nada).

---

## 3. Quem constrói o service locator e quais `GetService(name)` o exe faz

### Construção

- Locator = objeto apontado pelo global **0x11df160** (BSS da imagem; `0x11df160 < 0x400000 +
  SizeOfImage 0xec3000`), zero-inicializado.
- Ctor: `sub_0040ad60` (0x40ad60) — construtor do objeto global de 0x130 bytes, criado por
  `sub_004010b9` (`gen/all2/shard_0015.c:5` `/* ===== sub_004010b9`, `:14` `PUSH32(0x130u)`,
  `:26` `PUSH32(0x401cc9u); sub_0040ad60(c);`).
  - `shard_0031.c:143-145`: escreve **dois** vptrs (`0xd2b0fc` em `[this]`, `0xd2b0f4` em
    `[this+4]`) → herança múltipla (a raiz "BfGlobal"/app).
  - `shard_0031.c:330-353`: `new(0x4c)` e em **0x40af6c** → `MR32(0x11df160u) = (c->eax)`
    (store repetido em `:372`) — **é aqui que o global recebe o locator**. `sub_0040329c` é
    `operator new` (empurra o handler `[0x11569c8]` e chama `MemoryDll!bf_malloc`,
    `impargs.c:443`).
  - Zerado no teardown: `shard_0028.c:316` e `:325` (`MR32(0x11df160u) &= 0`).
  - O ctor ainda chama `sub_0041636c(this+0x28, 0x64, 0.0f)` (`shard_0031.c:348-353`): container
    com 100 buckets, assinatura de `std::map`/hash — coerente com "nome → serviço".
- **Não medido:** nenhum sítio do lift escreve **0x11df164** (lido como `this` em 1832 lugares,
  `c->ecx = MR32(0x11df164u)`) nem **0x11df168** (50 leituras). O escritor desse segundo singleton
  está fora do texto liftado ou passa por store computado. Item aberto (§6).

### Interface do locator, pelos call sites do exe

| slot | call site | argumento | destino |
|---|---|---|---|
| `+0x40` | `shard_0024.c:7499-7505` (0x473697) | 1 arg: temporário de `sub_004065fc` sobre a `std::string` "hWndBf2TempSlt" | descartado |
| `+0x44` | `shard_0024.c:7579-7587` (0x473758) | 1 arg: `std::string` "hWndBf2TempSlt" | descartado |
| `+0x48` **GetService** | `shard_0024.c:7549-7557` (0x4736e7) e `:7562-7570` (0x47371a) | `&std::string` | 0x1175464 / 0x1175468 (`=[esi+0x10]`) |

- No HLE: `com.c:4948` (`else if (iface==IF_SVC){`) responde `GetService` e devolve **um stub novo
  por nome** (`com.c:4994` `r = com_new(IF_STUB, 32);`). A tabela é `d3d9_tables.h:177`
  (`static const Method M_SVC[]`) com `GetService` no índice 18 = **0x48** (`d3d9_tables.h:181`).
  Slots `0x40`/`0x44` são `q16`/`q17` (`d3d9_tables.h:180`) → `com.c:5028` (`else r=0;`) devolve **0**.
- **Estado vivo do header**: `d3d9_tables.h:181` declara hoje `{"GetService",1}` — a outra tarefa
  acabou de corrigir o `nargs` (era 3); com 3, `com_call` deixava 8 bytes por chamada na pilha
  guest e o nome do serviço chegava vazio/lixo (`d3d9_tables.h:165-176`, comentário medido com
  `BFH_SVCLOG=1`). Isso invalida a leitura de nome de qualquer log anterior a 06:34.

### Correção da premissa do card ("o que o exe registra antes de initDll")

**Antes** de `DllLoad::load` (0x4736bb) o exe **não chama `GetService` (0x48) nem uma vez**: lê
settings (`[0x11df15c]->vtbl[0x10]`), registra a janela nos slots **0x40/0x44** e só então carrega
o DLL. As duas chamadas `GetService` do exe vêm **depois** do load e pedem justamente os serviços
que o renderer registra durante o `initDll`:

```
shard_0024.c:7549  push 0xd45538 "GeometryTemplateManager"
shard_0024.c:7557  [0x11df160]->vtbl[0x48]  -> 0x1175464
shard_0024.c:7562  push 0xd45550 "Renderer"
shard_0024.c:7570  [0x11df160]->vtbl[0x48]  -> 0x1175468 e [dllobj+0x10]
shard_0024.c:7576  Renderer->vtbl[0x1c]     (primeira chamada no serviço recebido)
```

Quem pede os 18 serviços por nome é o **DLL**, dentro do `initDll` (`gen/rdx/shard_0000.c`
`sub_7020b3e7`, comentário em `:202801`), gravando cada resultado nos globais 0x704679xx —
lista medida em `ESTADO.md:828-850` (FileManager = **0x70467978**, FileChangeManager 0x7046797c,
System 0x70467974, EventManager 0x70467960, …).

---

## 4. O slot "s14 m14" do IRdxServiceStub

### O que é

- `IRdxServiceStub` é uma vtable **genérica** do harness: `d3d9_tables.h:154-163`
  (`#define STUB_METHODS`, 64 entradas `s0..s63`, todas `nargs=1`) → `M_STUB`; registrada em
  `com.c:180` (`{"IRdxServiceStub", M_STUB, NEL(M_STUB)},`) e enumerada como `IF_STUB`.
- **`s14` = índice 14 (15ª entrada) → offset de vtable 14×4 = `0x38`, `nargs=1`** (só `this`,
  `A(c,0)`); o nome está em `d3d9_tables.h:156`.
- O handler devolve **sempre 0**: `com.c:5030` (`else if (iface==IF_STUB){`) … `r=0; }` — não há
  método real. `s0..s63` existem porque o harness não conhece a interface de cada serviço.
  "m14" é o índice registrado por `com.c:5088` (`g_last_nm = nm; g_last_m = (int)m;`, declarados
  em `com.c:1277-1279`) e impresso por `rdx_main.c:27-28` (`last COM=%s m%d`).

### Quem requisita (call sites no lift do renderer)

Três sítios de `[vtable+0x38]` no `gen/rdx`:

| retorno | função | contexto medido |
|---|---|---|
| **0x70037aaf** | `sub_70001190` (`shard_0000.c:237` e `:288`) | padrão **FileManager**: `[0x70467978]->vtbl[0x18]` (0x70037a8e) → `new(0x7c)` (0x70037a97) → `->vtbl[0x10]` (0x70037aa4) → **`->vtbl[0x38]` = s14** → `sub_70090990` (cpy) → `sub_701e74dd` (free) |
| 0x70024509 | `sub_7000ad94` (`shard_0000.c:15472`) | outro serviço |
| 0x7005b067 | `sub_70003b3e` (`shard_0000.c:6362`) | `->vtbl[0x30]` → **`->vtbl[0x38]`** → `->vtbl[0x18]` |

`0x70467978` é o global onde o `initDll` guarda o serviço **"FileManager"** (4º da lista de
`ESTADO.md:828-850`; stores `MR32(0x70467978u) = (c->eax)` na faixa do `initDll`,
`gen/rdx/shard_0000.c` > 202801). Ou seja: **no sítio 0x70037aaf, s14 é um método do serviço
FileManager** — o "nome do serviço" não está no objeto (o stub não é nomeado), vem do `GetService`
que o produziu.

Correção de um vizinho: o comentário novo em `com.c:5033-5038` afirma que o ctor do RendDX9 faz
`mov ecx,[0x70467960]; … call [eax+0x38]`. No lift, os 10 sítios com `0x70467960` (EventManager)
chamam slots **0x30, 0x34, 0x14, 0x18** — nenhum `0x38` (`gen/rdx/shard_0000.c:4237, 4517,
10951, 10963, 11172, 11198, 14436, 14518, 14557, 14617`). Então EventManager **não** é o
requisitante do `s14`.

### Cruzamento com o log `[fatal] SIGSEGV · guest eip=0x70072e88 · last COM=s14 m14`

Runs medidos: `/tmp/c3/h1.log:229-233` e `/tmp/f2_b50_fullinit.log:229-233` (idênticos):

```
229  [COM] IRdxServiceStub::s14   (1 arg) -> 0x00000000
230  [COM] IRdxServiceStub::s14   (1 arg) -> 0x00000000
232  [fatal] SIGSEGV sig=11 addr=0x7a6475c00000 g_mem=0x7a6375c00000 GSZ=0x0
233  [fatal] guest eip=0x70072e88 esp=0x05feee0c last COM=s14 m14
```

1. **`last COM=s14 m14`** = a última chamada que passou pelo `com_call` foi o slot **0x38** de um
   stub, e ele **retornou 0** (`com.c:5030`ss.). Nenhuma chamada COM depois.
2. **`addr - g_mem = 0x100000000` = 4 GiB exatos** = um byte além do fim do espaço guest de 32
   bits. `MR32(p)` = 4 bytes em `g_mem + (uint32_t)p`; para o último byte cair em `g_mem+4G` é
   preciso **p = 0xFFFFFFFD** (isto é, `-3`). `GSZ=0x0` no log é só o `printf("%x", GSZ)` de
   `rdx_main.c:26` truncando `0x100000000`.
3. **`eip=0x70072e88`** = retorno da chamada direta em `sub_700036ed`, bloco `L_70072e7e`
   (`gen/rdx/shard_0014.c:2477-2517`):
   ```
   ecx = 0; edx = 0; inc ecx (=1)
   PUSH32(0x70072e88u); sub_70007ca7(c);   /* eax = new(ecx*0x14) */
   edx = 0; cmp eax,edx; je 0x70072e90
   MR32(c->eax) = c->edx;                 /* <- escrita em [eax], eax = 0xFFFFFFFD */
   ... [eax+4], [eax+8], [eax+0xc], byte [eax+0x10]=1, byte [eax+0x11]=0
   ```
   `sub_70007ca7` = `new(n*0x14)` (`shard_0004.c:7962-7990`) → `sub_701e74b1` →
   `MemoryDll!bf_malloc` (`gen/rdx/shard_0001.c:185996-186006`; `impargs.c:443`). O objeto de
   0x12 bytes é zeroado através de um ponteiro **0xFFFFFFFD** e a 1ª escrita cruza o fim dos 4 GiB.
   **Ressalva medida:** o HLE de `bf_malloc` (`win32_ext.c:2001-2002`, `r = gheap_alloc(1, A(c,0), 1)`)
   devolve **0** em falha, não `-3` — então 0xFFFFFFFD não sai do alocador; ou o valor que virou
   tamanho/ponteiro veio de outro lugar, ou `[0x7046bf94]` não é o `bf_malloc` que o HLE atende.
   Fechar isso é o item §6.4.
4. Cadeia do run (`h1.log:200-228`): `sub_70059a7d` compilando shaders (`vsprintf_s` de
   `RAPATH`/`HASALPHA2MASK`) → `IRdxServiceStub::s20` (slot 0x50, → 0) → `UNRESOLVED INDIRECT
   CALL target=0 return=0x7005a260` (ponteiro nulo vindo de estrutura que o serviço deveria
   preencher) → `s14` ×2 → SIGSEGV.

**Leitura correta do slot**: `s14` não é o bug, é o **sintoma localizado** — o renderer pede um
dado a um serviço real, recebe **0** de um stub genérico, e o 0 segue como tamanho/ponteiro até
virar escrita no fim do espaço de endereçamento. Enquanto o serviço for stub, *qualquer* slot
(`s14`, `s15`, `s20`…) produz a mesma classe de falha em outro ponto.

**Ainda não pinado**: qual dos três sítios disparou as duas chamadas de `h1.log:229-230` (o log COM
antigo não imprime o `this`). Agora é mensurável sem patch: `BFH_SVCLOG=1` liga o registro
nome↔objeto em `com.c:4953` (resolve o nome) e `com.c:5004-5020` (guarda nome↔objeto) e imprime `[svclog] STUB <serviço>::sN self=… ret=…` em
`com.c:5047-5049` — o `ret=` é o call site.

---

## 5. Tudo que `rdx_main.c` injeta à mão (e que precisa sair do caminho final)

`rdx_main.c` (167 linhas, sha `ef7a9cf1…`) monta um mundo próprio em volta do `renddx9.dll`.

| # | injeção | linha | por que sai no caminho final |
|---|---|---|---|
| 1 | handler próprio de SIGSEGV/SIGBUS que comita página guest e imprime `eip`/`last COM` | 17-31, 59-62 | andaime de diagnóstico (útil, não é fluxo) |
| 2 | `mem_load_pe(exe)` + TEB/PEB montados à mão (`TEB+0x00/0x04/0x08/0x18/0x2C/0x30`, `PEB+8=0x400000`) | 64-67, 73-79 | o loader do runtime carrega o exe |
| 3 | `STACK_LO/HI` (0x05000000-0x05FF0000) e `cpu.esp = STACK_HI-0x1000` | 46-47, 68, 81 | pilha escolhida pelo harness |
| 4 | `cpu.fcw = 0x027f`, `fs_base/gs_base = TEB`, `CPU` zerado | 80-82 | estado inicial de thread fabricado |
| 5 | `fileio_set_root`, `dispatch_init`, `win32_init`, `com_set_cpu` | 69-71, 84 | *bootstrap* do runtime (fica, mas no `main` do runtime) |
| 6 | **`module_map_for_test("renddx9.dll")`** (mapeia sem `DllMain`) | 85 | pula o `LoadLibraryA` real (`win32.c:693` → `module_load`) |
| 7 | **`com_new_service_locator()`** + `initDll(locator)` chamado à mão | 89-95 | no fluxo real o locator é `*(void**)0x11df160` (§3) e o `initDll` é chamado por `DllLoad::load` (§2) |
| 8 | **`[obj] = RDX_VTABLE 0x702d5cd4`** num bloco zerado de 0x1000 | 51, 102-104 | o vptr real vem do ctor `RendDX9::RendDX9()` (0x70002950) |
| 9 | `F2CTOR` → `call_guest(RDX_CTOR)` com `ecx=obj` | 52, 105-110 | ctor chamado fora do fluxo |
| 10 | **`call_guest(RDX_RENDERER 0x7002484c)`** (`ecx=obj`, 2 args nulos) | 49, 111-113 | o exe chama esse método pela vtable |
| 11 | **`MR32(0x7043d060) = obj`** — publica o singleton do módulo à mão | 120-127 | o próprio código grava em 0x70024da8, mas só no ramo em que existe o objeto de settings do host |
| 12 | **`MR32(obj+8) = com_direct3dcreate9()`** — injeta o `IDirect3D9` da HLE | 119, 128-129 | no fluxo real `Direct3DCreate9` passa pelo IAT do DLL |
| 13 | `call_guest(RDX_POSTD3D 0x700032b5)` = `Renderer::Init` | 50, 130-132 | idem #10 |
| 14 | `f2_stop_hook` / `setjmp`+`longjmp` para abortar o `CreateDevice` da HLE | 54-55, 131-136 | andaime de teste |
| 15 | **`MR32(0x7043d074) = com_device_obj()`** — cache do device do módulo | 147-151 | no fluxo real vem do `CreateDevice` do renderer (0x7002495e) |
| 16 | **`MR32(obj+0xc) = com_device_obj()`** (`[this+0xc]` = device) | 146 | membro preenchido pelo renderer |
| 17 | `com_scratch` para o objeto do renderer e para o "label" | 102, 152 | alocação fora do heap do guest |
| 18 | `call_guest(0x700043cc)` × N (frame/Present) | 139-162 | laço de frame do exe |
| 19 | env de controle: `F2NOFAULT`, `F2_NODISPATCH`, `F2CTOR`, `F2FRAME`, `F2FRAMES` | 59, 70, 105, 139, 154 | interruptores de harness |

Injeções equivalentes fora do `rdx_main.c` (mesmo andaime, no HLE):

- `com_new_service_locator()` — `com.c:5137` (`return com_new(IF_SVC, 8);`) + `M_SVC`
  (`d3d9_tables.h:177`): locator falso.
- `com.c:4948-5029`: **um stub novo por nome** que o `initDll` pede; `com.c:5030`ss.: todo método
  do stub → 0. Origem do `s14 m14`.
- `com_new_stub_table()` — `com.c:5129`: página de 0x400 bytes com ponteiros de bridge em todo
  dword (sobrevive a "vptr que na verdade é um token"). Remendo, não semântica.

---

## 6. O que falta medir (para o próximo card, em ordem de valor)

1. **Quem escreve 0x11df164** (1832 leituras como `this`, zero stores no lift). Sem esse objeto
   não dá para subir o lado exe do locator sem inventar estado.
2. **Semântica dos slots 0x40/0x44 do locator** — hoje o HLE devolve 0 e o exe registra
   `hWndBf2TempSlt` à toa (`shard_0024.c:7505`, `:7587`). Precisa do nome real do método (RTTI do
   vtable em 0xd2b0fc e do objeto de 0x4c bytes).
3. **Interface real dos serviços que o renderer usa**, começando por **FileManager** (0x70467978):
   slots 0x18 (open), 0x10 (read), **0x38 (s14)**, 0x1c. Com ela o HLE troca o stub por um objeto
   de verdade e a cadeia `s14 → new(0x14) → 0xFFFFFFFD` deixa de existir.
4. **De onde vem 0xFFFFFFFD**: rodar com `DMALLOC=1` (`win32_ext.c:2001-2006`) em volta do crash e
   com `BFH_SVCLOG=1` (já implementado, `com.c:5047`) para casar serviço↔call site.
5. `0x700036ed` / bloco `0x70072e7e`: confirmar o que é o objeto de 0x12 bytes (`{0,0,0,0,1,0}` +
   `new(n*0x14)` sugere array de elementos de 0x14; não provado).
6. `sub_00473343` entra por ponteiro (nenhum `call` direto): achar o slot de vtable que aponta para
   0x473343 no objeto de 0x11df164 — é o elo que falta para o boot real chegar ao `DllLoad::load`
   sozinho.

---

## 7. Conclusão operacional

O caminho exe → RendDX9 **já existe inteiro no código liftado**, sem patch:

```
sub_00473343 → DllLoad::load("RendDX9.dll") → LoadLibraryA(".\\RendDX9.dll")
             → GetProcAddress("initDll")    → initDll(*(void**)0x11df160)
             → GetService("GeometryTemplateManager"), GetService("Renderer")
```

O que falta não é o loader: é **o outro lado do locator** — os singletons do exe (FileManager,
SettingsRepostitory, ObjectManager, …) que o `initDll` requisita e que hoje `com.c` responde com
stubs que devolvem 0 (`com.c:4994`, `com.c:5030`ss.). O `s14 m14` é a assinatura disso: um serviço
real reduzido a zero, consumido até virar escrita em `0xFFFFFFFD`. É por isso que a rota (C) de
`ESTADO.md:269`/`:430` continua a correta — `LoadLibraryA`/`GetProcAddress` no HLE já funcionam
(provado em `/tmp/CPHASE_EVIDENCE.txt`), e o próximo passo é implementar/levantar os **serviços**,
aposentando em seguida tudo do §5.
