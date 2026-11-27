# R320 — card t_d0c61f18: o "cgl+0x428" era outro objeto; a coleta TEM uma fonte
# secundária (medida vazia DENTRO do frame) e o Player local nem existe

Binário de gate **`/tmp/bfh-view`**, 594 891 640 B, md5 **`51a0c04a12ed9c165e1be53fbda332d9`**
(`SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-view ./build_f3d.sh`, 4 rebuilds nesta rodada).
`python/bf2/__init__.py` continua **`612c22961dcc64fd13ed129175d6c4f7`** (conferido no fim).
Rodadas: R320A…R320K (logs `/tmp/R320*_client.log`).

**Resumo de uma linha**: o card pede para "dar kit/soldado ao Player e destravar
`cgl+0x428`". As duas premissas herdadas estavam erradas e agora estão medidas com
endereço: (a) `+0x428` é do **BF2HudManager** (`this=0x10042f50`) e já vale **1**;
(b) a coleta (`0x4882de`) tem, sim, uma segunda fonte de views (o serviço "Renderer"),
e ela foi medida **dentro** do frame: devolve **0 views**. O que falta não é um flag:
é o **PlayerControlObject** — e nem o *local player* está registrado.

---

## 1. `cgl+0x428` estava no objeto ERRADO (e o byte real já é 1)

RTTI (COL→TypeDescriptor, script `vtinfo.py`) prova quem são os donos das funções que
o card anterior chamou de "métodos do ClientGameLogic":

| endereço | vtable | slot | classe |
|---|---|---|---|
| `0x94cdfb` | `0x00eaa28c` | `+0x008` | `.?AVBF2HudManager@hud@hfe@dice@@` |
| `0x945dbf` | `0x00eaa28c` | `+0x01c` | idem |
| `0x945e1f` | `0x00eaa28c` | `+0x250` | idem |
| `0x949b5c` | `0x00eaa28c` | `+0x108` | idem |

(`0xd7278c` = `.?AVClientGameLogic@hfe@dice@@` é **outra** classe; `[0x116f628]` guarda um
objeto dela. Medir `[0x116f628+0x428]` não diz nada sobre `0x945dbf`.)

O `this` real, medido com `GTRACE=0x94cdfb,0x945dbf,0x945e1f` (R320A):

```
[gt]> 00945dbf ret=70053a58 ecx=10042f50 ...   (ret 0x70053a58 = SwiffPlayer: o binding
[gt]> 00945e1f ret=00958e41 ecx=10042f50 ...    Flash do HUD chama vt+0x1c)
[gt]> 0094cdfb ret=008121c6 ecx=10042f50 ...   45 057 chamadas de vt+0x08 no laco
```

`ecx=0x10042f50` = `[engine+0x1c] + 0x30` (mgr `0x10042f20`, o mesmo objeto do render).
Estado real medido com o knob novo **`HUDDBG`** (R320B, dispatch 300):

```
[hud] d=300 eng=1003ec00 mgr=10042f20 hud=10042f50 vt=00eaa28c BF2HudManager
      | +428=1 +429=1 | +b8=104bdf30 vt=00ec3c4c +c0=104bee50
[hud]   b8: vt+0x18=0x00a04992 vt+0x24=0x00a049aa vt+0x34=0x00a02eba
             vt+0x38=0x009cd6b0 vt+0x48=0x009cd7a7 | obj: +18=0 +24=c3960000 ...
```

⇒ **`byte[hud+0x428] = 1` e `[hud+0xb8] != 0` já no dispatch 300** (antes do join, que é
no 900). A guarda de `0x945dbf` **não** está fechada; o card anterior mediu
`[0x116f628+0x428]=0`, que é um endereço sem relação.

**Instrumentos**: `HUDDBG=<d>|-1`, `HUDACT=1` (força `byte[hud+0x428]=1`), `HUDVIEW=<hex>`
(escreve `[hud+0xb8]`), `HUDCALL=<d>` (chama `0x945dbf` com `this=hud` e imprime o retorno).

## 2. Quem escreve esses campos (estático, com endereço)

* **getter** `+0x428` = `0x949bff` (`mov al,[ecx+0x428]; ret`); **getter** `+0x429` = `0x949c06`.
* **setter** `+0x428` = `0x949c0d`: `byte[ecx+0x428] = al; call [vt+0x24](al)`.
  ~30 slots da vtable (+0x108, +0x10c, +0x110, +0x114, +0x118, +0x140, +0x148 …
  +0x230) entram nesse mesmo setter com `al` constante: são as variantes de
  "mostrar/esconder HUD" do front end.
