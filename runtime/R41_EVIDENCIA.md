# R41 — card t_f8aa0482: o servidor dedicado sobe, o cliente não pede jogo (e por quê)

**GATE NÃO CUMPRIDO, com os três itens medidos um por um** — e com **uma correção de premissa que
muda o card**: o cliente **não** recebe `EGAM` nenhum. O `GDAT`/`EGAM` que aparece no `fesl.log` é o
**próprio `fesl_flowcheck.py`**, que manda os dois de propósito (`fesl_flowcheck.py:163-171`). O
cliente de verdade nunca manda `GLST`, `GDAT` nem `EGAM` — medido de novo nesta rodada, com o
Theater autenticado (18:06:55). Ou seja: não existia "cliente recebendo EGAM e ninguém escutando";
existe **cliente que nunca chega a pedir um jogo**.

Mesmo assim o card rendeu o que ele pedia no fim: **o nome exato de cada estágio onde a partida
local para**, mais **três correções reais no runtime** que hoje deixam o servidor dedicado rodar a
sessão inteira de backend.

## 0. O gate, como escrito no card

```
cd /root/bfh-work/poc/game && GLDUMP=200,600,1200,1800 GLDUMPDIR=/tmp/match DSET=1 \
  nice -n 19 timeout 240 /tmp/bfh-crt ./bfheroes.exe > /tmp/MATCH.log 2>&1
```
`/tmp/bfh-crt` md5 `65c200257c47920ddbdefb93c9f6cd7a` (ver §5), rodada 18:17:31 → 18:21:31, **4740
presents a 19,7 fps**, **0 SIGSEGV**, `[missing]` **2** (os dois de baseline), `[COM] invalid` **0**,
**0 ocorrências de 18567** no log inteiro (o único destino é o FESL 18270).

| item do PASS | medido | veredito |
|---|---|---|
| (a) `ss -tlnp` com **18567** | nada escuta em 18567 (TCP nem UDP) em nenhum instante da rodada | **FAIL** |
| (b) `/tmp/MATCH2.log` com o cliente **conectando** em 18567 | zero `[net] connect` para 18567; os únicos sockets são o FESL 18270 e o SSDP 239.255.255.250:1900 | **FAIL** |
| (c) PNG com **geometria de mapa** | `frame_0200` (50160 cores) = tela título Flash; `frame_0600` (97764) = front end com o painel; `frame_1200`/`frame_1800` (**1747**) = menu com a linha `POCHero / 0` | **FAIL** |

O mesmo comando, rodado duas vezes, termina em estados diferentes por timing de login: na primeira
rodada (18:11:50) os frames 1200/1800 saíram no diálogo `Error` / `POC Hero` / `OK` (**4044** cores);
com a receita de clique do R40 o cliente chega ao painel **VIP INVITATION** (**11301** cores, só o
retrato + `NO`). Nenhum desses é mapa: os de 50160/97764 são arte 2D do Flash (conferido pixel a
pixel) e os demais são UI. O critério de "nº de cores" sozinho **não** separa mapa de front end — o
front end chega a **97764** cores por causa da arte promocional; o que distingue mapa é geometria 3D
(céu/terreno/personagem), que **não** aparece em nenhum frame.

## 1. O servidor dedicado: sobe, autentica e roda a sessão de backend

`+dedicated 1` é a chave (o option id 3 do parser do `BF2Engine`), e o `+sessionId` continua
obrigatório (sem ele o cliente cai no `MessageBox` "not started properly"). Faltava **um segundo
argumento**: `+soldierName <nome>` — é ele que faz o servidor passar do "Dedicated servers must
provide a valid EA account and soldier to log into".

```
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero'
```

| cmdline | o que acontece |
|---|---|
| `+dedicated 1` (sem soldier) | `AllocConsole`, banner completo do engine, abre TLS no 18270, **fecha o socket no mesmo segundo** e faz `exit(0)` — 4.142.212 chamadas de import (~3 s) |
| `+dedicated 1 +soldierName POCHero` | **sessão FESL inteira + Theater autenticado**, 19.573.040 chamadas, ~28 s, 0 SIGSEGV, `[missing]` 0 |

Diálogo medido (log do próprio guest, 18:11:37 → 18:11:39):

