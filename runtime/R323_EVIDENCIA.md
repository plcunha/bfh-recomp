# R323 — card t_698a6c10: o `0x12b95e0` NÃO era mistério (é `std::operator<<`), e o mount do nível agora responde nas duas formas

Binário final: **`/tmp/bfh-n5`** md5 **`0b6b7e8100fc36ca142dec2887a5bd1a`** (594 900 960 B).
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (intacto).
Rodadas: R323A, R323B, R323C, R323D, R323E, R323F (gate). Servidor `R100_server.py`,
`MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, `flock` do `R290_pair.sh` mantido (1 writer).

**Resumo de uma linha**: o "caminho que colapsa para o número" **não é bug do binário** — é o
nosso HLE do MSVCP90 que não tinha handler para o `operator<<` LIVRE com `std::string`
(`??$?6DU…`); com ele implementado o `oss` do laço passou a montar
`Levels/seaside_skirmish/GameModes/gpm_tdm/16` (antes: só `16`). O defeito do mount foi
consertado **sem knob**: quando o próprio engine monta `Levels/<lvl>/{server,client}.zip`, o mesmo
zip passa a responder na raiz do mod e as entradas são materializadas em `mods/bfheroes/…`.
Entidade continua **0** — o muro seguinte está medido (abaixo), não fechado.

---

## 1. `0x12b95e0` decodificado (a pergunta do card, respondida pela tabela de imports do PE)

Lendo a import directory do `bfheroes.exe` (image base `0x400000`, `.idata` em `0xeb8000`) e
mapeando cada slot de IAT para `dll!mangled`:

| slot | import |
|---|---|
| `0x12b95e0` | `MSVCP90.dll!??$?6DU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA…AAV10@ABV?$basic_string@…` = **`operator<<` LIVRE** `(basic_ostream&, basic_string const&)` |
| `0x12b93fc` | `MSVCP90.dll!??6?$basic_ostream…@F@Z` = membro `operator<<(short)` |
| `0x12b9530` | ctor do `basic_ostringstream` (2 args) |
| `0x12b9524` | `?str@?$basic_ostringstream…` |
| `0x12b9590/9598/959c` | as três formas de `operator+` (`(char*,str)`, `(str,str)`, `(str,char*)`) |
| `0x12b9564` / `0x12b9568` | `?sputn@` / `?sputc@` de `basic_streambuf` |

Ou seja: **nada de "WORD cru como string"**. O `push eax` em `0x5147c5` é o argumento
pré-empilhado do `operator<<(short)` que vem DEPOIS (o MSVC pré-carrega os operandos e usa
`pop/pop` para acertar a pilha entre as chamadas — o `esp` fecha exatamente):

```
0x5147aa  push 1 / push 2 / lea ecx,[ebp-0x1ac] ; call 0x12b9530   -> ostringstream oss(2,1)
0x5147ba  push "/GamePlayObjects.con" (0xd75984)   \
0x5147c5  push (short)N                            | operandos PRÉ-empilhados
0x5147c9  push &[ebp+0x38] = "GameModes/gpm_tdm/"  |
0x5147ca  push [ebp+8]  (prefixo, std::string*)    |
0x5147d3  push &oss                                 /
0x5147d8  call 0x12b95e0   ; oss << *[ebp+8]        (7Frees 1a chamada)
0x5147de  pop ecx / pop ecx
0x5147e0  push eax ; call 0x12b95e0 ; pop/pop       (2a: oss << "GameModes/gpm_tdm/")
0x5147e9  mov ecx,eax ; call 0x12b93fc              (3a: << (short)N  -- arg = 16, que estava na pilha)
0x5147f1  push eax ; call 0x4010d2                  (4a: << "/GamePlayObjects.con", inline 0x402f3a)
0x5147fd  call 0x12b9524  (oss.str()) -> &[ebp-0x7c]
0x514819  [0x11d99d0]->vt+0x1c  = FileManager::exists(path)
```

Fonte reconstruída: `oss << prefixo << "GameModes/gpm_tdm/" << (short)N << "/GamePlayObjects.con";`
(as literais estão em `0xd75978` `"GameModes/"`, `0xd75974` `"/"`, `0xd75984` `"/GamePlayObjects.con"`).

## 2. O defeito era NOSSO: faltava o handler do `operator<<` livre

`msvcp_str.c` só casava o **membro** `??6` (`!strncmp(n,"??6",3)`); `??$?6DU…` (livre) não casava
nenhum ramo e caía no `return 1` final do bloco de streams, **sem escrever e sem mexer no eax**.
Como o `eax` ficava com o `&oss` do `lea` anterior, o encadeamento sobrevivia e só o
`<<(short)` (esse sim tratado, via `%u`) chegava ao texto ⇒ `path="16"`.

Correções (msvcp_str.c):
1. `??$?6` entra na lista `cdecl_op` (é `__cdecl`: `this`=ecx não vale nada);
2. handler novo para `??$?6`: `ostream&` em `[esp]`, operando em `[esp+4]`, append na side table
   do stream (string via `str_valid`/`DATA_EL`/`SIZE`, ou `const char*`);
3. `@F@Z`/`@G@Z` no membro `<<` (`short` com e sem sinal) em vez do `%u` genérico;
4. `?sputn@` agora **escreve e devolve o número de caracteres** (e faz o `ret 8` do
   `?xsputn@`), em vez de devolver EOF: o `operator<<(char const*)` **inline** do exe
   (`0x402f3a`, único call site de `?sputn@` = `0x402fe2`) faz `cmp eax,edi(n) / je ok /
   senão badbit`, então com `-1` ele punha o stream em badbit e o frame de `0x402f3a` ficava
   8 bytes torto (o `__SEH_epilog4` restaurava `ebx/esi/edi` dos slots errados).

**Medido (antes → depois)**, no `open` que o laço faz (`LEVELS_STACK`/FILEDBG):

```
antes  (R321A/R322A): [file] open() path="16"        outSize=0   (5x: 16/32/48/64/128)
depois (R323B/C/F):   [file] open() path="Levels/seaside_skirmish/GameModes/gpm_tdm/16"
                      idem …/32 …/48 …/64 …/128
