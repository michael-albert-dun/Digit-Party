#!/bin/bash
# Recomputes the opening book (first two moves) with the fitted round2 rule as the rollout continuation, same budgets as experiment 03
# (first move 200,000 futures x 81 digit pairs; second move 30,000 futures x 4,374 positions).  Result: results/book_data.txt, same format as experiment 03's.
# Usage:  caffeinate -i bash run_book2.sh [workers=3]      Resumable: finished parts (results/parts/*.txt) are skipped, an interrupted part is redone.
# Expected: well under an hour on 3 workers (most second-move positions prune after a few hundred futures).  Then: python3 compare_books.py
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-3}; export DP_NEWRULE="$PWD/../11-better-rule/weights/round2.txt"
dp_build book2 book2.cpp
mkdir -p results/parts
: > results/jobs_book.txt
for i in $(seq 0 26); do echo "F 27 $i 200000 results/parts/F$i.txt" >> results/jobs_book.txt; done
for i in $(seq 0 63); do echo "S 64 $i 30000 results/parts/S$i.txt" >> results/jobs_book.txt; done
echo "$(wc -l < results/jobs_book.txt) jobs on $NC workers"
cat results/jobs_book.txt | xargs -r -P "$NC" -L 1 sh -c '[ -f $4 ] || { bin/book2 $0 $1 $2 $3 > $4.tmp && mv $4.tmp $4; }'
rm -f results/parts/*.tmp
python3 merge.py
python3 compare_books.py
