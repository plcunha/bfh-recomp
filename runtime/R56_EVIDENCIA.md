# R56 — o giro do loader NÃO é falta de cessão de GIL; com o laço de frame vivo a cadeia do hostServer COMPLETA. Novo muro nomeado: o laço é do FRONT END (UI), e o engine já nasce em "front end fechado"

Binário final: `0365b0e759066eeeeffae1bc4ba905f6` (`/tmp/bfh-f3d` == `/tmp/bfh-crt`).
Baseline final: `/tmp/R56_baseline.log` — **0 SIGSEGV, 0 `[missing]`**, `GM: GameManager listening`
(FESL ok), `PlayerManager/ObjectManager/GameLogic/ServerSettings/GameServer created`,
**21 095 349** import calls, `guest exit(0)`.
Sondas: `/tmp/R56_gil1.log`, `/tmp/R56_load1.log`, `/tmp/R56_load2.log`+`.samp`,
`/tmp/R56_ah1.log`+`.samp`, `/tmp/R56_ks1.log`, `/tmp/R56_fl1.log`, `/tmp/R56_rc1..3.log`,
`/tmp/R56_ww1.log`, `/tmp/R56_gen1.log`, `/tmp/R56_probe1/2.log`.
Arquivo do jogo restaurado byte a byte (`python/bf2/__init__.py`, 3562 B,
md5 `612c22961dcc64fd13ed129175d6c4f7`); 18270/18275 de pé (pid 2272520); **18567 não**.
Nada tocado em `/root/bfh-recovery` nem `/root/pool/projects/bfh-browser`.

---

## 1. O gate do card

| # | sinal pedido | medido |
|---|---|---|
| 1 | destravar o giro do loader (cessão de GIL no código liftado) | ⚠️ **o giro não é falta de cessão** — medido, §2 |
| 2 | `hostServer` completar | ✅ **completa** com o laço de frame vivo (`AUTOHOST=3`): a cadeia inteira volta em ~1 s em vez de girar 130 s (§3) |
| 3 | `admin.runlevel` executar | ⏳ injetor nativo pronto (`RCCMD`, §5), mas o laço que existe é o do front end e corrompe (§4) |
| 4 | `gpm_tut.py` importado / `ss -tlnp \| grep 18567` | ❌ — nenhum `Levels/seaside_skirmish/*.zip` é aberto |

## 2. PREMISSA DO R55 CORRIGIDA: o loader **cede** o GIL; o problema é outro

