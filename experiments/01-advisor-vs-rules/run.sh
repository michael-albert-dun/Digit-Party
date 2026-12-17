#!/bin/bash
# SUPERSEDED by 02-score-distribution (which also records the naive optimum).  Kept because it produced the first 1303 paired games.
# Resumable fixed-stripe runner: run.sh [workers].  Worker i plays games 122+i, 122+i+N, ... up to 1999; output in results/parts/part<i>.txt
# Keep the worker count the same when resuming.
cd "$(dirname "$0")" || exit 1; source ../common.sh
N=${1:-4}; mkdir -p results/parts
dp_build adv adv.cpp
for ((i=0;i<N;i++)); do
  f=results/parts/part$i.txt; touch $f
  last=$(awk 'NF==3{print $1}' $f | sort -n | tail -1)
  if [ -z "$last" ]; then start=$((122+i)); else start=$((last+N)); fi
  nohup bin/adv $start 2000 $N >> $f 2>/dev/null < /dev/null &
done
