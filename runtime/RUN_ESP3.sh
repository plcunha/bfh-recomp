#!/bin/bash
# card t_7bded549 — RDXESP v3 (tail call + cadeia do objeto em sub_7000a353).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-ESP3}
export BIN=${BIN:-/tmp/bfh-fpaESP3}
export SCRFORCE=${SCRFORCE:-1}
export EXTRAK="RDXESP=1 RDXESP_CAP=${RDXESP_CAP:-3000} FPARLOG=${FPARLOG:-395} ${EXTRAK:-}"
export CLIT=${CLIT:-600}
export GLDUMP=${GLDUMP:-400,401,402,405,410,420}
exec ./R_SCR21.sh
