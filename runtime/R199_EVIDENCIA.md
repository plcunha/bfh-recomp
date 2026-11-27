# R199 — o laço de paginação em `sub_0085984e+0x8e4`: a `std::string` que ele percorre é LIXO porque o `operator<<(ostream&, const char*)` do exe devolve `esi/ebx/edi` trocados

Card **t_c539c993**. Rodadas: **R190A** (gate com `MANIPARG=1` + `STRDUMP`), **R191A** (idem, sem `FAULTSTOP`),
**R192A/R193A** (A/B `MANIPARG` ligado/desligado + `R3GUARD`), **R194A/R195A** (`REGRANGE` dentro do frame),
**R196A** (`REGRANGE` no `operator<<`), **R197A** (`REGRANGE` no próprio laço), **R198A** (guarda de ABI no
prólogo EH e no `operator<<`), **R199A** (o conserto `OPSAVEREG=1` + gate completo).

Binários: `/tmp/bfh-r190..r199` (o gate `/tmp/bfh-crt` **intocado**, md5 `aef767ff4f507665567ddd2e9dd87597`).

---

## 0. Resultado em uma linha

O laço `for (cur = src->begin(); cur != src->end(); ++cur)` de **`sub_0085984e`** (o escapador de mensagem
do EABackend, chamado por `sub_0078dda8` em `0x78de0d` / `0x78deae`) **não percorre uma string**: o objeto
`src` que ele recebe é **lixo**, porque `sub_004010d2` — o thunk `jmp 0x402f3a` do próprio exe, que é o
`std::operator<<(ostream&, const char*)` — **devolve `esi`, `ebx` e `edi` trocados em toda chamada**, e
`sub_0078dda8` guarda o `this` da mensagem em `esi` e o usa DEPOIS do call (`c->edx = esi+0x10`).
Com o conserto (`OPSAVEREG=1`, restaura os três na fronteira — mesma política do `msvcp_guarded`), o mesmo
call site passa a entregar o objeto **real**: `src=0x14aeae80`, uma `std::string` com `"BFHeroes Server"`
(tamanho `0x0f`), e o laço termina na 15ª iteração. **Classe 2 do card** (derrapagem de registrador —
a família do R180), medida, não inferida.

---

## 1. O que é `sub_0085984e+0x8e4` (item 1 do card)

`sub_0085984e` (shard 0014, 101 instruções) é chamado duas vezes por **`sub_0078dda8`**:

```
0x78de02  call [0x12b95e4]      ; MSVCP90!operator<<(ostream&, int)      (a mensagem)
0x78de0d  sub_0085984e(c)       ; ecx = &tmp_string (ebp-0x2c), edx = esi+0x10   <- 1ª string
...
0x78dea3  call [0x12b95e4]
0x78deae  sub_0085984e(c)       ; edx = esi+0x2c                                <- 2ª string
```

e o corpo é um **escapador**: monta um `basic_ostringstream` (0x12b9530), percorre a string de entrada e,
para cada caractere, troca `\t \n \r \" ' :` (o switch em `L_0085989b`, casos 8/9/10/11/0x15/0x3a) por uma
sequência de escape (`0xe76a60..0xe76a78`), e no fim copia para a string de saída com `?str@` (0x12b9524).

**O laço e a condição de parada** (lift de `shard_0014.c`, idêntico em `gen/all` e `gen/all2`):

```
L_00859887:  eax = ebp-0x28; push; ecx = edi; call [0x12b957c]   ; MSVCP90!?end@basic_string
             ecx = [ebp-0x18]                                    ; o CURSOR
             cmp ecx, [eax+4]                                    ; == end() ?
             je  L_00859915                                      ; -> sai do laço
L_0085989b:  ecx = (ecx & ~0xff) | MR8(ecx)                      ; lê UM byte  <- +0x8e4, o rip do spin
             ...switch no caractere...
             [ebp-0x18]++                                        ; avança 1 byte
             goto L_00859887
```

