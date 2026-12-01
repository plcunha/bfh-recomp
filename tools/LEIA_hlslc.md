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
