#!/bin/bash
# card t_7caafd16 — PC24: PLACE + PLMTX=12 (66 draws) + LRAT=780 (reaplica o
# setMode(6) DEPOIS do setMode(1) que o jogo faz em 736) + CAMREAL=1 (o passe
# inerte usa o produto view*proj do RenderView do JOGO; nada injetado).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC24
export BIN=/tmp/bfh-pc18
export MATCH=/tmp/matchPC24
export CLIT=${CLIT:-520}
export GLDUMP=402,690,780,900,1200
export CAMEXTRA="LR=1 LRAT=${LRAT:-780} LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=700,-600,700 PLAT=256,-160,256 CHUNKOFF=1 CAMREAL=1 CAMDUMP=780,900 CAMQV2=0 CENSUS=1 CW=1 CW_CAP=4 CW_EVERY=0"
exec nice -n 19 ./R_LR.sh
