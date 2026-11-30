#!/bin/bash
# card t_486d1f26 — G3: view FINITA + watch de HARDWARE armado no CTOR do
# viewport (VPW_CTOR=1) -> pega os PUSH_BACK que constroem a lista; + VPR=1
# (segunda medida: wrappers de sub_70195573/sub_70196825 com n antes/depois).
# BIN = wrapper gdb -> bt no primeiro write = a funcao liftada que reescreve.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=G3
export BIN=${BIN:-/root/bfh-work/bfh-recomp/runtime/t_486d1f26/gwrap.sh}
export MATCH=/tmp/matchG3
export CLIT=${CLIT:-820}
export GLDUMP=780,900
export CAMEXTRA="LR=1 LRAT=${LRAT:-760} LRNORESTORE=1 SPW=1 SPREG=1 SPCAM=7 SPCAMONLY=1 SPHOOK=1 SPDUMPAT=900 PLMTX=${PLMTX:-20} PLEYE=${PLEYE:-700,500,700} PLAT=${PLAT:-256,165,256} PLUP=${PLUP:-0,1,0} CAMREAL=1 CAMRV=${CAMRV:-0x105ad690} CAMZFAR=${CAMZFAR:-4000} CAMFOV=${CAMFOV:-55} CHUNKOFF=1 CENSUS=1 CAMDUMP=900 RTSUM=1 GATE=900 TRIDBG=900 DRAWLOG=900 CPSRC=1 TK=1 TKAT=${TKAT:-740,760,780,800,820,860,900} TK_CAP=8 TKN=${TKN:-2} TKB=1 TKB_N=6 VPL=1 VPL_FROM=${VPL_FROM:-560} VPBUF=1 VPBUF_N=6 VPW_CTOR=1 VPW_GDB=1 VPR=1 VPW_CAP=${VPW_CAP:-12} VPR_CAP=${VPR_CAP:-12} VPW_OFF=${VPW_OFF:-8}"
exec nice -n 19 ./R_LR.sh
