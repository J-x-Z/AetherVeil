// SPDX-License-Identifier: MIT
#import "render.h"
#include <stdio.h>
#include <math.h>
#define REQUIRE(x) do{if(!(x)){fprintf(stderr,"FAIL at line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){@autoreleasepool{
    double cases[]={-1,0,16,1799.999,1800,1810,3599.999,3600,NAN,INFINITY};
    for(size_t i=0;i<sizeof(cases)/sizeof(*cases);i++)REQUIRE(loom_chime(cases[i])==0);
    for(int i=1;i<1000;i++){
        double t=i*.001,p=pow(sin(t*M_PI*.5),2.);
        REQUIRE(fabs(loom_chime(t*16)-p)<1.e-6);
        REQUIRE(fabs(loom_chime(1800.+t*10)+p)<1.e-6);
    }
    NSError *error=nil;AVStudio *s=[[AVStudio alloc]initWithError:&error];
    REQUIRE(s);AVCanvas *view=[[AVCanvas alloc]initWithStudio:s width:672 height:378];REQUIRE(view);
    for(int k=0;k<AVCount;k++){@autoreleasepool{
        Inputs u;REQUIRE(still(&u,k,AVPhase[k]+.63));
        NSData *plain=[view readback:u];REQUIRE(plain);
        for(double second=8.;second<1900.;second+=1797.){
            u.chime=loom_chime(second);
            NSData *event=[view readback:u];REQUIRE(event&&event.length==plain.length);
            const unsigned char *p=plain.bytes,*e=event.bytes;
            int pixels=0;double delta=0;
            for(size_t i=0;i<event.length;i+=4){
                int d=abs(p[i]-e[i])+abs(p[i+1]-e[i+1])+abs(p[i+2]-e[i+2]);
                delta+=d;if(d>12)pixels++;
            }
            if(k<AVSpatialCount){
                printf("%s %.0f changed=%d, MAD=%.3f\n",AVKey[k].UTF8String,second,pixels,delta/(3.*672*378));
                REQUIRE(pixels>480);
            }else REQUIRE(delta==0);
        }
    }}
    puts("PASS local-hour boundary + amplitude and all 22 Metal scenes");
    return 0;
}}
