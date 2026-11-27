# R27 — o registro da fonte não gira mais: nargs do import table (2 causas)

Card `t_f09a6e95` (BFH frontend, pós-parse do `.dif`). Binário do gate:
`/tmp/bfh-crt` md5 `d24e9f175fa60a73648ba3865f77416e` (r26: `8eb6196ac12741140fc7d932af0a63dc`).
Gate: `cd /root/bfh-work/poc/game && DSET=1 nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe`.

## Resumo

O muro deste card (`??$?M` girando 48 M de vezes ao registrar a fonte) **fechou**, e a
causa não estava no `std::map` nem no parser: era o **número de argumentos** que o
`win32_call` limpa depois de cada import. Duas entradas erradas, duas consequências:

1. **`?_Ios_base_dtor@ios_base@std@@CAXPAV12@@Z` com `nargs=1`.** É *static member
   function* (`@@CA` = static + `__cdecl`), então **quem limpa é o chamador**
   (`0x1014ad70 push %esi; call; 0x1014ad79 pop %ecx`). O HLE popava 4 bytes a
   mais a cada `difstream` destruído. Em `LoadDif` (`0x101ee423`) o desvio de 4
   bytes fez o epílogo do `/GS` (`pop ecx/edi/esi/ebx`) ler **um slot acima**:
   `ebx` voltou como `0x7037c240` — o *vbptr* do `difstream`, que é o primeiro
   dword do frame — em vez do FontManager salvo (`0x103ff980`).
   `LoadFont` (`0x101f15d8`) então fez `lea 0x10(%ebx)` e usou **`.rdata+0x10`
   como `std::map`**: `_Lbound` com `root = 0`, nó nulo, comparador com
   `node+0xc = 0x0c` e o spin de 48 M de chamadas.

2. **As tabelas de import adivinham `nargs` para nomes C++ mangled** — e as quatro
   tabelas (`gen/rdx`, `gen/swf`, `gen/all`, `gen/all2`) **discordam entre si para
   o mesmo import** (medido: `??4?$basic_string@GU...@PBG@Z` é 2 na do RendDX9 e 1
   na do SwiffPlayer). Uma segunda entrada errada (`nargs=2` numa `thiscall` de
   **um** argumento) derrubava o frame do *layout de texto* do SwiffPlayer com
   `esp = 0x530008b2` (heap) e terminava em `/GS` `0xC0000409`.

## Medições (não repetir)

### Cadeia do `this` errado

*`MSVDBG=<ret>` imprime `self/sz/a0/a1/esp/ebp/eax/ebx/esi/edi` de cada método
MSVCP chamado daquele endereço de retorno.*

```
# em LoadFont, logo depois do prologue (ebx = this):
[msvdbg] ??0?$basic_string... site=701f1614 ebx=103ff980   <- this correto
# depois de LoadDif (0x101ee423) voltar:
[msvdbg] ??0?$basic_string... site=701f1684 ebx=7037c240   <- vbptr no lugar do this
```

`BFHREG=ebx,0x70000000,0x70500000` (7,7 M linhas) fecha o intervalo:

```
[reg] ebx=f00002d2 at site=701ee654   # dentro do LoadDif: ebx = ponteiro de IAT (legítimo)
[reg] ebx=f0000201 at site=701ee4ab
[reg] ebx=7037c240 at site=701f1684 (was f0000201)   <- a volta do LoadDif
```

E o frame do `LoadDif` explica o valor: `ebp=0x05fee3f8`, `&cookie = ebp-0xc8 =
0x05fee330`, logo `&saved_ebx = 0x05fee33c`; o `difstream` é o **primeiro**
objeto do frame (`~strstreambuf this=05fee348` = objeto + 8), ou seja
`[0x05fee340] = 0x7037c240`. Com 4 bytes a mais de `esp` o `pop ebx` lê
exatamente esse dword.

### Segunda causa (o muro seguinte, agora aberto)

*`ESPCHK=1` (novo, `dispatch.c`) imprime a **primeira** chamada indireta com `esp`
fora de `[0x04000000,0x07000000)` + backtrace **host** (cada função liftada é um
`sub_XXXXXXXX` nomeado).* `IESP=<lo>,<hi>` imprime `site/target/esp/ebp` de toda
chamada indireta feita de dentro da faixa.

```
[espchk] indirect target=70503f12 esp=530008b2 ebp=00000000
  -> sub_70586f0b <- sub_70583240 <- sub_70583bab <- sub_70584cfa <- sub_705857e8 <- sub_70585cf1
[iesp] site=705873ee target=7018a676 esp=05fee6ec ebp=05fee714   <- último são
[iesp] site=701ee3df target=f00002b5 esp=05fee6b8                 <- já dentro do RendDX9
[iesp] site=70586f26 target=70503f12 esp=530008b2 ebp=00000000   <- frame perdido
```

`0x705873ee` é o vcall do SwiffPlayer que pede as métricas de glifo ao Renderer;
o alvo `0x1018a676`/`0x101eec1e` cai em `0x101ee3bd`, que faz

```asm
101ee3c8: cmpl $0x0,0x8(%esp)      ; arg = const wchar_t*
101ee3cf: push %edi                ; SALVA edi (não é argumento)
101ee3d0: push 0xc(%esp)           ; o único argumento
101ee3d9: call *0x1046bbe4         ; ??4?$basic_string@GU...@PBG@Z  (thiscall, 1 arg)
101ee3df: cmpl $0x8,0x18(%edi)     ; usa edi DEPOIS de limpar
101ee3f0: pop %edi
```

