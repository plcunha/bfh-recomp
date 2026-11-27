# Rodada 24 — card `t_95e3ff80`: `D3DXMatrixMultiply` + `qsort` + `D3DXGetImageInfoFromFileInMemory`
(e, na mesma rodada, `D3DXCreateTextureFromFileInMemory`, que era o muro seguinte)

Binário do gate: `/tmp/bfh-crt` md5 `02158dffbbeba71f405ee29ad285d68b`
(r23 = `58a2d99123f85f487a592a0851427c97`, sobrescrito pelo build desta rodada).

Nada de `/root/bfh-recovery` nem `/root/pool/projects/bfh-browser` foi tocado; os
únicos arquivos alterados são `win32.c` (HLE dos imports) e `com.c`
(`com_d3dxtex_from_mem`).

## Gate

```
cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe
exit=124   (TIMEOUT = PASS)
1677 linhas · SIGSEGV 0 · [nullobj] 5 · CANNOT OPEN 50
UNIMPLEMENTED: 45 nomes únicos (r23: 48)  — nenhum novo, 3 fechados + 1 extra
```

Os quatro imports desta rodada **saíram de UNIMPLEMENTED** (diff dos nomes únicos
contra o log de partida):

```
< UNIMPLEMENTED MSVCR90.dll!qsort
< UNIMPLEMENTED d3dx9_29.dll!D3DXMatrixMultiply
< UNIMPLEMENTED d3dx9_29.dll!D3DXCreateTextureFromFileInMemory
```
(`D3DXGetImageInfoFromFileInMemory` já estava implementado para DDS/TGA; ver abaixo
o que faltava nele.)

## 1. `D3DXMatrixMultiply` (de `0x7018ae1d`) + a família toda

`win32.c`: `dxm_hle()` cobre `Multiply`, `Identity`, `Transpose`, `Translation`,
`Scaling`, `RotationX/Y/Z`, `PerspectiveFovLH`, `PerspectiveLH`, `OrthoLH`,
`OrthoOffCenterLH`, `LookAtLH`, `Inverse` (Gauss-Jordan). `nargs` confirmado por
chamada real (o epílogo do import está atrás de um thunk; o que importa é que o
`esp` fecha): `Multiply` 3, `Identity` 1, `RotationX/Y` 2, `PerspectiveLH` 6 —
todos entram na tabela de correção do `win32_init`, e as entradas já existentes
(`Transpose` 2, `Scaling`/`Translation` 4, `RotationZ` 2, `LookAtLH` 4,
`OrthoLH` 5, `OrthoOffCenterLH` 7, `PerspectiveFovLH` 5, `Inverse` 3) ficam como
estavam. `out` (primeiro arg, também em `eax`) é sempre o valor de retorno; com
`out` sobreposto a `a`/`b` as duas entradas são lidas antes da escrita.

Prova de que roda e de que está no caminho do desenho (grep do gate):

```
[d3dx] D3DXMatrixMultiply(out=0x05feec14, a=0x10a1187c, b=0x10a1183c) from 0x7018ae1d
[d3dx] D3DXMatrixMultiply(out=0x05feeb58, a=0x05feebd8, b=0x10a1187c) from 0x7018a5b6
[d3dx] D3DXMatrixMultiply(out=0x05feeb98, a=0x05feebd8, b=0x10a1183c) from 0x7018a5d8
... (6 primeiras, log limitado)
```
`0x7018ae1d` é o call site que o card nomeia; `0x7018a5b6`/`0x7018a5d8` são o
laço que compõe as matrizes de mundo por objeto — ou seja, a pilha de matrizes
do renderer passou a existir.

Semântica conferida fora do emulador (`mmtest.c`, mesma fórmula): 2000 produtos
aleatórios **bit-exatos** contra a referência em `double`, 400 produtos por
identidade exatos, e a convenção row-major (translação na linha 3, `T*R` aplica
`R` antes de `T`) confirmada.

## 2. `MSVCR90!qsort` (de `0x7059baf3`, dentro do SwiffPlayer)

`qsort`/`qsort_s` em `win32.c` (`qsort_hle`). O comparador é **código guest**:
cada comparação é um `call_guest` (mesmo mecânico do `_initterm`), que salva e
restaura o `*CPU` inteiro — a lição do bail do genexec (não só `esp`: todo o
arquivo de registradores). Os elementos vivem contíguos dentro de `g_mem`, então
o array entregue ao `qsort` do host **é** o buffer guest (sem cópia, e o que o
comparador escreve é o que o guest vê). Contexto empilhado (8 níveis) para
`sorts` aninhados; `__cdecl`, então `nargs=0` (o call site guest já limpa).

```
[msvcrt] qsort(base=0x12edb1a0, n=96, size=28, compar=0x7059b41f) -> sorted, 346 guest comparisons
[msvcrt] qsort(base=0x12edb1a0, n=34, size=28, compar=0x7059b41f) -> sorted, 83 guest comparisons
[msvcrt] qsort(base=0x12edb520, n=2, size=28, compar=0x7059b41f) -> sorted, 1 guest comparisons
[msvcrt] qsort(base=0x12edbe70, n=2, size=28, compar=0x7059b494) -> sorted, 1 guest comparisons
```
346 comparações para 96 elementos é o perfil de um sort real (n·log₂n ≈ 630 no
pior caso, ~350 no caso médio com mediana-de-3 do glibc), e o `LoadMovie`
atravessa a chamada (a r23 parava exatamente nela).

