## 13. Partida — sessão 5: o mapa carrega e o herói é controlável no navegador

**Status: o tutorial do BFH roda no navegador, dentro do emulador, sem servidor de partida.** O herói carrega em `seaside_skirmish` com HUD completo, anda com WASD, gira a câmera com o mouse e atira. Medido: **1,17 fps parado** e **1,37 fps em movimento** (frames compostos pelo Chromium).

### 13.1 O que destravou: `+autoLogin` / `+soldierName`

A sessão anterior parava na tela "Choose hero" e dependia de cliques numa UI Flash a ~2 fps. O binário tem um caminho de **login automático** que dispensa a UI:

```
0x953dd8  "Enabling AutoLogin - account:'%s', pass:<%d characters>, soldier:%s"
0x923ccc  "AutoLogin"        0x9261c8 "autoLogin"        0x92fdc0 "setAutoLoginTimeout"
0x95312c  "AutoLogin: last login attempt failed with error code %d"
```

A tabela de parâmetros montada pelo próprio cliente (`0x929cc8..0x929d70`) lista ` +multi 1`, ` +modPath `, ` +joinServer `, ` +eaAccountName `, ` +soldierName ` — exatamente os argumentos que o launcher usava em 2010. Bastou:

```
args=+sessionId 1 +autoLogin 1 +soldierName POCHero
```

Efeito: o cliente faz `Hello → NuLogin → NuGetPersonas → NuLoginPersona(POCHero)` sozinho (FESL 02:32:38 → 02:40:15 no run medido) e entra no jogo **sem nenhum clique no Flash**. Isso elimina o gargalo de interação que a §10.4 descrevia.

### 13.2 O tutorial é hospedado pelo próprio cliente (não precisa de game server)

Correção importante ao §9.4: `+hostServer` na linha de comando é de fato ignorado, **mas o engine tem o seu próprio caminho de hospedagem** e ele funciona quando o jogador é novo. O log do guest prova o carregamento do nível e dos arquivos de servidor do mod:

```
ImportError: No module named default                 <- sv.adminScript "default" (ServerSettings.con)
Traceback (most recent call last):
  File "mods/bfheroes/python\game\gamemodes\gpm_tut.py", line 5, in ?
    import gpm_cq
  File "mods/bfheroes/python\game\gamemodes\gpm_cq.py", line 13, in ?
    from game.scoringCommon import addScore, CAPTURE, SCORE_CP_CAPTURE, SCORE_CP_DEFEND
  File "mods/bfheroes/python\game\scoringCommon.py", line 7, in ?
    from bf2.stats.constants import *
  File "python\bf2\stats\constants.py", line 3, in ?
    import string
ImportError: No module named string
```

Três fatos decorrem disso, todos medidos:

1. o engine leu `mods/bfheroes/Settings/ServerSettings.con` (o `sv.adminScript "default"` só existe lá) e o gamemode `gpm_tut` da maplist — é a **máquina de servidor embutida no cliente** (`GSLoadLevel`, `StartServer`, `GameManagerSettings: m_gameListenPort = %i` estão em `.rdata`);
2. **nenhuma** mensagem de matchmaking precedeu o carregamento: o `fesl-server.log` não tem `pnow/Start` neste run e o `theater.log` não teve tráfego novo — não há servidor de partida envolvido;
3. o Python 2.7 embutido do guest está **sem a stdlib** (`string`, `default` ausentes no filesystem montado), então o módulo de pontuação do gamemode falha ao importar. O nível carrega e o jogo roda mesmo assim — o que quebra é a lógica de score/tarefas do tutorial.

Strings que confirmam o sistema de tutorial no cliente (não é UI de menu, é módulo de jogo):

```
0x9c4c00  .../Game/Tutorial/ModuleTutorialSystem.cpp
0x9d13d8  "Changed tutorial status from %d to %d"
0x9d15f0  "Tutorial map finished."
0x9d2338  "Tutorial status: %d"
0x94e1bc  TutorialNodeShow / TutorialTaskImageShow1..3 / TutorialRunningAwayShow  (campos do SWF)
```

Sequência real no FESL quando o mapa sobe (host clock):

```
03:08:03 RX acct/NuLookupUserInfo {'userInfo.0.userName': 'Current'}
03:12:36 RX rank/GetStats  keys: aw6000 c_hrc c_kit c_skc c_team ct elo games level m0c0 mid0 mid1 mid2 ppt prs xp
03:12:36 RX rank/GetStats  keys: cdm edm                     <- estatísticas de dano da partida
```

Ou seja: o cliente abriu o jogo local e foi buscar o perfil do soldado nas mesmas estatísticas que o menu usa. O `c_eqp` que o menu grava (`UpdateStats`) é o loadout que o engine aplica no spawn.

### 13.3 O herói é controlável (verificado quadro a quadro)

| Ação | Comando enviado | Verificação |
|---|---|---|
| Andar para frente | `W` por 12 s | 93,8% dos pixels mudaram entre `s6-walk-before.png` e `s6-walk-after.png`; o herói saiu do caminho de terra e ficou de frente para uma encosta |
| Andar + strafe | `W` 6 s + `D` 3 s | 92,5% de pixels diferentes (`s6-w0` → `s6-w1`) |
| Continuar andando | `W` 6 s | 88,4% de pixels diferentes (`s6-w1` → `s6-w2`); cenário novo: árvore grande à direita, estrada de terra e construções ao fundo |
| Olhar em volta | 25 eventos `mouseMoved` (+12 px cada) | a estrada/árvore que estavam à direita passaram para a esquerda (`s6-look0` → `s6-look1`): a câmera girou |
| Atirar | clique esquerdo no canvas | munição **30 → 28** no HUD |
| HUD | — | vida **110**, slots **1..0** com ícone de arma, mira central, retrato no canto superior esquerdo |

O primeiro frame no mapa traz a instrução do próprio tutorial — **"Move the Mouse (default) to Look Around."** — com o ícone de tutorial no canto superior esquerdo (`s5c-map3.png`, `s6-live1.png`).

### 13.4 Desempenho no mapa (medido com `Page.startScreencast`)

| Cenário | Janela | Frames | **fps** | Intervalo mediano | Mín / Máx |
|---|---|---|---|---|---|
| Mapa parado | 15,32 s | 18 | **1,17** | 969,5 ms | 38,8 / 1573,7 ms |
| Mapa andando (`W` 14 s) | 16,01 s | 22 | **1,37** | 896,0 ms | 22,0 / 1845,2 ms |

Contexto do mesmo instante: JIT **~230–260 MIPS** em jogo (contra 450–600 no menu), com picos de **1086 MIPS** durante o carregamento do nível (o `.zip` do mapa traz 24,5 MB de geometria/texturas). O gargalo continua sendo o emulador: um quadro do mapa custa ~0,9–1,0 s de JIT.
