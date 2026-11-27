# R29 — ADVAPI32 `Crypt*` no HLE + o loop do frame era `WinHttpOpen` (medido)

Card: **t_31f52e70** (filho de `t_7966fed3`).
Binário do gate: `/tmp/bfh-crt` (novo, md5 `0b140f954af55ce582d0b1e21d1fe4fa`), anterior preservado em
`/tmp/bfh-crt-r28` (md5 `3cbf1f2a64b135d4e2b68f1e4e629154`) e o build intermediário só-`Crypt` em
`/tmp/bfh-crt-r29` (md5 `96345d94a36faf596241ddd6afa25764`).
Gate: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe`
Logs: `/tmp/R29_gate.log` (só Crypt), `/tmp/R29b_gate.log` (Crypt + WinHTTP), `/tmp/R29_long.log`
(1 200 s), `/tmp/R29_miss.log` + `/tmp/miss_r29.txt` (alvos ausentes do lift).

O card pedia três coisas: (1) implementar `CryptAcquireContextA`/`CryptGenRandom`/`CryptReleaseContext`;
(2) medir o efeito no loop e no heap; (3) se o loop continuasse, **achar** o que reentra o frame.
As três foram feitas, e a (3) achou **outro buraco do HLE no mesmo caminho** (`WinHttpOpen`), que também
foi fechado: **o loop de frame deixou de existir** (1 246 → 1 construção do objeto, 289 649 → 2 074 linhas).

---

## 1. O que foi implementado

### 1.1 ADVAPI32 `Crypt*` (`win32.c`, `crypt_call`)

Os três call sites foram lidos do `bfheroes.exe` com `objdump` (não deduzidos):

```
0x4b69f7  push 0xf0000000 (dwFlags = CRYPT_VERIFYCONTEXT)
          push 1          (dwProvType = PROV_RSA_FULL) / push 0 / push 0
          push &esi+4     (phProv, o `this->+4` do objeto de RNG)
