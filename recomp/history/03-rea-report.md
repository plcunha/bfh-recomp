# BFHeroes 1.42.217478.0 — comportamento do motor por análise estática

## 0. Identidade, método e limites

Análise realizada em 12/11/2026. Nenhuma execução do EXE, DLL, Wine, emulação de instruções ou partida nativa. Não foram alterados o original, `/root/bfh-recovery`, a produção ou o checkout de desenvolvimento. Os arquivos C de evidência são interpretações locais do Ghidra, não fontes originais; abaixo, o pseudocódigo é descrito em palavras próprias.

### Identidade da fonte

- EXE: `/root/bfh-originals/archive-org/exe/bfheroes.exe`, 14.020.096 bytes, PE32 i386, ImageBase `0x00400000`.
- SHA256: `08b1bbaa715cea270aae1718c2f0bfbca336708ded47c2ff53d82ad8cc101ac7`.
- String de versão encontrada nos bytes: `1.42.217478.0 `.
- ZIP: `/root/bfh-originals/archive-org/BFHeroes.zip`, 651.990.206 bytes, 393 entradas; SHA256 `58d78a511bf070f581705674e52bbf663ad2b01fd70e6963b642cdc02951e337`.
- O membro `bfheroes.exe` do ZIP tem exatamente o mesmo SHA256 do EXE analisado. Não confundir essa identidade com o cliente RisingHUB/derivado de memória citado em documentos históricos de `01-plan.md`.
- Endereços deste relatório são **VAs preferenciais**, não offsets de arquivo nem RVAs. Para RVA, subtrair `0x00400000`. `sections.json` permite converter para offset de arquivo.

### Ferramentas e alcance real

O MCP REA `open_binary` identificou o alvo e o hash. `search_strings` e `procedure_pseudo_code` expiraram, cada um após 300 s; não produzem evidência de decompilação. O caminho anunciado `/root/ghidra_12.1.4_PUBLIC` não existia. Foi usada instalação isolada em `/root/bfh-work/rea/tools/ghidra_12.1.4_PUBLIC`, da distribuição oficial 12.1.4, SHA256 `ddac49f903da9d5bac833e5cc79395098b9c33cfd3279be5f31bd00387d2d4db`.

Projeto: `/root/bfh-work/rea/ghidra/BFHStatic.gpr`. A análise automática inicial atingiu o limite de 420 s, principalmente no analisador de purge x86. O projeto foi salvo; exportações posteriores pontuais usaram `-noanalysis`, criação de funções em entradas identificadas e decompilação seletiva. Portanto **não se afirma análise completa do programa**. Protótipos x87, thunks de interfaces e prólogos SEH frequentemente estão errados; expressões com `unaff_EBP`, endereços de retorno como floats e funções de liberação marcadas no-return não foram tomadas literalmente como ABI recuperada.

Foram usados strings/bytes, RTTI MSVC → complete-object locator → vtable, destinos de comandos e conferência pontual com GNU objdump. Os XREFs automáticos de dados ficaram incompletos: `raw-anchors.tsv` e `command-bridge.json` documentam os sítios de ponteiros recuperados diretamente dos bytes e conferidos pelos executores, em vez de apresentar uma busca textual como fluxo comprovado.

Só foram extraídos 134 membros textuais pequenos de arquivos internos, 607.533 bytes, para `rea/configs/`; nenhuma DLL foi necessária. O diretório de análise, incluindo ferramentas/projeto, permaneceu abaixo de 2 GB. Identidade e conferência final estão em `rea/identity.json` e `rea/final-verification.json`.

### Convenção de confiança

- **Alta — estática:** há instruções/fluxo e constante ou ponte comando→campo→consumidor. Não significa execução ou paridade de gameplay.
- **Média:** algoritmo visível, mas algum vínculo de unidade, classe, factory ou efeito externo é inferido.
- **Baixa / não recuperado:** apenas âncora ou caminho parcial; não preencher a lacuna com números usuais de outros Battlefield.
- **Configuração:** valor lido do pacote exato; não é, por si, comportamento de motor nem prova de override efetivo numa partida.

## 1. Movimento do soldado e câmera em terceira pessoa

### 1.1 Seleção de velocidade e aceleração

**Funções:** `0x006A64B1` (seleção de velocidade), `0x006AA2B5` (adaptação por estado/jogador), `0x006AA485` (composição do movimento), `0x006AA9B9` (tratamento extenso de input/estado, incluindo pulo). RTTI/vtable de Soldier: tabela principal `0x00DEE8DC`; a associação não depende de nomes de funções inventados.

**Pseudocódigo resumido:** escolher a velocidade do estado de locomoção, obter modificadores do ator, suavizar separadamente os dois comandos horizontais; construir o vetor na base de orientação; se o módulo combinado dos comandos ultrapassar 1, normalizá-lo para evitar ganho diagonal; multiplicar pela velocidade e pelo fator de soldado; enviar ao nó de resposta física. No caminho aéreo há tratamento separado que preserva/limita componentes, não simplesmente a mesma velocidade terrestre.

O ponto decisivo de `0x006AA485` é que aceleração/desaceleração são **coeficientes de aproximação do input por chamada**, não acelerações físicas em m/s²: o novo comando é o anterior mais a diferença para o alvo multiplicada pelo coeficiente. Usa aceleração quando o input desejado é diferente de zero e desaceleração quando é zero. Não há multiplicação explícita por `dt` nessas duas expressões. Logo portar `SoldierAcceleration 0.2` como `a = 0.2 m/s²` estaria errado.

Ponte concreta dos comandos e getters de `SoldierTemplate`, vtable principal `0x00E03C04`:

