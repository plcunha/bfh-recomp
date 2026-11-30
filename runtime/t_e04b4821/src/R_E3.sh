#!/bin/bash
# card t_e04b4821 — E3: o FIX do com.c (rampa de elevacao como default do
# passe sem material) SEM passar CAMSHADE=<n> — prova o default, nao o knob.
# Varre presents 760..880 para achar onde o terreno esta na frente da camera
# e o composite amostra o target que tem o mundo.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=E3
export BIN=${BIN:-/tmp/bfh-e3}
export MATCH=/tmp/matchE3
export CLIT=${CLIT:-920}
export GLDUMP=${GLDUMP:-760,780,800,820,840,860,880}
mkdir -p "$MATCH"
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CHUNKOFF=1 CENSUS=1 RTSUM=1 FOVFIX=1 FOVFIX_CAP=20 RTLOG=${RTLOG:-760,820,860} RTDUMP=${RTDUMP:-820,860} RTIMG=${RTIMG:-820,860} DRAWLOG=${DRAWLOG:-760,820} TRIDBG=${TRIDBG:-820} COMPDBG=1"
export LOGDIR=/root/bfh-work/bfh-runtime/runtime/t_e04b4821/logs
mkdir -p "$LOGDIR"
export GLDUMPDIR="$MATCH"
exec nice -n 19 ./R_LR.sh
