#!/bin/bash
# Collects full-advisor scores (plus the best rule-only policy, same games) together with each game's naive optimum.
# Usage:  caffeinate -i bash run_dist.sh [workers] [total new games]     (defaults 6, 2000)
# ~20 s per game per core.  New games use ids 2000..2000+total-1 (the earlier 1303 games, ids 0..1999, live in ../01-advisor-vs-rules/results).
# True shared pool: one game per job.  Resumable: games already in results/parts/ are skipped (so the worker count may change).
# Results: python3 dist.py     (prints the distribution; writes results/dist_all.csv)
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; TOT=${2:-2000}; END=$((2000+TOT)); mkdir -p results/parts
dp_build adv3 adv3.cpp
python3 - "$END" > results/distjobs.txt <<'PY'
import sys,glob
end=int(sys.argv[1]); done=set()
for f in glob.glob('results/parts/*.txt'):
    for l in open(f):
        p=l.split()
        if len(p)==4: done.add(int(p[0]))
for g in range(2000,end):
    if g not in done: print(g)
PY
echo "$(wc -l < results/distjobs.txt) games on $NC workers"
cat results/distjobs.txt | xargs -r -P "$NC" -n 1 sh -c 'bin/adv3 $0 $(($0+1)) 1 >> results/parts/pool.txt'
python3 dist.py
