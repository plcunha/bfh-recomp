#!/bin/bash
# card t_c987ca72 — PC44: liga o PCO colocado como CONTROL OBJECT do jogador
# (player->vt[0x54] = 0x6b5da0 le o handle em player+0xa4) e deixa o 0x7501fe
# compor a view do passe.  O handle e' o que o PROPRIO jogo cria no setMode(6)
# (cam+0x198, via vt[0x18] do alvo).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC44
export BIN=${BIN:-/tmp/bfh-pc44}
export MATCH=/tmp/matchPC44
export CLIT=${CLIT:-520}
export GLDUMP=402,690,740,760,780,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=${SPCAM:-4} SPCAMONLY=1 SPDBG=1 SPHANDLER=${SPHANDLER:-0} PLMTX=${PLMTX:-0} PLEYE=${PLEYE:-0,420,0} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=740,760 RTDUMP=740,760 RTIMG=740,760 CW=1 CW_CAP=6 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
