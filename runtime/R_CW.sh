#!/bin/bash
# card t_5af57d9d — CW: mede os tres elos que montam camera+0x11c
# (0x75163f Camera::vt[0x18] -> 0x750da2 -> 0x850ef1).
# Mesma topologia do CP (join ANTES da carga, LOADCLK=1, FJSRV=350).
cd /root/bfh-work/bfh-runtime || exit 1
TAG=${TAG:-CW1} BIN=${BIN:-/tmp/bfh-cw1} MATCH=/tmp/match${TAG} \
  FJAT=200 FJSRV=350 FORCEJOIN_SRV2=0 LOADCLK=1 XLINETGT=0 CLIT=${CLIT:-700} \
  GLDUMP=${GLDUMP:-1400} CAMEXTRA="${CAMEXTRA:-CW=1 CW_CAP=8 CW_EVERY=100}" \
  nice -n 19 ./R_CAMRUN.sh
