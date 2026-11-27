# t_2d4474e4 — quem calcula o `dt` de `MainMenuLogic::update 0x4c570c` (medido)

Binário desta série: **`/tmp/bfh-swffrm`** (incremental sobre `/tmp/bfhrt4`; fontes novas em
`pool_swfnat.c` — knobs `DTTRACE`, `DTFIX`, `SWFADV2`, `DTCLOCK`, `SWFGATE`, `VCLKTICK` — e em
`win32.c` — `VCLKDBG`, `VCLKREAL`, `vclock_state()`). `python/bf2/__init__.py` =
`612c22961dcc64fd13ed129175d6c4f7` **INTACTO** (conferido antes e depois). 1 writer
(`flock /tmp/bfh_run.lock`). Rodadas: DT1, DT3, DTFIX1/DTFIX2, GATE1, MAXD1, VCLK1, VCST1, REAL1
(logs anexos).

---

## 0. Resultado em uma linha

**O `dt` **não** é contador de frame nem constante: é relógio de parede (`QueryPerformanceCounter`)
lido pelo timer do próprio front end (`0x859161`), e o valor está errado porque o **relógio virtual
do harness está morto** nesta build (`base=0`, `real_base=0`, só o "creep" de 1 µs por leitura de
QPC) — medido: 0,042 s de tempo virtual em 27,6 s reais. E, ao contrário do que o card pai supôs,
**consertar o `dt` NÃO faz o `setInterval` do login voltar**: com o filme rodando a 72 s de tempo de
filme (relógio real), o poll continua parando em `adv=4`.**

---

## 1. O call site e a conta do `dt` (estático + medido)

### 1.1 O call site de `0x4c570c` (medido, não deduzido)

`0x4c570c` não aparece como dword em **nenhuma** imagem (varredura em `bfheroes.exe` + todas as DLLs:
1 único hit, que é ASCII em `.data`), então não há vtable estática para achar por busca. O caminho
barato é o endereço de retorno no instante da chamada (`DTTRACE=1`):

```
[dttrace] #1 ret=0x00406ef2 this=0x195a85b0 vt=0x00d5a164 dt=1.000000000 player=0x195a88f0 ...
[dttrace]   stack: 00406ef2 00000000 3ff00000 1003ed50 05feee0c 00410113 ...
```

* **quem chama**: `0x406ef2`, dentro de **`sub_00406eca`** (o FRAME do front end; mesmo símbolo que o
  card t_f0fe5666 instrumenta), via `[0x115cdc8]->vt[0x28]`;
* **`this`**: `0x195a85b0` (vtable `0x00d5a164`, construída em `.data` em runtime);
* `this+0xc` = `player` = `0x195a88f0`, `[player]` = `0x705eb6c4`, `vt[0x24]` = `0x70502ba3`
  (`player::advance`) — confere com os cards anteriores.

`0x406eca(this, int, float, double, bool)` recebe o `double` em `[ebp+0x10]`, trunca para `float`,
reempilha e chama o slot:

```
406ef2  (call [eax+0x28])          <- 0x4c570c
4c570c  push ebp / mov ebp,esp
4c570f  mov ecx,[ecx+0xc]          ; player
4c5712  fld qword [ebp+8]          ; dt (double)
4c5717  fstp dword [ebp+0xc]       ; para float
4c571a  fld dword [ebp+0xc]
4c5721  call [eax+0x24]            ; player::advance(float dt)
4c5725  ret 8
```

### 1.2 De onde vem o `double` (estático, exe)

No mesmo `sub_00406eca`/frame do front end, `[ebp-0x14]` é o `dt` que chega em `0x406eca`
(`fld qword [ebp-0x14]` em `0x410259`). Ele é escrito em dois pontos:

