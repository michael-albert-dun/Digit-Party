#!/bin/bash
# Closing the loop.  Cycle k: the TEACHER is the full advisor whose rollouts use the previous fitted rule, the LEARNER is that same rule; the learner plays fresh games,
# the teacher labels every decision at 8..18 empties; all labelled data from cycles 1..k is pooled and a new rule weights/loop<k>.txt is fitted; it is then tested
# against the old rules (rules vs rules, 500 000 paired games) and against the previous rule.
# Usage:  caffeinate -i bash run_loop.sh [cycles] [games per cycle] [workers] [rules-test games]      (defaults 4, 3000, 6, 500000)
# By default the earlier labelled data (experiments 10 and 11, old teacher) is pooled with the new data (set POOL_OLD=0 to use only the new teacher's labels).
# Needs numpy + scipy on the machine:  pip3 install numpy scipy.   Resumable: finished cycles/steps are skipped.   Summary: results/loop_summary.txt
cd "$(dirname "$0")" || exit 1; source ../common.sh
C=${1:-4}; N=${2:-3000}; NC=${3:-6}; TG=${4:-500000}
W11="$DP_ROOT/experiments/11-better-rule"; HERE="$PWD"
python3 -c "import numpy, scipy" 2>/dev/null || { echo "numpy/scipy missing: pip3 install numpy scipy"; exit 1; }
dp_build dagger2 dagger2.cpp
touch results/loop_summary.txt
[ -d "$W11/results/play_round2" ] || { echo "=== baseline: rules-vs-rules test of round2"; ( cd "$W11" && bash run_newrule.sh "$NC" "$TG" 200000 weights/round2.txt ) > results/test_round2.log 2>&1; }
prev="$W11/weights/round2.txt"; prevname=round2
for k in $(seq 1 $C); do
  name=loop$k; out="results/loop_c$k.txt"; G0=$((600000+100000*(k-1))); touch "$out"
  if [ ! -f "$W11/weights/$name.txt" ]; then
    echo "=== cycle $k: teacher = learner = $prevname; $N games from id $G0"
    python3 - "$N" "$G0" "$out" > results/loopjobs_c$k.txt <<'PY'
import sys
n=int(sys.argv[1]); g0=int(sys.argv[2]); done={l.split()[1] for l in open(sys.argv[3]) if l.startswith('G ')}
for g in range(g0,g0+n):
    if str(g) not in done: print(g)
PY
    export DP_NEWRULE="$prev" DP_TEACHER="$prev"
    echo "$(wc -l < results/loopjobs_c$k.txt) games to do on $NC workers"
    cat results/loopjobs_c$k.txt | xargs -r -P "$NC" -n 1 sh -c 'bin/dagger2 $0 >> '$out
    logs=""; if [ "${POOL_OLD:-1}" != 0 ]; then for f in "$DP_ROOT/experiments/10-disagreement-catalogue/results/disagree_out.txt" "$W11/results/dagger_r1.txt" "$W11/results/dagger_r2.txt"; do [ -f "$f" ] && logs="$logs $f"; done; fi   # earlier (old-teacher) labelled data too; POOL_OLD=0 for the new-teacher data only
    for j in $(seq 1 $k); do logs="$logs $HERE/results/loop_c$j.txt"; done
    echo "=== cycle $k: fitting on cycles 1..$k"
    ( cd "$W11" && python3 fit_rule.py "weights/$name.txt" $logs ) > results/fit_$name.log 2>&1 || { echo "fit failed, see results/fit_$name.log"; exit 1; }
  fi
  echo "=== cycle $k: rules-vs-rules test of $name"
  ( cd "$W11" && bash run_newrule.sh "$NC" "$TG" 200000 "weights/$name.txt" ) > results/test_$name.log 2>&1
  tail -2 results/test_$name.log
  python3 cmp_rules.py "$name" "$prevname" | tee -a results/loop_summary.txt
  prev="$W11/weights/$name.txt"; prevname=$name
done
echo; cat results/loop_summary.txt
