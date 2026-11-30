#!/bin/bash
# card t_486d1f26 — G4: view FINITA + VPV=1 (operandos do teste de frustum (PLMTX=20, CAMREAL=1 CAMRV=0x105ad690).
# VPL=1 (timeline da lista cont=[[scene+0x34c]]+0x38, 1x por Present, imprime
# quando n/first/last/cap MUDAM) + VPBUF=1 (varre o CONTEUDO do buffer
# first..cap) + TKB=1 (idem no dump do tick).  Separa "nunca empurrou" de
# "empurrou e truncou".
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G6
export BIN=${BIN:-/tmp/bfh-vp7}
export MATCH=/tmp/matchG6
export CLIT=${CLIT:-560}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 TK=1 TKAT=${TKAT:-740,760,780,800,820,860,900} TK_CAP=8 TKN=${TKN:-2} TKB=1 TKB_N=6 VPL=1 VPL_FROM=${VPL_FROM:-560} VPBUF=1 VPBUF_N=6 VPV=1 VPV_CAP=${VPV_CAP:-25} VPV_1PP=1 VPV_FORCE=${VPV_FORCE:-800} VPV_FROM=${VPV_FROM:-780}"
exec nice -n 19 ./R_LR.sh
