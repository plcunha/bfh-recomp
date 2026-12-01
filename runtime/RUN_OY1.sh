#!/bin/bash
# card t_58b3e962 — fronteira de ABI do /Oy (sub_701f6c0b) antes do __EH_epilog.
# BIN e' o build com o wrapper ABI (pool_mapwrap.c).  Knobs:
#   OYABI=0 OYDBG=1   -> so' MEDE o que a chamada devolve (ebp/esp/regs)
#   OYABI=1           -> CORRIGE a fronteira (ebp/esp/regs = os da entrada)
#   EHLOG=1           -> estado do __EH_epilog de ret=0x701f7d8b (slots + g_seh)
# TAG/BIN/CLIT/GLDUMP sobrescreviveis.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-OY1}
export BIN=${BIN:-/tmp/bfh-oy1}
export OYABI=${OYABI:-0}
export OYDBG=${OYDBG:-1}
export EHLOG=${EHLOG:-1}
export SCRFORCE=${SCRFORCE:-1}
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 GENENTRYBAD=1 DSPCHK=1 CSALL=1 CSALL_MAX=80 EBPGUARD=1 EBPGUARD_MAX=0 RDXEBP_AT=380 GENLOG=/tmp/genlog_${TAG}.log OYABI=$OYABI OYDBG=$OYDBG EHLOG=$EHLOG ${EXTRAK:-}"
export CLIT=${CLIT:-600}
export GLDUMP=${GLDUMP:-400,401,402}
exec ./R_SCR21.sh
