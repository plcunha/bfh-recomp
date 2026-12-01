#!/bin/bash
# card t_f6fa51c0 — PC25: PCOWORLD + PLPMODE=0 (nao pede modo 6 ao tickCamera,
# o nivel continua desenhando) + CAMREAL=0.  E' o "ANTES" do A/B: mesma
# topologia/camera do jogo que a PC26, so' o passe inerte usa o fit sintetico.
# Gate esperado aqui: draws=66/tris=66037 e PNG de backdrop (317 cores).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=PC25
export BIN=${BIN:-/tmp/bfh-pc25}
export MATCH=/tmp/matchPC25
export CLIT=${CLIT:-520}
export GLDUMP=690,740,760,780
export CAMEXTRA="LR=1 LRAT=690 LRNORESTORE=1 SPW=1 SPCID=1 PCOWORLD=1 PLPMODE=0 PLMTX=12 PLEYE=${PLEYE:-700,-600,700} PLAT=${PLAT:-256,-160,256} CHUNKOFF=1 CAMREAL=0 CAMDUMP=740,760 CAMREAL_CAP=2 CENSUS=1 CW=1 CW_CAP=4 CW_EVERY=0 GATE=760 DRAWLOG=740,760"
exec nice -n 19 ./R_LR.sh
