# BFHeroes — inventário e evidência local de fontes originais
Escopo: pacote comunitário RisingHUB 1.2.2.0 e cópias locais de assets. “Original” aqui significa conteúdo encontrado nesse pacote, não autenticação de release oficial EA/DICE. Não houve execução do cliente, DLLs, scripts do jogo, REA ou Ghidra. Nenhum ZIP foi extraído. A leitura de entradas pequenas ocorreu em memória; para ZIPs internos STORED foi usada uma janela seekable sobre o arquivo externo (cabeçalho local + offset), sem carregar o ZIP inteiro. Escritas desta pesquisa foram limitadas a `/root/bfh-work/out/`.
Leitura estática demonstra nomes, definições, parâmetros e fluxo de código; NÃO demonstra que esses recursos funcionam no cliente instalado nem que já estão implementados no remake browser. Binários, backend e comportamento efetivo não foram exercitados. Código Python encontrado usa sintaxe Python 2 e APIs nativas `host`; não é código diretamente executável no navegador.

## Conclusões factuais para o plano
1. **O material de lógica não está restrito aos ZIPs locais já descompactados.** Há 22 ZIPs locais, mas o pacote externo contém 122 ZIPs internos, incluindo todos os `*_server.zip`, `Objects/Items_{client,server}.zip`, `Shaders_client.zip`, scripts de modos e APIs `python/bf2`. Os índices dos 22 ZIPs locais coincidem com os correspondentes externos em tuplas nome/tamanho/CRC32; não foi feito teste de integridade completo de todos os payloads.
2. **Modos:** foram encontrados 10 scripts em `mods/bfheroes/python/game/gamemodes/` (`gpm_cdm`, `gpm_coop`, `gpm_cq`, `gpm_ctf`, `gpm_hoth`, `gpm_msg`, `gpm_sl`, `gpm_sp`, `gpm_tdm`, `gpm_tut`). Os 45 ZIPs de mapa servidor têm caminhos de modo: TDM em 44, HOTH em 36, tutorial em 14, CTF em 4, SL em 2, CDM em 1. Isto é inventário, não garantia de modo operacional. TDM lido inicializa control points via `gpm_cq`, mantém tickets e desconta mortes com multiplicador da equipe atacante; `updateTicketLoss()` nele retorna imediatamente. HOTH lido bloqueia captura contestada e atualiza contadores somente após spawn de ambos os times. Não substituir isso por regras genéricas de conquest sem portar o fluxo real.
3. **Classes:** `GameLogicInit.con` habilita três kits masculinos por equipe, com linhas femininas comentadas. Os arquivos britânicos configuram HP/run speed Commando **80/5.5**, Soldier **110/4.5**, Gunner **150/3.8**; `SoldierSprintSpeed` é 6.3 nas três amostras. Valores são configurações, não medidas em runtime. Kits referenciam IDs de habilidades; os comportamentos são parametrizados em `Weapons_server.zip/Abilities/...`. Stealth, HealArea e Increase_Run_Speed têm componentes e parâmetros concretos, não apenas ícones.
4. **Armas/loadout:** há arquivos completos de `GenericFireArm` e `GenericProjectile` em `.con`, além de modelos geométricos sem tuning (a Thompson visual é exemplo). A SMG default britânica define 300 rpm, carregador 30, reload 2, velocity 500 e faixas de dano; não deduzir combate a partir do nome do mesh nem usar o campo resumido de XML como dano físico. `DefaultCustomization.xml` contém equipamentos por equipe/kit; `Weapons.xml`, `Abilities.xml`, `Boosters.xml` contêm catálogo/metadados; `WeaponsDB.py` mapeia IDs/templates para estatísticas. **Domínios de IDs diferentes:** `Abilities.xml` diz faction 1=british/2=germans; `GameLogicInit.con` usa team 1=National/2=British.
5. **Veículos:** `.con/.tweak` do Willys definem física móvel, motor, torque e networkable; Sherman define GroundPhysicsNodeInfo/turreta/arma; Spitfire e Sikorsky possuem entradas/controles e parâmetros próprios. HP nas amostras: Willys 120, Sherman 180, Spitfire 190, Sikorsky 190. Sua presença não demonstra que helicóptero ou barco seja usado por algum mapa específico. O gameplay TDM de village instancia spawners de jipes e vários SpawnPoints; alguns nomes/aliases de templates são legados e precisam de resolução antes de importar.
6. **Progressão/loja:** `rank.py` recebe PlayerXP, consulta limites nativos `host.pers_getRankExperience`, concede VP via parâmetro `lvlvp` e 1 hero point em rank par; contém FIXME sobre múltiplos níveis. `RankSettings.con` descreve prestígio, não uma tabela XP completa. O HUD cria um **WebView** para loja e registra ads/IDs. Não foi localizado nem demonstrado um serviço de compra/carteira/catálogo de preços autoritativo no backend; não prometer a loja persistente só por existir arte/UI.
7. **HUD/menus:** há scripts `hudBuilder` com posições/tamanhos/variáveis e texturas. `Menu_server.zip` contém `External/FlashMenu/mainMenu_west.dfm` e `endOfRound_west.dfm`, mas cabeçalhos são binários/opacos nas pequenas leituras. `Menu_client.zip` não contém `.swf`/ActionScript: a listagem mostra principalmente DDS/PNG/TGA e 3 HTM de anúncios. Não chamar isso de fonte Flash legível ou menu pronto para web.
8. **Áudio:** 1.184 entradas em `Sound_client.zip` (inclui diretórios); WAV/OGG de efeitos, vozes e música. HealArea e Stealth apontam para WAVs existentes. Headers de duas amostras confirmam RIFF/WAVE PCM mono 44.100 Hz, 16 bits, sem reproduzir áudio.
9. **Shaders:** 114 entradas `.fx/.mfx` em `Shaders_client.zip`; amostras `RaShaderBMOutline.fx`, `RaShaderBMActiveCammo.fx` e `TerrainShader.fx` têm bytes não textuais após leitura ZIP normal, prefixo `23 5b 07 02 63 67 02 58`. Não foram recuperadas fórmulas HLSL/GLSL legíveis nem certificado o algoritmo de codificação. O nome “Outline” não prova o efeito visual final nem portabilidade automática para WebGL.
10. **Bots/netcode:** `AIDefault.ai` define autospawn 1/maxBots 16/skill 0.4; **`AIDefaultMultiplayer.ai` define autospawn 0/maxBots 0**. Não há fundamento para dizer bots multiplayer habilitados. Não foram encontrados caminhos de AI/navmesh nas listagens dos três mapas inspecionados (lake, seaside_skirmish, royal_rumble); isto não prova ausência de toda navegação. `Networkables.con` e BandwidthOptimizationSettings expõem categorias de prediction e tuning; `GameLogic.py` encaminha para `host.sgl_*`. Isso não recupera o protocolo de pacotes, serialização, autoridade, reconciliação, lag compensation nem a implementação do motor.
11. **Licenças:** há avisos/licenças de bibliotecas Python (GPLv2 OU PSF no robotparser; CNRI Python 1.6 em sre; permissiva em tarfile; “BSD-ish” em compiler/transformer; termos Secret Labs em xmlrpclib). São de componentes específicos, não autorização global de assets BFH. Não foi localizado arquivo de licença/EULA de jogo pelo nome no pacote examinado; as imagens `copyright*.png` foram apenas inventariadas, não interpretadas. README de HUD/fontes é documentação, não licença de redistribuição.

## Implicações de engenharia — recomendações, não fatos de implementação
- Priorizar um corte vertical: **um mapa + gpm_tdm + duas facções + três classes + armamento base**. Portar explicitamente captura/tickets/spawn/dano conforme fontes; escrever testes de estado antes de acrescentar outros modos.
- Construir parser de `.con/.tweak` com `include`, `run`, seleção de template ativo, comentários `rem/beginrem`, componentes e aliases; preservar proveniência por arquivo:linha. Um scanner de números sem contexto pode capturar material legado/comentado e gerar tuning falso.
- Separar pipeline de recursos visuais (`*_client`) e dados/configuração (`*_server`), seguindo os mounts de ClientArchives/ServerArchives. Importar pequenos lotes por mapa/kit, não extrair o cliente inteiro; `Items_client.zip` sozinho expande para ~1,87 GB.
- Implementar o backend browser e protocolo multiplayer como trabalho próprio: contratos `host.*` indicam pontos de integração, não fornecem implementação reutilizável do motor. Validar com dois navegadores reais, autoridade no servidor e persistência independentemente do inventário.
- Recriar HUD usando os scripts como especificação de layout; shaders e DFM exigem investigação de formato adicional ou reimplementação visual. Tratar compras/progressão persistente como subsistema separado, com testes de transação, e não como desbloqueio de um PNG.
- Confirmar permissões de distribuição por componente antes de publicar um pacote de assets; licenças Python não cobrem EA/DICE/RisingHUB.

## Inventário do ZIP externo
Arquivo: `/root/gaem/RisingHUB_1.2.2.0.zip`.

- Tamanho em disco: **2,177,428,123 bytes** (2.0279 GiB).
- Entradas: **532**, incluindo diretórios.
- Soma dos tamanhos descomprimidos das entradas externas: **2,235,779,916 bytes**.
- Soma dos payloads comprimidos: **2,177,311,439 bytes**.
- Economia de compressão dos payloads externos: **2.615%**; overhead ZIP: 116,684 bytes.
- Métodos: {'0': 249, '8': 283} (`0=STORED`, `8=DEFLATE`). Todos os 122 ZIPs internos usam STORED no ZIP externo. Suas entradas próprias podem usar DEFLATE; portanto a soma externa não representa o total final dos recursos descompactados.
- Índice completo de 532 entradas externas + 53.629 internas, com nome/tamanho/método/CRC32 interno: `original-inventory.json`. Não foi verificada a integridade integral de arquivos grandes.
| ZIP interno (caminho relativo a `RisingHUB/game/mods/bfheroes/`, salvo pylib) | Bytes ZIP | Entradas | Bytes expandidos internos |
|---|---:|---:|---:|
| `Common_client.zip` | 8933039 | 119 | 33158302 |
| `Common_server.zip` | 43678 | 38 | 671694 |
| `Fonts_client.zip` | 11433279 | 625 | 142941007 |
| `Fonts_server.zip` | 37263 | 125 | 31357 |
| `Levels/belfry/client.zip` | 3105010 | 38 | 12424070 |
| `Levels/belfry/server.zip` | 31674 | 27 | 769246 |
| `Levels/city/client.zip` | 7313620 | 65 | 33455400 |
| `Levels/city/server.zip` | 130231 | 28 | 766883 |
| `Levels/city2/client.zip` | 14656277 | 140 | 138748928 |
| `Levels/city2/server.zip` | 333258 | 30 | 1959628 |
| `Levels/city_night/client.zip` | 6011134 | 66 | 56216995 |
| `Levels/city_night/server.zip` | 130257 | 25 | 773035 |
| `Levels/dependant_day/client.zip` | 26507485 | 169 | 109909949 |
| `Levels/dependant_day/server.zip` | 394640 | 40 | 2145044 |
| `Levels/dependant_day_night/client.zip` | 17807326 | 64 | 67162671 |
| `Levels/dependant_day_night/server.zip` | 392968 | 32 | 2131805 |
| `Levels/draks_treasure/client.zip` | 14696077 | 160 | 58952363 |
| `Levels/draks_treasure/server.zip` | 103342 | 37 | 5863570 |
| `Levels/event_hub/client.zip` | 22337816 | 153 | 75347721 |
| `Levels/event_hub/server.zip` | 434464 | 38 | 1834244 |
| `Levels/fork/client.zip` | 9411820 | 79 | 54456663 |
| `Levels/fork/server.zip` | 209764 | 32 | 925198 |
| `Levels/greenscreen/client.zip` | 1138656 | 33 | 10815961 |
| `Levels/greenscreen/server.zip` | 11150 | 28 | 754969 |
| `Levels/heat/client.zip` | 16157789 | 76 | 55069556 |
| `Levels/heat/server.zip` | 236659 | 38 | 1011329 |
| `Levels/heat_doom/client.zip` | 29213526 | 93 | 108028270 |
| `Levels/heat_doom/server.zip` | 31765 | 26 | 198390 |
| `Levels/heat_night/client.zip` | 8374689 | 47 | 113639185 |
| `Levels/heat_night/server.zip` | 26803 | 20 | 166502 |
| `Levels/heat_snow/client.zip` | 5146276 | 27 | 30208661 |
| `Levels/heat_snow/server.zip` | 30505 | 28 | 317960 |
| `Levels/lake/client.zip` | 24169112 | 168 | 141076429 |
| `Levels/lake/server.zip` | 306566 | 38 | 1678907 |
| `Levels/lake_night/client.zip` | 5240852 | 10 | 14653773 |
| `Levels/lake_night/server.zip` | 33722 | 20 | 235780 |
| `Levels/lake_snow/client.zip` | 6388689 | 8 | 17164128 |
| `Levels/lake_snow/server.zip` | 33672 | 25 | 745723 |
| `Levels/lunar/client.zip` | 39595850 | 437 | 161654857 |
| `Levels/lunar/server.zip` | 782453 | 34 | 3882257 |
| `Levels/mayhem/client.zip` | 14677288 | 114 | 66861832 |
| `Levels/mayhem/server.zip` | 171930 | 33 | 2035476 |
| `Levels/pirateland/client.zip` | 3335393 | 53 | 14002774 |
| `Levels/pirateland/server.zip` | 856761 | 80 | 51811477 |
| `Levels/rail/client.zip` | 34063628 | 100 | 139827082 |
| `Levels/rail/server.zip` | 146167 | 27 | 3005154 |
| `Levels/river/client.zip` | 20022527 | 132 | 89173313 |
| `Levels/river/server.zip` | 214075 | 38 | 2050152 |
| `Levels/river_night/client.zip` | 13434205 | 45 | 120096561 |
| `Levels/river_night/server.zip` | 32982 | 22 | 219469 |
| `Levels/rockets/client.zip` | 24911028 | 213 | 192752305 |
| `Levels/rockets/server.zip` | 251692 | 34 | 6411746 |
| `Levels/royal_rumble/client.zip` | 75412196 | 87 | 75398166 |
| `Levels/royal_rumble/server.zip` | 576148 | 39 | 613756 |
| `Levels/royal_rumble_day/client.zip` | 74404416 | 87 | 74390386 |
| `Levels/royal_rumble_day/server.zip` | 573916 | 39 | 587496 |
| `Levels/royal_rumble_snow/client.zip` | 63610232 | 46 | 63602694 |
| `Levels/royal_rumble_snow/server.zip` | 176494 | 31 | 191886 |
| `Levels/ruin/client.zip` | 13543927 | 59 | 45347083 |
| `Levels/ruin/server.zip` | 175447 | 40 | 1007878 |
| `Levels/ruin_day/client.zip` | 14768400 | 75 | 59053657 |
| `Levels/ruin_day/server.zip` | 171533 | 37 | 988985 |
| `Levels/ruin_snow/client.zip` | 10534052 | 37 | 35680177 |
| `Levels/ruin_snow/server.zip` | 20945 | 17 | 116404 |
| `Levels/seaside_skirmish/client.zip` | 22337976 | 153 | 75363744 |
| `Levels/seaside_skirmish/server.zip` | 436369 | 36 | 1833524 |
| `Levels/seaside_skirmish_night/client.zip` | 7054117 | 12 | 16566962 |
| `Levels/seaside_skirmish_night/server.zip` | 44258 | 19 | 280203 |
| `Levels/shipwreck/client.zip` | 8115484 | 48 | 31375399 |
| `Levels/shipwreck/server.zip` | 43494 | 28 | 788790 |
| `Levels/smack2/client.zip` | 14169901 | 73 | 49832721 |
| `Levels/smack2/server.zip` | 100946 | 34 | 627486 |
| `Levels/smack2_doom/client.zip` | 38334158 | 179 | 115955384 |
| `Levels/smack2_doom/server.zip` | 33703 | 24 | 230141 |
| `Levels/smack2_night/client.zip` | 2365311 | 12 | 7434567 |
| `Levels/smack2_night/server.zip` | 29442 | 18 | 193380 |
| `Levels/smack2_snow/client.zip` | 13435507 | 41 | 45670261 |
| `Levels/smack2_snow/server.zip` | 26569 | 20 | 162593 |
| `Levels/village/client.zip` | 18060493 | 57 | 55030587 |
| `Levels/village/server.zip` | 87768 | 33 | 613617 |
| `Levels/village_doom/client.zip` | 26074281 | 62 | 71696349 |
| `Levels/village_doom/server.zip` | 32025 | 27 | 198300 |
| `Levels/village_night/client.zip` | 6098891 | 30 | 57285539 |
| `Levels/village_night/server.zip` | 26622 | 21 | 165785 |
| `Levels/village_snow/client.zip` | 16590544 | 33 | 65127338 |
| `Levels/village_snow/server.zip` | 34723 | 26 | 340099 |
| `Levels/wicked_wake/client.zip` | 13578615 | 117 | 62589881 |
| `Levels/wicked_wake/server.zip` | 222100 | 33 | 2023428 |
| `Levels/woodlands/client.zip` | 23743611 | 132 | 86667610 |
| `Levels/woodlands/server.zip` | 372380 | 33 | 2135288 |
| `Levels/woodlands_doom/client.zip` | 49100886 | 105 | 142041724 |
| `Levels/woodlands_doom/server.zip` | 51728 | 28 | 876083 |
| `Levels/woodlands_snow/client.zip` | 11230768 | 34 | 73231775 |
| `Levels/woodlands_snow/server.zip` | 51338 | 28 | 870347 |
| `Menu_client.zip` | 82564462 | 6834 | 176978182 |
| `Menu_server.zip` | 971558 | 69 | 2251354 |
| `Objects/Common_client.zip` | 468075 | 26 | 1236743 |
| `Objects/Common_server.zip` | 119353 | 87 | 162026 |
| `Objects/Effects_client.zip` | 5105991 | 294 | 18775269 |
| `Objects/Effects_server.zip` | 1459774 | 1274 | 5699222 |
| `Objects/Items_client.zip` | 439827772 | 12906 | 1873402207 |
| `Objects/Items_server.zip` | 3788771 | 11040 | 9078453 |
| `Objects/Kits_client.zip` | 827770 | 2 | 1655203 |
| `Objects/Kits_server.zip` | 19001 | 29 | 140279 |
| `Objects/Roads_client.zip` | 1332614 | 18 | 3150885 |
| `Objects/Roads_server.zip` | 5331 | 18 | 6641 |
| `Objects/Soldiers_client.zip` | 766992 | 4 | 1759795 |
| `Objects/Soldiers_server.zip` | 19943451 | 3060 | 28689832 |
| `Objects/StaticObjects_client.zip` | 289988025 | 1775 | 723559006 |
| `Objects/StaticObjects_server.zip` | 37931199 | 2624 | 88285671 |
| `Objects/Vegitation_client.zip` | 5799275 | 80 | 12377755 |
| `Objects/Vegitation_server.zip` | 214430 | 116 | 356729 |
| `Objects/Vehicles_client.zip` | 9610740 | 172 | 20539162 |
| `Objects/Vehicles_server.zip` | 1357156 | 169 | 3062350 |
| `Objects/Water_client.zip` | 659 | 2 | 815 |
| `Objects/Water_server.zip` | 973 | 3 | 1276 |
| `Objects/Weapons_client.zip` | 21391416 | 1443 | 63519748 |
| `Objects/Weapons_server.zip` | 2381415 | 2849 | 8229655 |
| `Shaders_client.zip` | 723715 | 114 | 742018 |
| `Sound_client.zip` | 255482041 | 1184 | 325405275 |
| `Sound_server.zip` | 21628 | 12 | 301409 |
| `RisingHUB/game/pylib-2.3.4.zip` | 2872597 | 1158 | 9782992 |

