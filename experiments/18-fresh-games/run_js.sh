#!/bin/bash
# Whole-game check of the browser (JavaScript) advisor: advisor-gui/engine.js with the experiment-17 opening book, 12 s per-move cap, exact endgames (~30 s at 7 empties).
# Same game ids as run_fresh.sh (so it can be paired with the C++ advisor).  Needs node (check: node --version).
# Usage:  caffeinate -i bash run_js.sh [workers=1] [games=60] [first id=10000]      ~4-6 minutes per game per worker; shared pool, resumable.  Summary: python3 fresh_sum.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
command -v node >/dev/null || { echo "node not found: install it (brew install node, or nodejs.org) and rerun"; exit 1; }
NC=${1:-1}; N=${2:-60}; FIRST=${3:-10000}; BOOK="$PWD/../17-new-opening-book/results/book_data.txt"
mkdir -p results; touch results/pool_js.txt
seq "$FIRST" $((FIRST+N-1)) | while read g; do grep -q "^$g " results/pool_js.txt || echo $g; done > results/jsjobs.txt
echo "$(wc -l < results/jsjobs.txt) games on $NC workers"
export BOOK; # progress line to this terminal after every 10 finished games
( last=0; while true; do sleep 120; n=$(wc -l < results/pool_js.txt); [ "$n" -ge $((last+10)) ] && { last=$((n/10*10)); echo "[$(date +%H:%M)] JS games done: $n"; python3 fresh_sum.py | tail -1; }; done ) &
MON=$!; trap 'kill $MON 2>/dev/null' EXIT
cat results/jsjobs.txt | xargs -r -P "$NC" -n 1 sh -c 'node --max-old-space-size=3072 jsgame.js "$BOOK" $0 $(($0+1)) >> results/pool_js.txt'
kill $MON 2>/dev/null
python3 fresh_sum.py
