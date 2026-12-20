#!/bin/bash
# Fresh full-game test of the current C++ advisor against the old one on game ids never used before (10000 up), paired.
#   old advisor  = adv3 (rollouts continued with the old rule)       current advisor = adv4 with the fitted round2 rule (as in the GUI).
# Both print "id naive rulesScore advisorScore" (naive from the exact table).  Ids are done in order, so any prefix is a valid paired sample.
# Usage:  caffeinate -i bash run_fresh.sh [workers=6] [number of ids=5000] [hours limit=24] [first id=10000]
# ~35 s per advisor game per worker, so ~70 s per id per worker.  Shared pool, resumable; no new id is started after the hours limit.  Summary: python3 fresh_sum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-6}; NID=${2:-5000}; HRS=${3:-24}; FIRST=${4:-10000}
dp_build adv3 ../02-score-distribution/adv3.cpp
dp_build adv4 ../12-advisor-with-fitted-rule/adv4.cpp
mkdir -p results; touch results/pool_old.txt results/pool_new.txt
export DEADLINE=$(( $(date +%s) + HRS*3600 )) R2_W="$DP_ROOT/experiments/11-better-rule/weights/round2.txt"
cat > results/job.sh <<'JOB'
#!/bin/bash
g=$1; [ "$(date +%s)" -ge "$DEADLINE" ] && exit 0
cd "$(dirname "$0")/.."
grep -q "^$g " results/pool_new.txt 2>/dev/null || DP_NEWRULE="$R2_W" bin/adv4 $g $((g+1)) 1 >> results/pool_new.txt
grep -q "^$g " results/pool_old.txt 2>/dev/null || bin/adv3 $g $((g+1)) 1 >> results/pool_old.txt
JOB
chmod +x results/job.sh
# progress report to this terminal every 100 completed (paired) game ids
( last=0; while true; do sleep 60; n=$(python3 fresh_sum.py count 2>/dev/null); [ -n "$n" ] && [ "$n" -ge $((last+100)) ] && { last=$((n/100*100)); echo "[$(date +%H:%M)] progress:"; python3 fresh_sum.py brief; }; done ) &
MON=$!; trap 'kill $MON 2>/dev/null' EXIT
seq "$FIRST" $((FIRST+NID-1)) | xargs -r -P "$NC" -n 1 results/job.sh
kill $MON 2>/dev/null
python3 fresh_sum.py
