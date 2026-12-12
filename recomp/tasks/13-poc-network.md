Worker de engenharia (PT-BR). Continue a POC de /root/bfh-work/out/12-poc-report.md (leia inteiro, incl. §2.2 receita e §2.5 bloqueio). Estado: bfheroes.exe roda no Boxedwine JIT no Chromium e desenha a tela do menu, mas mostra "Unable to connect [1001]"; FESL local já respondeu NuLookupUserInfo (evidência em /root/bfh-work/poc/evidence/run10-screen.png e fesl-server.log).

Tarefa: remover o bloqueio de rede e chegar ao menu principal utilizável.
1. Subir o network gateway do Boxedwine (project/emscripten/network-gateway.mjs, WS :8001) e lançar com network=true.
2. Completar o backend mínimo local (127.0.0.1): FESL (cliente 18270), Theater (18275), Magma HTTP(S), até o jogo passar do erro 1001 e mostrar a seleção de herói/menu.
3. Medir fps no menu.
Regras: nunca rodar o exe fora do emulador; não tocar produção; disco máx 6 GB; um Chromium por vez. Evidência em /root/bfh-work/poc/evidence/ (screenshots abertos e descritos).

Atualize /root/bfh-work/out/12-poc-report.md acrescentando a seção "Rede". Última linha exatamente POC-MENU se o menu/seleção de herói apareceu sem diálogo de erro; senão POC-PARCIAL com o próximo bloqueio.
