#!/bin/bash
# DAgger round: the LEARNER (weights/round<R-1>.txt) plays fresh games; at each decision with 8..18 empties the full advisor says what it would play on the learner's board.
# Usage:  caffeinate -i bash run_dagger.sh ROUND [workers] [games]        (defaults: 6 workers, 1000 games).   Round R uses game ids 300000+100000*(R-1) ... and the weights of round R-1.
# Roughly 10-20 s per game per worker (the cost is the rollouts; there are no exact endgame solves here).  Shared pool, one game per job, resumable.
# Output: results/dagger_r<R>.txt  (same line format as experiment 10).  Then:  python3 fit_rule.py weights/round<R>.txt ../10-disagreement-catalogue/results/disagree_out.txt results/dagger_r1.txt ... results/dagger_r<R>.txt
cd "$(dirname "$0")" || exit 1; source ../common.sh
R=${1:?round number (1,2,...)}; NC=${2:-6}; N=${3:-1000}; G0=$((300000+100000*(R-1)))
export DP_NEWRULE="$PWD/weights/round$((R-1)).txt"; [ -f "$DP_NEWRULE" ] || { echo "missing $DP_NEWRULE"; exit 1; }
dp_build dagger dagger.cpp
OUT=results/dagger_r$R.txt; touch $OUT
python3 - "$N" "$G0" "$OUT" > results/daggerjobs_r$R.txt <<'PY'
import sys
n=int(sys.argv[1]); g0=int(sys.argv[2]); done={l.split()[1] for l in open(sys.argv[3]) if l.startswith('G ')}
for g in range(g0,g0+n):
    if str(g) not in done: print(g)
PY
echo "round $R: $(wc -l < results/daggerjobs_r$R.txt) games on $NC workers, learner = $DP_NEWRULE"
cat results/daggerjobs_r$R.txt | xargs -r -P "$NC" -n 1 sh -c 'bin/dagger $0 >> '$OUT
python3 - "$OUT" <<'PY'
import sys
D=A=G=0; sc=0
for l in open(sys.argv[1]):
    p=l.split()
    if p[0]=='D': D+=1
    elif p[0]=='A': A+=1
    elif p[0]=='G': G+=1; sc+=int(p[3])
print(f"{G} games, {D} disagreements and {A} agreements at 8-18 empties ({100*D/max(D+A,1):.0f}% disagree); learner mean score {sc/max(G,1):.2f}")
PY
