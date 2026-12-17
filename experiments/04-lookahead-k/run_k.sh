#!/bin/bash
# Lookahead experiment: plays games with k digits visible (k = 2,3,4,5,6,8,10) on the same digit sequences.
# Usage:  caffeinate -i bash run_k.sh [cores] [games]      (defaults 8 and 300)
# Resumable: only (k, game) pairs not already in results/kout.txt are run.  Progress: python3 ksum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-8}; NG=${2:-300}
dp_build kgame kgame.cpp
touch results/kout.txt
python3 - "$NG" > results/kjobs.txt <<'PY'
import sys
NG=int(sys.argv[1]); done=set()
for l in open('results/kout.txt'):
    p=l.split()
    if len(p)==3: done.add((int(p[0]),int(p[1])))
for g in range(NG):
    for k in (2,3,4,5,6,8,10):
        if (k,g) not in done: print(k,g)
PY
echo "$(wc -l < results/kjobs.txt) games-by-k jobs on $NC cores"
cat results/kjobs.txt | xargs -r -P "$NC" -L 1 sh -c 'bin/kgame $0 $1 $(( $1 + 1 )) >> results/kout.txt'
python3 ksum.py
