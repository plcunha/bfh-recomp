Worker de engenharia (PT-BR). Objetivo do dono: rodar o Battlefield Heroes ORIGINAL no navegador, como https://nfsu2.xyz fez com Need for Speed Underground 2.

O que já se sabe do nfsu2.xyz (estudo em /root/bfh-work/nfsu2-study): eles servem um `game.wasm` (código do jogo compilado para WebAssembly), renderizam com WebGPU, exigem SharedArrayBuffer/cross-origin isolation, e os ARQUIVOS do jogo vêm da cópia do jogador ("Your copy of the game"). Ou seja: código original recompilado + camada própria de vídeo/áudio/input + multiplayer por cima.

Material: /root/bfh-originals/archive-org/BFHeroes.zip (cliente 1.42 completo, 393 arquivos; imutável) e /root/bfh-originals/archive-org/exe/bfheroes.exe. Extraia para /root/bfh-work/poc/game (limite 2 GB). Engenharia reversa prévia: /root/bfh-work/out/03-rea-report.md. Ghidra em /root/ghidra_12.1.4_PUBLIC, MCP REA disponível.

Tarefa — prova de conceito, em duas trilhas, nesta ordem:
A) Caminho rápido: emulador Win32 em WebAssembly (avalie Boxedwine primeiro; alternativas: v86 + Windows não são aceitáveis por licença, prefira Boxedwine/Wine). Monte o build web, sirva localmente (127.0.0.1) com headers COOP/COEP, carregue bfheroes.exe com seus DLLs e leve-o o mais longe possível: processo inicia, janela D3D9 criada, menu principal. Use os parâmetros conhecidos de launch offline (ex.: `+sessionId`, `+magma 0`, `+punkbuster 0`) e, se precisar de backend, aponte para um FESL/Theater/Magma local mínimo (há referências em github.com/GrzybDev/OpenFESL e HeroesAwaken/GoFesl — leia, não copie sem licença compatível; OpenFESL é AGPL).
B) Viabilidade do caminho nfsu2: estime recompilação estática do exe para wasm (tamanho do .text, importações Win32/D3D9 usadas, dice_py.dll/Python embutido, RendDX9.dll). Liste quais APIs precisariam de shim e se existe ferramenta reutilizável.

Regras: nunca execute o exe nativamente nem com Wine no host — só dentro do emulador wasm no Chromium headless. Não toque produção. Disco máx 6 GB; uma sessão Chromium por vez.

Entregue /root/bfh-work/out/12-poc-report.md com: o estágio máximo alcançado e evidência (log do emulador, screenshot em /root/bfh-work/poc/evidence/), bloqueios exatos, desempenho medido (fps/tempo de boot), e recomendação com estimativa para chegar a jogável. Última linha: POC-MENU se o menu principal apareceu no navegador, POC-PARCIAL se o exe rodou mas não chegou ao menu, POC-BLOQUEADA caso contrário.
