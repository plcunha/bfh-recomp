# R28 — `D3DXCreateFontA` real + buracos de CRT do RendDX9 (e o muro seguinte MEDIDO)

Card `t_7966fed3` (BFH frontend). Binário do gate: `/tmp/bfh-crt` md5
`3cbf1f2a64b135d4e2b68f1e4e629154` (r27: `d24e9f175fa60a73648ba3865f77416e`).
Gate: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe`
(log `/root/bfh-work/bfh-runtime/gate_r28.log`).

## Resumo

Os cinco buracos do card **fecharam e foram provados por execução**:

| import | o que faz agora | prova |
|---|---|---|
| `d3dx9_29!D3DXCreateFontA` (12 args) | cria um `ID3DXFont` real (vtable de 18 slots **medida** no d3dx9_29) | 8 objetos no gate + `FONTSELFTEST=1` (6 asserções, ESP por slot) |
| `MSVCR90!atoi` / `atol` | conversão de verdade | `CRTSELFTEST=1` (4 asserções) |
| `MSVCR90!srand` / `rand` | LCG do MSVC, resposta 0..0x7fff | `CRTSELFTEST=1` (seed 1 → 41, 1000 amostras) |
| `MSVCR90!sscanf_s` | parser de formato (`d i u x X o f e g c s %%`, `*`, largura, tamanho `_s`) | lê o descritor de fonte do jogo **no gate** (abaixo) |

**E o muro real do "menu constrói a UI e não submete geometria" não era a fonte.**
Cada frame o front end lança **dois `std::runtime_error`** — de
`CryptAcquireContextA` (0x4b6a08 → throw 0x4b6a91) e de `CryptGenRandom`
(0x4b6aed → throw 0x4b6b76) — ambos **UNIMPLEMENTED**, e o frame morre ali antes
de qualquer submissão. Medido: **2 482 exceções = 2 × 1 241 frames** no gate de
240 s, e no run de 1 200 s o **heap guest esgota** (`0x2effff80`, ~754 MB) depois
de ~2 235 frames: **~337 KB vazados por frame**. Detalhe na §5 e no card filho.

## 1. `D3DXCreateFontA` — a vtable não foi inventada

`RendDX9` chama `D3DXCreateFontA` em `0x10209c59` (o gate reporta a volta em
`0x70209c5e`), com o descritor montado em `0x101f16ff`, e guarda `*ppFont` no
mapa do FontManager (`0x1020a256`). A chamada, lida do binário real:

```
10209c44  push edx(=&ppFont)  10209c48 push ecx(face)   10209c49 push ebx(0=PitchAndFamily)
10209c4a  push 4(Quality)     10209c4c push 4(OutPrec)   10209c4e push ebx(CharSet)
10209c4f  push [ebp-0x2c](It.) 10209c52 push ebx(MipLevels) 10209c53 push edi(Weight)
10209c54  push ebx(Width)     10209c55 push [ebp-0x38](Height) 10209c58 push eax(device)
10209c59  call 0x10217048
```

Isto é a ordem de `D3DXCreateFontA(pDevice, Height, Width, Weight, MipLevels,
Italic, CharSet, OutputPrecision, Quality, PitchAndFamily, pFaceName, ppFont)`,
que é o `{"D3DXCreateFontA",12}` que já estava em `win32.c`.

**Layout e argumentos do `ID3DXFont` foram medidos no `d3dx9_29.dll`, não
copiados de memória:**

- `D3DXCreateFontA` = export 65 (RVA 0x2a56f) → alloc em 0x42a361 (0x584 bytes) →
  ctor `0x42e435`, que faz `mov [eax],0x401650`.
- Em `0x401650` há **exatamente 18 ponteiros de código**, seguidos de strings
  (`"ScreenToSprite…"`) — o fim da tabela é dado, não adivinhado.
- O `ret N` do corpo de cada slot dá o número de argumentos stdcall (com `this`):

```
slot 0 QueryInterface ret 0xc (3) | 1 AddRef 4 | 2 Release 4 | 3 GetDevice 8 (2)
 4 GetDescA 8 | 5 GetDescW 8 | 6 GetTextMetricsA 8 | 7 GetTextMetricsW 8 | 8 GetDC 4 (1)
 9 GetGlyphData 0x14 (5) | 10 PreloadCharacters 0xc | 11 PreloadGlyphs 0xc
