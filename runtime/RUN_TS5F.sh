#!/bin/bash
# card t_08405ee6 — MEDICAO da cadeia [this+8]/[+8]/vt no /Oy (OYCHAIN=1) +
# o alvo virtual de cada helper com o present (OYHDBG=1), antes e depois do join.
# Base = RUN_TS5E.sh (LG3). Sem CAMSTEAL, sem SCREENNEW.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-VT1}
export BIN=${BIN:-/tmp/bfh-vt1}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export SCRLOADGAME=${SCRLOADGAME:-402}
export CLIT=${CLIT:-430}
export GLDUMP=${GLDUMP:-400,401,402,410}
mkdir -p "/tmp/match${TAG}"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 DSPCHK=1 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} OYCHAIN=1 OYCCAP=400 OYCPER=100 OYHDBG=1 OYHCAP=60 DSPTGT=${DSPTGT:-50000000,58000000} DSPTGT_MAX=${DSPTGT_MAX:-40} SCRLOADGAME=${SCRLOADGAME} SCRLOADGAME_NAME=${SCRLOADGAME_NAME:-seaside_skirmish} ${EXTRAK:-}"
exec ./R_SCR21.sh
