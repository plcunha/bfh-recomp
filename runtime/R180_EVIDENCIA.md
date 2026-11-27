# R180 — a corrupção de `esi`/`edi` no cliente: **o `esp` derrapa 4 bytes por `oss << manip`** (HLE com `nargs=0`) e o epílogo SEH `0x8adfff` restaura os callee-saved dos slots errados

Card **t_47cfc895**. Rodadas: **R180A** (sem `FORCELEVEL`), **R181A** (`FAULTSTOP=200`: morreu no spin
do Flash, mediu que o flood é *paging*, não crash), **R182A** (controle com `/tmp/bfh-crt`),
**R183A** (gate completo com os knobs novos), **R184A** (idem, 1º alarme), **R185A** (alarme + guarda de
ABI = causa raiz), **R186A** (A/B com o conserto). Binário de gate `/tmp/bfh-crt` **intocado**
(`aef767ff4f507665567ddd2e9dd87597`); builds de medida `/tmp/bfh-r180`, `/tmp/bfh-r181`.

---

## 0. Resultado em uma linha

O `esi` do destrutor `0x6999f6` **não é destruído por um epílogo sem prólogo**: ele é destruído porque o
formatador **`sub_006995c8`** deixa o `esp` **0x14 torto** — cinco iterações de um laço que chama
`basic_ostream::operator<<(ios_base&(*)(ios_base&))`, cujo HLE tem **`nargs=0`** em `msvcp_args.h`
embora a função real seja `__thiscall` com **um** argumento (`ret 4`). O `__EH_epilog3` compartilhado
(`0x8adfff`) então faz `pop edi / pop edi / pop esi / pop ebx` **dos slots errados** e `esi`/`edi`
recebem `0x6991ad` — que é o **endereço do manipulator de stream** empurrado como argumento, e que ficou
na pilha. `lea edi,[esi+0x38]` = `0x6991e5` (código) e o destrutor de container `0x69a970` anda ~4·10⁹
posições ⇒ o laço de frame nunca volta.

---

## 1. Correção do item 4 do R160 (a "classe de bug" 0x8adfff)

O R160 afirmou: *"0x6999f6 não tem prólogo"*, *"0x69b118 é a segunda candidata"* e *"15 477 funções não
têm os push ebx/esi/edi"*. As três afirmações são **falsas como escritas**, e o erro de método é o mesmo:

* **O prólogo do MSVC `/GS`+SEH não está no corpo da função — é uma CHAMADA a `__EH_prolog3`
  (`0x8adf27`)**. Bytes em `0x6999f6`: `6a 04` (`push 4` = tamanho dos locais), `b8 86 81 c3 00`
  (`mov eax, handler 0xc38186`), `e8 25 45 21 00` (`call 0x8adf27`). É `0x8adf27` que faz
  `push eax / push fs:0 / sub esp,[esp+0xc] / push ebx / push esi / push edi / mov [eax],ebp /
  mov ebp,eax` e registra o frame (com o cookie XOR-ado em `ebp`); o epílogo `0x8adfff`
  (`mov ecx,[ebp-0xc]; mov fs:0,ecx; pop ecx; pop edi; pop edi; pop esi; pop ebx; mov esp,ebp;
  pop ebp; push ecx; ret`) é o par dele. **Quem procura `push ebx/esi/edi` no corpo acha 15 mil
  falsos positivos.**
* **`0x69b118` não termina em `0x8adfff`**: é o *deleting destructor* (`push esi; esi=ecx;
  call 0x6999f6; test [esp+8],1; …`) e a contagem dele é `POP32(c->esi)` no caminho normal.
* Auditoria medida (**`tools/seh_epilogue_audit.py`**, novo): de **129 049** funções liftadas,
  **17 243** terminam no epílogo SEH; **16 131** dessas estabelecem frame próprio (`eh:0x8adf27` ou
  `push ebp`+cs); sobram **1 112** candidatas reais. Amostradas com `objdump` (`0x47101a`, `0x4ad401`),
  elas **não são funções**: são *blocos internos de funções maiores* que entraram na fntab como
  entrada própria (`0x4ad401` termina em `call 0x8adfff / ret 0x10` e `0x4ad42a` é que é
  `push ebp; mov ebp,esp`). Ou seja: a classe real é **"entrada de fntab no meio da função"**, não
  "prólogo faltando" — e **nenhuma das duas funções citadas no card pertence a ela**:

  ```
  0x006999f6: epi_tail=True  frame=True (eh:sub_008adf27)   -> nao e' da classe
  0x0069b118: epi_tail=False frame=True (push:cs-only)      -> nao e' da classe
  ```

