#!/bin/bash
# card t_c987ca72 — PC48: igual ao PC47 mas com o gatilho DEPOIS da carga do
# nivel (LRAT=760): em PC47 o LRAT=690 caiu numa topologia ainda sem o nivel
# (PCO scan=6 em vez de 40) e a camera foi recriada na carga -> ajuste perdido.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC48
export BIN=${BIN:-/tmp/bfh-pc48}
export MATCH=/tmp/matchPC48
export CLIT=${CLIT:-520}
export GLDUMP=402,760,780,800,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=${SPCAM:-7} SPCAMONLY=1 SPDBG=1 LRMODE2=${LRMODE2:-1} PLMTX=${PLMTX:-0} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=780,800 RTDUMP=780,800 RTIMG=780,800 CW=1 CW_CAP=8 CW_EVERY=0 GATE=800 TRIDBG=800 DRAWLOG=780,800"
exec nice -n 19 ./R_LR.sh
