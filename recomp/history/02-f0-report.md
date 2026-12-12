# F0 — Consolidação isolada da base BFH

Emitido em 2026-11-13T01:55:47.822104+00:00

## Resultado e gate

Candidato criado, reconciliado e exercitado localmente. NÃO publicado, NÃO aprovado como suíte integralmente verde e NÃO declarado jogo completo. A matriz funcional ficou 8/8 com uma correção de precondição no harness (aguardar jogador vivo antes de V); a execução sem essa correção permanece registrada em 6/8. O lote amplo do servidor retornou 278 pass / 5 fail: uma incompatibilidade de teste WIP, uma dependência de tooling depois resolvida (rerun 4/4) e três expectativas de colisão de rampa ainda abertas. Preservar o resolvedor vivo é deliberado; não trocar uma falha conhecida pela perda de comportamentos publicados.

Escopo lido antes de agir: seções 0, F0, 3 e 4 de /root/bfh-work/out/01-plan.md. Nenhum deploy, rebuild/recriação de container, instalação de pacote, download do jogo, reset do checkout sujo ou regeneração de assets foi feito.

## 1. Identidade exata e limites de escrita

- Raiz do candidato: /root/bfh-work/f0
- Frontend: /root/bfh-work/f0/client
- Servidor consolidado: /root/bfh-work/f0/server
- Commit do frontend, sem alterações: 4142ff51dbf38ef3926f21e1e7d41e6ecf36e07d (versão 0.19.2).
- Commit LOCAL do servidor: ba564a700dd113790770301b2b4d038ecb9b4002. Não é um commit da imagem histórica; identifica os bytes consolidados.
- Testemunho publicado lido: /root/bfh-work/out/authority-image/server (50 arquivos).
- Imagem de referência identificada pelo plano: sha256:195bc971ed800826f6d2ba266f043a46453121dfff937253ba7efbe24bfdadac. Não foi construída nova imagem.
- Authority assets independentes: /root/bfh-work/f0/authority-assets, cópia física de /var/www/bfh-releases/core8-hud-0.18.11-t9248cab3.
- Manifesto desses assets: 4da20ef999ef2ca5594d3f0093aa6a53ef5a27cedb8dce9d3730690fb8aceac6.
- Shared imports: /root/bfh-work/f0/public -> authority-assets. Testes recovery: ops/public -> ../client. Alias de fixture: f0/bfh-recovery -> client. Todos internos ao candidato; nenhum link de escrita para checkout/release de produção.
- WIP separado, sem import/ativação pelo servidor: /root/bfh-work/f0/wip/canonical-server.

O package.json/lock local foi copiado do canônico e teve apenas a identidade de versão ajustada para 0.18.11, exigida pelo adaptador publicado. O frontend permanece 0.19.2; não foi promovido 0.19.0. O testemunho fornecido não contém o package.json nem node_modules da imagem: as dependências locais são cópias do canônico, verificadas como three=0.186.1, three-mesh-bvh=0.9.16 e ws=8.22.0. Não se afirma paridade do sistema operacional/dependências da imagem inteira.

Paridade: 973/973 blobs Git e modos do frontend correspondem ao HEAD clonado; ambos os manifests de payloads passaram hash/tamanho de todos os itens no teste F0. Todos os 50 arquivos vivos estão presentes, 49 com bytes e modos exatos, e somente objectives.mjs contém delta canônico aceito. Os 13 caminhos shared/source explicitamente referidos pelo servidor coincidem por SHA256 com a cópia do cliente; o canônico carece de jeep-source.json. Ver evidence/client-git-parity.json, shared-modules.json e *-sha256.json.

As árvores protegidas /root/bfh-recovery, authority-image/server, /root/pool/projects/bfh-browser/server e /root/bfh-recovery-ops/tests mantiveram hashes/modos sem nenhuma adição/remoção/mudança. Os status Git do checkout canônico sujo, recovery e recovery-ops ficaram idênticos ao início. Isso é verificação dessas árvores/status, não uma alegação de hash integral de todos os volumes de produção. Nenhuma operação de escrita foi dirigida a /var/www ou containers. Evidência: protected-before.json, protected-after.json, protected-comparison.json e git-{before,after}.json.

## 2. Manifesto de reconciliação completo

53 nomes na união: 37 idênticos, 13 divergentes/ausentes no canônico dentre os 50 vivos, mais 3 arquivos exclusivos do canônico. Assim se reconcilia a indicação histórica de “13”: contando também os três WIPs exclusivos, a união atual tem 16 diferenças. SHA256 completo; “ausente” significa sem arquivo naquela origem. Modos completos em reconciliation.json; os 50 modos vivos foram conservados.

