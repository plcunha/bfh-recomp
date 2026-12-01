#!/bin/bash
# Card t_e45b2718 — JP3: o datagrama que FALTA e' o GM tipo 0x12 ("Game Start").
#
# Medido (estatico, tabela de handlers do GameManager em 0x8ed3e0..0x8ed4fd):
#   call 0x8e99fa(this, TIPO, handler, 0)  com
#     3->0x8ebcac  5->0x8eb82a  6->0x8e75b8  8->0x8eb0a1  9->0x8eb6d0
#     a->0x8ec5ea  e->0x8eb1c3  f->0x8ec0c1  10->0x8e56da (Game Start REQUEST)
#     12->0x8e72a0 <-- "GM: Game Start Received"; seta [gm+0xb8]=1 e chama vt+0x4c
#     13->0x8e9552 (Game End: [gm+0xb8]=0)
#   O pump 0x8e9365 le o tipo do datagrama (byte > 0x1c => "invalid packet type").
#   Convencao do R100_server (medida): wire = (tipo|0x80) => tipo 0x12 = 0x92.
#
# A receita da NET3 manda 3 (roster), 5 (join) e 9 (join complete) e PARA ali: o
# cliente fica no estado pos-join sem Game Start.  Aqui o SCRIPT ganha 0x12
# repetido depois do join complete.  Mesmo binario da JP2 (JPROBE/VIEWPROBE/CIGATE
# ligados) para medir o efeito no mesmo run.
cd /root/bfh-work/bfh-runtime || exit 1
export TAG=${TAG:-JP3}
export BIN=${BIN:-/tmp/bfh-jp3}
export MATCH=${MATCH:-/tmp/match${TAG}}
export CLIT=${CLIT:-300}
export SRVT=${SRVT:-500}
export FJAT=${FJAT:-400}
export FJSRV=${FJSRV:-350}
export ACCEPTROSTER=${ACCEPTROSTER:-1}
export GLDUMP=${GLDUMP:-401,405,410,420,500}
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
export SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000,2.5:18:,4.0:18:,6.0:18:,9.0:18:,13.0:18:,18.0:18:"}
export EXTRA="WALSNAP=1 WALK=1 RDXFIXREG=1 MAPSUMMARY=1 PRESSTOP=1 AA4NULL=1 CSREG=1 TER9=1 T9P=1 T9FIX=1 TREE1=1 TREE_CAP=2500 FAULTLOG=1200 CLRSPIN=1 CLRCAP=200000 CENSUS=1 GTRACE=0x4c570c,0x4c5b6c GTRACE_ARGS=0 GTRACE_REGS=0 LOGICGL=20 INGBT=410 BUSQ=1 VIEWWATCH=1 VIEWREGW=1 DRAWLOG=401,402,403,405,410,420,500 SCENELOG=1 NETINIT=3 NETCONN=8 NETOPIMPL=9 NETTRANSPORT=1 NCDBG=1 NCSEND=3 NCPARSE=1 NETTS=1 JPROBE=1 CIGATE=1 VIEWPROBE=1 ${EXTRAK:-}"
exec ./R_T7A97AC19_pair.sh