e a tabela do RendDX9 dizia `nargs=2` → 4 bytes de stack a mais por chamada, o
`cmpl 0x18(%edi)`/`pop %edi` leem o slot errado e o frame do layout de texto anda
para o heap. (`?substr` do SwiffPlayer, na mesma rodada, tem `nargs=3` **certo** na
tabela do swf e `0` na do rdx — as tabelas discordam import a import.)

## O conserto

1. `win32.c`: a regra de `__cdecl` (`nargs = 0`, o chamador limpa) passou a valer
   também para **`@@CA`** (static member function), não só `@@YA`.
2. `win32.c`: **`mang_nargs()`** — o número de argumentos é derivado do **nome
   mangled**, que descreve a ABI por inteiro:
   - `QAE/QBE/IAE/UAE/...` = `__thiscall` (o chamador **não** limpa);
   - `@@YA/@@CA/@@SA/@@YG/@@CG/@@SG` = `__cdecl`/free/static → **0** (o chamador limpa);
   - retorno de classe **por valor** (`?A...`) = +1 argumento escondido (`this` do retorno);
   - `X` sozinho na lista = `(void)`;
   - lista de parâmetros com **template aninhado** = ambígua → `-1` (mantém a tabela;
     nada é inventado).
   `IMPARGS=1` imprime cada correção (`table=N mangled=M`). Na rodada: 110 correções.
3. `tools/msvc_nargs.py` — o mesmo algoritmo em Python com os 19 casos de teste
   usados para validá-lo (`?substr` 3, `??4...PBG@Z` 1, `?_Ios_base_dtor` 0, `?end@`
   = não sei, etc.).

Sem tocar em `gen/`: as tabelas continuam geradas como estão, e o runtime corrige
na leitura — o mesmo padrão que `win32.c` já usa para `D3DXGetImageInfoFromFileInMemory`,
`LoadLibraryExA`, `wsprintfW`, etc.

## Gate

| | r25 | r26 | **r27** |
|---|---|---|---|
| exit | 124 | 124 | **124** |
| SIGSEGV | 0 | 0 | **0** |
| linhas | 1613 | 1627 | **358 521** |
| `??$?M` girando | 48,2 M em 60 s | idem | **não gira** |
| `??$?M right operand` | sim | sim | **1 ocorrência, outro site, não fatal** |
| texturas | 9 | 9 | **38** (nível r24) |
| UNIMPLEMENTED (nomes únicos) | 33 | 33 | **45** (caminho novo, ver abaixo) |
| `[nullobj]` / `[missing]` / CANNOT OPEN | 5 / 3 / — | 5 / 3 / 42 | 5 / 3 / **50** |
| `[SetTexture]` / `[draw]` | 0 / 0 | 0 / 0 | **0 / 0** |

`right operand` (1×): `ret=0x70584c97` (SwiffPlayer, `map<wstring,...>`),
`b=0x718e54d0 (size=111 res=0)` — objeto de string inválido, **a descida termina e o
run continua** (não é o spin do card; fica registrado para o próximo).

## O que a rodada passou a executar

O front end agora **constrói a UI**: 1 288 `[setctor] sub_00685756` (objetos novos,
`this` crescendo), e o log percorre as strings de settings em ordem
(`metsc_1_8` → `metsc_2_1`, `m_los21`, `m_win22`, `m_brs22`, …) — progresso linear,
não laço. É o caminho que antes morria no spin.

## Próximos muros (medidos agora, não são deste card)

- **`D3DXCreateFontA` segue UNIMPLEMENTED** (`0x70209c5e`, 12 args, out-pointer
  intocado) — chamado de verdade pela primeira vez nesta rodada.
- Buracos de CRT no caminho do RendDX9: `atoi` (`0x70209935`), `srand`
  (`0x70215065`), `rand` (`0x701904cf`), `sscanf_s` (`0x701ec7d5`).
- `D3DXCreateTexture` (`0x7018ba60`), `D3DXLoadSurfaceFromMemory` (`0x7018bae4`),
  `D3DXLoadSurfaceFromSurface` (`0x7011c9b5`); `GlobalMemoryStatusEx`, `GlobalAlloc/Lock`,
  `CreateSolidBrush`/`CreateRoundRectRgn`/`SetWindowRgn`, `Crypt*`, `WinHttpOpen`,
  `EasyWeb!createEasyWebCore`.
- Enquanto `D3DXCreateFontA` devolve 0, `[SetTexture]`/`[draw]` do menu não saem: é
  exatamente o "muro seguinte" que o card anterior previu.

## Ferramentas que esta rodada acrescentou

- `IMPARGS=1` — cada correção de `nargs` derivada do nome mangled.
- `ESPCHK=1` — primeira chamada indireta com `esp` fora da janela + backtrace host.
- `IESP=<lo>,<hi>` — `site/target/esp/ebp` de toda chamada indireta daquela faixa
  (o único jeito de ver um callee **direto** que desalinha a pilha).
- `EBPGUARD_MAX=<n>` — teto de relatórios do `EBPGUARD` (era 6 fixo).
- `MSVDBG` agora imprime `esp/ebp/eax/ebx/esi/edi`, e o aviso de `??$?M` despeja
  o *ring* (`MSRING=1`) das últimas 48 chamadas MSVCP, com `esp` por chamada.
