#!/bin/bash
# For the games in replay_groups.csv (worst / best / a middle sample of advisor-vs-rules results), replays the advisor and the rules side by side
# up to the first move where they differ and evaluates that decision with 4000 paired rollouts (exact at 7 or fewer empties).
# Usage:  caffeinate -i bash run_replay.sh [workers] [max games]       (defaults 6, all 663)
# True shared pool, one game per job.  Resumable: games already in results/replay_out.txt are skipped.   Results: python3 replay_sum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; LIM=${2:-100000}
dp_build replay replay.cpp
touch results/replay_out.txt
python3 - "$LIM" > results/replayjobs.txt <<'PY'
import sys
lim=int(sys.argv[1]); done={l.split()[0] for l in open('results/replay_out.txt') if l.strip()}
n=0
for l in list(open('replay_groups.csv'))[1:]:
    g=l.split(',')[0]
    if g not in done and n<lim: print(g); n+=1
PY
echo "$(wc -l < results/replayjobs.txt) games on $NC workers"
cat results/replayjobs.txt | xargs -r -P "$NC" -n 1 sh -c 'bin/replay $0 >> results/replay_out.txt'
python3 replay_sum.py
