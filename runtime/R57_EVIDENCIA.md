# R57 — o EXECUTOR real do console encontrado (0x4947ba é só LOOKUP), um bug de `getline` no runtime corrigido, e o muro do `admin.runlevel` nomeado: o asset "Game" (id 0x1d4c0) não existe

Binário final: `e1f29f1c3c72c0ac63fb6c88f6e7c621` (`/tmp/bfh-f3d` == `/tmp/bfh-crt`).
Baseline final: `/tmp/R57_baseline.log` — **0 SIGSEGV, 0 `[missing]`**, `GM: GameManager listening`,
`PlayerManager/ObjectManager/GameLogic/ServerSettings/GameServer created`, **21 430 284** import
calls, `guest exit(0)` (R56: 21 095 349; mesmas 35 linhas `SettingsManager.` e 367 `vsprintf_s`).
Sondas: `/tmp/R57_rcr1..5.log`, `/tmp/R57_x1.log`, `/tmp/R57_hs1.log`, `/tmp/R57_echo2..4.log`,
`/tmp/R57_eng1.log`, `/tmp/R57_cmdmap1..3.log`.
`python/bf2/__init__.py` **não foi tocado** (md5 `612c22961dcc64fd13ed129175d6c4f7`, 3562 B);
arquivo acidental `mods/bfheroes/admin.runlevel` removido; 18270/18275 de pé (pid 2272520);
18567 **ausente**. Nada tocado em `/root/bfh-recovery` nem `/root/pool/projects/bfh-browser`.

---

## 1. O gate

| # | sinal | medido |
|---|---|---|
| 1 | achar o executor REAL da fila de comandos (não o laço 0x40246b) | ✅ **achado**: `[[0x112fe80]]->vt+8` = `0x0080d9e1` (§2) |
| 2 | `admin.runlevel` executar de verdade | ⚠️ o comando **entra** no executor; a ação falha dentro do engine (§5) |
| 3 | `gpm_tut.py` importado | ❌ — nenhum `Levels/seaside_skirmish/server.zip` é aberto |
| 4 | `ss -tlnp \| grep 18567` | ❌ — a porta é o **default `GSPort` = `0x4887` = 18567** lido em `0x408fec`, mas o start do servidor aborta antes |
| 5 | baseline intacto | ✅ 0 SIGSEGV / 0 `[missing]` / 21,4 M imports / `guest exit(0)` |

## 2. PREMISSA DO R55/R56 CORRIGIDA: `0x4947ba` não executa nada — é o LOOKUP

`host.rcon_invoke` (`0x490f74`) chama `0x4947ba` com `this=0x117657c` e o comando **por valor**
(std::string de 28 B na pilha, `ret 0x1c`). O corpo desmontado:

```
4947d8  call [0x12b9614]      ; string::find(" ",0,1)   -> corta a chave
4947e4  call [0x12b9638]      ; substr -> nome do comando
...
494865  call 0x493988         ; busca binaria no VETOR ORDENADO (passo 0x1c)
494871  cmp  [eax], edi       ; no == end ?
494876  setne bl              ; -> "existe?"
4948e3  mov al, bl / ret 0x1c
```

Não há chamada de handler em lugar nenhum: **`0x4947ba` responde apenas "esse nome existe?"**
O R55 leu `true` como "aceito/executado" — é por isso que `rcon("exit ")` devolvia `'\n'` e o
processo continuava vivo.

**O executor de verdade** está três instruções depois, no mesmo caller:

```
49103c  mov ecx, [0x112fe80]        ; singleton do console
491042  mov eax, [ecx]
491044  push 1 ; push 0 ; push 0 ; push 0 ; push 0 ; push 0
49104b  lea edx,[ebp-0x2c] ; push edx   ; arg2: std::string *out
49104f  lea edx,[ebp-0x48] ; push edx   ; arg1: std::string *cmd
491053  call [eax+8]                    ; <<< O EXECUTOR
```

Medido no runtime (`RCREAL`): `console obj=0x011dbd10 vt=0x00e63554 exec=0x0080d9e1` — exatamente
o que o disassembly estático diz (objeto estático `0x11dbd10`, vtable `0xe63554`, slot +8).

Assinatura (8 args, `ret 0x20`), tirada dos dois call sites que existem:
* rcon: `(&cmd, &out, 0,0,0,0,0, 1)`
* o handler de linha do próprio console (`0x80de8f`, no Enter): `(&cmd, &out, 1,1,1,0,0,0)`

## 3. BUG REAL NO RUNTIME (corrigido): `getline` marcava `eofbit` e a linha lida era descartada

`sub_0080d9e1` monta um `std::istringstream` sobre o comando (`0x12b9538`) e lê linha a linha com
`istream::getline(buf,0x3ff)` (`0x12b949c`). O laço testa o iostate com o padrão MSVC9:

