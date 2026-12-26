#!/bin/bash
cd "$(dirname "$0")/.."; id=$1
if ! awk -v i="$id" '$1==i{f=1} END{exit !f}' results/hyb_games${TAG}.txt; then
  line=$(SURV_LOG=results/hyb_moves${TAG}.txt bin/hybrid_player $id $id | tail -1); [ -n "$line" ] && echo "$line" >> results/hyb_games${TAG}.txt
fi
