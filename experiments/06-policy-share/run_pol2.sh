#!/bin/bash
# Paired "price of unknown order" on rule-built vs advisor-built boards, at 7..14 empties, WITHOUT exact solves:
# price is estimated as  H - P  (hindsight minus the rollout-policy's value), the same on both boards, so the paired difference is meaningful
# even though H-P overstates the true price by the ~10% the policy fails to capture.  Calibrate against the exact results at 7-9 empties (gsum4.py).
# Usage:  caffeinate -i bash run_pol2.sh [workers] [positions per size] [futures per position] [rollouts per move] [min empties] [max empties]
#         (defaults 6, 100, 100, 100, 7, 14).  About 1 min per position at the defaults, mostly building the advisor board.
# True shared pool, one position per job; resumable ((empties, position) already in results/pol2_out.txt are skipped).  Results: python3 gsum5.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; NP=${2:-100}; NF=${3:-100}; RR=${4:-100}; EMIN=${5:-7}; EMAX=${6:-14}
dp_build pol_gap2 pol_gap2.cpp
touch results/pol2_out.txt
python3 - "$NP" "$NF" "$RR" "$EMIN" "$EMAX" > results/pol2jobs.txt <<'PY'
import sys
NP=int(sys.argv[1]); NF=sys.argv[2]; RR=sys.argv[3]; EMIN=int(sys.argv[4]); EMAX=int(sys.argv[5]); done=set()
for l in open('results/pol2_out.txt'):
    p=l.split()
    if len(p)==11: done.add((int(p[0]),int(p[1])))
for e in range(EMAX,EMIN-1,-1):
    for g in range(NP):
        if (e,g) not in done: print(e,g,g+1,NF,RR)
PY
echo "$(wc -l < results/pol2jobs.txt) jobs on $NC workers"
cat results/pol2jobs.txt | xargs -r -P "$NC" -L 1 sh -c 'bin/pol_gap2 $0 $1 $2 $3 $4 >> results/pol2_out.txt'
python3 gsum5.py
