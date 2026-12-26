// For logged games (results/hind_moves.txt, the hindsight-greedy player's cells): at the position with E empties (after 25-E moves, current and next digit known) compute the EXACT probability of surviving to the end under
// optimal online play (relabelling solver, BIN mode), plus board features.  Games that had already failed are skipped.  usage: autopsy_exact file first last E > out.tsv
// columns: id outcome(survival of the actual game) V hindsightBound meanSafe tight dead B adjEmpty cornerEmpty edgeEmpty innerEmpty
#include <chrono>
#define NOMAIN_SURV
#include "survival_exact.cpp"
#include "hindsight.h"
static uint64_t HT = 424242ULL; static inline uint64_t hr() { HT ^= HT << 13; HT ^= HT >> 7; HT ^= HT << 17; return HT; }
int main(int argc, char** argv) {
  setenv("ANTI_PARAMS", "best_zero.txt", 0); init(); initE(); initAdj(); initTR(); initHind(); loadParams(); BIN = true; tabInit(24);
  int lo = atoi(argv[2]), hi = atoi(argv[3]), E = atoi(argv[4]); FILE* f = fopen(argv[1], "r"); char dg[64], cp[64], cq[64]; int id, ps, as;
  while (fscanf(f, "%d %d %d %s %s %s", &id, &ps, &as, dg, cp, cq) == 6) { if (id < lo || id > hi) continue; int t = 25 - E; if (as < t) continue;   // alive after t moves (moves 0..t-1 made, all safe)
    int8_t b[25] = {0}; for (int i = 0; i < t; i++) b[cp[i] - 'a'] = dg[i] - '0'; int cur = dg[t] - '0', nxt = dg[t + 1] - '0';
    int8_t bc[25]; memcpy(bc, b, 25); canonB(bc); for (auto& en : TAB) { en.a = ~0ULL; en.b = ~0ULL; } TCOUNT = 0; double V = Vsurv2(bc, cur, nxt);
    // hindsight bound of the position: best cell for cur, N futures
    int N = 2000; double hb = 0; for (int c = 0; c < 25; c++) if (!b[c] && gainAt(b, c, cur) == 0) { int8_t b2[25]; memcpy(b2, b, 25); b2[c] = cur; int s = 0, dd[25]; for (int k = 0; k < N; k++) { dd[0] = nxt; for (int i = 1; i < E - 1; i++) dd[i] = 1 + hr() % 9; s += feasible(b2, dd, E - 1); } hb = max(hb, (double)s / N); }
    int tight = 0, dead = 0, adjE = 0, nE = 0, minS = 99; double sumS = 0; bool dsafe[10] = {0}; int ce = 0, ee = 0, ie = 0;
    for (int x = 0; x < 25; x++) if (!b[x]) { bool seen[10] = {0}; int ds = 0; for (int j = 0; j < NN[x]; j++) { int v = b[NB[x][j]]; if (v >= 1 && v <= 9 && !seen[v]) { seen[v] = 1; ds++; } } int sf = 9 - ds; nE++; sumS += sf; tight += (sf <= 1); dead += (sf == 0);
      for (int v = 1; v <= 9; v++) if (!seen[v]) dsafe[v] = 1; for (int j = 0; j < NN[x]; j++) if (NB[x][j] > x && !b[NB[x][j]]) adjE++; int r = x / 5, k = x % 5; int ed = (r == 0 || r == 4) + (k == 0 || k == 4); if (ed == 2) ce++; else if (ed == 1) ee++; else ie++; }
    int B = 0; for (int v = 1; v <= 9; v++) if (!dsafe[v]) B++;
    printf("%d\t%d\t%.5f\t%.4f\t%.3f\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", id, as == 25 ? 1 : 0, V, hb, sumS / nE, tight, dead, B, adjE, ce, ee, ie); fflush(stdout); }
}