| Propriedade | Executor do comando | Getter / campo do template | Consumo observado |
|---|---|---|---|
| SoldierJumpFactor | `0x005299BA` | `0x006F98BA`, `+0x444`, slot `+0x21C` | ramo de pulo em `0x006AA9B9` |
| SoldierJumpLengthFactor | `0x00529C28` | `0x006F98C1`, `+0x448`, slot `+0x220` | direção/intensidade horizontal do pulo |
| SoldierAcceleration | `0x00529E96` | `0x006F98C8`, `+0x44C`, slot `+0x224` | `0x006AA485` |
| SoldierDeceleration | `0x0052A104` | `0x006F98CF`, `+0x450`, slot `+0x228` | `0x006AA485` |
| SoldierSprintSpeed | `0x0052A84E` | `0x006F98E4`, `+0x45C`, slot `+0x234` | seletor `0x006A64B1` |
| SoldierRunSpeed | `0x0052AABC` | `0x006F98EB`, `+0x460`, slot `+0x238` | seletor `0x006A64B1` |

Outros getters do seletor: walk `0x006F98F2/+0x464`, crouch `0x006F98F9/+0x468`, crawl `0x006F9900/+0x46C`, swim `0x006F9907/+0x470`, swim-crawl `0x006F990E/+0x474`. O speed factor geral vem de `0x006F98B3/+0x440`; o ramo aéreo usa slot `+0x230`, getter `0x006F98DD/+0x458`.

Valores **de configuração deste ZIP**, arquivos `configs/Soldiers_server/british_male_soldier/british_male_{soldier,gunner,commando}.tweak`, linhas 13–36:

| Classe | RunSpeed | SprintSpeed | Coef. aceleração | Coef. desaceleração |
|---|---:|---:|---:|---:|
| Soldier | 4,5 | 6,3 | 0,2 | 0,3 |
| Gunner | 3,8 | 6,3 | 0,2 | 0,3 |
| Commando | 5,5 | 6,3 | 0,3 | 0,3 |

Na amostra Soldier: walk 1,5; crouch 2; crawl 0,8; swim 2,1; swim-crawl 3,645; in-air 1; speed factor 1. Não substituir esses valores por números de outro pacote sem comparar identidades. Unidades em metros/segundo são interpretação física coerente com os consumidores; os literais não trazem unidade embutida.

**Confiança:** alta para os coeficientes, getters e normalização diagonal; média para equivalência completa de estados, buffs e colisão. O seletor tem recursão no caso de estado padrão e multiplicação adicional por modificador; não foi certificada uma regra simplificada de empilhamento de todos os buffs.

Evidência: `selected/006aa485.c:26–86,107–153`; `selected/006a64b1.c`; executores/getters homônimos; `command-bridge.json`.

### 1.2 Pulo e gravidade — distinguir as constantes

**Funções e sítios:** `0x006AA9B9`, especialmente `0x006AB617–0x006AB7BC`; `0x007D47A3` (atualização de SoldierPhysicsNode), `0x007D4552` (integração dos vetores e deslocamento); `0x007E4961` (construtor de BasicPhysicsSystem), `0x007E494C` (getter), `0x007E4942` (setter), `0x007BB5AA` (comando gravity).

**Pseudocódigo resumido:** no ramo elegível de pulo, armar atrasos de arma/recarga de sprint; formar a componente horizontal a partir da orientação e do fator de comprimento, com limite de velocidade; atribuir componente vertical a `6 × SoldierJumpFactor`; enviar ao nó físico. Nas atualizações do nó, acrescentar ao acumulador vertical o valor de gravidade obtido do serviço físico multiplicado por um fator armazenado no nó. A integração posterior multiplica vetores por `dt` e resolve deslocamento/estado físico.

**Constantes verificadas:**

- `0x00DEE5B8`, double **6,0**, usado na componente vertical do pulo. Configuração SoldierJumpFactor = 1; SoldierJumpLengthFactor = 0,98.
- O construtor `0x007E4961` inicializa `BasicPhysicsSystem+0x08` com o float em `0x00E5C2B0`: **−14,7299995**, não −9,81 nem −9,82. O getter `0x007E494C` lê esse campo; o setter `0x007E4942` o altera.
- `0x007BB5AA` lê/escreve o serviço global `0x011D6A34` nos slots `+0x1C/+0x18`, compatíveis com esses getter/setter; `0x007BF79F` registra o vínculo do serviço. Isso também demonstra que o valor é configurável.
- **−9,8199997** existe, em `0x00E57178`, mas foi observado como divisor na rotina de asa `0x007D589B`. Não o promover a gravidade efetiva do soldado.
- Atrasos da configuração Soldier: fire-after-jump 0,7; prone-after-jump 0,15; jump-after-prone 0,8; sprint-recharge-after-jump 0,7.

**Confiança:** alta para atribuição vertical de 6, para o default de construtor −14,73 e para integração por `dt`; média para considerar esse default a gravidade efetiva de uma partida, pois não foi resolvida toda seleção de implementação/overrides/configuração do mundo. Altura/tempo final do salto, step-up, contato e descida em rampas **não estão certificados**. Não derive um arco browser só com gravidade terrestre “padrão”.

Evidência: `decompiled/006aa9b9.c:678–764`; `decompiled/007d47a3.c:31–41`; `selected/007d4552.c:44–85`; `selected/007e4961.c`, `selected/007bb5aa.c`; `physics-manager-vtables.json`.

### 1.3 Sprint

**Funções:** `0x0079E022` (defaults), `0x0079E134` (configuração), `0x0079DFF5` (pedido), `0x0079E048` (atualização), `0x0079E018` (atribuição de energia). Chamadas do soldado à configuração em `0x006A7884` e `0x006AD75E`; chamada de atualização em `0x006A9344`/trecho anterior.

