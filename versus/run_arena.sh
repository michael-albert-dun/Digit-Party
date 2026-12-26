#!/bin/bash
# Usage: bash run_arena.sh A B NGAMES [WORKERS=cores] [BLOCK=50] [EXACT_E=7]
# Plays NGAMES digit sequences, each twice (seats swapped), as a shared job pool: every worker claims the next
# unclaimed block of BLOCK sequences, so a slow block never holds up the others. Resumable: rerun the same command.
# Results: results/arena_<A>_<B>[_e<EXACT_E>]/ ; summary with: python3 summarize.py <that folder>
# Use caffeinate on a Mac:  caffeinate -i bash run_arena.sh exact paranoid 2000 8 50 8
set -e
cd "$(dirname "$0")"
A=$1; B=$2; N=$3
W=${4:-$(getconf _NPROCESSORS_ONLN)}; BLOCK=${5:-50}; E=${6:-7}
CXX=${CXX:-$(command -v clang++ || command -v g++)}
mkdir -p bin results
$CXX -O2 -std=c++17 -o bin/arena arena.cpp
export DP_PARAMS=$PWD/../params/p1.txt
OUT=results/arena_${A}_${B}
if [ "$A" = exact ] || [ "$B" = exact ]; then OUT=${OUT}_e$E; fi
mkdir -p "$OUT"
# a claim without a result belongs to a stopped worker: release it
for c in "$OUT"/claim_*; do [ -d "$c" ] || continue; b=${c##*claim_}; [ -f "$OUT/$b.txt" ] || rmdir "$c"; done
for i in $(seq 1 "$W"); do bin/arena "$A" "$B" "$N" "$BLOCK" "$OUT" "$E" & done
wait
python3 summarize.py "$OUT"
