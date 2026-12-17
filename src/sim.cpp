// Digit Party simulator, heuristic tuner and rollout policy.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <vector>
#include <algorithm>
#include <string>
using namespace std;

static int NB[25][8], NN[25], CLS[25];  // CLS: 0 corner, 1 edge, 2 inner
static uint64_t rs;
static inline uint64_t rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static inline int rdig() { return (int)(rnd() % 9) + 1; }

void init() {
  for (int r = 0; r < 5; r++) for (int c = 0; c < 5; c++) {
    int i = r * 5 + c; NN[i] = 0;
    for (int dr = -1; dr <= 1; dr++) for (int dc = -1; dc <= 1; dc++) {
      if (!dr && !dc) continue; int rr = r + dr, cc = c + dc;
      if (rr < 0 || rr > 4 || cc < 0 || cc > 4) continue;
      NB[i][NN[i]++] = rr * 5 + cc;
    }
    int er = (r == 0 || r == 4), ec = (c == 0 || c == 4);
    CLS[i] = (er && ec) ? 0 : (er || ec) ? 1 : 2;
  }
}

static inline int gainAt(const int8_t* b, int c, int d) {
  int n = 0; for (int k = 0; k < NN[c]; k++) n += (b[NB[c][k]] == d); return n * d;
}

// ---- parametrised heuristic ----
// params: A[9][3] (0..26), B[9] empty-nbr coef (27..35), C[9] differing-filled-nbr coef (36..44), G next-match bonus (45)
const int NP = 46;
struct Params { double p[NP]; };

static inline double hscore(const Params& P, const int8_t* b, int c, int d, int nxt) {
  int emp = 0, diff = 0;
  for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (!v) emp++; else if (v != d) diff++; }
  double s = gainAt(b, c, d);
  s += P.p[(d - 1) * 3 + CLS[c]] + P.p[27 + d - 1] * emp + P.p[36 + d - 1] * diff;
  if (nxt == d && emp > 0) s += P.p[45] * d;
  return s;
}
static inline int hpolicy(const Params& P, const int8_t* b, int d, int nxt) {
  int best = -1; double bs = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) { double s = hscore(P, b, c, d, nxt); if (s > bs) { bs = s; best = c; } }
  return best;
}

// play out from step t with board b (already includes placements before t); seq[t..24] digits; returns added score
static int playHeur(const Params& P, int8_t* b, const int* seq, int t) {
  int tot = 0;
  for (; t < 25; t++) {
    int d = seq[t], nx = t < 24 ? seq[t + 1] : 0;
    int c = hpolicy(P, b, d, nx); tot += gainAt(b, c, d); b[c] = d;
  }
  return tot;
}

static void mkseq(uint64_t seed, int* seq) {
  rs = seed * 0x9E3779B97F4A7C15ULL + 12345; for (int i = 0; i < 10; i++) rnd();
  for (int i = 0; i < 25; i++) seq[i] = rdig();
}

double evalHeur(const Params& P, uint64_t s0, int n) {
  double tot = 0; int seq[25];
  for (int g = 0; g < n; g++) { mkseq(s0 + g, seq); int8_t b[25] = {0}; tot += playHeur(P, b, seq, 0); }
  return tot / n;
}


// ---- naive optimum ----
static int EK[26];
void initE() {
  for (int k = 0; k <= 25; k++) {
    int best = 0;
    for (int w = 1; w <= 5; w++) {
      // fill row-major with width w
      int e = 0; for (int i = 0; i < k; i++) { int r = i / w, c = i % w;
        if (c > 0) e++; if (r > 0) { e++; if (c > 0) e++; if (c < w - 1) e++; } }
      best = max(best, e);
    }
    EK[k] = best;
  }
}
static inline int naiveOpt(const int* seq) { int cnt[10] = {0}; for (int i = 0; i < 25; i++) cnt[seq[i]]++; int o = 0; for (int d = 1; d <= 9; d++) o += d * EK[cnt[d]]; return o; }
static int OBJ = 0;  // 0: mean score, 1: mean of score/opt
double evalHeur2(const Params& P, uint64_t s0, int n, double* meanScore, double* meanOpt, double* ratioMeans) {
  double ts = 0, to = 0, tr = 0; int seq[25];
  for (int g = 0; g < n; g++) { mkseq(s0 + g, seq); int8_t b[25] = {0}; int sc = playHeur(P, b, seq, 0); int o = naiveOpt(seq); ts += sc; to += o; tr += (double)sc / o; }
  if (meanScore) *meanScore = ts / n; if (meanOpt) *meanOpt = to / n; if (ratioMeans) *ratioMeans = ts / to;
  return tr / n;
}

