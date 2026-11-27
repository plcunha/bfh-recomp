# R58 — o `admin.runlevel` NÃO morre no asset "Game": o muro real é a **maplist vazia** (e o `gpm_tut` é **recusado** em servidor dedicado)

Binário: `/tmp/bfh-f3d` == `/tmp/bfh-crt` (594 299 328 B, `md5 4224e254…` da build anterior + probes
novos; o guest é o mesmo `bfheroes.exe`). Baseline `/tmp/R58_baseline.log` + `/tmp/R58_base1.log` +
`/tmp/R58_base2.log` (duas rodadas limpas: `exit 0`, **0 SIGSEGV**, **0 `[missing]`**,
`guest exit(0)`, 35 linhas `SettingsManager.`, 367 `vsprintf_s`, 21,25–21,43 M import calls).
`python/bf2/__init__.py` **intacto** (`612c22961dcc64fd13ed129175d6c4f7`, 3562 B);
`Settings/Usersettings.con` restaurado do backup; nenhum arquivo novo em `mods/bfheroes/` (só
`Logs/Backend/*.txt` do próprio jogo); 18270/18275 de pé (pid 2272520); 18567 **ausente**.

---

## 1. Duas premissas do R57 REFUTADAS por medida

### 1.1 O asset "Game" (id `0x1d4c0`) NÃO falta — o módulo carrega e o objeto é criado

O R57 concluiu que `[0x116e390]` ficava 0 e que `0x408f3e` desreferenciava NULL. **Medido com o
probe `ARCHDBG=1`** (novo wrapper de `sub_008606df` = slot `vt+0x40` do registro `[0x11df160]`,
obj `0x1003edc0`, vt `0xe78eb4`):

```
[arch] vt+0x40 this=0x1003edc0 key=… name="Game" dest=0x0116e390 id1=0x0001d4c0 id2=0x0001d8aa id3=0x00000002
[arch]   vetor this+0x24: begin=0x10056770 end=0x10058660 -> 198 entradas
[arch]     [  5] id=0x0001d8aa fn=0x0044ea40 nome="dice.bf.gameServer"
[arch]     [  6] id=0x0001d8ab fn=0x0044ea9a nome="dice.bf.gameClient"
[arch] vt+0x30 this=0x1003edc0 id=0x0001d8aa arg2=0x0001d4c0 -> eax=0x10611150
[arch] retornou eax=0x05feec01  [dest=0x0116e390]=0x10611150
[arch]   obj=0x10611150 vt=0x00d6bf44 vt+8=0x004f0414 vt+0xc=0x004f0345 vt+0x10=0x004f04d1
          vt+0x14=0x004e9503 vt+0x18=0x004e213c
```

* `[0x11df160]` não é um FileManager de assets: é o **registro de módulos DICE** (198 entradas de
  0x28: `+4`=id, `+8`=std::string nome, `+0x24`=fn; ex.: `0x9c73 dice.hfe.MemoryPool.Standard`,
  `0xc374 dice.hfe.world.PlayerManager.Standard`, `0x1d8aa dice.bf.gameServer`,
  `0x1d8ab dice.bf.gameClient`, `0x1d8e6 dice.hfe.ModInfo`).
* A chave de `0x408d3b` é `Key{name="Game", dest=&0x116e390, id1=0x1d4c0, id2=0x1d8aa, flags=2}`
  (os ids vêm de `[0xd3a700]`/`[0xd3a720]`, **não** são escritos em runtime): `vt+0x30(id2,
  arg2=id1)` chama **a factory `0x44ea40` do gameServer**, que aloca 0x208 B, roda o ctor
  `0x4e97e4` (instala vt `0xd6bf44`) e devolve o objeto via `vt+0xc(0x1d4c0)`.
* **`[0x116e390] = 0x10611150`** — o "Game" EXISTE. O `0x408f3e` (`call *0x14`) roda
  `vt+0x14 = 0x004e9503` = `GameServer::init`, que **retorna al=1** (`SRVDBG=1`).
  Os "Unknown ID %d" do log são diagnóstico de outra consulta (`0xa5d6`, `0xc35c`…) e não são fatais.
* O `[0x116e390]=0` que o R57 viu é **teardown**: quem devolve 0 é `0x4095b0` →
  `0x407b3a` (descarta o módulo) e `0x407c27` grava 0 em `[0x116e390]`.

### 1.2 O registry de 95 nomes do console realmente não tem handler

Reconfirmado no binário: cada nome é `push <str>; call 0x48c314` (push_back no vetor) — **nenhum
ponteiro de função**. E o executor real (`0x0080d9e1`) **não despacha**: `RCREAL` com
`maplist.mapcount` / `maplist.load` devolve `eax=0` e `out` **vazio** (o `0x809514` é um
*tokenizer* de aspas/espaço/tab, não um dispatcher). Nenhum código do binário compara contra as
strings de comando (`maplist.load` só aparece na própria sequência de registro).

## 2. O muro real, nomeado: `GameServer::start` aborta com **"No maps in maplist"**

