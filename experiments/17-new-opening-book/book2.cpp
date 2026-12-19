// adv4 = adv3 with the fitted middle-game rule (weights file in $DP_NEWRULE) as the rollout continuation inside the advisor's search.  Column 3 (rules) still uses the old rules; column 4 is the NEW advisor.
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

// ---------------- fitted middle-game rule (experiment 11) ----------------
// For 8..18 empties: choose the empty cell maximising  sum_k th[k]*(x[k]-mu[k])/sd[k]  over 29 cell features (see fit_rule.py FN list).  Weights are read from newrule_weights.txt.
static const int NFT=29;
struct Stage { int lo,hi; double th[NFT],mu[NFT],sd[NFT]; }; static vector<Stage> STAGES;
static void loadStages(const char* fn){ FILE* f=fopen(fn,"r"); if(!f){ fprintf(stderr,"cannot open %s\n",fn); exit(1);} Stage s; while(fscanf(f,"%d %d",&s.lo,&s.hi)==2){ for(int k=0;k<NFT;k++) fscanf(f,"%lf",&s.th[k]); for(int k=0;k<NFT;k++) fscanf(f,"%lf",&s.mu[k]); for(int k=0;k<NFT;k++) fscanf(f,"%lf",&s.sd[k]); STAGES.push_back(s);} fclose(f); }
static int orbitOf(int c){ int r=c/5,k=c%5; r=min(r,4-r); k=min(k,4-k); int a=min(r,k),b=max(r,k); if(a==0) return b; if(a==1) return b==1?3:4; return 5; }   // (0,0)=0 (0,1)=1 (0,2)=2 (1,1)=3 (1,2)=4 (2,2)=5
static int fitMove(const int8_t* b,int cur,int nxt,const Stage& S,double* bestMargin=nullptr){
  int e=emptyCount(b); int E[25],ne=0; for(int c=0;c<25;c++) if(!b[c]) E[ne++]=c;
  int gN[25]; for(int c=0;c<25;c++) gN[c]=b[c]?0:nxt*[&]{int n=0; for(int k=0;k<NN[c];k++) if(b[NB[c][k]]==nxt) n++; return n;}();
  int potc[25]; for(int c=0;c<25;c++){ int s=0; for(int k=0;k<NN[c];k++) s+=b[NB[c][k]]; potc[c]=s; }
  int gNall=0; for(int i=0;i<ne;i++) gNall=max(gNall,gN[E[i]]);
  double kk=1-pow(8.0/9.0,e-1); int nbCur=0; for(int c=0;c<25;c++) if(b[c]==cur) nbCur++;
  int best=-1; double bs=-1e18, second=-1e18;
  for(int i=0;i<ne;i++){ int c=E[i]; int emp=0,diff=0,pot=0,same=0,sn=0,cnt[10]={0};
    for(int k=0;k<NN[c];k++){ int v=b[NB[c][k]]; if(!v) emp++; else { pot+=v; cnt[v]++; if(v!=cur) diff++; if(v==cur) same++; if(v==nxt) sn++; } }
    bool adj[25]={0}; for(int k=0;k<NN[c];k++) adj[NB[c][k]]=1;
    int gNa=0,minp=1000; bool any=false;
    for(int j=0;j<ne;j++){ int c2=E[j]; if(c2==c) continue; any=true; gNa=max(gNa,gN[c2]+((cur==nxt&&adj[c2])?nxt:0)); minp=min(minp,potc[c2]+(adj[c2]?cur:0)); }
    if(!any){ gNa=0; minp=0; }
    int lost=0; for(int d=1;d<=9;d++) if(d!=cur) lost=max(lost,d*cnt[d]);
    int kd=(c/5==0||c/5==4)+(c%5==0||c%5==4);   // 2 corner, 1 edge, 0 inner
    // clusters of equal-to-cur digits that this placement would join
    bool mem[25]={0}; int ncl=0,csz=0; for(int k=0;k<NN[c];k++){ int j=NB[c][k]; if(b[j]!=cur||mem[j]) continue; ncl++; int st[25],sp=0; st[sp++]=j; mem[j]=1; while(sp){ int u=st[--sp]; csz++; for(int q=0;q<NN[u];q++){ int v=NB[u][q]; if(b[v]==cur&&!mem[v]){ mem[v]=1; st[sp++]=v; } } } }
    bool libm[25]={0}; int lib=0; for(int u=0;u<25;u++) if(mem[u]||u==c) for(int q=0;q<NN[u];q++){ int v=NB[u][q]; if(!b[v]&&v!=c&&!libm[v]){ libm[v]=1; lib++; } }
    int o=orbitOf(c);
    double x[NFT]={ (double)cur*same,(double)nxt*sn,(double)emp,(double)diff,(double)(kd==2),(double)(kd==1),(e-2)*pot/9.0,(double)(gNall-gNa),(double)minp,lost*kk,(double)same,(double)sn,
      (double)(o==1),(double)(o==2),(double)(o==3),(double)(o==4),(double)(o==5),(double)cur*emp,(double)cur*(kd==2),(double)cur*(kd==1),(double)nbCur*emp,(double)e*emp,(double)e*(kd==2),(double)e*(kd==1),
      (double)ncl,(double)lib,(double)csz,(double)cur*lib,(double)cur*ncl };
    double sc=0; for(int k=0;k<NFT;k++) sc+=S.th[k]*(x[k]-S.mu[k])/S.sd[k];
    if(sc>bs){ second=bs; bs=sc; best=c; } else if(sc>second) second=sc; }
  if(bestMargin) *bestMargin=bs-second; return best; }
