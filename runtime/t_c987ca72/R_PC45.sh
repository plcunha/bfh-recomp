#!/bin/bash
# card t_c987ca72 — PC46: PCO como CONTROL OBJECT do jogador (handle player+0xa4)
# + parent da camera, sem setMode.  A view do passe vem do 0x7501fe.
# CAMRV=0x105ad690: o RenderView do PASSE DO MUNDO (o scan do com.c escolhia
# outro objeto com vt 0x1035c304 por escore - logado em PC43).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC46
export BIN=${BIN:-/tmp/bfh-pc46}
export MATCH=/tmp/matchPC46
export CLIT=${CLIT:-520}
export GLDUMP=402,690,740,760,780,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=${SPCAM:-5} SPCAMONLY=1 SPDBG=1 SPHANDLER=${SPHANDLER:-0} PLMTX=${PLMTX:-0} PLEYE=${PLEYE:-0,420,0} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=740,760 RTDUMP=740,760 RTIMG=740,760 CW=1 CW_CAP=8 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