## ZIPs já disponíveis fora do pacote externo
Raiz absoluta para caminhos relativos abaixo: `/root/bfh_assets/RisingHUB/game/mods/bfheroes`. Os 22 índices centrais coincidiram com os arquivos correspondentes do ZIP externo (nome + bytes + CRC32), não comparação SHA-256 integral.
| Caminho relativo | Bytes ZIP | Entradas | Bytes expandidos |
|---|---:|---:|---:|
| `Common_client.zip` | 8933039 | 119 | 33158302 |
| `Fonts_client.zip` | 11433279 | 625 | 142941007 |
| `Menu_client.zip` | 82564462 | 6834 | 176978182 |
| `Sound_client.zip` | 255482041 | 1184 | 325405275 |
| `Objects/Effects_client.zip` | 5105991 | 294 | 18775269 |
| `Objects/Kits_client.zip` | 827770 | 2 | 1655203 |
| `Objects/Roads_client.zip` | 1332614 | 18 | 3150885 |
| `Objects/Soldiers_client.zip` | 766992 | 4 | 1759795 |
| `Objects/StaticObjects_client.zip` | 289988025 | 1775 | 723559006 |
| `Objects/Vegitation_client.zip` | 5799275 | 80 | 12377755 |
| `Objects/Vehicles_client.zip` | 9610740 | 172 | 20539162 |
| `Objects/Water_client.zip` | 659 | 2 | 815 |
| `Objects/Weapons_client.zip` | 21391416 | 1443 | 63519748 |
| `Levels/heat/client.zip` | 16157789 | 76 | 55069556 |
| `Levels/dependant_day/client.zip` | 26507485 | 169 | 109909949 |
| `Levels/ruin/client.zip` | 13543927 | 59 | 45347083 |
| `Levels/smack2/client.zip` | 14169901 | 73 | 49832721 |
| `Levels/lake/client.zip` | 24169112 | 168 | 141076429 |
| `Levels/village/client.zip` | 18060493 | 57 | 55030587 |
| `Levels/village/server.zip` | 87768 | 33 | 613617 |
| `Levels/mayhem/client.zip` | 14677288 | 114 | 66861832 |
| `Levels/seaside_skirmish/client.zip` | 22337976 | 153 | 75363744 |

Outro arquivo apenas identificado em `/root/gaem`: `RisingHUB_Halloween_1.2.1.0.zip` (2.157.567.568 bytes). Não entrou no inventário interno deste relatório, pois o escopo solicitado foi 1.2.2.0.

## Mapa → caminhos de modo existentes nos ZIPs servidor
Os nomes abaixo vêm de entradas reais `GameModes/<modo>/...` nos índices, não execução nem validação de registro em runtime.

| Mapa | Modos encontrados |
|---|---|
| `belfry` | `gpm_hoth`, `gpm_tdm` |
| `city` | `gpm_hoth`, `gpm_tdm` |
| `city2` | `gpm_tdm`, `gpm_tut` |
| `city_night` | `gpm_tdm` |
| `dependant_day` | `gpm_tdm` |
| `dependant_day_night` | `gpm_tdm` |
| `draks_treasure` | `gpm_hoth`, `gpm_tdm` |
| `event_hub` | `gpm_ctf`, `gpm_hoth`, `gpm_sl`, `gpm_tdm`, `gpm_tut` |
| `fork` | `gpm_hoth`, `gpm_tdm` |
| `greenscreen` | `gpm_tdm`, `gpm_tut` |
| `heat` | `gpm_hoth`, `gpm_tdm` |
| `heat_doom` | `gpm_hoth`, `gpm_tdm`, `gpm_tut` |
| `heat_night` | `gpm_hoth`, `gpm_tdm` |
| `heat_snow` | `gpm_hoth`, `gpm_tdm`, `gpm_tut` |
| `lake` | `gpm_hoth`, `gpm_tdm`, `gpm_tut` |
| `lake_night` | `gpm_ctf`, `gpm_hoth`, `gpm_tdm` |
| `lake_snow` | `gpm_hoth`, `gpm_tdm` |
| `lunar` | `gpm_hoth`, `gpm_tdm` |
| `mayhem` | `gpm_hoth`, `gpm_tdm` |
| `pirateland` | `gpm_tdm`, `gpm_tut` |
| `rail` | `gpm_tdm` |
| `river` | `gpm_hoth`, `gpm_tdm` |
| `river_night` | `gpm_hoth`, `gpm_tdm` |
| `rockets` | `gpm_hoth`, `gpm_tdm` |
| `royal_rumble` | `gpm_hoth`, `gpm_tdm` |
| `royal_rumble_day` | `gpm_hoth`, `gpm_tdm` |
| `royal_rumble_snow` | `gpm_hoth`, `gpm_tdm`, `gpm_tut` |
| `ruin` | `gpm_cdm`, `gpm_hoth`, `gpm_tdm` |
| `ruin_day` | `gpm_hoth`, `gpm_tdm` |
| `ruin_snow` | `gpm_hoth` |
| `seaside_skirmish` | `gpm_ctf`, `gpm_hoth`, `gpm_sl`, `gpm_tdm`, `gpm_tut` |
| `seaside_skirmish_night` | `gpm_hoth`, `gpm_tdm` |
| `shipwreck` | `gpm_tdm`, `gpm_tut` |
| `smack2` | `gpm_hoth`, `gpm_tdm` |
| `smack2_doom` | `gpm_hoth`, `gpm_tdm`, `gpm_tut` |
| `smack2_night` | `gpm_hoth`, `gpm_tdm` |
| `smack2_snow` | `gpm_hoth`, `gpm_tdm` |
| `village` | `gpm_hoth`, `gpm_tdm` |
| `village_doom` | `gpm_hoth`, `gpm_tdm`, `gpm_tut` |
| `village_night` | `gpm_hoth`, `gpm_tdm` |
| `village_snow` | `gpm_ctf`, `gpm_hoth`, `gpm_tdm` |
| `wicked_wake` | `gpm_tdm` |
| `woodlands` | `gpm_hoth`, `gpm_tdm` |
| `woodlands_doom` | `gpm_hoth`, `gpm_tdm`, `gpm_tut` |
| `woodlands_snow` | `gpm_hoth`, `gpm_tdm`, `gpm_tut` |

## Arquivos já descompactados consultados
- `/root/bfh_assets/RisingHUB/game/mods/bfheroes/Levels/village/server/InitLogic.con` — 1395 bytes; 46 linhas; texto igual ao membro correspondente do ZIP village servidor, normalizando CRLF.
- `/root/bfh_assets/RisingHUB/game/mods/bfheroes/Levels/village/server/GameModes/gpm_tdm/16/GameLogicSettings.con` — 2960 bytes; 75 linhas; texto igual ao membro correspondente do ZIP village servidor, normalizando CRLF.
Há ainda arquivos `.con/.tweak` de modelos/armas descompactados sob Objects, e texturas/meshes de vários mapas; sua simples presença não foi usada como prova de lógica de jogo.

## E01 — mounts cliente/servidor
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/ClientArchives.con`  
Linhas totais da fonte lida: 19. Numeração abaixo é da fonte, não do Markdown.
```text
0001|#BASE
0002|fileManager.mountArchive Objects/Common_client.zip Objects\Common
0003|fileManager.mountArchive Objects/Effects_client.zip Objects\Effects
0004|fileManager.mountArchive Objects/Kits_client.zip Objects\Kits
0005|fileManager.mountArchive Objects/Roads_client.zip Objects\Roads
0006|fileManager.mountArchive Objects/Soldiers_client.zip Objects\Soldiers
0007|fileManager.mountArchive Objects/StaticObjects_client.zip Objects\StaticObjects
0008|fileManager.mountArchive Objects/Water_client.zip Objects\Water
0009|fileManager.mountArchive Objects/Vegitation_client.zip Objects\Vegitation
0010|fileManager.mountArchive Objects/Weapons_client.zip Objects\Weapons
0011|fileManager.mountArchive Objects/Vehicles_client.zip Objects\Vehicles
0012|fileManager.mountArchive Objects/Items_client.zip Objects\Items
0013|
0014|fileManager.mountArchive Common_client.zip Common
0015|fileManager.mountArchive Menu_client.zip Menu
0016|fileManager.mountArchive Fonts_client.zip Fonts
0017|fileManager.mountArchive Shaders_client.zip Shaders
0018|fileManager.mountArchive Sound_client.zip Sound
```

## E02 — mounts servidor
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/ServerArchives.con`  
Linhas totais da fonte lida: 16. Numeração abaixo é da fonte, não do Markdown.
```text
0001|#BASE
0002|fileManager.mountArchive Objects/Common_server.zip Objects\Common
0003|fileManager.mountArchive Objects/Effects_server.zip Objects\Effects
0004|fileManager.mountArchive Objects/Kits_server.zip Objects\Kits
0005|fileManager.mountArchive Objects/Roads_server.zip Objects\Roads
0006|fileManager.mountArchive Objects/Soldiers_server.zip Objects\Soldiers
0007|fileManager.mountArchive Objects/StaticObjects_server.zip Objects\StaticObjects
0008|fileManager.mountArchive Objects/Water_server.zip Objects\Water
0009|fileManager.mountArchive Objects/Vegitation_server.zip Objects\Vegitation
0010|fileManager.mountArchive Objects/Weapons_server.zip Objects\Weapons
0011|fileManager.mountArchive Objects/Vehicles_server.zip Objects\Vehicles
0012|fileManager.mountArchive Objects/Items_server.zip Objects\Items
0013|
0014|fileManager.mountArchive Menu_server.zip Menu
0015|fileManager.mountArchive Common_server.zip Common
0016|fileManager.mountArchive Sound_server.zip Sound
```

## E03 — equipe e kits realmente habilitados
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/GameLogicInit.con`  
Linhas totais da fonte lida: 42. Numeração abaixo é da fonte, não do Markdown.
```text
0001|rem *** Put non level specific initializations here ***
0002|
0003|gameLogic.setTeamName 1 "National"
0004|gameLogic.setTeamName 2 "British"
0005|
0006|gameLogic.setTeamLanguage 1 "Russian"
0007|gameLogic.setTeamLanguage 2 "English"
0008|
0009|gameLogic.setTeamFlag 0 "flag_neutral"
0010|gameLogic.setTeamFlag 1 "flag_NA"
0011|gameLogic.setTeamFlag 2 "flag_RA"
0012|
0013|gameLogic.setKit 1 0 "NA_Commando_kit" "german_male_commando" "german_male_commando"
0014|gameLogic.setKit 2 0 "RA_Commando_kit" "british_male_commando" "british_male_commando"
0015|
0016|gameLogic.setKit 1 1 "NA_Soldier_kit" "german_male_soldier" "german_male_soldier"
0017|gameLogic.setKit 2 1 "RA_Soldier_kit" "british_male_soldier" "british_male_soldier"
0018|
0019|gameLogic.setKit 1 2 "NA_Gunner_kit" "german_male_gunner" "german_male_gunner"
0020|gameLogic.setKit 2 2 "RA_Gunner_kit" "british_male_gunner" "british_male_gunner"
0021|
0022|rem gameLogic.setKit 1 3 "NAF_Commando_kit" "german_female_commando" "german_female_commando"
0023|rem gameLogic.setKit 2 3 "RAF_Commando_kit" "british_female_commando" "british_female_commando"
0024|
0025|rem gameLogic.setKit 1 4 "NAF_Soldier_kit" "german_female_soldier" "german_female_soldier"
0026|rem gameLogic.setKit 2 4 "RAF_Soldier_kit" "british_female_soldier" "british_female_soldier"
0027|
0028|rem gameLogic.setKit 1 5 "NAF_Gunner_kit" "german_female_gunner" "german_female_gunner"
0029|rem gameLogic.setKit 2 5 "RAF_Gunner_kit" "british_female_gunner" "british_female_gunner"
```
```text
0035|gameLogic.setDefaultNumberOfTickets 1 250
0036|gameLogic.setDefaultNumberOfTickets 2 250
0037|
0038|gameLogic.enableVoHelp 1
0039|gameLogic.supplyDropHeight 50
0040|gameLogic.supplyDropNumSecsToLive 300
0041|
0042|run mods/bfheroes/BandwidthOptimizationSettings.con
```

## E04 — TDM e tickets
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/python/game/gamemodes/gpm_tdm.py`  
Linhas totais da fonte lida: 161. Numeração abaixo é da fonte, não do Markdown.
```text
0016|def init():
0017|	# events hook
0018|	gpm_cq.setGameModeController( gpm_cq.GameModeController() )
0019|	host.registerGameStatusHandler(onGameStatusChanged)
0020|	if host.sgl_getIsAIGame() == 1:
0021|		host.sh_setEnableCommander(1)
0022|	else:
0023|		host.sh_setEnableCommander(1)
0024|
0025|	host.registerHandler('TimeLimitReached', onTimeLimitReached, 1)
```
```text
0047|def onGameStatusChanged(status):
0048|
0049|	if status == bf2.GameStatus.Playing:
0050|		gpm_cq.initControlPoints( )
0051|
0052|		# setup ticket system
0053|		ticketsTeam1 = calcStartTickets(bf2.gameLogic.getDefaultTickets(1))
0054|		ticketsTeam2 = calcStartTickets(bf2.gameLogic.getDefaultTickets(2))
0055|
0056|		bf2.gameLogic.setTickets(1, ticketsTeam1)
0057|		bf2.gameLogic.setTickets(2, ticketsTeam2)
0058|
0059|		bf2.gameLogic.setTicketState(1, 0)
0060|		bf2.gameLogic.setTicketState(2, 0)
0061|
0062|		bf2.gameLogic.setTicketLimit(1, 1, 0)
0063|		bf2.gameLogic.setTicketLimit(2, 1, 0)
0064|		bf2.gameLogic.setTicketLimit(1, 2, 10)
0065|		bf2.gameLogic.setTicketLimit(2, 2, 10)
0066|		bf2.gameLogic.setTicketLimit(1, 3, int(ticketsTeam1*0.1))
0067|		bf2.gameLogic.setTicketLimit(2, 3, int(ticketsTeam2*0.1))
0068|		bf2.gameLogic.setTicketLimit(1, 4, int(ticketsTeam1*0.2))
0069|		bf2.gameLogic.setTicketLimit(2, 4, int(ticketsTeam1*0.2))
0070|
0071|		host.registerHandler('TicketLimitReached', onTicketLimitReached)
0072|		updateTicketLoss()
0073|
0074|		# player events
0075|		host.registerHandler('PlayerDeath', onPlayerDeathTDM)
0076|		host.registerHandler('PlayerKilled', onPlayerKilledTDM)
0077|		host.registerHandler('PlayerRevived', onPlayerRevived)
0078|		host.registerHandler('PlayerSpawn', onPlayerSpawn)
```
```text
0090|def updateTicketLoss():
0091|	return
0092|
0093|# actual ticket loss calculation function
0094|def calcTicketLossForTeam(team, otherTeamAreaValue, otherTeamAreaOverweight):
0095|	return gpm_cq.calcTicketLossForTeam(team, otherTeamAreaValue, otherTeamAreaOverweight)
```
```text
0112|def onPlayerDeathTDM(victim, vehicle):
0113|	if victim:
0114|		victim.setClosestCPSpawn()
0115|
0116|	if g_debug:  print "Tickets: ", g_tickets[1]
0117|	if g_debug:  print "Tickets: ", g_tickets[2]
0118|
0119|	bf2.gameLogic.setTickets(1, g_tickets[1])
0120|	bf2.gameLogic.setTickets(2, g_tickets[2])
0121|
0122|def onPlayerKilledTDM(victim, attacker, weapon, assists, object):
0123|	g_tickets[1] = bf2.gameLogic.getTickets(1)
0124|	g_tickets[2] = bf2.gameLogic.getTickets(2)
0125|
0126|	if victim and attacker and attacker != victim:
0127|		if g_debug:  print "Multiplyer: ", bf2.gameLogic.getTicketMultiplyer(attacker.getTeam())
0128|		g_tickets[victim.getTeam()] -= (1*bf2.gameLogic.getTicketMultiplyer(attacker.getTeam()))
0129|		if victim.getTeam() != attacker.getTeam():
0130|			getGameStats().onPlayerKilledByEnemy()
0131|			
0132|	gpm_cq.onPlayerKilledCQ(victim, attacker, weapon, assists, object)
```