```
40f8ef  mov ecx,[0x11df2c0]        ; objeto timer do front end
40f8f7  call [eax+0x18]            ; now = Timer::now()   (double, segundos)
40f8fa  fstp qword [ebp+0x34]
40f8fd  fld  qword [ebp+0x34]
40f906  fsub qword [0x115cda8]     ; now - ultimo
40f90c  fstp qword [ebp-0x14]      ; <<<< dt = now - [0x115cda8]

40facd..40fae6  (spin do frame limiter: repete vt[0x18] ate alvo)
40fae8  fld qword [ebp+0x34]; fsub [0x115cda8]; fstp [ebp-0x14]
40fb25  fld qword [ebp+0x34]; fstp qword [0x115cda8]   ; [0x115cda8] = now
```

E o timer (`0x859161`, `vt[0x18]` do objeto em `[0x11df2c0]`) é **QPC puro**:

```
859161  push ebp / mov ebp,esp
859166  call 0x858f3b                    ; le QPC
85916b  sub eax,[0x11df2a8] / sbb edx,[0x11df2ac]   ; - base (int64)
85917d  fild qword [ebp-8]
859180  fild qword [0x11df298]            ; / frequencia
859186  fdivp st(1)                       ; segundos
859189  ret

858f3b  lea eax,[ebp-8]
858f43  push eax
858f44  call dword ptr [0x12b9224]        ; IAT = KERNEL32!QueryPerformanceCounter
```

Import conferido no PE: `0x12b9224 -> KERNEL32.dll!QueryPerformanceCounter` (e
`0x12b9220 -> QueryPerformanceFrequency`).

**Resposta ao item 1**: o `dt` vem de um **timer do front end baseado em QPC** (relógio de parede),
convertido a segundos por `(QPC - base) / frequência`. Não é contador de frame, não é constante.
O que está errado é o **valor de QPC que o harness entrega** (item 1.3).

### 1.3 O relógio virtual do harness está morto (medido, é a causa)

`win32.c`: o QPC do guest é `host_qpc() = host_us()`, e `host_us()` =

```
base + min(now - real_base, MAXD) + creep
```

`base` e `real_base` só são escritos por `vclock_tick()`, chamado **somente** em `com.c:5308`
(hander de Present do guest). Medido com o knob novo `vclock_state()` (`DTTRACE`):

```
[dttrace] vclock: base=0 real_base=0 creep=1010026      <- frame 1
[dttrace] vclock: base=0 real_base=0 creep=1033298      <- frame 6
```

**`vclock_tick()` nunca roda no front end** (se rodasse uma vez, `real_base` ≠ 0). Consequência
algébrica: `now - real_base` = `now - 0` ≫ MAXD, então o termo é **fixo no teto** (50 ms) e o único
componente que anda é o **`creep`**, que depois de saturar em 200 ms vale **+1 µs por leitura de
QPC**. Ou seja, o relógio do jogo anda "1 µs por consulta de clock".

Medições do mesmo processo (`real` = `CLOCK_MONOTONIC` do host, `host_qpc` = o que o guest vê):

| ponto | `host_qpc` (s) | `real` (s) | Δ real | Δ virtual |
|---|---|---|---|---|
| `#1` (DT3) | 1,060026 | 768 369,229 | — | — |
| `#500` (DT3) | 1,102376 | 768 396,870 | **27,64 s** | **0,042 s** (~1/657) |

E o `dt` entregue a `0x4c570c` (DT3, 4.000 frames em ~200 s):

```
#1  dt=1.000000000   (primeiro frame do app: literal `fld1` em 0x4100fb)
#2  dt=0.020911001
#3  dt=0.000662000
#4  dt=0.000679000
#5  dt=0.000521000
#500 dt=0.000011000
```