12 PreloadTextA 0xc | 13 PreloadTextW 0xc | 14 DrawTextA 0x1c (7) | 15 DrawTextW 0x1c
16 OnLostDevice 4 | 17 OnResetDevice 4
```

(O `GetDevice` de verdade, `0x4e766c`, confirma: `[ebp+0xc]` é `ppDevice`,
`[ebp+8]+8` é o device, `ret 8`.) Tudo isso virou `M_D3DXFONT` em
`d3d9_tables.h` com o comentário da medição.

O objeto (`com.c`, `IF_D3DXFONT`, extra 0x54) guarda a descrição: device, Height
(INT, negativo = altura de célula), Width, Weight, MipLevels, Italic, CharSet,
OutputPrecision, Quality, PitchAndFamily, FaceName[32], e o atlas de glifos
(construído no primeiro `GetGlyphData`, uma `IF_TEX` 256×256 A8R8G8B8 de
verdade). `GetDescA/GetDescW` devolvem a descrição, `GetTextMetricsA/W` derivam
de `|Height|` (`tmHeight`, `tmAscent=4/5`, `tmAveCharWidth=Width?Width:Height/2`),
`GetGlyphData` devolve atlas + black box + cell inc, `DrawTextA/W` **medem** o
texto e escrevem o `DT_CALCRECT`. Nenhum deles submete geometria — isso é o
caminho de submissão, não o objeto.

No gate nascem **8 fontes**, simétricas (duas faces × dois tamanhos × 2 pedidos):

```
2 h=20 "Century Gothic"   2 h=15 "Century Gothic"
2 h=20 "Arial"            2 h=15 "Arial"          (todas wt=700, op=4, q=4)
[d3dx] D3DXCreateFontA(dev=0x30000840, ... "Century Gothic") -> ID3DXFont 0x300041f0 vtbl=0x30004190 slots=18
```

## 2. CRT do RendDX9 — e a prova está no log do jogo

`win32.c` ganhou `crt_atoi`, `crt_rand` (LCG `seed*214013+2531011`,
`(seed>>16)&0x7fff`, que é o que o call site precisa: ele faz `cdq; idiv 100`) e
`crt_sscanf_s`. Os quatro já tinham `nargs=0` (regra `MSVCR90 = __cdecl`, r27),
então nada é popado aqui.

`sscanf_s` é o que **destrava o descritor de fonte**: o `.dif`/`.fnt` do BFH é
lido com `sscanf_s(linha, "Texture = %s", buf, 0x100)`, `"TextureWidth = %d"`,
`"BetweenWidth = %d"`, `"AlphaTest = %d"`, `"AlphaBlend = %d"` e uma linha por
glifo com `"%c %f %f %f"`. O gate mostra o arquivo real sendo interpretado:

```
[crt] sscanf_s("Texture = Fonts/BF1942\r", "Texture = %s") -> 1
[crt] sscanf_s("TextureWidth = 128\r", "TextureWidth = %d") -> 1
[crt] sscanf_s("TextureHeight = 128\r", ...) -> 1
[crt] sscanf_s("BetweenWidth = 1\r", ...) -> 1
[crt] sscanf_s("SpaceWidth = 1\r", ...) -> 1
[crt] sscanf_s("Height = 11\r", "Height = %d") -> 1
[crt] sscanf_s("AlphaTest = 0\r", ...) -> 1
[crt] sscanf_s("AlphaBlend = 1\r", ...) -> 1
[crt] sscanf_s("! 0 0 1\r", "%c %f %f %f") -> 4      (e um por glifo até '~')
```

(`%c` consome o argumento de tamanho do `_s`, por isso a linha de 4 campos
funciona com 5 argumentos na pilha.)

## 3. Prova por execução: `CRTSELFTEST=1` / `FONTSELFTEST=1`

Os dois selftests entram em `win32_init` (o de fonte **depois de `com_init`**,
que é onde as vtables passam a existir) e chamam as mesmas funções que o guest
chama. Saída real (binário do gate):

```
[crtsel] atoi("   -42xyz") -> -42  OK
[crtsel] atoi("512") -> 512  OK
[crtsel] atoi("") -> 0  OK
[crtsel] atoi("  +7") -> 7  OK
[crtsel] rand() seed=1 -> 41, 1000 in range  OK
[crtsel] sscanf_s("Texture = %s") -> 1 "Fonts/BF1942"  OK
[crtsel] sscanf_s("TextureWidth = %d") -> 1 128  OK
[crtsel] sscanf_s("%c %f %f %f") -> 4 '!' 1 2 3  OK
[crtsel] sscanf_s("%s", cap 4) -> 1 "abc"  OK
[crtsel] font-path CRT: PASS (0 failures)

