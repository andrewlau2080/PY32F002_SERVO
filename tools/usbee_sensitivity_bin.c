#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <zlib.h>
int main(int argc,char**argv){gzFile f=gzopen(argv[1],"rb"); if(!f)return 1; char key[]="[Samples]";int m=0,c;while((c=gzgetc(f))!=-1){if(c==key[m]){if(++m==9)break;}else m=(c==key[0]);}if(m!=9)return 2; unsigned char buf[16000];long n=0;while(1){int got=0,k;while(got<16000&&(k=gzread(f,buf+got,16000-got))>0)got+=k;if(!got)break; unsigned long sum=0,sum2=0;int hi[8]={0},tr[8]={0},mn=255,mx=0;static int prev=-1;int cnt=got/4;for(int i=0;i<cnt;i++){int d=buf[4*i],a=buf[4*i+2],b=buf[4*i+3];sum+=a;sum2+=b;if(a<mn)mn=a;if(a>mx)mx=a;for(int j=0;j<8;j++){hi[j]+=(d>>j)&1;if(prev>=0)tr[j]+=((d^prev)>>j)&1;}prev=d;}printf("%ld,%d,%.5f,%.5f,%d,%d",n++,cnt,(double)sum/cnt,(double)sum2/cnt,mn,mx);for(int j=0;j<8;j++)printf(",%d,%d",hi[j],tr[j]);putchar('\n');if(got<16000)break;}gzclose(f);}
