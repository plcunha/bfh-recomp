# R37 — card t_b402c487 (rodada 2): `1002` resolvido — o corpo do Magma no dialeto do parser do cliente

Binário do gate: **`/tmp/bfh-crt`** (md5 `305150079cf90960d26633eed7b45f19`, inalterado nesta rodada — só o
lado servidor mudou). Binário do PoC: `/root/bfh-work/poc/magma_https.py` (reiniciado às 14:47, listeners
18270/18275/443 de pé).

```
cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 180 /tmp/bfh-crt ./bfheroes.exe > /tmp/EASY_GATE.log 2>&1
```

| item do gate | resultado |
|---|---|
| (a) `EasyWeb!setLogger` / `createEasyWebCore` fora de UNIMPLEMENTED | **PASS** (0 linhas `UNIMPLEMENTED EasyWeb`; core criado e chamado 832×) |
| (b) erro `1002` desaparece | **PASS** — `grep -c "backenderr\|1002" /tmp/EASY_GATE.log` = **0** (era 1 + `[vsprintf_s] "1002"`) |
| (c) cliente emite `NuLogin` | **PASS** — `fesl.log 14:45:32 RX acct/NuLogin ... {'returnEncryptedInfo': '0', 'encryptedInfo': 'POC-TOKEN-0001', 'macAddr': '$34e8d4b69ad3'}` e em seguida NuGetPersonas → NuGetAccount → GetStats → NuLookupUserInfo |
| token lido (alvo do card) | **PASS** — `[magma] token(this=0x05feed00) len=14 cap=15 code=0` |

Estado medido no run de 180 s (nada regrediu):

```
SIGSEGV / [fatal] 0 · [missing] 3 (baseline) · UNIMPLEMENTED 14 · present=3240 (18,0 fps) · draws 97 557 (30,1/frame)
```

`UNIMPLEMENTED` foi de 13 → **14**, e isso é *progresso*, não regressão: as entradas novas são caminhos de UI
que só existem depois do login (`GDI32!CreateRoundRectRgn`, `CreateSolidBrush`, `SetWindowRgn`,
`LoadImageA`, `LoadCursorFromFileA`, `KERNEL32!GlobalAlloc/GlobalLock`, `MSVCP90!sputc/sputn`,
`MSVCR90!atof`, `MSVCR90!__getmainargs/__dllonexit/_onexit`, `MemoryDll!nextVisualFrame`) — o cliente agora
desenha o front end de verdade. O render continua igual: zero SIGSEGV, os 3 `[missing]` de sempre.

Prova visual (frame tardio, 909 516 tris, 37 draws/frame): `/tmp/glgate37/frame_1800.png` — o front end do
jogo com o logo BATTLE e a barra do herói **POC Hero / 0**. Antes (baseline F5) o run parava na tela de
carregamento; agora o dado do login chegou ao cliente. Os 4 frames capturados (900/1200/1500/1800) são
byte-idênticos (md5 `52f4dfa0…`), ou seja, a cena está parada desenhando UI — não é animação perdida.

---

## 1. A causa do `1002`: o parser do cliente termina o nome do nó **só em whitespace**

O `1002` é `"Failed to get nucleus auth token - magma rejected request"`; o número que decide é o código que
`sub_0068809c` deixa em `this+8` (`0x1773` sem `<success>`, `0x1774` raiz sem texto, `0x3f2` token vazio).
A cadeia de medidas, todas com `MAGMADBG=1` e `/tmp/magma_token_body.xml` (override do corpo sem reiniciar
nada), com o mesmo binário:

| corpo do `authToken` | raiz lida | código | token |
|---|---|---|---|
| `<success><token code="NEW_TOKEN">POC-TOKEN-0001</token></success>` | `"success><token code=..."` (longo) | `0x1773` | — |
| `<success\n><token\ncode="NEW_TOKEN">…` | **`"success"` (7)** | `0x3f2` | `len=0` |
| `<success\n><token\n>POC-TOKEN-0001</token…` | `"success"` (7) | **`0`** | **`len=14`** |
| `<success\n><token\ncode\n=\n"NEW_TOKEN"\n>POC-TOKEN-0001…` | `"success"` | **`0`** | **`len=14`** |
| `<success ><token >POC-TOKEN-0001</token ></success >` (espaço) | `"success"` | **`0`** | **`len=14`** |

Conclusão medida: **qualquer whitespace** (`\n`, `\r`, espaço) encerra o nome; `'>'`, `'/'` e `'<'` **não**
encerram. Com isso:

* `<success>` produz o valor `"success>"` e `strcmp(valor,"success")` nunca casa → `0x1773`;
* `<token code="NEW_TOKEN">` produz o nome de atributo `code="NEW_TOKEN">…` (o scan engole o `=` e as aspas),
  a atributo não é lida e o `<token>` não é encontrado → `0x3f2` (token vazio);
* no dialeto com whitespace, tanto a raiz quanto o `<token>` (com ou sem atributo, 4 bytes a mais) passam.

A partir daí o `sub_0068809c` devolve `code=0`, o `sub_004b742f` vai para o ramo de sucesso e o cliente emite
o `NuLogin` no FESL com o **mesmo** token que o Magma entregou (`POC-TOKEN-0001`) — o round-trip
Magma → FESL está fechado e medido.

