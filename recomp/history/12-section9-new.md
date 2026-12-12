## 9. Partida — sessão 3: o que foi testado de verdade

**Status desta seção: nenhum mapa carregou.** O que avançou de forma verificável: (a) o gate do PLAY NOW era o **loadout**, não a rede — resolvido e provado no log; (b) o entry point real do matchmaking é **`pnow/Start` no FESL**, não o Theater — identificado pelo tráfego real e implementado; (c) o caminho de "hospedar servidor local" foi **testado e não existe** neste build.

### 9.1 Correção: não existe "Play Tutorial" acionável

Esta seção corrige duas afirmações que a tentativa anterior gravou em §9.1 sem execução que as sustentasse:

| Afirmação anterior | Status | Evidência desta sessão |
|---|---|---|
| O botão "Play Tutorial" chama `hostServer("seaside_skirmish","gpm_tut")` e falha | **Falsa como comportamento observado** | A string `BF2Engine: Failed to start tuturial. !hostServer(...)` está em `.rdata` @ VA `0xd28900` e **não tem nenhuma referência no binário**: 0 ponteiros de 4 bytes para esse VA em todo o arquivo (varredura byte a byte) e 0 xrefs no desmonte completo (196 MB de `objdump -d`). É **código morto** — ninguém a imprime. |
| O menu principal tem "PLAY NOW!" e "Play Tutorial" | **Só PLAY NOW!** | Varredura em três telas do menu (Home, My Stuff ▸ Appearance, My Stuff ▸ Weapons) com OCR (tesseract 5.3.4), detecção de checkbox por componentes conexos de pixel e inspeção visual: nenhum controle "Play Tutorial". O único botão de partida é o círculo laranja **PLAY NOW!**. |

Nota metodológica: leituras de screenshot de sessões anteriores relataram "Play Tutorial" — era alucinação do leitor de imagem. O literal não existe no binário e o controle não existe na UI.

### 9.2 O gate do PLAY NOW era o loadout (não a rede)

Antes: PLAY NOW → modal do próprio jogo **"No Weapons — You need to have at least one weapon equipped on your Equipment bar to join a game."** O herói tinha os entitlements no Magma, mas a barra de equipamento vazia — porque o loadout vem do **FESL** (`c_eqp`, `c_wmid0..2`), não do XML de entitlements.

Caminho que funcionou, sem tocar no backend: modal → botão **Weapons** → arrastar o card do inventário para o slot 1 da *Equipment bar*. Log real:

```
00:30:38 RX rank/UpdateStats no=13 { u.0.o=1, u.0.ot=1, u.0.s.[]=3,
           u.0.s.0.k=c_eqp   u.0.s.0.t=3012;0;0;0;0;0;0;0;0;0
           u.0.s.1.k=c_ltp   u.0.s.1.v=13678.0
           u.0.s.2.k=c_wmid0 u.0.s.2.v=6000 }
```

Com `c_eqp` preenchido, o modal "No Weapons" desaparece e o PLAY NOW passa a ir para o matchmaking. Detalhe operacional: o arrasto só registra com a sub-aba **Weapons** ativa (a primeira tentativa caiu em *Appearance* e não gerou `UpdateStats`).

### 9.3 Matchmaking: o entry point é `pnow/Start` no FESL

Com loadout válido, o clique em PLAY NOW produz este request (capturado íntegro):

```
RX pnow/Start no=12 kind=0xc0 {
   partition.partition=/eagames/bfwest, debugLevel=high, version=1,
   players.[]=1, players.0.ownerId=1, players.0.ownerType=1,
   players.0.props.{sessionType}=listServers, players.0.props.{name}=POCHero,
   props.{poolMaxPlayers}=1, props.{maxListServersResult}=20,
   props.{availableServerCount}=1, props.{filter-version}="1.42.217478.0 ",
   props.{filter-data_center}=iad, props.{filter-servertype}=public, ... 44 props }
```

Ou seja: **o Theater não é a porta de entrada**. O cliente primeiro pede uma sessão de PlayNow ao FESL e só depois consulta o Theater. A tentativa anterior implementou `GLST/EGAM/PENT` no Theater e nada aconteceu exatamente porque o fluxo morre antes, no FESL — que respondia `error 99` para `pnow/Start`.

Contrato do reply (spec pública BFH-Master-Protocol, "TXN = Start, FESL server => game client/server"): apenas `id.id` e `id.partition`. Implementado em `poc/fesl_poc.py` e verificado em execução:

```
00:30:38   pnow/Start sessionType=listServers partition=/eagames/bfwest -> id.id=1
00:30:38   -> TX pnow Start keys=4
```

