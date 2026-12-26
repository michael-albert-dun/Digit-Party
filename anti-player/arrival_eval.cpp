// Variance-reduced evaluation of a hindsight-player variant: play each game with the variant until E empties remain (default 8), then compute the EXACT probability of surviving to the end with optimal play from that position
// (0 if the game has already failed).  The mean over games measures the quality of the middle game much more sharply than the win/lose outcome of the whole game (per-game spread about 0.1 instead of 0.47).
// usage: arrival_eval first last [E=8]   -> lines "id V".  env: HWC HWA HWB HBE HN HPLY (variant), ANTI_PARAMS, same boards/futures seeding as hindsight_player.
#define NOMAIN_SURV
#define NOMAIN_H
#include "survival_exact.cpp"
#include "hindsight_player.cpp"
int main(int argc, char** argv) {
  if (!getenv("ANTI_PARAMS")) setenv("ANTI_PARAMS", "best_zero.txt", 1);
  init(); initE(); initAdj(); initTR(); initHind(); loadParams(); BIN = true; tabInit(22);
  if (getenv("HN")) HN = atoi(getenv("HN")); if (getenv("HPLY")) HPLY = atoi(getenv("HPLY")); if (getenv("HWC")) WC = atof(getenv("HWC")); if (getenv("HWA")) WA = atof(getenv("HWA")); if (getenv("HWB")) WB = atof(getenv("HWB")); if (getenv("HWE")) WE = atof(getenv("HWE")); if (getenv("HBE")) HBE = atoi(getenv("HBE"));
  int g0 = atoi(argv[1]), g1 = atoi(argv[2]), E = argc > 3 ? atoi(argv[3]) : 8; int seq[25];
  for (int g = g0; g <= g1; g++) { mkseq(5000000 + g, seq); HT = 88172645463325252ULL + 7919ULL * g; int8_t b[25] = {0}; bool failed = false;
    for (int t = 0; t < 25 - E && !failed; t++) { int d = seq[t], nx = seq[t + 1]; int c = hindMove(b, t, d, nx); if (gainAt(b, c, d) > 0) failed = true; b[c] = d; }
    double V = 0; if (!failed) { int8_t bc[25]; memcpy(bc, b, 25); canonB(bc); for (auto& en : TAB) { en.a = ~0ULL; en.b = ~0ULL; } TCOUNT = 0; V = Vsurv2(bc, seq[25 - E], seq[26 - E]); }
    printf("%d %.5f\n", g, V); fflush(stdout); }
}
