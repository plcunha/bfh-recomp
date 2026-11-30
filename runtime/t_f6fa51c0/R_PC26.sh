#!/bin/bash
# card t_f6fa51c0 — PC26: o MESMO PC25 (PCOWORLD + PLPMODE=0, 66 draws) com
# CAMREAL=1: o passe inerte do terreno usa view*proj do RenderView do JOGO
# (nada injetado; CAMCOPY/CAMLOOK/CAMV2 OFF).  E' o "DEPOIS" do A/B.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC26
export BIN=${BIN:-/tmp/bfh-pc25}
export MATCH=/tmp/matchPC26
export CLIT=${CLIT:-520}
export GLDUMP=690,740,760,780
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLPMODE=0 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CAMREAL=1 CAMDUMP=740,760 CAMREAL_CAP=2 CENSUS=1 CW=1 CW_CAP=4 CW_EVERY=0 GATE=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
