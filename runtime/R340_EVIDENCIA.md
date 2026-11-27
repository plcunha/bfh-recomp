# R340–R347 — card t_dbeaa80c: o `GamePlayObjects.con` do modo **abre e é lido por inteiro** (73 639 B); o que falta é a *execução das linhas*

Binários: **`/tmp/bfh-r334`** = **`/tmp/bfh-m40`** (594 927 328 B,
md5 **`5f94848f02045aba11b795ee358ab773`**) nas rodadas R340A–R344A; **`/tmp/bfh-n12`**
(594 936 208 B, md5 **`52daeb722bf55978554e45ae13ca0194`**, build do card vizinho t_5b4f909d,
que tem o print dos slots do objeto-entrada) em R345A–R347A. `python/bf2/__init__.py` = **`612c22961dcc64fd13ed129175d6c4f7`**
(intacto). Servidor `R100_server.py` `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, `flock` de
`R290_pair.sh` respeitado (1 writer), `nice -n 19`.

Rodadas: **R340A** (base), **R341A** (`CGLSRV=1`), **R342A** (sonda `Object.create`),
**R343A** (sonda `run`), **R344A** (GTRACE nos slots do objeto-entrada *de arquivo de host*),
**R345A/R346A/R347A** (binário com o print do objeto-entrada; GTRACE nos slots da classe
*archive*; controle positivo do HEAPSCAN).

## Resultado em uma linha

O título do card está **refutado por medição**: o laço entrega o caminho completo, o
`FileManager` resolve o 16, o console abre **e lê 73 639 B** do `GamePlayObjects.con` — mas
0 objetos são criados, porque o `.con` só instancia coisa dentro de `if v_arg1 == host`
(v_arginha = o rótulo `host`/`client` de `0x514d8b`) **e** porque as linhas lidas não chegam a
ser despachadas (nenhum objeto da classe ObjectSpawner fica vivo — medido com controle positivo do HEAPSCAN).

## 1. O caminho está completo e o 16 resolve (itens 1 e 2 do card)

R340A (`FILEDBG=1`, sem knob de mount):

```
[probe] str() ret=00514809 sz=64 "Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"
[file] open() this=0x10064b00 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" flag=0 ret=00803ea4
[file] open() -> al=44 outSize=64 out="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"   <-- HIT
[probe] str() ret=00514809 sz=64 ".../32/GamePlayObjects.con"   -> [file] open() -> al=44 outSize=0 out=""   MISS
[probe] ... 48 / 64 / 128                                      -> outSize=0                               MISS
```

`[probe] str()` é a instrumentação em `0x514809` (o `ostringstream::str()` do próprio laço).
Ou seja: o conserto de `msvcp_str.c` (`??$?6` livre + `?sputn@` que escreve e devolve o número
de chars) **fechou os itens 1 e 2**: o `open` recebe `…/16/GamePlayObjects.con` e o teste dá
**HIT**; 32/48/64/128 são MISS porque essas pastas não existem no `server.zip` (só `16`).

## 2. O console abre o `.con` **e lê o arquivo inteiro**

O passo `0x515072` (`[0x112fe80]->vt+0x24` = `0x80c2c1`, OldConsole) abre por
`0x81f407 -> FileManager::vt+0x18` (0x804abf) e recebe uma **entrada de classe própria**:

```
[script] vt+0x18 this=0x10064b00 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" -> 0x16a3f6a0 ret=0081f42a
[script]   obj=16a3f6a0 committed=1 vt=00e70b14 +4=00000001 +8=14ffac50 +c=1500b578
           | vt+10=00840d30(lift) vt+14=00840e9e vt+38=00840ce3(lift)