Cadeia medida (`SRVDBG=1`, wrapper de `0x00408d3b`): `hostServer 0x40a615 → 0x408d3b`:

1. `Key "Game"` → objeto `0x10611150` (acima);
2. `vt+0x14` = `GameServer::init 0x4e9503` → **1**;
3. `vt+0xc(0x1d4c1)` → `this+0xa8` (`0x106111f8`, vt `0xd6c084`) — non-null;
4. `0x452f30(ecx=0x1d8af)` → registra `dice.bf.serverGameLogic` em `[0x116f628]`
   (obj `0x11b00c80`, vt `0xd721b4`); `vt+0x10` = `0x4f86ef` **sempre devolve 1**;
5. lê `GSPort` → default `0x4887` = **18567**;
6. `call *0x1c` no sub-objeto (vt `0xd6c084` slot 0x1c = **`0x004e54c0` = GameServer::start**),
   args `(&SettingsManager+0x12c, port=0x4887, 0)`.

Dentro de `0x4e54c0` (ordem medida no código liftado):

* cria o objeto de socket 0x590 B (`0x828c30`) em `this+0x2c`, cria o descritor 0x68 B
  (`0x813eb0`) em `this+0x6c`, e chama `socket->vt+0x10(port, arg3, 1)` (**bind no 18567**);
* lê `GSMigrating`; se falso lê `GSLoadLevel` e o `GSGameMode` (default `gpm_cq`);
* **`0x4e5796`: `sub_0048d101(maplist)` = `[maplist+0x3c]` → `if (count != 0) goto start else`**
  → `0x4e579a` formata **"No maps in maplist. Please add atleast one map, or use +loadLevel
  command."** e devolve **0**.

`[0x117656c]` = `0x11764e0`, `count = 0` — medido antes E depois de qualquer tentativa.

## 3. Duas razões distintas para o `MapList::find(level, mode)` devolver 0

Chamei a API do próprio maplist do host (`MAPADD`): `0x48e15d(maplist, &level, &mode, 0, 0)`
(ret 0x10, é a função que o `0x4e5776` usa) e, dentro dela, `0x48d150(&level, &mode)`:

```
[mapadd] append("seaside_skirmish","gpm_tut") -> eax=0 count 0 -> 0
[mapadd] find("seaside_skirmish","gpm_tut")  -> 0x00000000
[mapadd] append("seaside_skirmish","gpm_tdm") -> eax=0 count 0 -> 0
[mapadd] find("seaside_skirmish","gpm_tdm")  -> 0x00000000
```

Desmontando `0x48d150` (o "find" do maplist) aparecem **duas** causas independentes:

1. **`gpm_tut` é recusado de propósito em servidor dedicado.** `0x48d150` começa lendo
   `GSDedicated` (`vt+0x50` do SettingsManager); se **verdadeiro** e
   `mode.find("gpm_tut",0,7) != npos` → `xor al,al; ret` (0x48d19d–0x48d1b9). Ou seja: **o
   tutorial não entra em maplist com `GSDedicated=1`**, por desenho do engine. (E
   `[0x1174d99]` = flag `isDedicated` = **1** já no nosso run, antes de qualquer probe.)
2. Para qualquer outro modo (`gpm_tdm`, declarado no `seaside_skirmish.desc`) o find segue para
   `L_0048d1c0`, que faz `[0x11df160]->vt+0x48(&"ModInfo")` — a resolução do **módulo ModInfo**
   (id `0x1d8e6`, `dice.hfe.ModInfo`, presente no registro) — e **retorna 0** quando essa
   resolução falha, imprimindo "could not add to maplist. map not found:".
3. O `Settings/maplist.con` (`maplist.append "seaside_skirmish" "gpm_tut" 16`) **nunca é aberto**:
   `FILELIST=1` mostra o scan de `Levels\*` e a abertura de `Levels\seaside_skirmish\Info\seaside_skirmish.desc`
   (+ 15 outros `.desc`), mas **nenhum** acesso a `maplist.con` nem aos `.zip` de nível
   (`Levels/*/server.zip` continua sem ser montado).

## 4. Consequência para o gate do card

* `gpm_tut` **não pode** ser posto na maplist enquanto `GSDedicated=1` (§3.1). O alvo
  "`gpm_tut.py` + 18567" é, nessa forma, **recusado pelo engine** — não é falta de asset nem de
  handler de console.
* Caminho alternativo medido e ainda aberto: `GSDedicated=0` (listen server) aceita `gpm_tut`, mas
  cai em `MapList::find → ModInfo` (§3.2), e depois disso o fluxo não-dedicado pede
  `GSPlayerName` (`0x4e59aa`) e conecta como jogador (`[esi]->vt+0x20`).
* O que falta para o 18567 é **um** destes dois, e só estes: (a) fazer o módulo `ModInfo`
  resolver (`[0x11df160]->vt+0x48(&"ModInfo")`) para a maplist aceitar `seaside_skirmish`; ou
  (b) injetar a maplist por dentro do engine **antes** de `hostServer` — o que exige o mesmo
  `ModInfo`, porque o `0x48e15d` valida por ele.