---

## 2. Instrumentos novos (`t47_probe.c`, todos OFF por default)

Wrapper de símbolo (o `build_f3d.sh` renomeia o corpo no `.o` do shard e esta unidade ocupa o nome
original ⇒ **todo** call-site, direto e fntab, passa por aqui):

| alvo | shard | knob | o que mede |
|---|---|---|---|
| `sub_008e1e69` | 0020 | `TIDPROBE=1` | no handler FESL 'ECHO': `this`, `[this+0x114]` (TID esperado), o TID **da mensagem** (relido via `0x8bb572("TID")`), `[this+0x124]`, `[this+0x120]`, `[0x116e390]` |
| `sub_008adfff` | 0061 | `EPIRING=1` | valida cada entrada do epílogo SEH: retomada em `.text`, `esp < ebp` plausível, registro SEH anterior na mesma pilha e — o sintoma do card — **`pop` que vai carregar ENDEREÇO DE CÓDIGO em esi/ebx/edi**; anel de 32 entradas suspeitas + `host_ra` de quem chamou |
| `sub_006999f6` + 5 callees diretos | 0021/0019/0062/0008/0060/0059 | `CSGUARD=1`, `DDTOR=1` | guarda de ABI: se um callee devolve `esi`/`ebx`/`edi` diferentes do chamador, imprime nome + antes/depois + anel |
| `sub_0069a970` | 0059 | sempre | alarme quando o destrutor de container é entrado com `this` **fora do heap** (`0x10000000..0x30000000`): estado, `guest_backtrace`, frame e janela de pilha |

`main.c` passou a despejar o anel no `FAULTSTOP`. `tools/iat_map.py` (novo) resolve os
`call *0x12b9xxx` da liftagem para `dll!símbolo` (foi assim que `0x12b93d4` virou
`MSVCP90!??6?$basic_ostream@DU…QAEAAV01@P6AAAVios_base@1@AAV21@@Z@Z`).

---

## 3. Medição (R185A): o alarme, a cadeia inteira e o callee culpado

`R185A` = gate completo (`FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish PYINIT=1
MAPA=4 MAPB=4`) + `TIDPROBE=1 CSGUARD=1 EPIRING=1`. `present 1400` (15 draws) é o último present, como
no R160. Alarme:

```
[t47] container 0x69a970 entered with this=006991e5, expected 00000038 (depth=0)
      esi=006991ad edi=006991e5 esp=05feeca4 ebp=05feecdc eip=00699aad
    guest stack trace (esp=0x05feeca4):
      [ 0] return 0x00699ab7   (sub_006999f6 + 0xc1)     <- `call sub_0069a970`
      [ 1] return 0x00c38186   (handler SEH empurrado pelo __EH_prolog3)
      [ 2] return 0x0069b120   (sub_0069b118 + 0x8)      <- deleting destructor
      [ 3] return 0x004f260b   (sub_004f2565 + 0xa6)     <- GameClient::shutdown
      [ 4] return 0x004f31cb   (update do cliente)
      [ 5] return 0x00856d19   [ 6] 0x0092492d  [ 7] 0x00488057
      [ 8] return 0x00bd14be   [ 9] return 0x0040fe28   <- laco de frame
    frame[ebp+0]=05feed94 [ebp-4]=00000003 [ebp-8]=00c38186 [ebp-0xc]=05feed88
    | [esp]=00699ab7 [esp+4]=00000001 [esp+8]=00000001 [esp+c]=00000001
```

Dois números que fecham a conta:

* `d = ebp - esp = 0x38`. O frame do destrutor é `push 4` ⇒ depois do `__EH_prolog3` o `esp` é
  `ebp-0x20`; com o `PUSH32(0x699ab7)` do call, `ebp-0x24`. **Sobram 0x14 = 20 bytes = 5 × 4 bytes
  na pilha.**
* A guarda de ABI, no **mesmo frame** (`esp=05feecbc ebp=05feecdc`), no retorno de
  `sub_006995c8`:

  ```
  [t47] ABI sub_006995c8 changed callee-saved:
        esi 14872410 -> 006991ad   ebx 00000000 -> 4b448de7   edi 1472a100 -> 006991ad
  ```

`sub_006995c8` é o **formatador** (conta itens e monta a mensagem com um `basic_ostringstream`); o
corpo liftado tem o laço:

