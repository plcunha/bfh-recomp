# Rodada 26 — o parser `.dif` (strstreambuf + basic_istream) existe e lê de verdade

Card: **t_72b2f2fc** (BFH frontend: o menu pede FONTE)
Binário do gate: `/tmp/bfh-crt` md5 `8eb6196ac12741140fc7d932af0a63dc`
(r25 fica em `e1763d4283dab7ee9c0aa8f890dca1cc`; r24 em `/tmp/bfh-crt-r24`, `02158dff…`)

---

## 1. O que o binário pede (medido, não suposto)

O `RendDX9` parseia as métricas de fonte num *memory stream* que ele mesmo monta.
O arquivo é **texto puro** — medido byte a byte em
`mods/bfheroes/Fonts/westCounter_22.dif` (16686 bytes):

```
header\r\n2\r\nCentury Gothic\r\n512\r\n512\r\n27.000000\r\n
glyphs\r\n328\r\n32\t-5.000000\t0.125000\t15.000000\t18\t0\t-4\t-2\t-6\r\n…
```

O wrapper é o de `0x1014aca6` (chamado pelo loader `0x1014e423`), e o objeto tem
layout de herança virtual:

| campo       | conteúdo                                        | IAT        |
|-------------|-------------------------------------------------|------------|
| `[obj]`     | `0x1037c240` (vbtable da própria classe)        | —          |
| `[obj+4]`   | `0x5c` (offset do vbase, lido de `[0x1037c244]`) | —          |
| `[obj+8]`   | `strstreambuf(char *ptr, int size)`             | `0x1046bd38` |
| `[obj]`     | `basic_istream(streambuf*, bool)`               | `0x1046bd3c` |
| `[obj+0x5c]`| vtable do `basic_istream`                       | `0x1046bd48` |

E as leituras, com os call-sites:

| import (IAT)                        | onde é chamado                        |
|-------------------------------------|---------------------------------------|
| `>>string` `0x1046bcb8`             | loop principal `0x101ee51e`, `0x101ee86a` |
| `>>uint` `0x1046bcb0`               | header `0x101ed6b1/…`, glyphs `0x101ee219` |
| `>>int` `0x1046bd18`                | registro de glifo `0x101ee23f`         |
| `>>float` `0x1046bca8`              | header `0x101ed718`, glifo `0x101ee24f` |
| `>>char` `0x1046bd14` + `?putback@` `0x1046bbec` + `?getline@` `0x1046bcbc` | header `0x101ed6bc…0x101ed6d7` |
| `?get@` `0x1046bcac`, `?tellg@` `0x1046bc00` | `0x10034e65`, `0x1018/…`      |

O teste de fim de loop é **o byte de iostate** do `basic_ios`, em
`obj + [obj+4] + 8` = `obj + 0x64` — exatamente o espelho que o `ss_state_bit`
já mantinha para o `istringstream` do `.con`.

## 2. O que foi implementado (`msvcp_str.c`)

Uma tabela lateral nova (`g_ms`, 16 slots) com dois tipos de entrada:

* `strstreambuf` → `{data, size}` do buffer **do guest** (o `.dif` empacotado);
* `basic_istream` → `{data, size, pos}`, ligado ao streambuf por *lazy binding*
  (o guest constrói o istream **antes** do streambuf: `0x1014acea` / `0x1014ad07`).

Métodos servidos (todos só quando o objeto está na tabela — um `stringstream`
do `.con` continua caindo no caminho antigo):

`??0strstreambuf(PBD,H)`, `??1strstreambuf`, `??0?$basic_istream(PAV?$basic_streambuf…)`
(2 e 3 args), `??1?$basic_istream`, `?_Ios_base_dtor`,
`??$?5(istream&, string&)`, `??$?5(istream&, char&)`, `??5?$basic_istream` para
`int/uint/long/ulong/short/float/double/bool/__int64/void*`,
`?get@(char&)`, `?getline@(char*, n[, delim])`, `?tellg@` (fpos por valor) e
`?putback@(char)`.