0x4b6a08  call [0x12b9074] = CryptAcquireContextA     -> 5 argumentos __stdcall
0x4b6ae4  push pbBuffer / push dwLen / push [ecx+4]   (o hProv devolvido)
0x4b6aed  call [0x12b9078] = CryptGenRandom           -> 3 argumentos
0x4b4a75  push 0 (dwFlags) / push hProv
0x4b4a7a  call [0x12b9070] = CryptReleaseContext      -> 2 argumentos
```

**O ponto crítico era o `nargs`:** os três estavam com **`nargs=0`** na tabela gerada
(`gen/all2/impargs.c`; `argcount.py` não lê a ILT da advapi32) e **nenhum dos três call sites pops** o
argumento — com 0 o callee não limpa e o frame do chamador deriva 20/12/8 bytes por chamada (a classe de
bug que já custou rodadas inteiras aqui). Os três foram para a `fix[]` de `win32_init`:

```c
{"CryptAcquireContextA",5}, {"CryptGenRandom",3}, {"CryptReleaseContext",2},
```

O handle devolvido é um **HANDLE do HLE**, não ponteiro host nem endereço guest: `0x43525901..08`
(tag ASCII `"CRY\0" | slot`), numa faixa que nenhuma região do guest usa (imagem `0x00400000..0x012c3000`,
pilha `~0x05fexxxx`, arena `0x10000000..0x30000000`, DLLs liftadas `0x70000000+`). `CRYPT_VERIFYCONTEXT`
(`0xF0000000`, o flag que o jogo passa) é aceito e registrado; não há container a persistir.

Entropia: `RAND_bytes` (o gate já linka `-lcrypto`) com **fallback `/dev/urandom`**; se os dois falharem a
resposta é **FALSE** (o app já sabe lançar a exceção) — nada é inventado. Handle inválido em
`CryptGenRandom`/`CryptReleaseContext` também devolve FALSE + `SetLastError` (`NTE_BAD_KEYSET` /
`NTE_INVALID_PARAMETER`).

### 1.2 O muro seguinte, medido: o loop não era a exceção

Com o `Crypt*` implementado, `_CxxThrowException` caiu de **2 482 → 0**, mas o `[setctor]` continuou em
**1 246** e a sequência de chaves continuou reiniciando em `m2c5`. O mesmo método da r28 foi aplicado:

```
$ GTRACE=0x4b4e46 ...      (a função que constrói o objeto do frame, 0x4b4e46..0x4b5104)
[gt]> 004b4e46 ret=7054a10d ecx=1004b610 esp=05fed6f4 ...
[gt]< 004b4e46 eax=00000f00
```

`ret=0x7054a10d` = **swiffplayer.dll** (0x70500000-0x70663000). Na máquina de estados do Flash:

```
1004a0ff  call *0x4c(%eax)        ; ...
1004a106  call *0x10(%eax)        ; <-- a máquina chama o callback do exe (0x4b4e46)
1004a10d  test %al,%al
1004a10f  jne  1004a126           ; TRUE -> movl $2,(%edi)  = estado 2 (pronto)
1004a111  call *0x38(%eax) / call 10003891 / jmp 10049ef2   ; FALSE -> repete o estado
```

`eax=0x00000f00` no retorno é o mesmo **FALSE**: o caminho de falha de `0x4b4e46` faz
`mov $0xfa0,%eax` e depois `xor %al,%al` → `0x0f00`. O gate final desse callback é:

```
0x684c51  push 0 / push 0 / push 0 / push 0 / push "BFHeroesINet"(wide)
0x684c61  call [0x12b9c1c] = WINHTTP!WinHttpOpen      ; 5 args
0x684c67  mov  %eax,4(%esi)
0x684c6b  test %eax,%eax ; jne ok
0x684c6f  xor  %al,%al ; ret                          ; <-- FALSE = "backend não inicializado"
```

`WinHttpOpen` estava **UNIMPLEMENTED** → 0 → o callback respondia FALSE a cada frame → a máquina de
estados ficava no estado < 2 → **o frame callback inteiro era reconstruído e reexecutado**, e o objeto
antigo nunca era liberado. Medido: `[setctor] this` de `0x131110c0` a `0x221c6910` em 1 246 voltas =
**240,7 MB em 240 s** (~198 KB por volta, mediana 0x395b0). É esse vazamento que esgotava a arena de
768 MB em ~12 min (r28) — não as exceções em si.

### 1.3 WINHTTP no HLE (`win32.c`, `http_call`)

Sessão **offline mas coerente**: `WinHttpOpen`/`WinHttpConnect`/`WinHttpOpenRequest` devolvem handles do
HLE (`0x57485401..20`, tag `"WHT\0"`), `SendRequest`/`ReceiveResponse` respondem TRUE, `ReadData` responde
TRUE com **0 bytes lidos** (o fim de corpo documentado — não há conteúdo inventado), `SetTimeouts`/
`SetOption`/`AddRequestHeaders` TRUE, `CloseHandle` invalida o slot (e um handle morto falha).
`WinHttpCrackUrl` devolve FALSE honesto + log (nenhum call site precisa dele ainda).

Todos os **11** `WINHTTP.dll` do IAT também estavam com `nargs=0` e nenhum call site pops; os 11 foram
para a `fix[]` com os counts lidos de cada sequência de `push`:

| função | args | call site medido |
|---|---|---|
| `WinHttpOpen` | 5 | 0x684c52 |
| `WinHttpConnect` | 4 | 0x685198 |
| `WinHttpSetTimeouts` | 5 | 0x685134 |
| `WinHttpOpenRequest` | 7 | 0x6850ca |
| `WinHttpSendRequest` | 7 | 0x68500f |
| `WinHttpAddRequestHeaders` | 4 | 0x684f43 |
| `WinHttpReceiveResponse` | 2 | 0x684e0b |
| `WinHttpReadData` | 4 | (header) |
| `WinHttpSetOption` | 4 | 0x68514b |
| `WinHttpCrackUrl` | 4 | 0x68528d |
| `WinHttpCloseHandle` | 1 | 0x684a31 |

O agente real que o jogo passa é `"BFHeroesINet"` (wide) e o `SetOption` seguinte é
`option=0x3f` — os dois aparecem no log do gate.

## 2. Prova por execução: selftests novos

Os dois selftests chamam **os mesmos handlers** que o guest alcança, com a pilha de argumentos montada na
memória guest, e leem o `nargs` **da tabela de imports** (não de constante), então uma `fix[]` ausente ou
errada aparece como FAIL.

```
[cryptsel] AcquireContextA -> ret=1 hProv=0x43525901 esp+=20  OK
[cryptsel] GenRandom(32) -> ret=1 nonzero=32 differing=31 esp+=12  OK
[cryptsel] GenRandom(bogus hProv) -> ret=0  OK
[cryptsel] ReleaseContext -> first=TRUE second=FALSE esp+=8  OK
[cryptsel] ADVAPI32 Crypt: PASS (0 failures)

