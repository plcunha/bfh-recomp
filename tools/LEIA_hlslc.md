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
