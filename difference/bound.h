// Upper bound for a finished game: |a-b| = number of thresholds k (1..8) with a <= k < b, so the score is at most
// sum_k MC(n_k), n_k = number of digits <= k, MC(s) = most adjacent pairs separated by a set of s cells (5x5 king graph).
// MC is the exact table (row DP in advisor-gui/engine.js and brute force over 2^25 sets in dg.cpp agree).
#pragma once
static const int MCT[26] = {0,8,16,24,32,36,40,43,46,49,52,51,50,50,51,52,49,46,43,40,36,32,24,16,8,0};
static inline int boundOfSeq(const int* seq, int n = 25) { int o = 0; for (int k = 1; k <= 8; k++) { int c = 0; for (int i = 0; i < n; i++) c += seq[i] <= k; o += MCT[c]; } return o; }
// expected score of uniformly random play: 72 pairs, each |a-b| averaging 3.2889 -> 236.8 on the 5x5 board
static const double RANDOM_MEAN = 72.0 * 240.0 / 81.0;  // sum over a,b in 1..9 of |a-b| = 240; /81 per pair