[fontsel] D3DXCreateFontA(h=20) -> 0x3000... vtbl=... slots=18  OK
[fontsel] GetDevice -> *pp=0x30000840 esp+=12  OK
[fontsel] GetDescA -> h=20 wt=700 face="Century Gothic"  OK
[fontsel] GetTextMetricsA -> tmHeight=20 ascent=16 ave=10  OK
[fontsel] GetGlyphData -> tex=0x30000130 box=20x20 cell=10 esp+=24  OK
[fontsel] DrawTextA("AB\nCDE", -1, DT_CALCRECT) -> ret=40 rect=(10,5,40,45) esp+=32  OK
[fontsel] OnResetDevice -> ret=0 esp+=8  OK
[fontsel] PASS (0 failures)
```

O `esp+=` de cada linha é `4*nargs` da tabela medida: é a mesma classe de erro
que a r27 pagou caro para achar nas tabelas de import (12 = 4+2 args,
24 = 4+5, 32 = 4+7, 8 = 4+1). Um `DrawTextA` com contagem errada aparece aqui
antes de aparecer no jogo.

**Bug que o próprio selftest pegou:** a primeira versão usava `NEL(t)` dentro de
`win32.c`, mas `NEL` só existe em `com.c` — virou chamada implícita a símbolo
inexistente e, com `--unresolved-symbols=ignore-all`, um call para slot `.plt`
**zerado** (SIGSEGV com eip=0). Trocado por `sizeof t / sizeof t[0]`; nota no
código para não repetir.

## 4. Gate: o que mudou nos números

| | r27 | **r28** |
|---|---|---|
| exit / SIGSEGV | 124 / 0 | **124 / 0** |
| linhas | 358 521 | **345 344** |
| UNIMPLEMENTED (nomes únicos) | 45 | **40** |
| `[setctor] sub_00685756` | 1 288 | **1 240** |
| texturas (`IDirect3DTexture9`) | 38 | **38** |
| `[font]` (métodos chamados na fonte) | — | **0** |
| `[SetTexture]` / `[draw]` (diagnóstico) | 0 / 0 | **0 / 0** |
| `[draw-name]` (chamada de `Draw*`) | 2 | **2** (as duas do boot) |
| `[nullobj]` / `[missing]` / CANNOT OPEN | 5 / 3 / 50 | **5 / 3 / 50** |
| `_CxxThrowException` | — | **2 482** (2 × 1 241 frames) |

O diff dos nomes UNIMPLEMENTED é exatamente o que o card pedia:

```
< MSVCR90.dll!atoi      < MSVCR90.dll!rand       < MSVCR90.dll!srand
< MSVCR90.dll!sscanf_s  < d3dx9_29.dll!D3DXCreateFontA
```

**Nada além disso mudou** — e é honesto dizer: dentro da janela do gate o
renderer **cria** as 8 fontes e **não chama nenhum método** delas (`[font]` = 0).
A fonte é pré-requisito, não o gatilho do desenho.

Correção de leitura que fica registrada: `[draw]`/`[SetTexture]` são
**diagnósticos condicionais** (só imprimem em caso anômalo / com vertex buffer
ligado). O contador de verdade (`g_draw`) não aparece porque o relatório de saída
não roda (o gate morre por timeout). O `[draw-name]` mostra que o caminho de
`Draw*` **existe** e foi exercitado 2× no boot, sem stream source.

## 5. O muro seguinte, medido: `Crypt*` → `std::runtime_error` por frame

O loop do front end **não é progresso linear** (a leitura da r27 dizia isso
porque o `this` do `[setctor]` cresce): cada iteração formata **o mesmo conjunto
de 1 489 chaves** de localização (`metsc_1_8` … `tv5`, `mid0..2`, `m0c0..5`) e
constrói um objeto novo — 1 241 iterações em 240 s, ~5/s.

A cada iteração, duas exceções (2 482 = 2 × 1 241), com `info=0x00fdf3a0`:

```
[cxx] exception ctor(void) this=0xa8fd48e0 msg=0x00000000
[cxx] _CxxThrowException(obj=0x05fed3ec info=0x00fdf3a0) from 0x004b6a91
[heap] arena exhausted at 0x2effff80  (run de 1 200 s, ~2 235 frames)
```

- `0x00fdf3a0` é a `ThrowInfo` de **`std::runtime_error`** (CatchableTypeArray
  com `.?AVruntime_error@std@@`), e os dois sítios de throw são os dois únicos
  caminhos que constroem essa mensagem:

```
0x4b6a08  call [0x12b9074] = ADVAPI32!CryptAcquireContextA(..., &this->+4)
0x4b6a0e  test eax,eax ; jne 0x4b6a91        ; sucesso -> segue
          ... ostringstream << "Failed to acquire cryptographic context (err code: " << GetLastError() << ")"
