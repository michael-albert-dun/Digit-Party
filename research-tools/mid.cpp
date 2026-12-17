#define NOMAIN3
#include "fit.cpp"
// composite continuation: heuristic p1 until 6 empties, then fitted endgame rules
static const double QE[7][4] = {{0,0,0,0},{0,0,0,0},{1,0,0,0},{0.39,0.55,-0.64,0.30},{0.35,0.21,-0.03,0.17},{0.23,0.38,-0.04,0.34},{0.05,0.19,-0.04,0.19}};
static int compMove(const int8_t* b, int e, int cur, int nxt) {
  if (e <= 6 && e >= 2) return ruleMove(QE[e], b, cur, nxt);
  if (e == 1) { for (int c = 0; c < 25; c++) if (!b[c]) return c; }
  return hpolicy(PH, b, cur, nxt);
}
static int playComp(int8_t* b, const int* seq, int t) {
  int tot = 0;
  for (; t < 25; t++) { int e = 25 - t; int d = seq[t], nx = t < 24 ? seq[t + 1] : 0; int c = compMove(b, e, d, nx); tot += gainAt(b, c, d); b[c] = d; }
  return tot;
}
int main(int argc, char** argv) {
  init(); initE(); loadP(PH, "p1.txt");
  int m0 = atoi(argv[1]), m1 = atoi(argv[2]), step = atoi(argv[3]), npos = atoi(argv[4]), N = atoi(argv[5]);
  double qs[8] = {2, 1, 0, 0, 0, 0, -1, 0}; Params SR = expand(qs);
  for (int m = m0; m <= m1; m += step) {
    int t = m - 1; double rH = 0, rS = 0, rH2 = 0, rS2 = 0, agH = 0, agS = 0, adv = 0; int n = 0;
    for (int g = 0; n < npos; g++) {
      int seq[25]; mkseq(61000000ULL + (uint64_t)m * 100000 + g, seq); int8_t b[25] = {0};
      for (int i = 0; i < t; i++) { int c = hpolicy(PH, b, seq[i], seq[i + 1]); b[c] = seq[i]; }
      int cur = seq[t], nxt = seq[t + 1];
      int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c;
      vector<double> A(nc, 0.0), B(nc, 0.0); int fut[25];
      for (int r = 0; r < 2 * N; r++) {
        for (int i = t + 2; i < 25; i++) fut[i] = rdig(); fut[t] = cur; fut[t + 1] = nxt;
        for (int k = 0; k < nc; k++) { int8_t bb[25]; memcpy(bb, b, 25); int s = gainAt(bb, cand[k], cur); bb[cand[k]] = cur; double v = s + playComp(bb, fut, t + 1); (r < N ? A : B)[k] += v; }
      }
      int ko = 0; for (int k = 1; k < nc; k++) if (A[k] > A[ko]) ko = k;
      auto idx = [&](int c) { for (int k = 0; k < nc; k++) if (cand[k] == c) return k; return 0; };
      int kh = idx(hpolicy(PH, b, cur, nxt)), ks = idx(hpolicy(SR, b, cur, nxt));
      rH += (B[ko] - B[kh]) / N; rS += (B[ko] - B[ks]) / N; agH += (kh == ko); agS += (ks == ko);
      rH2 += pow((B[ko] - B[kh]) / N, 2); n++;
    }
    double mH = rH / n, seH = sqrt(max(0.0, rH2 / n - mH * mH) / n);
    printf("move %2d  (empties %d)  regret: tuned-heur %.3f +-%.3f  simple-rule %.3f | oracle agrees: heur %.0f%% rule %.0f%%\n", m, 25 - t, mH, seH, rS / n, 100 * agH / n, 100 * agS / n); fflush(stdout);
  }
}
