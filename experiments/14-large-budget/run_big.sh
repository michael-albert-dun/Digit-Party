#!/bin/bash
# Large-budget test: does 10x the search budget (up to 200,000 paired futures per move instead of 20,000) improve the advisor?
# Same advisor as experiment 12 (fitted round2 rule as rollout continuation); only the per-move budget changes.  Whole games on the SAME ids as
# ../12-advisor-with-fitted-rule/results/parts/pool_round2.txt (standard-budget advisor, ids 2000-3999), so the comparison is paired.
# Every move at 8+ empties also computes the standard-budget choice; each disagreement is logged with the board (results/disagree_big.txt).
# Usage:  caffeinate -i bash run_big.sh [workers=3] [number of games=1000] [budget multiplier=10] [stop after hours=0 (0 = no limit)]
# About 5 min per game per worker at 10x.  Shared pool (next id goes to whichever worker is free), one game per job, resumable: rerun to continue.
# Games are done in id order, so stopping at any time leaves a clean paired sample.  The worker count is an argument: raise it later by stopping and rerunning.
# Progress: python3 big_sum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-3}; N=${2:-1000}; MULT=${3:-10}; HRS=${4:-0}; mkdir -p results
export DP_NEWRULE="$PWD/../11-better-rule/weights/round2.txt" DP_MULT=$MULT DP_LOG="$PWD/results/disagree_big.txt"
dp_build adv5 adv5.cpp
OUT=results/pool_big$MULT.txt; touch $OUT
python3 - "$N" "$OUT" > results/bigjobs.txt <<'PY'
import sys
n=int(sys.argv[1]); done=set()
for l in open(sys.argv[2]):
    p=l.split()
    if len(p)==4: done.add(int(p[0]))
for g in range(2000,2000+n):
    if g not in done: print(g)
PY
DEADLINE=0; [ "$HRS" != "0" ] && DEADLINE=$(python3 -c "import time;print(int(time.time()+$HRS*3600))")
echo "$(wc -l < results/bigjobs.txt) games to do on $NC workers, budget x$MULT, deadline $DEADLINE"
cat > results/job.sh <<JOB
#!/bin/sh
[ "$DEADLINE" != "0" ] && [ \$(date +%s) -gt $DEADLINE ] && exit 0
bin/adv5 \$1 \$((\$1+1)) 1 2>> results/err_big.txt >> $OUT
JOB
cat results/bigjobs.txt | xargs -r -P "$NC" -n 1 sh results/job.sh
python3 big_sum.py $MULT
