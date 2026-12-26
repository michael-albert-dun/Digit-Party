#!/bin/bash
# Autopsy of the logged hindsight-greedy games (results/hind_moves.txt, made by run_hindsight.sh).
# Usage:  bash run_autopsy.sh [E=8] [workers=3] [first id=3000] [last id=3399]
#   1. replays every game and writes results/autopsy_hind.tsv (hindsight chance H and board features after every move; about 15 s), then python3 autopsy_sum.py prints the summary
#   2. for the position with E empties (after 25-E moves), computes the EXACT success probability under optimal online play for each game still alive, plus features -> results/autopsy_exact_E<E>.tsv  (E=7: 0.2 s per game, E=8: 1.3 s, E=9: 5 s, E=10: about 70 s)
cd "$(dirname "$0")" || exit 1
E=${1:-8}; NC=${2:-3}; LO=${3:-3000}; HI=${4:-3399}
LOG=${LOG:-results/hind_moves.txt}; AT=${AT:-}   # LOG=another game log, AT=tag for the output files (e.g. AT=_c05)
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results
for p in autopsy autopsy_exact; do
  if [ ! -x bin/$p ] || [ $p.cpp -nt bin/$p ] || [ survival_exact.cpp -nt bin/$p ] || [ hindsight.h -nt bin/$p ]; then echo "compiling $p.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -I../src -o bin/$p $p.cpp || exit 1; fi
done
bin/autopsy $LOG $LO $HI 1000 > results/autopsy_hind$AT.tsv && python3 autopsy_sum.py results/autopsy_hind$AT.tsv
echo; echo "exact positions with $E empties ($NC workers) ..."
span=$(( (HI - LO + 1 + NC - 1) / NC ))
for k in $(seq 0 $((NC-1))); do a=$((LO + k*span)); b=$((a + span - 1)); [ $b -gt $HI ] && b=$HI; ( bin/autopsy_exact $LOG $a $b $E > results/autopsy_exact_E${E}${AT}_$k.tsv ) & done
wait; cat results/autopsy_exact_E${E}${AT}_?.tsv > results/autopsy_exact_E$E$AT.tsv; wc -l results/autopsy_exact_E$E$AT.tsv
