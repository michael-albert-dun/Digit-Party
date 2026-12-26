// Autopsy of logged games (results/hind_moves.txt): replays each game of the hindsight-greedy player and, after every move, prints one TSV row:
//   id t outcome H B blocked_next dead tight meanSafe minSafe adjEmpty empties
// H = sampled hindsight probability of finishing with no pair (known next digit, N random futures after it); B = digits with no safe empty cell; dead = empty cells with 0 safe digits; tight = empty cells with <= 1 safe digit;
// meanSafe/minSafe = mean/min over empty cells of the number of digits that could still go there; adjEmpty = king-adjacent pairs of empty cells; outcome = survival of the game (25 = never a pair).  usage: autopsy file first last N > out.tsv
#define NOMAIN_SURV
#include "survival_advisor.cpp"
#include "hindsight.h"
static uint64_t HT = 1234567ULL; static inline uint64_t hr() { HT ^= HT << 13; HT ^= HT >> 7; HT ^= HT << 17; return HT; }
int main(int argc, char** argv) {
  setenv("ANTI_PARAMS", "best_zero.txt", 0); init(); initE(); initAdj(); initHind(); loadParams(); int N = argc > 4 ? atoi(argv[4]) : 600; int lo = atoi(argv[2]), hi = atoi(argv[3]);
  FILE* f = fopen(argv[1], "r"); char dg[64], cp[64], cq[64]; int id, ps, as;
  while (fscanf(f, "%d %d %d %s %s %s", &id, &ps, &as, dg, cp, cq) == 6) { if (id < lo || id > hi) continue; int8_t b[25] = {0};
    for (int t = 0; t < 25; t++) { int d = dg[t] - '0', c = cp[t] - 'a'; int g = gainAt(b, c, d); b[c] = d; int e = 24 - t; double H = 0; int nxtd = t < 24 ? dg[t + 1] - '0' : 0;
      if (g > 0) { H = 0; } else if (e == 0) H = 1; else { int succ = 0, dd[25]; for (int s = 0; s < N; s++) { dd[0] = nxtd; for (int i = 1; i < e; i++) dd[i] = 1 + hr() % 9; succ += feasible(b, dd, e); } H = (double)succ / N; }
      // features
      int saf[25], nE = 0, dead = 0, tight = 0, minS = 99, sumS = 0, adjE = 0; bool digitSafe[10] = {0};
      for (int x = 0; x < 25; x++) if (!b[x]) { bool seen[10] = {0}; int ds = 0; for (int j = 0; j < NN[x]; j++) { int v = b[NB[x][j]]; if (v >= 1 && v <= 9 && !seen[v]) { seen[v] = 1; ds++; } }
        int sf = 9 - ds; nE++; sumS += sf; minS = min(minS, sf); dead += (sf == 0); tight += (sf <= 1); for (int v = 1; v <= 9; v++) if (!seen[v]) digitSafe[v] = 1; for (int j = 0; j < NN[x]; j++) if (NB[x][j] > x && !b[NB[x][j]]) adjE++; }
      int B = 0; for (int v = 1; v <= 9; v++) if (!digitSafe[v] && nE > 0) B++;
      int blockedNext = (t < 24 && nE > 0 && !digitSafe[nxtd]) ? 1 : 0;
      printf("%d\t%d\t%d\t%.4f\t%d\t%d\t%d\t%d\t%.3f\t%d\t%d\t%d\n", id, t, as, H, B, blockedNext, dead, tight, nE ? (double)sumS / nE : 0.0, nE ? minS : 0, adjE, nE);
      if (g > 0) break; } }
}