| Arquivo em server/ | SHA256 viva | SHA256 canônica | SHA256 candidato | Decisão |
|---|---|---|---|---|
| abilities-release-identity.mjs | cf35d46f8c9a7ba4d773b0812ff49bf7e9030b3d5a7048005258d7a7b46f2ab1 | ausente | cf35d46f8c9a7ba4d773b0812ff49bf7e9030b3d5a7048005258d7a7b46f2ab1 | Preservar capability WeakSet e perfis vivos Shield/Stealth/jipes 0.18.11; ausente no canônico. |
| bandage.mjs | 56f9975f465c2fcda1b29f41d46c115b2ef635f57ee4aa722b8828024c3f18f0 | 56f9975f465c2fcda1b29f41d46c115b2ef635f57ee4aa722b8828024c3f18f0 | 56f9975f465c2fcda1b29f41d46c115b2ef635f57ee4aa722b8828024c3f18f0 | Idêntico por SHA256; preservar bytes e modo vivos. |
| budget.mjs | c2f4712ee92d995df2bb98198da99e43ccc381946b022aa8b8fd23584f3130af | c2f4712ee92d995df2bb98198da99e43ccc381946b022aa8b8fd23584f3130af | c2f4712ee92d995df2bb98198da99e43ccc381946b022aa8b8fd23584f3130af | Idêntico por SHA256; preservar bytes e modo vivos. |
| buff-health-lab.mjs | af48125862874fe9af3595fc152d2e2da24a7b493150b7655b8a7103a2dcde3b | af48125862874fe9af3595fc152d2e2da24a7b493150b7655b8a7103a2dcde3b | af48125862874fe9af3595fc152d2e2da24a7b493150b7655b8a7103a2dcde3b | Idêntico por SHA256; preservar bytes e modo vivos. |
| buff-health-policy.mjs | fb015fe248ef1498818226a487ea53b6f2216b4294d077fbabcca461f1b38e41 | fb015fe248ef1498818226a487ea53b6f2216b4294d077fbabcca461f1b38e41 | fb015fe248ef1498818226a487ea53b6f2216b4294d077fbabcca461f1b38e41 | Idêntico por SHA256; preservar bytes e modo vivos. |
| buff-health.mjs | 7c724ec2c10789ed9610b2554764c010b0cff669c9546c7372280e574e652506 | 7c724ec2c10789ed9610b2554764c010b0cff669c9546c7372280e574e652506 | 7c724ec2c10789ed9610b2554764c010b0cff669c9546c7372280e574e652506 | Idêntico por SHA256; preservar bytes e modo vivos. |
| camouflage-progress.mjs | f3b4ddcda70d240b309b1142e295f7681a1fc8d74d6943d5020b075087559745 | f3b4ddcda70d240b309b1142e295f7681a1fc8d74d6943d5020b075087559745 | f3b4ddcda70d240b309b1142e295f7681a1fc8d74d6943d5020b075087559745 | Idêntico por SHA256; preservar bytes e modo vivos. |
| capture-rules.mjs | 9e0a3a76bfe49bddccec7727f07d8fe7b51c45fc147b47f5dd08147f0ea27155 | 9e0a3a76bfe49bddccec7727f07d8fe7b51c45fc147b47f5dd08147f0ea27155 | 9e0a3a76bfe49bddccec7727f07d8fe7b51c45fc147b47f5dd08147f0ea27155 | Idêntico por SHA256; preservar bytes e modo vivos. |
| capture-score.mjs | 5d1442638fa40f54d0b29d0145c1ffe7815bf0fe6a604eeea8cfedcfa24ed1ff | 5d1442638fa40f54d0b29d0145c1ffe7815bf0fe6a604eeea8cfedcfa24ed1ff | 5d1442638fa40f54d0b29d0145c1ffe7815bf0fe6a604eeea8cfedcfa24ed1ff | Idêntico por SHA256; preservar bytes e modo vivos. |
| class-abilities-lab.mjs | 8e3729d7d1496148952064b9ef9aea19390f50095808e793689443b950d379d4 | 8e3729d7d1496148952064b9ef9aea19390f50095808e793689443b950d379d4 | 8e3729d7d1496148952064b9ef9aea19390f50095808e793689443b950d379d4 | Idêntico por SHA256; preservar bytes e modo vivos. |
| closed-support.mjs | ec37e4f5e36324953291c28028e51fe96cecb1ab0bda802b366806578590fd38 | ausente | ec37e4f5e36324953291c28028e51fe96cecb1ab0bda802b366806578590fd38 | Preservar suporte fechado/interior e recuperação de penetração usados por world vivo; ausente no canônico. |
| combat-lab.mjs | bfd3d01d1d30aafbc9f6933584cbcfa738117017d143854e52df671dfd3590dd | bfd3d01d1d30aafbc9f6933584cbcfa738117017d143854e52df671dfd3590dd | bfd3d01d1d30aafbc9f6933584cbcfa738117017d143854e52df671dfd3590dd | Idêntico por SHA256; preservar bytes e modo vivos. |
| combat-policy.mjs | 2acff90d844b2494fbd7d1847792054e12216c91d447f1783f421893306b80a4 | 2acff90d844b2494fbd7d1847792054e12216c91d447f1783f421893306b80a4 | 2acff90d844b2494fbd7d1847792054e12216c91d447f1783f421893306b80a4 | Idêntico por SHA256; preservar bytes e modo vivos. |
| equipment-lab.mjs | 3d0e80400a3db3d35418f09eb88a2efc6b61e1e11e1e8e0a68fea03b2ab5d087 | 3d0e80400a3db3d35418f09eb88a2efc6b61e1e11e1e8e0a68fea03b2ab5d087 | 3d0e80400a3db3d35418f09eb88a2efc6b61e1e11e1e8e0a68fea03b2ab5d087 | Idêntico por SHA256; preservar bytes e modo vivos. |
| equipment.mjs | e86eb81084d31840a7817c355e7b4ad118e9e15c7ac0c6743c9bd1ebfb89cf61 | e86eb81084d31840a7817c355e7b4ad118e9e15c7ac0c6743c9bd1ebfb89cf61 | e86eb81084d31840a7817c355e7b4ad118e9e15c7ac0c6743c9bd1ebfb89cf61 | Idêntico por SHA256; preservar bytes e modo vivos. |
| experimental-release.mjs | 956931a0374cd587b30c1818e61ef087018a0b842a271d1bc5cdce9afa77a1fa | 14bec160fdbc35250e5eaf5dc47c77d29f0a858438e2914a072bf02bc67b534d | 956931a0374cd587b30c1818e61ef087018a0b842a271d1bc5cdce9afa77a1fa | Preservar adaptador e validação viva de jipes/paraquedas; canônico troca por perfis HealArea 0.19.0 WIP e remove os dois sistemas (F1/F2). |
| heal-area-lab.mjs | d4585798404d589aa8f6ddce8d00863bea14b23e9f3da26f3578b9fecbeb348b | d4585798404d589aa8f6ddce8d00863bea14b23e9f3da26f3578b9fecbeb348b | d4585798404d589aa8f6ddce8d00863bea14b23e9f3da26f3578b9fecbeb348b | Idêntico por SHA256; preservar bytes e modo vivos. |
| heal-area-policy.mjs | 6dd6e514291eab6f8f900f90662707a57304d4f062802c1153acd61f24d842b6 | 6dd6e514291eab6f8f900f90662707a57304d4f062802c1153acd61f24d842b6 | 6dd6e514291eab6f8f900f90662707a57304d4f062802c1153acd61f24d842b6 | Idêntico por SHA256; preservar bytes e modo vivos. |
| heal-area.mjs | 2c569f6e51040346b265a4e5f53cc05eb5fc8984ada4f918a6ada289ffed2c4c | 2c569f6e51040346b265a4e5f53cc05eb5fc8984ada4f918a6ada289ffed2c4c | 2c569f6e51040346b265a4e5f53cc05eb5fc8984ada4f918a6ada289ffed2c4c | Idêntico por SHA256; preservar bytes e modo vivos. |
| hoth-capture-score.mjs | 0b8d978cb1431f2bda53ce3546af938a8142f91bb708a09232ac49bb2ca28963 | 0b8d978cb1431f2bda53ce3546af938a8142f91bb708a09232ac49bb2ca28963 | 0b8d978cb1431f2bda53ce3546af938a8142f91bb708a09232ac49bb2ca28963 | Idêntico por SHA256; preservar bytes e modo vivos. |
| hoth-config.mjs | 39932c72fa05ae333c7f2561da989fefdbcecc865bba3fb9bef1cb65966ee689 | 39932c72fa05ae333c7f2561da989fefdbcecc865bba3fb9bef1cb65966ee689 | 39932c72fa05ae333c7f2561da989fefdbcecc865bba3fb9bef1cb65966ee689 | Idêntico por SHA256; preservar bytes e modo vivos. |
| hoth-lab.mjs | 5ff9761396a439c3ffe855211ba53117104d0ae1ecc593bc53b1e37c87b06298 | 5ff9761396a439c3ffe855211ba53117104d0ae1ecc593bc53b1e37c87b06298 | 5ff9761396a439c3ffe855211ba53117104d0ae1ecc593bc53b1e37c87b06298 | Idêntico por SHA256; preservar bytes e modo vivos. |
| hoth-round.mjs | 4188c4125f795c2e73fbbf74a0fa251f282ca115fa13387f9cf4c4e12217ff1d | 4188c4125f795c2e73fbbf74a0fa251f282ca115fa13387f9cf4c4e12217ff1d | 4188c4125f795c2e73fbbf74a0fa251f282ca115fa13387f9cf4c4e12217ff1d | Idêntico por SHA256; preservar bytes e modo vivos. |
| hoth-rules.mjs | f68ec2cf2c2a2ceecfa9de94cd44cf7f7e90871300a6e1061c9f2b93fe5f6be1 | f68ec2cf2c2a2ceecfa9de94cd44cf7f7e90871300a6e1061c9f2b93fe5f6be1 | f68ec2cf2c2a2ceecfa9de94cd44cf7f7e90871300a6e1061c9f2b93fe5f6be1 | Idêntico por SHA256; preservar bytes e modo vivos. |
| index.mjs | 09b4bfac3504d2eed2ed8e22a817ab81efa532a9b38ae084f47ff6ae8cca76cd | 38cf77b8441a8ff402550e34a2f9300468bb381384506d3d85840a1c1f91ab26 | 09b4bfac3504d2eed2ed8e22a817ab81efa532a9b38ae084f47ff6ae8cca76cd | Preservar configuração e transporte publicados de jipes/paraquedas/engineAudio; não promover TDM/HealArea WIP que substituem os argumentos. |
| integrated-config.mjs | 4071fcf4b17b48a21a8b391484c05a690a5b1a96573ad70e12747d4eb9c6ac77 | 4071fcf4b17b48a21a8b391484c05a690a5b1a96573ad70e12747d4eb9c6ac77 | 4071fcf4b17b48a21a8b391484c05a690a5b1a96573ad70e12747d4eb9c6ac77 | Idêntico por SHA256; preservar bytes e modo vivos. |
| integrated-lab.mjs | 5476fcdede8506c648ad73714d17cea04b1cde3117eea1b802bc7bbf5a027dd7 | 5476fcdede8506c648ad73714d17cea04b1cde3117eea1b802bc7bbf5a027dd7 | 5476fcdede8506c648ad73714d17cea04b1cde3117eea1b802bc7bbf5a027dd7 | Idêntico por SHA256; preservar bytes e modo vivos. |
| jeeps.mjs | 87423f1bdcc78b41163dc3037ec11f6bab1e9bb16d141d74527b2dfc847305e5 | ausente | 87423f1bdcc78b41163dc3037ec11f6bab1e9bb16d141d74527b2dfc847305e5 | Preservar frota, dano, colisão, respawn e assentos publicados; ausente no canônico. |
| knife-lab.mjs | 77bb78cc267363b15643eba61304dfbb92378929a023b1261065cadcf6d36de2 | 77bb78cc267363b15643eba61304dfbb92378929a023b1261065cadcf6d36de2 | 77bb78cc267363b15643eba61304dfbb92378929a023b1261065cadcf6d36de2 | Idêntico por SHA256; preservar bytes e modo vivos. |
| knife-policy.mjs | 7ed81b66690266ee020d75545621465e4dcd65295ea00de0aa7bde5245a9e919 | 7ed81b66690266ee020d75545621465e4dcd65295ea00de0aa7bde5245a9e919 | 7ed81b66690266ee020d75545621465e4dcd65295ea00de0aa7bde5245a9e919 | Idêntico por SHA256; preservar bytes e modo vivos. |
| knife-projectiles.mjs | 4c81b1d4df825ae508b8c8b8eea450ed7745a31b8f38d6f9c452cf44595e7f70 | b3c34054ab30609cc5bd85aefa60f420cc5796b4a5b14de541117b659d59fabd | 4c81b1d4df825ae508b8c8b8eea450ed7745a31b8f38d6f9c452cf44595e7f70 | Preservar rayDistance veicular: canônico retira branch vehicleId e regride contato com veículos. |
| objectives.mjs | 7ceeb2a73b3d94f2ed234cbddd7e51d9bacca553272967240f9b4eeb5f5bde5f | 03bcf8884d34ffae20c0b2b1edb8c945ad02d029396a2d6fe66b1dda6ba4bace | 03bcf8884d34ffae20c0b2b1edb8c945ad02d029396a2d6fe66b1dda6ba4bace | ACEITAR delta canônico: permite capture/neutralize=0 SOMENTE em pontos locked; mantém rejeição para pontos capturáveis e timers negativos. Sem ativar TDM. |
| parachute.mjs | 337f791d839853e25e1fa8082cb87ab28447e49602fa5c071cc174f4b83ba51e | ausente | 337f791d839853e25e1fa8082cb87ab28447e49602fa5c071cc174f4b83ba51e | Preservar máquina de estados e política HOST publicadas; ausente no canônico. |
| release-identity.mjs | ausente | afbfa714ac33980df2c22ef6a47d8ed4b1e6b0627e05915aead198841952692a | ausente — WIP separado | WIP isolado: capability dos perfis HealArea/ClassAbilities 0.19.0; não conectado ao release vivo. |
| remote-control-rules.mjs | f3e67c9e571003105f7c64dd73c27724d4b45fb1da609738e32dce99fe1110ab | f3e67c9e571003105f7c64dd73c27724d4b45fb1da609738e32dce99fe1110ab | f3e67c9e571003105f7c64dd73c27724d4b45fb1da609738e32dce99fe1110ab | Idêntico por SHA256; preservar bytes e modo vivos. |
| room.mjs | 870293efea9b708d961455c8a04ba983a7de19b2eef231b4db9fe0f2f43cd9d1 | 4461e1c6a350cbfdb10f650e0ba127fb47e7894493ce434f319807c112a8f8bb | 870293efea9b708d961455c8a04ba983a7de19b2eef231b4db9fe0f2f43cd9d1 | Preservar simulação e lifecycle jipes/paraquedas; canônico troca por TDM e elimina sistemas publicados. Não mesclar mudanças de gameplay F1/F2 nesta fase. |
| shotgun-projectiles.mjs | ae7223662f203a0d428571f85ddc95e796fc7c46a89c42403e468f88107c566b | 2ad89e596b80aaafe7719bc0b7b48b92387de4702122a19eda6ffde9ffe33426 | ae7223662f203a0d428571f85ddc95e796fc7c46a89c42403e468f88107c566b | Preservar branch rayDistance veicular; canônico remove contato veicular publicado. |
| source-collision-lab.mjs | 94e3fca87079d6a4b387257825595315711d620fe0c5f95316750d497997a885 | 94e3fca87079d6a4b387257825595315711d620fe0c5f95316750d497997a885 | 94e3fca87079d6a4b387257825595315711d620fe0c5f95316750d497997a885 | Idêntico por SHA256; preservar bytes e modo vivos. |
| spawner-init-rules.mjs | 9ca86944c0c8d10d0c76498c02a588a1cc6e9e0091e7be252b980e79e48f647f | 9ca86944c0c8d10d0c76498c02a588a1cc6e9e0091e7be252b980e79e48f647f | 9ca86944c0c8d10d0c76498c02a588a1cc6e9e0091e7be252b980e79e48f647f | Idêntico por SHA256; preservar bytes e modo vivos. |
| stealth-policy.mjs | 4e958fe79c3ab6bee3e2e5f85ef9460908730ff168808e9ddcf521b54f600319 | 4e958fe79c3ab6bee3e2e5f85ef9460908730ff168808e9ddcf521b54f600319 | 4e958fe79c3ab6bee3e2e5f85ef9460908730ff168808e9ddcf521b54f600319 | Idêntico por SHA256; preservar bytes e modo vivos. |
| stealth.mjs | 5872a877478d6400d97f6d0f47f74989a97ad312aaba2a00417582e90db6c5a4 | 5872a877478d6400d97f6d0f47f74989a97ad312aaba2a00417582e90db6c5a4 | 5872a877478d6400d97f6d0f47f74989a97ad312aaba2a00417582e90db6c5a4 | Idêntico por SHA256; preservar bytes e modo vivos. |
| tdm-round.mjs | ausente | db109277eab3ae0d90835cc909725a5654f685ced39b657e1e7e7dbe017f9c2a | ausente — WIP separado | WIP F2 isolado; sem ativação no perfil consolidado, depende política e layout TDM. |
| tdm-source-policy.mjs | ausente | 0dfcf12e459d3db287242f76a503bfa0c3c73299ef6fd7df6106bc9814aec435 | ausente — WIP separado | WIP F2 isolado; exige fonte/tabela TDM pinned; não é substituto compatível da rodada CQ publicada. |
| territory-spawns.mjs | cfba391899f0fab722850e3a816f5dd2eb4d2a1cb15dc86670bd07a8d6f54d31 | cfba391899f0fab722850e3a816f5dd2eb4d2a1cb15dc86670bd07a8d6f54d31 | cfba391899f0fab722850e3a816f5dd2eb4d2a1cb15dc86670bd07a8d6f54d31 | Idêntico por SHA256; preservar bytes e modo vivos. |
| tickets.mjs | 4baffc98ff2c7b124c769da2c78124293f3ad83f690545d3729eb3c3b0f101af | 4baffc98ff2c7b124c769da2c78124293f3ad83f690545d3729eb3c3b0f101af | 4baffc98ff2c7b124c769da2c78124293f3ad83f690545d3729eb3c3b0f101af | Idêntico por SHA256; preservar bytes e modo vivos. |
| tnt-lab.mjs | ea5fd6370356a811a7b38666fe7add68acfb5a5abb032836f60761e513db5ed1 | ea5fd6370356a811a7b38666fe7add68acfb5a5abb032836f60761e513db5ed1 | ea5fd6370356a811a7b38666fe7add68acfb5a5abb032836f60761e513db5ed1 | Idêntico por SHA256; preservar bytes e modo vivos. |
| tnt-policy.mjs | e81c32d1bec2f2e104ea537ddc9c724321f1ec50548c77efea425c5a58504e0b | e81c32d1bec2f2e104ea537ddc9c724321f1ec50548c77efea425c5a58504e0b | e81c32d1bec2f2e104ea537ddc9c724321f1ec50548c77efea425c5a58504e0b | Idêntico por SHA256; preservar bytes e modo vivos. |
| tnt-projectiles.mjs | 23ffcd84a8bc1aa702a1be1d76fb8ee62070fb5dbbabb0e33ff508463cf5da64 | 23ffcd84a8bc1aa702a1be1d76fb8ee62070fb5dbbabb0e33ff508463cf5da64 | 23ffcd84a8bc1aa702a1be1d76fb8ee62070fb5dbbabb0e33ff508463cf5da64 | Idêntico por SHA256; preservar bytes e modo vivos. |
| tnt-world.mjs | d9828ce0e947570d09cfc18e52e6df5e86b4b1fbf1ae04cde0396f53f5218580 | d9828ce0e947570d09cfc18e52e6df5e86b4b1fbf1ae04cde0396f53f5218580 | d9828ce0e947570d09cfc18e52e6df5e86b4b1fbf1ae04cde0396f53f5218580 | Idêntico por SHA256; preservar bytes e modo vivos. |
| vehicle-seats.mjs | 5be3c07ea796170f8d7d29ae16356fa5643e993eb2d995568c7dab33502e8f9f | ausente | 5be3c07ea796170f8d7d29ae16356fa5643e993eb2d995568c7dab33502e8f9f | Preservar transações de assento/entrada/saída publicadas; ausente no canônico. |
| world-cache.mjs | f771d66fee9e516c099cd6f52faa1ea61e0ed81989b2f5a959716abfa8ddeb62 | f771d66fee9e516c099cd6f52faa1ea61e0ed81989b2f5a959716abfa8ddeb62 | f771d66fee9e516c099cd6f52faa1ea61e0ed81989b2f5a959716abfa8ddeb62 | Idêntico por SHA256; preservar bytes e modo vivos. |
| world-entry.mjs | 6bfa0f3a615600e990b50816d50f318425f579e6bf0871a9a298ecc45aef3a13 | ausente | 6bfa0f3a615600e990b50816d50f318425f579e6bf0871a9a298ecc45aef3a13 | Preservar gate de entrada/saída por LOS usado por jipes; ausente no canônico. |
| world.mjs | c04c69ce7ceb2155246c01a2a226c7c68819e7be809c7223dc02ae081bba5c63 | 641f4d1ec3c364a68fb4278a817b588a1f5fefbd271ac8dce9307329ccec814e | c04c69ce7ceb2155246c01a2a226c7c68819e7be809c7223dc02ae081bba5c63 | Preservar resolvedor vivo, closed-support e recuperação de interior. Lote vivo falha em três expectativas canônicas de rampa; experimento canônico passa 30/34 mas falha nos três contratos publicados de interior e ainda em um caso de rampa. Substituição não é compatível; gate de colisão permanece aberto. |

