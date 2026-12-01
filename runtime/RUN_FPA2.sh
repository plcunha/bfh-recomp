#!/bin/bash
# card t_4dbe79ac — FPARLOG (par de esp em 0x410082..0x41008b) com o join ativo.
# O binario vem por BIN do ambiente; nada aqui pkill'a o shell chamador porque o
# cmdline deste processo nao contem o caminho do binario.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-FPA2}
export BIN=${BIN:-/tmp/bfh-fpaZ}
export SCRFORCE=${SCRFORCE:-1}
export EXTRAK="FPARLOG=${FPARLOG:-395} ${EXTRAK:-}"
export CLIT=${CLIT:-600}
export GLDUMP=${GLDUMP:-400,401,402,405,410,420,440,460,480,500}
exec ./R_SCR21.sh
