# R21 — D3DXCreateLine implementado: o frame do renderer volta balanceado

Anexo da Rodada 21 (`t_7a51dd2a`). Todos os números abaixo são de runs reais; os
probes são `bfh_cnt` (`BFHCNT=1`) inseridos nos shards e removidos no fecho
(shards restaurados, md5 conferido contra `/tmp/orig_shards/`).

## 1. O que era import inexistente e virou objeto COM

`d3dx9_29.dll!D3DXCreateLine` era **UNIMPLEMENTED**:

```
[hle] UNIMPLEMENTED d3dx9_29.dll!D3DXCreateLine (first call, from 0x701fe993, frame 0)
```

Duas chamadas no boot: `0x701fe98e` (construtor `sub_701fe973`, guarda o objeto em
`[esi+8]`) e `0x7018b631` (init do renderer `sub_7018b1e9`, guarda em
`[renderer+0x5c]`). Depois:

```
[ d3dx] D3DXCreateLine(dev=0x30000840) -> ID3DXLine 0x300022e0 vtbl=0x30002280 slots=20 (pp=0x103fb058)
[ d3dx] D3DXCreateLine(dev=0x30000840) -> ID3DXLine 0x30008030 vtbl=0x30002280 slots=20 (pp=0x10a1168c)
```

`pp=0x10a1168c` = `renderer (0x10a11630) + 0x5c`, exatamente o out-pointer que
ficava com lixo.

### Vtable lida da própria d3dx9_29.dll (não adivinhada)

* `D3DXCreateLine` = RVA `0x2a4d9` (EAT índice 71), `ret 8`, aloca `0x60` bytes,
  ctor em `0x435801` grava a tabela em **RVA `0x1890`**.
* 20 entradas: `0x00` QI, `0x04` AddRef, `0x08` Release, `0x0c` GetDevice,
  `0x10` Begin, `0x14` Draw, `0x18` DrawTransform, `0x1c` SetPattern,
  `0x20` GetPattern, `0x24` SetPatternScale, `0x28` GetPatternScale,
  `0x2c` SetWidth, `0x30` GetWidth, **`0x34` SetAntialias**, `0x38` GetAntialias,
  **`0x3c` SetGLLines**, `0x40` GetGLLines, `0x44` OnLostDevice,
  `0x48` OnResetDevice, `0x4c` helper privado (`ret 4`).
* Conferido no corpo: `0x43367d` (SetAntialias) faz `cmpb $0,0x3c(%esi)` e lê
  `0xc(%ebp)`; `0x4336d6` (SetGLLines) idem — ambos `this + 1 arg` (stdcall).
  Exatamente os dois slots que `sub_7018b1e9` chama com `TRUE`.

Implementação: `M_D3DXLINE` em `d3d9_tables.h`, `IF_D3DXLINE` + `com_d3dxline_new`
+ `line_call` em `com.c`, handler em `win32.c` (`nargs` 2 já estava corrigido).
Slots de desenho são no-op aceitos; Set/Get de width/antialias/GLLines guardam e
devolvem do próprio objeto.

## 2. Medição antes/depois (mesmo ponto, mesmos probes)

| probe | r20 (antes) | r21 (depois) |
|---|---|---|
| `0xa209` esi **antes** de `[[esi+0x14]]->0x10` (`0x4c5457`) | `10a10f80` | `10a10f80` |
| `0xa207` esi **depois** de `sub_7018b1e9` | **`00000000`** | **`10a10f80`** |
| `0xa20d` esi no epílogo de `sub_7018b1e9` | `0` | `10a10f80` |
| `0xa20c` `[renderer+0x5c]` | lixo de heap | `30008030` (vtable `30002280`) |
| `0xa210` `SetAntialias(TRUE)` | (nunca chamado em código) | `0` = S_OK |
| `0xa20a` `[esi+0xc]` (player) antes do LoadMovie | `0` | `10a11190` |
| `0xa100` `Player->LoadMovie` (`0x70504d13`) entra | **nunca** | entra, arg `00d59bf8` |
| `0xa101`/`0xa20b` 4 primeiros bytes do nome | — | `6e69616d` = `"main"` |

