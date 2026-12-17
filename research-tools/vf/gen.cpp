#include "common.h"
int main(int argc,char**argv){
  init(); initE(); loadP(PH,"p1.txt"); int g0=atoi(argv[1]), g1=atoi(argv[2]), NR=atoi(argv[3]); double eps=atof(argv[4]); E0=7;E1=12;LO=9;HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  int mode=argc>5?atoi(argv[5]):0; if(mode==1) loadV(argv[6]);
  auto pol=[&](const int8_t* b,int t,int d,int nx){ return mode==1 && 25-t>=8 ? vfMove(b,t,d,nx) : newMove(b,t,d,nx); };
  int seq[25];
  for(int g=g0;g<g1;g++){ mkseq(9000000+g,seq); int8_t b[25]={0};
    for(int t=0;t<25;t++){ int d=seq[t],nx=t<24?seq[t+1]:0; int c;
      if((rnd()%1000)<eps*1000){ int em[25],ne=0; for(int x=0;x<25;x++) if(!b[x]) em[ne++]=x; c=em[rnd()%ne]; } else c=pol(b,t,d,nx);
      b[c]=d; int e1=24-t; if(e1>=1){
        double f[NFE]; feats(b,f); double sum=0;
        for(int r=0;r<NR;r++){ int8_t bb[25]; memcpy(bb,b,25); int fut[26]; for(int i=0;i<e1;i++) fut[i]=rdig(); fut[e1]=0; int sc=0;
          for(int i=0;i<e1;i++){ int tt=t+1+i; int cc=pol(bb,tt,fut[i],i+1<e1?fut[i+1]:0); sc+=gainAt(bb,cc,fut[i]); bb[cc]=fut[i]; } sum+=sc; }
        printf("%d",e1); for(int i=0;i<NFE;i++) printf(" %.3f",f[i]); printf(" %.4f\n",sum/NR); } } } }
