#!/bin/bash
# Whole overnight job:  (A) close the loop for a few cycles, then (B) the big paired advisor test.
# Usage:  caffeinate -i bash run_overnight.sh [workers] [hours limit for part B]      (defaults 6, 7; part A takes about 2 h first)
# Part A: run_loop.sh 4 cycles x 3000 games (about 2 hours).  If the best loop rule beats round2 by more than 0.03 points/game in the rules-vs-rules test, it is
# the "final" rule for part B; otherwise the loop has converged and part B just extends the round2-vs-old-advisor comparison (final = none).
# Part B: run_threeway.sh on ids 2000.. (see that script).  Everything is resumable: rerun the same command to continue.   Log: results/overnight.log
cd "$(dirname "$0")" || exit 1
NC=${1:-6}; HRS=${2:-7}
{ echo "start $(date)"; bash run_loop.sh 4 3000 "$NC" 500000
  FINAL=$(python3 - <<'PY'
import re
best=None
for l in open('results/loop_summary.txt'):
    m=re.match(r'(loop\d+): gain over the old rules ([+-][\d.]+)',l)
    if m and (best is None or float(m.group(2))>best[1]): best=(m.group(1),float(m.group(2)))
print(best[0] if best and best[1]>0.657+0.03 else 'none')
PY
)
  echo "part A done $(date); final rule for part B: $FINAL"
  bash run_threeway.sh "$NC" 4000 "$FINAL" "$HRS"
  echo "end $(date)"; } 2>&1 | tee -a results/overnight.log
