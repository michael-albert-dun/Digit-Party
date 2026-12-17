#!/bin/bash
# Price-of-not-knowing-the-order experiment (2 to 7 empty cells), original (memory-hungry) exact solver.
# Usage:  caffeinate -i bash run_gap.sh [cores] [positions per size] [futures per position]    (defaults 8, 200, 300)
# Resumable: positions already in results/gap_out.txt are skipped. Progress/results: python3 gsum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-8}; NP=${2:-200}; NF=${3:-300}
dp_build gap gap.cpp
touch results/gap_out.txt
python3 - "$NP" "$NF" > results/gapjobs.txt <<'PY'
import sys
NP=int(sys.argv[1]); NF=int(sys.argv[2]); done=set()
for l in open('results/gap_out.txt'):
    p=l.split()
    if len(p)==8: done.add((int(p[0]),int(p[1])))
for e in (7,6,5,4,3,2):            # slowest first
    todo=[g for g in range(NP) if (e,g) not in done]
    step=2 if e==7 else 10
    for i in range(0,len(todo),step):
        ch=todo[i:i+step]
        if ch and ch[-1]-ch[0]==len(ch)-1: print(e,ch[0],ch[-1]+1,NF)
        else:
            for g in ch: print(e,g,g+1,NF)
PY
echo "$(wc -l < results/gapjobs.txt) jobs on $NC cores"
cat results/gapjobs.txt | xargs -r -P "$NC" -L 1 sh -c 'bin/gap $0 $1 $2 $3 >> results/gap_out.txt'
python3 gsum.py
