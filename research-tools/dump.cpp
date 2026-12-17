#define NOMAIN3
#include "fit.cpp"
static const double QE[7][4] = {{0,0,0,0},{0,0,0,0},{1,0,0,0},{0.39,0.55,-0.64,0.30},{0.35,0.21,-0.03,0.17},{0.23,0.38,-0.04,0.34},{0.05,0.19,-0.04,0.19}};
static int compMove(const int8_t* b, int e, int cur, int nxt) {
  if (e <= 6 && e >= 2) return ruleMove(QE[e], b, cur, nxt);
  if (e == 1) { for (int c = 0; c < 25; c++) if (!b[c]) return c; }
  return hpolicy(PH, b, cur, nxt);
}
static int playComp(int8_t* b, const int* seq, int t) {
  int tot = 0; for (; t < 25; t++) { int e = 25 - t; int d = seq[t], nx = t < 24 ? seq[t + 1] : 0; int c = compMove(b, e, d, nx); tot += gainAt(b, c, d); b[c] = d; } return tot; }
// liberties: empty cells (other than c) adjacent to the same-digit cluster that c would join
static int liberties(const int8_t* b, int c, int d) {
  bool seen[25] = {0}, lib[25] = {0}; int st[25], sp = 0;
  for (int k = 0; k < NN[c]; k++) { int v = NB[c][k]; if (b[v] == d && !seen[v]) { seen[v] = 1; st[sp++] = v; } }
  while (sp) { int x = st[--sp]; for (int k = 0; k < NN[x]; k++) { int y = NB[x][k]; if (y == c) continue; if (b[y] == d && !seen[y]) { seen[y] = 1; st[sp++] = y; } else if (!b[y]) lib[y] = 1; } }
  int n = 0; for (int i = 0; i < 25; i++) n += lib[i]; return n;
}
int main(int argc, char** argv) {
  init(); initE(); loadP(PH, "p1.txt");
  int m0 = atoi(argv[1]), m1 = atoi(argv[2]), npos = atoi(argv[3]), N = atoi(argv[4]); const char* out = argv[5];
  double qs[8] = {2, 1, 0, 0, 0, 0, -1, 0}; Params SR = expand(qs);
  FILE* f = fopen(out, "w");
  fprintf(f, "pos,m,d,nxt,cell,oracle,heur,simple,cls,gain,nsame,nemp,ndiff,pot,lib,cntd,gainnext,maxgain,QA,QB\n");
  int pid = 0;
  for (int m = m0; m <= m1; m++) {
    int t = m - 1;
    for (int g = 0; g < npos; g++, pid++) {
      int seq[25]; mkseq(71000000ULL + (uint64_t)m * 1000000 + g, seq); int8_t b[25] = {0};
      for (int i = 0; i < t; i++) { int c = hpolicy(PH, b, seq[i], seq[i + 1]); b[c] = seq[i]; }
      int cur = seq[t], nxt = seq[t + 1];
      int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c;
      vector<double> A(nc, 0.0), B(nc, 0.0); int fut[25];
      for (int r = 0; r < 2 * N; r++) {
        for (int i = t + 2; i < 25; i++) fut[i] = rdig(); fut[t] = cur; fut[t + 1] = nxt;
        for (int k = 0; k < nc; k++) { int8_t bb[25]; memcpy(bb, b, 25); int s = gainAt(bb, cand[k], cur); bb[cand[k]] = cur; double v = s + playComp(bb, fut, t + 1); (r < N ? A : B)[k] += v; }
      }
      int ko = 0; for (int k = 1; k < nc; k++) if (A[k] > A[ko]) ko = k;
      int ch = hpolicy(PH, b, cur, nxt), cs = hpolicy(SR, b, cur, nxt);
      int mg = 0, cd = 0; for (int c = 0; c < 25; c++) { if (b[c] == cur) cd++; if (!b[c]) mg = max(mg, gainAt(b, c, cur)); }
      for (int k = 0; k < nc; k++) { int c = cand[k]; int same = 0, emp = 0, diff = 0, ps = 0;
        for (int j = 0; j < NN[c]; j++) { int v = b[NB[c][j]]; if (!v) emp++; else { ps += v; if (v == cur) same++; else diff++; } }
        fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f\n", pid, m, cur, nxt, c, k == ko, c == ch, c == cs, CLS[c], gainAt(b, c, cur), same, emp, diff, ps, liberties(b, c, cur), cd, gainAt(b, c, nxt), mg, A[k] / N, B[k] / N); }
    }
  }
  fclose(f);
}
