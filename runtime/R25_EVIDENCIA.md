# Rodada 25 — card `t_24a83793`: o CRT da SwiffPlayer (texto do filme) e o `nextVisualFrame`

Binário do gate: `/tmp/bfh-crt` md5 `e1763d4283dab7ee9c0aa8f890dca1cc`
(a r24 fica em `/tmp/bfh-crt-r24`, `02158dffbbeba71f405ee29ad285d68b`).
Nada de `/root/bfh-recovery` nem `/root/pool/projects/bfh-browser` foi tocado. Arquivos
alterados: `win32_ext.c`, `msvcp_str.c`, `win32.c` (só o hook do self-test), `ESTADO.md`.

## 0. `nextVisualFrame`: medido, e a resposta é **não fazer nada**

O card pedia para decidir o que `MemoryDll!?nextVisualFrame@…` deve fazer *antes* de
inventar. Medido no DLL **real** que está na pasta do jogo (não no lift): a export é
um thunk em RVA `0x13c5` (`jmp 0x100029e2`) e o corpo é

```
100029e2:  c3          ret          ; ?nextVisualFrame@memory@hfe@dice@@YAXXZ
100029e3:  c3          ret          ; ?nextPhysicFrame@…  (o vizinho, mesma coisa)
```

Ou seja: na build de release do MemoryDll o rastreador de memória foi compilado fora e
**a função real é um `ret`**. O "stub" do HLE é fiel — implementar qualquer coisa ali
seria inventar comportamento que o jogo original não tem. Item fechado por leitura, não
por palpite.

## 1. O que estava em UNIMPLEMENTED no caminho da SwiffPlayer, e o que passou a existir

Todos os call sites abaixo são da `SwiffPlayer.dll` (base `0x70500000`), medidos no
`gate_r24.log`; todos são `__cdecl`, então `nargs` continua 0 (o call site liftado já
desempilha — `msvcp_args.h` concorda).

| import | call site | semântica implementada |
|---|---|---|
| `MSVCR90!_vsnprintf` | `0x7058754a` (helper de log do filme, buf de 500) | formata de verdade, contrato MSVC: NUL-termina sempre, devolve `-1` quando trunca, `-1` também com `count==0` |
| `MSVCR90!_snprintf` | `0x70578912` (`buf, 15, "instance%d", n`) | idem |
| `MSVCR90!sprintf` | `0x7056eda9` (`buf, "%d", v`) | idem, sem limite (cap de segurança de 4 KB) |
| `MSVCR90!vsprintf` | `0xa02e0e` (exe) | idem |
| `MSVCR90!_gcvt` | `0x7056d0cd` (`double, 30, buf` estático) | `%.*g` com `ndigit` significativos, devolve o buffer |
| `MSVCR90!mbstowcs` | `0x70583364` | locale "C" do Windows: **1 byte = 1 wchar_t com o mesmo valor** (NÃO decodifica UTF-8 — decodificar encolheria o texto e desalinharia todo índice de glifo); `dst==NULL` devolve o tamanho; sem espaço no destino devolve `(size_t)-1` |
| `MSVCR90!ldiv` | `0x70540697` | `div_t` de 8 bytes devolvido em **EAX:EDX** (quot, rem), divisão por zero tratada |
| `MSVCR90!_localtime64` | `0x7052d110` | `struct tm` de 9 ints em memória guest (`tm_sec…tm_isdst`), 4 slots rotativos |
| `MSVCR90!_gmtime64` | (mesmo caminho) | idem, UTC |
| `MSVCP90!?push_back@?$basic_string@GU…QAEXG@Z` | `0x70583462` | 1 elemento via `str_append` (inline ↔ heap respeitando `_Myres` 7/8) |
| `MSVCP90!?resize@?$basic_string@GU…QAEXI@Z` | `0x705834ec` | cresce com `fill`, encolhe e NUL-termina |
| `MSVCP90!?compare@…QBEHIIPBDI@Z` | `0x701ee53b` | compara pos/n contra `[ptr, ptr+count)` de verdade (antes devolvia **0 = "igual"** para tudo) |
| `MSVCP90!??0?$basic_string@D…QAE@PBDI@Z` | caminho do font | ctor `(ptr, count)` — antes deixava o objeto sem inicializar |