* **escritor de `+0xb8`** = `0x953e43` (slot `vt+0x0c`):
  `o = new(0x6f8) + ctor 0x9cec0a(o, [0xdff9a0], [0xeaa26c]); [hud+0xb8]=o;
   if (!o->vt+0x38()) return 0; ...; [hud+0xc0] = new(0x9c) + 0x9b0b35(...)`.
* `[hud+0xb8]` é uma instância de `.?AVRef2System@menu@hfe@dice@@` (vt `0x00ec3c4c`);
  `vt+0x48 = 0x9cd7a7` → `jmp 0xa02bdc` (outro método do Ref2System). Ou seja,
  `0x945dbf` é o **getter do Ref2System** exposto ao Flash — não é o passo que cria a
  view do mundo.
* Existe ainda um **terceiro** escritor de `+0x428`: `0x9563cf`, um método grande
  (3139 insns) que faz `switch(arg1)` — **case 4 põe `+0x428=1`, case 3 põe 0**,
  case 2 consulta `+0x429` e chama `0x947ea3`, case 6 usa `[this+0x10c]`… Ele **não é
  referenciado em lugar nenhum da imagem** (0 call rel32 e 0 ocorrência do dword
  `0x009563cf` em qualquer seção) ⇒ código morto neste build. Registrado para não ser
  "descoberto" de novo.

## 3. A coleta `0x4882de` TEM uma segunda fonte — e ela devolve 0 views (medido DENTRO do frame)

O caminho completo, lido do disassembly (e não do resumo do card anterior):

```
0x4882de(mgr, t, dt):
  if (!byte[mgr]) return;
  edi = modmgr("Renderer")->vt+0x48(&str)          // serviço Renderer
  dt  = f(mgr+4, t) -> mgr+8                        // 0x406680
  pm  = [0x11fd0b4]; p = pm->vt+0x30()              // getLocalPlayer
  if (p) { co = p->vt+0x54(); if (co) [ebp+8] = 0x91cb47(co); }   // view do player
  0x489273(mgr+0xc, 0, 0)                           // LIMPA o vetor (resize)
  tmp = ctor 0x920419(0x100000a)
  iface = edi->vt+0x54()
  iface->vt+0x74(&mgr+0xc, &tmp, 1, 0.0f, 0.0f)     // <<< COLETA as views aqui
  [0x11fd0ac]->vt+0x48(eax)
  for (q = [mgr+0x10]; q != [mgr+0x14]; q += 4)     // <<< e o laco usa ESSE vetor
       if (*q != view_do_player) 0x4880dd(mgr, *q, dt)
  0x658aed(); 0x657e2e();                           // begin/end do frame
  ... e então a view do player também é empurrada (0x488438…0x4884e0)
```

O vetor é `{_Myproxy, _Myfirst, _Mylast, _Myend}` em `mgr+0xc..+0x18`; o laco lê
`_Myfirst=mgr+0x10` / `_Mylast=mgr+0x14`. **A única janela em que ele pode ter
elementos é dentro de `0x4882de`** — `0x4886b5` o limpa no fim do frame.

Novo instrumento: **`COLLECTDBG`** em `sub_004882de_full.c` (gerado de
`gen/all2/shard_0030.c` por `tools/gen_4882de_full.py`; o corpo do shard é renomeado
para `sub_004882de_partial` no `build_f3d.sh`, mesmo padrão dos outros 4 `_full`).
Probes: entrada (tag 0), **depois da chamada de coleta** (tag 1) e depois dos laços (tag 2).

Medido (R320E, `VIEWNULL=1140`, dispatch 1141+):

```
[cd] #1 tag=0 mgr=10042f20 b0=1 +4=1 +8=0.0000 uiview=00000000 | v[+10..14)=0..0 n=0 | v[+20..24)=0..0 n=0
[cd] #2 tag=1 mgr=10042f20 b0=1 +4=1 +8=0.4883 uiview=00000000 | v[+10..14)=0..0 n=0 | v[+20..24)=0..0 n=0
[cd] #3 tag=2 mgr=10042f20 b0=1 +4=1 +8=0.4883 uiview=00000000 | v[+10..14)=0..0 n=0 | v[+20..24)=0..0 n=0
```

⇒ o serviço **"Renderer" não coleta nenhuma view**: a lista está vazia no único ponto em
que poderia estar cheia. A conclusão do card anterior ("a única fonte é o Player") fica
**provada**, não mais inferida — e o `n=0` medido fora do frame passa a ser irrelevante.

## 4. Inventário de objetos vivos por vtable (`HEAPSCAN`) — não existe soldado/kit/câmera

Varredura dword a dword das páginas **comprometidas** da janela `0x10000000..0x16000000`
(`mem_is_committed`), procurando primeiro-dword == vtable. R320D/R320G/R320H,
dispatch 1100/1200/1600 (o nível carrega em 1050, o join é em 900):