O diff integral das fontes é evidence/server-diff.patch; não foi aplicado cegamente. Objetivos: zero só em CP locked; timers negativos e zero em CP capturável continuam rejeitados. Nenhum kit, mapa, arma, habilidade ou modo novo foi habilitado nesta fase.

## 3. Fontes originais e bloqueios por arquivo

Os 22 ZIPs locais foram abertos e identificados por SHA256 completo, com leitura/CRC de um membro pequeno por arquivo. Não se executou testzip integral nem extração em massa. Manifesto com caminhos, tamanhos, contagens e amostras: /root/bfh-work/f0/evidence/original-zip-manifest.json.

A leitura física de /root/bfh_assets/RisingHUB/game/mods/bfheroes/Levels/village/server.zip!GameModes/gpm_tdm/16/GamePlayObjects.con produziu 28171 bytes e SHA256 ac4c917acffb54ffe382c227fae0e7794bc39a851989338d3f24f60e93ef3367, idêntico ao plano. Pequena cópia em evidence/original/village-GamePlayObjects.con.

Disponíveis: Common/Menu/Fonts/Sound client; os oito Levels/<map>/client.zip; Village server.zip; Effects/Kits/Roads/Soldiers/StaticObjects/Vegitation/Vehicles/Water/Weapons client em Objects/. São as 22 fontes existentes, não o cliente completo.

