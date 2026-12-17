#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double TEMP = 0;
static uint64_t ps;  // policy rng state (reseeded per candidate/future for common random numbers)
static inline double pu(){ ps ^= ps << 13; ps ^= ps >> 7; ps ^= ps << 17; return (ps >> 11) * (1.0 / 9007199254740992.0); }
static double scoreCell(const int8_t* b, int c, int e, int cur, int nxt){
  if (e >= 2 && e <= 6) { const double* q = QE[e]; int emp=0,diff=0; for(int k=0;k<NN[c];k++){int v=b[NB[c][k]]; if(!v)emp++; else if(v<10&&v!=cur)diff++;}
    return gainAt(b,c,cur) - q[0]*(e>=2?gainAt(b,c,nxt):0) - q[1]*(e>=3?e-2:0)*pot(b,c)/9.0 - q[2]*emp - q[3]*diff; }
  return hscore(PH, b, c, cur, nxt);
}
static int softMove(const int8_t* b, int e, int cur, int nxt){
  if (e == 1) { for (int c=0;c<25;c++) if(!b[c]) return c; }
  if (TEMP <= 0) return compMove(nullptr, b, 25 - e, cur, nxt);
  double s[25]; int idx[25], n=0; double mx=-1e18;
  for(int c=0;c<25;c++) if(!b[c]){ s[n]=scoreCell(b,c,e,cur,nxt); idx[n]=c; mx=max(mx,s[n]); n++; }
  double w[25], tot=0; for(int i=0;i<n;i++){ w[i]=exp((s[i]-mx)/TEMP); tot+=w[i]; }
  double u=pu()*tot; for(int i=0;i<n;i++){ u-=w[i]; if(u<=0) return idx[i]; } return idx[n-1];
}
int main(int argc,char**argv){
  init(); initE(); loadP(PH,"p1.txt"); string mode=argv[1]; TEMP=atof(argv[2]);
  if(mode=="cal"){ int G=atoi(argv[3]); double ts=0,to=0; int seq[25];
    for(int g=0;g<G;g++){ mkseq(5000000+g,seq); int8_t b[25]={0}; ps=0x9E3779B97F4A7C15ULL^(g*2654435761ULL+1); for(int i=0;i<5;i++)pu(); int sc=0;
      for(int t=0;t<25;t++){ int d=seq[t],nx=t<24?seq[t+1]:0; int c=softMove(b,25-t,d,nx); sc+=gainAt(b,c,d); b[c]=d; } ts+=sc; to+=naiveOpt(seq); }
    printf("T=%.2f  mean score %.3f  naive opt %.3f  ratio-of-means %.1f%%\n",TEMP,ts/G,to/G,100*ts/to); return 0; }
  // ab: board cur nxt N seed A B
  int8_t b[25]; for(int i=0;i<25;i++) b[i]=argv[3][i]=='.'?0:argv[3][i]-'0';
  int cur=atoi(argv[4]), nxt=atoi(argv[5]); long N=atol(argv[6]); rs=88172645463325252ULL^(strtoull(argv[7],0,10)*0x9E3779B97F4A7C15ULL);
  int nc=argc-8; vector<int> cs; for(int i=8;i<argc;i++) cs.push_back(atoi(argv[i]));
  int t=0; for(int c=0;c<25;c++) t+=b[c]!=0; int fut[25];
  vector<double> S(nc,0), D(nc,0), D2(nc,0);
  for(long r=0;r<N;r++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); fut[t]=cur; fut[t+1]=nxt; double v[16];
    for(int k=0;k<nc;k++){ ps=0x9E3779B97F4A7C15ULL^((uint64_t)r*2654435761ULL+1); for(int i=0;i<5;i++)pu();
      int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,cs[k],cur); bb[cs[k]]=cur;
      for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=softMove(bb,25-tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; } v[k]=tot; S[k]+=tot; }
    for(int k=1;k<nc;k++){ double df=v[k]-v[0]; D[k]+=df; D2[k]+=df*df; } }
  printf("T=%.2f N=%ld  value of %d: %.3f", TEMP, N, cs[0], S[0]/N);
  for(int k=1;k<nc;k++){ double m=D[k]/N, se=sqrt((D2[k]/N-m*m)/N); printf(" | cell %d minus first: %+.3f +- %.3f", cs[k], m, se); }
  printf("\n");
}