| classe | vtable(s) | instâncias |
|---|---|---|
| `.?AVPlayer@hfe@dice@@` | `0xdf363c` | **1** (ex. `0x157b22f0`, `0x157b2fc0`; `+4=0`, `+8=0xdf3624`, `+0xc=0xdf35dc`) |
| `.?AVSoldier@world@hfe@dice@@` | `0xdee8dc`, `0xdee6ec` | **0** |
| `.?AUIPlayerControlObject…` / `PlayerControlObjectNetworkable` | `0xdee2a4`, `0xd9d154` | **0** |
| `.?AVCamera/FreeCamera/OverheadCamera@world…` | `0xe1eb3c`, `0xe1fe6c`, `0xe17f1c` | **0** |

⇒ no processo inteiro não há **soldado, kit, PlayerControlObject nem câmera** — não é
"o Player não tem `+0xa4`", é "não existe objeto de controle **nenhum** para pendurar".

**Reforço (R320L, dispatch 1300, depois do `loadLevel` de 1050)**: a mesma varredura com
os vtables do **mundo** — `ControlPoint` `0xdfb1f4`, `SpawnPoint` `0xdfa5b4`,
`ObjectSpawner` `0xdf90a4`, `Kit` `0xe02d74`, `Soldier` `0xdee6ec`,
`PlayerControlObject` `0xe06254`, `IPlayerControlObject` `0xdee2a4`, `Camera` `0xe1eb3c` —
dá **`total=0` para todos os oito**. Ou seja, o nível "carrega" (arquivos/strings/startLevel)
mas **nenhuma entidade do mundo é instanciada** — nem os `ControlPoint`/`SpawnPoint` que o
mapa traria. É por isso que o serviço "Renderer" também não tem o que coletar (§3).

## 5. NOVO: o Player local nem está registrado no PlayerManager

`PLDBG` (novo) faz a **mesma** chamada que `0x4882de` faz: `pm=[0x11fd0b4]`,
`p = pm->vt+0x30()` (fallback `[pm+0x6c]`), e então mede `[p+0xa4]`, `[p+0xb0]`,
`p->vt+0x54()` (0x6b5da0) e `p->vt+0x1e8(0)` (0x6b946a).

Medido (R320H, dispatches 1/300/600/900/1200/1500/1800):

```
[pl] d=1800 pm=100a7840 p=00000000 vt=00000000 | +a4=0 +b0=0
     | vt+0x54()=0 vt+0x1e8(0)=0 | p+8=0 p+c=0
```

⇒ **`getLocalPlayer()` devolve 0 durante a rodada inteira** (inclusive depois do
FORCEJOIN=900 e do `Game::loadLevel` em 1050). A coleta de `0x4882de` **não chega nem a
ler `[p+0xa4]`**: ela não tem player. O `Player` do inventário (§4) foi criado pelo front
end e **não** foi registrado como local.

`setLocalPlayer` = `0x4f5290` (`mov [ecx+0x6c],arg; ret 4`) e
`PlayerManager::createPlayer` = `0x4f52e1` **não têm call site direto na imagem**
(ambos só por vtable). Foi assim que o `FORCEVIEW=new` do card anterior acabou
funcionando "à mão": ele chamava `0x4f5290` com o argumento errado e depois escrevia
`[pm+0x6c]` na marra.

## 6. `VIEWPUSH` testado com um objeto real: `0x4880dd` REJEITA

Knob novo **`VIEWPUSH=ui`**: usa o último objeto que ocupou `[0x115cdc8]` (o que o
`VIEWNULL` zerou), capturado em `g_bfh_last_uiview`. R320F:

```
[viewpush] #0 mgr=10042f20 obj=160329d0 vt=00d5ac4c obj:+18=10042ee0 +24=00000000
                 +34=0000000f +38=00000000 +40=00000000 list n(antes)=0
[viewpush] #0 0x4880dd -> eax=00000000 list n(depois)=0
```

`vt=0x00d5ac4c` = `BetweenRoundsLogic` (a view de UI). Rejeitada por `0x4880dd`:
sem `[obj+0x24]` (o objeto de id cujo `vt+0x10` tem de valer `0x948b`/`0x9493`) e sem o
caminho de câmera/fov. O registro de 0x90 B só existe para um objeto de view **de
jogo** — e esse objeto é o PlayerControlObject, que não existe (§4).

Instrumento pronto (e agora com `vt`/`+18/+24/+34/+38/+40` no log); não há, hoje,
**nenhum** objeto válido para empurrar.

## 7. Gate R320K (binário final, receita do card, sem knobs novos)

```
presents: 60 120 … 1860 1920                 (32 presents)
host faults: 526   (< 1000)                  [faulttotal] não chegou ao teto do log
SetTransform: 0 ocorrências
[census] 1880: draws=82 shader=0 ff=82 ui=81 lines=1 rt=0 tris=1624 | xform V=0 P=0 W=0
python/bf2/__init__.py md5 612c22961dcc64fd13ed129175d6c4f7  (intacto)
```

