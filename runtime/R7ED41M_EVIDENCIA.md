# R7ED41M — BFH mundo 8: a 2ª onda da classe (6 imports) — EVIDÊNCIA

Card `t_7ed88b2a`. Binário `/tmp/bfh-m41` (594.988.552 bytes, md5
`29ab034c195a78c8fc1fa2b875c1c9b4`). Rodada de gate `TAG=R7ED41M`:
`BIN=/tmp/bfh-m41 MATCH=/tmp/match41 GLDUMP=900,1400,2000,2600 CLIT=310 SRVT=350
FORCEJOIN_QUIT=0`, servidor `MAPA=4 MAPB=4 NETOPIMPL_TXN=9`, knobs de ABI provados
(`MANIPARG`, `OPSAVEREG`, `DTORGUARD`), mais o caminho de nível que a tentativa
anterior usava errado:
`FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_MODE=gpm_tdm
FORCELEVEL_GAMENAME=seaside_skirmish PYINIT=1`.

## Gate

| item | resultado |
|---|---|
| (a) `grep -c "[hle] UNIMPLEMENTED"` | **0** |
| (b) `ObjectTemplate.create` | **1702** (gate pedia > 4; a rodada de origem tinha 4) |
| (b2) `ObjectTemplate.activeSafe` | 4 |
| (c) PNG em `/tmp/match41/` com md5 novo | **`e4f663df9122903e8215596b3693e8da`** (`frame_1400/2000/2600`), 1280x720, **31.946 cores** |
| census (último) | `[census] present 3480: draws=46 shader=0 ff=46 ui=45 lines=1 rt=0 tris=1112 \| vsc=0 mat=0 \| fx mat=0 vec=0 \| xform V=0 P=0 W=0` |
| host faults | **884** em 3480 presents (0,25/present; baseline desta fase ~591/41 = 14/present) |
| `python/bf2/__init__.py` | `612c22961dcc64fd13ed129175d6c4f7` (intacto) |

Antes desta rodada, nesse diretório, `frame_2000/2600` eram o frame escuro
`1cfe5fed` (11.191 cores). Agora os três frames são o front-end renderizado (31.946
cores) — é o md5 novo exigido pelo gate. **Não é o mundo**: `draws=46` = 45 UI + 1
linha, `xform V=P=W=0` (nenhum `SetTransform` de view/proj), `mat=0`. `tris` foi
1030 → 1112.

## Os 6 imports da 2ª onda

### 1-3. `D3DXCreateSphere` / `D3DXCreateCylinder` / `D3DXCreateBox` → `ID3DXMesh` real
`win32.c` (dispatch), `com.c` (`IF_D3DXMESH`, `mesh_build`, `mesh_clone`),
`d3d9_tables.h` (vtable de 30 slots lida da própria DLL em 0x405950).

Criação (log R7ED41M, 9 linhas `[d3dx] ID3DXMesh`):

```
Sphere(r=1.000, slices=20, stacks=20) -> #1 441 verts x 24 B, 800 faces, fvf=0x212
    VB 0x30012100 (10584 B) IB 0x30012160 (2400 u16)
Cylinder(r1=0 r2=1 len=1, 20, 20)     -> #3 443 verts x 24 B, 840 faces
    VB 0x30012340 (10632 B) IB 0x300123a0
Box(w=1 h=1 d=1)                      -> #5 24 verts x 32 B, 12 faces
    VB 0x30012580 (768 B) IB 0x300125e0 (36 u16)
```

Uso pelo renderer — medido em `MESHDBG=2` (rodada R7ED41K, mesmo binário base):

```
ID3DXMesh #1 CloneMeshFVF(0x660) -> 0
ID3DXMesh #3 CloneMeshFVF(0x660) -> 0
ID3DXMesh #5 CloneMeshFVF(0x660) -> 0
ID3DXMesh #6 GetVertexBuffer -> 0        (clone da caixa)
ID3DXMesh #6 GetIndexBuffer  -> 0
ID3DXMesh #4 GetVertexBuffer -> 0        (clone do cilindro)
ID3DXMesh #4 GetIndexBuffer  -> 0
ID3DXMesh #2 GetVertexBuffer -> 0        (clone da esfera)
ID3DXMesh #2 GetIndexBuffer  -> 0
ID3DXMesh #6 GetNumVertices -> 0x18 (24)    GetNumFaces -> 0x0c (12)
ID3DXMesh #4 GetNumVertices -> 0x1bb (443)  GetNumFaces -> 0x348 (840)
ID3DXMesh #2 GetNumVertices -> 0x1b9 (441)  GetNumFaces -> 0x320 (800)
```

