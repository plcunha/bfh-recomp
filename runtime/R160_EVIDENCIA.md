# R160 — o frame do gate é **só UI** (82 quads, 0 geometria de mundo) e o render não “morre”: o cliente entra em `GameClient::shutdown` e o laço de frame nunca volta

Card **t_e1db5f6d**. Rodadas deste card: **R160A/R160B** (gate com `GLLOG`/`FXTRACE`),
**R161A** (`DRAWSEQ=1400`), **R162A** (`COMWHO`), **R163A/R164A/R167A/R168A** (gdb preso no spin),
**R166A** (`FAULTSTOP=400`), **R169A** (`NOQUIT120=1`).
Binário de gate: **`/tmp/bfh-crt` md5 `aef767ff4f507665567ddd2e9dd87597`**; builds de medida
`/tmp/bfh-r161` … `/tmp/bfh-r169` (mesmo `build_f3d.sh`, só os `.c` do runtime mudam).

---

## 0. Resultado em uma linha (três medições que mudam a leitura do card pai)

1. **A medição “82 draws / 1 564 186 tris vs 50 / 1 176 484” do R145 estava mal lida**: `g_tris` **não é
   zerado no present** (`bfh_gl.c:metal_present` zera só `g_draws_since_present`), então aquele número é
   **cumulativo desde o boot**. O número por frame é `g_draws_since_present`. Com `DRAWSEQ=1400` (novo) o
   frame 1400 tem **82 draws e todos são quads de UI em clip space** (`z=0.500`, `w=1.000`, caixa NDC
   dentro de `[-1,1]`, `n` de 16 a 702) — **nenhuma geometria de mundo é submetida**. O “mundo entra” não
   aconteceu: o que entra é a **UI de jogo** (`Ingame/Scoreboard/Optionbar/option_active0.tga`).
2. **O `present` não “para em ~1400”**: o **laço de frame** vai para `GameClient::shutdown` (0x4f2565) no
   frame seguinte ao retorno da thread de rede (`tid=105`, entry `0x0082c2b9`) e **nunca volta a
   apresentar**. Prova: `FAULTSTOP=400` (R166A) imprime a pilha de retorno do guest dentro do spin e ela
   tem `0x004f260b (sub_004f2565)` → `0x004f31cb (update do cliente)` → `… 0x0040fe28 (laço do engine)`.
3. **O `[fatal] host fault … rdi=0x0` não é deref de NULL num objeto**: é `mov (%rax),%eax` em
   `sub_0069a970` (destrutor de container) com `rax = g_mem + índice selvagem` (`fault addr=0x7ffed517cfff`
   = `g_mem 0x7ffdff200000` + `0xd5f7cfff`). O `rdi=0x0` que o handler imprime é só o registrador; o
   **`this` do container é um endereço de CÓDIGO** (`0x006991e5` = `0x006991ad + 0x38`), e o laço
   `for (edi = vec->count; edi-- > 0;)` roda **~4×10⁹** iterações chamando `operator delete` (0x4032c2 =
   `msvcp90`) em ponteiros inválidos ⇒ uma linha de fault por iteração ⇒ as 664 232 linhas medidas.

---

## 1. Instrumentos novos (todos **OFF** por default)

| knob/arquivo | para que serve |
|---|---|
| `FAULTSTOP=<n>` (`main.c`, `bfh_segv`) | o pager de demanda serve o fault e o guest repete: quando o **mesmo rip** falha `n` vezes seguidas, imprime estado do guest + `guest_backtrace` + backtrace do host e mata o processo (`_exit(99)`). Foi assim que se leu a pilha do spin **sem** gdb. |
| `DRAWSEQ=<frame>` (`bfh_gl.c`) | uma linha por draw do frame com a **caixa NDC final** (depois do caminho de vértice da CPU), render target, `zmode`, blend e `OFFSCREEN` quando a caixa não toca `[-1,1]`. |
| `COMWHO` (com.c) | passou a cobrir também `DrawPrimitive/DrawPrimitiveUP/DrawIndexedPrimitive` (antes só BeginScene/Clear/EndScene/Present); mostra o **call site do guest** de cada família de draw. |
| `NOQUIT120=1` (`win32_ext.c`, `fj_hook_tick`) | **DIAGNÓSTICO**: zera `[GameClient+0x120]` (flag de shutdown) a cada dispatch, para rodar o que vem **depois** da transição sem o shutdown. |
| `CRT=<binário>` (`R101_pair.sh`) | permite rodar o par com `/tmp/bfh-rNNN` sem trocar `/tmp/bfh-crt`. |
| `/tmp/bfh-run-noraslr`, `/tmp/bfh-run-r168` | `exec setarch -R /tmp/bfh-rNNN` — **ASLR desligado**: base do PIE medida `0x555555554000`, então `rip do host − base = offset no binário` (é o que permite `nm`/`addr2line` em qualquer log). |

