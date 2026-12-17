#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
static double QX[13][4] = {{0},{0},{0},{0},{0},{0},{0},{0.12,0.18,0.08,0.68},{0.15,0.13,0.12,0.54},{0.09,0.10,0.06,0.75},{0.16,0.11,0.03,0.58},{0},{0}};
static int newMove(const int8_t* b, int t, int d, int nx) { int e = 25 - t; if (e >= 7 && e <= 10) return ruleMove(QX[e], b, d, nx); return compMove(W4b, b, t, d, nx); }
int main(int argc, char** argv) {
  init(); initE(); loadP(PH, "p1.txt"); int G = atoi(argv[1]); double S0 = 0, S1 = 0, D = 0, D2 = 0; int seq[25];
  for (int g = 0; g < G; g++) { mkseq(5000000 + g, seq); int8_t a[25] = {0}, b[25] = {0}; int s0 = 0, s1 = 0;
    for (int t = 0; t < 25; t++) { int d = seq[t], nx = t < 24 ? seq[t + 1] : 0; int c0 = compMove(W4b, a, t, d, nx); s0 += gainAt(a, c0, d); a[c0] = d; int c1 = newMove(b, t, d, nx); s1 += gainAt(b, c1, d); b[c1] = d; }
    S0 += s0; S1 += s1; double df = s1 - s0; D += df; D2 += df * df; }
  double m = D / G; printf("games %d  current %.3f  with fitted e=7..10 rules %.3f  diff %+.3f +- %.3f\n", G, S0 / G, S1 / G, m, sqrt((D2 / G - m * m) / G));
}