**Pseudocódigo resumido:** manter energia normalizada e estado ativo; iniciar apenas com pedido, condições externas permitidas e energia estritamente acima do limite inicial; durante sprint diminuir energia proporcionalmente a `dt / tempoDeDissipação` e modificadores; parar ao soltar/perder condição ou chegar a zero. Fora do sprint, recuperar com `dt / tempoDeRecuperação` se o atraso externo não for positivo; limitar energia a 1. Se recuperação não for positiva, restaurar a energia diretamente. O pedido é consumido/zerado a cada atualização.

**Constantes/estado:** energia `[0,1]`; epsilon `0x00D2B098` = `1,1920929e−7`; retornos numéricos `0x2A` ao iniciar, `0x2B` ao parar, `0x49` sem transição. Esses nomes de evento não foram recuperados de uma tabela independente. O helper guarda cinco parâmetros de configuração e três bytes de controle; usa sentinelas e testes, não um simples botão de velocidade.

**Configuração, não default universal do helper:** o Soldier declara SoldierSprintRecoverTime 120, SoldierSprintDissipationTime 10, SoldierSprintLimit 0,5. No mesmo arquivo há também SprintRecoverTime 1, SprintDissipationTime 0, SprintLimit 0 e SprintLossAtJump 1. São famílias distintas; a ponte de todas as inicializações/modificadores **não foi fechada**. Não misturar as duas por remover o prefixo Soldier.

**Confiança:** alta para a máquina de estados e as fórmulas locais; média para a configuração efetiva de stamina de cada situação. Evidência: `selected/0079e048.c`; `decompiled/006a76fa.c:64–72`; `raw-call-xrefs.json`; `sprint-region.asm`.

### 1.4 Câmera chase/terceira pessoa

**Funções:** executores `0x005BB4D7` e `0x005BDC3B`; armazenamento da distância `0x00747EE8`; dispatcher de modos `0x0074CE4B`; montagem chase `0x007499C5`; troca/validação de modo `0x0074D1B2`; tick `0x0074C926`.

**Pseudocódigo resumido:** escolher modo permitido pelo template e pelo observador, selecionar perfil por postura/ocupação, montar orientação e posição relativas ao alvo, combinar distâncias/ângulos/offsets normais, mínimos e de zoom, e consultar o mundo para ajustar a câmera. Não é apenas “posição do soldado menos distância no eixo Z”. A função chase consulta colisões e contém correções de posição depois da consulta; transições e perfis distintos fazem parte do caminho.

A ponte `setChaseDistance` aceita distância e índice opcional; `0x00747EE8` grava em `template+0x3B0+4×perfil`. Distância abaixo de epsilon é substituída por **0,01**. A rotina `0x007499C5` consome essa mesma tabela e a tabela de zoom em `+0x3C8+4×perfil`.

**Configuração SoldierCamera.tweak:** chase de pé/agachado/nado 3,8; mínimo 0,5; zoom em pé 1,0 e agachado 0,4; offset normal de pé `(0;0,6;0)`; chase angle `(0;0,15;0)`; followStiffness 15. Prone tem perfil diferente, chase 0,5 e offset `(0;0,2;0)`. Não foi demonstrado que o 0,15 de ângulo está na mesma unidade dos controles de mira.

**Confiança:** alta na ponte de distância por perfil; média na descrição do pipeline chase/obstrução; baixa para uma reprodução numérica completa de damping, margem de colisão e smoothing. Evidência: `selected/00747ee8.c`, `selected/007499c5.c:211–233,309–315,827–835`; `configs/Soldiers_server/Common/SoldierCamera.tweak:9–95`.

## 2. Disparo, dispersão, recuo e dano

### 2.1 Dispersão: estados acumulados, postura, zoom e sequência sincronizada

**Funções:** `0x00712F67` (SoldierDeviationComp), `0x0072C8F1` (aplicação da dispersão), getters/setters vinculados às vtables `0x00E0DA6C/0x00E0D9B4` e `0x00E163AC/0x00E162F4`.

**Pseudocódigo resumido:** ler entradas de movimento/rotação; acumular contribuições distintas para turn, speed e misc, com decaimento e limites do template; selecionar modificador por postura; aplicar modificadores de zoom e de mínimo; adicionar contribuição de disparo; produzir o desvio total e eventuais modificadores de habilidade. Ao disparar, usar duas amostras de uma tabela sincronizada para deslocar a direção em dois eixos da base da arma.

A composição recuperada é: mínimo modificado por zoom, mais os acumuladores de disparo/turn/speed/misc, e depois multiplicação por postura e zoom; há ainda um acréscimo condicional de habilidade. Isso **não** é um cone novo uniforme recalculado a cada frame.

**Constantes e detalhes:**

- Limiar de movimento/turn `0x00D7277C` ≈ **0,01**.
- Índices de input consultados: 0, 3, 4 e 5. Identidades simbólicas completas não foram recuperadas aqui.
- A tabela em `0x011D2398` é indexada com máscara **0x3FF**, usando índice e índice+1: 1.024 posições possíveis no caminho observado.
- `0x0072C8F1` combina índice fornecido com um contador do contexto; é evidência de sequência compartilhada, mas seed, geração e distribuição da tabela não foram recuperados.
- Muitas contribuições são incrementadas/decrementadas por invocação, sem `dt` explícito nesse helper. Cadência da chamada importa.
- A SMG padrão deste pacote declara minDev **0,6**, fire/turn/speed/misc zerados, syncDev **1**, minDevModZoom **0**. Assim, a arquitetura suporta dispersão dinâmica, mas esse perfil não necessariamente a usa.

