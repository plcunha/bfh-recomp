#!/bin/bash
# card t_533e3a12 — TK3: QUEM empurra as draw entries.  View NaN (contem 256
# entradas no tick) + VP=1 (hook do ctor do viewport) + MPROT_HARD=1: cada
# escrita no campo `last` do vetor (obj+0x40) imprime "guest function=sub_XXXX".
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TK3
export BIN=${BIN:-/tmp/bfh-vp1}
export MATCH=/tmp/matchTK3
export CLIT=${CLIT:-420}
export GLDUMP=780
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-99} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 DRAWLOG=900 CPSRC=1 TK=1 TKAT=${TKAT:-780,900} TK_CAP=4 TKN=${TKN:-4} VP=1 VP_CAP=${VP_CAP:-2}"
export EXTRAK_EXTRA="${EXTRAK_EXTRA:-MPROT_HARD=1}"
exec nice -n 19 ./R_LR.sh