```

`vt+0x38` = `0x840ce3` (`mov eax,[ecx+0xc] ; mov eax,[eax+0x1c]` = tamanho da entrada na
archive) e `vt+0x10` = `0x840d30` (leitura). GTRACE nesses dois (R346A), na entrada do
`GamePlayObjects.con` (`0x16a4d4e0`):

```
[gt]> 00840ce3 ret=0080c54e ecx=16a4d4e0 ...
[gt]< 00840ce3 eax=00011fa7            <-- 73 639 B (tamanho exato da entrada no server.zip)
[gt]> 00840d30 ret=0080c56f ecx=16a4d4e0 a1=16a5f160 a2=00011fa7
[gt]< 00840d30 eax=00011fa7            <-- leu os 73 639 B para o buffer
```

R347A repete: `... ecx=16a3bce0 a2=00011fa7 -> eax=00011fa7`. O `StaticObjects.con` do nível
idem (`0x1c08a` = 114 826 B). **O texto do script está na memória do processo.**

Correção de instrumento: `GTRACE` em `0x835f9b/0x836968` (R344A) não vê nada dessas entradas
porque essas são as slots da classe *arquivo de host* (`vt=0x00e6f4e4`, usada pelos `.con` de
`settings/`, que devolvem `eax=0x256e` etc.). A classe de um `.con` servido por **mount** é
`0x00e70b14`. Quem procurar "por que o `.con` não abre" pelo slot antigo vai concluir errado.

## 3. Por que 0 objetos: `if v_arg1 == host` (cadeia do `v_arg1`, com endereços)

No `GamePlayObjects.con`, **as 62 linhas `Object.create` estão todas dentro de 5 blocos
`if v_arg1 == host`** (linhas 400–696, 1730–1779 do arquivo); os 114 `ObjectTemplate.create`
são incondicionais.

O `v_arg1` é gravado em `0x80c809`: `Console::setVar("v_arg1", arg2)` (`0xe63044` = "v_arg1";
`0xe6303c` = "v_noArg"; `0x12b95bc` = `operator+`; `call *0x3c(vt)` = setVar). Imprime o mapa
0x80c70f..0x80c791 para contar os argumentos não vazios. A ordem real da chamada é
`(path, arg2..arg10)` — `arg2` cai em `[ebp+0x9c] -> -0x50` e é exatamente o que vai para
`v_arg1`; `arg3..arg9` (vazios) vão para `v_arg2..v_arg5`+.

`arg2` é o rótulo que o `startLevel` escolhe em `0x514d8b`:

```
0x514d87  mov (%ebx),%eax ; mov %ebx,%ecx ; call *0x158(%eax)   <- 0x50edbe = mov al,[ecx+0x51]; ret
0x514d91  movl $0xd75b90,0x10(%ebp)                              <- "host" (default)
0x514d98  test %al,%al ; jne 0x514da3                            <- al != 0 -> fica "host"
0x514d9c  movl $0xd75b98,0x10(%ebp)                              <- al == 0 -> "client"
```

Medido: no cliente `byte[cgl+0x51]` = **0** (label `client`). Com **`CGLSRV=1`** (knob do card
t_49baaf1c, que escreve esse byte antes do `loadLevel`) o log imprime
`[cglsrv] d=900 byte[cgl+0x51] 0 -> 1 (rotulo "host")` **antes** do `startLevel` (que roda em
d=1050, R341A/R347A) — logo o rótulo lido é `host` e o bloco `if v_arg1 == host` deveria rodar.

## 4. Mesmo com o rótulo `host`, as entidades continuam 0 — com controle positivo

R347A (`CGLSRV=1`, `HEAPSCAN=00d7278c,00d6fb64,00dfb1f4,00dfa5b4,00df90a4,00e06254,00e1eb3c,00dee6ec`):

```
[scan] d=1200 vt=00d6fb64 obj=14939920 ...            <- GameClient        (controle)
[scan] d=1200 vt=00d7278c obj=1493bd60 ...            <- LevelManager     (controle)
[scan] d=1200 vt=00d7278c total=1
[scan] d=1200 vt=00d6fb64 total=1
[scan] d=1200 vt=00dfb1f4 total=0     ControlPoint
[scan] d=1200 vt=00dfa5b4 total=0     SpawnPoint
[scan] d=1200 vt=00df90a4 total=0     ObjectSpawner
[scan] d=1200 vt=00e06254 total=0     PlayerControlObject
[scan] d=1200 vt=00e1eb3c total=0     Camera
[scan] d=1200 vt=00dee6ec total=0
```

Sem o controle, `total=0` não distinguiria "não há objeto" de "varredura quebrada". Com ele, a
conclusão é medida: **não existe nenhum objeto com a vtable `0xdf90a4` (ObjectSpawner) — nem instância, nem
template dessa classe** — apesar de o arquivo ter sido lido e de o rótulo ser `host`. Se o
`.con` fosse despachado, os 114 `ObjectTemplate.create` incondicionais deixariam objetos
vivos dessa classe; não deixaram.

Segunda medida na mesma direção: uma sonda nossa (`mods/bfheroes/probe_exec_t_dbeaa80c.con`,
só `run NoSuchProbe_zzz.con`) é aberta pelo **mesmo** executor
(`[runcon] vt+0x18("probe_exec_t_dbeaa80c.con", 8x"", 0x11dbcf0) -> eax=0x00000001`) e o
`run` de dentro dela **nunca acontece** (nenhuma linha `[script] … path="NoSuchProbe_zzz.con"`).
E os `run` do `Init.con` do nível (`Heightdata.con`, `Terrain.con`, `Sky.con`, `Weather.con`,
`CompiledRoads.con`, `tmp.con`, `Overgrowth/Overgrowth.con`, `AmbientObjects.con`, `Water.con`,
`InitLogic.con`) **não aparecem** em nenhuma das 7 rodadas (`grep -c` = 0 para todos).

Ou seja: o que falta **não é** o caminho, o mount, o `open`, o `size` nem o `read` — é o
**despacho das linhas lidas** para os comandos do console. Suspeito com endereço: o mesmo
`Console::exec` (0x4947ba) que o card t_99a31d03 mediu devolvendo `false` para TODO comando
(mapa com 95 chaves só de servidor: `admin.*`, `sv.*`, `maplist.*`, `pb_*` — CONDBG=1/R347A).

## 5. O que foi descartado com medida (para não se repetir)

| hipótese | medida | veredito |
|---|---|---|
| o laço monta caminho errado / só o número | `[probe] str()` = caminho completo; `open` HIT no 16 | **morto** (fechado por t_698a6c10 + `?sputn@`) |
| falta prefixo de nível / mount na raiz | `open` HIT sem `PACKLEVEL` | morto |
| o console não abre o `.con` | `[script] vt+0x18 … GamePlayObjects.con -> objeto` | morto |
| o objeto-entrada não sabe o tamanho | `0x840ce3 -> 0x11fa7` (73 639 B) | morto |
| a leitura falha / lê 0 B | `0x840d30 -> 0x11fa7` | morto |
| o `if v_arg1 == host` é o bloqueio do cliente | cadeia `0x80c809`/"v_arg1"/`0x514d8b`/`0x50edbe` + `CGLSRV=1` | **confirmado como gate**, mas não é a última parede |
| `Object.create` não cria nada por si | sonda `probe_osm…con` (`ObjectTemplate.create`+`Object.create` sem `if`) → 0 `0xdf90a4` | não distingue (nada é despachado) |

## 6. Gate de não-regressão

| rodada | knobs | host faults | presents | `[census]` último | `.mesh` |
|---|---|---|---|---|---|
| R340A | FORCELEVEL+FILEDBG+HEAPSCAN | 554 | 152 | 2980: draws=82 ui=81 tris=1532 mat=0 V=P=W=0 | 0 |
| R341A | + CGLSRV=1 | 579 | 150 | 2940: 82/81/1618 mat=0 V=P=W=0 | 0 |
| R342A | + RUNCON(probe osm) | 648 | 180 | 3540: 82/81/1532 | 0 |
| R343A | + RUNCON(probe run) | 523 | 151 | 2960: 82/81/1616 | 0 |
| R344A | + GTRACE(0x835f9b,0x836968) | 569 | 139 | 2720: 82/81/1562 | 0 |
| R345A | bin n12 + CGLSRV | 569 | 147 | 2880: 82/81/1534 | 0 |
| R346A | bin n12 + RUNCON + GTRACE(0x840ce3,0x840d30) | 480 | 148 | 2900: 82/81/1610 | 0 |
| R347A | bin n12 + CGLSRV + CONDBG + HEAPSCAN(controle) | 570 | 139 | 2720: 82/81/1516 mat=0 V=P=W=0 | 0 |

Faixa de host faults 480–648 (baseline das rodadas anteriores 495–537; R322A 522 em 1 920
presents) — mesma ordem, nenhum rip novo. PNGs `frame_0400/0900 = 1cfe5fed…`,
`frame_1400/2000 = e4f663df…` em todas (os mesmos dois md5 repetidos de sempre) ⇒ **critério
(b)/(c) não fechado**, como nas cards anteriores.

## 7. Próximo passo (com endereço, não com opinião)

1. Instrumentar o **despacho de linha** do console: o buffer lido em `0x80c56a`
   (`0x81effa`) volta para `0x80c60d`; a partir de `0x80c615` o texto recebe `"\n\0"` e vai
   para `0x80a3cc` / `0x8596b4` (trim) e para o *scope* `0x808d80`. O ponto de decisão é o
   handler de comando (`Console::exec`, `0x4947ba`, e o mapa `[console+?]`) — medir `eax`
   por linha com `GTRACE=0x4947ba` e comparar com uma linha conhecida-boa (ex.:
   `Settings/Controls.con`, que a UI usa).
2. Se `exec` devolver `false` para tudo (como no t_99a31d03), o conserto é no comparador/chave
   do mapa de comandos — mesma família dos bugs de `std::map<string,…>` que o `msvcp_str.c` já
   trata (`??$?M`), não no caminho do arquivo.
3. Só depois disso a pergunta "`Object.create` num cliente cria objeto?" volta a ser a
   pergunta certa — hoje ela ainda não pode ser respondida, porque nenhuma linha é despachada.

## 8. Arquivos/artefatos

- logs: `/tmp/R340A_client.log` … `/tmp/R347A_client.log`; runners em
  `~/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R34*A_run.sh`.
- sondas (inertes sem `RUNCON`): `poc/game/mods/bfheroes/probe_exec_t_dbeaa80c.con`,
  `probe_osm_t_dbeaa80c.con`.
- frames: `/tmp/matchR340A` … `/tmp/matchR347A`.
