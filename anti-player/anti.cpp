#pragma once
// An "anti-player": places digits to MINIMISE the score, on truly uniform i.i.d. boards (src/sim.cpp mkseq).  Sees the current and the next digit only, like the real player.
// Same kind of policy as the project's tuned heuristic (a score for each empty cell, take the best), but the gain term is a learned weight (it comes out strongly negative), and there are
// extra "keep safe cells for the future" features:
//   danger(c)   = how many distinct digits already sit around cell c   (a crowded cell is hard to fill safely later, so use it now if the current digit fits)
//   newDanger   = how many empty neighbours of c would get the current digit as a NEW neighbouring digit
//   safeNext    = how many other empty cells remain safe for the next digit after this placement (capped at 6), and a flag for "none left"
//   unsafeHere  = the next digit would pair at c (so putting the current digit here wastes nothing)
// plus the project's old features: digit x cell-class (corner/edge/inner), empty-neighbour count, differing-neighbour count, next-digit match.  The dynamic features have separate weights for 13+ and fewer than 13 empties.
#define NOMAIN
#include "sim.cpp"
#include <cstdio>
#include <sys/stat.h>

static const int NA = 47 + 2 * 21; static const int E_SPLIT = 13;
struct AP { double p[NA]; };
static bool ADJ[25][25];
static inline int pc(int m) { return __builtin_popcount(m); }
static void initAdj() { memset(ADJ, 0, sizeof ADJ); for (int c = 0; c < 25; c++) for (int k = 0; k < NN[c]; k++) ADJ[c][NB[c][k]] = true; }
static AP initAP() { AP P; memset(&P, 0, sizeof P); P.p[46] = -10; return P; }

