// SPDX-License-Identifier: MIT
#import "render.h"
#include <stdio.h>
#define TEST(c) if(!(c)){fprintf(stderr,"check failed %s:%d %s\n",__FILE__,__LINE__,#c);exit(2);}
static double change(NSData *a,NSData *b){
    TEST(a.length&&a.length==b.length);
    const uint8_t *x=a.bytes,*y=b.bytes;
    long long sum=0;for(NSUInteger k=0;k<a.length;k++)sum+=abs(x[k]-y[k]);return sum*4./(3.*a.length);
}
int main(int argc,const char **argv){@autoreleasepool{
    setbuf(stdout,NULL);
    NSError *err=nil;AVStudio *s=[[AVStudio alloc] initWithError:&err];if(!s){NSLog(@"%@",err);return 2;}
    printf("device=%s\n",s.device.name.UTF8String);
    int w=argc>1?atoi(argv[1]):640,h=argc>2?atoi(argv[2]):400;
    AVCanvas *c=[[AVCanvas alloc] initWithStudio:s width:w height:h];TEST(c);
    int bench=argc>3?atoi(argv[3]):0;
    for(int i=0;i<AVLumenCount;i++){@autoreleasepool{
        Inputs a;TEST(still(&a,i,AVPhase[i]));
        if(bench){
            double sum=0, peak=0;
            for(int j=0;j<bench+1;j++){@autoreleasepool{
                TEST(still(&a,i,AVPhase[i]+j/30.));
                if(argc>4)a.density=atof(argv[4]);
                TEST([c readback:a]);
                if(j){sum+=c.lastGPUms;peak=fmax(peak,c.lastGPUms);}
            }}
            printf("%s %d x %d mean %.3f ms, peak %.3f ms\n",AVKey[i].UTF8String,w,h,sum/bench,peak);
        }else{
            NSData *x=[c readback:a];TEST(x);
            TEST([x isEqualToData:[c readback:a]]);
            Inputs b=a;b.yaw+=.49;b.pitch-=.22;
            double yaw=change(x,[c readback:b]);
            TEST(still(&b,i,AVPhase[i]+1.625));double move=change(x,[c readback:b]);
            b=a;for(int j=32;j<64;j++)b.q[j]=1./32;
            double qft=change(x,[c readback:b]);
            b=a;memset(b.q,0,sizeof(b.q));TEST(![c readback:b]);
            b=a;b.q[16]=NAN;TEST(![c readback:b]);
            int bright=0, green=0, whites=0;double mean=0.;
            const uint8_t *data=x.bytes;
            for(int idx=0;idx<w*h;idx++){
                float r=data[4*idx+2],g=data[4*idx+1],b=data[4*idx],y=r*.2126+g*.7152+b*.0722;
                mean+=y;bright+=(y>80);green+=(g>r*1.14&&g>b*1.12&&g>46);whites+=y>205;
            }
            printf("%s mean=%.2f bright=%.3f%% nearWhite=%.4f%% green=%.4f%% orbit=%.3f movement=%.3f QFT=%.4f\n",AVKey[i].UTF8String,mean/(w*h),bright*100./(w*h),whites*100./(w*h),green*100./(w*h),yaw,move,qft);
            TEST(move>.025&&(i<AVSpatialCount?yaw>.05:yaw<.0001)&&qft>.0001&&bright>15);
        }
    }}
    return 0;
}}
