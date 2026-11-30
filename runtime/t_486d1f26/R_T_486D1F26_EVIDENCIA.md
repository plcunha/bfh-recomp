# t_486d1f26 — quem reescreve `last = first` na lista de draw entries do viewport

Continuação de `t_d5f6a3d7`. Pergunta: **qual função** reescreve `last = first` no
vetor de draw entries do viewport do RendDX9 (`cont = [[scene+0x34c]]+0x38`) logo
depois do build da cena com a view finita, e **qual teste** decide o descarte.

## 0. Resposta curta (medida, não inferida)

1. **O escritor é o próprio método de frame do viewport.** `sub_70195573`
   (`[scene+0x34c]`, shard_0007) chama, na PRIMEIRA instrução depois do prólogo,
   `sub_70196825(ecx = viewport+0x38, 0, 0)` — o `assign(0,0)`/`clear()` do vetor —
   que vai em `sub_701961e8` e faz `_Mylast = _Myfirst` (`MR32(esi+8) = eax`).
   Ou seja: **não é um cull pós-build; é o RESET por frame da lista**, e ele roda
   em todo frame (medido pelos wrappers: `n 256 -> 0` no present 767 e
   `n 0 -> 0` em 768, 769, 770, 771, ...).
2. **O que muda com a view finita é quantas entradas a COLETA empurra:** no mesmo
   método, `sub_70195573` sai com `n 0 -> 256` no present 766 e com `n 0 -> 0`
   em todos os seguintes. A coleta empurra por
   `sub_7019662a <- sub_70196863 <- sub_701968ff <- sub_70194109 (recursivo)`
   `<- sub_70195238 <- sub_70195573` (bt do watchpoint).
3. **O teste que decide** é `sub_7020fab2(ecx = frustum, arg1 = PONTO, arg2 = R)`
   (shard_0000), chamado de `sub_70195238` (shard_0006) uma vez por célula:
   para cada um dos 6 planos em `frustum+{0,0x10,0x20,0x30,0x40,0x50}`
   `d = dot(plano.xyz, ponto) + plano.w`; `fcompare(d, R)` → **`d < R` ⇒ descarta**
   (return 0); `NaN` (unordered) ⇒ passa; 6 planos passando ⇒ visível (1).
   Operandos medidos na seção 4.
4. **O gate do card NÃO foi atingido** — e a razão está medida: forçar o veredito
   de `sub_7020fab2` para "visível" (corpo rodando, só o resultado sobrescrito)
   **não repopula a lista** (`n` fica 0 até o present 2540, censo `draws=9
   tris=5635`), mesmo com o teste sendo chamado em todo frame (G6: ~5
   chamadas/frame). Logo o descarte efetivo tem um **segundo portão depois**
   dele, dentro de `sub_70195238` — seção 6.

## 1. Instrumento: watchpoint de hardware (o watch de guest do runtime é inerte aqui)

* O runtime tem `watch_check()` (cpu.h, `WCHK(ip)` por instrução), mas **nenhum
  shard deste build foi liftado com `WATCH=1`**: `grep -c WCHK gen/rdx/*.c` = 0
  em todos. Logo o watch de guest nunca dispara para código da DLL. (O knob VPW
  que eu adicionei fica inerte — registrado para não se repetir a tentativa.)
