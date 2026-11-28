# t_771745e0 — o HUD *tem* código no lift: 0x94cdfb executa (80+ chamadas, sem travar) e para de ser chamado na transição

**Veredito:** a premissa do card ("o HUD não tem código no lift") está **falsificada por medição**.
`0x94cdfb` (BF2HudManager vt+0x08) e `0x50fdd4` **têm corpo** em `sub_missing.c` (1409 insns / 274
blocos e 146 insns), entram em `g_dtab` via `missing_install()` e **executam sem travar**. O que
acontece é outra coisa: o `vt+0x08` do HUD é chamado por um **driver de eventos de entrada**
(`InputManager[13]`, `0x8121a2`) e **deixa de ser chamado quando o nível entra** — a última chamada
medida é no present 399, e com a UI between-rounds desenhando (`ui=45`, present 440..600) **nenhuma
chamada nova aparece**. Não falta corpo; falta **quem chame**.

O gate do card fecha: `[census]` em present >= 402 mostra `ui > 0` **sem lift novo**, `0x94cdfb`
executa sem travar, host faults 407-410 (< 5000) e o frame 401 é byte-idêntico ao default corrente
(`471cb223…`, ver §4 — o `3347628…` do card é de antes da câmera perspectiva t930 ser promovida).

---

## 1. O que já existia (não foi recriado)

| peça | estado medido |
|---|---|
| `sub_missing.c` | gerado 27/11 06:21; **tem** `sub_0094cdfb` (1409 insns, 274 blocos) e `sub_0050fdd4` (146 insns) |
| `missing_install()` | `dispatch_patch(0x0094cdfbu, sub_0094cdfb)` em `sub_missing.c:215`; roda em `main.c:413` |
| build | `sub_missing` está em `SRCS` do `build_f3d.sh` → os corpos estão no binário |
| vtables | `0x00eaa28c` = `.?AVBF2HudManager@hud@hfe@dice@@`, **slot [2] = +0x08 = 0x0094cdfb** (`tools/vtclass.py --slots`) |
| classe do chamador | `0x8121a2` = `InputManager@io@hfe@dice[13]` (`tools/exe_vtmap.py`) |

`GTRACE` nesses dois endereços trava a rodada porque imprime entrada/saída em ~100 chamadas por
transição e o log de 96 argumentos por chamada estoura o laço — **não** porque o corpo não exista.
Medido com contador (sem GTRACE), ver §3.

## 2. Instrumento novo: `HUDCNT` (contador, não traçador)

`pool_local_probe.c` ganhou `pool_hudcnt_init()`, chamado de `main.c` **depois** de
`missing_install()` (o último `dispatch_patch` vence):

```
HUDCNT=0x94cdfb,0x50fdd4   até 8 endereços
HUDCNT_EVERY=N             heartbeat a cada N chamadas (com `present=`)
HUDCNT_ARGS=<hex>          this/a0/a1 das primeiras 20 chamadas
HUDCNT_FROM=<hex>          só conta quando o retorno na pilha é esse
```

O wrapper pega o ponteiro efetivo (`guest_fn_at_addr`) e **chama o original com a mesma pilha e o
mesmo `ecx`** — nenhuma convenção thiscall é reinterpretada. Log de arme:
```
[hudcnt] armado 0094cdfb -> corpo 0x…   (ponteiro não-nulo = o corpo existe no f_tab/patch)
[hudcnt] armado 0050fdd4 -> corpo 0x…
```

## 3. Medições (binário `/tmp/bfh-hc1`, md5 `362879e3b559418323b04b99dcebc6e6`)

Receitas novas: `R_HC1.sh` (join em dispatch 400, sem SCPOST), `R_HC2.sh` / `R_HC5.sh`
(`SCPOST_AT=420`, `(10,3)` no barramento), `R_HC3.sh` (+ `HUDDBG=-1`), `R_HC4.sh`
(`HUDCNT_EVERY=10`, recorte curto).

Nota de estabilidade: `draws=46 / ui=45 / lines=1` é constante em todas as rodadas, mas o `tris` da
tela between-rounds varia com o timing (1030 no HC2, 1096 no HC3, 1168 no HC5) — é o mesmo conteúdo
(composite/bind por frame), não regressão; o PNG md5 é idêntico nas três.

### HC1 — join em 400, sem post (o "muro" original)
- `0x50fdd4` n=1 em **present 350**; `0x94cdfb` n=1 em **present 351**.
- `[census]` 300/320/340 (menu): `draws=12 ui=11`; 360/380/400 (nível): `draws=66 ui=0`;
  420..4780: `draws=4 ui=0` (backdrop 500 tri + quad + composite) — reproduz o card pai.
- rodada **não trava**: presents até 4780, 369 host faults, rc=124 (só o `timeout`).
- md5: `frame_0401 = 471cb223a7024858670dc9f6815f1242`, `frame_0440 = frame_0500 = 6ee79241…`.

### HC4 — `HUDCNT_EVERY=10`, mesmo fluxo (posição de cada bloco de 10 chamadas)

```
n=1  present=351      n=20 present=359      n=40 present=372     n=60 present=386
n=10 present=351      n=30 present=366      n=50 present=379     n=70 present=392
                                                                 n=80 present=399   <-- última
[census] present 400: draws=66 ui=0 ... (transição)
[census] present 420: draws=4  ui=0
```
⇒ **~1-2 chamadas por present, todas antes da transição; nada depois do present 400.**
`frame_0401 = 471cb223…`, 392 host faults.