## E05 — captura de control point
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/python/game/gamemodes/gpm_cq.py`  
Linhas totais da fonte lida: 730. Numeração abaixo é da fonte, não do Markdown.
```text
0023|class GameModeController:
0024|
0025|	def checkTeamCompositionInCP( self, numTeam1, numTeam2, cp ):
0026|		return False
0027|
0028|	def getTeamOverWeight( self, numTeam1, numTeam2 ):
0029|		return numTeam1 - numTeam2
0030|
0031|	def testEmptyCp( self, numTeam1, numTeam2 ):
0032|		return numTeam1 == 0 and numTeam2 == 0
```
```text
0122|def updateCP( cp ):
0123|	# can this cp be captured at all?
0124|	if cp.cp_getParam('unableToChangeTeam') != 0:
0125|		return
0126|
0127|	updatePlayersInCP( cp )
0128|
0129|	if cp.cp_getParam('timeUntilTakeable') > 0:
0130|		return
```
```text
0143|	numTeam1 = len( team1Occupants )
0144|	numTeam2 = len( team2Occupants )
0145|
0146|	if g_gameModeController.checkTeamCompositionInCP(numTeam1, numTeam2, cp):
0147|		return;
0148|
0149|	if g_debug: print "team1Occupants:", numTeam1
0150|	if g_debug: print "team2Occupants:", numTeam2
0151|
0152|	# determine who is taking control
0153|	teamOverWeight = g_gameModeController.getTeamOverWeight(numTeam1, numTeam2)
0154|	#teamOverWeight = numTeam1 - numTeam2
0155|	attackOverWeight = 0
0156|
0157|	if teamOverWeight > 0:
0158|		attackingTeam = 1
0159|	elif teamOverWeight < 0:
0160|		attackingTeam = 2
0161|	else:
0162|		attackingTeam = 0
```
```text
0174|	else:
0175|
0176|		# raise flag if already ours, or at bottom and neutral. Otherwise lower first.
0177|		if cp.cp_getParam('flag') == attackingTeam or (cp.flagPosition == Bottom and cp.cp_getParam('team') == 0):
0178|
0179|			# our flag, raise
0180|			attackOverWeight = abs(teamOverWeight)
0181|			timeToChangeControl = cp.cp_getParam('timeToGetControl')
0182|		else:
0183|
0184|			# other team raised flag, lower first
0185|			attackOverWeight = - abs(teamOverWeight)
0186|			timeToChangeControl = cp.cp_getParam('timeToLoseControl')
```
```text
0207|	# calculate flag raising/lowering speed
0208|	if timeToChangeControl > 0:
0209|		takeOverChangePerSecond = attackOverWeight / timeToChangeControl
0210|	else:
0211|		takeOverChangePerSecond = 0.0
0212|
0213|	if (cp.flagPosition == Top and takeOverChangePerSecond > 0) or (cp.flagPosition == Bottom and takeOverChangePerSecond < 0):
0214|		takeOverChangePerSecond = 0.0
```

## E06 — HOTH contestado e contadores
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/python/game/gamemodes/gpm_hoth.py`  
Linhas totais da fonte lida: 328. Numeração abaixo é da fonte, não do Markdown.
```text
0023|class HothGameModeController(gpm_cq.GameModeController):
0024|
0025|	def checkTeamCompositionInCP(self, numTeam1, numTeam2, cp):
0026|		if numTeam1 > 0 and numTeam2 > 0:
0027|			cp.cp_setParam('takeOverChangePerSecond', 0.0)
0028|			return True;
0029|		else:
0030|			return False
0031|
0032|	def getTeamOverWeight(self, numTeam1, numTeam2):
0033|		if numTeam1 > numTeam2:
0034|			return 1
0035|		elif numTeam2 > numTeam1:
0036|			return -1
0037|		else:
0038|			return 0
0039|
0040|	def testEmptyCp(self, numTeam1, numTeam2):
0041|		return False
```
```text
0114|def onTicketUpdateTimer(data):
0115|	global g_playerSpawnedTeam1
0116|	global g_playerSpawnedTeam2
0117|
0118|	if g_debug: print "HOTH ticket update timer"
0119|	# don't start to count until at least one player has spawned in from each team
0120|	if g_playerSpawnedTeam1 == 0 or g_playerSpawnedTeam2 == 0:
0121|		return
0122|
0123|	controlPoints = gpm_cq.getControlPoints()
0124|	ticketChangeTeam1 = 0
0125|	ticketChangeTeam2 = 0
0126|	for cp in controlPoints:
0127|		if cp.cp_getParam('team') == 1 and cp.cp_getParam('unableToChangeTeam') == 0:
0128|			ticketChangeTeam1 -= 1
0129|			giveScoreToTeamHoldingFlag(1, cp)
0130|			giveValorPointsToTeamHoldingFlag(1)		
0131|		elif cp.cp_getParam('team') == 2  and cp.cp_getParam('unableToChangeTeam') == 0:
0132|			ticketChangeTeam2 -= 1
0133|			giveScoreToTeamHoldingFlag(2, cp)
0134|			giveValorPointsToTeamHoldingFlag(2)
0135|
0136|	if ticketChangeTeam1 == 0 and ticketChangeTeam2 == 0:
0137|		# give one ticket to each team as long as no one holds any flags, to make sure round will end at some point
0138|		ticketChangeTeam1 = -1
0139|		ticketChangeTeam2 = -1
0140|
0141|	tickets = bf2.gameLogic.getTickets(1)
0142|	if g_debug: print "Tickets team 1:", tickets
0143|	tickets += ticketChangeTeam1
0144|	bf2.gameLogic.setTickets(1, tickets)
0145|
0146|	tickets = bf2.gameLogic.getTickets(2)
0147|	if g_debug: print "Tickets team 2:", tickets
0148|	tickets += ticketChangeTeam2
0149|	bf2.gameLogic.setTickets(2, tickets)
```

## E07 — village define modos e prioridade de veículos
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Levels/village/server.zip!InitLogic.con`  
Linhas totais da fonte lida: 46. Numeração abaixo é da fonte, não do Markdown.
```text
0001|rem -------------------------------- Game Modes ---------------------------------
0002|
0003|if v_arg1 == BF2Editor
0004|
0005|LevelSettings.ClearGameModes
0006|LevelSettings.AddGameMode gpm_tdm 16
0007|LevelSettings.AddGameMode gpm_hoth 16
0008|
0009|endIf
0010|
0011|rem -------------------------------- Spawn Logic --------------------------------
0012|
0013|gameLogic.setVehiclePrioAndMax 16 1 VTLightTank 4
0014|gameLogic.setVehiclePrioAndMax 16 2 VTLightTank 4
0015|gameLogic.setVehiclePrioAndMax 16 1 VTScoutCar 4
0016|gameLogic.setVehiclePrioAndMax 16 2 VTScoutCar 4
```
```text
0030|gameLogic.MaximumLevelViewDistance 300
0031|gameLogic.useColdBreath 0
0032|
0033|rem -----------------------------------------------------------------------------
0034|
0035|gameLogic.setDefaultTimeToNextAIWave 8
0036|gameLogic.setTicketLossAtEndPerMin 1000
0037|gameLogic.setTicketLossPerMin 1 1000
0038|gameLogic.setTicketLossPerMin 2 1000
```

## E08 — village TDM tickets por tamanho
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Levels/village/server.zip!GameModes/gpm_tdm/16/GameLogicSettings.con`  
Linhas totais da fonte lida: 75. Numeração abaixo é da fonte, não do Markdown.
```text
0068|gameLogic.setDefaultNumberOfTicketsEx 16 1 50
0069|gameLogic.setDefaultNumberOfTicketsEx 16 2 50
0070|gameLogic.setDefaultNumberOfTicketsEx 32 1 50
0071|gameLogic.setDefaultNumberOfTicketsEx 32 2 50
0072|gameLogic.setDefaultNumberOfTicketsEx 64 1 50
0073|gameLogic.setDefaultNumberOfTicketsEx 64 2 50
0074|gameLogic.setDefaultNumberOfTicketsEx 128 1 50
0075|gameLogic.setDefaultNumberOfTicketsEx 128 2 50
```

## E09 — village HOTH tickets
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Levels/village/server.zip!GameModes/gpm_hoth/16/GameLogicSettings.con`  
Linhas totais da fonte lida: 9. Numeração abaixo é da fonte, não do Markdown.
```text
0001|gameLogic.setDefaultNumberOfTicketsEx 16 1 600
0002|gameLogic.setDefaultNumberOfTicketsEx 16 2 600
0003|gameLogic.setDefaultNumberOfTicketsEx 32 1 600
0004|gameLogic.setDefaultNumberOfTicketsEx 32 2 600
0005|gameLogic.setDefaultNumberOfTicketsEx 64 1 600
0006|gameLogic.setDefaultNumberOfTicketsEx 64 2 600
0007|gameLogic.setDefaultNumberOfTicketsEx 128 1 600
0008|gameLogic.setDefaultNumberOfTicketsEx 128 2 600
0009|gameLogic.setLowTicketWarningAtTickets 30
```

## E10 — village spawners e posição de spawn
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Levels/village/server.zip!GameModes/gpm_tdm/16/GamePlayObjects.con`  
Linhas totais da fonte lida: 742. Numeração abaixo é da fonte, não do Markdown.
```text
0013|ObjectTemplate.create ObjectSpawner WEST_CPNAME_VV_16_Allied_base_Tank
0014|ObjectTemplate.activeSafe ObjectSpawner WEST_CPNAME_VV_16_Allied_base_Tank
0015|ObjectTemplate.isNotSaveable 1
0016|ObjectTemplate.hasMobilePhysics 0
0017|ObjectTemplate.setObjectTemplate 1 AS_TANK
0018|ObjectTemplate.setObjectTemplate 2 bri_jeep_willys
0019|
0020|rem [ObjectSpawnerTemplate: WEST_CPNAME_VV_16_Axis_Base_Tank]
0021|ObjectTemplate.create ObjectSpawner WEST_CPNAME_VV_16_Axis_Base_Tank
0022|ObjectTemplate.activeSafe ObjectSpawner WEST_CPNAME_VV_16_Axis_Base_Tank
0023|ObjectTemplate.isNotSaveable 1
0024|ObjectTemplate.hasMobilePhysics 0
0025|ObjectTemplate.setObjectTemplate 1 ger_jeep_kubelwagen
0026|ObjectTemplate.setObjectTemplate 2 EU_TANK
0027|
0028|if v_arg1 == host
0029|
0030|   rem [ObjectSpawner: WEST_CPNAME_VV_16_Allied_base_Tank]
0031|   Object.create WEST_CPNAME_VV_16_Allied_base_Tank
0032|   Object.absolutePosition -83.580/24.995/-105.325
0033|   Object.rotation 78.589/0.000/0.000
0034|   Object.setControlPointId 205
0035|   Object.layer 3
0036|
0037|   rem [ObjectSpawner: WEST_CPNAME_VV_16_Axis_Base_Tank]
0038|   Object.create WEST_CPNAME_VV_16_Axis_Base_Tank
0039|   Object.absolutePosition -9.359/25.386/122.993
0040|   Object.rotation 107.565/0.000/0.000
0041|   Object.setControlPointId 203
```
```text
0048|ObjectTemplate.create SpawnPoint WEST_CPNAME_VV_16_Orchard_0_3
0049|ObjectTemplate.activeSafe SpawnPoint WEST_CPNAME_VV_16_Orchard_0_3
0050|ObjectTemplate.isNotSaveable 1
0051|ObjectTemplate.setSpawnPositionOffset 0/1.25/0
0052|ObjectTemplate.setControlPointId 201
0053|ObjectTemplate.setTeam 2
0054|
0055|rem [SpawnPoint: WEST_CPNAME_VV_16_Orchard_0_3]
0056|Object.create WEST_CPNAME_VV_16_Orchard_0_3
0057|Object.absolutePosition -43.956/16.880/-51.959
0058|Object.rotation 11.063/0.000/0.000
```

## E11 — Commando movimento/vida
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Soldiers_server.zip!british_male_soldier/british_male_commando.tweak`  
Linhas totais da fonte lida: 464. Numeração abaixo é da fonte, não do Markdown.
```text
0018|ObjectTemplate.SoldierSkyDiveAtSpeed -10
0019|ObjectTemplate.SoldierSkyDiveSpeed 25
0020|ObjectTemplate.SoldierSprintSpeed 6.3
0021|ObjectTemplate.SoldierRunspeed 5.5
0022|ObjectTemplate.SoldierWalkSpeed 1.5
0023|ObjectTemplate.SoldierCrouchSpeed 2
0024|ObjectTemplate.SoldierCrawlSpeed 0.8
0025|ObjectTemplate.SoldierSwimSpeed 2.0
0026|ObjectTemplate.SoldierSwimCrawlSpeed 3.5
0027|ObjectTemplate.SoldierInAirSpeed 1
0028|ObjectTemplate.SoldierSprintRecoverTime 120
0029|ObjectTemplate.SoldierSprintDissipationTime 10
0030|ObjectTemplate.SoldierSprintLimit 0.5
```
```text
0071|
0072|rem ---BeginComp:Armor ---
0073|ObjectTemplate.createComponent Armor
0074|ObjectTemplate.armor.maxHitPoints 80
0075|ObjectTemplate.armor.hitPoints 80
0076|ObjectTemplate.armor.wreckhitpoints 320 
0077|ObjectTemplate.armor.defaultMaterial 24
0078|ObjectTemplate.armor.explosionForceMod 25
0079|ObjectTemplate.armor.explosionForceMax 1000
0080|ObjectTemplate.armor.TimeToStayAsWreck 6
0081|ObjectTemplate.armor.timeToStayafterDestroyed 1
0082|ObjectTemplate.armor.angleMod 1
0083|ObjectTemplate.armor.wreckExplosionForceMod 0
0084|ObjectTemplate.armor.wreckExplosionForceMax 0
0085|ObjectTemplate.armor.aboveMaxHealthEffect e_ability_HealAboveMax
```

## E12 — Soldier movimento/vida
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Soldiers_server.zip!british_male_soldier/british_male_soldier.tweak`  
Linhas totais da fonte lida: 464. Numeração abaixo é da fonte, não do Markdown.
```text
0018|ObjectTemplate.SoldierSkyDiveAtSpeed -10
0019|ObjectTemplate.SoldierSkyDiveSpeed 25
0020|ObjectTemplate.SoldierSprintSpeed 6.3
0021|ObjectTemplate.SoldierRunspeed 4.5
0022|ObjectTemplate.SoldierWalkSpeed 1.5
0023|ObjectTemplate.SoldierCrouchSpeed 2
0024|ObjectTemplate.SoldierCrawlSpeed 0.8
0025|ObjectTemplate.SoldierSwimSpeed 2.0
0026|ObjectTemplate.SoldierSwimCrawlSpeed 3.5
0027|ObjectTemplate.SoldierInAirSpeed 1
0028|ObjectTemplate.SoldierSprintRecoverTime 120
0029|ObjectTemplate.SoldierSprintDissipationTime 10
0030|ObjectTemplate.SoldierSprintLimit 0.5
```
```text
0071|
0072|rem ---BeginComp:Armor ---
0073|ObjectTemplate.createComponent Armor
0074|ObjectTemplate.armor.maxHitPoints 110
0075|ObjectTemplate.armor.hitPoints 110
0076|ObjectTemplate.armor.wreckhitpoints 320 
0077|ObjectTemplate.armor.defaultMaterial 24
0078|ObjectTemplate.armor.explosionForceMod 25
0079|ObjectTemplate.armor.explosionForceMax 1000
0080|ObjectTemplate.armor.TimeToStayAsWreck 6
0081|ObjectTemplate.armor.timeToStayafterDestroyed 1
0082|ObjectTemplate.armor.angleMod 1
0083|ObjectTemplate.armor.wreckExplosionForceMod 0
0084|ObjectTemplate.armor.wreckExplosionForceMax 0
0085|ObjectTemplate.armor.aboveMaxHealthEffect e_ability_HealAboveMax
```