Params greedyParams() { Params P; memset(&P, 0, sizeof P); return P; }

// ---- rollout policy ----
// base = heuristic P; N rollouts per candidate with common random futures
static double gRatio = 0;
double evalRollout(const Params& P, uint64_t s0, int n, int N, double* se) {
  double tot = 0, tot2 = 0; int seq[25], fut[25];
  for (int g = 0; g < n; g++) {
    mkseq(s0 + g, seq); int8_t b[25] = {0}; int sc = 0;
    for (int t = 0; t < 25; t++) {
      int d = seq[t], nx = t < 24 ? seq[t + 1] : 0;
      int cand[25], nc = 0; for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c;
      int best = cand[0];
      if (nc > 1 && t < 24) {
        double bs = -1e18; vector<double> sum(nc, 0.0);
        uint64_t saved = rs;
        for (int r = 0; r < N; r++) {
          for (int i = t + 2; i < 25; i++) fut[i] = rdig();
          for (int i = 0; i < t; i++) fut[i] = seq[i];
          fut[t] = d; fut[t + 1] = nx; double den = OBJ ? naiveOpt(fut) : 1.0;
          for (int k = 0; k < nc; k++) {
            int8_t bb[25]; memcpy(bb, b, 25); int c = cand[k];
            int s = gainAt(bb, c, d); bb[c] = d;
            sum[k] += (sc + s + playHeur(P, bb, fut, t + 1)) / den;
          }
        }
        rs = saved ^ (rnd() + 7);
        for (int k = 0; k < nc; k++) if (sum[k] > bs) { bs = sum[k]; best = cand[k]; }
      }
      sc += gainAt(b, best, d); b[best] = d;
    }
    tot += sc; tot2 += (double)sc * sc; gRatio += (double)sc / naiveOpt(seq);
  }
  double m = tot / n; if (se) *se = sqrt((tot2 / n - m * m) / n); return m;
}

// ---- human rule baseline: big digits to corners, small/mid to edge middles, plus greedy ----
// implemented via Params: gain dominant; corner bonus for 7-9, edge bonus 1-6
Params humanParams() {
  Params P = greedyParams();
  for (int d = 1; d <= 9; d++) {
    if (d >= 7) { P.p[(d - 1) * 3 + 0] = 3; P.p[(d - 1) * 3 + 1] = 0; P.p[(d - 1) * 3 + 2] = -1; }
    else { P.p[(d - 1) * 3 + 0] = -1; P.p[(d - 1) * 3 + 1] = 2; P.p[(d - 1) * 3 + 2] = 0; }
    P.p[27 + d - 1] = 0.3;
  }
  return P;
}

void saveP(const Params& P, const char* f) { FILE* o = fopen(f, "w"); for (int i = 0; i < NP; i++) fprintf(o, "%.5f\n", P.p[i]); fclose(o); }
bool loadP(Params& P, const char* f) { FILE* o = fopen(f, "r"); if (!o) return false; for (int i = 0; i < NP; i++) if (fscanf(o, "%lf", &P.p[i]) != 1) { fclose(o); return false; } fclose(o); return true; }

static uint64_t ts = 0x1234567ULL;
static inline uint64_t trnd() { ts ^= ts << 13; ts ^= ts >> 7; ts ^= ts << 17; return ts; }
static double gauss() { double u = (trnd() % 1000000 + 1) / 1000001.0, v = (trnd() % 1000000 + 1) / 1000001.0; return sqrt(-2 * log(u)) * cos(6.2831853 * v); }

void tune(Params P, int iters, int n, const char* out) {
  uint64_t seedTrain = 1000000;
  auto F = [&](const Params& P){ return OBJ ? evalHeur2(P,seedTrain,n,0,0,0) : evalHeur(P,seedTrain,n); };
  double best = F(P), sigma = 1.0;
  for (int it = 0; it < iters; it++) {
    Params Q = P; int m = 1 + trnd() % 6;  // perturb a few coords
    for (int j = 0; j < m; j++) Q.p[trnd() % NP] += sigma * gauss();
    double v = F(Q);
    if (v > best) { best = v; P = Q; }
    if (it % 500 == 499) { sigma = max(0.1, sigma * 0.93); fprintf(stderr, "it %d best %.3f sigma %.2f\n", it + 1, best, sigma); saveP(P, out); }
  }
  saveP(P, out);
}