Semântica copiada do `num_get`/`sentry` do MSVC, não inventada:

* extrações **formatadas** pulam espaço antes (`isspace`: ` \t\n\r\v\f`);
* `>>string` para no espaço e **não** o consome; sem token → string vazia + failbit;
* `>>numérico` avança pelo `end` do `strtod/strtoll`, não pelo tamanho do token;
* `getline(char*, n)` guarda tudo antes do `\n` e descarta **só** o `\n`
  (o `\r` de um arquivo CRLF fica — é o que o MSVC faz e é o que o loader real
  recebe, porque o pack entrega bytes crus);
* `?get@` é **não-formatado** (não pula espaço); `operator>>(char&)` **é**
  formatado e pula — essa diferença é o que fazia o header falhar:
  `>>uint(2)` → `>>char` (tem que cair no `'C'` de "Century", não no `\r`) →
  `putback` → `getline` → nome da família.

## 3. Prova (`CRTSELFTEST=1`, novo `ms_stream_selftest`, 21 asserções)

O teste remonta o **mesmo grafo de objetos** do wrapper `0x1014aca6` (vbtable +
`strstreambuf` + `basic_istream`) sobre um `.dif`-shaped e chama os **mesmos
handlers** que o import chama (`msvcp90_call`), na ordem do loader
`0x101ed693` (header) e `0x101ee274` (glyphs):

```
[streamsel] >>string  "header"  OK
[streamsel] >>uint    2 (format version)  OK
[streamsel] >>char    'C' (whitespace skipped)  OK
[streamsel] getline   "Century Gothic\r" (\r kept: MSVC drops only \n)  OK
[streamsel] >>uint    512 x 512 (atlas size)  OK
[streamsel] >>float   27 (line height)  OK
[streamsel] >>string  "glyphs"  OK
[streamsel] >>uint    328 (glyph count)  OK
[streamsel] glyph id  32  OK
[streamsel] glyph f   -5  OK
[streamsel] glyph f   0.125  OK
[streamsel] glyph f   15  OK
[streamsel] glyph i   18 / 0 / -4 / -2 / -6  OK (5x)
[streamsel] tellg     106 of 108 (só o \r\n final sobrou)  OK
[streamsel] putback+get 0x36 ('6')  OK
[streamsel] eof: token size=0, iostate byte=0x01 (bit0 set)  OK
[streamsel] dtors: streambuf=dropped istream=dropped  OK
[crtsel] PASS (0 failures)      <- 14 asserções da r25 + 21 desta rodada
```

Log: `streamselftest_r26.log`.

## 4. No jogo (o `.dif` real, 16686 bytes)

Sem nenhuma variável de ambiente o gate mostra o parser **lendo o arquivo de
verdade** (`gate_r26.log`, linhas 1605-1612):

```
  [compare] "header"[0+6] vs ""[0] -> 1
  [compare] "header"[0+6] vs "header"[6] -> 0        <- casou a seção
  [compare] "glyphs"[0+6] vs ""[0] -> 1
  [compare] "glyphs"[0+6] vs "header"[6] -> -1
  [compare] "glyphs"[0+6] vs "kerning"[7] -> -4
  [compare] "glyphs"[0+6] vs "glyphs"[6] -> 0        <- casou a seção
```

Com `MSSTREAM=1` (`mstream_r26.log`) dá para ver a sequência inteira, com
cursor e bytes lidos:

