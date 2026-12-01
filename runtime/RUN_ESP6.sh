#!/bin/bash
# card t_7bded549 — RDXESP v6: watch de pc no codigo interpretado da HUD.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-ESP6}
export BIN=${BIN:-/tmp/bfh-fpaESP6}
export SCRFORCE=${SCRFORCE:-1}
export EXTRAK="RDXESP=1 RDXESP_CAP=400 FPARLOG=395 RDXPC=${RDXPC:-0x945f96,0x945f90,0x945fa9,0x945f82} ${EXTRAK:-}"
export CLIT=${CLIT:-600}
export GLDUMP=${GLDUMP:-400,401,402}
exec ./R_SCR21.sh
