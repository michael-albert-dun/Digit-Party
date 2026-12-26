// Survival advisor with the faster exact solver (digit relabelling + board symmetries, survival_exact.cpp): exact expectimax from SURV_EXACT_MAX empties downwards (default 9; the earlier advisor used 7).
// Game log: with env SURV_LOG=file, one line per game is appended:  id policySurv advisorSurv digits(25) advisorCells(25 letters, a=cell 0 .. y=cell 24, row-major) policyCells(25)
// Same output format as survival_advisor:  survival_advisor_x first last  ->  "id naive policySurv advisorSurv policyScore advisorScore"  (same boards and seeds; env MAXFUT, ANTI_PARAMS, SURV_EXACT_MAX, SURV_MEMO_LOG2).
#define NOMAIN_SURV
#include "survival_exact.cpp"
static int XMAX = 9;
static int adviseSurvX(const int8_t* b, int t, int cur, int nxt) { int e = 25 - t; if (e == 1) { for (int c = 0; c < 25; c++) if (!b[c]) return c; } if (e <= XMAX) return exactSurvMove2(b, cur, nxt); return survSearch(b, t, cur, nxt); }
static int playSurvX(const int* seq, bool advisor, int* score, char* cells = nullptr) {
  int8_t b[25] = {0}; int sc = 0, surv = 25;
  for (int i = 0; i < 25; i++) { int d = seq[i], nx = i < 24 ? seq[i + 1] : 0; int c = (advisor && surv == 25) ? adviseSurvX(b, i, d, nx) : antiMove(PAR, b, d, nx); int g = gainAt(b, c, d); if (g > 0 && surv == 25) surv = i; sc += g; b[c] = d; if (cells) cells[i] = 'a' + c; }
  if (score) *score = sc; return surv;
}
#ifndef NOMAIN_X
int main(int argc, char** argv) {
  if (!getenv("ANTI_PARAMS")) setenv("ANTI_PARAMS", "best_zero.txt", 1);
  init(); initE(); initAdj(); initTR(); loadParams(); if (getenv("MAXFUT")) MAXFUT = atoi(getenv("MAXFUT")); if (getenv("SURV_EXACT_MAX")) XMAX = atoi(getenv("SURV_EXACT_MAX"));
  tabInit(getenv("SURV_MEMO_LOG2") ? atoi(getenv("SURV_MEMO_LOG2")) : 24);   // 2^24 entries x 24 bytes = 400 MB per process; the table is cleared before every exact solve
  int g0 = atoi(argv[1]), g1 = atoi(argv[2]); int seq[25];
  for (int g = g0; g <= g1; g++) { mkseq(5000000 + g, seq); rs = (uint64_t)(g + 77) * 0x9E3779B97F4A7C15ULL + 1; for (int i = 0; i < 10; i++) rnd();
    int ps, as; char cp[26] = {0}, ca[26] = {0}; int p = playSurvX(seq, false, &ps, cp); int a = playSurvX(seq, true, &as, ca); printf("%d %d %d %d %d %d\n", g, naiveOpt(seq), p, a, ps, as); fflush(stdout);
    if (getenv("SURV_LOG")) { FILE* lf = fopen(getenv("SURV_LOG"), "a"); if (lf) { char sq[26]; for (int i = 0; i < 25; i++) sq[i] = '0' + seq[i]; sq[25] = 0; fprintf(lf, "%d %d %d %s %s %s\n", g, p, a, sq, ca, cp); fclose(lf); } } }
}
#endif
