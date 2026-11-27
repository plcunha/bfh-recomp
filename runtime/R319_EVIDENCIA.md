# R319 — card t_6473688a: por que a lista de views do frame está vazia (com endereços)

Binário de gate **`/tmp/bfh-view`**, 594 845 432 B, md5 **`7b469ad6d465b7b72efd2bebd5a9339a`**
(`SWFOBJ=/tmp/swfobj2 OUT=/tmp/bfh-view ./build_f3d.sh`).
`python/bf2/__init__.py` continua **`612c22961dcc64fd13ed129175d6c4f7`** (imutável, conferido).
Rodadas: R319A…R319K (logs `/tmp/R319*_client.log`).

O card pedia "achar quem escreve `[engine+0x1c]+0x20`". **A pergunta estava no lugar
errado**: a lista de 0x90 B é *por frame* (o próprio `0x4886b5` a limpa no fim, e
`0x4882de` a limpa no começo), então `n=0` num dump entre frames é o estado NORMAL.
O que faltava era o passo anterior: **o bloco de render de mundo do laço de frame nem
roda** enquanto existir uma view de UI, e quando ele roda a coleta não tem entrada
porque **o Player local não tem objeto de controle nem câmera**.

## 1. PROVADO: o bloco de mundo é pulado por causa de `[0x115cdc8] != 0`

`0x4068b2` (chamada em `0x40ffb0` do laço, `sub_00401078_full.c`) é literalmente:

```
4068b2: cmp byte [ecx+0x84],0 / mov eax,[0x115cdc8] / ... →  eax = ([0x115cdc8] != 0)
```

e o laço faz `jne 0x4100a0` (pula TODO o render) quando o retorno é != 0. Isto é,
**enquanto a "view" de UI existir, o engine não desenha mundo nenhum** — ele só
desenha a UI (census 82 draws / 81 ui / 1604 tris é exatamente isso).

Guardas medidas com `VIEWPROBE=1` (R319B, `[vp]` no log), por frame:

| endereço | guarda | medido |
|---|---|---|
| `0x40ff81` | `[engine+0x104] == 0` | `0` (passa) |
| `0x40ff8e` | `0x46659c() == 0` | `0` (passa) |
| `0x40ffa1` | `0x46dcd4([engine+0xf8]) != 0` | `1` (passa) |
| `0x40ffb0` | `0x4068b2(engine) == 0` | **`0` no frame 1, `1` do frame 2 em diante** |
| `0x40ffbc` | `byte [engine+0x86] != 0` | `1` (passa) |

⇒ o muro do render de mundo é `0x40ffb0`, e ele vale porque `[0x115cdc8]`
(`MainMenuLogic 0xd5a164` → `BetweenRoundsLogic 0xd5ac4c`) nunca é destruída no
nosso fluxo (o FORCEJOIN/FORCELEVEL não passa pelo passo que desmonta o front end).

Knob novo: **`VIEWNULL=<dispatch>`** (+ `VIEWNULL_KEEP=1`) zera `[0x115cdc8]`
(no `fj_view_tick`, que roda no início do frame do engine, antes do bloco de render).
É seguro: `0x406eca` (o tick do front end) só toca a view quando `0x4068b2() != 0`.
Medido (R319C/R319E/R319G/R319H): com a view zerada o frame **entra** no caminho de
mundo (`[vp] 40ffb6 b86=1` → `REACH-ffc2` → `pre-collect` → `0x4882de` → `0x46db82`
→ `renderFrame` → `0x4886b5`).

## 2. PROVADO: a coleta (`0x4882de`) tira as views do PLAYER, não de um registro

Disassembly (comentado no card anterior estava incompleto):

* `[engine+0x1c]` = mgr (`0x10042f20`, ctor **`0x487f50`**: `byte[0]=1`, `+4=0`,
  `+8=0.0f`, vetores em `+0xc` e `+0x1c`; dtor `0x4164a2`).
* `0x4882de` = **coleta por frame**:
  1. pega o serviço `"Renderer"` do modmgr (`0xd4a8a0`, `0x11df160->vt+0x48`);
  2. calcula o delta de tempo em `mgr+8`;
  3. **limpa** o vetor de views registradas (`0x489273` = `vector<ptr>::resize(0,0)`,
     chamado em `0x4883b1` com `ecx = mgr+0xc`) — logo o laço seguinte
     (`0x4883f7`, `[mgr+0x10..+0x14)`) é sempre vazio: a "lista registrada" é
     resetada pela própria coleta;
  4. **a fonte real**: `PlayerManager->vt+0x30()` = `getLocalPlayer` (`0x4f528c`);
     se existe, `[ebp+8] = 0x91cb47(player->vt+0x54())`; se `[ebp+8] != 0` →
     `[ebp+8]->+0x24->vt+0x10` (id) comparado com `[0xe99650]`/`[0xe99668]`, e
     `player->vt+0x1e8(0)` (**`0x6b946a`**) → `vt+0xc(0xe9958c)` → o objeto de view
     (com `+0x34` = flag 3D, `+0x24` = id, `+0x18` = câmera) → `0x4880dd(mgr, obj, dt)`.
