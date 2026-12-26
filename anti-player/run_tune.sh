#!/bin/bash
# Fast tuning of the hindsight player's structure bonus.  Every (variant, game) pair is a job of a shared pool; a job plays one game to E empties with the variant and computes the exact success probability V of the position it reaches (arrival_eval.cpp).
# Usage:  caffeinate -i bash run_tune.sh [workers=3] [games=200] [first id=3000] [E=8] [grid file=tune_grid.txt]       About 3 s per job (E=8).  Resumable (results/tune/<tag>.txt).  Look at it any time:  python3 tune_sum.py
# Jobs are ordered game by game over all variants, so a partial run is balanced and paired.  Edit tune_grid.txt to add variants (new lines are picked up on the next run).
cd "$(dirname "$0")" || exit 1
NC=${1:-3}; N=${2:-200}; F=${3:-3000}; E=${4:-8}; GRID=${5:-tune_grid.txt}
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results/tune
if [ ! -x bin/arrival_eval ] || [ arrival_eval.cpp -nt bin/arrival_eval ] || [ hindsight_player.cpp -nt bin/arrival_eval ] || [ survival_exact.cpp -nt bin/arrival_eval ] || [ hindsight.h -nt bin/arrival_eval ]; then
  echo "compiling arrival_eval.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -I../src -o bin/arrival_eval arrival_eval.cpp || exit 1; fi
export E
cat > results/tune/job.sh <<'JOB'
#!/bin/bash
# args: tag WC WA WB HBE WE id
cd "$(dirname "$0")/../.."; tag=$1; f=results/tune/$tag.txt; touch $f
if ! awk -v i="$6" '$1==i{x=1} END{exit !x}' $f; then HWC=$2 HWA=$3 HWB=$4 HBE=$5 HWE=${7:-0} bin/arrival_eval $6 $6 $E | tail -1 >> $f; fi
JOB
chmod +x results/tune/job.sh
for id in $(seq $F $((F+N-1))); do grep -v '^#' "$GRID" | awk -v id=$id 'NF>=5{we=(NF>=6?$6:0); print $1,$2,$3,$4,$5,id,we}'; done | xargs -P "$NC" -L 1 results/tune/job.sh
python3 tune_sum.py $F $((F+N-1))
