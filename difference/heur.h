// Parametrised rule for Difference Digit Party (the analogue of the tuned rules of the other variants).
// For a candidate cell c and the digit d being placed (nx = the next digit, 0 if none):
//   score = gain(c,d)                                   points scored now
//         + A[d][class(c)]                              corner / edge / inner position bonus, per digit
//         + B[d]  * (#empty neighbours of c)            room left around the digit
//         + H1[d] * sum over empty neighbours e of c of  max_x gain'(e,x)            best follow-up score of each neighbour once d is on c
//         + H2[d] * sum over empty neighbours e of c of (max_x gain'(e,x) - max_x gain(e,x))   ... and its improvement
//         + WN    * best score available to nx on the board after d is placed on c  (two-step lookahead with the known next digit)
// where gain(e,x) is the score of x on empty cell e now and gain' the same after d has been placed on c.
// Layout of p[]: A 0..26 (d-1)*3+class, B 27..35, H1 36..44, WN 45, H2 46..54.
#pragma once
#include "dg.h"
namespace dg {
const int NPAR = 55;
struct Par { double p[NPAR]; };
static bool ADJ[25][25];
static int CLASS[25];
static void heurInit() {
  for (int i = 0; i < 25; i++) for (int j = 0; j < 25; j++) ADJ[i][j] = false;
  for (int i = 0; i < NC; i++) { for (int k = 0; k < NNB[i]; k++) ADJ[i][NBR[i][k]] = true; int r = i / C, q = i % C; int er = (r == 0 || r == R - 1), eq = (q == 0 || q == C - 1); CLASS[i] = (er && eq) ? 0 : (er || eq) ? 1 : 2; }
}
struct Ctx { int G[25][12]; int mx[25]; };
static inline void buildCtx(const int8_t* b, Ctx& X) {
  for (int c = 0; c < NC; c++) if (!b[c]) { int m = 0; for (int x = 1; x <= D; x++) { int g = gainAt(b, c, x); X.G[c][x] = g; if (g > m) m = g; } X.mx[c] = m; }
}
static inline double hscore(const Par& P, const int8_t* b, const Ctx& X, int c, int d, int nx) {
  int emp = 0; double h1 = 0, h2 = 0;
  for (int k = 0; k < NNB[c]; k++) {
    int e = NBR[c][k]; if (b[e]) continue; emp++;
    int m = 0; for (int x = 1; x <= D; x++) { int g = X.G[e][x] + PS[x][d]; if (g > m) m = g; }
    h1 += m; h2 += m - X.mx[e];
  }
  double s = X.G[c][d] + P.p[(d - 1) * 3 + CLASS[c]] + P.p[27 + d - 1] * emp + P.p[36 + d - 1] * h1 + P.p[46 + d - 1] * h2;
  if (nx && P.p[45] != 0) {
    int nb = 0;
    for (int e = 0; e < NC; e++) if (!b[e] && e != c) { int g = X.G[e][nx] + (ADJ[e][c] ? PS[nx][d] : 0); if (g > nb) nb = g; }
    s += P.p[45] * nb;
  }
  return s;
}
static inline int hchoose(const Par& P, const int8_t* b, int d, int nx) {
  Ctx X; buildCtx(b, X); int best = -1; double bs = -1e18;
  for (int c = 0; c < NC; c++) if (!b[c]) { double s = hscore(P, b, X, c, d, nx); if (s > bs) { bs = s; best = c; } }
  return best;
}
// starting point: the JS engine's rule (gain + 1.0 * AVG[d] * empties), AVG[d] = mean_x |x-d|
static void defaultP(Par& P) {
  for (int i = 0; i < NPAR; i++) P.p[i] = 0;
  for (int d = 1; d <= 9; d++) { double s = 0; for (int x = 1; x <= 9; x++) s += abs(x - d); P.p[27 + d - 1] = s / 9; }
}
static void saveP(const Par& P, const char* f) { FILE* o = fopen(f, "w"); for (int i = 0; i < NPAR; i++) fprintf(o, "%.5f\n", P.p[i]); fclose(o); }
static bool loadP(Par& P, const char* f) { FILE* o = fopen(f, "r"); if (!o) return false; for (int i = 0; i < NPAR; i++) P.p[i] = 0; for (int i = 0; i < NPAR; i++) if (fscanf(o, "%lf", &P.p[i]) != 1) break; fclose(o); return true; }
}
