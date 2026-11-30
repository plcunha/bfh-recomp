#!/bin/bash
# card t_a6db9058 — PC66: a view do jogo (layout 20, convencao medida) E os
# campos de PROJECAO do RenderView do passe saneados por frame (CAMSETF=1:
# fov=CAMFOV em rad, zn=CAMZN, zf=CAMZFAR, aspecto, marcas de sujeira).
# Medido em PC60/61/62/63/64: com a view finita (em qualquer das duas
# convencoes) o culling descarta o terreno; o RV do passe fica com fov=0 e
# zf=18 mesmo assim (o passe do mundo escreve a view, nao a projecao).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC66
export BIN=${BIN:-/tmp/bfh-pc66}
export MATCH=/tmp/matchPC66
export CLIT=${CLIT:-520}
export GLDUMP=780,820,860,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=${SPDUMPAT:-900} PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMZN=${CAMZN:-0.25} CAMSETF=${CAMSETF:-1} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTDUMP=860,900 RTIMG=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1"
exec nice -n 19 ./R_LR.sh
