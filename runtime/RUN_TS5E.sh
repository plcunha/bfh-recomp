#!/bin/bash
# card t_504589ee — LG3: recarga real do nivel pos-join + DSPTGT (chamada
# INDIRETA com alvo no heap do guest) para nomear o call que trava a carga.
# BIN mora aqui (pkill -9 -f "$BIN" mataria o shell).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-LG3}
export BIN=${BIN:-/tmp/bfh-cam3}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export SCRLOADGAME=${SCRLOADGAME:-402}
export CLIT=${CLIT:-420}
export GLDUMP=${GLDUMP:-400,401,402}
mkdir -p "/tmp/match${TAG}"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 DSPCHK=1 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} DSPTGT=${DSPTGT:-50000000,58000000} DSPTGT_MAX=${DSPTGT_MAX:-40} SCRLOADGAME=${SCRLOADGAME} SCRLOADGAME_NAME=${SCRLOADGAME_NAME:-seaside_skirmish} ${EXTRAK:-}"
exec ./R_SCR21.sh