O formatador é um só (`gp_format` em `win32_ext.c`): flags/width/precision, `h/hh/l/ll/I64`,
`%d %i %u %o %x %X %c %C %s %S %p %f %e %g` e `%%`; `double` e `__int64` ocupam dois slots
do `va_list` guest (32 bits cada), como no MSVC x86. `%n` **não** escreve (registrado, não
fingido).

## 2. Prova de que cada um faz o que diz — `CRTSELFTEST=1`

O gate do card exige "comprovado por leitura real". Adicionado um self-test que roda antes
do guest (mesmo padrão do `CRTSTEST=1`) e chama **os mesmos handlers** que o call de
import entra (`win32_ext_call` / `msvcp90_call`), com CPU e pilha sintéticas:

```
[crtsel] _vsnprintf  "n=-7 neg=-3 hex=beef u=70000 c=Z s=WIDE pct=%" ret=45  OK
[crtsel] _vsnprintf truncated "abcdefg" ret=-1  OK
[crtsel] sprintf    "-1234" ret=5  OK
[crtsel] _snprintf  "instance1" ret=9  OK
[crtsel] _gcvt      "3.14159" ret=buffer  OK
[crtsel] _gcvt(9,30) "9"  OK
[crtsel] mbstowcs  6 chars, w[5]=0x00b5, w[6]=0x0000  OK
[crtsel] mbstowcs  count=4 -> -1  OK
[crtsel] ldiv 17/5 -> quot=3 rem=2  OK
[crtsel] _gmtime64 t=0 -> 1970-01-01  OK
[crtsel] _localtime64 t=0 -> 1969-12-31 21:00  OK
[crtsel] wstring push_back x8 -> sz=8 res=15 text="abcdefgh"  OK
[crtsel] wstring resize(12) -> sz=12 w[11]=0x0000  OK
[crtsel] wstring resize(3)  -> sz=3 text="abc"?yes  OK
[crtsel] PASS (0 failures)
```

Os 8 `push_back` provam a transição inline→heap (`_Myres` 7 → 15, texto preservado), que é
exatamente o que o layout de texto da SwiffPlayer faz por glifo.

## 3. No jogo: o texto do filme passou a existir

Antes, essas linhas não existiam no log (o buffer ficava intocado). Agora:

```
  [vsprintf] "Meme: Loading: Menu/InGame |" (buf=05fee408 cap=4294967295 -> 28 chars)
  [vsprintf] "Meme: Error: Unable to open istream "TopLayer" |" (buf=05fed44c -> 48 chars)
  [_snprintf] "instance1" (buf=10cf1590 cap=15 -> 9 chars)
  [_snprintf] "instance2" (buf=10cf1d10 cap=15 -> 9 chars)
  [_gcvt] 9 (30 digits) -> "9"      … até  [_gcvt] 1 (30 digits) -> "1"
  [compare] ""[0+0] vs ""[0] -> 0
```

As mensagens "Meme: Loading/Error" são o caminho de log **da própria SwiffPlayer**: ele
agora formata strings reais em vez de devolver 0. Os `[_gcvt] 9…1` são o laço de dígitos
que o layout de texto monta com `push_back`/`resize`.

## 4. Fim do caminho: o muro seguinte (font metrics)

Com o texto existindo, o menu passa a **pedir fonte** — e é ali que o run termina:

```
  [pack] mods/bfheroes/Fonts_client.zip: mods/bfheroes/Fonts/westCounter_22.dif (16686 bytes)
[hle] UNIMPLEMENTED MSVCP90.dll!??0strstreambuf@std@@QAE@PBDH@Z      (from 0x7014ad0d)
[hle] UNIMPLEMENTED MSVCP90.dll!??1strstreambuf@std@@UAE@XZ          (from 0x7014ad43)
[hle] UNIMPLEMENTED MSVCP90.dll!?_Ios_base_dtor@ios_base@std@@CAXPAV12@@Z (from 0x7014ad79)
  [pack] mods/bfheroes/fonts/westcounter_22.dds (1048704 bytes)   <- atlas da fonte, carregado
[msvcp] ??$?M right operand 0x0000000c is not a string (size=0 res=0)
```

O `0x7014ac..` do RendDX9 é o wrapper de "memory stream" dele: constrói um
`std::strstreambuf(char*, int)`, envolve num `basic_istream` e lê o `.dif` com
`??5`/`?get@`/`?tellg@`. Nada disso existe no HLE (o parser do `.dif` é um `istream`
sobre buffer, não um `stringstream` com tabela lateral — precisa de mais que ctor/dtor),
e `D3DXCreateFontA` (0x70209c5e) também continua UNIMPLEMENTED. O `??$?M` com operando
`0x0000000c` é o mesmo tipo de sintoma da r24: uma comparação de `std::map` sobre um
objeto quebrado → spin.

**Consequência medida no gate:** o run agora **entra** no caminho de fonte e para ali,
então ele carrega 9 texturas (r24: 38) — não é regressão de capacidade, é o run indo
para um ramo que antes era inalcançável (com o texto vazio ele nunca pedia fonte).

## 5. Estado do desenho (o que o card queria ver)

`SetTexture` continua **0** e `Draw*` segue com as 2 chamadas de boot: o filme formata
texto, carrega texturas e roda o laço de objetos, mas ainda **não submete geometria**. O
muro não é mais o CRT (este card fechou esse) e sim, em ordem de evidência:

1. `strstreambuf`/`istream` do `.dif` + `D3DXCreateFontA` (fonte) — bloqueia o texto;
2. a submissão de geometria do filme em si (o `render()` do player roda por frame e não
   chega a `SetTexture`/`DrawIndexedPrimitive`) — card próprio.

## 6. Gate (`DSET=1`, `timeout 240`)

```
cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe
exit=124 · 1610 linhas · SIGSEGV 0 · [nullobj] 5 · [missing] 3 · CANNOT OPEN 42
UNIMPLEMENTED: 36 nomes únicos (r24: 45)
SetTexture: 0 (o run todo) · D3DXCreateTextureFromFileInMemory: 9 (r24: 38)
```

Saíram da lista (12 nomes, diff contra o `gate_r24.log`):

```
MSVCR90!_vsnprintf  _snprintf  sprintf  vsprintf  _gcvt  mbstowcs  ldiv  _localtime64
MSVCP90!?push_back@?$basic_string@GU…  ?resize@?$basic_string@GU…
        ??0?$basic_string@D…QAE@PBDI@Z
MemoryDll!?nextVisualFrame@memory@hfe@dice@@YAXXZ
```

Entraram (3, todos **honestos**: nunca eram alcançados antes porque o texto era vazio):

```
MSVCP90!??0strstreambuf@std@@QAE@PBDH@Z     (0x7014ad0d)
MSVCP90!??1strstreambuf@std@@UAE@XZ         (0x7014ad43)
MSVCP90!?_Ios_base_dtor@ios_base@std@@CAXPAV12@@Z (0x7014ad79)
```

Sobre `nextVisualFrame`: ele não aparece no log desta rodada simplesmente porque o run
para antes de voltar ao laço de frames (o muro da fonte), **não** porque foi implementado
— a conclusão da seção 0 (é um `ret` na DLL real, logo o stub é fiel) vale por si.

Nada disso é declarado "rodando": o gate global continua sendo o card C (`t_8021cd65`).
