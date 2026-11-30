#!/bin/bash
cd /root/bfh-work/bfh-recomp/runtime/t_08703d44 || exit 1
export TAG=PC12
export BIN=/tmp/bfh-pc11
export CLIT=480
export GLDUMP=402,690,700,720,760
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLMTX=4 PLEYE=-4556,5092,-4556 PLAT=256,-160,256"
exec nice -n 19 ./R_LR.sh