A afirmação do R55 ("o giro não faz nenhum import → `guest_fair_yield()` nunca roda → a thread
segura o GIL para sempre") **está errada**. Medido com duas sondas novas:

* `GILDBG=1` (`guest_fair_yield`, `/tmp/R56_gil1.log`): a cessão acontece o tempo todo —
  `[yield] tid=0 handover at call #1024/#2048/...` até **13 M** de chamadas, e o contador
  `guest lock … fair yields` fecha a rodada. A thread do loader **chama Sleep(10) e
  GetTickCount por volta**, ou seja, faz 2 imports a cada 10 ms.
* Desmontagem de `sub_0068550c` (`0x68550c`, o laço de espera real, que **não** é `0x684bd0`):
  ```asm
  685517: mov ebx, ds:0x12b9314      ; GetTickCount
  68551f: call ebx                   ; t0
  685528: loop:
  68552e:   call 0x68549d            ; roda a maquina de estados de cada item da fila
  685535:   call ebx                 ; GetTickCount
  68553b:   sub esi, ebp             ; decorrido
  68553d:   call ds:0x12b9304       ; **Sleep(10)**
  685543:   cmp [edi+0x10], 0        ; enquanto houver pendente
  685547:   jne 0x685528
  ```
  (`0x12b9304`/`0x12b9314` = `KERNEL32!Sleep`/`GetTickCount`, resolvidos pelo IAT.)
* `gdb` no meio da rodada (`/tmp/R56_load2.samp`): a thread do loader está em
  `nanosleep ← win32_ext_call ← win32_call ← dispatch_indirect ← run_generated ← dispatch_indirect`
  — dentro do **interpretador**, num import que dorme. Não é um laço sem import.

**Conclusão**: a cessão de GIL já existe; o que faltava era **quem produz o estado** que a fila
espera. Não é preciso inserir `guest_fair_yield()` em shard nenhum.

## 3. Sonda nova `LOADDBG` (a medida que resolve o diagnóstico)

`LOADDBG=1` captura o objeto do loader no site do `Sleep` (retorno `0x685543` = `edi`) e imprime
`[obj+0x10]` (pendentes) + a fila a cada 300 ms.

| modo | pendentes | resultado |
|---|---|---|
| `AUTOHOST=1` (laço congelado dentro do dispatcher) | **1 para sempre** | `hostServer` gira até o timeout de 130 000 ms; nada de `Levels/` |
| `AUTOHOST=3` (laço de frame **mantido**, cede o GIL por volta) | **3 → 0 em < 300 ms** | a cadeia `0x408d3b→0x4e54c0→0x406a7a→0x8689bd→0x868a82→0x86875c→0x4b4077→0x68550c` **retorna**; `startTutorial` devolve em ~110 ms (`[thread] end tid=901`) |

Ou seja: **o loader processa a fila quando o laço de frame roda**. Foi implementado
`AUTOHOST=3` (`win32_ext.c`, `[keepstart]`): captura o `this`, chama `startTutorial` numa thread
guest **e** devolve TRUE no dispatcher cedendo o GIL a cada volta — o contrário do `AUTOHOST=1`,
que congelava o laço. O giro de 130 s do R55 **deixou de existir**.

## 4. O MURO NOVO, com nome: o laço é do FRONT END, e o engine já nasce "fechado"

1. **O engine já vem com o flag de saída ligado** (`VTDBG=1`, `/tmp/R56_ww1.log`):
   ```
   arg-this ptr=0x1003ebf0  … b48=0 b86=0
   body-esi ptr=0x1003ec00  … b48=1 b86=1     <- o engine de verdade
   ```
   e o dispatcher faz `cmp BYTE [esi+0x48],0 / je` (`0x40f83b`): com 1, devolve FALSE na 1ª
   entrada. **Não é escrito em lugar nenhum**: `WATCHWRITE=1003ec00` pôs a página em
   somente-leitura e **nenhuma escrita** foi reportada na rodada inteira — o objeto é
   *construído* nesse estado em `+dedicated 1`.
2. **Forçar esse laço vivo entra no caminho da UI do cliente**, não num laço de servidor:
   `[msvcp] ??$?M left operand 0x00d2b110 is not a string` — `0xd2b110` = **vftable do
   BF2Engine + 0x14**, passada como `std::string` ao `map::find` do Console (`0x4933e6`).
   O switch `0x410a77` do dispatcher é o de **eventos de UI**; alimentá-lo com objetos de um
   servidor dedicado produz lixo (a ferramenta de diagnóstico ainda imprime
   `[iat] module 3 …` = IAT do SwiffPlayer, que nem está mapeado — falso alarme do dump).
3. **O caminho feliz do `AUTOHOST=3`** (`/tmp/R56_fl1.log`) mostra o que o `hostServer` faz antes
   de desistir: 4 threads de trabalho `entry=0x867c1b`, `FindFirstFileW("Settings\serversettings.con")`,
   `std_archive.md5` ausente (mensagem benigna do próprio jogo: *"failed to open
   std_archive.md5, content checking will not work"*, `0x966fb4`) e **nenhum**
   `Levels/seaside_skirmish/server.zip`. O `"0 sec "` que o R55 leu como contador de espera é só
   o formatador de tempo `"%d sec "` (`0xe3fe2c`, chamado de `0x7944c9` sobre um bitfield).
4. Injetar `HFB`/`AUTOHOST=3` **duas vezes** tem corrida: em 2 de 5 rodadas o dispatcher rodou
   1000+ vezes e a cadeia completou; em 3 o laço morreu na 1ª volta com a corrupção de string
   acima. O gatilho do `AUTOHOST` é o **primeiro** dispatch, isto é, o momento em que o engine
   já decidiu sair — não é um ponto de injeção estável.

## 5. Ferramenta nova: `RCCMD` — falar com o Console de dentro do runtime

`host.rcon_invoke` (`0x490f74`) é só envelope (desmontado): monta um `std::string` e chama
`Console::exec` `0x4947ba` com `this=0x117657c`, comando **por valor**:
`sub esp,0x1c; push &cmd; call [0x12b9540] (copy ctor); mov ecx,0x117657c; call 0x4947ba`.
`guest_console_exec()` (`win32_ext.c`) faz o mesmo do host: monta a string na pilha do guest
(layout MSVCP90: `_Myproxy` +0, `_Bx` +4, `_Mysize` +0x14, `_Myres` +0x18), empilha o ponteiro e
chama o corpo liftado. Knobs: `RCCMD="<cmd com espaço no fim>"`, `RCCMD_AT=<dispatches>`.
Medido: a sonda Python equivalente (`bf2.Timer` + `threading.Timer` em `init_module`) **não
dispara** e o `open()` do Python não escreve (falha silenciosa) — por isso a via nativa.

## 6. Sondas (todas por env, desligadas por padrão)

| knob | o que faz |
|---|---|
| `GILDBG=1` | por thread: `handover` a cada 1024 imports e `SKIP cs_depth/noyield` |
| `LOADDBG=1` | objeto do loader no site do `Sleep` (`0x685543`): pendentes + fila a cada 300 ms |
| `AUTOHOST=3` | `[keepstart]`: startTutorial numa thread **e** laço de frame mantido (cede o GIL) |
| `RCCMD` / `RCCMD_AT` | injeta um comando de console pelo corpo liftado do `Console::exec` |
| `GENENTRY=1\|2` | entradas do interpretador (`run_generated`) com `from=`/`eax`/`ecx`; `2` = só a thread do AUTOHOST |
| `WATCHWRITE=<addr>[,..]` | põe a página em somente-leitura e reporta **a primeira escrita** com rip/backtrace |

## 7. Próximo card (o que ficou medido e aponta o caminho)

1. **Achar o executor de verdade da fila de comandos** — não é o laço `0x40246b` (front end).
   Candidato medido: a thread do servidor (`sub_008af256←sub_008ac090`, parada em
   `win32_obj_wait_multi`) e o objeto citado em `[0x11fd0b4]` (`0x40f859`: `test ecx,ecx` antes de
   qualquer update). Ligar `admin.runlevel` a esse laço é o que fecha o caminho.
2. **Só depois** `gpm_tut.py` / 18567: hoje o `hostServer` termina sem abrir
   `Levels/seaside_skirmish/server.zip`; a próxima medida é o retorno de `0x40a615`
   (hostServer) — o `startTutorial` descarta o `eax` (`0x40ad3b` chama e ignora), então o valor
   tem de ser lido com wrapper de símbolo (padrão `objcopy` + `_lifted` já usado no build).
3. Não repetir: `AUTOHOST=1` (congela o laço), `GUESTCALL=0x40acff:&0x11df164` (R54),
   `WATCHWRITE` em página do engine (a flag nunca é escrita).
