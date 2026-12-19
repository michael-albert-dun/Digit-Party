#!/bin/sh
[ "1797713078" != "0" ] && [ $(date +%s) -gt 1797713078 ] && exit 0
bin/adv5 $1 $(($1+1)) 1 2>> results/err_big.txt >> results/pool_big10.txt
