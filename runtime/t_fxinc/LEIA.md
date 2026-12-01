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

## CAUSA RAIZ do mundo sem textura (medida, corrigida)
`fx_record_texture` guardava (efeito,parametro) num array FIXO de 32 slots
(`FX_TEX_SLOTS`) que **nunca despejava**: ao encher, `return` silencioso e toda
textura seguinte era descartada. O parametro do material do mundo — `TexMap`,
3325 binds nao-zero no mesmo processo — caia justamente depois do teto.

Medicao que isola o defeito (contador `texd` no censo, draws com textura ligada
no instante do draw):

  antes:  texd=0/12   (0 de 12 draws com textura, apesar de 3227 binds nao-zero)
  depois: texd=7/12   (slots 32 -> 256 + ring de despejo)

Frame no present 300: md5 f3a177d8cd, **97.764 cores** (o frame de referencia
sem textura tinha 18.398), horizonte nitido a 66% da altura, terreno vegetal
(R~135 G~161) acima e plano claro (212,203,181) abaixo. 8 host faults, sem crash.

## Pendencias
- 5 dos 12 draws ainda sem textura (provavelmente estagios != 0 / passes de UI).
- O gate antigo (md5 71da44385f) fica invalido: a imagem muda de proposito.

## O segundo defeito: D3DXCreateTexture sem back end
`com_d3dxtex_from_mem` criava a textura no GL so' quando `iff==4||2` (DDS).  Esse
guard existia para decidir se havia PIXELS a subir, mas barrava tambem a
CRIACAO.  Resultado: toda textura de `D3DXCreateTexture` (bitmaps do SwiffPlayer)
nascia com `+28==0` — objeto valido, `SetTexture` chegava, draw sem textura.
Agora cria sempre; o upload dos pixels continua condicionado ao blob DDS.

Contador `texd` (draws com textura ligada no instante do draw), por etapa:

  32 slots, sem ring, +28 nunca criado   texd=0/12
  slots 256 + ring                       texd=7/12
  + D3DXCreateTexture cria no back end   texd=11/12
  frame do mundo (present 440)           texd=47/48

Frame do mundo: md5 08a5ea979d, 31.931 cores.  Os 1-2 draws restantes sem
textura tem `raw0=0` (draws solidos por desenho, nao por falta de material).

## Terceiro achado: o material do MUNDO esta no ESTAGIO 1
O contador `texd` no frame do mundo (66 draws / 66.037 tris / ui=0) marcava
1..2 de 66. O log dirigido (`NOTEXLOG`, filtrado por `g_cur_rt` e NAO por
presente — a fase do mundo varia de rodada para rodada) mostrou o estado real
em todos os 66:

  st=0,26,0,0  raw=0x00000000,0x30006200,0x00000000,0x00000000

Ou seja: **estagio 0 vazio, estagio 1 com textura**. O renderer lia so' o
estagio 0 (`g_cur_tex`), entao o terreno desenhava sem material mesmo com a
textura ligada no device. Correcao: no instante do draw, o efetivo e' o
estagio 0 se existir; senao o primeiro estagio (1..3) que tiver textura.

Tambem: `fx_apply_textures` reaplicava o valor guardado de CADA parametro a cada
`SetTexture`, inclusive os NULL antigos — desfazia um bind bom. Agora o NULL nao
reaplica (quem desliga textura e' o SetTexture do device).

Progressao final do contador:

  frame de UI     82/82      (100%)
  frame do mundo  66/66      (present 740 e 760)
  carga completa 70350/70350 (present 840)

Zero linhas `[notex]` com `rt!=0` depois da correcao.

## Quarta correção: nao amostrar o proprio render target
O fallback de estagio (material do mundo no estagio 1) ligou o id 26 — que e' o
PROPRIO rt26 sendo desenhado. Amostrar o alvo enquanto escreve nele e' feedback:
o GL devolve preto. Medido na regressao contra o build anterior:
  rt26 antigo ec4b21be (1117 cores) / com o bug 14b1f2c7 (1 cor)
Corrigido com guarda `mm == g_cur_rt -> descarta`; depois disso rt26 voltou a
ec4b21be, **identico** ao antigo.

## METODO: numero de presente NAO e' referencia de tempo
Comparar dois builds "no present 760" e' invalido. Prova, do proprio censo:
  OLD  760: scene=1960/5762064 comp=28
  FIX  760: scene=465/1205580  comp=5
Mesmo numero de presente, estados de carga diferentes. Regressao tem que ser
comparada por CONTADOR DE CENA (scene/tris) ou pelo mesmo artefato pos-carga,
nunca por numero de frame.

## Por que o mundo continua preto: nao ha matriz 3D para usar

Medido com FXMATALL nos presentes 760/780/800 (frame do mundo), as UNICAS
matrizes que o jogo envia ao efeito sao:

    mWorld = [1 0 0 0 | 0 -1 -8.7e-08 0 | 0 8.7e-08 -1 0 | 0 0.02 1]   (flip Y, z=0.02)
    mView  = IDENTIDADE
    mProj  = [0.0025 0 0 0 | 0 0.0033333 0 0 | 0 0 0.005 0 | 0 0 -5e-05 1]

mProj e' 1/400 x 1/300 -- ortografica de TELA.  Nao existe camera 3D ali:
esse efeito e' o plano de fundo em espaco de tela, nao o terreno.

A matriz do terreno nao passa por SetMatrix: ela vive na TABELA DE CONSTANTES
do shader compilado.  Como `D3DXCompileShader` neste runtime devolve um stub
vazio (vs_3_0 + END, sem nenhum registrador), o SetMatrix do efeito nao tem
destino — nao existe mapeamento nome->registrador.  Logo, nenhuma matriz
chega ao desenho, e o mundo sai preto mesmo com textura 100% correta.

`xform V=0 P=0 W=0` no censo NAO significa "sem matriz": esse contador mede
`SetTransform` do DEVICE, que o mundo nunca chama.  As matrizes do efeito sao
capturadas em g_fx_w/g_fx_v/g_fx_p.  Sao coisas diferentes, e confundi-las
custou varias rodadas.

Conclusao: o bloqueio do mundo e' o compilador Cg->SM1, e isso agora esta
provado por medicao, nao por suposicao.

## Nomes de parametro: o menu usa WorldView, o mundo nao
O menu (SwiffMenu.fx) chama SetMatrix com pname="WorldView" (medido em FXSITE,
present 170-190, 42x por frame) e TexGenS/TexGenT.  O efeito do terreno NAO usa
esse nome.  Captura-lo e' correto, mas nao resolve o mundo.
