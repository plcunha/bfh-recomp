#!/bin/bash
# Card t_60081e67 — GATE do level load (Levels/seaside_skirmish).
#
# Critério de aceite (3) do card, codificado aqui de forma mecânica:
#   a) load retorna sem SIGSEGV por 0x9252e1 (nenhum [lp] setLocalPlayer(0x4f5290) CALLED)
#   b) presents > 351  e  existe [census] present N com N > 340
#   c) host faults < 5000 (rodada de gate válida)
#   d) PNG do último frame != f3a177d8cddae706bdef22ede7c9df42 (tela de loading/UI)
#
# Uso:
#   TAG=G2 BIN=/tmp/bfh-ter6 EXTRA="PRESSTOP=1 WALK=1 WALSNAP=1 RDXFIXREG=1 CSREG=1 AA4NULL=1" \
#     CLIT=420 SRVT=500 ./R_T60081E67_gate.sh
# Verdict-only (sem rodar nada, avalia um log já existente):
#   VERDICT_ONLY=/tmp/TER7_client.log ./R_T60081E67_gate.sh
set -u
RT=/root/bfh-work/bfh-runtime
GAME=/root/bfh-work/poc/game
TAG=${TAG:-G2}
BIN=${BIN:-/tmp/bfh-ter6}
EXTRA=${EXTRA:-PRESSTOP=1 WALK=1 WALSNAP=1 RDXFIXREG=1 CSREG=1 AA4NULL=1}
CLIT=${CLIT:-420}
SRVT=${SRVT:-500}
MATCH=${MATCH:-/tmp/match${TAG}}
LOGDIR=${LOGDIR:-/tmp}
BF2_MD5=612c22961dcc64fd13ed129175d6c4f7
PNG_LOADING=f3a177d8cddae706bdef22ede7c9df42
MIN_PRESENTS=352      # > 351
MIN_CENSUS=341        # [census] para em 340 no congelamento
MAX_FAULTS=5000

verdict () {  # $1 = log do cliente, $2 = dir dos PNGs (opcional)
  local L=$1 D=${2:-}
  local pres frames begin end census faults png v=OK
  # só as linhas de heartbeat contam (o log tem outros "end=" em mensagens de biblioteca)
  HB=$(grep -E '\[pp\] HB ' "$L" | tail -1)
  get () { printf '%s\n' "$HB" | grep -oE "$1=[0-9]+" | head -1 | cut -d= -f2; }
  pres=$(get presents); frames=$(get frames); begin=$(get begin); end=$(get end)
  census=$(grep -oE '\[census\] present [0-9]+' "$L" | grep -oE '[0-9]+' | sort -n | tail -1)
  # [faulttotal] 740000 host faults ... 0x6363630481aa x1 ...
  # NB: pegar so o primeiro numero da linha; o resto tem rips em hex cujo "0x..." vira
  # decimal gigante se passado por grep -oE '[0-9]+' (medido: 6363630481 em vez de 740000).
  faults=$(grep -E '\[faulttotal\]' "$L" | grep -oE '\[faulttotal\] [0-9]+' | grep -oE '[0-9]+' | sort -n | tail -1)
  [ -z "${faults:-}" ] && faults=$(grep -c 'host fault' "$L")
  echo "presents=${pres:-?} frames=${frames:-?} begin=${begin:-?} end=${end:-?} census=${census:-none} faults=${faults:-?}"

  grep -q '\[lp\] setLocalPlayer(0x4f5290) CALLED' "$L" \
    && { echo "FAIL a) setLocalPlayer(0x4f5290) chamado por ponteiro ainda aparece"; v=NO; }
  grep -qE '\[fatal\] guest eip=0x009252(e1|48)' "$L" \
    && { echo "FAIL a) SIGSEGV em 0x9252e1/0x925348 (walker do ObjectManager)"; v=NO; }
  if [ "${pres:-0}" -lt "$MIN_PRESENTS" ]; then echo "FAIL b) presents=${pres:-0} <= 351 (congelado)"; v=NO; fi
  if [ "${census:-0}" -lt "$MIN_CENSUS" ]; then echo "FAIL b) census parou em ${census:-0} (sem present novo)"; v=NO; fi
  if [ "${faults:-99999}" -ge "$MAX_FAULTS" ]; then echo "FAIL c) faults=${faults} >= $MAX_FAULTS (rodada inválida)"; v=NO; fi
  if [ -n "$D" ]; then
    for f in "$D"/frame_*.png; do [ -f "$f" ] || continue; done
    last=$(ls -1 "$D"/frame_*.png 2>/dev/null | sort -V | tail -1)
    if [ -n "${last:-}" ]; then
      png=$(md5sum "$last" | cut -d' ' -f1)
      echo "png=$(basename "$last") md5=$png"
      [ "$png" = "$PNG_LOADING" ] && { echo "FAIL d) último PNG ainda é a tela de loading/UI"; v=NO; }
    fi
  fi
  echo "VERDICT: $v"
  [ "$v" = OK ]
}

if [ -n "${VERDICT_ONLY:-}" ]; then
  echo "== verdict-only sobre $VERDICT_ONLY =="
  verdict "$VERDICT_ONLY" "${2:-}"
  exit $?
fi

echo "== pré-checagem =="
md5sum /root/bfh-work/poc/game/python/bf2/__init__.py
got=$(md5sum "$GAME/python/bf2/__init__.py" | cut -d' ' -f1)
[ "$got" = "$BF2_MD5" ] || { echo "!! python/bf2/__init__.py mudou ($got) — recusando rodar" >&2; exit 64; }
[ -x "$BIN" ] || { echo "!! binário $BIN não existe" >&2; exit 65; }
md5sum "$BIN"

echo "== rodada $TAG (bin=$BIN) =="
TAG="$TAG" BIN="$BIN" EXTRA="$EXTRA" CLIT="$CLIT" SRVT="$SRVT" MATCH="$MATCH" LOGDIR="$LOGDIR" \
  "$RT/R_T1DD10ECE_pair.sh" || echo "!! pair script rc=$?"

echo "== verificação pós-rodada do imutável =="
got2=$(md5sum "$GAME/python/bf2/__init__.py" | cut -d' ' -f1)
[ "$got2" = "$BF2_MD5" ] && echo "python/bf2/__init__.py INTACTO" || echo "!! MUDOU: $got2"

echo "== VERDICT =="
verdict "$LOGDIR/${TAG}_client.log" "$MATCH"
