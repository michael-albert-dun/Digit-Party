#!/bin/bash
# Hybrid player: hindsight-greedy with the corner bonus (WC=0.05) until HYB_E (default 9) cells are empty, then exact optimal play for the rest.  Compared with the plain corner-bonus hindsight player on the same boards.
# Usage:  caffeinate -i bash run_hybrid.sh [workers=3] [games=400] [first id=3000]     About 10-12 s per game per core with HYB_E=9 (HYB_E=8: about 7 s).  Shared job pool, resumable (results/hyb_games${HTAG}.txt, logs results/hyb_moves${HTAG}.txt).
# Env: HYB_E, HYB_OBJ (prob|len), HWC, HWE, HBE, HN, HTAG (keep variants apart), SURV_MEMO_LOG2 (default 22 = 100 MB per worker).  Reference for the comparison: the corner-bonus runs results/hind_games_c05.txt (ids 3000-3399) and results/hind_games_c05b.txt (3400-3799).
cd "$(dirname "$0")" || exit 1
TAG="${HTAG:-}"; export TAG; NC=${1:-3}; N=${2:-400}; F=${3:-3000}
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results; touch results/hyb_games${TAG}.txt
if [ ! -x bin/hybrid_player ] || [ hybrid_player.cpp -nt bin/hybrid_player ] || [ hindsight_player.cpp -nt bin/hybrid_player ] || [ survival_exact.cpp -nt bin/hybrid_player ] || [ hindsight.h -nt bin/hybrid_player ] || [ survival_advisor.cpp -nt bin/hybrid_player ] || [ anti.cpp -nt bin/hybrid_player ] || [ ../src/sim.cpp -nt bin/hybrid_player ]; then
  echo "compiling hybrid_player.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -I../src -o bin/hybrid_player hybrid_player.cpp || { echo "compile failed"; exit 1; }
fi
cat > results/hyb_job${TAG}.sh <<'JOB'
#!/bin/bash
cd "$(dirname "$0")/.."; id=$1
if ! awk -v i="$id" '$1==i{f=1} END{exit !f}' results/hyb_games${TAG}.txt; then
  line=$(SURV_LOG=results/hyb_moves${TAG}.txt bin/hybrid_player $id $id | tail -1); [ -n "$line" ] && echo "$line" >> results/hyb_games${TAG}.txt
fi
JOB
chmod +x results/hyb_job${TAG}.sh
echo "games $F .. $((F+N-1)) on $NC workers"
seq $F $((F+N-1)) | xargs -P "$NC" -n 1 results/hyb_job${TAG}.sh
cat results/hind_games_c05.txt results/hind_games_c05b.txt > results/ref_c05.txt 2>/dev/null; REF=results/ref_c05.txt
python3 survival_advisor_sum.py results/hyb_games${TAG}.txt $REF   # compared with the corner-bonus hindsight player on the same boards