## E13 — Gunner movimento/vida
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Soldiers_server.zip!british_male_soldier/british_male_gunner.tweak`  
Linhas totais da fonte lida: 458. Numeração abaixo é da fonte, não do Markdown.
```text
0018|ObjectTemplate.SoldierSkyDiveAtSpeed -10
0019|ObjectTemplate.SoldierSkyDiveSpeed 25
0020|ObjectTemplate.SoldierSprintSpeed 6.3
0021|ObjectTemplate.SoldierRunspeed 3.8
0022|ObjectTemplate.SoldierWalkSpeed 1.5
0023|ObjectTemplate.SoldierCrouchSpeed 2
0024|ObjectTemplate.SoldierCrawlSpeed 0.8
0025|ObjectTemplate.SoldierSwimSpeed 2.0
0026|ObjectTemplate.SoldierSwimCrawlSpeed 3.5
0027|ObjectTemplate.SoldierInAirSpeed 1
0028|ObjectTemplate.SoldierSprintRecoverTime 120
0029|ObjectTemplate.SoldierSprintDissipationTime 10
0030|ObjectTemplate.SoldierSprintLimit 0.5
```
```text
0071|rem ---BeginComp:Armor ---
0072|ObjectTemplate.createComponent Armor
0073|ObjectTemplate.armor.maxHitPoints 150
0074|ObjectTemplate.armor.hitPoints 150
0075|ObjectTemplate.armor.wreckhitpoints 320 
0076|ObjectTemplate.armor.defaultMaterial 24
0077|ObjectTemplate.armor.explosionForceMod 25
0078|ObjectTemplate.armor.explosionForceMax 1000
0079|ObjectTemplate.armor.TimeToStayAsWreck 6
0080|ObjectTemplate.armor.timeToStayafterDestroyed 1
0081|ObjectTemplate.armor.angleMod 1
0082|ObjectTemplate.armor.wreckExplosionForceMod 0
0083|ObjectTemplate.armor.wreckExplosionForceMax 0
0084|ObjectTemplate.armor.aboveMaxHealthEffect e_ability_HealAboveMax
0085|ObjectTemplate.armor.aboveMaxHealedEventEffects E_Ability_Healgun_Victim E_Ability_HealgunOvercharge_Victim
```

## E14 — Commando habilidades por IDs
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Kits_server.zip!Allied/RA_Commando_Abilities.tweak`  
Linhas totais da fonte lida: 78. Numeração abaixo é da fonte, não do Markdown.
```text
0017|rem --Bleeding Knife
0018|ObjectTemplate.addCustomizationItem 2006
0019|ObjectTemplate.addCustomizationItem 2007
0020|ObjectTemplate.addCustomizationItem 2008
0021|ObjectTemplate.addCustomizationItem 2009
0022|ObjectTemplate.addCustomizationItem 2010
0023|
0024|rem --Escape
0025|ObjectTemplate.addCustomizationItem 2041
0026|ObjectTemplate.addCustomizationItem 2042
0027|ObjectTemplate.addCustomizationItem 2043
0028|ObjectTemplate.addCustomizationItem 2044
0029|ObjectTemplate.addCustomizationItem 2045
0030|
0031|rem --Increase damage sniper rifle
0032|ObjectTemplate.addCustomizationItem 2096
0033|ObjectTemplate.addCustomizationItem 2097
0034|ObjectTemplate.addCustomizationItem 2098
0035|ObjectTemplate.addCustomizationItem 2099
0036|ObjectTemplate.addCustomizationItem 2100
0037|
0038|rem --Mark Target Bri
0039|ObjectTemplate.addCustomizationItem 2116
0040|ObjectTemplate.addCustomizationItem 2117
0041|ObjectTemplate.addCustomizationItem 2118
0042|ObjectTemplate.addCustomizationItem 2119
0043|ObjectTemplate.addCustomizationItem 2120
0044|
0045|rem --Stealth
0046|ObjectTemplate.addCustomizationItem 2136
0047|ObjectTemplate.addCustomizationItem 2137
0048|ObjectTemplate.addCustomizationItem 2138
0049|ObjectTemplate.addCustomizationItem 2139
0050|ObjectTemplate.addCustomizationItem 2140
0051|
0052|rem --KegTrap
0053|ObjectTemplate.addCustomizationItem 2106
0054|ObjectTemplate.addCustomizationItem 2107
0055|ObjectTemplate.addCustomizationItem 2108
0056|ObjectTemplate.addCustomizationItem 2109
0057|ObjectTemplate.addCustomizationItem 2110
```

## E15 — Soldier habilidades por IDs
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Kits_server.zip!Allied/RA_Soldier_Abilities.tweak`  
Linhas totais da fonte lida: 70. Numeração abaixo é da fonte, não do Markdown.
```text
0017|rem --Incendiary Bri
0018|ObjectTemplate.addCustomizationItem 2081
0019|ObjectTemplate.addCustomizationItem 2082
0020|ObjectTemplate.addCustomizationItem 2083
0021|ObjectTemplate.addCustomizationItem 2084
0022|ObjectTemplate.addCustomizationItem 2085
0023|
0024|rem --SeeEnemy Bri
0025|ObjectTemplate.addCustomizationItem 2126
0026|ObjectTemplate.addCustomizationItem 2127
0027|ObjectTemplate.addCustomizationItem 2128
0028|ObjectTemplate.addCustomizationItem 2129
0029|ObjectTemplate.addCustomizationItem 2130
0030|
0031|rem --Grenade Spam Bri
0032|ObjectTemplate.addCustomizationItem 2065
0033|ObjectTemplate.addCustomizationItem 2066
0034|ObjectTemplate.addCustomizationItem 2067
0035|ObjectTemplate.addCustomizationItem 2068
0036|ObjectTemplate.addCustomizationItem 2069
0037|
0038|rem --Stomp Bri
0039|ObjectTemplate.addCustomizationItem 2016
0040|ObjectTemplate.addCustomizationItem 2017
0041|ObjectTemplate.addCustomizationItem 2018
0042|ObjectTemplate.addCustomizationItem 2019
0043|ObjectTemplate.addCustomizationItem 2020
0044|
0045|rem --Heal Area
0046|ObjectTemplate.addCustomizationItem 2075
0047|ObjectTemplate.addCustomizationItem 2076
0048|ObjectTemplate.addCustomizationItem 2077
0049|ObjectTemplate.addCustomizationItem 2078
0050|ObjectTemplate.addCustomizationItem 2079
```

## E16 — Gunner habilidades por IDs
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Kits_server.zip!Allied/RA_Gunner_Abilities.tweak`  
Linhas totais da fonte lida: 71. Numeração abaixo é da fonte, não do Markdown.
```text
0017|rem --ExplosiveKeg
0018|ObjectTemplate.addCustomizationItem 2046
0019|ObjectTemplate.addCustomizationItem 2047
0020|ObjectTemplate.addCustomizationItem 2048
0021|ObjectTemplate.addCustomizationItem 2049
0022|ObjectTemplate.addCustomizationItem 2050
0023|
0024|rem --Frenzy
0025|ObjectTemplate.addCustomizationItem 2055
0026|ObjectTemplate.addCustomizationItem 2056
0027|ObjectTemplate.addCustomizationItem 2057
0028|ObjectTemplate.addCustomizationItem 2058
0029|ObjectTemplate.addCustomizationItem 2059
0030|
0031|rem --BuffHealth
0032|ObjectTemplate.addCustomizationItem 2026
0033|ObjectTemplate.addCustomizationItem 2027
0034|ObjectTemplate.addCustomizationItem 2028
0035|ObjectTemplate.addCustomizationItem 2029
0036|ObjectTemplate.addCustomizationItem 2030
0037|
0038|rem --IncreaseRunSpeed
0039|ObjectTemplate.addCustomizationItem 2091
0040|ObjectTemplate.addCustomizationItem 2092
0041|ObjectTemplate.addCustomizationItem 2093
0042|ObjectTemplate.addCustomizationItem 2094
0043|ObjectTemplate.addCustomizationItem 2095
0044|
0045|rem --EatsGrenades
0046|ObjectTemplate.addCustomizationItem 2031
0047|ObjectTemplate.addCustomizationItem 2032
0048|ObjectTemplate.addCustomizationItem 2033
0049|ObjectTemplate.addCustomizationItem 2034
0050|ObjectTemplate.addCustomizationItem 2035
```

## E17 — HealArea nível 1
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Weapons_server.zip!Abilities/HealArea/HealArea.tweak`  
Linhas totais da fonte lida: 79. Numeração abaixo é da fonte, não do Markdown.
```text
0017|rem ---BeginComp:Ability ---
0018|ObjectTemplate.createComponent Ability
0019|ObjectTemplate.ability.addWeaponTemplate HealArea
0020|rem radius, duration, heal yourself%, heal others%.
0021|ObjectTemplate.ability.addHealAreaItem 8 1 15 5
0022|ObjectTemplate.ability.userEffect EffectUnique_04 5
0023|ObjectTemplate.ability.victimEffect EffectCommon_09 3
```
```text
0031|rem ---BeginComp:AbilityAmmoComp ---
0032|ObjectTemplate.createComponent AbilityAmmoComp
0033|ObjectTemplate.ammo.allowReloadWithFullMag 1
0034|ObjectTemplate.ammo.autoReload 1
0035|ObjectTemplate.ammo.instantReloadOnEnable 1
0036|ObjectTemplate.ammo.magSize 1
0037|ObjectTemplate.ammo.nrOfMags -1
0038|ObjectTemplate.ammo.reloadTime 0
0039|ObjectTemplate.ammo.timeToStayActive 1
0040|ObjectTemplate.ammo.usageInterval 20
0041|ObjectTemplate.ammo.canBeDisabled 0
```
```text
0059|ObjectTemplate.itemIndex 1
0060|ObjectTemplate.altItemIndex 10
0061|ObjectTemplate.delayToUse 0.7
0062|ObjectTemplate.allowEmoteAnimation 1
0063|ObjectTemplate.disableInsideVehicle 1
0064|ObjectTemplate.allowInWater 1
0065|ObjectTemplate.disableVictimControl 1
0066|
0067|ObjectTemplate.activeSafe Sound S_HealArea_Deploy3P
0068|ObjectTemplate.lowSamples 2147483647
0069|ObjectTemplate.mediumSamples 2147483647
0070|ObjectTemplate.soundFilename "Sound\West\Abilities\West_SFX_Ability_Sol_Heal_Activate_01.wav"
```

## E18 — HealArea nível 5
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Weapons_server.zip!Abilities/HealArea/HealArea_lvl5.tweak`  
Linhas totais da fonte lida: 79. Numeração abaixo é da fonte, não do Markdown.
```text
0017|rem ---BeginComp:Ability ---
0018|ObjectTemplate.createComponent Ability
0019|ObjectTemplate.ability.addWeaponTemplate HealArea_lvl5
0020|rem radius, duration, heal amount, bonus amount from others
0021|ObjectTemplate.ability.addHealAreaItem 8 1 40 13
0022|ObjectTemplate.ability.userEffect EffectUnique_04 5
0023|ObjectTemplate.ability.victimEffect EffectCommon_09 3
```
```text
0036|ObjectTemplate.ammo.magSize 1
0037|ObjectTemplate.ammo.nrOfMags -1
0038|ObjectTemplate.ammo.reloadTime 0
0039|ObjectTemplate.ammo.timeToStayActive 1
0040|ObjectTemplate.ammo.usageInterval 12
0041|ObjectTemplate.ammo.canBeDisabled 0
```

## E19 — Stealth parametrizado
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Weapons_server.zip!Abilities/Stealth_BRI/Stealth_BRI.tweak`  
Linhas totais da fonte lida: 77. Numeração abaixo é da fonte, não do Markdown.
```text
0023|rem ---BeginComp:Ability ---
0024|ObjectTemplate.createComponent Ability
0025|ObjectTemplate.ability.addWeaponTemplate Stomp
0026|ObjectTemplate.ability.userEffect EffectUnique_03 5
0027|rem ---EndComp ---
0028|rem ---BeginComp:CamouflageAmmoComp ---
0029|ObjectTemplate.createComponent CamouflageAmmoComp
0030|ObjectTemplate.ammo.autoReload 1
0031|ObjectTemplate.ammo.canBeDisabled 0
0032|ObjectTemplate.ammo.continous 1
0033|ObjectTemplate.ammo.detectionRadiusRank 1
0034|ObjectTemplate.ammo.detectionRadiusAlways 15
0035|ObjectTemplate.ammo.disableOnFire 1
0036|ObjectTemplate.ammo.instantReloadOnEnable 1
0037|ObjectTemplate.ammo.magSize -1
0038|ObjectTemplate.ammo.nrOfMags -1
0039|ObjectTemplate.ammo.reloadTime 0
0040|ObjectTemplate.ammo.reloadWithoutPlayer 1
0041|ObjectTemplate.ammo.usageInterval 28
```
```text
0065|ObjectTemplate.activeSafe Sound S_Stealth_BRI_Deploy3P
0066|ObjectTemplate.lowSamples 2147483647
0067|ObjectTemplate.mediumSamples 2147483647
0068|ObjectTemplate.soundFilename "Sound\West\Abilities\West_SFX_Ability_Com_Stealth_Activate_01.wav"
```

## E20 — Leg It / aumento de velocidade
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Weapons_server.zip!Abilities/Increase_Run_Speed/Increase_Run_Speed.tweak`  
Linhas totais da fonte lida: 74. Numeração abaixo é da fonte, não do Markdown.
```text
0016|rem ---BeginComp:Ability ---
0017|ObjectTemplate.createComponent Ability
0018|ObjectTemplate.ability.addWeaponTemplate Increase_Run_Speed
0019|rem ObjectTemplate.ability.addUserSpeedModItem <run speed commando> <run speed soldier> <run speed gunner> <mod time step> <radius> <duration>
0020|ObjectTemplate.ability.addUserSpeedModItem 1.1 1.2 1.4 -1 10 4
0021|ObjectTemplate.ability.userEffect EffectUnique_04 3
0022|ObjectTemplate.ability.victimEffect EffectCommon_07 3
```
```text
0029|rem ---BeginComp:AbilityAmmoComp ---
0030|ObjectTemplate.createComponent AbilityAmmoComp
0031|ObjectTemplate.ammo.allowReloadWithFullMag 1
0032|ObjectTemplate.ammo.autoReload 1
0033|ObjectTemplate.ammo.instantReloadOnEnable 1
0034|ObjectTemplate.ammo.magSize 1
0035|ObjectTemplate.ammo.nrOfMags -1
0036|ObjectTemplate.ammo.reloadTime 0
0037|ObjectTemplate.ammo.timeToStayActive 4
0038|ObjectTemplate.ammo.usageInterval 15
0039|ObjectTemplate.ammo.canBeDisabled 0
```

