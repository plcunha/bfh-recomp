#!/bin/bash
cd /root/bfh-work/bfh-recomp/runtime/t_08703d44 || exit 1
export TAG=PC14
export BIN=/tmp/bfh-pc11
export CLIT=520
export GLDUMP=402,690,700,720,760
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLMTX=4 PLEYE=-10240,6400,-10240 PLAT=0,0,0"
exec nice -n 19 ./R_LR.sh