0x4b6a8c  call _CxxThrowException(info=0x00fdf3a0)   ; <-- 0x4b6a91 é a volta

0x4b6aed  call [0x12b9078] = ADVAPI32!CryptGenRandom(hProv, len, buf)
0x4b6af3  test eax,eax ; jne 0x4b6b76
          ... "System failed to generate random data (err code: " << GetLastError()
0x4b6b71  call _CxxThrowException(info=0x00fdf3a0)   ; <-- 0x4b6b76 é a volta
```

(As mensagens estão em `.rdata` `0xd5646c` e `0xd564a0`; os nomes dos imports
saíram do IAT do próprio exe: `0x12b9074`→`CryptAcquireContextA`,
`0x12b9078`→`CryptGenRandom`.)

Ou seja: **o frame nunca chega na submissão porque o passo de entropia falha.**
`CryptAcquireContextA`/`CryptGenRandom`/`CryptReleaseContext` estão na lista de
UNIMPLEMENTED desde antes e não estavam no caminho *do desenho*, mas estão no
caminho *do frame*. Cada exceção também deixa objetos para trás: o heap guest
(768 MB) esgota depois de ~2 235 frames (~337 KB/frame de vazamento), o que
explica o log de 1 200 s terminar em `arena exhausted`.

Isso virou **card filho** (ADVAPI32 `Crypt*` + o vazamento por frame). Não foi
consertado aqui para não invadir o escopo do card C (`t_8021cd65`) nem duplicar
trabalho de outro writer.

## 6. Ferramentas desta rodada

- `CRTSELFTEST=1` (agora também roda `win32_crt_selftest`: atoi/rand/sscanf_s).
- `FONTSELFTEST=1` — chama o `ID3DXFont` pelo **mesmo** `com_call` que o
  `call [vtbl+0x38]` do guest alcança e confere valor + `esp` por slot.
- `[font] DrawTextA …` (log de até 120 chamadas + 1 a cada 500) para quando o
  renderer começar a desenhar texto.
- `[d3dx] D3DXCreateFontA(...)` com device, altura, peso, face e vtable.

## 7. Arquivos tocados

| arquivo | mudança |
|---|---|
| `d3d9_tables.h` | `M_D3DXFONT` (18 slots) com a medição no comentário |
| `com.c` | `IF_D3DXFONT` + `com_d3dxfont_new` + `font_call` + `com_font_selftest` |
| `win32.c` | `D3DXCreateFontA` HLE; `crt_atoi`/`crt_rand`/`crt_sscanf_s` + dispatch; `win32_crt_selftest`; triggers dos dois selftests |

Nada em `gen/` foi tocado. `nice -n 19` em todos os builds. 1 writer.