## E21 — Burning Bullets / dano por tempo
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Weapons_server.zip!Abilities/Incendairy_BRI_SMG_Thompson/Incendairy_BRI_SMG_Thompson.tweak`  
Linhas totais da fonte lida: 64. Numeração abaixo é da fonte, não do Markdown.
```text
0004|rem ---BeginComp:Ability ---
0005|ObjectTemplate.createComponent Ability
0006|include /Objects/Weapons/Abilities/SMG_List.tweak
0007|rem ObjectTemplate.ability.addDamageOverTimeItem <damage, interval, duration, type>
0008|rem 3 3 9, 3 3 12, 3 2 12, 3 2 14, 3 2 16
0009|ObjectTemplate.ability.addDamageOverTimeItem 5 1.5 6 DOTIncendiary
0010|ObjectTemplate.ability.activeWeaponFromTemplate 1
0011|rem ObjectTemplate.ability.weaponFlashColor 1/0/0
0012|rem ObjectTemplate.ability.flashInterval 0.4
0013|rem ObjectTemplate.ability.flashDuration -1
0014|ObjectTemplate.ability.victimEffect EffectCommon_02 10
0015|ObjectTemplate.ability.userEffect EffectUnique_01 5
```
```text
0031|rem ---BeginComp:AbilityAmmoComp ---
0032|ObjectTemplate.createComponent AbilityAmmoComp
0033|ObjectTemplate.ammo.allowReloadWithFullMag 1
0034|ObjectTemplate.ammo.autoReload 1
0035|ObjectTemplate.ammo.instantReloadOnEnable 1
0036|ObjectTemplate.ammo.magSize 1
0037|ObjectTemplate.ammo.nrOfMags -1
0038|ObjectTemplate.ammo.reloadTime 0
0039|rem 3, 4, 5, 6, 7
0040|ObjectTemplate.ammo.timeToStayActive 4
0041|ObjectTemplate.ammo.usageInterval 15
0042|ObjectTemplate.ammo.canBeDisabled 0
```

## E22 — domínio de IDs de habilidades
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Items_server.zip!Abilities.xml`  
Linhas totais da fonte lida: 1449. Numeração abaixo é da fonte, não do Markdown.
```text
0001|<!-- faction 1 = british, 2 = germans, 3 = both -->
0002|<!-- kits 1 = commando, 2 = soldier, 4 = gunner, 1+2+4 = 7 = all -->
0003|<!-- maxLevel = ability max upgrade level -->
0004|<abilities>
0005|	<item>  <!-- Vehicle_bri_Pocket_Vehicle -->
0006|		<faction>1</faction>
0007|		<kits>7</kits>
0008|		<widget>true</widget>
0009|		<consumable>true</consumable>
0010|		<upgrade id="2188"><values><!-- 1 -->		
0011|			<refresh>30</refresh>
0012|			<cost>1</cost>
0013|			</values></upgrade>
```

## E23 — loadouts padrão e domínios de team/kit
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Items_server.zip!DefaultCustomization.xml`  
Linhas totais da fonte lida: 79. Numeração abaixo é da fonte, não do Markdown.
```text
0001|<?xml version="1.0" encoding="utf-8" ?>
0002|<customizations>
0003|  <team id="1"> <!-- national army (germans) -->
0004|    <kit id="0">	<!-- male commando -->
0005|		<appearance>10;981;979;56</appearance>
0006|		<equipment>3002;3014;2141;3155;2001</equipment>
0007|		<emotes>5000;5007;5016</emotes>
0008|		<missions>6000</missions>
0009|	</kit>
0010|	<kit id="1">	<!-- male soldier -->
0011|		<appearance>10;980;978;56</appearance>
0012|		<equipment>3012;3010;2075;3155;2001</equipment>
0013|		<emotes>5000;5007;5016</emotes>
0014|		<missions>6000</missions>
0015|	</kit>
0016|	<kit id="2">	<!-- male gunner -->
0017|		<appearance>10;73;9;56</appearance>
0018|		<equipment>3004;3010;2026;3155;2001</equipment>
0019|		<emotes>5000;5007;5016</emotes>
0020|		<missions>6000</missions>
```
```text
0041|  <team id="2">	<!-- royal army (brits) -->
0042|    <kit id="0">	<!-- male commando -->
0043|		<appearance>4;5;32;29</appearance>
0044|		<equipment>3001;3013;2136;3156;2001</equipment>
0045|		<emotes>5000;5007;5016</emotes>
0046|		<missions>6000</missions>
0047|	</kit>
0048|	<kit id="1">	<!-- male soldier -->
0049|		<appearance>4;936;935;29</appearance>
0050|		<equipment>3011;3009;2075;3156;2001</equipment>
0051|		<emotes>5000;5007;5016</emotes>
0052|		<missions>6000</missions>
0053|	</kit>
0054|	<kit id="2">	<!-- male gunner -->
0055|		<appearance>4;36;444;29</appearance>
0056|		<equipment>3003;3009;2026;3156;2001</equipment>
0057|		<emotes>5000;5007;5016</emotes>
0058|		<missions>6000</missions>
```

## E24 — catálogo de armas, não assumir dano real
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Items_server.zip!Weapons.xml`  
Linhas totais da fonte lida: 6110. Numeração abaixo é da fonte, não do Markdown.
```text
0001|<weapons>
0002|  <!-- ger_smg_SR_skin2 -->
0003|  <item id="3169">
0004|	  <faction>2</faction> 
0005|	  <kits>2</kits> 
0006|	  <category>0</category> 
0007|	  <class>4</class> 
0008|	  <minLevel>1</minLevel>
0009|    <values>
0010|      <range>2</range>
0011|      <rof>4</rof>
0012|      <ammo>40</ammo>
0013|      <damage>3</damage>
0014|     </values>
0015|  </item>
0016|  <!-- bri_smg_SR_skin2 -->
0017|  <item id="3164">
0018|	  <faction>1</faction> 
0019|	  <kits>2</kits> 
0020|	  <category>0</category> 
0021|	  <class>4</class> 
0022|	  <minLevel>1</minLevel>
0023|    <values>
0024|      <range>2</range>
0025|      <rof>4</rof>
0026|      <ammo>40</ammo>
0027|      <damage>3</damage>
0028|     </values>
0029|  </item>
```

## E25 — SMG britânica com tuning e projétil
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Weapons_server.zip!handheld/bri_smg_Default/bri_smg_Default.con`  
Linhas totais da fonte lida: 271. Numeração abaixo é da fonte, não do Markdown.
```text
0001|rem Charlie's Chopper
0002|rem Weapon CON File for bri_smg_Default (3011)
0003|
0004|ObjectTemplate.create GenericFireArm bri_smg_Default
0005|ObjectTemplate.assetId 3011
0006|ObjectTemplate.saveInSeparateFile 1
0007|
0008|
```
```text
0037|ObjectTemplate.createComponent SingleFireComp
0038|ObjectTemplate.fire.roundsPerMinute 300
0039|ObjectTemplate.fire.addFireRate 2
0040|ObjectTemplate.fire.burstSize 0
0041|ObjectTemplate.fire.batchSize 1
0042|ObjectTemplate.fire.projectileStartPositionStand 0/0.4/0
0043|ObjectTemplate.fire.projectileStartPositionCrouch 0/0/0
0044|ObjectTemplate.fire.maxProjectilesInWorld 10
0045|ObjectTemplate.fire.busyUntilButtonRelease 0
0046|ObjectTemplate.fire.alwaysFireFromWeapon 0
0047|ObjectTemplate.fire.fireCompleteDelay 0
0048|ObjectTemplate.fire.criticalHitChance 0.025
0049|ObjectTemplate.fire.criticalHitDamage 20
0050|ObjectTemplate.fire.fireCost 1
0051|ObjectTemplate.fire.surpressEffectOnFireStart 0
0052|ObjectTemplate.createComponent DefaultAmmoComp
0053|ObjectTemplate.ammo.ammoType 1
0054|ObjectTemplate.ammo.nrOfMags -1
0055|ObjectTemplate.ammo.magSize 30
0056|ObjectTemplate.ammo.reloadTime 2
0057|ObjectTemplate.ammo.forceWeaponSwitchWhenNoAmmo 0
0058|ObjectTemplate.ammo.reloadWithoutPlayer 1
0059|ObjectTemplate.ammo.autoReload 0
0060|
0061|
0062|
0063|ObjectTemplate.createComponent SoldierDeviationComp
0064|ObjectTemplate.deviation.minDev 0.6
0065|ObjectTemplate.deviation.subProjectileDev 0
0066|ObjectTemplate.deviation.minDevModZoom 0
0067|ObjectTemplate.deviation.setFireDev 0 0 0
```
```text
0084|ObjectTemplate.projectileTemplate bri_smg_Default_Projectile
0085|ObjectTemplate.keepProjectiles 10
0086|ObjectTemplate.velocity 500
0087|ObjectTemplate.itemIndex 1
0088|ObjectTemplate.altItemIndex 10
0089|ObjectTemplate.delayToUse 0.2
0090|ObjectTemplate.weaponsItemType WITSubMachineGun
0091|ObjectTemplate.allowEmoteAnimation 1
0092|ObjectTemplate.inheritParentSpeedSoldier 0
0093|ObjectTemplate.inheritParentSpeedVehicle 1
0094|ObjectTemplate.isDefaultWeapon 1
```
```text
0125|ObjectTemplate.material 38
0126|
0127|
0128|ObjectTemplate.timeToLive CRD_NONE/0.28/0/0
0129|ObjectTemplate.material 38
0130|ObjectTemplate.hasOnTimeEffect 1
0131|ObjectTemplate.tracerScaler 60
0132|ObjectTemplate.maxTracerScaler 0.25
0133|ObjectTemplate.minTracerScaler 1
0134|ObjectTemplate.tracerSizeModifier 0.2
0135|ObjectTemplate.tracerTemplate p_tracer2_eu
0136|ObjectTemplate.tracerConvergeDistance -1
0137|ObjectTemplate.tracerInterval 0
0138|ObjectTemplate.localPredictOnClient 1
0139|ObjectTemplate.initialMinDamage 5
0140|ObjectTemplate.mediumMinDamage 8
0141|ObjectTemplate.longMinDamage 5
0142|ObjectTemplate.initialMaxDamage 9
0143|ObjectTemplate.mediumMaxDamage 12
0144|ObjectTemplate.longMaxDamage 9
0145|ObjectTemplate.mediumDistance 18
0146|ObjectTemplate.longDistance 23
0147|ObjectTemplate.damageOwner 1
```

## E26 — MG britânica com tuning
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Weapons_server.zip!handheld/bri_mg_default/bri_mg_default.con`  
Linhas totais da fonte lida: 271. Numeração abaixo é da fonte, não do Markdown.
```text
0037|ObjectTemplate.createComponent SingleFireComp
0038|ObjectTemplate.fire.roundsPerMinute 600
0039|ObjectTemplate.fire.addFireRate 2
0040|ObjectTemplate.fire.burstSize 0
0041|ObjectTemplate.fire.batchSize 1
0042|ObjectTemplate.fire.projectileStartPositionStand 0.2/0.4/0
0043|ObjectTemplate.fire.projectileStartPositionCrouch 0.2/-0.2/0
0044|ObjectTemplate.fire.maxProjectilesInWorld 20
0045|ObjectTemplate.fire.busyUntilButtonRelease 0
0046|ObjectTemplate.fire.alwaysFireFromWeapon 0
0047|ObjectTemplate.fire.fireCompleteDelay 0
0048|ObjectTemplate.fire.criticalHitChance 0.03
0049|ObjectTemplate.fire.criticalHitDamage 8
0050|ObjectTemplate.fire.fireCost 1
0051|ObjectTemplate.fire.surpressEffectOnFireStart 0
0052|ObjectTemplate.createComponent DefaultAmmoComp
0053|ObjectTemplate.ammo.ammoType 1
0054|ObjectTemplate.ammo.nrOfMags -1
0055|ObjectTemplate.ammo.magSize 110
0056|ObjectTemplate.ammo.reloadTime 4
0057|ObjectTemplate.ammo.forceWeaponSwitchWhenNoAmmo 0
0058|ObjectTemplate.ammo.reloadWithoutPlayer 1
0059|ObjectTemplate.ammo.autoReload 0
0060|
```
```text
0125|ObjectTemplate.material 38
0126|
0127|
0128|ObjectTemplate.timeToLive CRD_NONE/0.5/0/0
0129|ObjectTemplate.material 38
0130|ObjectTemplate.hasOnTimeEffect 1
0131|ObjectTemplate.tracerScaler 100
0132|ObjectTemplate.maxTracerScaler 0.25
0133|ObjectTemplate.minTracerScaler 1
0134|ObjectTemplate.tracerSizeModifier 0.2
0135|ObjectTemplate.tracerTemplate p_tracer2_eu
0136|ObjectTemplate.tracerConvergeDistance -1
0137|ObjectTemplate.tracerInterval 0
0138|ObjectTemplate.localPredictOnClient 1
0139|ObjectTemplate.initialMinDamage 2
0140|ObjectTemplate.mediumMinDamage 5
0141|ObjectTemplate.longMinDamage 2
0142|ObjectTemplate.initialMaxDamage 6
0143|ObjectTemplate.mediumMaxDamage 13
0144|ObjectTemplate.longMaxDamage 9
0145|ObjectTemplate.mediumDistance 13
0146|ObjectTemplate.longDistance 20
0147|ObjectTemplate.damageOwner 1
```

## E27 — sniper britânica com tuning
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Weapons_server.zip!handheld/bri_Srifle_default/bri_Srifle_default.con`  
Linhas totais da fonte lida: 303. Numeração abaixo é da fonte, não do Markdown.
```text
0037|ObjectTemplate.createComponent SingleFireComp
0038|ObjectTemplate.fire.roundsPerMinute 120
0039|ObjectTemplate.fire.addFireRate 0
0040|ObjectTemplate.fire.burstSize 0
0041|ObjectTemplate.fire.batchSize 1
0042|ObjectTemplate.fire.projectileStartPositionStand 0/0.47/0
0043|ObjectTemplate.fire.projectileStartPositionCrouch 0/-0.05/0
0044|ObjectTemplate.fire.maxProjectilesInWorld 0
0045|ObjectTemplate.fire.busyUntilButtonRelease 1
0046|ObjectTemplate.fire.alwaysFireFromWeapon 1
0047|ObjectTemplate.fire.fireCompleteDelay 0
0048|ObjectTemplate.fire.criticalHitChance 0.06
0049|ObjectTemplate.fire.criticalHitDamage 15
0050|ObjectTemplate.fire.fireCost 1
0051|ObjectTemplate.fire.surpressEffectOnFireStart 0
0052|ObjectTemplate.fire.allowZoomOnRof 1
0053|ObjectTemplate.createComponent DefaultAmmoComp
0054|ObjectTemplate.ammo.ammoType 1
0055|ObjectTemplate.ammo.nrOfMags -1
0056|ObjectTemplate.ammo.magSize 8
0057|ObjectTemplate.ammo.reloadTime 2.5
```
```text
0156|ObjectTemplate.collisionGroups 8
0157|ObjectTemplate.material 39
0158|
0159|
0160|ObjectTemplate.timeToLive CRD_NONE/0.35/0/0
0161|ObjectTemplate.material 39
0162|ObjectTemplate.hasOnTimeEffect 1
0163|ObjectTemplate.tracerScaler 8
0164|ObjectTemplate.maxTracerScaler 0.25
0165|ObjectTemplate.minTracerScaler 1
0166|ObjectTemplate.tracerSizeModifier 0.2
0167|ObjectTemplate.tracerTemplate P_tracer2_eu
0168|ObjectTemplate.tracerConvergeDistance -1
0169|ObjectTemplate.tracerInterval 0
0170|ObjectTemplate.localPredictOnClient 1
0171|ObjectTemplate.initialMinDamage 5
0172|ObjectTemplate.mediumMinDamage 15
0173|ObjectTemplate.longMinDamage 21
0174|ObjectTemplate.initialMaxDamage 7
0175|ObjectTemplate.mediumMaxDamage 21
0176|ObjectTemplate.longMaxDamage 24
0177|ObjectTemplate.mediumDistance 30
0178|ObjectTemplate.longDistance 50
0179|ObjectTemplate.damageOwner 1
```

## E28 — Thompson visual não equivale a arma completa
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Weapons_server.zip!handheld/bri_smg_thompson/BRI_SMG_thompson.con`  
Linhas totais da fonte lida: 7. Numeração abaixo é da fonte, não do Markdown.
```text
0001|GeometryTemplate.create BundledMesh bri_smg_thompson
0002|
0003|ObjectTemplate.create GenericFireArm bri_smg_thompson
0004|ObjectTemplate.saveInSeparateFile 1
0005|ObjectTemplate.creator DICE-DMOD2:dmod
0006|ObjectTemplate.geometry bri_smg_thompson
0007|
```

