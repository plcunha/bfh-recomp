#!/bin/bash
# card t_e04b4821 — E2: o MESMO present do E1 (750, antes da tempestade de
# draws de area zero) mas com o passe de cor do fallback ligado (CAMSHADE=1:
# rampa de elevacao sobre a altura do proprio mapa).  Objetivo: provar que os
# 66 draws chegam ao backbuffer (RTDUMP) e que a cor unica do E1
# (73,77,85 = sh constante com zc=1.0 em zf=4000) deixa de ser o teto.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=E2
export BIN=${BIN:-/tmp/bfh-g2}
export MATCH=/tmp/matchE2
export CLIT=${CLIT:-790}
export GLDUMP=${GLDUMP:-740,750,760}
mkdir -p "$MATCH"
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CAMSHADE=${CAMSHADE:-1} CAMBBR=1000 CHUNKOFF=1 CENSUS=1 RTSUM=1 FOVFIX=1 FOVFIX_CAP=20 RTLOG=${RTLOG:-750} RTDUMP=${RTDUMP:-750} RTIMG=${RTIMG:-750} DRAWLOG=${DRAWLOG:-750} TRIDBG=${TRIDBG:-750} BLITDBG=${BLITDBG:-750,750,40} COMPDBG=1 MATLOG=1"
export LOGDIR=/root/bfh-work/bfh-runtime/runtime/t_e04b4821/logs
mkdir -p "$LOGDIR"
export GLDUMPDIR="$MATCH"
exec nice -n 19 ./R_LR.sh