Ou seja: o motor **cria, clona para FVF 0x660 (XYZ), leva o VB e o IB de cada clone e
consulta os contadores** — exatamente o contrato que o card pedia
(`GetNumVertices` > 0 provado: 24/443/441). **O que continua NÃO provado**: um draw
usando esses buffers. Nenhum `LockVertexBuffer` e nenhum `SetStreamSource` com esses
VBs: o renderer monta a geometria do mundo mas não entra em modo 3D (`xform`=0), então
o mesh ainda não virou draw de mundo.

### 4. `D3DXGetShaderVersion`
`win32.c`: devolve o primeiro DWORD do shader (`(v>>8)&0xFF` = modelo; 0 = sem shader).
Medido: `[d3dx] D3DXGetShaderVersion(0x05fe9e1c) -> 0xfffe0300 (model 3) from 0x7007766b`.

### 5. `MSVCR90!_strlwr`
`win32.c`: lowercase in place, devolve o ponteiro (usado pelo Console sobre a linha do
`.con`).

### 6. `MSVCP90 basic_string::insert(pos, const string&)` (+ sobrecargas)
`win32.c` (`bfs_insert`), deliberadamente **fora** de `msvcp_str.c` (hotspot preservado;
o arquivo não foi tocado por este card). Layout MSVC9 `_Myproxy/_Bx/_Mysize/_Myres`
com `_Myres` = elementos-1. A prova de uso é o efeito no Console: **1702
`ObjectTemplate.create`** aplicados nesta rodada.

### Extra da rodada: `MSVCR90!wcstombs_s`
Apareceu quando o cliente passou a ir mais fundo (`from 0x701ef52d`, o relógio/data do
HUD, logo depois dos `vsprintf_s "20261125"/"143855"`). Implementado em `win32_ext.c`
(5 argumentos, locale "C": 1 wchar = 1 byte, `*pReturnValue` conta o terminador) e a
tabela `gen/rdx/impargs.c` traz **7** — `imp_nargs_fix()` em `win32.c` força o 0 de
cdecl (o call site liftado popa os 20 bytes).

## Causas raiz encontradas por medição

1. **`Game::loadLevel` recebia o nome errado.** A tentativa anterior passou
   `FORCELEVEL_GAMENAME="Levels/seaside_skirmish/"` (sz=24) → `al=0`. O engine espera o
   nome do MAPA: `level="seaside_skirmish"` (sz=16) → `al=1`, medido nesta rodada e em
   R359A/R367A/R368A. O default do knob em `win32_ext.c` (com o prefixo
   `Levels/`) é o que enganava, e foi corrigido pelo env.
2. **`SystemTimeToTzSpecificLocalTime` tem `nargs=0`** em `gen/all2/impargs.c` (o
   gerador não lê epílogo de forwarder de KERNEL32). Servido como STUB ele não popava
   os 12 bytes, derrubando o `esp` do chamador a cada chamada — era isso que virava o
   "storm" de dezenas de milhares de faults no caminho do mundo. O handler novo popa 12
   explicitamente.
3. **Handler novo crashando por símbolo inexistente**: `win32_ext.c` acessa argumento
   com `A(c,i)`; `ARG(c,i)` só existe como `static` em `win32.c`, então `ARG` ficou
   indefinido e o `--unresolved-symbols=ignore-all` transformou a chamada num slot
   `.plt.sec` ZERADO (`00 00` = `add %al,(%rax)`) → SIGSEGV `addr=(nil)` no primeiro
   uso. Achado pela `CRTSELFTEST` (selftest novo), não por leitura de código.

## Estado do mundo (o que falta, medido)

- Caminho do CLIENTE (sem `CGLSRV`): estável — 0,25 faults/present, nível carrega
  (`al=1`), 3 primitivas procedurais criadas, clonadas, VBs/IBs entregues e contadores
  consultados. Mas o cliente fica no front-end: `draws=46` (45 UI + 1 linha),
  `xform V/P/W = 0`, `mat=0`.
- Caminho `CGLSRV=1` (rótulo "host" nos scripts do nível): o cliente passa do front-end
  e entra em `renddx9.dll sub_701bf22d` (guest `eip=0x701bfb8a`), chamado de
  `sub_0093ef6e+0x234`; ele anda a memória página a página (`rdi` subindo de 0x1000 em
  0x1000, 199.000 faults em 300 s, `present` parado em 1040). É o próximo defeito a
  matar e ele é do caminho host do nível, não destes imports.

## Arquivos tocados
- `win32_ext.c`: handler `SystemTimeToTzSpecificLocalTime` (pop de 12 + conversão
  UTC→local real), handler `wcstombs_s`, selftests dos dois em `CRTSELFTEST`.
- `win32.c`: só a linha de `imp_nargs_fix()` para `wcstombs_s` (nargs 7 → 0).
- `com.c`: `mesh_call_log()` (trace `MESHDBG=2`) — nenhuma mudança de semântica.
- NÃO tocados neste card: `msvcp_str.c` (hotspot; mtime 12:47 é de outro card),
  `d3d9_tables.h`, `msvcp_args.h`, `python/bf2/__init__.py`.
