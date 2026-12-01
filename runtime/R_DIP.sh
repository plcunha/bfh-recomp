#!/bin/bash
# card t_7aeefe83 — DIP1: identidade geometrica POR DRAW do nivel.
# Mesma topologia do CAM8 (join antes da carga, LOADCLK=1, FORCEJOIN_SRV2=0),
# com a sonda DIPBB=<presents> (com.c): VB/IB/range de indices/range de vertices
# e bbox dos vertices REFERENCIADOS por aquele draw (o [scnbb] antigo media a
# UNIAO acumulada do present, nao o draw).
#
# Uso: TAG=DIP1 BIN=/tmp/bfh-dip ./R_DIP.sh
#      EXTRA_DIP="DIPBB=1400,1500" TAG=DIP2 BIN=/tmp/bfh-dip ./R_DIP.sh
cd /root/bfh-work/bfh-runtime || exit 1
TAG=${TAG:-DIP1} BIN=${BIN:-/tmp/bfh-dip} MATCH=/tmp/match${TAG} \
  FJAT=200 FJSRV=350 FORCEJOIN_SRV2=0 LOADCLK=1 XLINETGT=0 CLIT=${CLIT:-620} \
  GLDUMP=${GLDUMP:-1400} \
  CAMEXTRA="DIPBB=${DIPBB:-1400,1500} DRAWLOG=${DRAWLOG:-1400} ${EXTRA_DIP:-}" \
  nice -n 19 ./R_CAMRUN.sh