## E29 — mapeamento de armas para estatísticas
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/python/WeaponsDB.py`  
Linhas totais da fonte lida: 1500. Numeração abaixo é da fonte, não do Markdown.
```text
0001|# This file was auto-generated with BFHConverter
0002|# Date: 2014-11-04 16:04:11
0003|import host
0004|import string
0005|
0006|# WeaponTemplate class
0007|class WeaponTemplate:
0008|    def __init__( self, id, assetid, name, type, commando, soldier, gunner ):
0009|        self.id = id
0010|        self.assetid = assetid
0011|        self.name = name
0012|        self.type = type
0013|        self.commando = commando
0014|        self.soldier = soldier
0015|        self.gunner = gunner
0016|
0017|# Weapon types
0018|WEAPON_TYPE_SMG = 0
0019|WEAPON_TYPE_ANTITANK = 1
0020|WEAPON_TYPE_SHOTGUN = 2
```
```text
0517|    WEAPON_GER_SMG_SR_SKIN2 : WeaponTemplate( WEAPON_GER_SMG_SR_SKIN2, 3169, 'ger_smg_sr_skin2', WEAPON_TYPE_SMG, True, True, True ), 
0518|    WEAPON_GER_GL_GREENMANGAMING : WeaponTemplate( WEAPON_GER_GL_GREENMANGAMING, 3283, 'ger_gl_greenmangaming', WEAPON_TYPE_ANTITANK, True, True, True ), 
0519|    WEAPON_BRI_SMG_SR_SKIN2 : WeaponTemplate( WEAPON_BRI_SMG_SR_SKIN2, 3164, 'bri_smg_sr_skin2', WEAPON_TYPE_SMG, True, True, True ), 
0520|    WEAPON_GER_SHOTGUN_SPORT : WeaponTemplate( WEAPON_GER_SHOTGUN_SPORT, 3268, 'ger_shotgun_sport', WEAPON_TYPE_SHOTGUN, True, True, True ), 
0521|    WEAPON_BRI_AT_ANTIAIR : WeaponTemplate( WEAPON_BRI_AT_ANTIAIR, 3225, 'bri_at_antiair', WEAPON_TYPE_ANTITANK, True, True, True ), 
0522|    WEAPON_GER_BRI_SMG_SR_BC2_GOLD : WeaponTemplate( WEAPON_GER_BRI_SMG_SR_BC2_GOLD, 3374, 'ger_bri_smg_sr_bc2_gold', WEAPON_TYPE_SMG, True, True, True ), 
0523|    WEAPON_BRI_GL_GAMESTOP : WeaponTemplate( WEAPON_BRI_GL_GAMESTOP, 3237, 'bri_gl_gamestop', WEAPON_TYPE_ANTITANK, True, True, True ), 
0524|    WEAPON_GER_BRI_MG_DEFAULT : WeaponTemplate( WEAPON_GER_BRI_MG_DEFAULT, 3044, 'ger_bri_mg_default', WEAPON_TYPE_MG, True, True, True ), 
0525|    WEAPON_BRI_GER_MG_DEFAULT : WeaponTemplate( WEAPON_BRI_GER_MG_DEFAULT, 3057, 'bri_ger_mg_default', WEAPON_TYPE_MG, True, True, True ), 
0526|    WEAPON_GER_SRIFLE_DEFAULT_PLUS : WeaponTemplate( WEAPON_GER_SRIFLE_DEFAULT_PLUS, 3024, 'ger_srifle_default_plus', WEAPON_TYPE_SNIPERRIFLE, True, True, True ), 
0527|    WEAPON_GER_PISTOL_BURST_SKIN2 : WeaponTemplate( WEAPON_GER_PISTOL_BURST_SKIN2, 3167, 'ger_pistol_burst_skin2', WEAPON_TYPE_PISTOL, True, True, True ), 
0528|    WEAPON_GER_BRI_MG_LR : WeaponTemplate( WEAPON_GER_BRI_MG_LR, 3049, 'ger_bri_mg_lr', WEAPON_TYPE_MG, True, True, True ), 
0529|    WEAPON_GER_SMG_LASER_MR : WeaponTemplate( WEAPON_GER_SMG_LASER_MR, 3241, 'ger_smg_laser_mr', WEAPON_TYPE_SMG, True, True, True ), 
```

## E30 — Willys estrutura física
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Vehicles_server.zip!bri_jeep_willys/bri_jeep_willys.con`  
Linhas totais da fonte lida: 96. Numeração abaixo é da fonte, não do Markdown.
```text
0001|GeometryTemplate.create BundledMesh bri_jeep_willys
0002|CollisionManager.createTemplate bri_jeep_willys
0003|
0004|ObjectTemplate.create PlayerControlObject bri_jeep_willys
0005|ObjectTemplate.saveInSeparateFile 1
0006|ObjectTemplate.creator DICE-DMOD2:dmod
0007|ObjectTemplate.collisionMesh bri_jeep_willys
0008|ObjectTemplate.mapMaterial 0 Metal 4500
0009|ObjectTemplate.mapMaterial 1 glassHeadLights 4500
0010|ObjectTemplate.mapMaterial 2 thinMetal 4500
0011|ObjectTemplate.mapMaterial 3 rubber 4550
0012|ObjectTemplate.mapMaterial 4 ClothSeat 4500
0013|ObjectTemplate.mapMaterial 5 wreck 60
0014|ObjectTemplate.mapMaterial 6 HardPlastic 4500
0015|ObjectTemplate.mapMaterial 7 springMaterial 4500
0016|ObjectTemplate.hasCollisionPhysics 1
0017|ObjectTemplate.physicsType 3
0018|ObjectTemplate.hasMobilePhysics 1
0019|ObjectTemplate.geometry bri_jeep_willys
0020|ObjectTemplate.addTemplate Willys_SteeringWheel
0021|ObjectTemplate.setPosition -0.3751/0.7685/-0.0024
0022|ObjectTemplate.setRotation 0/-40.5690/0
0023|ObjectTemplate.addTemplate Willys_Engine
0024|ObjectTemplate.setPosition 0/0.1266/0
```
```text
0089|ObjectTemplate.create Spring Willys_Wheel_Back_Right
0090|ObjectTemplate.collisionPart 10
0091|ObjectTemplate.hasCollisionPhysics 1
0092|ObjectTemplate.physicsType 3
0093|ObjectTemplate.hasMobilePhysics 1
0094|ObjectTemplate.geometryPart 10
0095|
0096|include bri_jeep_willys.tweak
```

## E31 — Willys tuning motor
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Vehicles_server.zip!bri_jeep_willys/bri_jeep_willys.tweak`  
Linhas totais da fonte lida: 560. Numeração abaixo é da fonte, não do Markdown.
```text
0008|ObjectTemplate.networkableInfo BasicInfo
0009|ObjectTemplate.saveInSeparateFile 1
0010|ObjectTemplate.castsDynamicShadow 1
0011|ObjectTemplate.cullRadiusScale 2.5
0012|ObjectTemplate.defaultCameraMode CVMChase
0013|rem ---BeginComp:Armor ---
0014|ObjectTemplate.createComponent Armor
0015|ObjectTemplate.armor.maxHitPoints 120
0016|ObjectTemplate.armor.hitPoints 120
```
```text
0187|ObjectTemplate.setMaxSpeed 0/0/10000
0188|ObjectTemplate.setAcceleration 0/0/18
0189|ObjectTemplate.setInputToRoll PIThrottle
0190|ObjectTemplate.setAutomaticReset 1
0191|ObjectTemplate.setEngineType c_ETNewCar2
0192|ObjectTemplate.setTorque 800
0193|ObjectTemplate.setDifferential 20
0194|ObjectTemplate.numberOfGears 2
0195|ObjectTemplate.setGearUp 0.1
0196|ObjectTemplate.setGearDown 0.9
0197|ObjectTemplate.setGearChangeTime 0.8
0198|ObjectTemplate.setGearRatios .8 0.6 0.5 0.3 0.2
0199|ObjectTemplate.spinWhenNoEngineInAir 1
0200|ObjectTemplate.newCar2.minRpm 50
0201|ObjectTemplate.newCar2.maxRpm 5500
0202|ObjectTemplate.newCar2.useClutchedTorque 1
0203|ObjectTemplate.newCar2.wheelInertia 2
0204|ObjectTemplate.newCar2.engineFeedbackMod 0.2
0205|ObjectTemplate.newCar2.brakeTorque 2500
0206|ObjectTemplate.newCar2.engineBrakeTorque 600
0207|ObjectTemplate.newCar2.frictionTorque 100
```

## E32 — Sherman autoridade de física e HP
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Vehicles_server.zip!bri_tank_sherman/bri_tank_sherman.tweak`  
Linhas totais da fonte lida: 882. Numeração abaixo é da fonte, não do Markdown.
```text
0009|ObjectTemplate.activeSafe PlayerControlObject bri_tank_sherman
0010|ObjectTemplate.creator DICE-DMOD2:dmod
0011|ObjectTemplate.modifiedByUser "mandrews"
0012|ObjectTemplate.setNetworkableInfo GroundPhysicsNodeInfo
0013|ObjectTemplate.saveInSeparateFile 1
0014|ObjectTemplate.castsDynamicShadow 1
0015|ObjectTemplate.cullRadiusScale 2.5
0016|ObjectTemplate.defaultCameraMode CVMChase
0017|rem ---BeginComp:Armor ---
0018|ObjectTemplate.createComponent Armor
0019|ObjectTemplate.armor.maxHitPoints 180
0020|ObjectTemplate.armor.hitPoints 180
```
```text
0138|ObjectTemplate.activeSafe RotationalBundle BRI_Tank_Sherman_Turret
0139|ObjectTemplate.setNetworkableInfo BasicInfo
0140|ObjectTemplate.hasMobilePhysics 1
0141|ObjectTemplate.hasCollisionPhysics 1
0142|ObjectTemplate.physicsType Mesh
0143|rem -------------------------------------
0144|ObjectTemplate.addTemplate S_BRI_Tank_Sherman_Turret_RotationRpm
0145|rem -------------------------------------
0146|ObjectTemplate.setMinRotation 0/-45/0
0147|ObjectTemplate.setMaxRotation 0/45/0
0148|ObjectTemplate.setMaxSpeed 50/0/0
0149|ObjectTemplate.setAcceleration 200/0/0
0150|ObjectTemplate.setInputToYaw PIMouseLookX
```
```text
0173|ObjectTemplate.addTemplate S_BRI_Tank_Sherman_Barrel_Base_RotationRpm
0174|ObjectTemplate.addTemplate BRI_Tank_Sherman_DriverCamera
0175|ObjectTemplate.setRotation 0/6/0
0176|rem -------------------------------------
0177|ObjectTemplate.setMinRotation 0/-15/0
0178|ObjectTemplate.setMaxRotation 0/12/0
0179|ObjectTemplate.setMaxSpeed 0/20/0
0180|ObjectTemplate.setAcceleration 0/200/0
0181|ObjectTemplate.setInputToPitch PIMouseLookY
0182|ObjectTemplate.ignoreParentRotation 1/1/1
0183|
0184|ObjectTemplate.activeSafe Sound S_BRI_Tank_Sherman_Barrel_Base_RotationRpm
0185|
0186|ObjectTemplate.activeSafe GenericFireArm BRI_Tank_Sherman_Barrel
```

## E33 — Spitfire HP e entrada
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Vehicles_server.zip!bri_plane_spitfire/bri_plane_spitfire.tweak`  
Linhas totais da fonte lida: 924. Numeração abaixo é da fonte, não do Markdown.
```text
0012|ObjectTemplate.setNetworkableInfo BasicInfo
0013|ObjectTemplate.saveInSeparateFile 1
0014|ObjectTemplate.castsDynamicShadow 1
0015|ObjectTemplate.cullRadiusScale 2.5
0016|ObjectTemplate.defaultCameraMode CVMChase
0017|rem ---BeginComp:Armor ---
0018|ObjectTemplate.createComponent Armor
0019|ObjectTemplate.armor.maxHitPoints 190
0020|ObjectTemplate.armor.hitPoints 190
```
```text
0328|ObjectTemplate.create EntryPoint BRI_Plane_Spitfire_DriverEntry
0329|ObjectTemplate.createdInEditor 1
0330|ObjectTemplate.hasMobilePhysics 0
0331|ObjectTemplate.setEntryRadius 5
0332|
0333|ObjectTemplate.create Engine bri_plane_spitfire_dummyengine
0334|ObjectTemplate.setNetworkableInfo BasicInfo
0335|ObjectTemplate.createdInEditor 1
0336|ObjectTemplate.hasMobilePhysics 1
```

## E34 — Sikorsky HP, passageiros e tipo
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Vehicles_server.zip!bri_helicopter_sikorsky/bri_helicopter_sikorsky.tweak`  
Linhas totais da fonte lida: 890. Numeração abaixo é da fonte, não do Markdown.
```text
0020|ObjectTemplate.activeSafe PlayerControlObject bri_helicopter_sikorsky
0021|ObjectTemplate.creator DSU-1:dsu
0022|ObjectTemplate.modifiedByUser "ojansson"
0023|ObjectTemplate.setNetworkableInfo BasicInfo
0024|ObjectTemplate.saveInSeparateFile 1
0025|ObjectTemplate.castsDynamicShadow 1
0026|rem ---BeginComp:Armor ---
0027|ObjectTemplate.createComponent Armor
0028|ObjectTemplate.armor.maxHitPoints 190
0029|ObjectTemplate.armor.hitPoints 190
```
```text
0140|ObjectTemplate.addTemplate bri_helicopter_sikorsky_Rudder
0141|ObjectTemplate.setPosition 0/0/-2.09141
0142|ObjectTemplate.setRotation 0/-0/90
0143|ObjectTemplate.addTemplate bri_helicopter_sikorsky_EntryPoint
0144|ObjectTemplate.setPosition 0/-0.127027/2.50642
0145|ObjectTemplate.addTemplate bri_helicopter_sikorsky_EntryPoint2
0146|ObjectTemplate.setPosition 0/0.826679/-1.10346
0147|ObjectTemplate.addTemplate HeatObject
0148|ObjectTemplate.addTemplate bri_helicopter_sikorsky_miniguns
0149|ObjectTemplate.setRotation 0/2/0
0150|ObjectTemplate.addTemplate bri_helicopter_sikorsky_mainrotor
0151|ObjectTemplate.setPosition 0/0.89673/0.93019
0152|ObjectTemplate.addTemplate bri_helicopter_sikorsky_tailrotor
0153|ObjectTemplate.setPosition 0.18692/0.47338/-3.54908
0154|ObjectTemplate.addTemplate bri_helicopter_sikorsky_leftpassenger
0155|ObjectTemplate.setPosition -1/-0.55/0.1
0156|ObjectTemplate.setRotation -90/-0/0
0157|ObjectTemplate.addTemplate bri_helicopter_sikorsky_rightpassenger
0158|ObjectTemplate.setPosition 1/-0.55/0.1
```
```text
0168|ObjectTemplate.seatInformation bri_helicopter_sikorsky 0/-0.1/1.8 0/-0/0
0169|ObjectTemplate.seatAnimationSystem Objects/soldiers/character3p/Animations/vehicles/3p_driver_animSys.inc
0170|ObjectTemplate.soundFilter heli
0171|ObjectTemplate.sprintFactor 0
0172|ObjectTemplate.vehicleCategory VCAir
0173|ObjectTemplate.setVehicleType VTHelicopterAttack
```

## E35 — progressão depende de host nativo
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/python/bf2/stats/rank.py`  
Linhas totais da fonte lida: 90. Numeração abaixo é da fonte, não do Markdown.
```text
0016|	if status == bf2.GameStatus.Playing:
0017|		if g_debug: print "RANK.PY: onGameStatusChanged - bf2.GameStatus.Playing" + str( status )
0018|		host.registerHandler( 'PlayerXP', onPlayerXPChanged )
0019|		
0020|def getRankXP( rank ):
0021|	if rank <= 0 or rank > host.pers_getNumRanks():
0022|		return 0
0023|	return host.pers_getRankExperience( rank );
```
```text
0036|	# add amount to uploaded xp value
0037|	if player.stats.trackXP:
0038|		player.stats.xp += xpchange
0039|		player.stats.roundXP += xpchange
0040|		player.stats.roundBonusXP += bonusXP
0041|	
0042|	#FIXME: need to loop until xpleft < xpcap
0043|	xpcap = getRankXP( player.score.rank )
0044|	if xpcap > 0:
0045|		xpleft = player.score.experienceScore - xpcap
0046|		if xpleft > 0:
0047|			nextRank = player.score.rank + 1
0048|			rankUp( player, nextRank, xpleft )
```
```text
0067|	vp = host.ss_getParam('lvlvp')
0068|	if vp > 0:
0069|		print "Rewarding %d valor point to %s for reaching level %d" % ( vp, player.getName(), rank )
0070|		player.stats.giveValorPoints( vp )
0071|	
0072|	# reward one hero point every 2 levels
0073|	hp = 0
0074|	if rank % 2 == 0:
0075|		hp = 1
0076|		print "Rewarding %d hero point to %s for reaching level %d" % ( hp, player.getName(), rank )
0077|		player.stats.giveHeroPoints( hp )
0078|		
0079|	# Send game event
0080|	bf2.gameLogic.sendRankEvent( player, rank, player.score.score, vp, hp )
0081|	
0082|	# deltas uploaded to backend
0083|	player.stats.rank += rankdelta
0084|	player.stats.xp = xpdelta
0085|		
0086|	# absolute values displayed in the game clients
0087|	player.score.experienceScore = xpdelta
0088|	player.score.rank = rank
```

## E36 — prestígio não é tabela completa de XP
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Settings/RankSettings.con`  
Linhas totais da fonte lida: 19. Numeração abaixo é da fonte, não do Markdown.
```text
0001|
0002|rankSettings.setPrestigeLevel 0	0
0003|rankSettings.setPrestigeLevel 1	1600
0004|rankSettings.setPrestigeLevel 2	1600
0005|rankSettings.setPrestigeLevel 3	1600
0006|rankSettings.setPrestigeLevel 4	1600
0007|rankSettings.setPrestigeLevel 5	1600
0008|rankSettings.setPrestigeLevel 6	1600
0009|rankSettings.setPrestigeLevel 7	1600
0010|rankSettings.setPrestigeLevel 8	1600
0011|rankSettings.setPrestigeLevel 9	1600
0012|rankSettings.setPrestigeLevel 10 1600
0013|rankSettings.setPrestigeLevel 11 1600
0014|rankSettings.setPrestigeLevel 12 1600
0015|rankSettings.setPrestigeLevel 13 1600
0016|
0017|rankSettings.setMaxPrestigeRotations 100
0018|rankSettings.setMinLevelToActivatePrestige 10
0019|rankSettings.setPrestigePercentAwardedOnDamage 0.1
```

