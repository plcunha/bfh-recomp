# t_4778d0e3 — a rajada de host faults na janela 740..790: atribuição do `eip=0x7005708c`
# e o pager de demanda (o que foi medido, o que ficou aberto)

Binário desta rodada: `/tmp/bfh-f1` e `/tmp/bfh-f2` = base `/tmp/bfh-e9`
(`RT=/tmp/bfhrt_d5f6 OBJ=/tmp/bfhobj4 RDXOBJ=/tmp/rdxobj_g2 DPOBJ=/tmp/dpobj_dpjt`
+ o probe `FAULTMAP`/`FAULTBATCH` abaixo). Build: `./build_f3d.sh`.
Script de rodada: `run_F.sh <fase>` (nunca passa o caminho do binário na linha de
comando do worker: o `R_T7A97AC19_pair.sh` faz `pkill -9 -f "$BIN"` e mata o próprio
worker — foi o que aconteceu na primeira tentativa).

---

## 1. RESPOSTA: quem é `guest eip=0x7005708c`

`0x7005708c` **não é endereço de entrada de função** — é endereço de RETORNO. No lift
aparece como `PUSH32(0x7005708cu); sub_70002644(c);` (`gen/rdx/shard_0012.c:6355`),
ou seja `call sub_70002644` em `0x70057087` e a instrução seguinte em `0x7005708c`.
O bloco que o contém é `L_70057066`, definido como corpo de:

```
sub_70006546  (23 insns, 2 blocks)   gen/rdx/shard_0012.c:6336   entry 0x70006546
   goto L_70057066;                      <- entra no bloco por um tail/merge
L_70057066:
   PUSH esi; PUSH edi
   edi = [esp+0xc]          ; 2o argumento = ORIGEM
   PUSH edi
   esi = ecx                ; this      = DESTINO
   call sub_70002644        ; copia vec4  (dest+0x00 <- orig+0x00)
   call sub_70002644        ;            (dest+0x10 <- orig+0x10)
   call sub_70002644        ;            (dest+0x20 <- orig+0x20)   <- 0x7005708c volta aqui
   call sub_70002644        ;            (dest+0x30 <- orig+0x30)
```

`sub_70002644` (shard_0013.c:1905) copia 4 floats (`MRF32(dst+k) = MRF32(src+k)`, k=0..0xc):
é um **copy de vec4**. Quatro chamadas com passo `0x10` = **cópia de 64 bytes = uma matriz
4x4** (ou 4 vec4). Ou seja `0x7005708c` é o retorno da **3ª linha** de uma cópia de matriz
4x4 (`mat4 dst = mat4 src`).

Dois rótulos erram o alvo e não devem ser usados como resposta:

* `sub_70047846 + 0xf852` (o que o `guest_backtrace` imprime): `sub_70047846` tem **7
  instruções** e a próxima entrada da tabela do lift é `0x700579b2`, então tudo em
  `[0x70047846, 0x700579b2)` leva esse nome — 0xf852 é só "símbolo mais próximo".
* `sub_70006546` é a entrada que o lift criou para esse bloco; outros seis corpos
  (`sub_701af000`, `sub_701b0c91`, `sub_701b2958`, `sub_701b5fa9`, `sub_701b8232`,
  `sub_701b0c91`) também fazem tail para `L_70057066` — é um bloco compartilhado.

Cadeia de chamada no fault (guest stack do `[faultsum]`, E1 log linha 90654):

```
[ 0] 0x70057098  = retorno do bloco de cima (o 4o vec4)
[ 1] 0x70124afa  renddx9 sub_701245cb + 0x52f
[ 2] 0x7019451d  renddx9 sub_70194109 + 0x414
[ 3] 0x70297647  renddx9
[ 4] 0x007c002a  sub_007bffd6 + 0x54        (jogo)
[ 5] 0x7021286d  renddx9 sub_7021279c + 0xd1
[ 6] 0x70213a9c  renddx9 sub_70213a39 + 0x63
[ 7] 0x7012697d  renddx9 sub_70126491 + 0x4ec
[ 8] 0x702977cb  renddx9
[ 9] 0x7004c2d7  renddx9
[10] 0x700408b6  renddx9 sub_70040524 + 0x392
[11] 0x701269ff  renddx9 sub_701269c0 + 0x3f
```

