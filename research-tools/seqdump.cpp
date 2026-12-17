#include <array>
#define NOMAIN4
#include "midplay.cpp"
int main(int argc,char**argv){ int g0=atoi(argv[1]), g1=atoi(argv[2]); int seq[25];
  for(int g=g0;g<g1;g++){ mkseq(5000000+g,seq); printf("%d",g); for(int i=0;i<25;i++) printf(" %d",seq[i]); printf("\n"); } }