---

## 2. O que o frame 1400 desenha (DRAWSEQ=1400, R161A)

```
[gl] present 1400: 82 draws, 1508470 tris (CUMULATIVO), PNG written (1280x720)   md5 e4f663df…
  [drawseq] #1  pt=5 n=64  tex=120 rt=0 zmode=0x0 blend=0x3c98b ndc=[-1.000..1.000]x[-1.667..1.000] z=[0.500..0.500] w=[1.000..1.000]
  [drawseq] #3  pt=5 n=32  tex=122 rt=0 … ndc=[-1.000..1.000]x[0.559..1.000]  z=[0.500..0.500]
  [drawseq] #43..#76  pt=5 n=16 tex=132 … ndc=[-1.000..-0.969]x[0.920..1.000] z=[0.500..0.500]   (34 quads idênticos)
  [drawseq] #77 pt=4 n=702 tex=65 … ndc=[-1.000..-0.988]x[1.000..1.000]  z=[0.500..0.500]          (faixa colapsada na borda)
  [drawseq] #79 pt=4 n=24  tex=0  … ndc=[-1.002..1.002]x[-1.003..1.003] z=[0.000..0.000]           (quad de fundo)
```

* **82/82 draws** são `TRIANGLESTRIP/TRIANGLELIST` com `SetStreamSource` de **stride 0x10** (só
  `POSITION` — `FXTRACE=1400`, R160B) e **z=0.5, w=1** — ou seja, a UI do front end enviada já em clip
  space. Não há um único draw de mesh (stride 0x18 + `SetVertexDeclaration 0x30006880`): o stream de
  `FXTRACE=1400` tem 309 linhas `D …` e **nenhum** `SetVertexShaderConstantF`/`DrawIndexedPrimitive` de
  mundo.
* Consequência para o item 4 do gate: o PNG `e4f663df…` não é “o mundo escondido atrás da UI”, é **a UI
  e nada mais**. A frase “a geometria do mundo entra” do R145 §5 deve ser lida como “a UI de jogo
  (`option_active0.tga`) passa a ser construída”.

---

## 3. O que realmente interrompe o render: `GameClient::shutdown`

Sequência medida (R156A/R157A/R161A/R166A — idêntica em todas):

```
[gl] present 1400: 82 draws …                       <- último present
[thread] end tid=105 (returned, eax=0x00000000)     <- thread do NetClient (entry 0x0082c2b9) RETORNA
[fatal] host fault rip=… (enxurrada, rip constante) <- laço de frame preso
```

Cadeia do guest no spin (`FAULTSTOP=400`, R166A — `guest_backtrace`):

```
[ 2] return 0x00699ab7   (sub_006999f6 + 0xc1)   <- call sub_0069a970 (destrutor do container em this+0x38)
[ 4] return 0x0069b120   (sub_0069b118 + 0x8)    <- deleting destructor: call 0x6999f6
[ 5] return 0x004f260b   (sub_004f2565 + 0xa6)   <- `call [MR32(this+0xc0)]` com arg=1  (0x4f2605)
[ 6] return 0x004f31cb   (update do cliente)     <- `cmp byte [esi+0x120],0 ; jne -> call 0x4f2565` (0x4f31bc)
[11] return 0x0040fe28   (laço de frame do engine)
```
(`[0]`/`[1]` do walk são lixo de pilha — `0x6991e5/0x6991ad` são endereços de retorno antigos; o walk do
guest não distingue. As entradas `[2]…[6]` casam com os call sites do lift, uma a uma.)

