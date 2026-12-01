#!/bin/bash
# card t_ae21cbf7 — CAM1: MEDICAO da camera do jogo (CAMREAL off).
# Mesma topologia do XL7 (join ANTES da carga, LOADCLK=1, FORCEJOIN_SRV2=0),
# com as sondas da RenderView + DRAWLOG do present do nivel.
#   A) CAM1A: so mede (RenderView existe? matrizes? tex por draw?)
#   B) CAM1B: CAMREAL=1 -> o passe inerte usa a matriz do JOGO
#   C) CAM1C: CAMREAL=1 + GLDUMP mais tarde (imagem)
cd /root/bfh-work/bfh-runtime || exit 1
TAG=${TAG:-CAM1A} BIN=${BIN:-/tmp/bfh-cam1} MATCH=/tmp/match${TAG} \
  FJAT=200 FJSRV=350 FORCEJOIN_SRV2=0 LOADCLK=1 XLINETGT=0 CLIT=${CLIT:-600} \
  GLDUMP=${GLDUMP:-680,700} nice -n 19 ./R_CAMRUN.sh
