#!/bin/bash
# card t_c722120a — GATE do default FAULTBATCH.  Mesma config do A1/E10
# (CAMSHADE=2, LR, presents>900, frame_0850 md5 71da44385f), BIN limpo.
# NAO exporta FAULTBATCH: prova o default compilado em main.c.
# Uso: TAG=CL2 FAULTBATCH=0 ./R_CL_t_c722120a.sh  (para o contraste)
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-CL1}
export BIN=${BIN:-/tmp/bfh-clean}
export MATCH=/tmp/match${TAG}
export CLIT=${CLIT:-920}
export GLDUMP=${GLDUMP:-850}
mkdir -p "$MATCH"
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 RTSUM=1 FOVFIX=1 FOVFIX_CAP=20 RTLOG=${RTLOG:-850} RTDUMP=${RTDUMP:-850} RTIMG=${RTIMG:-850} DRAWLOG=${DRAWLOG:-850} TRIDBG=${TRIDBG:-850} DECLRAW=${DECLRAW:-*} COMPDBG=1"
export LOGDIR=/root/bfh-work/bfh-runtime/runtime/t_c722120a/logs
mkdir -p "$LOGDIR"
export GLDUMPDIR="$MATCH"
exec nice -n 19 ./R_LR.sh