**Confiança:** alta para acumuladores/composição/índices; média para unidades e geometria probabilística final. Evidência: `selected/00712f67.c:31–170`; `selected/0072c8f1.c:63–109`; `configs/Weapons_server/Handheld/bri_smg_Default/bri_smg_Default.con:56–64`.

### 2.2 Recuo

**Funções:** `0x00711B58`, `0x00711D1B`, `0x00711DA5` (SoldierBasedRecoilComp); `0x00712589` e `0x007127DF` (WeaponBasedRecoilComp). RTTI/vtables distinguem os dois componentes; não foram tratados como um algoritmo único.

**Pseudocódigo resumido:** no componente do soldado, obter dois valores parametrizados por intervalos, modificá-los pelo estado/zoom e aplicar ao controlador; registrar o contador de disparo num anel de **10** entradas e reaplicar eventos correspondentes ao contador em um caminho marcado pela flag 4. No componente da arma há força contrária à orientação, deslocamento transitório e recuperação: uma fase usa seno e outra decai em direção ao estado original; também pode disparar shake de câmera.

**Constantes:** anel de 10 contadores; máscara de caminho `0x04`; fase/intervalos/amplitudes vêm do template. `0x00712589` usa **0,05** (`0x00D78BC8`, double) em sua escala de deslocamento. Não é amplitude universal do recoil da SMG. `0x007127DF` só aplica o ramo de força quando o parâmetro correspondente é positivo.

**Confiança:** média. Foram recuperados os componentes e aspectos temporais, não uma fórmula completa de mira para todo arsenal. O perfil SMG amostrado não cria explicitamente um componente Recoil no trecho de definição; não injetar recoil “de Battlefield” por convenção. Evidência: `selected/00711b58.c`; `decompiled/00711d1b.c`, `decompiled/00711da5.c`, `decompiled/00712589.c`, `decompiled/007127df.c`.

### 2.3 Dano por distância: envelopes mínimo/máximo, não midpoint fixo

**Funções:** `0x006E78FC` (envelopes interpolados e amostra), `0x006E77CE` (caminho que retorna envelope mínimo), `0x006E5DDA` (combinação min/max). A associação a GenericProjectile vem das vtables `0x00DFD2AC/0x00DFD3EC`.

Ponte dos campos: o comando initialMinDamage, executor `0x0055837A`, grava `template+0x354`; mediumDistance `0x00558866` grava `+0x35C`; mediumMinDamage `0x00558ADC` grava `+0x360`; longDistance `0x00558FC8` grava `+0x368`; longMinDamage `0x0055923E` grava `+0x36C`. Os consumidores leem exatamente esses offsets. Os máximos estão em `+0x358/+0x364/+0x370`.

**Pseudocódigo resumido:** medir distância euclidiana entre posição guardada no projétil e ponto fornecido; interpolar os envelopes mínimo e máximo do início ao marco médio e do médio ao longo; depois do marco longo usar os envelopes longos. Combinar o mínimo e máximo resultantes por um coeficiente já armazenado no projétil. Há um caminho alternativo percentual, se o argumento apropriado e `template+0x314` forem positivos, que multiplica esse argumento pelo percentual dividido por **100**.

Nos interiores dos segmentos, o peso do primeiro é `distância / mediumDistance`; o do segundo é `(distância−mediumDistance)/(longDistance−mediumDistance)`. A amostra final é mínimo mais a diferença máximo−mínimo vezes o coeficiente em `objeto+0x27C`. **Não se provou que esse coeficiente seja uniforme**; não substituir por 0,5 e chamar isso de original.

**Configuração SMG padrão:** envelopes 5–9 no início, 8–12 a 18, 5–9 a 23. O dano inicialmente **aumenta**, portanto “queda linear monotônica desde a boca” não descreve este perfil. Velocidade de projétil 500; gravityModifier 0; timeToLive 0,28; localPredictOnClient 1. São configurações, não prova de alcance/cadência efetivos em todos os cenários.

**Detalhe de fronteira preservado:** o assembly em `damage-distance.asm:45–66` encaminha a igualdade exata `distância == longDistance` ao ramo de interpolação inicial; acima de longDistance usa o envelope longo. Não corrigi isso na descrição para uma fórmula “ideal”. O epsilon de guarda de mediumDistance é **1,1920929e−7** em `0x00DFBEC0`. Comparações com NaN e parâmetros inválidos não foram modeladas como contrato de gameplay.

**Confiança:** alta nos offsets, interpolação e coeficiente armazenado; média na interpretação do argumento percentual e no contexto de todos os chamadores. Evidência: `decompiled/006e78fc.c`, `decompiled/006e77ce.c`; `selected/006e5dda.c`; `damage-distance.asm`; perfil SMG linhas 89–134.

### 2.4 Hitbox, headshot e critical: lacuna delimitada

**Recuperado:** comandos fire.criticalHitChance e fire.criticalHitDamage em `0x00539CD9` e `0x00539F61` escrevem `templateDoComponente+0xAC/+0xB0`. O perfil SMG declara **0,025** e **20**, respectivamente. Isso é mecanismo configurável de critical; não é prova de multiplicador de headshot.

**Âncoras adicionais:** string `HeadShot` em `0x00DB6478`, com sítios de referência em `0x0060B2A4` e `0x0060BB39`; `IGEHeadShot` em `0x00D491BC/0x00D493BC`. Esses endereços de sítio/string **não são entradas de função nem fórmula de dano**. `0x006A6BBA` é um caminho Soldier com tratamento do objeto de impacto e delegação; `0x006E8895` atualiza componentes do projétil, mas não fecha sozinho a seleção geométrica do osso atingido.

