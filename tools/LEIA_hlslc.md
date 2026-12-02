# hlslc_host — compilador HLSL de verdade (o que faltava no runtime)

O runtime recompilado nao consegue compilar HLSL: `D3DXCompileShader` devolve
`vs_3_0 + END` (programa vazio). Sem tabela de constantes, o `SetMatrix` do
efeito nao tem destino e nenhuma matriz chega ao desenho — e' a causa medida do
mundo sair preto.

## A saida

O wine 9.0 desta maquina traz `d3dcompiler_43.dll`, que delega ao
**vkd3d-shader 1.10 (Wine bundled)** — e essa versao tem frontend HLSL. Ou seja:
existe um compilador HLSL->SM1.x funcionando aqui, so' nao estava sendo usado.

`tools/hlslc_host.c` chama `D3DCompile` dessa DLL via mingw + wine:

    x86_64-w64-mingw32-gcc -O2 -o hlslc_host.exe hlslc_host.c
    wine hlslc_host.exe <fonte.hlsl> <entry> <profile> <saida.cso>
    wine hlslc_host.exe --batch <lista.txt>       # lista: hlsl|entry|profile|saida

Verificado: `VSimpleShader/vs_1_1` -> 1128 bytes, magic `0xFFFE0101`, com bloco
`CTAB`. Bytecode real, com tabela de constantes.

## Limite conhecido

Os dumps de memoria em /tmp/hlslc (`in_*.hlsl`, `fxNNN_*.hlsl`) estao CORTADOS em
fronteiras de chunk de 4 KB: declaracoes terminam no meio e retomam com outro
token. O erro de sintaxe sempre cai numa coluna dessas emendas. Eles NAO servem
como fonte.

A fonte boa sao os `.fx` decifrados em `runtime/t_fxinc/fx*.fx`: completos, com
`technique`/`pass`/`VertexShader = compile vs_1_1 Entry(args)`. Falta so'
pre-processar Cg->HLSL (vec4->float4, mat4x4->float4x4, scalar->float, remover
blocos `technique`/`pass` e anotacoes `<...> = {...}`) antes de alimentar o host.

## Pre-processador Cg -> HLSL (tools/cg2hlsl.py)

Os `.fx` decifrados compilam, mas so' depois de normalizar o Cg. Cada regra
abaixo existe por um erro REAL medido com o compilador:

| regra | erro que ela resolve |
|---|---|
| remover `technique`/`pass`/`asm{}` | D3DCompile nao compila efeito, so' shader |
| inlinar `#include` -> `inc_<base>.fx` | sem os structs/globais, todo entry falha |
| `vecN`->`floatN`, `matCxR`->`floatCxR`, `scalar`->`float` | tipos do Cg |
| remover `typedef vector<float,2> float2;` | "Type 'float' is already defined" |
| remover inicializador global | "not yet implemented feature: Uniform initializer" |
| remover `#line` | desalinha a numeracao dos erros |
| remover `:register(...)` e anotacoes `<...>` | lixo da emenda de chunk |
| remover `};>` | resto de anotacao truncada |
| unificar `sampler1D/2D/CUBE` -> `sampler` | tex1D x tex2D exigem tipos diferentes |
| mover uniforme sem semantic para global, **renomeado para o argumento** | "Parameter 'wvp' is missing a semantic" |

### A regra que quase passou batido
`compile vs_1_1 VSimpleShader(viewProjMatrix)` significa: o shader le a GLOBAL
`viewProjMatrix`. Se o parametro uniforme `wvp` for promovido a global com o
NOME DELE (`wvp`), o bytecode fica valido mas o `SetMatrix("viewProjMatrix")`
do jogo escreve num registrador que o shader nao le — compila e nao funciona.
O rename tem de ser parametro -> argumento. Verificado: o CTAB do
`VSimpleShader/vs_1_1` sai com `viewProjMatrix`, nao `wvp`.

### Cuidado com regex em arquivo minificado
Estes `.fx` sao linhas de ~10 KB. Um `<[^>]*$` para "anotacao truncada" come o
RESTO DA LINHA a cada `<` de comparacao: apagou uma declaracao inteira e o
erro virou "No compatible 5 parameter declaration". So' casar `<` no fim da
linha (`<\s*$`) ou seguido de membro tipado.

## ONDE ESTE CAMINHO NAO BASTA (medido, nao suposto)

