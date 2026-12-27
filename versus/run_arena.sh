#!/bin/bash
# Usage: bash run_arena.sh A B NGAMES [WORKERS=cores] [BLOCK=10] [EXACT_E=7]
# Plays NGAMES digit sequences, each twice (seats swapped), as a shared job pool: every worker claims the next
# unclaimed block of BLOCK sequences, so a slow block never holds up the others. Resumable: rerun the same command.
# Progress: cat results/arena_*/*.tmp results/arena_*/*.txt | wc -l   (sequences finished; each is played twice)
# Results: results/arena_<A>_<B>[_e<EXACT_E>]/ ; summary with: python3 summarize.py <that folder>
# Rollout player: ROLLOUT_N=100 ROLLOUT_E=6 bash run_arena.sh rollout paranoid 400 4 10  (output folder gets _n<N>_e<E>)
# Depth-limited expectimax: DEEP_D=3 DEEP_E=6 bash run_arena.sh deep paranoid 400 4 10  (folder gets _d<D>_e<E>)
# Use caffeinate on a Mac:  caffeinate -i bash run_arena.sh exact paranoid 2000 8 50 8
set -e
cd "$(dirname "$0")"
A=$1; B=$2; N=$3
W=${4:-$(getconf _NPROCESSORS_ONLN)}; BLOCK=${5:-10}; E=${6:-7}
# On a Mac the SDK paths must be passed explicitly (same as anti-player/small-board/run_grid.sh)
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results
if [ ! -x bin/arena ] || [ arena.cpp -nt bin/arena ] || [ vs.cpp -nt bin/arena ] || [ solo_policy.h -nt bin/arena ]; then
  ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -o bin/arena arena.cpp || exit 1
fi
export DP_PARAMS=$PWD/../params/p1.txt
OUT=results/arena_${A}_${B}
if [ "$A" = exact ] || [ "$B" = exact ]; then OUT=${OUT}_e$E; fi
if [ "$A" = rollout ] || [ "$B" = rollout ]; then OUT=${OUT}_n${ROLLOUT_N:-100}_e${ROLLOUT_E:-6}; fi
if [ "$A" = deep ] || [ "$B" = deep ]; then OUT=${OUT}_d${DEEP_D:-3}_e${DEEP_E:-6}; fi
mkdir -p "$OUT"
# a claim without a result belongs to a stopped worker: release it
for c in "$OUT"/claim_*; do [ -d "$c" ] || continue; b=${c##*claim_}; [ -f "$OUT/$b.txt" ] || rmdir "$c"; done
for i in $(seq 1 "$W"); do bin/arena "$A" "$B" "$N" "$BLOCK" "$OUT" "$E" & done
wait
python3 summarize.py "$OUT"
