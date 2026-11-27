# R282 (card t_daf65f29) — a lista de soldados do front end está VAZIA porque o `start-game` (`0x408d3b`) troca o `ClientInterface` do `EABackend`; com o join em 400 a troca acontece ANTES da leitura do filme

Binário de medida **`/tmp/bfh-sold`** (`SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-sold ./build_f3d.sh`, 594 707 472 B),
shards de `gen/swf` com o probe de stubs do R261 **mais** o probe novo de soldado (`tools/swfsold_patch.py`),
`python/bf2/__init__.py` intocado (`612c22961dcc64fd13ed129175d6c4f7`). Nenhum shard do exe foi modificado.
Rodadas: **R270A/B**, **R271A**, **R273A/B**, **R274B**, **R275B**, **R276A**, **R277A/B** (A/B do campo),
**R280A** e **R281A** (gate, com e sem `SWFAPI/TXTT`), **R282C** (regressão com `FORCEJOIN_AT=900`).

## 1. Resposta curta: qual das três fontes estava vazia

**A terceira** (o caminho que monta a lista no cliente) — mas ela não estava "quebrada": ela lê
`getSoldierCount()` do host e o host (o próprio exe) devolve **0** porque o `start-game` troca o objeto que
guarda a lista. As fontes 1 e 2 estão **cheias** e foram medidas:

| fonte | medida | resultado |
|---|---|---|
| 1. perfil/soldier list local | log `[file]` de R280A: nenhuma tentativa de abrir `Profile.con`/`Soldiers/*.con`/`ranksettings.con`; os únicos `CANNOT OPEN` são texturas, `nametags.con` e os `.con` opcionais do menu | **não é a fonte** (o filme não lê perfil local para montar a lista) |
| 2. personas FESL | no fio, em present ~20: `->N req acct {TXN=NuGetPersonas}` → `<-N res acct {personas.[]=1, personas.0=POCHero}`; `NuGetAccount` → `heroName=POCHero`; `GetStats` devolve `c_kit/c_team/level` | **cheia** (1 persona) |
| 3. enumeração no cliente | `getSoldierCount()` do filme → `EABackend+0xb0` → `ClientInterface` → tamanho do vetor | **vazia no AT=400 (0), cheia no AT=900 (1)** |

## 2. O instrumento que faltava: os stubs de soldado nunca foram logados

O parser do R261 (`tools/swfapi_patch.py`) casa o par `MR32(c->ebp+0xffffffcc) = (<stub>)` + literal do nome.
Os stubs de soldado usam **outro slot** (`ebp+0xffffffbc`), então ficaram fora da tabela e a conclusão do R261
("nenhum getter de soldado é chamado") era **buraco de instrumento**, não fato. Medido agora pela cadeia
literal → stub → slot de vtable:

| nome (literal no SwiffPlayer) | stub | vai para |
|---|---|---|
| `getSoldierCount` | `0x70504b1f` | `Backend->vt[0x20]()` → objeto; `objeto->vt[0x24]()` → contagem |
| `getSoldierName` | `0x70503805` | idem (índice 1-based em `a2`) |
| `getSoldierClass` | `0x70502275` | idem |
| `getSoldierLevel` | `0x7050519b` | idem |
| `isLoggedInSoldier` | `0x70501a78` | `Backend->vt[0x14]()` |
| `loginSoldier` | `0x70501979` | `Backend->vt[0x64]()` |

`Backend` = serviço do exe obtido por `sub_70501154` (literal `"Backend"` em `0x705f5370`, cache em
`0x7064a2d0`). O objeto é **`dice::hfe::backend::EABackend`** (vtable `0x00d565b4`, RTTI conferida),
o campo `EABackend+0xb0` é **`dice::hfe::backend::ClientInterface`** (vtable `0x00dd3c1c`) e a contagem é
`ClientInterface::vt[0x24] = 0x0066f4a0`:

