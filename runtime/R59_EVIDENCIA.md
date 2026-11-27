# R59 — POR QUE o `<modes>` do `.desc` não popula o MapInfo: o nome do elemento vira `"modes>"`

Binário: `/tmp/bfh-f3d` == `/tmp/bfh-crt` (594 312 504 B, com as sondas novas).
Baseline da build final (sem env algum, `/tmp/R59_base1.log`): `exit 0`, **0 SIGSEGV**,
**0 `[missing]`**, 35 linhas `SettingsManager.`, 367 `vsprintf_s`, 21 043 189 import calls,
`guest exit(0)`; `python/bf2/__init__.py` intacto (`612c22961dcc64fd13ed129175d6c4f7`, 3562 B);
18270/18275 de pé; 18567 ausente; nada novo em `mods/bfheroes/`.

---

## 1. Resposta curta

O bloco `<modes>` **não é ignorado**: ele nunca chega a ser lido. O leitor de nomes do TiXml
(`TiXmlBase::ReadName` = **0x0078464b**) é o do guest e continua o nome enquanto

```
isalnum(c) || c=='_' || c=='-' || c=='.' || c==':'      (1º caractere: isalpha(c) || c=='_')
```

e a tabela de ctype que o runtime serve ao `bfheroes.exe` (MSVCR90) marca **todo caractere de
pontuação com o bit ALNUM** (`win32_ext.c`, `w32_ctype_mask(..., strict=0)` → linha
`return W32_ISPUNCT|(strict ? … : (W32_ISALNUM|W32_ISGRAPH|W32_ISPRINT));`). Logo:

| tag do `.desc` | nome que o parser vê |
|---|---|
| `<map>` / `<mod>` | **`"map>"` / `"mod>"`** (medido) |
| `<name>` / `<music>` / `<modes>` | `"name>"`, `"music>"`, `"modes>"` |
| `<briefing locid="…">` | `"briefing"` (o espaço termina — mas nunca é visitado) |
| `<mode type="…">` | `"mode"` (idem) |

Medido no binário: `[tixml] rootname(wrapper=… root=0x100cb500) len=4 cap=15 "map>"`
(`/tmp/R59_cmp1.log`, hook do R56 em `sub_0066758c`), e `"mod>"` para o `mod.desc`.

Como o **elemento raiz** já vem com o nome `"map>"`, o `TiXmlElement::Parse` (0x007859ec) não vê
o `>` que fecha a tag: em 0x785ac8 ele pula espaços a partir do `>`… e cai no `<` da PRÓXIMA tag,
trata isso como um atributo, falha (`ReadName` de `'<'`…) e o elemento — e com ele o documento
inteiro — fica **sem filho nenhum**. É por isso que `rec+0x1c` (`<name>`), `rec+0x38`
(`<briefing>`), `rec+0x54` (`<locid>`), `rec+0x70` (`<music>`) e o container de modos ficavam
todos vazios/ZERO, embora o `.desc` **fosse aberto**
(`[file] …Levels\seaside_skirmish\Info\seaside_skirmish.desc`, `al=1`).

## 2. A cadeia exata (o que o R58 já tinha e o que faltava)

O parser do `.desc` é **`0x004aed8b`** — chamado UMA vez por nível de `0x4af7bc`, com

```
f(this = ModInfo (ecx), mod, path, rec)
   arg0@esp+4  = mod   (dono do vetor de níveis: container em +0xfc, dados +0x100/+0x104,
                        elementos de 0xa4)
   arg1@esp+8  = std::string* com "@ROOT@/mods/bfheroes/Levels/"   (só o BASE)
   arg2@esp+0xc= o registro de 0xa4 que está sendo preenchido
```

e o **registro de mapa (0xa4)** é:

```
+0x00 std::string   nome do nível (nome do DIRETÓRIO, é o que o ModInfo::vt+0x20 acha)
+0x1c std::string   <name>        (locid resolvido pelo gerenciador de strings)
+0x38 std::string   <briefing>
+0x54 std::string   <locid>
+0x70 std::string   <music>
+0x8c container de MODOS: dados em +0x90 (begin) / +0x94 (end) / +0x98 (cap),
     entradas de 0x2c (std::string do modo em +0x00, + maptypes)
+0x9c int           <gsid>        +0xa0 byte  <plasma>
```

