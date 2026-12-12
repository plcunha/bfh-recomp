# Física de veículos BFH — leitura estática

## Escopo e grau de prova

Analisadas **cinco rotinas**, não apenas RTTI. Fontes: `decompiled/*.c`, `selected/007d575d.c`, `selected/007a8c6d.asm`, `vtables.json`, `sections.json` e três `.tweak`. Conferência pontual com `objdump` e leitura dos bytes do PE; **nenhuma execução de BFH, DLL, Wine, emulação ou importação de projeto Ghidra**.

Binário: `/root/bfh-originals/archive-org/exe/bfheroes.exe`. SHA256 calculado: `08b1bbaa715cea270aae1718c2f0bfbca336708ded47c2ff53d82ad8cc101ac7`.

Endereços são VAs preferenciais do PE. Offsets abaixo são **bytes**, não índices do `int *` gerado pelo Ghidra. Os rótulos descritivos são interpretação, não símbolos C++ recuperados. A presença em vtable comprova associação à classe, não quais instâncias recebem cada configuração. Os valores numéricos dos enums `c_ET*` permanecem desconhecidos.

## 1. `0x007AA035–0x007AA9B3`: atualização de CarEngine

**Âncora:** vtable `CarEngine` em `0x00E4588C`, slot `+0xA8`. Configuração apontada pelo objeto em `+0x258`.

**Pseudocódigo em palavras próprias:** obtém comandos e estado físico; trata motor desligado e comandos especiais; combina entrada com um fator de acoplamento; calcula uma resposta normalizada usando realimentação acumulada; limita essa resposta; atualiza o acoplamento e pede mudanças de marcha. A marcha só muda quando o acoplamento está quase aberto. Ao final, move/zera acumuladores de realimentação.

Campos visíveis: entrada em `+0x1B8`, resposta em `+0x26C`, acoplamento em `+0x28C`, marcha em `+0x290`, pedido de mudança em `+0x2B4`. Esses nomes são inferidos pelo uso. `FUN_007A9C96` confirma que a realimentação é `obj[+0x294] / inteiro[+0x298]`, ou zero quando não há amostras.

Detalhes úteis:

- Acoplamento sobe/desce com incremento `2 × dt / cfg[+0x538]`, limitado respectivamente a 1/0; não é troca instantânea.
- Pedido de marcha é aplicado quando acoplamento ≤ aproximadamente **0,05**. O fator entre relações da marcha atual e futura é guardado em `+0x2B8`.
- Subida considera resposta acima de `cfg[+0x530]`, marcha abaixo de `cfg[+0x524]` e acoplamento acima de **0,95**, além de testes físicos adicionais. Redução usa resposta reescalada pela razão entre relações e limiar **0,55**; há restrição para marchas menores que 2.
- Resposta final é limitada a **[-1; 1,2]**, não simplesmente [-1; 1].
- Existe acumulador em `+0x260`: acrescenta `abs(resposta) × cfg[+0x6F0]`, subtrai `cfg[+0x6F4]` e desliga o motor ao alcançar 1. Parece aquecimento/proteção; **não há `dt` explícito nesse trecho**, logo não atribuir unidades por segundo.

**Jipe:** Willys declara `c_ETNewCar2`, torque 800, diferencial 20, duas marchas, troca 0,8 e relações `.8 .6 .5 .3 .2` (linhas 186–203). O binário mostra uma arquitetura compatível com transmissão/acoplamento, mas falta a cadeia construtor/factory/setters para provar que esse enum seleciona esta classe e que cada propriedade ocupa os offsets citados. Não reconstruí atrito de pneus nem contato roda-solo.

## 2. `0x007A942A–0x007A9C2B`: atualização de Engine e assistência de giro

**Âncora:** vtable `Engine` em `0x00E454DC`, slot `+0xA8`.

**Pseudocódigo:** integra estado de comando a partir de velocidade/realimentação, aplica limites e proteção de motor; sob uma combinação de flags, acrescenta uma contribuição no eixo Y de um vetor físico; sobe/desce marcha por limiares; chama a rotina virtual de forças, slot `+0x1B4`.

O ramo `(flags & 6) == 6`, com resposta não desprezível e `(obj[+0x2BC] & 3) == 3`, compara o módulo do componente Y retornado pelo slot físico `+0x68` com `FUN_007A9C2C() × cfg[+0x760]`. Abaixo desse limite, calcula incremento com `cfg[+0x75C]`, uma razão de estado físico e o mesmo helper; inverte o sinal quando a resposta é negativa; soma ao Y do vetor do slot `+0x80` e escreve pelo slot `+0x84`. **É evidência de assistência de giro limitada**, mas a classificação exata como torque, impulso angular ou outro acumulador ainda requer o integrador.

**Tanque:** Sherman declara `c_ETTank`, torque 17, diferencial 13, `trackTurnAcceleration 30` e `trackTurnSpeed 0.85` (linhas 533–540). A dupla aceleração/limite combina com esse ramo, mas **não está demonstrado** que essas propriedades correspondam a `+0x75C/+0x760`, nem que a máscara 6 seja exclusivamente de tanque. `param_3` aparece como float e é testado bit a bit: protótipo defeituoso, não um terceiro parâmetro físico confiável.

## 3. `0x007A8C6D–0x007A9429`: geração/aplicação de forças de Engine

**Âncora:** `Engine`, slot `+0x1B4`, chamado no final de `0x007A942A`. A decompilação contém endereços de retorno apresentados como floats/ponteiros; a interpretação abaixo usa também o `.asm` exportado.

