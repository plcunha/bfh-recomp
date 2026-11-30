#!/bin/bash
cd /root/bfh-work/bfh-recomp/runtime/t_08703d44 || exit 1
export TAG=PC4
export BIN=/tmp/bfh-pc4
export CLIT=540
export GLDUMP=402,690,700,720,760
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPREG=1 SPCID=1 CAMPATH1FE=1 PLACE=1 PLMTX=0"
exec nice -n 19 ./R_LR.sh