static int antiMove(const AP& P, const int8_t* b, int d, int nxt) {
  int e = 0; for (int c = 0; c < 25; c++) e += !b[c];
  int m[25]; for (int c = 0; c < 25; c++) { m[c] = 0; for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (v) m[c] |= 1 << v; } }
  const double* Q = P.p + 47 + 21 * (e >= E_SPLIT ? 0 : 1);
  int best = -1; double bs = -1e18;
  for (int c = 0; c < 25; c++) if (!b[c]) {
    int emp = 0, diff = 0, g = 0; for (int k = 0; k < NN[c]; k++) { int v = b[NB[c][k]]; if (!v) emp++; else if (v != d) diff++; else g++; }
    double s = P.p[46] * g * d + P.p[(d - 1) * 3 + CLS[c]] + P.p[27 + d - 1] * emp + P.p[36 + d - 1] * diff;
    if (nxt == d && emp > 0) s += P.p[45] * d;
    s += Q[d - 1] * pc(m[c]);
    int nd = 0; for (int k = 0; k < NN[c]; k++) { int c2 = NB[c][k]; if (!b[c2] && !((m[c2] >> d) & 1)) nd++; }
    s += Q[9 + d - 1] * nd;
    if (nxt) { int safe = 0; for (int c2 = 0; c2 < 25; c2++) if (!b[c2] && c2 != c) { bool unsafe = ((m[c2] >> nxt) & 1) || (d == nxt && ADJ[c][c2]); if (!unsafe) safe++; }
      s += Q[18] * min(safe, 6) + Q[19] * (safe == 0) + Q[20] * (((m[c] >> nxt) & 1) ? 1 : 0); }
    if (s > bs) { bs = s; best = c; } }
  return best;
}
// policy kinds: 0 = tuned AP, 1 = random cell, 2 = greedy-minimum (least gain, first index), 3 = greedy-minimum with random ties
static int pickMove(int kind, const AP& P, const int8_t* b, int d, int nxt) {
  if (kind == 0) return antiMove(P, b, d, nxt);
  int cand[25], nc = 0;
  if (kind == 1) { for (int c = 0; c < 25; c++) if (!b[c]) cand[nc++] = c; return cand[trnd() % nc]; }
  int bg = 1 << 30; for (int c = 0; c < 25; c++) if (!b[c]) { int g = gainAt(b, c, d); if (g < bg) { bg = g; nc = 0; } if (g == bg) cand[nc++] = c; }
  return kind == 2 ? cand[0] : cand[trnd() % nc];
}
static int ZOBJ = 0;   // 2: maximise the mean number of moves made before the first equal adjacent pair is forced (25 if none), tie-break 0.001*mean;
// 0: minimise the mean score (default); 1: maximise the share of games that score 0 (env ANTI_OBJ=zero), tie-break 0.001*mean
struct Res { double mean, sd, zero, ratio, ratioLowSd, surv; };
static Res evalAnti(int kind, const AP& P, uint64_t s0, int n) {
  double t = 0, t2 = 0, rr = 0, sv = 0; long z = 0; int seq[25];
  for (int g = 0; g < n; g++) { mkseq(s0 + g, seq); int8_t b[25] = {0}; int sc = 0, first = 25;
    for (int i = 0; i < 25; i++) { int d = seq[i], nx = i < 24 ? seq[i + 1] : 0; int c = pickMove(kind, P, b, d, nx); int gn = gainAt(b, c, d); if (gn > 0 && first == 25) first = i; sc += gn; b[c] = d; }
    sv += first;
    t += sc; t2 += (double)sc * sc; z += (sc == 0); rr += (double)sc / naiveOpt(seq); }
  Res r; r.mean = t / n; r.sd = sqrt(max(t2 / n - r.mean * r.mean, 0.0)); r.zero = (double)z / n; r.ratio = rr / n; r.surv = sv / n; r.ratioLowSd = r.sd / sqrt((double)n); return r;
}
static double objOf(const struct Res& r);
static void saveAP(const AP& P, const char* f, long it, double sigma, double best) { char tmp[512]; snprintf(tmp, sizeof tmp, "%s.tmp", f); FILE* o = fopen(tmp, "w"); fprintf(o, "%ld %.6f %.6f\n", it, sigma, best); for (int i = 0; i < NA; i++) fprintf(o, "%.6f\n", P.p[i]); fclose(o); rename(tmp, f); }
static bool loadAP(AP& P, const char* f, long* it, double* sigma) { FILE* o = fopen(f, "r"); if (!o) return false; double bst; if (fscanf(o, "%ld %lf %lf", it, sigma, &bst) != 3) { fclose(o); return false; } for (int i = 0; i < NA; i++) if (fscanf(o, "%lf", &P.p[i]) != 1) { fclose(o); return false; } fclose(o); return true; }