`0x4f2565` é o **shutdown** do cliente (`[+0xfc]=0`, `LevelManager vt+0x250`/`vt+0x18`, `0x815b72` que é o
net shutdown, `[+0xc4]->vt+0x1c(13)`, console `[0x11df164]->vt+0x14(…)`) e é chamado **porque
`[GameClient+0x120] != 0`**. Quem escreve esse byte é o caminho de rede (família `0x8e1e8b`, que usa
`[+0x114]`/`[+0x120]`/`[+0x124]` — o mesmo layout), i.e. o **fim da conexão**.

---

## 4. O spin, com números (gdb preso no rip + FAULTSTOP)

`rip` do host (ASLR off) = `0x555568a957d7` = **`sub_0069a970 + 0x3d9`**, instrução `mov (%rax),%eax`
com `rax = g_mem + (*ptr)`. Estado medido (R168A, gdb):

```
GameClient [0x116e390]      = 0x147283b0
MR32(GameClient+0xc0)       = 0x14870780   vt = 0x00de7f6c   <-- objeto de UI, ÍNTEGRO
  obj+0x04 = 0x408007ad  obj+0x10 = 1  obj+0x14 = 0x0a  obj+0x18 = 0xa0
  container = obj+0x38 -> base(+0x10) = 0x1487d140   count(+0x14) = 8   [+0x18] = 0   [+0x1c] = 1
  vetor @0x1487d140: 1487d160 00000000 00000000 00000000 00000000 …     (1 ponteiro + 7 NULLs)
regs no fault: eax=0xd5f7cfff ecx=0x006991e5 esi=0x006991e5 edi=0xf1d33b77
fault addr   = 0x7ffed517cfff = g_mem + 0xd5f7cfff
```

Ou seja: **o objeto e o vetor estão sãos** (8 elementos, 7 NULL, 1 ponteiro de heap). O que está errado é
o **`this` com que `sub_0069a970` é entrado**: `0x006991e5` é `0x006991ad + 0x38`, e `0x006991ad` é
**dentro de `sub_006990dc`** (código!). O `edi` (contador) também é lixo (`~0xf1d33b77` em todas as
rodadas), então o laço `dec edi; lea eax,[base+edi*4]` anda `~4·10⁹` posições.

Como o `this` (que o guest guarda em **esi**, registrador callee-saved) vira endereço de código: o corpo
de **0x6999f6** guarda `this` em `esi` (`8b f1 89 75 f0`) mas faz cinco chamadas virtuais
(`mov ecx,[esi+0x24]; mov eax,[ecx]; push edi; call [eax+0x30]`, idem `+0x34/+0x28/+0x2c/+0x30`) **sem
recarregar `esi`**. Cada uma dessas chamadas termina no **epílogo SEH compartilhado `0x8adfff`**
(`mov ecx,[ebp-0xc]; mov fs:0,ecx; pop ecx; pop edi; pop edi; pop esi; pop ebx; mov esp,ebp; pop ebp;
push ecx; ret`), que **descarrega em `esi/edi/ebx`** o que estiver na pilha. No binário, **0x6999f6 não
tem prólogo** (os bytes em `0x6999f6` são `6a 04 b8 86 81 c3 00 e8 …`, direto no corpo, e ele usa
`[ebp-0x10]`/`[ebp-4]` — o `ebp` **do chamador**): é um fragmento que só é coerente quando o frame SEH
existe; entrado pelo `deleting destructor` 0x69b118 (uma chamada nova), o epílogo pops valores velhos da
pilha — entre eles endereços de retorno como `0x006991ad`.

**Consequência**: `lea edi,[esi+0x38]` no fim de 0x6999f6 calcula `0x006991e5` (código), e o destrutor de
container `0x69a970` é chamado com `ecx` = esse endereço ⇒ o vetor “virtual” é lido de dentro do `.text`
⇒ laço de ~4·10⁹ iterações ⇒ o laço de frame não retorna mais.

---

## 5. O que isso significa para o gate (item 4)

* O frame visível **não é** “mundo escondido”: é a UI do front end, e **nada de mundo é submetido**.
  Fechar a UI de menu (o que o card pede) **não** basta: o cliente não chega a montar o renderizador de
  cena do nível — o `LevelManager` do cliente continua dormente (`vt[0x14]=0x51415e` startLevel e
  `vt[0x20]=0x4ff568` nunca são chamados pelo cliente, já medido no R144) e quem ativou o mundo foi o
  `Game::loadLevel` chamado **pelo knob** (`FORCELEVEL_GAME=1`), num `Game` que **não é** o objeto que o
  laço de frame usa.