```
->N req fsys {TXN=Hello, clientType=client-noreg, …}
->N req acct {TXN=NuLogin, encryptedInfo=POC-TOKEN-0001, macAddr=$34e8d4b69ad3}
->N req acct {TXN=NuGetPersonas}      -> personas.0=POCHero
->N req acct {TXN=NuLoginPersona, name=POCHero}   -> lkey=POC-PLKEY-0001-1
->N req rank {TXN=GetStats, keys=[c_ltm c_slm c_tut]}
->N req acct {TXN=NuLookupUserInfo, userName=POCHero}
->N CONN 0x40000000 {PROT=2, PROD=bfwest-pc, VERS="1.42.217478.0 ", …}
<-N CONN {TIME=1795381899, activityTimeoutSecs=3600, PROT=2, TID=1}
->N USER 0x40000000 {LKEY=POC-PLKEY-0001-1, SKU=125170, TID=2}   <- ticket da persona
<-N USER {NAME=POCHero, CID=1, TID=2}
GM: GameManager listening on port 36463
```

Ou seja: **o servidor dedicado é o mesmo `BFHeroes.exe` e ele funciona até aqui** — usa os tickets
que o PoC já emite, não inventei credencial nenhuma. Ele **não** abre a 18567 porque **nunca chama
`hostServer`**: medido com `GTRACE=0x40a615,0x40acff` — o wrapper foi instalado (`[gt] tracing
0040a615` / `0040acff`) e teve **zero entradas** na rodada inteira:

```
14:[gt] tracing 0040a615      <- BF2Engine::hostServer(map, gamemode)
15:[gt] tracing 0040acff      <- bf2Engine.tutorialStart ("seaside_skirmish","gpm_tut")
$ grep -c '^\[gt\] .*>'  → 0      (nunca chamado)
```

O que ele não faz, e por quê: §2.

## 2. O muro do servidor: o bootstrap do gamemode é Python (dice_py.dll), que não está liftado

No fim da sessão, a thread de trabalho morre e o engine desliga (`Goodbye GOODBYE_CLIENT_NORMAL` →
`exit(0)`). Medido com um handler novo de `_purecall` (win32.c):

```
[purecall] from 0x00867c24 this/ecx=0x10bd1df8 vtable=0x00e799a0
[purecall] class = ".?AVThread@hfe@dice@@"
[thread] end tid=109 (returned, eax=0x00000000)
```

`0x00867c1b` é o trampolim de thread do engine (`mov ecx,[esp+4]; mov eax,[ecx]; call *4(eax)`), e o
objeto é um `dice::hfe::Thread` **com a vtable da base** — `Thread::run()` é virtual puro. Ou seja: a
thread nasce com o objeto cuja vtable derivada nunca foi instalada, porque **quem a constrói é a
camada de script**.

A prova direta de que a camada é Python, e da versão, está na instrumentação `dice_py` desta rodada:

```
[dice_py] Py_Initialize                (no string arg)
[dice_py] PyRun_SimpleString           arg="import sys
sys.path = [ 'pylib-2.3.4.zip', 'python' , 'mods/bfheroes/python' , 'admin' ]"
[dice_py] Py_InitModule4               arg="host"
[dice_py] PyString_FromString          arg="Object"
[dice_py] PyDict_New / PyClass_New     (no string arg)
[dice_py] PyImport_ImportModule        arg=""      <- vem de um PyObject que o stub devolveu 0
[dice_py] PyErr_Print                  (no string arg)
```

Consequências medidas/exatas:

* O gamemode do tutorial é **`mods/bfheroes/python/game/gamemodes/gpm_tut.py`**; a lógica de jogo é
  `python/bf2/GameLogic.py`, `ObjectManager.py`, `PlayerManager.py`, `Missions.py`. Tudo Python 2.3.4.
* O engine embute o **CPython 2.3.4** em `dice_py.dll` (11 imports do exe, todos batendo em
  `UNIMPLEMENTED` antes desta rodada) e o bootstrap aponta para um **`pylib-2.3.4.zip`** que
  **não existe nesta instalação** (`find / -name 'pylib-2.3.4.zip'` → nada) nem um diretório
  `admin/` (o `sv.adminScript "default"` de `ServerSettings.con`). Esta é a distribuição do
  **cliente**; o pacote do servidor dedicado é que traz a stdlib e o `admin/`.
