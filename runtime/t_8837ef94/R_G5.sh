#!/bin/bash
# card t_8837ef94 — G5/FOVFIX: a PROVA causal do frustum.
# No ponto em que o culling busca o frustum (vt+0x74 = sub_700c126f, wrapper),
# se o fov do RenderView do passe e' degenerado (bit-pattern 1 = 1.4e-45, escrito
# pelo cenario do exe em 0x472dff todo frame), escreve fov/zn/zf plausiveis e
# marca +0x429=1 -> o construtor do PROPRIO jogo (sub_7020ff2d) refaz os 6 planos.
# Nada de view sintetica: a view continua a do jogo (CAMREAL/PLMTX=20 iguais).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G5
export BIN=${BIN:-/tmp/bfh-g2}
export MATCH=/tmp/matchG5
export CLIT=${CLIT:-560}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 TK=1 TKAT=800,900 TK_CAP=2 TKN=2 FOVFIX=1 FOVFIX_CAP=6 FR=1 FR_FROM=900 FR_CAP=1"
exec nice -n 19 ./R_LR.sh
