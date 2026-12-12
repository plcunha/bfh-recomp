# BFH — recompilação estática + runtime HLE

Checkpoint do trabalho de engenharia reversa/recompilação de *Battlefield Heroes*
seguindo a abordagem nfsu2.xyz: x86 → C com pilha nativa (`PUSH32(ret); sub_X(c); return;`),
runtime HLE (`mem.c` 4 GB + `dispatch.c` + `win32.c`), D3D9→pixels HLE e backend de rede.

> Repositório **público**. Código, ferramentas e evidências de trabalho próprio; nenhum
> asset original do jogo é redistribuído aqui.

## Estado medido em 2026-11-27

```
✅ CRT → WinMain 0x402744 → GameStartup 0x402626 → login 0x402359
   → Backend::connect 0x401f58 → 0x4022f6 call EABackend::vt[0x28] (enter 0x4b3b1a)
✅ ProtoSSL → EABackend → refreshClients → LocalSoldierLookupCallback (0x670c47)
   → addClient 0x66ff61 pelo call site NATURAL 0x670c53 → vec 0 → 1 (POCHero)
✅ NuLoginPersona / Theater USER {NAME=POCHero, CID=1, TID=2}
✅ SWF do menu descriptografado: mainMenu_west.dfm XOR 0B AD F0 0D → FWS v7,
   522.961 B de bytecode AVM1, 379 nativos mapeados
✅ relógio do guest corrigido: vclock_tick() só era chamado no Present do DEVICE
   (com.c:5308), mas o BFH apresenta por outro caminho
✅ load de Levels/seaside_skirmish RETORNA (gate G3, VERDICT: OK)
✅ jogo RODA: 27.775 presents · nível montado no frame 400 · 66 draws / 66.037 tris
❌ PNG do mundo ainda preto: runtime não tem compilador HLSL;
   CompileShader/CompileEffect devolvem stub {0xFFFE0300,0x0000FFFF} (vs_3_0+END)
   → ninstr=0 → nel=0 → fallback fixed-function de UI → vértices no canto do clip
   → triângulos de área zero. Último card: t_0f2b6f29.
```

## Conteúdo

| Pasta | O que é |
|-------|---------|
| `runtime/` | Código C/H do lift + HLE, servidores Python de teste (R83/R100/fesl), scripts de rodada, ~123 relatórios `R*_EVIDENCIA.md`, PNGs de captura |
| `recomp/` | Pipeline de recompilação estática: `lift/lift.py` (x86→C), runtime próprio, host HLE (`host.c`, `hle_*`, `gaps.c`), inventários de funções/PEs, harness diferencial e scripts de Ghidra. Ver `recomp/README.md` |
| `poc/` | Scripts/configs do PoC FESL (código e texto apenas) |
| `kanban/` | Estado do board `bfh-recomp`: `kanban.db`, anexos, workspaces — 139 cards `done` com histórico, evidências e decisões |

## O que NÃO foi incluído (regenerável ou inadequado para Git)

- `*.log` brutos (482 MB em `runtime/`, até 1,4 GB por arquivo em `/tmp`) — os excertos
  que importam estão nos relatórios `R*_EVIDENCIA.md` e nos anexos do kanban.
- `/tmp/bfh-walk*`, `/tmp/bfhobj*`, `/tmp/bfh-crt` e demais bins/objetos de build.
- Assets do jogo (`client.zip`, `.dds`, `.mesh`) e perfis Chrome — não são código nosso
  e são reinstaláveis a partir dos zips originais.
- `venv/`, `__pycache__/`, `*.pyc`, `*.o`, `*.so`.
- Binários e assets originais do jogo que apareceram em snapshots intermediários
  (`RendDX9.dll`, `mainMenu_west.swf`) — removidos do histórico antes da publicação.
  O que resta são análises derivadas (`.txt`/`.tsv`/`.json`) e código próprio.
- Configuração do ambiente de desenvolvimento e memória do agente — não fazem parte
  deste projeto.

## Como reconstruir

1. `git clone <este repo>` — o código-fonte e as evidências vêm completos.
2. Reobter os assets do jogo separadamente (fora do escopo deste repo).
3. Recompilar com o toolchain registrado em `runtime/RECEITA_INTEGRACAO.md`.
4. O board pode ser inspecionado com `hermes kanban` apontando para `kanban/kanban.db`.

## Regras operacionais aprendidas (resumo)

- Nunca converter `gaps.c`/`gen-exe-C` para accessors `H*`.
- Builds com `nice -n 19`, 1 worker, `--max 1`, `--failure-limit 3`.
- Gate exige contagem de host faults; **>5000 invalida**.
- `GLDUMP` exige `mkdir -p` no diretório, senão falha em silêncio.
- Verificar workers por execução real, nunca por `status=completed`.
- `objcopy --redefine-sym` não serve nos símbolos intra-shard — renomear só a linha
  de definição no `.c` gerado.
- Não rodar `pkill -9 -x exe`: o worker também se chama `exe`.
