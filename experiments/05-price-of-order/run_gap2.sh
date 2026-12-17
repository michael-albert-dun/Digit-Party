#!/bin/bash
# Extends the price-of-unknown-order experiment to 8 and 9 empty cells (uses the lean exact solver).
# Usage:  caffeinate -i bash run_gap2.sh [workers] [positions at 8 empties] [positions at 9 empties] [futures]    (defaults 2, 200, 100, 300)
# Memory: a 9-cell solve peaks around 1.2 GB per worker, so keep workers at 2 on an 8 GB Mac (5 workers swapped badly).
# True shared pool, one position per job.  Resumable: positions already in results/gap_out.txt are skipped.  Results: python3 gsum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-2}; N8=${2:-200}; N9=${3:-100}; NF=${4:-300}
dp_build gap2 gap2.cpp
touch results/gap_out.txt
python3 - "$N8" "$N9" "$NF" > results/gapjobs2.txt <<'PY'
import sys
N8=int(sys.argv[1]); N9=int(sys.argv[2]); NF=int(sys.argv[3]); done=set()
for l in open('results/gap_out.txt'):
    p=l.split()
    if len(p)==8: done.add((int(p[0]),int(p[1])))
for e,n in ((9,N9),(8,N8)):      # slowest first
    for g in range(n):
        if (e,g) not in done: print(e,g,g+1,NF)
PY
echo "$(wc -l < results/gapjobs2.txt) positions on $NC workers"
cat results/gapjobs2.txt | xargs -r -P "$NC" -L 1 sh -c 'bin/gap2 $0 $1 $2 $3 >> results/gap_out.txt'
python3 gsum.py
