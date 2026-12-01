#!/bin/bash
# card t_6044a132 — A2: os streams da declaracao multi-stream 0x300143e0
# (POSITION0 SHORT2 s0 / TEXCOORD0 FLOAT2 s0 / POSITION1 FLOAT1 s1 /
#  POSITION2 FLOAT4 s2 / NORMAL0 FLOAT3 s3).  STRMLOG=* imprime, por draw
#  do decl, cada stream: VB valido, tamanho, dados, offset, stride e os 3
#  primeiros vertices.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-A2}
export BIN=${BIN:-/tmp/bfh-e10probe}
export MATCH=/tmp/match${TAG}
export CLIT=${CLIT:-700}
export GLDUMP=${GLDUMP:-850}
mkdir -p "$MATCH"
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CAMSHADE=2 CHUNKOFF=1 CENSUS=1 RTSUM=1 FOVFIX=1 FOVFIX_CAP=20 RTLOG=${RTLOG:-850} RTDUMP=${RTDUMP:-850} RTIMG=${RTIMG:-850} DRAWLOG=${DRAWLOG:-850} TRIDBG=${TRIDBG:-850} DECLRAW=${DECLRAW:-*} STRMLOG=${STRMLOG:-*} COMPDBG=1"
export LOGDIR=/root/bfh-work/bfh-runtime/runtime/t_6044a132/logs
mkdir -p "$LOGDIR"
export GLDUMPDIR="$MATCH"
exec nice -n 19 ./R_LR.sh