```
[mstream] strstreambuf obj=05fee348 buf=11d1b990 size=16686
[mstream] >>string  pos=6/16686   text="header\r\n…"
[mstream] >>num     pos=9/16686   text="2\r\n…"
[mstream] >>char    pos=12/16686            <- pulou "\r\n", leu 'C'
[mstream] putback   pos=11/16686
[mstream] getline   pos=27/16686            -> "Century Gothic"
[mstream] >>num     pos=30 → "512"   pos=35 → "512"   pos=46 → "27.000000"
[mstream] >>string  pos=54 → "glyphs"
[mstream] >>num     pos=59 → "328"
[mstream] >>num     pos=63 → "32"  … -5.000000 0.125000 15.000000 18 0 -4 -2 -6
                    (9 valores por glifo, como o arquivo tem)
```

## 5. Gate

```
cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe
exit 124 · 1627 linhas · SIGSEGV 0 · [nullobj] 5 · [missing] 3 · CANNOT OPEN 42
UNIMPLEMENTED nomes únicos: 33      (r25: 36)
SetTexture 0 · [draw] 0 · D3DXCreateTextureFromFileInMemory 9
```

Nomes fechados (diff exato contra a r25): `??0strstreambuf@std@@QAE@PBDH@Z`,
`??1strstreambuf@std@@UAE@XZ`, `?_Ios_base_dtor@ios_base@std@@CAXPAV12@@Z`.
**Nenhum UNIMPLEMENTED novo** (o diff inverso está vazio).

## 6. Muro seguinte (medido, é OUTRO card)

O parse termina e o atlas é lido (`D3DXGetImageInfoFromFileInMemory(1048704)
-> 512x512 dds`), mas o run morre em **spin** no registro da fonte num
`std::map`. Medição:

```
[msvcp] ??$?M right operand 0x0000000c is not a string   <- b = node->key = 0+0xc
[msvcp] bad-right call site: ret=0x701f3c96              <- renddx9 _Lbound 0x101f3c6e
[msvcp] regs ecx(map)=7037c250 ebx=0 esi=0 edi=7037c250
[msvcp] map=7037c250 head=3f400000 root=00000000
```

* `_Lbound` recebe `this` (o map) = **0x7037c250**, ou seja, `ebx+0x10` de
  `0x101f16ff` com `ebx = 0x7037c240`;
* `0x7037c240` é o blob **const** de `.rdata` que serve de **vbtable do wrapper
  memory-stream** (única escrita nele em todo o binário: `mov [esi],
  0x1037c240` no ctor do wrapper, `0x1014acc4`); os dwords seguintes são
  `0x5c`, `-0.5` (double), `0.75f`…, não um `std::map`;
* com `head` inválido o `root` é 0, o laço `cmp byte [esi+0x2d],0` cai no corpo
  com nó nulo e o comparador é chamado com `b = node+0xc = 0x0c`;
* **48.234.496 chamadas** de `??$?M` medidas em 60 s (`MSVCPDBG=1`), sempre com
  `a=05fee490` e o mesmo `ret` — é o timeout inteiro gasto ali.

Isso **não** é regressão desta rodada: na r25 (com o parser quebrado, tokens
vazios) a mensagem já aparecia logo depois do `.dds`, idêntica. O que mudou é
que agora o parse é real, então o próximo passo (criar a fonte/`SetTexture`)
fica imediatamente depois desse registro.

## 7. Notas honestas

* `SetTexture` continua **0** e `[draw]` continua **0**: não há geometria do
  menu submetida. O gate global segue sendo o card C (`t_8021cd65`).
* Continuei carregando 9 texturas (r24: 38) porque o run **para** no caminho de
  fonte — ramo novo, não perda de capacidade (mesma observação da r25).
* `atoi`/`rand`/`srand` seguem revertidos (call-sites do RendDX9, fora do card).
* O aviso de `??$?M` agora imprime também `regs/map/head/frame` (uma vez), para
  que o próximo card não precise redescobrir isto.
* Ficou um `guest_backtrace` do lado errado? Não: o diagnóstico do lado direito
  imprime só a cadeia de EBP (as duas primeiras molduras), sem despejar
  objetos — o log do gate cresceu 17 linhas (1610 → 1627), nada explosivo.
