#!/bin/bash
# card t_7bded549 — RDXESP v5: guard em TODOS os 18 shards do RendDX9.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-ESP5}
export BIN=${BIN:-/tmp/bfh-fpaESP5}
export SCRFORCE=${SCRFORCE:-1}
export EXTRAK="RDXESP=1 RDXESP_CAP=${RDXESP_CAP:-3000} FPARLOG=${FPARLOG:-395} ${EXTRAK:-}"
export CLIT=${CLIT:-600}
export GLDUMP=${GLDUMP:-400,401,402,405,410,420}
exec ./R_SCR21.sh
