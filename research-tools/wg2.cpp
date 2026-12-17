#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
static double WN[8]; static int E0 = 7, E1 = 8;   // weights: gain,gainN,pot_e,emp,diff,nextLoss,minPotAfter,lostOtherK
static int newRule(const int8_t* b, int cur, int nxt) {
  int e = emptyCount(b); int E[25], ne = 0; for (int c = 0; c < 25; c++) if (!b[c]) E[ne++] = c;
  int gN[25]; for (int c = 0; c < 25; c++) gN[c] = b[c] ? 0 : gainAt(b, c, nxt);
  int potc[25]; for (int c = 0; c < 25; c++) { int s = 0; for (int k = 0; k < NN[c]; k++) s += b[NB[c][k]]; potc[c] = s; }
  int gNall = 0; for (int i = 0; i < ne; i++) gNall = max(gNall, gN[E[i]]);
  double kk = 1 - pow(8.0 / 9.0, e - 1); int best = -1; double bs = -1e18;
  for (int i = 0; i < ne; i++) { int c = E[i]; int emp = 0, diff = 0, pot = 0, cnt[10] = {0};
    for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (!v) emp++; else { pot += v; cnt[v]++; if (v != cur) diff++; } }
    bool adj[25] = {0}; for (int k = 0; k < NN[c]; k++) adj[NB[c][k]] = 1;
    int gNa = 0, minp = 1000; bool any = false;
    for (int j = 0; j < ne; j++) { int c2 = E[j]; if (c2 == c) continue; any = true; gNa = max(gNa, gN[c2] + ((cur == nxt && adj[c2]) ? nxt : 0)); minp = min(minp, potc[c2] + (adj[c2] ? cur : 0)); }
    if (!any) { gNa = 0; minp = 0; }
    int lost = 0; for (int d = 1; d <= 9; d++) if (d != cur) lost = max(lost, d * cnt[d]);
    double s = WN[0] * gainAt(b, c, cur) + WN[1] * gainAt(b, c, nxt) + WN[2] * (e - 2) * pot / 9.0 + WN[3] * emp + WN[4] * diff + WN[5] * (gNall - gNa) + WN[6] * minp + WN[7] * lost * kk;
    if (s > bs + 1e-12) { bs = s; best = c; } }
  return best;
}
static int newMove(const int8_t* b, int t, int d, int nx) { int e = 25 - t; if (e >= E0 && e <= E1) return newRule(b, d, nx); return compMove(W4b, b, t, d, nx); }
int main(int argc, char** argv) {
  init(); initE(); loadP(PH, "p1.txt"); int G = atoi(argv[1]); E0 = atoi(argv[2]); E1 = atoi(argv[3]); for (int i = 0; i < 8; i++) WN[i] = atof(argv[4 + i]);
  double S0 = 0, S1 = 0, D = 0, D2 = 0; int seq[25];
  for (int g = 0; g < G; g++) { mkseq(5000000 + g, seq); int8_t a[25] = {0}, b[25] = {0}; int s0 = 0, s1 = 0;
    for (int t = 0; t < 25; t++) { int d = seq[t], nx = t < 24 ? seq[t + 1] : 0; int c0 = compMove(W4b, a, t, d, nx); s0 += gainAt(a, c0, d); a[c0] = d; int c1 = newMove(b, t, d, nx); s1 += gainAt(b, c1, d); b[c1] = d; }
    S0 += s0; S1 += s1; double df = s1 - s0; D += df; D2 += df * df; }
  double m = D / G; printf("rule e=%d..%d: current %.3f  new %.3f  diff %+.3f +- %.3f\n", E0, E1, S0 / G, S1 / G, m, sqrt((D2 / G - m * m) / G));
}
