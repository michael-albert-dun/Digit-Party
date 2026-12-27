// Parametrised baseline policy for signed Digit Party (the analogue of the 46-number rule of the standard game).
// score(cell c, value v=(m,s), next nx) = gain
//    + A[m][class(c)]                 position class: corner / edge / inner
//    + B[m]  * (#empty neighbours)
//    + C[m]  * (#filled neighbours of a different magnitude)
//    + O[m]  * (#filled neighbours of the same magnitude and opposite sign)   (on top of the -m already in the gain)
//    + (|nx|==m and some empty neighbour):  G1*m if nx has v's sign, G2*m if the opposite sign
// Layout of p[]: A 0..26, B 27..35, C 36..44, O 45..53, G1 54, G2 55.
#pragma once
#include "sg.h"
namespace sg {
const int NPAR = 56;
struct Par { double p[NPAR]; };
// parameter i is used only if its magnitude is <= D
static inline bool relevant(int i) { if (i >= 54) return true; int m = i < 27 ? i / 3 + 1 : (i - 27) % 9 + 1; return m <= D; }
static inline int cellClass(int c) { int r = c / C, q = c % C; int er = (r == 0 || r == R - 1), eq = (q == 0 || q == C - 1); return (er && eq) ? 0 : (er || eq) ? 1 : 2; }
static inline double hscore(const Par& P, const int8_t* b, int c, int v, int nx) {
  int m = abs(v), emp = 0, diff = 0, opp = 0, same = 0;
  for (int k = 0; k < NNB[c]; k++) { int w = b[NBR[c][k]]; if (!w) emp++; else if (abs(w) != m) diff++; else if ((w > 0) != (v > 0)) opp++; else same++; }
  double s = (same - opp) * pw(m);
  s += P.p[(m - 1) * 3 + cellClass(c)] + P.p[27 + m - 1] * emp + P.p[36 + m - 1] * diff + P.p[45 + m - 1] * opp;
  if (nx && abs(nx) == m && emp > 0) s += ((nx > 0) == (v > 0) ? P.p[54] : P.p[55]) * m;
  return s;
}
static inline int hchoose(const Par& P, const int8_t* b, int v, int nx) {
  int best = -1; double bs = -1e18;
  for (int c = 0; c < NC; c++) if (!b[c]) { double s = hscore(P, b, c, v, nx); if (s > bs) { bs = s; best = c; } }
  return best;
}
static void saveP(const Par& P, const char* f) { FILE* o = fopen(f, "w"); for (int i = 0; i < NPAR; i++) fprintf(o, "%.5f\n", P.p[i]); fclose(o); }
static bool loadP(Par& P, const char* f) { FILE* o = fopen(f, "r"); if (!o) return false; for (int i = 0; i < NPAR; i++) if (fscanf(o, "%lf", &P.p[i]) != 1) { fclose(o); return false; } fclose(o); return true; }
}
