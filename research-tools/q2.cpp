#define NOMAIN4
#include "midplay.cpp"
static double W4[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
static void show(const int8_t* b0, int cur, int nxt, int N) {
  int8_t b[25]; memcpy(b, b0, 25); int e = emptyCount(b), t = 25 - e;
  for (int r = 0; r < 5; r++) { for (int c = 0; c < 5; c++) printf("%c ", b[r * 5 + c] ? '0' + b[r * 5 + c] : '.'); printf("\n"); }
  printf("move %d, empties %d, current %d, next %d\n", t + 1, e, cur, nxt);
  double Q[25]; for (int c = 0; c < 25; c++) Q[c] = -1e9;
  if (e <= 7) { int8_t bc[25]; memcpy(bc, b, 25); memo.clear(); Vopt(bc, cur, nxt, Q); }
  else { int fut[25]; int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c; vector<double> S(nc, 0.0);
    for (int r = 0; r < N; r++) { for (int i = t + 2; i < 25; i++) fut[i] = rdig(); fut[t] = cur; fut[t + 1] = nxt;
      for (int k = 0; k < nc; k++) { int8_t bb[25]; memcpy(bb, b, 25); int s = gainAt(bb, cand[k], cur); bb[cand[k]] = cur; 
        int tot = 0; for (int tt = t + 1; tt < 25; tt++) { int ee = 25 - tt; int d = fut[tt], nx = tt < 24 ? fut[tt + 1] : 0; int c = compMove(getenv("MID") ? W4 : nullptr, bb, tt, d, nx); tot += gainAt(bb, c, d); bb[c] = d; } S[k] += s + tot; } }
    for (int k = 0; k < nc; k++) Q[cand[k]] = S[k] / N; }
  double best = -1e18; for (int c = 0; c < 25; c++) best = max(best, Q[c]);
  int hc = hpolicy(PH, b, cur, nxt), mc = midMove(W4, b, cur, nxt);
  printf("cell(r,c) gain  pot lib  gainNext  rule4score   Q-regret-vs-best%s\n", e <= 7 ? " (exact)" : " (rollout)");
  for (int c = 0; c < 25; c++) if (!b[c]) { int ps = 0; for (int j = 0; j < NN[c]; j++) if (b[NB[c][j]]) ps += b[NB[c][j]];
    double s = gainAt(b, c, cur) + W4[0] * ps + W4[1] * (CLS[c] == 1) + W4[5] * gainAt(b, c, nxt) + W4[6] * liberties(b, c, cur);
    printf("  (%d,%d)  %3d  %3d  %2d   %3d      %7.2f     %6.2f %s%s%s\n", c / 5, c % 5, gainAt(b, c, cur), ps, liberties(b, c, cur), gainAt(b, c, nxt), s, best - Q[c], c == mc ? " <-rule4" : "", c == hc ? " <-tunedheur" : "", Q[c] > best - 1e-9 ? " <-BEST" : ""); }
}
int main(int argc, char** argv) {
  init(); initE(); loadP(PH, "p1.txt"); rs = getenv("SEED") ? 88172645463325252ULL ^ (strtoull(getenv("SEED"),0,10) * 0x9E3779B97F4A7C15ULL) : 88172645463325252ULL; string mode = argv[1];
  if (mode == "regen") { int m = atoi(argv[2]), g = atoi(argv[3]); int t = m - 1; int seq[25]; mkseq(71000000ULL + (uint64_t)m * 1000000 + g, seq); int8_t b[25] = {0};
    for (int i = 0; i < t; i++) { int c = hpolicy(PH, b, seq[i], seq[i + 1]); b[c] = seq[i]; }
    show(b, seq[t], seq[t + 1], 4000); }
  else if (mode == "scan3") { int found = 0; for (int g = 0; g < 20000 && found < 4; g++) { int m = 23, t = 22; int seq[25]; mkseq(71000000ULL + (uint64_t)m * 1000000 + g, seq); int8_t b[25] = {0};
      for (int i = 0; i < t; i++) { int c = hpolicy(PH, b, seq[i], seq[i + 1]); b[c] = seq[i]; }
      int cur = seq[t], nxt = seq[t + 1]; int mg = 0; for (int c = 0; c < 25; c++) if (!b[c]) mg = max(mg, gainAt(b, c, cur)); if (mg) continue;
      int8_t bc[25]; memcpy(bc, b, 25); memo.clear(); double Q[25]; double V = Vopt(bc, cur, nxt, Q);
      int rc = ruleMove(QE[3], b, cur, nxt); int pc = -1, bp = 1e9; for (int c = 0; c < 25; c++) if (!b[c]) { int ps = 0; for (int j = 0; j < NN[c]; j++) ps += b[NB[c][j]]; if (ps < bp) { bp = ps; pc = c; } }
      if (Q[rc] > V - 1e-9 && V - Q[pc] > 1.5) { printf("g=%d\n", g); found++; } } }
  else if (mode == "board") { int8_t b[25]; for (int i = 0; i < 25; i++) b[i] = argv[2][i] == '.' ? 0 : argv[2][i] - '0'; show(b, atoi(argv[3]), atoi(argv[4]), 20000); }
}
