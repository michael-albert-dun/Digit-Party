// dump positions from rule play: "board(25 ints) v nx rulecell exactV" (exactV only when <=5 empties before the move, else NaN)
#include "../../heur.h"
using namespace sg;
int main(int argc, char** argv) {
  Par P; init(5, 5, defaultD(), 1); memo.init(22); loadP(P, argv[1]); int N = atoi(argv[2]);
  uint64_t rs = 12345; auto rnd = [&]() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; };
  for (int g = 0; g < N; g++) {
    int8_t b[25] = {0}; int seq[26]; for (int i = 0; i < 25; i++) seq[i] = SV[rnd() % NSV]; seq[25] = 0;
    for (int t = 0; t < 25; t++) {
      int v = seq[t], nx = t < 24 ? seq[t + 1] : 0, c = hchoose(P, b, v, nx), e = 25 - t;
      for (int i = 0; i < 25; i++) printf("%d ", b[i]);
      if (e <= 4) { int8_t bb[25]; memcpy(bb, b, 25); markDead(bb); printf("%d %d %d %.9f\n", v, nx, c, V(bb, v, nx, nullptr)); }
      else printf("%d %d %d nan\n", v, nx, c);
      b[c] = v;
    }
  }
}
