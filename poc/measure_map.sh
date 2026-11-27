#!/bin/bash
# measure_map.sh — uma passada de medição no mapa com o MESMO roteiro das sessões anteriores.
# uso: ./measure_map.sh <prefixo>
set -u
P=${1:-perf/run6_map}
cd /root/bfh-work/poc || exit 1
TID=$(curl -s http://127.0.0.1:9222/json/list | python3 -c "import json,sys;d=json.load(sys.stdin);print([t['id'] for t in d if t['type']=='page' and 'boxedwine' in t['url']][0])")
echo "== tid $TID"
echo "== canvas/guest (resolucao efetiva no mapa)"
node p2.mjs eval "(()=>{const c=document.getElementById('canvas');const b=c.getBoundingClientRect();return {buf:c.width+'x'+c.height, css:Math.round(b.width)+'x'+Math.round(b.height)}})()"
echo "== fps 20s (screencast)"
node fps.mjs "$TID" 20 "${P}_fps.json" | tail -7
echo "== CPU por processo (6s)"
node p2.mjs procs 6 | tail -12
echo "== console: MIPS + JIT"
node p2.mjs logs 400 2>/dev/null | grep -E "MIPS|WASM JIT batching" | tail -3
echo "== screenshot"
node p2.mjs shot "${P}.png" 1