// ---- reduced 8-param model ----
// q0 corner bonus, q1 edge bonus, q2/q3/q4 digit slope (d-5) for corner/edge/inner, q5 empty-nbr coef, q6 diff-nbr coef, q7 G
Params expand(const double* q) {
  Params P = greedyParams();
  for (int d = 1; d <= 9; d++) {
    P.p[(d-1)*3+0] = q[0] + q[2]*(d-5);
    P.p[(d-1)*3+1] = q[1] + q[3]*(d-5);
    P.p[(d-1)*3+2] = 0 + q[4]*(d-5);
    P.p[27+d-1] = q[5]; P.p[36+d-1] = q[6];
  }
  P.p[45] = q[7]; return P;
}
void tune8(double* q, const int* mask, int iters, int n) {
  auto F = [&](const Params& P){ return OBJ ? evalHeur2(P,1000000,n,0,0,0) : evalHeur(P,1000000,n); };
  double best = F(expand(q)), sigma = 1.0;
  for (int it = 0; it < iters; it++) {
    double r[8]; memcpy(r, q, sizeof r);
    for (int j = 0; j < 8; j++) if (mask[j] && trnd() % 3 == 0) r[j] += sigma * gauss();
    double v = F(expand(r));
    if (v > best) { best = v; memcpy(q, r, sizeof r); }
    if (it % 200 == 199) sigma = max(0.05, sigma * 0.93);
  }
}

#ifndef NOMAIN
int main(int argc, char** argv) {
  init(); initE(); rs = 88172645463325252ULL; if (getenv("OBJ")) OBJ = atoi(getenv("OBJ"));
  string mode = argc > 1 ? argv[1] : "base";
  if (mode == "base") {
    Params G = greedyParams(), H = humanParams();
    printf("greedy  %.3f\n", evalHeur(G, 5000000, 100000));
    printf("human   %.3f\n", evalHeur(H, 5000000, 100000));
  } else if (mode == "tune") {
    Params P = humanParams(); loadP(P, argv[2]);
    tune(P, atoi(argv[3]), atoi(argv[4]), argv[2]);
    printf("train %.3f  heldout %.3f\n", evalHeur(P, 1000000, atoi(argv[4])), evalHeur(P, 5000000, 200000));
  } else if (mode == "eval") {
    Params P; loadP(P, argv[2]); printf("heldout %.3f\n", evalHeur(P, 5000000, 200000));
  } else if (mode == "report") {
    Params P; loadP(P, argv[2]); double ms, mo, rm; double mr = evalHeur2(P, 5000000, 200000, &ms, &mo, &rm);
    printf("score %.3f  naiveOpt %.3f  ratio-of-means %.4f  mean-of-ratios %.4f\n", ms, mo, rm, mr);
  } else if (mode == "red") {
    // ablations: argv[2] = mask string of 8 chars
    const char* m = argv[2]; int mask[8]; double q[8] = {2,1,0,0,0,0,0,0};
    for (int j = 0; j < 8; j++) mask[j] = m[j] == '1';
    tune8(q, mask, 1500, 10000); Params P = expand(q);
    double ms, mo, rm, mr = evalHeur2(P, 5000000, 200000, &ms, &mo, &rm); if (argc > 3) saveP(P, argv[3]);
    printf("mask %s OBJ=%d score %.3f ratio-of-means %.4f mean-of-ratios %.4f q=", m, OBJ, ms, rm, mr);
    for (int j = 0; j < 8; j++) printf(" %.2f", q[j]); printf("\n");
  } else if (mode == "rollout") {
    Params P = humanParams(); if (argc > 2 && strcmp(argv[2], "greedy") == 0) P = greedyParams(); else if (argc > 2) loadP(P, argv[2]);
    int n = atoi(argv[3]), N = atoi(argv[4]); double se;
    double m = evalRollout(P, 5000000, n, N, &se);
    printf("rollout OBJ=%d N=%d games=%d score %.3f +- %.3f  mean-of-ratios %.4f  | base: score %.3f ratio %.4f\n", OBJ, N, n, m, se, gRatio / n, evalHeur(P, 5000000, n), evalHeur2(P, 5000000, n, 0, 0, 0));
  }
}

#endif
