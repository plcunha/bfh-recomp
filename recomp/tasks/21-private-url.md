Worker de engenharia (PT-BR). Publique o protótipo BottleShip do BFH (relatório /root/bfh-work/out/17-bottleship-report.md — leia §3, §4 e a seção PLAY NOW; código em /root/bfh-work/bottleship, jogo em /root/bfh-work/bottleship-games) numa URL PRIVADA para o dono abrir no Chrome do Mac dele e medir fps com GPU real.

Requisitos:
- URL: https://pls.software/bfh-poc-<SLUG>/ onde SLUG/usuário/senha estão em /root/bfh-work/poc-private.env (não imprima a senha em logs/relatórios).
- Traefik (rede existente do container traefik; veja os labels do container bfh-pls-software como modelo): router com PathPrefix do slug, stripPrefix, middleware basicAuth (gere o hash htpasswd/bcrypt) e headers COOP same-origin + COEP require-corp (ou credentialless) e CORP same-origin. Não altere routers/containers existentes (bfh, bfh-authority, portfolio, plfy, traefik).
- Sirva um BUILD de produção estático (vite build, base relativa) num container nginx:alpine novo `bfh-poc` com mem_limit 256m, cpus 0.5, restart unless-stopped; arquivos do jogo também atrás do mesmo basicAuth.
- Rede do jogo: o HLE winhttp e os sockets FESL/Theater/Magma hoje apontam para 127.0.0.1/10.9.9.9 na VPS. No navegador do Mac, roteie tudo para o backend local da VPS através da mesma origem (WebSocket/HTTP relay em /bfh-poc-<SLUG>/relay atrás do basicAuth) — reutilize o relay/backend que o BottleShip usa hoje; não exponha portas novas na internet.
- Uma página inicial simples com instruções: abrir em Chrome desktop, aceleração de hardware ligada, contador de fps visível (o overlay do BottleShip serve).
- Teste do lado da VPS: curl sem senha → 401; com senha → 200 nos assets e headers COOP/COEP presentes; um Chromium headless (nice 19, um só) carrega a página e chega ao menu do jogo pela URL pública.
Regras: CPU com nice 19; não tocar produção do BFH 0.21.1; disco máx +2 GB.
Entregue /root/bfh-work/out/21-private-url.md (sem a senha). Última linha exatamente PRIVADA-OK <url> se o menu abriu pela URL pública; senão PRIVADA-PENDENTE e o motivo.
