#!/bin/bash
# card t_8837ef94 — G2/FR: view FINITA + o SEGUNDO portao de sub_70195238
# (AABB x plano, traco in situ no shard_0006 PATCHED copy) + FR (onde o frustum
# e' montado e qual objeto carrega fov/zn/zf no setup de frame).
#   PLMTX=20 CAMREAL=1 CAMRV=0x105ad690  = a view finita do card anterior
#   G2=1 G2_CAP=60   -> trace do portao 2 (sem VPV_FORCE: culling NATURAL)
#   FR=1 FR_FROM=750 FR_CAP=6 -> setup de frame (sub_70120a39)
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G2
export BIN=${BIN:-/tmp/bfh-g2}
export MATCH=/tmp/matchG2
export CLIT=${CLIT:-560}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 TK=1 TKAT=760,800,900 TK_CAP=4 TKN=2 G2=1 G2_CAP=${G2_CAP:-60} FR=1 FR_FROM=${FR_FROM:-750} FR_CAP=${FR_CAP:-6}"
exec nice -n 19 ./R_LR.sh
