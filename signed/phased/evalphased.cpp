// Mean game score of a phase-split rule: three single rules chosen by the number of empty cells before the move
// (phase 0: >= HI1 empties, phase 1: LO2..HI1-1, phase 2: < LO2). Paired with a single rule on the same sequences.
//   evalphased EARLY MID LATE SINGLE NGAMES SEED0 [HI1=17] [LO2=8]     (held-out seeds are 1000000..)
#include "../heur.h"
using namespace sg;
static uint64_t seqrs;
static void mkseq(uint64_t id, int8_t* q) { uint64_t r = id * 0x9E3779B97F4A7C15ULL + 12345; auto nx = [&]() { r ^= r << 13; r ^= r >> 7; r ^= r << 17; return r; }; for (int i = 0; i < 10; i++) nx(); for (int i = 0; i < 25; i++) q[i] = SV[nx() % NSV]; }
int main(int argc, char** argv) {
  if (argc < 7) { fprintf(stderr, "usage: evalphased EARLY MID LATE SINGLE NGAMES SEED0 [HI1 LO2]\n"); return 1; }
  init(5, 5, defaultD(), 1); Par ph[3], S; for (int i = 0; i < 3; i++) if (!loadP(ph[i], argv[1 + i])) return 1; if (!loadP(S, argv[4])) return 1;
  int N = atoi(argv[5]); uint64_t s0 = strtoull(argv[6], 0, 10); int HI1 = argc > 7 ? atoi(argv[7]) : 17, LO2 = argc > 8 ? atoi(argv[8]) : 8;
  double sd = 0, ss = 0, sp = 0, sa = 0;
  for (int g = 0; g < N; g++) {
    int8_t q[25]; mkseq(s0 + g, q); int tot[2] = {0, 0};
    for (int pol = 0; pol < 2; pol++) {
      int8_t b[25] = {0};
      for (int t = 0; t < NC; t++) {
        int e = NC - t, v = q[t], nx = t + 1 < NC ? q[t + 1] : 0;
        const Par& P = pol == 0 ? S : (e >= HI1 ? ph[0] : e >= LO2 ? ph[1] : ph[2]);
        int c = hchoose(P, b, v, nx); tot[pol] += gainAt(b, c, v); b[c] = v;
      }
    }
    double d = tot[1] - tot[0]; sd += d; ss += d * d; sa += tot[0]; sp += tot[1];
  }
  double m = sd / N, sdv = sqrt(max(0.0, ss / N - m * m));
  printf("single %.3f  phased %.3f  diff %.3f +- %.3f (%d games)\n", sa / N, sp / N, m, sdv / sqrt((double)N), N);
  return 0;
}
