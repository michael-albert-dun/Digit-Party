#!/bin/bash
# Builds and runs the opening-book search (first two moves) on all cores, then merges the results into results/book_data.txt.
# Usage:  caffeinate -i bash run_book.sh [cores]      (default 8).   Takes a few hours on 8 cores.
# Resumable only by rerunning from scratch (each job rewrites its own part file).
cd "$(dirname "$0")" || exit 1; source ../common.sh
NC=${1:-8}
dp_build book book.cpp
mkdir -p results/parts
: > results/jobs.txt
for i in $(seq 0 7);  do echo "F 8 $i 200000 results/parts/F$i.txt" >> results/jobs.txt; done
for i in $(seq 0 31); do echo "S 32 $i 30000 results/parts/S$i.txt" >> results/jobs.txt; done
echo "running $(wc -l < results/jobs.txt) jobs on $NC cores (first-move positions first, then second-move)..."
cat results/jobs.txt | xargs -r -P "$NC" -L 1 sh -c 'bin/book $0 $1 $2 $3 > $4'
python3 merge.py
