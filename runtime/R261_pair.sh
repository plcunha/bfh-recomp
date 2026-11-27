#!/bin/bash
# R210 (card t_77212523) -- par do gate com o SCRIPT GM completo (3/5/9) + DTORGUARD,
# censo por frame, PNGs e clique opcional no "OK".  Mede: o txn do EABackend no fio
# (txndbg), o estado do conn, e se o frame DEPOIS do clique existe e nao e' a UI.
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
TAG=${TAG:-R210A}
BIN=${BIN:-/tmp/bfh-r205}
MATCH=${MATCH:-/tmp/match23}
SRVT=${SRVT:-235}
CLIT=${CLIT:-215}
BTAT=${BTAT:-1400}
REC="0000000000000000000000000000000000000000000000008000000000000000008081000000000000000000"
SCRIPT=${SCRIPT:-"0.5:3:$REC,1.0:5:$REC,1.5:9:80000000"}
GLDUMP=${GLDUMP:-400,900,1400,2000}
BFH_MOUSE=${BFH_MOUSE:-}
BFH_KEYS=${BFH_KEYS:-}
mkdir -p "$MATCH"
rm -f "/tmp/${TAG}_client.log" "/tmp/${TAG}_server.log"
pkill -9 -x exe 2>/dev/null; sleep 1

cd "$RT" || exit 1
TAG="$TAG" MAPA=4 MAPB=4 ACCEPT=hello ACCEPTROSTER=1 SCRIPT="$SCRIPT" NPPAUTO=0 \
  nice -n 19 python3 R100_server.py 18567 "$SRVT" 0x5A > "/tmp/${TAG}_server.log" 2>&1 &
SRV=$!
for i in $(seq 1 30); do ss -uanp 2>/dev/null | grep -q ':18567 ' && break; sleep 1; done
echo "server pid=$SRV script=$SCRIPT"
sleep 1

cd "$GAME" || { kill -9 "$SRV"; exit 1; }
BFH_CMDLINE="${CMDLINE:-bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero}" \
READNAMEFIX=1 FORCEJOIN=${FORCEJOIN:-1} FORCEJOIN_AT=${FORCEJOIN_AT:-400} FORCEJOIN_QUIT=0 \
NCDBG=1 NCSEND=3 NETINIT=3 NETCONN=8 NETOPIMPL=${NETOPIMPL:-9} NETTRANSPORT=1 \
MANIPARG=1 OPSAVEREG=1 DTORGUARD=1 \
CENSUS=1 FXVEC=1 COMWHO=1 BTAT="$BTAT" \
BFH_KEYS="$BFH_KEYS" BFH_MOUSE="$BFH_MOUSE" \
DRAWSEQ=1400 GLDUMP="$GLDUMP" GLDUMPDIR="$MATCH" \
nice -n 19 timeout "$CLIT" "$BIN" ./bfheroes.exe > "/tmp/${TAG}_client.log" 2>&1
echo "client rc=$?"
sleep 1
pkill -9 -x exe 2>/dev/null
kill -9 "$SRV" 2>/dev/null
echo "== PNGs"; md5sum "$MATCH"/*.png 2>/dev/null; ls -la "$MATCH" | tail -8
echo done