```c
/* sub_0066f4a0 */
eax = MR32(ecx+0x30);   /* vetor.end   */
eax -= MR32(ecx+0x2c);  /* vetor.begin */
eax >>= 2;              /* 4 bytes por elemento */
```

Ou seja: `getSoldierCount()` = `(ClientInterface->[0x30] - ClientInterface->[0x2c]) >> 2`.

## 3. A medida que nomeia a causa: **quem** esvazia a lista é o `0x408d3b`

Polling do campo (knob novo **`BKWATCH=1`**, em `win32_ext.c`: lê `Backend+0xb0` a cada dispatch e loga a troca):

```
-- R277A (FORCEJOIN_AT=400)
[bkw] dispatch=0   backend=00000000 inner=00000000 vtable=00000000
[bkw] dispatch=40  backend=1004b720 inner=139b8db0 vtable=00dd3c1c   <- ClientInterface criado
[bkw] dispatch=400 backend=1004b720 inner=147f0190 vtable=00dd3c1c   <- TROCADO no dispatch do join
[swfret] getSoldierCount -> 0
[swfbk] bk=1004b720 inner=147f0190 ivt=00dd3c1c slot24=0066f4a0

-- R277B (FORCEJOIN_AT=900), mesmo binário
[bkw] dispatch=0   backend=00000000 inner=00000000 vtable=00000000
[bkw] dispatch=40  backend=1004b720 inner=139b8db0 vtable=00dd3c1c
[bkw] dispatch=900 backend=1004b720 inner=15875970 vtable=00dd3c1c   <- troca DEPOIS da leitura
[swfret] getSoldierCount -> 1     (inner ainda 0x139b8db0)
```

O `0x408d3b` (start-game) aloca um `ClientInterface` novo de `0xe0` bytes (ctor `0x0066fe36`, que zera
`+0x2c/+0x30/+0x34`) e o instala em `EABackend+0xac/+0xb0`:

```
PUSH32(0xe0); call operator new            -> eax
MR32(esi+0xac) = eax
PUSH32(esi); ecx=eax; call sub_0066fe36    ; ctor(arg = EABackend)
MR32(esi+0xb0) = eax
```

O filme lê a lista em **present 820** (é o `CharacterSelection::Reset` que imprime `Number of soldiers: %d`).
Com `AT=400` a troca é no **dispatch 400** → a leitura vê 0 → `_root.showPopup` com
`WEST_FE_NO_CREATED_SOLDIERS_*` → `popup_ok` → `GameClient::shutdown`. Com `AT=900` a troca é no
**dispatch ~880**, depois da leitura → 1 soldado, sem popup. O A/B do R261 estava certo no sintoma; a causa
é a **troca do objeto**, não o relógio do login.

## 4. A correção (na origem, medida)

O join aqui é **injetado pelo harness** (`FORCEJOIN`), não é o fluxo do cliente: o front end não pode perder
o que já tinha por causa de uma injeção de teste. Em `win32_ext.c`, em volta da chamada de `0x408d3b`:

1. antes da chamada: guarda `ClientInterface` corrente (`fj_fe_client()` valida
   `Backend->vt == 0x00d565b4` e `ci->vt == 0x00dd3c1c`);
2. depois da chamada: se o ponteiro mudou, **transfere a posse do vetor** (`+0x2c/+0x30/+0x34`) do
   `ClientInterface` velho para o novo e zera os campos do velho (sem cópia, sem alocação, sem free duplo).

```
[forcejoin] front end: 1 soldado(s) preservados no ClientInterface 139b8db0 -> 147f0190 (vetor 13a8c6c0..13a8c6c4)
```

Efeito medido em **R281A** (gate com `SWFAPI=1 TXTT=1`) e **R280A** (gate puro):

```
[swfret] getSoldierCount -> 1
[txt] "Number of soldiers: 1."
[txt] "Adding soldier name: POCHero."
[txt] "Soldier( mcSoldierEntry1 ) is selected."
```