Idêntico ao R319K em faults (526) e melhor em presents (32 × 31) ⇒ **sem regressão**.
O critério (`SetTransform(PROJECTION)!=0`, tris de mundo) continua aberto, agora com
**um** motivo nomeado e medido.

Nuance medida na rodada com o caminho de mundo ligado (R320A, `VIEWNULL=1140`):
`after-4882de=0`, `after-gc-ec=100`, `after-46db82=100`, **um host fault** e
`after-renderFrame = 0x4801` (o card anterior registrou 0x4800) — o bloco de mundo
executa e sobrevive, mas o `renderFrame` leva um fault por dentro.

## 8. Instrumentos desta rodada (todos por env, custo zero desligados)

| knob | o que faz |
|---|---|
| `HUDDBG=<d>\|-1` | estado real do BF2HudManager (`[engine+0x1c]+0x30`): vt, `+428`, `+429`, `+b8` (+vt/slots), `+c0` |
| `HUDACT=1` | põe `byte[hud+0x428]=1` (o "destravar" do card, agora no objeto certo) |
| `HUDVIEW=<hex>` | escreve `[hud+0xb8]` |
| `HUDCALL=<d>` | chama `0x945dbf(this=hud)` e imprime o retorno |
| `HEAPSCAN=<vt>[,…]` (+`_AT`,`_EVERY`,`_LO`,`_HI`) | inventário de objetos vivos por vtable (até 8) |
| `PLDBG=<d>\|-1` | Player **local** de verdade: `p`, `[p+0xa4]`, `[p+0xb0]`, `vt+0x54()`, `vt+0x1e8(0)` |
| `COLLECTDBG=1\|2\|3` (+`_AT`) | probes **dentro** de `0x4882de` (vetor coletado antes do laço, estado do mgr) |
| `VIEWPUSH=ui` | empurra o último objeto de `[0x115cdc8]` como registro de view |

## 9. Próximo passo, com endereço (e uma armadilha)

1. **Criar/anexar o PlayerControlObject**: a câmera vem do PCO — os asserts do binário
   provam: `0xdf1040 "pco->getCameras().size() > 0"`, `0xdf1018 "PlayerControlObject has
   no cameras: "`, `0xdec127 "?!(getPlayerControlObject(getParent()) && …)"`,
   `0xded8bc "getOccupingPlayer()->getCamera()"`. Sem PCO não há câmera, sem câmera não há
   view, sem view `0x4882de` empurra nada (medido nas duas fontes, §3).
2. **Caminho do GameEvent** (mais barato que a rede): existem os nomes
   `ECGameGNPlayerSpawned` (0xd419f8), `ECNetworkNEPlayerSpawned` (0xd4183c),
   `CreateKitEvent` (0xd41400), `UpdateKitEvent` (0xd415cc) e os
   `?$GameEventMakerMaker@…` registrados — postar "player spawned" na fila de eventos do
   cliente pode criar/anexar o PCO **client-side**, sem passar pelo servidor.
3. **Caminho do servidor in-process**: `dice.bf.SpawnManager` (vt `0x01126d48`),
   `SpawnPoint` (`0x0111fb1c`), `pmgr_setClosestCPSpawn` (0xd4c2d0),
   `GameLogic.setKit` (0xd7504c), `PlayerSpawn`/`SquadLeaderSpawn` (0xd4bde8/0xd4bd5c).
4. `Player+0xa4`/`+0xb0` são **handles `ref2`** (`[p]` = bloco, `[p+4]` = objeto) —
   `Player::vt+0x54=0x6b5da0` lê `[this+0xa4]->+4`; `vt+0x1e8=0x6b946a` primeiro tenta
   `0x6b8844` (`Player::getCamera`, caminho **commander**: `vt+0x148()` + `[0x116f62c]` +
   `vt+0xd0`), depois `[this+0xb0]->+4` (kit) e por fim `vt+0x54()`.
   O ctor (`0x6bfa5d`) e `vt+0x508`/`+0x510` (`0x6bfade`/`0x6bfaf0`) **zeram** os dois.
5. **Armadilha medida**: **não** usar `GTRACE` em `0x945dbf`/`0x94cdfb`/`0x945e1f`. Eles
   estão em `sub_missing.c` (patch via `missing_install`), e o `GTRACE` não consegue
   resolver o corpo por `guest_fn_raw` ⇒ imprime `interpretador parou; call engolido` e a
   função **não executa**. Medido no R320A: parece que as três "não fazem nada". O único
   dado válido ali é o `ecx`/`ret` de entrada.