* Solução medida: **watchpoint de hardware do gdb**, armado de dentro do probe no
  instante exato, via um ponto de parada dedicado `vpw_gdb_arm(guest_addr)`
  (`pool_camwrite_probe.c`, knob `VPW_GDB=1`). O script `/tmp/w1.gdb`
  (`src/watch_hw.gdb`) lê `$edi`, calcula `host = g_mem + guest`, cria
  `gdb.Breakpoint("*0x…", gdb.BP_WATCHPOINT, gdb.WP_WRITE)`
  (`BP_HARDWARE_WATCHPOINT` **não** é aceito pelo gdb 15 via Python: "Do not
  understand breakpoint type to set"; `BP_WATCHPOINT` cria hardware watchpoint),
  imprime `bt` + `g_cur_cpu->eip` (offset 32 do `struct CPU`) e continua.
  `handle SIGSEGV/SIGBUS nostop noprint pass` é obrigatório (o runtime usa SIGSEGV
  para página de guest).
* Dois modos de arm: `VPW=1` (no primeiro Present com `n>0`) e `VPW_CTOR=1`
  (no ctor do viewport `sub_70192b63`) — o segundo é o que pega os **push_back**
  que constroem a lista.

## 2. G1 — o escritor de `last` (view finita, gdb, arm em n>0)

```
[vpw] arm cont+8 = 2d65e5a0 (present 775, n=256, valor inicial=594603e0)
[GDB] ARM guest=0x2d65e5a0  g_mem=0x155454800000  host=0x155481e5e5a0
[GDB] WATCH #1 host=0x155481e5e5a0 valor=0x5945ffe0 guest_eip=0x70196209
#0  sub_701961e8          <-- MR32(c->esi+0x8u) = c->eax   (last = first)
#1  sub_70196825          <-- assign(0,0) do vetor (ecx = viewport+0x38)
#2  sub_70195573          <-- método do viewport ([scene+0x34c])
#3  sub_701202e9          <-- [scene+0x34c] -> sub_70195573 ; tail [scene.vt+0xec]
#4  dsp_call / di_inner / dispatch_indirect
#7  sub_701269c0          <-- scene render
#11 sub_70006fb4_lifted   <-- scene-render caller hook (exe 0x472f05)
```
O valor escrito é `0x5945ffe0` = `first` do vetor. A timeline do mesmo run:

```
[vpl] present=775 first=5945ffe0 last=594603e0 cap=594604d0 n=256
[vpl] present=776 last=5945ffe0  n=0   <== ZEROU AQUI
```

## 3. G3 — segunda medida independente (rename + wrapper) e a COLETA

Renames (`src/rename_vpr.sh`): `sub_70195573` (shard_0007) e `sub_70196825`
(shard_0014) → `_lifted`, com wrappers em `pool_camwrite_probe.c` (`VPR=1`) que
imprimem os argumentos e o `n` do vetor **antes e depois**. Watch de hardware
armado no CTOR (`VPW_CTOR=1`), view finita:

```
[vpw] ctor arm cont+8 = 2d665290 (viewport 2d665250)   valor inicial = 0
[GDB] WATCH #2  valor=594375b8 first=594375a0 n=6    bt: sub_7019662a <- sub_70196863
                                                            <- sub_701968ff <- sub_70194109 (x3)
                                                            <- sub_70195238 <- sub_70195573_lifted
[GDB] WATCH #3  n=7    (idem)
[GDB] WATCH #4  n=8    (idem)
...                        (cresce até 256)
[vpr] sub_70196825(present=766) cont=2d665288 args=(00000000 00000000 00000000) n 0 -> 0
[vpr] sub_70195573(present=766) vp=2d665250 cont=2d665288 n 0 -> 256     <== COLETA
[vpr] sub_70196825(present=767) n 256 -> 0                               <== RESET
[vpr] sub_70195573(present=767) n 256 -> 0                               <== coleta vazia
[vpr] sub_70196825(present=768) n 0 -> 0
[vpr] sub_70195573(present=768) n 0 -> 0
... (769, 770, 771 idem)
```

Leitura: o reset roda **todo frame**; a coleta roda **todo frame**; o que muda
entre os estados é o número de entradas que passam (256 → 0). Isso corrige a
leitura do card pai ("um evento posterior ao build reescreve só `last`"): o evento
existe, mas é o **reset de frame**, não um cull pós-build.

## 4. G5 — o teste e os operandos (VPV)

`sub_7020fab2` renomeado (shard_0000) e envolto por um wrapper (`VPV=1`) que
imprime o frustum, o ponto, o `R` e os 6 planos; `VPV_CAP`/`VPV_FROM` limitam as
linhas. View finita, present 775, `F = 0x105ad8cc` (= RenderView 0x105ad690 +0x23c):

```
[vpv] present=775 #1 F=105ad8cc arg1=2da9b654 arg2=725.202
[vpv]   ponto=(0 129.196 0)
[vpv]   plano+00 n=(0.707107 0 -0.707107)        w=-0        dot+d=0        (d < R)
[vpv]   plano+10 n=(-0.707107 0 0.707107)        w=-0        dot+d=0        (d < R)
[vpv]   plano+20 n=(-0.332844 0.882286 -0.332844) w=24.8392  dot+d=138.827   (d < R)
[vpv]   plano+30 n=(0.332844 -0.882286 0.332844) w=-24.8392 dot+d=-138.827  (d < R)
[vpv]   plano+40 n=(0.623871 0.470713 0.623871)  w=-1108.53 dot+d=-1047.71  (d < R)
[vpv]   plano+50 n=(-0.623871 -0.470713 -0.623871) w=1090.53 dot+d=1029.71  (passa)
[vpv]   -> visivel=0
[vpv] present=775 #2 arg1=05feea50 arg2=181.019  ponto=(384 0 384)  -> visivel=0
[vpv] present=775 #3 arg1=05feea50 arg2=181.019  ponto=(640 0 384)  -> visivel=0
```

* (a primeira versão do wrapper lia os argumentos 4 bytes fora — `[esp+8]` em vez
  de `[esp+4]` — e por isso imprimia `arg1`=bits de float; corrigido em G5:
  cdecl, `[esp+4]` = arg1 (ponteiro do ponto), `[esp+8]` = arg2 (float `R`).)
* `arg1` = **ponteiro** do ponto (o `arg2` que o card pai chamava de "bbox" é, na
  verdade, `[node+0x6c]`, um float); o ponto medido é o **centro da célula do
  terreno**: `(0,129.196,0)`, `(384,0,384)`, `(640,0,384)`; `R` = `725.202`,
  `181.019`, `181.019` (raio/extensão da célula).
* Semântica lida no lift (`shard_0000.c`): 6 planos em `F+{0,0x10,0x20,0x30,0x40,0x50}`;
  `d = dot(n, ponto) + w`; `fcompare(d, R)`; `pf=0` (isto é `d < R`) ⇒ `return 0`
  (invisível); `unordered` (NaN) ⇒ segue para o próximo plano; os 6 ⇒ `return 1`.
  **É por isso que a view NaN preserva tudo**: todo `d` é NaN → unordered → passa.
* **O frustum usado é DEGENERADO**: os pares laterais têm `w = ±0` (meia-extensão
  horizontal ZERO) e o par frente/trás está a **18** de distância (`w = -1108.53` e
  `+1090.53`) — exatamente o estado `fov = 0`, `zf = 18` que o CAMDUMP lê no
  RenderView `0x105ad690`. Com o par lateral em `w=0`, qualquer célula fora do
  eixo da câmera cai em `d < R` na primeira comparação.

## 5. G6 — o teste É chamado todo frame, e o mundo continua fora

`VPV_1PP=1` (uma linha por present, com contador global de chamadas),
`VPV_FROM=780`, view finita:

```
[vpv] present=780 #1 chamadas=91  F=105ad8cc arg1=2da71a04 arg2=725.202
[vpv]   ponto=(0 129.196 0)
[vpv]   plano+00 n=(0.707107 0 -0.707107) w=-0 dot+d=0 (d < R)  <== 1o plano já descarta
...
[vpv] present=781 #2 chamadas=96   ponto=(0 129.196 0) -> visivel=0
[vpv] present=782 #3 chamadas=101  idem
[vpv] present=783 #4 chamadas=106  idem
```

⇒ **o teste roda em todo frame depois da câmera real** (~5 chamadas/frame, sempre
na MESMA célula `(0,129.196,0)`): a caminhada para logo nos primeiros nós, e o
primeiro plano (`w = 0`, normal `(0.707,0,-0.707)`) já dá `d = 0 < R = 725.202`.
O frustum é degenerado: os 6 planos passam pelo olho
(`dot(n,eye) + w = 0` em todos) — os laterais com `w = ±0` (meia-extensão
horizontal ZERO, coerente com `fov = 0`) e o par frente/trás a **18** de distância
(`w = -1108.53` e `+1090.53`; 1108.53 - 1090.53 = 18 = o `zf` do RenderView).

## 6. Tentativa de gate: forçar o veredito do teste — negativo medido

`VPV_FORCE=<present>`: a partir daquele present o wrapper roda o corpo (efeitos
colaterais intactos) e sobrescreve só o resultado para 1 ("visível").

```
[vpv] VPV_FORCE=800: veredito forcado para 1 a partir do present 800
[vpl] present=800 first=5946c1a0 last=5946c1a0 cap=5946c690 n=0
[vpl] present=900 n=0
  [census] present 900: draws=9 ff=9 rt=6 tris=5635
  [census] present 2500: draws=9 rt=6 tris=5635
```

⇒ **forçar `sub_7020fab2` NÃO devolve o mundo** (n fica 0 até o present 2540).
A explicação está no próprio chamador: `sub_70195238` tem **uma segunda bateria de
testes depois** do veredito de visibilidade (`shard_0006.c`, blocos
`L_7019527b..L_701952d0`): compara `[edi+0x5c]` (o `this` do nó) com
`[ebx+0x50]`, `[ebx+0x5c]`, `[ebx+0x64]` (AABB do objeto) e, se cair em
`L_701952d0`, refaz `d = dot(plano, ponto) + w` com um plano do mesmo frustum e
compara com a constante em `0x702c96fc`; só o caminho que passa por
`L_701952bd` marca `[ebx+0xf4]=1`/`[ebx+0xfc]=1` e segue para a chamada de
`sub_70194109` (que empurra). Ou seja: o descarte tem (pelo menos) dois portões —
`sub_7020fab2` (medido, descartando já no 1o plano) e a segunda bateria de
`sub_70195238`, que ainda não foi instrumentada.

## 6b. Onde parou (gate NÃO atingido)

* Gate exigido: `[camreal] ok=1` **e** `draws>=66` no mesmo present, terreno
  visível, sem mexer na view. Medido: `[camreal] ok 0 -> 1` (present 775+) e o
  censo fica em **9 draws / 5635 tris**; `n` do vetor = 0 até o present 2540.
* Provado por medida: (a) o reset por frame é `sub_70195573` → `sub_70196825` →
  `sub_701961e8` (`_Mylast = _Myfirst`), duas medidas independentes (gdb bt +
  wrapper); (b) a coleta empurra 256 ou 0 conforme o teste de frustum
  `sub_7020fab2` (`d < R` ⇒ descarta; NaN ⇒ passa) e esse teste é chamado em todo
  frame, sempre descartando no 1o plano; (c) o frustum usado é degenerado (planos
  passando pelo olho, laterais com `w=0`, frente/trás a 18 = `zf`), coerente com
  o RenderView `0x105ad690` com `fov=0`, `zf=18`; (d) forçar o veredito de
  `sub_7020fab2` não repopula a lista ⇒ há um segundo portão em `sub_70195238`.
* Próximo card: (i) instrumentar a segunda bateria de `sub_70195238`
  (`[edi+0x5c]` x AABB `[ebx+0x50..0x64]` e o teste com `0x702c96fc`) e medir os
  operandos; (ii) medir **quem deveria gravar `fov`/`zf`** no RenderView
  `0x105ad690` antes do build do frustum (`sub_70120a39`) — o `CAMSETF` do card
  `t_a6db9058` já escrevia esses campos e não mudou o resultado, então a pergunta
  é *em que instância/instante* o frustum é construído.

## 7. Instrumentos entregues por este card

* `pool_camwrite_probe.c`:
  * `vpw_gdb_arm(guest)` — ponto de parada para o gdb armar o watch de hardware
    (`VPW_GDB=1`) no instante do arm; modos `VPW=1` (n>0) e `VPW_CTOR=1` (ctor).
  * `VPR=1` — wrappers de `sub_70195573`/`sub_70196825` com args e `n` antes/depois.
  * `VPV=1` (`VPV_CAP`, `VPV_FROM`, `VPVAT`, `VPV_1PP`) — operands do teste de
    frustum `sub_7020fab2`; `VPV_FORCE=<present>` — diagnóstico que força o
    veredito para 1 (corpo roda, resultado sobrescrito).
* `debug.c`: `watch_report_change()` agora chama o hook fraco `bfh_watch_hook()`
  (usado pelo VPW quando algum shard for liftado com `WATCH=1`).
* `/tmp/w1.gdb` (`src/watch_hw.gdb`) + `gwrap.sh` — cliente sob gdb com o watch.
* `rename_vpr.sh` — renames idempotentes nos shards (com `.pristine`).
* Receitas: `R_G1.sh` (watch em n>0), `R_G3.sh` (watch no ctor + VPR),
  `R_G4.sh`/`R_G5.sh`/`R_G6.sh` (VPV, com e sem force).
* Binários: `/tmp/bfh-vp3` (watch), `/tmp/bfh-vp4` (+VPR), `/tmp/bfh-vp5`/`vp6`/`vp7` (+VPV),
  todos `RT=/tmp/bfhrt_d5f6 RDXOBJ=/tmp/rdxobj_t533 DPOBJ=/tmp/dpobj_dpjt`.