## 5. Gate — PASS em (a) e (b)

### (a) popup
```
R281A (gate + SWFAPI/TXTT):  WEST_FE_NO_CREATED_SOLDIERS = 0 ocorrencias
                             "-------------- popup_ok ---------------"   = 0
                             "PopupHandler.showPopup."                  = 1  (present ~1, fluxo normal)
                             sub_004f2565 em stack trace                = 2  (DTORGUARD em present 1400)
```
As 2 linhas de `sub_004f2565` são **frames de DTORGUARD** no present 1400 (transição/teardown, depois do
último `Present`), **não** vêm do `popup_ok` (que não existe nesta rodada) e aparecem **idênticas** na
baseline aceita com `AT=900` (R260A/R270B: também 2, mesmas 80 linhas `Ingame/Scoreboard/...`).

### (b) md5 por frame, em ordem
```
R280A (gate puro, /tmp/match29):     R281A (gate instrumentado, /tmp/match29b):
  frame_0400  f3a177d8                 frame_0400  f3a177d8
  frame_0820  2d4d5f56                 frame_0820  2d4d5f56
  frame_0900  dc8d37e7                 frame_0900  dc8d37e7
  frame_1400  dc8d37e7                 frame_1400  dc8d37e7
```
O ciclo `f3a177d8 / b787881f / d9ec33d3` **acabou**: `b787881f` (popup) não aparece mais e a tela é a
**CharacterSelection com o herói** (mesmo md5 `dc8d37e7` do R255/R260A). `frame_0900.png` lido a olho:
logotipo BATTLE, painel e a linha `POCHero  1` — hero list, **sem popup e sem OK**.

### (c) mundo
`[census]` até 1400: `mat=0 V=0 P=0 W=0` em todos os presents (`SetTransform(PROJECTION)` continua 0) →
**nenhum frame de mundo**; nenhum PNG de 2000/2600 é produzido porque o `Present` **para em 1400** (a partir
daí o processo segue carregando HUD `Ingame/Scoreboard/Optionbar/option_active0.tga`, sem apresentar).
Esse muro já estava registrado no R261 §7 (lá parava em 1440 com `AT=400`).

## 6. Regressão com `FORCEJOIN_AT=900` (R282C)

Mesma correção, join em 900: `getSoldierCount -> 1`, `Number of soldiers: 1`, sem popup, md5
`dc8d37e7` — o caminho que já funcionava continua funcionando (a transferência é no-op quando a leitura
do filme já aconteceu antes da troca).

## 7. Knobs e artefatos desta rodada

- **`SWFSOLD`** (`tools/swfsold_patch.py` + `debug.c`): `swf_sold(nome, ecx, a1, a2)` na entrada e
  `swf_ret(nome, eax)` em **todos** os caminhos de retorno dos 6 stubs de soldado; `[swfbk]` imprime
  `EABackend`/`ClientInterface`/vtable/slot. Ligado por `SWFAPI=1`.
- **`BKWATCH=1`** (`win32_ext.c`): polling de `EABackend+0xb0` a cada dispatch, loga a troca
  (`[bkw] dispatch=… inner=… vtable=…`). Foi o que nomeou a causa (a troca no dispatch do join).
- **`memdump.py`** (`tools/`): dump do entorno de uma string na memória viva do processo; usado para achar o
  pool de strings do filme (`Number of soldiers`, `getSoldierCount`, `SOLDIERLOGINSTATUS`,
  `WEST_FE_NO_CREATED_SOLDIERS_*`) — o `.dfm` do menu é cifrado (`4dfaa30a…`, sem `FWS/CWS/ZWS`), então o
  caminho é a memória.
- Build: `python3 tools/swfapi_patch.py && python3 tools/swfsold_patch.py` →
  `gcc -O0 … -c shard_0002/0003/0010/0012/0013.c` em `/tmp/swfobj2` → `SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-sold ./build_f3d.sh`.