**Não recuperado com confiança:** dimensões e hierarquia dos volumes animados, osso/material→zona, precedência de shield/armor/headshot, compensação temporal do teste e ligação entre evento HeadShot e dano final. Não há evidência para declarar headshot = 2×, nem para converter a esfera de raio 0,75 do browser em hitbox original.

**Confiança:** alta para armazenamento dos dois campos de critical; baixa/não recuperado para hitbox/headshot. Evidência: `selected/00539cd9.c`, `selected/00539f61.c`, `hit-anchors.json`; não equiparar UI/evento a regra de combate.

## 3. Netcode cliente: relógio, estado replicado e interpolação

### 3.1 Base de tempo versus atualização de rede

**Funções:** `0x008649C7` (contador), `0x008649CD` (período), `0x008649D4` (converter contador em tempo), `0x00864982` (ler tempo); inicialização de settings `0x0040975A`; leitura de update rate `0x00699371`.

**Pseudocódigo resumido:** guardar contador inteiro e produzir tempo multiplicando-o por um período constante; expor tempo/contador a gameplay. Settings separados controlam atualização e compensação de rede. O leitor de GSUpdateRate busca a configuração com fallback 10 e, se o resultado é zero, usa um campo da instância.

**Constantes:**

| Local | Valor estático | O que prova |
|---|---:|---|
| `0x01131C40`, double | 1/30 s | base de conversão do contador, nominalmente 30 passos/s |
| `0x00D784C8`, double | 0,0333333351 | intervalo usado no histórico físico |
| init `0x00409A2F` | GSUpdateRate = 10 | default de setting, não medição de envio |
| init `0x004098C2` | GSInterpolationTime = 100 | default inteiro |
| init `0x004098FF` | GSExtrapolationTime = 1200 | default inteiro |
| init `0x00409A6C/0x00409AA9` | mínimo 100 / máximo 1000 | limites de interpolação |
| init `0x00409B1F` | GSUseClientSidePrediction = true | feature flag default |

A interpretação dos inteiros de tempo como milissegundos é sustentada pelo uso de diferenças de timestamps e divisões por **1000** nos consumidores. Também há default de jitter 150 e atraso inicial de action buffer 100 na inicialização. **Não afirmar “o jogo envia 30 snapshots/s” ou “roda a 20 Hz” a partir disso.** Não houve observação de rede, scheduler efetivo ou servidor original.

**Confiança:** alta para constantes/rotinas locais; média para cadência nominal do motor; não recuperada a cadência real de uma partida.

### 3.2 Snapshot parcial: estrutura interna e bitstream não são a mesma coisa

**Funções:** `0x007330D0` (captura de estado), `0x0073246B` (serialização), `0x00734452` (caminho correspondente de aplicação/leitura); classe SoldierNetworkable, vtable `0x00E1A1F4`.

**Pseudocódigo resumido:** capturar estado do soldado, comparar com estado anterior e preparar máscara de alterações; serializar seletivamente campos, com quantização e tratamentos distintos para soldado controlado/observado e para a opção BWOUseOptimizedSoldierNetworkable; receptor reconstrói/aplica os campos no objeto local. Há múltiplas variantes: não existe tamanho único recuperado de pacote.

**Fragmento de esquema recuperado, não protocolo completo:**

- Captura mantém anel de **4** estados, avançando `(índice+1)&3` em `0x007330D0`.
- Na variante não otimizada, escreve/lê uma flag e uma máscara com **23 bits**; na otimizada há caminhos com **20, 16 ou 7 bits** de máscara.
- Estado interno capturado: posição em `snapshot+0x08/+0x0C/+0x10`; vetor obtido do nó físico em `+0x14/+0x18/+0x1C`; ângulos/estados em `+0x44/+0x48/+0x4C/+0x50`; outros campos de postura/arma/status. Esses são offsets na memória do cliente, **não offsets fixos em UDP**.
- O serializer passa precisões de **12 bits** para ângulos em um caminho; em outro usa GSPCOSoldierAnglePrecision, limitado a **12–32**, default 32.
- Chama helpers com escalas **360, 90 e 180** para ângulos, **10 bits/escala 50** para dois campos, e **5 ou 7 bits/escala 1** para outro campo normalizado. A atribuição semântica completa de todos os campos não foi fechada.
- Há otimização de altura Y em relação a consulta do terreno e limiar GSOptimizeYThreshold. Posição não é simplesmente três floats IEEE enviados sempre.

**Não recuperado:** cabeçalho UDP/transport, IDs de mensagens de ponta a ponta, ordem completa dos bits de cada variante, ACK/retransmissão/checksum e framing. Esse fragmento não basta para produzir um cliente compatível. Evidência: `selected/007330d0.c:34–74,89–108`; `selected/0073246b.c:30–67,94–155,168–196,214–238`; `selected/00734452.c`.

### 3.3 Interpolação, extrapolação e input/predição

**Funções:** `0x00733DBE` (SoldierNetworkable), `0x007D4182` (histórico físico), `0x007D423F` (selecionar amostras), `0x007D48D3` (interpolar pose/orientação física).

**Pseudocódigo resumido:** atrasar o tempo de apresentação pelo intervalo escolhido, selecionar duas amostras que envolvam esse tempo e interpolar posição linearmente; tratar orientação com helper próprio. Se o tempo de apresentação ultrapassar o estado mais recente, extrapolar por velocidade recebida ou, na alternativa configurável, pelo delta entre duas posições. O caminho tem limite de extrapolação relacionado a duas vezes o intervalo escolhido; não extrapola para sempre.

