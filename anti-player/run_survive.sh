#!/bin/bash
# Train a third anti-player whose goal is to SURVIVE: make as many moves as possible before an equal adjacent pair is forced (25 moves if it never happens).
# Objective: maximise the mean number of moves made before the first scoring placement (0.001 * mean score only as a tie-break).
# Old policies are untouched (results/, best.txt, results_zero/).  Odd-numbered restarts start from the best zero-share policy (results_zero/ck_2.txt, else best.txt), even ones from scratch.
# Usage:  caffeinate -i bash run_survive.sh [workers=3] [restarts=6] [iterations per restart=30000]     Shared job pool, resumable (results_survive/ck_k.txt).  Look at it any time:  python3 survive_sum.py
cd "$(dirname "$0")" || exit 1
NC=${1:-3}; R=${2:-6}; IT=${3:-30000}
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results_survive
if [ ! -x bin/anti ] || [ anti.cpp -nt bin/anti ] || [ ../src/sim.cpp -nt bin/anti ]; then
  echo "compiling anti.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 $EXTRA -I../src -o bin/anti anti.cpp || { echo "compile failed"; exit 1; }
fi
WARM="$PWD/results_zero/ck_2.txt"; [ -f "$WARM" ] || WARM="$PWD/best.txt"
export IT ANTI_OBJ=survive ANTI_WARM="$WARM"
cat > results_survive/job.sh <<'JOB'
#!/bin/bash
cd "$(dirname "$0")/.."; k=$1
bin/anti tune $k $IT results_survive/ck_$k.txt 2>> results_survive/log_$k.txt
JOB
chmod +x results_survive/job.sh
( while true; do sleep 900; echo "[$(date +%H:%M)] progress (objective = -(moves before first pair) + 0.001*mean; lower is better):"; for f in results_survive/ck_*.txt; do [ -f "$f" ] && awk 'NR==1{printf "   %s: iteration %d, objective %.4f\n", FILENAME, $1, $3}' "$f"; done; done ) &
MON=$!; trap 'kill $MON 2>/dev/null' EXIT
echo "$R restarts on $NC workers, $IT iterations each"
seq 0 $((R-1)) | xargs -P "$NC" -n 1 results_survive/job.sh
kill $MON 2>/dev/null
python3 survive_sum.py
