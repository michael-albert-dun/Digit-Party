#define NOMAIN2
#include "endgame.cpp"
struct Pos { int8_t b[25]; int cur, nxt; double Q[25]; double V; };
static vector<Pos> collect(int e, int n, uint64_t base) {
  vector<Pos> v;
  for (int g = 0; (int)v.size() < n; g++) {
    int seq[25]; mkseq(base + g, seq); Pos p; memset(p.b, 0, 25);
    int t = 0; for (; t < 25 - e; t++) { int c = hpolicy(PH, p.b, seq[t], seq[t + 1]); p.b[c] = seq[t]; }
    p.cur = seq[t]; p.nxt = (t + 1 < 25) ? seq[t + 1] : 0; canon(p.b); memo.clear();
    p.V = Vopt(p.b, p.cur, p.nxt, p.Q); v.push_back(p);
  }
  return v;
}
// rule: gain(cur) - a*gain(nxt) - b*(e-2)*pot/9 - g*emptyNbrs - dl*diffFilledNbrs + corner bonus ignored
static double R[5];
static int ruleMove(const double* q, const int8_t* b, int cur, int nxt) {
  int e = emptyCount(b); int best = -1; double bs = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) {
    int emp = 0, diff = 0; for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (!v) emp++; else if (v < 10 && v != cur) diff++; }
    double s = gainAt(b, c, cur) - q[0] * (e >= 2 ? gainAt(b, c, nxt) : 0) - q[1] * (e >= 3 ? e - 2 : 0) * pot(b, c) / 9.0 - q[2] * emp - q[3] * diff;
    if (s > bs + 1e-12) { bs = s; best = c; } }
  return best;
}
static double regret(const vector<Pos>& P, const double* q) { double r = 0; for (auto& p : P) r += p.V - p.Q[ruleMove(q, p.b, p.cur, p.nxt)]; return r / P.size(); }
#ifndef NOMAIN3
int main(int argc, char** argv) {
  init(); initE(); loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt");
  int emax = atoi(argv[1]); int n = atoi(argv[2]);
  for (int e = 3; e <= emax; e++) {
    vector<Pos> P = collect(e, n, 91000000ULL), T = collect(e, n, 92000000ULL);
    double q[4] = {1, 1, 0, 0}, best = regret(P, q), sig = 0.5;
    for (int it = 0; it < 3000; it++) { double r[4]; memcpy(r, q, sizeof r); for (int j = 0; j < 4; j++) if (trnd() % 2) r[j] += sig * gauss();
      double v = regret(P, r); if (v < best) { best = v; memcpy(q, r, sizeof r); } if (it % 300 == 299) sig *= 0.8; }
    double base[4] = {1, 1, 0, 0}, h = 0; for (auto& p : T) h += p.V - p.Q[hpolicy(PH, p.b, p.cur, p.nxt)];
    double pure[4] = {1, 0, 0, 0}, sim2[4] = {0, 1, 0, 0};
    printf("e=%d  tuned-heur regret %.3f | rule(a=1,b=1) %.3f | fitted %.3f train, %.3f test   a=%.2f b=%.2f g(empty)=%.2f d(diff)=%.2f\n", e, h / T.size(), regret(T, base), best, regret(T, q), q[0], q[1], q[2], q[3]);
    printf("      other simple: only next-digit term %.3f, only potential term %.3f\n", regret(T, pure), regret(T, sim2)); fflush(stdout);
  }
}
#endif