* Por isso `hostServer("seaside_skirmish","gpm_tut")` nunca é alcançado: quem o chama é o caminho de
  script, e o caminho de C++ que existe (`sub_0040acff`, o `bf2Engine.tutorialStart`) só é chamado
  pelo **dispatcher de comandos de console** (`sub_0040a615` = `hostServer`, casos em `0x41038f` /
  `0x410610` da tabela de `jmp *0x410a77(,%eax,4)`), que por sua vez só roda com o front end vivo.

## 3. O muro do cliente: ele autentica, entra no "lobby" e nunca pede a lista de servidores

Rodada de controle (18:06, binário novo, mesma receita de clique do R40
`BFH_MOUSE="900:move:900,222;905:click:900,222;1000:click:900,222"`, 180 s):

```
18:06:55 RX theater CONN {PROT=2, PROD=bfwest-pc, VERS="1.42.217478.0 ", …}
18:06:55 RX theater USER {LKEY=POC-PLKEY-0001-1, SKU=125170, TID=2}
18:06:55   theater USER lkey=match …  -> TX USER {'NAME': 'POCHero', 'CID': '1'}
```
e **mais nada**: nenhum `GLST`, nenhum `GDAT`, nenhum `EGAM` (grep no recorte novo do `fesl.log`).
Saúde: 3300 presents, 19,3 fps, 0 SIGSEGV, `[missing]` 2 (baseline), `[COM] invalid` 0.

Os estados de tela medidos (md5/cores do PNG 1280x720):

| cores | quando | o que é |
|---|---|---|
| 50160 | frame 200 | tela título Flash (logo BATTLEFIELD heroes + soldado + tanque) |
| 97764 | frame 600 | front end com painel bege vazio |
| 1747/1749 | frames 1000-1400 | menu com a linha `POCHero / 0` |
| 11301 | frames 1800-2600 | **diálogo modal**: retrato grande do herói + a única opção desenhada, `NO` |
| 4044 | frame 1200/1800 (sem clique) | diálogo `Error` / `POC Hero` / `OK` |

O `[ui-space]` continua dizendo o que o R40 já tinha achado: **`raw x=[-1.0 20479.5]`, isto é 16x
1280** — a camada de UI do Flash desenha num espaço 16x maior que a tela. É por isso que o modal só
tem o `NO` desenhado (o resto cai fora da tela) e por que 176 hovers + cliques + teclado não mudam
um pixel: o alvo do hit-test não está onde o botão aparece.

## 4. As três correções que ficaram (todas verificadas nesta rodada)
1. **`basic_streambuf::sputc/sputn`, `_Lock`/`_Unlock`, `flush`, `_Osfx`, `uncaught_exception`**
   (`msvcp_str.c`, antes do gate de nomes). O banner do servidor dedicado é escrito **byte a byte**
   por um `operator<<(ostream&,const char*)` *inline do próprio exe*, e o "padding" usa o campo
   `width()` do objeto de stream falso do HLE — que era lixo. Medido: **1,8 milhão de `sputc` em
   15 s**, `eip` do guest preso em `0x00402fc6`, `ebx=0x05a634ef` (≈95 M iterações de padding).
   Respondendo `EOF` (-1), como um streambuf cheio faz, o `operator<<` marca `badbit` e sai no
   primeiro byte. Efeito: o servidor dedicado passou de "trava no banner" para **19,5 M chamadas e
   sessão de backend completa**.
2. **Dois alvos de lift que faltavam** (`missing_targets.txt`): `0x008b9950` (`mov ecx,[ecx+0x1e8];
   test; je; jmp 0x8b9929; xor al,al; ret`, de `0x0066ef75`) e `0x008f97b8` (`xor eax,eax; push esi;
   mov esi,ecx; clear +0x0c/+0x14; ret`, de `0x008c8df3`). Eram os **únicos dois** de uma rodada
   inteira de `MISSFILE`; com eles o boot do dedicado fica com `[missing]` **0**.
3. **`dice_py` + `_purecall` instrumentados** (`win32.c`): os nomes e a versão do Python (§2) e a
   classe do objeto que morre por chamada virtual pura (§2) saem no log em vez de virar "exit(0) sem
   causa". Também `EXITBT=1` (backtrace de quem chamou `exit`) — que é como se descobre que o
   `exit(0)` do dedicado é o `WinMain` retornando.