| Dependência | Estado em F0 | Consequência |
|---|---|---|
| ZIP externo RisingHUB_1.2.2.0.zip | Apagado pelo dono; não restaurado/baixado | Sem índice completo regenerável do pacote externo |
| BFHeroes.exe / runtime nativo | Bloqueado: fonte executável não fornecida nesta base de ZIPs | Sem novo oráculo de gameplay, c_ETNewCar2, física/eventos, comparação de partida original ou novas rotinas nativas |
| RendDX9.dll + Shaders_client.zip / shaders decodificados | Não incluídos nos 22 ZIPs disponíveis | Regenerar os 114 textos/decoder/shader look permanece bloqueado; endereços/hashes históricos não equivalem a execução atual |
| Objects/Weapons_server.zip, Kits_server.zip, Items_server.zip e Vehicles_server.zip | Ausentes no conjunto local inventariado | Gerados JSON atuais são legíveis/pinned; recomputar tuning, XML de inventário e parâmetros desses arquivos demanda a fonte exata, não inferência |
| Levels/{seaside_skirmish,lake,smack2,heat,mayhem,ruin,dependant_day}/server.zip | Ausentes no conjunto local inventariado | Não regenerar layouts servidor desses sete a partir de nomes/variantes |
| Python original game/python e implementações host.* | Não restaurados pelos ZIPs locais | Novos oráculos de modo/XP/economia continuam bloqueados onde dependerem desses arquivos/EXE |

