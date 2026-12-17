#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
static double WN[8]; static int E0 = 7, E1 = 8;   // weights: gain,gainN,pot_e,emp,diff,nextLoss,minPotAfter,lostOtherK
static int newRule(const int8_t* b, int cur, int nxt) {
  int e = emptyCount(b); int E[25], ne = 0; for (int c = 0; c < 25; c++) if (!b[c]) E[ne++] = c;
  int gN[25]; for (int c = 0; c < 25; c++) gN[c] = b[c] ? 0 : gainAt(b, c, nxt);
  int potc[25]; for (int c = 0; c < 25; c++) { int s = 0; for (int k = 0; k < NN[c]; k++) s += b[NB[c][k]]; potc[c] = s; }
  int gNall = 0; for (int i = 0; i < ne; i++) gNall = max(gNall, gN[E[i]]);
  double kk = 1 - pow(8.0 / 9.0, e - 1); int best = -1; double bs = -1e18;
  for (int i = 0; i < ne; i++) { int c = E[i]; int emp = 0, diff = 0, pot = 0, cnt[10] = {0};
    for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (!v) emp++; else { pot += v; cnt[v]++; if (v != cur) diff++; } }
    bool adj[25] = {0}; for (int k = 0; k < NN[c]; k++) adj[NB[c][k]] = 1;
    int gNa = 0, minp = 1000; bool any = false;
    for (int j = 0; j < ne; j++) { int c2 = E[j]; if (c2 == c) continue; any = true; gNa = max(gNa, gN[c2] + ((cur == nxt && adj[c2]) ? nxt : 0)); minp = min(minp, potc[c2] + (adj[c2] ? cur : 0)); }
    if (!any) { gNa = 0; minp = 0; }
    int lost = 0; for (int d = 1; d <= 9; d++) if (d != cur) lost = max(lost, d * cnt[d]);
    double s = WN[0] * gainAt(b, c, cur) + WN[1] * gainAt(b, c, nxt) + WN[2] * (e - 2) * pot / 9.0 + WN[3] * emp + WN[4] * diff + WN[5] * (gNall - gNa) + WN[6] * minp + WN[7] * lost * kk;
    if (s > bs + 1e-12) { bs = s; best = c; } }
  return best;
}
static int newMove(const int8_t* b, int t, int d, int nx) { int e = 25 - t; if (e >= E0 && e <= E1) return newRule(b, d, nx); return compMove(W4b, b, t, d, nx); }
int main(int argc, char** argv) {
  init(); initE(); loadP(PH, "p1.txt"); int G = atoi(argv[1]); E0 = 7; E1 = 12; LO = 9; HI = 21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for (int i=0;i<8;i++) WN[i]=w[i];
  double S[3]={0}, D[2]={0}, D2[2]={0}, D3=0, D32=0; int seq[25];
  for (int g = 0; g < G; g++) { mkseq(5000000 + g, seq); int8_t a[25]={0}, b[25]={0}, c[25]={0}; int s[3]={0};
    for (int t = 0; t < 25; t++) { int d = seq[t], nx = t < 24 ? seq[t + 1] : 0;
      int m0 = compMove(nullptr, a, t, d, nx); s[0] += gainAt(a, m0, d); a[m0] = d;
      int m1 = compMove(W4b, b, t, d, nx); s[1] += gainAt(b, m1, d); b[m1] = d;
      int m2 = newMove(c, t, d, nx); s[2] += gainAt(c, m2, d); c[m2] = d; }
    for (int k=0;k<3;k++) S[k]+=s[k]; double d1=s[1]-s[0], d2=s[2]-s[0], d3=s[2]-s[1]; D[0]+=d1; D2[0]+=d1*d1; D[1]+=d2; D2[1]+=d2*d2; D3+=d3; D32+=d3*d3; }
  auto se=[&](double sm,double s2){double m=sm/G; return sqrt((s2/G-m*m)/G);};
  printf("games %d\nold composite   %.3f\n+midgame rule   %.3f  (%+.3f +- %.3f vs old)\nnew (full)      %.3f  (%+.3f +- %.3f vs old; %+.3f +- %.3f vs midgame-only)\n", G, S[0]/G, S[1]/G, D[0]/G, se(D[0],D2[0]), S[2]/G, D[1]/G, se(D[1],D2[1]), D3/G, se(D3,D32)); }
