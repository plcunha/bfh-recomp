# R55 — O CONSOLE ABRIU (causa raiz medida e consertada); `hostServer` roda de verdade; o muro novo é o loader, que gira segurando o GIL

Binário final: `fbd02d2f328db23b56991ab34a05e1e5` (`/tmp/bfh-f3d` == `/tmp/bfh-crt`).
Baselines: `/tmp/R55_baseline.log` e `/tmp/R55_baseline2.log` (0 SIGSEGV, 0 `[missing]`,
`GM: GameManager listening`, `init_module` inteiro, 21,3 M import calls, `guest exit(0)`).
Arquivo do jogo restaurado byte a byte (`python/bf2/__init__.py`, 3562 B,
md5 `612c22961dcc64fd13ed129175d6c4f7`); 18270/18275 de pé (pid 2272520); 18567 **não**.

---

## 1. GATE: o que o card pedia vs. o que foi medido

| # | sinal pedido | medido |
|---|---|---|
| 1 | abrir o console (`Console::exec` / `0x117657c`) | ✅ **ABERTO** — causa raiz achada e consertada (§2) |
| 2 | `hostServer("seaside_skirmish","gpm_tut")` chamado | ✅ **chamado de verdade** (§4) — e roda até o loader |
| 3 | `gpm_tut.py` importado | ❌ (o loader gira antes de abrir qualquer `Levels/…`) |
| 4 | `ss -tlnp \| grep 18567` | ❌ (consequência de 3) |

## 2. CONSOLE: a causa raiz não era mapa vazio, era o corpo do `exec` AUSENTE

`host.rcon_invoke` devolvia `"RCON command not allowed"` para tudo desde o R54. A hipótese do
R54 ("mapa de comandos vazio ou `find` quebrado") **está errada**. Medido:

1. `0x490f74` (`rcon_invoke`, acrescentado ao lift no R54) **chama `0x4947ba`
   (`Console::exec`)** — e `0x4947ba` **nunca foi liftado**. Nem em shard, nem no `fntab.c`
   (`grep -c 0x004947ba fntab.c` = 0), nem em `missing_targets.txt`. Resultado: símbolo
   indefinido → o link (`--unresolved-symbols=ignore-all`) manda o call para um slot
   `.plt.sec` **ZERADO** → no-op com `eax=0` → `exec` devolve false para **qualquer**
   comando. Foi o mesmo defeito que o R54 consertou um nível acima (`0x490f74`) e parou
   um nível cedo demais.
2. Prova por ausência: com `CMPDBG=1` (sonda nova no comparador de string) **não havia uma
   única comparação com retorno em `0x49xxxx`** — ou seja, o `find` de `0x4933d1` nunca
   rodou: o mapa nunca foi consultado, não estava vazio.
3. Conserto: `0x4947ba` em `missing_targets.txt` (28 alvos agora; `lift_missing` gerou
   `sub_missing.c` com `sub_004947ba`, 105 insns / 4 blocos). Depois dele o `find` roda
   e o console **aceita** comandos.

### 2.1 O mapa de comandos EXISTE — 95 comandos medidos

O objeto em `0x117657c` **não tem vtable** (`[0x117657c] == 0`) e o container está em
`+4`/`+8` (+0xc = `_Myend`): um **vetor de `std::string` de 28 bytes** (layout DEBUG:
`_Myproxy` +0, `_Bx` +4, `_Mysize` +0x14, `_Myres` +0x18; `0x4933d1` soma **0x1c** por
elemento, confirmado na disassembly). Despejado com `CONDBG=1`, 95 entradas:

```
admin.runnextlevel  admin.currentlevel  admin.nextlevel   admin.restartmap
admin.runlevel      admin.kickplayer    admin.listplayers admin.banplayer  ...
game.getviplist     game.sayall         gamelogic.togglepause  ...
maplist.load  maplist.save  maplist.list  maplist.append  maplist.insert ...
misc.getbuildnr     sv.load  sv.save  sv.servername  sv.serverport  sv.maxplayers ...
pb_sv_kick  pb_sv_ban ...   exit
```

**`hostServer` NÃO é comando de console** (é opção de linha de comando, junto de
`+dedicated`/`+multi`, tabela em `0xd26e80..0xd2779c`). Quem sobe mapa pelo console é
`admin.runlevel` / `admin.restartmap` / `admin.runnextlevel`.

### 2.2 A chave precisa de um ESPAÇO no fim (o `\n` do rcon não casa)

`rcon_invoke` acrescenta `"\n"` quando a linha não termina em `\n` (`0x491000..0x49100f`) e
`Console::exec` corta a chave com `find_first_of(" ", 0, 1)` (`0xd48e78` = `" "`, só espaço;
**não** inclui `\n`) seguido de `substr(0, pos)`. Medido com `CMPDBG=1` (`ret=0x4933e6`):

```
rcon("help")   -> chave comparada = "help."(sz=5)   <- 5o byte é o \n, nunca casa
rcon("help ")  -> chave comparada = "help"(sz=4)    <- corta certo no espaço
```