Esses bloqueios não impedem conservar/executar os assets já gerados; impedem alegar reprodução nativa ou regeneração completa das fontes ausentes. Não se procurou baixar o jogo.

## 4. Execução real de testes

Todos os comandos abaixo foram executados dentro de /root/bfh-work/f0; testes existentes foram copiados, mantendo 382/382 arquivos de suporte/testes idênticos às origens. Não se mexeu nas asserções das suítes Node originais. --test-concurrency=1 limita o lote. Os testes naturais de HealArea/knife/TNT usaram seus relógios de parede originais; não foram acelerados.

| Execução | Pass | Fail | Skip | Evidência |
|---|---:|---:|---:|---|
| Recovery inicial (fixture relativa ainda ausente) | 30 | 1 | 0 | evidence/unit-ops.log |
| Recovery após alias interno correto | 42 | 0 | 0 | evidence/unit-ops-rerun.log |
| Servidor: lote amplo de 57 arquivos | 278 | 5 | 0 | evidence/unit-server.log |
| Village após copiar ferramenta do harness | 4 | 0 | 0 | evidence/unit-village-rerun.log |
| F0 preservação/integridade/perfil/veículos/paraquedas | 7 | 0 | 0 | evidence/unit-f0.log |
| Fechamento focal: recovery + preservação + contrato vivo | 52 | 0 | 0 | evidence/unit-final-focused.log |
| Contrato vivo de saída de sólidos fechados | 3 | 0 | 0 | evidence/unit-live-world-contract.log |
| Experimento canônico de World — NÃO incorporado | 30 | 4 | 0 | evidence/unit-canonical-world-experiment.log |

