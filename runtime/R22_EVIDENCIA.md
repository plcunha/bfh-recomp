# R22 — `_CIlog` inexistente no HLE: o "vetor de 32 MB" era o crescimento de string calculando `1<<22` (64 MB por grow)

Card `t_60be3bc9`. Binário do gate `/tmp/bfh-crt` (md5 `707e07bcf31a422dbd2ac52ee95ad98e`).
**Nota:** o binário da r21 (`439c9754f813f58827323bf5f1ca55df`) foi sobrescrito por
este build — não havia cópia em `/tmp` (`bfh-crt-r20` = `2ac7d1b3…`, intacta). Os
números da r21 usados aqui são os registrados em `R21_EVIDENCIA.md`. Shards experimentais restaurados
(`gen/swf/shard_0000,0010,0012,0013`), `gen/all2/shard_0010.c` md5
`d2457f6388efbc8b42ff19f0c91ecee8` intacto.

## 1. Causa raiz (medida)

`std::string`/`_Vector` do guest cresce com
`capacidade = 1 << (int)(log2(n-1) + 1)`. Esse `log2` é código liftado da própria
SwiffPlayer:

```
sub_70505920(x):                    ; shard_0000.c
    FPUSH((double)x)                ; argumento NA PILHA x87
    call sub_705aa8ee -> IAT 0x7064c7ec (_CIlog)
    return ST(0) / [0x705ea2d0]     ; / ln(2) = log2
```

`_CIlog` (MSVCR90) **não existia no HLE**: `[hle] UNIMPLEMENTED MSVCR90.dll!_CIlog
(first call, from 0x7050be9d, frame 0)`. O import devolvia ST(0) intacto, então
`log2(15)` virava `15 / 0.693 = 21.6`, `+1 = 22.6`, `(int)22`, `1<<22 = 0x400000`.

Medido com `bfh_seq` em `sub_70578113` (alocador do grow), antes da correção:

```
[seq] 71400000      ; capacidade pedida  = 0x400000  (4 Mi)
[seq] 72000010      ; n (tamanho real)   = 0x10      (16 bytes)
```

`(capacidade << 4) + 8` = **0x04000008 = 64 MB** — exatamente o `BIG alloc 67108872`
da r21, para uma string de **16 bytes**. O segundo e terceiro grows pedem
`0x02000004`/`0x03800004` de conteúdo e o quarto `0x07000008` = 112 MB: é o mesmo
`1<<k` errado repetido até o `arena exhausted`.

Depois de implementar `_CIlog` (e a família `_CI*` + `floor`/`ceil`/…: argumento e
resultado em ST(0) para `_CI*`, `double` na pilha e resultado em ST(0) para os
outros — `math_call()` em `win32_ext.c`):

```
[seq] 71000010      ; capacidade = 0x10  (16)  <- correto
[seq] 6200000f      ; cap do objeto = 0x0f
```

## 2. O `.dfm` é um SWF cifrado — e o guest decifra (não é hipótese de container)

`mainMenu_west.dfm` e `endOfRound_west.dfm` (no disco **e** dentro de
`mods/bfheroes/Menu_server.zip`) são SWF v7 com XOR de chave fixa de 4 bytes
`0B AD F0 0D`, aplicada por posição:

| arquivo | tamanho | header cru | header decifrado | length do header |
|---|---|---|---|---|
| mainMenu_west.dfm | 1.135.645 | `4d fa a3 0a 16 f9 e1 0d` | `FWS 07` | 1.135.645 ✅ |
| endOfRound_west.dfm | 392.589 | `4d fa a3 0a 86 50 f5 0d` | `FWS 07` | 392.589 ✅ |

Header decifrado: 1024×768 (twips 0,20480,0,15360), 60 fps, 106 frames. A tabela
de tags fecha em 3.578 tags (DefineButton 2252, DefineSprite 570, FontInfo2 296,
Shape3 221, ShowFrame 106, DefineFont2 15, DoAction 14) e termina no End tag em
1.135.643.