* **`0x4880dd` = o `push` de UM registro de 0x90 B** (é o "add view" do jogo):
  percorre `obj`, `obj->+0x38`, … ; por objeto checa `vt+0xec`, `[obj+0x38]`,
  `[obj+0x40]`, id `[obj+0x24]->vt+0x10` vs `[0xe995fc]`/`[0xe99650]`, chama
  `0x487e2a`, exige `[obj+0x18]` (câmera) e `|fov - fov| <= [0xd260a8]`; então
  `0x489585` = `vector<0x90>::push_back` em `mgr+0x1c`.
* `0x4886b5` = **consome** a lista no fim do frame: 3D (`[obj+0x34] != 0`) →
  `vt+0xe8(elem+4)`, `vt+0xd8()`, `0x4128d2(obj+0x1f4, elem+0x40)` (copia o rect),
  `0x6592e3(obj)` (= **flush/end-render** do view: `[esi+0x34]->vt+0x78()` +
  `0x8500ca(&esi+0xb0, …)`), `vt+0x54(0, 0x80000000)`; 2D → `vt+0x80(elem+4)`;
  e no fim `0x48955d(mgr+0x1c, 0)` = `resize(0)` ⇒ **a lista é por frame**.

Ou seja: `list n=0` fora do frame não é sintoma; **o que falta é o Player ter
`+0xa4` (objeto de controle) e `+0xb0` (kit/soldado)**, sem os quais
`vt+0x54()` e `vt+0x1e8(0)` devolvem 0 e `0x4882de` não empurra nada.

## 3. MEDIDO: o Player criado pelo PlayerManager não tem controle nem kit

`FORCEVIEW=new` (R319I) cria um `.?AVPlayer@hfe@dice@@` real (vt `0xdf363c`) e o
instala como local; a cadeia que a coleta usa foi medida:

```
[forceview] player chain: p=0x17bfd3f0 [p+0xa4]=0x00000000 [p+0xb0]=0x00000000
            | vt+0x54()=0x00000000 | vt+0x1e8(0)=0x00000000 vt=0x00000000
```

(`Player::vt+0x54` = `0x6b5da0` = `[this+0xa4]->+4`; `Player::vt+0x1e8` = `0x6b946a` =
`0x6b8844(player)` senão `[this+0xb0]->+4` / `vt+0x54()` → `0x465d6f` → `vt+0x4c`.)
**Por isso a lista continua vazia mesmo com um Player "real".** A causa é a mesma
família do card t_daf65f29: o cliente não tem soldado/herói criado, então não há
kit/objeto de controle, então não há câmera, então não há view a submeter.

## 4. O caminho de mundo estava MORTO no lift (três alvos) — consertado

Com `VIEWNULL` o frame passa a executar código que nunca rodava, e o dispatcher
engolia três alvos ausentes (medido: `[missing] tail dispatch a 0x00945dbf … topo=0x70053a58`
e `[missing] chamada indireta a 0x0094cdfb … feita de 0x008121c6`, seguidos de
285–447 host faults). Adicionados a `missing_targets.txt` e liftados por
`tools/lift_missing.py` (56 funções em `sub_missing.c`, 0 falhas):

* **`0x945dbf`** — método do `ClientGameLogic` (esi=this): `if ([0x115cdc8]) return;
  if (!GameClient) return; if (!ClientGameLogic) return; PlayerManager->vt+0x30();
  if (!byte[this+0x428]) return; if (![this+0xb8]) return; return [this+0xb8]->vt+0x48();`
  ⇒ **é o passo que decide/cria a view do jogo** (e mede-se `cgl+0x428 = 0`, ver §6).
* **`0x945e1f`** — irmão: anexa o local player à view via
  `ClientGameLogic[0x116f628]->vt+0x60(player, [this+0xec][…])` (já existia no lift).
* **`0x94cdfb`** — `ClientGameLogic::update` (1409 insns / 274 blocos) chamado de `0x008121c6`.
* **`0x949b5c`** — método pequeno do objeto de view (`byte[+0x48..+0x4b]`), chamado
  de `0x00948ec7`; era o "baseline do gate" e passou a ser caminho crítico.

Efeito medido (R319G → R319H): antes, SIGSEGV em `guest eip=0x20000000`
(leram `0xCCCCCCCC` de campo não inicializado); depois, **`renderFrame` retorna**
(`[vp] after-renderFrame = 0x4800`).

## 5. O que ainda quebra depois do renderFrame (medido, R319H)

```
[vp] after-46db82 = 0x64
[vp] after-renderFrame = 0x4800
[msvcp] ??$?M left operand 0xffffffc8 is not a string (…)  bad-left call site: ret=0x00862072
[gs] live frame ebp=0x0000001c: cookie@[ebp+0x70]=0xffffffff expected=0x5552e5eb
*** guest terminated the process: exit code 0xc0000409
```