Comandos de Node realmente executados:

```sh
node --preserve-symlinks --test --test-concurrency=1 ops/tests/*.test.mjs
# Lote exato dos 57 arquivos: evidence/unit-results.json e primeira linha de unit-server.log
node --preserve-symlinks --test --test-concurrency=1 <57 arquivos listados em evidence/test-selection.json>
TMPDIR=/root/bfh-work/f0/scratch node --preserve-symlinks --test --test-concurrency=1 tests/village-conquest.test.mjs
node --preserve-symlinks --test --test-concurrency=1 tests/f0-preservation.test.mjs
node --preserve-symlinks --test tests/f0-world-contract.test.mjs
node --preserve-symlinks --test --test-concurrency=1 ops/tests/*.test.mjs tests/f0-preservation.test.mjs tests/f0-world-contract.test.mjs
WORLD_UNDER_TEST=file:///root/bfh-work/f0/experiments/world-canonical.mjs node --preserve-symlinks --test --test-concurrency=1 tests/world-fall.test.mjs tests/f0-world-contract.test.mjs
```

O placeholder de 57 arquivos acima é só abreviação editorial: o comando completo executado é transcrito literalmente no apêndice A. O ambiente do lote fixou BFH_TEST_ASSET_ROOT e WORLD_ASSET_ROOT para /root/bfh-work/f0/authority-assets e TMPDIR para f0/scratch.

Falhas e resolução:

1. Recovery inicial: 30/31, falha de carga de solo-loadout.test.mjs porque espera ../../bfh-recovery. Criado somente alias interno f0/bfh-recovery -> client; rerun integral 42/42.
2. Servidor buff-health-host.test.mjs: importa release-identity.mjs, capability WIP 0.19.0, incompatível com o perfil vivo; não se copiou/ativou WIP para “ficar verde”. tdm-rules.test.mjs e public-healarea-release.test.mjs não foram executados por serem F2/F1 não ativos.
3. Servidor village-conquest.test.mjs: ferramenta relativa faltante, corrigida copiando tools/plan_objective_walk.mjs para f0/tools; arquivo original intocado, rerun 4/4.
4. Servidor world-fall.test.mjs:166,196,203: três expectativas canônicas de parar em contato com rampa falham nos bytes vivos. Mantidas abertas; nenhuma regressão introduzida por substituição de World. O experimento canônico passa 30/34: perde os três contratos publicados de saída de sólido fechado e ainda falha no caso “earlier side face”. Portanto substituí-lo integralmente não é delta compatível.
5. Novos testes de contrato inicialmente tiveram erro no cleanup da fixture (World.dispose requer root real); corrigido apenas o teste sintético para liberar a geometria da própria fixture. Logs iniciais foram preservados como *initial-fixture-error.log; asserções de movimento não mudaram.

Saídas reais finais dos testes de integridade e do lote amplo:


unit-ops-rerun.log
```text
  ...
1..42
# tests 42
# suites 0
# pass 42
# fail 0
# cancelled 0
# skipped 0
# todo 0
# duration_ms 3100.627601
```

unit-server.log
```text
  ...
1..283
# tests 283
# suites 0
# pass 278
# fail 5
# cancelled 0
# skipped 0
# todo 0
# duration_ms 674647.78895
```

unit-village-rerun.log
```text
  ...
1..4
# tests 4
# suites 0
# pass 4
# fail 0
# cancelled 0
# skipped 0
# todo 0
# duration_ms 567.027093
```

unit-f0.log
```text
  ...
1..7
# tests 7
# suites 0
# pass 7
# fail 0
# cancelled 0
# skipped 0
# todo 0
# duration_ms 3566.826081
```

unit-live-world-contract.log
```text
  ...
1..3
# tests 3
# suites 0
# pass 3
# fail 0
# cancelled 0
# skipped 0
# todo 0
# duration_ms 180.754685
```

unit-final-focused.log
```text
  ...
1..52
# tests 52
# suites 0
# pass 52
# fail 0
# cancelled 0
# skipped 0
# todo 0
# duration_ms 2483.16639
```

unit-canonical-world-experiment.log
```text
  ...
1..34
# tests 34
# suites 0
# pass 30
# fail 4
# cancelled 0
# skipped 0
# todo 0
# duration_ms 438.346473
```

## 5. Autoridade e frontend locais; QA renderizado

Portas estavam livres e ambos os listeners foram vinculados somente a 127.0.0.1. Cliente conserva seu mapeamento local já existente 8093 → WS 8094. Comandos de inicialização reais:

```sh
python3 -m http.server 8093 --bind 127.0.0.1 --directory /root/bfh-work/f0/client
ASSET_ROOT=/root/bfh-work/f0/authority-assets BFH_RELEASE_PROFILE=source_core8_hud_v11 BFH_ASSET_MANIFEST_SHA256=4da20ef999ef2ca5594d3f0093aa6a53ef5a27cedb8dce9d3730690fb8aceac6 BFH_SOURCE_COMMIT=ba564a700dd113790770301b2b4d038ecb9b4002 ALLOWED_ORIGINS=http://127.0.0.1:8093 HOST=127.0.0.1 PORT=8094 node server/experimental-release.mjs
```

Readback real /healthz: status=ok, protocol=2, profile=source_core8_hud_v11, authority version=0.18.11, revision=ba564a700dd113790770301b2b4d038ecb9b4002, completeGame=false, nativeBehaviorProven=false. Frontend STATUS.json respondeu 0.19.2. Os oito mapas têm parachute e políticas Shield/Stealth/equipment; seis possuem spawns reais de jipes (Heat/Ruin sem spawns). Village mantém seis CPs, 32 spawns territoriais e rodada 600 s. Evidência health.json, authority.log e readback-final.json.

