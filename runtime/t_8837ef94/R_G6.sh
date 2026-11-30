#!/bin/bash
# card t_8837ef94 — G6: FOVFIX com mais tempo de relogio para capturar o frame
# do nivel JA' renderizado (o G5 morreu em ~present 820; o primeiro draw decl de
# terreno aparece em 828) e o censo no mesmo present.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G6B
export BIN=${BIN:-/tmp/bfh-g2}
export MATCH=/tmp/matchG6b
export CLIT=${CLIT:-760}
export GLDUMP=${GLDUMP:-850,1000,1200}
export CAMEXTRA="LR=1 LRAT=760 LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=700,500,700 PLAT=256,165,256 PLUP=0,1,0 CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-60} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=850,1000 CPSRC=1 FOVFIX=1 FOVFIX_CAP=20 FR=1 FR_FROM=860 FR_CAP=1"
exec nice -n 19 ./R_LR.sh