Conclusão: **o esp do frame volta balanceado sozinho** (nada foi tocado no call
site nem no epílogo) e `MainMenuLogic::init` chega ao `LoadMovie` com o player e o
nome corretos. O `mainMenu_west.dfm` é lido do disco (duas leituras de 512 KB,
`READLOG=1`).

## 3. O que ainda segura o Present (muro novo, dentro do SwiffPlayer)

`0xa20e` (retorno do LoadMovie) e `0xa208` (resultado de `sub_004c5728`,
beginRender) **nunca aparecem**: o run de 40 s termina ainda dentro de
`sub_70504d13`. `0xa30f`/`0xa310` (EndFrame `0x700035a3` / Present `0x70003738`)
continuam em **1 hit** (só o boot) — igual à r20.

Assinatura do muro (4 amostras de gdb, `nice -n 19`, 4/4 iguais):

```
sub_705960a5 <- sub_705950e3 <- sub_70595337 <- sub_70574bb4
             <- sub_7057c019 <- sub_70576144 <- sub_70504d13 (LoadMovie)
             <- sub_004c51ac (MainMenuLogic::init) <- sub_004074b4 <- sub_00401078
```

Alocações do heap guest (heap.c), na ordem, depois de cada leitura de 512 KB do
`.dfm`:

```
[heap] BIG alloc 67108872 (0x04000008) ... ret=0x70576551 <- 0x70575898 <- 0x70575b35 <- 0x705103d0
[heap] BIG alloc 67108872 (0x04000008) ... ret=0x70595a54 <- 0x7059515b <- 0x70595727 <- 0x70574c27
[heap] BIG alloc 67108872 (0x04000008) ... ret=0x705795ac <- 0x7057a91c <- 0x70574c33
[heap] BIG alloc 117440520 (0x07000008) ... ret=0x705797a1 <- 0x7057bd1b <- 0x70575725
[heap] arena exhausted at 0x2ec78f90 (+67108872): returning NULL
```

`0x04000008 = 2 × 0x02000004` e `0x07000008 = 2 × 0x03800004`: o helper
`sub_7057652b`/`sub_7057977b` (idênticos) só aloca quando `count*3 > cap*2+2` e
pede `2*count` — ou seja o "vector" em questão já tem 32 MB de conteúdo vindo de
um `.dfm` de 1.135.645 bytes.

`W32LOG=1` (20 s, 3.434.963 chamadas de import) mostra o loop sendo de strings,
não de bytes:

```
835.430  memcpy
800.804  QueryPerformanceCounter
615.458  ?append@?$basic_string@DU...QAEAAV12@ID@Z   (append(n, char))
231.505  _stricmp
177.655  ??1?$basic_string@DU...                     (dtor)
 76.090  ??0?$basic_string@DU...@QAE@ABV01@@Z
 48.944  ?bf_malloc@memory@hfe@dice@@
```

Hipótese para o próximo card: o parser lê um **comprimento** que não corresponde
ao container (`mainMenu_west.dfm` começa `4d fa a3 0a 16 f9 e1 0d ...`, não é
`FWS`/`CWS`, e as duas primeiras leituras vêm de stream de 512 KB): ou o
comprimento vem de dado não decodificado (o `.dfm` do disco é obfuscado; nenhum
passo de decode aparece no log) ou o append recebe um `n` corrompido. O guard do
`msvcp_str.c` (`need > 0x100000` → ignora) impede o runtime de ser a origem do
bloco de 32 MB, mas não impede o loop.

## 4. Gate e regressões (binário desta rodada)

Preenchido na seção `ESTADO.md § Rodada 21`; resumo: `[gs]=0`, 0 SIGSEGV, nenhum
`[missing]` novo, `CRTSTEST=1` PASS, `FILETEST=1` OK, contagens do gate ≥ r20.
