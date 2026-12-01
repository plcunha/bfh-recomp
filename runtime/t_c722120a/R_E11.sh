#!/bin/bash
# card t_e11c — E3: o FIX do com.c (rampa de elevacao como default do
# passe sem material) SEM passar CAMSHADE=<n> — prova o default, nao o knob.
# Varre presents 760..880 para achar onde o terreno esta na frente da camera
# e o composite amostra o target que tem o mundo.
cd /root/bfh-work/bfh-runtime || exit 1
export FAULTBATCH=262144
export TAG=E11C
export BIN=${BIN:-/tmp/bfh-e9}
export MATCH=/tmp/matchE11C
export CLIT=${CLIT:-920}
export GLDUMP=${GLDUMP:-800,850,880}
mkdir -p "$MATCH"
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 RTSUM=1 FOVFIX=1 FOVFIX_CAP=20 RTLOG=${RTLOG:-840} RTDUMP=${RTDUMP:-840} RTIMG=${RTIMG:-840} DRAWLOG=${DRAWLOG:-840} TRIDBG=${TRIDBG:-840} COMPDBG=1"
export LOGDIR=/root/bfh-work/bfh-runtime/runtime/t_e11c/logs
mkdir -p "$LOGDIR"
export GLDUMPDIR="$MATCH"
exec nice -n 19 ./R_LR.sh
