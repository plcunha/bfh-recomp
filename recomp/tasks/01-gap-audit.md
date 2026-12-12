Você é um worker de engenharia (PT-BR). Tarefa SOMENTE LEITURA: não edite nada fora de /root/bfh-work/out/.

Contexto: /root/bfh-recovery (git, v0.19.2) é a reconstrução browser (Three.js) de Battlefield Heroes servida em https://pls.software/bfh/ , com multiplayer via container bfh-authority (servidor em /root/pool/projects/bfh-browser/server). Docs de estado: /root/pool/projects/bfh-browser/{GATES.md,FULL_VERSION.md,README.md,MULTIPLAYER.md}, /root/bfh-recovery/{RECOVERY.md,STATUS.json}, /root/bfh-recovery-ops/VERIFIED-0.19.2.json. Dados originais do jogo: /root/bfh_assets/RisingHUB/game/mods/bfheroes (zips .con/.py/meshes). Cliente original: dentro de /root/gaem/RisingHUB_1.2.2.0.zip (NÃO extraia; disco tem ~9GB livres). Ghidra em /opt/ghidra_12.1.4_PUBLIC e MCP REA disponível.

Objetivo final do dono: o jogo original jogável no navegador, com multiplayer, igual era antigamente.

Entregue /root/bfh-work/out/01-plan.md contendo:
1. Tabela de lacunas vs jogo original (modos, veículos, habilidades por classe, armas/loadout, progressão/loja, HUD/menus, áudio, efeitos/shaders, bots, netcode), cada uma com evidência (arquivo:linha) do estado atual.
2. Fases ordenadas por valor visível ao jogador / custo, cada fase com: escopo, arquivos a tocar, fonte original a usar (arquivo dentro dos zips ou função do exe), critério de aceite observável e teste.
3. Riscos (disco, CPU da VPS, licença de assets).
Seja factual; marque inferências como tal. Termine com a linha DONE.