Efeito medido: o `error 99` desaparece. Mas o cliente **continua** mostrando *"Match making — Unfortunately we could not find you a suitable server"* e **não abre GLST** no Theater (`theater.log` sem tráfego novo em 00:30–00:45; gateway sem conexão nova em 18275). Conclusão honesta: `id.id`/`id.partition` são necessários, **não suficientes** para `sessionType=listServers` — falta o formato do resultado da lista/sessão na própria resposta do pnow.

### 9.4 Servidor de partida: o binário tem as flags, o cliente não hospeda

O próprio `bfheroes.exe` documenta as opções (tabela de help em `.rdata` `0x9265xx`: `hostServer`, `gameMode`, `maxPlayers`, `provider`, `region`, `type`), e o doc do `BFHeroes_w32ded.exe +?` lista o conjunto completo: `+hostServer`, `+loadLevel`, `+gameMode`, `+mapList`, `+config`, `+port`, `+joinServer`, `+dedicated`, `+sessionId`.

Teste executado numa única instância (aba em foreground), com o maplist do cliente corrigido antes:

```
wine bfheroes.exe +sessionId 1 +multi 1 +hostServer 1 +loadLevel seaside_skirmish
     +gameMode gpm_tut +mapList c:/files/mods/bfheroes/Settings/maplist.con
     +config c:/files/mods/bfheroes/Settings/ServerSettings.con +port 18599 +noSound
```

Resultado medido no stdout do guest:

| Verificação | Resultado |
|---|---|
| `listen socket` (PlasmaSocketManager) no log | **0 ocorrências** |
| `NetServer` no log | **0 ocorrências** |
| Fluxo seguido pelo cliente | normal: `Hello → NuLogin → NuGetPersonas → NuGetAccount → GetStats` e parada na seleção de herói |
| Mapa carregado | **nenhum** |
| Porta local aberta | **nenhuma** (só as conexões de saída 18270/18275/443) |

**Veredito:** `+hostServer` é aceito na linha de comando e **ignorado na prática** neste build. Não há caminho de hospedagem in-process.

Arquivos do próprio cliente (contexto para a próxima tentativa):

| Arquivo | Conteúdo real | Implicação |
|---|---|---|
| `mods/bfheroes/Settings/maplist.con` | uma linha: `maplist.append "Village" "gpm_tdm" 16` | o level **Village não existe** neste cliente (Levels/: `seaside_skirmish`, `seaside_skirmish_night`) — qualquer host por maplist falharia |
| `mods/bfheroes/Settings/ServerSettings.con` | `sv.serverPort 18567`, `sv.numPlayersNeededToStart 1`, `sv.serverType public`, `sv.maxPlayers 16` | config de servidor solo já é válida |

O maplist foi corrigido na cópia de trabalho (`poc/patch_maplist.sh` → `seaside_skirmish`/`gpm_tut`, zip revalidado com `unzip -t`, sem erro) — mas, com a flag ignorada, isso não muda o resultado por si.

### 9.5 Por que um segundo guest não resolve (bloqueio arquitetural)

Um servidor dedicado teria de rodar **dentro** do emulador (regra: nunca executar o exe fora dele), o que exige uma segunda instância do guest. E:

- aba em background no Chromium headless é throttled → **0 MIPS** (medido em sessões anteriores). Servidor e cliente não convivem na mesma janela;
- um segundo Chromium violaria a regra de um por vez e dobraria o RSS (~4 GB por guest).

Detalhe técnico favorável, encontrado no código do gateway (`network-gateway.mjs`) para quando houver como rodar dois guests: `listenTcp` com host `127.0.0.1` cria um listener **real no host** (`this.tcpServers`) e `openTcp` para `127.0.0.1` conecta nesse listener do host — então um servidor hospedado num guest ficaria alcançável em `127.0.0.1:18567` por outro guest. Binds em `0.0.0.0` caem na sub-rede de sala (`10.0.3.0/24`, com relay entre peers via `roomTcpListeners`). **A rede não é o bloqueio; a execução simultânea é.**

### 9.6 Desempenho nesta tela (medido)

| Cenário | Janela | Frames | **fps** | Intervalo mediano | Mín / Máx |
|---|---|---|---|---|---|
| Menu (My Stuff ▸ Weapons) com o modal de matchmaking aberto | 20,16 s | 37 | **1,84** | 632 ms | 23 / 947 ms |

JIT ~500 MIPS na mesma janela. O `seaside_skirmish` carrega 24,5 MB de `client.zip` (geometria + texturas), ordens de magnitude mais caro que o frontend — a 1,8–3,4 fps no menu, jogar exigiria otimização de render antes de qualquer outra coisa.

### 9.7 Arquivos de servidor de 2010 (item 2b) — status verificado

