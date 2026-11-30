#!/bin/bash
# card t_7caafd16 — PC21: diagnostico do passe do terreno no frame 760.
# Mesma config de PC19 (66 draws).  DRAWLOG/TRIDBG/GATE/SCENELOG no present 760
# para nomear, draw a draw, por que o heightfield nao aparece no composite.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC21
export BIN=/tmp/bfh-pc18
export MATCH=/tmp/matchPC21
export CLIT=${CLIT:-520}
export GLDUMP=402,690,700,720,760
export DRAWLOG_EXTRA="760,761,762"
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=700,-600,700 PLAT=256,-160,256 CHUNKOFF=1 DRAWLOG=${DRAWLOG_EXTRA} SCENELOG=1 TRIDBG=760,761 GATE=760 CENSUS=1 CW=1 CW_CAP=2 CW_EVERY=0"
exec nice -n 19 ./R_LR.sh
