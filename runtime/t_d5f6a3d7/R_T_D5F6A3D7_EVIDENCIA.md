# t_d5f6a3d7 — "nunca empurrou" x "empurrou e truncou" (lista do viewport, view finita)

Continuação de `t_533e3a12`. Pergunta do card: com a view finita
(`PLMTX=20`, `CAMREAL=1 CAMRV=0x105ad690`) a lista de draw entries do viewport
(`cont = [[scene+0x34c]] + 0x38`) tem `n=0` no tick — ou o passe de coleta
**nunca empurrou**, ou empurrou e **truncou** (`last = first`) durante o build.

## Resposta: **(b) empurrou e truncou** — medido, não inferido

O build empurra **as mesmas 256 entradas** com a view finita e com a NaN; o que
difere é um **truncamento de um único frame** logo depois (present 769 → 770),
que reescreve só o campo `last` (`+0x40`) do vetor. Os 256 objetos de entrada
continuam vivos no heap depois disso (vtable intacta): não foram destruídos,
só deixaram de ser referenciados pela lista.

## 1. Instrumento novo (sem mprot, que travava a carga)

`pool_camwrite_probe.c` (card t_d5f6a3d7):

* **`entry_scan`** — lê o **CONTEÚDO** do buffer `first..cap` do vetor e conta:
  slots zerados, ponteiros commitados, "entry-like" (`E[0]=R` commitado e
  `R[0]`=vtable commitada) e a corrida de passo `0x114` (o stride medido das
  draw entries). Num `std::vector` que fez `clear()`/`erase(begin,end)` o MSVC
  só move `_Mylast` — **os valores antigos ficam no buffer**. Então:
  * buffer com ponteiros vivos + `n=0` ⇒ **houve push e depois truncamento**;
  * buffer zerado/lixo + `n=0` ⇒ nunca empurrou.
* **`vpl_present_probe`** — chamado do frame do `com.c` (1x por *Present*,
  junto do `com_census_frame`). Segue o objeto de viewport registrado pelo
  **ctor** (`sub_70192b63`, hook por rename que já existia) e imprime
  `n/first/last/cap` **quando mudam** ⇒ dá a hora do truncamento.
  Knobs: `VPL=1 VPL_FROM=<p> VPL_EVERY=<n> VPLAT=<lista> VPBUF=1 VPM=1`.
* **`TKB=1`** — a mesma varredura no dump do tick (`TK`, `sub_70125f2e`).
* **`mprot_stop()`** em `mem.c` + `VPM=1` — arma `mprot` em `cont+8` **só** no
  primeiro present em que a lista está cheia e desarma no present seguinte
  (a janela real do truncamento). Isso resolve a armadilha do card pai: o
  storm de 554k faults era a thread de re-arme protegendo a página quente
  durante toda a rodada.

Receitas: `R_D1.sh` (view finita: VPL+VPBUF+TKB), `R_D2.sh` (view NaN,
controle), `R_D3.sh` (view finita + `VPM=1` com `MPROT_HARD=1` para nomear o
escritor). Binário: `/tmp/bfh-vpl1` (`RT=/tmp/bfhrt_d5f6`,
`RDXOBJ=/tmp/rdxobj_t533`, `DPOBJ=/tmp/dpobj_dpjt`).

## 2. Medida — a lista é populada com a view FINITA e zerada 1 frame depois

`D1` (view finita, `PLMTX=20`, `CAMREAL=1 CAMRV=0x105ad690`), viewport criado em
present 687 (`obj=2d66fcb0`, `cont=2d66fce8`):

```
[vpl] present=700  first=00000000 last=00000000 cap=00000000 n=0
[vpl] present=740  first=00000000 last=00000000 cap=00000000 n=0
[vpl] present=760  first=00000000 last=00000000 cap=00000000 n=0
[vpl] present=769  first=5943e620 last=5943ea20 cap=5943eb10 n=256   <== POPULOU
[vpl] present=770  first=5943e620 last=5943e620 cap=5943eb10 n=0     <== ZEROU AQUI
[vpl] present=780/800/820/860/900 ... idem (n=0, first/last/cap iguais)
```

Varredura do **conteúdo** do buffer no próprio present 770 (e repetida em 780,
800, ... e no tick):

```
[vpl] BUFFER 5943e620..5943eb10: slots=316 zerados=60 nao-zero=256
      ptr_commitado=256 entry_like(E[0]=R,vtable)=256 passos_0x114=255
[vpl]   s[0]=2da93038 E0=2d6928a0 Rvt=7038e66c
[vpl]   s[1]=2da9314c E0=2d6928a0 Rvt=7038e66c
[vpl]   s[2]=2da93260 E0=2d6928a0 Rvt=7038e66c
[vpl]   s[3]=2da93374 E0=2d6928a0 Rvt=7038e66c
```