Residual medido no mesmo log, **não** consertado (é o próximo buraco de vtable, não bloqueia a
sessão): uma chamada virtual em objeto NULL logo depois do `AllocConsole` —

```
[UNRESOLVED INDIRECT CALL] target=0x00000000  return=0x00477569
  [nullobj] virtual call on a NULL object: this=00000000 … this call CANNOT be balanced
  [ 0] +0x0000  return 0x00477569   (sub_0047752a + 0x3f)
```


Item 2 do card (**EGAM com a porta real**): o PoC agora lê `BFH_GAME_PORT` (default **18567**, o
`sv.serverPort` de `mods/bfheroes/Settings/ServerSettings.con`, que é a fonte da verdade) em vez de
um literal cravado, e loga a porta que devolveu. Backend reiniciado (`systemctl restart
bfh-poc-backend`), 18270/18275 de pé e `fesl_flowcheck.py` **PASS** 20/20 depois da mudança.

## 5. Knobs, binário e artefatos

```
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +dedicated 1 +soldierName POCHero'  # servidor
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1'  BFH_MOUSE="900:move:900,222;905:click:900,222;1000:click:900,222"  # cliente
MISSFILE=<arquivo>   lista completa de alvos ausentes do lift (um "<alvo> <topo>" por linha)
SSDBG=1              loga os ctors de stringstream
EXITBT=1             backtrace de guest no exit()
BFH_GAME_PORT=<n>    porta que o EGAM devolve (default 18567)
```
`/tmp/bfh-crt` = `/tmp/bfh-f3d` (build incremental `build_f3d.sh`). Dois md5 nesta rodada, em
`R41_binario.md5`: **`65c200257c47920ddbdefb93c9f6cd7a`** é o binário do gate (§0); o **final**
(`0e473a9a995a9fcf24590f17c8292b89`) já tem o `KICK_TUTORIAL` e o conserto do POST do
`hx_transfer` (§6). Backup do binário do R40 em `/tmp/bfh-crt.r40`.

Artefatos: `R41_frame_error.png` (estado final de uma rodada do gate: diálogo `Error`/`POC Hero`/`OK`),
`R41_frame_vip.png` (painel `VIP INVITATION`, o estado com o Theater autenticado e a receita de clique),
`R41_frame_menu.png` (menu `POCHero / 0`, o estado final da rodada limpa do gate),
`R41_dedicado.log` (recorte do log do servidor dedicado: banner, FESL, Theater, dice_py, purecall),
`R41_kick_addendum.log` (o `KICK_TUTORIAL`: POST 200, tutorialStart retornando, front end desmontado,
HUD ingame), `R41_binario.md5`.

## 6. Depois do laudo: o cliente **começa** o jogo (KICK_TUTORIAL) e onde ele para agora

O que faltava não era o servidor: era **o cliente nunca pedir o jogo**. Então a segunda metade desta
rodada fez o cliente pedir. Duas peças:

**(a) O corpo do POST no `hx_transfer` (bug real do HLE).** O `WinHttpSendRequest` do guest guardava
o corpo dentro do bloco de *headers*, e o pedido saía como `…Content-Length: 41\r\n<corpo>\r\n` —
**sem a linha em branco** que separa headers de corpo. O servidor Magma local não conseguia ler o
pedido e o cliente via `POST 127.0.0.1:443 -> empty response after 0 reads` +
`WinHttpSendRequest … -> FALSE`, girando no laço de polling do WinHttp (30 s por tentativa,
`Sleep(10)` entre polls — foi onde o cliente ficou preso antes de qualquer `present`). Conserto:
`hx_obj.body/body_len` separados e a linha em branco escrita antes do corpo. Medido depois:
```
[http] POST 127.0.0.1:443 -> 200, 54 body bytes "<relationship ><status >ACTIVE</status></relationship>"
[http] WinHttpSendRequestrequest=0x57485403 headers=0 body=41 -> TRUE
```

