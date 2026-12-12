#!/bin/bash
# Card t_2bdeff39 — TER55: mede as tres coisas do card numa rodada.
#  TRIDBG=401   areas de triangulo em NDC por draw do frame que apresenta em 401
#               (cobertura do passe de cena: sliver/degenerado vs camera)
#  BLITDBG=400,402,40  todo draw desses presents com alvo/caminho/vertices/uv e o
#               RGBA que o UV realmente amostra na textura (2o blit que pinta preto)
#  COMPDBG=1    leitura do back buffer imediatamente apos cada composite
#  DRAWLOG=400,401 + RTDUMP=400,401  camadas do frame (quem vai para qual alvo)
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=TER55
export BIN=/tmp/bfh-t910
export MATCH=/tmp/matchTER55
export CLIT=300
export SRVT=290
export GLDUMP=355,400,401
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 SCENELOG=1 COMPDBG=1 DRAWLOG=400,401 GLRTDBG=0 RTLOG=1 RTDUMP=400,401 TRIDBG=401 BLITDBG=400,402,40"
exec ./R_T7A97AC19_pair.sh