Leitura: **256 ponteiros para entradas de 0x114 bytes, em corrida contígua,
todas com `E[0] = R = 2d6928a0` e `R[0] = vtable 7038e66c`** — exatamente a
mesma estrutura que o card pai mediu no estado NaN. Ou seja, o passe de coleta
rodou e empurrou 256 entradas **com a view finita**; o `last` foi rebobinado
para `first` entre dois *Presents*.

Censo no mesmo present 780: `draws=9 rt=6 tris=5635` (antes do build, 700..760:
`draws=52` com `ui=51` — só UI). O `cap - first = 0x4F0 = 1264 B = 316
ponteiros` fecha com a sequência de crescimento do `std::vector` do MSVC depois
de 212 pushes — agora com prova direta, não por aritmética.

## 3. Controle com a view NaN (`D2`) — mesma população, **sem** truncamento

Mesmo instrumento, `PLMTX=99` (view NaN), viewport criado em present 666:

```
[vpl] present=700  first=00000000 last=00000000 cap=00000000 n=0
[vpl] present=740  first=00000000 last=00000000 cap=00000000 n=0
[vpl] present=742  first=5941e9b0 last=5941edb0 cap=5941eea0 n=256   <== POPULOU
[vpl] present=760/780/800/900 ... n=256 (NAO zerou)
[vpl] BUFFER: slots=316 nao-zero=256 entry_like=256 passos_0x114=255
[vpl]   s[0]=2da22e58 E0=2d6226c0 Rvt=7038e66c Ef8=2 bb=[-nan -nan -nan -nan]
```

Censo: `draws=68 rt=66 tris=66041` (780/800/900) contra `draws=9 rt=6
tris=5635` da view finita.

**As duas rodadas fazem a MESMA coisa no build** (256 entradas, um único `R`,
passo 0x114, `Ef8=2`); a finita tem ainda um evento a mais: o truncamento em um
frame. Portanto o gate do mundo **não é a coleta** — é o descarte.

## 4. O que isso muda na tese do card pai

* O passe de coleta **não** depende da view: ele empurra as 256 entradas nos
  dois estados. A diferença não está em "coletar", está em **descartar**.
* O descarte é **um único evento no build** (entre present 769 e 770), não um
  passe por frame: `first/last` ficam idênticos de 770 a 900 e o `mprot` do
  card pai em `cont+8` (presents 800/860) não via escrita nenhuma — compatível.
* As entradas e o renderable `R` **continuam vivos** depois do truncamento
  (vtable `7038e66c` intacta, buffer intacto): `clear()` de
  `std::vector<E*>` não destrói os `E`. O consumidor que perdeu o mundo é a
  lista vazia, não uma liberação de memória.
* O `sub_70125f2e` (tick) percorre `cont`, deduplica `R` consecutivo, testa
  bounds por entrada (`sub_701be3b2`) e empurra o `R` sobrevivente na lista
  visível `scene+0x3d8` (`sub_701290b3`). Com `n=0` a lista visível fica vazia
  — e aí não há submit do renderable do mundo (66 draws).

## 5. Tentativa de nomear o escritor (`D3`, VPM+MPROT_HARD) — negativo medido

`D3` (view finita) reproduziu tudo (ctor em 713, populou em 791 com n=256,
zerou em 792) e o `VPM` armou o `mprot` **exatamente na janela**:

```
[vpl] VPM arm cont+8 = 2d702d90 (present 791, n=256)
mprot: guest 0x2d702d90 page read-only (to catch the writer)
[vpl] VPM stop (present 792): janela fechada
[vpl] present=792 ... first=594bff70 last=594bff70 ... n=0   <== ZEROU AQUI
```

**Zero faults** na página nessa janela (`grep -c "WRITE TO TARGET"` = 0, e
nenhum fault de qualquer tipo). Ou seja: com a página protegida em `cont+8`
**antes** do truncamento, o `mprot` não viu a escrita que zerou `last`. Isso é
um fato medido e limita o instrumento: a escrita não chega ao handler (a página
é desprotegida por um `mprotect`/`mmap MAP_FIXED` do próprio runtime entre o
arm e a escrita — `mem_commit`/`mem_release` trabalham em granulos de 16 KB e
re-mapeiam a região). **Não** repetir mprot nessa página; o caminho para nomear
o escritor é um **watchpoint de hardware** (gdb `watch *(unsigned int*)(g_mem +
cont+8)`) armado no `mprot_arm` do VPM (que roda exatamente quando n>0), que
para na primeira escrita e dá o `bt` host = a função liftada.

## 7. As entradas são IDÊNTICAS nos dois estados (`D1B`, view finita, com a bbox)

