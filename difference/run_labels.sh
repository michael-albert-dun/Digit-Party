#!/bin/bash
# Label positions for refitting the rule (shared job pool, one game per job, resumable per file: games already labelled are skipped).
#   caffeinate -i bash run_labels.sh [WORKERS=6] [NGAMES=2000] [ROLLOUTS=200] [EXACT_E=5] [PARAMS=params/p1.txt] [FOLLOW=rule] [FIRST_ID=200000] [TAG=r0]
# Output: results/labels_<TAG>.txt, each line prefixed with the game id: "id empties cur nxt board25 Q25".
cd "$(dirname "$0")"
W=${1:-6}; N=${2:-2000}; R=${3:-200}; E=${4:-5}; PAR=${5:-params/p1.txt}; FOL=${6:-rule}; ID0=${7:-200000}; TAG=${8:-r0}
SDK=$(xcrun --show-sdk-path 2>/dev/null)
if [ -n "$SDK" ]; then CXX="clang++ -isysroot $SDK -isystem $SDK/usr/include/c++/v1"; else CXX=g++; fi
mkdir -p bin results
$CXX -O3 -std=c++17 -w -o bin/labels labels.cpp || exit 1
OUT=results/labels_${TAG}.txt; touch $OUT
( while sleep 600; do echo "[progress $(date +%H:%M)] labels $TAG: $(cut -d" " -f1 $OUT | sort -u | wc -l | tr -d " ") of $N games labelled"; done ) & PROG=$!
trap "kill $PROG 2>/dev/null" EXIT
seq $ID0 $((ID0+N-1)) | awk -v f=$OUT 'BEGIN{while((getline l<f)>0){split(l,a," ");d[a[1]]=1}} !($1 in d)' |
  xargs -P $W -I{} sh -c "./bin/labels $PAR {} $R $E $FOL 2>/dev/null | awk -v id={} '{print id, \$0}' > results/.tmp_${TAG}_{}.txt && cat results/.tmp_${TAG}_{}.txt >> $OUT && rm -f results/.tmp_${TAG}_{}.txt"
wc -l $OUT