isto é: **frame do jogo -> caminho de present do RendDX9**; a cópia de matriz é só o
trecho que primeiro TOCA a página nova.

Os rips do **host** (o que importa para "quem escreveu") foram simbolizados com
`addr2line` no próprio binário (não é palpite):

| offset no binário | símbolo |
|---|---|
| 0x18cad446 | `sub_701245cb` (o mesmo [1] acima) |
| 0x1f1aa821 | `sub_70126491` |
| 0x1599b6c1 | `sub_701269c0` |
| 0x1d51429d / 0x1d514075 | `sub_70002568` (insert/unlink de lista intrusiva) |
| 0x1cab93d2 / 0x1cab9194 | `sub_70006401` / `sub_70006352` |
| 0x1e9ad8bf | `sub_70006fb4_lifted` (o corpo do RendDX9 que percorre a cena e chama EndFrame) |
| 0x65ff285 | `sub_00472c98_lifted` |
| 0x14ed8deb | `sub_004074b4` |

**24 rips distintos** = não existe "a função que varre": é a página nova sendo tocada pelo
primeiro código que passa por ela.

---

## 2. O QUE É A RAJADA — medido, não inferido

Probe novo em `main.c` (nada muda comportamento; tudo atrás de env):

```
FAULTMAP=1        histograma de 1 MB do endereço GUEST (= si_addr - g_mem) de todo fault
                  servido dentro do arena; total/min/max/buckets, os últimos passos entre
                  faults seguidos, e por bucket: a REGIAO do VA manager (heap.c
                  heap_va_bounds) + se a pagina esta' no bitmap de commit do runtime
                  (g_cbits) -> [fmap+], [fmap], dump no atexit.
FAULTBATCH=<bytes> commit em BLOCO alinhado no lugar de 1 pagina por fault, recortado
                  nos limites da regiao do VA manager; fora de regiao cai para 1 pagina.
```

### 2.1 A assinatura da rajada (rodada com o burst, `FAULTMAP=1` só)

```
[fmap] n=24000 arena ... buckets=245
[fmap] ultimos passos: 0x5bd370f0(+4032) 0x5bd380b0(+4032) ... 0x5bd3b044(+4116) 0x5bd3c004(+4032)
                       0x5e7f7030(+4032) ... 0x5efc00b0(+4032)
[fmap] ultimos passos: 0x04a57fe8(-16404) 0x04a53ff8(-16368) 0x04a4fffc(-16380) ...
```

Leitura:

* no trecho do nível o passo é **+4032 bytes por fault** (`0xFC0`, com variantes
  +4092/+4116/+4560 quando o laço cruza fronteira) — como a página é 4096, **é
  1 fault por página, em varredura LINEAR ASCENDENTE**, de `0x5bd36130` a `0x5efc00b0`
  (~53 MB). Não é ponteiro inválido varrido: ponteiro inválido repete o MESMO endereço
  (é o que o `FAULTSTOP`/`FAULTMARK` detectam) e não anda 4 KB para frente por 13 mil
  faults seguidos.
* há uma SEGUNDA varredura, **DESCENDENTE de 16 KB por fault**, em `0x04a5…`
  (`0x04a57fe8 -> 0x04a3f000`), com a pilha do **SwiffPlayer** (front end Flash):
  é outro consumidor, não a janela 740..790.
* a faixa `0x5bd00000..0x5efc0000` está dentro da **2ª arena do bump allocator**
  (`bfh_stubs.c`: `[heap] arena 0x10000000..0x2F000000 esgotada em 0x50000000;
  continuando em 0x50000000..0x6d000000`), não no VA manager do `heap.c` —
  logo `heap_va_bounds`/`[fmap+]` dizem "FORA de região" ali **por construção**, e o
  discriminador útil nessa faixa é o bitmap `g_cbits` (`bitmap(committed)=SIM/NAO`).

### 2.2 O frame não muda com a rajada (medido nos DOIS regimes)

