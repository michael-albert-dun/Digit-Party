#!/bin/bash
cd "$(dirname "$0")/.."; k=$1
bin/anti tune $k $IT results_survive/ck_$k.txt 2>> results_survive/log_$k.txt
