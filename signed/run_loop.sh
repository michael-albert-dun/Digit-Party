#!/bin/bash
# Refit loop (DAgger): label positions visited by the current rule with advisor values, fit the rule to ALL labels so far, test, repeat.
#   caffeinate -i bash run_loop.sh [ROUNDS=4] [GAMES_PER_ROUND=3000] [ROLLOUTS=200] [WORKERS=6] [FIT_SECONDS=900] [FIT_THREADS=6] [START=params/p1_snapshot.txt] [D=5] [FIRST_ROUND=1]
# To continue after round 4: caffeinate -i bash run_loop.sh 4 3000 200 6 900 6 params/fit_r4.txt 5 5   (runs rounds 5..8, still fitting to ALL labels so far)
# Round r: labels (results/labels_loopr.txt) -> fit from the previous rule -> params/fit_r.txt; prints the rule's mean score on 4000 held-out games
# (fixed seeds 1000000..) before and after. Resumable: finished label games are skipped; delete params/fit_r.txt to refit a round.
cd "$(dirname "$0")"
ROUNDS=${1:-4}; GPR=${2:-3000}; R=${3:-200}; W=${4:-6}; FS=${5:-900}; FT=${6:-6}; CUR=${7:-params/p1_snapshot.txt}; export SG_D=${8:-5}; FIRST=${9:-1}
SDK=$(xcrun --show-sdk-path 2>/dev/null)
if [ -n "$SDK" ]; then CXX="clang++ -isysroot $SDK -isystem $SDK/usr/include/c++/v1"; else CXX=g++; fi
mkdir -p bin results params
$CXX -O3 -std=c++17 -w -pthread -o bin/fit fit.cpp || exit 1
$CXX -O3 -std=c++17 -w -pthread -o bin/tune tune.cpp || exit 1
score() { cp $1 /tmp/_sc.txt; ./bin/tune /tmp/_sc.txt 100 1 0 2>&1 | head -1; }
echo "start rule $CUR: $(score $CUR)"
for r in $(seq $FIRST $((FIRST+ROUNDS-1))); do
  echo "== round $r: labelling with $CUR"
  bash run_labels.sh $W $GPR $R 5 $CUR rule $((200000 + r*100000)) loop$r $SG_D
  cat results/labels_loop*.txt > results/labels_all_upto$r.txt
  OUT=params/fit_r$r.txt; [ -f $OUT ] || ./bin/fit results/labels_all_upto$r.txt $CUR $OUT $FS $FT 0.3 $r 20000
  echo "round $r rule: $(score $OUT)"
  CUR=$OUT
done
