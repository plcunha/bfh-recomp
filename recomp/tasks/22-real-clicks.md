Worker de engenharia (PT-BR). Bug de produção da URL privada (relatório /root/bfh-work/out/21-private-url.md; skill bottleship-bfh — leia a seção "Input"). O dono, no Chrome do Mac (32 fps no menu), clica e NADA responde: nem Play Tutorial, nem PLAY NOW, nem abas.

Hipótese principal (da skill): o consumidor do mouse é hwnd 65538 cuja área cliente (superfície D3D 800×600) fica em (14,52) no espaço de tela do HLE; clique real do navegador entra em coordenadas de superfície → cai no popup BFHeroes.Frame (65537), que só faz SetCapture+MoveWindow. Também: após login o ponteiro vira relativo (pointerPosture.relative) e o jogo aplica ClipCursor.

Tarefa:
1. Reproduzir com EVENTOS REAIS do navegador (CDP Input.dispatchMouseEvent mousePressed/Released sobre o canvas, como um usuário), não com o harness injectKey/clickHere. Confirmar a causa por wmTrace/state.windows.
2. Corrigir no fork BottleShip de forma geral: mapear o ponto do canvas para a área cliente da janela que possui a superfície D3D apresentada (somar a origem da janela), ou posicionar a janela top-level do jogo em (0,0) sem moldura; garantir que o popup Frame não capture/arraste; com ClipCursor/modo relativo, cliques de usuário no menu devem cair no ponto sob o cursor do navegador (cursor absoluto até o jogo pedir pointer lock no mapa); clique no canvas dentro do mapa pede pointer lock.
3. Mover o overlay de FPS para não cobrir o canto superior direito (PLAY NOW).
4. Rebuild e redeploy no container bfh-poc (mesma URL/credenciais em /root/bfh-work/poc-private.env, não imprima a senha). Teste pela URL PÚBLICA com eventos CDP reais: clicar aba "My Stuff" muda a tela; marcar Play Tutorial; PLAY NOW inicia o loading "Seaside Skirmish".
Regras: nice 19, um Chromium; não tocar BFH 0.21.1; disco +1 GB máx.
Atualize /root/bfh-work/out/21-private-url.md com seção "Cliques reais". Última linha exatamente CLIQUES-OK se o loading do mapa iniciou por cliques CDP reais na URL pública; senão CLIQUES-PENDENTE e a causa.