**Constantes:** a escolha variável de interpolação lê GSVariableGhostUpdate, limita o intervalo entre os settings **100 e 1000**, e a base padrão é **100 ms**. O histórico de SoldierPhysicsNode usa **16** registros de **0x28 bytes**, com seleção limitada a 14 intervalos anteriores e período nominal de 1/30. Esse anel de 16 é diferente do anel de 4 estados de SoldierNetworkable.

**Input:** `0x006AA9B9` copia **0x46 dwords = 0x118 bytes** do bloco de input antes de processá-lo e consulta eixos via `0x005182D1`. Isso recupera parte do contrato interno de entrada, **não um pacote input de 280 bytes**. Não foi fechado o serializer cliente→servidor nem os bits de botões/sequências/ACKs.

**Predição:** existe flag default GSUseClientSidePrediction e caminho de reaplicação por contador em componentes como recoil. Não foi recuperado um contrato completo de fila de comandos não reconhecidos, rollback e replay da locomoção autoritativa. A presença da opção não certifica reconciliação completa. Para o browser, interpolação remota está bem fundamentada; um protocolo WS próprio com input-only continua sendo reconstrução independente.

**Confiança:** alta para interpolação/extrapolação/históricos; média para semântica de alguns estados; baixa/não recuperado para wire format completo de input e reconciliação. Evidência: `selected/00733dbe.c:86–178,183–230`; `selected/007d423f.c`; `decompiled/007d4182.c`; `decompiled/007d48d3.c`.

## 4. Veículos: transmissão, forças e asas

O estudo independente de veículos está em `rea/vehicle-notes.md`; os achados abaixo foram confrontados com os exports e constantes do PE. **Enums c_ET*→classe→flags e todos os setters→offsets ainda não estão fechados.** Assim, distinguir física de Engine/CarEngine/Wing de atribuição completa a um Willys/Sherman/Spitfire é obrigatório.

### 4.1 Jipe / CarEngine

**Funções:** `0x007AA035` (atualização), `0x007A9D31` (realimentação), `0x007A9C96` (média de amostras), vtable CarEngine `0x00E4588C`, slot `+0xA8`.

**Pseudocódigo resumido:** colher comando e realimentação física; calcular resposta normalizada; atualizar fator de acoplamento; abrir/fechar progressivamente a transmissão; pedir subida/redução de marcha e aplicá-la quando o acoplamento está quase aberto; zerar acumuladores de realimentação para a etapa seguinte. Isso é mais do que uma velocidade-alvo instantânea/modelo bicicleta.

**Constantes/expressões:** acoplamento varia com **2×dt / cfg[+0x538]**, limitado a 0/1; troca pendente é aplicada perto de **0,05**; subida exige, entre outros testes, acoplamento acima de **0,95**; redução usa limiar **0,55**; resposta final limitada a **[−1;1,2]**. Campo de realimentação médio = soma/número de amostras, ou zero se não há amostras. Há proteção/acumulador de motor, mas suas unidades não foram certificadas.

**Configuração Willys:** c_ETNewCar2, torque 800, diferencial 20, numberOfGears 2, gearChangeTime 0,8, relações declaradas 0,8/0,6/0,5/0,3/0,2. Não confundir número de relações declaradas com número de marchas efetivamente utilizado.

**Confiança:** alta nos ramos matemáticos locais; média na associação à transmissão de jipe; baixa para pneus, suspensão, contato, unidades do torque e equivalência de dirigibilidade.

### 4.2 Tanque / Engine e assistência de giro

**Funções:** `0x007A942A` (atualização de Engine), `0x007A8C6D` (forças), vtable Engine `0x00E454DC`, slots `+0xA8/+0x1B4`.

**Pseudocódigo resumido:** integrar comando/realimentação, aplicar limites, selecionar marcha e chamar aplicação de força. Um ramo, condicionado por flags, acrescenta uma contribuição no eixo Y de um acumulador físico apenas enquanto a velocidade/rotação correspondente está abaixo de um limite; muda o sinal conforme o comando. Estrutura compatível com assistência de giro de esteiras, mas a identificação exclusiva do ramo como tanque permanece inferência.

**Constantes/estrutura:** condição `(flags & 6)==6`; usa parâmetros `cfg+0x75C/+0x760`, uma razão de estado e helper do motor. Em `0x007A8C6D`, um ramo forma intensidade intermediária com **0,1×abs(comando) + abs(erro)×erro**, isto é, termo quadrático com sinal. Outro ramo usa resistência projetada e atenuação limitada por velocidade; há subramo que aplica forças opostas em pontos distintos, um binário de forças capaz de produzir momento.

**Configuração Sherman:** massa 33.000, drag 0,5, gravityModifier 1,5; c_ETTank; torque 17; diferencial 13; trackTurnAcceleration 30; trackTurnSpeed 0,85. O pareamento exato desses últimos dois comandos com `+0x75C/+0x760` **não foi demonstrado**.

**Confiança:** média nos papéis físicos, alta na presença dos ramos/constantes; baixa na integração de chassis/esteiras e ligação de todos os enums. Não apresentar esses trechos como simulador completo de tanque.

### 4.3 Avião / Wing

**Funções:** `0x007D575D` (lei escalar aerodinâmica), `0x007D589B` (PhysicsWing), `0x007AB191` (Wing); vtable PhysicsWing `0x00E5751C`, slot de atualização `+0xF4`.

**Pseudocódigo resumido:** obter velocidade no ponto da asa, normalizar uma cópia, projetá-la num vetor auxiliar e obter ângulo; produzir termo angular, multiplicar por velocidade ao quadrado e escala; transformar força local e aplicá-la no ponto, ao corpo associado quando existente. Há atenuação ambiental/por altura e limites de força.

**Lei recuperada em notação própria:**

