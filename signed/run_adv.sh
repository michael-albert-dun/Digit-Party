#!/bin/bash
# Paired advisor-vs-rule test as a shared job pool (one game per job, resumable: games already in the results file are skipped).
#   caffeinate -i bash run_adv.sh [WORKERS=4] [NGAMES=2000] [ROLLOUTS=100] [EXACT_E=5] [PARAMS=params/p1_snapshot.txt] [FIRST_ID=100000] [D=5] [TAG=]
# TAG (optional) is added to the results file name, so runs with different rules (PARAMS) on the same game ids do not skip each other.
# Results: results/adv_r<ROLLOUTS>_e<EXACT_E>.txt, lines "id rule advisor". Summary: python3 summarize_adv.py results/adv_d5_r100_e5.txt
cd "$(dirname "$0")"
W=${1:-4}; N=${2:-2000}; R=${3:-100}; E=${4:-5}; PAR=${5:-params/p1_snapshot.txt}; ID0=${6:-100000}; export SG_D=${7:-5}; TAG=${8:+_$8}
SDK=$(xcrun --show-sdk-path 2>/dev/null)
if [ -n "$SDK" ]; then CXX="clang++ -isysroot $SDK -isystem $SDK/usr/include/c++/v1"; else CXX=g++; fi
mkdir -p bin results
$CXX -O3 -std=c++17 -w -o bin/advisor advisor.cpp || exit 1
OUT=results/adv_d${SG_D}_r${R}_e${E}${TAG}.txt; touch $OUT
seq $ID0 $((ID0+N-1)) | awk -v f=$OUT 'BEGIN{while((getline l<f)>0){split(l,a," ");d[a[1]]=1}} !($1 in d)' |
  xargs -P $W -I{} sh -c "./bin/advisor $PAR 1 {} $R $E 2>/dev/null >> $OUT"
wc -l $OUT