**Pseudocódigo:** verifica habilitação, contexto físico e posição relativamente a uma superfície; escolhe ramo pela flag `0x20`; transforma direção/velocidade; calcula intensidade; escala vetores e envia força associada a um ponto ao slot físico `+0xA0`.

- **Sem `0x20`:** obtém uma projeção de velocidade e a limita; forma erro `e = resposta − projeção_limitada`; a intensidade intermediária é `abs(resposta) × 0,1 + abs(e) × e`. Portanto existe um termo quadrático **com sinal**, não apenas força linear no acelerador. Helpers e coeficientes posteriores ainda escalam o resultado.
- **Com `0x20`:** intensidade inicial combina `FUN_007A8BD9(0) × obj[+0x280]` e um termo resistente `−(abs(obj[+0x280])+1) × produto_escalar / cfg[+0x6E8]`. Depois atenua por `1 − clamp(velocidade_horizontal / cfg[+0x744], 0, 1)`.
- Resposta abaixo de epsilon **1,1920929e-7** reduz intensidade por **0,05**; pode acrescentar termo de velocidade projetada quando seu módulo excede **3**.
- Um subramo aplica metade da intensidade num ponto e força oposta num ponto espelhado relativamente à posição central: estrutura de **binário de forças**, capaz de gerar momento sem resultante translacional, conforme a geometria efetiva.

O slot `+0xA0` de `PhysicsWing` resolve para `0x007D2073`: usa deslocamento do ponto e `FUN_006CBCD1` na aplicação. Isso sustenta a leitura de força em ponto; não recupera sozinho todas as unidades. A flag `0x20` **não foi identificada como enum de avião/barco**. Não atribuir todos esses ramos ao Spitfire.

## 4. `0x007D575D–0x007D589A`: lei escalar aerodinâmica

Este helper fornece o resultado físico mais definido. O `this` representa um vetor `v`; argumentos explícitos são vetor auxiliar `n` e escala `S`. Os nomes são notação local.

**Pseudocódigo:** mede o módulo de `v`; retorna zero se for zero; normaliza uma cópia; calcula produto escalar `d` com `n`; limita `d` a [-1;1] antes de aplicar arco-seno e converter para graus. Para ângulos de módulo menor que 45°, produz uma parábola assinada; fora dessa faixa, zera **somente o termo parabólico**. Combina esse termo com uma parcela linear e multiplica por velocidade ao quadrado e escala.

Expressão resumida, não transcrição de código:

- `θ = asin(clamp(d, −1, 1)) × 57,295776`;
- `P = θ × (45 − |θ|) / 506,25`, se `|θ| < 45°`; caso contrário, `P = 0`;
- `resultado = (0,25 × d + 0,75 × P) × |v|² × S × 0,0025`.

A parábola tem extremos ±1 em ±22,5°. **Não é correto dizer “a sustentação zera em 45°”**: o termo linear de 25% continua presente. O algoritmo não é uma tabela aerodinâmica nem prova de um modelo realista de estol.

Verificações independentes: `0x0048F7D2` é produto escalar de três componentes; `0x004F8266` divide vetor pelo escalar; `0x00658D67` limita argumento e chama `0x008AEAAC`, cujo IAT `0x012B9860` aponta para o nome importado **`_CIasin`**.

## 5. `0x007D589B–0x007D5CCF`: preparação e aplicação em PhysicsWing

**Âncora:** vtable `PhysicsWing` em `0x00E5751C`, slot `+0xF4`. Configuração em `obj[+0x260]`.

**Pseudocódigo:** forma ponto usando posição e deslocamento `cfg[+0x37C..+0x384]`; obtém velocidade no ponto; dependendo da posição relativamente à superfície, subtrai um vetor do serviço ambiental; transforma vetor auxiliar; chama a lei acima; atenua o resultado por altura ou por um multiplicador indireto; limita a intensidade a **[-200;200]**; monta vetor local `(0, −intensidade, 0)`, transforma-o e aplica no ponto, ao corpo associado quando existe.

A escala enviada ao helper inclui soma de dois valores de configuração `+0x370/+0x374`, um valor do serviço global e divisor **−9,82**. O significado do valor global não está fechado. Um caminho multiplica por `1 − clamp(altura / escala_ambiental, 0, 1)`. A identidade desse serviço como água/atmosfera não foi provada. O multiplicador em `0x0112E698` é **ponteiro**, não float literal recuperável diretamente do arquivo.

**Avião:** Spitfire possui várias Wings: rudder 10/3, cauda 30/8, asa vertical 12/0 e flaps esquerdo/direito 9/8 para `setWingLift/setFlapLift` (linhas 363–474). Esses valores corroboram parametrização por superfície, mas não comprovam os offsets sem setters. Seu motor físico separado declara torque 500, diferencial 100 e limites de efeito 18/10 (linhas 478–508): não confundir a lei de asa com a propulsão.

## Constantes e limites da conclusão

Constantes resolvidas pela tabela de seções: `0x00E0337C` float 45; `0x00E57708` double 45; `0x00E57700` double 506,25; `0x00D51240` double 0,25; `0x00D51238` double 0,75; `0x00E576F8` double ≈0,0025; `0x0112E680` float ≈57,295776; `0x00E57178` double ≈−9,82; `0x00DF35A8/0x00E57718` doubles ±200. **Largura importa:** `0x00D78BC8` é double ≈0,05; lê-lo como float produz lixo aparente.

Há evidência de transmissão progressiva, força não linear, assistência de giro e lei de asa quadrática com curva angular explícita. Permanecem abertos enum→flags→classe, setters→offsets, unidades de vários acumuladores, helpers ausentes e integração/contacto completos. **Não há prova de equivalência de motor, simulação ou runtime.** Único arquivo criado/modificado nesta tarefa: estas notas.
