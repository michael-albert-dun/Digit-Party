#!/bin/bash
# Nested-continuation check: is the rule used as the rollout continuation what limits the advisor?
# For ~300 positions (60 each at 10..14 empties, from the advisor games of experiment 10) it compares the standard advisor's cell with the cell preferred when the
# futures are played out by a stronger "level-2" policy (a small paired-rollout search at every later move with >=8 empties; the fitted rule at <=7).
# Candidates: the standard choice plus the 2 best others.  Level-2 values on FA futures choose among them; an independent set of FB futures then measures
# (chosen - standard) under level-2 play (paired).  Mean of that over positions = value per move of upgrading the continuation, as seen by the stronger judge.
# Usage:  caffeinate -i bash run_nested.sh [workers=3] [FA=300] [FB=500] [NF1=162]     Shared pool, one position per job, resumable (rerun to continue).  Summary: python3 nested_sum.py
# Roughly 1-3 minutes per position per worker.
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-3}; FA=${2:-300}; FB=${3:-500}; NF1=${4:-162}; mkdir -p results
export DP_NEWRULE="$PWD/../11-better-rule/weights/round2.txt"
[ -f results/positions.txt ] || python3 make_positions.py 60
dp_build adv6 adv6.cpp
touch results/out.txt
python3 - > results/nestedjobs.txt <<'PY'
done=set(int(l.split()[0]) for l in open("results/out.txt") if l.strip())
for l in open("results/positions.txt"):
    i=int(l.split()[0])
    if i not in done: print(i)
PY
echo "$(wc -l < results/nestedjobs.txt) positions on $NC workers (FA=$FA FB=$FB NF1=$NF1)"
cat > results/job.sh <<JOB
#!/bin/sh
bin/adv6 results/positions.txt \$1 $FA $FB $NF1 >> results/out.txt
JOB
cat results/nestedjobs.txt | xargs -r -P "$NC" -n 1 sh results/job.sh
python3 nested_sum.py
