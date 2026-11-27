# R71 — `MSVCR90!strncpy_s` implementado no `win32.c`: as 3 cópias do montador de connect acontecem e o pacote leva dado real em vez de lixo de pilha

Binário: `/tmp/bfh-f3d` == `/tmp/bfh-crt`, **md5 `72fd91d2fcd75fea1a4a24a79a7d4c62`**, 594 499 480 B
(R70 era `2e45b45072bb877de765ad1c76a1ad14`, 594 495 248 B; backup do R70 em `/tmp/bfh-crt.r70`).
`python/bf2/__init__.py` md5 **`612c22961dcc64fd13ed129175d6c4f7`** (congelado, intacto).
Arquivos tocados: **`win32.c`** (`63fbecbd…` → `84498c90…`), **`win32_ext.c`** (`d1dbb79e…` →
`4e16e3fa…`). Novos: `R71_check.py`, `R71_strncpy_selftest.log`, `R71_base_bare.log`,
`R71_base_bare2.log`, `R71_art/` (logs + datagramas + pcap + decode + checks).

Card: **t_29368737** (achado do R70 / card t_f2c3a270).

---

## 0. Resposta curta

O import estava **sem handler no `win32.c`** e caía no no-op do segundo round
(`win32_ext.c`: `strcat_s || strncpy_s -> return 0`): "sucesso" sem copiar nada. Agora
`MSVCR90.dll!strncpy_s` (medido: **idx=341, nargs=0**, `__cdecl`) entra no handler novo e as
**três** cópias do montador `0x82b82f` acontecem de verdade:

| campo do pacote | bits | antes (R70) | agora (R71) |
|---|---|---|---|
| `strncpy_s #1` (4 B) | 77..108 | `87 48 00 02` (lixo) | **`87 48 00 00`** — `dst[0]=0` copiado |
| `strncpy_s #2` (32 B) | 109..364 | `e0 ea fe 05 …` (lixo) | **`00 ea fe 05 …`** — `dst[0]=0` copiado |
| `strncpy_s #3` (32 B) | 365..620 | `8c ec fe 05 …` (lixo) | **`6d 6f 64 73 2f 62 66 68 65 72 6f 65 73 00` = `"mods/bfheroes"`** |

O handshake continua fechando (`connect` eax=0, tipo 4 devolvendo o sid) e o baseline com knobs
OFF está idêntico.

