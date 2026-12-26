// Hybrid player: hindsight-greedy with the corner bonus (see hindsight_player.cpp) while more than HYB_E cells are empty, then EXACT play (optimal probability of finishing with no equal pair, relabelling solver) from HYB_E empties on.
// env: HYB_E (default 9: about 5 s per game for the exact part), HYB_OBJ=prob (default; maximise the probability of zero) or len (maximise the expected survival length), HWC (default 0.05), HWE/HWA/HWB, HBE (default 25), HN, HPLY, ANTI_PARAMS.
// Output as the other players: "id naive policySurv playerSurv policyScore playerScore"; env SURV_LOG=file appends the game log (digits, player cells, policy cells).
#define NOMAIN_SURV
#define NOMAIN_H
#include "survival_exact.cpp"
#include "hindsight_player.cpp"
static int HYBE = 9;
static int hybMove(const int8_t* b, int t, int cur, int nxt) { int e = 25 - t; if (e == 1) { for (int c = 0; c < 25; c++) if (!b[c]) return c; } if (e <= HYBE) return exactSurvMove2(b, cur, nxt); return hindMove(b, t, cur, nxt); }
static int playHyb(const int* seq, bool hyb, int* score, char* cells = nullptr) {
  int8_t b[25] = {0}; int sc = 0, surv = 25;
  for (int i = 0; i < 25; i++) { int d = seq[i], nx = i < 24 ? seq[i + 1] : 0; int c = (hyb && surv == 25) ? hybMove(b, i, d, nx) : antiMove(PAR, b, d, nx); int g = gainAt(b, c, d); if (g > 0 && surv == 25) surv = i; sc += g; b[c] = d; if (cells) cells[i] = 'a' + c; }
  if (score) *score = sc; return surv;
}
int main(int argc, char** argv) {
  if (!getenv("ANTI_PARAMS")) setenv("ANTI_PARAMS", "best_zero.txt", 1);
  init(); initE(); initAdj(); initTR(); initHind(); loadParams(); WC = 0.05;
  if (getenv("HN")) HN = atoi(getenv("HN")); if (getenv("HPLY")) HPLY = atoi(getenv("HPLY")); if (getenv("HWC")) WC = atof(getenv("HWC")); if (getenv("HWA")) WA = atof(getenv("HWA")); if (getenv("HWB")) WB = atof(getenv("HWB")); if (getenv("HWE")) WE = atof(getenv("HWE")); if (getenv("HBE")) HBE = atoi(getenv("HBE"));
  if (getenv("HYB_E")) HYBE = atoi(getenv("HYB_E")); BIN = !(getenv("HYB_OBJ") && !strcmp(getenv("HYB_OBJ"), "len")); tabInit(getenv("SURV_MEMO_LOG2") ? atoi(getenv("SURV_MEMO_LOG2")) : 22);
  int g0 = atoi(argv[1]), g1 = atoi(argv[2]); int seq[25];
  for (int g = g0; g <= g1; g++) { mkseq(5000000 + g, seq); HT = 88172645463325252ULL + 7919ULL * g; int ps, as; char cp[26] = {0}, ca[26] = {0}; int p = playHyb(seq, false, &ps, cp); int a = playHyb(seq, true, &as, ca); printf("%d %d %d %d %d %d\n", g, naiveOpt(seq), p, a, ps, as); fflush(stdout);
    if (getenv("SURV_LOG")) { FILE* lf = fopen(getenv("SURV_LOG"), "a"); if (lf) { char sq[26]; for (int i = 0; i < 25; i++) sq[i] = '0' + seq[i]; sq[25] = 0; fprintf(lf, "%d %d %d %s %s %s\n", g, p, a, sq, ca, cp); fclose(lf); } } }
}