`0x86204e` é um `map::_find` + `operator<` de `std::string` (`ds:0x12b95a0`); a chave
que chega é `0xffffffc8` (−0x38) — um ponteiro negativo vindo de estrutura não
inicializada. A pilha no /GS mostra `0x48955d` (o `resize(0)` do `0x4886b5`) na
cadeia. **Não é o muro do card, é o próximo degrau**: enquanto `0x4886b5` roda com
0 elementos ele ainda passa por `0x48955d` (que constrói o elemento default de
0x90 B via `0x488a9a`) e por algum consumidor que espera estado que o front end
normal teria deixado.

## 6. `[cgl+0xb8]` NÃO é um objeto de view (negativo medido, R319J)

```
[vpm] cgl=157b1030 +428=0 +b8=157b1690 vt=157b1690
      | b8: +18=0 +24=157b16b0 +34=0x101 +38=0 +40=157b16d0
```

`[0x157b1690] == 0x157b1690` (auto-referente) = sentinela de lista/estrutura, não
objeto com vtable. `VIEWPUSH=cgl` (chama `0x4880dd(mgr, [cgl+0xb8], 0.016)` logo
depois da coleta, antes de `0x4886b5`) **cai em fault loop** (13 768 host faults).

## 7. Gate (R319K, receita do card anterior, sem knobs novos)

```
presents: 60 120 … 1860                (31 presents; census vai até 1880)
host faults: 526   (< 1000)   [faulttotal] não chegou ao teto
SetTransform: 0 ocorrências
[census] 1880: draws=82 shader=0 ff=82 ui=81 lines=1 rt=0 tris=1604 | xform V=0 P=0 W=0
python/bf2/__init__.py md5 612c22961dcc64fd13ed129175d6c4f7  (intacto)
```

**O binário novo não regride o baseline**: 526 faults e 31 presents, igual ao R318B
(535 / 32). `SetTransform(PROJECTION)` continua 0 — o critério do card **não** foi
fechado, e agora está claro que ele depende de UM passo anterior: dar ao Player
local kit/soldado + objeto de controle + câmera (senão `0x4882de` não tem o que
empurrar), e consertar o consumidor que quebra depois do `renderFrame`.

## 8. Instrumentos entregues (todos por env, custo zero quando desligados)

| knob | o que faz |
|---|---|
| `VIEWPROBE=1` | imprime as 5 guardas do bloco de render (1ªs 4x por tag) e o estado do mgr (`[vpm]`: `reg=[..+0x14)` n, `list=[..+0x24)` n, ids `0xe995fc/0xe99650`, `byte[0x10fb6c8]`, `cgl+0x428`, `[cgl+0xb8]` + slots) em `ff76`/`REACH-ffc2`/`at-41005d`/`pre-collect`/`post-collect`/`at-4886b5` |
| `VIEWNULL=<d>` / `VIEWNULL_KEEP=1` | zera `[0x115cdc8]` no início do frame (liga o caminho de mundo) |
| `VIEWREGW=1` (+`VIEWREGW_DUMP=<d>`, `WATCHLOG=1`) | watch de escrita em `[engine+0x1c]+0x10` (vetor de views registradas) |
| `VIEWPUSH=<hex>\|cgl` | injeta um registro de view entre `0x4882de` e `0x4886b5` (para testar o pipeline com um objeto escolhido) |
| `FORCEVIEW=new` + `NEWPLAYER_ARG` | cria Player e mede a cadeia `[p+0xa4]/[p+0xb0]/vt+0x54()/vt+0x1e8(0)` |
| `GTRACE=0x4882de,0x4880dd,0x4886b5` | (já existia) entry/exit dos três, com `ecx` e args — foi assim que se viu que `0x4882de` **nunca era chamada** sem `VIEWNULL` |

## 9. Próximo passo, com endereço

1. **`ClientGameLogic::startLevel`/update até `+0x428`**: `0x945dbf` só cria a view do
   jogo quando `byte[cgl+0x428] != 0`; medido **0**. Achar quem escreve `+0x428`
   (é o flag de "partida iniciada" do lado do cliente) e o que o mantém 0 no nosso
   fluxo. Sem isso `[cgl+0xb8]` continua sentinela e nada é registrado.
2. **`Player+0xa4` / `Player+0xb0`**: quem os preenche (objeto de controle / kit).
   `Player::vt+0x54 = 0x6b5da0`, `Player::vt+0x1e8 = 0x6b946a`, e `CREATE` pelo
   `PlayerManager::createPlayer 0x4f52e1` devolve player sem nenhum dos dois.
   O caminho real é o spawn (soldado/herói), o mesmo muro do card t_daf65f29.
3. **Consumidor pós-`renderFrame`**: `0x86204e` (`map::find` com chave `0xffffffc8`)
   / `/GS` em `0x48955d`; provavelmente falta um pedaço de estado que o front end
   normal deixa. Com um registro válido na lista (item 2 resolvido) isto muda.
4. Só então: `GLDUMP` nos frames do load + `CENSUS=1` e o critério
   (`SetTransform(PROJECTION) != 0`, tris de mundo 10^4–10^5).