[httpsel] table WinHttpOpen            nargs=5 (want 5)  OK          ... (11/11)
[httpsel] WinHttpOpen -> hSession=0x57485401 esp+=20  OK
[httpsel] WinHttpConnect -> hConnect=0x57485402 esp+=16  OK
[httpsel] WinHttpOpenRequest -> hRequest=0x57485403 esp+=28  OK
[httpsel] Send/Receive/Read -> 1/1/1 bytesRead=0 esp+=28/8/16  OK
[httpsel] bogus handle -> Send=0 Close=0  OK
[httpsel] Close request/connect/session -> 1/1/1  OK
[httpsel] WINHTTP: PASS (0 failures)
```

## 3. Gate: o que mudou

| | r28 (antes) | **r29 (só Crypt)** | **r29b (Crypt+WinHTTP)** |
|---|---|---|---|
| exit / SIGSEGV | 124 / 0 | 124 / 0 | **124 / 0** |
| linhas do log | 345 344 | 289 649 | **2 074** |
| `[setctor]` (objeto do frame) | 1 240 | 1 246 | **1** |
| `_CxxThrowException` | 2 482 | **0** | **0** |
| UNIMPLEMENTED (nomes únicos) | 40 | 37 | 40 (6 são de código **novo** alcançado) |
| `[missing]` alvos | 3 | 3 | **9** (6 alvos novos, §5) |
| `[nullobj]` / `[draw-name]` / `[font]` | 5 / 2 / 0 | 5 / 2 / 0 | 5 / 2 / 0 |
| heap (`arena exhausted`) | sim (1 200 s) | **não** | **não** (§4) |
| sequência de chaves | reinicia em `m2c5` | reinicia em `m2c5` | **termina em `m2c5` e não volta** |

Diff dos nomes UNIMPLEMENTED (medido, não aproximado):

```
r28 -> r29  removidos: ADVAPI32!CryptAcquireContextA, ADVAPI32!CryptGenRandom, ADVAPI32!CryptReleaseContext
r29 -> r29b removidos: WINHTTP!WinHttpOpen  (+ MSVCP90 ?_Lock/?_Unlock, que o caminho novo não chama mais)
r29b novos (chegou mais longe): MSVCR90!asctime, MSVCR90!printf, NETAPI32!Netbios,
                                WS2_32!WSAResetEvent, WS2_32!WSAStartup, WS2_32!WSAWaitForMultipleEvents
```

Trecho do log do gate novo, no ponto em que o front end **passa** do loop:

```
[http] WinHttpOpen       agent="BFHeroesINet" flags=0 -> TRUE 0x57485401  (ret=00684c67)
[http] WinHttpSetOption  h=0x57485401 option=0x0000003f buf=0x00000001 len=4 -> TRUE  (ret=00684c7f)
  [vsprintf_s] "       Magma environment set to PROD"
  [vsprintf_s] "       Magma: https://127.0.0.1/"