- Seja d a projeção usada pelo helper e v o vetor de velocidade. O ângulo θ é asin(clamp(d,−1,1)) em graus.
- Para |θ|<45°, o termo angular P é θ×(45−|θ|)/506,25; fora disso, P=0.
- Intensidade = **(0,25×d + 0,75×P) × |v|² × escala × 0,0025**.
- Portanto os extremos da parábola ocorrem em ±22,5°. **A força total não zera obrigatoriamente em 45°**, porque permanece o termo linear de 25%.

**Constantes ancoradas:** conversão para graus 57,295776 em `0x0112E680`; 45 em `0x00E0337C/0x00E57708`; 506,25 em `0x00E57700`; pesos 0,25/0,75 em `0x00D51240/0x00D51238`; escala ≈0,0025 em `0x00E576F8`. PhysicsWing limita intensidade a **[−200;200]** usando `0x00E57718/0x00DF35A8`; sua escala inclui divisor **−9,82** em `0x00E57178`.

**Configuração Spitfire:** superfícies distintas, por exemplo rudder wingLift/flapLift 10/3, cauda 30/8, asa vertical 12/0, flaps esquerdo/direito 9/8. Propulsão separada: torque 500, diferencial 100, efeito máximo 18/10. Não confundir asa com motor.

**Confiança:** alta para a lei escalar e limites; média para interpretação aerodinâmica e unidades; baixa para avião completo, estol de gameplay, controle, colisão e parâmetros efetivos de todas as superfícies. O helper de arco-seno foi conferido até o import `_CIasin`; não foi inferido pelo nome Wing sozinho.

Evidência de veículos: `decompiled/007aa035.c`, `decompiled/007a942a.c`; `selected/007a8c6d.c/.asm`, `selected/007d575d.c`; `decompiled/007d589b.c`; configurações nas pastas `configs/Vehicles_server/{bri_jeep_willys,bri_tank_sherman,bri_plane_spitfire}/`; `constant-values.json` e `vehicle-notes.md`.

## 5. Habilidades: consumo de comandos, duração e cooldown

### 5.1 Ponte .tweak → componente/template → objetos de status

**Funções/ponte:** `0x0061B6D2` para ability.addHealAreaItem; `0x0061AD39` para ability.addUserSpeedModItem; `0x00545AAC` para ammo.timeToStayActive; `0x00545D28` para ammo.usageInterval; `0x0070BF29` para ativação/instalação de efeitos; construtores `0x007A29C9` (HealAreaStatusItem) e `0x007A2287` (modificador de velocidade de outra classe de status).

**Pseudocódigo resumido:** o comando recupera o componente/template ativo, lê o número exigido de argumentos e os encaminha ao método do componente; os scalars são guardados no template. A ativação da arma-habilidade consulta o conjunto de propriedades resolvidas do usuário, cria objetos de status apropriados, copia duração/parâmetros e os insere no gerenciador do alvo. Há critérios de contexto/equipe/classe e métodos distintos para aplicação/remoção. Logo carregar os números de um .tweak não produz seu efeito sem esses estados e despachos.

**Detalhes comprovados:**

- addHealAreaItem aceita **4 argumentos** e encaminha ao virtual `+0x144` do componente retornado por `0x0091CC55`. addUserSpeedModItem possui executor distinto; não é alias de uma variável de velocidade.
- timeToStayActive → template do ammo `+0x70`; usageInterval → `+0x74`, pelos dois executores acima.
- `0x007A29C9` instala vtable `0x00E4345C`, identificada por RTTI como HealAreaStatusItem, e guarda campos próprios de raio/efeito/alvo; `0x007A39B4` consulta candidatos em área e restringe destinatários por identidade/equipe, com caminho também para ocupantes.
- O heal é encaminhado a serviços de gameplay/eventos; **não foi fechado aqui o contrato numérico final porcentagem de HP versus HP absoluto**, nem todos os efeitos de vida/escudo/DOT. O comentário do TWEAK sozinho não resolve essa ambiguidade.

**Configuração HealArea deste ZIP:** addHealAreaItem **8 1 15 5**, timeToStayActive **1**, usageInterval **20**, delayToUse **0,7**; arma desabilitada em veículo. Increase_Run_Speed: parâmetros **1,1 / 1,2 / 1,4 / −1 / 10 / 4**, activeTime **4**, usageInterval **15**, delayToUse **0,7**. Os rótulos percentuais/classes dos comentários são dados de fonte, não ABI de método autenticada.

**Confiança:** alta para despachos, quatro argumentos de heal e campos do ammo; média para instalação e elegibilidade; baixa para fórmula final de cura e resolução completa de upgrades/includes.

### 5.2 Active time e usageInterval em AbilityAmmoComp

**Funções:** `0x0070BF29` (ativação), `0x0070B8A9` (tick), `0x0070B96F` (rotina de término/desativação), `0x0070B846` (gate), `0x0070BA3D` (ajuste de progresso).

**Pseudocódigo resumido:** copiar duração do template ao temporizador da instância; a cada atualização, reduzir o restante positivo por `dt`; quando ele cruza abaixo de zero e a duração configurada é positiva, solicitar encerramento/troca de estado pelo dono. A rotina de término preserva o restante, zera o temporizador ativo e, sob certas condições, grava o tempo corrente como referência de uso. O gate rejeita reutilização enquanto o tempo corrente não ultrapassa a referência mais usageInterval. Existem sentinelas e ramos condicionais: não é seguro tratar toda habilidade como dois setTimeouts independentes.

**Campos/constantes:** template em instância `+0x58`; duração restante `+0x5C`; cópia de restante `+0x60`; referência temporal `+0x64`. Sentinel **−1**; tempo é o relógio `0x00864982`. No gate, igualdade com referência+intervalo ainda bloqueia; no tick, a ação de expiração está no teste **restante < 0**, não `<=0`. O decompilador apresenta retornos como status x87 em parte do gate; não se recuperou seu tipo C++ original.

