#!/bin/bash
# Measures how much of the "price of unknown order" a strong online policy (rollout search + exact endgame) recovers over the rules, at 7..14 empties.
# Light on memory (no big exact solves), so many workers are fine.
# Usage:  caffeinate -i bash run_pol.sh [workers] [positions per size] [futures per position] [rollouts per move]   (defaults 6, 150, 200, 100)
# True shared pool, one position per job.  Resumable: (empties, position) pairs already in results/pol_out.txt are skipped.  Results: python3 gsum3.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; NP=${2:-150}; NF=${3:-200}; RR=${4:-100}
dp_build pol_gap pol_gap.cpp
touch results/pol_out.txt
python3 - "$NP" "$NF" "$RR" > results/poljobs.txt <<'PY'
import sys
NP=int(sys.argv[1]); NF=sys.argv[2]; RR=sys.argv[3]; done=set()
for l in open('results/pol_out.txt'):
    p=l.split()
    if len(p)==7: done.add((int(p[0]),int(p[1])))
for e in range(14,6,-1):
    for g in range(NP):
        if (e,g) not in done: print(e,g,g+1,NF,RR)
PY
echo "$(wc -l < results/poljobs.txt) jobs on $NC workers"
cat results/poljobs.txt | xargs -r -P "$NC" -L 1 sh -c 'bin/pol_gap $0 $1 $2 $3 $4 >> results/pol_out.txt'
python3 gsum3.py
