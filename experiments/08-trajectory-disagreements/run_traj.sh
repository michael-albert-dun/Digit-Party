#!/bin/bash
# Plays the full advisor on the games in traj_games.txt (400 random games).  At every move where the rules would choose a different cell on the
# same board, evaluates "advisor cell minus rules cell" with 4000 paired rollouts (exact at 7 or fewer empties).
# Usage:  caffeinate -i bash run_traj.sh [workers] [max games]       (defaults 6, all 400).    About 30 s per game.
# True shared pool, one game per job; resumable (games already in results/traj_out.txt are skipped).   Results: python3 traj_sum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; LIM=${2:-100000}
dp_build traj traj.cpp
touch results/traj_out.txt
python3 - "$LIM" > results/trajjobs.txt <<'PY'
import sys
lim=int(sys.argv[1]); done={l.split()[1] for l in open('results/traj_out.txt') if l.startswith('G ')}
n=0
for l in open('traj_games.txt'):
    g=l.strip()
    if g and g not in done and n<lim: print(g); n+=1
PY
echo "$(wc -l < results/trajjobs.txt) games on $NC workers"
cat results/trajjobs.txt | xargs -r -P "$NC" -n 1 sh -c 'bin/traj $0 >> results/traj_out.txt'
python3 traj_sum.py