## E37 — XP/VP boosters descritos no XML
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Items_server.zip!Boosters.xml`  
Linhas totais da fonte lida: 36. Numeração abaixo é da fonte, não do Markdown.
```text
0001|<boosters>
0002|	<!-- XP Booster (+200%) -->
0003|	<item id="9000">
0004|		<name>XPBooster</name>
0005|		<values>
0006|			<mod>2.00</mod>
0007|		</values>
0008|		<minLevel>1</minLevel>
0009|	</item>
0010|	<!-- Valor Points Booster (+200%) -->
0011|	<item id="9005">
0012|		<name>VPBooster</name>
0013|		<values>
0014|			<mod>2.00</mod>
0015|		</values>
0016|		<minLevel>1</minLevel>
0017|	</item>
0018|
0019|	<!-- PP Booster (+50%) -->
0020|	<item id="9010">
0021|		<name>PPBooster</name>
0022|		<values>
0023|			<mod>2.00</mod>
0024|		</values>
0025|		<minLevel>1</minLevel>
0026|	</item>
0027|	
0028|	<item id="9020">  <!-- Item_FireProofPants -->
0029|		<consumable>true</consumable>
0030|	</item>
0031|
0032|	<item id="9040">  <!-- Item_IncreaseHPLimit -->
0033|		<consumable>false</consumable>
0034|	</item>
```

## E38 — HUD carrega componentes
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Menu_server.zip!HUD/HudSetup/HudSetupMain.con`  
Linhas totais da fonte lida: 19. Numeração abaixo é da fonte, não do Markdown.
```text
0001|rem ** Set up HUD **
0002|
0003|run GeneralHudSettings.con
0004|
0005|run "Weapons/HudSetupWeapons.con"
0006|run "Vehicles/HudSetupPlayerNames.con"
0007|run "Vehicles/HudSetupVehicles.con"
0008|run "HudElementsIngameStore.con"
0009|run "Basic/HudSetupBasic.con"
0010|run "SpawnInterface/HudSetupSpawnInterface.con"
0011|run "HudElementsKilled.con"
0012|run "Communication/HudElementsPersonalMessage.con"
0013|run "Communication/HudSetupCommunication.con"
0014|run "HudElementsScoring.con"
0015|run "HudElementsHelp.con"
0016|run "HudElementsLast.con"
0017|run "HudElementsScoreboard.con"
0018|run "HudElementsTutorial.con"
0019|run "HudElementsReactiveAbilities.con"
```

## E39 — loja e anúncios via HUD/WebView
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Menu_server.zip!HUD/HudSetup/HudElementsIngameStore.con`  
Linhas totais da fonte lida: 105. Numeração abaixo é da fonte, não do Markdown.
```text
0021|StoreAds.registerContextualAd		GenericDeath "WEST_InGame_Store_Ad_Tonic_Generic" 2153
0022|StoreAds.registerContextualAd		GenericDeath "WEST_InGame_Store_Ad_HPLimitIncrease_Generic" 9040
0023|StoreAds.registerContextualAd		GenericDeath "WEST_InGame_Store_Ad_XPBoost_Generic" 9000
0024|StoreAds.registerContextualAd		GenericDeath "WEST_InGame_Store_Ad_Bandage_Generic" 2005
0025|StoreAds.registerContextualAd		GenericDeath "WEST_InGame_Store_Ad_Wrench_Generic" 2150
0026|StoreAds.registerContextualAd		GenericDeath "WEST_InGame_Store_Ad_VPBoost_Generic" 9005
0027|StoreAds.registerContextualAd		DieFromBurningBullet "WEST_InGame_Store_Ad_FireSuppression_Burning" 9020
0028|StoreAds.registerContextualAd		DieFromBurningBullet "WEST_InGame_Store_Ad_Bandage_Burning" 2005
0029|StoreAds.registerContextualAd		DieFromBurningBullet "WEST_InGame_Store_Ad_HPLimitIncrease_Burning" 9040
0030|StoreAds.registerContextualAd		DieFromBurningBullet "WEST_InGame_Store_Ad_Tonic_Burning" 2153
0031|StoreAds.registerContextualAd		DieFromBurningBullet "WEST_InGame_Store_Ad_VPBoost_Burning" 9005
0032|StoreAds.registerContextualAd		DieTooMuch "WEST_InGame_Store_Ad_Bandage_DieMuch" 2005
0033|StoreAds.registerContextualAd		DieTooMuch "WEST_InGame_Store_Ad_HPLimitIncrease_DieMuch" 9040
0034|StoreAds.registerContextualAd		DieTooMuch "WEST_InGame_Store_Ad_Tonic_Burning" 2153
0035|StoreAds.registerContextualAd		DieTooMuch "WEST_InGame_Store_Ad_VPBoost_DieMuch" 9005
0036|StoreAds.registerContextualAd		ItemExpireSoon "WEST_InGame_Store_Ad_ExpireSoon" 0
0037|StoreAds.registerContextualAd		ItemLowUseCount "WEST_InGame_Store_Ad_Bandage_LowUse" 2005
0038|StoreAds.registerContextualAd		ItemLowUseCount "WEST_InGame_Store_Ad_LowUse" 0
```
```text
0058|rem ---------------------------- Ingame Store -------------------------------------------
0059|
0060|hudBuilder.createTransformNode		IngameHud IngameStore 0 0 800 600
0061|hudBuilder.setNodeShowVariable		ShowIngameStore
0062|hudBuilder.setTransformNodeLayer	2
0063|hudBuilder.setNodeColor				1 1 1 1
0064|
0065|hudBuilder.createPictureNode 		IngameStore BlackBackground 0 0 800 600
0066|hudBuilder.setPictureNodeTexture 	Ingame/GeneralIcons/full.tga
0067|hudBuilder.setNodeColor				0 0 0 0.5
0068|hudBuilder.setNodeInTime 			0.1
0069|hudBuilder.setNodeOutTime 			0
0070|hudBuilder.addNodeAlphaShowEffect
0071|
0072|
0073|hudBuilder.createPictureNode 		IngameStore StoreFrame 516 85 279 456
0074|hudBuilder.setPictureNodeTexture 	Ingame/Store/store-background.dds
0075|
0076|hudBuilder.createWebViewNode		IngameStore IngameStoreContent 518 122 267 414 344 532
0077|hudBuilder.setNodeColor				1 1 1 1
```
```text
0091|hudBuilder.setButtonNodeConCmd		"store.show 0" 3
0092|hudBuilder.setButtonNodeConCmd		"sound.playSound rosePress" 0
0093|
0094|rem ----- store inventory refresh status message above equipment bar ------
0095|
0096|store.setSuccessColor 			0.1 0.9 0.1
0097|store.setErrorColor 			0.9 0.1 0.1
0098|store.setStatusTextDuration		3
0099|
0100|hudBuilder.createTextNode		IngameHud InventoryRefreshStatusTextNode 0 518 800 20
0101|hudBuilder.setNodeShowVariable		ShowInventoryRefreshStatusText
0102|hudBuilder.setTextNodeStyle		Fonts/ingameChatFontLocalOutline_8.dif 0
0103|hudBuilder.setTextNodeStringVariable	InventoryRefreshStatusText
0104|hudBuilder.setNodeRGBVariables		InventoryRefreshStatusColorR InventoryRefreshStatusColorG InventoryRefreshStatusColorB
```

## E40 — ícones e layout de habilidades reativas
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Menu_server.zip!HUD/HudSetup/HudElementsReactiveAbilities.con`  
Linhas totais da fonte lida: 54. Numeração abaixo é da fonte, não do Markdown.
```text
0002|reactiveAbilities.setXPos 		135
0003|reactiveAbilities.setStartYPos		605
0004|reactiveAbilities.addYpos 		565
0005|reactiveAbilities.addYpos 		530
0006|reactiveAbilities.addYpos 		495
0007|reactiveAbilities.addYpos 		460
0008|reactiveAbilities.addYpos 		425
0009|reactiveAbilities.setMovementSpeed 	10
0010|
0011|rem ------------------------------- Reactive abilities hud items --------------------------------
0012|
0013|hudBuilder.createTransformNode		Global ReactiveAbilities 0 0 800 600
0014|hudBuilder.setTransformNodeLayer	1
0015|
0016|
0017|hudBuilder.createTransformNode		ReactiveAbilities Ability 0 0 800 600
0018|hudBuilder.setTransformNodeLayer	1
0019|
0020|hudBuilder.createPictureNode 		Ability AbilityPic0 135 565 40 25 
0021|hudBuilder.setPictureNodeVariableTexture AbilityIcon0
0022|hudBuilder.setNodeShowVariable		AbilityShow0
0023|hudBuilder.setNodePosVariable 		0 XPos0
0024|hudBuilder.setNodePosVariable 		1 YPos0
```

## E41 — bots singleplayer definidos
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/AI/AIDefault.ai`  
Linhas totais da fonte lida: 38. Numeração abaixo é da fonte, não do Markdown.
```text
0005|aiSettings.setNSides 2
0006|aiSettings.setAutoSpawnBots 1
0007|aiSettings.setMaxNAutoControllers 256
0008|
0009|
0010|aiSettings.maxBotsIncludeHumans 1
0011|aiSettings.setMaxNBots 16
0012|aiSettings.setBotSkill 0.4
```
```text
0028|run BotNames.ai
0029|
0030|aiSettings.setInformationGridDimension 32
0031|
0032|aiSettings.setDiscoverCloakedEnemiesDistance 3.0
0033|
0034|
0035|run AIPathFinding.ai
0036|run AutoControllers.ai
```

## E42 — bots multiplayer desabilitados na configuração
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/AI/AIDefaultMultiplayer.ai`  
Linhas totais da fonte lida: 15. Numeração abaixo é da fonte, não do Markdown.
```text
0001|rem *****************************************************************************************
0002|rem AIDefaultMultiplayer.ai ****************************************************************************
0003|rem *****************************************************************************************
0004|
0005|aiSettings.setNSides 2
0006|aiSettings.setAutoSpawnBots 0
0007|
0008|aiSettings.overrideMenuSettings 1
0009|aiSettings.setMaxNBots 0
0010|aiSettings.setMaxNAutoControllers 256
0011|
0012|aiSettings.setInformationGridDimension 32
0013|
0014|
0015|run AutoControllers.ai
```

## E43 — categorias de networking e prediction
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Objects/Common_server.zip!Networkables.con`  
Linhas totais da fonte lida: 56. Numeração abaixo é da fonte, não do Markdown.
```text
0001|rem *** FirearmsInfo ***
0002|NetworkableInfo.createNewInfo HandFireArmsInfo
0003|NetworkableInfo.setPredictionMode PMNone
0004|NetworkableInfo.setForceNetworkableId 1
0005|
0006|rem *** Basic ***
0007|NetworkableInfo.createNewInfo BasicInfo
0008|NetworkableInfo.setPredictionMode PMLinear
0009|
0010|rem *** Spring ***
0011|NetworkableInfo.createNewInfo SpringInfo
0012|NetworkableInfo.setPredictionMode PMNone
0013|NetworkableInfo.setIsUnique 1
0014|
0015|rem *** Kit ***
0016|NetworkableInfo.createNewInfo KitInfo
0017|NetworkableInfo.setPredictionMode PMNone
0018|
0019|rem *** ControlPointnfo ***
0020|NetworkableInfo.createNewInfo ControlPointInfo
0021|NetworkableInfo.setBasePriority c_NIGhostAlways
0022|NetworkableInfo.setPredictionMode PMNone
0023|
0024|rem *** Projectile ***
0025|NetworkableInfo.createNewInfo ProjectileInfo
0026|NetworkableInfo.setPredictionMode PMLinear
0027|
0028|rem *** Always ghost no prediction ***
0029|NetworkableInfo.createNewInfo GhostAlwaysWOPrediction
0030|NetworkableInfo.setBasePriority c_NIGhostAlways
0031|NetworkableInfo.setPredictionMode PMNone
0032|
0033|rem *** Always ghost linear prediction ***
0034|NetworkableInfo.createNewInfo GhostAlwaysWithPrediction
0035|NetworkableInfo.setBasePriority c_NIGhostAlways
0036|NetworkableInfo.setPredictionMode PMLinear
```
```text
0042|rem *** DestroyableObjectInfo ***
0043|NetworkableInfo.createNewInfo DestroyableObjectInfo
0044|NetworkableInfo.setBasePriority c_NIGhostAlways
0045|NetworkableInfo.setPredictionMode PMNone
0046|
0047|rem *** GroundPhysicsNodeInfo ***
0048|NetworkableInfo.createNewInfo GroundPhysicsNodeInfo
0049|NetworkableInfo.setPredictionMode PMLinear
0050|
0051|rem *** AirPhysicsNodeInfo ***
0052|NetworkableInfo.createNewInfo AirPhysicsNodeInfo
0053|NetworkableInfo.setPredictionMode PMLinear
0054|
0055|NetworkableInfo.createNewInfo TvProjectileInfo
0056|NetworkableInfo.setPredictionMode PMLinear
```

## E44 — ajustes de bandwidth/jitter, não protocolo
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/BandwidthOptimizationSettings.con`  
Linhas totais da fonte lida: 24. Numeração abaixo é da fonte, não do Markdown.
```text
0001|SettingsManager.boolSet		GSVariableGhostUpdate 			0
0002|SettingsManager.intSet		GSDefaultJitterCompensation 		133
0003|SettingsManager.floatSet	GSOptimizeYThreshold 			0.9
0004|
0005|SettingsManager.floatSet	BWOPCORate 				0.0
0006|SettingsManager.floatSet	BWOPlayerSyncRate 			0.0
0007|
0008|SettingsManager.boolSet		BWOUseOptimizedSoldierNetworkable 	1
0009|SettingsManager.boolSet		BWOUseOptimizedSONetworkable 		0
0010|
0011|SettingsManager.floatSet	BWOFullRateFOV				0.6
0012|SettingsManager.U32Set		BWOMousemovementThreshold		50
0013|
0014|	
0015|SettingsManager.floatSet		BWOMinRateSoldier		1.0
0016|SettingsManager.floatSet		BWOMediumRateSoldier		3.0
0017|SettingsManager.floatSet		BWOMinRateLandVehicle		1.0
0018|SettingsManager.floatSet		BWOMediumRateLandVehicle	5.0
0019|SettingsManager.floatSet		BWOMinRateAirPlane		2.0
0020|SettingsManager.floatSet		BWOMediumRateAirPlane		8.0
0021|
0022|SettingsManager.floatSet		BWOMinRateDistanceSoldier		15.0
0023|SettingsManager.floatSet		BWOMinRateDistanceLandVehicle		40.0
0024|SettingsManager.floatSet		BWOMinRateDistanceAirplane		100.0
```

