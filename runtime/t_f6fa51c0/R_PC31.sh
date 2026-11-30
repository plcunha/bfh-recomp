#!/bin/bash
# card t_f6fa51c0 — PC29: GATE com os DOIS fixes no DEFAULT (sem knob nenhum):
#   (1) composite escolhe o alvo do nivel (COMPBG em com.c);
#   (2) passe de cena com profundidade real + far clear por (present,target)
#       (SCNDEPTH default ON) -- sem isso o heightfield nao escreve pixel.
# Config identica a PC28 (66 draws / 66037 tris, nenhuma matriz de camera
# injetada: CAMCOPY/CAMLOOK/CAMV2 OFF).  RTDUMP/RTIMG dumpam rt26/rt27.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC31
export BIN=${BIN:-/tmp/bfh-pc31}
export MATCH=/tmp/matchPC31
export CLIT=${CLIT:-520}
export GLDUMP=402,690,740,760,780,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CENSUS=1 COMPDBG=1 SCNLOGL=760,780 RTDUMP=740,760 RTIMG=740,760 CW=1 CW_CAP=4 CW_EVERY=0 GATE=760 TRIDBG=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
