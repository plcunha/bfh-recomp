#!/bin/bash
cd /root/bfh-work/bfh-recomp/runtime/t_08703d44 || exit 1
export TAG=PC11
export BIN=/tmp/bfh-pc11
export CLIT=540
export GLDUMP=402,690,700,720,760
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLTRY=1 PLMTX=8 PLEYE=14000,-12000,14000 PLAT=256,-160,256"
exec nice -n 19 ./R_LR.sh