Tres fatos, todos verificados nesta sessao:

1. **O runtime nunca chama `D3DXCompileShader`.** Nenhuma rodada registrou
   `[fx] CompileShader`/`CompileEffect`. O jogo usa `D3DXCreateEffect(device,
   src, ...)` e o runtime implementa o objeto de efeito parseando o fonte por
   conta propria (`fxp_parse`). O gancho `m == 60` em com.c e' codigo morto na
   pratica: o banco de shaders so' seria consultado se aquela funcao fosse
   chamada. Ligar `SHADERCACHE=` nao mudou nada — zero linhas `[shader]`.

2. **O backend GL nao executa bytecode D3D.** bfh_gl.c tem dois pipelines
   fixos escritos a mao (`VS_TV`/`FS_TV`) que recebem vertices JA' EM CLIP
   SPACE e so' multiplicam cor por textura. Nao existe tradutor SM1.x->GLSL
   (grep por opcode/SM1/translator: 0 ocorrencias). Bytecode compilado sem
   executor nao desenha nada.

3. **O efeito que usa `WorldView`/`TexGenS`/`TexGenT` e' o `SwiffMenu.fx`
   (fx019)**, o menu Flash — nao o terreno. Por isso `mView` chegou identidade
   e `mProj` ortografica de tela: aquele efeito desenha UI em 2D.

## Consequencia

Compilar os shaders era necessario e nao e' suficiente. O que falta e' um
CAMINHO DE EXECUCAO: ou (a) tradutor D3D SM1.x -> GLSL + binding de constantes
(o que wined3d/dxvk fazem), ou (b) caminho de transformacao no CPU alimentado
pelas matrizes certas.

O `SHADERCACHE` em com.c fica: esta' correto e passa a valer no dia em que o
jogo (ou um caminho nosso) chamar D3DXCompileShader.

## MEDICAO DECISIVA: o que o efeito do mundo realmente recebe

Run TER5/TER6, present 756+, cena carregada (`scene=13595/43.8M`,
119k draws, 1.7M tris). Seis objetos de efeito distintos; o dos objetos do
mundo e' `self=0x30034b40` e ele seta, por OBJETO:

    SetBool  bAlphaBlend  = 1
    SetInt   dwSrcBlend   = 5      (D3DBLEND_SRCALPHA)
    SetInt   dwDestBlend  = 6      (D3DBLEND_INVSRCALPHA)
    SetBool  bAlphaTest   = 0
    SetInt   dwZFunc      = 8      (D3DCMP_ALWAYS)
    SetBool  bZWriteEnable= 0
    SetMatrix mWorld / mView / mProj   (mView identidade, mProj ortografica 1/400 x 1/300)
    SetTexture texture0

Duas conclusoes que derrubam teorias anteriores:

1. **Nao falta tabela de constantes.** O mundo nao usa `SetVertexShaderConstantF`
   (vsc=0), nao chama `SetTransform` (xform V=P=W=0) e nao tem camera 3D:
   `mProj` e' ortografica de tela. O motor transforma no CPU e entrega os
   vertices em espaco de tela — exatamente o que `VS_TV` do bfh_gl.c espera.
2. **O estado de render vem por parametro de EFEITO**, nao por
   `SetRenderState`, e o runtime lia so' `g_rs[]`. Mapeado em com.c
   (dwZFunc->g_rs[23], bZWriteEnable->g_rs[14], blend->g_rs[19/20/27]).

**Medido depois do patch: NENHUMA diferenca.** `frame_0800.png` tem o mesmo
MD5 (10406887f388) do frame do build anterior sem o patch. O conteudo visivel
sao ~24k pixels visiveis numa caixa central 334..962 x 282..574, identico em
todas as rodadas — um elemento estatico (splash/carregamento), nao o mundo.
O patch de estado nao e' a causa do preto; fica no codigo porque o mapeamento
esta' correto, mas nao deve ser apresentado como correcao.

Pendente: 119k draws e 1.7M tris sao submetidos e nao produzem pixel. O
proximo passo e' seguir UM desses draws com DRAWLOG/TRIDBG e ver onde ele
morre (vertex buffer, indice, viewport, ou descarte por estado).

## A CAUSA DO MUNDO PRETO (medida e corrigida)