```
L_0069960c:  PUSH32(0x1u); PUSH32(0x2u); ecx = ebp-0x90;  DISPATCH_CALL(MR32(0x12b9530))  ; ostringstream(int,int)
             eax = MR32(ebp-0x90); eax = MR32(eax+4); eax = ebp+eax-0x90
             PUSH32(0x6991adu)                      ; << MANIPULADOR de stream  (ios_base& f(ios_base&))
             MR32(eax+0x14) = 2; MR32(ebp-4) = 3
             DISPATCH_CALL(MR32(0x12b93d4))          ; basic_ostream::operator<<(manip)
             … conta, e volta para L_0069960c
```

`0x6991ad` (com `objdump`) é `mov eax,[esp+4]; mov ecx,[eax+0x10]; and ecx,~0x1000; or ecx,0x2000;
mov [eax+0x10],ecx; ret` — um **manipulator** (`ios_base&`), logo o argumento empurrado **fica na
pilha** e é justamente ele que reaparece em `esi`/`edi`.

---

## 4. Causa raiz: `nargs=0` no HLE de `operator<<(manip)`

`win32.c` paga os argumentos de import depois do HLE: `c->esp += 4u * e->nargs;`. Em
**`msvcp_args.h`** as seis variantes do overload de manipulator estão com **0**:

```
msvcp_args.h:756  { "??6?$basic_ostream@DU…QAEAAV01@P6AAAVios_base@1@AAV21@@Z@Z", 0 }
msvcp_args.h:773  { "??6?$basic_ostream@GU…", 0 }     msvcp_args.h:790  { "??6?$basic_ostream@_W…", 0 }
msvcp_args.h:711/727/743  { "??5?$basic_istream@…P6AAAVios_base@1@AAV21@@Z@Z", 0 }   (>>)
```

mas o `operator<<(basic_ostream&, ios_base&(*)(ios_base&))` do MSVCP90 é `__thiscall` com **um**
parâmetro de 4 bytes e termina em **`ret 4`**. O HLE devolve sem pagar ⇒ **o `esp` do chamador derrapa
4 bytes por chamada**; 5 iterações do laço = **0x14**, exatamente o desvio medido. O epílogo
`0x8adfff` faz `mov esp,ebp` (o frame do *formatador* fecha certo), mas antes disso **`pop edi / pop
edi / pop esi / pop ebx` leem os 4 dwords errados** ⇒ o chamador (`0x6999f6`) recebe `esi`/`edi` =
`0x6991ad` e `ebx` = lixo. O destrutor calcula `lea edi,[esi+0x38]` = **`0x6991e5`** (endereço de
código) e o destrutor de container `0x69a970` faz `for (edi = vec->count; edi--; )` com `count` lido de
dentro de `.text` ⇒ ~4·10⁹ iterações de `operator delete` ⇒ o laço de frame nunca retorna
(`present 1400` é o último).

É a **mesma família** do bug já documentado em `msvcp_str.c:960-970` (`?sputn@` com `nargs=0` deixando
o frame "8 bytes torto" e o `__SEH_epilog4` restaurando `ebx/esi/edi` dos slots errados) — agora com
endereço, com o número exato de bytes e com o call site.

---

## 5. Conserto proposto e A/B (`MANIPARG=1`, OFF por default)

`win32.c`, onde `g_ms_nargs` é carregado:

```c
if (on && strstr(n, "P6AAAVios_base@1@AAV21@@Z@Z")) g_ms_nargs = 1;
```

(pega as seis variantes: `<<`/`>>` × `char`/`wchar`; `??6…@N@Z` já estava com 2, correto). Fica atrás
de knob porque muda **toda** chamada de `operator<<`/`>>` de stream do jogo — mesma política do
`LVLSTACK`.

| rodada | binário | knob | resultado |
|---|---|---|---|
| R182A | `/tmp/bfh-crt` (pristino) | — | `present 1440`, sem `[forcelevel]` (o gatilho de dispatch não chegou) |
| R183A | `/tmp/bfh-r180` | probes | `present 1400` = último; flood em `sub_0069a970+0x3d9` |
| R185A | `/tmp/bfh-r180` | `TIDPROBE+CSGUARD+EPIRING` | alarme + guarda de ABI = **causa raiz** (§3/§4) |
| R186A | `/tmp/bfh-r181` | **`MANIPARG=1`** | **a corrupção `0x6991ad` DESAPARECE** (0 alarmes de container, 0 de ABI), mas o gate para em `present 480` num spin de paginação (`host rip 0x55555a0f24b7` = `sub_0085984e+0x8c4`, `rdi` andando **0x1000 por fault** = varredura de páginas) |

---

