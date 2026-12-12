Worker de engenharia (PT-BR). Continue /root/bfh-work/out/17-bottleship-report.md (leia inteiro e a skill bottleship-bfh). Estado: bfheroes.exe no BottleShip chega ao menu principal (login real via HLE winhttp + Magma local), ~4–5 fps; PLAY NOW! não responde ao clique porque fica na HUD do navegador embutido (EasyWeb/CEF): hover funciona, clique não chega, sem WM_ACTIVATE/WM_SETFOCUS em hwnd 65537.

Objetivo: entrar num mapa e medir fps.
1. Corrigir a entrega de clique/foco à HUD EasyWeb no HLE (mensagens WM_LBUTTONDOWN/UP, WM_MOUSEACTIVATE, WM_ACTIVATE, SetFocus, captura; compare com o que o Boxedwine/Wine fazia — no Boxedwine o PLAY NOW funcionou). Alternativa válida: acionar o evento do botão pelo próprio caminho do jogo (callback JS/Flash da HUD → função do exe), achado por REA/strings.
2. Com PLAY NOW, seguir pnow/Start no FESL local e o host in-process do tutorial (gpm_tut, Seaside Skirmish) como no relatório 12 §11.
3. Medir fps no mapa (20 s) e controle WASD/mouse por métrica de pixels.
Regras: não tocar produção; disco: não ultrapasse 3 GB a mais (11 GB livres; o executor para abaixo de 8 GB); um Chromium por vez; exe só dentro do runtime wasm.
Atualize o relatório 17 com a seção "PLAY NOW". Última linha exatamente BS-MAPA-<fps> se o herói estiver no mapa; senão BS-MENU e o bloqueio exato.
