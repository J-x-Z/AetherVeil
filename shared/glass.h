// SPDX-License-Identifier: MIT
// Native transport for the AetherGlass light sheets. The same B,G,R,A bytes
// can be read by DIB, Core Graphics and Android ARGB_8888.
#pragma once
#include <stdint.h>
#include <math.h>
#ifdef __cplusplus
extern "C" {
#endif
extern int32_t ag_wave(double,double,float *);
extern int32_t ag_emblem(uint8_t *,uint32_t,double);
extern int32_t ag_scene(uint32_t,int32_t);
extern int32_t ag_step(int32_t,int32_t);
extern const char *ag_brand(void);
extern void *ag_open(const char*,double);
extern void ag_close(void*);
extern double ag_alpha(void*);
extern double ag_reveal(void*);
extern double ag_caption(void*);
extern int ag_notice(void*,const char*,double);
extern int ag_tick(void*,void*,unsigned int,double);
#ifdef __cplusplus
}
#endif
static inline int agFill(uint32_t *bg,int w,int h,double time,double push) {
    float curve[582];
    if(!bg||w<1||h<1||ag_wave(time,push,curve)!=0)return 0;
    for(int j=0;j<w;j++){
        float u=(j+.5f)/w,s=u*96.f;int k=(int)s;float mix=s-k;
        float spine[3],bend[3];
        for(int i=0;i<3;i++){
            float *v=curve+i*194+2*k;
            spine[i]=v[0]+(v[2]-v[0])*mix;
            bend[i]=v[1]+(v[3]-v[1])*mix;
        }
        for(int y=0;y<h;y++){
            float t=(y+.5f)/h;
            float up=(1.f-u)*(1.f-t),violet=u*t;
            float R=9.7f+6.1f*up+11.1f*violet+8.3f*u;
            float G=12.1f+21.f*up+18.f*violet+3.9f*t;
            float B=20.f+21.f*up+46.f*violet+8.9f*t;
            for(int i=0;i<3;i++){
                float d=t-spine[i];
                float stream=1.f/(1.f+300.f*d*d);
                float glint=1.f/(1.f+226000.f*d*d);
                float d2=d+.032f*bend[i];
                float brightness=(.6f*stream+glint+.38f/(1.f+142000.f*d2*d2))*(.84f+.59f*bend[i]);
                R+=brightness*(i==0?14.f:i==1?29.f:59.f);
                G+=brightness*(i==0?53.f:i==1?33.f:14.f);
                B+=brightness*(i==0?92.f:i==1?103.f:63.f);
            }
            unsigned v=(unsigned)(j+193*y)*2246822519u;v=(v^(v>>16))*3266489917u;
            float n=((int)(v&255)-128)*.012f;
            bg[y*w+j]=0xff000000u|((uint32_t)(R+n)<<16)|((uint32_t)(G+n)<<8)|(uint32_t)fminf(255.f,B+n);
        }
    }
    return 1;
}