Ou seja: **cursor em `[ebp-0x18]`, passo `+1`, limite = o iterador de `?end@` da MESMA string**
(o `?begin@` está em `0x12b9578`). Por isso o rip que falha é sempre o mesmo (`+0x8e4`, a leitura do byte) e
o endereço que falta anda **0x1000 por fault**: é a travessia de página de uma varredura byte-a-byte sobre
uma região não commitada — *paging*, não crash.

Medições de apoio (R197A, `REGRANGE=85984e,859940`, string vazia nessa rodada):

```
??0?$basic_ostringstream site=00859878 esp=05feeb94 ebp=05feec54 d=ffffff40
?begin@basic_string      site=00859887 esp=05feeb98 ...
?end@basic_string        site=00859893 esp=05feeb98 ...
?str@basic_ostringstream site=00859924 esp=05feeb98 ...
??_D?basic_ostringstream site=00859937 esp=05feeb9c ...
```

e as contas de `esp` entre dois imports consecutivos dão **`nargs` = 2 para o ctor**, **1 para `?begin@`**,
**0 para `?end@`** — este último é o valor da tabela (`impargs.c` diz **4**; a DLL diz `ret 4`, ver §5), e é
uma segunda fonte de deriva **dentro do laço** (4 bytes por iteração) quando o caminho é o que itera.

---

## 2. O `src` é lixo — e é lixo **diferente em cada rodada** (o muro do card)

`STRDUMP=1` (novo, `t47_probe.c`) imprime, na entrada de `sub_0085984e`, `ecx` (destino), `edx` (a fonte) e
os dwords crus do objeto. Com `MANIPARG=1` e **sem** o conserto:

| rodada | `src` | alinhado? | conteúdo |
|---|---|---|---|
| R191A | `907c2c32` | não | tudo zero |
| R193A | `56816f5f` | não | tudo zero |
| R194A | `06b19639` | não | tudo zero |
| R195A | `ca49367a` | não | tudo zero |
| R197A | `2011c93e` | não | tudo zero (caiu na faixa do heap) |
| R186A (card anterior) | `0x48dc5xxx` | — | página com dados velhos ⇒ **laço infinito** |

`src` **tem** de ser `esi+0x10` com `esi` = `ecx` da entrada de `sub_0078dda8` (= `this+0x30`, um objeto de
heap alinhado). Zero ou lixo ⇒ `begin()/end()` de um objeto que não existe: quando a página está zerada o
laço sai na primeira comparação (por isso o gate passou de 480 nas rodadas novas), e quando a página tem
dado velho o "end" é enorme e o laço varre páginas para sempre (o R186A).

---

## 3. Quem troca o `esi` (medido, R192A→R198A)

`R3GUARD=1` (novo) é a guarda de ABI do R180 aplicada aos frames da cadeia, com o **endereço de retorno** na
entrada (o `guest_backtrace` heurístico confunde frames de `__EH_epilog3` com callers):

```
R194A: [t47] R3 enter sub_0078e3b8 ret=0066c0ad ecx=14aef980 esi=14aef980   <- `this` VÁLIDO
       [t47] R3 enter sub_0078dda8 ret=0078e3fd ecx=14aef9b0 esi=14aef980   <- ecx = this+0x30, correto
       [t47] strfmt #0 ret=0078de0d dst=05feecec src=06b19639               <- mas src é lixo
```

`R195A`, `REGRANGE=78dda8,78ded4` (todo import chamado de dentro do frame):

```
??0?$basic_ostringstream  site=0078ddcf esp=05feec54 ebp=05feed18 esi=14af5ae0   <- já não é o `this`
??6?$basic_ostream ...H@Z site=0078de02 esp=05feec58 ebp=05feed18 esi=ca49366a   <- e piora
```

`R198A`, com a guarda em cada callee (incluindo os dois prólogos EH e o thunk), **uma linha nomeia o
culpado**, e ela se repete em toda chamada:

```
[t47] R3 ABI sub_004010d2 changed callee-saved:
      esi f00000fe->a5f605e0  ebx 05fed3dc->05fed3f8  edi 05fed3f8->00000004
[t47] R3 ABI sub_004010d2 changed callee-saved:
      esi a5f605e0->a5f605e8  ebx ...                  edi ...
```

