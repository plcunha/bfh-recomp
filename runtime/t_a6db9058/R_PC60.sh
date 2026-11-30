#!/bin/bash
# card t_a6db9058 — PC60: MEDIDA antes/depois do hook com a MESMA camera.
# Objetivo: saber se os 32 draws do terreno (16 VBs x 2 passes) DESAPARECEM do
# submit do guest quando a view do jogo fica valida (culling) ou se o guest
# troca de caminho de render.  Logs: lista completa de draws em present 740
# (66 draws, antes do hook), 780 e 900 (8 draws, depois); pilha do guest nos
# primeiros draws; e a MATRIZ que o site do passe do mundo (0x472ddc) entrega
# a Matrix4::fromTransform (CPSRC).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC60
export BIN=${BIN:-/tmp/bfh-pc50}
export MATCH=/tmp/matchPC60
export CLIT=${CLIT:-520}
export GLDUMP=740,780,820,860,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=${SPDUMPAT:-900} PLMTX=${PLMTX:-0} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 COMPDBG=1 CAMDUMP=740,780,900 RTDUMP=860,900 RTIMG=900 RTSUM=1 CW=1 CW_CAP=8 CW_EVERY=0 GATE=900 TRIDBG=900 DRAWLOG=740,780,900 GUESTBT=740 CPSRC=1"
exec nice -n 19 ./R_LR.sh