Com o espaço final os três comandos testados devolvem o **buffer de saída** (`'\n'`) em vez
de `"RCON command not allowed"` (`/tmp/R55_rl1.log`):

```
PROBE: rcon('misc.getbuildnr ')                        -> '\n'
PROBE: rcon('maplist.list ')                           -> '\n'
PROBE: rcon('admin.runlevel seaside_skirmish gpm_tut ') -> '\n'
```

**Limite medido:** aceito ≠ executado. `rcon("exit ")` devolve `'\n'` e o processo
**continua vivo** (`/tmp/R55_exit.log`: `PROBE: still alive after exit`) — a ação do
comando é enfileirada para o **laço de frame do engine**, que já morreu (§4.1). Foi tentado
manter o laço vivo (`AUTOHOST=2`, §5): o laço roda (1000+ dispatches), mas o `init_module`
(chamado do Python) acontece **antes** da primeira entrada do dispatcher, então o comando
sai sem ninguém para executá-lo.

## 3. O `this` de `BF2Engine` — achado e medido

Cadeia (tudo estático, `objdump`):

```
0x40246b  laço de frame:  mov ecx,[0x11df2c0]; call *0x2c(vt)     ; update
0x402481  mov ecx,edi
0x402483  call 0x401078                                            ; dispatcher, this=edi
0x402488  test al,al ; jne 0x40246b                                ; continua enquanto TRUE
```

`sub_00401078` (o "tick" do front end, já liftado com JTSWITCH no card t_cd2ae44f) começa
`push esi / mov esi,ecx / call 0x401046 / mov ecx,[esi] / pop esi / jmp 0x40f81b`, isto é:
o **corpo em `0x40f81b` roda com `esi = *(arg)`**, e é esse `esi` que o case **`0x410610`**
entrega (`mov ecx,esi; call 0x40acff`) como `this` de `BF2Engine::startTutorial`.

Sonda `VTDBG=1` (`/tmp/R55_vt1.log`):

```
[vtdbg] enter 401078 ecx(this)=0x1003ebf0 esi=0x100464e0 eax=0x00e76804 ret=0x00402488
[vtdbg] arg-this ptr=0x1003ebf0 [0]=1003ec00 [4]=0 [8]=0 [c]=0 [10]=00d2b0fc b48=0 b86=0
[vtdbg] body-esi ptr=0x1003ec00 [0]=00d2b0fc [4]=00d2b0f4 [8]=1003ebf0 [c]=10042f60
                               [10]=0 b48=1 b86=1 w118=10611100
```

→ **`this` do engine = `0x1003ec00`** (heap, muda por execução; `[8]` aponta de volta para
o objeto de entrada `0x1003ebf0`). `0x11df164` (tentativa do R54) segue descartado.

## 4. `hostServer` CHAMADO DE VERDADE (sonda `AUTOHOST`)

`AUTOHOST=1`: na primeira entrada do dispatcher o runtime captura `esi`, cria **uma** thread
guest chamando `0x40acff` com esse `this`, **entrega o GIL** (`guest_unlock`/`guest_lock` —
sem isso a thread nova não roda uma instrução, medido: 40 s parada) e segura a thread do
engine até o call terminar (`/tmp/R55_ah3.log`, `/tmp/R55_ah5.log`).

Backtrace host no meio do call (`gdb -p`, thread da chamada):

```
module_fn_at / dispatch_indirect
 sub_0068549d <- sub_0068550c <- sub_004b4077 <- sub_0086875c <- sub_00868a82
 <- sub_008689bd <- sub_00406a7a <- sub_004e54c0 <- sub_00408d3b
 <- sub_0040a615   (BF2Engine::hostServer)
 <- sub_0040acff   (BF2Engine::startTutorial)
```

Ou seja: `hostServer` roda, monta `"seaside_skirmish"`/`"gpm_tut"` nos `std::string`
(`0xd288e4`/`0xd288ec`), grava as CVars `GSLoadLevel` e `GSGameMode` (singleton
`[0x11df15c]`, slots `+0x54`/`+0x44`) e chama **`0x408d3b(this, 0, 0)`** (`0x40a8f2`) —
o "start the game/server".

### 4.1 O muro novo, com nome: o loader gira segurando o GIL

`0x408d3b` desce para `0x4e54c0 → 0x406a7a → 0x8689bd → 0x868a82 → 0x86875c → 0x4b4077 →
0x68549d`, e aí entra numa **máquina de estados em `0x684bd0`** (`cmp [esi+0xc],0;
cmp [esi+0x20],6`; `movl $0x5b4,[esi+0x1c]`; estouro por tempo em `0x1fbd0` = **130 000 ms**;
as linhas `[vsprintf_s] "0 sec "` são o contador de espera). Medido em três execuções:

* **nenhum** arquivo `Levels/…` é aberto — o loader nem chega ao I/O de mapa;
* o giro **não faz nenhuma chamada de import** → `guest_fair_yield()` (que só roda a cada
  1024 chamadas Win32) nunca acontece → a thread segura o **GIL** para sempre;
