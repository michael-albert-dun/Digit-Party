// Hindsight-greedy player: for every free cell, estimate the probability that the game can still be finished with NO equal adjacent pair if the remaining digits were known in advance
// (sampled futures, one feasibility search each, the same futures for every candidate), and play the best cell (ties -> the anti-player policy's own choice).  Optimistic by construction (it is an upper bound on what any
// online strategy can get from the position), so it is compared with the policy and the search advisors on the same boards.
//   HPLY=1 (default): the cell for the current digit is chosen; the next digit (known) is treated as part of the hindsight future.
//   HPLY=2: the cell for the next digit is also chosen online (max over its cells), so only the digits after it are hindsight.
// Game log: env SURV_LOG=file appends one line per game: id policySurv playerSurv digits(25) playerCells(25 letters, a=cell 0 .. y=cell 24, row-major) policyCells(25)
// Structure bonus (from the autopsy: corners kept empty, no two adjacent empty cells, no blocked digit are worth a few points of success probability at the end): env HWC (per empty corner), HWA (per adjacent empty pair, subtracted), HWB (per blocked digit, subtracted), HBE (only while empties <= HBE); all default 0 = plain hindsight-greedy.
// env: HN futures per candidate (default 1000), HPLY, ANTI_PARAMS (tie-break policy, default best_zero.txt).  Output as the survival advisors: "id naive policySurv playerSurv policyScore playerScore".
#define NOMAIN_SURV
#include "survival_advisor.cpp"
#include "hindsight.h"
static int HN = 1000, HPLY = 1, HBE = 25; static double WC = 0.0, WA = 0.0, WB = 0.0, WE = 0.0;   // structure bonus: + WC per empty corner, - WA per pair of adjacent empty cells, - WB per blocked digit (after the move); applied while empties <= HBE; WE = bonus per empty edge (non-corner boundary) cell
static uint64_t HT = 88172645463325252ULL; static inline uint64_t hr() { HT ^= HT << 13; HT ^= HT >> 7; HT ^= HT << 17; return HT; }
static double hindEst(const int8_t* b, int k, const int* fixedD, int nf, const vector<int>& fut) {   // b board, k = empties, first nf digits fixed, rest from fut (k-nf digits per sample)
  int succ = 0, m = k - nf; int d[25]; for (int i = 0; i < nf; i++) d[i] = fixedD[i];
  for (int s = 0; s < HN; s++) { for (int i = 0; i < m; i++) d[nf + i] = fut[(size_t)s * 25 + i]; succ += feasible(b, d, k); }
  return (double)succ / HN;
}
static double structBonus(const int8_t* b2) {   // b2: board after the current digit is placed
  int ce = 0, ee = 0, adj = 0; bool safe[10] = {0};
  for (int x = 0; x < 25; x++) if (!b2[x]) { int r = x / 5, k = x % 5; { int ed = (r == 0 || r == 4) + (k == 0 || k == 4); if (ed == 2) ce++; else if (ed == 1) ee++; } bool seen[10] = {0}; for (int j = 0; j < NN[x]; j++) { int v = b2[NB[x][j]]; if (v >= 1 && v <= 9) seen[v] = 1; if (NB[x][j] > x && !b2[NB[x][j]]) adj++; } for (int v = 1; v <= 9; v++) if (!seen[v]) safe[v] = 1; }
  int B = 0, ne = 0; for (int x = 0; x < 25; x++) ne += !b2[x]; if (ne) for (int v = 1; v <= 9; v++) B += !safe[v];
  return WC * ce + WE * ee - WA * adj - WB * B;
}
static int hindMove(const int8_t* b, int t, int cur, int nxt) {
  int e = 25 - t; int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c; if (nc == 1) return cand[0];
  int pol = antiMove(PAR, b, cur, nxt);
  vector<int> fut((size_t)HN * 25); for (size_t i = 0; i < fut.size(); i++) fut[i] = 1 + hr() % 9;
  double bestv = -1, v[25]; int bk = -1;
  for (int k = 0; k < nc; k++) { int c = cand[k]; int8_t b2[25]; memcpy(b2, b, 25); if (gainAt(b2, c, cur) > 0) { v[k] = -1e9; continue; } b2[c] = cur;
    if (e == 2) { v[k] = (double)0; int dd[1] = {nxt}; vector<int> none; v[k] = hindEst(b2, 1, dd, 1, none); }
    else if (HPLY == 1) { int dd[1] = {nxt}; v[k] = hindEst(b2, e - 1, dd, 1, fut); }
    else { double bv = 0; for (int c2 = 0; c2 < 25; c2++) if (!b2[c2] && gainAt(b2, c2, nxt) == 0) { int8_t b3[25]; memcpy(b3, b2, 25); b3[c2] = nxt; double x = e - 2 == 0 ? 1.0 : hindEst(b3, e - 2, nullptr, 0, fut); bv = max(bv, x); } v[k] = bv; }
    if (e <= HBE) v[k] += structBonus(b2);
    if (v[k] > bestv) bestv = v[k]; }
  for (int k = 0; k < nc; k++) if (v[k] >= bestv - 1e-12 && cand[k] == pol) return pol;
  for (int k = 0; k < nc; k++) if (v[k] >= bestv - 1e-12) { bk = k; break; } return cand[bk];
}
static int playH(const int* seq, bool hind, int* score, char* cells = nullptr) {
  int8_t b[25] = {0}; int sc = 0, surv = 25;
  for (int i = 0; i < 25; i++) { int d = seq[i], nx = i < 24 ? seq[i + 1] : 0; int c = (hind && surv == 25) ? hindMove(b, i, d, nx) : antiMove(PAR, b, d, nx); int g = gainAt(b, c, d); if (g > 0 && surv == 25) surv = i; sc += g; b[c] = d; if (cells) cells[i] = 'a' + c; }
  if (score) *score = sc; return surv;
}
#ifndef NOMAIN_H
int main(int argc, char** argv) {
  if (!getenv("ANTI_PARAMS")) setenv("ANTI_PARAMS", "best_zero.txt", 1);
  init(); initE(); initAdj(); initHind(); loadParams(); if (getenv("HN")) HN = atoi(getenv("HN")); if (getenv("HPLY")) HPLY = atoi(getenv("HPLY")); if (getenv("HWC")) WC = atof(getenv("HWC")); if (getenv("HWA")) WA = atof(getenv("HWA")); if (getenv("HWB")) WB = atof(getenv("HWB")); if (getenv("HWE")) WE = atof(getenv("HWE")); if (getenv("HBE")) HBE = atoi(getenv("HBE"));
  int g0 = atoi(argv[1]), g1 = atoi(argv[2]); int seq[25];
  for (int g = g0; g <= g1; g++) { mkseq(5000000 + g, seq); HT = 88172645463325252ULL + 7919ULL * g; int ps, as; char cp[26] = {0}, ca[26] = {0}; int p = playH(seq, false, &ps, cp); int a = playH(seq, true, &as, ca); printf("%d %d %d %d %d %d\n", g, naiveOpt(seq), p, a, ps, as); fflush(stdout);
    if (getenv("SURV_LOG")) { FILE* lf = fopen(getenv("SURV_LOG"), "a"); if (lf) { char sq[26]; for (int i = 0; i < 25; i++) sq[i] = '0' + seq[i]; sq[25] = 0; fprintf(lf, "%d %d %d %s %s %s\n", g, p, a, sq, ca, cp); fclose(lf); } } }
}
#endif