* dentro do parser, o handler do `<modes>` é o bloco **0x4af126**: compara o nome do nó com o
  literal `"modes"` (`_stricmp` = **0x0085924a**) e, se casar, para cada `<mode` cria um
  `ModeEntry` de 0x2c na pilha (`ctor 0x4b0a00`), copia o atributo `type` e faz
  **`insert(rec+0x8c, &entry)`** em **0x4af48d** (`0x4b1570`);
* o `MapList::find` **0x0048d150** é quem percorre exatamente `begin=+0x90` / `end=+0x94`
  (stride 0x2c, comparando `entry+0` com o modo via `_stricmp`), depois de
  `[0x11df160]->vt+0x48("ModInfo")` → `ModInfo->vt+0x20(level)` = **0x4ae4c5**
  (busca case-insensitive nos registros de 0xa4, container em ModInfo+0xfc/0x100);
* `0x48e15d(maplist,&level,&mode,0,0)` só insere se o `find` casar.

Com o nome do elemento errado, `0x4af126` nunca é alcançado → `rec+0x90/+0x94 = 0` →
`find` = 0 → `append` = 0 → `[maplist+0x3c] = 0` → `0x4e5796` imprime "No maps in maplist" e
`GameServer::start` devolve 0. **É exatamente a medida do R58, agora com causa.**

## 3. A correção (e a medida que a valida)

`win32_ext.c`, no despacho de `isXXX`: quando o **site da chamada** (`c->eip`, que é o endereço de
retorno — `win32_call` já popou o ret) é **0x7843d2** (`isalnum` dentro de `IsAlnum` 0x7843c3) ou
**0x7843bd** (`isalpha` dentro de `IsAlpha` 0x7843ae), responde as classes **ASCII de verdade**
(`isalpha` = `[A-Za-z]`, `isalnum` = `[A-Za-z0-9]`, `>=0x7f` = 1 como no guest). A tabela dos
outros 1 418 chamadores **não muda** — inclusive o scanner de nome de arquivo do engine, que é o
motivo declarado do `w32_ctype_mask` legacy (`!isalnum(c) && c!='_' && c!='.' && c!='/' && c!='\\'`).

Knob: **`READNAMEFIX=1`** (desligado por padrão — ver §5).

Medida (`/tmp/R59_fix2.log`, `READNAMEFIX=1 DESC=1`):

```
[desc] loadfile … path="@ROOT@/mods/bfheroes/Levels/heat/Info/heat.desc" -> al=1
[desc] post rec=0x05feea58 f: nivel="heat" name=""
       briefing="map description for modders maps not localized (english only)"
       f54="LOADINGSCREEN_MAPDESCRIPTION_heat" music="sound/music/menuquiet.ogg"
[desc] post rec=0x05feea58 modes begin=0x100c9e80 end=0x100c9eac cap=0x100c9eac n=1
[desc]      mode[0]="gpm_tdm"
```

Ou seja: **com o nome do elemento certo, o `<modes>` popula o MapInfo** (`n=1`, `gpm_tdm`),
e `<briefing>`/`<locid>`/`<music>` também. Controle A/B (`/tmp/R59_ctl1.log`, default sem a
correção, sonda `MAPADD2=seaside_skirmish,gpm_tdm`):

```
[mapadd2] append("seaside_skirmish","gpm_tdm") -> eax=0x00000000 count 0 -> 0 ; find -> 0x00000000
```

## 4. O muro SEGUINTE (medido, e é outro)

Com a correção ligada o parser passa a chegar no handler do `<name>` (**0x004aeff3/0x4af005**), e
ali há um NULL: `mov eax,ds:0x12a1d68; mov esi,[eax]; add esi,0x3c; … call [esi]` — o
**gerenciador de strings/localização `[0x12a1d68]` ainda é 0** nesta fase do boot (o único write
do global é em **0x40af82**, `mov [0x12a1d68],ebx`, mais tarde):

