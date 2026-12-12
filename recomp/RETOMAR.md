# RETOMAR — BFH no navegador (recompilação estática)

Brief para uma sessão nova. Tudo que aqui está foi verificado por execução, não por suposição.
Se algo contradisser este documento, **meça antes de acreditar** — três instrumentações já mentiram nesta
última sessão (ver "Armadilhas").

---

## 1. Estado atual (verificado)

```
/root/bfh-work/recomp/host/bfh-host   ~183 MB, clang-16 -m32, -O0

timeout 30 ./bfh-host   ->  exit=124 (roda até ser morto, NÃO retorna mais 0)
                            27 CreateFile (era 5): ServerArchives.con, ClientArchives.con,
                                          localization/strings.csv, Settings/Usersettings.con,
                                          "" + 22x "mods\bfheroes\" (diretório; ver §3)
                            8.755 linhas de config lidas
                            INIT-RESULT: 0 ocorrências  (o init nunca falha)
                            janela: 0   sockets: 0
```

O cliente executa a engine e trava num ciclo de processamento de strings **antes** de criar o
`PlasmaSocketManager` (`0x66d9bc` nunca executa), portanto nunca chama `WSAStartup` nem `socket`.

Servidor FESL pronto e rodando: `:25200` (ver §5).

---

## 2. ~~Primeira tarefa da sessão nova: separar os acessores de memória~~ — **CONCLUÍDA**

Feito e verificado (detalhes completos em `ESTADO.md`, seção "FIXED: the strict/free accessor split"):

- `rt.h`: `M8/M16/M32/M64/MF32/MF64` estritos (`rt_mchk` → `rt_oob()`: whitelist, senão scratch + log
  `OOB-ACCESS addr=... size=...`); `H8/H16/H32/H64/HF32/HF64` livres para o código do host.
- Convertidos para `H*`: `host.c`, `hle_crt.c`, `hle_kernel32.c`, `hle_misc.c`, `hle_user32.c`.
- **`gaps.c` e `rt.c` ficaram com `M*` estrito** (medido, contrariando o rascunho desta lista): `gaps.c` é
  código guest gerado e `rt.c` só acessa endereços guest (f80/bcd e string ops). O gen (`fn_*.c`) também segue estrito.
- As travessias legítimas guest→host (imports de **dado**: `_acmdln`, `__p__fmode`/`__p__commode`, `npos`,
  objetos cout/cin, ...) passam por um **whitelist** consultado só dentro de `rt_oob()` (custo zero no hot path),
  registrado via `rt_oob_allow()` em `hle_trampoline()` e nas HLE que devolvem ponteiro host.

Prova: `timeout 30` → `exit=124`, 5 CreateFile, 0 INIT-RESULT, 0 NET-CONNECT, **0 OOB-ACCESS**;
`timeout 90` (stall completo de 1,8 M chamadas) → idem, 0 OOB; `NET-SELFTEST ok`.

O guest não alcança mais o `.bss` do port pelos acessores gerados. Próxima tarefa é a §3 (o stall).

---

## 3. ~~O stall~~ — **RESOLVIDO** (2026-11-18; detalhes em `ESTADO.md`, "FIXED: the string-cycle stall ...")

- **O stall era um laço infinito em `guest_free`** (`host.c`): ao coalescer, um header vizinho zerado (span 0) era
  tratado como bloco livre de tamanho 0. Visto por gdb attach: `guest_free <- hle_s_dtor <- f_00803ee4`. A correção
  é não coalescer com header que `heap_block_valid()` rejeita.
- **O `Settings/` dobrado era EDI** perdido na chamada `0x80c9f7` (run-script): a restauração do diretório corrente
  do console (`console+0x120`, em `0x80ca44`, `mov ecx, edi`) escrevia no endereço 1. EDI agora é preservado junto
  com ESI/EBX em `fn_00808000.c`.
- `@ROOT@` **não** era a causa. `f_00803ee4` roda só 17 vezes (contado por breakpoint).

Resultado: `CreateFile(` 5 → **27**, exit=124, 0 INIT-RESULT, 0 NET-CONNECT, 0 OOB, NET-SELFTEST ok.