**Limite importante:** há carimbo em uma rotina de término, além de condições de dono/veículo/estado. **Não declarar sem prova que cooldown começa sempre no aperto da tecla**, nem que o ciclo total é sempre duration+usageInterval. Também não foi certificada a sobrevivência de todos esses timers à morte/reconexão.

**Confiança:** alta para campos/decremento/gate local; média para início efetivo do cooldown em todas as habilidades. Evidência: `decompiled/0070b8a9.c`, `decompiled/0070b96f.c`, `decompiled/0070b846.c`, `decompiled/0070ba3d.c`; `selected/00545aac.c`, `selected/00545d28.c`.

### 5.3 CoolDownComp é outro mecanismo

**Funções:** `0x00775718` (construtor), `0x007756B1` (ativação via interface), `0x007756C8` (desativação), `0x007756D7` (atualização), `0x0062A3CE` (comando coolDown.coolDownTime). RTTI/vtable `0x00E2EAF4`.

**Pseudocódigo resumido:** ativar apenas se ainda inativo, guardando o tempo atual; em cada tick, se ativo, comparar agora com início mais duração do template; quando agora é estritamente maior, chamar a desativação pela interface. O construtor inicializa o timestamp com **−1** e o estado com falso.

**Constantes/estrutura:** na visão completa do objeto, ativo `+0x24`, timestamp `+0x28`, template `+0x20`; o getter de duração é chamado pelo subobjeto de template `+0x24`, slot `+0x14`. Os executores de interface usam um `this` deslocado; offsets `+0x0C/+0x10` vistos em `0x007756B1` não são offsets absolutos do objeto completo.

**Confiança:** alta para o temporizador local e comparação estrita. Não confundir esse componente com ammo.usageInterval ou cooldown de reaplicação em um receptor de escudo. A existência de um componente chamado CoolDown não prova que todas as habilidades o usam.

## 6. Resultado prático e lacunas ainda abertas

### Comportamentos recuperados que justificam implementação limpa

1. Input horizontal suavizado por coeficientes por atualização, com normalização diagonal e velocidades por estado/classe.
2. Impulso vertical de pulo escalado por template, distinguindo gravidade configurável do default físico e do divisor de asa.
3. Sprint com energia, limite estrito de início, pedido consumido e bloqueio temporário de recuperação.
4. Câmera chase com perfil de postura/zoom e consulta de obstrução; a distância tem ponte explícita de setter a consumidor.
5. Dispersão acumulada e sequência de índices sincronizada; dano por envelopes interpolados, incluindo aumento inicial da SMG e coeficiente por projétil, em vez de dano fixo ou midpoint obrigatório.
6. Interpolação/extrapolação remota com buffers distintos e base de tempo separada de taxa de replicação.
7. Transmissão progressiva e lei de asa com curva angular concreta, mantendo como inferência os vínculos ainda não fechados de enums/templates.
8. Habilidades com active timer, gate de uso e objetos de status, não só valores de configuração e áudio.

### O que este relatório não recupera

- Motor físico completo: colisão do soldado em degraus/rampas, solver de contato, pneus/suspensão/esteiras e controle completo de voo.
- Fórmula universal de headshot/critical e hitboxes animadas.
- Protocolo nativo completo de snapshot/input, handshake e reconciliação/lag compensation.
- Cadência efetiva de rede/partida ou prova de que defaults não sofrem overrides.
- Fórmula integral de heal/shield/DOT por nível e regras completas de vida/morte/cooldowns persistentes.
- ABI C++ correta de todas as interfaces. Pseudocódigo não equivale a código portável pronto.

Essas ausências são lacunas de recuperação, não autorização para completar a referência com regras HOST sem sinalizá-las. O escopo foi investigação estática; não houve implementação, teste de gameplay, deploy nem anúncio de paridade.

## 7. Artefatos para auditoria e retomada

Raiz `/root/bfh-work/rea/`:

- `identity.json`, `final-verification.json`: identidades, limites e readback final.
- `archive-inventory.json`, `extraction-manifest.json`: membros consultados/extraídos e hashes.
- `sections.json`, `strings.json`, `hit-anchors.json`, `constant-values.json`: mapas de bytes e constantes. Em constant-values os dois decodes float/double são exploratórios; usar a largura real da instrução, não o valor que pareça mais plausível.
- `vtables.json`, `extra-vtables.json`, `physics-manager-vtables.json`: associação RTTI→vtable→entradas. Alguns arrays têm limite de coleta; não são descrições completas de todas as classes.
- `raw-anchors.tsv`, `command-bridge.json`, `raw-call-xrefs.json`: ponteiros/calls brutos e ligação dos executores.
- `decompiled/*.c`: primeira exportação seletiva, 1.617 arquivos; `selected/*.c/.asm`: aprofundamentos por entrada, com assembly e leituras de dados para checagem.
- `DumpBFH.java`, `ProbeBFH.java`: scripts usados; `ghidra-analysis.log`, `headless-console.log`, `ghidra-probes*.log`, `probe*-console.log`: saídas reais, incluindo o timeout e os salvamentos bem-sucedidos.
- `damage-distance.asm`, `sprint-region.asm`, `gravity-command.asm`, `physics-system-registration.asm`, `pe-headers.txt`: conferências GNU independentes.
- `vehicle-notes.md`: notas da leitura independente dos cinco caminhos físicos de veículos, com limites explícitos.

A prova de execução aqui é **das ferramentas de análise estática sobre o arquivo**, jamais execução do jogo. O original continua identificado pelo mesmo SHA256.

DONE