static bool NEWON=true;
static int newMove2(const int8_t* b,int t,int d,int nx){ int e=25-t; if(NEWON) for(auto& S:STAGES) if(e>=S.lo&&e<=S.hi) return fitMove(b,d,nx,S); return newMove(b,t,d,nx); }

static int exactMove(const int8_t* b,int cur,int nxt){ memo.clear(); int8_t bc[25]; memcpy(bc,b,25); double Q[25]; Vopt(bc,cur,nxt,Q); int best=-1; double bq=-1e18; for(int c=0;c<25;c++) if(!b[c]&&Q[c]>bq+1e-12){bq=Q[c];best=c;} return best; }
static long long TOTN=0, TOTR=0;
static int searchMove(const int8_t* b,int t,int cur,int nxt){
  int e=25-t; int cand[25],nc=0; for(int c=0;c<25;c++) if(!b[c]) cand[nc++]=c;
  bool strat=e<=12; int batch=strat?162:150; int maxN=20000/batch*batch;
  vector<double> S(nc,0.0); vector<int16_t> V((size_t)nc*maxN); vector<char> alive(nc,1); vector<int> al(nc); for(int k=0;k<nc;k++) al[k]=k;
  int fut[25]; int n=0;
  while(n<maxN){ int lim=min(maxN,n+batch);
    for(;n<lim;n++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); if(strat){ int s=n%81; fut[t+2]=1+s%9; fut[t+3]=1+s/9; } fut[t]=cur; fut[t+1]=nxt;
      for(int k:al){ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,cand[k],cur); bb[cand[k]]=cur;
        for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=newMove2(bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; }
        V[(size_t)k*maxN+n]=tot; S[k]+=tot; TOTR++; } }
    if(n>=300&&al.size()>1){ int L=al[0]; for(int k:al) if(S[k]>S[L]) L=k; vector<int> nx;
      for(int k:al){ if(k==L){nx.push_back(k);continue;} double s1=0,s2=0; for(int i=0;i<n;i++){ double d=V[(size_t)L*maxN+i]-V[(size_t)k*maxN+i]; s1+=d; s2+=d*d; }
        double m=s1/n, se=sqrt(max(s2/n-m*m,1e-12)/n); if(m>4*se&&m>0.25) alive[k]=0; else nx.push_back(k); }
      al=nx; }
    if(al.size()==1) break; }
  int L=al[0]; for(int k:al) if(S[k]>S[L]) L=k; TOTN++; return cand[L]; }
