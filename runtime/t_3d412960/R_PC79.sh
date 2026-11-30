#!/bin/bash
# card t_3d412960 — PC79: QUEM submete os 64 draws do terreno.  Com a view NaN
# (PLMTX=99) os draws existem; o DBT (com.c) imprime a cadeia de retorno
# VALIDADA (so' aceita candidato cujos bytes anteriores sao um `call`) da
# primeira draw de stride=24 (os heightfields).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC79
export BIN=${BIN:-/tmp/bfh-pc79}
export MATCH=/tmp/matchPC79
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 PLMTX=${PLMTX:-99} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 DRAWLOG=900 DBT=720,740,760,780,900 DBT_N=2 DBT_STRIDE=${DBT_STRIDE:-24}"
exec nice -n 19 ./R_LR.sh
