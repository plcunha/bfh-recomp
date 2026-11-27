#!/usr/bin/env bash
# Polls the Boxedwine tab during boot, records milestone timestamps + periodic screenshots.
# usage: watch_boot.sh <targetId> <tag> [seconds]
set -u
TID="$1"; TAG="$2"; DUR="${3:-600}"
cd /root/bfh-work/poc
T0=$(date +%s)
TL="evidence/${TAG}-timeline.jsonl"
: > "$TL"
SHOTN=0
MARKERS=( "Showing Window" "wined3d_dll_init" "Logging TitleParameters" "conn made" "NuLogin" "NuGetPersonas" "NuLookupUserInfo" "GetStats" "Choose" "Unable to connect" )
while [ $(( $(date +%s) - T0 )) -lt "$DUR" ]; do
  EL=$(( $(date +%s) - T0 ))
  INFO=$(node cdp.mjs eval "$TID" "(()=>{const L=window.__log||[];const s=L.join('');const m={};for(const k of ['Showing Window','wined3d_dll_init','Logging TitleParameters','conn made','NuLogin','NuGetPersonas','NuLookupUserInfo','GetStats','Unable to connect','Choose hero'])m[k]=s.includes(k);const mi=[...s.matchAll(/count=(\\d+) raw=(\\d+) avg=(\\d+) warmAvg=(\\d+)/g)].pop();return JSON.stringify({n:L.length,m,mi:mi?mi.slice(1).map(Number):null});})()" 2>/dev/null | tail -1)
  echo "{\"t\":$EL,\"info\":$INFO}" >> "$TL"
  if [ $(( EL % 60 )) -lt 15 ]; then
    SHOTN=$((SHOTN+1))
    node cdp.mjs shot "$TID" "evidence/${TAG}-t${EL}.png" >/dev/null 2>&1
  fi
  sleep 15
done
echo "done"