// symmetry: 8 transforms of the 5x5 grid
static int TR[8][25];
static void initTR(){ for(int t=0;t<8;t++) for(int r=0;r<5;r++) for(int c=0;c<5;c++){ int rr=r,cc=c; if(t&1) cc=4-cc; if(t&2) rr=4-rr; if(t&4){int x=rr;rr=cc;cc=x;} TR[t][r*5+c]=rr*5+cc; } }
// orbit representatives of cells under the stabiliser of cell p (p=-1: whole group); rep[c]= min index in orbit
static void orbitRep(int p,int* rep){ for(int c=0;c<25;c++){ int m=c; for(int t=0;t<8;t++){ if(p>=0&&TR[t][p]!=p) continue; m=min(m,TR[t][c]); } rep[c]=m; } }
// Q (as points behind best, *100) for every empty cell; searches one rep per orbit
static void searchQ(const int8_t* b,int t,int cur,int nxt,int p,int maxN,int* reg){
  int e=25-t; int rep[25]; orbitRep(p,rep);
  vector<int> cand; for(int c=0;c<25;c++) if(!b[c]&&rep[c]==c) cand.push_back(c);
  int nc=cand.size(); bool strat=e<=12; int batch=strat?162:150; maxN=maxN/batch*batch;
  vector<double> S(nc,0.0), fr(nc,0.0); vector<int16_t> V((size_t)nc*maxN); vector<char> alive(nc,1); vector<int> al(nc); for(int k=0;k<nc;k++) al[k]=k;
  int fut[25]; int n=0;
  while(n<maxN){ int lim=min(maxN,n+batch);
    for(;n<lim;n++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); if(strat){ int s=n%81; fut[t+2]=1+s%9; fut[t+3]=1+s/9; } fut[t]=cur; fut[t+1]=nxt;
      for(int k:al){ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,cand[k],cur); bb[cand[k]]=cur;
        for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=newMove2(bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; }
        V[(size_t)k*maxN+n]=tot; S[k]+=tot; } }
    if(n>=300&&al.size()>1){ int L=al[0]; for(int k:al) if(S[k]>S[L]) L=k; vector<int> nx;
      for(int k:al){ if(k==L){nx.push_back(k);continue;} double s1=0,s2=0; for(int i=0;i<n;i++){ double d=V[(size_t)L*maxN+i]-V[(size_t)k*maxN+i]; s1+=d; s2+=d*d; }
        double m=s1/n, se=sqrt(max(s2/n-m*m,1e-12)/n); if(m>4*se&&m>0.25){ alive[k]=0; fr[k]=m; } else nx.push_back(k); }
      al=nx; }
    if(al.size()==1) break; }
  int L=al[0]; for(int k:al) if(S[k]>S[L]) L=k;
  double q[25]; for(int c=0;c<25;c++) q[c]=-1; for(int k=0;k<nc;k++){ double reg_=alive[k]? (S[L]-S[k])/n : fr[k]; q[cand[k]]=reg_; }
  for(int c=0;c<25;c++){ if(b[c]) reg[c]=-1; else { double r=q[rep[c]]; reg[c]=(int)lround(min(r,12.95)*100); } } }
int main(int argc,char**argv){
  init(); initE(); loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt"); loadStages(getenv("DP_NEWRULE")); initTR(); E0=7;E1=12;LO=9;HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  string mode=argv[1]; int NW=atoi(argv[2]), WI=atoi(argv[3]), N=atoi(argv[4]);
  int REP[6]={0,1,2,6,7,12};   // (0,0) (0,1) (0,2) (1,1) (1,2) (2,2)
  int task=0;
  if(mode=="F"){ for(int d1=1;d1<=9;d1++) for(int d2=1;d2<=9;d2++){ if((task++)%NW!=WI) continue; int8_t b[25]={0}; rs=1234567ULL*(task+1)+99; for(int i=0;i<5;i++) rnd(); int reg[25]; searchQ(b,0,d1,d2,-1,N,reg);
      printf("F %d %d",d1,d2); for(int c=0;c<25;c++) printf(" %d",reg[c]); printf("\n"); fflush(stdout); } }
  else { for(int o=0;o<6;o++) for(int d1=1;d1<=9;d1++) for(int d2=1;d2<=9;d2++) for(int d3=1;d3<=9;d3++){ if((task++)%NW!=WI) continue; int8_t b[25]={0}; b[REP[o]]=d1; rs=7654321ULL*(task+1)+17; for(int i=0;i<5;i++) rnd(); int reg[25]; searchQ(b,1,d2,d3,REP[o],N,reg);
      printf("S %d %d %d %d",o,d1,d2,d3); for(int c=0;c<25;c++) printf(" %d",reg[c]); printf("\n"); fflush(stdout); } }
}