## E45 — interface Python para motor nativo
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/python/bf2/GameLogic.py`  
Linhas totais da fonte lida: 90. Numeração abaixo é da fonte, não do Markdown.
```text
0004|import host
0005|
0006|class GameLogic:
0007|	def __init__(self):
0008|		print "GameLogic created"
0009|
0010|	def getModDir(self): return host.sgl_getModDirectory()
0011|	def getMapName(self): return host.sgl_getMapName()
0012|	def getWorldSize(self): return host.sgl_getWorldSize()
0013|	def getTeamName(self, team): return host.sgl_getParam('teamName', team, 0)
0014|	def isAIGame(self): return host.sgl_getIsAIGame()
0015|	def getOverlayDir(self): return host.sgl_getOverlayDirectory()
0016|
0017|	def sendClientCommand(self, playerId, command, args): return host.sgl_sendPythonEvent(playerId, command, args)
0018|	def sendGameEvent(self, player, event, data): return host.sgl_sendGameLogicEvent(player.index, event, data)
0019|	def sendPrestigeLevelEvent(self, player, prestigeLevel, prestigeRotation): return host.sgl_sendPrestigeLevelEvent(player.index, prestigeLevel, prestigeRotation)
0020|	def sendMedalEvent(self, player, type, value, points, credits): return host.sgl_sendMedalEvent(player.index, type, value, points, credits)
0021|	def sendRankEvent(self, player, rank, score, vp, hp): return host.sgl_sendRankEvent(player.index, rank, score, vp, hp)
0022|	def sendHudEvent(self, player, event, data): return host.sgl_sendHudEvent(player.index, event, data)
0023|
0024|	def sendServerMessage(self, playerId, message): return host.sgl_sendTextMessage(playerId, 10, 1, message, 0)
0025|#	def sendMessage2Player(self, playerId, channel, type, message): return host.sgl_sendTextMessage(playerId, channel, type, message, 0)
0026|
0027|	def getTicketState(self, team): return host.sgl_getParam('ticketState', team, 0)
0028|	def setTicketState(self, team, value): return host.sgl_setParam('ticketState', team, value, 0)
0029|
0030|	def getTickets(self, team): return host.sgl_getParam('tickets', team, 0)
0031|	def setTickets(self, team, value): return host.sgl_setParam('tickets', team, value, 0)
0032|
0033|	def getDefaultTickets(self, team): return host.sgl_getParam('startTickets', team, 0)
0034|
0035|	def getTicketUpdateInterval(self): return host.sgl_getParam('ticketUpdateInterval', 0, 0)
0036|
0037|	def getTicketChangePerSecond(self, team): return host.sgl_getParam('ticketChangePerSecond', team, 0, 0)
0038|	def setTicketChangePerSecond(self, team, value): return host.sgl_setParam('ticketChangePerSecond', team, value, 0)
```
```text
0060|	def canGivePP(self): return host.sgl_getParam('cap.pp', 0, 0)
0061|	def canGiveVP(self): return host.sgl_getParam('cap.vp', 0, 0)
0062|	def canGiveHP(self): return host.sgl_getParam('cap.hp', 0, 0)
0063|	def canGiveXP(self): return host.sgl_getParam('cap.xp', 0, 0)
0064|	def canProgressOnMissions(self): return host.sgl_getParam('cap.missions', 0, 0)
```

## E46 — headers de shaders e menus (leitura binária pequena)
Cada entrada foi aberta pelo ZIP; só os primeiros 128 bytes de DFM foram lidos. Shaders amostrados são pequenos; os bytes abaixo vêm da saída descomprimida do ZIP e não de conteúdo textual recuperado.

| ZIP!entrada | Bytes do membro | Primeiros 32 bytes em hex |
|---|---:|---|
| `Shaders_client.zip!RaShaderBMOutline.fx` | 1931 | `235b0702636702582d27275e4e114e16a555534616a20a070f59a8a9384a5579` |
| `Shaders_client.zip!RaShaderBMActiveCammo.fx` | 1772 | `235b0702636702582d2727eeb1ed40145b11a601a74105f6ff59a27b055f595b` |
| `Shaders_client.zip!TerrainShader.fx` | 5771 | `235b0702636702582d27275e4914451d126314444050f0f608555449015b525b` |
| `Menu_server.zip!External/FlashMenu/mainMenu_west.dfm` | 1467146 | `4dfaa30a01cee60d8badf28d0badf1ed0badcc8a0beef2949234cf017ae1f00d` |
| `Menu_server.zip!External/FlashMenu/endOfRound_west.dfm` | 450680 | `4dfaa30a734df60d8badf28d0badf1ed0badcc230beef2949234cf0110e0f00d` |

Localização comum: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/`. Não foi identificado o formato exato de proteção/codificação; nenhuma conclusão de algoritmo visual foi extraída dos nomes dos shaders.

## E47 — áudio: cabeçalhos e referências reais
Localização: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/mods/bfheroes/Sound_client.zip!`. Cabeçalhos lidos em memória, 128 bytes por amostra; sem reprodução. Ambos começam RIFF/WAVE e chunk fmt de 16 bytes: formato PCM=1, canais=1, sample rate=44100, bits=16.
- `West/Abilities/West_SFX_Ability_Sol_Heal_Activate_01.wav`: 220266 bytes; header64=`52494646625c030057415645666d7420100000000100010044ac0000885801000200100064617461d65b03000000000000000000000000000000000000000000`.
- `West/Abilities/West_SFX_Ability_Com_Stealth_Activate_01.wav`: 151742 bytes; header64=`52494646b650020057415645666d7420100000000100010044ac0000885801000200100064617461005002000000000000000000000001000100020002000200`.

Referências ligando configuração e arquivo WAV: E17 linha de fonte 70 (HealArea); E19 linha de fonte 68 (Stealth).

## Licenças/avisos encontrados: escopo e limitações
Busca por nomes `licen[cs]e|copying|copyright|eula|legal|readme` cobriu o índice externo e os 122 índices internos. Não foi encontrado LICENSE/EULA do jogo em texto pelo nome. Busca de conteúdo em fontes pequenas <=200.000 bytes (`.py/.txt/.con/.tweak/.xml/.htm/.fx/.ai`) dos ZIPs de conteúdo não-map, excluindo pylib, não encontrou concessão de licença (a única ocorrência foi comentário de medalha “Driving License”, irrelevante). Isso é resultado de busca limitado, não garantia de inexistência de termos em binários, fontes maiores, imagens ou distribuição externa.
Avisos/licenças efetivamente lidos no ZIP `RisingHUB/game/pylib-2.3.4.zip` seguem em E48–E52. Apenas cobrem seus componentes. `site.py` linhas 293–296 aponta para URL de licença Python da versão, mas não foi usada a internet nem assumido texto ausente como encontrado.
Imagens de aviso inventariadas em `Menu_client.zip!External/FlashMenu/images/background/`: `copyright.png`, `copyright_dutch.png`, `copyright_french.png`, `copyright_german.png`, `copyright_italian.png`, `copyright_polish.png`, `copyright_portuguese.png`, `copyright_russian.png`, `copyright_spanish.png`, `copyright_turkish.png`. Não foram abertas/OCR nesta pesquisa.

## E48 — robotparser: GPLv2 OU PSF Python 2.2
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/pylib-2.3.4.zip!robotparser.py`  
Linhas totais da fonte lida: 292. Numeração abaixo é da fonte, não do Markdown.
```text
0001|""" robotparser.py
0002|
0003|    Copyright (C) 2000  Bastian Kleineidam
0004|
0005|    You can choose between two licenses when using this package:
0006|    1) GNU GPLv2
0007|    2) PSF license for Python 2.2
0008|
0009|    The robots.txt Exclusion Protocol is implemented as specified in
0010|    http://info.webcrawler.com/mak/projects/robots/norobots-rfc.html
```

## E49 — sre: CNRI Python 1.6
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/pylib-2.3.4.zip!sre.py`  
Linhas totais da fonte lida: 312. Numeração abaixo é da fonte, não do Markdown.
```text
0001|#
0002|# Secret Labs' Regular Expression Engine
0003|#
0004|# re-compatible interface for the sre matching engine
0005|#
0006|# Copyright (c) 1998-2001 by Secret Labs AB.  All rights reserved.
0007|#
0008|# This version of the SRE library can be redistributed under CNRI's
0009|# Python 1.6 license.  For any other use, please contact Secret Labs
0010|# AB (info@pythonware.com).
0011|#
0012|# Portions of this engine have been developed in cooperation with
0013|# CNRI.  Hewlett-Packard provided funding for 1.6 integration and
0014|# other compatibility work.
```

## E50 — tarfile: licença permissiva com aviso obrigatório
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/pylib-2.3.4.zip!tarfile.py`  
Linhas totais da fonte lida: 1938. Numeração abaixo é da fonte, não do Markdown.
```text
0003|#-------------------------------------------------------------------
0004|# tarfile.py
0005|#-------------------------------------------------------------------
0006|# Copyright (C) 2002 Lars Gust�bel <lars@gustaebel.de>
0007|# All rights reserved.
0008|#
0009|# Permission  is  hereby granted,  free  of charge,  to  any person
0010|# obtaining a  copy of  this software  and associated documentation
0011|# files  (the  "Software"),  to   deal  in  the  Software   without
0012|# restriction,  including  without limitation  the  rights to  use,
0013|# copy, modify, merge, publish, distribute, sublicense, and/or sell
0014|# copies  of  the  Software,  and to  permit  persons  to  whom the
0015|# Software  is  furnished  to  do  so,  subject  to  the  following
0016|# conditions:
0017|#
0018|# The above copyright  notice and this  permission notice shall  be
0019|# included in all copies or substantial portions of the Software.
0020|#
0021|# THE SOFTWARE IS PROVIDED "AS  IS", WITHOUT WARRANTY OF ANY  KIND,
0022|# EXPRESS OR IMPLIED, INCLUDING  BUT NOT LIMITED TO  THE WARRANTIES
0023|# OF  MERCHANTABILITY,  FITNESS   FOR  A  PARTICULAR   PURPOSE  AND
0024|# NONINFRINGEMENT.  IN  NO  EVENT SHALL  THE  AUTHORS  OR COPYRIGHT
0025|# HOLDERS  BE LIABLE  FOR ANY  CLAIM, DAMAGES  OR OTHER  LIABILITY,
0026|# WHETHER  IN AN  ACTION OF  CONTRACT, TORT  OR OTHERWISE,  ARISING
0027|# FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
0028|# OTHER DEALINGS IN THE SOFTWARE.
0029|#
```

## E51 — xmlrpclib: termos Secret Labs
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/pylib-2.3.4.zip!xmlrpclib.py`  
Linhas totais da fonte lida: 1358. Numeração abaixo é da fonte, não do Markdown.
```text
0054|# Copyright (c) 1999-2002 by Secret Labs AB.
0055|# Copyright (c) 1999-2002 by Fredrik Lundh.
0056|#
0057|# info@pythonware.com
0058|# http://www.pythonware.com
0059|#
0060|# --------------------------------------------------------------------
0061|# The XML-RPC client interface is
0062|#
0063|# Copyright (c) 1999-2002 by Secret Labs AB
0064|# Copyright (c) 1999-2002 by Fredrik Lundh
0065|#
0066|# By obtaining, using, and/or copying this software and/or its
0067|# associated documentation, you agree that you have read, understood,
0068|# and will comply with the following terms and conditions:
0069|#
0070|# Permission to use, copy, modify, and distribute this software and
0071|# its associated documentation for any purpose and without fee is
0072|# hereby granted, provided that the above copyright notice appears in
0073|# all copies, and that both that copyright notice and this permission
0074|# notice appear in supporting documentation, and that the name of
0075|# Secret Labs AB or the author not be used in advertising or publicity
0076|# pertaining to distribution of the software without specific, written
0077|# prior permission.
0078|#
0079|# SECRET LABS AB AND THE AUTHOR DISCLAIMS ALL WARRANTIES WITH REGARD
0080|# TO THIS SOFTWARE, INCLUDING ALL IMPLIED WARRANTIES OF MERCHANT-
0081|# ABILITY AND FITNESS.  IN NO EVENT SHALL SECRET LABS AB OR THE AUTHOR
0082|# BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY
0083|# DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
0084|# WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS
0085|# ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE
0086|# OF THIS SOFTWARE.
```

## E52 — compiler transformer: BSD-ish
Fonte: `/root/gaem/RisingHUB_1.2.2.0.zip!RisingHUB/game/pylib-2.3.4.zip!compiler/transformer.py`  
Linhas totais da fonte lida: 1382. Numeração abaixo é da fonte, não do Markdown.
```text
0018|# Portions of this file are:
0019|# Copyright (C) 1997-1998 Greg Stein. All Rights Reserved.
0020|#
0021|# This module is provided under a BSD-ish license. See
0022|#   http://www.opensource.org/licenses/bsd-license.html
0023|# and replace OWNER, ORGANIZATION, and YEAR as appropriate.
```

## Artefatos de auditoria e reprodução
Todos em `/root/bfh-work/out/`:
- `original-sources.md`: este relatório, inventários de ZIPs e trechos com linhas da fonte.
- `original-inventory.json`: índice completo dos arquivos externos e internos; preserva caixa e grafia original (inclusive `Vegitation`).
- `original-samples.json`: textos pequenos lidos, agrupados por arquivo de origem; não é dump do cliente nem extração de ZIPs grandes. Algumas tentativas inicialmente limitadas foram recusadas (`Items.con`, menu DFM inteiro, `audiotweak.con`); os DFM foram depois amostrados só por header. Os shaders deste JSON são decodificação com substituição de bytes e **não** devem ser tratados como fonte textual recuperada.
- `original-content-scan.json`: hits por nome/linha para propriedades de armas e busca limitada de avisos no conteúdo.
- `original-extra-evidence.json`: mapas/modos, headers de áudio/shader/DFM e comparação de textos descompactados.
- `inspect_originals.py`: utilitário stdlib de leitura de janela ZIP STORED + inventário. Exemplo de rerun (gera apenas os inventários em out): `PYTHONDONTWRITEBYTECODE=1 python /root/bfh-work/out/inspect_originals.py`.
- `build_original_report.py`: gerador deste Markdown a partir das evidências coletadas.

Não houve teste de funcionalidade, simulação de partida, execução de fonte BFH ou alteração de cliente/servidor/remake. O propósito é dar base de dados verificável ao plano; o gate “jogo original browser multiplayer funcionando” permanece fora desta pesquisa estática.

## Índice de citação arquivo:linha do próprio relatório
As linhas abaixo referem-se ao Markdown salvo, não às linhas dos membros do ZIP. Para citar a origem original, cada E## traz o caminho completo e numeração própria.
- `original-sources.md:5` — Conclusões factuais para o plano
- `original-sources.md:18` — Implicações de engenharia — recomendações, não fatos de implementação
- `original-sources.md:26` — Inventário do ZIP externo
- `original-sources.md:161` — ZIPs já disponíveis fora do pacote externo
- `original-sources.md:190` — Mapa → caminhos de modo existentes nos ZIPs servidor
- `original-sources.md:241` — Arquivos já descompactados consultados
- `original-sources.md:246` — E01 — mounts cliente/servidor
- `original-sources.md:270` — E02 — mounts servidor
- `original-sources.md:292` — E03 — equipe e kits realmente habilitados
- `original-sources.md:337` — E04 — TDM e tickets
- `original-sources.md:418` — E05 — captura de control point
- `original-sources.md:492` — E06 — HOTH contestado e contadores
- `original-sources.md:555` — E07 — village define modos e prioridade de veículos
- `original-sources.md:588` — E08 — village TDM tickets por tamanho
- `original-sources.md:602` — E09 — village HOTH tickets
- `original-sources.md:617` — E10 — village spawners e posição de spawn
- `original-sources.md:665` — E11 — Commando movimento/vida
- `original-sources.md:701` — E12 — Soldier movimento/vida
- `original-sources.md:737` — E13 — Gunner movimento/vida
- `original-sources.md:773` — E14 — Commando habilidades por IDs
- `original-sources.md:820` — E15 — Soldier habilidades por IDs
- `original-sources.md:860` — E16 — Gunner habilidades por IDs
- `original-sources.md:900` — E17 — HealArea nível 1
- `original-sources.md:940` — E18 — HealArea nível 5
- `original-sources.md:961` — E19 — Stealth parametrizado
- `original-sources.md:992` — E20 — Leg It / aumento de velocidade
- `original-sources.md:1018` — E21 — Burning Bullets / dano por tempo
- `original-sources.md:1050` — E22 — domínio de IDs de habilidades
- `original-sources.md:1069` — E23 — loadouts padrão e domínios de team/kit
- `original-sources.md:1115` — E24 — catálogo de armas, não assumir dano real
- `original-sources.md:1150` — E25 — SMG britânica com tuning e projétil
- `original-sources.md:1235` — E26 — MG britânica com tuning
- `original-sources.md:1290` — E27 — sniper britânica com tuning
- `original-sources.md:1343` — E28 — Thompson visual não equivale a arma completa
- `original-sources.md:1356` — E29 — mapeamento de armas para estatísticas
- `original-sources.md:1397` — E30 — Willys estrutura física
- `original-sources.md:1437` — E31 — Willys tuning motor
- `original-sources.md:1475` — E32 — Sherman autoridade de física e HP
- `original-sources.md:1524` — E33 — Spitfire HP e entrada
- `original-sources.md:1550` — E34 — Sikorsky HP, passageiros e tipo
- `original-sources.md:1595` — E35 — progressão depende de host nativo
- `original-sources.md:1648` — E36 — prestígio não é tabela completa de XP
- `original-sources.md:1673` — E37 — XP/VP boosters descritos no XML
- `original-sources.md:1713` — E38 — HUD carrega componentes
- `original-sources.md:1738` — E39 — loja e anúncios via HUD/WebView
- `original-sources.md:1800` — E40 — ícones e layout de habilidades reativas
- `original-sources.md:1829` — E41 — bots singleplayer definidos
- `original-sources.md:1854` — E42 — bots multiplayer desabilitados na configuração
- `original-sources.md:1875` — E43 — categorias de networking e prediction
- `original-sources.md:1934` — E44 — ajustes de bandwidth/jitter, não protocolo
- `original-sources.md:1964` — E45 — interface Python para motor nativo
- `original-sources.md:2012` — E46 — headers de shaders e menus (leitura binária pequena)
- `original-sources.md:2025` — E47 — áudio: cabeçalhos e referências reais
- `original-sources.md:2032` — Licenças/avisos encontrados: escopo e limitações
- `original-sources.md:2037` — E48 — robotparser: GPLv2 OU PSF Python 2.2
- `original-sources.md:2053` — E49 — sre: CNRI Python 1.6
- `original-sources.md:2073` — E50 — tarfile: licença permissiva com aviso obrigatório
- `original-sources.md:2106` — E51 — xmlrpclib: termos Secret Labs
- `original-sources.md:2145` — E52 — compiler transformer: BSD-ish
- `original-sources.md:2157` — Artefatos de auditoria e reprodução