Sonda `[scene]` (SCENELOG=1, agora disparando por `g_scn_draws > 0`, nao por
presente) mostrou o draw #1 do mundo:

    rt=26 pt=4 nv=4095 decl=0x30016b30 stride=24 p_off=0 p_type=4 tex=0
    M[3] = 0.0423 -2.5371 0.2341 1.0000
    v0 obj=(16 114 12) clip=(0.0590 -0.8003 0.1141 1.0000)

Vertice e matriz estavam CERTOS: clip dentro do NDC, z=0.114 passando em
ZFUNC=LESSEQUAL. O problema era a COR.

`idx_decl()` fazia, quando nenhum elemento USAGE=10 (color) existe:

    if (c_off < 0){ c_off = 12; c_type = 4; }

Esse fallback e' do layout do NFSU2 (pos@0, color@12, uv@16), onde o offset 12
REALMENTE e' a cor. Num decl `pos+normal` (stride 24) o offset 12 e' a NORMAL:
float lido como D3DCOLOR vira bytes quase nulos -> preto. Somado a `tex=0`
nesse draw, o fragmento saia 0,0,0.

Fix: quando nao ha elemento de cor, marcar `c_type = 99` ("sem cor") e usar
identidade (1,1,1,1) no draw, deixando a textura/iluminacao dar a cor.

MEDIDO, mesma build/present 800, antes e depois:

    antes:  cores distintas 3280   pixels pretos 89,6%
    depois: cores distintas 10898  pixels pretos  2,0%   (bbox = tela inteira)

## CORRECAO da secao anterior (importante)

Eu escrevi acima que o fix de cor levou o frame de 89,6% para 2,0% de preto.
**Isso estava errado.** A comparacao de MD5 em uma rodada com dumps de menu E
mundo no MESMO processo mostrou:

    QA frame_0700  md5=999dc3fd14   10898 cores    2,0% preto   (MENU)
    QA frame_0880  md5=10406887f3    3280 cores   89,6% preto   (MUNDO)
    C1 frame_0800  md5=999dc3fd14   10898 cores    2,0% preto   (era o MENU)

O frame "de 2,0%" era o MENU, nao o mundo. O mundo em 880 tem MD5 byte-identico
ao frame preto do build anterior: **o fix de cor nao mudou o mundo**.

Licao (a mesma de sempre, que eu repeti): numero de presente NAO identifica o
conteudo. Dois builds dumpados em "present 800" estao em estados diferentes.
Compare sempre pelo mesmo CONTEUDO, e quando puder, no mesmo processo.

O fix `c_type=99` fica (ler a normal como D3DCOLOR esta errado de qualquer
forma), mas esta' NAO VERIFICADO como correcao do mundo preto.

## ONDE O MUNDO MORRE: medidas por target (present 880, mesmo processo)

    frame_0880  3280 cores   89,6% preto   <- e' o rt26, e' o que aparece na tela
    rt26_0880   3264 cores   89,6% preto
    rt27_0880      1 cor    100,0% preto   <- 20.112 draws / 577.400 tris, ZERO pixel

O mundo nao "nao e' desenhado": ele entra no rt27 e nao produz fragmento.

Sonda [scene] restrita a rt27, draw#1 (terreno, decl=0x30016b30, nv=4095):

    M[3] = 0.0423 -2.5371 0.2341 1.0000        <- matriz VALIDA
    v0 obj=(16 114 12) clip=(0.0590 -0.8003 0.1141 1.0000)   <- dentro do NDC
    tex=26                                     <- amostra o rt26

Vertex e matriz estao corretos. O que decide e' o DEPTH:

    padrao (depth attach, SCNDEPTH off)  rt27 = 1 cor      100% preto
    GLRTNODEPTH=1 (sem depth attach)     rt27 = 3.703 cores 88,4% preto  (11,6% tinta)
    SCNDEPTH=1 + GLRTDEPTH=1             rt27 = 1 cor      100% preto

Duas conclusoes:
1. O depth test e' o que rejeita o mundo: sem ele, 11,6% de tinta aparece.
2. O z que emitimos com SCNDEPTH=1 esta' ERRADO (piora para 0%). A conversao
   depth D3D [0,1] -> NDC GL [z=2d-1] em com.c precisa ser revista; hoje ela
   produz valores que falham LESSEQUAL contra o depth limpo em 1.0.

