#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
int main(int argc, char** argv) {
  init(); initE(); loadP(PH, "p1.txt"); int e = atoi(argv[1]), n = atoi(argv[2]), N = atoi(argv[3]); uint64_t base = strtoull(argv[4], 0, 10); const char* out = argv[5];
  FILE* f = fopen(out, "w");
  for (int g = 0; g < n; g++) {
    int seq[25]; mkseq(base + g, seq); int8_t b[25] = {0};
    int t = 0; for (; t < 25 - e; t++) { int c = compMove(W4b, b, t, seq[t], seq[t + 1]); b[c] = seq[t]; }
    int cur = seq[t], nxt = seq[t + 1];
    rs = 0x9E3779B97F4A7C15ULL ^ (base * 31 + g * 7919 + 13 + (getenv("LS") ? strtoull(getenv("LS"),0,10) * 1000003ULL : 0)); for (int i = 0; i < 5; i++) rnd();
    int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c;
    vector<double> S(nc, 0.0); int fut[25];
    for (int r = 0; r < N; r++) { for (int i = t + 2; i < 25; i++) fut[i] = rdig(); fut[t] = cur; fut[t + 1] = nxt;
      for (int k = 0; k < nc; k++) { int8_t bb[25]; memcpy(bb, b, 25); int tot = gainAt(bb, cand[k], cur); bb[cand[k]] = cur;
        for (int tt = t + 1; tt < 25; tt++) { int d = fut[tt], nx = tt < 24 ? fut[tt + 1] : 0; int c = compMove(W4b, bb, tt, d, nx); tot += gainAt(bb, c, d); bb[c] = d; } S[k] += tot; } }
    char bs[26]; for (int i = 0; i < 25; i++) bs[i] = b[i] ? '0' + b[i] : '.'; bs[25] = 0;
    int mc = midMove(W4b, b, cur, nxt);
    for (int k = 0; k < nc; k++) fprintf(f, "%d,%d,%d,%d,%s,%d,%.4f,%d\n", g, e, cur, nxt, bs, cand[k], S[k] / N, cand[k] == mc);
  }
  fclose(f);
}
