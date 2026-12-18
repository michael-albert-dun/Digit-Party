#include <array>
#include <string>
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

static int exactMove(const int8_t* b,int cur,int nxt){ memo.clear(); int8_t bc[25]; memcpy(bc,b,25); double Q[25]; Vopt(bc,cur,nxt,Q); int best=-1; double bq=-1e18; for(int c=0;c<25;c++) if(!b[c]&&Q[c]>bq+1e-12){bq=Q[c];best=c;} return best; }
static long long TOTN=0, TOTR=0;
static int newMoveT(const int8_t* b,int t,int d,int nx);   // teacher's continuation rule (defined below)
static int searchMove(const int8_t* b,int t,int cur,int nxt){
  int e=25-t; int cand[25],nc=0; for(int c=0;c<25;c++) if(!b[c]) cand[nc++]=c;
  bool strat=e<=12; int batch=strat?162:150; int maxN=20000/batch*batch;
  vector<double> S(nc,0.0); vector<int16_t> V((size_t)nc*maxN); vector<char> alive(nc,1); vector<int> al(nc); for(int k=0;k<nc;k++) al[k]=k;
  int fut[25]; int n=0;
  while(n<maxN){ int lim=min(maxN,n+batch);
    for(;n<lim;n++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); if(strat){ int s=n%81; fut[t+2]=1+s%9; fut[t+3]=1+s/9; } fut[t]=cur; fut[t+1]=nxt;
      for(int k:al){ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,cand[k],cur); bb[cand[k]]=cur;
        for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=newMoveT(bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; }
        V[(size_t)k*maxN+n]=tot; S[k]+=tot; TOTR++; } }
    if(n>=300&&al.size()>1){ int L=al[0]; for(int k:al) if(S[k]>S[L]) L=k; vector<int> nx;
      for(int k:al){ if(k==L){nx.push_back(k);continue;} double s1=0,s2=0; for(int i=0;i<n;i++){ double d=V[(size_t)L*maxN+i]-V[(size_t)k*maxN+i]; s1+=d; s2+=d*d; }
        double m=s1/n, se=sqrt(max(s2/n-m*m,1e-12)/n); if(m>4*se&&m>0.25) alive[k]=0; else nx.push_back(k); }
      al=nx; }
    if(al.size()==1) break; }
  int L=al[0]; for(int k:al) if(S[k]>S[L]) L=k; TOTN++; return cand[L]; }

// Rollout comparison of two candidate cells at the same position (paired futures): returns mean(adv)-mean(rules), se
static void evalPair(const int8_t* b,int t,int cur,int nxt,int cA,int cB,int F,double* mean,double* se,double* mA,double* mB){
  double s1=0,s2=0,sa=0,sb=0; int fut[25];
  for(int n=0;n<F;n++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); fut[t]=cur; fut[t+1]=nxt; int tot2[2];
    for(int w=0;w<2;w++){ int8_t bb[25]; memcpy(bb,b,25); int c0=w?cB:cA; int tot=gainAt(bb,c0,cur); bb[c0]=cur;
      for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=newMoveT(bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; } tot2[w]=tot; }
    double d=tot2[0]-tot2[1]; s1+=d; s2+=d*d; sa+=tot2[0]; sb+=tot2[1]; }
  double m=s1/F; *mean=m; *se=sqrt(max(s2/F-m*m,1e-12)/F); *mA=sa/F; *mB=sb/F; }
static void exactQ(const int8_t* b,int cur,int nxt,double* Q){ memo.clear(); int8_t bc[25]; memcpy(bc,b,25); Vopt(bc,cur,nxt,Q); }
static bool symEquiv(const int8_t* b,int d,int c1,int c2){ int8_t x[25],y[25]; memcpy(x,b,25); memcpy(y,b,25); x[c1]=d; y[c2]=d;
  for(int t=0;t<8;t++){ bool ok=true; for(int i=0;i<25&&ok;i++){ int r=i/5,c=i%5,a=(t&4)?c:r,bb=(t&4)?r:c; int rr=(t&1)?4-a:a, cc=(t&2)?4-bb:bb; if(x[i]!=y[rr*5+cc]) ok=false; } if(ok) return true; } return false; }
