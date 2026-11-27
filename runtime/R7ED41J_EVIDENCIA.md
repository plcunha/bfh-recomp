# R7ED41J — BFH mundo 8: a 2ª onda da classe (6 imports) — EVIDÊNCIA

Card `t_7ed88b2a`. Binário `/tmp/bfh-m41` (594.988.016 bytes, build de 14:11).
Rodada de gate: `TAG=R7ED41J`, `BIN=/tmp/bfh-m41`, `MATCH=/tmp/match41`,
`GLDUMP=900,1400,2000,2600,3200`, `CLIT=430`, `SRVT=470`, `FORCEJOIN_QUIT=0`,
`MAPA=4 MAPB=4 NETOPIMPL_TXN=9`, knobs de ABI provados (`MANIPARG`, `OPSAVEREG`,
`DTORGUARD`), mais o caminho de nível que a rodada anterior usou errado:
`FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_MODE=gpm_tdm
FORCELEVEL_GAMENAME=seaside_skirmish PYINIT=1`.

## Gate

| item | resultado |
|---|---|
| (a) `grep -c "[hle] UNIMPLEMENTED"` | **0** |
| (b) `ObjectTemplate.create` | **1702** (gate pedia > 4) |
| (b2) `ObjectTemplate.activeSafe` | 4 |
| (c) PNG em `/tmp/match41/` com md5 novo | **`e4f663df9122903e8215596b3693e8da`** (frame_1400/2000/2600/3200), 1280x720, **31.946 cores** |
| census (último) | `[census] present 6800: draws=46 shader=0 ff=46 ui=45 lines=1 rt=0 tris=1120 \| vsc=0 mat=0 \| fx mat=0 vec=0 \| xform V=0 P=0 W=0` |
| host faults | **1207** em ~6800 presents (0,18/present; baseline da fase ~591/41 = 14/present) |
| `python/bf2/__init__.py` | `612c22961dcc64fd13ed129175d6c4f7` (intacto) |

O PNG novo não é o mundo: é o front-end do jogo renderizado (31.946 cores contra
11.191 do frame escuro `1cfe5fed`), e ele agora se MANTÉM nos frames 2000/2600/3200
(antes esses três eram o frame escuro). `draws` continua 46 = 45 UI + 1 linha; `tris`
subiu de 1030 para 1120. `xform V=P=W=0` = nenhum `SetTransform` de view/proj: o
cliente não entra no modo 3D. O terreno NÃO apareceu.

## Os 6 imports da 2ª onda

### 1-3. `D3DXCreateSphere` / `D3DXCreateCylinder` / `D3DXCreateBox` → `ID3DXMesh` real
`win32.c` (dispatch, `d3dx9_29`) + `com.c` (`IF_D3DXMESH`, `mesh_build`, `mesh_clone`)
+ `d3d9_tables.h` (vtable de 30 slots lida da DLL em 0x405950).
Medido no log desta rodada (9 linhas `[d3dx] ID3DXMesh`, 3 primitivas + 3 clones):

```
D3DXCreateSphere(dev, r=1.000, slices=20, stacks=20) -> ID3DXMesh 0x300120a0
  #1 441 verts x 24 bytes, 800 faces, fvf=0x212, VB 0x30012100 (10584 B) IB 0x30012160 (2400 u16)
  #2 = CloneMeshFVF(#1, opt=0x660, fvf=0x002) -> 441 verts x 12 bytes, 800 faces, VB 0x30012220
D3DXCreateCylinder(r1=0.000 r2=1.000 len=1.000, 20,20) -> 0x300122e0
  #3 443 verts x 24 bytes, 840 faces, VB 0x30012340 (10632 B) IB 0x300123a0
  #4 = CloneMeshFVF(#3, opt=0x660, fvf=0x002) -> 443 verts x 12 bytes, 840 faces
D3DXCreateBox(w=1 h=1 d=1) -> 0x30012520
  #5 24 verts x 32 bytes, 12 faces, VB 0x30012580 (768 B) IB 0x300125e0 (36 u16)
  #6 = CloneMeshFVF(#5, opt=0x660, fvf=0x002) -> 24 verts x 12 bytes, 12 faces
```
Ou seja: os contadores são REAIS (441/443/24 vértices, 800/840/12 faces), o
`GetNumVertices`/`GetNumFaces` responde o valor do objeto, e o `CloneMeshFVF(0x660,
0x002)` que o RendDX9 pede devolve um mesh XYZ com VB/IB próprios — que é o que o
renderer guarda. **O que NÃO se provou**: um draw com esses buffers. O renderer cria
e clona as 3 primitivas, mas não faz `SetStreamSource`/`DrawIndexedPrimitive` com elas
(o `xform` nunca sai de 0), e nenhum `LockVertexBuffer` foi chamado.

