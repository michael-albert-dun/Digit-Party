#!/bin/bash
g=$1; [ "$(date +%s)" -ge "$DEADLINE" ] && exit 0
cd "$(dirname "$0")/.."
grep -q "^$g " results/pool_new.txt 2>/dev/null || DP_NEWRULE="$R2_W" bin/adv4 $g $((g+1)) 1 >> results/pool_new.txt
grep -q "^$g " results/pool_old.txt 2>/dev/null || bin/adv3 $g $((g+1)) 1 >> results/pool_old.txt
