#!/bin/bash
# Step 3: the full advisor with the fitted rule (../11-better-rule/weights/<name>.txt) as its rollout continuation, on the SAME game ids as the old advisor in
# ../02-score-distribution/results/dist_all.csv, so the comparison is paired.
# Usage:  caffeinate -i bash run_adv4.sh [workers] [number of games] [weights name]       (defaults 6, 2000, round2).   Games used: ids 2000 .. 2000+N-1.
# About 20-35 s per game per worker.  Shared pool, one game per job, resumable (extend by raising N).   Running summary: python3 adv4_sum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; N=${2:-2000}; WN=${3:-round2}; mkdir -p results/parts
export DP_NEWRULE="$PWD/../11-better-rule/weights/$WN.txt"; [ -f "$DP_NEWRULE" ] || { echo "missing $DP_NEWRULE"; exit 1; }
dp_build adv4 adv4.cpp
OUT=results/parts/pool_$WN.txt; touch $OUT
python3 - "$N" "$OUT" > results/adv4jobs.txt <<'PY'
import sys
n=int(sys.argv[1]); done=set()
for l in open(sys.argv[2]):
    p=l.split()
    if len(p)==4: done.add(int(p[0]))
for g in range(2000,2000+n):
    if g not in done: print(g)
PY
echo "$(wc -l < results/adv4jobs.txt) games on $NC workers, weights $WN"
cat results/adv4jobs.txt | xargs -r -P "$NC" -n 1 sh -c 'bin/adv4 $0 $(($0+1)) 1 >> '$OUT
python3 adv4_sum.py "$WN"