// ---------------- fitted middle-game rule (experiment 11) ----------------
// For 8..18 empties: choose the empty cell maximising  sum_k th[k]*(x[k]-mu[k])/sd[k]  over 29 cell features (see fit_rule.py FN list).  Weights are read from newrule_weights.txt.
static const int NFT=29;
struct Stage { int lo,hi; double th[NFT],mu[NFT],sd[NFT]; }; static vector<Stage> STAGES, TST;   // STAGES = learner's rule, TST = the teacher advisor's rollout rule
static void loadStagesInto(vector<Stage>& OUT,const char* fn){ FILE* f=fopen(fn,"r"); if(!f){ fprintf(stderr,"cannot open %s\n",fn); exit(1);} Stage s; while(fscanf(f,"%d %d",&s.lo,&s.hi)==2){ for(int k=0;k<NFT;k++) fscanf(f,"%lf",&s.th[k]); for(int k=0;k<NFT;k++) fscanf(f,"%lf",&s.mu[k]); for(int k=0;k<NFT;k++) fscanf(f,"%lf",&s.sd[k]); OUT.push_back(s);} fclose(f); }
static void loadStages(const char* fn){ loadStagesInto(STAGES,fn); }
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
static int newMoveT(const int8_t* b,int t,int d,int nx){ int e=25-t; for(auto& S:TST) if(e>=S.lo&&e<=S.hi) return fitMove(b,d,nx,S); return newMove(b,t,d,nx); }
static int newMove2(const int8_t* b,int t,int d,int nx){ int e=25-t; if(NEWON) for(auto& S:STAGES) if(e>=S.lo&&e<=S.hi) return fitMove(b,d,nx,S); return newMove(b,t,d,nx); }


// dagger2: as dagger.cpp, but the TEACHER advisor's rollouts use the rule in $DP_TEACHER (not the old rules) and the LEARNER plays $DP_NEWRULE.
// usage: dagger id1 id2 ...   DAgger data generation.  The LEARNER (fitted rule from newrule_weights.txt, old rules outside 8..18 empties) plays each game; at every
// decision with 8..18 empties the full ADVISOR (the teacher: rollout search with the old rules as continuation) says what it would play on the learner's board.
// Lines as in experiment 10:   A id move e cur nxt cell board | D id move e cur nxt learnerCell advisorCell est se method board | G id nd learnerFinalScore
// (est = advisor cell minus learner cell, paired rollouts with the OLD rules as continuation, as the teacher sees it.)
int main(int argc,char**argv){
  init(); initE(); { static const int X[26]={0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72}; for(int k=0;k<26;k++) EK[k]=X[k]; }
  loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt"); E0=7; E1=12; LO=9; HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  loadStages(getenv("DP_NEWRULE")); if(!getenv("DP_TEACHER")){ fprintf(stderr,"set DP_TEACHER (weights of the teacher advisor's rollout rule)\n"); return 1; } loadStagesInto(TST,getenv("DP_TEACHER"));
  int F=4000; if(getenv("REPLAY_F")) F=atoi(getenv("REPLAY_F"));
  int seq[25];
  for(int ai=1;ai<argc;ai++){ int g=atoi(argv[ai]); mkseq(5000000+g,seq); int8_t b[25]={0}; int nd=0, score=0; std::string buf;
    for(int t=0;t<25;t++){ int d=seq[t], nx=t<24?seq[t+1]:0; int e=25-t;
      int m0=newMove2(b,t,d,nx);
      if(e>=8&&e<=18){ char bs[26]; for(int i=0;i<25;i++) bs[i]=b[i]?('0'+b[i]):'.'; bs[25]=0;
        int m1=searchMove(b,t,d,nx);
        if(m0!=m1 && !symEquiv(b,d,m0,m1)){ nd++; double mean=0,se=0,mA=0,mB=0; evalPair(b,t,d,nx,m1,m0,F,&mean,&se,&mA,&mB);
          char line[200]; snprintf(line,200,"D %d %d %d %d %d %d %d %.3f %.3f rollout %s\n",g,t+1,e,d,nx,m0,m1,mean,se,bs); buf+=line; }
        else { char line[100]; snprintf(line,100,"A %d %d %d %d %d %d %s\n",g,t+1,e,d,nx,m0,bs); buf+=line; } }
      score+=gainAt(b,m0,d); b[m0]=d; }
    printf("%sG %d %d %d\n",buf.c_str(),g,nd,score); fflush(stdout); } }
