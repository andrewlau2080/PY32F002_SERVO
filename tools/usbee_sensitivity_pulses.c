#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <zlib.h>
int main(int argc,char**argv){gzFile f=gzopen(argv[1],"rb");char key[]="[Samples]";int m=0,c;while((c=gzgetc(f))!=-1){if(c==key[m]){if(++m==9)break;}else m=(c==key[0]);}if(m!=9)return 2; long long start=(long long)(atof(argv[2])*4000000),end=(long long)(atof(argv[3])*4000000);int bit=atoi(argv[4]),last=0,run=0;unsigned hist[5000]={0},period[5000]={0};long long i=0,prevRise=-1;unsigned char buf[16384];int got;while(i<end&&(got=gzread(f,buf,sizeof(buf)))>0){for(int k=0;k+3<got&&i<end;k+=4,i++){int on=(buf[k]>>bit)&1;if(i>=start){if(on&&!last){if(prevRise>=0&&i-prevRise<5000)period[i-prevRise]++;prevRise=i;run=0;}if(on)run++;if(!on&&last&&run>0&&run<5000)hist[run]++;}last=on;}}printf("width samples:");for(int k=1;k<5000;k++)if(hist[k])printf(" %d:%u",k,hist[k]);printf("\nperiod samples:");for(int k=1;k<5000;k++)if(period[k])printf(" %d:%u",k,period[k]);puts("");gzclose(f);}