`D1B` = `R_D1.sh` com o dump estendido (`Ef8` e a bbox `[R+0x74..0x80]`).
Populou em present 729, **não** zerou no frame seguinte (740/760 ainda n=256),
zerou em 762 — o truncamento é um evento posterior ao build, não o frame
seguinte obrigatório:

```
[vpl] present=729  first=5919f0f0 last=5919f4f0 cap=5919f5e0 n=256
[vpl] present=740  ... n=256
[vpl] present=760  ... n=256
[vpl] present=762  last=5919f0f0  n=0   <== ZEROU AQUI (truncou)
[vpl]   s[0]=2d806a18 E0=2d406280 Rvt=7038e66c Ef8=2 bb=[-nan -nan -nan -nan]
[vpl]   s[1]=2d806b2c E0=2d406280 Rvt=7038e66c Ef8=2 bb=[-nan -nan -nan -nan]
...
```

Comparando com o controle NaN (`D2`: `E0=2d6226c0`, `Ef8=2`, `bb=[-nan -nan
-nan -nan]`): **a entrada é a mesma estrutura nos dois estados** — inclusive a
bbox **NaN**. O que muda é só o discriminante usado por quem descarta: com a
view NaN as comparações de frustum dão todas falsas (NaN) e as 256 passam; com
a view finita a mesma bbox NaN não sobrevive ao teste. Ou seja, o candidato
natural do descarte é o **teste de frustum/bounds do build** rodando com uma
bbox NaN.

## 8. Próximo passo (card seguinte — Q: quem zera, e por que a bbox é NaN)

1. **Nomear o escritor de `cont+8`.** `mprot` nessa página está descartado
   (seção 5, zero faults na janela mesmo protegida). Usar **watchpoint de
   hardware** no gdb, armado no momento exato em que o `VPM` chama
   `mprot_arm` (é o instante em que n>0):

   ```
   break mprot_arm
   commands
     silent
     watch *(unsigned int*)((char*)g_mem + (unsigned long)$rdi)
     commands $bpnum
       silent
       printf "WRITE last -> %#x  guest eip=%#x\n", \
              *(unsigned int*)($rdi-8+0), ((CPU*)g_cur_cpu)->eip
       bt 8
       continue
     end
     disable 1
     continue
   end
   run
   ```

   Custo: rodar o cliente sob gdb (binário não stripped ⇒ `bt` mostra
   `sub_701xxxxx`). O par (cliente+servidor) continua igual; só o `BIN` vira um
   wrapper `gdb -batch -x watch.gdb --args /tmp/bfh-vpl1 "$@"`.
2. **A bbox NaN**: as 256 entradas têm `R+0x74..0x80 = NaN` nas duas views.
   Antes de culpar o cull, medir **quem grava `R+0x74..0x80`** no renderable
   único (`E[0]`) — se a bbox do renderable do mundo nasce NaN no build, é isso
   que faz o teste de visibilidade rejeitar o mundo com câmera válida.
3. Janelas medidas para mirar (todas reprodutíveis, `VPL=1`):
   `D1` 769→770, `D3` 791→792, `D1B` 760→762.

## 9. Instrumentos entregues por este card

* `pool_camwrite_probe.c`: `entry_scan` (varredura do CONTEÚDO do buffer
  `first..cap`), `vpl_present_probe` (timeline por Present, chamada do
  `com.c`), knobs `VPL/VPL_FROM/VPL_EVERY/VPLAT/VPBUF/VPBUF_N/VPM/TKB/TKB_N`,
  registro do objeto no ctor `sub_70192b63` (sempre, não só com `VP=1`).
* `mem.c`: `mprot_stop()` (para o re-arme do mprot — sem isso a thread de
  re-arme protege a página quente 20k vezes/s e arrasta a rodada).
* `com.c`: chamada de `vpl_present_probe(g_present_no)` no frame do Present.
* Receitas: `R_D1.sh` (finita), `R_D1B.sh` (finita + bbox), `R_D2.sh` (NaN),
  `R_D3.sh` (finita + VPM). Binário `/tmp/bfh-vpl1`
  (`RT=/tmp/bfhrt_d5f6 RDXOBJ=/tmp/rdxobj_t533 DPOBJ=/tmp/dpobj_dpjt`).

## 10. Resposta ao card, em uma linha

**"Empurrou e truncou."** O build empurra as MESMAS 256 draw entries
(entrada de 0x114 B, `E[0]=` um único renderable com vtable `7038e66c`,
`E[+0xf8]=2`, bbox NaN) com a view finita e com a NaN; com a view finita um
evento posterior ao build (present 762/770/792, conforme a rodada) reescreve
**só** `last` para `first`, sem destruir as entradas nem liberar o buffer — e
daí o tick vê `n=0`, a lista visível `scene+0x3d8` fica vazia e o renderable do
mundo não é submetido (9 draws / 5635 tris em vez de 68 / 66041).
