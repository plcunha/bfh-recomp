#!/bin/bash
# R73: onde a thread do pump FICA PRESA depois que o handler do tipo 5 roda?
# (R73_r2/r3: depois do RX de 14 B o eip amostrado fica cravado em 0x82c324 com
# eax=0 e nenhum datagrama novo e' recebido -> suspeita: preso DENTRO do step,
# na notificacao de status 0x82b4e9 -> 0x84845f -> 0x84f116).
# gdb attach -> thread apply all bt (host) + guest_cpu_dump() do proprio runtime.
set -u
GAME=/root/bfh-work/poc/game
RT=/root/bfh-work/bfh-runtime
LOG=${LOG:-/tmp/R73_bt_client.log}
SRVLOG=${SRVLOG:-/tmp/R73_bt_server.log}
PROBE=${PROBE:-t5}
AT=${AT:-34}
cd "$GAME" || exit 1
pkill -9 -x exe 2>/dev/null; sleep 1
rm -f "$SRVLOG" "$LOG"
[ -f /tmp/R73_probes.json ] || python3 "$RT/R73_build.py" 1 --json /tmp/R73_probes.json >/dev/null
HEX=$(python3 - <<'EOF'
import json
p=json.load(open("/tmp/R73_probes.json"))
import os
print(p[os.environ.get("PROBE","t5")])
EOF
)
nice -n 19 python3 "$RT/R73_server.py" 18567 120 0x5A "10:$HEX" > "$SRVLOG" 2>&1 &
LST=$!
sleep 2
BFH_CMDLINE='bfheroes.exe +sessionId=0 +gameMode=1 +soldierName POCHero' \
FORCEJOIN=1 FORCEJOIN_AT=400 NCDBG=1 NCSEND=3 \
nice -n 19 timeout 100 /tmp/bfh-crt ./bfheroes.exe > "$LOG" 2>&1 &
CLI=$!
sleep 2; REAL=$(pgrep -P $CLI | head -1); echo "== real pid=$REAL (wrapper $CLI)"
sleep "$AT"
echo "== gdb bt @ $(date +%H:%M:%S)"
gdb -p "${REAL:-$CLI}" -batch -ex "set pagination off" -ex "thread apply all bt 24" \
    -ex "call (void)guest_cpu_dump()" -ex "detach" > /tmp/R73_bt.out 2>&1
kill -9 $CLI "${REAL:-}" 2>/dev/null; wait $CLI 2>/dev/null
kill $LST 2>/dev/null; wait $LST 2>/dev/null; pkill -9 -x exe 2>/dev/null
echo "== server"; cat "$SRVLOG"
echo "== RX"; grep -n "\[nc\] RX" "$LOG"
echo "== dumps"; grep -n "\[dump\]" "$LOG" | head -20
echo "== bt: /tmp/R73_bt.out ($(grep -c '^Thread' /tmp/R73_bt.out) threads)"