**Atualização 2026-11-19: os itens 1 e 2 abaixo eram O MESMO bug, já RESOLVIDO** (ESTADO.md, "FIXED: the
CTOR_COPY spin and the zeroed heap header are one bug"). `hle_s_concat_commit` (`operator+` narrow) tratava o slot
de retorno **não construído** como string viva: liberava e escrevia por um `_Ptr` velho da pilha. Isso zerou o header
`0426edc0`, liberou um nó de lista vivo e deixou `next == NULL` no laço de `0x4af573`. Correção: `ms_init(out)`
antes de `ms_reserve`, como todas as `ws_concat` já faziam. Log `CTOR_COPY` agora só com `BFH_DBG_STR=1`.
Resultado: `CreateFile(` 27 → **457**, log 6,2 M → **20.737 linhas**, 0 marcadores de corrupção.

**Atualização 2026-11-19 (rodada 3), RESOLVIDO** (ESTADO.md, "FIXED: handle reuse, Windows directory
semantics, real find attributes"):
- `handle_new` recicla slots fechados. Com a tabela cheia, CreateFile → `INVALID_HANDLE_VALUE` + erro 4.
  Handle máximo no run = 2, fds limitados (3-4).
- CreateFile `""` → erro 3; diretório sem `FILE_FLAG_BACKUP_SEMANTICS` → erro 5 (fiel ao Windows). Sem heap exhausted.
- `find_fill_entry` reporta atributos/tamanho reais (antes: tudo DIRECTORY, e o cliente recursava em cada DLL).
  As 442 falhas por run caíram para 21.
- **O cliente saiu de `f_004af573`**: agora está em `f_00471148` (o estágio do `"Backend"`), fazendo saída por stream.
- `CreateFile(` 457 → 5 é **esperado**: os 452 eram "sucessos" falsos abrindo um diretório. Os 5 arquivos reais seguem.

**Atualização 2026-11-19 (rodada 4): JANELA PRINCIPAL CRIADA** (ESTADO.md, "FIXED: std::wstring in character
units ..."):
- `hle_ws_*` todos em **caracteres** (layout MSVC: `_Myres >= 8` = heap). Também corrigidos: 5 roteamentos errados
  na tabela de exports (find/rfind/find_last_of de `wchar_t`, dois `operator+` cruzados, stringstream wide) e
  **`WideCharToMultiByte` lendo `cbMultiByte` de ARG(6)** (nunca escrevia nada).
- `GetCurrentDirectory` → `C:\BFHeroes` (`GUEST_WIN_ROOT`, `port.h`). `port_host_path` mapeia de volta e remove o
  prefixo `\\?\`. O `BFH_WINPATH` não fazia nada porque `GetModuleFileNameA` nunca é chamada (gdb: 0).
- `FindFirstFile` respeita o padrão (fnmatch case-insensitive) e resolve maiúsculas/minúsculas: `menu\BFHFrameSmall.png`
  é encontrado, e o assert `FrameWindow.cpp:232 !file.empty()` (o "232" + `exit(42)`) sumiu.
- `operator<<(ostream&, const string&)` implementado (era soft stub, e as mensagens de erro chegavam vazias).
- Gate: `CreateFile(` 5 → **33**, `FAILED` 43 → **11** (todos primeira tentativa + fallback ok), 0/0/0, selftest ok.
- **Marcos novos:** 17 `Levels\*\Info\*.desc`, `mod.desc`, configs de objetos/itens/armas, e
  **`CreateWindowExA "BFHeroes.Frame" / "Battlefield - Heroes"`**.

**Atualização 2026-11-19 (rodada 5)** (ESTADO.md, "FIXED: `_Tidy(bool, size_t)` ..."):
- **Corrupção dos `.desc`: RESOLVIDA.** `hle_s_Tidy`/`hle_ws_Tidy` liberavam sempre. O MSVC só libera com `_Built`;
  com `false` é inicialização de memória crua. 0 marcadores em 30 s e em 60 s. (O `caller=00784e09` do log era velho.)
- **"Ponteiro de host" após 30 s: EXPLICADO, não é ponteiro de host.** É o cookie GS (`__security_cookie ^ ebp`)
  restaurado em ESI por `__EH_epilog3`, com a pilha 8 bytes deslocada por **duas chamadas a NULL** em `0x47752a`.
  O objeto é `GeometryTemplateManager`, NULL porque **`RendDX9.dll` é stub** e `initDll` = 0. `rt_oob_allow` seria errado.

**Atualização 2026-11-19 (rodada 6): RECONHECIMENTO DO RENDERER** (ESTADO.md, "RECON: renderer plugin
services ..."). Claude Code bateu no limite de 5 h do claude.ai antes de escrever o resultado, mas as duas
tarefas ficaram no disco e foram verificadas à mão:
- **Detector `CLOBBER` corrigido** (`rt.c`): gate `getenv("BFH_DBG_CLOBBER")`, sem o teto `static` de 400;
  helpers CRT (`0x8ad000–0x8ae500`, `0x48c249`) excluídos. (Item 3 abaixo: feito.)
- **HLE `RendDX9.dll!initDll`** em `hle_misc.c`, atrás de `BFH_PLUGIN_HLE` (default OFF preserva o boot).
  Com a flag ON registra `"Renderer"` + `"GeometryTemplateManager"` (stubs de vtable, `BFH_DBG_STUBCALLS=1`
  loga). **O SIGSEGV do cookie some** (OOB 0, corrupção 0); o engine chega no portão de init e para limpo:
  `GATE-A FUN_00471148` → `INIT-RESULT al=0` → `exit(42)`. `DirectInput8Create` agora falha limpo (E_FAIL).
- **Portão de init decompilado** (`FUN_00471148`): lê o serviço em `*param_1+0x18`; se NULL, para; senão chama
  o **vslot +8 (init)** e exige `!= 0`. O stub devolve 0 → para. O init real cria o device D3D9.

**A parede atual é o DEVICE D3D9 (o init do engine JÁ PASSA com o renderer recompilado):**
0. **MARCO (2026-11-19): `INIT-RESULT al=1`** — o renderer recompilado carrega, DllMain=1, serviços registram,
   e o portão de init do engine PASSA. Janelas criadas; o engine sai limpo (eax=1) por falta de device D3D9 real.
   Cadeia feita: rebase do RendDX9 (`scripts/rebase_dll_raw.py`, delta-negativo), re-lift (bug `loope` do
   `lift.py` corrigido + 58 seeds de cobertura), loader de módulo (`load_module`/exports/`GetProcAddress`/DllMain),
   CRT `_malloc_crt` etc. Binário separado `bfh-host-rdx9` (`build_rdx9.sh`), flag `BFH_PLUGIN_RECOMP=1`.
   O boot padrão `bfh-host` segue verde. Detalhes: ESTADO.md "MILESTONE 2/3".
1. Falta o **HLE do device D3D9** pra o engine entrar no render/main loop: `IDirect3D9` (GetAdapterCount/
   GetDeviceCaps/CreateDevice) + `IDirect3DDevice9` (~100 métodos) + `d3dx9_29` (46 imports). O stub
   `Direct3DCreate9` atual devolve um objeto vazio → o engine baila antes de chamar os métodos.
2. **Caminho validado contra nfsu2.xyz / th0mk/nfsu2-web** (mesmo método: x86→C→wasm, D3D9 HLE sobre WebGPU,
   "built with the help of Claude Code", linhagem N64:Recompiled/XenonRecomp→NFSU2Recomp): eles **não**
   recompilaram DLL de renderer — HLEaram o D3D9 sobre WebGPU no `runtime/`. Pro BFH o consistente é
   **recompilar `RendDX9.dll` (4,7 MB) como o exe** para as chamadas D3D9 dele caírem num HLE D3D9→WebGPU.
   O `initDll` stub é o reconhecimento que nomeia o que essa camada precisa satisfazer.
3. `SoundEngine.dll` (`getSoundEngine`) precisa do mesmo tratamento (HLE ou recompilação) — primeira NULLCALL
   em `0x662309`, logo antes da janela.
4. Só depois: rede (FESL já pronto, §5) e a camada WebGPU de fato.

**Estado verificado (gate, default sem flags):** exit=124, janela `BFHeroes.Frame` criada, configs/levels/itens
lidos, 0 INIT-RESULT/NET-CONNECT/OOB, 0 corrupção, NET-SELFTEST ok. O boot está sólido até o renderer.

<details><summary>Lista da rodada 4 (histórico)</summary>

1. Corrupção de heap nos `.desc`: **resolvida** (rodada 5, `_Tidy`).
2. SIGSEGV após 30 s: **explicado** (rodada 5, NULL `GeometryTemplateManager`).
3. D3D9: ver item 1 acima.
</details>

<details><summary>Lista da rodada 3 (histórico)</summary>

1. **`std::wstring` do HLE em bytes, o guest lê caracteres.** `_Mysize`/`_Myres` devem contar caracteres, com SSO
   quando `_Myres < 8`. Medido: `WideCharToMultiByte` recebe `cch` = 2× o comprimento real (`zlib122.dll` → 22).
   Gera as 21 rotas lixo restantes. Converter os 38 `hle_ws_*` (mais os helpers) numa mudança só e rodar o gate.
2. `GetCurrentDirectoryW` devolve o caminho Linux (`/root/bfh-work/poc/game`), e o lister usa isso como raiz.
3. Depois: seguir `f_00471148` (o init do `"Backend"`, ver "BLOCKER IDENTIFIED" no ESTADO.md).
</details>

<details><summary>Lista anterior (histórico)</summary>

1. Quem zera o header em `0x426edc0`. **Resolvido**: `hle_s_concat_commit`.
2. Spin `CTOR_COPY src=00000008 ret=004ae3c5`. **Resolvido**: mesma causa.
3. `CreateFile` em diretório/`""`: continua aberto (item 2 acima).
</details>

### Histórico (texto original da tarefa)

O cliente para num ciclo em `0x803f89–0x80405b`:
`basic_string ctor → find ×2 → operator+ → operator= → dtor`, ~1,8 M chamadas de API em 40 s.

O que já se sabe:

- `hle_s_find_cstr_n` **é** chamada (breakpoint no gdb confirma).
- Instrumentação agora funciona se **não** usar `static` como gate:
  `BFH_DBG_FIND=1 ./bfh-host` imprime `FIND '<padrão>' in '<texto>' pos= len=`.
- Os padrões observados incluem `@ROOT@`, `@HOME@`, `bf2/content/`, `:\`, `:/`, `rcon `, `>`.
- O último `FIND` registrado foi a expansão de `@ROOT@` em `@ROOT@/mods/`.
- Em seguida o cliente enumera diretórios: `FindFirstFileW` + 55× `FindNextFile` (HLE correto,
  retorna 0 no fim).

**Hipótese a testar primeiro:** a expansão de `@ROOT@` produz um valor que já contém o prefixo
(daí o caminho dobrado já visto:
`mods\bfheroes\Settings\mods\bfheroes\Settings\serversettings.con`, que chega pronto ao
`CreateFileW` a partir de `0x8371eb`). Descobrir **de onde vem o valor de `@ROOT@`** — candidatos:
`GetModuleFileNameA` (hoje devolve caminho Linux; há um gate `BFH_WINPATH` que não mudou nada),
ou uma chave de config.

---

## 4. Comandos que funcionam (copiar e colar)

```bash
# build completo (239 arquivos, ~3 min)
cd /root/bfh-work/recomp/host && nice -n 19 ./build_native.sh

# só linkar (quando mudou um .c já compilado)
cd /root/bfh-work/recomp/host && ./build_native.sh linkonly

# rodar
cd /root/bfh-work/recomp/host && timeout 30 ./bfh-host > /tmp/run.log 2>&1

# métricas de uma execução
grep -ac 'CreateFile(' /tmp/run.log          # esperado: 5
grep -ac 'INIT-RESULT' /tmp/run.log          # esperado: 0  (0 = init NÃO falhou)
grep -ac 'NET-CONNECT' /tmp/run.log          # esperado: 0  (o cliente nunca conecta ainda)

# autoteste da camada de rede (independe do jogo)
cd /root/bfh-work/recomp/host && BFH_NET_SELFTEST=1 timeout 30 ./bfh-host 2>&1 | grep NET-SELFTEST

# gdb: breakpoint por nome (binário sem -g, mas símbolos existem)
cd /root/bfh-work/recomp/host && gdb -q -batch -ex "break hle_s_find_cstr_n" -ex run -ex "bt 3" ./bfh-host

# ghidra headless (decompilar)
cd /root/bfh-ghidra && /opt/ghidra_12.1.4_PUBLIC/support/analyzeHeadless /root/bfh-ghidra proj \
  -process bfheroes.exe -noanalysis -scriptPath /root/bfh-ghidra/ghidra_scripts \
  -postScript DumpPseudo.java 0xADDR

# servidor FESL
cd /root/bfh-work/fesl && python3 fesl_server.py --port 25200              # rodar
cd /root/bfh-work/fesl && python3 fesl_server.py --port 25266 --selftest   # testar
```

---

## 5. O que já está pronto e NÃO precisa ser refeito

| item | caminho | prova |
|---|---|---|
| camada winsock real (12 funções) | `host/hle_misc.c` | `NET-SELFTEST ok` com round trip TCP |
| eventos WSA sobre select() | idem | idem |
| hostname → 127.0.0.1 | `hle_gethostbyname_` | idem |
| servidor FESL (6 transações) | `fesl/fesl_server.py` | `SELFTEST PASS` |
| sonda de protocolo | `fesl/probe_server.py` | frame de 8 bytes capturado |
| `GetCommandLineA/W` + PEB | `host.c` / `hle_kernel32.c` | `MessageBox` não é mais chamado |

Protocolo FESL medido: header de **8 bytes** (`u32 len`, `u32 type`, big-endian) + bloco de
`key=value` separados por NUL. Transações que o cliente registra (de `0x8ce451..0x8ce4ca`):
`Hello, Ping, Goodbye, Suicide, MemCheck, GetPingSites`.

---

## 6. Correções que NÃO podem ser desfeitas

1. **`ebx` preservado em `0x80c9f7`** (`lift/gen-exe-C/fn_00808000.c`).
   O `0x80d9e1` (run-script do console) retorna com EBX poluído; o chamador compara `[console+8]`
   contra EBX e chamava objeto nulo. Foi isso que destravou o init.
2. **`MS_PTR_OK` inclui a pilha** (`hle_crt.c`): a janela vai até `GUEST_WINDOW_END`.
   Sem isso, 31.679 cópias de string eram rejeitadas.
3. **`GetCommandLineA/W` + `PEB->ProcessParameters`**: sem `+sessionId` o cliente mostra
   MessageBox e retorna 666.
4. **`edi` preservado em `0x80c9f7`** (mesmo guard do item 1): sem isso o diretório corrente do console não é
   restaurado e o próximo script resolve para `Settings/mods/bfheroes/...`.
5. **`guest_free` não coalesce com header inválido** (`host.c`): sem isso o boot trava no dtor de string em `0x803ee4`.
6. **`hle_s_concat_commit` constrói o `out` (`ms_init`) antes de usar**: o slot de retorno de `operator+` é memória
   crua. Sem isso, heap corrompido e laço infinito em `0x4af573`.
7. **`find_fill_entry` com atributos reais**: com tudo marcado DIRECTORY, o lister `0x8389ce` recursa em cada arquivo.
8. **`handle_new` recicla slots**: sem isso, após 255 handles todo CreateFile "funciona" com handle 0.
9. **`std::wstring` em caracteres** (`ws_*` em `hle_crt.c`): o guest lê `_Mysize`/`_Myres` inline. Não voltar para bytes.
10. **`WideCharToMultiByte`: `cb` = ARG(5).** ARG(6) é `lpDefaultChar`.
11. **Caminhos guest são Windows (`C:\BFHeroes`)**; o mapeamento para Linux fica só em `port_host_path`.
12. **`_Tidy(bool _Built, size_t)` só libera com `_Built`** (narrow e wide). Com `false` é memória crua.
13. **NULLCALL desempilha só o endereço de retorno, de propósito** (`host.c`). Não "adivinhar" argumentos; o conserto
    é dar ao guest o objeto que falta.

---

## 7. Armadilhas (custaram horas)

- **NÃO usar `static` como gate de diagnóstico.** Nasce corrompido. Use `getenv()`.
- **Log dentro de `hle_crt.c` pode não sair** por esse motivo. `fprintf(stderr)` + `fflush`
  também falha se o gate for `static`.
- **`port_log` escreve em stderr**, `port_note` prefixa `BOOT`. Ambos vão para o mesmo fd.
- **Desmontagem > suposição.** Ex.: `[console+8] = 0` está CERTO (decompilação:
  `if (param_1[2] != 0)`); o bug era o EBX.
- **`std::string` tem 28 bytes neste binário** (Ghidra: locais com passo 0x1C; wstring idem,
  capacidade em `+0x18`, buffer em `+4`). A hipótese de 24 bytes está morta — não reabrir.
- **Não fatiar funções por endereço.** Decompilar a função inteira resolveu o que três
  instrumentações não resolveram.
- **`0x839d22` tem 4 call sites** (`0x80c6fa`, `0x80ca64`, `0x809aef`, `0x809e2b`). Medir todos.
- **VPS**: carga ≤60%, `nice 19`, não tocar em `/root/bfh-recovery` nem
  `/root/pool/projects/bfh-browser`.
- **Acesso OOB do guest não é sempre bug**: imports de dado (`_acmdln`, `__p__commode`, ...) são travessias
  guest→host **por design**. Registro novo de ponteiro host entregue ao guest = chamar `rt_oob_allow(addr, size)`
  **na função que devolve o ponteiro** — só nomes realmente importados chegam a `hle_trampoline()`, então uma
  linha fantasma na tabela `HleData` não registra nada.

---

## 8. Documentos relacionados

- `/root/bfh-work/recomp/ESTADO.md` — histórico completo: toda correção com endereço e razão,
  toda hipótese descartada com a evidência que a matou.
- `/root/bfh-work/fesl/transcript.log` — captura real de frames.
- `/root/bfh-work/poc/game/bfheroes.exe` — binário original (13 MB, x86, MSVC 2005).