`sub_004010d2` não é uma função do jogo: é o **thunk de 5 bytes `jmp 0x402f3a`** (o lift segue o `jmp` e
incorpora o corpo). `0x402f3a` é o `std::operator<<(ostream&, const char*)` **compilado dentro do exe**
(prólogo `/GS`+EH `0x8adf5a`, epílogo compartilhado `0x8adfff`), e os valores que ele deixa nos três
callee-saved são **ponteiros para `.rdata`** (`0xa5f605e0`, `0xa5f60510`, ... = literais do jogo) — é o
mesmo sintoma do R180 (epílogo popando os slots errados), só que a deriva está **dentro** desse frame.
`sub_0078dda8` chama `sub_004010d2` duas vezes antes de `oss << ...` e guarda o `this` em `esi`:
depois do call, `c->edx = esi+0x10` aponta para `.rdata`, e o escapador recebe o lixo do §2.

---

## 4. O conserto e o A/B (R199A)

`t47_probe.c`, `OPSAVEREG=1` (OFF por default): restaura `esi/ebx/edi` na fronteira de `sub_004010d2` —
exatamente o que `msvcp_guarded` (win32.c:1828) já faz para **todo** import do MSVCP90, e pelo mesmo motivo
("Every MSVC function preserves ebx/esi/edi"). Não é corte artificial: é a ABI que o corpo liftado viola.

```
R199A (MANIPARG=1 OPSAVEREG=1 STRDUMP=1 DRAWSEQ=1400 GLDUMP=600,1200,1800):
  [t47] strfmt #0 ret=0078de0d dst=05feecec src=14aeae80 heap
        dwords: 00000000 00000000 00000000 00000000 00000000 00000000 0000000f 00000000
                65484642 73656f72 72655320 00726576
  ->  src ALINHADO e no heap; +0x18 = 0x0000000f (tamanho 15) e +0x20 = "BFHeroes Server" (buffer SSO)
  ->  o laço do §1 compara begin/end de uma string de 15 bytes e TERMINA.
```

E a rodada segue muito além do muro: `present=480 → 540 → ... → 1380 → 1440` (o último present é
`present=1440`, 16,9 fps), **sem nenhum spin de paginação em `sub_0085984e`** — o laço não "foi cortado",
ele não tem mais o que percorrer.

| rodada | binário | knobs | último present | `src` do escapador |
|---|---|---|---|---|
| R186A (card anterior) | `/tmp/bfh-r181` | `MANIPARG=1` | **480** | página com dado velho ⇒ laço infinito |
| R190A | `/tmp/bfh-r190` | `MANIPARG=1 STRDUMP FAULTSTOP=300` | **900** (morto pelo `FAULTSTOP`) | lixo |
| R191A | `/tmp/bfh-r191` | `MANIPARG=1 STRDUMP FAULTMARK` | **1400** | lixo |
| R195A/R198A | r194/r198 | `MANIPARG=1 STRDUMP R3GUARD REGRANGE` | 1380 | lixo + `R3 ABI sub_004010d2` |
| **R199A** | `/tmp/bfh-r199` | **`MANIPARG=1 OPSAVEREG=1`** | **1440** | **`0x14aeae80` = `"BFHeroes Server"` (15 B)** |

---

## 5. Segundo achado, medido: `?begin@`/`?end@`/`??1?$basic_string` com `nargs` errado

Ferramenta nova **`tools/msvcp_ret.py`**: lê a tabela de export do `msvcp90.dll` real, segue o forwarder e
imprime o `ret N` do epílogo (a única fonte de verdade para `nargs`):

