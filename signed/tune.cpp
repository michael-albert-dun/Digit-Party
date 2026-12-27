// Tune the baseline by hill climbing with common random numbers. Resumable: reads/writes the params file.
//   tune PARAMS_FILE NTRAIN SEED0 SECONDS [STEP=0.5] [RNDSEED] [THREADS=1]
// Each step proposes THREADS candidate changes, scores them in parallel on the same games, and keeps the best if it beats the current rule.
// Training games use seeds SEED0..SEED0+NTRAIN-1; report held-out value on seeds 10^6.. at the end.
#include "heur.h"
#include <thread>
using namespace sg;
static uint64_t rs;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static double urand() { return (rnd() >> 11) * (1.0 / 9007199254740992.0); }
static vector<array<int8_t, 25>> SEQ;  // seeds -> sequences
static void mkseqs(vector<array<int8_t, 25>>& S, uint64_t s0, int n) {
  S.resize(n);
  for (int g = 0; g < n; g++) { uint64_t r = (s0 + g) * 0x9E3779B97F4A7C15ULL + 12345; auto nx = [&]() { r ^= r << 13; r ^= r >> 7; r ^= r << 17; return r; }; for (int i = 0; i < 10; i++) nx(); for (int i = 0; i < 25; i++) S[g][i] = SV[nx() % NSV]; }
}
static double evalP(const Par& P, const vector<array<int8_t, 25>>& S) {
  double tot = 0;
  for (auto& q : S) { int8_t b[25] = {0}; for (int t = 0; t < NC; t++) { int v = q[t], nx = t + 1 < NC ? q[t + 1] : 0; int c = hchoose(P, b, v, nx); tot += gainAt(b, c, v); b[c] = v; } }
  return tot / S.size();
}
int main(int argc, char** argv) {
  if (argc < 5) { fprintf(stderr, "usage: tune FILE NTRAIN SEED0 SECONDS [STEP RNDSEED]\n"); return 1; }
  const char* fn = argv[1]; int N = atoi(argv[2]); uint64_t s0 = strtoull(argv[3], 0, 10); double secs = atof(argv[4]);
  double step = argc > 5 ? atof(argv[5]) : 0.5; rs = (argc > 6 ? strtoull(argv[6], 0, 10) : time(0)) * 0x9E3779B97F4A7C15ULL + 7; for (int i = 0; i < 20; i++) rnd();
  init(5, 5, defaultD(), 1);
  Par P; if (!loadP(P, fn)) { for (int i = 0; i < NPAR; i++) P.p[i] = 0; for (int m = 0; m < 9; m++) P.p[27 + m] = 0.05; }
  mkseqs(SEQ, s0, N); vector<array<int8_t, 25>> H; mkseqs(H, 1000000, 4000);
  double cur = evalP(P, SEQ); fprintf(stderr, "start train %.3f held-out %.3f\n", cur, evalP(P, H));
  int T = argc > 7 ? max(1, atoi(argv[7])) : 1;
  auto t0 = chrono::steady_clock::now(); int it = 0, acc = 0;
  while (chrono::duration<double>(chrono::steady_clock::now() - t0).count() < secs) {
    vector<Par> Q(T, P); vector<double> val(T, -1e18);
    for (int t = 0; t < T; t++) { int k = 1 + rnd() % 3; for (int j = 0; j < k; j++) { int i; do i = rnd() % NPAR; while (!relevant(i)); Q[t].p[i] += (urand() * 2 - 1) * step; } }
    vector<thread> th;
    for (int t = 0; t < T; t++) th.emplace_back([&, t]() { val[t] = evalP(Q[t], SEQ); });
    for (auto& x : th) x.join();
    it += T; int bi = 0; for (int t = 1; t < T; t++) if (val[t] > val[bi]) bi = t;
    if (val[bi] > cur) { cur = val[bi]; P = Q[bi]; acc++; saveP(P, fn); }
  }
  fprintf(stderr, "%d trials, %d accepted: train %.3f held-out %.3f\n", it, acc, cur, evalP(P, H));
  return 0;
}