```
80de28  push 0x3ff ; push buf ; call [0x12b949c]   ; getline
80de3d  mov ecx,[eax] ; mov ecx,[ecx+4] ; test byte [ecx+eax+8],1
80de47  je 0x80da41                                ; só processa a linha se o bit for 0
```

O HLE de MSVCP90 (`msvcp_str.c`, caminho `basic_istringstream` + `getline` da tabela `g_ss`) fazia

```c
g_ss[ix].eof = (g_ss[ix].pos >= n);      /* ANTES */
```

ou seja: **toda** linha terminada em `\n` (o rcon sempre acrescenta `\n`, ver `0x491000`) consumia o
delimiter e caía em `pos == n` → `eofbit=1` → o guest **descartava a linha que acabou de ler**.
Sintoma medido com `MSDBG2=1`: `getline ... n=11 pos=11 eof=1 buf="echo hello"` e em seguida
`name(0)=""`/`out(0)=""` — nenhum comando rodava, nem `echo`.

**Correção** (semântica do MSVC): `eofbit` só quando o delimitador NÃO foi encontrado.

```c
int hit_delim = 0;
... if ((int)ch == delim){ hit_delim = 1; break; }
if (hit_delim) g_ss[ix].eof = 0; else g_ss[ix].eof = (pos >= n);
```

Depois: `getline ... eof=0 buf="echo hello"`, e a linha seguinte `eof=1 buf=""` (esgotado) — como o
MSVC faz. O baseline continua idêntico (§8), então o parser de `.con`/settings não regrediu.

## 4. O que o executor faz com a linha (medido + desmontado)

`0x80d9e1`: `istringstream` sobre o texto → `getline` por linha → `sub_0080a45a` (interpretador de
**script de console**: `rem/beginRem/endRem/beginNoExecution/endNoExecution/if/elseIf/else/endIf/
while/endWhile/return/quit/exit/var/const/echo`, strings em `0xe626xx`). Sem '>' na linha, ele
tokeniza (`operator>>(istream&,string&)` 0x12b95d0) e chama `0x809514` (compara o 1º token com os
**95 nomes registrados**). O caminho de chat (prefixo `>`) está em `0x80a54c` (`string::find('>')`).

`[0x11d99d0]` **NÃO é gerenciador de comandos: é o FileManager** (`0xe619e8` = "FileManager";
`[0x11d99d0]` = `0x1005dcb0`, vt `0xe6250c`, vt+0x18 = `0x804abf`): com `RCEXEC` ele **abriu um
arquivo** `mods/bfheroes/admin.runlevel` e gravou os 24 B de `"seaside_skirmish gpm_tut"`; o objeto
devolvido (`0x11b047c4`, vt `0xe703bc`, vt+8 `0x840ae7`) é um `BufferedStream`
(`...\BF2\IO\File\BufferedStream.cpp`, string `0xe70078`). Ou seja: aquela cadeia trata o nome como
**arquivo de script**, não como comando — a tabela de handlers não está ali.

## 5. O MURO DO GATE, nomeado e medido: o asset "Game" (id `0x1d4c0`) não existe

`HOSTDBG=1` (wrapper por `objcopy sub_0040a615 -> _lifted`) finalmente mostra o retorno que o
`startTutorial` descartava (`0x40ad3b` chama e ignora o `eax`):

```
[hostserver] this=0x1003ec00 level="seaside_skirmish" mode="gpm_tut"
[hostserver] retornou eax=0x00000000
```

Caminho real do `admin.runlevel` neste build: `BF2Engine::startTutorial 0x40acff` → `hostServer
0x40a615` → **`0x408d3b` = start do servidor** (lê `GSIsServer` `0xd298f8`, `Game` `0xd29904`,
`server` `0xd2990c`, `GSPort` `0xd29914` com **default `0x4887` = 18567** em `0x408fec`).

Dentro de `0x408d3b` (`/tmp/R57_hs1.log`):

1. `0x46659c` ×2 (SwiffHost) → segue com o servidor dedicado;
2. lê `GSIsServer` no SettingsManager (`[0x1174d94]`) → verdadeiro, continua;
3. monta a chave `Key{ name="Game", dest=&0x116e390, id1=0x1d4c0, id2=0x1d8aa, flags=2 }`
   (`sub_004065fc` 0x4065fc só copia os 4 campos para +0x1c..+0x28) e entrega ao **FileManager**
   `[0x11df160]` (obj `0x1003edc0`, vt `0xe78eb4`): `vt+0x40` = `0x8606df` → `vt+0x30` (carrega por
   id) e `vt+0x24` (`0x8602dd`) → **falha** e formata **"Unknown ID %d"** (`0xe786cc`/`0xe7899c`);