## 6. O que este card NÃO fechou

### A) Quem liga `[GameClient+0x120]` — **hipótese do card NÃO confirmada**

`sub_008e1e69` está instrumentado (`TIDPROBE=1`) e **nunca foi chamado** em R183A/R184A/R185A
(`grep -c "ECHO handler"` = 0), embora o `GameClient::shutdown` apareça na pilha do alarme
(`sub_004f2565` em `[3]`). Ou seja: **não é o handler 'ECHO' que liga o byte nessas rodadas**, e a
hipótese "casa por 0 == 0" continua **sem medição**. O caminho para fechar, com o que já existe:

* `WATCHWRITE=<addr>` (main.c) põe a **página** read-only e imprime a primeira escrita: precisa do
  endereço do `GameClient` da rodada (`[0x116e390]`, muda a cada run) — o lugar natural é um knob que
  arme o watch na primeira vez que `[0x116e390]` for diferente de 0;
* ou instrumentar o **teste** (`0x4f31bc` em `sub_004f3073`, corpo liftado) imprimindo
  `[esi+0x120]`, `esi` e a pilha no momento do desvio.

### B) O conserto (A/B) e o resto da classe

* A/B do `MANIPARG` (R186A): **positivo no sintoma, insuficiente no gate**. Com `MANIPARG=1` não há
  mais nenhum alarme de container nem nenhuma violação de ABI — a corrupção de `esi`/`edi` por
  `0x6991ad` está curada —, mas o cliente **para em `present 480`** num spin de paginação
  (`host rip 0x55555a0f24b7` = `sub_0085984e + 0x8c4`; `rsi=0x05feec30` fixo e `rdi` crescendo
  **0x1000 por fault**, ou seja varredura de páginas). Ou seja: é a mesma história do `LVLSTACK` — o
  conserto está certo e destrava um passo, e o próximo muro é outro. O `MANIPARG` fica OFF por default
  até o próximo card nomear esse segundo spin.
* `tools/seh_epilogue_audit.py` já lista as **1 112** entradas de fntab no meio de função; elas são a
  outra metade da classe (um `call` a uma delas executa o epílogo de um frame que não é o dela). Não
  são necessárias para este bug, mas são o próximo alvo se aparecer o mesmo sintoma por outro caminho.

---

## 7. Arquivos e invariantes

```
t47_probe.c      (novo) 4 instrumentos: TIDPROBE / EPIRING / CSGUARD / DDTOR + alarme de container
build_f3d.sh     t47_probe no SRCS + objcopy de 8 símbolos (sub_008e1e69, sub_008adfff,
                 sub_006999f6, sub_006995c8, sub_0081397d, sub_0069ab81, sub_0069a9c1, sub_0069a970)
main.c           dump do anel no FAULTSTOP
win32.c          knob MANIPARG (nargs=1 no overload de manipulator do MSVCP90), OFF por default
tools/iat_map.py             (novo) IAT `call *0x12b9xxx` -> dll!simbolo
tools/seh_epilogue_audit.py  (novo) auditoria das funcoes que terminam em 0x8adfff
R180_EVIDENCIA.md (novo), ESTADO.md (secao R180)
```

Invariantes: `MAPA=4 MAPB=4`, sem `NETMAXP`, `FORCEJOIN_QUIT=0`, `pkill -9 -x exe` entre rodadas,
`nice -n 19`, `python/bf2/__init__.py` md5 **`612c22961dcc64fd13ed129175d6c4f7`** intacto,
`/tmp/bfh-crt` md5 **`aef767ff4f507665567ddd2e9dd87597`** intocado (todos os builds em
`/tmp/bfh-r180`/`r181`), `shard_0047.o` intocado. Os shards 0008/0019/0020/0021/0059/0060/0061/0062
têm `.pristine` ao lado e só o `objcopy --redefine-sym` do `build_f3d.sh` (idempotente).

| log | o que tem |
|---|---|
| `/tmp/R183A_client.log` | gate com `EPIRING=1` (gated) — `present 1400` = último, flood em `sub_0069a970+0x3d9` |
| `/tmp/R184A_client.log` | 1º alarme de container (`this=006991e5`, `esi=006991ad`), `EPIRING=0` por bug de init do modo |
| `/tmp/R185A_client.log` | **alarme + backtrace completo + `ABI sub_006995c8` esi/edi -> 006991ad** |
| `/tmp/R186A_client.log` | A/B com `MANIPARG=1` |
| `/tmp/R182A_client.log` | controle com `/tmp/bfh-crt` (sem os probes) |
