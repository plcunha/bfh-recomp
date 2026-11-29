#!/bin/bash
# card t_69ad9b7b — CP: instrumentar a pose da camera (basis do RenderView).
# Mesma topologia do CAM1/CAM8 (join ANTES da carga, LOADCLK=1, FJSRV=350).
#   CP1: mede — quem escreve +0x3c, qual matriz, e a cadeia de EBP
#   CP2: o mesmo + CAMV2 (semantica view/proj correta) e CAMCOPY (a pose do
#        RenderView que o exe configura, copiada para o que o passe le)
cd /root/bfh-work/bfh-runtime || exit 1
TAG=${TAG:-CP1A} BIN=${BIN:-/tmp/bfh-cp1} MATCH=/tmp/match${TAG} \
  FJAT=200 FJSRV=350 FORCEJOIN_SRV2=0 LOADCLK=1 XLINETGT=0 CLIT=${CLIT:-600} \
  GLDUMP=${GLDUMP:-1400} nice -n 19 ./R_CAMRUN.sh
