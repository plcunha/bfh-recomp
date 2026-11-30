#!/bin/bash
# card t_3d412960 — PC76: o MESMO readback do PC75 com a view NaN (PLMTX=99,
# controle de 68 draws).  Comparar terreno+0x3a8, o par (celula+0x34/+0x38,
# agora, t0) e o objeto de frustum (rv->vt[0x74]()) nos dois estados.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC78
export BIN=${BIN:-/tmp/bfh-pc77}
export MATCH=/tmp/matchPC78
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-99} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 SCT=1 SCT_FRUST=1 SCTAT=${SCTAT:-900} TRH=1 TRHAT=${TRHAT:-740,780,900}"
exec nice -n 19 ./R_LR.sh