**Desvio declarado (o critério do card supõe 00 nos DOIS blocos de 32 B, e isso está errado):**
a terceira cópia **não** tem `arg2`/`arg3` como fonte — a fonte é a string das settings
(`"mods/bfheroes"`, `0x1003f38c`), como o próprio R70 §2 registra ("o caminho das settings …
só alimenta o *terceiro* bloco"). Logo o terceiro bloco tem de começar em `6d` (`'m'`), não em
`00`. Forçar `00` ali exigiria **não copiar**, ou seja, reintroduzir exatamente o bug do card.
A medição abaixo prova fonte e destino de cada uma das três chamadas.

---

## 1. O que foi implementado (`win32.c`)

`errno_t strncpy_s(char *dst, size_t dstsz, const char *src, size_t count)` com a semântica MSVC,
em `crt_strncpy_s()` (junto dos outros preenchedores de CRT, antes do `win32_call`), e o ramo
`else if (!strcmp(n,"strncpy_s"))` na cadeia de string/memory, ao lado do `strncpy`:

* `dst == NULL || dstsz == 0` → `EINVAL` (22), **nada é escrito**;
* `src == NULL` → `dst[0] = 0`, `EINVAL` (comportamento MSVC);
* `count == (size_t)-1` (`_TRUNCATE`) → copia até `dstsz-1` e termina com NUL, retorna 0;
* senão `copied = min(strlen(src), count)`; `copied >= dstsz` → `dst[0] = 0`, `ERANGE` (34),
  **nunca cópia parcial**; caso contrário `dst[copied] = 0` e retorno 0.

Detalhes que importam nesta árvore:

* o destino é `mem_commit`ado como todas as outras entradas (o HLE escreve em pilha/frame do guest);
* a varredura da fonte **não passa** de `count`/**`dstsz`** bytes (passar de `dstsz` já é ERANGE) e
  **para em memória não commitada** em vez de faultar — string que atravessa página não mapeada
  responde `EINVAL` com `dst[0]=0`, em vez de virar um SIGSEGV no host;
* `STRNCPYDBG=1` (knob OFF por padrão) loga cada chamada com `import idx`, `dst/dstsz/src/count`,
  retorno, os 8 primeiros bytes do destino e o site que chamou.

No `win32_ext.c`, o nome `strncpy_s` **saiu** do no-op:

```c
-    else if (!strcmp(n,"strcat_s")||!strcmp(n,"strncpy_s")){ r = 0; }
+    /* `strncpy_s` is NOT here on purpose: … (card t_29368737) */
+    else if (!strcmp(n,"strcat_s")){ r = 0; }
```

Depois de um no-op que devolve 0, "sucesso" passa a significar cópia. (`strcat_s` continua no-op
lá; **não** foi medido nenhum call-site dele no boot — fica registrado como pendência conhecida da
mesma família, sem card porque não há medição que sustente um.)

---

## 2. Verificação 1 — com `NCMSG=1`, o pacote de 78 B (duas rodadas, sid 0x5A e 0x77)

```
NCMSG=1 STRNCPYDBG=1 bash R70_reply.sh      (LOG=/tmp/R71_ncmsg.log)
```

As três chamadas do montador, medidas (as três com `idx=341`, todas retornando 0):

```
[strncpy_s] import idx=341 dst=0x05feea9c dstsz=32 src=0x05feec90 count=32 -> 0 dst: 00 ea fe 05 b0 56 b8 10 (from 0x0082b869)
[strncpy_s] import idx=341 dst=0x05feea94 dstsz=4  src=0x05feebac count=4  -> 0 dst: 00 00 48 87             (from 0x0082b888)
[strncpy_s] import idx=341 dst=0x05feeabc dstsz=32 src=0x1003f38c count=32 -> 0 dst: 6d 6f 64 73 2f 62 66 68 (from 0x0082b8df)
```

* `0x05feea9c` = `ebp-0x50` (bloco1) ← `0x05feec90` = dados inline do `arg2` (std::string **vazia**:
  o primeiro byte é `00`, por isso o resultado é só `dst[0]=0` e o resto do local permanece);
* `0x05feea94` = `ebp-0x58` (o campo de 4 B) ← `0x05feebac` = dados do `arg3` (também vazia → um `00`);
* `0x05feeabc` = `ebp-0x30` (bloco2) ← `0x1003f38c` = **`"mods/bfheroes"`** (o caminho das settings,
  arena `0x10000000+`, 13 caracteres + NUL = 14 bytes copiados).

Decodificação do datagrama que o bridge realmente mandou (`python3 R70_decode.py`, LSB-first):

```
tipo = 1   hdr_id = 1
magic                  bits  12.. 43  = 0x00001002
[NetClient+0xa8]       bits  44.. 75  = 0x1a518600
arg1 bit               bits  76.. 76  = 0x1
strncpy_s #1 (4 B)     bits  77..108  = 0x87480000           (R70: 0x87480002)
strncpy_s #2 (32 B)    bits 109..364  = 00 ea fe 05 b0 56 b8 10 …   (R70: e0 ea fe 05 …)
strncpy_s #3 (32 B)    bits 365..620  = 6d 6f 64 73 2f 62 66 68 65 72 6f 65 73 00 00 01 …  ("mods/bfheroes")
bits usados = 621 -> 78 bytes
```

Diff byte-a-byte R70 (`R70_datagram_1.bin`) × R71 (`R71_art/sid5a_dgram_1.bin`): **57 dos 78 bytes
iguais**; as únicas diferenças caem nos três campos de `strncpy_s` (mais o byte 9, que é o nibble
alto do campo #1). O resto do datagrama — cabeçalho, magic, `[NetClient+0xa8]`, bit de `arg1`,
cauda já zerada — não mudou.

Prova programática (`python3 R71_check.py <log> <dgram> <selftest-log>`, saída em
`R71_art/check_5a.txt` e `check_77.txt`), **PASS 0 falhas** nas duas rodadas: idx 341 nas três
chamadas, três sites distintos dentro de `0x82b82f..0x82b9ad`, três retornos 0, framing intacto,
campos #1/#2 começando em 00, campo #3 = `"mods/bfheroes"`, e — o ponto que fecha a prova de que
"o que foi copiado é o que foi ao fio" — **`bloco1(frame) == campo #2`, `bloco2(frame) == campo #3`,
`arg3dword(frame) == campo #1`, byte a byte**.

Handshake (não regrediu): servidor `RX #1 … len=78` → resposta de 7 B `12 a0 05 00 00 00 00` →
`[nc] #1 SAIDA 0x82bfa5 eax=0`, `NetClient::connect -> eax=0x00000000`, `join -> eax=1`, e o
tipo 4 do cliente devolve o sid escolhido pelo servidor: **`a4 25`** (sid 0x5A) e **`74 27`** (sid 0x77).

---

## 3. Verificação 2 — teste direto do import (`STRNCPYSELFTEST=1`)

`R71_strncpy_s_selftest.log` — o teste **entra pelo `win32_call`**, com o índice real do import e
os quatro argumentos numa pilha de guest, i.e. o mesmo caminho de um `call [0x12b97f8]`:

```
[strncpy_s] import MSVCR90.dll!strncpy_s idx=341 nargs=0 (__cdecl)
[strncpy_s] ("ABC", count 8, dstsz 8) -> ret=0 dst="ABC" dst[3]=0 dst[4]=0xcc esp+=4  OK
[strncpy_s] (9 chars, count 8, dstsz 8) -> ret=34 dst[0]=0x00 dst[1]=0xcc  OK
[strncpy_s] (9 chars, _TRUNCATE, dstsz 8) -> ret=0 dst="ABCDEFG"  OK
[strncpy_s] (dstsz 0) -> ret=22 dst[0]=0xcc (intacto)  OK
[strncpy_s] (dst NULL) -> ret=22  OK
[strncpy_s] MSVCR90 strncpy_s: PASS (0 failures)
```

`esp+=4` = o dispatcher só consumiu o endereço de retorno (regra `nargs=0` do MSVCR90), e cada caso
confere os **bytes do destino**, não só o retorno — é isso que distingue "copiou" de "disse que
copiou". `dst[4]=0xcc` prova que a cópia não invade além do NUL.

**Armadilha medida e documentada:** este teste **não** pode rodar junto do `CRTSELFTEST`, que é
chamado antes de `g_hk` existir; ali o `win32_call` faz `g_hk[idx]` com base NULL e morre com
**SIGSEGV em `addr=0x155` = idx 341**. Por isso a entrada é própria (`STRNCPYSELFTEST`) e fica
depois dos laços que fecham `stat_`/`g_hk`/`nargs`.

---

## 4. Verificação 3 — baseline com knobs OFF (duas rodadas)

`BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero'`, sem knob:

| log | exit | `host fault` | `[missing]` | `SettingsManager.` | `vsprintf_s` | `[forcejoin]` | `[nc]` | `[strncpy_s]` |
|---|---|---|---|---|---|---|---|---|
| `R71_base_bare.log` | 0 | 32 | 0 | 35 | 367 | 0 | 0 | 0 |
| `R71_base_bare2.log` | 0 | 32 | 0 | 35 | 367 | 0 | 0 | 0 |

Perfil idêntico ao R70 (que oscila 32/33 nos dois binários). Knob desligado = zero linha nova.

---

## 5. O que este card NÃO conserta (e por que)

O datagrama continua **não determinístico**: o campo #2 é uma cópia de uma `std::string` vazia, e
`strncpy_s` **não preenche** o resto do destino (só escreve o NUL) — então os 31 bytes seguintes do
local continuam sendo resíduo de pilha, e é isso que vai no fio. O que mudou é o que o card pedia:
**nenhuma cópia se perde em silêncio**. Para o campo #3 o efeito é visível: o pacote passou a levar
`"mods/bfheroes"` em vez de endereço de pilha.
