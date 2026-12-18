#!/bin/bash
# Plays the old rules and the fitted middle-game rule (weights in newrule_weights.txt) on the same fresh sequences, and reports the paired difference.
# Usage:  bash run_newrule.sh [workers] [games] [first game id] [weights file]     (defaults 6, 500000, 200000, weights/round0.txt).    Fast: about 15 000 games per second per worker.
# Shared pool of 10 000-game chunks; resumable (finished chunks are skipped).   The weights were fitted on games 100000-100999 (experiment 10), so these are fresh.
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; N=${2:-500000}; G0=${3:-200000}; WF=${4:-weights/round0.txt}; CH=10000
dp_build newrule newrule.cpp
export DP_NEWRULE="$PWD/$WF"
bin/newrule test "${WF%.txt}.testpos"        # the C++ port must agree with the Python fit (expect 0 differ)
TAG=$(basename "$WF" .txt); mkdir -p results/play_$TAG
python3 - "$N" "$G0" "$CH" "$TAG" > results/playjobs.txt <<'PY'
import sys,os
n=int(sys.argv[1]); g0=int(sys.argv[2]); ch=int(sys.argv[3]); tag=sys.argv[4]
for a in range(g0,g0+n,ch):
    if not os.path.exists(f'results/play_{tag}/chunk_{a}.txt'): print(a,min(a+ch,g0+n))
PY
echo "$(wc -l < results/playjobs.txt) chunks on $NC workers"
cat results/playjobs.txt | xargs -r -P "$NC" -L 1 sh -c 'bin/newrule play $0 $1 > results/play_'$TAG'/chunk_$0.tmp && mv results/play_'$TAG'/chunk_$0.tmp results/play_'$TAG'/chunk_$0.txt'
python3 newrule_sum.py "results/play_$TAG"
