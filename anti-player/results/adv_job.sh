#!/bin/bash
cd "$(dirname "$0")/.."; id=$1
if ! awk -v i="$id" '$1==i{f=1} END{exit !f}' results/adv_games.txt; then
  line=$(bin/anti_advisor $id $id | tail -1); [ -n "$line" ] && echo "$line" >> results/adv_games.txt
fi
