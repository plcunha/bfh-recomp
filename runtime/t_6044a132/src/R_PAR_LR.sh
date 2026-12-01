#!/bin/bash
# card t_08703d44 — LR: identificar o PCO do jogador LOCAL e instalar o alvo
# pelo caminho existente da camera (0x758630 updateTarget + 0x75163f setMode(6)),
# sem matriz sintetica (CAMCOPY/CAMV2 OFF).
#   LR1: LRNOWRITE=1 — so o metodo (setMode com alvo explicito), sem tocar cam+0x34
#   LR2: sem LRNOWRITE — alem do metodo, o campo de alvo do FreeCamera
cd /root/bfh-work/bfh-runtime || exit 1
TAG=${TAG:-LR1} BIN=${BIN:-/tmp/bfh-lr1} MATCH=/tmp/match${TAG} \
  FJAT=200 FJSRV=350 FORCEJOIN_SRV2=0 LOADCLK=1 XLINETGT=0 CLIT=${CLIT:-600} \
  GLDUMP=${GLDUMP:-402,500,700,900,1200} CAMEXTRA="${CAMEXTRA:-LR=1 LRAT=${LRAT:-700}}" \
  nice -n 19 ./R_PAR_CAMRUN.sh