Achado lateral, ainda sem tratamento: decl 0x300029c0 chega com matriz
INTEIRA NaN (`M[0..3] = nan`), e `[camreal]` sai NaN em 55 de 105 amostras.
Hoje isso descarta ~3 dos 42 vertices amostrados; se generalizar, e' um
segundo bloqueio independente.

Proximo passo (nao feito): corrigir a conversao de z em SCNDEPTH e medir de
novo o ink do rt27. Criterio de sucesso: rt27 acima de 30% de tinta com o
depth LIGADO (o numero documentado como bom e' 36,2%).

## Bug real encontrado: glClear respeita mascara, Clear do D3D NAO

`clear_now()` em bfh_gl.c fazia `glClear(m)` direto. Na API do D3D, Clear
IGNORA as write masks; no GL, `glClear` HONRA `glDepthMask`/`glColorMask`.
O passe do mundo deixa `depthmask=0` (medido: `[depth] estado no presente:
depthtest=off func=8 zmask=0`), entao o `Clear(ZBUFFER)` do jogo era no-op e
o depth do target ficava com os zeros do passe anterior. Com `zfunc=4`
(LESSEQUAL) isso rejeita todo fragmento que nao esteja em 0.0.

Corrigido: as mascaras sao lidas, forcadas para TRUE em volta do glClear e
restauradas depois.

### Numeros que sustentam o diagnostico (mesmo present, mesmo processo)

    nd@880  rt27 = 16155 draws / 250544 tris  -> 2857 cores, tinta visivel
    dp@880  rt27 = 103208 draws / 1512324 tris -> 1 cor, 0% de tinta

Seis vezes mais geometria e MENOS pixel: nao e falta de draw, e' rejeicao.
Sem o attachment de depth o mesmo alvo mostra conteudo; com ele, nada passa.

### O que ainda NAO esta provado

- Se o fix do mask resolve: medido so ate' present 760, onde o rt27 tem
  apenas 33 draws (inicio da carga). O ponto de medida util e' ~780.
- `[depth]` readback ainda invalido: com GL_FLOAT todos os 4224 samples saiam
  -1 (valor inicial). Trocado para GL_UNSIGNED_SHORT + glGetError diagnostico;
  build b27 feito, rodada interrompida por lentidao antes de chegar ao dump.
- Runs morrem em ~760-790 por dois caminhos distintos: SIGKILL -9 (externo)
  e `0xc0000409` (stack overrun do guest).

Proximo passo: rodar b27 com RTDUMP=780 e ler o histograma de depth do id27.
Se z=1 dominar, o clear do jogo nao chega no target; se z=0 dominar com
depthmask=0, o fix do mask e' o que faltava.

## RESOLVIDO: o rt27 voltou a desenhar (fix do mask no Clear)

Medido com o b27, depth LIGADO, mesma rodada (F1, present 860 e 900):

    antes do fix   rt27 = 1 cor             0,0% de tinta
    depois do fix  rt27 = 2857 cores       11,6% de tinta   (88196 draws / 1,3M tris)
                   rt27 = 2857 cores       11,6% de tinta   (123956 draws / 1,7M tris)

E a geometria que aparece e' terreno, nao ruido: conteudo em x 0..790, y 18..530,
alargando para baixo (horizonte no topo, chao abrindo embaixo), cor dominante
(18,29,14) = verde escuro de terreno. 26.714 pixels escritos por frame.

O depth confirma o mecanismo: com o clear honrando o mask, o depth do id27 sai
TODO em 1.0 (limpo = longe) e os fragmentos passam. Antes ficava em 0.0 do
passe anterior e o LESSEQUAL rejeitava tudo.

    [depth] rtdump id27: z=1 em 4224/4224 amostras, min=max=1.0000

### O que falta agora (problema seguinte, ja e' outro)

O rt27 desenha, mas o FRAME final nao o mostra: frame_0900 continua sendo o rt26
(cor dominante (78,105,68), a mesma do menu). Ou seja, falta a composicao do
alvo do mundo para a tela. Ate' 30% de tinta o alvo tambem esta' incompleto
(11,6%), provavelmente porque a camera/passe so cobre parte da tela.

Ordem de ataque: primeiro a composicao (o que o usuario ve), depois o ink do alvo.

## Crash das rodadas longas: acesso 1 byte FORA da arena de 4 GB

    [fatal] SIGSEGV addr=0xb1937c00000  g_mem=0xb1837c00000 GSZ=0x100000000

`addr - g_mem = 0x100000000` = exatamente o tamanho da arena. O guest nao esta'
lendo memoria corrompida qualquer: ele escreve/le no primeiro byte DEPOIS do fim
dos 4 GB. Nao ha OOM nem SIGKILL externo nesse caso — e' falha do proprio guest
(ou do nosso `mem_commit`/`mem_is_committed`, que deve recusar endereco >= fim).

Isso explica por que rodadas morrem em presents diferentes (760, 784, 1000):
depende de quanto o guest alocou ate' ali. E' frente separada do render.

## rt27 desenha, mas ninguem o amostra

Com a sonda restrita a `tex==27 && rt!=27`, ZERO draws em toda a rodada ate'
present 760. Ou seja: o alvo do mundo recebe 100k+ draws e nenhum draw posterior
o le para compor na tela. O frame final continua sendo o rt26 (mesmas cores).

Isso muda a pergunta: nao e' "por que o rt27 esta' preto" (ja' nao esta'), e'
"quem deveria compor o rt27 e por que nao acontece". Duas possibilidades ainda
nao distinguidas:
  a) o jogo le o rt27 por outro caminho que nao SetTexture stage 0
     (StretchRect, D3DXLoadSurface, Present com source);
  b) o rt27 e' alvo auxiliar (shadow/nivel) e a metade visivel e' so' o rt26.