```

Ou seja: o prefixo (`Levels/seaside_skirmish/`) e o miolo (`GameModes/gpm_tdm/`) agora são
escritos. Falta o último segmento `"/GamePlayObjects.con"`, que é escrito pelo caminho **inline**
de `0x402f3a`: ele resolve o `streambuf` pela **vbtable** do objeto
(`eax=[esi]; eax=[eax+4]; ecx=[eax+esi+0x28]`), e o nosso vptr primário falso
(`0x0E000000`, página de slots → `ss_stub_fn`) não fornece esse subobjeto ⇒ `ss_find(ecx)` erra
⇒ `sputn` devolve 0 ⇒ badbit. **É o próximo conserto de 1 linha** (dar um `rdbuf` válido na
vbtable do stream, ou fazer o `?sputn@` cair no único stream vivo quando o `ecx` não resolve).

## 3. Defeito do mount: consertado SEM KNOB, e os dois caminhos vivos ao mesmo tempo

`fileio.c`:
- `pm_note_level_zip()` (+ export `bfh_pack_add_level_root`), chamado pelo wrapper do
  **`FileManager::mountArchive` (0x805922)** em `bfh_easyweb.c`: quando o próprio engine monta
  `Levels/<lvl>/{server,client}.zip`, o MESMO zip é registrado como mount **raiz** (`root=1`,
  `moddir="mods/bfheroes"`). Nenhum env: o `PACKLEVEL` fica redundante (mantido por compat).
- `pack_resolve`/`pack_materialize`: para mount raiz, a **entrada** é o caminho sem o diretório do
  mod e o arquivo é **materializado em `mods/<mod>/…`** — que é exatamente o nome que o
  FileManager do engine pede depois (`mods/bfheroes/GameModes/…`). Antes o `PACKLEVEL`
  extraía em `./GameModes/…` (raiz do jogo), então `exists=1` mas a leitura seguinte dava MISS.

**Medido (R323B, `FMDBG=1300`)** — matriz do próprio FileManager, antes × depois:

```
                                       antes            depois
GameModes/gpm_tdm/16/GamePlayObjects.con   exists=0 ""  ->  exists=1 "mods/bfheroes/GameModes/gpm_tdm/16/GamePlayObjects.con"
Roads/dirtroad01_compiled.mesh             exists=0 ""  ->  exists=1 "mods/bfheroes/Roads/dirtroad01_compiled.mesh"
Levels/seaside_skirmish/Init.con           exists=1     ->  exists=1   (não regrediu)
Levels/seaside_skirmish/StaticObjects.con  exists=1     ->  exists=1
Levels/seaside_skirmish/Roads/…mesh        exists=1     ->  exists=1
StaticObjects.con / InitLogic.con (raiz)   exists=0     ->  exists=0   (não estão no zip)
```

E no log da rodada:
```
[pack] level zip na RAIZ: mods/bfheroes/Levels/seaside_skirmish/server.zip (moddir="mods/bfheroes")
[pack] level zip na RAIZ: mods/bfheroes/Levels/seaside_skirmish/client.zip (moddir="mods/bfheroes")
[pack] … server.zip: mods/bfheroes/GameModes/gpm_tdm/16/GamePlayObjects.con (73639 bytes)
[pack] … client.zip: mods/bfheroes/Roads/dirtroad01_compiled.mesh (15478 bytes)
```
⇒ **os dois caminhos valem ao mesmo tempo**: `Levels/<lvl>/…` (Init.con, StaticObjects.con,
CompiledRoads do próprio nível) e raiz (`GameModes/…`, `Roads/…`).

## 4. Entidade: continua 0 — e o muro seguinte está medido

```
[scan] d=1300/1500/1700  ControlPoint 00dfb1f4 / SpawnPoint 00dfa5b4 / ObjectSpawner 00df90a4
                         PCO 00e06254 / 00e02d74 / 00dee6ec   ->  total=0 em todos
