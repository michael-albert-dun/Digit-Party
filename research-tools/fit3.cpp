#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
struct P3 { int8_t b[25]; int cur, nxt; double Q[25]; double best; };
static vector<P3> collect3(int e, int n, uint64_t base, int N) {
  vector<P3> v;
  for (int g = 0; (int)v.size() < n; g++) {
    int seq[25]; mkseq(base + g, seq); P3 p; memset(p.b, 0, 25);
    int t = 0; for (; t < 25 - e; t++) { int c = compMove(W4b, p.b, t, seq[t], seq[t + 1]); p.b[c] = seq[t]; }
    p.cur = seq[t]; p.nxt = seq[t + 1];
    rs = 0x9E3779B97F4A7C15ULL ^ (base * 31 + g * 7919 + 13); for (int i = 0; i < 5; i++) rnd();
    int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!p.b[c]) cand[nc++] = c;
    vector<double> S(nc, 0.0); int fut[25];
    for (int r = 0; r < N; r++) { for (int i = t + 2; i < 25; i++) fut[i] = rdig(); fut[t] = p.cur; fut[t + 1] = p.nxt;
      for (int k = 0; k < nc; k++) { int8_t bb[25]; memcpy(bb, p.b, 25); int tot = gainAt(bb, cand[k], p.cur); bb[cand[k]] = p.cur;
        for (int tt = t + 1; tt < 25; tt++) { int d = fut[tt], nx = tt < 24 ? fut[tt + 1] : 0; int c = compMove(W4b, bb, tt, d, nx); tot += gainAt(bb, c, d); bb[c] = d; } S[k] += tot; } }
    for (int c = 0; c < 25; c++) p.Q[c] = -1e9; p.best = -1e18;
    for (int k = 0; k < nc; k++) { p.Q[cand[k]] = S[k] / N; p.best = max(p.best, p.Q[cand[k]]); }
    v.push_back(p);
  }
  return v;
}
static double regretRule(const vector<P3>& P, const double* q) { double r = 0; for (auto& p : P) r += p.best - p.Q[ruleMove(q, p.b, p.cur, p.nxt)]; return r / P.size(); }
static double regretFn(const vector<P3>& P, int kind) { double r = 0; for (auto& p : P) { int c = kind == 0 ? midMove(W4b, p.b, p.cur, p.nxt) : hpolicy(PH, p.b, p.cur, p.nxt); r += p.best - p.Q[c]; } return r / P.size(); }
int main(int argc, char** argv) {
  init(); initE(); loadP(PH, "p1.txt"); int n = atoi(argv[1]), N = atoi(argv[2]); int e0 = atoi(argv[3]), e1 = atoi(argv[4]);
  for (int e = e0; e <= e1; e++) {
    vector<P3> TR = collect3(e, n, 93000000ULL + e * 1000000ULL, N), TE = collect3(e, n, 94000000ULL + e * 1000000ULL, N);
    double q[4] = {0.3, 0.3, 0, 0.2}, best = regretRule(TR, q), sig = 0.4;
    for (int it = 0; it < 4000; it++) { double r[4]; memcpy(r, q, sizeof r); for (int j = 0; j < 4; j++) if (trnd() % 2) r[j] += sig * gauss();
      double v = regretRule(TR, r); if (v < best) { best = v; memcpy(q, r, sizeof r); } if (it % 400 == 399) sig *= 0.8; }
    printf("e=%d test regret: fitted rule %.3f (train %.3f) | current midgame rule %.3f | tuned heuristic %.3f   q=%.2f %.2f %.2f %.2f\n", e, regretRule(TE, q), best, regretFn(TE, 0), regretFn(TE, 1), q[0], q[1], q[2], q[3]); fflush(stdout);
  }
}