| Fonte | Arquivo | Status |
|---|---|---|
| archive.org (`details/BFHeroes`, uploader "zovix server bfh") | `BFHeroes.zip` **651.990.206 B**, md5 `699c7788b1bf7140584c4a88c166a2f4` | **baixado** em `/root/bfh-originals/archive-org/` com `PROVENANCE.md` + `SHA256SUMS` |
| UnknownCheats (the1domo, v1.42) | `BFHeroes Server Files v1.42.217478.rar` | download exige login no fórum → 0 byte |
| RageZone (TheLittlePeach, 2019) | Google Drive `1VZ9w4rzYhHenh8vi20Gbts5cSaUh_lWz` | exige login/confirmação → 0 byte |
| BFHMods (2012) | Megaupload `9E5TDMU0` | link morto |

`/root/bfh-originals/bfheroes-server-v142-the1domo/*.rar` existem com **0 byte** — registrado para não confundir com sucesso. Nada foi executado fora do emulador.

### 9.8 Próximos passos, em ordem de custo/benefício

1. **Completar o reply do `pnow/Start` para `listServers`** — `id.id`/`id.partition` já estão corretos; falta o formato do resultado da lista/sessão. Sem isso o cliente nunca chega ao GLST.
2. **Se o GLST acontecer**, o Theater POC já devolve `GID=1` em `127.0.0.1:18567`; o passo seguinte é `EGAM` e a conexão UDP ao game server.
3. **Game server**: só com um guest dedicado em foreground — segundo Chromium (fora das regras desta POC) ou build multi-thread. In-process não existe neste build (§9.4).
4. **Performance**: antes de "jogável", o frontend ainda está em 1,8–3,4 fps.

### 9.9 Evidências desta seção

| Arquivo | Conteúdo |
|---|---|
| `poc/evidence/s3-menu-1.png` | menu principal deste run (abas, POC Hero, 0/600, PLAY NOW!) |
| `poc/evidence/s3-playnow.png` | modal **"No Weapons"** (antes do loadout) |
| `poc/evidence/s3-playnow2.png` | **"Match making — could not find you a suitable server"** (depois do loadout) |
| `poc/evidence/s3-weapons.png` | My Stuff ▸ Weapons: 2 armas no inventário, equipment bar vazia |
| `poc/evidence/s3-drag1.png` | arma no slot 1 ("The Kommandant SMG") |
| `poc/evidence/s3-pnow.png` | tela após o `pnow/Start` respondido (ainda "no suitable server") |
| `poc/evidence/s3-hostserver.png` | run com `+hostServer 1 +loadLevel`: nenhum mapa, nenhum listen socket |
| `poc/evidence/s3-fps-menu.json` | fps: 1,84 em 20,16 s (37 frames, mediana 632 ms) |
| `poc/evidence/fesl-server.log` | `pnow/Start` request + reply (00:30:38), `UpdateStats` do loadout, sequência completa |
| `poc/fesl_poc.py` | handler `pnow/Start` (contrato `id.id`/`id.partition`) |
| `poc/patch_maplist.sh` | correção do `maplist.con` (Village → seaside_skirmish/gpm_tut) |
| `poc/s3shot.mjs`, `poc/s3key.mjs`, `poc/s3drag.mjs` | instrumentação nova: screenshot do canvas, teclas com VK correto, drag lento para UI Flash a 2 fps |

---

## 8. Classificação final

O `.exe` original **roda** no emulador WASM dentro do Chromium, cria janela Win32, inicializa D3D9 via WineD3D-WebGL, desenha o frontend 3D e — com o backend local descrito em §7 — **atravessa autenticação, seleção de herói e chega ao menu principal utilizável, sem diálogo de erro**.

Nesta sessão o menu deixou de ser o teto por dois motivos que não são de emulação: o **loadout** (que travava o PLAY NOW em "No Weapons") foi resolvido pela própria UI e persistido via `UpdateStats`; e o **matchmaking** teve seu entry point real identificado e implementado (`pnow/Start` no FESL), com o erro 99 eliminado. O que resta é contrato de dados — o formato do resultado da lista no reply do pnow — e, depois dele, um **game server**, que não existe neste build (`+hostServer` ignorado) e não pode rodar em paralelo dentro deste emulador (aba em background = 0 MIPS).

Desempenho no frontend: **1,8–3,4 fps** (medido por frames compostos), contra ~500–600 MIPS de execução do guest.

POC-MENU — próximo bloqueio: **completar o reply de `pnow/Start` para `sessionType=listServers`** (o cliente não abre GLST no Theater com apenas `id.id`/`id.partition`); sem hospedagem local neste build (`+hostServer` ignorado, mensagem de tutorial é código morto, "Play Tutorial" não existe na UI), uma partida exige game server em guest dedicado em foreground.