| rodada | faults | frame 850 (md5) |
|---|---|---|
| E10 (referência, sem probe) | ~37 k | `71da44385f94e33e55d21c60c81cc039` |
| F_base1 (probe FAULTMAP, COM burst, 24 k até o present 844) | 24 k+ | **idem** `71da44…` |
| **F_base2 (probe, MESMOS knobs, SEM burst)** | **34** | **idem** `71da44…` |

Ou seja: o md5 do frame 850 é **igual** com 34 faults e com 24-37 mil faults.

### 2.3 O achado que reordena o card: a rajada NÃO é determinística

F_base2 usou **o mesmo binário, os mesmos knobs e o mesmo script** que a rodada que
estourou, e passou pela MESMA janela de stream-in (`[census]` 66 draws no 740/760 ->
1679 draws no 780, igual ao E10), e ainda assim foram **34 host faults do começo ao
present 1156** — nenhum repetido (todos `x1`), `md5` igual, **sem crash** (morta pelo
`timeout`, rc=124). Nessa rodada o gate já fecha:

```
PASS = faults < 5000 .......... 34            SIM
     + md5 frame 850 igual .... 71da44…       SIM
     + 0 crash ................. rc=124 (timeout)  SIM
```

Conclusão honesta: os ~37 k não são propriedade do "stream-in do nível"; são um estado
de heap/draw que aparece em ALGUMAS rodadas (E1..E10 = 10/10, e a minha 1ª = sim) e não
em outras (F_base2 = 34). O contador está medindo um evento dependente de estado, então
"< 5000" sozinho não distingue "consertado" de "não aconteceu desta vez".

---

## 3. O que ficou ABERTO (e o instrumento já está pronto)

O dado que fecha "page-in legítimo vs escrita fora da alocação" é **por página**:
`bitmap(committed)=SIM` (o runtime sabe da faixa e esqueceu o `mprotect` -> bug de
contabilidade) vs `NAO` (ninguém pediu essa página -> escrita além da alocação, ou
caminho de alocação sem `mem_commit`). Isso está implementado em `/tmp/bfh-f2`
(`[fmap+] novo 1MB@0x… | … | bitmap(committed)=SIM/NAO`), **mas nenhuma rodada com o
burst rodou com ele** nesta janela: as duas rodadas que consegui foram uma sem burst
(34 faults) e uma que caiu antes (ver §4), e o harness estava ocupado por outro worker
(`/tmp/bfh-e10probe`, flock de 3600 s).

Reproduzir (uma linha, sem passar o binário no argv do worker):

```
bash run_F.sh base F_b3          # FAULTMAP=1  -> [fmap+] por bucket, com SIM/NAO
bash run_F.sh batch256 F_b256    # + FAULTBATCH=262144 -> contador e md5
bash run_F.sh nofov F_nofov      # + FOVFIX=0       -> A/B "a rajada é do guest"
```

## 4. A/B que já dá para afirmar

* **Render**: E1 (só `FOVFIX`) e E10 (5 consertos do `com.c` + `CAMSHADE=2`) dão o MESMO
  ~37 k em 10/10 rodadas; F_base2 (todos os consertos, sem burst) dá 34. Nenhuma
  variante de render criou ou apagou a rajada -> **a rajada não é do render**, que é o
  que o item 4 do card pedia para confirmar.
* **Probe**: `FAULTMAP` não muda pixel (md5 igual nas 3 rodadas acima) nem crash.

## 5. Correção de um erro meu (registro)

A 1ª versão do probe usava 2048 buckets de 1 MB (2 GB), mas o arena tem 4 GB: escritas
de bucket fora do array corrompiam as estáticas vizinhas. Rodada F_base (21:33 build)
morreu com **rc=139 (SIGSEGV) no present 760 depois de 1000 faults** por isso. Corrigido
(`FM_NB = 4096`, com guarda `b >= FM_NB`); F_base2 com o build corrigido rodou até o
1156 sem crash. O `[fmap] n=… arena 0x00000000..0xffffffff` das rodadas antigas é
sintoma do mesmo bug (min/max pegando fault em guest 0 e no topo do arena).
