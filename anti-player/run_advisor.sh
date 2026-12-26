#!/bin/bash
# Play whole games with the anti-advisor and compare with the plain anti-player policy (both on the same boards, truly uniform).
# Usage:  caffeinate -i bash run_advisor.sh [workers=3] [games=200] [first id=2000]
# About 25 s per game per core at the default 20,000-future cap.  Games are the jobs of a shared pool (a free worker takes the next game);
# resumable: finished game ids are in results/adv_games.txt and are skipped on a rerun.  Look at it any time:  python3 advisor_sum.py
cd "$(dirname "$0")" || exit 1
NC=${1:-3}; N=${2:-200}; F=${3:-2000}
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
mkdir -p bin results; touch results/adv_games.txt
if [ ! -x bin/anti_advisor ] || [ anti_advisor.cpp -nt bin/anti_advisor ] || [ anti.cpp -nt bin/anti_advisor ] || [ ../src/sim.cpp -nt bin/anti_advisor ]; then
  echo "compiling anti_advisor.cpp ..."; ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -I../src -o bin/anti_advisor anti_advisor.cpp || { echo "compile failed"; exit 1; }
fi
cat > results/adv_job.sh <<'JOB'
#!/bin/bash
cd "$(dirname "$0")/.."; id=$1
if ! awk -v i="$id" '$1==i{f=1} END{exit !f}' results/adv_games.txt; then
  line=$(bin/anti_advisor $id $id | tail -1); [ -n "$line" ] && echo "$line" >> results/adv_games.txt
fi
JOB
chmod +x results/adv_job.sh
echo "games $F .. $((F+N-1)) on $NC workers"
seq $F $((F+N-1)) | xargs -P "$NC" -n 1 results/adv_job.sh
python3 advisor_sum.py
