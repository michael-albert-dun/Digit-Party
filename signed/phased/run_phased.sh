#!/bin/bash
# Fit three phase-specific rules (early/mid/late) from the cumulative labels, starting from a given single rule, and compare their game score
# with that single rule on 4000 held-out games.
#   caffeinate -i bash run_phased.sh [LABELS=../results/labels_all_upto4.txt] [START=../params/fit_r4.txt] [FIT_SECONDS=900] [THREADS_PER_PHASE=2] [D=5] [OUTPREFIX=../params/ph]
# Phases by empty cells before the move: early 17-25, mid 8-16, late 2-7 (a position with one empty cell is forced). Writes <OUTPREFIX>_early.txt etc.
cd "$(dirname "$0")"
LAB=${1:-../results/labels_all_upto4.txt}; START=${2:-../params/fit_r4.txt}; FS=${3:-900}; TH=${4:-2}; export SG_D=${5:-5}; OUT=${6:-../params/ph}
SDK=$(xcrun --show-sdk-path 2>/dev/null)
if [ -n "$SDK" ]; then CXX="clang++ -isysroot $SDK -isystem $SDK/usr/include/c++/v1"; else CXX=g++; fi
mkdir -p ../bin
$CXX -O3 -std=c++17 -w -pthread -o ../bin/fit_phased ../fit.cpp || exit 1
$CXX -O3 -std=c++17 -w -pthread -o ../bin/evalphased evalphased.cpp || exit 1
../bin/fit_phased $LAB $START ${OUT}_early.txt $FS $TH 0.3 11 20000 17 99 2> ${OUT}_early.log &
../bin/fit_phased $LAB $START ${OUT}_mid.txt   $FS $TH 0.3 12 20000 8 16 2> ${OUT}_mid.log &
../bin/fit_phased $LAB $START ${OUT}_late.txt  $FS $TH 0.3 13 20000 0 7 2> ${OUT}_late.log &
wait
tail -n 7 ${OUT}_early.log ${OUT}_mid.log ${OUT}_late.log | grep -v " 0 positions"
../bin/evalphased ${OUT}_early.txt ${OUT}_mid.txt ${OUT}_late.txt $START 4000 1000000
