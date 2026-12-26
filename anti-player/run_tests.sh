#!/bin/bash
# Tests for the anti-advisor.   Usage: bash run_tests.sh [quick|full]      (quick ~2 min; full adds the budget check T6 and a 60-game comparison T7, ~15-20 min)
# Run one group only:  bin/test_anti_advisor T5     (groups T1..T6; T7 only with "full")
cd "$(dirname "$0")" || exit 1
mkdir -p bin
if [ "$1" = "exact" ]; then   # new exact survival solver against brute force and the old solver (a few seconds)
  SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
  if [ ! -x bin/bench_survival_exact ] || [ bench_survival_exact.cpp -nt bin/bench_survival_exact ] || [ survival_exact.cpp -nt bin/bench_survival_exact ] || [ survival_advisor.cpp -nt bin/bench_survival_exact ]; then
    ${CXX:-clang++} -std=c++17 -O3 -w $EXTRA -I../src -o bin/bench_survival_exact bench_survival_exact.cpp || { echo "compile failed"; exit 1; }
  fi
  bin/bench_survival_exact check; exit $?
fi
if [ "$1" = "survival" ]; then
  if [ ! -x bin/test_survival_advisor ] || [ test_survival_advisor.cpp -nt bin/test_survival_advisor ] || [ survival_advisor.cpp -nt bin/test_survival_advisor ] || [ anti_advisor.cpp -nt bin/test_survival_advisor ] || [ anti.cpp -nt bin/test_survival_advisor ]; then
    SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
    echo "compiling survival tests ..."; ${CXX:-clang++} -std=c++17 -O2 -w $EXTRA -I../src -o bin/test_survival_advisor test_survival_advisor.cpp || { echo "compile failed"; exit 1; }
  fi
  bin/test_survival_advisor; exit $?
fi
SDK=$(xcrun --show-sdk-path 2>/dev/null); EXTRA=""; [ -n "$SDK" ] && EXTRA="-isysroot $SDK -isystem $SDK/usr/include/c++/v1"
if [ ! -x bin/test_anti_advisor ] || [ test_anti_advisor.cpp -nt bin/test_anti_advisor ] || [ anti_advisor.cpp -nt bin/test_anti_advisor ] || [ anti.cpp -nt bin/test_anti_advisor ] || [ ../src/sim.cpp -nt bin/test_anti_advisor ]; then
  echo "compiling tests ..."; ${CXX:-clang++} -std=c++17 -O2 -w $EXTRA -I../src -o bin/test_anti_advisor test_anti_advisor.cpp || { echo "compile failed"; exit 1; }
fi
bin/test_anti_advisor "${1:-quick}"
