// SPDX-License-Identifier: MIT
// Reads the app's own offscreen framebuffer only.
#pragma once
#include "renderer.h"
typedef struct { int hi,lo,changed,centre,total; double delta,core; } AVTest;
static int avCheck(AVGL *g,int w,int h,int k,float density,int wires,AVTest *result){
    size_t stride=(size_t)w*h*4;
    uint8_t *image=(uint8_t*)malloc(2*stride);
    if(!image)return 0;
    memset(result,0,sizeof(*result));result->lo=765;
    for(int j=0;j<2;j++){
        if(!avDraw(g,0,w,h,k,AVPhase[k]+(j?(k==13?6.25:2.75):0.),wires,0,0,1,0,density,0)){free(image);return 0;}
        glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,image+stride*j);
        if(glGetError()!=GL_NO_ERROR){free(image);return 0;}
    }
    int coreSize=0;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        const uint8_t *a=image+4*((size_t)w*y+x), *b=a+stride;
        int sum=a[0]+a[1]+a[2];
        if(sum>result->hi)result->hi=sum;
        if(sum<result->lo)result->lo=sum;
        int diff=abs(a[0]-b[0])+abs(a[1]-b[1])+abs(a[2]-b[2]);
        result->changed+=(diff>6);result->delta+=diff;
        float dx=x-w*.5f,dy=y-h*.5f,s=fminf((float)w,(float)h);
        if(dx*dx+dy*dy<.027f*s*s){
            result->core+=diff;result->centre+=(diff>6);coreSize++;
        }
    }
    result->total=w*h;result->delta/=3.0*result->total;result->core/=3.0*coreSize;
    free(image);
    return result->hi-result->lo>8&&result->delta>.00001&&(k!=12||result->core>1.);
}
