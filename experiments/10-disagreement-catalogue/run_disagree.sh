#!/bin/bash
# Plays the full advisor on N fresh games and logs EVERY decision with the board: where the rules would choose a different cell ("D" lines) the advisor's
# cell is evaluated against the rules' cell with 4000 paired rollouts (exact at <= 7 empties); where they agree ("A" lines) it is just logged, as a control.
# Usage:  caffeinate -i bash run_disagree.sh [workers] [number of games] [first game id]      (defaults 6, 1000, 100000).   About 30-50 s per game per worker.
# True shared pool, one game per job; resumable (games already finished in results/disagree_out.txt are skipped; raise the game count to extend the run).
# Results: python3 disagree_sum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; N=${2:-1000}; G0=${3:-100000}
dp_build disagree disagree.cpp
touch results/disagree_out.txt
python3 - "$N" "$G0" > results/disagreejobs.txt <<'PY'
import sys
n=int(sys.argv[1]); g0=int(sys.argv[2]); done={l.split()[1] for l in open('results/disagree_out.txt') if l.startswith('G ')}
for g in range(g0,g0+n):
    if str(g) not in done: print(g)
PY
echo "$(wc -l < results/disagreejobs.txt) games on $NC workers"
cat results/disagreejobs.txt | xargs -r -P "$NC" -n 1 sh -c 'bin/disagree $0 >> results/disagree_out.txt'
python3 disagree_sum.py
