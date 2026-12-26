#!/bin/bash
# Hindsight-greedy player (plays the cell with the highest estimated probability that the rest of the game can be finished with no equal adjacent pair if the future digits were known), compared with the policy on the same boards.
# Usage:  caffeinate -i bash run_hindsight.sh [workers=3] [games=200] [first id=2000]       About 5 s per game per core with HN=1000 futures per candidate (HPLY=2: much slower, the next digit is also chosen online).
# Game log (digits and both players' cells for every game): results/hind_moves${TAG}.txt.  Env: HN (futures per candidate), HPLY (1 or 2), ANTI_PARAMS (policy used for tie-breaks and as the baseline, default best_zero.txt).  Resumable: results/hind_games${TAG}.txt (delete it when changing HN or HPLY).
# Compare with the search advisor on the same boards:  REF=results/surv_games.txt; [ -n "$TAG" ] && REF=results/hind_games.txt
cd "$(dirname "$0")" || exit 1
TAG="${HTAG:-}"; export TAG; NC=${1:-3}; N=${2:-200}; F=${3:-2000}
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results; touch results/hind_games${TAG}.txt
if [ ! -x bin/hindsight_player ] || [ hindsight_player.cpp -nt bin/hindsight_player ] || [ hindsight.h -nt bin/hindsight_player ] || [ survival_advisor.cpp -nt bin/hindsight_player ] || [ anti.cpp -nt bin/hindsight_player ] || [ ../src/sim.cpp -nt bin/hindsight_player ]; then
  echo "compiling hindsight_player.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -I../src -o bin/hindsight_player hindsight_player.cpp || { echo "compile failed"; exit 1; }
fi
cat > results/hind_job${TAG}.sh <<'JOB'
#!/bin/bash
cd "$(dirname "$0")/.."; id=$1
if ! awk -v i="$id" '$1==i{f=1} END{exit !f}' results/hind_games${TAG}.txt; then
  line=$(SURV_LOG=results/hind_moves${TAG}.txt bin/hindsight_player $id $id | tail -1); [ -n "$line" ] && echo "$line" >> results/hind_games${TAG}.txt
fi
JOB
chmod +x results/hind_job${TAG}.sh
echo "games $F .. $((F+N-1)) on $NC workers"
seq $F $((F+N-1)) | xargs -P "$NC" -n 1 results/hind_job${TAG}.sh
[ -z "$REF" ] && { REF=results/surv_games.txt; [ -n "$TAG" ] && REF=results/hind_games.txt; }   # REF=... overrides the comparison file
python3 survival_advisor_sum.py results/hind_games${TAG}.txt $REF   # a variant is compared with the plain hindsight player on the same boards
