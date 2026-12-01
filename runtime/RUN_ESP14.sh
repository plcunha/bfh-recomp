#!/bin/bash
# card t_eb093bc6 — RDXESP v7: o guard de esp agora esta' nos 67 shards do EXE
# (gen/all2 recompilado com -DNFSU2_ESPCHK em /tmp/bfhobjEXE) + GENENTRYBAD para
# nomear quem entra no interpretador com um `entry` que nao e' codigo.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-ESP14}
export BIN=${BIN:-/tmp/bfh-fpaESP10}
export SCRFORCE=${SCRFORCE:-1}
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 GENENTRYBAD=1 DSPCHK=1 CSALL=1 CSALL_MAX=80 EBPGUARD=1 EBPGUARD_MAX=40 EBPGUARD_AT=390 GENLOG=/tmp/genlog_${TAG}.log ${EXTRAK:-}"
export CLIT=${CLIT:-600}
export GLDUMP=${GLDUMP:-400,401,402}
exec ./R_SCR21.sh
