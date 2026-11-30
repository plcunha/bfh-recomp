#!/bin/bash
# card t_c987ca72 — PC49: SPHOOK=1 reaplica TODO frame o estado da camera (o
# nivel recria a camera na carga; o ajuste one-shot se perdia).  A view continua
# sendo composta pelo JOGO: 0x7515a0 (modo 1) -> 0x92b8d3 -> 0x8500ca.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC49
export BIN=${BIN:-/tmp/bfh-pc49}
export MATCH=/tmp/matchPC49
export CLIT=${CLIT:-520}
export GLDUMP=402,760,800,840,880,920
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=${SPCAM:-7} SPCAMONLY=${SPCAMONLY:-1} SPDBG=0 SPHOOK=1 SPDUMPAT=${SPDUMPAT:-880} LRMODE2=1 PLMTX=${PLMTX:-0} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=840,880 RTDUMP=840,880 RTIMG=840,880 CW=1 CW_CAP=8 CW_EVERY=0 GATE=880 TRIDBG=880 DRAWLOG=840,880"
exec nice -n 19 ./R_LR.sh
