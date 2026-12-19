#!/bin/bash
# Exact regret of the advisor (and of the fitted rule and the old rules) at 8 and 9 empties.
# For each position (before the move; taken from experiment 10's advisor games) computes the exact optimal Q of every cell (Vopt) and the regret of
# (a) the current advisor (searchMove, round2 rule), (b) the fitted rule alone, (c) the old rules alone.  Regret = exact best Q - exact Q of the choice.
# Usage:  caffeinate -i bash run_exact.sh [workers=3] [max empties=9]   (use 8 to skip the 9-empty positions, which need >2.4 GB each)      Shared pool, one position per job, resumable.  Summary: python3 exact_sum.py
# Cost: roughly 1-2 min per 8-empty position and 10-20 min per 9-empty position per worker (memory a few GB at 9 empties - keep workers modest on an 8 GB machine).
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-3}; EMAX=${2:-9}; export DP_NEWRULE="$PWD/../11-better-rule/weights/round2.txt"
[ -f results/positions.txt ] || python3 make_positions.py 400 40
dp_build adv7 adv7.cpp -DMEMO_MINE=${MEMO_MINE:-3}   # do not cache positions with <3 empties: about half the memory for ~13% more time
touch results/out.txt
python3 - "$EMAX" > results/exactjobs.txt <<'PY'
import sys
emax=int(sys.argv[1])
done=set(int(l.split()[0]) for l in open("results/out.txt") if l.strip())
for l in open("results/positions.txt"):
    p=l.split(); i=int(p[0])
    if i not in done and int(p[1])<=emax: print(i)
PY
echo "$(wc -l < results/exactjobs.txt) positions on $NC workers"
cat > results/job.sh <<JOB
#!/bin/sh
bin/adv7 results/positions.txt \$1 >> results/out.txt
JOB
cat results/exactjobs.txt | xargs -r -P "$NC" -n 1 sh results/job.sh
python3 exact_sum.py
