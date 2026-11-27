#!/bin/bash
# t_dbeaa80c / R347A: controle POSITIVO do HEAPSCAN + leitura do .con com rotulo host.
# HEAPSCAN inclui vtables que TEM de existir (LevelManager 0xd7278c, GameClient 0xd6fb64)
# junto das 4 de entidade: sem o controle, "total=0" nao distingue "sem objeto" de
# "varredura quebrada". GTRACE no READ do objeto-entrada (0x840d30) + CONDBG (mapa do console).
set -u
cd /root/bfh-work/bfh-runtime || exit 1
export BFLOCK_WAIT=2400
TAG=R347A \
BIN=/tmp/bfh-n12 \
MATCH=/tmp/matchR347A \
FORCEJOIN_QUIT=0 \
CLIT=150 \
EXTRA="FORCELEVEL=1 FORCELEVEL_GAME=1 FORCELEVEL_GAMENAME=seaside_skirmish FORCELEVEL_MODE=gpm_tdm PYINIT=1 CENSUS=1 CGLSRV=1 CONDBG=1 HEAPSCAN=00d7278c,00d6fb64,00dfb1f4,00dfa5b4,00df90a4,00e06254,00e1eb3c,00dee6ec HEAPSCAN_AT=1200 HEAPSCAN_EVERY=250 GTRACE=0x840d30 GTRACE_ARGS=0" \
  nice -n 19 ./R290_pair.sh > /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R347A_runner.log 2>&1
echo "EXIT=$?" >> /root/.hermes/kanban/boards/bfh-recomp/workspaces/t_dbeaa80c/R347A_runner.log
