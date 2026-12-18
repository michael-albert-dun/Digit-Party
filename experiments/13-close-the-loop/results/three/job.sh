#!/bin/bash
g=$1; [ "$(date +%s)" -ge "$DEADLINE" ] && exit 0
cd "$(dirname "$0")/../.."
run() { tag=$1; shift; grep -q "^$g " results/three/pool_$tag.txt 2>/dev/null || "$@" >> results/three/pool_$tag.txt; }
[ "$FINAL" != none ] && [ "$FINAL" != round2 ] && DP_NEWRULE="$FINAL_W" run final bin/adv4 $g $((g+1)) 1
DP_NEWRULE="$R2_W" run round2 bin/adv4 $g $((g+1)) 1
run old bin/adv3 $g $((g+1)) 1
