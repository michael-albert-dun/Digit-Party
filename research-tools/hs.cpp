#include <array>
#define NOMAIN4
#include "midplay.cpp"
static int pairScore(const int8_t* b){ int s=0; for(int c=0;c<25;c++) if(b[c]) for(int k=0;k<NN[c];k++){ int o=NB[c][k]; if(o>c && b[o]==b[c]) s+=b[c]; } return s; }
static int hindSA(const int8_t* b0,const int* f,int e,int iters,int restarts){
  int cells[25],ne=0; for(int c=0;c<25;c++) if(!b0[c]) cells[ne++]=c;
  int8_t b[25]; int best=-1;
  for(int rr=0;rr<restarts;rr++){
    memcpy(b,b0,25); int d[25]; for(int i=0;i<e;i++) d[i]=f[i];
    for(int i=e-1;i>0;i--){ int j=rnd()%(i+1); swap(d[i],d[j]); }
    for(int i=0;i<e;i++) b[cells[i]]=d[i];
    int cur=pairScore(b); int bestl=cur; double T0=6.0;
    for(int it=0;it<iters;it++){ double T=T0*(1.0-(double)it/iters)+0.05; int i=rnd()%e, j=rnd()%e; if(i==j||b[cells[i]]==b[cells[j]]) continue;
      swap(b[cells[i]],b[cells[j]]); int ns=pairScore(b); int dl=ns-cur;
      if(dl>=0 || (double)(rnd()%1000000)/1e6 < exp(dl/T)) { cur=ns; if(cur>bestl) bestl=cur; } else swap(b[cells[i]],b[cells[j]]); }
    best=max(best,bestl); }
  return best-pairScore(b0); }


// ---------------- lean exact solver ----------------
// U(b,x): expected final score from board b (canonical) when x is the digit to be placed next and the digit after is still unseen.
// V(b,d,x) = max_c [ gain(c,d) + U(b+c=d, x) ]   (x = the visible next digit)
struct LeanTable { vector<uint64_t> K; vector<float> V; size_t n=0, mask=0;
  void init(int lg){ K.assign((size_t)1<<lg,0); V.assign((size_t)1<<lg,0); mask=((size_t)1<<lg)-1; n=0; }
  void clear(){ fill(K.begin(),K.end(),0); n=0; }
  static inline uint64_t mix(uint64_t z){ z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL; z=(z^(z>>27))*0x94d049bb133111ebULL; return z^(z>>31); }
  bool find(uint64_t k,float& v){ size_t i=(k*0x9E3779B97F4A7C15ULL>>20)&mask; while(K[i]){ if(K[i]==k){ v=V[i]; return true; } i=(i+1)&mask; } return false; }
  void put(uint64_t k,float v){ if(n*10>(mask+1)*7) grow(); size_t i=(k*0x9E3779B97F4A7C15ULL>>20)&mask; while(K[i]){ if(K[i]==k){ V[i]=v; return; } i=(i+1)&mask; } K[i]=k; V[i]=v; n++; }
  void grow(){ vector<uint64_t> k2; vector<float> v2; k2.swap(K); v2.swap(V); size_t m=(mask+1)*2; K.assign(m,0); V.assign(m,0); mask=m-1; n=0; for(size_t i=0;i<k2.size();i++) if(k2[i]){ size_t j=(k2[i]*0x9E3779B97F4A7C15ULL>>20)&mask; while(K[j]) j=(j+1)&mask; K[j]=k2[i]; V[j]=v2[i]; n++; } }
};
static LeanTable LT;
static int MEMO_MIN_E = 3;   // boards with fewer empties than this are recomputed, not stored
static inline void canonL(int8_t* b){ for(int c=0;c<25;c++) if(b[c]&&b[c]!=10){ bool a=false; for(int k=0;k<NN[c];k++) if(!b[NB[c][k]]){a=true;break;} if(!a) b[c]=10; } }
static inline uint64_t keyL(const int8_t* b,int x){ uint64_t lo=0,hi=0; for(int c=0;c<16;c++) lo=lo*11+b[c]; for(int c=16;c<25;c++) hi=hi*11+b[c]; return LeanTable::mix(lo*0x9E3779B97F4A7C15ULL ^ LeanTable::mix(hi*16+x)) | 1; }
static double Ul(const int8_t* b,int e,int x){
  if(e==1){ for(int c=0;c<25;c++) if(!b[c]) return gainAt(b,c,x); }
  uint64_t k=0; float v;
  if(e>=MEMO_MIN_E){ k=keyL(b,x); if(LT.find(k,v)) return v; }
  int8_t ch[25][25]; int cells[25],nc=0; int g[25];
  for(int c=0;c<25;c++) if(!b[c]){ cells[nc]=c; g[nc]=gainAt(b,c,x); memcpy(ch[nc],b,25); ch[nc][c]=x; canonL(ch[nc]); nc++; }
  double tot=0;
  for(int y=1;y<=9;y++){ double best=-1e18; for(int i=0;i<nc;i++){ double w=g[i]+Ul(ch[i],e-1,y); if(w>best) best=w; } tot+=best; }
  double r=tot/9; if(e>=MEMO_MIN_E) LT.put(k,(float)r); return r; }
// root: Q for each empty cell, given current digit d and visible next digit x
static void QL(const int8_t* b,int d,int x,double* Q){ int e=emptyCount(b); for(int c=0;c<25;c++) Q[c]=-1e9;
  for(int c=0;c<25;c++) if(!b[c]){ double v=gainAt(b,c,d); if(e>1){ int8_t b2[25]; memcpy(b2,b,25); b2[c]=d; canonL(b2); v+=Ul(b2,e-1,x); } Q[c]=v; } }


int main(int argc,char**argv){ init(); initE(); { static const int X[26]={0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72}; for(int k=0;k<26;k++) EK[k]=X[k]; }
  int g0=atoi(argv[1]),g1=atoi(argv[2]); int iters=atoi(argv[3]),rs_=atoi(argv[4]); int seq[25]; int8_t b0[25]={0};
  int n=0,below=0; double tot=0,def=0; int mx=0;
  for(int g=g0;g<g1;g++){ mkseq(5000000+g,seq); int N=naiveOpt(seq); int best=0; for(int r=0;r<3;r++){ int h=hindSA(b0,seq,25,iters,rs_); best=max(best,h); }
    n++; tot+=N; if(best<N){ below++; def+=N-best; mx=max(mx,N-best);} printf("%d %d %d\n",g,N,best); }
  fprintf(stderr,"games %d: SA best below naive in %d (%.1f%%), mean deficit over those %.2f, max %d, average deficit over all games %.3f points (%.3f%% of naive)\n",n,below,100.0*below/n,below?def/below:0.0,mx,def/n,100*def/tot); }
