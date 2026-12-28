#!/bin/bash
# Paired advisor-vs-rule test as a shared job pool (one game per job, resumable: games already in the results file are skipped).
#   caffeinate -i bash run_adv.sh [WORKERS=4] [NGAMES=2000] [ROLLOUTS=100] [EXACT_E=5] [PARAMS=params/p1.txt] [FIRST_ID=100000] [TAG=]
# Results: results/adv_r<ROLLOUTS>_e<EXACT_E>[_TAG].txt, lines "id rule advisor". Summary: python3 summarize_adv.py <file>
# A 1-line progress report is printed about every 10 minutes.
cd "$(dirname "$0")"
W=${1:-4}; N=${2:-2000}; R=${3:-100}; E=${4:-5}; PAR=${5:-params/p1.txt}; ID0=${6:-100000}; TAG=${7:+_$7}
SDK=$(xcrun --show-sdk-path 2>/dev/null)
if [ -n "$SDK" ]; then CXX="clang++ -isysroot $SDK -isystem $SDK/usr/include/c++/v1"; else CXX=g++; fi
mkdir -p bin results
$CXX -O3 -std=c++17 -w -o bin/advisor advisor.cpp || exit 1
OUT=results/adv_r${R}_e${E}${TAG}.txt; touch $OUT
( while sleep 600; do python3 summarize_adv.py $OUT 2>&1 | tail -1 | sed "s/^/[progress $(date +%H:%M)] /"; done ) & PROG=$!
trap "kill $PROG 2>/dev/null" EXIT
seq $ID0 $((ID0+N-1)) | awk -v f=$OUT 'BEGIN{while((getline l<f)>0){split(l,a," ");d[a[1]]=1}} !($1 in d)' |
  xargs -P $W -I{} sh -c "./bin/advisor $PAR 1 {} $R $E 2>/dev/null >> $OUT"
python3 summarize_adv.py $OUT