## CORRECAO IMPORTANTE: o rt27 NAO alimenta a tela

    [blit27] #2 present=695 origem tex=0 org=1 (1280x720) -> destino tex=27 org=2 (1280x720)

`org=1` e' o back buffer, `org=2` e' superficie de textura. O jogo COPIA o back
buffer PARA o rt27 a cada frame, e nenhum draw amostra o rt27 (0 com tex==27 ao
longo da rodada inteira). Ou seja: o rt27 e' destino de captura, nao alvo visivel.
Todo o diagnostico anterior ("mundo preto no rt27") media um alvo que nao chega
a tela. O ganho de cores no rt27 veio do fix do mask ter destravado a COPIA.

## Onde o mundo realmente aparece: rt26, e so' metade dele

O rt26 recebe 32 draws / 32.768 tris por frame — metade do mapa (#1..#32).
A outra metade (#33..#64) ia para o rt27 e morria ali.

Experimento RTMAP=27:26 (remapeia alvo 27 -> 26), mesmo present (760), A/B:

    SEM remap  rt26 = 98,5% preto,  823 cores
    COM remap  rt26 =  0,0% preto, 5306 cores   (32 -> 65 draws, 32768 -> 66036 tris)

O alvo passa a encher a tela. MAS o conteudo e' um gradiente vertical liso:

    y 0-60    media (113,121,122)   claro
    y 660-720 media ( 60, 77, 97)   escuro
    variacao horizontal ~0 ao longo da linha

Isso e' CEU/FOG cobrindo tudo, nao terreno: o backdrop esta' sendo pintado por
cima do mapa (o mesmo modo de falha ja' documentado no codigo — "the backdrop,
drawn after the terrain, covered the map"). O remap sozinho nao resolve.

## Proximo passo decidido

Remap + depth real juntos (RTMAP=27:26 SCNDEPTH=1 GLRTDEPTH=1): o ceu vai para o
plano distante e o terreno tem que aparecer por cima. Criterio: rt26 com o
gradiente de ceu no topo E conteudo de mapa embaixo, ink acima de 30%.

## SCNDEPTH nao mudou nada (medido)

RTMAP=27:26 + SCNDEPTH=1 + GLRTDEPTH=1 deu resultado IDENTICO ao remap sozinho:
rt26@760 com 5306 cores, mesmas 6 medias por faixa (110,118,120) -> (63,80,97).

Ou seja: a camada que cobre o mapa NAO e' o passe de ceu controlado por SCNDEPTH.
Se fosse, ligar depth real teria mudado a ordem. A conclusao e' que existe outro
desenho full-screen depois do terreno (quad fixo de fundo/fog, ou o backdrop do
nivel) que pinta por cima e nao passa pelo caminho do ceu do passe de cena.

Antes de qualquer novo fix de camera/depth, nomear ESSE draw: e' um draw com
nv pequeno (quad), decl sem normal, provavelmente tex != 0, cobrindo a tela toda.
A sonda [scene] atual filtra por alvo/textura — precisa de um filtro por
"draw que cobre >80% da tela" para nomea-lo.
