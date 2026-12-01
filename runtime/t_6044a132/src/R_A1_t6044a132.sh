#!/bin/bash
# card t_6044a132 — A1: quem e' o objeto da declaracao 0x300169d0?
# Dumpa (DECLRAW=*) o cabecalho COM (iface/ref/size), os 8 bytes de cada
# elemento em MR32(d+4) e os 4 primeiros vertices do stream, no present 850,
# com a MESMA configuracao do E10 (CAMSHADE=2 = normal do stream).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-A1}
export BIN=${BIN:-/tmp/bfh-e10probe}
export MATCH=/tmp/match${TAG}
export CLIT=${CLIT:-920}
export GLDUMP=${GLDUMP:-850}
mkdir -p "$MATCH"
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 RTSUM=1 FOVFIX=1 FOVFIX_CAP=20 RTLOG=${RTLOG:-850} RTDUMP=${RTDUMP:-850} RTIMG=${RTIMG:-850} DRAWLOG=${DRAWLOG:-850} TRIDBG=${TRIDBG:-850} DECLRAW=${DECLRAW:-*} COMPDBG=1"
export LOGDIR=/root/bfh-work/bfh-runtime/runtime/t_6044a132/logs
mkdir -p "$LOGDIR"
export GLDUMPDIR="$MATCH"
exec nice -n 19 ./R_LR.sh
