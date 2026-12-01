# Shaders: includes decifrados + toolchain (2026-12-01)

## FXINC (instrumentacao em win32.c)
O objeto que o renderer passa em `pInclude` ao D3DXCreateEffect decifra os .fx do pack.
Descoberta medida: **a vtable NAO segue a ordem COM**. Open = slot 0 (0x70004c32),
Close = slot 1 (0x70004c4b). O slot 3 aponta para DADOS: o despachante acusa
`[UNRESOLVED INDIRECT CALL] target=0x703c933c`. A ordem COM ingenua (3/4) falhava
em silencio (hr=0x105ac5a0, len=0).

Sonda FXINC=2 varre os slots e reporta; a versao final usa slot 0/1.

## 12 includes decifrados (a fonte que faltava)
datatypes.fx 615B · commonVertexLight.fx 1229B · FXCommon.fx 1203B · RaCommon.fx 6384B
StaticMesh_nv3x.fx 16531B · StaticMesh_nv3xpp.fx 29330B · StaticMesh_r3x0.fx 48908B
StaticMesh_editor.fx 11B · StaticMesh_debug.fx 627B · StaticMesh_lightmapgen.fx 1616B
BundledMesh_lightmapgen.fx 435B · raCommon.fx 6384B

datatypes.fx confirma Cg: `typedef half scalar; typedef vector<half,3> vec3;`

## Toolchain (provado)
wine64 + mingw + d3dcompiler_43: `wine hlslc.exe in.hlsl main vs_1_1 out.bin`
-> 116 B, token 0xFFFE0101. Exatamente o formato do vsemu.

## Pre-processador Cg/FX -> HLSL: onde esta'
medido 3/56 entradas compilando (v7). Falta traducao real de Cg, nao regex:
`texCUBE`/`tex1D` com tipos Cg, `D3DCOLORtoUbyte4`, `uniform`/anotacoes.
Ordem que funciona: resolver #include -> tirar technique{} -> tirar string/annotations
-> sampler_state->sampler2D -> limpar nivel 0 (semantica/inicializador) -> remap
matrix<>/vector<>/matNxM/vecN -> remover typedef redundante.

## CAMINHO MAIS BARATO (recomendado)
O censo diz `shader=0 ff=12`: todos os draws ja sao FIXED-FUNCTION. 96 texturas
carregadas, 13 SetTexture, TEXCOORD presente (decl 0x30037490 t_off=16).
Ou seja: da' para texturizar o mundo inteiro SEM compilar um unico shader -
basta ligar a textura certa por draw no caminho fixo.