## 5. Sondas novas (todas por env, DESLIGADAS por padrão)

| knob | o que faz |
|---|---|
| `ARCHDBG=1` | wrapper de `sub_008606df` (`vt+0x40` do registro de módulos) e `sub_00860386` (`vt+0x30`): imprime a `Key`, o `id`, `arg2`, o vetor de 198 entradas (id / fn / nome) e o `[dest]` depois da chamada |
| `SRVDBG=1` | wrappers de `0x408d3b` (start), `0x4e9503` (GameServer::init), `0x4e54c0` (GameServer::start: port/args/retorno), `0x4f0345` (`vt+0xc` com o id), `0x452f30`; imprime `maplist`+`count` e o objeto de `[0x116f628]` |
| `MAPFIX="cmd;cmd"` | injeta linhas de console pelo **executor real** `0x80d9e1` imediatamente antes de `0x408d3b` (usado para provar que `maplist.load` não faz nada) |
| `MAPADD="level,gamemode"` | chama o **append do próprio maplist** `0x48e15d(maplist,&level,&mode,0,0)` e o `find` `0x48d150` — mede a maplist e a razão da recusa |
| `SRVFORCE=ded` | liga `[0x1174d99]` (flag `isDedicated`) à força; **medido: já era 1** |

## 6. Baseline preservado (duas rodadas, sem sonda)

```
/tmp/R58_base1.log: exit 0, 0 SIGSEGV, 0 [missing], 35 SettingsManager., 367 vsprintf_s,
                    21 263 156 import calls, guest exit(0)
/tmp/R58_base2.log: exit 0, 0 SIGSEGV, 0 [missing], 35 SettingsManager., 367 vsprintf_s,
                    21 255 547 import calls, guest exit(0)
```
(uma rodada intermediária `/tmp/R58_baseline.log` morreu com SIGSEGV no *teardown* do backend —
`conn broken` / `GOODBYE_CLIENT_NORMAL` — e **não** reproduziu em duas rodadas seguidas; o
`esp=0x10`/`eip=0x004024c0` mostra pilha de guest perdida no shutdown, fora do caminho do gate.)

## 7. Onde exatamente o `MapList::find` morre (última medição da rodada)

`sub_0048d150` (o `find` que `0x48e15d` usa) **resolve** o módulo `ModInfo`:

```
[mapadd] reg=0x1003edc0 vt=0x00e78eb4 vt+0x48=0x008604bd ModInfo -> 0x100477c0
[mapadd]   ModInfo obj: 00d5300c 00000001 00000000 100c31b0 (vt=0x00d5300c)
[mapadd]   ModInfo vt+0x20=0x004ae4c5
[mapadd]   tag("seaside_skirmish")       -> 0x100cf07c
[mapadd]   tag("seaside_skirmish_night") -> 0x100cf120
[mapadd]   tag("Seaside_Skirmish")       -> 0x100cf07c   (busca é case-insensitive)
[mapadd]   tag("lake")                   -> 0x100ced48
[mapadd]   tag("village")                -> 0x100cf3b0
[mapadd]     tag dump: 00000000 7102ce90 00000000 … 00000010 0000001f … 0000000f
[mapadd]     tag+0x90 begin=0x00000000 end=0x00000000 n=0
```

Ou seja: o **registro de mapas do ModInfo conhece todos os níveis** (`vt+0x20(&level)`
devolve um `std::string` — `_Myres=0x1f`, `_Mysize=0xf` = 15 caracteres — apontando para um buffer
de heap), **mas o objeto do mapa não tem nenhuma entrada de modo** (`tag+0x90` vazio), e é a lista
de modos que o `0x48d150` percorre para casar `gpm_tdm`/`gpm_tut`. Logo:

* o `seaside_skirmish.desc` **é lido** (`FILELIST`: `CreateFileW(…\Levels\seaside_skirmish\Info\seaside_skirmish.desc)`,
  e o `<name>` chega ao registro — por isso o `tag()` acha o nível),
* mas o bloco `<modes><mode type="gpm_tdm"><maptype players="16" …>` **não vira entrada** na lista
  de modos do mapa.

**Próximo passo, preciso**: achar por que o `<modes>` do `.desc` não popula a lista de modos do
MapInfo (candidato: o parse TiXml do `seaside_skirmish.desc`; o R56 já tinha hooks
`MagmaDBG`/`tixml` para esse parser). Com a lista de modos preenchida, `0x48e15d` aceita
`seaside_skirmish`+`gpm_tdm`, `[maplist+0x3c]` deixa de ser 0 e `0x4e54c0` cai em `0x4e583a`
(o socket já foi criado e recebeu `vt+0x10(port=0x4887,…)`).

Baseline depois desta última build (`/tmp/R58_base3.log`): `exit 0`, 0 SIGSEGV, 0 `[missing]`,
`guest exit(0)`, 35 `SettingsManager.`, 367 `vsprintf_s`; `python/bf2/__init__.py` md5
`612c22961dcc64fd13ed129175d6c4f7`; 18270/18275 de pé; 18567 ausente; nada criado em `mods/bfheroes/`.