[census] present 1900: draws=82 ui=81 lines=1 tris=1550 | mat=0 | xform V=0 P=0 W=0
SetTransform: 0 ocorrências
```

O engine chega até o fim do `startLevel`:

```
[vsprintf_s] "GameModes/gpm_tdm/16/"            <- 0x514f63, o caminho CORRETO (o card já sabia)
[vsprintf_s] "CustomItemObjectTemplate"
[file] open() path="Levels/seaside_skirmish/Init.con"      -> HIT (0x515578 loadTemplates)
[file] open() path="Levels/seaside_skirmish/StaticObjects.con" -> HIT
[file] open() path="Levels/seaside_skirmish/InitLogic.con" -> HIT na 1a, MISS na 2a (outSize=0)
Rede/HTTP/texturas do menu continuam (o nível não "morre": só não instancia nada)
```

e **não** há `[file] open()` do `GamePlayObjects.con` feito pelo engine. Três medidas novas para
o próximo card:

1. **O call do Console em `0x515072`** (`[0x112fe80]->vt+0x24(path, 8 strings)`) é
   incondicional no binário, mas `BFHSITE=515072` **e** `515075` não imprimem nada — e
   `sub_0080c2c1` (= `vt+0x24`, `.?AVOldConsole@io@hfe@dice@@` vt `0x00e63554`) **está em
   `fntab`**, logo a chamada é **fast path (`g_dtab`)** e o `BFHSITE` (que só amostra
   `dispatch_indirect`) não a vê. Não conclua "não foi chamado" sem `GTRACE=0080c2c1`.
2. **`FileManager::vt+0x18` (0x804abf) NÃO é o abridor de script**: knob novo **`SCRDBG=1`**
   (wrapper em `bfh_easyweb.c` + `objcopy` do `shard_0053` no `build_f3d.sh`) mostrou 3011
   chamadas, **primeiro argumento vazio**, cada uma devolvendo um objeto novo de heap. Nenhum
   caminho `.con` chega ali — o `0x81f407 -> [eax+0x18](path,2,0,2)` do console aponta para
   outro método (ou o `path` em `[ebp+0x70]` está vazio quando chega lá).
3. `?sputn@` de `0x402fe2` resolve o streambuf pela **vbtable** (ver §2) — é o mesmo conserto
   que fecha o último segmento do caminho do laço.

## 5. Gate de não-regressão (receita do card, sem knobs novos)

**R323F** em `/tmp/bfh-n5` (`0b6b7e81…`):

```
host faults: 531        (baseline 516; faixa das rodadas anteriores 495..537)
presents:    31         (60 … 1860; baseline 32)
[census] present 1900: draws=82 ui=81 lines=1 tris=1550 | mat=0 | xform V=0 P=0 W=0
SetTransform: 0 ocorrências
[faulttotal] não impresso  (não atingiu o teto)
python/bf2/__init__.py = 612c22961dcc64fd13ed129175d6c4f7
```

Rodadas da série: R323A 521 / 31 · R323B 519 / 31 · R323C 535 / 32 · R323D 507 / 32 ·
R323E 529 / 31 · R323F 531 / 31. Sem regressão mensurável.

## 6. Instrumentos (novos/usados)

| knob | o que faz |
|---|---|
| `SCRDBG=1` | loga **toda** chamada de `FileManager::vt+0x18` (`0x804abf`) com o 1º argumento e o eax |
| `FMDBG=<d>` | (do card anterior) matriz `exists`/`open` do FileManager real, 11 caminhos nas duas formas |
| `FILEDBG=1` | loga `FileManager::open` (vt+0x50) com path/flag e o caminho resolvido |
| `BFHSITE=<site>` | `this`/vtbl/target de UMA chamada indireta — **só pega `dispatch_indirect`**, não o fast path |
| `HEAPSCAN` / `CENSUS` / `SRVDBG` / `LVDBG` | varredura por vtable na heap, census do frame, mounts, flags do startLevel |

## 7. O que ficou aberto (para o próximo card)

1. Fechar o último segmento do caminho do laço (`"/GamePlayObjects.con"`): dar `rdbuf` válido na
   vbtable do stream falso **ou** fallback no `?sputn@` quando `ss_find` erra. Critério:
   `[file] open() path="…/16/GamePlayObjects.con"` saindo do laço (call site `0x514819`).
2. Provar se `0x515072` é chamado (`GTRACE=0080c2c1` + contagem) e o que `0x80c2c1` faz com o
   caminho: ele copia `arg0` para `[ebp+0x70]` (copy-ctor `??0?$basic_string…QAE@ABV01@@Z`, que
   o HLE trata), trima com `0x8596b4`, e chama `0x81f407`; `0x80c3a7` testa `byte[console+0x11c]`
   (com prefixo do console em `+0x120`).
3. Se o script for executado e não criar entidade, o próximo suspeito é o interpretador de
   `.con` (`0x80da32` monta `istringstream` e lê linha a linha) — há HLE de `getline`/`>>`/`eof`
   em `msvcp_str.c` que já foi fonte de spin antes.
