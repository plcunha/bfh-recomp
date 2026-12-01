#!/bin/bash
# card t_7bded549 — RDXESP: guard de esp no shard RendDX9 liftado.
# O BIN mora AQUI dentro: o R_T7A97AC19_pair.sh faz `pkill -9 -f "$BIN"`, entao
# um caminho de binario no cmdline do shell chamador mata o proprio shell
# (medido 2x no card pai).
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-ESP1}
export BIN=${BIN:-/tmp/bfh-fpaESP}
export SCRFORCE=${SCRFORCE:-1}
export EXTRAK="RDXESP=1 RDXESP_CAP=${RDXESP_CAP:-400} FPARLOG=${FPARLOG:-395} ${EXTRAK:-}"
export CLIT=${CLIT:-600}
export GLDUMP=${GLDUMP:-400,401,402,405,410,420,440,460,480,500}
exec ./R_SCR21.sh