4. `[0x116e390]` fica **0** (`ENGDBG=1` confirma no início do laço e o fluxo não muda) e a checagem
   `0x408f3e: mov ecx,[0x116e390]; mov eax,[ecx]; call [eax+0x14]` **desreferencia NULL** (o fault
   handler do runtime engole, `al=0`) → `0x408f4d: xor al,al` → **`0x408d3b` devolve false** →
   `hostServer` devolve **0** e nenhum `Levels/seaside_skirmish/*.zip` é aberto.

(Os `"0 sec "` ×6 do R56 são só o formatador `%d sec ` de um bitfield, como já medido.)

## 6. Sondas novas (todas por env, desligadas por padrão)

| knob | o que faz |
|---|---|
| `RCREAL`/`RCREAL_F`/`RCREAL_AT` | chama o **executor real** `0x80d9e1` com `this=[0x112fe80]`, as duas strings no layout do runtime (`bfh_str_build`) e os 8 args; loga `eax` + `out` + o nome em `+0x8e8` |
| `RCEXEC`/`RCEXEC_ARGS`/`RCEXEC_AT` | chama `[0x11d99d0]->vt+0x18` (FileManager) — **descartado** como executor (§4) |
| `CMDMAP=<n>` | despeja o registry `0x117657c` (95 nomes, `admin.runlevel` = índice **4**) e as árvores de `Console+0x2f0` |
| `ENGDBG` | singletons `0x116e390/0x11df15c/0x11df160/0x11df164/0x1174d94` + vtable |
| `HOSTDBG` | wrapper de `hostServer 0x40a615` (objcopy `sub_0040a615 -> _lifted`): level/mode + `eax` de retorno |
| `MSDBG2` | ctor de `basic_istringstream` e `getline` (texto, cursor, eof, buffer) |

## 7. Medições de apoio

* Registry `0x117657c`: `+4=0x10004ae0 +8=0x10005544 +0xc=0x10005a4c` → **95** elementos de 0x1c;
  `REG[4] = "admin.runlevel"` (ordenado: `admin.runnextlevel`, `admin.currentlevel`,
  `admin.nextlevel`, `admin.runlevel`...). `+0x14/+0x18 = 0` → não há segundo container paralelo.
* `Console 0x11dbd10`: `+0x8b8 = 0` (escopo 0), mapas de `+0x2f0` **vazios** neste ponto, `+0x908 =
  0x004067a3` (filtro de linha), `+0x8fc` é o `_Mysize` do nome em `+0x8e8` (por isso o gate
  `cmp [esi+0x8fc],0` = "nome vazio → só ecoa").
* `[0x112fe80] = 0x11dbd10` (estático); `[0x11d99d0] = 0x1005dcb0` (heap, FileManager);
  `[0x11df15c]=0x1003f0e0 vt 0xe76394`, `[0x11df160]=0x1003edc0 vt 0xe78eb4`,
  `[0x11df164]=0x10044080 vt 0xe7a6b4`, `[0x1174d94]=0x1174a20` (SettingsManager, sem vtable).

## 8. Baseline preservado (mesma rodada, sem sonda)

`/tmp/R57_baseline.log`: `guest exit(0)`, **0** SIGSEGV, **0** `[missing]`, **21 430 284** import
calls, 35 linhas `SettingsManager.`, 367 `vsprintf_s`, os cinco singletons criados — igual ao R56.

## 9. Próximo passo (o que ficou medido)

1. **Onde os 95 nomes ganham handler**: o registry guarda só `std::string` (push_back em
   `sub_0048c314`, chamado em série a partir de ~`0x4956a0`); não há ponteiro de função ao lado.
   O handler tem de estar numa tabela paralela — procurar quem consome o *índice* devolvido por
   `0x493988` (só `0x4947ba` o chama hoje, e ele descarta o índice) ou a `Console::addCommand`
   que registra (nome, função) em outro container.
2. **Ou destravar o asset**: descobrir por que o FileManager não tem `id 0x1d4c0` ("Game") — o
   cliente carrega esse manifesto de `Ingame.mep`/`Menu/*.mep` ou da resposta "nucleus" do backend;
   com o asset presente, `0x408d3b` segue para `GSPort=18567` e o `server.zip` de
   `mods/bfheroes/Levels/seaside_skirmish/` passa a ser aberto.
3. **Não repetir**: tratar `0x4947ba` como executor; `RCEXEC` no `[0x11d99d0]` (é o FileManager e
   grava arquivo); forçar `[0x112fe80]` sem o `\n` final no comando (o `getline` descarta a linha —
   corrigido, mas o `\n` continua sendo o formato certo).
