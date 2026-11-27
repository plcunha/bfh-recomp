# R370–R372 + TFC0MIN — card t_fc0fb2a7: o despacho de LINHA do Console está provado; a parede que sobra é a CLASSE do template

Binário de todas as rodadas: **`/tmp/bfh-r367`** (594 945 072 B, md5
`2c5a35dbd8041e389888c71d779d433a`, o mesmo do R367/R368 do card pai t_97049c84).
`python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`** (intacto, conferido no fim).
Receita: `R290_pair.sh`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, sem `NETMAXP`, `nice -n 19`,
`flock` (1 writer), `pkill -9 -x exe` entre rodadas.

Rodadas: R370A (RUNCON com os dois probes), R371A (`probe_osm` filtrado), R372A (varredura
`HEAPSCAN_EVERY=25` em volta do probe), TFC0MIN (repetição do critério mínimo com TAG única).

Cópias duráveis dos logs desta card: `ev-t_fc0fb2a7/`.

---

## 0. Resultado em uma linha

**O critério mínimo do card está FECHADO por medição**: a linha `run NoSuchProbe_zzz.con` do
`probe_exec_t_dbeaa80c.con` **é despachada e executada**, e o efeito do comando aparece como
`[script] vt+0x18 this=0x10064b00 path="NoSuchProbe_zzz.con"`. O critério **cheio NÃO** fecha — e
**não** por despacho de linha: as 6 linhas do `probe_osm_t_dbeaa80c.con` também são despachadas
(`eax=0` em todas, inclusive `Object.create PROBE_OSM_1`), mas **nenhum objeto da classe é criado**
(`HEAPSCAN` 0xdf90a4 = 0xdfb1f4 = 0xdf9354 = 0 **com os dois controles em 1**) e o próprio
`ObjectTemplate.create` do probe **não acrescenta nada** à população de templates (666 antes,
666 depois). A parede restante é a **classe/instanciação** — card **t_96a7b418** —, não o Console.

---

## 1. Item 1 — medir `eax` por linha, com linha conhecida-boa (FECHADO)

O instrumento pedido pelo card (`GTRACE=0x4947ba` / `0x80a45a`) **não se aplica**: o call site
`0x80dbba` é direto (`e8 9b c8 ff ff`), e `GTRACE` só cobre chamada indireta. O instrumento que
existe e funciona é o wrapper `LINEDBG` de `0x80a45a` (`Console::execLine`), já construído no card
t_97049c84 (rename `sub_0080a45a` no `.o` + wrapper em `bfh_easyweb.c`).

### 1.1 Mesma rodada, mesmo arquivo, linha boa x linha de comando (R368A)

```
[line] #187645 ... "rem [ObjectSpawnerTemplate: WEST_CPNAME_SS_16_Hillside_farm_Tank]" -> eax=00000001
[line] #187646 ... "ObjectTemplate.create ObjectSpawner WEST_CPNAME_SS_16_Hillside_farm_Tank" -> eax=00000000
[line] #187647 ... "ObjectTemplate.activeSafe ObjectSpawner WEST_CPNAME_SS_16_Hillside_farm_Tank" -> eax=00000000
```

Códigos de retorno de `execLine`: **1** = palavra-chave (`rem`), **0** = comando executado,
**2** = falha antes/no lookup (é o que acontecia com 100 % das linhas antes do card pai).
Logo: `eax` **por linha** é mensurável e as linhas do `.con` do nível são despachadas.

### 1.2 Linhas do probe, uma a uma (R371A, `LINEDBG_F=PROBE_`)

```
[line] #209535 ... "ObjectTemplate.create ObjectSpawner PROBE_OSM_1"      -> eax=00000000
[line] #209536 ... "ObjectTemplate.activeSafe ObjectSpawner PROBE_OSM_1"  -> eax=00000000
[line] #209539 ... "Object.create PROBE_OSM_1"                            -> eax=00000000
[line] #209542 ... "ObjectTemplate.create ControlPoint PROBE_CP_1"        -> eax=00000000
[line] #209543 ... "ObjectTemplate.activeSafe ControlPoint PROBE_CP_1"    -> eax=00000000
[line] #209545 ... "Object.create PROBE_CP_1"                             -> eax=00000000
```

Nenhuma linha devolve **2**; o despacho não é o problema.