### 4. `D3DXGetShaderVersion`
`win32.c`: devolve o primeiro DWORD do shader (`(v>>8)&0xFF` = modelo).
Medido: `[d3dx] D3DXGetShaderVersion(0x05fe9e1c) -> 0xfffe0300 (model 3) from 0x7007766b`.

### 5. `MSVCR90!_strlwr`
`win32.c` (chain de imports MSVCR90): lowercase in place, devolve o ponteiro. Usado
pelo Console sobre a linha de comando do `.con`.

### 6. `MSVCP90 basic_string::insert(pos, const string&)` (e as outras sobrecargas)
`win32.c` (`bfs_insert`), NÃO em `msvcp_str.c` (hotspot preservado — o arquivo não foi
tocado neste card). Layout MSVC9 `_Myproxy/_Bx/_Mysize/_Myres`, `_Myres` = elementos-1.
A prova de uso é o resultado do Console: as linhas do `.con` são montadas e aplicadas —
**1702 `ObjectTemplate.create`** e 4 `ObjectTemplate.activeSafe` nesta rodada (contra
4+4 da rodada que originou o card).

## Causa raiz encontrada por medição (o que travava a rodada anterior)

1. **`Game::loadLevel` recebia o nome errado.** A tentativa anterior passou
   `FORCELEVEL_GAMENAME="Levels/seaside_skirmish/"` (sz=24) e `loadLevel` devolveu
   `al=0`. O engine espera o nome do MAPA: com `level="seaside_skirmish"` (sz=16) o
   retorno é `al=1` — medido nesta rodada e nas R359A/R367A/R368A. O default do knob em
   `win32_ext.c` (`Levels/seaside_skirmish/`) é o que enganava.
2. **`SystemTimeToTzSpecificLocalTime` (o import novo do nível) tem `nargs=0`** em
   `gen/all2/impargs.c` — o gerador não lê epílogo de forwarder de KERNEL32. Sem handler
   ele era servido como STUB e **não popava os 12 bytes**, derrubando o `esp` do
   chamador a cada chamada; era isso que virava o "storm" de milhares de faults no
   caminho do mundo.
3. **O handler novo crashava por um símbolo inexistente**: `win32_ext.c` usa
   `A(c,i)` para acessar argumento; `ARG(c,i)` só existe como `static` em `win32.c`.
   `ARG` ficou indefinido no link e o `--unresolved-symbols=ignore-all` transformou a
   chamada num slot `.plt.sec` ZERADO (bytes `00 00` = `add %al,(%rax)`) → SIGSEGV
   `addr=(nil)` no primeiro uso. Achado pela própria `CRTSELFTEST` (o selftest novo
   `SystemTimeToTzSpecificLocalTime -> ret=1 esp+=12 [2026-11-25 12:30:45.123] OK`).

## Estado do mundo (o que falta, medido)

- Caminho do CLIENTE (sem `CGLSRV`): estável, sem storm (0,18 faults/present), nível
  carrega (`al=1`), 3 primitivas procedurais criadas e clonadas, mas o cliente
  permanece no front-end: `draws=46` (45 UI + 1 linha), `xform V/P/W = 0`.
- Caminho `CGLSRV=1` (rótulo "host" nos scripts do nível): o cliente passa do front-end
  e entra em `renddx9.dll sub_701bf22d` (guest `eip=0x701bfb8a`) chamado de
  `sub_0093ef6e+0x234`, que anda a memória página a página (faults com `rdi` subindo de
  0x1000 em 0x1000) e nunca volta a apresentar — 199.000 faults e `present` parado em
  1040 em 300 s. É o próximo defeito a matar, e ele é do caminho host do nível, não
  destes 6 imports.

## Arquivos tocados
- `win32_ext.c` (só este): handler `SystemTimeToTzSpecificLocalTime` (pop de 12 bytes
  explícito + conversão UTC→local real), selftest `CRTSELFTEST`, e o `[ft2st]` gated.
- NÃO tocados por mim: `msvcp_str.c` (hotspot, mtime 12:47 de outro card), `win32.c`,
  `com.c`, `d3d9_tables.h` (implementação da 1ª tentativa, verificada linha a linha).
