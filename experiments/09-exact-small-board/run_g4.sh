#!/bin/bash
# Exact solve of the 4x4 board, digits 1-3: optimal online play (current + next digit visible) vs perfect foresight.
# Usage:  caffeinate -i bash run_g4.sh [look0: 0|1] [table slots] [board width W]      (defaults 0, 220000000, 4)
#   look0=1 also solves the "current digit only" version (+25% memory).   W=3 is a seconds-long self-test (use slots 100000);
#   for W=3 the answers must be 20.30646 (online), 20.07946 (current digit only) and 20.67673 (hindsight).
# Memory (W=4): about 3.5 GB (look0=0) or 4.4 GB (look0=1) for the table.  Close other big apps first; stop it if the Mac starts swapping.
# Not resumable (a single in-memory solve).  Progress goes to results/g4_progress.txt, the final answer to results/g4_out_W<W>.txt
cd "$(dirname "$0")" || exit 1; source ../common.sh
L=${1:-0}; S=${2:-220000000}; W=${3:-4}
dp_build g4_W${W}_L$L g4.cpp -DW=$W -DD=3 -DLOOK0=$L
echo "running (progress in results/g4_progress.txt)..."
bin/g4_W${W}_L$L "$S" > results/g4_out_W$W.txt 2> results/g4_progress.txt
cat results/g4_out_W$W.txt; tail -2 results/g4_progress.txt
