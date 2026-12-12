Worker de engenharia (PT-BR). Continue a POC de /root/bfh-work/out/12-poc-report.md (leia inteiro; o menu principal já funciona no Boxedwine com backend local FESL/Theater/Magma — evidência run21-stable-30min.png).

Objetivo: do menu, PLAY NOW (ou Play Tutorial) até carregar um mapa e controlar o herói no navegador.
1. Tutorial primeiro: ver se "Play Tutorial" roda localmente sem servidor de partida (bfheroes-offline indica modo Tutorial via game/mods/bfheroes/Settings/maplist.con). Se carregar um mapa jogável, capture print e fps.
2. Partida: o jogo precisa de servidor de jogo. (a) Procure no bfheroes.exe (REA/strings/Ghidra) por modo servidor/listen (+dedicated, +host, server.exe, gameServer) e teste dentro do emulador. (b) Se não houver, procure na internet/archive.org pelos arquivos de servidor de 2010 ("the1domo", "BFHeroes server files", gameserver.exe) e registre a fonte; baixe só em /root/bfh-originals/<nome>/ com hashes; nunca execute fora do emulador.
3. Implemente no Theater local o fluxo de matchmaking (GetGameList/EnterGame/etc.) que leva o cliente ao servidor.
4. Mantenha o herói equipado (roupa/arma padrão via entitlements/Magma) se for simples.
Regras: não tocar produção; disco máx 6 GB; um Chromium por vez; nunca rodar exe fora do emulador.

Acrescente a seção "Partida" ao relatório 12. Última linha exatamente POC-PARTIDA se o herói andou num mapa no navegador; POC-TUTORIAL se só o tutorial rodou; senão POC-MENU e o próximo bloqueio.