```
[UNRESOLVED INDIRECT CALL] target=0x00000000  return=0x004af021
    eax=05fee7dc ecx=00000000 edx=00d52ebc ebx=05feea58 esi=0000003c edi=100c99d0
    [nullobj] virtual call on a NULL object: this=00000000
    … sub_004aeff3 + 0x2e
[msvcp] bad string object 0x05fee800 (size=100591732 …) -> empty  [??4 … from 0x004af043]
```

O runtime engole o call, mas ele **não pode ser balanceado** (o nº de argumentos do callee é
desconhecido), então a pilha do chamador sai torta: o parser de `heat` termina, e a entrada
seguinte do scan já vem com o nome vazio → a sequência degenera no laço
`mods/bfheroes/Levels/Info/.desc` (o mesmo que o comentário do `w32_ctype_mask` já registrava) ou
num storm de `[fatal] host fault`. **Consequência prática: não dá para ligar a correção no boot
inteiro sem antes (a) criar/garantir o gerenciador `[0x12a1d68]` antes do scan de `Levels` ou
(b) dar um guard no handler do `<name>` para o caso nulo.** Só depois disso o scan percorre os 16
níveis, `seaside_skirmish` ganha `gpm_tdm` e o `append`/`find`/`0x4e54c0` podem ser medidos de
ponta a ponta (`MAPADD`/`SRVDBG` já estão prontos para isso).

Sondas tentadas para furar isso, com o resultado:
* `MAPPARSE="level,mode"` (chama `0x4aed8b` por fora, com pilha emprestada, `this`/`mod`/`path`
  resolvidos na hora e a correção forçada só durante a chamada): o parse do
  `seaside_skirmish.desc` entra e **não volta** (mesma NULL + pilha torta dentro da chamada
  emprestada) — `/tmp/R59_mp3.log`;
* `XMLNAMEFIX=1` (reimplementação completa do `ReadName` em C no runtime): quebra antes, no
  primeiro elemento com atributo (`??$?M left operand 0x3c20677b is not a string`, `/tmp/R59_fix1.log`);
  ficou como knob para comparar, **default desligado**;
* `MAPADD`/`MAPADD2` (append+find pelo engine): o `MAPADD2` provou o lado do controle (§3) e
  continua válido para medir o gate assim que o scan não descarrilhar.

## 5. Baseline preservado (a correção é opt-in)

`READNAMEFIX` **desligado por padrão**: com ela ligada o boot deriva para o laço/storm do §4, e a
regra do card é o baseline continuar `exit 0` / 0 SIGSEGV / 0 `[missing]`. Baseline da build final
`/tmp/R59_base1.log` (acima). `MAPPARSE`/`MAPADD2`/`DESC=1|2|3` também são env e desligados.

## 6. Sondas novas desta rodada (todas por env, desligadas)

| knob | o que faz |
|---|---|
| `DESC=1` | entrada/saída de **cada** parse de `.desc` (0x4aed8b): `this`, `mod`, `rec`, path, e o registro: nível, `<name>`, `<briefing>`, `<locid>`, `<music>`, begin/end/cap do container de modos + os modos |
| `DESC=2` | + cada `loadfile` (`0x6677bd`, com o caminho real) e cada `insert` de `ModeEntry` (`0x4b1570`, com o modo) |
| `DESC=3` | + cada `_stricmp` (`0x85924a`) com os dois lados — foi assim que o `"map>"` apareceu |
| `MAPADD2="level,mode"` | append (0x48e15d) + find (0x48d150) no instante em que o parser termina aquele nível |
| `MAPPARSE="level,mode"` | chama o parser por fora (pilha emprestada) e mede o gate sem depender do scan |
| `READNAMEFIX=1` | liga a correção do ReadName (classes ASCII nos dois sites 0x7843d2/0x7843bd) |
| `XMLNAMEFIX=1` | liga a reimplementação completa do `ReadName` em C (default off; ver §4) |

Hooks novos (objcopy no `build_f3d.sh`): `sub_004aed8b` (parser do `.desc`), `sub_004b1570`
(insert do `ModeEntry`), `sub_006677bd` (loadfile do desc), `sub_0085924a` (`_stricmp`),
`sub_0078464b` (`ReadName`, só para o knob `XMLNAMEFIX`).
