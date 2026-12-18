#!/bin/bash
# Paired three-way test of full advisors on the same game ids:  old advisor (old-rule rollouts, adv3)  vs  advisor with rule round2  vs  advisor with rule FINAL (adv4).
# Ids start at 2000 (old and round2 results for 2000-3999 already exist in experiments 02 and 12 and are reused) and go up; any prefix of ids is a valid paired sample.
# Usage:  caffeinate -i bash run_threeway.sh [workers] [number of ids] [final weights name or 'none'] [hours limit]     (defaults 6, 4000, loop4, 10)
# No new game is started after the hours limit.  Resumable.  Summary: python3 threeway_sum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; NID=${2:-4000}; FINAL=${3:-loop4}; HRS=${4:-10}
W11="$DP_ROOT/experiments/11-better-rule/weights"; E02="$DP_ROOT/experiments/02-score-distribution"; E12="$DP_ROOT/experiments/12-advisor-with-fitted-rule"
dp_build adv3 ../02-score-distribution/adv3.cpp
dp_build adv4 ../12-advisor-with-fitted-rule/adv4.cpp
mkdir -p results/three
# seed the pools with what already exists
[ -f results/three/pool_old.txt ] || python3 - "$E02/results/dist_all.csv" > results/three/pool_old.txt <<'PY'
import csv,sys
for r in csv.DictReader(open(sys.argv[1])):
    if int(r['game'])>=2000: print(int(r['game']),int(float(r['naive_opt'])),int(float(r['rules_score'])),int(float(r['advisor_score'])))
PY
[ -f results/three/pool_round2.txt ] || { [ -f "$E12/results/parts/pool_round2.txt" ] && cp "$E12/results/parts/pool_round2.txt" results/three/pool_round2.txt; touch results/three/pool_round2.txt; }
touch results/three/pool_final.txt results/three/pool_old.txt
echo "$FINAL" > results/three/final_name.txt
export DEADLINE=$(( $(date +%s) + HRS*3600 )) FINAL_W="$W11/$FINAL.txt" R2_W="$W11/round2.txt"
cat > results/three/job.sh <<'JOB'
#!/bin/bash
g=$1; [ "$(date +%s)" -ge "$DEADLINE" ] && exit 0
cd "$(dirname "$0")/../.."
run() { tag=$1; shift; grep -q "^$g " results/three/pool_$tag.txt 2>/dev/null || "$@" >> results/three/pool_$tag.txt; }
[ "$FINAL" != none ] && [ "$FINAL" != round2 ] && DP_NEWRULE="$FINAL_W" run final bin/adv4 $g $((g+1)) 1
DP_NEWRULE="$R2_W" run round2 bin/adv4 $g $((g+1)) 1
run old bin/adv3 $g $((g+1)) 1
JOB
chmod +x results/three/job.sh; export FINAL
seq 2000 $((2000+NID-1)) | xargs -r -P "$NC" -n 1 results/three/job.sh
python3 threeway_sum.py
