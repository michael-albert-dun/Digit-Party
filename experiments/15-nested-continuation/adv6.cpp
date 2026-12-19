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

// ---------------- nested ("level-2") evaluation ----------------
// Level-2 continuation: at every later move with >=8 empties, a small paired-rollout search (NF1 futures, rule continuation) picks the cell;
// at <=7 empties the fitted rule plays (the same for every candidate, so it largely cancels in differences).
static int lite(const int8_t* b,int t,int cur,int nxt,int NF1){
  int e=25-t; int cand[25],nc=0; for(int c=0;c<25;c++) if(!b[c]) cand[nc++]=c; bool strat=e<=12; double S[25]={0}; int fut[25];
  for(int n=0;n<NF1;n++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); if(strat){ int s=n%81; fut[t+2]=1+s%9; fut[t+3]=1+s/9; } fut[t]=cur; fut[t+1]=nxt;
    for(int k=0;k<nc;k++){ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,cand[k],cur); bb[cand[k]]=cur;
      for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=newMove2(bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; } S[k]+=tot; } }
  int L=0; for(int k=1;k<nc;k++) if(S[k]>S[L]) L=k; return cand[L]; }
static int roll(int8_t* bb,int t0,const int* fut,uint64_t salt,int NF1,bool lvl2){
  int tot=0; for(int tt=t0;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int e=25-tt; int c;
    if(lvl2&&e>=8){ uint64_t sv=rs; uint64_t h=salt*0x9E3779B97F4A7C15ULL+tt; for(int i=0;i<25;i++) h=(h^bb[i])*0x100000001B3ULL; rs=h|1; for(int i=0;i<4;i++) rnd(); c=lite(bb,tt,d,nx,NF1); rs=sv; }
    else c=newMove2(bb,tt,d,nx);
    tot+=gainAt(bb,c,d); bb[c]=d; } return tot; }
int main(int argc,char**argv){
  init(); initE(); { static const int X[26]={0,0,1,3,6,8,11,14,17,20,23,26,30,33,36,39,43,46,49,53,56,60,63,66,69,72}; for(int k=0;k<26;k++) EK[k]=X[k]; } loadP(PH,getenv("DP_PARAMS")?getenv("DP_PARAMS"):"p1.txt"); loadStages(getenv("DP_NEWRULE")); E0=7; E1=12; LO=9; HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  // usage: adv6 positions.txt idx FA FB NF1     (one position per call; FA futures to choose among 3 candidates, FB independent futures to compare chosen vs standard)
  FILE* f=fopen(argv[1],"r"); int want=atoi(argv[2]); int FA=atoi(argv[3]), FB=atoi(argv[4]), NF1=atoi(argv[5]);
  char line[256]; int idx=-1,e=0,cur=0,nxt=0; char bs[40]; bool found=false;
  while(fgets(line,256,f)){ int i,ee,cc,nn; if(sscanf(line,"%d %d %d %d %39s",&i,&ee,&cc,&nn,bs)==5&&i==want){ idx=i;e=ee;cur=cc;nxt=nn;found=true;break; } }
  if(!found){ fprintf(stderr,"no position %d\n",want); return 1; }
  int8_t b[25]; for(int i=0;i<25;i++) b[i]=bs[i]=='.'?0:bs[i]-'0'; int t=25-e;
  rs=0x1234567ULL*(want+7)+99; for(int i=0;i<8;i++) rnd();
  int stdc=searchMove(b,t,cur,nxt);                         // standard advisor choice
  // two best alternatives by 3000 paired rule-continuation futures
  int cand[25],nc=0; for(int c=0;c<25;c++) if(!b[c]) cand[nc++]=c; vector<double> S(nc,0); int fut[25];
  for(int n=0;n<3000;n++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); fut[t]=cur; fut[t+1]=nxt;
    for(int k=0;k<nc;k++){ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,cand[k],cur); bb[cand[k]]=cur; tot+=roll(bb,t+1,fut,0,0,false); S[k]+=tot; } }
  vector<int> ord(nc); for(int k=0;k<nc;k++) ord[k]=k; sort(ord.begin(),ord.end(),[&](int x,int y){return S[x]>S[y];});
  vector<int> C; C.push_back(stdc); for(int k:ord){ if(cand[k]!=stdc && C.size()<3) C.push_back(cand[k]); }
  auto ruleMean=[&](int c){ for(int k=0;k<nc;k++) if(cand[k]==c) return S[k]/3000; return 0.0; };
  // phase A: level-2 values of the candidates on FA futures -> choose
  vector<double> A(C.size(),0);
  for(int n=0;n<FA;n++){ int fu[25]; for(int i=t+2;i<25;i++) fu[i]=rdig(); fu[t]=cur; fu[t+1]=nxt;
    for(size_t k=0;k<C.size();k++){ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,C[k],cur); bb[C[k]]=cur; tot+=roll(bb,t+1,fu,1000+n,NF1,true); A[k]+=tot; } }
  int bi=0; for(size_t k=1;k<C.size();k++) if(A[k]>A[bi]) bi=k; int chosen=C[bi];
  // phase B: fresh futures, chosen vs standard (only if they differ)
  double dm=0,dse=0,drule=0; if(chosen!=stdc){ double s1=0,s2=0; for(int n=0;n<FB;n++){ int fu[25]; for(int i=t+2;i<25;i++) fu[i]=rdig(); fu[t]=cur; fu[t+1]=nxt; int v[2];
      for(int j=0;j<2;j++){ int c=j?stdc:chosen; int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,c,cur); bb[c]=cur; tot+=roll(bb,t+1,fu,5000+n,NF1,true); v[j]=tot; }
      double d=v[0]-v[1]; s1+=d; s2+=d*d; } dm=s1/FB; dse=sqrt(max(s2/FB-dm*dm,1e-12)/FB); drule=ruleMean(chosen)-ruleMean(stdc); }
  printf("%d e=%d std=%d chosen=%d rule_est_chosen_minus_std=%.3f lvl2_B_diff=%.4f se=%.4f A=%.2f,%.2f,%.2f\n",idx,e,stdc,chosen,drule,dm,dse,A[0]/FA,C.size()>1?A[1]/FA:0.0,C.size()>2?A[2]/FA:0.0);
  return 0; }
