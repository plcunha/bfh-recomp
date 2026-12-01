#!/bin/bash
# card t_7caafd16 — PC23: controle do PIPELINE (nao e' o gate: injeta camera).
# PC19 (PLACE + PLMTX=12, 66 draws) + CAMLOOK/CAMEYE/CAMAT/CAMUP, exatamente os
# knobs com que t_7aeefe83 mediu terreno visivel (6.001 cores, bbox 0..512).
# Se aqui aparece terreno e sem CAMLOOK nao, o defeito esta' no fit (scn_matrix),
# nao no composite nem na camera do jogo.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC23
export BIN=/tmp/bfh-pc18
export MATCH=/tmp/matchPC23
export CLIT=${CLIT:-500}
export GLDUMP=402,690,700,720,760,900
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=700,-600,700 PLAT=256,-160,256 CHUNKOFF=1 CAMLOOK=1 CAMSHADE=2 CAMEYE=${CAMEYE:-700,-600,700} CAMAT=${CAMAT:-256,-160,256} CAMUP=${CAMUP:-0,1,0} CENSUS=1 CW=1 CW_CAP=2 CW_EVERY=0"
exec nice -n 19 ./R_LR.sh
