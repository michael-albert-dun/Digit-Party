#!/bin/bash
# Is the price of unknown order the same on advisor-built boards as on rule-built boards?  Exact, paired by digit sequence.
# Usage:  caffeinate -i bash run_gap3.sh [workers for 7-8 empties] [positions at 7] [positions at 8] [positions at 9] [futures] [workers for 9 empties]
#         (defaults 4, 150, 80, 20, 300, 2)
# Stage 1 does 7 and 8 empties (light on memory); stage 2 does 9 empties (about 1 GB per worker, roughly 10 min per position).
# True shared pool, one position per job; resumable (positions already in results/gap3_out.txt are skipped).   Results: python3 gsum4.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-4}; N7=${2:-150}; N8=${3:-80}; N9=${4:-20}; NF=${5:-300}; NC9=${6:-2}
dp_build gap3 gap3.cpp
touch results/gap3_out.txt
mkjobs() { python3 - "$NF" "$@" <<'PY'
import sys
NF=sys.argv[1]; spec=[(int(a.split(':')[0]),int(a.split(':')[1])) for a in sys.argv[2:]]
done=set()
for l in open('results/gap3_out.txt'):
    p=l.split()
    if len(p)==8: done.add((int(p[0]),int(p[1])))
for e,n in spec:
    for g in range(n):
        if (e,g) not in done: print(e,g,g+1,NF)
PY
}
mkjobs 8:$N8 7:$N7 > results/gap3jobs1.txt; echo "stage 1: $(wc -l < results/gap3jobs1.txt) positions (7-8 empties) on $NC workers"
cat results/gap3jobs1.txt | xargs -r -P "$NC" -L 1 sh -c 'bin/gap3 $0 $1 $2 $3 >> results/gap3_out.txt'
mkjobs 9:$N9 > results/gap3jobs2.txt; echo "stage 2: $(wc -l < results/gap3jobs2.txt) positions (9 empties) on $NC9 workers"
cat results/gap3jobs2.txt | xargs -r -P "$NC9" -L 1 sh -c 'bin/gap3 $0 $1 $2 $3 >> results/gap3_out.txt'
python3 gsum4.py
