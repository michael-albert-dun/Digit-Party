// Fit the 55-number rule to advisor labels by minimising regret (best advisor value - advisor value of the rule's cell).
//   fit LABELS PARAMS_IN PARAMS_OUT SECONDS [THREADS=1] [STEP=0.3] [RNDSEED] [MINIBATCH=20000] [EMIN=0] [EMAX=99]
// EMIN/EMAX restrict both training and test positions to that range of empty cells (for phase-specific rules).
// Every step scores the current rule and THREADS candidates on one random minibatch of training positions (so big label files stay fast).
// Labels: lines "id e cur nxt board25 Q25". Games with even id are training, odd id are held out. Parallel hill climbing.
#include "heur.h"
#include <thread>
using namespace dg;
struct Pos { int8_t b[25]; int8_t cur, nxt, e; float Q[25]; float best; };
static vector<Pos> TRNS, TE;
static uint64_t rs;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static double urand() { return (rnd() >> 11) * (1.0 / 9007199254740992.0); }
static double regretIdx(const Par& P, const vector<Pos>& S, const vector<int>& idx) { double t = 0; for (int i : idx) { const Pos& p = S[i]; int c = hchoose(P, p.b, p.cur, p.nxt); t += p.best - p.Q[c]; } return idx.empty() ? 0 : t / idx.size(); }
static double regret(const Par& P, const vector<Pos>& S, int emin = 0, int emax = 99, double* agree = nullptr, int* cnt = nullptr) {
  double tot = 0; int n = 0, ok = 0;
  for (auto& p : S) { if (p.e < emin || p.e > emax) continue; int c = hchoose(P, p.b, p.cur, p.nxt); tot += p.best - p.Q[c]; n++; if (p.Q[c] >= p.best - 1e-6) ok++; }
  if (agree) *agree = n ? (double)ok / n : 0; if (cnt) *cnt = n; return n ? tot / n : 0;
}
int main(int argc, char** argv) {
  if (argc < 5) { fprintf(stderr, "usage: fit LABELS IN OUT SECONDS [THREADS STEP RNDSEED]\n"); return 1; }
  init(5, 5, defaultD()); heurInit();
  int EMIN = argc > 9 ? atoi(argv[9]) : 0, EMAX = argc > 10 ? atoi(argv[10]) : 99;
  FILE* f = fopen(argv[1], "r"); if (!f) return 1; char line[4096];
  while (fgets(line, sizeof line, f)) {
    Pos p; long id; int e, cur, nxt; char* s = line; int k;
    if (sscanf(s, "%ld %d %d %d%n", &id, &e, &cur, &nxt, &k) < 4) continue; s += k; p.e = e; p.cur = cur; p.nxt = nxt;
    for (int i = 0; i < 25; i++) { int v, kk; sscanf(s, "%d%n", &v, &kk); s += kk; p.b[i] = v; }
    p.best = -1e9; for (int i = 0; i < 25; i++) { float q; int kk; sscanf(s, "%f%n", &q, &kk); s += kk; p.Q[i] = q; if (!p.b[i] && q > p.best) p.best = q; }
    if (p.e < EMIN || p.e > EMAX) continue;
    (id % 2 ? TE : TRNS).push_back(p);
  }
  Par P; if (!loadP(P, argv[2])) { fprintf(stderr, "no params\n"); return 1; }
  double secs = atof(argv[4]); int T = argc > 5 ? max(1, atoi(argv[5])) : 1; double step = argc > 6 ? atof(argv[6]) : 0.3;
  rs = (argc > 7 ? strtoull(argv[7], 0, 10) : time(0)) * 0x9E3779B97F4A7C15ULL + 7; for (int i = 0; i < 20; i++) rnd();
  int MB = argc > 8 ? atoi(argv[8]) : 20000;
  fprintf(stderr, "positions train %zu test %zu; start regret train %.4f test %.4f\n", TRNS.size(), TE.size(), regret(P, TRNS), regret(P, TE));
  auto t0 = chrono::steady_clock::now(); int it = 0, acc = 0; double nextRep = 600;
  auto el = [&]() { return chrono::duration<double>(chrono::steady_clock::now() - t0).count(); };
  while (el() < secs) {
    if (el() >= nextRep) { fprintf(stderr, "[fit %.0f min] %d trials, %d accepted\n", el() / 60, it, acc); nextRep += 600; }
    vector<int> idx; if ((int)TRNS.size() <= MB) { idx.resize(TRNS.size()); for (size_t i = 0; i < idx.size(); i++) idx[i] = i; } else { idx.resize(MB); for (int i = 0; i < MB; i++) idx[i] = rnd() % TRNS.size(); }
    vector<Par> Q(T, P); vector<double> val(T, 1e18);
    for (int t = 0; t < T; t++) { int k = 1 + rnd() % 3; for (int j = 0; j < k; j++) { int i; i = rnd() % NPAR; Q[t].p[i] += (urand() * 2 - 1) * step; } }
    double cur = 0; vector<thread> th; th.emplace_back([&]() { cur = regretIdx(P, TRNS, idx); });
    for (int t = 0; t < T; t++) th.emplace_back([&, t]() { val[t] = regretIdx(Q[t], TRNS, idx); });
    for (auto& x : th) x.join();
    it += T; int bi = 0; for (int t = 1; t < T; t++) if (val[t] < val[bi]) bi = t;
    if (val[bi] < cur) { P = Q[bi]; acc++; }
  }
  saveP(P, argv[3]);
  double ag; int n;
  fprintf(stderr, "%d trials, %d accepted: regret train %.4f test %.4f\n", it, acc, regret(P, TRNS), regret(P, TE, 0, 99, &ag, &n));
  int lo[] = {2, 7, 12, 17, 22}, hi[] = {6, 11, 16, 21, 25};
  for (int g = 0; g < 5; g++) { double a; int c; double r = regret(P, TE, lo[g], hi[g], &a, &c); fprintf(stderr, "  test, %2d-%2d empties: %6d positions, regret %.3f, rule picks an advisor-best cell %.1f%%\n", lo[g], hi[g], c, r, 100 * a); }
  return 0;
}
