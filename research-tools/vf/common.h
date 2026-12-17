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

const int NFE = 11;
static void feats(const int8_t* b, double* f) {
  for (int i = 0; i < NFE; i++) f[i] = 0;
  int regionSeen[25] = {0}; int ecount = 0;
  for (int c = 0; c < 25; c++) if (!b[c]) {
    ecount++; int cnt[10] = {0}, filled = 0, emp = 0, pot = 0;
    for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (!v) emp++; else { cnt[v]++; filled++; pot += v; } }
    int m1 = 0, m2 = 0, dist = 0; for (int d = 1; d <= 9; d++) if (cnt[d]) { dist++; m1 = max(m1, d * cnt[d]); m2 = max(m2, d * (cnt[d] - 1)); }
    f[0] += pot; f[1] += emp * 0.5; f[2] += m1; f[3] += m1 * m1 / 10.0; f[4] += (filled >= 2); f[5] += dist; f[6] += emp * emp; f[8] += (filled == 0); f[9] += m2; f[10] += (emp == 0);
  }
  // largest connected empty region
  int best = 0; bool vis[25] = {0};
  for (int c = 0; c < 25; c++) if (!b[c] && !vis[c]) { int st[25], sp = 0, sz = 0; st[sp++] = c; vis[c] = 1;
    while (sp) { int x = st[--sp]; sz++; for (int k = 0; k < NN[x]; k++) { int y = NB[x][k]; if (!b[y] && !vis[y]) { vis[y] = 1; st[sp++] = y; } } }
    best = max(best, sz); }
  f[7] = best;
}
static double VW[26][NFE + 1]; static bool VLOAD = false;
static void loadV(const char* fn) { FILE* fp = fopen(fn, "r"); for (int e = 0; e < 26; e++) for (int i = 0; i <= NFE; i++) if (fscanf(fp, "%lf", &VW[e][i]) != 1) VW[e][i] = 0; fclose(fp); VLOAD = true; }
static double Vval(const int8_t* b, int e) { if (e <= 0) return 0; double f[NFE]; feats(b, f); double s = VW[e][NFE]; for (int i = 0; i < NFE; i++) s += VW[e][i] * f[i]; return s; }
// 2-ply policy: place cur, then best use of known nxt, then V at the leaf
static int vfMove(const int8_t* b, int t, int cur, int nxt) {
  int e = 25 - t; int best = -1; double bs = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) { int8_t b1[25]; memcpy(b1, b, 25); int g1 = gainAt(b1, c, cur); b1[c] = cur; double v;
    if (e == 1 || nxt == 0) v = 0; else if (e == 2) { int c2 = -1; for (int x = 0; x < 25; x++) if (!b1[x]) c2 = x; v = gainAt(b1, c2, nxt); }
    else { v = -1e18; for (int c2 = 0; c2 < 25; c2++) if (!b1[c2]) { int g2 = gainAt(b1, c2, nxt); b1[c2] = nxt; double w = g2 + Vval(b1, e - 2); b1[c2] = 0; if (w > v) v = w; } }
    double s = g1 + v; if (s > bs + 1e-12) { bs = s; best = c; } }
  return best; }
