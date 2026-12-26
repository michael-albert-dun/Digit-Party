#!/bin/bash
# Exact solution of the 'survival' game on small boards (see grid.cpp).  Usage:  bash run_grid.sh N Dmin Dmax [log2 of table size = 27 (2 GB)]
#   3x3 board, all D: seconds.   4x4: D=4 takes 5 s (787,000 states); larger D needs far more states - try  bash run_grid.sh 4 5 5 27  and watch the 'million states stored' lines (the table stops growing when 75% full: still exact, slower).
cd "$(dirname "$0")" || exit 1
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin; if [ ! -x bin/grid ] || [ grid.cpp -nt bin/grid ]; then ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -o bin/grid grid.cpp || exit 1; fi
GRID_LOG2=${4:-27} bin/grid "$1" "$2" "$3" | tee -a results_grid_$1x$1.txt