## 2. Item 2 — "consertar a chave/comparador do mapa" (REFUTADO, nada a fazer)

O mapa de comandos **não** estava vazio nem quebrado: `[0x113199c] = 0x011df1d0`, `_Mysize = 3221`,
`"ObjectTemplate"+"create" -> 0x011fed40`. O que fazia todo comando com argumento devolver **2** era
o HLE de MSVCP90 (`ss >> std::ws` que não andava o cursor + `nargs` da forma manipuladora), corrigido
no card pai t_97049c84 (`msvcp_str.c` + `win32.c`). Esta card **não alterou código-fonte** — só mediu.

---

## 3. Critério MÍNIMO — FECHADO (TFC0MIN, log durável em `ev-t_fc0fb2a7/`)

`RUNCON=probe_exec_t_dbeaa80c.con RUNCON_USE=24 RUNCON_AT=1150` (conteúdo do probe:
`rem …` + `run NoSuchProbe_zzz.con`)

```
[runcon] d=1150 executor=0x011dbd10 vt=0x00e63554 +10=0x0080cb01 +24=0x0080c2c1 +28=0x00808e84 paths=1
[line] #209535 ... "run NoSuchProbe_zzz.con"
  [file] CANNOT OPEN: "mods\bfheroes\NoSuchProbe_zzz.con" -> "./mods/bfheroes/NoSuchProbe_zzz.con" (disp=3 access=0x80000000)
  [file] CANNOT OPEN: "NoSuchProbe_zzz.con" -> "./NoSuchProbe_zzz.con" (disp=3 access=0x80000000)
[script] vt+0x18 this=0x10064b00 path="NoSuchProbe_zzz.con" -> 0x00000000 ret=0081f42a
[runcon]   vt+0x18("probe_exec_t_dbeaa80c.con", 8x"", 0x11dbcf0) -> eax=0x00000001
```

A linha `run` **de dentro** do .con foi despachada (`[line] #209535`) e o **efeito do comando**
apareceu: o handler de `run` chamou o slot `FileManager::vt+0x18` com `path="NoSuchProbe_zzz.con"`
(as duas linhas `CANNOT OPEN` são as duas raízes que o loader tentou — o arquivo não existe de
propósito; o que se mede é a **execução do comando**, não o open).

Controle positivo na **mesma rodada** (`[scan] d=2050`):

```
[scan] d=2050 vt=00d7278c total=1     <- LevelManager (controle +)
[scan] d=2050 vt=00d6fb64 total=1     <- GameClient   (controle +)
[scan] d=2050 vt=00df90a4 total=0     <- ObjectSpawner (o mundo segue vazio: seção 4)
[scan] d=2050 vt=00e9d6ec total=666   <- ObjectTemplate
```

> Nota de proveniência: a primeira medição deste critério foi a rodada `R370A` (07:18–07:22) e o
> log dela foi **sobrescrito** às 07:31 por outro worker do board que reusou `TAG=R370A`
> (`/tmp/<TAG>_client.log` é global). `TFC0MIN` é a repetição com TAG única, mesma receita e mesmo
> binário; a saída acima é dessa rodada.

---

## 4. Critério CHEIO — NÃO FECHADO, com a parede medida (R371A/R372A)

`RUNCON=probe_osm_t_dbeaa80c.con` (6 linhas, sem `if`) → arquivo abre (`eax=1`), 6 linhas
despachadas com `eax=0` (seção 1.2), e mesmo assim:

```
[scan] d=1250 vt=00d7278c total=1     <- controle +
[scan] d=1250 vt=00d6fb64 total=1     <- controle +
[scan] d=1250 vt=00dfb1f4 total=0     <- ControlPoint
[scan] d=1250 vt=00df90a4 total=0     <- ObjectSpawner          <- critério do card
[scan] d=1250 vt=00e06254 total=0     <- PCO
[scan] d=1250 vt=00e1eb3c total=0     <- Camera
[scan] d=1250 vt=00e9d6ec total=666   <- ObjectTemplate (vtable-BASE)
[scan] d=1250 vt=00df9354 total=0     <- ObjectSpawnerTemplate  <- a classe do template
```

### 4.1 O probe não acrescenta NEM template (R372A, `HEAPSCAN_EVERY=25`)