static double objOf(const Res& r) { return ZOBJ == 2 ? -r.surv + 0.001 * r.mean : ZOBJ ? (1.0 - r.zero) + 0.001 * r.mean : r.mean; }
// hill-climb (resumable: the checkpoint holds iteration, step size and the best parameters).  Training boards differ per restart id; the number of training games grows during the run.
static void tuneAnti(int id, long iters, const char* ck) {
  AP P = initAP(); long it0 = 0; double sigma = 1.0; if (!loadAP(P, ck, &it0, &sigma)) { it0 = 0; sigma = 1.0; const char* w = getenv("ANTI_WARM"); if (w && (id & 1)) { long wi; double ws; AP W; if (loadAP(W, w, &wi, &ws)) { P = W; fprintf(stderr, "[restart %d] warm start from %s\n", id, w); } } }
  uint64_t s0 = 20000000ULL + 1000000ULL * id;
  auto stageN = [&](long it) { return it < iters * 4 / 10 ? (ZOBJ ? 4000 : 3000) : it < iters * 8 / 10 ? (ZOBJ ? 12000 : 10000) : (ZOBJ ? 40000 : 30000); };
  int curN = -1; double best = 0;
  for (long it = it0; it < iters; it++) {
    int n = stageN(it); if (n != curN) { curN = n; { Res r0 = evalAnti(0, P, s0, n); best = objOf(r0); fprintf(stderr, "[restart %d] iteration %ld: %d training games, score %.3f, zero games %.2f%%, moves before first pair %.2f\n", id, it, n, r0.mean, 100 * r0.zero, r0.surv); } }
    ts = 0x9E3779B97F4A7C15ULL * (uint64_t)(it + 1) + 1234567ULL * (id + 1); for (int i = 0; i < 5; i++) trnd();
    AP Q = P; int m = 1 + trnd() % 6;
    for (int j = 0; j < m; j++) { int i = trnd() % NA; Q.p[i] += sigma * (i == 46 ? 4.0 : 1.0) * gauss(); }
    double v = objOf(evalAnti(0, Q, s0, n));
    if (v < best) { best = v; P = Q; }
    if ((it + 1) % 200 == 0) { sigma = max(0.1, sigma * 0.985); saveAP(P, ck, it + 1, sigma, best); if ((it + 1) % 1000 == 0) fprintf(stderr, "[restart %d] iteration %ld objective %.4f (sigma %.2f)\n", id, it + 1, best, sigma); }
  }
  saveAP(P, ck, iters, sigma, best);
}
#ifndef NOMAIN_ANTI
int main(int argc, char** argv) {
  init(); initE(); initAdj(); rs = 88172645463325252ULL; string mode = argc > 1 ? argv[1] : "base"; { const char* o = getenv("ANTI_OBJ"); ZOBJ = (o && !strcmp(o, "zero")) ? 1 : (o && !strcmp(o, "survive")) ? 2 : 0; }
  if (mode == "base") {   // baselines on 100,000 held-out uniform boards
    int n = argc > 2 ? atoi(argv[2]) : 100000; AP P = initAP(); const char* nm[4] = {"gain-weight only (-10), first-index ties", "random cell", "greedy-minimum, first index", "greedy-minimum, random ties"};
    for (int k : {1, 2, 3, 0}) { ts = 0x1234567ULL; Res r = evalAnti(k, P, 5000000, n); printf("%-42s score %.3f +- %.3f  (sd %.2f)  games with score 0: %.1f%%  mean of score/naive-optimum %.2f%%\n", nm[k], r.mean, r.ratioLowSd, r.sd, 100 * r.zero, 100 * r.ratio); }
  } else if (mode == "tune") { tuneAnti(atoi(argv[2]), atol(argv[3]), argv[4]);
  } else if (mode == "eval") {
    AP P; long it; double sg; if (!loadAP(P, argv[2], &it, &sg)) { fprintf(stderr, "cannot read %s\n", argv[2]); return 1; } int n = argc > 3 ? atoi(argv[3]) : 100000;
    Res r = evalAnti(0, P, 5000000, n); printf("%s: iteration %ld, held-out score %.3f +- %.3f  (sd %.2f)  games with score 0: %.1f%%  mean of score/naive-optimum %.2f%%  moves before first equal pair %.3f\n", argv[2], it, r.mean, r.ratioLowSd, r.sd, 100 * r.zero, 100 * r.ratio, r.surv);
  } else if (mode == "show") {
    AP P; long it; double sg; if (!loadAP(P, argv[2], &it, &sg)) return 1; printf("gain weight %.3f ; next-match bonus G %.3f\n digit  corner  edge  inner   empty-nbr  diff-nbr", P.p[46], P.p[45]);
    for (int s = 0; s < 2; s++) printf("   | %s: danger  newDanger", s ? "<13 empties" : "13+ empties"); printf("\n");
    for (int d = 1; d <= 9; d++) { printf("   %d   %6.2f %6.2f %6.2f   %6.2f   %6.2f", d, P.p[(d - 1) * 3], P.p[(d - 1) * 3 + 1], P.p[(d - 1) * 3 + 2], P.p[27 + d - 1], P.p[36 + d - 1]); for (int s = 0; s < 2; s++) printf("   |  %6.2f  %6.2f     ", P.p[47 + 21 * s + d - 1], P.p[47 + 21 * s + 9 + d - 1]); printf("\n"); }
    for (int s = 0; s < 2; s++) printf("%s: safeNext %.2f  noSafeNext %.2f  unsafeHere %.2f\n", s ? "<13 empties" : "13+ empties", P.p[47 + 21 * s + 18], P.p[47 + 21 * s + 19], P.p[47 + 21 * s + 20]);
  }
}
#endif
