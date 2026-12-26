#!/bin/bash
cd "$(dirname "$0")/.."; k=$1
bin/anti tune $k $IT results_zero/ck_$k.txt 2>> results_zero/log_$k.txt
