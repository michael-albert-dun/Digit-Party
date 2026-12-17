#define NOMAIN3
#include "fit.cpp"
static const double QE[7][4] = {{0,0,0,0},{0,0,0,0},{1,0,0,0},{0.39,0.55,-0.64,0.30},{0.35,0.21,-0.03,0.17},{0.23,0.38,-0.04,0.34},{0.05,0.19,-0.04,0.19}};
static int LO = 9, HI = 21;  // moves (1-indexed) where the midgame rule applies
const int NF = 10;  // weights: pot, edge, corner, d*ndiff, ndiff, gainnext, lib, nemp, d*nemp, d*nsame
static double W[NF];
static int liberties(const int8_t* b, int c, int d) {
  bool seen[25] = {0}, lib[25] = {0}; int st[25], sp = 0;
  for (int k = 0; k < NN[c]; k++) { int v = NB[c][k]; if (b[v] == d && !seen[v]) { seen[v] = 1; st[sp++] = v; } }
  while (sp) { int x = st[--sp]; for (int k = 0; k < NN[x]; k++) { int y = NB[x][k]; if (y == c) continue; if (b[y] == d && !seen[y]) { seen[y] = 1; st[sp++] = y; } else if (!b[y]) lib[y] = 1; } }
  int n = 0; for (int i = 0; i < 25; i++) n += lib[i]; return n;
}
static int midMove(const double* w, const int8_t* b, int cur, int nxt) {
  int best = -1; double bs = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) {
    int same = 0, emp = 0, diff = 0, ps = 0;
    for (int j = 0; j < NN[c]; j++) { int v = b[NB[c][j]]; if (!v) emp++; else { ps += v; if (v == cur) same++; else diff++; } }
    double s = gainAt(b, c, cur) + w[0] * (getenv("AVG") ? 6.0 * ps / NN[c] : (double)ps) + w[1] * (CLS[c] == 1) + w[2] * (CLS[c] == 0) + w[3] * cur * diff + w[4] * diff + w[5] * gainAt(b, c, nxt)
             + w[6] * liberties(b, c, cur) + w[7] * emp + w[8] * cur * emp + w[9] * cur * same;
    if (s > bs + 1e-12) { bs = s; best = c; } }
  return best;
}
static int compMove(const double* w, const int8_t* b, int t, int cur, int nxt) {
  int e = 25 - t;
  if (e <= 6 && e >= 2) return ruleMove(QE[e], b, cur, nxt);
  if (e == 1) { for (int c = 0; c < 25; c++) if (!b[c]) return c; }
  int m = t + 1; if (w && m >= LO && m <= HI) return midMove(w, b, cur, nxt);
  return hpolicy(PH, b, cur, nxt);
}
double evalW(const double* w, uint64_t s0, int n, double* se = nullptr) {
  double tot = 0, t2 = 0; int seq[25];
  for (int g = 0; g < n; g++) { mkseq(s0 + g, seq); int8_t b[25] = {0}; int sc = 0;
    for (int t = 0; t < 25; t++) { int d = seq[t], nx = t < 24 ? seq[t + 1] : 0; int c = compMove(w, b, t, d, nx); sc += gainAt(b, c, d); b[c] = d; }
    tot += sc; t2 += (double)sc * sc; }
  double m = tot / n; if (se) *se = sqrt((t2 / n - m * m) / n); return m;
}
#ifndef NOMAIN4
int main(int argc, char** argv) {
  init(); initE(); loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt");
  string mode = argv[1]; LO = atoi(argv[2]); HI = atoi(argv[3]);
  double w[NF] = {0}; 
  if (mode == "base") { printf("composite baseline (no midgame rule): %.3f\n", evalW(nullptr, 5000000, 200000)); return 0; }
  // mode tune: argv[4] = mask string of NF chars, argv[5] iters ; initial from regression
  double init0[NF] = {getenv("AVG") ? -0.12 : -0.18, 0.16, 0, -0.11, 0.13, -0.15, 0.17, 0, 0, 0};
  memcpy(w, init0, sizeof w);
  const char* mk = argv[4]; int iters = atoi(argv[5]); int n = 20000;
  for (int j = 0; j < NF; j++) if (mk[j] == '0') w[j] = 0;
  double best = evalW(w, 1000000, n), sig = 0.15;
  for (int it = 0; it < iters; it++) {
    double r[NF]; memcpy(r, w, sizeof r);
    for (int j = 0; j < NF; j++) if (mk[j] == '1' && trnd() % 3 == 0) r[j] += sig * gauss();
    double v = evalW(r, 1000000, n); if (v > best) { best = v; memcpy(w, r, sizeof w); }
    if (it % 150 == 149) sig = max(0.02, sig * 0.9);
  }
  double se, m = evalW(w, 5000000, 200000, &se), b0 = evalW(nullptr, 5000000, 200000);
  printf("mask %s moves %d-%d: heldout %.3f (baseline %.3f, gain %+.3f)  w=", mk, LO, HI, m, b0, m - b0);
  for (int j = 0; j < NF; j++) printf(" %.3f", w[j]); printf("\n");
}
#endif