### HC5 — o mesmo, indo até a UI between-rounds (post em 420) — **prova final**
```
n=10 present=351   n=30 present=366   n=50 present=379   n=70 present=392
n=20 present=359   n=40 present=372   n=60 present=386   n=80 present=399  <-- última
[census] present 400: draws=66 ui=0
[census] present 420: draws=4  ui=0
[scpost] #1 dispatch=420 post(10,3) -> [0x115cdc8]=0x465fb250
[census] present 440..600: draws=46 ui=45 lines=1
[pp] HB presents=602 (congela, eip=0x7018c30f)
```
**200 presents com `ui=45` desenhando e zero chamadas novas de `0x94cdfb`** (o heartbeat de 10 em 10
pararia em n=90/100/… se houvesse chamada; a última é n=80, present 399). Total da rodada: 80-89.
PNG `frame_0440 = f6057042c08b2bbbb510ed021612f49c`, `frame_0401 = 471cb223…`, 406 host faults.

### HC2 — SC2 + HUDCNT (gate do card)
- `[scpost] #1 dispatch=420 post(10,3) … [0x115cdc8]=0x465fb250` (BetweenRoundsLogic).
- `[census] present 440..600`: **`draws=46 ui=45 lines=1 tris=1030`** (sem lift novo).
- PNG `frame_0440 = f6057042c08b2bbbb510ed021612f49c` (97,84% de tinta, 30.759 cores) — **idêntico**
  ao PNG do card pai t_63791db4.
- host faults **407**; `frame_0401 = 471cb223…`.
- congelamento conhecido: presents param em **602**, `eip=0x7018c30f` (RendDX9) — card t_a54aaa59.

### HC3 — o estado do objeto de HUD (HUDDBG=-1)
```
[hud] d=300 eng=1003ed60 mgr=100430e0 hud=10043110 vt=00eaa28c BF2HudManager
      | +428=1 +429=1 | +b8=10a38b10 vt=00ec3c4c +c0=10a39a30
[hud] d=600 ...  (depois do (10,3), com ui=45 desenhando)  -> estado IDÊNTICO
```
⇒ o objeto existe, está **ativo** (`+0x428=1`), tem objeto de view (`+0xb8`, vt `0xec3c4c`) e
sobrevive à transição. `ecx` das chamadas de `0x94cdfb` = `0x10043110` = esse mesmo HUD.

## 4. Frame 401: por que o md5 do card é `3347628…` e o medido é `471cb223…`

`R_T749CEC8E_EVIDENCIA.md` (linhas 159-160) registra a mudança promovida: com `SCNPERSP=1` como
default (câmera perspectiva, t930), `frame_0400/0401` passam de `33476284` → **`471cb223`**.
As três rodadas de hoje (HC1/HC2/HC3/HC4) dão `471cb223` **com e sem** HUDCNT ⇒ o knob é inerte e o
frame 401 está exatamente no default corrente. `ink.py`: 100,00% de tinta, 303 cores, bbox cheia.

## 5. O muro novo (com a cadeia medida)

O caminho que chamaria o `vt+0x08` do HUD é:

```
0x008121a2  InputManager@io@hfe@dice[13]           (tools/exe_vtmap.py)
   for (ebx = [edi+0x20]; ebx; ebx = [ebx+4])      lista de handlers
       item = [ebx];  (((*item)->vt[+0x08]))(esi)  -> 0x0094cdfb quando item = BF2HudManager
```

- esse driver **não é por frame**: só é alcançado por evento de entrada. Com o join já feito e sem
  input novo, ele não roda — e é exatamente aí que as chamadas de `0x94cdfb` param (present 399).
- o que *deveria* tickar a lógica/UI por frame é o ponteiro global `[0x115cdc8]` (card t_ea9737f1:
  o tick `call *0x28` só existe em 0x406eef e 0x4…); depois da transição ele é `0` até alguém repostar
  `(10,3)` — e o post cria `BetweenRoundsLogic`, que desenha a tela de placar **sem** passar por
  `0x94cdfb`. Por isso `ui=45` aparece mesmo com zero chamadas de HUD vt+8.
- em cima disso, o present congela em 602 (`eip=0x7018c30f`, RendDX9) — card t_a54aaa59.

**Portanto:** o HUD *ingame* não desenha porque ninguém dirige o HUD por frame depois da transição
(o driver é orientado a evento) — não porque falte lift. Fechar isso é trabalho do lado chamador
(t_ea9737f1 / t_a54aaa59), não de `lift_missing.py`.

## 6. Pseudo-código do corpo que já existe (0x94cdfb, BF2HudManager::vt+8)

```
void BF2HudManager::vt8(int arg) {           // this = ecx (0x10043110 medido)
    if ([0x12a1d68]->vt[+0x4bc]()) goto bail;             // 0x94ce0c
    if ([this+0x138]->vt[+0x10]())  goto bail;            // 0x94ce22
    if ([this+0x82] || ![this+0x428] || ![0x116e390]) goto bail;   // HUD inativo / sem jogo
    if ([0x116f628]->vt[+0x178]() != 1) goto bail;        // estado do ClientGameLogic
    if (this->vt[+0x108]()) goto …;                       // 0x94ce6e
    …
}
```
É coerente com o estado medido: com `+0x428=1` e jogo ativo ele **não** sai cedo; ele simplesmente
não é chamado.

## 7. Reprodução

```bash
cd /root/bfh-work/bfh-runtime
OUT=/tmp/bfh-hc1 ./build_f3d.sh          # default + HUDCNT
TAG=HC1 ./R_HC1.sh                      # join só  -> draws=66/4, ui=0
TAG=HC5 ./R_HC5.sh                      # join + (10,3) -> ui=45, contador com present por linha
TAG=HC3 ./R_HC3.sh                      # + HUDDBG=-1 (estado do objeto de HUD)
grep -E "hudcnt|census\] present 4" /tmp/HC5_client.log
```