**(b) `KICK_TUTORIAL=<frame>` (`main.c` + `win32_ext.c`).** O engine tem UM caminho para a partida
local: `BF2Engine::tutorialStart` (0x0040acff) → `hostServer("seaside_skirmish","gpm_tut")`. Ele só
era alcançável pelo dispatcher de console do front end (`jmp *0x410a77(,%eax,4)`, casos `0x41038f` /
`0x410610`), que o Flash nunca aciona. `bfh_kick_tutorial()` chama a **mesma função**, uma vez, do
**pump de mensagens** (`PeekMessage`, onde o comando de um clique seria processado — *não* de dentro
do `Present`, que derrubou o renderer), com `this` = o singleton do engine **0x0115ca84** (medido em
0x00401cde: `mov %eax,0x115ca84` logo depois de `new 0x130` + ctor 0x0040ad60, que grava a vftable
`0x00d2b0fc`).

Medido (`KICK_TUTORIAL=700`, 18:38 e 18:45):
```
[kick] firing tutorialStart at frame 700
[kick] tutorialStart fn=0x5f13af540e15 engine=0x1003eb70
[kick] tutorialStart returned eax=0x1004a800          <- antes desta rodada: NUNCA retornava
```
e, no caminho: `Portrait0..15`, `swiffplayer.dll: DllMain(PROCESS_DETACH)` + `deinitDll` (**o front
end foi desmontado**), `Meme: Loading: Menu/InGame|TopLayer|Global` e os recursos de HUD
`Ingame/Scoreboard/Optionbar/option_active0.tga`, `AUTO_RULES_CONQUEST_MESSAGE_1..8`. Ou seja: **o
cliente sai do menu e entra no estado de jogo**.

Onde ele para **agora**: depois de `tutorialStart` retornar, o engine salva `Usersettings.con`, e o
`present` para no frame 700. Amostras de `gdb` (5 em 10 s, todas iguais): `guest eip=0x00862ab2`
(dentro de `sub_00862aa6`), host `bt`:
```
#0 sub_00860ccf  #1 sub_00862aa6  #2 sub_00860609  #3 sub_00860797
#4 sub_00863b82  #5 sub_0040ab4a  #6 sub_00416574  #7 ..sub_008ae4ff (WinMain)
```
Um **spin de guest** (sem import no meio) dentro de `sub_00860ccf`, e **nenhum arquivo de level
aberto** (`Levels/seaside_skirmish/...` não aparece; os únicos misses são
`std_archive.md5`, benignos). Ou seja: o `hostServer` aceitou o pedido, o front end saiu, o HUD
ingame foi carregado, e a **carga do nível não começou** — a thread/estado de script que ela espera é
o que morre em `_purecall` (§2). Este é o novo ponto de partida do card do `dice_py`.

Artefato: `R41_kick_addendum.log` (recorte com o `[kick]`, o POST 200, o `deinitDll` e o HUD ingame).

## 7. Os estágios, com nome (o que o card pediu)

1. **"Servidor dedicado sobe e autentica"** — FEITO. `+dedicated 1 +soldierName X` → FESL + Theater
   CONN/USER + GameManager. Este card fecha esse estágio.
2. **"Bootstrap de script do servidor (dice_py / CPython 2.3.4)"** — **O MURO ATUAL do servidor.**
   Sem ele o engine nunca chama `hostServer`, logo **nunca abre a 18567**. Precisa: (a) lift de
   `dice_py.dll` (Py_Initialize/PyRun_SimpleString/Py_InitModule4/PyImport_ImportModule/PyClass_New/
   PyObject_Call…), (b) a stdlib `pylib-2.3.4.zip` + `admin/` da distribuição **do servidor
   dedicado** (não existem nesta instalação). Sem (b), liftar (a) não basta.
3. **"Front end: o modal `NO` / a lista de servidores"** — muro do cliente, **agora contornável**: ele
   autentica e para num painel cuja única opção desenhada é `NO`, num espaço de UI **16x** maior que a
   tela (`[ui-space] raw x max = 20479.5`), e nunca manda `GLST`/`GDAT`/`EGAM`. Com `KICK_TUTORIAL`
   (§6) o cliente **sai do front end e começa o jogo** sem depender dessa UI — o conserto do painel
   deixa de ser bloqueio da partida local e vira card de UI (card `t_5c6fa424`).
4. **"Entrar no mapa"** — **o muro atual**, agora um passo adiante: `tutorialStart` roda e retorna,
   front end desmontado, HUD ingame carregado, e o engine faz um spin de guest em `sub_00860ccf`
   (de `sub_00862aa6`) antes de abrir qualquer arquivo de `Levels/seaside_skirmish`. Depende do
   estágio 2 (a thread de script que morre em `_purecall`).