* O próximo passo honesto é **não** atacar a UI: é fazer o `present` sobreviver ao fim da conexão
  (`[GameClient+0x120]`) e ver o que o cliente faz depois — é exatamente o que o `NOQUIT120=1` mede
  (R169A, §6).

---

## 6. R169A / R170A — dois experimentos negativos, com a razão medida

### 6.1 `NOQUIT120=1` (zerar `[GameClient+0x120]` a cada dispatch)

`/tmp/R169A_client.log`: **nenhuma linha `[noquit120]`** e o desfecho é idêntico (present 1400 → `thread
end tid=105` → enxurrada). Ou seja: quando o byte é escrito, o gancho `fj_hook_tick` **não roda mais
entre a escrita e o teste** (a escrita e o `cmp [esi+0x120]` acontecem na mesma passagem do laço de
frame, sem nenhum import no meio). Conclusão: **não dá para neutralizar o flag por fora**; ele tem de ser
tratado na origem (quem entrega a transação FESL que o liga).

### 6.2 Quem liga o flag (com endereço e string)

`sub_008e1e69` (shard_0037.c) é um **handler de transação FESL**:
`ecx=[esi+0x114]` ← `0x8bb572("TID")`; se casa, formata `"IP"` (`0xe8bf1c`) / `"PORT"` (`0xe8bf14`) num
buffer de 0x20 B (`0x8bb6e3`), chama `0x8c009d([esi+0x124], …)` e **`[esi+0x120] = 1`**.
`"IP"`/`"PORT"` = a transação que manda o cliente **para o servidor de jogo** (a `EGAM {… PORT=18567}`
que o R101 mediu o cliente descartar com *"Unknown inbound txn (tid 9 not found)"*). É o **gatilho da
transição** — e é o mesmo byte que dispara o `GameClient::shutdown`. Hipótese a medir no próximo card: a
comparação `[esi+0x114] == TID` casa por **zero == zero** (TID não registrado), i.e. o handler roda fora
de hora.

### 6.3 `SKIPSHUTDOWN=1` — patch de imagem é INERTE; o guard no corpo liftado mostra o segundo muro

Patch de 1 byte na imagem (`je` → `jmp` em 0x4f31c2) foi aplicado e logado
(`/tmp/R170A_client.log` linha 2885: `0x74 -> 0xeb`) e **não teve efeito nenhum**: mesmo `present 1400`,
mesma `thread end tid=105`, mesma **contagem exata** de faults (664 264) no mesmo `rip`
(`sub_0069a970+0x3d9`). Razão medida: o corpo do `update` do cliente que a rodada executa **não lê a
imagem do guest** — ele é o C liftado (`sub_missing.c`, corpo de `0x4f3073`), e o desvio
`0x4f31bc/0x4f31c4` está compilado nele. **Lição (para todos os cards): patch de byte no PE só afeta
chamadas INDIRETAS (dispatch); ramo de código liftado tem de mudar no `.c` do shard / `sub_missing.c`.**

Feito o guard de verdade (`sub_missing.c`: `if (!getenv("SKIPSHUTDOWN")) sub_004f2565(c);`), `/tmp/bfh-r171`
rodado como `R171A`:

```
[gl] present 1400: 82 draws, 1537218 tris, PNG written (1280x720)   <- ainda o último present
(nao ha "thread end tid=105")
[fatal] SIGSEGV addr=0xffffffffffffec59  g_mem=0x7ffdff200000
[fatal] guest eip=0x004f31b9 esp=0x05feed00 ebp=0x05feed94 eax=00000001 ebx=00000000 ecx=147283b0 esi=147283b0 edi=00000001
   [0] return 0x00856d19 … [4] return 0x0040fe28 (laco de frame)
[fatal] host backtrace: … +0x14f18c91 = sub_004f3073 + 0x77eb
```

Ou seja: com o shutdown pulado, o **próprio update do cliente** morre no passo seguinte (`sub_004f3073`,
offset `+0x77eb`, acesso a um endereço guest **negativo** `0xffffffec59`) — o frame/registradores do
cliente já estão corrompidos quando a transição acontece. Conclusão honesta: **pular o shutdown não
salva o laço de frame**; a corrupção é anterior (a mesma família de §4 — frame/`ebp`/`esi` do cliente).

---

## 7. Próximos passos (para o card seguinte)

