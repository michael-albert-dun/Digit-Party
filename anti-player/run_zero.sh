#!/bin/bash
# Train a second anti-player whose goal is only to score exactly 0 (success = 0, failure = anything positive), by hill-climbing on the share of zero-score games
# (objective: maximise P(score 0); the mean score enters only as a 0.001-weight tie-break).  The first anti-player (results/, best.txt) is left untouched.
# Usage:  caffeinate -i bash run_zero.sh [workers=3] [restarts=6] [iterations per restart=30000]
# Odd-numbered restarts start from the old minimise-the-score policy (best.txt), even ones from scratch.  Shared job pool, resumable (results_zero/ck_k.txt).
# Training sets are 4,000 -> 12,000 -> 40,000 uniform boards; about 1-1.5 hours per restart per core.  Look at it any time:  python3 zero_sum.py
cd "$(dirname "$0")" || exit 1
NC=${1:-3}; R=${2:-6}; IT=${3:-30000}
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results_zero
if [ ! -x bin/anti ] || [ anti.cpp -nt bin/anti ] || [ ../src/sim.cpp -nt bin/anti ]; then
  echo "compiling anti.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 $EXTRA -I../src -o bin/anti anti.cpp || { echo "compile failed"; exit 1; }
fi
export IT ANTI_OBJ=zero ANTI_WARM="$PWD/best.txt"
cat > results_zero/job.sh <<'JOB'
#!/bin/bash
cd "$(dirname "$0")/.."; k=$1
bin/anti tune $k $IT results_zero/ck_$k.txt 2>> results_zero/log_$k.txt
JOB
chmod +x results_zero/job.sh
( while true; do sleep 900; echo "[$(date +%H:%M)] progress (objective = 1 - zero share + 0.001*mean; lower is better):"; for f in results_zero/ck_*.txt; do [ -f "$f" ] && awk 'NR==1{printf "   %s: iteration %d, objective %.4f\n", FILENAME, $1, $3}' "$f"; done; done ) &
MON=$!; trap 'kill $MON 2>/dev/null' EXIT
echo "$R restarts on $NC workers, $IT iterations each"
seq 0 $((R-1)) | xargs -P "$NC" -n 1 results_zero/job.sh
kill $MON 2>/dev/null
python3 zero_sum.py
