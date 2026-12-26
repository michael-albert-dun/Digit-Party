#!/bin/bash
# Play whole games with the SURVIVAL advisor (maximise moves made before an equal adjacent pair is forced) and compare with the plain policy it uses for rollouts, on the same uniform boards.
# Rollout policy: best_zero.txt (the zero-share-trained one); another with  ANTI_PARAMS=file bash run_survival_advisor.sh ...
# Usage:  caffeinate -i bash run_survival_advisor.sh [workers=3] [games=200] [first id=2000]       About 15 s per game per core.  Shared job pool, resumable (results/surv_games.txt).
# Look at it any time:  python3 survival_advisor_sum.py
cd "$(dirname "$0")" || exit 1
NC=${1:-3}; N=${2:-200}; F=${3:-2000}
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results; touch results/surv_games.txt
if [ ! -x bin/survival_advisor ] || [ survival_advisor.cpp -nt bin/survival_advisor ] || [ anti.cpp -nt bin/survival_advisor ] || [ ../src/sim.cpp -nt bin/survival_advisor ]; then
  echo "compiling survival_advisor.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -I../src -o bin/survival_advisor survival_advisor.cpp || { echo "compile failed"; exit 1; }
fi
cat > results/surv_job.sh <<'JOB'
#!/bin/bash
cd "$(dirname "$0")/.."; id=$1
if ! awk -v i="$id" '$1==i{f=1} END{exit !f}' results/surv_games.txt; then
  line=$(bin/survival_advisor $id $id | tail -1); [ -n "$line" ] && echo "$line" >> results/surv_games.txt
fi
JOB
chmod +x results/surv_job.sh
echo "games $F .. $((F+N-1)) on $NC workers"
seq $F $((F+N-1)) | xargs -P "$NC" -n 1 results/surv_job.sh
python3 survival_advisor_sum.py