[hle] UNIMPLEMENTED WS2_32.dll!WSAStartup (first call, from 0x008ac2d3, frame 0)
[thread] start tid=102 entry=0x008ac090 ... (1 running)
[thread] start tid=101 entry=0x008ab85a ... (2 running)
```

## 4. Heap no run longo (1 200 s)

`/tmp/R29_long.log` — `DSET=1 nice -n 19 timeout 1200 /tmp/bfh-crt-r29b ./bfheroes.exe`:

**1 200 s completos, `EXIT=124` (timeout, como antes), `[heap] arena exhausted` = 0**, `[setctor]` = 1,
`_CxxThrowException` = 0, `[thread]` = 2, SIGSEGV/fatal = 0, 2 033 linhas (o log para de crescer em
~2 s porque as threads passam a girar nos `[missing]` de §5).

Contraste direto com a r28: lá a arena de 768 MB esgotava em **~2 235 frames / ~1 200 s**
(`0x2effff80`) porque cada volta alocava ~198–337 KB e nada era liberado; aqui houve **uma** construção
do objeto do frame e nenhum crescimento mensurável — o vazamento era o próprio laço de retry, não o frame.

## 5. O muro seguinte (nomeado, não consertado aqui)

Agora o jogo entra na fase de **rede/threads** e mora em duas coisas:

1. **6 alvos de call indireto fora do lift** (medidos com `MISSFILE=/tmp/miss_r29.txt`, o mecanismo
   documentado em `dispatch.c`; o log mostra "o call é engolido e os bytes de argumento ficam na pilha"):

```
0x004067a3  de 0x0080a4af   (meio de função: push ebx; push esi; cmp ebx,0x3 ...)
0x008ab8af  de 0x009f3239   (jmp *0x12b9314 -> é um THUNK de ILT/IAT, não uma função nova)
0x008cb547  de 0x008f8c3f   (meio de função: mov eax,ecx; dec (eax) ...)
0x008f8b6c  de 0x008c9718   (prólogo próprio: push ebp; lea -0x74(esp),ebp; sub 0xa4,esp)
0x008fa816  de 0x008c96c4   (jmp *0x12b9314 -> THUNK de ILT/IAT)
0x008fe511  de 0x008fb38f   (prólogo próprio: push ebx; push esi; xor ebx,ebx ...)
```

   Os dois primeiros já eram baseline do gate (`0x00949b5c`, `0x0040100a`, `0x00b00001` continuam lá).
   Isso é trabalho do caminho `missing_targets.txt` + `tools/lift_missing.py` (o `build_f3d.sh` refaz
   sozinho quando a lista é mais nova) — **não** foi feito aqui: `missing_targets.txt` é artefato
   compartilhado do card de lift, e cada alvo novo pede uma rodada de validação própria.

2. **Winsock/rede**: `WSAStartup`, `WSAWaitForMultipleEvents`, `WSAResetEvent`, `Netbios` UNIMPLEMENTED.
   As duas threads que o jogo abre (`0x008ac090`, `0x008ab85a`) giram em cima disso.

## 6. Arquivos tocados

| arquivo | mudança |
|---|---|
| `win32.c` | `crypt_call` + `crypt_selftest` (ADVAPI32 `Crypt*`); `http_call` + `http_selftest` (WINHTTP); `fix[]` com os 14 counts medidos; dispatch dos dois; triggers `CRYPTSELFTEST`/`HTTPSELFTEST`; `#include <openssl/rand.h>` (via `__has_include`) e `<stdarg.h>` |
| `ESTADO.md` | seção desta rodada |
| `R29_EVIDENCIA.md` | este arquivo |

Nada em `gen/` foi tocado. Nada em `/root/bfh-recovery` nem `/root/pool/projects/bfh-browser`.
`nice -n 19` em todos os builds. 1 writer (`com.c` não foi tocado; card C `t_8021cd65` está `blocked`,
sem writer ativo).
