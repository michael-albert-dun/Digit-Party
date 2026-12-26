#!/bin/bash
# Play whole games with the SURVIVAL advisor (maximise moves made before an equal adjacent pair is forced) and compare with the plain policy it uses for rollouts, on the same uniform boards.
# Survival advisor with the faster exact solver: exact play from SURV_EXACT_MAX empties (default 9, the earlier advisor used 7).  Env: SURV_EXACT_MAX, SURV_MEMO_LOG2 (default 24 = 400 MB per worker), MAXFUT, ANTI_PARAMS.
# Usage:  caffeinate -i bash run_survival_x.sh [workers=3] [games=200] [first id=2000]     Shared pool, resumable (results/surv_x_games.txt); the same boards as run_survival_advisor.sh, so the two compare in pairs.
# Look at it any time:  python3 survival_advisor_sum.py results/surv_x_games.txt results/surv_games.txt
cd "$(dirname "$0")" || exit 1
NC=${1:-3}; N=${2:-200}; F=${3:-2000}
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results; touch results/surv_x_games.txt
if [ ! -x bin/survival_advisor_x ] || [ survival_advisor_x.cpp -nt bin/survival_advisor_x ] || [ survival_exact.cpp -nt bin/survival_advisor_x ] || [ survival_advisor.cpp -nt bin/survival_advisor_x ] || [ anti_advisor.cpp -nt bin/survival_advisor_x ] || [ anti.cpp -nt bin/survival_advisor_x ] || [ ../src/sim.cpp -nt bin/survival_advisor_x ]; then
  echo "compiling survival_advisor_x.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -I../src -o bin/survival_advisor_x survival_advisor_x.cpp || { echo "compile failed"; exit 1; }
fi
cat > results/surv_x_job.sh <<'JOB'
#!/bin/bash
cd "$(dirname "$0")/.."; id=$1
if ! awk -v i="$id" '$1==i{f=1} END{exit !f}' results/surv_x_games.txt; then
  line=$(SURV_LOG=results/surv_x_moves.txt bin/survival_advisor_x $id $id | tail -1); [ -n "$line" ] && echo "$line" >> results/surv_x_games.txt
fi
JOB
chmod +x results/surv_x_job.sh
echo "games $F .. $((F+N-1)) on $NC workers"
seq $F $((F+N-1)) | xargs -P "$NC" -n 1 results/surv_x_job.sh
python3 survival_advisor_sum.py results/surv_x_games.txt results/surv_games.txt
