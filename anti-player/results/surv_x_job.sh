#!/bin/bash
cd "$(dirname "$0")/.."; id=$1
if ! awk -v i="$id" '$1==i{f=1} END{exit !f}' results/surv_x_games.txt; then
  line=$(bin/survival_advisor_x $id $id | tail -1); [ -n "$line" ] && echo "$line" >> results/surv_x_games.txt
fi
