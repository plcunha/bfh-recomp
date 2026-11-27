# R338 — card t_dbeaa80c: o caminho está CERTO e o `.con` CHEGA ao executor; o que falta é o executor aplicar as linhas

Binário de todas as rodadas: **`/tmp/bfh-r334`**, md5 **`5f94848f02045aba11b795ee358ab773`**
(594 927 328 B; é byte-a-byte o `/tmp/bfh-m40` do card t_78954595 — mesmo md5).
`python/bf2/__init__.py` = `612c22961dcc64fd13ed129175d6c4f7` (intacto, conferido antes e depois).
Receita: `R290_pair.sh`, `MAPA=4 MAPB=4`, `FORCEJOIN_QUIT=0`, `NETOPIMPL_TXN=9`, `nice -n 19`,
`flock` (1 writer), `pkill -9 -x exe` entre rodadas. Rodadas: R334A, R335A, R336A, R338A.

---

## 1. Item 1 e 2 do card: FECHADOS (re-medidos, não herdados)

O laço `0x5147aa..0x514819` monta o caminho completo e o `open` responde **HIT**:

```
[probe] str() ret=00514809 sz=64 "Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"
[file] open() this=0x10064b00 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" flag=0
[file] open() -> al=44 outSize=64 out="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con"
[probe] str() ... ".../32/GamePlayObjects.con"   -> outSize=0   (MISS)
[probe] str() ... ".../48/..."                    -> outSize=0
[probe] str() ... ".../64/..."                    -> outSize=0
[probe] str() ... ".../128/..."                   -> outSize=0
[script] vt+0x18 this=0x10064b00 path="Levels/seaside_skirmish/GameModes/gpm_tdm/16/GamePlayObjects.con" -> 0x132352b0
```

A peça que perdia o texto era o **HLE do `??$?6` livre** (`std::operator<<(ostream&, basic_string const&)`)
em `msvcp_str.c` — diagnóstico e correção do card **t_698a6c10** (`R323_EVIDENCIA.md` §1–§2).
Este card confirma o resultado e **não** reivindica a correção.

## 2. O `.con` chega ao executor real — e não produz efeito nenhum

`GTRACE=0080d9e1` (executor de linha do Console; função `0x80d9e1..0x80de8c`, `ret 0x20`):
**2770 chamadas** na rodada. Cada arquivo `.con` entra **UMA vez com o texto inteiro** — o
fatiamento é interno (`istringstream` em `0x80da32`, `getline` em `0x80de28`). Para o
`GamePlayObjects.con`: 1 chamada, `eax=00000000` na saída.

Prova de que o executor é no-op para **qualquer** comando, independente do `.con` (R338A,
`RCREAL` = caminho real do engine: `[0x112fe80]->vt+8` = `0x80d9e1`):

```
[rcreal] console obj=0x011dbd10 vt=0x00e63554 exec=0x0080d9e1 cmd="ObjectTemplate.create ObjectSpawner R338_TESTX"
[rcreal] antes: obj+0x8fc=0 obj+0x904=0 obj+0x908=0x004067a3 cstr{size=46 res=47 data=0x7283ae10}
[rcreal] exec("ObjectTemplate.create ObjectSpawner R338_TESTX") -> eax=0x00000000 out(0)=""
[scan] d=1400 vt=00df9354 total=0      <- ObjectSpawnerTemplate
[scan] d=1400 vt=00dfb694 total=0      <- ControlPointTemplate
[scan] d=1400 vt=00e9d6ec total=1      <- ObjectTemplate: 1 hit, e' dado (buf com "ight" em +0xc), nao objeto
[scan] d=1400 vt=00ea061c total=1      <- ObjectTemplateManager (singleton 0x100a4920): existe
```
(scan repetido em d=13040/13160/13280: mesmos totais.)

Rigor sobre o probe: `bfh_str_build` (`msvcp_str.c:237`) usa `str_assign` → `str_take`; a arena
de strings é `STR_BASE=0x71000000 .. STR_TOP=0xD0000000` (`msvcp_str.c:42-44`). O
`data=0x7283ae10` está **dentro** dela — não é ponteiro de host; `size=46` lido de volta certo.

`CMDMAP=1300` (dump do mapa de comandos):
```
[cmdmap] console=0x011dbd10 escopos(+0x8b8)=0
[cmdmap] --- escopo 0..3 --- 0 entradas
```
(layout dos escopos `0x2f0+s*0x94` não foi reconfirmado de forma independente; a conclusão
acima **não depende** dele — o `RCREAL` é a prova forte.)

## 3. Correção de premissa: o gate `if v_arg1 == host` NÃO explica o mundo vazio

`mods/bfheroes/GameModes/gpm_tdm/16/GamePlayObjects.con` — blocos `if v_arg1 == host`:
**400–696, 1730–1764, 1767–1769, 1772–1774, 1777–1779**. Contagem por `strip()` (não por coluna 0):

| comando | total | host-only | incondicional |
|---|---|---|---|
| `Object.create` | 110 | 48 (42 ObjectSpawner + 6 ControlPoint) | **62** |
| `ObjectTemplate.create` | 114 | **0** | **114** |

⇒ "o cliente não instancia porque o bloco é host-only" explica no máximo 48 de 110 `Object.create`
e **nenhum** dos 114 `ObjectTemplate.create` (todos incondicionais). Se as linhas estivessem sendo
aplicadas, os 114 templates existiriam mesmo no cliente. HEAPSCAN diz 0 ⇒ o muro é **antes** do
gate `v_arg1`.

## 4. Próximo passo nomeado (com endereço)

`0x80c2c1` (Console vt+0x24, "run file") → `0x80c413` (lê o arquivo e chama o executor) →
`0x80d9e1` (exec) → `0x80a45a` (lookup/resolução da linha):
- `0x80a481..0x80a4b1`: chama `[console+0x908]` (hook, `0x004067a3`) e devolve `al=0` → segue;
- `0x80a55a`: tokeniza por `'>'`; `0x80dbba` chama `0x80a45a` e testa o retorno
  (`0` → `0x80dd0d`, `1` → `0x80dc92`, `2` → `0x80dc3d`).
Medir: (a) `GTRACE=0080a45a` durante o `.con` e contar os retornos — se todas as linhas voltarem
`!= 0`, o mapa de comandos está vazio; (b) o registro de comandos no boot (`Console::addCommand` /
criação de escopos) — comparar com o que o console espera em `+0x2f0..+0x8b8`.

## 5. Gate / não-regressão

Todas as rodadas: `startLevel -> al=1`, `Game::loadLevel -> al=1`, `[census]` segue
`mat=0 · V=P=W=0` (82 draws / 81 UI no gate sem FORCELEVEL; 46 draws com FORCELEVEL, como nas
rodadas anteriores). Host faults na faixa de sempre (87 na R335A, 554 na R340A do worker 153).
Nenhum knob novo foi adicionado e **nenhum arquivo-fonte foi alterado por este card**.

## 6. Estado honesto do card

- Item 1 (provar qual peça perdia o texto): **feito pelo t_698a6c10** (HLE `??$?6`), reconfirmado aqui.
- Item 2 (open com caminho completo e HIT): **FECHADO e medido** (§1).
- Item 3 (≥1 entidade viva + primeiro `*_compiled.mesh`/`.dds` pedido pelo loader): **NÃO fechado**.
  O muro está medido e tem endereço (§2 e §4): o Console recebe o arquivo e o executor não aplica
  nenhuma linha — nem uma linha injetada por fora. Sem comando aplicado não há `ObjectTemplate.create`,
  logo não há `Object.create`, logo não há entidade nem pedido de geometria.
