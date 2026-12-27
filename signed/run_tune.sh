#!/bin/bash
# Tune the signed-game baseline rule on this machine (resumable: continues from params/p1.txt, which is only ever improved).
#   caffeinate -i bash run_tune.sh [ROUNDS=6] [SECONDS_PER_ROUND=600] [NTRAIN=4000] [STEP=0.3] [THREADS=1] [D=5]
# Each round resumes from the saved parameters with a new random stream and a new training block, so the climb is not
# tied to one set of games; the held-out score (fixed seeds 1000000..1003999) is printed at the end of every round.
cd "$(dirname "$0")"
ROUNDS=${1:-6}; SECS=${2:-600}; NTRAIN=${3:-4000}; STEP=${4:-0.3}; THREADS=${5:-1}; export SG_D=${6:-5}
SDK=$(xcrun --show-sdk-path 2>/dev/null)
if [ -n "$SDK" ]; then CXX="clang++ -isysroot $SDK -isystem $SDK/usr/include/c++/v1"; else CXX=g++; fi
mkdir -p bin params
$CXX -O3 -std=c++17 -w -pthread -o bin/tune tune.cpp || exit 1
for r in $(seq 1 $ROUNDS); do
  echo "round $r"; ./bin/tune params/p1.txt $NTRAIN $((r*100000+RANDOM)) $SECS $STEP $((RANDOM*7+r)) $THREADS
done
