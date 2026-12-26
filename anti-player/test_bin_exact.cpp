#include <random>
#include <numeric>
#include <algorithm>
// brute-force check of the BIN (probability of surviving) mode of the relabelling exact solver
#include "survival_exact.cpp"
static double brute(int8_t* b, int cur, int nxt) {   // probability of success, no memo, no relabelling; b is raw board
  int e = 0; for (int i = 0; i < 25; i++) if (!b[i]) e++;
  double best = 0;
  for (int c = 0; c < 25; c++) if (!b[c]) {
    if (gainAt(b, c, cur) > 0) continue;
    if (e == 1) return 1;
    b[c] = cur; double v;
    if (e == 2) v = brute(b, nxt, 0);
    else { double s = 0; for (int x = 1; x <= 9; x++) s += brute(b, nxt, x); v = s / 9; }
    b[c] = 0; best = max(best, v);
  }
  return best;
}
int main(int argc, char** argv) {
  int E = argc > 1 ? atoi(argv[1]) : 5, N = argc > 2 ? atoi(argv[2]) : 30; initTR(); tabInit(20); BIN = true;
  mt19937_64 rng(12345 + E); int bad = 0; double maxd = 0;
  for (int t = 0; t < N; t++) {
    int8_t b[25]; for (;;) { memset(b, 0, 25); vector<int> cells(25); iota(cells.begin(), cells.end(), 0); shuffle(cells.begin(), cells.end(), rng); bool ok = true;
      for (int i = 0; i < 25 - E && ok; i++) { int c = cells[i]; for (int d = 0; d < 10; d++) { int dg = rng() % 9 + 1; b[c] = dg; if (gainAt(b, c, dg) == 0) break; b[c] = 0; } if (!b[c]) ok = false; }
      if (ok) break; }
    int cur = rng() % 9 + 1, nxt = rng() % 9 + 1;
    int8_t bb[25]; memcpy(bb, b, 25); double Q[25]; int mv = exactSurvMove2(bb, cur, nxt, Q); double q = Q[mv];
    int8_t b3[25]; memcpy(b3, b, 25); double r = brute(b3, cur, nxt);
    maxd = max(maxd, fabs(q - r)); if (fabs(q - r) > 1e-9) { bad++; printf("MISMATCH t=%d exact %.6f brute %.6f\n", t, q, r); }
  }
  printf("E=%d N=%d mismatches %d max|diff| %.2e\n", E, N, bad, maxd);
}
