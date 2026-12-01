#!/bin/bash
# card t_08405ee6 — MEDICAO 2: QuadDrawer::init (QDINIT=1) + a cadeia do /Oy
# (OYCHAIN=1) SEM o SCRLOADGAME (o load do nivel trava o processo em 402 e
# impede qualquer censo pos-join; o gate de TELA e' medido no estado estavel
# pos-join, como no CAM0 de t_504589ee).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-VT5}
export BIN=${BIN:-/tmp/bfh-vt5}
export OYABI=${OYABI:-1}
export OYDBG=${OYDBG:-0}
export EHLOG=${EHLOG:-0}
export SCRFORCE=${SCRFORCE:-1}
export SCRLOADGAME=${SCRLOADGAME:-0}
export CLIT=${CLIT:-430}
export GLDUMP=${GLDUMP:-400,402,404,420}
mkdir -p "/tmp/match${TAG}"
export EXTRAK="RDXESP=1 RDXESP_CAP=40000 RDXHOT=0 DSPCHK=1 EBPGUARD=1 EBPGUARD_MAX=0 GENLOG=/tmp/genlog_${TAG}.log OYABI=${OYABI} OYDBG=${OYDBG} EHLOG=${EHLOG} OYCHAIN=1 OYCCAP=200 OYCPER=500 OYHDBG=1 OYHCAP=40 QDINIT=1 QDICAP=12 QDREFIX=0 FXPQ=1 FXDUMP=1 SCRLOADGAME=${SCRLOADGAME} ${EXTRAK:-}"
exec ./R_SCR21.sh
