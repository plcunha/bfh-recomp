#!/bin/bash
# card t_7bded549 — RDXESP v2 (RDX_ENTER + sequencia completa no present do join).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-ESP2}
export BIN=${BIN:-/tmp/bfh-fpaESP2}
export SCRFORCE=${SCRFORCE:-1}
export EXTRAK="RDXESP=1 RDXESP_CAP=${RDXESP_CAP:-3000} FPARLOG=${FPARLOG:-395} ${EXTRAK:-}"
export CLIT=${CLIT:-600}
export GLDUMP=${GLDUMP:-400,401,402,405,410,420}
exec ./R_SCR21.sh
