// dumps random hindsight-feasibility cases (board, digits, answer) so that advisor-gui/tests/tsurv_feas.js can check the JavaScript port against hindsight.h
#define NOMAIN_SURV
#include <random>
#include <numeric>
#include <algorithm>
#include "survival_advisor.cpp"
#include "hindsight.h"
int main(int argc, char** argv) {
  int N = argc > 1 ? atoi(argv[1]) : 3000; init(); initE(); initAdj(); initHind(); mt19937_64 rng(2024); int yes = 0;
  for (int t = 0; t < N; t++) {
    int E = 2 + rng() % 23; int8_t b[25];
    for (;;) { memset(b, 0, 25); vector<int> cells(25); iota(cells.begin(), cells.end(), 0); shuffle(cells.begin(), cells.end(), rng); bool ok = true;
      for (int i = 0; i < 25 - E && ok; i++) { int c = cells[i]; for (int d = 0; d < 20; d++) { int dg = rng() % 9 + 1; b[c] = dg; if (gainAt(b, c, dg) == 0) break; b[c] = 0; } if (!b[c]) ok = false; }
      if (ok) break; }
    int dg[25]; for (int i = 0; i < E; i++) dg[i] = 1 + rng() % 9;
    bool f = feasible(b, dg, E); yes += f;
    for (int i = 0; i < 25; i++) putchar('0' + b[i]); putchar(' '); for (int i = 0; i < E; i++) putchar('0' + dg[i]); printf(" %d %lld\n", (int)f, NODEC);
  }
  fprintf(stderr, "%d cases, %d feasible\n", N, yes);
}