## 2. O fix ficou no lado servidor e é genérico (todos os endpoints)

`magma_https.py` agora escreve os corpos compactos e um `xml_dialect()` reescreve **todo** corpo `text/xml`
antes de ir para o socket:

```
<success><token code="NEW_TOKEN">POC-TOKEN-0001</token></success>
  ->
<success
><token
code
=
"NEW_TOKEN"
>POC-TOKEN-0001</token></success>
```

* vale para `/nucleus/authToken`, `/nucleus/name/…`, `/nucleus/personas/…`, `/nucleus/wallets/…`,
  `/nucleus/entitlements/…`, `/ofb/products`, `/relationships/…`, `/dc/submit` e o fallback `<success>`;
* é idempotente (testado: aplicar duas vezes dá o mesmo bytes) e o `XML_HEAD = ""` (sem declaração XML) do
  R36 continua;
* o hook `/tmp/magma_token_body.xml` continua vivo para diagnostico; com ele ausente o caminho normal é
  exercitado (foi assim que o gate rodou).

## 3. A pergunta "é bug do nosso HLE?" — medida, e a resposta é **não**

O que o scan de nome do cliente chama em código nosso (só isto): `MSVCP90` `assign`/`append(char)` do
`std::string` (IAT `0x12b95a8` / `0x12b9400`). O texto do token chega **byte-exato** (`POC-TOKEN-0001`,
14 chars) e os nomes chegam limpos quando há whitespace — ou seja, o `append` do HLE é fiel.

Verificações diretas:

* `strcspn` / `strpbrk` / `strspn` **não existem no HLE** e **não são importados** pelo exe (não aparecem no
  log, não há stub) — não há como um deles ser o culpado;
* `isspace`/`isw*` do HLE (`win32_ext.c`, `w32_ctype_mask`) devolve as máscaras corretas do MSVCR90:
  `'>'`(0x3E) → `0x010` (_ISPUNCT), `' '`/`'\n'` → `0x008` (_ISSPACE). Ou seja `isspace('>') == 0`;
* desmontando o exe: `0x784542` = `SkipWhiteSpace`, `0x78464b` = validador de caractere de nome,
  `0x7854df` = `ReadAttributes` — e o laço em `0x7855b3` (que o R36 citou como "o scan") é o do **valor de
  atributo**, que *tem* testes de `'\n'`, `'\r'`, `'/'`, `'>'`. O leitor de nome de **elemento** é outro
  caminho, e o comportamento medido dele é whitespace-only.

E o mesmo parser, nos arquivos do próprio jogo, produz `"mod>"` para `<mod>` e `"map>"` para `<map>` — os
XMLs da EA são escritos um tag por linha, exatamente o dialeto que ele aceita. Isto é propriedade do
binário do cliente nesta build (não do nosso CRT), e por isso a correção certa é o corpo, não patch de
guest.

## 4. Muro B (relógio) — coerente, medido de novo no fluxo novo

`CLOCKLOG=1`, run de 35 s às 14:56:

```
[clock] GetSystemTimeAsFileTime -> 01dd7aaac677954e = 2026-11-22 17:56:18 UTC
[clock] _time64 -> 1795370178 (edx:edx=00000000)          <- 17:56:18 UTC, mesmo instante
FESL Hello curTime  = "Nov-22-2026 17:56:39 UTC"          <- mesma base, 21 s de skew
```

Os cinco APIs lidos pelo guest (`GetSystemTimeAsFileTime`, `_time64`, `GetTickCount`,
`QueryPerformanceCounter`, `time`) andam juntos e monotônicos; `_time64` escreve `EDX=0` (64 bits correto).
**Residual conhecido (não bloqueia mais nada):** o cliente ainda imprime

```
Current Time: Nov-22-2026
Adjusted Local Time (Local Timezone): OCT-31-1970 21:00:00 UTC
Adjusted Local Time (Server Timezone, UTC): NOV-01-1970 00:00:00 UTC
Time Difference (Seconds): -1769104599
```

Isso é o parse da **string** `curTime` (só o mês é aplicado; dia/ano ficam no default de `gmtime(0)`), não
o relógio — e agora não impede mais o handshake (o login completa com esse valor em tela).

## 5. EasyWeb: nenhuma URL é pedida

`EWLOG=1`, run de 60 s: **832** chamadas, todas no slot `+0x04` (poll, 0 args → 0); **zero** chamadas ao
slot `+0x08` (o "load"). O front end usa o core como timer/poll e não pede página — não há URL para
reportar, e nada no caminho depende de renderizar HTML.

## 6. O que fica aberto (agora sim, próximo muro real)

O cliente está logado e desenhando o front end. O que **não** aconteceu no run: conexão com o **Theater
18275** (o critério (c) do card aceita `NuLogin`, que saiu). O próximo dado é qual pacote/ação do front end
dispara a ida ao Theater (provavelmente escolher server/persona na UI) — e isso é outro card.

Knobs: `MAGMADBG=1`, `CLOCKLOG=1`, `EWLOG=1`, `EWLOAD=<n>`, `GLDUMP=<frames>`, `GLDUMPDIR=<dir>`,
`/tmp/magma_token_body.xml` (override do corpo do authToken).
