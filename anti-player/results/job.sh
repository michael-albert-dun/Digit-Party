#!/bin/bash
cd "$(dirname "$0")/.."; k=$1
bin/anti tune $k $IT results/ck_$k.txt 2>> results/log_$k.txt
