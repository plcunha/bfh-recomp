#!/bin/bash
# card t_3d412960 — PC75: readback (SCT) do caminho VIVO do submit do terreno
# com a view FINITA (PLMTX=20, camreal ok=1).  Sem hook no RendDX9 (call DIRETO
# dentro da DLL nao passa por module_watch): le no heap o que o loop de celulas
# (FUN_10120737) deixa -- terreno+0x3a8 e o unico sitio que o incrementa.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC77
export BIN=${BIN:-/tmp/bfh-pc77}
export MATCH=/tmp/matchPC77
export CLIT=${CLIT:-520}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 SCT=1 SCT_FRUST=1 SCTAT=${SCTAT:-900} TRH=1 TRHAT=${TRHAT:-740,780,900}"
exec nice -n 19 ./R_LR.sh
