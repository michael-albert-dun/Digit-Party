#include "common.h"
int main(int argc,char**argv){
  init(); initE(); loadP(PH,"p1.txt"); int G=atoi(argv[1]); loadV(argv[2]); int EMIN=atoi(argv[3]), EMAX=atoi(argv[4]); E0=7;E1=12;LO=9;HI=21;
  double w[8]={0.8922,-0.1050,-0.0508,-0.1727,-0.6620,-0.6982,-0.0481,-0.1213}; for(int i=0;i<8;i++) WN[i]=w[i];
  double S0=0,S1=0,D=0,D2=0; int seq[25];
  for(int g=0;g<G;g++){ mkseq(5000000+g,seq); int8_t a[25]={0},b[25]={0}; int s0=0,s1=0;
    for(int t=0;t<25;t++){ int d=seq[t],nx=t<24?seq[t+1]:0; int e=25-t;
      int c0=newMove(a,t,d,nx); s0+=gainAt(a,c0,d); a[c0]=d;
      int c1=(e>=EMIN&&e<=EMAX)?vfMove(b,t,d,nx):newMove(b,t,d,nx); s1+=gainAt(b,c1,d); b[c1]=d; }
    S0+=s0;S1+=s1; double df=s1-s0; D+=df; D2+=df*df; }
  double m=D/G; printf("e in %d..%d: rules %.3f  vf %.3f  diff %+.3f +- %.3f\n",EMIN,EMAX,S0/G,S1/G,m,sqrt((D2/G-m*m)/G)); }