1. **Origem do `[+0x120]`**: instrumentar `sub_008e1e69` (handler FESL de `TID`) para imprimir
   `[esi+0x114]`, o TID recebido e o objeto (`0x116e390`?) na primeira vez que ele escreve o byte. Se a
   comparação casa por `0==0`, o conserto é no servidor/HLE de FESL (registrar o TID, ou não entregar a
   transação), não no render.
2. **Pular o shutdown de verdade**: guardar a chamada `0x4f2565` no corpo liftado de `0x4f3073`
   (`sub_missing.c`) com um knob, reconstruir, e medir (a) se o laço de frame volta a apresentar, (b) se
   o `LevelManager` do cliente acorda (`GTRACE`: `0x4ff568`/`0x4fb1d9`/`0x4fa43c`), (c) se aparece o
   primeiro draw de mesh (stride 0x18 + `SetVertexDeclaration 0x30006880`) com `DRAWSEQ`.
3. **Registrar como classe de bug**: 15 792 funções do lift terminam no epílogo SEH `0x8adfff` e 15 477
   não têm os `push ebx/esi/edi` correspondentes no corpo liftado; várias reusam o `ebp` do chamador
   (0x6999f6 e 0x69b118 são exemplos com endereço). Quando um desses é chamado como função "normal"
   (deleting destructor), os pops leem a pilha do chamador e destroem `esi/ebx/edi`. Vale um detector no
   lift (ou no `build_f3d.sh`) para listar as funções cujo epílogo é `0x8adfff` **sem** prólogo próprio.

---

## 8. Arquivos tocados e invariantes

```
main.c        knob FAULTSTOP (bfh_segv)
bfh_gl.c      knob DRAWSEQ (metal_draw_tv)
com.c         COMWHO passa a cobrir Draw*; DRAWDUMP limite 6 -> 60 draws
win32_ext.c   knobs NOQUIT120 (fj_hook_tick) e SKIPSHUTDOWN (patch de imagem, inerte)
sub_missing.c guard SKIPSHUTDOWN na chamada a sub_004f2565 (corpo liftado de 0x4f3073) -- ARQUIVO GERADO:
              um `touch missing_targets.txt` regenera e perde o guard (o knob volta a ser inerte)
R101_pair.sh  CRT=<binário> (default /tmp/bfh-crt)
R160_EVIDENCIA.md (novo), ESTADO.md (seção R160)
```
Invariantes do card respeitados: `MAPA=4 MAPB=4`, sem `NETMAXP`, `FORCEJOIN_QUIT=0`,
`pkill -9 -x exe` entre rodadas (dentro do `R101_pair.sh`), `nice -n 19`,
`python/bf2/__init__.py` md5 **`612c22961dcc64fd13ed129175d6c4f7`** intacto,
`/tmp/bfhobj4/shard_0047.o` = `.pristine2` **`ba691565c857860649ae9a42c2ee0126`** (nenhum shard foi
instrumentado).

| log | o que tem |
|---|---|
| `/tmp/R160A_client.log` | primeira tentativa (env quebrado no `R101_pair.sh`: os knobs não chegavam) |
| `/tmp/R160B_client.log` | gate com `GLLOG=1 FXTRACE=1400` (stream de device do frame 1400) |
| `/tmp/R161A_client.log` | gate com `DRAWSEQ=1400` + `DRAWDUMP=1400` (82 draws detalhados) |
| `/tmp/R162A_client.log` | gate com `COMWHO=1` (call sites) |
| `/tmp/R163A_client.log`, `/tmp/R166A_client.log` | `FAULTSTOP=400` (pilha do spin) |
| `/tmp/R164A_gdb_state.txt`, `/tmp/R167A_gdb_state.txt`, `/tmp/R168A_gdb_state.txt` | estado do guest/objeto/vetor lido com gdb preso no rip |
| `/tmp/R169A_client.log` | `NOQUIT120=1` (nenhuma linha `[noquit120]`: o gancho não roda entre a escrita e o teste) |
| `/tmp/R170A_client.log` | `SKIPSHUTDOWN=1` via patch de imagem (INERTE: o ramo é AOT no C liftado) |
| `/tmp/R171A_client.log` | `SKIPSHUTDOWN=1` via guard no corpo liftado: update do cliente morre em `sub_004f3073+0x77eb` |