O decriptador é código liftado, **e roda**: `sub_7051000c` (shard_0013), chave em
`.rdata` RVA `0xeb5fc` = `0x705eb5fc`, loop `dst[i] ^= key[(pos+i) % 4]`. Probes
`bfh_cnt` em `sub_7051000c`:

```
a500 (tamanho)  : 4, 4, então 1 byte por chamada
a502 (1º dword depois do read, antes do XOR): 0aa3fa4d  (= 4d fa a3 0a do disco)
a506 (posição)  : 0, 4, 8, ... 0xdf8f9  — avança monotonicamente
```

Ou seja: a hipótese 1 do card (container/dado não decodificado) está **refutada**:
o `LoadMovie` recebe bytes cifrados, o próprio SwiffPlayer decifra byte a byte pelo
stream e o parser vê `FWS`.

## 3. O laço de string/`stricmp` da r21 era sintoma, não causa

`W32LOG` da r21 (615k `append(n,char)`, 231k `_stricmp`) e o `[site]` census desta
rodada mostram o serviço dessa árvore de parsing, não um laço na mesma string: a
posição do stream avança (63.737 bytes em 40 s antes da correção — 1 byte por
`read`, ~200 imports por byte). O que não terminava era o **heap**: cada grow pedia
64 MB, então o parse morria em ~63 KB de arquivo.

## 4. Medição antes/depois (mesmo ponto)

| métrica | r21 | r22 |
|---|---|---|
| `BIG alloc >= 0x04000000` | 4 (3×64 MB + 112 MB) | **0** |
| `arena exhausted` | 1 | **0** |
| bytes do `.dfm` lidos | 2×512 KB | **3 reads = arquivo inteiro** (524288+524288+51302) |
| SwiffPlayer `deinitDll` / `PROCESS_DETACH` | nunca | **acontece** (o caminho do `LoadMovie` completa, o menu faz teardown) |
| linhas do run | 1749 | 1723 |
| nullobj / setctor / `[gs]` / SIGSEGV | 5 / 0 / 0 / 0 | 5 / 0 / 0 / 0 |
| CANNOT OPEN | 26 | 50 (vai mais longe: pede .gsc, etc.) |
| `[missing]` | 3 | 4 (1 novo, ver §5) |
| `CRTSTEST=1` | PASS | PASS (0 failures) |
| `FILETEST=1` | OK | OK |

## 5. Muro seguinte (novo, pós-teardown)

Depois do `DllMain(PROCESS_DETACH)` o run fica preso e aparece **um** `[missing]`
novo:

```
[missing] chamada indireta a 0x004103b2 (dentro do .text, FORA do lift) feita de 0xa8fd75cc
```

`0xa8fd75cc` não é endereço de código (é pilha/garbage): alguém chama um ponteiro
corrompido depois que a SwiffPlayer é descarregada. Amostra de gdb no run novo
mostra o parser ainda trabalhando antes disso
(`sub_7057c019 -> sub_70574e97 -> sub_7056a10e -> sub_7059405e -> sub_7051000c ->
sub_00840b37 -> memcpy`). Card filho criado para este muro.

## 6. Instrumentos que ficam

* `math_call()` (`win32_ext.c`): `_CIlog`, `_CIlog10`, `_CIexp`, `_CIsqrt`,
  `_CIsin/_CIcos/_CItan/_CIasin/_CIacos/_CIatan`, `_CIpow`, `_CIatan2`, `_CIfmod`
  (arg/result em ST(0)) e `floor/ceil/fabs/sqrt/log/log10/exp/sin/cos/tan/atan/pow/atan2/fmod`
  (cdecl, resultado em ST(0)). **É a correção desta rodada.**
* `SITECNT=1` (`win32.c`): censo de call-sites de import por (guest ret addr,
  import) com últimos argumentos; `SITECNT_EVERY`, `SITECNT_RESET`, `SITECNT_STOP`.
  Foi ele que nomeou o laço sem tocar nos shards.
* `MSGROW=1` (`msvcp_str.c`): cada dobra de tamanho de um `std::string` do HLE com
  prefixo do texto e call site.
