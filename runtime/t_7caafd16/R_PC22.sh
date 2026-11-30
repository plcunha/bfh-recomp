#!/bin/bash
# card t_7caafd16 — PC22: PC19 (66 draws) + SCNDEPTH=1: limpa o depth (far) por
# (present, target) e emite profundidade real por vertice.  Hipotese medida no
# codigo: sem SCNDEPTH o passe do terreno herda o depth do que veio antes
# (o ceu/backdrop), e o heightfield e' rejeitado no zfunc=4.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC22
export BIN=/tmp/bfh-pc18
export MATCH=/tmp/matchPC22
export CLIT=${CLIT:-520}
export GLDUMP=402,690,700,720,760,900,1200
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PLACE=1 PCOBASE=1 PLMTX=12 PLEYE=700,-600,700 PLAT=256,-160,256 CHUNKOFF=1 SCNDEPTH=${SCNDEPTH:-1} CENSUS=1 CW=1 CW_CAP=2 CW_EVERY=0"
exec nice -n 19 ./R_LR.sh
