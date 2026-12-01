# Reavaliacao da abordagem (2026-12-01)

## Diagnostico
`ninstr=0` em 100% dos draws => nenhum material/textura amostrada.
Prova no frame: decl 0x30037490 (99 draws) stride=28 t_off=16 t_type=1 (TEXCOORD presente),
ninstr=0, 96 texturas carregadas. O que aparece e o fallback de CPU (rampa), por isso
terreno sim, predios/soldados/HUD nao.

## Shaders recuperados (FXDUMP=1)
21 arquivos em /tmp/fxsrc/*.fx. O disco (222 .fx) esta CIFRADO; memoria e a fonte.
Dialeto: **Cg** (scalar/vec2/mat + sampler_state + technique), perfis vs_1_1/ps_1_1/ps_1_4.
309 entry points nos 21.

## Toolchain provado
wine64 + gcc-mingw-w64 + d3dcompiler_43.dll:
  wine hlslc.exe in.hlsl main vs_1_1 out.bin  ->  116 B, token 0xFFFE0101
Exatamente o formato que vsemu.c (vs_compile) parseia.

## O que nao funciona
- vkd3d 1.2 (Ubuntu 24.04): so DXBC->SPIR-V, sem HLSL.
- d3dx9_36 do Wine: D3DXCreateEffectCompiler OK, CompileEffect = E_NOTIMPL.
- d3dcompiler_43 do Wine: E5017 uniform initializer nao implementado (remover `= literal`).

## Pre-processador
0/56 -> 4/56 entradas compilando. Falta: anotacoes FX `<...>`, e casos E5000.
