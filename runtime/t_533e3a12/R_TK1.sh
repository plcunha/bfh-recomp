#!/bin/bash
# card t_533e3a12 — TK1: a LISTA de draw entries do tick de render, com a view
# FINITA (PLMTX=20, camreal ok=1).  TK (hook de sub_70125f2e por rename) despeja
# na ENTRADA do tick: scene, [scene+0x34c], cont=+0x38, first/last/cap, n e as
# entradas E (R, vtable, bbox [R+0x74..0x80]).  TKW=800 arma mprot_arm em
# cont+8 para o SIGSEGV nomear a funcao que ESCREVE a lista (passe de coleta).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TK1
export BIN=${BIN:-/tmp/bfh-tk1}
export MATCH=/tmp/matchTK1
export CLIT=${CLIT:-560}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 TK=1 TKAT=${TKAT:-740,780,900} TK_CAP=4 TKN=${TKN:-16} TKW=${TKW:-800}"
exec nice -n 19 ./R_LR.sh
