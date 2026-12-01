#!/bin/bash
# card t_a6db9058 — PC72: qual SLOT do world::HeightmapCluster e' o desenho.
# O objeto do terreno esta' identificado (PC70/SPVT): classe
#   .?AVHeightmapCluster@world@hfe@dice@@   vt=0x00e52bac   this=0x10064d10
# com vt[0x6c]=0x7bffd6 (consulta de altura, 3x/frame) e vt[0x98]=0x7c0258.
# A vtable e' estatica no .rdata: slots em 0xe52bac+0x00..0xac.  Aqui o GTRACE
# cobre os 8 candidatos que ainda nao foram nomeados; o que for chamado ~32x por
# frame ANTES do hook (present 740 = 66 draws) e ~0x depois (780+ = 8 draws) e' o
# submit por patch -- e o disasm dele mostra o teste que descarta os chunks.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC72
export BIN=${BIN:-/tmp/bfh-pc70}
export MATCH=/tmp/matchPC72
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 GTRACE=0x7c0ebc,0x7c0f72,0x7c00aa,0x7c0131,0x7c0f77,0x7c0339,0x7c0435,0x7c02b5 GTRACE_ARGS=1"
exec nice -n 19 ./R_LR.sh
