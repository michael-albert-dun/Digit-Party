#!/bin/bash
# args: tag WC WA WB HBE WE id
cd "$(dirname "$0")/../.."; tag=$1; f=results/tune/$tag.txt; touch $f
if ! awk -v i="$6" '$1==i{x=1} END{exit !x}' $f; then HWC=$2 HWA=$3 HWB=$4 HBE=$5 HWE=${7:-0} bin/arrival_eval $6 $6 $E | tail -1 >> $f; fi