```
d=1000 vt=00e9d6ec total=0        <- antes do GamePlayObjects.con do nível
d=1025 vt=00e9d6ec total=0
d=1050 vt=00e9d6ec total=666      <- templates do nível criados aqui
d=1100 vt=00e9d6ec total=666
[runcon] d=1125 ... vt+0x18("probe_osm_t_dbeaa80c.con", ...) -> eax=0x00000001
d=1125..d=1425 vt=00e9d6ec total=666   <- ESTÁVEL: as 2 ObjectTemplate.create do probe não criam nada
```

Ou seja: `ObjectTemplate.create ObjectSpawner PROBE_OSM_1` devolve **0 (sucesso)** e **não cria
objeto nenhum** — nem da classe pedida (0xdf9354) nem da base (0xe9d6ec). É a mesma família do
defeito que o card pai já nomeou ("a CLASSE do template é ignorada"); esta rodada acrescenta a
medição de que a criação também não acontece. **Card t_96a7b418** (em execução).

---

## 5. Gate / não-regressão

| rodada | CLIT | host faults (driver) | host faults `[fatal]` no log | presents | `[census]` final | `[hle] UNIMPLEMENTED` |
|---|---|---|---|---|---|---|
| R370A | 250 | 754 | 549 | 57 | present 2900: draws=46 ff=46 ui=45 tris=1178 / mat=0 V=P=W=0 | 6 |
| R371A | 230 | 761 | 761 | 53 | present 3220: draws=46 ff=46 ui=45 tris=1100 / mat=0 V=P=W=0 | 6 |
| R372A | 190 | — (cortado) | — | 1440 presents | present 1440: draws=46 ff=46 ui=45 tris=1178 / mat=0 V=P=W=0 | — |
| TFC0MIN | 190 | 514 | 514 | 34 | present 2060: draws=46 ff=46 ui=45 tris=1108 / mat=0 V=P=W=0 | 6 |

* Os **6** `[hle] UNIMPLEMENTED` são **os mesmos do baseline R366A** (`D3DXGetShaderVersion`,
  `D3DXCreateSphere/Cylinder/Box`, `_strlwr`, `string::insert`) — pré-existentes, donos: card
  t_7ed88b2a. Zero introduzidos por esta card.
* PNGs (`matchR370A`, `matchR371A`): `frame_0400 = frame_0900 = 1cfe5fed…`,
  `frame_1400 = frame_2000 = e4f663df…` — os mesmos de sempre; a cena do mundo continua não
  renderizando (`mat=0`, `V=P=W=0`). Critério de render **não** é desta card.
* `python/bf2/__init__.py` `612c2296…` intacto. `[crt] selftest`/`[filetest]` não são exercitados
  sem o knob (o binário é byte-idêntico ao do gate do card pai, que os rodou: PASS / 1 opens 1 failed).

---

## 6. Armadilhas de medição (custaram uma rodada cada)

1. **`AT` é em DISPATCHES, não em segundos.** A ~10 dispatches/s, `CLIT=150` chega só a `d≈1060`:
   `RUNCON_AT=1400` e `HEAPSCAN_AT=1600` **nunca disparam** e a rodada parece "sem efeito"
   (medido: só `[scan] armado: … at=1600` no log, nenhuma varredura). Para `AT≈1400` use
   `CLIT>=230`; para `AT≈1150`, `CLIT>=190`.
2. **`/tmp/<TAG>_client.log` é global.** Outro worker do board usando a mesma `TAG` **sobrescreve**
   o log. Rodada desta card com `TAG=R370A` foi apagada por um worker paralelo às 07:31 — repetida
   com `TAG=TFC0MIN`. Use TAG única por card e **copie** o log para um diretório próprio.
3. **`LINEDBG_MAX` (default 4000) corta cedo**: o boot já emite ~200 mil linhas; filtro
   (`LINEDBG=2 LINEDBG_F=<substr>`) é obrigatório para achar as linhas do probe.
4. **`OBJSCAN`** procura `"WEST_CPNAME_SS_16_"` **na janela 0x01000000..0x18000000**, mas a arena de
   strings do HLE é 0x71000000..0xD0000000 — a varredura não vê o nome. `HEAPSCAN` por vtable é o
   instrumento correto aqui.