Chromium: havia sessões preexistentes no host. F0 não iniciou outro processo Chromium e não encerrou sessões alheias; reutilizou uma única sessão CDP em 127.0.0.1:9222, em contextos próprios e com todos os jobs de browser serializados. O patch substitui launch por connect_over_cdp. Isso mede comportamento funcional em renderização software do host, não performance/GPU de jogador.

qa_online.py original NÃO aceita --url (help real salvo em qa-online-original-help.log) e contém URL e WS de produção hardcoded. Não foi executado contra produção. A cópia tooling/qa_online.py adiciona --url, troca página/origin/WS por loopback e reutiliza CDP; asserções de gameplay preservadas. qa_functional.py original aceita --url; sua cópia muda inicialmente só a conexão ao Chromium. Os diffs completos estão em evidence/*.py.patch.

| QA | Resultado real | Evidência |
|---|---|---|
| Online isolado | PASS, 7 checks; erros JS=0, HTTP >=400=0 | browser-online/report.json |
| Functional original adaptado só para CDP | 6 pass / 2 fail / 8 mapas | browser-functional/report.json |
| Repetição sem alterar asserções, Seaside / Lake | 0/1 em cada; confirma repetibilidade da falha | browser-functional-{seaside,lake}-rerun/report.json |
| Instrumentação somente leitura, Seaside / Lake | 0/1 em cada; KeyV trusted recebido com health=0 | browser-observed-{seaside,lake}/report.json |
| Functional com precondição de jogador vivo | 8 pass / 0 fail / 8 mapas | browser-functional-alive/report.json |
| Functional touch | 1/1 | browser-functional-touch/report.json |
| Solo controls desktop | 3/3 classes, secundárias e lifecycle | browser-solo-controls/report.json |
| Solo controls touch | 1/1 Soldier | browser-solo-controls-touch/report.json |
| Combat solo natural | PASS, 5 checks: salto, dano de bot, morte, respawn, eliminação | browser-combat/report.json |
| Menu | PASS, versão visível 0.19.2 | browser-menu/report.json e menu.png |

Causa comprovada da falha funcional: após recarga o harness usa ammo/reloading como condição, que pode ser satisfeita durante morte/respawn; em seguida envia V sem testar vida. Observação do evento trusted capturou health=0 nos dois mapas. app.js:155-157 rejeita input solo morto antes do toggle. A cópia qa_functional_alive.py acrescenta espera health>0 && !over antes de V, sem modificar HP/posição/relógio, sem desativar bots e sem remover asserções. Original e repetições falhas permanecem entregues. Diffs: qa-functional-observation.patch e qa-functional-alive.patch.

Online observado: deslocamento autoritativo 1.140968395005298 m, munição 110 → 107, recarga para 110, Shield separado com 30 pontos, duas identidades mutuamente visíveis e nova partida Soldier/National com identidade nova. Não se afirma kill multiplayer/ciclo natural de 600 s renderizado, nem transporte nativo, a partir desse harness.

Combat solo real (não estado fabricado):
```json
{
  "jump": {
    "initialY": 16.9552001953125,
    "airY": 18.038533528645836,
    "landedY": 17.065099716186523
  },
  "botDamage": {
    "health": 103,
    "maxHealth": 110
  },
  "death": {
    "health": 0,
    "deaths": 1,
    "time": 164.74999999998786
  },
  "respawn": {
    "health": 103,
    "position": [
      77.57,
      16.9552001953125,
      -9.128
    ],
    "deaths": 1
  },
  "elimination": {
    "score": 1,
    "target": 1,
    "targetHealth": 0,
    "shots": 4
  }
}
```

Abertas e inspecionadas visualmente: browser-online/online.png mostra Village, Soldier National, HUD e jipe; browser-menu/menu.png mostra EXPERIMENTAL BUILD 0.19.2, Victory Village, Soldier 110 HP e avisos de reconstrução incompleta. O link online azul tem contraste limitado no menu original; nenhuma revisão de CSS entrou em F0. Não foi feita escuta/captura auditiva independente, benchmark de hardware, QA em dispositivo físico ou certificação de paridade visual/áudio nativa.

Comandos QA executados:

```sh
python3 tooling/qa_online.py --url http://127.0.0.1:8093/ --out evidence/browser-online
python3 tooling/qa_functional.py --url http://127.0.0.1:8093/ --out evidence/browser-functional --cases all
python3 tooling/run_browser_remaining.py
python3 tooling/qa_functional_observed.py --url http://127.0.0.1:8093/ --out evidence/browser-observed-seaside --cases all --map seaside_skirmish
python3 tooling/qa_functional_observed.py --url http://127.0.0.1:8093/ --out evidence/browser-observed-lake --cases all --map lake
python3 tooling/qa_functional_alive.py --url http://127.0.0.1:8093/ --out evidence/browser-functional-alive --cases all
python3 tooling/qa_menu.py
```

Os seis comandos expandidos de run_browser_remaining.py e seus exit codes estão em browser-additional-results.json. Logs e JSONs são saídas reais; screenshot de prontidão não substituiu esses testes.

## 6. Rollback, orçamento e o que não foi aprovado

Par de rollback identificado e existente em disco: frontend /var/www/bfh-releases/pool-web-0.19.2-4142ff51 (fonte recovery no commit acima), imagem sha256:195bc971ed800826f6d2ba266f043a46453121dfff937253ba7efbe24bfdadac e assets /var/www/bfh-releases/core8-hud-0.18.11-t9248cab3. Servidor pristine está no testemunho authority-image/server; não foi alterado. Não se ensaiou rollback público nem se promoveu o candidato.

Orçamento: 416681984	/root/bfh-work/f0 bytes alocados reportados por du -s -B1 (caminho incluso na linha); menos de 3 GB. O pico não foi amostrado continuamente; não houve extração integral, build de imagem ou payload temporário grande. Só foram extraídos membros pequenos para inventário/CRC e a amostra Village de 28.171 bytes. O ZIP externo não foi copiado.

Gate remanescente: três expectativas de World/rampa sem resolução compatível; teste WIP de Shield/HealArea não ativa o perfil publicado; fontes executáveis e server ZIPs ausentes bloqueiam fidelidade/regeneração nos arquivos listados. Browser original 6/8 não foi renomeado para sucesso: o 8/8 corresponde explicitamente ao harness com precondição corrigida. Multiplayer kill/respawn/round 600 s renderizado, carga 12/24 peers, áudio ouvido, dispositivos físicos e URL pública não foram certificados nesta execução. Jipes/paraquedas foram preservados por bytes/configuração e kernels testados, não por nova sessão nativa completa.

Os serviços temporários locais foram encerrados após as verificações e portas conferidas livres; os comandos para reproduzir estão em /root/bfh-work/f0/README-F0.md. Candidato e toda evidência permanecem no disco.

## Apêndice A — Comando amplo literal e resultados

```text
node --preserve-symlinks --test --test-concurrency=1 ops/tests/audio.test.mjs ops/tests/camera-visibility.test.mjs ops/tests/characters.test.mjs ops/tests/classes.test.mjs ops/tests/core.test.mjs ops/tests/solo-loadout.test.mjs ops/tests/solo-spawn.test.mjs
exitCode=1; seconds=2.540776252746582
{"tests": 31, "suites": 0, "pass": 30, "fail": 1, "cancelled": 0, "skipped": 0, "todo": 0, "duration_ms": "2252.942691"}
```

```text
node --preserve-symlinks --test --test-concurrency=1 tests/authority-fall.test.mjs tests/bandage.test.mjs tests/buff-health-host.test.mjs tests/buff-health.test.mjs tests/camouflage-native-rules.test.mjs tests/capture-score.test.mjs tests/class-transport.test.mjs tests/collision-layers.test.mjs tests/combat-policy.test.mjs tests/equipment-presentation.test.mjs tests/equipment-transport.test.mjs tests/equipment.test.mjs tests/experimental-release.test.mjs tests/heal-area-host.test.mjs tests/heal-area-transport.test.mjs tests/heal-area.test.mjs tests/hoth-capture-credit.test.mjs tests/hoth-capture-score.test.mjs tests/hoth-capture.test.mjs tests/hoth-config.test.mjs tests/hoth-round.test.mjs tests/hoth-rules.test.mjs tests/integrated-village.test.mjs tests/knife-combat.test.mjs tests/knife-host.test.mjs tests/knife-transport.test.mjs tests/multiplayer-transport.test.mjs tests/multiplayer.test.mjs tests/network-budget.test.mjs tests/network-limits.test.mjs tests/objective-room.test.mjs tests/objective-transport.test.mjs tests/objectives.test.mjs tests/original-capture.test.mjs tests/real-slope-regression.test.mjs tests/remote-control-rules.test.mjs tests/shield-native-rules.test.mjs tests/shotgun-boundaries.test.mjs tests/source-capture-kernel.test.mjs tests/spawner-init-rules.test.mjs tests/starter-handling-transport.test.mjs tests/stealth-host.test.mjs tests/stealth-transport.test.mjs tests/stealth.test.mjs tests/territory-spawn-transport.test.mjs tests/territory-spawns.test.mjs tests/ticket-room.test.mjs tests/ticket-transport.test.mjs tests/tickets.test.mjs tests/tnt-combat.test.mjs tests/tnt-host.test.mjs tests/tnt-transport.test.mjs tests/tnt-world-transport.test.mjs tests/village-conquest.test.mjs tests/world-cache-transport.test.mjs tests/world-cache.test.mjs tests/world-fall.test.mjs
exitCode=1; seconds=674.7484197616577
{"tests": 283, "suites": 0, "pass": 278, "fail": 5, "cancelled": 0, "skipped": 0, "todo": 0, "duration_ms": "674647.78895"}
```

## Apêndice B — Artefatos verificáveis

- /root/bfh-work/f0/evidence/reconciliation.json — SHA256 26f4502f21a266444357fb7b4a11bfe65d8e6104ab2ea60d270a08d5695607c9
- /root/bfh-work/f0/evidence/shared-modules.json — SHA256 ff9989a2d9186afa91e7c8345a8117db9eaa3b1c07a3dd36f7efdfb6b4152f8c
- /root/bfh-work/f0/evidence/client-git-parity.json — SHA256 cec47f887764c1fb44ae56a631da3ee6cd15aeb7389577453aa2c77dd21c351a
- /root/bfh-work/f0/evidence/server-sha256.json — SHA256 82aebf4a1c39985b8cd5a647ce632687e9dd045100323b9144155cfeffc740b1
- /root/bfh-work/f0/evidence/authority-assets-sha256.json — SHA256 037126936b166933bde45e267452cf20a2873a2aac28d4a755655eceba5f04a3
- /root/bfh-work/f0/evidence/node_modules-sha256.json — SHA256 8be2dae4438c410f56b7f3d051acfb079702306eb459c0e1c17fae9a8f20d6dd
- /root/bfh-work/f0/evidence/original-zip-manifest.json — SHA256 138640d6b894b4818734650098a25b8a4498b9b2068e1d4e8ce298b4c9c864bd
- /root/bfh-work/f0/evidence/test-source-parity.json — SHA256 796a25cc4fb623233d277b2eacbfde5ceccb73f45ec41fab009e72fb210916b7
- /root/bfh-work/f0/evidence/test-classification.json — SHA256 033679e7fe5053b5d44eabd337c095e589d6346126439646e3f4c494b17c4c41
- /root/bfh-work/f0/evidence/protected-comparison.json — SHA256 6e4d3711668a304113157329c0c49a20d240e80a80cbad71136412de2ef72f36
- /root/bfh-work/f0/evidence/readback-final.json — SHA256 29eb71623072b11ee3a146afdea0201784e6f2da136d335076cb5497145c7ec1
- /root/bfh-work/f0/evidence/unit-results.json — SHA256 4550c3e3e94d59027142123dcc122ccf5f12eadeae88992252ac4dad82a48eb1
- /root/bfh-work/f0/evidence/browser-additional-results.json — SHA256 26e060799f549214c771d6bf97c8999af0bf5579378a0c7f8005f6496c1b39f3

DONE
