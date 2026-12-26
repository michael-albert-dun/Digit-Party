#!/bin/bash
# Train the anti-player (tries to MINIMISE its score) by hill-climbing, several independent restarts, on truly uniform i.i.d. boards.
# Usage:  caffeinate -i bash run_anti.sh [workers=3] [restarts=6] [iterations per restart=30000]
# A restart is one job; free workers take the next one (shared pool).  Resumable: each restart checkpoints every 200 iterations to results/ck_<k>.txt, so you can stop (Ctrl-C) and rerun the same command.
# About 1.5 hours per restart on one core.  Every 15 minutes this window prints each restart's iteration and training score.
# Look at the results any time:  python3 anti_sum.py        (held-out 100,000 boards per restart, best parameters printed)
cd "$(dirname "$0")" || exit 1
NC=${1:-3}; R=${2:-6}; IT=${3:-30000}
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results
if [ ! -x bin/anti ] || [ anti.cpp -nt bin/anti ] || [ ../src/sim.cpp -nt bin/anti ]; then
  echo "compiling anti.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 $EXTRA -I../src -o bin/anti anti.cpp || { echo "compile failed"; exit 1; }
fi
echo "baselines on 100,000 uniform boards:"; bin/anti base
export IT
cat > results/job.sh <<'JOB'
#!/bin/bash
cd "$(dirname "$0")/.."; k=$1
bin/anti tune $k $IT results/ck_$k.txt 2>> results/log_$k.txt
JOB
chmod +x results/job.sh
( while true; do sleep 900; echo "[$(date +%H:%M)] progress:"; for f in results/ck_*.txt; do [ -f "$f" ] && awk 'NR==1{printf "   %s: iteration %d, training score %.3f\n", FILENAME, $1, $3}' "$f"; done; done ) &
MON=$!; trap 'kill $MON 2>/dev/null' EXIT
echo "$R restarts on $NC workers, $IT iterations each"
seq 0 $((R-1)) | xargs -P "$NC" -n 1 results/job.sh
kill $MON 2>/dev/null
python3 anti_sum.py
