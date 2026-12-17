#include <array>
#define NOMAIN4
#include "midplay.cpp"
static double W4b[NF] = {-0.120, 0.306, 0, 0, 0, -0.176, 0.791, 0, 0, 0};
// for a position reached by policy play, take the two best cells by the midgame-rule score and measure how much of the per-future
// variance of their value difference is explained by the first 1/2/3 unknown digits (omega-squared, bias corrected)
static double ruleScore(const int8_t* b,int c,int cur,int nxt){ int ps=0; for(int j=0;j<NN[c];j++) ps+=b[NB[c][j]]; return gainAt(b,c,cur)+W4b[0]*ps+W4b[1]*(CLS[c]==1)+W4b[5]*gainAt(b,c,nxt)+W4b[6]*liberties(b,c,cur); }
int main(int argc,char**argv){
  init(); initE(); loadP(PH,"p1.txt"); int e=atoi(argv[1]), npos=atoi(argv[2]), M=atoi(argv[3]);
  double sh[4]={0,0,0,0}; int cnt=0;
  for(int g=0;g<npos;g++){ int seq[25]; mkseq(81000000ULL+e*1000+g,seq); int8_t b[25]={0}; int t=0; for(;t<25-e;t++){ int c=compMove(W4b,b,t,seq[t],seq[t+1]); b[c]=seq[t]; }
    int cur=seq[t], nxt=seq[t+1]; rs=12345+g;
    int cs[25],nc=0; for(int c=0;c<25;c++) if(!b[c]) cs[nc++]=c; if(nc<2) continue;
    sort(cs,cs+nc,[&](int x,int y){return ruleScore(b,x,cur,nxt)>ruleScore(b,y,cur,nxt);}); int A=cs[0],B=cs[1];
    int K=min(3,e-2); int S=1; for(int i=0;i<K;i++) S*=9; vector<double> D(S*M); int fut[25];
    auto play=[&](int c0)->int{ int8_t bb[25]; memcpy(bb,b,25); int tot=gainAt(bb,c0,cur); bb[c0]=cur; for(int tt=t+1;tt<25;tt++){ int d=fut[tt],nx=tt<24?fut[tt+1]:0; int c=compMove(W4b,bb,tt,d,nx); tot+=gainAt(bb,c,d); bb[c]=d; } return tot; };
    for(int s=0;s<S;s++){ int x=s,dig[3]; for(int i=0;i<K;i++){dig[i]=x%9+1;x/=9;} for(int m=0;m<M;m++){ for(int i=t+2;i<25;i++) fut[i]=rdig(); fut[t]=cur; fut[t+1]=nxt; for(int i=0;i<K;i++) fut[t+2+i]=dig[i]; D[s*M+m]=play(A)-play(B); } }
    double N=D.size(), mean=0; for(double v:D) mean+=v; mean/=N; double sst=0; for(double v:D) sst+=(v-mean)*(v-mean);
    if(sst<1e-9) continue;
    for(int depth=1;depth<=3;depth++){ if(depth>K) break; int G=1; for(int i=0;i<depth;i++) G*=9; vector<double> sm(G,0); vector<int> sc(G,0);
      for(int s=0;s<S;s++){ int gg=s%G; for(int m=0;m<M;m++){ sm[gg]+=D[s*M+m]; sc[gg]++; } }
      double ssb=0; for(int gg=0;gg<G;gg++){ double mu=sm[gg]/sc[gg]; ssb+=sc[gg]*(mu-mean)*(mu-mean); }
      double ssw=sst-ssb, msw=ssw/(N-G); double om=(ssb-(G-1)*msw)/(sst+msw); sh[depth]+=max(0.0,om); }
    cnt++; }
  printf("e=%2d  (%d positions)  variance explained by first 1 digit %.1f%%, 2 digits %.1f%%, 3 digits %.1f%%\n",e,cnt,100*sh[1]/cnt,100*sh[2]/cnt,100*sh[3]/cnt);
}
