#!/bin/bash
# Exact solution of the adversarial colouring game (see adv.cpp).  Usage:  bash run_adv.sh N pool objective [log2 of table size = 27 (24 bytes per entry: 3.2 GB)]
#   objective: A (expected score) or B (win probability, ties as tie-break) or AB (both, one after the other, each with its own table).
#   e.g.  bash adversarial/run_adv.sh 3 3,3,2,1 AB 20        (3x3: seconds)
#         bash adversarial/run_adv.sh 4 3,3,3,3,2,2 A 27     (4x4 target: watch the 'million states stored' lines; run A and B in two terminals if there is enough memory)
#   The table stops growing at 75% full (still exact, slower).  Opening analysis is printed after the root line.  Results are appended to results_adv_<N>x<N>.txt
cd "$(dirname "$0")" || exit 1
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin; if [ ! -x bin/adv ] || [ adv.cpp -nt bin/adv ]; then ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -o bin/adv adv.cpp || exit 1; fi
ADV_OPEN=1 ADV_LOG2=${4:-27} bin/adv "$1" "$2" "${3:-AB}" | tee -a results_adv_$1x$1.txt
