#!/bin/bash
# Follow-up to run_nested.sh: re-run only the positions where level 2 preferred a different cell, with a much larger CHOOSING sample (FA), so the
# choice is no longer dominated by noise.  Results in results/out_big.txt; summary: python3 nested_sum.py results/out_big.txt
# Usage:  caffeinate -i bash run_followup.sh [workers=3] [FA=3000] [FB=1000] [NF1=162]      (resumable; ~2-3 min per position at the defaults)
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-3}; FA=${2:-3000}; FB=${3:-1000}; NF1=${4:-162}
export DP_NEWRULE="$PWD/../11-better-rule/weights/round2.txt"
dp_build adv6 adv6.cpp
touch results/out_big.txt
python3 - > results/followjobs.txt <<'PY'
import re
done=set(int(l.split()[0]) for l in open("results/out_big.txt") if l.strip())
for l in open("results/out.txt"):
    m=re.match(r"(\d+) e=\d+ std=(\d+) chosen=(\d+)",l)
    if m and m[2]!=m[3] and int(m[1]) not in done: print(m[1])
PY
echo "$(wc -l < results/followjobs.txt) positions on $NC workers (FA=$FA FB=$FB)"
cat > results/jobf.sh <<JOB
#!/bin/sh
bin/adv6 results/positions.txt \$1 $FA $FB $NF1 >> results/out_big.txt
JOB
cat results/followjobs.txt | xargs -r -P "$NC" -n 1 sh results/jobf.sh
python3 nested_sum.py results/out_big.txt