## 3. `D3DXGetImageInfoFromFileInMemory` — o que ainda faltava

O handler já existia para **DDS** e **TGA**, mas três blobs seguiam como
`-> unrecognised header`. Medido, os três não eram DDS nem TGA:

| bytes | arquivo | header |
|---|---|---|
| 1048704 | `Menu/HUD/Texture/Ingame/Minimap/map_CombatArea32.dds` | DDS válido (`512x512`) |
| 4461 | `Menu/External/FlashMenu/images/panels/01_fgTabWide.png` | PNG `507x52` RGBA |
| 85955 | `.../panels/08_bgPopup_blue.png` | PNG `470x354` RGBA |

Duas causas distintas:

1. **O guard era `mem_is_committed(src + len - 1)`** — o blob de 1 MB vem do VFS
   de packs com a última página não presente, e o DDS era rejeitado como
   "unrecognised". Agora só o **header** precisa estar commitado (e o DDS exige
   `0x80`/`+0x6c`).
2. **PNG não existia no parser.** O menu do Flash entrega os 484 `.png` de
   `Menu/External/FlashMenu/images` por este import. Implementado o IHDR
   (width/height big-endian em +16/+20, bit depth +24, colour type +25 →
   RGBA=A8R8G8B8, RGB=X8R8G8B8, GA=A8L8, paleta=A8R8G8B8, cinza=L8), e junto o
   **JPEG** (varredura de marcadores até o primeiro `SOFn`: altura +5, largura +7,
   componentes +9 — os dois blobs de 97358/55513 bytes são JFIF).

O parser foi extraído para `d3dx_img_info()`, um só para os dois imports. Header
que não casa continua devolvendo `D3DXERR_INVALIDDATA` e agora imprime os
primeiros 8 bytes + flags de commit (diagnóstico, não adivinhação).

```
[d3dx] D3DXGetImageInfoFromFileInMemory(1048704 bytes) -> 512x512 ... [dds]
[d3dx] D3DXGetImageInfoFromFileInMemory(1256679 bytes) -> 1024x768 ... [png]
[d3dx] D3DXGetImageInfoFromFileInMemory(4461 bytes)    -> 507x52   ... [png]
[d3dx] D3DXGetImageInfoFromFileInMemory(85955 bytes)   -> 470x354  ... [png]
[d3dx] D3DXGetImageInfoFromFileInMemory(97358 bytes)   -> 500x350  ... [jpg]
```

## 4. O muro que apareceu em seguida: `D3DXCreateTextureFromFileInMemory`

Com o info correto, o renderer passou a pedir a **textura** (call site
`0x701e4b90`) — e esse import também não existia; devolvia `S_OK` com
`*ppTexture` intocado, então o renderer seguia com um objeto lixo e **nunca
chegava a `SetTexture`**. Implementado: `com_d3dxtex_from_mem()` em `com.c` cria
o mesmo `IF_TEX` que o `CreateTexture` do D3D9 (obj+4 w, +8 h, +20 fmt, +24
levels, +28 id do backend), com upload do nível 0 quando o blob é DDS e o backend
existe; PNG/JPG/TGA ficam com a geometria certa e o log diz explicitamente
`(pixels not decoded)` — não finjo upload que não aconteceu. `nargs` = 4.

```
[d3dx] D3DXCreateTextureFromFileInMemory(dev=0x30000840, 1256679 bytes) -> IDirect3DTexture9 0x30008390 1024x768 levels=1 fmt=0x16 [png]
[d3dx] D3DXCreateTextureFromFileInMemory(dev=0x30000840, 88014 bytes)   -> IDirect3DTexture9 0x30008450 300x250  levels=1 fmt=0x15 [png]
[d3dx] D3DXCreateTextureFromFileInMemory(dev=0x30000840, 97358 bytes)   -> IDirect3DTexture9 0x30008510 500x350  levels=1 fmt=0x16 [jpg]
...
```
**38 texturas do menu criadas** no run (contagem do log).

## 5. Estado do desenho — a hipótese, respondida

`SetTexture`/`BeginPass`/`DrawPrimitive` **continuam em zero** (só as duas
chamadas de boot já existentes: `[draw-name] "DrawPrimitiveUP"` e
`"DrawPrimitive"`). Ou seja: a hipótese "sem matriz e sem textura o renderer não
desenha" estava **meio certa** — as duas coisas agora existem (as matrizes são
multiplicadas no laço de objetos, 38 texturas válidas criadas), mas o frontend
ainda não submete geometria. O que falta não é mais D3DX: é o **avanço do filme**
(`MemoryDll!?nextVisualFrame@…` é stub, 1×/frame) e a vizinhança CRT do
SwiffPlayer que ainda aparece UNIMPLEMENTED no mesmo caminho:
`_vsnprintf`, `mbstowcs`, `ldiv`, `_localtime64`, `?push_back@?$basic_string@G…`,
`?resize@?$basic_string@G…`.
