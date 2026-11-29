#!/bin/bash
# Differential ISA oracle: the SAME instruction bytes as real x86-32 (gcc -m32, native)
# and as C emitted by our lifter (recomp/lift/lift.py), compared on 6 GPRs + CF/PF/ZF/SF/OF
# + 128 bytes of guest memory.  See README.md.
#
#   ./run.sh              gate run: 2000 cases, seed 12345 (saves corpus/ and results/)
#   ./run.sh test         regression: tests/regressions.jsonl vs the stored ground truth
#                         (tests/expected.oracle.txt) and the stored lifted output
#                         (tests/expected.guest.txt) -- fails if either side drifts
#   ./run.sh <n> <seed>   ad hoc run, n cases with that seed
#
# Env: PY (interpreter), NICE, BFH_LIFT_DIR (the lift to test), ISA_MIN_CHECKED
set -uo pipefail
cd "$(dirname "$0")"

PY=${PY:-/root/bfh-work/nfsu2-web-src/.venv/bin/python}
[ -x "$PY" ] || PY=$(command -v python3)
NICE=${NICE:-nice -n 19}
export BFH_LIFT_DIR=${BFH_LIFT_DIR:-/root/bfh-work/recomp/lift}
[ -f "$BFH_LIFT_DIR/lift.py" ] || { echo "no lifter at $BFH_LIFT_DIR (set BFH_LIFT_DIR)"; exit 2; }
mkdir -p out corpus results tests

mode=${1:-full}
case "$mode" in
test)
  n=$(grep -c . tests/regressions.jsonl)
  mkdir -p out/test
  rc_gate=0
  FUZZDIR=$PWD/out/test ISA_CASES=$PWD/tests/regressions.jsonl ISA_DUMP=$PWD/out/test/dump \
    ISA_MIN_CHECKED=$n $NICE "$PY" fuzzisa32.py || rc_gate=$?
  rc_diff=0
  for side in oracle guest; do
    if ! diff -u "tests/expected.$side.txt" "out/test/dump.$side.txt" > "out/test/diff.$side.txt"; then
      echo "REGRESSION: the $side output of the $n stored cases changed:"
      head -20 "out/test/diff.$side.txt"
      rc_diff=1
    fi
  done
  if [ $rc_gate -eq 0 ] && [ $rc_diff -eq 0 ]; then
    echo "REGRESSION: PASS ($n cases, both sides identical to the stored baseline)"
    exit 0
  fi
  exit 1
  ;;
full|run)
  n=${2:-2000}; seed=${3:-12345}
  minchk=${ISA_MIN_CHECKED:-1000}
  ;;
*)
  n=$mode; seed=${2:-12345}
  minchk=${ISA_MIN_CHECKED:-$n}     # ad hoc: gate on what was asked, not on 1000
  ;;
esac

mkdir -p "out/run_$seed"
# Only the gate run owns corpus/cases.jsonl: an ad-hoc run with ISA_ONLY or a different seed must
# not overwrite the stored 2000-case corpus (that silently shrank it to the ad-hoc size once).
save=
case "$mode" in full|run) save=$PWD/corpus/cases.jsonl ;; esac
FUZZDIR=$PWD/out/run_$seed ISA_SAVE=$save ISA_MIN_CHECKED=$minchk \
  $NICE "$PY" fuzzisa32.py "$n" "$seed" 2>&1 | tee "results/run_${n}_seed${seed}.log"
rc=${PIPESTATUS[0]}
case "$mode" in full|run) cp -f "out/run_$seed/results.txt" "out/run_$seed/summary.tsv" results/ 2>/dev/null ;; esac
echo
if [ -n "$save" ]; then
  echo "corpus:  corpus/cases.jsonl ($(grep -c . corpus/cases.jsonl) cases)"
  echo "detail:  results/results.txt   per-class: results/summary.tsv"
else
  echo "ad hoc:  detail out/run_$seed/results.txt   per-class out/run_$seed/summary.tsv (corpus untouched)"
fi
echo "log:     results/run_${n}_seed${seed}.log"
exit $rc