E a soma dos `dt` na rodada MAXD1 (`[dttrace] sum`, 3.000 frames): **1,1832 s** — o mesmo ~1 s por
milhares de frames que o card pai viu em `player+0x448`. (MAXD1 é a rodada de 3.000 frames; DT1/DT3
param em #600/#1200 com `accum` 1,043.)

→ **~1e-5..7e-4 s por frame de ~50-70 ms reais**: o `dt` é, na prática, "nº de leituras de QPC no
frame × 1 µs". `player+0x448` (soma dos `dt` em `player::advance`) reflete isso: 1,000 → 1,195 s em
4.000 frames (card pai), 1,000 → 1,043 s em 600 frames (DT3).

Controle negativo: `VCLOCK_MAXD=600000` (teto de 0,6 s) **não muda nada** (MAXD1: `dt` idêntico,
`host_qpc` ainda 1,65 s depois de 500 frames), porque o termo preso não é o teto — é `real_base=0`.

---

## 2. Por que `0x7057b45d` (vt[0x14] da classe `0x7060100c`) nunca é chamado

### 2.1 Quem chama slot 0x14 de um objeto de filme (estático)

`movie::advance 0x70598ae0` chama, **todo frame**, o slot `0x14` do objeto vivo
`[0x1014b770]` (= runtime `0x7064b770`):

```
10098e63  fld dword [ebp+8]              ; dt
10098e66  mov eax,[ecx]; push ecx; fstp [esp]
10098e6c  call dword ptr [eax+0x14]      ; <<< advance do objeto vivo
```

E, quando `movie_time - last_step > 0.5 s` (`100f01d0 = 0.5`), chama o "passo de frame"
`0x10098672`, que faz:

```
100986f6  ecx = [0x1014b770] + 8
100986f9  eax = [ecx]
100986fb  call dword ptr [eax+0x14]      ; slot 0x14 do SUBOBJETO em +8
```

**Medido (`SWFIV`)**, no run GATE1:

```
[swfiv] call #1 ... [0x7064b770]=0x19f804e0 vt=0x70605e2c
        | sub8=0x70605dec sub8.vt[0x14]=0x7058f33f  s10=0x00000000
```

Ou seja: o objeto vivo tem vt `0x70605e2c` e o subobjeto em `+8` tem vt `0x70605dec`; **os dois
slots 0x14 resolvem para `0x7058f33f`**, não para `0x7057b45d`. A classe `0x7060100c` (cuja vtable
está em `.rdata` do SwiffPlayer em `0x1010100c`/runtime `0x7060100c`, slot 0x14 = `0x1007b45d`) é a
classe do **movie_def** (o `.dfm` carregado: `+0x70=60 fps`, `+0x78=106 frames`, medido no card pai),
não a do objeto que o player avança.

### 2.2 O `0` de `0x7057b45d` não é efeito do relógio faminto

Experimento GATE1: `DTFIX=0.04` (o `dt` do filme forçado a 0,04 s/frame). O tempo de filme passa a
andar de verdade — e o gate de 0,5 s **abre** (`[0x7064b6bc]` acompanha `movie_time`):

```
[swfiv] #600  movie_time=23.960169  last_step[0x7064b6bc]=23.920168  delta=0.040001
[swfiv] #1200 movie_time=47.960716  last_step=47.840714              delta=0.120003
```

Mesmo assim: `spriteadv (0x7057b45d) = 0` chamadas. Com o relógio REAL (`REAL1`, tempo de filme
71,8 s em 600 frames): `0x7057b45d = 0` de novo.

**Conclusão do item 2**: `0x7057b45d` é o `advance` do **nível de definição** do filme, e ninguém o
invoca neste caminho — não por flag de "loaded" nem por display list vazia, e sim porque **os dois
call sites de slot 0x14 que existem no player apontam para objetos cuja vtable resolve para
`0x7058f33f`**. Falta um caminho que avance o `movie_def` (o objeto `0x195fd290` do card pai); ele
não é chamado nem com tempo de filme abundante.

> **Armadilha de instrumentação (custou uma rodada e mexia na conclusão):** `module_watch` só vê
> chamadas pelo `fntab`. `0x10098672` (o passo de frame) é chamado **direto** no lift
> (`PUSH32(ret); sub_10098672(c)`), então o watch nele conta **0** mesmo com o gate disparando —
> provado pelo `[0x7064b6bc]` andando junto com `movie_time`. O mesmo vale para `0x7057b45d`
> (confirmado pelo card pai: nenhum `call` direto em shard). Para funções chamadas direto o
> instrumento tem de ser rename de símbolo no shard (`objcopy`) ou wrapper no `.c` gerado.

---

## 3. Consequência: corrigido o `dt`, o `setInterval` volta? **NÃO** (medido)

Três configurações, mesma leitura de `setInterval`/poll (`SWFNAT4`: 4 nativos do login):

| rodada | o que muda | tempo de filme | `upd`/`state`/`err` | hits em `adv` |
|---|---|---|---|---|
| DT1/DT3/MAXD1 | nada (baseline, `dt`~1e-4) | 0,19 s em 4.000 frames | 2-3 / 2-3 / 2-3 | **2, 20, 901** |
| GATE1 | `DTFIX=0.04` (dt do filme 0,04 s) | **47,96 s** em 1.200 frames | 3 / 3 / 3 | **2, 3, 4** |
| REAL1 | `VCLKREAL=1` (QPC = relógio real) | **71,78 s** em 600 frames | 3 / 3 / 3 | **2, 3, 4** |

Com o filme rodando 200-400× mais rápido, o poll do login **não acelera — para antes** (3 chamadas
em `adv=2,3,4`). `clearInterval` continua 0 e a entrada do `setInterval` continua registrada.

Ou seja: **o `setInterval` do `UpdateManager` não é alimentado pelo `dt` do filme** (nem pelo tempo
acumulado `player+0x448`). O que morre é o serviço do timer do ActionScript — exatamente o mesmo
sintoma já medido no card anterior para o resto do script (o `trace()` do filme também para depois
de `flowstate: 3`). O relógio faminto é **real e independente** (item 1), mas **não é a causa do
login travar**.

Controle de sanidade do próprio knob: `DTFIX` aplicado de verdade muda `player+0x448` de 0,04 por
frame (GATE1: 0→23,96 em 600 frames; 0→71,78 com o relógio real), então a negativa acima não é
artefato de knob desligado.

---

## 4. Instrumentos novos (todos OFF por padrão)

| knob | arquivo | o que mede |
|---|---|---|
| `DTTRACE=1` | `pool_swfnat.c` | endereço de retorno de `0x4c570c`, `this`, vtable, `dt` (min/avg/max/soma), `[0x115cda8]`, `host_qpc`, relógio real e o estado `base/real_base/creep` do relógio virtual |
| `DTFIX=<s>` | idem | substitui o `double` de `dt` em `0x4c570c` (experimento causal) |
| `SWFADV2=1` | idem | conta `0x7058f988` (advance do objeto vivo) com `this`/ret e diff de `0x00..0x1fc` |
| `SWFIV` (ext.) | idem | agora imprime `movie_time`, `last_step[0x7064b6bc]`, alvo resolvido de `vt[0x14]` do objeto e do subobjeto `+8` |
| `SWFGATE=1` | idem | watch em `0x70598672` (passo de frame) — **só serve se a chamada passar pelo fntab** (aqui é direta) |
| `VCLKTICK=1` | idem | chama `vclock_tick()` por frame do front end (tentativa de conserto; **trava** o frame limiter, que gira antes do ponto de tick) |
| `VCLKDBG=1` | `win32.c` | imprime `step/base/real_base` a cada 200 `vclock_tick` |
| `VCLKREAL=1` | `win32.c` | `host_us()` devolve tempo **real** monotônico (controle positivo: o relógio deixando de estar morto) |
| `vclock_state()` | `win32.c` | leitura de `base/real_base/creep` para os probes |

### Armadilhas medidas nesta série

1. **`sn_on()` trata qualquer valor que comece com `'0'` como "off"** — `DTFIX=0.04` era parseado
   como desligado e a rodada saía muda (consumiu 2 rodadas; o parse agora é `strtod` no init).
2. `VCLKTICK` (tick no frame do front end) **trava**: o frame limiter (`0x40facd`) gira no QPC
   **antes** do ponto onde o tick aconteceria; só o "safety valve" do `host_us` libera, com `dt`
   de 0,05-0,23 s e ~6 frames na rodada inteira.
3. Os knobs novos não entravam sem `SWFTICK` (`lp_swfnat_init` retornava antes de olhar os knobs
   novos); corrigido, mas **sempre passe `SWFTICK=1`** nas rodadas desta família.
4. `module_watch` **não vê chamada direta** (item 2.2).

---

## 5. O que fica aberto (próximo instrumento, barato)

1. **Quem mata o serviço do timer do AS depois de `adv=4`**: instrumentar (a) o
   `vclock_tick()`/`host_us()` **não** é o caminho (já provado: com relógio real o poll também
   para); (b) o serviço do timer — a lista de `setInterval` fica em `[obj+0x2810]` do objeto do
   filme (`obj=0x1ba88dd8` no `setInterval #1`); vigiar a função que itera essa lista com um
   **rename de símbolo no shard** (`objcopy`), não com `module_watch`, e ver se ela é chamada
   depois de `adv=4`; (c) verificar se o AVM1 do filme entrou em erro (o `trace()` do script para
   no mesmo ponto — sintoma comum de exceção/`stop` de execução).
2. **Conserto do relógio no harness** (fora do escopo deste card, mas é o achado maior):
   `vclock_tick()` só é chamado no handler de Present de `com.c`, que **não** é o caminho de
   apresentação desta build (`base=0`/`real_base=0` depois de 4.000 frames). Enquanto isso não for
   ligado (ou `host_us()` não passar a acompanhar o tempo real), **todo** o tempo do guest é
   "1 µs por leitura de QPC": animações, frame limiter, música e timers.

---

## 6. Gates

| rodada | knobs | frames | `dt` | tempo de filme | poll | faults | present |
|---|---|---|---|---|---|---|---|
| DT1 | `DTTRACE SWFINT SWFNAT4 SWFSPR` | 600 | 0,0006 | 1,043 | 2 | 245 | 11 |
| DT3 | `DTTRACE SWFINT SWFNAT4 SWFADV2` | 1.200+ | 0,0006→0,000011 | 1,043 | 2 | 281 | 14 |
| DTFIX2 | `DTFIX=0.04` (não aplicado — pitfall 1) | 2.700 | 0,0006 | 1,19 → 6,15 | 3 | 761 | 49 |
| GATE1 | `DTFIX=0.04` (aplicado) | 1.200 | 0,04 | **23,96 / 47,96** | 3 | 487 | 25 |
| MAXD1 | `VCLOCK_MAXD=600000` | 3.000 | 0,0006 | 1,18 | 3 | 858 | 56 |
| VCLK1 | `VCLKTICK=1` | ~6 (!) | 0,05-0,23 | 1,52 | 3 | 151 | 2 |
| VCST1 | `DTTRACE` (estado do relógio) | <600 | 0,0006 | — | 2 | 208 | 7 |
| REAL1 | `VCLKREAL=1` | 600 | 0,07-0,31 | **71,78** | 3 | 338 | 13 |

Baseline de host faults do card: ~1.508; >5.000 invalida. Todas as rodadas ficaram abaixo do
baseline. `rc=124` (timeout do gate) em todas; sem SIGSEGV. `python/bf2/__init__.py` =
`612c22961dcc64fd13ed129175d6c4f7` intacto.

---

## 7. Artefatos

* `DT3_client.log`, `GATE1_client.log`, `REAL1_client.log`, `MAXD1_client.log`, `VCST1_client.log`,
  `VCLK1_client.log`, `DTFIX2_client.log` — logs das rodadas citadas.
* `pool_swfnat.c` — knobs desta série (cópia do arquivo do build).
