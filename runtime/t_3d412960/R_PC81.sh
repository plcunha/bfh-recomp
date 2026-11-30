#!/bin/bash
# card t_3d412960 — PC81: lista de RENDERAVEIS que o walker do RendDX9 percorre
# (RDXAT): n = numero de draw entries por renderable, present 780/900.
# PLMTX=20 (view finita (8 draws)).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC81
export BIN=${BIN:-/tmp/bfh-pc81}
export MATCH=/tmp/matchPC81
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 NILFIX=1 RDXFIXREG=1 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 DRAWLOG=900 RDXAT=${RDXAT:-740,760,780,900} RDXAT_N=${RDXAT_N:-200}"
exec nice -n 19 ./R_LR.sh