* `gdb`: a thread do laço de frame fica **parada em `guest_lock()` dentro de
  `win32_engine_hook`** e a máquina virtual inteira congela.

`AUTOHOST=2` ("keeploop": dispatcher devolve TRUE e cede o GIL a cada volta) confirma o
diagnóstico: o laço de frame **roda** (1000+ dispatches em `/tmp/R55_keep1.log`), mas o
loader continua sem sair do mesmo ponto → ele espera **outra thread ou outro estado** que
não existe neste boot, e enquanto gira impede todo mundo de rodar.

**Conserto necessário (não feito):** ou o loader passa a ceder o GIL no giro (yield no
back-edge do bloco liftado), ou se descobre o estado que ele espera e se produz esse estado.
Sem isso, `admin.runlevel` (mesmo aceito e com o laço vivo) nunca chega a abrir o mapa.

## 5. Ferramentas novas (todas por env, desligadas por padrão)

| knob | o que faz |
|---|---|
| `CONDBG=1` | poll de 250 ms do shell `0x1176574`, do PythonHost (`0x1176570`), do "gate" `[0x1176578]` e do **Console `0x117657c`**; despeja o vetor de comandos (nome de cada `std::string` de 28 B) |
| `VTDBG=1` | registradores/objeto na entrada de `sub_00401078` e o `esi` do corpo (é assim que se acha o `this` do engine) |
| `AUTOHOST=1` | captura o `this` e chama `0x40acff` (`startTutorial`) numa thread guest, entregando o GIL e segurando o engine |
| `AUTOHOST=2` | **keeploop**: não chama nada, só mantém o laço de frame vivo (dispatcher devolve TRUE) cedendo o GIL |
| `C059DBG=1` | diz se o corpo liftado de `sub_0040c059` é usado (medido: **não é**) |
| `CMPDBG=1` | imprime as comparações de `std::string` com retorno em `0x49xxxx` (chave + elemento, textos) — foi o que provou "o mapa tem 95 comandos e a chave ia com `\n`" |
| `MSVCPDBG=1` (já existia) | volume/forma das comparações |

## 6. Conserto de lift #2 (feito, sem efeito ainda): `sub_0040c059` com JTSWITCH

`+help` na linha de comando chega na **mesma** máquina de comandos e morria em
`[missing] tail dispatch a 0x0040d2ce` (o bloco que imprime uma linha de ajuda; a caixa de
mensagem saía com lixo: `4026532102…` = `0xF00000xx`, um ponteiro de import). O `jmp
dword [eax*4+0x40f69b]` de `0x40d2c7` é uma tabela de **96 handlers** (`cmp eax,0x5f; ja`).
`0x40f69b` só é referenciado em `0x40d2ca`, dentro de `sub_0040c059`, que estava liftado
**sem** JTSWITCH: regenerei `sub_0040c059_full.c` (`JTSWITCH=1 tools/lift.py … 0x40c059`,
274 blocos vs 210, tem `L_0040d2ce`) e renomeei o símbolo do shard_0046 no
`build_f3d.sh` (mesma receita de `sub_00401078`/`sub_008ba509`).

**Mas** a sonda `C059DBG` mostra que **esse corpo nunca é chamado**: quem executa a tabela é
outra função (ou o interpretador), então o `[missing]` de `+help` continua. Fica registrado
para o próximo card: achar a função que realmente contém `0x40d2b8..0x40d2c7` (a que o
interpretador roda) e liftá-la com JTSWITCH — ou registrar os blocos-alvo como entradas.

## 7. Estado do resto

* Baseline final (`/tmp/R55_baseline2.log`): 0 SIGSEGV, 0 `[missing]`, 21 329 794 import
  calls, `PlayerManager created…GameServer created`, `guest exit(0)`.
* 18270/18275 de pé (pid 2272520); **18567 não**.
* `python/bf2/__init__.py` restaurado (md5 `612c22961dcc64fd13ed129175d6c4f7`, 3562 B).
* Nada tocado em `/root/bfh-recovery` nem em `/root/pool/projects/bfh-browser`.
* `missing_targets.txt`: 28 alvos (novo: `0x4947ba`).

## 8. Próximo card: o que fazer com isto

1. **Fazer o comando executar.** O console aceita (`exec` devolve a saída) mas a ação do
   comando não roda: `rcon("exit ")` devolve `'\n'` e o processo continua. Achar quem
   consome a fila de comandos do console (a mesma que o laço de frame alimenta) e chamá-la
   com o laço vivo (`AUTOHOST=2` já mantém o laço) **ou** descobrir por que `0x408d3b`
   gira sem produzir estado.
2. **Destravar o girar do loader**: yield no back-edge do bloco liftado (o runtime não tem
   ponto de cessão em código liftado sem import) — é o defeito de plataforma que o R55
   nomeia; com ele `AUTOHOST=1` provavelmente completa.
3. Só depois: `gpm_tut.py` e `18567`.
