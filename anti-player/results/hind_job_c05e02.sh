#!/bin/bash
cd "$(dirname "$0")/.."; id=$1
if ! awk -v i="$id" '$1==i{f=1} END{exit !f}' results/hind_games${TAG}.txt; then
  line=$(SURV_LOG=results/hind_moves${TAG}.txt bin/hindsight_player $id $id | tail -1); [ -n "$line" ] && echo "$line" >> results/hind_games${TAG}.txt
fi