```
??6?$basic_ostream@...QAEAAV01@H@Z   ret 4   => 1     (o mangled dá 1; a tabela gerada diz 0)
??6?$basic_ostream@...P6AAAVios_base@1@AAV21@@Z@Z  ret 4 => 1   (o mangled dá 4! MANIPARG=1 corrige)
?begin@?$basic_string@...QBE?AV...XZ ret 4   => 1     (a tabela gerada diz 4)
?end@?$basic_string@...QBE?AV...XZ   ret 4   => 1     (a tabela gerada diz 4, e o `mang_nargs` não sabe ler)
?sputc@basic_streambuf...QAEHD@Z     ret 4   => 1     (ok)
?setstate@basic_ios...QAEXH_N@Z      ret 8   => 2     (ok)
?str@basic_ostringstream...QBE?AV... ret 4   => 1     (ok)
```

`?sputn@basic_streambuf...QAEHPBDH@Z` = 2 na tabela e `ret 8` na DLL ✔ (o caso documentado no
`msvcp_str.c` é outro: o forwarder `xsputn`).

Ou seja: além da deriva de registrador, o **próprio laço** tem 12 bytes de over-pop por iteração
(`?end@` 4 em vez de 1) e o `operator<<(int)` da mensagem está com 0 em vez de 1. Os dois são correções
mecânicas (`fix[]` do `win32.c`, como já se faz com `WSARecv`, `D3DXCreateEffect`, ...), **não aplicadas
neste card** — o card pedia o laço terminando, e ele termina com o objeto certo (§4). Ficam nomeadas com
medida para o próximo.

---

## 6. Item 4 do card: `sub_0069a970` com `edi=0x6991e5`

Não apareceu em nenhuma rodada com `MANIPARG=1` (R190A..R199A: **0 alarmes de container, 0 violações de
ABI do R180**). Com `MANIPARG=0` (R192A) também não — a corrupção do R180 precisa daquele formato de
chamada (`oss << manip`) e não é mais atingida nesse caminho. Resposta: **com `MANIPARG=1` ele não volta**;
o que sobra é o vizinho `??6?...@H@Z` (int), que o `mang_nargs` já resolve (=1), e o `?end@` (§5).

---

## 7. Arquivos e invariantes

```
t47_probe.c       STRDUMP (entrada do escapador + guest_backtrace) e R3GUARD (guarda de ABI com
                  endereço de retorno) + OPSAVEREG (restaura esi/ebx/edi na fronteira de sub_004010d2)
main.c            FAULTMARK=<n>: mesmo contador do FAULTSTOP, imprime estado do guest + locals do frame
                  e NÃO mata (o FAULTSTOP mata no n-ésimo fault e por isso não serve para medir spin)
win32.c           IATWHO=lista,separada,por,virgula (impargs)
build_f3d.sh      hooks novos (todos com .pristine + rename idempotente):
                  0014 sub_0085984e, 0037 sub_0078e3b8, 0030 sub_0078dda8, 0020 sub_004010d2,
                  0057 sub_008adf27, 0058 sub_008adf5a, 0062 sub_0040329c, 0044 sub_0059e69a,
                  0039 sub_00687443
tools/msvcp_ret.py  (novo) `ret N` dos exports do msvcp90.dll = a verdade do nargs
tools/iat_map.py    corrigido: ILT entry sem VA/RVA válido agora é pulada (a tabela do exe é a do
                    packer, sem diretório de import; o `IATWHO` do runtime é quem resolve)
```

Invariantes: `MAPA=4 MAPB=4`, sem `NETMAXP`, `FORCEJOIN_QUIT=0`, `pkill -9 -x exe` entre rodadas,
`nice -n 19`, `python/bf2/__init__.py` md5 **`612c22961dcc64fd13ed129175d6c4f7`** intacto,
`/tmp/bfh-crt` md5 **`aef767ff4f507665567ddd2e9dd87597`** intacto.

| log | o que tem |
|---|---|
| `/tmp/R198A_client.log` | `R3 ABI sub_004010d2 changed callee-saved` (a prova) |
| `/tmp/R199A_client.log` | `strfmt #0 ... src=14aeae80 heap` + `"BFHeroes Server"` + `present=1440` |
| `/tmp/R195A_client.log` | `REGRANGE` dentro de `sub_0078dda8` (esi por import) |
| `/tmp/R197A_client.log` | `REGRANGE` dentro de `sub_0085984e` (esp por import = nargs medido) |
